#define M727DLL_IMPL
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/pad.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "string.h"
#include "game/hu3d.h"
#include "game/animdata.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

extern f32 lbl_1_rodata_4A4;


struct GameShell_s;

/* Shell vtable. The base vtable has null entries for the pure virtuals. */
typedef struct GameShellVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s *(*dtor)(struct GameShell_s *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s *shell);
} GAMESHELLVTBL;

/* Base shell; the derived game object is 0x378 bytes and holds the thread at +0x30. */
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;

extern GAMESHELLVTBL ShellBaseVtbl;
extern u8 ShellNoFade;

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

extern GAMESHELL *ShellInst;

extern u8 ShellExitNormal;

extern s32 ShellTimeA;

extern s32 lbl_1_bss_E0;

extern s32 ShellTimeB;

extern s32 lbl_1_bss_E4;

extern s32 ShellTimeC;

extern s32 lbl_1_bss_E8;

extern s32 lbl_1_bss_74;

extern void *OpNew(u32 size);

extern void *fn_1_E374(u32 size);

struct M727Vec_s;

typedef struct M784EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M784EVMSG;

typedef struct M784QEnt_s {
    /* 0x0 */ M784EVMSG msg;
    /* 0xC */ f32 time;
} M784QENT;

typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;

void * fn_1_17DDC(M784PQ *v, u8 *volatile cmp, M784PQ *src);

struct M727EvMap_s;

struct M727EvNode_s;

extern void OpDelete(void *ptr);

extern void fn_1_E458(void *ptr);

extern s32 ThreadYield(void *thread, s32 arg);

s32 SecToFrames(s32 sec);

f64 SecToFramesF(f64 sec);

extern void GameShell_WinnerAdd(s32 player);

extern s32 GameShell_MesDone(void);

extern void GameShell_MesStart(void);

extern void fn_1_1BCA0(void);

extern void GameShell_ShowResult(void);

extern void GameShell_Finish(void);

extern void WipeFadeIn(void);

extern void WipeFadeOut(void);

/* defined after M727DELEGATE */
/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M727IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M727INTVEC;


extern void SeqLog(s32 a, s32 b, f32 c);

extern s32 RandMod(s32 n);

extern s32 RandNext(void);

extern s32 fn_1_21684(void);

typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;

void VecInsert(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);

extern void RandSeed(u32 seed);

extern void EngineUpdateA(void);

extern void EngineUpdateB(void);

typedef struct M727Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M727DELEGATE;

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);

extern void *fn_1_183C4(void *obj, s32 type);

extern void *fn_1_184A0(void *obj, s16 del);

extern void *fn_1_1B654(void *obj, s16 del);

extern void OpDelete(void *obj);

extern void fn_1_E458(void *obj);

extern void fn_1_1CD70(struct M727ModelRec_s *obj, s16 n);

extern void fn_1_1CDA8(struct M727ModelRec_s *obj, u16 bit);

extern void *fn_1_13B3C(void *obj, s16 del);

extern void fn_1_13C28(void *obj, s32 arg);

extern void *fn_1_12CA0(void *obj);

struct M727Look_s;

struct M727Pose_s;

extern void fn_1_11238(struct M727Look_s *look, struct M727Pose_s *pose);

s32 fn_1_E1AC(M727DELEGATE *m);

/* delegate is set */
extern void __ptmf_scall(void);

extern u8 fn_1_1DCE0(struct M727ModelRec_s *obj);

extern f32 fn_1_216E4(f32 lo, f32 hi);

typedef struct M727ModelRec_s {
    /* 0x00 */ s16 model;
} M727MODELREC;

/* Scale node of a cell model (fn_1_1D008 returns it): only the scale vector is touched. */
typedef struct M727Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M727NODE;

extern f32 fn_1_216AC(f32 range);

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];

extern int fprintf(FILESTUB *file, const char *fmt, ...);

extern void fn_800F6464(void);

extern void *fn_1_133F4(void *obj);

extern void *fn_1_1850C(void *obj);

extern void *fn_1_1861C(void *obj, s16 del);

extern void *fn_1_134C8(void *obj, s16 del);

extern void fn_1_A900(s32 n);

extern void fn_1_A8A0(u16 a, s32 b, s32 c, f32 d);

extern void fn_1_C0D0(u16 a, s32 b, s32 c, f32 d);

extern void fn_1_A870(s32 a, s32 b, f32 c, f32 d);

static GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

void GameShell_IsFinal(GAMESHELL *shell);

void GameShell_ExitObjFunc(OMOBJ *obj);

#pragma cplusplus on
/* C++ view of the shell vtable. */
class GameShellV {
public:
    virtual GameShellV *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objman);
    virtual void update();
    virtual void onExit();
};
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

extern void fn_1_19010(s32 type, M727INTVEC *out);

struct M727Game_s;
extern struct M727Game_s *fn_1_678(struct M727Game_s *thisP);

extern void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);

extern M727MODELREC *fn_1_1C530(M727MODELREC *rec, s32 id);

M727MODELREC *fn_1_1C830(M727MODELREC *thisP, M727MODELREC *volatile src);

s16 fn_1_1C994(M727MODELREC *thisP, s16 id);

extern void fn_1_1C9DC(M727MODELREC *rec, s32 flags);

extern void fn_1_1CA14(M727MODELREC *rec, s32 flags);

extern void fn_1_1CAFC(M727MODELREC *rec, Vec *pos);

extern void fn_1_1CB8C(M727MODELREC *rec, Vec *pos);

extern void fn_1_1CCA8(M727MODELREC *rec, Vec *pos);

extern void fn_1_1CE94(M727MODELREC *rec, u8 n);

extern M727NODE *fn_1_1D008(M727MODELREC *rec, const char *name);

extern void fn_1_BAAC(u16 a, s32 b, Vec *pos);

extern void *fn_1_200CC(void *inp, s32 index, s32 n);

extern s32 fn_1_20234(void *inp);

extern void *fn_1_20134(void *inp, s16 del);

typedef struct M702Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M702VEC;

typedef struct M702Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M702VEC motions;
} M702CHAR;

typedef struct M702MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M702MOTENT;

void fn_1_11E64(M702CHAR *c, u32 *keys, s32 n);

extern void fn_1_11FEC(void *chr, s32 id, f32 a, f32 b, s32 flags);

extern Vec *fn_1_1D840(M727MODELREC *chr, char *hook, Vec *out);

extern f32 fn_1_20834(void *inp);

extern f32 fn_1_208FC(void *inp);

extern f32 fn_1_209C4(void *inp);

extern f32 fn_1_20A8C(void *inp);

extern f32 fn_1_20B54(void *inp);

extern f32 fn_1_20C1C(void *inp);

/* One entry per camera bit: the range a sound pans over. */
typedef struct M727SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M727SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M727Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M727RANGE;

extern M727SNDVIEW lbl_1_data_3E8[16];

extern M727RANGE lbl_1_data_4A8;

/* First camera whose bit is set in mask. */
static HU3D_CAMERA *fn_1_BC50(u16 mask)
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

