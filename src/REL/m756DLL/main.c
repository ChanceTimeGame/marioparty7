#define M756DLL_IMPL
#define fn_1_120C0 __ptmf_test
#define fn_1_12194 __ptmf_scall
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
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

#define GAME_FLAG_BATTLE_MG 0x10010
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
extern GAMESHELL *ShellInst;
static GAMESHELL *ShellGet(void)
{
    return ShellInst;
}
extern u8 ShellExitNormal;
extern u8 ShellNoFade;
extern u8 lbl_1_bss_3D0;
extern u8 lbl_1_bss_3D1;
extern s32 ShellTimeA;
extern s32 lbl_1_bss_200;
extern s32 lbl_1_bss_3C0;
extern s32 ShellTimeB;
extern s32 lbl_1_bss_3C4;
extern s32 lbl_1_bss_4;
extern s32 ShellTimeC;
extern s32 lbl_1_bss_3C8;
extern s32 lbl_1_bss_8;
struct M756Vec_s;
struct M756EvMap_s;
struct M756EvNode_s;
extern void ThreadBaseNop(void);
extern s32 ThreadYield(void *thread, s32 arg);
/* Small vector of ints used to pick a random slot (VecInsert inserts). */
typedef struct M756IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M756INTVEC;
/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M756Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[0x398 - 0x374];
    /* 0x398 */ s32 record; /* best score (GWMgRecord 0xB) */
    /* 0x39C */ void *disp; /* record display object, absent in battle / free play */
} M756GAME;
typedef struct M756Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M756DELEGATE;
/* Assigning a member function pointer copies it through a temporary. */
#define M756_SET_CB(dst, src) \
    do { \
        M756DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M756Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M756MSG;
/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);
struct M756Look_s;
struct M756Pose_s;
extern void *lbl_1_bss_10; /* view singleton */
extern void *lbl_1_bss_14; /* view singleton */
extern void *lbl_1_bss_18; /* view singleton */
extern void *lbl_1_bss_20; /* view singleton */
extern void *lbl_1_bss_24; /* view singleton */
extern void *lbl_1_bss_28; /* view singleton */
extern void *lbl_1_bss_2C; /* view singleton */
extern void *lbl_1_bss_380; /* view singleton */
extern void *lbl_1_bss_3A4; /* view singleton */
extern void *lbl_1_bss_C; /* view singleton */
typedef struct M756ModelRec_s {
    /* 0x00 */ s16 model;
} M756MODELREC;
/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M756Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M756NODE;
/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M756Mark_s {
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
    /* 0x6C */ M756DELEGATE cb;
} M756MARK;
/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M756View_s {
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
    /* 0x200 */ M756DELEGATE cb;
} M756VIEW;
struct M756Player_s;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
extern void Game_Run(M756GAME *game);
struct M756Ctrl_s;
/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M756CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M756Ctrl_s *(*dtor)(struct M756Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M756Ctrl_s *ctrl, M756MSG *msg);
    /* 0x10 */ void (*update)(struct M756Ctrl_s *ctrl, struct M756Player_s *player);
} M756CTRLVTBL;
/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
typedef struct M756Ctrl_s {
    /* 0x00 */ M756CTRLVTBL *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ u8 active;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ u32 buttons; /* pad buttons pressed this frame */
    /* 0x10 */ f32 sx; /* stick */
    /* 0x14 */ f32 sy;
    /* 0x18 */ f32 sx2; /* sub stick */
    /* 0x1C */ f32 sy2;
    /* 0x20 */ s32 index; /* player index 0-7 */
    /* 0x24 */ s32 group; /* index % 4 */
    /* 0x28 */ s32 target; /* AI: row it walks to (human: 0) */
    /* 0x2C */ Vec tpos; /* AI: position of that row (x, y = 0) */
    /* 0x38 */ s32 level; /* AI: skill level 0-7 (index into the miss table) */
    /* 0x3C */ s32 rnd; /* AI: 0 or 1 (which of the two rows of its side to try first) */
    /* 0x40 */ s32 timer;
    /* 0x44 */ M756DELEGATE cb;
} M756CTRL;
/* Player controller object (size 0x88): a character model, an input source and a state delegate. */
typedef struct M756Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M756MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M756CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
    /* 0x30 */ s16 charNo;
    /* 0x32 */ u8 pad32[2];
    /* 0x34 */ s32 index; /* 0-7: 4 / 8 select the second set */
    /* 0x38 */ s32 group; /* index % 4 */
    /* 0x3C */ s32 state;
    /* 0x40 */ u8 pad40[4];
    /* 0x44 */ f32 f44;
    /* 0x48 */ Vec pos;
    /* 0x54 */ Vec rot;
    /* 0x60 */ Vec hookPos;
    /* 0x6C */ M756MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M756DELEGATE cb;
} M756PLAYER;
extern M756DELEGATE lbl_1_data_324;
extern M756DELEGATE lbl_1_data_330;
extern M756DELEGATE lbl_1_data_348;
/* One entry per camera bit: the range a sound pans over. */
typedef struct M756SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M756SNDVIEW;
/* Value range lo..hi, distance range near..far. */
typedef struct M756Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M756RANGE;
extern M756SNDVIEW lbl_1_data_480[16];
extern M756RANGE lbl_1_data_540;
extern s32 lbl_1_bss_3BC;
extern char lbl_1_data_550[];
extern char lbl_1_data_56B[];
extern char lbl_1_data_588[];
extern char lbl_1_data_594[];
extern char lbl_1_data_59C[];
extern s32 lbl_1_rodata_900;
extern s32 lbl_1_rodata_908;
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
/* Red-black tree node of a std::map<s32, T*>; bit 0 of parent is the colour (1 = red). */
typedef struct SprNode_s SPRNODE;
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
typedef struct M756Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M756LOOK;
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
/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_11274(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_11274(m, (c)->right); \
    } \
    fn_1_116DC(m); \
    fn_1_11EE4(m, &(c)->pair); \
    fn_1_11EBC(fn_1_116D4(m), (c), 1);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_116DC(m); \
    fn_1_116D4(m); \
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
    fn_1_11EB8(m); \
    fn_1_11EB4(&m->root); \
    OpDelete(a);
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
/* Red-black insert fixup. */
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M756Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M756VEC;
typedef struct M756CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M756CAMENT;
/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_14A78. */
typedef struct M756Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M756VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M756VEC b; /* f32[] sphere radii */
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
} M756SOLVE;
extern f32 lbl_1_rodata_9A0;
extern f32 lbl_1_rodata_9A4;
extern f32 lbl_1_rodata_9A8;
extern f32 lbl_1_rodata_9EC;
extern f32 lbl_1_rodata_A14;
extern f32 lbl_1_rodata_A18;
extern char lbl_1_data_5B0[];
extern char lbl_1_data_5C5[];
extern char lbl_1_data_5DF[];
extern char lbl_1_data_5FC[];
/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M756Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M756SPHERE;
/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M756Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M756VPORT;
static f32 M756_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}
static f32 M756_Min2(f32 a, f32 b)
{
    return M756_Min1(a, b);
}
static f32 M756_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
static f32 M756_Max2(f32 a, f32 b)
{
    return M756_Max1(a, b);
}
static f32 M756_Clamp01(f32 x)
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
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M756_VecDtor(Vec *x)
{
    return x;
}
/* Camera pose: position and orientation quaternion. */
typedef struct M756Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M756POSE;
/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M756CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M756CAMMOTION;
extern char lbl_1_data_658[];
extern f32 lbl_1_rodata_A5C;
extern f32 lbl_1_rodata_A68;
extern f32 lbl_1_rodata_A6C;
static void M756_BlendLook(M756LOOK *out, M756POSE *a, M756POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_A5C - t);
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
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M756Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M756PTMF;
/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M756Bound_s {
    /* 0x0 */ M756PTMF mfn;
    /* 0xC */ void *obj;
} M756BOUND;
/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M756Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M756BOUND bound;
} M756FUNCTOR;
/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M756LookEx_s {
    /* 0x00 */ M756LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M756LOOKEX;
extern f32 lbl_1_rodata_AE0;
extern void *lbl_1_bss_3A0;
/* C++ pointer-to-member delegate: this adjustment, vtable index (< 0: plain function), function or vtable offset. */
typedef struct M781Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M781DELEGATE;
/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef M756FUNCTOR M781FUNCTOR;
/* Listener set node (std::set<M781FUNCTOR *>, 0x10 bytes). */
typedef struct M781FnNode_s {
    /* 0x0 */ struct M781FnNode_s *left;
    /* 0x4 */ struct M781FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M781FUNCTOR *key;
} FNNODE;
/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M781FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
/* map<s32, set>::value_type. */
typedef struct M781EvPair2_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
/* Event map node (0x1C bytes). */
typedef struct M781EvNode_s {
    /* 0x0 */ struct M781EvNode_s *left;
    /* 0x4 */ struct M781EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M781EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
/* An event: key plus two payload words. */
typedef struct M756EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M756EVMSG;
/* A queued event: due time follows the message. */
typedef struct M756QEnt_s {
    /* 0x0 */ M756EVMSG msg;
    /* 0xC */ f32 time;
} M756QENT;
/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M756EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M756VEC queue; /* heap of M756QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M756EVHUB;
/* for_each functor: calls fn(element, arg). */
typedef struct M756Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M756CALLER;
/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M756FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M756EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
extern void *lbl_1_data_6B0;
extern char lbl_1_data_678[];
extern u8 lbl_1_data_6C0;
extern f64 lbl_1_rodata_B08;
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
static u8 FnLessR(u8 *self, void *a, void *b)
{
    return *(u32 *)a < *(u32 *)b;
}
#define IT ((FNNODE **)itp)
/* for_each functor: calls fn(element, arg). */
typedef struct M781Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M781CALLER;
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
        fn_1_16F64(&tmp, &(hub)->map, &(mp)->key); \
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
            fv = (void *)fn_1_1643C; \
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
                fn_1_17070((void *)&i); \
            } \
            ret = g; \
        } else { \
            printf((char *)lbl_1_data_678, (mp)->key); \
        } \
    }
extern u8 lbl_1_data_6D0;
extern u8 lbl_1_data_6D1;
extern u8 lbl_1_data_6D2;
extern u8 lbl_1_data_6D3;
extern char lbl_1_data_6E9[];
extern char lbl_1_data_703[];
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17A9C(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17A9C(s, (c)->right); \
    } \
    fn_1_19D7C(fn_1_178F8(s), &(c)->key); \
    fn_1_19D54(fn_1_178F0(s), (c), 1);
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_178F8(s); \
    fn_1_178F0(s); \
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
    fn_1_19D44(s); \
    fn_1_19D40(&s->root); \
    OpDelete(a);
#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17128(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17128(m, (c)->right); \
    } \
    fn_1_19DA8(fn_1_17904(m), &(c)->pair); \
    fn_1_19D80(fn_1_178FC(m), (c), 1);
#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_17904(m); \
    fn_1_15E14(&(b)->pair, -1); \
    fn_1_178FC(m); \
    OpDelete(b);
#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_19D50(m); \
    if (&(a)->pair != 0) { \
        fn_1_19BF0(&(a)->pair.set, -1); \
    } \
    fn_1_19D4C(&m->root); \
    OpDelete(a);
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_19EE4(fn_1_178F0(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_184F0(dst, (s)->left); \
        fn_1_18C68(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_184F0(dst, (s)->right); \
        fn_1_18C68(&c->right->parent, (u32)c); \
    } \
    fn_1_19EB0(fn_1_178F8(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_18C0C(c, fn_1_18C38(s)); \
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
            fn_1_1AF78(lbl_1_data_6E9); \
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
        M756FUNCTOR **kp = &p->key; \
        fn_1_178F8(dst); \
        kp = fn_1_1AF70(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_18C38(s); \
        fn_1_18BE0(&p->parent, red != 0); \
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
/* Delayed event queue: vector<M756QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M756PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M756QENT *data;
    /* 0xC */ u8 cmp;
} M756PQ;
extern char lbl_1_data_6D4[];
static M756QENT *M756_QEntDtor(M756QENT *x)
{
    return x;
}
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
/* greater<>: the entry due earlier is the top. */
/* greater<>: the entry due earlier is the top. */
static u8 QEntGt_v2(M756QENT *a, M756QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;
typedef struct M702LNode_s {
    /* 0x0 */ struct M702LNode_s *next;
    /* 0x4 */ struct M702LNode_s *prev;
} LNODE;
/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M756Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M756OBJ;
typedef struct M756RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
/* std::map node (0x14 bytes). */
typedef struct M756RegNode_s {
    /* 0x0 */ struct M756RegNode_s *left;
    /* 0x4 */ struct M756RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M756RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
/* Registry singleton (bss_14, built by fn_1_1C860): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M756Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M756REG;
typedef struct M756RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;
extern u8 lbl_1_data_75E;
extern u8 lbl_1_data_75F;
extern u8 lbl_1_data_50[];
extern u8 lbl_1_data_740[];
extern void fn_1_1D240(LNODE *head, void (*fn)(void *obj));
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}
/* std::less<s32>. */
/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
/* map::insert(pair): returns the node and whether it was new. */
/* map::insert(pair): returns the node and whether it was new. */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
extern char lbl_1_data_797[];
extern char lbl_1_data_77D[];
extern u8 lbl_1_data_75C;
extern u8 lbl_1_data_75D;
static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
/* Circular list is empty (sentinel points at itself). */
/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M756Lsn_s {
    struct M756Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
/* Mersenne twister state: 624 words and the index. */
typedef struct M756MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M756MT;
extern u32 lbl_1_rodata_1008[2];
extern u32 lbl_1_rodata_C70[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */
/* std::vector<s16> layout. */
typedef struct M756S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M756S16VEC;
extern M756MT lbl_1_bss_3D8;
extern char lbl_1_data_1DB[];
extern char lbl_1_data_1BE[];
extern char lbl_1_data_268[];
extern char lbl_1_data_285[];
static u16 *S16V_Begin(M756S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}
#define M756_VEC_MAX 0x3FFFFFFF
static u32 VecAllocMax(void)
{
    return M756_VEC_MAX;
}
static u32 VecMaxSize2(M756INTVEC *vec)
{
    return VecAllocMax();
}
static u32 VecMaxSize(M756INTVEC *vec)
{
    return VecMaxSize2(vec);
}
static u32 VecCapacity(M756INTVEC *vec)
{
    return vec->unk0;
}
static s32 *VecEnd(M756INTVEC *vec)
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
extern f32 lbl_1_rodata_9F0;
extern f32 lbl_1_rodata_A00;
extern f32 lbl_1_rodata_A04;
extern f32 lbl_1_rodata_A08;
extern f32 lbl_1_rodata_A0C;
extern f32 lbl_1_rodata_A10;
extern M756DELEGATE lbl_1_data_750;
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
extern void *lbl_1_bss_390;
extern void *lbl_1_bss_398;
typedef struct M777Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M777FLAGS;
/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M777Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M777VEC;
extern f32 lbl_1_rodata_A60;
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
typedef struct M783TNode_s M783TNODE;
typedef struct M783TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M783TPAIR;
struct M783TNode_s {
    /* 0x00 */ M783TNODE *left;
    /* 0x04 */ M783TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M783TPAIR pair;
};
typedef struct M783Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M783TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M783TNODE *begin;
} M783TREE;
typedef struct M783Reg_s {
    /* 0x00 */ M783TREE types;
    /* 0x10 */ M783TREE pre;
    /* 0x20 */ M783TREE post;
} M783REG;
typedef struct M782LNode_s {
    /* 0x0 */ struct M782LNode_s *next;
    /* 0x4 */ struct M782LNode_s *prev;
} M782LNODE;
typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE_741;
typedef struct M741LstVtbl_s {
    void *rtti[2];
    void *dtor;
    void (*update3)();
    void (*update4)();
} M741LSTVTBL;
typedef struct M741Lst_s {
    LNODE_741 node;
    M741LSTVTBL *vtbl;
    s32 type;
} M741LST;
struct M725Shot_s;
void *fn_1_3C50(void *obj, s16 del);
extern s32 lbl_1_bss_3B4[2];
typedef struct M725Timer_s {
    /* 0x0 */ MGTIMER *timer;
    /* 0x4 */ u8 unk4[4];
} M725TIMER;
/* Game object (size 0x3A0): shell, game thread, event registry and the minigame timer. */
typedef struct M725Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x338];
    /* 0x368 */ M783REG events;
    /* 0x398 */ M725TIMER timer;
} M725GAME;
/* Flying object launched by the stage (list lbl_1_bss_10, size 0x48). */
typedef struct M725Shot_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756DELEGATE state;
    /* 0x14 */ u8 active; /* cleared when it hits or is collected */
    /* 0x15 */ u8 dead; /* deleted on the next update */
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 sound;
    /* 0x44 */ M756MODELREC model;
} M725SHOT;
/* Second flying object kind (list lbl_1_bss_45C, size 0x4C): also carries a target slot. */
typedef struct M725Shot2_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 target;
    /* 0x44 */ s32 sound;
    /* 0x48 */ M756MODELREC model;
} M725SHOT2;
/* Listener object base (lbl_1_data_2C vtable): list node, vtable, phase bits. */
typedef struct M725Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M725LISTENER;
extern LNODE lbl_1_bss_1F8;
extern LNODE lbl_1_bss_30C;
extern LNODE lbl_1_bss_330;
extern LNODE lbl_1_bss_344;
extern LNODE lbl_1_bss_36C;
extern LNODE lbl_1_bss_44;
void fn_1_11E0(LNODE *list, void (*func)(M725SHOT2 *));
/* Particle effect instance: one Hu3D particle model kept in one of seven effect lists. */
typedef struct M725Fx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ s32 time;
} M725FX; /* size 0x10 */
/* Effect resources: listener that owns the three particle textures and updates every effect list. */
typedef struct M725FxRes_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ ANIMDATA *anim[3];
} M725FXRES; /* size 0x1C */
/* Scene camera: intro camera motion, then a fixed view; also owns the shadow caster. */
typedef struct M725Camera_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M756LOOK look;
    /* 0x34 */ s32 time;
    /* 0x38 */ M756DELEGATE state;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s16 camModel;
    /* 0x4C */ M725LISTENER *shadow;
    /* 0x50 */ M756LOOKEX shadowLook;
} M725CAMERA; /* size 0x78 */
/* Virtual destructor call (vtable slot 2). */
#define M725_VDTOR(o, del) (((M725LISTENER *(*)(M725LISTENER *, s16))((void **)(o)->vtbl)[2])((o), (del)))
extern M756DELEGATE lbl_1_data_23C;
extern M756DELEGATE lbl_1_data_D0;
extern M756DELEGATE lbl_1_data_248;
extern void *lbl_1_data_254[];
/* Arena: the floor model plus four walls that rise from below at the start (each with a landing sound). */
typedef struct M725Field_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M756MODELREC floor;
    /* 0x12 */ M756MODELREC wall[4];
    /* 0x1C */ Vec wallPos[4];
    /* 0x4C */ u8 wallUp[4];
} M725FIELD; /* size 0x50 */
/* Item field: seven item spots scattered over the arena (relaxed apart), the shared item model and a draw hook. */
typedef struct M725Items_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M756MODELREC hook;
    /* 0x14 */ Vec pts[7];
    /* 0x68 */ M756MODELREC model;
} M725ITEMS; /* size 0x6C */
extern void *lbl_1_data_3C[];
/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
typedef struct M725Tank_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M756MODELREC part[5];
    /* 0x0C */ struct {
        f32 time[2]; /* 0..1, wraps */
        f32 len[2]; /* motion length of the two models */
    } tread[2];
    /* 0x2C */ Vec pos[5];
    /* 0x68 */ Vec rot[5];
    /* 0xA4 */ Vec vel[5];
    /* 0xE0 */ Vec spin[5];
} M725TANK; /* size 0x11C */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
typedef struct M725Kart_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M756MODELREC part[7];
    /* 0x10 */ Vec pos[7];
    /* 0x64 */ f32 steer;
    /* 0x68 */ Vec rot[7];
    /* 0xBC */ Vec vel[7];
    /* 0x110 */ Vec spin[7];
} M725KART; /* size 0x164 */
/* Player: one per pad; the solo player (team 0) has ten lives, each team player (team 1) three. */
typedef struct M725Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 win;
    /* 0x0C */ s32 pad; /* -1 for a COM */
    /* 0x10 */ f32 rotY;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec drawPos;
    /* 0x30 */ Vec unk30;
    /* 0x3C */ Vec rot;
    /* 0x48 */ u8 atEdge; /* pushed back at the arena edge this frame */
    /* 0x49 */ u8 soundOn;
    /* 0x4C */ s32 sound;
    /* 0x50 */ M756DELEGATE state;
    /* 0x5C */ u8 out; /* game over: parked at the side */
    /* 0x60 */ s32 playerNo;
    /* 0x64 */ s32 team;
    /* 0x68 */ s32 charNo;
    /* 0x6C */ s32 teamIdx;
    /* 0x70 */ s32 life;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ s32 motNo;
    /* 0x7C */ s32 dif;
    /* 0x80 */ M756MODELREC model;
    /* 0x84 */ s32 frame;
    /* 0x88 */ u8 unk88;
    /* 0x8C */ s32 blink;
    /* 0x90 */ u8 hidden;
    /* 0x94 */ u8 unk94[4];
    /* 0x98 */ f32 motLen;
    /* 0x9C */ f32 motPos;
    /* 0xA0 */ f32 lean;
    /* 0xA4 */ s32 aiTimer;
    /* 0xA8 */ s32 aiMode;
    /* 0xAC */ Vec aiTarget;
    /* 0xB8 */ s32 vibSmall;
    /* 0xBC */ s32 vibBig;
    /* 0xC0 */ M725TANK *tank;
    /* 0xC4 */ M725KART *kart;
    /* 0xC8 */ s32 unkC8;
    /* 0xCC */ s32 shotWait;
    /* 0xD0 */ M756S16VEC motions;
    /* 0xDC */ M725LISTENER *scoreBox;
} M725PLAYER; /* size 0xE0 */
extern f32 lbl_1_bss_198;
extern s32 lbl_1_bss_350;
extern s32 lbl_1_bss_354;
extern s32 lbl_1_bss_358;
extern void *lbl_1_bss_360[3];
extern void *lbl_1_bss_1EC[3];
extern void *lbl_1_bss_338[3];
extern void *lbl_1_bss_38[3];
extern void *lbl_1_bss_300[3];
extern void *lbl_1_bss_324[3];
extern void *lbl_1_bss_3A8[3];
void fn_1_640(void);
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVTBL;
typedef struct ThreadObj_s {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* OS thread plus the heap stack it runs on (thread.cpp). */
typedef struct M745OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M745OSTHREAD;
s32 ThreadResume();
/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;
/* Small vector of ints/pointers: capacity, size, buffer. */
typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;
/* Generic vector with an untyped buffer (same layout as M781INTVEC). */
typedef struct M781GVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M781GVEC;
/* An event: key plus two payload words. */
typedef struct M781QMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M781QMSG;
/* A queued event: due time follows the message. */
typedef struct M781QEnt_s {
    /* 0x0 */ M781QMSG msg;
    /* 0xC */ f32 time;
} M781QENT;
/* Delayed event queue: vector<M781QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M781PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M781QENT *data;
    /* 0xC */ u8 cmp;
} M781PQ;
/* The event hub (0x28 bytes, singleton bss_110). */
typedef struct M781EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M781PQ queue; /* heap of M781QENT, data = top */
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;
/* Registry: three std::map<s32, T> (type -> object list head, type -> pre hook, type -> post hook). Same layout as SPRCACHE. */
typedef struct M781Reg_s {
    /* 0x00 */ SPRCACHE types;
    /* 0x10 */ SPRCACHE pre;
    /* 0x20 */ SPRCACHE post;
} M781REG;
extern u8 lbl_1_data_71E[0x22]; /* 0x11E6 */
extern f64 lbl_1_rodata_10; /* 32768 / pi */
extern f64 lbl_1_rodata_2D8; /* 32768 / pi */
extern f64 lbl_1_rodata_18; /* pi / 32768 */
extern f64 lbl_1_rodata_2E0; /* pi / 32768 */
/* Radians to 16 bit angle units. */
/* Radians to 16 bit angle units. */
static s32 M781_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_10 * a);
}
/* Radians to 16 bit angle units. */
/* Radians to 16 bit angle units. */
static s32 M781_AngToFix_v2(f64 a)
{
    return (s32)(lbl_1_rodata_2D8 * a);
}
/* Wrapped difference of two 16 bit angles. */
/* Wrapped difference of two 16 bit angles. */
static s32 M781_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}
/* 16 bit angle units back to radians. */
/* 16 bit angle units back to radians. */
static f32 M781_FixToAng(s32 w)
{
    return lbl_1_rodata_18 * w;
}
/* 16 bit angle units back to radians. */
/* 16 bit angle units back to radians. */
static f32 M781_FixToAng_v2(s32 w)
{
    return lbl_1_rodata_2E0 * w;
}
/* Key comparator (std::less<int>). */
/* Key comparator (std::less<int>). */
static u8 SprLess_v2(u8 *self, s32 *a, s32 *b)
{
    u8 *s2 = self;
    u8 *volatile s = s2;

    return *a < *b;
}
/* greater<>: the entry due earlier is the top. */
/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M781QENT *a, M781QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}
/* Placement new of a copied entry. */
#define QCONSTRUCT(ptr, src)     {         M781QENT *volatile c0 = (ptr);         M781QENT *volatile c1 = c0;         if (c1 != 0) {             M781QENT *c2 = c1;             QENT_COPY(c2, src)             {                 M781QENT *volatile c3 = c2;                 M781QENT *volatile c4 = c3;                 c1 = c4;             }         }     }
struct ThreadObj_s;
typedef struct M748Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M748DELEGATE;
typedef struct M748ModelRec_s {
    /* 0x00 */ s16 model;
} M748MODELREC;
typedef struct M748CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M748CAMENT;
typedef struct Par_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model; /* Hu3D particle model id */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 count;
} PAR;
/* One player view of the camera rig (size 0x44): eye, up, target, goal eye, goal target, flag. */
typedef struct CamView_s {
    /* 0x00 */ M748CAMENT e;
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
    /* 0x154 */ M748DELEGATE cb;
    /* 0x160 */ u8 pad160[4];
    /* 0x164 */ s32 mode;
} CAM;
extern u8 lbl_1_data_424[];
typedef struct Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M748DELEGATE cb; /* state callback (data_168 = initial) */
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
    /* 0x88 */ M748MODELREC body;
    /* 0x8A */ M748MODELREC marker;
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
typedef struct M777Node_s {
    /* 0x0 */ struct M777Node_s *next;
    /* 0x4 */ struct M777Node_s *prev;
} M777NODE;
extern GXVtxDescList lbl_1_rodata_674[];
extern GXVtxAttrFmtList lbl_1_rodata_694[];
extern u8 lbl_1_rodata_6E0[];
extern u8 lbl_1_rodata_5C0[];
extern u8 lbl_1_rodata_7A0[];
extern u8 lbl_1_rodata_820[];
/* An event: key plus two payload words. */
typedef struct M777EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M777EVMSG;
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
/* list::empty() on the circular list. */
/* list::empty() on the circular list. */
static u8 LEmpty(M777NODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
typedef struct M702Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M702DELEGATE;
typedef struct M777Fx_s {
    /* 0x00 */ M777NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ s16 model;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ u8 cap[0x20];
    /* 0x34 */ u8 blur[0x20];
    /* 0x54 */ M777VEC bufA; /* texture buffer */
    /* 0x60 */ void *unk60;
    /* 0x64 */ ANIMDATA *anim;
    /* 0x68 */ Mtx mtx[4];
    /* 0x128 */ f32 sizeA;
    /* 0x12C */ f32 sizeB;
} M777FX;
extern GXColor lbl_1_rodata_5C4;
extern f32 lbl_1_rodata_62C[3][2][3];
void fn_1_D548(M777FX *fx, Mtx cam);
void fn_1_6998(struct M756HookFx_s *thisP, Mtx *volatile mtx);

extern M756DELEGATE lbl_1_data_224;
void fn_1_11E0(LNODE *list, void (*volatile func)(M725SHOT2 *));
void fn_1_12308(void *ptr);
void *fn_1_1E2C4(void *obj, s16 del);
u8 *fn_1_24740(u8 *thisP, s16 del);
extern u8 lbl_1_data_0[];
extern u8 lbl_1_data_18C[];
ANIMDATA *fn_1_8494(s32 idx);
void fn_1_6260(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_1F7A0(s32 player);
/* Intrusive list accessors. */
/* Intrusive list accessors. */
static inline LNODE *LnFirst1(LNODE *h)
{
    return h->next;
}
static inline LNODE *LnFirst2(LNODE *h)
{
    return LnFirst1(h);
}
/* begin() with a compiled-out assert: the statement before the return gives a result variable plus a call temp. */
static inline LNODE *LnFirstChk(LNODE *h)
{
    ((void)0); // MATCH HACK
    return h->next;
}
static inline LNODE *LnNext(LNODE *n)
{
    return n->next;
}
extern u8 lbl_1_bss_3F8;
extern void *lbl_1_bss_35C;
/* Score panel of the HUD (size 0x28). */
typedef struct M756HPanel_s {
    /* 0x00 */ s16 box; /* MgScoreBox id */
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ f32 val;
    /* 0x0C */ s32 chr; /* character shown in the box */
    /* 0x10 */ s32 value;
    /* 0x14 */ f32 bx;
    /* 0x18 */ f32 by;
    /* 0x1C */ f32 sx;
    /* 0x20 */ f32 sy;
    /* 0x24 */ f32 width;
} M756HPANEL;
typedef struct Hud_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ u8 on;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ M756HPANEL panel[4];
} HUD;
extern s32 lbl_1_data_2EE[];
extern s32 lbl_1_data_2E0[];
void fn_1_DBB4(HUD *hud);
/* Player of this game (list lbl_1_bss_498): node, position at +8, "gone" flag at +0x6A. */
typedef struct M779Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ Vec pos;
    /* 0x14 */ u8 pad14[0x6A - 0x14];
    /* 0x6A */ u8 gone;
    /* 0x6B */ u8 pad6B[0x7C - 0x6B];
    /* 0x7C */ s32 delay; /* frames until the next action */
} M779PLAYER;
/* Assigning a member function pointer copies it through a temporary. */
#define M748_SET_CB(dst, src) \
    do { \
        M748DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
f32 fn_1_360C(f64 a, f64 b);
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
extern f32 lbl_1_rodata_568[4][2];
void fn_1_BE3C(HUD *hud, int idx, u8 wide, f32 x, f32 y, f32 w, f32 h);
void fn_1_19F10(M781GVEC *vp);
/* OS thread plus the stack it runs on (thread.cpp). */
typedef struct M777OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M777OSTHREAD; /* size 0x320 */
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M777Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M777PTMF;
extern void fn_1_12194(void);
/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M777Bound_s {
    /* 0x0 */ M777PTMF mfn;
    /* 0xC */ void *obj;
} M777BOUND;
extern M777GAME *lbl_1_bss_30;
extern void *fn_1_12208(u32 size); /* operator new */
#define GAME_FLAG_BATTLE_MG 0x10010
#define GAME_FLAG_BATTLE_MG 0x10010
s32 fn_1_920(s32 sec);
extern f32 lbl_1_rodata_5FC; /* texture scale divisor */
extern f32 lbl_1_rodata_608; /* texture scale divisor */
extern f32 lbl_1_rodata_5E8;
/* ---- m756 game types (hand written) ---- */
/* Player object (size 0x100), kept in the circular list lbl_1_bss_36C. */
typedef struct M756Ply_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ f32 score;
    /* 0x0C */ u8 out; /* player finished / eliminated */
    /* 0x0D */ u8 top; /* counts for the best score */
    /* 0x0E */ u8 pad0E[2];
    /* 0x10 */ s32 rank;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec goal;
    /* 0x2C */ Vec home;
    /* 0x38 */ Vec prev;
    /* 0x44 */ M756DELEGATE state;
    /* 0x50 */ u8 pad50[4];
    /* 0x54 */ s32 idx;
    /* 0x58 */ s32 charNo;
    /* 0x5C */ s32 curMot;
    /* 0x60 */ s32 teamVal;
    /* 0x64 */ M756MODELREC model;
    /* 0x66 */ M756MODELREC face;
    /* 0x68 */ M756MODELREC rec68;
    /* 0x6A */ M756MODELREC rec6A;
    /* 0x6C */ u8 flag6C;
    /* 0x6D */ u8 pad6D[0x70 - 0x6D];
    /* 0x70 */ f32 motTime; /* frame of the flight motion shown (1 = nose up, 10 = level, 20 = nose down) */
    /* 0x74 */ s32 unk74;
    /* 0x78 */ s32 unk78;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ u8 unk80;
    /* 0x81 */ u8 pad81[3];
    /* 0x84 */ f32 unk84;
    /* 0x88 */ f32 unk88;
    /* 0x8C */ f32 unk8C;
    /* 0x90 */ f32 unk90;
    /* 0x94 */ u8 pad94[4];
    /* 0x98 */ f32 unk98;
    /* 0x9C */ u8 pad9C[4];
    /* 0xA0 */ f64 unkA0;
    /* 0xA8 */ f64 unkA8;
    /* 0xB0 */ f64 unkB0;
    /* 0xB8 */ f64 unkB8;
    /* 0xC0 */ Vec move; /* velocity per frame */
    /* 0xCC */ u8 padCC;
    /* 0xCD */ u8 unkCD;
    /* 0xCE */ u8 padCE[0xD0 - 0xCE];
    /* 0xD0 */ f32 unkD0;
    /* 0xD4 */ f32 unkD4;
    /* 0xD8 */ f32 unkD8;
    /* 0xDC */ f32 unkDC;
    /* 0xE0 */ f32 unkE0;
    /* 0xE4 */ f32 unkE4;
    /* 0xE8 */ f32 unkE8;
    /* 0xEC */ f32 unkEC;
    /* 0xF0 */ M756S16VEC motions;
    /* 0xFC */ u8 padFC[4];
} M756PLY; /* size 0x100 */
M756PLY *fn_1_87D0(M756PLY *thisP, s16 del);
void fn_1_9F50(M756PLY *thisP);
void fn_1_A3E8(M756PLY *thisP);
s32 fn_1_AACC(M756PLY *thisP, f32 *stick);
void fn_1_A118(M756PLY *thisP);
f32 fn_1_B434(M756PLY *thisP);
void fn_1_B4F8(M756PLY *thisP, f32 *out);
void fn_1_B288(M756PLY *thisP);
/* COM tuning tables by difficulty. */
extern f32 lbl_1_rodata_4A0[4];
extern f32 lbl_1_rodata_4B0[4];
extern f32 lbl_1_rodata_4C0[4];
extern f32 lbl_1_rodata_4D0[4];
extern f32 lbl_1_rodata_4E0[4];
extern LNODE lbl_1_bss_36C;
extern M756DELEGATE lbl_1_data_2D0;
extern M756DELEGATE lbl_1_data_318;
extern M756DELEGATE lbl_1_data_33C;
/* Screen capture effect (0x130 bytes): list node, vtable, the hook model, a 320x240 RGB565 capture buffer and its texture,
   a 128x128 texture, the sprite and four matrices. */
