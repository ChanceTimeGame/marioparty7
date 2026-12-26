#define M777DLL_IMPL /* int views of CharModelVoicePanSet/VolSet in game/charman.h */
#include "dolphin.h"
#include "REL/m777dll.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/animdata.h"
#include "game/gamework.h"
#include "game/mgdata.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "math.h"


/* m777: a C++ minigame (thread.cpp, new.cpp, ...). A singleton "game" object runs a script on a
 * coroutine thread (CThread, resumed once per frame by the object manager) and reports through
 * GwPlayer. Virtual calls are written as explicit vtable structs. Game flow (fn_1_3854 script,
 * driven by fn_1_1BA10/fn_1_1BB20): wipe in -> event(0,0) -> wait message -> BGM 0x3C, "start"
 * message -> event(0,1) -> loop: tick preTimer, show the timer when it hits 0, until timer done
 * or event 2 fires -> "finish" message, event(0,4), winners message, jingle 0x68 / 0x6A ->
 * fn_1_1C0F8: bss_194 = 1, omSysExitReq = 1 -> fade out -> game destructor -> omOvlReturnEx. */

struct M777Game_s;

typedef struct M777GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M777Game_s *(*dtor)(struct M777Game_s *, s16);
    /* 0xC */ void (*init)(struct M777Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M777Game_s *);
    /* 0x14 */ void (*fini)(struct M777Game_s *);
} M777GAMEVT;

/* Base class: the list of winners (GwPlayer indices, -1 = empty) and the end-of-game message wait. */
typedef struct M777Game_s {
    /* 0x00 */ M777GAMEVT *vt;
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 exitHis; /* history offset passed to omOvlReturnEx */
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mesTimer; /* frames left on the winners message */
} M777GAME; /* size 0x30 */

extern M777GAME *lbl_1_bss_80;
extern u8 lbl_1_bss_194; /* exit requested */
extern u8 lbl_1_bss_195; /* keep the BGM running through the exit */
extern s32 lbl_1_bss_18C; /* winners message length in frames */
extern M777GAMEVT lbl_1_data_1250;

extern void fn_1_E7E0(void *ptr); /* operator delete */
extern void fn_1_247A0(void);

void fn_1_1BA10(OMOBJ *obj);
void fn_1_1BB20(OMOBJ *obj);
void fn_1_1BAB4(M777GAME *game);
void fn_1_1C0CC(void);

/* Base game constructor: registers the singleton. */
M777GAME *fn_1_1B784(M777GAME *game)
{
    s32 i;

    lbl_1_bss_80 = game;
    game->vt = &lbl_1_data_1250;
    game->mesTimer = 0;
    game->exitHis = 1;
    fn_1_247A0();
    for (i = 0; i < 8; i++) {
        game->winner[i] = -1;
    }
    return game;
}

/* Base game destructor. Gives every winner +10 minigame coins unless this is a battle minigame. */
M777GAME *fn_1_1B808(M777GAME *game, s16 del)
{
    if (game != 0) {
        game->vt = &lbl_1_data_1250;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            M777GAME *a = lbl_1_bss_80;
            M777GAME *b = a;
            M777GAME *shell = b;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (game != 0) {
            lbl_1_bss_80 = NULL;
        }
        if (del > 0) {
            fn_1_E7E0(game);
        }
    }
    return game;
}

/* Creates the object manager for the game and the per-frame object fn_1_1BA10. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B910 {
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
extern "C" void fn_1_1BA10(OMOBJ *object);
extern "C" void fn_1_1B910(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_1BA10);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_1B9FC(void)
{
    lbl_1_bss_195 = 1;
}

/* Per-frame object: waits for omSysExitReq, then fades out and hands over to fn_1_1BB20. */
void fn_1_1BA10(OMOBJ *obj)
{
    M777GAME *cur;
    M777GAME *game;

    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_1C0CC();
        if (lbl_1_bss_195 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_1BB20;
    } else {
        game = lbl_1_bss_80;
        cur = game;
        fn_1_1BAB4(cur);
    }
}