static M727SNDVIEW *fn_1_BCB4(u16 mask)
{
    s32 i;
    M727SNDVIEW *v;

    v = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_3E8;
}

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
static s32 fn_1_BE6C(f32 dist)
{
    M727RANGE *r = &lbl_1_data_4A8;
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
static s16 fn_1_BF60(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* Sets the view entries of every camera bit in mask. */
static void fn_1_C0D0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M727SNDVIEW *v;
    s32 i;

    v = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

static f32 M727_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M727SNDVIEW *view)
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

extern char lbl_1_data_4B8[];

extern char lbl_1_data_12BF[];

extern char lbl_1_data_4D3[];

extern char lbl_1_data_12A5[];

extern char lbl_1_data_4F0[];

extern char lbl_1_data_7B4[];

extern char lbl_1_data_4FC[];

extern char lbl_1_data_7BC[];

extern char lbl_1_data_504[];

extern s32 lbl_1_rodata_10;

extern s32 lbl_1_rodata_350;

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

extern OPHEAP *lbl_1_bss_A8;

extern OPHEAP *lbl_1_bss_E0_UNMAPPED;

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

void fn_1_14E84(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern SPRCACHE *lbl_1_bss_A0;

/* Map ctor: empty tree, key compare flag from *cmp, begin() is the header node. */
void fn_1_14E84(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

typedef struct M727Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M727LOOK;

extern void fn_1_EBE4(M727LOOK *look, Vec *x, Vec *y, Vec *z);

extern void *fn_1_E740(OPHEAP *h, u32 n);

extern void fn_1_11548(OPHEAP *h, void *p);

extern void fn_1_E5A0(OPHEAP *h, void *p);

extern OPHEAP *fn_1_E550(void *mem, s32 size);

extern void fn_1_E058(void);

extern void fn_1_2AF8(SPRNODE **out, SPRCACHE *m, s32 *key); /* returns the iterator by value: out is the hidden result pointer, no register result */

extern void fn_1_7128(SPRNODE **out, SPRCACHE *m, s32 *key); /* returns the iterator by value: out is the hidden result pointer, no register result */

extern void fn_1_8D64(SPRNODE **out, SPRCACHE *m, s32 *key); /* returns the iterator by value: out is the hidden result pointer, no register result */

extern SPRNODE *fn_1_D824(SPRNODE **out, SPRCACHE *m, s32 *key);

extern SPRPAIR *fn_1_D6FC(SPRCACHE *m, s32 *key);

extern SPRNODE *fn_1_DDDC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

extern SPRNODE *fn_1_1A4A8(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

extern void fn_1_D930(SPRCACHE *m, SPRNODE *n);

void fn_1_14550(struct M727EvMap_s *m, struct M727EvNode_s *n);

extern void fn_1_19D40(SPRCACHE *m, SPRNODE *n);

extern SPRCACHE *fn_1_3070(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern SPRCACHE *fn_1_76A0(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern SPRCACHE *fn_1_92DC(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern void fn_1_DD9C(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern void fn_1_DFA0(void *a);

extern void fn_1_1A8F8(void *a);

extern void fn_1_DFA4(void *a);

extern void fn_1_1A8FC(void *a);

extern void fn_1_DFD0(void *alloc, void *p);

extern void fn_1_1A954(void *alloc, void *p);

extern void *fn_1_DD90(SPRCACHE *m);

extern void *fn_1_1A1A0(SPRCACHE *m);

extern void *fn_1_DD98(void *a);

extern void *fn_1_1A1A8(void *a);

extern void fn_1_3918(void *alloc, void *p, s32 n);

extern void fn_1_7898(void *alloc, void *p, s32 n);

extern void fn_1_94E8(void *alloc, void *p, s32 n);

extern void fn_1_DFA8(void *alloc, void *p, s32 n);

extern void fn_1_17164(void *alloc, void *p, s32 n);

extern void fn_1_17190(void *alloc, void *p, s32 n);

extern void fn_1_1A92C(void *alloc, void *p, s32 n);

extern void fn_1_1A900(void *alloc, void *p, s32 n);

extern void fn_1_36A0(SPRNODE *x, SPRNODE **root);

extern void fn_1_3768(SPRNODE *x, SPRNODE **root);

extern void fn_1_3260(SPRNODE *x, SPRNODE *root);

extern void fn_1_1162C(OPHEAP *h, HEAPBLK *blk);

extern void fn_1_E684(OPHEAP *h, HEAPBLK *blk);

extern void fn_1_E6C8(OPHEAP *h, void *base, s32 size);

extern void *fn_1_E4BC(OPHEAP *h, HEAPBLK *blk, s32 size);

extern HEAPBLK *fn_1_E7A8(OPHEAP *h, s32 size);

static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

/* Frees a block and merges it with free neighbours. */
static void fn_1_11548(OPHEAP *h, void *p)
{
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;

    if (p == 0) {
        return;
    }
    blk = (HEAPBLK *)((u8 *)p - 0x20);
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        blk->prev->next = blk;
        fn_1_1162C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1162C(h, blk);
    }
}

/* Unlinks a block from the free list. */
static void fn_1_1162C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

typedef struct M727Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M727VEC;

extern M727VEC *fn_1_17358(M727VEC *v, s16 del);

typedef struct M727CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M727CAMENT;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_F520. */
typedef struct M727Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M727VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M727VEC b; /* f32[] sphere radii */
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
} M727SOLVE;

extern f32 lbl_1_rodata_3E8;

extern f32 lbl_1_rodata_448;

extern f32 lbl_1_rodata_3EC;

extern f32 lbl_1_rodata_44C;

extern f32 lbl_1_rodata_3F0;

extern f32 lbl_1_rodata_454;

extern M727VEC *fn_1_11194(M727VEC *vec, s16 del);

extern M727VEC *fn_1_12BB0(M727VEC *vec, s16 del);

struct M727LNode_s;
extern void *fn_1_1A964(struct M727LNode_s *n, s16 del);

extern M727VEC *fn_1_1EFE4(M727VEC *vec, s16 del);

extern void fn_1_1033C(M727VEC *v, u32 n, s32 *valp);

extern s32 fn_1_F5B0(M727SOLVE *s, M727LOOK *look, M727VEC *arr);

extern void fn_1_F778(M727SOLVE *s, void *b);

extern void fn_1_F918(M727SOLVE *s);

extern void fn_1_FBF0(M727SOLVE *s);

extern void fn_1_FCC4(M727SOLVE *s, void *b);

extern void fn_1_FFD4(M727SOLVE *s, M727LOOK *look);

extern void fn_1_F520(M727SOLVE *s, M727LOOK *look, void *b, M727VEC *arr);

extern void fn_1_4B94(M727VEC *v, void **pos, u32 n, void **val);

extern void fn_1_11138(M727VEC *v);

extern void fn_1_10F14(M727VEC *v, u32 n);

extern void fn_1_107EC(M727VEC *v, u32 n);

extern void fn_1_10920(M727VEC *v, Vec *pos, u32 n, Vec *val);

extern void fn_1_ED48(M727LOOK *look, Vec *d);

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */
extern f32 lbl_1_rodata_434;

extern f32 lbl_1_rodata_45C;

extern f32 lbl_1_rodata_460;

extern char lbl_1_data_518[];

extern char lbl_1_data_52D[];

extern char lbl_1_data_547[];

extern char lbl_1_data_564[];

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M727Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M727SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M727Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M727VPORT;

static f32 M727_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M727_Min2(f32 a, f32 b)
{
    return M727_Min1(a, b);
}

static f32 M727_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M727_Max2(f32 a, f32 b)
{
    return M727_Max1(a, b);
}

static f32 M727_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M727_VecDtor(Vec *x)
{
    return x;
}

/* ---- Camera pose / camera motion wrappers ---- */
/* Camera pose: position and orientation quaternion. */
typedef struct M727Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M727POSE;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M727Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M727VEC motions;
} M727CHAR;

extern f32 lbl_1_rodata_4A4;

extern void fn_1_1DB38(M727MODELREC *obj, f32 v, u8 n);

extern f32 fn_1_1D9B0(M727MODELREC *obj);

extern M727MODELREC *fn_1_1C71C(M727MODELREC *c, s32 id, s32 arg);
void fn_1_EC8C(M727LOOK *look, Mtx m);

/* Pose of a look. */
static void fn_1_13E44(M727LOOK *look, M727POSE *pose)
{
    Mtx m;

    fn_1_EC8C(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

static void M727_BlendLook(M727LOOK *out, M727POSE *a, M727POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_4A4 - t);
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

typedef struct M727Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M727PTMF;

/* Real member function pointer view of a delegate, for calls from C++ regions (emit __ptmf_scall). */
#pragma cplusplus on
struct M727Cls;
typedef void (M727Cls::*M727PMF)(void);
#pragma cplusplus reset

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M727Bound_s {
    /* 0x0 */ M727PTMF mfn;
    /* 0xC */ void *obj;
} M727BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M727Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M727BOUND bound;
} M727FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M727MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M727MOTENT;

typedef struct M727KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M727KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M727LookEx_s {
    /* 0x00 */ M727LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M727LOOKEX;

static M727MOTENT *M727_MotDtor(M727MOTENT *x)
{
    return x;
}

extern f32 lbl_1_rodata_4F0;

extern f32 lbl_1_rodata_568;

extern char lbl_1_data_1164[];

extern char lbl_1_data_1360[];

extern char lbl_1_data_1181[];

extern char lbl_1_data_137D[];

extern void *lbl_1_bss_C0;

extern s16 fn_1_1236C(struct M727Char_s *c, u32 key);

typedef struct M720MotVec_s M720MOTVEC;

typedef struct M720ModelRec_s M720MODELREC;

typedef struct M720MotEnt_s {
    /* 0x0 */ s32 key; /* motion data number */
    /* 0x4 */ s16 mot; /* Hu3D motion id */
    /* 0x6 */ s16 pad6;
} M720MOTENT;

struct M720MotVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M720MOTENT *data;
};

struct M720ModelRec_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ M720MOTVEC mots;
};

struct M727Model2_s;
s16 fn_1_1E830(struct M727Model2_s *c, u32 volatile key);

typedef struct M737Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M737VEC;

struct M737Vec_s;

typedef struct M737MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M737MOTENT;

void fn_1_12578(M737VEC *v, M737MOTENT *volatile pos, u32 n, M737MOTENT *val);

void fn_1_1E9AC(M737VEC *v, M737MOTENT *volatile pos, u32 n, M737MOTENT *val);

extern void fn_1_12500(M727MOTENT *first, M727MOTENT *last, M727KILLFN *fn);

extern void fn_1_12C3C(M727VEC *v);

extern void fn_1_173E4(M727VEC *v);

extern void fn_1_1F070(M727VEC *v);

/* Listener set node (std::set<M727FUNCTOR *>, 0x10 bytes). */
typedef struct M727FnNode_s {
    /* 0x0 */ struct M727FnNode_s *left;
    /* 0x4 */ struct M727FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M727FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M727FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M727EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M727EvNode_s {
    /* 0x0 */ struct M727EvNode_s *left;
    /* 0x4 */ struct M727EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M727EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M727EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M727EVMSG;

/* A queued event: due time follows the message. */
typedef struct M727QEnt_s {
    /* 0x0 */ M727EVMSG msg;
    /* 0xC */ f32 time;
} M727QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_C0). */
typedef struct M727EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M727VEC queue; /* heap of M727QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M727EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M727Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M727CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M727FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M727EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

extern void *lbl_1_bss_C;

extern void *lbl_1_data_11D8;

extern char lbl_1_data_11A0[];

extern u8 lbl_1_data_11E8;

extern f32 fn_1_1280(f32 x);

extern EVPAIR *fn_1_16FC0(EVPAIR *out, s32 key, FNSET *set);

extern void fn_1_17D48(M727VEC *q, M727QENT *ent);

extern void fn_1_17CC4(M727VEC *q);

extern void *fn_1_14D18(void *p);

extern void *fn_1_14D20(void *p);

extern void fn_1_171B8(void *alloc, void *elem);

extern void fn_1_171E4(void *alloc, void *dst, void *src);

extern FNNODE *fn_1_15918(FNSET *dst, FNNODE *src);

extern void fn_1_160A4(FNSET *s, FNNODE **it);

void fn_1_15564(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern FNSET *fn_1_15460(FNSET *dst, FNSET *src);

void fn_1_2C04(SPRCACHE *m, SPRNODE *n);

void fn_1_7234(SPRCACHE *m, SPRNODE *n);

void fn_1_8E70(SPRCACHE *m, SPRNODE *n);

void fn_1_14EC4(SPRCACHE *m, SPRNODE *n);

extern void fn_1_14498(void *itp);

SPRNODE *fn_1_1438C(SPRNODE **out, SPRCACHE *m, s32 *key);

extern FNNODE **fn_1_155A4(FNNODE **out, FNSET *s, M727FUNCTOR **key);

extern EVINS *fn_1_14D30(EVINS *out, EVMAP *m, EVPAIR *pair);

extern EVNODE *fn_1_1568C(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);

extern FNNODE *fn_1_157CC(FNSET *s, FNNODE *parent, u8 left, u8 upd, M727FUNCTOR **key);

extern FNINS *fn_1_15324(FNINS *out, FNSET *s, M727FUNCTOR **key);

extern s32 fn_1_13864(M727FUNCTOR *f, void *arg);

extern void fn_1_1369C(M727EVHUB *hub, M727EVMSG *msg);

extern u8 fn_1_142F0(FNSET *s, M727FUNCTOR **key);

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

static u8 FnLessR(u8 *self, M727FUNCTOR **a, M727FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

extern void fn_1_13090(EVMAP *m, s32 key, M727FUNCTOR *f);

extern u8 lbl_1_data_11F8;

extern u8 lbl_1_data_11F9;

extern char lbl_1_data_1211[];

extern char lbl_1_data_122B[];

extern void fn_1_19E7C(M727VEC *v);

extern void fn_1_16008(u32 *p, u8 red);

void fn_1_16034(u32 *p, u8 red);

extern u8 fn_1_16060(FNNODE *n);

extern void fn_1_16090(u32 *p, u32 v);

extern void fn_1_161E0(FNNODE *z, FNNODE *root);

extern void *fn_1_172F4(void *alloc, u32 n, void *hint);

extern void fn_1_172C0(void *alloc, s32 *dst, s32 *src);

extern EVPAIR *fn_1_17238(EVPAIR *dst, EVPAIR *src);

extern FNSET *fn_1_17284(FNSET *dst, FNSET *src);

extern void *fn_1_18380(s32 size, void *p);

extern void fn_1_18388(char *msg);

/* Delayed event queue: vector<M727QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M727PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M727QENT *data;
    /* 0xC */ u8 cmp;
} M727PQ;

extern char lbl_1_data_11FC[];

extern char lbl_1_data_1246[];

extern void fn_1_18294(M727QENT *first, s32 len, s32 hole, M727QENT *val, u8 *cmp);

extern void fn_1_175C0(M727VEC *q, M727QENT *pos, u32 n, M727QENT *val);

extern void fn_1_17440(M727VEC *q, M727QENT *first, M727QENT *last, u8 *a);

extern void fn_1_17EC0(M727QENT *first, M727QENT *last, u8 *cmp);

extern void fn_1_17FE8(M727QENT *first, M727QENT *last, u8 *cmp);

extern void fn_1_1810C(M727QENT *first, M727QENT *last, u8 *cmp);

static M727QENT *M727_QEntDtor(M727QENT *x)
{
    return x;
}

static void fn_1_19E7C(M727VEC *vp)
{
#define v ((M727VEC *)vp)
    M727QENT *it;
    M727QENT *begin;
    M727QENT *dd;
    M727QENT **pd;

    pd = (M727QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M727_QEntDtor(it);
    }
    v->count = 0;
#undef v
}

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M727QENT *a, M727QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M727LNode_s {
    /* 0x0 */ struct M727LNode_s *next;
    /* 0x4 */ struct M727LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_183C4): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M727Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M727OBJ;

typedef struct M727RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M727RegNode_s {
    /* 0x0 */ struct M727RegNode_s *left;
    /* 0x4 */ struct M727RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M727RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M727Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M727REG;

typedef struct M727RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

/* Map iterator as a one-word struct (copied by value). */
typedef struct M727RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

extern M727REG *lbl_1_bss_7C;

extern u8 lbl_1_data_1268[];

extern u8 lbl_1_data_12E0[];

extern M727DELEGATE lbl_1_data_1278;

extern void fn_1_1D4FC(LNODE *node);

extern void fn_1_1A958(LNODE *node);

extern void *fn_1_1D508(LNODE *node, s16 del);

extern void fn_1_1D5C0(LNODE *obj, LNODE *head);

extern void fn_1_1AA1C(LNODE *obj, LNODE *head);

extern void fn_1_1D240(LNODE *head, void (*fn)(void *obj));

extern void fn_1_1A300(REGMAP *m, u8 *a, u8 *b);

extern REGINS *fn_1_1A1AC(REGINS *out, REGMAP *m, REGPAIR *pair);

extern void fn_1_1A610(REGMAP *m, REGNODE **it);

extern void fn_1_192BC(REGNODE **out, REGMAP *m, s32 *key);

extern void fn_1_19634(REGNODE **out, REGMAP *m, s32 *key);

void fn_1_19740(SPRCACHE *m, SPRNODE *n);

SPRPAIR *fn_1_193C8(SPRCACHE *m, s32 *key);

extern u8 fn_1_194F0(REGMAP *m, s32 *key);

extern s32 fn_1_18F1C(s32 key);

extern void fn_1_18930(void *obj);

extern void fn_1_18964(M727REG *reg, REGPAIR *pair);

extern void fn_1_18848(M727REG *reg, M727OBJ *obj);

extern void fn_1_19D00(REGMAP *m, u8 *cmp, u8 *cmp2);

REGINS *fn_1_19BAC(REGINS *out, REGMAP *m, REGPAIR *pair);

static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* std::less<s32> on key pointers. */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* map::erase(iterator): unlinks *it (rebalance via fn_1_161E0), moves begin() when it was the first node, frees the node, size--. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A610 {
extern "C" void fn_1_161E0(__node_base *removed, __node_base *root);
extern "C" void fn_1_1A610(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_161E0(victim, self->root());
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

extern u8 lbl_1_data_1284;

extern u8 lbl_1_data_1285;

/* map::insert(pair): *out = {node, ok}. Inserts a new node (fn_1_1A4A8) when the key is absent, else returns the existing one. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A1AC {
extern "C" const bool lbl_1_data_1284;
extern "C" const bool lbl_1_data_1285;
extern "C" __int_map::node *fn_1_1A4A8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1A1AC(__int_map *self, const __int_pair &value)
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
        p = fn_1_1A4A8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1284);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1285);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

/* Map ctor: empty tree, key compare flag from *cmp, begin() is the header node. */
void fn_1_19D00(REGMAP *m, u8 *cmp, u8 *cmp2)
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

extern u8 lbl_1_data_78;

extern char lbl_1_data_50[];

extern u8 lbl_1_data_6C;

/* 12-byte block copied from lbl_1_data_6C (layout not established). */
typedef struct M727Triple_s {
    /* 0x0 */ s32 a;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 c;
} M727TRIPLE;

/* Camera-side object ctor: sets the global back link, vtable (+8), the look holders at +0x1C / +0x40
 * (raw offsets, the struct is not established), copies the block to +0x10, creates the camera. */
#pragma push
#pragma dont_inline on /* only caller is fn_1_13C, by bl */
void *fn_1_131C(M727OBJ *self)
{
    void *p;

    fn_1_183C4(self, 0x8000);
    p = (u8 *)self + 0x10;
    if (p != 0) {
        p = (u8 *)p - 0x10;
    }
    lbl_1_bss_74 = (s32)p;
    self->vtbl = (void **)&lbl_1_data_78;
    fn_1_12CA0((u8 *)self + 0x40);
    fn_1_11238((struct M727Look_s *)((u8 *)self + 0x40), (struct M727Pose_s *)lbl_1_data_50);
    fn_1_11238((struct M727Look_s *)((u8 *)self + 0x1C), (struct M727Pose_s *)lbl_1_data_50);
    Hu3DCameraCreate(1);
    {
        M727TRIPLE tmp = *(M727TRIPLE *)&lbl_1_data_6C;

        *(M727TRIPLE *)((u8 *)self + 0x10) = tmp;
    }
    return self;
}
#pragma pop

/* Map ctor (second registry map): same shape as fn_1_19D00. */
void fn_1_1A300(REGMAP *m, u8 *cmp, u8 *cmp2)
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

extern u8 lbl_1_data_11FA;

extern u8 lbl_1_data_11FB;

static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

/* std::less<s32> on key pointers (event map). */
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

/* Event map insert(pair): same walk as fn_1_1A1AC over the event map; *out = {node, ok}. */
#pragma cplusplus on
namespace std {
namespace __fn_1_14D30 {
extern "C" const bool lbl_1_data_11FA;
extern "C" const bool lbl_1_data_11FB;
extern "C" __int_map::node *fn_1_1568C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_14D30(__int_map *self, const __int_pair &value)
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
        p = fn_1_1568C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11FA);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11FB);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* std::map lower_bound: *out = the first node with key >= *key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_19634 {
extern "C" __iterator fn_1_19634(__int_map *self, const s32 &key)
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

void fn_1_1C574(M727MODELREC *thisP, s32 dataNum);

extern void fn_1_1CF1C(M727MODELREC *thisP, void *p);

extern void **fn_1_1E040(M727VEC *v, void **it);

extern u8 lbl_1_bss_F0;

extern u8 lbl_1_bss_F1;

extern void fn_1_1D56C(LNODE *n);

extern void fn_1_1A9C8(LNODE *n);

extern void fn_1_1D5F0(LNODE *thisP, LNODE *other);

extern void fn_1_1AA4C(LNODE *thisP, LNODE *other);

/* ---- intrusive circular list (LNODE) ---- */
/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
static void fn_1_1D240(LNODE *list, void (*fn)(void *obj))
{
    if (LnEmpty(list) == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1D4FC(t);
        fn_1_1D5F0(list, &tmp);
        while (LnEmpty(&tmp) == 0) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1D56C(n);
            fn_1_1D5C0(n, list);
            fn(n);
        }
        fn_1_1D508(&tmp, 0);
    }
}

/* Same walk as fn_1_1D240 with the list helpers at 1A958 / 1AA4C / 1A9C8 / 1AA1C; fn(node) per node. */
void fn_1_1A7A8(LNODE *list, void (*fn)(void *obj))
{
    u8 e1;
    u8 e2;

    e1 = 0;     if ((list)->next == (list) && (list)->next == (list)->prev) {         e1 = 1;     }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1A958((LNODE *)((void **)t));
        fn_1_1AA4C(list, &tmp);
        goto check;
        do {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1A9C8(n);
            fn_1_1AA1C(n, list);
            fn(n);
        check:
            e2 = 0;     if ((&tmp)->next == (&tmp) && (&tmp)->next == (&tmp)->prev) {         e2 = 1;     }
        } while (e2 == 0);
        fn_1_1A964((struct M727LNode_s *)(&tmp), 0);
    }
}

static void fn_1_1D4FC(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
static void *fn_1_1D508(LNODE *n, s16 del)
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

/* Unlink and self-link. */
static void fn_1_1D56C(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n before pos. */
static void fn_1_1D5C0(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
static void fn_1_1D5F0(LNODE *thisP, LNODE *other)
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

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M727Lsn_s {
    struct M727Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

extern LSN *fn_1_1AB8C(LSNCMP cmp, LSN *head);

LSN *fn_1_1B288(LSNCMP cmp, LSN *a, LSN *b);

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
static void fn_1_1EA14(M727MODELREC *thisP)
{
    if (lbl_1_bss_F0 != 0) {
        fn_1_1C9DC(thisP, 0x4000);
    }
    if (lbl_1_bss_F1 != 0) {
        fn_1_1C9DC(thisP, 0x40000040);
        fn_1_1C9DC(thisP, 0x40000001);
    }
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
static s32 fn_1_1ECAC(s32 n)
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

/* Same list minus every name in `names`. */
void fn_1_1D2B8(M727MODELREC *thisP, M727VEC *out, M727VEC *names);

/* Mersenne twister state: 624 words and the index. */
typedef struct M727MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M727MT;

extern u32 lbl_1_rodata_1008[2];
extern u32 lbl_1_rodata_758[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */

static u32 fn_1_20904(M727MT *r)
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

typedef struct M727CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M727CHAR ch;
} M727CHROBJ;

/* std::vector<s16> layout. */
typedef struct M727S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M727S16VEC;

extern M727MT lbl_1_bss_F8;

extern u8 lbl_1_data_1398;

/* rumble enabled */
extern u16 lbl_1_data_139A;

/* s16 vector fill value (0) */
extern char lbl_1_data_139C[];

extern char lbl_1_data_13B1[];

extern char lbl_1_data_13CB[];

extern u32 lbl_1_rodata_790[4];

void fn_1_2018C(M727CHROBJ *o, s32 slot);

void fn_1_21124(M727S16VEC *v, u32 n, u16 *valp);

void fn_1_21220(M727S16VEC *v, u16 *pos, u32 n, u16 *val);

#define CHROBJ ((M727CHROBJ *)p)

static s32 M727_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M727_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M727_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

static u16 *S16V_Begin(M727S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

extern s32 lbl_1_bss_98;

extern s8 lbl_1_bss_9C;

extern void *lbl_1_bss_B0;

extern struct M727BitNode_s *lbl_1_bss_B8;

void *fn_1_11850(void *thisP, s16 del);

void fn_1_11A44(void *a0);

/* 0xDB20 size 0x68: destructor */
void fn_1_985C(s32 *out);

void fn_1_E14C(void);

struct M727BitNode_s *fn_1_115BC(struct M727BitNode_s *n, s32 v);

struct M727BitNode_s *fn_1_11634(struct M727BitNode_s *n, struct M727BitNode_s *o);

struct M727BitNode_s *fn_1_11678(struct M727BitNode_s *n, Vec *p, s32 v);

struct M727BitNode_s *fn_1_1170C(struct M727BitNode_s *n, Vec *p, s32 v);

void fn_1_117A8(struct M727BitNode_s *n, struct M727BitNode_s *o);

void fn_1_11810(struct M727BitNode_s *n, struct M727BitNode_s *o);

/* 0x170B4 size 0x54: destructor */
void fn_1_11964(struct M727IntVec_s *vec, s32 value);

void fn_1_11A24(struct M727BitNode_s *n);

void fn_1_20834_UNMAPPED(struct M727LNode_s *thisP, u8 (*cmp)(struct M727Lsn_s *, struct M727Lsn_s *));

struct M727Lsn_s *fn_1_208EC(u8 (*cmp)(struct M727Lsn_s *, struct M727Lsn_s *), struct M727Lsn_s *head);

struct M727Lsn_s *fn_1_20F94_UNMAPPED(struct M727Lsn_s *a);

struct M727Lsn_s *fn_1_20FE8(u8 (*volatile cmp)(struct M727Lsn_s *, struct M727Lsn_s *), struct M727Lsn_s *a, struct M727Lsn_s *b);

typedef struct M727Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M727RAMP;

/* Timer wrapper owned by the game (thin box around the MgTimer, see timer.c). */
typedef struct M727GameTimer_s {
    /* 0x0 */ MGTIMER *timer;
} M727GAMETIMER;

/* Derived game object (size 0x3A8): shell at +0, thread at +0x30 and a listener sub-object at +0x368. */
typedef struct M727Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *listener;
    /* 0x36C */ M727RAMP ramp36C;
    /* 0x380 */ M727RAMP ramp380;
    /* 0x394 */ u8 unk394[8];
    /* 0x39C */ void *world;
    /* 0x3A0 */ M727GAMETIMER timer;
    /* 0x3A4 */ u8 pad3A4[4];
} M727GAME; /* size 0x3A8 */

/* Node of the bit-flag object list (bss_178): 30 bit value at +0x10, flag at +0x14, next at +0x18. */
typedef struct M727BitNode_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ struct M727BitNode_s *next;
} M727BITNODE;

typedef struct M727Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M727CMP;

void fn_1_9918(s32 *first, s32 *last);

void fn_1_9B7C(s32 *a, s32 *b, s32 *c);

s32 *fn_1_9C6C(s32 *first, s32 *last, M727CMP *cmp);

s32 *fn_1_9F98(s32 *first, s32 *last, M727CMP *cmp);

void fn_1_A380(s32 *first, s32 *last);

static u8 M727_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M727_Lt1(M727CMP *c, s32 *a)
{
    return M727_Lt0(a, c->piv);
}

static u8 M727_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M727_Gt1(M727CMP *c, s32 *a)
{
    return M727_Gt0(c->piv, a);
}

extern f32 lbl_1_rodata_4A8;

/* Shell vtable slot 3 (setup): seeds the RNG, builds the camera, world and objects. */
void fn_1_FC0();

void fn_1_1B4C8();

typedef struct M727CleanNode_s {
    /* 0x0 */ struct M727CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M727CLEANNODE;

/* Splits the chain in half: returns the second half and terminates the first. */
static LSN *fn_1_20F94_UNMAPPED(LSN *a)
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

/* Merge sort of a next chain. */
static LSN *fn_1_208EC(LSNCMP cmp, LSN *volatile head)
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
    second = fn_1_20F94_UNMAPPED(a);
    a = fn_1_208EC(cmp, a);
    second = fn_1_208EC(cmp, second);
    return fn_1_20FE8(cmp, a, second);
}

/* Merges two sorted chains. */
static LSN *fn_1_20FE8(LSNCMP volatile cmp, LSN *a, LSN *b)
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

extern f64 lbl_1_rodata_6E8;

/* 32768 / pi */
extern f64 lbl_1_rodata_6F0;

/* pi / 32768 */
/* Radians to 16 bit angle units. */
static s32 M727_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_6E8 * a);
}

/* Wrapped difference of two 16 bit angles. */
static s32 M727_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}

/* 16 bit angle units back to radians. */
static f32 M727_FixToAng(s32 w)
{
    return lbl_1_rodata_6F0 * w;
}

/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
static f32 fn_1_360C(f64 a, f64 b)
{
    s32 ia = M727_AngToFix(a);
    s32 ib = M727_AngToFix(b);
    s32 d = M727_FixDiff(ia, ib);

    return M727_FixToAng(d);
}

extern void fn_1_5680(void *p, s32 v);

typedef struct M727Model_s {
    /* 0x0 */ s16 id;
} M727MODEL;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M727VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M727VECV;

struct M727Model2_s;

extern void *fn_1_1E260(struct M727Model2_s *p, s16 del);

extern struct M727Model2_s *fn_1_1E0D0(struct M727Model2_s *m, u32 id);

extern void fn_1_1E2EC(struct M727Model2_s *m, u32 id);

void fn_1_1E540(M720MODELREC *c, s32 key, f32 a, f32 b, s32 flags);

typedef struct M730ModelRec_s {
    /* 0x00 */ s16 model;
} M730MODELREC;

typedef struct M730Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M730VEC;

typedef struct M730Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M730VEC motions;
} M730CHAR;

struct M730Vec_s;

typedef struct M730Model_s {
    /* 0x0 */ s16 id;
} M730MODEL;

typedef struct M730VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M730VECV;

struct M730Model2_s;

typedef struct M730Model2_s {
    /* 0x00 */ M730MODEL m;
    /* 0x04 */ M730VECV motions;
    /* 0x10 */ f32 unk10;
} M730MODEL2;

void fn_1_1E44C(M730CHAR *c, u32 key, u32 attr);

typedef struct M727Model2_s {
    /* 0x00 */ M727MODEL m;
    /* 0x04 */ M727VECV motions;
    /* 0x10 */ f32 unk10;
} M727MODEL2;

extern void fn_1_5620(void *p);

extern f32 lbl_1_rodata_718;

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

void fn_1_1BCA0(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

static u8 ShellIdle(GAMESHELL *shell)
{
    u32 r = shell->mode <= 0;

    return r;
}
s32 GameShell_MesDone(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    s32 done = 0;

    if (!GMesStatGet(-1)) {
        if (ShellIdle(shell)) {
            done = 1;
        }
    }
    return done;
}

void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_E4;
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

#define GAME_FLAG_BATTLE_MG 0x10010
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

void fn_1_1C0BC(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

void GameShell_InitTimes(void)
{
    ShellTimeA = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    ShellTimeC = (s32)SecToFramesF(3.5);
}

void fn_1_1C178(void)
{
    lbl_1_bss_E0 = SecToFrames(2);
    lbl_1_bss_E4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_E8 = (s32)SecToFramesF(3.5);
}

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    M727GAME *game = OpNew(sizeof(M727GAME));
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_678(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

#pragma dont_inline off
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_A4E8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M727SNDVIEW *view)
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
s32 fn_1_A63C(f32 dist)
{
    M727RANGE *r = &lbl_1_data_4A8;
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
s16 fn_1_A730(f32 *x, s32 *range)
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

#pragma push
#pragma dont_inline on
void fn_1_A820(s32 seId)
{
    HuAudFXPlay(seId);
}

void fn_1_A848(s32 seNo)
{
    HuAudFXStop(seNo);
}
#pragma pop

/* Sets the distance range table (data_710). */
void fn_1_A870(s32 lo, s32 hi, f32 far, f32 near)
{
    M727RANGE *r = &lbl_1_data_4A8;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_A8A0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M727SNDVIEW *v;
    s32 i;

    v = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_A900(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_C0D0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_C0D0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_C0D0(1, 0x30, 0x40, 0.59999996f);
        fn_1_C0D0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_C0D0(5, 0x30, 0x40, 1.2f);
        fn_1_C0D0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_C0D0(1, 0x30, 0x38, 0.29999998f);
        fn_1_C0D0(2, 0x38, 0x40, 0.29999998f);
        fn_1_C0D0(4, 0x40, 0x48, 0.29999998f);
        fn_1_C0D0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_AD28(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_BC50(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_BE6C(PSVECMag(&d));
}

s16 fn_1_AEAC(u16 mask, Vec *pos)
{
    M727SNDVIEW *view = fn_1_BCB4(mask);
    Vec out;

    M727_Proj(pos, &out, fn_1_BC50(mask), view);
    return fn_1_BF60(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_B144(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M727SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_BCB4(mask);
    dist = M727_Proj(pos, &out, fn_1_BC50(mask), view);
    *vol = (s16)fn_1_BE6C(dist);
    *pan = fn_1_BF60(&out.x, (s32 *)view);
}

void fn_1_B524(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_AEAC(mask, pos));
}

void fn_1_C574(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_AEAC(mask, pos));
}

void fn_1_B7E4(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_AEAC(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_BAAC {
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
extern "C" CameraSoundParam lbl_1_data_3E8[16];
extern "C" SoundVolumeCurve lbl_1_data_4A8;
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
    CameraSoundParam *param = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_3E8;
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
    SoundVolumeCurve *param = &lbl_1_data_4A8;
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
extern "C" void fn_1_BAAC(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_BEA4 {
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
extern "C" CameraSoundParam lbl_1_data_3E8[16];
extern "C" SoundVolumeCurve lbl_1_data_4A8;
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
    CameraSoundParam *param = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_3E8;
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
    SoundVolumeCurve *param = &lbl_1_data_4A8;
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
extern "C" void fn_1_BEA4(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_C2A4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_AEAC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

s32 fn_1_C834(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_BC50(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_BE6C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_C9D4(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_BC50(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_BE6C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_CB6C {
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
extern "C" CameraSoundParam lbl_1_data_3E8[16];
extern "C" SoundVolumeCurve lbl_1_data_4A8;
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
    CameraSoundParam *param = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_3E8;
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
    SoundVolumeCurve *param = &lbl_1_data_4A8;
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
extern "C" void fn_1_CB6C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_CFB8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

void fn_1_CFF0(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp[2];

    m = lbl_1_bss_A0;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_A0 = self;
            base = self;
            fn_1_DD9C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

void fn_1_D250(void)
{
    u8 cmp[2];
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;

    m = lbl_1_bss_A0;
    if (m == 0) {
        n = OpNew(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_A0 = self;
            base = self;
            fn_1_DD9C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_2890(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2C04(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* 0x6230 size 0x84: SprCache destructor (frees the tree, then the map when del > 0). */
#pragma dont_inline off
SPRCACHE *fn_1_6230(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_7234(m, *q);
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

extern u8 lbl_1_data_308[];

/* M727ENT state machine dtor (vtbl data_308). Type not yet defined: raw offsets (vtbl +0x8, map +0x28, root +0x2c). */
#pragma dont_inline on
void *fn_1_62B4(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)((u8 *)thisP + 0x8) = lbl_1_data_308;
        if ((u8 *)thisP + 0x20 != 0) {
            if ((u8 *)thisP + 0x28 != 0) {
                if ((u8 *)thisP + 0x28 != 0) {
                    void **p1 = (void **)((u8 *)thisP + 0x2c);
                    void **p = p1;

                    if (*p != 0) {
                        void **q1 = (void **)((u8 *)thisP + 0x2c);
                        void **q = q1;

                        fn_1_7234((SPRCACHE *)((u8 *)thisP + 0x28), (SPRNODE *)*q);
                    }
                }
            }
        }
        fn_1_184A0(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off

#pragma dont_inline on
#pragma dont_inline off
SPRCACHE *fn_1_8AFC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_8E70(m, *q);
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

#pragma dont_inline on
#pragma dont_inline off
SPRCACHE *fn_1_D070(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_D930(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
#pragma dont_inline on
SPRCACHE *fn_1_12F40(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **t0 = &m->root;
            SPRNODE **p = t0;

            if (*p != 0) {
                SPRNODE **t1 = &m->root;
                SPRNODE **q = t1;

                fn_1_14550((struct M727EvMap_s *)m, (struct M727EvNode_s *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
SPRCACHE *fn_1_18598(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **t0 = &m->root;
            SPRNODE **p = t0;

            if (*p != 0) {
                SPRNODE **t1 = &m->root;
                SPRNODE **q = t1;

                fn_1_19D40(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline off

#pragma dont_inline on
SPRCACHE *fn_1_191BC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **t0 = &m->root;
            SPRNODE **p = t0;

            if (*p != 0) {
                SPRNODE **t1 = &m->root;
                SPRNODE **q = t1;

                fn_1_19740(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* 0xD0F4 size 0x9C: frees the global sprite cache (tree, then the global, then the map). */
#pragma dont_inline off
void fn_1_D0F4(void)
{
    SPRCACHE *t = lbl_1_bss_A0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_D930(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_A0 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on
#pragma dont_inline off

/* 0xDF44 size 0x5C: clears the global sprite cache and deletes the map when del > 0. */
#pragma dont_inline on
SPRCACHE *fn_1_DF44(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_A0 = 0;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline off

void fn_1_D2D0(void);

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_D190(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_A0;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    (SPRNODE *)fn_1_D824(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_D6FC((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

typedef struct M783TIter_s {
    SPRNODE *n;
} M727TIT;

void fn_1_D36C(s32 *ids, s32 volatile count) /* MATCH HACK */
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
        a = lbl_1_bss_A0;
        b = a;
        m = b;
        m2 = m;
        fn_1_D824(&it.n, m2, &k);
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
            vp = &fn_1_D6FC(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

#pragma push
#pragma dont_inline on /* every caller has a bl */
ANIMDATA *fn_1_D45C(s32 id)
{
    M727TIT end;
    M727TIT it;
    M727TIT cur;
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
        SPRCACHE *a = lbl_1_bss_A0;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_D824((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_D6FC((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma pop

#pragma cplusplus on
namespace std {
namespace __fn_1_D538 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_D824(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_D6FC(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_D824(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_D6FC(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_A0;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_A0;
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
extern "C" void fn_1_D538(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

SPRCACHE *fn_1_2914(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2C04(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
#pragma dont_inline off
SPRCACHE *fn_1_6F44(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_7234(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
#pragma dont_inline off

typedef struct M727Heading_s {
    Vec pos;
    Vec dir;
    Vec targetDir;
    f32 angle;
    f32 targetAngle;
} M727HEADING;

/* Same tree with a 0x28 byte value (nodes are 0x38 bytes): the entity state tables. */
typedef struct SprBVal_s {
    /* 0x00 */ u32 w[10];
} SPRBVAL;

typedef struct SprBPair_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ SPRBVAL val;
} SPRBPAIR;

typedef struct SprBNode_s SPRBNODE;
struct SprBNode_s {
    /* 0x00 */ SPRBNODE *left;
    /* 0x04 */ SPRBNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRBPAIR pair;
};

typedef struct SprBMap_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRBNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRBNODE *begin;
} SPRBMAP;

SPRBNODE *fn_1_30B0(SPRBMAP *m, SPRBNODE *parent, u8 left, u8 upd, SPRBPAIR *pair);
SPRBPAIR *fn_1_2990(SPRBMAP *m, s32 *key);
SPRBNODE *fn_1_76E0(SPRBMAP *m, SPRBNODE *parent, u8 left, u8 upd, SPRBPAIR *pair);
SPRBPAIR *fn_1_6FC0(SPRBMAP *m, s32 *key);
SPRBNODE *fn_1_931C(SPRBMAP *m, SPRBNODE *parent, u8 left, u8 upd, SPRBPAIR *pair);
SPRBPAIR *fn_1_8BFC(SPRBMAP *m, s32 *key);

/* State machine entity (M727ENT family, job r1p4). */
typedef struct M727Ent_s {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ u8 flag10;
    /* 0x11 */ u8 pad11[0x14 - 0x11];
    /* 0x14 */ s32 phase;
    /* 0x18 */ f32 limit18;
    /* 0x1C */ f32 limit1C;
    /* 0x20 */ void *owner;
    /* 0x24 */ s32 state;
    /* 0x28 */ u8 stateMap[0xC]; /* std::map<s32, M727PTMF> */
    /* 0x34 */ u8 pad34[0x38 - 0x34];
    /* 0x38 */ M727HEADING heading;
    /* 0x64 */ M727CHROBJ *model;
} M727ENT;

/* One state of an entity state table: name and the update / enter / exit delegates (the map's 0x28 byte value). */
typedef struct M727FsmState_s {
    /* 0x00 */ char *name;
    /* 0x04 */ M727DELEGATE update;
    /* 0x10 */ M727DELEGATE enter;
    /* 0x1C */ M727DELEGATE exit;
} M727FSMSTATE;

extern M727FSMSTATE lbl_1_rodata_1C4;
extern u32 lbl_1_rodata_1A8[];
extern f32 lbl_1_rodata_1EC;
M727HEADING *fn_1_78C4(M727HEADING *h);
void fn_1_7AC8(M727HEADING *h, Vec *target, u8 snap);
void fn_1_1D434(M727MODELREC *thisP);
void fn_1_11F1C(M727CHAR *c, u32 key, u32 attr);
extern char lbl_1_data_2E8[];
extern char lbl_1_data_2ED[];
extern char lbl_1_data_2F2[];
extern char lbl_1_data_2F7[];
extern char lbl_1_data_2FE[];
extern char lbl_1_data_302[];
extern M727DELEGATE lbl_1_data_210, lbl_1_data_21C, lbl_1_data_228;
extern M727DELEGATE lbl_1_data_234, lbl_1_data_240, lbl_1_data_24C;
extern M727DELEGATE lbl_1_data_258, lbl_1_data_264, lbl_1_data_270;
extern M727DELEGATE lbl_1_data_27C, lbl_1_data_288, lbl_1_data_294;
extern M727DELEGATE lbl_1_data_2A0, lbl_1_data_2AC, lbl_1_data_2B8;
extern M727DELEGATE lbl_1_data_2C4, lbl_1_data_2D0, lbl_1_data_2DC;

#pragma dont_inline off
#pragma optimization_level 0
/* map[id] = {name, update, enter, exit}. */
/* map[key] of the entity state table. */
static inline M727FSMSTATE *M727EntMap_At(M727ENT *self, s32 *key)
{
    return (M727FSMSTATE *)&fn_1_6FC0((SPRBMAP *)&self->stateMap, key)->val;
}

static void M727Ent_AddState(M727ENT *thisP, s32 id, char *nm, M727DELEGATE dUpd, M727DELEGATE dEnter, M727DELEGATE dExit)
{
    s32 key = id;
    M727FSMSTATE st = lbl_1_rodata_1C4;
    M727FSMSTATE *dst;

    st.name = nm;
    st.update = dUpd;
    st.enter = dEnter;
    st.exit = dExit;
    dst = M727EntMap_At(thisP, &key);
    dst->name = st.name;
    dst->update = st.update;
    dst->enter = st.enter;
    dst->exit = st.exit;
}

/* Iterator of the state table (a node pointer). */
typedef struct M727SmIt_s {
    /* 0x00 */ SPRNODE *node;
} M727SMIT;

/* Map element of the state table: key = state id. */
typedef struct M727FsmPair_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ M727FSMSTATE val;
} M727FSMPAIR;

static inline M727FSMPAIR *M727SmIt_Deref(M727SMIT *it)
{
    return (M727FSMPAIR *)&it->node->pair;
}

/* Leaves the current state (exit delegate), enters `id` (enter delegate). */
#pragma cplusplus on
static inline void M727Ent_Switch(M727ENT *self, s32 id)
{
    s32 next;
    M727SMIT it;
    M727SMIT found;

    next = id;
    fn_1_7128(&found.node, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        M727DELEGATE d;

        d = M727EntMap_At(self, &self->state)->exit;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        M727DELEGATE d2;

        d2 = M727SmIt_Deref(&it)->val.enter;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* 0x56E4: entity constructor: base object, state table, heading at the matrix position facing along its z axis,
   idle motion, the six states, then enters state 0. */
#pragma cplusplus on
extern "C" M727ENT *fn_1_56E4(M727ENT *self, M727CHROBJ *model, Mtx mtx)
{
    u8 flagB;
    u8 flagA;
    void **p;
    SPRCACHE *mp;
    Vec pos;
    Vec dir;

    fn_1_183C4(self, 0);
    *(void **)((u8 *)self + 8) = lbl_1_data_308;
    p = &self->owner;
    p[0] = self;
    ((s32 *)p)[1] = -1;
    mp = (SPRCACHE *)(p + 2);
    fn_1_76A0(mp, &flagA, &flagB);
    fn_1_78C4(&self->heading);
    self->model = model;
    fn_1_1D434((M727MODELREC *)&model->ch);
    fn_1_11E64((M702CHAR *)&model->ch, lbl_1_rodata_1A8, 7);
    fn_1_11F1C(&model->ch, 0xB00000, 0x40000001);
    pos.x = mtx[0][3];
    pos.y = mtx[1][3];
    pos.z = mtx[2][3];
    dir.x = mtx[0][2];
    dir.y = mtx[1][2];
    dir.z = mtx[2][2];
    PSVECAdd(&pos, &dir, &dir);
    self->heading.pos.x = pos.x;
    self->heading.pos.y = pos.y;
    self->heading.pos.z = pos.z;
    fn_1_7AC8(&self->heading, &dir, 1);
    M727Ent_AddState(self, 0, lbl_1_data_2E8, lbl_1_data_210, lbl_1_data_21C, lbl_1_data_228);
    M727Ent_AddState(self, 1, lbl_1_data_2ED, lbl_1_data_234, lbl_1_data_240, lbl_1_data_24C);
    M727Ent_AddState(self, 2, lbl_1_data_2F2, lbl_1_data_258, lbl_1_data_264, lbl_1_data_270);
    M727Ent_AddState(self, 3, lbl_1_data_2F7, lbl_1_data_27C, lbl_1_data_288, lbl_1_data_294);
    M727Ent_AddState(self, 4, lbl_1_data_2FE, lbl_1_data_2A0, lbl_1_data_2AC, lbl_1_data_2B8);
    M727Ent_AddState(self, 5, lbl_1_data_302, lbl_1_data_2C4, lbl_1_data_2D0, lbl_1_data_2DC);
    M727Ent_Switch(self, 0);
    self->flag10 = 0;
    self->limit1C = lbl_1_rodata_1EC;
    return self;
}
#pragma cplusplus reset
#pragma optimization_level reset

/* Per-slot object of the bank set (objC0, built by fn_1_1558). */
typedef struct M727SlotObj_s {
    /* 0x00 */ u8 base[0x10];
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ Vec vel;
    /* 0x34 */ Vec dir;
    /* 0x40 */ M727RAMP ramp;
    /* 0x54 */ f32 angle;
    /* 0x58 */ void *owner;
    /* 0x5C */ s32 state;
    /* 0x60 */ SPRBMAP stateMap;
    /* 0x70 */ u8 model[0x10]; /* M727MODEL2 */
    /* 0x80 */ M727MODELREC rec;
    /* 0x82 */ u8 pad82[0xB8 - 0x82];
} M727SLOTOBJ;

extern u8 lbl_1_data_130[];
extern f32 lbl_1_rodata_90;
extern f64 lbl_1_rodata_98;
extern M727FSMSTATE lbl_1_rodata_68;
extern char lbl_1_data_118[];
extern char lbl_1_data_11D[];
extern char lbl_1_data_122[];
extern char lbl_1_data_126[];
extern M727DELEGATE lbl_1_data_88, lbl_1_data_94, lbl_1_data_A0;
extern M727DELEGATE lbl_1_data_AC, lbl_1_data_B8, lbl_1_data_C4;
extern M727DELEGATE lbl_1_data_D0, lbl_1_data_DC, lbl_1_data_E8;
extern M727DELEGATE lbl_1_data_F4, lbl_1_data_100, lbl_1_data_10C;
void fn_1_1208(M727RAMP *r, f32 a, s32 b);
void fn_1_1C574(M727MODELREC *thisP, s32 dataNum);

#pragma optimization_level 0
/* map[id] = {name, update, enter, exit} of the slot object's state table. */
static void M727Slot_AddState(M727SLOTOBJ *thisP, s32 id, char *nm, M727DELEGATE dUpd, M727DELEGATE dEnter, M727DELEGATE dExit)
{
    s32 key = id;
    M727FSMSTATE st = lbl_1_rodata_68;
    M727FSMSTATE *pv;
    M727FSMSTATE *dst;

    st.name = nm;
    st.update = dUpd;
    st.enter = dEnter;
    st.exit = dExit;
    pv = (M727FSMSTATE *)&fn_1_2990(&thisP->stateMap, &key)->val;
    dst = pv;
    dst->name = st.name;
    dst->update = st.update;
    dst->enter = st.enter;
    dst->exit = st.exit;
}

static inline M727FSMSTATE *M727SlotMap_At(M727SLOTOBJ *self, s32 *key)
{
    return (M727FSMSTATE *)&fn_1_2990(&self->stateMap, key)->val;
}

#pragma cplusplus on
static inline void M727Slot_Switch(M727SLOTOBJ *self, s32 id)
{
    s32 next;
    M727SMIT it;
    M727SMIT found;

    next = id;
    fn_1_2AF8(&found.node, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        M727DELEGATE d;

        d = M727SlotMap_At(self, &self->state)->exit;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        M727DELEGATE d2;

        d2 = M727SmIt_Deref(&it)->val.enter;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* 0x1558: slot object constructor: base object, ramp, state table, the two slot models, the four states
   (entered at 0), then home = pos = a, facing from a toward b on the ground plane. */
#pragma cplusplus on
extern "C" M727SLOTOBJ *fn_1_1558(M727SLOTOBJ *self, Vec *a, Vec *b)
{
    u8 flagB;
    u8 flagA;
    void **p;
    SPRCACHE *mp;

    fn_1_183C4(self, 1);
    *(void **)((u8 *)self + 8) = lbl_1_data_130;
    fn_1_1208(&self->ramp, lbl_1_rodata_90, 0);
    p = &self->owner;
    p[0] = self;
    ((s32 *)p)[1] = -1;
    mp = (SPRCACHE *)(p + 2);
    fn_1_3070(mp, &flagA, &flagB);
    fn_1_1E0D0((M727MODEL2 *)self->model, 0x690009);
    self->rec.model = -1;
    fn_1_1C574(&self->rec, 0x69000D);
    fn_1_1C9DC(&self->rec, 0x40000002);
    fn_1_1C9DC(&self->rec, 1);
    fn_1_1E2EC((M727MODEL2 *)self->model, 0x69000A);
    fn_1_1E2EC((M727MODEL2 *)self->model, 0x69000B);
    fn_1_1E2EC((M727MODEL2 *)self->model, 0x69000C);
    fn_1_1CD70((M727MODELREC *)self->model, 2);
    fn_1_1C9DC((M727MODELREC *)self->model, 0x40000001);
    M727Slot_AddState(self, 0, lbl_1_data_118, lbl_1_data_88, lbl_1_data_94, lbl_1_data_A0);
    M727Slot_AddState(self, 1, lbl_1_data_11D, lbl_1_data_AC, lbl_1_data_B8, lbl_1_data_C4);
    M727Slot_AddState(self, 2, lbl_1_data_122, lbl_1_data_D0, lbl_1_data_DC, lbl_1_data_E8);
    M727Slot_AddState(self, 3, lbl_1_data_126, lbl_1_data_F4, lbl_1_data_100, lbl_1_data_10C);
    M727Slot_Switch(self, 0);
    self->home.x = a->x;
    self->home.y = a->y;
    self->home.z = a->z;
    self->pos.x = a->x;
    self->pos.y = a->y;
    self->pos.z = a->z;
    PSVECSubtract(b, a, &self->dir);
    self->dir.y = lbl_1_rodata_90;
    PSVECNormalize(&self->dir, &self->dir);
    self->vel.x = lbl_1_rodata_90;
    self->vel.y = lbl_1_rodata_90;
    self->vel.z = lbl_1_rodata_90;
    self->angle = atan2(self->dir.x, self->dir.z) * lbl_1_rodata_98;
    {
        M727RAMP r;

        fn_1_1208(&r, lbl_1_rodata_90, 0);
        self->ramp.total = r.total;
        self->ramp.cur = r.cur;
        self->ramp.value = r.value;
        self->ramp.from = r.from;
        self->ramp.to = r.to;
    }
    return self;
}
#pragma cplusplus reset
#pragma optimization_level reset

/* Entity with a position, velocity, owner and state map (fn_1_8290 ctor, fn_1_8794 / fn_1_8878, job r1p4). */
typedef struct M727Ent2_s {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec vel;
    /* 0x28 */ void *owner;
    /* 0x2C */ s32 state;
    /* 0x30 */ u8 stateMap[0xC]; /* std::map<s32, M727PTMF> */
    /* 0x3C */ u8 pad3C[0x40 - 0x3C];
    /* 0x40 */ u8 model[1]; /* M727MODELREC sub-object */
} M727ENT2;

extern u8 lbl_1_data_3A0[];
extern f32 lbl_1_rodata_25C;
extern M727FSMSTATE lbl_1_rodata_264;
extern char lbl_1_data_398[];
extern char lbl_1_data_39D[];
extern M727DELEGATE lbl_1_data_350, lbl_1_data_35C, lbl_1_data_368;
extern M727DELEGATE lbl_1_data_374, lbl_1_data_380, lbl_1_data_38C;
void fn_1_1CCF0(M727MODELREC *thisP, f32 s);

#pragma optimization_level 0
/* map[id] = {name, update, enter, exit} of the M727ENT2 state table. */
static void M727Ent2_AddState(M727ENT2 *thisP, s32 id, char *nm, M727DELEGATE dUpd, M727DELEGATE dEnter, M727DELEGATE dExit)
{
    s32 key = id;
    M727FSMSTATE st = lbl_1_rodata_264;
    M727FSMSTATE *pv;
    M727FSMSTATE *dst;

    st.name = nm;
    st.update = dUpd;
    st.enter = dEnter;
    st.exit = dExit;
    pv = (M727FSMSTATE *)&fn_1_8BFC((SPRBMAP *)&thisP->stateMap, &key)->val;
    dst = pv;
    dst->name = st.name;
    dst->update = st.update;
    dst->enter = st.enter;
    dst->exit = st.exit;
}

static inline M727FSMSTATE *M727Ent2Map_At(M727ENT2 *self, s32 *key)
{
    return (M727FSMSTATE *)&fn_1_8BFC((SPRBMAP *)&self->stateMap, key)->val;
}

#pragma cplusplus on
static inline void M727Ent2_Switch(M727ENT2 *self, s32 id)
{
    s32 next;
    M727SMIT it;
    M727SMIT found;

    next = id;
    fn_1_8D64(&found.node, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        M727DELEGATE d;

        d = M727Ent2Map_At(self, &self->state)->exit;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        M727DELEGATE d2;

        d2 = M727SmIt_Deref(&it)->val.enter;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* 0x8290: M727ENT2 constructor: base object, state table, model 0x69000E (layer 2), two states, enters state 0. */
#pragma cplusplus on
extern "C" M727ENT2 *fn_1_8290(M727ENT2 *self)
{
    u8 flagB;
    u8 flagA;
    void **p;
    SPRCACHE *mp;

    fn_1_183C4(self, 3);
    *(void **)((u8 *)self + 8) = lbl_1_data_3A0;
    p = &self->owner;
    p[0] = self;
    ((s32 *)p)[1] = -1;
    mp = (SPRCACHE *)(p + 2);
    fn_1_92DC(mp, &flagA, &flagB);
    ((M727MODELREC *)self->model)->model = -1;
    fn_1_1C574((M727MODELREC *)self->model, 0x69000E);
    fn_1_1CD70((M727MODELREC *)self->model, 2);
    fn_1_1CCF0((M727MODELREC *)self->model, lbl_1_rodata_25C);
    M727Ent2_AddState(self, 0, lbl_1_data_398, lbl_1_data_350, lbl_1_data_35C, lbl_1_data_368);
    M727Ent2_AddState(self, 1, lbl_1_data_39D, lbl_1_data_374, lbl_1_data_380, lbl_1_data_38C);
    M727Ent2_Switch(self, 0);
    return self;
}
#pragma cplusplus reset
#pragma optimization_level reset

extern f32 lbl_1_rodata_258;
extern f32 lbl_1_rodata_260;
f32 fn_1_94CC(f32 x);

/* 0x81B8: spawns an M727ENT2 at `from` moving toward `to` (covers the distance in fn_1_94CC(rodata_25C) frames). */
#pragma push
#pragma dont_inline on
#pragma optimization_level 0
void fn_1_81B8(Vec *from, Vec *to)
{
    M727ENT2 *e;
    M727ENT2 *o;
    f32 s;

    e = OpNew(0x48);
    if (e != 0) {
        e = fn_1_8290(e);
    }
    o = e;
    o->pos.x = from->x;
    o->pos.y = from->y;
    o->pos.z = from->z;
    PSVECSubtract(to, from, &o->vel);
    s = lbl_1_rodata_258 / fn_1_94CC(lbl_1_rodata_25C);
    PSVECScale(&o->vel, &o->vel, s);
    o->vel.y = lbl_1_rodata_260;
}
#pragma pop

/* Heading constructor. Twin of m739 fn_1_D59C. */
M727HEADING *fn_1_78C4(M727HEADING *h)
{
    h->pos.x = 0.0f;
    h->pos.y = 0.0f;
    h->pos.z = 0.0f;
    h->dir.x = 0.0f;
    h->dir.y = 0.0f;
    h->dir.z = 0.0f;
    h->targetDir.x = 0.0f;
    h->targetDir.y = 0.0f;
    h->targetDir.z = 0.0f;
    h->angle = 0.0f;
    h->targetAngle = 0.0f;
    return h;
}

extern void fn_1_1CC1C(M727MODELREC *thisP, f32 y);
void fn_1_7B60(M727HEADING *h, f32 deg, u8 snap);

/* Turns toward a point. */
void fn_1_7AC8(M727HEADING *h, Vec *target, u8 snap)
{
    f32 rad = atan2(target->x - h->pos.x, target->z - h->pos.z);

    fn_1_7B60(h, 180.0 * (rad / M_PI), snap);
}

/* Places a model at the heading's position and yaw. */
void fn_1_7C1C(M727HEADING *h, M727MODELREC *m)
{
    fn_1_1CAFC(m, &h->pos);
    fn_1_1CC1C(m, h->angle);
}

#pragma dont_inline on
#pragma dont_inline off
SPRCACHE *fn_1_8B80(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_8E70(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
#pragma dont_inline off

#pragma dont_inline on
#pragma dont_inline off
SPRCACHE *fn_1_D680(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_D930(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
#pragma dont_inline on
SPRCACHE *fn_1_141F8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **t0 = &m->root;
        SPRNODE **p = t0;

        if (*p != 0) {
            SPRNODE **t1 = &m->root;
            SPRNODE **q = t1;

            fn_1_14550((struct M727EvMap_s *)m, (struct M727EvNode_s *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
SPRCACHE *fn_1_14274(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **t0 = &m->root;
        SPRNODE **p = t0;

        if (*p != 0) {
            SPRNODE **t1 = &m->root;
            SPRNODE **q = t1;

            fn_1_14EC4(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
SPRCACHE *fn_1_19140(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **t0 = &m->root;
        SPRNODE **p = t0;

        if (*p != 0) {
            SPRNODE **t1 = &m->root;
            SPRNODE **q = t1;

            fn_1_19D40(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on
SPRCACHE *fn_1_19240(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **t0 = &m->root;
        SPRNODE **p = t0;

        if (*p != 0) {
            SPRNODE **t1 = &m->root;
            SPRNODE **q = t1;

            fn_1_19740(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_D6FC {
extern "C" __int_map::node *fn_1_DDDC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_D6FC(__int_map *self, const s32 &key)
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
        return fn_1_DDDC(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* Key comparator (std::less<int>) taking pointers. */
static u8 SprLessP(u8 *self, s32 *a, s32 *b)
{
    u8 *s2 = self;
    u8 *volatile s = s2;

    return *a < *b;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2AF8 {
extern "C" __iterator fn_1_2AF8(__int_map *self, const s32 &key)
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

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_7128 {
extern "C" __iterator fn_1_7128(__int_map *self, const s32 &key)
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

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_8D64 {
extern "C" __iterator fn_1_8D64(__int_map *self, const s32 &key)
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

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_D824 {
extern "C" __iterator fn_1_D824(__int_map *self, const s32 &key)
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
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_D930(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_D930(m, (c)->right); \
    } \
    fn_1_DD98(m); \
    fn_1_DFD0(m, &(c)->pair); \
    fn_1_DFA8(fn_1_DD90(m), (c), 1);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_DD98(m); \
    fn_1_DD90(m); \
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
    fn_1_DFA4(m); \
    fn_1_DFA0(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_D930(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      fn_1_DD98(m);      fn_1_DD90((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      fn_1_DD98(m);      fn_1_DD90((SPRCACHE *)m);      OpDelete(b);      }      fn_1_DFA4(m);      fn_1_DFA0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      fn_1_DD98(m);      fn_1_DD90((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_D930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_D930(m, (c)->right);      }      fn_1_DFD0(fn_1_DD98(m), &(c)->pair);      fn_1_DFA8(fn_1_DD90((SPRCACHE *)m), (c), 1);      }      fn_1_DD98(m);      fn_1_DD90((SPRCACHE *)m);      OpDelete(b);      }      fn_1_DFA4(m);      fn_1_DFA0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19D40(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19D40(m, (c)->right); \
    } \
    fn_1_1A1A8(m); \
    fn_1_1A954(m, &(c)->pair); \
    fn_1_1A92C(fn_1_1A1A0(m), (c), 1);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1A1A8(m); \
    fn_1_1A1A0(m); \
    OpDelete(b);
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1A8FC(m); \
    fn_1_1A8F8(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_19D40(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      fn_1_1A1A8(m);      fn_1_1A1A0((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      fn_1_1A1A8(m);      fn_1_1A1A0((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1A8FC(m);      fn_1_1A8F8(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      fn_1_1A1A8(m);      fn_1_1A1A0((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19D40(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19D40(m, (c)->right);      }      fn_1_1A954(fn_1_1A1A8(m), &(c)->pair);      fn_1_1A92C(fn_1_1A1A0((SPRCACHE *)m), (c), 1);      }      fn_1_1A1A8(m);      fn_1_1A1A0((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1A8FC(m);      fn_1_1A8F8(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

SPRCACHE * fn_1_3070(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
    return m;
}

SPRCACHE * fn_1_76A0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
    return m;
}

SPRCACHE * fn_1_92DC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
    return m;
}

void fn_1_DD9C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_DDDC {
extern "C" char lbl_1_data_4D3[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_4B8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_4D3> __map_lbl_1_data_4D3;
extern "C" __map_lbl_1_data_4D3::node *fn_1_DDDC(__map_lbl_1_data_4D3 *self, __map_lbl_1_data_4D3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_4B8);
    }
    __map_lbl_1_data_4D3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_3260(added, self->root());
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

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A4A8 {
extern "C" char lbl_1_data_12A5[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_12BF[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12A5> __map_lbl_1_data_12A5;
extern "C" __map_lbl_1_data_12A5::node *fn_1_1A4A8(__map_lbl_1_data_12A5 *self, __map_lbl_1_data_12A5::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_12BF);
    }
    __map_lbl_1_data_12A5::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_3260(added, self->root());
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
namespace __fn_1_3260 {
extern "C" void fn_1_3768(__node_base *p, __node_base *&root);
extern "C" void fn_1_36A0(__node_base *p, __node_base *&root);
extern "C" void fn_1_3260(__node_base *p, __node_base *root)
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
                    fn_1_3768(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_36A0(p->parent->parent, root);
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
                    fn_1_36A0(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_3768(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
/* Right rotation: the left child moves up. */
void fn_1_36A0(SPRNODE *x, SPRNODE **root)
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

/* Right rotation: the left child moves up. */
void fn_1_3768(SPRNODE *x, SPRNODE **root)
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
/* operator delete(allocator, ptr). */
void fn_1_3918(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_7898(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_94E8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_DFA8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_17164(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_17190(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_1A900(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator delete(allocator, ptr). */
void fn_1_1A92C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_DFD4(s32 size)
{
    void *p;

    switch (lbl_1_rodata_350) {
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
void fn_1_E058(void)
{
    if (lbl_1_bss_A8 == 0) {
        s32 size = lbl_1_rodata_10;
        void *mem;

        switch (lbl_1_rodata_350) {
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
            lbl_1_bss_A8 = fn_1_E550(m2, size);
        }
    }
}

#pragma optimization_level 4
/* Delegate is-set test (the runtime's __ptmf_test). */
asm s32 fn_1_E1AC(M727DELEGATE *m)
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

/* Delegate inequality test (the runtime's __ptmf_cmpr): returns 0 when adj, vidx and fn all match. */
asm u8 fn_1_E1DC(M727DELEGATE *a, M727DELEGATE *b)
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
/* Binds a ptmf to an object adjustment. */
M727DELEGATE *fn_1_E2D0(s32 adj, M727DELEGATE *src, M727DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* ---- operator new / delete on the free-list heap ---- */
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_A8 == 0) {
        fn_1_E058();
    }
    p = fn_1_E740(lbl_1_bss_A8, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_4F0, lbl_1_data_4FC, 0x20);
    return p;
}

/* ---- operator new / delete on the free-list heap ---- */
void *fn_1_E374(u32 size)
{
    void *p;

    if (lbl_1_bss_A8 == 0) {
        fn_1_E058();
    }
    p = fn_1_E740(lbl_1_bss_A8, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_4F0, lbl_1_data_4FC, 0x20);
    return p;
}

void fn_1_E458(void *ptr)
{
    lbl_1_bss_A8 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_504, lbl_1_data_4FC, 0x26);
    fn_1_E5A0(lbl_1_bss_A8, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_E4BC(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_E550(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_E6C8(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_E5A0(OPHEAP *h, void *p)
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
        fn_1_E684(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_E684(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_E684(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_E6C8(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_E740(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_E4BC(h, fn_1_E7A8(h, n), n);
}

/* First fit search of the free list. */
HEAPBLK *fn_1_E7A8(OPHEAP *h, s32 size)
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

/* ---- Camera look-at helpers (M727LOOK: pos, up, target) ---- */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_E800(M727LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_EBE4(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_E8C4(M727LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_EBE4(look, &x, &y, &z);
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
void fn_1_EB1C(M727LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_EB88(M727LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_EBE4(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_EBE4(M727LOOK *look, Vec *x, Vec *y, Vec *z)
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
void fn_1_ECE0(M727LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_ED48(look, &d);
}

/* Translates position and target by d. */
void fn_1_ED48(M727LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_ED9C(void *p)
{
#define LK ((M727LOOK *)p)
    LK->up.x = lbl_1_rodata_3E8;
    LK->up.y = lbl_1_rodata_3EC;
    LK->up.z = lbl_1_rodata_3E8;
    LK->pos.x = lbl_1_rodata_3E8;
    LK->pos.y = lbl_1_rodata_3E8;
    LK->pos.z = lbl_1_rodata_3F0;
    LK->target.x = lbl_1_rodata_3E8;
    LK->target.y = lbl_1_rodata_3E8;
    LK->target.z = lbl_1_rodata_3E8;
#undef LK
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_1009C(void *p)
{
    extern f32 lbl_1_rodata_438;
    extern f32 lbl_1_rodata_448;
    extern f32 lbl_1_rodata_44C;
    extern f32 lbl_1_rodata_450;
    extern f32 lbl_1_rodata_454;
    extern f32 lbl_1_rodata_458;
#define LK ((M727LOOK *)p)
    LK->pos.x = lbl_1_rodata_448;
    LK->pos.y = lbl_1_rodata_44C;
    LK->pos.z = lbl_1_rodata_450;
    LK->up.x = lbl_1_rodata_450;
    LK->up.y = lbl_1_rodata_454;
    LK->up.z = lbl_1_rodata_454;
    LK->target.x = lbl_1_rodata_458;
    LK->target.y = lbl_1_rodata_438;
    LK->target.z = lbl_1_rodata_438;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_EE30(M727LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_EE9C(M727LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_EF54(M727CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_EF94(M727CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_EFD4(M727LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_F00C(M727LOOK *look, void *b, M727VEC *list)
{
    M727SOLVE s;
    M727SOLVE *sp = &s;
    M727VEC *va = &sp->a;
    M727VEC *va2 = va;
    M727VEC *vb;
    M727VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_F520(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_11194(&s.a, 0);
    return res;
}

M727SOLVE *fn_1_F0D8(M727SOLVE *s, s16 del)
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
                fn_1_11194(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* Single target version of fn_1_11FB4. */
f32 fn_1_F2C4(M727LOOK *look, void *b, void *target)
{
    M727SOLVE s;
    M727VEC list;
    M727VEC *lp = &list;
    M727VEC *lp2;
    M727SOLVE *sp;
    M727VEC *va;
    M727VEC *va2;
    M727VEC *vb;
    M727VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1033C(lp2, 1, (s32 *)&target);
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
    fn_1_F520(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_11194(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_F520(M727SOLVE *s, M727LOOK *look, void *b, M727VEC *arr)
{
    if (fn_1_F5B0(s, look, arr) > 0) {
        fn_1_F778(s, b);
        fn_1_F918(s);
        fn_1_FBF0(s);
        fn_1_FCC4(s, b);
        fn_1_FFD4(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_F5B0(M727SOLVE *s, M727LOOK *look, M727VEC *arr)
{
    f32 r;
    M727SPHERE **volatile ptmp;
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
    M727SPHERE *sp;
    M727SPHERE ***pd;
    M727SPHERE **pp;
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
    fn_1_11138(&s->a);
    s->b.count = 0;
    fn_1_10F14(&s->a, cnt);
    fn_1_107EC(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M727SPHERE ***)&arr->data;
        ptmp = (M727SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_434) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_10920(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M727INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_F778 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_438; /* one half */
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
extern "C" void fn_1_F778(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_438);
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
static void **M751_VecBegin(M727VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_F918(M727SOLVE *s)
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
    pd0 = &s->a.data;
    d0 = *pd0;
    s->xmin = d0->x;
    pd1 = &s->a.data;
    d1 = *pd1;
    s->xmax = d1->x;
    pd2 = &s->a.data;
    d2 = *pd2;
    s->ymax = d2->y;
    pd3 = &s->a.data;
    d3 = *pd3;
    s->ymin = d3->y;
    for (i = 0; i < cnt; i++) {
        pd = &s->a.data;
        pv = (Vec *)*pd + i;
        p = pv;
        dz = p->z - s->zmin;
        if (dz < lbl_1_rodata_434) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M727_Min2(s->xmin, p->x - ex);
        s->xmax = M727_Max2(s->xmax, p->x + ex);
        s->ymax = M727_Max2(s->ymax, p->y + ey);
        s->ymin = M727_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_FBF0(M727SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M727_Max2(s->sx, s->sy);
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_FCC4(M727SOLVE *s, void *b)
{
#define vp ((M727VPORT *)b)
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
        k = M727_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M727_Clamp01(vp->biasX);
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
void fn_1_FFD4(M727SOLVE *s, M727LOOK *look)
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

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_10130(M727VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_45C * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_101A8(M727VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_460 * v->fov;
}

#pragma dont_inline off
#pragma dont_inline on
void *fn_1_10284(M727VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_11194(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on

void *fn_1_11B6C(M727VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_12BB0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on
void *fn_1_12E88(M727VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_17358(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on
void *fn_1_1E13C(M727VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1EFE4(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline off

#pragma dont_inline on
void *fn_1_102E4(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_11194(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline off

#pragma dont_inline on
void *fn_1_11BCC(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_12BB0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on
void *fn_1_12EE8(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_17358(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on
void *fn_1_18448(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1A964(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on
void *fn_1_1A898(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1A964(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline off

#pragma dont_inline on
void *fn_1_1B5F8(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1A964(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on
void *fn_1_1E19C(M727VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1EFE4(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline off

#pragma dont_inline on
/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1033C {
extern "C" char lbl_1_data_52D[];
extern "C" char lbl_1_data_518[];
extern "C" void fn_1_1033C(__vector<u32, lbl_1_data_52D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_518);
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
void VecInsert(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M751INTVEC *volatile av;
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
        M751INTVEC *volatile vt = vec;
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
        M751INTVEC *volatile cv = vec;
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
        M751INTVEC *volatile ca = vec;
        M751INTVEC *volatile cb;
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
        M751INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], "Memory allocation failure");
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
        M751INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma dont_inline on

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_107EC {
extern "C" char lbl_1_data_52D[];
extern "C" char lbl_1_data_564[];
extern "C" void fn_1_107EC(__vector<u32, lbl_1_data_52D> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_564);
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
namespace __fn_1_10920 {
extern "C" char lbl_1_data_52D[];
extern "C" char lbl_1_data_547[];
extern "C" void fn_1_10920(__vector<__vec3, lbl_1_data_52D> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_547);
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
            __vector<__vec3, lbl_1_data_52D> temporary(self->allocator_ref());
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
namespace __fn_1_10F14 {
extern "C" char lbl_1_data_52D[];
extern "C" char lbl_1_data_564[];
extern "C" void fn_1_10F14(__vector<__vec3, lbl_1_data_52D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_564);
        }
        __vector<__vec3, lbl_1_data_52D> temporary(self->allocator_ref());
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
/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_11138 {
extern "C" void fn_1_11138(__vector<__vec3> *self)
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
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11194 {
extern "C" __vector<__vec3> *fn_1_11194(__vector<__vec3> *self, s16 flags)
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
#pragma dont_inline off

#pragma dont_inline on
/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_11238(M727LOOK *look, M727POSE *pose)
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

#pragma dont_inline off
/* Pose of a look. */
void fn_1_112D8(M727LOOK *look, M727POSE *pose)
{
    Mtx m;

    fn_1_EC8C(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_1133C(M727LOOK *out, M727POSE *a, M727POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_4A4 - t);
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
void fn_1_1144C(M727LOOK *out, M727LOOK *a, M727LOOK *b, f32 t)
{
    M727POSE pa;
    M727POSE pb;

    fn_1_13E44(a, &pa);
    fn_1_13E44(b, &pb);
    M727_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
M727MODELREC *fn_1_27A4(M727MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1C994((M727MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M727CHAR *fn_1_11AE0(M727CHAR *c, s32 id, s32 arg)
{
    fn_1_1C71C((M727MODELREC *)c, id, arg);
    c->id = id;
    {
        M727VEC *m1 = &c->motions;
        M727VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline on
M727MODELREC *fn_1_105C(M727MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1C994((M727MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

#pragma dont_inline on
/* Default char wrapper: no model, no char id, empty motion cache. */
struct M727MotVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M727MOTENT *data;
};
typedef struct M727MotVec_s M727MOTVEC;
M727CHAR *fn_1_11C24(M727CHAR *c)
{
    M727CHAR *self = c;
    M727MOTVEC *m1;
    M727MOTVEC *m2;

    self->model = -1;
    c->id = -1;
    m1 = &c->motions;
    m2 = m1;
    m2->cap = 0;
    m2->count = 0;
    m2->data = NULL;
    return c;
}

/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11C7C {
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
extern "C" void fn_1_12500(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_12BB0(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_1C994(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_11C7C(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_12500(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_12BB0(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1C994(self, -1);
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

void fn_1_11D90(M727CHAR *c, s16 del, s32 id)
{
    fn_1_1C994((M727MODELREC *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_11DD4(M727CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M727MOTENT *pos;
    M727MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M727MOTENT *)*pd + c->motions.count;
    fn_1_12578(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Same for a list of keys. */
#pragma dont_inline off
void fn_1_11E64(M702CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M702MOTENT *pos;
        M702MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M702MOTENT *)*pd + c->motions.count;
        fn_1_12578((M737VEC *)(&c->motions), (M737MOTENT *)pos, 1, (M737MOTENT *)(&ent));
        CharMotionDataClose((s16)c->id);
    }
}
#pragma dont_inline on

/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_11F1C(M727CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_1236C(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1CA14((M727MODELREC *)c, resetBits);
        fn_1_1C9DC((M727MODELREC *)c, setBits);
    }
}

/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_11FEC(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M727CHAR *)model)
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
    mot = fn_1_1236C(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

void fn_1_120DC(M727CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1236C(c, key), attr);
}

void fn_1_1E79C(M727CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1E830(c, key), attr);
}

void fn_1_12118(M727CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_12154(M727CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_4F0;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_121C0(M727CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_121F4(M727CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_12238(M727CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_12274(M727CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M727MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_1236C((struct M727Char_s *)c, key));
}

void fn_1_122C8(M727CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_12310(M727CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* for_each over the motion cache: fn(id, entry->mot). */
void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_12500(M727MOTENT *it, M727MOTENT *last, M727KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* vector<M727MOTENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
void fn_1_12578(M737VEC *v, M737MOTENT *volatile pos, u32 n, M737MOTENT *val)
{
    M737MOTENT *val2;
    M737MOTENT *end;
    M737MOTENT *p;
    M737MOTENT *p1;
    M737MOTENT *q1;
    M737MOTENT *q2;
    M737MOTENT *pf;
    M737MOTENT *r19;
    M737MOTENT *r18;
    M737MOTENT *r17;
    M737MOTENT *q;
    M737VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M737MOTENT *volatile pe;
    volatile u32 newCount;
    M737MOTENT *volatile oldEnd;
    volatile u32 kk;
    M737VEC *volatile vp;
    M737VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M737MOTENT *volatile bs;
    M737MOTENT *volatile bd;


    M737MOTENT *volatile rl1;
    M737MOTENT *volatile rl2;
    M737MOTENT *volatile rl3;
    void *volatile dl;
    M737MOTENT *volatile t_c0;
    M737MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M737VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M737VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M737MOTENT *volatile t_90;
    M737MOTENT *volatile t_8c;
    M737MOTENT *volatile t_88;
    M737MOTENT *volatile t_84;
    M737MOTENT *volatile t_80;
    M737MOTENT *volatile t_7c;
    M737MOTENT *volatile t_78;
    M737MOTENT *volatile t_74;
    M737MOTENT *volatile t_70;
    M737MOTENT *volatile t_6c;
    M737MOTENT *volatile t_68;
    M737MOTENT *volatile t_64;
    M737MOTENT *volatile t_60;
    M737VEC *volatile t_5c;
    M737VEC *volatile t_58;
    M737VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M737MOTENT *volatile t_44;
    void **volatile t_40;
    M737MOTENT *volatile t_3c;
    M737MOTENT *volatile t_38;
    M737MOTENT *volatile t_34;
    M737MOTENT *volatile t_30;
    M737MOTENT *volatile t_2c;
    M737MOTENT *volatile t_28;
    M737MOTENT *volatile t_24;
    M737MOTENT *volatile t_20;
    M737MOTENT *volatile t_1c;
    M737MOTENT *volatile t_18;
    M737MOTENT *volatile t_14;
    M737MOTENT *volatile t_10;
    M737MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M737MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                do {                                                        t_8c = (p1);                                               t_88 = t_8c;                                                if (t_88 != 0) {                                              r19 = t_88;                                                 r19->key = (val)->key;                                      r19->mot = (val)->mot;                                      t_84 = r19;                                                 t_80 = t_84;                                                t_88 = t_80;                                            }                                                   } while (0);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                do {                                                        t_7c = (p1);                                               t_78 = t_7c;                                                if (t_78 != 0) {                                              r18 = t_78;                                                 r18->key = (q1)->key;                                      r18->mot = (q1)->mot;                                      t_74 = r18;                                                 t_70 = t_74;                                                t_78 = t_70;                                            }                                                   } while (0);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                do {                                                        t_6c = (pe);                                               t_68 = t_6c;                                                if (t_68 != 0) {                                              r17 = t_68;                                                 r17->key = (q2)->key;                                      r17->mot = (q2)->mot;                                      t_64 = r17;                                                 t_60 = t_64;                                                t_68 = t_60;                                            }                                                   } while (0);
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
            fprintf(&__files[2], "Memory allocation failure");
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
        t_3c = (M737MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            do {                                                        t_38 = (p);                                               t_34 = t_38;                                                if (t_34 != 0) {                                              rl1 = t_34;                                                 rl1->key = (q)->key;                                      rl1->mot = (q)->mot;                                      t_30 = rl1;                                                 t_2c = t_30;                                                t_34 = t_2c;                                            }                                                   } while (0);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            do {                                                        t_28 = (p);                                               t_24 = t_28;                                                if (t_24 != 0) {                                              rl2 = t_24;                                                 rl2->key = (val)->key;                                      rl2->mot = (val)->mot;                                      t_20 = rl2;                                                 t_1c = t_20;                                                t_24 = t_1c;                                            }                                                   } while (0);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            do {                                                        t_18 = (p);                                               t_14 = t_18;                                                if (t_14 != 0) {                                              rl3 = t_14;                                                 rl3->key = (q)->key;                                      rl3->mot = (q)->mot;                                      t_10 = rl3;                                                 t_0c = t_10;                                                t_14 = t_0c;                                            }                                                   } while (0);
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
        fn_1_12C3C((M727VEC *)(&tmp));
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline on

/* vector<M727MOTENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
void fn_1_1E9AC(M737VEC *v, M737MOTENT *volatile pos, u32 n, M737MOTENT *val)
{
    M737MOTENT *val2;
    M737MOTENT *end;
    M737MOTENT *p;
    M737MOTENT *p1;
    M737MOTENT *q1;
    M737MOTENT *q2;
    M737MOTENT *pf;
    M737MOTENT *r19;
    M737MOTENT *r18;
    M737MOTENT *r17;
    M737MOTENT *q;
    M737VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M737MOTENT *volatile pe;
    volatile u32 newCount;
    M737MOTENT *volatile oldEnd;
    volatile u32 kk;
    M737VEC *volatile vp;
    M737VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M737MOTENT *volatile bs;
    M737MOTENT *volatile bd;


    M737MOTENT *volatile rl1;
    M737MOTENT *volatile rl2;
    M737MOTENT *volatile rl3;
    void *volatile dl;
    M737MOTENT *volatile t_c0;
    M737MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M737VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M737VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M737MOTENT *volatile t_90;
    M737MOTENT *volatile t_8c;
    M737MOTENT *volatile t_88;
    M737MOTENT *volatile t_84;
    M737MOTENT *volatile t_80;
    M737MOTENT *volatile t_7c;
    M737MOTENT *volatile t_78;
    M737MOTENT *volatile t_74;
    M737MOTENT *volatile t_70;
    M737MOTENT *volatile t_6c;
    M737MOTENT *volatile t_68;
    M737MOTENT *volatile t_64;
    M737MOTENT *volatile t_60;
    M737VEC *volatile t_5c;
    M737VEC *volatile t_58;
    M737VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M737MOTENT *volatile t_44;
    void **volatile t_40;
    M737MOTENT *volatile t_3c;
    M737MOTENT *volatile t_38;
    M737MOTENT *volatile t_34;
    M737MOTENT *volatile t_30;
    M737MOTENT *volatile t_2c;
    M737MOTENT *volatile t_28;
    M737MOTENT *volatile t_24;
    M737MOTENT *volatile t_20;
    M737MOTENT *volatile t_1c;
    M737MOTENT *volatile t_18;
    M737MOTENT *volatile t_14;
    M737MOTENT *volatile t_10;
    M737MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M737MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                do {                                                        t_8c = (p1);                                               t_88 = t_8c;                                                if (t_88 != 0) {                                              r19 = t_88;                                                 r19->key = (val)->key;                                      r19->mot = (val)->mot;                                      t_84 = r19;                                                 t_80 = t_84;                                                t_88 = t_80;                                            }                                                   } while (0);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                do {                                                        t_7c = (p1);                                               t_78 = t_7c;                                                if (t_78 != 0) {                                              r18 = t_78;                                                 r18->key = (q1)->key;                                      r18->mot = (q1)->mot;                                      t_74 = r18;                                                 t_70 = t_74;                                                t_78 = t_70;                                            }                                                   } while (0);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                do {                                                        t_6c = (pe);                                               t_68 = t_6c;                                                if (t_68 != 0) {                                              r17 = t_68;                                                 r17->key = (q2)->key;                                      r17->mot = (q2)->mot;                                      t_64 = r17;                                                 t_60 = t_64;                                                t_68 = t_60;                                            }                                                   } while (0);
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
            fprintf(&__files[2], "Memory allocation failure");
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
        t_3c = (M737MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            do {                                                        t_38 = (p);                                               t_34 = t_38;                                                if (t_34 != 0) {                                              rl1 = t_34;                                                 rl1->key = (q)->key;                                      rl1->mot = (q)->mot;                                      t_30 = rl1;                                                 t_2c = t_30;                                                t_34 = t_2c;                                            }                                                   } while (0);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            do {                                                        t_28 = (p);                                               t_24 = t_28;                                                if (t_24 != 0) {                                              rl2 = t_24;                                                 rl2->key = (val)->key;                                      rl2->mot = (val)->mot;                                      t_20 = rl2;                                                 t_1c = t_20;                                                t_24 = t_1c;                                            }                                                   } while (0);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            do {                                                        t_18 = (p);                                               t_14 = t_18;                                                if (t_14 != 0) {                                              rl3 = t_14;                                                 rl3->key = (q)->key;                                      rl3->mot = (q)->mot;                                      t_10 = rl3;                                                 t_0c = t_10;                                                t_14 = t_0c;                                            }                                                   } while (0);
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
        fn_1_1F070((M727VEC *)(&tmp));
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline on

/* vector<M727MOTENT> dtor shape: clear, free the buffer, free the object. */
M727VEC *fn_1_12BB0(M727VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_12C3C(v);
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

/* vector<M727MOTENT> dtor shape: clear, free the buffer, free the object. */
M727VEC *fn_1_17358(M727VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_173E4(v);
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

/* vector<M727MOTENT> dtor shape: clear, free the buffer, free the object. */
M727VEC *fn_1_1EFE4(M727VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1F070(v);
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_12C3C {
extern "C" void fn_1_12C3C(__vector<__words<2> > *self)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1F070 {
extern "C" void fn_1_1F070(__vector<__words<2> > *self)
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
/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_12CA0(void *p)
{
#define P ((M727LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_ED9C(p);
    return p;
#undef P
}

/* Look copy. */
void fn_1_12D08(M727LOOK *dst, M727LOOK *src)
{
    M727LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;

typedef struct M783EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M783EVMSG;

typedef struct M783QEnt_s {
    /* 0x0 */ M783EVMSG msg;
    /* 0xC */ f32 time;
} M783QENT;

typedef struct M783PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M783QENT *data;
    /* 0xC */ u8 cmp;
} M783PQ;

struct M725EvHub_s;

struct M725Vec_s;

typedef struct M725Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M725VEC;

typedef struct M725EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M725VEC queue; /* heap of M725QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M725EVHUB;

void * fn_1_12D68(M725EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M725EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_14E84((SPRCACHE *)(&self->map), &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_17DDC((struct M727Vec_s *)((M783PQ *)&p->queue), (u8 *)&t2, (struct M727Vec_s *)((M783PQ *)&vec));
    (M784VEC *)fn_1_17358((M727VEC *)(&vec), 0);
    lbl_1_bss_C0 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_568;
    return p;
}

#pragma dont_inline on
void *fn_1_12E20(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_17358(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* World/event class dtor. */
u8 *fn_1_12FC4(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_C0 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_17358((M727VEC *)(p + 0x10), 0);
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

                    fn_1_14550((struct M727EvMap_s *)p, (struct M727EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
#pragma dont_inline off
void fn_1_14498(void *itp)
{
    if ((*(SPRNODE **)itp)->right != 0) {
        SPRNODE *x = (*(SPRNODE **)itp)->right;
        SPRNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(SPRNODE **)itp = y;
    } else {
        u32 *pp;
        SPRNODE *a;
        SPRNODE *b;
        u32 *pq;
        SPRNODE *g;
        u32 *pe;
        SPRNODE *h;
        SPRNODE *e;
        SPRNODE *f;

        goto test;
    body:
        pp = &(*(SPRNODE **)itp)->parent;
        a = (SPRNODE *)(*pp & ~1);
        b = a;
        *(SPRNODE **)itp = b;
    test:
        pq = &(*(SPRNODE **)itp)->parent;
        g = (SPRNODE *)(*pq & ~1);
        h = g;
        if (*(SPRNODE **)itp != h->left) {
            goto body;
        }
        pe = &(*(SPRNODE **)itp)->parent;
        e = (SPRNODE *)(*pe & ~1);
        f = e;
        *(SPRNODE **)itp = f;
    }
}
#pragma dont_inline on

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_142F0(FNSET *s, M727FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_155A4(&tmp, s, key);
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

        fn_1_160A4(s, px);
    }
    return 1;
}

/* map<s32, set>::value_type dtor (two identical copies). */
/* Pair with an 8 byte key and a functor set (the three per-type tables' value_type). */
typedef struct M727Pair2_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 key2;
    /* 0x8 */ FNSET set;
} EVPAIR2;

EVPAIR2 *fn_1_27FC(EVPAIR2 *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_2C04((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR2 *fn_1_619C(EVPAIR2 *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_7234((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR2 *fn_1_8A68(EVPAIR2 *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_8E70((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_1323C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_14EC4(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_132D0(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_14EC4(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma push
#pragma dont_inline off
asm void fn_1_1470(void)
{
    nofralloc
    stwu r1, -0x10(r1)
    mflr r0
    stw r0, 0x14(r1)
    stw r31, 0xc(r1)
    mr r31, r3
    lbz r0, 0x64(r31)
    extrwi r0, r0, 1, 24
    clrlwi r0, r0, 24
    cmplwi r0, 0
    beq L_else
    addi r3, r31, 0x40
    li r4, 2
    bl fn_1_EF54
    b L_end
L_else:
    mr r3, r31
    addi r12, r31, 0x10
    bl __ptmf_scall
    nop
L_end:
    lwz r31, 0xc(r1)
    lwz r0, 0x14(r1)
    mtlr r0
    addi r1, r1, 0x10
    blr
}
#pragma pop
void fn_1_14CC(u8 *volatile thisP)
{
    fn_1_EF54((M727CAMENT *)(thisP + 0x1C), 1);
}

void *fn_1_14FC(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_74 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Remove a listener functor from every key's set. */
void fn_1_13364(EVMAP *m, M727FUNCTOR *f)
{
    FNSET *s;
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;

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

        fn_1_142F0(s, &f);
        fn_1_14498(&it);
    }
}

/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_133F4(void *self)
{
    M727EVHUB *hub;

    lbl_1_bss_C = self;
    hub = OpNew(sizeof(M727EVHUB));
    if (hub != 0) {
        M727EVHUB *h = hub;
        M727VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M727EVHUB *h3;
        M727EVHUB *h2;
        M727VEC *v;
        M727VEC *v2;

        h2 = h;
        fn_1_14E84((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_17DDC((struct M727Vec_s *)((M727VEC *)&h->queue), &t2, (struct M727Vec_s *)(&vec));
        fn_1_17358(&vec, 0);
        lbl_1_bss_C0 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_568;
        h3 = h;
        hub = h3;
    }
    return self;
}

extern LNODE lbl_1_bss_D4;

extern s32 lbl_1_bss_DC;

/* 1 when no live object of the type bit (lbl_1_bss_DC) is in the list lbl_1_bss_D4, else 0. */
u8 fn_1_1B3CC(void)
{
    M727OBJ *it;
    M727OBJ *end;
    s32 bit;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_D4.next;
    tmp2 = tmp;
    it = (M727OBJ *)tmp2;
    end = (M727OBJ *)&lbl_1_bss_D4;
    while (it != end) {
        M727OBJ *next;

        bit = lbl_1_bss_DC;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (M727OBJ *)it->node.next;
        it = next;
    }
    return 1;
}


extern u8 lbl_1_bss_C8;

extern void fn_1_E124(void *object, void *dtor, void **regmem);

/* Clears list lbl_1_bss_D4, then runs the fn_1_1B5F8 dtor over it through fn_1_E124 (regmem = &lbl_1_bss_C8). */
void fn_1_1B5A0(void)
{
    LNODE *l = (LNODE *)&lbl_1_bss_D4;
    LNODE *l2;

    fn_1_1A958(l);
    l2 = l;
    fn_1_E124(l2, (void *)fn_1_1B5F8, (void **)&lbl_1_bss_C8);
}

M727MODELREC *fn_1_1C8E0(M727MODELREC *thisP, M727MODELREC *src);

/* Model ctor: links the model from src, then clears the vector at +0x4 (its layout is not established; raw offset). */
M727MODELREC *fn_1_1E1F4(M727MODELREC *thisP, M727MODELREC *src)
{
    M727VEC *m1;
    M727VEC *m2;

    fn_1_1C8E0(thisP, src);
    m1 = (M727VEC *)((u8 *)thisP + 0x4);
    m2 = m1;
    m2->unk0 = 0;
    m2->count = 0;
    m2->data = NULL;
    return thisP;
}

/* Sets the shadow map object of the model (model id at +0). */
void fn_1_1D58C(M727MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

/* Bank table: two shuffled index arrays, the s16 animation ids, and the state fields cleared at the end. */
typedef struct M727BankSet_s {
    /* 0x00 */ u8 unk00[0x08];
    /* 0x08 */ void **vtbl;
    /* 0x0C */ u8 unk0C[0x04];
    /* 0x10 */ void *base10;
    /* 0x14 */ s32 mode;
    /* 0x18 */ s32 order6[6];
    /* 0x30 */ s32 order3[3];
    /* 0x3C */ s16 bank[5];
    /* 0x46 */ u8 unk46;
    /* 0x47 */ u8 unk47;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 count;
    /* 0x54 */ M727MODELREC models[3];
    /* 0x5A */ u8 unk5A[0x2];
    /* 0x5C */ M727RAMP ramp[3];
    /* 0x98 */ void *slots[3];
    /* 0xA4 */ s32 unkA4;
    /* 0xA8 */ u8 unkA8;
    /* 0xA9 */ u8 unkA9;
    /* 0xAA */ u8 unkAA;
    /* 0xAB */ u8 unkAB;
    /* 0xAC */ void *objAC[3];
    /* 0xB8 */ u8 unkB8[0x08];
    /* 0xC0 */ void *objC0[3];
    /* 0xCC */ u8 unkCC[0x08];
} M727BANKSET; /* size 0xD4 */

void fn_1_3D74(M727BANKSET *thisP);

extern void __construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count);

typedef struct M727Holder_s {
    /* 0x0 */ M727MODELREC *model;
} M727HOLDER;

M727HOLDER *fn_1_55A4(M727HOLDER *thisP, s16 del);

extern void fn_1_564C(void *thisP);

extern void fn_1_5688(s16 *p);

extern void fn_1_13B20(void **thisP);

extern char *lbl_1_data_184[];

extern char lbl_1_data_178[];

extern u8 lbl_1_data_1E8;

#pragma push
#pragma dont_inline off
/* Model id of a model record. */
static inline s16 M727Model_Id(M727MODELREC *m)
{
    return (s16)m->model; // MATCH HACK
}

/* Slot model of the bank set (owning pointer member, see M727Slot_Reset). */
static inline M727MODELREC *M727Bank_Slot(M727BANKSET *thisP, s32 n)
{
    return (M727MODELREC *)thisP->slots[n];
}

/* slot = new M727MODELREC(dataNum): the old model of the slot is destroyed and freed. `old` is declared first:
   it stands for the delete temporary, which ranks before the new temporary in the target's saved registers. */
static inline void M727Slot_ResetNew(void **h, s32 dataNum)
{
    M727MODELREC *old;
    M727MODELREC *m;
    M727MODELREC *p;

    m = (M727MODELREC *)OpNew(2);
    if (m != 0) {
        m = fn_1_1C530(m, dataNum);
    }
    p = m;
    if (*h != p) {
        old = (M727MODELREC *)*h;
        if (old != 0) {
            if (old != 0) {
                fn_1_1C994(old, -1);
            }
            OpDelete(old);
            (void)old; // MATCH HACK
        }
        *h = p;
    }
}

/* Bank table ctor: builds the model and slot arrays, creates the animations and their banks (5 when mode == 0, else 3), then runs fn_3D74. */
void *fn_1_3944(M727BANKSET *thisP, s32 mode)
{
    s32 i;
    s32 j;

    fn_1_183C4(thisP, 2);
    fn_1_13B20(&thisP->base10);
    thisP->vtbl = (void **)&lbl_1_data_1E8;
    thisP->base10 = (u8 *)&lbl_1_data_1E8 + 0x10;
    thisP->mode = mode;
    __construct_array(thisP->models, (void *)fn_1_5688, (void *)fn_1_27A4, 2, 3);
    __construct_array(thisP->ramp, (void *)fn_1_564C, 0, 0x14, 3);
    __construct_array(thisP->slots, (void *)fn_1_5620, (void *)fn_1_55A4, 4, 3);
    thisP->count = (thisP->mode == 0) ? 5 : 3;
    if (thisP->mode == 0) {
        fn_1_1C574(&thisP->models[0], 0x690003);
        fn_1_1CD70(&thisP->models[0], 3);
        for (j = 0; j < 5; j++) {
            thisP->bank[j] = Hu3DAnimCreate(fn_1_D45C(0x690004), M727Model_Id(&thisP->models[0]), lbl_1_data_184[j]);
            Hu3DAnimBankSet(thisP->bank[j], 0);
        }
        M727Slot_ResetNew(&thisP->slots[0], 0x690005);
        fn_1_1C9DC(M727Bank_Slot(thisP, 0), 0x40000002);
    } else {
        for (i = 0; i < 3; i++) {
            fn_1_1C574(&thisP->models[i], 0x690002);
            thisP->bank[i] = Hu3DAnimCreate(fn_1_D45C(0x690004), M727Model_Id(&thisP->models[i]), lbl_1_data_178);
            Hu3DAnimBankSet(thisP->bank[i], 0);
            M727Slot_ResetNew(&thisP->slots[i], 0x690000 + i + 6);
            fn_1_1C9DC(M727Bank_Slot(thisP, i), 0x40000002);
        }
    }
    fn_1_13C28(&thisP->base10, 0);
    fn_1_13C28(&thisP->base10, (s32)thisP);
    thisP->unk46 = 0;
    thisP->unk4C = 0;
    fn_1_3D74(thisP);
    thisP->unkAA = 0;
    return thisP;
}
#pragma pop

/* Shell dtor: clears the ShellInst pointer, OpDelete when del > 0. */
void *fn_1_1C11C(void *self, s16 del)
{
    if (self != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Registry dtor: clears the lbl_1_bss_7C singleton, OpDelete when del > 0. */
void *fn_1_1A74C(void *self, s16 del)
{
    if (self != 0) {
        lbl_1_bss_7C = NULL;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Holder dtor: clears the lbl_1_bss_C singleton, OpDelete when del > 0. */
void *fn_1_1709C(void *self, s16 del)
{
    if (self != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Hub holder dtor. */
void *fn_1_134C8(void *self, s16 del)
{
    if (self != 0) {
        M727EVHUB *tmp = lbl_1_bss_C0;
        M727EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_C0 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_17358(&hub->queue, 0);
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

                        fn_1_14550((struct M727EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Per-frame: advance the hub clock and fire every queued event that is due. */
void EngineUpdateA(void)
{
    M727EVHUB *tmp = lbl_1_bss_C0;
    M727EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M727VEC *q;

        t = fn_1_1280((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M727QENT *e1 = (M727QENT *)*dp;
            M727QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1369C(hub, (M727EVMSG *)e);
            fn_1_17CC4(q);
        }
    }
}

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M727FunctorV {
public:
    virtual ~M727FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" s32 fn_1_13864(M727FUNCTOR *f, void *arg)
{
    ((M727FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on

#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1438C(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M727CALLER f; \
            M727CALLER g; \
            M727CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_13864; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_14498(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_11A0, (mp)->key); \
        } \
    }
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1369C {
extern "C" void fn_1_14498(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_13864(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A0[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14498(cursor.position);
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
extern "C" __iterator fn_1_1438C(__channel_map *self, const s32 &key);
extern "C" void fn_1_1369C(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1438C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_13864), packet));
            return;
        }
    }
    printf(lbl_1_data_11A0, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_138A4 {
extern "C" void fn_1_14498(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_13864(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17D48(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_C0;
extern "C" const f32 lbl_1_rodata_568;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14498(cursor.position);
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
extern "C" __iterator fn_1_1438C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1438C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_13864), packet));
            return;
        }
    }
    printf(lbl_1_data_11A0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_C0; }
extern "C" void fn_1_138A4(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_568) {
            fn_1_17D48(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

/* Listener base dtor: unregister from every key. */
void fn_1_13B20(void **thisP)
{
    *thisP = (void *)&lbl_1_data_11E8;
    *thisP = (void *)&lbl_1_data_11D8;
}

void *fn_1_13B3C(void *p, s16 del)
{
#define self ((M727FUNCTOR *)p)
    M727EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M727EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_11D8;
        tmp = lbl_1_bss_C0;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M727FUNCTOR *fp;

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
                fn_1_142F0(s, &fp);
                fn_1_14498(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_11E8;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* Register functor f for event key on the hub. */
void fn_1_13C28(void *f, s32 key)
{
    M727EVHUB *hub;
    M727EVHUB *tmp = lbl_1_bss_C0;

    hub = tmp;
    fn_1_13090(&hub->map, key, f);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13C7C {
extern "C" void fn_1_14498(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_13864(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17D48(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_C0;
extern "C" const f32 lbl_1_rodata_568;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14498(cursor.position);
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
extern "C" __iterator fn_1_1438C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1438C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_13864), packet));
            return;
        }
    }
    printf(lbl_1_data_11A0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_C0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_568) {
            fn_1_17D48(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_13C7C(s32 channel, u32 value, void *context, f32 delay)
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
extern "C" void fn_1_14498(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_13864(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17D48(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_C0;
extern "C" const f32 lbl_1_rodata_568;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14498(cursor.position);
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
extern "C" __iterator fn_1_1438C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1438C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_13864), packet));
            return;
        }
    }
    printf(lbl_1_data_11A0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_C0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_568) {
            fn_1_17D48(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13090 {
extern "C" void fn_1_14EC4(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_15564(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_15460(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_15324(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_15564(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_15460(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_14EC4(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_15324(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_16FC0(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_1438C(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_14D30(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_1438C(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_14D30(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_13090(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_16FC0(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15324 {
extern "C" const bool lbl_1_data_11F8;
extern "C" const bool lbl_1_data_11F9;
extern "C" __ptr_set::node *fn_1_157CC(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_15324(__ptr_set *self, const u32 &value)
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
        p = fn_1_157CC(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11F8);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11F9);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15460 {
extern "C" __ptr_set::node *fn_1_15918(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_15460(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_15918(self, other.root());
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_155A4 {
extern "C" __iterator fn_1_155A4(__ptr_set *self, const u32 &key)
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
namespace __fn_1_1568C {
extern "C" char lbl_1_data_1211[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_122B[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_171E4(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1211> __map_lbl_1_data_1211;
extern "C" __map_lbl_1_data_1211::node *fn_1_1568C(__map_lbl_1_data_1211 *self, __map_lbl_1_data_1211::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_122B);
    }
    __map_lbl_1_data_1211::node *added = self->node_alloc().allocate(1);
    fn_1_171E4(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_3260(added, self->root());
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
namespace __fn_1_157CC {
extern "C" char lbl_1_data_1211[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_122B[];
typedef __tree<u32, less<u32>, lbl_1_data_1211> __set_lbl_1_data_1211;
extern "C" __set_lbl_1_data_1211::node *fn_1_157CC(__set_lbl_1_data_1211 *self, __set_lbl_1_data_1211::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_122B);
    }
    __set_lbl_1_data_1211::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_3260(added, self->root());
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
    c = fn_1_172F4(fn_1_14D18(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_15918(dst, (s)->left); \
        fn_1_16090(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_15918(dst, (s)->right); \
        fn_1_16090(&c->right->parent, (u32)c); \
    } \
    fn_1_172C0(fn_1_14D20(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_16034(c, fn_1_16060(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_18388(lbl_1_data_1211); \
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
        M727FUNCTOR **kp = &p->key; \
        fn_1_14D20(dst); \
        kp = fn_1_18380(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_16060(s); \
        fn_1_16008(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
FNNODE *fn_1_15918(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M727FUNCTOR **volatile vb0;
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
    M727FUNCTOR **volatile v80;
    M727FUNCTOR **volatile v7c;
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
    M727FUNCTOR **volatile v50;
    M727FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M727FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M727FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M727FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_1211);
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
            fn_1_18388(lbl_1_data_1211);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_172F4(fn_1_14D18(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_15918(dst, ls1->left);
                fn_1_16090(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_15918(dst, ls1->right);
                fn_1_16090(&c3a->right->parent, (u32)c3a);
            }
            fn_1_172C0(fn_1_14D20(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_16034(c3a, fn_1_16060(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_172F4(fn_1_14D18(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_15918(dst, ls2->left);
                fn_1_16090(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_15918(dst, ls2->right);
                fn_1_16090(&c3b->right->parent, (u32)c3b);
            }
            fn_1_172C0(fn_1_14D20(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_16034(c3b, fn_1_16060(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_14D20(dst);
        if ((v80 = fn_1_18380(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M727FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_16060(s2a);
        v2c = v78 = p2a;
        fn_1_16008(&v78->parent, v0b != 0);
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
            fn_1_18388(lbl_1_data_1211);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_172F4(fn_1_14D18(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_15918(dst, ls3->left);
                fn_1_16090(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_15918(dst, ls3->right);
                fn_1_16090(&c3c->right->parent, (u32)c3c);
            }
            fn_1_172C0(fn_1_14D20(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_16034(c3c, fn_1_16060(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_172F4(fn_1_14D18(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_15918(dst, ls4->left);
                fn_1_16090(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_15918(dst, ls4->right);
                fn_1_16090(&c3d->right->parent, (u32)c3d);
            }
            fn_1_172C0(fn_1_14D20(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_16034(c3d, fn_1_16060(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_14D20(dst);
        if ((v50 = fn_1_18380(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M727FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_16060(s2b);
        v14 = v48 = p2b;
        fn_1_16008(&v48->parent, v0a != 0);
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

void fn_1_16008(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

u8 fn_1_16060(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_160A4 {
extern "C" void fn_1_161E0(__node_base *removed, __node_base *root);
extern "C" void fn_1_160A4(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_161E0(victim, self->root());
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
namespace __fn_1_161E0 {
extern "C" void fn_1_161E0(__node_base *removed, __node_base *root)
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

EVPAIR *fn_1_16FC0(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_15460(dst, set);
    return self;
}

/* Functor base dtor: restores the base vtable. */
void *fn_1_170F8(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_11E8;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_171B8(void *alloc, void *elem)
{
    fn_1_1323C(elem, -1);
}

void fn_1_171E4(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_17238(p, srcv);
    }
}

EVPAIR *fn_1_17238(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_17284(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_17284(FNSET *dst, FNSET *src)
{
    fn_1_15460(dst, src);
    return dst;
}

void fn_1_172C0(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_172F4(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1211);
        fn_800F6464();
    }
    return p;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_173E4 {
extern "C" void fn_1_173E4(__vector<__words<4> > *self)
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
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
/* make_heap. */
/* Sift-down call with the comparator copy. */
static inline void M727HeapAdjust(M727QENT *first, s32 len, s32 hole, M727QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_18294(first, len, hole, val, pc);
}

void fn_1_1810C(M727QENT *first, M727QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M727QENT *pp;
    M727QENT *cr;
    M727QENT *cl;
    s32 ci;
    s32 child;
    M727QENT *cp;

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
                M727QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M727HeapAdjust(first, n, child, &tmp, *cmp);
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
namespace __fn_1_17EC0 {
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
extern "C" void fn_1_17EC0(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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
void fn_1_17FE8(M727QENT *first, M727QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M727QENT t2;
    M727QENT t1;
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
            fn_1_18294(first, n, 0, &t2, pc);
        }
    }
}

#pragma dont_inline on
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
void * fn_1_17DDC(M784PQ *v, u8 *volatile cmp, M784PQ *src)
{
    M784PQ *self2;
    M784QENT **pd;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M784PQ *self;
    M784PQ *srcp;
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
    M784PQ *volatile src2;
    u8 c2;
    u8 al1;
    u8 c1;

    self = v;
    self2 = self;
    srcp = src;
    src2 = srcp;
    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd = &src->data;
    last = *pd + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_17440((M727VEC *)self2, (M727QENT *)first, (M727QENT *)last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1810C((M727QENT *)mfirst, (M727QENT *)mlast, pc2);
    return v;
}

/* pop: pop_heap then drop the last element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17CC4 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17FE8(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_17CC4(__queue *self)
{
    fn_1_17FE8(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* vector<M727QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17440 {
extern "C" char lbl_1_data_11FC[];
extern "C" char lbl_1_data_1211[];
extern "C" void fn_1_17440(__vector<EventEntry, lbl_1_data_1211> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_11FC);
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

/* vector<M727QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_175C0 {
extern "C" char lbl_1_data_1211[];
extern "C" char lbl_1_data_1246[];
extern "C" void fn_1_175C0(__vector<EventEntry, lbl_1_data_1211> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1246);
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
            __vector<EventEntry, lbl_1_data_1211> temporary(self->allocator_ref());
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

/* push: append at the end, then push_heap. */
void fn_1_17D48(M727VEC *qv, M727QENT *volatile ent)
{
#define Q ((M727PQ *)qv)
    M727QENT **pd = &Q->data;
    M727QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M727QENT **pd2;
    M727QENT *last;
    M727QENT **pd3;
    M727QENT *first;

    fn_1_175C0(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_17EC0(first, last, pc);
#undef Q
}

/* adjust_heap (sift down), the comparator is unused. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18294 {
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
extern "C" void fn_1_18294(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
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

/* Print the message and abort (allocation failure). */
void fn_1_18388(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_183C4(void *obj, s32 type)
{
#define o ((M727OBJ *)obj)
    LNODE *self;
    M727REG *reg;
    M727REG *reg2;

    self = (LNODE *)o;
    fn_1_1A958(self);
    o->vtbl = lbl_1_data_1268;
    o->type = type;
    reg = lbl_1_bss_7C;
    reg2 = reg;
    fn_1_18848(reg2, o);
    return obj;
#undef o
}

/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_184A0(void *obj, s16 del)
{
    if (obj != 0) {
        ((M727OBJ *)obj)->vtbl = (void **)lbl_1_data_1268;
        if (obj != 0) {
            fn_1_1A964((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1B654(void *obj, s16 del)
{
    if (obj != 0) {
        ((M727OBJ *)obj)->vtbl = (void **)lbl_1_data_12E0;
        if (obj != 0) {
            fn_1_1A964((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Registry ctor: becomes the singleton, builds the three maps. */
void *fn_1_1850C(void *obj)
{
#define reg ((M727REG *)obj)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M727REG *self;
    REGMAP *m2;
    REGMAP *m3;

    lbl_1_bss_7C = reg;
    self = reg;
    fn_1_19D00((REGMAP *)((void *)((SPRCACHE *)&self->types)), (u8 *)&c1[0], (u8 *)&c1[1]);
    m2 = &reg->pre;
    fn_1_1A300((REGMAP *)((void *)((SPRCACHE *)m2)), (u8 *)&c2[0], (u8 *)&c2[1]);
    m3 = &reg->post;
    fn_1_1A300((REGMAP *)((void *)((SPRCACHE *)m3)), (u8 *)&c3[0], (u8 *)&c3[1]);
    return obj;
#undef reg
}

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1861C {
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
extern "C" void fn_1_14498(const __node_base *&position);
extern "C" void fn_1_1A964(Node *self, s16 mode);
extern "C" void fn_1_19D40(__hook_map *self, void *node);
extern "C" void fn_1_19740(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1861C(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_14498(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1A964(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_19D40(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_19D40(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_19740(&self->groups.entries, self->groups.entries.root());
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
#pragma dont_inline reset

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_18848(M727REG *reg, M727OBJ *obj)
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
    fn_1_192BC(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1A958(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_19BAC(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1AA1C((LNODE *)obj, lst);
}

/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
class M727ObjV {
public:
    void *link[2];
    virtual ~M727ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_18930(void *obj)
{
    ((M727ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18964 {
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
extern "C" __iterator fn_1_19634(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_193C8(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_19634(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_193C8(this, key).second; }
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
extern "C" s32 fn_1_18F1C(s32 category);
extern "C" void fn_1_18930(GameObject *object);
extern "C" void fn_1_1A7A8(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_18964(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_18F1C(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1A7A8(entry.second, fn_1_18930);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Per-frame engine tick: runs fn_1_1B3FC for every type. */
#pragma cplusplus on
/* Member function taking one pointer (the bound update call of the registry loop). */
typedef void (M727Cls::*M727PMF1)(void *);
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M727BOUND ret;
    M727BOUND bc;
    M727BOUND b;
    M727PTMF m3;
    M727PTMF m1;
    M727PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M727REG *volatile t1;
    M727REG *volatile t2;
    M727PTMF *volatile pm3;
    M727BOUND *volatile pb1;
    M727BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M727REG *reg;
    M727BOUND *rb1;
    M727BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M727REG *rg2;
    M727REG *rg3;
    REGPAIR *kr;
    M727REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = lbl_1_bss_7C;
    t2 = t1;
    reg = t2;
    m1 = *(M727PTMF *)&lbl_1_data_1278;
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
        (((M727Cls *)o)->*(*(M727PMF1 *)&bc.mfn))(kr);
        fn_1_14498(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18C80 {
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
extern "C" __iterator fn_1_19634(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_193C8(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_194F0(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1A1AC(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1A1AC(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_19634(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_193C8(this, key).second; }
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
extern "C" void fn_1_18C80(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_194F0(&manager->preUpdate, category);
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

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18D88 {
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
extern "C" __iterator fn_1_19634(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_193C8(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_194F0(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1A1AC(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1A1AC(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_19634(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_193C8(this, key).second; }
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
extern "C" void fn_1_18D88(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_194F0(&manager->postUpdate, category);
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

/* The list head of a type, or NULL. */
typedef struct M782RNode_s {
    /* 0x0 */ struct M782RNode_s *left;
    /* 0x4 */ struct M782RNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ SPRPAIR pair;
} RNODE;

LNODE *fn_1_18E90(s32 key)
{
    M727REG *reg;
    SPRPAIR *pr;
    RNODE *e1;
    M727REG *a;
    M727REG *b;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    RNODE *volatile end;

    a = lbl_1_bss_7C;
    b = a;
    reg = b;
    fn_1_192BC((REGNODE * *)((SPRNODE * *)(&tmp)), (REGMAP *)((struct M782RMap_s *)reg), &key);
    it = tmp;
    e0 = (RNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pr = &it->pair;
    return pr->val;
}

/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18F1C {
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
extern "C" __iterator fn_1_192BC(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_192BC(&entries, key); }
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
extern "C" s32 fn_1_18F1C(s32 category)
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

/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_19010(s32 key, M727INTVEC *out)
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
    M727REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M727REG *reg;
    M727REG *r23;
    REGNODE *e2;
    M727REG *tmp;
    M727REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_7C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_192BC(&found, &reg->types, &keyc);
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

#pragma dont_inline off
/* map::erase(key): returns 1 if the key was present. */

u8 fn_1_194F0(REGMAP *m, s32 *key)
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
    fn_1_1A610(m, &pit->n);
    return 1;
}

#pragma dont_inline reset
/* Unlink and self-link. */
void fn_1_1A9C8(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1A9EC(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n after pos. */
void fn_1_1AA1C(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_1AA4C(LNODE *thisP, LNODE *other)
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

/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1AAD4(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1AB8C(cmp, (LSN *)thisP->next);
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
LSN *fn_1_1B234(LSN *a)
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

#pragma dont_inline reset
#pragma dont_inline off
LSN * fn_1_1AB8C(LSNCMP cmp, LSN *head)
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
    second = fn_1_1B234(first);
    first = fn_1_1AB8C(cmp, first);
    second = fn_1_1AB8C(cmp, second);
    return fn_1_1B288(cmp, first, second);
}
#pragma dont_inline reset

#pragma dont_inline on
LSN *fn_1_1B288(LSNCMP cmp, LSN *a, LSN *b)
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
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_1C418(M727MODELREC *thisP)
{
    if (lbl_1_bss_F0 != 0) {
        fn_1_1C9DC(thisP, 0x4000);
    }
    if (lbl_1_bss_F1 != 0) {
        fn_1_1C9DC(thisP, 0x40000040);
        fn_1_1C9DC(thisP, 0x40000001);
    }
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C494 {
struct OwnedModel {
    s16 model;
};
extern "C" s16 Hu3DModelCreate(void *data);
extern "C" u8 lbl_1_bss_F0;
extern "C" u8 lbl_1_bss_F1;
extern "C" void fn_1_1C9DC(OwnedModel *self, u32 attribute);
inline void applyDefaults(OwnedModel *self)
{
    if (lbl_1_bss_F0) {
        fn_1_1C9DC(self, 0x4000);
    }
    if (lbl_1_bss_F1) {
        fn_1_1C9DC(self, 0x40000040);
        fn_1_1C9DC(self, 0x40000001);
    }
}
extern "C" OwnedModel *fn_1_1C494(OwnedModel *self, void *data)
{
    s16 model = Hu3DModelCreate(data);
    self->model = model;
    applyDefaults(self);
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
namespace __fn_1_1C614 {
struct OwnedModel {
    s16 model;
};
extern "C" s16 Hu3DHookFuncCreate(void *data);
extern "C" u8 lbl_1_bss_F0;
extern "C" u8 lbl_1_bss_F1;
extern "C" void fn_1_1C9DC(OwnedModel *self, u32 attribute);
inline void applyDefaults(OwnedModel *self)
{
    if (lbl_1_bss_F0) {
        fn_1_1C9DC(self, 0x4000);
    }
    if (lbl_1_bss_F1) {
        fn_1_1C9DC(self, 0x40000040);
        fn_1_1C9DC(self, 0x40000001);
    }
}
extern "C" OwnedModel *fn_1_1C614(OwnedModel *self, void *data)
{
    s16 model = Hu3DHookFuncCreate(data);
    self->model = model;
    applyDefaults(self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

M727MODELREC *fn_1_1C530(M727MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1C574(thisP, dataNum);
    return thisP;
}

#pragma push
#pragma dont_inline off
void fn_1_1C574(M727MODELREC *thisP, s32 dataNum)
{
    fn_1_1C994(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1EA14(thisP);
}
#pragma pop

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_1C6B0(s32 n)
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

void (*M726Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
M727MODELREC *fn_1_1C71C(M727MODELREC *thisP, s32 charNo, s32 kind)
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
    if (lbl_1_bss_F0 != 0) {
        fn_1_1C9DC((M727MODELREC *)thisP, 0x4000);
    }
    if (lbl_1_bss_F1 != 0) {
        fn_1_1C9DC((M727MODELREC *)thisP, 0x40000040);
        fn_1_1C9DC((M727MODELREC *)thisP, 0x40000001);
    }
    return thisP;
}

/* Copy constructor: link to the source model. */
#pragma push
#pragma dont_inline off
M727MODELREC *fn_1_1C830(M727MODELREC *thisP, M727MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1EA14(thisP);
    return thisP;
}
#pragma pop

#pragma push
#pragma dont_inline off
M727MODELREC *fn_1_1C8E0(M727MODELREC *thisP, M727MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1EA14(thisP);
    return thisP;
}
#pragma pop

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_1C994(M727MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_1C9DC(M727MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_1CA14(M727MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_1CA4C(M727MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

f32 fn_1_1DA34(M727MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_1DA68(M727MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_1DA9C(M727MODELREC *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_1DAD0(M727MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_1DB04(M727MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_1CA80(M727MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_1CAFC(M727MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_1CB8C(M727MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_1CCA8(M727MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1CB44(M727MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

Vec *fn_1_1CBD4(M727MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_1CC1C(M727MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_1CC6C(M727MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_1CCF0(M727MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_1CD38(M727MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_1D890(M727MODELREC *thisP, f32 lvl)
{
    Hu3DMotionTimeSet(thisP->model, lvl);
}

void fn_1_1D8C8(M727MODELREC *thisP, f32 lvl)
{
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}

void fn_1_1D900(M727MODELREC *thisP, f32 lvl)
{
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
}

void fn_1_1CD70(M727MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_1CDA8(M727MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_1CDE0(M727MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_1CE2C(M727MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_1CE94(M727MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_1CED8(M727MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1CF1C(M727MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_1CF3C(M727MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_1CF5C(M727MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_1CFC4(M727MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M727NODE *fn_1_1D008(M727MODELREC *thisP, const char *name)
{
    M727NODE *obj = (M727NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_1D054(M727MODELREC *thisP, M727VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&out->data;
            void **endp = (void **)*pd + out->count;

            VecInsert((M727INTVEC *)out, (s32 *)endp, 1, (s32 *)((void **)obj));
            i++;
            obj += 1;
        }
    }
}

void fn_1_1D100(M727MODELREC *thisP, M727VEC *out, char *name)
{
    M727VEC tmp;
    M727VEC *a = &tmp;
    M727VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1033C(b, 1, (s32 *)&name);
    fn_1_1D2B8(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D2B8 {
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
extern "C" u32 *fn_1_1E040(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_1E040(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1D2B8(s16 *model, NameList *found, NameList *names)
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

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_1D464(M727MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_1D4C8(M727MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_1D5F4(M727MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_1D658(M727MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_1D6B8(M727MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_1D718(M727MODELREC *thisP, char *objName)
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

void fn_1_1D7AC(M727MODELREC *thisP, char *objName)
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

Vec *fn_1_1D840(M727MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_1D938(M727MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_1D9B0(M727MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_1DB38(M727MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_1DC40(M727MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_1DCE0(M727MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_1DD48(M727MODELREC *thisP)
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

u8 fn_1_1DE70(M727MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_1DF14(M727MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_1DF54(M727MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_1DFC4(M727MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

#pragma dont_inline off
void **fn_1_1E040(M727VEC *v, void **it)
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
/* init_genrand. */
void fn_1_1F0CC(M727MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_1F140(M727MT *r, u32 *key, u32 len)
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
u32 fn_1_1F304(M727MT *r)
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

/* genrand_int31: the tempered word >> 1. */
u32 fn_1_1F490(M727MT *r)
{
    return fn_1_20904(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_1F628(M727MT *r)
{
    return fn_1_20904(r) * 2.3283064e-10f;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_1F7EC(M727MT *r)
{
    return fn_1_20904(r) * 2.3283064e-10f;
}

f32 fn_1_1F9B0(M727MT *r)
{
    return (0.5f + fn_1_20904(r)) * 2.3283064e-10f;
}

f64 fn_1_1FB84(M727MT *r)
{
    u32 a = fn_1_20904(r) >> 5;
    u32 b = fn_1_20904(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_1FEFC(M727MT *r)
{
    u32 v = fn_1_20904(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
#define CHROBJ ((M727CHROBJ *)p)
void *fn_1_200CC(void *p, s32 slot, s32 arg)
{
    fn_1_2018C(CHROBJ, slot);
    fn_1_11AE0(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void *fn_1_20134(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_11C7C(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

static s16 fn_1_201FC(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

s16 fn_1_20218(void *p)
{
    return ((s16 *)&GwPlayerConf[CHROBJ->slot])[3];
}

s32 fn_1_20234(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

s32 fn_1_20194(void *p)
{
    s32 pad;

    if ((u8)fn_1_20234(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
s32 fn_1_20260(void *p)
{
    return *(s16 *)((u8 *)&GwPlayerConf[CHROBJ->slot] + 0x4);
}

void fn_1_2027C(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1398 != 0) {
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
s32 fn_1_2034C(void)
{
    M727S16VEC v;
    M727S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M727S16VEC *pv;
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
    fn_1_21124(pv2, 4, &lbl_1_data_139A);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_21220(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_790[(s16)pad]) != 0) {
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

#pragma dont_inline off
u16 fn_1_20624(void *p)
{
    s32 com;
    s32 t;
    s32 idx;
    s32 pad;
    u16 v;

    com = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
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

#pragma push
#pragma dont_inline on
u16 fn_1_206D4(void *p)
{
    s32 com;
    s32 t;
    s32 idx;
    s32 pad;
    u16 v;

    com = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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
#pragma pop

u16 fn_1_20784(void *p)
{
    s32 com;
    s32 t;
    s32 idx;
    s32 pad;
    u16 v;

    com = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

f32 fn_1_20834(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

f32 fn_1_208FC(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

f32 fn_1_209C4(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

f32 fn_1_20A8C(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

f32 fn_1_20B54(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

f32 fn_1_20C1C(void *p)
{
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

u8 fn_1_20CE4(void *p)
{
    s32 com;
    s32 pad;
    s32 t;
    s32 idx;
    u8 v;

    com = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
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

u8 fn_1_20D90(void *p)
{
    s32 com;
    s32 pad;
    s32 t;
    s32 idx;
    u8 v;

    com = GwPlayerConf[((M727CHROBJ *)p)->slot].iscom != 0;
    if ((u8)com) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M727CHROBJ *)p)->slot].padNo;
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

u8 fn_1_20E3C(void *p)
{
    s32 pad;
    s32 inner;
    u8 v;
    s32 isCom;
    s32 ret;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        inner = -1;
    } else {
        inner = GwPlayerConf[CHROBJ->slot].padNo;
    }
    ret = inner;
    pad = ret;
    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[pad];
    }
    return v;
}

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
} M727CHR;

static s32 M783_ChrIsCom(M727CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M727CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_20EE8(M727CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_20F94(M727CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

#pragma dont_inline on
f32 fn_1_21040(M727CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

/* vector<s16>(n, value). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_21124 {
extern "C" char lbl_1_data_13B1[];
extern "C" char lbl_1_data_139C[];
extern "C" void fn_1_21124(__vector<u16, lbl_1_data_13B1> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_139C);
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
/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_21220 {
extern "C" char lbl_1_data_13B1[];
extern "C" char lbl_1_data_13CB[];
extern "C" void fn_1_21220(__vector<u16, lbl_1_data_13B1> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_13CB);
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
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void RandSeed(u32 seed)
{
    fn_1_1F0CC(&lbl_1_bss_F8, seed);
}

s32 RandNext(void)
{
    return fn_1_1F490(&lbl_1_bss_F8);
}

s32 fn_1_21684(void)
{
    extern s32 fn_1_1FEFC(void *obj);

    return fn_1_1FEFC(&lbl_1_bss_F8);
}

/* Random integer in 0..n-1 (0 when n == 0). */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_1F490(&lbl_1_bss_F8) % n;
    }
    return r;
}

f32 fn_1_216AC(f32 scale)
{
    return scale * fn_1_1FB84(&lbl_1_bss_F8);
}

/* Random float in [a, b). */
f32 fn_1_216E4(f32 a, f32 b)
{
    return a + (b - a) * fn_1_1F628(&lbl_1_bss_F8);
}

void fn_1_21734(void)
{
    fn_1_1F0CC(&lbl_1_bss_F8, 5489);
}

#pragma dont_inline reset
#pragma push
#pragma dont_inline on
f32 fn_1_3830(M727RAMP *r)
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
#pragma pop

#pragma dont_inline on
/* Ramp init: `total` steps from a to b (total 0 means b right away). */
void fn_1_124C(M727RAMP *r, s32 total, f32 a, f32 b)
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

/* Collects every flagged node whose value equals id into the vector. */
void fn_1_118A4(M727INTVEC *vec, s32 id)
{
    M727BITNODE *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_B8;
    while (n != 0) {
        if (n->flagA && n->value == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

#pragma dont_inline off
/* Registers an object and its destructor in the cleanup list (bss_170), newest first. */
void fn_1_E124(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_B0;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_B0 = regmem;
}

#pragma dont_inline on
/* Ramp: restart from the current value to `to` over `total` frames. */
void fn_1_1208(M727RAMP *r, f32 a, s32 b)
{
    void fn_1_124C(M727RAMP *r, f32 v, f32 a, s32 b);

    fn_1_124C(r, r->value, a, b);
}

#define M727_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }
/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_150. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_9918 {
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
extern "C" void fn_1_A380(s32 *first, s32 *last);
extern "C" void fn_1_9B7C(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_9C6C(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_9F98(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_98;
extern "C" s8 lbl_1_bss_9C;
extern "C" void fn_1_9918(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_A380(first, last);
            return;
        }
        if (!lbl_1_bss_9C) { /* the static sample offset is set on the first use */
            lbl_1_bss_98 = -4;
            lbl_1_bss_9C = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_98 % 5);
        if (++lbl_1_bss_98 >= 5) {
            lbl_1_bss_98 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_98 % cycle);
        if (++lbl_1_bss_98 >= 5) {
            lbl_1_bss_98 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_9B7C(left, right, pivot);
        sort_less before;
        left = fn_1_9C6C(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_9F98(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_9918(first, left);
            first = left;
        } else {
            fn_1_9918(left, last);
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
void fn_1_9B7C(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M727_SWAP(a, b);
        } else {
            if (*b < *a) {
                M727_SWAP(a, b);
            }
            if ((u8)ac) {
                M727_SWAP(b, c);
            } else {
                M727_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_9C6C {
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
extern "C" s32 *fn_1_9C6C(s32 *first, s32 *last, const before_pivot &pred)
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
namespace __fn_1_9F98 {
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
extern "C" s32 *fn_1_9F98(s32 *first, s32 *last, const not_after_pivot &pred)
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
void fn_1_A380(s32 *first, s32 *last)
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
                M727_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Sorts the 8 board slots by group (slot | grp << 16), then keeps only the slot numbers. */
void fn_1_985C(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9918(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* Links a bit node at the head of the list (bss_178). */
void fn_1_11A24(M727BITNODE *n)
{
    n->next = lbl_1_bss_B8;
    lbl_1_bss_B8 = n;
}

/* Bit node ctor: value, both flags set, linked into the list, weight from rodata. */
M727BITNODE *fn_1_115BC(M727BITNODE *n, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    fn_1_11A24(n);
    n->radius = lbl_1_rodata_4A8;
    return n;
}

/* Point dtor: unregisters from the registry. */
void fn_1_11834(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

void *fn_1_11850(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_11A44(thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void fn_1_FC0()
{
    fn_1_1B4C8();
}

/* Player order by group: ids sorted by (group << 16 | id), keeps the low 3 bits (the ids). */
void fn_1_9514(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9918(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */
void fn_1_95C8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9918(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same for the 4 players, keeps the first 2. */
#pragma push
#pragma dont_inline on /* only caller is fn_1_13C, by bl */
void fn_1_96A4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9918(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}
#pragma pop

/* Same for the 4 players, keeps the first 2. */
void fn_1_9780(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_9918(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Runs and unlinks every registered cleanup (newest first). */
void fn_1_E14C(void)
{
    M727CLEANNODE *n;

    while ((n = (M727CLEANNODE *)lbl_1_bss_B0) != 0) {
        lbl_1_bss_B0 = n->next;
        n->dtor(n->obj, -1);
    }
}

#pragma dont_inline on
/* Bit node copy: position, radius, value and flags of another node. */
void fn_1_117A8(M727BITNODE *n, M727BITNODE *o)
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
M727BITNODE *fn_1_11634(M727BITNODE *n, M727BITNODE *o)
{
    fn_1_117A8(n, o);
    fn_1_11A24(n);
    return n;
}

/* Bit node ctor from a position and radius (4 floats). */
M727BITNODE *fn_1_11678(M727BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    n->radius = ((f32 *)p)[3];
    fn_1_11A24(n);
    return n;
}

/* Bit node ctor from a position (default radius). */
M727BITNODE *fn_1_1170C(M727BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    fn_1_11A24(n);
    n->radius = lbl_1_rodata_4A8;
    return n;
}

/* Copies position and radius. */
void fn_1_11810(M727BITNODE *n, M727BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
}

/* Appends every flagged node of the list (bss_178) with the given value to a vector of node pointers. */
void fn_1_11964(M727INTVEC *vec, s32 value)
{
    M727BITNODE *cur = lbl_1_bss_B8;

    while (cur != 0) {
        if (cur->flagB && cur->value == value) {
            s32 **pd = &vec->data;
            s32 *end = *pd + vec->count;

            VecInsert(vec, end, 1, (s32 *)&cur);
        }
        cur = cur->next;
    }
}

#pragma dont_inline reset
/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
#pragma push
#pragma dont_inline off
f32 fn_1_1C1FC(f64 a, f64 b)
{
    s32 ia = M727_AngToFix(a);
    s32 ib = M727_AngToFix(b);
    s32 d = M727_FixDiff(ia, ib);

    return M727_FixToAng(d);
}
#pragma pop

/* Angle difference a - b clamped to +-limit. */
#pragma push
#pragma dont_inline off
f64 fn_1_1C2B4(f64 a, f64 b, f64 limit)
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
#pragma pop

struct M727Scene_s;
struct M727Scene_s;
typedef struct M727ModelHolder_s {
    /* 0x0 */ M727MODELREC *rec;
} M727MODELHOLDER;
typedef struct M727Scene_s {
    /* 0x00 */ M727OBJ obj;
    /* 0x10 */ void *listener;
    /* 0x14 */ u8 pad14[0x54 - 0x14];
    /* 0x54 */ M727MODELREC rec[3];
    /* 0x5A */ u8 pad5A[0x98 - 0x5A];
    /* 0x98 */ M727MODELHOLDER *holder[3];
    /* 0xA4 */ u8 padA4[0xAA - 0xA4];
    /* 0xAA */ u8 blink;
} M727SCENE;
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
#pragma push
#pragma dont_inline on
M727SCENE *fn_1_3C7C(M727SCENE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)((u8 *)&lbl_1_data_1E8);
        thisP->listener = ((u8 *)&lbl_1_data_1E8) + 0x10;
        __destroy_arr(thisP->holder, fn_1_55A4, sizeof(M727MODELHOLDER), 3);
        __destroy_arr(thisP->rec, fn_1_27A4, sizeof(M727MODELREC), 3);
        fn_1_13B3C(&thisP->listener, 0);
        fn_1_184A0(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma pop
void fn_1_3D2C(void *obj, s32 val, s32 idx)
{
    if (*(s32 *)((u8 *)obj + 0x14) == 0) {
        *(s32 *)((u8 *)obj + 0xAC) = val;
    } else {
        *(s32 *)((u8 *)obj + (idx << 2) + 0xAC) = val;
    }
}

void fn_1_3D50(u8 *obj, s32 v, s32 idx)
{
    if (*(s32 *)(obj + 0x14) == 0) {
        *(s32 *)(obj + 0xC0) = v;
    } else {
        *(s32 *)(obj + idx * 4 + 0xC0) = v;
    }
}

void *fn_1_3F54(void *obj)
{
    if (*(s32 *)((u8 *)obj + 0x14) == 0) {
        return 0;
    }
    return *(void **)((u8 *)obj + (*(s32 *)((u8 *)obj + 0x48) << 2) + 0x30);
}

s32 fn_1_3F7C(void *obj)
{
    if (*(s32 *)((u8 *)obj + 0x14) == 0) {
        return *(s32 *)((u8 *)obj + 0x48);
    }
    return *(s32 *)((u8 *)obj + (*(s32 *)((u8 *)obj + 0x48) << 2) + 0x30);
}

void fn_1_5620(void *p)
{
    fn_1_5680(p, 0);
}

/* Sets the ramp (at this) to t with mode 0. */
void *fn_1_5694(void *thisP, f32 t)
{
    fn_1_1208((M727RAMP *)thisP, t, 0);
    return thisP;
}

#pragma dont_inline on
/* State: snap to the goal view. */
void fn_1_564C(void *thisP)
{
    fn_1_5694(thisP, 0.0f);
}

#pragma dont_inline reset

#pragma dont_inline on
/* Model with a cache of joint motions (key -> motion id): ctor from a model id. */
M727MODEL2 *fn_1_1E0D0(M727MODEL2 *m, u32 id)
{
    fn_1_1C530(&m->m, id);
    {
        M727VECV *m1 = &m->motions;
        M727VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

void *fn_1_1E260(M727MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_1EFE4(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_1C994(&m->m, -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Loads the joint motion data for key and caches it. */
void fn_1_1E2EC(M727MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M727MOTENT *pos;
    M727MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M727MOTENT *)*pd + c->motions.count;
    fn_1_1E9AC((M727VEC *)&c->motions, pos, 1, &ent);
}

/* Same for a list of keys. */
typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M737MODELREC;

typedef struct M737Char_s {
    /* 0x00 */ M737MODELREC m;
    /* 0x04 */ M737VEC motions;
} M737CHAR;

void fn_1_1E388(M737CHAR *c, const u32 *keys, s32 n)
{
    const u32 *end = keys + n;
    const u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M737MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M737MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M737MOTENT *)*pd + c->motions.count;
        fn_1_1E9AC((M727VEC *)(&c->motions), (void *)pos, 1, (void *)(&ent));
    }
}

/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_1E44C(M730CHAR *c, u32 key, u32 attr)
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

    e0 = (s16)(u32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(u32)c->model;
        t = (s16)(u32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(u32)t;
    mot = fn_1_1E830((struct M727Char_s *)((M730MODEL2 *)c), key);
    if (mot != cur) {
        e1 = (s16)(u32)c->model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(u32)c->model;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_718);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1CA14((M727MODELREC *)((M730MODELREC *)((M730CHAR *)c)), resetBits);
        fn_1_1C9DC((M727MODELREC *)((void *)((M730CHAR *)c)), setBits);
    }
}

/* Blends into the cached motion for key unless it is already current or being shifted to. */
void fn_1_1E540(M720MODELREC *c, s32 key, f32 a, f32 b, s32 flags)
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
    mot = fn_1_1E830((struct M727Char_s *)c, key);
    if (mot != target) {
        fn_1_1C9DC((M727MODELREC *)((M720MODELREC *)c), 0x40000002);
        e3 = (s16)(s32)c->model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->model;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_718);
    }
}

void fn_1_1E654(M727MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_1E830(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_718);
}

void fn_1_1E6CC(M727MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_1E830(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_718);
    fn_1_1CA14(&c->m, 0x400001C0);
    fn_1_1C9DC(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_1D900(&c->m, fn_1_1DB04(&c->m));
    }
}

/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
typedef struct ModelRec_s {
    /* 0x0 */ s16 model;
} MODELREC;

s32 fn_1_1E7D8(MODELREC *volatile thisP)
{
    s16 id = (s16)thisP->model;

    return Hu3DMotionShiftIDGet(id) < 0;
}


typedef struct M727Flag10_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
} M727FLAG10;

/* ===== Prototypes of the trivial functions below ===== */
void fn_1_A50();
void fn_1_2118();
void fn_1_211C();
void fn_1_27A0();
void * fn_1_3064(void *a0);
void * fn_1_306C(void *a);
void fn_1_3910(void *a);
void fn_1_3914(void *a);
void fn_1_3940(void *alloc, void *p);
void fn_1_6788(void *thisP);
void fn_1_68C4();
void fn_1_6DA0();
void fn_1_6E30();
void fn_1_6E34();
void fn_1_6EDC();
void fn_1_6EE0();
void fn_1_6F3C();
void fn_1_6F40();
void * fn_1_7694(void *a0);
void * fn_1_769C(void *a);
void fn_1_7890(void *a);
void fn_1_7894(void *a);
void fn_1_78C0(void *alloc, void *p);
void fn_1_8874();
void fn_1_8974();
void fn_1_8A64();
void * fn_1_92D0(void *a0);
void * fn_1_92D8(void *a);
void fn_1_94E0(void *a);
void fn_1_94E4(void *a);
void fn_1_9510(void *alloc, void *p);
void fn_1_A89C();
void * fn_1_DD90(SPRCACHE *m);
void * fn_1_DD98(void *a);
void fn_1_DFA0(void *a);
void fn_1_DFA4(void *a);
void fn_1_DFD0(void *alloc, void *p);
void fn_1_12C98();
void fn_1_12C9C();
void fn_1_12D04();
void * fn_1_14D18(void *p);
void * fn_1_14D20(void *p);
void * fn_1_14D24(void *a0);
void * fn_1_14D2C(void *p);
void fn_1_17150(void *p);
void fn_1_17154(void *p);
void * fn_1_17158(void *p);
void fn_1_1715C(void *p);
void fn_1_17160(void *p);
void fn_1_1718C(void *alloc, void *elem);
void * fn_1_19BA0(void *a0);
void * fn_1_19BA8(void *a);
void * fn_1_1A1A0(SPRCACHE *m);
void * fn_1_1A1A8(void *a);
void fn_1_1A8F0(void *a);
void fn_1_1A8F4(void *a);
void fn_1_1A8F8(void *a);
void fn_1_1A8FC(void *a);
void fn_1_1A928(void *alloc, void *p);
void fn_1_1A954(void *alloc, void *p);
void fn_1_1B650();
void fn_1_1C058();
void fn_1_1C1F8();
f32 fn_1_1280(f32 x);
void fn_1_5680(void *p, s32 v);
void fn_1_5688(s16 *p);
void fn_1_65D4(u8 *p);
void fn_1_81A4(void);
f32 fn_1_94CC(f32 x);
void fn_1_11A80(M727FLAG10 *p, u32 v);
void fn_1_11A90(M727FLAG10 *p);
void fn_1_11AA4(M727FLAG10 *p);
void fn_1_11AB8(M727FLAG10 *p);
void fn_1_11ACC(M727FLAG10 *p);
typedef struct M726MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M726MOTENT;

u32 fn_1_12358(M726MOTENT *e, u32 key);
void fn_1_16090(u32 *p, u32 v);
void *fn_1_18380(s32 size, void *p);
void fn_1_1A958(LNODE *head);
s32 fn_1_1B590(void);
void fn_1_1B938(void);
void fn_1_1E018(void);
void fn_1_1E02C(void);
u32 fn_1_1E81C(M726MOTENT *e, u32 key);
typedef struct M727Bind_s {
    /* 0x0 */ u8 (*fn)(M727MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M727BIND;
#pragma optimization_level 0
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E830 {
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

extern "C" void fn_1_1E9AC(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_1E81C(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_1E9AC(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_1E830(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_1E81C), dataNum));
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
#pragma optimization_level reset
void fn_1_2018C(M727CHROBJ *o, s32 slot);
void fn_1_21090(u8 v);

/* ===== More library and game classes ===== */


/* ===== More library and game classes ===== */

void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (ShellNoFade == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *a;
        GAMESHELL *b = ShellInst;

        a = b;
        GameShell_IsFinal(a);
    }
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
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off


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


#define GAME_FLAG_BATTLE_MG 0x10010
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


/* ===== Game object ===== */

extern u8 lbl_1_data_10[];
extern f32 lbl_1_bss_48;
extern s32 lbl_1_bss_70;
void fn_1_1B458(void);
extern void ThreadResume(void *thread, s32 arg);
void fn_1_80BC(void);
void fn_1_A54(M727GAME *volatile thisP)
{
    ThreadResume(thisP->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
    fn_1_1B458();
    lbl_1_bss_48 = fn_1_1280((f32)(lbl_1_bss_70 = lbl_1_bss_70 + 1));
    fn_1_80BC();
}
extern u8 lbl_1_bss_4C;

extern void *fn_1_24BB8(void *thread, u32 stackSize);
void fn_1_13B20(void **thisP);
extern s32 lbl_1_bss_28[4];
extern void *lbl_1_bss_38[4];
extern void *lbl_1_bss_50[2];
extern void *lbl_1_bss_60[4];
extern char lbl_1_data_0[];
extern char lbl_1_data_5[];
extern char lbl_1_data_A[];
extern f32 lbl_1_rodata_28;
extern struct M727Ent_s *fn_1_56E4(struct M727Ent_s *self, struct M727CharObj_s *model, Mtx mtx);
extern struct M727SlotObj_s *fn_1_1558(struct M727SlotObj_s *self, Vec *a, Vec *b);
extern void fn_1_1D55C(M727MODELREC *thisP);
extern void fn_1_1DEB4(M727MODELREC *thisP);

/* World object (OpNew 0xA8): the registry base, hub holder, camera-side object, two model recs and two bank tables. */
typedef struct M727World_s {
    /* 0x00 */ M727REG reg;
    /* 0x30 */ u8 hub[0x4];
    /* 0x34 */ u8 cam[0x68];
    /* 0x9C */ M727MODELREC model9C;
    /* 0x9E */ M727MODELREC model9E;
    /* 0xA0 */ M727BANKSET *bank0;
    /* 0xA4 */ M727BANKSET *bank1;
} M727WORLD; /* size 0xA8 */

#pragma push
#pragma dont_inline off
/* Sets a named node of the model to the matrix of another model. */
void fn_1_FC(M727MODELREC *volatile rec, char *volatile name, M727MODELREC *volatile src)
{
    fn_1_1CFC4(rec, name, *fn_1_1CF3C(src));
}

#pragma cplusplus on
/* C++ view of M727CTRL: two list links, then the vtable; its destructor is virtual. */
class M727CtrlV {
public:
    void *link[2];
    virtual ~M727CtrlV();
};
/* Owning pointer members of the world (bank0 / bank1): get, and reset (deletes the old object). */
static inline M727BANKSET *M727Hold_Get(M727BANKSET **h)
{
    return *h;
}

static inline void M727Hold_Reset(M727BANKSET **h, M727BANKSET *obj)
{
    M727BANKSET *p = obj;

    if (*h != p) {
        delete (M727CtrlV *)*h;
        *h = p;
    }
}

static inline M727MODELREC *M727Bank_Model(M727BANKSET *b, s32 n)
{
    return &b->models[n];
}

static inline void M727BitNode_SetRadius(M727BITNODE *n, f32 r)
{
    n->radius = r;
}

/* World ctor: registry, hub, camera, two models, two bank tables (mode 0 and 1), name matrices, bit nodes and the
 * per-slot objects, then the bank slot wiring and shuffle. */
extern "C" int sprintf(char *s, const char *format, ...);


extern "C" void *fn_1_13C(M727WORLD *self)
{
    s32 i;
    s32 j;
    M727BANKSET *nb0;
    M727BANKSET *nb1;
    void *a;
    void *ent;
    M727BITNODE *nn;
    void *slot;
    M727BITNODE *node;
    Mtx mtx;
    char name1[16];
    Vec pos78;
    Vec pos6C;
    char name2[8];
    M727HOLDER chr;

    fn_1_1850C(self);
    fn_1_133F4(&self->hub);
    fn_1_131C((M727OBJ *)self->cam);
    fn_1_1C530(&self->model9C, 0x690000);
    fn_1_1C530(&self->model9E, 0x690001);
    self->bank0 = 0;
    self->bank1 = 0;
    RandSeed(OSGetTick());
    fn_1_D250();
    fn_1_1C9DC(&self->model9C, 0xC0000001);
    fn_1_1DEB4(&self->model9C);
    fn_1_1D55C(&self->model9C);

    nb0 = (M727BANKSET *)OpNew(sizeof(M727BANKSET));
    if (nb0 != 0) {
        nb0 = (M727BANKSET *)fn_1_3944(nb0, 0);
    }
    M727Hold_Reset(&self->bank0, nb0);
    nb1 = (M727BANKSET *)OpNew(sizeof(M727BANKSET));
    if (nb1 != 0) {
        nb1 = (M727BANKSET *)fn_1_3944(nb1, 1);
    }
    M727Hold_Reset(&self->bank1, nb1);

    lbl_1_bss_50[0] = M727Hold_Get(&self->bank0);
    lbl_1_bss_50[1] = M727Hold_Get(&self->bank1);

    for (i = 0; i < 6; i++) {
        sprintf(name1, lbl_1_data_0, i + 1);
        if (i < 3) {
            if (i == 0) {
                fn_1_FC(&self->model9E, name1, M727Bank_Model(M727Hold_Get(&self->bank0), i));
            }
        } else {
            fn_1_FC(&self->model9E, name1, M727Bank_Model(M727Hold_Get(&self->bank1), i - 3));
        }
    }

    fn_1_96A4(lbl_1_bss_28);
    for (j = 0; j < 4; j++) {
        {
            s32 pl = lbl_1_bss_28[j];

            a = OpNew(0x18);
            if (a != 0) {
                a = fn_1_200CC(a, pl, 2);
            }
        }
        chr.model = (M727MODELREC *)a;
        sprintf(name2, lbl_1_data_5, j + 1);
        fn_1_1CFC4(&self->model9E, name2, mtx);
        ent = OpNew(0x68);
        if (ent != 0) {
            ent = fn_1_56E4((struct M727Ent_s *)ent, (struct M727CharObj_s *)chr.model, mtx);
        }
        lbl_1_bss_38[j] = ent;
        pos78.x = mtx[0][3];
        pos78.y = mtx[1][3];
        pos78.z = mtx[2][3];

        nn = (M727BITNODE *)OpNew(0x1C);
        if (nn != 0) {
            nn = fn_1_115BC(nn, 0);
        }
        node = nn;
        M727BitNode_SetRadius(node, lbl_1_rodata_28);
        fn_1_11834(&node->pos, &pos78);

        sprintf(name2, lbl_1_data_A, j + 1);
        fn_1_1CFC4(&self->model9E, name2, mtx);
        pos6C.x = mtx[0][3];
        pos6C.y = mtx[1][3];
        pos6C.z = mtx[2][3];
        slot = OpNew(0xB8);
        if (slot != 0) {
            slot = fn_1_1558((struct M727SlotObj_s *)slot, &pos6C, &pos78);
        }
        lbl_1_bss_60[j] = slot;
    }

    fn_1_3D2C(M727Hold_Get(&self->bank0), (s32)lbl_1_bss_38[0], 0);
    fn_1_3D2C(M727Hold_Get(&self->bank1), (s32)lbl_1_bss_38[1], 0);
    fn_1_3D2C(M727Hold_Get(&self->bank1), (s32)lbl_1_bss_38[2], 1);
    fn_1_3D2C(M727Hold_Get(&self->bank1), (s32)lbl_1_bss_38[3], 2);
    fn_1_3D50((u8 *)M727Hold_Get(&self->bank0), (s32)lbl_1_bss_60[0], 0);
    fn_1_3D50((u8 *)M727Hold_Get(&self->bank1), (s32)lbl_1_bss_60[1], 0);
    fn_1_3D50((u8 *)M727Hold_Get(&self->bank1), (s32)lbl_1_bss_60[2], 1);
    fn_1_3D50((u8 *)M727Hold_Get(&self->bank1), (s32)lbl_1_bss_60[3], 2);
    fn_1_3D74(M727Hold_Get(&self->bank0));
    fn_1_3D74(M727Hold_Get(&self->bank1));
    return self;
}
#pragma pop
#pragma cplusplus reset
extern M727GAMETIMER *fn_1_25260(M727GAMETIMER *t, s32 kind);
/* Score box wrapper (same layout as the copy in mid.c). */
typedef struct M727ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 id;
    /* 0x08 */ s32 num;
    /* 0x0C */ s32 width;
    /* 0x10 */ s32 height;
    /* 0x14 */ s32 left;
    /* 0x18 */ s32 right;
    /* 0x1C */ s32 top;
    /* 0x20 */ s32 bottom;
    /* 0x24 */ f32 posX;
    /* 0x28 */ f32 posY;
} M727SCOREBOX; /* size 0x2C */

extern M727SCOREBOX *fn_1_24194(M727SCOREBOX *b, s32 w, s32 h);
extern void fn_1_24A38(M727SCOREBOX *b, s32 unused);
extern void fn_1_24A78(M727SCOREBOX *b, f32 tp);
extern void fn_1_24680(M727SCOREBOX *b, f32 x, f32 y);
extern f32 fn_1_244E4(M727SCOREBOX *b);
extern f32 fn_1_244EC(M727SCOREBOX *b);
extern f32 fn_1_245B8(M727SCOREBOX *b);

extern M727SCOREBOX *lbl_1_bss_58[2];
extern MGSCORE *lbl_1_bss_8C[2];
extern HUSPR_GROUPID lbl_1_bss_94[2];
extern u8 lbl_1_bss_88;
extern f32 lbl_1_rodata_238;
extern f32 lbl_1_rodata_23C;
extern f32 lbl_1_rodata_240;
extern f32 lbl_1_rodata_244;
extern f32 lbl_1_rodata_248;
extern f32 lbl_1_rodata_24C;

/* Builds the two score boxes and the two MgScore displays with their sprite groups, then clears bss_88. */
void fn_1_7C68(void)
{
    M727SCOREBOX *b0;
    M727SCOREBOX *b1;
    HUSPR_GROUPID grp;
    f32 y;
    s32 i;

    b0 = OpNew(sizeof(M727SCOREBOX));
    if (b0 != 0) {
        b0 = fn_1_24194(b0, 0x50, 0x20);
    }
    lbl_1_bss_58[0] = b0;
    b1 = OpNew(sizeof(M727SCOREBOX));
    if (b1 != 0) {
        b1 = fn_1_24194(b1, 0x50, 0x20);
    }
    lbl_1_bss_58[1] = b1;
    fn_1_24A38(lbl_1_bss_58[0], 0);
    fn_1_24A38(lbl_1_bss_58[1], 1);
    fn_1_24680(lbl_1_bss_58[0], lbl_1_rodata_238, lbl_1_rodata_238);
    fn_1_24680(lbl_1_bss_58[1], lbl_1_rodata_23C, lbl_1_rodata_238);
    fn_1_24A78(lbl_1_bss_58[0], lbl_1_rodata_240);
    fn_1_24A78(lbl_1_bss_58[1], lbl_1_rodata_240);

    for (i = 0; i < 2; i++) {
        lbl_1_bss_8C[i] = MgScoreInit(0xBA001A);
        lbl_1_bss_8C[i]->dispLeadZeroF = 1;
        MgScoreDigitNumSet(lbl_1_bss_8C[i], 2);
        MgScoreDispOff(lbl_1_bss_8C[i]);
        MgScoreColorSet(lbl_1_bss_8C[i], 0xFF, 0xD8, 0x15);
        y = fn_1_244E4(lbl_1_bss_58[i]);
        MgScorePosSet(lbl_1_bss_8C[i], fn_1_245B8(lbl_1_bss_58[i]) - lbl_1_rodata_244, y);

        grp = HuSprGrpCreate(2);
        lbl_1_bss_94[i] = grp;
        HuSprGrpMemberSet(grp, 0, HuSprCreate(fn_1_D45C(0x69000F), 0x5A, 0));
        HuSprGrpMemberSet(grp, 1, HuSprCreate(fn_1_D45C(0xBA001A), 0x5A, 0xF));

        y = fn_1_244E4(lbl_1_bss_58[i]);
        HuSprPosSet(grp, 0, lbl_1_rodata_248 + fn_1_244EC(lbl_1_bss_58[i]), y);
        y = fn_1_244E4(lbl_1_bss_58[i]);
        HuSprPosSet(grp, 1, lbl_1_rodata_24C + (lbl_1_rodata_248 + fn_1_244EC(lbl_1_bss_58[i])), y);
        HuSprGrpTPLvlSet(grp, lbl_1_rodata_240);
    }
    lbl_1_bss_88 = 0;
}

/* Game object constructor: shell, thread (0x8000 byte stack), listener, two ramps, the world and the timer. */
M727GAME *fn_1_678(M727GAME *thisP)
{
    void *world;
    void *world2;

    GameShell_ctor(&thisP->shell);
    fn_1_24BB8(thisP->thread, 0x8000);
    fn_1_13B20(&thisP->listener);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_10;
    *(void **)thisP->thread = lbl_1_data_10 + 0x18;
    thisP->listener = lbl_1_data_10 + 0x28;
    fn_1_1208(&thisP->ramp36C, 0.0f, 0);
    fn_1_1208(&thisP->ramp380, 0.0f, 0);
    world = OpNew(0xA8);
    if (world != 0) {
        world = fn_1_13C((M727WORLD *)world);
    }
    world2 = world;
    thisP->world = world2;
    fn_1_25260(&thisP->timer, 0);
    lbl_1_bss_48 = 0.0f;
    lbl_1_bss_70 = 0;
    lbl_1_bss_4C = 0;
    fn_1_D250();
    fn_1_7C68();
    return thisP;
}

/* Sets a named node of the model to the matrix of another model. */
f64 SecToFramesF(f64 sec)
{
    extern f64 lbl_1_rodata_20;

    return lbl_1_rodata_20 * sec;
}

s32 SecToFrames(s32 sec)
{
    return sec * 60;
}


#pragma dont_inline on
#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_2C04(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2C04(m, (c)->right); \
    } \
    fn_1_306C(m); \
    fn_1_3940(m, &(c)->pair); \
    fn_1_3918(fn_1_3064(m), (c), 1);
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_306C(m); \
    fn_1_3064(m); \
    OpDelete(b);
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_3914(m); \
    fn_1_3910(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_2C04(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_306C(m);      fn_1_3064((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_306C(m);      fn_1_3064((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_3914(m);      fn_1_3910(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_306C(m);      fn_1_3064((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2C04(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2C04(m, (c)->right);      }      fn_1_3940(fn_1_306C(m), &(c)->pair);      fn_1_3918(fn_1_3064((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_306C(m);      fn_1_3064((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_3914(m);      fn_1_3910(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}


#undef SPR_ERASE3
#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_7234(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_7234(m, (c)->right); \
    } \
    fn_1_769C(m); \
    fn_1_78C0(m, &(c)->pair); \
    fn_1_7898(fn_1_7694(m), (c), 1);
#undef SPR_ERASE2
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_769C(m); \
    fn_1_7694(m); \
    OpDelete(b);
#undef SPR_ERASE1
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_7894(m); \
    fn_1_7890(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_7234(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_769C(m);      fn_1_7694((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_769C(m);      fn_1_7694((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_7894(m);      fn_1_7890(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_769C(m);      fn_1_7694((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_7234(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_7234(m, (c)->right);      }      fn_1_78C0(fn_1_769C(m), &(c)->pair);      fn_1_7898(fn_1_7694((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_769C(m);      fn_1_7694((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_7894(m);      fn_1_7890(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}


#undef SPR_ERASE3
#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_8E70(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_8E70(m, (c)->right); \
    } \
    fn_1_92D8(m); \
    fn_1_9510(m, &(c)->pair); \
    fn_1_94E8(fn_1_92D0(m), (c), 1);
#undef SPR_ERASE2
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_92D8(m); \
    fn_1_92D0(m); \
    OpDelete(b);
#undef SPR_ERASE1
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_94E4(m); \
    fn_1_94E0(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_8E70(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_92D8(m);      fn_1_92D0((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_92D8(m);      fn_1_92D0((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_94E4(m);      fn_1_94E0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_92D8(m);      fn_1_92D0((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_8E70(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_8E70(m, (c)->right);      }      fn_1_9510(fn_1_92D8(m), &(c)->pair);      fn_1_94E8(fn_1_92D0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_92D8(m);      fn_1_92D0((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_94E4(m);      fn_1_94E0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}


#undef SPR_ERASE3
#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14EC4(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14EC4(m, (c)->right); \
    } \
    fn_1_14D20(m); \
    fn_1_1718C(m, &(c)->pair); \
    fn_1_17164(fn_1_14D18(m), (c), 1);
#undef SPR_ERASE2
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_14D20(m); \
    fn_1_14D18(m); \
    OpDelete(b);
#undef SPR_ERASE1
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_17154(m); \
    fn_1_17150(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_14EC4(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_14D20(m);      fn_1_14D18((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_14D20(m);      fn_1_14D18((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_17154(m);      fn_1_17150(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_14D20(m);      fn_1_14D18((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14EC4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14EC4(m, (c)->right);      }      fn_1_1718C(fn_1_14D20(m), &(c)->pair);      fn_1_17164(fn_1_14D18((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_14D20(m);      fn_1_14D18((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_17154(m);      fn_1_17150(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}


#undef SPR_ERASE3
#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19740(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19740(m, (c)->right); \
    } \
    fn_1_19BA8(m); \
    fn_1_1A928(m, &(c)->pair); \
    fn_1_1A900(fn_1_19BA0(m), (c), 1);
#undef SPR_ERASE2
#undef SPR_ERASE2
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_19BA8(m); \
    fn_1_19BA0(m); \
    OpDelete(b);
#undef SPR_ERASE1
#undef SPR_ERASE1
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_1A8F4(m); \
    fn_1_1A8F0(&m->root); \
    OpDelete(a);
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_19740(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_19BA8(m);      fn_1_19BA0((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_19BA8(m);      fn_1_19BA0((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_1A8F4(m);      fn_1_1A8F0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_19BA8(m);      fn_1_19BA0((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_19740(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_19740(m, (c)->right);      }      fn_1_1A928(fn_1_19BA8(m), &(c)->pair);      fn_1_1A900(fn_1_19BA0((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_19BA8(m);      fn_1_19BA0((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_1A8F4(m);      fn_1_1A8F0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}


/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1438C {
extern "C" __iterator fn_1_1438C(__int_map *self, const s32 &key)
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


/* Vector buffer owners: free the buffer, then the object itself. */
M727INTVEC *fn_1_F1A4(M727INTVEC *thisP, s16 del)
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


/* Vector buffer owners: free the buffer, then the object itself. */
M727INTVEC *fn_1_F400(M727INTVEC *thisP, s16 del)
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


/* Vector buffer owners: free the buffer, then the object itself. */
M727INTVEC *fn_1_1D198(M727INTVEC *thisP, s16 del)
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


/* Vector buffer owners: free the buffer, then the object itself. */
M727INTVEC *fn_1_20504(M727INTVEC *thisP, s16 del)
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


M727INTVEC *fn_1_F238(M727INTVEC *thisP, s16 del)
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


M727INTVEC *fn_1_F494(M727INTVEC *thisP, s16 del)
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


M727INTVEC *fn_1_1D22C(M727INTVEC *thisP, s16 del)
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


M727INTVEC *fn_1_20598(M727INTVEC *thisP, s16 del)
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


M727INTVEC *fn_1_10200(M727INTVEC *thisP, s16 del)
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


M727INTVEC *fn_1_210A0(M727INTVEC *thisP, s16 del)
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


#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_A420(u16 mask)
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


/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_A484(u16 mask)
{
    s32 i;
    M727SNDVIEW *v;

    v = lbl_1_data_3E8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return (HU3D_CAMERA *)v;
        }
    }
    return (HU3D_CAMERA *)lbl_1_data_3E8;
}


SPRCACHE *fn_1_17018(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_14EC4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_193C8 {
extern "C" __int_map::node *fn_1_1A4A8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_193C8(__int_map *self, const s32 &key)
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
        return fn_1_1A4A8(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_15564(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    *(u8 *)&m->cmp = *cmp;
    {
        FNNODE *r = (FNNODE *)&m->root;
        FNNODE **bp = &m->cmp;

        *bp = r;
    }
}


/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A340 {
extern "C" char lbl_1_data_12A5[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_12BF[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12A5> __map_lbl_1_data_12A5;
extern "C" __map_lbl_1_data_12A5::node *fn_1_1A340(__map_lbl_1_data_12A5 *self, __map_lbl_1_data_12A5::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_12BF);
    }
    __map_lbl_1_data_12A5::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_3260(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma optimization_level reset
/* Member call thunks. */
asm void fn_1_E218(void)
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


asm void fn_1_E24C(void)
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


asm void fn_1_E2A8(void)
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


/* Game object dtor group: placed before OpDelete (which every caller reaches by bl) and before
 * fn_1_D2D0 (called by bl from fn_1_7A4, so it is defined after it). */
typedef struct M727WorldHolder_s {
    /* 0x0 */ M727WORLD *world;
} M727WORLDHOLDER;
M727WORLDHOLDER *fn_1_10BC(M727WORLDHOLDER *thisP, s16 del);
extern void *fn_1_252F8(void *timer, s16 del);
extern void *fn_1_24C34(void *thread, s16 del);
void fn_1_81A4(void);
void *fn_1_13F0(M727OBJ *thisP, s16 del);
#pragma cplusplus on
#pragma push
#pragma dont_inline off
extern "C" M727WORLDHOLDER *fn_1_10BC(M727WORLDHOLDER *self, s16 del)
{
    if (self != 0) {
        M727WORLD *w = self->world;

        if (w != 0) {
            if (&w->bank1 != 0) {
                delete (M727CtrlV *)w->bank1;
            }
            if (&w->bank0 != 0) {
                delete (M727CtrlV *)w->bank0;
            }
            if (&w->model9E != 0) {
                if (&w->model9E != 0) {
                    fn_1_1C994(&w->model9E, -1);
                }
            }
            if (&w->model9C != 0) {
                if (&w->model9C != 0) {
                    fn_1_1C994(&w->model9C, -1);
                }
            }
            fn_1_13F0((M727OBJ *)&w->cam, -1);
            fn_1_134C8(&w->hub, -1);
            fn_1_1861C(w, -1);
            OpDelete(w);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline reset
#pragma pop
#pragma cplusplus reset

/* Game object dtor. Defined after fn_1_10BC (the world holder dtor). */
#pragma push
#pragma dont_inline off
M727GAME *fn_1_7A4(M727GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_10;
        *(void **)thisP->thread = lbl_1_data_10 + 0x18;
        thisP->listener = lbl_1_data_10 + 0x28;
        fn_1_81A4();
        fn_1_D2D0();
        fn_1_252F8(&thisP->timer, -1);
        fn_1_10BC((M727WORLDHOLDER *)&thisP->world, -1);
        fn_1_13B3C(&thisP->listener, 0);
        fn_1_24C34(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma pop
#pragma push
#pragma dont_inline off
void fn_1_D2D0(void)
{
    SPRCACHE *t = lbl_1_bss_A0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_D930(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_A0 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline reset
#pragma pop

void OpDelete(void *ptr)
{
    lbl_1_bss_A8 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_504, lbl_1_data_4FC, 0x26);
    fn_1_E5A0(lbl_1_bss_A8, ptr);
}

/* Camera to world matrix. */
void fn_1_EC8C(M727LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}


void fn_1_16034(u32 *p, u8 red)
{
    if (red != 0) {
        p[2] |= 1;
    } else {
        p[2] &= ~1;
    }
}


#pragma dont_inline reset
void fn_1_1D434(M727MODELREC *thisP)
{
    Hu3DModelShadowSet(thisP->model);
}


void fn_1_1D52C(M727MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}


void fn_1_1D55C(M727MODELREC *thisP)
{
    Hu3DModelShadowMapSet(thisP->model);
}


void fn_1_1D5C4(M727MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}


void fn_1_1DEB4(M727MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}


void fn_1_1DEE4(M727MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}


void fn_1_1DF94(M727MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}


#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14EC4(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14EC4(s, (c)->right); \
    } \
    fn_1_1718C(fn_1_14D20(s), &(c)->key); \
    fn_1_17164(fn_1_14D18(s), (c), 1);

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
    fn_1_14D20(s); \
    (void)(b); \
    fn_1_14D18(s); \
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
    fn_1_17154(s); \
    (void)(a); \
    fn_1_17150(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14550(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14550(m, (c)->right); \
    } \
    fn_1_171B8(fn_1_14D2C(m), &(c)->pair); \
    fn_1_17190(fn_1_14D24(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_14D2C(m); \
    fn_1_1323C(&(b)->pair, -1); \
    fn_1_14D24(m); \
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
    fn_1_17160(m); \
    if (&(a)->pair != 0) { \
        fn_1_17018(&(a)->pair.set, -1); \
    } \
    fn_1_1715C(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_14550(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_17158(&(&n->pair.set)->root);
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


/* ===== Trivial functions (empty bodies, thunks, accessors) ===== */

extern u8 lbl_1_bss_88;
extern s32 lbl_1_bss_DC;
extern u8 lbl_1_bss_F0;
extern u8 lbl_1_bss_F1;
extern u8 lbl_1_data_1398;

extern void *fn_1_252F8(void *timer, s16 del);
extern void *fn_1_24C34(void *thread, s16 del);
M727GAME *fn_1_7A4(M727GAME *thisP, s16 del);
extern void *lbl_1_bss_24;
extern void *fn_1_22550(void *light, s32 kind, Vec *dir, f32 scale);
extern void fn_1_22910(void *light, s32 a, s32 b, s32 c, s32 d);
extern void fn_1_22824(void *light, s32 on);
void fn_1_960(M727GAME *thisP)
{
    Vec dir;
    Vec pos;
    GXColor color;
    void *light;
    M727WORLD *w1;
    M727WORLD *w2;
    M727WORLD *w3;

    fn_1_1E018();
    w1 = thisP->world;
    fn_1_1CDE0(&w1->model9C, 1);
    w2 = thisP->world;
    fn_1_1CE94(&w2->model9C, 0);
    w3 = thisP->world;
    fn_1_1D55C((u8 *)&w3->model9C);
    Hu3DGLightParamGet(0, &pos, &dir, &color);
    light = OpNew(0x1C4);
    if (light != 0) {
        light = fn_1_22550(light, 1, &dir, 5.0f);
    }
    lbl_1_bss_24 = light;
    fn_1_22910(lbl_1_bss_24, 0x20, 0x20, 0x30, 0x64);
    fn_1_22824(lbl_1_bss_24, 1);
    CharEffectLayerSet(2);
}
void fn_1_A50()
{
}

asm void fn_1_12D4(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_7A4
}
asm void fn_1_12DC(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_A50
}
asm void fn_1_12E4(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_7A4
}
void fn_1_12EC(M727LOOK *look)
{
    extern char lbl_1_data_50[];

    fn_1_11238((struct M727Look_s *)look, (struct M727Pose_s *)lbl_1_data_50);
}

void fn_1_2118()
{
}

void fn_1_211C()
{
}

void fn_1_27A0()
{
}

void * fn_1_3064(void *a0)
{
    return (void *)((u8 *)a0 + 0x4);
}

void * fn_1_306C(void *a)
{
    return a;
}

void fn_1_3910(void *a)
{
}

void fn_1_3914(void *a)
{
}

void fn_1_3940(void *alloc, void *p)
{
}

void fn_1_6788(void *thisP)
{
}

void fn_1_68C4()
{
}

void fn_1_6DA0()
{
}

void fn_1_6E30()
{
}

void fn_1_6E34()
{
}

void fn_1_6EDC()
{
}

void fn_1_6EE0()
{
}

void fn_1_6F3C()
{
}

void fn_1_6F40()
{
}

void * fn_1_7694(void *a0)
{
    return (void *)((u8 *)a0 + 0x4);
}

void * fn_1_769C(void *a)
{
    return a;
}

void fn_1_7890(void *a)
{
}

void fn_1_7894(void *a)
{
}

void fn_1_78C0(void *alloc, void *p)
{
}

void fn_1_8874()
{
}

void fn_1_8974()
{
}

void fn_1_8A64()
{
}

void * fn_1_92D0(void *a0)
{
    return (void *)((u8 *)a0 + 0x4);
}

void * fn_1_92D8(void *a)
{
    return a;
}

void fn_1_94E0(void *a)
{
}

void fn_1_94E4(void *a)
{
}

void fn_1_9510(void *alloc, void *p)
{
}

void fn_1_A89C()
{
}

void * fn_1_DD90(SPRCACHE *m)
{
    return (void *)((u8 *)m + 0x4);
}

void * fn_1_DD98(void *a)
{
}

void fn_1_DFA0(void *a)
{
}

void fn_1_DFA4(void *a)
{
}

void fn_1_DFD0(void *alloc, void *p)
{
}

void fn_1_12C98()
{
}

void fn_1_12C9C()
{
}

void fn_1_12D04()
{
}

void * fn_1_14D18(void *p)
{
    return (void *)((u8 *)p + 0x4);
}

void * fn_1_14D20(void *p)
{
}

void * fn_1_14D24(void *a0)
{
    return (void *)((u8 *)a0 + 0x4);
}

void * fn_1_14D2C(void *p)
{
    return p;
}

void fn_1_17150(void *p)
{
}

void fn_1_17154(void *p)
{
}

void * fn_1_17158(void *p)
{
    return p;
}

void fn_1_1715C(void *p)
{
}

void fn_1_17160(void *p)
{
}

void fn_1_1718C(void *alloc, void *elem)
{
}

void * fn_1_19BA0(void *a0)
{
    return (void *)((u8 *)a0 + 0x4);
}

void * fn_1_19BA8(void *a)
{
    return a;
}

void * fn_1_1A1A0(SPRCACHE *m)
{
    return (void *)((u8 *)m + 0x4);
}

void * fn_1_1A1A8(void *a)
{
}

void fn_1_1A8F0(void *a)
{
}

void fn_1_1A8F4(void *a)
{
}

void fn_1_1A8F8(void *a)
{
}

void fn_1_1A8FC(void *a)
{
}

void fn_1_1A928(void *alloc, void *p)
{
}

void fn_1_1A954(void *alloc, void *p)
{
}

void fn_1_1B650()
{
}

void fn_1_1C058()
{
}

void fn_1_1C1F8()
{
}

/* ===== Tiny accessors and setters ===== */


extern f64 lbl_1_rodata_58;
extern f32 lbl_1_rodata_2C8;

f32 fn_1_1280(f32 x)
{
    return lbl_1_rodata_58 * x;
}

void fn_1_5680(void *p, s32 v)
{
    *(s32 *)p = v;
}

void fn_1_5688(s16 *p)
{
    *p = -1;
}

void fn_1_64D8(void *p)
{
    fn_1_6788(p);
}

void fn_1_65D4(u8 *p)
{
    p[0x10] = 1;
}

extern f32 lbl_1_rodata_250;
#pragma push
#pragma dont_inline on
void fn_1_8020(void)
{
    fn_1_24A78(lbl_1_bss_58[0], lbl_1_rodata_250);
    fn_1_24A78(lbl_1_bss_58[1], lbl_1_rodata_250);
    HuSprGrpTPLvlSet(lbl_1_bss_94[0], lbl_1_rodata_250);
    HuSprGrpTPLvlSet(lbl_1_bss_94[1], lbl_1_rodata_250);
    lbl_1_bss_88 = 1;
}
#pragma pop
void fn_1_81A4(void)
{
    lbl_1_bss_88 = 0;
}

f32 fn_1_94CC(f32 x)
{
    return lbl_1_rodata_2C8 * x;
}

void fn_1_11A80(M727FLAG10 *p, u32 v)
{
    p->value = v;
}

void fn_1_11A90(M727FLAG10 *p)
{
    p->flagA = 0;
}

void fn_1_11AA4(M727FLAG10 *p)
{
    p->flagA = 1;
}

void fn_1_11AB8(M727FLAG10 *p)
{
    p->flagB = 0;
}

void fn_1_11ACC(M727FLAG10 *p)
{
    p->flagB = 1;
}

#pragma dont_inline on
u32 fn_1_12358(M726MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline off

void fn_1_16090(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

void *fn_1_18380(s32 size, void *p)
{
    return p;
}

void fn_1_1A958(LNODE *head)
{
    head->next = head;
    head->prev = head;
}

s32 fn_1_1B590(void)
{
    return lbl_1_bss_DC;
}

void fn_1_1B938(void)
{
    ShellNoFade = 1;
}

void fn_1_1E018(void)
{
    lbl_1_bss_F0 = 1;
}

void fn_1_1E02C(void)
{
    lbl_1_bss_F1 = 1;
}

#pragma dont_inline on
u32 fn_1_1E81C(M726MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline off

void fn_1_2018C(M727CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

void fn_1_21090(u8 v)
{
    lbl_1_data_1398 = v;
}


extern f32 lbl_1_rodata_128;
extern f32 lbl_1_rodata_12C;
extern f32 lbl_1_rodata_130;
extern f32 lbl_1_rodata_134;
extern f32 lbl_1_rodata_138;
extern f64 lbl_1_rodata_140;

void fn_1_64D8(void *p);
void fn_1_4A20(M727BANKSET *thisP, s32 n);
void fn_1_4B28(M727BANKSET *thisP);
void fn_1_4558(M727BANKSET *thisP);

/* Position in the round: the pick counter in mode 0, else the current entry of the shuffled order. */
static inline s32 M727Bank_CurPick(M727BANKSET *thisP)
{
    if (thisP->mode == 0) {
        return thisP->unk48;
    } else {
        return thisP->order3[thisP->unk48];
    }
}

/* Index of the slot in play: 0 in mode 0, else the current entry of the shuffled order. */
static inline s32 M727Bank_CurSlot(M727BANKSET *thisP)
{
    if (thisP->mode == 0) {
        return 0;
    } else {
        return thisP->order3[thisP->unk48];
    }
}

#pragma push
#pragma dont_inline off
/* std::random_shuffle pieces (MSL). */
static s32 M727Rand(s32 n)
{
    return RandMod(n);
}

static void M727Swap(s32 *a, s32 *b)
{
    s32 t = *a;

    *a = *b;
    *b = t;
}

static void M727IterSwap(s32 *a, s32 *b)
{
    M727Swap(a, b);
}

static void M727Shuffle(s32 *first, s32 *last)
{
    s32 d = last - first;

    if (d > 1) {
        for (--last; first < last; ++first, --d) {
            M727IterSwap(first, first + M727Rand(d));
        }
    }
}

/* Shuffles both index arrays (Fisher-Yates from the front), loads the animation banks (5 when mode == 0, else 3), clears the state. */
void fn_1_3D74(M727BANKSET *thisP)
{
    s32 i;
    s32 j;
    s32 k;
    s32 m;

    for (i = 0; i < 6; i++) {
        thisP->order6[i] = i;
    }
    M727Shuffle(thisP->order6, thisP->order6 + 6);
    for (j = 0; j < 3; j++) {
        thisP->order3[j] = j;
    }
    M727Shuffle(thisP->order3, thisP->order3 + 3);
    if (thisP->mode == 0) {
        for (k = 0; k < 5; k++) {
            Hu3DAnimBankSet(thisP->bank[k], (u16)thisP->order6[k]);
        }
    } else {
        for (m = 0; m < 3; m++) {
            Hu3DAnimBankSet(thisP->bank[m], (u16)thisP->order6[m]);
        }
    }
    thisP->unkA4 = -1;
    thisP->unkA8 = 0;
    thisP->unkA9 = 0;
    thisP->unk48 = 0;
}
#pragma pop

#pragma optimization_level 4
#pragma optimization_level 0
void fn_1_4558(M727BANKSET *thisP)
{
    s32 n;

    fn_1_A820((thisP->mode == 0) ? 0x5C7 : 0x5C8);
    fn_1_64D8(thisP->objAC[M727Bank_CurSlot(thisP)]);
    if (thisP->mode != 0) {
        fn_1_4A20(thisP, M727Bank_CurSlot(thisP));
    } else {
        fn_1_4A20(thisP, M727Bank_CurPick(thisP));
    }
    n = ++thisP->unk48;
    if (n >= thisP->count) {
        thisP->unk46 = 0;
        fn_1_4B28(thisP);
        if (thisP->mode == 0) {
            SeqLog((s32)thisP, 7, lbl_1_rodata_128);
            SeqLog((s32)thisP, 7, lbl_1_rodata_12C);
            SeqLog((s32)thisP, 7, lbl_1_rodata_130);
            SeqLog((s32)thisP, 0xA, lbl_1_rodata_134);
        } else {
            SeqLog((s32)thisP, 7, lbl_1_rodata_128);
            SeqLog((s32)thisP, 8, lbl_1_rodata_12C);
            SeqLog((s32)thisP, 9, lbl_1_rodata_130);
            SeqLog((s32)thisP, 0xA, lbl_1_rodata_134);
        }
        thisP->unk4C += 3;
    } else if (thisP->mode != 0) {
        fn_1_1208(&thisP->ramp[M727Bank_CurSlot(thisP)], lbl_1_rodata_138, SecToFramesF(lbl_1_rodata_140));
        fn_1_A820(0x5C2);
        SeqLog((s32)thisP, 6, lbl_1_rodata_12C);
    } else {
        thisP->unk46 = 1;
    }
}
#pragma optimization_level reset

extern f32 lbl_1_rodata_118;
extern f32 lbl_1_rodata_160[];
extern f32 lbl_1_rodata_174;
extern f32 lbl_1_rodata_178;

/* 0x4A20: starts the pick animation of slot n (mode 0: the single slot 0 model, from the slot's start time). */
#pragma optimization_level 0
void fn_1_4A20(M727BANKSET *thisP, s32 n)
{
    if (thisP->mode == 0) {
        {
            M727MODELREC *m1 = (M727MODELREC *)thisP->slots[0];

            fn_1_1CA14(m1, 0x40000002);
        }
        {
            M727MODELREC *m2 = (M727MODELREC *)thisP->slots[0];

            fn_1_1CA14(m2, 0x40000004);
        }
        {
            M727MODELREC *m3 = (M727MODELREC *)thisP->slots[0];

            fn_1_1D938(m3, lbl_1_rodata_118, lbl_1_rodata_160[n]);
        }
        thisP->unkAA = 0;
    } else {
        {
            M727MODELREC *m4 = (M727MODELREC *)thisP->slots[n];

            fn_1_1CA14(m4, 0x40000002);
        }
        {
            M727MODELREC *m5 = (M727MODELREC *)thisP->slots[n];

            fn_1_1D890(m5, lbl_1_rodata_174);
        }
        {
            M727MODELREC *m6 = (M727MODELREC *)thisP->slots[n];

            fn_1_1D938(m6, lbl_1_rodata_174, lbl_1_rodata_178);
        }
    }
}

/* 0x4B28: end of the pick sequence: mode 0 sets the done flag, else every slot plays its idle loop. */
void fn_1_4B28(M727BANKSET *thisP)
{
    s32 i;

    if (thisP->mode == 0) {
        thisP->unkAA = 1;
    } else {
        for (i = 0; i < 3; i++) {
            {
                M727MODELREC *m1 = (M727MODELREC *)thisP->slots[i];

                fn_1_1D938(m1, lbl_1_rodata_174, lbl_1_rodata_178);
            }
            {
                M727MODELREC *m2 = (M727MODELREC *)thisP->slots[i];

                fn_1_1C9DC(m2, 0x40000001);
            }
            {
                M727MODELREC *m3 = (M727MODELREC *)thisP->slots[i];

                fn_1_1D890(m3, lbl_1_rodata_174);
            }
            {
                M727MODELREC *m4 = (M727MODELREC *)thisP->slots[i];

                fn_1_1CA14(m4, 0x40000002);
            }
        }
    }
}
#pragma optimization_level reset

/* Message to the bank object state handler: type selects the case. */
typedef struct M727Msg_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 type;
} M727MSG;

extern f32 lbl_1_rodata_118;
extern f32 lbl_1_rodata_124;
extern f32 lbl_1_rodata_188;
extern f32 lbl_1_rodata_18C;
extern f64 lbl_1_rodata_180;
extern u8 lbl_1_rodata_148[];

struct M727SlotObj_s;
void fn_1_1FA4(struct M727SlotObj_s *thisP);
void fn_1_6500(struct M727Ent_s *thisP);
void fn_1_81B8(Vec *from, Vec *to);

M727SCENE *fn_1_3C7C(M727SCENE *thisP, s16 del);

#pragma opt_unroll_loops off
/* 0x4D34 size 0x870: bank object state handler, switch on msg->type (job r1s1). */
extern s32 lbl_1_bss_80;
extern s8 lbl_1_bss_84;
#pragma push
#pragma dont_inline on
#pragma opt_unroll_loops reset
#pragma optimization_level 0
void fn_1_4934(M727SCENE *thisP)
{
    if (thisP->blink != 0) {
        if (lbl_1_bss_84 == 0) {
            lbl_1_bss_80 = 0;
            lbl_1_bss_84 = 1;
        }
        lbl_1_bss_80++;
        if ((lbl_1_bss_80 & 1) != 0) {
            M727MODELREC *m = (M727MODELREC *)thisP->holder[0];

            fn_1_1D890(m, lbl_1_rodata_118);
        } else {
            M727MODELREC *m1 = (M727MODELREC *)thisP->holder[0];
            M727MODELREC *m2 = (M727MODELREC *)thisP->holder[0];

            fn_1_1D890(m2, fn_1_1DA9C(m1));
        }
    }
}
#pragma optimization_level reset
#pragma pop
#pragma push
#pragma optimization_level 0
#pragma dont_inline off
/* Position and model of an entity. */
static Vec *M727Ent_Pos(M727ENT *e)
{
    return &e->heading.pos;
}

static M727CHROBJ *M727Ent_Model(M727ENT *e)
{
    return e->model;
}

extern s32 lbl_1_data_198[];
extern f32 lbl_1_data_1A8[];
extern u16 lbl_1_rodata_108[];
extern f32 lbl_1_rodata_11C;
extern f32 lbl_1_rodata_120;
s32 fn_1_20260(void *p);
u16 fn_1_206D4(void *p);

/* 0x3FA4: pick input of the current player. COM: once per turn rolls a pick (by difficulty may miss by one slot,
   then waits a random time via cue 0xB), returns the pick when the cue fired. Human: index of the pressed
   button in the 7 entry table. -1 while nothing is picked. */
s32 fn_1_3FA4(M727BANKSET *thisP)
{
    s32 i;
    M727CHROBJ *c;
    s32 dif;
    s32 pick;
    u8 miss;
    u16 btn;
    f32 t;
    s32 k;

    k = M727Bank_CurSlot(thisP);
    c = M727Ent_Model(thisP->objAC[k]);
    if ((u8)fn_1_20234(c) != 0) {
        if (thisP->unkA8 == 0) {
            thisP->unkA8 = 1;
            dif = fn_1_20260(c);
            pick = thisP->order6[M727Bank_CurPick(thisP)];
            miss = 0;
            if (RandMod(lbl_1_data_198[dif]) == 1 && dif < 2) {
                pick++;
                miss = 1;
            }
            thisP->unkA4 = pick;
            if (miss) {
                t = lbl_1_rodata_11C;
            } else {
                t = lbl_1_data_1A8[dif] + fn_1_216E4(lbl_1_rodata_120, lbl_1_rodata_124);
            }
            SeqLog((s32)thisP, 0xB, t);
            return -1;
        }
        if (thisP->unkA9 != 0) {
            thisP->unkA9 = 0;
            thisP->unkA8 = 0;
            fn_1_A820((thisP->mode == 0) ? 0x5C5 : 0x5C6);
            return thisP->unkA4;
        }
        return -1;
    }
    btn = fn_1_206D4(c) & 0x6F00;
    if (btn == 0) {
        return -1;
    }
    for (i = 0; i < 7; i++) {
        if (btn == lbl_1_rodata_108[i]) {
            break;
        }
    }
    fn_1_A820((thisP->mode == 0) ? 0x5C5 : 0x5C6);
    return i;
}

extern u8 lbl_1_bss_4C;
f32 fn_1_3830(M727RAMP *r);
void fn_1_6404(struct M727Ent_s *thisP);

static s32 M727Ent_State(M727ENT *e)
{
    return e->state;
}

/* 0x41EC: bank set update: blink, slot model speeds from the ramps, then while the current ramp is past its end
   and the game runs, reads the pick (fn_1_3FA4) and cues right (4) or wrong (5). */
void fn_1_41EC(M727BANKSET *thisP)
{
    s32 i;
    M727RAMP *rp;
    s32 pick;
    M727ENT *e1;
    M727ENT *e2;

    fn_1_4934((M727SCENE *)thisP);
    if (thisP->mode == 0) {
        f32 a = fn_1_3830(&thisP->ramp[0]);
        f32 b = fn_1_1DA9C(&thisP->models[0]);

        Hu3DData[M727Model_Id(&thisP->models[0])].clusterTime[0] = a * b;
    } else {
        for (i = 0; i < 3; i++) {
            f32 a2 = fn_1_3830(&thisP->ramp[i]);
            f32 b2 = fn_1_1DA9C(&thisP->models[i]);

            Hu3DData[M727Model_Id(&thisP->models[i])].clusterTime[0] = a2 * b2;
        }
    }
    rp = &thisP->ramp[(thisP->mode == 0) ? 0 : thisP->order3[thisP->unk48]];
    if (rp->cur > rp->total && lbl_1_bss_4C != 0 && thisP->unk46 != 0
        && (thisP->mode == 0 || (e1 = thisP->objAC[(thisP->mode == 0) ? 0 : thisP->order3[thisP->unk48]], M727Ent_State(e1) == 0))
        && (thisP->mode != 0 || (e2 = thisP->objAC[(thisP->mode == 0) ? 0 : thisP->order3[thisP->unk48]], M727Ent_State(e2) != 2))) {
        pick = fn_1_3FA4(thisP);
        if (pick >= 0) {
            fn_1_6404(thisP->objAC[M727Bank_CurSlot(thisP)]);
            if (thisP->mode == 0) {
                if (pick == thisP->order6[M727Bank_CurPick(thisP)]) {
                    SeqLog((s32)thisP, 4, lbl_1_rodata_118);
                } else {
                    SeqLog((s32)thisP, 5, lbl_1_rodata_124);
                    thisP->unk46 = 0;
                }
            } else {
                thisP->unk46 = 0;
                if (pick == thisP->order6[M727Bank_CurPick(thisP)]) {
                    SeqLog((s32)thisP, 4, lbl_1_rodata_124);
                } else {
                    SeqLog((s32)thisP, 5, lbl_1_rodata_124);
                }
            }
        }
    }
}

/* 0x4C08: slot n starts its animation (mode 0: always slot 0 with attr 4; else slot n, attr 2, level 0). */
void fn_1_4C08(M727BANKSET *thisP, s32 n)
{
    if (thisP->mode == 0) {
        thisP->unkAA = 0;
        fn_1_1D938(M727Bank_Slot(thisP, 0), lbl_1_rodata_118, fn_1_1DA9C(M727Bank_Slot(thisP, 0)));
        fn_1_1C9DC(M727Bank_Slot(thisP, 0), 0x40000004);
        fn_1_1CA14(M727Bank_Slot(thisP, 0), 0x40000001);
    } else {
        fn_1_1D938(M727Bank_Slot(thisP, n), lbl_1_rodata_118, fn_1_1DA9C(M727Bank_Slot(thisP, n)));
        fn_1_1C9DC(M727Bank_Slot(thisP, n), 0x40000002);
        fn_1_1D890(M727Bank_Slot(thisP, n), lbl_1_rodata_118);
        fn_1_1CA14(M727Bank_Slot(thisP, n), 0x40000001);
    }
}

/* 0x489C: cue 6, then the current slot's object and entity enter their pick state. */
void fn_1_489C(M727BANKSET *thisP)
{
    s32 k;

    SeqLog((s32)thisP, 6, lbl_1_rodata_138);
    k = M727Bank_CurSlot(thisP);
    fn_1_1FA4(thisP->objC0[k]);
    fn_1_6500(thisP->objAC[k]);
}

/* 0x47E8: effect at entity n's position raised by its model height (per-mode effect table). */
void fn_1_47E8(M727BANKSET *thisP, s32 n)
{
    Vec v = *M727Ent_Pos(thisP->objAC[n]);

    v.y += fn_1_21040(M727Ent_Model(thisP->objAC[n])) / 2.0f;
    fn_1_81B8((Vec *)(lbl_1_rodata_148 + thisP->mode * 12), &v);
}

void fn_1_4D34(M727BANKSET *thisP, M727MSG *msg)
{
    s32 idx;

    switch (msg->type) {
    case 0:
        thisP->unk46 = 1;
        fn_1_3D74(thisP);
        if (thisP->mode == 0) {
            idx = 0;
        } else {
            idx = thisP->order3[thisP->unk48];
        }
        fn_1_1208(&thisP->ramp[idx], lbl_1_rodata_138, SecToFramesF(lbl_1_rodata_140));
        fn_1_A820((thisP->mode == 0) ? 0x5C1 : 0x5C2);
        break;
    case 1:
        fn_1_1208(&thisP->ramp[0], lbl_1_rodata_118, SecToFramesF(lbl_1_rodata_180));
        fn_1_A820((thisP->mode == 0) ? 0x5C3 : 0x5C4);
        fn_1_4C08(thisP, 0);
        break;
    case 2:
        fn_1_1208(&thisP->ramp[1], lbl_1_rodata_118, SecToFramesF(lbl_1_rodata_180));
        fn_1_A820((thisP->mode == 0) ? 0x5C3 : 0x5C4);
        fn_1_4C08(thisP, 1);
        break;
    case 3:
        fn_1_1208(&thisP->ramp[2], lbl_1_rodata_118, SecToFramesF(lbl_1_rodata_180));
        fn_1_A820((thisP->mode == 0) ? 0x5C3 : 0x5C4);
        fn_1_4C08(thisP, 2);
        break;
    case 4:
        fn_1_4558(thisP);
        break;
    case 5:
        fn_1_489C(thisP);
        break;
    case 6:
        thisP->unk46 = 1;
        break;
    case 7:
    case 8:
    case 9:
        fn_1_47E8(thisP, msg->type - 7);
        break;
    case 10:
        if (thisP->mode == 0) {
            SeqLog((s32)thisP, 1, lbl_1_rodata_128);
        } else {
            SeqLog((s32)thisP, 1, lbl_1_rodata_188);
            SeqLog((s32)thisP, 2, lbl_1_rodata_128);
            SeqLog((s32)thisP, 3, lbl_1_rodata_18C);
        }
        SeqLog((s32)thisP, 0, lbl_1_rodata_124);
        break;
    case 11:
        thisP->unkA9 = 1;
        break;
    }
}
#pragma pop

M727SCENE *fn_1_3C7C(M727SCENE *thisP, s16 del);

#pragma optimization_level 4
/* 0x56D4 size 0x8: thunk, this - 0x10 into fn_1_4D34 (tail jump). */
asm void fn_1_56D4(void *thisP)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4D34
}

/* 0x56DC size 0x8: thunk, this - 0x10 into fn_1_3C7C (tail jump). */
asm void fn_1_56DC(void *thisP)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_3C7C
}
#pragma optimization_level reset

extern f32 lbl_1_rodata_1F0;
extern f32 lbl_1_rodata_218;
extern f32 lbl_1_rodata_230;
extern f64 lbl_1_rodata_220;
extern f64 lbl_1_rodata_228;

/* 0x7A08 size 0xC0: turns the heading by the clamped step to the target angle, then rebuilds dir from the angle. */
#pragma push
#pragma dont_inline reset
#pragma optimization_level 0
void fn_1_7A08(M727HEADING *h, f32 volatile dt)
{
    extern f32 fn_1_1C2B4(f32 target, f32 cur, f32 step);
    extern f32 lbl_1_rodata_218;
    extern f32 lbl_1_rodata_230;
    extern f64 lbl_1_rodata_220;
    extern f64 lbl_1_rodata_228;
    f32 rad;

    h->angle = h->angle + fn_1_1C2B4(h->targetAngle, h->angle, lbl_1_rodata_230 * dt);
    rad = h->angle;
    rad = lbl_1_rodata_220 * rad / lbl_1_rodata_228;
    h->dir.x = (f32)sin(rad);
    h->dir.z = (f32)cos(rad);
    h->dir.y = lbl_1_rodata_218;
}
#pragma optimization_level reset
#pragma pop

extern f32 lbl_1_rodata_1F0;


extern char lbl_1_data_140[];
extern char lbl_1_data_15B[];
extern char lbl_1_data_318[];
extern char lbl_1_data_333[];
extern char lbl_1_data_3B0[];
extern char lbl_1_data_3CB[];

#pragma dont_inline off
static SPRBNODE **SprBRoot(SPRBMAP *m)
{
    return &m->root;
}

#pragma dont_inline on


#pragma optimization_level 4
/* 0x636C size 0x98: runs the current state's ptmf on the owner, then steps the heading and places the model. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_636C(M727ENT *self)
{
    M727PTMF d;

    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[1];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    fn_1_7A08(&self->heading, lbl_1_rodata_1F0);
    fn_1_7C1C(&self->heading, (M727MODELREC *)((u8 *)self->model + 4));
}
#pragma cplusplus reset
#pragma optimization_level reset
#pragma optimization_level reset

extern char lbl_1_data_113C[];
extern char *lbl_1_data_E2C[];

extern u32 fn_1_12358(M726MOTENT *e, u32 key);

#pragma optimization_level 0
#pragma dont_inline off
/* Motion id for a key; creates and caches the char motion on first use. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1236C {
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

extern "C" void fn_1_12578(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_12358(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_113C[];
extern "C" const char *lbl_1_data_E2C[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_12578(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_1236C(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_12358), dataNum));
    if (record == last) {
        printf(lbl_1_data_113C, lbl_1_data_E2C[u16(dataNum)]);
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
#pragma optimization_level reset

extern f32 lbl_1_rodata_1EC;
extern f32 lbl_1_rodata_1F4;

/* 0x678C size 0x58: starts the entity's model on motion 0xB00000 (blend 1F4 / 1EC, flags 0x40000001). */
#pragma optimization_level 0
void fn_1_678C(M727ENT *thisP)
{
    fn_1_11FEC((u8 *)thisP->model + 4, 0xB00000, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0x40000001);
}
#pragma optimization_level reset

/* 0x67E4 size 0xE0: when flag10 is set, runs the state's ptmf (found via the map), then the map's entry for key 3, and latches key 3 into state. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_67E4(M727ENT *self)
{
    if (self->flag10 != 0) {
        M727PTMF d2;
        M727PTMF d;
        SPRNODE *found;
        SPRNODE *volatile it;
        s32 next = 3;

        fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
        it = found;
        if (self->state >= 0) {
            SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

            d = *(M727PTMF *)&pv->w[7];
            (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
        }
        {
            SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

            d2 = *(M727PTMF *)&pr2->val.w[4];
            (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
        }
        self->state = next;
    }
}
#pragma cplusplus reset
#pragma optimization_level reset

extern f32 lbl_1_rodata_1F8;
extern f32 lbl_1_rodata_1FC;
extern f32 lbl_1_bss_48;

/* 0x68C8 size 0xD8: idle blend. Below the 1EC threshold it restarts the motion 0xB00029 and the ramp; otherwise it blends. */
#pragma optimization_level 0
void fn_1_68C8(M727ENT *thisP)
{
    M727HEADING *h = &thisP->heading;

    if (h->pos.x < lbl_1_rodata_1EC) {
        fn_1_11F1C((M727CHAR *)((u8 *)thisP->model + 4), 0xB00029, 0);
        fn_1_12118((M727CHAR *)((u8 *)thisP->model + 4), lbl_1_rodata_1EC);
    } else {
        fn_1_11FEC((u8 *)thisP->model + 4, 0xB00029, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0);
    }
    thisP->limit18 = lbl_1_rodata_1F8 + lbl_1_bss_48;
    thisP->phase = 0;
}
#pragma optimization_level reset

/* 0x6ADC size 0x40: phase 0 creates the char's hit model. */
#pragma optimization_level 0
void fn_1_6ADC(M727ENT *thisP)
{
    if (thisP->phase == 0) {
        CharModelHitCreate(fn_1_201FC(thisP->model));
    }
}
#pragma optimization_level reset

/* 0x69A0 size 0x13C: phase 0 waits for the timer and creates the hit model; phase 1 runs the state ptmfs (key 0) while fn_1_1DCE0 holds. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_69A0(M727ENT *self)
{
    switch (self->phase) {
    case 0:
        if (lbl_1_bss_48 > self->limit18) {
            CharModelHitCreate(fn_1_201FC(self->model));
            self->phase = self->phase + 1;
        }
        break;
    case 1:
        if (fn_1_1DCE0((M727MODELREC *)((u8 *)self->model + 4))) {
            M727PTMF d2;
            M727PTMF d;
            SPRNODE *found;
            SPRNODE *volatile it;
            s32 next = 0;

            fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
            it = found;
            if (self->state >= 0) {
                SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

                d = *(M727PTMF *)&pv->w[7];
                (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
            }
            {
                SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

                d2 = *(M727PTMF *)&pr2->val.w[4];
                (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
            }
            self->state = next;
        }
        break;
    }
}
#pragma cplusplus reset
#pragma optimization_level reset

/* 0x6B1C size 0x80: phase 0 and the 1FC-timed motion 0xB00018 blend. */
void fn_1_6B1C(M727ENT *thisP)
{
    thisP->phase = 0;
    fn_1_11FEC((u8 *)thisP->model + 4, 0xB00018, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0);
    thisP->limit18 = lbl_1_rodata_1FC + lbl_1_bss_48;
}

/* 0x6E84 size 0x58: blends into motion 0xB00006. */
#pragma optimization_level 0
u8 fn_1_6E38(u8 *o)
{
    u8 r = 0;
    s32 st = *(s32 *)(o + 0x24);

    if (st == 3 && *(f32 *)(o + 0x1c) < lbl_1_bss_48) {
        r = 1;
    }
    return r;
}
void fn_1_6E84(M727ENT *thisP)
{
    fn_1_11FEC((u8 *)thisP->model + 4, 0xB00006, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0);
}

/* 0x6EE4 size 0x58: blends into motion 0xB00007. */
void fn_1_6EE4(M727ENT *thisP)
{
    fn_1_11FEC((u8 *)thisP->model + 4, 0xB00007, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0);
}
#pragma optimization_level reset

extern Vec lbl_1_rodata_204;
extern f32 lbl_1_rodata_210;

/* 0x6DA4 size 0x8C: aims the heading at the rodata point, blends into motion 0xB00000, sets the 1C timer. */
#pragma optimization_level 0
void fn_1_6DA4(M727ENT *thisP)
{
    fn_1_7AC8(&thisP->heading, &lbl_1_rodata_204, 0);
    fn_1_11FEC((u8 *)thisP->model + 4, 0xB00000, lbl_1_rodata_210, lbl_1_rodata_210, 0x40000001);
    thisP->limit1C = lbl_1_rodata_1FC + lbl_1_bss_48;
}
#pragma optimization_level reset

/* 0x7B60 size 0xBC: sets the target yaw and its target direction. */
#pragma optimization_level 0
/* 0x7978 size 0x90: unit direction for angle a (degrees): x = sin, y = 1, z = cos. The angle is
 * converted to radians in place. */
#pragma dont_inline off
void fn_1_7978(f32 a, Vec *v)
{
    a = (f32)(lbl_1_rodata_220 * a / lbl_1_rodata_228);
    v->x = (f32)sin(a);
    v->z = (f32)cos(a);
    v->y = lbl_1_rodata_218;
}

void fn_1_7B60(M727HEADING *h, f32 deg, u8 snap)
{
    h->targetAngle = deg;
    fn_1_7978(h->targetAngle, &h->targetDir);
    if (snap != 0) {
        h->angle = deg;
    }
}
#pragma dont_inline reset
#pragma optimization_level reset

extern f32 lbl_1_rodata_200;

/* 0x6B9C size 0x204: phase machine. Phase 0 starts the 200 timer and the 15 motion, phase 1 waits and blends 16, phase 2 runs the state ptmfs while fn_1_1DCE0 holds. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_6B9C(M727ENT *self)
{
    switch (self->phase) {
    case 0:
        if (lbl_1_bss_48 > self->limit18) {
            self->phase = self->phase + 1;
            self->limit18 = lbl_1_rodata_200 + lbl_1_bss_48;
            fn_1_11FEC((u8 *)self->model + 4, 0xB00015, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0x40000001);
            fn_1_2027C((s32 *)self->model, 1, 30);
        }
        break;
    case 1:
        if (lbl_1_bss_48 > self->limit18) {
            self->phase = self->phase + 1;
            fn_1_11FEC((u8 *)self->model + 4, 0xB00016, lbl_1_rodata_1F4, lbl_1_rodata_1EC, 0);
        }
        break;
    case 2:
        if (fn_1_1DCE0((M727MODELREC *)((u8 *)self->model + 4))) {
            self->phase = self->phase + 1;
            {
                M727PTMF d2;
                M727PTMF d;
                SPRNODE *found;
                SPRNODE *volatile it;
                s32 next = 0;

                fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
                it = found;
                if (self->state >= 0) {
                    SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

                    d = *(M727PTMF *)&pv->w[7];
                    (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
                }
                {
                    SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

                    d2 = *(M727PTMF *)&pr2->val.w[4];
                    (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
                }
                self->state = next;
            }
        }
        break;
    }
}
#pragma cplusplus reset
#pragma optimization_level reset

/* 0x11A44 size 0x3C: unlinks node n from the bit-node list (head lbl_1_bss_B8, next at +0x18). */
#pragma optimization_level 0
void fn_1_11A44(void *a0)
{
    M727BITNODE **link;

    link = &lbl_1_bss_B8;
    while (*link != (M727BITNODE *)a0) {
        link = &(*link)->next;
    }
    *link = ((M727BITNODE *)a0)->next;
}
#pragma optimization_level reset

extern f32 lbl_1_rodata_2A8;
extern f32 lbl_1_rodata_2AC;


/* 0x8978 size 0x3C: resets the raw block at +0x1C (two floats at +0x1C/+0x24, one at +0x20) and the int at +0x44. */
#pragma optimization_level 0
void fn_1_8978(void *thisP)
{
    *(s32 *)((u8 *)thisP + 0x44) = 0;
    *(f32 *)((u8 *)thisP + 0x1C) = lbl_1_rodata_2A8;
    *(f32 *)((u8 *)thisP + 0x24) = lbl_1_rodata_2A8;
    *(f32 *)((u8 *)thisP + 0x20) = lbl_1_rodata_2AC;
}
#pragma optimization_level reset

extern f64 lbl_1_rodata_2B0;
extern f64 lbl_1_rodata_2B8;

/* 0x89B4 size 0xB0: counts the frame at +0x44; past the 2B0 seconds it spawns the coin glow at +0x10 and calls the object's vfn 2. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_89B4(M727ENT2 *self)
{
    if (++*(s32 *)((u8 *)self + 0x44) > SecToFramesF(lbl_1_rodata_2B0)) {
        CharEffectCoinGlowCreate(1, (HuVecF *)&self->pos);
        delete (M727CtrlV *)self;
        return;
    }
}
#pragma cplusplus reset
#pragma optimization_level reset

extern u8 lbl_1_data_3A0[];

/* 0x86C4 size 0xD0: object dtor (vtbl 3A0): model sub-object at +0x40, map at +0x30 (root +0x34), base dtor 184A0, then the block when del > 0. */
#pragma dont_inline on
#pragma optimization_level 0
void *fn_1_86C4(M727OBJ *thisP, s16 volatile del)
{
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_3A0;
        if ((u8 *)thisP + 0x40 != 0) {
            fn_1_1C994((M727MODELREC *)((u8 *)thisP + 0x40), -1);
        }
        if ((u8 *)thisP + 0x28 != 0) {
            if ((u8 *)thisP + 0x30 != 0) {
                if ((u8 *)thisP + 0x30 != 0) {
                    SPRNODE **rc;
                    SPRNODE **sc;
                    SPRNODE **pc;
                    SPRNODE **qc;

                    pc = (SPRNODE **)((u8 *)thisP + 0x34);
                    rc = pc;
                    if (*rc != 0) {
                        qc = (SPRNODE **)((u8 *)thisP + 0x34);
                        sc = qc;
                        fn_1_8E70((SPRCACHE *)((u8 *)thisP + 0x30), *sc);
                    }
                }
            }
        }
        fn_1_184A0(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma optimization_level reset
#pragma dont_inline off

extern f64 lbl_1_rodata_290;
extern f32 lbl_1_rodata_298;
extern f32 lbl_1_rodata_29C;
extern f64 lbl_1_rodata_2A0;


/* 0x8794 size 0xE0: runs the state ptmf when the state is set, then moves the entity by its velocity and sets the model. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_8794(M727ENT2 *self)
{
    M727PTMF d;

    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_8BFC((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[1];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    PSVECAdd(&self->vel, &self->pos, &self->pos);
    self->vel.y = (f32)(self->vel.y - lbl_1_rodata_290);
    fn_1_1CAFC((M727MODELREC *)self->model, &self->pos);
    fn_1_1CC1C((M727MODELREC *)self->model, lbl_1_rodata_298 * (lbl_1_rodata_29C * lbl_1_bss_48));
}
#pragma cplusplus reset
#pragma optimization_level reset

#pragma dont_inline on
/* 0x8878 size 0xFC: below the 2A0 height it spawns (B524), reads the state ptmf from the map and latches key 1. */
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_8878(M727ENT2 *self)
{
    if (self->pos.y < lbl_1_rodata_2A0) {
        fn_1_B524(1, 2, &self->pos);
        {
            M727PTMF d2;
            M727PTMF d;
            SPRNODE *found;
            SPRNODE *volatile it;
            s32 next = 1;

            fn_1_8D64(&found, (SPRCACHE *)&self->stateMap, &next);
            it = found;
            if (self->state >= 0) {
                SPRBVAL *pv = &fn_1_8BFC((SPRBMAP *)&self->stateMap, &self->state)->val;

                d = *(M727PTMF *)&pv->w[7];
                (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
            }
            {
                SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

                d2 = *(M727PTMF *)&pr2->val.w[4];
                (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
            }
            self->state = next;
        }
    }
}
#pragma cplusplus reset
#pragma optimization_level reset
#pragma dont_inline off

#pragma dont_inline on
#pragma optimization_level 0
extern s32 lbl_1_bss_18;
extern s32 lbl_1_bss_1C;
extern s32 lbl_1_bss_20;
extern f32 lbl_1_rodata_90;
extern f32 lbl_1_rodata_AC;
void fn_1_2078(u8 *thisP)
{
    *(f32 *)(thisP + 0x28) = lbl_1_rodata_90;
    *(f32 *)(thisP + 0x2C) = lbl_1_rodata_90;
    *(f32 *)(thisP + 0x30) = lbl_1_rodata_90;
    fn_1_1E540((struct M727Model2_s *)(thisP + 0x70), 0x69000A, lbl_1_rodata_AC, lbl_1_rodata_90, 0x40000001);
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x10);
    *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x14);
    *(f32 *)(thisP + 0x24) = *(f32 *)(thisP + 0x18);
}

/* Static initializer: 2 s and 3.5 s as frame counts. */
void fn_1_1298(void)
{
    lbl_1_bss_18 = 120;
    lbl_1_bss_1C = 210;
    lbl_1_bss_20 = 210;
}

/* Projection scale: aspect, tan(half fov) and half width all reset to 1. */
typedef struct M727Proj_s {
    /* 0x00 */ u8 unk0[0x28];
    /* 0x28 */ f32 aspect;
    /* 0x2C */ f32 tanHalf;
    /* 0x30 */ f32 halfW;
} M727PROJ;

void fn_1_259C(M727PROJ *thisP)
{
    thisP->aspect = lbl_1_rodata_90;
    thisP->tanHalf = lbl_1_rodata_90;
    thisP->halfW = lbl_1_rodata_90;
}

/* Holder of one model (pointer at +0): deletes the model, then itself. */
M727HOLDER *fn_1_55A4(M727HOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M727MODELREC *m = thisP->model;

        if (m != 0) {
            if (m != 0) {
                fn_1_1C994(m, -1);
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline off
/* Allocates a node under `parent`, links it and rebalances (map<int, 40-byte value> node insert). */
#pragma cplusplus on
namespace std {
namespace __fn_1_30B0 {
extern "C" char lbl_1_data_15B[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_140[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_15B> __map40;
extern "C" __map40::node *fn_1_30B0(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_140);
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
    fn_1_3260(added, self->root());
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
/* map[key] for the 0x28 byte value map (inserts a default entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2990 {
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert (fn_1_30B0), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_30B0(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_2990(__map40 *self, const s32 &key)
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
        return &fn_1_30B0(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
/* Allocates a node under `parent`, links it and rebalances (map<int, 40-byte value> node insert). */
#pragma cplusplus on
namespace std {
namespace __fn_1_76E0 {
extern "C" char lbl_1_data_333[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_318[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_333> __map40;
extern "C" __map40::node *fn_1_76E0(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_318);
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
    fn_1_3260(added, self->root());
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
/* map[key] for the 0x28 byte value map (inserts a default entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_6FC0 {
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert (fn_1_76E0), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_76E0(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_6FC0(__map40 *self, const s32 &key)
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
        return &fn_1_76E0(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
/* Allocates a node under `parent`, links it and rebalances (map<int, 40-byte value> node insert). */
#pragma cplusplus on
namespace std {
namespace __fn_1_931C {
extern "C" char lbl_1_data_3CB[];
extern "C" void fn_1_3260(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_3B0[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_3CB> __map40;
extern "C" __map40::node *fn_1_931C(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_3B0);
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
    fn_1_3260(added, self->root());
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
/* map[key] for the 0x28 byte value map (inserts a default entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_8BFC {
/* the mapped value: plain words, default-constructed without initialisation */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert (fn_1_931C), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_931C(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_8BFC(__map40 *self, const s32 &key)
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
        return &fn_1_931C(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Enters state 1: runs the current state's exit delegate (val word 7) and the new state's enter delegate (val word 4) on the owner. */
#pragma optimization_level 1
extern u8 lbl_1_data_130[];
typedef struct M727CbVal_s {
    /* 0x00 */ s32 id;
    /* 0x04 */ M727PTMF fnA;
    /* 0x10 */ M727PTMF fnB;
    /* 0x1C */ M727PTMF fnC;
} M727CBVAL;
typedef struct M727CbPair_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ M727CBVAL val;
} M727CBPAIR;
typedef struct M727CbNode_s M727CBNODE;
struct M727CbNode_s {
    /* 0x00 */ M727CBNODE *left;
    /* 0x04 */ M727CBNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M727CBPAIR pair;
};
typedef struct M727CbMap_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M727CBNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M727CBNODE *begin;
} M727CBMAP;
typedef struct M727Cell_s {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 pad0C;
    /* 0x10 */ Vec home;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec vel;
    /* 0x34 */ Vec vel2;
    /* 0x40 */ M727RAMP ramp;
    /* 0x54 */ f32 rampB;
    /* 0x58 */ void *owner;
    /* 0x5C */ s32 state;
    /* 0x60 */ M727CBMAP map;
    /* 0x70 */ u8 model2[0x10];
    /* 0x80 */ M727MODELREC rec;
    /* 0x82 */ u8 pad82[0xB4 - 0x82];
    /* 0xB4 */ s32 flagB4;
} M727CELL;
extern f64 lbl_1_rodata_E8;
#pragma optimization_level reset
#pragma cplusplus on
extern "C" void fn_1_2678(M727CELL *self)
{
    if (self->pos.y < self->home.y) {
        self->pos.y = self->home.y;
        self->vel.y = lbl_1_rodata_90;
        {
            M727PTMF d2;
            M727PTMF d;
            SPRNODE *found;
            SPRNODE *volatile it;
            s32 next = 0;

            fn_1_2AF8(&found, (SPRCACHE *)&self->map, &next);
            it = found;
            if (self->state >= 0) {
                SPRBVAL *pv = &fn_1_2990((SPRBMAP *)&self->map, &self->state)->val;

                d = *(M727PTMF *)&pv->w[7];
                (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
            }
            {
                SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

                d2 = *(M727PTMF *)&pr2->val.w[4];
                (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
            }
            self->state = next;
        }
        CharEffectSmokeCreate(1, (HuVecF *)&self->home);
    } else {
        self->vel.y = (f32)(self->vel.y - lbl_1_rodata_E8);
    }
}
#pragma cplusplus reset
#pragma optimization_level 1
extern f64 lbl_1_rodata_E0;
#pragma optimization_level 0
void fn_1_25D0(M727CELL *thisP)
{
    s32 se;

    thisP->pos.x = thisP->home.x;
    thisP->pos.y = thisP->home.y;
    thisP->pos.z = thisP->home.z;
    thisP->pos.y = (f32)(thisP->pos.y + lbl_1_rodata_E0);
    fn_1_1E44C((M727MODEL2 *)thisP->model2, 0x69000A, 0x40000001);
    if (thisP->pos.x < lbl_1_rodata_90) {
        se = 0x5CC;
    } else {
        se = 0x5CD;
    }
    fn_1_A820(se);
}
#pragma optimization_level reset
#pragma optimization_level 0
M727CELL *fn_1_1DE4(M727CELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = ((char *)lbl_1_data_130);
        if (&thisP->rec != 0) {
            fn_1_1C994(&thisP->rec, -1);
        }
        fn_1_1E260((M727MODEL2 *)thisP->model2, -1);
        if (&thisP->owner != 0) {
            if (&thisP->map != 0) {
                if (&thisP->map != 0) {
                    M727CBNODE **p = &thisP->map.root;
                    M727CBNODE **p1 = p;

                    if (*p1 != 0) {
                        M727CBNODE **q = &thisP->map.root;
                        M727CBNODE **q1 = q;

                        fn_1_2C04((SPRCACHE *)&thisP->map, (SPRNODE *)*q1);
                    }
                }
            }
        }
        fn_1_184A0(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma optimization_level reset
extern Vec lbl_1_rodata_A0;
/* 0x1EC0: slot object update: runs the current state's update delegate, moves home by vel, places the model and
   sets its rotation from the ramp value and the facing angle. */
#pragma push
#pragma dont_inline off
#pragma optimization_level 0
#pragma cplusplus on
extern "C" void fn_1_1EC0(M727SLOTOBJ *self)
{
    Vec t;
    f32 x;

    if (self->state >= 0) {
        M727DELEGATE d;

        d = M727SlotMap_At(self, &self->state)->update;
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    PSVECAdd(&self->vel, &self->home, &self->home);
    fn_1_1CAFC((M727MODELREC *)self->model, &self->home);
    fn_1_3830(&self->ramp);
    t = lbl_1_rodata_A0;
    x = self->ramp.value;
    t.x = x;
    t.y = self->angle;
    fn_1_1CB8C((M727MODELREC *)self->model, &t);
}
#pragma cplusplus reset
#pragma optimization_level reset
#pragma dont_inline reset
#pragma pop
#pragma optimization_level reset
#pragma cplusplus on
extern "C" void fn_1_1FA4(M727SLOTOBJ *self)
{
    M727PTMF d2;
    M727PTMF d;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 next = 1;

    fn_1_2AF8(&found, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_2990((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[7];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

        d2 = *(M727PTMF *)&pr2->val.w[4];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* Enters state 3: runs the current state's exit delegate (val word 7) and the new state's enter delegate (val word 4) on the owner. */
#pragma optimization_level 1
extern f32 lbl_1_rodata_B0;
extern f64 lbl_1_rodata_B8;
extern f32 lbl_1_rodata_C0;
extern f32 lbl_1_rodata_C4;
#pragma optimization_level 0
void fn_1_2120(M727CELL *thisP)
{
    f32 s;

    thisP->flagB4 = 0;
    fn_1_1208(&thisP->ramp, lbl_1_rodata_B0, (s32)SecToFramesF(lbl_1_rodata_B8));
    fn_1_1E540((M727MODEL2 *)thisP->model2, 0x69000B, lbl_1_rodata_C0, lbl_1_rodata_C0, 0);
    s = lbl_1_rodata_C4;
    PSVECScale(&thisP->vel2, &thisP->vel, s);
}
#pragma optimization_level reset
extern f32 lbl_1_rodata_C8;
extern f64 lbl_1_rodata_D0;
extern f64 lbl_1_rodata_D8;
#pragma optimization_level reset
#pragma cplusplus on
#pragma push
#pragma dont_inline off
extern "C" void fn_1_21D8(M727CELL *self)
{
    if (self->pos.y < lbl_1_rodata_C8) {
        M727Slot_Switch((M727SLOTOBJ *)self, 2);
    } else {
        if (self->flagB4 == 0) {
            f64 lim = SecToFramesF(lbl_1_rodata_D0);

            if (fn_1_1D9B0((M727MODELREC *)self->model2) > lim) {
                fn_1_1E540((M720MODELREC *)self->model2, 0x69000C, lbl_1_rodata_B0, lbl_1_rodata_B0, 0x40000001);
                self->vel.y = (f32)(self->vel.y - lbl_1_rodata_D8 * SecToFramesF(lbl_1_rodata_D0));
                self->flagB4++;
                fn_1_A820((self->pos.x < lbl_1_rodata_90) ? 0x5CA : 0x5CB);
            }
        }
        if (self->flagB4 >= 1) {
            self->vel.y = (f32)(self->vel.y - lbl_1_rodata_D8);
        }
    }
}
#pragma pop
#pragma cplusplus reset
#pragma optimization_level 1
void fn_1_23D0(M727CELL *thisP)
{
    M727RAMP r;

    fn_1_1208(&r, lbl_1_rodata_90, 0);
    thisP->ramp.total = r.total;
    thisP->ramp.cur = r.cur;
    thisP->ramp.value = r.value;
    thisP->ramp.from = r.from;
    thisP->ramp.to = r.to;
}
#pragma optimization_level 0
void fn_1_2438(M727CELL *thisP)
{
    s16 id = (s16)(s32)thisP->rec.model;
    s16 mdl = Hu3DModelLinkDieCreate(id);

    Hu3DModelAttrSet(mdl, 0x8000000);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelPosSetV(mdl, &thisP->pos);
    fn_1_B524(1, 0x323, &thisP->pos);
}
#pragma optimization_level reset
#pragma optimization_level reset
#pragma cplusplus on
extern "C" void fn_1_24C8(M727SLOTOBJ *self)
{
    M727PTMF d2;
    M727PTMF d;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 next = 3;

    fn_1_2AF8(&found, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_2990((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[7];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

        d2 = *(M727PTMF *)&pr2->val.w[4];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* Enters state 1: runs the current state's exit delegate (val word 7) and the new state's enter delegate (val word 4) on the owner. */
#pragma cplusplus on
extern "C" void fn_1_6404(M727ENT *self)
{
    M727PTMF d2;
    M727PTMF d;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 next = 1;

    fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[7];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

        d2 = *(M727PTMF *)&pr2->val.w[4];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* Enters state 2: runs the current state's exit delegate (val word 7) and the new state's enter delegate (val word 4) on the owner. */
#pragma cplusplus on
extern "C" void fn_1_6500(M727ENT *self)
{
    M727PTMF d2;
    M727PTMF d;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 next = 2;

    fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[7];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

        d2 = *(M727PTMF *)&pr2->val.w[4];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* Enters state 4: runs the current state's exit delegate (val word 7) and the new state's enter delegate (val word 4) on the owner. */
#pragma cplusplus on
extern "C" void fn_1_65E0(M727ENT *self)
{
    M727PTMF d2;
    M727PTMF d;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 next = 4;

    fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[7];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

        d2 = *(M727PTMF *)&pr2->val.w[4];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset

/* Enters state 5: runs the current state's exit delegate (val word 7) and the new state's enter delegate (val word 4) on the owner. */
#pragma cplusplus on
extern "C" void fn_1_66B4(M727ENT *self)
{
    M727PTMF d2;
    M727PTMF d;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 next = 5;

    fn_1_7128(&found, (SPRCACHE *)&self->stateMap, &next);
    it = found;
    if (self->state >= 0) {
        SPRBVAL *pv = &fn_1_6FC0((SPRBMAP *)&self->stateMap, &self->state)->val;

        d = *(M727PTMF *)&pv->w[7];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d))();
    }
    {
        SPRBPAIR *pr2 = (SPRBPAIR *)&it->pair;

        d2 = *(M727PTMF *)&pr2->val.w[4];
        (((M727Cls *)self->owner)->*(*(M727PMF *)&d2))();
    }
    self->state = next;
}
#pragma cplusplus reset
#pragma optimization_level 1
void fn_1_1B334(s32 bit);
u8 fn_1_6E38(u8 *o);
typedef struct M727Player_s {
    /* 0x00 */ u8 pad0[0x4C];
    /* 0x4C */ s32 score;
} M727PLAYER;
#pragma optimization_level 0
void fn_1_80BC(void)
{
    M727PLAYER *p0;
    M727PLAYER *p1;
    s32 s0;
    s32 v0;
    s32 s1;
    s32 v1;

    if (lbl_1_bss_88 != 0) {
        p0 = lbl_1_bss_50[0];
        s0 = p0->score;
        v0 = s0;
        MgScoreValueIntSet(lbl_1_bss_8C[0], v0);
        p1 = lbl_1_bss_50[1];
        s1 = p1->score;
        v1 = s1;
        MgScoreValueIntSet(lbl_1_bss_8C[1], v1);
        MgScoreDispOn(lbl_1_bss_8C[0]);
        MgScoreDispOn(lbl_1_bss_8C[1]);
        MgScoreTPLvlSet(lbl_1_bss_8C[0], lbl_1_rodata_250);
        MgScoreTPLvlSet(lbl_1_bss_8C[1], lbl_1_rodata_250);
    }
}
#pragma optimization_level reset
void fn_1_8020(void);
extern void fn_1_2534C(M727GAMETIMER *t, s32 frames, s32 a, s32 b);
extern void fn_1_254F4(M727GAMETIMER *t, s32 on);
extern u8 fn_1_25640(M727GAMETIMER *t);
extern void fn_1_255A8(M727GAMETIMER *t);
extern f32 lbl_1_rodata_40;
extern f32 lbl_1_rodata_50;
extern f64 lbl_1_rodata_48;
extern f32 lbl_1_rodata_2C;
#pragma optimization_level 0
void fn_1_AE4(M727GAME *thisP)
{
    f32 t0;
    f32 t1;
    f32 t2;
    s32 stream;
    s32 frames;
    s32 i;
    s32 cnt;
    M727PLAYER *p0;
    M727PLAYER *p1;
    s32 s0;
    s32 s1;
    s32 d;
    s32 a;
    s32 b;
    s32 c;
    s32 x;
    s32 y;
    volatile s32 v1;
    volatile s32 v2;

    fn_1_1B334(0);
    WipeFadeIn();
    t0 = lbl_1_rodata_40 + lbl_1_bss_48;
    while (lbl_1_bss_48 < t0) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_1B334(1);
    GameShell_MesStart();
    stream = HuAudSStreamPlay(0x35);
    frames = 0;
    while ((f64)frames < SecToFramesF(lbl_1_rodata_48)) {
        ThreadYield(thisP->thread, 0);
        frames++;
    }
    SeqLog(0, 0, lbl_1_rodata_2C);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_2534C(&thisP->timer, SecToFrames(30), 0, 0);
    fn_1_254F4(&thisP->timer, 1);
    fn_1_8020();
    fn_1_1B334(2);
    lbl_1_bss_4C = 1;
    for (;;) {
        if (fn_1_25640(&thisP->timer)) {
            break;
        }
        ThreadYield(thisP->thread, 0);
    }
    lbl_1_bss_4C = 0;
    fn_1_1B334(3);
    HuAudSStreamFadeOut(stream, 1000);
    fn_1_1BCA0();
    fn_1_255A8(&thisP->timer);
    fn_1_65D4(lbl_1_bss_38[0]);
    fn_1_65D4(lbl_1_bss_38[1]);
    fn_1_65D4(lbl_1_bss_38[2]);
    fn_1_65D4(lbl_1_bss_38[3]);
    t1 = lbl_1_rodata_50 + lbl_1_bss_48;
    while (lbl_1_bss_48 < t1) {
        ThreadYield(thisP->thread, 0);
    }
    do {
        cnt = 0;
        for (i = 0; i < 4; i++) {
            if (!fn_1_6E38(lbl_1_bss_38[i])) {
                ThreadYield(thisP->thread, 0);
                cnt++;
            }
        }
    } while (cnt != 0);
    fn_1_1B334(4);
    p0 = lbl_1_bss_50[0];
    x = p0->score;
    y = x;
    s0 = y;
    p1 = lbl_1_bss_50[1];
    v1 = p1->score;
    v2 = v1;
    s1 = v2;
    if (s0 == 0 && s1 == 0) {
        HuAudJinglePlay(0x69);
    } else {
        HuAudJinglePlay(0x68);
    }
    if (s0 == 0) {
        fn_1_66B4((M727ENT *)lbl_1_bss_38[0]);
    } else {
        fn_1_65E0((M727ENT *)lbl_1_bss_38[0]);
        d = lbl_1_bss_28[0];
        if (!_CheckFlag(0x10010)) {
            GwPlayer[d].mgCoinBonus = s0;
        }
    }
    if (s1 == 0) {
        fn_1_66B4((M727ENT *)lbl_1_bss_38[1]);
        fn_1_66B4((M727ENT *)lbl_1_bss_38[2]);
        fn_1_66B4((M727ENT *)lbl_1_bss_38[3]);
    } else {
        fn_1_65E0((M727ENT *)lbl_1_bss_38[1]);
        fn_1_65E0((M727ENT *)lbl_1_bss_38[2]);
        fn_1_65E0((M727ENT *)lbl_1_bss_38[3]);
        a = lbl_1_bss_28[1];
        if (!_CheckFlag(0x10010)) {
            GwPlayer[a].mgCoinBonus = s1;
        }
        b = lbl_1_bss_28[2];
        if (!_CheckFlag(0x10010)) {
            GwPlayer[b].mgCoinBonus = s1;
        }
        c = lbl_1_bss_28[3];
        if (!_CheckFlag(0x10010)) {
            GwPlayer[c].mgCoinBonus = s1;
        }
    }
    t2 = lbl_1_rodata_50 + lbl_1_bss_48;
    while (lbl_1_bss_48 < t2) {
        ThreadYield(thisP->thread, 0);
    }
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(thisP->thread, 0);
    }
    GameShell_Finish();
    for (;;) {
        ThreadYield(thisP->thread, -1);
    }
}
#pragma optimization_level reset
asm void fn_1_12CC(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_AE4
}
#pragma optimization_level reset

/* Holder of one engine object (pointer at +0): runs the object's virtual dtor, then deletes itself. */
typedef struct M727Ctrl_s M727CTRL;
typedef struct M727CtrlVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M727CTRL *(*dtor)(M727CTRL *self, s16 del);
} M727CTRLVTBL;

struct M727Ctrl_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ M727CTRLVTBL *vtbl;
};

typedef struct M727ObjHolder_s {
    /* 0x0 */ M727CTRL *obj;
} M727OBJHOLDER;

#pragma cplusplus on
extern "C" M727OBJHOLDER *fn_1_FE0(M727OBJHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M727CtrlV *)self->obj;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Camera-side object dtor (see fn_1_131C): restores the base vtable, clears the global back link. */
void *fn_1_13F0(M727OBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (void **)&lbl_1_data_78;
        if ((u8 *)thisP + 0x10 != 0) {
            lbl_1_bss_74 = 0;
        }
        fn_1_184A0(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
typedef struct M727ObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M727OBJ *(*dtor)(M727OBJ *obj, s32 del);
} M727OBJVTBL;
typedef struct M727VObj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ M727OBJVTBL *vtbl;
    /* 0xC */ s32 type;
} M727VOBJ;

/* Unlink a list node (and optionally delete it). */
void *fn_1_1A964(LNODE *n, s16 del)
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

#pragma optimization_level 0
/* Listed engine object seen through its typed vtable. */
typedef struct M727LObj_s M727LOBJ;
typedef struct M727LObjVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ M727LOBJ *(*dtor)(M727LOBJ *self, s16 del);
    /* 0x0C */ void (*tell)(M727LOBJ *self, s32 bit);
    /* 0x10 */ void (*update)(M727LOBJ *self);
} M727LOBJVTBL;

struct M727LObj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ M727LOBJVTBL *vtbl;
    /* 0xC */ s32 type;
};

/* Sets the active type bit and tells every listed object about it (vtable +0xC). */
#pragma dont_inline off
#pragma optimization_level reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1B334 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_D4;
extern "C" u32 lbl_1_bss_DC;
extern "C" void fn_1_1B334(s32 request)
{
    RequestObject *object = lbl_1_bss_D4.front();
    Node *end = lbl_1_bss_D4.end_node();
    lbl_1_bss_DC = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma optimization_level 0
#pragma dont_inline reset

/* Per-frame update of every listed object (vtable +0x10). */
#pragma dont_inline off
#pragma optimization_level reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1B458 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_D4;
extern "C" void fn_1_1B458(void)
{
    RequestObject *object = lbl_1_bss_D4.front();
    Node *end = lbl_1_bss_D4.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma optimization_level 0
#pragma dont_inline reset

#pragma dont_inline off
static inline u8 M727_ListIsEmpty(void)
{
    u8 empty = 0;

    if (lbl_1_bss_D4.next == &lbl_1_bss_D4 && lbl_1_bss_D4.next == lbl_1_bss_D4.prev) {
        empty = 1;
    }
    return empty;
}

/* Deletes every listed object (virtual dtor) until the list is empty. */
#pragma optimization_level reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1B4C8 {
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
struct RequestObject : Node {
    virtual ~RequestObject();
};
struct RequestList : Node {
    Node *last_node() { return link4; }
    RequestObject *back() { return static_cast<RequestObject *>(last_node()); }
};
extern "C" RequestList lbl_1_bss_D4;
extern "C" void fn_1_1B4C8(void)
{
    while (!lbl_1_bss_D4.empty()) {
        delete lbl_1_bss_D4.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma optimization_level 0
#pragma dont_inline reset
#pragma optimization_level reset

#pragma optimization_level 0
#pragma dont_inline off
/* lower_bound-style find in the registry type map: *out = the node with key, or end() (= &m->root). */
#pragma optimization_level reset
#pragma cplusplus on
namespace std {
namespace __fn_1_192BC {
extern "C" __iterator fn_1_192BC(__int_map *self, const s32 &key)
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
#pragma optimization_level 0
#pragma dont_inline reset
#pragma optimization_level reset
SPRNODE *fn_1_1A340(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern u8 lbl_1_data_1286;
extern u8 lbl_1_data_1287;
/* Registry map insert(pair): same walk as fn_1_1A1AC over the type map; *out = {node, ok}. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19BAC {
extern "C" const bool lbl_1_data_1286;
extern "C" const bool lbl_1_data_1287;
extern "C" __int_map::node *fn_1_1A340(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_19BAC(__int_map *self, const __int_pair &value)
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
        p = fn_1_1A340(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1286);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1287);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
