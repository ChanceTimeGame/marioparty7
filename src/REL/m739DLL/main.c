#define M739DLL_IMPL
#include "dolphin.h"
#include "game/audio.h"
#define OPENING_EXT_SPRINTF_VA
#include "game/board/opening_ext.h"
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
#include "game/hu3d.h"
#define STD_DELETE fn_1_1BACC
#define STD_NEW __nw__FUl
#include "REL/std_views.h"
#pragma mpwc_relax on
/* m777: a C++ minigame (thread.cpp, new.cpp, ...). A singleton "game" object runs a script on a
 * coroutine thread (CThread, resumed once per frame by the object manager) and reports through
 * GwPlayer. Virtual calls are written as explicit vtable structs. Game flow (fn_1_15C4 script,
 * driven by fn_1_2D800/fn_1_2D910): wipe in -> event(0,0) -> wait message -> BGM 0x3C, "start"
 * message -> event(0,1) -> loop: tick preTimer, show the timer when it hits 0, until timer done
 * or event 2 fires -> "finish" message, event(0,4), winners message, jingle 0x68 / 0x6A ->
 * fn_1_2DEE8: bss_194 = 1, omSysExitReq = 1 -> fade out -> game destructor -> omOvlReturnEx. */

struct M739Game_s;

typedef struct M739GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M739Game_s *(*dtor)(struct M739Game_s *, s16);
    /* 0xC */ void (*init)(struct M739Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M739Game_s *);
    /* 0x14 */ void (*fini)(struct M739Game_s *);
} M739GAMEVT;

/* Base class: the list of winners (GwPlayer indices, -1 = empty) and the end-of-game message wait. */
typedef struct M739Game_s {
    /* 0x00 */ M739GAMEVT *vt;
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 exitHis; /* history offset passed to omOvlReturnEx */
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mesTimer; /* frames left on the winners message */
} M739GAME; /* size 0x30 */

extern M739GAME *lbl_1_bss_10;
extern u8 lbl_1_bss_2D4; /* exit requested */
extern u8 lbl_1_bss_2D5; /* keep the BGM running through the exit */
extern s32 lbl_1_bss_2CC; /* winners message length in frames */
extern M739GAMEVT lbl_1_data_15C8;

extern void fn_1_1BACC(void *ptr); /* operator delete */
extern void fn_1_38118(void);

void fn_1_2D800(OMOBJ *obj);
void fn_1_2D910(OMOBJ *obj);
void fn_1_2D8A4(M739GAME *game);
void fn_1_2DEBC(void);

/* ---- Small helpers (frame conversions, accessors, empty virtual slots) ---- */

struct M739Stage_s;

/* Vector with a raw buffer (capacity, size, buffer): the solver's Vec / f32 arrays. */
typedef struct M739SVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M739SVEC;

/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M739Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M739Focus_s *next;
} M739FOCUS;

static f32 M739VecMag(Vec *v)
{
    return PSVECMag(v);
}

extern void m777_fn_1_43F8(struct M739Stage_s *p);
/* overridden: extern void fn_1_2D37C(void); */
extern void m777_fn_1_61D0(void);
extern void m777_fn_1_6314(void);
extern void m777_fn_1_708C(void *p, s32 v);
extern M739FOCUS *fn_1_1DF8C(M739FOCUS *p, s32 v);
extern void m777_fn_1_7094(void *p, s32 v);
struct M739MT_s;
extern void fn_1_326B0(struct M739MT_s *rng, u32 seed);
extern struct M739EvPair_s *fn_1_244E4(struct M739EvPair_s *p, s16 del);
extern u32 fn_1_32A74(struct M739MT_s *rng);
extern f32 fn_1_334E0(struct M739MT_s *rng);
extern u8 lbl_1_bss_2E0[];
extern u8 lbl_1_bss_2D8;
extern u8 lbl_1_bss_2D9;
extern u8 lbl_1_data_16C8;
extern void *lbl_1_bss_298;
extern void *lbl_1_bss_2A0;
extern M739GAMEVT lbl_1_data_1478;
extern M739GAMEVT lbl_1_data_1468;

s32 fn_1_F4(s32 sec);

typedef struct M739Node_s {
    /* 0x0 */ struct M739Node_s *next;
    /* 0x4 */ struct M739Node_s *prev;
} M739NODE;
extern void fn_1_2C80C(M739NODE *n);
extern void fn_1_2C87C(M739NODE *n);
extern void fn_1_2C8A0(M739NODE *n, M739NODE *pos);
extern void fn_1_2C8D0(M739NODE *n, M739NODE *pos);

/* Per-slot defaults: two ints and two floats. */
typedef struct M739Pair_s {
    /* 0x0 */ s32 a;
    /* 0x4 */ s32 b;
    /* 0x8 */ f32 y;
    /* 0xC */ f32 x;
} M739PAIR;

extern M739PAIR lbl_1_data_690;

void m777_fn_1_1AA88(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void m777_fn_1_1AAB4(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

typedef struct M739Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M739FLAGS;

void m777_fn_1_1E730(void)
{
    lbl_1_bss_2D8 = 1;
}

void m777_fn_1_1E744(void)
{
    lbl_1_bss_2D9 = 1;
}

void *m777_fn_1_19D30(void *p) { return p; }
void *m777_fn_1_1A330(void *p) { return p; }
void m777_fn_1_1AA78(void *p) { }
void m777_fn_1_1AA7C(void *p) { }
void m777_fn_1_1AA80(void *p) { }
void m777_fn_1_1AA84(void *p) { }
void m777_fn_1_1AAB0(void *alloc, void *p) { }
void m777_fn_1_1AADC(void *alloc, void *p) { }

/* ---- CModel: wrapper around a Hu3D model id (s16 at +0, -1 = none) ---- */

typedef struct M739Model_s {
    /* 0x0 */ s16 id;
} M739MODEL;

extern void fn_1_2E9B8(M739MODEL *m, s32 arg);

s16 fn_1_2EDD8(M739MODEL *m, s16 id);
extern M739MODEL *__ct__12M739ModelObjFl(M739MODEL *m, s32 arg);
extern void fn_1_2EE20(M739MODEL *m, u32 attr);
extern void fn_1_2EE58(M739MODEL *m, u32 attr);
extern u32 fn_1_2EE90(M739MODEL *m);
extern void fn_1_2EF40(M739MODEL *m, Vec *v);
extern Vec *fn_1_2EF88(M739MODEL *m, Vec *v);
extern void fn_1_2EFD0(M739MODEL *m, Vec *v);
extern Vec *fn_1_2F018(M739MODEL *m, Vec *v);
extern void fn_1_2F060(M739MODEL *m, f32 y);
extern f32 fn_1_2F0B0(M739MODEL *m);
extern void fn_1_2F0EC(M739MODEL *m, Vec *v);
extern void fn_1_2F134(M739MODEL *m, f32 s);
extern void fn_1_2F17C(M739MODEL *m, f32 tpLvl);
extern void fn_1_2F1B4(M739MODEL *m, s16 layer);
extern void fn_1_2F1EC(M739MODEL *m, u16 cameraBit);
extern u8 fn_1_2F224(M739MODEL *m, u16 cameraBit);
extern s32 fn_1_2F2D8(M739MODEL *m, u8 dynamicF);
extern void fn_1_2F408(M739MODEL *m, char *objName, Mtx mtx);
extern HSF_OBJECT *fn_1_2F44C(M739MODEL *m, char *objName);
extern void fn_1_2F878(M739MODEL *m);
extern void fn_1_2F970(M739MODEL *m);
extern void fn_1_2F9A0(M739MODEL *m);
extern void fn_1_2F9D0(M739MODEL *m, char *objName);
extern void fn_1_2FA08(M739MODEL *m);
extern Vec *fn_1_2FC84(M739MODEL *m, char *objName, Vec *pos);
extern void fn_1_2FCD4(M739MODEL *m, f32 time);
extern void fn_1_2FD0C(M739MODEL *m, f32 time);
extern void fn_1_302F8(M739MODEL *m);
extern void fn_1_30328(M739MODEL *m);
extern void fn_1_303D8(M739MODEL *m);

/* ---- CCharMotion: char model id (s32 at +4) ---- */

/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M739Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M739VEC;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M739VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M739VECV;

/* Char motion wrapper: model handle at +0 (CModel base), char id, cache of created motions. */
typedef struct M739Char_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ s32 id;
    /* 0x8 */ M739VECV motions;
} M739CHAR;

extern M739VECV *fn_1_4F30(M739VECV *v, s16 del);

/* ---- Camera wrapper: pos, up, target ---- */

typedef struct M739Cam_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M739CAM;

/* ---- Destructor family: (this, del) frees this when del > 0 ---- */

typedef struct M739Obj_s {
    /* 0x0 */ void *vt;
} M739OBJ;

struct M739Model2_s;
extern void *fn_1_306A4(struct M739Model2_s *p, s16 del);
extern M739SVEC *fn_1_23B9C(M739SVEC *p, s16 del);
extern struct M739VecV_s *fn_1_28600(struct M739VecV_s *v, s16 del);
extern void fn_1_1E414(M739FOCUS *p);
extern void *fn_1_2C818(void *p, s16 del);
extern void fn_1_2C900(M739NODE *a, M739NODE *b);
/* overridden: struct M739DLCache_s;
extern struct M739DLCache_s *fn_1_2BD5C(struct M739DLCache_s *p, s16 del); */
extern void *lbl_1_bss_1D0;
extern void *lbl_1_bss_C;
extern void *m777_lbl_1_bss_50;
extern void *m777_lbl_1_bss_54;
extern void *m777_lbl_1_bss_58;
extern void *m777_lbl_1_bss_5C;
extern void *lbl_1_bss_1D8;
extern struct SprCache_s *lbl_1_bss_288;
/* dup: extern u8 lbl_1_data_1478[]; */

/* ---- Slice 0x0..0x2D58: camera controller, tween, sort, ripples, input ---- */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M739Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M739PTMF;

/* Camera pose: position and rotation quaternion. */
typedef struct M739Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion rot;
} M739POSE; /* size 0x1C */

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M739Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M739TWEEN; /* size 0x14 */

/* Camera wrapper with a flag byte (used for the +0x90 camera of the controller). */
typedef struct M739CamB_s {
    /* 0x00 */ M739CAM cam;
    /* 0x24 */ u8 flags;
} M739CAMB;

/* Projection parameters filled by fn_1_1D654; fov at +0x18, blend at +0x1C. */
typedef struct M739View_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M739VIEW; /* size 0x24 */

/* Event passed to the camera controller's listener. */
typedef struct M739Event_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 type;
} M739EVENT;

/* Camera controller (singleton in bss_20). */
typedef struct M739CamCtl_s {
    /* 0x00 */ M739NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *vt2;
    /* 0x14 */ M739CAM cam;
    /* 0x38 */ M739PTMF state;
    /* 0x44 */ M739POSE from;
    /* 0x60 */ M739POSE to;
    /* 0x7C */ M739TWEEN tw;
    /* 0x90 */ M739CAMB cam2;
} M739CAMCTL;

typedef u8 (*M739CMP)(f32 *, f32 *);

extern u32 m777_lbl_1_rodata_10[4];
extern M739POSE m777_lbl_1_rodata_40[3];
extern u32 m777_lbl_1_data_3C[];
extern M739PTMF m777_lbl_1_data_0;
extern M739PTMF m777_lbl_1_data_C;
extern M739PTMF m777_lbl_1_data_18;
extern M739PTMF m777_lbl_1_data_24;
extern M739PTMF m777_lbl_1_data_30;
extern s32 m777_lbl_1_bss_0;
extern s32 m777_lbl_1_bss_4;
extern f32 m777_lbl_1_bss_8;
extern f32 m777_lbl_1_bss_C;
extern s32 m777_lbl_1_bss_10;
extern s32 m777_lbl_1_bss_14;
extern f32 m777_lbl_1_bss_18;
extern f32 m777_lbl_1_bss_1C;
extern s32 m777_lbl_1_bss_28;
extern s8 m777_lbl_1_bss_2C;
extern s32 m777_lbl_1_bss_30;
extern s32 m777_lbl_1_bss_34;
extern f32 m777_lbl_1_bss_38;
extern f32 m777_lbl_1_bss_3C;

extern M739MODEL *__ct__12M739ModelObjFl(M739MODEL *m, s32 arg);
extern void fn_1_2F1B4(M739MODEL *m, s16 layer);
extern void fn_1_2F878(M739MODEL *m);
s16 fn_1_2EDD8(M739MODEL *m, s16 id);
extern void fn_1_2EE58(M739MODEL *m, u32 attr);
extern void fn_1_2EE20(M739MODEL *m, u32 attr);
extern void *fn_1_23F48(void *p);
extern void *fn_1_24770(void *p, s16 del);
extern void *fn_1_24DE4(void *p, s16 del);
extern void fn_1_24ED0(void *f, s32 key);
extern void fn_1_2FCD4(M739MODEL *m, f32 time);
extern struct M739Model2_s *fn_1_30514(struct M739Model2_s *m, u32 id);
extern f32 fn_1_2FEE0(M739MODEL *m);
extern void fn_1_30730(struct M739Model2_s *m, u32 id);
typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M739MODELREC;

typedef struct M737Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M737VEC;

struct M737Vec_s;

typedef struct M737Char_s {
    /* 0x00 */ M739MODELREC m;
    /* 0x04 */ M737VEC motions;
} M737CHAR;

void fn_1_30984(M737CHAR *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_30890(M737CHAR *c, u32 key, s32 attr);
extern void *fn_1_2966C(void *obj, s32 type);
extern void *fn_1_29748(void *obj, s16 del);
extern void fn_1_24DC8(void **p);
extern void fn_1_251E8(s32 ch, s32 evt, f32 delay);
extern void __ptmf_scall(...);
typedef struct M737CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M739CAMENT;


extern void fn_1_1C62C(M739CAM *cam, u16 cameraBit);

extern void fn_1_1DC08(M739CAM *cam, M739POSE *pose);
extern void fn_1_1DCA8(M739CAM *cam, M739POSE *pose);
extern void fn_1_1DD0C(M739CAM *cam, M739POSE *a, M739POSE *b, f32 t);
extern void fn_1_1C260(M739CAM *cam);
extern void fn_1_1E274(M739VEC *v, s32 idx);
extern void fn_1_1D654(M739VIEW *v);
extern void fn_1_1D760(M739VIEW *v, u16 cameraBit);
extern f32 fn_1_1C6E4(M739CAM *cam, M739VIEW *view, M739VEC *list);
extern void m777_fn_1_D50(M739CAMCTL *c, M739POSE *to, f32 sec);
extern void m777_fn_1_A10(M739CAMCTL *c, M739POSE *target, M739POSE *out, f32 t);
extern u8 m777_fn_1_E00(M739CAMCTL *c);
extern f32 fn_1_44BC(M739TWEEN *t);
extern void fn_1_4444(M739TWEEN *t, f32 to, s32 mode);
extern void fn_1_4488(M739TWEEN *t, f32 from, f32 to, s32 limit);
extern void m777_fn_1_1168(f32 **first, f32 **last, M739CMP cmp);
extern void m777_fn_1_1548(f32 **a, f32 **b, f32 **c, M739CMP cmp);
extern void m777_fn_1_1668(f32 **first, f32 **last, M739CMP cmp);
extern void m777_fn_1_1158(void);
extern void m777_fn_1_1160(void);
extern void m777_fn_1_630(M739CAMCTL *c, M739EVENT *ev);
extern void m777_fn_1_6A4(M739CAMCTL *c);
extern void m777_fn_1_83C(M739CAMCTL *c);
extern void *__nw__FUl(u32 size); /* operator new */
extern double cos(double x);

typedef struct M739Model2_s {
    /* 0x00 */ M739MODEL m;
    /* 0x04 */ M739VECV motions;
} M739MODEL2; /* size 0x10 */

void m777_fn_1_200(M739MODEL2 *m);

/* vector begin()/end()/ctor. */

static void **M739Vec_Begin(M739VEC *v)
{
    void ***pd = &v->data;

    return *pd;
}

static void **M739Vec_End(M739VEC *v)
{
    void ***pd = &v->data;

    return *pd + v->count;
}

#define M739_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }

/* ---- Pad / COM stick input (CMgInput family), ripples ---- */

typedef struct M739Ctx_s {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ f32 time;
} M739CTX;

/* Stick input source: vt, player slot pointer, owner, side flag, pad number. The COM subclass adds
 * the motion-driven fields (+0x14..+0x20). */
typedef struct M739Input_s {
    /* 0x00 */ void *vt;
    /* 0x04 */ s32 *a;
    /* 0x08 */ M739CTX *c;
    /* 0x0C */ u8 side;
    /* 0x10 */ s32 pad;
    /* 0x14 */ s32 rep;
    /* 0x18 */ s32 wait;
    /* 0x1C */ f32 start;
    /* 0x20 */ s32 frames;
} M739INPUT;

/* COM controller: +4 points at the player object (player number, then the char motion wrapper). */
typedef struct M739Com_s {
    /* 0x00 */ void *vt;
    /* 0x04 */ s32 *owner;
    /* 0x08 */ M739CTX *c;
    /* 0x0C */ s32 idx;
    /* 0x10 */ f32 prev;
    /* 0x14 */ s32 rep;
    /* 0x18 */ s32 wait;
    /* 0x1C */ f32 start;
    /* 0x20 */ s32 frames;
} M739COM;

/* Table entry of COM stick behaviours (rodata_FC). */
typedef struct M739ComEnt_s {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ s32 reps;
    /* 0xC */ s32 secs;
} M739COMENT;

/* One expanding ripple: position, radius, alpha and alpha decay per frame. */
typedef struct M739Ripple_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ f32 alpha;
    /* 0x14 */ f32 fade;
} M739RIPPLE; /* size 0x18 */

/* Ripple manager (singleton in bss_54): at most 40 ripples. */
typedef struct M739RippleMgr_s {
    /* 0x00 */ M739NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M739MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ M739VEC vec;
} M739RIPPLEMGR;

extern u8 m777_lbl_1_data_60[];
extern u8 m777_lbl_1_data_74[];
extern u32 m777_lbl_1_data_AC[];
extern u32 m777_lbl_1_data_D0[];
extern M739PTMF m777_lbl_1_data_A0;
extern M739COMENT m777_lbl_1_rodata_FC[];
extern f32 m777_lbl_1_rodata_1B0[2][3];
extern GXVtxDescList m777_lbl_1_rodata_1C8[];
extern GXVtxAttrFmtList m777_lbl_1_rodata_1E8[];
extern void *m777_lbl_1_bss_50;
extern void *m777_lbl_1_bss_54;

extern void fn_1_2F1B4(M739MODEL *m, s16 layer);
extern M739MODEL *m777_fn_1_1AAE0(M739MODEL *m);
extern M739MODEL *m777_fn_1_1AB34(M739MODEL *m, s16 del);
extern f32 fn_1_34894(f32 a, f32 b);
extern s32 fn_1_347D8(s32 n);
extern f64 m777_fn_1_3260(f64 x);
extern u32 fn_1_2EE90(M739MODEL *m);
extern f32 fn_1_1EF10(M739CHAR *c);
extern f32 fn_1_1EEA4(M739CHAR *c);
typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;

void fn_1_45C8(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
extern void m777_fn_1_88B8(struct M739Fx_s *w, GXTexMapID a, u32 b, Mtx mtx);
extern void fn_1_1AC10(u32 id, s32 a, s32 b, s32 c, s32 d);
extern void **fn_1_30484(M739VEC *v, void **it);

/* vector::erase(it): shifts the tail down and returns it. */

/* ===== Slice 0x2D58-0x5BD8, part 1 ===== */

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

#define M739_VEC_MAX 0x3FFFFFFF


static u32 M739Vec_AllocMax(void)
{
    return M739_VEC_MAX;
}

static u32 M739Vec_MaxSize2(M739VEC *vec)
{
    return M739Vec_AllocMax();
}

static u32 M739Vec_MaxSize(M739VEC *vec)
{
    return M739Vec_MaxSize2(vec);
}

static u32 M739Vec_Capacity(M739VEC *vec)
{
    return vec->unk0;
}

static void **M739Vec_EndB(M739VEC *vec)
{
    void ***p = &vec->data;

    return *p + vec->count;
}

static void **M739Vec_CopyBackward(void **first, void **last, void **result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void M739Vec_Fill(void **dst, s32 n, void **val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

extern s32 m777_lbl_1_bss_40;
extern s32 m777_lbl_1_bss_44;
extern f32 m777_lbl_1_bss_48;
extern f32 m777_lbl_1_bss_4C;
extern s32 m777_lbl_1_bss_60;
extern s32 m777_lbl_1_bss_64;
extern s32 m777_lbl_1_bss_68;
extern s32 m777_lbl_1_bss_6C;
extern s32 m777_lbl_1_bss_70;
extern f32 m777_lbl_1_bss_74;
extern f32 m777_lbl_1_bss_78;
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern s32 lbl_1_bss_8;
extern s32 m777_lbl_1_bss_98;
extern s32 m777_lbl_1_bss_9C;
extern f32 m777_lbl_1_bss_A0;
extern f32 m777_lbl_1_bss_A4;

extern void m777_fn_1_D06C(void);
extern void m777_fn_1_D0EC(void);
typedef struct M739TNode_s M739TNODE;

typedef struct M783TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M739TPAIR;

struct M739TNode_s {
    /* 0x00 */ M739TNODE *left;
    /* 0x04 */ M739TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M739TPAIR pair;
};

typedef struct M783Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M739TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M739TNODE *begin;
} M739TREE;

typedef struct M783TIter_s {
    M739TNODE *n;
} M739TIT;

void fn_1_1AA44(u32 *ids, s32 count);
extern u32 m777_lbl_1_rodata_258[4];

#pragma dont_inline on
/* Loader helper (singleton in bss_5C): preloads the four sound/sprite ids. */

void *m777_fn_1_32AC(void *p)
{
    m777_lbl_1_bss_5C = p;
    m777_fn_1_D06C();
    fn_1_1AA44(m777_lbl_1_rodata_258, 4);
    return p;
}

extern M739CAMCTL *m777_fn_1_388(M739CAMCTL *p);
struct M739Stage_s;
extern struct M739Stage_s *m777_fn_1_3D54(struct M739Stage_s *p);
extern struct M739Fx_s *m777_fn_1_80D8(struct M739Fx_s *p);
extern M739RIPPLEMGR *m777_fn_1_2038(M739RIPPLEMGR *p);

/* ---- The game object (size 0x370): base game, script thread, event listener, state ---- */

typedef struct M739CTimer_s {
    /* 0x0 */ void *timer;
} M739CTIMER;

/* State object owned by the game (size 0x48). */
typedef struct M739State_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ u8 container[0x30];
    /* 0x34 */ s32 preTimer; /* frames before the countdown timer is shown */
    /* 0x38 */ M739CTIMER timer;
    /* 0x3C */ void *helper; /* loader helper (m777_fn_1_32AC) */
    /* 0x40 */ s32 busy; /* camera moves in progress */
    /* 0x44 */ u8 over; /* game-over event received */
} M739STATE;

typedef struct M739Thread_s {
    /* 0x000 */ void *vt;
    /* 0x004 */ u8 pad[0x334];
} M739THREAD2; /* size 0x338 */

typedef struct M739Main_s {
    /* 0x000 */ M739GAME base;
    /* 0x030 */ M739THREAD2 thread;
    /* 0x368 */ void *listener;
    /* 0x36C */ M739STATE *state;
} M739MAIN; /* size 0x370 */

typedef struct M739StateHolder_s {
    /* 0x0 */ M739STATE *state;
} M739STATEHOLDER;

extern u32 m777_lbl_1_data_128[];

extern void *m777_fn_1_247C8(M739THREAD2 *t, u32 stackSize);
extern void *m777_fn_1_24844(M739THREAD2 *t, s16 del);
extern void *m777_fn_1_248F0(M739THREAD2 *t, void *arg);
extern void *fn_1_382EC(M739THREAD2 *t, s32 arg);
extern void *fn_1_2469C(void *p);
extern void *fn_1_297B4(void *p);
extern void *fn_1_298C4(void *p, s16 del);
extern void *m777_fn_1_24E70(M739CTIMER *t, s32 kind);
extern void m777_fn_1_24F08(M739CTIMER *t, s16 del);
extern void m777_fn_1_24F5C(M739CTIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern void m777_fn_1_25104(M739CTIMER *t, s32 mode);
extern void m777_fn_1_251B8(M739CTIMER *t);
extern u8 m777_fn_1_25250(M739CTIMER *t);
extern M739GAME *fn_1_2D574(M739GAME *game);
extern M739GAME *fn_1_2D5F8(M739GAME *game, s16 del);
extern void fn_1_34780(u32 seed);
extern void fn_1_17FD8(s32 a);
extern void fn_1_24874(void);
extern void fn_1_29D78(void);
extern u8 fn_1_2DBB4(void);
extern void fn_1_2DC30(void);
extern void fn_1_2DAF4(void);
extern void fn_1_2DB54(void);
extern void fn_1_2DE90(void);
extern void fn_1_2DEE8(void);
extern int fn_1_17EF8(int seId);
extern void fn_1_17F48(s32 a, s32 b, f32 x, f32 y);
extern void fn_1_1DA8(void);
extern void m777_fn_1_3A74(M739MAIN *g);
extern u8 m777_fn_1_39E8(M739MAIN *g);

/* ---- Stage object (singleton bss_58): eleven models, the shadow, a scroll time ---- */

typedef struct M739Stage_s {
    /* 0x00 */ M739NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ void *vt2; /* listener */
    /* 0x14 */ M739MODEL m[11];
    /* 0x2C */ f32 time;
} M739STAGE; /* size 0x30 */

extern u32 m777_lbl_1_data_174[];
extern char m777_lbl_1_data_168[];
extern Vec m777_lbl_1_rodata_2A8;
extern Vec m777_lbl_1_rodata_2B4;
extern Vec m777_lbl_1_rodata_318;
extern f32 m777_lbl_1_rodata_2C0;
extern void *m777_lbl_1_bss_58;

extern void fn_1_2FF7C(M739MODEL *m, f32 b, u8 a);
extern s32 fn_1_2F2D8(M739MODEL *m, u8 dynamicF);
extern s16 fn_1_2F270(M739MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
extern void fn_1_2F0EC(M739MODEL *m, Vec *v);
extern void fn_1_2F134(M739MODEL *m, f32 s);
extern void fn_1_2F17C(M739MODEL *m, f32 tpLvl);
extern void fn_1_2EF40(M739MODEL *m, Vec *v);
extern void fn_1_2F060(M739MODEL *m, f32 y);
extern void fn_1_2EE58(M739MODEL *m, u32 attr);
s16 fn_1_2EDD8(M739MODEL *m, s16 id);
extern void *m777_fn_1_22BD8(void *s, u16 camBit, Vec *dir, f32 fovDeg);
extern void m777_fn_1_22EAC(void *s, u8 lowRes);
extern void m777_fn_1_23A90(s32 a);
extern f64 m777_fn_1_455C(f64 x);
extern Vec *m777_fn_1_5BC(u8 *src, Vec *dst);

/* ---- Splash effect object (size 0x40): base, char motion, model, position ---- */

/* Wrapping phase value: range [lo, hi), width hi - lo, current value (m777_fn_1_7194 ctor). */
typedef struct M739Wrap_s {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ f32 range;
    /* 0xC */ f32 cur;
} M739WRAP;

typedef struct M739Splash_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ M739MODEL m; /* motion/model wrapper */
    /* 0x06 */ u8 pad6[0x12];
    /* 0x18 */ M739MODEL2 mdl;
    /* 0x28 */ u8 mdlPad[4];
    /* 0x2C */ M739WRAP ctl; /* wrapping phase, m777_fn_1_7194 */
    /* 0x3C */ s32 life;
} M739SPLASH;

extern u32 m777_lbl_1_rodata_300[3];
extern f32 m777_lbl_1_rodata_30C;
extern f32 m777_lbl_1_rodata_310;
extern f32 m777_lbl_1_rodata_314;
extern f32 m777_lbl_1_rodata_324;

extern void *fn_1_336B0(void *p, s32 slot, s32 n);
extern void *fn_1_33718(void *p, s16 del);
extern M739WRAP *m777_fn_1_7194(M739WRAP *v, f32 x, f32 y, f32 z);
typedef struct MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} MOTENT;

typedef struct MotVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ MOTENT *data;
} MOTVEC;

typedef struct Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ MOTVEC motions;
} CHAR;

void fn_1_1EBB4(CHAR *c, u32 *keys, s32 n);
extern void fn_1_1EE2C(M739MODEL *m, u32 id, u16 flag);
typedef struct ModelRec_s {
    /* 0x0 */ s16 model;
} MODELREC;

typedef struct CharMod_s {
    /* 0x00 */ MODELREC rec;
    /* 0x04 */ s32 id;
    /* 0x08 */ MOTVEC motions;
} CHARMOD;

void fn_1_1EC6C(CHARMOD *c, u32 key, u32 attr);
extern void fn_1_2F3A0(M739MODEL *m, Mtx mtx);
extern void fn_1_1A244(u16 a, s32 b, Vec *v);
extern void fn_1_2F408(M739MODEL *m, char *objName, Mtx mtx);

typedef struct M739Names_s {
    char *n[2];
} M739NAMES;

typedef struct M739Offs_s {
    Vec v[2];
} M739OFFS;

extern M739NAMES m777_lbl_1_rodata_390;
extern M739OFFS m777_lbl_1_rodata_398;
extern f32 m777_lbl_1_rodata_3B0;
extern f32 m777_lbl_1_rodata_3B4;
extern f32 m777_lbl_1_rodata_3B8;
extern f32 m777_lbl_1_rodata_3BC;
extern f32 m777_lbl_1_rodata_358;
extern u8 m777_fn_1_7304(M739WRAP *c, f32 t);
extern f32 m777_fn_1_734C(M739WRAP *c, f32 t);
extern void m777_fn_1_72C0(M739WRAP *c, f32 v);
extern f32 m777_fn_1_751C(M739WRAP *c, f32 a, f32 b);
extern void m777_fn_1_7284(M739WRAP *c, f32 t);
extern void fn_1_1ED3C(M739MODEL *m, u32 id, f32 a, f32 b, u32 attr);
extern s32 fn_1_19184(u16 a, s32 b, Vec *v);
extern f32 fn_1_45B4(f32 x);
extern void m777_fn_1_4F3C(M739SPLASH *p);

/* ---- Player (team) object, size 0x84: two feet (splash objects), two input controllers ---- */

typedef struct M739PoseB_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ u8 pad10[0xC];
} M739POSEB; /* size 0x1C, flags at +0x10/+0x14 as M739FLAGS */

typedef struct M739Player_s {
    /* 0x00 */ M739NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M739PTMF state; /* current state function */
    /* 0x1C */ M739SPLASH *feet[2];
    /* 0x24 */ M739MODEL *model;
    /* 0x28 */ u8 flag : 1;
    /* 0x2C */ Vec pos;
    /* 0x38 */ f32 speed;
    /* 0x3C */ M739POSEB poses[2];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M739INPUT *inputs[2];
} M739PLAYER; /* size 0x84 */

extern u32 m777_lbl_1_data_250[];
extern u32 m777_lbl_1_data_260[];
extern M739PTMF m777_lbl_1_data_204;
extern M739PTMF m777_lbl_1_data_210;
extern M739PTMF m777_lbl_1_data_238;
extern M739PTMF m777_lbl_1_data_244;
extern f32 m777_lbl_1_rodata_440;
extern Vec m777_lbl_1_data_198[];
extern f32 m777_lbl_1_rodata_3C0;
extern f32 m777_lbl_1_rodata_3C4;
extern f64 m777_lbl_1_rodata_3C8;
extern f64 m777_lbl_1_rodata_3D0;
extern f64 m777_lbl_1_rodata_3D8;
extern f64 m777_lbl_1_rodata_328;
extern f32 m777_lbl_1_rodata_3E0;
extern f32 m777_lbl_1_bss_124;
extern f32 m777_lbl_1_bss_128;
extern M739VEC m777_lbl_1_bss_D0;
extern M739POSEB m777_lbl_1_bss_EC[2];
extern s32 m777_lbl_1_bss_DC;

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void fn_1_16F34(u32 *arr);
extern void CharEffectLayerSet(s16 layer);
extern void fn_1_2A030(s32 a, void (*fn)(void));
extern void m777_fn_1_6194(void);
extern void m777_fn_1_5BD8(M739PLAYER *p);
extern struct M739InputHolder_s *m777_fn_1_6EB4(struct M739InputHolder_s *p, s16 del);
extern void m777_fn_1_6F30(void *p);
extern void m777_fn_1_6F5C(void *p);
extern struct M739SplashHolder_s *m777_fn_1_6FE0(struct M739SplashHolder_s *p, s16 del);
extern void m777_fn_1_7060(void *p);
extern void *fn_1_1E220(void *p, s16 del);

typedef struct M739InputVt_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ void *(*dtor)(void *, s16);
    /* 0x0C */ void (*reset)(void *);
    /* 0x10 */ f32 (*stick)(void *);
} M739INPUTVT;

/* Event listener object created by the setup (listener at +0, object node at +4). */
typedef struct M739EvObj_s {
    /* 0x00 */ void *lvt;
    /* 0x04 */ M739NODE node;
    /* 0x0C */ void *vt;
    /* 0x10 */ s32 type;
} M739EVOBJ; /* size 0x14 */

extern void fn_1_16F34(u32 *arr);
extern void __ptmf_scall(...);

/* for_each over every player: calls the member function pointer `f` on each. */
#pragma dont_inline off
void m777_fn_1_586C(M739PTMF *f)
{
    M739PTMF a;
    M739PTMF b;
    M739PTMF c;
    M739PTMF *p1;
    M739PTMF *p2;
    M739PTMF fn;
    M739PTMF ret;
    void **it;
    void **end;
    register void *obj;

    a = *f;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    end = M739Vec_End(&m777_lbl_1_bss_D0);
    for (it = M739Vec_Begin(&m777_lbl_1_bss_D0); it != end; it++) {
        obj = *it;
        asm {
            mr r3, obj
            addi r12, r1, 0x2c
            bl __ptmf_scall
            nop
        }
    }
    ret = fn;
}

/* ===== Slice 0x5BD8-0x8A64 ===== */

/* Holder of an input pointer: deletes the input, then itself. */
typedef struct M739InputHolder_s {
    M739INPUT *in;
} M739INPUTHOLDER;

/* Holder of a foot pointer: tears the foot down, then itself. */
typedef struct M739SplashHolder_s {
    M739SPLASH *sp;
} M739SPLASHHOLDER;

/* Wrapping phase: x = clamp into [lo, hi) by wrapping with the range. */
extern f32 m777_lbl_1_rodata_37C;
f32 m777_fn_1_7478(M739WRAP *w, f32 t);

#pragma dont_inline on
M739WRAP *m777_fn_1_7194(M739WRAP *w, f32 a, f32 b, f32 c)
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
    w->cur = m777_fn_1_7478(w, c);
    return w;
}

f32 m777_fn_1_7478(M739WRAP *w, f32 t)
{
    if (t < w->lo) {
        return w->hi - (f32)fmod(w->lo - t, w->range);
    } else if (t >= w->hi) {
        return w->lo + (f32)fmod(t - w->hi, w->range);
    }
    return t;
}

#define M739_WRAP(out, w, t)                                     \
    do {                                                         \
        if ((t) < (w)->lo) {                                     \
            (out) = (w)->hi - (f32)fmod((w)->lo - (t), (w)->range); \
        } else if ((t) >= (w)->hi) {                             \
            (out) = (w)->lo + (f32)fmod((t) - (w)->hi, (w)->range); \
        } else {                                                 \
            (out) = (t);                                         \
        }                                                        \
    } while (0)

/* Copy of the sort used by the player vector (statics bss_134 / bss_138). */
extern s32 m777_lbl_1_bss_134;
extern s8 m777_lbl_1_bss_138;
extern void m777_fn_1_7C9C(f32 **a, f32 **b, f32 **c, M739CMP cmp);
extern void m777_fn_1_7DBC(f32 **first, f32 **last, M739CMP cmp);

extern u32 m777_lbl_1_data_234;
extern f32 m777_lbl_1_bss_B0;

extern M739PTMF m777_lbl_1_data_1C8;
extern M739PTMF m777_lbl_1_data_1D4;
extern M739PTMF m777_lbl_1_data_1E0;
extern M739PTMF m777_lbl_1_data_1EC;

/* Game event listener: forwards each event type to every player through its own state function. */

extern f32 m777_lbl_1_bss_12C;
extern s8 m777_lbl_1_bss_130;
extern Vec m777_lbl_1_data_21C[2];
extern f32 fn_1_3485C(f32 x);

extern s32 m777_lbl_1_bss_A8;
extern s32 m777_lbl_1_bss_AC;
extern f32 m777_lbl_1_bss_B4;
extern s32 m777_lbl_1_bss_B8;
extern s32 m777_lbl_1_bss_BC;
extern s32 m777_lbl_1_bss_C0;
extern void *m777_lbl_1_bss_C4[3];
extern void *m777_lbl_1_bss_E0[3];

/* Screen capture effect (singleton bss_50, 0x138 bytes): a model wrapper at +0x10, a texture capture helper at +0x18, a
 * blur helper at +0x38, two buffers and four identity matrices. */
typedef struct M739Fx_s {
    /* 0x00 */ M739NODE node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M739MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ u8 cap[0x20];
    /* 0x38 */ u8 blur[0x20];
    /* 0x58 */ M739VEC bufA; /* texture buffer */
    /* 0x64 */ M739VEC bufB;
    /* 0x70 */ Mtx mtx[4];
    /* 0x130 */ f32 sizeA;
    /* 0x134 */ f32 sizeB;
} M739FX; /* size 0x138 */

extern u32 m777_lbl_1_data_2D4[];
extern u32 m777_lbl_1_data_2D0;
extern void m777_fn_1_912C(M739VEC *v, u32 n, void *val);
extern void m777_fn_1_1ABEC(void *obj, void *img, u16 w, u16 h, GXTexFmt fmt, GXTexWrapMode ws, GXTexWrapMode wt, s32 mips, GXAnisotropy aniso);
extern void m777_fn_1_1C330(void *obj, ANIMDATA *src, struct M739VecV_s *buf, s32 aniso);
ANIMDATA * fn_1_1AB34(s32 id);
extern f32 m777_lbl_1_rodata_4A8;

extern f32 m777_lbl_1_bss_150; /* texture scale divisor */
extern f32 m777_lbl_1_bss_154;

/* ---- Slice 0x8A64-0xB8C8: water composite draw, byte vector, team sort, static constants, viewport / sound helpers ---- */

extern f32 m777_lbl_1_rodata_4D8;
extern f32 m777_lbl_1_rodata_4DC;
extern GXColor m777_lbl_1_rodata_4A4;
extern f32 m777_lbl_1_rodata_4E4[3][2][3];
extern GXVtxDescList m777_lbl_1_rodata_52C[];
extern GXVtxAttrFmtList m777_lbl_1_rodata_54C[];
extern u8 m777_lbl_1_rodata_5A0[];
extern u8 m777_lbl_1_rodata_4A0[];
extern u8 m777_lbl_1_rodata_660[];
extern u8 m777_lbl_1_rodata_6E0[];

void m777_fn_1_9020(M739FX *fx);

/* Static constructor: 5 min in frames, 1800, finish line x 5700, 0.2724, texture scale 1200 and y offset 0 (the water effect). */
extern s32 m777_lbl_1_bss_140;
extern s32 m777_lbl_1_bss_144;
extern f32 m777_lbl_1_bss_148;
extern f32 m777_lbl_1_bss_14C;

/* ---- Ranking: sort the player slots by team group (key = slot | grp << 16), then keep the slot ---- */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M739ICmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M739ICMP;

extern s32 lbl_1_bss_280;
extern s8 lbl_1_bss_284;

void fn_1_16FF0(s32 *first, s32 *last);
void fn_1_17254(s32 *a, s32 *b, s32 *c);
s32 *fn_1_17344(s32 *first, s32 *last, M739ICMP *cmp);
s32 *fn_1_17670(s32 *first, s32 *last, M739ICMP *cmp);
void fn_1_17A58(s32 *first, s32 *last);

#define M739_ISWAP(a, b)    \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

#pragma dont_inline off
u8 M739_ILt0(s32 *a, s32 *b)
{
    return *a < *b;
}

u8 M739_ILt1(M739ICMP *c, s32 *a)
{
    return M739_ILt0(a, c->piv);
}

u8 M739_IGt0(s32 *a, s32 *b)
{
    return *a < *b;
}

u8 M739_IGt1(M739ICMP *c, s32 *a)
{
    return M739_IGt0(c->piv, a);
}
#pragma dont_inline on

/* ---- Viewport / camera / positional sound helpers (same code as m782DLL and m784DLL) ---- */

/* One entry per camera bit: the range a sound pans over. */
typedef struct M739SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M739SNDVIEW;

extern M739SNDVIEW lbl_1_data_5D0[16];

/* ---- Slice 0xB8C8-0xE8A8: positional sound wrappers, sprite cache (std::map), operator new heap ---- */

extern char lbl_1_data_6A0[];
extern char lbl_1_data_6BB[];
extern char lbl_1_data_6D8[];
extern char lbl_1_data_6E4[];
extern char lbl_1_data_6EC[];
extern s32 lbl_1_rodata_10;
extern s32 lbl_1_rodata_658;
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

extern OPHEAP *lbl_1_bss_290;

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

/* dup: extern SPRCACHE *lbl_1_bss_288; */

extern void *fn_1_1BE18(OPHEAP *h, u32 n);
extern void fn_1_1BC78(OPHEAP *h, void *p);
extern OPHEAP *fn_1_1BC28(void *mem, s32 size);
extern void fn_1_1B730(void);
extern SPRNODE *fn_1_BA00(SPRNODE **out, SPRCACHE *m, s32 *key);
extern SPRPAIR *fn_1_1ADD4(SPRCACHE *m, s32 *key);
extern SPRNODE *fn_1_1B4B4(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_BB0C(SPRCACHE *m, SPRNODE *n);
extern SPRCACHE *fn_1_BF78(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern void fn_1_C5A8(SPRNODE *x, SPRNODE **root);
extern void fn_1_C670(SPRNODE *x, SPRNODE **root);
extern void fn_1_C168(SPRNODE *x, SPRNODE *root);
/* ---- Sprite cache: lazily creates the map ---- */

#pragma dont_inline off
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

#pragma dont_inline on
void m777_fn_1_D06C(void)
{
    SPRCACHE *m = lbl_1_bss_288;

    if (m == 0) {
        SPRCACHE *n = __nw__FUl(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRCACHE *self = n;
            SPRCACHE *base;
            SPRCACHE *res;

            lbl_1_bss_288 = self;
            base = self;
            fn_1_BF78(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

/* Preloads a list of sprite data numbers. */

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */

/* Key comparator (std::less<int>). */
#pragma dont_inline off
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_BB0C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_BB0C(m, (c)->right); \
    } \
    fn_1_B818(fn_1_BF74(m), &(c)->pair); \
    fn_1_B7F0(fn_1_BF6C((u8 *)m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_BF74(m); \
    fn_1_BF6C((u8 *)m); \
    fn_1_1BACC(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_C788(m); \
    fn_1_C784(&m->root); \
    fn_1_1BACC(a);

static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
#define SPR_RED(n) ((n)->parent & 1)

/* Red-black insert fixup. */

static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

typedef struct M739Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M739DELEGATE;

/* ---- operator new / delete on the free-list heap ---- */

/* ---- Slice 0xE8A8-0x11A88: free-list heap internals, camera look helpers, camera solver, vector templates ---- */

/* Same code as m784DLL 0x11464..0x142DC. */

extern f32 lbl_1_rodata_6F0;
extern f32 lbl_1_rodata_6F4;
extern f32 lbl_1_rodata_6F8;
extern f32 lbl_1_rodata_73C;
extern f32 lbl_1_rodata_740;
extern f32 lbl_1_rodata_750;
extern f32 lbl_1_rodata_754;
extern f32 lbl_1_rodata_758;
extern f32 lbl_1_rodata_75C;
extern f32 lbl_1_rodata_760;
extern f32 lbl_1_rodata_764;
extern f32 lbl_1_rodata_768;
extern f32 lbl_1_rodata_7AC;
extern f32 lbl_1_rodata_7B0;
extern f32 lbl_1_rodata_7B8;
extern char lbl_1_data_715[];
extern char m777_lbl_1_data_487[];
extern char lbl_1_data_74C[];
extern char lbl_1_data_7A8[];

/* dup: extern void *__nw__FUl(u32 size); */
extern void fn_1_1BD5C(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_1BDA0(OPHEAP *h, void *base, s32 size);
extern HEAPBLK *fn_1_1BE80(OPHEAP *h, s32 size);
extern void *fn_1_1BB94(OPHEAP *h, HEAPBLK *blk, s32 size);
extern void fn_1_1C2BC(M739CAM *look, Vec *x, Vec *y, Vec *z);
extern void fn_1_1D7B8(M739VEC *v, u32 n, void **val);
extern s32 fn_1_1CB68(struct M739Solve_s *s, M739CAM *look, M739SVEC *arr);
extern void fn_1_1CD30(struct M739Solve_s *s, void *b);
extern void fn_1_1CED0(struct M739Solve_s *s);
extern void fn_1_1D1A8(struct M739Solve_s *s);
extern void fn_1_1D27C(struct M739Solve_s *s, void *b);
extern void fn_1_1D58C(struct M739Solve_s *s, M739CAM *look);
extern void fn_1_1CAD8(struct M739Solve_s *s, M739CAM *look, void *b, M739SVEC *arr);
extern void fn_1_4FBC(M739SVEC *v);
extern void fn_1_1D9E4(M739SVEC *v, u32 n);
extern void fn_1_1D8B0(M739SVEC *v, u32 n);
/* overridden: extern void fn_1_4980(M739SVEC *v, Vec *pos, u32 n, Vec *val); */
extern void fn_1_2F1B4(M739MODEL *m, s16 layer);
/* dup: extern void fn_1_2FF7C(M739MODEL *m, f32 v, u8 n); */
struct M739CamMotion_s;
extern void fn_1_1E5D8(struct M739CamMotion_s *thisP, u16 bit);
struct M739CamMotion_s;
extern s32 fn_1_1E714(struct M739CamMotion_s *m);

static s32 M739_HeapAlign(u32 n)
{
    return ((n + 0x1F) & ~0x1F) + 0x20;
}

/* ---- Camera look-at helpers (M739CAM: pos, up, target) ---- */

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_1CAD8. */
typedef struct M739Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M739SVEC a; /* Vec[] sphere centers */
    /* 0x40 */ M739SVEC b; /* f32[] sphere radii */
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
} M739SOLVE;

/* Sets the camera pitch to an absolute angle (degrees). */

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M739Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M739SPHERE;

static f32 M739_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M739_Min2(f32 a, f32 b)
{
    return M739_Min1(a, b);
}

static f32 M739_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M739_Max2(f32 a, f32 b)
{
    return M739_Max1(a, b);
}

static f32 M739_Clamp01(f32 x)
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

static Vec *M739_VecDtor(Vec *x)
{
    return x;
}

/* ---- Camera pose / camera motion wrappers ---- */

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M739CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M739CAMMOTION;


static void M739_BlendLook(M739CAM *out, M739POSE *a, M739POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->rot, &b->rot, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_7AC - t);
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

/* ---- Camera focus nodes (camera targets collected by fn_1_1E274) ---- */

extern void fn_1_1E178(M739FOCUS *dst, M739FOCUS *src);

/* ===== Slice 0x11A88-0x146C0: camera motion tail, char motion wrapper, event hub ===== */

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M739Bound_s {
    /* 0x0 */ M739PTMF mfn;
    /* 0xC */ void *obj;
} M739BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M739Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M739BOUND bound;
} M739FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M739MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M739MOTENT;

typedef struct M739KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M739KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M739LookEx_s {
    /* 0x00 */ M739CAM look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M739LOOKEX;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M739Bind_s {
    /* 0x0 */ u8 (*fn)(M739MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M739BIND;

static M739MOTENT *M739_MotDtor(M739MOTENT *x)
{
    return x;
}

/* Listener set node (std::set<M739FUNCTOR *>, 0x10 bytes). */
typedef struct M739FnNode_s {
    /* 0x0 */ struct M739FnNode_s *left;
    /* 0x4 */ struct M739FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M739FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M739FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M739EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M739EvNode_s {
    /* 0x0 */ struct M739EvNode_s *left;
    /* 0x4 */ struct M739EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M739EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M739EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M739EVMSG;

/* A queued event: due time follows the message. */
typedef struct M739QEnt_s {
    /* 0x0 */ M739EVMSG msg;
    /* 0xC */ f32 time;
} M739QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_2A8). */
typedef struct M739EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M739VECV queue; /* heap of M739QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M739EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M739Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M739CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M739FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M739EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

extern struct M739Model_s *fn_1_2EB60(struct M739Model_s *c, s32 id, s32 arg);
extern f32 fn_1_2FDF4(void *obj);
u8 fn_1_30124(M739MODELREC *thisP);
extern void fn_1_257F8(EVMAP *m, EVNODE *node);
extern void fn_1_2612C(void *self, u8 *a, u8 *b);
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

void * fn_1_29084(M784PQ *v, u8 *volatile cmp, M784PQ *src);
extern f32 lbl_1_rodata_7BC;
extern f32 lbl_1_rodata_800;
extern f32 lbl_1_rodata_8A0;
extern char lbl_1_data_1344[];
extern char lbl_1_data_136C[];
extern char lbl_1_data_1389[];
extern char *lbl_1_data_1034[];
extern void *lbl_1_bss_2A8;

extern char lbl_1_data_1430[];
extern f64 lbl_1_rodata_8A8;
extern f32 fn_1_459C(f32 x);

extern EVPAIR *fn_1_28268(EVPAIR *out, s32 key, FNSET *set);
typedef struct M737EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M737EVMSG;

typedef struct M737QEnt_s {
    /* 0x0 */ M737EVMSG msg;
    /* 0xC */ f32 time;
} M737QENT;

typedef struct M737PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M737QENT *data;
    /* 0xC */ u8 cmp;
} M737PQ;

void fn_1_28FF0(M737VEC *q, M737QENT *ent);
extern void fn_1_28F6C(M739VECV *q);
extern void *fn_1_282C0(void *set, s16 del);
extern void *fn_1_25FC0(void *p);
extern void *fn_1_25FCC(void *p);
extern void fn_1_2734C(FNSET *s, FNNODE **it);
extern void fn_1_2680C(FNSET *s, u8 *a, u8 *b);
extern FNSET *fn_1_26708(FNSET *dst, FNSET *src);
extern void fn_1_2616C(FNSET *s, FNNODE *n);
extern void fn_1_25740(void *itp);
extern EVNODE **fn_1_25634(EVNODE **out, EVMAP *m, s32 *key);
extern FNNODE **fn_1_2684C(FNNODE **out, FNSET *s, M739FUNCTOR **key);
extern EVINS *fn_1_25FD8(EVINS *out, EVMAP *m, EVPAIR *pair);
extern EVNODE *fn_1_26934(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_26A74(FNSET *s, FNNODE *parent, u8 left, u8 upd, M739FUNCTOR **key);
extern FNNODE *fn_1_26BC0(FNSET *dst, FNNODE *src);
extern void fn_1_2848C(void *alloc, void *dst, void *src);
extern FNINS *fn_1_265CC(FNINS *out, FNSET *s, M739FUNCTOR **key);
extern s32 fn_1_24B0C(M739FUNCTOR *f, void *arg);
extern void fn_1_24944(M739EVHUB *hub, M739EVMSG *msg);
extern u8 fn_1_25598(FNSET *s, M739FUNCTOR **key);

static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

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

static u8 FnLessR(u8 *self, M739FUNCTOR **a, M739FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

#define IT ((FNNODE **)itp)
#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))

#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_25634(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M739CALLER f; \
            M739CALLER g; \
            M739CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_24B0C; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_25740(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1430, (mp)->key); \
        } \
    }

/* forward declarations for the slice */
extern void fn_1_1E6C0(M739CAMMOTION *thisP);
/* dup: extern s32 fn_1_1E714(M739CAMMOTION *this); */
extern f32 fn_1_1E748(M739CAMMOTION *thisP);
extern void fn_1_1E7C0(M739CAMMOTION *thisP);
extern M739CHAR *fn_1_1E830(M739CHAR *c, s32 id, s32 arg);
extern M739CHAR *fn_1_1E974(M739CHAR *c);
extern M739CHAR *fn_1_1E9CC(M739CHAR *c, s16 del);
extern void fn_1_1EAE0(M739CHAR *c, s16 del, s32 id);
extern void fn_1_1EB24(M739CHAR *c, u32 key);
/* dup: extern void fn_1_1EBB4(CHAR *c, u32 *keys, s32 n); */
/* dup: extern void fn_1_1EC6C(CHARMOD *c, u32 key, u32 attr); */
/* dup: extern void fn_1_1ED3C(M739MODEL *model, u32 anim, f32 a, f32 b, u32 flags); */
/* dup: extern void fn_1_1EE2C(M739MODEL *model, u32 key, u16 attr); */
extern f32 fn_1_1EEA4(M739CHAR *c);
extern void fn_1_1EFC4(M739CHAR *c, u32 key);
extern s16 fn_1_1F0BC(M739CHAR *c, u32 key);
extern void fn_1_1F250(M739MOTENT *it, M739MOTENT *last, M739KILLFN *f);
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;

typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;

typedef struct M784MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M784MOTENT;

void fn_1_1F2C8(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val);
extern M739VECV *fn_1_4F30(M739VECV *v, s16 del);
extern void fn_1_1F98C(M739VECV *v);
extern void *fn_1_23F48(void *p);
extern void fn_1_23FB0(M739CAM *dst, M739CAM *src);
typedef struct M737EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M737VEC queue; /* heap of M737QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M737EVHUB;

M737EVHUB * fn_1_24010(M737EVHUB *p);
extern void *fn_1_240C8(void *p, s16 del);
extern void *m777_fn_1_130B0(void **p, s16 del);
extern u8 *fn_1_2426C(u8 *p, s16 del);
extern void fn_1_24338(EVMAP *m, s32 key, M739FUNCTOR *f);
extern struct M739EvPair_s *fn_1_244E4(struct M739EvPair_s *p, s16 del);
extern EVPAIR *m777_fn_1_13440(EVPAIR *p, s16 del);
extern void fn_1_2460C(EVMAP *m, M739FUNCTOR *f);
/* dup: extern void *fn_1_2469C(void *self); */
/* dup: extern void *fn_1_24770(void *self, s16 del); */
extern void fn_1_24874(void);
extern void fn_1_24944(M739EVHUB *hub, M739EVMSG *msg);
extern s32 fn_1_24B0C(M739FUNCTOR *f, void *arg);
extern void fn_1_24B4C(M739EVMSG *msg, f32 delay);
extern void *fn_1_24DE4(void *p, s16 del);
extern void fn_1_24ED0(void *f, s32 key);
extern void fn_1_24F24(s32 a, s32 b, s32 *c, f32 delay);
/* dup: extern void fn_1_251E8(s32 a, s32 b, f32 delay); */
extern EVMAP *m777_fn_1_14368(EVMAP *m, s16 del);
extern FNSET *m777_fn_1_143E4(FNSET *s, s16 del);
extern u8 fn_1_25598(FNSET *s, M739FUNCTOR **key);
extern EVNODE **fn_1_25634(EVNODE **out, EVMAP *m, s32 *key);
extern void fn_1_25740(void *itp);

/*11D94*/
static void M739_ModelInit(M739MODEL *m)
{
    m->id = -1;
}

/*12DAC*/

/*12F90*/

/*13D98*/

/*14368*/

/*144FC*/

/* ===== Slice 0x16FD0-0x19E7C: event hub containers (same code as m782DLL 0x14688-0x17534, shifted by 0x2948 / 0x29A0) ===== */

extern u8 lbl_1_data_1488;
extern u8 lbl_1_data_1489;
extern u8 lbl_1_data_148A;
extern u8 lbl_1_data_148B;
extern char lbl_1_data_14A1[];
extern char lbl_1_data_148C[];
extern char lbl_1_data_14BB[];
extern void fn_1_23C40(M739VECV *v);
extern void fn_1_27488(FNNODE *z, FNNODE *root);
extern void *fn_1_2859C(void *alloc, u32 n, void *hint);
extern void fn_1_28568(void *alloc, s32 *dst, s32 *src);
extern EVPAIR *fn_1_284E0(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_2852C(FNSET *dst, FNSET *src);
extern void fn_1_29630(char *msg);

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_2616C(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_2616C(s, (c)->right); \
    } \
    fn_1_28434(fn_1_25FC8(s), &(c)->key); \
    fn_1_2840C(fn_1_25FC0(s), (c), 1);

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
    fn_1_25FC8(s); \
    (void)(b); \
    fn_1_25FC0(s); \
    fn_1_1BACC(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_283FC(s); \
    (void)(a); \
    fn_1_283F8(&s->root); \
    fn_1_1BACC(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_257F8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_257F8(m, (c)->right); \
    } \
    fn_1_28460(fn_1_25FD4(m), &(c)->pair); \
    fn_1_28438(fn_1_25FCC(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_25FD4(m); \
    fn_1_244E4(&(b)->pair, -1); \
    fn_1_25FCC(m); \
    fn_1_1BACC(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_28408(m); \
    if (&(a)->pair != 0) { \
        fn_1_282C0(&(a)->pair.set, -1); \
    } \
    fn_1_28404(&m->root); \
    fn_1_1BACC(a);

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_2859C(fn_1_25FC0(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_26BC0(dst, (s)->left); \
        fn_1_27338(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_26BC0(dst, (s)->right); \
        fn_1_27338(&c->right->parent, (u32)c); \
    } \
    fn_1_28568(fn_1_25FC8(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_272DC((u32 *)c, fn_1_27308((u32 *)s)); \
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
        FNNODE *tmp = __nw__FUl(0x10); \
        if (tmp == 0) { \
            fn_1_29630(lbl_1_data_14A1); \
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
        M739FUNCTOR **kp = &p->key; \
        fn_1_25FC8(dst); \
        kp = fn_1_29628(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_27308((u32 *)s); \
        fn_1_272B0(&p->parent, red != 0); \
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

static M739QENT *M739_QEntDtor(M739QENT *x)
{
    return x;
}

#define M739_QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* ===== Slice 0x13D98-0x1A630: delayed event queue (priority_queue of M739QENT) ===== */

#define QENT_COPY(d, s) M739_QENT_COPY(d, s)

/* Delayed event queue: vector<M739QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M739PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M739QENT *data;
    /* 0xC */ u8 cmp;
} M739PQ;

extern char lbl_1_data_14D6[];
extern void fn_1_2953C(M739QENT *first, s32 len, s32 hole, M739QENT *val, u8 *cmp);
extern void fn_1_28868(M739VECV *q, M739QENT *pos, u32 n, M739QENT *val);
extern void fn_1_29168(M739QENT *first, M739QENT *last, u8 *cmp);
extern void fn_1_29290(M739QENT *first, M739QENT *last, u8 *cmp);
extern void fn_1_293B4(M739QENT *first, M739QENT *last, u8 *cmp);

/* greater<>: the entry due earlier is the top. */

static u8 QEntGt(M739QENT *a, M739QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;

/* ===== Slice 0x13D98-0x1A630: scene object registry (key -> object list, pre/post callbacks) ===== */

/* Generic std::map<s32, void *> used by the scene object registry (three instances). */
typedef struct M739RPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} RPAIR;

/* Node 0x14: left, right, parent|red, pair. */
typedef struct M739RNode_s {
    /* 0x0 */ struct M739RNode_s *left;
    /* 0x4 */ struct M739RNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ RPAIR pair;
} RNODE;

typedef struct M739RMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ RNODE *root; /* also end() */
    /* 0x8 */ u8 cmp;
    /* 0xC */ RNODE *begin;
} RMAP;

typedef struct M739RIns_s {
    RNODE *it;
    u8 ok;
} RINS;

typedef struct M739SObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M739SOBJVTBL;

/* Scene object: list node, vtbl, registration key (ctor fn_1_2966C, dtor fn_1_29748). */
typedef struct M739SObj_s {
    /* 0x00 */ M739NODE link;
    /* 0x08 */ M739SOBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M739SOBJ;

/* Scene object registry (0x30 bytes, singleton bss_7C): key -> list of objects, plus two
 * key -> callback maps (run before / after the object list of a message). */
typedef struct M739SReg_s {
    /* 0x00 */ RMAP objs;
    /* 0x10 */ RMAP pre;
    /* 0x20 */ RMAP post;
} M739SREG;

extern M739SOBJVTBL lbl_1_data_14F8;
extern M739BOUND lbl_1_data_1508;
extern u8 lbl_1_data_1514;
extern u8 lbl_1_data_1515;
extern u8 lbl_1_data_1516;
extern u8 lbl_1_data_1517;
extern char lbl_1_data_1535[];
extern char lbl_1_data_154F[];

extern void fn_1_2C80C(M739NODE *n);
/* dup: extern void *fn_1_2C818(void *n, s16 del); */
extern void fn_1_2C8D0(M739NODE *n, M739NODE *pos);
extern void fn_1_2BA50(M739NODE *head, void (*f)(void *));
extern void fn_1_2B8B8(RMAP *m, RNODE **it);
void fn_1_45C8(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
extern void m777_fn_1_198C8(RMAP *m, RNODE *n);
extern void m777_fn_1_19EC8(RMAP *m, RNODE *n);
extern void fn_1_2AFA8(RMAP *m, u8 *a, u8 *b);
extern void fn_1_2B5A8(RMAP *m, u8 *a, u8 *b);
extern RNODE **fn_1_2A564(RNODE **out, RMAP *m, s32 *key);
extern RNODE **fn_1_2A8DC(RNODE **out, RMAP *m, s32 *key);
extern RPAIR *fn_1_2A670(RMAP *m, s32 *key);
extern u8 fn_1_2A798(RMAP *m, s32 *key);
extern RINS *fn_1_2AE54(RINS *out, RMAP *m, RPAIR *pair);
extern RINS *fn_1_2B454(RINS *out, RMAP *m, RPAIR *pair);
extern RNODE *fn_1_2B5E8(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
extern RNODE *fn_1_2B750(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
extern void *m777_fn_1_19D28(RMAP *m);
extern void *m777_fn_1_19D30(void *a);
extern void *m777_fn_1_1A328(RMAP *m);
extern void *m777_fn_1_1A330(void *a);
extern void m777_fn_1_1AA78(void *a);
extern void m777_fn_1_1AA7C(void *a);
extern void m777_fn_1_1AA80(void *a);
extern void m777_fn_1_1AA84(void *a);
extern void m777_fn_1_1AA88(void *alloc, void *p, s32 n);
extern void m777_fn_1_1AAB4(void *alloc, void *p, s32 n);
extern void m777_fn_1_1AAB0(void *alloc, void *p);
extern void m777_fn_1_1AADC(void *alloc, void *p);
extern void fn_1_29BD8(void *obj);
extern s32 fn_1_2A1C4(s32 key);
extern void fn_1_29AF0(M739SREG *reg, M739SOBJ *obj);
extern void fn_1_25740(void *itp);

/* Key comparators (std::less<int>). */

static u8 MapLess(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 RLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static RNODE **RRoot(RMAP *m)
{
    return &m->root;
}

/* list::empty() on the circular list. */

static u8 LEmpty(M739NODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* Map dtor, second instance (objects map): same code, other subtree erase. */

/* Child deleters of the tree erase. */
#define RA_ERASE3(c) \
    if ((c)->left != 0) { \
        m777_fn_1_198C8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        m777_fn_1_198C8(m, (c)->right); \
    } \
    m777_fn_1_19D30(m); \
    m777_fn_1_1AAB0(m, &(c)->pair); \
    m777_fn_1_1AA88(m777_fn_1_19D28(m), (c), 1);

#define RA_ERASE2(b) \
    if ((b)->left != 0) { \
        RNODE *c = (b)->left; \
        RA_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        RNODE *c = (b)->right; \
        RA_ERASE3(c) \
    } \
    m777_fn_1_19D30(m); \
    m777_fn_1_19D28(m); \
    fn_1_1BACC(b);

#define RA_ERASE1(a) \
    if ((a)->left != 0) { \
        RNODE *b = (a)->left; \
        RA_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        RNODE *b = (a)->right; \
        RA_ERASE2(b) \
    } \
    m777_fn_1_1AA7C(m); \
    m777_fn_1_1AA78(&m->root); \
    fn_1_1BACC(a);

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */

void m777_fn_1_198C8(RMAP *m, RNODE *n)
{
    if (n->left != 0) {
        RNODE *a = n->left;
        RA_ERASE1(a)
    }
    if (n->right != 0) {
        RNODE *a = n->right;
        RA_ERASE1(a)
    }
    fn_1_1BACC(n);
}

/* Child deleters of the tree erase. */
#define RB_ERASE3(c) \
    if ((c)->left != 0) { \
        m777_fn_1_19EC8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        m777_fn_1_19EC8(m, (c)->right); \
    } \
    m777_fn_1_1A330(m); \
    m777_fn_1_1AADC(m, &(c)->pair); \
    m777_fn_1_1AAB4(m777_fn_1_1A328(m), (c), 1);

#define RB_ERASE2(b) \
    if ((b)->left != 0) { \
        RNODE *c = (b)->left; \
        RB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        RNODE *c = (b)->right; \
        RB_ERASE3(c) \
    } \
    m777_fn_1_1A330(m); \
    m777_fn_1_1A328(m); \
    fn_1_1BACC(b);

#define RB_ERASE1(a) \
    if ((a)->left != 0) { \
        RNODE *b = (a)->left; \
        RB_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        RNODE *b = (a)->right; \
        RB_ERASE2(b) \
    } \
    m777_fn_1_1AA84(m); \
    m777_fn_1_1AA80(&m->root); \
    fn_1_1BACC(a);

/* Frees a subtree (post order). The caller checks for null. */

void m777_fn_1_19EC8(RMAP *m, RNODE *n)
{
    if (n->left != 0) {
        RNODE *a = n->left;
        RB_ERASE1(a)
    }
    if (n->right != 0) {
        RNODE *a = n->right;
        RB_ERASE1(a)
    }
    fn_1_1BACC(n);
}

void *m777_fn_1_19D28(RMAP *m)
{
    return &m->root;
}

void *m777_fn_1_1A328(RMAP *m)
{
    return &m->root;
}

/* ===== Slice 0x13D98-0x1E730 ===== */

typedef u8 (*M739LCMP)(void *a, void *b);
extern M739NODE *fn_1_2CA40(M739LCMP cmp, M739NODE *list);
extern M739NODE *fn_1_2D0E8(M739NODE *list);
extern M739NODE *fn_1_2D13C(M739LCMP cmp, M739NODE *a, M739NODE *b);

/* ---- Game shell helpers (same as m784 GameShell_*) ---- */

extern OMOBJMAN *MgActorObjectSetup(void);
extern s32 m777_lbl_1_bss_188;
extern s32 m777_lbl_1_bss_190;

/* ---- vector<u8> (texture buffer): reserve / insert ---- */
extern char m777_lbl_1_data_12C0[];
extern char m777_lbl_1_data_12DD[];
extern char m777_lbl_1_data_12F7[];
extern u8 m777_lbl_1_bss_198;
extern u8 m777_lbl_1_bss_199;
extern u8 m777_lbl_1_bss_19A;
extern u8 m777_lbl_1_bss_19B;

/* Byte iterator object (8 bytes, only the pointer is set). */
typedef struct M739It_s {
    u8 *p;
    s32 unk;
} M739IT;

/* ---- texture buffer loader ---- */

/* ---- CModel constructors (flags from m777_fn_1_1E730 / m777_fn_1_1E744 applied to every new model) ---- */
extern u8 lbl_1_bss_2D8;
extern u8 lbl_1_bss_2D9;

/* Pos / rot / scale from a transform block (vectors at +0x18, +0x24, +0x30). */
typedef struct M739Xform_s {
    /* 0x00 */ u8 pad[0x18];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec scale;
} M739XFORM;

/* ---- CModel wrapper bodies, part 2 (ported from m782DLL, offset 0x108) ---- */
extern void fn_1_2F6FC(M739MODEL *m, M739VEC *out, M739VEC *names);

/* ---- Hook model (a CModel whose draw hook calls back into the owner) and texture object init ---- */
extern void fn_1_2F360(M739MODEL *m, void *hookData);
extern M739MODEL *fn_1_2EA58(M739MODEL *m, void *data);
extern void m777_fn_1_1ABA8(HU3D_MODEL *model, void *mtx);
extern u8 m777_lbl_1_data_1240[];

struct M739HookObj_s;

typedef struct M739HookVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*draw)(struct M739HookObj_s *obj, void *mtx);
} M739HOOKVT;

/* CModel with a vtable at +4. */
typedef struct M739HookObj_s {
    /* 0x0 */ s16 id;
    /* 0x4 */ M739HOOKVT *vt;
} M739HOOKOBJ;

/* ===== Slice 0x1E758-0x2161C: joint motion cache on a model, vector helpers, MT19937, pad/rumble helpers ===== */

extern f32 lbl_1_rodata_B40;
extern char lbl_1_data_1630[];
extern char lbl_1_data_164D[];
extern s16 fn_1_30C74(M739MODEL2 *c, u32 key);
void fn_1_30DF0(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val);
extern void fn_1_314B4(M739VECV *v);
extern M739VECV *fn_1_31428(M739VECV *v, s16 del);

#pragma dont_inline off
static M739MOTENT *M739_MotDtor2(M739MOTENT *x)
{
    return x;
}

/* Mersenne twister state: 624 words and the index. */
typedef struct M739MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M739MT;

extern u32 lbl_1_rodata_B80[2];

/* genrand_int32. */

/* ===== Pad-bound char object (GwPlayerConf slot at +0, char motion wrapper at +4) ===== */

typedef struct M739CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M739CHAR ch;
} M739CHROBJ;

#pragma cplusplus on
struct M739ChrSlot {
    /* 0x0 */ s32 slot;
};

/* C++ view of M739CHROBJ: pad slot base, then the char motion wrapper as a second base at +4. */
struct M739CharCpp {
    /* 0x0 */ s16 model;
    /* 0x4 */ s32 id;
    /* 0x8 */ M739VECV motions;

    s16 GetModel() const { return model; }
    s16 ModelId() const { return (s16)GetModel(); }
    void ShiftSet(f32 start, f32 end) const
    {
        s16 id;
        s16 copy = model; // MATCH HACK

        id = copy;
        Hu3DMotionShiftStartEndSet(id, start, end);
    }
    /* Same call; the forwarding getter gives fn_1_8398 its two model id copies. */
    void ShiftRange(f32 start, f32 end) const { Hu3DMotionShiftStartEndSet(ModelId(), start, end); }
};

struct M739ChrObjCpp : M739ChrSlot, M739CharCpp {
};

/* Derived-to-base conversion (null stays null), done in the caller as the target does. */
#define M739ChrChar(o) ((M739CharCpp *)(M739ChrObjCpp *)(o))
#pragma cplusplus reset

/* std::vector<s16> layout. */
typedef struct M739S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M739S16VEC;

extern u16 lbl_1_data_16CA; /* s16 vector fill value (0) */
extern u32 lbl_1_rodata_BB8[4];
extern void fn_1_34684(M739S16VEC *v, u32 n, u16 *valp);
extern void fn_1_11AFC(M739S16VEC *v, u16 *pos, u32 n, u16 *val);

#define CHROBJ ((M739CHROBJ *)p)

void fn_1_33770(M739CHROBJ *o, s32 slot);

/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */
static s32 M739_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M739_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M739_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

#define PAD16(NAME, ARR)               \
    u16 NAME(void *p)                  \
    {                                  \
        s32 pad = M739_ChrPad(p);      \
        u16 v;                         \
                                       \
        if (pad < 0) {                 \
            v = 0;                     \
        } else {                       \
            v = ARR[pad];              \
        }                              \
                                       \
        return v;                      \
    }

#define PADF(NAME, ARR)                \
    f32 NAME(void *p)                  \
    {                                  \
        s32 pad = M739_ChrPad(p);      \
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
    u8 NAME(void *p)                   \
    {                                  \
        s32 pad = M739_ChrPad(p);      \
        u8 v;                          \
                                       \
        if (pad < 0) {                 \
            v = 0;                     \
        } else {                       \
            v = ARR[pad];              \
        }                              \
                                       \
        return v;                      \
    }

/* ===== Char object helpers and vector<s16> (r1p1) ===== */
extern char lbl_1_data_16CC[];
extern char lbl_1_data_4AD[];
extern char lbl_1_data_490[];

/* Sub stick direction of the char object's pad (COM -> 0). */

/* ====================================================================================== m739
 * game code (not shared with m777). */

/* MSL cdeque<T *>: circular buffer of pointers. */
typedef struct M739CDeque_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 start;
    /* 0xC */ void **data;
} M739CDEQUE; /* size 0x10 */

/* cdeque iterator: owner, logical index, element pointer. */
typedef struct M739CDequeIt_s {
    /* 0x0 */ M739CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
} M739CDEQUEIT;

/* MSL deque<T *>: a cdeque of blocks of blockSize pointers. */
typedef struct M739Deque_s {
    /* 0x00 */ u32 blockSize;
    /* 0x04 */ M739CDEQUE map;
    /* 0x14 */ u32 start; /* element offset of the first element in map[0] */
    /* 0x18 */ u32 size;
} M739DEQUE; /* size 0x1C */

/* deque iterator: map position, element pointer, end of its block, element index. */
typedef struct M739DequeIt_s {
    /* 0x00 */ M739CDEQUEIT node;
    /* 0x0C */ void **cur;
    /* 0x10 */ void **last;
    /* 0x14 */ u32 idx;
} M739DEQUEIT; /* size 0x18 */

/* cdeque iterator as passed by value to assign() (one padding word). */
typedef struct M739CDequeIt4_s {
    /* 0x0 */ M739CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
    /* 0xC */ u32 pad;
} M739CDEQUEIT4;

/* begin() / end() of a cdeque. */
static void CDequeBegin(M739CDEQUEIT *it, M739CDEQUE *d)
{
    it->dq = d;
    it->idx = 0;
    it->ptr = d->data + d->start;
}

static void CDequeEnd(M739CDEQUEIT *it, M739CDEQUE *d)
{
    u32 j = d->start + d->size;

    it->dq = d;
    it->idx = d->size;
    if (j < d->cap) {
        it->ptr = d->data + j;
    } else {
        it->ptr = d->data + (j - d->cap);
    }
}

static void CDequeInc(M739CDEQUEIT *it)
{
    it->idx++;
    if (++it->ptr == it->dq->data + it->dq->cap) {
        it->ptr = it->dq->data;
    }
}

static M739CDEQUEIT CDequeBeginV(M739CDEQUE *d)
{
    M739CDEQUEIT it;

    CDequeBegin(&it, d);
    return it;
}

static M739CDEQUEIT CDequeEndV(M739CDEQUE *d)
{
    M739CDEQUEIT it;

    CDequeEnd(&it, d);
    return it;
}

static void CDequeDec(M739CDEQUEIT *it)
{
    it->idx--;
    if (it->ptr == it->dq->data) {
        it->ptr = it->dq->data + it->dq->cap;
    }
    it->ptr--;
}

/* Element i of a deque (block lookup through the map). */
#define DEQUE_AT(d, i) ((void **)*fn_1_1F5C(&(d)->map, ((d)->start + (i)) / (d)->blockSize) + ((d)->start + (i)) % (d)->blockSize)

void **fn_1_1F5C(M739CDEQUE *d, u32 i);

/* deque::back(): address of the last element. */
#pragma cplusplus on
static inline void **&DequeBlock(M739DEQUE *d, u32 j)
{
    return *(void ***)fn_1_1F5C(&d->map, j);
}

static inline void *&DequeAt(M739DEQUE *d, u32 i)
{
    return DequeBlock(d, i / d->blockSize)[i % d->blockSize];
}

static inline void *&DequeBack(M739DEQUE *d)
{
    return DequeAt(d, d->start + d->size - 1);
}
#pragma cplusplus reset

extern char lbl_1_data_0[]; /* "tracknull%02d" */
extern char lbl_1_data_E[]; /* "tracknull01" */
extern char lbl_1_data_1A[]; /* "tracknull07" */

extern const u32 lbl_1_rodata_148; /* deque block size (128) */
extern M739VEC lbl_1_bss_110[2];
extern const u32 lbl_1_data_DC; /* 1: minimum cdeque capacity */
extern const u32 lbl_1_data_E0; /* 1: minimum cdeque capacity (insert) */

/* ---- Phase listeners (list head bss_2BC): every object gets the game phase (0 intro, 1 ready, 2 play,
 * 3 finish, 4 result) through vtable +0xC and its per-frame update through +0x10. ---- */
struct M739Listener_s;

typedef struct M739ListenerVt_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M739Listener_s *(*dtor)(struct M739Listener_s *obj, s16 del);
    /* 0x0C */ void (*phase)(struct M739Listener_s *obj, s32 phase);
    /* 0x10 */ void (*update)(struct M739Listener_s *obj);
} M739LISTENERVT;

typedef struct M739Listener_s {
    /* 0x00 */ M739NODE link;
    /* 0x08 */ M739LISTENERVT *vtbl;
    /* 0x0C */ u32 seen; /* bit per phase already delivered */
} M739LISTENER;

extern M739NODE lbl_1_bss_2BC; /* listener list head */
extern s32 lbl_1_bss_2C4; /* current phase */
extern u8 lbl_1_bss_2B0[]; /* destructor chain record */

/* One flying bird of a flock. */
typedef struct M739Bird_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Quaternion rot;
} M739BIRD; /* size 0x28 */

typedef struct M739ModelVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M739MODEL *data;
} M739MODELVEC;

typedef struct M739BirdVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M739BIRD *data;
} M739BIRDVEC;

/* ---- Bird flock scene object (0x38, vtable data_580, key 9): birds circling over a spot; built by fn_1_1563C.
 * The world has four (two big flocks behind the teams, two small ones). ---- */
typedef struct M739Flock_s {
    /* 0x00 */ M739SOBJ base;
    /* 0x10 */ Vec center;
    /* 0x1C */ f32 radius;
    /* 0x20 */ M739MODELVEC models; /* dtor fn_1_169D0 */
    /* 0x2C */ M739BIRDVEC birds; /* dtor fn_1_16A5C */
} M739FLOCK; /* size 0x38 */

typedef M739FLOCK M739TRACK;

/* 2D point on the ground plane (x, z). */
typedef struct M739P2_s {
    f32 x;
    f32 z;
} M739P2;


extern u8 lbl_1_data_580[]; /* flock vtable */
extern u8 lbl_1_data_590[]; /* keeper vtable */
extern u32 lbl_1_rodata_4F0[4]; /* keeper motions 0x750005..8 */
extern Vec lbl_1_rodata_504;
extern f32 lbl_1_rodata_500;
extern f32 lbl_1_rodata_3E4;
extern M739BIRD lbl_1_bss_258;
extern f32 lbl_1_bss_250; /* bird height range */
extern f32 lbl_1_bss_254;
s32 fn_1_1449C(f32 *t, Vec *a0, Vec *a1, f32 ra, Vec *b0, Vec *b1, f32 rb);
void fn_1_14790(M739P2 *quad, f32 y, GXColor *color);
u8 fn_1_148A8(M739P2 *a, M739P2 *b);
u8 fn_1_14ABC(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *p);
u8 fn_1_14CCC(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *d);
u8 fn_1_14D74(M739P2 *a, M739P2 *b, M739P2 *p);
s32 fn_1_14E6C(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *d, M739P2 *out);
void fn_1_14FB8(M739P2 *a, M739P2 *b, f32 *A, f32 *B, f32 *C);
M739FLOCK *fn_1_1563C(M739FLOCK *f, s32 n, f32 x, f32 z, f32 radius);
M739FLOCK *fn_1_15C2C(M739FLOCK *f, s16 del);
f32 fn_1_15CD8(Vec *in, Vec *out, f32 max);
void fn_1_15DBC(M739FLOCK *f);
void fn_1_16718(M739MODELVEC *v, u32 n, M739MODEL *value);
void fn_1_16858(M739BIRDVEC *v, u32 n, M739BIRD *value);

/* ---- Camera scene object (0x68, vtable data_480, key 0x8000, singleton bss_1D0) ---- */
typedef struct M739CamObj_s {
    /* 0x00 */ M739SOBJ base;
    /* 0x10 */ Vec offset;
    /* 0x1C */ M739CAM work;
    /* 0x40 */ M739CAMB out;
} M739CAMOBJ; /* size 0x68 */

extern M739POSE lbl_1_data_458; /* default camera pose */
extern Vec lbl_1_data_474;
extern u8 lbl_1_data_480[]; /* camera object vtable */
struct M739Panel_s **fn_1_E9C0(struct M739Panel_s **h, s16 del);

/* ---- World (0x1C8, game +0x39C): registry, camera, track model and four tracks ---- */
typedef struct M739World_s {
    /* 0x000 */ M739SREG reg;
    /* 0x030 */ M739CAMOBJ cam;
    /* 0x098 */ M739CAMMOTION camMotion;
    /* 0x0B4 */ M739MODEL stage;
    /* 0x0B6 */ M739MODEL trackA; /* 0x750001, team 0 track ("tracknull01..06") */
    /* 0x0B8 */ M739MODEL trackB; /* 0x750002, team 1 track ("tracknull07..12") */
    /* 0x0BA */ M739MODEL deco[3];
    /* 0x0C0 */ M739TRACK lanes[4];
    /* 0x1A0 */ M739TWEEN animA; /* motion time of trackA */
    /* 0x1B4 */ M739TWEEN animB; /* motion time of trackB */
} M739WORLD; /* size 0x1C8 */

/* ---- Game object (0x3A8): shell, script thread, phase listener, world, timer ---- */
typedef struct M739GameObj_s {
    /* 0x000 */ M739GAME base;
    /* 0x030 */ M739THREAD2 thread;
    /* 0x368 */ void *listener; /* phase listener sub-object (vtable data_28 + 0x28) */
    /* 0x36C */ M739TWEEN tween36C;
    /* 0x380 */ M739TWEEN tween380;
    /* 0x394 */ u8 unk394[8];
    /* 0x39C */ M739WORLD *world;
    /* 0x3A0 */ M739CTIMER timer;
    /* 0x3A4 */ u8 unk3A4[4];
} M739GAMEOBJ; /* size 0x3A8 */

/* Per-team track node object (0x54) built from "tracknull%02d" (__ct__13M739TrackNodeFsPc). */
typedef struct M739TrackNode_s M739TRACKNODE;

/* Reference counted string (rep shared between copies). */
typedef struct M739StrRep_s {
    /* 0x0 */ u32 len;
    /* 0x4 */ u32 cap;
    /* 0x8 */ u32 refs;
    /* 0xC */ char *data;
} M739STRREP;

typedef struct M739String_s {
    /* 0x0 */ M739STRREP *rep;
} M739STRING;

/* map<Mtx *, Mtx *>: attached matrix -> its matrix relative to the hook. */
typedef struct M739AttPair_s {
    /* 0x0 */ MtxPtr key;
    /* 0x4 */ MtxPtr val;
} M739ATTPAIR;

typedef struct M739AttNode_s {
    /* 0x0 */ struct M739AttNode_s *left;
    /* 0x4 */ struct M739AttNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M739ATTPAIR pair;
} M739ATTNODE;

typedef struct M739AttMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ M739ATTNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ M739ATTNODE *begin;
} M739ATTMAP;

typedef struct M739AttIns_s {
    M739ATTNODE *it;
    u8 ok;
} M739ATTINS;

/* Hook: follows a named object of a model and carries attached matrices with it. */
struct M739TrackNode_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ Vec pos;
    /* 0x40 */ M739STRING name;
    /* 0x44 */ M739ATTMAP attached;
}; /* size 0x54 */

extern u8 lbl_1_data_1668;
extern u8 lbl_1_data_1669;
extern char lbl_1_data_168C;
M739STRING *fn_1_32384(M739STRING *s, s16 del);
M739STRING *fn_1_32460(M739STRING *s, char *str, void *alloc);
void fn_1_32508(M739STRING *s, char *first, char *last, void *alloc, u8 *a);
M739ATTNODE **fn_1_319E4(M739ATTNODE **out, M739ATTMAP *m, MtxPtr *key);
M739ATTINS *fn_1_32090(M739ATTINS *out, M739ATTMAP *m, M739ATTPAIR *pair);
void fn_1_31894(M739TRACKNODE *n);
void fn_1_316F0(M739TRACKNODE *n, MtxPtr target);
void fn_1_3177C(M739TRACKNODE *n, MtxPtr target);

extern void *lbl_1_data_28[]; /* game vtable (+0x18 thread, +0x28 listener) */
extern s32 lbl_1_bss_0; /* 2 s in frames */
extern s32 lbl_1_bss_4; /* 3.5 s in frames */
extern s32 lbl_1_bss_8; /* 3.5 s in frames */
extern s32 lbl_1_bss_18; /* 120 */
extern s32 lbl_1_bss_1C; /* 210 */
extern s32 lbl_1_bss_20; /* 210 */
extern struct M739Shadow_s *lbl_1_bss_24; /* the shadow */
extern struct M739Racer_s *lbl_1_bss_28[4]; /* player objects (0x128 each) */
extern struct M739Goal_s *lbl_1_bss_38[2]; /* per-team goal objects (0x80 each) */
extern s32 lbl_1_bss_40[4]; /* player slots, team 0 = [0..1], team 1 = [2..3] */
extern f32 lbl_1_bss_50; /* seconds since start (frame counter / 60) */
extern u8 lbl_1_bss_54[]; /* destructor chain records */
extern M739DEQUE lbl_1_bss_60; /* team 0 track nodes */
extern u8 lbl_1_bss_7C[];
extern M739DEQUE lbl_1_bss_88; /* team 1 track nodes */
extern u8 lbl_1_bss_A4[];
extern M739VEC lbl_1_bss_B0; /* every track node */
extern u8 lbl_1_bss_BC[];
extern M739SVEC lbl_1_bss_C8; /* vector<Vec> */
extern u8 lbl_1_bss_D4[];
extern M739SVEC lbl_1_bss_E0; /* vector<Vec> */
extern u8 lbl_1_bss_EC[];
extern M739SVEC lbl_1_bss_F8; /* vector<Vec> */
extern u8 lbl_1_bss_104[];
extern f32 *lbl_1_bss_128[2]; /* team 0 lane points (left, mirrored) */
extern f32 *lbl_1_bss_130[2]; /* team 1 lane points */
extern u8 lbl_1_bss_140; /* playing */
extern s32 lbl_1_bss_144; /* frame counter */
extern f32 lbl_1_bss_148[2][4][2];
extern f32 lbl_1_bss_188[2][4][2];
extern u8 lbl_1_bss_1C8; /* "hurry" sound played */
extern const f32 lbl_1_rodata_40[4][2];
extern const f32 lbl_1_rodata_60[4][2];
extern const f32 lbl_1_rodata_C8[4][2];

struct M739Shadow_s;
extern struct M739Shadow_s *fn_1_35700(struct M739Shadow_s *s, u16 camBit, Vec *dir, f32 fovDeg);
extern void fn_1_35AC0(struct M739Shadow_s *s, u8 r, u8 g, u8 b, u8 a);
extern void fn_1_359D4(struct M739Shadow_s *s, u8 lowRes);
extern M739THREAD2 *fn_1_38140(M739THREAD2 *thread, u32 stackSize);
extern M739THREAD2 *fn_1_381BC(M739THREAD2 *thread, s16 del);
extern void *fn_1_38268(M739THREAD2 *thread, void *arg);
extern M739CTIMER *fn_1_387E8(M739CTIMER *t, s32 kind);
extern M739CTIMER *fn_1_38880(M739CTIMER *t, s16 del);
extern void fn_1_388D4(M739CTIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern M739CTIMER *fn_1_3898C(M739CTIMER *t, s32 xIdx, s32 yIdx);
extern void fn_1_38A7C(M739CTIMER *t, s32 offType);
extern void fn_1_38B30(M739CTIMER *t);
extern u8 fn_1_38BC8(M739CTIMER *t);

typedef struct M739Racer_s M739RACER;
typedef struct M739Goal_s M739GOAL;

/* Calls a pointer to member function (__ptmf_scall). */
static void M739Ptmf_Call(void *obj, M739PTMF *f)
{
    u8 *self = (u8 *)obj + f->delta;
    void (*fn)(void *);

    if (f->vtOff < 0) {
        fn = (void (*)(void *))f->fn;
    } else {
        fn = *(void (**)(void *))(*(u8 **)(self + (s32)f->fn) + f->vtOff);
    }
    fn(self);
}

/* Item handle: slot index (high half) and generation (low half); 0 = none. */
typedef struct M739ItemH_s {
    s32 id;
} M739ITEMH;

#define ITEMH_IDX(h) ((u32)(h).id >> 16)
#define ITEMH_GEN(h) ((h).id & 0xFFFF)

/* Item states. */
enum {
    ITEM_BURIED = 0,
    ITEM_SHOWN = 1,
    ITEM_PULLED = 2,
    ITEM_FLYING = 3,
    ITEM_GONE = 4
};

/* Field item (pulled out of the ground, carried, thrown to the team's track). */
typedef struct M739Item_s {
    /* 0x00 */ struct M739Item_s *next; /* item list bss_1CC */
    /* 0x04 */ s32 kind;
    /* 0x08 */ M739ITEMH handle;
    /* 0x0C */ M739MODEL model;
    /* 0x0E */ M739MODEL mark;
    /* 0x10 */ void *holder;
    /* 0x14 */ M739FOCUS focus; /* camera focus point; focus.pos is the item position */
    /* 0x30 */ Vec vel;
    /* 0x3C */ Vec home;
    /* 0x48 */ Mtx mtx;
    /* 0x78 */ Quaternion rot;
    /* 0x88 */ f32 scaleXZ; /* follows the fade */
    /* 0x8C */ f32 scaleY; /* squashed near holes */
    /* 0x90 */ M739TWEEN scale;
    /* 0xA4 */ M739TWEEN alpha; /* fade (also scales the model) */
    /* 0xB8 */ s32 state;
    /* 0xBC */ u8 unkBC[0xC];
    /* 0xC8 */ u8 golden : 1;
    /* 0xC8 */ u8 flag6 : 1;
    /* 0xC8 */ u8 done : 1;
} M739ITEM; /* size 0xCC */

/* Generational handle table: object pointers, slot generations and a deque of free slots. */
typedef struct M739HTable_s {
    /* 0x00 */ M739VEC objs;
    /* 0x0C */ s32 gensCap;
    /* 0x10 */ u32 gensCount;
    /* 0x14 */ u16 *gens;
    /* 0x18 */ M739DEQUE freeSlots;
} M739HTABLE; /* size 0x34 */

extern M739HTABLE lbl_1_bss_214;
extern u8 lbl_1_bss_208[]; /* static destructor registration of bss_214 */
extern const u32 lbl_1_rodata_4B0; /* deque<u16> block size (256) */

/* deque<u16> iterator. */
typedef struct M739DequeIt16_s {
    /* 0x00 */ M739CDEQUEIT node;
    /* 0x0C */ u16 *cur;
    /* 0x10 */ u16 *last;
    /* 0x14 */ u32 idx;
} M739DEQUEIT16;

u16 fn_1_12868(M739ITEMH *h, u32 idx);
void fn_1_128F8(M739DEQUE *d);
void fn_1_12AEC(M739DEQUE *d, u16 *value);
u8 fn_1_12DE4(M739DEQUE *d, u32 first, M739CDEQUE *old, s32 *added, u32 last);
void fn_1_12350(M739CDEQUE *d, M739CDEQUEIT4 *first, M739CDEQUEIT4 *last);
void fn_1_12830(M739CDEQUE *d, u32 n, void *value);
M739HTABLE *fn_1_1221C(M739HTABLE *t, s16 del);
M739DEQUE *fn_1_13CBC(M739DEQUE *d);
M739DEQUE *fn_1_136F8(M739DEQUE *d, M739DEQUE *src);
void fn_1_13448(M739DEQUE *d);
void fn_1_13A28(M739DEQUE *d);
M739DEQUEIT16 *fn_1_13EC0(M739DEQUEIT16 *it, M739DEQUE *d, u32 i);
M739DEQUEIT16 *fn_1_14018(M739DEQUEIT16 *it, M739DEQUE *d, u32 i);
void fn_1_14170(M739DEQUE *d, M739DEQUEIT16 *first, M739DEQUEIT16 *last);
extern M739ITEM *lbl_1_bss_1CC;
extern Vec lbl_1_rodata_3D0;
extern Vec lbl_1_rodata_420; /* spin axis (1, 1, 0) */
extern Vec lbl_1_rodata_448;
extern Vec lbl_1_rodata_454;
extern f32 lbl_1_bss_248; /* gravity per frame */
void fn_1_2E2CC(Vec *out, Quaternion *q, s32 axis);
void fn_1_2E500(Quaternion *out, Vec *from, Vec *to);
void fn_1_12050(M739HTABLE *t, M739ITEMH *h);
void fn_1_120C8(M739HTABLE *t, M739ITEMH *h, void *obj);
M739ITEM *fn_1_EFA4(M739ITEM *item, s32 kind, Vec *pos, u8 golden);
M739ITEM *fn_1_F464(M739ITEM *item, s16 del);
s32 fn_1_F374(s32 kind, u8 golden);
s32 fn_1_F3C4(s32 kind);
s32 fn_1_F414(s32 kind);
void fn_1_F540(M739ITEMH *out, s32 kind, Vec *pos, u8 golden);

M739ITEM *fn_1_EEA0(M739ITEMH h);
M739ITEM *fn_1_EEE4(M739ITEMH h);
void fn_1_F87C(M739ITEMH *out, Vec *pos, Vec *dir, f32 range, f32 cosLimit, s32 mask); /* C++ handle return */
void fn_1_F9F8(M739ITEM *item);
/* return a C++ handle object: the result is written through the hidden pointer */
void fn_1_FAC8(M739ITEMH *out, M739ITEMH h);
void fn_1_FBF0(M739ITEMH *out, M739ITEMH h);
void fn_1_FD28(M739ITEMH h);
void fn_1_FE08(M739ITEMH h, M739TRACKNODE *hook);
void fn_1_FFF4(M739ITEMH h, M739TRACKNODE *node);
void fn_1_10114(M739ITEM *item);
void fn_1_1025C(M739ITEM *item, Vec *pos);
s32 fn_1_E77C(s32 team, s32 kind);
void fn_1_E53C(s32 team, s32 kind);
s32 fn_1_C738(s32 frames);

/* Facing helper (0x2C): position, current / target direction and angle (degrees). */
typedef struct M739Heading_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ Vec targetDir;
    /* 0x24 */ f32 angle;
    /* 0x28 */ f32 targetAngle;
} M739HEADING;

M739HEADING *fn_1_D59C(M739HEADING *h);
void fn_1_D650(f32 deg, Vec *out);
void fn_1_D6E0(M739HEADING *h, f32 dt);
void fn_1_D7A0(M739HEADING *h, Vec *target, u8 snap);
void fn_1_D838(M739HEADING *h, f32 deg, u8 snap);
void fn_1_D8F4(M739HEADING *h, M739MODEL *m);

/* Racer state: name and update / enter / exit member functions (map value, 0x28). */
typedef struct M739RState_s {
    /* 0x00 */ char *name;
    /* 0x04 */ M739PTMF update;
    /* 0x10 */ M739PTMF enter;
    /* 0x1C */ M739PTMF exit;
} M739RSTATE;

typedef struct M739FsmPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ M739RSTATE val;
} M739FSMPAIR;

typedef struct M739FsmNode_s {
    /* 0x0 */ struct M739FsmNode_s *left;
    /* 0x4 */ struct M739FsmNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M739FSMPAIR pair;
} M739FSMNODE; /* size 0x38 */

typedef struct M739FsmMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ M739FSMNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ M739FSMNODE *begin;
} M739FSMMAP;

enum {
    RACER_IDLE,
    RACER_WALK,
    RACER_CAPTURE,
    RACER_RAKUTAN,
    RACER_IDLE2,
    RACER_CARRY,
    RACER_THROW,
    RACER_OSHIOKI,
    RACER_GOHOME,
    RACER_GOAL,
    RACER_PERFORM
};

/* Racer (one per player, 0x128). */
struct M739Racer_s {
    /* 0x000 */ M739SOBJ base;
    /* 0x010 */ M739CHROBJ *chr;
    /* 0x014 */ M739ITEMH held;
    /* 0x018 */ f32 stateTime;
    /* 0x01C */ Vec startPos;
    /* 0x028 */ Vec pos;
    /* 0x034 */ Vec prevPos;
    /* 0x040 */ M739FOCUS focus;
    /* 0x05C */ Vec vel;
    /* 0x068 */ M739HEADING head;
    /* 0x094 */ f32 stickX;
    /* 0x098 */ f32 stickY;
    /* 0x09C */ f32 stickMag;
    /* 0x0A0 */ u8 btnA;
    /* 0x0A1 */ u8 running;
    /* 0x0A4 */ f32 runTime;
    /* 0x0A8 */ u8 movable;
    /* 0x0AC */ s32 step;
    /* 0x0B0 */ M739FSMMAP states;
    /* 0x0C0 */ s32 state;
    /* 0x0C4 */ u32 resultMot;
    /* 0x0C8 */ M739TRACKNODE hook;
    /* 0x11C */ M739TRACKNODE *carried;
    /* 0x120 */ struct M739Cpu_s *com; /* COM driver state (owned) */
    /* 0x124 */ M739RACER *partner;
}; /* size 0x128 */
#define RACER_PARTNER(r) ((r)->partner)

extern u8 lbl_1_data_3F4[];
extern M739RACER *lbl_1_bss_1E0[2]; /* per team: racer holding the throw spot */
extern const Vec lbl_1_rodata_25C;
extern const Vec lbl_1_rodata_268;
extern const Vec lbl_1_rodata_280;
extern const Vec lbl_1_rodata_290;
extern const f32 lbl_1_rodata_29C[2];
extern const Vec lbl_1_rodata_2A4;
u8 fn_1_14A04(f32 *poly, f32 *pt);

u8 fn_1_37BF4(M739SPHERE *a, M739SPHERE *b, f32 wa, f32 wb);
extern char *lbl_1_data_3B0[15]; /* character names */
extern char lbl_1_data_3EC[]; /* "-----" */
void fn_1_AD88(void);
void fn_1_AFDC(void);
void fn_1_D408(M739RACER *r);

/* COM driver (0x30, owned by the racer): builds a virtual stick each frame. */
typedef struct M739Cpu_s {
    /* 0x00 */ M739RACER *racer;
    /* 0x04 */ M739ITEMH target;
    /* 0x08 */ Vec goal;
    /* 0x14 */ Vec stick;
    /* 0x20 */ s32 lastState;
    /* 0x24 */ s32 level; /* COM difficulty 0-3 */
    /* 0x28 */ s32 unk28;
    /* 0x2C */ f32 waitUntil;
} M739CPU;

extern const Vec lbl_1_rodata_2F8[2]; /* per team COM throw spot */
extern const Vec lbl_1_rodata_328;
extern const Vec lbl_1_rodata_334;
#pragma cplusplus on
extern "C" bool fn_1_CBCC(M739CPU *c, M739ITEMH h);
#pragma cplusplus reset
void fn_1_CAA4(M739CPU *c);
void fn_1_CC60(M739CPU *c);
void fn_1_CCE8(M739CPU *c);
void fn_1_CD98(M739CPU *c, f32 w);
void fn_1_D03C(M739CPU *c, f32 w);
void fn_1_D2A4(Vec *acc, M739SVEC *points, Vec *pos);
void fn_1_D4D4(M739RACER *r, Vec *stick);
f32 fn_1_2E168(f32 target, f32 cur, f32 maxStep);

/* Player name window (shadow.c unit). */
typedef struct M739Win_s M739WIN;

M739WIN *fn_1_37364(M739WIN *w, s32 width, s32 height, u8 *charNo, s32 n);
f32 fn_1_37544(M739WIN *w);
f32 fn_1_3754C(M739WIN *w);
f32 fn_1_37618(M739WIN *w);
void fn_1_376E0(M739WIN *w, f32 x, f32 y);
void fn_1_37A98(M739WIN *w, s32 team);
void fn_1_37AD8(M739WIN *w, f32 t);

/* Team panel (0x14): icon group, window group, name window, delivered count per item kind. */
typedef struct M739Panel_s {
    /* 0x00 */ s16 grp;
    /* 0x02 */ s16 grpWin;
    /* 0x04 */ M739WIN *win;
    /* 0x08 */ s32 count[3];
} M739PANEL;

extern u8 lbl_1_bss_1E8; /* panels active */
extern M739PANEL *lbl_1_bss_1F8[2];
extern s32 lbl_1_bss_200;
extern s8 lbl_1_bss_204;
s16 fn_1_D994(s32 kind);
extern M739RSTATE lbl_1_rodata_198;
extern u32 lbl_1_rodata_150[16];
extern char lbl_1_data_2CC[];
extern const Vec lbl_1_rodata_24C;
extern M739PTMF lbl_1_data_140, lbl_1_data_14C, lbl_1_data_158, lbl_1_data_164, lbl_1_data_170, lbl_1_data_17C;
extern M739PTMF lbl_1_data_188, lbl_1_data_194, lbl_1_data_1A0, lbl_1_data_1AC, lbl_1_data_1B8, lbl_1_data_1C4;
extern M739PTMF lbl_1_data_1D0, lbl_1_data_1DC, lbl_1_data_1E8, lbl_1_data_1F4, lbl_1_data_200, lbl_1_data_20C;
extern M739PTMF lbl_1_data_218, lbl_1_data_224, lbl_1_data_230, lbl_1_data_23C, lbl_1_data_248, lbl_1_data_254;
extern M739PTMF lbl_1_data_260, lbl_1_data_26C, lbl_1_data_278, lbl_1_data_284, lbl_1_data_290, lbl_1_data_29C;
extern M739PTMF lbl_1_data_2A8, lbl_1_data_2B4, lbl_1_data_2C0;
M739FSMPAIR *fn_1_B898(M739FSMMAP *m, s32 *key);
M739FSMNODE *fn_1_BFB8(M739FSMMAP *m, M739FSMNODE *parent, u8 left, u8 upd, M739FSMPAIR *pair);
void fn_1_7380(M739RACER *r, s32 id);
#pragma cplusplus on
extern "C" bool fn_1_B4A8(M739RACER *r, s32 kind);
#pragma cplusplus reset
u8 fn_1_AA3C(M739RACER *r);
s32 fn_1_AB08(M739RACER *r);
void fn_1_AB9C(M739RACER *r);
void fn_1_AC0C(M739RACER *r);
void fn_1_A8C0(M739RACER *r);
s32 fn_1_33CB8(M739CHROBJ *o);
f32 fn_1_33E18(M739CHROBJ *o);
f32 fn_1_33EE0(M739CHROBJ *o);
#define MODEL_DTOR(m) \
    if ((m) != 0) { \
        if ((m) != 0) { \
            fn_1_2EDD8((m), -1); \
        } \
    }
M739TRACKNODE *__ct__13M739TrackNodeFsPc(M739TRACKNODE *n, s16 model, char *name);
M739RACER *fn_1_6654(M739RACER *r, struct M739CharObj_s *ch);
/* ---- Team keeper (0x80, vtable data_590, key 8): stands at the team's goal, watches the track and the thrower,
 * cheers or sulks at deliveries. ---- */
struct M739Goal_s {
    /* 0x00 */ M739SOBJ base;
    /* 0x10 */ struct M739Heading_s head;
    /* 0x3C */ struct M739Model2_s body;
    /* 0x4C */ M739MODEL hookL;
    /* 0x4E */ M739MODEL hookR;
    /* 0x50 */ M739FOCUS focus;
    /* 0x6C */ s32 team;
    /* 0x70 */ M739MODEL *track;
    /* 0x74 */ char *trackObj;
    /* 0x78 */ f32 stateTime;
    /* 0x7C */ s32 state; /* 0 wait for the track, 1 start, 2 watch the thrower, 3 reacting */
}; /* size 0x80 */

M739GOAL *fn_1_15150(M739GOAL *g, s32 team);
void fn_1_152C4(M739GOAL *g);
void fn_1_155E4(M739GOAL *g, M739MODEL *track, char *obj);
M739GOAL *fn_1_165FC(M739GOAL *g, s16 del);
u8 fn_1_E6DC(s32 team);
void fn_1_6FC0(M739RACER *r, u8 won);
void fn_1_7024(M739RACER *r);
void fn_1_1550C(M739GOAL *g);
void fn_1_15578(M739GOAL *g);


/* ---- Debug draw (debug.cpp): a hook model that collects lines, triangles, spheres and cylinders each frame and
 * draws them on top of the scene. Nothing in the shipped game queues anything, so it draws nothing. ---- */
typedef struct M739DbgLine_s {
    /* 0x0 */ u32 a; /* point index */
    /* 0x4 */ u32 b;
    /* 0x8 */ u32 color; /* colour index */
} M739DBGLINE; /* size 0xC */

typedef struct M739DbgTri_s {
    /* 0x0 */ u32 a;
    /* 0x4 */ u32 b;
    /* 0x8 */ u32 c;
    /* 0xC */ u32 color;
} M739DBGTRI; /* size 0x10 */

typedef struct M739DbgSphere_s {
    /* 0x0 */ u32 center;
    /* 0x4 */ u32 color;
    /* 0x8 */ f32 radius;
} M739DBGSPHERE; /* size 0xC */

typedef struct M739DbgCyl_s {
    /* 0x0 */ u32 a;
    /* 0x4 */ u32 b;
    /* 0x8 */ u32 color;
    /* 0xC */ f32 radius;
} M739DBGCYL; /* size 0x10 */

/* One cached display list. */
typedef struct M739DLEntry_s {
    /* 0x0 */ u32 key;
    /* 0x4 */ void *list;
    /* 0x8 */ u32 size;
} M739DLENTRY; /* size 0xC */

/* Display list cache: one buffer, carved into lists recorded on first use. */
typedef struct M739DLCache_s {
    /* 0x00 */ u8 *buf;
    /* 0x04 */ M739SVEC entries; /* M739DLENTRY */
    /* 0x10 */ u8 *cur;
    /* 0x14 */ u32 left;
} M739DLCACHE; /* size 0x18 */

typedef struct M739Debug_s {
    /* 0x00 */ M739MODEL model;
    /* 0x04 */ Mtx base;
    /* 0x34 */ M739SVEC points; /* Vec */
    /* 0x40 */ M739SVEC colors; /* GXColor */
    /* 0x4C */ M739SVEC lines; /* M739DBGLINE */
    /* 0x58 */ M739SVEC tris; /* M739DBGTRI */
    /* 0x64 */ M739SVEC spheres; /* M739DBGSPHERE */
    /* 0x70 */ M739SVEC cylinders; /* M739DBGCYL */
    /* 0x7C */ M739DLCACHE *dl;
} M739DEBUG; /* size 0x80 */

extern Vec lbl_1_rodata_808; /* +Z */
extern u8 lbl_1_rodata_82C[]; /* ambient colour */
extern s32 lbl_1_data_1570; /* the int 0 that std::fill takes by reference */
extern u32 lbl_1_data_1574; /* initial list size */
extern void GXDrawCylinder(u8 numEdges);
extern void GXDrawSphere(u8 numMajor, u8 numMinor);
M739DEBUG *fn_1_1F9E8(M739DEBUG *d, void *hook);
void fn_1_20784(M739MODEL *model, Mtx mtx);
typedef struct M730Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M730VEC;

struct M730Vec_s;

typedef struct M730SVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M730SVEC;

typedef struct M730Model_s {
    /* 0x0 */ s16 id;
} M730MODEL;

typedef struct M730DLCache_s {
    /* 0x00 */ u8 *buf;
    /* 0x04 */ M730SVEC entries; /* M730DLENTRY */
    /* 0x10 */ u8 *cur;
    /* 0x14 */ u32 left;
} M730DLCACHE;

typedef struct M730Debug_s {
    /* 0x00 */ M730MODEL model;
    /* 0x04 */ Mtx base;
    /* 0x34 */ M730SVEC points; /* Vec */
    /* 0x40 */ M730SVEC colors; /* GXColor */
    /* 0x4C */ M730SVEC lines; /* M730DBGLINE */
    /* 0x58 */ M730SVEC tris; /* M730DBGTRI */
    /* 0x64 */ M730SVEC spheres; /* M730DBGSPHERE */
    /* 0x70 */ M730SVEC cylinders; /* M730DBGCYL */
    /* 0x7C */ M730DLCACHE *dl;
} M730DEBUG;

M730DEBUG ** fn_1_217F0(M730DEBUG **h, s16 del);
void fn_1_219C0(M739SVEC *v, GXColor *pos, u32 n, GXColor *val);
void fn_1_21FE4(M739SVEC *v, u32 n);
void fn_1_22210(M739SVEC *v, M739DBGLINE *pos, u32 n, M739DBGLINE *val);
void fn_1_22804(M739SVEC *v, M739DBGTRI *pos, u32 n, M739DBGTRI *val);
void fn_1_22E28(M739SVEC *v, M739DBGSPHERE *pos, u32 n, M739DBGSPHERE *val);
void fn_1_2341C(M739SVEC *v, M739DBGCYL *pos, u32 n, M739DBGCYL *val);
void fn_1_2BFD8(M739SVEC *v, M739DLENTRY *pos, u32 n, M739DLENTRY *val);
void fn_1_23A40(M739SVEC *v);
M739DLCACHE *fn_1_2BC00(M739DLCACHE *c, u32 size);
u8 fn_1_2BDDC(M739DLCACHE *c, u32 key);
void fn_1_2BED4(void **dl);
void fn_1_2BF08(M739DLCACHE *c);
M739DEQUE *fn_1_13D14(M739DEQUE *d, s16 del);
extern u8 lbl_1_bss_1EC[]; /* destructor chain record of the panel holders */

/* Data used by transplanted functions. */
extern M739SOBJVTBL lbl_1_data_15B0;
extern char lbl_1_data_168D[];
extern char lbl_1_data_16A7[];
extern char lbl_1_data_16E1[];
extern s32 lbl_1_bss_2C8;
extern s32 lbl_1_bss_2D0;
extern struct M739Debug_s **lbl_1_bss_1D4;


/* Every m739 function in address order. */
void ObjectSetup(void);
void fn_1_60(void);
f64 fn_1_E0(f64 sec);
s32 fn_1_F4(s32 sec);
M739WORLD *fn_1_FC(M739WORLD *w);
void *fn_1_7AC(M739MODEL *p, s16 del);
void fn_1_80C(M739WORLD *w);
void fn_1_A90(M739WORLD *w);
M739GAMEOBJ *fn_1_B24(M739GAMEOBJ *g);
M739GAMEOBJ *fn_1_C4C(M739GAMEOBJ *g, s16 del);
void fn_1_E4C(M739GAMEOBJ *g);
void *fn_1_13F8(void *p, s16 del);
void *fn_1_1458(void *p, s16 del);
void fn_1_14B0(void);
void fn_1_14B4(M739GAMEOBJ *g);
void fn_1_15C4(M739GAMEOBJ *g);
void fn_1_1DA8(void);
M739WORLD **fn_1_1DC8(M739WORLD **h, s16 del);
void **fn_1_1F5C(M739CDEQUE *d, u32 i);
void fn_1_1F88(M739CDEQUE *d);
void fn_1_1FC4(M739CDEQUE *d, u32 n);
void fn_1_21E8(M739CDEQUE *d, u32 n, void *value);
M739CDEQUE *fn_1_2474(M739CDEQUE *d, s16 del);
void fn_1_24E0(M739CDEQUE *d, M739CDEQUEIT4 *first, M739CDEQUEIT4 *last);
void fn_1_2878(M739CDEQUE *a, M739CDEQUE *b);
M739CDEQUEIT *fn_1_28EC(M739CDEQUEIT *ret, M739CDEQUE *d, M739CDEQUEIT *first, M739CDEQUEIT *last);
void fn_1_2DE0(M739CDEQUE *d, M739CDEQUEIT *pos, u32 n, void **value);
void fn_1_3DB4(M739CDEQUE *d, void **value);
u32 fn_1_410C(M739CDEQUE *d);
void fn_1_416C(void);
void fn_1_43DC(M739CDEQUE *d, void **value);
void fn_1_440C(M739CDEQUE *d, u32 n, void *value);
void fn_1_4444(M739TWEEN *t, f32 to, s32 mode);
void fn_1_4488(M739TWEEN *t, f32 from, f32 to, s32 limit);
f32 fn_1_44BC(M739TWEEN *t);
f32 fn_1_459C(f32 x);
f32 fn_1_45B4(f32 x);
void fn_1_45C8(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_4980(M739SVEC *v, Vec *pos, u32 n, Vec *val);
M739VECV *fn_1_4F30(M739VECV *v, s16 del);
void fn_1_4FBC(M739SVEC *v);
void fn_1_5018(M739VEC *v);
M739VEC *fn_1_5048(M739VEC *thisP, s16 del);
M739VEC *fn_1_50D4(M739VEC *thisP, s16 del);
M739VEC *fn_1_5168(M739VEC *thisP, s16 del);
M739VEC *fn_1_51F4(M739VEC *thisP, s16 del);
void *fn_1_5278(M739MODEL *p, s16 del);
void *fn_1_52D0(void *p, s16 del);
void fn_1_5328(M739DEQUE *d, void **value);
void fn_1_54E8(M739DEQUE *d, u32 first, u32 last);
M739CDEQUE *fn_1_5B88(M739CDEQUE *d, s16 del);
void fn_1_5BFC(M739DEQUE *d);
M739DEQUE *fn_1_5DF4(M739DEQUE *d, M739DEQUE *src);
void fn_1_6098(M739DEQUE *d);
M739DEQUE *fn_1_632C(M739DEQUE *d);
void fn_1_6384(void);
M739VEC *fn_1_63BC(M739VEC *v, s16 del);
M739DEQUE *fn_1_6450(M739DEQUE *d, s16 del);
M739DEQUEIT *fn_1_64DC(M739DEQUEIT *it, M739DEQUE *d, u32 i);
void fn_1_6634(void);
void fn_1_663C(void);
void fn_1_6644(void);
void fn_1_664C(void);
M739RACER *fn_1_6654(M739RACER *r, M739CHROBJ *ch);
void fn_1_6E6C(M739RACER *r, s32 id, char *name, M739PTMF *update, M739PTMF *enter, M739PTMF *exit);
void fn_1_6FC0(M739RACER *r, u8 won);
void fn_1_7024(M739RACER *r);
void fn_1_7050(M739RACER *r);
void fn_1_72DC(M739RACER *r);
void fn_1_7344(M739RACER *r, Vec *target, u8 snap);
void fn_1_7380(M739RACER *r, s32 id);
f32 fn_1_7460(M739RACER *r);
void fn_1_7478(M739RACER *r);
void fn_1_7508(M739ITEMH *out, M739RACER *r); /* C++ handle return */
void fn_1_75E8(M739ITEMH *out, M739RACER *r); /* C++ handle return */
void fn_1_7910(M739RACER *r);
void fn_1_7D50(void);
void fn_1_7D54(M739RACER *r);
void fn_1_7D60(M739RACER *r);
void fn_1_82F4(void);
u8 fn_1_82F8(M739RACER *r, f32 mag);
void fn_1_8398(M739RACER *r);
void fn_1_84AC(M739RACER *r);
void fn_1_8E74(void);
void fn_1_8E78(M739RACER *r);
void fn_1_8EE4(M739RACER *r);
void fn_1_8F8C(M739RACER *r);
void fn_1_9168(M739RACER *r);
void fn_1_91DC(M739RACER *r);
void fn_1_9270(M739RACER *r);
void fn_1_944C(void);
void fn_1_9450(M739RACER *r);
void fn_1_945C(M739RACER *r);
void fn_1_97E0(void);
void fn_1_97E4(M739RACER *r);
void fn_1_992C(M739RACER *r);
void fn_1_9E54(void);
void fn_1_9E58(M739RACER *r);
void fn_1_9E6C(M739RACER *r);
void fn_1_A220(M739RACER *r);
void fn_1_A258(M739RACER *r);
void fn_1_A264(M739RACER *r);
void fn_1_A584(void);
void fn_1_A588(M739RACER *r);
void fn_1_A658(M739RACER *r);
void fn_1_A7A4(void);
void fn_1_A7A8(M739RACER *r);
void fn_1_A7EC(M739RACER *r);
void fn_1_A8BC(void);
void fn_1_A8C0(M739RACER *r);
M739RACER *fn_1_A9B0(s32 team);
u8 fn_1_A9C8(M739RACER *r);
u8 fn_1_AA3C(M739RACER *r);
s32 fn_1_AB08(M739RACER *r);
void fn_1_AB9C(M739RACER *r);
void fn_1_AC0C(M739RACER *r);
void fn_1_ACD0(M739RACER *r, f32 t);
void fn_1_AD2C(void);
void fn_1_AD88(void);
M739VEC *fn_1_AE64(M739VEC *thisP, s16 del);
M739VEC *fn_1_AEF8(M739VEC *thisP, s16 del);
char *fn_1_AF84(M739RACER *r);
void fn_1_AFDC(void);
#pragma cplusplus on
extern "C" bool fn_1_B4A8(M739RACER *r, s32 kind);
#pragma cplusplus reset
void fn_1_B564(M739RACER *self, M739SVEC *out);
M739RACER *fn_1_B640(M739RACER *r, s16 del);
void **fn_1_B718(void **p, s16 del);
SPRCACHE *fn_1_B76C(SPRCACHE *m, s16 del);
void fn_1_B7F0(void *unused, void *p, s32 n);
void fn_1_B818(void *a, void *b);
SPRCACHE *fn_1_B81C(SPRCACHE *m, s16 del);
M739FSMPAIR *fn_1_B898(M739FSMMAP *m, s32 *key);
SPRNODE *fn_1_BA00(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_BB0C(SPRCACHE *m, SPRNODE *n);
void *fn_1_BF6C(u8 *p);
void *fn_1_BF74(void *a);
SPRCACHE *fn_1_BF78(SPRCACHE *m, u8 *cmp, u8 *cmp2);
M739FSMNODE *fn_1_BFB8(M739FSMMAP *m, M739FSMNODE *parent, u8 left, u8 upd, M739FSMPAIR *pair);
void fn_1_C168(SPRNODE *x, SPRNODE *root);
void fn_1_C5A8(SPRNODE *x, SPRNODE **root);
void fn_1_C670(SPRNODE *x, SPRNODE **root);
s32 fn_1_C738(s32 frames);
void fn_1_C784(void *a);
void fn_1_C788(void *a);
M739CPU *fn_1_C78C(M739CPU *c, M739RACER *r);
void fn_1_C7FC(M739CPU *c);
void fn_1_CA4C(M739CPU *c, Vec *v, f32 s);
void fn_1_CAA4(M739CPU *c);
#pragma cplusplus on
extern "C" bool fn_1_CBCC(M739CPU *c, M739ITEMH h);
#pragma cplusplus reset
void fn_1_CC60(M739CPU *c);
void fn_1_CCE8(M739CPU *c);
void fn_1_CD98(M739CPU *c, f32 w);
void fn_1_D03C(M739CPU *c, f32 w);
void fn_1_D2A4(Vec *acc, M739SVEC *points, Vec *pos);
void fn_1_D408(M739RACER *r);
void fn_1_D4D4(M739RACER *r, Vec *stick);
M739HEADING *fn_1_D59C(M739HEADING *h);
void fn_1_D650(f32 deg, Vec *out);
void fn_1_D6E0(M739HEADING *h, f32 dt);
void fn_1_D7A0(M739HEADING *h, Vec *target, u8 snap);
void fn_1_D838(M739HEADING *h, f32 deg, u8 snap);
void fn_1_D8F4(M739HEADING *h, M739MODEL *m);
s16 fn_1_D940(s32 player);
s16 fn_1_D994(s32 kind);
f32 fn_1_DA38(M739WIN *w);
M739PANEL *fn_1_DA98(M739PANEL *p, s32 team, s32 playerA, s32 playerB);
void fn_1_DDC0(M739PANEL *p);
void fn_1_DE54(void);
void fn_1_E524(void);
void fn_1_E53C(s32 team, s32 kind);
void fn_1_E640(void);
u8 fn_1_E6DC(s32 team);
s32 fn_1_E77C(s32 team, s32 kind);
s32 fn_1_E7E0(s32 team);
void fn_1_E924(void);
void fn_1_E988(void);
M739PANEL **fn_1_E9C0(M739PANEL **h, s16 del);
void fn_1_EA14(M739ITEMH *h);
void fn_1_EA20(M739CAM *cam);
f32 fn_1_EA50(f32 t);
M739CAMOBJ *fn_1_EAA8(M739CAMOBJ *c);
M739CAMOBJ *fn_1_EB7C(M739CAMOBJ *c, s16 del);
void fn_1_EBFC(M739CAMOBJ *c);
void fn_1_EC54(M739CAMOBJ *c);
M739VEC *fn_1_ED24(M739VEC *thisP, s16 del);
M739VEC *fn_1_EDB8(M739VEC *thisP, s16 del);
void *fn_1_EE44(void *p, s16 del);
M739ITEM *fn_1_EEA0(M739ITEMH h);
M739ITEM *fn_1_EEE4(M739ITEMH h);
M739ITEM *fn_1_EFA4(M739ITEM *item, s32 kind, Vec *pos, u8 golden);
void fn_1_F238(void);
s32 fn_1_F374(s32 kind, u8 golden);
s32 fn_1_F3C4(s32 kind);
s32 fn_1_F414(s32 kind);
M739ITEM *fn_1_F464(M739ITEM *item, s16 del);
void fn_1_F540(M739ITEMH *out, s32 kind, Vec *pos, u8 golden);
void fn_1_F87C(M739ITEMH *out, Vec *pos, Vec *dir, f32 range, f32 cosLimit, s32 mask); /* C++ handle return */
void fn_1_F9F8(M739ITEM *item);
/* return a C++ handle object: the result is written through the hidden pointer */
void fn_1_FAC8(M739ITEMH *out, M739ITEMH h);
void fn_1_FBF0(M739ITEMH *out, M739ITEMH h);
void fn_1_FD28(M739ITEMH h);
void fn_1_FE08(M739ITEMH h, M739TRACKNODE *hook);
void fn_1_FFF4(M739ITEMH h, M739TRACKNODE *node);
void fn_1_10114(M739ITEM *item);
f32 fn_1_10174(f32 vy, f32 y, f32 floor);
void fn_1_1025C(M739ITEM *item, Vec *target);
void fn_1_1043C(void);
void fn_1_1049C(M739ITEM *item);
void fn_1_104A8(M739ITEM *item);
void fn_1_10658(M739ITEM *item);
void fn_1_1076C(M739ITEM *item);
void fn_1_10818(MtxPtr src, MtxPtr dst, Quaternion *q);
extern void fn_800A7FB0(const Quaternion *src, Quaternion *dst); /* PSQUATNormalize */
void fn_1_1085C(M739ITEM *item);
u8 fn_1_10EF0(Vec *pos);
u8 fn_1_11024(Vec *pos);
u8 fn_1_111FC(M739SVEC *placed, Vec *pos, f32 minDist);
void fn_1_115A8(s32 sector, M739SVEC *out, u32 n, f32 minDist);
f32 fn_1_11AD0(f32 x);
f64 fn_1_11AE8(f64 sec);
void fn_1_11AFC(M739S16VEC *v, u16 *pos, u32 n, u16 *val);
M739VEC *fn_1_11EAC(M739VEC *thisP, s16 del);
M739VEC *fn_1_11F30(M739VEC *thisP, s16 del);
M739VEC *fn_1_11FC4(M739VEC *thisP, s16 del);
void fn_1_12050(M739HTABLE *t, M739ITEMH *h);
void fn_1_120C8(M739HTABLE *t, M739ITEMH *h, void *obj);
M739HTABLE *fn_1_1221C(M739HTABLE *t, s16 del);
M739DEQUE *fn_1_122F8(M739DEQUE *d, s16 del);
void fn_1_12350(M739CDEQUE *d, M739CDEQUEIT4 *first, M739CDEQUEIT4 *last);
void fn_1_126E8(void);
void fn_1_12800(M739CDEQUE *d, void **value);
void fn_1_12830(M739CDEQUE *d, u32 n, void *value);
u16 fn_1_12868(M739ITEMH *h, u32 idx);
void fn_1_128F8(M739DEQUE *d);
void fn_1_12AEC(M739DEQUE *d, u16 *value);
M739CDEQUE *fn_1_12D70(M739CDEQUE *d, s16 del);
u8 fn_1_12DE4(M739DEQUE *d, u32 first, M739CDEQUE *old, s32 *added, u32 last);
void fn_1_13448(M739DEQUE *d);
M739DEQUE *fn_1_136F8(M739DEQUE *d, M739DEQUE *src);
void fn_1_13A28(M739DEQUE *d);
M739DEQUE *fn_1_13CBC(M739DEQUE *d);
M739DEQUE *fn_1_13D14(M739DEQUE *d, s16 del);
M739VEC *fn_1_13DA0(M739VEC *thisP, s16 del);
M739VEC *fn_1_13E34(M739VEC *thisP, s16 del);
M739DEQUEIT16 *fn_1_13EC0(M739DEQUEIT16 *it, M739DEQUE *d, u32 i);
M739DEQUEIT16 *fn_1_14018(M739DEQUEIT16 *it, M739DEQUE *d, u32 i);
void fn_1_14170(M739DEQUE *d, M739DEQUEIT16 *first, M739DEQUEIT16 *last);
s32 fn_1_1449C(f32 *t, Vec *a0, Vec *a1, f32 ra, Vec *b0, Vec *b1, f32 rb);
void fn_1_14790(M739P2 *quad, f32 y, GXColor *color);
u8 fn_1_148A8(M739P2 *a, M739P2 *b);
u8 fn_1_14A04(f32 *quad, f32 *pt);
u8 fn_1_14ABC(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *p);
u8 fn_1_14CCC(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *d);
u8 fn_1_14D74(M739P2 *a, M739P2 *b, M739P2 *p);
s32 fn_1_14E6C(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *d, M739P2 *out);
void fn_1_14FB8(M739P2 *a, M739P2 *b, f32 *A, f32 *B, f32 *C);
M739GOAL *fn_1_15150(M739GOAL *g, s32 team);
void fn_1_152C4(M739GOAL *g);
void fn_1_1550C(M739GOAL *g);
void fn_1_15578(M739GOAL *g);
void fn_1_155E4(M739GOAL *g, M739MODEL *track, char *obj);
M739FLOCK *fn_1_1563C(M739FLOCK *f, s32 n, f32 x, f32 z, f32 radius);
void *fn_1_15ABC(void *p, s16 del);
void *fn_1_15B1C(void *p, s16 del);
void *fn_1_15B74(void *p, s16 del);
void *fn_1_15BD4(void *p, s16 del);
M739FLOCK *fn_1_15C2C(M739FLOCK *f, s16 del);
f32 fn_1_15CD8(Vec *in, Vec *out, f32 max);
void fn_1_15DBC(M739FLOCK *f);
M739GOAL *fn_1_165FC(M739GOAL *g, s16 del);
void *fn_1_166C0(M739MODEL *p, s16 del);
void fn_1_16718(M739MODELVEC *v, u32 n, M739MODEL *value);
void fn_1_16858(M739BIRDVEC *v, u32 n, M739BIRD *value);
M739VECV *fn_1_169D0(M739VECV *v, s16 del);
M739VECV *fn_1_16A5C(M739VECV *v, s16 del);
void fn_1_16AE8(M739MODELVEC *v);
void fn_1_16B5C(M739BIRDVEC *v);
void fn_1_16BB8(void);
void fn_1_16BEC(s32 *arr, s32 n);
void fn_1_16CA0(s32 *out);
void fn_1_16D7C(s32 *out);
void fn_1_16E58(s32 *out);
void fn_1_16F34(u32 *out);
void fn_1_16FF0(s32 *first, s32 *last);
void fn_1_17254(s32 *a, s32 *b, s32 *c);
s32 *fn_1_17344(s32 *first, s32 *last, M739ICMP *cmp);
s32 *fn_1_17670(s32 *first, s32 *last, M739ICMP *cmp);
void fn_1_17A58(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_17AF8(u16 mask);
M739SNDVIEW *fn_1_17B5C(u16 mask);
f32 fn_1_17BC0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M739SNDVIEW *view);
s32 fn_1_17D14(f32 dist);
s16 fn_1_17E08(f32 *x, s32 *range);
int fn_1_17EF8(int seId);
void fn_1_17F20(int seId);
void fn_1_17F48(s32 a, s32 b, f32 x, f32 y);
void fn_1_17F74(void);
void fn_1_17F78(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_17FD8(s32 layout);
s32 fn_1_18400(u16 mask, Vec *pos);
s16 fn_1_18584(u16 mask, Vec *pos);
void fn_1_1881C(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_18BFC(u16 mask, s32 id, Vec *pos);
void fn_1_18EBC(u16 mask, s32 id, Vec *pos, u16 delay);
s32 fn_1_19184(u16 mask, s32 id, Vec *pos);
void fn_1_1957C(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_1997C(u16 mask, s32 id, Vec *pos);
void fn_1_19C4C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_19F0C(u16 mask, s32 id, Vec *pos);
void fn_1_1A0AC(u16 mask, s32 charNo, Vec *pos);
void fn_1_1A244(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_1A690(s32 id, s16 pitch);
void fn_1_1A6C8(void);
SPRCACHE *fn_1_1A748(SPRCACHE *m, s16 del);
void fn_1_1A7CC(void);
ANIMDATA *fn_1_1A868(s32 id);
void fn_1_1A928(void);
void fn_1_1A9A8(void);
void fn_1_1AA44(u32 *ids, s32 count);
ANIMDATA *fn_1_1AB34(s32 id);
void fn_1_1AC10(u32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_1AD58(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_1ADD4(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_1AEFC(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1B008(SPRCACHE *m, SPRNODE *n);
void *fn_1_1B468(u8 *p);
void *fn_1_1B470(void *a);
void fn_1_1B474(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1B4B4(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void *fn_1_1B61C(void *p, s16 del);
void fn_1_1B678(void *a);
void fn_1_1B67C(void *a);
void fn_1_1B680(void *unused, void *p, s32 n);
void fn_1_1B6A8(void *a, void *b);
void *fn_1_1B6AC(s32 size);
void fn_1_1B730(void);
void fn_1_1B7FC(void *object, void *dtor, void **regmem);
void fn_1_1B824(void);
typedef struct Ptmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} PTMF;

s32 fn_1_1B884(PTMF *m);
typedef struct M784Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M784DELEGATE;

u8 fn_1_1B8B4(M784DELEGATE *a, M784DELEGATE *b);
void fn_1_1B8F0(void);
void fn_1_1B924(void);
void __ptmf_scall(...);
void fn_1_1B980(void);
M739DELEGATE *fn_1_1B9A8(s32 adj, M739DELEGATE *src, M739DELEGATE *dst);
void *__nw__FUl(u32 size);
void *fn_1_1BA4C(u32 size);
void fn_1_1BACC(void *ptr);
void fn_1_1BB30(void *ptr);
void *fn_1_1BB94(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1BC28(void *mem, s32 size);
void fn_1_1BC78(OPHEAP *h, void *p);
void fn_1_1BD5C(OPHEAP *h, HEAPBLK *blk);
void fn_1_1BDA0(OPHEAP *h, void *base0, s32 size);
void *fn_1_1BE18(OPHEAP *h, u32 n);
HEAPBLK *fn_1_1BE80(OPHEAP *h, s32 size);
void fn_1_1BED8(M739CAM *look, f32 pitch, f32 yaw);
void fn_1_1BF9C(M739CAM *look, f32 pitch);
void fn_1_1C1F4(M739CAM *look, f32 roll);
void fn_1_1C260(M739CAM *look);
void fn_1_1C2BC(M739CAM *look, Vec *x, Vec *y, Vec *z);
void fn_1_1C364(M739CAM *cam, Mtx mtx);
void fn_1_1C3B8(M739CAM *look, Vec *v);
void fn_1_1C420(M739CAM *cam, Vec *delta);
void fn_1_1C474(void *p);
void fn_1_1C508(M739CAM *look, Vec *pos);
void fn_1_1C574(M739CAM *look, Vec *a, Vec *b, f32 t);

void fn_1_1C66C(M739CAM *cam, u16 cameraBit);
void fn_1_1C62C(M739CAM *cam, u16 cameraBit);
void fn_1_1C6AC(M739CAM *cam);
f32 fn_1_1C6E4(M739CAM *look, M739VIEW *b, M739VEC *list);
M739SOLVE *fn_1_1C7B0(M739SOLVE *s, s16 del);
M739VEC *fn_1_1C87C(M739VEC *thisP, s16 del);
M739VEC *fn_1_1C910(M739VEC *thisP, s16 del);
f32 fn_1_1C99C(M739CAM *look, M739VIEW *b, void *target);
void fn_1_1CAD8(M739SOLVE *s, M739CAM *look, void *b, M739SVEC *arr);
s32 fn_1_1CB68(M739SOLVE *s, M739CAM *look, M739SVEC *arr);
void fn_1_1CD30(M739SOLVE *s, void *b);
void fn_1_1CED0(M739SOLVE *s);
void fn_1_1D1A8(M739SOLVE *s);
void fn_1_1D27C(M739SOLVE *s, void *b);
void fn_1_1D58C(M739SOLVE *s, M739CAM *look);
void fn_1_1D654(M739VIEW *v);
void fn_1_1D6E8(M739VIEW *v, u16 bit);
void fn_1_1D760(M739VIEW *v, u16 bit);
void fn_1_1D7B8(M739VEC *thisP, u32 n, void **val);
void fn_1_1D8B0(M739SVEC *v, u32 n);
void fn_1_1D9E4(M739SVEC *v, u32 n);
void fn_1_1DC08(M739CAM *look, M739POSE *pose);
void fn_1_1DCA8(M739CAM *look, M739POSE *pose);
void fn_1_1DD0C(M739CAM *out, M739POSE *a, M739POSE *b, f32 t);
void fn_1_1DE1C(M739CAM *out, M739CAM *a, M739CAM *b, f32 t);
M739FOCUS *fn_1_1DF8C(M739FOCUS *p, s32 v);
M739FOCUS *fn_1_1E004(M739FOCUS *p, M739FOCUS *src);
M739FOCUS *fn_1_1E048(M739FOCUS *p, Vec *pos, s32 v);
M739FOCUS *fn_1_1E0DC(M739FOCUS *p, Vec *pos, s32 v);
void fn_1_1E178(M739FOCUS *dst, M739FOCUS *src);
void fn_1_1E1E0(f32 *dst, f32 *src);
void fn_1_1E204(f32 *dst, f32 *src);
void *fn_1_1E220(void *p, s16 del);
void fn_1_1E274(M739VEC *list, s32 idx);
void fn_1_1E334(M739VEC *list, s32 idx);
void fn_1_1E3F4(u8 *p);
void fn_1_1E414(M739FOCUS *p);
void fn_1_1E450(M739FLAGS *p, u32 v);
void fn_1_1E460(M739FLAGS *p);
void fn_1_1E474(M739FLAGS *p);
void fn_1_1E488(M739FLAGS *p);
void fn_1_1E49C(M739FLAGS *p);
M739CAMMOTION *fn_1_1E4B0(M739CAMMOTION *thisP, s32 dataNum, u16 bit);
M739CAMMOTION *fn_1_1E548(M739CAMMOTION *thisP, s16 del);
void fn_1_1E5D8(M739CAMMOTION *thisP, u16 bit);
void fn_1_1E664(M739CAMMOTION *thisP, u16 bit);
void fn_1_1E6C0(M739CAMMOTION *thisP);
s32 fn_1_1E714(M739CAMMOTION *thisP);
f32 fn_1_1E748(M739CAMMOTION *thisP);
void fn_1_1E7C0(M739CAMMOTION *thisP);
void fn_1_1E820(void);
void fn_1_1E828(void);
M739CHAR *fn_1_1E830(M739CHAR *c, s32 id, s32 arg);
void *fn_1_1E8BC(void *p, s16 del);
void *fn_1_1E91C(void *p, s16 del);
M739CHAR *fn_1_1E974(M739CHAR *c);
M739CHAR *fn_1_1E9CC(M739CHAR *c, s16 del);
void fn_1_1EAE0(M739CHAR *c, s16 del, s32 id);
void fn_1_1EB24(M739CHAR *c, u32 key);
void fn_1_1EBB4(CHAR *c, u32 *keys, s32 n);
void fn_1_1EC6C(CHARMOD *c, u32 key, u32 attr);
void fn_1_1ED3C(M739MODEL *model, u32 anim, f32 a, f32 b, u32 flags);
void fn_1_1EE2C(M739MODEL *model, u32 key, u16 attr);
void fn_1_1EE68(M739CHAR *c, f32 time);
f32 fn_1_1EEA4(M739CHAR *c);
f32 fn_1_1EF10(M739CHAR *c);
u8 fn_1_1EF44(M739CHAR *c);
u8 fn_1_1EF88(M739CHAR *c);
void fn_1_1EFC4(M739CHAR *c, u32 key);
void fn_1_1F018(M739CHAR *c);
void fn_1_1F060(M739CHAR *c);
u32 fn_1_1F0A8(s32 *p, u32 v);

s16 fn_1_1F0BC(M739CHAR *c, u32 key);
void fn_1_1F250(M739MOTENT *it, M739MOTENT *last, M739KILLFN *f);
void fn_1_1F2C8(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val);
M739VECV *fn_1_1F900(M739VECV *v, s16 del);
void fn_1_1F98C(M739VECV *v);
M739DEBUG *fn_1_1F9E8(M739DEBUG *d, void *hook);
void fn_1_1FB3C(M739DEBUG *d, Vec *a, Vec *b, u32 color);
void fn_1_1FC60(M739DEBUG *d, M739DBGLINE *l);
void fn_1_1FCCC(M739DEBUG *d, Vec *a, Vec *b, Vec *c, u32 color);
void fn_1_1FE4C(M739DEBUG *d, M739DBGTRI *t);
void fn_1_1FED8(M739DEBUG *d, Vec *center, f32 radius, u32 color);
void fn_1_1FFBC(M739DEBUG *d, M739DBGSPHERE *s);
void fn_1_20120(M739DEBUG *d, Vec *a, Vec *b, f32 radius, u32 color);
f32 fn_1_20288(Mtx out, Vec *a, Vec *b);
void fn_1_203E0(M739DEBUG *d, M739DBGCYL *c);
void fn_1_2072C(M739DEBUG *d);
void fn_1_20784(M739MODEL *model, Mtx mtx);
M739DEBUG **fn_1_210B4(M739DEBUG **h);
M739DEBUG **fn_1_2124C(M739DEBUG **h, s16 del);
void fn_1_213E0(void);
void fn_1_213E4(void);
void fn_1_213E8(Vec *a, Vec *b, GXColor *color);
void fn_1_213EC(void);
void fn_1_213F0(void);
void fn_1_213F4(void);
void fn_1_213F8(void);
void fn_1_213FC(void);
void *fn_1_21400(void **p, s16 del);
void *fn_1_21458(void *p, s16 del);
void *fn_1_214B8(void *p, s16 del);
void *fn_1_21510(void *p, s16 del);
void *fn_1_21570(void *p, s16 del);
void *fn_1_215C8(void *p, s16 del);
void *fn_1_21628(void *p, s16 del);
void *fn_1_21680(void *p, s16 del);
void *fn_1_216E0(void *p, s16 del);
void *fn_1_21738(void *p, s16 del);
void *fn_1_21798(void *p, s16 del);
M730DEBUG ** fn_1_217F0(M730DEBUG **h, s16 del);
void *fn_1_21964(void *p, s16 del);
void fn_1_219C0(M739SVEC *v, GXColor *pos, u32 n, GXColor *val);
void fn_1_21FE4(M739SVEC *v, u32 n);
void fn_1_22210(M739SVEC *v, M739DBGLINE *pos, u32 n, M739DBGLINE *val);
void fn_1_22804(M739SVEC *v, M739DBGTRI *pos, u32 n, M739DBGTRI *val);
void fn_1_22E28(M739SVEC *v, M739DBGSPHERE *pos, u32 n, M739DBGSPHERE *val);
void fn_1_2341C(M739SVEC *v, M739DBGCYL *pos, u32 n, M739DBGCYL *val);
void fn_1_23A40(M739SVEC *v);
M739SVEC *fn_1_23A9C(M739SVEC *v, s16 del);
void fn_1_23B40(M739SVEC *v);
M739SVEC *fn_1_23B9C(M739SVEC *v, s16 del);
void fn_1_23C40(M739VECV *v);
s32 fn_1_23C9C(M739SVEC *v, s16 del);
void fn_1_23D40(M739SVEC *v);
M739SVEC *fn_1_23D9C(M739SVEC *v, s16 del);
void fn_1_23E40(M739VECV *v);
s32 fn_1_23E9C(M739SVEC *v, s16 del);
void fn_1_23F40(void);
void fn_1_23F44(void);
void *fn_1_23F48(void *p);
void fn_1_23FAC(M739CAMB *cam, s32 a, s32 b);
void fn_1_23FB0(M739CAM *dst, M739CAM *src);
M737EVHUB * fn_1_24010(M737EVHUB *p);
void *fn_1_240C8(void *p, s16 del);
void *fn_1_24130(void *p, s16 del);
void *fn_1_24190(void *p, s16 del);
SPRCACHE *fn_1_241E8(SPRCACHE *m, s16 del);
u8 *fn_1_2426C(u8 *p, s16 del);
void fn_1_24338(EVMAP *m, s32 key, M739FUNCTOR *f);
struct M739EvPair_s *fn_1_244E4(struct M739EvPair_s *p, s16 del);
EVPAIR * fn_1_24578(EVPAIR *p, s16 del);
void fn_1_2460C(EVMAP *m, M739FUNCTOR *f);
void *fn_1_2469C(void *self);
void *fn_1_24770(void *self, s16 del);
void fn_1_24874(void);
void fn_1_24944(M739EVHUB *hub, M739EVMSG *msg);
s32 fn_1_24B0C(M739FUNCTOR *f, void *arg);
void fn_1_24B4C(M739EVMSG *msg, f32 delay);
void fn_1_24DC8(void **p);
void *fn_1_24DE4(void *p, s16 del);
void fn_1_24ED0(void *f, s32 key);
void fn_1_24F24(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_251E8(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_254A0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_2551C(SPRCACHE *m, s16 del);
u8 fn_1_25598(FNSET *s, M739FUNCTOR **key);
EVNODE **fn_1_25634(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_25740(void *itp);
void fn_1_257F8(EVMAP *m, EVNODE *n);
void *fn_1_25FC0(void *p);
void *fn_1_25FC8(void *p);
void *fn_1_25FCC(void *p);
void *fn_1_25FD4(void *p);
EVINS *fn_1_25FD8(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_2612C(void *pv, u8 *a, u8 *b);
void fn_1_2616C(FNSET *s, FNNODE *n);
FNINS *fn_1_265CC(FNINS *out, FNSET *s, M739FUNCTOR **key);
FNSET *fn_1_26708(FNSET *dst, FNSET *src);
void fn_1_2680C(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_2684C(FNNODE **out, FNSET *s, M739FUNCTOR **key);
EVNODE *fn_1_26934(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_26A74(FNSET *s, FNNODE *parent, u8 left, u8 upd, M739FUNCTOR **key);
FNNODE *fn_1_26BC0(FNSET *dst, FNNODE *src);
void fn_1_272B0(u32 *p, u8 on);
void fn_1_272DC(u32 *p, u8 on);
u8 fn_1_27308(FNNODE *n);
void fn_1_27338(u32 *p, u32 v);
void fn_1_2734C(FNSET *s, FNNODE **it);
void fn_1_27488(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_28268(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_282C0(void *sv, s16 del);
void *fn_1_28344(void *p, s16 del);
M739OBJ *fn_1_283A0(M739OBJ *p, s16 del);
void fn_1_283F8(void *p);
void fn_1_283FC(void *p);
void *fn_1_28400(void *p);
void fn_1_28404(void *p);
void fn_1_28408(void *p);
void fn_1_2840C(void *alloc, void *p, s32 n);
void fn_1_28434(void *alloc, void *p);
void fn_1_28438(void *alloc, void *p, s32 n);
void fn_1_28460(void *unused, void *p);
void fn_1_2848C(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_284E0(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_2852C(FNSET *dst, FNSET *src);
void fn_1_28568(void *alloc, s32 *dst, s32 *src);
void *fn_1_2859C(void *alloc, u32 n, void *hint);
M739VECV *fn_1_28600(M739VECV *v, s16 del);
void fn_1_2868C(M739VECV *v);
void fn_1_286E8(M739VECV *q, M739QENT *first, M739QENT *last, u8 *a);
void fn_1_28868(M739VECV *v, M739QENT *pos, u32 n, M739QENT *val);
void fn_1_28F6C(M739VECV *qv);
void fn_1_28FF0(M737VEC *q, M737QENT *ent);
void * fn_1_29084(M784PQ *v, u8 *volatile cmp, M784PQ *src);
void fn_1_29168(M739QENT *first, M739QENT *last, u8 *cmp);
void fn_1_29290(M739QENT *first, M739QENT *last, u8 *cmp);
void fn_1_293B4(M739QENT *first, M739QENT *last, u8 *cmp);
void fn_1_2953C(M739QENT *first, s32 len, s32 hole, M739QENT *val, u8 *cmp);
void *fn_1_29628(s32 size, void *b);
void fn_1_29630(char *msg);
void *fn_1_2966C(void *p, s32 key);
void *fn_1_296F0(void *p, s16 del);
void *fn_1_29748(void *p, s16 del);
void *fn_1_297B4(void *p);
SPRCACHE *fn_1_29840(SPRCACHE *m, s16 del);
void *fn_1_298C4(void *p, s16 del);
void fn_1_29AF0(M739SREG *reg, M739SOBJ *obj);
void fn_1_29BD8(void *obj);
void fn_1_29C0C(M739SREG *reg, M739EVMSG *msg);
void fn_1_29D78(void);
void fn_1_29F28(s32 key, void (*fn)(void));
void fn_1_2A030(s32 key, void (*fn)(void));
M739NODE *fn_1_2A138(s32 key);
s32 fn_1_2A1C4(s32 key);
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
} M751REG;

void fn_1_2A2B8(s32 key, M751INTVEC *out);
SPRCACHE *fn_1_2A3E8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_2A464(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_2A4E8(SPRCACHE *m, s16 del);
RNODE **fn_1_2A564(RNODE **out, RMAP *m, s32 *key);
RPAIR *fn_1_2A670(RMAP *m, s32 *key);
u8 fn_1_2A798(RMAP *m, s32 *key);
RNODE **fn_1_2A8DC(RNODE **out, RMAP *m, s32 *key);
void fn_1_2A9E8(SPRCACHE *m, SPRNODE *n);
void *fn_1_2AE48(u8 *p);
void *fn_1_2AE50(void *a);
RINS *fn_1_2AE54(RINS *out, RMAP *m, RPAIR *pair);
void fn_1_2AFA8(RMAP *m, u8 *cmp, u8 *cmp2);
void fn_1_2AFE8(SPRCACHE *m, SPRNODE *n);
void *fn_1_2B448(u8 *p);
void *fn_1_2B450(void *a);
RINS *fn_1_2B454(RINS *out, RMAP *m, RPAIR *pair);
void fn_1_2B5A8(RMAP *m, u8 *cmp, u8 *cmp2);
RNODE *fn_1_2B5E8(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
RNODE *fn_1_2B750(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
void fn_1_2B8B8(RMAP *s, RNODE **it);
void *fn_1_2B9F4(void *p, s16 del);
void fn_1_2BA50(M739NODE *head, void (*f)(void *));
void *fn_1_2BB40(void *p, s16 del);
void fn_1_2BB98(void *a);
void fn_1_2BB9C(void *a);
void fn_1_2BBA0(void *a);
void fn_1_2BBA4(void *a);
void fn_1_2BBA8(void *unused, void *p, s32 n);
void fn_1_2BBD0(void *a, void *b);
void fn_1_2BBD4(void *unused, void *p, s32 n);
void fn_1_2BBFC(void *a, void *b);
M739DLCACHE *fn_1_2BC00(M739DLCACHE *c, u32 size);
void *fn_1_2BCA4(void *p, s16 del);
void *fn_1_2BD04(void *p, s16 del);
M739DLCACHE *fn_1_2BD5C(M739DLCACHE *c, s16 del);
u8 fn_1_2BDDC(M739DLCACHE *c, u32 key);
void fn_1_2BED4(void **dl);
void fn_1_2BF08(M739DLCACHE *c);
void **fn_1_2BF84(void **p, s16 del);
void fn_1_2BFD8(M739SVEC *v, M739DLENTRY *pos, u32 n, M739DLENTRY *val);
M739VECV *fn_1_2C724(M739VECV *v, s16 del);
void fn_1_2C7B0(M739SVEC *v);
void fn_1_2C80C(M739NODE *n);
void *fn_1_2C818(void *p, s16 del);
void fn_1_2C87C(M739NODE *n);
void fn_1_2C8A0(M739NODE *n, M739NODE *pos);
void fn_1_2C8D0(M739NODE *n, M739NODE *pos);
void fn_1_2C900(M739NODE *a, M739NODE *b);
void fn_1_2C988(M739NODE *list, M739LCMP cmp);
M739NODE *fn_1_2CA40(M739LCMP cmp, M739NODE *list);
M739NODE *fn_1_2D0E8(M739NODE *list);
M739NODE *fn_1_2D13C(M739LCMP cmp, M739NODE *a, M739NODE *b);
void fn_1_2D1E8(s32 phase);
u8 fn_1_2D280(void);
void fn_1_2D30C(void);
void fn_1_2D37C(void);
s32 fn_1_2D444(void);
void fn_1_2D454(void);
void *fn_1_2D4AC(void *p, s16 del);
void fn_1_2D504(void);
void *fn_1_2D508(void *p, s16 del);
M739GAME *fn_1_2D574(M739GAME *game);
M739GAME *fn_1_2D5F8(M739GAME *game, s16 del);
void fn_1_2D700(M739GAME *game, s16 objMax, s32 prio);
void fn_1_2D784(M739GAME *game);
void fn_1_2D7EC(void);
void fn_1_2D800(OMOBJ *obj);
void fn_1_2D8A4(M739GAME *game);
void fn_1_2D910(OMOBJ *obj);
void fn_1_2DA0C(s32 playerNo);
u8 fn_1_2DA80(s32 playerNo);
void fn_1_2DAF4(void);
void fn_1_2DB54(void);
u8 fn_1_2DBB4(void);
void fn_1_2DC30(void);
void fn_1_2DE10(s32 record);
void fn_1_2DE90(void);
void fn_1_2DEBC(void);
void fn_1_2DEE8(void);
void fn_1_2DF0C(void);
void fn_1_2DF10(M739THREAD2 *thread);
void fn_1_2DF70(M739THREAD2 *thread);
void *fn_1_2DFD0(void *p, s16 del);
void fn_1_2E02C(void);
void fn_1_2E0AC(void);
f32 fn_1_2E0B0(f32 a, f32 b);
f32 fn_1_2E168(f32 target, f32 cur, f32 maxStep);
void fn_1_2E2CC(Vec *out, Quaternion *q, s32 axis);
void fn_1_2E500(Quaternion *out, Vec *from, Vec *to);
void fn_1_2E85C(M739MODEL *m);
M739MODEL *fn_1_2E8D8(M739MODEL *m, void *data);
M739MODEL *__ct__12M739ModelObjFl(M739MODEL *m, s32 arg);
void fn_1_2E9B8(M739MODEL *m, s32 dataNum);
M739MODEL *fn_1_2EA58(M739MODEL *m, void *data);
s32 fn_1_2EAF4(s32 n);
M739MODEL *fn_1_2EB60(M739MODEL *m, s32 id, s32 arg);
M739MODEL *fn_1_2EC74(M739MODEL *m, M739MODEL *volatile src);
M739MODEL *fn_1_2ED24(M739MODEL *m, M739MODEL *src);
s16 fn_1_2EDD8(M739MODEL *m, s16 id);
void fn_1_2EE20(M739MODEL *m, u32 attr);
void fn_1_2EE58(M739MODEL *m, u32 attr);
u32 fn_1_2EE90(M739MODEL *m);
void fn_1_2EEC4(M739MODEL *m, M739XFORM *x);
void fn_1_2EF40(M739MODEL *m, Vec *v);
Vec *fn_1_2EF88(M739MODEL *m, Vec *v);
void fn_1_2EFD0(M739MODEL *m, Vec *v);
Vec *fn_1_2F018(M739MODEL *m, Vec *v);
void fn_1_2F060(M739MODEL *m, f32 y);
f32 fn_1_2F0B0(M739MODEL *m);
void fn_1_2F0EC(M739MODEL *m, Vec *v);
void fn_1_2F134(M739MODEL *m, f32 s);
void fn_1_2F17C(M739MODEL *m, f32 tpLvl);
void fn_1_2F1B4(M739MODEL *m, s16 layer);
void fn_1_2F1EC(M739MODEL *m, u16 cameraBit);
u8 fn_1_2F224(M739MODEL *m, u16 cameraBit);
s16 fn_1_2F270(M739MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
s32 fn_1_2F2D8(M739MODEL *m, u8 dynamicF);
void fn_1_2F31C(M739MODEL *m, Vec *v);
void fn_1_2F360(M739MODEL *m, void *hookData);
Mtx *fn_1_2F380(M739MODEL *m);
void fn_1_2F3A0(M739MODEL *m, Mtx mtx);
void fn_1_2F408(M739MODEL *m, char *objName, Mtx mtx);
HSF_OBJECT *fn_1_2F44C(M739MODEL *m, char *objName);
void fn_1_2F498(M739MODEL *m, M739VEC *v);
void fn_1_2F544(M739MODEL *m, M739VEC *out, char *name);
M739VEC *fn_1_2F5DC(M739VEC *thisP, s16 del);
M739VEC *fn_1_2F670(M739VEC *thisP, s16 del);
void fn_1_2F6FC(M739MODEL *m, M739VEC *out, M739VEC *names);
void fn_1_2F878(M739MODEL *m);
void fn_1_2F8A8(M739MODEL *m, char *objName);
void fn_1_2F90C(M739MODEL *m, char *objName);
void fn_1_2F970(M739MODEL *m);
void fn_1_2F9A0(M739MODEL *m);
void fn_1_2F9D0(M739MODEL *m, char *objName);
void fn_1_2FA08(M739MODEL *m);
void fn_1_2FA38(M739MODEL *m, char *objName);
void fn_1_2FA9C(M739MODEL *m, char *objName);
void fn_1_2FAFC(M739MODEL *m, char *objName);
void fn_1_2FB5C(M739MODEL *m, char *objName);
void fn_1_2FBF0(M739MODEL *m, char *objName);
Vec *fn_1_2FC84(M739MODEL *m, char *objName, Vec *pos);
void fn_1_2FCD4(M739MODEL *m, f32 time);
void fn_1_2FD0C(M739MODEL *m, f32 time);
void fn_1_2FD44(M739MODEL *m, f32 time);
void fn_1_2FD7C(M739MODEL *m, f32 start, f32 end);
f32 fn_1_2FDF4(void *mv);
f32 fn_1_2FE78(M739MODEL *m);
f32 fn_1_2FEAC(M739MODEL *m);
f32 fn_1_2FEE0(M739MODEL *m);
f32 fn_1_2FF14(M739MODEL *m);
f32 fn_1_2FF48(M739MODEL *m);
void fn_1_2FF7C(M739MODEL *m, f32 speed, u8 flag);
void fn_1_30084(M739MODEL *m, f32 speed, u8 flag);
u8 fn_1_30124(M739MODELREC *thisP);
s32 fn_1_3018C(M739MODEL *m);
u8 fn_1_302B4(M739MODEL *m);
void fn_1_302F8(M739MODEL *m);
void fn_1_30328(M739MODEL *m);
void fn_1_30358(M739MODEL *m, char *objName, u32 forceAttr);
void fn_1_30398(M739MODEL *m, char *objName, s16 hookId);
void fn_1_303D8(M739MODEL *m);
void fn_1_30408(M739MODEL *m, char *objName, s16 target);
void fn_1_3045C(void);
void fn_1_30470(void);
void **fn_1_30484(M739VEC *v, void **it);
M739MODEL2 *fn_1_30514(M739MODEL2 *m, u32 id);
void *fn_1_30580(void *p, s16 del);
void *fn_1_305E0(void *p, s16 del);
M739MODEL2 *fn_1_30638(M739MODEL2 *m, u32 id);
void *fn_1_306A4(M739MODEL2 *m, s16 del);
void fn_1_30730(M739MODEL2 *c, u32 key);
typedef struct M737MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M737MOTENT;

void fn_1_307CC(M737CHAR *c, const u32 *keys, s32 n);
void fn_1_30890(M737CHAR *c, u32 key, s32 attr);
void fn_1_30984(M737CHAR *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_30A98(M739MODEL2 *c, u32 key);
void fn_1_30B10(M739MODEL2 *c, u32 key, u32 attr);
void fn_1_30BE0(M739MODEL *model, u32 key, u16 attr);
s32 fn_1_30C1C(MODELREC *volatile thisP);

s32 fn_1_30C60(s32 *p, s32 v);
s16 fn_1_30C74(M739MODEL2 *c, u32 key);
void fn_1_30DF0(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val);
M739VECV *fn_1_31428(M739VECV *v, s16 del);
void fn_1_314B4(M739VECV *v);
M739TRACKNODE *__ct__13M739TrackNodeFsPc(M739TRACKNODE *n, s16 model, char *name);
SPRCACHE *fn_1_31578(SPRCACHE *m, s16 del);
M739TRACKNODE *fn_1_315FC(M739TRACKNODE *n, s16 del);
void fn_1_316F0(M739TRACKNODE *n, MtxPtr target);
void fn_1_3177C(M739TRACKNODE *n, MtxPtr target);
void fn_1_3182C(M739TRACKNODE *n);
void fn_1_31894(M739TRACKNODE *n);
SPRCACHE *fn_1_31968(SPRCACHE *m, s16 del);
M739ATTNODE **fn_1_319E4(M739ATTNODE **out, M739ATTMAP *m, MtxPtr *key);
void fn_1_31AE8(SPRCACHE *m, SPRNODE *n);
void *fn_1_31F48(u8 *p);
void *fn_1_31F50(void *a);
void fn_1_31F54(RMAP *s, RNODE **it);
M739ATTINS *fn_1_32090(M739ATTINS *out, M739ATTMAP *m, M739ATTPAIR *pair);
void fn_1_321DC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_3221C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
M739STRING *fn_1_32384(M739STRING *s, s16 del);
M739STRING *fn_1_32460(M739STRING *s, char *str, void *alloc);
void fn_1_32508(M739STRING *s, char *first, char *last, void *alloc, u8 *a);
void fn_1_3267C(void *a);
void fn_1_32680(void *a);
void fn_1_32684(void *unused, void *p, s32 n);
void fn_1_326AC(void *a, void *b);
void fn_1_326B0(M739MT *r, u32 seed);
void fn_1_32724(M739MT *r, u32 *key, u32 len);
u32 fn_1_328E8(M739MT *r);
u32 fn_1_32A74(M739MT *r);
f32 fn_1_32C0C(M739MT *r);
f32 fn_1_32DD0(M739MT *r);
f32 fn_1_32F94(M739MT *r);
f64 fn_1_33168(M739MT *r);
f32 fn_1_334E0(M739MT *r);
void *fn_1_336B0(void *p, s32 slot, s32 arg);
void *fn_1_33718(void *p, s16 del);
void fn_1_33770(M739CHROBJ *o, s32 slot);
s32 fn_1_33778(void *p);
s32 fn_1_337E0(s32 *p);
s32 fn_1_337FC(s32 *p);
s32 fn_1_33818(s32 *p);
s32 fn_1_33844(s32 *p);
void fn_1_33860(s32 *self, s32 type, s32 time);
s32 fn_1_33930(void);
M739VEC *fn_1_33AE8(M739VEC *thisP, s16 del);
M739VEC *fn_1_33B7C(M739VEC *thisP, s16 del);
u16 fn_1_33C08(M739CHROBJ *o);
s32 fn_1_33CB8(M739CHROBJ *o);
u16 fn_1_33D68(M739CHROBJ *o);
f32 fn_1_33E18(M739CHROBJ *o);
f32 fn_1_33EE0(M739CHROBJ *o);
f32 fn_1_33FA8(M739CHROBJ *o);
f32 fn_1_34070(M739CHROBJ *o);
f32 fn_1_34138(M739CHROBJ *o);
f32 fn_1_34200(M739CHROBJ *o);
u8 fn_1_342C8(M739CHROBJ *o);
u8 fn_1_34374(M739CHROBJ *o);
u8 fn_1_34420(M739CHROBJ *o);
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
} M739CHR;

s32 fn_1_344CC(M739CHR *p);
s32 fn_1_34578(M739CHR *p);
f32 fn_1_34624(M739CHROBJ *o);
void fn_1_34674(u8 v);
void fn_1_34684(M739S16VEC *v, u32 n, u16 *valp);
void fn_1_34780(u32 seed);
u32 fn_1_347B0(void);
s32 fn_1_347D8(s32 n);
f32 fn_1_34834(void);
f32 fn_1_3485C(f32 x);
f32 fn_1_34894(f32 a, f32 b);
void fn_1_348E4(void);

/* Builds the game object and starts the object manager (1 object, priority 0x2000). */
void ObjectSetup(void)
{
    M739GAMEOBJ *g;
    M739GAMEOBJ *g2;

    g = __nw__FUl(sizeof(M739GAMEOBJ));
    if (g != 0) {
        g = fn_1_B24(g);
    }
    g2 = g;
    fn_1_2D700(&g2->base, 1, 0x2000);
}

#pragma dont_inline on
/* Static init (first unit): message timings in frames. */
void fn_1_60(void)
{
    lbl_1_bss_0 = fn_1_F4(2);
    lbl_1_bss_4 = fn_1_E0(3.5);
    lbl_1_bss_8 = fn_1_E0(3.5);
}

/* Seconds, minutes -> frames. */
f64 fn_1_E0(f64 sec)
{
    return 60.0 * sec;
}

s32 fn_1_F4(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline off

/* World constructor: registry, camera, models, the four lanes, the three decoration models placed on a circle of
 * radius 500 (their positions also go to bss_C8, and scaled to radius 550 to bss_E0), and the lane point tables. */
/* vector<Vec>::end(). */
static inline Vec *M739SVecEnd(M739SVEC *v)
{
    return (Vec *)v->data + v->count;
}

M739WORLD *fn_1_FC(M739WORLD *w)
{
    s32 i;
    s32 j;
    f32 r;
    f32 angle;
    f32 s;
    f32 c;
    f32 scale;

    fn_1_297B4(&w->reg);
    fn_1_EAA8(&w->cam);
    fn_1_1E4B0(&w->camMotion, 0x750003, 1);
    __ct__12M739ModelObjFl(&w->stage, 0x750000);
    __ct__12M739ModelObjFl(&w->trackA, 0x750001);
    __ct__12M739ModelObjFl(&w->trackB, 0x750002);
    __ct__12M739ModelObjFl(&w->deco[0], 0x75000C);
    __ct__12M739ModelObjFl(&w->deco[1], 0x75000B);
    __ct__12M739ModelObjFl(&w->deco[2], 0x75000D);
    fn_1_1563C(&w->lanes[0], 6, -500.0f, 600.0f, 180.0f);
    fn_1_1563C(&w->lanes[1], 6, 500.0f, 600.0f, 180.0f);
    fn_1_1563C(&w->lanes[2], 3, -480.0f, -650.0f, 80.0f);
    fn_1_1563C(&w->lanes[3], 3, 540.0f, -680.0f, 80.0f);
    fn_1_4444(&w->animA, 0.0f, 0);
    fn_1_4444(&w->animB, 0.0f, 0);
    fn_1_17FD8(0);
    fn_1_2EE20(&w->stage, 0xC0000001);
    fn_1_302F8(&w->trackA);
    fn_1_302F8(&w->trackB);
    fn_1_2F9A0(&w->trackA);
    fn_1_2F9A0(&w->trackB);
    fn_1_2F878(&w->deco[0]);
    fn_1_2F878(&w->deco[1]);
    fn_1_2F878(&w->deco[2]);
    {
        M739MODEL *deco[3] = { 0 };

        deco[0] = &w->deco[0];
        deco[1] = &w->deco[1];
        deco[2] = &w->deco[2];
        for (i = 0; i < 3; i++) {
            angle = (2.0 * M_PI * i) / 3.0;
            r = 500.0f;
            s = r * sin(angle);
            c = r * cos(angle);
            {
                Vec pos = { 0.0f, 0.0f, 0.0f };

                pos.x = s;
                pos.z = -c;
                fn_1_2EF40(deco[i], &pos);
                fn_1_4980(&lbl_1_bss_C8, M739SVecEnd(&lbl_1_bss_C8), 1, &pos);
                scale = 550.0 / r;
                PSVECScale(&pos, &pos, scale);
                fn_1_4980(&lbl_1_bss_E0, M739SVecEnd(&lbl_1_bss_E0), 1, &pos);
            }
        }
    }
    for (j = 0; j < 4; j++) {
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        f32 x2;
        f32 y2;
        f32 x3;
        f32 y3;

        y0 = lbl_1_rodata_40[j][1];
        x0 = lbl_1_rodata_40[j][0];
        lbl_1_bss_148[0][j][0] = x0;
        lbl_1_bss_148[0][j][1] = y0;
        y1 = lbl_1_rodata_40[j][1];
        x1 = -lbl_1_rodata_40[j][0];
        /* MATCH HACK */
        ((M739P2 *)lbl_1_bss_148[1])[j].x = x1;
        ((M739P2 *)lbl_1_bss_148[1])[j].z = y1;
        y2 = lbl_1_rodata_60[j][1];
        x2 = lbl_1_rodata_60[j][0];
        lbl_1_bss_188[0][j][0] = x2;
        lbl_1_bss_188[0][j][1] = y2;
        y3 = lbl_1_rodata_60[j][1];
        x3 = -lbl_1_rodata_60[j][0];
        ((M739P2 *)lbl_1_bss_188[1])[j].x = x3;
        ((M739P2 *)lbl_1_bss_188[1])[j].z = y3;
    }
    lbl_1_bss_128[0] = lbl_1_bss_148[0][0];
    lbl_1_bss_128[1] = lbl_1_bss_148[1][0];
    lbl_1_bss_130[0] = lbl_1_bss_188[0][0];
    lbl_1_bss_130[1] = lbl_1_bss_188[1][0];
    fn_1_1E5D8(&w->camMotion, 1);
    fn_1_2EE20(&w->trackA, 0x40000002);
    fn_1_2EE20(&w->trackB, 0x40000002);
    fn_1_4488(&w->animA, 0.0f, 180.0f, fn_1_E0(3.0));
    fn_1_4488(&w->animB, 0.0f, 180.0f, fn_1_E0(3.0));
    return w;
}

void *fn_1_7AC(M739MODEL *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2EDD8((void *)p, -1);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

static inline s16 M739ModelId(const M739MODEL *m)
{
    return m->id;
}

#pragma cplusplus on
static inline s32 *&M739LogBuf(M739VEC &v)
{
    return (s32 *&)v.data;
}
/* end() of an int vector */
static inline s32 *M739LogEnd(M739VEC &v)
{
    return M739LogBuf(v) + v.count;
}

/* Creates the twelve track nodes ("tracknull01..06" on track A, "07..12" on track B), queues them per team and
 * collects them in bss_B0. */
/* C++ view of M739TRACKNODE; the constructor is the C function __ct__13M739TrackNodeFsPc below. */
struct M739TrackNode {
    M739TRACKNODE node;

    M739TrackNode(s16 model, char *name);
};

/* vector push_back of a track node pointer. */
static inline void NodePush(M739VEC *v, void *const &node)
{
    fn_1_45C8((M751INTVEC *)v, M739LogEnd(*v), 1, (s32 *)&node);
}
/* deque push_back of a track node pointer. */
static inline void NodeDequePush(M739DEQUE *d, M739TrackNode *const &node)
{
    fn_1_5328(d, (void **)&node);
}

extern "C" void fn_1_80C(M739WORLD *w)
{
    char name[0x20];
    s32 i;

    for (i = 0; i < 6; i++) {
        sprintf(name, lbl_1_data_0, i + 1);
        // MATCH HACK
        NodeDequePush(&lbl_1_bss_60, new M739TrackNode(M739ModelId((M739MODEL *)&w->trackA), name));
        sprintf(name, lbl_1_data_0, i + 7);
        NodeDequePush(&lbl_1_bss_88, new M739TrackNode(M739ModelId((M739MODEL *)&w->trackB), name));
        NodePush(&lbl_1_bss_B0, DequeBack(&lbl_1_bss_60));
        NodePush(&lbl_1_bss_B0, DequeBack(&lbl_1_bss_88));
    }
}

#pragma cplusplus reset

/* World update: every track node, then the two track motions. */
#pragma cplusplus on
namespace __fn_1_A90 {
static inline s32 Count(M739VEC *v)
{
    return v->count;
}
/* track node i of bss_B0 */
static inline M739TRACKNODE *&At(M739VEC *v, s32 i)
{
    return ((M739TRACKNODE **)v->data)[i];
}
}
extern "C" void fn_1_A90(M739WORLD *w)
{
    s32 n = __fn_1_A90::Count(&lbl_1_bss_B0);
    s32 i;

    for (i = 0; i < n; i++) {
        M739TRACKNODE *&node = __fn_1_A90::At(&lbl_1_bss_B0, i);

        fn_1_31894(node);
    }
    fn_1_2FCD4(&w->trackA, fn_1_44BC(&w->animA));
    fn_1_2FCD4(&w->trackB, fn_1_44BC(&w->animB));
}
#pragma cplusplus reset

/* Game constructor: shell, script thread (32 KB stack), phase listener, world, timer. */
M739GAMEOBJ *fn_1_B24(M739GAMEOBJ *g)
{
    M739WORLD *w;
    M739WORLD *w2;

    fn_1_2D574(&g->base);
    fn_1_38140(&g->thread, 0x8000);
    fn_1_24DC8(&g->listener);
    g->base.vt = (M739GAMEVT *)lbl_1_data_28;
    g->thread.vt = lbl_1_data_28 + 6;
    g->listener = lbl_1_data_28 + 10;
    fn_1_4444(&g->tween36C, 0.0f, 0);
    fn_1_4444(&g->tween380, 0.0f, 0);
    w = __nw__FUl(sizeof(M739WORLD));
    if (w != 0) {
        w = fn_1_FC(w);
    }
    w2 = w;
    g->world = w2;
    fn_1_387E8(&g->timer, 0);
    lbl_1_bss_50 = 0.0f;
    lbl_1_bss_144 = 0;
    lbl_1_bss_140 = 0;
    fn_1_1A928();
    return g;
}

/* Game destructor. */
M739GAMEOBJ *fn_1_C4C(M739GAMEOBJ *g, s16 del)
{
    M739WORLD *w;

    if (g != 0) {
        g->base.vt = (M739GAMEVT *)lbl_1_data_28;
        g->thread.vt = lbl_1_data_28 + 6;
        g->listener = lbl_1_data_28 + 10;
        fn_1_1A9A8();
        fn_1_38880(&g->timer, -1);
        if (&g->world != 0) {
            w = g->world;
            if (w != 0) {
                fn_1_15C2C(&w->lanes[3], -1);
                fn_1_15C2C(&w->lanes[2], -1);
                fn_1_15C2C(&w->lanes[1], -1);
                fn_1_15C2C(&w->lanes[0], -1);
                MODEL_DTOR(&w->deco[2]);
                MODEL_DTOR(&w->deco[1]);
                MODEL_DTOR(&w->deco[0]);
                MODEL_DTOR(&w->trackB);
                MODEL_DTOR(&w->trackA);
                MODEL_DTOR(&w->stage);
                fn_1_1E548(&w->camMotion, -1);
                fn_1_EB7C(&w->cam, -1);
                fn_1_298C4(&w->reg, -1);
                fn_1_1BACC(w);
            }
        }
        fn_1_24DE4(&g->listener, 0);
        fn_1_381BC(&g->thread, 0);
        fn_1_2D5F8(&g->base, 0);
        if (del > 0) {
            fn_1_1BACC(g);
        }
    }
    return g;
}

/* Game setup: RNG seed, lights and shadow, the four racers (pairs are partners), the two goals, then the lane
 * items: 20 per lane on three paths, the first five items of each lane flagged
 * (golden). */
#pragma cplusplus on
namespace __fn_1_E4C {
static inline M739WORLD *World(M739GAMEOBJ *g)
{
    return g->world;
}
static inline void SetPartner(M739RACER *r, M739RACER *partner)
{
    RACER_PARTNER(r) = partner;
}
static inline void VecCopy(Vec *d, const Vec &s)
{
    d->x = s.x;
    d->y = s.y;
    d->z = s.z;
}
static inline void InitPath(M739SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void ConstructPath(M739SVEC *v)
{
    M739SVEC *self = v; // MATCH HACK

    InitPath(self);
}
static inline Vec *&PathData(M739SVEC *v)
{
    return (Vec *&)v->data;
}
static inline Vec &PathAt(M739SVEC *v, s32 i)
{
    return PathData(v)[i];
}
extern "C" void fn_1_E4C(M739GAMEOBJ *g)
{
    Vec lightDir;
    Vec lightPos;
    GXColor lightCol;
    M739CHROBJ *ch;

    fn_1_3045C();
    fn_1_34780(OSGetTick());
    fn_1_2F224(&World(g)->stage, 1);
    fn_1_2F2D8(&World(g)->stage, 0);
    fn_1_2F9A0(&World(g)->stage);
    Hu3DGLightParamGet(0, &lightPos, &lightDir, &lightCol);
    {
        struct M739Shadow_s *sh = (struct M739Shadow_s *)__nw__FUl(0x1C4);

        if (sh != 0) {
            sh = fn_1_35700(sh, 1, &lightDir, 5.0f);
        }
        lbl_1_bss_24 = sh;
    }
    fn_1_35AC0(lbl_1_bss_24, 0x20, 0x20, 0x30, 0x64);
    fn_1_359D4(lbl_1_bss_24, 1);
    CharEffectLayerSet(2);
    fn_1_AD2C();
    fn_1_16E58(lbl_1_bss_40);
    for (s32 i = 0; i < 4; i++) {
        M739CHROBJ *p = (M739CHROBJ *)__nw__FUl(0x18);

        if (p != 0) {
            p = (M739CHROBJ *)fn_1_336B0(p, lbl_1_bss_40[i], 2);
        }
        ch = p;
        Vec pos;

        fn_1_2F878((M739MODEL *)&ch->ch);
        fn_1_2F1B4((M739MODEL *)&ch->ch, 1);
        f32 unused = 130.0f;
        pos.x = lbl_1_rodata_C8[i][0];
        pos.y = 0.0f;
        pos.z = lbl_1_rodata_C8[i][1];
        fn_1_2EF40((M739MODEL *)&ch->ch, &pos);
        M739RACER *racer = (M739RACER *)__nw__FUl(0x128);

        if (racer != 0) {
            racer = fn_1_6654(racer, ch);
        }
        lbl_1_bss_28[i] = racer;
    }
    SetPartner(lbl_1_bss_28[0], lbl_1_bss_28[1]);
    SetPartner(lbl_1_bss_28[1], lbl_1_bss_28[0]);
    SetPartner(lbl_1_bss_28[2], lbl_1_bss_28[3]);
    SetPartner(lbl_1_bss_28[3], lbl_1_bss_28[2]);
    {
        M739GOAL *goal = (M739GOAL *)__nw__FUl(0x80);

        if (goal != 0) {
            goal = fn_1_15150(goal, 0);
        }
        lbl_1_bss_38[0] = goal;
    }
    {
        M739GOAL *goal = (M739GOAL *)__nw__FUl(0x80);

        if (goal != 0) {
            goal = fn_1_15150(goal, 1);
        }
        lbl_1_bss_38[1] = goal;
    }
    {
        static const Vec zero = { 0.0f, 0.0f, 0.0f };
        Vec goalPos = zero;

        goalPos.x = -350.0f;
        goalPos.y = 50.0f;
        goalPos.z = -600.0f;
        VecCopy(&lbl_1_bss_38[0]->head.pos, goalPos);
        goalPos.x *= -1.0f;
        VecCopy(&lbl_1_bss_38[1]->head.pos, goalPos);
    }
    fn_1_155E4(lbl_1_bss_38[0], &World(g)->trackA, lbl_1_data_E);
    fn_1_155E4(lbl_1_bss_38[1], &World(g)->trackB, lbl_1_data_1A);
    M739SVEC path0;
    ConstructPath(&path0);
    M739SVEC path1;
    ConstructPath(&path1);
    M739SVEC path2;
    ConstructPath(&path2);
    fn_1_115A8(0, &path0, 20, 80.0f);
    fn_1_115A8(1, &path1, 20, 80.0f);
    fn_1_115A8(2, &path2, 20, 80.0f);
    for (s32 j = 0; j < 20; j++) {
        bool flag = j < 5;
        M739ITEMH ih2;
        M739ITEMH ih1;
        M739ITEMH ih0;

        fn_1_F540(&ih2, 2, &PathAt(&path0, j), flag);
        fn_1_F540(&ih1, 1, &PathAt(&path1, j), flag);
        fn_1_F540(&ih0, 0, &PathAt(&path2, j), flag);
    }
    fn_1_4F30((M739VECV *)&path2, 0);
    fn_1_4F30((M739VECV *)&path1, 0);
    fn_1_4F30((M739VECV *)&path0, 0);
}
}
#pragma cplusplus reset

void *fn_1_13F8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_4F30(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* Destroys the vector p (its buffer), frees p itself when del > 0; returns p (0 stays 0). */
void *fn_1_1458(void *p, s16 del)
{
    if (p != 0) {
        fn_1_4F30(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* Empty virtual slots. */

void fn_1_14B0(void) { }

static inline M739WORLD *M739GameWorld(M739GAMEOBJ *g)
{
    return g->world;
}

/* Game update (once per frame): resume the script, run the engine and listeners, advance the clock. */
void fn_1_14B4(M739GAMEOBJ *g)
{
    fn_1_38268(&g->thread, 0);
    fn_1_24874();
    fn_1_29D78();
    fn_1_1043C();
    fn_1_2D30C();
    lbl_1_bss_50 = fn_1_459C(++lbl_1_bss_144);
    fn_1_A90(M739GameWorld(g));
}

/* Game script (runs on the game thread, one yield per frame):
 * intro 4 s (sound 0x620 after 2 s), create the track nodes, ready phase, BGM, 2 s wait, start message,
 * 45 s timer, play until the timer ends or a team finishes, finish message, winners, result jingle, exit. */
#pragma cplusplus on
extern "C" void fn_1_15C4(M739GAMEOBJ *g)
{
    f32 until;
    f32 until2;
    f32 until3;
    s32 bgm;
    s32 i;
    bool drawn;
    u8 doneA;
    u8 doneB;
    u8 timeUp;

    fn_1_2D1E8(0);
    fn_1_2DE90();
    fn_1_17EF8(0x61F);
    until = 4.0f + lbl_1_bss_50;
    while (lbl_1_bss_50 < until) {
        if (!lbl_1_bss_1C8 && lbl_1_bss_50 > 2.0) {
            lbl_1_bss_1C8 = 1;
            fn_1_17EF8(0x620);
        }
        fn_1_382EC(&g->thread, 0);
    }
    fn_1_80C(M739GameWorld(g));
    fn_1_2D1E8(1);
    fn_1_2DAF4();
    bgm = HuAudSStreamPlay(0x33);
    for (i = 0; i < fn_1_E0(2.0); i++) {
        fn_1_382EC(&g->thread, 0);
    }
    while (!fn_1_2DBB4()) {
        fn_1_382EC(&g->thread, 0);
    }
    fn_1_388D4(&g->timer, fn_1_F4(45), 0, 0);
    fn_1_3898C(&g->timer, 1, 1);
    fn_1_38A7C(&g->timer, 1);
    fn_1_DE54();
    drawn = 0;
    doneA = 0;
    doneB = 0;
    timeUp = 0;
    fn_1_2D1E8(2);
    lbl_1_bss_140 = 1;
    while (1) {
        if (fn_1_38BC8(&g->timer)) {
            timeUp = 1;
            break;
        }
        doneA = fn_1_E6DC(0);
        doneB = fn_1_E6DC(1);
        if (doneA || doneB) {
            break;
        }
        fn_1_382EC(&g->thread, 0);
    }
    lbl_1_bss_140 = 0;
    fn_1_2D1E8(3);
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_2DB54();
    fn_1_F238();
    fn_1_38B30(&g->timer);
    fn_1_7024(lbl_1_bss_28[0]);
    fn_1_7024(lbl_1_bss_28[1]);
    fn_1_7024(lbl_1_bss_28[2]);
    fn_1_7024(lbl_1_bss_28[3]);
    until2 = 3.0f + lbl_1_bss_50;
    while (lbl_1_bss_50 < until2) {
        fn_1_382EC(&g->thread, 0);
    }
    if (timeUp) {
        doneA = fn_1_E6DC(0);
        doneB = fn_1_E6DC(1);
    }
    drawn = !doneA && !doneB;
    if (doneA) {
        fn_1_2DA0C(lbl_1_bss_40[0]);
        fn_1_2DA0C(lbl_1_bss_40[1]);
        fn_1_4488(&M739GameWorld(g)->animA, 240.0f, 360.0f, fn_1_45B4(2.0f));
        fn_1_17EF8(0x629);
    }
    if (doneB) {
        fn_1_2DA0C(lbl_1_bss_40[2]);
        fn_1_2DA0C(lbl_1_bss_40[3]);
        fn_1_4488(&M739GameWorld(g)->animB, 240.0f, 360.0f, fn_1_45B4(2.0f));
        fn_1_17EF8(0x62A);
    }
    fn_1_6FC0(lbl_1_bss_28[0], doneA);
    fn_1_6FC0(lbl_1_bss_28[1], doneA);
    fn_1_6FC0(lbl_1_bss_28[2], doneB);
    fn_1_6FC0(lbl_1_bss_28[3], doneB);
    if (doneA) {
        fn_1_1550C(lbl_1_bss_38[0]);
    } else {
        fn_1_15578(lbl_1_bss_38[0]);
    }
    if (doneB) {
        fn_1_1550C(lbl_1_bss_38[1]);
    } else {
        fn_1_15578(lbl_1_bss_38[1]);
    }
    fn_1_2D1E8(4);
    HuAudJinglePlay(drawn ? 0x6A : 0x68);
    fn_1_2DC30();
    until3 = 3.0f + lbl_1_bss_50;
    while (lbl_1_bss_50 < until3) {
        fn_1_382EC(&g->thread, 0);
    }
    while (!fn_1_2DBB4()) {
        fn_1_382EC(&g->thread, 0);
    }
    fn_1_2DEE8();
    while (1) {
        fn_1_382EC(&g->thread, -1);
    }
}
#pragma cplusplus reset

void fn_1_1DA8(void)
{
    fn_1_2D37C();
}

/* Deleting destructor of the world holder (the game's world pointer). */
M739WORLD **fn_1_1DC8(M739WORLD **h, s16 del)
{
    M739WORLD *w;

    if (h != 0) {
        w = *h;
        if (w != 0) {
            fn_1_15C2C(&w->lanes[3], -1);
            fn_1_15C2C(&w->lanes[2], -1);
            fn_1_15C2C(&w->lanes[1], -1);
            fn_1_15C2C(&w->lanes[0], -1);
            MODEL_DTOR(&w->deco[2]);
            MODEL_DTOR(&w->deco[1]);
            MODEL_DTOR(&w->deco[0]);
            MODEL_DTOR(&w->trackB);
            MODEL_DTOR(&w->trackA);
            MODEL_DTOR(&w->stage);
            fn_1_1E548(&w->camMotion, -1);
            fn_1_EB7C(&w->cam, -1);
            fn_1_298C4(&w->reg, -1);
            fn_1_1BACC(w);
        }
        if (del > 0) {
            fn_1_1BACC(h);
        }
    }
    return h;
}

/* cdeque::operator[]: slot of logical index i. */
#pragma dont_inline on
void **fn_1_1F5C(M739CDEQUE *d, u32 i)
{
    i += d->start;
    if (i >= d->cap) {
        i -= d->cap;
    }
    return d->data + i;
}
#pragma dont_inline reset

static void **M739CdqAt(M739CDEQUE *d, u32 i) // MATCH HACK
{
    i += d->start;
    if (i >= d->cap) {
        i -= d->cap;
    }
    return d->data + i;
}

/* cdeque::pop_front. */
void fn_1_1F88(M739CDEQUE *d)
{
    d->size--;
    d->start++;
    if (d->start >= d->cap) {
        d->start -= d->cap;
    }
}

/* cdeque::reserve(n): reallocates and unrolls the ring so it starts at slot 0. */
#pragma dont_inline off
#pragma cplusplus on
class M739CdqIt {
public:
    M739CdqIt() {}
    M739CdqIt(M739CDEQUE *d, u32 i, void **p) : dq(d), idx(i), ptr(p) {}
    void *&slot() const { return *ptr; }
    /* untyped position; the deque casts it back, which costs the extra temp the target shows */
    void *raw() const { return ptr; }
    void *&operator*() const { return *(void **)raw(); }
    M739CdqIt &operator++()
    {
        idx++;
        if (++ptr == dq->data + dq->cap) {
            ptr = dq->data;
        }
        return *this;
    }
    void dec()
    {
        idx--;
        if (ptr == dq->data) {
            ptr = dq->data + dq->cap;
        }
        ptr--;
    }
    M739CdqIt &operator--()
    {
        dec();
        return *this;
    }
    M739CdqIt &prev()
    {
        idx--;
        if (ptr == dq->data) {
            ptr = dq->data + dq->cap;
        }
        ptr--;
        return *this;
    }
    bool operator!=(const M739CdqIt &o) const { return idx != o.idx; }
    bool operator==(const M739CdqIt &o) const { return idx == o.idx; }
    friend u32 operator-(const M739CdqIt &x, const M739CdqIt &y) { return x.idx - y.idx; }
    void add(u32 n)
    {
        u32 cap;
        u32 j;

        idx += n;
        cap = dq->cap;
        j = dq->start + idx;
        if (j >= cap) {
            j -= cap;
        }
        ptr = dq->data + j;
    }
    M739CdqIt &operator+=(u32 n)
    {
        add(n);
        return *this;
    }
    M739CdqIt operator+(u32 n) const { return M739CdqIt(*this) += n; }
    M739CdqIt &advance(u32 n)
    {
        u32 cap;
        u32 j;

        idx += n;
        cap = dq->cap;
        j = dq->start + idx;
        if (j >= cap) {
            j -= cap;
        }
        ptr = dq->data + j;
        return *this;
    }
    M739CdqIt plus(u32 n) const
    {
        M739CdqIt tmp(*this);

        return tmp.advance(n);
    }
    /* 0x0 */ M739CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
};

/* cdeque end(): the slot after the last element wraps around the buffer. */
static M739CdqIt M739CdqEnd(M739CDEQUE *d)
{
    u32 j = d->start + d->size;

    if (j < d->cap) {
        return M739CdqIt(d, d->size, d->data + j);
    }
    return M739CdqIt(d, d->size, d->data + (j - d->cap));
}

/* cdeque begin() as a plain constructor temporary. */
static M739CdqIt M739CdqBeginT(M739CDEQUE *d)
{
    return M739CdqIt(d, 0, d->data + d->start);
}

static u32 M739CdqSize(M739CDEQUE *d)
{
    return d->size;
}

/* std::copy into raw storage. */
static void **M739CdqCopy(M739CdqIt first, M739CdqIt last, void **dst)
{
    for (; first.idx != last.idx; ++first, dst++) {
        *dst = first.slot();
    }
    return dst;
}

static void M739CdqDealloc(void **p)
{
    fn_1_1BACC(p);
}

static inline void M739CdqFreeBuf(M739CDEQUE *d)
{
    if (d->data != 0) {
        M739CdqDealloc(d->data);
    }
}
static u32 M739CdqCapacity(M739CDEQUE *d)
{
    return d->cap;
}

static void **M739CdqAlloc(u32 n)
{
    void **p = (void **)__nw__FUl(n * sizeof(void *));

    if (p == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    return p;
}

/* cdeque reserve(n). */
extern "C" void fn_1_1FC4(M739CDEQUE *d, u32 n)
{
    void **buf;

    if (n > fn_1_410C(d)) {
        fprintf(&__files[2], "cdeque::reserve length error\n");
        fn_800F6464();
    }
    if (n > M739CdqCapacity(d)) {
        buf = M739CdqAlloc(n);
        if (d->data != 0) {
            M739CdqCopy(M739CdqBeginT(d), M739CdqEnd(d), buf);
            if (d->data != 0) {
                M739CdqDealloc(d->data);
            }
        }
        d->cap = n;
        d->data = buf;
        d->start = 0;
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* cdeque::resize(n, value). */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_28EC {
extern "C" void fn_1_2DE0(M739CDEQUE *d, M739CdqIt pos, u32 n, void *const &value);
extern "C" M739CdqIt fn_1_28EC(M739CDEQUE *d, M739CdqIt first, M739CdqIt last);
/* cdeque resize(n, value). */
extern "C" void fn_1_21E8(M739CDEQUE *d, u32 n, void *value)
{
    if (n > M739CdqSize(d)) {
        fn_1_2DE0(d, M739CdqEnd(d), n - M739CdqSize(d), value);
    } else if (n < M739CdqSize(d)) {
        fn_1_28EC(d, M739CdqBeginT(d).plus(n), M739CdqEnd(d));
    }
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* cdeque destructor. */
M739CDEQUE *fn_1_2474(M739CDEQUE *d, s16 del)
{
    if (d != 0) {
        if (d->data != 0) {
            void *p = d->data;

            fn_1_1BACC(p);
        }
        if (del > 0) {
            fn_1_1BACC(d);
        }
    }
    return d;
}

/* cdeque::assign(first, last) from another cdeque's iterator range; unrolls to slot 0. */
#pragma cplusplus on
class M739It4Pos {
public:
    M739It4Pos(const M739CDEQUEIT &x) : dq(x.dq), idx(x.idx), ptr(x.ptr) {}
    M739It4Pos(const M739CdqIt &x) : dq(x.dq), idx(x.idx), ptr(x.ptr) {}
    /* 0x0 */ M739CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
};
class M739It4Base : public M739It4Pos {
public:
    M739It4Base(const M739CDEQUEIT &x) : M739It4Pos(x) {}
    M739It4Base(const M739CdqIt &x) : M739It4Pos(x) {}
};
class M739It4 : public M739It4Base {
public:
    M739It4(const M739CDEQUEIT &x) : M739It4Base(x) {}
    M739It4(const M739CdqIt &x) : M739It4Base(x) {}
    void *cur() const { return ptr; }
    void *&ref() const { return *(void **)cur(); }
    void *operator*() const { return ref(); }
    M739It4 &operator++()
    {
        idx++;
        if (++ptr == dq->data + dq->cap) {
            ptr = dq->data;
        }
        return *this;
    }
    bool operator==(const M739It4 &o) const { return idx == o.idx; }
    bool operator!=(const M739It4 &o) const { return !(*this == o); }
    friend u32 operator-(const M739It4 &x, const M739It4 &y) { return x.idx - y.idx; }
    /* 0xC */ u32 pad;
};
struct M739InputTag {
};
struct M739ForwardTag : M739InputTag {
};
struct M739BidirTag : M739ForwardTag {
};
struct M739RandomTag : M739BidirTag {
};
static inline u32 M739It4DistanceTag(M739It4 first, M739It4 last, M739RandomTag tag)
{
    return last - first;
}
static inline u32 M739It4Distance(M739It4 first, M739It4 last)
{
    return M739It4DistanceTag(first, last, M739RandomTag());
}
static inline void **M739It4Copy(M739It4 first, M739It4 last, void **dst)
{
    for (; first != last; ++first, ++dst) {
        *dst = *first;
    }
    return dst;
}
static inline const u32 &M739Min(const u32 &a, const u32 &b)
{
    return b < a ? b : a;
}
struct M739ALLOC {
    M739ALLOC() {}
    u32 max_size() const { return 0x3FFFFFFF; }
};
static u32 M739CdqAllocMax()
{
    return M739ALLOC().max_size();
}
static u32 M739CdqMaxSize(M739CDEQUE *d)
{
    u32 a = M739CdqAllocMax();
    u32 b = 0x7FFFFFFF;

    return M739Min(a, b);
}

namespace __fn_1_24E0 {
extern "C" void fn_1_24E0(M739CDEQUE *d, M739It4 first, M739It4 last, M739RandomTag tag)
{
    u32 n = M739It4Distance(first, last);

    if (n > M739CdqMaxSize(d)) {
        fprintf(&__files[2], "cdeque::assign length error\n");
        fn_800F6464();
    }
    if (n <= M739CdqCapacity(d)) {
        M739It4Copy(first, last, d->data);
        d->start = 0;
        d->size = n;
    } else {
        void **old = d->data;
        d->data = M739CdqAlloc(n);
        M739It4Copy(first, last, d->data);
        if (old != 0) {
            fn_1_1BACC(old);
        }
        d->cap = n;
        d->size = n;
        d->start = 0;
    }
}
}
#pragma cplusplus reset

/* cdeque::swap. */
void fn_1_2878(M739CDEQUE *a, M739CDEQUE *b)
{
    volatile u32 t;
    u32 t1;
    u32 t2;
    void **t3;

    if (a != b) {
        t = a->cap;
        a->cap = b->cap;
        b->cap = t;
        t1 = a->size;
        a->size = b->size;
        b->size = t1;
        t2 = a->start;
        a->start = b->start;
        b->start = t2;
        t3 = a->data;
        a->data = b->data;
        b->data = t3;
    }
}

/* cdeque::erase(first, last): closes the gap from the shorter side; returns an iterator at first. */
static M739CDEQUEIT CDequeMk(M739CDEQUE *d, u32 idx, void **ptr)
{
    M739CDEQUEIT t;

    t.dq = d;
    t.idx = idx;
    t.ptr = ptr;
    return t;
}

#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_28EC {
/* std::copy_backward and std::copy over cdeque iterators. */
static inline M739CdqIt M739CdqCopyBackIt(M739CdqIt first, M739CdqIt last, M739CdqIt result)
{
    while (last != first) {
        result.prev().slot() = last.prev().slot();
    }
    return result;
}
static inline M739CdqIt M739CdqCopyIt(M739CdqIt first, M739CdqIt last, M739CdqIt result)
{
    for (; first != last; ++first, ++result) {
        result.slot() = first.slot();
    }
    return result;
}

/* cdeque erase(first, last): moves the shorter side over the hole. */
extern "C" M739CdqIt fn_1_28EC(M739CDEQUE *d, M739CdqIt first, M739CdqIt last)
{
    if (first == last) {
        return first;
    }
    u32 before = first - M739CdqBeginT(d);
    u32 after = M739CdqEnd(d) - last;
    u32 n = last - first;
    if (before < after) {
        if (before != 0) {
            M739CdqCopyBackIt(M739CdqBeginT(d), first, last);
        }
        d->start += n;
        if (d->start >= d->cap) {
            d->start -= d->cap;
        }
    } else if (after != 0) {
        M739CdqCopyIt(last, M739CdqEnd(d), first);
    }
    d->size -= n;
    return first;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* cdeque::max_size. */
static u32 CDequeMax(void)
{
    u32 a = 0x3FFFFFFF;
    u32 b = 0x7FFFFFFF;
    u32 *p;

    if (b < a) {
        p = &b;
    } else {
        p = &a;
    }
    return *p;
}

/* cdeque::insert(pos, n, value): shifts the shorter side when there is room, otherwise reallocates (capacity at
 * least 1, doubled until it fits) and rebuilds the ring from slot 0. */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_28EC {
static inline const u32 &M739Max(const u32 &a, const u32 &b)
{
    return a < b ? b : a;
}
/* Frees the ring buffer. */
static inline void M739CdqFreeData(M739CDEQUE *d)
{
    M739CdqDealloc(d->data);
}
/* std::fill_n over cdeque iterators and over raw storage. */
static inline void M739CdqFillIt(M739CdqIt first, u32 n, void *const &value)
{
    for (; n != 0; ++first, --n) {
        first.slot() = value;
    }
}
static inline void M739CdqFillRaw(void **first, u32 n, void *const &value)
{
    for (; n != 0; ++first, --n) {
        *first = value;
    }
}

/* cdeque::insert(pos, n, value): shifts the shorter side when there is room, otherwise reallocates (capacity at
 * least the default, doubled until it fits) and rebuilds the ring from slot 0. */
extern "C" void fn_1_2DE0(M739CDEQUE *d, M739CdqIt pos, u32 n, void *const &value)
{
    if (n == 0) {
        return;
    }
    u32 maxSz = M739CdqMaxSize(d);
    if (n > maxSz || d->size > maxSz - n) {
        fprintf(&__files[2], "cdeque::insert length error\n");
        fn_800F6464();
    }
    if (d->size + n <= M739CdqCapacity(d)) {
        u32 before = pos - M739CdqBeginT(d);
        u32 after = M739CdqEnd(d) - pos;
        if (before < after) {
            /* open the gap at the front */
            if (d->start >= n) {
                d->start -= n;
            } else {
                d->start = d->cap - (n - d->start);
            }
            if (before == 0) {
                M739CdqFillIt(M739CdqBeginT(d), n, value);
            } else {
                M739CdqIt b = M739CdqBeginT(d);
                M739CdqCopyIt(b.plus(n), b.plus(n + before), b);
                M739CdqFillIt(b.plus(before), n, value);
            }
        } else if (after == 0) {
            M739CdqFillIt(M739CdqEnd(d), n, value);
        } else {
            /* open the gap at the back */
            M739CdqCopyBackIt(pos, M739CdqEnd(d), M739CdqEnd(d).plus(n));
            M739CdqFillIt(pos, n, value);
        }
        d->size += n;
    } else {
        u32 newSize = d->size + n;
        u32 cap = M739Max(d->cap, lbl_1_data_E0);
        while (newSize > cap) {
            cap *= 2;
        }
        u32 before = pos - M739CdqBeginT(d);
        void **buf = M739CdqAlloc(cap);
        if (before != 0) {
            M739CdqCopy(M739CdqBeginT(d), pos, buf);
        }
        M739CdqFillRaw(buf + before, n, value);
        if (before < d->size) {
            M739CdqCopy(pos, M739CdqEnd(d), buf + before + n);
        }
        if (d->data != 0) {
            M739CdqFreeData(d);
        }
        d->data = buf;
        d->size = newSize;
        d->cap = cap;
        d->start = 0;
    }
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* cdeque::push_back(value): grows to max(cap, 1) doubled when full. */
#pragma cplusplus on
namespace __fn_1_3DB4 {
extern "C" void fn_1_3DB4(M739CDEQUE *d, void **value)
{
    if (d->size == M739CdqMaxSize(d)) {
        fprintf(&__files[2], "cdeque::push_back length error\n");
        fn_800F6464();
    }
    if (d->size < M739CdqCapacity(d)) {
        *M739CdqAt(d, d->size) = *value;
        d->size++;
    } else {
        u32 newSize = d->size + 1;
        u32 cap = __fn_1_28EC::M739Max(d->cap, lbl_1_data_DC);

        if (newSize > cap) {
            cap *= 2;
        }
        u32 n = d->size; // MATCH HACK
        void **buf = M739CdqAlloc(cap);

        buf[d->size] = *value;
        if (d->size != 0) {
            M739CdqCopy(M739CdqBeginT(d), M739CdqEnd(d), buf);
        }
        if (d->data != 0) {
            __fn_1_28EC::M739CdqFreeData(d);
        }
        d->data = buf;
        d->size++;
        d->cap = cap;
        d->start = 0;
    }
}
}
#pragma cplusplus reset

/* cdeque::max_size: min(0x7FFFFFFF, 0x3FFFFFFF). */
u32 fn_1_410C(M739CDEQUE *d)
{
    u32 t = 0x3FFFFFFF;
    u32 a = t;
    u32 b = 0x7FFFFFFF;
    u32 *p;
    u32 *q;

    if (b < a) {
        p = &b;
    } else {
        p = &a;
    }
    q = p;
    return *q;
}

#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_416C {
struct Allocator {
    Allocator() {}
};
extern "C" M739DEQUE *fn_1_632C(M739DEQUE *d, const Allocator &a);
inline void Deallocate(void *p)
{
    fn_1_1BACC(p);
}
inline void FreeMap(M739CDEQUE *map)
{
    if (map->data != 0) {
        Deallocate(map->data);
    }
}
/* deque<T *> temporary: constructor and element destroy are out of line (fn_1_632C / 5BFC). */
struct NodeDeque {
    /* 0x00 */ u32 blockSize;
    /* 0x04 */ M739CDEQUE map;
    /* 0x14 */ u32 start;
    /* 0x18 */ u32 size;
    NodeDeque(const Allocator &a)
    {
        NodeDeque *self = this; // MATCH HACK

        fn_1_632C((M739DEQUE *)self, a);
    }
    ~NodeDeque()
    {
        fn_1_5BFC((M739DEQUE *)this);
        FreeMap(&map);
    }
};

/* Copy construction in place, through the base class as the original constructors nest. */
inline void DequeBaseCtor(M739DEQUE *d, NodeDeque &src)
{
    M739DEQUE *self = d;

    fn_1_5DF4(self, (M739DEQUE *)&src);
}
inline void DequeCtor(M739DEQUE *d, NodeDeque &src)
{
    DequeBaseCtor(d, src);
}

/* Any of the module's vectors: capacity, count, buffer. */
struct VecBase {
    /* 0x0 */ s32 capacity;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *buffer;
};
inline void VecCtor(VecBase *v)
{
    VecBase *self = v;

    self->capacity = 0;
    self->count = 0;
    self->buffer = 0;
}

/* Queues a global object's destructor. */
inline void RegisterGlobal(void *object, void *dtor, void **regmem)
{
    void *obj = object;

    fn_1_1B7FC(obj, dtor, regmem);
}
/* Arrays register with a null object: their destructor finds the array itself. */
inline void RegisterNull(void *dtor, void **regmem)
{
    RegisterGlobal(0, dtor, regmem);
}
inline void RegisterArray(void *dtor, void **regmem)
{
    RegisterNull(dtor, regmem);
}

/* Static init (second unit): message lengths, the two node deques, the node and point vectors. */
extern "C" void fn_1_416C(void)
{
    lbl_1_bss_18 = 120;
    lbl_1_bss_1C = 210;
    lbl_1_bss_20 = 210;
    {
        NodeDeque tmp((Allocator()));
        M739DEQUE *nodes = (M739DEQUE *)&lbl_1_bss_60;

        DequeCtor(nodes, tmp);
        RegisterGlobal(nodes, fn_1_5278, (void **)lbl_1_bss_54);
    }
    {
        NodeDeque tmp((Allocator()));
        M739DEQUE *nodes = (M739DEQUE *)&lbl_1_bss_88;

        DequeCtor(nodes, tmp);
        RegisterGlobal(nodes, fn_1_5278, (void **)lbl_1_bss_7C);
    }
    {
        VecBase *vec = (VecBase *)&lbl_1_bss_B0;

        VecCtor(vec);
        RegisterGlobal(vec, fn_1_50D4, (void **)lbl_1_bss_A4);
    }
    {
        VecBase *vec = (VecBase *)&lbl_1_bss_C8;

        VecCtor(vec);
        RegisterGlobal(vec, fn_1_13F8, (void **)lbl_1_bss_BC);
    }
    {
        VecBase *vec = (VecBase *)&lbl_1_bss_E0;

        VecCtor(vec);
        RegisterGlobal(vec, fn_1_13F8, (void **)lbl_1_bss_D4);
    }
    {
        VecBase *vec = (VecBase *)&lbl_1_bss_F8;

        VecCtor(vec);
        RegisterGlobal(vec, fn_1_13F8, (void **)lbl_1_bss_EC);
    }
    __construct_array(lbl_1_bss_110, fn_1_5018, fn_1_63BC, sizeof(M739VEC), 2);
    RegisterArray(fn_1_6384, (void **)lbl_1_bss_104);
}
class __done;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline on

/* Out-of-line copy of cdeque::push_back. */
void fn_1_43DC(M739CDEQUE *d, void **value)
{
    fn_1_3DB4(d, value);
}

/* Out-of-line copy of cdeque::resize. */
void fn_1_440C(M739CDEQUE *d, u32 n, void *value)
{
    fn_1_21E8(d, n, value);
}

/* Restarts the tween from its current value towards `to`; mode is the limit passed to fn_1_4488. */
void fn_1_4444(M739TWEEN *t, f32 to, s32 mode)
{
    fn_1_4488(t, t->cur, to, mode);
}

void fn_1_4488(M739TWEEN *t, f32 from, f32 to, s32 limit)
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

/* Tween step: returns the current value, advancing it while count <= limit. */

f32 fn_1_44BC(M739TWEEN *t)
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

#pragma dont_inline on
f32 fn_1_459C(f32 x)
{
    return 0.016666666666666666 * x;
}

f32 fn_1_45B4(f32 x)
{
    return 60.0f * x;
}
#pragma dont_inline off

/* std::vector<void *>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */

void fn_1_45C8(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    ap = __nw__FUl(cap * 4);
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
        fn_1_1BACC(old);
    }
    vec->count = newCount;
    {
        M751INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* vector<Vec>::insert(pos, n, value). */
void fn_1_4980(M739SVEC *v, Vec *pos, u32 n, Vec *volatile val)
{
    M739SVEC tmp;
    volatile s32 after;
    Vec *volatile pe;
    volatile u32 newCount;
    Vec *volatile oldEnd;
    Vec *volatile cA;
    Vec *volatile cB;
    Vec *volatile cC;
    volatile u32 kk;
    M739SVEC *volatile vp;
    M739SVEC *volatile tp;
    Vec *volatile nb2;
    Vec *volatile nb1;
    Vec *volatile c1;
    Vec *volatile c2;
    Vec *volatile c3;
    Vec *volatile bs;
    Vec *volatile bd;
    Vec *volatile dl;
    Vec *volatile swData;
    volatile s32 swCount;
    volatile s32 swCap;
    Vec *val2;
    Vec *q;
    Vec *end;
    Vec *p;
    Vec *pf;
    u32 cap;
    Vec *p1;
    Vec *dst;
    Vec *src;
    Vec *q1;
    Vec *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    {
        M739SVEC *volatile vt = v;
        volatile u32 m1 = 0x15555555;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        maxn = m3;
    }
    if (n > maxn || v->count > maxn - n) {
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M739SVEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                Vec **volatile epd = &v->data;
                Vec *volatile ev = *epd + v->count;

                end = ev;
            }
            after = end - pos;
            val2 = val;
            if (n > (u32)after) {
                p1 = end;
                while (n > (u32)after) {
                    {
                        Vec *volatile t = p1;

                        (cA = t) != 0 ? (void)(*cA = *val) : (void)0;
                    }
                    p1++;
                    n--;
                    v->count++;
                }
                q1 = pos;
                while (q1 < end) {
                    {
                        Vec *volatile t = p1;

                        (cB = t) != 0 ? (void)(*cB = *q1) : (void)0;
                    }
                    q1++;
                    p1++;
                    v->count++;
                }
            } else {
                q2 = end - n;
                pe = end;
                while (q2 < end) {
                    {
                        Vec *volatile t = pe;

                        (cC = t) != 0 ? (void)(*cC = *q2) : (void)0;
                    }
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
                    bs = src = bs - 1;
                    bd = dst = bd - 1;
                    dst->x = src->x;
                    dst->y = src->y;
                    dst->z = src->z;
                }
            }
            kk = n;
            pf = pos;
            while (kk != 0) {
                pf->x = val2->x;
                pf->y = val2->y;
                pf->z = val2->z;
                pf++;
                kk--;
            }
        } else {
            {
                M739SVEC *volatile v0 = v;

                vp = v0;
            }
            tmp.unk0 = 0;
            tmp.count = 0;
            tmp.data = 0;
            newCount = v->count + n;
            {
                M739SVEC *volatile ca = v;
                M739SVEC *volatile cb;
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
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            tp = &tmp;
            nb1 = __nw__FUl(cap * 12);
            if (nb1 == 0) {
                fprintf((void *)(&__files[2]), "Memory allocation failure");
                fn_800F6464();
            }
            nb2 = nb1;
            tmp.data = nb2;
            {
                M739SVEC *volatile tq = &tmp;

                tq->unk0 = cap;
            }
            p = tmp.data;
            {
                Vec **volatile pd = &v->data;
                Vec *volatile b0 = *pd;

                q = b0;
            }
            {
                Vec **volatile pd = &v->data;
                Vec *volatile e0 = *pd + v->count;

                oldEnd = e0;
            }
            while (q < pos) {
                {
                    Vec *volatile t = p;

                    (c1 = t) != 0 ? (void)(*c1 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            while (n != 0) {
                {
                    Vec *volatile t = p;

                    (c2 = t) != 0 ? (void)(*c2 = *val) : (void)0;
                }
                p++;
                n--;
                tmp.count++;
            }
            while (q < oldEnd) {
                {
                    Vec *volatile t = p;

                    (c3 = t) != 0 ? (void)(*c3 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            if (&tmp != v) {
                swCap = tmp.unk0;
                tmp.unk0 = v->unk0;
                v->unk0 = swCap;
                swData = tmp.data;
                tmp.data = v->data;
                v->data = swData;
                swCount = tmp.count;
                tmp.count = v->count;
                v->count = swCount;
            }
            fn_1_4FBC((M739SVEC *)((M739VECV *)&tmp));
            if (tmp.data != 0) {
                dl = tmp.data;
                fn_1_1BACC(dl);
            }
        }
    }
}

#pragma dont_inline on
/*12D20*/
/* vector<M739MOTENT> dtor shape: clear, free the buffer, free the object. */

M739VECV *fn_1_4F30(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_4FBC(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* vector<Vec>::clear (Vec has no destructor). */

#pragma cplusplus on
namespace std {
namespace __fn_1_4FBC {
extern "C" void fn_1_4FBC(__vector<__vec3> *self)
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

/* Empty vector constructor (cap, count, data). */
void fn_1_5018(M739VEC *v)
{
    M739VEC *p = v;

    p->unk0 = 0;
    p->count = 0;
    p->data = NULL;
}

#pragma dont_inline on
M739VEC *fn_1_5048(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_50D4(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_5168(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_51F4(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **const *p = &thisP->data;

        if (*p != 0) {
            void ***q = &thisP->data;
            void **d = *q;

            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void *fn_1_5278(M739MODEL *p, s16 del)
{
    if (p != 0) {
        fn_1_52D0(p, -1);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_52D0(void *p, s16 del)
{
    if (p != 0) {
        fn_1_6450(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_5328 {
extern "C" void fn_1_1FC4(M739CDEQUE *d, u32 n);
extern "C" void fn_1_21E8(M739CDEQUE *d, u32 n, void *value);
extern "C" void fn_1_54E8(M739DEQUE *d, u32 first, u32 last);
extern "C" void fn_1_1F88(M739CDEQUE *d);
/* cdeque front() by reference. */
static inline void *M739CdqFrontR(M739CDEQUE *m)
{
    return m->data + m->start;
}
/* deque capacity: elements that fit in the map's blocks (the last map slot is always null). */
static inline u32 M739DqCap(M739DEQUE *d)
{
    return d->blockSize * (M739CdqSize(&d->map) - 1);
}
static inline void **M739DqMapAt(M739DEQUE *d, u32 i)
{
    return M739CdqAt(&d->map, i);
}
static inline void *&M739DqMapFront(M739DEQUE *d)
{
    return *(void **)M739CdqFrontR(&d->map);
}
static inline void M739DqFreeBlk(void *p)
{
    fn_1_1BACC(p);
}
/* Frees the front block and drops it from the map. */
static inline void M739DqFreeFront(M739DEQUE *d)
{
    M739DqFreeBlk(M739DqMapFront(d));
    fn_1_1F88(&d->map);
    d->start -= d->blockSize;
}
/* deque::push_back(value): makes room for one more block when the back block is full, stores, then trims spare
 * blocks from the front when more than 1.5 blocks are free there. */
extern "C" void fn_1_5328(M739DEQUE *d, void **value)
{
    u32 i;

    if (d->size > M739CdqAllocMax() - 1) {
        fprintf(&__files[2], "deque::insert length error\n");
        fn_800F6464();
    }
    if (d->map.size == 0) {
        fn_1_1FC4(&d->map, 2);
        fn_1_21E8(&d->map, 1, 0);
    }
    if (d->start + d->size == M739DqCap(d)) {
        fn_1_54E8(d, 0, 1);
    }
    i = d->start + d->size;
    if (i < d->blockSize) {
        ((void **)M739DqMapFront(d))[i] = *value;
    } else {
        ((void **)*M739DqMapAt(d, i / d->blockSize))[i % d->blockSize] = *value;
    }
    d->size++;
    while (d->start >= d->blockSize * 3 / 2) {
        M739DqFreeFront(d);
    }
}
}
#pragma cplusplus reset

/* deque: appends empty blocks to the map until (last - first) more elements fit at the back. The
 * map always ends with a null slot; when it is full it is swapped into a local `old` once,
 * reallocated at twice the size and refilled from it. The void * twin of fn_1_12DE4, with `old`
 * and `added` as locals. */
#pragma cplusplus on
/* cdeque begin() built field by field. */
static inline M739CdqIt M739CdqBeginN5(M739CDEQUE *d)
{
    M739CdqIt t;
    void **p = d->data + d->start;
    t.dq = d;
    t.idx = 0;
    t.ptr = p;
    return t;
}
/* cdeque end() as the deque receives it: a copy of the internal iterator. */
static inline M739CdqIt M739CdqEndN5(M739CDEQUE *d)
{
    return M739CdqIt(M739CdqEnd(d));
}
/* Sets an iterator field by field. */
static inline void M739CdqInit5(M739CdqIt *t, M739CDEQUE *d, u32 i, void **p)
{
    t->dq = d;
    t->idx = i;
    t->ptr = p;
    ((void)0); // MATCH HACK
}
static inline void M739CdqInitBegin5(M739CdqIt *t, M739CDEQUE *d)
{
    M739CdqInit5(t, d, 0, d->data + d->start);
}
static inline M739CdqIt M739CdqBeginC5(M739CDEQUE *d)
{
    M739CdqIt t;
    M739CdqInitBegin5(&t, d);
    return t;
}
namespace __fn_1_54E8 {
extern "C" void fn_1_24E0(M739CDEQUE *d, M739It4 first, M739It4 last, M739RandomTag tag);
extern "C" u32 fn_1_410C(M739CDEQUE *d); /* cdeque max_size, out of line */
extern "C" void fn_1_2878(M739CDEQUE *a, M739CDEQUE *b); /* cdeque swap, out of line */
extern "C" u8 lbl_1_bss_1DC;
static inline void M739CdqReserve(M739CDEQUE *d, u32 n)
{
    void **buf;

    if (n > __fn_1_54E8::fn_1_410C(d)) {
        fprintf(&__files[2], "cdeque::reserve length error\n");
        fn_800F6464();
    }
    if (n > M739CdqCapacity(d)) {
        buf = M739CdqAlloc(n);
        if (d->data != 0) {
            M739CdqCopy(M739CdqBeginT(d), M739CdqEnd(d), buf);
            M739CdqFreeBuf(d);
        }
        d->cap = n;
        d->data = buf;
        d->start = 0;
    }
}
static inline void M739CdqReserveW(M739CDEQUE *d, u32 n)
{
    M739CdqReserve(d, n);
}
struct M739IntTag {
};
static inline void M739CdqAssignTag(M739CDEQUE *d, M739It4 first, M739It4 last, M739IntTag tag)
{
    __fn_1_54E8::fn_1_24E0(d, first, last, M739RandomTag());
}
static inline void M739CdqAssign4(M739CDEQUE *d, M739It4 first, M739It4 last)
{
    M739CdqAssignTag(d, first, last, M739IntTag(*(M739IntTag *)&lbl_1_bss_1DC));
}
static inline void M739CdqAssign(M739CDEQUE *d, M739CdqIt first, M739CdqIt last)
{
    M739CdqAssign4(d, M739It4(first), M739It4(last));
}
/* allocator<void *>::allocate(n). */
static void **M739DqAlloc(u32 n)
{
    void **p = (void **)__nw__FUl(n * sizeof(void *));

    if (p == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    return p;
}
static inline void M739SlotSet(void *&slot, void *const &blk)
{
    slot = blk;
}
static inline void *const &M739CdqBackC(M739CDEQUE *d)
{
    return *M739CdqAt(d, d->size - 1);
}
static inline void *&M739CdqBackR(M739CDEQUE *d)
{
    return (void *&)M739CdqBackC(d);
}
/* Local cdeque used while the map is regrown: empty on entry, its buffer is freed on exit (m741 M741CdqBuf). */
struct M739CdqBufBase {
    M739CdqBufBase()
    {
        M739CdqBufBase *self = this; // MATCH HACK

        self->cap = 0;
        self->size = 0;
        self->start = 0;
        self->data = 0;
    }
    /* same layout as M739CDEQUE */
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 start;
    /* 0xC */ void **data;
};
struct M739CdqBuf : M739CdqBufBase {
    M739CdqBuf() {}
    void Free() { M739CdqFreeBuf((M739CDEQUE *)this); }
    ~M739CdqBuf()
    {
        Free();
    }
};
extern "C" void fn_1_54E8(M739DEQUE *d, u32 first, u32 last)
{
    u8 swapped = 0;
    M739CdqBuf old;
    s32 added = 0;
    u32 n = last;

    n -= first;
    for (;;) {
        void *blk = M739DqAlloc(d->blockSize);
        if (!swapped && M739CdqSize(&d->map) == M739CdqCapacity(&d->map)) {
            __fn_1_54E8::fn_1_2878(&d->map, (M739CDEQUE *)&old);
            swapped = 1;
            M739CdqReserveW(&d->map, 2 * M739CdqCapacity((M739CDEQUE *)&old));
            M739CdqAssign(&d->map, M739CdqBeginC5((M739CDEQUE *)&old), M739CdqEndN5((M739CDEQUE *)&old));
        }
        M739CdqBackR(&d->map) = blk;
        {
            void *zero = 0;

            fn_1_3DB4(&d->map, &zero);
        }
        added++;
        if (n <= d->blockSize) {
            break;
        }
        n -= d->blockSize;
    }
}
}
#pragma cplusplus reset

/* cdeque destructor (second instantiation). */
M739CDEQUE *fn_1_5B88(M739CDEQUE *d, s16 del)
{
    if (d != 0) {
        if (d != 0 && d->data != 0) {
            void *p = d->data;

            fn_1_1BACC(p);
        }
        if (del > 0) {
            fn_1_1BACC(d);
        }
    }
    return d;
}

/* deque: frees every block except the last one of the map (elements need no destroy; fn_1_13448 shape). */
#pragma cplusplus on
static inline M739CdqIt M739CdqEndV(M739CDEQUE *d)
{
    return M739CdqIt(M739CdqEnd(d));
}
static inline M739CdqIt M739CdqBeginV(M739CDEQUE *d)
{
    M739CdqIt t(d, 0, d->data + d->start);

    return t;
}
static inline M739CdqIt M739CdqBeginVW(M739CDEQUE *d)
{
    return M739CdqBeginV(d);
}
static void M739DqFreeV(void *p)
{
    fn_1_1BACC(p);
}
extern "C" void fn_1_5BFC(M739DEQUE *d)
{
    if (d->map.size != 0) {
        M739CdqIt last = --M739CdqEndV(&d->map);
        for (M739CdqIt it = M739CdqBeginVW(&d->map); it != last; ++it) {
            M739DqFreeV(*it);
        }
    }
}
#pragma cplusplus reset

#pragma cplusplus on
/* deque<void *> iterator: map position, element pointer, end of its block, element index. */
class M739DqItV {
public:
    M739DqItV(const M739CdqIt &n, void **c, void **l, u32 i) : node(n), cur(c), last(l), idx(i) {}
    void *&operator*() const { return *cur; }
    M739DqItV &operator++()
    {
        idx++;
        if (++cur == last) {
            s32 n = last - (void **)*node;
            void **block;

            ++node;
            block = (void **)*node;
            cur = block;
            last = block + n;
        }
        return *this;
    }
    bool operator!=(const M739DqItV &o) const { return cur != o.cur; }
    /* 0x00 */ M739CdqIt node;
    /* 0x0C */ void **cur;
    /* 0x10 */ void **last;
    /* 0x14 */ u32 idx;
};
namespace __fn_1_5DF4 {
extern "C" M739DqItV fn_1_64DC(M739DEQUE *d, u32 i);
extern "C" void fn_1_43DC(M739CDEQUE *d, void *const &value); /* cdeque push_back */
static inline M739DqItV DqBegin(M739DEQUE *d)
{
    return fn_1_64DC(d, d->start);
}
static inline M739DqItV DqEnd(M739DEQUE *d)
{
    return fn_1_64DC(d, d->start + d->size);
}
static inline void MapInit(M739CDEQUE *m)
{
    M739CDEQUE *self = m;

    self->cap = 0;
    self->size = 0;
    self->start = 0;
    self->data = 0;
}
static inline void *MapFrontRaw(M739CDEQUE *m)
{
    return m->data + m->start;
}
static inline void *&MapFront(M739CDEQUE *m)
{
    return *(void **)MapFrontRaw(m);
}

static inline void **UninitCopy(M739DqItV first, M739DqItV last, void **dst)
{
    for (; first != last; ++first, ++dst) {
        *dst = *first;
    }
    return dst;
}
/* deque copy constructor: one block big enough for the whole source, centred, then the elements copied. */
extern "C" M739DEQUE *fn_1_5DF4(M739DEQUE *d, M739DEQUE *src)
{
    d->blockSize = lbl_1_rodata_148;
    MapInit(&d->map);
    d->start = 0;
    d->size = src->size;
    if (d->size != 0) {
        fn_1_6098(d);
        if (d->blockSize < d->size) {
            d->blockSize = d->size;
        }
        void **block = __fn_1_54E8::M739DqAlloc(d->blockSize);

        MapFront(&d->map) = block;
        fn_1_43DC(&d->map, 0);
        d->start = (d->blockSize - d->size) >> 1;
        UninitCopy(DqBegin(src), DqEnd(src), block + d->start);
    }
    return d;
}
}
#pragma cplusplus reset

/* deque: map.reserve(2), then resizes it to one (null) block. */
#pragma cplusplus on
static inline void M739CdqReserve(M739CDEQUE *d, u32 n)
{
    void **buf;

    if (n > M739CdqMaxSize(d)) {
        fprintf(&__files[2], "cdeque::reserve length error\n");
        fn_800F6464();
    }
    if (n > M739CdqCapacity(d)) {
        buf = M739CdqAlloc(n);
        if (d->data != 0) {
            M739CdqCopy(M739CdqBeginT(d), M739CdqEnd(d), buf);
            if (d->data != 0) {
                M739CdqDealloc(d->data);
            }
        }
        d->cap = n;
        d->data = buf;
        d->start = 0;
    }
}

extern "C" void fn_1_6098(M739DEQUE *d)
{
    M739CdqReserve(&d->map, 2);
    fn_1_440C(&d->map, 1, 0);
}
#pragma cplusplus reset

/* deque constructor: 128 pointers per block, empty map. */
M739DEQUE *fn_1_632C(M739DEQUE *d)
{
    M739CDEQUE *m;

    d->blockSize = lbl_1_rodata_148;
    m = &d->map;
    m->cap = 0;
    m->size = 0;
    m->start = 0;
    m->data = NULL;
    d->start = 0;
    d->size = 0;
    return d;
}

/* Static destructor of the two-vector array lbl_1_bss_110. */
void fn_1_6384(void)
{
    __destroy_arr(lbl_1_bss_110, fn_1_63BC, sizeof(M739VEC), 2);
}

/* vector destructor (element type without destructor). */
M739VEC *fn_1_63BC(M739VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0 && v != 0) {
            void **pd = &v->data;

            if (*pd != 0) {
                void **pd2 = &v->data;
                void *p = *pd2;

                fn_1_1BACC(p);
            }
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

/* deque destructor: frees every block (fn_1_5BFC), then the map. */
#pragma dont_inline on
M739DEQUE *fn_1_6450(M739DEQUE *d, s16 del)
{
    if (d != 0) {
        fn_1_5BFC(d);
        if (&d->map != 0 && &d->map != 0 && d->map.data != 0) {
            void **blocks = d->map.data;

            fn_1_1BACC(blocks);
        }
        if (del > 0) {
            fn_1_1BACC(d);
        }
    }
    return d;
}
#pragma dont_inline off

/* deque iterator for element index i (counted from the start of the first block). */
#pragma dont_inline off
#pragma cplusplus on
/* cdeque begin(). */
static M739CdqIt M739CdqBegin(M739CDEQUE *d)
{
    M739CdqIt t(d, 0, d->data + d->start);

    return t;
}
namespace __fn_1_64DC {
/* deque iterator at element i (same code as m741 fn_1_5A58). */
extern "C" M739DqItV fn_1_64DC(M739DEQUE *d, u32 i)
{
    void **block;
    void **cur;
    M739CdqIt node = M739CdqBegin(&d->map);

    if (i < d->blockSize) {
        if (d->map.size != 0) {
            block = (void **)*node;
        } else {
            block = 0;
        }
        cur = block + i;
    } else {
        node += i / d->blockSize;
        block = (void **)*node;
        cur = block + i % d->blockSize;
    }
    return M739DqItV(node, cur, block + d->blockSize, i);
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Adjustor thunks of the game object's secondary bases. */

asm void fn_1_6634(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_15C4
}

/* Adjustor thunks of the game object's secondary bases. */

asm void fn_1_663C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_C4C
}

asm void fn_1_6644(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_14B0
}

asm void fn_1_664C(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_C4C
}

#pragma dont_inline off
#pragma cplusplus on
static inline Vec *M739RacerPrev(M739RACER *r)
{
    return &r->prevPos;
}

static inline void M739VecSetV(Vec *d, Vec *s)
{
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
}

/* map constructor with its comparator and allocator temporaries; returns this, as constructors do. */
static inline M739FSMMAP *M739StateMapInit(M739FSMMAP *m)
{
    M739FSMMAP *self = m;
    u8 cmp;
    u8 alloc;

    fn_1_BF78((SPRCACHE *)self, &cmp, &alloc);
    return self;
}

namespace __fn_1_6654 {
/* Second getter level, as in M739CharCpp::ModelId. */
static inline Vec *M739RacerPrevP(M739RACER *r)
{
    return (Vec *)M739RacerPrev(r);
}
static inline void M739VecSetR(Vec &d, const Vec &v)
{
    d.x = v.x;
    d.y = v.y;
    d.z = v.z;
}

/* Same function as the C prototype: the member-function pointers by value (passed as pointers to copies). */
extern "C" void fn_1_6E6C(M739RACER *r, s32 id, char *name, M739PTMF update, M739PTMF enter, M739PTMF exit);

/* Racer constructor: char object, focus point, heading, the "a-itemhook-r" hand hook, the eleven states, idle. */
extern "C" M739RACER *fn_1_6654(M739RACER *r, M739CHROBJ *ch)
{
    M739CharCpp *c;

    fn_1_2966C(r, 0);
    r->base.vtbl = (M739SOBJVTBL *)&lbl_1_data_3F4;
    r->chr = ch;
    r->held.id = 0;
    fn_1_1DF8C(&r->focus, 0);
    fn_1_D59C(&r->head);
    M739StateMapInit(&r->states);
    c = M739ChrChar(ch);
    __ct__13M739TrackNodeFsPc(&r->hook, c->ModelId(), lbl_1_data_2CC);
    r->com = 0; /* GC: stw 0, 0x120: the COM driver pointer fn_1_D408 tests, not carried */
#ifdef TARGET_PC
    r->carried = 0; /* PC: GC leaves +0x11C as the heap had it; zero like a fresh heap */
#endif
    fn_1_1EBB4((CHAR *)&ch->ch, lbl_1_rodata_150, 16);
    fn_1_2EF88((M739MODEL *)&ch->ch, &r->pos);
    r->prevPos.x = r->pos.x;
    r->prevPos.y = r->pos.y;
    r->prevPos.z = r->pos.z;
    M739VecSetR(r->startPos, *M739RacerPrevP(r));
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    {
        f32 radius = 150.0f;

        r->focus.w = radius;
    }
    fn_1_6E6C(r, RACER_IDLE, "idle", lbl_1_data_140, lbl_1_data_14C, lbl_1_data_158);
    fn_1_6E6C(r, RACER_WALK, "walk", lbl_1_data_164, lbl_1_data_170, lbl_1_data_17C);
    fn_1_6E6C(r, RACER_CAPTURE, "capture", lbl_1_data_188, lbl_1_data_194, lbl_1_data_1A0);
    fn_1_6E6C(r, RACER_RAKUTAN, "rakutan", lbl_1_data_1AC, lbl_1_data_1B8, lbl_1_data_1C4);
    fn_1_6E6C(r, RACER_IDLE2, "idle2", lbl_1_data_1D0, lbl_1_data_1DC, lbl_1_data_1E8);
    fn_1_6E6C(r, RACER_CARRY, "carry", lbl_1_data_1F4, lbl_1_data_200, lbl_1_data_20C);
    fn_1_6E6C(r, RACER_THROW, "throw", lbl_1_data_218, lbl_1_data_224, lbl_1_data_230);
    fn_1_6E6C(r, RACER_OSHIOKI, "oshioki", lbl_1_data_23C, lbl_1_data_248, lbl_1_data_254);
    fn_1_6E6C(r, RACER_GOHOME, "go_home", lbl_1_data_260, lbl_1_data_26C, lbl_1_data_278);
    fn_1_6E6C(r, RACER_GOAL, "goal", lbl_1_data_284, lbl_1_data_290, lbl_1_data_29C);
    fn_1_6E6C(r, RACER_PERFORM, "perform", lbl_1_data_2A8, lbl_1_data_2B4, lbl_1_data_2C0);
    r->state = -1;
    fn_1_7380(r, RACER_IDLE);
    r->btnA = 0;
    r->running = 0;
    r->runTime = 0.0f;
    return r;
}
}
#pragma cplusplus reset

/* Registers state `id` with its update / enter / exit member functions. */
void fn_1_6E6C(M739RACER *r, s32 id, char *name, M739PTMF *update, M739PTMF *enter, M739PTMF *exit)
{
    M739RSTATE st = lbl_1_rodata_198;
    M739RSTATE *dst;
    M739RSTATE *d2;

    st.name = name;
    st.update = *update;
    st.enter = *enter;
    st.exit = *exit;
    dst = &fn_1_B898(&r->states, &id)->val;
    d2 = dst;
    d2->name = st.name;
    d2->update = st.update;
    d2->enter = st.enter;
    d2->exit = st.exit;
}

/* Result pose: state 10 ("perform") with the win or lose motion. */
void fn_1_6FC0(M739RACER *r, u8 won)
{
    fn_1_7380(r, RACER_PERFORM);
    r->resultMot = won ? 0xB00006 : 0xAA0031;
}

/* Sends the racer home (state 8, "go_home"). */
void fn_1_7024(M739RACER *r)
{
    fn_1_7380(r, RACER_GOHOME);
}

#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M739PtmfObj {};
typedef void (M739PtmfObj::*M739PTMFN)();
#define M739_PTMF(label) (*(M739PTMFN *)&(label))

/* map[key]: the state record (inserted when missing). */
static inline M739RSTATE &M739FsmAt(M739FSMMAP *m, s32 *key)
{
    return fn_1_B898(m, key)->val;
}

static inline void M739VecCopy(Vec &dst, const Vec &src)
{
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

/* Racer update: read the pad while playing, run the state, move, face, place the model and the hand hook. */
extern "C" void fn_1_7050(M739RACER *r)
{
    f32 xx;
    f32 yy;

    if (lbl_1_bss_140 && !(u8)fn_1_33818(&r->chr->slot)) { // MATCH HACK
        (bool &)r->btnA = (fn_1_33CB8(r->chr) & 0x100) != 0; /* the C++ field is a bool */
        r->stickX = fn_1_33E18(r->chr);
        r->stickY = fn_1_33EE0(r->chr);
    }
    xx = r->stickX * r->stickX;
    yy = r->stickY * r->stickY;
    r->stickMag = sqrtf(xx + yy);
    if (r->state >= 0) {
        M739PTMF f = M739FsmAt(&r->states, &r->state).update;

        (((M739PtmfObj *)r)->*M739_PTMF(f))();
    }
    M739VecCopy(r->prevPos, r->pos);
    PSVECAdd(&r->vel, &r->pos, &r->pos);
    fn_1_AC0C(r);
    M739VecCopy(r->head.pos, r->pos);
    fn_1_D6E0(&r->head, 1.0f / 60.0f);
    fn_1_D8F4(&r->head, (M739MODEL *)&r->chr->ch);
    fn_1_31894(&r->hook);
    r->stickX = 0.0f;
    r->stickY = 0.0f;
}
#pragma cplusplus reset

/* Faces the stick direction immediately. */
void fn_1_72DC(M739RACER *r)
{
    fn_1_D838(&r->head, 180.0 * (atan2(r->stickX, -r->stickY) / M_PI), 1);
}

/* Faces a point. */
void fn_1_7344(M739RACER *r, Vec *target, u8 snap)
{
    fn_1_D7A0(&r->head, target, snap);
}

/* Iterator of a state map (by value). */
typedef struct M739FsmIter_s {
    /* 0x0 */ M739FSMNODE *n;
} M739FSMITER;

#pragma cplusplus on
/* *it of a state map iterator */
static inline M739FSMPAIR &M739FsmPair(M739FSMITER &it)
{
    return *(M739FSMPAIR *)&it.n->pair;
}

namespace __fn_1_7380 {
/* map iterator as the C++ code returns it (copy constructor: comes back through the hidden result pointer). */
class FsmIt {
public:
    FsmIt(const FsmIt &o) : n(o.n) {}
    /* 0x0 */ M739FSMNODE *n;
};
/* map::find (the C prototype's out pointer is the hidden result). */
extern "C" FsmIt fn_1_BA00(M739FSMMAP *m, s32 *key);
}

/* Switches state: exit of the current state, then enter of the new one (state clock restarts). */
extern "C" void fn_1_7380(M739RACER *r, s32 id)
{
    M739FSMITER it;
    M739PTMF fe;
    M739PTMF fn;

    it.n = __fn_1_7380::fn_1_BA00(&r->states, &id).n;
    if (r->state >= 0) {
        fe = M739FsmAt(&r->states, &r->state).exit;
        (((M739PtmfObj *)r)->*M739_PTMF(fe))();
    }
    fn = M739FsmPair(it).val.enter;
    r->stateTime = lbl_1_bss_50;
    (((M739PtmfObj *)r)->*M739_PTMF(fn))();
    r->state = id;
}
#pragma cplusplus reset

/* Seconds spent in the current state. */
f32 fn_1_7460(M739RACER *r)
{
    return lbl_1_bss_50 - r->stateTime;
}

/* idle: enter. */
void fn_1_7478(M739RACER *r)
{
    fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00000, 10.0f, 0.0f, 0x40000008);
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    r->movable = 1;
}

#pragma cplusplus on
static inline s32 M739ItemKindOf(M739ITEM *item)
{
    return item->kind;
}

/* The item handle as the C++ code returns it: a class with a copy constructor, so it comes back through a hidden
   result pointer (the C callers see `void f(M739ITEMH *out, ..)`). */
class M739HRet {
public:
    M739HRet(const M739ITEMH &h) : id(h.id) {}
    M739HRet(const M739HRet &h) : id(h.id) {}
    M739HRet(s32 i) : id(i) {}
    /* same layout as the C view */
    operator const M739ITEMH &() const { return *(const M739ITEMH *)this; }
    /* 0x0 */ s32 id;
};
namespace __fn_1_FAC8 {
extern "C" M739HRet fn_1_F87C(Vec *pos, Vec *dir, f32 range, f32 cosLimit, s32 mask);
extern "C" M739HRet fn_1_FAC8(M739ITEMH h);
extern "C" M739HRet fn_1_FBF0(M739ITEMH h);
static inline Vec *M739RacerDir(M739RACER *r)
{
    return &r->head.dir;
}
static inline void M739VecScale(Vec *v, f32 s)
{
    f32 k = s;

    PSVECScale(v, v, k);
}
/* Looks for an item in reach in front of the racer. */
extern "C" M739HRet fn_1_7508(M739RACER *r)
{
    Vec pos;
    Vec ofs;

    pos = r->pos;
    ofs = *M739RacerDir(r);
    M739VecScale(&ofs, -50.0f);
    PSVECAdd(&ofs, &pos, &pos);
    return fn_1_F87C(&pos, M739RacerDir(r), 120.00001f, 0.64f, 7);
}

static inline u8 M739ItemGoldenOf(M739ITEM *item)
{
    return (u8)item->golden; // MATCH HACK
}

static inline void M739LogPush(M739VEC *log, s32 *kind)
{
    fn_1_45C8((M751INTVEC *)log, M739LogEnd(*log), 1, kind);
}

/* Tries to grab the item in front: a COM player skips items its team does not want. On success the item is held,
 * the racer enters "capture" and the item kind (+8 when golden) is logged for the team. */
extern "C" M739HRet fn_1_75E8(M739RACER *r)
{
    M739HRet h = fn_1_7508(r);
    s32 kind;

    if (h.id != 0) {
        if ((u8)fn_1_33818(&r->chr->slot)) { // MATCH HACK
            if (fn_1_EEE4(h) != 0) {
                if (fn_1_B4A8(r, M739ItemKindOf(fn_1_EEE4(h)))) {
                    return M739HRet(0);
                }
            }
        }
        r->held.id = fn_1_FAC8(h).id;
        fn_1_7380(r, RACER_CAPTURE);
        kind = M739ItemKindOf(fn_1_EEA0(r->held));
        kind += M739ItemGoldenOf(fn_1_EEA0(r->held)) ? 8 : 0;
        M739LogPush(&lbl_1_bss_110[fn_1_337FC(&r->chr->slot)], &kind);
        return h;
    }
    return M739HRet(0);
}

/* Tries to grab the item in front of the racer; the handle is empty when nothing was taken. */
static inline const M739HRet &M739GrabFront(M739RACER *r)
{
    return fn_1_75E8(r);
}

/* idle: update. A grabs, the stick starts walking. */
extern "C" void fn_1_7910(M739RACER *r)
{
    if (r->btnA && M739GrabFront(r).id != 0) {
        return;
    }
    if (r->stickMag > 0.25f && fn_1_1EF88(&r->chr->ch)) {
        fn_1_7380(r, RACER_WALK);
    }
}
}
#pragma cplusplus reset

/* Empty virtual slots. */

void fn_1_7D50(void) { }

/* walk: enter. */
void fn_1_7D54(M739RACER *r)
{
    r->movable = 1;
}

/* walk: update. A grabs; no stick returns to idle; otherwise walk or run along the stick. */
#pragma cplusplus on
static inline Vec *M739TargetDir(M739HEADING *h)
{
    return &h->targetDir;
}

static inline void M739VecScaleTo(Vec *v, Vec *out, f32 s)
{
    PSVECScale(v, out, s);
}

extern "C" void fn_1_7D60(M739RACER *r)
{
    f32 mag;

    if (r->btnA && __fn_1_FAC8::M739GrabFront(r).id != 0) {
        return;
    }
    mag = r->stickMag;
    if (mag < 0.25f) {
        if (fn_1_1EF88(&r->chr->ch)) {
            fn_1_7380(r, RACER_IDLE);
        }
        return;
    }
    fn_1_D838(&r->head, 180.0 * (atan2(r->stickX, -r->stickY) / M_PI), 1);
    if (!fn_1_82F8(r, mag)) {
        if (fn_1_1EF88(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00001, 10.0f, 0.0f, 0x40000008);
        }
        mag = 0.5f;
    } else {
        if (fn_1_1EF88(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00002, 10.0f, 0.0f, 0x40000008);
        }
        mag = 1.0f;
    }
    mag *= 6.666666666666667;
    M739VecScaleTo(M739TargetDir(&r->head), &r->vel, mag);
}
#pragma cplusplus reset

/* Empty virtual slots. */

void fn_1_82F4(void) { }

/* Walk / run choice with hysteresis (held for at least half a second). */
u8 fn_1_82F8(M739RACER *r, f32 mag)
{
    if (lbl_1_bss_50 < 0.5 + r->runTime) {
        return r->running;
    }
    if (r->running) {
        if (mag < 0.7f) {
            r->running = 0;
            r->runTime = lbl_1_bss_50;
        }
    } else if (mag > 0.90000004f) {
        r->running = 1;
        r->runTime = lbl_1_bss_50;
    }
    return r->running;
}

#pragma cplusplus on

static inline Vec *M739ItemPos(M739ITEM *item)
{
    return &item->focus.pos;
}

static inline void M739HeadLook(M739HEADING *h, Vec *target, u8 snap)
{
    fn_1_D7A0(h, target, snap);
}

static inline void M739ItemScaleTo(M739ITEM *item, f32 to, s32 frames)
{
    fn_1_4444(&item->scale, to, frames);
}

static inline u8 M739ItemGolden(M739ITEM *item)
{
    return item->golden;
}

/* capture: enter. Plays the pull motion and faces the item. */
extern "C" void fn_1_8398(M739RACER *r)
{
    fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA002A, 10.0f, 0.0f, 0);
    M739ChrChar(r->chr)->ShiftRange(0.0f, 15.0f);
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    M739HeadLook(&r->head, M739ItemPos(fn_1_EEA0(r->held)), 1);
    r->step = 0;
    r->movable = 0;
}
#pragma cplusplus reset

/* capture: update. Pulls the item out of the ground in steps (step 0x80 = cancelled by the item). */
#pragma cplusplus on
/* C++ view of M739MODEL; the constructor is the C function __ct__12M739ModelObjFl below. */
struct M739ModelObj {
    M739MODEL model;

    M739ModelObj(s32 data);
};

extern "C" void fn_1_84AC(M739RACER *r)
{
    M739ITEM *item;
    M739MODEL *fx;
    s32 frames;

    if (fn_1_EEE4(r->held) == 0) {
        fn_1_7380(r, RACER_RAKUTAN);
        r->held.id = 0;
        return;
    }
    if (r->step & 0x80) {
        r->step &= ~0x80;
        M739ItemScaleTo(fn_1_EEA0(r->held), 1.0f, 15);
        if (fn_1_7460(r) > 0.8f) {
            fn_1_7380(r, RACER_IDLE);
            item = fn_1_EEA0(r->held);
            fn_1_FD28(r->held);
            fn_1_4444(&item->scale, 0.0f, 15);
            r->held.id = 0;
            return;
        }
        if (r->step & 0x80) {
            return;
        }
    }
    switch (r->step) {
    case 0:
        if (fn_1_7460(r) < fn_1_C738(12)) {
            break;
        }
        M739ItemScaleTo(fn_1_EEA0(r->held), 1.0f, 15);
        r->step++;
        fn_1_8E78(r);
        break;
    case 1:
        if (fn_1_1EF44(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA0079, 10.0f, 1.0f, 0);
            M739ChrChar(r->chr)->ShiftSet(1.0f, 30.0f);
            r->step++;
        }
        break;
    case 2:
        if (fn_1_1EF44(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA0079, 10.0f, 30.0f, 0);
            M739ChrChar(r->chr)->ShiftSet(30.0f, 60.0f);
            r->stateTime = lbl_1_bss_50;
            M739ItemScaleTo(fn_1_EEA0(r->held), 0.3f, fn_1_45B4(1.0f));
            r->step += 0x81;
            fn_1_8E78(r);
        }
        break;
    case 3:
        if (fn_1_1EF44(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA0079, 10.0f, 60.0f, 0);
            M739ChrChar(r->chr)->ShiftSet(60.0f, 90.0f);
            r->stateTime = lbl_1_bss_50;
            r->step++;
        }
        break;
    case 4:
        if (fn_1_1EF44(&r->chr->ch)) {
            fx = &(new M739ModelObj(0x750018))->model;
            fn_1_2EF40(fx, M739ItemPos(fn_1_EEA0(r->held)));
            if (M739ItemGolden(fn_1_EEA0(r->held))) {
                fn_1_2F134(fx, 0.4f);
            }
            r->step++;
            fn_1_8E78(r);
        }
        break;
    case 5:
        if (fn_1_7460(r) < 0.3f) {
            break;
        }
        r->held.id = __fn_1_FAC8::fn_1_FBF0(r->held).id;
        if (M739ItemGolden(fn_1_EEA0(r->held))) {
            fn_1_19184(1, 0x621, &r->pos);
        } else {
            fn_1_19184(1, 0x622, &r->pos);
        }
        fn_1_FE08(r->held, &r->hook);
        r->step++;
        break;
    case 6:
        if (fn_1_1EF44(&r->chr->ch)) {
            if (M739ItemGolden(fn_1_EEA0(r->held))) {
                fn_1_7380(r, RACER_RAKUTAN);
            } else {
                fn_1_7380(r, RACER_IDLE2);
                switch (fn_1_337E0(&r->chr->slot)) {
                case 2:
                case 5:
                    break;
                default:
                    M739ItemScaleTo(fn_1_EEA0(r->held), 0.0f, fn_1_45B4(1.2f));
                    break;
                }
            }
        }
        break;
    }
}
#pragma cplusplus reset

/* Empty virtual slots. */

void fn_1_8E74(void) { }

/* Cry effect (8 times). */
void fn_1_8E78(M739RACER *r)
{
    s32 i;

    for (i = 8; i != 0; i--) {
        CharModelCryCreate((s16)fn_1_337E0(&r->chr->slot), 30.0f, 0.8f);
    }
}

/* rakutan: enter. The item lies on the ground at height 50. */
void fn_1_8EE4(M739RACER *r)
{
    M739ITEM *item;

    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    r->step = 0;
    item = fn_1_EEA0(r->held);
    fn_1_10114(item);
    item->focus.pos.y = 50.0f;
    r->movable = 1;
}

/* rakutan: update. Disappointed motion, then back to idle. */
void fn_1_8F8C(M739RACER *r)
{
    switch (r->step) {
    case 0:
        if (fn_1_7460(r) < 0.2f) {
            break;
        }
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB0001E, 10.0f, 0.0f, 0);
        r->step++;
    case 1:
        if (fn_1_7460(r) < 1.2f) {
            break;
        }
        if (fn_1_1EF44(&r->chr->ch)) {
            r->step++;
        }
    case 2:
        fn_1_7380(r, RACER_IDLE);
        break;
    }
}

/* rakutan: exit. Drops the item. */
void fn_1_9168(M739RACER *r)
{
    M739ITEMH t;

    if (fn_1_EEE4(r->held) != 0) {
        fn_1_F9F8(fn_1_EEA0(r->held));
        r->held.id = 0;
    }
}

/* idle2 (holding): enter. */
void fn_1_91DC(M739RACER *r)
{
    fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA0070, 10.0f, 0.0f, 0x40000008);
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    r->movable = 1;
}

/* idle2 (holding): update. The stick starts carrying; A next to the goal throws. */
void fn_1_9270(M739RACER *r)
{
    if (r->stickMag > 0.8f) {
        fn_1_7380(r, RACER_CARRY);
        return;
    }
    if (r->btnA && fn_1_AA3C(r) && (u8)fn_1_AB08(r)) { // MATCH HACK
        fn_1_7380(r, RACER_THROW);
        return;
    }
}

/* Empty virtual slots. */

void fn_1_944C(void) { }

/* Lets the racer move again. */
void fn_1_9450(M739RACER *r)
{
    r->movable = 1;
}

/* carry: update. Walks or runs with the item; A next to the goal throws. */
void fn_1_945C(M739RACER *r)
{
    f32 mag;
    u8 run;

    mag = r->stickMag;
    if (mag < 0.25f) {
        fn_1_7380(r, RACER_IDLE2);
        return;
    }
    fn_1_D838(&r->head, 180.0 * (atan2(r->stickX, -r->stickY) / M_PI), 1);
    if (r->btnA && fn_1_AA3C(r) && (u8)fn_1_AB08(r)) { // MATCH HACK
        fn_1_7380(r, RACER_THROW);
        return;
    }
    if (lbl_1_bss_50 < 0.5 + r->runTime) {
        run = r->running;
    } else {
        if (r->running) {
            if (mag < 0.7f) {
                r->running = 0;
                r->runTime = lbl_1_bss_50;
            }
        } else if (mag > 0.90000004f) {
            r->running = 1;
            r->runTime = lbl_1_bss_50;
        }
        run = r->running;
    }
    if (run) {
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA0072, 10.0f, 0.0f, 0x40000008);
        mag = 1.0f;
    } else {
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA0071, 10.0f, 0.0f, 0x40000008);
        mag = 0.5f;
    }
    mag *= 6.666666666666667;
    {
        Vec *src;
        Vec *dir = &r->head.targetDir;

        src = dir;
        PSVECScale(src, &r->vel, mag);
    }
}

/* Empty virtual slots. */

void fn_1_97E0(void) { }

#pragma cplusplus on
/* deque<T *> element access: map block, operator[], back(). */
static inline void **&M739DqBlock(M739DEQUE *d, u32 j)
{
    return *(void ***)fn_1_1F5C(&d->map, j);
}

static inline void *&M739DqAt(M739DEQUE *d, u32 i)
{
    return M739DqBlock(d, i / d->blockSize)[i % d->blockSize];
}

static inline void *&M739DqBack(M739DEQUE *d)
{
    return M739DqAt(d, d->start + d->size - 1);
}


static inline Vec *M739NodePos(M739TRACKNODE *node)
{
    return &node->pos;
}

static inline void M739HeadFace(M739HEADING *h, Vec *target)
{
    fn_1_D7A0(h, target, 0);
}

/* throw: enter. Faces the team's last track node. */
extern "C" void fn_1_97E4(M739RACER *r)
{
    s32 team;
    M739DEQUE *q;

    fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xAA007A, 3.0f, 0.0f, 0);
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    team = fn_1_337FC(&r->chr->slot);
    q = (team == 0) ? &lbl_1_bss_60 : &lbl_1_bss_88;
    if (q->size != 0) {
        M739HeadFace(&r->head, M739NodePos((M739TRACKNODE *)M739DqBack(q)));
    }
    r->step = 0;
    r->movable = 0;
}
#pragma cplusplus reset

#pragma cplusplus on
namespace __fn_1_992C {
static inline u32 MapSize(M739CDEQUE *m)
{
    return m->size;
}
static inline u32 Capacity(M739DEQUE *d)
{
    return d->blockSize * (MapSize(&d->map) - 1);
}
static inline void Free(void *p)
{
    fn_1_1BACC(p);
}
static inline void *const &MapBackC(M739CDEQUE *m)
{
    return *fn_1_1F5C(m, m->size - 1);
}
static inline void *&MapBack(M739CDEQUE *m)
{
    return (void *&)MapBackC(m);
}
static inline void PopBack(M739DEQUE *d)
{
    u32 n;

    d->size--;
    while (Capacity(d) - (d->start + d->size) >= d->blockSize * 3 / 2) {
        d->map.size--;
        void *&block = MapBack(&d->map);
        Free(block);
        block = 0;
    }
    if (d->size == 0) {
        for (n = MapSize(&d->map) - 2; n != 0; n--) {
            d->map.size--;
            void *&block = MapBack(&d->map);
                Free(block);
            block = 0;
        }
        d->start = d->blockSize >> 1;
    }
}
/* stack::pop over the deque. */
static inline void Pop(M739DEQUE *d)
{
    PopBack(d);
}
}
#pragma cplusplus reset

/* throw: update. After the wind-up the item flies to the team's last free track node when the team still needs
 * that kind; otherwise it bounces back and the racer is punished ("oshioki"). */
#pragma cplusplus on
extern "C" void fn_1_992C(M739RACER *r)
{
    s32 team;
    M739ITEM *item;
    M739DEQUE *q;
    Vec pos;

    if (r->step == 0 && fn_1_7460(r) > fn_1_459C(15.0f)) {
        r->step = 1;
        fn_1_A8C0(r);
    }
    if (r->step == 1 && fn_1_1EF44(&r->chr->ch)) {
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00000, 10.0f, 0.0f, 0x40000008);
        r->step = 2;
    }
    if (r->step == 2 && fn_1_7460(r) > 1.5f) {
        team = fn_1_337FC(&r->chr->slot);
        item = fn_1_EEA0(r->held);
        if (!(u8)fn_1_E77C(team, M739ItemKindOf(item))) { // MATCH HACK
            fn_1_1550C(lbl_1_bss_38[team]);
            fn_1_E53C(team, M739ItemKindOf(item));
            q = (team == 0) ? &lbl_1_bss_60 : &lbl_1_bss_88;
            r->carried = (M739TRACKNODE *)M739DqBack(q);
            __fn_1_992C::Pop(q);
            fn_1_FFF4(r->held, r->carried);
            r->held.id = 0;
            fn_1_7380(r, RACER_IDLE);
            fn_1_AB9C(r);
        } else {
            fn_1_15578(lbl_1_bss_38[team]);
            pos = lbl_1_rodata_24C;
            pos.x = r->pos.x;
            pos.y = r->pos.y + fn_1_34624(r->chr);
            pos.z = r->pos.z;
            fn_1_1025C(item, &pos);
            fn_1_7380(r, RACER_OSHIOKI);
            return;
        }
    }
}
#pragma cplusplus reset

/* Empty virtual slots. */

void fn_1_9E54(void) { }

/* oshioki: enter. */
void fn_1_9E58(M739RACER *r)
{
    r->step = 0;
    r->movable = 0;
}

/* oshioki: update. The rejected item hits the racer (hit effect, rumble, sound by side), the racer falls, lies
 * for 3 s, gets up and returns to idle. */
void fn_1_9E6C(M739RACER *r)
{
    M739ITEMH t;
    M739ITEM *item;
    Vec rot;
    Vec pos;

    if (r->step == 0 && fn_1_7460(r) > 0.2f) {
        r->step++;
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00018, 10.0f, 0.0f, 0);
    }
    if (fn_1_EEE4(r->held) != 0) {
        item = fn_1_EEA0(r->held);
        if (r->step == 1 && item->state != 3) {
            fn_1_F9F8(item);
            r->step++;
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00019, 10.0f, 0.0f, 0);
            fn_1_33860(&r->chr->slot, 1, 24);
            rot = lbl_1_rodata_25C;
            pos = lbl_1_rodata_268;
            pos.x = r->pos.x;
            pos.y = r->pos.y + fn_1_34624(r->chr);
            pos.z = r->pos.z;
            CharEffectHitCreate(1, &pos, &rot);
            if (pos.x < 0.0f) {
                fn_1_17EF8(0x625);
            } else {
                fn_1_17EF8(0x626);
            }
        }
    }
    if (r->step == 2 && fn_1_1EF44(&r->chr->ch)) {
        r->step++;
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00015, 10.0f, 0.0f, 0x40000008);
    }
    if (r->step == 3 && fn_1_7460(r) > 3.0f) {
        r->step++;
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00016, 10.0f, 0.0f, 0);
    }
    if (r->step == 4 && fn_1_1EF44(&r->chr->ch)) {
        fn_1_7380(r, RACER_IDLE);
    }
    r->stickMag = 0.0f;
}

/* oshioki: exit. */
void fn_1_A220(M739RACER *r)
{
    r->held.id = 0;
    fn_1_AB9C(r);
}

/* go_home: enter. */
void fn_1_A258(M739RACER *r)
{
    r->movable = 1;
}

/* go_home: update. Walks along the stick (set by the COM driver) until within 30 of the start position. */
#pragma cplusplus on
namespace __fn_1_A264 {
/* How far the racer may stray from its start position. */
static inline double HomeRange(void)
{
    return 30.0;
}
static inline Vec *TargetDir(M739HEADING *h)
{
    return &h->targetDir;
}
static inline void VecScale(Vec *v, Vec *out, f32 s)
{
    PSVECScale(v, out, s);
}
static inline double Square(const double &x)
{
    return x * x;
}
static inline f32 SquareDistance(Vec *a, Vec *b)
{
    return PSVECSquareDistance(a, b);
}
extern "C" void fn_1_A264(M739RACER *r)
{
    f32 mag; /* stick magnitude, then reused as the walk mag */
    u8 run;

    mag = r->stickMag;
    fn_1_D838(&r->head, 180.0 * (atan2(r->stickX, -r->stickY) / M_PI), 1);
    if (lbl_1_bss_50 < 0.5 + r->runTime) {
        run = r->running;
    } else {
        if (r->running) {
            if (mag < 0.7f) {
                r->running = 0;
                r->runTime = lbl_1_bss_50;
            }
        } else if (mag > 0.90000004f) {
            r->running = 1;
            r->runTime = lbl_1_bss_50;
        }
        run = r->running;
    }
    if (!run) {
        if (fn_1_1EF88(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00001, 10.0f, 0.0f, 0x40000008);
        }
        mag = 0.5f;
    } else {
        if (fn_1_1EF88(&r->chr->ch)) {
            fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00002, 10.0f, 0.0f, 0x40000008);
        }
        mag = 1.0f;
    }
    mag *= 6.666666666666667;
    {
        Vec *dir = TargetDir(&r->head);

        VecScale(dir, &r->vel, mag);
    }
    if (SquareDistance(&r->pos, &r->startPos) < Square(HomeRange())) {
        fn_1_7380(r, RACER_GOAL);
    }
}
}
#pragma cplusplus reset


/* Empty virtual slots. */

void fn_1_A584(void) { }

/* goal: enter. Stands at the start position facing the camera side. */
void fn_1_A588(M739RACER *r)
{
    Vec at;

    fn_1_1ED3C((M739MODEL *)&r->chr->ch, 0xB00000, 10.0f, 0.0f, 0x40000008);
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    at = lbl_1_rodata_280;
    at.z = 1600.0f;
    fn_1_D7A0(&r->head, &at, 0);
    r->movable = 1;
}

/* goal: update. Pushed more than 30 away from the start, the racer walks home again. */
#pragma cplusplus on
namespace __fn_1_A658 {
static inline double Square(const double &x)
{
    return x * x;
}
static inline f32 SquareDistance(Vec *a, Vec *b)
{
    return PSVECSquareDistance(a, b);
}
/* How far the racer may stray from its start position. */
static inline double HomeRange(void)
{
    return 30.0;
}
extern "C" void fn_1_A658(M739RACER *r)
{
    if (SquareDistance(&r->pos, &r->startPos) > Square(HomeRange())) {
        fn_1_7380(r, RACER_GOHOME);
    }
}
}
#pragma cplusplus reset

/* Empty virtual slots. */

void fn_1_A7A4(void) { }

/* perform: enter. */
void fn_1_A7A8(M739RACER *r)
{
    r->vel.x = 0.0f;
    r->vel.y = 0.0f;
    r->vel.z = 0.0f;
    r->step = 0;
    r->movable = 0;
}

/* perform: update. Faces the camera side and plays the win / lose motion once. */
void fn_1_A7EC(M739RACER *r)
{
    Vec at;

    switch (r->step) {
    case 0:
        r->step++;
    case 1:
        at = lbl_1_rodata_290;
        at.z = 1600.0f;
        fn_1_D7A0(&r->head, &at, 0);
        r->step++;
        fn_1_1ED3C((M739MODEL *)&r->chr->ch, r->resultMot, 10.0f, 0.0f, 0);
        break;
    case 2:
        break;
    }
}

/* Empty virtual slots. */

void fn_1_A8BC(void) { }

#pragma cplusplus on
/* Throws the held item to the team's last free track node. */
extern "C" void fn_1_A8C0(M739RACER *r)
{
    s32 team;
    M739DEQUE *q;
    M739ITEM *item;

    team = fn_1_337FC(&r->chr->slot);
    q = (team == 0) ? &lbl_1_bss_60 : &lbl_1_bss_88;
    if (q->size != 0) {
        item = fn_1_EEA0(r->held);
        fn_1_10114(item);
        fn_1_1025C(item, M739NodePos((M739TRACKNODE *)M739DqBack(q)));
    }
}
#pragma cplusplus reset

/* The racer holding the team's throw spot (or null). */
M739RACER *fn_1_A9B0(s32 team)
{
    return lbl_1_bss_1E0[team];
}

/* Is the racer inside the team's throw zone (XZ)? */
u8 fn_1_A9C8(M739RACER *r)
{
    M739P2 p = *(M739P2 *)lbl_1_rodata_29C;

    p.x = r->pos.x;
    p.z = r->pos.z;
    return fn_1_14A04(lbl_1_bss_128[fn_1_337FC(&r->chr->slot)], (f32 *)&p);
}

/* Can throw: the team still has free track nodes and the racer is in the throw zone. */
u8 fn_1_AA3C(M739RACER *r)
{
    M739DEQUE *q;
    M739P2 p;
    s32 team = fn_1_337FC(&r->chr->slot);

    q = (team == 0) ? &lbl_1_bss_60 : &lbl_1_bss_88;
    if (q->size == 0) {
        return 0;
    }
    p = *(M739P2 *)lbl_1_rodata_29C;
    p.x = r->pos.x;
    p.z = r->pos.z;
    return fn_1_14A04(lbl_1_bss_128[fn_1_337FC(&r->chr->slot)], (f32 *)&p);
}

/* Takes the team's throw spot (true when free or already ours). */
s32 fn_1_AB08(M739RACER *r)
{
    s32 team = fn_1_337FC(&r->chr->slot);

    if (lbl_1_bss_1E0[team] == 0) {
        lbl_1_bss_1E0[team] = r;
        return 1;
    }
    return lbl_1_bss_1E0[team] == r;
}

/* Releases the team's throw spot. */
void fn_1_AB9C(M739RACER *r)
{
    s32 team = fn_1_337FC(&r->chr->slot);

    if (lbl_1_bss_1E0[team] == r) {
        lbl_1_bss_1E0[team] = 0;
    }
}

/* Keeps the racer inside the field circle (radius 500, XZ). */
void fn_1_AC0C(M739RACER *r)
{
    Vec d;
    f32 radius = 500.0f;
    f32 mag;
    f32 len;

    PSVECSubtract(&r->pos, &lbl_1_rodata_2A4, &d);
    d.y = 0.0f;
    len = PSVECMag(&d);
    mag = len;
    if (!(mag < radius)) {
        PSVECScale(&d, &d, (radius - mag) / mag);
        PSVECAdd(&d, &r->pos, &r->pos);
    }
}

/* Moves the racer back toward its previous position: pos = prev + (pos - prev) * t. */
void fn_1_ACD0(M739RACER *r, f32 t)
{
    Vec d;

    PSVECSubtract(&r->pos, &r->prevPos, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(&r->prevPos, &d, &r->pos);
}

/* Registers the racer pre / post callbacks (COM driver, collisions) and frees both throw spots. */
void fn_1_AD2C(void)
{
    fn_1_29F28(0, fn_1_AD88);
    fn_1_2A030(0, fn_1_AFDC);
    lbl_1_bss_1E0[0] = 0;
    lbl_1_bss_1E0[1] = 0;
}

/* Pre-update: the COM driver steers COM racers while playing, and every racer walking home. */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_AD88 {
static inline void InitList(M739VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void ConstructList(M739VEC *v)
{
    M739VEC *self = v; // MATCH HACK

    InitList(self);
}
static inline u32 ListSize(M739VEC *v)
{
    return v->count;
}
static inline M739RACER **&ListData(M739VEC *v)
{
    return (M739RACER **&)v->data;
}
static inline M739RACER *&ListAt(M739VEC *v, s32 i)
{
    return ListData(v)[i];
}
static inline void Deallocate(void *p)
{
    fn_1_1BACC(p);
}
static inline void DestroyList(M739VEC *v)
{
    if (v->data != 0) {
        Deallocate(v->data);
    }
}
extern "C" void fn_1_AD88(void)
{
    M739VEC list;
    s32 n;
    s32 i;
    M739RACER *r;

    ConstructList(&list);
    fn_1_2A2B8(0, (M751INTVEC *)&list);
    n = ListSize(&list);
    for (i = 0; i < n; i++) {
        M739RACER *&slot = ListAt(&list, i);

        r = slot;
        if ((lbl_1_bss_140 && (u8)fn_1_33818(&r->chr->slot)) || r->state == RACER_GOHOME) { // MATCH HACK
            fn_1_D408(r);
        }
    }
    DestroyList(&list);
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
M739VEC *fn_1_AE64(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_AEF8(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* Character name of the racer ("-----" for none). */
char *fn_1_AF84(M739RACER *r)
{
    if (r == 0) {
        return lbl_1_data_3EC;
    }
    return lbl_1_data_3B0[fn_1_337E0(&r->chr->slot)];
}

/* Post-update collisions (3 passes): racers against the three pillars (radius 70 vs 40), then racers against each
 * other (the faster mover is pushed less; a racer that cannot move is not pushed). Then refreshes the camera focus
 * points and the racer position list bss_F8. */
#pragma cplusplus on
namespace __fn_1_AFDC {
static inline void InitList(M739VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void ConstructList(M739VEC *v)
{
    M739VEC *self = v; // MATCH HACK

    InitList(self);
}
static inline u32 ListSize(M739VEC *v)
{
    return v->count;
}
static inline M739RACER **&ListData(M739VEC *v)
{
    return (M739RACER **&)v->data;
}
static inline M739RACER *const &ListAtC(M739VEC *v, s32 i)
{
    return ListData(v)[i];
}
static inline M739RACER *&ListAt(M739VEC *v, s32 i)
{
    return (M739RACER *&)ListAtC(v, i);
}
static inline Vec *&PointData(M739SVEC *v)
{
    return (Vec *&)v->data;
}
static inline Vec &PointAt(M739SVEC *v, s32 i)
{
    return PointData(v)[i];
}
static inline Vec *PointEnd(M739SVEC *v)
{
    return PointData(v) + v->count;
}
static inline void VecCopy(Vec *d, const Vec &s)
{
    d->x = s.x;
    d->y = s.y;
    d->z = s.z;
}
static inline void SetPos(M739SPHERE *s, const Vec &p)
{
    M739SPHERE *self = s;

    VecCopy(&self->pos, p);
}
static inline void SetRadius(M739SPHERE *s, f32 r)
{
    f32 radius = r;

    s->radius = radius;
}
/* The camera focus point sits `w` above the racer. */
static inline void SetFocus(M739FOCUS *f, const Vec &p)
{
    f32 h;

    f->pos.x = p.x;
    h = f->w;
    f->pos.y = p.y + h;
    f->pos.z = p.z;
}
static inline void Deallocate(void *p)
{
    fn_1_1BACC(p);
}
static inline void DestroyList(M739VEC *v)
{
    if (v->data != 0) {
        Deallocate(v->data);
    }
}
extern "C" void fn_1_AFDC(void)
{
    M739VEC list;
    s32 n;
    s32 pass;
    M739SPHERE sa;
    M739SPHERE sb;
    f32 wa;
    f32 sum;
    f32 w;
    f32 wb;

    ConstructList(&list);
    fn_1_2A2B8(0, (M751INTVEC *)&list);
    n = ListSize(&list);
    for (pass = 3; pass != 0; pass--) {
        SetRadius(&sa, 70.0f);
        SetRadius(&sb, 40.0f);
        for (s32 i = 0; i < n; i++) {
            for (s32 j = 0; j < 3; j++) {
                M739RACER *a = ListAt(&list, i);

                SetPos(&sa, a->pos);
                SetPos(&sb, PointAt(&lbl_1_bss_C8, j));
                if (fn_1_37BF4(&sa, &sb, 1.0f, 1.0f)) {
                    a->pos.x = sa.pos.x;
                    a->pos.y = sa.pos.y;
                    a->pos.z = sa.pos.z;
                }
            }
        }
        SetRadius(&sa, 70.0f);
        SetRadius(&sb, 70.0f);
        for (s32 i = 0; i < n - 1; i++) {
            for (s32 j = i + 1; j < n; j++) {
                M739RACER *a = ListAt(&list, i);
                M739RACER *b = ListAt(&list, j);

                wa = a->movable ? 0.5 + a->stickMag : 0.0;
                wb = b->movable ? 0.5 + b->stickMag : 0.0;
                sum = wa + wb;
                if (sum > 0.0f) {
                    w = wa / sum;
                }
                SetPos(&sa, a->pos);
                SetPos(&sb, b->pos);
                if (fn_1_37BF4(&sa, &sb, w, 1.0f)) {
                    a->pos.x = sa.pos.x;
                    a->pos.y = sa.pos.y;
                    a->pos.z = sa.pos.z;
                    b->pos.x = sb.pos.x;
                    b->pos.y = sb.pos.y;
                    b->pos.z = sb.pos.z;
                }
            }
        }
    }
    fn_1_4FBC(&lbl_1_bss_F8);
    for (s32 i = 0; i < n; i++) {
        M739RACER *r = ListAt(&list, i);

        SetFocus(&r->focus, r->pos);
        fn_1_4980(&lbl_1_bss_F8, PointEnd(&lbl_1_bss_F8), 1, &r->pos);
    }
    DestroyList(&list);
}
}
#pragma cplusplus reset

#pragma cplusplus on
static inline s32 M739VecCount(M739VEC &v)
{
    return v.count;
}

static inline s32 *&M739IntBuf(M739VEC &v)
{
    return (s32 *&)v.data;
}

static inline void *M739IntPtr(M739VEC &v, s32 i)
{
    return M739IntBuf(v) + i;
}

static inline s32 &M739IntAt(M739VEC &v, s32 i)
{
    return *(s32 *)M739IntPtr(v, i);
}

/* True when the racer's team already pulled this item kind twice. */
extern "C" bool fn_1_B4A8(M739RACER *r, s32 kind)
{
    s32 team;
    s32 n;
    s32 count;
    s32 i;

    team = fn_1_337FC(&r->chr->slot);
    n = M739VecCount(lbl_1_bss_110[team]);
    count = 0;
    for (i = 0; i < n; i++) {
        if (M739IntAt(lbl_1_bss_110[team], i) == kind) {
            count++;
        }
    }
    return count >= 2;
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
static inline void M739VecCtor(M751INTVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

static inline void M739VecInit(M751INTVEC *v)
{
    M751INTVEC *self = v;

    M739VecCtor(self);
}
static inline s32 M739VecCount(M751INTVEC &v)
{
    return v.count;
}

static inline M739RACER **&M739RacerBuf(M751INTVEC &v)
{
    return (M739RACER **&)v.data;
}

static inline M739RACER *&M739RacerAt(M751INTVEC &v, s32 i)
{
    return M739RacerBuf(v)[i];
}

static inline Vec *&M739SVecBuf(M739SVEC &v)
{
    return (Vec *&)v.data;
}

static inline Vec *M739SVecEnd(M739SVEC &v)
{
    return M739SVecBuf(v) + v.count;
}

static inline void M739VecFree(void *p)
{
    fn_1_1BACC(p);
}

/* Collects the positions of every other racer. */
extern "C" void fn_1_B564(M739RACER *self, M739SVEC *out)
{
    M751INTVEC list;
    s32 n;
    s32 i;
    M739RACER *r;

    M739VecInit(&list);
    fn_1_2A2B8(0, (M751INTVEC *)&list);
    n = M739VecCount(list);
    for (i = 0; i < n; i++) {
        M739RACER *&slot = M739RacerAt(list, i);

        r = slot;
        if (r != self) {
            fn_1_4980(out, M739SVecEnd(*out), 1, &r->pos);
        }
    }
    if (list.data != 0) {
        M739VecFree(list.data);
    }
}
#pragma cplusplus reset

/* Racer destructor. */
M739RACER *fn_1_B640(M739RACER *r, s16 del)
{
    if (r != 0) {
        r->base.vtbl = (M739SOBJVTBL *)&lbl_1_data_3F4;
        if (&r->com != 0) {
            fn_1_1BACC(r->com);
        }
        fn_1_315FC(&r->hook, -1);
        if (&r->states != 0 && &r->states != 0) {
            SPRNODE **p = SprRoot((SPRCACHE *)&r->states);

            if (*p != 0) {
                SPRNODE **q = SprRoot((SPRCACHE *)&r->states);

                fn_1_BB0C((SPRCACHE *)&r->states, *q);
            }
        }
        fn_1_1E220(&r->focus, -1);
        fn_1_29748(r, 0);
        if (del > 0) {
            fn_1_1BACC(r);
        }
    }
    return r;
}

/* Deleting destructor of an owning pointer. */
void **fn_1_B718(void **p, s16 del)
{
    if (p != 0) {
        fn_1_1BACC(*p);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

SPRCACHE *fn_1_B76C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_BB0C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/* operator delete(allocator, ptr) forwarders. */

void fn_1_B7F0(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void fn_1_B818(void *a, void *b) { }

SPRCACHE *fn_1_B81C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_BB0C(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_B898 {
/* State map operator[]: finds the state, inserting an empty (default constructed, uninitialised) one when
   missing; returns the pair. */
struct __raw40 {
    u32 w[10];
};
struct __val40 : __raw40 {
    __val40() {}
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40> > __map40;
/* the node insert (fn_1_BFB8), seen with its C++ parameter types */
extern "C" __map40::node *fn_1_BFB8(__map40 *self, __node_base *parent, bool left, bool update_front, const __pair40 &value);
extern "C" __pair40 *fn_1_B898(__map40 *self, const s32 &key)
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
        return &fn_1_BFB8(self, parent, left, update_front, __pair40(key, __val40()))->value;
    }
    return &pred->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */

#pragma cplusplus on
namespace std {
namespace __fn_1_BA00 {
extern "C" __iterator fn_1_BA00(__int_map *self, const s32 &key)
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

void fn_1_BB0C(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_BF74(m);      fn_1_BF6C((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_BF74(m);      fn_1_BF6C((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_C788(m);      fn_1_C784(&m->root);      fn_1_1BACC(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_BF74(m);      fn_1_BF6C((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_BB0C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_BB0C(m, (c)->right);      }      fn_1_B818(fn_1_BF74(m), &(c)->pair);      fn_1_B7F0(fn_1_BF6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_BF74(m);      fn_1_BF6C((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_C788(m);      fn_1_C784(&m->root);      fn_1_1BACC(a);
    }
    (void)n;
    fn_1_1BACC(n);
}

#pragma dont_inline off
void *fn_1_BF6C(u8 *p)
{
    return p + 4;
}

void *fn_1_BF74(void *a) { return a; }

#pragma dont_inline on
/* Map constructor: returns this. */
SPRCACHE *fn_1_BF78(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_BFB8 {
/* State map node insert: allocates a node under `parent`, links it and rebalances. */
extern "C" char lbl_1_data_43B[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_421[];
struct __raw40 {
    u32 w[10];
};
typedef pair<s32, __raw40> __pair40;
typedef __tree<__pair40, __map_compare<s32, __pair40>, lbl_1_data_421> __map40;
extern "C" __map40::node *fn_1_BFB8(__map40 *self, __map40::node *parent, bool left, bool first, const __pair40 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_43B);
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
    fn_1_C168(added, self->root());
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
namespace __fn_1_C168 {
extern "C" void fn_1_C670(__node_base *p, __node_base *&root);
extern "C" void fn_1_C5A8(__node_base *p, __node_base *&root);
extern "C" void fn_1_C168(__node_base *p, __node_base *root)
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
                    fn_1_C670(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_C5A8(p->parent->parent, root);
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
                    fn_1_C5A8(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_C670(p->parent->parent, root);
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

void fn_1_C5A8(SPRNODE *x, SPRNODE **root)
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

void fn_1_C670(SPRNODE *x, SPRNODE **root)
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

/* Frames to whole seconds. */
#pragma dont_inline on
s32 fn_1_C738(s32 frames)
{
    return (1.0 / 60.0) * frames;
}
#pragma dont_inline reset

void fn_1_C784(void *a) { }

void fn_1_C788(void *a) { }

/* Empty item handle (constructor). */
static inline M739ITEMH *M739HandleCtor(M739ITEMH *h)
{
    h->id = 0;
    return h;
}

/* COM driver constructor. */
M739CPU *fn_1_C78C(M739CPU *c, M739RACER *r)
{
    c->racer = r;
    M739HandleCtor(&c->target);
    c->level = fn_1_33844(&r->chr->slot);
    c->unk28 = 0;
    c->lastState = r->state;
    c->waitUntil = lbl_1_bss_50;
    return c;
}

/* COM driver update. Builds a virtual stick from attraction to a goal and repulsion from the other racers, the
 * pillars and the field edge. After a state change weaker COMs (level < 2) hesitate 0.3 s per missing level. */
#pragma cplusplus on
static inline void M739HandleClear(M739ITEMH &h)
{
    M739ITEMH none;

    none.id = 0;
    h = none;
}
#pragma auto_inline off
extern "C" void fn_1_C7FC(M739CPU *c)
{
    c->stick.x = 0.0f;
    c->stick.y = 0.0f;
    c->stick.z = 0.0f;
    if (c->waitUntil > lbl_1_bss_50) {
        fn_1_D4D4(c->racer, &c->stick);
        return;
    }
    bool changed = c->lastState != c->racer->state;

    if (changed) {
        c->lastState = c->racer->state;
        switch (c->racer->state) {
        case RACER_IDLE:
        case RACER_RAKUTAN:
        case RACER_IDLE2:
        case RACER_THROW:
        case RACER_OSHIOKI:
            if (c->level < 2) {
                c->waitUntil = lbl_1_bss_50 + 0.3f * (3 - c->level);
            }
            break;
        }
    }
    switch (c->racer->state) {
    case RACER_IDLE:
    case RACER_WALK:
        if (!fn_1_CBCC(c, c->target)) {
            fn_1_CAA4(c);
        } else {
            fn_1_CC60(c);
        }
        break;
    case RACER_IDLE2:
    case RACER_CARRY:
        fn_1_CCE8(c);
        break;
    case RACER_THROW:
    case RACER_OSHIOKI:
        M739HandleClear(c->target);
        break;
    case RACER_GOHOME:
        M739VecSetV(&c->goal, &c->racer->startPos);
        fn_1_CD98(c, 1.2f);
        fn_1_D03C(c, 0.6f);
        break;
    }
    fn_1_D4D4(c->racer, &c->stick);
}
#pragma auto_inline reset
#pragma cplusplus reset

/* Adds a scaled vector to the virtual stick. */
void fn_1_CA4C(M739CPU *c, Vec *v, f32 s)
{
    PSVECScale(v, v, s);
    PSVECAdd(v, &c->stick, &c->stick);
}

#pragma dont_inline on
/* Picks the nearest item ahead whose kind the team still wants. */
#pragma dont_inline off
#pragma inline_max_size(60)
#pragma cplusplus on
namespace __fn_1_CAA4 {
static inline Vec *Dir(M739HEADING *h)
{
    return &h->dir;
}
static inline Vec *FocusPos(M739ITEM *item)
{
    return &item->focus.pos;
}
static inline void VecSet(Vec &dst, const Vec &src)
{
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}
extern "C" void fn_1_CAA4(M739CPU *c)
{
    s32 mask = 0;
    s32 kind;
    M739ITEMH got;

    for (kind = 0; kind < 3; kind++) {
        if (!fn_1_B4A8(c->racer, kind)) {
            mask |= 1 << kind;
        }
    }
    fn_1_F87C(&got, &c->racer->pos, Dir(&c->racer->head), 10000.0f, -1.0f, mask);
    c->target = got;
    if (fn_1_CBCC(c, c->target)) {
        VecSet(c->goal, *FocusPos(fn_1_EEA0(c->target)));
    } else {
        M739HandleClear(c->target);
    }
}
}
#pragma cplusplus reset
#pragma inline_max_size(512)
#pragma dont_inline reset

/* Is the item still there and wanted by the team? */
#pragma dont_inline off
#pragma cplusplus on
static inline s32 M739ItemKind(const M739ITEMH &h)
{
    M739ITEM *item = fn_1_EEE4(h);

    return item->kind;
}

#pragma inline_max_size(60)
extern "C" bool fn_1_CBCC(M739CPU *c, M739ITEMH h)
{
    return fn_1_EEE4(h) != 0 && !fn_1_B4A8(c->racer, M739ItemKind(h));
}
#pragma inline_max_size(512)
#pragma cplusplus reset

/* Heads for the chosen item (higher levels avoid the others less). */
void fn_1_CC60(M739CPU *c)
{
    if (c->level <= 1) {
        fn_1_CD98(c, 0.9f);
        fn_1_D03C(c, 1.6f);
    } else {
        fn_1_CD98(c, 0.9f);
        fn_1_D03C(c, 0.6f);
    }
}

/* Carries the item to the team's throw spot. */
void fn_1_CCE8(M739CPU *c)
{
    s32 team = fn_1_337FC(&c->racer->chr->slot);

    c->goal.x = lbl_1_rodata_2F8[team].x;
    c->goal.y = lbl_1_rodata_2F8[team].y;
    c->goal.z = lbl_1_rodata_2F8[team].z;
    fn_1_CD98(c, 1.3f);
    fn_1_D03C(c, 0.6f);
}

#pragma dont_inline off
/* Attraction to the goal ((distance / 100) ^ 0.3); presses A when the wanted item is within 100 (idle / walk) or
 * when the throw is possible (idle2 / carry). */
#pragma cplusplus on
namespace __fn_1_CD98 {
extern "C" u8 fn_1_AA3C(M739RACER *r); /* out of line */
extern "C" bool fn_1_B4A8(M739RACER *r, s32 kind); /* out of line */
static inline f32 Mag(Vec *v)
{
    return PSVECMag(v);
}
static inline double Square(const double &x)
{
    return x * x;
}
static inline f32 SquareDistance(Vec *a, Vec *b)
{
    return PSVECSquareDistance(a, b);
}
/* How close the wanted item must be before the COM presses A. */
static inline double GrabRange(void)
{
    return 100.0;
}
static inline Vec *FocusPos(M739ITEM *item)
{
    return &item->focus.pos;
}
static inline s32 ItemKind(const M739ITEMH &h)
{
    M739ITEM *item = fn_1_EEE4(h);

    return item->kind;
}
static inline bool Wanted(M739CPU *c, M739ITEMH h)
{
    return fn_1_EEE4(h) != 0 && !fn_1_B4A8(c->racer, ItemKind(h));
}
static inline void Press(u8 &btn, u8 bits)
{
    btn |= bits;
}
/* Whether the CPU racer still wants the item it goes for. */
static inline bool Wants(M739CPU *c, M739ITEMH h)
{
    return fn_1_EEE4(h) != 0 && !__fn_1_CD98::fn_1_B4A8(c->racer, M739ItemKindOf(fn_1_EEE4(h)));
}
extern "C" void fn_1_CD98(M739CPU *c, f32 w)
{
    Vec d;
    f32 mag;
    f64 f;

    if (w <= 0.0f) {
        return;
    }
    {
        Vec *pos = &c->racer->pos;

        PSVECSubtract(pos, &c->goal, &d);
    }
    mag = Mag(&d);
    f = -pow(mag / 100.0, 0.3);
    PSVECScale(&d, &d, f / mag);
    if (lbl_1_bss_140) {
        switch (c->racer->state) {
        case RACER_IDLE:
        case RACER_WALK:
            if (Wants(c, c->target)) {
                if (!(SquareDistance(FocusPos(fn_1_EEE4(c->target)), &c->racer->pos) > Square(GrabRange()))) {
                    u8 &btn = c->racer->btnA;

                    btn = btn | 1;
                }
            }
            break;
        case RACER_IDLE2:
        case RACER_CARRY:
            {
                u8 &btn = c->racer->btnA;

                btn = btn | __fn_1_CD98::fn_1_AA3C(c->racer);
            }
            break;
        }
    }
    PSVECScale(&d, &d, w);
    PSVECAdd(&d, &c->stick, &c->stick);
}
}
#pragma cplusplus reset
#pragma inline_max_size(512)

#pragma dont_inline off
#pragma inline_max_size(60)
/* Repulsion from the other racers, the pillars (bss_E0) and the field edge (beyond radius 300 of 510). */
#pragma cplusplus on
namespace __fn_1_D03C {
static inline void SVecInit(M739SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void SVecCtor(M739SVEC *v)
{
    M739SVEC *self = v; // MATCH HACK

    SVecInit(self);
}
static inline u32 SVecCount(M739SVEC *v)
{
    return v->count;
}
static inline void Sub(Vec *a, const Vec *b, Vec *out)
{
    PSVECSubtract(a, b, out);
}
static inline f32 Mag(Vec *v)
{
    return PSVECMag(v);
}
/* 0.05 / x^3 + -0 / x^0 with x = gap / 100 (the fn_1_D2A4 falloff with a weaker gain). */
static inline f64 Falloff(f32 dist)
{
    return -0.0 / pow(dist / 100.0, 0.0) + 0.05 / pow(dist / 100.0, 3.0);
}
extern "C" void fn_1_D03C(M739CPU *c, f32 w)
{
    M739SVEC others;
    Vec acc;
    Vec d;
    f32 radius;
    f32 mag;
    f32 gap;
    f64 f;

    if (w <= 0.0f) {
        return;
    }
    SVecCtor(&others);
    fn_1_B564(c->racer, &others);
    u32 n = SVecCount(&others); // MATCH HACK
    acc = lbl_1_rodata_328;
    fn_1_D2A4(&acc, &others, &c->racer->pos);
    fn_1_D2A4(&acc, &lbl_1_bss_E0, &c->racer->pos);
    radius = 510.0f;
    Sub(&c->racer->pos, &lbl_1_rodata_334, &d);
    d.y = 0.0f;
    mag = Mag(&d);
    if (mag > 300.0f) {
        gap = radius - mag;
        f = Falloff(gap);
        PSVECScale(&d, &d, -f / mag);
        PSVECAdd(&d, &acc, &acc);
    }
    PSVECScale(&acc, &acc, w);
    PSVECAdd(&acc, &c->stick, &c->stick);
    fn_1_4F30((M739VECV *)&others, 0);
}
}
#pragma cplusplus reset
#pragma inline_max_size(512)

/* Adds an inverse cube repulsion (3 / (distance / 100) ^ 3) from every point to `acc`. */
#pragma cplusplus on
namespace __fn_1_D2A4 {
static inline s32 PointCount(M739SVEC *v)
{
    return v->count;
}
static inline Vec *&PointData(M739SVEC *v)
{
    return (Vec *&)v->data;
}
static inline Vec &PointAt(M739SVEC *v, s32 i)
{
    return PointData(v)[i];
}
static inline f32 Mag(Vec *v)
{
    return PSVECMag(v);
}
/* 3 / x^3 + -0 / x^0 with x = distance / 100: a two-term inverse power falloff. */
static inline f64 Falloff(f32 dist)
{
    return -0.0 / pow(dist / 100.0, 0.0) + 3.0 / pow(dist / 100.0, 3.0);
}
extern "C" void fn_1_D2A4(Vec *acc, M739SVEC *points, Vec *pos)
{
    s32 n = PointCount(points);
    s32 i;
    Vec d;
    f32 mag;
    f64 f;

    for (i = 0; i < n; i++) {
        Vec &p = PointAt(points, i);

        PSVECSubtract(pos, &p, &d);
        mag = Mag(&d);
        f = Falloff(mag);
        PSVECScale(&d, &d, f / mag);
        PSVECAdd(&d, acc, acc);
    }
}
}
#pragma cplusplus reset

#pragma cplusplus on
static inline M739CPU *M739RacerCom(M739RACER *r)
{
    return r->com;
}

/* Owning pointer reset: frees the old COM driver. */
static inline void M739RacerSetCom(M739RACER *r, M739CPU *c)
{
    if (r->com != c) {
        fn_1_1BACC(r->com);
        r->com = c;
    }
}

/* com.reset(new M739CPU(r)) */
static inline void M739RacerNewCom(M739RACER *r)
{
    M739CPU *c = (M739CPU *)__nw__FUl(sizeof(M739CPU));

    if (c != 0) {
        c = fn_1_C78C(c, r);
    }
    M739RacerSetCom(r, c);
}

/* COM driver of a racer: created on first use, then updated. */
extern "C" void fn_1_D408(M739RACER *r)
{
    if (M739RacerCom(r) == 0) {
        M739RacerNewCom(r);
    } else {
        fn_1_C7FC(M739RacerCom(r));
    }
}
#pragma cplusplus reset

/* Feeds the virtual stick (XZ, clamped to length 1) to the racer. */
void fn_1_D4D4(M739RACER *r, Vec *stick)
{
    f32 mag;
    f32 len;

    stick->y = 0.0f;
    mag = PSVECMag(stick);
    len = mag;
    if (len > 1.0f) {
        PSVECScale(stick, stick, 1.0f / len);
        len = 1.0f;
    }
    r->stickX = stick->x;
    r->stickY = -stick->z;
    r->stickMag = len;
}

/* Heading constructor. */
M739HEADING *fn_1_D59C(M739HEADING *h)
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

/* Unit XZ vector of a yaw in degrees. */
extern f64 lbl_1_rodata_380;
extern f64 lbl_1_rodata_378;
extern f32 lbl_1_rodata_370;
#pragma dont_inline off
void fn_1_D650(f32 deg, Vec *out)
{
    deg = lbl_1_rodata_378 * deg / lbl_1_rodata_380;
    out->x = (f32)sin(deg);
    out->z = (f32)cos(deg);
    out->y = lbl_1_rodata_370;
}
#pragma dont_inline reset

/* Turns toward the target angle (720 deg/s) and updates the direction. */
void fn_1_D6E0(M739HEADING *h, f32 dt)
{
    f32 rad;

    h->angle += fn_1_2E168(h->targetAngle, h->angle, 720.0f * dt);
    fn_1_D650(h->angle, &h->dir);
}

/* Turns toward a point. */
void fn_1_D7A0(M739HEADING *h, Vec *target, u8 snap)
{
    f32 rad = atan2(target->x - h->pos.x, target->z - h->pos.z);

    fn_1_D838(h, 180.0 * (rad / M_PI), snap);
}

/* Sets the target angle (and the current one when snapping). */
void fn_1_D838(M739HEADING *h, f32 deg, u8 snap)
{
    h->targetAngle = deg;
    fn_1_D650(h->targetAngle, &h->targetDir);
    if (snap != 0) {
        h->angle = deg;
    }
}

/* Places a model at the heading's position and yaw. */
void fn_1_D8F4(M739HEADING *h, M739MODEL *m)
{
    fn_1_2EF40(m, &h->pos);
    fn_1_2F060(m, h->angle);
}

/* Face icon sprite of a player. */
s16 fn_1_D940(s32 player)
{
    s32 charNo = GwPlayerConf[player].charNo;

    return HuSprCreate(fn_1_1AB34(charNo + 0xBA0000), 90, 0);
}

/* Item icon sprite (kinds 0-1, 2-3, 4-5). */
s16 fn_1_D994(s32 kind)
{
    switch (kind) {
    case 0:
    case 1:
        return HuSprCreate(fn_1_1AB34(0x75001A), 90, 0);
    case 2:
    case 3:
        return HuSprCreate(fn_1_1AB34(0x75001B), 90, 0);
    case 4:
    case 5:
        return HuSprCreate(fn_1_1AB34(0x750019), 90, 0);
    }
    return 0;
}

/* Horizontal centre of a name window. */
f32 fn_1_DA38(M739WIN *w)
{
    return (fn_1_3754C(w) + fn_1_37618(w)) / 2.0f;
}

/* Team panel: name window of both players and two icons per item kind, dimmed until delivered. */
M739PANEL *fn_1_DA98(M739PANEL *p, s32 team, s32 playerA, s32 playerB)
{
    u8 charNo[2];
    f32 x;
    M739WIN *w;
    s32 i;

    p->grp = HuSprGrpCreate(6);
    p->grpWin = HuSprGrpCreate(2);
    x = (team == 0) ? 140.0f : 436.0f;
    charNo[0] = GwPlayerConf[playerA].charNo;
    charNo[1] = GwPlayerConf[playerB].charNo;
    if ((w = __nw__FUl(0x2C)) != 0) {
        w = fn_1_37364(w, 0x90, 0x20, charNo, 2);
    }
    p->win = w;
    fn_1_37A98(p->win, team);
    switch (team) {
    case 0:
        fn_1_376E0(p->win, -1000000.0f, -1000000.0f);
        break;
    case 1:
        fn_1_376E0(p->win, 1000000.0f, -1000000.0f);
        break;
    }
    fn_1_37AD8(p->win, 1.0f);
    for (i = 0; i < 6; i++) {
        HuSprGrpMemberSet(p->grp, i, fn_1_D994(i));
        HuSprPosSet(p->grp, i, 24.0 * (i - 2.5), 0.0f);
    }
    HuSprGrpPosSet(p->grp, fn_1_DA38(p->win), fn_1_37544(p->win));
    p->count[0] = 0;
    p->count[1] = 0;
    p->count[2] = 0;
    fn_1_DDC0(p);
    return p;
}

/* Lights one icon per delivered item (two per kind). */
void fn_1_DDC0(M739PANEL *p)
{
    s32 i;
    u8 c;

    for (i = 0; i < 6; i++) {
        c = 0x66;
        if (p->count[i / 2] >= (i & 1) + 1) {
            c = 0xFF;
        }
        HuSprColorSet(p->grp, i, c, c, c);
    }
}

/* Owning pointer reset: frees the old panel. */
static inline void M739PanelSet(s32 team, M739PANEL *p)
{
    M739PANEL *self = p;

    if (lbl_1_bss_1F8[team] != self) {
        fn_1_1BACC(lbl_1_bss_1F8[team]);
        lbl_1_bss_1F8[team] = self;
    }
}

/* Creates both team panels and enables delivery tracking. */
void fn_1_DE54(void)
{
    M739PANEL *p0;
    M739PANEL *p1;

    p0 = __nw__FUl(sizeof(M739PANEL));
    if (p0 != 0) {
        p0 = fn_1_DA98(p0, 0, lbl_1_bss_40[0], lbl_1_bss_40[1]);
    }
    M739PanelSet(0, p0);
    p1 = __nw__FUl(sizeof(M739PANEL));
    if (p1 != 0) {
        p1 = fn_1_DA98(p1, 1, lbl_1_bss_40[2], lbl_1_bss_40[3]);
    }
    M739PanelSet(1, p1);
    lbl_1_bss_1E8 = 1;
}

/* Panel update (nothing to do). */
void fn_1_E524(void)
{
    if (!*(volatile u8 *)&lbl_1_bss_1E8) {
        return;
    }
}

/* Team panel (the panel table owns them; see fn_1_E640). */
static inline M739PANEL *M739PanelGet(s32 team)
{
    return lbl_1_bss_1F8[team];
}

/* Counts a delivered item for the team (sound per side) and lights its icon. */
void fn_1_E53C(s32 team, s32 kind)
{
    if (!lbl_1_bss_1E8) {
        return;
    }
    if (team == 0) {
        fn_1_17EF8(0x627);
    } else {
        fn_1_17EF8(0x628);
    }
    {
        M739PANEL *panel = lbl_1_bss_1F8[team];

        panel->count[kind]++;
    }
    fn_1_DDC0(M739PanelGet(team));
}

/* Frees both team panels. */
void fn_1_E640(void)
{
    lbl_1_bss_1E8 = 0;
    if (lbl_1_bss_1F8[0] != (M739PANEL *)0) {
        fn_1_1BACC(lbl_1_bss_1F8[0]);
        lbl_1_bss_1F8[0] = 0;
    }
    if (lbl_1_bss_1F8[1] != (M739PANEL *)0) {
        fn_1_1BACC(lbl_1_bss_1F8[1]);
        lbl_1_bss_1F8[1] = 0;
    }
}

/* The team delivered two items of every kind (team finished). */
u8 fn_1_E6DC(s32 team)
{
    u8 done = 0;
    u8 two = 0;

    if ((u8)fn_1_E77C(team, 0) && (u8)fn_1_E77C(team, 1)) { // MATCH HACK
        two = 1;
    }
    if (two && (u8)fn_1_E77C(team, 2)) { // MATCH HACK
        done = 1;
    }
    return done;
}

/* The team delivered two items of this kind. */
s32 fn_1_E77C(s32 team, s32 kind)
{
    M739PANEL *panel;

    if (!lbl_1_bss_1E8) {
        return 0;
    }
    panel = lbl_1_bss_1F8[team];
    return panel->count[kind] >= 2;
}

/* Next kind the team still needs, rotating the starting kind on every call (0 when complete). */
s32 fn_1_E7E0(s32 team)
{
    s32 i;
    s32 kind;

    if (!lbl_1_bss_1E8) {
        return 0;
    }
    if (!lbl_1_bss_204) {
        lbl_1_bss_200 = 0;
        lbl_1_bss_204 = 1;
    }
    lbl_1_bss_200++;
    for (i = 0; i < 3; i++) {
        kind = (i + lbl_1_bss_200) % 3;
        if (!(u8)fn_1_E77C(team, kind)) { // MATCH HACK
            return kind;
        }
    }
    return 0;
}

#pragma dont_inline on
/* Static init: the two team panel holders (destroyed at exit). */
void fn_1_E924(void)
{
    void *zero;

    __construct_array(lbl_1_bss_1F8, fn_1_EA14, fn_1_E9C0, sizeof(M739PANEL *), 2);
    zero = 0;
    fn_1_1B7FC(zero, fn_1_E988, (void **)lbl_1_bss_1EC);
}

/* Static destructor of the two team panel holders. */
void fn_1_E988(void)
{
    __destroy_arr(lbl_1_bss_1F8, fn_1_E9C0, sizeof(M739PANEL *), 2);
}

#pragma dont_inline off
/* Team panel holder destructor (owning pointer). */
M739PANEL **fn_1_E9C0(M739PANEL **h, s16 del)
{
    if (h != 0) {
        fn_1_1BACC(*h);
        if (del > 0) {
            fn_1_1BACC(h);
        }
    }
    return h;
}

/* Item handle constructor (none). */
void fn_1_EA14(M739ITEMH *h)
{
    h->id = 0;
}

/* Resets a camera to the default pose. */
void fn_1_EA20(M739CAM *cam)
{
    fn_1_1DC08(cam, &lbl_1_data_458);
}

/* Smoothstep: 3t^2 - 2t^3. */
f32 fn_1_EA50(f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;

    return 3.0f * t2 - 2.0f * t3;
}

/* Camera object constructor (singleton in bss_1D0): working and output cameras at the default pose. */
M739CAMOBJ *fn_1_EAA8(M739CAMOBJ *c)
{
    void *p;

    fn_1_2966C(c, 0x8000);
    p = &c->offset;
    if (p != 0) {
        p = (u8 *)p - 0x10;
    }
    lbl_1_bss_1D0 = p;
    c->base.vtbl = (M739SOBJVTBL *)&lbl_1_data_480;
    fn_1_23F48(&c->out);
    fn_1_1DC08(&c->out.cam, &lbl_1_data_458);
    fn_1_1DC08(&c->work, &lbl_1_data_458);
    Hu3DCameraCreate(1);
    {
        Vec tmp = lbl_1_data_474;

        c->offset = tmp;
    }
    return c;
}

/* Camera object destructor. */
M739CAMOBJ *fn_1_EB7C(M739CAMOBJ *c, s16 del)
{
    if (c != 0) {
        c->base.vtbl = (M739SOBJVTBL *)&lbl_1_data_480;
        if (&c->offset != 0) {
            lbl_1_bss_1D0 = 0;
        }
        fn_1_29748(c, 0);
        if (del > 0) {
            fn_1_1BACC(c);
        }
    }
    return c;
}

/* Camera object draw: applies the output camera (and the second camera when flagged). */
void fn_1_EBFC(M739CAMOBJ *c)
{
    fn_1_23FAC(&c->out, 0, 1);
    if ((u8)((c->out.flags >> 7) & 1)) {
        fn_1_1C62C(&c->out.cam, 2);
    }
}

/* Camera object update: frames every focus point, then copies the result to the output camera. */
void fn_1_EC54(M739CAMOBJ *c)
{
    M739VIEW view;
    M739VEC list;
    M739VEC *lp;
    M739VEC *lq;

    fn_1_1D654(&view);
    lp = &list;
    lq = lp;
    lq->unk0 = 0;
    lq->count = 0;
    lq->data = 0;
    fn_1_1E274(&list, 0);
    fn_1_1DC08(&c->work, &lbl_1_data_458);
    fn_1_1D760(&view, 1);
    fn_1_1C6E4(&c->work, &view, &list);
    fn_1_1C62C(&c->work, 1);
    fn_1_23FB0(&c->out.cam, &c->work);
    if (list.data != 0) {
        void *d = list.data;

        fn_1_1BACC(d);
    }
}

#pragma dont_inline on
M739VEC *fn_1_ED24(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_EDB8(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* Singleton destructors: clear the global pointer. */

void *fn_1_EE44(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_1D0 = 0;
        if (del > 0) {
            fn_1_1BACC(((void *)p));
        }
    }
    return ((void *)p);
}

/* Item of a handle (the caller knows it is valid). */
M739ITEM *fn_1_EEA0(M739ITEMH h)
{
    return fn_1_EEE4(h);
}

#pragma cplusplus on
static inline u16 *&M739HGens(M739HTABLE *t)
{
    return t->gens;
}
static inline u16 &M739HGen(M739HTABLE *t, u32 i)
{
    return M739HGens(t)[i];
}
/* Slot index: the high half of the handle. */
static inline u32 M739HSlot(const M739ITEMH &h)
{
    return *(const u16 *)&h.id;
}
/* Generation: the low half of the handle. */
static inline s32 M739HGenOf(const M739ITEMH &h)
{
    return *((const u16 *)&h.id + 1);
}
static inline u32 M739HCount(M739HTABLE *t)
{
    return t->objs.count;
}
/* The non-const accessor forwards to the const one, as MSL's vector does. */
static inline void *const &M739VecAtC(const M739VEC &v, u32 i)
{
    return ((M739VEC &)v).data[i];
}
static inline void *&M739VecAt(M739VEC &v, u32 i)
{
    return (void *&)M739VecAtC(v, i);
}
static inline void *&M739HObj(M739HTABLE *t, u32 i)
{
    return M739VecAt(t->objs, i);
}

/* Object of a handle, or null when the handle is empty or stale. */
static inline void *M739HGet(M739HTABLE *t, M739ITEMH h)
{
    u32 idx;

    if (h.id == 0) {
        return 0;
    }
    idx = M739HSlot(h);
    if (idx >= M739HCount(t) || M739HGen(t, idx) != M739HGenOf(h)) {
        return 0;
    }
    return M739HObj(t, idx);
}

/* Item of a handle, or null when the handle is empty or stale. */
extern "C" M739ITEM *fn_1_EEE4(M739ITEMH h)
{
    return (M739ITEM *)M739HGet(&lbl_1_bss_214, h);
}
#pragma cplusplus reset

/* Item constructor: models, focus point at `pos`, hidden (scale 0), random yaw, linked into the item list and given
 * a handle. */
M739ITEM *fn_1_EFA4(M739ITEM *item, s32 kind, Vec *pos, u8 golden)
{
    f32 yaw;
    M739TWEEN t;
    M739TWEEN t2;

    item->kind = kind;
    item->handle.id = 0;
    __ct__12M739ModelObjFl(&item->model, fn_1_F3C4(kind));
    __ct__12M739ModelObjFl(&item->mark, fn_1_F374(kind, golden));
    fn_1_1E0DC(&item->focus, pos, 0);
    item->home = *pos;
    fn_1_4444(&item->scale, 0.0f, 0);
    fn_1_4444(&item->alpha, 0.0f, 0);
    item->golden = golden;
    item->next = lbl_1_bss_1CC;
    lbl_1_bss_1CC = item;
    item->vel.x = 0.0f;
    item->vel.y = 0.0f;
    item->vel.z = 0.0f;
    fn_1_2EE20(&item->mark, 1);
    yaw = fn_1_3485C(fn_1_11AD0(2.0f));
    C_QUATRotAxisRad(&item->rot, &lbl_1_rodata_3D0, yaw);
    fn_1_2F878(&item->model);
    item->holder = 0;
    fn_1_120C8(&lbl_1_bss_214, &item->handle, item);
    {
        f32 radius = lbl_1_rodata_3E4;

        item->focus.w = radius;
    }
    fn_1_4444(&t, 0.0f, 0);
    item->scale.limit = t.limit;
    item->scale.count = t.count;
    item->scale.cur = t.cur;
    item->scale.from = t.from;
    item->scale.to = t.to;
    item->state = ITEM_BURIED;
    item->flag6 = 0;
    item->done = 0;
    PSMTXIdentity(item->mtx);
    item->scaleXZ = 1.0f;
    item->scaleY = 1.0f;
    fn_1_4444(&t2, 1.0f, 0);
    item->alpha.limit = t2.limit;
    item->alpha.count = t2.count;
    item->alpha.cur = t2.cur;
    item->alpha.from = t2.from;
    item->alpha.to = t2.to;
    return item;
}

/* Time up: every item still in play fades out (held items are dropped first); buried ones also shrink. */
void fn_1_F238(void)
{
    M739ITEM *head;
    M739ITEM *item;
    M739ITEM *next;

    head = lbl_1_bss_1CC;
    for (item = head; item != 0; item = next) {
        if (!item->done) {
            if (item->holder != 0) {
                fn_1_10114(item);
                item->state = ITEM_GONE;
                fn_1_4488(&item->alpha, 1.0f, 0.0f, fn_1_45B4(1.0f));
            }
            if (item->state != ITEM_SHOWN) { /* was ITEM_BURIED; the target compares with 1 */
                fn_1_4444(&item->scale, 0.0f, fn_1_45B4(1.25f));
                fn_1_4488(&item->alpha, 1.0f, 0.0f, fn_1_45B4(1.0f));
            }
        }
        next = item->next;
    }
}

/* Model id of the item's shadow / ground mark by kind. */
s32 fn_1_F374(s32 kind, u8 golden)
{
    switch (kind) {
    case 2:
        return 0x750010;
    case 1:
        return 0x750016;
    case 0:
        return 0x750013;
    }
    return 0;
}

/* Model id of the item by kind. */
s32 fn_1_F3C4(s32 kind)
{
    switch (kind) {
    case 2:
        return 0x75000E;
    case 1:
        return 0x750014;
    case 0:
        return 0x750011;
    }
    return 0;
}

/* Model id of the golden item by kind. */
s32 fn_1_F414(s32 kind)
{
    switch (kind) {
    case 2:
        return 0x75000F;
    case 1:
        return 0x750015;
    case 0:
        return 0x750012;
    }
    return 0;
}

/* Item destructor: unlinks it, frees the handle, focus point and models. */
M739ITEM *fn_1_F464(M739ITEM *item, s16 del)
{
    M739ITEM **pp;

    if (item != 0) {
        for (pp = &lbl_1_bss_1CC; *pp != item; pp = &(*pp)->next) {
        }
        *pp = item->next;
        fn_1_12050(&lbl_1_bss_214, &item->handle);
        fn_1_1E220(&item->focus, -1);
        MODEL_DTOR(&item->mark);
        MODEL_DTOR(&item->model);
        if (del > 0) {
            fn_1_1BACC(item);
        }
    }
    return item;
}

#pragma cplusplus on
namespace __fn_1_F540 {
static inline void TweenCopy(M739TWEEN &dst, const M739TWEEN &src)
{
    dst.limit = src.limit;
    dst.count = src.count;
    dst.cur = src.cur;
    dst.from = src.from;
    dst.to = src.to;
}
/* The item as its C++ class. */
struct M739ItemObj {
    /* 0x00 */ M739ITEM i;
    M739ItemObj(s32 kind, Vec *pos, u8 golden)
    {
        f32 radius;
        f32 yaw;
        M739TWEEN t;
        M739TWEEN t2;

        i.kind = kind;
        i.handle.id = 0;
        __ct__12M739ModelObjFl(&i.model, fn_1_F3C4(kind));
        __ct__12M739ModelObjFl(&i.mark, fn_1_F374(kind, golden));
        fn_1_1E0DC(&i.focus, pos, 0);
        i.home = *pos;
        fn_1_4444(&i.scale, 0.0f, 0);
        fn_1_4444(&i.alpha, 0.0f, 0);
        i.golden = golden;
        i.next = lbl_1_bss_1CC;
        lbl_1_bss_1CC = &i;
        i.vel.x = 0.0f;
        i.vel.y = 0.0f;
        i.vel.z = 0.0f;
        fn_1_2EE20(&i.mark, 1);
        yaw = fn_1_3485C(fn_1_11AD0(2.0f));
        C_QUATRotAxisRad(&i.rot, &lbl_1_rodata_3D0, yaw);
        fn_1_2F878(&i.model);
        i.holder = 0;
        fn_1_120C8(&lbl_1_bss_214, &i.handle, &i);
        radius = lbl_1_rodata_3E4;
        i.focus.w = radius;
        fn_1_4444(&t, 0.0f, 0);
        i.scale.limit = t.limit;
        i.scale.count = t.count;
        i.scale.cur = t.cur;
        i.scale.from = t.from;
        i.scale.to = t.to;
        i.state = ITEM_BURIED;
        i.flag6 = 0;
        i.done = 0;
        PSMTXIdentity(i.mtx);
        i.scaleXZ = 1.0f;
        i.scaleY = 1.0f;
        fn_1_4444(&t2, 1.0f, 0);
        i.alpha.limit = t2.limit;
        i.alpha.count = t2.count;
        i.alpha.cur = t2.cur;
        i.alpha.from = t2.from;
        i.alpha.to = t2.to;
    }
};

extern "C" M739HRet fn_1_F540(s32 kind, Vec *pos, u8 golden)
{
    M739ItemObj *item = new M739ItemObj(kind, pos, golden);

    return item->i.handle;
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace __fn_1_FAC8 {
/* Nearest buried item of the kinds in `mask` within `range` whose direction from `pos` has a dot product with
 * `dir` of at least `cosLimit`. */
static inline M739ITEM *M739ItemFirst(void)
{
    return lbl_1_bss_1CC;
}
static inline M739ITEM *M739ItemNextP(M739ITEM *item)
{
    return item->next;
}
static inline Vec *M739ItemPosP(M739ITEM *item)
{
    return &item->focus.pos;
}
static inline void M739VecSubF(Vec *a, Vec *b, Vec *out)
{
    PSVECSubtract(a, b, out);
}
static inline f32 M739VecDotF(Vec *a, Vec *b)
{
    return PSVECDotProduct(a, b);
}
extern "C" M739HRet fn_1_F87C(Vec *pos, Vec *dir, f32 range, f32 cosLimit, s32 mask)
{
    M739ITEM *item;
    M739ITEM *best;
    f32 bestDist;
    f32 dist;
    Vec d;

    item = M739ItemFirst();
    best = 0;
    bestDist = 2.0f * range;
    for (; item != 0; item = M739ItemNextP(item)) {
        if (item->state != ITEM_SHOWN || !((1 << item->kind) & mask)) {
            continue;
        }
        M739VecSubF(M739ItemPosP(item), pos, &d);
        dist = M739VecMag(&d);
        if (dist > range) {
            continue;
        }
        if (M739VecDotF(&d, dir) / dist < cosLimit) {
            continue;
        }
        if (dist < bestDist) {
            best = item;
            bestDist = dist;
        }
    }
    if (best != 0) {
        return best->handle;
    }
    return M739HRet(0);
}
}
#pragma cplusplus reset

/* Drops the item and destroys it. */
void fn_1_F9F8(M739ITEM *item)
{
    fn_1_10114(item);
    fn_1_F464(item, 1);
}

/* Pulls an item: it gets a new handle and becomes "pulled" (state 2). */
#pragma cplusplus on
namespace __fn_1_FAC8 {
extern "C" M739HRet fn_1_FAC8(M739ITEMH h)
{
    M739ITEM *item = fn_1_EEA0(h);

    fn_1_12050(&lbl_1_bss_214, &item->handle);
    fn_1_120C8(&lbl_1_bss_214, &item->handle, item);
    item->state = ITEM_PULLED;
    return item->handle;
}

/* Takes the pulled item out of the ground: new handle, flag 6 set. */
extern "C" M739HRet fn_1_FBF0(M739ITEMH h)
{
    M739ITEM *item = fn_1_EEA0(h);

    fn_1_12050(&lbl_1_bss_214, &item->handle);
    fn_1_120C8(&lbl_1_bss_214, &item->handle, item);
    item->state = ITEM_PULLED;
    item->flag6 = 1;
    return item->handle;
}
}
#pragma cplusplus reset

/* Shows a buried item (state 1, can be pulled). */
void fn_1_FD28(M739ITEMH h)
{
    M739ITEM *item = fn_1_EEA0(h);

    item->state = ITEM_SHOWN;
}


/* Attaches the item to a hook node (a racer's hand). A golden item switches to its golden model and animates. */
void fn_1_FE08(M739ITEMH h, M739TRACKNODE *hook)
{
    M739ITEM *item = fn_1_EEA0(h);

    item->holder = hook;
    if (!item->golden) {
        fn_1_2EE58(&item->mark, 1);
        fn_1_2F878(&item->mark);
    } else {
        fn_1_2E9B8(&item->model, fn_1_F414(item->kind));
        fn_1_2FF7C(&item->model, 0.6f, 1);
    }
    fn_1_3182C(hook);
    fn_1_1E204(&item->focus.pos.x, &M739NodePos(hook)->x);
    if (M739ItemKindOf(item) != 1) {
        item->focus.pos.y -= 40.0f;
    }
    fn_1_316F0(hook, item->mtx);
}

/* Attaches a delivered item to a track node; it stays there for good. */
void fn_1_FFF4(M739ITEMH h, M739TRACKNODE *node)
{
    M739ITEM *item = fn_1_EEA0(h);
    Mtx *m1; /* assigned, never read */
    Mtx *m2;

    m1 = fn_1_2F380(&item->model);
    m2 = fn_1_2F380(&item->mark);
    fn_1_3182C(node);
    fn_1_316F0(node, item->mtx);
    item->done = 1;
}

/* Detaches the item from its holder, keeping its world position. */
void fn_1_10114(M739ITEM *item)
{
    if (item->holder != 0) {
        fn_1_3177C(item->holder, item->mtx);
        PSMTXMultVec(item->mtx, &item->focus.pos, &item->focus.pos);
        PSMTXIdentity(item->mtx);
        item->holder = 0;
    }
}

/* Frames until a body thrown up at `vy` from height `y` falls back to `floor` (at most 10 s). */
f32 fn_1_10174(f32 vy, f32 y, f32 floor)
{
    f32 frames = 0.0f;

    while (frames < (f32)fn_1_F4(10)) {
        y += vy;
        vy -= lbl_1_bss_248;
        frames += 1.0f;
        if (vy < 0.0f && y <= floor) {
            break;
        }
    }
    return frames;
}

/* Throws the item in an arc to `target` (lands there exactly). */
void fn_1_1025C(M739ITEM *item, Vec *target)
{
    f32 vy = 16.666666f;
    f32 frames;

    item->home.x = target->x;
    item->home.y = target->y;
    item->home.z = target->z;
    frames = fn_1_10174(vy, item->focus.pos.y, target->y);
    PSVECSubtract(target, &item->focus.pos, &item->vel);
    PSVECScale(&item->vel, &item->vel, 1.0f / frames);
    item->vel.y = vy;
    fn_1_4444(&item->scale, 1.0f, 8);
    item->state = ITEM_FLYING;
    if (target->x < 0.0f) {
        fn_1_17EF8(0x623);
    } else {
        fn_1_17EF8(0x624);
    }
}

/* Updates every item. */
void fn_1_1043C(void)
{
    M739ITEM *head;
    M739ITEM *item;
    M739ITEM *next;

    head = lbl_1_bss_1CC;
    for (item = head; item != 0; item = next) {
        fn_1_1085C(item);
        next = item->next;
    }
}

/* Shows an item. */
void fn_1_1049C(M739ITEM *item)
{
    item->state = ITEM_SHOWN;
}

/* Ground squash: a shown item near a hole (bss_F8, within 120) is flattened; otherwise it springs back. */
#pragma cplusplus on
static inline Vec &M739SVecAt(M739SVEC *v, s32 i)
{
    return ((Vec *)v->data)[i];
}
static inline void M739MtxScaleApply(Mtx src, Mtx dst, f32 x, f32 y, f32 z)
{
    PSMTXScaleApply(src, dst, x, y, z);
}
static inline void M739MtxTrans(Mtx m, f32 x, f32 y, f32 z)
{
    PSMTXTransApply(m, m, x, y, z);
}

static inline void M739MtxTransApply(Mtx src, Mtx dst, f32 x, f32 y, f32 z)
{
    PSMTXTransApply(src, dst, x, y, z);
}
static inline void M739MtxTransV(Mtx m, const Vec &v)
{
    M739MtxTrans(m, v.x, v.y, v.z);
}
static inline s32 M739SVecCount(M739SVEC *v)
{
    return v->count;
}
/* Vector class of the original C++ code: difference constructor and length. */
struct M739Vec3Data {
    f32 x, y, z;
};
struct M739Vec3 : public M739Vec3Data {
    M739Vec3(const Vec &a, const Vec &b)
    {
        PSVECSubtract(&a, &b, (Vec *)this);
    }
    f32 Length() const
    {
        return PSVECMag((const Vec *)this);
    }
};
static inline f32 M739Dist(const Vec &a, const Vec &b)
{
    M739Vec3 d(a, b);

    return d.Length();
}
extern "C" void fn_1_104A8(M739ITEM *item)
{
    f32 range;
    f32 best;
    f32 dist;
    f32 t;
    s32 n;
    s32 i;

    if (item->state == ITEM_SHOWN) {
        range = 120.00001f;
        best = range;
        n = M739SVecCount(&lbl_1_bss_F8);
        for (i = 0; i < n; i++) {
            dist = M739Dist(M739SVecAt(&lbl_1_bss_F8, i), item->focus.pos);
            if (dist < best) {
                best = dist;
            }
        }
        t = 1.0 - pow(best / range, 2.2);
        item->scaleY = 1.0f - 0.98f * t;
    } else {
        item->scaleY *= 1.1f;
        if (item->scaleY > 1.0f) {
            item->scaleY = 1.0f;
        }
    }
}

/* Flight: falls under gravity until it reaches the landing point, then rests there. */
extern "C" void fn_1_10658(M739ITEM *item)
{
    if (M739Dist(item->focus.pos, item->home) > 40.0f) {
        if (item->focus.pos.y > 0.0f) {
            item->vel.y -= lbl_1_bss_248;
        }
        PSVECAdd(&item->vel, &item->focus.pos, &item->focus.pos);
    } else {
        item->scaleY = 1.0f;
        fn_1_1E204(&item->focus.pos.x, &item->home.x);
        item->state = item->flag6 ? ITEM_PULLED : ITEM_SHOWN;
    }
}

/* Gone: spins and rises. */
/* `x` half turns in radians. */
static inline f64 M739HalfTurns(f64 x)
{
    return fn_1_11AE8(x);
}
static inline void M739QuatRot(Quaternion *q, const Vec &axis, f32 rad)
{
    C_QUATRotAxisRad(q, &axis, rad);
}

extern "C" void fn_1_1076C(M739ITEM *item)
{
    Quaternion q;

    M739QuatRot(&q, lbl_1_rodata_420, M739HalfTurns(0.1));
    PSQUATMultiply(&q, &item->rot, &item->rot);
    fn_800A7FB0(&item->rot, &item->rot);
    item->focus.pos.y += 10.0;
}

/* dst = rotation(q) * src. */
extern "C" void fn_1_10818(MtxPtr src, MtxPtr dst, Quaternion *q)
{
    Mtx m;

    PSMTXQuat(m, q);
    PSMTXConcat(m, src, dst);
}

/* Item update: state step, rolling while moving, fade, then the model matrices (scale, rotation, position,
 * holder) and the emerge animation driven by the scale tween. */
extern "C" void fn_1_1085C(M739ITEM *item)
{
    Vec down;
    Quaternion roll;
    Mtx m;
    Mtx rot;

    switch (item->state) {
    case ITEM_BURIED:
        item->state = ITEM_SHOWN;
        break;
    case ITEM_SHOWN:
        fn_1_104A8(item);
        break;
    case ITEM_PULLED:
        fn_1_104A8(item);
        break;
    case ITEM_FLYING:
        fn_1_10658(item);
        break;
    case ITEM_GONE:
        fn_1_1076C(item);
        break;
    }
    if (M739VecMag(&item->vel) > 1.0f) {
        fn_1_2E2CC(&down, &item->rot, -'Y');
        fn_1_2E500(&roll, &down, &item->vel);
        PSQUATMultiply(&roll, &item->rot, &item->rot);
        fn_800A7FB0(&item->rot, &item->rot);
    }
    if (item->alpha.count <= item->alpha.limit) {
        item->scaleXZ = item->scaleY = fn_1_44BC(&item->alpha);
        fn_1_2F17C(&item->model, item->scaleXZ);
        fn_1_2F17C(&item->mark, item->scaleXZ);
    }
    PSMTXIdentity(m);
    M739MtxScaleApply(m, m, item->scaleXZ, item->scaleY, item->scaleXZ);
    PSMTXQuat(rot, &item->rot);
    PSMTXConcat(rot, m, m);
    M739MtxTransV(m, item->focus.pos);
    PSMTXConcat(item->mtx, m, m);
    Mtx *modelMtx = fn_1_2F380(&item->model);
    Mtx *markMtx = fn_1_2F380(&item->mark);
    PSMTXCopy(m, *modelMtx);
    PSMTXCopy(m, *markMtx);
    Hu3DData[M739ModelId(&item->model)].clusterTime[0] = fn_1_44BC(&item->scale) * fn_1_2FEE0(&item->model);
}
#pragma cplusplus reset

/* Is the point near a pillar (bss_C8, within 120) or inside a team's throw lane? */
#pragma cplusplus on
extern "C" u8 fn_1_10EF0(Vec *pos)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (M739Dist(*pos, M739SVecAt(&lbl_1_bss_C8, i)) < 120.00001f) {
            return 1;
        }
    }
    M739P2 pt = { 0.0f, 0.0f };

    pt.x = pos->x;
    pt.z = pos->z;
    if (fn_1_14A04(lbl_1_bss_130[0], &pt.x) || fn_1_14A04(lbl_1_bss_130[1], &pt.x)) {
        return 1;
    }
    return 0;
}
#pragma cplusplus reset

/* Is the point on one of the three paths (spokes at 0, 120 and 240 degrees, half width 70)? */
static inline f32 M739Dot(Vec *a, Vec *b)
{
    return PSVECDotProduct(a, b);
}
static inline f64 M739Fabs(f64 x)
{
    return fabs(x);
}

u8 fn_1_11024(Vec *pos)
{
    s32 i;
    f32 a;
    f32 s;
    f32 c;
    Vec along;
    Vec across;

    for (i = 0; i < 3; i++) {
        a = (2.0 * M_PI * i) / 3.0;
        s = sin(a);
        c = cos(a);
        along = lbl_1_rodata_448;
        along.x = s;
        along.z = c;
        across = lbl_1_rodata_454;
        across.x = -c;
        across.z = s;
        if (M739Dot(&along, pos) > 0.0f && M739Fabs(M739Dot(&across, pos)) < 70.0) {
            return 1;
        }
    }
    return 0;
}

/* Is the spot unusable for an item: on a path, near a pillar, in a throw lane or within `minDist` of a placed
 * item? */
#pragma cplusplus on
static inline void *&M739SVecData(M739SVEC *v)
{
    return v->data;
}
static inline Vec &M739SVecElem(M739SVEC *v, s32 i)
{
    return ((Vec *)M739SVecData(v))[i];
}
extern "C" u8 fn_1_111FC(M739SVEC *placed, Vec *pos, f32 minDist)
{
    s32 n;
    s32 i;

    if (fn_1_11024(pos) || fn_1_10EF0(pos)) {
        return 1;
    }
    n = M739SVecCount(placed);
    for (i = 0; i < n; i++) {
        if (M739Dist(*pos, M739SVecElem(placed, i)) < minDist) {
            return 1;
        }
    }
    return 0;
}

/* Scatters `n` item spots in the 120 degree sector `sector` within radius 500, at least `minDist` apart (the
 * spacing shrinks by 4% after every 50 failed tries). */
extern "C" void fn_1_115A8(s32 sector, M739SVEC *out, u32 n, f32 minDist)
{
    f32 dist;
    s32 tries;
    f32 a;
    f32 r;
    Vec pos;

    fn_1_4FBC(out);
    while (M739SVecCount(out) < n) {
        dist = minDist;
        tries = 0;
        do {
            a = fn_1_34894(0.0f, 2.0943952f);
            a += 2.0943951023931953 * sector;
            r = fn_1_34894(0.0f, 500.0f);
            pos.x = r * sin(a);
            pos.y = 0.0f;
            pos.z = r * cos(a);
            if (++tries > 50) {
                dist *= 0.96f;
                tries = 0;
            }
        } while (fn_1_111FC(out, &pos, dist));
        fn_1_4980(out, M739SVecEnd(*out), 1, &pos);
    }
}
#pragma cplusplus reset

#pragma dont_inline on
f32 fn_1_11AD0(f32 x)
{
    return 3.141592653589793 * x;
}

f64 fn_1_11AE8(f64 sec)
{
    return 3.141592653589793 * sec;
}
#pragma dont_inline reset

/* vector<s16>::insert(pos, n, value). */

#pragma cplusplus on
namespace std {
namespace __fn_1_11AFC {
extern "C" char lbl_1_data_4AD[];
extern "C" char lbl_1_data_490[];
extern "C" void fn_1_11AFC(__vector<u16, lbl_1_data_4AD> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_490);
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
M739VEC *fn_1_11EAC(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        void **const *p = &thisP->data;

        if (*p != 0) {
            void ***q = &thisP->data;
            void **d = *q;

            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_11F30(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_11FC4(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

/* Frees a handle: its slot's generation is cleared and the slot queued for reuse. */
#pragma dont_inline off
#pragma cplusplus on
/* Clears the slot generation and queues the slot for reuse. */
static inline void M739HFreeSlot(M739HTABLE *t, u32 i)
{
    u16 slot;

    M739HGen(t, i) = 0;
    slot = i;
    fn_1_12AEC(&t->freeSlots, &slot);
}
extern "C" void fn_1_12050(M739HTABLE *t, M739ITEMH *h)
{
    M739ITEMH none;

    M739HFreeSlot(t, M739HSlot(*h));
    none.id = 0;
    *h = none;
    (void)h; // MATCH HACK
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Registers an object: reuses the last freed slot or appends a new one, and gives the object a fresh handle. */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_120C8 {
static inline u32 ObjCount(M739HTABLE *t)
{
    return t->objs.count;
}
static inline void **&ObjData(M739HTABLE *t)
{
    return t->objs.data;
}
static inline u16 *&GenData(M739HTABLE *t)
{
    return t->gens;
}
static inline u16 *GenEnd(M739HTABLE *t)
{
    return GenData(t) + t->gensCount;
}
static inline void **ObjEnd(M739HTABLE *t)
{
    return ObjData(t) + t->objs.count;
}
static inline u16 &GenAt(M739HTABLE *t, u32 i)
{
    return GenData(t)[i];
}
static inline void *const &ObjAtC(M739HTABLE *t, u32 i)
{
    return ObjData(t)[i];
}
static inline void *&ObjAt(M739HTABLE *t, u32 i)
{
    return (void *&)ObjAtC(t, i);
}
static inline void *&MapAt(M739CDEQUE *m, u32 i)
{
    return *fn_1_1F5C(m, i);
}
/* deque<u16>::back */
static inline u16 &SlotAt(M739DEQUE *d, u32 i)
{
    return ((u16 *)MapAt(&d->map, i / d->blockSize))[i % d->blockSize];
}
static inline u16 &SlotBack(M739DEQUE *d)
{
    return SlotAt(d, d->start + d->size - 1);
}
extern "C" void fn_1_120C8(M739HTABLE *t, M739ITEMH *h, void *obj)
{
    u32 idx;

    if (t->freeSlots.size == 0) {
        idx = ObjCount(t);
        u16 gen = fn_1_12868(h, idx);

        fn_1_11AFC((M739S16VEC *)&t->gensCap, GenEnd(t), 1, &gen);
        fn_1_45C8((M751INTVEC *)&t->objs, (s32 *)ObjEnd(t), 1, (s32 *)&obj);
    } else {
        idx = SlotBack(&t->freeSlots);
        fn_1_128F8(&t->freeSlots);
        GenAt(t, idx) = fn_1_12868(h, idx);
        ObjAt(t, idx) = obj;
    }
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Handle table destructor. */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_1221C {
/* vector<T> storage: base destructor frees the buffer, the two wrapping levels only test `this`. */
template <class T> struct VecBase {
    s32 capacity;
    u32 count;
    T *buffer;
    T *&data() { return buffer; }
};
inline void Deallocate(void *p)
{
    fn_1_1BACC(p);
}
template <class T> inline void DestroyBase(VecBase<T> *v)
{
    if (v != 0 && v->data() != 0) {
        Deallocate(v->data());
    }
}
template <class T> inline void DestroyImpl(VecBase<T> *v)
{
    if (v != 0) {
        DestroyBase(v);
    }
}
template <class T> inline void Destroy(VecBase<T> *v)
{
    if (v != 0) {
        DestroyImpl(v);
    }
}
extern "C" M739HTABLE *fn_1_1221C(M739HTABLE *t, s16 del)
{
    if (t != 0) {
        fn_1_122F8(&t->freeSlots, -1);
        Destroy((VecBase<u16> *)&t->gensCap);
        Destroy((VecBase<void *> *)&t->objs);
        if (del > 0) {
            fn_1_1BACC(t);
        }
    }
    return t;
}
class __done;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* deque<u16> destructor wrapper (the free-slot deque of a handle table). */
M739DEQUE *fn_1_122F8(M739DEQUE *d, s16 del)
{
    if (d != 0) {
        fn_1_13D14(d, -1);
        if (del > 0) {
            fn_1_1BACC(d);
        }
    }
    return d;
}

#pragma dont_inline on
/* cdeque::assign(first, last) (u16 deque map instantiation); unrolls to slot 0. */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_12350 {
extern "C" void fn_1_12350(M739CDEQUE *d, M739It4 first, M739It4 last, M739RandomTag tag)
{
    u32 n = M739It4Distance(first, last);

    if (n > M739CdqMaxSize(d)) {
        fprintf(&__files[2], "cdeque::assign length error\n");
        fn_800F6464();
    }
    if (n <= M739CdqCapacity(d)) {
        M739It4Copy(first, last, d->data);
        d->start = 0;
        d->size = n;
    } else {
        void **old = d->data;
        d->data = M739CdqAlloc(n);
        M739It4Copy(first, last, d->data);
        if (old != 0) {
            fn_1_1BACC(old);
        }
        d->cap = n;
        d->size = n;
        d->start = 0;
    }
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Static init of the item handle table (bss_214, destroyed at exit) and the gravity (1960 units/s^2 per frame). */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_126E8 {
struct Allocator {
    Allocator() {}
};
extern "C" M739DEQUE *fn_1_13CBC(M739DEQUE *d, const Allocator &a);
inline void Deallocate(void *p)
{
    fn_1_1BACC(p);
}
/* deque<u16> temporary: constructor and element destroy are out of line (fn_1_13CBC / 13448). */
struct SlotDeque {
    /* 0x00 */ u32 blockSize;
    /* 0x04 */ M739CDEQUE map;
    /* 0x14 */ u32 start;
    /* 0x18 */ u32 size;
    SlotDeque(const Allocator &a) { fn_1_13CBC((M739DEQUE *)this, a); }
    ~SlotDeque()
    {
        fn_1_13448((M739DEQUE *)this);
        if (map.data != 0) {
            Deallocate(map.data);
        }
    }
};
template <class T> struct VecBase {
    s32 capacity;
    u32 count;
    T *buffer;
};
template <class T> inline void InitBase(VecBase<T> *v)
{
    v->capacity = 0;
    v->count = 0;
    v->buffer = 0;
}
template <class T> inline void InitVec(VecBase<T> *v)
{
    VecBase<T> *self = v; // MATCH HACK

    InitBase(self);
}
inline void CopyDeque(M739DEQUE *d, M739DEQUE *src)
{
    M739DEQUE *self = d; // MATCH HACK

    fn_1_136F8(self, src);
}
inline M739HTABLE *InitTable(M739HTABLE *t)
{
    InitVec((VecBase<void *> *)&t->objs);
    InitVec((VecBase<u16> *)&t->gensCap);
    {
        SlotDeque tmp((Allocator()));

        CopyDeque(&t->freeSlots, (M739DEQUE *)&tmp);
    }
    return t;
}
inline double Square(const double &x)
{
    return x * x;
}
extern "C" void fn_1_126E8(void)
{
    M739HTABLE *t = &lbl_1_bss_214;

    fn_1_1B7FC(InitTable(t), fn_1_1221C, (void **)lbl_1_bss_208);
    lbl_1_bss_248 = 1960.0000000000002 * Square(1.0 / 60.0);
}
class __done;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Out-of-line copy of cdeque::push_back (second TU). */
void fn_1_12800(M739CDEQUE *d, void **value)
{
    fn_1_3DB4(d, value);
}

/* Out-of-line copy of cdeque::resize. */
void fn_1_12830(M739CDEQUE *d, u32 n, void *value)
{
    fn_1_21E8(d, n, value);
}

#pragma dont_inline off
/* Makes a handle for slot `idx` with the next generation (never 0); returns the generation. */
static s8 gen_inited;
static u16 gen_last;

u16 fn_1_12868(M739ITEMH *h, u32 idx)
{
    if (!gen_inited) {
        gen_last = 0;
        gen_inited = 1;
    }
    if (++gen_last == 0) {
        gen_last = 1;
    }
    ((u16 *)h)[0] = (u16)idx; /* 0x0 slot index */
    ((u16 *)h)[1] = gen_last; /* 0x2 generation */
    return ((u16 *)h)[1];
}

#pragma cplusplus on
namespace __fn_1_128F8 {
static inline u32 MapSize(M739CDEQUE *m)
{
    return m->size;
}
static inline void *&MapAt(M739CDEQUE *m, u32 i)
{
    return *M739CdqAt(m, i);
}
/* back(): the non-const one forwards to the const one, as MSL does. */
static inline void *const &MapBackC(M739CDEQUE *m)
{
    return *M739CdqAt(m, m->size - 1);
}
static inline void *&MapBack(M739CDEQUE *m)
{
    return (void *&)MapBackC(m);
}
/* capacity: elements that fit in the map's blocks (the last map slot is always null). */
static inline u32 Capacity(M739DEQUE *d)
{
    return d->blockSize * (MapSize(&d->map) - 1);
}
static inline void Free(void *p)
{
    fn_1_1BACC(p);
}
template <class T> static inline void Destroy(T *p)
{
    p->~T();
}
static inline u16 &Back(M739DEQUE *d)
{
    u32 i = d->start + d->size - 1;

    return ((u16 *)MapAt(&d->map, i / d->blockSize))[i % d->blockSize];
}
/* deque<u16>::pop_back. */
extern "C" void fn_1_128F8(M739DEQUE *d)
{
    u32 n;

    Destroy(&Back(d));
    d->size--;
    while (Capacity(d) - (d->start + d->size) >= d->blockSize * 3 / 2) {
        /* the block before the trailing null slot becomes the null slot */
        d->map.size--;
        void *&block = MapBack(&d->map);
        Free(block);
        block = 0;
    }
    if (d->size == 0) {
        for (n = MapSize(&d->map) - 2; n != 0; n--) {
            d->map.size--;
            void *&block = MapBack(&d->map);
            Free(block);
            block = 0;
        }
        d->start = d->blockSize >> 1;
    }
}
}
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_12AEC {
extern "C" void fn_1_1FC4(M739CDEQUE *d, u32 n);
extern "C" void fn_1_21E8(M739CDEQUE *d, u32 n, void *value);
extern "C" u8 fn_1_12DE4(M739DEQUE *d, u32 first, M739CDEQUE *old, s32 *added, u32 last);
extern "C" void fn_1_1F88(M739CDEQUE *d);
/* deque<u16> max_size. */
struct M739ALLOC16 {
    M739ALLOC16() {}
    u32 max_size() const { return 0x7FFFFFFF; }
};
static inline u32 M739Dq16Max(M739DEQUE *d)
{
    return M739ALLOC16().max_size();
}
/* deque<u16> capacity: elements that fit in the map's blocks (the last map slot is always null). */
static inline u32 M739Dq16Cap(M739DEQUE *d)
{
    return d->blockSize * (M739CdqSize(&d->map) - 1);
}
static inline void *M739Dq16FrontRaw(M739CDEQUE *m)
{
    return m->data + m->start;
}
static inline void *&M739Dq16Front(M739DEQUE *d)
{
    return *(void **)M739Dq16FrontRaw(&d->map);
}
static inline void **M739Dq16MapAt(M739DEQUE *d, u32 i)
{
    return M739CdqAt(&d->map, i);
}
inline void *operator new(size_t, void *p)
{
    return p;
}
static inline void M739Dq16Free(void *p)
{
    fn_1_1BACC(p);
}
/* Frees the front block and drops it from the map. */
static inline void M739Dq16FreeFront(M739DEQUE *d)
{
    M739Dq16Free(M739Dq16Front(d));
    fn_1_1F88(&d->map);
    d->start -= d->blockSize;
}
/* deque<u16>::push_back. */
extern "C" void fn_1_12AEC(M739DEQUE *d, const u16 &x)
{
    if (d->size > M739Dq16Max(d) - 1) {
        fprintf(&__files[2], "deque::push_back length error\n");
        fn_800F6464();
    }
    if (d->map.size == 0) {
        fn_1_1FC4(&d->map, 2);
        fn_1_21E8(&d->map, 1, 0);
    }
    {
        s32 added = 0;
        __fn_1_54E8::M739CdqBuf old;
        u8 swapped = 0;

        if (d->start + d->size == M739Dq16Cap(d)) {
            swapped = fn_1_12DE4(d, 0, (M739CDEQUE *)&old, &added, 1);
        }
        u32 i = d->start + d->size;

        if (i < d->blockSize) {
            new (&((u16 *)M739Dq16Front(d))[i]) u16(x);
        } else {
            new (&((u16 *)*M739Dq16MapAt(d, i / d->blockSize))[i % d->blockSize]) u16(x);
        }
        d->size++;
    }
    while (d->start >= d->blockSize * 3 / 2) {
        M739Dq16FreeFront(d);
    }
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* cdeque destructor (u16 deque map instantiation). */
M739CDEQUE *fn_1_12D70(M739CDEQUE *d, s16 del)
{
    if (d != 0) {
        if (d != 0 && d->data != 0) {
            void *p = d->data;

            fn_1_1BACC(p);
        }
        if (del > 0) {
            fn_1_1BACC(d);
        }
    }
    return d;
}

/* deque<u16>: appends empty blocks to the map until (last - first) more elements fit at the back. A full map is
 * swapped into `old` once and reallocated at twice the size. Returns whether the swap happened. */
#pragma dont_inline off
#pragma cplusplus on
/* cdeque begin() built field by field. */
static inline M739CdqIt M739CdqBeginN(M739CDEQUE *d)
{
    M739CdqIt t;
    void **p = d->data + d->start;
    t.dq = d;
    t.idx = 0;
    t.ptr = p;
    return t;
}
/* cdeque end() as the deque receives it: a copy of the internal iterator. */
static inline M739CdqIt M739CdqEndN(M739CDEQUE *d)
{
    return M739CdqIt(M739CdqEnd(d));
}
/* Sets an iterator field by field. */
static inline void M739CdqInit(M739CdqIt *t, M739CDEQUE *d, u32 i, void **p)
{
    t->dq = d;
    t->idx = i;
    t->ptr = p;
    ((void)0); // MATCH HACK
}
/* Points an iterator at the first element. */
static inline void M739CdqInitBegin(M739CdqIt *t, M739CDEQUE *d)
{
    M739CdqInit(t, d, 0, d->data + d->start);
}
/* cdeque begin() as assign() receives it. */
static inline M739CdqIt M739CdqBeginC(M739CDEQUE *d)
{
    M739CdqIt t;
    M739CdqInitBegin(&t, d);
    return t;
}
namespace __fn_1_12DE4 {
extern "C" u8 lbl_1_bss_24F;
extern "C" u32 fn_1_410C(M739CDEQUE *d); /* cdeque max_size, out of line */
extern "C" void fn_1_2878(M739CDEQUE *a, M739CDEQUE *b); /* cdeque swap, out of line */
extern "C" void fn_1_12350(M739CDEQUE *d, M739It4 first, M739It4 last, M739RandomTag tag);
static inline void M739CdqReserve(M739CDEQUE *d, u32 n)
{
    void **buf;

    if (n > __fn_1_12DE4::fn_1_410C(d)) {
        fprintf(&__files[2], "cdeque::reserve length error\n");
        fn_800F6464();
    }
    if (n > M739CdqCapacity(d)) {
        buf = M739CdqAlloc(n);
        if (d->data != 0) {
            M739CdqCopy(M739CdqBeginT(d), M739CdqEnd(d), buf);
            M739CdqFreeBuf(d);
        }
        d->cap = n;
        d->data = buf;
        d->start = 0;
    }
}
static inline void M739CdqReserveW(M739CDEQUE *d, u32 n)
{
    M739CdqReserve(d, n);
}
/* The cdeque iterator seen as the 16-byte iterator assign() works on. */
struct M739IntTag {
};
static inline void M739CdqAssignTag(M739CDEQUE *d, M739It4 first, M739It4 last, M739IntTag tag)
{
    fn_1_12350(d, first, last, M739RandomTag());
}
/* cdeque assign(first, last). */
static inline void M739CdqAssign4(M739CDEQUE *d, M739It4 first, M739It4 last)
{
    M739CdqAssignTag(d, first, last, M739IntTag(*(M739IntTag *)&lbl_1_bss_24F));
}
static inline void M739CdqAssign(M739CDEQUE *d, M739CdqIt first, M739CdqIt last)
{
    M739CdqAssign4(d, M739It4(first), M739It4(last));
}
/* allocator<u16>::allocate(n). */
static u16 *M739DqAlloc(u32 n)
{
    u16 *p = (u16 *)__nw__FUl(n * sizeof(u16));

    if (p == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    return p;
}
static u32 M739DqCapacity(M739DEQUE *d)
{
    return d->blockSize * (M739CdqSize(&d->map) - 1);
}
/* Stores a block pointer into a map slot. */
static inline void M739SlotSet(void *&slot, void *const &blk)
{
    slot = blk;
}
/* cdeque back() by reference. */
static inline void *const &M739CdqBackC(M739CDEQUE *d)
{
    return *M739CdqAt(d, d->size - 1);
}
static inline void *&M739CdqBackR(M739CDEQUE *d)
{
    return (void *&)M739CdqBackC(d);
}

/* deque<u16> back growth: writes each new block into the map's last (null) slot and pushes a new null slot,
   until (last - first) more elements fit. A full map is swapped into `old` once and reallocated at twice the
   size. Unlike m741 fn_1_644C (front growth) it never moves `start`. */
extern "C" u8 fn_1_12DE4(M739DEQUE *d, u32 first, M739CDEQUE *old, s32 *added, u32 last)
{
    u8 swapped = 0;
    u32 n = last;

    n -= first;
    for (;;) {
        void *blk = M739DqAlloc(d->blockSize);
        if (!swapped && M739CdqSize(&d->map) == M739CdqCapacity(&d->map)) {
            __fn_1_12DE4::fn_1_2878(&d->map, old);
            swapped = 1;
            M739CdqReserveW(&d->map, 2 * M739CdqCapacity(old));
            M739CdqAssign(&d->map, M739CdqBeginC(old), M739CdqEndN(old));
        }
        M739CdqBackR(&d->map) = blk;
        {
            void *zero = 0;

            fn_1_3DB4(&d->map, &zero);
        }
        (*added)++;
        if (n <= d->blockSize) {
            break;
        }
        n -= d->blockSize;
    }
    return swapped;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* deque<u16>: destroys the elements, then frees every block except the last one of the map. */
#pragma dont_inline off
#pragma cplusplus on
/* deque<u16> const_iterator: map position, element pointer, end of its block, element index. */
class M739DqCIt16 {
public:
    M739DqCIt16(const M739CdqIt &n, u16 *c, u16 *l, u32 i) : node(n), cur(c), last(l), idx(i) {}
    u32 operator-(const M739DqCIt16 &o) const { return idx - o.idx; }
    /* 0x00 */ M739CdqIt node;
    /* 0x0C */ u16 *cur;
    /* 0x10 */ u16 *last;
    /* 0x14 */ u32 idx;
};
class M739DqIt16 : public M739DqCIt16 {
public:
    M739DqIt16(const M739CdqIt &n, u16 *c, u16 *l, u32 i) : M739DqCIt16(n, c, l, i) {}
    u16 &operator*() const { return *cur; }
    M739DqIt16 &operator++()
    {
        idx++;
        if (++cur == last) {
            s32 n = last - (u16 *)*node;
            u16 *block;

            ++node;
            block = (u16 *)*node;
            cur = block;
            last = block + n;
        }
        return *this;
    }
    bool operator!=(const M739DqIt16 &o) const { return cur != o.cur; }
};
namespace __fn_1_14170 {
extern "C" M739DqIt16 fn_1_13EC0(M739DEQUE *d, u32 i);
extern "C" M739DqIt16 fn_1_14018(M739DEQUE *d, u32 i);
extern "C" void fn_1_14170(M739DEQUE *d, M739DqCIt16 first, M739DqCIt16 last);
}
/* cdeque begin() as the deque receives it. */
static inline M739CdqIt M739CdqBeginW(M739CDEQUE *d)
{
    return M739CdqBegin(d);
}
/* begin() / end() of the second deque instantiation (fn_1_14018). */
static M739DqIt16 M739DqBeginB(M739DEQUE *d)
{
    return __fn_1_14170::fn_1_14018(d, d->start);
}
static M739DqIt16 M739DqEndB(M739DEQUE *d)
{
    return __fn_1_14170::fn_1_14018(d, d->start + d->size);
}
/* allocator deallocate(p) of the deque's block allocator. */
static void M739DqFree(void *p)
{
    fn_1_1BACC(p);
}
/* deque clear: destroys the elements (trivial) and frees every block of the map except the last (m741 fn_1_5BB0). */
extern "C" void fn_1_13448(M739DEQUE *d)
{
    if (d->map.size != 0) {
        __fn_1_14170::fn_1_14170(d, M739DqBeginB(d), M739DqEndB(d));
        M739CdqIt last = --M739CdqEndN(&d->map);
        for (M739CdqIt it = M739CdqBeginW(&d->map); it != last; ++it) {
            M739DqFree(*it);
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma cplusplus on
namespace __fn_1_136F8 {
extern "C" void fn_1_12800(M739CDEQUE *d, void *const &value); /* cdeque push_back */
static inline M739DqIt16 DqBegin(M739DEQUE *d)
{
    return __fn_1_14170::fn_1_13EC0(d, d->start);
}
static inline M739DqIt16 DqEnd(M739DEQUE *d)
{
    return __fn_1_14170::fn_1_13EC0(d, d->start + d->size);
}
static inline void MapInit(M739CDEQUE *m)
{
    M739CDEQUE *self = m;

    self->cap = 0;
    self->size = 0;
    self->start = 0;
    self->data = 0;
}
static inline void *MapFrontRaw(M739CDEQUE *m)
{
    return m->data + m->start;
}
static inline void *&MapFront(M739CDEQUE *m)
{
    return *(void **)MapFrontRaw(m);
}
static inline u16 *Alloc(u32 n)
{
    u16 *p = (u16 *)__nw__FUl(n * sizeof(u16));

    if (p == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    return p;
}
static inline u16 *UninitCopyAux(M739DqIt16 first, M739DqIt16 last, u16 *dst)
{
    u16 *save = dst; // MATCH HACK

    for (; first != last; ++dst, ++first) {
        new (dst) u16(*first);
    }
    return dst;
}
static inline u16 *UninitCopy(M739DqIt16 first, M739DqIt16 last, u16 *dst)
{
    return UninitCopyAux(first, last, dst);
}
/* deque<u16> copy constructor: one block big enough for the whole source, centred, then the elements copied. */
extern "C" M739DEQUE *fn_1_136F8(M739DEQUE *d, M739DEQUE *src)
{
    d->blockSize = lbl_1_rodata_4B0;
    MapInit(&d->map);
    d->start = 0;
    d->size = src->size;
    if (d->size != 0) {
        fn_1_13A28(d);
        if (d->blockSize < d->size) {
            d->blockSize = d->size;
        }
        u16 *block = Alloc(d->blockSize);

        MapFront(&d->map) = block;
        fn_1_12800(&d->map, 0);
        d->start = (d->blockSize - d->size) >> 1;
        UninitCopy(DqBegin(src), DqEnd(src), block + d->start);
    }
    return d;
}
}
#pragma cplusplus reset

/* deque<u16>: map.reserve(2), then resizes it to one (null) block. */
#pragma cplusplus on
extern "C" void fn_1_13A28(M739DEQUE *d)
{
    M739CdqReserve(&d->map, 2);
    fn_1_12830(&d->map, 1, 0);
}
#pragma cplusplus reset

/* deque<u16> constructor: 256 elements per block, empty map. */
M739DEQUE *fn_1_13CBC(M739DEQUE *d)
{
    M739CDEQUE *m;

    d->blockSize = lbl_1_rodata_4B0;
    m = &d->map;
    m->cap = 0;
    m->size = 0;
    m->start = 0;
    m->data = NULL;
    d->start = 0;
    d->size = 0;
    return d;
}

#pragma dont_inline on
/* deque<u16> destructor: elements and blocks, then the map. */
M739DEQUE *fn_1_13D14(M739DEQUE *d, s16 del)
{
    if (d != 0) {
        fn_1_13448(d);
        if (&d->map != 0 && &d->map != 0 && d->map.data != 0) {
            void **blocks = d->map.data;

            fn_1_1BACC(blocks);
        }
        if (del > 0) {
            fn_1_1BACC(d);
        }
    }
    return d;
}

M739VEC *fn_1_13DA0(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_13E34(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* deque<u16> iterator at element offset i (counted from the start of map[0]). */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_14170 {
/* deque<u16> iterator at element i (same code as m741 fn_1_5A58 / fn_1_6AB0). */
extern "C" M739DqIt16 fn_1_13EC0(M739DEQUE *d, u32 i)
{
    u16 *block;
    u16 *cur;
    M739CdqIt node = M739CdqBegin(&d->map);

    if (i < d->blockSize) {
        if (d->map.size != 0) {
            block = (u16 *)*node;
        } else {
            block = 0;
        }
        cur = block + i;
    } else {
        node += i / d->blockSize;
        block = (u16 *)*node;
        cur = block + i % d->blockSize;
    }
    return M739DqIt16(node, cur, block + d->blockSize, i);
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* deque<u16> iterator at element offset i (second instantiation). */
#pragma dont_inline off
#pragma cplusplus on
namespace __fn_1_14170 {
/* deque<u16> iterator at element i (same code as m741 fn_1_5A58 / fn_1_6AB0). */
extern "C" M739DqIt16 fn_1_14018(M739DEQUE *d, u32 i)
{
    u16 *block;
    u16 *cur;
    M739CdqIt node = M739CdqBegin(&d->map);

    if (i < d->blockSize) {
        if (d->map.size != 0) {
            block = (u16 *)*node;
        } else {
            block = 0;
        }
        cur = block + i;
    } else {
        node += i / d->blockSize;
        block = (u16 *)*node;
        cur = block + i % d->blockSize;
    }
    return M739DqIt16(node, cur, block + d->blockSize, i);
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* deque<u16>: destroys the elements in [first, last) block by block. u16 has no destructor, so the walk only
 * advances through the blocks. */
#pragma dont_inline off
#pragma cplusplus on

/* std::min as the deque calls it: the result goes through one more reference temporary. */
static inline const u32 &M739Min16(const u32 &a, const u32 &b)
{
    return b < a ? b : a;
}
static inline const u32 &M739MinSize(const u32 &a, const u32 &b)
{
    return *(const u32 *)&M739Min16(a, b); // MATCH HACK
}

/* The (empty) allocator and the destroy loop over one block; the elements are trivial. */
typedef u16 M739ELEM16;
struct M739ALLOC16 {
    M739ALLOC16() {}
    void destroy(M739ELEM16 *p) { p->~M739ELEM16(); }
};
static inline void M739DqDestroyA(u16 *first, u16 *last, M739ALLOC16 a)
{
    for (; first < last; ++first) {
        a.destroy(first);
    }
}
static inline void M739DqDestroy(u16 *first, u16 *last)
{
    M739DqDestroyA(first, last, M739ALLOC16());
}


namespace __fn_1_14170 {
/* deque<u16>::destroy(first, last): runs the (trivial) element destructors block by block (m741 fn_1_6C08). */
extern "C" void fn_1_14170(M739DEQUE *d, M739DqCIt16 first, M739DqCIt16 last)
{
    if (first.cur == last.cur) {
        return;
    }
    u32 n = last - first;
    u32 off = first.idx;
    u32 nodeOff = off / d->blockSize;
    off %= d->blockSize;
    u32 e = off + n;
    u32 end = M739MinSize(d->blockSize, e);
    M739CdqIt node = M739CdqBeginN(&d->map) + nodeOff;
    u16 *block = (u16 *)*node;
    M739DqDestroy(block + off, block + end);
    n -= end - off;
    if (n == 0) {
        return;
    }
    ++node;
    for (; n >= d->blockSize; n -= d->blockSize) {
        block = (u16 *)*node;
        M739DqDestroy(block, block + d->blockSize);
        ++node;
    }
    if (n != 0) {
        block = (u16 *)*node;
        M739DqDestroy(block, block + n);
    }
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Swept sphere test: spheres moving a0 -> a1 (radius ra) and b0 -> b1 (radius rb). Stores the first contact time
 * in *t and returns whether it lies in [0, 1]. */
static inline f32 M739_VecDot(Vec *a, Vec *b)
{
    return PSVECDotProduct(a, b);
}

static inline f32 M739_Sq(f32 x)
{
    return x * x;
}

/* Is t inside the unit interval? */
static inline s32 M739_InUnit(f32 t)
{
    s32 hit = 0;

    if (t >= 0.0f && t <= 1.0f) {
        hit = 1;
    }
    return hit;
}

/* Sphere sweep: first time in [0, 1] at which spheres moving p0->p1 and q0->q1 touch (same code as m781 fn_1_9764). */
s32 fn_1_1449C(f32 *out, Vec *p0, Vec *p1, f32 r0, Vec *q0, Vec *q1, f32 r1)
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
    a = M739_VecDot(&rel, &rel);
    degenerate = 0;
    if (a < 0.000001f && a > -0.000001f) {
        degenerate = 1;
    }
    if (degenerate != 0) {
        return 0;
    }
    PSVECSubtract(p0, q0, &w);
    b = M739_VecDot(&w, &rel);
    disc = M739_Sq(b) - a * (M739_VecDot(&w, &w) - M739_Sq(r0 + r1));
    *out = (-b - sqrtf(disc)) / a;
    return M739_InUnit(*out);
}

/* Debug outline of a ground quad at height y (the line primitive is compiled out). */
#pragma cplusplus on
static inline void *M739P2Ptr(M739P2 *q, s32 i)
{
    return &q[i];
}
static inline M739P2 &M739P2At(M739P2 *q, s32 i)
{
    return *(M739P2 *)M739P2Ptr(q, i);
}
extern "C" void fn_1_14790(M739P2 *quad, f32 y, GXColor *color)
{
    Vec p0;
    Vec p1;
    Vec p2;
    Vec p3;

    p0.y = p1.y = p2.y = p3.y = y;
    p0.x = M739P2At(quad, 0).x;
    p0.z = M739P2At(quad, 0).z;
    p1.x = M739P2At(quad, 1).x;
    p1.z = M739P2At(quad, 1).z;
    p2.x = M739P2At(quad, 2).x;
    p2.z = M739P2At(quad, 2).z;
    p3.x = M739P2At(quad, 3).x;
    p3.z = M739P2At(quad, 3).z;
    fn_1_213E8(&p0, &p1, color);
    fn_1_213E8(&p1, &p2, color);
    fn_1_213E8(&p2, &p3, color);
    fn_1_213E8(&p3, &p0, color);
}
#pragma cplusplus reset

/* Do two ground quads overlap (a corner inside the other or two crossing edges)? */
#pragma cplusplus on
static inline u8 M739EdgesCross(M739P2 &a0, M739P2 &a1, M739P2 &b0, M739P2 &b1)
{
    return fn_1_14CCC(&a0, &a1, &b0, &b1);
}
extern "C" u8 fn_1_148A8(M739P2 *a, M739P2 *b)
{
    s32 i;
    s32 e;
    s32 j;

    for (i = 0; i < 4; i++) {
        if (fn_1_14A04(&a->x, &M739P2At(b, i).x)) {
            return 1;
        }
        if (fn_1_14A04(&b->x, &M739P2At(a, i).x)) {
            return 1;
        }
    }
    for (e = 0; e < 4; e++) {
        M739P2 &a0 = M739P2At(a, e);
        M739P2 &a1 = M739P2At(a, (e + 1) & 3);

        for (j = 0; j < 4; j++) {
            M739P2 &b0 = M739P2At(b, j);
            M739P2 &b1 = M739P2At(b, (j + 1) & 3);

            if (M739EdgesCross(a0, a1, b0, b1)) {
                return 1;
            }
        }
    }
    return 0;
}
#pragma cplusplus reset

/* Is the point inside the ground quad (as two triangles 0-1-2 and 0-2-3)? */
#pragma cplusplus on
static inline void *M739QuadRaw(f32 *quad, s32 i)
{
    return &((M739P2 *)quad)[i];
}
static inline M739P2 &M739QuadAt(f32 *quad, s32 i)
{
    return *(M739P2 *)M739QuadRaw(quad, i);
}

extern "C" u8 fn_1_14A04(f32 *quad, f32 *pt)
{
    if (fn_1_14ABC(&M739QuadAt(quad, 0), &M739QuadAt(quad, 1), &M739QuadAt(quad, 2), (M739P2 *)pt)) {
        return 1;
    }
    if (fn_1_14ABC(&M739QuadAt(quad, 0), &M739QuadAt(quad, 2), &M739QuadAt(quad, 3), (M739P2 *)pt)) {
        return 1;
    }
    return 0;
}
#pragma cplusplus reset

/* Is p inside triangle abc (all three edge cross products of the same sign)? */
/* 2D cross product (z, x order) of two ground vectors. */
static inline f32 M739Cross2(M739P2 *u, M739P2 *v)
{
    return u->z * v->x - u->x * v->z;
}

u8 fn_1_14ABC(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *p)
{
    M739P2 ab;
    M739P2 bc;
    M739P2 ca;
    M739P2 ap;
    M739P2 bp;
    M739P2 cp;
    f32 c1;
    f32 c2;
    f32 c3;
    u8 in;
    u8 two;

    ab.x = b->x - a->x;
    ab.z = b->z - a->z;
    bc.x = c->x - b->x;
    bc.z = c->z - b->z;
    ca.x = a->x - c->x;
    ca.z = a->z - c->z;
    ap.x = p->x - a->x;
    ap.z = p->z - a->z;
    bp.x = p->x - b->x;
    bp.z = p->z - b->z;
    cp.x = p->x - c->x;
    cp.z = p->z - c->z;
    c1 = M739Cross2(&ab, &bp);
    c2 = M739Cross2(&bc, &cp);
    c3 = M739Cross2(&ca, &ap);
    in = 0;
    two = 0;
    if (c1 * c2 >= 0.0f && c2 * c3 >= 0.0f) {
        two = 1;
    }
    if (two && c3 * c1 >= 0.0f) {
        in = 1;
    }
    return in;
}

/* Do segments ab and cd cross? */
u8 fn_1_14CCC(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *d)
{
    M739P2 hit;
    u8 ok;

    if (fn_1_14E6C(a, b, c, d, &hit) != 0) {
        return 0;
    }
    ok = 0;
    if (fn_1_14D74(a, b, &hit) && fn_1_14D74(c, d, &hit)) {
        ok = 1;
    }
    return ok;
}

/* Does p project between a and b on segment ab? */
u8 fn_1_14D74(M739P2 *a, M739P2 *b, M739P2 *p)
{
    f32 vx;
    f32 vz;
    f32 dot;
    f32 dx;
    f32 dz;

    dx = b->x - a->x;
    dz = b->z - a->z;
    vx = p->x - a->x;
    vz = p->z - a->z;
    dot = dx * vx + dz * vz;
    if (dot < 0.0f) {
        return 0;
    }
    vx = p->x - b->x;
    vz = p->z - b->z;
    dot = dx * vx + dz * vz;
    if (dot > 0.0f) {
        return 0;
    }
    return 1;
}

/* Intersection of lines ab and cd; returns -1 when they are parallel. */
s32 fn_1_14E6C(M739P2 *a, M739P2 *b, M739P2 *c, M739P2 *d, M739P2 *out)
{
    f32 a1;
    f32 b1;
    f32 c1;
    f32 a2;
    f32 b2;
    f32 c2;
    f32 det;
    f32 inv;

    fn_1_14FB8(a, b, &a1, &b1, &c1);
    fn_1_14FB8(c, d, &a2, &b2, &c2);
    det = a1 * b2 - b1 * a2;
    if (0.0f == det) {
        return -1;
    }
    inv = 1.0f / det;
    a1 *= inv;
    b1 *= inv;
    a2 *= inv;
    b2 *= inv;
    out->x = b2 * c1 + -b1 * c2;
    out->z = -a2 * c1 + a1 * c2;
    return 0;
}

/* Line through a and b as A x + B z = C (one of A, B is -1 or the line is axis aligned). */
static inline f32 M739AbsF(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}
void fn_1_14FB8(M739P2 *a, M739P2 *b, f32 *A, f32 *B, f32 *C)
{
    f32 dx = b->x - a->x;
    f32 dz;

    if (0.0f == dx) {
        *A = -1.0f;
        *B = 0.0f;
        *C = -a->x;
        return;
    }
    dz = b->z - a->z;
    if (0.0f == dz) {
        *A = 0.0f;
        *B = -1.0f;
        *C = -a->z;
        return;
    }
    if (M739AbsF(dx) > M739AbsF(dz)) {
        *A = -1.0f;
        *B = dx / dz;
        *C = *B * a->z - a->x;
    } else {
        *A = dz / dx;
        *B = -1.0f;
        *C = *A * a->x - a->z;
    }
}

/* Team keeper constructor: body with four motions and two item hooks (itemhook_L / itemhook_R). */
#pragma dont_inline on
M739GOAL *fn_1_15150(M739GOAL *g, s32 team)
{
    s16 idL;
    s16 idR;

    fn_1_2966C(g, 8);
    fn_1_D59C(&g->head);
    g->base.vtbl = (M739SOBJVTBL *)lbl_1_data_590;
    fn_1_30514(&g->body, 0x750004);
    __ct__12M739ModelObjFl(&g->hookL, 0x750009);
    __ct__12M739ModelObjFl(&g->hookR, 0x75000A);
    fn_1_1DF8C(&g->focus, 0);
    g->team = team;
    fn_1_307CC(&g->body, lbl_1_rodata_4F0, 4);
    fn_1_30890(&g->body, 0x750005, 0x40000001);
    idL = (s16)(s32)g->hookL.id;
    fn_1_30398(&g->body.m, "itemhook_L", idL);
    idR = (s16)(s32)g->hookR.id;
    fn_1_30398(&g->body.m, "itemhook_R", idR);
    fn_1_2F878(&g->body.m);
    fn_1_2F878(&g->hookL);
    fn_1_2F878(&g->hookR);
    fn_1_2F1B4(&g->body.m, 1);
    fn_1_2F1B4(&g->hookL, 1);
    fn_1_2F1B4(&g->hookR, 1);
    g->track = 0;
    g->state = 0;
    {
        f32 radius = lbl_1_rodata_500;

        g->focus.w = radius;
    }
    return g;
}

#pragma dont_inline on
/* Keeper update. 0: faces the track point and starts once the track motion is past half way; 1: waits for the
 * start motion, then idles; 2: faces the racer on the throw spot (or the centre); 3: reacts for 3 s. */
void fn_1_152C4(M739GOAL *g)
{
    Vec pos;
    Vec centre;
    M739RACER *r;

    switch (g->state) {
    case 0:
        if (g->track != 0) {
            f32 progress;

            fn_1_2FC84(g->track, g->trackObj, &pos);
            progress = fn_1_2FDF4(g->track) / 240.0f;
            if (progress > 0.5f) {
                fn_1_2EE58(&g->body.m, 0x40000001);
                fn_1_2FF7C(&g->body.m, 0.4f, 1);
                g->state = 1;
            }
            fn_1_D7A0(&g->head, &pos, 1);
        }
        break;
    case 1:
        if (fn_1_30124(&g->body)) {
            fn_1_30984(&g->body, 0x750005, 10.0f, 0.0f, 0x40000001);
            g->state = 2;
        }
        break;
    case 2:
        centre = lbl_1_rodata_504;
        r = fn_1_A9B0(g->team);
        if (r != 0) {
            Vec *at = &r->pos;

            fn_1_D7A0(&g->head, at, 0);
        } else {
            fn_1_D7A0(&g->head, &centre, 0);
        }
        break;
    case 3:
        if (lbl_1_bss_50 - g->stateTime > 3.0f) {
            fn_1_30984(&g->body, 0x750005, 10.0f, 0.0f, 0x40000001);
            g->state = 2;
        }
        break;
    }
    {
        M739HEADING *h = &g->head;

        fn_1_1E204(&g->focus.pos.x, &h->pos.x);
    }
    fn_1_D6E0(&g->head, 1.0f / 60.0f);
    fn_1_D8F4(&g->head, &g->body.m);
}

#pragma dont_inline off
/* Keeper cheers (an item was delivered). */
void fn_1_1550C(M739GOAL *g)
{
    g->state = 3;
    fn_1_30984(&g->body, 0x750007, 10.0f, 0.0f, 0);
    g->stateTime = lbl_1_bss_50;
}

/* Keeper sulks (the item was not needed). */
void fn_1_15578(M739GOAL *g)
{
    g->state = 3;
    fn_1_30984(&g->body, 0x750006, 10.0f, 0.0f, 0);
    g->stateTime = lbl_1_bss_50;
}

/* Gives the keeper the track point to watch and its waiting motion. */
void fn_1_155E4(M739GOAL *g, M739MODEL *track, char *obj)
{
    g->track = track;
    g->trackObj = obj;
    fn_1_30890(&g->body, 0x750008, 0x40000001);
}

/* Flock constructor: n birds (model 0x750017, random animation phase) at random spots around (x, z), 200 to 280
 * high, with random velocities. The spawn distance reads `dist` before it is ever set (it starts from whatever
 * the register holds and then feeds on its previous value), so the spread is effectively arbitrary. */
#pragma cplusplus on
namespace __fn_1_1563C {
static inline void ModelVecInit(M739MODELVEC *self, const s32 &n)
{
    self->cap = 0;
    self->count = 0;
    self->data = 0;
    {
        M739MODEL none;

        none.id = -1;
        fn_1_16718(self, n, &none);
        fn_1_2EDD8(&none, -1);
    }
}
static inline void ModelVecCtor(M739MODELVEC *v, const s32 &n)
{
    M739MODELVEC *self = v;

    ModelVecInit(self, n);
}
/* C++ view of M739BIRD (its implicit copy constructor builds the default bird). */
struct BirdObj {
    M739BIRD bird;
};
static inline void BirdVecInit(M739BIRDVEC *self, const s32 &n)
{
    self->cap = 0;
    self->count = 0;
    self->data = 0;
    {
        /* default bird: a temporary copied from the prototype in bss_258 */
        fn_1_16858(self, n, (M739BIRD *)&(const BirdObj &)BirdObj(*(BirdObj *)&lbl_1_bss_258));
    }
}
static inline void BirdVecCtor(M739BIRDVEC *v, const s32 &n)
{
    M739BIRDVEC *self = v;

    BirdVecInit(self, n);
}
static inline M739MODEL *&ModelData(M739MODELVEC &v)
{
    return v.data;
}
static inline M739MODEL &ModelAt(M739MODELVEC &v, s32 i)
{
    return ModelData(v)[i];
}
static inline M739BIRD *&BirdData(M739BIRDVEC &v)
{
    return v.data;
}
static inline M739BIRD &BirdAt(M739BIRDVEC &v, s32 i)
{
    return BirdData(v)[i];
}
static inline void VecSet(Vec &dst, const Vec &src)
{
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}
static inline void QuatIdentity(Quaternion &q)
{
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = 0.0f;
    q.w = 1.0f;
}
extern "C" M739FLOCK *fn_1_1563C(M739FLOCK *f, s32 n, f32 x, f32 z, f32 radius)
{
    s32 i;
    f32 a;
    f32 dist;
    Vec off;

    fn_1_2966C(f, 9);
    f->base.vtbl = (M739SOBJVTBL *)lbl_1_data_580;
    f->radius = radius;
    ModelVecCtor(&f->models, n);
    BirdVecCtor(&f->birds, n);
    f->center.x = x;
    f->center.z = z;
    f->center.y = 0.0f;
    for (i = 0; i < n; i++) {
        f64 hi = fn_1_11AE8(1.0);
        f64 lo = fn_1_11AE8(1.0);

        a = fn_1_34894(-lo, hi);
        dist = fn_1_34894(0.1f * dist, dist);
        off.x = dist * cos(a);
        off.y = fn_1_34894(200.0f, 280.0f);
        off.z = dist * sin(a);
        PSVECAdd(&f->center, &off, &off);
        fn_1_2E9B8(&ModelAt(f->models, i), 0x750017);
        fn_1_2EE20(&ModelAt(f->models, i), 0x40000001);
        fn_1_2FCD4(&ModelAt(f->models, i), fn_1_34894(0.0f, 20.0f));
        VecSet(BirdAt(f->birds, i).pos, off);
        BirdAt(f->birds, i).vel.x = (1.0 / 60.0) * fn_1_34894(-100.0f, 100.0f);
        BirdAt(f->birds, i).vel.y = (1.0 / 60.0) * fn_1_34894(-100.0f, 100.0f);
        BirdAt(f->birds, i).vel.z = (1.0 / 60.0) * fn_1_34894(-100.0f, 100.0f);
        QuatIdentity(BirdAt(f->birds, i).rot);
        fn_1_2F1B4(&ModelAt(f->models, i), 2);
    }
    return f;
}
}
#pragma cplusplus reset

void *fn_1_15ABC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_16A5C(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_15B1C(void *p, s16 del)
{
    if (p != 0) {
        fn_1_16A5C(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_15B74(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_169D0(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_15BD4(void *p, s16 del)
{
    if (p != 0) {
        fn_1_169D0(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* Flock destructor. */
M739FLOCK *fn_1_15C2C(M739FLOCK *f, s16 del)
{
    if (f != 0) {
        f->base.vtbl = (M739SOBJVTBL *)lbl_1_data_580;
        if (&f->birds != 0) {
            if (&f->birds != 0) {
                fn_1_16A5C((M739VECV *)&f->birds, 0);
            }
        }
        if (&f->models != 0) {
            if (&f->models != 0) {
                fn_1_169D0((M739VECV *)&f->models, 0);
            }
        }
        fn_1_29748(f, 0);
        if (del > 0) {
            fn_1_1BACC(f);
        }
    }
    return f;
}

/* out = in clamped to length `max`; returns the original length. */

static void M739VecScale(Vec *src, Vec *dst, f32 scale)
{
    PSVECScale(src, dst, scale);
}

f32 fn_1_15CD8(Vec *in, Vec *out, f32 max)
{
    f32 mag = M739VecMag(in);

    if (mag < 0.000001f) {
        out->x = in->x;
        out->y = in->y;
        out->z = in->z;
        return mag;
    }
    if (mag > max) {
        M739VecScale(in, out, max / mag);
    } else {
        out->x = in->x;
        out->y = in->y;
        out->z = in->z;
    }
    return mag;
}

/* Flock update (boids): every bird is pushed back inside 80% of the radius, repelled by close birds and drawn to
 * far ones, then moves (height clamped to 200..280, speed to 130 / s) banking into its direction of travel. */
#pragma dont_inline off
#pragma cplusplus on
/* Same code as m722 fn_1_B780 (bird flock step). */
/* Two-term power law force at distance x (in units of scale): attraction a / x^n minus repulsion b / x^m. */
static inline f64 M739FlockForce(f64 x, f64 scale, f64 b, f64 m, f64 a, f64 n)
{
    return -b / pow(x / scale, m) + a / pow(x / scale, n);
}

static inline f32 M739Clamp(f32 x, const f32 &lo, const f32 &hi)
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
static inline f32 M739PerFrame(f32 v)
{
    return v / 60.0f;
}

static inline void M739VecAddTo(const Vec &a, Vec &dst)
{
    PSVECAdd(&a, &dst, &dst);
}

static inline void M739QuatMul(const Quaternion &a, const Quaternion &b, Quaternion &out)
{
    PSQUATMultiply(&a, &b, &out);
}

static inline void M739QuatMtx(Mtx m, const Quaternion &q)
{
    PSMTXQuat(m, &q);
}

static inline f32 M739VecMagR(const Vec &v)
{
    return PSVECMag(&v);
}

static inline M739BIRD *&M739BirdBuf(M739BIRDVEC &v)
{
    return v.data;
}

static inline s32 M739BirdCount(M739BIRDVEC &v)
{
    return v.count;
}

static inline M739BIRD &M739BirdAt(M739BIRDVEC &v, s32 i)
{
    return M739BirdBuf(v)[i];
}

static inline M739MODEL *&M739ModelBuf(M739MODELVEC &v)
{
    return v.data;
}

static inline M739MODEL &M739ModelAt(M739MODELVEC &v, s32 i)
{
    return M739ModelBuf(v)[i];
}
extern "C" void fn_1_15DBC(M739FLOCK *self)
{
    Mtx m;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    n = M739BirdCount(self->birds);
    for (i = 0; i < n; i++) {
        Vec &pos = M739BirdAt(self->birds, i).pos;
        Vec &vel = M739BirdAt(self->birds, i).vel;
        f32 radius = self->radius;
        f32 inner = 0.8f * self->radius;
        Vec d;
        f32 dist;

        PSVECSubtract(&pos, &self->center, &d);
        d.y = 0.0f;
        dist = M739VecMagR(d);
        if (dist > inner) {
            f64 over = radius - dist;
            f64 f;

            if (over < 10.0) {
                over = 10.0;
            }
            f = M739FlockForce(over, 100.0, 0.0, 0.0, 0.05, 2.0);
            PSVECScale(&d, &d, -f / dist);
            PSVECAdd(&d, &vel, &vel);
        }
    }
    for (j = 0; j < n; j++) {
        Vec &pos = M739BirdAt(self->birds, j).pos;
        Vec &vel = M739BirdAt(self->birds, j).vel;

        for (k = 0; k < n; k++) {
            if (j != k) {
                Vec &other = M739BirdAt(self->birds, k).pos;
                Vec d;
                f32 dist;
                f64 f;

                PSVECSubtract(&pos, &other, &d);
                dist = M739VecMagR(d);
                PSVECScale(&d, &d, 1.0 / dist);
                f = M739FlockForce(dist, 150.0, 1.8, 1.3, 1.8, 3.0);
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
            M739BIRD &dst = M739BirdAt(self->birds, l);
            const M739BIRD &src = M739BirdAt(self->birds, l);

            dst.vel.y = M739Clamp(src.vel.y, -10.0f, 10.0f);
        }
        {
            M739BIRD &dst = M739BirdAt(self->birds, l);
            const M739BIRD &src = M739BirdAt(self->birds, l);

            dst.pos.y = M739Clamp(src.pos.y, lbl_1_bss_250, lbl_1_bss_254);
        }
        fn_1_15CD8(&M739BirdAt(self->birds, l).vel, &step, M739PerFrame(130.0f));
        M739VecAddTo(step, M739BirdAt(self->birds, l).pos);
        fn_1_2E2CC(&axis, &M739BirdAt(self->birds, l).rot, -'Z');
        fn_1_2E500(&rot, &axis, &step);
        M739QuatMul(rot, M739BirdAt(self->birds, l).rot, M739BirdAt(self->birds, l).rot);
        fn_1_15CD8(&M739BirdAt(self->birds, l).vel, &M739BirdAt(self->birds, l).vel, M739PerFrame(1300.0f));
        M739QuatMtx(m, M739BirdAt(self->birds, l).rot);
        M739MtxTransV(m, M739BirdAt(self->birds, l).pos);
        fn_1_2F3A0(&M739ModelAt(self->models, l), m);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Keeper destructor. */
M739GOAL *fn_1_165FC(M739GOAL *g, s16 del)
{
    if (g != 0) {
        g->base.vtbl = (M739SOBJVTBL *)lbl_1_data_590;
        fn_1_1E220(&g->focus, -1);
        MODEL_DTOR(&g->hookR);
        MODEL_DTOR(&g->hookL);
        fn_1_306A4(&g->body, -1);
        fn_1_29748(g, 0);
        if (del > 0) {
            fn_1_1BACC(g);
        }
    }
    return g;
}

void *fn_1_166C0(M739MODEL *p, s16 del)
{
    if (p != 0) {
        fn_1_2EDD8(p, -1);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* vector<CModel>(n, value). */
#pragma cplusplus on
#pragma dont_inline off
/* The vector keeps its allocator and capacity in its first member object and its buffer in the third
   (same code as m722 fn_1_BFC0 / fn_1_C100). */
template <class V> static inline void *M739VecAlloc(V *v)
{
    return &v->cap;
}

template <class V> static inline void *M739VecAllocRef(V *v)
{
    return M739VecAlloc(v);
}

template <class V> static inline u32 &M739VecCap(V *v)
{
    return *(u32 *)&v->cap;
}

static inline void M739ModelVecLengthError(void)
{
    fprintf(&__files[2], "vector length error\n");
    fn_800F6464();
}

/* The model as the vector's element type: its copy constructor copies the model id. */
struct M739ModelV {
    s16 id;
    M739ModelV(M739ModelV &o) { id = o.id; }
};

static inline u32 M739ModelAllocMax(void *alloc)
{
    return 0x7FFFFFFF;
}

static inline M739ModelV *M739ModelAllocate(void *alloc, u32 n)
{
    M739ModelV *p = (M739ModelV *)__nw__FUl(n * sizeof(M739ModelV));

    if (p == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    return p;
}

static inline s32 M739ModelVecImpMaxSize(M739MODELVEC *v)
{
    return M739ModelAllocMax(M739VecAlloc(v));
}

static inline u32 M739ModelVecMaxSize(M739MODELVEC *v)
{
    return M739ModelVecImpMaxSize(v);
}

static inline void *&M739ModelVecBuf(M739MODELVEC &v)
{
    return *(void **)&v.data;
}

static inline M739ModelV *M739ModelVecBegin(M739MODELVEC *v)
{
    return (M739ModelV *)M739ModelVecBuf(*v);
}

static inline void M739ModelConstruct(M739ModelV *p, M739ModelV &val)
{
    new (p) M739ModelV(val);
}

extern "C" char lbl_1_data_5B5[], lbl_1_data_5A0[];
static inline void M739BirdVecLengthError(void)
{
    fprintf(&__files[2], lbl_1_data_5A0);
    fn_800F6464();
}

struct M739BirdV { /* M739BIRD as a C++ class (default copy constructor) */
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Quaternion rot;
};

static inline u32 M739BirdAllocMax(void *alloc)
{
    return 0x6666666;
}

static inline M739BirdV *M739BirdAllocate(void *alloc, u32 n)
{
    M739BirdV *p = (M739BirdV *)__nw__FUl(n * sizeof(M739BirdV));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_5B5);
        fn_800F6464();
    }
    return p;
}

static inline s32 M739BirdVecImpMaxSize(M739BIRDVEC *v)
{
    return M739BirdAllocMax(M739VecAlloc(v));
}

static inline u32 M739BirdVecMaxSize(M739BIRDVEC *v)
{
    return M739BirdVecImpMaxSize(v);
}

static inline void *&M739BirdVecBuf(M739BIRDVEC &v)
{
    return *(void **)&v.data;
}

static inline M739BirdV *M739BirdVecBegin(M739BIRDVEC *v)
{
    return (M739BirdV *)M739BirdVecBuf(*v);
}

static inline void M739BirdConstruct(M739BirdV *p, const M739BirdV &val)
{
    new (p) M739BirdV(val);
}

extern "C" void fn_1_16718(M739MODELVEC *v, u32 n, M739MODEL *value)
{
    if (n != 0) {
        M739ModelV *end;
        M739ModelV *it;

        if (n > M739ModelVecMaxSize(v)) {
            M739ModelVecLengthError();
        }
        M739ModelVecBuf(*v) = M739ModelAllocate(M739VecAllocRef(v), n);
        M739VecCap(v) = n;
        end = (M739ModelV *)M739ModelVecBuf(*v) + n;
        for (it = M739ModelVecBegin(v); it < end; it++, v->count++) {
            M739ModelConstruct(&*it, *(M739ModelV *)value);
        }
    }
}

extern "C" void fn_1_16858(M739BIRDVEC *v, u32 n, M739BIRD *value)
{
    if (n != 0) {
        M739BirdV *end;
        M739BirdV *it;

        if (n > M739BirdVecMaxSize(v)) {
            M739BirdVecLengthError();
        }
        M739BirdVecBuf(*v) = M739BirdAllocate(M739VecAllocRef(v), n);
        M739VecCap(v) = n;
        end = (M739BirdV *)M739BirdVecBuf(*v) + n;
        for (it = M739BirdVecBegin(v); it < end; it++, v->count++) {
            M739BirdConstruct(&*it, *(const M739BirdV *)value);
        }
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

extern char lbl_1_data_5B5[];
extern char lbl_1_data_5A0[];
#pragma dont_inline on

#pragma dont_inline reset

#pragma dont_inline on
/*12D20*/
/* vector<M739MOTENT> dtor shape: clear, free the buffer, free the object. */

M739VECV *fn_1_169D0(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_16AE8(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

/*12D20*/
/* vector<M739MOTENT> dtor shape: clear, free the buffer, free the object. */

M739VECV *fn_1_16A5C(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_16B5C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

/* vector<CModel>::clear: destroys the models back to front. */
void fn_1_16AE8(M739MODELVEC *v)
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
            fn_1_2EDD8(p, -1);
        }
    }
    v->count = 0;
}

/* vector<Bird>::clear (birds have no destructor). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16B5C {
extern "C" void fn_1_16B5C(__vector<M739BirdV> *self)
{
    M739BirdV *first = self->storage_ref();
    M739BirdV *last = first + self->size_;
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

#pragma dont_inline off
/* Static init: bird height range 200..280. */
void fn_1_16BB8(void)
{
    lbl_1_bss_250 = 200.0f;
    lbl_1_bss_254 = 280.0f;
}

#pragma dont_inline on
void fn_1_16BEC(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_16FF0(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */

void fn_1_16CA0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_16FF0(tmp, tmp + 4);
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

void fn_1_16D7C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_16FF0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */

void fn_1_16E58(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_16FF0(tmp, tmp + 4);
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

void fn_1_16F34(u32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_16FF0((s32 *)out, (s32 *)out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_158. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16FF0 {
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
extern "C" void fn_1_17A58(s32 *first, s32 *last);
extern "C" void fn_1_17254(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_17344(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_17670(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_280;
extern "C" s8 lbl_1_bss_284;
extern "C" void fn_1_16FF0(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_17A58(first, last);
            return;
        }
        if (!lbl_1_bss_284) { /* the static sample offset is set on the first use */
            lbl_1_bss_280 = -4;
            lbl_1_bss_284 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_280 % 5);
        if (++lbl_1_bss_280 >= 5) {
            lbl_1_bss_280 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_280 % cycle);
        if (++lbl_1_bss_280 >= 5) {
            lbl_1_bss_280 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_17254(left, right, pivot);
        sort_less before;
        left = fn_1_17344(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_17670(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_16FF0(first, left);
            first = left;
        } else {
            fn_1_16FF0(left, last);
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

void fn_1_17254(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M739_ISWAP(a, b);
        } else {
            if (*b < *a) {
                M739_ISWAP(a, b);
            }
            if ((u8)ac) {
                M739_ISWAP(b, c);
            } else {
                M739_ISWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
/* Partition with the predicate x < *piv. */

#pragma cplusplus on
namespace std {
namespace __fn_1_17344 {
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
extern "C" s32 *fn_1_17344(s32 *first, s32 *last, const before_pivot &pred)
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
namespace __fn_1_17670 {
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
extern "C" s32 *fn_1_17670(s32 *first, s32 *last, const not_after_pivot &pred)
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

void fn_1_17A58(s32 *first, s32 *last)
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
                M739_ISWAP(m3, first);
            }
            first++;
        }
    }
}

#pragma dont_inline off
/* First camera whose bit is set in mask. */

HU3D_CAMERA *fn_1_17AF8(u16 mask)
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

M739SNDVIEW *fn_1_17B5C(u16 mask)
{
    s32 i;
    M739SNDVIEW *v;

    v = lbl_1_data_5D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_5D0;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */

f32 fn_1_17BC0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M739SNDVIEW *view)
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

typedef struct M784Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M784RANGE;

s32 fn_1_17D14(f32 dist)
{
    M784RANGE *r = &lbl_1_data_690;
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

s16 fn_1_17E08(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

int fn_1_17EF8(int seId)
{
    return HuAudFXPlay(seId);
}

void fn_1_17F20(int seId)
{
    HuAudFXStop(seId);
}

void fn_1_17F48(s32 a, s32 b, f32 x, f32 y)
{
    M739PAIR *p = &lbl_1_data_690;

    p->a = a;
    p->b = b;
    p->x = y;
    p->y = x;
}

/* Empty virtual slots. */

void fn_1_17F74(void) { }

/* Sets the view entries of every camera bit in mask. */

void fn_1_17F78(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M739SNDVIEW *v;
    s32 i;

    v = lbl_1_data_5D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */

void fn_1_17FD8(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_17F78(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_17F78(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_17F78(1, 0x30, 0x40, 0.59999996f);
        fn_1_17F78(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_17F78(5, 0x30, 0x40, 1.2f);
        fn_1_17F78(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_17F78(1, 0x30, 0x38, 0.29999998f);
        fn_1_17F78(2, 0x38, 0x40, 0.29999998f);
        fn_1_17F78(4, 0x40, 0x48, 0.29999998f);
        fn_1_17F78(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */

s32 fn_1_18400(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_17AF8(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_17D14(PSVECMag(&d));
}

f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M739SNDVIEW *view)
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
s16 fn_1_18584(u16 mask, Vec *pos)
{
    M739SNDVIEW *view = fn_1_17B5C(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_17AF8(mask), view);
    return fn_1_17E08(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */

void fn_1_1881C(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M739SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_17B5C(mask);
    dist = M784_Proj(pos, &out, fn_1_17AF8(mask), view);
    *vol = (s16)fn_1_17D14(dist);
    *pan = fn_1_17E08(&out.x, (s32 *)view);
}

void fn_1_18BFC(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_18584(mask, pos));
}

void fn_1_18EBC(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_18584(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_19184 {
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
extern "C" CameraSoundParam lbl_1_data_5D0[16];
extern "C" SoundVolumeCurve lbl_1_data_690;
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
    CameraSoundParam *param = lbl_1_data_5D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_5D0;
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
    SoundVolumeCurve *param = &lbl_1_data_690;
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
extern "C" s32 fn_1_19184(u16 mask, s32 id, const Vec *source)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    return HuAudFXPlayVolPan(id, volume, pan);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1957C {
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
extern "C" CameraSoundParam lbl_1_data_5D0[16];
extern "C" SoundVolumeCurve lbl_1_data_690;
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
    CameraSoundParam *param = lbl_1_data_5D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_5D0;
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
    SoundVolumeCurve *param = &lbl_1_data_690;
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
extern "C" void fn_1_1957C(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_1997C(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_18584(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_19C4C(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_18584(mask, pos));
}

s32 fn_1_19F0C(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_17AF8(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_17D14(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_1A0AC(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_17AF8(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_17D14(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */

#pragma cplusplus on
namespace std {
namespace __fn_1_1A244 {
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
extern "C" CameraSoundParam lbl_1_data_5D0[16];
extern "C" SoundVolumeCurve lbl_1_data_690;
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
    CameraSoundParam *param = lbl_1_data_5D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_5D0;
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
    SoundVolumeCurve *param = &lbl_1_data_690;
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
extern "C" void fn_1_1A244(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_1A690(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

void fn_1_1A6C8(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_288;

    if (m == 0) {
        u8 cmp[2];

        n = __nw__FUl(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_288 = self;
            base = self;
            fn_1_1B474(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_1A748(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1B008(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

void fn_1_1A7CC(void)
{
    SPRCACHE *t = lbl_1_bss_288;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1B008(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_288 = NULL;
        }
        fn_1_1BACC(m);
    }
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */

static M739TNODE **M783_TreeRoot(M739TREE *m)
{
    return &m->root;
}
ANIMDATA * fn_1_1A868(s32 id)
{
    M739TNODE *e;
    M739TREE *a = lbl_1_bss_288;
    M739TREE *b = a;
    M739TREE *m = b;
    M739TIT cur;
    M739TIT it;
    M739TIT end;
    ANIMDATA *anim;
    M739TPAIR *pp;

    (struct M783TNode_s *)fn_1_1AEFC((SPRNODE * *)(&it.n), (SPRCACHE *)m, &id);
    cur = it;
    e = (M739TNODE *)M783_TreeRoot(m);
    end.n = e;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        return (ANIMDATA *)pp->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_1ADD4((SPRCACHE *)m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_1A928(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_288;

    if (m == 0) {
        u8 cmp[2];

        n = __nw__FUl(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_288 = self;
            base = self;
            fn_1_1B474(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
void fn_1_1A9A8(void)
{
    SPRCACHE *t = lbl_1_bss_288;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1B008(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_288 = NULL;
        }
        fn_1_1BACC(m);
    }
}

void fn_1_1AA44(u32 *ids, s32 volatile count) // MATCH HACK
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
        a = lbl_1_bss_288;
        b = a;
        m = b;
        m2 = m;
        fn_1_1AEFC(&it.n, m2, &k);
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
            vp = &fn_1_1ADD4(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA * fn_1_1AB34(s32 id)
{
    M739TIT end;
    M739TIT it;
    M739TIT cur;
    s32 k = id;
    ANIMDATA *anim;
    M739TREE *m;
    ANIMDATA *ret;
    M739TPAIR *pp;
    ANIMDATA **vp2;
    M739TREE *m3;
    M739TREE *m2;
    M739TREE *e;
    M739TNODE *en;

    {
        M739TREE *a = lbl_1_bss_288;
        M739TREE *b = a;

        m = b;
    }
    m2 = m;
    (struct M739TNode_s *)fn_1_1AEFC((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
    cur = it;
    e = m;
    {
        M739TNODE **er = &e->root;

        en = (M739TNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_1ADD4((SPRCACHE *)m3, &k)->val;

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
namespace __fn_1_1AC10 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_1AEFC(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_1ADD4(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_1AEFC(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_1ADD4(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_288;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_288;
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
extern "C" void fn_1_1AC10(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


SPRCACHE *fn_1_1AD58(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1B008(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */

#pragma cplusplus on
namespace std {
namespace __fn_1_1ADD4 {
extern "C" __int_map::node *fn_1_1B4B4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1ADD4(__int_map *self, const s32 &key)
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
        return fn_1_1B4B4(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_1AEFC {
extern "C" __iterator fn_1_1AEFC(__int_map *self, const s32 &key)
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

/* Subtree free, unrolled three levels deep: the grandchildren's children recurse, each node below the root is
 * destroyed with fn_1_1B6A8 and freed with fn_1_1B680, and the three helpers fn_1_1B470 / fn_1_1B468 are no-op
 * hooks for the node header. */
#define M739_FREE_LEAF(c)                                   \
    {                                                       \
        if ((c)->left != 0) {                               \
            fn_1_1B008(m, (c)->left);                       \
        }                                                   \
        if ((c)->right != 0) {                              \
            fn_1_1B008(m, (c)->right);                      \
        }                                                   \
        fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);              \
        fn_1_1B680(fn_1_1B468((u8 *)m), (c), 1);            \
    }

#define M739_FREE_MID(b)                                    \
    {                                                       \
        if ((b)->left != 0) {                               \
            SPRNODE *c1 = (b)->left;                        \
            M739_FREE_LEAF(c1)                              \
        }                                                   \
        if ((b)->right != 0) {                              \
            SPRNODE *c2 = (b)->right;                       \
            M739_FREE_LEAF(c2)                              \
        }                                                   \
        fn_1_1B470(m);                                      \
        fn_1_1B468((u8 *)m);                                \
        fn_1_1BACC(b);                                      \
    }

void fn_1_1B008(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1B470(m);      fn_1_1B468((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1B470(m);      fn_1_1B468((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_1B67C(m);      fn_1_1B678(&m->root);      fn_1_1BACC(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1B470(m);      fn_1_1B468((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B008(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B008(m, (c)->right);      }      fn_1_1B6A8(fn_1_1B470(m), &(c)->pair);      fn_1_1B680(fn_1_1B468((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1B470(m);      fn_1_1B468((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_1B67C(m);      fn_1_1B678(&m->root);      fn_1_1BACC(a);
    }
    (void)n;
    fn_1_1BACC(n);
}

#pragma dont_inline off
void *fn_1_1B468(u8 *p)
{
    return p + 4;
}

void *fn_1_1B470(void *a) { return a; }

#pragma dont_inline on
void fn_1_1B474(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
namespace __fn_1_1B4B4 {
extern "C" char lbl_1_data_6BB[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_6A0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_6BB> __map_lbl_1_data_6BB;
extern "C" __map_lbl_1_data_6BB::node *fn_1_1B4B4(__map_lbl_1_data_6BB *self, __map_lbl_1_data_6BB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_6A0);
    }
    __map_lbl_1_data_6BB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_C168(added, self->root());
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
/* Singleton destructors: clear the global pointer. */

void *fn_1_1B61C(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_288 = 0;
        if (del > 0) {
            fn_1_1BACC(((void *)p));
        }
    }
    return ((void *)p);
}

void fn_1_1B678(void *a) { }

void fn_1_1B67C(void *a) { }

/* operator delete(allocator, ptr) forwarders. */

void fn_1_1B680(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void fn_1_1B6A8(void *a, void *b) { }

#pragma dont_inline on
/* operator new: heap 0 for mode 0, otherwise heap 2. */

void *fn_1_1B6AC(s32 size)
{
    void *p;

    switch (lbl_1_rodata_658) {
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

void fn_1_1B730(void)
{
    if (lbl_1_bss_290 == 0) {
        s32 size = lbl_1_rodata_10;
        void *mem;

        switch (lbl_1_rodata_658) {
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
            lbl_1_bss_290 = fn_1_1BC28(m2, size);
        }
    }
}

#pragma dont_inline off
/* MSL __register_global_object. */

void fn_1_1B7FC(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_298;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_298 = regmem;
}

/* Runs the global destructor chain (MSL __destroy_global_chain). */

typedef struct M739CleanNode_s {
    /* 0x0 */ struct M739CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M739CLEANNODE;
void fn_1_1B824(void)
{
    M739CLEANNODE *n;

    while ((n = (M739CLEANNODE *)lbl_1_bss_298) != 0) {
        lbl_1_bss_298 = n->next;
        n->dtor(n->obj, -1);
    }
}

#pragma optimization_level 4
/* __ptmf_test: nonzero when the member-function pointer is set. */
asm s32 fn_1_1B884(PTMF *m)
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
#pragma optimization_level reset

/* Returns 1 if the two 3 word values differ. */

#pragma dont_inline on
#pragma optimization_level 4
/* __ptmf_cmpr: nonzero when the two member-function pointers differ. */
asm u8 fn_1_1B8B4(M784DELEGATE *a, M784DELEGATE *b)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Member call thunks. */

asm void fn_1_1B8F0(void)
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

asm void fn_1_1B924(void)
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

asm void __ptmf_scall(...)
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

asm void fn_1_1B980(void)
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

M739DELEGATE *fn_1_1B9A8(s32 adj, M739DELEGATE *src, M739DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

void *__nw__FUl(u32 size)
{
    void *p;

    if (lbl_1_bss_290 == 0) {
        fn_1_1B730();
    }
    p = fn_1_1BE18(lbl_1_bss_290, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_6D8, lbl_1_data_6E4, 0x20);
    return p;
}

void *fn_1_1BA4C(u32 size)
{
    void *p;

    if (lbl_1_bss_290 == 0) {
        fn_1_1B730();
    }
    p = fn_1_1BE18(lbl_1_bss_290, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_6D8, lbl_1_data_6E4, 0x20);
    return p;
}

void fn_1_1BACC(void *ptr)
{
    lbl_1_bss_290 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_6EC, lbl_1_data_6E4, 0x26);
    fn_1_1BC78(lbl_1_bss_290, ptr);
}

void fn_1_1BB30(void *ptr)
{
    lbl_1_bss_290 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_6EC, lbl_1_data_6E4, 0x26);
    fn_1_1BC78(lbl_1_bss_290, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */

void *fn_1_1BB94(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_1BC28(void *mem, s32 size)
{

    OPHEAP *h = *(OPHEAP **)&mem;

    size -= 0xC;
    fn_1_1BDA0(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */

void fn_1_1BC78(OPHEAP *h, void *p)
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
        fn_1_1BD5C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1BD5C(h, blk);
    }
}

/* Unlinks a block from the free list. */

void fn_1_1BD5C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_1BDA0(OPHEAP *h, void *base0, s32 size)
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
void *fn_1_1BE18(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_1BB94(h, fn_1_1BE80(h, n), n);
}

#pragma dont_inline on
/* First fit search of the free list. */

HEAPBLK *fn_1_1BE80(OPHEAP *h, s32 size)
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

void fn_1_1BED8(M739CAM *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1C2BC(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_1BF9C(M739CAM *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1C2BC(look, &x, &y, &z);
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

void fn_1_1C1F4(M739CAM *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */

void fn_1_1C260(M739CAM *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1C2BC(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */

void fn_1_1C2BC(M739CAM *look, Vec *x, Vec *y, Vec *z)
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

void fn_1_1C364(M739CAM *cam, Mtx mtx)
{
    C_MTXLookAt(mtx, &cam->pos, &cam->up, &cam->target);
    PSMTXInverse(mtx, mtx);
}

/* Moves the camera by v given in view space. */

void fn_1_1C3B8(M739CAM *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1C420(look, &d);
}

#pragma dont_inline off
/* Translates the camera by delta. */

void fn_1_1C420(M739CAM *cam, Vec *delta)
{
    PSVECAdd(delta, &cam->target, &cam->target);
    PSVECAdd(delta, &cam->pos, &cam->pos);
}

#pragma dont_inline on
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */

void fn_1_1C474(void *p)
{
#define LK ((M739CAM *)p)
    LK->up.x = lbl_1_rodata_6F0;
    LK->up.y = lbl_1_rodata_6F4;
    LK->up.z = lbl_1_rodata_6F0;
    LK->pos.x = lbl_1_rodata_6F0;
    LK->pos.y = lbl_1_rodata_6F0;
    LK->pos.z = lbl_1_rodata_6F8;
    LK->target.x = lbl_1_rodata_6F0;
    LK->target.y = lbl_1_rodata_6F0;
    LK->target.z = lbl_1_rodata_6F0;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */

void fn_1_1C508(M739CAM *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */

void fn_1_1C574(M739CAM *look, Vec *a, Vec *b, f32 t)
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

#pragma dont_inline off
#pragma dont_inline on
#pragma dont_inline off
void fn_1_1C62C(M739CAM *cam, u16 cameraBit)
{
    Hu3DCameraPosSetV(cameraBit, &cam->pos, &cam->up, &cam->target);
}
#pragma dont_inline reset

#pragma dont_inline off

#pragma dont_inline on
void fn_1_1C66C(M739CAM *cam, u16 cameraBit)
{
    Hu3DCameraPosGet(cameraBit, &cam->pos, &cam->up, &cam->target);
}
#pragma dont_inline off

void fn_1_1C6AC(M739CAM *cam)
{
    Hu3DShadowPosSet(&cam->pos, &cam->up, &cam->target);
}

#pragma dont_inline on
/* Runs the camera solver over a list of targets; returns its result. */

f32 fn_1_1C6E4(M739CAM *look, M739VIEW *b, M739VEC *list)
{
    M739SOLVE s;
    M739SOLVE *sp = &s;
    M739SVEC *va = &sp->a;
    M739SVEC *va2 = va;
    M739SVEC *vb;
    M739SVEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_1CAD8(&s, look, b, (M739SVEC *)list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_1BACC(d);
    }
    fn_1_4F30(&s.a, 0);
    return res;
}

M739SOLVE *fn_1_1C7B0(M739SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1BACC(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_4F30(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1BACC(s);
        }
    }
    return s;
}

M739VEC *fn_1_1C87C(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_1C910(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

/* Single target version of fn_1_1C6E4. */

f32 fn_1_1C99C(M739CAM *look, M739VIEW *b, void *target)
{
    M739SOLVE s;
    M739VEC list;
    M739VEC *lp = &list;
    M739VEC *lp2;
    M739SOLVE *sp;
    M739VEC *va;
    M739VEC *va2;
    M739VEC *vb;
    M739VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1D7B8(lp2, 1, (s32 *)&target);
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
    fn_1_1CAD8(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_1BACC(d);
    }
    fn_1_4F30(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_1BACC(d2);
    }
    return ret;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */

void fn_1_1CAD8(M739SOLVE *s, M739CAM *look, void *b, M739SVEC *arr)
{
    if (fn_1_1CB68(s, look, arr) > 0) {
        fn_1_1CD30(s, b);
        fn_1_1CED0(s);
        fn_1_1D1A8(s);
        fn_1_1D27C(s, b);
        fn_1_1D58C(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */

typedef struct M739IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M739INTVEC;
s32 fn_1_1CB68(M739SOLVE *s, M739CAM *look, M739SVEC *arr)
{
    f32 r;
    M739SPHERE **volatile ptmp;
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
    M739SPHERE *sp;
    M739SPHERE ***pd;
    M739SPHERE **pp;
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
    fn_1_4FBC(&s->a);
    s->b.count = 0;
    fn_1_1D9E4(&s->a, cnt);
    fn_1_1D8B0(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M739SPHERE ***)&arr->data;
        ptmp = (M739SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_73C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_4980(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_45C8((M739INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
namespace __fn_1_1CD30 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_740; /* one half */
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
extern "C" void fn_1_1CD30(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_740);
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
namespace __fn_1_1CED0 {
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
extern "C" void fn_1_1CED0(CameraFitter *self)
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

void fn_1_1D1A8(M739SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M739_Max2(s->sx, s->sy);
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */

void fn_1_1D27C(M739SOLVE *s, void *b)
{
#define vp ((M739VIEW *)b)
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
        k = M739_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M739_Clamp01(vp->biasX);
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

void fn_1_1D58C(M739SOLVE *s, M739CAM *look)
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

void fn_1_1D654(M739VIEW *v)
{
    v->w = lbl_1_rodata_750;
    v->h = lbl_1_rodata_754;
    v->mLeft = lbl_1_rodata_758;
    v->mRight = lbl_1_rodata_758;
    v->mTop = lbl_1_rodata_75C;
    v->mBottom = lbl_1_rodata_75C;
    v->fov = lbl_1_rodata_760;
    v->biasX = lbl_1_rodata_740;
    v->biasY = lbl_1_rodata_740;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */

void fn_1_1D6E8(M739VIEW *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_764 * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */

void fn_1_1D760(M739VIEW *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_768 * v->fov;
}

/* std::vector<void *>(n, value): allocates n slots and fills them with *val. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D7B8 {
extern "C" char lbl_1_data_715[];
extern "C" char lbl_1_data_700[];
extern "C" void fn_1_1D7B8(__vector<u32, lbl_1_data_715> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_700);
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

/* vector<float>::reserve(n); the elements are moved as plain words. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D8B0 {
extern "C" char lbl_1_data_715[];
extern "C" char lbl_1_data_74C[];
extern "C" void fn_1_1D8B0(__vector<u32, lbl_1_data_715> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_74C);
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

/* vector<Vec>::reserve(n). */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1D9E4 {
extern "C" char lbl_1_data_715[];
extern "C" char lbl_1_data_74C[];
extern "C" void fn_1_1D9E4(__vector<__vec3, lbl_1_data_715> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_74C);
        }
        __vector<__vec3, lbl_1_data_715> temporary(self->allocator_ref());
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

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */

void fn_1_1DC08(M739CAM *look, M739POSE *pose)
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

void fn_1_1DCA8(M739CAM *look, M739POSE *pose)
{
    Mtx m;

    fn_1_1C364(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->rot, m);
}

/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */

void fn_1_1DD0C(M739CAM *out, M739POSE *a, M739POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->rot, &b->rot, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_7AC - t);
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

void fn_1_1DE1C(M739CAM *out, M739CAM *a, M739CAM *b, f32 t)
{
    M739POSE pa;
    M739POSE pb;

    fn_1_1DCA8(a, &pa);
    fn_1_1DCA8(b, &pb);
    M739_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
M739FOCUS *fn_1_1DF8C(M739FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_1E3F4((u8 *)p);
    p->w = lbl_1_rodata_7B0;
    return p;
}

/* Copy constructor. */

M739FOCUS *fn_1_1E004(M739FOCUS *p, M739FOCUS *src)
{
    fn_1_1E178(p, src);
    fn_1_1E3F4((u8 *)p);
    return p;
}

M739FOCUS *fn_1_1E048(M739FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_1E3F4((u8 *)p);
    return p;
}

M739FOCUS *fn_1_1E0DC(M739FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_1E3F4((u8 *)p);
    p->w = lbl_1_rodata_7B0;
    return p;
}

void fn_1_1E178(M739FOCUS *dst, M739FOCUS *src)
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
void fn_1_1E1E0(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_1E204(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

void *fn_1_1E220(void *p, s16 del)
{
    if (p != 0) {
        fn_1_1E414(p);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* Appends every active focus node with the given id to the list. */

void fn_1_1E274(M739VEC *list, s32 idx)
{
    M739FOCUS *it = lbl_1_bss_2A0;

    while (it != 0) {
        if (it->flagA && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            fn_1_45C8(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_1E334(M739VEC *list, s32 idx)
{
    M739FOCUS *it = lbl_1_bss_2A0;

    while (it != 0) {
        if (it->flagB && it->val == idx) {
            void ***pd = &list->data;
            void **end = *pd + list->count;

            fn_1_45C8(list, end, 1, (void **)&it);
        }
        it = it->next;
    }
}

void fn_1_1E3F4(u8 *p)
{
    *(void **)(p + 0x18) = lbl_1_bss_2A0;
    lbl_1_bss_2A0 = p;
}

#pragma dont_inline on
/* Unlinks a node from the focus list. */

void fn_1_1E414(M739FOCUS *p)
{
    M739FOCUS **link = (M739FOCUS **)&lbl_1_bss_2A0;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

#pragma dont_inline off
void fn_1_1E450(M739FLAGS *p, u32 v)
{
    p->val = v;
}

void fn_1_1E460(M739FLAGS *p)
{
    p->flagA = 0;
}

void fn_1_1E474(M739FLAGS *p)
{
    p->flagA = 1;
}

void fn_1_1E488(M739FLAGS *p)
{
    p->flagB = 0;
}

void fn_1_1E49C(M739FLAGS *p)
{
    p->flagB = 1;
}

#pragma dont_inline on
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */

M739CAMMOTION *fn_1_1E4B0(M739CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_2966C(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_7A8;
    thisP->vtbl = lbl_1_data_7A8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1E5D8(thisP, bit);
    fn_1_2EE20((M739MODEL *)thisP, 0x40000002);
    return thisP;
}

M739CAMMOTION *fn_1_1E548(M739CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_7A8;
        thisP->vtbl = lbl_1_data_7A8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_29748(thisP->base, 0);
        if (thisP != 0) {
            fn_1_2EDD8((M739MODEL *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

void fn_1_1E5D8(M739CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_2EDD8((M739MODEL *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_2F1B4((M739MODEL *)thisP, 0);
    fn_1_2FF7C((M739MODEL *)thisP, lbl_1_rodata_7B8, 1);
}

void fn_1_1E664(M739CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_1E714(thisP)) {
        m = (s16)(s32)((M739MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}

/*11A88*/

void fn_1_1E6C0(M739CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_1E714(thisP)) {
        m = (s16)(s32)((M739MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}

/*11ADC*/

s32 fn_1_1E714(M739CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/*11B10*/
/* Progress of the camera motion (time / length), 0 when there is none. */

f32 fn_1_1E748(M739CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_7BC;
    }
    return fn_1_2FDF4(thisP) / fn_1_2FEE0((M739MODEL *)thisP);
}

/*11B88*/
/* Releases the model once the motion is done. */

void fn_1_1E7C0(M739CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_30124(thisP)) {
        fn_1_2EDD8((M739MODEL *)thisP, -1);
    }
}

asm void fn_1_1E820(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1E7C0
}

asm void fn_1_1E828(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1E548
}

/*11C50*/
/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */

M739CHAR *fn_1_1E830(M739CHAR *c, s32 id, s32 arg)
{
    fn_1_2EB60((struct M739Model_s *)c, id, arg);
    c->id = id;
    {
        M739VECV *m1 = &c->motions;
        M739VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off
void *fn_1_1E8BC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1F900(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_1E91C(void *p, s16 del)
{
    if (p != 0) {
        fn_1_1F900(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* Default char wrapper: no model, no char id, empty motion cache. */

M739CHAR *fn_1_1E974(M739CHAR *c)
{
    {
        M739CHAR *t1 = c;

        t1->model = -1;
    }
    c->id = -1;
    {
        M739VECV *m1 = &c->motions;
        M739VECV *m2 = m1;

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
namespace __fn_1_1E9CC {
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
extern "C" void fn_1_1F250(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_1F900(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_2EDD8(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_1E9CC(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_1F250(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_1F900(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_2EDD8(self, -1);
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

void fn_1_1EAE0(M739CHAR *c, s16 del, s32 id)
{
    fn_1_2EDD8((M739MODEL *)c, del);
    c->id = id;
}

/*11F44*/
/* Creates the char motion for key and caches it. */

void fn_1_1EB24(M739CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M739MOTENT *pos;
    M739MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M739MOTENT *)*pd + c->motions.count;
    fn_1_1F2C8(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/*11FD4*/
/* Same for a list of keys. */

void fn_1_1EBB4(CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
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
        pd = (void **)&c->motions.data;
        pos = (MOTENT *)*pd + c->motions.count;
        fn_1_1F2C8((M739VECV *)(&c->motions), (void *)pos, 1, (void *)(&ent));
        CharMotionDataClose((s16)c->id);
    }
}

/*1208C*/
/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */

void fn_1_1EC6C(CHARMOD *c, u32 key, u32 attr)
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
    mot = fn_1_1F0BC((M739CHAR *)c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2EE58((M739MODEL *)((MODELREC *)c), resetBits);
        fn_1_2EE20((M739MODEL *)((MODELREC *)c), setBits);
    }
}

/*1215C*/
/* Blends into the motion for key unless it is already current or being shifted to. */

void fn_1_1ED3C(M739MODEL *model, u32 anim, f32 a, f32 b, u32 flags)
{
#define c ((M739CHAR *)model)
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
    mot = fn_1_1F0BC(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

/*1224C*/

void fn_1_1EE2C(M739MODEL *model, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1F0BC((M739CHAR *)model, key), attr);
}

#pragma dont_inline off
void fn_1_1EE68(M739CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

#pragma dont_inline on
/*122C4*/
/* Current motion time, or the shift time minus one frame while blending. */

f32 fn_1_1EEA4(M739CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_800;
    }
    return CharMotionTimeGet((s16)c->id);
}

#pragma dont_inline off
f32 fn_1_1EF10(M739CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_1EF44(M739CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

#pragma cplusplus on
namespace __fn_1_1EF88 {
/* The comparison is a C++ bool: the result needs no clrlwi here, callers test it as one byte. */
extern "C" bool fn_1_1EF88(M739CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}
}
#pragma cplusplus reset

#pragma dont_inline on
/*123E4*/

void fn_1_1EFC4(M739CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M739MODEL *)c)->id;

    Hu3DMotionOverlaySet(model, fn_1_1F0BC(c, key));
}

#pragma dont_inline off
void fn_1_1F018(M739CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_1F060(M739CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}
#pragma dont_inline on
u32 fn_1_1F0A8(s32 *p, u32 v)
{
    return ((M737MOTENT *)p)->key == v;
}
#pragma dont_inline reset


#pragma dont_inline on

#pragma dont_inline off

#pragma dont_inline on
/*124DC*/
/* Motion id for a key; creates and caches the char motion on first use. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F0BC {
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

extern "C" void fn_1_1F2C8(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_1F0A8(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1344[];
extern "C" const char *lbl_1_data_1034[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_1F2C8(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_1F0BC(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_1F0A8), dataNum));
    if (record == last) {
        printf(lbl_1_data_1344, lbl_1_data_1034[u16(dataNum)]);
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

void fn_1_1F250(M739MOTENT *it, M739MOTENT *last, M739KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/*126E8*/
/* vector<M739MOTENT>::insert(pos, n, value) from the MSL headers. */

#pragma dont_inline off
void fn_1_1F2C8(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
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
    M784INTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784INTVEC *volatile vp;
    M784INTVEC *volatile tp;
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
    M784INTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784INTVEC *volatile t_9c;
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
    M784INTVEC *volatile t_5c;
    M784INTVEC *volatile t_58;
    M784INTVEC *volatile t_54;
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
        fprintf(&__files[2], (char *)lbl_1_data_136C);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = (void **)&v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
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
        nb1 = __nw__FUl(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1389);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = (s32 *)nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = (M784MOTENT *)tmp.data;
        t_48 = (void **)&v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = (void **)&v->data;
        t_3c = (M784MOTENT *)*t_40 + v->count;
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
            v->data = (s32 *)sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_1F98C((M739VECV *)((M784VEC *)&tmp));
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_1BACC(dl);
        }
    }
}
#pragma dont_inline on

/*12D20*/
/* vector<M739MOTENT> dtor shape: clear, free the buffer, free the object. */

M739VECV *fn_1_1F900(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1F98C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1F98C {
extern "C" void fn_1_1F98C(__vector<__words<2> > *self)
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

/* vector default constructor (empty). */
static inline void M739SVecInit(M739SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void M739SVecCtor(M739SVEC *v)
{
    M739SVEC *self = v; // MATCH HACK

    M739SVecInit(self);
}

/* Debug draw constructor: a hook model (layer 7) collecting points, colours, lines, triangles, spheres and
 * cylinders for one frame, plus a 12 KB display list cache for the sphere / cylinder meshes. */
/* new M739DLCACHE(size) */
static inline M739DLCACHE *M739DlCacheNew(u32 size)
{
    M739DLCACHE *dl = __nw__FUl(sizeof(M739DLCACHE));

    if (dl != 0) {
        dl = fn_1_2BC00(dl, size);
    }
    return dl;
}

M739DEBUG *fn_1_1F9E8(M739DEBUG *d, void *hook)
{
    fn_1_2EA58(&d->model, hook);
    M739SVecCtor(&d->points);
    M739SVecCtor(&d->colors);
    M739SVecCtor(&d->lines);
    M739SVecCtor(&d->tris);
    M739SVecCtor(&d->spheres);
    M739SVecCtor(&d->cylinders);
    d->dl = M739DlCacheNew(0x3000);
    fn_1_1D9E4(&d->points, 0x80);
    fn_1_21FE4(&d->colors, 0x80);
    fn_1_2F1B4(&d->model, 7);
    return d;
}

#pragma cplusplus on
static inline M739DBGLINE *&M739DbgLineBuf(M739SVEC &v)
{
    return (M739DBGLINE *&)v.data;
}

static inline M739DBGLINE *M739DbgLineEnd(M739SVEC &v)
{
    return M739DbgLineBuf(v) + v.count;
}

static inline M739DBGTRI *&M739DbgTriBuf(M739SVEC &v)
{
    return (M739DBGTRI *&)v.data;
}

static inline M739DBGTRI *M739DbgTriEnd(M739SVEC &v)
{
    return M739DbgTriBuf(v) + v.count;
}

static inline M739DBGCYL *&M739DbgCylBuf(M739SVEC &v)
{
    return (M739DBGCYL *&)v.data;
}

static inline M739DBGCYL *M739DbgCylEnd(M739SVEC &v)
{
    return M739DbgCylBuf(v) + v.count;
}

static inline Vec *&M739DbgVecBuf(M739SVEC &v)
{
    return (Vec *&)v.data;
}

static inline Vec *M739DbgVecEnd(M739SVEC &v)
{
    return M739DbgVecBuf(v) + v.count;
}

static inline u32 *&M739DbgColBuf(M739SVEC &v)
{
    return (u32 *&)v.data;
}

static inline u32 *M739DbgColEnd(M739SVEC &v)
{
    return M739DbgColBuf(v) + v.count;
}

static inline M739DBGSPHERE *&M739DbgSphBuf(M739SVEC &v)
{
    return (M739DBGSPHERE *&)v.data;
}

static inline M739DBGSPHERE *M739DbgSphEnd(M739SVEC &v)
{
    return M739DbgSphBuf(v) + v.count;
}

static inline s32 M739DbgSize(M739SVEC &v)
{
    return v.count;
}

/* Appends a point / colour and returns its index. */
static inline s32 M739DbgAddPoint(M739SVEC &v, Vec *p)
{
    fn_1_4980(&v, M739DbgVecEnd(v), 1, p);
    return M739DbgSize(v) - 1;
}

static inline s32 M739DbgAddColor(M739SVEC &v, u32 *c)
{
    fn_1_219C0(&v, (GXColor *)M739DbgColEnd(v), 1, (GXColor *)c);
    return M739DbgSize(v) - 1;
}

#pragma cplusplus reset

/* Queues a line a-b. */
#pragma cplusplus on
extern "C" void fn_1_1FB3C(M739DEBUG *d, Vec *a, Vec *b, u32 color)
{
    M739DBGLINE line;
    u32 c;

    line.a = M739DbgAddPoint(d->points, a);
    line.b = M739DbgAddPoint(d->points, b);
    c = color;
    line.color = M739DbgAddColor(d->colors, &c);
    fn_1_22210(&d->lines, M739DbgLineEnd(d->lines), 1, &line);
}
#pragma cplusplus reset

#pragma dont_inline off
/* Sends one indexed line (position / colour pairs). */
void fn_1_1FC60(M739DEBUG *d, M739DBGLINE *l)
{
    GXPosition1x16(l->a);
    GXColor1x16(l->color);
    GXPosition1x16(l->b);
    GXColor1x16(l->color);
}

/* Queues a triangle a-b-c. */
#pragma cplusplus on
extern "C" void fn_1_1FCCC(M739DEBUG *d, Vec *a, Vec *b, Vec *c, u32 color)
{
    M739DBGTRI tri;
    u32 col;

    tri.a = M739DbgAddPoint(d->points, a);
    tri.b = M739DbgAddPoint(d->points, b);
    tri.c = M739DbgAddPoint(d->points, c);
    col = color;
    tri.color = M739DbgAddColor(d->colors, &col);
    fn_1_22804(&d->tris, M739DbgTriEnd(d->tris), 1, &tri);
}
#pragma cplusplus reset

#pragma dont_inline off
/* Sends one indexed triangle. */
void fn_1_1FE4C(M739DEBUG *d, M739DBGTRI *t)
{
    GXPosition1x16(t->a);
    GXColor1x16(t->color);
    GXPosition1x16(t->b);
    GXColor1x16(t->color);
    GXPosition1x16(t->c);
    GXColor1x16(t->color);
}

#pragma cplusplus on
/* Queues a sphere. */
extern "C" void fn_1_1FED8(M739DEBUG *d, Vec *center, f32 radius, u32 color)
{
    M739DBGSPHERE s;
    u32 c;

    s.center = M739DbgAddPoint(d->points, center);
    c = color;
    s.color = M739DbgAddColor(d->colors, &c);
    s.radius = radius;
    fn_1_22E28(&d->spheres, M739DbgSphEnd(d->spheres), 1, &s);
}
#pragma cplusplus reset
#pragma dont_inline on

/* Draws one sphere (8 x 16 mesh, display list key 1). */
#pragma cplusplus on
static inline Vec &M739DbgVecAt(M739SVEC &v, u32 i)
{
    return M739DbgVecBuf(v)[i];
}
static inline GXColor *&M739DbgRgbaBuf(M739SVEC &v)
{
    return (GXColor *&)v.data;
}
static inline GXColor &M739DbgRgbaAt(M739SVEC &v, u32 i)
{
    return M739DbgRgbaBuf(v)[i];
}
static inline M739DLCACHE *M739DbgDl(M739DEBUG *d)
{
    return d->dl;
}
#pragma dont_inline off
extern "C" void fn_1_1FFBC(M739DEBUG *d, M739DBGSPHERE *s)
{
    Vec &c = M739DbgVecAt(d->points, s->center);
    f32 r = s->radius;
    Mtx m;

    PSMTXScale(m, r, r, r);
    M739MtxTransApply(m, m, c.x, c.y, c.z);
    PSMTXConcat(d->base, m, m);
    GXSetChanMatColor(GX_COLOR0A0, M739DbgRgbaAt(d->colors, s->color));
    GXLoadPosMtxImm(m, GX_PNMTX0);
    if (fn_1_2BDDC(M739DbgDl(d), 1)) {
        GXDrawSphere(8, 16);
        fn_1_2BF08(M739DbgDl(d));
    }
}
#pragma dont_inline on
#pragma cplusplus reset

#pragma dont_inline off
/* Queues a cylinder a-b. */
#pragma cplusplus on
extern "C" void fn_1_20120(M739DEBUG *d, Vec *a, Vec *b, f32 radius, u32 color)
{
    M739DBGCYL cyl;
    u32 c;

    cyl.a = M739DbgAddPoint(d->points, a);
    cyl.b = M739DbgAddPoint(d->points, b);
    c = color;
    cyl.color = M739DbgAddColor(d->colors, &c);
    cyl.radius = radius;
    fn_1_2341C(&d->cylinders, M739DbgCylEnd(d->cylinders), 1, &cyl);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* |a - b| < eps. */
#pragma cplusplus on
extern "C" bool fn_1_20250(f32 a, f32 b, f32 eps)
{
    a = a - b;
    return a > -eps && a < eps;
}
#pragma cplusplus reset

/* Rotation turning +Z toward b - a; returns the distance (the matrix is left alone when it is ~0). */
f32 fn_1_20288(Mtx out, Vec *a, Vec *b)
{
    Vec d;
    f32 len;
    Quaternion q;

    PSVECSubtract(b, a, &d);
    len = M739VecMag(&d);
    if (len < 0.00001f) {
        return len;
    }
    if (fn_1_20250(d.z / len, -1.0f, 0.00001f)) {
        q.x = 0.0f;
        q.y = 1.0f;
        q.z = 0.0f;
        q.w = 0.0f;
    } else {
        fn_1_2E500(&q, &lbl_1_rodata_808, &d);
    }
    PSMTXQuat(out, &q);
    return len;
}

/* Draws one cylinder (8 sides, display list key 2) from a to b. */
#pragma cplusplus on
extern "C" void fn_1_203E0(M739DEBUG *d, M739DBGCYL *c)
{
    Vec &a = M739DbgVecAt(d->points, c->a);
    Vec &b = M739DbgVecAt(d->points, c->b);
    Mtx rot;
    Mtx m;
    f32 len;

    len = fn_1_20288(rot, &a, &b);
    if (len < 0.00001f) {
        return;
    }
    PSMTXTrans(m, 0.0f, 0.0f, 1.0f);
    M739MtxScaleApply(m, m, c->radius, c->radius, len / 2.0f);
    PSMTXConcat(rot, m, m);
    M739MtxTransApply(m, m, a.x, a.y, a.z);
    PSMTXConcat(d->base, m, m);
    GXSetChanMatColor(GX_COLOR0A0, M739DbgRgbaAt(d->colors, c->color));
    GXLoadPosMtxImm(m, GX_PNMTX0);
    if (fn_1_2BDDC(M739DbgDl(d), 2)) {
        GXDrawCylinder(8);
        fn_1_2BF08(M739DbgDl(d));
    }
}
#pragma cplusplus reset

#pragma dont_inline off
/* Drops everything queued. */
void fn_1_2072C(M739DEBUG *d)
{
    fn_1_4FBC(&d->points);
    fn_1_23A40((M739SVEC *)&d->colors);
    fn_1_23B40(&d->lines);
    fn_1_23C40((M739VECV *)&d->tris);
    fn_1_23D40(&d->spheres);
    fn_1_23E40((M739VECV *)&d->cylinders);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_20784 {
/* mem_fun / bind1st for a one-argument member function (MSL <functional>). */
template <class Result, class T, class Arg> class mem_fun1_t {
public:
    Result (T::*call_target_)(Arg);
    explicit mem_fun1_t(Result (T::*function)(Arg)) : call_target_(function) {}
    Result operator()(T *object, Arg argument) const { return (object->*call_target_)(argument); }
};
template <class Result, class T, class Arg>
inline mem_fun1_t<Result, T, Arg> mem_fun(Result (T::*function)(Arg))
{
    return mem_fun1_t<Result, T, Arg>(function);
}
template <class Result, class T, class Arg> class __mem_binder1st {
public:
    mem_fun1_t<Result, T, Arg> op;
    T *value;
    __mem_binder1st(const mem_fun1_t<Result, T, Arg> &operation, T *const first) : op(operation), value(first) {}
    Result operator()(Arg second) const { return op(value, second); }
};
template <class Result, class T, class Arg, class U>
inline __mem_binder1st<Result, T, Arg> bind1st(const mem_fun1_t<Result, T, Arg> &operation, const U &first)
{
    return __mem_binder1st<Result, T, Arg>(operation, first);
}

/* The debug queues as vectors (capacity, size, buffer). */
template <class T> class Vector {
public:
    s32 capacity;
    u32 count;
    T *buffer;
    T *&data() { return buffer; }
    T *begin() { return data(); }
    T *end() { return data() + count; }
    u32 size() const { return count; }
};

/* The debug draw object with its draw members (fn_1_203E0 / 1FFBC / 1FE4C / 1FC60). */
struct Debug {
    M739MODEL model;
    Mtx base;
    Vector<Vec> points;
    Vector<GXColor> colors;
    Vector<M739DBGLINE> lines;
    Vector<M739DBGTRI> tris;
    Vector<M739DBGSPHERE> spheres;
    Vector<M739DBGCYL> cylinders;
    M739DLCACHE *dl;
    void drawCylinder(M739DBGCYL &c);
    void drawSphere(M739DBGSPHERE &s);
    void drawTri(M739DBGTRI &t);
    void drawLine(M739DBGLINE &l);
};
struct DebugHolder {
    Debug *debug;
    static DebugHolder *instance()
    {
        ((void)0); /* assert(self != 0), compiled out */
        return (DebugHolder *)lbl_1_bss_1D4;
    }
    Debug *get() { return debug; }
};
typedef void (Debug::*CylFn)(M739DBGCYL &);
typedef void (Debug::*SphFn)(M739DBGSPHERE &);
typedef void (Debug::*TriFn)(M739DBGTRI &);
typedef void (Debug::*LineFn)(M739DBGLINE &);
extern "C" s32 lbl_1_data_13A8[3]; /* &Debug::drawCylinder */
extern "C" s32 lbl_1_data_13B4[3]; /* &Debug::drawSphere */
extern "C" s32 lbl_1_data_13C0[3]; /* &Debug::drawTri */
extern "C" s32 lbl_1_data_13CC[3]; /* &Debug::drawLine */

/* Debug draw hook: alpha blended, depth tested, vertex coloured. Draws the cylinders and spheres (lit by the
 * material colour), then the triangles and lines from the indexed point / colour arrays, and clears the queues. */
extern "C" void fn_1_20784(M739MODEL *model, Mtx mtx)
{
    Debug *d = DebugHolder::instance()->get();

    PSMTXCopy(mtx, d->base);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetNumChans(1);
    GXSetChanAmbColor(GX_COLOR0A0, *(GXColor *)lbl_1_rodata_82C);
    GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    for_each(d->cylinders.begin(), d->cylinders.end(), bind1st(mem_fun(*(CylFn *)lbl_1_data_13A8), d));
    for_each(d->spheres.begin(), d->spheres.end(), bind1st(mem_fun(*(SphFn *)lbl_1_data_13B4), d));
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetArray(GX_VA_POS, d->points.begin(), sizeof(Vec));
    GXSetArray(GX_VA_CLR0, d->colors.begin(), sizeof(GXColor));
    DCStoreRangeNoSync(d->points.begin(), d->points.size() * sizeof(Vec));
    GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    if (d->tris.size() != 0) {
        GXBegin(GX_TRIANGLES, GX_VTXFMT0, d->tris.size() * 3);
        for_each(d->tris.begin(), d->tris.end(), bind1st(mem_fun(*(TriFn *)lbl_1_data_13C0), d));
    }
    if (d->lines.size() != 0) {
        GXBegin(GX_LINES, GX_VTXFMT0, d->lines.size() * 2);
        for_each(d->lines.begin(), d->lines.end(), bind1st(mem_fun(*(LineFn *)lbl_1_data_13CC), d));
    }
    fn_1_2072C((M739DEBUG *)d);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* The debug draw object as its C++ class. */
#pragma cplusplus on
/* The six empty vectors of the debug draw object. */
static inline void DebugVecs(M739DEBUG *d)
{
    M739SVecCtor(&d->points);
    M739SVecCtor(&d->colors);
    M739SVecCtor(&d->lines);
    M739SVecCtor(&d->tris);
    M739SVecCtor(&d->spheres);
    M739SVecCtor(&d->cylinders);
}
struct M739DebugObj {
    M739DEBUG d;
    M739DebugObj(void *hook)
    {
        fn_1_2EA58(&d.model, hook);
        DebugVecs(&d);
        d.dl = M739DlCacheNew(0x3000);
        fn_1_1D9E4(&d.points, 0x80);
        fn_1_21FE4(&d.colors, 0x80);
        fn_1_2F1B4(&d.model, 7);
    }
};
/* Takes ownership of the debug draw object. */
static inline void SetDebug(M739DEBUG **h, M739DEBUG *d)
{
    *h = d;
}

/* Debug draw holder constructor: registers itself in bss_1D4 and creates the debug draw object. */
extern "C" M739DEBUG **fn_1_210B4(M739DEBUG **h)
{
    lbl_1_bss_1D4 = h;
    SetDebug(h, (M739DEBUG *)new M739DebugObj(fn_1_20784));
    return h;
}
#pragma cplusplus reset

#pragma dont_inline on
/* Debug draw holder destructor. */
M739DEBUG **fn_1_2124C(M739DEBUG **h, s16 del)
{
    M739DEBUG *d;

    if (h != 0) {
        if (h != 0 && (d = *h) != 0) {
            if (&d->dl != 0) {
                fn_1_2BD5C(d->dl, 1);
            }
            if (&d->cylinders != 0 && &d->cylinders != 0) {
                fn_1_23E9C((M739VEC *)&d->cylinders, 0);
            }
            if (&d->spheres != 0 && &d->spheres != 0) {
                fn_1_23D9C((M739VEC *)&d->spheres, 0);
            }
            if (&d->tris != 0 && &d->tris != 0) {
                fn_1_23C9C((M739VEC *)&d->tris, 0);
            }
            if (&d->lines != 0 && &d->lines != 0) {
                fn_1_23B9C((M739VEC *)&d->lines, 0);
            }
            if (&d->colors != 0 && &d->colors != 0) {
                fn_1_23A9C((M739VEC *)&d->colors, 0);
            }
            if (&d->points != 0 && &d->points != 0) {
                fn_1_4F30((M739VEC *)&d->points, 0);
            }
            MODEL_DTOR(&d->model);
            fn_1_1BACC(d);
        }
        if (h != 0) {
            lbl_1_bss_1D4 = 0;
        }
        if (del > 0) {
            fn_1_1BACC(h);
        }
    }
    return h;
}

#pragma dont_inline off
/* Empty virtual slots. */

void fn_1_213E0(void) { }

/* Empty virtual slots. */

void fn_1_213E4(void) { }

/* Empty virtual slots. */

void fn_1_213E8(Vec *a, Vec *b, GXColor *color) { }

/* Empty virtual slots. */

void fn_1_213EC(void) { }

/* Empty virtual slots. */

void fn_1_213F0(void) { }

/* Empty virtual slots. */

void fn_1_213F4(void) { }

/* Empty virtual slots. */

void fn_1_213F8(void) { }

/* Empty virtual slots. */

void fn_1_213FC(void) { }

void *fn_1_21400(void **p, s16 del)
{
    if (p != 0) {
        fn_1_2BD5C(*p, 1);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21458(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_23E9C(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_214B8(void *p, s16 del)
{
    if (p != 0) {
        fn_1_23E9C(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21510(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_23D9C(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21570(void *p, s16 del)
{
    if (p != 0) {
        fn_1_23D9C(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_215C8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_23C9C(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21628(void *p, s16 del)
{
    if (p != 0) {
        fn_1_23C9C(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21680(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_23B9C(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_216E0(void *p, s16 del)
{
    if (p != 0) {
        fn_1_23B9C(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21738(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_23A9C(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_21798(void *p, s16 del)
{
    if (p != 0) {
        fn_1_23A9C(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* Debug draw destructor. */
#pragma dont_inline off
M730DEBUG ** fn_1_217F0(M730DEBUG **h, s16 del)
{
    M730DEBUG *d;

    if (h != 0) {
        d = *h;
        if (d != 0) {
            if (&d->dl != 0) {
                (extern M730DLCACHE *)fn_1_2BD5C((M739DLCACHE *)(d->dl), 1);
            }
            if (&d->cylinders != 0 && &d->cylinders != 0) {
                (extern M730VEC *)fn_1_23E9C((M739SVEC *)((M730VEC *)&d->cylinders), 0);
            }
            if (&d->spheres != 0 && &d->spheres != 0) {
                (extern M730VEC *)fn_1_23D9C((M739SVEC *)((M730VEC *)&d->spheres), 0);
            }
            if (&d->tris != 0 && &d->tris != 0) {
                (extern M730VEC *)fn_1_23C9C((M739SVEC *)((M730VEC *)&d->tris), 0);
            }
            if (&d->lines != 0 && &d->lines != 0) {
                (extern M730VEC *)fn_1_23B9C((M739SVEC *)((M730VEC *)&d->lines), 0);
            }
            if (&d->colors != 0 && &d->colors != 0) {
                (extern M730VEC *)fn_1_23A9C((M739SVEC *)((M730VEC *)&d->colors), 0);
            }
            if (&d->points != 0 && &d->points != 0) {
                (extern M730VEC *)fn_1_4F30((M739VECV *)((M730VEC *)&d->points), 0);
            }
            if ((&d->model) != 0) {          if ((&d->model) != 0) {              fn_1_2EDD8((M739MODEL *)((&d->model)), -1);          }      };
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(h);
        }
    }
    return h;
}
#pragma dont_inline on

#pragma dont_inline off
/* Singleton destructors: clear the global pointer. */

void *fn_1_21964(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_1D4 = 0;
        if (del > 0) {
            fn_1_1BACC(((void *)p));
        }
    }
    return ((void *)p);
}

/* vector<GXColor>::insert(pos, n, value) (fn_1_4980's template, 4-byte elements). */
void fn_1_219C0(M739SVEC *v, GXColor *pos, u32 n, GXColor *volatile val)
{
    M739SVEC tmp;
    volatile s32 after;
    GXColor *volatile pe;
    volatile u32 newCount;
    GXColor *volatile oldEnd;
    GXColor *volatile cA;
    GXColor *volatile cB;
    GXColor *volatile cC;
    volatile u32 kk;
    M739SVEC *volatile vp;
    M739SVEC *volatile tp;
    GXColor *volatile nb2;
    GXColor *volatile nb1;
    GXColor *volatile c1;
    GXColor *volatile c2;
    GXColor *volatile c3;
    GXColor *volatile bs;
    GXColor *volatile bd;
    GXColor *volatile de;
    GXColor *volatile db;
    GXColor *volatile dl;
    GXColor *volatile swData;
    volatile s32 swCount;
    GXColor *volatile dd;
    volatile s32 swCap;
    GXColor *val2;
    GXColor *q;
    GXColor *end;
    GXColor *p;
    GXColor *pf;
    u32 cap;
    GXColor *p1;
    GXColor *dst;
    GXColor *src;
    GXColor *q1;
    GXColor *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    {
        M739SVEC *volatile vt = v;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        maxn = m3;
    }
    if (n > maxn || v->count > maxn - n) {
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M739SVEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                GXColor **volatile epd = &v->data;
                GXColor *volatile ev = *epd + v->count;

                end = ev;
            }
            after = end - pos;
            val2 = val;
            if (n > (u32)after) {
                p1 = end;
                while (n > (u32)after) {
                    {
                        GXColor *volatile t = p1;

                        (cA = t) != 0 ? (void)(*cA = *val) : (void)0;
                    }
                    p1++;
                    n--;
                    v->count++;
                }
                q1 = pos;
                while (q1 < end) {
                    {
                        GXColor *volatile t = p1;

                        (cB = t) != 0 ? (void)(*cB = *q1) : (void)0;
                    }
                    q1++;
                    p1++;
                    v->count++;
                }
            } else {
                q2 = end - n;
                pe = end;
                while (q2 < end) {
                    {
                        GXColor *volatile t = pe;

                        (cC = t) != 0 ? (void)(*cC = *q2) : (void)0;
                    }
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
                    bs = src = bs - 1;
                    bd = dst = bd - 1;
                    dst->r = src->r;
                    dst->g = src->g;
                    dst->b = src->b;
                    dst->a = src->a;
                }
            }
            kk = n;
            pf = pos;
            while (kk != 0) {
                pf->r = val2->r;
                pf->g = val2->g;
                pf->b = val2->b;
                pf->a = val2->a;
                pf++;
                kk--;
            }
        } else {
            {
                M739SVEC *volatile v0 = v;

                vp = v0;
            }
            tmp.unk0 = 0;
            tmp.count = 0;
            tmp.data = 0;
            newCount = v->count + n;
            {
                M739SVEC *volatile ca = v;
                M739SVEC *volatile cb;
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
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            tp = &tmp;
            nb1 = __nw__FUl(cap * 4);
            if (nb1 == 0) {
                fprintf((void *)(&__files[2]), "Memory allocation failure");
                fn_800F6464();
            }
            nb2 = nb1;
            tmp.data = nb2;
            {
                M739SVEC *volatile tq = &tmp;

                tq->unk0 = cap;
            }
            p = tmp.data;
            {
                GXColor **volatile pd = &v->data;
                GXColor *volatile b0 = *pd;

                q = b0;
            }
            {
                GXColor **volatile pd = &v->data;
                GXColor *volatile e0 = *pd + v->count;

                oldEnd = e0;
            }
            while (q < pos) {
                {
                    GXColor *volatile t = p;

                    (c1 = t) != 0 ? (void)(*c1 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            while (n != 0) {
                {
                    GXColor *volatile t = p;

                    (c2 = t) != 0 ? (void)(*c2 = *val) : (void)0;
                }
                p++;
                n--;
                tmp.count++;
            }
            while (q < oldEnd) {
                {
                    GXColor *volatile t = p;

                    (c3 = t) != 0 ? (void)(*c3 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            if (&tmp != v) {
                swCap = tmp.unk0;
                tmp.unk0 = v->unk0;
                v->unk0 = swCap;
                swData = tmp.data;
                tmp.data = v->data;
                v->data = swData;
                swCount = tmp.count;
                tmp.count = v->count;
                v->count = swCount;
            }
            {
                db = tmp.data;
                de = db + tmp.count;

                while (de > db) {
                    dd = --de;

                    (void)dd; // MATCH HACK
                }
            }
            tmp.count = 0;
            if (tmp.data != 0) {
                dl = tmp.data;
                fn_1_1BACC(dl);
            }
        }
    }
}

/* vector<GXColor>::reserve(n) (fn_1_1D9E4's template). */
#pragma cplusplus on
namespace std {
namespace __fn_1_21FE4 {
/* GXColor as a class the library can destroy. */
struct __rgba {
    u8 r, g, b, a;
};
extern "C" char lbl_1_data_13F5[];
extern "C" char lbl_1_data_140F[];
extern "C" void fn_1_21FE4(__vector<__rgba, lbl_1_data_13F5> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_140F);
        }
        __vector<__rgba, lbl_1_data_13F5> temporary(self->allocator_ref());
        temporary.data_ = temporary.allocator_ref().allocate(count);
        temporary.capacity_ref() = count;
        __rgba *out = temporary.storage_ref();
        __rgba *first = self->begin();
        __rgba *last = self->end();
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

/* vector<DebugLine>::insert(pos, n, value) (fn_1_4980's template). */
void fn_1_22210(M739SVEC *v, M739DBGLINE *pos, u32 n, M739DBGLINE *volatile val)
{
    M739SVEC tmp;
    volatile s32 after;
    M739DBGLINE *volatile pe;
    volatile u32 newCount;
    M739DBGLINE *volatile oldEnd;
    M739DBGLINE *volatile cA;
    M739DBGLINE *volatile cB;
    M739DBGLINE *volatile cC;
    volatile u32 kk;
    M739SVEC *volatile vp;
    M739SVEC *volatile tp;
    M739DBGLINE *volatile nb2;
    M739DBGLINE *volatile nb1;
    M739DBGLINE *volatile c1;
    M739DBGLINE *volatile c2;
    M739DBGLINE *volatile c3;
    M739DBGLINE *volatile bs;
    M739DBGLINE *volatile bd;
    M739DBGLINE *volatile de;
    M739DBGLINE *volatile db;
    M739DBGLINE *volatile dl;
    M739DBGLINE *volatile swData;
    volatile s32 swCount;
    M739DBGLINE *volatile dd;
    volatile s32 swCap;
    M739DBGLINE *val2;
    M739DBGLINE *q;
    M739DBGLINE *end;
    M739DBGLINE *p;
    M739DBGLINE *pf;
    u32 cap;
    M739DBGLINE *p1;
    M739DBGLINE *dst;
    M739DBGLINE *src;
    M739DBGLINE *q1;
    M739DBGLINE *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    {
        M739SVEC *volatile vt = v;
        volatile u32 m1 = 0x15555555;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        maxn = m3;
    }
    if (n > maxn || v->count > maxn - n) {
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M739SVEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                M739DBGLINE **volatile epd = &v->data;
                M739DBGLINE *volatile ev = *epd + v->count;

                end = ev;
            }
            after = end - pos;
            val2 = val;
            if (n > (u32)after) {
                p1 = end;
                while (n > (u32)after) {
                    {
                        M739DBGLINE *volatile t = p1;

                        (cA = t) != 0 ? (void)(*cA = *val) : (void)0;
                    }
                    p1++;
                    n--;
                    v->count++;
                }
                q1 = pos;
                while (q1 < end) {
                    {
                        M739DBGLINE *volatile t = p1;

                        (cB = t) != 0 ? (void)(*cB = *q1) : (void)0;
                    }
                    q1++;
                    p1++;
                    v->count++;
                }
            } else {
                q2 = end - n;
                pe = end;
                while (q2 < end) {
                    {
                        M739DBGLINE *volatile t = pe;

                        (cC = t) != 0 ? (void)(*cC = *q2) : (void)0;
                    }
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
                    bs = src = bs - 1;
                    bd = dst = bd - 1;
                    dst->a = src->a;
                    dst->b = src->b;
                    dst->color = src->color;
                }
            }
            kk = n;
            pf = pos;
            while (kk != 0) {
                pf->a = val2->a;
                pf->b = val2->b;
                pf->color = val2->color;
                pf++;
                kk--;
            }
        } else {
            {
                M739SVEC *volatile v0 = v;

                vp = v0;
            }
            tmp.unk0 = 0;
            tmp.count = 0;
            tmp.data = 0;
            newCount = v->count + n;
            {
                M739SVEC *volatile ca = v;
                M739SVEC *volatile cb;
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
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            tp = &tmp;
            nb1 = __nw__FUl(cap * 12);
            if (nb1 == 0) {
                fprintf((void *)(&__files[2]), "Memory allocation failure");
                fn_800F6464();
            }
            nb2 = nb1;
            tmp.data = nb2;
            {
                M739SVEC *volatile tq = &tmp;

                tq->unk0 = cap;
            }
            p = tmp.data;
            {
                M739DBGLINE **volatile pd = &v->data;
                M739DBGLINE *volatile b0 = *pd;

                q = b0;
            }
            {
                M739DBGLINE **volatile pd = &v->data;
                M739DBGLINE *volatile e0 = *pd + v->count;

                oldEnd = e0;
            }
            while (q < pos) {
                {
                    M739DBGLINE *volatile t = p;

                    (c1 = t) != 0 ? (void)(*c1 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            while (n != 0) {
                {
                    M739DBGLINE *volatile t = p;

                    (c2 = t) != 0 ? (void)(*c2 = *val) : (void)0;
                }
                p++;
                n--;
                tmp.count++;
            }
            while (q < oldEnd) {
                {
                    M739DBGLINE *volatile t = p;

                    (c3 = t) != 0 ? (void)(*c3 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            if (&tmp != v) {
                swCap = tmp.unk0;
                tmp.unk0 = v->unk0;
                v->unk0 = swCap;
                swData = tmp.data;
                tmp.data = v->data;
                v->data = swData;
                swCount = tmp.count;
                tmp.count = v->count;
                v->count = swCount;
            }
            {
                db = tmp.data;
                de = db + tmp.count;

                while (de > db) {
                    dd = --de;

                    (void)dd; // MATCH HACK
                }
            }
            tmp.count = 0;
            if (tmp.data != 0) {
                dl = tmp.data;
                fn_1_1BACC(dl);
            }
        }
    }
}

/* vector<DebugTriangle>::insert(pos, n, value) (fn_1_4980's template). */
void fn_1_22804(M739SVEC *v, M739DBGTRI *pos, u32 n, M739DBGTRI *volatile val)
{
    M739SVEC tmp;
    volatile s32 after;
    M739DBGTRI *volatile pe;
    volatile u32 newCount;
    M739DBGTRI *volatile oldEnd;
    M739DBGTRI *volatile cA;
    M739DBGTRI *volatile cB;
    M739DBGTRI *volatile cC;
    volatile u32 kk;
    M739SVEC *volatile vp;
    M739SVEC *volatile tp;
    M739DBGTRI *volatile nb2;
    M739DBGTRI *volatile nb1;
    M739DBGTRI *volatile c1;
    M739DBGTRI *volatile c2;
    M739DBGTRI *volatile c3;
    M739DBGTRI *volatile bs;
    M739DBGTRI *volatile bd;
    M739DBGTRI *volatile de;
    M739DBGTRI *volatile db;
    M739DBGTRI *volatile dl;
    M739DBGTRI *volatile swData;
    volatile s32 swCount;
    M739DBGTRI *volatile dd;
    volatile s32 swCap;
    M739DBGTRI *val2;
    M739DBGTRI *q;
    M739DBGTRI *end;
    M739DBGTRI *p;
    M739DBGTRI *pf;
    u32 cap;
    M739DBGTRI *p1;
    M739DBGTRI *dst;
    M739DBGTRI *src;
    M739DBGTRI *q1;
    M739DBGTRI *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    {
        M739SVEC *volatile vt = v;
        volatile u32 m1 = 0x0FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        maxn = m3;
    }
    if (n > maxn || v->count > maxn - n) {
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M739SVEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                M739DBGTRI **volatile epd = &v->data;
                M739DBGTRI *volatile ev = *epd + v->count;

                end = ev;
            }
            after = end - pos;
            val2 = val;
            if (n > (u32)after) {
                p1 = end;
                while (n > (u32)after) {
                    {
                        M739DBGTRI *volatile t = p1;

                        (cA = t) != 0 ? (void)(*cA = *val) : (void)0;
                    }
                    p1++;
                    n--;
                    v->count++;
                }
                q1 = pos;
                while (q1 < end) {
                    {
                        M739DBGTRI *volatile t = p1;

                        (cB = t) != 0 ? (void)(*cB = *q1) : (void)0;
                    }
                    q1++;
                    p1++;
                    v->count++;
                }
            } else {
                q2 = end - n;
                pe = end;
                while (q2 < end) {
                    {
                        M739DBGTRI *volatile t = pe;

                        (cC = t) != 0 ? (void)(*cC = *q2) : (void)0;
                    }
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
                    bs = src = bs - 1;
                    bd = dst = bd - 1;
                    dst->a = src->a;
                    dst->b = src->b;
                    dst->c = src->c;
                    dst->color = src->color;
                }
            }
            kk = n;
            pf = pos;
            while (kk != 0) {
                pf->a = val2->a;
                pf->b = val2->b;
                pf->c = val2->c;
                pf->color = val2->color;
                pf++;
                kk--;
            }
        } else {
            {
                M739SVEC *volatile v0 = v;

                vp = v0;
            }
            tmp.unk0 = 0;
            tmp.count = 0;
            tmp.data = 0;
            newCount = v->count + n;
            {
                M739SVEC *volatile ca = v;
                M739SVEC *volatile cb;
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
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            tp = &tmp;
            nb1 = __nw__FUl(cap * 16);
            if (nb1 == 0) {
                fprintf((void *)(&__files[2]), "Memory allocation failure");
                fn_800F6464();
            }
            nb2 = nb1;
            tmp.data = nb2;
            {
                M739SVEC *volatile tq = &tmp;

                tq->unk0 = cap;
            }
            p = tmp.data;
            {
                M739DBGTRI **volatile pd = &v->data;
                M739DBGTRI *volatile b0 = *pd;

                q = b0;
            }
            {
                M739DBGTRI **volatile pd = &v->data;
                M739DBGTRI *volatile e0 = *pd + v->count;

                oldEnd = e0;
            }
            while (q < pos) {
                {
                    M739DBGTRI *volatile t = p;

                    (c1 = t) != 0 ? (void)(*c1 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            while (n != 0) {
                {
                    M739DBGTRI *volatile t = p;

                    (c2 = t) != 0 ? (void)(*c2 = *val) : (void)0;
                }
                p++;
                n--;
                tmp.count++;
            }
            while (q < oldEnd) {
                {
                    M739DBGTRI *volatile t = p;

                    (c3 = t) != 0 ? (void)(*c3 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            if (&tmp != v) {
                swCap = tmp.unk0;
                tmp.unk0 = v->unk0;
                v->unk0 = swCap;
                swData = tmp.data;
                tmp.data = v->data;
                v->data = swData;
                swCount = tmp.count;
                tmp.count = v->count;
                v->count = swCount;
            }
            {
                db = tmp.data;
                de = db + tmp.count;

                while (de > db) {
                    dd = --de;

                    (void)dd; // MATCH HACK
                }
            }
            tmp.count = 0;
            if (tmp.data != 0) {
                dl = tmp.data;
                fn_1_1BACC(dl);
            }
        }
    }
}

/* vector<DebugSphere>::insert(pos, n, value) (fn_1_4980's template). */
void fn_1_22E28(M739SVEC *v, M739DBGSPHERE *pos, u32 n, M739DBGSPHERE *volatile val)
{
    M739SVEC tmp;
    volatile s32 after;
    M739DBGSPHERE *volatile pe;
    volatile u32 newCount;
    M739DBGSPHERE *volatile oldEnd;
    M739DBGSPHERE *volatile cA;
    M739DBGSPHERE *volatile cB;
    M739DBGSPHERE *volatile cC;
    volatile u32 kk;
    M739SVEC *volatile vp;
    M739SVEC *volatile tp;
    M739DBGSPHERE *volatile nb2;
    M739DBGSPHERE *volatile nb1;
    M739DBGSPHERE *volatile c1;
    M739DBGSPHERE *volatile c2;
    M739DBGSPHERE *volatile c3;
    M739DBGSPHERE *volatile bs;
    M739DBGSPHERE *volatile bd;
    M739DBGSPHERE *volatile de;
    M739DBGSPHERE *volatile db;
    M739DBGSPHERE *volatile dl;
    M739DBGSPHERE *volatile swData;
    volatile s32 swCount;
    M739DBGSPHERE *volatile dd;
    volatile s32 swCap;
    M739DBGSPHERE *val2;
    M739DBGSPHERE *q;
    M739DBGSPHERE *end;
    M739DBGSPHERE *p;
    M739DBGSPHERE *pf;
    u32 cap;
    M739DBGSPHERE *p1;
    M739DBGSPHERE *dst;
    M739DBGSPHERE *src;
    M739DBGSPHERE *q1;
    M739DBGSPHERE *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    {
        M739SVEC *volatile vt = v;
        volatile u32 m1 = 0x15555555;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        maxn = m3;
    }
    if (n > maxn || v->count > maxn - n) {
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M739SVEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                M739DBGSPHERE **volatile epd = &v->data;
                M739DBGSPHERE *volatile ev = *epd + v->count;

                end = ev;
            }
            after = end - pos;
            val2 = val;
            if (n > (u32)after) {
                p1 = end;
                while (n > (u32)after) {
                    {
                        M739DBGSPHERE *volatile t = p1;

                        (cA = t) != 0 ? (void)(*cA = *val) : (void)0;
                    }
                    p1++;
                    n--;
                    v->count++;
                }
                q1 = pos;
                while (q1 < end) {
                    {
                        M739DBGSPHERE *volatile t = p1;

                        (cB = t) != 0 ? (void)(*cB = *q1) : (void)0;
                    }
                    q1++;
                    p1++;
                    v->count++;
                }
            } else {
                q2 = end - n;
                pe = end;
                while (q2 < end) {
                    {
                        M739DBGSPHERE *volatile t = pe;

                        (cC = t) != 0 ? (void)(*cC = *q2) : (void)0;
                    }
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
                    bs = src = bs - 1;
                    bd = dst = bd - 1;
                    dst->center = src->center;
                    dst->color = src->color;
                    dst->radius = src->radius;
                }
            }
            kk = n;
            pf = pos;
            while (kk != 0) {
                pf->center = val2->center;
                pf->color = val2->color;
                pf->radius = val2->radius;
                pf++;
                kk--;
            }
        } else {
            {
                M739SVEC *volatile v0 = v;

                vp = v0;
            }
            tmp.unk0 = 0;
            tmp.count = 0;
            tmp.data = 0;
            newCount = v->count + n;
            {
                M739SVEC *volatile ca = v;
                M739SVEC *volatile cb;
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
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            tp = &tmp;
            nb1 = __nw__FUl(cap * 12);
            if (nb1 == 0) {
                fprintf((void *)(&__files[2]), "Memory allocation failure");
                fn_800F6464();
            }
            nb2 = nb1;
            tmp.data = nb2;
            {
                M739SVEC *volatile tq = &tmp;

                tq->unk0 = cap;
            }
            p = tmp.data;
            {
                M739DBGSPHERE **volatile pd = &v->data;
                M739DBGSPHERE *volatile b0 = *pd;

                q = b0;
            }
            {
                M739DBGSPHERE **volatile pd = &v->data;
                M739DBGSPHERE *volatile e0 = *pd + v->count;

                oldEnd = e0;
            }
            while (q < pos) {
                {
                    M739DBGSPHERE *volatile t = p;

                    (c1 = t) != 0 ? (void)(*c1 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            while (n != 0) {
                {
                    M739DBGSPHERE *volatile t = p;

                    (c2 = t) != 0 ? (void)(*c2 = *val) : (void)0;
                }
                p++;
                n--;
                tmp.count++;
            }
            while (q < oldEnd) {
                {
                    M739DBGSPHERE *volatile t = p;

                    (c3 = t) != 0 ? (void)(*c3 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            if (&tmp != v) {
                swCap = tmp.unk0;
                tmp.unk0 = v->unk0;
                v->unk0 = swCap;
                swData = tmp.data;
                tmp.data = v->data;
                v->data = swData;
                swCount = tmp.count;
                tmp.count = v->count;
                v->count = swCount;
            }
            {
                db = tmp.data;
                de = db + tmp.count;

                while (de > db) {
                    dd = --de;

                    (void)dd; // MATCH HACK
                }
            }
            tmp.count = 0;
            if (tmp.data != 0) {
                dl = tmp.data;
                fn_1_1BACC(dl);
            }
        }
    }
}

/* vector<DebugCylinder>::insert(pos, n, value) (fn_1_4980's template). */
void fn_1_2341C(M739SVEC *v, M739DBGCYL *pos, u32 n, M739DBGCYL *volatile val)
{
    M739SVEC tmp;
    volatile s32 after;
    M739DBGCYL *volatile pe;
    volatile u32 newCount;
    M739DBGCYL *volatile oldEnd;
    M739DBGCYL *volatile cA;
    M739DBGCYL *volatile cB;
    M739DBGCYL *volatile cC;
    volatile u32 kk;
    M739SVEC *volatile vp;
    M739SVEC *volatile tp;
    M739DBGCYL *volatile nb2;
    M739DBGCYL *volatile nb1;
    M739DBGCYL *volatile c1;
    M739DBGCYL *volatile c2;
    M739DBGCYL *volatile c3;
    M739DBGCYL *volatile bs;
    M739DBGCYL *volatile bd;
    M739DBGCYL *volatile de;
    M739DBGCYL *volatile db;
    M739DBGCYL *volatile dl;
    M739DBGCYL *volatile swData;
    volatile s32 swCount;
    M739DBGCYL *volatile dd;
    volatile s32 swCap;
    M739DBGCYL *val2;
    M739DBGCYL *q;
    M739DBGCYL *end;
    M739DBGCYL *p;
    M739DBGCYL *pf;
    u32 cap;
    M739DBGCYL *p1;
    M739DBGCYL *dst;
    M739DBGCYL *src;
    M739DBGCYL *q1;
    M739DBGCYL *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    {
        M739SVEC *volatile vt = v;
        volatile u32 m1 = 0x0FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        maxn = m3;
    }
    if (n > maxn || v->count > maxn - n) {
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M739SVEC *volatile cv = v;
        volatile u32 vcap = cv->unk0;

        if (v->count + n <= vcap) {
            {
                M739DBGCYL **volatile epd = &v->data;
                M739DBGCYL *volatile ev = *epd + v->count;

                end = ev;
            }
            after = end - pos;
            val2 = val;
            if (n > (u32)after) {
                p1 = end;
                while (n > (u32)after) {
                    {
                        M739DBGCYL *volatile t = p1;

                        (cA = t) != 0 ? (void)(*cA = *val) : (void)0;
                    }
                    p1++;
                    n--;
                    v->count++;
                }
                q1 = pos;
                while (q1 < end) {
                    {
                        M739DBGCYL *volatile t = p1;

                        (cB = t) != 0 ? (void)(*cB = *q1) : (void)0;
                    }
                    q1++;
                    p1++;
                    v->count++;
                }
            } else {
                q2 = end - n;
                pe = end;
                while (q2 < end) {
                    {
                        M739DBGCYL *volatile t = pe;

                        (cC = t) != 0 ? (void)(*cC = *q2) : (void)0;
                    }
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
                    bs = src = bs - 1;
                    bd = dst = bd - 1;
                    dst->a = src->a;
                    dst->b = src->b;
                    dst->color = src->color;
                    dst->radius = src->radius;
                }
            }
            kk = n;
            pf = pos;
            while (kk != 0) {
                pf->a = val2->a;
                pf->b = val2->b;
                pf->color = val2->color;
                pf->radius = val2->radius;
                pf++;
                kk--;
            }
        } else {
            {
                M739SVEC *volatile v0 = v;

                vp = v0;
            }
            tmp.unk0 = 0;
            tmp.count = 0;
            tmp.data = 0;
            newCount = v->count + n;
            {
                M739SVEC *volatile ca = v;
                M739SVEC *volatile cb;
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
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            tp = &tmp;
            nb1 = __nw__FUl(cap * 16);
            if (nb1 == 0) {
                fprintf((void *)(&__files[2]), "Memory allocation failure");
                fn_800F6464();
            }
            nb2 = nb1;
            tmp.data = nb2;
            {
                M739SVEC *volatile tq = &tmp;

                tq->unk0 = cap;
            }
            p = tmp.data;
            {
                M739DBGCYL **volatile pd = &v->data;
                M739DBGCYL *volatile b0 = *pd;

                q = b0;
            }
            {
                M739DBGCYL **volatile pd = &v->data;
                M739DBGCYL *volatile e0 = *pd + v->count;

                oldEnd = e0;
            }
            while (q < pos) {
                {
                    M739DBGCYL *volatile t = p;

                    (c1 = t) != 0 ? (void)(*c1 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            while (n != 0) {
                {
                    M739DBGCYL *volatile t = p;

                    (c2 = t) != 0 ? (void)(*c2 = *val) : (void)0;
                }
                p++;
                n--;
                tmp.count++;
            }
            while (q < oldEnd) {
                {
                    M739DBGCYL *volatile t = p;

                    (c3 = t) != 0 ? (void)(*c3 = *q) : (void)0;
                }
                q++;
                p++;
                tmp.count++;
            }
            if (&tmp != v) {
                swCap = tmp.unk0;
                tmp.unk0 = v->unk0;
                v->unk0 = swCap;
                swData = tmp.data;
                tmp.data = v->data;
                v->data = swData;
                swCount = tmp.count;
                tmp.count = v->count;
                v->count = swCount;
            }
            {
                db = tmp.data;
                de = db + tmp.count;

                while (de > db) {
                    dd = --de;

                    (void)dd; // MATCH HACK
                }
            }
            tmp.count = 0;
            if (tmp.data != 0) {
                dl = tmp.data;
                fn_1_1BACC(dl);
            }
        }
    }
}

/* vector<GXColor>::clear: the trivial destroy loop over [begin, end). */
#pragma cplusplus on
typedef u32 M739COLOR32;
static inline void M739ColorDestroy(M739COLOR32 *p)
{
    p->~M739COLOR32();
}
static inline u32 *&M739ColorData(M739SVEC *v)
{
    return (u32 *&)v->data;
}
extern "C" void fn_1_23A40(M739SVEC *v)
{
    u32 *it;
    u32 *begin;

    begin = M739ColorData(v);
    it = begin + v->count;
    while (it > begin) {
        M739ColorDestroy(--it);
    }
    v->count = 0;
}
#pragma cplusplus reset

/* vector<GXColor> destructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23A9C {
extern "C" __vector<__words<1> > *fn_1_23A9C(__vector<__words<1> > *self, s16 flags)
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

/* vector<Vec>::clear (Vec has no destructor). */

#pragma cplusplus on
namespace std {
namespace __fn_1_23B40 {
extern "C" void fn_1_23B40(__vector<__vec3> *self)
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
namespace __fn_1_23B9C {
extern "C" __vector<__vec3> *fn_1_23B9C(__vector<__vec3> *self, s16 flags)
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

/* vector<M739QENT>::clear: destruct back to front, count = 0. */

#pragma cplusplus on
namespace std {
namespace __fn_1_23C40 {
extern "C" void fn_1_23C40(__vector<__words<4> > *self)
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

/* vector<DebugTriangle> destructor. */
static M739SPHERE *M702_SphereDtor(M739SPHERE *x)
{
    return x;
}
#pragma cplusplus on
namespace std {
namespace __fn_1_23C9C {
extern "C" __vector<__words<4> > *fn_1_23C9C(__vector<__words<4> > *self, s16 flags)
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

/* vector<Vec>::clear (Vec has no destructor). */

#pragma cplusplus on
namespace std {
namespace __fn_1_23D40 {
extern "C" void fn_1_23D40(__vector<__vec3> *self)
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
namespace __fn_1_23D9C {
extern "C" __vector<__vec3> *fn_1_23D9C(__vector<__vec3> *self, s16 flags)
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

/* vector<M739QENT>::clear: destruct back to front, count = 0. */

#pragma cplusplus on
namespace std {
namespace __fn_1_23E40 {
extern "C" void fn_1_23E40(__vector<__words<4> > *self)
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

/* vector<DebugCylinder> destructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23E9C {
extern "C" __vector<__words<4> > *fn_1_23E9C(__vector<__words<4> > *self, s16 flags)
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

/* Empty virtual slots. */

void fn_1_23F40(void) { }

/* Empty virtual slots. */

void fn_1_23F44(void) { }

/*12E10*/
/* Look holder ctor: flags 0/0/1 and the default look. */

void *fn_1_23F48(void *p)
{
#define P ((M739LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_1C474(p);
    return p;
#undef P
}

/* Empty virtual slots. */

void fn_1_23FAC(M739CAMB *cam, s32 a, s32 b) { }

/*12E78*/
/* Look copy. */

void fn_1_23FB0(M739CAM *dst, M739CAM *src)
{
    M739CAM *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/*12ED8*/
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */

#pragma dont_inline on
M737EVHUB * fn_1_24010(M737EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M737VEC vec;
    M737EVHUB *self = p;
    M737VEC *v1;
    M737VEC *v2;

    fn_1_2612C(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_29084((void *)((M737PQ *)&p->queue), (u8 *)&t2, (M739VECV *)((M737PQ *)&vec));
    (M737VEC *)fn_1_28600((struct M739VecV_s *)(&vec), 0);
    lbl_1_bss_2A8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_8A0;
    return p;
}
#pragma dont_inline off

void *fn_1_240C8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_28600(p, 0);
            }
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_24130(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_28600(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_24190(void *p, s16 del)
{
    if (p != 0) {
        fn_1_28600(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

SPRCACHE *fn_1_241E8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_257F8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/*13134*/
/* World/event class dtor. */

u8 *fn_1_2426C(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_2A8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_28600((M739VECV *)(p + 0x10), 0);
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

                    fn_1_257F8((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/*13200*/
/* Add functor f to the set for key, creating the set first when the key is new. */

#pragma cplusplus on
namespace std {
namespace __fn_1_24338 {
extern "C" void fn_1_2616C(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_2680C(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_26708(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_265CC(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_2680C(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_26708(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_2616C(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_265CC(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_28268(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_25634(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_25FD8(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_25634(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_25FD8(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_24338(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_28268(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/*133AC*/
/* map<s32, set>::value_type dtor (two identical copies). */

EVPAIR *fn_1_244E4(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_2616C(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/*133AC*/
/* map<s32, set>::value_type dtor (two identical copies). */

#pragma dont_inline on
EVPAIR * fn_1_24578(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_2616C(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}
#pragma dont_inline off

/*134D4*/
/* Remove a listener functor from every key's set. */

#pragma dont_inline on
void fn_1_2460C(EVMAP *m, M739FUNCTOR *f)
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
        fn_1_25598(s, &f);
        fn_1_25740(&it);
    }
}
#pragma dont_inline off

/*13564*/
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */

void *fn_1_2469C(void *self)
{
    M739EVHUB *hub;

    lbl_1_bss_C = self;
    hub = __nw__FUl(sizeof(M739EVHUB));
    if (hub != 0) {
        M739EVHUB *h = hub;
        M739VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M739EVHUB *h3;
        M739EVHUB *h2;
        M739VEC *v;
        M739VEC *v2;

        h2 = h;
        fn_1_2612C((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_29084((void *)((M739VEC *)&h->queue), &t2, (M739VECV *)(&vec));
        fn_1_28600((struct M739VecV_s *)(&vec), 0);
        lbl_1_bss_2A8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_8A0;
        h3 = h;
        hub = h3;
    }
    return self;
}

/*13638*/
/* Hub holder dtor. */

void *fn_1_24770(void *self, s16 del)
{
    if (self != 0) {
        M739EVHUB *tmp = lbl_1_bss_2A8;
        M739EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_2A8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_28600(&hub->queue, 0);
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

                        fn_1_257F8((EVMAP *)hub, *q1);
                    }
                }
            }
            fn_1_1BACC(hub);
        }
        if (self != 0) {
            lbl_1_bss_C = NULL;
        }
        if (del > 0) {
            fn_1_1BACC(self);
        }
    }
    return self;
}

/*1373C*/
/* Per-frame: advance the hub clock and fire every queued event that is due. */
#pragma dont_inline on
void fn_1_24874(void)
{
    M739EVHUB *tmp = lbl_1_bss_2A8;
    M739EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M739VECV *q;

        t = fn_1_459C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M739QENT *e1 = (M739QENT *)*dp;
            M739QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_24944(hub, (M739EVMSG *)e);
            fn_1_28F6C(q);
        }
    }
}
#pragma dont_inline off

/*1380C*/

#pragma cplusplus on
namespace std {
namespace __fn_1_24944 {
extern "C" void fn_1_25740(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_24B0C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1430[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_25740(cursor.position);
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
extern "C" __iterator fn_1_25634(__channel_map *self, const s32 &key);
extern "C" void fn_1_24944(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_25634(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_24B0C), packet));
            return;
        }
    }
    printf(lbl_1_data_1430, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/*139D4*/
/* Calls the functor's vfunc 3. */

#pragma cplusplus on
class M739FunctorV {
public:
    virtual ~M739FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_24B0C(M739FUNCTOR *f, void *arg)
{
    ((M739FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

/*13A14*/
/* Post an event: delayed when delay > 0, else fired immediately. */

#pragma cplusplus on
namespace std {
namespace __fn_1_24B4C {
extern "C" void fn_1_25740(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_24B0C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1430[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_28FF0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_2A8;
extern "C" const f32 lbl_1_rodata_8A0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_25740(cursor.position);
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
extern "C" __iterator fn_1_25634(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_25634(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_24B0C), packet));
            return;
        }
    }
    printf(lbl_1_data_1430, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_2A8; }
extern "C" void fn_1_24B4C(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_8A0) {
            fn_1_28FF0(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
void fn_1_24DC8(void **p)
{
    *p = &lbl_1_data_1478;
    *p = &lbl_1_data_1468;
}
#pragma dont_inline reset


/*13CAC*/
/* Listener base dtor: unregister from every key. */

#pragma dont_inline on
void *fn_1_24DE4(void *p, s16 del)
{
#define self ((M739FUNCTOR *)p)
    M739EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M739EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_1468;
        tmp = lbl_1_bss_2A8;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M739FUNCTOR *fp;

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
                fn_1_25598(s, &fp);
                fn_1_25740(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_1478;
        }
        if (del > 0) {
            fn_1_1BACC(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline off

#pragma dont_inline on
/* Register functor f for event key on the hub. */

void fn_1_24ED0(void *f, s32 key)
{
    M739EVHUB *hub;
    M739EVHUB *tmp = lbl_1_bss_2A8;

    hub = tmp;
    fn_1_24338(&hub->map, key, f);
}

#pragma dont_inline off
/*13DEC*/

#pragma cplusplus on
namespace std {
namespace __fn_1_24F24 {
extern "C" void fn_1_25740(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_24B0C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1430[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_28FF0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_2A8;
extern "C" const f32 lbl_1_rodata_8A0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_25740(cursor.position);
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
extern "C" __iterator fn_1_25634(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_25634(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_24B0C), packet));
            return;
        }
    }
    printf(lbl_1_data_1430, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_2A8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_8A0) {
            fn_1_28FF0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_24F24(s32 channel, u32 value, void *context, f32 delay)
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
namespace __fn_1_251E8 {
extern "C" void fn_1_25740(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_24B0C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1430[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_28FF0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_2A8;
extern "C" const f32 lbl_1_rodata_8A0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_25740(cursor.position);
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
extern "C" __iterator fn_1_25634(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_25634(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_24B0C), packet));
            return;
        }
    }
    printf(lbl_1_data_1430, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_2A8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_8A0) {
            fn_1_28FF0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_251E8(s32 channel, u32 value, f32 delay)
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

SPRCACHE *fn_1_254A0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_257F8(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_2551C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2616C(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/*14460*/
/* Remove a functor from a listener set; true if it was there. */

u8 fn_1_25598(FNSET *s, M739FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_2684C(&tmp, s, key);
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

        fn_1_2734C(s, px);
    }
    return 1;
}

/* Event map find: *out = the node holding key, or end() (= &m->root). */

#pragma cplusplus on
namespace std {
namespace __fn_1_25634 {
extern "C" __iterator fn_1_25634(__int_map *self, const s32 &key)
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

void fn_1_25740(void *itp)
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

#define s (&n->pair.set)
void fn_1_257F8(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_28400(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    fn_1_1BACC(n);
}
#undef s

void *fn_1_25FC0(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline off
void *fn_1_25FC8(void *p) { return p; }

#pragma dont_inline on
void *fn_1_25FCC(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline off
void *fn_1_25FD4(void *p) { return p; }

#pragma cplusplus on
namespace std {
namespace __fn_1_25FD8 {
extern "C" const bool lbl_1_data_148A;
extern "C" const bool lbl_1_data_148B;
extern "C" __int_map::node *fn_1_26934(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_25FD8(__int_map *self, const __int_pair &value)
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
        p = fn_1_26934(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_148A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_148B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_2612C(void *pv, u8 *a, u8 *b)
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

void fn_1_2616C(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      fn_1_25FC8(s);      fn_1_25FC0((void *)((FNSET *)s));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      fn_1_25FC8(s);      fn_1_25FC0((void *)((FNSET *)s));      fn_1_1BACC(b);      }      fn_1_283FC(s);      fn_1_283F8(&s->root);      fn_1_1BACC(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      fn_1_25FC8(s);      fn_1_25FC0((void *)((FNSET *)s));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2616C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_2616C(s, (c)->right);      }      fn_1_28434(fn_1_25FC8(s), &(c)->key);      fn_1_2840C(fn_1_25FC0((void *)((FNSET *)s)), (c), 1);      }      fn_1_25FC8(s);      fn_1_25FC0((void *)((FNSET *)s));      fn_1_1BACC(b);      }      fn_1_283FC(s);      fn_1_283F8(&s->root);      fn_1_1BACC(a);
    }
    (void)n;
    fn_1_1BACC(n);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_265CC {
extern "C" const bool lbl_1_data_1488;
extern "C" const bool lbl_1_data_1489;
extern "C" __ptr_set::node *fn_1_26A74(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_265CC(__ptr_set *self, const u32 &value)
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
        p = fn_1_26A74(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1488);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1489);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_26708 {
extern "C" __ptr_set::node *fn_1_26BC0(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_26708(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_26BC0(self, other.root());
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

void fn_1_2680C(FNSET *s, u8 *a, u8 *b)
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
namespace __fn_1_2684C {
extern "C" __iterator fn_1_2684C(__ptr_set *self, const u32 &key)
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
namespace __fn_1_26934 {
extern "C" char lbl_1_data_14A1[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_14BB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_2848C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_14A1> __map_lbl_1_data_14A1;
extern "C" __map_lbl_1_data_14A1::node *fn_1_26934(__map_lbl_1_data_14A1 *self, __map_lbl_1_data_14A1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_14BB);
    }
    __map_lbl_1_data_14A1::node *added = self->node_alloc().allocate(1);
    fn_1_2848C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_C168(added, self->root());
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
namespace __fn_1_26A74 {
extern "C" char lbl_1_data_14A1[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_14BB[];
typedef __tree<u32, less<u32>, lbl_1_data_14A1> __set_lbl_1_data_14A1;
extern "C" __set_lbl_1_data_14A1::node *fn_1_26A74(__set_lbl_1_data_14A1 *self, __set_lbl_1_data_14A1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_14BB);
    }
    __set_lbl_1_data_14A1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_C168(added, self->root());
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

FNNODE *fn_1_26BC0(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M739FUNCTOR **volatile vb0;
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
    M739FUNCTOR **volatile v80;
    M739FUNCTOR **volatile v7c;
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
    M739FUNCTOR **volatile v50;
    M739FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M739FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M739FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M739FUNCTOR **volatile v10;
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
    vbc = __nw__FUl(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_14A1);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = __nw__FUl(0x10);
        if (v9c == 0) {
            fn_1_29630(lbl_1_data_14A1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_2859C(fn_1_25FC0(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_26BC0(dst, ls1->left);
                fn_1_27338(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_26BC0(dst, ls1->right);
                fn_1_27338(&c3a->right->parent, (u32)c3a);
            }
            fn_1_28568(fn_1_25FC8(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_272DC(c3a, fn_1_27308(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_2859C(fn_1_25FC0(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_26BC0(dst, ls2->left);
                fn_1_27338(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_26BC0(dst, ls2->right);
                fn_1_27338(&c3b->right->parent, (u32)c3b);
            }
            fn_1_28568(fn_1_25FC8(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_272DC(c3b, fn_1_27308(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_25FC8(dst);
        if ((v80 = fn_1_29628(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M739FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_27308(s2a);
        v2c = v78 = p2a;
        fn_1_272B0(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = __nw__FUl(0x10);
        if (v6c == 0) {
            fn_1_29630(lbl_1_data_14A1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_2859C(fn_1_25FC0(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_26BC0(dst, ls3->left);
                fn_1_27338(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_26BC0(dst, ls3->right);
                fn_1_27338(&c3c->right->parent, (u32)c3c);
            }
            fn_1_28568(fn_1_25FC8(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_272DC(c3c, fn_1_27308(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_2859C(fn_1_25FC0(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_26BC0(dst, ls4->left);
                fn_1_27338(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_26BC0(dst, ls4->right);
                fn_1_27338(&c3d->right->parent, (u32)c3d);
            }
            fn_1_28568(fn_1_25FC8(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_272DC(c3d, fn_1_27308(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_25FC8(dst);
        if ((v50 = fn_1_29628(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M739FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_27308(s2b);
        v14 = v48 = p2b;
        fn_1_272B0(&v48->parent, v0a != 0);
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
void fn_1_272B0(u32 *p, u8 on)
{
    if (on) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_272DC(u32 *p, u8 on)
{
    if (on) {
        p[2] |= 1;
    } else {
        p[2] &= ~1;
    }
}

#pragma dont_inline on
u8 fn_1_27308(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline off

void fn_1_27338(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2734C {
extern "C" void fn_1_27488(__node_base *removed, __node_base *root);
extern "C" void fn_1_2734C(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_27488(victim, self->root());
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
namespace __fn_1_27488 {
extern "C" void fn_1_27488(__node_base *removed, __node_base *root)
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

EVPAIR *fn_1_28268(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_26708(dst, set);
    return self;
}

#pragma dont_inline off
void *fn_1_282C0(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_2616C(S, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(S);
        }
    }
    return S;
#undef S
}

/* Singleton destructors: clear the global pointer. */

void *fn_1_28344(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_C = 0;
        if (del > 0) {
            fn_1_1BACC(((void *)p));
        }
    }
    return ((void *)p);
}

/* Destructors that reset the vtable or destroy one member. */

M739OBJ *fn_1_283A0(M739OBJ *p, s16 del)
{
    if (p != 0) {
        p->vt = &lbl_1_data_1478;
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void fn_1_283F8(void *p) { }

void fn_1_283FC(void *p) { }

void *fn_1_28400(void *p) { return p; }

void fn_1_28404(void *p) { }

void fn_1_28408(void *p) { }

void fn_1_2840C(void *alloc, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void fn_1_28434(void *alloc, void *p) { }

void fn_1_28438(void *alloc, void *p, s32 n)
{
    fn_1_1BACC(p);
}

#pragma dont_inline on
void fn_1_28460(void *unused, void *p)
{
    fn_1_244E4(p, -1);
}
#pragma dont_inline off

void fn_1_2848C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_284E0(p, srcv);
    }
}

EVPAIR *fn_1_284E0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_2852C(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_2852C(FNSET *dst, FNSET *src)
{
    fn_1_26708(dst, src);
    return dst;
}

void fn_1_28568(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_2859C(void *alloc, u32 n, void *hint)
{
    void *p = __nw__FUl(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_14A1);
        fn_800F6464();
    }
    return p;
}

/* vector<M739QENT> dtor shape: clear, free the buffer, free the object. */

M739VECV *fn_1_28600(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2868C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

/* vector<M739QENT>::clear: destruct back to front, count = 0. */

#pragma cplusplus on
namespace std {
namespace __fn_1_2868C {
extern "C" void fn_1_2868C(__vector<__words<4> > *self)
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
/* vector<M739QENT> range construction: allocate and copy [first, last). */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_286E8 {
extern "C" char lbl_1_data_148C[];
extern "C" char lbl_1_data_14A1[];
extern "C" void fn_1_286E8(__vector<EventEntry, lbl_1_data_14A1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_148C);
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

/* vector<M739QENT>::insert(pos, n, value) from the MSL headers. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_28868 {
extern "C" char lbl_1_data_14A1[];
extern "C" char lbl_1_data_14D6[];
extern "C" void fn_1_28868(__vector<EventEntry, lbl_1_data_14A1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_14D6);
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
            __vector<EventEntry, lbl_1_data_14A1> temporary(self->allocator_ref());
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
namespace __fn_1_28F6C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_29290(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_28F6C(__queue *self)
{
    fn_1_29290(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* push: append at the end, then push_heap. */

void fn_1_28FF0(M737VEC *q, M737QENT *ent)
{
    u8 c;
    M737QENT *end;
    u8 *pc;
    M737QENT *end2;
    M737QENT *first;
    M737QENT **pd1;
    M737QENT **pd2;
    M737QENT **pd3;

    pd1 = (M737QENT **)&q->data;
    end = *pd1 + q->count;
    fn_1_28868((M739VECV *)((M737PQ *)q), (M739QENT *)((M737QENT *)end), 1, (M739QENT *)((M737QENT *)ent));
    c = ((M737PQ *)q)->cmp;
    pc = &c;
    pd2 = (M737QENT **)&q->data;
    end2 = *pd2 + q->count;
    pd3 = (M737QENT **)&q->data;
    first = *pd3;
    fn_1_29168((M739QENT *)first, (M739QENT *)end2, pc);
}

/* priority_queue ctor from a vector: copy the elements, then make_heap. */

void * fn_1_29084(M784PQ *v, u8 *volatile cmp, M784PQ *src)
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
    fn_1_286E8((M739VECV *)self2, (M739QENT *)first, (M739QENT *)last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_293B4((M739QENT *)mfirst, (M739QENT *)mlast, pc2);
    return v;
}

#pragma dont_inline off
/* push_heap. */

#pragma cplusplus on
namespace std {
namespace __fn_1_29168 {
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
extern "C" void fn_1_29168(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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

void fn_1_29290(M739QENT *first, M739QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M739QENT t2;
    M739QENT t1;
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
            fn_1_2953C(first, n, 0, &t2, pc);
        }
    }
}

/* make_heap. */

static inline void M739HeapAdjust(M739QENT *first, s32 len, s32 hole, M739QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_2953C(first, len, hole, val, pc);
}

void fn_1_293B4(M739QENT *first, M739QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M739QENT *pp;
    M739QENT *cr;
    M739QENT *cl;
    s32 ci;
    s32 child;
    M739QENT *cp;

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
                M739QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M739HeapAdjust(first, n, child, &tmp, *cmp);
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

static u8 QEntGt_783(M739QENT *a, M739QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* adjust_heap (sift down), the comparator is unused. */

#pragma cplusplus on
namespace std {
namespace __fn_1_2953C {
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
extern "C" void fn_1_2953C(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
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

void *fn_1_29628(s32 size, void *b)
{
    return b;
}

/* Print the message and abort (allocation failure). */

void fn_1_29630(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

#pragma dont_inline on
/* Scene object base ctor: list node, vtbl, key, then register in the registry (bss_28). */

void *fn_1_2966C(void *p, s32 key)
{
#define o ((M739SOBJ *)p)
    M739NODE *self;
    M739SREG *reg;
    M739SREG *reg2;

    self = (M739NODE *)o;
    fn_1_2C80C(self);
    o->vtbl = &lbl_1_data_14F8;
    o->key = key;
    reg = lbl_1_bss_1D8;
    reg2 = reg;
    fn_1_29AF0(reg2, o);
    return p;
#undef o
}

#pragma dont_inline off
void *fn_1_296F0(void *p, s16 del)
{
    if (p != 0) {
        fn_1_2C818(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* Scene object base dtor. */

void *fn_1_29748(void *p, s16 del)
{
#define o ((M739SOBJ *)p)
    if (o != 0) {
        o->vtbl = &lbl_1_data_14F8;
        if (o != 0) {
            fn_1_2C818(o, 0);
        }
        if (del > 0) {
            fn_1_1BACC(o);
        }
    }
    return p;
#undef o
}

/* Registry ctor (bss_28 = this): three empty maps. */

void *fn_1_297B4(void *p)
{
#define reg ((M739SREG *)p)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M739SREG *self;
    RMAP *m2;
    RMAP *m3;

    lbl_1_bss_1D8 = reg;
    self = reg;
    fn_1_2AFA8(&self->objs, &c1[0], &c1[1]);
    m2 = &reg->pre;
    fn_1_2B5A8(m2, &c2[0], &c2[1]);
    m3 = &reg->post;
    fn_1_2B5A8(m3, &c3[0], &c3[1]);
    return p;
#undef reg
}

#pragma dont_inline off
SPRCACHE *fn_1_29840(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2AFE8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/* Registry dtor: delete every object of every key list, then the three maps. */

#pragma cplusplus on
namespace std {
namespace __fn_1_298C4 {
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
extern "C" GameObjectManager *lbl_1_bss_1D8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_1D8;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_25740(const __node_base *&position);
extern "C" void fn_1_2C818(Node *self, s16 mode);
extern "C" void fn_1_2AFE8(__hook_map *self, void *node);
extern "C" void fn_1_2A9E8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_298C4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_25740(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_2C818(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_2AFE8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_2AFE8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_2A9E8(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_1D8 = 0;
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

void fn_1_29AF0(M739SREG *reg, M739SOBJ *obj)
{
    LNODE *nl;
    RINS *pr;
    LNODE *s;
    RPAIR *pp;
    LNODE *list;
    s32 k2t;
    LNODE *s2;
    REGNODE *e1;
    s32 kt;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *tmp;
    s32 k;
    REGNODE *volatile end;

    kt = obj->key;
    k = kt;
    (SPRNODE *)fn_1_2A564((RNODE * *)((SPRNODE **)&tmp), (RMAP *)&reg->objs, (s32 *)&k);
    it = tmp;
    e0 = (REGNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        s32 volatile k2;
        LNODE *volatile nl2;
        RINS res;
        RPAIR pair;

        nl = __nw__FUl(8);
        if (nl != 0) {
            s = nl;
            fn_1_2C80C((M739NODE *)s);
            s2 = s;
            nl = s2;
        }
        nl2 = nl;
        k2t = obj->key;
        k2 = k2t;
        pair.key = k2;
        pair.val = nl2;
        (RINS *)fn_1_2AE54((RINS *)&res, (RMAP *)((REGMAP *)&reg->objs), (RPAIR *)&pair);
        pr = &res;
        it = pr->it;
    }
    pp = &it->pair;
    list = pp->val;
    (void)obj; // MATCH HACK
    fn_1_2C8D0((M739NODE *)((LNODE *)obj), (M739NODE *)list);
}

/* Calls the object's virtual slot 3. */

#pragma cplusplus on
class M739ObjV {
public:
    void *link[2];
    virtual ~M739ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_29BD8(void *obj)
{
    ((M739ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

/* Event handler: run the pre callback of msg->key, the object list's slot 3, then the post callback. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_29C0C {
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
extern "C" __iterator fn_1_2A8DC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_2A670(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_2A8DC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_2A670(this, key).second; }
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
extern "C" s32 fn_1_2A1C4(s32 category);
extern "C" void fn_1_29BD8(GameObject *object);
extern "C" void fn_1_2BA50(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_29C0C(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_2A1C4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_2BA50(entry.second, fn_1_29BD8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Per frame: call (reg->*lbl_1_data_1508.mfn)(&node->pair) for every key of the object map. */

#pragma cplusplus on
typedef void (M739PtmfObj::*M739PMFARG)(RPAIR *);
void fn_1_29D78(void)
{
    M739BOUND b3;
    M739BOUND b2;
    M739BOUND b;
    M739PTMF m3;
    M739PTMF m1;
    M739PTMF m2;
    RNODE *volatile it;
    RNODE *volatile it0;
    RNODE *volatile end;
    RNODE *volatile end0;
    M739SREG *volatile t1;
    M739SREG *volatile t2;
    M739PTMF *volatile pm3;
    M739BOUND *volatile pb0;
    M739BOUND *volatile pb1;
    RNODE *volatile e0;
    RNODE *volatile *volatile pe1;
    RNODE *volatile *volatile pi1;
    RPAIR *volatile pp0;
    M739SREG *reg;
    M739BOUND *pb;
    M739BOUND *pb2;
    RNODE *volatile *pe;
    RNODE *volatile *pe2;
    RNODE **pbeg;
    RNODE *volatile *pi;
    RNODE *volatile *pi2;
    M739SREG *ra;
    M739SREG *rb;
    RPAIR *pp;
    M739SREG *rc;
    void *o;
    RNODE *e1;
    RNODE *b0;

    t1 = (M739SREG *)lbl_1_bss_1D8;
    t2 = t1;
    reg = t2;
    m1 = *(M739PTMF *)&lbl_1_data_1508;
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
        (((M739PtmfObj *)o)->*(*(M739PMFARG *)&b2.mfn))(pp);
        fn_1_25740((void *)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

/* Set (or clear, with fn == 0) the pre callback of a key. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_29F28 {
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
extern "C" __iterator fn_1_2A8DC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_2A670(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_2A798(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_2B454(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_2B454(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_2A8DC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_2A670(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_1D8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_1D8;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_29F28(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_2A798(&manager->preUpdate, category);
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
namespace __fn_1_2A030 {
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
extern "C" __iterator fn_1_2A8DC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_2A670(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_2A798(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_2B454(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_2B454(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_2A8DC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_2A670(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_1D8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_1D8;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_2A030(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_2A798(&manager->postUpdate, category);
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

typedef struct M739Reg_s {
    /* 0x00 */ RMAP objs;
    /* 0x10 */ RMAP pre;
    /* 0x20 */ RMAP post;
} M739REG;
M739NODE *fn_1_2A138(s32 key)
{
    M739REG *reg;
    RPAIR *pr;
    RNODE *e1;
    M739REG *a;
    M739REG *b;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    RNODE *volatile end;

    a = lbl_1_bss_1D8;
    b = a;
    reg = b;
    fn_1_2A564(&tmp, (struct M782RMap_s *)reg, &key);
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
namespace __fn_1_2A1C4 {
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
extern "C" __iterator fn_1_2A564(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_2A564(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_1D8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_1D8;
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
extern "C" s32 fn_1_2A1C4(s32 category)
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

void fn_1_2A2B8(s32 key, M751INTVEC *out)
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
    M751REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M751REG *reg;
    M751REG *r23;
    REGNODE *e2;
    M751REG *tmp;
    M751REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_1D8;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_2A564((RNODE * *)(&found), (RMAP *)(&reg->types), &keyc);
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
            fn_1_45C8((M739VEC *)out, (void * *)pos, 1, (void * *)((s32 *)&cur.n));
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_2A3E8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2AFE8(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_2A464(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2A9E8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_2A4E8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2A9E8(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */

#pragma cplusplus on
namespace std {
namespace __fn_1_2A564 {
extern "C" __iterator fn_1_2A564(__int_map *self, const s32 &key)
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
namespace __fn_1_2A670 {
extern "C" __int_map::node *fn_1_2B750(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_2A670(__int_map *self, const s32 &key)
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
        return fn_1_2B750(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map::erase(key): true if it was there. */

typedef struct M751RegIter_s {
    /* 0x0 */ SPRNODE *n;
} REGITER;

u8 fn_1_2A798(RMAP *m, s32 *key)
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
    u8 *volatile c;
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
    fn_1_2B8B8(m, (RNODE * *)(&pit->n));
    return 1;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2A8DC {
extern "C" __iterator fn_1_2A8DC(__int_map *self, const s32 &key)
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
/* Frees a subtree (post order), unrolled three levels deep (same shape as the other copies in this module). */
#define M739_FREE_LEAF3(c)                                  \
    {                                                       \
        if ((c)->left != 0) {                               \
            fn_1_2A9E8(m, (c)->left);                       \
        }                                                   \
        if ((c)->right != 0) {                              \
            fn_1_2A9E8(m, (c)->right);                      \
        }                                                   \
        fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);              \
        fn_1_2BBA8(fn_1_2AE48((u8 *)m), (c), 1);            \
    }

#define M739_FREE_MID3(b)                                   \
    {                                                       \
        if ((b)->left != 0) {                               \
            SPRNODE *c1 = (b)->left;                        \
            M739_FREE_LEAF3(c1)                             \
        }                                                   \
        if ((b)->right != 0) {                              \
            SPRNODE *c2 = (b)->right;                       \
            M739_FREE_LEAF3(c2)                             \
        }                                                   \
        fn_1_2AE50(m);                                      \
        fn_1_2AE48((u8 *)m);                                \
        fn_1_1BACC(b);                                      \
    }

void fn_1_2A9E8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2AE50(m);      fn_1_2AE48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2AE50(m);      fn_1_2AE48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_2BB9C(m);      fn_1_2BB98(&m->root);      fn_1_1BACC(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2AE50(m);      fn_1_2AE48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2A9E8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2A9E8(m, (c)->right);      }      fn_1_2BBD0(fn_1_2AE50(m), &(c)->pair);      fn_1_2BBA8(fn_1_2AE48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2AE50(m);      fn_1_2AE48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_2BB9C(m);      fn_1_2BB98(&m->root);      fn_1_1BACC(a);
    }
    (void)n;
    fn_1_1BACC(n);
}

#undef M739_FREE_LEAF3
#undef M739_FREE_MID3

#pragma dont_inline off
void *fn_1_2AE48(u8 *p)
{
    return p + 4;
}

void *fn_1_2AE50(void *a) { return a; }

#pragma cplusplus on
namespace std {
namespace __fn_1_2AE54 {
extern "C" const bool lbl_1_data_1516;
extern "C" const bool lbl_1_data_1517;
extern "C" __int_map::node *fn_1_2B5E8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_2AE54(__int_map *self, const __int_pair &value)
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
        p = fn_1_2B5E8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1516);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1517);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
void fn_1_2AFA8(RMAP *m, u8 *cmp, u8 *cmp2)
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

/* Frees a subtree (post order), unrolled three levels deep (same shape as the other copy in this module). */
#define M739_FREE_LEAF2(c)                                  \
    {                                                       \
        if ((c)->left != 0) {                               \
            fn_1_2AFE8(m, (c)->left);                       \
        }                                                   \
        if ((c)->right != 0) {                              \
            fn_1_2AFE8(m, (c)->right);                      \
        }                                                   \
        fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);              \
        fn_1_2BBD4(fn_1_2B448((u8 *)m), (c), 1);            \
    }

#define M739_FREE_MID2(b)                                   \
    {                                                       \
        if ((b)->left != 0) {                               \
            SPRNODE *c1 = (b)->left;                        \
            M739_FREE_LEAF2(c1)                             \
        }                                                   \
        if ((b)->right != 0) {                              \
            SPRNODE *c2 = (b)->right;                       \
            M739_FREE_LEAF2(c2)                             \
        }                                                   \
        fn_1_2B450(m);                                      \
        fn_1_2B448((u8 *)m);                                \
        fn_1_1BACC(b);                                      \
    }

void fn_1_2AFE8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2B450(m);      fn_1_2B448((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2B450(m);      fn_1_2B448((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_2BBA4(m);      fn_1_2BBA0(&m->root);      fn_1_1BACC(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2B450(m);      fn_1_2B448((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2AFE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2AFE8(m, (c)->right);      }      fn_1_2BBFC(fn_1_2B450(m), &(c)->pair);      fn_1_2BBD4(fn_1_2B448((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_2B450(m);      fn_1_2B448((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_2BBA4(m);      fn_1_2BBA0(&m->root);      fn_1_1BACC(a);
    }
    (void)n;
    fn_1_1BACC(n);
}

#undef M739_FREE_LEAF2
#undef M739_FREE_MID2

#pragma dont_inline off
void *fn_1_2B448(u8 *p)
{
    return p + 4;
}

void *fn_1_2B450(void *a) { return a; }

#pragma cplusplus on
namespace std {
namespace __fn_1_2B454 {
extern "C" const bool lbl_1_data_1514;
extern "C" const bool lbl_1_data_1515;
extern "C" __int_map::node *fn_1_2B750(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_2B454(__int_map *self, const __int_pair &value)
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
        p = fn_1_2B750(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1514);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1515);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
void fn_1_2B5A8(RMAP *m, u8 *cmp, u8 *cmp2)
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
namespace __fn_1_2B5E8 {
extern "C" char lbl_1_data_1535[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_154F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1535> __map_lbl_1_data_1535;
extern "C" __map_lbl_1_data_1535::node *fn_1_2B5E8(__map_lbl_1_data_1535 *self, __map_lbl_1_data_1535::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_154F);
    }
    __map_lbl_1_data_1535::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_C168(added, self->root());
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

/* Copy of fn_1_2B5E8 for the second map (post callbacks). */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2B750 {
extern "C" char lbl_1_data_1535[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_154F[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1535> __map_lbl_1_data_1535;
extern "C" __map_lbl_1_data_1535::node *fn_1_2B750(__map_lbl_1_data_1535 *self, __map_lbl_1_data_1535::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_154F);
    }
    __map_lbl_1_data_1535::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_C168(added, self->root());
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
namespace __fn_1_2B8B8 {
extern "C" void fn_1_27488(__node_base *removed, __node_base *root);
extern "C" void fn_1_2B8B8(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_27488(victim, self->root());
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
/* Singleton destructors: clear the global pointer. */

void *fn_1_2B9F4(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_1D8 = 0;
        if (del > 0) {
            fn_1_1BACC(((void *)p));
        }
    }
    return ((void *)p);
}

/* for_each over a circular list that tolerates the callback unlinking/relinking nodes. */

void fn_1_2BA50(M739NODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        M739NODE tmp;

        M739NODE *tp = &tmp;

        fn_1_2C80C(tp);
        fn_1_2C900(head, &tmp);
        while (!LEmpty(&tmp)) {
            M739NODE *a = tmp.next;
            M739NODE *b = a;
            M739NODE *n = b;

            fn_1_2C87C(n);
            fn_1_2C8D0(n, head);
            f(n);
        }
        fn_1_2C818(&tmp, 0);
    }
}

void *fn_1_2BB40(void *p, s16 del)
{
    if (p != 0) {
        fn_1_2C818(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void fn_1_2BB98(void *a) { }

void fn_1_2BB9C(void *a) { }

void fn_1_2BBA0(void *a) { }

void fn_1_2BBA4(void *a) { }

/* operator delete(allocator, ptr) forwarders. */

void fn_1_2BBA8(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void fn_1_2BBD0(void *a, void *b) { }

/* operator delete(allocator, ptr) forwarders. */

void fn_1_2BBD4(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void fn_1_2BBFC(void *a, void *b) { }

/* Display list cache constructor: one buffer of `size` bytes, filled with the fill byte. */
#pragma dont_inline off
#pragma cplusplus on
/* Display list cache constructor: `buffer(new u8[size]), next(buffer.get()), remain(size)`, then
   std::fill(next, next + size, 0) (the 0 is an int constant passed by reference). Same code as m722 fn_1_1FB88. */
static inline void M739DLBufInit(u8 **buffer, u8 *p)
{
    *buffer = p;
}

static inline u8 *M739DLBufGet(u8 **buffer)
{
    return *buffer;
}

static inline void M739DLVecInit(M739SVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
static inline void M739DLVecCtor(M739SVEC *v)
{
    M739SVEC *self = v; // MATCH HACK

    M739DLVecInit(self);
}

template <class I, class T> static inline void M739Fill(I first, I last, const T &value)
{
    for (; first != last; ++first) {
        *first = value;
    }
}

extern "C" M739DLCACHE *fn_1_2BC00(M739DLCACHE *c, u32 size)
{
    M739DLBufInit(&c->buf, (u8 *)fn_1_1BA4C(size));
    M739DLVecCtor(&c->entries);
    c->cur = M739DLBufGet(&c->buf);
    c->left = size;
    M739Fill(c->cur, c->cur + size, lbl_1_data_1570);
    return c;
}
#pragma cplusplus reset
#pragma dont_inline reset

void *fn_1_2BCA4(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2C724(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_2BD04(void *p, s16 del)
{
    if (p != 0) {
        fn_1_2C724(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* Display list cache destructor. */
M739DLCACHE *fn_1_2BD5C(M739DLCACHE *c, s16 del)
{
    if (c != 0) {
        if (&c->entries != 0 && &c->entries != 0) {
            fn_1_2C724((M739VEC *)&c->entries, 0);
        }
        if (c != 0) {
            fn_1_1BACC(c->buf);
        }
        if (del > 0) {
            fn_1_1BACC(c);
        }
    }
    return c;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2BDDC {
/* DisplayListCache::begin / end (the MP6 framework gxdl.cpp code, same as m722 fn_1_1FD64 / fn_1_1FE90). */
typedef pair<u8 *, u32> DisplayList;
typedef pair<u32, DisplayList> DisplayListEntry;
typedef __vector<DisplayListEntry> DisplayListVector;
struct DisplayListCache {
    /* 0x00 */ u8 *buffer; /* command bytes */
    /* 0x04 */ DisplayListVector lists; /* cached keys in recording order, the newest list last */
    /* 0x10 */ u8 *next; /* start of the unused part of the buffer */
    /* 0x14 */ u32 remain; /* free bytes */
};
extern "C" void fn_1_2BED4(const DisplayList &list); /* callDisplayList */
extern "C" void fn_1_2BFD8(DisplayListVector *self, DisplayListEntry *position, u32 count, const DisplayListEntry &value);
inline void push_back(DisplayListVector &v, const DisplayListEntry &value) { fn_1_2BFD8(&v, v.end(), 1, value); }
inline DisplayListEntry &back(DisplayListVector &v) { return *(&v.storage_ref()[v.size_] - 1); }
/* Plays the cached display list `key` and returns false, or starts recording it into the buffer and returns
   true (the caller then draws and calls fn_1_2BF08). */
extern "C" bool fn_1_2BDDC(DisplayListCache *self, u32 key)
{
    DisplayListEntry *entry = self->lists.begin();
    DisplayListEntry *limit = self->lists.end();
    for (; entry != limit; ++entry) {
        if (entry->first == key) {
            fn_1_2BED4(entry->second);
            return false;
        }
    }
    push_back(self->lists, DisplayListEntry(key, DisplayList(self->next, lbl_1_data_1574)));
    DCInvalidateRange(self->next, self->remain);
    GXBeginDisplayList(self->next, self->remain);
    GXResetWriteGatherPipe();
    return true;
}
}
}
#pragma cplusplus reset
/* begin() (it builds class temporaries) is only generated at the next declaration: before callDisplayList exists. */
void fn_1_2BF08(M739DLCACHE *c);
#pragma cplusplus on
namespace std {
namespace __fn_1_2BDDC {
/* Submits a recorded command range to GX without recording it again. */
extern "C" void fn_1_2BED4(const DisplayList &list)
{
    GXCallDisplayList(list.first, list.second);
}

/* After begin() returns true and the caller emits commands: finishes, stores and submits that list. */
extern "C" void fn_1_2BF08(DisplayListCache *self)
{
    u32 size_of_used = GXEndDisplayList();
    DisplayList &list = back(self->lists).second;
    list.second = size_of_used;
    self->next += size_of_used;
    self->remain -= size_of_used;
    fn_1_2BED4(list);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Owning byte buffer destructor. */
void **fn_1_2BF84(void **p, s16 del)
{
    if (p != 0) {
        fn_1_1BACC(*p);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

/* vector<DisplayListEntry>::insert(position, count, value) (MSL, out of line; same code as m722 fn_1_1FF60). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
/* pair<key, pair<list, size>>: one cached display list */
typedef pair<u32, pair<u8 *, u32> > __dl_entry;
/* this vector's clear() is the out-of-line fn_1_2C7B0 */
namespace __dl_clear {
extern "C" void fn_1_2C7B0(__vector<__dl_entry> *self);
}
template <> inline void __vector<__dl_entry>::clear() { std::__dl_clear::fn_1_2C7B0(this); }
/* allocator<__dl_entry>::allocate with this vector's error text */
template <> inline __dl_entry *allocator<__dl_entry>::allocate(u32 count, const void *)
{
    __dl_entry *storage = static_cast<__dl_entry *>(STD_NEW(count * sizeof(__dl_entry)));
    if (!storage) {
        __msl_error("Memory allocation failure");
    }
    return storage;
}
namespace __fn_1_2BFD8 {
extern "C" void fn_1_2BFD8(__vector<__dl_entry> *self, __dl_entry *position, u32 count, const __dl_entry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error("vector::insert length error\n");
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
            __vector<__dl_entry> temporary(self->allocator_ref());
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
/*12D20*/
/* vector<M739MOTENT> dtor shape: clear, free the buffer, free the object. */

M739VECV *fn_1_2C724(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2C7B0(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* vector<Vec>::clear (Vec has no destructor). */

#pragma cplusplus on
namespace std {
namespace __fn_1_2C7B0 {
extern "C" void fn_1_2C7B0(__vector<__vec3> *self)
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

/* Intrusive circular list. */

void fn_1_2C80C(M739NODE *n)
{
    n->next = n;
    n->prev = n;
}

/* List node dtor body: unlink (the node keeps its stale pointers). */

void *fn_1_2C818(void *p, s16 del)
{
#define n ((M739NODE *)p)
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_1BACC(n);
        }
    }
    return n;
#undef n
}

void fn_1_2C87C(M739NODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */

void fn_1_2C8A0(M739NODE *n, M739NODE *pos)
{
    M739NODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */

void fn_1_2C8D0(M739NODE *n, M739NODE *pos)
{
    M739NODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Move every node of a in front of b (list::splice). */

void fn_1_2C900(M739NODE *a, M739NODE *b)
{
    if (!LEmpty(a)) {
        M739NODE *bp = b;
        M739NODE *first = a->next;
        M739NODE *last = a->prev;

        a->next = a;
        a->prev = a;
        first->prev = bp->prev;
        last->next = bp;
        bp->prev->next = first;
        bp->prev = last;
    }
}

/* list::sort: break the ring, merge sort the singly linked chain, then rebuild the prev links. */

void fn_1_2C988(M739NODE *list, M739LCMP cmp)
{
    if (!LEmpty(list)) {
        M739NODE *n;
        M739NODE *p;

        list->prev->next = 0;
        n = fn_1_2CA40(cmp, list->next);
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

M739NODE *fn_1_2CA40(M739LCMP cmp, M739NODE *list)
{
    M739NODE *first;
    M739NODE *second;

    if (list == 0) {
        return 0;
    }
    if (((M739NODE *)list)->next == 0) { // the original downcasts the link base here
        return list;
    }
    first = list;
    second = (M739NODE *)fn_1_2D0E8(first);
    first = fn_1_2CA40(cmp, first);
    second = fn_1_2CA40(cmp, second);
    return (M739NODE *)fn_1_2D13C(cmp, first, second);
}

/* Cut the chain in the middle, returns the second half. */

M739NODE *fn_1_2D0E8(M739NODE *list)
{
    M739NODE *fast = list->next;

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
M739NODE *fn_1_2D13C(M739LCMP cmp, M739NODE *a, M739NODE *b)
{
    LNODE head;
    M739NODE **tail = (M739NODE **)&head.next;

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
    return (M739NODE *)head.next;
}
#pragma dont_inline off

/* Enters a game phase: records it and tells every listener (vtable +0xC). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2D1E8 {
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
extern "C" RequestList lbl_1_bss_2BC;
extern "C" u32 lbl_1_bss_2C4;
extern "C" void fn_1_2D1E8(s32 request)
{
    RequestObject *object = lbl_1_bss_2BC.front();
    Node *end = lbl_1_bss_2BC.end_node();
    lbl_1_bss_2C4 = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* True when no listener has the current phase bit set. */
typedef struct RegVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s16 del);
    /* 0x0C */ void (*event)(void *obj, int ev);
    /* 0x10 */ void (*update)(void *obj);
} RVTBL;

typedef struct RegObj_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ RVTBL *vtbl;
    /* 0x0C */ int flags; /* bit n set while event n is pending */
} ROBJ;

u8 fn_1_2D280(void)
{
    LNODE *it;
    LNODE *end;
    s32 ev;
    LNODE *a;
    LNODE *b;
    LNODE *nx;

    a = lbl_1_bss_2BC.next;
    b = a;
    it = b;
    end = &lbl_1_bss_2BC;
    while (it != end) {
        ev = lbl_1_bss_2C4;

        if (((ROBJ *)it)->flags & (1 << ev)) {
            return 0;
        }
        nx = it->next;
        it = nx;
    }
    return 1;
}

/* Per-frame update of every listener (vtable +0x10). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2D30C {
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
extern "C" RequestList lbl_1_bss_2BC;
extern "C" void fn_1_2D30C(void)
{
    RequestObject *object = lbl_1_bss_2BC.front();
    Node *end = lbl_1_bss_2BC.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Deletes every listener (last first) until the list is empty. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2D37C {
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
extern "C" RequestList lbl_1_bss_2BC;
extern "C" void fn_1_2D37C(void)
{
    while (!lbl_1_bss_2BC.empty()) {
        delete lbl_1_bss_2BC.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Current game phase. */
s32 fn_1_2D444(void)
{
    return lbl_1_bss_2C4;
}

#pragma dont_inline on
/* Static init: empty listener list, destroyed at exit by fn_1_2D4AC. */
void fn_1_2D454(void)
{
    M739NODE *head = &lbl_1_bss_2BC;
    M739NODE *h2;

    fn_1_2C80C(head);
    h2 = head;
    fn_1_1B7FC(h2, fn_1_2D4AC, (void **)lbl_1_bss_2B0);
}

#pragma dont_inline on
void *fn_1_2D4AC(void *p, s16 del)
{
    if (p != 0) {
        fn_1_2C818(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}
#pragma dont_inline off

/* Empty virtual slots. */

void fn_1_2D504(void) { }

#pragma dont_inline on
/* Scene object base dtor. */

void *fn_1_2D508(void *p, s16 del)
{
#define o ((M739SOBJ *)p)
    if (o != 0) {
        o->vtbl = &lbl_1_data_15B0;
        if (o != 0) {
            fn_1_2C818(o, 0);
        }
        if (del > 0) {
            fn_1_1BACC(o);
        }
    }
    return p;
#undef o
}

#pragma dont_inline off
/* Base game constructor: registers the singleton. */

M739GAME *fn_1_2D574(M739GAME *game)
{
    s32 i;

    lbl_1_bss_10 = game;
    game->vt = &lbl_1_data_15C8;
    game->mesTimer = 0;
    game->exitHis = 1;
    fn_1_38118();
    for (i = 0; i < 8; i++) {
        game->winner[i] = -1;
    }
    return game;
}

/* Base game destructor. Gives every winner +10 minigame coins unless this is a battle minigame. */

M739GAME *fn_1_2D5F8(M739GAME *game, s16 del)
{
    if (game != 0) {
        game->vt = &lbl_1_data_15C8;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            M739GAME *a = lbl_1_bss_10;
            M739GAME *b = a;
            M739GAME *shell = b;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (game != 0) {
            lbl_1_bss_10 = NULL;
        }
        if (del > 0) {
            fn_1_1BACC(game);
        }
    }
    return game;
}

/* Creates the object manager for the game and the per-frame object fn_1_2D800. */

#pragma cplusplus on
namespace std {
namespace __fn_1_2D700 {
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
extern "C" void fn_1_2D800(OMOBJ *object);
extern "C" void fn_1_2D700(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_2D800);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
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
extern "C" void fn_1_2D784(M739GAME *game)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)game)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_2D800);
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off
void fn_1_2D7EC(void)
{
    lbl_1_bss_2D5 = 1;
}

/* Per-frame object: waits for omSysExitReq, then fades out and hands over to fn_1_2D910. */

M739GAME *ShellGet(void)
{
    return lbl_1_bss_10;
}
void fn_1_2D800(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_2DEBC();
        if (lbl_1_bss_2D5 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_2D910;
    } else {
        M739GAME *shell = ShellGet();

        fn_1_2D8A4(shell);
    }
}

/* Updates the game once; returns 1 on the frame the winners message timer expires. */

#pragma cplusplus on
/* M739GAME: vptr at 0x0 (slot order of its vtable). */
struct M739GameV {
    virtual M739GameV *Dtor(s16 del);
    virtual void Init(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void Fini(void);
};
void fn_1_2D8A4(M739GAME *game)
{
    s32 expired;

    ((M739GameV *)game)->Update();
    expired = 0;
    if (game->mesTimer > 0 && --game->mesTimer == 0) {
        expired = 1;
    }
    (void)expired; /* MATCH HACK */
    (void)expired;
}
#pragma cplusplus reset

/* Object function while the exit fade runs; when it finishes, tears the game down and returns. */
#pragma cplusplus on
void fn_1_2D910(OMOBJ *obj)
{
    M739GAME *game = ShellGet();
    M739GAME *del;
    s32 his;

    if (WipeCheckEnd()) {
        fn_1_2D8A4(game);
        return;
    }
    ((M739GameV *)game)->Fini();
    del = game;
    if (del != 0) {
        del = (M739GAME *)((M739GameV *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_2D4 == 0) { /* was inverted before (exitHis when 0); the target branches as written here */
        his = 1;
    } else {
        his = game->exitHis;
    }
    omOvlReturnEx(his, 1);
}
#pragma cplusplus reset

/* Records playerNo as a winner in the first free slot. */

#pragma dont_inline on
void fn_1_2DA0C(s32 playerNo)
{
    M739GAME *shell;
    M739GAME *s;
    M739GAME *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_10;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = playerNo;
            break;
        }
    }
}
#pragma dont_inline off

/* True if playerNo is in the winner list. */

#pragma dont_inline on
u8 fn_1_2DA80(s32 playerNo)
{
    M739GAME *shell;
    M739GAME *s;
    M739GAME *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_10;
    s2 = s;
    shell = s2;
    winner = shell->winner;
    for (i = 0; i < 8; i++) {
        if (playerNo == winner[i]) {
            return 1;
        }
    }
    return 0;
}
#pragma dont_inline off

/* "Start" message. */

#pragma dont_inline on
void fn_1_2DAF4(void)
{
    M739GAME *a = lbl_1_bss_10;
    M739GAME *b = a;
    M739GAME *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}
#pragma dont_inline off

/* "Finish" message. */

#pragma dont_inline on
void fn_1_2DB54(void)
{
    M739GAME *a = lbl_1_bss_10;
    M739GAME *b = a;
    M739GAME *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}
#pragma dont_inline off

/* True once no message is on screen and the winners message timer is 0. */

#pragma dont_inline on
u8 fn_1_2DBB4(void)
{
    M739GAME *a = lbl_1_bss_10;
    M739GAME *b = a;
    M739GAME *shell = b;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = (shell->mesTimer <= 0);

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}
#pragma dont_inline off

/* Winners message: sorts the winners by group, then lists their characters (draw if none). */

void fn_1_2DC30(void)
{
    M739GAME *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    M739GAME *a = lbl_1_bss_10;
    M739GAME *b = a;

    shell = b;
    shell->mesTimer = lbl_1_bss_2CC;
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

#pragma dont_inline on
/* Shows the record message (not in battle minigames). */

void fn_1_2DE10(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        M739GAME *a = lbl_1_bss_10;
        M739GAME *b = a;
        M739GAME *game = b;

        game->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

#pragma dont_inline off
/* Fade in (mode 1) / fade out (mode 2). */

void fn_1_2DE90(void)
{
    WipeCreate(1, 5, 60);
}

void fn_1_2DEBC(void)
{
    WipeCreate(2, 0, 60);
}

/* Asks the game to end: the exit path in fn_1_2D800 then takes over. */

void fn_1_2DEE8(void)
{
    lbl_1_bss_2D4 = 1;
    omSysExitReq = 1;
}

/* Empty virtual slots. */

void fn_1_2DF0C(void) { }

#pragma dont_inline on
void fn_1_2DF10(M739THREAD2 *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_382EC(thread, 0);
    }
}

void fn_1_2DF70(M739THREAD2 *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_382EC(thread, 0);
    }
}

#pragma dont_inline off
/* Singleton destructors: clear the global pointer. */

void *fn_1_2DFD0(void *p, s16 del)
{
    if (((void *)p) != 0) {
        lbl_1_bss_10 = 0;
        if (del > 0) {
            fn_1_1BACC(((void *)p));
        }
    }
    return ((void *)p);
}

#pragma dont_inline on
void fn_1_2E02C(void)
{
    lbl_1_bss_2C8 = fn_1_F4(2);
    lbl_1_bss_2CC = (s32)fn_1_E0(3.5);
    lbl_1_bss_2D0 = (s32)fn_1_E0(3.5);
}

#pragma dont_inline off
/* Empty virtual slots. */

void fn_1_2E0AC(void) { }

/* Signed difference a - b of two angles in degrees, wrapped to [-180, 180) through the 16-bit angle unit. */
static f32 FixToAng(s32 w)
{
    return 0.0054931640625 * w;
}
static s32 FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}
static s32 AngToFix(f64 a)
{
    return (s32)(182.04444444444445 * a);
}
f32 fn_1_2E0B0(f32 a, f32 b)
{
    s32 ia = AngToFix(a);
    s32 ib = AngToFix(b);
    s32 d = FixDiff(ia, ib);

    return FixToAng(d);
}

/* Step from cur toward target (degrees, shortest way round), at most maxStep. */
f32 fn_1_2E168(f32 target, f32 cur, f32 maxStep)
{
    f32 d = fn_1_2E0B0(target, cur);
    f32 step;

    if (d < -maxStep) {
        step = -maxStep;
    } else if (d > maxStep) {
        step = maxStep;
    } else {
        step = d;
    }
    return step;
}

/* One axis of the rotation q ('X', 'Y', 'Z', either case; negative for the negated axis). An unknown axis leaves
 * out alone. */
void fn_1_2E2CC(Vec *out, Quaternion *q, s32 axis)
{
    double x = q->x;
    double y = q->y;
    double z = q->z;
    double w = q->w;
    double ax;
    double ay;
    double az;
    u32 neg = (u32)axis >> 31;
    s32 sel;

    if ((u8)neg != 0) { // MATCH HACK
        sel = -axis;
    } else {
        sel = axis;
    }
    switch (sel) {
        case 'X':
        case 'x':
            ax = w * w + x * x - y * y - z * z;
            ay = 2.0 * (x * y + w * z);
            az = 2.0 * (x * z - w * y);
            break;
        case 'Y':
        case 'y':
            ax = 2.0 * (x * y - w * z);
            ay = y * y + (w * w - x * x) - z * z;
            az = 2.0 * (y * z + w * x);
            break;
        case 'Z':
        case 'z':
            ax = 2.0 * (x * z + w * y);
            ay = 2.0 * (y * z - w * x);
            az = z * z + (w * w - x * x - y * y);
            break;
        default:
            return;
    }
    if ((u8)neg != 0) { // MATCH HACK
        ax = -ax;
        ay = -ay;
        az = -az;
    }
    out->x = ax;
    out->y = ay;
    out->z = az;
}

/* Shortest-arc rotation turning direction from onto direction to. */
void fn_1_2E500(Quaternion *out, Vec *from, Vec *to)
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

/* Applies the global model flags to a fresh model. */

void fn_1_2E85C(M739MODEL *m)
{
    if (lbl_1_bss_2D8 != 0) {
        fn_1_2EE20(m, 0x4000);
    }
    if (lbl_1_bss_2D9 != 0) {
        fn_1_2EE20(m, 0x40000040);
        fn_1_2EE20(m, 0x40000001);
    }
}

M739MODEL *fn_1_2E8D8(M739MODEL *m, void *data)
{
    s16 id = Hu3DModelCreate(data);

    m->id = id;
    fn_1_2E85C(m);
    return m;
}

#pragma dont_inline on
M739MODEL *__ct__12M739ModelObjFl(M739MODEL *m, s32 arg)
{
    m->id = -1;
    fn_1_2E9B8(m, arg);
    return m;
}

#pragma dont_inline off
/* Creates a model from a data number (heap 2) and takes ownership of it. */

void fn_1_2E9B8(M739MODEL *m, s32 dataNum)
{
    fn_1_2EDD8(m, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_2E85C(m);
}

M739MODEL *fn_1_2EA58(M739MODEL *m, void *data)
{
    s16 id = Hu3DHookFuncCreate(data);

    m->id = id;
    fn_1_2E85C(m);
    return m;
}

/* Character model slot -> bit mask (1 << n for n 0..4, else 0). */

s32 fn_1_2EAF4(s32 n)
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

M739MODEL *fn_1_2EB60(M739MODEL *m, s32 id, s32 arg)
{
    s16 mid = CharModelCreate((s16)id, (s16)fn_1_2EAF4(arg));

    m->id = mid;
    fn_1_2E85C(m);
    return m;
}

/* Link model: shares the mesh of src. The by-pointer variant. */

M739MODEL *fn_1_2EC74(M739MODEL *m, M739MODEL *volatile src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    fn_1_2E85C(m);
    return m;
}

M739MODEL *fn_1_2ED24(M739MODEL *m, M739MODEL *src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    fn_1_2E85C(m);
    return m;
}

#pragma dont_inline on
/* ---- CModel wrapper bodies (defined late so the callers above keep their calls) ---- */
/* Kills the current model (if any) and takes ownership of id. */

#pragma dont_inline off
s16 fn_1_2EDD8(M739MODEL *m, s16 id)
{

    if (m->id >= 0) {
        Hu3DModelKill(m->id);
    }
    return m->id = id;
}
#pragma dont_inline on

void fn_1_2EE20(M739MODEL *m, u32 attr)
{
    Hu3DModelAttrSet(m->id, attr);
}

void fn_1_2EE58(M739MODEL *m, u32 attr)
{
    Hu3DModelAttrReset(m->id, attr);
}

u32 fn_1_2EE90(M739MODEL *m)
{
    return Hu3DModelAttrGet((s16)m->id);
}

void fn_1_2EEC4(M739MODEL *m, M739XFORM *x)
{
    s16 id = m->id;

    Hu3DModelPosSet(id, x->pos.x, x->pos.y, x->pos.z);
    Hu3DModelRotSet(id, x->rot.x, x->rot.y, x->rot.z);
    Hu3DModelScaleSet(id, x->scale.x, x->scale.y, x->scale.z);
}

void fn_1_2EF40(M739MODEL *m, Vec *v)
{
    Hu3DModelPosSet(m->id, v->x, v->y, v->z);
}

Vec *fn_1_2EF88(M739MODEL *m, Vec *v)
{
    Hu3DModelPosGet((s16)m->id, v);
    return v;
}

void fn_1_2EFD0(M739MODEL *m, Vec *v)
{
    Hu3DModelRotSet(m->id, v->x, v->y, v->z);
}

Vec *fn_1_2F018(M739MODEL *m, Vec *v)
{
    Hu3DModelRotGet((s16)m->id, v);
    return v;
}

/* Y rotation only. */

void fn_1_2F060(M739MODEL *m, f32 y)
{
    Hu3DModelRotSet(m->id, 0.0f, y, 0.0f);
}

f32 fn_1_2F0B0(M739MODEL *m)
{
    Vec rot;

    Hu3DModelRotGet((s16)m->id, &rot);
    return rot.y;
}

void fn_1_2F0EC(M739MODEL *m, Vec *v)
{
    Hu3DModelScaleSet(m->id, v->x, v->y, v->z);
}

void fn_1_2F134(M739MODEL *m, f32 s)
{
    Hu3DModelScaleSet(m->id, s, s, s);
}

void fn_1_2F17C(M739MODEL *m, f32 tpLvl)
{
    Hu3DModelTPLvlSet(m->id, tpLvl);
}

void fn_1_2F1B4(M739MODEL *m, s16 layer)
{
    Hu3DModelLayerSet(m->id, layer);
}

void fn_1_2F1EC(M739MODEL *m, u16 cameraBit)
{
    Hu3DModelCameraSet(m->id, cameraBit);
}

u8 fn_1_2F224(M739MODEL *m, u16 cameraBit)
{
    return Hu3DModelCameraInfoSet((s16)m->id, cameraBit) != 0;
}

/* Light params of the named light object of the model. */

s16 fn_1_2F270(M739MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    return Hu3DGLightParamGet((s16)light, pos, dir, color);
}

s32 fn_1_2F2D8(M739MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

/* Ambient color from a Vec (r, g, b). */

void fn_1_2F31C(M739MODEL *m, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[m->id];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_2F360(M739MODEL *m, void *hookData)
{
    Hu3DData[m->id].hookData = hookData;
}

Mtx *fn_1_2F380(M739MODEL *m)
{
    return &Hu3DData[m->id].mtx;
}

/* Copies mtx over the model matrix. */

void fn_1_2F3A0(M739MODEL *m, Mtx mtx)
{
    Mtx *q;
    Mtx *p = &Hu3DData[m->id].mtx;

    q = p;
    PSMTXCopy(mtx, *q);
}

void fn_1_2F408(M739MODEL *m, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)m->id, objName, mtx);
}

HSF_OBJECT *fn_1_2F44C(M739MODEL *m, char *objName)
{
    HSF_OBJECT *obj = (HSF_OBJECT *)Hu3DModelObjPtrGet((s16)m->id, (char *)objName);

    return obj;
}

/* Fills v with the names (first word, char *) of every object of the model. */

void fn_1_2F498(M739MODEL *m, M739VEC *v)
{
    v->count = 0;
    if (m->id >= 0) {
        HSF_DATA *hsf = Hu3DData[m->id].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&v->data;
            void **endp = (void **)*pd + v->count;

            fn_1_45C8(v, endp, 1, (void **)obj);
            i++;
            obj += 1;
        }
    }
}

/* Names of all objects of the model except the single name `name`. */

void fn_1_2F544(M739MODEL *m, M739VEC *out, char *name)
{
    M739VEC ex;
    M739VEC *p = &ex;
    M739VEC *q = p;

    q->unk0 = 0;
    q->count = 0;
    q->data = NULL;
    fn_1_1D7B8(q, 1, (void **)&name);
    fn_1_2F6FC(m, out, &ex);
    if (ex.data != 0) {
        void *d = ex.data;

        fn_1_1BACC(d);
    }
}

M739VEC *fn_1_2F5DC(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_2F670(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

/* Names of all objects of the model except those listed in `names` (strcmp). */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2F6FC {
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
extern "C" void fn_1_45C8(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_30484(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_45C8(this, end(), 1, value); }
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
        fn_1_45C8(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_30484(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_2F6FC(s16 *model, NameList *found, NameList *names)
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

void fn_1_2F878(M739MODEL *m)
{
    Hu3DModelShadowSet(m->id);
}

/* Object flags through the object const data (+8). */

void fn_1_2F8A8(M739MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr |= 0x400;
}

void fn_1_2F90C(M739MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr &= ~0x400;
}

void fn_1_2F970(M739MODEL *m)
{
    Hu3DModelShadowReset(m->id);
}

void fn_1_2F9A0(M739MODEL *m)
{
    Hu3DModelShadowMapSet(m->id);
}

void fn_1_2F9D0(M739MODEL *m, char *objName)
{
    Hu3DModelShadowMapObjSet(m->id, objName);
}

void fn_1_2FA08(M739MODEL *m)
{
    Hu3DModelShadowMapReset(m->id);
}

void fn_1_2FA38(M739MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr &= ~8;
}

/* Object flags (+0xC): bit 0x400 hides the object. */

void fn_1_2FA9C(M739MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;

    o4->flags |= 0x400;
}

void fn_1_2FAFC(M739MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;

    o4->flags &= ~0x400;
}

/* Hide an object: flag it and scale it to zero. */

void fn_1_2FB5C(M739MODEL *m, char *objName)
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

void fn_1_2FBF0(M739MODEL *m, char *objName)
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

Vec *fn_1_2FC84(M739MODEL *m, char *objName, Vec *pos)
{

    Hu3DModelObjPosGet((s16)m->id, objName, pos);
    return pos;
}

void fn_1_2FCD4(M739MODEL *m, f32 time)
{
    Hu3DMotionTimeSet(m->id, time);
}

void fn_1_2FD0C(M739MODEL *m, f32 time)
{
    Hu3DMotionOverlayTimeSet(m->id, time);
}

void fn_1_2FD44(M739MODEL *m, f32 time)
{
    Hu3DMotionShapeTimeSet(m->id, time);
}

/* Motion start / end (the shift motion when one is playing). */

void fn_1_2FD7C(M739MODEL *m, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(m->id) < 0) {
        Hu3DMotionStartEndSet(m->id, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(m->id, start, end);
    }
}

#pragma dont_inline off
f32 fn_1_2FDF4(void *mv)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)((M739MODEL *)mv)->id) < 0) {
        t = Hu3DMotionTimeGet((s16)((M739MODEL *)mv)->id);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)((M739MODEL *)mv)->id) - 1.0f;
    }
    return t;
}
#pragma dont_inline on

f32 fn_1_2FE78(M739MODEL *m)
{
    return Hu3DMotionOverlayTimeGet((s16)m->id);
}

f32 fn_1_2FEAC(M739MODEL *m)
{
    return Hu3DMotionShapeTimeGet((s16)m->id);
}

f32 fn_1_2FEE0(M739MODEL *m)
{
    return Hu3DMotionMaxTimeGet((s16)m->id);
}

f32 fn_1_2FF14(M739MODEL *m)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)m->id);
}

f32 fn_1_2FF48(M739MODEL *m)
{
    return Hu3DMotionShapeMaxTimeGet((s16)m->id);
}

/* Motion speed; flag != 0 converts from frames (speed * 60 / 60). */

void fn_1_2FF7C(M739MODEL *m, f32 speed, u8 flag)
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

void fn_1_30084(M739MODEL *m, f32 speed, u8 flag)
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

#pragma dont_inline off
u8 fn_1_30124(M739MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}
#pragma dont_inline on

/* Shape motion finished. */

s32 fn_1_3018C(M739MODEL *m)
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

u8 fn_1_302B4(M739MODEL *m)
{
    return Hu3DMotionOverlayEndCheck((s16)m->id) != 0;
}

void fn_1_302F8(M739MODEL *m)
{
    Hu3DMotionCalc(m->id);
}

void fn_1_30328(M739MODEL *m)
{
    Hu3DMotionOverlayReset(m->id);
}

void fn_1_30358(M739MODEL *m, char *objName, u32 forceAttr)
{
    Hu3DMotionNoMotSet(m->id, objName, forceAttr);
}

void fn_1_30398(M739MODEL *m, char *objName, s16 hookId)
{
    Hu3DModelHookSet(m->id, objName, hookId);
}

void fn_1_303D8(M739MODEL *m)
{
    Hu3DModelHookReset(m->id);
}

/* Moves another model to the position of a named object of this model. */

void fn_1_30408(M739MODEL *m, char *objName, s16 target)
{
    Vec pos;

    Hu3DModelObjPosGet(m->id, objName, &pos);
    Hu3DModelPosSet(target, pos.x, pos.y, pos.z);
}

#pragma dont_inline off
void fn_1_3045C(void)
{
    lbl_1_bss_2D8 = 1;
}

void fn_1_30470(void)
{
    lbl_1_bss_2D9 = 1;
}

void **fn_1_30484(M739VEC *v, void **it)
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
/* Model with a cache of joint motions (key -> motion id): ctor from a model id. */

M739MODEL2 *fn_1_30514(M739MODEL2 *m, u32 id)
{
    __ct__12M739ModelObjFl(&m->m, id);
    {
        M739VECV *m1 = &m->motions;
        M739VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

#pragma dont_inline off
void *fn_1_30580(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_31428(p, 0);
        }
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void *fn_1_305E0(void *p, s16 del)
{
    if (p != 0) {
        fn_1_31428(p, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* Model with a cache of joint motions (key -> motion id): ctor from a model id. */

M739MODEL2 *fn_1_30638(M739MODEL2 *m, u32 id)
{
    fn_1_2ED24(&m->m, (M739MODEL *)id);
    {
        M739VECV *m1 = &m->motions;
        M739VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

void *fn_1_306A4(M739MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_31428(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_2EDD8(&m->m, -1);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

/* Loads the joint motion data for key and caches it. */

void fn_1_30730(M739MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M739MOTENT *pos;
    M739MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M739MOTENT *)*pd + c->motions.count;
    fn_1_30DF0((M739VEC *)&c->motions, pos, 1, &ent);
}

/* Same for a list of keys. */

void fn_1_307CC(M737CHAR *c, const u32 *keys, s32 n)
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
        fn_1_30DF0((M739VECV *)(&c->motions), (void *)pos, 1, (void *)(&ent));
    }
}

/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */

void fn_1_30890(M737CHAR *c, u32 key, s32 attr)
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

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_30C74((M739MODEL2 *)c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2EE58((M739MODEL *)(&c->m), resetBits);
        fn_1_2EE20((M739MODEL *)(&c->m), setBits);
    }
}

/* Blends into the cached motion for key unless it is already current or being shifted to. */

void fn_1_30984(M737CHAR *c, u32 key, f32 a, f32 b, u32 flags)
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

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.model;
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
    mot = fn_1_30C74((M739MODEL2 *)c, key);
    if (mot != target) {
        fn_1_2EE20((M739MODEL *)(&c->m), 0x40000002);
        e3 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}

void fn_1_30A98(M739MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_30C74(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_B40);
}

void fn_1_30B10(M739MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_30C74(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_B40);
    fn_1_2EE58(&c->m, 0x400001C0);
    fn_1_2EE20(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_2FD44(&c->m, fn_1_2FF48(&c->m));
    }
}

/*1224C*/

void fn_1_30BE0(M739MODEL *model, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_30C74((M739CHAR *)model, key), attr);
}

/* True while no shift motion is playing (shift id < 0 is the sign bit test). */

s32 fn_1_30C1C(MODELREC *volatile thisP)
{
    s16 id = (s16)thisP->model;

    return Hu3DMotionShiftIDGet(id) < 0;
}

s32 fn_1_30C60(s32 *p, s32 v)
{
    return *p == v;
}

/* Finds the cached motion for key, loading it when missing. */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_30C74 {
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

extern "C" void fn_1_30DF0(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_30C60(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_30DF0(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_30C74(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_30C60), dataNum));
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

#pragma dont_inline off
void fn_1_30DF0(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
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
    M784INTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784INTVEC *volatile vp;
    M784INTVEC *volatile tp;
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
    M784INTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784INTVEC *volatile t_9c;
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
    M784INTVEC *volatile t_5c;
    M784INTVEC *volatile t_58;
    M784INTVEC *volatile t_54;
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
        fprintf(&__files[2], (char *)lbl_1_data_1630);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = (void **)&v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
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
        nb1 = __nw__FUl(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_164D);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = (s32 *)nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = (M784MOTENT *)tmp.data;
        t_48 = (void **)&v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = (void **)&v->data;
        t_3c = (M784MOTENT *)*t_40 + v->count;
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
            v->data = (s32 *)sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_314B4((M739VECV *)((M784VEC *)&tmp));
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_1BACC(dl);
        }
    }
}
#pragma dont_inline on

M739VECV *fn_1_31428(M739VECV *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_314B4(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1BACC(d);
        }
        if (del > 0) {
            fn_1_1BACC(v);
        }
    }
    return v;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_314B4 {
extern "C" void fn_1_314B4(__vector<__words<2> > *self)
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


/* Hook node constructor: model id, object name, empty attachment map. */
M739TRACKNODE *__ct__13M739TrackNodeFsPc(M739TRACKNODE *n, s16 model, char *name)
{
    u8 alloc;
    u8 cmp2;
    u8 cmp;
    SPRCACHE *att;

    n->model = model;
    fn_1_32460(&n->name, name, &alloc);
    att = (SPRCACHE *)&n->attached;
    fn_1_321DC(att, &cmp, &cmp2);
    return n;
}

SPRCACHE *fn_1_31578(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_31AE8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1BACC(m);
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
extern "C" void fn_1_25740(const __node_base *&position); /* tree iterator increment */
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
        fn_1_25740(cursor.position);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_315FC {
extern "C" void fn_1_31AE8(__mtx_map *self, __mtx_map::node *p); /* destroys a subtree */
extern "C" void *fn_1_32384(__track_name *s, s16 del); /* string destructor */
/* Hook node destructor: frees every attached matrix's relative copy, then the map and the name. */
extern "C" TrackNode *fn_1_315FC(TrackNode *self, s16 del)
{
    if (self != 0) {
        __mtx_iterator it = self->attached.begin();
        __mtx_iterator end = self->attached.end();
        for (; it != end; ++it) {
            fn_1_1BACC(it->second);
        }
        if (&self->attached != 0) {
            if (&self->attached != 0) {
                if (self->attached.root() != 0) {
                    fn_1_31AE8(&self->attached, self->attached.root());
                }
            }
        }
        fn_1_32384(&self->name, -1);
        if (del > 0) {
            fn_1_1BACC(self);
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
namespace __fn_1_316F0 {
extern "C" pair<__iterator, bool> fn_1_32090(__mtx_map *self, const __mtx_pair &value);
inline pair<__iterator, bool> __insert(__mtx_map &m, const __mtx_pair &value) { return fn_1_32090(&m, value); }
inline Mtx &__matrix(TrackNode *n) { return n->mtx; }
inline void __inverse(const Mtx src, Mtx inv) { PSMTXInverse(src, inv); }
inline void __concat(const Mtx a, const Mtx b, Mtx ab) { PSMTXConcat(a, b, ab); }
/* Attaches the matrix `target` to the hook: stores target relative to the hook (inverse(hook) * target). */
extern "C" void fn_1_316F0(TrackNode *self, Mtx *target)
{
    Mtx *local = (Mtx *)__nw__FUl(sizeof(Mtx));
    __insert(self->attached, __mtx_pair(target, local));
    __inverse(__matrix(self), *local);
    __concat(*local, *target, *local);
}
class __done;
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_3177C {
extern "C" __iterator fn_1_319E4(__mtx_map *self, Mtx *const &key);
extern "C" void fn_1_31F54(__mtx_map *self, __iterator position); /* erase */
inline void __erase(__mtx_map &m, __mtx_iterator position) { fn_1_31F54(&m, position.cursor); }
/* Detaches `target`: leaves it at its current world placement and forgets it. */
extern "C" void fn_1_3177C(TrackNode *self, Mtx *target)
{
    __mtx_iterator end = self->attached.end();
    __mtx_iterator found = fn_1_319E4(&self->attached, target);
    if (found != end) {
        self->place(found->second, target);
        __erase(self->attached, found);
    }
}
class __done;
}
}
#pragma cplusplus reset

/* Reads the hook object's world matrix and position. */
void fn_1_3182C(M739TRACKNODE *n)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_31894 {
/* Hook update: reads the hook matrix of the named model object, then places every attached matrix. */
extern "C" void fn_1_31894(TrackNode *self)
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

SPRCACHE *fn_1_31968(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_31AE8(m, *q);
        }
        if (del > 0) {
            fn_1_1BACC(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_319E4 {
/* map<Mtx *, Mtx *>::find(key) */
extern "C" __iterator fn_1_319E4(__mtx_map *self, Mtx *const &key)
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

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */

/* This copy recurses into itself at the grandchildren; the helpers are its own (31F50 identity,
   326AC pair dtor, 31F48 returns m + 4, 32684 node free, 32680 / 3267C size and root bookkeeping). */
#define SPR_ERASE3R(c) \
    if ((c)->left != 0) { \
        fn_1_31AE8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_31AE8(m, (c)->right); \
    } \
    fn_1_31F50(m); \
    fn_1_326AC(m, &(c)->pair); \
    fn_1_32684(fn_1_31F48((u8 *)m), (c), 1);

#define SPR_ERASE2R(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3R(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3R(c) \
    } \
    fn_1_31F50(m); \
    fn_1_31F48((u8 *)m); \
    fn_1_1BACC(b);

#define SPR_ERASE1R(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2R(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2R(b) \
    } \
    fn_1_32680(m); \
    fn_1_3267C(&m->root); \
    fn_1_1BACC(a);

void fn_1_31AE8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_31F50(m);      fn_1_31F48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_31F50(m);      fn_1_31F48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_32680(m);      fn_1_3267C(&m->root);      fn_1_1BACC(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_31F50(m);      fn_1_31F48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_31AE8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_31AE8(m, (c)->right);      }      fn_1_326AC(fn_1_31F50(m), &(c)->pair);      fn_1_32684(fn_1_31F48((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_31F50(m);      fn_1_31F48((u8 *)((SPRCACHE *)m));      fn_1_1BACC(b);      }      fn_1_32680(m);      fn_1_3267C(&m->root);      fn_1_1BACC(a);
    }
    (void)n;
    fn_1_1BACC(n);
}

#pragma dont_inline off
void *fn_1_31F48(u8 *p)
{
    return p + 4;
}

void *fn_1_31F50(void *a) { return a; }

#pragma dont_inline on
/* map::erase(iterator). */

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_31F54 {
extern "C" void fn_1_27488(__node_base *removed, __node_base *root);
extern "C" void fn_1_31F54(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_27488(victim, self->root());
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
namespace __fn_1_32090 {
/* map<Mtx *, Mtx *>::insert(value) (keys compare as unsigned addresses): pair<iterator, inserted>. */
extern "C" const bool lbl_1_data_1668;
extern "C" const bool lbl_1_data_1669;
extern "C" __mtx_map::node *fn_1_3221C(__mtx_map *self, __mtx_map::node *parent, bool left, bool first, const __mtx_pair &value);
extern "C" pair<__iterator, bool> fn_1_32090(__mtx_map *self, const __mtx_pair &value)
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
        p = fn_1_3221C(self, static_cast<__mtx_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1668);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1669);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_321DC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
namespace __fn_1_3221C {
extern "C" char lbl_1_data_168D[];
extern "C" void fn_1_C168(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_16A7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_168D> __map_lbl_1_data_168D;
extern "C" __map_lbl_1_data_168D::node *fn_1_3221C(__map_lbl_1_data_168D *self, __map_lbl_1_data_168D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_16A7);
    }
    __map_lbl_1_data_168D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_C168(added, self->root());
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
static void M739StrDeallocate(void *p, u32 n)
{
    fn_1_1BACC(p);
}

/* The rep's destructor: frees the characters (capacity + terminator). */
static void M739StrRepDestroy(M739STRREP *r)
{
    M739StrDeallocate(r->data, r->cap + 1);
}

/* Shared string destructor: drops one reference, frees the buffer with the last one. */
M739STRING *fn_1_32384(M739STRING *s, s16 del)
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
                M739StrRepDestroy(r);
            }
            M739StrDeallocate(s->rep, 1);
        }
        if (del > 0) {
            fn_1_1BACC(s);
        }
    }
    return s;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_32460 {
extern "C" char lbl_1_data_166A[];
extern "C" u32 strlen(const char *s);
struct __char_traits {
    static u32 length(const char *s) { return strlen(s); }
};
extern "C" char lbl_1_data_168D[];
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
    __rep(u32 n) : capacity_(round(n)), refs_(1), data_(allocator<s8, lbl_1_data_168D>().allocate(capacity_.value + 1)) {}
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
extern "C" void fn_1_32508(__string *self, const char *first, const char *last, void *alloc, __forward_tag tag);
/* String constructor from a C string. */
extern "C" __string *fn_1_32460(__string *self, const char *s, void *alloc)
{
    self->rep = 0;
    u32 n = __char_traits::length(s);
    if (n > self->max_size() - 1) {
        __msl_error(lbl_1_data_166A);
    }
    fn_1_32508(self, s, s + n, alloc, __forward_tag());
    return self;
}
class __done;

/* basic_string::init(first, last): allocates the representation, copies the characters and terminates them. */
extern "C" void fn_1_32508(__string *self, const char *first, const char *last, void *alloc, __forward_tag tag)
{
    self->rep = allocator<__rep, lbl_1_data_168D>().allocate(1);
    u32 n = last - first;
    new (self->rep) __rep(n);
    __traits::copy(self->rep->data(), first, n);
    self->rep->size_ = n;
    __traits::assign(self->rep->data()[n], *(const s8 *)&lbl_1_data_168C);
}
class __done_32508;
}
}
#pragma cplusplus reset

void fn_1_3267C(void *a) { }

void fn_1_32680(void *a) { }

/* operator delete(allocator, ptr) forwarders. */

void fn_1_32684(void *unused, void *p, s32 n)
{
    fn_1_1BACC(p);
}

void fn_1_326AC(void *a, void *b) { }

#pragma dont_inline on
/* init_genrand. */

void fn_1_326B0(M739MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */

void fn_1_32724(M739MT *r, u32 *key, u32 len)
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
u32 fn_1_328E8(M739MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_B80[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_B80[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_B80[y & 1];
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

u32 fn_1_32A74(M739MT *r)
{
    return fn_1_328E8(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */

f32 fn_1_32C0C(M739MT *r)
{
    return fn_1_328E8(r) * 2.3283064e-10f;
}

/* genrand_real variants (float / double results from one or two tempered words). */

f32 fn_1_32DD0(M739MT *r)
{
    return fn_1_328E8(r) * 2.3283064e-10f;
}

f32 fn_1_32F94(M739MT *r)
{
    return (0.5f + fn_1_328E8(r)) * 2.3283064e-10f;
}

f64 fn_1_33168(M739MT *r)
{
    u32 a = fn_1_328E8(r) >> 5;
    u32 b = fn_1_328E8(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_334E0(M739MT *r)
{
    u32 v = fn_1_328E8(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
/* Char object ctor: slot, then the char motion wrapper. */

void *fn_1_336B0(void *p, s32 slot, s32 arg)
{
    fn_1_33770(CHROBJ, slot);
    fn_1_1E830(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void *fn_1_33718(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_1E9CC(&CHROBJ->ch, 0);
        if (del > 0) {
            fn_1_1BACC(p);
        }
    }
    return p;
}

void fn_1_33770(M739CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_33778(void *p)
{
    s32 pad;

    if ((u8)fn_1_33818((s32 *)p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

#pragma dont_inline off
/* GwPlayerConf accessors; p points at a player number. */

s32 fn_1_337E0(s32 *p)
{
    return GwPlayerConf[*p].charNo;
}

s32 fn_1_337FC(s32 *p)
{
    return GwPlayerConf[*p].grp;
}

s32 fn_1_33818(s32 *p)
{
    return GwPlayerConf[*p].iscom != 0;
}

s32 fn_1_33844(s32 *p)
{
    return GwPlayerConf[*p].dif;
}

#pragma dont_inline on
/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */

void fn_1_33860(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_16C8 != 0) {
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

s32 fn_1_33930(void)
{
    M739S16VEC v;
    M739S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M739S16VEC *pv;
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
    fn_1_34684(pv2, 4, &lbl_1_data_16CA);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_11AFC(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            fn_1_1BACC(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_BB8[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        fn_1_1BACC(old2);
    }
    return allOk;
}

M739VEC *fn_1_33AE8(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                void **const *p = &thisP->data;

                if (*p != 0) {
                    void ***q = &thisP->data;
                    void **d = *q;

                    fn_1_1BACC(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

M739VEC *fn_1_33B7C(M739VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            void **const *p = &thisP->data;

            if (*p != 0) {
                void ***q = &thisP->data;
                void **d = *q;

                fn_1_1BACC(d);
            }
        }
        if (del > 0) {
            fn_1_1BACC(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* Held buttons of the char object's pad (0 for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_33C08 {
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
extern "C" u16 HuPadBtn[4];
extern "C" s32 fn_1_33C08(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadBtn[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Newly pressed buttons of the char object's pad (0 for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_33CB8 {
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
extern "C" u16 HuPadBtnDown[4];
extern "C" s32 fn_1_33CB8(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadBtnDown[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Auto-repeat buttons of the char object's pad (0 for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_33D68 {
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
extern "C" u16 HuPadBtnRep[4];
extern "C" s32 fn_1_33D68(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadBtnRep[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Main stick X of the char object's pad (0.0f for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_33E18 {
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
extern "C" f32 HuPadStkXf[4];
extern "C" f32 fn_1_33E18(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadStkXf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Main stick Y of the char object's pad (0.0f for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_33EE0 {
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
extern "C" f32 fn_1_33EE0(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* C stick X of the char object's pad (0.0f for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_33FA8 {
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
extern "C" f32 fn_1_33FA8(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* C stick Y of the char object's pad (0.0f for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_34070 {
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
extern "C" f32 fn_1_34070(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* L trigger of the char object's pad (0.0f for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_34138 {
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
extern "C" f32 HuPadTrigLf[4];
extern "C" f32 fn_1_34138(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadTrigLf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* R trigger of the char object's pad (0.0f for a COM player). */
#pragma cplusplus on
namespace std {
namespace __fn_1_34200 {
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
extern "C" f32 HuPadTrigRf[4];
extern "C" f32 fn_1_34200(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadTrigRf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Stick direction of the char object's pad (0 for a COM player). */
u8 fn_1_342C8(M739CHROBJ *o)
{
    s32 pad;
    s32 idx;
    u8 v;
    s32 com;
    s32 tmp;

    com = GwPlayerConf[((M739CHROBJ *)o)->slot].iscom != 0;
    if ((u8)com) {
        idx = -1;
    } else {
        idx = GwPlayerConf[((M739CHROBJ *)o)->slot].padNo;
    }
    tmp = idx;
    pad = tmp;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}

/* Auto-repeat stick direction of the char object's pad (0 for a COM player). */
u8 fn_1_34374(M739CHROBJ *o)
{
    s32 pad;
    s32 idx;
    u8 v;
    s32 com;
    s32 tmp;

    com = GwPlayerConf[((M739CHROBJ *)o)->slot].iscom != 0;
    if ((u8)com) {
        idx = -1;
    } else {
        idx = GwPlayerConf[((M739CHROBJ *)o)->slot].padNo;
    }
    tmp = idx;
    pad = tmp;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[pad];
    }

    return v;
}

/* Newly pushed stick direction of the char object's pad (0 for a COM player). */
u8 fn_1_34420(M739CHROBJ *o)
{
    s32 pad;
    s32 idx;
    u8 v;
    s32 com;
    s32 tmp;

    com = GwPlayerConf[((M739CHROBJ *)o)->slot].iscom != 0;
    if ((u8)com) {
        idx = -1;
    } else {
        idx = GwPlayerConf[((M739CHROBJ *)o)->slot].padNo;
    }
    tmp = idx;
    pad = tmp;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[pad];
    }

    return v;
}

static s32 M783_ChrIsCom(M739CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M739CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_344CC(M739CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_34578(M739CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

/* Model height of the slot's character. */

f32 fn_1_34624(M739CHROBJ *o)
{
    s32 charNo = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(charNo);
}

void fn_1_34674(u8 v)
{
    lbl_1_data_16C8 = v;
}

/* vector<s16>(n, value) constructor. */

#pragma cplusplus on
namespace std {
namespace __fn_1_34684 {
extern "C" char lbl_1_data_16E1[];
extern "C" char lbl_1_data_16CC[];
extern "C" void fn_1_34684(__vector<u16, lbl_1_data_16E1> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_16CC);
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

/* Mersenne twister (seed 5489 in the static constructor below). */

void fn_1_34780(u32 seed)
{
    fn_1_326B0((struct M739MT_s *)lbl_1_bss_2E0, seed);
}

#pragma dont_inline on
u32 fn_1_347B0(void)
{
    return fn_1_32A74((struct M739MT_s *)lbl_1_bss_2E0);
}
#pragma dont_inline off

#pragma dont_inline on
/* Random int in [0, n) from the shared MT (0 when n is 0). */

s32 fn_1_347D8(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_32A74((struct M739MT_s *)lbl_1_bss_2E0) % n;
    }
    return r;
}

#pragma dont_inline off
#pragma dont_inline on
f32 fn_1_34834(void)
{
    return fn_1_334E0((struct M739MT_s *)lbl_1_bss_2E0);
}
#pragma dont_inline off

#pragma dont_inline on
/* Random double in [0,1) scaled by x. */

f32 fn_1_3485C(f32 x)
{
    return x * fn_1_33168((struct M739MT_s *)lbl_1_bss_2E0);
}

/* Random float in [a, b). */

f32 fn_1_34894(f32 a, f32 b)
{
    return a + (b - a) * fn_1_32C0C((struct M739MT_s *)lbl_1_bss_2E0);
}

#pragma dont_inline off
void fn_1_348E4(void)
{
    fn_1_326B0((struct M739MT_s *)lbl_1_bss_2E0, 5489);
}