typedef struct M756Cap_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ M756MODELREC hook;
    /* 0x12 */ u8 pad12[0x14 - 0x12];
    /* 0x14 */ GXTexObj tex;
    /* 0x34 */ GXTexObj tex2;
    /* 0x54 */ M756VEC buf;
    /* 0x60 */ void *texData;
    /* 0x64 */ ANIMDATA *anim;
    /* 0x68 */ Mtx mtx[4];
    /* 0x128 */ f32 f128;
    /* 0x12C */ f32 f12C;
} M756CAPTEX;
extern char lbl_1_data_438[];
extern char lbl_1_data_43C[];
M777FX *fn_1_CB70(M777FX *thisP);
M756CAPTEX *fn_1_CEA0(M756CAPTEX *thisP, s16 del);

/* Game helper prototypes (bodies live in the sections below / still to be written). */
struct M756Disp_s *fn_1_C50C(struct M756Disp_s *thisP, s32 value, u8 wide);
M756PLY *fn_1_82C4(M756PLY *thisP, s32 i);
extern s32 lbl_1_bss_8;
/* Phase-mask listener fields used by the small phase handlers. */
typedef struct M756Phase_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
    /* 0x10 */ u8 flag;
} M756PHASE;
extern char *lbl_1_data_118[];
extern u8 lbl_1_bss_228[];
extern u8 lbl_1_bss_2C0[];
/* Spinning prop: position, rotation (degrees), angular speed and its model at +0x2C. */
typedef struct M756Tilt_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec rot;
    /* 0x20 */ Vec spin;
    /* 0x2C */ M756MODELREC model;
    /* 0x2E */ u8 pad2E[6];
} M756TILT; /* size 0x34 (OpNew(0x34) in fn_1_7114) */
/* Spinning prop set: a list node with a vtable and seven models (0x860000 + n data ids). */
typedef struct M756TiltSet_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ M756MODELREC part[7]; /* part[3] is the prop model (0x860013) */
} M756TILTSET; /* size 0x20 */
extern u8 lbl_1_data_2B8[];
M756TILTSET *fn_1_7114(M756TILTSET *thisP);
M756TILTSET *fn_1_7464(M756TILTSET *thisP, s16 del);
/* Camera object (size 0xB8): list node, vtable, base pointer at +0x10 for the view singleton, a shadow caster and the look. */
typedef struct M756Cam_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 pad10[0x34 - 0x10];
    /* 0x34 */ s32 unk34;
    /* 0x38 */ M756DELEGATE state;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s16 unk48;
    /* 0x4A */ u8 pad4A[2];
    /* 0x4C */ void *shadow;
    /* 0x50 */ s32 focusIdx; /* player the camera follows */
    /* 0x54 */ s32 blend; /* frames left of the focus change blend */
    /* 0x58 */ Vec from; /* focus when the blend started */
    /* 0x64 */ Vec focus;
    /* 0x70 */ f32 bounds[8]; /* +-1200, +-1200 pairs then four 700s */
    /* 0x90 */ M756LOOK look;
    /* 0xB4 */ u8 padB4[4];
} M756CAM;
extern M756DELEGATE lbl_1_data_218;
s32 fn_1_120C0();
void fn_1_50A0(M756CAM *thisP);
void fn_1_4430(M756CAM *thisP, Vec *pos, u8 *out);
extern f32 lbl_1_bss_2A8; /* bounds step per frame */
extern s8 lbl_1_bss_2AC; /* lbl_1_bss_2A8 is set */
void fn_1_5574(M756CAM *thisP);
void fn_1_22E78(void *s, void *src, u16 mask);
extern Vec lbl_1_rodata_114;
extern M756POSE lbl_1_rodata_F8;
void *fn_1_229B4(void *s, u16 camBit, Vec *dir, f32 fovDeg);
M756CAM *fn_1_40D4(M756CAM *thisP);
/* Kuribo enemy object: state delegate at +8, model at +0x18, joint index and its world position. */
typedef struct M756Kuribo_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756DELEGATE state;
    /* 0x14 */ s32 curMot;
    /* 0x18 */ M756MODELREC model;
    /* 0x1A */ s16 hook; /* draw hook model */
    /* 0x1C */ s32 joint;
    /* 0x20 */ Vec pos;
    /* 0x2C */ s32 frame;
    /* 0x30 */ s32 timer; /* frames to the next decision */
} M756KURIBO;
extern M756DELEGATE lbl_1_data_150;
extern M756DELEGATE lbl_1_data_15C;
extern M756DELEGATE lbl_1_data_168;
extern M756DELEGATE lbl_1_data_174;
extern M756DELEGATE lbl_1_data_180;
static inline s16 KuriboModel(M756KURIBO *k)
{
    return k->model.model;
}
/* Stage object kept in lbl_1_bss_C (made by fn_1_18CC, size 0x20). */
typedef struct M756Stage_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
    /* 0x10 */ M756S16VEC motions;
    /* 0x1C */ M756MODELREC kuribo; /* source model of the kuribos */
    /* 0x1E */ M756MODELREC stageMdl; /* stage model with the kuribo joints */
} M756STAGE;
extern char *lbl_1_data_E0[14]; /* stage joint names */
extern Vec lbl_1_bss_60[];
M756STAGE *fn_1_18CC(M756STAGE *thisP);
static inline s16 ModelRecId(M756MODELREC *r)
{
    return (s16)(s32)r->model;
}
struct M756Kuribo_s *fn_1_1F64(struct M756Kuribo_s *thisP, M756MODELREC *volatile src, s32 volatile joint);
/* Model holder with a node (models destroyed first). */
typedef struct M756ModelObj_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756MODELREC model;
} M756MOBJ;
/* Prop object (size 0x4C): state delegate, position at +0x14, spin at +0x20, model at +0x2C, yaw at +0x30 and speed. */
typedef struct M756Prop_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756DELEGATE state;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec spin; /* degrees per frame (x and z random, y zero) */
    /* 0x2C */ M756MODELREC model;
    /* 0x2E */ u8 pad2E[2];
    /* 0x30 */ f32 yaw;
    /* 0x34 */ f32 speed;
    /* 0x38 */ f32 f38; /* 1.5 + random */
    /* 0x3C */ s32 timer; /* frames */
    /* 0x40 */ s32 unk40;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 f48; /* 0.1 * step + step * random, step = 60 / frames(1) */
} M756PROP;
/* Prop set: list node, vtable, one model at +0x10 (the set's own model). */
typedef struct M756PropSet_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ M756MODELREC model;
    /* 0x12 */ u8 pad12[2];
} M756PROPSET; /* size 0x14 */
struct M756Clouds_s;
struct M756Clouds_s *fn_1_9E0(struct M756Clouds_s *thisP);
M756PROP *fn_1_CF0(M756PROP *thisP, M756MODELREC *volatile src, Vec *pos);
static inline LNODE *LnLast1(LNODE *h)
{
    return h->prev;
}
static inline LNODE *LnLast2(LNODE *h)
{
    return LnLast1(h);
}
static inline LNODE *LnLast3(LNODE *h)
{
    return LnLast2(h);
}
extern LNODE lbl_1_bss_330;
extern LNODE lbl_1_bss_344;
/* HUD object (size 0xB4): four panels from +0x14. */
typedef struct M756Hud_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 flags;
    /* 0x10 */ u8 on;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ M756HPANEL panel[4];
} M756HUD;
/* Falling prop: model id at +8, position at +0xC and velocity at +0x18. */
typedef struct M756Drop_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
} M756DROP;
/* Best-score display (size 0x30): value shown with a pulsing scale. */
typedef struct M756Disp_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 on;
    /* 0x11 */ u8 wide; /* wider label (the 0x860026 sprite) */
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 value;
    /* 0x18 */ u8 grow; /* scale direction */
    /* 0x19 */ u8 pad19[3];
    /* 0x1C */ f32 scale;
    /* 0x20 */ ANIMDATA *anim[2];
    /* 0x28 */ s16 grp;
    /* 0x2A */ s16 spr;
    /* 0x2C */ MGSCORE *score;
} M756DISP;
/* Fading prop: model record at +8, elapsed/total time and alpha. */
typedef struct M756Fade_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756MODELREC model;
    /* 0x0A */ u8 pad0A[0xE];
    /* 0x18 */ f32 cur;
    /* 0x1C */ f32 total;
    /* 0x20 */ s32 frame;
    /* 0x24 */ s32 alpha;
} M756FADE;
M725GAME *fn_1_21C();
extern void fn_1_1E3CC();
/* Camera-like object with a joint motion vector at +0x10 and its model at +0x1C. */
typedef struct M756Rig_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ M756S16VEC motions;
    /* 0x1C */ s16 model;
    /* 0x1E */ u8 pad1E[0x48 - 0x1E];
    /* 0x48 */ s16 cam;
} M756RIG;
extern f64 lbl_1_bss_50;
extern s8 lbl_1_bss_58;
/* Wall decoration listener: phase mask at +0xC and six model records from +0x12. */
typedef struct M756Walls_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
    /* 0x10 */ u8 pad10[2];
    /* 0x12 */ M756MODELREC m12;
    /* 0x14 */ M756MODELREC m14;
    /* 0x16 */ M756MODELREC m16;
    /* 0x18 */ M756MODELREC m18;
    /* 0x1A */ M756MODELREC m1A;
    /* 0x1C */ M756MODELREC m1C;
} M756WALLS;
extern s32 lbl_1_bss_350;
extern s32 lbl_1_bss_354;
extern s32 lbl_1_bss_358;
extern void *lbl_1_bss_360[3];
extern M756DELEGATE lbl_1_data_30C;
/* Sprite holder (size 0x1C): listed object with three locked animations behind a secondary base at +0x10. */
typedef struct M756Anims_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ ANIMDATA *anim[3];
} M756ANIMS;
extern s32 lbl_1_rodata_1C8[3];
extern u8 lbl_1_data_2A0[];
extern M756ANIMS *lbl_1_bss_1C;
f32 fn_1_0(f64 a, f64 b);
f32 fn_1_B8(f32 a, f32 b, f32 limit);
void Game_Update(M756GAME *thisP);
u8 Game_IsOver(M756GAME *thisP);
void fn_1_864(void);
void Game_Exit(void);
void GameShell_InitTimes(void);
f64 SecToFramesF(f64 sec);
s32 SecToFrames(s32 sec);
M756MODELREC *fn_1_B84(M756MODELREC *r, s16 del);
typedef struct Spawner_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ M748MODELREC model; /* template model copied into each debris */
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 timer;
} SPAWNER;