/* Updates the game once; done is set on the frame the winners message timer expires (unused). */
#pragma cplusplus on
/* C++ view of the game's virtual slots (vptr at +0, first slot at vtable + 8). */
struct M777GameV {
    virtual M777GameV *Dtor(s16 del);
    virtual void Setup(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void OnExit(void);
};

void fn_1_1BAB4(M777GAME *game)
{
    s32 done;

    ((M777GameV *)game)->Update();
    done = 0;
    if (game->mesTimer > 0 && --game->mesTimer == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    (void)done;
}

inline M777GAME *M777GameGet(void)
{
    return lbl_1_bss_80;
}

/* Exit object: once the fade is done, finish and delete the game and return from the overlay. */
void fn_1_1BB20(OMOBJ *obj)
{
    M777GAME *game = M777GameGet();
    M777GAME *del;
    s32 his;

    if (WipeCheckEnd()) {
        fn_1_1BAB4(game);
        return;
    }
    ((M777GameV *)game)->OnExit();
    del = game;
    if (del != 0) {
        del = (M777GAME *)((M777GameV *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_194 == 0) {
        his = 1;
    } else {
        his = game->exitHis;
    }
    omOvlReturnEx(his, 1);
}
#pragma cplusplus reset

/* Records playerNo as a winner in the first free slot. */
void fn_1_1BC1C(s32 playerNo)
{
    s32 i;
    s32 *p;
    M777GAME *game;
    M777GAME *a;
    M777GAME *b;

    a = lbl_1_bss_80;
    b = a;
    game = b;
    p = game->winner;

    for (i = 0; i < 8; i++) {
        if (p[i] < 0) {
            p[i] = playerNo;
            break;
        }
    }
}

/* True if playerNo is in the winner list. */
u8 fn_1_1BC90(s32 playerNo)
{
    s32 i;
    s32 *p;
    M777GAME *game;
    M777GAME *a;
    M777GAME *b;

    a = lbl_1_bss_80;
    b = a;
    game = b;
    p = game->winner;

    for (i = 0; i < 8; i++) {
        if (playerNo == p[i]) {
            return 1;
        }
    }
    return 0;
}

/* "Start" message. */
#pragma dont_inline on

#pragma dont_inline off
/* "Start" message. */
void fn_1_1BD04(void)
{
    M777GAME *g1 = lbl_1_bss_80;
    M777GAME *g2 = g1;
    M777GAME *game = g2;

    game->mesId = GMesCreate(2, 0);
}
#pragma dont_inline reset

#pragma dont_inline reset

/* "Finish" message. */
#pragma dont_inline on

#pragma dont_inline off
/* "Finish" message. */
void fn_1_1BD64(void)
{
    M777GAME *g1 = lbl_1_bss_80;
    M777GAME *g2 = g1;
    M777GAME *game = g2;

    game->mesId = GMesCreate(2, 1);
}
#pragma dont_inline reset

#pragma dont_inline reset

/* True once no message is on screen and the winners message timer is 0. */
#pragma auto_inline off
u8 fn_1_1BDC4(void)
{
    M777GAME *s = lbl_1_bss_80;
    M777GAME *s2 = s;
    M777GAME *shell = s2;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = (shell->mesTimer <= 0);

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}
#pragma auto_inline reset

/* Winners message: sorts the winners by group, then lists their characters (draw if none). */
void fn_1_1BE40(void)
{
    s32 tmp;
    M777GAME *shell;
    M777GAME *s;
    M777GAME *s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    s = lbl_1_bss_80;
    s2 = s;
    shell = s2;
    shell->mesTimer = lbl_1_bss_18C;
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
        chr[m] = winner[m] < 0 ? -1 : GwPlayerConf[winner[m]].charNo;
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}

/* Fade in (mode 1) / fade out (mode 2). */
void fn_1_1C0A0(void)
{
    WipeCreate(1, 5, 60);
}

void fn_1_1C0CC(void)
{
    WipeCreate(2, 0, 60);
}

/* Asks the game to end: the exit path in fn_1_1BA10 then takes over. */
void fn_1_1C0F8(void)
{
    lbl_1_bss_194 = 1;
    omSysExitReq = 1;
}

void fn_1_1C11C(void) { }

/* ---- Small helpers (frame conversions, accessors, empty virtual slots) ---- */

struct M777Stage_s;

/* Vector with a raw buffer (capacity, size, buffer): the solver's Vec / f32 arrays. */
typedef struct M777SVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M777SVEC;

/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M777Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M777Focus_s *next;
} M777FOCUS;

extern void fn_1_43F8(struct M777Stage_s *p);
extern void fn_1_507C(void);
extern void fn_1_61D0(void);
extern void fn_1_6314(void);
extern void fn_1_708C(void *p, s32 v);
extern M777FOCUS *fn_1_11354(M777FOCUS *p, s32 v);
extern void fn_1_7094(void *p, s32 v);
struct M777MT_s;
extern void fn_1_1F754(struct M777MT_s *rng, u32 seed);
extern struct M777EvPair_s *fn_1_133AC(struct M777EvPair_s *p, s16 del);
extern u32 fn_1_1FB18(struct M777MT_s *rng);
extern f32 fn_1_20584(struct M777MT_s *rng);
extern u8 lbl_1_bss_1A8[];
extern u8 lbl_1_bss_1A0;
extern u8 lbl_1_bss_1A1;
extern u8 lbl_1_data_13A0;
extern void *lbl_1_bss_170;
extern void *lbl_1_bss_178;
extern M777GAMEVT lbl_1_data_1148;
extern M777GAMEVT lbl_1_data_1138;

/* Seconds, minutes -> frames. */
#pragma auto_inline off
f64 fn_1_2CC(f64 sec)
{
    return 60.0 * sec;
}
#pragma auto_inline reset

s32 fn_1_380(s32 sec);

s32 fn_1_354(s32 minutes)
{
    return fn_1_380(minutes * 60);
}

#pragma auto_inline off
s32 fn_1_380(s32 sec)
{
    return sec * 60;
}
#pragma auto_inline reset

typedef struct M777Node_s {
    /* 0x0 */ struct M777Node_s *next;
    /* 0x4 */ struct M777Node_s *prev;
} M777NODE;
extern void fn_1_1ADA8(M777NODE *n);
extern void fn_1_1AE18(M777NODE *n);
extern void fn_1_1AE3C(M777NODE *n, M777NODE *pos);
extern void fn_1_1AE6C(M777NODE *n, M777NODE *pos);

/* Copies the Vec stored at +0x14. */
Vec *fn_1_5BC(u8 *src, Vec *dst)
{
    dst->x = *(f32 *)(src + 0x14);
    dst->y = *(f32 *)(src + 0x18);
    dst->z = *(f32 *)(src + 0x1c);
    return dst;
}

/* Comparators for sorting descending. */
#pragma cplusplus on
/* std::greater<float> on the pointed-to values (C++ bool return: no clrlwi). */
extern "C" bool fn_1_9F8(f32 *a, f32 *b)
{
    return *a > *b;
}
#pragma cplusplus reset

#pragma auto_inline off
f64 fn_1_1130(f64 x)
{
    return 3.141592653589793 * x;
}
#pragma auto_inline reset

#pragma auto_inline off
f32 fn_1_1144(f32 x)
{
    return 60.0f * x;
}
#pragma auto_inline reset

void fn_1_3454(void *unused)
{
    fn_1_507C();
}

void fn_1_4380(void *p)
{
    fn_1_43F8(p);
}

f64 fn_1_455C(f64 x)
{
    return 0.016666666666666666 * x;
}

void fn_1_6194(void)
{
    fn_1_61D0();
    fn_1_6314();
}

s32 fn_1_61B8(u8 *a, u8 *b)
{
    return *(f32 *)(a + 0x2C) > *(f32 *)(b + 0x2C);
}

void fn_1_6F30(void *p)
{
    fn_1_708C(p, 0);
}

void fn_1_6F5C(void *p)
{
    fn_1_11354(p, 0);
}

void fn_1_7060(void *p)
{
    fn_1_7094(p, 0);
}

void fn_1_708C(void *p, s32 v)
{
    *(s32 *)p = v;
}

void fn_1_7094(void *p, s32 v)
{
    *(s32 *)p = v;
}

#pragma auto_inline off
f32 fn_1_7514(u8 *p)
{
    return *(f32 *)(p + 0xC);
}
#pragma auto_inline reset

#pragma auto_inline off
f32 fn_1_7734(f32 x)
{
    if (x < 0.0f) {
        x = -x;
        return x;
    }
    return x;
}
#pragma auto_inline reset

int fn_1_A63C(int seId)
{
    return HuAudFXPlay(seId);
}

void fn_1_A664(int seId)
{
    HuAudFXStop(seId);
}

/* Per-slot defaults: two ints and two floats. */
typedef struct M777Pair_s {
    /* 0x0 */ s32 a;
    /* 0x4 */ s32 b;
    /* 0x8 */ f32 y;
    /* 0xC */ f32 x;
} M777PAIR;

extern M777PAIR lbl_1_data_3E8;

void fn_1_A68C(s32 a, s32 b, f32 x, f32 y)
{
    M777PAIR *p = &lbl_1_data_3E8;

    p->a = a;
    p->b = b;
    p->x = y;
    p->y = x;
}

void *fn_1_DBAC(u8 *p)
{
    return p + 4;
}

/* operator delete(allocator, ptr) forwarders. */
void fn_1_E394(void *unused, void *p, s32 n)
{
    fn_1_E7E0(p);
}

void fn_1_172EC(void *alloc, void *p, s32 n)
{
    fn_1_E7E0(p);
}

void fn_1_17318(void *alloc, void *p, s32 n)
{
    fn_1_E7E0(p);
}

void fn_1_1AA88(void *unused, void *p, s32 n)
{
    fn_1_E7E0(p);
}

void fn_1_1AAB4(void *unused, void *p, s32 n)
{
    fn_1_E7E0(p);
}

/* MSL __register_global_object. */
void fn_1_E510(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_170;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_170 = regmem;
}

/* __ptmf_test: 1 when any word of the member pointer is set. */
asm u8 fn_1_E598(s32 *p)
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

void fn_1_115A8(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_115CC(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void fn_1_117BC(u8 *p)
{
    *(void **)(p + 0x18) = lbl_1_bss_178;
    lbl_1_bss_178 = p;
}

typedef struct M777Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M777FLAGS;

void fn_1_11818(M777FLAGS *p, u32 v)
{
    p->val = v;
}

#pragma auto_inline off /* defined after its callers in the original */
void fn_1_11828(M777FLAGS *p)
{
    p->flagA = 0;
}
#pragma auto_inline reset

void fn_1_1183C(M777FLAGS *p)
{
    p->flagA = 1;
}

void fn_1_11850(M777FLAGS *p)
{
    p->flagB = 0;
}

void fn_1_11864(M777FLAGS *p)
{
    p->flagB = 1;
}

s32 fn_1_124C8(s32 *p, s32 v)
{
    return *p == v;
}

void fn_1_13C90(void **p)
{
    *p = &lbl_1_data_1148;
    *p = &lbl_1_data_1138;
}

void fn_1_16178(u32 *p, u8 on)
{
    if (on) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_161A4(u32 *p, u8 on)
{
    if (on) {
        p[2] |= 1;
    } else {
        p[2] &= ~1;
    }
}

typedef struct M777TNode_s M777TNODE;

typedef struct M783TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M777TPAIR;

struct M777TNode_s {
    /* 0x00 */ M777TNODE *left;
    /* 0x04 */ M777TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M777TPAIR pair;
};

#pragma dont_inline on
u8 fn_1_161D0(u32 *p)
{
    u8 r = (((M777TNODE *)p)->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline off

void fn_1_16200(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline on
f32 fn_1_172C0(f32 x)
{
    return 0.016666666666666666 * x;
}
#pragma dont_inline off

void fn_1_17340(void *unused, void *p)
{
    fn_1_133AC(p, -1);
}

void *fn_1_18508(s32 size, void *b)
{
    return b;
}

void fn_1_1AD4C(GXTexObj *obj, GXTexMapID id)
{
    GXLoadTexObj(obj, id);
}

GXTexFmt fn_1_1AD7C(GXTexObj *obj)
{
    return GXGetTexObjFmt(obj);
}

void fn_1_1E730(void)
{
    lbl_1_bss_1A0 = 1;
}

void fn_1_1E744(void)
{
    lbl_1_bss_1A1 = 1;
}

/* GwPlayerConf accessors; p points at a player number. */
#pragma auto_inline off
s32 fn_1_20884(s32 *p)
{
    return GwPlayerConf[*p].charNo;
}
#pragma auto_inline reset

s16 fn_1_208A0(s32 *p)
{
    return GwPlayerConf[*p].grp;
}

#pragma push
#pragma dont_inline reset
s32 fn_1_208BC(s32 *p)
{
    return GwPlayerConf[*p].iscom != 0;
}
#pragma pop

s32 fn_1_208E8(s32 *p)
{
    return GwPlayerConf[*p].dif;
}

void fn_1_21718(u8 v)
{
    lbl_1_data_13A0 = v;
}

/* Mersenne twister (seed 5489 in the static constructor below). */
void fn_1_21C58(u32 seed)
{
    fn_1_1F754((struct M777MT_s *)lbl_1_bss_1A8, seed);
}

u32 fn_1_21C88(void)
{
    return fn_1_1FB18((struct M777MT_s *)lbl_1_bss_1A8);
}

void fn_1_21D0C(void)
{
    fn_1_20584((struct M777MT_s *)lbl_1_bss_1A8);
}

void fn_1_21DBC(void)
{
    fn_1_1F754((struct M777MT_s *)lbl_1_bss_1A8, 5489);
}

/* Empty virtual slots. */
void fn_1_6A0(void) { }
void fn_1_1E24(void) { }
void fn_1_37C0(void) { }
void fn_1_696C(void) { }
void fn_1_6EB0(void) { }
void fn_1_A6B8(void) { }
void *fn_1_DBB4(void *a) { return a; }
void fn_1_E38C(void *a) { }
void fn_1_E390(void *a) { }
void fn_1_E3BC(void *a, void *b) { }
void fn_1_12E08(void) { }
void fn_1_12E0C(void) { }
void fn_1_12E74(void *c, s32 a, s32 b) { }
void *fn_1_14E90(void *p) { return p; }
void *fn_1_14E9C(void *p) { return p; }
void fn_1_172D8(void *p) { }
void fn_1_172DC(void *p) { }
void *fn_1_172E0(void *p) { return p; }
void fn_1_172E4(void *p) { }
void fn_1_172E8(void *p) { }
void fn_1_17314(void *alloc, void *p) { }
void *fn_1_19D30(void *p) { return p; }
void *fn_1_1A330(void *p) { return p; }
void fn_1_1AA78(void *p) { }
void fn_1_1AA7C(void *p) { }
void fn_1_1AA80(void *p) { }
void fn_1_1AA84(void *p) { }
void fn_1_1AAB0(void *alloc, void *p) { }
void fn_1_1AADC(void *alloc, void *p) { }
void fn_1_1ADA4(void) { }
void fn_1_1C2BC(void) { }

/* ---- CModel: wrapper around a Hu3D model id (s16 at +0, -1 = none) ---- */

#include "game/hu3d.h"
#define STD_DELETE fn_1_E7E0
#define STD_NEW fn_1_E6E0
#include "REL/std_views.h"

typedef struct M777Model_s {
    /* 0x0 */ s16 id;
} M777MODEL;

extern void fn_1_1CC8C(M777MODEL *m, s32 arg);

s16 fn_1_1D0AC(M777MODEL *m, s16 id);
extern M777MODEL *fn_1_1CC48(M777MODEL *m, s32 arg);
extern void fn_1_1D0F4(M777MODEL *m, u32 attr);
extern void fn_1_1D12C(M777MODEL *m, u32 attr);
extern u32 fn_1_1D164(M777MODEL *m);
extern void fn_1_1D214(M777MODEL *m, Vec *v);
extern Vec *fn_1_1D25C(M777MODEL *m, Vec *v);
extern void fn_1_1D2A4(M777MODEL *m, Vec *v);
extern Vec *fn_1_1D2EC(M777MODEL *m, Vec *v);
extern void fn_1_1D334(M777MODEL *m, f32 y);
extern f32 fn_1_1D384(M777MODEL *m);
extern void fn_1_1D3C0(M777MODEL *m, Vec *v);
extern void fn_1_1D408(M777MODEL *m, f32 s);
extern void fn_1_1D450(M777MODEL *m, f32 tpLvl);
extern void fn_1_1D488(M777MODEL *m, s16 layer);
extern void fn_1_1D4C0(M777MODEL *m, u16 cameraBit);
extern u8 fn_1_1D4F8(M777MODEL *m, u16 cameraBit);
extern s32 fn_1_1D5AC(M777MODEL *m, u8 dynamicF);
extern void fn_1_1D6DC(M777MODEL *m, char *objName, Mtx mtx);
extern HSF_OBJECT *fn_1_1D720(M777MODEL *m, char *objName);
extern void fn_1_1DB4C(M777MODEL *m);
extern void fn_1_1DC44(M777MODEL *m);
extern void fn_1_1DC74(M777MODEL *m);
extern void fn_1_1DCA4(M777MODEL *m, char *objName);
extern void fn_1_1DCDC(M777MODEL *m);
extern Vec *fn_1_1DF58(M777MODEL *m, char *objName, Vec *pos);
extern void fn_1_1DFA8(M777MODEL *m, f32 time);
extern void fn_1_1DFE0(M777MODEL *m, f32 time);
extern void fn_1_1E5CC(M777MODEL *m);
extern void fn_1_1E5FC(M777MODEL *m);
extern void fn_1_1E6AC(M777MODEL *m);

/* ---- CCharMotion: char model id (s32 at +4) ---- */

/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M777Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M777VEC;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M777VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M777VECV;

/* Char motion wrapper: model handle at +0 (CModel base), char id, cache of created motions. */
typedef struct M777Char_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ s32 id;
    /* 0x8 */ M777VECV motions;
} M777CHAR;

extern M777VECV *fn_1_12D20(M777VECV *v, s16 del);

#pragma auto_inline off
void fn_1_12288(M777CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}
#pragma auto_inline reset

f32 fn_1_12330(M777CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_12364(M777CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_123A8(M777CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_12438(M777CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_12480(M777CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* ---- Camera wrapper: pos, up, target ---- */

typedef struct M777Cam_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M777CAM;

#pragma dont_inline on
void fn_1_F078(M777CAM *cam, Mtx mtx)
{
    C_MTXLookAt(mtx, &cam->pos, &cam->up, &cam->target);
    PSMTXInverse(mtx, mtx);
}
#pragma dont_inline reset

/* Translates the camera by delta. */
void fn_1_F134(M777CAM *cam, Vec *delta)
{
    PSVECAdd(delta, &cam->target, &cam->target);
    PSVECAdd(delta, &cam->pos, &cam->pos);
}

void fn_1_F340(M777CAM *cam, u16 cameraBit)
{
    Hu3DCameraPosSetV(cameraBit, &cam->pos, &cam->up, &cam->target);
}

typedef struct M783Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M783LOOK;

#pragma dont_inline on

void fn_1_F380(M777CAM *cam, u16 cameraBit)
{
    Hu3DCameraPosGet(cameraBit, &cam->pos, &cam->up, &cam->target);
}
#pragma dont_inline reset

void fn_1_F3C0(M777CAM *cam)
{
    Hu3DShadowPosSet(&cam->pos, &cam->up, &cam->target);
}

/* ---- Destructor family: (this, del) frees this when del > 0 ---- */

typedef struct M777Obj_s {
    /* 0x0 */ void *vt;
} M777OBJ;

struct M777Model2_s;
extern void *fn_1_1E8E8(struct M777Model2_s *p, s16 del);
extern M777SVEC *fn_1_10F2C(M777SVEC *p, s16 del);
extern struct M777VecV_s *fn_1_174E0(struct M777VecV_s *v, s16 del);
extern void fn_1_117DC(M777FOCUS *p);
extern void *fn_1_1ADB4(void *p, s16 del);
extern void fn_1_1AE9C(M777NODE *a, M777NODE *b);
extern M777MODEL *fn_1_C4(M777MODEL *p, s16 del);
extern void *lbl_1_bss_20;
extern void *lbl_1_bss_24;
extern void *lbl_1_bss_50;
extern void *lbl_1_bss_54;
extern void *lbl_1_bss_58;
extern void *lbl_1_bss_5C;
extern void *lbl_1_bss_7C;
extern struct SprCache_s *lbl_1_bss_160;
extern u8 lbl_1_data_88[];

/* Singleton destructors: clear the global pointer. */
void *fn_1_EF8(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_1720C(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_3204(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_54 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_3474(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_5C = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_4500(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_58 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_92C4(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_50 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_1A8D4(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_7C = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_E330(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_160 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

void *fn_1_1C1E0(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_80 = NULL;
        if (del > 0) {
            fn_1_E7E0(((void *)p));
        }
    }
    return ((void *)p);
}

/* Destructors that reset the vtable or destroy one member. */
M777OBJ *fn_1_1DCC(M777OBJ *p, s16 del)
{
    if (p != 0) {
        p->vt = &lbl_1_data_88;
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

M777OBJ *fn_1_17268(M777OBJ *p, s16 del)
{
    if (p != 0) {
        p->vt = &lbl_1_data_1148;
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_64(M777MODEL *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1D0AC((void *)p, -1);
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_11BF8(M777MODEL *p, s16 del)
{
    if (p != 0) {
        fn_1_1D0AC((void *)p, -1);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_1A8(void *p, s16 del)
{
    if (p != 0) {
        fn_1_1E8E8(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_1052C(void *p, s16 del)
{
    if (p != 0) {
        fn_1_10F2C(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_104CC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_10F2C(p, 0);
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_11D3C(void *p, s16 del)
{
    if (p != 0) {
        fn_1_12D20(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_11CDC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_12D20(p, 0);
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_13058(void *p, s16 del)
{
    if (p != 0) {
        fn_1_174E0(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_12FF8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_174E0(p, 0);
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_115E8(void *p, s16 del)
{
    if (p != 0) {
        fn_1_117DC(p);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_185D0(void *p, s16 del)
{
    if (p != 0) {
        fn_1_1ADB4(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_1AA20(void *p, s16 del)
{
    if (p != 0) {
        fn_1_1ADB4(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void *fn_1_6F88(void **p, s16 del)
{
    if (p != 0) {
        fn_1_C4(*p, 1);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/* Returns 1 if the two 3 word values differ. */
/* __ptmf_cmpr: 0 when the two member pointers are equal, else 1. */
asm u8 fn_1_E5C8(s32 *a, s32 *b)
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

/* Runs the global destructor chain (MSL __destroy_global_chain). */
void fn_1_E538(void)
{
    void **node;

    while ((node = lbl_1_bss_170) != 0) {
        lbl_1_bss_170 = (void **)node[0];
        ((void (*)(void *, s32))node[1])(node[2], -1);
    }
}

/* ---- Slice 0x0..0x2D58: camera controller, tween, sort, ripples, input ---- */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M777Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M777PTMF;

/* Camera pose: position and rotation quaternion. */
typedef struct M777Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion rot;
} M777POSE; /* size 0x1C */

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M777Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M777TWEEN; /* size 0x14 */

/* Camera wrapper with a flag byte (used for the +0x90 camera of the controller). */
typedef struct M777CamB_s {
    /* 0x00 */ M777CAM cam;
    /* 0x24 */ u8 flags;
} M777CAMB;

/* Projection parameters filled by fn_1_10368; fov at +0x18, blend at +0x1C. */
typedef struct M777View_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M777VIEW; /* size 0x24 */

/* Event passed to the camera controller's listener. */
typedef struct M777Event_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 type;
} M777EVENT;

/* Camera controller (singleton in bss_20). */
typedef struct M777CamCtl_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *vt2;
    /* 0x14 */ M777CAM cam;
    /* 0x38 */ M777PTMF state;
    /* 0x44 */ M777POSE from;
    /* 0x60 */ M777POSE to;
    /* 0x7C */ M777TWEEN tw;
    /* 0x90 */ M777CAMB cam2;
} M777CAMCTL;

typedef u8 (*M777CMP)(f32 *, f32 *);

extern u32 lbl_1_rodata_10[4];
extern M777POSE lbl_1_rodata_40[3];
extern u32 lbl_1_data_3C[];
extern M777PTMF lbl_1_data_0;
extern M777PTMF lbl_1_data_C;
extern M777PTMF lbl_1_data_18;
extern M777PTMF lbl_1_data_24;
extern M777PTMF lbl_1_data_30;
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern f32 lbl_1_bss_8;
extern f32 lbl_1_bss_C;
extern s32 lbl_1_bss_10;
extern s32 lbl_1_bss_14;
extern f32 lbl_1_bss_18;
extern f32 lbl_1_bss_1C;
extern s32 lbl_1_bss_28;
extern s8 lbl_1_bss_2C;
extern s32 lbl_1_bss_30;
extern s32 lbl_1_bss_34;
extern f32 lbl_1_bss_38;
extern f32 lbl_1_bss_3C;

extern M777MODEL *fn_1_1CC48(M777MODEL *m, s32 arg);
extern void fn_1_1D488(M777MODEL *m, s16 layer);
extern void fn_1_1DB4C(M777MODEL *m);
s16 fn_1_1D0AC(M777MODEL *m, s16 id);
extern void fn_1_1D12C(M777MODEL *m, u32 attr);
extern void fn_1_1D0F4(M777MODEL *m, u32 attr);
extern void *fn_1_12E10(void *p);
extern void *fn_1_13638(void *p, s16 del);
extern void *fn_1_13CAC(void *p, s16 del);
extern void fn_1_13D98(void *f, s32 key);
extern void fn_1_1DFA8(M777MODEL *m, f32 time);
extern struct M777Model2_s *fn_1_1E758(struct M777Model2_s *m, u32 id);
extern f32 fn_1_1E1B4(M777MODEL *m);
extern void fn_1_1E974(struct M777Model2_s *m, u32 id);
extern void fn_1_1EBC8(struct M777Model2_s *m, u32 id, f32 a, f32 b, u32 attr);
extern void fn_1_1EAD4(struct M777Model2_s *m, u32 id, s32 flag);
extern void *fn_1_1854C(void *obj, s32 type);
extern void *fn_1_18628(void *obj, s16 del);
extern void fn_1_13C90(void **p);
extern void fn_1_140B0(s32 ch, s32 evt, f32 delay);
extern void __ptmf_scall(void);
extern void fn_1_F340(M777CAM *cam, u16 cameraBit);

extern void fn_1_10FD0(M777CAM *cam, M777POSE *pose);
extern void fn_1_11070(M777CAM *cam, M777POSE *pose);
extern void fn_1_110D4(M777CAM *cam, M777POSE *a, M777POSE *b, f32 t);
extern void fn_1_EF74(M777CAM *cam);
extern void fn_1_1163C(M777VEC *v, s32 idx);
extern void fn_1_10368(M777VIEW *v);
extern void fn_1_10474(M777VIEW *v, u16 cameraBit);
extern f32 fn_1_F3F8(M777CAM *cam, M777VIEW *view, M777VEC *list);
extern void fn_1_D50(M777CAMCTL *c, M777POSE *to, f32 sec);
extern void fn_1_A10(M777CAMCTL *c, M777POSE *target, M777POSE *out, f32 t);
#pragma cplusplus on
extern "C" bool fn_1_E00(M777CAMCTL *c);
#pragma cplusplus reset
extern f32 fn_1_FD8(M777TWEEN *t);
extern void fn_1_10B8(M777TWEEN *t, f32 to, s32 mode);
extern void fn_1_10FC(M777TWEEN *t, f32 from, f32 to, s32 limit);
extern void fn_1_1168(f32 **first, f32 **last, M777CMP cmp);
extern void fn_1_1548(f32 **a, f32 **b, f32 **c, M777CMP cmp);
extern void fn_1_1668(f32 **first, f32 **last, M777CMP cmp);
extern void fn_1_1158(void);
extern void fn_1_1160(void);
extern void fn_1_630(M777CAMCTL *c, M777EVENT *ev);
extern void fn_1_6A4(M777CAMCTL *c);
extern void fn_1_83C(M777CAMCTL *c);
extern void *fn_1_E6E0(u32 size); /* operator new */
extern double cos(double x);

#pragma dont_inline on

/* Model wrapper constructors / helpers. */
M777MODEL *fn_1_0(M777MODEL *m, s32 idx)
{
    fn_1_1CC48(m, lbl_1_rodata_10[idx]);
    fn_1_1D488(m, 1);
    fn_1_1DB4C(m);
    return m;
}

M777MODEL *fn_1_C4(M777MODEL *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                fn_1_1D0AC(m, -1);
            }
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

typedef struct M777Model2_s {
    /* 0x00 */ M777MODEL m;
    /* 0x04 */ M777VECV motions;
    /* 0x10 */ f32 unk10;
} M777MODEL2;

void fn_1_200(M777MODEL2 *m);

M777MODEL2 *fn_1_12C(M777MODEL2 *m)
{
    fn_1_1E758(m, 0x9B000F);
    m->unk10 = fn_1_1E1B4(&m->m);
    fn_1_1E974(m, 0x9B0010);
    fn_1_1E974(m, 0x9B0011);
    fn_1_1D488(&m->m, 1);
    fn_1_200(m);
    return m;
}

void fn_1_200(M777MODEL2 *m)
{
    fn_1_1D12C(&m->m, 0x40000002);
    fn_1_1EBC8(m, 0x9B0010, fn_1_2CC(0.1), 0.0f, 0x40000001);
}

void fn_1_270(M777MODEL2 *m, f32 time)
{
    fn_1_1D0F4(&m->m, 0x40000002);
    fn_1_1EAD4(m, 0x9B0011, 0);
    fn_1_1DFA8(&m->m, time);
}

/* Static constructors for four tuning constants. */
void fn_1_2E0(void)
{
    lbl_1_bss_0 = fn_1_354(5);
    lbl_1_bss_4 = fn_1_380(30);
    lbl_1_bss_8 = 5700.0f;
    lbl_1_bss_C = 0.27240694f;
}

/* Camera controller constructor. */
M777CAMCTL *fn_1_388(M777CAMCTL *c)
{
    lbl_1_bss_20 = c;
    fn_1_1854C(c, 2);
    fn_1_13C90(&c->vt2);
    c->vt = lbl_1_data_3C;
    c->vt2 = lbl_1_data_3C + 4;
    c->state = lbl_1_data_0;
    c->from = lbl_1_rodata_40[0];
    c->to = c->from;
    fn_1_10B8(&c->tw, 0.0f, 0);
    fn_1_12E10(&c->cam2);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 10.0f, 50000.0f, 1.2f);
    Hu3DBGColorSet(0x31, 0x52, 0x84);
    fn_1_10FD0(&c->cam, &c->from);
    fn_1_10FD0(&c->cam2.cam, &lbl_1_rodata_40[1]);
    fn_1_13D98(&c->vt2, 0);
    return c;
}

M777CAMCTL *fn_1_524(M777CAMCTL *c, s16 del)
{
    if (c != 0) {
        c->vt = lbl_1_data_3C;
        c->vt2 = lbl_1_data_3C + 4;
        fn_1_13CAC(&c->vt2, 0);
        fn_1_18628(c, 0);
        if (c != 0) {
            lbl_1_bss_20 = 0;
        }
        if (del > 0) {
            fn_1_E7E0(c);
        }
    }
    return c;
}

/* Controller update: runs the current state function. */
void fn_1_5DC(register M777CAMCTL *c)
{
    asm {
        mr r3, c
        addi r12, c, 0x38
        bl __ptmf_scall
        nop
    }
    fn_1_F340(&c->cam, 1);
    fn_1_12E74(&c->cam2, 0, 1);
}

/* Listener: event 0 starts the intro move, event 2 the second one. */
void fn_1_630(M777CAMCTL *c, M777EVENT *ev)
{
    switch (ev->type) {
    case 0:
        fn_1_6A4(c);
        break;
    case 1:
        break;
    case 2:
        fn_1_83C(c);
        break;
    }
}

void fn_1_6A4(M777CAMCTL *c)
{
    M777PTMF tmp;

    fn_1_D50(c, &c->to, 3.0f);
    fn_1_140B0(1, 5, 0.0f);
    tmp = lbl_1_data_C;
    c->state = tmp;
}

void fn_1_734(M777CAMCTL *c)
{
    M777PTMF tmp;

    fn_1_A10(c, &lbl_1_rodata_40[1], &c->to, -1.0f);
    if (fn_1_E00(c)) {
        fn_1_140B0(1, 6, 0.0f);
        tmp = lbl_1_data_18;
        c->state = tmp;
    }
}

void fn_1_7E4(M777CAMCTL *c)
{
    M777POSE out;

    fn_1_A10(c, &lbl_1_rodata_40[1], &out, -1.0f);
    fn_1_10FD0(&c->cam, &out);
}

void fn_1_83C(M777CAMCTL *c)
{
    M777PTMF tmp;

    fn_1_D50(c, &lbl_1_rodata_40[2], 4.0f);
    fn_1_140B0(1, 5, 0.0f);
    tmp = lbl_1_data_24;
    c->state = tmp;
}

void fn_1_8D4(M777CAMCTL *c)
{
    M777PTMF tmp;

    fn_1_A10(c, &lbl_1_rodata_40[2], &c->to, 0.5f);
    if (fn_1_E00(c)) {
        fn_1_140B0(1, 6, 0.0f);
        tmp = lbl_1_data_30;
        c->state = tmp;
    }
}

void fn_1_984(M777CAMCTL *c)
{
    M777POSE cur;
    M777POSE tgt;

    fn_1_11070(&c->cam, &cur);
    fn_1_A10(c, &lbl_1_rodata_40[2], &tgt, 0.5f);
    fn_1_110D4(&c->cam, &cur, &tgt, 0.1f);
}

/* vector begin()/end()/ctor. */
#pragma dont_inline off

static void **M777Vec_Begin(M777VEC *v)
{
    void ***pd = &v->data;

    return *pd;
}

static void **M777Vec_End(M777VEC *v)
{
    void ***pd = &v->data;

    return *pd + v->count;
}

void M777Vec_Init(M777VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

/* vector<f32 *>: typed wrappers over the vector<void *> base (the cast is the second value temp). */
static void **M777Vec_RawBegin(M777VEC *v)
{
    return v->data;
}

static void **M777Vec_RawEnd(M777VEC *v)
{
    return v->data + v->count;
}

static f32 **M777FVec_Begin(M777VEC *v)
{
    return (f32 **)M777Vec_RawBegin(v);
}

static f32 **M777FVec_End(M777VEC *v)
{
    return (f32 **)M777Vec_RawEnd(v);
}

static void M777FVec_Dtor(M777VEC *v)
{
    if (v->data != 0) {
        void **d = v->data;

        fn_1_E7E0(d);
    }
}

static void M777FVec_Ctor(M777VEC *v)
{
    M777VEC *base = v;

    M777Vec_Init(base);
}

/* Builds the camera pose for target pose: with no collected nodes it is the target itself, otherwise
 * the pose is adjusted around the nodes. t < 0 derives the blend from the nearest node distance. */
void fn_1_A10(M777CAMCTL *c, M777POSE *target, M777POSE *out, f32 t)
{
    M777VIEW view;
    M777CAM tmpCam;
    M777VEC list;
    f32 blend;
    f32 ratio;
    f32 **first;

    M777FVec_Ctor(&list);
    list.count = 0;
    fn_1_1163C(&list, 0);
    if (list.count == 0) {
        out->pos = target->pos;
        out->rot = target->rot;
        M777FVec_Dtor(&list);
        return;
    }
    fn_1_10368(&view);
    fn_1_10474(&view, 1);
    view.biasY = 0.0f;
    if (t < 0.0f) {
        fn_1_1168(M777FVec_Begin(&list), M777FVec_End(&list), (M777CMP)fn_1_9F8);
        first = M777FVec_Begin(&list);
        ratio = **first / lbl_1_bss_18;
        if (ratio < 0.0f) {
            blend = 0.0f;
        } else if (ratio > 1.0f) {
            blend = 1.0f;
        } else {
            blend = ratio;
        }
        view.biasX = blend;
    } else {
        view.biasX = t;
    }
    fn_1_10FD0(&tmpCam, target);
    fn_1_F3F8(&tmpCam, &view, &list);
    fn_1_11070(&tmpCam, out);
    M777FVec_Dtor(&list);
}
#pragma dont_inline on

M777VEC *fn_1_C30(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

M777VEC *fn_1_CC4(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* Starts a tween of the controller camera from its current pose to the given pose over sec seconds. */
void fn_1_D50(M777CAMCTL *c, M777POSE *to, f32 sec)
{
    fn_1_11070(&c->cam, &c->from);
    c->to.pos = to->pos;
    c->to.rot = to->rot;
    fn_1_10FC(&c->tw, 0.0f, 1.0f, (s32)fn_1_1144(sec));
}

/* Advances the move (eased by 1 - cos); returns true once the tween has finished. */
#pragma dont_inline off
#pragma cplusplus on
inline f64 M777Sq(const f64 &x)
{
    return x * x;
}

extern "C" bool fn_1_E00(M777CAMCTL *c)
{
    f64 q;
    f64 pi;

    pi = fn_1_1130(1.0);
    q = M777Sq(1.0 - cos(pi * fn_1_FD8(&c->tw))) / 4.0;
    fn_1_110D4(&c->cam, &c->from, &c->to, q);
    fn_1_EF74(&c->cam);
    return c->tw.count > c->tw.limit;
}
#pragma cplusplus reset
#pragma dont_inline on

M777VEC *fn_1_F54(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **const *p = &thisP->data;

        if (*p != 0) {
            void ***q = &thisP->data;
            void **d = *q;

            fn_1_E7E0(d);
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* Tween step: returns the current value, advancing it while count <= limit. */
f32 fn_1_FD8(M777TWEEN *t)
{
    f32 val;
    f64 num;
    f64 rate;

    val = t->cur;
    if (t->count <= t->limit) {
        num = ++t->count;
        rate = num / (f64)(t->limit + 1);
        val = t->from * (1.0 - rate) + t->to * rate;
        t->cur = val;
    }
    return val;
}

void fn_1_10B8(M777TWEEN *t, f32 to, s32 mode)
{
    fn_1_10FC(t, t->cur, to, mode);
}

void fn_1_10FC(M777TWEEN *t, f32 from, f32 to, s32 limit)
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

/* Secondary-base thunks of the camera controller. */
asm void fn_1_1158(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_630
}

asm void fn_1_1160(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_524
}

#define M777_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }

/* Quicksort on an array of f32 pointers (n <= 20: selection sort), pivot offset cycles through bss_28. */
void fn_1_1168(f32 **first, f32 **last, M777CMP cmp)
{
    s32 n;
    f32 **piv;
    f32 **i;
    f32 **j;
    const s32 range = 5;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_1668(first, last, cmp);
            break;
        }
        if (lbl_1_bss_2C == 0) {
            lbl_1_bss_28 = -4;
            lbl_1_bss_2C = 1;
        }
        i = first + (n / 4 + lbl_1_bss_28 % range);
        if ((lbl_1_bss_28 = lbl_1_bss_28 + 1) >= 5) {
            lbl_1_bss_28 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_28 % range);
        if ((lbl_1_bss_28 = lbl_1_bss_28 + 1) >= 5) {
            lbl_1_bss_28 = -4;
        }
        piv = last - 1;
        fn_1_1548(i, j, piv, cmp);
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
            M777_SWAP(i, j);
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
                M777_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M777_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M777_SWAP(i, j);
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
                    M777_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_1168(first, i, cmp);
            first = i;
        } else {
            fn_1_1168(i, last, cmp);
            last = i;
        }
    }
}

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_1548(f32 **a, f32 **b, f32 **c, M777CMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M777_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M777_SWAP(a, b);
            }
            if ((u8)ac) {
                M777_SWAP(b, c);
            } else {
                M777_SWAP(a, c);
            }
        }
    }
}

/* Selection sort. */
void fn_1_1668(f32 **first, f32 **last, M777CMP cmp)
{
    f32 **end;
    f32 **i;
    f32 **min;
    f32 **m2;
    f32 **m3;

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
                M777_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Static constructor for four more tuning constants. */
void fn_1_1724(void)
{
    lbl_1_bss_10 = fn_1_354(5);
    lbl_1_bss_14 = fn_1_380(30);
    lbl_1_bss_18 = 5700.0f;
    lbl_1_bss_1C = 0.27240694f;
}

/* ---- Pad / COM stick input (CMgInput family), ripples ---- */

typedef struct M777Ctx_s {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ f32 time;
} M777CTX;

/* Stick input source: vt, player slot pointer, owner, side flag, pad number. The COM subclass adds
 * the motion-driven fields (+0x14..+0x20). */
#pragma cplusplus on /* for the bool member */
typedef struct M777Input_s {
    /* 0x00 */ void *vt;
    /* 0x04 */ s32 *a;
    /* 0x08 */ M777CTX *c;
    /* 0x0C */ bool side;
    /* 0x10 */ s32 pad;
    /* 0x14 */ s32 rep;
    /* 0x18 */ s32 wait;
    /* 0x1C */ f32 start;
    /* 0x20 */ s32 frames;
} M777INPUT;
#pragma cplusplus reset

/* COM controller: +4 points at the player object (player number, then the char motion wrapper). */
typedef struct M777Com_s {
    /* 0x00 */ void *vt;
    /* 0x04 */ s32 *owner;
    /* 0x08 */ M777CTX *c;
    /* 0x0C */ s32 idx;
    /* 0x10 */ f32 prev;
    /* 0x14 */ s32 rep;
    /* 0x18 */ s32 wait;
    /* 0x1C */ f32 start;
    /* 0x20 */ s32 frames;
} M777COM;

/* Table entry of COM stick behaviours (rodata_FC). */
typedef struct M777ComEnt_s {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ s32 reps;
    /* 0xC */ s32 secs;
} M777COMENT;

/* One expanding ripple: position, radius, alpha and alpha decay per frame. */
typedef struct M777Ripple_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ f32 alpha;
    /* 0x14 */ f32 fade;
} M777RIPPLE; /* size 0x18 */

/* Ripple manager (singleton in bss_54): at most 40 ripples. */
typedef struct M777RippleMgr_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M777MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ M777VEC vec;
} M777RIPPLEMGR;

extern u8 lbl_1_data_60[];
extern u8 lbl_1_data_74[];
extern u32 lbl_1_data_AC[];
extern u32 lbl_1_data_D0[];
extern M777PTMF lbl_1_data_A0;
extern M777COMENT lbl_1_rodata_FC[];
extern f32 lbl_1_rodata_1B0[2][3];
extern GXVtxDescList lbl_1_rodata_1C8[];
extern GXVtxAttrFmtList lbl_1_rodata_1E8[];
extern void *lbl_1_bss_50;
extern void *lbl_1_bss_54;

extern void fn_1_1D488(M777MODEL *m, s16 layer);
extern M777MODEL *fn_1_1AAE0(M777MODEL *m);
extern M777MODEL *fn_1_1AB34(M777MODEL *m, s16 del);
extern f32 fn_1_21D6C(f32 a, f32 b);
extern s32 fn_1_21CB0(s32 n);
extern f64 fn_1_3260(f64 x);
extern u32 fn_1_1D164(M777MODEL *m);
extern f32 fn_1_12330(M777CHAR *c);
extern f32 fn_1_122C4(M777CHAR *c);
extern void fn_1_2D58(M777VEC *v, void **pos, u32 n, void **val);
extern void fn_1_88B8(struct M777Fx_s *w, GXTexMapID a, u32 b, Mtx mtx);
extern void fn_1_D354(u32 id, s32 a, s32 b, s32 c, s32 d);
extern void **fn_1_2CC8(M777VEC *v, void **it);

/* Input constructor: picks the player slot with the larger player number as the stick owner. */
#pragma dont_inline off
#pragma cplusplus on
/* player number of a foot object (first member) */
inline s32 M777FootPlayer(s32 *foot)
{
    return *foot;
}

extern "C" M777INPUT *fn_1_1798(M777INPUT *p, s32 *a, s32 *b, M777CTX *c)
{
    p->vt = lbl_1_data_88;
    p->a = a;
    p->c = c;
    p->vt = lbl_1_data_74;
    p->side = M777FootPlayer(a) < M777FootPlayer(b);
    p->pad = GwPlayerConf[p->side ? M777FootPlayer(a) : M777FootPlayer(b)].padNo;
    return p;
}
#pragma cplusplus reset
#pragma dont_inline on

M777INPUT *fn_1_183C(M777INPUT *p, s16 del)
{
    if (p != 0) {
        p->vt = lbl_1_data_74;
        if (p != 0) {
            p->vt = lbl_1_data_88;
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/* Returns -1, 0 or +1 from the stick (main or sub stick depending on side). */
f32 fn_1_18A8(M777INPUT *p)
{
    f32 x;
    f32 r;

    x = p->side ? HuPadStkXf[p->pad] : HuPadSubStkXf[p->pad];
    if (0.0f == x) {
        r = 0.0f;
    } else {
        r = (x < 0.0f) ? -1.0f : 1.0f;
    }
    return r;
}

/* COM input constructor. */
M777COM *fn_1_1994(M777COM *p, s32 *owner, s32 *b, M777CTX *c)
{
    p->vt = lbl_1_data_88;
    p->owner = owner;
    p->c = c;
    p->vt = lbl_1_data_60;
    p->idx = ((u8)fn_1_208BC(b) ? 0 : 2) + fn_1_208E8(owner);
    p->prev = 0.0f;
    p->wait = 0;
    p->start = c->time;
    p->frames = 0;
    return p;
}

M777COM *fn_1_1A5C(M777COM *p, s16 del)
{
    if (p != 0) {
        p->vt = lbl_1_data_60;
        if (p != 0) {
            p->vt = lbl_1_data_88;
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void fn_1_1AC8(M777COM *p)
{
    p->prev = 0.0f;
    p->wait = 0;
    p->rep = 2;
    p->start = p->c->time;
    p->frames = 0;
}

/* COM stick: returns 0 while waiting, +-1 when pushing. Picks a new wait/repeat when the motion
 * crosses 24% of its length after having been past it. */
#pragma dont_inline off
inline s32 M777MaxI(s32 a, s32 b)
{
    (void)a; // MATCH HACK
    return (a < b) ? b : a;
}

f32 fn_1_1B00(M777COM *p)
{
    M777COMENT *e;
    s32 trig;
    f32 lim;
    f32 cur;
    s32 busy;
    f32 maxT;
    f32 half;
    f32 now;
    s32 wait;
    /* defined later in the original */
    extern f32 fn_1_12330(M777CHAR *c);
    extern f32 fn_1_122C4(M777CHAR *c);

    e = &lbl_1_rodata_FC[p->idx];
    p->frames = p->frames + 1;
    trig = 0;
    if (p->wait > 0) {
        if ((p->wait = p->wait - 1) == 0) {
            trig = 1;
        }
    }
    (void)trig; // MATCH HACK
    if (p->wait > 0) {
        return 0.0f;
    }
    lim = (lbl_1_bss_38 - p->start) / (f32)fn_1_380(e->secs);
    cur = (p->c->time - p->start) / (f32)p->frames;
    if (cur > lim) {
        return 0.0f;
    }
    busy = (fn_1_1D164((M777MODEL *)((u8 *)p->owner + 4)) & 0x40000001) != 0;
    if ((u8)busy) {
        return 1.0f;
    }
    maxT = fn_1_12330((M777CHAR *)((u8 *)p->owner + 4));
    half = 0.24 * maxT;
    now = fn_1_122C4((M777CHAR *)((u8 *)p->owner + 4));
    if (p->prev > half && now <= half) {
        if ((p->rep = p->rep - 1) <= 0) {
            wait = (s32)fn_1_1144(fn_1_21D6C(e->lo, e->hi));
            p->wait = wait;
            p->rep = M777MaxI(fn_1_21CB0(e->reps), 1);
            p->prev = half;
            return 0.0f;
        }
    }
    p->prev = now;
    return (f32)((now <= maxT / 2.0f) ? 1 : -1);
}
#pragma dont_inline on

/* Static constructor for the last block of tuning constants. */
void fn_1_1E28(void)
{
    lbl_1_bss_30 = fn_1_354(5);
    lbl_1_bss_34 = 0x708;
    lbl_1_bss_38 = 5700.0f;
    lbl_1_bss_3C = 0.27240694f;
}

/* Ripple constructor: unit alpha, random fade time of 2..3 s. */
M777RIPPLE *fn_1_1E98(M777RIPPLE *r, Vec *pos, f32 radius)
{
    r->pos = *pos;
    r->radius = radius;
    r->alpha = 1.0f;
    r->fade = 1.0 / fn_1_1144(fn_1_21D6C(2.0f, 3.0f));
    return r;
}

/* Grows the ripple, fades it out, returns true when it is gone. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" bool fn_1_1F3C(M777RIPPLE *r)
{
    f32 dir;

    if (0.0f == r->radius) {
        dir = 0.0f;
    } else {
        dir = (r->radius < 0.0f) ? -1.0f : 1.0f;
    }
    r->radius = r->radius + dir * fn_1_3260(2.5);
    r->alpha = r->alpha - r->fade;
    return r->alpha <= 0.0f;
}
#pragma cplusplus reset
#pragma dont_inline on

M777RIPPLEMGR *fn_1_2038(M777RIPPLEMGR *m)
{
    M777RIPPLEMGR *b;
    M777VEC *v1;
    M777VEC *v2;
    M777VEC *v3;

    lbl_1_bss_54 = m;
    b = m;
    fn_1_1854C(b, 6);
    fn_1_1AAE0(&b->model);
    b->vt = lbl_1_data_D0;
    b->vt2 = lbl_1_data_D0 + 4;
    m->vt = lbl_1_data_AC;
    m->vt2 = lbl_1_data_AC + 4;
    v1 = &m->vec;
    v2 = v1;
    v3 = v2;
    v3->unk0 = 0;
    v3->count = 0;
    v3->data = 0;
    fn_1_1D488(&m->model, 6);
    return m;
}

#pragma dont_inline off

/* allocator deallocate of the vector storage */
inline void M777Vec_Dealloc(M777VEC *v)
{
    void ***qq = &v->data;
    void **dd = *qq;

    fn_1_E7E0(dd);
}

/* ~vector: three nested destructor levels, the innermost frees the storage */
inline void M777Vec_Dtor(M777VEC *v)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void **const *pp = &v->data;

                if (*pp != 0) {
                    M777Vec_Dealloc(v);
                }
            }
        }
    }
}

M777RIPPLEMGR *fn_1_20F8(M777RIPPLEMGR *m, s16 del)
{
    void **p;

    if (m != 0) {
        m->vt = lbl_1_data_AC;
        m->vt2 = lbl_1_data_AC + 4;
        if (&m->vec != 0) {
            for (p = M777Vec_Begin(&m->vec); p != M777Vec_End(&m->vec);) {
                fn_1_E7E0(*p++);
            }
            m->vec.count = 0;
            M777Vec_Dtor(&m->vec);
        }
        if (m != 0) {
            m->vt = lbl_1_data_D0;
            m->vt2 = lbl_1_data_D0 + 4;
            fn_1_1AB34(&m->model, 0);
            fn_1_18628(m, 0);
        }
        if (m != 0) {
            lbl_1_bss_54 = 0;
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

#pragma dont_inline on

/* Spawns a ripple at pos (up to 40 live ones). */
u8 fn_1_2254(Vec *pos, f32 radius)
{
    M777RIPPLEMGR *m;
    M777RIPPLEMGR *mgr;
    M777RIPPLE *r;
    M777RIPPLE *rp;
    M777RIPPLE *c1;
    u32 n;
    M777RIPPLE *c2;
    M777RIPPLE *c3;
    void **end;
    void ***pd;

    m = lbl_1_bss_54;
    mgr = m;
    if (mgr == 0) {
        return 0;
    }
    n = mgr->vec.count;
    if (n >= 40) {
        return 0;
    }
    r = fn_1_E6E0(sizeof(M777RIPPLE));
    if (r != 0) {
        c1 = r;
        c1->pos = *pos;
        c1->radius = radius;
        c1->alpha = 1.0f;
        c1->fade = 1.0 / fn_1_1144(fn_1_21D6C(2.0f, 3.0f));
        c2 = c1;
        c3 = c2;
        r = c3;
    }
    rp = r;
    pd = &mgr->vec.data;
    end = *pd + mgr->vec.count;
    fn_1_2D58(&mgr->vec, end, 1, (void **)&rp);
    return 1;
}

#pragma dont_inline off

/* Updates every ripple, removing the finished ones. */
inline void **M777Vec_Erase(M777VEC *v, void **pos)
{
    return fn_1_2CC8(v, pos);
}

/* typed vector<Ripple *>::erase over the base (the cast is the second value temp) */
inline M777RIPPLE **M777RippleVec_Erase(M777VEC *v, void **pos)
{
    return (M777RIPPLE **)M777Vec_Erase(v, pos);
}

void fn_1_2378(M777RIPPLEMGR *m)
{
    void **p;

    if (m->vec.count != 0) {
        for (p = M777Vec_Begin(&m->vec); p != M777Vec_End(&m->vec); p++) {
            if (fn_1_1F3C((M777RIPPLE *)*p)) {
                fn_1_E7E0(*p);
                p = (void **)(M777RippleVec_Erase(&m->vec, p) - 1);
            }
        }
    }
}

/* for_each(first, last, mem_fun(pmf)) */
#pragma cplusplus on
class M777PtmfObj {};
typedef void (M777PtmfObj::*M777PTMFN0)();

/* mem_fun-style functor around a member function pointer */
struct M777MemFun {
    M777PTMF pmf;
    M777MemFun(M777PTMF f) : pmf(f) {}
    void operator()(M777PtmfObj *obj) const { (obj->*(*(M777PTMFN0 *)&pmf))(); }
};

inline M777MemFun M777MemFunOf(M777PTMF f)
{
    return M777MemFun(f);
}

inline M777MemFun M777ForEach(M777PtmfObj **first, M777PtmfObj **last, M777MemFun f)
{
    for (; first != last; ++first) {
        f(*first);
    }
    return f;
}

/* the effect singleton and the typed vector<Ripple *> accessors */
inline void *M777FxInstance(void)
{
    return lbl_1_bss_50;
}

inline u32 M777RippleVec_Size(M777VEC *v)
{
    return v->count;
}

/* vector<void *> base: storage reference, begin, end; vector<Ripple *> casts them */
inline void **&M777VecBase_Storage(M777VEC *v)
{
    return v->data;
}

inline void **M777VecBase_Begin(M777VEC *v)
{
    return M777VecBase_Storage(v);
}

inline void **M777VecBase_End(M777VEC *v)
{
    return M777VecBase_Storage(v) + v->count;
}

inline M777PtmfObj **M777RippleVec_Begin(M777VEC *v)
{
    return (M777PtmfObj **)M777VecBase_Begin(v);
}

inline M777PtmfObj **M777RippleVec_End(M777VEC *v)
{
    return (M777PtmfObj **)M777VecBase_End(v);
}

#pragma cplusplus reset

/* Draws the ripples as quads with an indirect (warp) texture stage. */
void fn_1_24E0(M777RIPPLEMGR *m, Mtx mtx)
{
    void *w;

    if (m->vec.count != 0) {
        w = M777FxInstance();
        if (w != 0) {
            GXLoadPosMtxImm(mtx, 0);
            GXSetNumChans(1);
            GXSetChanCtrl(4, 0, 1, 1, 0, 0, 2);
            fn_1_88B8(w, 0, 30, mtx);
            fn_1_D354(0x9B0015, 0, 1, 0, 0);
            fn_1_D354(0x9B0014, 0, 2, 0, 0);
            GXSetNumTexGens(2);
            GXSetTexCoordGen2(0, 0, 0, 30, 0, 125);
            GXSetTexCoordGen2(1, 1, 4, 60, 0, 125);
            GXSetIndTexMtx(1, lbl_1_rodata_1B0, 0);
            GXSetNumIndStages(1);
            GXSetIndTexOrder(0, 1, 1);
            GXSetIndTexCoordScale(0, 0, 0);
            GXSetNumTevStages(2);
            GXSetTevIndWarp(0, 0, 1, 0, 1);
            GXSetTevOrder(0, 0, 0, 255);
            GXSetTevColorIn(0, 15, 15, 15, 8);
            GXSetTevColorOp(0, 0, 0, 0, 1, 0);
            GXSetTevAlphaIn(0, 7, 4, 7, 7);
            GXSetTevAlphaOp(0, 0, 0, 0, 0, 0);
            GXSetTevOrder(1, 1, 2, 4);
            GXSetTevColorIn(1, 15, 10, 11, 0);
            GXSetTevColorOp(1, 0, 0, 0, 1, 0);
            GXSetTevAlphaIn(1, 7, 4, 5, 7);
            GXSetTevAlphaOp(1, 0, 0, 1, 1, 0);
            GXSetCullMode(0);
            GXSetColorUpdate(1);
            GXSetAlphaUpdate(0);
            GXSetZCompLoc(1);
            GXSetZMode(1, 1, 0);
            GXSetAlphaCompare(4, 0, 0, 3, 255);
            GXSetBlendMode(1, 4, 5, 5);
            GXClearVtxDesc();
            GXSetVtxDescv(lbl_1_rodata_1C8);
            GXSetVtxAttrFmtv(0, lbl_1_rodata_1E8);
            GXBegin(0x80, 0, M777RippleVec_Size(&m->vec) * 4);
            M777ForEach(M777RippleVec_Begin(&m->vec), M777RippleVec_End(&m->vec), M777MemFunOf(lbl_1_data_A0));
            GXSetTevDirect(0);
            GXSetNumIndStages(0);
        }
    }
}

/* Draws one ripple quad (alpha fades with the ripple). */
void fn_1_28C8(M777RIPPLE *r)
{
    f32 x0;
    f32 x1;
    f32 z0;
    f32 z1;
    f32 y;
    s32 a;
    u32 col;

    x0 = r->pos.x - 0.2 * r->radius;
    x1 = r->pos.x + 0.8 * r->radius;
    z0 = r->pos.z - 0.2 * r->radius;
    z1 = r->pos.z + 0.2 * r->radius;
    y = r->pos.y;
    a = 128.0f * r->alpha;
    col = (a & 0xFF) | 0xFFFFFF00;
    GXWGFifo.f32 = x0;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z0;
    GXWGFifo.u32 = col;
    GXWGFifo.u8 = 0;
    GXWGFifo.u8 = 0;
    GXWGFifo.f32 = x1;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z0;
    GXWGFifo.u32 = 0xFFFF00;
    GXWGFifo.u8 = 1;
    GXWGFifo.u8 = 0;
    GXWGFifo.f32 = x1;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z1;
    GXWGFifo.u32 = 0xFFFF00;
    GXWGFifo.u8 = 1;
    GXWGFifo.u8 = 1;
    GXWGFifo.f32 = x0;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z1;
    GXWGFifo.u32 = col;
    GXWGFifo.u8 = 0;
    GXWGFifo.u8 = 1;
}

M777VEC *fn_1_2AD4(M777VEC *v, s16 del)
{
    void **p;

    if (v != 0) {
        for (p = M777Vec_Begin(v); p != M777Vec_End(v);) {
            fn_1_E7E0(*p++);
        }
        v->count = 0;
        M777Vec_Dtor(v);
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

#pragma dont_inline on

M777VEC *fn_1_2BA8(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

M777VEC *fn_1_2C3C(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* vector::erase(it): shifts the tail down and returns it. */
#pragma dont_inline off
void **fn_1_2CC8(M777VEC *v, void **it)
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


/* ===== Slice 0x2D58-0x5BD8, part 1 ===== */

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

#define M777_VEC_MAX 0x3FFFFFFF

#pragma dont_inline off

static u32 M777Vec_AllocMax(void)
{
    return M777_VEC_MAX;
}

static u32 M777Vec_MaxSize2(M777VEC *vec)
{
    return M777Vec_AllocMax();
}

static u32 M777Vec_MaxSize(M777VEC *vec)
{
    return M777Vec_MaxSize2(vec);
}

static u32 M777Vec_Capacity(M777VEC *vec)
{
    return vec->unk0;
}

static void **M777Vec_EndB(M777VEC *vec)
{
    void ***p = &vec->data;

    return *p + vec->count;
}

static void **M777Vec_CopyBackward(void **first, void **last, void **result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void M777Vec_Fill(void **dst, s32 n, void **val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

/* std::vector<void *>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_2D58(M777VEC *vec, void **volatile pos, u32 n, void **volatile val)
{
    u32 cap;
    void **vl;
    void **old;
    void **end;
    void **src;
    void **src2;
    u32 max;
    s32 idx;
    void **dst;
    void **fill;
    void **d;
    void **d2;
    u32 k;
    volatile u32 elemsAfter;
    volatile u32 newCount;
    void ***volatile apd;
    M777VEC *volatile av;
    void **volatile ap2;
    void **volatile ap;
    volatile u32 kk;
    void **volatile nd;
    void **volatile oldEnd;
    void **volatile nd2;
    void **volatile bs;
    void **volatile bd;

    if (n == 0) {
        return;
    }
    {
        M777VEC *volatile vt = vec;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M777VEC *volatile cv = vec;
        volatile u32 vcap = cv->unk0;

        if (vec->count + n <= vcap) {
            {
                void ***volatile epd = &vec->data;
                void **volatile ev = *epd + vec->count;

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
        void ***volatile bpd = &vec->data;
        void **volatile bv = *bpd;

        idx = pos - bv;
    }
    {
        void ***volatile opd = &vec->data;

        old = *opd;
    }
    newCount = vec->count + n;
    {
        M777VEC *volatile ca = vec;
        M777VEC *volatile cb;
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
        M777VEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_E6E0(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    ap2 = ap;
    *apd = ap2;
    kk = n;
    {
        void ***volatile fpd = &vec->data;

        fill = *fpd + idx;
    }
    while (kk != 0) {
        *fill = *val;
        fill++;
        kk--;
    }
    if (old != 0) {
        {
            void ***volatile pd = &vec->data;

            nd = *pd;
        }
        d = nd;
        for (src = old; src < old + idx;) {
            *d = *src;
            src++;
            d++;
        }
        {
            void ***volatile pd2 = &vec->data;

            nd2 = *pd2 + idx + n;
        }
        oldEnd = old + vec->count;
        d2 = nd2;
        for (src2 = old + idx; src2 < oldEnd;) {
            *d2 = *src2;
            src2++;
            d2++;
        }
        fn_1_E7E0(old);
    }
    vec->count = newCount;
    {
        M777VEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

extern s32 lbl_1_bss_40;
extern s32 lbl_1_bss_44;
extern f32 lbl_1_bss_48;
extern f32 lbl_1_bss_4C;
extern s32 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_6C;
extern s32 lbl_1_bss_70;
extern f32 lbl_1_bss_74;
extern f32 lbl_1_bss_78;
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90;
extern s32 lbl_1_bss_98;
extern s32 lbl_1_bss_9C;
extern f32 lbl_1_bss_A0;
extern f32 lbl_1_bss_A4;

#pragma dont_inline on

/* Static constructor: 5 min / 30 s in frames, a distance scale and its factor. */
void fn_1_3110(void)
{
    lbl_1_bss_40 = fn_1_354(5);
    lbl_1_bss_44 = fn_1_380(30);
    lbl_1_bss_48 = 5700.0f;
    lbl_1_bss_4C = 0.27240694f;
}

/* Base of the ripple manager: node, vt at +8, a model at +0x10. */
M777RIPPLEMGR *fn_1_3184(M777RIPPLEMGR *m, s16 del)
{
    if (m != 0) {
        m->vt = lbl_1_data_D0;
        m->vt2 = lbl_1_data_D0 + 4;
        fn_1_1AB34(&m->model, 0);
        fn_1_18628(m, 0);
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

f64 fn_1_3260(f64 x)
{
    f64 t = 100.0 * x;

    return (1.0 / 60.0) * t;
}

/* Adjustor thunks of the ripple manager (secondary base at +0x10). */
asm void fn_1_3294(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_3184
}

asm void fn_1_329C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_24E0
}

asm void fn_1_32A4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_20F8
}

extern void fn_1_D06C(void);
extern void fn_1_D0EC(void);
extern void fn_1_D188(u32 *ids, s32 n);
extern u32 lbl_1_rodata_258[4];

/* Loader helper (singleton in bss_5C): preloads the four sound/sprite ids. */
void *fn_1_32AC(void *p)
{
    lbl_1_bss_5C = p;
    fn_1_D06C();
    fn_1_D188(lbl_1_rodata_258, 4);
    return p;
}

void *fn_1_32F8(void *p, s16 del)
{
    if (p != 0) {
        fn_1_D0EC();
        if (p != 0) {
            lbl_1_bss_5C = 0;
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

extern M777CAMCTL *fn_1_388(M777CAMCTL *p);
struct M777Stage_s;
extern struct M777Stage_s *fn_1_3D54(struct M777Stage_s *p);
extern struct M777Fx_s *fn_1_80D8(struct M777Fx_s *p);
extern M777RIPPLEMGR *fn_1_2038(M777RIPPLEMGR *p);

/* Creates the camera controller (registers itself in bss_20). */
void fn_1_3360(void *unused)
{
    void *p = fn_1_E6E0(0xB8);

    if (p != 0) {
        p = fn_1_388(p);
    }
}

/* Creates the stage object (bss_58) and the object at fn_1_80D8. */
void fn_1_33A4(void *unused)
{
    void *a = fn_1_E6E0(0x30);
    void *b;

    if (a != 0) {
        a = fn_1_3D54(a);
    }
    b = fn_1_E6E0(0x138);
    if (b != 0) {
        b = fn_1_80D8(b);
    }
}

/* Creates the ripple manager (bss_54). */
void fn_1_3410(void *unused)
{
    M777RIPPLEMGR *p = fn_1_E6E0(0x24);

    if (p != 0) {
        p = fn_1_2038(p);
    }
}

/* ---- The game object (size 0x370): base game, script thread, event listener, state ---- */

typedef struct M777CTimer_s {
    /* 0x0 */ void *timer;
} M777CTIMER;

/* State object owned by the game (size 0x48). */
typedef struct M777State_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ u8 container[0x30];
    /* 0x34 */ s32 preTimer; /* frames before the countdown timer is shown */
    /* 0x38 */ M777CTIMER timer;
    /* 0x3C */ void *helper; /* loader helper (fn_1_32AC) */
    /* 0x40 */ s32 busy; /* camera moves in progress */
    /* 0x44 */ u8 over; /* game-over event received */
} M777STATE;

typedef struct M777Thread_s {
    /* 0x000 */ void *vt;
    /* 0x004 */ u8 pad[0x334];
} M777THREAD2; /* size 0x338 */

typedef struct M777Main_s {
    /* 0x000 */ M777GAME base;
    /* 0x030 */ M777THREAD2 thread;
    /* 0x368 */ void *listener;
    /* 0x36C */ M777STATE *state;
} M777MAIN; /* size 0x370 */

typedef struct M777StateHolder_s {
    /* 0x0 */ M777STATE *state;
} M777STATEHOLDER;

extern u32 lbl_1_data_128[];

extern void *fn_1_247C8(M777THREAD2 *t, u32 stackSize);
extern void *fn_1_24844(M777THREAD2 *t, s16 del);
extern void *fn_1_248F0(M777THREAD2 *t, void *arg);
extern void *fn_1_24974(M777THREAD2 *t, s32 arg);
extern void *fn_1_13564(void *p);
extern void *fn_1_18694(void *p);
extern void *fn_1_187A4(void *p, s16 del);
extern void *fn_1_24E70(M777CTIMER *t, s32 kind);
extern void fn_1_24F08(M777CTIMER *t, s16 del);
extern void fn_1_24F5C(M777CTIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern void fn_1_25104(M777CTIMER *t, s32 mode);
extern void fn_1_251B8(M777CTIMER *t);
extern u8 fn_1_25250(M777CTIMER *t);
extern M777GAME *fn_1_1B784(M777GAME *game);
extern M777GAME *fn_1_1B808(M777GAME *game, s16 del);
extern void fn_1_21C58(u32 seed);
extern void fn_1_A71C(s32 a);
extern void fn_1_1373C(void);
extern void fn_1_18C58(void);
extern u8 fn_1_1BDC4(void);
extern void fn_1_1BE40(void);
extern void fn_1_1BD04(void);
extern void fn_1_1BD64(void);
extern void fn_1_1C0A0(void);
extern void fn_1_1C0F8(void);
extern int fn_1_A63C(int seId);
extern void fn_1_A68C(s32 a, s32 b, f32 x, f32 y);
extern void fn_1_3454(void *unused);
extern void fn_1_3A74(M777MAIN *g);
extern u8 fn_1_39E8(M777MAIN *g);

/* Game constructor: base game, script thread (32 KB stack), event listener and the state object. */
M777MAIN *fn_1_34D0(M777MAIN *g)
{
    M777STATE *p28;
    M777STATE *p27;
    M777STATE *p29;
    M777STATE *p30;

    fn_1_1B784(&g->base);
    fn_1_247C8(&g->thread, 0x8000);
    fn_1_13C90(&g->listener);
    g->base.vt = (M777GAMEVT *)lbl_1_data_128;
    g->thread.vt = lbl_1_data_128 + 6;
    g->listener = lbl_1_data_128 + 10;
    p29 = fn_1_E6E0(sizeof(M777STATE));
    if (p29 != 0) {
        p30 = p29;
        fn_1_13564(p30);
        fn_1_18694(p30->container);
        p30->preTimer = lbl_1_bss_6C - lbl_1_bss_70;
        fn_1_24E70(&p30->timer, 0);
        fn_1_32AC(&p30->helper);
        p30->busy = 0;
        p30->over = 0;
        fn_1_24F5C(&p30->timer, lbl_1_bss_70, 0, 0);
        p27 = p30;
        p29 = p27;
    }
    p28 = p29;
    g->state = p28;
    fn_1_13D98(&g->listener, 0);
    fn_1_13D98(&g->listener, 1);
    return g;
}

/* Game destructor. */
M777MAIN *fn_1_3600(M777MAIN *g, s16 del)
{
    M777STATE *st;

    if (g != 0) {
        g->base.vt = (M777GAMEVT *)lbl_1_data_128;
        g->thread.vt = lbl_1_data_128 + 6;
        g->listener = lbl_1_data_128 + 10;
        if (&g->state != 0) {
            st = g->state;
            if (st != 0) {
                fn_1_32F8(&st->helper, -1);
                fn_1_24F08(&st->timer, -1);
                fn_1_187A4(st->container, -1);
                fn_1_13638(st, -1);
                fn_1_E7E0(st);
            }
        }
        fn_1_13CAC(&g->listener, 0);
        fn_1_24844(&g->thread, 0);
        fn_1_1B808(&g->base, 0);
        if (del > 0) {
            fn_1_E7E0(g);
        }
    }
    return g;
}

/* Game init: seed the RNG, build the camera, stage, ripples, start the BGM-less setup. */
void fn_1_36F4(M777MAIN *g)
{
    M777STATE *st;
    void **h;

    fn_1_21C58(OSGetTick());
    st = g->state;
    h = &st->helper;
    fn_1_3360(h);
    fn_1_33A4(h);
    fn_1_3410(h);
    fn_1_3454(h);
    fn_1_A71C(0);
    fn_1_A68C(0x68, 0x7F, 8010.0f, 175.0f);
}

/* Game update: resume the script thread, then update the engine objects. */
void fn_1_3788(M777MAIN *g)
{
    fn_1_248F0(&g->thread, 0);
    fn_1_1373C();
    fn_1_18C58();
}

/* Event listener: type 2 = game over, 5 = camera move started, 6 = camera move done. */
void fn_1_37C4(M777MAIN *g, M777EVENT *ev)
{
    M777STATE *st;
    M777STATE *st2;
    s32 *busy;

    st = g->state;
    busy = &st->busy;
    switch (ev->type) {
        case 2:
            st2 = g->state;
            st2->over = 1;
            break;
        case 5:
            *busy = *busy + 1;
            break;
        case 6:
            if ((*busy -= 1) < 0) {
                *busy = 0;
            }
            break;
    }
}

/* Waits (one frame at a time) until the message is gone and no camera move is running. */
#pragma dont_inline off
inline M777STATE *M777MainState(M777MAIN *g)
{
    return g->state;
}

void fn_1_3A74(M777MAIN *g)
{
    while (!fn_1_1BDC4()) {
        fn_1_24974(&g->thread, 0);
    }
    while (M777MainState(g)->busy > 0) {
        fn_1_24974(&g->thread, 0);
    }
}
#pragma dont_inline on

/* True when the countdown timer ended (sends event 3) or the game-over event arrived. */
u8 fn_1_39E8(M777MAIN *g)
{
    u8 done;
    u8 ret;
    M777STATE *st2;
    M777STATE *st;

    st = g->state;
    done = fn_1_25250(&st->timer);
    if (done) {
        fn_1_140B0(0, 3, 0.0f);
    }
    ret = 1;
    if (!done) {
        st2 = g->state;
        if (!st2->over) {
            ret = 0;
        }
    }
    return ret;
}

/* The game script, run on the CThread (one resume per frame). */
void fn_1_3854(M777MAIN *g)
{
    s32 *pre;
    M777CTIMER *timer;
    u8 start;
    M777STATE *st3;
    s32 jingle;
    int bgm;
    M777STATE *st1;
    M777STATE *st2;
    int se;

    st1 = g->state;
    pre = &st1->preTimer;
    st2 = g->state;
    timer = &st2->timer;
    se = fn_1_A63C(0x784);
    fn_1_1C0A0();
    while ((u8)WipeStatGet()) {
        fn_1_24974(&g->thread, 0);
    }
    fn_1_140B0(0, 0, 0.0f);
    fn_1_3A74(g);
    bgm = HuAudBGMPlay(0x3C);
    fn_1_1BD04();
    fn_1_3A74(g);
    fn_1_140B0(0, 1, 0.0f);
    while (!fn_1_39E8(g)) {
        start = 0;
        if (*pre > 0) {
            if ((*pre -= 1) == 0) {
                start = 1;
            }
        }
        if (start) {
            fn_1_25104(timer, 1);
        }
        fn_1_24974(&g->thread, 0);
    }
    if (*pre <= 0) {
        fn_1_251B8(timer);
    }
    fn_1_1BD64();
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_3A74(g);
    fn_1_140B0(0, 4, 0.0f);
    fn_1_1BE40();
    st3 = g->state;
    if (st3->over) {
        jingle = 0x68;
    } else {
        jingle = 0x6A;
    }
    HuAudJinglePlay(jingle);
    fn_1_3A74(g);
    fn_1_1C0F8();
    for (;;) {
        fn_1_24974(&g->thread, -1);
    }
}

/* Destructor of the holder that owns the state object. */
M777STATEHOLDER *fn_1_3AE4(M777STATEHOLDER *h, s16 del)
{
    M777STATE *st;

    if (h != 0) {
        st = h->state;
        if (st != 0) {
            fn_1_32F8(&st->helper, -1);
            fn_1_24F08(&st->timer, -1);
            fn_1_187A4(st->container, -1);
            fn_1_13638(st, -1);
            fn_1_E7E0(st);
        }
        if (del > 0) {
            fn_1_E7E0(h);
        }
    }
    return h;
}

/* Static constructor: message and result timings, 5 min / 30 s, distance scale and factor. */
void fn_1_3B7C(void)
{
    lbl_1_bss_60 = fn_1_380(2);
    lbl_1_bss_64 = (s32)fn_1_2CC(3.5);
    lbl_1_bss_68 = (s32)fn_1_2CC(3.5);
    lbl_1_bss_6C = fn_1_354(5);
    lbl_1_bss_70 = fn_1_380(30);
    lbl_1_bss_74 = 5700.0f;
    lbl_1_bss_78 = 0.27240694f;
}

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_3C54(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_3854
}

asm void fn_1_3C5C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_3600
}

asm void fn_1_3C64(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_37C4
}

asm void fn_1_3C6C(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_3600
}

/* Module entry: creates the game object and its object manager. */
void ObjectSetup(void)
{
    M777MAIN *g;
    M777MAIN *g2;

    g = fn_1_E6E0(sizeof(M777MAIN));
    if (g != 0) {
        g = fn_1_34D0(g);
    }
    g2 = g;
    fn_1_1B910(&g2->base, 1, 0x2000);
}

void fn_1_3CD4(void)
{
    lbl_1_bss_88 = fn_1_380(2);
    lbl_1_bss_8C = (s32)fn_1_2CC(3.5);
    lbl_1_bss_90 = (s32)fn_1_2CC(3.5);
}

/* ---- Stage object (singleton bss_58): eleven models, the shadow, a scroll time ---- */

typedef struct M777Stage_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *vt2; /* listener */
    /* 0x14 */ M777MODEL m[11];
    /* 0x2C */ f32 time;
} M777STAGE; /* size 0x30 */

extern u32 lbl_1_data_174[];
extern char lbl_1_data_168[];
extern Vec lbl_1_rodata_2A8;
extern Vec lbl_1_rodata_2B4;
extern Vec lbl_1_rodata_318;
extern f32 lbl_1_rodata_2C0;
extern void *lbl_1_bss_58;

extern void fn_1_1E250(M777MODEL *m, f32 b, u8 a);
extern s32 fn_1_1D5AC(M777MODEL *m, u8 dynamicF);
extern s16 fn_1_1D544(M777MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
extern void fn_1_1D3C0(M777MODEL *m, Vec *v);
extern void fn_1_1D408(M777MODEL *m, f32 s);
extern void fn_1_1D450(M777MODEL *m, f32 tpLvl);
extern void fn_1_1D214(M777MODEL *m, Vec *v);
extern void fn_1_1D334(M777MODEL *m, f32 y);
extern void fn_1_1D12C(M777MODEL *m, u32 attr);
s16 fn_1_1D0AC(M777MODEL *m, s16 id);
extern void *fn_1_22BD8(void *s, u16 camBit, Vec *dir, f32 fovDeg);
extern void fn_1_22EAC(void *s, u8 lowRes);
extern void fn_1_23A90(s32 a);
extern f64 fn_1_455C(f64 x);
extern Vec *fn_1_5BC(u8 *src, Vec *dst);

M777STAGE *fn_1_3D54(M777STAGE *s)
{
    Vec scale;
    Vec ofs;
    Vec dir;
    Vec pos;
    GXColor color;
    s32 n;
    void *sh;
    void *sh2;
    void *shadow;

    lbl_1_bss_58 = s;
    fn_1_1854C(s, 3);
    fn_1_13C90(&s->vt2);
    s->vt = lbl_1_data_174;
    s->vt2 = lbl_1_data_174 + 4;
    fn_1_1CC48(&s->m[0], 0x9B0000);
    fn_1_1CC48(&s->m[1], 0x9B0001);
    fn_1_1CC48(&s->m[2], 0x9B000A);
    fn_1_1CC48(&s->m[3], 0x9B0002);
    fn_1_1CC48(&s->m[4], 0x9B0003);
    fn_1_1CC48(&s->m[5], 0x9B0004);
    fn_1_1CC48(&s->m[6], 0x9B0005);
    fn_1_1CC48(&s->m[7], 0x9B0006);
    fn_1_1CC48(&s->m[8], 0x9B0007);
    fn_1_1CC48(&s->m[9], 0x9B0008);
    fn_1_1CC48(&s->m[10], 0x9B0009);
    s->time = lbl_1_rodata_2C0;
    fn_1_1D488(&s->m[0], 6);
    fn_1_1D0F4(&s->m[0], 0x4000);
    fn_1_1D0F4(&s->m[0], 0x40000001);
    fn_1_1D488(&s->m[1], 0);
    fn_1_1D0F4(&s->m[1], 0x4000);
    fn_1_1D0F4(&s->m[1], 0x40000001);
    fn_1_1D488(&s->m[2], 1);
    fn_1_1D0F4(&s->m[2], 0x4000);
    fn_1_1D0F4(&s->m[2], 0x40000001);
    fn_1_1E250(&s->m[2], 0.6666667f, 1);
    fn_1_1D488(&s->m[3], 5);
    fn_1_1D408(&s->m[3], 3.5f);
    scale = lbl_1_rodata_2A8;
    fn_1_1D488(&s->m[4], 2);
    fn_1_1D3C0(&s->m[4], &scale);
    fn_1_1D450(&s->m[4], 0.2f);
    fn_1_1D0F4(&s->m[4], 0x400000);
    ofs = lbl_1_rodata_2B4;
    ofs.y = 100.0f;
    fn_1_1D214(&s->m[5], &ofs);
    fn_1_1D488(&s->m[5], 3);
    fn_1_1D0F4(&s->m[5], 0x400000);
    fn_1_1D450(&s->m[5], 0.4f);
    fn_1_1D488(&s->m[6], 6);
    fn_1_1D0F4(&s->m[6], 0x4000);
    fn_1_1D0F4(&s->m[6], 0x40000040);
    fn_1_1D488(&s->m[7], 0);
    fn_1_1D0F4(&s->m[7], 0x40000001);
    fn_1_1D0F4(&s->m[7], 0x4000);
    fn_1_1D488(&s->m[8], 0);
    fn_1_1D0F4(&s->m[8], 0x40000001);
    fn_1_1D0F4(&s->m[8], 0x4000);
    fn_1_1D488(&s->m[9], 0);
    fn_1_1D0F4(&s->m[9], 0x40000001);
    fn_1_1D0F4(&s->m[9], 0x4000);
    fn_1_1D488(&s->m[10], 6);
    fn_1_1D0F4(&s->m[10], 0x4000);
    fn_1_1D0F4(&s->m[10], 0x40000002);
    n = fn_1_1D5AC(&s->m[0], 0);
    if (n <= 0) {
        return s;
    }
    fn_1_1D544(&s->m[0], lbl_1_data_168, &pos, &dir, &color);
    sh = fn_1_E6E0(0x1C4);
    if (sh != 0) {
        sh = fn_1_22BD8(sh, 1, &dir, 5.0f);
    }
    shadow = sh;
    fn_1_22EAC(shadow, 1);
    fn_1_23A90(0);
    fn_1_13D98(&s->vt2, 0);
    return s;
}

M777STAGE *fn_1_415C(M777STAGE *s, s16 del)
{
    if (s != 0) {
        s->vt = lbl_1_data_174;
        s->vt2 = lbl_1_data_174 + 4;
        if (&s->m[10] != 0) {
            if (&s->m[10] != 0) {
                fn_1_1D0AC(&s->m[10], -1);
            }
        }
        if (&s->m[9] != 0) {
            if (&s->m[9] != 0) {
                fn_1_1D0AC(&s->m[9], -1);
            }
        }
        if (&s->m[8] != 0) {
            if (&s->m[8] != 0) {
                fn_1_1D0AC(&s->m[8], -1);
            }
        }
        if (&s->m[7] != 0) {
            if (&s->m[7] != 0) {
                fn_1_1D0AC(&s->m[7], -1);
            }
        }
        if (&s->m[6] != 0) {
            if (&s->m[6] != 0) {
                fn_1_1D0AC(&s->m[6], -1);
            }
        }
        if (&s->m[5] != 0) {
            if (&s->m[5] != 0) {
                fn_1_1D0AC(&s->m[5], -1);
            }
        }
        if (&s->m[4] != 0) {
            if (&s->m[4] != 0) {
                fn_1_1D0AC(&s->m[4], -1);
            }
        }
        if (&s->m[3] != 0) {
            if (&s->m[3] != 0) {
                fn_1_1D0AC(&s->m[3], -1);
            }
        }
        if (&s->m[2] != 0) {
            if (&s->m[2] != 0) {
                fn_1_1D0AC(&s->m[2], -1);
            }
        }
        if (&s->m[1] != 0) {
            if (&s->m[1] != 0) {
                fn_1_1D0AC(&s->m[1], -1);
            }
        }
        if (&s->m[0] != 0) {
            if (&s->m[0] != 0) {
                fn_1_1D0AC(&s->m[0], -1);
            }
        }
        fn_1_13CAC(&s->vt2, 0);
        fn_1_18628(s, 0);
        if (s != 0) {
            lbl_1_bss_58 = 0;
        }
        if (del > 0) {
            fn_1_E7E0(s);
        }
    }
    return s;
}

/* Stage listener: event 2 shows the last model. */
void fn_1_43A8(M777STAGE *s, M777EVENT *ev)
{
    switch (ev->type) {
        case 2:
            fn_1_1D12C(&s->m[10], 0x40000002);
            break;
    }
}

/* Scrolls the water models with the camera position and advances the scroll time. */
void fn_1_43F8(M777STAGE *s)
{
    M777CAMCTL *c;
    M777CAMCTL *c2;
    M777CAMCTL *c3;
    Vec v;

    c = lbl_1_bss_20;
    if (c != 0) {
        c2 = lbl_1_bss_20;
        c3 = c2;
        fn_1_5BC((u8 *)c3, &v);
        v.y = lbl_1_rodata_2C0;
        v.x *= 0.8;
        v.z *= 0.8;
        fn_1_1D214(&s->m[3], &v);
        fn_1_1D214(&s->m[4], &v);
        fn_1_1D334(&s->m[3], s->time);
        fn_1_1D334(&s->m[4], s->time);
        s->time = s->time + fn_1_455C(0.24);
    }
}

void fn_1_4570(void)
{
    lbl_1_bss_98 = fn_1_354(5);
    lbl_1_bss_9C = fn_1_380(30);
    lbl_1_bss_A0 = 5700.0f;
    lbl_1_bss_A4 = 0.27240694f;
}

asm void fn_1_45E4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_43A8
}

asm void fn_1_45EC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_415C
}

/* ---- Splash effect object (size 0x40): base, char motion, model, position ---- */

/* Wrapping phase value: range [lo, hi), width hi - lo, current value (fn_1_7194 ctor). */
typedef struct M777Wrap_s {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ f32 range;
    /* 0xC */ f32 cur;
} M777WRAP;

typedef struct M777Splash_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ M777MODEL m; /* motion/model wrapper */
    /* 0x06 */ u8 pad6[0x12];
    /* 0x18 */ M777MODEL2 mdl;
    /* 0x2C */ M777WRAP ctl; /* wrapping phase, fn_1_7194 */
    /* 0x3C */ s32 life;
} M777SPLASH;

extern u32 lbl_1_rodata_300[3];
extern f32 lbl_1_rodata_30C;
extern f32 lbl_1_rodata_310;
extern f32 lbl_1_rodata_314;
extern f32 lbl_1_rodata_324;

extern void *fn_1_20754(void *p, s32 slot, s32 n);
extern void *fn_1_207BC(void *p, s16 del);
extern M777WRAP *fn_1_7194(M777WRAP *v, f32 x, f32 y, f32 z);
extern void fn_1_11FD4(M777CHAR *c, u32 *ids, s32 n);
extern void fn_1_1224C(M777MODEL *m, u32 id, u16 flag);
extern void fn_1_1208C(M777MODEL *m, u32 id, u32 attr);
extern void fn_1_1D674(M777MODEL *m, Mtx mtx);
extern void fn_1_C988(u16 a, s32 b, Vec *v);
extern void fn_1_1D6DC(M777MODEL *m, char *objName, Mtx mtx);

M777SPLASH *fn_1_45F4(M777SPLASH *p, void *arg)
{
    s32 life;

    fn_1_20754(p, (s32)arg, 4);
    fn_1_12C(&p->mdl);
    fn_1_7194(&p->ctl, lbl_1_rodata_30C, lbl_1_rodata_310, lbl_1_rodata_314);
    life = fn_1_380(1);
    p->life = life;
    fn_1_1D488(&p->m, 6);
    fn_1_11FD4((M777CHAR *)&p->m, lbl_1_rodata_300, 3);
    fn_1_1224C(&p->m, 0xAA0098, 1);
    fn_1_1208C(&p->m, 0xAA0096, 0x40000001);
    fn_1_1D0F4(&p->mdl.m, 0x40000002);
    return p;
}

M777SPLASH *fn_1_46DC(M777SPLASH *p, s16 del)
{
    if (p != 0) {
        fn_1_1A8(&p->mdl, -1);
        fn_1_207BC(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

#pragma dont_inline off
void fn_1_4740(M777SPLASH *p, Mtx mtx)
{
    Vec v;
    fn_1_1D674(&p->m, mtx);
    fn_1_1D674(&p->mdl.m, mtx);
    v = lbl_1_rodata_318;
    v.y = lbl_1_rodata_324;
    PSMTXMultVec(mtx, &v, &v);
    fn_1_C988(1, fn_1_20884((s32 *)p), &v);
}
#pragma dont_inline on

typedef struct M777Names_s {
    char *n[2];
} M777NAMES;

typedef struct M777Offs_s {
    Vec v[2];
} M777OFFS;

extern M777NAMES lbl_1_rodata_390;
extern M777OFFS lbl_1_rodata_398;
extern f32 lbl_1_rodata_3B0;
extern f32 lbl_1_rodata_3B4;
extern f32 lbl_1_rodata_3B8;
extern f32 lbl_1_rodata_3BC;
extern f32 lbl_1_rodata_358;
extern s32 fn_1_7304(M777WRAP *c, f32 t);
extern f32 fn_1_734C(M777WRAP *c, f32 t);
extern void fn_1_72C0(M777WRAP *c, f32 v);
extern f32 fn_1_751C(M777WRAP *c, f32 a, f32 b);
extern void fn_1_7284(M777WRAP *c, f32 t);
extern void fn_1_1215C(M777MODEL *m, u32 id, f32 a, f32 b, u32 attr);
extern void fn_1_B8C8(u16 a, s32 b, Vec *v);
extern f32 fn_1_1144(f32 x);
extern void fn_1_4F3C(M777SPLASH *p);

/* Spawns a ripple at each of the two feet (nodes from the model) and plays the splash sound. */
void fn_1_4F3C(M777SPLASH *p)
{
    M777NAMES names;
    M777OFFS offs;
    Vec pos;
    Mtx mtx;
    s32 i;

    names = lbl_1_rodata_390;
    offs = lbl_1_rodata_398;
    offs.v[0].y = lbl_1_rodata_3B0;
    offs.v[0].z = lbl_1_rodata_3B4;
    offs.v[1].y = lbl_1_rodata_3B0;
    offs.v[1].z = lbl_1_rodata_3B8;
    for (i = 0; i < 2; i++) {
        fn_1_1D6DC(&p->mdl.m, names.n[i], mtx);
        PSMTXMultVec(mtx, &offs.v[i], &pos);
        pos.y = lbl_1_rodata_3BC;
        if (fn_1_2254(&pos, lbl_1_rodata_3BC)) {
            fn_1_B8C8(1, 0x783, &pos);
        }
    }
}

/* Player step: stick is -1, 0 or +1. Drives the paddle spring, the motions and the splash;
 * returns the normalized speed. */
extern f64 lbl_1_rodata_328;

#pragma dont_inline off
#pragma auto_inline off
inline f32 M777Model2Len(M777MODEL2 *m)
{
    return m->unk10;
}

#define M777_CLAMP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))
/* -1, 0 or +1 */
inline f32 M777Sign(f32 v)
{
    if (0.0f == v) {
        return 0.0f;
    }
    return (v < 0.0f) ? -1.0f : 1.0f;
}

#pragma cplusplus on
extern "C" f32 fn_1_47E4(M777SPLASH *p, f32 stick)
{
    bool idle;
    u8 stop;
    f32 scale;
    f32 out;
    f32 target;
    f32 push;
    f32 pull;
    f32 limit;
    f32 prev;
    f32 x;
    f32 speed;
    f32 rem;
    f32 v;
    f32 t;
    s32 life;

    idle = fabs(stick) <= 0.0;
    if (idle) {
        if ((u8)fn_1_7304(&p->ctl, lbl_1_rodata_314)) {
            return lbl_1_rodata_30C;
        }
    }
    limit = M777Model2Len(&p->mdl);
    t = limit / 60.0;
    scale = 1.5 / fn_1_1144(t);
    target = 2.0 * fabs(1.0 + -2.0 * fn_1_7514((u8 *)&p->ctl)) - 1.0;
    out = lbl_1_rodata_30C;
    if (idle) {
        stop = 0;
        if (p->life > 0) {
            if (--p->life == 0) {
                stop = 1;
            }
        }
        if (p->life <= 0) {
            speed = fn_1_734C(&p->ctl, lbl_1_rodata_314);
            out = 0.2 * scale * M777Sign(speed);
        } else {
            out = lbl_1_rodata_30C;
        }
    } else {
        if (fn_1_7514((u8 *)&p->ctl) < 0.5) {
            if (0.6f * (target - stick) < 0.1f * scale) {
                push = 0.1f * scale;
            } else if (0.6f * (target - stick) > scale) {
                push = scale;
            } else {
                push = 0.6f * (target - stick);
            }
            out = push;
        } else {
            if (0.25f * (stick - target) < -scale) {
                pull = -scale;
            } else if (0.25f * (stick - target) > scale) {
                pull = scale;
            } else {
                pull = 0.25f * (stick - target);
            }
            out = pull;
        }
        if (out > lbl_1_rodata_30C) {
            if (fabs(fn_1_734C(&p->ctl, 0.5f)) < 0.1 || fabs(fn_1_734C(&p->ctl, lbl_1_rodata_30C)) < 0.1) {
                out *= 1.2;
            }
        }
        life = fn_1_380(1);
        p->life = life;
    }
    prev = fn_1_7514((u8 *)&p->ctl);
    fn_1_72C0(&p->ctl, out);
    rem = fn_1_751C(&p->ctl, prev, lbl_1_rodata_314);
    v = fn_1_734C(&p->ctl, lbl_1_rodata_314);
    if (M777Sign(rem) != M777Sign(v)) {
        if (idle) {
            fn_1_7284(&p->ctl, lbl_1_rodata_314);
            fn_1_1D12C(&p->m, 0x40000002);
            fn_1_1215C(&p->m, 0xAA0096, fn_1_2CC(0.2), lbl_1_rodata_30C, 0x40000001);
            fn_1_200(&p->mdl);
        }
        return lbl_1_rodata_30C;
    }
    if (prev < 0.5) {
        if (fn_1_7514((u8 *)&p->ctl) >= 0.5) {
            fn_1_4F3C(p);
        }
    }
    x = limit * (1.0 - fn_1_7514((u8 *)&p->ctl));
    fn_1_1D0F4(&p->m, 0x40000002);
    fn_1_1208C(&p->m, 0xAA0097, 0);
    fn_1_12288((M777CHAR *)&p->m, x);
    fn_1_270(&p->mdl, x);
    return (fn_1_7514((u8 *)&p->ctl) >= 0.5) ? out / scale : lbl_1_rodata_30C;
}
#pragma cplusplus reset
#pragma auto_inline reset
#pragma dont_inline on

/* ---- Player (team) object, size 0x84: two feet (splash objects), two input controllers ---- */

typedef struct M777PoseB_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ u8 pad10[0xC];
} M777POSEB; /* size 0x1C, flags at +0x10/+0x14 as M777FLAGS */

typedef struct M777Player_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M777PTMF state; /* current state function */
    /* 0x1C */ M777SPLASH *feet[2];
    /* 0x24 */ M777MODEL *model;
    /* 0x28 */ u8 flag : 1;
    /* 0x2C */ Vec pos;
    /* 0x38 */ f32 speed;
    /* 0x3C */ M777POSEB poses[2];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M777INPUT *inputs[2];
} M777PLAYER; /* size 0x84 */

extern u32 lbl_1_data_250[];
extern u32 lbl_1_data_260[];
extern M777PTMF lbl_1_data_204;
extern M777PTMF lbl_1_data_210;
extern M777PTMF lbl_1_data_238;
extern M777PTMF lbl_1_data_244;
extern f32 lbl_1_rodata_440;
extern Vec lbl_1_data_198[];
extern f32 lbl_1_rodata_3C0;
extern f32 lbl_1_rodata_3C4;
extern f64 lbl_1_rodata_3C8;
extern f64 lbl_1_rodata_3D0;
extern f64 lbl_1_rodata_3D8;
extern f64 lbl_1_rodata_328;
extern f32 lbl_1_rodata_3E0;
extern f32 lbl_1_bss_124;
extern const f32 lbl_1_bss_128;
extern M777VEC lbl_1_bss_D0;
extern M777POSEB lbl_1_bss_EC[2];
extern s32 lbl_1_bss_DC;

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void fn_1_9678(u32 *arr);
extern void CharEffectLayerSet(s16 layer);
extern void fn_1_18F10(s32 a, void (*fn)(void));
extern void fn_1_6194(void);
extern void fn_1_5BD8(M777PLAYER *p);
typedef struct M701CtrlHolder_s {
    struct M701Ctrl_s *ctrl;
} M777CTRLHOLDER;

#pragma cplusplus on
class M777CtrlV {
public:
    virtual ~M777CtrlV();
};
#pragma cplusplus reset

M777CTRLHOLDER * fn_1_6EB4(M777CTRLHOLDER *self, s16 del);
extern void fn_1_6F30(void *p);
extern void fn_1_6F5C(void *p);
extern struct M777SplashHolder_s *fn_1_6FE0(struct M777SplashHolder_s *p, s16 del);
extern void fn_1_7060(void *p);
extern void *fn_1_115E8(void *p, s16 del);

/* ---- Player constructor: the owned objects are real new / delete expressions ---- */
#pragma dont_inline off
#pragma cplusplus on
void *operator new(u32 size);
void operator delete(void *p);

/* Model wrapper as a class (fn_1_0 is its constructor). */
struct M777ModelObj {
    M777MODEL m;
    M777ModelObj(s32 idx);
};

/* Foot splash object. */
struct M777FootBase {
    /* 0x00 */ u8 base[4];
    M777FootBase(s32 slot, s32 count);
    ~M777FootBase();
};
struct M777FootChar {
    /* 0x00 */ M777MODEL m;
    /* 0x02 */ u8 pad[0x12];
};
struct M777FootModel {
    /* 0x00 */ M777MODEL2 mdl;
    M777FootModel();
    ~M777FootModel();
};
struct M777FootWrap {
    /* 0x00 */ M777WRAP ctl;
    M777FootWrap(f32 lo, f32 hi, f32 cur);
};
struct M777Frames {
    /* 0x00 */ s32 frames;
    M777Frames(s32 count) : frames(count) {}
};
struct M777FootObj : M777FootBase {
    /* 0x04 */ M777FootChar chr;
    /* 0x18 */ M777FootModel mdl;
    /* 0x2C */ M777FootWrap ctl;
    /* 0x3C */ M777Frames life;
    M777FootObj(u32 slot)
        : M777FootBase((s32)slot, 4), mdl(), ctl(lbl_1_rodata_30C, lbl_1_rodata_310, lbl_1_rodata_314), life(fn_1_380(1))
    {
        fn_1_1D488(&chr.m, 6);
        fn_1_11FD4((M777CHAR *)&chr.m, lbl_1_rodata_300, 3);
        fn_1_1224C(&chr.m, 0xAA0098, 1);
        fn_1_1208C(&chr.m, 0xAA0096, 0x40000001);
        fn_1_1D0F4(&mdl.mdl.m, 0x40000002);
    }
    ~M777FootObj() {}
};

/* The two input sources (pad, COM) behind one virtual destructor. */
class M777InputObj {
public:
    virtual ~M777InputObj();
};
struct M777ComInputObj : M777InputObj {
    u8 body[0x20];
    M777ComInputObj(s32 *owner, s32 *other, M777CTX *ctx);
};
struct M777PadInputObj : M777InputObj {
    u8 body[0x10];
    M777PadInputObj(s32 *owner, s32 *other, M777CTX *ctx);
};

/* Owning pointer members of the player. */
template <class T> struct M777Owned {
    T *ptr;
    void init(T *p) { ptr = p; }
    T *get() const { return ptr; }
    void reset(T *p)
    {
        if (ptr != p) {
            delete ptr;
            ptr = p;
        }
    }
};

inline void M777PoseSetW(M777POSEB *pose, f32 w) { pose->w = w; }

/* Declarations without a body in scope. */
namespace M777PlayerCalls {
extern "C" void fn_1_11818(M777FLAGS *p, u32 v);
extern "C" void fn_1_11864(M777FLAGS *p);
}

extern "C" M777PLAYER *fn_1_5340(M777PLAYER *self, s32 idx, u32 *args, Vec *pos)
{
    s32 i;
    s32 j;
    s32 k;

    fn_1_1854C(self, 0);
    self->vt = lbl_1_data_250;
    self->state = lbl_1_data_204;
    __construct_array(self->feet, fn_1_7060, fn_1_6FE0, sizeof(self->feet[0]), 2);
    ((M777Owned<M777ModelObj> *)&self->model)->init(new M777ModelObj(idx));
    self->flag = 0;
    self->pos = *pos;
    self->speed = lbl_1_rodata_30C;
    __construct_array(self->poses, fn_1_6F5C, fn_1_115E8, sizeof(M777POSEB), 2);
    self->unk74 = lbl_1_rodata_30C;
    self->timer = fn_1_380(fn_1_21CB0(12));
    __construct_array(self->inputs, fn_1_6F30, fn_1_6EB4, sizeof(self->inputs[0]), 2);
    for (i = 0; i < 2; i++) {
        M777Owned<M777FootObj> &foot = *(M777Owned<M777FootObj> *)&self->feet[i];
        foot.reset(new M777FootObj(args[i]));
    }
    for (j = 0; j < 2; j++) {
        s32 *a = (s32 *)((M777Owned<M777FootObj> *)&self->feet[j])->get();
        s32 *b = (s32 *)((M777Owned<M777FootObj> *)&self->feet[j ^ 1])->get();
        ((M777Owned<M777InputObj> *)&self->inputs[j])->reset(
            (u8)fn_1_208BC(a) ? (M777InputObj *)new M777ComInputObj(a, b, (M777CTX *)self)
                              : (M777InputObj *)new M777PadInputObj(a, b, (M777CTX *)self));
    }
    for (k = 0; k < 2; k++) {
        M777POSEB *pose = &self->poses[k];
        M777PlayerCalls::fn_1_11818((M777FLAGS *)pose, 0);
        M777PoseSetW(pose, lbl_1_rodata_3E0);
        M777PlayerCalls::fn_1_11864((M777FLAGS *)pose);
    }
    return self;
}
class __done_5340; /* instantiates the templates above */
#pragma cplusplus reset
#pragma dont_inline on

typedef struct M777InputVt_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ void *(*dtor)(void *, s16);
    /* 0x0C */ void (*reset)(void *);
    /* 0x10 */ f32 (*stick)(void *);
} M777INPUTVT;

/* Event listener object created by the setup (listener at +0, object node at +4). */
typedef struct M777EvObj_s {
    /* 0x00 */ void *lvt;
    /* 0x04 */ M777NODE node;
    /* 0x0C */ void *vt;
    /* 0x10 */ s32 type;
} M777EVOBJ; /* size 0x14 */

extern void fn_1_9678(u32 *arr);
extern void __ptmf_scall(void);

M777PLAYER *fn_1_575C(M777PLAYER *p, s16 del)
{
    if (p != 0) {
        p->vt = lbl_1_data_250;
        __destroy_arr(p->inputs, fn_1_6EB4, sizeof(p->inputs[0]), 2);
        __destroy_arr(p->poses, fn_1_115E8, sizeof(M777POSEB), 2);
        if (&p->model != 0) {
            fn_1_C4(p->model, 1);
        }
        __destroy_arr(p->feet, fn_1_6FE0, sizeof(p->feet[0]), 2);
        fn_1_18628(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/* Per-frame update of a player: run the state function, then the sibling update. */
void fn_1_5820(register M777PLAYER *p)
{
    asm {
        mr r3, p
        addi r12, p, 0x10
        bl __ptmf_scall
        nop
    }
    fn_1_5BD8(p);
    asm { /* MATCH HACK */
        lwz r3, p->timer
        addi r0, r3, 1
        stw r0, p->timer
    }
}

/* for_each over every player: calls the member function pointer `f` on each. */
#pragma dont_inline off
#pragma cplusplus on
/* vector<void *> base accessors and the typed vector<Player *> wrappers over them */
inline void **M777VecRawBegin(M777VEC *v)
{
    return v->data;
}

inline void **M777VecRawEnd(M777VEC *v)
{
    return v->data + v->count;
}

inline M777PtmfObj **M777PlayersBegin(void)
{
    return (M777PtmfObj **)M777VecRawBegin(&lbl_1_bss_D0);
}

inline M777PtmfObj **M777PlayersEnd(void)
{
    return (M777PtmfObj **)M777VecRawEnd(&lbl_1_bss_D0);
}

/* Runs the member function pointer f on every player in the registry vector (bss_D0). */
extern "C" void fn_1_586C(M777PTMF *f)
{
    M777ForEach(M777PlayersBegin(), M777PlayersEnd(), M777MemFunOf(*f));
}
#pragma cplusplus reset

/* A function that builds a class temporary through a constructor is generated at the next
 * declaration, so the declaration below has to come before the pragma. */
void fn_1_597C(M777PLAYER *p);
#pragma dont_inline on

/* Runs both feet with no stick input. */
void fn_1_597C(M777PLAYER *p)
{
    M777SPLASH *f0;
    M777SPLASH *f1;

    f0 = p->feet[0];
    fn_1_47E4(f0, lbl_1_rodata_30C);
    f1 = p->feet[1];
    fn_1_47E4(f1, lbl_1_rodata_30C);
}

/* Resets both input controllers and the state function. */
#pragma cplusplus on
/* C++ view of the input source's virtual slots (vptr at +0). */
struct M777InputV {
    virtual M777InputV *Dtor(s16 del);
    virtual void Reset(void);
    virtual f32 Stick(void);
};

extern "C" void fn_1_59E4(M777PLAYER *p)
{
    M777INPUT *in0;
    M777INPUT *in1;
    M777PTMF st;

    in0 = p->inputs[0];
    ((M777InputV *)in0)->Reset();
    in1 = p->inputs[1];
    ((M777InputV *)in1)->Reset();
    st = lbl_1_data_210;
    p->state = st;
}
#pragma cplusplus reset

inline f32 M777MinF(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

inline f32 M777MaxF(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

/* Reads both controllers, steps both feet and advances the team speed (clamped to bss_128). */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_5A84(M777PLAYER *p)
{
    M777INPUT *in0;
    M777SPLASH *f0;
    M777INPUT *in1;
    M777SPLASH *f1;
    f32 s0;
    f32 s1;
    f32 avg;

    in0 = p->inputs[0];
    f0 = p->feet[0];
    s0 = fn_1_47E4(f0, ((M777InputV *)in0)->Stick());
    in1 = p->inputs[1];
    f1 = p->feet[1];
    s1 = fn_1_47E4(f1, ((M777InputV *)in1)->Stick());
    avg = (s0 + s1) / 2.0;
    p->speed = M777MinF(p->speed + avg * lbl_1_bss_124, lbl_1_bss_128);
}
#pragma cplusplus reset
#pragma dont_inline on

/* Game setup: builds the four player objects (teams of two), the two cameras and the listener. */
void fn_1_507C(void)
{
    u32 teams[8];
    M777PLAYER *tmp;
    M777PLAYER *p;
    M777POSEB *c;
    M777EVOBJ *o;
    M777EVOBJ *o2;
    M777EVOBJ *o3;
    void **end;
    s32 i;
    s32 j;
    f32 c200;
    f32 c60;
    f64 y0;
    f64 z0;
    f64 y1;
    f64 z1;

    fn_1_9678(teams);
    lbl_1_bss_D0.count = 0;
    for (i = 0; i < 4; i++) {
        if ((p = fn_1_E6E0(sizeof(M777PLAYER))) != 0) {
            p = fn_1_5340(p, i, &teams[i * 2], &lbl_1_data_198[i]);
        }
        tmp = p;
        end = lbl_1_bss_D0.data + lbl_1_bss_D0.count;
        fn_1_2D58(&lbl_1_bss_D0, end, 1, (void **)&tmp);
    }
    CharEffectLayerSet(6);
    for (j = 0; j < 2; j++) {
        c = &lbl_1_bss_EC[j];
        fn_1_11818((M777FLAGS *)c, 0);
        fn_1_11850((M777FLAGS *)c);
    }
    c200 = lbl_1_rodata_3C0;
    lbl_1_bss_EC[0].w = c200;
    c60 = lbl_1_rodata_3C4;
    lbl_1_bss_EC[1].w = c60;
    z0 = lbl_1_rodata_3C8;
    y0 = lbl_1_rodata_3D0;
    lbl_1_bss_EC[0].pos.x = lbl_1_rodata_30C;
    lbl_1_bss_EC[0].pos.y = y0;
    lbl_1_bss_EC[0].pos.z = z0;
    z1 = lbl_1_rodata_3D8;
    y1 = lbl_1_rodata_328;
    lbl_1_bss_EC[1].pos.x = lbl_1_rodata_30C;
    lbl_1_bss_EC[1].pos.y = y1;
    lbl_1_bss_EC[1].pos.z = z1;
    fn_1_18F10(0, fn_1_6194);
    if ((o = fn_1_E6E0(sizeof(M777EVOBJ))) != 0) {
        o2 = o;
        fn_1_13C90((void **)o2);
        fn_1_1854C(&o2->node, 1);
        o2->lvt = lbl_1_data_260;
        o2->vt = lbl_1_data_260 + 4;
        fn_1_13D98((void **)o2, 0);
        o3 = o2;
        o = o3;
    }
    lbl_1_bss_DC = -1;
}

/* ===== Slice 0x5BD8-0x8A64 ===== */

/* Vector buffer owners, same as fn_1_C30 / fn_1_CC4. */
M777VEC *fn_1_6544(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

M777VEC *fn_1_65D8(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* Event listener object destructor (vt data_260). */
M777EVOBJ *fn_1_6970(M777EVOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->lvt = lbl_1_data_260;
        thisP->vt = lbl_1_data_260 + 4;
        fn_1_18628(&thisP->node, 0);
        fn_1_13CAC((void **)thisP, 0);
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* Holder of an input pointer: deletes the input, then itself. */
typedef struct M777InputHolder_s {
    M777INPUT *in;
} M777INPUTHOLDER;

#pragma dont_inline off
#pragma auto_inline off

#pragma cplusplus on
extern "C" M777CTRLHOLDER * fn_1_6EB4(M777CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M777CtrlV *)self->ctrl;
        if (del > 0) {
            fn_1_E7E0(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset
#pragma dont_inline on


/* Holder of a foot pointer: tears the foot down, then itself. */
typedef struct M777SplashHolder_s {
    M777SPLASH *sp;
} M777SPLASHHOLDER;

M777SPLASHHOLDER *fn_1_6FE0(M777SPLASHHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M777SPLASH *sp = thisP->sp;

        if (sp != 0) {
            fn_1_1A8(&sp->mdl, -1);
            fn_1_207BC(sp, 0);
            fn_1_E7E0(sp);
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* Wrapping phase: x = clamp into [lo, hi) by wrapping with the range. */
extern f32 lbl_1_rodata_37C;
f32 fn_1_7478(M777WRAP *w, f32 t);

void fn_1_7284(M777WRAP *w, f32 t)
{
    w->cur = fn_1_7478(w, t);
}

void fn_1_72C0(M777WRAP *w, f32 d)
{
    w->cur = fn_1_7478(w, w->cur + d);
}

s32 fn_1_7304(M777WRAP *w, f32 t)
{
    return w->cur == fn_1_7478(w, t);
}

M777WRAP *fn_1_7194(M777WRAP *w, f32 a, f32 b, f32 c)
{
    f32 lo;
    f32 hi;
    f32 r0;
    f32 r1;

    if (a < b) {
        r0 = a;
    } else {
        r0 = b;
    }
    lo = r0;
    w->lo = lo;
    if (a > b) {
        r1 = a;
    } else {
        r1 = b;
    }
    hi = r1;
    w->hi = hi;
    w->range = w->hi - w->lo;
    w->cur = fn_1_7478(w, c);
    return w;
}

/* +1 for a negative difference, -1 otherwise: the way round the wrap */
#pragma dont_inline off
inline s32 M777WrapDir(f32 d)
{
    if (d < 0.0f) {
        return 1;
    }
    return -1;
}

/* Shortest signed distance on the wrapped range from a to b (b - a, folded into half the range). */
f32 fn_1_734C(M777WRAP *w, f32 t)
{
    f32 d;
    f32 ad;
    f32 r;
    f32 c;
    f32 a;

    c = w->cur;
    a = fn_1_7478(w, c);
    d = fn_1_7478(w, t) - a;
    ad = fn_1_7734(d);
    if (ad < w->range * lbl_1_rodata_37C) {
        r = d;
    } else {
        r = (w->range - ad) * M777WrapDir(d);
    }
    return r;
}
#pragma dont_inline on

f32 fn_1_7478(M777WRAP *w, f32 t)
{
    if (t < w->lo) {
        return w->hi - (f32)fmod(w->lo - t, w->range);
    } else if (t >= w->hi) {
        return w->lo + (f32)fmod(t - w->hi, w->range);
    }
    return t;
}

#define M777_WRAP(out, w, t)                                     \
    do {                                                         \
        if ((t) < (w)->lo) {                                     \
            (out) = (w)->hi - (f32)fmod((w)->lo - (t), (w)->range); \
        } else if ((t) >= (w)->hi) {                             \
            (out) = (w)->lo + (f32)fmod((t) - (w)->hi, (w)->range); \
        } else {                                                 \
            (out) = (t);                                         \
        }                                                        \
    } while (0)

f32 fn_1_751C(M777WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;

    do {          if ((b) < (w)->lo) {              (x) = (w)->hi - (f32)fmod((w)->lo - (b), (w)->range);          } else if ((b) >= (w)->hi) {              (x) = (w)->lo + (f32)fmod((b) - (w)->hi, (w)->range);          } else {              (x) = (b);          }      } while (0);
    do {          if ((a) < (w)->lo) {              (y) = (w)->hi - (f32)fmod((w)->lo - (a), (w)->range);          } else if ((a) >= (w)->hi) {              (y) = (w)->lo + (f32)fmod((a) - (w)->hi, (w)->range);          } else {              (y) = (a);          }      } while (0);
    d = x - y;
    if (d < lbl_1_rodata_30C) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->range * lbl_1_rodata_37C) {
        r = d;
    } else {
        r = (w->range - ad) * ((d < lbl_1_rodata_30C) ? 1 : -1);
    }
    return r;
}

#pragma dont_inline on

void fn_1_7754(void)
{
    __destroy_arr(lbl_1_bss_EC, fn_1_115E8, sizeof(M777POSEB), 2);
}

M777VEC *fn_1_778C(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

M777VEC *fn_1_7820(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

asm void fn_1_78AC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_6EB0
}

asm void fn_1_78B4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_6970
}

/* std::vector<void *>(n, value): allocates n slots and fills them with *val. */
void fn_1_709C(M777VEC *thisP, u32 n, void **val);

/* vector<void *>(n, val) (same code as m702 fn_1_1270). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_709C {
extern "C" char lbl_1_data_299[];
extern "C" char lbl_1_data_284[];
extern "C" void fn_1_709C(__vector<u32, lbl_1_data_299> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_284);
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
#pragma dont_inline reset

/* Copy of the sort used by the player vector (statics bss_134 / bss_138). */
extern s32 lbl_1_bss_134;
extern s8 lbl_1_bss_138;
extern void fn_1_7C9C(f32 **a, f32 **b, f32 **c, M777CMP cmp);
extern void fn_1_7DBC(f32 **first, f32 **last, M777CMP cmp);
/* Quicksort on an array of f32 pointers (n <= 20: selection sort), pivot offset cycles through bss_28. */
void fn_1_78BC(f32 **first, f32 **last, M777CMP cmp)
{
    s32 n;
    f32 **piv;
    f32 **i;
    f32 **j;
    const s32 range = 5;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_7DBC(first, last, cmp);
            break;
        }
        if (lbl_1_bss_138 == 0) {
            lbl_1_bss_134 = -4;
            lbl_1_bss_138 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_134 % range);
        if ((lbl_1_bss_134 = lbl_1_bss_134 + 1) >= 5) {
            lbl_1_bss_134 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_134 % range);
        if ((lbl_1_bss_134 = lbl_1_bss_134 + 1) >= 5) {
            lbl_1_bss_134 = -4;
        }
        piv = last - 1;
        fn_1_7C9C(i, j, piv, cmp);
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
            M777_SWAP(i, j);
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
                M777_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M777_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M777_SWAP(i, j);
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
                    M777_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_78BC(first, i, cmp);
            first = i;
        } else {
            fn_1_78BC(i, last, cmp);
            last = i;
        }
    }
}

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_7C9C(f32 **a, f32 **b, f32 **c, M777CMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M777_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M777_SWAP(a, b);
            }
            if ((u8)ac) {
                M777_SWAP(b, c);
            } else {
                M777_SWAP(a, c);
            }
        }
    }
}

/* Selection sort. */
void fn_1_7DBC(f32 **first, f32 **last, M777CMP cmp)
{
    f32 **end;
    f32 **i;
    f32 **min;
    f32 **m2;
    f32 **m3;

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
                M777_SWAP(m3, first);
            }
            first++;
        }
    }
}


extern f64 lbl_1_rodata_368;

/* vector<Player *> accessors: typed wrappers over the vector<void *> base */
#pragma dont_inline off
#pragma cplusplus on
inline void **M777VecRawBack(M777VEC *v)
{
    return v->data + v->count - 1;
}

inline u32 M777VecSize(M777VEC *v)
{
    return v->count;
}

inline M777PLAYER **M777PlayerVecBegin(M777VEC *v)
{
    return (M777PLAYER **)M777VecRawBegin(v);
}

inline M777PLAYER **M777PlayerVecEnd(M777VEC *v)
{
    return (M777PLAYER **)M777VecRawEnd(v);
}

inline M777PLAYER **M777PlayerVecBack(M777VEC *v)
{
    return (M777PLAYER **)M777VecRawBack(v);
}

/* Camera targets: sorts the players by pos.x and spans the two cameras between the extremes. */
extern "C" void fn_1_61D0(void)
{
    f32 xMin;
    f32 xMax;

    if (lbl_1_bss_DC < 0 && lbl_1_bss_D0.count != 0) {
        s32 n = M777VecSize(&lbl_1_bss_D0);

        fn_1_78BC((f32 **)M777PlayerVecBegin(&lbl_1_bss_D0), (f32 **)M777PlayerVecEnd(&lbl_1_bss_D0), (M777CMP)fn_1_61B8);
        xMin = (*M777PlayerVecBack(&lbl_1_bss_D0))->pos.x;
        xMax = (*M777PlayerVecBegin(&lbl_1_bss_D0))->pos.x;
        lbl_1_bss_EC[0].pos.x = xMax;
        lbl_1_bss_EC[1].pos.x = (xMin + xMax) / 2.0;
    }
}
#pragma cplusplus reset

#pragma dont_inline reset

extern u32 lbl_1_data_234;
extern f32 lbl_1_bss_B0;

/* operator[] of the pointer vector: the base returns a reference, the typed vectors cast it */
#pragma dont_inline off
#pragma cplusplus on
inline void *&M777VecRawAt(M777VEC *v, u32 i)
{
    return v->data[i];
}

inline M777PLAYER *&M777PlayerVecAt(M777VEC *v, u32 i)
{
    return (M777PLAYER *&)M777VecRawAt(v, i);
}

inline s32 &M777IntVecAt(M777VEC *v, u32 i)
{
    return *(s32 *)&M777VecRawAt(v, i);
}

inline void M777IntVecInit(M777VEC *v, u32 n)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    fn_1_709C(v, n, (void **)&lbl_1_data_234);
}

/* vector<int>(n): storage for n entries */
inline void M777IntVecCtor(M777VEC *v, u32 n)
{
    M777VEC *base = v;

    M777IntVecInit(base, n);
}

inline void M777VecFree(M777VEC *v)
{
    if (v->data != 0) {
        void **d = v->data;

        fn_1_E7E0(d);
    }
}

inline void M777IntVecDtor(M777VEC *v)
{
    M777VecFree(v);
}

/* Picks the winner: when the game is not decided yet, one random entry of the collected list wins. */
extern "C" void fn_1_6314(void)
{
    M777VEC list;
    s32 i;
    s32 n;
    s32 j;

    if (lbl_1_bss_DC < 0 && lbl_1_bss_D0.count != 0) {
        n = M777VecSize(&lbl_1_bss_D0);
        M777IntVecCtor(&list, n);
        list.count = 0;
        for (i = 0; i < n; i++) {
            if (M777PlayerVecAt(&lbl_1_bss_D0, i)->pos.x >= lbl_1_bss_B0) {
                fn_1_2D58(&list, M777VecRawEnd(&list), 1, (void **)&i);
            }
        }
        if (list.count == 0) {
            M777IntVecDtor(&list);
            return;
        }
        lbl_1_bss_DC = M777IntVecAt(&list, fn_1_21CB0(M777VecSize(&list)));
        M777PlayerVecAt(&lbl_1_bss_D0, lbl_1_bss_DC)->flag = 1;
        for (j = 0; j < 2; j++) {
            fn_1_11828((M777FLAGS *)&lbl_1_bss_EC[j]);
        }
        fn_1_140B0(0, 2, lbl_1_rodata_30C);
        M777IntVecDtor(&list);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Player state: clamp the speed and switch to the state in data_238. */
void fn_1_6664(M777PLAYER *p)
{
    f32 v;
    f32 lim;
    f32 r0;
    f32 r1;
    M777PTMF st;

    v = p->speed;
    if (v < lbl_1_bss_128) {
        lim = v;
    } else {
        lim = lbl_1_bss_128;
    }
    r0 = lim;
    r1 = r0;
    p->speed = r1;
    st = lbl_1_data_238;
    p->state = st;
}

/* Player finish: the winner reports both feet to the winner list, the others clear their pose flags. */
void fn_1_6720(M777PLAYER *p)
{
    f32 w400;
    f32 v;
    f32 lim;
    f32 r0;
    f32 r1;
    s32 i;
    s32 j;
    M777PTMF st;
    M777SPLASH *sp2;
    M777SPLASH *sp;
    s32 no;
    s32 no2;

    if (p->flag) {
        w400 = lbl_1_rodata_440;
        p->poses[1].w = w400;
        for (i = 0; i < 2; i++) {
            sp = p->feet[i];
            sp2 = sp;
            no = *(s32 *)sp2;
            no2 = no;

            fn_1_1BC1C(no2);
        }
    } else {
        for (j = 0; j < 2; j++) {
            fn_1_11828((M777FLAGS *)&p->poses[j]);
        }
    }
    v = p->speed;
    if (v < lbl_1_bss_128) {
        lim = v;
    } else {
        lim = lbl_1_bss_128;
    }
    r0 = lim;
    r1 = r0;
    p->speed = r1;
    st = lbl_1_data_238;
    p->state = st;
}

/* Winner celebration: both feet play the victory motion, then switch to the state in data_244. */
void fn_1_6890(M777PLAYER *p)
{
    s32 i;
    M777PTMF st;

    if (p->flag) {
        for (i = 0; i < 2; i++) {
            M777SPLASH *sp = p->feet[i];

            fn_1_1215C(&sp->m, 0xAA0098, fn_1_2CC(0.1), lbl_1_rodata_30C, 0x40000001);
        }
        st = lbl_1_data_244;
        p->state = st;
    }
}

extern M777PTMF lbl_1_data_1C8;
extern M777PTMF lbl_1_data_1D4;
extern M777PTMF lbl_1_data_1E0;
extern M777PTMF lbl_1_data_1EC;

/* Game event listener: forwards each event type to every player through its own state function. */
#pragma dont_inline off
void fn_1_69F0(M777EVOBJ *thisP, M777EVENT *ev)
{
    switch (ev->type) {
        case 1:
        {
            M777PTMF f = lbl_1_data_1C8;
            fn_1_586C(&f);
        }
            break;
        case 3:
        {
            M777PTMF f = lbl_1_data_1D4;
            fn_1_586C(&f);
        }
            break;
        case 2:
        {
            M777PTMF f = lbl_1_data_1E0;
            fn_1_586C(&f);
        }
            break;
        case 4:
        {
            M777PTMF f = lbl_1_data_1EC;
            fn_1_586C(&f);
        }
            break;
    }
}
#pragma dont_inline on

extern const f32 lbl_1_bss_12C;
extern s8 lbl_1_bss_130;
extern Vec lbl_1_data_21C[2];
extern f32 fn_1_21D34(f32 x);

#pragma dont_inline off
#pragma auto_inline off
/* meters -> world units */
inline f64 M777Meters(f64 m)
{
    return 100.0 * m;
}

inline f64 M777Pi(void)
{
    return fn_1_1130(1.0);
}

inline void M777ModelSetMtx(M777MODEL *m, Mtx mtx)
{
    fn_1_1D674(m, mtx);
}

inline void M777PoseSet(M777POSEB *pose, f64 x, f64 y, f64 z)
{
    pose->pos.x = x;
    pose->pos.y = y;
    pose->pos.z = z;
}

/* auto_ptr-style get() on a foot holder */
inline M777SPLASH *M777SplashGet(M777SPLASH **holder)
{
    return *holder;
}

inline f32 M777PoseW(M777POSEB *pose)
{
    return pose->w;
}

/* Per-frame player update: advance along x, spawn ripples, wobble the body and place the feet and cameras. */
#pragma cplusplus on
extern "C" void fn_1_5BD8(M777PLAYER *p)
{
    Mtx m;
    Mtx t;
    Vec w;
    M777SPLASH *sp;
    s32 i;
    f32 period;
    f32 w0;
    f32 w1;
    f32 prevX;
    f32 rotX;
    f32 rotZ;

    prevX = p->pos.x;
    p->pos.x += M777MinF(p->speed, lbl_1_bss_128);
    p->speed = M777MaxF(p->speed - lbl_1_bss_12C, 0.0f);
    period = 180.0f;
    p->unk74 = p->unk74 + ((p->pos.x - prevX) + period / fn_1_1144(fn_1_21D6C(1.8f, 3.0f)));
    if (p->unk74 > period) {
        p->unk74 = p->unk74 - period;
        fn_1_2254(&p->pos, M777Meters(-2.5 - fn_1_21D34(0.5f)));
    }
    rotX = 5.0 * cos((f64)p->timer / fn_1_2CC(4.0) * M777Pi());
    rotZ = 2.0 * sin((f64)p->timer / fn_1_2CC(6.0) * M777Pi());
    PSMTXRotRad(m, 'y', -1.5707964f);
    PSMTXRotRad(t, 'x', 0.017453292f * rotX);
    PSMTXConcat(m, t, m);
    PSMTXRotRad(t, 'z', 0.017453292f * rotZ);
    PSMTXConcat(m, t, m);
    PSMTXTransApply(m, m, p->pos.x, p->pos.y, p->pos.z);
    M777ModelSetMtx(p->model, m);
    if (lbl_1_bss_130 == 0) {
        lbl_1_data_21C[0].z = 60.0f;
        lbl_1_data_21C[1].z = -75.0f;
        lbl_1_bss_130 = 1;
    }
    for (i = 0; i < 2; i++) {
        M777SPLASH *&foot = p->feet[i];
        const Vec &ofs = lbl_1_data_21C[i];
        PSMTXTrans(t, ofs.x, ofs.y, ofs.z);
        PSMTXConcat(m, t, t);
        fn_1_4740(M777SplashGet(&foot), t);
    }
    w0 = M777PoseW(&p->poses[0]);
    w1 = M777PoseW(&p->poses[1]);
    M777PoseSet(&p->poses[0], p->pos.x - (300.0 - w0), p->pos.y + 0.75 * w0, p->pos.z);
    M777PoseSet(&p->poses[1], p->pos.x + (300.0 - w1), p->pos.y + 0.75 * w1, p->pos.z);
}
#pragma cplusplus reset
#pragma auto_inline reset
#pragma dont_inline on

extern s32 lbl_1_bss_A8;
extern s32 lbl_1_bss_AC;
extern f32 lbl_1_bss_B4;
extern s32 lbl_1_bss_B8;
extern s32 lbl_1_bss_BC;
extern s32 lbl_1_bss_C0;
extern void *lbl_1_bss_C4[3];
extern void *lbl_1_bss_E0[3];

/* Static constructor: timing, the four start positions (z = 750 / 250 / -250 / -750), the player vector, the
 * camera poses and the speed constants (0.25 acceleration, 5 top speed, 0.04 drag). */
void fn_1_7E78(void)
{
    M777VEC *v0;
    M777VEC *v1;
    M777VEC *v2;
    void *nul;

    lbl_1_bss_A8 = fn_1_354(5);
    lbl_1_bss_AC = 0x708;
    lbl_1_bss_B0 = 5700.0f;
    lbl_1_bss_B4 = 0.27240694f;
    lbl_1_bss_B8 = 0x78;
    lbl_1_bss_BC = 0xD2;
    lbl_1_bss_C0 = 0xD2;
    lbl_1_data_198[0].y = 20.0f;
    lbl_1_data_198[0].z = 750.0f;
    lbl_1_data_198[1].y = 20.0f;
    lbl_1_data_198[1].z = 250.0f;
    lbl_1_data_198[2].y = 20.0f;
    lbl_1_data_198[2].z = -250.0f;
    lbl_1_data_198[3].y = 20.0f;
    lbl_1_data_198[3].z = -750.0f;
    v0 = &lbl_1_bss_D0;
    v1 = v0;
    v1->unk0 = 0;
    v1->count = 0;
    v1->data = 0;
    v2 = v0;
    fn_1_E510(v2, fn_1_778C, lbl_1_bss_C4);
    __construct_array(lbl_1_bss_EC, fn_1_6F5C, fn_1_115E8, sizeof(M777POSEB), 2);
    nul = 0;
    fn_1_E510(nul, fn_1_7754, lbl_1_bss_E0);
    lbl_1_bss_124 = fn_1_3260(0.25);
    *(f32 *)&lbl_1_bss_128 = fn_1_3260(5.0); /* const globals with a dynamic initializer (written once, here) */
    *(f32 *)&lbl_1_bss_12C = fn_1_3260(0.04);
}

/* Screen capture effect (singleton bss_50, 0x138 bytes): a model wrapper at +0x10, a texture capture helper at +0x18, a
 * blur helper at +0x38, two buffers and four identity matrices. */
typedef struct M777Fx_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M777MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ u8 cap[0x20];
    /* 0x38 */ u8 blur[0x20];
    /* 0x58 */ M777VEC bufA; /* texture buffer */
    /* 0x64 */ M777VEC bufB;
    /* 0x70 */ Mtx mtx[4];
    /* 0x130 */ f32 sizeA;
    /* 0x134 */ f32 sizeB;
} M777FX; /* size 0x138 */

extern u32 lbl_1_data_2D4[];
extern u32 lbl_1_data_2D0;
extern void fn_1_912C(M777VEC *v, u32 n, void *val);
extern void fn_1_1ABEC(void *obj, void *img, u16 w, u16 h, GXTexFmt fmt, GXTexWrapMode ws, GXTexWrapMode wt, s32 mips, GXAnisotropy aniso);
extern void fn_1_1C330(void *obj, ANIMDATA *src, struct M777VecV_s *buf, s32 aniso);
extern struct AnimData_s *fn_1_D278(s32 id);
extern f32 lbl_1_rodata_4A8;

M777FX *fn_1_80D8(M777FX *fx)
{
    M777FX *base;
    void *self;
    M777VEC *va;
    M777VEC *vb;
    u32 size;
    M777VEC *vc;
    M777VEC *vd;
    void ***buf;
    void **buf2;
    void **buf3;

    base = fx;
    fn_1_1854C(base, 5);
    fn_1_1AAE0(&base->model);
    base->vt = lbl_1_data_D0;
    base->vt2 = lbl_1_data_D0 + 4;
    self = &fx->cap;
    if (self != 0) {
        self = (u8 *)self - 0x18;
    }
    lbl_1_bss_50 = self;
    fx->vt = lbl_1_data_2D4;
    fx->vt2 = lbl_1_data_2D4 + 4;
    size = GXGetTexBufferSize(0x140, 0xF0, 4, 0, 0);
    va = &fx->bufA;
    vb = va;
    vb->unk0 = 0;
    vb->count = 0;
    vb->data = 0;
    fn_1_912C(vb, size, &lbl_1_data_2D0);
    vc = &fx->bufB;
    vd = vc;
    vd->unk0 = 0;
    vd->count = 0;
    vd->data = 0;
    fx->sizeA = lbl_1_rodata_4A8;
    fx->sizeB = lbl_1_rodata_4A8;
    fn_1_D278(0x9B0013);
    fn_1_1D488(&fx->model, 4);
    PSMTXIdentity(fx->mtx[0]);
    PSMTXIdentity(fx->mtx[1]);
    PSMTXIdentity(fx->mtx[2]);
    PSMTXIdentity(fx->mtx[3]);
    buf = &fx->bufA.data;
    buf2 = *buf;
    buf3 = buf2;
    fn_1_1ABEC(fx->cap, buf3, 0x140, 0xF0, 4, 0, 0, 1, 0);
    fn_1_1C330(fx->blur, fn_1_D278(0x9B0012), (struct M777VecV_s *)&fx->bufB, 0);
    return fx;
}

#pragma dont_inline off
M777FX *fn_1_83B8(M777FX *fx, s16 del)
{
    if (fx != 0) {
        fx->vt = lbl_1_data_2D4;
        fx->vt2 = lbl_1_data_2D4 + 4;
        if (&fx->bufB != 0) {
            if (&fx->bufB != 0) {
                if (&fx->bufB != 0) {
                    void **const *p = &fx->bufB.data;

                    if (*p != 0) {
                        void ***q = &fx->bufB.data;
                        void **d = *q;

                        fn_1_E7E0(d);
                    }
                }
            }
        }
        if (&fx->bufA != 0) {
            if (&fx->bufA != 0) {
                if (&fx->bufA != 0) {
                    void **const *p = &fx->bufA.data;

                    if (*p != 0) {
                        void ***q = &fx->bufA.data;
                        void **d = *q;

                        fn_1_E7E0(d);
                    }
                }
            }
        }
        if (&fx->cap != 0) {
            lbl_1_bss_50 = 0;
        }
        if (fx != 0) {
            fx->vt = lbl_1_data_D0;
            fx->vt2 = lbl_1_data_D0 + 4;
            fn_1_1AB34(&fx->model, 0);
            fn_1_18628(fx, 0);
        }
        if (del > 0) {
            fn_1_E7E0(fx);
        }
    }
    return fx;
}
#pragma dont_inline on

M777VEC *fn_1_8298(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

M777VEC *fn_1_832C(M777VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

extern f32 lbl_1_bss_150; /* texture scale divisor */
extern f32 lbl_1_bss_154;

/* Camera position and the far plane stretched for the effect texture. */
void fn_1_8508(Vec *position, f32 *farPlane)
{
    Vec scratchPos;
    f32 scratchPersp;

    Hu3DCameraPosGet(1, position, &scratchPos, &scratchPos);
    Hu3DCameraPerspectiveGet(1, &scratchPersp, &scratchPersp, farPlane);
    *farPlane *= 1.6;
}

/* Per-frame update of the four texture matrices around the camera, scrolling the two layers. */
void fn_1_8578(M777FX *fx)
{
    Vec camPos;
    Vec scratchVec;
    f32 farPlane;
    f32 scratchPersp;
    f32 scale;

    Hu3DCameraPosGet(1, &camPos, &scratchVec, &scratchVec);
    Hu3DCameraPerspectiveGet(1, &scratchPersp, &scratchPersp, &farPlane);
    farPlane *= 1.6;
    PSMTXScale(fx->mtx[0], farPlane, 1.0f, farPlane);
    PSMTXTransApply(fx->mtx[0], fx->mtx[0], camPos.x, lbl_1_bss_154, camPos.z);
    fx->sizeA = fx->sizeA - lbl_1_bss_150 / fn_1_380(7);
    fx->sizeB = fx->sizeB - lbl_1_bss_150 / fn_1_380(0x11);
    scale = farPlane / lbl_1_bss_150;
    PSMTXScale(fx->mtx[1], -scale, -scale, 1.0f);
    PSMTXTransApply(fx->mtx[1], fx->mtx[1], -(camPos.x + 0.5 * fx->sizeA) / lbl_1_bss_150,
                    -(camPos.z + 0.8 * fx->sizeB) / lbl_1_bss_150, 0.0f);
    PSMTXScale(fx->mtx[2], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[2], fx->mtx[2], (camPos.x - fx->sizeA) / lbl_1_bss_150,
                    (camPos.z + fx->sizeB) / lbl_1_bss_150, 0.0f);
    PSMTXScale(fx->mtx[3], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[3], fx->mtx[3], camPos.x / lbl_1_bss_150, camPos.z / lbl_1_bss_150, 0.0f);
}

#pragma dont_inline off
/* Copies the framebuffer into the effect's half size RGB565 texture. */
void fn_1_8838(M777FX *fx, Mtx *mtx)
{
    void ***pd;
    void **d;
    void **d2;

    GXSetTexCopySrc(0, 0, 0x280, 0x1E0);
    GXSetTexCopyDst(0x140, 0xF0, GX_TF_RGB565, 1);
    pd = &fx->bufA.data;
    d = *pd;
    d2 = d;
    GXCopyTex(d2, 0);
    GXPixModeSync();
}

/* Binds the captured texture and composes its projection with the camera matrix. */
void fn_1_88B8(M777FX *fx, GXTexMapID map, u32 id, Mtx mtx)
{
    Mtx proj;
    f32 fov;
    f32 nearFar;

    fn_1_1AD4C((GXTexObj *)fx->cap, map);
    Hu3DCameraPerspectiveGet(1, &fov, &nearFar, &nearFar);
    C_MTXLightPerspective(proj, fov, 1.2f, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, mtx, proj);
    GXLoadTexMtxImm(proj, id, GX_MTX3x4);
}

/* Binds the blur texture and its texture matrix. */
void fn_1_8970(M777FX *fx, GXTexMapID map, u32 id)
{
    fn_1_1AD4C((GXTexObj *)fx->blur, map);
    GXLoadTexMtxImm(fx->mtx[2], id, GX_MTX2x4);
}

void fn_1_89BC(M777FX *fx, s32 map, u32 id)
{
    fn_1_D354(0x9B0013, 0, map, 1, 1);
    GXLoadTexMtxImm(fx->mtx[3], id, GX_MTX2x4);
}

void fn_1_8A14(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord)
{
    GXSetIndTexOrder(stage, coord, map);
    GXSetIndTexCoordScale(stage, GX_ITS_1, GX_ITS_1);
}

/* ---- Slice 0x8A64-0xB8C8: water composite draw, byte vector, team sort, static constants, viewport / sound helpers ---- */

extern f32 lbl_1_rodata_4D8;
extern f32 lbl_1_rodata_4DC;
extern GXColor lbl_1_rodata_4A4;
extern f32 lbl_1_rodata_4E4[3][2][3];
extern GXVtxDescList lbl_1_rodata_52C[];
extern GXVtxAttrFmtList lbl_1_rodata_54C[];
extern u8 lbl_1_rodata_5A0[];
extern u8 lbl_1_rodata_4A0[];
extern u8 lbl_1_rodata_660[];
extern u8 lbl_1_rodata_6E0[];

void fn_1_9020(M777FX *fx);

#pragma dont_inline off

/* Draws the 4 stage water composite: framebuffer capture, indirect warp through the two scrolling textures, then the disc mesh. */
void fn_1_8A64(M777FX *fx, Mtx mtx)
{
    Mtx combined;
    void ***pd;
    void **d;
    void **d2;

    PSMTXConcat(mtx, fx->mtx[0], combined);
    GXLoadPosMtxImm(combined, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetTexCopySrc(0, 0, 0x280, 0x1E0);
    GXSetTexCopyDst(0x140, 0xF0, GX_TF_RGB565, 1);
    pd = &fx->bufA.data;
    d = *pd;
    d2 = d;
    GXCopyTex(d2, 0);
    GXPixModeSync();
    fn_1_88B8(fx, GX_TEXMAP0, 0x1E, combined);
    fn_1_8970(fx, GX_TEXMAP1, 0x21);
    fn_1_89BC(fx, 2, 0x24);
    GXLoadTexMtxImm(fx->mtx[1], 0x27, GX_MTX2x4);
    GXSetNumTexGens(4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, 0x1E, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, 0x27, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, 0x21, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX0, 0x24, 0, 0x7D);
    GXSetIndTexMtx(GX_ITM_0, lbl_1_rodata_4E4[0], 0);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_4E4[1], 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_4E4[2], 0);
    GXSetNumIndStages(2);
    fn_1_8A14(0, GX_INDTEXSTAGE0, GX_TEXMAP1, GX_TEXCOORD2);
    fn_1_8A14(0, GX_INDTEXSTAGE1, GX_TEXMAP2, GX_TEXCOORD3);
    GXSetTevKColor(GX_KCOLOR0, lbl_1_rodata_4A4);
    GXSetNumTevStages(4);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, 1, 0, GX_ITM_0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE1, 1, 0, GX_ITM_1);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXA, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_CPREV, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE3, GX_INDTEXSTAGE1, 1, 0, GX_ITM_2);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K0_A);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD2, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    GXSetCullMode(GX_CULL_BACK);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetZCompLoc(1);
    GXSetZMode(1, GX_LESS, 1);
    GXSetAlphaCompare(GX_ALWAYS, 255, GX_AOP_OR, GX_ALWAYS, 255);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    fn_1_9020(fx);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetNumIndStages(0);
}

/* Submits the indexed disc mesh. */
void fn_1_9020(M777FX *fx)
{
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_52C);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_54C);
    GXSetArray(GX_VA_POS, lbl_1_rodata_5A0, 6);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_4A0, 2);
    GXSetArray(GX_VA_TEX0, lbl_1_rodata_660, 4);
    GXCallDisplayList(lbl_1_rodata_6E0, 0x60);
}

/* Byte vector destructor (operator delete on the buffer, then on self). */
M777VEC *fn_1_90A8(M777VEC *v, s16 del)
{
    void ***p;
    void ***q;
    void **d;

    if (v != 0) {
        p = &v->data;
        if (*p != 0) {
            q = &v->data;
            d = *q;
            fn_1_E7E0(d);
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

/* vector<char>(n, val). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_912C {
extern "C" char lbl_1_data_30D[];
extern "C" char lbl_1_data_2F8[];
extern "C" void fn_1_912C(__vector<s8, lbl_1_data_30D> *self, u32 count, const s8 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_2F8);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        s8 *out;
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

/* Static constructor: 5 min in frames, 1800, finish line x 5700, 0.2724, texture scale 1200 and y offset 0 (the water effect). */
extern s32 lbl_1_bss_140;
extern s32 lbl_1_bss_144;
extern f32 lbl_1_bss_148;
extern f32 lbl_1_bss_14C;

void fn_1_9224(void)
{
    lbl_1_bss_140 = fn_1_354(5);
    lbl_1_bss_144 = 0x708;
    lbl_1_bss_148 = 5700.0f;
    lbl_1_bss_14C = 0.27240694f;
    lbl_1_bss_150 = 1200.0f;
    lbl_1_bss_154 = 0.0f;
}

/* Secondary base thunks of the water effect (this - 0x10): draw and delete. */
asm void fn_1_9320(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8A64
}

asm void fn_1_9328(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_83B8
}

/* ---- Ranking: sort the player slots by team group (key = slot | grp << 16), then keep the slot ---- */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M777ICmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M777ICMP;

extern s32 lbl_1_bss_158;
extern s8 lbl_1_bss_15C;

void fn_1_9734(s32 *first, s32 *last);
void fn_1_9998(s32 *a, s32 *b, s32 *c);
s32 *fn_1_9A88(s32 *first, s32 *last, M777ICMP *cmp);
s32 *fn_1_9DB4(s32 *first, s32 *last, M777ICMP *cmp);
void fn_1_A19C(s32 *first, s32 *last);

void fn_1_9330(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9734(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */
void fn_1_93E4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9734(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_94C0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9734(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

void fn_1_959C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9734(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts all 8 players in place (the world setup uses it to get the slot order). */
void fn_1_9678(u32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9734((s32 *)out, (s32 *)out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#define M777_ISWAP(a, b)    \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_158. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_9734 {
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
extern "C" void fn_1_A19C(s32 *first, s32 *last);
extern "C" void fn_1_9998(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_9A88(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_9DB4(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_158;
extern "C" s8 lbl_1_bss_15C;
extern "C" void fn_1_9734(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_A19C(first, last);
            return;
        }
        if (!lbl_1_bss_15C) { /* the static sample offset is set on the first use */
            lbl_1_bss_158 = -4;
            lbl_1_bss_15C = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_158 % 5);
        if (++lbl_1_bss_158 >= 5) {
            lbl_1_bss_158 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_158 % cycle);
        if (++lbl_1_bss_158 >= 5) {
            lbl_1_bss_158 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_9998(left, right, pivot);
        sort_less before;
        left = fn_1_9A88(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_9DB4(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_9734(first, left);
            first = left;
        } else {
            fn_1_9734(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_9998(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M777_ISWAP(a, b);
        } else {
            if (*b < *a) {
                M777_ISWAP(a, b);
            }
            if ((u8)ac) {
                M777_ISWAP(b, c);
            } else {
                M777_ISWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
u8 M777_ILt0(s32 *a, s32 *b)
{
    return *a < *b;
}

u8 M777_ILt1(M777ICMP *c, s32 *a)
{
    return M777_ILt0(a, c->piv);
}

u8 M777_IGt0(s32 *a, s32 *b)
{
    return *a < *b;
}

u8 M777_IGt1(M777ICMP *c, s32 *a)
{
    return M777_IGt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_9A88 {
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
extern "C" s32 *fn_1_9A88(s32 *first, s32 *last, const before_pivot &pred)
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
namespace __fn_1_9DB4 {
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
extern "C" s32 *fn_1_9DB4(s32 *first, s32 *last, const not_after_pivot &pred)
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
void fn_1_A19C(s32 *first, s32 *last)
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
                M777_ISWAP(m3, first);
            }
            first++;
        }
    }
}

/* ---- Viewport / camera / positional sound helpers (same code as m782DLL and m784DLL) ---- */

/* One entry per camera bit: the range a sound pans over. */
typedef struct M777SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M777SNDVIEW;

extern M777SNDVIEW lbl_1_data_328[16];

#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_A23C(u16 mask)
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

M777SNDVIEW *fn_1_A2A0(u16 mask)
{
    s32 i;
    M777SNDVIEW *v;

    v = lbl_1_data_328;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_328;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_A304(Vec *pos, Vec *out, HU3D_CAMERA *cam, M777SNDVIEW *view)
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
s32 fn_1_A458(f32 dist)
{
    M777PAIR *r = &lbl_1_data_3E8;
    f32 t;
    s32 v;

    if (dist < r->x) {
        dist = r->x;
    }
    if (dist > r->y) {
        dist = r->y;
    }
    t = 1.0 - (dist - r->x) / (r->y - r->x);
    t = t * t;
    v = (s32)((f32)r->a + t * (f32)(r->b - r->a));
    return v;
}

s16 M777_Vol(f32 dist)
{
    M777PAIR *r = &lbl_1_data_3E8;
    f32 t;
    s32 v;

    if (dist < r->x) {
        dist = r->x;
    }
    if (dist > r->y) {
        dist = r->y;
    }
    t = 1.0 - (dist - r->x) / (r->y - r->x);
    t = t * t;
    v = (s32)((f32)r->a + t * (f32)(r->b - r->a));
    return v;
}

/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_A54C(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_A6BC(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M777SNDVIEW *v;
    s32 i;

    v = lbl_1_data_328;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_A71C(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_A6BC(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_A6BC(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_A6BC(1, 0x30, 0x40, 0.59999996f);
        fn_1_A6BC(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_A6BC(5, 0x30, 0x40, 1.2f);
        fn_1_A6BC(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_A6BC(1, 0x30, 0x38, 0.29999998f);
        fn_1_A6BC(2, 0x38, 0x40, 0.29999998f);
        fn_1_A6BC(4, 0x40, 0x48, 0.29999998f);
        fn_1_A6BC(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_AB44(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_A23C(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_A458(PSVECMag(&d));
}

f32 M777_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M777SNDVIEW *view)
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

s16 fn_1_ACC8(u16 mask, Vec *pos)
{
    M777SNDVIEW *view = fn_1_A2A0(mask);
    Vec out;

    M777_Proj(pos, &out, fn_1_A23C(mask), view);
    return fn_1_A54C(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
typedef struct M784SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M784SNDVIEW;

void fn_1_AF60(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = (M784SNDVIEW *)fn_1_A2A0(mask);
    dist = M777_Proj(pos, &out, fn_1_A23C(mask), (M777SNDVIEW *)view);
    *vol = (s16)fn_1_A458(dist);
    *pan = fn_1_A54C(&out.x, (s32 *)view);
}

void fn_1_B340(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_ACC8(mask, pos));
}

void fn_1_B600(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_ACC8(mask, pos), delay);
}
#pragma dont_inline on

/* ---- Slice 0xB8C8-0xE8A8: positional sound wrappers, sprite cache (std::map), operator new heap ---- */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_B8C8 {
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
extern "C" CameraSoundParam lbl_1_data_328[16];
extern "C" SoundVolumeCurve lbl_1_data_3E8;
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
    CameraSoundParam *param = lbl_1_data_328;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_328;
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
    SoundVolumeCurve *param = &lbl_1_data_3E8;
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
extern "C" void fn_1_B8C8(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_BCC0 {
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
extern "C" CameraSoundParam lbl_1_data_328[16];
extern "C" SoundVolumeCurve lbl_1_data_3E8;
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
    CameraSoundParam *param = lbl_1_data_328;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_328;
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
    SoundVolumeCurve *param = &lbl_1_data_3E8;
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
extern "C" void fn_1_BCC0(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_C0C0(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_ACC8(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_C390(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_ACC8(mask, pos));
}

s32 fn_1_C650(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_A23C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_A458(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_C7F0(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_A23C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_A458(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_C988 {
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
extern "C" CameraSoundParam lbl_1_data_328[16];
extern "C" SoundVolumeCurve lbl_1_data_3E8;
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
    CameraSoundParam *param = lbl_1_data_328;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_328;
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
    SoundVolumeCurve *param = &lbl_1_data_3E8;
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
extern "C" void fn_1_C988(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_CDD4(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline on

extern char lbl_1_data_3F8[];
extern char lbl_1_data_413[];
extern char lbl_1_data_430[];
extern char lbl_1_data_43C[];
extern char lbl_1_data_444[];
extern s32 lbl_1_rodata_290;
extern s32 lbl_1_rodata_7D0;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

/* Free-list heap behind operator new / delete (new.cpp). Blocks have a 0x20 byte header; size < 0 = in use. */
typedef struct HeapBlk_s HEAPBLK;
struct HeapBlk_s {
    /* 0x00 */ HEAPBLK *prev;
    /* 0x04 */ HEAPBLK *next;
    /* 0x08 */ HEAPBLK *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};

typedef struct OpHeap_s {
    /* 0x00 */ HEAPBLK *freeHead;
    /* 0x04 */ HEAPBLK *last;
    /* 0x08 */ s32 count;
} OPHEAP;

extern OPHEAP *lbl_1_bss_168;

/* Red-black tree node of the sprite cache; bit 0 of parent is the colour (1 = red). */
typedef struct SprNode_s SPRNODE;
typedef struct SprPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ ANIMDATA *val;
} SPRPAIR;

struct SprNode_s {
    /* 0x00 */ SPRNODE *left;
    /* 0x04 */ SPRNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRPAIR pair;
};

/* The map object. `root` doubles as the header node: &root is end(), root is end()->left. */
typedef struct SprCache_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE *begin;
} SPRCACHE;

extern SPRCACHE *lbl_1_bss_160;

#pragma dont_inline on
extern void *fn_1_EB2C(OPHEAP *h, u32 n);
extern void fn_1_E98C(OPHEAP *h, void *p);
extern OPHEAP *fn_1_E93C(void *mem, s32 size);
extern void fn_1_E444(void);
extern SPRNODE *fn_1_D640(SPRNODE **out, SPRCACHE *m, s32 *key);
extern SPRPAIR *fn_1_D518(SPRCACHE *m, s32 *key);
extern SPRNODE *fn_1_DBF8(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_D74C(SPRCACHE *m, SPRNODE *n);
extern void fn_1_DBB8(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern void fn_1_E1A0(SPRNODE *x, SPRNODE **root);
extern void fn_1_E268(SPRNODE *x, SPRNODE **root);
extern void fn_1_DD60(SPRNODE *x, SPRNODE *root);
/* ---- Sprite cache: lazily creates the map ---- */

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline on

void fn_1_CE0C(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp[2];

    m = lbl_1_bss_160;
    if (m == 0) {
        n = fn_1_E6E0(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_160 = self;
            base = self;
            fn_1_DBB8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_CE8C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_D74C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

#pragma dont_inline on
#pragma dont_inline off
void fn_1_CF10(void)
{
    SPRCACHE *t = lbl_1_bss_160;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_D74C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_160 = NULL;
        }
        fn_1_E7E0(m);
    }
}
#pragma dont_inline on

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

#pragma dont_inline off
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_CFAC(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_160;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_D640(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_D518(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline on

void fn_1_D06C(void)
{
    SPRCACHE *self;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_160;

    if (m == 0) {
        SPRCACHE *n = fn_1_E6E0(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_160 = self;
            base = self;
            fn_1_DBB8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
void fn_1_D0EC(void)
{
    SPRCACHE *t = lbl_1_bss_160;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_D74C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_160 = NULL;
        }
        fn_1_E7E0(m);
    }
}
#pragma dont_inline on

/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
void fn_1_D188(u32 *ids, s32 count)
{
    u32 *end = ids + count;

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
        a = lbl_1_bss_160;
        b = a;
        m = b;
        m2 = m;
        fn_1_D640(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (SPRNODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;

            (void)pp; // MATCH HACK
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = &fn_1_D518(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off
ANIMDATA *fn_1_D278(s32 id)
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
        SPRCACHE *a = lbl_1_bss_160;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_D640(&it.n, m2, &k);
    cur = it;
    e = m;
    {
        SPRNODE **er = &e->root;

        en = (SPRNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = &fn_1_D518(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma dont_inline on

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_D354 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_D640(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_D518(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_D640(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_D518(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_160;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_160;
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
extern "C" void fn_1_D354(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off
SPRCACHE *fn_1_D49C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_D74C(m, *q);
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Key comparator (std::less<int>). */
#pragma dont_inline off
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
#pragma dont_inline on

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_D518 {
extern "C" __int_map::node *fn_1_DBF8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_D518(__int_map *self, const s32 &key)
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
        return fn_1_DBF8(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_D640 {
extern "C" __iterator fn_1_D640(__int_map *self, const s32 &key)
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

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_D74C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_D74C(m, (c)->right); \
    } \
    fn_1_DBB4(m); \
    fn_1_E3BC(m, &(c)->pair); \
    fn_1_E394(fn_1_DBAC((u8 *)m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_DBB4(m); \
    fn_1_DBAC((u8 *)m); \
    fn_1_E7E0(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_E390(m); \
    fn_1_E38C(&m->root); \
    fn_1_E7E0(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_D74C(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_DBB4(m);      fn_1_DBAC((u8 *)((SPRCACHE *)m));      fn_1_E7E0(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_DBB4(m);      fn_1_DBAC((u8 *)((SPRCACHE *)m));      fn_1_E7E0(b);      }      fn_1_E390(m);      fn_1_E38C(&m->root);      fn_1_E7E0(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_DBB4(m);      fn_1_DBAC((u8 *)((SPRCACHE *)m));      fn_1_E7E0(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D74C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D74C(m, (c)->right);      }      fn_1_E3BC(fn_1_DBB4(m), &(c)->pair);      fn_1_E394(fn_1_DBAC((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_DBB4(m);      fn_1_DBAC((u8 *)((SPRCACHE *)m));      fn_1_E7E0(b);      }      fn_1_E390(m);      fn_1_E38C(&m->root);      fn_1_E7E0(a);
    }
    (void)n;
    fn_1_E7E0(n);
}

void fn_1_DBB8(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
#pragma dont_inline on
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_RED(n) ((n)->parent & 1)

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_DBF8 {
extern "C" char lbl_1_data_413[];
extern "C" void fn_1_DD60(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_3F8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_413> __map_lbl_1_data_413;
extern "C" __map_lbl_1_data_413::node *fn_1_DBF8(__map_lbl_1_data_413 *self, __map_lbl_1_data_413::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_3F8);
    }
    __map_lbl_1_data_413::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_DD60(added, self->root());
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
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_DD60 {
extern "C" void fn_1_E268(__node_base *p, __node_base *&root);
extern "C" void fn_1_E1A0(__node_base *p, __node_base *&root);
extern "C" void fn_1_DD60(__node_base *p, __node_base *root)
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
                    fn_1_E268(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_E1A0(p->parent->parent, root);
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
                    fn_1_E1A0(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_E268(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off
/* Right rotation: the left child moves up. */
void fn_1_E1A0(SPRNODE *x, SPRNODE **root)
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
void fn_1_E268(SPRNODE *x, SPRNODE **root)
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

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_E3C0(s32 size)
{
    void *p;

    switch (lbl_1_rodata_7D0) {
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

/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_E444(void)
{
    if (lbl_1_bss_168 == 0) {
        s32 size = lbl_1_rodata_290;
        void *mem;

        switch (lbl_1_rodata_7D0) {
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
            lbl_1_bss_168 = fn_1_E93C(m2, size);
        }
    }
}

typedef struct M777Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M777DELEGATE;
/* Member call thunks. */
asm void fn_1_E604(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_E604
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_E604:
    mtctr r12
    bctr
}

asm void fn_1_E638(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_E638
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_E638:
    mtctr r12
    bctr
}

asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_E66C
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_E66C:
    mtctr r12
    bctr
}

asm void fn_1_E694(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_E694
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_E694:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M777DELEGATE *fn_1_E6BC(s32 adj, M777DELEGATE *src, M777DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_E6E0(u32 size)
{
    void *p;

    if (lbl_1_bss_168 == 0) {
        fn_1_E444();
    }
    p = fn_1_EB2C(lbl_1_bss_168, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_430, lbl_1_data_43C, 0x20);
    return p;
}

void *fn_1_E760(u32 size)
{
    void *p;

    if (lbl_1_bss_168 == 0) {
        fn_1_E444();
    }
    p = fn_1_EB2C(lbl_1_bss_168, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_430, lbl_1_data_43C, 0x20);
    return p;
}

void fn_1_E7E0(void *ptr)
{
    lbl_1_bss_168 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_444, lbl_1_data_43C, 0x26);
    fn_1_E98C(lbl_1_bss_168, ptr);
}

void fn_1_E844(void *ptr)
{
    lbl_1_bss_168 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_444, lbl_1_data_43C, 0x26);
    fn_1_E98C(lbl_1_bss_168, ptr);
}

/* ---- Slice 0xE8A8-0x11A88: free-list heap internals, camera look helpers, camera solver, vector templates ---- */

/* Same code as m784DLL 0x11464..0x142DC. */

extern f32 lbl_1_rodata_868;
extern f32 lbl_1_rodata_86C;
extern f32 lbl_1_rodata_870;
extern f32 lbl_1_rodata_8B4;
extern f32 lbl_1_rodata_8B8;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_8CC;
extern f32 lbl_1_rodata_8D0;
extern f32 lbl_1_rodata_8D4;
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8DC;
extern f32 lbl_1_rodata_8E0;
extern f32 lbl_1_rodata_924;
extern f32 lbl_1_rodata_928;
extern f32 lbl_1_rodata_930;
extern char lbl_1_data_46D[];
extern char lbl_1_data_487[];
extern char lbl_1_data_4A4[];
extern char lbl_1_data_500[];

extern void *fn_1_E6E0(u32 size);
extern void fn_1_EA70(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_EAB4(OPHEAP *h, void *base, s32 size);
extern HEAPBLK *fn_1_EB94(OPHEAP *h, s32 size);
extern void *fn_1_E8A8(OPHEAP *h, HEAPBLK *blk, s32 size);
extern void fn_1_EFD0(M777CAM *look, Vec *x, Vec *y, Vec *z);
extern void fn_1_709C(M777VEC *v, u32 n, void **val);
extern s32 fn_1_F87C(struct M777Solve_s *s, M777CAM *look, M777SVEC *arr);
extern void fn_1_FA44(struct M777Solve_s *s, void *b);
extern void fn_1_FBE4(struct M777Solve_s *s);
extern void fn_1_FEBC(struct M777Solve_s *s);
extern void fn_1_FF90(struct M777Solve_s *s, void *b);
extern void fn_1_102A0(struct M777Solve_s *s, M777CAM *look);
extern void fn_1_F7EC(struct M777Solve_s *s, M777CAM *look, void *b, M777SVEC *arr);
extern void fn_1_10ED0(M777SVEC *v);
extern void fn_1_10CAC(M777SVEC *v, u32 n);
extern void fn_1_10584(M777SVEC *v, u32 n);
extern void fn_1_106B8(M777SVEC *v, Vec *pos, u32 n, Vec *val);
extern void fn_1_1D488(M777MODEL *m, s16 layer);
extern void fn_1_1E250(M777MODEL *m, f32 v, u8 n);
struct M777CamMotion_s;
extern void fn_1_119A0(struct M777CamMotion_s *thisP, u16 bit);
struct M777CamMotion_s;
extern s32 fn_1_11ADC(struct M777CamMotion_s *m);

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_E8A8(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_E93C(void *mem, s32 size)
{

    OPHEAP *h = *(OPHEAP **)&mem;

    size -= 0xC;
    fn_1_EAB4(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_E98C(OPHEAP *h, void *p)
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
        fn_1_EA70(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_EA70(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_EA70(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_EAB4(OPHEAP *h, void *base0, s32 size)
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

#pragma dont_inline off
static s32 M777_HeapAlign(u32 n)
{
    return ((n + 0x1F) & ~0x1F) + 0x20;
}

void *fn_1_EB2C(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_E8A8(h, fn_1_EB94(h, n), n);
}
#pragma dont_inline on

/* First fit search of the free list. */
HEAPBLK *fn_1_EB94(OPHEAP *h, s32 size)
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

/* ---- Camera look-at helpers (M777CAM: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_EBEC(M777CAM *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_EFD0(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline reset
/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_F7EC. */
typedef struct M777Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M777SVEC a; /* Vec[] sphere centers */
    /* 0x40 */ M777SVEC b; /* f32[] sphere radii */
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
} M777SOLVE;


/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_ECB0(M777CAM *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_EFD0(look, &x, &y, &z);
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

/* Rolls the up vector around the view direction. */
void fn_1_EF08(M777CAM *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_EF74(M777CAM *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_EFD0(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_EFD0(M777CAM *look, Vec *x, Vec *y, Vec *z)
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

/* Moves the camera by v given in view space. */
void fn_1_F0CC(M777CAM *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_F134(look, &d);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_F188(void *p)
{
#define LK ((M777CAM *)p)
    LK->up.x = lbl_1_rodata_868;
    LK->up.y = lbl_1_rodata_86C;
    LK->up.z = lbl_1_rodata_868;
    LK->pos.x = lbl_1_rodata_868;
    LK->pos.y = lbl_1_rodata_868;
    LK->pos.z = lbl_1_rodata_870;
    LK->target.x = lbl_1_rodata_868;
    LK->target.y = lbl_1_rodata_868;
    LK->target.z = lbl_1_rodata_868;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_F21C(M777CAM *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_F288(M777CAM *look, Vec *a, Vec *b, f32 t)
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

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_F3F8(M777CAM *look, M777VIEW *b, M777VEC *list)
{
    M777SOLVE s;
    M777SOLVE *sp = &s;
    M777SVEC *va = &sp->a;
    M777SVEC *va2 = va;
    M777SVEC *vb;
    M777SVEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_F7EC(&s, look, b, (M777SVEC *)list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_E7E0(d);
    }
    fn_1_10F2C(&s.a, 0);
    return res;
}

M777SOLVE *fn_1_F4C4(M777SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_E7E0(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_10F2C(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_E7E0(s);
        }
    }
    return s;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M777SVEC *fn_1_F590(M777SVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

M777SVEC *fn_1_F624(M777SVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

/* Single target version of fn_1_F3F8. */
typedef struct M782Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M782VEC;

typedef struct M782Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M777LOOK;

typedef struct M782Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M782VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M782VEC b; /* f32[] sphere radii */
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
} M782SOLVE;

f32 fn_1_F6B0(M777LOOK *look, void *b, void *target)
{
    M782SOLVE s;
    M782VEC list;
    M782VEC *lp = &list;
    M782VEC *lp2;
    M782SOLVE *sp;
    M782VEC *va;
    M782VEC *va2;
    M782VEC *vb;
    M782VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_709C((M777VEC *)lp2, 1, (void * *)((s32 *)&target));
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
    fn_1_F7EC((struct M777Solve_s *)(&s), (M777CAM *)look, b, (M777SVEC *)(&list));
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_E7E0(d);
    }
    (extern M782VEC *)fn_1_10F2C((M777SVEC *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_E7E0(d2);
    }
    return ret;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_F7EC(M777SOLVE *s, M777CAM *look, void *b, M777SVEC *arr)
{
    if (fn_1_F87C(s, look, arr) > 0) {
        fn_1_FA44(s, b);
        fn_1_FBE4(s);
        fn_1_FEBC(s);
        fn_1_FF90(s, b);
        fn_1_102A0(s, look);
    }
}

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */


/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M777Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M777SPHERE;


/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M777IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M777INTVEC;
s32 fn_1_F87C(M777SOLVE *s, M777CAM *look, M777SVEC *arr)
{
    f32 r;
    M777SPHERE **volatile ptmp;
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
    M777SPHERE *sp;
    M777SPHERE ***pd;
    M777SPHERE **pp;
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
    fn_1_10ED0(&s->a);
    s->b.count = 0;
    fn_1_10CAC(&s->a, cnt);
    fn_1_10584(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M777SPHERE ***)&arr->data;
        ptmp = (M777SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_8B4) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_106B8(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_2D58((M777VEC *)((M777INTVEC *)&s->b), (void * *)((s32 *)dstB), 1, (void * *)((s32 *)&r));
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
static f32 M777_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M777_Min2(f32 a, f32 b)
{
    return M777_Min1(a, b);
}

static f32 M777_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M777_Max2(f32 a, f32 b)
{
    return M777_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_FA44 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_8B8; /* one half */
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
extern "C" void fn_1_FA44(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_8B8);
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
namespace __fn_1_FBE4 {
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
extern "C" void fn_1_FBE4(CameraFitter *self)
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
void fn_1_FEBC(M777SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M777_Max2(s->sx, s->sy);
}
#pragma dont_inline on

#pragma dont_inline off
static f32 M777_Clamp01(f32 x)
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
void fn_1_FF90(M777SOLVE *s, void *b)
{
#define vp ((M777VIEW *)b)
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
        k = M777_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M777_Clamp01(vp->biasX);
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
void fn_1_102A0(M777SOLVE *s, M777CAM *look)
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

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_10368(M777VIEW *v)
{
    v->w = lbl_1_rodata_8C8;
    v->h = lbl_1_rodata_8CC;
    v->mLeft = lbl_1_rodata_8D0;
    v->mRight = lbl_1_rodata_8D0;
    v->mTop = lbl_1_rodata_8D4;
    v->mBottom = lbl_1_rodata_8D4;
    v->fov = lbl_1_rodata_8D8;
    v->biasX = lbl_1_rodata_8B8;
    v->biasY = lbl_1_rodata_8B8;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_103FC(M777VIEW *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_8DC * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_10474(M777VIEW *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_8E0 * v->fov;
}

#pragma dont_inline off
#pragma dont_inline on

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_10584 {
extern "C" char lbl_1_data_46D[];
extern "C" char lbl_1_data_4A4[];
extern "C" void fn_1_10584(__vector<u32, lbl_1_data_46D> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_4A4);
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

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_106B8 {
extern "C" char lbl_1_data_46D[];
extern "C" char lbl_1_data_487[];
extern "C" void fn_1_106B8(__vector<__vec3, lbl_1_data_46D> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_487);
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
            __vector<__vec3, lbl_1_data_46D> temporary(self->allocator_ref());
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

/* vector<Vec>::reserve(n). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_10CAC {
extern "C" char lbl_1_data_46D[];
extern "C" char lbl_1_data_4A4[];
extern "C" void fn_1_10CAC(__vector<__vec3, lbl_1_data_46D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_4A4);
        }
        __vector<__vec3, lbl_1_data_46D> temporary(self->allocator_ref());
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
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M777_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_10ED0 {
extern "C" void fn_1_10ED0(__vector<__vec3> *self)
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

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10F2C {
extern "C" __vector<__vec3> *fn_1_10F2C(__vector<__vec3> *self, s16 flags)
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

#pragma dont_inline on

/* ---- Camera pose / camera motion wrappers ---- */

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M777CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M777CAMMOTION;


/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_10FD0(M777CAM *look, M777POSE *pose)
{
    Mtx m;

    PSMTXQuat(m, &pose->rot);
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

#pragma dont_inline off
/* Pose of a look. */
void fn_1_11070(M777CAM *look, M777POSE *pose)
{
    Mtx m;

    fn_1_F078(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->rot, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_110D4(M777CAM *out, M777POSE *a, M777POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->rot, &b->rot, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_924 - t);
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
static void M777_BlendLook(M777CAM *out, M777POSE *a, M777POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->rot, &b->rot, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_924 - t);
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
void fn_1_111E4(M777CAM *out, M777CAM *a, M777CAM *b, f32 t)
{
    M777POSE pa;
    M777POSE pb;

    fn_1_11070(a, &pa);
    fn_1_11070(b, &pb);
    M777_BlendLook(out, &pa, &pb, t);
}
#pragma dont_inline on


/* ---- Camera focus nodes (camera targets collected by fn_1_1163C) ---- */

M777FOCUS *fn_1_11354(M777FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_117BC((u8 *)p);
    p->w = lbl_1_rodata_928;
    return p;
}

extern void fn_1_11540(M777FOCUS *dst, M777FOCUS *src);

/* Copy constructor. */
M777FOCUS *fn_1_113CC(M777FOCUS *p, M777FOCUS *src)
{
    fn_1_11540(p, src);
    fn_1_117BC((u8 *)p);
    return p;
}

M777FOCUS *fn_1_11410(M777FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_117BC((u8 *)p);
    return p;
}

M777FOCUS *fn_1_114A4(M777FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_117BC((u8 *)p);
    p->w = lbl_1_rodata_928;
    return p;
}

void fn_1_11540(M777FOCUS *dst, M777FOCUS *src)
{
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
    dst->w = src->w;
    dst->val = src->val;
    dst->flagA = (u8)src->flagA;
    dst->flagB = (u8)src->flagB;
}

#pragma dont_inline off
/* Appends every active focus node with the given id to the list. */
void fn_1_1163C(M777VEC *list, s32 idx)
{
    M777FOCUS *it = lbl_1_bss_178;

    while (it != 0) {
        if (it->flagA && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            fn_1_2D58(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_116FC(M777VEC *list, s32 idx)
{
    M777FOCUS *it = lbl_1_bss_178;

    while (it != 0) {
        if (it->flagB && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            fn_1_2D58(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

#pragma dont_inline on

/* Unlinks a node from the focus list. */
void fn_1_117DC(M777FOCUS *p)
{
    M777FOCUS **link = (M777FOCUS **)&lbl_1_bss_178;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M777CAMMOTION *fn_1_11878(M777CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1854C(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_500;
    thisP->vtbl = lbl_1_data_500 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_119A0(thisP, bit);
    fn_1_1D0F4((M777MODEL *)thisP, 0x40000002);
    return thisP;
}

M777CAMMOTION *fn_1_11910(M777CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_500;
        thisP->vtbl = lbl_1_data_500 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_18628(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1D0AC((M777MODEL *)thisP, -1);
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

void fn_1_119A0(M777CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1D0AC((M777MODEL *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1D488((M777MODEL *)thisP, 0);
    fn_1_1E250((M777MODEL *)thisP, lbl_1_rodata_930, 1);
}

void fn_1_11A2C(M777CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_11ADC((struct M777CamMotion_s *)thisP)) {
        s16 m = (s16)(s32)((M777MODEL *)thisP)->id;

        Hu3DCameraMotionOn(m, bit);
    }
}

/* ===== Slice 0x11A88-0x146C0: camera motion tail, char motion wrapper, event hub ===== */

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M777Bound_s {
    /* 0x0 */ M777PTMF mfn;
    /* 0xC */ void *obj;
} M777BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M777Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M777BOUND bound;
} M777FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M777MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M777MOTENT;

typedef struct M777KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M777KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M777LookEx_s {
    /* 0x00 */ M777CAM look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M777LOOKEX;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M777Bind_s {
    /* 0x0 */ u8 (*fn)(M777MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M777BIND;

#pragma dont_inline off
static M777MOTENT *M777_MotDtor(M777MOTENT *x)
{
    return x;
}
#pragma dont_inline on

/* Listener set node (std::set<M777FUNCTOR *>, 0x10 bytes). */
typedef struct M777FnNode_s {
    /* 0x0 */ struct M777FnNode_s *left;
    /* 0x4 */ struct M777FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M777FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M777FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M777EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M777EvNode_s {
    /* 0x0 */ struct M777EvNode_s *left;
    /* 0x4 */ struct M777EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M777EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M777EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M777EVMSG;

/* A queued event: due time follows the message. */
typedef struct M777QEnt_s {
    /* 0x0 */ M777EVMSG msg;
    /* 0xC */ f32 time;
} M777QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_180). */
typedef struct M777EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M777VECV queue; /* heap of M777QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M777EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M777Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M777CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M777FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M777EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;


extern struct M777Model_s *fn_1_1CE34(struct M777Model_s *c, s32 id, s32 arg);
extern f32 fn_1_1E0C8(M777MODEL *obj);
extern u8 fn_1_1E3F8(M777MODEL *obj);
extern void fn_1_146C0(EVMAP *m, EVNODE *node);
extern void fn_1_14FF4(void *self, u8 *a, u8 *b);
extern struct M777PQ_s *fn_1_17F64(struct M777PQ_s *v, u8 *cmp, struct M777PQ_s *src);
extern f32 lbl_1_rodata_934;
extern f32 lbl_1_rodata_978;
extern f32 lbl_1_rodata_9F0;
extern char lbl_1_data_109C[];
extern char lbl_1_data_10C4[];
extern char lbl_1_data_10E1[];
extern char *lbl_1_data_D8C[];
extern void *lbl_1_bss_180;

extern char lbl_1_data_1100[];
extern f64 lbl_1_rodata_9F8;
extern f32 fn_1_172C0(f32 x);


extern EVPAIR *fn_1_17130(EVPAIR *out, s32 key, FNSET *set);
extern void fn_1_17ED0(M777VECV *q, M777QENT *ent);
extern void fn_1_17E4C(M777VECV *q);
extern void *fn_1_17188(void *set, s16 del);
extern void *fn_1_14E88(void *p);
extern void *fn_1_14E94(void *p);
extern void fn_1_16214(FNSET *s, FNNODE **it);
extern void fn_1_156D4(FNSET *s, u8 *a, u8 *b);
extern FNSET *fn_1_155D0(FNSET *dst, FNSET *src);
extern void fn_1_15034(FNSET *s, FNNODE *n);
extern void fn_1_14608(void *itp);
extern EVNODE **fn_1_144FC(EVNODE **out, EVMAP *m, s32 *key);
extern FNNODE **fn_1_15714(FNNODE **out, FNSET *s, M777FUNCTOR **key);
extern EVINS *fn_1_14EA0(EVINS *out, EVMAP *m, EVPAIR *pair);
extern EVNODE *fn_1_157FC(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_1593C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M777FUNCTOR **key);
extern FNNODE *fn_1_15A88(FNSET *dst, FNNODE *src);
extern void fn_1_1736C(void *alloc, void *dst, void *src);
extern FNINS *fn_1_15494(FNINS *out, FNSET *s, M777FUNCTOR **key);
extern s32 fn_1_139D4(M777FUNCTOR *f, void *arg);
extern void fn_1_1380C(M777EVHUB *hub, M777EVMSG *msg);
extern u8 fn_1_14460(FNSET *s, M777FUNCTOR **key);

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
#pragma dont_inline on

#pragma dont_inline off
/* Signed std::less<s32>. */
static u8 EvLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* std::less<T *>. */
static u8 FnLess(u8 *self, u32 a, u32 b)
{
    return a < b;
}

static u8 FnLessR(u8 *self, M777FUNCTOR **a, M777FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline on


#define IT ((FNNODE **)itp)
#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))

#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_144FC(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M777CALLER f; \
            M777CALLER g; \
            M777CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_139D4; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_14608(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1100, (mp)->key); \
        } \
    }

/* forward declarations for the slice */
extern void fn_1_11A88(M777CAMMOTION *thisP);
extern s32 fn_1_11ADC(M777CAMMOTION *thisP);
extern f32 fn_1_11B10(M777CAMMOTION *thisP);
extern void fn_1_11B88(M777CAMMOTION *thisP);
extern M777CHAR *fn_1_11C50(M777CHAR *c, s32 id, s32 arg);
extern M777CHAR *fn_1_11D94(M777CHAR *c);
extern M777CHAR *fn_1_11DEC(M777CHAR *c, s16 del);
extern void fn_1_11F00(M777CHAR *c, s16 del, s32 id);
extern void fn_1_11F44(M777CHAR *c, u32 key);
extern void fn_1_11FD4(M777CHAR *c, u32 *keys, s32 n);
extern void fn_1_1208C(M777MODEL *model, u32 key, u32 attr);
extern void fn_1_1215C(M777MODEL *model, u32 anim, f32 a, f32 b, u32 flags);
extern void fn_1_1224C(M777MODEL *model, u32 key, u16 attr);
extern f32 fn_1_122C4(M777CHAR *c);
extern void fn_1_123E4(M777CHAR *c, u32 key);
extern s16 fn_1_124DC(M777CHAR *c, u32 key);
extern void fn_1_12670(M777MOTENT *it, M777MOTENT *last, M777KILLFN *f);
extern void fn_1_126E8(M777VECV *v, M777MOTENT *volatile pos, u32 n, M777MOTENT *val);
extern M777VECV *fn_1_12D20(M777VECV *v, s16 del);
extern void fn_1_12DAC(M777VECV *v);
extern void *fn_1_12E10(void *p);
extern void fn_1_12E78(M777CAM *dst, M777CAM *src);
typedef struct M782EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M782VEC queue; /* heap of M782QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M782EVHUB;

M782EVHUB * fn_1_12ED8(M782EVHUB *p);
extern void *fn_1_12F90(void *p, s16 del);
extern void *fn_1_130B0(void **p, s16 del);
extern u8 *fn_1_13134(u8 *p, s16 del);
extern void fn_1_13200(EVMAP *m, s32 key, M777FUNCTOR *f);
extern struct M777EvPair_s *fn_1_133AC(struct M777EvPair_s *p, s16 del);
extern EVPAIR *fn_1_13440(EVPAIR *p, s16 del);
extern void fn_1_134D4(EVMAP *m, M777FUNCTOR *f);
extern void *fn_1_13564(void *self);
extern void *fn_1_13638(void *self, s16 del);
extern void fn_1_1373C(void);
extern void fn_1_1380C(M777EVHUB *hub, M777EVMSG *msg);
extern s32 fn_1_139D4(M777FUNCTOR *f, void *arg);
extern void fn_1_13A14(M777EVMSG *msg, f32 delay);
extern void *fn_1_13CAC(void *p, s16 del);
extern void fn_1_13D98(void *f, s32 key);
extern void fn_1_13DEC(s32 a, s32 b, s32 *c, f32 delay);
extern void fn_1_140B0(s32 a, s32 b, f32 delay);
extern EVMAP *fn_1_14368(EVMAP *m, s16 del);
extern FNSET *fn_1_143E4(FNSET *s, s16 del);
extern u8 fn_1_14460(FNSET *s, M777FUNCTOR **key);
extern EVNODE **fn_1_144FC(EVNODE **out, EVMAP *m, s32 *key);
extern void fn_1_14608(void *itp);

/*11A88*/
void fn_1_11A88(M777CAMMOTION *thisP)
{
    if ((u8)fn_1_11ADC((struct M777CamMotion_s *)thisP)) {
        s16 m = (s16)(s32)((M777MODEL *)thisP)->id;

        Hu3DCameraMotionOff(m);
    }
}

/*11ADC*/
s32 fn_1_11ADC(M777CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/*11B10*/
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_11B10(M777CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_934;
    }
    return fn_1_1E0C8((M777MODEL *)thisP) / fn_1_1E1B4((M777MODEL *)thisP);
}

/*11B88*/
/* Releases the model once the motion is done. */
void fn_1_11B88(M777CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_1E3F8((M777MODEL *)thisP)) {
        fn_1_1D0AC((M777MODEL *)thisP, -1);
    }
}

/*11BE8*/
asm void fn_1_11BE8(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_11B88
}

/*11BF0*/
asm void fn_1_11BF0(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_11910
}

/*11C50*/
/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M777CHAR *fn_1_11C50(M777CHAR *c, s32 id, s32 arg)
{
    fn_1_1CE34((struct M777Model_s *)c, id, arg);
    c->id = id;
    {
        M777VECV *m1 = &c->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

/*11D94*/
#pragma dont_inline off
static void M777_ModelInit(M777MODEL *m)
{
    m->id = -1;
}

/* Default char wrapper: no model, no char id, empty motion cache. */
M777CHAR *fn_1_11D94(M777CHAR *c)
{
    {
        M777CHAR *t1 = c;

        t1->model = -1;
    }
    c->id = -1;
    {
        M777VECV *m1 = &c->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}
#pragma dont_inline on

/*11DEC*/
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_11DEC {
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
extern "C" void fn_1_12670(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_12D20(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_1D0AC(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_11DEC(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_12670(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_12D20(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1D0AC(self, -1);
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

/*11F00*/
void fn_1_11F00(M777CHAR *c, s16 del, s32 id)
{
    fn_1_1D0AC((M777MODEL *)c, del);
    c->id = id;
}

/*11F44*/
/* Creates the char motion for key and caches it. */
void fn_1_11F44(M777CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M777MOTENT *pos;
    M777MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M777MOTENT *)*pd + c->motions.count;
    fn_1_126E8(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/*11FD4*/
/* Same for a list of keys. */
void fn_1_11FD4(M777CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M777MOTENT *pos;
        M777MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M777MOTENT *)*pd + c->motions.count;
        fn_1_126E8(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/*1208C*/
/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_1208C(M777MODEL *model, u32 key, u32 attr)
{
#define c ((M777CHAR *)model)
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
    mot = fn_1_124DC(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1D12C((M777MODEL *)c, resetBits);
        fn_1_1D0F4((M777MODEL *)c, setBits);
    }
#undef c
}

/*1215C*/
/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_1215C(M777MODEL *model, u32 anim, f32 a, f32 b, u32 flags)
{
#define c ((M777CHAR *)model)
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
    mot = fn_1_124DC(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

/*1224C*/
void fn_1_1224C(M777MODEL *model, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_124DC((M777CHAR *)model, key), attr);
}

/*122C4*/
/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_122C4(M777CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_978;
    }
    return CharMotionTimeGet((s16)c->id);
}

/*123E4*/
void fn_1_123E4(M777CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M777MODEL *)c)->id;

    Hu3DMotionOverlaySet(model, fn_1_124DC(c, key));
}

/*124DC*/
/* Motion id for a key; creates and caches the char motion on first use. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_124DC {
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

extern "C" void fn_1_126E8(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_124C8(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_109C[];
extern "C" const char *lbl_1_data_D8C[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_126E8(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_124DC(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_124C8), dataNum));
    if (record == last) {
        printf(lbl_1_data_109C, lbl_1_data_D8C[u16(dataNum)]);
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

/*12670*/
/* for_each over the motion cache: fn(id, entry->mot). */
void fn_1_12670(M777MOTENT *it, M777MOTENT *last, M777KILLFN *f)
{
    s32 volatile mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)f->id;
        f->fn(id, mot);
    }
}

/*126E8*/
/* vector<M777MOTENT>::insert(pos, n, val) */
/* MATCH HACK: volatile temp chain ported from m708 fn_1_10338 (every inlined MSL accessor keeps its stack slot). */
#define M777_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

void fn_1_126E8(M777VECV *v, M777MOTENT *volatile pos, u32 n, M777MOTENT *val)
{
    M777MOTENT *val2;
    M777MOTENT *end;
    M777MOTENT *p;
    M777MOTENT *p1;
    M777MOTENT *q1;
    M777MOTENT *q2;
    M777MOTENT *pf;
    M777MOTENT *r19;
    M777MOTENT *r18;
    M777MOTENT *r17;
    M777MOTENT *q;
    M777VECV tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M777MOTENT *volatile pe;
    volatile u32 newCount;
    M777MOTENT *volatile oldEnd;
    volatile u32 kk;
    M777VECV *volatile vp;
    M777VECV *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M777MOTENT *volatile bs;
    M777MOTENT *volatile bd;


    M777MOTENT *volatile rl1;
    M777MOTENT *volatile rl2;
    M777MOTENT *volatile rl3;
    void *volatile dl;
    M777MOTENT *volatile t_c0;
    M777MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M777VECV *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M777VECV *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M777MOTENT *volatile t_90;
    M777MOTENT *volatile t_8c;
    M777MOTENT *volatile t_88;
    M777MOTENT *volatile t_84;
    M777MOTENT *volatile t_80;
    M777MOTENT *volatile t_7c;
    M777MOTENT *volatile t_78;
    M777MOTENT *volatile t_74;
    M777MOTENT *volatile t_70;
    M777MOTENT *volatile t_6c;
    M777MOTENT *volatile t_68;
    M777MOTENT *volatile t_64;
    M777MOTENT *volatile t_60;
    M777VECV *volatile t_5c;
    M777VECV *volatile t_58;
    M777VECV *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M777MOTENT *volatile t_44;
    void **volatile t_40;
    M777MOTENT *volatile t_3c;
    M777MOTENT *volatile t_38;
    M777MOTENT *volatile t_34;
    M777MOTENT *volatile t_30;
    M777MOTENT *volatile t_2c;
    M777MOTENT *volatile t_28;
    M777MOTENT *volatile t_24;
    M777MOTENT *volatile t_20;
    M777MOTENT *volatile t_1c;
    M777MOTENT *volatile t_18;
    M777MOTENT *volatile t_14;
    M777MOTENT *volatile t_10;
    M777MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_10C4);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M777MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M777_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M777_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M777_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_E6E0(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_10E1);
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
        t_3c = (M777MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M777_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M777_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M777_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_12DAC(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_E7E0(dl);
        }
    }
}

/*12D20*/
/* vector<M777MOTENT> dtor shape: clear, free the buffer, free the object. */
M777VECV *fn_1_12D20(M777VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_12DAC(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            fn_1_E7E0(d);
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

/*12DAC*/
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_12DAC {
extern "C" void fn_1_12DAC(__vector<__words<2> > *self)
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

/*12E10*/
/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_12E10(void *p)
{
#define P ((M777LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_F188(p);
    return p;
#undef P
}

/*12E78*/
/* Look copy. */
void fn_1_12E78(M777CAM *dst, M777CAM *src)
{
    M777CAM *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/*12ED8*/
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
#pragma dont_inline on
M782EVHUB * fn_1_12ED8(M782EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M782VEC vec;
    M782EVHUB *self = p;
    M782VEC *v1;
    M782VEC *v2;

    fn_1_14FF4(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    (extern M782VEC *)fn_1_17F64((struct M777PQ_s *)(&p->queue), &t2, (struct M777PQ_s *)(&vec));
    (extern void *)fn_1_174E0((struct M777VecV_s *)(&vec), 0);
    lbl_1_bss_180 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_9F0;
    return p;
}
#pragma dont_inline off

/*12F90*/
#pragma dont_inline off
void *fn_1_12F90(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_174E0(p, 0);
            }
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/*130B0*/
/* Tree-shaped container dtor: erase the root subtree, free the object. */
void *fn_1_130B0(void **p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            void **r = p + 1;
            void **r1 = r;

            if (*r1 != 0) {
                void **q = p + 1;
                void **q1 = q;

                fn_1_146C0((EVMAP *)p, (EVNODE *)*q1);
            }
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/*13134*/
/* World/event class dtor. */
u8 *fn_1_13134(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_180 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_174E0((M777VECV *)(p + 0x10), 0);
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

                    fn_1_146C0((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/*13200*/
/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_13200 {
extern "C" void fn_1_15034(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_156D4(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_155D0(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_15494(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_156D4(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_155D0(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_15034(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_15494(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_17130(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_144FC(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_14EA0(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_144FC(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_14EA0(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_13200(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_17130(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/*133AC*/
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_133AC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_15034(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/*13440*/
EVPAIR *fn_1_13440(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_15034(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/*134D4*/
/* Remove a listener functor from every key's set. */
#pragma dont_inline on
void fn_1_134D4(EVMAP *m, M777FUNCTOR *f)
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
        fn_1_14460(s, &f);
        fn_1_14608(&it);
    }
}
#pragma dont_inline off

/*13564*/
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_13564(void *self)
{
    M777EVHUB *hub;

    lbl_1_bss_24 = self;
    hub = fn_1_E6E0(sizeof(M777EVHUB));
    if (hub != 0) {
        M777EVHUB *h = hub;
        M777VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M777EVHUB *h3;
        M777EVHUB *h2;
        M777VEC *v;
        M777VEC *v2;

        h2 = h;
        fn_1_14FF4((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_17F64((struct M777PQ_s *)&h->queue, &t2, (struct M777PQ_s *)(&vec));
        fn_1_174E0((struct M777VecV_s *)(&vec), 0);
        lbl_1_bss_180 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_9F0;
        h3 = h;
        hub = h3;
    }
    return self;
}

/*13638*/
/* Hub holder dtor. */
void *fn_1_13638(void *self, s16 del)
{
    if (self != 0) {
        M777EVHUB *tmp = lbl_1_bss_180;
        M777EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_180 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_174E0(&hub->queue, 0);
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

                        fn_1_146C0((EVMAP *)hub, *q1);
                    }
                }
            }
            fn_1_E7E0(hub);
        }
        if (self != 0) {
            lbl_1_bss_24 = NULL;
        }
        if (del > 0) {
            fn_1_E7E0(self);
        }
    }
    return self;
}

/*1373C*/
/* Per-frame: advance the hub clock and fire every queued event that is due. */
#pragma dont_inline on

#pragma dont_inline off
/*1373C*/
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_1373C(void)
{
    M777EVHUB *tmp = lbl_1_bss_180;
    M777EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M777VECV *q;

        t = fn_1_172C0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M777QENT *e1 = (M777QENT *)*dp;
            M777QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1380C(hub, (M777EVMSG *)e);
            fn_1_17E4C(q);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline reset

/*1380C*/
#pragma cplusplus on
namespace std {
namespace __fn_1_1380C {
extern "C" void fn_1_14608(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_139D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1100[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14608(cursor.position);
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
extern "C" __iterator fn_1_144FC(__channel_map *self, const s32 &key);
extern "C" void fn_1_1380C(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144FC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_139D4), packet));
            return;
        }
    }
    printf(lbl_1_data_1100, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/*139D4*/
/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M777FunctorV {
public:
    virtual ~M777FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_139D4(M777FUNCTOR *f, void *arg)
{
    ((M777FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off


#pragma cplusplus on
namespace std {
namespace __fn_1_13A14 {
extern "C" void fn_1_14608(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_139D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1100[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17ED0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_180;
extern "C" const f32 lbl_1_rodata_9F0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14608(cursor.position);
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
extern "C" __iterator fn_1_144FC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144FC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_139D4), packet));
            return;
        }
    }
    printf(lbl_1_data_1100, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_180; }
extern "C" void fn_1_13A14(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_9F0) {
            fn_1_17ED0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/*13CAC*/
/* Listener base dtor: unregister from every key. */
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M777VECV queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

#pragma dont_inline on
void *fn_1_13CAC(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M777FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_1138;
        tmp = lbl_1_bss_180;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M777FUNCTOR *fp;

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

                fn_1_14460(s, &fp);
                fn_1_14608(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_1148;
        }
        if (del > 0) {
            fn_1_E7E0(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline off

/*13D98*/
#pragma dont_inline on
/* Register functor f for event key on the hub. */
void fn_1_13D98(void *f, s32 key)
{
    M777EVHUB *hub;
    M777EVHUB *tmp = lbl_1_bss_180;

    hub = tmp;
    fn_1_13200(&hub->map, key, f);
}
#pragma dont_inline reset

/*13DEC*/
#pragma cplusplus on
namespace std {
namespace __fn_1_13DEC {
extern "C" void fn_1_14608(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_139D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1100[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17ED0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_180;
extern "C" const f32 lbl_1_rodata_9F0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14608(cursor.position);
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
extern "C" __iterator fn_1_144FC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144FC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_139D4), packet));
            return;
        }
    }
    printf(lbl_1_data_1100, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_180; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_9F0) {
            fn_1_17ED0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_13DEC(s32 channel, u32 value, void *context, f32 delay)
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

/*140B0*/
#pragma cplusplus on
namespace std {
namespace __fn_1_140B0 {
extern "C" void fn_1_14608(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_139D4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1100[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17ED0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_180;
extern "C" const f32 lbl_1_rodata_9F0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14608(cursor.position);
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
extern "C" __iterator fn_1_144FC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144FC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_139D4), packet));
            return;
        }
    }
    printf(lbl_1_data_1100, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_180; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_9F0) {
            fn_1_17ED0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_140B0(s32 channel, u32 value, f32 delay)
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

/*14368*/
#pragma dont_inline off
/* Event map dtor (clears the tree, frees the map). */
EVMAP *fn_1_14368(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_146C0(m, *q);
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

/*143E4*/
/* Listener set dtor. */
FNSET *fn_1_143E4(FNSET *s, s16 del)
{
    if (s != 0) {
        FNNODE **p = FnRoot(s);

        if (*p != 0) {
            FNNODE **q = FnRoot(s);

            fn_1_15034(s, *q);
        }
        if (del > 0) {
            fn_1_E7E0(s);
        }
    }
    return s;
}

/*14460*/
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_14460(FNSET *s, M777FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_15714(&tmp, s, key);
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

        fn_1_16214(s, px);
    }
    return 1;
}

/*144FC*/
#pragma dofft_inline on
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_144FC {
extern "C" __iterator fn_1_144FC(__int_map *self, const s32 &key)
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
/*14608*/
/* Tree iterator ++ (works for both node types). */
void fn_1_14608(void *itp)
{
    if ((*((FNNODE **)itp))->right != 0) {
        FNNODE *x = (*((FNNODE **)itp))->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *((FNNODE **)itp) = y;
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
        pp = &(*((FNNODE **)itp))->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *((FNNODE **)itp) = b;
    test:
        pq = &(*((FNNODE **)itp))->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*((FNNODE **)itp) != h->left) {
            goto body;
        }
        pp2 = &(*((FNNODE **)itp))->parent;
        e = (FNNODE *)(*pp2 & ~1);
        f = e;
        *((FNNODE **)itp) = f;
    }
}

/* ===== Slice 0x16FD0-0x19E7C: event hub containers (same code as m782DLL 0x14688-0x17534, shifted by 0x2948 / 0x29A0) ===== */
#pragma dont_inline on
extern u8 lbl_1_data_1158;
extern u8 lbl_1_data_1159;
extern u8 lbl_1_data_115A;
extern u8 lbl_1_data_115B;
extern char lbl_1_data_1171[];
extern char lbl_1_data_115C[];
extern char lbl_1_data_118B[];
extern void fn_1_1756C(M777VECV *v);
extern void fn_1_16350(FNNODE *z, FNNODE *root);
extern void *fn_1_1747C(void *alloc, u32 n, void *hint);
extern void fn_1_17448(void *alloc, s32 *dst, s32 *src);
extern EVPAIR *fn_1_173C0(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_1740C(FNSET *dst, FNSET *src);
extern void fn_1_18510(char *msg);

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_15034(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_15034(s, (c)->right); \
    } \
    fn_1_17314(fn_1_14E90(s), &(c)->key); \
    fn_1_172EC(fn_1_14E88(s), (c), 1);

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
    fn_1_14E90(s); \
    (void)(b); \
    fn_1_14E88(s); \
    fn_1_E7E0(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_172DC(s); \
    (void)(a); \
    fn_1_172D8(&s->root); \
    fn_1_E7E0(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_146C0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_146C0(m, (c)->right); \
    } \
    fn_1_17340(fn_1_14E9C(m), &(c)->pair); \
    fn_1_17318(fn_1_14E94(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_14E9C(m); \
    fn_1_133AC(&(b)->pair, -1); \
    fn_1_14E94(m); \
    fn_1_E7E0(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_172E8(m); \
    if (&(a)->pair != 0) { \
        fn_1_17188(&(a)->pair.set, -1); \
    } \
    fn_1_172E4(&m->root); \
    fn_1_E7E0(a);

#define s (&n->pair.set)
void fn_1_146C0(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_172E0(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    fn_1_E7E0(n);
}
#undef s
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3

void *fn_1_14E88(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_14E94(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_14EA0 {
extern "C" const bool lbl_1_data_115A;
extern "C" const bool lbl_1_data_115B;
extern "C" __int_map::node *fn_1_157FC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_14EA0(__int_map *self, const __int_pair &value)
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
        p = fn_1_157FC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_115A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_115B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

void fn_1_14FF4(void *pv, u8 *a, u8 *b)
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

void fn_1_15034(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E90(s);      fn_1_14E88((void *)((FNSET *)s));      fn_1_E7E0(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E90(s);      fn_1_14E88((void *)((FNSET *)s));      fn_1_E7E0(b);      }      fn_1_172DC(s);      fn_1_172D8(&s->root);      fn_1_E7E0(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E90(s);      fn_1_14E88((void *)((FNSET *)s));      fn_1_E7E0(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15034(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_15034(s, (c)->right);      }      fn_1_17314(fn_1_14E90(s), &(c)->key);      fn_1_172EC(fn_1_14E88((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E90(s);      fn_1_14E88((void *)((FNSET *)s));      fn_1_E7E0(b);      }      fn_1_172DC(s);      fn_1_172D8(&s->root);      fn_1_E7E0(a);
    }
    (void)n;
    fn_1_E7E0(n);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_15494 {
extern "C" const bool lbl_1_data_1158;
extern "C" const bool lbl_1_data_1159;
extern "C" __ptr_set::node *fn_1_1593C(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_15494(__ptr_set *self, const u32 &value)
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
        p = fn_1_1593C(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1158);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1159);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_155D0 {
extern "C" __ptr_set::node *fn_1_15A88(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_155D0(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_15A88(self, other.root());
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

void fn_1_156D4(FNSET *s, u8 *a, u8 *b)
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
namespace __fn_1_15714 {
extern "C" __iterator fn_1_15714(__ptr_set *self, const u32 &key)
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
namespace __fn_1_157FC {
extern "C" char lbl_1_data_1171[];
extern "C" void fn_1_DD60(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_118B[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1736C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1171> __map_lbl_1_data_1171;
extern "C" __map_lbl_1_data_1171::node *fn_1_157FC(__map_lbl_1_data_1171 *self, __map_lbl_1_data_1171::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_118B);
    }
    __map_lbl_1_data_1171::node *added = self->node_alloc().allocate(1);
    fn_1_1736C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_DD60(added, self->root());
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
namespace __fn_1_1593C {
extern "C" char lbl_1_data_1171[];
extern "C" void fn_1_DD60(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_118B[];
typedef __tree<u32, less<u32>, lbl_1_data_1171> __set_lbl_1_data_1171;
extern "C" __set_lbl_1_data_1171::node *fn_1_1593C(__set_lbl_1_data_1171 *self, __set_lbl_1_data_1171::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_118B);
    }
    __set_lbl_1_data_1171::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_DD60(added, self->root());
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

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1747C(fn_1_14E88(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_15A88(dst, (s)->left); \
        fn_1_16200(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_15A88(dst, (s)->right); \
        fn_1_16200(&c->right->parent, (u32)c); \
    } \
    fn_1_17448(fn_1_14E90(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_161A4((u32 *)c, fn_1_161D0((u32 *)s)); \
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
        FNNODE *tmp = fn_1_E6E0(0x10); \
        if (tmp == 0) { \
            fn_1_18510(lbl_1_data_1171); \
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
        M777FUNCTOR **kp = &p->key; \
        fn_1_14E90(dst); \
        kp = fn_1_18508(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_161D0((u32 *)s); \
        fn_1_16178(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_15A88(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M777FUNCTOR **volatile vb0;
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
    M777FUNCTOR **volatile v80;
    M777FUNCTOR **volatile v7c;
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
    M777FUNCTOR **volatile v50;
    M777FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M777FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M777FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M777FUNCTOR **volatile v10;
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
    vbc = fn_1_E6E0(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_1171);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_E6E0(0x10);
        if (v9c == 0) {
            fn_1_18510(lbl_1_data_1171);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1747C(fn_1_14E88(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_15A88(dst, ls1->left);
                fn_1_16200(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_15A88(dst, ls1->right);
                fn_1_16200(&c3a->right->parent, (u32)c3a);
            }
            fn_1_17448(fn_1_14E90(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_161A4((u32 *)c3a, fn_1_161D0((u32 *)ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1747C(fn_1_14E88(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_15A88(dst, ls2->left);
                fn_1_16200(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_15A88(dst, ls2->right);
                fn_1_16200(&c3b->right->parent, (u32)c3b);
            }
            fn_1_17448(fn_1_14E90(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_161A4((u32 *)c3b, fn_1_161D0((u32 *)ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_14E90(dst);
        if ((v80 = fn_1_18508(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M777FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_161D0((u32 *)s2a);
        v2c = v78 = p2a;
        fn_1_16178(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_E6E0(0x10);
        if (v6c == 0) {
            fn_1_18510(lbl_1_data_1171);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1747C(fn_1_14E88(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_15A88(dst, ls3->left);
                fn_1_16200(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_15A88(dst, ls3->right);
                fn_1_16200(&c3c->right->parent, (u32)c3c);
            }
            fn_1_17448(fn_1_14E90(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_161A4((u32 *)c3c, fn_1_161D0((u32 *)ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1747C(fn_1_14E88(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_15A88(dst, ls4->left);
                fn_1_16200(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_15A88(dst, ls4->right);
                fn_1_16200(&c3d->right->parent, (u32)c3d);
            }
            fn_1_17448(fn_1_14E90(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_161A4((u32 *)c3d, fn_1_161D0((u32 *)ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_14E90(dst);
        if ((v50 = fn_1_18508(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M777FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_161D0((u32 *)s2b);
        v14 = v48 = p2b;
        fn_1_16178(&v48->parent, v0a != 0);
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

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16214 {
extern "C" void fn_1_16350(__node_base *removed, __node_base *root);
extern "C" void fn_1_16214(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_16350(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#define RB_PAR(n) ((FNNODE *)((n)->parent & ~1u))
#define RB_RED(n) (((n)->parent & 1) != 0)
#define RB_SETPAR(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))
#define RB_SETRED(n) ((n)->parent |= 1)
#define RB_SETBLK(n) ((n)->parent &= ~1u)

/* Left rotation around xp (w = xp->right). */
#define RB_ROTL(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPAR((w)->left, xp); \
    } \
    RB_SETPAR(w, RB_PAR(xp)); \
    if ((xp) == RB_PAR(xp)->left) { \
        RB_PAR(xp)->left = (w); \
    } else { \
        RB_PAR(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPAR(xp, w);

/* Right rotation around xp (w = xp->left). */
#define RB_ROTR(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPAR((w)->right, xp); \
    } \
    RB_SETPAR(w, RB_PAR(xp)); \
    if ((xp) == RB_PAR(xp)->right) { \
        RB_PAR(xp)->right = (w); \
    } else { \
        RB_PAR(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPAR(xp, w);

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16350 {
extern "C" void fn_1_16350(__node_base *removed, __node_base *root)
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

EVPAIR *fn_1_17130(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_155D0(dst, set);
    return self;
}

#pragma dont_inline off
void *fn_1_17188(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_15034(S, *q);
            }
        }
        if (del > 0) {
            fn_1_E7E0(S);
        }
    }
    return S;
#undef S
}

void fn_1_1736C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_173C0(p, srcv);
    }
}

EVPAIR *fn_1_173C0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1740C(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_1740C(FNSET *dst, FNSET *src)
{
    fn_1_155D0(dst, src);
    return dst;
}

void fn_1_17448(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_1747C(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_E6E0(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1171);
        fn_800F6464();
    }
    return p;
}

/* vector<M777QENT> dtor shape: clear, free the buffer, free the object. */
M777VECV *fn_1_174E0(M777VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1756C(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            fn_1_E7E0(d);
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}
#pragma dont_inline off
static M777QENT *M777_QEntDtor(M777QENT *x)
{
    return x;
}

/* vector<M777QENT>::clear: destruct back to front, count = 0. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1756C {
extern "C" void fn_1_1756C(__vector<__words<4> > *self)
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

#define M777_QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* vector<M777QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_175C8 {
extern "C" char lbl_1_data_115C[];
extern "C" char lbl_1_data_1171[];
extern "C" void fn_1_175C8(__vector<EventEntry, lbl_1_data_1171> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_115C);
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
#pragma dont_inline reset

/* ===== Slice 0x13D98-0x1A630: delayed event queue (priority_queue of M777QENT) ===== */
#pragma dont_inline on
#define QENT_COPY(d, s) M777_QENT_COPY(d, s)

/* Delayed event queue: vector<M777QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M777PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M777QENT *data;
    /* 0xC */ u8 cmp;
} M777PQ;

extern char lbl_1_data_11A6[];
extern void fn_1_1841C(M777QENT *first, s32 len, s32 hole, M777QENT *val, u8 *cmp);
extern void fn_1_17748(M777VECV *q, M777QENT *pos, u32 n, M777QENT *val);
extern void fn_1_18048(M777QENT *first, M777QENT *last, u8 *cmp);
extern void fn_1_18170(M777QENT *first, M777QENT *last, u8 *cmp);
extern void fn_1_18294(M777QENT *first, M777QENT *last, u8 *cmp);

/* vector<M777QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_17748 {
extern "C" char lbl_1_data_1171[];
extern "C" char lbl_1_data_11A6[];
extern "C" void fn_1_17748(__vector<EventEntry, lbl_1_data_1171> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_11A6);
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
            __vector<EventEntry, lbl_1_data_1171> temporary(self->allocator_ref());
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


/* pop: pop_heap then drop the last element. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_17E4C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_18170(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_17E4C(__queue *self)
{
    fn_1_18170(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* push: append at the end, then push_heap. */
void fn_1_17ED0(M777VECV *qv, M777QENT *ent)
{
    u8 c;
    M777QENT *end;
    u8 *pc;
    M777QENT *end2;
    M777QENT *first;
    M777QENT **pd1;
    M777QENT **pd2;
    M777QENT **pd3;

    pd1 = (M777QENT **)&qv->data;
    end = *pd1 + qv->count;
    fn_1_17748(qv, end, 1, ent);
    c = ((M777PQ *)qv)->cmp;
    pc = &c;
    pd2 = (M777QENT **)&qv->data;
    end2 = *pd2 + qv->count;
    pd3 = (M777QENT **)&qv->data;
    first = *pd3;
    fn_1_18048(first, end2, pc);
}

/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M777PQ *fn_1_17F64(M777PQ *v, u8 *volatile cmp, M777PQ *src)
{
    M777QENT **pd1;
    M777QENT **pd2;
    M777QENT **pd3;
    M777QENT **pd4;
    M777PQ *self = v;
    M777PQ *self2 = self;
    M777PQ *srcv = src;
    M777PQ *volatile src2 = srcv;
    u8 *pc1;
    M777QENT *last;
    M777QENT *first;
    u8 *pc2;
    M777QENT *mlast;
    M777QENT *mfirst;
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
    fn_1_175C8(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_18294(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M777QENT *a, M777QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* make_heap. */
static inline void M777HeapAdjust(M777QENT *first, s32 len, s32 hole, M777QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1841C(first, len, hole, val, pc);
}

void fn_1_18294(M777QENT *first, M777QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M777QENT *pp;
    M777QENT *cr;
    M777QENT *cl;
    s32 ci;
    s32 child;
    M777QENT *cp;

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
                M777QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M777HeapAdjust(first, n, child, &tmp, *cmp);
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

/* push_heap. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18048 {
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
extern "C" void fn_1_18048(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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
void fn_1_18170(M777QENT *first, M777QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M777QENT t2;
    M777QENT t1;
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
            fn_1_1841C(first, n, 0, &t2, pc);
        }
    }
}
/* adjust_heap (sift down), the comparator is unused. */
static u8 QEntGt_783(M777QENT *a, M777QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
/* adjust_heap (sift down), the comparator is unused. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1841C {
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
extern "C" void fn_1_1841C(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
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

/* Print the message and abort (allocation failure). */
void fn_1_18510(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;
#pragma dont_inline reset

/* ===== Slice 0x13D98-0x1A630: scene object registry (key -> object list, pre/post callbacks) ===== */
#pragma dont_inline on

/* Generic std::map<s32, void *> used by the scene object registry (three instances). */
typedef struct M777RPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} RPAIR;

/* Node 0x14: left, right, parent|red, pair. */
typedef struct M777RNode_s {
    /* 0x0 */ struct M777RNode_s *left;
    /* 0x4 */ struct M777RNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ RPAIR pair;
} RNODE;

typedef struct M777RMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ RNODE *root; /* also end() */
    /* 0x8 */ u8 cmp;
    /* 0xC */ RNODE *begin;
} RMAP;

typedef struct M777RIns_s {
    RNODE *it;
    u8 ok;
} RINS;

typedef struct M777RIter_s {
    /* 0x0 */ RNODE *n;
} RITER;

typedef struct M777SObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M777SOBJVTBL;

/* Scene object: list node, vtbl, registration key (ctor fn_1_1854C, dtor fn_1_18628). */
typedef struct M777SObj_s {
    /* 0x00 */ M777NODE link;
    /* 0x08 */ M777SOBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M777SOBJ;

/* Scene object registry (0x30 bytes, singleton bss_7C): key -> list of objects, plus two
 * key -> callback maps (run before / after the object list of a message). */
typedef struct M777SReg_s {
    /* 0x00 */ RMAP objs;
    /* 0x10 */ RMAP pre;
    /* 0x20 */ RMAP post;
} M777SREG;

extern M777SOBJVTBL lbl_1_data_11C8;
extern M777BOUND lbl_1_data_11D8;
extern u8 lbl_1_data_11E4;
extern u8 lbl_1_data_11E5;
extern u8 lbl_1_data_11E6;
extern u8 lbl_1_data_11E7;
extern char lbl_1_data_1205[];
extern char lbl_1_data_121F[];

extern void fn_1_1ADA8(M777NODE *n);
extern void *fn_1_1ADB4(void *n, s16 del);
extern void fn_1_1AE6C(M777NODE *n, M777NODE *pos);
extern void fn_1_1A930(M777NODE *head, void (*f)(void *));
extern void fn_1_1A798(RMAP *m, RNODE **it);
extern void fn_1_2D58(M777VEC *v, void **pos, u32 n, void **val);
extern void fn_1_198C8(RMAP *m, RNODE *n);
extern void fn_1_19EC8(RMAP *m, RNODE *n);
extern void fn_1_19E88(RMAP *m, u8 *a, u8 *b);
extern void fn_1_1A488(RMAP *m, u8 *a, u8 *b);
extern RNODE **fn_1_19444(RNODE **out, RMAP *m, s32 *key);
extern RNODE **fn_1_197BC(RNODE **out, RMAP *m, s32 *key);
extern RPAIR *fn_1_19550(RMAP *m, s32 *key);
extern u8 fn_1_19678(RMAP *m, s32 *key);
extern RINS *fn_1_19D34(RINS *out, RMAP *m, RPAIR *pair);
extern RINS *fn_1_1A334(RINS *out, RMAP *m, RPAIR *pair);
extern RNODE *fn_1_1A4C8(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
extern RNODE *fn_1_1A630(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
extern void *fn_1_19D28(RMAP *m);
extern void *fn_1_19D30(void *a);
extern void *fn_1_1A328(RMAP *m);
extern void *fn_1_1A330(void *a);
extern void fn_1_1AA78(void *a);
extern void fn_1_1AA7C(void *a);
extern void fn_1_1AA80(void *a);
extern void fn_1_1AA84(void *a);
extern void fn_1_1AA88(void *alloc, void *p, s32 n);
extern void fn_1_1AAB4(void *alloc, void *p, s32 n);
extern void fn_1_1AAB0(void *alloc, void *p);
extern void fn_1_1AADC(void *alloc, void *p);
extern void fn_1_18AB8(void *obj);
extern s32 fn_1_190A4(s32 key);
extern void fn_1_189D0(M777SREG *reg, M777SOBJ *obj);
extern void fn_1_14608(void *itp);

#pragma dont_inline off
/* Key comparators (std::less<int>). */
static u8 MapLess(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 RLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline on
/* Scene object base ctor: list node, vtbl, key, then register in the registry (bss_28). */
void *fn_1_1854C(void *p, s32 key)
{
#define o ((M777SOBJ *)p)
    M777NODE *self;
    M777SREG *reg;
    M777SREG *reg2;

    self = (M777NODE *)o;
    fn_1_1ADA8(self);
    o->vtbl = &lbl_1_data_11C8;
    o->key = key;
    reg = lbl_1_bss_7C;
    reg2 = reg;
    fn_1_189D0(reg2, o);
    return p;
#undef o
}

/* Scene object base dtor. */
void *fn_1_18628(void *p, s16 del)
{
#define o ((M777SOBJ *)p)
    if (o != 0) {
        o->vtbl = &lbl_1_data_11C8;
        if (o != 0) {
            fn_1_1ADB4(o, 0);
        }
        if (del > 0) {
            fn_1_E7E0(o);
        }
    }
    return p;
#undef o
}

/* Registry ctor (bss_28 = this): three empty maps. */
void *fn_1_18694(void *p)
{
#define reg ((M777SREG *)p)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M777SREG *self;
    RMAP *m2;
    RMAP *m3;

    lbl_1_bss_7C = reg;
    self = reg;
    fn_1_19E88(&self->objs, &c1[0], &c1[1]);
    m2 = &reg->pre;
    fn_1_1A488(m2, &c2[0], &c2[1]);
    m3 = &reg->post;
    fn_1_1A488(m3, &c3[0], &c3[1]);
    return p;
#undef reg
}

#pragma dont_inline off
static RNODE **RRoot(RMAP *m)
{
    return &m->root;
}

/* Map dtor shape (the FAD0 form, nested null checks). */
RMAP *fn_1_18720(RMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            RNODE **p = RRoot(m);

            if (*p != 0) {
                RNODE **q = RRoot(m);

                fn_1_19EC8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

/* list::empty() on the circular list. */
static u8 LEmpty(M777NODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* Registry dtor: delete every object of every key list, then the three maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_187A4 {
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
extern "C" GameObjectManager *lbl_1_bss_7C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_7C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_14608(const __node_base *&position);
extern "C" void fn_1_1ADB4(Node *self, s16 mode);
extern "C" void fn_1_19EC8(__hook_map *self, void *node);
extern "C" void fn_1_198C8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_187A4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_14608(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1ADB4(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_19EC8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_19EC8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_198C8(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_7C = 0;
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

#pragma dont_inline on

/* Register an object in the list of its key (creating the list on first use). */
void fn_1_189D0(M777SREG *reg, M777SOBJ *obj)
{
    RINS ins;
    RPAIR pair;
    RITER it;
    RITER found;
    s32 key;
    RNODE *volatile end;
    volatile s32 tmpk;
    M777NODE *volatile hv;
    RINS *pi;
    M777NODE *head;
    M777NODE *h2;
    RPAIR *pp;
    M777NODE *lst;
    s32 kt2;
    M777NODE *h3;
    RNODE *e2;
    s32 kt;
    RNODE **e1;

    kt = obj->key;
    key = kt;
    fn_1_19444(&found.n, &reg->objs, &key);
    it = found;
    e1 = &reg->objs.root;
    e2 = (RNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_E6E0(8);
        if (head != 0) {
            h2 = head;
            fn_1_1ADA8(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->key;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_19D34(&ins, &reg->objs, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (M777NODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1AE6C((M777NODE *)obj, lst);
}

/* Calls the object's virtual slot 3. */
#pragma cplusplus on
class M777ObjV {
public:
    void *link[2];
    virtual ~M777ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_18AB8(void *obj)
{
    ((M777ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

/* Event handler: run the pre callback of msg->key, the object list's slot 3, then the post callback. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18AEC {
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
extern "C" __iterator fn_1_197BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_19550(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_197BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_19550(this, key).second; }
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
extern "C" s32 fn_1_190A4(s32 category);
extern "C" void fn_1_18AB8(GameObject *object);
extern "C" void fn_1_1A930(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_18AEC(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_190A4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1A930(entry.second, fn_1_18AB8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Per frame: call (reg->*lbl_1_data_11D8.mfn)(&node->pair) for every key of the object map. */
#pragma cplusplus on
struct M777Cls;
typedef void (M777Cls::*M777PMFARG)(void *);

void fn_1_18C58(void)
{
    M777BOUND b3;
    M777BOUND b2;
    M777BOUND b;
    M777PTMF m3;
    M777PTMF m1;
    M777PTMF m2;
    RNODE *volatile it;
    RNODE *volatile it0;
    RNODE *volatile end;
    RNODE *volatile end0;
    M777SREG *volatile t1;
    M777SREG *volatile t2;
    M777PTMF *volatile pm3;
    M777BOUND *volatile pb0;
    M777BOUND *volatile pb1;
    RNODE *volatile e0;
    RNODE *volatile *volatile pe1;
    RNODE *volatile *volatile pi1;
    RPAIR *volatile pp0;
    M777SREG *reg;
    M777BOUND *pb;
    M777BOUND *pb2;
    RNODE *volatile *pe;
    RNODE *volatile *pe2;
    RNODE **pbeg;
    RNODE *volatile *pi;
    RNODE *volatile *pi2;
    M777SREG *ra;
    M777SREG *rb;
    RPAIR *pp;
    M777SREG *rc;
    void *o;
    RNODE *e1;
    RNODE *b0;

    t1 = (M777SREG *)lbl_1_bss_7C;
    t2 = t1;
    reg = t2;
    m1 = *(M777PTMF *)&lbl_1_data_11D8;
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
    e0 = (RNODE *)&ra->objs.root;
    e1 = e0;
    end0 = e1;
    pe = &end0;
    pe1 = &end0;
    pe2 = &end0;
    end = *pe2;
    rb = reg;
    pbeg = &rb->objs.begin;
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
        (((M777Cls *)o)->*(*(M777PMFARG *)&b2.mfn))(pp);
        fn_1_14608((void *)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

/* Set (or clear, with fn == 0) the pre callback of a key. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18E08 {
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
extern "C" __iterator fn_1_197BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_19550(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_19678(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1A334(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1A334(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_197BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_19550(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_7C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_7C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_18E08(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_19678(&manager->preUpdate, category);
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

/* Same for the post callback. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18F10 {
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
extern "C" __iterator fn_1_197BC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_19550(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_19678(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1A334(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1A334(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_197BC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_19550(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_7C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_7C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_18F10(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_19678(&manager->postUpdate, category);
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

/* Object list of a key, or NULL. */
M777NODE *fn_1_19018(s32 key)
{
    M777SREG *reg;
    RPAIR *pr;
    RNODE *e1;
    M777SREG *a;
    M777SREG *b;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    RNODE *volatile end;

    a = (M777SREG *)lbl_1_bss_7C;
    b = a;
    reg = b;
    fn_1_19444(&tmp, &reg->objs, (s32 *)&key);
    it = tmp;
    e0 = (RNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pr = &it->pair;
    return pr->val;
}

/* Number of objects registered under a key. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_190A4 {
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
extern "C" __iterator fn_1_19444(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_19444(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_7C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_7C;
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
extern "C" s32 fn_1_190A4(s32 category)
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

/* Collect the objects registered under a key into a vector. */
typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;

typedef struct M751RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

typedef struct M751RegNode_s {
    /* 0x0 */ struct M751RegNode_s *left;
    /* 0x4 */ struct M751RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

typedef struct M751RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

typedef struct M751Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M777REG;

void fn_1_19198(s32 key, M751INTVEC *out)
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
    M777REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M777REG *reg;
    M777REG *r23;
    REGNODE *e2;
    M777REG *tmp;
    M777REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_7C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_19444((RNODE * *)(&found), (RMAP *)(&reg->types), &keyc);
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
            fn_1_2D58((M777VEC *)out, (void * *)pos, 1, (void * *)((s32 *)&cur.n));
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}


/* Map dtor, second instance (objects map): same code, other subtree erase. */
#pragma dont_inline off
RMAP *fn_1_19344(RMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            RNODE **p = RRoot(m);

            if (*p != 0) {
                RNODE **q = RRoot(m);

                fn_1_198C8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

RMAP *fn_1_192C8(RMAP *m, s16 del)
{
    if (m != 0) {
        RNODE **p = RRoot(m);

        if (*p != 0) {
            RNODE **q = RRoot(m);

            fn_1_19EC8(m, *q);
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

RMAP *fn_1_193C8(RMAP *m, s16 del)
{
    if (m != 0) {
        RNODE **p = RRoot(m);

        if (*p != 0) {
            RNODE **q = RRoot(m);

            fn_1_198C8(m, *q);
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_19444 {
extern "C" __iterator fn_1_19444(__int_map *self, const s32 &key)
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
namespace __fn_1_197BC {
extern "C" __iterator fn_1_197BC(__int_map *self, const s32 &key)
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

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_19550 {
extern "C" __int_map::node *fn_1_1A630(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_19550(__int_map *self, const s32 &key)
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
        return fn_1_1A630(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map::erase(key): true if it was there. */
typedef struct M751RegIter_s {
    /* 0x0 */ RNODE *n;
} REGITER;

u8 fn_1_19678(RMAP *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    RNODE *cur;
    RNODE *best;
    s32 *ka;
    s32 *kb;
    RNODE **rp;
    RNODE *best2;
    RNODE *e4;
    RNODE *e2;
    RNODE **ra;
    RNODE **ba;
    u8 *cp;
    RNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    RNODE *volatile e;
    RNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (RNODE *)ba;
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
    if (best == (RNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (RNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (RNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1A798(m, &pit->n);
    return 1;
}
#pragma dont_inline on
/* Child deleters of the tree erase. */
#define RA_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_198C8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_198C8(m, (c)->right); \
    } \
    fn_1_1AAB0(fn_1_19D30(m), &(c)->pair); \
    fn_1_1AA88(fn_1_19D28(m), (c), 1);

#define RA_ERASE2(b) \
    if ((b)->left != 0) { \
        RNODE *c = (b)->left; \
        RA_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        RNODE *c = (b)->right; \
        RA_ERASE3(c) \
    } \
    fn_1_19D30(m); \
    fn_1_19D28(m); \
    fn_1_E7E0(b);

#define RA_ERASE1(a) \
    if ((a)->left != 0) { \
        RNODE *b = (a)->left; \
        RA_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        RNODE *b = (a)->right; \
        RA_ERASE2(b) \
    } \
    fn_1_1AA7C(m); \
    fn_1_1AA78(&m->root); \
    fn_1_E7E0(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_198C8(RMAP *m, RNODE *volatile n)
{
    if (n->left != 0) {
        RNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      fn_1_19D30(m);      fn_1_19D28((RMAP *)m);      fn_1_E7E0(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      fn_1_19D30(m);      fn_1_19D28((RMAP *)m);      fn_1_E7E0(b);      }      fn_1_1AA7C(m);      fn_1_1AA78(&m->root);      fn_1_E7E0(a);
    }
    if (n->right != 0) {
        RNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      fn_1_19D30(m);      fn_1_19D28((RMAP *)m);      fn_1_E7E0(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_198C8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_198C8(m, (c)->right);      }      fn_1_1AAB0(fn_1_19D30(m), &(c)->pair);      fn_1_1AA88(fn_1_19D28((RMAP *)m), (c), 1);      }      fn_1_19D30(m);      fn_1_19D28((RMAP *)m);      fn_1_E7E0(b);      }      fn_1_1AA7C(m);      fn_1_1AA78(&m->root);      fn_1_E7E0(a);
    }
    (void)n;
    fn_1_E7E0(n);
}

/* Child deleters of the tree erase. */
#define RB_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19EC8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19EC8(m, (c)->right); \
    } \
    fn_1_1AADC(fn_1_1A330(m), &(c)->pair); \
    fn_1_1AAB4(fn_1_1A328(m), (c), 1);

#define RB_ERASE2(b) \
    if ((b)->left != 0) { \
        RNODE *c = (b)->left; \
        RB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        RNODE *c = (b)->right; \
        RB_ERASE3(c) \
    } \
    fn_1_1A330(m); \
    fn_1_1A328(m); \
    fn_1_E7E0(b);

#define RB_ERASE1(a) \
    if ((a)->left != 0) { \
        RNODE *b = (a)->left; \
        RB_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        RNODE *b = (a)->right; \
        RB_ERASE2(b) \
    } \
    fn_1_1AA84(m); \
    fn_1_1AA80(&m->root); \
    fn_1_E7E0(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_19EC8(RMAP *m, RNODE *volatile n)
{
    if (n->left != 0) {
        RNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      fn_1_1A330(m);      fn_1_1A328((RMAP *)m);      fn_1_E7E0(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      fn_1_1A330(m);      fn_1_1A328((RMAP *)m);      fn_1_E7E0(b);      }      fn_1_1AA84(m);      fn_1_1AA80(&m->root);      fn_1_E7E0(a);
    }
    if (n->right != 0) {
        RNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      fn_1_1A330(m);      fn_1_1A328((RMAP *)m);      fn_1_E7E0(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19EC8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19EC8(m, (c)->right);      }      fn_1_1AADC(fn_1_1A330(m), &(c)->pair);      fn_1_1AAB4(fn_1_1A328((RMAP *)m), (c), 1);      }      fn_1_1A330(m);      fn_1_1A328((RMAP *)m);      fn_1_E7E0(b);      }      fn_1_1AA84(m);      fn_1_1AA80(&m->root);      fn_1_E7E0(a);
    }
    (void)n;
    fn_1_E7E0(n);
}


void *fn_1_19D28(RMAP *m)
{
    return &m->root;
}

void *fn_1_1A328(RMAP *m)
{
    return &m->root;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19D34 {
extern "C" const bool lbl_1_data_11E6;
extern "C" const bool lbl_1_data_11E7;
extern "C" __int_map::node *fn_1_1A4C8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_19D34(__int_map *self, const __int_pair &value)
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
        p = fn_1_1A4C8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11E6);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11E7);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1A334 {
extern "C" const bool lbl_1_data_11E4;
extern "C" const bool lbl_1_data_11E5;
extern "C" __int_map::node *fn_1_1A630(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1A334(__int_map *self, const __int_pair &value)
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
        p = fn_1_1A630(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11E4);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11E5);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

void fn_1_19E88(RMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        RNODE *r = (RNODE *)&m->root;
        RNODE **bp = &m->begin;

        *bp = r;
    }
}

void fn_1_1A488(RMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        RNODE *r = (RNODE *)&m->root;
        RNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A4C8 {
extern "C" char lbl_1_data_1205[];
extern "C" void fn_1_DD60(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_121F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1205> __map_lbl_1_data_1205;
extern "C" __map_lbl_1_data_1205::node *fn_1_1A4C8(__map_lbl_1_data_1205 *self, __map_lbl_1_data_1205::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_121F);
    }
    __map_lbl_1_data_1205::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_DD60(added, self->root());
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

/* ===== Slice 0x13D98-0x1E730 ===== */
#pragma dont_inline on

/* Copy of fn_1_1A4C8 for the second map (post callbacks). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A630 {
extern "C" char lbl_1_data_1205[];
extern "C" void fn_1_DD60(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_121F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1205> __map_lbl_1_data_1205;
extern "C" __map_lbl_1_data_1205::node *fn_1_1A630(__map_lbl_1_data_1205 *self, __map_lbl_1_data_1205::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_121F);
    }
    __map_lbl_1_data_1205::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_DD60(added, self->root());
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

/* map::erase(iterator). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A798 {
extern "C" void fn_1_16350(__node_base *removed, __node_base *root);
extern "C" void fn_1_1A798(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_16350(victim, self->root());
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
/* for_each over a circular list that tolerates the callback unlinking/relinking nodes. */
void fn_1_1A930(M777NODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        M777NODE tmp;

        M777NODE *tp = &tmp;

        fn_1_1ADA8(tp);
        fn_1_1AE9C(head, &tmp);
        while (!LEmpty(&tmp)) {
            M777NODE *a = tmp.next;
            M777NODE *b = a;
            M777NODE *n = b;

            fn_1_1AE18(n);
            fn_1_1AE6C(n, head);
            f(n);
        }
        fn_1_1ADB4(&tmp, 0);
    }
}

/* List node dtor body: unlink (the node keeps its stale pointers). */
void *fn_1_1ADB4(void *p, s16 del)
{
#define n ((M777NODE *)p)
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_E7E0(n);
        }
    }
    return n;
#undef n
}

/* Intrusive circular list. */
void fn_1_1ADA8(M777NODE *n)
{
    n->next = n;
    n->prev = n;
}

void fn_1_1AE18(M777NODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1AE3C(M777NODE *n, M777NODE *pos)
{
    M777NODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1AE6C(M777NODE *n, M777NODE *pos)
{
    M777NODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Move every node of a in front of b (list::splice). */
void fn_1_1AE9C(M777NODE *a, M777NODE *b)
{
    if (!LEmpty(a)) {
        M777NODE *bp = b;
        M777NODE *first = a->next;
        M777NODE *last = a->prev;

        a->next = a;
        a->prev = a;
        first->prev = bp->prev;
        last->next = bp;
        bp->prev->next = first;
        bp->prev = last;
    }
}

typedef u8 (*M777LCMP)(void *a, void *b);
extern M777NODE *fn_1_1AFDC(M777LCMP cmp, M777NODE *list);
extern M777NODE *fn_1_1B684(M777NODE *list);
extern M777NODE *fn_1_1B6D8(M777LCMP cmp, M777NODE *a, M777NODE *b);

/* list::sort: break the ring, merge sort the singly linked chain, then rebuild the prev links. */
void fn_1_1AF24(M777NODE *list, M777LCMP cmp)
{
    if (!LEmpty(list)) {
        M777NODE *n;
        M777NODE *p;

        list->prev->next = 0;
        n = fn_1_1AFDC(cmp, list->next);
        list->next = n;
        p = list;
        while (n != 0) {
            n->prev = p;
            p = n;
            n = n->next;
        }
        list->prev = p;
        p->next = list;
    }
}

/* Merge sort of a null terminated chain (next at +0). */
M777NODE *fn_1_1AFDC(M777LCMP cmp, M777NODE *list)
{
    M777NODE *first;
    M777NODE *second;

    if (list == 0) {
        return 0;
    }
    if (((M777NODE *)list)->next == 0) { // the original downcasts the link base here
        return list;
    }
    first = list;
    second = (M777NODE *)fn_1_1B684(first);
    first = fn_1_1AFDC(cmp, first);
    second = fn_1_1AFDC(cmp, second);
    return (M777NODE *)fn_1_1B6D8(cmp, first, second);
}

/* Cut the chain in the middle, returns the second half. */
M777NODE *fn_1_1B684(M777NODE *list)
{
    M777NODE *fast = list->next;

    if (fast != 0) {
        fast = fast->next;
    }
    while (fast != 0) {
        list = list->next;
        fast = fast->next;
        if (fast != 0) {
            fast = fast->next;
        }
    }
    fast = list->next;
    list->next = 0;
    return fast;
}

/* Merge two sorted chains; cmp(a, b) true takes a first. */
#pragma dont_inline on
M777NODE *fn_1_1B6D8(M777LCMP cmp, M777NODE *a, M777NODE *b)
{
    M777NODE *head[5];
    M777NODE **tail = &head[0];

    while (a != 0 && b != 0) {
        if (cmp(a, b)) {
            *tail = a;
            tail = (M777NODE **)a;
            a = a->next;
        } else {
            *tail = b;
            tail = (M777NODE **)b;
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
#pragma dont_inline off

/* ---- Game shell helpers (same as m784 GameShell_*) ---- */
#pragma dont_inline on
extern OMOBJMAN *MgActorObjectSetup(void);
extern s32 lbl_1_bss_188;
extern s32 lbl_1_bss_190;

/* Actor-style start: object manager from the actor setup, then the per-frame object. */
#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_1B994(M777GAME *game)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)game)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_1BA10);
}
#pragma cplusplus off

#pragma dont_inline on

/* Shows the record message (not in battle minigames). */
void fn_1_1C020(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        M777GAME *a = lbl_1_bss_80;
        M777GAME *b = a;
        M777GAME *game = b;

        game->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

void fn_1_1C120(M777THREAD2 *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_24974(thread, 0);
    }
}

void fn_1_1C180(M777THREAD2 *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_24974(thread, 0);
    }
}

/* Static constructor: time bases in frames. */
void fn_1_1C23C(void)
{
    lbl_1_bss_188 = fn_1_380(2);
    lbl_1_bss_18C = (s32)fn_1_2CC(3.5);
    lbl_1_bss_190 = (s32)fn_1_2CC(3.5);
}

/* ANIMBMP data format to GX texture format. */
#pragma dont_inline off
s32 fn_1_1C2C0(u8 type)
{
    switch (type & 0xF) {
    case 0:
        return 6;
    case 1:
    case 2:
        return 5;
    case 5:
        return 3;
    case 6:
        return 2;
    case 7:
        return 1;
    case 8:
        return 0;
    case 9:
        return 0x27;
    case 10:
        return 0xe;
    }
    return -1;
}
#pragma dont_inline on

/* ---- vector<u8> (texture buffer): reserve / insert ---- */
extern char lbl_1_data_12C0[];
extern char lbl_1_data_12DD[];
extern char lbl_1_data_12F7[];
extern u8 lbl_1_bss_198;
extern u8 lbl_1_bss_199;
extern u8 lbl_1_bss_19A;
extern u8 lbl_1_bss_19B;

/* Byte iterator object (8 bytes, only the pointer is set). */
typedef struct M777It_s {
    u8 *p;
    s32 unk;
} M777IT;

/* vector<u8>::reserve(n). */
void fn_1_1CA1C(M777VECV *v, u32 n)
{
    u8 **dp2;
    u8 *nbuf;
    M777VECV *a;
    u8 **dp;
    u8 **dp3;
    M777VECV *vp;
    u8 *old;
    u8 *t;
    u8 *end;
    u8 *nb;
    s32 len;
    M777VECV *b;
    u32 maxn;
    M777VECV *self2;
    u32 t1;
    u32 t2;
    M777VECV *self;

    a = v;
    if (n > (u32)a->unk0) {
        b = v;
        (void)b; // MATCH HACK
        maxn = -1;
        t1 = maxn;
        t2 = t1;
        if (n > t2) {
            fprintf(&__files[2], lbl_1_data_12F7);
            fn_800F6464();
        }
        dp = (u8 **)&v->data;
        old = *dp;
        dp2 = (u8 **)&v->data;
        self = v;
        self2 = self;
        nbuf = fn_1_E6E0(n);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_12DD);
            fn_800F6464();
        }
        t = nbuf;
        *dp2 = t;
        if (old != 0) {
            dp3 = (u8 **)&v->data;
            nb = *dp3;
            end = old + v->count;
            len = end - old;
            memcpy(nb, old, len);
            fn_1_E7E0(old);
        }
        vp = v;
        vp->unk0 = n;
    }
}

/* vector<u8>::insert(pos, first, last): the source is read through a __convert_iterator. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C5AC {
extern "C" char lbl_1_data_12DD[];
extern "C" char lbl_1_data_12C0[];
typedef __convert_iterator<u8, u8 *> __source;
extern "C" void fn_1_1C5AC(__vector<u8, lbl_1_data_12DD> *self, u8 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_12C0);
    }
    if (self->size_ + count <= self->capacity()) {
        u8 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u8 *old = self->storage_ref();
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
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* ---- texture buffer loader ---- */


/* The texture buffer is a std::vector<u8>; a range insert reads its source through a __convert_iterator. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C330 {
typedef __convert_iterator<u8, u8 *> __source;
struct __false_value {};
struct __true_value {};
struct __byte_storage {
    /* 0x0 */ u32 capacity_;
    /* 0x4 */ u32 size_;
    /* 0x8 */ u8 *data_;
    u8 *&storage_ref() { return data_; }
    u8 *begin() { return storage_ref(); }
    u8 *end() { return storage_ref() + size_; }
};
struct TextureBuffer;
extern "C" void fn_1_1C5AC(TextureBuffer *self, u8 *position, __source first, __source last, __forward_tag);
extern "C" void fn_1_1CA1C(TextureBuffer *self, u32 count);
struct TextureBuffer : __byte_storage {
    u32 size() const { return size_; }
    u8 *begin() { return reinterpret_cast<u8 *>(__byte_storage::begin()); }
    u8 *end() { return reinterpret_cast<u8 *>(__byte_storage::end()); }
    void clear() { size_ = 0; }
    void reserve(u32 count) { fn_1_1CA1C(this, count); }
    void __insert_range(u8 *position, u8 *first, u8 *last)
    {
        fn_1_1C5AC(this, reinterpret_cast<u8 *>(position), __source(first), __source(last), __forward_tag());
    }
    void __insert(u8 *position, u8 *first, u8 *last, __false_value, __true_value, __false_value)
    {
        __insert_range(position, first, last);
    }
    void insert(u8 *position, u8 *first, u8 *last)
    {
        __insert(position, first, last, __false_value(), __true_value(), __false_value());
    }
};

/* Builds the GX texture from a source description: concatenates all mip levels into buf and inits obj. */
extern "C" void fn_1_1C330(void *obj, ANIMDATA *src, TextureBuffer *buf, s32 aniso)
{
    ANIMBMP *lv = src->bmp;
    s32 fmt = fn_1_1C2C0((s32)lv->dataFmt); // MATCH HACK
    u32 w = (u16)lv->sizeX;
    u32 h = (u16)lv->sizeY;
    s32 mips = src->bmpNum;
    s32 i;

    buf->reserve(GXGetTexBufferSize(w, h, fmt, 1, (u8)mips));
    buf->clear();
    for (i = 0; i < mips; i++, lv++) {
        buf->insert(buf->end(), (u8 *)lv->data, (u8 *)lv->data + lv->dataSize);
    }
    DCFlushRangeNoSync(buf->begin(), buf->size());
    fn_1_1ABEC(obj, buf->begin(), w, h, (GXTexFmt)fmt, GX_REPEAT, GX_REPEAT, mips, (GXAnisotropy)aniso);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* ---- CModel constructors (flags from fn_1_1E730 / fn_1_1E744 applied to every new model) ---- */
extern u8 lbl_1_bss_1A0;
extern u8 lbl_1_bss_1A1;

#pragma dont_inline off
/* Applies the global model flags to a fresh model. */
void fn_1_1CB30(M777MODEL *m)
{
    if (lbl_1_bss_1A0 != 0) {
        fn_1_1D0F4(m, 0x4000);
    }
    if (lbl_1_bss_1A1 != 0) {
        fn_1_1D0F4(m, 0x40000040);
        fn_1_1D0F4(m, 0x40000001);
    }
}

M777MODEL *fn_1_1CBAC(M777MODEL *m, void *data)
{
    s16 id = Hu3DModelCreate(data);

    m->id = id;
    fn_1_1CB30(m);
    return m;
}

/* Creates a model from a data number (heap 2) and takes ownership of it. */
void fn_1_1CC8C(M777MODEL *m, s32 dataNum)
{
    fn_1_1D0AC(m, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1CB30(m);
}

M777MODEL *fn_1_1CD2C(M777MODEL *m, void *data)
{
    s16 id = Hu3DHookFuncCreate(data);

    m->id = id;
    fn_1_1CB30(m);
    return m;
}

/* Character model slot -> bit mask (1 << n for n 0..4, else 0). */
s32 fn_1_1CDC8(s32 n)
{
    s32 r = 0;

    switch (n) {
        case 0:
            r = 1;
            break;
        case 1:
            r = 2;
            break;
        case 2:
            r = 4;
            break;
        case 3:
            r = 8;
            break;
        case 4:
            r = 0x10;
            break;
    }
    return r;
}

M777MODEL *fn_1_1CE34(M777MODEL *m, s32 id, s32 arg)
{
    s16 mid = CharModelCreate((s16)id, (s16)fn_1_1CDC8(arg));

    m->id = mid;
    fn_1_1CB30(m);
    return m;
}

/* Link model: shares the mesh of src. The by-pointer variant. */
M777MODEL *fn_1_1CF48(M777MODEL *m, M777MODEL *volatile src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    fn_1_1CB30(m);
    return m;
}

M777MODEL *fn_1_1CFF8(M777MODEL *m, M777MODEL *src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    fn_1_1CB30(m);
    return m;
}
#pragma dont_inline on

/* Pos / rot / scale from a transform block (vectors at +0x18, +0x24, +0x30). */
typedef struct M777Xform_s {
    /* 0x00 */ u8 pad[0x18];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec scale;
} M777XFORM;

void fn_1_1D198(M777MODEL *m, M777XFORM *x)
{
    s16 id = m->id;

    Hu3DModelPosSet(id, x->pos.x, x->pos.y, x->pos.z);
    Hu3DModelRotSet(id, x->rot.x, x->rot.y, x->rot.z);
    Hu3DModelScaleSet(id, x->scale.x, x->scale.y, x->scale.z);
}

/* ---- CModel wrapper bodies (defined late so the callers above keep their calls) ---- */
/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_1D0AC(M777MODEL *m, s16 id)
{
    if (m->id >= 0) {
        Hu3DModelKill(m->id);
    }
    return m->id = id;
}

M777MODEL *fn_1_1CC48(M777MODEL *m, s32 arg)
{
    m->id = -1;
    fn_1_1CC8C(m, arg);
    return m;
}

void fn_1_1D0F4(M777MODEL *m, u32 attr)
{
    Hu3DModelAttrSet(m->id, attr);
}

void fn_1_1D12C(M777MODEL *m, u32 attr)
{
    Hu3DModelAttrReset(m->id, attr);
}

u32 fn_1_1D164(M777MODEL *m)
{
    return Hu3DModelAttrGet((s16)m->id);
}

void fn_1_1D214(M777MODEL *m, Vec *v)
{
    Hu3DModelPosSet(m->id, v->x, v->y, v->z);
}

Vec *fn_1_1D25C(M777MODEL *m, Vec *v)
{
    Hu3DModelPosGet((s16)m->id, v);
    return v;
}

void fn_1_1D2A4(M777MODEL *m, Vec *v)
{
    Hu3DModelRotSet(m->id, v->x, v->y, v->z);
}

Vec *fn_1_1D2EC(M777MODEL *m, Vec *v)
{
    Hu3DModelRotGet((s16)m->id, v);
    return v;
}

/* Y rotation only. */
void fn_1_1D334(M777MODEL *m, f32 y)
{
    Hu3DModelRotSet(m->id, 0.0f, y, 0.0f);
}

f32 fn_1_1D384(M777MODEL *m)
{
    Vec rot;

    Hu3DModelRotGet((s16)m->id, &rot);
    return rot.y;
}

void fn_1_1D3C0(M777MODEL *m, Vec *v)
{
    Hu3DModelScaleSet(m->id, v->x, v->y, v->z);
}

void fn_1_1D408(M777MODEL *m, f32 s)
{
    Hu3DModelScaleSet(m->id, s, s, s);
}

void fn_1_1D450(M777MODEL *m, f32 tpLvl)
{
    Hu3DModelTPLvlSet(m->id, tpLvl);
}

void fn_1_1D488(M777MODEL *m, s16 layer)
{
    Hu3DModelLayerSet(m->id, layer);
}

void fn_1_1D4C0(M777MODEL *m, u16 cameraBit)
{
    Hu3DModelCameraSet(m->id, cameraBit);
}

u8 fn_1_1D4F8(M777MODEL *m, u16 cameraBit)
{
    return Hu3DModelCameraInfoSet((s16)m->id, cameraBit) != 0;
}

s32 fn_1_1D5AC(M777MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

void fn_1_1D6DC(M777MODEL *m, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)m->id, objName, mtx);
}

HSF_OBJECT *fn_1_1D720(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);

    return obj;
}

void fn_1_1DB4C(M777MODEL *m)
{
    Hu3DModelShadowSet(m->id);
}

void fn_1_1DC44(M777MODEL *m)
{
    Hu3DModelShadowReset(m->id);
}

void fn_1_1DC74(M777MODEL *m)
{
    Hu3DModelShadowMapSet(m->id);
}

void fn_1_1DCA4(M777MODEL *m, char *objName)
{
    Hu3DModelShadowMapObjSet(m->id, objName);
}

void fn_1_1DCDC(M777MODEL *m)
{
    Hu3DModelShadowMapReset(m->id);
}

Vec *fn_1_1DF58(M777MODEL *m, char *objName, Vec *pos)
{
    Hu3DModelObjPosGet((s16)m->id, objName, pos);
    return pos;
}

void fn_1_1DFA8(M777MODEL *m, f32 time)
{
    Hu3DMotionTimeSet(m->id, time);
}

void fn_1_1DFE0(M777MODEL *m, f32 time)
{
    Hu3DMotionOverlayTimeSet(m->id, time);
}

void fn_1_1E5CC(M777MODEL *m)
{
    Hu3DMotionCalc(m->id);
}

void fn_1_1E5FC(M777MODEL *m)
{
    Hu3DMotionOverlayReset(m->id);
}

void fn_1_1E6AC(M777MODEL *m)
{
    Hu3DModelHookReset(m->id);
}


/* ---- CModel wrapper bodies, part 2 (ported from m782DLL, offset 0x108) ---- */
extern void fn_1_1D9D0(M777MODEL *m, M777VEC *out, M777VEC *names);
#pragma dont_inline on
/* Light params of the named light object of the model. */
s16 fn_1_1D544(M777MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    return Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* Ambient color from a Vec (r, g, b). */
void fn_1_1D5F0(M777MODEL *m, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[m->id];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1D634(M777MODEL *m, void *hookData)
{
    Hu3DData[m->id].hookData = hookData;
}

Mtx *fn_1_1D654(M777MODEL *m)
{
    return &Hu3DData[m->id].mtx;
}

/* Copies mtx over the model matrix. */
void fn_1_1D674(M777MODEL *m, Mtx mtx)
{
    Mtx *q;
    Mtx *p = &Hu3DData[m->id].mtx;

    q = p;
    PSMTXCopy(mtx, *q);
}

/* Fills v with the names (first word, char *) of every object of the model. */
void fn_1_1D76C(M777MODEL *m, M777VEC *v)
{
    v->count = 0;
    if (m->id >= 0) {
        HSF_DATA *hsf = Hu3DData[m->id].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&v->data;
            void **endp = (void **)*pd + v->count;

            fn_1_2D58(v, endp, 1, (void **)obj);
            i++;
            obj += 1;
        }
    }
}

/* Names of all objects of the model except the single name `name`. */
void fn_1_1D818(M777MODEL *m, M777VEC *out, char *name)
{
    M777VEC ex;
    M777VEC *p = &ex;
    M777VEC *q = p;

    q->unk0 = 0;
    q->count = 0;
    q->data = NULL;
    fn_1_709C(q, 1, (void **)&name);
    fn_1_1D9D0(m, out, &ex);
    if (ex.data != 0) {
        void *d = ex.data;

        fn_1_E7E0(d);
    }
}

M777VEC *fn_1_1D8B0(M777VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void **const *p = &v->data;

                if (*p != 0) {
                    void ***q = &v->data;
                    void **d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

M777VEC *fn_1_1D944(M777VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void **const *p = &v->data;

            if (*p != 0) {
                void ***q = &v->data;
                void **d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

/* Names of all objects of the model except those listed in `names` (strcmp). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D9D0 {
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
extern "C" void fn_1_2D58(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_2CC8(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_2D58(this, end(), 1, value); }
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
        fn_1_2D58(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_2CC8(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1D9D0(s16 *model, NameList *found, NameList *names)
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

/* Object flags through the object const data (+8). */
void fn_1_1DB7C(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr |= 0x400;
}

void fn_1_1DBE0(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr &= ~0x400;
}

void fn_1_1DD0C(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr &= ~8;
}

/* Object flags (+0xC): bit 0x400 hides the object. */
void fn_1_1DD70(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;

    o4->flags |= 0x400;
}

void fn_1_1DDD0(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;

    o4->flags &= ~0x400;
}

/* Hide an object: flag it and scale it to zero. */
void fn_1_1DE30(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_TRANSFORM *t;

    o4->flags |= 0x400;
    t = &o4->mesh.base;
    t->scale.x = 0.0f;
    t->scale.y = 0.0f;
    t->scale.z = 0.0f;
}

/* Show an object: clear the flag and scale it to one. */
void fn_1_1DEC4(M777MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_TRANSFORM *t;

    o4->flags &= ~0x400;
    t = &o4->mesh.base;
    t->scale.x = 1.0f;
    t->scale.y = 1.0f;
    t->scale.z = 1.0f;
}

void fn_1_1E018(M777MODEL *m, f32 time)
{
    Hu3DMotionShapeTimeSet(m->id, time);
}

/* Motion start / end (the shift motion when one is playing). */
void fn_1_1E050(M777MODEL *m, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(m->id) < 0) {
        Hu3DMotionStartEndSet(m->id, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(m->id, start, end);
    }
}

f32 fn_1_1E0C8(M777MODEL *m)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)m->id) < 0) {
        t = Hu3DMotionTimeGet((s16)m->id);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)m->id) - 1.0f;
    }
    return t;
}

f32 fn_1_1E14C(M777MODEL *m)
{
    return Hu3DMotionOverlayTimeGet((s16)m->id);
}

f32 fn_1_1E180(M777MODEL *m)
{
    return Hu3DMotionShapeTimeGet((s16)m->id);
}

f32 fn_1_1E1B4(M777MODEL *m)
{
    return Hu3DMotionMaxTimeGet((s16)m->id);
}

f32 fn_1_1E1E8(M777MODEL *m)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)m->id);
}

f32 fn_1_1E21C(M777MODEL *m)
{
    return Hu3DMotionShapeMaxTimeGet((s16)m->id);
}

/* Motion speed; flag != 0 converts from frames (speed * 60 / 60). */
void fn_1_1E250(M777MODEL *m, f32 speed, u8 flag)
{
    f64 s;
    f32 fs;
    s32 i;

    if (flag != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    fs = (f32)s;
    Hu3DMotionSpeedSet(m->id, fs);
    Hu3DMotionShiftSpeedSet(m->id, fs);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[m->id].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(m->id, i, fs);
        }
    }
}

void fn_1_1E358(M777MODEL *m, f32 speed, u8 flag)
{
    f64 s;
    s16 id;

    if (flag != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    id = (s16)m->id;
    Hu3DMotionShapeSpeedSet(id, (f32)s);
}

/* Normal motion finished (no shift motion playing). */
u8 fn_1_1E3F8(M777MODEL *m)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)m->id) < 0 && Hu3DMotionEndCheck((s16)m->id) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished. */
s32 fn_1_1E460(M777MODEL *m)
{
    u32 attr;
    f32 t;
    f32 max;
    f32 t0;
    f32 max0;

    if (Hu3DMotionShapeIDGet((s16)m->id) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)m->id) & 0xBFFFFFFF;
    if ((attr & 0x40000040) != 0) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)m->id);
    t = t0;
    if ((attr & 0x40000100) != 0) {
        return t <= 0.0f;
    }
    max0 = Hu3DMotionShapeMaxTimeGet((s16)m->id);
    max = max0;
    return t >= max;
}

u8 fn_1_1E588(M777MODEL *m)
{
    return Hu3DMotionOverlayEndCheck((s16)m->id) != 0;
}


void fn_1_1E62C(M777MODEL *m, char *objName, u32 forceAttr)
{
    Hu3DMotionNoMotSet(m->id, objName, forceAttr);
}

void fn_1_1E66C(M777MODEL *m, char *objName, s16 hookId)
{
    Hu3DModelHookSet(m->id, objName, hookId);
}

/* Moves another model to the position of a named object of this model. */
void fn_1_1E6DC(M777MODEL *m, char *objName, s16 target)
{
    Vec pos;

    Hu3DModelObjPosGet(m->id, objName, &pos);
    Hu3DModelPosSet(target, pos.x, pos.y, pos.z);
}

/* ---- Hook model (a CModel whose draw hook calls back into the owner) and texture object init ---- */
extern void fn_1_1D634(M777MODEL *m, void *hookData);
extern M777MODEL *fn_1_1CD2C(M777MODEL *m, void *data);
extern void fn_1_1ABA8(HU3D_MODEL *model, void *mtx);
extern u8 lbl_1_data_1240[];

struct M777HookObj_s;

typedef struct M777HookVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*draw)(struct M777HookObj_s *obj, void *mtx);
} M777HOOKVT;

/* CModel with a vtable at +4. */
typedef struct M777HookObj_s {
    /* 0x0 */ s16 id;
    /* 0x4 */ M777HOOKVT *vt;
} M777HOOKOBJ;

M777MODEL *fn_1_1AAE0(M777MODEL *m)
{
    fn_1_1CD2C(m, fn_1_1ABA8);
    ((M777HOOKOBJ *)m)->vt = (M777HOOKVT *)lbl_1_data_1240;
    fn_1_1D634(m, m);
    return m;
}

M777MODEL *fn_1_1AB34(M777MODEL *m, s16 del)
{
    if (m != 0) {
        ((M777HOOKOBJ *)m)->vt = (M777HOOKVT *)lbl_1_data_1240;
        if (m != 0) {
            if (m != 0) {
                fn_1_1D0AC(m, -1);
            }
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

/* Draw hook: forwards to the owner stored in the model's hook data. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1ABA8 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1ABA8(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* GXInitTexObj + GXInitTexObjLOD (trilinear when there is more than one mip level). */
void fn_1_1ABEC(void *obj, void *img, u16 w, u16 h, GXTexFmt fmt, GXTexWrapMode ws, GXTexWrapMode wt, s32 mips, GXAnisotropy aniso)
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

/* ===== Slice 0x1E758-0x2161C: joint motion cache on a model, vector helpers, MT19937, pad/rumble helpers ===== */

extern f32 lbl_1_rodata_B58;
extern char lbl_1_data_1368[];
extern char lbl_1_data_1385[];
extern s16 fn_1_1EEB8(M777MODEL2 *c, u32 key);
extern void fn_1_1F034(M777VECV *v, M777MOTENT *volatile pos, u32 n, M777MOTENT *val);
extern void fn_1_1F6F8(M777VECV *v);
extern M777VECV *fn_1_1F66C(M777VECV *v, s16 del);

/* Model with a cache of joint motions (key -> motion id): ctor from a model id. */
M777MODEL2 *fn_1_1E758(M777MODEL2 *m, u32 id)
{
    fn_1_1CC48(&m->m, id);
    {
        M777VECV *m1 = &m->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

M777VECV *fn_1_1E7C4(M777VECV *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1F66C(p, 0);
        }
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

M777VECV *fn_1_1E824(M777VECV *p, s16 del)
{
    if (p != 0) {
        fn_1_1F66C(p, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_1E87C(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_1CFF8(&m->m, src);
    {
        M777VECV *m1 = &m->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

void *fn_1_1E8E8(M777MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_1F66C(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_1D0AC(&m->m, -1);
            }
        }
        if (del > 0) {
            fn_1_E7E0(m);
        }
    }
    return m;
}

/* Loads the joint motion data for key and caches it. */
void fn_1_1E974(M777MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M777MOTENT *pos;
    M777MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M777MOTENT *)*pd + c->motions.count;
    fn_1_1F034((M777VECV *)((M777VEC *)&c->motions), (void *)pos, 1, (void *)(&ent));
}

/* Same for a list of keys. */
void fn_1_1EA10(M777MODEL2 *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 key;
    void **pd;
    u32 *end;
    s16 mot;
    void *d;
    u32 k2;
    s16 m2;
    s16 mid;
    M777MOTENT *pos;

    end = keys + n;
    for (p = keys; p != end; p++) {
        M777MOTENT ent;

        key = *p;
        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.id;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M777MOTENT *)*pd + c->motions.count;
        fn_1_1F034((M777VECV *)((struct M784IntVec_s *)&c->motions), (void *)pos, 1, (void *)(&ent));
    }
}

/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_1EAD4(M777MODEL2 *c, u32 key, s32 attr)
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
    mot = fn_1_1EEB8((M777MODEL2 *)c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.id;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.id;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_B58);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1D12C((M777MODEL *)(&c->m), resetBits);
        fn_1_1D0F4((M777MODEL *)(&c->m), setBits);
    }
}

/* Blends into the cached motion for key unless it is already current or being shifted to. */
void fn_1_1EBC8(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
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

    e0 = (s16)(s32)c->m.id;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.id;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->m.id;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_1EEB8((M777MODEL2 *)c, key);
    if (mot != target) {
        fn_1_1D0F4((M777MODEL *)(&c->m), 0x40000002);
        e3 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_B58);
    }
}

void fn_1_1ECDC(M777MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_1EEB8(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_B58);
}

void fn_1_1ED54(M777MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_1EEB8(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_B58);
    fn_1_1D12C(&c->m, 0x400001C0);
    fn_1_1D0F4(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_1E018(&c->m, fn_1_1E21C(&c->m));
    }
}

void fn_1_1EE24(M777MODEL2 *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1EEB8(c, key), attr);
}

/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
typedef struct M751ModelRec_s {
    /* 0x00 */ s16 model;
} M777MODELREC;

typedef struct M751MotMdl_s {
    /* 0x00 */ M777MODELREC rec;
    /* 0x04 */ M751INTVEC motions;
} M777MOTMDL;

#pragma dont_inline off
s32 fn_1_1EE60(M777MOTMDL *volatile thisP)
{
    s16 mdl = (s16)(s32)thisP->rec.model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}
#pragma dont_inline on

#pragma dont_inline off

#pragma dont_inline on
s32 fn_1_1EEA4(s32 *p, s32 v)
{
    return *p == v;
}
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off
static M777MOTENT *M777_MotDtor2(M777MOTENT *x)
{
    return x;
}
#pragma dont_inline on

/* Finds the cached motion for key, loading it when missing. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1EEB8 {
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

extern "C" void fn_1_1F034(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_1EEA4(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_1F034(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_1EEB8(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_1EEA4), dataNum));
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

void fn_1_1F034(M777VECV *v, M777MOTENT *volatile pos, u32 n, M777MOTENT *val)
{
    M777MOTENT *val2;
    M777MOTENT *end;
    M777MOTENT *p;
    M777MOTENT *p1;
    M777MOTENT *q1;
    M777MOTENT *q2;
    M777MOTENT *pf;
    M777MOTENT *r19;
    M777MOTENT *r18;
    M777MOTENT *r17;
    M777MOTENT *q;
    M777VECV tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M777MOTENT *volatile pe;
    volatile u32 newCount;
    M777MOTENT *volatile oldEnd;
    volatile u32 kk;
    M777VECV *volatile vp;
    M777VECV *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M777MOTENT *volatile bs;
    M777MOTENT *volatile bd;


    M777MOTENT *volatile rl1;
    M777MOTENT *volatile rl2;
    M777MOTENT *volatile rl3;
    void *volatile dl;
    M777MOTENT *volatile t_c0;
    M777MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M777VECV *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M777VECV *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M777MOTENT *volatile t_90;
    M777MOTENT *volatile t_8c;
    M777MOTENT *volatile t_88;
    M777MOTENT *volatile t_84;
    M777MOTENT *volatile t_80;
    M777MOTENT *volatile t_7c;
    M777MOTENT *volatile t_78;
    M777MOTENT *volatile t_74;
    M777MOTENT *volatile t_70;
    M777MOTENT *volatile t_6c;
    M777MOTENT *volatile t_68;
    M777MOTENT *volatile t_64;
    M777MOTENT *volatile t_60;
    M777VECV *volatile t_5c;
    M777VECV *volatile t_58;
    M777VECV *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M777MOTENT *volatile t_44;
    void **volatile t_40;
    M777MOTENT *volatile t_3c;
    M777MOTENT *volatile t_38;
    M777MOTENT *volatile t_34;
    M777MOTENT *volatile t_30;
    M777MOTENT *volatile t_2c;
    M777MOTENT *volatile t_28;
    M777MOTENT *volatile t_24;
    M777MOTENT *volatile t_20;
    M777MOTENT *volatile t_1c;
    M777MOTENT *volatile t_18;
    M777MOTENT *volatile t_14;
    M777MOTENT *volatile t_10;
    M777MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1368);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M777MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M777_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M777_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M777_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_E6E0(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_1385);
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
        t_3c = (M777MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M777_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M777_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M777_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_1F6F8(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_E7E0(dl);
        }
    }
}

M777VECV *fn_1_1F66C(M777VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1F6F8(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            fn_1_E7E0(d);
        }
        if (del > 0) {
            fn_1_E7E0(v);
        }
    }
    return v;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F6F8 {
extern "C" void fn_1_1F6F8(__vector<__words<2> > *self)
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

#pragma dont_inline on

#pragma dont_inline on
/* Mersenne twister state: 624 words and the index. */
typedef struct M777MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M777MT;

extern u32 lbl_1_rodata_B98[2];

/* init_genrand. */
void fn_1_1F754(M777MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_1F7C8(M777MT *r, u32 *key, u32 len)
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
u32 fn_1_1F98C(M777MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_B98[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_B98[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_B98[y & 1];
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
u32 fn_1_1FB18(M777MT *r)
{
    return fn_1_1F98C(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_1FCB0(M777MT *r)
{
    return fn_1_1F98C(r) * 2.3283064e-10f;
}

f32 fn_1_1FE74(M777MT *r)
{
    return fn_1_1F98C(r) * 2.3283064e-10f;
}

f32 fn_1_20038(M777MT *r)
{
    return (0.5f + fn_1_1F98C(r)) * 2.3283064e-10f;
}

f64 fn_1_2020C(M777MT *r)
{
    u32 a = fn_1_1F98C(r) >> 5;
    u32 b = fn_1_1F98C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_20584(M777MT *r)
{
    u32 v = fn_1_1F98C(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

#pragma dont_inline on

/* ===== Pad-bound char object (GwPlayerConf slot at +0, char motion wrapper at +4) ===== */

typedef struct M777CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M777CHAR ch;
} M777CHROBJ;

/* std::vector<s16> layout. */
typedef struct M777S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M777S16VEC;

extern u16 lbl_1_data_13A2; /* s16 vector fill value (0) */
extern u32 lbl_1_rodata_BD0[4];
extern void fn_1_217AC(M777S16VEC *v, u32 n, u16 *valp);
extern void fn_1_218A8(M777S16VEC *v, u16 *pos, u32 n, u16 *val);

#define CHROBJ ((M777CHROBJ *)p)

void fn_1_20814(M777CHROBJ *o, s32 slot);

/* Char object ctor: slot, then the char motion wrapper. */
void *fn_1_20754(void *p, s32 slot, s32 arg)
{
    fn_1_20814(CHROBJ, slot);
    fn_1_11C50(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void *fn_1_207BC(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_11DEC(&CHROBJ->ch, 0);
        if (del > 0) {
            fn_1_E7E0(p);
        }
    }
    return p;
}

void fn_1_20814(M777CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_2081C(void *p)
{
    s32 pad;

    if ((u8)fn_1_208BC((s32 *)p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_20904(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_13A0 != 0) {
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
s32 fn_1_209D4(void)
{
    M777S16VEC v;
    M777S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M777S16VEC *pv;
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
    fn_1_217AC(pv2, 4, &lbl_1_data_13A2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_218A8(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            fn_1_E7E0(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_BD0[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        fn_1_E7E0(old2);
    }
    return allOk;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M777VECV *fn_1_20B8C(M777VECV *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void *const *p = &thisP->data;

                if (*p != 0) {
                    void **q = &thisP->data;
                    void *d = *q;

                    fn_1_E7E0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

M777VECV *fn_1_20C20(M777VECV *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void *const *p = &thisP->data;

            if (*p != 0) {
                void **q = &thisP->data;
                void *d = *q;

                fn_1_E7E0(d);
            }
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */
#pragma dont_inline off
static s32 M777_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M777_ChrPad(void *p)
{
    return (u8)M777_ChrIsCom(p) ? -1 : GwPlayerConf[CHROBJ->slot].padNo;
}

#define PAD16(NAME, ARR)               \
    s32 NAME(void *p)                  \
    {                                  \
        s32 pad = M777_ChrPad(p);      \
        return pad < 0 ? 0 : ARR[pad]; \
    }

#define PADF(NAME, ARR)                \
    f32 NAME(void *p)                  \
    {                                  \
        s32 pad = M777_ChrPad(p);      \
        f32 v;                         \
                                       \
        if (pad < 0) {                 \
            v = 0.0f;                  \
        } else {                       \
            v = ARR[pad];              \
        }                              \
                                       \
        return v;                      \
    }

#define PAD8(NAME, ARR)                \
    s32 NAME(void *p)                  \
    {                                  \
        s32 pad = M777_ChrPad(p);      \
        return pad < 0 ? 0 : ARR[pad]; \
    }

PAD16(fn_1_20CAC, HuPadBtn)
PAD16(fn_1_20D5C, HuPadBtnDown)
PAD16(fn_1_20E0C, HuPadBtnRep)
PADF(fn_1_20EBC, HuPadStkXf)
PADF(fn_1_20F84, HuPadStkYf)
PADF(fn_1_2104C, HuPadSubStkXf)
PADF(fn_1_21114, HuPadSubStkYf)
PADF(fn_1_211DC, HuPadTrigLf)
PADF(fn_1_212A4, HuPadTrigRf)
PAD8(fn_1_2136C, HuPadDStk)
PAD8(fn_1_21418, HuPadDStkRep)
PAD8(fn_1_214C4, HuPadDStkDown)

#pragma dont_inline on

/* ===== Char object helpers and vector<s16> (r1p1) ===== */
extern char lbl_1_data_13A4[];
extern char lbl_1_data_13B9[];
extern char lbl_1_data_13D3[];

/* Sub stick direction of the char object's pad (COM -> 0). */
#pragma dont_inline off
typedef struct M783Chr_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ u8 pad4[0x38];
    /* 0x3C */ s32 set;
    /* 0x40 */ u8 pad40[8];
    /* 0x48 */ u32 flags;
    /* 0x4C */ u8 pad4C[0xC];
    /* 0x58 */ f32 z;
    /* 0x5C */ u8 pad5C[0xD4 - 0x5C];
    /* 0xD4 */ struct M783Ai_s *ai;
} M777CHR;

static s32 M783_ChrIsCom(M777CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M777CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_21570(M777CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_2161C(M777CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

/* Model height of the slot's character. */
f32 fn_1_216C8(M777CHROBJ *o)
{
    s32 charNo = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(charNo);
}

/* vector<s16> holder dtor (deleting when del > 0). */
M777S16VEC *fn_1_21728(M777S16VEC *thisP, s16 del)
{
    if (thisP != 0) {
        u16 *const *p = &thisP->data;

        if (*p != 0) {
            u16 **q = &thisP->data;
            u16 *d = *q;

            fn_1_E7E0(d);
        }
        if (del > 0) {
            fn_1_E7E0(thisP);
        }
    }
    return thisP;
}

/* vector<s16>(n, value) constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_217AC {
extern "C" char lbl_1_data_13B9[];
extern "C" char lbl_1_data_13A4[];
extern "C" void fn_1_217AC(__vector<u16, lbl_1_data_13B9> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_13A4);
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

/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_218A8 {
extern "C" char lbl_1_data_13B9[];
extern "C" char lbl_1_data_13D3[];
extern "C" void fn_1_218A8(__vector<u16, lbl_1_data_13B9> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_13D3);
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
/* Random int in [0, n) from the shared MT (0 when n is 0). */
s32 fn_1_21CB0(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_1FB18((struct M777MT_s *)lbl_1_bss_1A8) % n;
    }
    return r;
}

/* Random double in [0,1) scaled by x. */
f32 fn_1_21D34(f32 x)
{
    return x * fn_1_2020C((struct M777MT_s *)lbl_1_bss_1A8);
}

/* Random float in [a, b). */
f32 fn_1_21D6C(f32 a, f32 b)
{
    return a + (b - a) * fn_1_1FCB0((struct M777MT_s *)lbl_1_bss_1A8);
}
