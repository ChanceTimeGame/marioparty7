#define M711DLL_IMPL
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
#define STD_DELETE fn_1_12CF4
#define STD_NEW fn_1_12BF4
#include "REL/std_views.h"

#define GAME_FLAG_BATTLE_MG 0x10010
#define GAME_FLAG_NO_RESULT 0x30002 /* set: skip the result scene and jingle */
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
/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
#pragma cplusplus on
/* C++ view of GAMESHELL (same layout, vptr at +0) for the functions that dispatch virtually. */
class GameShellV {
public:
    virtual GameShellV *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objMan);
    virtual void update();
    virtual void onExit();
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
};
/* A member function call `(obj->*fn)(arg)`. */
class M711PtmfObj {};
typedef void (M711PtmfObj::*M711PTMFN)(void *);
typedef void (M711PtmfObj::*M711PTMFN0)();
#pragma cplusplus reset
extern GAMESHELLVTBL lbl_1_data_8B0;
extern GAMESHELL *lbl_1_bss_2C;
extern u8 lbl_1_bss_3CC;
extern u8 lbl_1_bss_1DC;
extern u8 lbl_1_bss_3CD;
extern u8 lbl_1_bss_3D0;
extern u8 lbl_1_bss_3D1;
extern s32 lbl_1_bss_3C4;
struct M711Vec_s;
struct M711EvMap_s;
struct M711EvNode_s;
extern void ThreadBaseNop(void);
extern s32 ThreadYield(void *thread, s32 arg);
/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M711Timer_s M711TIMER; /* defined after M711DELEGATE */
/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M711IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M711INTVEC;
/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M711Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M711GAME;
typedef struct M711Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M711DELEGATE;
/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
struct M711Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M711DELEGATE cb;
};
extern int printf(const char *fmt, ...);
struct M711Look_s;
struct M711Pose_s;
extern void *lbl_1_bss_C; /* view singleton */
extern void *lbl_1_bss_24; /* view singleton */
extern void *lbl_1_bss_14; /* view singleton */
extern void *lbl_1_bss_20; /* view singleton */
extern void *lbl_1_bss_10; /* view singleton */
extern void *lbl_1_bss_1C; /* view singleton */
extern void *lbl_1_bss_18; /* view singleton */
extern void *lbl_1_bss_380; /* view singleton */
extern void *lbl_1_bss_3A4; /* view singleton */
extern void *lbl_1_bss_28; /* view singleton */
extern Vec lbl_1_bss_3C[33]; /* shadow ring */
typedef struct M711ModelRec_s {
    /* 0x00 */ s16 model;
} M711MODELREC;
/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M711Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M711NODE;
/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M711Cell_s {
    /* 0x00 */ M711MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M711NODE *node;
} M711CELL;
/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M711ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M711MODELREC *bg;
    /* 0x018 */ M711MODELREC *rec[4];
    /* 0x028 */ M711MODELREC *rec2[4];
    /* 0x038 */ M711MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M711CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M711DELEGATE cb;
} M711MODELSET;
/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M711Mark_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 sub10[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ void *vtbl18;
    /* 0x1C */ ANIMDATA *anim[6];
    /* 0x34 */ ANIMDATA *animA;
    /* 0x38 */ ANIMDATA *animB;
    /* 0x3C */ Vec pos;
    /* 0x48 */ Vec offset;
    /* 0x54 */ s32 slot; /* entity index; <= 3 selects the first colour set */
    /* 0x58 */ s32 row; /* row (player) index */
    /* 0x5C */ s32 texIdx;
    /* 0x60 */ s32 mode;
    /* 0x64 */ f32 scale;
    /* 0x68 */ u8 unk68;
    /* 0x69 */ u8 pad69[3];
    /* 0x6C */ M711DELEGATE cb;
} M711MARK;
/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M711View_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ u8 pad14[0x1B4 - 0x14];
    /* 0x1B4 */ u8 sub1B4[0x1DC - 0x1B4];
    /* 0x1DC */ s32 timer; /* frames until the slide-out starts */
    /* 0x1E0 */ s32 vals[4]; /* camera viewport widths that shrink to targets */
    /* 0x1F0 */ u8 pad1F0[0x1FC - 0x1F0];
    /* 0x1FC */ u8 movieActive;
    /* 0x1FD */ u8 pad1FD[3];
    /* 0x200 */ M711DELEGATE cb;
} M711VIEW;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
#define M711_VEC_MAX 0x3FFFFFFF
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_1E0;
extern s32 lbl_1_bss_3C0;
extern s32 lbl_1_bss_4;
extern s32 lbl_1_bss_1E4;
extern s32 lbl_1_bss_8;
extern s32 lbl_1_bss_1E8;
extern s32 lbl_1_bss_3C8;
/* One entry per camera bit: the range a sound pans over. */
typedef struct M711SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M711SNDVIEW;
/* Value range lo..hi, distance range near..far. */
typedef struct M711Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M711RANGE;
extern M711SNDVIEW lbl_1_data_578[16];
extern M711RANGE lbl_1_data_638;
extern s32 lbl_1_bss_3BC;
extern const s32 lbl_1_rodata_98;
extern const s32 lbl_1_rodata_8B0;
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
extern OPHEAP *lbl_1_bss_388;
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
typedef struct M711Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M711LOOK;
/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;
/* Child deleters of the tree erase. */
#define SPR_ERASE3_T(c, self, al, alloc, destroy, dealloc) \
    if ((c)->left != 0) { \
        self(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        self(m, (c)->right); \
    } \
    destroy(al(m), &(c)->pair); \
    dealloc(alloc(m), (c), 1);
#define SPR_ERASE2_T(b, self, al, alloc, destroy, dealloc) \
    (b); (b); /* MATCH HACK */ \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3_T(c, self, al, alloc, destroy, dealloc) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3_T(c, self, al, alloc, destroy, dealloc) \
    } \
    al(m); \
    alloc(m); \
    fn_1_12CF4(b);
#define SPR_ERASE1_T(a, self, al, alloc, destroy, dealloc, done, rootdone) \
    (a); (a); (a); /* MATCH HACK */ \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2_T(b, self, al, alloc, destroy, dealloc) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2_T(b, self, al, alloc, destroy, dealloc) \
    } \
    done(m); \
    rootdone(&m->root); \
    fn_1_12CF4(a);
#define SPR_ERASE1(a) SPR_ERASE1_T(a, fn_1_11C60, fn_1_120C8, fn_1_120C0, fn_1_128D0, fn_1_128A8, fn_1_128A4, fn_1_128A0)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M711Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M711VEC;
typedef struct M711CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M711CAMENT;
/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
typedef struct M711Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M711VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M711VEC b; /* f32[] sphere radii */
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
} M711SOLVE;
/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M711Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M711SPHERE;
/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M711Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M711VPORT;
/* Camera pose: position and orientation quaternion. */
typedef struct M711Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M711POSE;
/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M711CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M711CAMMOTION;
extern void *lbl_1_data_750[8];
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M711Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M711PTMF;
/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M711Bound_s {
    /* 0x0 */ M711PTMF mfn;
    /* 0xC */ void *obj;
} M711BOUND;
/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M711Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M711BOUND bound;
} M711FUNCTOR;
/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M711LookEx_s {
    /* 0x00 */ M711LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M711LOOKEX;
extern void *lbl_1_bss_3A0;
/* Listener set node (std::set<M711FUNCTOR *>, 0x10 bytes). */
typedef struct M711FnNode_s {
    /* 0x0 */ struct M711FnNode_s *left;
    /* 0x4 */ struct M711FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M711FUNCTOR *key;
} FNNODE;
/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M711FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
/* map<s32, set>::value_type. */
typedef struct M711EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
/* Event map node (0x1C bytes). */
typedef struct M711EvNode_s {
    /* 0x0 */ struct M711EvNode_s *left;
    /* 0x4 */ struct M711EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M711EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
/* An event: key plus two payload words. */
typedef struct M711EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M711EVMSG;
/* A queued event: due time follows the message. */
typedef struct M711QEnt_s {
    /* 0x0 */ M711EVMSG msg;
    /* 0xC */ f32 time;
} M711QENT;
/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M711EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M711VEC queue; /* heap of M711QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M711EVHUB;
/* for_each functor: calls fn(element, arg). */
typedef struct M711Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M711CALLER;
/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M711FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M711EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
extern void *lbl_1_bss_3A4;
extern void *lbl_1_data_7A8[4];
extern void *lbl_1_data_7B8[4];
#define IT ((FNNODE **)itp)
/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_17950(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M711CALLER f; \
            M711CALLER g; \
            M711CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_16E28; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_17A5C(kp); \
            } \
            ret = g; \
        } else { \
            printf("CEventBroadcaster::WARNING\nlistener not found in ch.%d\n", (mp)->key); \
        } \
    }
extern u8 lbl_1_data_7C8;
extern u8 lbl_1_data_7C9;
extern u8 lbl_1_data_7CA;
extern u8 lbl_1_data_7CB;
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_18488(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_18488(s, (c)->right); \
    } \
    fn_1_1A768(fn_1_182E4(s), &(c)->key); \
    fn_1_1A740(fn_1_182DC(s), (c), 1);
#define FN_ERASE2_USES(b) (b); (b);
#define FN_ERASE2(b) \
    FN_ERASE2_USES(b) /* MATCH HACK */ \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_182E4(s); \
    fn_1_182DC(s); \
    fn_1_12CF4(b);
#define FN_ERASE1(a) \
    (a); (a); (a); /* MATCH HACK */ \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1A730(s); \
    fn_1_1A72C(&s->root); \
    fn_1_12CF4(a);
#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17B14(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17B14(m, (c)->right); \
    } \
    fn_1_1A794(fn_1_182F0(m), &(c)->pair); \
    fn_1_1A76C(fn_1_182E8(m), (c), 1);
#define EV_ERASE2(b) \
    (b); /* MATCH HACK */ \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_182F0(m); \
    fn_1_16800(&(b)->pair, -1); \
    fn_1_182E8(m); \
    fn_1_12CF4(b);
#define EV_ERASE1(a) \
    (a); (a); (a); /* MATCH HACK */ \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_1A73C(m); \
    if (&(a)->pair != 0) { \
        fn_1_1A5DC(&(a)->pair.set, -1); \
    } \
    fn_1_1A738(&m->root); \
    fn_1_12CF4(a);
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1A8D0(fn_1_182DC(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_18EDC(dst, (s)->left); \
        fn_1_19654(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_18EDC(dst, (s)->right); \
        fn_1_19654(&c->right->parent, (u32)c); \
    } \
    fn_1_1A89C(fn_1_182E4(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_195F8(c, fn_1_19624(s)); \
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
        FNNODE *tmp = fn_1_12BF4(0x10); \
        if (tmp == 0) { \
            fn_1_1B964("Memory allocation failure"); \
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
        M711FUNCTOR **kp = &p->key; \
        fn_1_182E4(dst); \
        kp = fn_1_1B95C(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_19624(s); \
        fn_1_195CC(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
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
/* Delayed event queue: vector<M711QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M711PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M711QENT *data;
    /* 0xC */ u8 cmp;
} M711PQ;
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M711LNode_s {
    /* 0x0 */ struct M711LNode_s *next;
    /* 0x4 */ struct M711LNode_s *prev;
} LNODE;
/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M711Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M711OBJ;
typedef struct M711RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
/* std::map node (0x14 bytes). */
typedef struct M711RegNode_s {
    /* 0x0 */ struct M711RegNode_s *left;
    /* 0x4 */ struct M711RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M711RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M711Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M711REG;
typedef struct M711RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;
extern u8 lbl_1_data_856;
extern u8 lbl_1_data_857;
extern void *lbl_1_data_17C[5];
extern void *lbl_1_data_838[4];
extern M711DELEGATE lbl_1_data_848;
extern void fn_1_1DD84(LNODE *head, void (*fn)(void *obj));
extern u8 lbl_1_data_854;
extern u8 lbl_1_data_855;
/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M711Lsn_s {
    /* 0x0 */ struct M711Lsn_s *next;
    /* 0x4 */ struct M711Lsn_s *prev;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
/* Mersenne twister state: 624 words and the index. */
typedef struct M711MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M711MT;
extern const u32 lbl_1_rodata_C18[2];
/* std::vector<s16> layout. */
typedef struct M711S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M711S16VEC;
extern M711MT lbl_1_bss_3D8;
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M711Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M711MSG;
struct M711Player_s;
struct M711Ctrl_s;
/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M711CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M711Ctrl_s *(*dtor)(struct M711Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M711Ctrl_s *ctrl, M711MSG *msg);
    /* 0x10 */ void (*update)(struct M711Ctrl_s *ctrl, struct M711Player_s *player);
} M711CTRLVTBL;
typedef struct M711Ctrl_s M711CTRL;
typedef struct M711Player_s M711PLAYER;
/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M711Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M711Focus_s *next;
} M711FOCUS;
extern void *lbl_1_bss_390;
extern void *lbl_1_bss_398;
typedef struct M711Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M711FLAGS;
typedef struct TreeNode_s TREENODE;
typedef struct TreePair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} TREEPAIR;
struct TreeNode_s {
    /* 0x00 */ TREENODE *left;
    /* 0x04 */ TREENODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
};
typedef struct Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ TREENODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ TREENODE *begin;
} TREE;
typedef struct Registry_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} REGISTRY;
typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;
typedef struct PtrVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void **data;
} PTRVEC;
typedef struct View_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ struct ModelRef_s *bg;
    /* 0x08 */ struct ModelRef_s *bg2;
    /* 0x0C */ PTRVEC anims;
    /* 0x18 */ PTRVEC models;
} VIEW;
typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;
typedef struct GameSub_s {
    /* 0x00 */ u8 hubHolder[4];
    /* 0x04 */ ENGREG reg;
    /* 0x34 */ VIEW view;
} GAMESUB;
typedef struct GameObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 pad4[0x2C];
    /* 0x030 */ void **thrVtbl;
    /* 0x034 */ u8 pad34[0x334];
    /* 0x368 */ u8 anyFlag; /* any player flag set: picks the jingle */
    /* 0x369 */ u8 pad369[3];
    /* 0x36C */ s32 bgm; /* BGM stream handle */
    /* 0x370 */ MODELREF **modelHolder;
    /* 0x374 */ GAMESUB *sub;
    /* 0x378 */ REGISTRY events;
} GAMEOBJ;
typedef struct M711LNode_s M711LNODE;
typedef struct M711LNode_s LNODE_741;
typedef struct M711LstVtbl_s {
    void *rtti[2];
    void *dtor;
    void (*update3)();
    void (*update4)();
} M711LSTVTBL;
typedef struct M711Lst_s {
    LNODE_741 node;
    M711LSTVTBL *vtbl;
    s32 type;
} M711LST;
struct M711Shot_s;
void *fn_1_3C50(void *obj, s16 del);
extern s32 lbl_1_bss_3B4[2];
typedef struct M711Shot_s M711SHOT;
/* Second flying object kind (list lbl_1_bss_45C, size 0x4C): also carries a target slot. */
typedef struct M711Shot2_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 target;
    /* 0x44 */ s32 sound;
    /* 0x48 */ M711MODELREC model;
} M711SHOT2;
/* Listener object base (lbl_1_data_2C vtable): list node, vtable, phase bits. */
typedef struct M711Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M711LISTENER;
extern LNODE lbl_1_bss_1D4;
extern Mtx lbl_1_bss_2A8;
extern Vec lbl_1_bss_2D8;
extern s32 lbl_1_bss_30;
extern s32 lbl_1_bss_34;
extern s32 lbl_1_bss_38;
extern void *lbl_1_bss_1C8[3];
extern LNODE lbl_1_bss_244;
extern LNODE lbl_1_bss_260;
extern LNODE lbl_1_bss_27C;
extern LNODE lbl_1_bss_290;
extern LNODE lbl_1_bss_378;
extern LNODE lbl_1_bss_2F8;
void fn_1_2D3C(LNODE *list, void (*volatile func)(M711SHOT2 *));
/* Particle effect instance: one Hu3D particle model kept in one of seven effect lists. */
typedef struct M711Fx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ s32 time;
} M711FX; /* size 0x10 */
/* Effect resources: listener that owns the three particle textures and updates every effect list. */
typedef struct M711FxRes_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ ANIMDATA *anim[3];
} M711FXRES; /* size 0x1C */
extern const u32 lbl_1_rodata_128[2];
extern void *lbl_1_data_2D0[6];
/* Arena: the floor model plus four walls that rise from below at the start (each with a landing sound). */
typedef struct M711Field_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711MODELREC floor;
    /* 0x12 */ M711MODELREC wall[4];
    /* 0x1C */ Vec wallPos[4];
    /* 0x4C */ u8 wallUp[4];
} M711FIELD; /* size 0x50 */
/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
typedef struct M711Tank_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M711MODELREC part[5];
    /* 0x0C */ struct {
        f32 time[2]; /* 0..1, wraps */
        f32 len[2]; /* motion length of the two models */
    } tread[2];
    /* 0x2C */ Vec pos[5];
    /* 0x68 */ Vec rot[5];
    /* 0xA4 */ Vec vel[5];
    /* 0xE0 */ Vec spin[5];
} M711TANK; /* size 0x11C */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
typedef struct M711Kart_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M711MODELREC part[7];
    /* 0x10 */ Vec pos[7];
    /* 0x64 */ f32 steer;
    /* 0x68 */ Vec rot[7];
    /* 0xBC */ Vec vel[7];
    /* 0x110 */ Vec spin[7];
} M711KART; /* size 0x164 */
M711PLAYER *fn_1_7260(M711PLAYER *thisP, s16 del);
extern void *lbl_1_bss_36C[3];
extern void *lbl_1_bss_3A8[3];
typedef struct M711It_s {
    s32 *p;
    s32 unk;
} M711IT;
typedef struct M711LNode_s_725u {
    /* 0x0 */ struct M711LNode_s_725u *next;
    /* 0x4 */ struct M711LNode_s_725u *prev;
} LNODE_725u;
typedef struct M711Obj_s_725u {
    /* 0x0 */ LNODE_725u node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M711OBJ_725u;
typedef struct M711Shadow_s {
    /* 0x00 */ M711OBJ_725u base;
    /* 0x10 */ M711VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M711INTVEC slotA[16];
    /* 0x104 */ M711INTVEC slotB[16];
} M711SHADOW;
typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;
void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* OS thread plus the heap stack it runs on (thread.cpp). */
typedef struct M711OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M711OSTHREAD;
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);
static inline u8 M711_ListEmpty(LNODE *l);
/* Assigning a member function pointer copies it through a temporary. */
#define M711_SET_CB(dst, src) \
    do { \
        M711DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
/* A target marker: lives in the circular list lbl_1_bss_C, drawn by a model at +0x3C. */
typedef struct Tgt_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb; /* state callback: data_0 = idle, data_C = collected */
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 done; /* set when the model animation has finished */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ s32 rnd; /* running phase counter, seeded from the random generator */
    /* 0x34 */ s32 kind;
    /* 0x38 */ s32 id;
    /* 0x3C */ M711MODELREC model;
} TGT;
extern M711DELEGATE lbl_1_data_540;
extern M711DELEGATE lbl_1_data_54C;
extern M711DELEGATE lbl_1_data_558;
typedef struct Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ u8 broadcaster[0x30];
    /* 0x398 */ u8 timer[8];
} GAME;
typedef struct Deb_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb; /* state callback: data_48 = fly, data_60 = done */
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 done; /* set when the debris has left the arena */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot; /* only the yaw (+0x34) is used */
    /* 0x3C */ s32 count;
    /* 0x40 */ M711MODELREC model;
} DEB;
typedef struct World_s {
    /* 0x000 */ LNODE node; /* registered in the object list lbl_1_bss_3B4 */
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u32 flags; /* bit n set while the event n is pending */
    /* 0x010 */ M711MODELREC cam; /* arena model; its callback is fn_1_3AF4 */
    /* 0x014 */ s32 kind[40]; /* marker kind per slot, from lbl_1_rodata_E8 */
    /* 0x0B4 */ Vec pos[40]; /* marker positions */
    /* 0x294 */ M711MODELREC mdl[5]; /* marker models: 0 = kind 4 (bonus), 1..4 = kinds 0..3 */
} WORLD;
extern u8 lbl_1_data_2E8[];
typedef struct Par_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model; /* Hu3D particle model id */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 count;
} PAR;
/* Sprite and particle resources loaded by fn_1_5DB0 (singleton lbl_1_bss_14). */
typedef struct Res_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ ANIMDATA *anim[2]; /* [0] = spark sheet, [1] = smoke sheet */
} RES;
extern const u8 lbl_1_rodata_184[9][4];
extern const Vec lbl_1_rodata_178;
/* One player view of the camera rig (size 0x44): eye, up, target, goal eye, goal target, flag. */
typedef struct CamView_s {
    /* 0x00 */ M711CAMENT e;
    /* 0x3C */ u8 pad3C[4];
    /* 0x40 */ u8 flag;
    /* 0x41 */ u8 pad41[3];
} CAMVIEW;
typedef struct Cam_s {
    /* 0x000 */ LNODE node;
    /* 0x008 */ void *vtbl;
    /* 0x00C */ int flags; /* bit n set while event n is pending */
    /* 0x010 */ f32 viewW; /* split point of the four viewports */
    /* 0x014 */ f32 viewH;
    /* 0x018 */ u8 pad18[4];
    /* 0x01C */ CAMVIEW view[4];
    /* 0x12C */ u8 sub12C[0x24];
    /* 0x150 */ s32 state;
    /* 0x154 */ M711DELEGATE cb;
    /* 0x160 */ u8 pad160[4];
    /* 0x164 */ s32 mode;
} CAM;
typedef struct Glow_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ M711MODELREC mdl0; /* lit model */
    /* 0x12 */ M711MODELREC mdl1; /* flash model */
    /* 0x14 */ u8 on;
} GLOW;
extern void *lbl_1_data_564[5];
extern void *lbl_1_data_4E0[6];
typedef struct Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb; /* state callback (data_168 = initial) */
    /* 0x14 */ s32 idx; /* slot 0..3 */
    /* 0x18 */ s32 chr; /* character number */
    /* 0x1C */ s32 pad; /* controller port, -1 for COM */
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 dif; /* COM difficulty */
    /* 0x28 */ f32 yaw; /* heading, degrees */
    /* 0x2C */ f32 bank;
    /* 0x30 */ s32 tick;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ Vec knock; /* push from the last debris hit */
    /* 0x44 */ f32 lean;
    /* 0x48 */ u8 unk48;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ Vec tilt;
    /* 0x58 */ Vec pos;
    /* 0x64 */ Vec prev; /* position of the previous frame */
    /* 0x70 */ Vec delta; /* pos - prev */
    /* 0x7C */ Vec unk7C;
    /* 0x88 */ M711MODELREC body;
    /* 0x8A */ M711MODELREC marker;
    /* 0x8C */ u8 unk8C;
    /* 0x8D */ u8 pad8D[3];
    /* 0x90 */ s32 score;
    /* 0x94 */ s32 unk94;
    /* 0x98 */ s32 unk98;
    /* 0x9C */ s32 goalId;
    /* 0xA0 */ Vec goal; /* COM target position */
    /* 0xAC */ s32 unkAC;
    /* 0xB0 */ s32 unkB0;
    /* 0xB4 */ struct {
        void *a;
        void *b;
        void *data;
    } buf;
} PLAYER;
extern u8 lbl_1_bss_2E8;
typedef struct Hud_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ u8 on;
    /* 0x11 */ u8 pad11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ struct {
        u8 pad0[0xC];
        f32 val;
        u8 pad10[0x2C - 0x10];
    } panel[4];
} HUD;
/* One HUD panel: score box, score number and their layout. */
typedef struct HudPanel_s {
    /* 0x00 */ s16 box; /* MgScoreBox id */
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ u8 flag;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ f32 val;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ s32 value;
    /* 0x18 */ f32 bx;
    /* 0x1C */ f32 by;
    /* 0x20 */ f32 sx;
    /* 0x24 */ f32 sy;
    /* 0x28 */ f32 width;
} HUDPANEL;
extern const f32 lbl_1_rodata_3C0[4][2];
extern f64 lbl_1_bss_300;
extern s8 lbl_1_bss_308;
static inline LNODE *LnFirst1(LNODE *h);
static inline LNODE *LnFirst2(LNODE *h);
static inline LNODE *LnNext(LNODE *n);
void fn_1_1190(GAME *game);
void fn_1_5AE0(CAM *thisP, s32 mode);
void fn_1_97F8(void);
void fn_1_9EAC(void);
void fn_1_DBA0(HUD *hud, int idx);
void fn_1_DBB4(HUD *hud);
static GAMESHELL *H_ShellGet(void);
s32 fn_1_E348(s32 id);
void fn_1_1F7A0(s32 player);
void fn_1_1F8E8(void);
typedef struct M711GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M711Game_s *(*dtor)(struct M711Game_s *, s16);
    /* 0xC */ void (*init)(struct M711Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M711Game_s *);
    /* 0x14 */ void (*fini)(struct M711Game_s *);
} M711GAMEVT;
typedef struct M711CTimer_s {
    /* 0x0 */ void *timer;
} M711CTIMER;
/* State object owned by the game (size 0x48). */
typedef struct M711State_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ u8 container[0x30];
    /* 0x34 */ s32 preTimer; /* frames before the countdown timer is shown */
    /* 0x38 */ M711CTIMER timer;
    /* 0x3C */ void *helper; /* loader helper (fn_1_32AC) */
    /* 0x40 */ s32 busy; /* camera moves in progress */
    /* 0x44 */ u8 over; /* game-over event received */
} M711STATE;
typedef struct M711Thread_s {
    /* 0x000 */ void *vt;
    /* 0x004 */ u8 pad[0x334];
} M711THREAD2; /* size 0x338 */
typedef struct M711Main_s {
    /* 0x000 */ M711GAME base;
    /* 0x030 */ M711THREAD2 thread;
    /* 0x368 */ void *listener;
    /* 0x36C */ M711STATE *state;
} M711MAIN; /* size 0x370 */
extern f32 lbl_1_rodata_44C[3][2][3];
extern GXColor lbl_1_rodata_404;
extern const GXVtxDescList lbl_1_rodata_494[];
extern const GXVtxAttrFmtList lbl_1_rodata_4B4[];
extern const s16 lbl_1_rodata_500[96];
extern const u8 lbl_1_rodata_400[4];
extern const s16 lbl_1_rodata_5C0[64];
extern const u8 lbl_1_rodata_640[0x60];
typedef struct M711LNode_s LNODE_781;
typedef struct M711BitNode_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ struct M711BitNode_s *next;
} M711BITNODE;
typedef struct M711TNode_s M711TNODE;
typedef struct M711TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M711TPAIR;
struct M711TNode_s {
    /* 0x00 */ M711TNODE *left;
    /* 0x04 */ M711TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M711TPAIR pair;
};
typedef struct M711Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M711TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M711TNODE *begin;
} M711TREE;
void fn_1_26AA0(M711LNODE *head, void (*f)(void *));
/* Stage object: listener base plus a model that fades in at the start and out at phase 4. */
typedef struct M711Stage_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ u8 pad10[8];
    /* 0x18 */ M711MODELREC model; /* faded in by fn_1_6B0C, out at phase 4 */
    /* 0x1A */ u8 pad1A[6];
    /* 0x20 */ u8 started;
} M711STAGE;
/* Shadow focus point: position and radius. */
typedef struct M711SFocus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
} M711SFOCUS;
/* Scene camera: intro camera motion, then a fixed view; also owns the shadow caster. */
typedef struct M711Camera_s {
    /* 0x000 */ M711LISTENER base;
    /* 0x010 */ M711LOOK look;
    /* 0x034 */ u8 active; /* camera path is played */
    /* 0x035 */ u8 done; /* set when the camera motion has ended */
    /* 0x036 */ u8 pad36[2];
    /* 0x038 */ s32 time;
    /* 0x03C */ M711DELEGATE state;
    /* 0x048 */ s32 unk48;
    /* 0x04C */ s16 camModel;
    /* 0x04E */ u8 pad4E[2];
    /* 0x050 */ M711LISTENER *shadow;
    /* 0x054 */ Vec path[0x65]; /* eye positions sampled along the camera motion */
    /* 0x510 */ f32 maxTime; /* length of the camera motion */
    /* 0x514 */ f32 endTime; /* time at which the camera looks up (y <= 270) */
    /* 0x518 */ M711LOOKEX shadowLook;
} M711CAMERA;
extern const Vec lbl_1_rodata_10C;
extern M711DELEGATE lbl_1_data_214;
extern M711DELEGATE lbl_1_data_220;
extern M711DELEGATE lbl_1_data_22C;
extern M711DELEGATE lbl_1_data_260;
extern char lbl_1_data_238[];
extern char lbl_1_data_244[];
extern u8 lbl_1_bss_1F0[0x42];
extern const M711POSE lbl_1_rodata_B0;
extern const Vec lbl_1_rodata_CC;
extern M711DELEGATE lbl_1_data_208;
extern M711DELEGATE lbl_1_data_330;
extern M711DELEGATE lbl_1_data_30C;
extern M711DELEGATE lbl_1_data_300;
extern M711DELEGATE lbl_1_data_318;
extern M711DELEGATE lbl_1_data_33C;
extern M711DELEGATE lbl_1_data_324;
extern M711DELEGATE lbl_1_data_254;
extern u8 lbl_1_bss_232[6];
extern M711DELEGATE lbl_1_data_26C;
extern M711DELEGATE lbl_1_data_278;
extern void *lbl_1_data_284[5];
/* Item box on one of the seven spots: picked up by driving through it (then plays its open motion and is deleted). */
typedef struct M711Item_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ u32 kind; /* random */
    /* 0x34 */ s32 idx;
    /* 0x38 */ M711MODELREC model;
} M711ITEM; /* size 0x3C */
typedef struct M711LNode_s LNODE_784;
void (*M711Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *);
void fn_1_27F28(void);
typedef struct M711Node_s_m777 {
    /* 0x0 */ struct M711Node_s_m777 *next;
    /* 0x4 */ struct M711Node_s_m777 *prev;
} M711NODE_m777;
typedef struct M711Model_s {
    /* 0x0 */ s16 id;
} M711MODEL;
/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M711Vec_s_m777 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M711VEC_m777;
/* Screen capture effect (singleton bss_50, 0x138 bytes): a model wrapper at +0x10, a texture capture helper at +0x18, a
 * blur helper at +0x38, two buffers and four identity matrices. */