SPAWNER * fn_1_BE4(SPAWNER *thisP, s16 del);
void fn_1_CA8(void);
void fn_1_CC8(M725FIELD *thisP, s32 phase);
void *fn_1_E9C(M756VEC *v, s16 del);
void fn_1_FE0(void);
M756VIEW *fn_1_1624(M756VIEW *thisP, s16 del);
void *fn_1_1680(void *obj, s16 del);
void *fn_1_16EC(M756VEC *v, s16 del);
void fn_1_1744(void);
f32 SecToFramesF32(f32 sec);
void fn_1_175C();
void fn_1_17BC();
void fn_1_181C(void);
void *fn_1_1874(M756VEC *v, s16 del);
M756INTVEC *fn_1_1BC0(M756INTVEC *thisP, s16 del);
M756INTVEC *fn_1_1C54(M756INTVEC *thisP, s16 del);
void fn_1_1EBC(void);
void fn_1_1F3C(M725FIELD *thisP, s32 phase);
void *fn_1_2120(M756VEC *v, s16 del);
void fn_1_22F8(void);
void fn_1_3550(HU3D_MODEL *model, Mtx *volatile mtx);
void fn_1_3598(GXTexObj *obj, Mtx *mtx);
struct M756Fan_s;
void fn_1_35C8(struct M756Fan_s *thisP, Mtx *volatile mtx);
M756INTVEC *fn_1_3854(M756INTVEC *thisP, s16 del);
s16 *fn_1_38D8(M756S16VEC *thisP, u32 idx);
void fn_1_3950(M756S16VEC *v, u16 *pos, u32 n, u16 *val);
void fn_1_3D00(M756S16VEC *v, u32 n);
M756VIEW *fn_1_3E28(M756VIEW *thisP, s16 del);
void fn_1_3E84();
void fn_1_3EE4();
void fn_1_3F44(void);
void *fn_1_3F9C(M756VEC *v, s16 del);
void ObjectSetup();
void fn_1_4054(void);
M725CAMERA *fn_1_4298(M725CAMERA *thisP, s16 del);
M756INTVEC *fn_1_4A20(M756INTVEC *thisP, s16 del);
M756INTVEC *fn_1_4AB4(M756INTVEC *thisP, s16 del);
void fn_1_5438(void);
void fn_1_543C(M725CAMERA *thisP, s32 phase);
void fn_1_5740(M725CAMERA *thisP);
M756VIEW *fn_1_5778(M756VIEW *thisP, s16 del);
M756INTVEC *fn_1_57D4(M756INTVEC *thisP, s16 del);
void VecInsert(void *vp, void *posp, s32 n, void *valp);
void fn_1_5C6C(void);
ANIMDATA *fn_1_5E24(s32 idx);
void fn_1_5E5C(M725LISTENER *thisP, s32 phase);
void fn_1_5E74(void);
void *fn_1_5FC4(M756VEC *v, s16 del);
M725FX *fn_1_601C(M725FX *thisP, s16 del);
void fn_1_6084(void);
void fn_1_6154();
void *fn_1_6628(M756VEC *v, s16 del);
void fn_1_6704(HU3DMODEL *model, Mtx *mtx);
void fn_1_6834();
void fn_1_6864(M756FADE *thisP);
M756VIEW *fn_1_6DC4(M756VIEW *thisP, s16 del);
void fn_1_6E20();
void fn_1_6E80();
void *fn_1_6F70(M756VEC *v, s16 del);
void fn_1_6FC8();
void *fn_1_70BC(M756VEC *v, s16 del);
void fn_1_75FC(void);
void *fn_1_7A78(M756VEC *v, s16 del);
void fn_1_7BBC(void);
void fn_1_7BEC(OMOBJ *obj);
M756VIEW *fn_1_7DD8(M756VIEW *thisP, s16 del);
void fn_1_7E34();
void fn_1_7E94();
void fn_1_7EF4(void);
void *fn_1_7F4C(M756VEC *v, s16 del);
f32 fn_1_7FA4(f64 a, f64 b);
f64 fn_1_805C(f64 a, f64 b, f64 limit);
void fn_1_8220(void);
void fn_1_8998(void);
void fn_1_91F8(M756PLY *thisP);
void fn_1_923C(M756PLY *thisP);
void fn_1_926C(M756PLY *thisP);
void fn_1_9C6C(M756CTRL *thisP);
void *fn_1_BB78(M756VEC *v, s16 del);
void fn_1_BBD0(void);
void *fn_1_BC5C(M756VEC *v, s16 del);
void fn_1_BCB4();
void fn_1_BD14();
void fn_1_C9F4(M725FIELD *thisP, s32 phase);
CAM *fn_1_CA1C(CAM *thisP, s16 del);
M756VIEW *fn_1_CAB8(M756VIEW *thisP, s16 del);
M756VIEW *fn_1_CB14(M756VIEW *thisP, s16 del);
M756INTVEC *fn_1_CD80(M756INTVEC *thisP, s16 del);
M756INTVEC *fn_1_CE14(M756INTVEC *thisP, s16 del);
void fn_1_CFBC(M725LISTENER *thisP, s32 phase);
void fn_1_CFD4(Vec *position, f32 *farPlane);
void fn_1_D2FC(HU3D_MODEL *model, Mtx mtx);
void fn_1_D4F8(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord);
M756INTVEC *fn_1_DB8C(M756INTVEC *thisP, s16 del);
void fn_1_DC10(M777VEC *v, u32 n, void *valp);
M756VIEW *fn_1_DD08(M756VIEW *thisP, s16 del);
HU3D_CAMERA *fn_1_DD64(u16 mask);
M756SNDVIEW *fn_1_DDC8(u16 mask);
f32 fn_1_DE2C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M756SNDVIEW *view);
s32 fn_1_DF80(f32 dist);
s16 fn_1_E074(f32 *x, s32 *range);
s32 fn_1_E164(s32 id);
void fn_1_E18C(s32 id);
void fn_1_E1B4(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_E1E0(void);
void fn_1_E1E4(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_E244(s32 layout);
s32 fn_1_E66C(u16 mask, Vec *pos);
s16 fn_1_E7F0(u16 mask, Vec *pos);
void fn_1_EA88(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_EE68(u16 mask, s32 id, Vec *pos);
void fn_1_F128(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_F3F0(u16 mask, s32 id, Vec *pos);
void fn_1_F7E8(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_FBE8(u16 mask, s32 id, Vec *pos);
void fn_1_FEB8(u16 mask, s32 id, Vec *pos);
s32 fn_1_10178(u16 mask, s32 id, Vec *pos);
void fn_1_10318(u16 mask, s32 charNo, Vec *pos);
void fn_1_104B0(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_108FC(s32 id, s16 pitch);
void fn_1_10934(void);
SPRCACHE *fn_1_109B4(SPRCACHE *m, s16 del);
void fn_1_10A38(void);
ANIMDATA *fn_1_10AD4(s32 id);
void fn_1_10B94(void);
void fn_1_10C14(void);
void fn_1_10CB0(s32 *ids, s32 volatile count);
ANIMDATA *fn_1_10DA0(s32 id);
void fn_1_10E7C(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_10FC4(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_11040();
SPRNODE *fn_1_11168(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_11274(SPRCACHE *m, SPRNODE *n);
void *fn_1_116D4(SPRCACHE *m);
void *fn_1_116DC(void *a);
void fn_1_116E0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_11720(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_11888(SPRNODE *x, SPRNODE *root);
void fn_1_11CC8(SPRNODE *x, SPRNODE **root);
void fn_1_11D90(SPRNODE *x, SPRNODE **root);
M756VIEW *fn_1_11E58(M756VIEW *thisP, s16 del);
void fn_1_11EB4(void *a);
void fn_1_11EB8(void *a);
void fn_1_11EBC(void *alloc, void *p, s32 n);
void fn_1_11EE4(void *alloc, void *p);
void *fn_1_11EE8(s32 size);
void fn_1_11F6C(void);
void fn_1_12038(void *object, void *dtor, void **regmem);
void fn_1_12060(void);
M756DELEGATE *fn_1_121E4(s32 adj, M756DELEGATE *src, M756DELEGATE *dst);
void *OpNew();
void *fn_1_12288(u32 size);
void OpDelete();
void fn_1_1236C(void *ptr);
void *fn_1_123D0(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_12464(void *mem, s32 size);
void fn_1_124B4(OPHEAP *h, void *p);
void fn_1_12598(OPHEAP *h, HEAPBLK *blk);
void fn_1_125DC(OPHEAP *h, void *base0, s32 size);
void *fn_1_12654(OPHEAP *h, u32 n);
HEAPBLK *fn_1_126BC(OPHEAP *h, s32 size);
void fn_1_12714(M756LOOK *look, f32 pitch, f32 yaw);
void fn_1_127D8(M756LOOK *look, f32 pitch);
void fn_1_12A30(M756LOOK *look, f32 roll);
void fn_1_12A9C(M756LOOK *look);
void fn_1_12AF8(M756LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_12BA0(M756LOOK *look, Mtx m);
void fn_1_12BF4(M756LOOK *look, Vec *v);
void fn_1_12C5C(M756LOOK *look, Vec *d);
void fn_1_12CB0(void *p);
void fn_1_12D44(M756LOOK *look, Vec *pos);
void fn_1_12DB0(M756LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_12E68(M756CAMENT *e, u16 bit);
void fn_1_12EA8(M756CAMENT *e, u16 bit);
void fn_1_12EE8(M756LOOK *look);
f32 fn_1_12F20(M756LOOK *look, void *b, M756VEC *list);
M756SOLVE *fn_1_12FEC(M756SOLVE *s, s16 del);
M756INTVEC *fn_1_130B8(M756INTVEC *thisP, s16 del);
M756INTVEC *fn_1_1314C(M756INTVEC *thisP, s16 del);
f32 fn_1_131D8(M756LOOK *look, void *b, void *target);
void fn_1_13314(M756SOLVE *s, M756LOOK *look, void *b, M756VEC *arr);
s32 fn_1_133A4(M756SOLVE *s, M756LOOK *look, M756VEC *arr);
void fn_1_1356C(M756SOLVE *s, void *b);
void fn_1_1370C(M756SOLVE *s);
void fn_1_139E4(M756SOLVE *s);
void fn_1_13AB8(M756SOLVE *s, void *b);
void fn_1_13DC8(M756SOLVE *s, M756LOOK *look);
void fn_1_13E90(M756VPORT *v);
void fn_1_13F24(M756VPORT *v, u16 bit);
void fn_1_13F9C(M756VPORT *v, u16 bit);
void *fn_1_13FF4(M756VEC *v, s16 del);
void *fn_1_14054(M756VEC *v, s16 del);
void fn_1_140AC(M756VEC *v, u32 n, s32 *valp);
void fn_1_141A4(M756VEC *v, u32 n);
void fn_1_142D8(M756VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_148CC(M756VEC *v, u32 n);
void fn_1_14AF0(M756VEC *v);
M756VEC *fn_1_14B4C(M756VEC *v, s16 del);
void fn_1_14BF0(M756LOOK *look, M756POSE *pose);
void fn_1_14C90(M756LOOK *look, M756POSE *pose);
void fn_1_14CF4(M756LOOK *out, M756POSE *a, M756POSE *b, f32 t);
void fn_1_14E04(M756LOOK *out, M756LOOK *a, M756LOOK *b, f32 t);
M777FOCUS *fn_1_14F74(M777FOCUS *p, s32 v);
M777FOCUS *fn_1_14FEC(M777FOCUS *p, M777FOCUS *src);
M777FOCUS *fn_1_15030(M777FOCUS *p, Vec *pos, s32 v);
M777FOCUS *fn_1_150C4(M777FOCUS *p, Vec *pos, s32 v);
void fn_1_15160(M777FOCUS *dst, M777FOCUS *src);
void fn_1_151C8(f32 *dst, f32 *src);
void fn_1_151EC(f32 *dst, f32 *src);
void *fn_1_15208(void *p, s16 del);
void fn_1_1525C(M777VEC *list, s32 idx);
void fn_1_1531C(M777VEC *list, s32 idx);
void fn_1_153DC(u8 *p);
void fn_1_153FC(M777FOCUS *p);
void fn_1_15438(M777FLAGS *p, u32 v);
void fn_1_15448(M777FLAGS *p);
void fn_1_1545C(M777FLAGS *p);
void fn_1_15470(M777FLAGS *p);
void fn_1_15484(M777FLAGS *p);
M756CAMMOTION *fn_1_15498(M756CAMMOTION *thisP, s32 dataNum, u16 bit);
M756CAMMOTION *fn_1_15530(M756CAMMOTION *thisP, s16 del);
void fn_1_155C0(M756CAMMOTION *thisP, u16 bit);
void fn_1_1564C(M756CAMMOTION *thisP, u16 bit);
void fn_1_156A8(M756CAMMOTION *thisP);
s32 fn_1_156FC(M756CAMMOTION *thisP);
f32 fn_1_15730(M756CAMMOTION *thisP);
void fn_1_157A8(M756CAMMOTION *thisP);
M756MODELREC *fn_1_15818(M756MODELREC *thisP, s16 del);
void fn_1_15870(void);
void fn_1_15874(void);
void *fn_1_15878(void *p);
void fn_1_158DC(M756LOOK *look, s32 a, s32 b);
void fn_1_158E0(M756LOOK *dst, M756LOOK *src);
void *fn_1_15940(struct M756EvHub_s *p);
void *fn_1_159F8(void *p, s16 del);
void *fn_1_15A60(M756VEC *v, s16 del);
void *fn_1_15AC0(M756VEC *v, s16 del);
SPRCACHE *fn_1_15B18(SPRCACHE *m, s16 del);
u8 *fn_1_15B9C(u8 *p, s16 del);
void fn_1_15C68(EVMAP *m, s32 key, M756FUNCTOR *f);
EVPAIR *fn_1_15E14(EVPAIR *p, s16 del);
EVPAIR *fn_1_15EA8(EVPAIR *p, s16 del);
void fn_1_15F3C(EVMAP *m, M756FUNCTOR *f);
void *fn_1_15FCC(void *self);
void *fn_1_160A0(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_16274(M756EVHUB *hub, M756EVMSG *msg);
s32 fn_1_1643C(M781FUNCTOR *volatile f, void *volatile arg);
void fn_1_1647C(M781QMSG *msg, f32 delay);
void fn_1_166F8(void *p);
void *fn_1_16714(void *p, s16 del);
void fn_1_16800(void *f, s32 key);
void fn_1_16854(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_16B18(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_16DD0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_16E4C(SPRCACHE *m, s16 del);
u8 fn_1_16EC8(FNSET *s, M756FUNCTOR **key);
EVNODE **fn_1_16F64(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_17070(void *itp);
void fn_1_17128();
void *fn_1_178F0(void *p);
void *fn_1_178F8(void *p);
void *fn_1_178FC(void *p);
void *fn_1_17904(void *p);
EVINS *fn_1_17908(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_17A5C(void *pv, u8 *a, u8 *b);
void fn_1_17A9C();
FNINS *fn_1_17EFC();
FNSET *fn_1_18038(FNSET *dst, FNSET *src);
void fn_1_1813C(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_1817C();
EVNODE *fn_1_18264(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_183A4(FNSET *s, FNNODE *parent, u8 left, u8 upd, M756FUNCTOR **key);
FNNODE *fn_1_184F0();
void fn_1_18BE0(u32 *p, u8 red);
void fn_1_18C0C(FNNODE *n, u8 red);
u8 fn_1_18C38(FNNODE *n);
void fn_1_18C68(u32 *p, u32 v);
void fn_1_18C7C(FNSET *s, FNNODE **it);
void fn_1_18DB8(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_19B98(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_19BF0(void *sv, s16 del);
M756VIEW *fn_1_19C74(M756VIEW *thisP, s16 del);
void *fn_1_19CD0(void **thisP, s16 del);
f32 fn_1_19D28(f32 x);
void fn_1_19D40(void *p);
void fn_1_19D44(void *p);
void *fn_1_19D48(void *p);
void fn_1_19D4C(void *p);
void fn_1_19D50(void *p);
void fn_1_19D54(void *alloc, void *p, s32 n);
void fn_1_19D7C(void *alloc, void *p);
void fn_1_19D80(void *alloc, void *p, s32 n);
void fn_1_19DA8(void *alloc, void *elem);
void fn_1_19DD4(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_19E28(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_19E74(FNSET *dst, FNSET *src);
void fn_1_19EB0(void *alloc, s32 *dst, s32 *src);
void *fn_1_19EE4(void *alloc, u32 n, void *hint);
M756VEC *fn_1_19F48(M756VEC *v, s16 del);
void fn_1_19FD4();
void fn_1_1A030(M756VEC *qv, M756QENT *first, M756QENT *last, u8 *a);
void fn_1_1A1B0(M781GVEC *v, M781QENT *volatile pos, s32 nn, M781QENT *val);
void fn_1_1A8B4(M756VEC *qv);
void fn_1_1A938(M781PQ *q, M781QENT *ent);
struct M756PQ_s *fn_1_1A9CC(struct M756PQ_s *v, u8 *volatile cmp, struct M756PQ_s *src);
void fn_1_1AAB0(M781QENT *first, M781QENT *last, u8 *cmp);
void fn_1_1ABD8(M756QENT *first, M756QENT *last, u8 *cmp);
void fn_1_1ACFC(M756QENT *first, M756QENT *last, u8 *cmp);
void fn_1_1AE84(M756QENT *first, s32 len, s32 hole, M756QENT *val, u8 *cmp);
void *fn_1_1AF70(s32 size, void *p);
void fn_1_1AF78(char *msg);
void *fn_1_1AFB4(void *obj, s32 type);
void *fn_1_1B038(M756VEC *v, s16 del);
void *fn_1_1B090(void *obj, s16 del);
struct M756Reg_s *fn_1_1B0FC(struct M756Reg_s *thisP);
SPRCACHE *fn_1_1B188(SPRCACHE *m, s16 del);
void *fn_1_1B20C(void *obj, s16 del);
void fn_1_1B438(M756REG *reg, M756OBJ *obj);
void fn_1_1B520(M756OBJ *volatile obj);
void fn_1_1B554(M756REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_1B870(s32 key, void (*fn)(void));
void fn_1_1B978(s32 key, void (*fn)(void));
LNODE *fn_1_1BA80(s32 key);
s32 fn_1_1BB0C(s32 key);
void fn_1_1BC00(s32 key, M781INTVEC *out);
SPRCACHE *fn_1_1BD30(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1BDAC(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1BE30(SPRCACHE *m, s16 del);
void fn_1_1BEAC();
REGPAIR *fn_1_1BFB8(REGMAP *m, s32 *key);
u8 fn_1_1C0E0(REGMAP *m, s32 *key);
void fn_1_1C224();
void fn_1_1C330();
void *fn_1_1C790(SPRCACHE *m);
void *fn_1_1C798(void *a);
REGINS *fn_1_1C79C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1C8F0(REGMAP *m, u8 *cmp, u8 *cmp2);
void fn_1_1C930();
void *fn_1_1CD90(SPRCACHE *m);
void *fn_1_1CD98(void *a);
REGINS *fn_1_1CD9C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1CEF0(REGMAP *m, u8 *a, u8 *b);
REGNODE *fn_1_1CF30(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
REGNODE *fn_1_1D098(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_1D200(REGMAP *m, REGNODE **it);
M756VIEW *fn_1_1D33C(M756VIEW *thisP, s16 del);
void fn_1_1D398();
void *fn_1_1D488(M756VEC *v, s16 del);
void fn_1_1D4E0(void *a);
void fn_1_1D4E4(void *a);
void fn_1_1D4E8(void *a);
void fn_1_1D4EC(void *a);
void fn_1_1D4F0(void *alloc, void *p, s32 n);
void fn_1_1D518(void *alloc, void *p);
void fn_1_1D51C(void *alloc, void *p, s32 n);
void fn_1_1D544(void *alloc, void *p);
void fn_1_1D548();
void *fn_1_1D554(LNODE *n, s16 del);
#define fn_1_1D554(p, d) fn_1_1D554((LNODE *)(p), (d))
void fn_1_1D5B8();
void fn_1_1D5DC(LNODE *n, LNODE *pos);
void fn_1_1D60C();
void fn_1_1D63C();
void fn_1_1D6C4(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1D77C(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_1DE24(LSN *a);
LSN *fn_1_1DE78(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_1DF24(s32 bit);
u8 fn_1_1DFBC(void);
void fn_1_1E048(void);
void fn_1_1E0B8(void);
s32 fn_1_1E180(void);
void fn_1_1E190(void);
void *fn_1_1E1E8(M756VEC *v, s16 del);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void GameShell_SetNoFade(void);
void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);
void GameShell_WinnerAdd(s32 player);
s32 GameShell_IsWinner(s32 player);
void GameShell_MesStart(void);
void GameShell_MesFinish(void);
u8 fn_1_1E880(void);
void GameShell_ShowResult(void);
void GameShell_ShowRecord(s32 record);
void WipeFadeIn(void);
void WipeFadeOut(void);
void GameShell_Finish(void);
void fn_1_1EBD8(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
M756VIEW *fn_1_1EC9C(M756VIEW *thisP, s16 del);
void fn_1_1ECF8(void);
void fn_1_1ED78(void);
void fn_1_1ED7C(M756MODELREC *thisP);
M756MODELREC *fn_1_1EDF8(M756MODELREC *thisP, void *data);
M756MODELREC *fn_1_1EE94(M756MODELREC *thisP, s32 dataNum);
void fn_1_1EED8(M756MODELREC *thisP, s32 dataNum);
M756MODELREC *fn_1_1EF78(M756MODELREC *thisP, void *data);
s32 fn_1_1F014(s32 n);
M756MODELREC *fn_1_1F080(M756MODELREC *thisP, s32 charNo, s32 kind);
M756MODELREC *fn_1_1F194(M756MODELREC *thisP, M756MODELREC *volatile src);
M756MODELREC *fn_1_1F244(M756MODELREC *thisP, M756MODELREC *src);
s16 fn_1_1F2F8(M756MODELREC *thisP, s16 id);
void fn_1_1F340(M756MODELREC *thisP, s32 attr);
void fn_1_1F378(M756MODELREC *thisP, s32 attr);
u32 fn_1_1F3B0(M756MODELREC *thisP);
void fn_1_1F3E4(M756MODELREC *thisP, f32 *src);
void fn_1_1F460(M756MODELREC *thisP, Vec *v);
Vec *fn_1_1F4A8(M756MODELREC *thisP, Vec *v);
void fn_1_1F4F0(M756MODELREC *thisP, Vec *v);
Vec *fn_1_1F538(M756MODELREC *thisP, Vec *v);
void fn_1_1F580(M756MODELREC *thisP, f32 y);
f32 fn_1_1F5D0(M756MODELREC *thisP);
void fn_1_1F60C(M756MODELREC *thisP, Vec *v);
void fn_1_1F654(M756MODELREC *thisP, f32 s);
void fn_1_1F69C(M756MODELREC *thisP, f32 lvl);
void fn_1_1F6D4(M756MODELREC *thisP, s16 layer);
void fn_1_9334(M756PLY *p)
{
    Vec rot = { 0.0f, 0.0f, 0.0f };
    f32 fade;

    rot.x = p->unk8C;
    rot.y = p->unk84;
    if (p->flag6C != 0) {
        p->home.x = p->pos.x;
        p->home.y = p->pos.y;
        p->home.z = p->pos.z;
        fn_1_1F4F0(&p->model, &rot);
        fn_1_1F460(&p->model, &p->pos);
        if (p->pos.y > 0.0f) {
            fn_1_1F6D4(&p->model, 6);
            fn_1_1F6D4(&p->face, 6);
        } else {
            fn_1_1F6D4(&p->model, 2);
            fn_1_1F6D4(&p->face, 2);
        }
    } else {
        fn_1_1F4F0(&p->face, &rot);
        fn_1_1F460(&p->face, &p->pos);
        p->home.x = p->goal.x;
        p->home.y = p->goal.y;
        p->home.z = p->goal.z;
        {
            Vec rot2 = { 0.0f, 0.0f, 0.0f };

            rot2.x = p->unk90;
            rot2.y = p->unk88;
            fn_1_1F4F0(&p->model, &rot2);
        }
        fn_1_1F460(&p->model, &p->goal);
        fn_1_1F6D4(&p->model, 2);
        fn_1_1F6D4(&p->face, 2);
    }
    fade = 100.0f + p->pos.y;
    if (fade > 0.0f) {
        fade = 1.0f;
    } else {
        fade = (75.0f + fade) / 75.0f;
        if (fade < 0.0f) {
            fn_1_1F340(&p->rec68, 1);
            return;
        }
    }
    fn_1_1F69C(&p->rec68, fade);
    {
        Vec shadow = p->pos;

        shadow.y = -5.0f;
        fn_1_1F460(&p->rec68, &shadow);
        {
            Vec scale = { 1.0f, 1.0f, 0.0f };

            scale.z = cos(3.141592653589793 * p->unk8C / 180.0);
            fn_1_1F60C(&p->rec68, &scale);
        }
    }
}
void fn_1_1F70C(M756MODELREC *thisP, u16 bit);
u8 fn_1_1F744(M756MODELREC *thisP, u16 bit);
void fn_1_1F790(M756MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_1F7F8(M756MODELREC *thisP, u8 dynamicF);
void fn_1_1F83C(M756MODELREC *thisP, Vec *v);
void fn_1_1F880(M756MODELREC *thisP, void *p);
Mtx *fn_1_1F8A0(M756MODELREC *thisP);
void fn_1_1F8C0(M756MODELREC *thisP, Mtx src);
void fn_1_1F928(M756MODELREC *thisP, char *objName, Mtx mtx);
M756NODE *fn_1_1F96C(M756MODELREC *thisP, const char *name);
void fn_1_1F9B8(M756MODELREC *thisP, M756VEC *out);
void fn_1_1FA64(M756MODELREC *thisP, M756VEC *out, char *name);
M756INTVEC *fn_1_1FAFC(M756INTVEC *thisP, s16 del);
M756INTVEC *fn_1_1FB90(M756INTVEC *thisP, s16 del);
void fn_1_1FC1C(M756MODELREC *thisP, M756VEC *out, M756VEC *names);
void fn_1_1FD98(M756MODELREC *thisP);
void fn_1_1FDC8(M756MODELREC *thisP, char *objName);
void fn_1_1FE2C(M756MODELREC *thisP, char *objName);
void fn_1_1FE90(M756MODELREC *thisP);
void fn_1_1FEC0(M756MODELREC *thisP);
void fn_1_1FEF0(M756MODELREC *thisP, char *objName);
void fn_1_1FF28(M756MODELREC *thisP);
void fn_1_1FF58(M756MODELREC *thisP, char *objName);
void fn_1_1FFBC(M756MODELREC *thisP, char *objName);
void fn_1_2001C(M756MODELREC *thisP, char *objName);
void fn_1_2007C(M756MODELREC *thisP, char *objName);
void fn_1_20110(M756MODELREC *thisP, char *objName);
Vec *fn_1_201A4(M756MODELREC *thisP, char *objName, Vec *out);
void fn_1_201F4(M756MODELREC *thisP, f32 lvl);
void fn_1_2022C(M756MODELREC *thisP, f32 lvl);
void fn_1_20264(M756MODELREC *thisP, f32 lvl);
void fn_1_2029C(M756MODELREC *thisP, f32 start, f32 end);
f32 fn_1_20314(M756MODELREC *thisP);
u32 fn_1_20398(M756MODELREC *thisP);
f32 fn_1_203CC(M756MODELREC *thisP);
f32 fn_1_20400(M756MODELREC *thisP);
f32 fn_1_20434(M756MODELREC *thisP);
f32 fn_1_20468(M756MODELREC *thisP);
void fn_1_2049C(M756MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_205A4(M756MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_20644(M756MODELREC *thisP);
s32 fn_1_206AC(M756MODELREC *thisP);
u8 fn_1_207D4(M756MODELREC *thisP);
void fn_1_20818(M756MODELREC *thisP);
void fn_1_20848(M756MODELREC *thisP);
void fn_1_20878(M756MODELREC *thisP, char *objName, u32 attr);
void fn_1_208B8(M756MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_208F8(M756MODELREC *thisP);
void fn_1_20928(M756MODELREC *thisP, char *objName, s16 dst);
void fn_1_2097C(void);
void fn_1_20990(void);
void **fn_1_209A4(M756VEC *v, void **it);
void fn_1_20A34(M756MT *r, u32 seed);
void fn_1_20AA8(M756MT *r, u32 *key, u32 len);
u32 fn_1_20C6C(M756MT *r);
u32 fn_1_20DF8(M756MT *r);
f32 fn_1_20F90(M756MT *r);
f32 fn_1_21154(M756MT *r);
f32 fn_1_21318(M756MT *r);
f64 fn_1_214EC(M756MT *r);
f32 fn_1_21864(M756MT *r);
void RandSeed(u32 seed);
s32 RandNext(void);
s32 RandMod(s32 n);
f32 fn_1_21AE8(void);
f32 fn_1_21B10(f32 scale);
f32 fn_1_21B48(f32 a, f32 b);
void fn_1_21B98(void);
void fn_1_4364(M725CAMERA *thisP);
typedef struct M711ModelRec_s {
    /* 0x00 */ s16 model;
} M711MODELREC;

typedef struct M711S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M711S16VEC;

typedef struct M711Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M756LISTENER;

typedef struct M711MotOwner_s {
    /* 0x00 */ M756LISTENER base;
    /* 0x10 */ M711S16VEC motions;
    /* 0x1C */ M711MODELREC model;
    /* 0x1E */ M711MODELREC model2;
} M756MOTOWNER;

M756MOTOWNER * fn_1_1D78(M756MOTOWNER *thisP, s16 del);
struct M756Splash_s *fn_1_5E98(struct M756Splash_s *thisP, Vec *pos, Vec *vel);
void fn_1_89C8(void);
s32 Players_RunScore(void);
void fn_1_90D4(M756PLY *p);
void fn_1_A228(M756PLY *thisP);
f32 fn_1_BAA8(M756PLY *thisP);
HUD *fn_1_BD74(HUD *thisP);
void fn_1_C04C(HUD *hud, int idx, int chr);
void fn_1_938(Vec *out);
void fn_1_1010(M756PROP *thisP);
void fn_1_D044(M777FX *fx);
u8 Players_AllOut(void);
M756GAME *Game_ctor(M756GAME *thisP);
M756GAME *Game_dtor(M756GAME *thisP, s16 del);
void Game_Setup(M756GAME *thisP);
void Game_Run(M756GAME *thisP);
void Game_Result(M756GAME *thisP);
u8 Game_RecordUpdate(M756GAME *thisP);
void fn_1_81C0(Vec *out, s32 idx);
void fn_1_9660(M756PLY *p, s32 idx, u8 loop);
void fn_1_90A4(M756PLY *p);
void fn_1_92B0(M756PLY *p);
void fn_1_9714(M756PLY *p, s32 idx, u8 unused);
void fn_1_1EDC(u8 *volatile thisP, Vec *volatile out, s32 volatile idx);
u8 fn_1_BB70(M756PLY *p);
void fn_1_C390(u8 *hud, s32 idx, f32 value);
void fn_1_C4D0(M756PHASE *thisP, s32 phase);
void fn_1_D44C(M777FX *fx, s32 volatile map, s32 volatile id);
void fn_1_D498(M777FX *fx, s32 volatile texMap, s32 volatile id);
void fn_1_DB04(M777FX *fx);
void fn_1_524C(u8 *thisP);
void fn_1_4B40(struct M756Cam_s *thisP);
void fn_1_51DC(M725CAMERA *thisP);
void fn_1_5288(M725CAMERA *thisP);
void fn_1_5358(M725CAMERA *thisP, void *volatile target);
extern Vec lbl_1_rodata_1B4; /* stage centre */
extern Vec lbl_1_rodata_19C; /* start eye offset */
extern Vec lbl_1_rodata_1A8; /* start target offset */
extern M756DELEGATE lbl_1_data_230;
extern Vec lbl_1_rodata_184; /* follow eye offset */
extern Vec lbl_1_rodata_190; /* follow target offset */
void fn_1_5C10(void);
void fn_1_7C24(M756TILT *thisP);
void fn_1_7D08(M756TILT *thisP);
M756TILT *fn_1_76B8(M756TILT *thisP, M756MODELREC *src, Vec *p);
M756MOBJ *fn_1_6680(M756MOBJ *thisP, s16 del);
void fn_1_2328(M756KURIBO *thisP);
void fn_1_2374(M756KURIBO *thisP);
void fn_1_7028(void);
void fn_1_1050(M756PROP *thisP);
void fn_1_6748(void);
void fn_1_7AD0(void);
M756KURIBO *fn_1_2178(M756KURIBO *thisP, s16 del);
void fn_1_C3B4(M756HUD *hud, M756HPANEL *p);
void fn_1_C424(M756HUD *hud);
void fn_1_6184(M756DROP *thisP);
void fn_1_C8D8(M756DISP *d, s32 value);
void fn_1_C8E8(M756DISP *d);
void fn_1_688C(M756FADE *thisP);
void fn_1_D334(M777FX *fx, s32 volatile map, s32 volatile id, Mtx mtx);
void fn_1_8E70(void);
u8 fn_1_9150(void);
void fn_1_92E0(M756PLY *p);
void fn_1_95D0(M756PLY *p);
void fn_1_900C(Vec *pos, u8 *out);
s16 fn_1_891C(M756PLY *thisP, u32 volatile dataNum);
s16 fn_1_1CE0(M756RIG *thisP, u32 volatile dataNum);
void fn_1_56CC(M756RIG *thisP);
void fn_1_979C(M756PLY *p);
void fn_1_151C(M756PROP *thisP);
void fn_1_8EF8(M756PLY *p);
void fn_1_761C(M756WALLS *thisP, s32 phase);
void fn_1_246C(M756KURIBO *thisP, s32 idx, u8 volatile loop);
void fn_1_3494(M756KURIBO *thisP);
M756ANIMS *fn_1_5C70(M756ANIMS *thisP);
M756ANIMS *fn_1_5D54(M756ANIMS *thisP, s16 del);
void fn_1_2204(void);
void fn_1_EF4(void);

/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
f32 fn_1_0(f64 a, f64 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}

/* Angle difference a - b clamped to +-limit. */
static inline f32 AngDiff(f32 a, f32 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}
#pragma auto_inline off
f32 fn_1_B8(f32 a, f32 b, f32 limit)
{
    f32 d = AngDiff(a, b);
    f32 r;

    if (d < -limit) {
        r = -limit;
    } else if (d > limit) {
        r = limit;
    } else {
        r = d;
    }
    return r;
}
#pragma auto_inline reset

/* Game object constructor: shell, thread (0x8000 byte stack), broadcaster, best score record. */
M756GAME *Game_ctor(M756GAME *thisP)
{
    GameShell_ctor(&thisP->shell);
    fn_1_246C4((struct ThreadObj_s *)thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_0;
    *(void **)thisP->thread = (u8 *)lbl_1_data_0 + 0x18;
    fn_1_1B0FC((M756REG *)&thisP->broadcasterVtbl);
    thisP->record = GWMgRecordGet(0xB);
    return thisP;
}

/* Game object destructor. */
M756GAME *Game_dtor(M756GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_0;
        *(void **)thisP->thread = (u8 *)lbl_1_data_0 + 0x18;
        fn_1_1B20C(&thisP->broadcasterVtbl, -1);
        fn_1_24740((u8 *)thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Game vtable 0x0C: seed the RNG and create the stage objects, the record display and one player object per slot. */
void Game_Setup(M756GAME *thisP)
{
    s32 i;
    void *a;
    void *b;
    void *c;
    void *d;
    void *e;
    void *f;
    void *g;

    RandSeed(OSGetTick());
    a = OpNew(0x20);
    if (a != 0) {
        a = fn_1_7114(a);
    }
    b = OpNew(0xB8);
    if (b != 0) {
        b = fn_1_40D4(b);
    }
    c = OpNew(0x130);
    if (c != 0) {
        c = fn_1_CB70(c);
    }
    d = OpNew(0x14);
    if (d != 0) {
        d = fn_1_9E0(d);
    }
    e = OpNew(0x20);
    if (e != 0) {
        e = fn_1_18CC(e);
    }
    f = OpNew(0x1C);
    if (f != 0) {
        f = fn_1_5C70(f);
    }
    g = OpNew(0xB4);
    if (g != 0) {
        g = fn_1_BD74(g);
    }
    if (!_CheckFlag(0x30002) && !_CheckFlag(0x10010)) {
        void *h;

        if ((h = OpNew(0x30)) != 0) {
            h = fn_1_C50C(h, thisP->record, 1);
        }
        thisP->disp = h;
    }
    for (i = 0; i < 4; i++) {
        void *p = OpNew(0x100);

        if (p != 0) {
            p = fn_1_82C4(p, i);
        }
    }
    CharEffectLayerSet(7);
}

/* Game vtable 0x10: resume the game thread, then run the engine updates. */
void Game_Update(M756GAME *thisP)
{
    ThreadResume(thisP->thread, 0);
    fn_1_1E048();
    fn_1_8998();
    EngineUpdateB();
}

/* Game thread entry (secondary base, reached through the adjustor thunk Game_RunThunk). */
void Game_Run(M756GAME *thisP)
{
    s32 sfx;
    s32 bgm;

    fn_1_E1E4(1, 0x30, 0x50, 1.2f);
    fn_1_1DF24(0);
    WipeFadeIn();
    fn_1_E164(0x6A2);
    sfx = fn_1_E164(0x6A4);
    while (!fn_1_1DFBC()) {
        ThreadYield(thisP->thread, 0);
    }
    bgm = HuAudBGMPlay(0x41);
    fn_1_1DF24(1);
    GameShell_MesStart();
    while (!fn_1_1E880()) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_1DF24(2);
    while (!Game_IsOver(thisP)) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_E18C(sfx);
    HuAudSStreamFadeOut(bgm, 1000);
    Game_Result(thisP);
    GameShell_Finish();
    while (1) {
        ThreadYield(thisP->thread, -1);
    }
}

/* Result phase: shows the run score, stores a new best score and plays the jingle. */
void Game_Result(M756GAME *thisP)
{
    u8 saved;
    u8 anyTop;
    s32 jingle;
    s32 i;
    u8 *thr;
    u8 *thr2;

    fn_1_1DF24(3);
    GameShell_MesFinish();
    while (!fn_1_1E880()) {
        ThreadYield(thisP->thread, 0);
    }
    thr = (u8 *)thisP;
    if (thr != 0) {
        thr += 0x30;
    }
    GameShell_FadeOutWait(thr);
    fn_1_89C8();
    if (!_CheckFlag(0x30002)) {
        fn_1_8E70();
        fn_1_1DF24(4);
        saved = 0;
        if (Game_RecordUpdate(thisP)) {
            if (!_CheckFlag(0x10010)) {
                GWMgRecordSet(0xB, thisP->record);
                saved = 1;
            }
        }
        thr2 = (u8 *)thisP;
        if (thr2 != 0) {
            thr2 += 0x30;
        }
        GameShell_FadeInWait(thr2);
        if (saved) {
            fn_1_C8D8(thisP->disp, thisP->record);
            GameShell_ShowRecord(thisP->record);
            while (!fn_1_1E880()) {
                ThreadYield(thisP->thread, 0);
            }
        }
        anyTop = fn_1_9150();
        if (anyTop) {
            jingle = 0x6A;
        } else {
            jingle = 0x68;
        }
        HuAudJinglePlay((s16)jingle);
        for (i = 0; i < lbl_1_bss_8; i++) {
            ThreadYield(thisP->thread, 0);
        }
    }
}

/* Updates the stored record with the run score; returns 1 when a new best was set. */
u8 Game_RecordUpdate(M756GAME *thisP)
{
    u8 beaten = 0;
    f32 score = (f32)Players_RunScore();

    if ((f32)thisP->record < score) {
        thisP->record = (s32)score;
        beaten = 1;
    }
    return beaten;
}

/* Thread wait condition: the game is over. */
u8 Game_IsOver(M756GAME *thisP)
{
    return Players_AllOut();
}

void fn_1_864(void)
{
}

/* Game vtable 0x14: destroy the remaining objects of both lists. */
void Game_Exit(void)
{
    fn_1_8220();
    fn_1_1E0B8();
}

void GameShell_InitTimes(void)
{
    ShellTimeA = SecToFrames(2);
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

/* Adjustor thunk of the secondary base: rewinds this to the game object and tail calls the thread entry. */
asm void Game_RunThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

asm void Game_DtorThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_dtor
}

/* Random point on the ground plane: x and z uniform in +-1500. */
void fn_1_938(Vec *out)
{
    out->x = 100.0f * (30.0f * (fn_1_21AE8() - 0.5f));
    out->y = 0.0f;
    out->z = 100.0f * (30.0f * (fn_1_21AE8() - 0.5f));
}

/* Prop set ctor: list node in lbl_1_bss_3B4, the view singleton, one model (data 0x860011) and eight props on a row of
   random x and z at y = 1100 + 50 i. */
struct M756Clouds_s;
typedef struct M756Clouds_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M756MODELREC model;
} M756CLOUDS;
M756CLOUDS *fn_1_9E0(M756CLOUDS *thisP)
{
    M756CLOUDS *self = thisP;
    s32 i;
    u8 *base2;
    M756PROP *o;
    s16 id2;
    M756CLOUDS *self2 = self;
    s16 id;
    Vec pos;

    fn_1_1D548((LNODE *)self2);
    self->base.vtbl = lbl_1_data_50;
    self->base.phase = 0;
    fn_1_1D60C(self, &lbl_1_bss_3B4);
    base2 = (u8 *)&thisP->model;
    if (base2 != 0) {
        base2 = base2 - 0x10;
    }
    lbl_1_bss_10 = base2;
    thisP->base.vtbl = lbl_1_data_3C;
    fn_1_1EE94(&thisP->model, 0x860011);
    id = (s16)(s32)thisP->model.model;
    id2 = id;
    Hu3DModelAttrSet(id2, 1);
    for (i = 0; i < 8; i++) {
        pos.x = 100.0f * (30.0f * (fn_1_21AE8() - 0.5f));
        pos.z = 100.0f * (60.0f + 40.0f * (fn_1_21AE8() - 0.5f));
        pos.y = (f32)(i * 50 + 0x44C);
        o = (M756PROP *)OpNew(0x4C);
        if (o != 0) {
            o = fn_1_CF0(o, &thisP->model, &pos);
        }
    }
    return thisP;
}

M756MODELREC *fn_1_B84(M756MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1F2F8((M756MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

/* DRAFT: adapted from a similar function (REL:fn_1_7CEC, 92% similar); behavior not verified. */
SPAWNER * fn_1_BE4(SPAWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3C;
        fn_1_EF4();
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F2F8((M756MODELREC *)(&thisP->model), -1);
            }
        }
        if (&thisP->model != 0) {
            lbl_1_bss_10 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554(&thisP->node, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_CA8(void)
{
    fn_1_FE0();
}

/* Phase handler: every phase finishes at once. */
void fn_1_CC8(M725FIELD *thisP, s32 phase)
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

void *fn_1_E9C(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Deletes every prop of the list. */
void fn_1_EF4(void)
{
    while (!LnEmpty(&lbl_1_bss_44)) {
        LNODE *tmp = lbl_1_bss_44.prev;
        LNODE *tmp2 = tmp;
        M756PROP *o = (M756PROP *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1F2F8(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1D554(o, 0);
            }
            OpDelete(o);
        }
    }
}

void fn_1_FE0(void)
{
    fn_1_175C(&lbl_1_bss_44, (void (*)(M725SHOT *))fn_1_1010);
}

/* Per-frame update: run the state delegate, then place the model. */
#pragma cplusplus on
/* Stand-in class for the real pointer-to-member calls on the 12-byte state delegates. */
struct M756MemObj { };
typedef void (M756MemObj::*M756MemFn)();
extern "C" void fn_1_1010(M756PROP *self)
{
    (((M756MemObj *)self)->**(M756MemFn *)&self->state)();
    fn_1_1050(self);
}
#pragma cplusplus reset

/* Rotates the model to the yaw and moves it to the position. */
void fn_1_1050(M756PROP *thisP)
{
    f64 yaw = thisP->yaw;
    Vec v;

    v.x = 0.0f;
    v.y = yaw;
    v.z = 0.0f;
    fn_1_1F4F0(&thisP->model, &v);
    fn_1_1F460(&thisP->model, &thisP->pos);
}

extern M756DELEGATE lbl_1_data_30;
void fn_1_10CC(M756PROP *thisP);

/* Prop ctor: list node in lbl_1_bss_44, state delegate, position copied from pos, model from src, scale and motion set up,
   yaw and spin randomized. */
M756PROP *fn_1_CF0(M756PROP *thisP, M756MODELREC *volatile src, Vec *pos)
{
    M756PROP *self = thisP;
    s16 id;
    s16 id0;
    f32 s;

    fn_1_1D548(&self->node);
    thisP->pos = *pos;
    fn_1_1F194(&thisP->model, src);
    thisP->speed = 1.0f;
    thisP->unk40 = 0;
    thisP->unk44 = 0.0f;
    fn_1_1D60C(thisP, &lbl_1_bss_44);
    id0 = (s16)(s32)thisP->model.model;
    id = id0;
    s = 0.15f;
    Hu3DModelScaleSet(id, s, s, s);
    Hu3DModelAttrReset(id, 1);
    Hu3DModelAttrReset(id, 0x40000002);
    Hu3DModelAttrSet(id, 0x40000001);
    Hu3DModelAttrSet(id, 0x4000);
    Hu3DMotionTimeSet(id, 0.0f);
    Hu3DModelLayerSet(id, 6);
    Hu3DModelCameraSet(id, 1);
    thisP->yaw = 360.0f * fn_1_21AE8() - 180.0f;
    fn_1_10CC(thisP);
    M756_SET_CB(thisP->state, lbl_1_data_30);
    return thisP;
}

/* Randomizes the spin: timer from frames(1) + random * frames(2), spin in x and z, the step and a random f38. */
void fn_1_10CC(M756PROP *thisP)
{
    f32 base;

    thisP->timer = (s32)((f32)SecToFrames(1) + fn_1_21AE8() * (f32)SecToFrames(2));
    thisP->spin.x = 100.0f * (30.0f * (fn_1_21AE8() - 0.5f));
    thisP->spin.z = 100.0f * (60.0f + 40.0f * (fn_1_21AE8() - 0.5f));
    thisP->spin.y = 0.0f;
    base = (f32)(60 / SecToFrames(1));
    thisP->f48 = 0.1 * base + base * fn_1_21AE8();
    thisP->f38 = 1.5f + fn_1_21AE8();
}

/* Moves the prop forward along its yaw at speed / second. */
#pragma push
#pragma dont_inline on
void fn_1_1288(M756PROP *thisP)
{
    f32 base;
    f32 ang;

    if (--thisP->timer < 0) {
        thisP->timer = (s32)((f32)SecToFrames(1) + fn_1_21AE8() * (f32)SecToFrames(2));
        thisP->spin.x = 100.0f * (30.0f * (fn_1_21AE8() - 0.5f));
        thisP->spin.z = 100.0f * (60.0f + 40.0f * (fn_1_21AE8() - 0.5f));
        thisP->spin.y = 0.0f;
        base = (f32)(60 / SecToFrames(1));
        thisP->f48 = 0.1 * base + base * fn_1_21AE8();
        thisP->f38 = 1.5f + fn_1_21AE8();
    }
    thisP->speed = thisP->speed + 0.05f * (thisP->f38 - thisP->speed);
    thisP->unk44 = thisP->unk44 + 0.05f * (thisP->f48 - thisP->unk44);
    ang = 180.0 * (atan2(thisP->spin.x - thisP->pos.x, thisP->spin.z - thisP->pos.z) / 3.141592653589793);
    thisP->yaw += fn_1_B8(ang, thisP->yaw, thisP->unk44);
    fn_1_151C(thisP);
}
#pragma pop
void fn_1_151C(M756PROP *thisP)
{
    Mtx m;
    Vec v;
    Vec out;

    if (lbl_1_bss_58 == 0) {
        lbl_1_bss_50 = SecToFramesF32(1.0f);
        lbl_1_bss_58 = 1;
    }
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 400.0f * thisP->speed / lbl_1_bss_50;
    PSMTXRotRad(m, 'y', 0.017453292f * thisP->yaw);
    PSMTXMultVec(m, &v, &out);
    thisP->pos.x = thisP->pos.x + out.x;
    thisP->pos.z = thisP->pos.z + out.z;
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_1624(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1680(void *obj, s16 del)
{
    if (obj != 0) {
        ((M756OBJ *)obj)->vtbl = (void **)lbl_1_data_50;
        if (obj != 0) {
            fn_1_1D554((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

void *fn_1_16EC(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void fn_1_1744(void)
{
}

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

void fn_1_175C(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_17BC(tmp2, end, func);
}

void fn_1_17BC(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_181C(void)
{
    LNODE *l = &lbl_1_bss_44;
    LNODE *l2;

    fn_1_1D548((M782LNODE *)l);
    l2 = l;
    fn_1_12038(l2, fn_1_1874, lbl_1_bss_38);
}

void *fn_1_1874(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Stage ctor (the bss_C singleton): kuribo and stage models, motion table, the fan rim ring, and one kuribo per stage
   joint. */
M756STAGE *fn_1_18CC(M756STAGE *thisP)
{
    s32 i;
    M756STAGE *self;
    M756S16VEC *vec;
    s32 j;
    u8 *base;
    void *child;
    M756S16VEC *vec0;
    M756STAGE *self2;
    s16 id;
    f32 deg;
    f32 rad;

    self = thisP;
    self2 = self;
    fn_1_1D548(&self2->node);
    self->vtbl = lbl_1_data_50;
    self->phase = 0;
    fn_1_1D60C(&self->node, (LNODE *)lbl_1_bss_3B4);
    base = (u8 *)&thisP->motions;
    if (base != 0) {
        base -= 0x10;
    }
    lbl_1_bss_C = base;
    thisP->vtbl = lbl_1_data_18C;
    vec0 = &thisP->motions;
    vec = vec0;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_1EE94(&thisP->kuribo, 0x86000C);
    fn_1_1EE94(&thisP->stageMdl, 0x860010);
    id = ModelRecId(&thisP->kuribo);
    Hu3DModelAttrSet(id, 1);
    thisP->motions.count = 0;
    fn_1_3D00(&thisP->motions, 3);
    fn_1_1CE0((M756RIG *)thisP, 0x86000D);
    fn_1_1CE0((M756RIG *)thisP, 0x86000E);
    fn_1_1CE0((M756RIG *)thisP, 0x86000F);
    for (i = 0; i < 33; i++) {
        deg = 360.0f * ((i & 31) / 32.0f) - 180.0f;
        deg += 90.0f;
        if (deg > 180.0f) {
            deg -= 360.0f;
        }
        rad = M_PI * deg / 180.0;
        lbl_1_bss_60[i].x = 50.0 * cos(rad);
        lbl_1_bss_60[i].y = 0.0f;
        lbl_1_bss_60[i].z = 50.0 * sin(rad);
    }
    id = ModelRecId(&thisP->stageMdl); /* no longer used (the motion calc was dropped) */
    for (j = 0; j < 14; j++) {
        fn_1_1FFBC(&thisP->stageMdl, lbl_1_data_E0[j]);
        child = OpNew(0x34);
        if (child != 0) {
            child = fn_1_1F64(child, &thisP->kuribo, j);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M756INTVEC *fn_1_1BC0(M756INTVEC *thisP, s16 del)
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

M756INTVEC *fn_1_1C54(M756INTVEC *thisP, s16 del)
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

/* Loads a joint motion of the model and appends its id to the motion list. */
s16 fn_1_1CE0(M756RIG *thisP, u32 volatile dataNum)
{
    s16 id = (s16)thisP->model;
    s16 mot = Hu3DJointMotion(id, HuDataSelHeapReadNum(dataNum, 0x10000000, HEAP_DATA));
    u16 **pd = &thisP->motions.data;
    u16 *pos = *pd + thisP->motions.count;

    fn_1_3950(&thisP->motions, pos, 1, (u16 *)&mot);
    return mot;
}

/* DRAFT: adapted from a similar function (REL:fn_1_76D0, 95% similar); behavior not verified. */
M756MOTOWNER * fn_1_1D78(M756MOTOWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_18C;
        fn_1_2204();
        if (&thisP->model2 != 0) {
            if (&thisP->model2 != 0) {
                fn_1_1F2F8((M756MODELREC *)(&thisP->model2), -1);
            }
        }
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F2F8((M756MODELREC *)(&thisP->model), -1);
            }
        }
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    u16 *const *p = &thisP->motions.data;

                    if (*p != 0) {
                        u16 **q = &thisP->motions.data;
                        u16 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->motions != 0) {
            lbl_1_bss_C = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554((LNODE *)(&thisP->base.node), 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1EBC(void)
{
    fn_1_22F8();
}

/* Position of the idx-th kuribo joint of the model at +0x1E. */
void fn_1_1EDC(u8 *volatile thisP, Vec *volatile out, s32 volatile idx)
{
    s16 id = (s16)*(s16 *)(thisP + 0x1E);

    Hu3DModelObjPosGet(id, lbl_1_data_118[idx], out);
}

/* Phase handler: every phase finishes at once. */
void fn_1_1F3C(M725FIELD *thisP, s32 phase)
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

/* Kuribo ctor: model copied from src on stage joint `joint`, draw hook, random first decision time, motion 0 and the
   decision state. */
M756KURIBO *fn_1_1F64(M756KURIBO *thisP, M756MODELREC *volatile src, s32 volatile joint)
{
    M756KURIBO *self = thisP;
    HU3D_MODEL *hook;
    s16 id;

    fn_1_1D548(&self->node);
    fn_1_1F194(&thisP->model, src);
    thisP->joint = joint;
    thisP->frame = 0;
    fn_1_1D60C(&thisP->node, &lbl_1_bss_1F8);
    thisP->curMot = -1;
    id = ModelRecId(&thisP->model);
    Hu3DModelAttrReset(id, 1);
    Hu3DModelAttrSet(id, 0x4000);
    Hu3DModelLayerSet(id, 6);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelScaleSet(id, 1.0f, 1.0f, 1.0f);
    thisP->hook = Hu3DHookFuncCreate((void *)fn_1_3550);
    Hu3DModelLayerSet(thisP->hook, 5);
    hook = &Hu3DData[thisP->hook];
    hook->hookData = thisP;
    thisP->timer = SecToFramesF32(fn_1_21AE8()) + SecToFrames(1);
    fn_1_246C(thisP, 0, 0);
    M756_SET_CB(thisP->state, lbl_1_data_150);
    return thisP;
}

void *fn_1_2120(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Kuribo destructor: kills the stage-side model, then the model record and the list node. */
M756KURIBO *fn_1_2178(M756KURIBO *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(*(s16 *)((u8 *)thisP + 0x1A));
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F2F8(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1D554(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Deletes every kuribo of the list. */
static inline u8 M711_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
void fn_1_2204(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_1F8)) {
        LNODE *tmp = lbl_1_bss_1F8.prev;
        LNODE *tmp2 = tmp;
        M756KURIBO *o = (M756KURIBO *)tmp2;

        if (o != 0) {
            Hu3DModelKill(o->hook);
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1F2F8((M756MODELREC *)(&o->model), -1);
                }
            }
            if (o != 0) {
                fn_1_1D554((LNODE *)(&o->node), 0);
            }
            OpDelete(o);
        }
    }
}

void fn_1_22F8(void)
{
    fn_1_3E84(&lbl_1_bss_1F8, (void (*)(M725SHOT *))fn_1_2328);
}

/* Per-frame update: run the state delegate, follow the joint, count frames. */
#pragma cplusplus on
extern "C" void fn_1_2328(M756KURIBO *self)
{
    (((M756MemObj *)self)->**(M756MemFn *)&self->state)();
    fn_1_2374(self);
    self->frame++;
}
#pragma cplusplus reset

/* Places the model on its joint of the stage and turns it to face along the joint direction. */
void fn_1_2374(M756KURIBO *thisP)
{
    s32 joint = thisP->joint;
    M756STAGE *t1 = (M756STAGE *)lbl_1_bss_C;
    M756STAGE *t2 = t1;
    M756STAGE *stage = t2;
    s16 id = (s16)stage->stageMdl.model; // MATCH HACK
    f64 yaw;
    Vec v;

    Hu3DModelObjPosGet(id, lbl_1_data_118[joint], &thisP->pos);
    yaw = (f32)(180.0 * (atan2(thisP->pos.x, -thisP->pos.z) / 3.141592653589793));
    v.x = 0.0f;
    v.y = -yaw;
    v.z = 0.0f;
    fn_1_1F4F0(&thisP->model, &v);
    fn_1_1F460(&thisP->model, &thisP->pos);
}

/* Switches the kuribo to stage motion idx with a blend (looping unless loop is set). */
void fn_1_246C(M756KURIBO *thisP, s32 idx, u8 volatile loop)
{
    s16 id;
    s16 *m;
    u32 attr;
    M756STAGE *stage;
    s16 motion;
    M756STAGE *t1;
    M756STAGE *t2;

    t1 = (M756STAGE *)lbl_1_bss_C;
    t2 = t1;
    stage = t2;
    id = ModelRecId(&thisP->model);
    m = (s16 *)fn_1_38D8(&stage->motions, idx);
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

static inline void *StageInstance(void)
{
    return lbl_1_bss_C;
}
static inline M756STAGE *KuriboStageGet(void)
{
    return (M756STAGE *)StageInstance();
}

static inline s16 KuriboModelId(M756MODELREC *r)
{
    return (s16)(s32)r->model;
}

static inline s16 *KuriboMotionAt(M756S16VEC *v, s32 idx)
{
    return (s16 *)fn_1_38D8(v, idx);
}

static inline void KuriboMotionSet(M756KURIBO *thisP, s32 idx, u32 attr)
{
    M756STAGE *stage = KuriboStageGet();
    s16 kid = KuriboModelId(&thisP->model);
    s16 motion = *KuriboMotionAt(&stage->motions, idx);

    if (thisP->curMot != idx) {
        Hu3DModelAttrReset(kid, 0x40000002);
        Hu3DMotionShiftSet(kid, motion, 0.0f, 8.0f, attr);
        thisP->curMot = idx;
    }
}


/* Decision without the timer: the same choice as fn_1_28FC. */
void fn_1_253C(M756KURIBO *thisP)
{
    s32 mode;

    mode = fn_1_1E180();
    if (mode == 3) {
        M756_SET_CB(thisP->state, lbl_1_data_15C);
        return;
    }
    switch (RandNext() & 3) {
        case 0:
            thisP->timer = 10;
            KuriboMotionSet(thisP, 1, 0);
            M756_SET_CB(thisP->state, lbl_1_data_168);
            break;
        case 1:
        case 2:
            thisP->timer = SecToFramesF32(fn_1_21AE8()) + SecToFrames(1);
            KuriboMotionSet(thisP, 2, 0x40000001);
            M756_SET_CB(thisP->state, lbl_1_data_174);
            break;
        default:
            thisP->timer = SecToFramesF32(fn_1_21AE8()) + SecToFrames(1);
            KuriboMotionSet(thisP, 0, 0x40000001);
            M756_SET_CB(thisP->state, lbl_1_data_180);
            break;
    }
}

/* Idle state: when the timer runs out pick the next action (motion 1 for 10 frames, or walk / idle
 * (motion 2 / 0) for 1 to 2 s). In mode 3 it falls instead. */
void fn_1_28FC(M756KURIBO *thisP)
{
    if (--thisP->timer < 0) {
        fn_1_253C(thisP);
    }
}

/* Motion 1 state: like fn_1_28FC, but also waits for the motion to end. */
void fn_1_2CD0(M756KURIBO *thisP)
{
    if (--thisP->timer < 0 && Hu3DMotionEndCheck(KuriboModelId(&thisP->model))) {
        fn_1_253C(thisP);
    }
}

/* Walk state (motion 2): same decision as fn_1_28FC when its timer runs out. */
void fn_1_30C0(M756KURIBO *thisP)
{
    if (--thisP->timer < 0) {
        fn_1_253C(thisP);
    }
}

/* Kuribo falls: stage motion 2, played once. */
void fn_1_3494(M756KURIBO *thisP)
{
    s16 motion;
    M756STAGE *stage;
    M756S16VEC *mv;
    M756STAGE *t1 = (M756STAGE *)lbl_1_bss_C;
    M756STAGE *t2 = t1;
    s16 k;
    s16 *mp;
    s16 kid;
    s16 *m;

    stage = t2;
    k = (s16)(s32)thisP->model.model; // MATCH HACK
    kid = k;
    mv = &stage->motions;
    mp = (s16 *)fn_1_38D8(mv, 2);
    m = mp;
    motion = *m;

    if (thisP->curMot != 2) {
        Hu3DModelAttrReset(kid, 0x40000002);
        Hu3DMotionShiftSet(kid, motion, 0.0f, 8.0f, 0x40000001);
        thisP->curMot = 2;
    }
}

/* Model draw hook: binds the hook's texture object. */
void fn_1_3550(HU3D_MODEL *model, Mtx *volatile mtx)
{
    void *hook;

    Hu3DModelObjDrawInit();
    hook = model->hookData;
    fn_1_3598(hook, mtx);
}

void fn_1_3598(GXTexObj *obj, Mtx *mtx)
{
    fn_1_35C8((struct M756Fan_s *)obj, mtx);
}

/* Fan object (its hook data): the fan centre at +0x20. */
typedef struct M756Fan_s {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ Vec pos; /* fan centre */
} M756FAN;
extern Vec lbl_1_bss_60[];

/* Draws a triangle fan of 34 vertices: the centre (y + 1, opaque black) and 33 rim points (table lbl_1_bss_60 around the
   centre at y + 2, transparent). The matrix is loaded first. */
void fn_1_35C8(M756FAN *thisP, Mtx *volatile mtx)
{
    s32 i;

    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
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
        GXPosition3f32(thisP->pos.x + lbl_1_bss_60[i].x, 2.0f + thisP->pos.y, thisP->pos.z + lbl_1_bss_60[i].z);
        GXColor4u8(0, 0, 0, 0);
    }
}

M756INTVEC *fn_1_3854(M756INTVEC *thisP, s16 del)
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
/* vector<s16>::at(idx) (motion table of a player). */
s16 *fn_1_38D8(M756S16VEC *thisP, u32 idx)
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
#pragma cplusplus on
namespace std {
namespace __fn_1_3950 {
extern "C" char lbl_1_data_1DB[];
extern "C" char lbl_1_data_1BE[];
extern "C" void fn_1_3950(__vector<u16, lbl_1_data_1DB> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1BE);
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

/* vector<s16>::reserve(n) for the motion table. */
void fn_1_3D00(M756S16VEC *v, u32 n)
{
    M756S16VEC *volatile al; /* MATCH HACK */
    u32 volatile max1;
    u32 volatile max2;
    M756S16VEC *volatile al0;
    u16 *old;
    u16 **pd2;
    u16 *nbuf;
    M756S16VEC *v2;
    u16 **pd;
    u16 **pd3;
    M756S16VEC *v3;
    u16 *nb2;
    u16 *end;
    u16 *nb;
    s32 cnt;
    M756S16VEC *v1;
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
        nbuf = OpNew(n * sizeof(u16));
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
            OpDelete(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_3E28(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_3E84(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_3EE4(tmp2, end, func);
}

void fn_1_3EE4(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_3F44(void)
{
    LNODE *l = &lbl_1_bss_1F8;
    LNODE *l2;

    fn_1_1D548((M782LNODE *)l);
    l2 = l;
    fn_1_12038(l2, fn_1_3F9C, lbl_1_bss_1EC);
}

void *fn_1_3F9C(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void ObjectSetup(void)
{
    M725GAME *game = fn_1_12208(sizeof(M725GAME));
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_21C(game);
    }
    shell = &game->shell;
    fn_1_1E3CC(shell, 1, 0x2000);
}

void fn_1_4054(void)
{
    lbl_1_bss_200 = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    ShellTimeC = (s32)SecToFramesF(3.5);
}

/* Camera ctor: list node in lbl_1_bss_3B4, the view singleton, clip bounds, a look from the start pose and a shadow caster. */
M756CAM *fn_1_40D4(M756CAM *thisP)
{
    M756CAM *base = thisP;
    M756CAM *b2 = base;
    u8 *self;
    void *shadow;

    fn_1_1D548(&b2->node);
    base->vtbl = lbl_1_data_50;
    base->unkC = 0;
    fn_1_1D60C(&base->node, &lbl_1_bss_3B4);
    self = (u8 *)&thisP->pad10;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_20 = self;
    thisP->vtbl = lbl_1_data_254;
    thisP->unk34 = 0;
    thisP->state = lbl_1_data_218;
    thisP->unk44 = 0;
    thisP->unk48 = -1;
    thisP->bounds[0] = 1200.0f;
    thisP->bounds[1] = -1200.0f;
    thisP->bounds[2] = 1200.0f;
    thisP->bounds[3] = -1200.0f;
    thisP->bounds[4] = 700.0f;
    thisP->bounds[5] = 700.0f;
    thisP->bounds[6] = 700.0f;
    thisP->bounds[7] = 700.0f;
    fn_1_15878(&thisP->look);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_14BF0(&thisP->look, &lbl_1_rodata_F8);
    shadow = OpNew(0x1C4);
    if (shadow != 0) {
        shadow = fn_1_229B4(shadow, 1, &lbl_1_rodata_114, 5.0f);
    }
    thisP->shadow = shadow;
    Hu3DShadowTPLvlSet(0.2f);
    return thisP;
}

#pragma cplusplus on
/* C++ view used only for the virtual deleting dtor call: vptr at 0x8 (after the list link), slot 0 at vtable + 8. */
struct M725V8 {
    /* 0x00 */ s32 link[2];
    virtual M725V8 *Dtor(s16 del);
};
M725CAMERA *fn_1_4298(M725CAMERA *self, s16 del)
{
    if (self != 0) {
        M725LISTENER *shadow;

        self->base.vtbl = lbl_1_data_254;
        shadow = self->shadow;
        if (shadow != 0) {
            shadow = (M725LISTENER *)((M725V8 *)shadow)->Dtor(1);
        }
        if (&self->look != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (self != 0) {
            self->base.vtbl = lbl_1_data_50;
            if (self != 0) {
                fn_1_1D554(&self->base.node, 0);
            }
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Intro state: when the camera motion ends, keeps its final view and goes idle (phase 0 done). */
void fn_1_4364(M725CAMERA *thisP)
{
    if (thisP->camModel != -1) {
        if (Hu3DMotionEndCheck(thisP->camModel)) {
            fn_1_5740(thisP);
            fn_1_12EA8((M756CAMENT *)&thisP->look, 1);
            thisP->look.up.x = 0.0f;
            thisP->look.up.y = 1.0f;
            thisP->look.up.z = 0.0f;
            M756_SET_CB(thisP->state, lbl_1_data_224);
            thisP->base.phase &= ~1;
        }
    }
}

/* Camera x bounds: tightens bounds[2] / bounds[3] to the x range of the players still in, and moves bounds[0] /
   bounds[1] toward them by 800 units per second. */
void fn_1_4430(M756CAM *thisP, Vec *pos, u8 *out)
{
    f32 maxX = -1200.0f;
    f32 minX = 1200.0f;
    u8 any = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (out[i] == 0) {
            f32 x = pos[i].x;

            if (x > maxX) {
                maxX = x;
            }
            if (x < minX) {
                minX = x;
            }
            any = 1;
        }
    }
    if (any) {
        if (maxX < thisP->bounds[2]) {
            thisP->bounds[2] = maxX;
        }
        if (minX > thisP->bounds[3]) {
            thisP->bounds[3] = minX;
        }
    }
    if (lbl_1_bss_2AC == 0) {
        lbl_1_bss_2A8 = 800.0 / SecToFramesF32(1.0f);
        lbl_1_bss_2AC = 1;
    }
    if (thisP->bounds[0] > thisP->bounds[2]) {
        if ((thisP->bounds[0] -= lbl_1_bss_2A8) < thisP->bounds[2]) {
            thisP->bounds[0] = thisP->bounds[2];
        }
    }
    if (thisP->bounds[1] < thisP->bounds[3]) {
        if ((thisP->bounds[1] += lbl_1_bss_2A8) > thisP->bounds[3]) {
            thisP->bounds[1] = thisP->bounds[3];
        }
    }
}

extern f32 lbl_1_bss_2B0; /* height bounds step per frame */
extern s8 lbl_1_bss_2B4; /* lbl_1_bss_2B0 is set */

/* Camera height bounds: sets bounds[6] / bounds[7] to the y range of the players still in, and moves bounds[4] /
   bounds[5] toward them by 100 units per second. */
void fn_1_45F4(M756CAM *thisP, Vec *pos, u8 *out)
{
    f32 maxY = -700.0f;
    f32 minY = 700.0f;
    u8 any = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (out[i] == 0) {
            f32 y = pos[i].y;

            if (y > maxY) {
                maxY = y;
            }
            if (y < minY) {
                minY = y;
            }
            any = 1;
        }
    }
    if (any) {
        if (maxY != thisP->bounds[6]) {
            thisP->bounds[6] = maxY;
        }
        if (minY != thisP->bounds[7]) {
            thisP->bounds[7] = minY;
        }
    }
    if (lbl_1_bss_2B4 == 0) {
        lbl_1_bss_2B0 = 100.0 / SecToFramesF32(1.0f);
        lbl_1_bss_2B4 = 1;
    }
    if (thisP->bounds[4] > thisP->bounds[6]) {
        if ((thisP->bounds[4] -= lbl_1_bss_2B0) < thisP->bounds[6]) {
            thisP->bounds[4] = thisP->bounds[6];
        }
    }
    if (thisP->bounds[4] < thisP->bounds[6]) {
        if ((thisP->bounds[4] += lbl_1_bss_2B0) > thisP->bounds[6]) {
            thisP->bounds[4] = thisP->bounds[6];
        }
    }
    if (thisP->bounds[5] > thisP->bounds[7]) {
        if ((thisP->bounds[5] -= lbl_1_bss_2B0) < thisP->bounds[7]) {
            thisP->bounds[5] = thisP->bounds[7];
        }
    }
    if (thisP->bounds[5] < thisP->bounds[7]) {
        if ((thisP->bounds[5] += lbl_1_bss_2B0) > thisP->bounds[7]) {
            thisP->bounds[5] = thisP->bounds[7];
        }
    }
}

/* Shadow focus entry (the arrays at bss_2C0): position and radius. */
typedef struct M756SFocus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
} M756SFOCUS;
/* Fits the view: the eight corners of the box spanned by the x bounds, the height bounds and farZ..nearZ go into a
   focus list (radius 500) for fn_1_12F20; the top margin grows with the depth of the box (capped). */
void fn_1_4834(M756CAM *thisP, f32 farZ, f32 nearZ)
{
    M756SFOCUS corners[8];
    M756VPORT vp;
    M756INTVEC list;
    M756SFOCUS *f;
    M756INTVEC *lp0;
    M756INTVEC *lp;
    s32 i;
    f32 depth;
    M756SFOCUS *f2;
    s32 *data;
    s32 *at;

    fn_1_13E90(&vp);
    fn_1_13F9C(&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    corners[0].pos.z = corners[1].pos.z = corners[2].pos.z = corners[3].pos.z = farZ;
    corners[4].pos.z = corners[5].pos.z = corners[6].pos.z = corners[7].pos.z = nearZ;
    corners[0].pos.x = corners[1].pos.x = corners[4].pos.x = corners[5].pos.x = thisP->bounds[0];
    corners[2].pos.x = corners[3].pos.x = corners[6].pos.x = corners[7].pos.x = thisP->bounds[1];
    corners[0].pos.y = corners[2].pos.y = corners[4].pos.y = corners[6].pos.y = thisP->bounds[4];
    corners[1].pos.y = corners[3].pos.y = corners[5].pos.y = corners[7].pos.y = thisP->bounds[5];
    for (i = 0; i < 8; i++) {
        f = &corners[i];
        f2 = f;
        f2->radius = 500.0f;
        at = list.data + list.count;
        VecInsert(&list, at, 1, (s32 *)&f);
    }
    depth = (farZ - nearZ) / 10.0;
    if (depth > 100.0) {
        depth = 100.0f;
    }
    vp.mTop = 40.0f + (50.0f + depth);
    fn_1_12F20((M756LOOK *)thisP->pad10, &vp, (M756VEC *)&list);
    if (list.data != 0) {
        data = list.data;
        OpDelete(data);
    }
}

extern s8 lbl_1_bss_2B5;
extern s8 lbl_1_bss_2B6; /* lbl_1_bss_2B5 is set */
extern s32 lbl_1_bss_2B8; /* focus blend time (frames) */
extern s8 lbl_1_bss_2BC; /* lbl_1_bss_2B8 is set */
void fn_1_4834(M756CAM *thisP, f32 farZ, f32 nearZ);
void fn_1_45F4(M756CAM *thisP, Vec *pos, u8 *out);

static inline void CamFocusCopy(M756CAM *thisP, Vec *v)
{
    Vec *pv = v;

    thisP->focus.x = pv->x;
    thisP->focus.y = pv->y;
    thisP->focus.z = pv->z;
}

/* Camera step: focuses the trailing player still in (blending over one second when the focus changes), updates the
   x bounds and the shadow, then fits the view (fn_1_4834) between the leader and the focus. */
void fn_1_4B40(M756CAM *thisP)
{
    Vec pts[4];
    u8 out[4];
    s32 minI;
    s32 j;
    s32 i;
    s32 nIn;
    s32 maxI;
    f32 maxZ;
    f64 t;
    f64 s;
    f64 n;
    f32 z1;
    f32 minZ;
    f32 z2;
    Vec *v1;
    Vec *v2;

    if (lbl_1_bss_2B6 == 0) {
        lbl_1_bss_2B5 = 0;
        lbl_1_bss_2B6 = 1;
    }
    fn_1_900C(pts, out);
    maxZ = -10000.0f;
    maxI = 0;
    for (i = 0; i < 4; i++) {
        z1 = pts[i].z;
        if (z1 > maxZ) {
            maxZ = z1;
            maxI = i;
        }
    }
    minZ = maxZ;
    minI = maxI;
    nIn = 0;
    for (j = 0; j < 4; j++) {
        if (out[j] == 0) {
            z2 = pts[j].z;
            if (z2 < minZ) {
                minZ = z2;
                minI = j;
            }
            nIn++;
        }
    }
    fn_1_4430(thisP, pts, out);
    fn_1_45F4(thisP, pts, out);
    if (lbl_1_bss_2BC == 0) {
        lbl_1_bss_2B8 = SecToFramesF32(1.0f);
        lbl_1_bss_2BC = 1;
    }
    if (nIn == 4) {
        thisP->from.x = pts[minI].x;
        thisP->from.y = pts[minI].y;
        thisP->from.z = pts[minI].z;
        v1 = &thisP->from;
        v2 = v1;
        CamFocusCopy(thisP, v2);
        thisP->blend = lbl_1_bss_2B8;
        thisP->focusIdx = minI;
    } else {
        if (minI != thisP->focusIdx) {
            thisP->from.x = thisP->focus.x;
            thisP->from.y = thisP->focus.y;
            thisP->from.z = thisP->focus.z;
            thisP->focusIdx = minI;
            thisP->blend = lbl_1_bss_2B8;
        }
        if (--thisP->blend < 0) {
            thisP->blend = 0;
        }
        t = thisP->blend;
        s = lbl_1_bss_2B8 - thisP->blend;
        n = lbl_1_bss_2B8;
        thisP->focus.x = (s * pts[minI].x + thisP->from.x * t) / n;
        thisP->focus.y = (s * pts[minI].y + thisP->from.y * t) / n;
        thisP->focus.z = (s * pts[minI].z + thisP->from.z * t) / n;
    }
    fn_1_4834(thisP, maxZ, thisP->focus.z);
}

/* Vector buffer owners: free the buffer, then the object itself. */
M756INTVEC *fn_1_4A20(M756INTVEC *thisP, s16 del)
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

M756INTVEC *fn_1_4AB4(M756INTVEC *thisP, s16 del)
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


/* Unused variant of the camera update: refits the shadow to the four player positions. */
#pragma dont_inline off
void fn_1_50A0(M756CAM *thisP)
{
    M756VPORT vp;
    M756INTVEC list;
    M756INTVEC *lp0;
    M756INTVEC *lp;
    u8 out[4];
    M756SFOCUS *f;
    s32 i;
    Vec pts[4];
    M756SFOCUS *focus2;
    M756SFOCUS *focus1;
    M756SFOCUS *focus3;
    M756SFOCUS *focus4;
    s32 *data;
    s32 *at;

    fn_1_13E90(&vp);
    fn_1_13F9C(&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_900C(pts, out);
    for (i = 0; i < 4; i++) {
        f = (M756SFOCUS *)lbl_1_bss_2C0 + i;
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
    fn_1_22E78(thisP->shadow, (void *)&list, 1);
    if (list.data != 0) {
        data = list.data;
        OpDelete(data);
    }
}
#pragma dont_inline reset

/* Per frame: refits the shadow to the four player positions, runs the state, updates the look. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_5574(M756CAM *self)
{
    M756INTVEC list;
    M756INTVEC *lp0;
    Vec *pt;
    M756INTVEC *lp;
    M756SFOCUS *f;
    s32 i;
    Vec pts[4];
    M756VPORT vp;
    u8 out[4];
    M756SFOCUS *focus2;
    M756SFOCUS *focus1;
    M756SFOCUS *focus3;
    M756SFOCUS *focus4;
    s32 *data;
    s32 *at;

    fn_1_13E90(&vp);
    fn_1_13F9C(&vp, 1);
    lp0 = &list;
    lp = lp0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_900C(pts, out);
    for (i = 0; i < 4; i++) {
        f = (M756SFOCUS *)lbl_1_bss_2C0 + i;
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
    fn_1_22E78(self->shadow, (void *)&list, 1);
    if (list.data != 0) {
        data = list.data;
        OpDelete(data);
    }
    if (*(M756MemFn *)&self->state) {
        (((M756MemObj *)self)->**(M756MemFn *)&self->state)();
    }
    fn_1_158DC(&self->look, 0, 1);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Camera update with a short blend: steps the camera (fn_1_4B40), then moves only 5% of the way from the old view to
   the new one. */
void fn_1_51DC(M725CAMERA *thisP)
{
    M756POSE from;
    M756POSE to;

    fn_1_14C90(&thisP->look, &from);
    fn_1_4B40((M756CAM *)thisP);
    fn_1_14C90(&thisP->look, &to);
    fn_1_14CF4(&thisP->look, &from, &to, 0.05f);
    fn_1_12E68((M756CAMENT *)&thisP->look, 1);
}

void fn_1_524C(u8 *thisP)
{
    fn_1_4B40((M756CAM *)thisP);
    fn_1_12E68((M756CAMENT *)(thisP + 0x10), 1);
}

/* Follow camera: eases 5% of the way toward a view 700 up and 3000 back from the followed object, looking 200 above
   it. */
void fn_1_5288(M725CAMERA *thisP)
{
    Vec *pos = (Vec *)((u8 *)thisP->unk44 + 0x20);
    M756LOOK goal;
    M756POSE from;
    M756POSE to;

    PSVECAdd(pos, &lbl_1_rodata_184, &goal.pos);
    PSVECAdd(pos, &lbl_1_rodata_190, &goal.target);
    goal.up.x = 0.0f;
    goal.up.y = 1.0f;
    goal.up.z = 0.0f;
    fn_1_14C90(&thisP->look, &from);
    fn_1_14C90(&goal, &to);
    fn_1_14CF4(&thisP->look, &from, &to, 0.05f);
    fn_1_12E68((M756CAMENT *)&thisP->look, 1);
}

#pragma dont_inline on
/* Switches the camera to follow `target`: fixed start view, then the follow state. */
void fn_1_5358(M725CAMERA *thisP, void *volatile target)
{
    PSVECAdd(&lbl_1_rodata_1B4, &lbl_1_rodata_19C, &thisP->look.pos);
    PSVECAdd(&lbl_1_rodata_1B4, &lbl_1_rodata_1A8, &thisP->look.target);
    thisP->look.up.x = 0.0f;
    thisP->look.up.y = 1.0f;
    thisP->look.up.z = 0.0f;
    fn_1_12E68((M756CAMENT *)&thisP->look, 1);
    thisP->time = 0;
    thisP->unk44 = (s32)target;
    M756_SET_CB(thisP->state, lbl_1_data_230);
}
#pragma dont_inline reset

void fn_1_5438(void)
{
}

/* DRAFT: adapted from a similar function (REL:fn_1_308C, 92% similar); behavior not verified. */
/* Phase handler: 0 plays the intro camera motion, 2 holds, 4 pans to the overview. */
void fn_1_543C(M725CAMERA *thisP, s32 phase)
{
    switch (phase) {
        case 0:
            fn_1_56CC((M756RIG *)thisP);
            M756_SET_CB(thisP->state, lbl_1_data_23C);
            break;
        case 1:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 2:
            M756_SET_CB(thisP->state, lbl_1_data_248);
            thisP->base.phase &= ~(1L << phase);
            break;
        case 3:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 4:
            thisP->base.phase &= ~(1L << phase);
            break;
    }
}

/* Creates the camera motion model and starts its camera motion. */
void fn_1_56CC(M756RIG *thisP)
{
    s16 mot;

    mot = Hu3DMotionCreate(HuDataSelHeapReadNum(0x860006, 0x10000000, 2));
    thisP->cam = Hu3DModelCameraCreate(mot, 1);
    Hu3DModelLayerSet(thisP->cam, 0);
    Hu3DCameraMotionStart(thisP->cam, 1);
}

void fn_1_5740(M725CAMERA *thisP)
{
    Hu3DModelKill(thisP->camModel);
    thisP->camModel = -1;
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_5778(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M756INTVEC *fn_1_57D4(M756INTVEC *thisP, s16 del)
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

/* vector<4-byte>::insert(pos, n, value) on {cap, count, data}: the value is copied n times at pos; a value that sits in
   the moved tail is shifted with it. Grows when count + n exceeds the capacity (doubling, then the max size). */
#pragma cplusplus on
namespace std {
namespace __VecInsert {
extern "C" char lbl_1_data_285[];
extern "C" char lbl_1_data_268[];
extern "C" void VecInsert(__vector<u32, lbl_1_data_285> *self, u32 *position, u32 count, const u32 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_268);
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

/* Static initializer: construct the two arrays of four 0x10 byte entries. */
void fn_1_5C10(void)
{
    __construct_array(lbl_1_bss_228, fn_1_5C6C, 0, 0x10, 4);
    __construct_array(lbl_1_bss_2C0, fn_1_5C6C, 0, 0x10, 4);
}

void fn_1_5C6C(void)
{
}

/* Sprite holder constructor: registers in the object list and loads the three locked animations. */
M756ANIMS *fn_1_5C70(M756ANIMS *thisP)
{
    s32 i;
    M756ANIMS *self = thisP;
    M756ANIMS *self2 = self;
    ANIMDATA **base2;

    fn_1_1D548((LNODE *)self2);
    self->vtbl = lbl_1_data_50;
    self->unkC = 0;
    fn_1_1D60C(self, &lbl_1_bss_3B4);
    base2 = thisP->anim;
    if (base2 != 0) {
        base2 = (ANIMDATA **)((u8 *)base2 - 0x10);
    }
    lbl_1_bss_1C = (M756ANIMS *)base2;
    thisP->vtbl = lbl_1_data_2A0;
    for (i = 0; i < 3; i++) {
        thisP->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_1C8[i], 0x10000000, HEAP_DATA));
        HuSprAnimLock(thisP->anim[i]);
    }
    return thisP;
}

/* Sprite holder destructor. */
M756ANIMS *fn_1_5D54(M756ANIMS *thisP, s16 del)
{
    s32 i;

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2A0;
        fn_1_6084();
        fn_1_6748();
        for (i = 0; i < 3; i++) {
            HuSprAnimKill(thisP->anim[i]);
        }
        if (thisP->anim != 0) {
            lbl_1_bss_1C = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554(thisP, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

static inline M725FXRES *FxRes(void)
{
    return (M725FXRES *)lbl_1_bss_1C;
}
static inline ANIMDATA *FxResAnim(M725FXRES *res, s32 idx)
{
    return res->anim[idx];
}
ANIMDATA *fn_1_5E24(s32 idx)
{
    M725FXRES *tmp = (M725FXRES *)lbl_1_bss_1C;
    M725FXRES *res = tmp;

    return res->anim[idx];
}

/* Listener: marks the phase as finished. */
void fn_1_5E5C(M725LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
}

/* Registers the two static callback lists. */
void fn_1_5E74(void)
{
    fn_1_6154();
    fn_1_6834();
}

/* Splash particle (size 0x28): one Hu3D particle model in the effect list lbl_1_bss_30C, moved by fn_1_6260. */
typedef struct M756Splash_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ s32 time;
} M756SPLASH; /* size 0x28 */

static inline void SplashModelNew(M756SPLASH *thisP, ANIMDATA *anim)
{
    thisP->model = Hu3DParticleCreate(anim, 10);
}
static inline void FxNodeInit(LNODE *node)
{
    LNODE *n = node;

    fn_1_1D548(n);
}
static inline void SplashBaseInit(M756SPLASH *thisP)
{
    FxNodeInit(&thisP->node);
}
/* Spawns a splash particle at pos moving with vel. */
M756SPLASH *fn_1_5E98(M756SPLASH *thisP, Vec *pos, Vec *vel)
{
    M725FXRES *res;

    SplashBaseInit(thisP);
    thisP->pos = *pos;
    thisP->vel = *vel;
    fn_1_1D60C(thisP, &lbl_1_bss_30C);
    res = FxRes();
    SplashModelNew(thisP, FxResAnim(res, 2));
    Hu3DModelPosSetV(thisP->model, &thisP->pos);
    Hu3DModelLayerSet(thisP->model, 7);
    Hu3DParticleScaleSet(thisP->model, 30.0f + 50.0f * fn_1_21AE8());
    Hu3DParticleHookSet(thisP->model, fn_1_6260);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

void *fn_1_5FC4(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M725FX *fn_1_601C(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1D554(&thisP->node, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_6084(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_30C)) {
        LNODE *tmp = lbl_1_bss_30C.prev;
        LNODE *tmp2 = tmp;
        LNODE *tmp3 = tmp2;
        fn_1_601C((M725FX *)tmp3, 1);
    }
}

void fn_1_6154(void)
{
    fn_1_6E20(&lbl_1_bss_30C, (void (*)(M725SHOT *))fn_1_6184);
}

/* Falling prop update: gravity, move, kill when below the floor. */
void fn_1_6184(M756DROP *thisP)
{
    void *hook = Hu3DData[thisP->model].hookData;

    thisP->vel.y = thisP->vel.y - 0.27240694444444447;
    PSVECAdd(&thisP->vel, &thisP->pos, &thisP->pos);
    Hu3DModelPosSetV(thisP->model, &thisP->pos);
    if (thisP->pos.y < -100.0f && thisP->vel.y < 0.0f) {
        if (thisP != 0) {
            Hu3DModelKill(thisP->model);
            if (thisP != 0) {
                fn_1_1D554(thisP, 0);
            }
            OpDelete(thisP);
        }
    }
}

/* Hooked effect object: draw hook model (drawn by fn_1_6998 through fn_1_6704), a position and its timers. */
typedef struct M756HookFx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756MODELREC model;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ f32 f18;
    /* 0x1C */ f32 f1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
} M756HOOKFX;

extern f32 lbl_1_bss_314; /* splash speed per frame */
extern s8 lbl_1_bss_318; /* lbl_1_bss_314 is set */
extern f32 lbl_1_bss_31C; /* splash spawn radius */
extern s8 lbl_1_bss_320; /* lbl_1_bss_31C is set */
extern GXColor lbl_1_rodata_1EC;

/* Splash particle hook: on the first frame every particle gets a random velocity, spawn offset, white color and
   size; then they move and fade (alpha drops by emitCnt / 4 each frame) until all are gone. */
void fn_1_6260(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = part->data + part->maxCnt;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *d2;
    s32 alpha;

    if (part->count == 0) {
        for (d = part->data; d != end; d++) {
            if (lbl_1_bss_318 == 0) {
                lbl_1_bss_314 = 50.0 / SecToFramesF32(1.0f);
                lbl_1_bss_318 = 1;
            }
            if (lbl_1_bss_320 == 0) {
                lbl_1_bss_31C = 50.0f;
                lbl_1_bss_320 = 1;
            }
            d->vel.x = lbl_1_bss_314 * fn_1_21B48(-1.0f, 1.0f);
            d->vel.y = lbl_1_bss_314 * fn_1_21B48(-1.0f, 1.0f);
            d->vel.z = lbl_1_bss_314 * fn_1_21B48(-1.0f, 1.0f);
            d->pos.x = fn_1_21B48(-lbl_1_bss_31C, lbl_1_bss_31C);
            d->pos.y = fn_1_21B48(4.0f * -lbl_1_bss_31C, 2.0f * lbl_1_bss_31C);
            d->pos.z = fn_1_21B48(-lbl_1_bss_31C, lbl_1_bss_31C);
            d->color.r = lbl_1_rodata_1EC.r;
            d->color.g = lbl_1_rodata_1EC.g;
            d->color.b = lbl_1_rodata_1EC.b;
            d->color.a = lbl_1_rodata_1EC.a;
            d->scale = 30.0f + 50.0f * fn_1_21AE8();
        }
    }
    for (d2 = part->data; d2 != end; d2++) {
        PSVECAdd(&d2->vel, &d2->pos, &d2->pos);
        alpha = d2->color.a;
        alpha -= part->emitCnt / 4;
        if (alpha < 0) {
            alpha = 0;
            d2->scale = 0.0f;
            part->dataCnt = -1;
        }
        d2->color.a = alpha;
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Hooked effect ctor: hook model with this as its data, layer 3, at pos. */
M756HOOKFX *fn_1_655C(M756HOOKFX *thisP, Vec *pos)
{
    M756HOOKFX *self = thisP;

    fn_1_1D548(&self->node);
    fn_1_1EF78(&thisP->model, (void *)fn_1_6704);
    thisP->pos = *pos;
    fn_1_1D60C(&thisP->node, &lbl_1_bss_330);
    fn_1_1F880(&thisP->model, thisP);
    fn_1_1F6D4(&thisP->model, 3);
    thisP->unk24 = 0;
    thisP->unk20 = 0;
    thisP->f18 = 0.0f;
    thisP->f1C = 500.0f;
    return thisP;
}

void *fn_1_6628(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Destructor of a listed object that owns a model record. */
M756MOBJ *fn_1_6680(M756MOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F2F8(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1D554(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Hu3D hook callbacks: the hook data is the class at model + 0x120. */
void fn_1_6704(HU3DMODEL *model, Mtx *mtx)
{
    void *self = model->hookData;

    fn_1_6998(self, mtx);
}

/* Deletes every model object of the list. */
void fn_1_6748(void)
{
    while (!M711_ListEmpty(&lbl_1_bss_330)) {
        LNODE *tmp = lbl_1_bss_330.prev;
        LNODE *tmp2 = tmp;
        M756MOBJ *o = (M756MOBJ *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1F2F8((M756MODELREC *)(&o->model), -1);
                }
            }
            if (o != 0) {
                fn_1_1D554((LNODE *)(&o->node), 0);
            }
            OpDelete(o);
        }
    }
}

void fn_1_6834(void)
{
    fn_1_6E80(&lbl_1_bss_330, fn_1_6864);
}

/* Fade-out state. */
void fn_1_6864(M756FADE *thisP)
{
    fn_1_688C(thisP);
}

/* Fade-out prop update: alpha goes from 255 to 0 over the lifetime, then the prop is deleted. */
void fn_1_688C(M756FADE *thisP)
{
    thisP->cur = thisP->total * ((f32)thisP->frame / SecToFramesF32(1.0f));
    thisP->alpha = (s32)(255.0 * (1.0 - thisP->cur / thisP->total));
    if (thisP->alpha < 0) {
        if (thisP != 0) {
            if (&thisP->model != 0) {
                if (&thisP->model != 0) {
                    fn_1_1F2F8(&thisP->model, -1);
                }
            }
            if (thisP != 0) {
                fn_1_1D554(thisP, 0);
            }
            OpDelete(thisP);
        }
    }
    thisP->frame++;
}

/* Release of the view base: clears the singleton. */
extern GXColor lbl_1_rodata_228;
/* Loads a sprite texture with an identity texture matrix. */
static inline void *MtxAddr(Mtx m)
{
    (void)m; // MATCH HACK
    return m;
}
static inline void HookTexLoad(ANIMDATA *anim, Mtx m)
{
    HuSprTexLoad(anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    PSMTXIdentity(m);
    GXLoadTexMtxImm(MtxAddr(m), 0x1E, GX_MTX2x4);
}
extern GXVtxDescList lbl_1_rodata_22C[];
extern GXVtxAttrFmtList lbl_1_rodata_244[];

/* Draws the hooked effect. */
void fn_1_6998(M756HOOKFX *thisP, Mtx *volatile mtx)
{
    Mtx m;
    GXColor color;
    M725FXRES *res;

    PSMTXScale(m, thisP->f18, 1.0f, thisP->f18);
    PSMTXTransApply(m, m, thisP->pos.x, 0.0f, thisP->pos.z);
    PSMTXConcat(*mtx, m, m);
    GXLoadPosMtxImm(m, 0);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR_NULL, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    res = FxRes();
    HookTexLoad(FxResAnim(res, 1), m);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1E, 0, 0x7D);
    color = lbl_1_rodata_228;
    color.a = thisP->unk24;
    GXSetTevColor(GX_TEVREG0, color);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 0, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 0, GX_TEVPREV);
    GXSetCullMode(GX_CULL_BACK);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetZCompLoc(1);
    GXSetZMode(1, GX_LEQUAL, 0);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_22C);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_244);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXWGFifo.f32 = -0.5f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = -0.5f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 0.5f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = -0.5f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 0.5f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 0.5f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = -0.5f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 0.5f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 1.0f;
}

M756VIEW *fn_1_6DC4(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_6E20(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6FC8(tmp2, end, func);
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_6E80(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1D548(t);
        fn_1_1D63C(list, &tmp);
        goto check; /* rotated loop with the emptiness test expanded (as m701 fn_1_1D8B4) */
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_1D5B8(n);
        fn_1_1D60C(n, list);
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
        fn_1_1D554(&tmp, 0);
    }
}

void *fn_1_6F70(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void fn_1_6FC8(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: two listed singletons registered for destruction at unload. */
void fn_1_7028(void)
{
    LNODE *a = &lbl_1_bss_30C;
    LNODE *b;
    LNODE *a2;
    LNODE *b2;

    fn_1_1D548(a);
    a2 = a;
    fn_1_12038(a2, fn_1_70BC, lbl_1_bss_300);
    b = &lbl_1_bss_330;
    fn_1_1D548(b);
    b2 = b;
    fn_1_12038(b2, fn_1_6F70, lbl_1_bss_324);
}

void *fn_1_70BC(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Spinning prop set destructor: releases the seven models (last first), the view singleton and the list node. */
M756TILTSET *fn_1_7464(M756TILTSET *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2B8;
        if (&thisP->part[6] != 0) {
            if (&thisP->part[6] != 0) {
                fn_1_1F2F8(&thisP->part[6], -1);
            }
        }
        if (&thisP->part[5] != 0) {
            if (&thisP->part[5] != 0) {
                fn_1_1F2F8(&thisP->part[5], -1);
            }
        }
        if (&thisP->part[4] != 0) {
            if (&thisP->part[4] != 0) {
                fn_1_1F2F8(&thisP->part[4], -1);
            }
        }
        if (&thisP->part[3] != 0) {
            if (&thisP->part[3] != 0) {
                fn_1_1F2F8(&thisP->part[3], -1);
            }
        }
        if (&thisP->part[2] != 0) {
            if (&thisP->part[2] != 0) {
                fn_1_1F2F8(&thisP->part[2], -1);
            }
        }
        if (&thisP->part[1] != 0) {
            if (&thisP->part[1] != 0) {
                fn_1_1F2F8(&thisP->part[1], -1);
            }
        }
        if (&thisP->part[0] != 0) {
            if (&thisP->part[0] != 0) {
                fn_1_1F2F8(&thisP->part[0], -1);
            }
        }
        if (&thisP->part[0] != 0) {
            lbl_1_bss_18 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554(&thisP->node, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_75FC(void)
{
    fn_1_7BBC();
}

/* Phase handler: phase 4 deletes the props and hides the wall models. */
void fn_1_761C(M756WALLS *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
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
            fn_1_7AD0();
            fn_1_1F340(&thisP->m12, 1);
            fn_1_1F340(&thisP->m14, 1);
            fn_1_1F340(&thisP->m1C, 1);
            fn_1_1F340(&thisP->m1A, 1);
            fn_1_1F340(&thisP->m18, 1);
            break;
    }
}

void *fn_1_7A78(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Spinning prop set constructor: list node in lbl_1_bss_3B4, seven models, then 30 spinning props on a ring (+-2000 x, z = 1000 steps). */
M756TILTSET *fn_1_7114(M756TILTSET *thisP)
{
    M756TILTSET *self = thisP;
    s32 i;
    u8 *p;
    M756TILT *a;
    M756TILT *b;
    Vec v;
    s16 mdl;
    LNODE *nd;
    s16 mdl0;

    nd = &self->node;
    fn_1_1D548(nd);
    self->vtbl = lbl_1_data_50;
    self->unkC = 0;
    fn_1_1D60C(self, &lbl_1_bss_3B4);
    p = (u8 *)&thisP->part[0];
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_18 = p;
    thisP->vtbl = lbl_1_data_2B8;
    fn_1_1EE94(&thisP->part[0], 0x860000);
    fn_1_1EE94(&thisP->part[1], 0x860001);
    fn_1_1EE94(&thisP->part[2], 0x860002);
    fn_1_1EE94(&thisP->part[3], 0x860013);
    fn_1_1EE94(&thisP->part[4], 0x860003);
    fn_1_1EE94(&thisP->part[5], 0x860004);
    fn_1_1EE94(&thisP->part[6], 0x860005);
    mdl0 = (s16)(s32)thisP->part[0].model;
    mdl = mdl0;
    Hu3DModelLightInfoSet(mdl, 1);
    fn_1_1F6D4(&thisP->part[0], 5);
    fn_1_1F340(&thisP->part[0], 0x40000001);
    fn_1_1F340(&thisP->part[0], 0x40000040);
    fn_1_1FEC0(&thisP->part[0]);
    fn_1_1F340(&thisP->part[0], 0x4000);
    fn_1_1F6D4(&thisP->part[1], 0);
    fn_1_1F340(&thisP->part[1], 0x40000001);
    fn_1_1F340(&thisP->part[1], 0x40000040);
    fn_1_1F340(&thisP->part[1], 0x4000);
    fn_1_1F6D4(&thisP->part[2], 1);
    fn_1_1F340(&thisP->part[2], 0x40000001);
    fn_1_1F340(&thisP->part[2], 0x40000040);
    fn_1_1F340(&thisP->part[2], 0x4000);
    fn_1_1F340(&thisP->part[3], 0x40000040);
    fn_1_1F340(&thisP->part[3], 1);
    fn_1_1F6D4(&thisP->part[4], 0);
    fn_1_1F340(&thisP->part[4], 0x40000001);
    fn_1_1F340(&thisP->part[4], 0x40000040);
    fn_1_1F340(&thisP->part[4], 0x4000);
    fn_1_1F6D4(&thisP->part[5], 0);
    fn_1_1F340(&thisP->part[5], 0x40000001);
    fn_1_1F340(&thisP->part[5], 0x40000040);
    fn_1_1F340(&thisP->part[5], 0x4000);
    fn_1_1F6D4(&thisP->part[6], 0);
    fn_1_1F340(&thisP->part[6], 0x40000001);
    fn_1_1F340(&thisP->part[6], 0x40000040);
    fn_1_1F340(&thisP->part[6], 0x4000);
    for (i = 0; i < 15; i++) {
        v.y = 0.0f;
        v.z = (f32)((i + 1) * 10 * 100);
        v.x = 2000.0f;
        a = OpNew(sizeof(M756TILT));
        if (a != 0) {
            a = fn_1_76B8(a, &thisP->part[3], &v);
        }
        v.x = -2000.0f;
        b = OpNew(sizeof(M756TILT));
        if (b != 0) {
            b = fn_1_76B8(b, &thisP->part[3], &v);
        }
    }
    return thisP;
}

/* Spinning prop setup: model from src, position copied, linked into lbl_1_bss_344; the spin and the start rotation are random phases. */
M756TILT *fn_1_76B8(M756TILT *thisP, M756MODELREC *src, Vec *p)
{
    M756TILT *self = thisP;
    s16 id;
    s16 id2;
    f32 spinX;
    f32 spinZ;
    f64 rotX;
    f64 rotZ;

    fn_1_1D548((LNODE *)self);
    thisP->pos = *p;
    fn_1_1F194(&thisP->model, src);
    fn_1_1D60C(thisP, &lbl_1_bss_344);
    id = (s16)(s32)thisP->model.model;
    id2 = id;
    Hu3DModelScaleSet(id2, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrReset(id2, 1);
    Hu3DModelLayerSet(id2, 2);
    Hu3DModelAttrSet(id2, 0x4000);
    spinX = (fn_1_21B10(300.0f) - 150.0f) / (f32)SecToFrames(1);
    spinZ = (fn_1_21B10(300.0f) - 150.0f) / (f32)SecToFrames(1);
    if (spinX < 0.0f) {
        spinX -= 50.0 / SecToFrames(1);
    }
    if (spinX > 0.0f) {
        spinX += 50.0 / SecToFrames(1);
    }
    if (spinZ < 0.0f) {
        spinZ -= 50.0 / SecToFrames(1);
    }
    if (spinZ > 0.0f) {
        spinZ += 50.0 / SecToFrames(1);
    }
    thisP->spin.x = (f64)spinX;
    thisP->spin.y = 0.0f;
    thisP->spin.z = (f64)spinZ;
    rotZ = fn_1_21B10(360.0f) - 180.0f;
    rotX = fn_1_21B10(360.0f) - 180.0f;
    thisP->rot.x = rotX;
    thisP->rot.y = 0.0f;
    thisP->rot.z = rotZ;
    fn_1_1F460(&thisP->model, &thisP->pos);
    fn_1_1F460(&thisP->model, &thisP->rot);
    return thisP;
}

/* Deletes every spinning prop of the list. */
void fn_1_7AD0(void)
{
    while (!LnEmpty(&lbl_1_bss_344)) {
        LNODE *tmp = lbl_1_bss_344.prev;
        LNODE *tmp2 = tmp;
        M756TILT *o = (M756TILT *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_1F2F8(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_1D554(o, 0);
            }
            OpDelete(o);
        }
    }
}

void fn_1_7BBC(void)
{
    fn_1_7E34(&lbl_1_bss_344, fn_1_7BEC);
}

void fn_1_7BEC(OMOBJ *obj)
{
    fn_1_7C24((M756TILT *)obj);
    fn_1_7D08((M756TILT *)obj);
}

/* Integrates the x and z rotation and wraps both into +-180 degrees. */
void fn_1_7C24(M756TILT *thisP)
{
    thisP->rot.x = thisP->rot.x + thisP->spin.x;
    thisP->rot.z = thisP->rot.z + thisP->spin.z;
    if (thisP->rot.x < -180.0f) {
        thisP->rot.x += 360.0f;
    }
    if (thisP->rot.x > 180.0f) {
        thisP->rot.x -= 360.0f;
    }
    if (thisP->rot.z < -180.0f) {
        thisP->rot.z += 360.0f;
    }
    if (thisP->rot.z > 180.0f) {
        thisP->rot.z -= 360.0f;
    }
}

/* Wobbles the model: rotation follows 10 * sin of the x and z angles, position follows the object. */
void fn_1_7D08(M756TILT *thisP)
{
    Vec v;

    v.x = 10.0 * sin(3.141592653589793 * thisP->rot.x / 180.0);
    v.y = 0.0f;
    v.z = 10.0 * sin(3.141592653589793 * thisP->rot.z / 180.0);
    fn_1_1F4F0(&thisP->model, &v);
    fn_1_1F460(&thisP->model, &thisP->pos);
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_7DD8(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_7E34(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_7E94(tmp2, end, func);
}

void fn_1_7E94(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_7EF4(void)
{
    LNODE *l = &lbl_1_bss_344;
    LNODE *l2;

    fn_1_1D548((M782LNODE *)l);
    l2 = l;
    fn_1_12038(l2, fn_1_7F4C, lbl_1_bss_338);
}

void *fn_1_7F4C(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
f32 fn_1_7FA4(f64 a, f64 b)
{
    s32 ia = M781_AngToFix_v2(a);
    s32 ib = M781_AngToFix_v2(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng_v2(d);
}

/* Angle difference a - b clamped to +-limit. */
f64 fn_1_805C(f64 a, f64 b, f64 limit)
{
    f32 d = fn_1_7FA4(a, b);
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

/* Start position of the player in slot idx. */
void fn_1_81C0(Vec *out, s32 idx)
{
    out->x = (f64)(idx * 800 - 1200);
    out->y = 700.0f;
    out->z = -1000.0f;
}

/* Deletes every player. */
static inline u8 LnEmptyH(LNODE *h)
{
    u8 empty = 0;

    if (h->next == h && h->next == h->prev) {
        empty = 1;
    }
    return empty;
}
void fn_1_8220(void)
{
    while (!LnEmptyH(&lbl_1_bss_36C)) {
        PLAYER *a = (PLAYER *)lbl_1_bss_36C.prev;
        PLAYER *b = a;

        (PLAYER *)fn_1_87D0((M756PLY *)b, 1);
    }
}

/* Loads a character motion and appends its id to the motion list. */
s16 fn_1_891C(M756PLY *thisP, u32 volatile dataNum)
{
    s16 mot = CharMotionCreate(thisP->charNo, dataNum);
    u16 **pd = &thisP->motions.data;
    u16 *pos = *pd + thisP->motions.count;

    fn_1_3950(&thisP->motions, pos, 1, (u16 *)&mot);
    return mot;
}

/* Player destructor: frees the motion table, releases the four model records (last first), unlinks the node. */
extern f32 lbl_1_rodata_340;
extern s32 lbl_1_rodata_2F8[];
extern f32 lbl_1_rodata_2F0, lbl_1_rodata_2F4;
extern s32 lbl_1_rodata_308[];
extern f64 lbl_1_rodata_348;
extern char lbl_1_data_2DC[];
#pragma push
#pragma dont_inline on
M756PLY *fn_1_82C4(M756PLY *thisP, s32 i)
{
    Vec *pv;
    M756S16VEC *vb;
    s32 rank;
    void *data;
    s16 aid;
    char *hook;
    M756PLY *self2;
    M756S16VEC *va;
    s16 id;
    Vec *v1;
    Vec *v2;
    s16 hid;
    s16 mid;
    void *h1;
    void *h2;
    void *h3;
    void *h4;

    self2 = thisP;
    fn_1_1D548((LNODE *)self2);
    thisP->out = 0;
    thisP->top = 0;
    fn_1_1F080(&thisP->model, GwPlayerConf[i].charNo, 2);
    fn_1_1EE94(&thisP->face, lbl_1_rodata_2F8[i]);
    fn_1_1EE94(&thisP->rec68, 0x86000B);
    fn_1_1EE94(&thisP->rec6A, 0x860012);
    thisP->unk74 = 0;
    thisP->unk78 = 0;
    thisP->unk7C = 0;
    thisP->unk80 = 0;
    thisP->unk98 = lbl_1_rodata_340;
    thisP->unkCD = 0;
    thisP->unkEC = lbl_1_rodata_340;
    va = &thisP->motions;
    vb = va;
    vb->unk0 = 0;
    vb->count = 0;
    vb->data = 0;
    fn_1_1D60C(thisP, &lbl_1_bss_36C);
    thisP->idx = i;
    thisP->charNo = GwPlayerConf[i].charNo;
    thisP->teamVal = GwPlayerConf[i].dif;
    if (GwPlayerConf[i].iscom != 0) {
        rank = -1;
    } else {
        rank = GwPlayerConf[i].padNo;
    }
    thisP->rank = rank;
    thisP->curMot = -1;
    thisP->motions.count = 0;
    fn_1_3D00(&thisP->motions, 7);
    fn_1_891C(thisP, 0xAA0074);
    fn_1_891C(thisP, 0xAA0075);
    fn_1_891C(thisP, 0xAA0076);
    fn_1_891C(thisP, 0xAA0020);
    fn_1_891C(thisP, 0xB00000);
    fn_1_891C(thisP, 0xB00006);
    fn_1_891C(thisP, 0xAA0031);
    CharMotionDataClose(thisP->charNo);
    thisP->pos.x = (f64)(i * 800 - 1200);
    thisP->pos.y = lbl_1_rodata_2F0;
    thisP->pos.z = lbl_1_rodata_2F4;
    fn_1_1F6D4(&thisP->model, 6);
    fn_1_1F70C(&thisP->model, 1);
    fn_1_1F460(&thisP->model, &thisP->pos);
    fn_1_1FD98(&thisP->model);
    fn_1_1F6D4(&thisP->face, 6);
    fn_1_1F70C(&thisP->face, 1);
    fn_1_1F340(&thisP->face, 0x40000002);
    fn_1_1FD98(&thisP->face);
    data = HuDataSelHeapReadNum(lbl_1_rodata_308[thisP->charNo], 0x10000000, HEAP_DATA);
    id = (s32)thisP->face.model;
    aid = (s32)Hu3DAnimCreate(data, id, lbl_1_data_2DC);
    Hu3DAnimAttrSet(aid, 1);
    fn_1_1F6D4(&thisP->rec68, 3);
    fn_1_1F70C(&thisP->rec68, 1);
    fn_1_1F340(&thisP->rec68, 0x40000002);
    fn_1_1F6D4(&thisP->rec6A, 7);
    fn_1_1F70C(&thisP->rec6A, 1);
    fn_1_1F340(&thisP->rec6A, 0x40000002);
    fn_1_1F340(&thisP->rec6A, 1);
    thisP->unk84 = lbl_1_rodata_340;
    thisP->unk8C = lbl_1_rodata_340;
    thisP->score = lbl_1_rodata_340;
    M756_SET_CB(thisP->state, lbl_1_data_2D0);
    thisP->unkA0 = thisP->unkA8 = lbl_1_rodata_348;
    thisP->move.x = thisP->move.y = thisP->move.z = lbl_1_rodata_340;
    thisP->home.x = thisP->pos.x;
    thisP->home.y = thisP->pos.y;
    thisP->home.z = thisP->pos.z;
    v1 = &thisP->home;
    v2 = v1;
    pv = v2;
    thisP->prev.x = pv->x;
    thisP->prev.y = pv->y;
    thisP->prev.z = pv->z;
    hook = CharModelItemHookGet(thisP->charNo, 4, 4);
    hid = (s32)thisP->face.model;
    mid = (s32)thisP->model.model;
    Hu3DModelHookSet(mid, hook, hid);
    thisP->flag6C = 1;
    h1 = lbl_1_bss_28;
    h2 = h1;
    fn_1_C04C(h2, thisP->idx, thisP->charNo);
    h3 = lbl_1_bss_28;
    h4 = h3;
    fn_1_C390(h4, thisP->idx, lbl_1_rodata_340);
    fn_1_B288(thisP);
    fn_1_9714(thisP, 0, 0);
    return thisP;
}
#pragma pop
M756PLY *fn_1_87D0(M756PLY *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    u16 **q = &thisP->motions.data;

                    if (*q != 0) {
                        u16 **q2 = &thisP->motions.data;
                        u16 *d = *q2;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->rec6A != 0) {
            if (&thisP->rec6A != 0) {
                fn_1_1F2F8(&thisP->rec6A, -1);
            }
        }
        if (&thisP->rec68 != 0) {
            if (&thisP->rec68 != 0) {
                fn_1_1F2F8(&thisP->rec68, -1);
            }
        }
        if (&thisP->face != 0) {
            if (&thisP->face != 0) {
                fn_1_1F2F8(&thisP->face, -1);
            }
        }
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F2F8(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1D554(&thisP->node, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_8998(void)
{
    fn_1_BCB4(&lbl_1_bss_36C, (void (*)(M725SHOT *))fn_1_92E0);
}

/* Final ranking. Players are sorted by distance (score); in the normal variant the leaders (ties share the top) are
 * flagged `top` and added as winners, all four tied gives everyone place 3. The group variant (flag 0x30002) stores
 * the score in GwPlayer[].mgScore. Places go to GwPlayer[].mgCoinBonus (ties share a place) outside battle games.
 * Written as C++ (declarations after statements; the order table is initialized after the list walk starts). */
#pragma cplusplus on
extern "C" void fn_1_89C8(void)
{
    s32 i;
    s32 b;
    LNODE *it = LnFirstChk(&lbl_1_bss_36C);
    LNODE *end = &lbl_1_bss_36C;
    s32 tied;
    s32 w;
    s32 k;
    s32 d;
    s32 rank;
    s32 a;
    M756PLY *plist[4];
    s32 score[4];

    lbl_1_bss_35C = 0;
    s32 order[4] = { 0, 1, 2, 3 };
    s32 n = 0;

    for (i = 0; it != end; it = LnNext(it)) {
        plist[i] = (M756PLY *)it;
        score[i] = ((M756PLY *)it)->score;
        i++;
    }
    for (a = 0; a < 3; a++) {
        for (b = 0; b < 3; b++) {
            if (score[b] < score[b + 1]) {
                s32 t1 = score[b];
                s32 t2 = score[b + 1];

                score[b] = t2;
                score[b + 1] = t1;
                t1 = order[b];
                t2 = order[b + 1];
                order[b] = t2;
                order[b + 1] = t1;
            }
        }
    }
    if (_CheckFlag(0x30002) == 0) {
        tied = 1;
        for (k = 1; k < 4; k++) {
            if (score[0] == score[k]) {
                tied++;
            }
        }
        if (tied == 4) {
            for (d = 0; d < 4; d++) {
                s32 idx = plist[order[d]]->idx;

                if (_CheckFlag(0x10010) == 0) {
                    GwPlayer[idx].mgCoinBonus = 3;
                }
            }
            return;
        }
        if (tied == 1) {
            lbl_1_bss_35C = plist[order[0]];
        }
        for (w = 0; w < tied; w++) {
            plist[order[w]]->top = 1;
            GameShell_WinnerAdd(plist[order[w]]->idx);
        }
    } else {
        for (i = 0; i < 4; i++) {
            s32 idx;
            s32 sc;

            sc = score[i];
            idx = plist[order[i]]->idx;
            GwPlayer[idx].mgScore = sc;
            printf((char *)lbl_1_data_2E0, plist[order[i]]->idx, score[i]);
        }
    }
    rank = 0;
    for (i = 0; i < 4; i++) {
        s32 idx = plist[order[i]]->idx;

        if (_CheckFlag(0x10010) == 0) {
            GwPlayer[idx].mgCoinBonus = rank;
        }
        printf((char *)lbl_1_data_2EE, plist[order[i]]->idx, rank, score[i]);
        if (i < 3 && score[i] != score[i + 1]) {
            rank++;
        }
    }
}
#pragma cplusplus reset

/* Run score: score of the first player flagged as top with a valid rank (0 when none). */
s32 Players_RunScore(void)
{
    LNODE *end;
    LNODE *first;
    LNODE *f2;
    LNODE *it;
    LNODE *nx;

    first = lbl_1_bss_36C.next;
    f2 = first;
    it = f2;
    end = &lbl_1_bss_36C;
    while (it != end) {
        if (((M756PLY *)it)->top != 0 && ((M756PLY *)it)->rank >= 0) {
            return (s32)((M756PLY *)it)->score;
        }
        nx = it->next;
        it = nx;
    }
    return 0;
}

/* Finishes every player, then hands the camera object its final target. */
void fn_1_8E70(void)
{
    LNODE *end;
    LNODE *first;
    LNODE *f2;
    LNODE *it;
    LNODE *nx;
    void *t1;
    void *t2;

    first = lbl_1_bss_36C.next;
    f2 = first;
    it = f2;
    end = &lbl_1_bss_36C;
    while (it != end) {
        fn_1_8EF8((M756PLY *)it);
        nx = it->next;
        it = nx;
    }
    t1 = lbl_1_bss_20;
    t2 = t1;
    fn_1_5358(t2, lbl_1_bss_35C);
}

/* Places the finished player on the podium line and arms the cheer state. */
void fn_1_8EF8(M756PLY *p)
{
    f64 x;

    fn_1_1FE90(&p->face);
    fn_1_1F340(&p->face, 1);
    fn_1_1FD98(&p->model);
    x = -300.0 + (f64)(p->idx * 200);
    p->goal.x = x;
    p->goal.y = 700.0f;
    p->goal.z = -1000.0f;
    p->unk88 = p->unk90 = 0.0f;
    fn_1_9714(p, 4, 0);
    M756_SET_CB(p->state, lbl_1_data_30C);
}

/* Copies each player's home position and out flag into the two arrays. */
void fn_1_900C(Vec *pos, u8 *out)
{
    LNODE *end;
    LNODE *first;
    LNODE *f2;
    LNODE *it;
    LNODE *nx;
    s32 i;

    first = lbl_1_bss_36C.next;
    f2 = first;
    it = f2;
    end = &lbl_1_bss_36C;
    i = 0;
    while (it != end) {
        pos[i].x = ((M756PLY *)it)->home.x;
        pos[i].y = ((M756PLY *)it)->home.y;
        pos[i].z = ((M756PLY *)it)->home.z;
        out[i] = ((M756PLY *)it)->out;
        nx = it->next;
        it = nx;
        i++;
    }
}

void fn_1_90A4(M756PLY *p)
{
    fn_1_9660(p, 4, 0);
}

/* Idle state entry. */
void fn_1_90D4(M756PLY *p)
{
    fn_1_9660(p, 0, 0);
    if (fn_1_1E180() == 2) {
        M756_SET_CB(p->state, lbl_1_data_318);
    }
}

/* Plays the finish motion of every player; returns 1 when nobody counted as top. */
u8 fn_1_9150(void)
{
    M756PLY *p;
    u8 none;
    s32 n;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    s16 order[4];

    tmp = lbl_1_bss_36C.next;
    tmp2 = tmp;
    p = (M756PLY *)tmp2;
    end = &lbl_1_bss_36C;
    none = 1;
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        order[n++] = p->charNo;
        if (p->top != 0) {
            fn_1_91F8(p);
            none = 0;
        } else {
            fn_1_926C(p);
        }
        next = ((LNODE *)p)->next;
        p = (M756PLY *)next;
    }
    return none;
}

void fn_1_91F8(M756PLY *thisP)
{
    M756_SET_CB(thisP->state, lbl_1_data_324);
}

void fn_1_923C(M756PLY *thisP)
{
    fn_1_9660(thisP, 5, 1);
}

void fn_1_926C(M756PLY *thisP)
{
    M756_SET_CB(thisP->state, lbl_1_data_330);
}

void fn_1_92B0(M756PLY *p)
{
    fn_1_9660(p, 6, 1);
}

/* Player update: run the state delegate, count frames, update the pose and the rumble. */
#pragma cplusplus on
extern "C" void fn_1_92E0(M756PLY *p)
{
    (((M756MemObj *)p)->**(M756MemFn *)&p->state)();
    p->unk78++;
    fn_1_9334(p);
    fn_1_95D0(p);
}
#pragma cplusplus reset

/* Rumbles the player's pad while a rumble count is left and the player still has a rank. */
void fn_1_95D0(M756PLY *p)
{
    volatile s32 tmp;
    u8 ok;

    tmp = 0;
    ok = fn_1_BB70(p);
    if (ok == 0 || p->unk7C == 0) {
        return;
    }
    if (p->rank >= 0) {
        p->unk7C--;
        omVibrate((s16)p->idx, 20, 7, 3);
    }
}

/* Switches the character to motion idx with a blend (looping unless loop is set). */
void fn_1_9660(M756PLY *p, s32 idx, u8 loop)
{
    s16 *m = (s16 *)fn_1_38D8(&p->motions, idx);
    s16 motion = *m;
    u32 attr;

    if (p->curMot != idx) {
        fn_1_1F378(&p->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(p->charNo, motion, 0.0f, 8.0f, attr);
        p->curMot = idx;
    }
}

/* Switches the character to motion idx without a blend. */
void fn_1_9714(M756PLY *p, s32 idx, u8 unused)
{
    s16 *m = (s16 *)fn_1_38D8(&p->motions, idx);
    s16 motion = *m;

    if (p->curMot != idx) {
        fn_1_1F378(&p->model, 0x40000002);
        CharMotionSet(p->charNo, motion);
        p->curMot = idx;
    }
}

/* Stand-up state entry: back to motion 0, then arm the next state in versus mode. */
void fn_1_979C(M756PLY *p)
{
    s16 *m = (s16 *)fn_1_38D8(&p->motions, 0);
    s16 motion = *m;

    if (p->curMot != 0) {
        fn_1_1F378(&p->model, 0x40000002);
        CharMotionShiftSet(p->charNo, motion, 0.0f, 8.0f, 0x40000001);
        p->curMot = 0;
    }
    if (fn_1_1E180() == 2) {
        M756_SET_CB(p->state, lbl_1_data_33C);
    }
}

extern f32 lbl_1_bss_374; /* flight motion frame step per game frame */
extern s8 lbl_1_bss_378; /* lbl_1_bss_374 is set */
void fn_1_B72C(M756PLY *thisP, Vec *stick);

static inline void PlyMotionShift(M756PLY *p, s32 idx, u32 attr)
{
    s16 *m = (s16 *)fn_1_38D8(&p->motions, idx);
    s16 motion = *m;

    if (p->curMot != idx) {
        fn_1_1F378(&p->model, 0x40000002);
        CharMotionShiftSet(p->charNo, motion, 0.0f, 8.0f, attr);
        p->curMot = idx;
    }
}

/* Flying state: reads the stick, runs the flight step, then picks the motion: 3 once released from the hook, 1
   before the start line, else the flight motion (2) whose shown frame follows the stick (1 up, 10 level, 20 down)
   at 60 frames per second. */
void fn_1_9880(M756PLY *thisP)
{
    Vec stick;
    u8 unused = 0;

    fn_1_B72C(thisP, &stick);
    fn_1_AACC(thisP, &stick.x);
    thisP->prev.x = thisP->pos.x;
    thisP->prev.y = thisP->pos.y;
    thisP->prev.z = thisP->pos.z;
    if (thisP->flag6C == 0) {
        PlyMotionShift(thisP, 3, 0x40000001);
        return;
    }
    if (thisP->pos.z < 0.0f) {
        PlyMotionShift(thisP, 1, 0x40000001);
        thisP->padCC = 0;
        thisP->motTime = 10.0f;
    } else {
        f32 target = 10.0f;
        f32 x;
        f32 ax;

        PlyMotionShift(thisP, 2, 0x40000001);
        x = stick.x;
        if (x < 0.0f) {
            ax = -x;
        } else {
            ax = x;
        }
        if (ax > 0.1) {
            if (stick.x > 0.0f) {
                target = 1.0f;
            } else {
                target = 20.0f;
            }
        }
        if (lbl_1_bss_378 == 0) {
            lbl_1_bss_374 = 60.0 / SecToFramesF(1.0);
            lbl_1_bss_378 = 1;
        }
        if (thisP->motTime > target) {
            thisP->motTime -= lbl_1_bss_374;
            if (thisP->motTime < target) {
                thisP->motTime = target;
            }
        } else {
            thisP->motTime += lbl_1_bss_374;
            if (thisP->motTime > target) {
                thisP->motTime = target;
            }
        }
        CharMotionStartEndSet(thisP->charNo, thisP->motTime, thisP->motTime);
        CharMotionTimeSet(thisP->charNo, thisP->motTime);
    }
}

/* 1 once all four players are out. */
u8 Players_AllOut(void)
{
    M756PLY *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    s32 n;

    tmp = lbl_1_bss_36C.next;
    tmp2 = tmp;
    p = (M756PLY *)tmp2;
    end = &lbl_1_bss_36C;
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->out != 0) {
            n++;
        }
        next = ((LNODE *)p)->next;
        p = (M756PLY *)next;
    }
    if (n == 4) {
        return 1;
    }
    return 0;
}

void fn_1_9C6C(M756CTRL *thisP)
{
    M756_SET_CB(thisP->cb, lbl_1_data_348);
}

/* Unused early version of the flight step (fn_1_AACC): pitch from the input, gravity on the speeds only. */
void fn_1_9CB0(M756PLY *thisP, f32 input)
{
    f64 s;

    if (thisP->pos.z < 0.0f) {
        thisP->unkA0 += 1.0 / 900.0;
        thisP->unk8C = 0.0f;
    } else {
        if (input < 0.0f && thisP->unk8C < 0.0f) {
            input *= (10.0f + thisP->unk8C) / 10.0f;
        }
        if (input > 0.0f && thisP->unk8C > 0.0f) {
            input *= (75.0f + -thisP->unk8C) / 75.0f;
        }
        thisP->unk8C += (1.0 / 60.0) * (50.0f * input);
    }
    if (thisP->unk8C > 75.0f) {
        thisP->unk8C = 75.0f;
    }
    if (thisP->unk8C < -10.0f) {
        thisP->unk8C = -10.0f;
    }
    s = sin(M_PI * thisP->unk8C / 180.0);
    thisP->unkA0 += (9.80665 / 3600.0) * s;
    thisP->unkA8 -= (9.80665 / 3600.0) * (1.0 - s);
    if (thisP->pos.z < 0.0f && thisP->unkA8 < 0.0) {
        thisP->unkA8 = 0.0;
    }
    thisP->unkB0 = 60.0 * thisP->unkA0;
    thisP->unkB8 = 60.0 * thisP->unkA8;
}

/* Angle difference a - b clamped to +-limit. */
/* Integrates unkA0 / unkA8 from the squared rates unkB0 / unkB8: tilt (unkEC) drag, stronger below the floor. */
void fn_1_9F50(M756PLY *thisP)
{
    f64 vx = thisP->unkB0;
    f64 vx2 = vx * vx;
    f64 vy = thisP->unkB8;
    f64 vy2 = vy * vy;
    f64 drag;
    f64 k;
    f64 c;

    drag = 0.002 * fabs(thisP->unkEC);
    k = 1.0;
    if (thisP->pos.y < 0.0f) {
        k = 1.0 + -thisP->pos.y;
    }
    if (thisP->unkA0 > 0.0) {
        c = -0.01 - drag;
    } else {
        c = 0.02;
    }
    thisP->unkA0 = thisP->unkA0 + 0.0002777777777777778 * (vx2 * (c * k));
    if (thisP->unkA8 > 0.0) {
        c = -0.02;
    } else {
        c = 0.02;
    }
    thisP->unkA8 = thisP->unkA8 + 0.0002777777777777778 * (vy2 * (c * k));
}

/* Adds the per-frame drag term to unkA8: grows below height 250 and with unkB0 squared. */
void fn_1_A118(M756PLY *thisP)
{
    f64 k = 1.0;
    f64 v;
    f64 a;

    if (thisP->pos.y < 250.0 && thisP->pos.y > 0.0f) {
        k = 1.0 + 0.5 * (250.0 - thisP->pos.y) / 250.0;
    }
    v = thisP->unkB0;
    a = 0.01 * -thisP->unkEC + 0.11 * k;
    thisP->unkA8 = thisP->unkA8 + 0.0002777777777777778 * (a * (v * v));
}

/* Signed angle difference a - b (through 16 bit units). */
static inline f32 AngDiffDeg(f32 a, f32 b)
{
    s32 ia = M781_AngToFix_v2(a);
    s32 ib = M781_AngToFix_v2(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng_v2(d);
}

/* Flight step, angle of attack: unkEC = pitch (unk8C) minus the heading of the velocity in the YZ plane (0 while
   nearly at rest). */
void fn_1_A228(M756PLY *thisP)
{
    f32 heading = 0.0f;
    f32 lenSq = thisP->move.y * thisP->move.y + thisP->move.z * thisP->move.z;

    if (lenSq > 1.0) {
        heading = 180.0 * (atan2(-thisP->move.y, thisP->move.z) / M_PI);
    }
    thisP->unkEC = AngDiffDeg(thisP->unk8C, heading);
}

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
extern Vec lbl_1_data_354;    /* pitch axis (x) */
extern Vec lbl_1_data_360[5]; /* splash offsets */
extern const Vec lbl_1_rodata_440;

/* Move step: velocity from speed and pitch, height and distance, then the fall into the water (score, hook release,
   sinking) and the splash on the surface. */
#pragma dont_inline on
void fn_1_A3E8(M756PLY *thisP)
{
    Mtx rot;
    Vec in;
    Vec out;
    Vec scale;
    Vec vel;
    Vec spos;
    Vec pos;
    f32 score;
    f32 score2;
    f32 pitch;
    f32 absPitch;
    s32 i;
    M756HOOKFX *fx;
    M756SPLASH *splash;
    void *h1;
    u8 *h2;
    HU3D_MODELID mid;
    void *h3;
    u8 *h4;

    in.x = 0.0f;
    in.z = 100.0 * thisP->unkA0;
    in.y = 100.0 * thisP->unkA8;
    PSMTXRotAxisRad(rot, &lbl_1_data_354, 0.017453292f * thisP->unk8C);
    PSMTXMultVecSR(rot, &in, &out);
    thisP->move.y = 0.5 * (thisP->move.y + out.y);
    thisP->move.z = 0.5 * (thisP->move.z + out.z);
    if (thisP->pos.z > 0.0f) {
        thisP->pos.y += thisP->move.y;
    } else if (thisP->move.y < 0.0f) {
        thisP->move.y = 0.0f;
    }
    if (thisP->pos.y < -200.0f) {
        if (thisP->out == 0) {
            thisP->out = 1;
            if (thisP->pos.z > thisP->unk98) {
                thisP->unk98 = thisP->pos.z;
            }
            thisP->score = thisP->unk98;
            score = thisP->unk98;
            if (score < 0.0f) {
                score = 0.0f;
            }
            h1 = lbl_1_bss_28;
            h2 = h1;
            fn_1_C390(h2, thisP->idx, score);
        }
        thisP->pos.y = -200.0f;
        thisP->move.y = 0.0f;
        thisP->move.z = 0.0f;
        if (thisP->flag6C != 0) {
            thisP->flag6C = 0;
            thisP->goal.x = thisP->pos.x;
            thisP->goal.y = thisP->pos.y;
            thisP->goal.z = thisP->pos.z;
            thisP->unk88 = thisP->unk84;
            thisP->unk90 = thisP->unk8C;
            mid = (s32)thisP->model.model;
            Hu3DModelHookReset(mid);
        } else {
            thisP->unk88 -= 180.0f / SecToFramesF32(1.0f);
            if (thisP->unk88 < -90.0f) {
                thisP->unk88 = -90.0f;
            }
            thisP->unk90 *= 0.9;
            if ((thisP->goal.y += 3.0f) < 0.0f) {
                thisP->goal.z += 2.0f;
                thisP->goal.x -= 4.0f;
            } else {
                thisP->goal.y = 0.0f;
            }
            if (thisP->goal.y > -30.0f && (thisP->unk78 & 0x1F) == 0) {
                fx = (M756HOOKFX *)OpNew(sizeof(M756HOOKFX));
                if (fx != 0) {
                    fx = fn_1_655C(fx, &thisP->goal);
                }
                (void)fx; // MATCH HACK
            }
        }
    } else if (thisP->out == 0) {
        thisP->pos.z += thisP->move.z;
        if (thisP->pos.z > thisP->unk98) {
            thisP->unk98 = thisP->pos.z;
        }
        score2 = thisP->unk98;
        if (score2 < 0.0f) {
            score2 = 0.0f;
        }
        h3 = lbl_1_bss_28;
        h4 = h3;
        fn_1_C390(h4, thisP->idx, score2);
    }
    if (thisP->pos.y > 0.0f) {
        thisP->unk80 = 0;
    } else if (thisP->unk80 == 0) {
        fn_1_EE68(1, 0x6A3, &thisP->pos);
        fn_1_1F378(&thisP->rec6A, 1);
        fn_1_1F378(&thisP->rec6A, 0x40000002);
        scale = lbl_1_rodata_440;
        pitch = thisP->unk8C;
        if (pitch < 0.0f) {
            absPitch = -pitch;
        } else {
            absPitch = pitch;
        }
        scale.y = 0.5f + absPitch / 30.0f;
        scale.z = cos(M_PI * thisP->unk8C / 180.0);
        fn_1_1F60C(&thisP->rec6A, &scale);
        thisP->unk80 = 1;
        thisP->unk7C = SecToFramesF(0.5);
        vel = thisP->move;
        vel.z *= 0.5f;
        vel.y *= -1.0f;
        vel.y += 100.0f / SecToFramesF32(1.0f);
        for (i = 0; i < 5; i++) {
            spos = thisP->pos;
            spos.x += lbl_1_data_360[i].x;
            spos.y = 0.0f;
            spos.z += lbl_1_data_360[i].z * cos(M_PI * thisP->unk8C / 180.0);
            splash = (M756SPLASH *)OpNew(sizeof(M756SPLASH));
            if (splash != 0) {
                splash = fn_1_5E98(splash, &spos, &vel);
            }
        }
    }
    pos = thisP->pos;
    pos.y = 0.0f;
    fn_1_1F460(&thisP->rec6A, &pos);
}
#pragma dont_inline reset

/* Flight physics step: pitch (unk8C) from the stick, speeds unkA0 (forward) / unkA8 (vertical) from gravity, lift
   and drag, then the move (fn_1_A3E8). */
s32 fn_1_AACC(M756PLY *thisP, f32 *stick)
{
    f32 input;
    f64 s;

    if (thisP->pos.z > 500.0f) {
        fn_1_1FE90(&thisP->model);
    }
    if (thisP->pos.y < -100.0f) {
        *stick = 0.0f;
    }
    input = *stick;
    if (thisP->pos.z < 0.0f) {
        thisP->unkA0 += 1.0 / 900.0;
        thisP->unk8C = 0.0f;
    } else {
        if (input < 0.0f && thisP->unk8C < 0.0f) {
            input *= (10.0f + thisP->unk8C) / 10.0f;
        }
        if (input > 0.0f && thisP->unk8C > 0.0f) {
            input *= (75.0f + -thisP->unk8C) / 75.0f;
        }
        thisP->unk8C += (1.0 / 60.0) * (50.0f * input);
    }
    if (thisP->unk8C > 75.0f) {
        thisP->unk8C = 75.0f;
    }
    if (thisP->unk8C < -10.0f) {
        thisP->unk8C = -10.0f;
    }
    s = sin(M_PI * thisP->unk8C / 180.0);
    thisP->unkA0 += (9.80665 / 3600.0) * s;
    thisP->unkA8 -= (9.80665 / 3600.0) * (1.0 - s);
    if (thisP->pos.z < 0.0f && thisP->unkA8 < 0.0) {
        thisP->unkA8 = 0.0;
    }
    thisP->unkB0 = 60.0 * thisP->unkA0;
    thisP->unkB8 = 60.0 * thisP->unkA8;
    fn_1_A228(thisP);
    fn_1_A118(thisP);
    fn_1_9F50(thisP);
    if (thisP->pos.y < -100.0f) {
        thisP->unk8C -= (1.0 / 60.0) * thisP->unk8C;
    } else if (thisP->unkA0 < 0.0) {
        thisP->unk8C -= (1.0 / 60.0) * (3000.0 * thisP->unkA0);
        if (thisP->unk8C > 75.0f) {
            thisP->unk8C = 75.0f;
        }
    }
    fn_1_A3E8(thisP);
    return 1;
}

/* COM tuning by difficulty (teamVal): random thresholds, decay and gains for the player AI. */
void fn_1_B288(M756PLY *thisP)
{
    f32 gain;

    thisP->unkE8 = 0.0f;
    thisP->unkD8 = 100.0 * (lbl_1_rodata_4B0[thisP->teamVal] + (3.5 + fn_1_21B10(lbl_1_rodata_4A0[thisP->teamVal])));
    thisP->unkD4 = lbl_1_rodata_4D0[thisP->teamVal] + fn_1_21B10(lbl_1_rodata_4C0[thisP->teamVal]);
    thisP->unkDC = 0.15 + fn_1_21B10(0.1f);
    thisP->unkE0 = 4.0 + fn_1_21B10(4.0f);
    thisP->unkE4 = 0.05 + fn_1_21B10(0.15f);
    gain = 100.0f * lbl_1_rodata_4E0[thisP->teamVal];
    thisP->unkD0 = 8.0f + gain * fn_1_21B10(2.0f);
}

/* Updates unkE8: set from the shortfall of unk8C below unkD4, otherwise decays by unkDC; capped at 1. Also flags
   unkCD when the player is below unkD8. */
f32 fn_1_B434(M756PLY *thisP)
{
    f32 unused = 0.0f;

    if (thisP->pos.y < thisP->unkD8) {
        thisP->unkCD = 1;
    }
    if (thisP->unk8C < thisP->unkD4) {
        thisP->unkE8 = 0.016666666666666666 * (40.0f * (thisP->unkD4 - thisP->unk8C));
    } else {
        thisP->unkE8 = thisP->unkE8 - (f64)(thisP->unkE8 * thisP->unkDC);
    }
    if (thisP->unkE8 > 1.0f) {
        thisP->unkE8 = 1.0f;
    }
    return thisP->unkE8;
}

/* COM steering input into *out: none past unkD0; before the trigger (unkCD) the fn_1_B434 ramp; afterwards a
   difficulty dependent correction, clamped to +-1. */
void fn_1_B4F8(M756PLY *thisP, f32 *out)
{
    f32 limit;

    if (thisP->unkD0 > thisP->pos.z) {
        *out = 0.0f;
        return;
    }
    if (!thisP->unkCD) {
        *out = fn_1_B434(thisP);
        return;
    }
    switch (thisP->teamVal) {
        case 0:
            thisP->unkE8 = thisP->unkE4 * -(thisP->unk8C + thisP->unkE0);
            break;
        case 1:
            thisP->unkE8 = -thisP->unk8C * thisP->unkE4;
            break;
        case 2:
        case 3:
            limit = 5.5f;
            if (thisP->teamVal == 2) {
                limit = 6.5f;
            }
            if (thisP->unk8C > limit) {
                thisP->unkE8 = -0.1 * thisP->unk8C;
            } else {
                thisP->unkE8 = 0.0f;
            }
            break;
    }
    if (thisP->unkE8 > 1.0f) {
        thisP->unkE8 = 1.0f;
    }
    if (thisP->unkE8 < -1.0f) {
        thisP->unkE8 = -1.0f;
    }
    *out = thisP->unkE8;
}

/* Stick input while the game runs (mode 2): COM players (rank < 0) steer with fn_1_B4F8, humans use the stick y
   (pushed up = negative) when it dominates x. */
void fn_1_B72C(M756PLY *thisP, Vec *stick)
{
    f32 sx;
    f32 sy;
    f32 unused; /* set but never read */

    stick->x = 0.0f;
    stick->y = 0.0f;
    stick->z = 0.0f;
    if (fn_1_1E180() == 2) {
        sx = 0.0f;
        unused = 0.0f;
        sy = 0.0f;
        if (thisP->rank < 0) {
            fn_1_B4F8(thisP, &stick->x);
        } else {
            sx = HuPadStkXf[thisP->rank];
            sy = HuPadStkYf[thisP->rank];
            if (fabs(sy) > fabs(sx)) {
                sx = -sy;
            }
            stick->x = (f64)sx; // MATCH HACK
            stick->y = 0.0f;
            stick->z = 0.0f;
        }
    }
}

/* Heading (degrees) of the player's XZ position, in (-180, 180]. */
f32 fn_1_BAA8(M756PLY *thisP)
{
    f32 x = thisP->pos.x;
    f32 z = thisP->pos.z;
    f32 ang = 90.0 + 180.0 * (atan2(x, z) / M_PI);

    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    return ang;
}

u8 fn_1_BB70(M756PLY *p)
{
    return 1;
}

void *fn_1_BB78(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Static initializer: wait times and the player list, destroyed at unload. */
void fn_1_BBD0(void)
{
    LNODE *a;
    LNODE *a2;

    lbl_1_bss_350 = SecToFrames(2);
    lbl_1_bss_354 = 210;
    lbl_1_bss_358 = 210;
    a = &lbl_1_bss_36C;
    fn_1_1D548(a);
    a2 = a;
    fn_1_12038(a2, fn_1_BC5C, lbl_1_bss_360);
}

void *fn_1_BC5C(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void fn_1_BCB4(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_BD14(tmp2, end, func);
}

void fn_1_BD14(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* HUD constructor. */
HUD *fn_1_BD74(HUD *thisP)
{
    HUD *self = thisP;
    HUD *self2 = self;
    s32 i;
    u8 *p;

    fn_1_1D548(&self2->node);
    self->vtbl = lbl_1_data_50;
    self->flags = 0;
    fn_1_1D60C(&self->node, &lbl_1_bss_3B4);
    p = (u8 *)&thisP->on;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_28 = p;
    thisP->vtbl = lbl_1_data_424;
    thisP->on = 0;
    for (i = 0; i < 4; i++) {
        M756HPANEL *panel = &thisP->panel[i];

        panel->val = 0.0f;
    }
    return thisP;
}

/* Lays out panel `idx` around (x, y) with the given text width and height, clamped to the screen. */
void fn_1_BE3C(HUD *hud, int idx, u8 wide, f32 x, f32 y, f32 w, f32 h)
{
    M756HPANEL *p = &hud->panel[idx];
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
    p->bx = x;
    p->by = y;
    p->sx = sx;
    p->sy = y;
}

/* Creates the panel of player `idx` at its corner of the screen. */
void fn_1_C04C(HUD *hud, int idx, int chr)
{
    M756HPANEL *p;
    MGSCORE *score;

    fn_1_BE3C(hud, idx, 1, lbl_1_rodata_568[idx][0], lbl_1_rodata_568[idx][1], 116.0f, 48.0f);
    p = &hud->panel[idx];
    p->box = MgScoreBoxCreateChar((s16)p->width, 0x30, chr);
    MgScoreBoxTPLvlSet(p->box, 0.0f);
    MgScoreBoxDispSet(p->box, 0);
    MgScoreBoxCharColorSet(p->box, idx);
    MgScoreBoxPosSet(p->box, p->bx, p->by);
    score = p->score = MgScoreCreate(0xBA0019, 0xBA001E, 0);
    MgScoreDigitNumSet(score, 5);
    MgScoreSpeedSet(score, 2);
    MgScoreDispOff(score);
    MgScorePosSet(score, p->sx, p->sy);
    MgScoreColorSet(score, 255, 216, 21);
    p->chr = chr;
    p->value = 0;
}

/* Stores the integer part of value in the idx-th panel (stride 0x28). */
void fn_1_C390(u8 *hud, s32 idx, f32 value)
{
    *(s32 *)(hud + idx * 0x28 + 0x24) = (s32)value;
}

/* Shows one score panel with its current value. */
void fn_1_C3B4(M756HUD *hud, M756HPANEL *p)
{
    MgScoreBoxDispSet(p->box, 1);
    MgScoreBoxTPLvlSet(p->box, 1.0f);
    MgScoreValueNowSet(p->score, p->value);
    MgScoreDispOn(p->score);
    MgScoreTPLvlSet(p->score, 1.0f);
}

/* Shows all four score panels when the HUD is on. */
void fn_1_C424(M756HUD *hud)
{
    s32 i;

    if (hud->on != 0) {
        for (i = 0; i < 4; i++) {
            M756HPANEL *p = &hud->panel[i];

            MgScoreBoxDispSet(p->box, 1);
            MgScoreBoxTPLvlSet(p->box, 1.0f);
            MgScoreValueNowSet(p->score, p->value);
            MgScoreDispOn(p->score);
            MgScoreTPLvlSet(p->score, 1.0f);
        }
    }
}

/* Phase handler: clears the phase bit; phase 2 sets the done flag. */
void fn_1_C4D0(M756PHASE *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            thisP->flag = 1;
            break;
        case 3:
            break;
        case 4:
            break;
    }
}

void fn_1_C8D8(M756DISP *d, s32 value)
{
    d->value = value;
    d->on = 1;
}

/* Pulses the record display between scale 1.0 and 1.2 and refreshes the shown value. */
void fn_1_C8E8(M756DISP *d)
{
    if (d->on != 0) {
        if (d->grow != 0) {
            if ((d->scale += 0.02f) >= 1.2f) {
                d->scale = 1.2f;
                d->grow = 0;
            }
        } else {
            if ((d->scale -= 0.04f) <= 1.0f) {
                d->scale = 1.0f;
                d->grow = 1;
            }
        }
        MgScoreDigitScaleSet(d->score, d->scale, d->scale);
        HuSprScaleSet(d->spr, 0, d->scale, d->scale);
    }
    MgScoreValueNowSet(d->score, d->value);
    MgScoreDispOn(d->score);
}

/* Phase handler: every phase finishes at once. */
void fn_1_C9F4(M725FIELD *thisP, s32 phase)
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

/* Camera destructor. */
CAM *fn_1_CA1C(CAM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_424;
        if (&thisP->viewW != 0) {
            lbl_1_bss_28 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554(&thisP->node, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern u8 lbl_1_data_410[];

/* Best-score display ctor: label sprite (wide or narrow) at (288, 55), record icon and a 5 digit score after it. */
static inline void DispNodeInit(M756DISP *n)
{
    fn_1_1D548(&n->node);
}
static inline void DispBaseInit(M756DISP *l)
{
    M756DISP *base = l;

    DispNodeInit(base);
    base->vtbl = lbl_1_data_50;
    base->unkC = 0;
    fn_1_1D60C(&base->node, &lbl_1_bss_3B4);
}
M756DISP *fn_1_C50C(M756DISP *thisP, s32 value, u8 wide)
{
    u8 *self;
    f32 w;
    s16 grp;
    s16 grp2;
    MGSCORE *score;

    DispBaseInit(thisP);
    self = &thisP->on;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_24 = self;
    thisP->vtbl = lbl_1_data_410;
    thisP->on = 0;
    thisP->wide = wide;
    thisP->value = value;
    thisP->grow = 1;
    thisP->scale = 1.0f;
    if (wide) {
        w = 116.0f;
        thisP->anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(0x860026, 0x10000000, 2));
    } else {
        w = 96.0f;
        thisP->anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(0x860025, 0x10000000, 2));
    }
    HuSprAnimLock(thisP->anim[0]);
    grp = thisP->grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(grp, 0, HuSprCreate(thisP->anim[0], 100, 0));
    HuSprGrpPosSet(grp, 288.0f, 55.0f);
    HuSprPosSet(grp, 0, 0.0f, 0.0f);
    thisP->anim[1] = HuSprAnimRead(HuDataSelHeapReadNum(0xBA0017, 0x10000000, 2));
    HuSprAnimLock(thisP->anim[1]);
    grp2 = thisP->spr = HuSprGrpCreate(1);
    HuSprGrpMemberSet(grp2, 0, HuSprCreate(thisP->anim[1], 0, 0));
    HuSprPosSet(grp2, 0, 4.0f + (288.0f - w / 2.0f - 8.0f), 55.0f);
    score = thisP->score = MgScoreCreate(0xBA0019, 0xBA001E, 0);
    MgScoreDigitNumSet(score, 5);
    MgScoreSpeedSet(score, 2);
    MgScoreDispOn(score);
    MgScoreValueNowSet(score, thisP->value);
    MgScorePosSet(score, 8.0f + (8.0f + (288.0f - w / 2.0f)), 55.0f);
    MgScoreColorSet(score, 0x42, 0xFF, 0x7A);
    MgScoreDigitScaleSet(thisP->score, thisP->scale, thisP->scale);
    return thisP;
}

/* Object holding two sprite animations, with its view base (bss_24 singleton) at +0x10. */
typedef struct M756AnimPair_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 view[0x10];
    /* 0x20 */ ANIMDATA *anim[2];
} M756ANIMPAIR;

/* Destructor: kills both animations, clears the view singleton, unlinks the node. */
M756ANIMPAIR *fn_1_C82C(M756ANIMPAIR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_410;
        HuSprAnimKill(thisP->anim[0]);
        HuSprAnimKill(thisP->anim[1]);
        if (&thisP->view != 0) {
            lbl_1_bss_24 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554(&thisP->node, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_CAB8(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_CB14(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Screen capture ctor: list node in lbl_1_bss_3B4, the view singleton, the capture buffer and its textures, identity matrices. */
M777FX *fn_1_CB70(M777FX *thisP)
{
    M777VEC *vb;
    M777FX *self = thisP;
    u8 *p;
    void ***pd;
    M777VEC *va;
    u32 size;
    LNODE *nd;
    void **buf;
    void **buf2;

    nd = (LNODE *)self;
    fn_1_1D548(nd);
    self->vt = lbl_1_data_50;
    self->type = 0;
    fn_1_1D60C(self, &lbl_1_bss_3B4);
    p = (u8 *)&thisP->model;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_14 = p;
    fn_1_1EF78((M756MODELREC *)&thisP->model, fn_1_D2FC);
    thisP->vt = lbl_1_data_43C;
    size = GXGetTexBufferSize(0x140, 0xF0, 4, 0, 0);
    va = &thisP->bufA;
    vb = va;
    vb->unk0 = 0;
    vb->count = 0;
    vb->data = 0;
    fn_1_DC10(vb, size, lbl_1_data_438);
    thisP->unk60 = HuDataSelHeapReadNum(0x860017, 0x10000000, 2);
    thisP->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x860018, 0x10000000, 2));
    thisP->sizeA = 0.0f;
    thisP->sizeB = 0.0f;
    fn_1_1F880((M756MODELREC *)&thisP->model, thisP);
    fn_1_1F6D4((M756MODELREC *)&thisP->model, 4);
    PSMTXIdentity(thisP->mtx[0]);
    PSMTXIdentity(thisP->mtx[1]);
    PSMTXIdentity(thisP->mtx[2]);
    PSMTXIdentity(thisP->mtx[3]);
    pd = &thisP->bufA.data;
    buf = *pd;
    buf2 = buf;
    GXInitTexObj((GXTexObj *)thisP->cap, buf2, 0x140, 0xF0, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObj((GXTexObj *)thisP->blur, thisP->unk60, 0x80, 0x80, GX_TF_IA8, GX_REPEAT, GX_REPEAT, GX_TRUE);
    GXInitTexObjLOD((GXTexObj *)thisP->blur, GX_LIN_MIP_LIN, GX_LINEAR, 0.0f, 7.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M756INTVEC *fn_1_CD80(M756INTVEC *thisP, s16 del)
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

M756INTVEC *fn_1_CE14(M756INTVEC *thisP, s16 del)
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

/* Screen capture dtor: frees the capture buffer, releases the model and the view singleton, unlinks the node. */
M756CAPTEX *fn_1_CEA0(M756CAPTEX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_43C;
        if (&thisP->buf != 0) {
            if (&thisP->buf != 0) {
                if (&thisP->buf != 0) {
                    void **q = &thisP->buf.data;

                    if (*q != 0) {
                        void **q2 = &thisP->buf.data;
                        void *d = *q2;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->hook != 0) {
            if (&thisP->hook != 0) {
                fn_1_1F2F8(&thisP->hook, -1);
            }
        }
        if (&thisP->hook != 0) {
            lbl_1_bss_14 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_50;
            if (thisP != 0) {
                fn_1_1D554(&thisP->node, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Listener: marks the phase as finished. */
void fn_1_CFBC(M725LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
}

#pragma dont_inline on
/* Camera position and the far plane stretched for the effect texture. */
void fn_1_CFD4(Vec *position, f32 *farPlane)
{
    Vec scratchPos;
    f32 scratchPersp;

    Hu3DCameraPosGet(1, position, &scratchPos, &scratchPos);
    Hu3DCameraPerspectiveGet(1, &scratchPersp, &scratchPersp, farPlane);
    *farPlane *= 1.8;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Per-frame update of the four texture matrices around the camera, scrolling the two layers. */
void fn_1_D044(M777FX *fx)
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
    PSMTXTransApply(fx->mtx[1], fx->mtx[1], (camPos.x - 0.5 * fx->sizeA) / 1500.0f,
                    (camPos.z + 0.8 * fx->sizeB) / 1500.0f, 0.0f);
    PSMTXScale(fx->mtx[2], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[2], fx->mtx[2], (camPos.x + fx->sizeA) / 1500.0f,
                    (camPos.z + fx->sizeB) / 1500.0f, 0.0f);
    PSMTXScale(fx->mtx[3], scale, scale, 1.0f);
    PSMTXTransApply(fx->mtx[3], fx->mtx[3], camPos.x / 1500.0f, camPos.z / 1500.0f, 0.0f);
}
#pragma dont_inline reset

/* fn_1_113B8 <- m751DLL:fn_1_4A04 (100%) */
/* Shadow: model hook trampoline. */
void fn_1_D2FC(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_D548(model->hookData, mtx);
}

/* The capture buffer's texture memory. */
static inline void **CapData(M777FX *fx)
{
    void ***pd = &fx->bufA.data;

    return *pd;
}

void fn_1_D334(M777FX *fx, s32 volatile map, s32 volatile id, Mtx mtx)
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

void fn_1_D44C(M777FX *fx, s32 volatile map, s32 volatile id)
{
    GXLoadTexObj((GXTexObj *)fx->blur, map);
    GXLoadTexMtxImm(fx->mtx[2], id, GX_MTX2x4);
}

void fn_1_D498(M777FX *fx, s32 volatile texMap, s32 volatile id)
{
    HuSprTexLoad(fx->anim, 0, (s16)texMap, 1, 1, 1);
    GXLoadTexMtxImm(fx->mtx[3], id, GX_MTX2x4);
}

#pragma dont_inline on
void fn_1_D4F8(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord)
{
    GXSetIndTexOrder(stage, coord, map);
    GXSetIndTexCoordScale(stage, GX_ITS_1, GX_ITS_1);
}
#pragma dont_inline reset

/* Draws the 4 stage water composite: framebuffer capture, indirect warp through the two scrolling textures, then the disc mesh. */
void fn_1_D548(M777FX *fx, Mtx mtx)
{
    Mtx combined;

    PSMTXConcat(mtx, fx->mtx[0], combined);
    GXLoadPosMtxImm(combined, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    fn_1_D334(fx, GX_TEXMAP0, 0x1E, combined);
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
    GXSetIndTexMtx(GX_ITM_0, lbl_1_rodata_62C[0], 0);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_62C[1], 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_62C[2], 0);
    GXSetNumIndStages(2);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD3, GX_TEXMAP2);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetTevKColor(GX_KCOLOR0, lbl_1_rodata_5C4);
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
    fn_1_DB04(fx);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetNumIndStages(0);
}

/* Submits the indexed mesh of the stage: vertex format, the three arrays (position, color, texcoord) and the display list. */
void fn_1_DB04(M777FX *fx)
{
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_674);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_694);
    GXSetArray(GX_VA_POS, lbl_1_rodata_6E0, 6);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_5C0, 2);
    GXSetArray(GX_VA_TEX0, lbl_1_rodata_7A0, 4);
    GXCallDisplayList(lbl_1_rodata_820, 0x60);
}

M756INTVEC *fn_1_DB8C(M756INTVEC *thisP, s16 del)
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
/* vector<char>(n, val). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_DC10 {
extern "C" char lbl_1_data_465[];
extern "C" char lbl_1_data_450[];
extern "C" void fn_1_DC10(__vector<s8, lbl_1_data_465> *self, u32 count, const s8 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_450);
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
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_DD08(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_DD64(u16 mask)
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

M756SNDVIEW *fn_1_DDC8(u16 mask)
{
    s32 i;
    M756SNDVIEW *v;

    v = lbl_1_data_480;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_480;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_DE2C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M756SNDVIEW *view)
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
s32 fn_1_DF80(f32 dist)
{
    M756RANGE *r = &lbl_1_data_540;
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
s16 fn_1_E074(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

s32 fn_1_E164(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_E18C(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_710). */
void fn_1_E1B4(s32 lo, s32 hi, f32 far, f32 near)
{
    M756RANGE *r = &lbl_1_data_540;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_E1E0(void)
{
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_E1E4(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M756SNDVIEW *v;
    s32 i;

    v = lbl_1_data_480;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_E244(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_E1E4(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_E1E4(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_E1E4(1, 0x30, 0x40, 0.59999996f);
        fn_1_E1E4(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_E1E4(5, 0x30, 0x40, 1.2f);
        fn_1_E1E4(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_E1E4(1, 0x30, 0x38, 0.29999998f);
        fn_1_E1E4(2, 0x38, 0x40, 0.29999998f);
        fn_1_E1E4(4, 0x40, 0x48, 0.29999998f);
        fn_1_E1E4(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_E66C(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DD64(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_DF80(PSVECMag(&d));
}

f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M756SNDVIEW *view)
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
s16 fn_1_E7F0(u16 mask, Vec *pos)
{
    M756SNDVIEW *view = fn_1_DDC8(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_DD64(mask), view);
    return fn_1_E074(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_EA88(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M756SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_DDC8(mask);
    dist = M784_Proj(pos, &out, fn_1_DD64(mask), view);
    *vol = (s16)fn_1_DF80(dist);
    *pan = fn_1_E074(&out.x, (s32 *)view);
}

void fn_1_EE68(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_E7F0(mask, pos));
}

void fn_1_F128(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_E7F0(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_F3F0 {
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
extern "C" CameraSoundParam lbl_1_data_480[16];
extern "C" SoundVolumeCurve lbl_1_data_540;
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
    CameraSoundParam *param = lbl_1_data_480;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_480;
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
    SoundVolumeCurve *param = &lbl_1_data_540;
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
extern "C" void fn_1_F3F0(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_F7E8 {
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
extern "C" CameraSoundParam lbl_1_data_480[16];
extern "C" SoundVolumeCurve lbl_1_data_540;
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
    CameraSoundParam *param = lbl_1_data_480;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_480;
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
    SoundVolumeCurve *param = &lbl_1_data_540;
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
extern "C" void fn_1_F7E8(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_FBE8(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_E7F0(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_FEB8(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_E7F0(mask, pos));
}

s32 fn_1_10178(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DD64(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_DF80(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_10318(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DD64(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_DF80(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_104B0 {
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
extern "C" CameraSoundParam lbl_1_data_480[16];
extern "C" SoundVolumeCurve lbl_1_data_540;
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
    CameraSoundParam *param = lbl_1_data_480;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_480;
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
    SoundVolumeCurve *param = &lbl_1_data_540;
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
extern "C" void fn_1_104B0(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_108FC(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_10934(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *m = lbl_1_bss_380;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_380 = self;
            base = self;
            fn_1_116E0(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

SPRCACHE *fn_1_109B4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_11274(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_10A38(void)
{
    SPRCACHE *t = lbl_1_bss_380;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11274(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_380 = NULL;
        }
        OpDelete(m);
    }
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_10AD4(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_380;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_11168(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&fn_1_11040((REGMAP *)m, (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_10B94(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    u8 cmp[2];
    SPRCACHE *m = lbl_1_bss_380;

    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_380 = self;
            base = self;
            fn_1_116E0(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

void fn_1_10C14(void)
{
    SPRCACHE *t = lbl_1_bss_380;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11274(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_380 = NULL;
        }
        OpDelete(m);
    }
}

typedef struct M783TIter_s {
    M783TNODE *n;
} M756TIT;

void fn_1_10CB0(s32 *ids, s32 volatile count)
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
        a = lbl_1_bss_380;
        b = a;
        m = b;
        m2 = m;
        fn_1_11168(&it.n, m2, &k);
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
            vp = &fn_1_11040(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_10DA0(s32 id)
{
    M756TIT end;
    M756TIT it;
    M756TIT cur;
    s32 k = id;
    ANIMDATA *anim;
    M783TREE *m;
    ANIMDATA *ret;
    M783TPAIR *pp;
    ANIMDATA **vp2;
    M783TREE *m3;
    M783TREE *m2;
    M783TREE *e;
    M783TNODE *en;

    {
        M783TREE *a = lbl_1_bss_380;
        M783TREE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_11168((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
    cur = it;
    e = m;
    {
        M783TNODE **er = &e->root;

        en = (M783TNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&fn_1_11040(m3, &k)->val;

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
namespace __fn_1_10E7C {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_11168(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_11040(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_11168(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_11040(&entries, key).second; }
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
extern "C" void fn_1_10E7C(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

SPRCACHE *fn_1_10FC4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_11274(m, *q);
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
namespace __fn_1_11040 {
extern "C" __int_map::node *fn_1_11720(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_11040(__int_map *self, const s32 &key)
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
        return fn_1_11720(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_11168 {
extern "C" __iterator fn_1_11168(__int_map *self, const s32 &key)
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
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_11274(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      fn_1_116DC(m);      fn_1_116D4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      fn_1_116DC(m);      fn_1_116D4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_11EB8(m);      fn_1_11EB4(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      fn_1_116DC(m);      fn_1_116D4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_11274(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_11274(m, (c)->right);      }      fn_1_11EE4(fn_1_116DC(m), &(c)->pair);      fn_1_11EBC(fn_1_116D4((SPRCACHE *)m), (c), 1);      }      fn_1_116DC(m);      fn_1_116D4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_11EB8(m);      fn_1_11EB4(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_116D4(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_116DC(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_116E0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_11720 {
extern "C" char lbl_1_data_56B[];
extern "C" void fn_1_11888(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_550[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_56B> __map_lbl_1_data_56B;
extern "C" __map_lbl_1_data_56B::node *fn_1_11720(__map_lbl_1_data_56B *self, __map_lbl_1_data_56B::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_550);
    }
    __map_lbl_1_data_56B::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11888(added, self->root());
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

#pragma cplusplus on
namespace std {
namespace __fn_1_11888 {
extern "C" void fn_1_11D90(__node_base *p, __node_base *&root);
extern "C" void fn_1_11CC8(__node_base *p, __node_base *&root);
extern "C" void fn_1_11888(__node_base *p, __node_base *root)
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
                    fn_1_11D90(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_11CC8(p->parent->parent, root);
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
                    fn_1_11CC8(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_11D90(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right rotation: the left child moves up. */
void fn_1_11CC8(SPRNODE *x, SPRNODE **root)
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
void fn_1_11D90(SPRNODE *x, SPRNODE **root)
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

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_11E58(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_380 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_11EB4(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_11EB8(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_11EBC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_11EE4(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_11EE8(s32 size)
{
    void *p;

    switch (lbl_1_rodata_908) {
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

#pragma dont_inline on
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_11F6C(void)
{
    if (lbl_1_bss_388 == 0) {
        s32 size = lbl_1_rodata_900;
        void *mem;

        switch (lbl_1_rodata_908) {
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
            lbl_1_bss_388 = fn_1_12464(m2, size);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* MSL __register_global_object. */
void fn_1_12038(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_390;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_390 = regmem;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Runs the global destructor chain (MSL __destroy_global_chain). */
void fn_1_12060(void)
{
    void **chain;

    while ((chain = lbl_1_bss_390) != 0) {
        lbl_1_bss_390 = chain[0];
        ((void (*)(void *, s32))chain[1])(chain[2], -1);
    }
}
#pragma dont_inline reset

/* Pointer-to-member null test: returns 1 when all three words are zero. */
asm s32 fn_1_120C0(void)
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

/* Pointer-to-member equality: returns 1 when both triples match. */
asm u8 fn_1_120F0(void)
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

asm void fn_1_1212C(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt skip
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
skip:
    mtctr r12
    bctr
}

asm void fn_1_12160(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt skip
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
skip:
    mtctr r12
    bctr
}

asm void fn_1_12194(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt skip
    lwzx r12, r3, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}

asm void fn_1_121BC(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt skip
    lwzx r12, r4, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}

#pragma dont_inline on
/* Binds a ptmf to an object adjustment. */
M756DELEGATE *fn_1_121E4(s32 adj, M756DELEGATE *src, M756DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_388 == 0) {
        fn_1_11F6C();
    }
    p = fn_1_12654(lbl_1_bss_388, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_588, lbl_1_data_594, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_12288(u32 size)
{
    void *p;

    if (lbl_1_bss_388 == 0) {
        fn_1_11F6C();
    }
    p = fn_1_12654(lbl_1_bss_388, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_588, lbl_1_data_594, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void OpDelete(void *ptr)
{
    lbl_1_bss_388 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_59C, lbl_1_data_594, 0x26);
    fn_1_124B4(lbl_1_bss_388, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1236C(void *ptr)
{
    lbl_1_bss_388 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_59C, lbl_1_data_594, 0x26);
    fn_1_124B4(lbl_1_bss_388, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_123D0(OPHEAP *h, HEAPBLK *blk, s32 size)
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
OPHEAP *fn_1_12464(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_125DC(h, (u8 *)h + 0xC, size);
    return h;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Frees a block and merges it with free neighbours. */
void fn_1_124B4(OPHEAP *h, void *p)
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
        fn_1_12598(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_12598(h, blk);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Unlinks a block from the free list. */
void fn_1_12598(OPHEAP *h, HEAPBLK *blk)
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
void fn_1_125DC(OPHEAP *h, void *base0, s32 size)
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
void *fn_1_12654(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_123D0(h, fn_1_126BC(h, n), n);
}
#pragma dont_inline reset

#pragma dont_inline on
/* First fit search of the free list. */
HEAPBLK *fn_1_126BC(OPHEAP *h, s32 size)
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

#pragma dont_inline on
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_12714(M756LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_12AF8(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

void fn_1_127D8(M756LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_12AF8(look, &x, &y, &z);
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
void fn_1_12A30(M756LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_12A9C(M756LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_12AF8(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_12AF8(M756LOOK *look, Vec *x, Vec *y, Vec *z)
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
/* Camera to world matrix. */
void fn_1_12BA0(M756LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves the camera by v given in view space. */
void fn_1_12BF4(M756LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_12C5C(look, &d);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Translates position and target by d. */
void fn_1_12C5C(M756LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_12CB0(void *p)
{
#define LK ((M756LOOK *)p)
    LK->up.x = lbl_1_rodata_9A0;
    LK->up.y = lbl_1_rodata_9A4;
    LK->up.z = lbl_1_rodata_9A0;
    LK->pos.x = lbl_1_rodata_9A0;
    LK->pos.y = lbl_1_rodata_9A0;
    LK->pos.z = lbl_1_rodata_9A8;
    LK->target.x = lbl_1_rodata_9A0;
    LK->target.y = lbl_1_rodata_9A0;
    LK->target.z = lbl_1_rodata_9A0;
#undef LK
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves the camera to pos, dragging the target along. */
void fn_1_12D44(M756LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_12DB0(M756LOOK *look, Vec *a, Vec *b, f32 t)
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
void fn_1_12E68(M756CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12EA8(M756CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12EE8(M756LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_12F20(M756LOOK *look, void *b, M756VEC *list)
{
    M756SOLVE s;
    M756SOLVE *sp = &s;
    M756VEC *va = &sp->a;
    M756VEC *va2 = va;
    M756VEC *vb;
    M756VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_13314(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_14B4C(&s.a, 0);
    return res;
}
#pragma dont_inline reset

#pragma dont_inline on
M756SOLVE *fn_1_12FEC(M756SOLVE *s, s16 del)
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
                fn_1_14B4C(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M756INTVEC *fn_1_130B8(M756INTVEC *thisP, s16 del)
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

M756INTVEC *fn_1_1314C(M756INTVEC *thisP, s16 del)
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
/* Single target version of fn_1_11FB4. */
f32 fn_1_131D8(M756LOOK *look, void *b, void *target)
{
    M756SOLVE s;
    M756VEC list;
    M756VEC *lp = &list;
    M756VEC *lp2;
    M756SOLVE *sp;
    M756VEC *va;
    M756VEC *va2;
    M756VEC *vb;
    M756VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_140AC(lp2, 1, (s32 *)&target);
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
    fn_1_13314(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_14B4C(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_13314(M756SOLVE *s, M756LOOK *look, void *b, M756VEC *arr)
{
    if (fn_1_133A4(s, look, arr) > 0) {
        fn_1_1356C(s, b);
        fn_1_1370C(s);
        fn_1_139E4(s);
        fn_1_13AB8(s, b);
        fn_1_13DC8(s, look);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_133A4(M756SOLVE *s, M756LOOK *look, M756VEC *arr)
{
    f32 r;
    M756SPHERE **volatile ptmp;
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
    M756SPHERE *sp;
    M756SPHERE ***pd;
    M756SPHERE **pp;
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
    fn_1_14AF0(&s->a);
    s->b.count = 0;
    fn_1_148CC(&s->a, cnt);
    fn_1_141A4(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M756SPHERE ***)&arr->data;
        ptmp = (M756SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_9EC) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_142D8(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M756INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
#pragma cplusplus on
namespace std {
namespace __fn_1_1356C {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_9F0; /* one half */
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
extern "C" void fn_1_1356C(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_9F0);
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
static void **M751_VecBegin(M756VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_1370C(M756SOLVE *s)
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
        if (dz < lbl_1_rodata_9EC) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M756_Min2(s->xmin, p->x - ex);
        s->xmax = M756_Max2(s->xmax, p->x + ex);
        s->ymax = M756_Max2(s->ymax, p->y + ey);
        s->ymin = M756_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_139E4(M756SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M756_Max2(s->sx, s->sy);
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_13AB8(M756SOLVE *s, void *b)
{
#define vp ((M756VPORT *)b)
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
        k = M756_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M756_Clamp01(vp->biasX);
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
void fn_1_13DC8(M756SOLVE *s, M756LOOK *look)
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

#pragma dont_inline on
/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_13E90(M756VPORT *v)
{
    v->w = lbl_1_rodata_A00;
    v->h = lbl_1_rodata_A04;
    v->mLeft = lbl_1_rodata_A08;
    v->mRight = lbl_1_rodata_A08;
    v->mTop = lbl_1_rodata_A0C;
    v->mBottom = lbl_1_rodata_A0C;
    v->fov = lbl_1_rodata_A10;
    v->biasX = lbl_1_rodata_9F0;
    v->biasY = lbl_1_rodata_9F0;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_13F24(M756VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_A14 * v->fov, near, far, v->w / v->h);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_13F9C(M756VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_A18 * v->fov;
}
#pragma dont_inline reset

void *fn_1_13FF4(M756VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_14B4C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_14054(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_14B4C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_140AC {
extern "C" char lbl_1_data_5C5[];
extern "C" char lbl_1_data_5B0[];
extern "C" void fn_1_140AC(__vector<u32, lbl_1_data_5C5> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_5B0);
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

#pragma dont_inline on
/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_141A4 {
extern "C" char lbl_1_data_5C5[];
extern "C" char lbl_1_data_5FC[];
extern "C" void fn_1_141A4(__vector<u32, lbl_1_data_5C5> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_5FC);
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

#pragma dont_inline on
/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_142D8 {
extern "C" char lbl_1_data_5C5[];
extern "C" char lbl_1_data_5DF[];
extern "C" void fn_1_142D8(__vector<__vec3, lbl_1_data_5C5> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_5DF);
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
            __vector<__vec3, lbl_1_data_5C5> temporary(self->allocator_ref());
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

#pragma dont_inline on
/* vector<Vec>::reserve(n). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_148CC {
extern "C" char lbl_1_data_5C5[];
extern "C" char lbl_1_data_5FC[];
extern "C" void fn_1_148CC(__vector<__vec3, lbl_1_data_5C5> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_5FC);
        }
        __vector<__vec3, lbl_1_data_5C5> temporary(self->allocator_ref());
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
#pragma cplusplus on
namespace std {
namespace __fn_1_14AF0 {
extern "C" void fn_1_14AF0(__vector<__vec3> *self)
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
namespace __fn_1_14B4C {
extern "C" __vector<__vec3> *fn_1_14B4C(__vector<__vec3> *self, s16 flags)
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
/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_14BF0(M756LOOK *look, M756POSE *pose)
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
void fn_1_14C90(M756LOOK *look, M756POSE *pose)
{
    Mtx m;

    fn_1_12BA0(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_14CF4(M756LOOK *out, M756POSE *a, M756POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_A5C - t);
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
void fn_1_14E04(M756LOOK *out, M756LOOK *a, M756LOOK *b, f32 t)
{
    M756POSE pa;
    M756POSE pb;

    fn_1_14C90(a, &pa);
    fn_1_14C90(b, &pb);
    M756_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
M777FOCUS *fn_1_14F74(M777FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_153DC((u8 *)p);
    p->w = lbl_1_rodata_A60;
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Copy constructor. */
M777FOCUS *fn_1_14FEC(M777FOCUS *p, M777FOCUS *src)
{
    fn_1_15160(p, src);
    fn_1_153DC((u8 *)p);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
M777FOCUS *fn_1_15030(M777FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_153DC((u8 *)p);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
M777FOCUS *fn_1_150C4(M777FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_153DC((u8 *)p);
    p->w = lbl_1_rodata_A60;
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15160(M777FOCUS *dst, M777FOCUS *src)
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

void fn_1_151C8(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_151EC(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void *fn_1_15208(void *p, s16 del)
{
    if (p != 0) {
        fn_1_153FC(p);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Appends every active focus node with the given id to the list. */
void fn_1_1525C(M777VEC *list, s32 idx)
{
    M777FOCUS *it = lbl_1_bss_398;

    while (it != 0) {
        if (it->flagA && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            VecInsert(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_1531C(M777VEC *list, s32 idx)
{
    M777FOCUS *it = lbl_1_bss_398;

    while (it != 0) {
        if (it->flagB && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            VecInsert(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_153DC(u8 *p)
{
    *(void **)(p + 0x18) = lbl_1_bss_398;
    lbl_1_bss_398 = p;
}

#pragma dont_inline on
void fn_1_153FC(M777FOCUS *p)
{
    M777FOCUS **link = (M777FOCUS **)&lbl_1_bss_398;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15438(M777FLAGS *p, u32 v)
{
    p->val = v;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15448(M777FLAGS *p)
{
    p->flagA = 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1545C(M777FLAGS *p)
{
    p->flagA = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15470(M777FLAGS *p)
{
    p->flagB = 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15484(M777FLAGS *p)
{
    p->flagB = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M756CAMMOTION *fn_1_15498(M756CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1AFB4(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_658;
    thisP->vtbl = lbl_1_data_658 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_155C0(thisP, bit);
    fn_1_1F340((M756MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
M756CAMMOTION *fn_1_15530(M756CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_658;
        thisP->vtbl = lbl_1_data_658 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1B090(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1F2F8((M756MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_155C0(M756CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1F2F8((M756MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1F6D4((M756MODELREC *)thisP, 0);
    fn_1_2049C((M756MODELREC *)thisP, lbl_1_rodata_A68, 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1564C(M756CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_156FC(thisP)) {
        s16 m = (s16)(s32)((M756MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_156A8(M756CAMMOTION *thisP)
{
    if ((u8)fn_1_156FC(thisP)) {
        s16 m = (s16)(s32)((M756MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_156FC(M756CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_15730(M756CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_A6C;
    }
    return fn_1_20314((M756MODELREC *)thisP) / fn_1_20400((M756MODELREC *)thisP);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Releases the model once the motion is done. */
void fn_1_157A8(M756CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_20644((M756MODELREC *)thisP)) {
        fn_1_1F2F8((M756MODELREC *)thisP, -1);
    }
}
#pragma dont_inline reset

asm void fn_1_15808(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_157A8
}

asm void fn_1_15810(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_15530
}

#pragma dont_inline on
M756MODELREC *fn_1_15818(M756MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1F2F8((M756MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

void fn_1_15870(void)
{
}

void fn_1_15874(void)
{
}

#pragma dont_inline on
/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_15878(void *p)
{
#define P ((M756LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_12CB0(p);
    return p;
#undef P
}
#pragma dont_inline reset

void fn_1_158DC(M756LOOK *look, s32 a, s32 b)
{
}

#pragma dont_inline on
/* Look copy. */
void fn_1_158E0(M756LOOK *dst, M756LOOK *src)
{
    M756LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}
#pragma dont_inline reset

#pragma dont_inline on
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
void *fn_1_15940(M756EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M756VEC vec;
    M756EVHUB *self = p;
    M756VEC *v1;
    M756VEC *v2;

    fn_1_17A5C(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1A9CC((M756PQ *)&p->queue, &t2, (M756PQ *)&vec);
    fn_1_19F48(&vec, 0);
    lbl_1_bss_3A0 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_AE0;
    return p;
}
#pragma dont_inline reset

void *fn_1_159F8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_19F48(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_15A60(M756VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_19F48(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_15AC0(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_19F48(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_15B18(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_17128(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* World/event class dtor. */
u8 *fn_1_15B9C(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_3A0 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_19F48((M756VEC *)(p + 0x10), 0);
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

                    fn_1_17128((struct M756EvMap_s *)p, (struct M756EvNode_s *)*q1);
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

#pragma dont_inline on
/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15C68 {
extern "C" void fn_1_17A9C(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1813C(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_18038(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_17EFC(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1813C(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_18038(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_17A9C(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_17EFC(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_19B98(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_16F64(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_17908(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_16F64(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_17908(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_15C68(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_19B98(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_15E14(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17A9C(&p->set, *q1);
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

#pragma dont_inline on
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_15EA8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17A9C(&p->set, *q1);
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

#pragma dont_inline on
/* Remove a listener functor from every key's set. */
void fn_1_15F3C(EVMAP *m, M756FUNCTOR *f)
{
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVPAIR *pr;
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
        pr = &it->pair;
        s = &pr->set;

        fn_1_16EC8(s, &f);
        fn_1_17070(&it);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_15FCC(void *self)
{
    M756EVHUB *hub;

    lbl_1_bss_3A4 = self;
    hub = OpNew(sizeof(M756EVHUB));
    if (hub != 0) {
        M756EVHUB *h = hub;
        M756VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M756EVHUB *h3;
        M756EVHUB *h2;
        M756VEC *v;
        M756VEC *v2;

        h2 = h;
        fn_1_17A5C((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1A9CC((M756PQ *)&h->queue, &t2, (M756PQ *)&vec);
        fn_1_19F48(&vec, 0);
        lbl_1_bss_3A0 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_AE0;
        h3 = h;
        hub = h3;
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Hub holder dtor. */
void *fn_1_160A0(void *self, s16 del)
{
    if (self != 0) {
        M756EVHUB *tmp = lbl_1_bss_3A0;
        M756EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_3A0 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_19F48(&hub->queue, 0);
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

                        fn_1_17128((struct M756EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_3A4 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void EngineUpdateA(void)
{
    M756EVHUB *tmp = lbl_1_bss_3A0;
    M756EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M756VEC *q;

        t = fn_1_19D28((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M756QENT *e1 = (M756QENT *)*dp;
            M756QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_16274(hub, (M756EVMSG *)e);
            fn_1_1A8B4(q);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16274 {
extern "C" void fn_1_17070(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1643C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_678[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17070(cursor.position);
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
extern "C" __iterator fn_1_16F64(__channel_map *self, const s32 &key);
extern "C" void fn_1_16274(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16F64(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1643C), packet));
            return;
        }
    }
    printf(lbl_1_data_678, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M756FunctorV {
public:
    virtual ~M756FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_1643C(M781FUNCTOR *volatile f, void *volatile arg)
{
    ((M756FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1647C {
extern "C" void fn_1_17070(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1643C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_678[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A938(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_3A0;
extern "C" const f32 lbl_1_rodata_AE0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17070(cursor.position);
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
extern "C" __iterator fn_1_16F64(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16F64(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1643C), packet));
            return;
        }
    }
    printf(lbl_1_data_678, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_3A0; }
extern "C" void fn_1_1647C(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AE0) {
            fn_1_1A938(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_166F8(void *p)
{
    *(void **)p = &lbl_1_data_6C0;
    *(void **)p = &lbl_1_data_6B0;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Listener base dtor: unregister from every key. */
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M756VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

void *fn_1_16714(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M756FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_6B0;
        tmp = lbl_1_bss_3A0;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M756FUNCTOR *fp;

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

                fn_1_16EC8(s, &fp);
                fn_1_17070(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_6C0;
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
/* Register functor f for event key on the hub. */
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
extern char lbl_1_data_444[];
extern char lbl_1_data_43C[];
extern OPHEAP *lbl_1_bss_168;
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
void fn_1_E7E0(void *ptr)
{
    lbl_1_bss_168 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_444, lbl_1_data_43C, 0x26);
    fn_1_E98C(lbl_1_bss_168, ptr);
}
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
void fn_1_1AE6C(M777NODE *n, M777NODE *pos)
{
    M777NODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}
void fn_1_1AE18(M777NODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}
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
void fn_1_1ADA8(M777NODE *n)
{
    n->next = n;
    n->prev = n;
}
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
void fn_1_16800(void *f, s32 key)
{
    M756EVHUB *hub;
    M756EVHUB *tmp = lbl_1_bss_3A0;

    hub = tmp;
    fn_1_15C68(&hub->map, key, f);
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_16854 {
extern "C" void fn_1_17070(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1643C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_678[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A938(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_3A0;
extern "C" const f32 lbl_1_rodata_AE0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17070(cursor.position);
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
extern "C" __iterator fn_1_16F64(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16F64(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1643C), packet));
            return;
        }
    }
    printf(lbl_1_data_678, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_3A0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AE0) {
            fn_1_1A938(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_16854(s32 channel, u32 value, void *context, f32 delay)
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
namespace __fn_1_16B18 {
extern "C" void fn_1_17070(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1643C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_678[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A938(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_3A0;
extern "C" const f32 lbl_1_rodata_AE0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17070(cursor.position);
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
extern "C" __iterator fn_1_16F64(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_16F64(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1643C), packet));
            return;
        }
    }
    printf(lbl_1_data_678, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_3A0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AE0) {
            fn_1_1A938(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_16B18(s32 channel, u32 value, f32 delay)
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

SPRCACHE *fn_1_16DD0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17128(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_16E4C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17A9C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_16EC8(FNSET *s, M756FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1817C(&tmp, s, key);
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

        fn_1_18C7C(s, px);
    }
    return 1;
}
#pragma dont_inline reset

/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_16F64 {
extern "C" __iterator fn_1_16F64(__int_map *self, const s32 &key)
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
/* Tree iterator ++ (works for both node types). */
void fn_1_17070(void *itp)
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
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma optimization_level 0
#define s (&n->pair.set)
#define XFN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17A9C(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17A9C(s, (c)->right); \
    } \
    fn_1_19D7C(fn_1_178F8(s), &(c)->key); \
    fn_1_19D54(fn_1_178F0(s), (c), 1);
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
    fn_1_178F8(s); \
    (void)(b); \
    fn_1_178F0(s); \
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
    fn_1_19D44(s); \
    (void)(a); \
    fn_1_19D40(&s->root); \
    OpDelete(a);
#define XEV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_17904(m); \
    fn_1_15E14(&(b)->pair, -1); \
    fn_1_178FC(m); \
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
    fn_1_19D50(m); \
    if (&(a)->pair != 0) { \
        fn_1_19BF0(&(a)->pair.set, -1); \
    } \
    fn_1_19D4C(&m->root); \
    OpDelete(a);
void fn_1_17128(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_19D48(&(&n->pair.set)->root);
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
#pragma optimization_level reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_178F0(void *p)
{
    return (u8 *)p + 4;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_178F8(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_178FC(void *p)
{
    return (u8 *)p + 4;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_17904(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_17908 {
extern "C" const bool lbl_1_data_6D2;
extern "C" const bool lbl_1_data_6D3;
extern "C" __int_map::node *fn_1_18264(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_17908(__int_map *self, const __int_pair &value)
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
        p = fn_1_18264(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_6D2);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_6D3);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_17A5C(void *pv, u8 *a, u8 *b)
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
void fn_1_17A9C(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_178F8(s);      fn_1_178F0((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_178F8(s);      fn_1_178F0((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_19D44(s);      fn_1_19D40(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_178F8(s);      fn_1_178F0((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17A9C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_17A9C(s, (c)->right);      }      fn_1_19D7C(fn_1_178F8(s), &(c)->key);      fn_1_19D54(fn_1_178F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_178F8(s);      fn_1_178F0((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_19D44(s);      fn_1_19D40(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_17EFC {
extern "C" const bool lbl_1_data_6D0;
extern "C" const bool lbl_1_data_6D1;
extern "C" __ptr_set::node *fn_1_183A4(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_17EFC(__ptr_set *self, const u32 &value)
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
        p = fn_1_183A4(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_6D0);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_6D1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18038 {
extern "C" __ptr_set::node *fn_1_184F0(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_18038(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_184F0(self, other.root());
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
void fn_1_1813C(FNSET *s, u8 *a, u8 *b)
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
namespace __fn_1_1817C {
extern "C" __iterator fn_1_1817C(__ptr_set *self, const u32 &key)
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
namespace __fn_1_18264 {
extern "C" char lbl_1_data_6E9[];
extern "C" void fn_1_11888(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_703[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_19DD4(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_6E9> __map_lbl_1_data_6E9;
extern "C" __map_lbl_1_data_6E9::node *fn_1_18264(__map_lbl_1_data_6E9 *self, __map_lbl_1_data_6E9::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_703);
    }
    __map_lbl_1_data_6E9::node *added = self->node_alloc().allocate(1);
    fn_1_19DD4(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11888(added, self->root());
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
namespace __fn_1_183A4 {
extern "C" char lbl_1_data_6E9[];
extern "C" void fn_1_11888(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_703[];
typedef __tree<u32, less<u32>, lbl_1_data_6E9> __set_lbl_1_data_6E9;
extern "C" __set_lbl_1_data_6E9::node *fn_1_183A4(__set_lbl_1_data_6E9 *self, __set_lbl_1_data_6E9::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_703);
    }
    __set_lbl_1_data_6E9::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11888(added, self->root());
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
FNNODE *fn_1_184F0(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M756FUNCTOR **volatile vb0;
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
    M756FUNCTOR **volatile v80;
    M756FUNCTOR **volatile v7c;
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
    M756FUNCTOR **volatile v50;
    M756FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M756FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M756FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M756FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_6E9);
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
            fn_1_1AF78(lbl_1_data_6E9);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_19EE4(fn_1_178F0(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_184F0(dst, ls1->left);
                fn_1_18C68(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_184F0(dst, ls1->right);
                fn_1_18C68(&c3a->right->parent, (u32)c3a);
            }
            fn_1_19EB0(fn_1_178F8(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_18C0C(c3a, fn_1_18C38(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_19EE4(fn_1_178F0(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_184F0(dst, ls2->left);
                fn_1_18C68(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_184F0(dst, ls2->right);
                fn_1_18C68(&c3b->right->parent, (u32)c3b);
            }
            fn_1_19EB0(fn_1_178F8(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_18C0C(c3b, fn_1_18C38(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_178F8(dst);
        if ((v80 = fn_1_1AF70(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M756FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_18C38(s2a);
        v2c = v78 = p2a;
        fn_1_18BE0(&v78->parent, v0b != 0);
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
            fn_1_1AF78(lbl_1_data_6E9);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_19EE4(fn_1_178F0(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_184F0(dst, ls3->left);
                fn_1_18C68(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_184F0(dst, ls3->right);
                fn_1_18C68(&c3c->right->parent, (u32)c3c);
            }
            fn_1_19EB0(fn_1_178F8(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_18C0C(c3c, fn_1_18C38(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_19EE4(fn_1_178F0(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_184F0(dst, ls4->left);
                fn_1_18C68(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_184F0(dst, ls4->right);
                fn_1_18C68(&c3d->right->parent, (u32)c3d);
            }
            fn_1_19EB0(fn_1_178F8(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_18C0C(c3d, fn_1_18C38(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_178F8(dst);
        if ((v50 = fn_1_1AF70(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M756FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_18C38(s2b);
        v14 = v48 = p2b;
        fn_1_18BE0(&v48->parent, v0a != 0);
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
void fn_1_18BE0(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18C0C(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_18C38(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18C68(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18C7C {
extern "C" void fn_1_18DB8(__node_base *removed, __node_base *root);
extern "C" void fn_1_18C7C(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18DB8(victim, self->root());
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
namespace __fn_1_18DB8 {
extern "C" void fn_1_18DB8(__node_base *removed, __node_base *root)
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
EVPAIR *fn_1_19B98(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_18038(dst, set);
    return self;
}
#pragma dont_inline reset

void *fn_1_19BF0(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_17A9C(S, *q);
            }
        }
        if (del > 0) {
            OpDelete(S);
        }
    }
    return S;
#undef S
}

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_19C74(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3A4 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Functor base dtor: restores the base vtable. */
void *fn_1_19CD0(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_6C0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_19D28(f32 x)
{
    return lbl_1_rodata_B08 * x;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D40(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D44(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_19D48(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D4C(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D50(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D54(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D7C(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D80(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19DA8(void *alloc, void *elem)
{
    fn_1_15E14(elem, -1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19DD4(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_19E28(p, srcv);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
EVPAIR *fn_1_19E28(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_19E74(&dst->set, &src->set);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
FNSET *fn_1_19E74(FNSET *dst, FNSET *src)
{
    fn_1_18038(dst, src);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19EB0(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_19EE4(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_6E9);
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* vector<M756QENT> dtor shape: clear, free the buffer, free the object. */
M756VEC *fn_1_19F48(M756VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_19FD4(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_19FD4 {
extern "C" void fn_1_19FD4(__vector<__words<4> > *self)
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
/* vector<M756QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A030 {
extern "C" char lbl_1_data_6D4[];
extern "C" char lbl_1_data_6E9[];
extern "C" void fn_1_1A030(__vector<EventEntry, lbl_1_data_6E9> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_6D4);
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

/* vector<M781QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A1B0 {
extern "C" char lbl_1_data_6E9[];
extern "C" char lbl_1_data_71E[];
extern "C" void fn_1_1A1B0(__vector<EventEntry, lbl_1_data_6E9> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_71E);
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
            __vector<EventEntry, lbl_1_data_6E9> temporary(self->allocator_ref());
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

#pragma dont_inline on
/* pop: pop_heap then drop the last element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A8B4 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1ABD8(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1A8B4(__queue *self)
{
    fn_1_1ABD8(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* push: append at the end, then push_heap. */
void fn_1_1A938(M781PQ *q, M781QENT *volatile ent)
{
    M781QENT **pd = &q->data;
    M781QENT *end = *pd + q->count;
    u8 c;
    u8 *pc;
    M781QENT **pd2;
    M781QENT *last;
    M781QENT **pd3;
    M781QENT *first;

    fn_1_1A1B0((M781GVEC *)q, end, 1, ent);
    c = q->cmp;
    pc = &c;
    pd2 = &q->data;
    last = *pd2 + q->count;
    pd3 = &q->data;
    first = *pd3;
    fn_1_1AAB0(first, last, pc);
}

#pragma dont_inline on
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M756PQ *fn_1_1A9CC(M756PQ *v, u8 *volatile cmp, M756PQ *src)
{
    M756QENT **pd1;
    M756QENT **pd2;
    M756QENT **pd3;
    M756QENT **pd4;
    M756PQ *self = v;
    M756PQ *self2 = self;
    M756PQ *srcv = src;
    M756PQ *volatile src2 = srcv;
    u8 *pc1;
    M756QENT *last;
    M756QENT *first;
    u8 *pc2;
    M756QENT *mlast;
    M756QENT *mfirst;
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
    fn_1_1A030((M756VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1ACFC(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline reset

/* push_heap. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1AAB0 {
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
extern "C" void fn_1_1AAB0(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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
void fn_1_1ABD8(M756QENT *first, M756QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M756QENT t2;
    M756QENT t1;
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
            fn_1_1AE84(first, n, 0, &t2, pc);
        }
    }
}

/* make_heap. */
/* adjust_heap call with the comparator passed by value. */
static inline void M756HeapAdjust(M756QENT *first, s32 len, s32 hole, M756QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1AE84(first, len, hole, val, pc);
}

void fn_1_1ACFC(M756QENT *first, M756QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M756QENT *pp;
    M756QENT *cr;
    M756QENT *cl;
    s32 ci;
    s32 child;
    M756QENT *cp;

    if (n >= 2) {
        parent = (n - 2) / 2;
        pp = first + parent;
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGt_v2(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGt_v2(pp, cp)) {
                M756QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M756HeapAdjust(first, n, child, &tmp, *cmp);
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
            if (QEntGt_v2(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}

#pragma dont_inline on
/* adjust_heap (sift down), the comparator is unused. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1AE84 {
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
extern "C" void fn_1_1AE84(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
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
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1AF70(s32 size, void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Print the message and abort (allocation failure). */
void fn_1_1AF78(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}
#pragma dont_inline reset

#pragma dont_inline on
/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_1AFB4(void *obj, s32 type)
{
    M756OBJ *base = ((M756OBJ *)obj);
    M756REG *tmp;
    M756REG *reg;

    fn_1_1D548((LNODE *)base);
    ((M756OBJ *)obj)->vtbl = (void **)lbl_1_data_740;
    ((M756OBJ *)obj)->type = type;
    tmp = lbl_1_bss_2C;
    reg = tmp;
    fn_1_1B438(reg, ((M756OBJ *)obj));
    return ((M756OBJ *)obj);
}
#pragma dont_inline reset

void *fn_1_1B038(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1B090(void *obj, s16 del)
{
    if (obj != 0) {
        ((M756OBJ *)obj)->vtbl = (void **)lbl_1_data_740;
        if (obj != 0) {
            fn_1_1D554((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Registry ctor: becomes the singleton, builds the three maps. */
M756REG *fn_1_1B0FC(M756REG *thisP)
{
    M756REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_2C = thisP;
    self = thisP;
    fn_1_1C8F0(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1CEF0(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1CEF0(post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline reset

SPRCACHE *fn_1_1B188(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C930(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_1B728 {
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
struct GroupMap {
    __group_map entries;
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
};
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_17070(const __node_base *&position);
extern "C" void fn_1_1C930(__hook_map *self, void *node);
extern "C" void fn_1_1C330(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1B20C(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_17070(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1D554(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1C930(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1C930(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1C330(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_2C = 0;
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
#pragma dont_inline reset

#pragma dont_inline on
/* Add an object to the list of its type; creates the list (and map entry) the first time. */
typedef struct M756RegIter_s {
    /* 0x0 */ REGNODE *node;
} REGITER;
void fn_1_1B438(M756REG *reg, M756OBJ *obj)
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
    fn_1_1BEAC(&found.node, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.node == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1D548(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1C79C(&ins, &reg->types, &pair);
        pi = &ins;
        it.node = pi->it;
    }
    pp = &it.node->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1D60C((LNODE *)obj, lst);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Calls the object's virtual slot 3. */
#pragma cplusplus on
class M756ObjV {
public:
    void *link[2];
    virtual ~M756ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1B520(M756OBJ *volatile obj)
{
    ((M756ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline off
static inline void RegItInit(REGITER *it, REGNODE *n)
{
    it->node = n;
}
static inline u8 RegItEq(REGITER *a, REGITER *b)
{
    s32 eq = a->node == b->node;

    return eq;
}
/* map[key]: reference to the value (inserted when missing). */
static inline void **RegAt(REGMAP *m, s32 *key)
{
    return &fn_1_1BFB8(m, key)->val;
}
static inline u8 RegItNe(REGITER *a, REGITER *b)
{
    u8 ne = !RegItEq(a, b);

    return ne;
}

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B554 {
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
extern "C" __iterator fn_1_1C224(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BFB8(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1C224(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BFB8(this, key).second; }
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
extern "C" s32 fn_1_1BB0C(s32 category);
extern "C" void fn_1_1B520(GameObject *object);
extern "C" void fn_1_1D398(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1B554(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1BB0C(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1D398(entry.second, fn_1_1B520);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma cplusplus on
typedef void (M756MemObj::*M756MemFnPair)(void *);
/* Per frame: call (reg->*lbl_1_data_750)(&node->pair) for every key of the object map (m745DLL twin). */
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(objs.begin(), objs.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M777BOUND ret;
    M777BOUND bc;
    M777BOUND b;
    M777PTMF m3;
    M777PTMF m1;
    M777PTMF m2;
    RNODE *i;
    RNODE *bvar;
    RNODE *volatile last2;
    RNODE *last;
    M777SREG *volatile t1;
    M777SREG *volatile t2;
    M777PTMF *volatile pm3;
    M777BOUND *volatile pb1;
    M777BOUND *volatile pb2;
    RNODE *volatile e1;
    RNODE **volatile pl;
    RNODE **volatile pbv;
    RPAIR *volatile kp;
    M777SREG *reg;
    M777BOUND *rb1;
    M777BOUND *rb3;
    RNODE **rl1;
    RNODE **rl2;
    RNODE **pd;
    RNODE **rv1;
    RNODE **rv2;
    M777SREG *rg2;
    M777SREG *rg3;
    RPAIR *kr;
    M777SREG *rg1;
    void *o;
    RNODE *e;
    RNODE *b0;

    t1 = (M777SREG *)lbl_1_bss_2C;
    t2 = t1;
    reg = t2;
    m1 = *(M777PTMF *)&lbl_1_data_750;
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
    e1 = (RNODE *)&rg2->objs.root;
    e = e1;
    last = e;
    rl1 = &last;
    pl = &last;
    rl2 = &last;
    last2 = *rl2;
    rg3 = reg;
    pd = &rg3->objs.begin;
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
        (((M756MemObj *)o)->*(*(M756MemFnPair *)&bc.mfn))(kr);
        fn_1_17070(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B870 {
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
extern "C" __iterator fn_1_1C224(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BFB8(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C0E0(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CD9C(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CD9C(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C224(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BFB8(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B870(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C0E0(&manager->preUpdate, category);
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

#pragma dont_inline on
/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B978 {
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
extern "C" __iterator fn_1_1C224(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1BFB8(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C0E0(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CD9C(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CD9C(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C224(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1BFB8(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B978(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C0E0(&manager->postUpdate, category);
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

#pragma dont_inline on
/* The list head of a type, or NULL. */
LNODE *fn_1_1BA80(s32 key)
{
    M756REG *reg;
    RPAIR *pr;
    RNODE *e1;
    M756REG *a;
    M756REG *b;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    RNODE *volatile end;

    a = lbl_1_bss_2C;
    b = a;
    reg = b;
    fn_1_1BEAC(&tmp, (struct M782RMap_s *)reg, &key);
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
#pragma dont_inline reset

#pragma dont_inline on
/* Number of objects registered under a key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BB0C {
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
extern "C" __iterator fn_1_1BEAC(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1BEAC(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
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
extern "C" s32 fn_1_1BB0C(s32 category)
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

#pragma dont_inline on
/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_1BC00(s32 key, M781INTVEC *out)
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
    M756REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M756REG *reg;
    M756REG *r23;
    REGNODE *e2;
    M756REG *tmp;
    M756REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_2C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1BEAC(&found, &reg->types, &keyc);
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
            VecInsert((void *)out, (void *)pos, 1, (void *)((s32 *)&cur.n));
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}
#pragma dont_inline reset

SPRCACHE *fn_1_1BD30(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1C930(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1BDAC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C330(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1BE30(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1C330(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Map lookup: *out = the node with the key, or end() (&m->root). Same as the sprite cache find. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BEAC {
extern "C" __iterator fn_1_1BEAC(__int_map *self, const s32 &key)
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
namespace __fn_1_1BFB8 {
extern "C" __int_map::node *fn_1_1D098(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1BFB8(__int_map *self, const s32 &key)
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
        return fn_1_1D098(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map::erase(key): returns 1 if the key was present. */
u8 fn_1_1C0E0(REGMAP *m, s32 *key)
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
        res.node = e2;
    } else {
        best2 = best;
        res.node = best2;
    }
    res2 = res;
    e3 = (REGNODE *)&m->root;
    e4 = e3;
    endit.node = e4;
    if (res2.node == endit.node) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1D200(m, &pit->node);
    return 1;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1C224 {
extern "C" __iterator fn_1_1C224(__int_map *self, const s32 &key)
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
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1C330(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      fn_1_1C798(m);      fn_1_1C790((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      fn_1_1C798(m);      fn_1_1C790((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1D4E4(m);      fn_1_1D4E0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      fn_1_1C798(m);      fn_1_1C790((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C330(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C330(m, (c)->right);      }      fn_1_1D518(fn_1_1C798(m), &(c)->pair);      fn_1_1D4F0(fn_1_1C790((SPRCACHE *)m), (c), 1);      }      fn_1_1C798(m);      fn_1_1C790((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1D4E4(m);      fn_1_1D4E0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1C790(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1C798(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1C79C {
extern "C" const bool lbl_1_data_75E;
extern "C" const bool lbl_1_data_75F;
extern "C" __int_map::node *fn_1_1CF30(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1C79C(__int_map *self, const __int_pair &value)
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
        p = fn_1_1CF30(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_75E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_75F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1C8F0(REGMAP *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1C930(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      fn_1_1CD98(m);      fn_1_1CD90((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      fn_1_1CD98(m);      fn_1_1CD90((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1D4EC(m);      fn_1_1D4E8(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      fn_1_1CD98(m);      fn_1_1CD90((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1C930(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1C930(m, (c)->right);      }      fn_1_1D544(fn_1_1CD98(m), &(c)->pair);      fn_1_1D51C(fn_1_1CD90((SPRCACHE *)m), (c), 1);      }      fn_1_1CD98(m);      fn_1_1CD90((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1D4EC(m);      fn_1_1D4E8(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1CD90(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1CD98(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1CD9C {
extern "C" const bool lbl_1_data_75C;
extern "C" const bool lbl_1_data_75D;
extern "C" __int_map::node *fn_1_1D098(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1CD9C(__int_map *self, const __int_pair &value)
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
        p = fn_1_1D098(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_75C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_75D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_1CEF0(REGMAP *m, u8 *a, u8 *b)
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

/* Allocates a node under `parent`, links it and rebalances (same as fn_1_1083C). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CF30 {
extern "C" char lbl_1_data_77D[];
extern "C" void fn_1_11888(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_797[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_77D> __map_lbl_1_data_77D;
extern "C" __map_lbl_1_data_77D::node *fn_1_1CF30(__map_lbl_1_data_77D *self, __map_lbl_1_data_77D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_797);
    }
    __map_lbl_1_data_77D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11888(added, self->root());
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
namespace __fn_1_1D098 {
extern "C" char lbl_1_data_77D[];
extern "C" void fn_1_11888(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_797[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_77D> __map_lbl_1_data_77D;
extern "C" __map_lbl_1_data_77D::node *fn_1_1D098(__map_lbl_1_data_77D *self, __map_lbl_1_data_77D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_797);
    }
    __map_lbl_1_data_77D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11888(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Erases the node at *it (advances *it to the successor when it is the begin node). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D200 {
extern "C" void fn_1_18DB8(__node_base *removed, __node_base *root);
extern "C" void fn_1_1D200(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18DB8(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_1D33C(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_1D398(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1D548(t);
        fn_1_1D63C(list, &tmp);
        goto check; /* rotated loop with the emptiness test expanded (as m701 fn_1_1D8B4) */
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_1D5B8(n);
        fn_1_1D60C(n, list);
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
        fn_1_1D554(&tmp, 0);
    }
}

void *fn_1_1D488(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
void fn_1_1D4E0(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1D4E4(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1D4E8(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1D4EC(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_1D4F0(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1D518(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_1D51C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1D544(void *alloc, void *p)
{
}
#pragma dont_inline reset

void fn_1_1D548(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

#undef fn_1_1D554
/* Unlink (and optionally delete). */
void *fn_1_1D554(LNODE *n, s16 del)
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
#define fn_1_1D554(p, d) fn_1_1D554((LNODE *)(p), (d))

/* Unlink and self-link. */
void fn_1_1D5B8(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1D5DC(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1D60C(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_1D63C(LNODE *thisP, LNODE *other)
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
void fn_1_1D6C4(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1D77C(cmp, (LSN *)thisP->next);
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

LSN * fn_1_1D77C(LSNCMP cmp, LSN *head)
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
    second = fn_1_1DE24(first);
    first = fn_1_1D77C(cmp, first);
    second = fn_1_1D77C(cmp, second);
    return fn_1_1DE78(cmp, first, second);
}

#pragma dont_inline on
LSN *fn_1_1DE24(LSN *a)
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
LSN *fn_1_1DE78(LSNCMP cmp, LSN *a, LSN *b)
{
    M756OBJ head;
    LSN **tail = (LSN **)&head.node.next;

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
    return (LSN *)head.node.next;
}
#pragma dont_inline reset

/* fn_1_1F794 <- m741DLL:fn_1_1DFD0 (99%) */
/* Tells every listener object which camera bit is active and calls its vtable +0xC with it. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1DF24 {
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
extern "C" void fn_1_1DF24(s32 request)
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
u8 fn_1_1DFBC(void)
{
    M741LST *end;
    s32 bit;
    LNODE_741 *tmp;
    LNODE_741 *tmp2;
    M741LST *it;
    M741LST *next;

    tmp = (LNODE_741 *)lbl_1_bss_3B4[0];
    tmp2 = tmp;
    it = (M741LST *)tmp2;
    end = (M741LST *)lbl_1_bss_3B4;

    while (it != end) {
        bit = lbl_1_bss_3BC;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (M741LST *)it->node.next;
        it = next;
    }
    return 1;
}

/* fn_1_1F8B8 <- m741DLL:fn_1_1E0F4 (98%) */
/* Per-frame update of every listener object (vtable +0x10). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E048 {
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
extern "C" void fn_1_1E048(void)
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
class M741LstV {
public:
    LNODE_741 node;
    virtual ~M741LstV();
    virtual void update3(s32 bit) = 0;
    virtual void update4() = 0;
};
#pragma cplusplus reset

static u8 M725_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
#pragma cplusplus on
extern "C" void fn_1_1E0B8(void)
{
    while (!M725_ListEmpty((LNODE *)lbl_1_bss_3B4)) {
        LNODE_741 *last = (LNODE_741 *)lbl_1_bss_3B4[1];
        LNODE_741 *node = last;

        delete (M741LstV *)node;
    }
}
#pragma cplusplus off

#pragma dont_inline on
s32 fn_1_1E180(void)
{
    return lbl_1_bss_3BC;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Static initializer: the object list, destroyed at exit. */
void fn_1_1E190(void)
{
    LNODE *l = (LNODE *)lbl_1_bss_3B4;
    LNODE *l2;

    fn_1_1D548(l);
    l2 = l;
    fn_1_12038(l2, fn_1_1E1E8, lbl_1_bss_3A8);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1E1E8(M756VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D554(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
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
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update(void) = 0;
    virtual void onExit(void) = 0;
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
#pragma cplusplus reset

#pragma cplusplus on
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
    omOvlReturnEx(ShellExitNormal == 0 ? 1 : shell->retHis, 1);
}
#pragma cplusplus reset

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
    s32 *winner;
    s32 i;
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;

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

/* True once no message is on screen and the winners message timer is 0. */
u8 fn_1_1E880(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *shell = b;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = (shell->mode <= 0);

        if ((u8)idle) {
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
        chr[m] = winner[m] < 0 ? -1 : GwPlayerConf[winner[m]].charNo;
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

void fn_1_1EBD8(void)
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

/* Release of the view base: clears the singleton. */
M756VIEW *fn_1_1EC9C(M756VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1ECF8(void)
{
    lbl_1_bss_3C0 = SecToFrames(2);
    lbl_1_bss_3C4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_3C8 = (s32)SecToFramesF(3.5);
}

void fn_1_1ED78(void)
{
}

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_1ED7C(M756MODELREC *thisP)
{
    if (lbl_1_bss_3D0 != 0) {
        fn_1_1F340(thisP, 0x4000);
    }
    if (lbl_1_bss_3D1 != 0) {
        fn_1_1F340(thisP, 0x40000040);
        fn_1_1F340(thisP, 0x40000001);
    }
}

M756MODELREC *fn_1_1EDF8(M756MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_1ED7C(thisP);
    return thisP;
}

M756MODELREC *fn_1_1EE94(M756MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1EED8(thisP, dataNum);
    return thisP;
}

void fn_1_1EED8(M756MODELREC *thisP, s32 dataNum)
{
    fn_1_1F2F8(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1ED7C(thisP);
}

M756MODELREC *fn_1_1EF78(M756MODELREC *thisP, void *data)
{
    s16 id = Hu3DHookFuncCreate(data);

    thisP->model = id;
    fn_1_1ED7C(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_1F014(s32 n)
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

M756MODELREC *fn_1_1F080(M756MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1F014(kind));

    thisP->model = id;
    fn_1_1ED7C(thisP);
    return thisP;
}

/* Copy constructor: link to the source model. */
M756MODELREC *fn_1_1F194(M756MODELREC *thisP, M756MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1ED7C(thisP);
    return thisP;
}

M756MODELREC *fn_1_1F244(M756MODELREC *thisP, M756MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1ED7C(thisP);
    return thisP;
}

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_1F2F8(M756MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_1F340(M756MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_1F378(M756MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_1F3B0(M756MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_1F3E4(M756MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_1F460(M756MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1F4A8(M756MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_1F4F0(M756MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1F538(M756MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_1F580(M756MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_1F5D0(M756MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_1F60C(M756MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_1F654(M756MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_1F69C(M756MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_1F6D4(M756MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_1F70C(M756MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_1F744(M756MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_1F790(M756MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_1F7F8(M756MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_1F83C(M756MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1F880(M756MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_1F8A0(M756MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_1F8C0(M756MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_1F928(M756MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M756NODE *fn_1_1F96C(M756MODELREC *thisP, const char *name)
{
    M756NODE *obj = (M756NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_1F9B8(M756MODELREC *thisP, M756VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M756INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_1FA64(M756MODELREC *thisP, M756VEC *out, char *name)
{
    M756VEC tmp;
    M756VEC *a = &tmp;
    M756VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_140AC(b, 1, (s32 *)&name);
    fn_1_1FC1C(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

/* Vector buffer owners: free the buffer, then the object itself. */
M756INTVEC *fn_1_1FAFC(M756INTVEC *thisP, s16 del)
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

M756INTVEC *fn_1_1FB90(M756INTVEC *thisP, s16 del)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1FC1C {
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
extern "C" u32 *fn_1_209A4(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_209A4(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1FC1C(s16 *model, NameList *found, NameList *names)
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

void fn_1_1FD98(M756MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_1FDC8(M756MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_1FE2C(M756MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_1FE90(M756MODELREC *thisP)
{

    Hu3DModelShadowReset(thisP->model);
}

void fn_1_1FEC0(M756MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_1FEF0(M756MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_1FF28(M756MODELREC *thisP)
{

    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_1FF58(M756MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_1FFBC(M756MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_2001C(M756MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_2007C(M756MODELREC *thisP, char *objName)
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

void fn_1_20110(M756MODELREC *thisP, char *objName)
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

Vec *fn_1_201A4(M756MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_201F4(M756MODELREC *thisP, f32 lvl)
{
    Hu3DMotionTimeSet(thisP->model, lvl);
}

void fn_1_2022C(M756MODELREC *thisP, f32 lvl)
{
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}

void fn_1_20264(M756MODELREC *thisP, f32 lvl)
{
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_2029C(M756MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_20314(M756MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

u32 fn_1_20398(M756MODELREC *thisP)
{
    extern s32 Hu3DMotionOverlayTimeGet(s16 id);

    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_203CC(M756MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_20400(M756MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_20434(M756MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_20468(M756MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_2049C(M756MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_205A4(M756MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_20644(M756MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_206AC(M756MODELREC *thisP)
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

u8 fn_1_207D4(M756MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_20818(M756MODELREC *thisP)
{

    Hu3DMotionCalc(thisP->model);
}

void fn_1_20848(M756MODELREC *thisP)
{

    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_20878(M756MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_208B8(M756MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_208F8(M756MODELREC *thisP)
{

    Hu3DModelHookReset(thisP->model);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_20928(M756MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_2097C(void)
{
    lbl_1_bss_3D0 = 1;
}

void fn_1_20990(void)
{
    lbl_1_bss_3D1 = 1;
}

void **fn_1_209A4(M756VEC *v, void **it)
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
void fn_1_20A34(M756MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* init_by_array. */
void fn_1_20AA8(M756MT *r, u32 *key, u32 len)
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

u32 fn_1_20C6C(M756MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C70[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C70[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_C70[y & 1];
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
u32 fn_1_20DF8(M756MT *r)
{
    return fn_1_20C6C(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_20F90(M756MT *r)
{
    return fn_1_20C6C(r) * 2.3283064e-10f;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_21154(M756MT *r)
{
    return fn_1_20C6C(r) * 2.3283064e-10f;
}

f32 fn_1_21318(M756MT *r)
{
    return (0.5f + fn_1_20C6C(r)) * 2.3283064e-10f;
}

f64 fn_1_214EC(M756MT *r)
{
    u32 a = fn_1_20C6C(r) >> 5;
    u32 b = fn_1_20C6C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_21864(M756MT *r)
{
    u32 v = fn_1_20C6C(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void RandSeed(u32 seed)
{
    fn_1_20A34(&lbl_1_bss_3D8, seed);
}
#pragma dont_inline reset

#pragma dont_inline on
s32 RandNext(void)
{
    return fn_1_20DF8(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Random integer in 0..n-1 (0 when n == 0). */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_20DF8(&lbl_1_bss_3D8) % n;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_21AE8(void)
{
    return fn_1_21864(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_21B10(f32 scale)
{
    return scale * fn_1_214EC(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Random float in [a, b). */
f32 fn_1_21B48(f32 a, f32 b)
{
    return a + (b - a) * fn_1_20F90(&lbl_1_bss_3D8);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21B98(void)
{
    fn_1_20A34(&lbl_1_bss_3D8, 5489);
}
#pragma dont_inline reset