typedef struct M711Fx_s_m777 {
    /* 0x00 */ M711NODE_m777 node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M711MODEL model;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ u8 cap[0x20];
    /* 0x34 */ u8 blur[0x20];
    /* 0x54 */ M711VEC_m777 bufA; /* texture buffer */
    /* 0x60 */ void *unk60;
    /* 0x64 */ ANIMDATA *anim;
    /* 0x68 */ Mtx mtx[4];
    /* 0x128 */ f32 sizeA;
    /* 0x12C */ f32 sizeB;
} M711FX_m777; /* size 0x130 */
struct M711Vec_s_m779;
/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M711Game_s_m779 {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M711GAME_m779;
struct M711Look_s_m779;
struct M711Player_s_m779;
struct M711Ctrl_s_m779;
typedef struct M711Ctrl_s_m779 M711CTRL_m779;
typedef struct M711Player_s_m779 M711PLAYER_m779;
typedef struct M711Vec_s_m779 M711VEC_m779;
/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M711Focus_s_m779 {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M711Focus_s_m779 *next;
} M711FOCUS_m779;
typedef struct M711Reg_s_m779 {
    /* 0x00 */ M711TREE types;
    /* 0x10 */ M711TREE pre;
    /* 0x20 */ M711TREE post;
} M711REG_m779;
typedef struct M711LNode_s_m779 {
    /* 0x0 */ struct M711LNode_s_m779 *next;
    /* 0x4 */ struct M711LNode_s_m779 *prev;
} M711LNODE_m779;
struct M711Shot_s_m779;
typedef struct M711Timer_s_m779 {
    /* 0x0 */ MGTIMER *timer;
    /* 0x4 */ u8 unk4[4];
} M711TIMER_m779;
extern u8 lbl_1_data_0[];
typedef struct M711Shot_s_m779 M711SHOT_m779;
extern void *lbl_1_data_168[5];
extern void *lbl_1_bss_238[3];
extern void *lbl_1_bss_254[3];
/* Virtual destructor call (vtable slot 2). */
#define M711_VDTOR(o, del) (((M711LISTENER *(*)(M711LISTENER *, s16))((void **)(o)->vtbl)[2])((o), (del)))
extern f32 lbl_1_bss_2E4;
extern s32 lbl_1_bss_298;
extern s32 lbl_1_bss_29C;
extern s32 lbl_1_bss_2A0;
extern void *lbl_1_bss_2EC[3];
typedef struct M711Shadow_s_m779 {
    /* 0x00 */ M711OBJ_725u base;
    /* 0x10 */ M711VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M711INTVEC slotA[16];
    /* 0x104 */ M711INTVEC slotB[16];
} M711SHADOW_m779;
extern void fn_1_12B18(void);
extern void fn_1_12B4C(void);
typedef struct M711FrameCtr_s {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 frame;
} M711FRAMECTR;
/* Player object (list node at +0); only the parts read so far are named. */
struct M711Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ u8 active; /* still playing when the game ends */
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ s32 pad; /* controller port, negative for COM */
    /* 0x10 */ Vec drawPos; /* model position as set at creation */
    /* 0x1C */ Vec pos; /* model position */
    /* 0x28 */ Vec track;
    /* 0x34 */ Vec trackPrev; /* track of the previous frame */
    /* 0x40 */ Vec trackDelta; /* track - trackPrev */
    /* 0x4C */ Vec trackVel; /* zeroed on the axis that hits the track bounds */
    /* 0x58 */ Vec home; /* physics position, copied to pos every frame */
    /* 0x64 */ Vec rot;
    /* 0x70 */ M711DELEGATE state;
    /* 0x7C */ s32 idx; /* slot 0..3 */
    /* 0x80 */ s32 charNo;
    /* 0x84 */ s32 motNo; /* current motion index */
    /* 0x88 */ s32 unk88; /* COM: nonzero keeps the full stick (otherwise scaled by 0.75) */
    /* 0x8C */ M711MODELREC wall;
    /* 0x8E */ u8 pad8E[2];
    /* 0x90 */ s32 phase; /* play phase, drives fn_1_8A7C */
    /* 0x94 */ s32 tick; /* frames since creation */
    /* 0x98 */ u8 pad98[4];
    /* 0x9C */ s32 runFrames; /* frames of the run, from the camera end time */
    /* 0xA0 */ s32 score; /* never below 0 */
    /* 0xA4 */ f32 tilt; /* subtracted from rot.y for the model */
    /* 0xA8 */ s32 vibSmall; /* frames of short rumble left */
    /* 0xAC */ s32 vibBig; /* frames of long rumble left */
    /* 0xB0 */ Vec vel;
    /* 0xBC */ f32 jumpVel; /* phase 5 upward speed */
    /* 0xC0 */ s32 unkC0; /* lbl_1_bss_2E4 at creation */
    /* 0xC4 */ s32 fallTimer; /* phase 4 frames left */
    /* 0xC8 */ s32 comTimer; /* frames until the next COM decision */
    /* 0xCC */ s32 comMode; /* from lbl_1_data_354; below 2 picks a new target */
    /* 0xD0 */ f32 comGoalX;
    /* 0xD4 */ f32 comGoalY;
    /* 0xD8 */ f32 comGoalZ;
    /* 0xDC */ f32 fallSpeed; /* added to home.y in phase 4 */
    /* 0xE0 */ s32 gainTimer; /* frames of the score-up effect */
    /* 0xE4 */ s32 lossTimer; /* frames of the score-loss effect */
    /* 0xE8 */ M711S16VEC motions;
};
/* Object with a model record at +0x18 and a motion index at +0x14. */
typedef struct M711Mover_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE state;
    /* 0x14 */ s32 curMot; /* current motion index */
    /* 0x18 */ M711MODELREC model;
    /* 0x1A */ s16 hook; /* draw hook model */
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 timer; /* frames to the next decision */
} M711MOVER;
/* Object that loads motions: motion table at +0x10, model id at +0x1C. */
typedef struct M711Loader_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ M711S16VEC motions;
    /* 0x1C */ s16 model;
} M711LOADER;
/* Node with a model record at +8. */
typedef struct M711MdlNode8_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711MODELREC model;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ s32 count;
} M711MDLNODE8;
/* Node with a model record at +0x14. */
typedef struct M711MdlNode14_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE state;
    /* 0x14 */ M711MODELREC model;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ s32 kind; /* index of the score change in lbl_1_rodata_7AC */
    /* 0x1C */ Vec base;
    /* 0x28 */ Vec pos;
    /* 0x34 */ u8 hit; /* set once the item was collected */
    /* 0x35 */ u8 active;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ f32 unk38;
    /* 0x3C */ s32 player; /* player the item belongs to */
    /* 0x40 */ f32 depth; /* position along the course */
} M711MDLNODE14;
extern const s32 lbl_1_rodata_7AC[5];
/* Object whose position is at +0x10. */
typedef struct M711PosObj_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec pos;
} M711POSOBJ;
/* View singleton at bss_C: its motion table is at +0x10. */
typedef struct M711BssCObj_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ M711S16VEC motions;
} M711BSSCOBJ;
/* @@DECLS-END */
M711GAME *fn_1_0(M711GAME *thisP);
extern void *fn_1_250B0(void *obj, s32 stackSize);
extern M711GAME *fn_1_68(M711GAME *thisP, s16 del);
extern void *fn_1_2512C(void *obj, s16 del);
void fn_1_F4(M711GAME *game);
void fn_1_244(GAMEOBJ *thisP);
extern void fn_1_280(M711GAME *game);
void fn_1_3B8(GAME *game);
u8 fn_1_4E4(GAME *game);
void *fn_1_520();
void fn_1_524(void);
f32 SecToFramesF32(f32 sec);
void fn_1_55C(void);
f64 SecToFramesF(f64 sec);
s32 SecToFrames();
M711MODELREC *fn_1_904(M711MODELREC *r, s16 del);
M711INTVEC *fn_1_964(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_9F8(M711INTVEC *thisP, s16 del);
s16 fn_1_A84(M711LOADER *thisP, s32 volatile dataNum);
/* Motion owner (vtable lbl_1_data_168, singleton bss_C): motion table plus two models. */
typedef struct M711MotOwner_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711S16VEC motions;
    /* 0x1C */ M711MODELREC model;
    /* 0x1E */ M711MODELREC model2;
} M711MOTOWNER;
M711MOTOWNER *fn_1_B1C(M711MOTOWNER *thisP, s16 del);
M711MOTOWNER *fn_1_608(M711MOTOWNER *thisP);
void fn_1_C60(void);
void fn_1_C80(u8 *volatile thisP, Vec *volatile out, s32 volatile idx);
extern s32 lbl_1_data_DC[];
void fn_1_CE0(M711FIELD *thisP, s32 phase);
struct M711Mover_s *fn_1_D08(struct M711Mover_s *thisP, M711MODELREC *volatile src, Vec *pos);
void *fn_1_F3C(M711VEC *v, s16 del);
void fn_1_1020(void);
void fn_1_1034(void);
void fn_1_1128(void);
/* Spark marker: node, state callback, model at +0x18, position, rotation, frame counter. */
typedef struct M711Spark_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb;
    /* 0x14 */ u8 pad14[4];
    /* 0x18 */ M711MODELREC model;
    /* 0x1A */ s16 sound;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
    /* 0x34 */ s32 count;
} M711SPARK;
void fn_1_1158(register M711SPARK *thisP);
M711SPARK *fn_1_F94(M711SPARK *thisP, s16 del);
void fn_1_11A4(M711SPARK *thisP);
void fn_1_1204(M711MOVER *thisP, s32 idx, u8 volatile loop);
void fn_1_12D4(M711MOVER *thisP);
void fn_1_1694(M711MOVER *thisP);
extern M711DELEGATE lbl_1_data_12C;
extern M711DELEGATE lbl_1_data_138;
extern M711DELEGATE lbl_1_data_144;
extern M711DELEGATE lbl_1_data_150;
extern M711DELEGATE lbl_1_data_15C;
void fn_1_1A68(M711MOVER *thisP);
void fn_1_1E58(M711MOVER *thisP);
void fn_1_222C(M711MOVER *thisP);
void fn_1_22E8(HU3D_MODEL *model, Mtx *volatile mtx);
void fn_1_2330(M711MOVER *obj, Mtx *mtx);
void fn_1_2360(M711MOVER *thisP, Mtx *volatile mtx);
M711INTVEC *fn_1_25EC(M711INTVEC *thisP, s16 del);
s16 *fn_1_2670(M711S16VEC *thisP, u32 idx);
void fn_1_26E8(M711S16VEC *v, u16 *pos, u32 n, u16 *val);
void fn_1_2A98(M711S16VEC *v, u32 n);
M711VIEW *fn_1_2BC0(M711VIEW *thisP, s16 del);
void *fn_1_2C1C(void *obj, s16 del);
void *fn_1_2C88(M711VEC *v, s16 del);
void *fn_1_2CE0();
void *fn_1_2CE4(M711VEC *v, s16 del);
void fn_1_2D3C(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_2D9C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_2DFC(void);
void ObjectSetup(); /* @@PROTO ObjectSetup */
void fn_1_2F14(void);
M711CAMERA *fn_1_2F94(M711CAMERA *thisP);
M711CAMERA *fn_1_30F0(M711CAMERA *thisP, s16 del);
void fn_1_31D8(M711CAMERA *thisP);
void fn_1_3254(M711CAMERA *thisP);
void fn_1_32D0(M711CAMERA *thisP);
void *fn_1_34F8();
void fn_1_34FC(M711CAMERA *thisP);
M711INTVEC *fn_1_3634(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_36C8(M711INTVEC *thisP, s16 del);
void *fn_1_3754();
void fn_1_3758(M711CAMERA *thisP);
void fn_1_392C(M711CAMERA *thisP, s32 phase);
void fn_1_3AF8(M711CAMERA *thisP);
void fn_1_3C4C(M711CAMERA *thisP, Vec *out, f32 t);
void fn_1_3DA0(M711CAMERA *thisP, Mtx m, Vec *pos);
void fn_1_3E38(M711CAMERA *thisP, Mtx m, Vec *pos);
void fn_1_3EB4(M711CAMERA *thisP, s32 dataNum);
void fn_1_3FD4(u8 *thisP); /* @@PROTO fn_1_3FD4 */
M711VIEW *fn_1_400C(M711VIEW *thisP, s16 del);
M711INTVEC *fn_1_4068(M711INTVEC *thisP, s16 del);
void VecInsert(M711INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_44A4(void);
void *fn_1_44E0();
M711FXRES *fn_1_44E4(M711FXRES *thisP);
M711FXRES *fn_1_45C8(M711FXRES *thisP, s16 del);
ANIMDATA *fn_1_46A0(s32 idx);
void fn_1_46D8(M711LISTENER *thisP, s32 phase);
void fn_1_46F0(void); /* @@PROTO fn_1_46F0 */
PAR *fn_1_471C(PAR *thisP, Vec *volatile pos);
void *fn_1_47FC(M711VEC *v, s16 del);
M711FX *fn_1_4854(M711FX *thisP, s16 del);
void fn_1_48BC(void);
void fn_1_498C(void);
void fn_1_49BC(void *);
void fn_1_4A40(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
extern s8 lbl_1_bss_250; /* fn_1_4A40: growth step computed */
extern f32 lbl_1_bss_24C; /* fn_1_4A40: growth per frame */
PAR *fn_1_4C48(PAR *thisP, Vec *volatile pos);
void *fn_1_4D28(M711VEC *v, s16 del);
M711FX *fn_1_4D80(M711FX *thisP, s16 del);
void fn_1_4DE8(void);
void fn_1_4EB8(void);
void fn_1_4EE8(void *);
void fn_1_4F6C(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
extern s8 lbl_1_bss_26C; /* fn_1_4F6C: growth step computed */
extern f32 lbl_1_bss_268; /* fn_1_4F6C: growth per frame */
PAR *fn_1_51D4(PAR *thisP, Vec *volatile pos);
void *fn_1_52CC(M711VEC *v, s16 del);
M711FX *fn_1_5324(M711FX *thisP, s16 del);
void fn_1_538C(void);
void fn_1_545C(void);
void fn_1_548C(void *);
void fn_1_5510(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void *fn_1_57CC(M711MDLNODE8 *thisP, Vec *a, Vec *b);
void *fn_1_5894(M711VEC *v, s16 del);
M711MDLNODE8 *fn_1_58EC(M711MDLNODE8 *thisP, s16 del);
void fn_1_5970(HU3DMODEL *model, Mtx *volatile mtx);
void fn_1_59B4(void);
void fn_1_5AA0(void);
/* Drifting puff (list lbl_1_bss_290): moves by vel and deletes itself after 64 frames. */
typedef struct M711Puff_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711MODELREC model;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ s32 time;
} M711PUFF;
void fn_1_5AD0(M711PUFF *thisP);
void fn_1_5AF8(M711PUFF *thisP);
void fn_1_5BB0(M711PUFF *thisP, Mtx *volatile mtx);
M711VIEW *fn_1_5EA8(M711VIEW *thisP, s16 del);
void fn_1_5F04(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_5F64(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_5FC4(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_6024(LNODE *list, void (*fn)(void *obj));
void *fn_1_6114(M711VEC *v, s16 del);
void fn_1_616C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_61CC(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_622C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_628C(void);
void *fn_1_6368(M711VEC *v, s16 del);
void *fn_1_63C0(M711VEC *v, s16 del);
void *fn_1_6418(M711VEC *v, s16 del);
void fn_1_6470(void);
void fn_1_6520(void);
struct M711Scene_s;
struct M711Scene_s *fn_1_65CC(struct M711Scene_s *thisP);
/* World object (vtable lbl_1_data_2E8): eight stage models. */
typedef struct M711World_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711MODELREC mdl[8]; /* mdl[0] is the bss_20 view singleton */
} M711WORLD;
M711WORLD *fn_1_68AC(M711WORLD *thisP, s16 del);
void fn_1_6A68(M711FRAMECTR *ctr);
void fn_1_6B0C(u8 *thisP);
void fn_1_6B84(M711STAGE *thisP, s32 phase);
M711VIEW *fn_1_6C14(M711VIEW *thisP, s16 del);
u8 fn_1_6C70();
void fn_1_6C80(Vec *out, s32 idx);
void fn_1_6CF8(void);
struct M711Player_s *fn_1_6D9C(struct M711Player_s *thisP, s32 idx);
M711PLAYER *fn_1_7260(M711PLAYER *thisP, s16 del);
s16 fn_1_7340(M711PLAYER *thisP, s32 volatile dataNum);
void fn_1_73BC(void);
void fn_1_7460(void);
extern M711PLAYER *lbl_1_bss_2A4;
void fn_1_7734(void);
void fn_1_7798(M711PLAYER *thisP);
void fn_1_78A0(M711PLAYER *thisP); /* @@PROTO fn_1_78A0 */
void fn_1_78D0(M711PLAYER *thisP);
u8 fn_1_7AE0(void);
void fn_1_7B88(s32 idx, s32 delta);
void fn_1_7CF0(M711PLAYER *thisP);
void fn_1_7D34(M711PLAYER *volatile thisP);
void fn_1_7D64(M711PLAYER *thisP);
void fn_1_7DA8(M711PLAYER *volatile thisP);
void fn_1_7DD8(M711PLAYER *thisP);
void fn_1_7E68(M711PLAYER *thisP);
void fn_1_7E90(M711PLAYER *thisP);
void fn_1_7F3C(M711PLAYER *thisP);
void fn_1_7FE8(M711PLAYER *thisP, s32 motIdx, u8 volatile loop);
void fn_1_809C(M711PLAYER *thisP, s32 motIdx, u8 volatile loop);
void fn_1_8158(M711PLAYER *thisP);
void fn_1_8354(M711PLAYER *thisP);
void fn_1_8A7C(M711PLAYER *thisP);
extern Vec lbl_1_data_348;

void fn_1_9018(M711LOOK *thisP); /* @@PROTO fn_1_9018 */
void fn_1_905C(M711PLAYER *thisP);
u8 fn_1_9140(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB);
void fn_1_952C(M711PLAYER *thisP);
void fn_1_9B38(Vec *pos);
s32 fn_1_9BC8(M711PLAYER *thisP, Vec *stick);
extern s8 lbl_1_bss_310[0x8]; /* fn_1_9BC8: acceleration computed */
extern f32 lbl_1_bss_30C; /* fn_1_9BC8: acceleration per frame */
void fn_1_9DE0(M711PLAYER *thisP);
extern s32 lbl_1_data_354[4][16];
u8 fn_1_9ED0(M711PLAYER *thisP, Vec *dir);
void fn_1_A0D0(M711PLAYER *thisP, Vec *out);
extern u8 lbl_1_data_454[4][5];
void fn_1_A7EC(M711PLAYER *thisP, Vec *out, Vec *target);
void fn_1_AA90(M711PLAYER *thisP, Vec *out);
f32 fn_1_ABE8(M711POSOBJ *thisP);
void *fn_1_ACB0(M711VEC *v, s16 del);
void fn_1_AD08(void);
void *fn_1_ADAC(M711VEC *v, s16 del);
void fn_1_AE04(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_AE64(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
struct M711ScoreHud_s *fn_1_AEC4(struct M711ScoreHud_s *thisP);
void fn_1_B4CC(u8 *base, s32 idx, s32 val);
void fn_1_B4DC(u8 *base, s32 idx);
void fn_1_B4F0(HUD *hud, struct M711ScoreRow_s *p);
/* Score HUD (bss_10, vtable lbl_1_data_4E0) as fn_1_B4CC/B4DC/B5A0 see it: four 0x28-byte rows at +0x14.
 * HUDPANEL (from another module) does not match this layout yet. */
typedef struct M711ScoreRow_s {
    /* 0x00 */ s16 box; /* MgScoreBox id */
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ u8 win; /* set by fn_1_B4DC */
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ s32 chr;
    /* 0x10 */ s32 value;
    /* 0x14 */ f32 x; /* box position */
    /* 0x18 */ f32 y;
    /* 0x1C */ f32 sx; /* score number position */
    /* 0x20 */ f32 sy;
    /* 0x24 */ f32 width; /* box width */
} M711SCOREROW;
typedef struct M711ScoreHud_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ u8 shown;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ M711SCOREROW row[4];
} M711SCOREHUD;
void fn_1_B5A0(M711SCOREHUD *thisP);
void fn_1_AF80(M711SCOREHUD *hud, int idx, u8 wide, f32 x, f32 y, f32 w, f32 h);
void fn_1_B190(M711SCOREHUD *hud, int idx, int chr);
void fn_1_B68C(M711LISTENER *thisP, s32 phase); /* @@PROTO fn_1_B68C */
CAM *fn_1_B6C8(CAM *thisP, s16 del);
M711VIEW *fn_1_B764(M711VIEW *thisP, s16 del);
M711FX_m777 *fn_1_B7C0(M711FX_m777 *thisP);
extern char lbl_1_data_4F8[];
extern void *lbl_1_data_4FC[5];
M711INTVEC *fn_1_B9D0(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_BA64(M711INTVEC *thisP, s16 del);
M711FX_m777 *fn_1_BAF0(M711FX_m777 *thisP, s16 del);
void fn_1_BC0C(M711LISTENER *thisP, s32 phase);
void fn_1_BC24(Vec *position, f32 *farPlane);
void fn_1_BC94(M711FX_m777 *fx);
void fn_1_BF4C(HU3DMODEL *model, Mtx *volatile mtx);
void fn_1_BF84(M711FX_m777 *fx, s32 volatile map, s32 volatile id, Mtx mtx);
void fn_1_C09C(M711FX_m777 *fx, GXTexMapID map, u32 id);
void fn_1_C0E8(M711FX_m777 *fx, s32 volatile texMap, s32 volatile id);
void fn_1_C148(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord);
void fn_1_C198(M711FX_m777 *fx, Mtx mtx);
void fn_1_C754(M711FX *fx);
M711INTVEC *fn_1_C7DC(M711INTVEC *thisP, s16 del);
void fn_1_C860(M711VEC_m777 *v, u32 n, void *valp);
M711VIEW *fn_1_C958(M711VIEW *thisP, s16 del);
M711FIELD *fn_1_C9B4(M711FIELD *thisP);
M711FIELD *fn_1_CAF0(M711FIELD *thisP, s16 del);
s32 fn_1_CC44(Vec *v); /* @@PROTO fn_1_CC44 */
void fn_1_CC84(void *thisP, Vec *out, Vec *ofs, f32 t, s32 kind);
void fn_1_CE00(struct M711Field_s *thisP);
void fn_1_D26C(M711LISTENER *thisP);
void fn_1_D2DC(M711LISTENER *thisP, s32 phase); /* @@PROTO fn_1_D2DC */
struct M711MdlNode14_s *fn_1_D328(struct M711MdlNode14_s *thisP, M711MODELREC *volatile src, s32 volatile kind, Vec *base,
                                  Vec *pos, f32 volatile depth);
void *fn_1_D4AC(M711VEC *v, s16 del);
M711MDLNODE14 *fn_1_D504(M711MDLNODE14 *thisP, s16 del);
void fn_1_D588(void);
void fn_1_D674(void);
void fn_1_D6A4(register M711SHOT *thisP);
void fn_1_D6E4(void);
s32 fn_1_D7F0(Vec *from, Vec *out);
s32 fn_1_D954(Vec *from, Vec *track, Vec *out);
void fn_1_DB30(void);
void fn_1_DBCC(Vec *pos, s32 idx);
void fn_1_E1F8(TGT *thisP);
void fn_1_E2A0(struct M711MdlNode14_s *thisP);
void fn_1_E490(TGT *thisP);
void fn_1_E510(void *thisP); /* @@PROTO fn_1_E510 */
void fn_1_E540(DEB *thisP);
M711VIEW *fn_1_E584(M711VIEW *thisP, s16 del);
void fn_1_E5E0(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_E640(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_E6A0(void);
void *fn_1_E6F8(M711VEC *v, s16 del);
HU3D_CAMERA *fn_1_E750(u16 mask);
M711SNDVIEW *fn_1_E7B4(u16 mask);
f32 fn_1_E818(Vec *pos, Vec *out, HU3D_CAMERA *cam, M711SNDVIEW *view);
s32 fn_1_E96C(f32 dist);
s16 fn_1_EA60(f32 *x, s32 *range);
s32 fn_1_EB50(s32 id);
void fn_1_EB78(s32 id);
void fn_1_EBA0(s32 lo, s32 hi, f32 far, f32 near);
void *fn_1_EBCC();
void fn_1_EBD0(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_EC30(s32 layout);
s32 fn_1_F058(u16 mask, Vec *pos);
s16 fn_1_F1DC(u16 mask, Vec *pos);
void fn_1_F474(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_F854(u16 mask, s32 id, Vec *pos);
void fn_1_FB14(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_FDDC(u16 mask, s32 id, Vec *pos);
void fn_1_101D4(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_105D4(u16 mask, s32 id, Vec *pos);
void fn_1_108A4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_10B64(u16 mask, s32 id, Vec *pos);
void fn_1_10D04(u16 mask, s32 charNo, Vec *pos);
void fn_1_10E9C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_112E8(s32 id, s16 pitch);
void fn_1_11320(void);
SPRCACHE *fn_1_113A0(SPRCACHE *m, s16 del);
void fn_1_11424(void);
ANIMDATA *fn_1_114C0(s32 id);
void fn_1_11580(void);
void fn_1_11600(void);
void fn_1_1169C(s32 *ids, s32 count);
ANIMDATA *fn_1_1178C(s32 id);
void fn_1_11868(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_119B0(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_11A2C(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_11B54(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_11C60(SPRCACHE *m, SPRNODE *volatile n);
void *fn_1_120C0();
void *fn_1_120C8();
void fn_1_120CC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1210C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_12274(SPRNODE *x, SPRNODE *root);
void fn_1_126B4(SPRNODE *x, SPRNODE **root);
void fn_1_1277C(SPRNODE *x, SPRNODE **root);
M711VIEW *fn_1_12844(M711VIEW *thisP, s16 del);
void fn_1_128A0();
void fn_1_128A4();
void fn_1_128A8(void *alloc, void *p, s32 n);
void fn_1_128D0();
void *fn_1_128D4(s32 size);
void fn_1_12958(void);
void fn_1_12A24(void *object, void *dtor, void **regmem);
void fn_1_12A4C(void);
s32 fn_1_12AAC(M711DELEGATE *m);
u8 fn_1_12ADC(M711DELEGATE *a, M711DELEGATE *b);
extern void __ptmf_scall(void);
M711DELEGATE *fn_1_12BD0(s32 adj, M711DELEGATE *src, M711DELEGATE *dst);
void *fn_1_12BF4(u32 size);
void *fn_1_12C74(u32 size);
void fn_1_12CF4(void *ptr);
void fn_1_12D58(void *ptr);
void *fn_1_12DBC(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_12E50(void *mem, s32 size);
void fn_1_12EA0(OPHEAP *h, void *p);
void fn_1_12F84(OPHEAP *h, HEAPBLK *blk);
void fn_1_12FC8(OPHEAP *h, void *base0, s32 size);
void *fn_1_13040(OPHEAP *h, u32 n);
HEAPBLK *fn_1_130A8(OPHEAP *h, s32 size);
void fn_1_13100(M711LOOK *look, f32 pitch, f32 yaw);
void fn_1_131C4(M711LOOK *look, f32 pitch);
void fn_1_1341C(M711LOOK *look, f32 roll);
void fn_1_13488(M711LOOK *look);
void fn_1_134E4(M711LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_1358C(M711LOOK *look, Mtx m);
void fn_1_135E0(M711LOOK *look, Vec *v);
void fn_1_13648(M711LOOK *look, Vec *d);
void fn_1_1369C(void *p);
void fn_1_13730(M711LOOK *look, Vec *pos);
void fn_1_1379C(M711LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_13854(M711CAMENT *e, u16 bit);
void fn_1_13894(M711CAMENT *e, u16 bit);
void fn_1_138D4(M711LOOK *look);
f32 fn_1_1390C(M711LOOK *look, void *b, M711VEC *list);
M711SOLVE *fn_1_139D8(M711SOLVE *s, s16 del);
M711INTVEC *fn_1_13AA4(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_13B38(M711INTVEC *thisP, s16 del);
f32 fn_1_13BC4(M711LOOK *look, void *b, void *target);
void fn_1_13D00(M711SOLVE *s, M711LOOK *look, void *b, M711VEC *arr);
s32 fn_1_13D90(M711SOLVE *s, M711LOOK *look, M711VEC *arr);
void fn_1_13F58(M711SOLVE *s, void *b);
void fn_1_140F8(M711SOLVE *s);
void fn_1_143D0(M711SOLVE *s);
void fn_1_144A4(M711SOLVE *s, void *b);
void fn_1_147B4(M711SOLVE *s, M711LOOK *look);
void fn_1_1487C(M711VPORT *v);
void fn_1_14910(M711VPORT *v, u16 bit);
void fn_1_14988(M711VPORT *v, u16 bit);
void *fn_1_149E0(M711VEC *v, s16 del);
void *fn_1_14A40(M711VEC *v, s16 del);
void fn_1_14A98(M711VEC *v, u32 n, s32 *valp);
void fn_1_14B90(M711VEC *v, u32 n);
void fn_1_14CC4(M711VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_152B8(M711VEC *v, u32 n);
void fn_1_154DC(M711VEC *v);
M711VEC *fn_1_15538(M711VEC *v, s16 del);
void fn_1_155DC(M711LOOK *look, M711POSE *pose);
void fn_1_1567C(M711LOOK *look, M711POSE *pose);
void fn_1_156E0(M711LOOK *out, M711POSE *a, M711POSE *b, f32 t);
void fn_1_157F0(M711LOOK *out, M711LOOK *a, M711LOOK *b, f32 t);
M711FOCUS *fn_1_15960(M711FOCUS *p, s32 v);
M711FOCUS *fn_1_159D8(M711FOCUS *p, M711FOCUS *src);
M711FOCUS *fn_1_15A1C(M711FOCUS *p, Vec *pos, s32 v);
M711FOCUS *fn_1_15AB0(M711FOCUS *p, Vec *pos, s32 v);
void fn_1_15B4C(M711FOCUS *dst, M711FOCUS *src);
void fn_1_15BB4(f32 *dst, f32 *src);
void fn_1_15BD8(f32 *dst, f32 *src);
void *fn_1_15BF4(void *p, s16 del);
void fn_1_15C48(M711INTVEC *vec, s32 id);
void fn_1_15D08(M711INTVEC *vec, s32 id);
void fn_1_15DC8(u8 *p);
void fn_1_15DE8(M711FOCUS *p);
void fn_1_15E24();
void fn_1_15E34(M711FLAGS *p);
void fn_1_15E48(M711FLAGS *p);
void fn_1_15E5C(M711FLAGS *p);
void fn_1_15E70(M711FLAGS *p);
M711CAMMOTION *fn_1_15E84(M711CAMMOTION *thisP, s32 dataNum, u16 bit);
M711CAMMOTION *fn_1_15F1C(M711CAMMOTION *thisP, s16 del);
void fn_1_15FAC(M711CAMMOTION *thisP, u16 bit);
void fn_1_16038(M711CAMMOTION *thisP, u16 bit);
void fn_1_16094(M711CAMMOTION *thisP);
s32 fn_1_160E8(M711CAMMOTION *thisP);
f32 fn_1_1611C(M711CAMMOTION *thisP);
void fn_1_16194(void *);
M711MODELREC *fn_1_16204(M711MODELREC *thisP, s16 del);
void *fn_1_1625C();
void *fn_1_16260();
void *fn_1_16264(void *p);
void *fn_1_162C8();
void fn_1_162CC(M711LOOK *dst, M711LOOK *src);
M711EVHUB *fn_1_1632C(M711EVHUB *p);
void *fn_1_163E4(void *p, s16 del);
void *fn_1_1644C(M711VEC *v, s16 del);
void *fn_1_164AC(M711VEC *v, s16 del);
SPRCACHE *fn_1_16504(SPRCACHE *m, s16 del);
u8 *fn_1_16588(u8 *p, s16 del);
void fn_1_16654(EVMAP *m, s32 key, M711FUNCTOR *f);
EVPAIR *fn_1_16800(EVPAIR *p, s16 del);
EVPAIR *fn_1_16894(EVPAIR *p, s16 del);
void fn_1_16928(EVMAP *m, M711FUNCTOR *f);
void *fn_1_169B8(void *self);
void *fn_1_16A8C(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_16C60(M711EVHUB *hub, M711EVMSG *msg);
s32 fn_1_16E28(M711FUNCTOR *f, void *arg);
void fn_1_16E68(M711EVMSG *msg, f32 delay);
void fn_1_170E4(void *p);
void *fn_1_17100(void *p, s16 del);
void fn_1_171EC(void *f, s32 key);
void fn_1_17240(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_177BC(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_17838(SPRCACHE *m, s16 del);
u8 fn_1_178B4(FNSET *s, M711FUNCTOR **key);
EVNODE **fn_1_17950(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_17A5C(void *itp);
void fn_1_17B14(EVMAP *m, EVNODE *n);
void *fn_1_182DC();
void *fn_1_182E4();
void *fn_1_182E8();
void *fn_1_182F0();
EVINS *fn_1_182F4(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_18448(void *pv, u8 *a, u8 *b);
void fn_1_18488(FNSET *s, FNNODE *volatile n);
FNINS *fn_1_188E8(FNINS *out, FNSET *s, M711FUNCTOR **key);
FNSET *fn_1_18A24(FNSET *dst, FNSET *src);
void fn_1_18B28(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_18B68(FNNODE **out, FNSET *s, M711FUNCTOR **key);
EVNODE *fn_1_18C50(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_18D90(FNSET *s, FNNODE *parent, u8 left, u8 upd, M711FUNCTOR **key);
FNNODE *fn_1_18EDC(FNSET *dst, FNNODE *src);
void fn_1_195CC(u32 *p, u8 red);
void fn_1_195F8(FNNODE *n, u8 red);
u8 fn_1_19624(FNNODE *n);
void fn_1_19654(u32 *p, u32 v);
void fn_1_19668(FNSET *s, FNNODE **it);
void fn_1_197A4(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1A584(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_1A5DC(void *sv, s16 del);
M711VIEW *fn_1_1A660(M711VIEW *thisP, s16 del);
void *fn_1_1A6BC(void **thisP, s16 del);
f32 fn_1_1A714(f32 x);
void fn_1_1A72C();
void fn_1_1A730();
void *fn_1_1A734();
void fn_1_1A738();
void fn_1_1A73C();
void fn_1_1A740(void *alloc, void *p, s32 n);
void fn_1_1A768();
void fn_1_1A76C(void *alloc, void *p, s32 n);
void fn_1_1A794(void *alloc, void *elem);
void fn_1_1A7C0(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_1A814(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1A860(FNSET *dst, FNSET *src);
void fn_1_1A89C(void *alloc, s32 *dst, s32 *src);
void *fn_1_1A8D0(void *alloc, u32 n, void *hint);
M711VEC *fn_1_1A934(M711VEC *v, s16 del);
void fn_1_1A9C0(M711VEC *vp);
void fn_1_1AA1C(M711VEC *qv, M711QENT *first, M711QENT *last, u8 *a);
void fn_1_1AB9C(M711VEC *v, M711QENT *pos, u32 n, M711QENT *val);
void fn_1_1B2A0(M711VEC *qv);
void fn_1_1B324(M711PQ *qv, M711QENT *ent);
void *fn_1_1B3B8(M711PQ *v, u8 *volatile cmp, M711PQ *src);
void fn_1_1B49C(M711QENT *first, M711QENT *last, u8 *cmp);
void fn_1_1B5C4(M711QENT *first, M711QENT *last, u8 *cmp);
void fn_1_1B6E8(M711QENT *first, M711QENT *last, u8 *cmp);
void fn_1_1B870(M711QENT *first, s32 len, s32 hole, M711QENT *val, u8 *cmp);
void *fn_1_1B95C(s32 size, void *p);
void fn_1_1B964(char *msg);
void *fn_1_1B9A0(M711OBJ *thisP, s32 type);
void *fn_1_1BA24(M711VEC *v, s16 del);
void *fn_1_1BA7C(void *obj, s16 del);
M711REG *fn_1_1BAE8(M711REG *thisP);
SPRCACHE *fn_1_1BB74(SPRCACHE *m, s16 del);
void *fn_1_1BBF8(void *obj, s16 del);
void fn_1_1BE24(M711REG *reg, M711OBJ *obj);
void fn_1_1BF0C(void *obj);
void fn_1_1BF40(M711REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_1C25C(s32 key, void (*fn)(void));
void fn_1_1C364(s32 key, void (*fn)(void));
LNODE *fn_1_1C46C(s32 key);
s32 fn_1_1C4F8(s32 key);
void fn_1_1C5EC(s32 key, M711INTVEC *out);
SPRCACHE *fn_1_1C71C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C798(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C81C(SPRCACHE *m, s16 del);
void fn_1_1C898(REGNODE **out, REGMAP *m, s32 *key);
REGPAIR *fn_1_1C9A4(REGMAP *m, s32 *key);
u8 fn_1_1CACC(REGMAP *m, s32 *key);
void fn_1_1CC10(REGNODE **out, REGMAP *m, s32 *key);
void fn_1_1CD1C(SPRCACHE *m, SPRNODE *volatile n);
void *fn_1_1D17C();
void *fn_1_1D184();
REGINS *fn_1_1D188(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1D2DC(REGMAP *m, u8 *cmp, u8 *cmp2);
void fn_1_1D31C(SPRCACHE *m, SPRNODE *volatile n);
void *fn_1_1D77C();
void *fn_1_1D784();
REGINS *fn_1_1D788(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1D8DC(REGMAP *m, u8 *a, u8 *b);
SPRNODE *fn_1_1D91C(void *, void *, u8 left, u8 upd, void *);
SPRNODE *fn_1_1DA84(void *, void *, u8 left, u8 upd, void *);
void fn_1_1DBEC(REGMAP *m, REGNODE **it);
M711VIEW *fn_1_1DD28(M711VIEW *thisP, s16 del);
void fn_1_1DD84(LNODE *list, void (*fn)(void *obj));
void *fn_1_1DE74(M711VEC *v, s16 del);
void fn_1_1DECC();
void fn_1_1DED0();
void fn_1_1DED4();
void fn_1_1DED8();
void fn_1_1DEDC(void *alloc, void *p, s32 n);
void fn_1_1DF04();
void fn_1_1DF08(void *alloc, void *p, s32 n);
void fn_1_1DF30();
void fn_1_1DF34();
void *fn_1_1DF40(void *, s16 del);
void fn_1_1DFA4(LNODE *n);
void fn_1_1DFC8(LNODE *n, LNODE *pos);
void fn_1_1DFF8(LNODE *n, LNODE *pos);
void fn_1_1E028(LNODE *thisP, LNODE *other);
void fn_1_1E0B0(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1E168(LSNCMP cmp, LSN *head);
LSN *fn_1_1E810(LSN *a);
LSN *fn_1_1E864(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_1E910(s32 bit);
u8 fn_1_1E9A8(void);
void fn_1_1EA34(void);
void fn_1_1EAA4(void);
s32 fn_1_1EB6C();
void fn_1_1EB7C(void);
void *fn_1_1EBD4(M711VEC *v, s16 del);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void fn_1_1EEA4(void);
void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);
void GameShell_WinnerAdd(s32 player);
s32 GameShell_IsWinner(s32 player);
void GameShell_MesStart(void);
void GameShell_MesFinish(void);
u8 GameShell_MesDone(void);
void GameShell_ShowResult(void);
void GameShell_ShowRecord(s32 record);
void WipeFadeIn(void);
void WipeFadeOut(void);
void GameShell_Finish(void);
void *fn_1_1F5C4();
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
M711VIEW *fn_1_1F688(M711VIEW *thisP, s16 del);
void fn_1_1F6E4(void);
void *fn_1_1F764();
void fn_1_1F768(M711MODELREC *thisP);
M711MODELREC *fn_1_1F7E4(M711MODELREC *thisP, void *data);
M711MODELREC *fn_1_1F880(M711MODELREC *thisP, s32 dataNum);
void fn_1_1F8C4(M711MODELREC *thisP, s32 dataNum);
void *fn_1_1F964(M711MODELREC *thisP, void *fn);
s32 fn_1_1FA00(s32 n);
M711MODELREC *fn_1_1FA6C(M711MODELREC *thisP, s32 charNo, s32 kind);
M711MODELREC *fn_1_1FB80(M711MODELREC *thisP, M711MODELREC *volatile src);
M711MODELREC *fn_1_1FC30(M711MODELREC *thisP, M711MODELREC *src);
s16 fn_1_1FCE4(M711MODELREC *thisP, s16 id);
void fn_1_1FD2C(M711MODELREC *thisP, s32 attr);
void fn_1_1FD64(M711MODELREC *thisP, s32 attr);
u32 fn_1_1FD9C(M711MODELREC *thisP);
void fn_1_1FDD0(M711MODELREC *thisP, f32 *src);
void fn_1_1FE4C(M711MODELREC *thisP, Vec *v);
Vec *fn_1_1FE94(M711MODELREC *thisP, Vec *v);
void fn_1_1FEDC(M711MODELREC *thisP, Vec *v);
Vec *fn_1_1FF24(M711MODELREC *thisP, Vec *v);
void fn_1_1FF6C(M711MODELREC *thisP, f32 y);
f32 fn_1_1FFBC(M711MODELREC *thisP);
void fn_1_1FFF8(M711MODELREC *thisP, Vec *v);
void fn_1_20040(M711MODELREC *thisP, f32 s);
void fn_1_20088(M711MODELREC *thisP, f32 lvl);
void fn_1_200C0(M711MODELREC *thisP, s16 layer);
void fn_1_200F8(M711MODELREC *thisP, u16 bit);
u8 fn_1_20130(M711MODELREC *thisP, u16 bit);
void fn_1_2017C(M711MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_201E4(M711MODELREC *thisP, u8 dynamicF);
void fn_1_20228(M711MODELREC *thisP, Vec *v);
void fn_1_2026C(M711MODELREC *thisP, void *p);
Mtx *fn_1_2028C(M711MODELREC *thisP);
void fn_1_202AC(M711MODELREC *thisP, Mtx src);
void fn_1_20314(M711MODELREC *thisP, char *objName, Mtx mtx);
M711NODE *fn_1_20358(M711MODELREC *thisP, const char *name);
void fn_1_203A4(M711MODELREC *thisP, M711VEC *out);
void fn_1_20450(M711MODELREC *thisP, M711VEC *out, char *name);
M711INTVEC *fn_1_204E8(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_2057C(M711INTVEC *thisP, s16 del);
void fn_1_20608(M711MODELREC *thisP, M711VEC *out, M711VEC *names);
void fn_1_20784(M711MODELREC *thisP);
void fn_1_207B4(M711MODELREC *thisP, char *objName);
void fn_1_20818(M711MODELREC *thisP, char *objName);
void fn_1_2087C(M711MODELREC *thisP);
void fn_1_208AC(M711MODELREC *thisP);
void fn_1_208DC(M711MODELREC *thisP, char *objName);
void fn_1_20914(M711MODELREC *thisP);
void fn_1_20944(M711MODELREC *thisP, char *objName);
void fn_1_209A8(M711MODELREC *thisP, char *objName);
void fn_1_20A08(M711MODELREC *thisP, char *objName);
void fn_1_20A68(M711MODELREC *thisP, char *objName);
void fn_1_20AFC(M711MODELREC *thisP, char *objName);
Vec *fn_1_20B90(M711MODELREC *thisP, char *objName, Vec *out);
void fn_1_20BE0(M711MODELREC *thisP, f32 t);
void fn_1_20C18(M711MODELREC *thisP, f32 t);
void fn_1_20C50(M711MODELREC *thisP, f32 t);
void fn_1_20C88(M711MODELREC *thisP, f32 start, f32 end);
f32 fn_1_20D00(M711MODELREC *thisP);
f32 fn_1_20D84(M711MODELREC *thisP);
f32 fn_1_20DB8(M711MODELREC *thisP);
f32 fn_1_20DEC(M711MODELREC *thisP);
f32 fn_1_20E20(M711MODELREC *thisP);
f32 fn_1_20E54(M711MODELREC *thisP);
void fn_1_20E88(M711MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_20F90(M711MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_21030(M711MODELREC *thisP);
s32 fn_1_21098(M711MODELREC *thisP);
u8 fn_1_211C0(M711MODELREC *thisP);
void fn_1_21204(M711MODELREC *thisP);
void fn_1_21234(M711MODELREC *thisP);
void fn_1_21264(M711MODELREC *thisP, char *objName, u32 attr);
void fn_1_212A4(M711MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_212E4(M711MODELREC *thisP);
void fn_1_21314(M711MODELREC *thisP, char *objName, s16 dst);
void fn_1_21368(void);
void fn_1_2137C(void);
void **fn_1_21390(M711VEC *v, void **it);
void fn_1_21420(M711MT *r, u32 seed);
void fn_1_21494(M711MT *r, u32 *key, u32 len);
u32 fn_1_21658(M711MT *r);
u32 fn_1_217E4(M711MT *r);
f32 fn_1_2197C(M711MT *r);
f32 fn_1_21B40(M711MT *r);
f32 fn_1_21D04(M711MT *r);
f64 fn_1_21ED8(M711MT *r);
f32 fn_1_22250(M711MT *r);
void RandSeed(u32 seed);
s32 fn_1_22450(void);
s32 RandMod(s32 n);
f32 fn_1_224D4(void);
f32 fn_1_224FC(f32 scale);
f32 fn_1_22534(f32 a, f32 b);
void fn_1_22584(void);
Vec *fn_1_22FF4(const Vec *dir, Vec *up);
f32 fn_1_23090(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_23134(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
M711SHADOW *fn_1_233A0(M711SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
M711SHADOW *fn_1_235B8(M711SHADOW *s, s16 del);
void fn_1_2364C(M711SHADOW *s);
void fn_1_23660(M711SHADOW *s);
void fn_1_23674(M711SHADOW *s, u8 lowRes);
void fn_1_236D0(M711SHADOW *s, u8 *rgba);
void fn_1_23760(M711SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_237F4(M711SHADOW *s, f32 tpLvl);
void fn_1_23830(M711SHADOW *s, Vec *dir);
void fn_1_23864(M711SHADOW *s, M711INTVEC *src, u16 mask);
void fn_1_23A04(M711SHADOW *s, s32 val, u16 mask);
void fn_1_23AB4(M711SHADOW *s, s32 val, u16 mask);
void fn_1_23B6C(M711SHADOW *s, M711INTVEC *src, u16 mask);
void fn_1_23C18(M711SHADOW *s, s32 val, u16 mask);
void fn_1_23CDC(M711SHADOW *s, M711INTVEC *src, u16 mask);
void fn_1_23E7C(M711SHADOW *s);
void *fn_1_24258();
void fn_1_2425C(M711INTVEC *thisP);
M711INTVEC *fn_1_2428C(M711INTVEC *thisP, s16 del);
void fn_1_24320(M711INTVEC *thisP);
M711INTVEC *fn_1_24350(M711INTVEC *thisP, s16 del);
void fn_1_243DC(M711INTVEC *v, s32 *pos, M711IT *first, M711IT *last, u8 *tag);
void fn_1_248D4(M711INTVEC *v, s32 *pos, M711IT *first, M711IT *last, u8 *tag);
INTVEC *fn_1_24DCC(INTVEC *v, INTVEC *src);
void fn_1_24E48(INTVEC *v, s32 *first, s32 *last, u8 *tag);
static u32 VecAllocMax(void);
static u32 VecMaxSize2(M711INTVEC *vec);
static u32 VecMaxSize(M711INTVEC *vec);
static u32 VecCapacity(M711INTVEC *vec);
static s32 *VecEnd(M711INTVEC *vec);
static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result);
static void VecFill(s32 *dst, s32 n, s32 *val);
GAMESHELL *ShellGet(void);
f32 M711_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M711SNDVIEW *view);
static SPRNODE **SprRoot(SPRCACHE *m);
static SPRPAIR *SprDeref(SPRITER *it);
static u8 SprLess(u8 *self, s32 a, s32 b);
static SPRNODE *SprParentOf(SPRNODE *n);
static u8 SprIsRed(SPRNODE *n);
static f32 M711_Min1(f32 a, f32 b);
static f32 M711_Min2(f32 a, f32 b);
static f32 M711_Max1(f32 a, f32 b);
static f32 M711_Max2(f32 a, f32 b);
static f32 M711_Clamp01(f32 x);
static Vec *M711_VecDtor(Vec *x);
static void M711_BlendLook(M711LOOK *out, M711POSE *a, M711POSE *b, f32 t);
static EVNODE **EvRoot(EVMAP *m);
static FNNODE **FnRoot(FNSET *s);
static u8 EvLessR(u8 *self, s32 *a, s32 *b);
static u8 FnLessR(u8 *self, M711FUNCTOR **a, M711FUNCTOR **b);
static M711QENT *M711_QEntDtor(M711QENT *x);
static u8 QEntGt(M711QENT *a, M711QENT *b);
static REGNODE **RegRoot(REGMAP *m);
static u8 RegLess(u8 *self, s32 a, s32 b);
static u8 RegLessR(u8 *self, s32 *a, s32 *b);
static u8 RegLessR2(u8 *self, s32 *a, s32 *b);
static u8 LnEmpty(LNODE *l);
static u16 *S16V_Begin(M711S16VEC *v);

static u32 VecAllocMax(void)
{
    return M711_VEC_MAX;
}

static u32 VecMaxSize2(M711INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M711INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M711INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M711INTVEC *vec)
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

GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_2C;
}

#pragma dont_inline off
f32 M711_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M711SNDVIEW *view)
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
#pragma dont_inline reset

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
#pragma dont_inline reset

#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}
#pragma dont_inline reset

#pragma dont_inline off
static f32 M711_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}
#pragma dont_inline reset

#pragma dont_inline off
static f32 M711_Min2(f32 a, f32 b)
{
    return M711_Min1(a, b);
}
#pragma dont_inline reset

#pragma dont_inline off
static f32 M711_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
#pragma dont_inline reset

#pragma dont_inline off
static f32 M711_Max2(f32 a, f32 b)
{
    return M711_Max1(a, b);
}
#pragma dont_inline reset

#pragma dont_inline off
static f32 M711_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}
#pragma dont_inline reset

#pragma dont_inline off
static Vec *M711_VecDtor(Vec *x)
{
    return x;
}
#pragma dont_inline reset

#pragma dont_inline off
static void M711_BlendLook(M711LOOK *out, M711POSE *a, M711POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, 1.0f - t);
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

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 FnLessR(u8 *self, M711FUNCTOR **a, M711FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline reset

#pragma dont_inline off
static M711QENT *M711_QEntDtor(M711QENT *x)
{
    return x;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 QEntGt(M711QENT *a, M711QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}
#pragma dont_inline reset

#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline reset

static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

#pragma dont_inline off
static u16 *S16V_Begin(M711S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}
#pragma dont_inline reset

static inline u8 M711_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}

static inline LNODE *LnFirst1(LNODE *h)
{
    return h->next;
}

static inline LNODE *LnFirst2(LNODE *h)
{
    return LnFirst1(h);
}

static inline LNODE *LnNext(LNODE *n)
{
    return n->next;
}


void (*M711Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}

#pragma dont_inline off
void fn_1_27F28(void)
{
    GAMESHELL *tmp = H_ShellGet();
    GAMESHELL *shell = tmp;

    shell->mesId = GMesCreate(2, 1);
}
#pragma dont_inline reset


#pragma dont_inline on
#pragma dont_inline reset


void fn_1_DBA0(HUD *hud, int idx)
{
    *((u8 *)hud + idx * 0x2C + 0x1C) = 1;
}

void fn_1_DBB4(HUD *hud)
{
    hud->unk13 = 1;
}


#pragma dont_inline off
s32 fn_1_E348(s32 id)
{
    return HuAudFXPlay(id);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F7A0(s32 player)
{
    GAMESHELL *shell = H_ShellGet();
    s32 *winner = shell->winner;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = player;
            break;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F8E8(void)
{
    GAMESHELL *shell = H_ShellGet();

    shell->mesId = GMesCreate(2, 1);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline reset


/* Game constructor: shell, game thread (0x8000 byte stack), event registry and the minigame timer. */
/* Game constructor: shell, game thread (0x8000 byte stack) and the event broadcaster. */
#pragma dont_inline on
M711GAME *fn_1_0(M711GAME *thisP)
{
    GameShell_ctor(&thisP->shell);
    fn_1_250B0(thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_0;
    *(void **)thisP->thread = (u8 *)lbl_1_data_0 + 0x18;
    fn_1_1BAE8((M711REG *)&thisP->broadcasterVtbl);
    return thisP;
}
#pragma dont_inline reset

M711GAME *fn_1_68(M711GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_0;
        *(void **)thisP->thread = (u8 *)lbl_1_data_0 + 0x18;
        fn_1_1BBF8(&thisP->broadcasterVtbl, -1);
        fn_1_2512C((void *)thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

void fn_1_F4(M711GAME *game)
{
    void *stage;
    void *o2;
    void *o3;
    void *o4;
    void *o5;
    void *o6;
    void *o7;
    void *player;
    s32 i;

    fn_1_21368();
    RandSeed(OSGetTick());
    stage = fn_1_12BF4(0x28);
    if (stage != 0) {
        stage = fn_1_65CC(stage);
    }
    o2 = fn_1_12BF4(0x540);
    if (o2 != 0) {
        o2 = fn_1_2F94(o2);
    }
    o3 = fn_1_12BF4(0x130);
    if (o3 != 0) {
        o3 = fn_1_B7C0(o3);
    }
    o4 = fn_1_12BF4(0x18);
    if (o4 != 0) {
        o4 = fn_1_44E4(o4);
    }
    o5 = fn_1_12BF4(0xB4);
    if (o5 != 0) {
        o5 = fn_1_AEC4(o5);
    }
    o6 = fn_1_12BF4(0x20);
    if (o6 != 0) {
        o6 = fn_1_C9B4(o6);
    }
    o7 = fn_1_12BF4(0x20);
    if (o7 != 0) {
        o7 = fn_1_608(o7);
    }
    for (i = 0; i < 4; i++) {
        player = fn_1_12BF4(0xF4);
        if (player != 0) {
            player = fn_1_6D9C(player, i);
        }
    }
}

/* fn_1_1FD8 <- m716DLL:fn_1_1DDC (100%) */
/* Game update (vtable data_120 +0x10): runs the script thread, the event hub and the engine objects. */
#pragma dont_inline on
void fn_1_244(GAMEOBJ *thisP)
{
    ThreadResume((struct CThread_s *)&thisP->thrVtbl, 0);
    fn_1_1EA34();
    fn_1_73BC();
    EngineUpdateB();
}
#pragma dont_inline reset

/* Vtable 0x2C (thread run): the whole minigame script. Never returns; the shell ends the minigame. */
void fn_1_280(M711GAME *game)
{
    s32 bgm;
    s32 mdl;
    u8 ending;

    fn_1_EBD0(1, 0x30, 0x50, 1.2f);
    fn_1_1E910(0);
    WipeFadeIn();
    while (fn_1_1E9A8() == 0) {
        ThreadYield(game->thread, 0);
    }
    bgm = HuAudBGMPlay(0x36);
    fn_1_1E910(1);
    GameShell_MesStart();
    while (GameShell_MesDone() == 0) {
        ThreadYield(game->thread, 0);
    }
    ending = 0;
    fn_1_1E910(2);
    fn_1_EB50(0x54A);
    mdl = fn_1_EB50(0x54E);
    while (fn_1_4E4((GAME *)game) == 0) {
        if (ending == 0 && fn_1_6C70() != 0) {
            ending = 1;
            HuAudSStreamFadeOut(bgm, 1000);
            GameShell_MesFinish();
        }
        ThreadYield(game->thread, 0);
    }
    fn_1_EB78(mdl);
    fn_1_3B8((GAME *)game);
    GameShell_Finish();
    while (1) {
        ThreadYield(game->thread, -1);
    }
}

/* End sequence: finish message, fade out, result scene (fn_1_7460/fn_1_7734), fade in, jingle (0x6A when
   fn_1_7AE0 reports a draw, else 0x68), result display, then wait for it. */
#pragma dont_inline on
void fn_1_3B8(GAME *game)
{
    u8 *thr;
    u8 *thr2;
    s32 frames;
    u8 draw;

    for (frames = 0; (f32)frames < SecToFramesF32(1.5f); frames++) {
        ThreadYield(game->thread, 0);
    }
    fn_1_1E910(3);
    thr = (u8 *)game;
    if (thr != 0) {
        thr += 0x30;
    }
    GameShell_FadeOutWait(thr);
    fn_1_7460();
    if (_CheckFlag(GAME_FLAG_NO_RESULT) == 0) {
        fn_1_7734();
        fn_1_1E910(4);
        thr2 = (u8 *)game;
        if (thr2 != 0) {
            thr2 += 0x30;
        }
        GameShell_FadeInWait(thr2);
        draw = fn_1_7AE0();
        HuAudJinglePlay(draw != 0 ? 0x6A : 0x68);
        GameShell_ShowResult();
        while (GameShell_MesDone() == 0) {
            ThreadYield(game->thread, 0);
        }
    }
}
#pragma dont_inline reset

u8 fn_1_4E4(GAME *game)
{
    u8 *tmp = lbl_1_bss_24;
    u8 *mid = tmp;
    u8 *res = mid;

    return res[0x35];
}

#pragma dont_inline on
void *fn_1_520(void *a)
{
    return a;
}
#pragma dont_inline reset

void fn_1_524(void)
{
    fn_1_6CF8();
    fn_1_1EAA4();
}

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_55C(void)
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
#pragma dont_inline reset

#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

/* Adjustor thunks of the game object's secondary bases. */
/* Adjustor thunks of the game object's secondary bases. */
#pragma dont_inline on
asm void fn_1_5F8(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_280
}
#pragma dont_inline reset

/* Adjustor thunks of the game object's secondary bases. */
/* Adjustor thunks of the game object's secondary bases. */
#pragma dont_inline on
asm void fn_1_600(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_68
}
#pragma dont_inline reset

/* Motion owner ctor (the bss_C singleton): stage models, motion table, the shadow ring, and one marker per stage joint. */
M711MOTOWNER *fn_1_608(M711MOTOWNER *thisP)
{
    s32 i;
    M711MOTOWNER *self;
    M711S16VEC *vec;
    s32 j;
    u8 *base;
    void *child;
    M711S16VEC *vec0;
    M711MOTOWNER *self2;
    s16 id;
    f32 deg;
    f32 rad;
    Vec pos;

    self = thisP;
    self2 = self;
    fn_1_1DF34(&self2->base.node);
    self->base.vtbl = lbl_1_data_17C;
    self->base.phase = 0;
    fn_1_1DFF8(&self->base.node, &(*(LNODE *)&lbl_1_bss_3B4));
    base = (u8 *)&thisP->motions;
    if (base != 0) {
        base -= 0x10;
    }
    lbl_1_bss_C = base;
    thisP->base.vtbl = lbl_1_data_168;
    vec0 = &thisP->motions;
    vec = vec0;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_1F880(&thisP->model, 0x5A0011);
    fn_1_1F880(&thisP->model2, 0x5A0015);
    fn_1_1FD2C(&thisP->model, 1);
    thisP->motions.count = 0;
    fn_1_2A98(&thisP->motions, 3);
    fn_1_A84((M711LOADER *)thisP, 0x5A0012);
    fn_1_A84((M711LOADER *)thisP, 0x5A0013);
    fn_1_A84((M711LOADER *)thisP, 0x5A0014);
    for (i = 0; i < 33; i++) {
        deg = 360.0f * ((i & 31) / 32.0f) - 180.0f;
        deg += 90.0f;
        if (deg > 180.0f) {
            deg -= 360.0f;
        }
        rad = M_PI * deg / 180.0;
        lbl_1_bss_3C[i].x = 50.0 * cos(rad);
        lbl_1_bss_3C[i].y = 0.0f;
        lbl_1_bss_3C[i].z = 50.0 * sin(rad);
    }
    id = (s16)(s32)thisP->model2.model;
    Hu3DMotionCalc(id);
    for (j = 0; j < 20; j++) {
        fn_1_C80((u8 *)thisP, &pos, j);
        child = fn_1_12BF4(0x3C);
        if (child != 0) {
            child = fn_1_D08(child, &thisP->model, &pos);
        }
        fn_1_209A8(&thisP->model2, (char *)lbl_1_data_DC[j]);
    }
    return thisP;
}

#pragma dont_inline off
M711MODELREC *fn_1_904(M711MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1FCE4((M711MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_12CF4(r);
        }
    }
    return r;
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M711INTVEC *fn_1_964(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_12CF4(d);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

M711INTVEC *fn_1_9F8(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_12CF4(d);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Loads a joint motion from a data file and appends it to the motion table. */
s16 fn_1_A84(M711LOADER *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)thisP->model;
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = &thisP->motions.data;
    u16 *at = *dp + thisP->motions.count;

    fn_1_26E8(&thisP->motions, at, 1, (u16 *)&mot);
    return mot;
}

/* Destructor of the motion owner (the bss_C singleton): kills its models, frees the motion table, clears the singleton. */
M711MOTOWNER *fn_1_B1C(M711MOTOWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_168;
        fn_1_1034();
        if (&thisP->model2 != 0) {
            if (&thisP->model2 != 0) {
                fn_1_1FCE4(&thisP->model2, -1);
            }
        }
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1FCE4(&thisP->model, -1);
            }
        }
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    u16 *const *p = &thisP->motions.data;

                    if (*p != 0) {
                        u16 **q = &thisP->motions.data;
                        u16 *d = *q;

                        fn_1_12CF4(d);
                    }
                }
            }
        }
        if (&thisP->motions != 0) {
            lbl_1_bss_C = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_17C;
            if (thisP != 0) {
                fn_1_1DF40(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

void fn_1_C60(void)
{
    fn_1_1128();
}

/* Position of the idx-th joint of the model at +0x1E. */
void fn_1_C80(u8 *volatile thisP, Vec *volatile out, s32 volatile idx)
{
    s16 id = (s16)*(s16 *)(thisP + 0x1E);

    Hu3DModelObjPosGet(id, (char *)((s32 *)lbl_1_data_DC)[idx], (HuVecF *)out);
}

/* Phase handler: every phase finishes at once. */
void fn_1_CE0(M711FIELD *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
    }
}

static inline void MoverStateSet(M711MOVER *thisP, M711DELEGATE state)
{
    thisP->state = state;
}

/* Mover ctor: model copied from src at pos, facing the camera side, draw hook, random first decision time, motion 0
 * and the idle state. */
#pragma dont_inline off
M711MOVER *fn_1_D08(M711MOVER *thisP, M711MODELREC *volatile src, Vec *pos)
{
    M711MOVER *self = thisP;
    HU3DMODEL *hook;
    f64 angle;

    fn_1_1DF34(&self->node);
    fn_1_1FB80(&thisP->model, src);
    thisP->pos = *pos;
    thisP->unk34 = 0;
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_1D4);
    thisP->curMot = -1;
    fn_1_200C0(&thisP->model, 5);
    fn_1_200F8(&thisP->model, 1);
    fn_1_1FD2C(&thisP->model, 1);
    fn_1_1FD2C(&thisP->model, 0x4000);
    fn_1_20040(&thisP->model, 1.0f);
    thisP->hook = Hu3DHookFuncCreate(fn_1_22E8);
    Hu3DModelLayerSet(thisP->hook, 3);
    hook = &Hu3DData[thisP->hook];
    hook->hookData = thisP;
    angle = (f32)(180.0 * (atan2(thisP->pos.x, 30000.0f - thisP->pos.z) / M_PI));
    thisP->rot.x = 0.0f;
    thisP->rot.y = -angle;
    thisP->rot.z = 0.0f;
    thisP->timer = SecToFramesF32(fn_1_224D4()) + SecToFrames(1);
    fn_1_1204(thisP, 0, 0);
    MoverStateSet(thisP, lbl_1_data_12C);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_F3C(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

M711SPARK *fn_1_F94(M711SPARK *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1FCE4(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1DF40(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_1020(void)
{
    lbl_1_bss_1DC = 1;
}
#pragma dont_inline reset

/* Deletes every spark, last first. */
void fn_1_1034(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_1D4)) {
        LNODE *tmp = lbl_1_bss_1D4.prev;
        LNODE *tmp2 = tmp;
        M711SPARK *o = (M711SPARK *)tmp2;

        if (o != 0) {
            Hu3DModelKill(o->sound);
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1FCE4(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1DF40(&o->node, 0);
            }
            fn_1_12CF4(o);
        }
    }
}

/* Per frame update of all markers. */
#pragma dont_inline on
#pragma dont_inline off
/* @@TODO fn_1_1128 */
#pragma dont_inline reset
#pragma dont_inline reset

void fn_1_1158(register M711SPARK *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    fn_1_11A4(thisP);
    asm { /* MATCH HACK */
        lwz r3, thisP->count
        addi r0, r3, 1
        stw r0, thisP->count
    }
}

void fn_1_11A4(M711SPARK *thisP)
{
    if (lbl_1_bss_1DC != 0) {
        fn_1_1FD64(&thisP->model, 1);
    }
    fn_1_1FEDC(&thisP->model, &thisP->rot);
    fn_1_1FE4C(&thisP->model, &thisP->pos);
}

/* DRAFT: adapted from a similar function (REL:fn_1_AE80, 88% similar); behavior not verified. */
/* Blends to motion motIdx (looping unless loop is 0... the engine flag is set when loop == 0). */
#pragma dont_inline off
/* Blends to motion motIdx (looping unless loop is 0... the engine flag is set when loop == 0). */
void fn_1_1204(M711MOVER *thisP, s32 idx, u8 volatile loop)
{
    M711BSSCOBJ *view;
    s16 motion;
    M711BSSCOBJ *t1 = (M711BSSCOBJ *)lbl_1_bss_C;
    M711BSSCOBJ *t2 = t1;
    s16 id0;
    s16 id;
    s16 *m;
    u32 attr;

    view = t2;
    id0 = (s16)(s32)thisP->model.model; // MATCH HACK
    id = id0;
    m = (s16 *)fn_1_2670(&view->motions, idx);
    motion = *m;

    if (thisP->curMot != idx) {
        Hu3DModelAttrReset(id, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(id, motion, 0.0f, 8.0f, attr);
        thisP->curMot = idx;
    }
}
#pragma dont_inline reset

static inline void *MotOwnerInstance(void)
{
    return lbl_1_bss_C;
}
static inline M711BSSCOBJ *MotOwnerGet(void)
{
    return (M711BSSCOBJ *)MotOwnerInstance();
}

static inline s16 ModelIdGet(M711MODELREC *r)
{
    return (s16)(s32)r->model;
}

static inline s16 *MotionAt(M711S16VEC *v, s32 idx)
{
    return (s16 *)fn_1_2670(v, idx);
}

static inline void MoverMotionSet(M711MOVER *thisP, s32 idx, u32 attr)
{
    M711BSSCOBJ *view = MotOwnerGet();
    s16 kid = ModelIdGet(&thisP->model);
    s16 motion = *MotionAt(&view->motions, idx);

    if (thisP->curMot != idx) {
        Hu3DModelAttrReset(kid, 0x40000002);
        Hu3DMotionShiftSet(kid, motion, 0.0f, 8.0f, attr);
        thisP->curMot = idx;
    }
}

/* Decision without the timer (no reference to it found): same choice as fn_1_1694. */
void fn_1_12D4(M711MOVER *thisP)
{
    s32 mode;

    mode = fn_1_1EB6C();
    if (mode == 3) {
        M711_SET_CB(thisP->state, lbl_1_data_138);
        return;
    }
    switch (fn_1_22450() & 3) {
        case 0:
            thisP->timer = 10;
            MoverMotionSet(thisP, 1, 0);
            M711_SET_CB(thisP->state, lbl_1_data_144);
            break;
        case 1:
        case 2:
            thisP->timer = SecToFramesF32(fn_1_224D4()) + SecToFrames(1);
            MoverMotionSet(thisP, 2, 0x40000001);
            M711_SET_CB(thisP->state, lbl_1_data_150);
            break;
        default:
            thisP->timer = SecToFramesF32(fn_1_224D4()) + SecToFrames(1);
            MoverMotionSet(thisP, 0, 0x40000001);
            M711_SET_CB(thisP->state, lbl_1_data_15C);
            break;
    }
}

/* Idle state: when the timer runs out pick the next action (waves, motion 1, for 10 frames; walks, motion 2, or idles,
 * motion 0, for 1 to 2 s). In mode 3 it falls instead. */
void fn_1_1694(M711MOVER *thisP)
{
    if (--thisP->timer < 0) {
        fn_1_12D4(thisP);
    }
}

/* Wave state (motion 1): like fn_1_1694, but also waits for the motion to end. */
void fn_1_1A68(M711MOVER *thisP)
{
    if (--thisP->timer < 0 && Hu3DMotionEndCheck(ModelIdGet(&thisP->model))) {
        fn_1_12D4(thisP);
    }
}

/* Walk state (motion 2): same decision as fn_1_1694 when its timer runs out. */
void fn_1_1E58(M711MOVER *thisP)
{
    if (--thisP->timer < 0) {
        fn_1_12D4(thisP);
    }
}

/* Player falls: motion 2, played once. */
void fn_1_222C(M711MOVER *thisP)
{
    s16 motion;
    M711BSSCOBJ *view;
    M711S16VEC *mv;
    M711BSSCOBJ *t1 = (M711BSSCOBJ *)lbl_1_bss_C;
    M711BSSCOBJ *t2 = t1;
    s16 k;
    s16 *mp;
    s16 kid;
    s16 *m;

    view = t2;
    k = (s16)(s32)thisP->model.model; // MATCH HACK
    kid = k;
    mv = &view->motions;
    mp = (s16 *)fn_1_2670(mv, 2);
    m = mp;
    motion = *m;

    if (thisP->curMot != 2) {
        Hu3DModelAttrReset(kid, 0x40000002);
        Hu3DMotionShiftSet(kid, motion, 0.0f, 8.0f, 0x40000001);
        thisP->curMot = 2;
    }
}

/* Model draw hook: binds the hook's texture object. */
void fn_1_1128(void)
{
    fn_1_2D3C(&lbl_1_bss_1D4, (void (*)(M711SHOT2 *))fn_1_1158);
}

void fn_1_22E8(HU3D_MODEL *model, Mtx *volatile mtx)
{
    void *hook;

    Hu3DModelObjDrawInit();
    hook = model->hookData;
    fn_1_2330(hook, mtx);
}

void fn_1_2330(M711MOVER *obj, Mtx *mtx)
{
    fn_1_2360(obj, mtx);
}

/* Draws the player's shadow: a black fan (alpha 128 in the middle) on the ring in bss_3C. */
void fn_1_2360(M711MOVER *thisP, Mtx *volatile mtx)
{
    s32 i;

    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 34);
    GXPosition3f32(thisP->pos.x, 1.0f + thisP->pos.y, thisP->pos.z);
    GXColor4u8(0, 0, 0, 128);
    for (i = 0; i < 33; i++) {
        GXPosition3f32(thisP->pos.x + lbl_1_bss_3C[i].x, 2.0f + thisP->pos.y, thisP->pos.z + lbl_1_bss_3C[i].z);
        GXColor4u8(0, 0, 0, 0);
    }
}

M711INTVEC *fn_1_25EC(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_12CF4(d);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* vector<s16>::at(idx) (motion table of a player). */
#pragma dont_inline on
s16 *fn_1_2670(M711S16VEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s16 **dp = (s16 **)&thisP->data;

        return *dp + idx;
    }
}
#pragma dont_inline reset

/* vector<s16>::insert(pos, n, value). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_26E8 {
extern "C" char lbl_1_data_1CB[];
extern "C" char lbl_1_data_1AE[];
extern "C" void fn_1_26E8(__vector<u16, lbl_1_data_1CB> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1AE);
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
#pragma dont_inline reset

/* vector<s16>::reserve(n) for the motion table. */
#pragma dont_inline off
void fn_1_2A98(M711S16VEC *v, u32 n)
{
    M711S16VEC *volatile al; /* MATCH HACK */
    u32 volatile max1;
    u32 volatile max2;
    M711S16VEC *volatile al0;
    u16 *old;
    u16 **pd2;
    u16 *nbuf;
    M711S16VEC *v2;
    u16 **pd;
    u16 **pd3;
    M711S16VEC *v3;
    u16 *nb2;
    u16 *end;
    u16 *nb;
    s32 cnt;
    M711S16VEC *v1;
    u32 max0;

    v2 = v;
    if (n > (u32)v2->unk0) {
        v1 = v;
        max0 = 0x7FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], "vector::reserve length error\n");
            fn_800F6464();
        }
        pd = &v->data;
        old = *pd;
        pd2 = &v->data;
        al0 = v;
        al = al0;
        nbuf = fn_1_12BF4(n * sizeof(u16));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        nb2 = nbuf;
        *pd2 = nb2;
        if (old != 0) {
            pd3 = &v->data;
            nb = *pd3;
            end = old + v->count;
            cnt = end - old;
            memcpy(nb, old, cnt * sizeof(u16));
            fn_1_12CF4(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_2BC0(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Base object dtor: reset the vtable, unlink from the type list. */
#pragma dont_inline on
void *fn_1_2C1C(void *obj, s16 del)
{
    if (obj != 0) {
        ((M711OBJ *)obj)->vtbl = (void **)lbl_1_data_17C;
        if (obj != 0) {
            fn_1_1DF40((LNODE *)obj, 0);
        }
        if (del > 0) {
            fn_1_12CF4(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_2C88(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_2CE0(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_2CE4(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2D3C(LNODE *list, void (*volatile func)(M711SHOT2 *))
{
    LNODE *end = list;
    LNODE *first = list->next;
    LNODE *it = first;

    fn_1_2D9C(it, end, (void (*volatile)(M711SHOT *))func);
}
#pragma dont_inline reset

void fn_1_2D9C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M711SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: frame counts (2 s, 3.5 s, 3.5 s) and the spark list, destroyed at exit. */
void fn_1_2DFC(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_30 = 120;
    lbl_1_bss_34 = (s32)SecToFramesF(3.5);
    lbl_1_bss_38 = (s32)SecToFramesF(3.5);
    l = &lbl_1_bss_1D4;
    fn_1_1DF34((M711LNODE *)l);
    l2 = l;
    fn_1_12A24(l2, fn_1_2CE4, lbl_1_bss_1C8);
}

/* Allocates and constructs the game object, then starts its shell with one actor slot at priority 0x2000. */
void ObjectSetup(void)
{
    M711GAME *game = (M711GAME *)fn_1_12BF4(0x398);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_0(game);
    }
    shell = (GAMESHELL *)game;
    GameShell_Start(shell, 1, 0x2000);
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_2F14(void)
{
    lbl_1_bss_1E0 = SecToFrames(2);
    lbl_1_bss_1E4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_1E8 = (s32)SecToFramesF(3.5);
}

/* Camera ctor: registers the listener, sets up camera 1 and the shadow caster. */
M711CAMERA *fn_1_2F94(M711CAMERA *thisP)
{
    M711LISTENER *base = &thisP->base;
    M711LISTENER *b2 = base;
    u8 *self;
    void *shadow;

    fn_1_1DF34((M711LNODE *)b2);
    base->vtbl = ((u8 *)lbl_1_data_17C);
    base->phase = 0;
    fn_1_1DFF8((M711LNODE *)base, (M711LNODE *)lbl_1_bss_3B4);
    self = (u8 *)&thisP->look;
    if (self != 0) {
        self -= 0x10;
    }
    (*(M711CAMERA * *)&lbl_1_bss_24) = (M711CAMERA *)self;
    thisP->base.vtbl = lbl_1_data_284;
    thisP->active = 1;
    thisP->done = 0;
    thisP->time = 0;
    thisP->state = lbl_1_data_208;
    thisP->unk48 = 0;
    thisP->camModel = -1;
    fn_1_16264(&thisP->shadowLook);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_155DC(&thisP->shadowLook.look, (M711POSE *)&lbl_1_rodata_B0);
    shadow = fn_1_12BF4(0x1C4);
    if (shadow != 0) {
        shadow = fn_1_233A0(shadow, 1, (Vec *)&lbl_1_rodata_CC, 5.0f);
    }
    thisP->shadow = shadow;
    Hu3DShadowTPLvlSet(0.2f);
    fn_1_3758(thisP);
    return thisP;
}

#pragma dont_inline off
#pragma cplusplus on
/* C++ view of M711LISTENER: the deleting destructor is its first virtual. */
class M711ListenerV {
public:
    void *link[2];
    virtual M711ListenerV *vdtor(s16 del);
};
extern "C" M711CAMERA *fn_1_30F0(M711CAMERA *cam, s16 del)
{
    if (cam != 0) {
        M711LISTENER *shadow;

        cam->base.vtbl = lbl_1_data_284;
        if (cam->camModel >= 0) {
            Hu3DModelKill(cam->camModel);
            cam->camModel = -1;
        }
        shadow = cam->shadow;
        if (shadow != 0) {
            shadow = (M711LISTENER *)((M711ListenerV *)shadow)->vdtor(1);
        }
        if (&cam->look != 0) {
            lbl_1_bss_24 = NULL;
        }
        if (cam != 0) {
            cam->base.vtbl = lbl_1_data_17C;
            if (cam != 0) {
                fn_1_1DF40(&cam->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(cam);
        }
    }
    return cam;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Camera state: when the motion ends, switch to the next state. */
void fn_1_31D8(M711CAMERA *thisP)
{
    if (Hu3DMotionEndCheck(thisP->camModel)) {
        M711_SET_CB(thisP->state, lbl_1_data_214);
        thisP->base.phase &= ~1;
    }
}

/* Camera state: when the motion ends, switch to the next state. */
void fn_1_3254(M711CAMERA *thisP)
{
    if (Hu3DMotionEndCheck(thisP->camModel)) {
        M711_SET_CB(thisP->state, lbl_1_data_220);
        thisP->base.phase &= ~2;
    }
}

/* Camera state: scatters effects in front of the camera until the motion ends. */
void fn_1_32D0(M711CAMERA *thisP)
{
    Mtx m;
    Vec c;
    Vec a;
    Vec b;

    if (++thisP->time > SecToFramesF32(8.0f)) {
        fn_1_1020();
    }
    if (thisP->active != 0 && (fn_1_22450() & 3) == 0) {
        void *obj;

        fn_1_3DA0(thisP, m, &c);
        a.x = 100.0f * (12.0f * fn_1_224D4()) - 600.0;
        a.y = 100.0f * (12.0f * fn_1_224D4()) - 600.0;
        a.z = -6000.0f;
        PSMTXMultVec(m, &a, &a);
        a.x += c.x;
        a.y += c.y;
        a.z += c.z;
        b.x = 0.0f;
        b.y = 0.0f;
        b.z = 100.0f;
        PSMTXMultVec(m, &b, &b);
        obj = fn_1_12BF4(0x28);
        if (obj != 0) {
            obj = fn_1_57CC(obj, &a, &b);
        }
    }
    if (Hu3DMotionEndCheck(thisP->camModel)) {
        M711_SET_CB(thisP->state, lbl_1_data_22C);
        thisP->done = 1;
    }
}

#pragma dont_inline on
void *fn_1_34F8(void *a)
{
    return a;
}
#pragma dont_inline reset

/* Unused variant of the camera update: refits the shadow to the four player positions. */
#pragma dont_inline off
void fn_1_34FC(M711CAMERA *thisP)
{
    M711VPORT vp;
    M711INTVEC list;
    M711INTVEC *lp0;
    M711INTVEC *lp;
    M711SFOCUS *f;
    s32 i;
    Vec pts[4];
    M711SFOCUS *focus2;
    M711SFOCUS *focus1;
    M711SFOCUS *focus3;
    M711SFOCUS *focus4;
    s32 *data;
    s32 *at;

    fn_1_1487C(&vp);
    fn_1_14988(&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_9B38(pts);
    for (i = 0; i < 4; i++) {
        f = (M711SFOCUS *)lbl_1_bss_1F0 + i;
        focus1 = f;
        focus2 = focus1;
        focus3 = focus2;
        focus3->pos.x = pts[i].x;
        focus3->pos.y = pts[i].y;
        focus3->pos.z = pts[i].z;
        focus4 = f;
        focus4->radius = 500.0f;
        at = list.data + list.count;
        VecInsert(&list, at, 1, (s32 *)&f);
    }
    fn_1_23864((M711SHADOW *)thisP->shadow, &list, 1);
    if (list.data != 0) {
        data = list.data;
        fn_1_12CF4(data);
    }
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M711INTVEC *fn_1_3634(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_12CF4(d);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

M711INTVEC *fn_1_36C8(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_12CF4(d);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void *fn_1_3754(void *a)
{
    return a;
}
#pragma dont_inline reset

/* Samples the camera path: plays the camera motion and records the eye position at 101 steps, and finds the time where
 * the camera looks up. */
void fn_1_3758(M711CAMERA *thisP)
{
    f32 maxT;
    f32 step;
    f32 t;
    Mtx m;
    Vec v;
    s32 i;
    s32 j;

    fn_1_3EB4(thisP, 0x5A0009);
    maxT = Hu3DMotionMaxTimeGet(thisP->camModel);
    t = 0.0f;
    step = maxT / 100.0f;
    thisP->maxTime = maxT;
    for (i = 0; i < 0x65; i++) {
        Hu3DMotionTimeSet(thisP->camModel, t);
        Hu3DCameraMotionExec(thisP->camModel);
        fn_1_13894((M711CAMENT *)&thisP->look, 1);
        fn_1_1358C(&thisP->look, m);
        PSMTXMultVec(m, (Vec *)&lbl_1_rodata_10C, &thisP->path[i]);
        t += step;
    }
    t = 0.0f;
    for (j = 0; j < (s32)maxT; j++) {
        Hu3DMotionTimeSet(thisP->camModel, t);
        Hu3DCameraMotionExec(thisP->camModel);
        fn_1_13894((M711CAMENT *)&thisP->look, 1);
        fn_1_1358C(&thisP->look, m);
        PSMTXMultVec(m, (Vec *)&lbl_1_rodata_10C, &v);
        if (v.y <= 270.0f) {
            thisP->endTime = t;
            break;
        }
        t += 1.0f;
    }
    printf(lbl_1_data_238, maxT);
    printf(lbl_1_data_244, thisP->endTime);
    fn_1_3FD4((u8 *)thisP);
}

/* Phase handler: loads the camera motion of the phase (0x5A0007..0x5A000A) and switches to its state. */
void fn_1_392C(M711CAMERA *thisP, s32 phase)
{
    switch (phase) {
        case 0:
            fn_1_3EB4(thisP, 0x5A0007);
            M711_SET_CB(thisP->state, lbl_1_data_254);
            break;
        case 1:
            fn_1_3EB4(thisP, 0x5A0008);
            M711_SET_CB(thisP->state, lbl_1_data_260);
            break;
        case 2:
            fn_1_3EB4(thisP, 0x5A0009);
            M711_SET_CB(thisP->state, lbl_1_data_26C);
            thisP->base.phase &= ~(1L << phase);
            break;
        case 3:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 4:
            fn_1_3EB4(thisP, 0x5A000A);
            M711_SET_CB(thisP->state, lbl_1_data_278);
            thisP->base.phase &= ~(1L << phase);
            break;
    }
}

/* Per frame: refits the shadow to the four player positions, runs the state, updates the shadow view. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_3AF8(M711CAMERA *cam)
{
    Vec pts[4];
    M711VPORT vp;
    M711INTVEC list;
    Vec *pt;
    M711INTVEC *lp0;
    M711INTVEC *lp;
    M711SFOCUS *f;
    s32 i;
    M711SFOCUS *focus2;
    M711SFOCUS *focus1;
    M711SFOCUS *focus3;
    M711SFOCUS *focus4;
    s32 *data;
    s32 *at;

    fn_1_1487C(&vp);
    fn_1_14988(&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_9B38(pts);
    for (i = 0; i < 4; i++) {
        f = (M711SFOCUS *)lbl_1_bss_1F0 + i;
        pt = &pts[i];
        focus1 = f;
        focus2 = focus1;
        focus3 = focus2;
        focus3->pos.x = pt->x;
        focus3->pos.y = pt->y;
        focus3->pos.z = pt->z;
        focus4 = f;
        focus4->radius = 500.0f;
        at = list.data + list.count;
        VecInsert(&list, at, 1, (s32 *)&f);
    }
    fn_1_23864((M711SHADOW *)cam->shadow, &list, 1);
    if (list.data != 0) {
        data = list.data;
        fn_1_12CF4(data);
    }
    if (fn_1_12AAC(&cam->state)) {
        (((M711PtmfObj *)cam)->*(*(M711PTMFN0 *)&cam->state))();
    }
    fn_1_162C8(&cam->shadowLook, 0, 1);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Position along the sampled camera path at time t. */
#pragma dont_inline on
void fn_1_3C4C(M711CAMERA *thisP, Vec *out, f32 t)
{
    f32 step = thisP->maxTime / 100.0f;
    s32 idx = (s32)(t / step);

    if (idx < 0x65) {
        f32 frac = (t - step * idx) / step;

        out->x = thisP->path[idx].x + frac * (thisP->path[idx + 1].x - thisP->path[idx].x);
        out->y = thisP->path[idx].y + frac * (thisP->path[idx + 1].y - thisP->path[idx].y);
        out->z = thisP->path[idx].z + frac * (thisP->path[idx + 1].z - thisP->path[idx].z);
    } else {
        out->x = thisP->path[0x65].x;
        out->y = thisP->path[0x65].y;
        out->z = thisP->path[0x65].z;
    }
}
#pragma dont_inline reset

/* Runs the camera motion and returns the view matrix and the eye position. */
#pragma dont_inline on
void fn_1_3DA0(M711CAMERA *thisP, Mtx m, Vec *pos)
{
    if (thisP->camModel >= 0) {
        Hu3DCameraMotionExec(thisP->camModel);
    }
    fn_1_13894((M711CAMENT *)&thisP->look, 1);
    C_MTXLookAt(m, &thisP->look.pos, &thisP->look.up, &thisP->look.target);
    PSMTXTranspose(m, m);
    pos->x = thisP->look.pos.x;
    pos->y = thisP->look.pos.y;
    pos->z = thisP->look.pos.z;
}
#pragma dont_inline reset

/* Runs the camera motion and returns the world matrix and the eye position. */
#pragma dont_inline on
void fn_1_3E38(M711CAMERA *thisP, Mtx m, Vec *pos)
{
    if (thisP->camModel >= 0) {
        Hu3DCameraMotionExec(thisP->camModel);
    }
    fn_1_13894((M711CAMENT *)&thisP->look, 1);
    fn_1_1358C(&thisP->look, m);
    pos->x = thisP->look.pos.x;
    pos->y = thisP->look.pos.y;
    pos->z = thisP->look.pos.z;
}
#pragma dont_inline reset

/* Loads the camera motion from a data file and creates the camera model. */
void fn_1_3EB4(M711CAMERA *thisP, s32 dataNum)
{
    s16 mot;

    if (thisP->camModel >= 0) {
        Hu3DModelKill(thisP->camModel);
        thisP->camModel = -1;
    }
    if (dataNum == 0x5A0009) {
        *(s16 *)lbl_1_bss_232 = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        thisP->camModel = Hu3DModelCameraCreate(*(s16 *)lbl_1_bss_232, 1);
        Hu3DModelLayerSet(thisP->camModel, 0);
        Hu3DCameraMotionStart(thisP->camModel, 1);
        Hu3DMotionStartEndSet(thisP->camModel, 0.0f, 1.0f + thisP->endTime);
    } else {
        mot = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        thisP->camModel = Hu3DModelCameraCreate((s16)mot, 1); // MATCH HACK
        Hu3DModelLayerSet(thisP->camModel, 0);
        Hu3DCameraMotionStart(thisP->camModel, 1);
    }
}

/* Release of the view base: clears the singleton. */
void fn_1_3FD4(u8 *thisP)
{
    Hu3DModelKill(*(s16 *)(thisP + 0x4C));
    *(s16 *)(thisP + 0x4C) = -1;
}

M711VIEW *fn_1_400C(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

M711INTVEC *fn_1_4068(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_12CF4(d);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void VecInsert(M711INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val) /* MATCH HACK */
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
    M711INTVEC *volatile av;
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
        M711INTVEC *volatile vt = vec;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], (void *)("vector::insert length error\n"));
        fn_800F6464();
    }
    {
        M711INTVEC *volatile cv = vec;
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
        M711INTVEC *volatile ca = vec;
        M711INTVEC *volatile cb;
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
        M711INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_12BF4(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], (void *)("Memory allocation failure"));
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
        fn_1_12CF4(old);
    }
    vec->count = newCount;
    {
        M711INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* Static initializer: constructs the four camera focus entries. */
void fn_1_44A4(void)
{
    __construct_array(lbl_1_bss_1F0, fn_1_44E0, NULL, 0x10, 4);
}

#pragma dont_inline on
void *fn_1_44E0(void *a)
{
    return a;
}
#pragma dont_inline reset

/* DRAFT: adapted from a similar function (REL:fn_1_3934, 98% similar); behavior not verified. */
/* Effect resources ctor: registers the listener, publishes the singleton and loads the particle textures. */
#pragma dont_inline off
M711FXRES *fn_1_44E4(M711FXRES *thisP)
{
    s32 i;
    M711LISTENER *base = &thisP->base;
    M711LISTENER *b2 = base;
    u8 *self;

    fn_1_1DF34((M711LNODE *)b2);
    base->vtbl = lbl_1_data_17C;
    base->phase = 0;
    fn_1_1DFF8((M711LNODE *)base, (M711LNODE *)lbl_1_bss_3B4);
    self = (u8 *)thisP->anim;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_14 = (M711FXRES *)self;
    thisP->base.vtbl = lbl_1_data_2D0;
    for (i = 0; i < 2; i++) {
        thisP->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_128[i], 0x10000000, 2));
        HuSprAnimLock(thisP->anim[i]);
    }
    return thisP;
}
#pragma dont_inline reset

/* DRAFT: adapted from a similar function (REL:fn_1_3A18, 96% similar); behavior not verified. */
#pragma dont_inline off
M711FXRES *fn_1_45C8(M711FXRES *thisP, s16 del)
{
    s32 i;

    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_2D0;
        fn_1_48BC();
        fn_1_4DE8();
        fn_1_538C();
        fn_1_59B4();
        for (i = 0; i < 2; i++) {
            HuSprAnimKill(thisP->anim[i]);
        }
        if (thisP->anim != 0) {
            lbl_1_bss_14 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_17C;
            if (thisP != 0) {
                fn_1_1DF40(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
ANIMDATA *fn_1_46A0(s32 idx)
{
    M711FXRES *tmp = lbl_1_bss_14;
    M711FXRES *res = tmp;

    return res->anim[idx];
}
#pragma dont_inline reset

/* Listener: marks the phase as finished. */
#pragma dont_inline off
void fn_1_46D8(M711LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
}
#pragma dont_inline reset

/* @@TODO fn_1_46F0 */

/* Class A: sparks (list B4). */
void fn_1_46F0(void)
{
    fn_1_498C();
    fn_1_4EB8();
    fn_1_545C();
    fn_1_5AA0();
}

PAR *fn_1_471C(PAR *thisP, Vec *volatile pos) /* MATCH HACK */
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    RES *tmp;
    RES *res;
    ANIMDATA *anim;

    fn_1_1DF34(node);
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_244);
    tmp = (*(RES * *)&lbl_1_bss_14);
    res = tmp;
    anim = res->anim[0];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 7);
    Hu3DParticleScaleSet(thisP->model, 150.0f);
    Hu3DParticleHookSet(thisP->model, fn_1_4A40);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->count = 0;
    return thisP;
}

#pragma dont_inline off
void *fn_1_47FC(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
M711FX *fn_1_4854(M711FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1DF40(thisP, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Deletes every burst effect, last first. */
#pragma dont_inline off
void fn_1_48BC(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_244)) {
        LNODE *tmp = lbl_1_bss_244.prev;
        LNODE *tmp2 = tmp;
        LNODE *tmp3 = tmp2;
        fn_1_4854((M711FX *)tmp3, 1);
    }
}
#pragma dont_inline reset

/* Per frame update of all markers. */
#pragma dont_inline on
#pragma dont_inline off
/* @@TODO fn_1_498C */
#pragma dont_inline reset
#pragma dont_inline reset

/* Deletes the effect once its particle hook has flagged it finished. */
#pragma dont_inline off
void fn_1_498C(void)
{
    fn_1_5F04(&lbl_1_bss_244, (void (*volatile)(M711SHOT2 *))fn_1_49BC);
}

void fn_1_49BC(void *this_)
{
    HU3D_PARTICLE *part = Hu3DData[((M711FX *)this_)->model].hookData;

    if (part->dataCnt < 0 && this_ != 0) {
        Hu3DModelKill(((M711FX *)this_)->model);
        if (this_ != 0) {
            fn_1_1DF40(this_, 0);
        }
        fn_1_12CF4(this_);
    }
}
#pragma dont_inline reset

/* Spark particle hook: on the first frame every particle gets a random velocity; afterwards they grow and fade. */
void fn_1_4A40(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    s32 a;
    s32 n;
    HU3D_PARTICLE_DATA *end;

    end = &part->data[part->maxCnt];
    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            p->vel.x = 2.5f * fn_1_22534(-1.0f, 1.0f);
            p->vel.y = 2.5f * fn_1_22534(-1.0f, 1.0f);
            p->vel.z = 2.5f * fn_1_22534(-1.0f, 1.0f);
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            p->color.r = 0xFF;
            p->color.g = 0xFF;
            p->color.b = 0xFF;
            p->color.a = 0xFF;
        }
    }
    n = 0;
    for (q = part->data; q != end; q++) {
        if (lbl_1_bss_250 == 0) {
            lbl_1_bss_24C = 200.0f / SecToFramesF32(1.0f);
            lbl_1_bss_250 = 1;
        }
        q->scale += lbl_1_bss_24C;
        a = q->color.a;
        a -= 10;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.r = q->color.g = q->color.b = q->color.a = a;
        n++;
    }
    part->emitCnt = n;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Class A: sparks (list B4). */
PAR *fn_1_4C48(PAR *thisP, Vec *volatile pos) /* MATCH HACK */
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    RES *tmp;
    RES *res;
    ANIMDATA *anim;

    fn_1_1DF34(node);
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_260);
    tmp = (*(RES * *)&lbl_1_bss_14);
    res = tmp;
    anim = res->anim[0];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 7);
    Hu3DParticleScaleSet(thisP->model, 150.0f);
    Hu3DParticleHookSet(thisP->model, fn_1_4F6C);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->count = 0;
    return thisP;
}

#pragma dont_inline off
void *fn_1_4D28(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
M711FX *fn_1_4D80(M711FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1DF40(thisP, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Deletes every burst effect, last first. */
#pragma dont_inline off
void fn_1_4DE8(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_260)) {
        LNODE *tmp = lbl_1_bss_260.prev;
        LNODE *tmp2 = tmp;
        LNODE *tmp3 = tmp2;
        fn_1_4854((M711FX *)tmp3, 1);
    }
}
#pragma dont_inline reset

/* Per frame update of all markers. */
#pragma dont_inline on
#pragma dont_inline off
/* @@TODO fn_1_4EB8 */
#pragma dont_inline reset
#pragma dont_inline reset

/* Deletes the effect once its particle hook has flagged it finished. */
#pragma dont_inline off
void fn_1_4EB8(void)
{
    fn_1_5F64(&lbl_1_bss_260, (void (*)(M711SHOT2 *))fn_1_4EE8);
}

void fn_1_4EE8(void *p)
{
    HU3D_PARTICLE *part = *(HU3D_PARTICLE **)((u8 *)Hu3DData + ((M711FX *)p)->model * 0x134 + 0x120);

    if (*(s16 *)part < 0 && p != 0) {
        Hu3DModelKill(((M711FX *)p)->model);
        if (p != 0) {
            fn_1_1DF40(p, 0);
        }
        fn_1_12CF4(p);
    }
}
#pragma dont_inline reset

/* Burst particle hook: on the first frame every particle gets a random upward direction (speed 1 unit per second);
 * afterwards the particles grow and fade out. */
void fn_1_4F6C(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    static const Vec dir = { 0.0f, 0.0f, 75.0f };
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    s32 a;
    s32 n;
    HU3D_PARTICLE_DATA *end;
    f32 speed;
    Vec v;
    Mtx rot;
    Mtx rotY;

    end = &part->data[part->maxCnt];
    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            speed = 1.0 / SecToFramesF(1.0);
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_224D4() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_224D4() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            p->vel.x = v.x * speed;
            p->vel.y = v.y * speed;
            p->vel.z = v.z * speed;
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            p->color.r = 0;
            p->color.g = 0;
            p->color.b = 0;
            p->color.a = 0xFF;
        }
    }
    n = 0;
    for (q = part->data; q != end; q++) {
        if (lbl_1_bss_26C == 0) {
            lbl_1_bss_268 = 200.0f / SecToFramesF32(1.0f);
            lbl_1_bss_26C = 1;
        }
        q->scale += lbl_1_bss_268;
        a = q->color.a;
        a -= 16;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.a = a;
        n++;
    }
    part->emitCnt = n;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a puff particle effect at pos. */
PAR *fn_1_51D4(PAR *thisP, Vec *volatile pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    RES *t1;
    RES *t2;
    ANIMDATA *a;

    fn_1_1DF34((M711LNODE *)node);
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_27C);
    t1 = *(RES **)&lbl_1_bss_14;
    t2 = t1;
    a = t2->anim[1];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 7);
    Hu3DParticleScaleSet(thisP->model, 30.0f + 50.0f * fn_1_224D4());
    Hu3DParticleHookSet(thisP->model, fn_1_5510);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->count = 0;
    return thisP;
}

#pragma dont_inline off
void *fn_1_52CC(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
M711FX *fn_1_5324(M711FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (&thisP->node != 0) {
            fn_1_1DF40(thisP, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Deletes every burst effect, last first. */
#pragma dont_inline off
void fn_1_538C(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_27C)) {
        LNODE *tmp = lbl_1_bss_27C.prev;
        LNODE *tmp2 = tmp;
        LNODE *tmp3 = tmp2;
        fn_1_4854((M711FX *)tmp3, 1);
    }
}
#pragma dont_inline reset

/* Per frame update of all markers. */
#pragma dont_inline on
#pragma dont_inline off
/* @@TODO fn_1_545C */
#pragma dont_inline reset
#pragma dont_inline reset

/* Deletes the effect once its particle hook has flagged it finished. */
#pragma dont_inline off
void fn_1_545C(void)
{
    fn_1_5FC4(&lbl_1_bss_27C, (void (*volatile)(M711SHOT2 *))fn_1_548C);
}

void fn_1_548C(void *this_)
{
    HU3D_PARTICLE *part = Hu3DData[((M711FX *)this_)->model].hookData;

    if (part->dataCnt < 0 && this_ != 0) {
        Hu3DModelKill(((M711FX *)this_)->model);
        if (this_ != 0) {
            fn_1_1DF40(this_, 0);
        }
        fn_1_12CF4(this_);
    }
}
#pragma dont_inline reset

/* Puff hook: each particle flies off in a random direction and fades out. */
void fn_1_5510(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *q;

    if (p->count == 0) {
        for (d = p->data; d != end; d++) {
            Mtx mx;
            Mtx my;
            Vec v;
            f32 s;
            u8 *c;

            s = 1.0 / SecToFramesF(1.0);
            PSMTXRotRad(mx, 'X', 0.017453292f * (180.0f * fn_1_224D4() - 90.0f));
            PSMTXRotRad(my, 'Y', 0.017453292f * (360.0f * fn_1_224D4() - 180.0f));
            PSMTXConcat(my, mx, mx);
            PSMTXMultVec(mx, (Vec *)&lbl_1_rodata_178, &v);
            d->vel.x = v.x * s;
            d->vel.y = v.y * s;
            d->vel.z = v.z * s;
            d->pos.x = v.x;
            d->pos.y = v.y;
            d->pos.z = v.z;
            c = (u8 *)lbl_1_rodata_184[fn_1_22450() & 7];
            d->color.r = c[0];
            d->color.g = c[1];
            d->color.b = c[2];
            d->color.a = c[3];
            d->zRot = 360.0f * fn_1_224D4() * 3.141592653589793 / 180.0;
        }
    }
    for (q = p->data; q != end; q++) {
        s32 a;

        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a = a - p->emitCnt;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            p->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = 3.141592653589793 * (5.0 + 180.0 * (q->zRot / 3.141592653589793)) / 180.0;
    }
    p->emitCnt++;
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a debris node at pos a with velocity b, drawn by a model hook. */
void *fn_1_57CC(M711MDLNODE8 *thisP, Vec *a, Vec *b)
{
    LNODE *node = &thisP->node;

    fn_1_1DF34((M711LNODE *)node);
    fn_1_1F964(&thisP->model, fn_1_5970);
    thisP->pos = *a;
    thisP->vel = *b;
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_290);
    fn_1_2026C(&thisP->model, thisP);
    fn_1_200C0(&thisP->model, 7);
    thisP->count = 0;
    return thisP;
}

#pragma dont_inline off
void *fn_1_5894(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

M711MDLNODE8 *fn_1_58EC(M711MDLNODE8 *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1FCE4(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1DF40(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* @@TODO fn_1_5970 */

/* Deletes every node of list bss_290, last first. */
void fn_1_59B4(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_290)) {
        LNODE *tmp = lbl_1_bss_290.prev;
        LNODE *tmp2 = tmp;
        M711MDLNODE8 *o = (M711MDLNODE8 *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1FCE4(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1DF40(&o->node, 0);
            }
            fn_1_12CF4(o);
        }
    }
}

/* Per frame update of all markers. */
#pragma dont_inline on
void fn_1_5970(HU3DMODEL *model, Mtx *volatile mtx)
{
    M711PUFF *self = model->hookData;

    fn_1_5BB0(self, mtx);
}

void fn_1_5AA0(void)
{
    fn_1_6024(&lbl_1_bss_290, (void (*)(void *))fn_1_5AD0);
}
#pragma dont_inline reset

/* Fade-out state. */
void fn_1_5AD0(M711PUFF *thisP)
{
    fn_1_5AF8(thisP);
}

void fn_1_5AF8(M711PUFF *thisP)
{
    thisP->time++;
    thisP->pos.x += thisP->vel.x;
    thisP->pos.y += thisP->vel.y;
    thisP->pos.z += thisP->vel.z;
    if (thisP->time > 64) {
        if (thisP != 0) {
            if (&thisP->model != 0) {
                if (&thisP->model != 0) {
                    fn_1_1FCE4(&thisP->model, -1);
                }
            }
            if (thisP != 0) {
                fn_1_1DF40(thisP, 0);
            }
            fn_1_12CF4(thisP);
        }
    }
}

/* Puff draw hook: a white triangle fanning out along vel, fading in with age. */
void fn_1_5BB0(M711PUFF *thisP, Mtx *volatile mtx)
{
    Mtx m;
    f32 scale;
    f32 x;
    f32 y;
    f32 z;
    s32 alpha;

    PSMTXTrans(m, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXConcat(*mtx, m, m);
    GXLoadPosMtxImm(m, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    scale = 0.5f * thisP->time;
    x = thisP->vel.x * scale;
    y = thisP->vel.y * scale;
    z = thisP->vel.z * scale;
    alpha = thisP->time * 3;
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXColor4u8(0xFF, 0xFF, 0xFF, 0);
    GXPosition3f32(5.0f + x, y, z);
    GXColor4u8(0xFF, 0xFF, 0xFF, alpha);
    GXPosition3f32(x - 5.0f, y, z);
    GXColor4u8(0xFF, 0xFF, 0xFF, alpha);
}

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_5EA8(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_5F04(LNODE *list, void (*volatile func)(M711SHOT2 *))
{
    LNODE *end = list;
    LNODE *first = list->next;
    LNODE *it = first;

    fn_1_622C(it, end, (void (*volatile)(M711SHOT *))func);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_5F64(LNODE *list, void (*volatile func)(M711SHOT2 *))
{
    LNODE *end = list;
    LNODE *first = list->next;
    LNODE *it = first;

    fn_1_61CC(it, end, (void (*volatile)(M711SHOT *))func);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_5FC4(LNODE *list, void (*volatile func)(M711SHOT2 *))
{
    LNODE *end = list;
    LNODE *first = list->next;
    LNODE *it = first;

    fn_1_616C(it, end, (void (*volatile)(M711SHOT *))func);
}
#pragma dont_inline reset

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
#pragma cplusplus on
namespace std {
namespace __fn_1_6024 {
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
extern "C" void fn_1_1DF34(Node *self);
extern "C" void fn_1_1E028(Node *self, Node *other);
extern "C" void fn_1_1DFA4(GameObject *self);
extern "C" void fn_1_1DFF8(GameObject *self, Node *group);
extern "C" void fn_1_1DF40(Node *self, s16 mode);
struct GameObject : Node {
    virtual ~GameObject();
};
struct GameObjectGroup : Node {
    GameObjectGroup() { Node *self = this; fn_1_1DF34(self); }
    ~GameObjectGroup() { fn_1_1DF40(this, 0); }
    Node *first_node() { return link0; }
    GameObject *front() { return static_cast<GameObject *>(first_node()); }
};
extern "C" void fn_1_6024(GameObjectGroup *group, void (*callback)(GameObject *))
{
    if (!group->empty()) {
        GameObjectGroup pending;
        fn_1_1E028(group, &pending);
        while (!pending.empty()) {
            GameObject *object = pending.front();
            fn_1_1DFA4(object);
            fn_1_1DFF8(object, group);
            callback(object);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
void *fn_1_6114(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

void fn_1_616C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M711SHOT *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_61CC(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M711SHOT *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_622C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M711SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the four effect lists (bss_244, 260, 27C, 290), each registered for destruction at exit. */
#pragma dont_inline off
void fn_1_628C(void)
{
    extern u8 lbl_1_bss_270[0xC];
    extern u8 lbl_1_bss_284[0xC];
    LNODE *l1;
    LNODE *l2;
    LNODE *l3;
    LNODE *l4;
    LNODE *l1b;
    LNODE *l2b;
    LNODE *l3b;
    LNODE *l4b;

    l1 = &lbl_1_bss_244;
    fn_1_1DF34((M711LNODE_m779 *)l1);
    l1b = l1;
    fn_1_12A24(l1b, fn_1_6418, lbl_1_bss_238);
    l2 = &lbl_1_bss_260;
    fn_1_1DF34((M711LNODE_m779 *)l2);
    l2b = l2;
    fn_1_12A24(l2b, fn_1_63C0, lbl_1_bss_254);
    l3 = &lbl_1_bss_27C;
    fn_1_1DF34((M711LNODE_m779 *)l3);
    l3b = l3;
    fn_1_12A24(l3b, fn_1_6368, (void **)lbl_1_bss_270);
    l4 = &lbl_1_bss_290;
    fn_1_1DF34((M711LNODE_m779 *)l4);
    l4b = l4;
    fn_1_12A24(l4b, fn_1_6114, (void **)lbl_1_bss_284);
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_6368(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_63C0(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_6418(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

/* Fog hook with the camera's own near/far: white, distance exponential. */
void fn_1_6470(void)
{
    GXColor color = { 0xFF, 0xFF, 0xFF, 0x00 };
    f32 nearZ;
    f32 farZ;
    f32 fov;

    Hu3DCameraPerspectiveGet(1, &fov, &nearZ, &farZ);
    GXSetFog(GX_FOG_PERSP_EXP, 20000.0f, 160000.0f, nearZ, farZ, color);
}

/* Fog off. */
void fn_1_6520(void)
{
    GXColor color = { 0, 0, 0, 0 };

    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, color);
}

/* @@TODO fn_1_65CC */

/* World destructor: releases the eight stage models (the first one is the bss_20 singleton), then the listener base. */
struct M711Scene_s;
typedef struct M711Scene_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711MODELREC mdl[8];
    /* 0x20 */ u8 unk20;
    /* 0x24 */ s32 unk24;
} M711SCENE; /* size 0x28 */
M711SCENE *fn_1_65CC(M711SCENE *thisP)
{
    M711LISTENER *b2 = &thisP->base;
    LNODE *node = (LNODE *)b2;
    M711MODELREC *self;

    fn_1_1DF34((M711LNODE *)node);
    b2->vtbl = ((u8 *)lbl_1_data_17C);
    b2->phase = 0;
    fn_1_1DFF8((M711LNODE *)b2, (M711LNODE *)lbl_1_bss_3B4);
    self = &thisP->mdl[0];
    if (self != 0) {
        self = (M711MODELREC *)((u8 *)self - 0x10);
    }
    lbl_1_bss_20 = self;
    thisP->base.vtbl = lbl_1_data_2E8;
    fn_1_1F880(&thisP->mdl[0], 0x5A0000);
    fn_1_1F880(&thisP->mdl[1], 0x5A0003);
    fn_1_1F880(&thisP->mdl[2], 0x5A0002);
    fn_1_1F880(&thisP->mdl[3], 0x5A0004);
    fn_1_1F880(&thisP->mdl[4], 0x5A0005);
    fn_1_1F880(&thisP->mdl[5], 0x5A0006);
    fn_1_1F880(&thisP->mdl[6], 0x5A0010);
    fn_1_1F880(&thisP->mdl[7], 0x5A0001);
    thisP->unk20 = 0;
    thisP->unk24 = 0;
    Hu3DLayerHookSet(0, (HU3D_LAYER_HOOK)fn_1_6520);
    Hu3DLayerHookSet(8, (HU3D_LAYER_HOOK)fn_1_6470);
    fn_1_200C0(&thisP->mdl[0], 3);
    fn_1_1FD2C(&thisP->mdl[0], 0x40000001);
    fn_1_1FD2C(&thisP->mdl[0], 0x40000040);
    fn_1_200C0(&thisP->mdl[1], 3);
    fn_1_1FD2C(&thisP->mdl[1], 0x40000001);
    fn_1_1FD2C(&thisP->mdl[1], 0x40000040);
    fn_1_200C0(&thisP->mdl[2], 1);
    fn_1_1FD2C(&thisP->mdl[2], 0x40000001);
    fn_1_1FD2C(&thisP->mdl[2], 0x40000040);
    fn_1_200C0(&thisP->mdl[3], 3);
    fn_1_1FD2C(&thisP->mdl[3], 0x40000001);
    fn_1_1FD2C(&thisP->mdl[3], 0x40000040);
    fn_1_200C0(&thisP->mdl[4], 3);
    fn_1_1FD64(&thisP->mdl[4], 0x40000001);
    fn_1_1FD64(&thisP->mdl[4], 0x40000040);
    fn_1_1FD2C(&thisP->mdl[4], 0x40000002);
    fn_1_1FD2C(&thisP->mdl[4], 0x40000080);
    fn_1_200C0(&thisP->mdl[5], 3);
    fn_1_1FD2C(&thisP->mdl[5], 0x40000001);
    fn_1_1FD2C(&thisP->mdl[5], 0x40000040);
    fn_1_200C0(&thisP->mdl[6], 6);
    fn_1_1FD64(&thisP->mdl[6], 0x40000001);
    fn_1_1FD64(&thisP->mdl[6], 0x40000040);
    fn_1_20784(&thisP->mdl[6]);
    fn_1_200C0(&thisP->mdl[7], 0);
    fn_1_1FD2C(&thisP->mdl[7], 0x40000001);
    fn_1_1FD2C(&thisP->mdl[7], 0x40000040);
    fn_1_201E4(&thisP->mdl[0], 0);
    return thisP;
}
M711WORLD *fn_1_68AC(M711WORLD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_2E8;
        if (&thisP->mdl[7] != 0) {
            if (&thisP->mdl[7] != 0) {
                fn_1_1FCE4(&thisP->mdl[7], -1);
            }
        }
        if (&thisP->mdl[6] != 0) {
            if (&thisP->mdl[6] != 0) {
                fn_1_1FCE4(&thisP->mdl[6], -1);
            }
        }
        if (&thisP->mdl[5] != 0) {
            if (&thisP->mdl[5] != 0) {
                fn_1_1FCE4(&thisP->mdl[5], -1);
            }
        }
        if (&thisP->mdl[4] != 0) {
            if (&thisP->mdl[4] != 0) {
                fn_1_1FCE4(&thisP->mdl[4], -1);
            }
        }
        if (&thisP->mdl[3] != 0) {
            if (&thisP->mdl[3] != 0) {
                fn_1_1FCE4(&thisP->mdl[3], -1);
            }
        }
        if (&thisP->mdl[2] != 0) {
            if (&thisP->mdl[2] != 0) {
                fn_1_1FCE4(&thisP->mdl[2], -1);
            }
        }
        if (&thisP->mdl[1] != 0) {
            if (&thisP->mdl[1] != 0) {
                fn_1_1FCE4(&thisP->mdl[1], -1);
            }
        }
        if (&thisP->mdl[0] != 0) {
            if (&thisP->mdl[0] != 0) {
                fn_1_1FCE4(&thisP->mdl[0], -1);
            }
        }
        if (&thisP->mdl[0] != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_17C;
            if (thisP != 0) {
                fn_1_1DF40(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Plays the two timed sounds (0x548 at 3.92 s, 0x549 at 4.02 s) as the frame counter passes them. */
void fn_1_6A68(M711FRAMECTR *ctr)
{
    s32 t1 = (s32)SecToFramesF32(3.9166667f);
    s32 t2 = (s32)SecToFramesF32(4.016667f);

    if (ctr->frame == t1) {
        fn_1_EB50(0x548);
    }
    if (ctr->frame == t2) {
        fn_1_EB50(0x549);
    }
    ctr->frame++;
}

/* One-shot start: plays the jingle, then fades the model record at +0x18 in. */
#pragma dont_inline on
void fn_1_6B0C(u8 *thisP)
{
    extern const f32 lbl_1_rodata_1FC;

    if (thisP[0x20] == 0) {
        thisP[0x20] = 1;
        fn_1_EB50(0x54D);
        fn_1_20BE0((M711MODELREC *)(thisP + 0x18), lbl_1_rodata_1FC);
        fn_1_1FD64((M711MODELREC *)(thisP + 0x18), 0x40000002);
        fn_1_1FD64((M711MODELREC *)(thisP + 0x18), 0x40000080);
    }
}
#pragma dont_inline reset

/* Listener phase handler (vtable +0xC): finishes the phase at once; phase 3 (end) stops every shot. */
void fn_1_6B84(M711STAGE *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
    case 0:
        break;
    case 1:
        break;
    case 2:
        break;
    case 3:
        break;
    case 4:
        fn_1_20BE0(&thisP->model, 0.0f);
        fn_1_1FD2C(&thisP->model, 0x40000002);
        fn_1_1FD2C(&thisP->model, 0x40000080);
        break;
    }
}

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_6C14(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

u8 fn_1_6C70(void)
{
    return lbl_1_bss_2E8;
}

/* Start position of the player in slot idx. */
void fn_1_6C80(Vec *out, s32 idx)
{
    out->x = -525.0 + 350.0f * idx;
    out->y = 500.0f;
    out->z = -300.0f;
}

/* Deletes every player, last first. */
void fn_1_6CF8(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_2F8)) {
        LNODE *tmp = lbl_1_bss_2F8.prev;
        LNODE *tmp2 = tmp;

        fn_1_7260((M711PLAYER *)tmp2, 1);
    }
}

/* Vec assignment through a reference (the callers keep the reference's temporaries). */
#define PLAYER_VEC_SET(dst, src) \
    do { \
        Vec *s0 = (src); \
        Vec *s1 = s0; \
        Vec *s = s1; \
        (dst)->x = s->x; \
        (dst)->y = s->y; \
        (dst)->z = s->z; \
    } while (0)

/* PLAYER_VEC_SET with the copy pointer declared by the caller (its register follows the caller's declaration order). */
#define PLAYER_VEC_SET_V(dst, src, s)     do {         Vec *s0 = (src);         Vec *s1_ = s0;         s = s1_;         (dst)->x = s->x;         (dst)->y = s->y;         (dst)->z = s->z;     } while (0)

/* Player ctor: model of the configured character, motion table, start position by slot, HUD row, first COM decision,
 * motion 1 and the jump-in state. */
#pragma dont_inline on
M711PLAYER *fn_1_6D9C(M711PLAYER *thisP, s32 idx)
{
    M711PLAYER *self = thisP;
    Vec *s2;
    Vec *s3;
    M711S16VEC *vb0;
    M711S16VEC *vb;
    Vec *s1;
    s32 pad;

    fn_1_1DF34(&self->node);
    thisP->active = 0;
    fn_1_1FA6C(&thisP->wall, GwPlayerConf[idx].charNo, 1);
    thisP->phase = 0;
    thisP->tick = 0;
    thisP->score = 0;
    thisP->vibSmall = 0;
    thisP->vibBig = 0;
    thisP->comTimer = 0;
    thisP->comMode = 0;
    thisP->gainTimer = 0;
    thisP->lossTimer = 0;
    vb0 = &thisP->motions;
    vb = vb0;
    vb->unk0 = 0;
    vb->count = 0;
    vb->data = 0;
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_2F8);
    thisP->idx = idx;
    thisP->charNo = GwPlayerConf[idx].charNo;
    thisP->unk88 = GwPlayerConf[idx].dif;
    if (GwPlayerConf[idx].iscom != 0) {
        pad = -1;
    } else {
        pad = GwPlayerConf[idx].padNo;
    }
    thisP->pad = pad;
    thisP->motNo = -1;
    thisP->motions.count = 0;
    fn_1_2A98(&thisP->motions, 6);
    fn_1_7340(thisP, 0xAA0056);
    fn_1_7340(thisP, 0xB00000);
    fn_1_7340(thisP, 0xB00003);
    fn_1_7340(thisP, 0xB00008);
    fn_1_7340(thisP, 0xB00006);
    fn_1_7340(thisP, 0xB00007);
    CharMotionDataClose(thisP->charNo);
    thisP->home.x = -525.0 + 350.0f * idx;
    thisP->home.y = 500.0f;
    thisP->home.z = -300.0f;
    thisP->track.x = thisP->home.x;
    thisP->track.y = thisP->home.y;
    thisP->track.z = thisP->home.z;
    PLAYER_VEC_SET_V(&thisP->pos, &thisP->track, s1);
    PLAYER_VEC_SET_V(&thisP->drawPos, &thisP->pos, s2);
    thisP->home.x = -thisP->home.x;
    thisP->track.y = 0.0f;
    thisP->track.z = -1500.0f;
    thisP->tilt = 0.0f;
    thisP->trackPrev.x = thisP->track.x;
    thisP->trackPrev.y = thisP->track.y;
    thisP->trackPrev.z = thisP->track.z;
    PLAYER_VEC_SET_V((Vec *)&thisP->comGoalX, &thisP->trackPrev, s3);
    thisP->trackVel.x = 0.0f;
    thisP->trackVel.y = 0.0f;
    thisP->trackVel.z = 0.0f;
    thisP->trackDelta.x = 0.0f;
    thisP->trackDelta.y = 0.0f;
    thisP->trackDelta.z = 0.0f;
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    thisP->unkC0 = lbl_1_bss_2E4;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    fn_1_200C0(&thisP->wall, 5);
    fn_1_200F8(&thisP->wall, 1);
    fn_1_1FE4C(&thisP->wall, &thisP->drawPos);
    fn_1_20784(&thisP->wall);
    {
        M711SCOREHUD *t = lbl_1_bss_10;
        M711SCOREHUD *hud = t;

        fn_1_B190(hud, thisP->idx, thisP->charNo);
    }
    {
        HUD *t = lbl_1_bss_10;
        HUD *hud = t;

        fn_1_B4CC((u8 *)hud, thisP->idx, 0);
    }
    fn_1_9DE0(thisP);
    fn_1_809C(thisP, 1, 0);
    M711_SET_CB(thisP->state, lbl_1_data_300);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
M711PLAYER *fn_1_7260(M711PLAYER *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    void *const *p = (void *const *)&thisP->motions.data;

                    if (*p != 0) {
                        void **q = (void **)&thisP->motions.data;
                        void *d = *q;

                        fn_1_12CF4(d);
                    }
                }
            }
        }
        if (&thisP->wall != 0) {
            if (&thisP->wall != 0) {
                fn_1_1FCE4(&thisP->wall, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1DF40(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Loads a character motion and appends it to the player's motion table. */
s16 fn_1_7340(M711PLAYER *thisP, s32 volatile dataNum)
{
    s16 mot = CharMotionCreate((s16)thisP->charNo, dataNum);
    u16 **dp = &thisP->motions.data;
    u16 *at = *dp + thisP->motions.count;

    fn_1_26E8(&thisP->motions, at, 1, (u16 *)&mot);
    return mot;
}

/* Per frame: runs every player, then rotates the list so the update order changes. */
void fn_1_73BC(void)
{
    M711CAMERA *c1;
    M711CAMERA *c2;
    LNODE *first;
    LNODE *f2;
    LNODE *f3;

    c1 = *(M711CAMERA **)&lbl_1_bss_24;
    c2 = c1;
    fn_1_3E38(c2, lbl_1_bss_2A8, &lbl_1_bss_2D8);
    fn_1_AE04(&lbl_1_bss_2F8, (void (*)(M711SHOT2 *))fn_1_7DD8);
    first = lbl_1_bss_2F8.next;
    f2 = first;
    f3 = f2;
    if (f3 != &lbl_1_bss_2F8) {
        fn_1_1DFA4(f3);
        fn_1_1DFF8(f3, &lbl_1_bss_2F8);
    }
}

/* End of the game: ranks the players by score; the leaders (unless all four tie) win, or with GAME_FLAG_NO_RESULT the scores go to mgScore. */
void fn_1_7460(void)
{
    M711PLAYER *p;
    s32 i;
    s32 j;
    s32 n;
    s32 m;
    s32 k;
    s32 pass;
    s32 t0;
    s32 t1;
    LNODE *end;
    s32 player;
    s32 score;
    LNODE *tmp;
    LNODE *tmp2;
    M711PLAYER *players[4];
    s32 scores[4];

    tmp = lbl_1_bss_2F8.next;
    tmp2 = tmp;
    p = (M711PLAYER *)tmp2;
    end = &lbl_1_bss_2F8;
    lbl_1_bss_2A4 = 0;
    {
    s32 order[4] = { 0, 1, 2, 3 };
    s32 volatile unused = 0; // MATCH HACK

    i = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        players[i] = p;
        scores[i] = p->score;
        i++;
        next = p->node.next;
        p = (M711PLAYER *)next;
    }
    for (pass = 0; pass < 3; pass++) {
        for (j = 0; j < 3; j++) {
            if (scores[j] < scores[j + 1]) {
                t0 = scores[j];
                t1 = scores[j + 1];
                scores[j] = t1;
                scores[j + 1] = t0;
                t0 = order[j];
                t1 = order[j + 1];
                order[j] = t1;
                order[j + 1] = t0;
            }
        }
    }
    if (!_CheckFlag(GAME_FLAG_NO_RESULT)) {
        n = 1;
        for (k = 1; k < 4; k++) {
            if (scores[0] == scores[k]) {
                n++;
            }
        }
        if (n != 4) {
            if (n == 1) {
                lbl_1_bss_2A4 = players[order[0]];
            }
            for (m = 0; m < n; m++) {
                u8 *volatile hud; // MATCH HACK
                u8 *volatile hud2;

                players[order[m]]->active = 1;
                GameShell_WinnerAdd(players[order[m]]->idx);
                hud = lbl_1_bss_10;
                hud2 = hud;
                fn_1_B4DC(hud2, players[order[m]]->idx);
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            score = scores[i];
            player = players[order[i]]->idx;
            GwPlayer[player].mgScore = score;
        }
    }
    }
}

/* Game over: parks every player. */
#pragma dont_inline off
void fn_1_7734(void)
{
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M711PLAYER *p;

    tmp = lbl_1_bss_2F8.next;
    tmp2 = tmp;
    p = (M711PLAYER *)tmp2;
    end = &lbl_1_bss_2F8;

    while ((LNODE *)p != end) {
        LNODE *next;

        fn_1_7798(p);
        next = p->node.next;
        p = (M711PLAYER *)next;
    }
}
#pragma dont_inline reset

/* Parks a player after the game: goal on the finish line (by slot), motion 1, then the wait state. */
void fn_1_7798(M711PLAYER *thisP)
{
    f64 x;

    x = 375.0 - 250.0f * thisP->idx;
    thisP->pos.x = x;
    thisP->pos.y = 270.0f;
    thisP->pos.z = 30000.0f;
    thisP->rot.y = 180.0f;
    thisP->phase = 0;
    fn_1_809C(thisP, 1, 0);
    M711_SET_CB(thisP->state, lbl_1_data_30C);
}

/* @@TODO fn_1_78A0 */

/* Jump state: wait 2.2 s, then jump (gravity per frame) and land on the y = 600 floor, drifting back in z. */
void fn_1_78D0(M711PLAYER *thisP)
{
    if (thisP->tick < SecToFramesF32(2.2f)) {
        fn_1_7FE8(thisP, 1, 0);
        thisP->vel.y = 0.27240694444444447 * SecToFramesF32(0.9f);
    } else {
        thisP->vel.y -= 0.27240694444444447;
        thisP->home.y += thisP->vel.y;
        if (thisP->vel.y < 0.0f && thisP->home.y <= 600.0) {
            thisP->vibBig = SecToFramesF(0.2);
            thisP->vel.x = thisP->vel.y = thisP->vel.z = 0.0f;
            thisP->home.y = 600.0f;
            fn_1_809C(thisP, 0, 0);
            M711_SET_CB(thisP->state, lbl_1_data_318);
        } else if (thisP->vel.y > 0.0f) {
            fn_1_7FE8(thisP, 2, 1);
        } else {
            fn_1_7FE8(thisP, 3, 1);
        }
        thisP->home.z -= thisP->home.z / SecToFramesF32(0.4f);
    }
    thisP->pos.x = thisP->home.x;
    thisP->pos.y = thisP->home.y;
    thisP->pos.z = thisP->home.z;
}

/* Starts the next state for every player; returns 0 if any player is mid-state. */
void fn_1_78A0(M711PLAYER *thisP)
{
    fn_1_7FE8(thisP, 1, 0);
}

u8 fn_1_7AE0(void)
{
    M711PLAYER *p;
    u8 all;
    s32 n;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    s16 chrs[4];

    tmp = lbl_1_bss_2F8.next;
    tmp2 = tmp;
    p = (M711PLAYER *)tmp2;
    end = &lbl_1_bss_2F8;
    all = 1;
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        chrs[n++] = p->charNo;
        if (p->active) {
            fn_1_7CF0(p);
            all = 0;
        } else {
            fn_1_7D64(p);
        }
        next = p->node.next;
        p = (M711PLAYER *)next;
    }
    return all;
}

#pragma dont_inline on
/* Adds delta to the score of player idx (a loss resets it first), with rumble, sound and the HUD update. */
void fn_1_7B88(s32 idx, s32 delta)
{
    M711PLAYER *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_2F8.next;
    tmp2 = tmp;
    p = (M711PLAYER *)tmp2;
    end = &lbl_1_bss_2F8;
    while ((LNODE *)p != end) {
        u8 *hud;
        u8 *hud2;
        LNODE *next;

        if (p->idx == idx) {
            if (delta > 0) {
                p->vibSmall = SecToFramesF(0.1);
            }
            if (delta < 0) {
                p->score = 0;
                p->vibBig = SecToFramesF(0.1);
                p->lossTimer = SecToFramesF32(0.5f);
                fn_1_F854(1, 0x54C, &p->pos);
            }
            if ((p->score += delta) < 0) {
                p->score = 0;
            } else {
                p->gainTimer = SecToFramesF32(0.5f);
                fn_1_F854(1, 0x54B, &p->pos);
            }
            hud = lbl_1_bss_10;
            hud2 = hud;
            fn_1_B4CC(hud2, idx, p->score);
        }
        next = p->node.next;
        p = (M711PLAYER *)next;
    }
}
#pragma dont_inline reset

/* @@TODO fn_1_7CF0 */

void fn_1_7CF0(M711PLAYER *thisP)
{
    M711_SET_CB(thisP->state, lbl_1_data_324);
}

void fn_1_7D34(M711PLAYER *volatile thisP)
{
    fn_1_7FE8(thisP, 4, 1);
}

/* @@TODO fn_1_7D64 */

void fn_1_7D64(M711PLAYER *thisP)
{
    M711_SET_CB(thisP->state, lbl_1_data_330);
}

void fn_1_7DA8(M711PLAYER *volatile thisP)
{
    fn_1_7FE8(thisP, 5, 1);
}

/* Player update (list callback): track the movement delta, run the state, then the input, rumble and effects. */
#pragma cplusplus on
extern "C" void fn_1_7DD8(M711PLAYER *self)
{
    PSVECSubtract(&self->track, &self->trackPrev, &self->trackDelta);
    self->trackPrev.x = self->track.x;
    self->trackPrev.y = self->track.y;
    self->trackPrev.z = self->track.z;
    (((M711PtmfObj *)self)->*(*(M711PTMFN0 *)&self->state))();
    if (fn_1_1EB6C() == 2) {
        fn_1_7E68(self);
        fn_1_7F3C(self);
    }
    fn_1_7E90(self);
    self->tick++;
}
#pragma cplusplus reset

/* Fade-out state. */
void fn_1_7E68(M711PLAYER *thisP)
{
    fn_1_952C(thisP);
}

/* Model sync: hidden outside the course (z in [-100, 25000]), then rotation and position. */
void fn_1_7E90(M711PLAYER *thisP)
{
    Vec rot;

    if (thisP->pos.z < -100.0f || thisP->pos.z > 25000.0f) {
        fn_1_20784(&thisP->wall);
    } else {
        fn_1_2087C(&thisP->wall);
    }
    rot = thisP->rot;
    rot.y = thisP->rot.y - thisP->tilt;
    fn_1_1FEDC(&thisP->wall, &rot);
    fn_1_1FE4C(&thisP->wall, &thisP->pos);
}

/* Rumble for human players: a short buzz per small hit, a long one per big hit. */
#pragma dont_inline off
void fn_1_7F3C(M711PLAYER *thisP)
{
    s32 kind = 0;

    if (thisP->vibSmall > 0) {
        thisP->vibSmall--;
        kind = 1;
    }
    if (thisP->vibBig > 0) {
        thisP->vibBig--;
        kind = 2;
    }
    if (kind == 1) {
        omVibrate(thisP->idx, 20, 4, 4);
    }
    if (kind == 2) {
        omVibrate(thisP->idx, 20, 7, 3);
    }
}
#pragma dont_inline reset

/* Blends to motion motIdx (looping unless loop is 0... the engine flag is set when loop == 0). */
void fn_1_7FE8(M711PLAYER *thisP, s32 motIdx, u8 volatile loop)
{
    s16 *m = (s16 *)fn_1_2670(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_1FD64(&thisP->wall, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet((s16)thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

/* Switches to motion motIdx at once (looping unless loop is 0). */
void fn_1_809C(M711PLAYER *thisP, s32 motIdx, u8 volatile loop)
{
    s16 *m = (s16 *)fn_1_2670(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        fn_1_1FD64(&thisP->wall, 0x40000002);
        if (loop) {
            fn_1_1FD64(&thisP->wall, 0x40000001);
        } else {
            fn_1_1FD2C(&thisP->wall, 0x40000001);
        }
        CharMotionSet(thisP->charNo, mot);
        thisP->motNo = motIdx;
    }
}

static inline void *CameraInstance(void)
{
    return lbl_1_bss_24;
}
static inline M711CAMERA *CameraGet(void)
{
    return (M711CAMERA *)CameraInstance();
}
static inline f32 CameraEndTime(void)
{
    M711CAMERA *cam = CameraGet();

    return cam->endTime;
}

/* Landed state: at game start set the run speed and length (from the camera end time), then idle motion. */
void fn_1_8158(M711PLAYER *thisP)
{
    if (fn_1_1EB6C() == 2) {
        f32 t;

        thisP->vel.x = 0.0f;
        thisP->vel.y = 3920.0000000000005 / SecToFramesF32(1.0f);
        thisP->vel.z = 3920.0000000000005 / SecToFramesF32(1.0f);
        thisP->phase = 1;
        thisP->tick = 0;
        t = CameraEndTime();
        thisP->runFrames = t * SecToFramesF32(1.0f) / 60.0f - SecToFramesF32(2.0f);
        t = t / 0.016666666666666666;
        M711_SET_CB(thisP->state, lbl_1_data_33C);
    }
    fn_1_809C(thisP, 0, 0);
}

/* Common player update: maps the track point into the world, then per phase (0 parked, 1 blend in from home, 2 play
 * until the run time is over, 3 slide off toward the drop point, 4 wait, 5 jump away) sets the physics position. */
void fn_1_8354(M711PLAYER *thisP)
{
    static const Vec drop = { 0.0f, 0.0f, -1500.0f };
    Vec p;
    Vec tgt;
    f64 x;
    f64 y;
    f32 t;
    f64 k;
    f64 d;

    PSMTXMultVec(lbl_1_bss_2A8, &thisP->track, &p);
    switch (thisP->phase) {
        case 0:
            p.x = thisP->home.x;
            p.y = thisP->home.y;
            p.z = thisP->home.z;
            break;
        case 1:
            if (--thisP->unkC0 <= 0) {
                thisP->unkC0 = 0;
                thisP->phase = 2;
            }
            t = thisP->unkC0 / lbl_1_bss_2E4;
            p.x = p.x + t * (thisP->home.x - p.x);
            p.y = p.y + t * (thisP->home.y - p.y);
            p.z = p.z + t * (thisP->home.z - p.z);
            break;
        case 2:
            if (thisP->tick >= thisP->runFrames) {
                M711CAMERA *cam;
                M711CAMERA *c1;
                M711CAMERA *c2;

                thisP->phase = 3;
                lbl_1_bss_2E8 = 1;
                c1 = lbl_1_bss_24;
                c2 = c1;
                cam = c2;
                cam->active = 0;
            }
            thisP->home.x = p.x;
            thisP->home.y = p.y;
            thisP->home.z = p.z;
            break;
        case 3:
            thisP->track.x = thisP->track.x - thisP->track.x / SecToFramesF32(2.0f);
            thisP->track.y = thisP->track.y - thisP->track.y / SecToFramesF32(2.0f);
            t = thisP->unkC0 / lbl_1_bss_2E4;
            PSMTXMultVec(lbl_1_bss_2A8, &drop, &tgt);
            tgt.x = tgt.x - thisP->track.x;
            tgt.z = tgt.z + thisP->track.y;
            p.x = p.x + t * (tgt.x - p.x);
            p.y = p.y + t * (tgt.y - p.y);
            p.z = p.z + t * (tgt.z - p.z);
            thisP->home.x = p.x;
            thisP->home.y = p.y;
            thisP->home.z = p.z;
            if (++thisP->unkC0 >= lbl_1_bss_2E4) {
                void *v1;
                u8 *v2;

                thisP->unkC0 = lbl_1_bss_2E4;
                thisP->phase = 4;
                x = thisP->track.x;
                y = thisP->home.z - 30000.0f;
                d = sqrt(x * x + y * y);
                k = 1.0 - d / 780.9;
                if (k <= 0.0) {
                    k = 0.0;
                }
                k = 158.0 * k * k;
                thisP->fallSpeed = -(20.0 + k) / 15.0;
                thisP->fallTimer = 15;
                v1 = lbl_1_bss_20;
                v2 = v1;
                fn_1_6B0C(v2);
            }
            break;
        case 4:
            if (--thisP->fallTimer <= 0) {
                thisP->phase = 5;
                thisP->vel.x = 0.0f;
                thisP->vel.y = 0.0f;
                thisP->vel.z = 0.0f;
                thisP->fallTimer = SecToFramesF(0.1);
                thisP->jumpVel = 0.27240694444444447 * SecToFramesF32(1.2f);
            }
            p.x = thisP->home.x;
            p.y = thisP->home.y;
            p.z = thisP->home.z;
            break;
        case 5:
            thisP->vel.y = thisP->jumpVel;
            thisP->vel.z = 100.0f / SecToFramesF32(1.0f);
            thisP->jumpVel = thisP->jumpVel - 0.27240694444444447;
            p.x = thisP->home.x;
            p.y = thisP->home.y;
            p.z = thisP->home.z;
            break;
    }
    thisP->pos.x = p.x;
    thisP->pos.y = p.y;
    thisP->pos.z = p.z;
}

/* Motion change of a player with a shift blend. */
#define PLAYER_MOTION_SHIFT(p, idx, attr) \
    do { \
        s16 *m = (s16 *)fn_1_2670(&(p)->motions, (idx)); \
        s16 mot = *m; \
 \
        if ((p)->motNo != (idx)) { \
            fn_1_1FD64(&(p)->wall, 0x40000002); \
            CharMotionShiftSet((s16)(p)->charNo, mot, 0.0f, 8.0f, (attr)); \
            (p)->motNo = (idx); \
        } \
    } while (0)

/* Player update: per play phase (1 jump in, 2 play, 3 and 4 fall, 5 knocked away) motion, movement and effects, then
 * the common update fn_1_8354; while playing, items near the player are checked (fn_1_DBCC). */
#pragma dont_inline on
void fn_1_8A7C(M711PLAYER *thisP)
{
    switch (thisP->phase) {
        case 1:
            thisP->home.x += thisP->vel.x;
            thisP->home.y += thisP->vel.y;
            thisP->home.z += thisP->vel.z;
            PLAYER_MOTION_SHIFT(thisP, 0, 0x40000001);
            if (((thisP->tick + thisP->idx) & 3) == 0) {
                Vec p;
                void *o;

                p = thisP->pos;
                p.y += 50.0f;
                o = fn_1_12BF4(0x10);
                if (o != 0) {
                    o = fn_1_471C(o, &p);
                }
                (void)o; // MATCH HACK
            }
            break;
        case 2: {
            Vec stick;
            Vec p;

            fn_1_AA90(thisP, &stick);
            fn_1_9BC8(thisP, &stick);
            PLAYER_MOTION_SHIFT(thisP, 0, 0x40000001);
            p = thisP->pos;
            p.y += 50.0f;
            if (thisP->gainTimer > 0) {
                if ((thisP->gainTimer & 1) == 0) {
                    void *o = fn_1_12BF4(0x10);

                    if (o != 0) {
                        o = fn_1_51D4(o, &p);
                    }
                }
                thisP->gainTimer--;
            }
            if (thisP->lossTimer > 0) {
                if ((thisP->lossTimer & 1) == 0) {
                    void *o = fn_1_12BF4(0x10);

                    if (o != 0) {
                        o = fn_1_4C48(o, &p);
                    }
                }
                thisP->lossTimer--;
            }
            thisP->tilt = thisP->tilt + 0.1 * thisP->trackVel.x;
            thisP->tilt = thisP->tilt - thisP->tilt / SecToFramesF32(1.0f);
            break;
        }
        case 3:
            PLAYER_MOTION_SHIFT(thisP, 3, 0);
            thisP->tilt = thisP->tilt - thisP->tilt / SecToFramesF32(0.2f);
            break;
        case 4:
            thisP->home.y += thisP->fallSpeed;
            PLAYER_MOTION_SHIFT(thisP, 3, 0);
            thisP->tilt = thisP->tilt - thisP->tilt / SecToFramesF32(0.2f);
            break;
        case 5:
            thisP->home.x += thisP->vel.x;
            thisP->home.y += thisP->vel.y;
            thisP->home.z += thisP->vel.z;
            PLAYER_MOTION_SHIFT(thisP, 2, 0);
            thisP->tilt = thisP->tilt - thisP->tilt / SecToFramesF32(0.2f);
            break;
        default:
            PLAYER_MOTION_SHIFT(thisP, 0, 0x40000001);
            break;
    }
    fn_1_8354(thisP);
    if (thisP->phase == 2) {
        Vec p;

        p.x = thisP->pos.x;
        p.y = thisP->pos.y;
        p.z = thisP->pos.z;
        p.y += 60.0f;
        fn_1_DBCC(&p, thisP->idx);
    }
}
#pragma dont_inline reset

/* @@TODO fn_1_9018 */

/* Keeps the track point inside x in [-600, 600] and y in [-450, 300], stopping the motion on that axis. */
void fn_1_905C(M711PLAYER *thisP)
{
    if (thisP->track.x > 600.0f) {
        thisP->track.x = 600.0f;
        thisP->trackVel.x = 0.0f;
    }
    if (thisP->track.x < -600.0f) {
        thisP->track.x = -600.0f;
        thisP->trackVel.x = 0.0f;
    }
    if (thisP->track.y > 300.0f) {
        thisP->track.y = 300.0f;
        thisP->trackVel.y = 0.0f;
    }
    if (thisP->track.y < -450.0f) {
        thisP->track.y = -450.0f;
        thisP->trackVel.y = 0.0f;
    }
}

/* Player-player collision: if a and b are closer than 400, writes the displacement that moves each to the
 * 400 separation (along the line between them, from the midpoint) and returns 1. */
extern Vec lbl_1_data_348;

void fn_1_9018(M711LOOK *thisP)
{
    Vec tmp = lbl_1_data_348;

    *(Vec *)((u8 *)thisP + 0x70) = tmp;
}

u8 fn_1_9140(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB)
{
    f64 dx;
    f64 dy;
    f64 d;
    f64 ux;
    f64 uy;
    f64 mx;
    f64 my;

    if (lbl_1_bss_308 == 0) {
        lbl_1_bss_300 = 125.0;
        lbl_1_bss_308 = 1;
    }
    dx = b->x - a->x;
    dy = b->y - a->y;
    d = sqrt(dx * dx + dy * dy);
    if (d > lbl_1_bss_300 || d == 0.0) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
        return 0;
    }
    ux = dx * lbl_1_bss_300 / d;
    uy = dy * lbl_1_bss_300 / d;
    mx = 0.5 * (b->x + a->x);
    my = 0.5 * (b->y + a->y);
    ux = ux / 2.0;
    uy = uy / 2.0;
    outA->x = mx - ux - a->x;
    outA->y = my - uy - a->y;
    outB->x = mx + ux - b->x;
    outB->y = my + uy - b->y;
    return 1;
}

/* Pushes this player and every other player that overlaps it apart on the track plane, then clamps both. */
void fn_1_952C(M711PLAYER *thisP)
{
    M711PLAYER *p;
    LNODE *end;
    u8 hit;
    LNODE *tmp;
    LNODE *tmp2;
    Vec moveA;
    Vec moveB;
    u8 clamped;

    tmp = lbl_1_bss_2F8.next;
    tmp2 = tmp;
    p = (M711PLAYER *)tmp2;
    end = &lbl_1_bss_2F8;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (thisP != p) {
            hit = fn_1_9140((PLAYER *)thisP, &thisP->track, &p->track, &moveA, &moveB);
            thisP->track.x += moveA.x;
            thisP->track.y += moveA.y;
            p->track.x += moveB.x;
            p->track.y += moveB.y;
            if (hit) {
                clamped = 0; // MATCH HACK
                fn_1_905C(thisP);
                fn_1_905C(p);
            }
        }
        next = p->node.next;
        p = (M711PLAYER *)next;
    }
}

/* Copies each player's position out, indexed by player number. */
void fn_1_9B38(Vec *pos)
{
    M711PLAYER *p;
    s32 i;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_2F8.next;
    f2 = first;
    p = (M711PLAYER *)f2;
    end = &lbl_1_bss_2F8;
    i = 0;

    while ((LNODE *)p != end) {
        LNODE *next;

        pos[i].x = p->pos.x;
        pos[i].y = p->pos.y;
        pos[i].z = p->pos.z;
        next = p->node.next;
        p = (M711PLAYER *)next;
        i++;
    }
}

/* Stick movement on the track plane: accelerate by the stick (20 units per second), 3% drag, clamp to the play area. */
s32 fn_1_9BC8(M711PLAYER *thisP, Vec *stick)
{
    if (lbl_1_bss_310[0] == 0) {
        lbl_1_bss_30C = 20.0 / SecToFramesF32(1.0f);
        lbl_1_bss_310[0] = 1;
    }
    thisP->trackVel.x = thisP->trackDelta.x + lbl_1_bss_30C * stick->x;
    thisP->trackVel.y = thisP->trackDelta.y + lbl_1_bss_30C * stick->y;
    thisP->trackVel.x = thisP->trackVel.x - 0.03 * thisP->trackDelta.x;
    thisP->trackVel.y = thisP->trackVel.y - 0.03 * thisP->trackDelta.y;
    thisP->track.x += thisP->trackVel.x;
    thisP->track.y += thisP->trackVel.y;
    if (thisP->track.x > 600.0f) {
        thisP->track.x = 600.0f;
        thisP->trackVel.x = 0.0f;
    }
    if (thisP->track.x < -600.0f) {
        thisP->track.x = -600.0f;
        thisP->trackVel.x = 0.0f;
    }
    if (thisP->track.y > 300.0f) {
        thisP->track.y = 300.0f;
        thisP->trackVel.y = 0.0f;
    }
    if (thisP->track.y < -450.0f) {
        thisP->track.y = -450.0f;
        thisP->trackVel.y = 0.0f;
    }
    return 1;
}

/* COM decision: picks a behaviour for the difficulty, a random target for the first two, and the time to the next decision. */
void fn_1_9DE0(M711PLAYER *thisP)
{
    thisP->comMode = lbl_1_data_354[thisP->unk88][fn_1_22450() & 0xF];
    if (thisP->comMode < 2) {
        thisP->comGoalX = fn_1_22534(-600.0f, 600.0f);
        thisP->comGoalY = fn_1_22534(-450.0f, 300.0f);
    }
    thisP->comTimer = SecToFramesF(2.0) + fn_1_224D4() * SecToFramesF32(2.0f);
}

/* COM direction toward its goal (clamped to the play area); returns 1 with a zero vector once within 25 on both axes. */
u8 fn_1_9ED0(M711PLAYER *thisP, Vec *dir)
{
    if (thisP->comGoalX > 600.0f) {
        thisP->comGoalX = 600.0f;
    }
    if (thisP->comGoalX < -600.0f) {
        thisP->comGoalX = -600.0f;
    }
    if (thisP->comGoalY > 300.0f) {
        thisP->comGoalY = 300.0f;
    }
    if (thisP->comGoalY < -450.0f) {
        thisP->comGoalY = -450.0f;
    }
    dir->x = thisP->comGoalX - thisP->track.x;
    dir->y = thisP->comGoalY - (50.0 + thisP->track.y);
    dir->z = 0.0f;
    if (fabs(dir->x) < 25.0 && fabs(dir->y) < 25.0) {
        dir->x = 0.0f;
        dir->y = 0.0f;
        dir->z = 0.0f;
        return 1;
    }
    PSVECNormalize(dir, dir);
    return 0;
}

/* COM stick: re-decides when the timer runs out, takes an item as the goal when its kind is wanted for the
 * difficulty (mode 2 any item, 3 nearest, 4 nearest ahead), steers to the goal, and dodges nearby items. */
void fn_1_A0D0(M711PLAYER *thisP, Vec *out)
{
    Vec item;
    Vec nearest;
    Vec nearAhead;
    Vec ahead;
    s32 kind;
    s32 nearKind;
    s32 aheadKind;
    s32 dodgeKind;

    if (--thisP->comTimer < 0) {
        fn_1_9DE0(thisP);
    }
    kind = fn_1_CC44(&item);
    switch (thisP->comMode) {
        case 2:
            if (kind >= 0 && lbl_1_data_454[thisP->unk88][kind]) {
                thisP->comGoalX = item.x;
                thisP->comGoalY = item.y;
                thisP->comGoalZ = item.z;
            }
            break;
        case 3:
            nearKind = fn_1_D7F0(&thisP->drawPos, &nearest);
            if (nearKind >= 0 && lbl_1_data_454[thisP->unk88][nearKind]) {
                thisP->comGoalX = nearest.x;
                thisP->comGoalY = nearest.y;
                thisP->comGoalZ = nearest.z;
            }
            break;
        case 4:
            aheadKind = fn_1_D954(&thisP->drawPos, &thisP->track, &nearAhead);
            if (aheadKind >= 0 && lbl_1_data_454[thisP->unk88][aheadKind]) {
                thisP->comGoalX = nearAhead.x;
                thisP->comGoalY = nearAhead.y;
                thisP->comGoalZ = nearAhead.z;
            }
            break;
    }
    if (thisP->comMode == 0) {
        fn_1_9ED0(thisP, out);
    } else if (fn_1_9ED0(thisP, out)) {
        fn_1_9DE0(thisP);
    }
    if ((kind == 4 && thisP->unk88 > 0) || (kind > 1 && kind < 4 && thisP->unk88 == 0)) {
        fn_1_A7EC(thisP, out, &item);
    } else if (thisP->unk88 == 3) {
        dodgeKind = fn_1_D954(&thisP->drawPos, &thisP->track, &ahead);
        if (dodgeKind == 4) {
            fn_1_A7EC(thisP, out, &ahead);
        }
    }
}

/* COM steering toward target: a random direction when already on it, else the unit vector toward it while within 350. */
void fn_1_A7EC(M711PLAYER *thisP, Vec *out, Vec *target)
{
    f64 dx;
    f64 dy;
    f64 dist2;
    f32 angle;

    dx = thisP->track.x - target->x;
    dy = 50.0f + thisP->track.y - target->y;
    dist2 = dx * dx + dy * dy;
    if (dist2 < 1.0) {
        angle = (fn_1_224FC(360.0f) - 180.0f) * M_PI / 180.0;
        out->x = cos(angle);
        out->y = sin(angle);
        return;
    }
    if (sqrt(dist2) < 350.0) {
        out->x = dx;
        out->y = dy;
        PSVECNormalize(out, out);
    }
}

/* Stick input of a player (x, y in out): read from the pad, or from the COM logic (fn_1_A0D0) for COM players. */
extern const f32 lbl_1_rodata_228;
void fn_1_AA90(M711PLAYER *thisP, Vec *out)
{
    f64 x;
    f64 y;

    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if (fn_1_1EB6C() == 2) {
        x = lbl_1_rodata_228; // MATCH HACK
        y = lbl_1_rodata_228;
        if (thisP->pad < 0) {
            fn_1_A0D0(thisP, out);
            if (thisP->unk88 == 0) {
                out->x *= 0.75;
                out->y *= 0.75;
            }
        } else {
            x = HuPadStkXf[thisP->pad];
            y = HuPadStkYf[thisP->pad];
            out->x = x;
            out->y = y;
            out->z = 0.0f;
        }
    }
}

/* Heading (degrees) of the object's XZ position, in (-180, 180]. */
f32 fn_1_ABE8(M711POSOBJ *thisP)
{
    f32 x = thisP->pos.x;
    f32 z = thisP->pos.z;
    f32 ang = 90.0 + 180.0 * (atan2(x, z) / M_PI);

    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    return ang;
}

#pragma dont_inline off
void *fn_1_ACB0(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

/* DRAFT: adapted from a similar function (REL:fn_1_BC60, 92% similar); behavior not verified. */
/* Static initializer: player timing constants, the player list and the rise speed. */
#pragma dont_inline off
void fn_1_AD08(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_298 = SecToFrames(2);
    lbl_1_bss_29C = 210;
    lbl_1_bss_2A0 = 210;
    lbl_1_bss_2E4 = 120.0f;
    l = &lbl_1_bss_2F8;
    fn_1_1DF34((M711LNODE_m779 *)l);
    l2 = l;
    fn_1_12A24(l2, fn_1_ADAC, lbl_1_bss_2EC);
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_ADAC(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
/* @@TODO fn_1_AE04 */
#pragma dont_inline reset

void fn_1_AE04(LNODE *list, void (*volatile func)(M711SHOT2 *))
{
    LNODE *end = list;
    LNODE *it = list->next;
    LNODE *first = it;

    fn_1_AE64(first, end, (void (*)(M711SHOT *))func);
}

void fn_1_AE64(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M711SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* HUD constructor. */
M711SCOREHUD *fn_1_AEC4(M711SCOREHUD *thisP)
{
    M711LISTENER *base = &thisP->base;
    M711LISTENER *b2 = base;
    s32 i;
    u8 *self;

    fn_1_1DF34((M711LNODE *)b2);
    base->vtbl = ((u8 *)lbl_1_data_17C);
    base->phase = 0;
    fn_1_1DFF8((M711LNODE *)base, (M711LNODE *)lbl_1_bss_3B4);
    self = (u8 *)&thisP->shown;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_10 = self;
    thisP->base.vtbl = lbl_1_data_4E0;
    thisP->shown = 0;
    for (i = 0; i < 4; i++) {
        M711SCOREROW *volatile row = &thisP->row[i]; // MATCH HACK
    }
    return thisP;
}

/* Lays out panel `idx` around (x, y) with the given text width and height, clamped to the screen. */
void fn_1_AF80(M711SCOREHUD *hud, int idx, u8 wide, f32 x, f32 y, f32 w, f32 h)
{
    M711SCOREROW *p = &hud->row[idx];
    f32 hh;
    f32 base;
    s32 n;
    f32 fw;
    f32 halfW;
    f32 halfH;
    f32 pad;
    f32 sx;

    hh = h - 6.0f;
    base = 0.0f;
    if (wide) {
        base = 48.0f;
    }
    n = (s32)(base + w);
    n = (n + 15) & 0xFFF0;
    fw = (f32)n;
    halfW = fw / 2.0f;
    halfH = hh / 2.0f;
    if (x + halfW > 562.0f) {
        x = 562.0f - halfW;
    }
    if (x - halfW < 16.0f) {
        x = 16.0f + halfW;
    }
    if (y + halfH > 442.0f) {
        y = 442.0f - halfH;
    }
    if (y - halfH < 39.0f) {
        y = 39.0f + halfH;
    }
    sx = x - halfW;
    pad = (fw - base) / 2.0f;
    sx += (base + pad) - 0.5f * w;
    p->width = fw;
    p->x = x;
    p->y = y;
    p->sx = sx;
    p->sy = y;
}

/* Creates the panel of player `idx` at its corner of the screen. */
void fn_1_B190(M711SCOREHUD *hud, int idx, int chr)
{
    M711SCOREROW *p;
    MGSCORE *score;

    fn_1_AF80(hud, idx, 1, lbl_1_rodata_3C0[idx][0], lbl_1_rodata_3C0[idx][1], 60.0f, 48.0f);
    p = &hud->row[idx];
    p->win = 0;
    p->box = MgScoreBoxCreateChar((s16)p->width, 0x30, chr);
    MgScoreBoxTPLvlSet(p->box, 0.0f);
    MgScoreBoxDispSet(p->box, 0);
    MgScoreBoxCharColorSet(p->box, idx);
    MgScoreBoxPosSet(p->box, p->x, p->y);
    score = p->score = MgScoreCreate(0xBA001A, -1, 1);
    MgScoreDigitNumSet(score, 3);
    MgScoreDispOff(score);
    MgScorePosSet(score, p->sx, p->sy);
    MgScoreColorSet(score, 255, 216, 21);
    p->chr = chr;
    p->value = 0;
}

/* Writes the word at +0x24 of record idx (0x28-byte records). */
void fn_1_B4CC(u8 *base, s32 idx, s32 val)
{
    *(s32 *)(base + idx * 0x28 + 0x24) = val;
}

/* Sets the flag byte at +0x1C of record idx. */
void fn_1_B4DC(u8 *base, s32 idx)
{
    *(u8 *)(base + idx * 0x28 + 0x1C) = 1;
}

/* Pushes one panel to the score box and score number. */
void fn_1_B4F0(HUD *hud, M711SCOREROW *p)
{
    MgScoreBoxPosSet(p->box, p->x, p->y);
    MgScoreBoxDispSet(p->box, 1);
    MgScoreBoxTPLvlSet(p->box, 1.0f);
    MgScorePosSet(p->score, 7.0f + p->x - 10.0f, p->y);
    MgScoreValueIntSet(p->score, p->value);
    MgScoreDispOn(p->score);
    MgScoreTPLvlSet(p->score, 1.0f);
}

/* Draw hook: while shown, pushes every row to its score box and number. */
void fn_1_B5A0(M711SCOREHUD *thisP)
{
    M711SCOREROW *row;
    s32 i;

    if (thisP->shown) {
        for (i = 0; i < 4; i++) {
            row = &thisP->row[i];
            MgScoreBoxPosSet(row->box, row->x, row->y);
            MgScoreBoxDispSet(row->box, 1);
            MgScoreBoxTPLvlSet(row->box, 1.0f);
            MgScorePosSet(row->score, 7.0f + row->x - 10.0f, row->y);
            MgScoreValueIntSet(row->score, row->value);
            MgScoreDispOn(row->score);
            MgScoreTPLvlSet(row->score, 1.0f);
        }
    }
}

/* @@TODO fn_1_B68C */

/* Camera destructor. */
void fn_1_B68C(M711LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
    switch (phase) {
        case 0:
        case 1:
            break;
        case 2:
            *(u8 *)((u8 *)thisP + 0x10) = 1;
            break;
        case 3:
        case 4:
            break;
    }
}

CAM *fn_1_B6C8(CAM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_4E0;
        if (&thisP->viewW != 0) {
            lbl_1_bss_10 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_17C;
            if (thisP != 0) {
                fn_1_1DF40(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_B764(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Screen capture ctor (m756 fn_1_CB70 twin): list node, the view singleton, the capture buffer and its textures, identity
 * matrices. */
M711FX_m777 *fn_1_B7C0(M711FX_m777 *thisP)
{
    M711VEC_m777 *vb;
    M711FX_m777 *self;
    u8 *base;
    void **pd;
    M711VEC_m777 *vb0;
    u32 size;
    M711FX_m777 *self2;
    void *data;
    void *bufData;

    self = thisP;
    self2 = self;
    fn_1_1DF34((LNODE *)&self2->node);
    self->vt = lbl_1_data_17C;
    self->type = 0;
    fn_1_1DFF8((LNODE *)&self->node, &(*(LNODE *)&lbl_1_bss_3B4));
    base = (u8 *)&thisP->model;
    if (base != 0) {
        base = base - 0x10;
    }
    lbl_1_bss_1C = base;
    fn_1_1F964((M711MODELREC *)&thisP->model, (void *)fn_1_BF4C);
    thisP->vt = lbl_1_data_4FC;
    size = GXGetTexBufferSize(0x140, 0xF0, 4, 0, 0);
    vb0 = &thisP->bufA;
    vb = vb0;
    vb->unk0 = 0;
    vb->count = 0;
    vb->data = 0;
    fn_1_C860(vb, size, lbl_1_data_4F8);
    thisP->unk60 = HuDataSelHeapReadNum(0x5A0016, 0x10000000, HEAP_DATA);
    thisP->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x5A0017, 0x10000000, HEAP_DATA));
    thisP->sizeA = 0.0f;
    thisP->sizeB = 0.0f;
    fn_1_2026C((M711MODELREC *)&thisP->model, thisP);
    fn_1_200C0((M711MODELREC *)&thisP->model, 2);
    PSMTXIdentity(thisP->mtx[0]);
    PSMTXIdentity(thisP->mtx[1]);
    PSMTXIdentity(thisP->mtx[2]);
    PSMTXIdentity(thisP->mtx[3]);
    pd = (void **)&thisP->bufA.data;
    data = *pd;
    bufData = data;
    GXInitTexObj((GXTexObj *)thisP->cap, bufData, 0x140, 0xF0, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObj((GXTexObj *)thisP->blur, thisP->unk60, 0x80, 0x80, GX_TF_IA8, GX_REPEAT, GX_REPEAT, GX_TRUE);
    GXInitTexObjLOD((GXTexObj *)thisP->blur, GX_LIN_MIP_LIN, GX_LINEAR, 0.0f, 7.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M711INTVEC *fn_1_B9D0(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_12CF4(d);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

M711INTVEC *fn_1_BA64(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_12CF4(d);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Player destructor. */
/* Screen capture dtor: frees the capture buffer, releases the model and the view singleton, unlinks the node. */
M711FX_m777 *fn_1_BAF0(M711FX_m777 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vt = lbl_1_data_4FC;
        if (&thisP->bufA != 0) {
            if (&thisP->bufA != 0) {
                if (&thisP->bufA != 0) {
                    void ***q = &thisP->bufA.data;

                    if (*q != 0) {
                        void ***q2 = &thisP->bufA.data;
                        void *d = *q2;

                        fn_1_12CF4(d);
                    }
                }
            }
        }
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1FCE4((M711MODELREC *)&thisP->model, -1);
            }
        }
        if (&thisP->model != 0) {
            lbl_1_bss_1C = 0;
        }
        if (thisP != 0) {
            thisP->vt = lbl_1_data_17C;
            if (thisP != 0) {
                fn_1_1DF40(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Listener: marks the phase as finished. */
#pragma dont_inline off
void fn_1_BC0C(M711LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
}
#pragma dont_inline reset

/* Camera position and the far plane stretched for the effect texture. */
#pragma dont_inline on
void fn_1_BC24(Vec *position, f32 *farPlane)
{
    Vec scratchPos;
    f32 scratchPersp;

    Hu3DCameraPosGet(1, position, &scratchPos, &scratchPos);
    Hu3DCameraPerspectiveGet(1, &scratchPersp, &scratchPersp, farPlane);
    *farPlane *= 1.8;
}
#pragma dont_inline reset

/* Per-frame update of the four texture matrices around the camera, scrolling the two layers. */
#pragma dont_inline on
/* Per-frame update of the four texture matrices around the camera, scrolling the two layers. */
#pragma dont_inline on
void fn_1_BC94(M711FX_m777 *fx)
{
    Vec camPos;
    Vec scratchVec;
    f32 farPlane;
    f32 scratchPersp;
    f32 scale;

    Hu3DCameraPosGet(1, &camPos, &scratchVec, &scratchVec);
    Hu3DCameraPerspectiveGet(1, &scratchPersp, &scratchPersp, &farPlane);
    farPlane *= 1.8;
    PSMTXScale(fx->mtx[0], farPlane, 1.0f, farPlane);
    PSMTXTransApply(fx->mtx[0], fx->mtx[0], camPos.x, 0.0f, camPos.z);
    fx->sizeA = fx->sizeA - 1500.0f / SecToFrames(7);
    fx->sizeB = fx->sizeB - 1500.0f / SecToFrames(0x11);
    scale = farPlane / 1500.0f;
    PSMTXScale(fx->mtx[1], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[1], fx->mtx[1], (camPos.x - 0.5 * fx->sizeA) / 1500.0,
                    (camPos.z + 0.8 * fx->sizeB) / 1500.0, 0.0f);
    PSMTXScale(fx->mtx[2], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[2], fx->mtx[2], (camPos.x + fx->sizeA) / 1500.0f,
                    (camPos.z + fx->sizeB) / 1500.0f, 0.0f);
    PSMTXScale(fx->mtx[3], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[3], fx->mtx[3], camPos.x / 1500.0f, camPos.z / 1500.0f, 0.0f);
}
#pragma dont_inline reset
#pragma dont_inline reset

/* @@TODO fn_1_BF4C */

/* The capture buffer's texture memory. */
static inline void **CapData(M711FX_m777 *fx)
{
    void ***pd = &fx->bufA.data;

    return *pd;
}

void fn_1_BF84(M711FX_m777 *fx, s32 volatile map, s32 volatile id, Mtx mtx)
{
    Mtx proj;
    f32 fov;
    f32 nearFar;

    GXSetTexCopySrc(0, 0, 0x280, 0x1E0);
    GXSetTexCopyDst(0x140, 0xF0, GX_TF_RGB565, 1);
    GXCopyTex(CapData(fx), 0);
    GXPixModeSync();
    GXLoadTexObj((GXTexObj *)fx->cap, map);
    Hu3DCameraPerspectiveGet(1, &fov, &nearFar, &nearFar);
    C_MTXLightPerspective(proj, fov, 1.2f, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, mtx, proj);
    GXLoadTexMtxImm(proj, id, GX_MTX3x4);
}

/* Binds the blur texture and its texture matrix. */
#pragma dont_inline on
/* Binds the blur texture and its texture matrix. */
#pragma dont_inline on
void fn_1_BF4C(HU3DMODEL *model, Mtx *volatile mtx)
{
    fn_1_C198(model->hookData, *mtx);
}

void fn_1_C09C(M711FX_m777 *fx, GXTexMapID map, u32 id)
{
    GXLoadTexObj((GXTexObj *)fx->blur, map);
    GXLoadTexMtxImm(fx->mtx[2], id, GX_MTX2x4);
}
#pragma dont_inline reset
#pragma dont_inline reset

void fn_1_C0E8(M711FX_m777 *fx, s32 volatile texMap, s32 volatile id)
{
    HuSprTexLoad(fx->anim, 0, (s16)texMap, 1, 1, 1);
    GXLoadTexMtxImm(fx->mtx[3], id, GX_MTX2x4);
}

#pragma dont_inline on
void fn_1_C148(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord)
{
    GXSetIndTexOrder(stage, coord, map);
    GXSetIndTexCoordScale(stage, GX_ITS_1, GX_ITS_1);
}
#pragma dont_inline reset

/* Draws the 4 stage water composite: framebuffer capture, indirect warp through the two scrolling textures, then the disc mesh. */
void fn_1_C198(M711FX_m777 *fx, Mtx mtx)
{
    Mtx combined;

    PSMTXConcat(mtx, fx->mtx[0], combined);
    GXLoadPosMtxImm(combined, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    fn_1_BF84(fx, GX_TEXMAP0, 0x1E, combined);
    GXLoadTexObj((GXTexObj *)fx->blur, GX_TEXMAP1);
    GXLoadTexMtxImm(fx->mtx[2], 0x21, GX_MTX2x4);
    HuSprTexLoad(fx->anim, 0, 2, 1, 1, 1);
    GXLoadTexMtxImm(fx->mtx[3], 0x24, GX_MTX2x4);
    GXLoadTexMtxImm(fx->mtx[1], 0x27, GX_MTX2x4);
    GXSetNumTexGens(4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, 0x1E, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, 0x27, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, 0x21, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX0, 0x24, 0, 0x7D);
    GXSetIndTexMtx(GX_ITM_0, lbl_1_rodata_44C[0], 0);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_44C[1], 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_44C[2], 0);
    GXSetNumIndStages(2);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD3, GX_TEXMAP2);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetTevKColor(GX_KCOLOR0, lbl_1_rodata_404);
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
    fn_1_C754((M711FX *)fx);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetNumIndStages(0);
}

/* Submits the indexed disc mesh. */
#pragma dont_inline on
void fn_1_C754(M711FX *fx)
{
    GXClearVtxDesc();
    GXSetVtxDescv((GXVtxDescList *)lbl_1_rodata_494);
    GXSetVtxAttrFmtv(GX_VTXFMT0, (GXVtxAttrFmtList *)lbl_1_rodata_4B4);
    GXSetArray(GX_VA_POS, (void *)lbl_1_rodata_500, 6);
    GXSetArray(GX_VA_CLR0, (void *)lbl_1_rodata_400, 2);
    GXSetArray(GX_VA_TEX0, (void *)lbl_1_rodata_5C0, 4);
    GXCallDisplayList((void *)lbl_1_rodata_640, 0x60);
}
#pragma dont_inline reset

M711INTVEC *fn_1_C7DC(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_12CF4(d);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* vector<char>(n, val). */
#pragma dont_inline on
/* vector<char>(n, val). */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_C860 {
extern "C" char lbl_1_data_525[];
extern "C" char lbl_1_data_510[];
extern "C" void fn_1_C860(__vector<s8, lbl_1_data_525> *self, u32 count, const s8 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_510);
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
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_C958(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Glow constructor. */
M711FIELD *fn_1_C9B4(M711FIELD *thisP)
{
    M711LISTENER *base = &thisP->base;
    M711LISTENER *b2 = base;
    extern s32 lbl_1_bss_318;
    u8 *self;
    void *cam;

    fn_1_1DF34((M711LNODE *)b2);
    base->vtbl = ((u8 *)lbl_1_data_17C);
    base->phase = 0;
    fn_1_1DFF8((M711LNODE *)base, (M711LNODE *)lbl_1_bss_3B4);
    self = (u8 *)&thisP->floor;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_18 = self;
    thisP->base.vtbl = lbl_1_data_564;
    fn_1_1F880(&thisP->floor, 0x5A000B);
    fn_1_1F880(&thisP->wall[0], 0x5A000C);
    fn_1_1F880(&thisP->wall[1], 0x5A000D);
    fn_1_1F880(&thisP->wall[2], 0x5A000E);
    fn_1_1F880(&thisP->wall[3], 0x5A000F);
    cam = lbl_1_bss_24;
    lbl_1_bss_318 = (s32)cam;
    fn_1_1FD2C(&thisP->floor, 1);
    fn_1_1FD2C(&thisP->wall[0], 1);
    fn_1_1FD2C(&thisP->wall[1], 1);
    fn_1_1FD2C(&thisP->wall[2], 1);
    fn_1_1FD2C(&thisP->wall[3], 1);
    fn_1_CE00(thisP);
    return thisP;
}

#pragma dont_inline off
M711FIELD *fn_1_CAF0(M711FIELD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = ((void * *)lbl_1_data_564);
        fn_1_D588();
        if (&thisP->wall[3] != 0) {
            if (&thisP->wall[3] != 0) {
                fn_1_1FCE4(&thisP->wall[3], -1);
            }
        }
        if (&thisP->wall[2] != 0) {
            if (&thisP->wall[2] != 0) {
                fn_1_1FCE4(&thisP->wall[2], -1);
            }
        }
        if (&thisP->wall[1] != 0) {
            if (&thisP->wall[1] != 0) {
                fn_1_1FCE4(&thisP->wall[1], -1);
            }
        }
        if (&thisP->wall[0] != 0) {
            if (&thisP->wall[0] != 0) {
                fn_1_1FCE4(&thisP->wall[0], -1);
            }
        }
        if (&thisP->floor != 0) {
            if (&thisP->floor != 0) {
                fn_1_1FCE4(&thisP->floor, -1);
            }
        }
        if (&thisP->floor != 0) {
            (*(M711FIELD * *)&lbl_1_bss_18) = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = ((u8 *)lbl_1_data_17C);
            if (thisP != 0) {
                fn_1_1DF40(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* @@TODO fn_1_CC44 */

/* Random item position at camera path time t: a point in the view plane (spread shrinks with the kind's size) placed
 * relative to the path position; ofs receives the view-plane offset, out the world position. */
/* Item size per kind. */
static const f32 itemSize[5] = { 180.0f, 180.0f, 180.0f, 180.0f, 300.0f };

void fn_1_CC84(void *thisP, Vec *out, Vec *ofs, f32 t, s32 kind)
{
    static const Vec up = { 0.0f, 1.0f, 0.0f };
    extern s32 lbl_1_bss_318;
    f32 r;
    Vec eye;
    Vec at;
    Mtx m;

    fn_1_3C4C((M711CAMERA *)lbl_1_bss_318, &eye, t);
    fn_1_3C4C((M711CAMERA *)lbl_1_bss_318, &at, 3.0f + t);
    C_MTXLookAt(m, &eye, &up, &at);
    PSMTXInverse(m, m);
    r = 0.6f * (itemSize[kind] / 2.0f);
    ofs->x = fn_1_22534(-600.0f + r, 600.0f - r);
    ofs->y = fn_1_22534(-350.0f + r, 350.0f - r);
    ofs->z = 0.0f;
    PSMTXMultVecSR(m, ofs, out);
    PSVECAdd(&eye, out, out);
    ofs->z = out->z;
}

/* Item placement: 100 times evenly spread over the camera path (from 3 s on... see the constants), shuffled; the first 35
 * get an item of the kind from lbl_1_rodata_6E0 at a random view-plane spot (fn_1_CC84). */
#pragma dont_inline off
void fn_1_CE00(M711FIELD *thisP)
{
    static const s32 kinds[35] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
                                   1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4 };
    extern s32 lbl_1_bss_318;
    s32 i;
    s32 m;
    s32 j;
    s32 n;
    void *item0;
    void *item1;
    void *item2;
    void *item3;
    void *item4;
    s32 k;
    M711CAMERA *cam;
    f32 t;
    f32 end;
    f32 start;
    f32 step;
    f32 a;
    f32 b;
    f32 e1;
    f32 e2;
    f32 times[100];
    Vec out;
    Vec ofs;

    n = 100;
    cam = (M711CAMERA *)lbl_1_bss_318;
    e1 = cam->maxTime;
    e2 = e1;
    end = e2;
    start = 180.0f;
    step = (end - 360.0) / n;
    for (m = 0; m < n; m++) {
        times[m] = start + step * m;
    }
    for (j = 0; j < n; j++) {
        k = n * (fn_1_22450() & 0xFFFF) / 0x10000;
        a = times[j];
        b = times[k];
        times[k] = a;
        times[j] = b;
    }
    for (i = 0; i < 35; i++) {
        t = times[i];
        fn_1_CC84(thisP, &out, &ofs, t, kinds[i]);
        switch (kinds[i]) {
            case 0: {
                item0 = fn_1_12BF4(0x44);
                if (item0 != 0) {
                    item0 = fn_1_D328(item0, &thisP->floor, 0, &out, &ofs, t);
                }
                (void)item0; // MATCH HACK
                break;
            }
            case 1: {
                item1 = fn_1_12BF4(0x44);
                if (item1 != 0) {
                    item1 = fn_1_D328(item1, &thisP->wall[0], 1, &out, &ofs, t);
                }
                (void)item1; // MATCH HACK
                break;
            }
            case 2: {
                item2 = fn_1_12BF4(0x44);
                if (item2 != 0) {
                    item2 = fn_1_D328(item2, &thisP->wall[1], 2, &out, &ofs, t);
                }
                (void)item2; // MATCH HACK
                break;
            }
            case 3: {
                item3 = fn_1_12BF4(0x44);
                if (item3 != 0) {
                    item3 = fn_1_D328(item3, &thisP->wall[2], 3, &out, &ofs, t);
                }
                (void)item3; // MATCH HACK
                break;
            }
            case 4: {
                item4 = fn_1_12BF4(0x44);
                if (item4 != 0) {
                    item4 = fn_1_D328(item4, &thisP->wall[3], 4, &out, &ofs, t);
                }
                (void)item4; // MATCH HACK
                break;
            }
        }
    }
}
#pragma dont_inline reset

/* Per frame: scrolls the field, runs the camera and updates the items. */
void fn_1_D26C(M711LISTENER *thisP)
{
    extern f32 lbl_1_bss_368;
    extern const f32 lbl_1_rodata_780;
    extern s32 lbl_1_bss_318;
    extern u8 lbl_1_bss_31C[0x30];
    extern u8 lbl_1_bss_34C[0xC];

    fn_1_D6E4();
    lbl_1_bss_368 = lbl_1_bss_368 + lbl_1_rodata_780;
    fn_1_3DA0((M711CAMERA *)lbl_1_bss_318, (f32 (*)[4])lbl_1_bss_31C, (Vec *)lbl_1_bss_34C);
    fn_1_D674();
    fn_1_DB30();
}

/* @@TODO fn_1_D2DC */

/* Creates a marker that copies the model record `src`, at *pos. */
#pragma dont_inline on
/* Item ctor: model copied from src, kind, base and display positions, course depth; linked into lbl_1_bss_378. */
M711MDLNODE14 *fn_1_D328(M711MDLNODE14 *thisP, M711MODELREC *volatile src, s32 volatile kind, Vec *base, Vec *pos,
                         f32 volatile depth)
{
    M711MDLNODE14 *self = thisP;

    fn_1_1DF34(&self->node);
    fn_1_1FB80(&thisP->model, src);
    thisP->kind = kind;
    thisP->base = *base;
    thisP->pos = *pos;
    thisP->hit = 0;
    thisP->active = 0;
    thisP->unk38 = 1000.0f;
    thisP->depth = depth;
    fn_1_1DFF8(&thisP->node, &lbl_1_bss_378);
    fn_1_200C0(&thisP->model, 4);
    fn_1_200F8(&thisP->model, 1);
    fn_1_1FD2C(&thisP->model, 1);
    fn_1_1FD2C(&thisP->model, 0x4000);
    fn_1_1FD2C(&thisP->model, 0x40000002);
    fn_1_1FD2C(&thisP->model, 0x4000);
    fn_1_1FE4C(&thisP->model, &thisP->base);
    fn_1_20040(&thisP->model, 1.0f);
    M711_SET_CB(thisP->state, lbl_1_data_540);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_CC44(Vec *v)
{
    extern Vec lbl_1_bss_358;
    extern s32 lbl_1_bss_364;

    v->x = lbl_1_bss_358.x;
    v->y = lbl_1_bss_358.y;
    v->z = lbl_1_bss_358.z;
    return lbl_1_bss_364;
}

void fn_1_D2DC(M711LISTENER *thisP, s32 phase)
{
    extern f32 lbl_1_bss_368;
    extern const f32 lbl_1_rodata_6DC;

    thisP->phase &= ~(1L << phase);
    switch (phase) {
        case 0:
        case 1:
            break;
        case 2:
            lbl_1_bss_368 = lbl_1_rodata_6DC;
            break;
        case 3:
        case 4:
            break;
    }
}

void *fn_1_D4AC(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

M711MDLNODE14 *fn_1_D504(M711MDLNODE14 *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1FCE4(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1DF40(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Deletes every node of list bss_378, last first. */
void fn_1_D588(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_378)) {
        LNODE *tmp = lbl_1_bss_378.prev;
        LNODE *tmp2 = tmp;
        M711MDLNODE14 *o = (M711MDLNODE14 *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1FCE4(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1DF40(&o->node, 0);
            }
            fn_1_12CF4(o);
        }
    }
}

/* Per frame update of all markers. */
#pragma dont_inline on
#pragma dont_inline off
/* @@TODO fn_1_D674 */
#pragma dont_inline reset
#pragma dont_inline reset

/* Item update: runs the state, then syncs the model. */
#pragma dont_inline on
/* @@TODO fn_1_D6A4 */
#pragma dont_inline reset

/* Finds the nearest item ahead (smallest positive depth from the scroll position) and remembers its position and kind. */
void fn_1_D6E4(void)
{
    extern f32 lbl_1_bss_368;
    extern Vec lbl_1_bss_358;
    extern s32 lbl_1_bss_364;
    M711MDLNODE14 *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    f32 d;
    f32 best;

    tmp = lbl_1_bss_378.next;
    tmp2 = tmp;
    p = (M711MDLNODE14 *)tmp2;
    end = &lbl_1_bss_378;
    best = 100000.0f;
    lbl_1_bss_364 = -1;
    while ((LNODE *)p != end) {
        LNODE *next;

        d = p->depth - lbl_1_bss_368;
        if (d > 0.0f && best > d) {
            best = d;
            lbl_1_bss_358.x = p->pos.x;
            lbl_1_bss_358.y = p->pos.y;
            lbl_1_bss_358.z = p->pos.z;
            lbl_1_bss_364 = p->kind;
        }
        next = p->node.next;
        p = (M711MDLNODE14 *)next;
    }
}

/* Nearest item ahead of the camera (kinds 0..3 only) to from: copies its pos to out and returns its kind, or -1. */
s32 fn_1_D7F0(Vec *from, Vec *out)
{
    extern f32 lbl_1_bss_368;
    M711MDLNODE14 *p;
    s32 kind;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    f64 best;
    f64 dx;
    f64 dy;
    f64 dz;
    f64 dist2;
    f32 d;

    tmp = lbl_1_bss_378.next;
    tmp2 = tmp;
    p = (M711MDLNODE14 *)tmp2;
    end = &lbl_1_bss_378;
    best = 300000000.0;
    kind = -1;
    while ((LNODE *)p != end) {
        LNODE *next;

        d = p->depth - lbl_1_bss_368;
        if (d > 0.0f && p->kind < 4) {
            dx = p->base.x - from->x;
            dy = p->base.y - from->y;
            dz = p->base.z - from->z;
            dist2 = dx * dx + dy * dy + dz * dz;
            if (best > dist2) {
                best = dist2;
                kind = p->kind;
                out->x = p->pos.x;
                out->y = p->pos.y;
                out->z = p->pos.z;
            }
        }
        next = p->node.next;
        p = (M711MDLNODE14 *)next;
    }
    return kind;
}

/* COM target: among the items ahead (kinds 0..3) within sqrt(27e6) of from, the one closest to the player's track
 * position (2D, the track is 50 below); copies its pos to out and returns its kind, or -1. */
s32 fn_1_D954(Vec *from, Vec *track, Vec *out)
{
    extern f32 lbl_1_bss_368;
    M711MDLNODE14 *p;
    s32 kind;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    f64 best;
    f64 dx;
    f64 dy;
    f64 dz;
    f64 ex;
    f64 ey;
    f64 trackDist2;
    f32 d;
    f64 dist2;

    tmp = lbl_1_bss_378.next;
    tmp2 = tmp;
    p = (M711MDLNODE14 *)tmp2;
    end = &lbl_1_bss_378;
    best = 2000000.0;
    kind = -1;
    while ((LNODE *)p != end) {
        LNODE *next;

        d = p->depth - lbl_1_bss_368;
        if (d > 0.0f && p->kind < 4) {
            dx = p->base.x - from->x;
            dy = p->base.y - from->y;
            dz = p->base.z - from->z;
            dist2 = dx * dx + dy * dy + dz * dz;
            if (27000000.0 > dist2) {
                ex = p->pos.x - track->x;
                ey = p->pos.y - (50.0f + track->y);
                trackDist2 = ex * ex + ey * ey;
                if (best > trackDist2) {
                    best = trackDist2;
                    kind = p->kind;
                    out->x = p->pos.x;
                    out->y = p->pos.y;
                    out->z = p->pos.z;
                }
            }
        }
        next = p->node.next;
        p = (M711MDLNODE14 *)next;
    }
    return kind;
}

/* Awards the score change of every collected-ready item, then marks it hit. */
void fn_1_DB30(void)
{
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M711MDLNODE14 *p;

    tmp = lbl_1_bss_378.next;
    tmp2 = tmp;
    p = (M711MDLNODE14 *)tmp2;
    end = &lbl_1_bss_378;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->active != 0 && p->hit == 0) {
            fn_1_7B88(p->player, lbl_1_rodata_7AC[p->kind]);
            fn_1_E1F8((TGT *)p);
        }
        next = p->node.next;
        p = (M711MDLNODE14 *)next;
    }
}

/* Item hit check for player idx at pos: an item that is not collected yet, near pos in depth and near the hit plane
 * in view space, is hit when its screen distance to pos is under its screen radius; the closest hit claims it. */
void fn_1_DBCC(Vec *pos, s32 idx)
{
    extern u8 lbl_1_bss_31C[0x30];
    extern u8 lbl_1_bss_34C[0xC];
    Vec rel;
    Vec view;
    Vec scr;
    Vec itemRel;
    Vec itemView;
    Vec base;
    Vec itemScr;
    Vec edgeScr;
    Vec edge;
    M711MDLNODE14 *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    f64 dx;
    f64 dy;
    f64 ex;
    f64 ey;
    f32 z;
    f32 radius;
    f32 dist;
    s32 hits;

    tmp = lbl_1_bss_378.next;
    tmp2 = tmp;
    p = (M711MDLNODE14 *)tmp2;
    end = &lbl_1_bss_378;
    hits = 0; // MATCH HACK
    PSVECSubtract(pos, (Vec *)lbl_1_bss_34C, &rel);
    PSMTXMultVec((f32 (*)[4])lbl_1_bss_31C, &rel, &view);
    Hu3D3Dto2D(pos, 1, &scr);
    while ((LNODE *)p != end) {
        LNODE *next;

        if (fabs(p->base.z - pos->z) < 1000.0 && !p->hit) {
            PSVECSubtract(&p->base, (Vec *)lbl_1_bss_34C, &itemRel);
            PSMTXMultVec((f32 (*)[4])lbl_1_bss_31C, &itemRel, &itemView);
            z = -itemView.z;
            if (fabs(1500.0f - z) < 300.0) {
                base = p->base;
                Hu3D3Dto2D(&base, 1, &itemScr);
                edge = base;
                edge.x = edge.x + (10.0f + itemSize[p->kind] / 2.0f);
                Hu3D3Dto2D(&edge, 1, &edgeScr);
                dx = itemScr.x - edgeScr.x;
                dy = itemScr.y - edgeScr.y;
                radius = sqrt(dx * dx + dy * dy);
                ex = scr.x - itemScr.x;
                ey = scr.y - itemScr.y;
                dist = sqrt(ex * ex + ey * ey);
                if (dist < radius) {
                    p->active = 1;
                    if (p->unk38 > dist) {
                        p->unk38 = dist;
                        p->player = idx;
                    }
                }
            }
        }
        next = p->node.next;
        p = (M711MDLNODE14 *)next;
    }
}

/* Collected state setup: hides the model and switches the callback. */
void fn_1_D674(void)
{
    fn_1_E5E0(&lbl_1_bss_378, (void (*)(M711SHOT2 *))fn_1_D6A4);
}

void fn_1_D6A4(register M711SHOT *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    fn_1_E540((DEB *)thisP);
}

void fn_1_E1F8(TGT *thisP)
{
    extern const f32 lbl_1_rodata_780;

    *((u8 *)thisP + 0x34) = 1;
    fn_1_20088((M711MODELREC *)((u8 *)thisP + 0x14), lbl_1_rodata_780);
    fn_1_1FD64((M711MODELREC *)((u8 *)thisP + 0x14), 0x40000);
    fn_1_1FD64((M711MODELREC *)((u8 *)thisP + 0x14), 0x40000002);
    fn_1_1FD64((M711MODELREC *)((u8 *)thisP + 0x14), 0x40000080);
    M711_SET_CB(thisP->cb, lbl_1_data_54C);
}

/* Item fade by view depth: fades in from 5000 to 4500, solid down to 1300, fades out from 1300 to 800 (layer 6). */
void fn_1_E2A0(M711MDLNODE14 *thisP)
{
    extern u8 lbl_1_bss_31C[0x30];
    extern u8 lbl_1_bss_34C[0xC];
    f32 lvl;
    f32 z;
    Vec d;
    Vec v;

    PSVECSubtract(&thisP->base, (Vec *)lbl_1_bss_34C, &d);
    PSMTXMultVec((f32 (*)[4])lbl_1_bss_31C, &d, &v);
    if (!thisP->hit) {
        lvl = 1.0f;
        z = -v.z;
        if (z > 1500.0f) {
            if (z < 5000.0f) {
                fn_1_200C0(&thisP->model, 4);
                fn_1_1FD64(&thisP->model, 1);
                lvl = 1.0 - (z - 4500.0) / 500.0;
            } else {
                lvl = -1.0f;
                fn_1_1FD2C(&thisP->model, 1);
            }
        } else if (z > 1300.0) {
            fn_1_200C0(&thisP->model, 5);
            fn_1_1FD64(&thisP->model, 1);
        } else {
            lvl = (z - 800.0) / 500.0;
            fn_1_200C0(&thisP->model, 6);
        }
        if (lvl >= 1.0f) {
            lvl = 1.0f;
            fn_1_200C0(&thisP->model, 5);
        } else if (lvl < 0.0f) {
            fn_1_1FD2C(&thisP->model, 1);
            lvl = 0.0f;
        }
        fn_1_20088(&thisP->model, lvl);
    }
}
/* Collected state: when the model's motion ends, switch to the release state. */
void fn_1_E490(TGT *thisP)
{
    s16 model = (s16)(s32)((M711MODELREC *)((u8 *)thisP + 0x14))->model; // MATCH HACK

    if (Hu3DMotionEndCheck(model)) {
        M711_SET_CB(thisP->cb, lbl_1_data_558);
    }
}

/* @@TODO fn_1_E510 */

extern u8 lbl_1_bss_31C[0x30];
/* Pushes the transform to the model. */
void fn_1_E540(DEB *thisP)
{
    fn_1_202AC((M711MODELREC *)((u8 *)thisP + 0x14), (f32 (*)[4])lbl_1_bss_31C);
    fn_1_1FE4C((M711MODELREC *)((u8 *)thisP + 0x14), (Vec *)((u8 *)thisP + 0x1c));
}

/* Release of the view base: clears the singleton. */
void fn_1_E510(void *thisP)
{
    fn_1_1FD2C((M711MODELREC *)((u8 *)thisP + 0x14), 1);
}

M711VIEW *fn_1_E584(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_E5E0(LNODE *list, void (*volatile func)(M711SHOT2 *))
{
    LNODE *end = list;
    LNODE *first = list->next;
    LNODE *it = first;

    fn_1_E640(it, end, (void (*volatile)(M711SHOT *))func);
}
#pragma dont_inline reset

void fn_1_E640(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M711SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_E6A0(void)
{
    LNODE *l = &lbl_1_bss_378;
    LNODE *l2;

    fn_1_1DF34((M711LNODE *)l);
    l2 = l;
    fn_1_12A24(l2, fn_1_E6F8, lbl_1_bss_36C);
}

#pragma dont_inline off
void *fn_1_E6F8(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

/* First camera whose bit is set in mask. */
#pragma dont_inline off
HU3D_CAMERA *fn_1_E750(u16 mask)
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
#pragma dont_inline reset

#pragma dont_inline off
M711SNDVIEW *fn_1_E7B4(u16 mask)
{
    s32 i;
    M711SNDVIEW *v;

    v = lbl_1_data_578;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_578;
}
#pragma dont_inline reset

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
#pragma dont_inline off
f32 fn_1_E818(Vec *pos, Vec *out, HU3D_CAMERA *cam, M711SNDVIEW *view)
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
#pragma dont_inline reset

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
#pragma dont_inline off
s32 fn_1_E96C(f32 dist)
{
    M711RANGE *r = &lbl_1_data_638;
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
#pragma dont_inline reset

/* Maps a -1..1 screen position to lo..hi, clamped. */
#pragma dont_inline off
s16 fn_1_EA60(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_EB50(s32 id)
{
    return HuAudFXPlay(id);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_EB78(s32 id)
{
    HuAudFXStop(id);
}
#pragma dont_inline reset

/* Sets the distance range table (data_710). */
#pragma dont_inline off
void fn_1_EBA0(s32 lo, s32 hi, f32 far, f32 near)
{
    M711RANGE *r = &lbl_1_data_638;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_EBCC(void *a)
{
    return a;
}
#pragma dont_inline reset

/* Sets the view entries of every camera bit in mask. */
#pragma dont_inline off
void fn_1_EBD0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M711SNDVIEW *v;
    s32 i;

    v = lbl_1_data_578;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}
#pragma dont_inline reset

/* View layouts by player count / split mode. */
#pragma dont_inline off
void fn_1_EC30(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_EBD0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_EBD0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_EBD0(1, 0x30, 0x40, 0.59999996f);
        fn_1_EBD0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_EBD0(5, 0x30, 0x40, 1.2f);
        fn_1_EBD0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_EBD0(1, 0x30, 0x38, 0.29999998f);
        fn_1_EBD0(2, 0x38, 0x40, 0.29999998f);
        fn_1_EBD0(4, 0x40, 0x48, 0.29999998f);
        fn_1_EBD0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}
#pragma dont_inline reset

/* Volume of a sound for a position seen by the cameras in mask. */
#pragma dont_inline off
s32 fn_1_F058(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_E750(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_E96C(PSVECMag(&d));
}
#pragma dont_inline reset

#pragma dont_inline off
s16 fn_1_F1DC(u16 mask, Vec *pos)
{
    M711SNDVIEW *view = fn_1_E7B4(mask);
    Vec out;

    M711_Proj(pos, &out, fn_1_E750(mask), view);
    return fn_1_EA60(&out.x, (s32 *)view);
}
#pragma dont_inline reset

/* Volume and pan of a sound at a position, written to *vol and *pan. */
#pragma dont_inline off
void fn_1_F474(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M711SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_E7B4(mask);
    dist = M711_Proj(pos, &out, fn_1_E750(mask), view);
    *vol = (s16)fn_1_E96C(dist);
    *pan = fn_1_EA60(&out.x, (s32 *)view);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_F854(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_F1DC(mask, pos));
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_FB14(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_F1DC(mask, pos), delay);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_FDDC {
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
extern "C" CameraSoundParam lbl_1_data_578[16];
extern "C" SoundVolumeCurve lbl_1_data_638;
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
    CameraSoundParam *param = lbl_1_data_578;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_578;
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
    SoundVolumeCurve *param = &lbl_1_data_638;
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
extern "C" void fn_1_FDDC(u16 mask, s32 id, const Vec *source)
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
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_101D4 {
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
extern "C" CameraSoundParam lbl_1_data_578[16];
extern "C" SoundVolumeCurve lbl_1_data_638;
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
    CameraSoundParam *param = lbl_1_data_578;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_578;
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
    SoundVolumeCurve *param = &lbl_1_data_638;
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
extern "C" void fn_1_101D4(u16 mask, s32 id, const Vec *source, u16 delay)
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
#pragma dont_inline reset

#pragma dont_inline off
s16 fn_1_105D4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_F1DC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_108A4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_F1DC(mask, pos));
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_10B64(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_E750(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_E96C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_10D04(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_E750(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_E96C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}
#pragma dont_inline reset

/* Pan and volume of a character voice at a position. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_10E9C {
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
extern "C" CameraSoundParam lbl_1_data_578[16];
extern "C" SoundVolumeCurve lbl_1_data_638;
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
    CameraSoundParam *param = lbl_1_data_578;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_578;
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
    SoundVolumeCurve *param = &lbl_1_data_638;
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
extern "C" void fn_1_10E9C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_112E8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_11320(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *m = (*(SPRCACHE * *)&lbl_1_bss_380);

    if (m == 0) {
        SPRCACHE *n = fn_1_12BF4(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;
            (*(SPRCACHE * *)&lbl_1_bss_380) = self;
            base = self;
            fn_1_120CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_113A0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_11C60(m, *q);
            }
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_11424(void)
{
    SPRCACHE *t = (*(SPRCACHE * *)&lbl_1_bss_380);
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11C60(m, *q);
                }
            }
        }
        if (m != 0) {
            (*(SPRCACHE * *)&lbl_1_bss_380) = NULL;
        }
        fn_1_12CF4(m);
    }
}
#pragma dont_inline reset

/* Returns the cached sprite for a data number, loading and locking it on first use. */
#pragma dont_inline off
ANIMDATA *fn_1_114C0(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = (*(SPRCACHE * *)&lbl_1_bss_380);
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_11B54(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_11A2C(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_11580(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = (*(SPRCACHE * *)&lbl_1_bss_380);

    if (m == 0) {
        u8 cmp[2];

        n = fn_1_12BF4(0x10);
        if (n != 0) {
            self = n;
            (*(SPRCACHE * *)&lbl_1_bss_380) = self;
            base = self;
            fn_1_120CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_11600(void)
{
    SPRCACHE *t = (*(SPRCACHE * *)&lbl_1_bss_380);
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11C60(m, *q);
                }
            }
        }
        if (m != 0) {
            (*(SPRCACHE * *)&lbl_1_bss_380) = NULL;
        }
        fn_1_12CF4(m);
    }
}
#pragma dont_inline reset

/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
void fn_1_1169C(s32 *ids, s32 count)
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
        a = (*(SPRCACHE * *)&lbl_1_bss_380);
        b = a;
        m = b;
        m2 = m;
        fn_1_11B54(&it.n, m2, &k);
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
            vp = &fn_1_11A2C(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
ANIMDATA *fn_1_1178C(s32 id)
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
        SPRCACHE *a = (*(SPRCACHE * *)&lbl_1_bss_380);
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_11B54(&it.n, m2, &k);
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
            ANIMDATA **vp = &fn_1_11A2C(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma dont_inline reset

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11868 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_11B54(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_11A2C(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_11B54(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_11A2C(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_380;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_380;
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
extern "C" void fn_1_11868(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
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

#pragma dont_inline off
SPRCACHE *fn_1_119B0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_11C60(m, *q);
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11A2C {
extern "C" __int_map::node *fn_1_1210C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_11A2C(__int_map *self, const s32 &key)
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
        return fn_1_1210C(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11B54 {
extern "C" __iterator fn_1_11B54(__int_map *self, const s32 &key)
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

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline on
void fn_1_11C60(SPRCACHE *m, SPRNODE *volatile n) /* MATCH HACK */
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1(a)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1(a)
    }
    (void)n; /* MATCH HACK */
    fn_1_12CF4(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_120C0(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_120C8(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_120CC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1210C {
extern "C" char lbl_1_data_663[];
extern "C" void fn_1_12274(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_648[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_663> __map_lbl_1_data_663;
extern "C" __map_lbl_1_data_663::node *fn_1_1210C(__map_lbl_1_data_663 *self, __map_lbl_1_data_663::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_648);
    }
    __map_lbl_1_data_663::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12274(added, self->root());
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_12274 {
extern "C" void fn_1_1277C(__node_base *p, __node_base *&root);
extern "C" void fn_1_126B4(__node_base *p, __node_base *&root);
extern "C" void fn_1_12274(__node_base *p, __node_base *root)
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
                    fn_1_1277C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_126B4(p->parent->parent, root);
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
                    fn_1_126B4(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1277C(p->parent->parent, root);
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

/* Right rotation: the left child moves up. */
#pragma dont_inline off
void fn_1_126B4(SPRNODE *x, SPRNODE **root)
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

/* Left rotation: the right child moves up. */
#pragma dont_inline off
void fn_1_1277C(SPRNODE *x, SPRNODE **root)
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

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_12844(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_380 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_128A0(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_128A4(void *a)
{
}
#pragma dont_inline reset

/* operator delete(allocator, ptr). */
#pragma dont_inline on
void fn_1_128A8(void *alloc, void *p, s32 n)
{
    fn_1_12CF4(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_128D0(void *alloc, void *p)
{
}
#pragma dont_inline reset

/* operator new: heap 0 for mode 0, otherwise heap 2. */
#pragma dont_inline on
void *fn_1_128D4(s32 size)
{
    void *p;

    switch (lbl_1_rodata_8B0) {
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

/* Creates the operator new heap (0x20000 bytes) on first use. */
#pragma dont_inline on
void fn_1_12958(void)
{
    if (lbl_1_bss_388 == 0) {
        s32 size = lbl_1_rodata_98;
        void *mem;

        switch (lbl_1_rodata_8B0) {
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
            lbl_1_bss_388 = fn_1_12E50(m2, size);
        }
    }
}
#pragma dont_inline reset

/* MSL __register_global_object. */
#pragma dont_inline on
void fn_1_12A24(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_390;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_390 = regmem;
}
#pragma dont_inline reset

/* Runs the global destructor chain (MSL __destroy_global_chain). */
#pragma dont_inline on
void fn_1_12A4C(void)
{
    void **chain;

    while ((chain = (void **)lbl_1_bss_390) != 0) {
        lbl_1_bss_390 = chain[0];
        ((void (*)(void *, s32))chain[1])(chain[2], -1);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma optimization_level 4
asm s32 fn_1_12AAC(M711DELEGATE *m)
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
#pragma dont_inline reset
#pragma optimization_level reset

#pragma dont_inline on
#pragma optimization_level 4
asm u8 fn_1_12ADC(M711DELEGATE *a, M711DELEGATE *b)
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
#pragma dont_inline on
/* Member call thunks. */
/* Member call thunks. */
#pragma dont_inline on
/* fn_1_1B834 <- m784DLL:fn_1_111F4 (100%) */
#pragma dont_inline on
/* Member call thunks. */
#pragma dont_inline on
/* Pointer-to-member call thunks (runtime). */
#pragma dont_inline on
/* Member call thunks. */
asm void fn_1_12B18(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_B44
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_B44:
    mtctr r12
    bctr
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline on
/* fn_1_1B868 <- m784DLL:fn_1_111F4 (100%) */
#pragma dont_inline on
#pragma dont_inline on
#pragma dont_inline on
asm void fn_1_12B4C(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_B78
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_B78:
    mtctr r12
    bctr
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* Calls the member function pointer {adj. */
/* fn_1_1B89C <- m783DLL:fn_1_14A18 (100%) */
/* Member call thunk. */
#pragma dont_inline on
#pragma dont_inline on
#pragma dont_inline on
asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_BA0
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_BA0:
    mtctr r12
    bctr
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_1B8C4 <- m784DLL:fn_1_11250 (100%) */
#pragma dont_inline on
#pragma dont_inline on
#pragma dont_inline on
asm void fn_1_12BA8(void)
{
    nofralloc
    lwz r0, 0x0(r12)
    lwz r11, 0x4(r12)
    lwz r12, 0x8(r12)
    add r4, r4, r0
    cmpwi r11, 0x0
    blt skip
    lwzx r12, r4, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

/* Binds a ptmf to an object adjustment. */
#pragma dont_inline on
M711DELEGATE *fn_1_12BD0(s32 adj, M711DELEGATE *src, M711DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_12BF4(u32 size)
{
    void *p;

    if (lbl_1_bss_388 == 0) {
        fn_1_12958();
    }
    p = fn_1_13040(lbl_1_bss_388, size);
    p != 0 ? (void)0 : __msl_assertion_failed("ptr != NULL", "new.cpp", 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_12C74(u32 size)
{
    void *p;

    if (lbl_1_bss_388 == 0) {
        fn_1_12958();
    }
    p = fn_1_13040(lbl_1_bss_388, size);
    p != 0 ? (void)0 : __msl_assertion_failed("ptr != NULL", "new.cpp", 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12CF4(void *ptr)
{
    lbl_1_bss_388 != 0 ? (void)0 : __msl_assertion_failed("g_memman != NULL", "new.cpp", 0x26);
    fn_1_12EA0(lbl_1_bss_388, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12D58(void *ptr)
{
    lbl_1_bss_388 != 0 ? (void)0 : __msl_assertion_failed("g_memman != NULL", "new.cpp", 0x26);
    fn_1_12EA0(lbl_1_bss_388, ptr);
}
#pragma dont_inline reset

/* Takes a block from the free list: splits it when the remainder can hold a header. */
#pragma dont_inline on
void *fn_1_12DBC(OPHEAP *h, HEAPBLK *blk, s32 size)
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
OPHEAP *fn_1_12E50(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_12FC8(h, (u8 *)h + 0xC, size);
    return h;
}
#pragma dont_inline reset

/* Frees a block and merges it with free neighbours. */
#pragma dont_inline on
void fn_1_12EA0(OPHEAP *h, void *p)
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
        fn_1_12F84(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_12F84(h, blk);
    }
}
#pragma dont_inline reset

/* Unlinks a block from the free list. */
#pragma dont_inline on
void fn_1_12F84(OPHEAP *h, HEAPBLK *blk)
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
void fn_1_12FC8(OPHEAP *h, void *base0, s32 size)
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
void *fn_1_13040(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_12DBC(h, fn_1_130A8(h, n), n);
}
#pragma dont_inline reset

/* First fit search of the free list. */
#pragma dont_inline on
HEAPBLK *fn_1_130A8(OPHEAP *h, s32 size)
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

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
#pragma dont_inline on
void fn_1_13100(M711LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_134E4(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_131C4(M711LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_134E4(look, &x, &y, &z);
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

/* Rolls the up vector around the view direction. */
#pragma dont_inline on
void fn_1_1341C(M711LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}
#pragma dont_inline reset

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
#pragma dont_inline on
void fn_1_13488(M711LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_134E4(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}
#pragma dont_inline reset

/* Camera basis (rows of the view matrix) into x, y, z. */
#pragma dont_inline on
void fn_1_134E4(M711LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Camera to world matrix. */
#pragma dont_inline on
void fn_1_1358C(M711LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset

/* Moves the camera by v given in view space. */
#pragma dont_inline on
void fn_1_135E0(M711LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_13648(look, &d);
}
#pragma dont_inline reset

/* Translates position and target by d. */
#pragma dont_inline on
void fn_1_13648(M711LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}
#pragma dont_inline reset

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
#pragma dont_inline on
void fn_1_1369C(void *p)
{
#define LK ((M711LOOK *)p)
    LK->up.x = 0.0f;
    LK->up.y = 1.0f;
    LK->up.z = 0.0f;
    LK->pos.x = 0.0f;
    LK->pos.y = 0.0f;
    LK->pos.z = 5000.0f;
    LK->target.x = 0.0f;
    LK->target.y = 0.0f;
    LK->target.z = 0.0f;
#undef LK
}
#pragma dont_inline reset

/* Moves the camera to pos, dragging the target along. */
#pragma dont_inline on
void fn_1_13730(M711LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}
#pragma dont_inline reset

/* Moves the camera to lerp(a, b, t), dragging the target along. */
#pragma dont_inline on
void fn_1_1379C(M711LOOK *look, Vec *a, Vec *b, f32 t)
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_13854(M711CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_13894(M711CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_138D4(M711LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}
#pragma dont_inline reset

/* Runs the camera solver over a list of targets; returns its result. */
#pragma dont_inline on
f32 fn_1_1390C(M711LOOK *look, void *b, M711VEC *list)
{
    M711SOLVE s;
    M711SOLVE *sp = &s;
    M711VEC *va = &sp->a;
    M711VEC *va2 = va;
    M711VEC *vb;
    M711VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_13D00(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_12CF4(d);
    }
    fn_1_15538(&s.a, 0);
    return res;
}
#pragma dont_inline reset

#pragma dont_inline on
M711SOLVE *fn_1_139D8(M711SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_12CF4(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_15538(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(s);
        }
    }
    return s;
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M711INTVEC *fn_1_13AA4(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_12CF4(d);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

M711INTVEC *fn_1_13B38(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_12CF4(d);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Single target version of fn_1_1390C. */
#pragma dont_inline on
f32 fn_1_13BC4(M711LOOK *look, void *b, void *target)
{
    M711SOLVE s;
    M711VEC list;
    M711VEC *lp = &list;
    M711VEC *lp2;
    M711SOLVE *sp;
    M711VEC *va;
    M711VEC *va2;
    M711VEC *vb;
    M711VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_14A98(lp2, 1, (s32 *)&target);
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
    fn_1_13D00(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_12CF4(d);
    }
    fn_1_15538(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_12CF4(d2);
    }
    return ret;
}
#pragma dont_inline reset

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
#pragma dont_inline on
void fn_1_13D00(M711SOLVE *s, M711LOOK *look, void *b, M711VEC *arr)
{
    if (fn_1_13D90(s, look, arr) > 0) {
        fn_1_13F58(s, b);
        fn_1_140F8(s);
        fn_1_143D0(s);
        fn_1_144A4(s, b);
        fn_1_147B4(s, look);
    }
}
#pragma dont_inline reset

/* Collects the sphere centers and radii into the solver and moves them into view space. */
#pragma dont_inline on
s32 fn_1_13D90(M711SOLVE *s, M711LOOK *look, M711VEC *arr)
{
    f32 r;
    M711SPHERE **volatile ptmp;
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
    M711SPHERE *sp;
    M711SPHERE ***pd;
    M711SPHERE **pp;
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
    fn_1_154DC(&s->a);
    s->b.count = 0;
    fn_1_152B8(&s->a, cnt);
    fn_1_14B90(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M711SPHERE ***)&arr->data;
        ptmp = (M711SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= 0.0f) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_14CC4(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M711INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
#pragma dont_inline reset

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13F58 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_998; /* one half */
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
extern "C" void fn_1_13F58(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_998);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_140F8 {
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
extern "C" void fn_1_140F8(CameraFitter *self)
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
#pragma dont_inline reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
#pragma dont_inline off
void fn_1_143D0(M711SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M711_Max2(s->sx, s->sy);
}
#pragma dont_inline reset

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
#pragma dont_inline off
void fn_1_144A4(M711SOLVE *s, void *b)
{
#define vp ((M711VPORT *)b)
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
        k = M711_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M711_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}
#pragma dont_inline reset

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
#pragma dont_inline on
void fn_1_147B4(M711SOLVE *s, M711LOOK *look)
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

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
#pragma dont_inline on
void fn_1_1487C(M711VPORT *v)
{
    v->w = 576.0f;
    v->h = 480.0f;
    v->mLeft = 16.0f;
    v->mRight = 16.0f;
    v->mTop = 40.0f;
    v->mBottom = 40.0f;
    v->fov = 0.7853982f;
    v->biasX = 0.5f;
    v->biasY = 0.5f;
}
#pragma dont_inline reset

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
#pragma dont_inline on
void fn_1_14910(M711VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, 57.29578f * v->fov, near, far, v->w / v->h);
}
#pragma dont_inline reset

/* Reads the camera fov into the layout, converted to radians. */
#pragma dont_inline on
void fn_1_14988(M711VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = 0.017453292f * v->fov;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_149E0(M711VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_15538(v, 0);
        }
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_14A40(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_15538(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14A98 {
extern "C" char lbl_1_data_6BD[];
extern "C" char lbl_1_data_6A8[];
extern "C" void fn_1_14A98(__vector<u32, lbl_1_data_6BD> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_6A8);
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
#pragma dont_inline reset

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14B90 {
extern "C" char lbl_1_data_6BD[];
extern "C" char lbl_1_data_6F4[];
extern "C" void fn_1_14B90(__vector<u32, lbl_1_data_6BD> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_6F4);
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
#pragma dont_inline reset

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14CC4 {
extern "C" char lbl_1_data_6BD[];
extern "C" char lbl_1_data_6D7[];
extern "C" void fn_1_14CC4(__vector<__vec3, lbl_1_data_6BD> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_6D7);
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
            __vector<__vec3, lbl_1_data_6BD> temporary(self->allocator_ref());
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
#pragma dont_inline reset

/* vector<Vec>::reserve(n). */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_152B8 {
extern "C" char lbl_1_data_6BD[];
extern "C" char lbl_1_data_6F4[];
extern "C" void fn_1_152B8(__vector<__vec3, lbl_1_data_6BD> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_6F4);
        }
        __vector<__vec3, lbl_1_data_6BD> temporary(self->allocator_ref());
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
#pragma dont_inline reset

/* vector<Vec>::clear (Vec has no destructor). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_154DC {
extern "C" void fn_1_154DC(__vector<__vec3> *self)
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
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15538 {
extern "C" __vector<__vec3> *fn_1_15538(__vector<__vec3> *self, s16 flags)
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
#pragma dont_inline reset

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
#pragma dont_inline on
void fn_1_155DC(M711LOOK *look, M711POSE *pose)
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

/* Pose of a look. */
#pragma dont_inline off
void fn_1_1567C(M711LOOK *look, M711POSE *pose)
{
    Mtx m;

    fn_1_1358C(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
#pragma dont_inline reset

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
#pragma dont_inline off
void fn_1_156E0(M711LOOK *out, M711POSE *a, M711POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, 1.0f - t);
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

/* Blends two looks. */
#pragma dont_inline off
void fn_1_157F0(M711LOOK *out, M711LOOK *a, M711LOOK *b, f32 t)
{
    M711POSE pa;
    M711POSE pb;

    fn_1_1567C(a, &pa);
    fn_1_1567C(b, &pb);
    M711_BlendLook(out, &pa, &pb, t);
}
#pragma dont_inline reset

#pragma dont_inline on
M711FOCUS *fn_1_15960(M711FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_15DC8((u8 *)p);
    p->w = 1.0f;
    return p;
}
#pragma dont_inline reset

/* Copy constructor. */
#pragma dont_inline on
M711FOCUS *fn_1_159D8(M711FOCUS *p, M711FOCUS *src)
{
    fn_1_15B4C(p, src);
    fn_1_15DC8((u8 *)p);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
M711FOCUS *fn_1_15A1C(M711FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_15DC8((u8 *)p);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
M711FOCUS *fn_1_15AB0(M711FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_15DC8((u8 *)p);
    p->w = 1.0f;
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15B4C(M711FOCUS *dst, M711FOCUS *src)
{
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
    dst->w = src->w;
    dst->val = src->val;
    dst->flagA = (u8)src->flagA;
    dst->flagB = (u8)src->flagB;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_15BB4(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_15BD8(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_15BF4(void *p, s16 del)
{
    if (p != 0) {
        fn_1_15DE8(p);
        if (del > 0) {
            fn_1_12CF4(p);
        }
    }
    return p;
}
#pragma dont_inline reset

/* Appends every active focus node with the given id to the list. */
#pragma dont_inline off
/* Collects every flagged focus node whose value equals id into the vector. */
#pragma dont_inline on
/* Appends every active focus node with the given id to the list. */
#pragma dont_inline off
/* fn_1_1E964 <- m783DLL:fn_1_171C8 (100%) */
/* Appends every flagged node of the list (bss_178) with the given value to a vector of node pointers. */
#pragma dont_inline off
/* Appends every active focus node with the given id to the list. */
#pragma dont_inline off
/* Appends every active focus node with the given id to the list. */
#pragma dont_inline off
/* Appends every flagged node of the list (bss_398) with the given value to a vector of node pointers. */
void fn_1_15C48(M711INTVEC *vec, s32 id)
{
    M711FOCUS *n;
    s32 **pd;
    s32 *end;

    n = (M711FOCUS *)lbl_1_bss_398;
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
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline off
/* Same as fn_1_15C48 for the nodes with flagB set. */
#pragma dont_inline on
#pragma dont_inline off
/* fn_1_1EA24 <- m781DLL:fn_1_140B8 (100%) */
/* Same as fn_1_13FF8 for the nodes with flagB set. */
#pragma dont_inline on
#pragma dont_inline off
#pragma dont_inline off
/* Same as fn_1_15C48 for the nodes with flagB set. */
void fn_1_15D08(M711INTVEC *vec, s32 id)
{
    M711FOCUS *n;
    s32 **pd;
    s32 *end;

    n = (M711FOCUS *)lbl_1_bss_398;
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
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_15DC8(u8 *p)
{
    *(void **)(p + 0x18) = lbl_1_bss_398;
    lbl_1_bss_398 = p;
}
#pragma dont_inline reset

/* Unlinks a node from the focus list. */
#pragma dont_inline on
void fn_1_15DE8(M711FOCUS *p)
{
    M711FOCUS **link = (M711FOCUS **)&lbl_1_bss_398;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15E24(M711FLAGS *p, u32 v)
{
    p->val = v;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15E34(M711FLAGS *p)
{
    p->flagA = 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15E48(M711FLAGS *p)
{
    p->flagA = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15E5C(M711FLAGS *p)
{
    p->flagB = 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15E70(M711FLAGS *p)
{
    p->flagB = 1;
}
#pragma dont_inline reset

/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
#pragma dont_inline on
M711CAMMOTION *fn_1_15E84(M711CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1B9A0((M711OBJ *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_750;
    thisP->vtbl = lbl_1_data_750 + 2;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_15FAC(thisP, bit);
    fn_1_1FD2C((M711MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
M711CAMMOTION *fn_1_15F1C(M711CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_750;
        thisP->vtbl = lbl_1_data_750 + 2;
        Hu3DMotionKill(thisP->motion);
        fn_1_1BA7C(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1FCE4((M711MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15FAC(M711CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1FCE4((M711MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_200C0((M711MODELREC *)thisP, 0);
    fn_1_20E88((M711MODELREC *)thisP, 1.0f, 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_16038(M711CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_160E8(thisP)) {
        m = (s16)(s32)((M711MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_16094(M711CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_160E8(thisP)) {
        m = (s16)(s32)((M711MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_160E8(M711CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}
#pragma dont_inline reset

/* Progress of the camera motion (time / length), 0 when there is none. */
#pragma dont_inline on
f32 fn_1_1611C(M711CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return 0.0f;
    }
    return fn_1_20D00((M711MODELREC *)thisP) / fn_1_20DEC((M711MODELREC *)thisP);
}
#pragma dont_inline reset

/* Releases the model once the motion is done. */
#pragma dont_inline on
void fn_1_16194(void *thisP)
{
    s32 model = (s16)((M711CAMMOTION *)thisP)->model;

    if (model != -1) {
        if (fn_1_21030((M711MODELREC *)thisP)) {
            fn_1_1FCE4((M711MODELREC *)thisP, -1);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
asm void fn_1_161F4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16194
}
#pragma dont_inline reset

#pragma dont_inline off
asm void fn_1_161FC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_15F1C
}
#pragma dont_inline reset

#pragma dont_inline on
M711MODELREC *fn_1_16204(M711MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1FCE4((M711MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1625C(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_16260(void *a)
{
    return a;
}
#pragma dont_inline reset

/* Look holder ctor: flags 0/0/1 and the default look. */
#pragma dont_inline on
void *fn_1_16264(void *p)
{
#define P ((M711LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_1369C(p);
    return p;
#undef P
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_162C8(void *a)
{
    return a;
}
#pragma dont_inline reset

/* Look copy. */
#pragma dont_inline on
void fn_1_162CC(M711LOOK *dst, M711LOOK *src)
{
    M711LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}
#pragma dont_inline reset

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
#pragma dont_inline on
M711EVHUB *fn_1_1632C(M711EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M711VEC vec;
    M711EVHUB *self = p;
    M711VEC *v1;
    M711VEC *v2;

    fn_1_18448(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1B3B8((M711PQ *)&p->queue, &t2, (M711PQ *)&vec);
    fn_1_1A934(&vec, 0);
    lbl_1_bss_3A0 = p;
    p->frame = 0;
    p->time = 0.0f;
    return p;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_163E4(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1A934(p, 0);
            }
        }
        if (del > 0) {
            fn_1_12CF4(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1644C(M711VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1A934(v, 0);
        }
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_164AC(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1A934(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_16504(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_17B14((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

/* World/event class dtor. */
#pragma dont_inline on
u8 *fn_1_16588(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_3A0 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1A934((M711VEC *)(p + 0x10), 0);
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

                    fn_1_17B14((struct M711EvMap_s *)p, (struct M711EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(p);
        }
    }
    return p;
}
#pragma dont_inline reset

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16654 {
extern "C" void fn_1_18488(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_18B28(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_18A24(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_188E8(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_18B28(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_18A24(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_18488(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_188E8(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1A584(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_17950(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_182F4(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_17950(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_182F4(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_16654(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1A584(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* map<s32, set>::value_type dtor (two identical copies). */
#pragma dont_inline on
EVPAIR *fn_1_16800(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_18488(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(p);
        }
    }
    return p;
}
#pragma dont_inline reset

/* map<s32, set>::value_type dtor (two identical copies). */
#pragma dont_inline on
EVPAIR *fn_1_16894(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_18488(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(p);
        }
    }
    return p;
}
#pragma dont_inline reset

/* Remove a listener functor from every key's set. */
#pragma dont_inline on
void fn_1_16928(EVMAP *m, M711FUNCTOR *f)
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

        fn_1_178B4(s, &f);
        fn_1_17A5C(&it);
    }
}
#pragma dont_inline reset

/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
#pragma dont_inline on
void *fn_1_169B8(void *self)
{
    M711EVHUB *hub;

    lbl_1_bss_3A4 = self;
    hub = fn_1_12BF4(sizeof(M711EVHUB));
    if (hub != 0) {
        M711EVHUB *h = hub;
        M711VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M711EVHUB *h3;
        M711EVHUB *h2;
        M711VEC *v;
        M711VEC *v2;

        h2 = h;
        fn_1_18448((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1B3B8((M711PQ *)&h->queue, &t2, (M711PQ *)&vec);
        fn_1_1A934(&vec, 0);
        lbl_1_bss_3A0 = h;
        h->frame = 0;
        h->time = 0.0f;
        h3 = h;
        hub = h3;
    }
    return self;
}
#pragma dont_inline reset

/* Hub holder dtor. */
#pragma dont_inline on
void *fn_1_16A8C(void *self, s16 del)
{
    if (self != 0) {
        M711EVHUB *tmp = lbl_1_bss_3A0;
        M711EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_3A0 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1A934(&hub->queue, 0);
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

                        fn_1_17B14((struct M711EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_12CF4(hub);
        }
        if (self != 0) {
            lbl_1_bss_3A4 = NULL;
        }
        if (del > 0) {
            fn_1_12CF4(self);
        }
    }
    return self;
}
#pragma dont_inline reset

/* Per-frame: advance the hub clock and fire every queued event that is due. */
#pragma dont_inline on
void EngineUpdateA(void)
{
    M711EVHUB *tmp = lbl_1_bss_3A0;
    M711EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M711VEC *q;

        t = fn_1_1A714((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M711QENT *e1 = (M711QENT *)*dp;
            M711QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_16C60(hub, (M711EVMSG *)e);
            fn_1_1B2A0(q);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16C60 {
extern "C" void fn_1_17A5C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16E28(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_770[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17A5C(cursor.position);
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
extern "C" __iterator fn_1_17950(__channel_map *self, const s32 &key);
extern "C" void fn_1_16C60(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17950(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16E28), packet));
            return;
        }
    }
    printf(lbl_1_data_770, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma cplusplus on
/* C++ view of M711FUNCTOR: an event receiver whose second virtual takes the packet. */
class M711FunctorV {
public:
    virtual ~M711FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};

/* Calls the functor's vfunc 3. */
#pragma dont_inline on
extern "C" s32 fn_1_16E28(M711FUNCTOR *f, void *arg)
{
    ((M711FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16E68 {
extern "C" void fn_1_17A5C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16E28(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_770[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1B324(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_3A0;
extern "C" const f32 lbl_1_rodata_A88;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17A5C(cursor.position);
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
extern "C" __iterator fn_1_17950(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17950(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16E28), packet));
            return;
        }
    }
    printf(lbl_1_data_770, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_3A0; }
extern "C" void fn_1_16E68(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_A88) {
            fn_1_1B324(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_170E4(void *p)
{
    *(void **)p = &lbl_1_data_7B8;
    *(void **)p = &lbl_1_data_7A8;
}
#pragma dont_inline reset

/* Listener base dtor: unregister from every key. */
#pragma dont_inline on
void *fn_1_17100(void *p, s16 del)
{
#define self ((M711FUNCTOR *)p)
    M711EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M711EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {
        self->vtbl = &lbl_1_data_7A8;
        tmp = lbl_1_bss_3A0;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M711FUNCTOR *fp;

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
                fn_1_178B4(s, &fp);
                fn_1_17A5C(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_7B8;
        }
        if (del > 0) {
            fn_1_12CF4(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline reset

/* Register functor f for event key on the hub. */
#pragma dont_inline on
void fn_1_171EC(void *f, s32 key)
{
    M711EVHUB *hub;
    M711EVHUB *tmp;

    tmp = lbl_1_bss_3A0;
    hub = tmp;

    fn_1_16654(&hub->map, key, f);
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17240 {
extern "C" void fn_1_17A5C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16E28(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_770[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1B324(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_3A0;
extern "C" const f32 lbl_1_rodata_A88;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17A5C(cursor.position);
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
extern "C" __iterator fn_1_17950(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17950(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16E28), packet));
            return;
        }
    }
    printf(lbl_1_data_770, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_3A0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_A88) {
            fn_1_1B324(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_17240(s32 channel, u32 value, void *context, f32 delay)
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
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_17A5C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16E28(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_770[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1B324(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_3A0;
extern "C" const f32 lbl_1_rodata_A88;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17A5C(cursor.position);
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
extern "C" __iterator fn_1_17950(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17950(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16E28), packet));
            return;
        }
    }
    printf(lbl_1_data_770, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_3A0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_A88) {
            fn_1_1B324(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_177BC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17B14((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_17838(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_18488((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

/* Remove a functor from a listener set; true if it was there. */
#pragma dont_inline on
u8 fn_1_178B4(FNSET *s, M711FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_18B68(&tmp, s, key);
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

        fn_1_19668(s, px);
    }
    return 1;
}
#pragma dont_inline reset

/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17950 {
extern "C" __iterator fn_1_17950(__int_map *self, const s32 &key)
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

/* Tree iterator ++ (works for both node types). */
#pragma dont_inline on
void fn_1_17A5C(void *itp)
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
        u32 *pe;
        FNNODE *g;

        goto test;
    body: {
            FNNODE *a;
            FNNODE *b;

            pp = &(*IT)->parent;
            a = (FNNODE *)(*pp & ~1);
            b = a;
            *IT = b;
        }
    test: {
            FNNODE *v;

            pq = &(*IT)->parent;
            v = (FNNODE *)(*pq & ~1);
            g = v;
        }
        if (*IT != g->left) {
            goto body;
        }
        {
            FNNODE *e;
            FNNODE *f;

            pe = &(*IT)->parent;
            e = (FNNODE *)(*pe & ~1);
            f = e;
            *IT = f;
        }
    }
}
#pragma dont_inline reset

/* MATCH HACK */
#define FNP_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        FN_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        FN_ERASE3(C1) \
    } \
    fn_1_182E4(s); \
    (void)(b); \
    fn_1_182DC(s); \
    fn_1_12CF4(b);
#define FNP_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FNP_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FNP_ERASE2(B1, C2, C3) \
    } \
    fn_1_1A730(s); \
    (void)(a); \
    fn_1_1A72C(&s->root); \
    fn_1_12CF4(a);
#define EVP_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_182F0(m); \
    fn_1_16800(&(b)->pair, -1); \
    fn_1_182E8(m); \
    fn_1_12CF4(b);
#define EVP_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EVP_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EVP_ERASE2(B1, C2, C3) \
    } \
    fn_1_1A73C(m); \
    if (&(a)->pair != 0) { \
        fn_1_1A5DC(&(a)->pair.set, -1); \
    } \
    fn_1_1A738(&m->root); \
    fn_1_12CF4(a);

#pragma dont_inline on
void fn_1_17B14(EVMAP *m, EVNODE *n)
{
    EVNODE *volatile rc0; /* MATCH HACK */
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
        EVP_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EVP_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
#define s (&n->pair.set)
                t14 = &s->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1A734(&s->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FNP_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
#undef s
            }
        }
    }
    fn_1_12CF4(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_182DC(void *p)
{
    return (u8 *)p + 4;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_182E4(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_182E8(void *p)
{
    return (u8 *)p + 4;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_182F0(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_182F4 {
extern "C" const bool lbl_1_data_7CA;
extern "C" const bool lbl_1_data_7CB;
extern "C" __int_map::node *fn_1_18C50(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_182F4(__int_map *self, const __int_pair &value)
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
        p = fn_1_18C50(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_7CA);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_7CB);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18448(void *pv, u8 *a, u8 *b)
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18488(FNSET *s, FNNODE *volatile n) /* MATCH HACK */
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        FN_ERASE1(a)
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        FN_ERASE1(a)
    }
    (void)n; /* MATCH HACK */
    fn_1_12CF4(n);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_188E8 {
extern "C" const bool lbl_1_data_7C8;
extern "C" const bool lbl_1_data_7C9;
extern "C" __ptr_set::node *fn_1_18D90(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_188E8(__ptr_set *self, const u32 &value)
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
        p = fn_1_18D90(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_7C8);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_7C9);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18A24 {
extern "C" __ptr_set::node *fn_1_18EDC(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_18A24(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_18EDC(self, other.root());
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
void fn_1_18B28(FNSET *s, u8 *a, u8 *b)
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
#pragma cplusplus on
namespace std {
namespace __fn_1_18B68 {
extern "C" __iterator fn_1_18B68(__ptr_set *self, const u32 &key)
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
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18C50 {
extern "C" char lbl_1_data_7E1[];
extern "C" void fn_1_12274(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_7FB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1A7C0(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_7E1> __map_lbl_1_data_7E1;
extern "C" __map_lbl_1_data_7E1::node *fn_1_18C50(__map_lbl_1_data_7E1 *self, __map_lbl_1_data_7E1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_7FB);
    }
    __map_lbl_1_data_7E1::node *added = self->node_alloc().allocate(1);
    fn_1_1A7C0(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12274(added, self->root());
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

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18D90 {
extern "C" char lbl_1_data_7E1[];
extern "C" void fn_1_12274(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_7FB[];
typedef __tree<u32, less<u32>, lbl_1_data_7E1> __set_lbl_1_data_7E1;
extern "C" __set_lbl_1_data_7E1::node *fn_1_18D90(__set_lbl_1_data_7E1 *self, __set_lbl_1_data_7E1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_7FB);
    }
    __set_lbl_1_data_7E1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12274(added, self->root());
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
FNNODE *fn_1_18EDC(FNSET *dst, FNNODE *src)
{
    /* MATCH HACK */
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M711FUNCTOR **volatile vb0;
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
    M711FUNCTOR **volatile v80;
    M711FUNCTOR **volatile v7c;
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
    M711FUNCTOR **volatile v50;
    M711FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M711FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M711FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M711FUNCTOR **volatile v10;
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
    vbc = fn_1_12BF4(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_12BF4(0x10);
        if (v9c == 0) {
            fn_1_1B964("Memory allocation failure");
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1A8D0(fn_1_182DC(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_18EDC(dst, ls1->left);
                fn_1_19654(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_18EDC(dst, ls1->right);
                fn_1_19654(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1A89C(fn_1_182E4(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_195F8(c3a, fn_1_19624(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1A8D0(fn_1_182DC(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_18EDC(dst, ls2->left);
                fn_1_19654(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_18EDC(dst, ls2->right);
                fn_1_19654(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1A89C(fn_1_182E4(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_195F8(c3b, fn_1_19624(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_182E4(dst);
        if ((v80 = fn_1_1B95C(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M711FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_19624(s2a);
        v2c = v78 = p2a;
        fn_1_195CC(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_12BF4(0x10);
        if (v6c == 0) {
            fn_1_1B964("Memory allocation failure");
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1A8D0(fn_1_182DC(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_18EDC(dst, ls3->left);
                fn_1_19654(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_18EDC(dst, ls3->right);
                fn_1_19654(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1A89C(fn_1_182E4(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_195F8(c3c, fn_1_19624(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1A8D0(fn_1_182DC(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_18EDC(dst, ls4->left);
                fn_1_19654(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_18EDC(dst, ls4->right);
                fn_1_19654(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1A89C(fn_1_182E4(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_195F8(c3d, fn_1_19624(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_182E4(dst);
        if ((v50 = fn_1_1B95C(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M711FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_19624(s2b);
        v14 = v48 = p2b;
        fn_1_195CC(&v48->parent, v0a != 0);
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
void fn_1_195CC(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_195F8(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_19624(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19654(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19668 {
extern "C" void fn_1_197A4(__node_base *removed, __node_base *root);
extern "C" void fn_1_19668(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_197A4(victim, self->root());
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

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_197A4 {
extern "C" void fn_1_197A4(__node_base *removed, __node_base *root)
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
#pragma dont_inline reset

#pragma dont_inline on
EVPAIR *fn_1_1A584(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_18A24(dst, set);
    return self;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1A5DC(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_18488(S, *q);
            }
        }
        if (del > 0) {
            fn_1_12CF4(S);
        }
    }
    return S;
#undef S
}
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_1A660(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3A4 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Functor base dtor: restores the base vtable. */
#pragma dont_inline on
void *fn_1_1A6BC(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_7B8;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_1A714(f32 x)
{
    return 0.016666666666666666 * x;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A72C(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A730(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1A734(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A738(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A73C(void *p)
{
}
#pragma dont_inline reset

/* operator delete(allocator, ptr). */
#pragma dont_inline on
void fn_1_1A740(void *alloc, void *p, s32 n)
{
    fn_1_12CF4(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A768(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A76C(void *alloc, void *p, s32 n)
{
    fn_1_12CF4(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A794(void *alloc, void *elem)
{
    fn_1_16800(elem, -1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A7C0(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1A814(p, srcv);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
EVPAIR *fn_1_1A814(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1A860(&dst->set, &src->set);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
FNSET *fn_1_1A860(FNSET *dst, FNSET *src)
{
    fn_1_18A24(dst, src);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A89C(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1A8D0(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_12BF4(n << 4);

    if (p == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline reset

/* vector<M711QENT> dtor shape: clear, free the buffer, free the object. */
#pragma dont_inline on
M711VEC *fn_1_1A934(M711VEC *v, s16 del)
{
    if (v != 0) {
        void **p;
        void **q;
        void *d;

        fn_1_1A9C0(v);
        p = &v->data;
        if (*p != 0) {
            q = &v->data;
            d = *q;
            fn_1_12CF4(d);
        }
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A9C0 {
extern "C" void fn_1_1A9C0(__vector<__words<4> > *self)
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
#pragma dont_inline reset

/* vector<M711QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1AA1C {
extern "C" char lbl_1_data_7CC[];
extern "C" char lbl_1_data_7E1[];
extern "C" void fn_1_1AA1C(__vector<EventEntry, lbl_1_data_7E1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_7CC);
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

/* vector<M711QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1AB9C {
extern "C" char lbl_1_data_7E1[];
extern "C" char lbl_1_data_816[];
extern "C" void fn_1_1AB9C(__vector<EventEntry, lbl_1_data_7E1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_816);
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
            __vector<EventEntry, lbl_1_data_7E1> temporary(self->allocator_ref());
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
#pragma dont_inline reset

/* pop: pop_heap then drop the last element. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B2A0 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1B5C4(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1B2A0(__queue *self)
{
    fn_1_1B5C4(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* push: append at the end, then push_heap. */
#pragma dont_inline on
void fn_1_1B324(M711PQ *qv, M711QENT *ent)
{
    M711QENT **pd = &qv->data;
    M711QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    M711QENT **pd2;
    M711QENT *last;
    M711QENT **pd3;
    M711QENT *first;

    fn_1_1AB9C((M711VEC *)qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_1B49C(first, last, pc);
}
#pragma dont_inline reset

/* priority_queue ctor from a vector: copy the elements, then make_heap. */
#pragma dont_inline on
void *fn_1_1B3B8(M711PQ *v, u8 *volatile cmp, M711PQ *src) /* MATCH HACK */
{
    M711QENT **pd1;
    M711QENT **pd2;
    M711QENT **pd3;
    M711QENT **pd4;
    M711PQ *self = v;
    M711PQ *self2 = self;
    M711PQ *srcv = src;
    M711PQ *volatile src2 = srcv;
    u8 *pc1;
    M711QENT *last;
    M711QENT *first;
    u8 *pc2;
    M711QENT *mlast;
    M711QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1; /* the by-value empty allocator tag copy (uninitialized in the original too) */
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1AA1C((M711VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1B6E8(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline reset

/* push_heap. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B49C {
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
extern "C" void fn_1_1B49C(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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
#pragma dont_inline reset

/* pop_heap. */
#pragma dont_inline off
void fn_1_1B5C4(M711QENT *first, M711QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M711QENT t2;
    M711QENT t1;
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
            fn_1_1B870(first, n, 0, &t2, pc);
        }
    }
}
#pragma dont_inline reset

/* make_heap. */
#pragma dont_inline off
/* Sift-down call with the comparator copy. */
static inline void M711HeapAdjust(M711QENT *first, s32 len, s32 hole, M711QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1B870(first, len, hole, val, pc);
}

void fn_1_1B6E8(M711QENT *first, M711QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M711QENT *pp;
    M711QENT *cr;
    M711QENT *cl;
    s32 ci;
    s32 child;
    M711QENT *cp;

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
                M711QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M711HeapAdjust(first, n, child, &tmp, *cmp);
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
#pragma dont_inline reset

/* adjust_heap (sift down), the comparator is unused. */
#pragma dont_inline off
void fn_1_1B870(M711QENT *first, s32 len, s32 hole, M711QENT *val, u8 *cmp)
{
    M711QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M711QENT *cp;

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
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1B95C(s32 size, void *p)
{
    return p;
}
#pragma dont_inline reset

/* Print the message and abort (allocation failure). */
#pragma dont_inline on
void fn_1_1B964(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}
#pragma dont_inline reset

/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
#pragma dont_inline on
void *fn_1_1B9A0(M711OBJ *thisP, s32 type)
{
    M711OBJ *base = thisP;
    M711REG *tmp;
    M711REG *reg;

    fn_1_1DF34((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_838;
    thisP->type = type;
    tmp = (*(M711REG * *)&lbl_1_bss_28);
    reg = tmp;
    fn_1_1BE24(reg, thisP);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1BA24(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

/* Base object dtor: reset the vtable, unlink from the type list. */
#pragma dont_inline on
void *fn_1_1BA7C(void *obj, s16 del)
{
    if (obj != 0) {
        ((M711OBJ *)obj)->vtbl = (void **)lbl_1_data_838;
        if (obj != 0) {
            fn_1_1DF40((LNODE *)obj, 0);
        }
        if (del > 0) {
            fn_1_12CF4(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

/* Registry ctor: becomes the singleton, builds the three maps. */
#pragma dont_inline on
M711REG *fn_1_1BAE8(M711REG *thisP)
{
    M711REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    (*(M711REG **)&lbl_1_bss_28) = thisP;
    self = thisP;
    fn_1_1D2DC(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1D8DC(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1D8DC(post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_1BB74(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D31C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BBF8 {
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
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_17A5C(const __node_base *&position);
extern "C" void fn_1_1DF40(Node *self, s16 mode);
extern "C" void fn_1_1D31C(__hook_map *self, void *node);
extern "C" void fn_1_1CD1C(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1BBF8(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_17A5C(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1DF40(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1D31C(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1D31C(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1CD1C(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_28 = 0;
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

/* Add an object to the list of its type; creates the list (and map entry) the first time. */
#pragma dont_inline on
typedef struct M711RegIter_s {
    REGNODE *n;
} REGITER;
void fn_1_1BE24(M711REG *reg, M711OBJ *obj)
{
    REGINS ins;
    REGPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    REGNODE *volatile end; /* MATCH HACK */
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
    fn_1_1C898(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_12BF4(8);
        if (head != 0) {
            h2 = head;
            fn_1_1DF34(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1D188(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1DFF8((LNODE *)obj, lst);
}
#pragma dont_inline reset

/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
/* C++ view of M711OBJ: update() is its second virtual. */
class M711ObjV {
public:
    void *link[2];
    virtual ~M711ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline on
#pragma cplusplus on
extern "C" void fn_1_1BF0C(void *obj)
{
    ((M711ObjV *)obj)->update();
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BF40 {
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
extern "C" __iterator fn_1_1CC10(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C9A4(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1CC10(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C9A4(this, key).second; }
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
extern "C" s32 fn_1_1C4F8(s32 category);
extern "C" void fn_1_1BF0C(GameObject *object);
extern "C" void fn_1_1DD84(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1BF40(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1C4F8(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1DD84(entry.second, fn_1_1BF0C);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* Per-frame engine tick: runs fn_1_1BF40 for every type. */
#pragma dont_inline on
#pragma cplusplus on
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M711BOUND ret;
    M711BOUND bc;
    M711BOUND b;
    M711PTMF m3;
    M711PTMF m1;
    M711PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M711REG *volatile t1;
    M711REG *volatile t2;
    M711PTMF *volatile pm3;
    M711BOUND *volatile pb1;
    M711BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M711REG *reg;
    M711BOUND *rb1;
    M711BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M711REG *rg2;
    M711REG *rg3;
    REGPAIR *kr;
    M711REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = (M711REG *)lbl_1_bss_28;
    t2 = t1;
    reg = t2;
    m1 = *(M711PTMF *)&lbl_1_data_848;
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
        (((M711PtmfObj *)o)->*(*(M711PTMFN *)&bc.mfn))(kr);
        fn_1_17A5C(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C25C {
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
extern "C" __iterator fn_1_1CC10(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C9A4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1CACC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D788(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D788(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1CC10(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C9A4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1C25C(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1CACC(&manager->preUpdate, category);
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
#pragma dont_inline reset

/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C364 {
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
extern "C" __iterator fn_1_1CC10(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C9A4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1CACC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D788(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D788(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1CC10(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C9A4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1C364(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1CACC(&manager->postUpdate, category);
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
#pragma dont_inline reset

/* The list head of a type, or NULL. */
#pragma dont_inline on
LNODE *fn_1_1C46C(s32 key)
{
    M711REG *reg;
    REGPAIR *pr;
    REGNODE *e1;
    M711REG *a;
    M711REG *b;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *tmp;
    REGNODE *volatile end;

    a = (M711REG *)lbl_1_bss_28;
    b = a;
    reg = b;
    fn_1_1C898(&tmp, &reg->types, &key);
    it = tmp;
    e0 = (REGNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pr = &it->pair;
    return (LNODE *)pr->val;
}
#pragma dont_inline reset

/* Number of live objects of a type. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C4F8 {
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
extern "C" __iterator fn_1_1C898(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C898(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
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
extern "C" s32 fn_1_1C4F8(s32 category)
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
#pragma dont_inline reset

/* Collects the objects of a type into out (a vector of pointers). */
#pragma dont_inline on
void fn_1_1C5EC(s32 key, M711INTVEC *out)
{
    struct { LNODE *n; } cur;
    REGNODE *volatile end; /* MATCH HACK */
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
    M711REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M711REG *reg;
    M711REG *r23;
    REGNODE *e2;
    M711REG *tmp;
    M711REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = (*(M711REG * *)&lbl_1_bss_28);
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1C898(&found, &reg->types, &keyc);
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

#pragma dont_inline off
SPRCACHE *fn_1_1C71C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D31C(m, *q);
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_1C798(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1CD1C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_1C81C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1CD1C(m, *q);
        }
        if (del > 0) {
            fn_1_12CF4(m);
        }
    }
    return m;
}
#pragma dont_inline reset

/* Map lookup: *out = the node with the key, or end() (&m->root). Same as the sprite cache find. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C898 {
extern "C" __iterator fn_1_1C898(__int_map *self, const s32 &key)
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

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C9A4 {
extern "C" __int_map::node *fn_1_1DA84(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1C9A4(__int_map *self, const s32 &key)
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
        return fn_1_1DA84(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* map::erase(key): returns 1 if the key was present. */
#pragma dont_inline off
u8 fn_1_1CACC(REGMAP *m, s32 *key)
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
    u8 *volatile c; /* MATCH HACK */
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
    fn_1_1DBEC(m, &pit->n);
    return 1;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CC10 {
extern "C" __iterator fn_1_1CC10(__int_map *self, const s32 &key)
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

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline on
void fn_1_1CD1C(SPRCACHE *m, SPRNODE *volatile n) /* MATCH HACK */
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1_T(a, fn_1_1CD1C, fn_1_1D184, fn_1_1D17C, fn_1_1DF04, fn_1_1DEDC, fn_1_1DED0, fn_1_1DECC)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1_T(a, fn_1_1CD1C, fn_1_1D184, fn_1_1D17C, fn_1_1DF04, fn_1_1DEDC, fn_1_1DED0, fn_1_1DECC)
    }
    (void)n; /* MATCH HACK */
    fn_1_12CF4(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1D17C(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1D184(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D188 {
extern "C" const bool lbl_1_data_856;
extern "C" const bool lbl_1_data_857;
extern "C" __int_map::node *fn_1_1D91C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1D188(__int_map *self, const __int_pair &value)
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
        p = fn_1_1D91C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_856);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_857);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1D2DC(REGMAP *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline reset

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline on
void fn_1_1D31C(SPRCACHE *m, SPRNODE *volatile n) /* MATCH HACK */
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        SPR_ERASE1_T(a, fn_1_1D31C, fn_1_1D784, fn_1_1D77C, fn_1_1DF30, fn_1_1DF08, fn_1_1DED8, fn_1_1DED4)
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        SPR_ERASE1_T(a, fn_1_1D31C, fn_1_1D784, fn_1_1D77C, fn_1_1DF30, fn_1_1DF08, fn_1_1DED8, fn_1_1DED4)
    }
    (void)n; /* MATCH HACK */
    fn_1_12CF4(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1D77C(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1D784(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D788 {
extern "C" const bool lbl_1_data_854;
extern "C" const bool lbl_1_data_855;
extern "C" __int_map::node *fn_1_1DA84(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1D788(__int_map *self, const __int_pair &value)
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
        p = fn_1_1DA84(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_854);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_855);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_1D8DC(REGMAP *m, u8 *a, u8 *b)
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

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D91C {
extern "C" char lbl_1_data_875[];
extern "C" void fn_1_12274(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_88F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_875> __map_lbl_1_data_875;
extern "C" __map_lbl_1_data_875::node *fn_1_1D91C(__map_lbl_1_data_875 *self, __map_lbl_1_data_875::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_88F);
    }
    __map_lbl_1_data_875::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12274(added, self->root());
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

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DA84 {
extern "C" char lbl_1_data_875[];
extern "C" void fn_1_12274(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_88F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_875> __map_lbl_1_data_875;
extern "C" __map_lbl_1_data_875::node *fn_1_1DA84(__map_lbl_1_data_875 *self, __map_lbl_1_data_875::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_88F);
    }
    __map_lbl_1_data_875::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12274(added, self->root());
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

/* Erases the node at *it (advances *it to the successor when it is the begin node). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1DBEC {
extern "C" void fn_1_197A4(__node_base *removed, __node_base *root);
extern "C" void fn_1_1DBEC(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_197A4(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_1DD28(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_1DD84(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1DF34(t);
        fn_1_1E028(list, &tmp);
        goto check;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_1DFA4(n);
        fn_1_1DFF8(n, list);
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
        fn_1_1DF40(&tmp, 0);
    }
}

#pragma dont_inline off
void *fn_1_1DE74(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1DECC(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1DED0(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1DED4(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1DED8(void *a)
{
}
#pragma dont_inline reset

/* operator delete(allocator, ptr). */
#pragma dont_inline on
void fn_1_1DEDC(void *alloc, void *p, s32 n)
{
    fn_1_12CF4(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1DF04(void *alloc, void *p)
{
}
#pragma dont_inline reset

/* operator delete(allocator, ptr). */
#pragma dont_inline on
void fn_1_1DF08(void *alloc, void *p, s32 n)
{
    fn_1_12CF4(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1DF30(void *alloc, void *p)
{
}
#pragma dont_inline reset

void fn_1_1DF34(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
void *fn_1_1DF40(void *thisP, s16 del)
{
    if (thisP != 0) {
        ((LNODE *)thisP)->next->prev = ((LNODE *)thisP)->prev;
        ((LNODE *)thisP)->prev->next = ((LNODE *)thisP)->next;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Unlink and self-link. */
void fn_1_1DFA4(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1DFC8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1DFF8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_1E028(LNODE *thisP, LNODE *other)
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
void fn_1_1E0B0(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1E168(cmp, (LSN *)thisP->next);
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

LSN *fn_1_1E168(LSNCMP cmp, LSN *head)
{
    LSN *a;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) { // MATCH HACK
        return head;
    }
    a = head;
    second = fn_1_1E810(a);
    a = fn_1_1E168(cmp, a);
    second = fn_1_1E168(cmp, second);
    return fn_1_1E864(cmp, a, second);
}

/* Splits the chain in half: returns the second half and terminates the first. */
#pragma dont_inline on
LSN *fn_1_1E810(LSN *a)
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

#pragma dont_inline on
LSN *fn_1_1E864(LSNCMP cmp, LSN *a, LSN *b)
{
    LSN head;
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

/* fn_1_1F794 <- m741DLL:fn_1_1DFD0 (99%) */
/* Tells every listener object which camera bit is active and calls its vtable +0xC with it. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E910 {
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
extern "C" RequestList lbl_1_bss_3B4;
extern "C" u32 lbl_1_bss_3BC;
extern "C" void fn_1_1E910(s32 request)
{
    RequestObject *object = lbl_1_bss_3B4.front();
    Node *end = lbl_1_bss_3B4.end_node();
    lbl_1_bss_3BC = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* True when no listener object still has the current phase bit set (every object finished the phase). */
u8 fn_1_1E9A8(void)
{
    M711LST *it;
    M711LST *end;
    s32 bit;
    LNODE_741 *tmp;
    LNODE_741 *tmp2;

    tmp = (LNODE_741 *)lbl_1_bss_3B4[0];
    tmp2 = tmp;
    it = (M711LST *)tmp2;
    end = (M711LST *)lbl_1_bss_3B4;

    while (it != end) {
        M711LST *next;

        bit = lbl_1_bss_3BC;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (M711LST *)it->node.next;
        it = next;
    }
    return 1;
}

/* fn_1_1F8B8 <- m741DLL:fn_1_1E0F4 (98%) */
/* Per-frame update of every listener object (vtable +0x10). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EA34 {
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
extern "C" RequestList lbl_1_bss_3B4;
extern "C" void fn_1_1EA34(void)
{
    RequestObject *object = lbl_1_bss_3B4.front();
    Node *end = lbl_1_bss_3B4.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Deletes every listener object, last first, until the list is empty. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EAA4 {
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
extern "C" RequestList lbl_1_bss_3B4;
extern "C" void fn_1_1EAA4(void)
{
    while (!lbl_1_bss_3B4.empty()) {
        delete lbl_1_bss_3B4.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_1EB6C(void)
{
    return lbl_1_bss_3BC;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Static initializer: the item list, destroyed at exit. */
void fn_1_1EB7C(void)
{
    LNODE *l = &(*(LNODE *)&lbl_1_bss_3B4);
    LNODE *l2;

    fn_1_1DF34((M711LNODE *)l);
    l2 = l;
    fn_1_12A24(l2, fn_1_1EBD4, lbl_1_bss_3A8);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline on
void *fn_1_1EBD4(M711VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DF40(v, 0);
        if (del > 0) {
            fn_1_12CF4(v);
        }
    }
    return v;
}
#pragma dont_inline reset
#pragma dont_inline reset

GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_2C = thisP;
    thisP->vtbl = &lbl_1_data_8B0;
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
        thisP->vtbl = &lbl_1_data_8B0;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *s = lbl_1_bss_2C;
            GAMESHELL *s2 = s;
            GAMESHELL *s3 = s2;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = s3->winner[i];

                if (player >= 0 && !_CheckFlag(GAME_FLAG_BATTLE_MG)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_2C = NULL;
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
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
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset

void fn_1_1EEA4(void)
{
    lbl_1_bss_3CD = 1;
}

void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_3CD == 0) {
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

#pragma cplusplus on
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell;
    GAMESHELL *del;
    s32 done;
    s32 ret;
    GAMESHELL *s = lbl_1_bss_2C;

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
    if (lbl_1_bss_3CC == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset

void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_2C;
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

    s = lbl_1_bss_2C;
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
    GAMESHELL *tmp;
    GAMESHELL *shell;
    GAMESHELL *sh2;

    tmp = lbl_1_bss_2C;
    shell = tmp;
    sh2 = shell;
    sh2->mesId = GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *tmp;
    GAMESHELL *a;
    GAMESHELL *shell;

    tmp = lbl_1_bss_2C;
    a = tmp;
    shell = a;
    shell->mesId = GMesCreate(2, 1);
}

static u8 ShellIdle(GAMESHELL *shell)
{
    u32 r = shell->mode <= 0;

    return r;
}
u8 GameShell_MesDone(void)
{
    GAMESHELL *s = lbl_1_bss_2C;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        if (ShellIdle(shell)) {
            done = 1;
        }
    }
    return done;
}

void GameShell_ShowResult(void)
{
    s32 tmp;
    GAMESHELL *s = lbl_1_bss_2C;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = lbl_1_bss_3C4;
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
        GAMESHELL *tmp;
        GAMESHELL *shell;
        GAMESHELL *sh2;

        tmp = lbl_1_bss_2C;
        shell = tmp;
        sh2 = shell;
        sh2->mesId = GMesCreate(14, record);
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
    lbl_1_bss_3CC = 1;
    omSysExitReq = 1;
}

#pragma dont_inline on
void *fn_1_1F5C4(void *a)
{
    return a;
}
#pragma dont_inline reset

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

/* Release of the view base: clears the singleton. */
M711VIEW *fn_1_1F688(M711VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        (*(void * *)&lbl_1_bss_2C) = NULL;
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_1F6E4(void)
{
    lbl_1_bss_3C0 = SecToFrames(2);
    lbl_1_bss_3C4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_3C8 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline on
void *fn_1_1F764(void *a)
{
    return a;
}
#pragma dont_inline reset

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_1F768(M711MODELREC *thisP)
{
    if (lbl_1_bss_3D0 != 0) {
        fn_1_1FD2C(thisP, 0x4000);
    }
    if (lbl_1_bss_3D1 != 0) {
        fn_1_1FD2C(thisP, 0x40000040);
        fn_1_1FD2C(thisP, 0x40000001);
    }
}

M711MODELREC *fn_1_1F7E4(M711MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_1F768(thisP);
    return thisP;
}

M711MODELREC *fn_1_1F880(M711MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1F8C4(thisP, dataNum);
    return thisP;
}

void fn_1_1F8C4(M711MODELREC *thisP, s32 dataNum)
{
    fn_1_1FCE4(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1F768(thisP);
}

void *fn_1_1F964(M711MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_1F768(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_1FA00(s32 n)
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

M711MODELREC *fn_1_1FA6C(M711MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1FA00(kind));

    thisP->model = id;
    fn_1_1F768(thisP);
    return thisP;
}

/* Copy constructor: link to the source model. */
M711MODELREC *fn_1_1FB80(M711MODELREC *thisP, M711MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1F768(thisP);
    return thisP;
}

M711MODELREC *fn_1_1FC30(M711MODELREC *thisP, M711MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1F768(thisP);
    return thisP;
}

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_1FCE4(M711MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_1FD2C(M711MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_1FD64(M711MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_1FD9C(M711MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_1FDD0(M711MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_1FE4C(M711MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1FE94(M711MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_1FEDC(M711MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1FF24(M711MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_1FF6C(M711MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_1FFBC(M711MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_1FFF8(M711MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_20040(M711MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_20088(M711MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_200C0(M711MODELREC *thisP, s16 layer)
{
    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_200F8(M711MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_20130(M711MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_2017C(M711MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_201E4(M711MODELREC *thisP, u8 volatile dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_20228(M711MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *md = &Hu3DData[thisP->model];

    md->ambR = v->x;
    md->ambG = v->y;
    md->ambB = v->z;
}

void fn_1_2026C(M711MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_2028C(M711MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_202AC(M711MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_20314(M711MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M711NODE *fn_1_20358(M711MODELREC *thisP, const char *name)
{
    M711NODE *obj = (M711NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_203A4(M711MODELREC *thisP, M711VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M711INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_20450(M711MODELREC *thisP, M711VEC *out, char *name)
{
    M711VEC tmp;
    M711VEC *a = &tmp;
    M711VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_14A98(b, 1, (s32 *)&name);
    fn_1_20608(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_12CF4(d);
    }
}

/* Vector buffer owners: free the buffer, then the object itself. */
M711INTVEC *fn_1_204E8(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_12CF4(d);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

M711INTVEC *fn_1_2057C(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_12CF4(d);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_20608 {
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
extern "C" u32 *fn_1_21390(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_21390(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_20608(s16 *model, NameList *found, NameList *names)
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

void fn_1_20784(M711MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_207B4(M711MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_20818(M711MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_2087C(M711MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_208AC(M711MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_208DC(M711MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_20914(M711MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_20944(M711MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_209A8(M711MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_20A08(M711MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_20A68(M711MODELREC *thisP, char *objName)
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

void fn_1_20AFC(M711MODELREC *thisP, char *objName)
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

Vec *fn_1_20B90(M711MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_20BE0(M711MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_20C18(M711MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_20C50(M711MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_20C88(M711MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_20D00(M711MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_20D84(M711MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_20DB8(M711MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_20DEC(M711MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_20E20(M711MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_20E54(M711MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_20E88(M711MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_20F90(M711MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_21030(M711MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_21098(M711MODELREC *thisP)
{
    u32 attr;
    f32 t;
    f32 mx;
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

u8 fn_1_211C0(M711MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_21204(M711MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_21234(M711MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_21264(M711MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_212A4(M711MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_212E4(M711MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_21314(M711MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_21368(void)
{
    lbl_1_bss_3D0 = 1;
}

void fn_1_2137C(void)
{
    lbl_1_bss_3D1 = 1;
}

#pragma dont_inline off
void **fn_1_21390(M711VEC *v, void **it)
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
#pragma dont_inline reset

/* init_genrand. */
#pragma dont_inline on
void fn_1_21420(M711MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}
#pragma dont_inline reset

/* init_by_array. */
#pragma dont_inline on
void fn_1_21494(M711MT *r, u32 *key, u32 len)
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
#pragma dont_inline reset

/* genrand_int32. */
#pragma dont_inline off
u32 fn_1_21658(M711MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C18[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C18[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_C18[y & 1];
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

/* genrand_int31: the tempered word >> 1. */
#pragma dont_inline off
u32 fn_1_217E4(M711MT *r)
{
    return fn_1_21658(r) >> 1;
}
#pragma dont_inline reset

/* genrand_real variants (float / double results from one or two tempered words). */
#pragma dont_inline off
f32 fn_1_2197C(M711MT *r)
{
    return fn_1_21658(r) * 2.3283064e-10f;
}
#pragma dont_inline reset

/* genrand_real variants (float / double results from one or two tempered words). */
#pragma dont_inline off
f32 fn_1_21B40(M711MT *r)
{
    return fn_1_21658(r) * 2.3283064e-10f;
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_21D04(M711MT *r)
{
    return (0.5f + fn_1_21658(r)) * 2.3283064e-10f;
}
#pragma dont_inline reset

#pragma dont_inline off
f64 fn_1_21ED8(M711MT *r)
{
    u32 a = fn_1_21658(r) >> 5;
    u32 b = fn_1_21658(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_22250(M711MT *r)
{
    u32 v = fn_1_21658(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline reset

/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_21420(&lbl_1_bss_3D8, seed);
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_22450(void)
{
    return fn_1_217E4(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

/* Random integer in 0..n-1 (0 when n == 0). */
#pragma dont_inline on
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_217E4(&lbl_1_bss_3D8) % n;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_224D4(void)
{
    return fn_1_22250(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_224FC(f32 scale)
{
    return scale * fn_1_21ED8(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

/* Random float in [a, b). */
#pragma dont_inline on
f32 fn_1_22534(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2197C(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_22584(void)
{
    fn_1_21420(&lbl_1_bss_3D8, 5489);
}
#pragma dont_inline reset

M711DELEGATE lbl_1_data_12C = {0, -1, (void *)fn_1_1694};
M711DELEGATE lbl_1_data_138 = {0, -1, (void *)fn_1_222C};
M711DELEGATE lbl_1_data_144 = {0, -1, (void *)fn_1_1A68};
M711DELEGATE lbl_1_data_150 = {0, -1, (void *)fn_1_1E58};
M711DELEGATE lbl_1_data_15C = {0, -1, (void *)fn_1_1694};
void *lbl_1_data_168[5] = {0, 0, (void *)fn_1_B1C, (void *)fn_1_CE0, (void *)fn_1_C60};
void *lbl_1_data_17C[5] = {0, 0, (void *)fn_1_2C1C, 0, (void *)fn_1_2CE0};
M711DELEGATE lbl_1_data_208 = {0, -1, (void *)fn_1_3754};
M711DELEGATE lbl_1_data_214 = {0, -1, (void *)fn_1_3754};
M711DELEGATE lbl_1_data_220 = {0, -1, (void *)fn_1_3754};
M711DELEGATE lbl_1_data_22C = {0, -1, (void *)fn_1_3754};
char lbl_1_data_238[] = "MaxTime %f\n";
char lbl_1_data_244[] = "LastTime %f\n";
M711DELEGATE lbl_1_data_254 = {0, -1, (void *)fn_1_31D8};
M711DELEGATE lbl_1_data_260 = {0, -1, (void *)fn_1_3254};
M711DELEGATE lbl_1_data_26C = {0, -1, (void *)fn_1_32D0};
M711DELEGATE lbl_1_data_278 = {0, -1, (void *)fn_1_34F8};
void *lbl_1_data_284[5] = {0, 0, (void *)fn_1_30F0, (void *)fn_1_392C, (void *)fn_1_3AF8};
void *lbl_1_data_2D0[6] = {0, 0, (void *)fn_1_45C8, (void *)fn_1_46D8, (void *)fn_1_46F0, 0};
M711DELEGATE lbl_1_data_300 = {0, -1, (void *)fn_1_78D0};
M711DELEGATE lbl_1_data_30C = {0, -1, (void *)fn_1_78A0};
M711DELEGATE lbl_1_data_318 = {0, -1, (void *)fn_1_8158};
M711DELEGATE lbl_1_data_324 = {0, -1, (void *)fn_1_7D34};
M711DELEGATE lbl_1_data_33C = {0, -1, (void *)fn_1_8A7C};
/* COM behaviour per difficulty (row) and random roll (column). */
s32 lbl_1_data_354[4][16] = {
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 3 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3 },
    { 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4 },
    { 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4 },
};
/* Item kinds a COM goes for, per difficulty (row) and item kind (column). */
u8 lbl_1_data_454[4][5] = {
    { 1, 0, 0, 0, 1 },
    { 1, 1, 1, 0, 1 },
    { 1, 1, 1, 0, 0 },
    { 0, 1, 1, 1, 0 },
};
M711DELEGATE lbl_1_data_330 = {0, -1, (void *)fn_1_7DA8};
void *lbl_1_data_4E0[6] = {0, 0, (void *)fn_1_B6C8, (void *)fn_1_B68C, (void *)fn_1_B5A0, 0};
char lbl_1_data_4F8[4] = {0};
void *lbl_1_data_4FC[5] = {0, 0, (void *)fn_1_BAF0, (void *)fn_1_BC0C, (void *)fn_1_BC94};
M711DELEGATE lbl_1_data_54C = {0, -1, (void *)fn_1_E490};
M711DELEGATE lbl_1_data_558 = {0, -1, (void *)fn_1_E510};
void *lbl_1_data_564[5] = {0, 0, (void *)fn_1_CAF0, (void *)fn_1_D2DC, (void *)fn_1_D26C};
M711SNDVIEW lbl_1_data_578[16] = {{0x30, 0x50, 1.2f}};
M711RANGE lbl_1_data_638 = {0x20, 0x6E, 20000.0f, 100.0f};
void *lbl_1_data_750[8] = {0, 0, 0, 0, (void *)fn_1_161FC, (void *)fn_1_161F4, (void *)fn_1_15F1C, (void *)fn_1_16194};
void *lbl_1_data_7A8[4] = {0, 0, (void *)fn_1_17100, 0};
void *lbl_1_data_7B8[4] = {0, 0, (void *)fn_1_1A6BC, 0};
u8 lbl_1_data_7C8 = 1;
u8 lbl_1_data_7C9 = 0;
u8 lbl_1_data_7CA = 1;
u8 lbl_1_data_7CB = 0;
void *lbl_1_data_838[4] = {0, 0, (void *)fn_1_1BA7C, 0};
M711DELEGATE lbl_1_data_848 = {0, -1, (void *)fn_1_1BF40};
u8 lbl_1_data_854 = 1;
u8 lbl_1_data_855 = 0;
u8 lbl_1_data_856 = 1;
u8 lbl_1_data_857 = 0;
GAMESHELLVTBL lbl_1_data_8B0 = {{0, 0}, GameShell_dtor, 0, (void *)fn_1_1F764, 0};

const s32 lbl_1_rodata_98 = 0x00100000;
const M711POSE lbl_1_rodata_B0 = {{0.0, 2998.029052734375, 2868.291015625}, {-0.4094063639640808, 0.0, -0.0, 0.9123522043228149}};
const Vec lbl_1_rodata_CC = {0.0, -1.0, 0.009999999776482582};
const u32 lbl_1_rodata_128[2] = {0x005A0018, 0x005A0019};
const Vec lbl_1_rodata_178 = {0.0, 0.0, 75.0};
const u8 lbl_1_rodata_184[9][4] = {{0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xC0, 0xFF}, {0xFF, 0xC0, 0xFF, 0xFF}, {0xFF, 0xC0, 0xC0, 0xFF}, {0xC0, 0xFF, 0xFF, 0xFF}, {0xC0, 0xFF, 0xC0, 0xFF}, {0xC0, 0xC0, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0x00, 0x00, 0x00, 0x00}};
const f32 lbl_1_rodata_3C0[4][2] = {{0.0f, 0.0f}, {640.0f, 0.0f}, {0.0f, 480.0f}, {640.0f, 480.0f}};
const u8 lbl_1_rodata_400[4] = {0x05, 0xE4, 0x03, 0xC3};
const GXVtxDescList lbl_1_rodata_494[] = {{GX_VA_POS, GX_INDEX8}, {GX_VA_CLR0, GX_INDEX8}, {GX_VA_TEX0, GX_INDEX8}, {GX_VA_NULL, GX_NONE}};
const GXVtxAttrFmtList lbl_1_rodata_4B4[] = {{GX_VA_POS, GX_POS_XYZ, GX_S16, 14}, {GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA4, 0}, {GX_VA_TEX0, GX_TEX_ST, GX_S16, 14}, {GX_VA_NULL, GX_POS_XY, GX_U8, 0}};
const s16 lbl_1_rodata_500[96] = {0, 0, 0, 0, 0, 8192, -1761, 0, 8000, -3439, 0, 7434, -4957, 0, 6521, -6243, 0, 5303, -7237, 0, 3837, -7893, 0, 2191, -8179, 0, 443, -8084, 0, -1325, -7610, 0, -3032, -6780, 0, -4597, -5633, 0, -5947, -4223, 0, -7019, -2615, 0, -7763, -885, 0, -8143, 885, 0, -8143, 2615, 0, -7763, 4223, 0, -7019, 5633, 0, -5947, 6780, 0, -4597, 7610, 0, -3032, 8084, 0, -1325, 8179, 0, 443, 7893, 0, 2191, 7237, 0, 3837, 6243, 0, 5303, 4957, 0, 6521, 3439, 0, 7434, 1761, 0, 8000, 0, 0, 0, 0, 0, 0};
const s16 lbl_1_rodata_5C0[64] = {8192, 8192, 8192, 16384, 6430, 16192, 4752, 15626, 3234, 14713, 1948, 13495, 954, 12029, 298, 10383, 12, 8635, 107, 6866, 581, 5159, 1411, 3594, 2558, 2244, 3968, 1172, 5576, 428, 7306, 48, 9077, 48, 10807, 428, 12415, 1172, 13825, 2244, 14972, 3594, 15802, 5159, 16276, 6866, 16371, 8635, 16085, 10383, 15429, 12029, 14435, 13495, 13149, 14713, 11631, 15626, 9953, 16192, 0, 0, 0, 0};
const u8 lbl_1_rodata_640[0x60] = {0xA0, 0x00, 0x1F, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x02, 0x00, 0x02, 0x03, 0x00, 0x03, 0x04, 0x00, 0x04, 0x05, 0x00, 0x05, 0x06, 0x00, 0x06, 0x07, 0x00, 0x07, 0x08, 0x00, 0x08, 0x09, 0x00, 0x09, 0x0A, 0x00, 0x0A, 0x0B, 0x00, 0x0B, 0x0C, 0x00, 0x0C, 0x0D, 0x00, 0x0D, 0x0E, 0x00, 0x0E, 0x0F, 0x00, 0x0F, 0x10, 0x00, 0x10, 0x11, 0x00, 0x11, 0x12, 0x00, 0x12, 0x13, 0x00, 0x13, 0x14, 0x00, 0x14, 0x15, 0x00, 0x15, 0x16, 0x00, 0x16, 0x17, 0x00, 0x17, 0x18, 0x00, 0x18, 0x19, 0x00, 0x19, 0x1A, 0x00, 0x1A, 0x1B, 0x00, 0x1B, 0x1C, 0x00, 0x1C, 0x1D, 0x00, 0x1D, 0x01, 0x00, 0x01};
const s32 lbl_1_rodata_8B0 = 1;
const u32 lbl_1_rodata_C18[2] = {0, 0x9908B0DF};

M711MT lbl_1_bss_3D8;
u8 lbl_1_bss_3D1;
u8 lbl_1_bss_3D0;
u8 lbl_1_bss_3CD;
u8 lbl_1_bss_3CC;
s32 lbl_1_bss_3C8;
s32 lbl_1_bss_3C4;
s32 lbl_1_bss_3C0;
s32 lbl_1_bss_3BC;
s32 lbl_1_bss_3B4[2];
void *lbl_1_bss_3A8[3];
void *lbl_1_bss_3A4;
void *lbl_1_bss_3A0;
void *lbl_1_bss_398;
void *lbl_1_bss_390;
OPHEAP *lbl_1_bss_388;
void *lbl_1_bss_380;
LNODE lbl_1_bss_378;
void *lbl_1_bss_36C[3];
f32 lbl_1_bss_368;
s32 lbl_1_bss_364;
Vec lbl_1_bss_358;
u8 lbl_1_bss_34C[0xC];
u8 lbl_1_bss_31C[0x30];
s32 lbl_1_bss_318;
s8 lbl_1_bss_310[0x8];
f32 lbl_1_bss_30C;
s8 lbl_1_bss_308;
f64 lbl_1_bss_300;
LNODE lbl_1_bss_2F8;
void *lbl_1_bss_2EC[3];
u8 lbl_1_bss_2E8;
f32 lbl_1_bss_2E4;
Vec lbl_1_bss_2D8;
Mtx lbl_1_bss_2A8;
M711PLAYER *lbl_1_bss_2A4; /* the single winner, 0 on a tie */
s32 lbl_1_bss_2A0;
s32 lbl_1_bss_29C;
s32 lbl_1_bss_298;
LNODE lbl_1_bss_290;
u8 lbl_1_bss_284[0xC];
LNODE lbl_1_bss_27C;
u8 lbl_1_bss_270[0xC];
s8 lbl_1_bss_26C;
f32 lbl_1_bss_268;
LNODE lbl_1_bss_260;
void *lbl_1_bss_254[3];
s8 lbl_1_bss_250;
f32 lbl_1_bss_24C;
LNODE lbl_1_bss_244;
void *lbl_1_bss_238[3];
u8 lbl_1_bss_232[0x6];
u8 lbl_1_bss_1F0[0x42];
s32 lbl_1_bss_1E8;
s32 lbl_1_bss_1E4;
s32 lbl_1_bss_1E0;
u8 lbl_1_bss_1DC;
LNODE lbl_1_bss_1D4;
void *lbl_1_bss_1C8[3];
Vec lbl_1_bss_3C[33];
s32 lbl_1_bss_38;
s32 lbl_1_bss_34;
s32 lbl_1_bss_30;
GAMESHELL *lbl_1_bss_2C;
void *lbl_1_bss_28;
void *lbl_1_bss_24;
void *lbl_1_bss_20;
void *lbl_1_bss_1C;
void *lbl_1_bss_18;
void *lbl_1_bss_14;
void *lbl_1_bss_10;
void *lbl_1_bss_C;
s32 lbl_1_bss_8;
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;
