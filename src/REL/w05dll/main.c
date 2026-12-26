/* w05dll: board module for MBObjectSetup board 4 (data dir 0xF5xxxx). Foundation job: split,
 * prototypes and data declarations only. Tiny functions and ObjectSetup are written here; the
 * rest are prototypes. Data object names are the dtk names (lbl_1_<section>_<addr>) until a later
 * job names them. */
#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/board/main.h"
#include "game/board/masu.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/camera.h"
#include "game/board/window.h"
#include "game/board/coin.h"
#include "game/board/effect.h"
#include "game/board/status.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/charman.h"
#include "game/board/math.h"
#include "game/board/audio.h"
#include "game/board/opening.h"
#include "game/gamemes.h"


extern OSTick OSGetTick(void);
BOOL MBPlayerMoveFlagTeamCheck2(int playerNo);
void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);
s16 MBPlayerGrpStarGet(int grpNo);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
void MBPlayerMotionSpeedSet(int playerNo, float speed);
void MBPlayerMotionTimeSet(int playerNo, float time);
void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
BOOL MBPlayerMoveFlagCheck(int playerNo);
s16 MBPlayerGrpCoinGet(int grpNo);
extern void MBCapsuleFuncSet(int capsuleNo, const void *funcTbl);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
void MBPlayerPosSetV(int playerNo, HuVecF *pos);
float MBPlayerRotYGet(int playerNo);
void MBPlayerRotYSet(int playerNo, float rotY);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern void MBWipeDissolveFadeOut(void);
extern void MBPlayerDispSet(int playerNo, BOOL dispF);
void MBWipeDissolveFadeIn(void);
BOOL MBKillCheck(void);
s32 MBPlayerGrpFindPlayer(s32 grp, s32 idx);
int MBPlayerGrpFind(int grp);
s8 MBPadStkX(int playerNo);
s8 MBPadStkY(int playerNo);
void *MBMalloc(int size);
extern void *memset(void *dst, int val, u32 n);
void GXGetVtxDescv(GXVtxDescList *list);
int sprintf(); /* unprototyped in the original: no crclr before the call */
void MBWipeFadeOut(void);
extern BOOL MBPlayerPlayerCheck(int playerNo);
void MBWipeFadeIn(void);
s16 MBPlayerOtherGet(int playerNo);
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
u32 MBPlayerNameMesGet(int playerNo);
u32 MBPlayerTagNameMesGet(int tagNo);
MBMODELID MBPlayerModelGet(int playerNo);
BOOL MBPlayerStopWait(int playerNo);
int MBBoardDataNumGet(int dataNum);
void MBWalkNumDispSet(int playerNo, BOOL dispF);
void MBScrollExec(int playerNo, BOOL mapF);
int MBPlayerMotionCreate(int playerNo, int dataNum);
int MBPlayerMotionKill(int playerNo, int motNo);
void MBTamagoEnableSet(BOOL enableF);
void MBPlayerCmdMoveToVPush(int playerNo, int type, int time, HuVecF *pos);
void MBPlayerGrpCoinSet(int grp, int coin);
void MBWipeWhiteFadeIn(void);
void MBPlayerGrpStarSet(int grp, int star);
void MBPlayerCmdProcCreate(int playerNo);
void MBPlayerCmdProcStart(int playerNo);
void MBPlayerCmdProcWait(int playerNo);
void MBPlayerCmdEnd(int playerNo);
void MBPlayerCmdCallPush(int playerNo, void *func, s32 arg1, s32 arg2);
void MBPlayerPosFixCorner(s32 masuId, s16 *playerNo, HuVecF *out);
void MBWipeSpecialFadeInCreate(int type, int time);
void MBWipeSpecialFadeOutCreate(int type, int time);
extern void MBScrollInit(int dataNum);
int MBCapsuleColCreate(int dataNum);
BOOL MBPadBtnADownOther(int playerNo);
BOOL MBPadBtnAOther(int playerNo);
u16 MBPadBtnRep(int padNo);
u16 MBPadBtnDown(int playerNo);
void MBComChoiceLeftSet(void);
void MBComChoiceUpSet(void);
void MBComChoiceDownSet(void);
BOOL MBPlayerMotionEndCheck(int playerNo);
int MBWipeSpecialStatGet(void);
extern void MBWipeSpecialCreate(int a, int b, int c);
extern void MBWipeFadeInMain(s32 time);
extern void MBShopModelHookInit(int dataNum, void (*hook)(int modelId));
extern void MBKoopaTimeCameraSet(const HuVecF *pos, const HuVecF *rot, float zoom);
extern void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBScrollCapsuleHookSet(void (*hook)(s32 enable));
extern void MBMapViewHookSet(void (*hook)(s32 enable));
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);
extern int MBPlayerGrpFindOther(int playerNo);
extern int MBPlayerStarGet(int playerNo);
void MBPlayerStarSet(int playerNo, int star);
extern void MBSingleWin(int playerNo);
extern void MBPlayerPosSet(int playerNo, float x, float y, float z);
extern void MBPlayerCmdWaitPush(int playerNo, int time);
extern void MBPlayerCmdMasuJumpPush(int playerNo, int motNo, int time, int masuId);

/* Per-player sprite group set with its scale-in/out processes (fn_1_6C1C .. fn_1_7020). */
typedef struct W05PlayerGrp_s {
    /* 0x00 */ s16 grp[4];
    /* 0x08 */ s32 rank[4];
    /* 0x18 */ s32 area;
    /* 0x1C */ HUPROCESS *animProc;
    /* 0x20 */ HUPROCESS *subProc;
} W05PLAYERGRP;

/* One sprite group with its scale process (fn_1_72C8 .. fn_1_74C8). */
typedef struct W05Grp_s {
    /* 0x00 */ s16 grp;
    /* 0x04 */ HUPROCESS *animProc;
} W05GRP;

static inline s32 W05PlayerOwnerGet(s32 playerNo)
{
    return GwPlayer[playerNo].ownerNo;
}

static inline s32 W05PlayerGrpGet(s32 playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline s32 W05GrpPlayerGet(s32 grp)
{
    return MBPlayerGrpFindPlayer(grp, 0);
}

static inline s32 W05GrpOwnerGet(s32 grp)
{
    return GwPlayer[W05GrpPlayerGet(grp)].ownerNo;
}

static inline BOOL W05PartyFGet(void)
{
    BOOL partyF = GwSystem.partyF;

    return partyF;
}

/* Grid cell coordinate. */
typedef struct W05CellPos_s {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
} W05CELLPOS;

/* Row of up to two counter models on a W05OBJ (fn_1_109F0). */
typedef struct W05ObjRow_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ MBMODELID model[2];
    /* 0x08 */ HuVecF pos;
    /* 0x14 */ HuVecF vel;
    /* 0x20 */ s32 landF;
} W05OBJROW;

/* Board object with a position and a world matrix (fn_1_106C0). */
typedef struct W05Obj_s {
    /* 0x00 */ s32 tilt;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ MBMODELID baseModel;
    /* 0x12 */ MBMODELID model;
    /* 0x14 */ MBMODELID subModel[2];
    /* 0x18 */ HuVecF subPos[2];
    /* 0x30 */ MBMODELID rowModel;
    /* 0x34 */ W05OBJROW rows[2];
    /* 0x7C */ Quaternion quat;
    /* 0x8C */ HuVecF angVel;
    /* 0x98 */ Mtx mtx;
} W05OBJ;

/* Curve speed callback; unprototyped as in MP6 w01Dll, so a constant float argument is passed as a double. */
typedef f32 (*W05CurveEval)();

/* Prototyped two-argument speed callback of the second integrator family. */
typedef f32 (*W05SpeedFn)(s32, s32, f32);

/* Forward declarations (address order). */
void fn_1_D4(void);
void fn_1_578(void);
void fn_1_5B8(void);
void fn_1_808(void);
void fn_1_BCC(OMOBJ *obj);
s32 fn_1_DAC(s32 playerNo, s16 masuId);
s32 fn_1_E30(s32 playerNo, s16 masuId);
s32 fn_1_F34(s32 playerNo, s16 masuId);
void fn_1_FCC(void);
void fn_1_FD0(void);
void fn_1_FD4(void);
void fn_1_FF4(void);
void fn_1_1020(void);
void fn_1_1084(void);
void fn_1_1088(void);
void fn_1_108C(s32 arg);
void fn_1_112C(s32 arg);
void fn_1_1154(s16 modelId);
void fn_1_11D8(void);
void fn_1_1234(void);
void fn_1_1278(void (*func)(s32, s32), s32 arg0, s32 arg1);
void fn_1_12A0(s32 arg0, s32 arg1);
void fn_1_1448(s32 angle, s32 frames);
void fn_1_15A0(void);
void fn_1_15C4(void);
void fn_1_1604(s32 arg, f32 time);
void fn_1_1658(f32 arg0, f32 arg1);
MBMODELID fn_1_16B0(void);
void fn_1_16FC(void);
void fn_1_1928(void);
u32 fn_1_19FC(struct W05DlRec_s *src, void **out);
void fn_1_1B8C(HuVecF *pos, s32 type);
void fn_1_1D7C(s32 type, HSF_OBJECT *obj);
void fn_1_2820(struct W05DlRec_s *rec);
void fn_1_29AC(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_2EE0(s32 arg);
void fn_1_2EF0(void);
void fn_1_3538(void);
void fn_1_3698(s16 area);
void fn_1_3780(void);
u32 fn_1_398C(u32 dataNum);
void fn_1_3A18(s32 playerNo, s16 masuId);
void fn_1_49C8(s32 area, s32 oldGrp, s32 newGrp);
s32 fn_1_4D28(s32 playerNo, s32 area);
f32 fn_1_51FC(void);
f32 fn_1_52BC(s32 playerNo, s32 area);
s16 fn_1_549C(s32 playerNo, s32 *values);
void fn_1_5544(s32 area, s32 *rank);
s32 fn_1_5634(s16 masuId);
s32 fn_1_56B4(s32 rank);
void fn_1_5714(s32 playerNo, s16 masuId);
s32 fn_1_63F8(s32 playerNo, s32 area);
W05PLAYERGRP *fn_1_64A4(s32 area);
void fn_1_6C1C(W05PLAYERGRP *work);
void fn_1_6C84(void);
void fn_1_6D70(void);
void fn_1_6EA8(void);
BOOL fn_1_7020(W05PLAYERGRP *work);
W05GRP *fn_1_7038(BOOL partyF, BOOL topF);
void fn_1_72C8(W05GRP *work);
void fn_1_7330(void);
void fn_1_73F0(void);
BOOL fn_1_74C8(W05GRP *work);
BOOL fn_1_74E0(s32 area, s32 playerNo);
s32 fn_1_756C(s32 playerNo, s32 area, s32 target);
void fn_1_8778(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_8B64(void);
void fn_1_8C60(s16 area, BOOL dispF);
void fn_1_8CAC(BOOL dispF);
f32 fn_1_8D10(s16 area, HuVecF *pos);
void fn_1_8F24(s32 arg1);
void fn_1_93A8(s32 arg1);
void fn_1_95C4(s32 arg);
void fn_1_9620(void);
void fn_1_9998(void);
void fn_1_99EC(void);
void fn_1_9C68(void);
void fn_1_9C6C(s32 playerNo, s16 masuId);
void fn_1_9E54(void);
void fn_1_A044(void);
void fn_1_A1C4(void);
void fn_1_A1C8(s32 playerNo, s16 masuId);
void fn_1_B054(s32 playerNo, HuVecF *pts, s32 frames);
void fn_1_B1E0(s32 playerNo, s32 hookNo);
void fn_1_B9E4(void);
void fn_1_BB28(void);
void fn_1_BB2C(void);
void fn_1_BB9C(void);
void fn_1_BDD0(void);
void fn_1_C11C(s32 playerNo, s16 masuId);
void fn_1_C4B0(s32 playerNo);
void fn_1_D0C0(void);
void fn_1_D1C8(s32 idx);
void fn_1_D7AC(s32 idx, f32 *stk);
void fn_1_DD58(void);
void fn_1_DDE4(s32 idx);
void fn_1_E0EC(s32 idx);
void fn_1_E930(W05CELLPOS *start, W05CELLPOS *out);
void fn_1_EC34(W05CELLPOS *out);
void fn_1_ED14(void);
s32 fn_1_ED58(void);
void fn_1_F03C(void);
s32 fn_1_F080(void);
void fn_1_F4D8(void);
void fn_1_F850(void);
void fn_1_F8D4(HU3DMODEL *model, Mtx *mtx);
u32 fn_1_FC18(void **out);
void fn_1_FE60(void);
void fn_1_103FC(s32 arg);
void fn_1_1040C(void);
void fn_1_106BC(void);
void fn_1_106C0(W05OBJ *obj, s32 side, HuVecF *out);
void fn_1_10758(void);
extern void fn_800A7FB0(const Quaternion *src, Quaternion *dst); /* PSQUATNormalize */
void fn_1_109F0(void);
void fn_1_10BC8(void);
void fn_1_10EA4(s32 playerNo, s16 masuId);
void fn_1_11338(s32 playerNo, HuVecF *volatile dest, volatile s32 frames);
void fn_1_1153C(s32 playerNo, HuVecF *volatile dest, volatile s32 frames);
void fn_1_1174C(void);
void fn_1_11B60(void);
void fn_1_11BE4(s32 no);
u32 fn_1_12074(void **out);
void fn_1_12248(HU3DMODEL *model, Mtx *mtx);
void fn_1_1246C(s32 playerNo, s16 masuId);
void fn_1_127E0(s32 playerNo);
void fn_1_13A04(void);
void fn_1_13C60(s32 no);
f32 fn_1_14440(HuVecF *pts, s32 n, f32 t);
f32 fn_1_1462C(W05SpeedFn fn, s32 arg1, s32 arg2, f32 x0, f32 x1, f32 target, s32 maxStep);
void fn_1_147BC(s32 no);
BOOL fn_1_14D3C(struct W05Collector_s *col);
void fn_1_15354(void);
void fn_1_15498(s32 no);
void fn_1_1552C(void);
void fn_1_1563C(void);
MBMODELID fn_1_15640(void);
MBMODELID fn_1_15688(void);
void fn_1_156D0(s16 masuId);
void fn_1_15804(MBMODELID model, s16 *masuId, s32 num, s32 frames);
void fn_1_15B70(void);
void fn_1_16360(void);
void fn_1_171E4(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_175F0(void);
s32 fn_1_17B68(void);
void fn_1_18808(void);
void fn_1_18BF8(MBMODELID model, HuVecF *pts, s32 num, s32 area, s32 frames);
void fn_1_19234(s32 area);
void fn_1_1E38C(void);
void fn_1_1E3B8(void);
void fn_1_203A8(void);
f32 fn_1_203AC(s16 area, HuVecF *pos);
void fn_1_205C0(MBMODELID model, HuVecF *pts, s32 num, s32 area, s32 frames);
void fn_1_20BFC(s32 area, s32 *rank);
void fn_1_20D20(s16 area);
s32 fn_1_20DC0(s32 playerNo, s32 area, s32 coin);

/* Distance to height step of an area mound (fn_1_8D10). */
typedef struct W05HeightStep_s {
    /* 0x00 */ f32 dist;
    /* 0x04 */ f32 height;
} W05HEIGHTSTEP;

/* Wave mesh vertex buffer drawn by fn_1_12248. */
typedef struct W05Wave_s {
    /* 0x000 */ HuVecF base;
    /* 0x00C */ HuVecF vtx[30]; /* 15 cross sections of two vertices */
    /* 0x174 */ HuVecF ctrl[3]; /* Hermite control points; [1] is the spring-driven middle */
    /* 0x198 */ HuVecF accel; /* of ctrl[1] */
    /* 0x1A4 */ HuVecF vel; /* of ctrl[1] */
} W05WAVE;

#define W05_RANDF() (3.7252903e-9f * (float)(u32)MBRandMod(0x10000000))

/* Spark particle record spawned by fn_1_1B8C. */
typedef struct W05Spark_s {
    /* 0x00 */ u8 type;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ f32 rotY;
    /* 0x14 */ f32 speed;
    /* 0x18 */ f32 scale;
    /* 0x1C */ f32 alpha;
} W05SPARK;

/* Hook model set (fn_1_A044). */
typedef struct W05HookObj_s {
    /* 0x00 */ MBMODELID model;
    /* 0x02 */ MBMODELID markModel;
    /* 0x04 */ s16 masuId[3];
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ HuVecF hookPos;
    /* 0x18 */ MBMODELID effModel;
    /* 0x1A */ u8 unk1A[2];
} W05HOOKOBJ;

/* Player sorted by GwPlayer.level in the coin equalize event (fn_1_15B70). */
typedef struct W05LevelSort_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 level;
} W05LEVELSORT;

/* .rodata objects (dtk names; sizes from the symbol table). */
/* 0x10 */ const f32 lbl_1_rodata_10;
/* 0x18 */ const f64 lbl_1_rodata_18;
/* 0x20 */ const f64 lbl_1_rodata_20;
/* 0x28 */ const f64 lbl_1_rodata_28;
/* 0x30 */ const f32 lbl_1_rodata_30;
/* 0x34 */ const f32 lbl_1_rodata_34;
/* 0x38 */ const f32 lbl_1_rodata_38;
/* 0x3C */ const f32 lbl_1_rodata_3C;
/* 0x40 */ const f64 lbl_1_rodata_40;
/* 0x48 */ const f32 lbl_1_rodata_48;
/* 0x4C */ const f32 lbl_1_rodata_4C;
/* 0x50 */ const f64 lbl_1_rodata_50;
/* 0x58 */ const f32 lbl_1_rodata_58;
/* 0x5C */ const f32 lbl_1_rodata_5C;
/* 0x60 */ const f32 lbl_1_rodata_60;
/* 0x64 */ const f32 lbl_1_rodata_64;
/* 0x68 */ const f32 lbl_1_rodata_68;
/* 0x6C */ const f32 lbl_1_rodata_6C;
/* 0x70 */ const f32 lbl_1_rodata_70;
/* 0x74 */ const f32 lbl_1_rodata_74;
/* 0x78 */ const f32 lbl_1_rodata_78;
/* 0x80 */ const f64 lbl_1_rodata_80;
/* 0x88 */ const f32 lbl_1_rodata_88;
/* 0x90 */ const f64 lbl_1_rodata_90;
/* 0x98 */ const f32 lbl_1_rodata_98;
/* 0xA0 */ const f64 lbl_1_rodata_A0;
/* 0xA8 */ const f32 lbl_1_rodata_A8;
/* 0xB0 */ const f64 lbl_1_rodata_B0;
/* 0xB8 */ const u8 lbl_1_rodata_B8[96];
/* 0x118 */ const HuVecF lbl_1_rodata_118 = {0.0f, 0.0f, -1.0f}; /* seesaw tilt axis */
/* 0x124 */ const HuVecF lbl_1_rodata_124 = {0.0f, 0.0f, 1.0f}; /* seesaw tilt axis (side 0) */
/* 0x130 */ const u8 lbl_1_rodata_130[16];
/* 0x140 */ const s32 lbl_1_rodata_140[3] = {20, 30, 50}; /* numbers shown in the fn_1_808 intro */
/* 0x14C */ const u32 lbl_1_rodata_14C[2] = {0xF50026, 0};
/* 0x154 */ const s32 lbl_1_rodata_154[2] = {0, -1};
/* 0x15C */ const HuVecF lbl_1_rodata_15C = {-50.0f, 0.0f, 0.0f};
/* 0x168 */ const HuVecF lbl_1_rodata_168 = {0.0f, 0.0f, 1400.0f};
/* 0x174 */ const HuVecF lbl_1_rodata_174 = {-38.0f, 0.0f, 0.0f};
/* 0x180 */ const HuVecF lbl_1_rodata_180 = {-0.29f, 192.1f, -163.49f};
/* 0x18C */ const HuVecF lbl_1_rodata_18C = {-18.0f, 0.0f, 0.0f};
/* 0x198 */ const HuVecF lbl_1_rodata_198 = {0.0f, 2621.72f, 2710.37f};
/* 0x1A4 */ const f32 lbl_1_rodata_1A4;
/* 0x1A8 */ const f32 lbl_1_rodata_1A8;
/* 0x1AC */ const f32 lbl_1_rodata_1AC;
/* 0x1B0 */ const f32 lbl_1_rodata_1B0;
/* 0x1B4 */ const f32 lbl_1_rodata_1B4;
/* 0x1B8 */ const HuVecF lbl_1_rodata_1B8 = { -20.0f, 0.0f, 0.0f };
/* 0x1C4 */ const HuVecF lbl_1_rodata_1C4 = { 0.0f, 500.0f, 0.0f };
/* 0x1D0 */ const f32 lbl_1_rodata_1D0;
/* 0x1D4 */ const f32 lbl_1_rodata_1D4;
/* 0x1D8 */ const HuVecF lbl_1_rodata_1D8 = { -20.0f, 0.0f, 0.0f };
/* 0x1E4 */ const HuVecF lbl_1_rodata_1E4 = { 0.0f, 500.0f, 0.0f };
/* 0x1F0 */ const f32 lbl_1_rodata_1F0;
/* 0x1F4 */ const f32 lbl_1_rodata_1F4;
/* 0x1F8 */ const f32 lbl_1_rodata_1F8;
/* 0x1FC */ const f32 lbl_1_rodata_1FC;
/* 0x200 */ const f32 lbl_1_rodata_200;
/* 0x204 */ const f32 lbl_1_rodata_204;
/* 0x208 */ const int lbl_1_rodata_208[] = {0x160022, 0x160023, 0x160024, 0x160025, 0x160026, 0x160027, 0x160028, -1};
/* 0x228 */ const f32 lbl_1_rodata_228[16][2] = {
    {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 0.25f}, {0.0f, 0.25f}, {0.0f, 0.25f}, {1.0f, 0.25f}, {1.0f, 0.5f}, {0.0f, 0.5f},
    {0.0f, 0.5f}, {1.0f, 0.5f}, {1.0f, 0.75f}, {0.0f, 0.75f}, {0.0f, 0.75f}, {1.0f, 0.75f}, {1.0f, 1.0f}, {0.0f, 1.0f},
};
/* 0x2A8 */ const s32 lbl_1_rodata_2A8[1] = {0x00F50029};
/* 0x2AC */ const f32 lbl_1_rodata_2AC;
/* 0x2B0 */ const f32 lbl_1_rodata_2B0;
/* 0x2B4 */ const f32 lbl_1_rodata_2B4;
/* 0x2B8 */ const f32 lbl_1_rodata_2B8;
/* 0x2BC */ /* Spark tint per triangle row: [object type][row][column] (row/column = 3 * barycentric). */
const u8 lbl_1_rodata_2BC[15][3][3] = {
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 0, 0, 0 }, { 1, 1, 1 }, { 3, 3, 3 } },
    { { 1, 1, 1 }, { 2, 2, 2 }, { 0, 0, 0 } },
    { { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 } },
    { { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 2 } },
    { { 3, 3, 3 }, { 2, 2, 2 }, { 1, 1, 1 } },
    { { 3, 3, 3 }, { 2, 2, 2 }, { 1, 1, 1 } },
    { { 3, 3, 3 }, { 2, 2, 2 }, { 1, 1, 1 } },
    { { 3, 3, 3 }, { 2, 2, 2 }, { 1, 1, 1 } },
    { { 3, 3, 3 }, { 2, 2, 2 }, { 1, 1, 1 } },
};
/* 0x344 */ const f32 lbl_1_rodata_344;
/* 0x348 */ const f32 lbl_1_rodata_348;
/* 0x34C */ const f32 lbl_1_rodata_34C;
/* 0x350 */ const f32 lbl_1_rodata_350;
/* 0x354 */ const HuVecF lbl_1_rodata_354[4] = {
    { -30.0000019f, 120.000008f, 0.0f },
    { 30.0000019f, 120.000008f, 0.0f },
    { 30.0000019f, 0.0f, 0.0f },
    { -30.0000019f, 0.0f, 0.0f },
};
/* 0x388 */ const f64 lbl_1_rodata_388;
/* 0x390 */ const s32 lbl_1_rodata_390[7] = {0, 1, 0, 0, 1, 0, 2}; /* W05AREA.type per area */
/* 0x3AC */ const s32 lbl_1_rodata_3AC[3] = {0x00F50006, 0x00F50007, 0x00F50008}; /* area model per type */
/* 0x3B8 */ const s32 lbl_1_rodata_3B8[3] = {0x00F50052, 0x00F50053, 0x00F50054}; /* neutral flag model per type (not in party mode) */
/* 0x3C4 */ const s32 lbl_1_rodata_3C4[3] = {0x00F50020, 0x00F50021, 0x00F50022}; /* model hooked to the area model's "hook" */
/* 0x3D0 */ const s32 lbl_1_rodata_3D0[16] = { /* sign anims, solo mode: [0] none, [charNo + 1], [13..15] neutral per type */
    0x00F5002E, 0x00F5002F, 0x00F50030, 0x00F50031, 0x00F50033, 0x00F50035, 0x00F50032, 0x00F50036,
    0x00F50037, 0x00F50039, 0x00F50038, 0x00F50034, 0x00F5003A, 0x00F5003F, 0x00F50040, 0x00F50041,
};
/* 0x410 */ const s32 lbl_1_rodata_410[5] = {0x00F5002E, 0x00F5003B, 0x00F5003C, 0x00F5003D, 0x00F5003E}; /* sign anims, team mode: [0] none, [owner + 1] */
/* 0x424 */ const s32 lbl_1_rodata_424[3] = {1, 2, 3}; /* W05AREA.weight per type */
/* 0x430 */ const s32 lbl_1_rodata_430[10] = {0x00F50042, 0x00F50043, 0x00F50044, 0x00F50045, 0x00F50046, 0x00F50047, 0x00F50048, 0x00F50055, 0x00F50049, 0x00F5004A};
/* 0x458 */ const f32 lbl_1_rodata_458;
/* Data number remap pair (fn_1_398C). */
typedef struct W05DataRemap_s {
    /* 0x00 */ u32 from;
    /* 0x04 */ u32 to;
} W05DATAREMAP;
/* 0x45C */ const W05DATAREMAP lbl_1_rodata_45C[] = {
    {0x170000, 0x17000B}, {0x170001, 0x17000C}, {0x170002, 0x17000D}, {0x170003, 0x17000E}, {0x170004, 0x17000F},
    {0x170006, 0x170010}, {0x170007, 0x170011}, {0x170008, 0x170012}, {0x170009, 0x170013}, {0x17000A, 0x170014}, {0, 0}
};
/* 0x4B4, 0x4C4: fn_1_3A18's addNum[4] / sign[4] initializers (all zero) */
/* 0x4D4 */ const HuVecF lbl_1_rodata_4D4 = {-20.0f, 0.0f, 0.0f}; /* area bid camera rotation */
/* 0x4E0 */ const f32 lbl_1_rodata_4E0;
/* 0x4E4 */ const f32 lbl_1_rodata_4E4;
/* 0x4E8 */ const f32 lbl_1_rodata_4E8;
/* 0x4EC */ const f32 lbl_1_rodata_4EC;
/* 0x4F0 */ const f32 lbl_1_rodata_4F0;
/* 0x4F4 */ const f32 lbl_1_rodata_4F4[4] = {0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f}; /* COM bid skill per comDif */
/* 0x504 */ const f32 lbl_1_rodata_504[] = {1.0f, 2.0f / 3.0f, 1.0f / 3.0f, 0.0f};
/* 0x514 */ const HuVecF lbl_1_rodata_514 = {-20.0f, 0.0f, 0.0f}; /* area buy camera rotation (fn_1_5714) */
/* 0x520 */ const f32 lbl_1_rodata_520;
/* 0x524 */ const f32 lbl_1_rodata_524;
/* 0x528 */ const f32 lbl_1_rodata_528;
/* 0x52C */ const f32 lbl_1_rodata_52C;
/* 0x530 */ const f32 lbl_1_rodata_530;
/* 0x534 */ const f32 lbl_1_rodata_534;
/* 0x538 */ const f32 lbl_1_rodata_538;
/* 0x53C */ const f32 lbl_1_rodata_53C;
/* 0x540 */ const f32 lbl_1_rodata_540;
/* 0x544 */ const f32 lbl_1_rodata_544;
/* 0x548 */ const f32 lbl_1_rodata_548;
/* 0x54C */ const s32 lbl_1_rodata_54C[3] = {2, 0, 1}; /* bid arrow sprite banks */
/* 0x558 */ const HuVec2f lbl_1_rodata_558[3] = {{-64.0f, 0.0f}, {-0.0f, -32.0f}, {-0.0f, 32.0f}}; /* bid arrow positions */
/* 0x570 */ const f32 lbl_1_rodata_570;
/* 0x574 */ const f32 lbl_1_rodata_574;
/* 0x578 */ const f32 lbl_1_rodata_578;
/* 0x57C */ const f32 lbl_1_rodata_57C;
/* 0x580 */ const f32 lbl_1_rodata_580;
/* 0x584 */ const f32 lbl_1_rodata_584;
/* 0x588 */ const f32 lbl_1_rodata_588;
/* 0x58C */ const GXColor lbl_1_rodata_58C[3] = {{255, 255, 128, 255}, {255, 128, 255, 255}, {128, 255, 255, 255}};
/* 0x598 */ const f32 lbl_1_rodata_598;
/* 0x59C */ const f32 lbl_1_rodata_59C;
/* 0x5A0 */ const f32 lbl_1_rodata_5A0;
/* 0x5A4 */ const f32 lbl_1_rodata_5A4;
/* 0x5A8 */ const f32 lbl_1_rodata_5A8;
/* 0x5AC */ const W05HEIGHTSTEP lbl_1_rodata_5AC[3] = {{480.0f, 123.0f}, {540.0f, 61.5f}, {600.0f, 0.0f}};
/* 0x5C4 */ const W05HEIGHTSTEP lbl_1_rodata_5C4[3] = {{576.0f, 148.0f}, {648.0f, 76.0f}, {720.0f, 0.0f}};
/* 0x5DC */ const f32 lbl_1_rodata_5DC;
/* 0x5E0 */ const f32 lbl_1_rodata_5E0;
/* 0x5E4 */ const s32 lbl_1_rodata_5E4[12] = {0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1}; /* gate side */
/* 0x614 */ const s32 lbl_1_rodata_614[12] = {0, 0, 1, 1, 2, 2, 0, 0, 1, 1, 2, 2}; /* gate no */
/* 0x644 */ const s32 lbl_1_rodata_644[2] = {0xF5000B, 0xF5000C}; /* gate model per side */
/* 0x64C */ const f32 lbl_1_rodata_64C;
/* 0x650 */ const f32 lbl_1_rodata_650;
/* 0x654 */ const f32 lbl_1_rodata_654;
/* 0x658 */ const f32 lbl_1_rodata_658;
/* 0x65C */ const f32 lbl_1_rodata_65C;
/* 0x660 */ const f32 lbl_1_rodata_660;
/* 0x664 */ const f32 lbl_1_rodata_664;
/* 0x668 */ const int lbl_1_rodata_668[5] = {0xF50018, 0xF50025, 0, 0x42C80000, 0};
/* 0x67C */ const f32 lbl_1_rodata_67C;
/* 0x680 */ const f32 lbl_1_rodata_680;
/* 0x684 */ const f32 lbl_1_rodata_684;
/* 0x688 */ const s32 lbl_1_rodata_688[3] = {14, 13, 14}; /* lbl_1_data_5C8 point counts */
/* 0x694 */ const f32 lbl_1_rodata_694;
/* 0x698 */ const f32 lbl_1_rodata_698;
/* 0x69C */ const f32 lbl_1_rodata_69C;
/* 0x6A0 */ const int lbl_1_rodata_6A0[] = {0xF50014, 0xF50015, -1};
/* 0x6AC */ const f32 lbl_1_rodata_6AC;
/* 0x6B0 */ const f32 lbl_1_rodata_6B0;
/* 0x6B4 */ const f32 lbl_1_rodata_6B4;
/* 0x6B8 */ const f32 lbl_1_rodata_6B8;
/* 0x6BC */ const W05CELLPOS lbl_1_rodata_6BC[4] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}}; /* grid neighbour steps */
/* 0x6DC */ const f32 lbl_1_rodata_6DC;
/* 0x6E0 */ const HuVecF lbl_1_rodata_6E0 = { -50.0f, 0.0f, 0.0f };
/* 0x6EC */ const HuVecF lbl_1_rodata_6EC = { 0.0f, 0.0f, -150.0f };
/* 0x6F8 */ const f32 lbl_1_rodata_6F8;
/* 0x6FC */ const f32 lbl_1_rodata_6FC;
/* 0x700 */ const HuVecF lbl_1_rodata_700 = { -35.0f, 0.0f, 0.0f };
/* 0x70C */ const HuVecF lbl_1_rodata_70C = { 0.0f, 100.0f, 0.0f };
/* 0x718 */ const f32 lbl_1_rodata_718;
/* 0x71C */ const f32 lbl_1_rodata_71C;
/* 0x720 */ const f32 lbl_1_rodata_720;
/* 0x724 */ const W05CELLPOS lbl_1_rodata_724[4] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}}; /* grid neighbour steps */
/* 0x744 */ const f32 lbl_1_rodata_744;
/* 0x748 */ const f32 lbl_1_rodata_748;
/* 0x74C */ const f32 lbl_1_rodata_74C;
/* 0x750 */ const f32 lbl_1_rodata_750;
/* 0x754 */ const f32 lbl_1_rodata_754;
/* 0x758 */ const f32 lbl_1_rodata_758;
/* 0x760 */ const f64 lbl_1_rodata_760;
/* 0x768 */ const f64 lbl_1_rodata_768;
/* 0x770 */ const f32 lbl_1_rodata_770;
/* 0x774 */ const W05CELLPOS lbl_1_rodata_774[8] = {{-1, -1}, {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}}; /* 8-neighbour steps */
/* 0x7B4 */ const f32 lbl_1_rodata_7B4;
/* 0x7B8 */ const f32 lbl_1_rodata_7B8;
/* 0x7BC */ const f32 lbl_1_rodata_7BC;
/* 0x7C0 */ const f32 lbl_1_rodata_7C0;
/* 0x7C4 */ const f32 lbl_1_rodata_7C4;
/* 0x7C8 */ const f32 lbl_1_rodata_7C8;
/* 0x7CC */ const f32 lbl_1_rodata_7CC;
/* 0x7D0 */ const f32 lbl_1_rodata_7D0;
/* 0x7D4 */ const f32 lbl_1_rodata_7D4;
/* 0x7D8 */ const f32 lbl_1_rodata_7D8;
/* 0x7DC */ const f32 lbl_1_rodata_7DC;
/* 0x7E0 */ const f32 lbl_1_rodata_7E0;
/* 0x7E4 */ const f32 lbl_1_rodata_7E4;
/* 0x7E8 */ const f32 lbl_1_rodata_7E8;
/* 0x7EC */ const f32 lbl_1_rodata_7EC;
/* 0x7F0 */ const f64 lbl_1_rodata_7F0;
/* 0x7F8 */ const f32 lbl_1_rodata_7F8;
/* 0x800 */ const f64 lbl_1_rodata_800;
/* 0x808 */ const f64 lbl_1_rodata_808;
/* 0x810 */ const HuVecF lbl_1_rodata_810[2] = {{-350.0f, 0.0f, 0.0f}, {350.0f, 0.0f, 0.0f}};
/* 0x828 */ const f32 lbl_1_rodata_828;
/* 0x82C */ const f32 lbl_1_rodata_82C;
/* 0x830 */ const f32 lbl_1_rodata_830;
/* 0x838 */ const f64 lbl_1_rodata_838;
/* 0x840 */ const f32 lbl_1_rodata_840;
/* 0x844 */ const f32 lbl_1_rodata_844;
/* 0x848 */ const f32 lbl_1_rodata_848;
/* 0x84C */ const s32 lbl_1_rodata_84C[1] = {0xF50050}; /* wave texture */
/* 0x850 */ const struct { s32 from; s32 to; } lbl_1_rodata_850[2] = {{2, 1}, {1, 0}}; /* wave end points (lbl_1_bss_18 indices) */
/* 0x860 */ const f32 lbl_1_rodata_860;
/* 0x864 */ const f32 lbl_1_rodata_864;
/* 0x868 */ const f32 lbl_1_rodata_868;
/* 0x86C */ const f32 lbl_1_rodata_86C;
/* 0x870 */ const HuVecF lbl_1_rodata_870 = {-10.0f, 0.0f, 0.0f};
/* 0x87C */ const HuVecF lbl_1_rodata_87C = {400.0f, 500.0f, 0.0f};
/* 0x888 */ const HuVecF lbl_1_rodata_888 = {-35.0f, 0.0f, 0.0f};
/* 0x894 */ const HuVecF lbl_1_rodata_894 = {0.0f, 100.0f, 0.0f};
/* 0x8A0 */ const HuVecF lbl_1_rodata_8A0 = {-15.0f, 0.0f, 0.0f}; /* wave event result camera rot */
/* 0x8AC */ const HuVecF lbl_1_rodata_8AC = {0.0f, -150.0f, 0.0f}; /* wave event result camera offset */
/* 0x8B8 */ const s32 lbl_1_rodata_8B8[2] = {0xB00008, 0xB00009}; /* collector jump / land motions */
/* Wave event coin types (shuffled; 0 coin, 1 coin bag worth 5) and two unused offsets. */
/* 0x8C0 */ const struct {
    /* 0x00 */ s32 type[12];
    /* 0x30 */ HuVecF ofs[2];
} lbl_1_rodata_8C0 = {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1}, {{350.0f, 0.0f, 0.0f}, {-350.0f, 0.0f, 0.0f}}};
/* 0x908 */ const f32 lbl_1_rodata_908;
/* 0x90C */ const f32 lbl_1_rodata_90C;
/* 0x910 */ const f64 lbl_1_rodata_910;
/* 0x918 */ const f32 lbl_1_rodata_918;
/* 0x91C */ const f32 lbl_1_rodata_91C;
/* 0x920 */ const f32 lbl_1_rodata_920;
/* 0x924 */ const f32 lbl_1_rodata_924;
/* 0x928 */ const f32 lbl_1_rodata_928;
/* 0x92C */ const f32 lbl_1_rodata_92C[5] = {0.0f, -200.0f, 0.0f, 900.0f, 800.0f};
/* 0x940 */ const f32 lbl_1_rodata_940;
/* 0x944 */ const s32 lbl_1_rodata_944[4] = {2400, 1500, 1000, 0}; /* COM jump threshold by comDif */
/* 0x954 */ const f32 lbl_1_rodata_954;
/* 0x958 */ const f32 lbl_1_rodata_958;
/* COM jump timing (fn_1_14D3C). */
typedef struct W05JumpParam_s {
    /* 0x0 */ s32 frames;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 vel;
} W05JUMPPARAM;
/* 0x95C */ const W05JUMPPARAM lbl_1_rodata_95C = {60, 2260.6274f, 3174.4182f};
/* 0x968 */ const s32 lbl_1_rodata_968[4] = {30, 20, 10, 1};
/* 0x978 */ const s32 lbl_1_rodata_978[4] = {4, 3, 2, 1};
/* 0x988 */ const f32 lbl_1_rodata_988;
/* 0x98C */ const f32 lbl_1_rodata_98C;
/* 0x990 */ const f32 lbl_1_rodata_990;
/* 0x994 */ const f32 lbl_1_rodata_994;
/* 0x998 */ const int lbl_1_rodata_998[] = {0x140002, 0x140003, 0x140004, 0x140009, 0x14000B, 0x14000C, 0x140012, 0x140014, 0x14001D, -1};
/* 0x9C0 */ const HuVecF lbl_1_rodata_9C0 = {-15.0f, 0.0f, 0.0f};
/* 0x9CC */ const HuVecF lbl_1_rodata_9CC = {0.0f, 100.0f, 100.0f};
/* 0x9D8 */ const HuVecF lbl_1_rodata_9D8 = {-15.0f, 0.0f, 0.0f};
/* 0x9E4 */ const HuVecF lbl_1_rodata_9E4 = {0.0f, 100.0f, 100.0f};
/* 0x9F0 */ const HuVecF lbl_1_rodata_9F0 = {-35.0f, 0.0f, 0.0f};
/* 0x9FC */ const s32 lbl_1_rodata_9FC[3] = {0xF5001C, 0xF5001D, 0xF5001E}; /* crushed area model per W05AREA.type */
/* 0xA08 */ const f32 lbl_1_rodata_A08;
/* 0xA0C */ const f32 lbl_1_rodata_A0C;
/* 0xA10 */ const HuVecF lbl_1_rodata_A10 = {-15.0f, 0.0f, 0.0f};
/* 0xA1C */ const HuVecF lbl_1_rodata_A1C = {0.0f, 100.0f, 100.0f};
/* 0xA28 */ const f64 lbl_1_rodata_A28;
/* 0xA30 */ const f64 lbl_1_rodata_A30;
/* 0xA38 */ const HuVecF lbl_1_rodata_A38 = {-20.0f, 0.0f, 0.0f};
/* 0xA44 */ const HuVecF lbl_1_rodata_A44 = {0.0f, 100.0f, 100.0f};
/* 0xA50 */ const f32 lbl_1_rodata_A50[7] = {1600.0f, 3000.0f, 1600.0f, 1600.0f, 2400.0f, 1600.0f, 2400.0f}; /* camera zoom per area */
/* 0xA6C */ const s32 lbl_1_rodata_A6C[7] = {1, 0, 1, 1, 0, 1, 0}; /* area has the side path (fn_1_18808 helper) */
/* 0xA88 */ const f32 lbl_1_rodata_A88;
/* 0xA8C */ const f32 lbl_1_rodata_A8C;
/* 0xA90 */ const f32 lbl_1_rodata_A90;
/* 0xA94 */ const f32 lbl_1_rodata_A94;
/* 0xA98 */ const HuVecF lbl_1_rodata_A98 = { -15.0f, 0.0f, 0.0f };
/* 0xAA4 */ const HuVecF lbl_1_rodata_AA4 = { 0.0f, 100.0f, 100.0f };
/* 0xAB0 */ const f32 lbl_1_rodata_AB0;
/* 0xAB8 */ const f64 lbl_1_rodata_AB8;
/* 0xAC0 */ const f64 lbl_1_rodata_AC0;
/* 0xAC8 */ const f64 lbl_1_rodata_AC8;
/* 0xAD0 */ const f32 lbl_1_rodata_AD0;
/* 0xAD4 */ const f32 lbl_1_rodata_AD4;
/* 0xAD8 */ const f32 lbl_1_rodata_AD8;
/* 0xADC */ const f32 lbl_1_rodata_ADC;
/* 0xAE0 */ const f64 lbl_1_rodata_AE0;
/* 0xAE8 */ const f32 lbl_1_rodata_AE8;
/* 0xAEC */ const f32 lbl_1_rodata_AEC;
/* 0xAF0 */ const f64 lbl_1_rodata_AF0;
/* 0xAF8 */ const f32 lbl_1_rodata_AF8;
/* 0xAFC */ const f32 lbl_1_rodata_AFC;
/* 0xB00 */ const f32 lbl_1_rodata_B00;
/* 0xB04 */ const f32 lbl_1_rodata_B04;
/* 0xB08 */ const f32 lbl_1_rodata_B08;
/* 0xB0C */ const f32 lbl_1_rodata_B0C;
/* 0xB10 */ const f32 lbl_1_rodata_B10;
/* 0xB14 */ const f32 lbl_1_rodata_B14;
/* 0xB18 */ const f32 lbl_1_rodata_B18;
/* 0xB20 */ const f64 lbl_1_rodata_B20;
/* 0xB28 */ const f32 lbl_1_rodata_B28;
/* 0xB30 */ const f64 lbl_1_rodata_B30;
/* 0xB38 */ const f32 lbl_1_rodata_B38;
/* 0xB40 */ const f64 lbl_1_rodata_B40;
/* 0xB48 */ const f32 lbl_1_rodata_B48;
/* 0xB50 */ const f64 lbl_1_rodata_B50;
/* 0xB58 */ const u8 lbl_1_rodata_B58[136];
/* 0xBE0 */ const f32 lbl_1_rodata_BE0;
/* 0xBE4 */ const f32 lbl_1_rodata_BE4;
/* 0xBE8 */ const f32 lbl_1_rodata_BE8;
/* 0xBEC */ const f32 lbl_1_rodata_BEC;
/* 0xBF0 */ const f32 lbl_1_rodata_BF0;
/* 0xBF4 */ const f32 lbl_1_rodata_BF4;
/* 0xBF8 */ const f32 lbl_1_rodata_BF8;
/* 0xBFC */ const f32 lbl_1_rodata_BFC;
/* 0xC00 */ const f32 lbl_1_rodata_C00;
/* 0xC04 */ const f32 lbl_1_rodata_C04;
/* 0xC08 */ const f32 lbl_1_rodata_C08;
/* 0xC0C */ const f32 lbl_1_rodata_C0C;
/* 0xC10 */ const f32 lbl_1_rodata_C10;
/* 0xC14 */ const f32 lbl_1_rodata_C14;
/* 0xC18 */ const f32 lbl_1_rodata_C18;
/* 0xC20 */ const f64 lbl_1_rodata_C20;
/* 0xC28 */ const f32 lbl_1_rodata_C28;
/* 0xC2C */ const f32 lbl_1_rodata_C2C;
/* 0xC30 */ const f32 lbl_1_rodata_C30;
/* 0xC38 */ const f64 lbl_1_rodata_C38;
/* 0xC40 */ const f64 lbl_1_rodata_C40;
/* 0xC48 */ const f32 lbl_1_rodata_C48;
/* 0xC4C */ const f32 lbl_1_rodata_C4C;
/* 0xC50 */ const f32 lbl_1_rodata_C50;
/* 0xC54 */ const f32 lbl_1_rodata_C54;
/* 0xC58 */ const W05HEIGHTSTEP lbl_1_rodata_C58[3] = {{480.0f, 123.0f}, {540.0f, 61.5f}, {600.0f, 0.0f}};
/* 0xC70 */ const W05HEIGHTSTEP lbl_1_rodata_C70[3] = {{576.0f, 148.0f}, {648.0f, 76.0f}, {720.0f, 0.0f}};
/* 0xC88 */ const f32 lbl_1_rodata_C88;
/* 0xC8C */ const f32 lbl_1_rodata_C8C;
/* 0xC90 */ const f32 lbl_1_rodata_C90;
/* 0xC94 */ const f32 lbl_1_rodata_C94;
/* 0xC98 */ const f32 lbl_1_rodata_C98;
/* 0xC9C */ const f32 lbl_1_rodata_C9C;
/* 0xCA0 */ const f32 lbl_1_rodata_CA0;
/* 0xCA4 */ const f32 lbl_1_rodata_CA4;
/* 0xCA8 */ const f64 lbl_1_rodata_CA8[3];

/* .data objects (dtk names; sizes from the symbol table). */
/* 0x0 */ HuVecF lbl_1_data_0[14] = { /* fn_1_B1E0 flight path 0 */
    {4900.0f, -440.0f, -2240.0f},
    {4900.0f, 1570.0f, -2240.0f},
    {4900.0f, 3580.0f, -2240.0f},
    {4848.264f, 3958.144f, -2181.07f},
    {2909.795f, 4217.592f, -1423.3f},
    {1799.629f, 3208.895f, 28.05f},
    {-691.5f, 3260.683f, -750.37f},
    {-2220.398f, 3743.076f, 801.24f},
    {-3036.378f, 2365.955f, -159.68f},
    {-4396.491f, 1753.94f, 1766.75f},
    {-5700.0f, 2400.0f, 1200.0f},
    {-6299.202f, 1441.75f, 1070.44f},
    {-6330.0f, 890.0f, 1130.0f},
    {-6360.798f, 338.25f, 1189.55f},
};
/* 0xA8 */ HuVecF lbl_1_data_A8[13] = { /* fn_1_B1E0 flight path 1 */
    {4900.0f, -440.0f, -2240.0f},
    {4900.0f, 1570.0f, -2240.0f},
    {4900.0f, 3580.0f, -2240.0f},
    {4848.264f, 3958.144f, -2181.07f},
    {2909.795f, 4217.592f, -1423.3f},
    {1799.629f, 3208.895f, 28.05f},
    {-691.5f, 3260.683f, -750.37f},
    {-2220.398f, 3743.076f, 801.24f},
    {-1636.378f, 2565.955f, 1640.31f},
    {-196.491f, 2953.94f, 2866.75f},
    {1090.798f, 1531.75f, 1680.44f},
    {1090.0f, 980.0f, 1740.0f},
    {1089.202f, 428.25f, 1799.55f},
};
/* 0x144 */ HuVecF lbl_1_data_144[14] = { /* fn_1_B1E0 flight path 2 */
    {4900.0f, -440.0f, -2240.0f},
    {4900.0f, 1570.0f, -2240.0f},
    {4900.0f, 3580.0f, -2240.0f},
    {4848.264f, 3958.144f, -2181.07f},
    {2909.795f, 4217.592f, -1423.3f},
    {1799.629f, 3208.895f, 28.05f},
    {-691.5f, 3260.683f, -750.37f},
    {-2220.398f, 3743.076f, 801.24f},
    {-1436.378f, 2765.955f, 1940.31f},
    {1103.509f, 1753.94f, 3766.75f},
    {4200.0f, 2000.0f, 2600.0f},
    {5140.798f, 941.75f, 3490.44f},
    {5140.0f, 390.0f, 3550.0f},
    {5139.202f, -161.75f, 3609.55f},
};
/* 0x1EC */ u32 lbl_1_data_1EC[] = {0x00000000, 0x00000000, 0x3F1CC471, 0x3F13CD3A, 0x00000000, 0xBE5105EB, 0xBE93CD3A, 0x3F000000, 0xBE5105EB, 0xBE93CD3A, 0xBF000000, 0xBE5105EB};
/* 0x21C */ u32 lbl_1_data_21C[] = {0, 2, 1, 0, 3, 2, 0, 1, 3, 1, 2, 3};
/* 0x24C */ HuVecF lbl_1_data_24C[6] = {{0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}; /* octahedron vertices */
/* 0x294 */ s32 lbl_1_data_294[24] = {0, 5, 2, 0, 4, 5, 0, 3, 4, 0, 2, 3, 1, 2, 5, 1, 5, 4, 1, 4, 3, 1, 3, 2}; /* octahedron triangles */
/* 0x2F4 */ struct { void (*func)(void); s32 weight; } lbl_1_data_2F4[3] = {{fn_1_16360, 100}, {fn_1_175F0, 100}, {NULL, 0}};
/* 0x30C */ char *lbl_1_data_30C[] = {NULL};
/* 0x310 */ char lbl_1_data_310[] = "%d";
/* 0x313 */ char lbl_1_data_313[] = "sw011";
/* 0x319 */ char lbl_1_data_319[] = "sw012";
/* 0x31F */ char lbl_1_data_31F[] = "sw013";
/* 0x325 */ char lbl_1_data_325[] = "sw014";
/* 0x32B */ char lbl_1_data_32B[] = "sw015";
/* 0x331 */ char lbl_1_data_331[] = "sw016";
/* 0x337 */ char lbl_1_data_337[] = "sw017";
/* 0x33D */ char lbl_1_data_33D[] = "sw02";
/* 0x342 */ char lbl_1_data_342[] = "sw03";
/* 0x347 */ char lbl_1_data_347[] = "sw04";
/* 0x34C */ char lbl_1_data_34C[] = "sw051";
/* 0x352 */ char lbl_1_data_352[] = "sw052";
/* 0x358 */ char lbl_1_data_358[] = "sw053";
/* 0x35E */ char lbl_1_data_35E[] = "sw054";
/* 0x364 */ char lbl_1_data_364[8] = "sw055";
/* 0x36C */ char *lbl_1_data_36C[15] = {
    lbl_1_data_313, lbl_1_data_319, lbl_1_data_31F, lbl_1_data_325, lbl_1_data_32B, lbl_1_data_331, lbl_1_data_337, lbl_1_data_33D, lbl_1_data_342, lbl_1_data_347, lbl_1_data_34C, lbl_1_data_352, lbl_1_data_358, lbl_1_data_35E, lbl_1_data_364,
};
/* 0x3A8 */ char lbl_1_data_3A8[] = "bed tulipCnt = %d\n";
/* 0x3BB */ char lbl_1_data_3BB[] = "tulip displaylist size = %x\n";
/* 0x3D8 */ s32 lbl_1_data_3D8[] = {100, 10, 1};
/* 0x3E4 */ char lbl_1_data_3E4[] = "fuusya1";
/* 0x3EC */ char lbl_1_data_3EC[] = "fuusya2";
/* 0x3F4 */ char lbl_1_data_3F4[] = "fuusya3";
/* 0x3FC */ char lbl_1_data_3FC[] = "fuusya4";
/* 0x404 */ char lbl_1_data_404[] = "fuusya5";
/* 0x40C */ char lbl_1_data_40C[] = "fuusya6";
/* 0x414 */ char lbl_1_data_414[] = "fuusya7";
/* 0x41C */ char *lbl_1_data_41C[7] = {lbl_1_data_3E4, lbl_1_data_3EC, lbl_1_data_3F4, lbl_1_data_3FC, lbl_1_data_404, lbl_1_data_40C, lbl_1_data_414}; /* area model hook (fuusya1..7) */
/* 0x438 */ char lbl_1_data_438[] = "kanban1";
/* 0x440 */ char lbl_1_data_440[] = "kanban2";
/* 0x448 */ char lbl_1_data_448[] = "kanban3";
/* 0x450 */ char lbl_1_data_450[] = "kanban4";
/* 0x458 */ char lbl_1_data_458[] = "kanban5";
/* 0x460 */ char lbl_1_data_460[] = "kanban6";
/* 0x468 */ char lbl_1_data_468[] = "kanban7";
/* 0x470 */ char *lbl_1_data_470[7] = {lbl_1_data_438, lbl_1_data_440, lbl_1_data_448, lbl_1_data_450, lbl_1_data_458, lbl_1_data_460, lbl_1_data_468}; /* area sign hook (kanban1..7) */
/* 0x48C */ char lbl_1_data_48C[] = "hook";
/* 0x491 */ char lbl_1_data_491[] = "hook1";
/* 0x497 */ char lbl_1_data_497[] = "hook2";
/* 0x49D */ char lbl_1_data_49D[] = "hook3";
/* 0x4A3 */ char lbl_1_data_4A3[] = "hook4";
/* 0x4A9 */ char lbl_1_data_4A9[] = "hook5";
/* 0x4AF */ char lbl_1_data_4AF[] = "s3_wm_a1";
/* 0x4B8 */ char lbl_1_data_4B8[] = "s3_wm_a2";
/* 0x4C4 */ s32 lbl_1_data_4C4[3] = {13, 14, 15};
/* 0x4D0 */ s32 lbl_1_data_4D0[3] = {13, 14, 15}; /* neutral sign anim per area type (lbl_1_bss_2060 index) */
/* 0x4DC */ char lbl_1_data_4DC[] = "force pay\n";
/* 0x4E7 */ char lbl_1_data_4E7[] = "savings %d  receive %d\n";
/* 0x4FF */ char lbl_1_data_4FF[] = "coin %d\n";
/* 0x508 */ char lbl_1_data_508[] = "bunki_a01";
/* 0x512 */ char lbl_1_data_512[] = "bunki_a02";
/* 0x51C */ char lbl_1_data_51C[] = "bunki_a03";
/* 0x526 */ char lbl_1_data_526[] = "bunki_a04";
/* 0x530 */ char lbl_1_data_530[] = "bunki_a05";
/* 0x53A */ char lbl_1_data_53A[] = "bunki_a06";
/* 0x544 */ char lbl_1_data_544[] = "bunki_b01";
/* 0x54E */ char lbl_1_data_54E[] = "bunki_b02";
/* 0x558 */ char lbl_1_data_558[] = "bunki_b03";
/* 0x562 */ char lbl_1_data_562[] = "bunki_b04";
/* 0x56C */ char lbl_1_data_56C[] = "bunki_b05";
/* 0x576 */ char lbl_1_data_576[] = "bunki_b06";
/* 0x580 */ char *lbl_1_data_580[12] = {
    lbl_1_data_508, lbl_1_data_512, lbl_1_data_51C, lbl_1_data_526, lbl_1_data_530, lbl_1_data_53A,
    lbl_1_data_544, lbl_1_data_54E, lbl_1_data_558, lbl_1_data_562, lbl_1_data_56C, lbl_1_data_576,
}; /* gate hook object names */
/* 0x5B0 */ char lbl_1_data_5B0[] = "bunki";
/* 0x5B6 */ char lbl_1_data_5B6[] = "para (%d : %d)\n"; /* COM hook debug report (fn_1_A1C8) */
/* 0x5C8 */ HuVecF *lbl_1_data_5C8[3] = {lbl_1_data_0, lbl_1_data_A8, lbl_1_data_144}; /* flight path per hook masu */
/* 0x5D4 */ s32 lbl_1_data_5D4[4] = {0xF5002A, 0xF5002B, 0xF5002C, 0xF5002D}; /* petal textures */
/* 0x5E4 */ char lbl_1_data_5E4[8] = "siso01";
/* 0x5EC */ char *lbl_1_data_5EC = lbl_1_data_5E4; /* seesaw hook object */
/* 0x5F0 */ char *lbl_1_data_5F0[3] = {lbl_1_data_49D, lbl_1_data_4A3, lbl_1_data_4A9}; /* hook3..hook5 */
/* 0x5FC */ char lbl_1_data_5FC[16] = "DLSize = %d\n";
/* 0x60C */ char *lbl_1_data_60C[] = {lbl_1_data_491, lbl_1_data_497};
/* 0x614 */ int lbl_1_data_614[] = {0x110001, 0x110008, 0x110005, 0x110010, 0x110006, 0x110011, 0x11000A, 0x11000B, -1};
/* 0x638 */ HuVec2f lbl_1_data_638[8][2] = { /* status panel slide: [0] shown, [1] moved */
    {{-80.0f, 75.2f}, {96.0f, 75.2f}},
    {{-80.0f, 163.2f}, {96.0f, 163.2f}},
    {{-80.0f, 251.2f}, {96.0f, 251.2f}},
    {{-80.0f, 339.2f}, {96.0f, 339.2f}},
};
/* 0x6B8 */ GXColor lbl_1_data_6B8 = {255, 255, 255, 128};
/* 0x6BC */ char lbl_1_data_6BC[] = "steal fuusya no %d\n";
/* 0x6D0 */ char lbl_1_data_6D0[] = "%d ";
/* 0x6D4 */ char lbl_1_data_6D4[] = "\nstealMax = %d\n";
/* 0x6E4 */ u32 lbl_1_data_6E4[] = {0x00000000, 0x45992000, 0xC3DC0000, 0xC50C0000, 0x45992000, 0x44C44000, 0xC50C0000, 0x45992000, 0x455FC000, 0xC50C0000, 0x4597821D, 0x4577624E, 0xC508511F, 0x4535DCB8, 0x4583CCBC, 0xC4B1E99A, 0x44E0F421, 0x45488E52, 0x41E06666, 0xC42CE000, 0x454BCAEE, 0xC43B97AE, 0xC50AC65E, 0x4569F137, 0x44484F5C, 0xC53DC60C, 0x4513DF48, 0xC31FAE14, 0xC58963EE, 0x44DB3E14, 0x44DCD800, 0xC5B22000, 0x45160000, 0x44960000, 0xC5C4D99E, 0x44B43800, 0x4485CE14, 0xC5C5D000, 0x445E8000, 0x448D4000, 0xC5C6C662, 0x43A92000, 0x4494B19A, 0x45992000, 0xC3DC0000, 0xC50C0000, 0x45992000, 0x44C44000, 0xC50C0000, 0x45992000, 0x455FC000, 0xC50C0000, 0x4597821D, 0x4577624E, 0xC508511F, 0x4535DCB8, 0x4583CCBC, 0xC4B1E99A, 0x44E0F421, 0x45488E52, 0x41E06666, 0xC42CE000, 0x454BCAEE, 0xC43B97AE, 0xC50AC65E, 0x4569F137, 0x44484F5C, 0xC4CC8C19, 0x45205F48, 0x44CD09EC, 0xC3447DB2, 0x45389F0A, 0x45332C00, 0x44885989, 0x44BF7800, 0x44D20E14, 0x44884000, 0x44750000, 0x44D98000, 0x44882677, 0x43D62000, 0x44E0F19A, 0x45992000, 0xC3DC0000, 0xC50C0000, 0x45992000, 0x44C44000, 0xC50C0000, 0x45992000, 0x455FC000, 0xC50C0000, 0x4597821D, 0x4577624E, 0xC508511F, 0x4535DCB8, 0x4583CCBC, 0xC4B1E99A, 0x44E0F421, 0x45488E52, 0x41E06666, 0xC42CE000, 0x454BCAEE, 0xC43B97AE, 0xC50AC65E, 0x4569F137, 0x44484F5C, 0xC4B38C19, 0x452CDF48, 0x44F289EC, 0x4489F04A, 0x44DB3E14, 0x456B6C00, 0x45834000, 0x44FA0000, 0x45228000, 0x45A0A662, 0x446B7000, 0x455A270A, 0x45A0A000, 0x43C30000, 0x455DE000, 0x45A0999E, 0xC321C000, 0x456198CD}; /* unreferenced: pad word, then 41 HuVecF path points (three routes) */
/* 0x8D4 */ u32 lbl_1_data_8D4[] = {0x00000000, 0x00000000, 0x3F1CC471, 0x3F13CD3A, 0x00000000, 0xBE5105EB, 0xBE93CD3A, 0x3F000000, 0xBE5105EB, 0xBE93CD3A, 0xBF000000, 0xBE5105EB};
/* 0x904 */ u32 lbl_1_data_904[] = {0, 2, 1, 0, 3, 2, 0, 1, 3, 1, 2, 3};
/* 0x934 */ HuVecF lbl_1_data_934[6] = {{0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}; /* octahedron vertices */
/* 0x97C */ s32 lbl_1_data_97C[24] = {0, 5, 2, 0, 4, 5, 0, 3, 4, 0, 2, 3, 1, 2, 5, 1, 5, 4, 1, 4, 3, 1, 3, 2}; /* octahedron triangles */
/* 0x9DC */ void *lbl_1_data_9DC[] = {fn_1_1E3B8, fn_1_203A8, NULL, NULL, (void *)1, (void *)1, (void *)0x130000, NULL}; /* MBCapsuleFuncSet(0x10) table */
/* 0x9FC */ u32 lbl_1_data_9FC[] = {0x13000E, 0x13000F, 0x130011, 0x130012, 0x130013, 0x130014, 0x130015, 0x130016, 0xFFFFFFFF}; /* fn_1_1E3B8 digger motions */
/* 0xA20 */ char lbl_1_data_A20[] = "itemhook_R";
/* 0xA2B */ char lbl_1_data_A2B[] = "%d";
/* 0xA2E */ char lbl_1_data_A2E[] = "%d\n";
/* 0xA32 */ char lbl_1_data_A32[] = "savings %d  receive %d\n";
/* 0xA4A */ char lbl_1_data_A4A[] = "coin %d\n";

/* .bss objects (dtk names; sizes from the symbol table). */
/* Event model pair (fn_1_1552C). */
typedef struct W05EvtModel_s {
    /* 0x00 */ MBMODELID model;
    /* 0x02 */ MBMODELID hookModel;
} W05EVTMODEL;
/* 0x0 */ W05EVTMODEL lbl_1_bss_0;
/* 0x4 */ u32 lbl_1_bss_4;
/* 0x8 */ void *lbl_1_bss_8;
/* 0xC */ ANIMDATA *lbl_1_bss_C[1];
/* 0x10 */ s16 lbl_1_bss_10;
/* 0x14 */ s32 lbl_1_bss_14;
/* 0x18 */ HuVecF lbl_1_bss_18[3]; /* hook3..hook5 positions */
/* 0x3C */ s32 lbl_1_bss_3C;
/* 0x40 */ HuVecF lbl_1_bss_40[4]; /* hook2 position and three points off it */
/* 0x70 */ HuVecF lbl_1_bss_70; /* hook1 position */
/* 0x7C */ s16 lbl_1_bss_7C;
/* Coin/item object (12 entries, fn_1_15498). */
typedef struct W05CoinObj_s {
    /* 0x00 */ u8 activeF : 1;
    /* 0x00 */ u8 takenF : 1;
    /* 0x00 */ u8 moveF : 1; /* set with activeF when it starts its swing, cleared at the end */
    /* 0x00 */ u8 unk00_3 : 5;
    /* 0x04 */ s32 type;
    /* 0x08 */ HuVecF hangPos; /* hook point on the path, the coin swings below it */
    /* 0x14 */ HuVecF vel; /* fly-off velocity once taken */
    /* 0x20 */ HuVecF pos;
    /* 0x2C */ MBMODELID hookModel; /* rope model 0xF50012, swings with the coin */
    /* 0x2E */ s16 coinId;
    /* 0x30 */ MBMODELID model;
    /* 0x32 */ u8 unk32[2];
    /* 0x34 */ f32 swing; /* pendulum angle (radians, about Z) */
    /* 0x38 */ f32 swingVel;
    /* 0x3C */ s16 time;
    /* 0x3E */ u8 unk3E[2];
    /* 0x40 */ HuVecF path[4]; /* Hermite control points, lbl_1_bss_40 with random heights */
    /* 0x70 */ s32 arrive[2]; /* frame it reaches each collector side */
    /* 0x78 */ f32 landY[2];
} W05COINOBJ;
/* 0x80 */ W05COINOBJ lbl_1_bss_80[12];
/* Coin collector (one per playing player, fn_1_15354). */
typedef struct W05Collector_s {
    union {
        struct {
            /* 0x00 */ u8 activeF : 1;
            /* 0x00 */ u8 releaseF : 1; /* A released during the rise (fn_1_147BC) */
            /* 0x00 */ u8 jumpF : 1;
            /* 0x00 */ u8 unk00_3 : 5;
        };
        /* 0x00 */ u8 flags;
    };
    /* 0x04 */ s32 playerNo;
    /* 0x08 */ s16 state;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ s32 side;
    /* 0x10 */ s16 timer;
    /* 0x12 */ s16 timerMax;
    /* 0x14 */ s16 mot[2]; /* player motions 0xB00008 (jump), 0xB00009 (land), made by fn_1_127E0 */
    /* 0x18 */ s32 coin;
    /* 0x1C */ s32 num;
    /* 0x20 */ HuVecF pos;
    /* 0x2C */ HuVecF accel;
    /* 0x38 */ HuVecF vel;
    /* 0x44 */ s32 target; /* COM: coin it waits for, -1 for none */
    /* 0x48 */ s32 wait; /* COM: frames until it jumps */
} W05COLLECTOR;
/* 0x680 */ W05COLLECTOR lbl_1_bss_680[2];
/* 0x718 */ W05WAVE lbl_1_bss_718[2];
/* 0xA78 */ W05OBJ lbl_1_bss_A78;
/* 0xB40 */ u32 lbl_1_bss_B40; /* petal display list size */
/* 0xB44 */ void *lbl_1_bss_B44; /* petal display list */
/* 0xB48 */ s16 lbl_1_bss_B48;
/* 0xB4C */ ANIMDATA *lbl_1_bss_B4C[4];
/* Falling petal particle (64 entries; MP6 w01Dll snow particle plus a Y spin). */
typedef struct W05Petal_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ HuVecF vel;
    /* 0x18 */ f32 angle;
    /* 0x1C */ f32 angleSpeed;
    /* 0x20 */ f32 scale;
    /* 0x24 */ s32 textureNo;
    /* 0x28 */ f32 rotY;
    /* 0x2C */ f32 rotYSpeed;
} W05PETAL;
/* 0xB5C */ W05PETAL lbl_1_bss_B5C[64];
/* 0x175C */ s32 lbl_1_bss_175C;
/* 0x1760 */ HUPROCESS *lbl_1_bss_1760;
/* Grid cell (12x12, fn_1_DD58). */
typedef struct W05Cell_s {
    /* 0x00 */ s32 search; /* scratch BFS step count of fn_1_E930 */
    /* 0x04 */ s8 state; /* 0 free, -1 outside the round field */
    /* 0x05 */ s8 dist; /* BFS step count from cell (1, 6), filled by fn_1_BDD0 */
    /* 0x06 */ u8 unk06[2];
} W05CELL;
/* 0x1764 */ W05CELL lbl_1_bss_1764[12][12];
/* 0x1BE4 */ s32 lbl_1_bss_1BE4;
/* 0x1BE8 */ s32 lbl_1_bss_1BE8;
/* 0x1BEC */ s32 lbl_1_bss_1BEC;
/* 0x1BF0 */ s32 lbl_1_bss_1BF0;
/* Prop seen from a COM player: its cell and BFS step count (fn_1_D7AC). */
typedef struct W05PropTarget_s {
    /* 0x00 */ s8 dist;
    /* 0x04 */ W05CELLPOS cell;
} W05PROPTARGET;
/* Player placement during the grid event (fn_1_D0C0). */
typedef struct W05PlayerPlace_s {
    /* 0x00 */ u8 activeF : 1;
    /* 0x00 */ u8 unk00_1 : 7;
    /* 0x01 */ u8 unk01[3];
    /* 0x04 */ s32 comF; /* slot index set by fn_1_C4B0 (1 = partner); COM aims at the second-best prop when set */
    /* 0x08 */ s32 playerNo;
    /* 0x0C */ s16 unk0C; /* cleared by fn_1_C4B0, never read */
    /* 0x0E */ u8 unk0E[2];
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ HuVecF vel;
    /* 0x28 */ f32 rotY;
    /* 0x2C */ u8 unk2C[4];
} W05PLAYERPLACE;
/* 0x1BF4 */ W05PLAYERPLACE lbl_1_bss_1BF4[2];
/* Grid prop model (10 entries, fn_1_D0C0). */
typedef struct W05Prop_s {
    union {
        struct {
            /* 0x00 */ u8 activeF : 1;
            /* 0x00 */ u8 moveF : 1;
            /* 0x00 */ u8 unk00_2 : 6;
        };
        /* 0x00 */ u8 flags;
    };
    /* 0x01 */ u8 unk01;
    /* 0x02 */ MBMODELID model;
    /* 0x04 */ s16 state; /* -1 unused */
    /* 0x06 */ u8 unk06[2];
    /* 0x08 */ HuVecF pos;
    /* 0x14 */ f32 rotY;
    /* 0x18 */ W05CELLPOS target; /* -1 when none */
    /* 0x20 */ s32 wait; /* state 0: frames before entering, -1 once entering */
    /* 0x24 */ s16 time;
    /* 0x26 */ s16 maxTime;
} W05PROP;
/* 0x1C54 */ W05PROP lbl_1_bss_1C54[10];
/* 0x1DE4 */ HuVecF lbl_1_bss_1DE4;
/* 0x1DF0 */ MBMODELID lbl_1_bss_1DF0;
/* 0x1DF4 */ W05HOOKOBJ lbl_1_bss_1DF4;
/* Gate (12 entries in pairs, fn_1_9C6C). */
typedef struct W05Gate_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 group;
    /* 0x08 */ s32 side;
    /* 0x0C */ MBMODELID model;
    /* 0x0E */ s16 masuId;
    /* 0x10 */ f32 height;
    /* 0x14 */ f32 vel;
    /* 0x18 */ s32 onF;
    /* 0x1C */ HuVecF masuPos;
} W05GATE;
/* 0x1E10 */ W05GATE lbl_1_bss_1E10[12];
/* 0x1FF0 */ s16 lbl_1_bss_1FF0[8];
/* 0x2000 */ const W05HEIGHTSTEP *lbl_1_bss_2000;
/* 0x2004 */ ANIMDATA *lbl_1_bss_2004[10];
/* 0x202C */ W05GRP lbl_1_bss_202C;
/* 0x2034 */ W05PLAYERGRP lbl_1_bss_2034;
/* 0x2058 */ s16 lbl_1_bss_2058;
/* 0x205C */ ANIMDATA *lbl_1_bss_205C;
/* 0x2060 */ ANIMDATA *lbl_1_bss_2060[16];
/* Per-area work (7 entries). */
typedef struct W05Area_s {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 weight;
    /* 0x08 */ MBMODELID model;
    /* 0x0A */ MBMODELID motModel;
    /* 0x0C */ MBMODELID charModel;
    /* 0x0E */ MBMODELID flagModel;
    /* 0x10 */ HuVecF center;
    /* 0x1C */ HuVecF camPos;
    /* 0x28 */ s16 masuId;
    /* 0x2A */ s16 animModel; /* sign anim showing the current owner */
    /* 0x2C */ s16 newAnimModel; /* sign anim showing the new owner */
    /* 0x2E */ s16 effModel;
    /* 0x30 */ s32 rank;
    /* 0x34 */ s32 best;
    /* 0x38 */ s32 need;
    /* 0x3C */ char *hookName;
} W05AREA;
/* 0x20A0 */ W05AREA lbl_1_bss_20A0[7];
/* 0x2260 */ s32 lbl_1_bss_2260;
/* 0x2264 */ ANIMDATA *lbl_1_bss_2264[1];
/* Display list record (15 entries). */
typedef struct W05DlRec_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ W05SPARK *recs;
    /* 0x08 */ void *dl;
    /* 0x0C */ u32 dlSize;
    /* 0x10 */ void *buf;
    /* 0x14 */ u32 bufSize;
} W05DLREC;
/* 0x2268 */ W05DLREC lbl_1_bss_2268[15];
/* 0x23D0 */ W05SPARK lbl_1_bss_23D0[4096];
/* 0x223D0 */ s32 lbl_1_bss_223D0;
/* Model action process state (fn_1_1154 .. fn_1_15C4). */
typedef struct W05ModelAct_s {
    /* 0x00 */ s16 modelId;
    /* 0x04 */ HUPROCESS *proc;
    /* 0x08 */ void (*func)(s32, s32);
    /* 0x0C */ s32 arg0;
    /* 0x10 */ s32 arg1;
} W05MODELACT;
/* 0x223D4 */ W05MODELACT lbl_1_bss_223D4;
/* 0x223E8 */ f32 lbl_1_bss_223E8;
/* 0x223EC */ f32 lbl_1_bss_223EC;
/* 0x223F0 */ s16 lbl_1_bss_223F0[34];
/* Board save work in GwSystem.boardWork. */
typedef struct W05AreaSave_s {
    /* 0x00 */ u8 gateF : 3;
    /* 0x00 */ u8 unk00_0 : 5;
    /* 0x01 */ u8 count[7 * 4]; /* coins paid, [area * 4 + group] */
} W05AREASAVE;
/* 0x22434 */ W05AREASAVE *lbl_1_bss_22434; /* &GwSystem.boardWork */
/* 0x22438 */ u32 lbl_1_bss_22438;
/* 0x2243C */ f32 *lbl_1_bss_2243C;
/* 0x22440 */ const W05HEIGHTSTEP *lbl_1_bss_22440;
/* 0x22444 */ W05AREASAVE *lbl_1_bss_22444; /* &GwSystem.boardWork (second copy) */
/* 0x22448 */ u32 lbl_1_bss_22448;
/* 0x2244C */ f32 *lbl_1_bss_2244C;

/* Functions in address order (0xA0 up to the runtime, then the tail in extra.c). */
/* 0xA0 52 B */ void ObjectSetup(void);
/* 0xD4 1188 B */
void fn_1_D4(void)
{
    MBMODELID *model = lbl_1_bss_223F0;
    s32 boardNo = GWBoardNoGet();
    s32 i;
    s32 num;

    HuAudSndGrpSetSet(27);
    lbl_1_bss_22434 = (W05AREASAVE *)GwSystem.boardWork;
    if (GWPartyGet() != FALSE) {
        MBMasuInit(0xF50000);
    } else {
        MBMasuInit(0xF50001);
    }
    model[0] = MBModelCreate(0xF50004, NULL, FALSE);
    MBModelAttrSet(model[0], 0x40000001);
    Hu3DMotionCalc(MBModelIDGet(model[0]));
    num = 0;
    for (i = 0; i < lbl_1_rodata_14C[i]; i++) {
        (model + 1)[num] = MBModelCreate(lbl_1_rodata_14C[i], NULL, FALSE);
        MBModelAttrSet((model + 1)[num], 0x40000001);
        num++;
    }
    for (i = 0; lbl_1_rodata_154[i] >= 0; i++) {
        if (lbl_1_data_30C[i] != NULL) {
            MBModelHookSet(lbl_1_bss_223F0[0], lbl_1_data_30C[i], (model + 1)[lbl_1_rodata_154[i]]);
        }
    }
    (model + 1)[num] = MBModelCreate(0xF50005, NULL, FALSE);
    MBModelLayerSet((model + 1)[num], 1);
    num++;
    MBScrollInit(0xF50002);
    MBCapsuleColCreate(0xF50003);
    MBLightHookSet(fn_1_1020, fn_1_1084);
    if (MBSaveNewF) {
        memset(lbl_1_bss_22434, 0, sizeof(W05AREASAVE));
        for (i = 0; i < 28; i++) {
            lbl_1_bss_22434->count[i] = 0;
        }
        if (GWPartyGet() == FALSE) {
            lbl_1_bss_22434->gateF = 1;
        }
    }
    MBPreTurnHookSet(fn_1_FCC);
    MBPostTurnHookSet(fn_1_FD0);
    MBPlayerEarlyTurnHookSet(fn_1_FD4);
    MBPlayerLateTurnHookSet(fn_1_FF4);
    if (GWPartyGet() != FALSE) {
        MBOpeningHelpHookSet(fn_1_5B8);
    } else {
        MBOpeningHelpHookSet(fn_1_808);
    }
    MBOpeningStarHookSet(NULL);
    MBOpeningNearFarSet(10.0f, 33000.0f);
    MBOpeningViewSet((HuVecF *)&lbl_1_rodata_174, (HuVecF *)&lbl_1_rodata_180, 25876.0f);
    MBShopModelHookInit(0xF5000A, 0);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)fn_1_E30);
    MBMasuWalkPreHookSet((MASUEVENTHOOK)fn_1_DAC);
    MBMasuHatenaHookSet((MASUEVENTHOOK)fn_1_F34);
    MBKoopaTimeEventHookSet(lbl_1_data_2F4);
    MBKoopaTimeCameraSet(&lbl_1_rodata_198, &lbl_1_rodata_18C, 6221.0f);
    MBMapViewCameraSet(&lbl_1_rodata_15C, &lbl_1_rodata_168, 28400.0f);
    MBScrollCapsuleHookSet(fn_1_108C);
    MBMapViewHookSet(fn_1_112C);
    omAddObjEx(MBObjMan, 0x200C, 0, 0, -1, fn_1_BCC);
    lbl_1_bss_223EC = lbl_1_bss_223E8 = W05_RANDF();
    fn_1_16FC();
    fn_1_2EF0();
    fn_1_99EC();
    fn_1_A044();
    fn_1_F4D8();
    fn_1_B9E4();
    fn_1_1040C();
    fn_1_1174C();
    fn_1_1E38C();
    fn_1_1552C();
    HuDataDirClose(0xF50000);
}
/* 0x578 64 B */
void fn_1_578(void)
{
    fn_1_1928();
    fn_1_3538();
    fn_1_9C68();
    fn_1_A1C4();
    fn_1_F850();
    fn_1_BB28();
    fn_1_106BC();
    fn_1_11B60();
    fn_1_1563C();
}
/* 0x5B8 592 B */
void fn_1_5B8(void)
{
    s32 camera;
    s16 winId;
    s16 masuId;

    camera = MBCameraPush();
    MBAudFXPlay(0x348);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170045, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(1, 7), 7);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_1B8, &lbl_1_rodata_1C4, 3000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170046, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    fn_1_49C8(0, -1, 0);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170047, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170048, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    fn_1_49C8(0, 0, 1);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170049, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17004A, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    fn_1_49C8(0, 1, 0);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17004B, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    MBCameraIdPop(camera, -1);
    MBCameraMotionWait();
    fn_1_3780();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17004C, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}
/* 0x808 964 B */
void fn_1_808(void)
{
    s32 camera;
    s16 winId;
    s16 masuId;
    W05AREA *work;
    char mes[16];

    camera = MBCameraPush();
    MBAudFXPlay(0x348);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17004D, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(1, 7), 7);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_1D8, &lbl_1_rodata_1E4, 3000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17004E, 0);
    sprintf(mes, lbl_1_data_310, lbl_1_rodata_140[0]);
    MBWinInsertMesSet(winId, (u32)mes, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(2, 7), 7);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_1D8, &lbl_1_rodata_1E4, 3000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17004F, 0);
    sprintf(mes, lbl_1_data_310, lbl_1_rodata_140[1]);
    MBWinInsertMesSet(winId, (u32)mes, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(7, 7), 7);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_1D8, &lbl_1_rodata_1E4, 3000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170050, 0);
    sprintf(mes, lbl_1_data_310, lbl_1_rodata_140[2]);
    MBWinInsertMesSet(winId, (u32)mes, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeFadeOut();
    work = &lbl_1_bss_20A0[6];
    MBModelDispSet(work->model, TRUE);
    MBModelHookSet(lbl_1_bss_223F0[0], work->hookName, work->model);
    MBModelDispSet(work->flagModel, FALSE);
    MBWipeFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170051, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    fn_1_49C8(6, -1, 0);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170052, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    MBCameraIdPop(camera, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170053, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXPlay(0x348);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170054, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
}
/* 0xBCC 480 B */
void fn_1_BCC(OMOBJ *obj)
{
    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (W05_RANDF() < 0.01f) {
        lbl_1_bss_223E8 = W05_RANDF();
    }
    if (lbl_1_bss_223EC != lbl_1_bss_223E8) {
        if (lbl_1_bss_223EC < lbl_1_bss_223E8) {
            lbl_1_bss_223EC += 0.02f;
            if (lbl_1_bss_223EC > lbl_1_bss_223E8) {
                lbl_1_bss_223EC = lbl_1_bss_223E8;
            }
        } else {
            lbl_1_bss_223EC -= 0.02f;
            if (lbl_1_bss_223EC < lbl_1_bss_223E8) {
                lbl_1_bss_223EC = lbl_1_bss_223E8;
            }
        }
    }
    fn_1_8B64();
    fn_1_FE60();
    fn_1_10758();
    fn_1_9E54();
}
/* 0xDAC 132 B */
s32 fn_1_DAC(s32 playerNo, s16 masuId)
{
    u32 flag = MBMasuFlagGet(masuId);
    s16 masu = GwPlayer[playerNo].masuId;

    flag = MBMasuFlagGet(masu);
    if (flag & 0x39C0) {
        fn_1_9C6C(playerNo, masu);
    }
    return 0;
}
/* 0xE30 260 B */
s32 fn_1_E30(s32 playerNo, s16 masuId)
{
    u32 flag;
    s32 closeF;
    BOOL partyF;

    closeF = FALSE;
    flag = MBMasuFlagGet(masuId);

    if (flag & 0x39C0) {
        MBPlayerPosFixSnapSet(playerNo, TRUE);
    }
    if (MBPlayerMoveFlagCheck(playerNo)) {
        return 0;
    }
    if (flag & 0x20000) {
        fn_1_10EA4(playerNo, masuId);
        closeF = TRUE;
    }
    if (flag & 7) {
        partyF = GwSystem.partyF;
        if (partyF) {
            fn_1_3A18(playerNo, masuId);
        } else {
            fn_1_5714(playerNo, masuId);
        }
        closeF = TRUE;
    }
    if (flag & 0x10) {
        fn_1_A1C8(playerNo, masuId);
        closeF = TRUE;
    }
    if (closeF) {
        HuDataDirClose(0xF50000);
    }
    return 0;
}
/* 0xF34 152 B */
s32 fn_1_F34(s32 playerNo, s16 masuId)
{
    s32 ret = 1;
    u32 flag = MBMasuFlagGet(masuId);

    if (flag & 8) {
        fn_1_C11C(playerNo, masuId);
        ret = 0;
    }
    if (flag & 0x20) {
        fn_1_1246C(playerNo, masuId);
        ret = 0;
    }
    HuDataDirClose(0xF50000);
    return ret;
}
/* 0xFCC 4 B */ void fn_1_FCC(void) {}
/* 0xFD0 4 B */ void fn_1_FD0(void) {}
/* 0xFD4 32 B */
void fn_1_FD4(void)
{
    fn_1_3780();
}
/* 0xFF4 44 B */
void fn_1_FF4(void)
{
    fn_1_BB2C();
    fn_1_10BC8();
    fn_1_8CAC(1);
}
/* 0x1020 100 B */
void fn_1_1020(void)
{
    s16 *models = lbl_1_bss_223F0;

    Hu3DModelLightInfoSet(MBModelIDGet(models[0]), 1);
    Hu3DFogSet(24000.0f, 70000.0f, 200, 200, 200);
}
/* 0x1084 4 B */ void fn_1_1084(void) {}
/* 0x1088 4 B */ void fn_1_1088(void) {}
/* 0x108C 160 B */
void fn_1_108C(s32 arg)
{
    if (arg) {
        fn_1_103FC(0);
        fn_1_2EE0(0);
        Hu3DFogClear();
        fn_1_9620();
        MBCameraNearFarSet(100.0f, 38000.0f);
    } else {
        fn_1_103FC(1);
        fn_1_2EE0(1);
        Hu3DFogSet(24000.0f, 70000.0f, 200, 200, 200);
        fn_1_9998();
    }
}
/* 0x112C 40 B */
void fn_1_112C(s32 arg)
{
    fn_1_95C4(arg);
}
/* 0x1154 132 B */
void fn_1_1154(s16 modelId)
{
    W05MODELACT *act = &lbl_1_bss_223D4;
    HUPROCESS *proc = HuPrcCurrentGet();

    act->proc = HuPrcChildCreate(fn_1_1234, proc->prio, 0x6000, 0, MBMainProc);
    act->modelId = modelId;
    act->func = NULL;
    MBModelDispSet(act->modelId, TRUE);
}
/* 0x11D8 92 B */
void fn_1_11D8(void)
{
    W05MODELACT *act = &lbl_1_bss_223D4;

    if (act->proc) {
        HuPrcKill(act->proc);
        act->proc = NULL;
    }
    MBModelDispSet(act->modelId, FALSE);
    act->modelId = 0;
}
/* 0x1234 68 B */
void fn_1_1234(void)
{
    W05MODELACT *act = &lbl_1_bss_223D4;

    while (TRUE) {
        if (act->func) {
            act->func(act->arg0, act->arg1);
        } else {
            HuPrcVSleep();
        }
    }
}
/* 0x1278 40 B */
void fn_1_1278(void (*func)(s32, s32), s32 arg0, s32 arg1)
{
    W05MODELACT *act = &lbl_1_bss_223D4;

    act->func = func;
    act->arg0 = arg0;
    act->arg1 = arg1;
}
/* 0x12A0 424 B */
void fn_1_12A0(s32 arg0, s32 arg1)
{
    W05MODELACT *act;
    HuVecF *ctrl;
    s32 i;
    s32 n;
    f32 t;
    HuVecF pos;
    HuVecF prev;
    HuVecF dir;

    n = arg1;
    ctrl = (HuVecF *)arg0;
    act = &lbl_1_bss_223D4;
    MBMotionShiftSet(act->modelId, 2, 0.0f, 8.0f, 0x40000001);
    MBMotionSpeedSet(act->modelId, 2.0f);
    prev = ctrl[0];
    for (i = 1; i < n; i++) {
        t = (f32)i / (f32)n;
        MBBezierCalcV(&ctrl[0], &ctrl[1], &ctrl[2], &pos, t);
        PSVECSubtract(&pos, &prev, &dir);
        MBModelRotYSet(act->modelId, 180.0 * (atan2(dir.x, dir.z) / M_PI));
        prev = pos;
        MBModelPosSetV(act->modelId, &pos);
        HuPrcVSleep();
    }
    fn_1_15A0();
}
/* 0x1448 344 B */
void fn_1_1448(s32 angle, s32 frames)
{
    s32 n = frames;
    f32 t;
    f32 start;
    f32 target = (u32)angle;
    W05MODELACT *act = &lbl_1_bss_223D4;
    s32 i;

    start = MBModelRotYGet(act->modelId);
    MBMotionShiftSet(act->modelId, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 0; i < n; i++) {
        t = (f32)i / (f32)(n - 1);
        MBModelRotYSet(act->modelId, MBAngleLerp(start, target, t));
        HuPrcVSleep();
    }
    fn_1_15A0();
}
/* 0x15A0 36 B */
void fn_1_15A0(void)
{
    W05MODELACT *act = &lbl_1_bss_223D4;

    act->func = NULL;
}
/* 0x15C4 64 B */
void fn_1_15C4(void)
{
    W05MODELACT *act = &lbl_1_bss_223D4;

    while (act->func) {
        HuPrcVSleep();
    }
}
/* 0x1604 84 B */
void fn_1_1604(s32 arg, f32 time)
{
    fn_1_1278(fn_1_12A0, arg, (u32)time);
}
/* 0x1658 88 B */
void fn_1_1658(f32 arg0, f32 arg1)
{
    fn_1_1278(fn_1_1448, (u32)arg0, (u32)arg1);
}
/* 0x16B0 76 B */
MBMODELID fn_1_16B0(void)
{
    MBMODELID model = MBModelCreate(0x160021, lbl_1_rodata_208, FALSE);

    HuDataDirClose(0x160000);
    return model;
}
static inline void *W05DLMalloc(u32 size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
}

static inline void W05Free(void *ptr)
{
    HuMemDirectFree(ptr);
}

/* 0x16FC 556 B */
void fn_1_16FC(void)
{
    W05DLREC *rec;
    s32 i;
    s32 j;
    HSF_OBJECT *obj;
    HSF_DATA *hsf;
    HU3D_MODELID modelId;
    HU3DMODEL *model;
    MBMODELID mbModel;
    u32 size;

    lbl_1_bss_223D0 = 0;
    for (i = 0; i < 1u; i++) {
        lbl_1_bss_2264[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_2A8[i], HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(lbl_1_bss_2264[i]);
    }
    mbModel = MBModelCreate(0x00F50051, NULL, FALSE);
    modelId = MBModelIDGet(mbModel);
    model = &Hu3DData[modelId];
    hsf = model->hsf;
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        for (j = 0; j < 15; j++) {
            if (strcmp(lbl_1_data_36C[j], obj->name) == 0) {
                break;
            }
        }
        if (j < 15) {
            rec = &lbl_1_bss_2268[j];
            rec->recs = &lbl_1_bss_23D0[lbl_1_bss_223D0];
            fn_1_1D7C(j, obj);
            rec->count = &lbl_1_bss_23D0[lbl_1_bss_223D0] - rec->recs;
            rec->dlSize = fn_1_19FC(rec, &rec->dl);
            rec->bufSize = rec->count * 0x30;
            rec->buf = W05DLMalloc(rec->bufSize);
            OSReport(lbl_1_data_3A8, rec->count);
        }
    }
    Hu3DModelMatHookSet(modelId, fn_1_29AC);
    lbl_1_bss_2260 = 1;
    DCFlushRange((void *)lbl_1_rodata_228, 0x80);
}
/* 0x1928 212 B */
void fn_1_1928(void)
{
    W05DLREC *rec;
    s32 i;
    void *buf;

    for (rec = lbl_1_bss_2268, i = 0; i < 15; i++, rec++) {
        if (rec->buf) {
            buf = rec->buf;
            HuMemDirectFree(buf);
            rec->buf = NULL;
        }
    }
    for (i = 0; i < 1; i++) {
        if (lbl_1_bss_2264[i]) {
            HuSprAnimKill(lbl_1_bss_2264[i]);
            lbl_1_bss_2264[i] = NULL;
        }
    }
}
/* 0x19FC 400 B */
u32 fn_1_19FC(W05DLREC *src, void **out)
{
    s32 base = 0;
    W05SPARK *rec = src->recs;
    u32 size;
    void *dl;
    s32 i;

    dl = W05DLMalloc(0x6000);
    DCInvalidateRange(dl, 0x6000);
    GXBeginDisplayList(dl, 0x6000);
    for (i = 0; i < src->count; i++, rec++, base += 4) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x16(base);
        GXTexCoord1x16(rec->type * 4);
        GXPosition1x16(base + 1);
        GXTexCoord1x16(rec->type * 4 + 1);
        GXPosition1x16(base + 2);
        GXTexCoord1x16(rec->type * 4 + 2);
        GXPosition1x16(base + 3);
        GXTexCoord1x16(rec->type * 4 + 3);
    }
    size = GXEndDisplayList();
    OSReport(lbl_1_data_3BB, size);
    *out = W05DLMalloc(size);
    memcpy(*out, dl, size);
    DCFlushRange(*out, size);
    HuMemDirectFree(dl);
    return size;
}
/* 0x1B8C 496 B */
void fn_1_1B8C(HuVecF *pos, s32 type)
{
    W05SPARK *spark = &lbl_1_bss_23D0[lbl_1_bss_223D0];

    spark->pos = *pos;
    spark->rotY = 360.0f * W05_RANDF();
    spark->type = type;
    spark->speed = 0.05f + 2.0f * W05_RANDF();
    spark->scale = 1.0f + 10.0f * W05_RANDF();
    spark->alpha = 0.8f + 0.2f * W05_RANDF();
    lbl_1_bss_223D0++;
}
/* 0x1D7C 2724 B */
void fn_1_1D7C(s32 type, HSF_OBJECT *obj)
{
    s32 i;
    s32 j;
    HSF_BUFFER *faceBuf = obj->mesh.face;
    HSF_BUFFER *vtxBuf = obj->mesh.vertex;
    HSF_FACE *face = faceBuf->data;
    HuVecF *v;
    s32 x0;
    s32 x1;
    s32 z0;
    s32 z1;
    s32 x;
    s32 z;
    f32 det;
    Mtx mtx0;
    Mtx mtx1;
    HuVecF min;
    HuVecF max;
    HuVecF pos;
    HuVecF uv;
    HuVecF e0;
    HuVecF e1;

    PSMTXIdentity(mtx0);
    PSMTXIdentity(mtx1);
    for (i = 0; i < faceBuf->count; i++, face++) {
        if (face->type != 3) {
            continue;
        }
        /* first triangle (v0, v1, v2): world xz -> barycentric uv */
        PSVECSubtract(&vtxBuf->positions[face->index[1].vertex], &vtxBuf->positions[face->index[0].vertex], &e0);
        PSVECSubtract(&vtxBuf->positions[face->index[2].vertex], &vtxBuf->positions[face->index[0].vertex], &e1);
        det = e0.x * e1.z - e1.x * e0.z;
        mtx0[0][0] = -e0.z / det;
        mtx0[0][2] = e0.x / det;
        mtx0[2][0] = e1.z / det;
        mtx0[2][2] = -e1.x / det;
        mtx0[0][3] = -(mtx0[0][0] * vtxBuf->positions[face->index[0].vertex].x) - mtx0[0][2] * vtxBuf->positions[face->index[0].vertex].z;
        mtx0[2][3] = -(mtx0[2][0] * vtxBuf->positions[face->index[0].vertex].x) - mtx0[2][2] * vtxBuf->positions[face->index[0].vertex].z;
        /* second triangle (v1, v2, v3) */
        PSVECSubtract(&vtxBuf->positions[face->index[2].vertex], &vtxBuf->positions[face->index[1].vertex], &e0);
        PSVECSubtract(&vtxBuf->positions[face->index[3].vertex], &vtxBuf->positions[face->index[1].vertex], &e1);
        det = e0.x * e1.z - e1.x * e0.z;
        mtx1[0][0] = (e1.z - e0.z) / det;
        mtx1[0][2] = (e0.x - e1.x) / det;
        mtx1[2][0] = (-1.0f * e1.z) / det;
        mtx1[2][2] = -(-1.0f * e1.x) / det;
        mtx1[0][3] = -(mtx1[0][0] * vtxBuf->positions[face->index[1].vertex].x) - mtx1[0][2] * vtxBuf->positions[face->index[1].vertex].z;
        mtx1[2][3] = 1.0f - mtx1[2][0] * vtxBuf->positions[face->index[1].vertex].x - mtx1[2][2] * vtxBuf->positions[face->index[1].vertex].z;
        min.x = min.z = 9999.0f;
        max.x = max.z = -9999.0f;
        for (j = 0; j < 4; j++) {
            v = &vtxBuf->positions[face->index[j].vertex];
            if (v->x < min.x) {
                min.x = v->x;
            }
            if (v->x > max.x) {
                max.x = v->x;
            }
            if (v->z < min.z) {
                min.z = v->z;
            }
            if (v->z > max.z) {
                max.z = v->z;
            }
        }
        x0 = min.x / 60.000004f - 1.0f;
        x1 = 1.0f + max.x / 60.000004f;
        z0 = min.z / 60.000004f - 1.0f;
        z1 = 1.0f + max.z / 60.000004f;
        pos.y = 0.0f;
        for (z = z1 - 1; z >= z0; z--) {
            pos.z = z;
            for (x = x0; x < x1; x++) {
                pos.x = 60.000004f * x;
                pos.z = 60.000004f * z + 30.000002f * (x & 1);
                PSMTXMultVec(mtx0, &pos, &uv);
                if (uv.x >= 0.0f && uv.z >= 0.0f && uv.x + uv.z < 1.0f) {
                    fn_1_1B8C(&pos, lbl_1_rodata_2BC[type][(s32)(3.0f * uv.z)][(s32)(3.0f * uv.x)]);
                } else {
                    PSMTXMultVec(mtx1, &pos, &uv);
                    if (uv.x < 1.0f && uv.z < 1.0f && uv.x + uv.z >= 1.0f) {
                        fn_1_1B8C(&pos, lbl_1_rodata_2BC[type][(s32)(3.0f * uv.z)][(s32)(3.0f * uv.x)]);
                    }
                }
            }
        }
    }
}
/* 0x2820 396 B */
void fn_1_2820(W05DLREC *rec)
{
    W05SPARK *spark = rec->recs;
    s32 i;
    HuVecF *dst = rec->buf;
    Mtx mtx;
    f32 ofs;
    f32 sn;
    f32 cs;

    mtx[0][2] = mtx[1][2] = mtx[2][0] = mtx[2][1] = 0.0f;
    for (i = 0; i < rec->count; i++, spark++) {
        ofs = spark->scale * MBSinDeg(spark->rotY);
        cs = spark->alpha * MBCosDeg(-ofs);
        sn = spark->alpha * MBSinDeg(-ofs);
        mtx[0][0] = mtx[1][1] = cs;
        mtx[0][1] = -sn;
        mtx[1][0] = sn;
        mtx[2][2] = spark->alpha;
        mtx[0][3] = spark->pos.x;
        mtx[1][3] = spark->pos.y;
        mtx[2][3] = spark->pos.z;
        PSMTXMultVecArray(mtx, lbl_1_rodata_354, dst, 4);
        dst += 4;
        if (!MBPauseFlagCheck()) {
            spark->rotY = fmod(8.0f * lbl_1_bss_223EC + (spark->rotY + spark->speed), 360.0);
        }
    }
    DCFlushRange(rec->buf, rec->bufSize);
}
/* 0x29AC 1332 B */
void fn_1_29AC(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    W05DLREC *rec;
    HSF_OBJECT *obj;
    s32 i;
    GXVtxDescList vtxDesc[GX_MAX_VTXDESCLIST_SZ];

    if (!lbl_1_bss_2260) {
        GXSetNumTexGens(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetNumChans(1);
        return;
    }
    obj = drawObj->object;
    for (i = 0; i < 15; i++) {
        if (strcmp(lbl_1_data_36C[i], obj->name) == 0) {
            break;
        }
    }
    if (i >= 15) {
        return;
    }
    rec = &lbl_1_bss_2268[i];
    fn_1_2820(rec);
    for (i = 0; i < 1; i++) {
        HuSprTexLoad(lbl_1_bss_2264[i], 0, i, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    }
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_BACK);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_SET);
    GXGetVtxDescv(vtxDesc);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_POS, rec->buf, sizeof(HuVecF));
    GXSetArray(GX_VA_TEX0, (void *)lbl_1_rodata_228, 8);
    GXLoadPosMtxImm(drawObj->matrix, GX_PNMTX0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXCallDisplayList(rec->dl, rec->dlSize);
    GXSetVtxDescv(vtxDesc);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
}
/* 0x2EE0 16 B */
void fn_1_2EE0(s32 arg)
{
    lbl_1_bss_2260 = arg;
}
/* 0x2EF0 1608 B */
void fn_1_2EF0(void)
{
    W05AREA *area = lbl_1_bss_20A0;
    s32 i;
    HuVecF pos;
    HuVecF masuPos;

    if (!GWTeamFGet()) {
        for (i = 0; i < 16; i++) {
            lbl_1_bss_2060[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_3D0[i], HU_MEMNUM_OVL, HEAP_DATA));
            HuSprAnimLock(lbl_1_bss_2060[i]);
        }
    } else {
        for (i = 0; i < 5; i++) {
            lbl_1_bss_2060[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_410[i], HU_MEMNUM_OVL, HEAP_DATA));
            HuSprAnimLock(lbl_1_bss_2060[i]);
        }
    }
    lbl_1_bss_205C = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80074), HU_MEMNUM_OVL, HEAP_DATA));
    HuSprAnimLock(lbl_1_bss_205C);
    lbl_1_bss_2058 = MBModelCreate(0x00F50024, NULL, TRUE);
    MBModelAttrSet(lbl_1_bss_2058, 0x40000001);
    MBMotionSpeedSet(lbl_1_bss_2058, 1.5f);
    if (!W05PartyFGet()) {
        MBModelDispSet(lbl_1_bss_2058, FALSE);
    }
    for (i = 0; i < 7; i++, area++) {
        area->type = lbl_1_rodata_390[i];
        area->weight = lbl_1_rodata_424[area->type];
        area->need = lbl_1_rodata_140[area->type];
        area->model = MBModelCreate(lbl_1_rodata_3AC[area->type], NULL, TRUE);
        MBMotionSpeedSet(area->model, 0.0f);
        area->hookName = lbl_1_data_41C[i];
        MBModelHookSet(lbl_1_bss_223F0[0], area->hookName, area->model);
        if (!W05PartyFGet()) {
            area->flagModel = MBModelCreate(lbl_1_rodata_3B8[area->type], NULL, TRUE);
        }
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_223F0[0]), lbl_1_data_41C[i], &area->center);
        area->motModel = MBModelCreate(lbl_1_rodata_3C4[area->type], NULL, TRUE);
        MBModelAttrSet(area->motModel, 0x40000001);
        MBModelHookSet(area->model, lbl_1_data_48C, area->motModel);
        area->masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(i + 1, 7), 7);
        MBMasuPosGet(area->masuId, &masuPos);
        area->charModel = MBModelCreate(0x00F50009, NULL, FALSE);
        MBMotionStartEndSet(area->charModel, 0, 90);
        if (W05PartyFGet()) {
            /* party mode: model 0xF50024 (lbl_1_bss_2058) on type + 1 of the sign hooks */
            switch (area->type) {
            case 0:
                MBModelHookSet(area->charModel, lbl_1_data_491, lbl_1_bss_2058);
                break;
            case 1:
                MBModelHookSet(area->charModel, lbl_1_data_497, lbl_1_bss_2058);
                MBModelHookSet(area->charModel, lbl_1_data_49D, lbl_1_bss_2058);
                break;
            case 2:
                MBModelHookSet(area->charModel, lbl_1_data_4A3, lbl_1_bss_2058);
                MBModelHookSet(area->charModel, lbl_1_data_491, lbl_1_bss_2058);
                MBModelHookSet(area->charModel, lbl_1_data_4A9, lbl_1_bss_2058);
                break;
            }
        }
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_223F0[0]), lbl_1_data_470[i], &area->camPos);
        MBModelHookSet(lbl_1_bss_223F0[0], lbl_1_data_470[i], area->charModel);
        MBModelAttrSet(area->charModel, 0x40000002);
        area->animModel = Hu3DAnimCreate(lbl_1_bss_2060[0], MBModelIDGet(area->charModel), lbl_1_data_4AF);
        area->newAnimModel = Hu3DAnimCreate(lbl_1_bss_2060[0], MBModelIDGet(area->charModel), lbl_1_data_4B8);
        area->effModel = MBEffectColorCreate(lbl_1_bss_205C, 100, fn_1_8778, 5, FALSE);
        MBEffectDispSet2(area->effModel, FALSE);
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_223F0[0]), lbl_1_data_470[i], &pos);
        Hu3DModelPosSet(area->effModel, pos.x, 400.0f + pos.y, pos.z);
        fn_1_3698(i);
    }
    for (i = 0; i < 10; i++) {
        lbl_1_bss_2004[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_430[i], HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(lbl_1_bss_2004[i]);
    }
    fn_1_3780();
}
/* 0x3538 352 B */
void fn_1_3538(void)
{
    s32 i;

    if (!GWTeamFGet()) {
        for (i = 0; i < 16; i++) {
            if (lbl_1_bss_2060[i]) {
                HuSprAnimKill(lbl_1_bss_2060[i]);
                lbl_1_bss_2060[i] = NULL;
            }
        }
    } else {
        for (i = 0; i < 5; i++) {
            if (lbl_1_bss_2060[i]) {
                HuSprAnimKill(lbl_1_bss_2060[i]);
                lbl_1_bss_2060[i] = NULL;
            }
        }
    }
    for (i = 0; i < 10; i++) {
        HuSprAnimKill(lbl_1_bss_2004[i]);
    }
    if (lbl_1_bss_205C) {
        HuSprAnimKill(lbl_1_bss_205C);
        lbl_1_bss_205C = NULL;
    }
}
/* 0x3698 232 B */
void fn_1_3698(s16 area)
{
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 i;
    s32 count;

    work->rank = 0;
    work->best = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        count = lbl_1_bss_22434->count[area * 4 + i];
        if (GWPartyGet() != FALSE) {
            if (count > work->best) {
                work->rank = i + 1;
                work->best = count;
            }
        } else {
            if (count > work->best) {
                work->best = count;
            }
            if (count >= work->need) {
                work->rank = i + 1;
            }
        }
    }
}
/* 0x3780 524 B */
void fn_1_3780(void)
{
    W05AREA *area = lbl_1_bss_20A0;
    s32 i;

    for (i = 0; i < 7; i++, area++) {
        if (area->rank == 0) {
            if (GWPartyGet() != FALSE) {
                Hu3DAnimAnimSet(area->animModel, lbl_1_bss_2060[0]);
            } else {
                Hu3DAnimAnimSet(area->animModel, lbl_1_bss_2060[lbl_1_data_4C4[area->type]]);
                MBModelDispSet(area->flagModel, TRUE);
                MBModelHookSet(lbl_1_bss_223F0[0], area->hookName, area->flagModel);
                MBModelDispSet(area->model, FALSE);
            }
        } else {
            if (!GWTeamFGet()) {
                Hu3DAnimAnimSet(area->animModel, lbl_1_bss_2060[GwPlayer[area->rank - 1].charNo + 1]);
            } else {
                Hu3DAnimAnimSet(area->animModel, lbl_1_bss_2060[W05GrpOwnerGet(area->rank - 1) + 1]);
            }
            if (GWPartyGet() == FALSE) {
                MBModelDispSet(area->model, TRUE);
                MBModelHookSet(lbl_1_bss_223F0[0], area->hookName, area->model);
                MBModelDispSet(area->flagModel, FALSE);
            }
        }
        MBMotionTimeSet(area->charModel, 0.0f);
        MBModelAttrSet(area->charModel, 0x40000002);
    }
}
/* 0x398C 140 B */
u32 fn_1_398C(u32 dataNum)
{
    s32 i;

    if (!GWTeamFGet()) {
        return dataNum;
    }
    for (i = 0; lbl_1_rodata_45C[i].from != 0; i++) {
        if (dataNum == lbl_1_rodata_45C[i].from) {
            return lbl_1_rodata_45C[i].to;
        }
    }
    return dataNum;
}
/* 0x3A18 4016 B */
/* Party-mode area masu: pay coins into the area to take it over (notes Flow "Area masu, party mode"). */
void fn_1_3A18(s32 playerNo, s16 masuId)
{
    HuVecF masuPos;
    HuVecF playerPos;
    HuVecF dir;
    char mes[16];
    s32 i;
    s16 winId;
    s16 players[4];
    s32 other;
    s32 need;
    s32 target = 0;
    W05AREA *work = lbl_1_bss_20A0;
    int addNum[4] = { 0, 0, 0, 0 };
    int sign[4] = { 0, 0, 0, 0 };
    s32 count;
    s16 motId[2];
    s32 jingle;
    s32 grp;
    s32 owner;
    s32 num;
    s32 choice;
    s32 area;
    f32 zoom;

    MBPlayerStopWait(playerNo);
    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    grp = W05PlayerGrpGet(playerNo);
    for (work = lbl_1_bss_20A0, i = 0; i < 7; i++, work++) {
        if (work->masuId == masuId) {
            break;
        }
    }
    area = i;
    MBMasuPosGet(masuId, &masuPos);
    PSVECSubtract(&work->camPos, &masuPos, &dir);
    for (i = 0; i < num; i++) {
        MBPlayerRotateStart(players[i], 180.0 * (atan2(dir.x, dir.z) / M_PI), 15);
    }
    owner = work->rank - 1;
    count = lbl_1_bss_22434->count[area * 4 + grp];
    need = work->best - count + 1;
    sprintf(mes, lbl_1_data_310, need);
    if (work->best == 100) {
        MBAudFXPlay(0x349);
        winId = MBWinCreate(1, fn_1_398C(0x170003), 0);
        if (!GWTeamFGet()) {
            MBWinInsertMesSet(winId, MBPlayerNameMesGet(work->rank - 1), 0);
        } else {
            MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(work->rank - 1), 0);
        }
        MBWinWait(winId);
        return;
    }
    if (MBPlayerGrpCoinGet(grp) == 0) {
        if (grp != owner) {
            MBAudFXPlay(0x349);
            winId = MBWinCreate(1, fn_1_398C(0x170001), 0);
            MBWinInsertMesSet(winId, (u32)mes, 0);
            MBWinWait(winId);
        } else {
            MBAudFXPlay(0x349);
            winId = MBWinCreate(1, fn_1_398C(0x17000A), 0);
            MBWinWait(winId);
        }
        return;
    }
    MBWalkNumDispSet(playerNo, FALSE);
    do {
        if (grp != owner) {
            MBAudFXPlay(0x348);
            winId = MBWinCreateChoice(2, fn_1_398C(0x170000), 0, 0);
            MBWinInsertMesSet(winId, (u32)mes, 0);
        } else {
            MBAudFXPlay(0x348);
            winId = MBWinCreateChoice(2, fn_1_398C(0x170002), 0, 0);
        }
        if (GwPlayer[playerNo].comF) {
            target = fn_1_4D28(playerNo, area);
            if (target > 0) {
                MBComChoiceUpSet();
            } else {
                MBComChoiceDownSet();
            }
        }
        MBWinWait(winId);
        choice = MBWinChoiceGet(winId);
        if (choice == 2) {
            MBScrollExec(playerNo, TRUE);
        }
    } while (choice == 2);
    if (choice < 0 || choice == 1) {
        goto end;
    }
    MBPlayerPosGet(playerNo, &playerPos);
    playerPos.y = 200.0f + work->center.y;
    MBCameraPosViewSet(&playerPos, &lbl_1_rodata_4D4, NULL, 2000.0f, -1.0f, 30);
    MBCameraMotionWait();
    choice = fn_1_756C(playerNo, area, target);
    if (choice >= 0) {
        MBCoinAddExec(0, grp, -choice, 1, TRUE, TRUE, FALSE, TRUE, 1, 1);
        fn_1_3698(area);
        if (owner != grp && work->rank - 1 == grp) {
            MBMusPauseFadeOut(0, TRUE, 1000);
            fn_1_49C8(area, owner, grp);
            MBWipeDissolveFadeOut();
            MBCameraPlayerViewSet(playerNo, MBCameraPlayerViewAngleGet(2), NULL, 1600.0f, -1.0f, -1);
            MBCameraMotionWait();
            for (i = 0; i < num; i++) {
                MBPlayerRotYSet(players[i], 0.0f);
            }
            MBWipeDissolveFadeIn();
            for (i = 0; i < num; i++) {
                motId[i] = MBPlayerMotionCreate(players[i], 0xAA0030);
                MBPlayerMotionShiftSet(players[i], motId[i], 0.0f, 8.0f, 0);
            }
            if (owner >= 0) {
                sign[owner] = -1;
                addNum[owner] = -work->weight;
                if (!GWTeamFGet()) {
                    MBPlayerCommonMotionCreate(owner, 10);
                    MBPlayerMotionShiftSet(owner, 10, 0.0f, 8.0f, 0);
                    CharFXPlay(GwPlayer[owner].charNo, 0x207);
                } else {
                    for (i = 0; i < MBPlayerNum; i++) {
                        if (owner == W05PlayerGrpGet(i)) {
                            MBPlayerCommonMotionCreate(i, 10);
                            MBPlayerMotionShiftSet(i, 10, 0.0f, 8.0f, 0);
                            CharFXPlay(GwPlayer[i].charNo, 0x207);
                        }
                    }
                }
            }
            sign[grp] = 1;
            addNum[grp] = work->weight;
            jingle = MBMusJinglePlay(0x5F);
            MBCoinAddAllExec(1, addNum, sign, TRUE, TRUE, FALSE, TRUE, NULL);
            if (owner < 0) {
                MBAudFXPlay(0x347);
                winId = MBWinCreate(1, fn_1_398C(0x170006), 0);
                if (!GWTeamFGet()) {
                    MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
                } else {
                    MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(grp), 0);
                }
            } else {
                MBAudFXPlay(0x347);
                winId = MBWinCreate(1, fn_1_398C(0x170007), 0);
                if (!GWTeamFGet()) {
                    MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
                } else {
                    MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(grp), 0);
                }
            }
            MBMusJingleWait(jingle);
            MBMusPauseFadeOut(0, FALSE, 1000);
            MBWinWait(winId);
            for (i = 0; i < num; i++) {
                MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
            }
            HuPrcSleep(30);
            for (i = 0; i < num; i++) {
                MBPlayerMotionKill(players[i], motId[i]);
            }
        } else if (owner == grp) {
            winId = MBWinCreate(1, fn_1_398C(0x170008), 0);
            if (!GWTeamFGet()) {
                MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
            } else {
                MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(grp), 0);
            }
            MBWinWait(winId);
        }
    }
    zoom = MBCameraViewZoomGet(2);
    MBCameraPlayerViewSet(playerNo, MBCameraPlayerViewAngleGet(2), NULL, zoom, -1.0f, 30);
    MBCameraMotionWait();
end:
    MBWalkNumDispSet(playerNo, TRUE);
}
/* 0x49C8 864 B */
void fn_1_49C8(s32 area, s32 oldGrp, s32 newGrp)
{
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 i;
    HuVecF pos;

    MBWipeDissolveFadeOut();
    if (oldGrp >= 0) {
        if (!GWTeamFGet()) {
            Hu3DAnimAnimSet(work->animModel, lbl_1_bss_2060[GwPlayer[oldGrp].charNo + 1]);
        } else {
            s32 playerNo = MBPlayerGrpFindPlayer(oldGrp, 0);
            s32 owner = GwPlayer[playerNo].ownerNo;

            Hu3DAnimAnimSet(work->animModel, lbl_1_bss_2060[owner + 1]);
        }
    } else {
        BOOL partyF = GwSystem.partyF;

        if (partyF) {
            Hu3DAnimAnimSet(work->animModel, lbl_1_bss_2060[0]);
        } else {
            Hu3DAnimAnimSet(work->animModel, lbl_1_bss_2060[lbl_1_data_4D0[work->type]]);
        }
    }
    if (newGrp >= 0) {
        if (!GWTeamFGet()) {
            Hu3DAnimAnimSet(work->newAnimModel, lbl_1_bss_2060[GwPlayer[newGrp].charNo + 1]);
        } else {
            s32 playerNo = MBPlayerGrpFindPlayer(newGrp, 0);
            s32 owner = GwPlayer[playerNo].ownerNo;

            Hu3DAnimAnimSet(work->newAnimModel, lbl_1_bss_2060[owner + 1]);
        }
    } else {
        BOOL partyF = GwSystem.partyF;

        if (partyF) {
            Hu3DAnimAnimSet(work->newAnimModel, lbl_1_bss_2060[0]);
        } else {
            Hu3DAnimAnimSet(work->newAnimModel, lbl_1_bss_2060[lbl_1_data_4D0[work->type]]);
        }
    }
    pos.x = work->camPos.x;
    pos.y = 350.0f + work->camPos.y;
    pos.z = work->camPos.z;
    MBCameraPosViewSet(&pos, NULL, NULL, 1000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMotionTimeSet(work->charModel, 0.0f);
    MBWipeDissolveFadeIn();
    MBModelAttrReset(work->charModel, 0x40000002);
    MBEffectDispSet2(work->effModel, TRUE);
    MBAudFXPlay(0x4BF);
    HuPrcSleep(60);
    for (i = 0; i < MBPlayerNum; i++) {
        if (newGrp == W05PlayerGrpGet(i)) {
            omVibrate(i, 20, 4, 4);
        }
    }
    HuPrcSleep(60);
}
/* 0x4D28 1236 B */
s32 fn_1_4D28(s32 playerNo, s32 area)
{
    s32 coin;
    s32 grp;
    W05AREA *work;
    s32 count;
    s32 randPay;
    s32 need;
    s32 rest;
    s32 forceF;
    s32 bidPay;
    f32 progress;
    f32 ratio;
    f32 level;
    f32 bid;

    work = &lbl_1_bss_20A0[area];
    grp = W05PlayerGrpGet(playerNo);
    progress = (f32)(GwSystem.turnNo - 1) / (GwSystem.turnMax - 1);
    if (progress > 1.0f) {
        progress = 1.0f;
    }
    level = progress * lbl_1_rodata_4F4[GwPlayer[playerNo].comDif];
    count = lbl_1_bss_22434->count[area * 4 + grp];
    need = (work->best + 1) - count;
    rest = MBPlayerGrpCoinGet(grp) - need;
    ratio = fn_1_51FC();
    if (0.0f != ratio) {
        randPay = work->weight * ratio - count;
    } else {
        randPay = rest * W05_RANDF();
    }
    bid = fn_1_52BC(playerNo, area);
    bidPay = need + 0.5f * bid * rest;
    coin = (1.0f - level) * randPay + level * bidPay;
    forceF = FALSE;
    if (GwPlayer[playerNo].biriQF && (GwPlayer[playerNo].walkNum * 3) / (f32)MBPlayerGrpCoinGet(grp) > 0.5f) {
        coin = MBPlayerGrpCoinGet(grp);
        forceF = TRUE;
        OSReport(lbl_1_data_4DC);
    }
    if (coin > 0) {
        if (coin > MBPlayerGrpCoinGet(grp)) {
            coin = MBPlayerGrpCoinGet(grp);
        }
        if (coin + count > 100) {
            coin = 100 - count;
        }
        if (work->best == coin + count) {
            if (MBPlayerGrpCoinGet(grp) > coin) {
                coin++;
            } else if (--coin <= 0) {
                return 0;
            }
        }
        if (!forceF && coin + count <= work->best) {
            coin = 0;
        }
    }
    return coin;
}
/* 0x51FC 192 B */
f32 fn_1_51FC(void)
{
    W05AREA *work = lbl_1_bss_20A0;
    f32 sum = 0.0f;
    s32 i;
    s32 total = 0;

    for (i = 0; i < 7; i++, work++) {
        sum += work->best;
        total += work->weight;
    }
    return sum / total;
}
/* 0x52BC 480 B */
f32 fn_1_52BC(s32 playerNo, s32 area)
{
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 grp = W05PlayerGrpGet(playerNo);
    s32 i;
    s32 rank;
    s32 newRank;
    s32 stars[4];
    f32 rate;
    f32 share;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        stars[i] = MBPlayerGrpStarGet(i);
    }
    rank = fn_1_549C(grp, stars);
    if (work->rank < 0) {
        return 1.0f;
    }
    if (work->rank - 1 != grp) {
        if (rank == 0) {
            return 1.0f;
        }
        stars[grp] += work->weight;
        if (work->rank > 0) {
            stars[work->rank - 1] -= work->weight;
        }
        newRank = fn_1_549C(grp, stars);
        if (rank > newRank) {
            rate = lbl_1_rodata_504[newRank];
        }
        share = work->weight / 3.0f;
        if (rate > share) {
            return rate;
        }
        return share;
    }
    return 0.0f;
}
/* 0x549C 168 B */
s16 fn_1_549C(s32 playerNo, s32 *values)
{
    s32 score[4];
    s32 i;
    s32 rank;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        score[i] = values[i] << 11;
    }
    rank = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (i != playerNo && score[playerNo] < score[i]) {
            rank++;
        }
    }
    return rank;
}
/* 0x5544 240 B */
void fn_1_5544(s32 area, s32 *rank)
{
    s32 i;
    s32 j;
    s32 count;
    s32 n;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        count = lbl_1_bss_22434->count[area * 4 + i];
        n = 0;
        for (j = 0; j < MBPlayerTurnNum; j++) {
            if (i != j) {
                if (count < lbl_1_bss_22434->count[area * 4 + j] || (count == lbl_1_bss_22434->count[area * 4 + j] && i > j)) {
                    n++;
                }
            }
        }
        rank[i] = n;
    }
}
/* 0x5634 128 B */
s32 fn_1_5634(s16 masuId)
{
    s16 target = MBMasuFlagFindPath(masuId, 7);
    s32 i;
    W05AREA *work = lbl_1_bss_20A0;

    for (i = 0; i < 7; i++, work++) {
        if (work->masuId == target) {
            break;
        }
    }
    return i;
}
/* 0x56B4 96 B */
s32 fn_1_56B4(s32 rank)
{
    s32 i;
    s32 count = 0;
    W05AREA *work = lbl_1_bss_20A0;

    for (i = 0; i < 7; i++, work++) {
        if (work->rank == rank + 1) {
            count++;
        }
    }
    return count;
}
/* 0x5714 3300 B */
/* Normal-mode area masu: pay W05AREA.need coins to take a free area (notes Flow "Area masu, normal mode"). */
void fn_1_5714(s32 playerNo, s16 masuId)
{
    HuVecF masuPos;
    HuVecF playerPos;
    HuVecF dir;
    char mes[16];
    char mes2[16];
    s16 players[3];
    s32 other;
    s32 owner;
    s32 count;
    s16 motId[2];
    s32 jingle;
    s32 i;
    s16 winId;
    W05AREA *work;
    s32 num;
    s32 grp;
    s32 choice;
    s32 area;
    s32 need;
    s32 pay;
    s32 areaNum;
    f32 zoom;

    pay = 0;
    work = lbl_1_bss_20A0;
    MBPlayerStopWait(playerNo);
    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    grp = W05PlayerGrpGet(playerNo);
    for (work = lbl_1_bss_20A0, i = 0; i < 7; i++, work++) {
        if (work->masuId == masuId) {
            break;
        }
    }
    area = i;
    MBMasuPosGet(masuId, &masuPos);
    PSVECSubtract(&work->camPos, &masuPos, &dir);
    for (i = 0; i < num; i++) {
        MBPlayerRotateStart(players[i], 180.0 * (atan2(dir.x, dir.z) / M_PI), 15);
    }
    owner = work->rank - 1;
    count = lbl_1_bss_22434->count[area * 4 + grp];
    need = work->need - count;
    sprintf(mes, lbl_1_data_310, need);
    if (work->rank != 0) {
        if (work->rank != playerNo + 1) {
            winId = MBWinCreate(1, 0x170036, 0);
        } else {
            winId = MBWinCreate(1, 0x170037, 0);
        }
        MBWinInsertMesSet(winId, MBPlayerNameMesGet(work->rank - 1), 0);
        MBWinWait(winId);
        return;
    }
    if (MBPlayerGrpCoinGet(grp) < need) {
        MBAudFXPlay(0x349);
        winId = MBWinCreate(1, 0x170056, 0);
        MBWinWait(winId);
        return;
    }
    MBWalkNumDispSet(playerNo, FALSE);
    do {
        MBAudFXPlay(0x348);
        winId = MBWinCreateChoice(2, 0x170055, 0, 0);
        MBWinInsertMesSet(winId, (u32)mes, 0);
        if (GwPlayer[playerNo].comF) {
            pay = need;
            if (MBPlayerGrpCoinGet(grp) < pay) {
                pay = MBPlayerGrpCoinGet(grp);
            }
            if (pay > 0) {
                MBComChoiceUpSet();
            } else {
                MBComChoiceDownSet();
            }
        }
        MBWinWait(winId);
        choice = MBWinChoiceGet(winId);
        if (choice == 2) {
            MBScrollExec(playerNo, TRUE);
        }
    } while (choice == 2);
    if (choice < 0 || choice == 1) {
        goto end;
    }
    MBPlayerPosGet(playerNo, &playerPos);
    playerPos.y = 200.0f + work->center.y;
    MBCameraPosViewSet(&playerPos, &lbl_1_rodata_514, NULL, 2000.0f, -1.0f, 30);
    MBCameraMotionWait();
    choice = need;
    lbl_1_bss_22434->count[area * 4 + grp] = choice;
    MBCoinAddExec(0, grp, -choice, 1, TRUE, TRUE, FALSE, TRUE, 1, 1);
    fn_1_3698(area);
    MBWipeFadeOut();
    HuPrcSleep(30);
    for (i = 0; i < num; i++) {
        MBPlayerRotYSet(players[i], 0.0f);
    }
    MBCameraPosViewSet(&work->center, MBCameraPlayerViewAngleGet(2), NULL, 4000.0f, -1.0f, -1);
    MBCameraMotionWait();
    fn_1_3780();
    MBWipeFadeIn();
    MBAudFXPlay(0x347);
    winId = MBWinCreate(1, 0x170038, 0);
    MBWinWait(winId);
    MBMusPauseFadeOut(0, TRUE, 1000);
    MBWipeDissolveFadeOut();
    MBCameraPlayerViewSet(playerNo, MBCameraPlayerViewAngleGet(2), NULL, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    jingle = MBMusJinglePlay(0x5F);
    for (i = 0; i < num; i++) {
        motId[i] = MBPlayerMotionCreate(players[i], 0xAA0030);
        MBPlayerMotionShiftSet(players[i], motId[i], 0.0f, 8.0f, 0);
    }
    MBPlayerStarSet(playerNo, MBPlayerStarGet(playerNo) + 1);
    MBAudFXPlay(0x347);
    winId = MBWinCreate(1, 0x170006, 0);
    MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
    MBMusJingleWait(jingle);
    MBMusPauseFadeOut(0, FALSE, 1000);
    MBWinWait(winId);
    for (i = 0; i < num; i++) {
        MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(30);
    for (i = 0; i < num; i++) {
        MBPlayerMotionKill(players[i], motId[i]);
    }
    areaNum = fn_1_56B4(playerNo);
    if (areaNum == 3) {
        MBAudFXPlay(0x347);
        winId = MBWinCreate(1, 0x170044, 0);
        MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
        MBWinPlayerDisable(winId, -1);
        MBWinWait(winId);
        MBSingleWin(playerNo);
    }
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, 0x170039, 0);
    sprintf(mes, lbl_1_data_310, fn_1_56B4(-1));
    sprintf(mes2, lbl_1_data_310, 3 - areaNum);
    MBWinInsertMesSet(winId, (u32)mes, 0);
    MBWinInsertMesSet(winId, (u32)mes2, 1);
    MBWinWait(winId);
    switch (areaNum) {
    default:
        if (areaNum >= fn_1_56B4(MBPlayerGrpFindOther(playerNo))) {
            winId = MBWinCreate(1, 0x17003A, 0);
        } else {
            winId = MBWinCreate(1, 0x17003B, 0);
        }
        MBWinWait(winId);
        break;
    case 2:
        if (fn_1_56B4(MBPlayerGrpFindOther(playerNo)) != 2) {
            winId = MBWinCreate(1, 0x17003C, 0);
        } else {
            winId = MBWinCreate(1, 0x17003D, 0);
        }
        MBWinWait(winId);
        break;
    }
    zoom = MBCameraViewZoomGet(2);
    MBCameraPlayerViewSet(playerNo, MBCameraPlayerViewAngleGet(2), NULL, zoom, -1.0f, 30);
    MBCameraMotionWait();
end:
    MBWalkNumDispSet(playerNo, TRUE);
}
/* 0x63F8 172 B */
s32 fn_1_63F8(s32 playerNo, s32 area)
{
    s32 grp;
    s32 count;
    s32 need;
    W05AREA *work;

    work = &lbl_1_bss_20A0[area];
    grp = W05PlayerGrpGet(playerNo);
    count = lbl_1_bss_22434->count[area * 4 + grp];
    need = work->need - count;
    if (need > MBPlayerGrpCoinGet(grp)) {
        need = MBPlayerGrpCoinGet(grp);
    }
    return need;
}
/* 0x64A4 1912 B */
/* Creates the per-group coin board of an area (one sprite group per group, sorted by coins paid). */
W05PLAYERGRP *fn_1_64A4(s32 area)
{
    W05AREA *areaWork = &lbl_1_bss_20A0[area];
    W05PLAYERGRP *work = &lbl_1_bss_2034;
    HUPROCESS *proc = HuPrcCurrentGet();
    s32 i;
    s32 j;

    fn_1_5544(area, work->rank);
    work->area = area;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        work->grp[i] = HuSprGrpCreate(9);
        HuSprGrpPosSet(work->grp[i], 230.4f, 25.6f + (240.0f + 0.8f * ((work->rank[i] - 2) * 64)));
        if (i == areaWork->rank - 1) {
            HuSprGrpMemberSet(work->grp[i], 0, HuSprCreate(lbl_1_bss_2004[8], (i + 1) * 256 + 16, 0));
            HuSprPosSet(work->grp[i], 0, -16.0f, 0.0f);
        } else {
            HuSprGrpMemberSet(work->grp[i], 0, HuSprCreate(lbl_1_bss_2004[0], (i + 1) * 256 + 16, 0));
        }
        if (!GWTeamFGet()) {
            HuSprGrpMemberSet(work->grp[i], 1, HuSprCreate(lbl_1_bss_2004[2], (i + 1) * 256 + 5, 0));
            HuSprBankSet(work->grp[i], 1, GwPlayer[i].charNo);
            HuSprPosSet(work->grp[i], 1, -64.0f, 0.0f);
        } else {
            HuSprGrpMemberSet(work->grp[i], 1, HuSprCreate(lbl_1_bss_2004[6], (i + 1) * 256 + 5, 0));
            {
                s32 playerNo = MBPlayerGrpFindPlayer(i, 0);
                s32 owner = GwPlayer[playerNo].ownerNo;

                HuSprBankSet(work->grp[i], 1, owner);
            }
            HuSprPosSet(work->grp[i], 1, -64.0f, 0.0f);
        }
        HuSprGrpMemberSet(work->grp[i], 2, HuSprCreate(lbl_1_bss_2004[4], (i + 1) * 256 + 5, 0));
        HuSprPosSet(work->grp[i], 2, -20.0f, 0.0f);
        HuSprScaleSet(work->grp[i], 2, 0.8f, 0.8f);
        if (W05PartyFGet()) {
            for (j = 0; j < 3; j++) {
                HuSprGrpMemberSet(work->grp[i], j + 6, HuSprCreate(lbl_1_bss_2004[5], (i + 1) * 256 + 5, 0));
                HuSprPosSet(work->grp[i], j + 6, -100.0f, j * 16 - 16);
                HuSprScaleSet(work->grp[i], j + 6, 0.75f, 0.75f);
                if (i == areaWork->rank - 1) {
                    if (j > areaWork->type) {
                        HuSprAttrSet(work->grp[i], j + 6, 4);
                    }
                } else {
                    HuSprAttrSet(work->grp[i], j + 6, 4);
                }
            }
        }
        for (j = 0; j < 3; j++) {
            HuSprGrpMemberSet(work->grp[i], j + 3, HuSprCreate(lbl_1_bss_2004[3], (i + 1) * 256 + 5, 0));
            HuSprPosSet(work->grp[i], j + 3, j * 30 + 8, 0.0f);
            if (i == areaWork->rank - 1) {
                HuSprBankSet(work->grp[i], j + 3, (lbl_1_bss_22434->count[area * 4 + i] / lbl_1_data_3D8[j]) % 10);
            } else {
                HuSprBankSet(work->grp[i], j + 3, (lbl_1_bss_22434->count[area * 4 + i] / lbl_1_data_3D8[j]) % 10 + 12);
            }
        }
        HuSprGrpDrawNoSet(work->grp[i], 32);
    }
    work->animProc = HuPrcChildCreate(fn_1_6C84, proc->prio, 0x4000, 0, MBMainProc);
    work->animProc->property = work;
    work->subProc = HuPrcChildCreate(fn_1_6EA8, proc->prio, 0x4000, 0, MBMainProc);
    work->subProc->property = work;
    return work;
}
/* fn_1_20BFC and fn_1_20DC0 belong to the capsule 0x10 code (0x1E38C..), which was a separate TU
 * in the original. */
/* 0x20BFC 292 B */
void fn_1_20BFC(s32 area, s32 *rank)
{
    s32 i;
    s32 j;
    s32 n;
    s32 count;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        count = lbl_1_bss_22444->count[area * 4 + i];
        n = 0;
        for (j = 0; j < MBPlayerTurnNum; j++) {
            if (i != j) {
                if (count < lbl_1_bss_22444->count[area * 4 + j] || (count == lbl_1_bss_22444->count[area * 4 + j] && i > j)) {
                    n++;
                }
            }
        }
        rank[i] = n;
    }
    for (i = 0; i < 4; i++) {
        OSReport(lbl_1_data_A2E, rank[i]);
    }
}
/* 0x20DC0 1420 B */
s32 fn_1_20DC0(s32 playerNo, s32 area, s32 coin)
{
    s32 i;
    s32 j;
    W05PLAYERGRP *ui;
    s32 result = 1;
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 savings = lbl_1_bss_22444->count[area * 4 + playerNo];
    s32 rank[4];
    f32 t;
    f32 from;
    f32 ofs;
    f32 s;
    f32 to;

    OSReport(lbl_1_data_A32, savings, coin);
    ui = fn_1_64A4(area);
    while (!fn_1_7020(ui)) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    result = coin;
    OSReport(lbl_1_data_A4A, result);
    if (result > 0) {
        for (j = 0; j < 3; j++) {
            HuSprColorSet(ui->grp[playerNo], j + 3, 192, 192, 192);
        }
        for (i = 0; i < result; i++) {
            lbl_1_bss_22444->count[area * 4 + playerNo]--;
            MBAudFXPlay(3);
            HuPrcSleep(4);
        }
    }
    fn_1_20BFC(area, rank);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (ui->rank[i] != rank[i]) {
            break;
        }
    }
    if (i < MBPlayerTurnNum) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            for (j = 0; j < 9; j++) {
                HuSprPriSet(ui->grp[i], j, ((rank[i] + 1) << 8) | (HuSprData[HuSprGrpData[ui->grp[i]].sprId[j]].prio & 0xFF));
            }
        }
        for (i = 0; i < 30u; i++) {
            t = i / 29.0f;
            for (j = 0; j < MBPlayerTurnNum; j++) {
                if (ui->rank[j] == rank[j]) {
                    continue;
                }
                if (ui->rank[j] < rank[j]) {
                    s = 0.0f;
                } else {
                    s = MBSinDeg(180.0f * t);
                }
                ofs = 96.0f * s;
                ofs = 0.0f;
                from = ui->rank[j] * 64;
                to = rank[j] * 64;
                HuSprGrpPosSet(ui->grp[j], 288.0f - 0.8f * (72.0f + ofs), 240.0f + 0.8f * ((-96.0f + from) + t * (to - from)));
            }
            HuPrcVSleep();
        }
        HuPrcSleep(30);
    }
    HuPrcSleep(30);
    fn_1_6C1C(ui);
    while (!fn_1_7020(ui)) {
        HuPrcVSleep();
    }
    return result;
}

/* 0x6C1C 104 B */
void fn_1_6C1C(W05PLAYERGRP *work)
{
    HUPROCESS *proc = HuPrcCurrentGet();

    work->animProc = HuPrcChildCreate(fn_1_6D70, proc->prio, 0x4000, 0, MBMainProc);
    work->animProc->property = work;
}
/* 0x6C84 236 B */
void fn_1_6C84(void)
{
    s32 i;
    s32 j;
    f32 t;
    W05PLAYERGRP *work;

    work = HuPrcCurrentGet()->property;
    for (i = 0; i < 12u; i++) {
        t = i / 11.0f;
        for (j = 0; j < MBPlayerTurnNum; j++) {
            HuSprGrpScaleSet(work->grp[j], 0.8f, 0.8f * t);
        }
        HuPrcVSleep();
    }
    work->animProc = NULL;
    HuPrcEnd();
}
/* 0x6D70 312 B */
void fn_1_6D70(void)
{
    W05PLAYERGRP *work = HuPrcCurrentGet()->property;
    s32 i;
    s32 j;
    f32 t;

    for (i = 0; i < 12u; i++) {
        t = 1.0f - i / 11.0f;
        for (j = 0; j < MBPlayerTurnNum; j++) {
            HuSprGrpScaleSet(work->grp[j], 0.8f, 0.8f * t);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        HuSprGrpKill(work->grp[i]);
    }
    HuPrcKill(work->subProc);
    work->subProc = NULL;
    work->animProc = NULL;
    HuPrcEnd();
}
/* 0x6EA8 376 B */
void fn_1_6EA8(void)
{
    W05PLAYERGRP *ui = HuPrcCurrentGet()->property;
    W05AREA *work = &lbl_1_bss_20A0[ui->area];
    s32 i;
    s32 j;
    BOOL topF;

    while (TRUE) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            topF = fn_1_74E0(ui->area, i);
            for (j = 0; j < 3; j++) {
                if (topF) {
                    HuSprBankSet(ui->grp[i], j + 3, (lbl_1_bss_22434->count[ui->area * 4 + i] / lbl_1_data_3D8[j]) % 10);
                } else {
                    HuSprBankSet(ui->grp[i], j + 3, (lbl_1_bss_22434->count[ui->area * 4 + i] / lbl_1_data_3D8[j]) % 10 + 12);
                }
            }
        }
        HuPrcVSleep();
    }
}
/* 0x7020 24 B */
#pragma dont_inline on
BOOL fn_1_7020(W05PLAYERGRP *work)
{
    return work->animProc == NULL;
}
#pragma dont_inline reset
/* 0x7038 656 B */
W05GRP *fn_1_7038(BOOL partyF, BOOL topF)
{
    W05GRP *work = &lbl_1_bss_202C;
    HUPROCESS *proc = HuPrcCurrentGet();
    s32 i;

    work->grp = HuSprGrpCreate(5);
    if (partyF) {
        HuSprGrpMemberSet(work->grp, 0, HuSprCreate(lbl_1_bss_2004[9], 0x110, 0));
    } else {
        HuSprGrpMemberSet(work->grp, 0, HuSprCreate(lbl_1_bss_2004[1], 0x110, 0));
    }
    HuSprGrpMemberSet(work->grp, 1, HuSprCreate(lbl_1_bss_2004[3], 0x105, 0));
    HuSprPosSet(work->grp, 1, -48.0f, 0.0f);
    HuSprBankSet(work->grp, 1, 10);
    for (i = 0; i < 3; i++) {
        HuSprGrpMemberSet(work->grp, i + 2, HuSprCreate(lbl_1_bss_2004[3], 0x105, 0));
        HuSprPosSet(work->grp, i + 2, i * 30 - 16, 0.0f);
        if (topF) {
            HuSprBankSet(work->grp, i + 2, (1 / lbl_1_data_3D8[i]) % 10);
        } else {
            HuSprBankSet(work->grp, i + 2, (1 / lbl_1_data_3D8[i]) % 10 + 12);
        }
    }
    HuSprGrpDrawNoSet(work->grp, 32);
    work->animProc = HuPrcChildCreate(fn_1_7330, proc->prio, 0x4000, 0, MBMainProc);
    work->animProc->property = work;
    return work;
}
/* 0x72C8 104 B */
void fn_1_72C8(W05GRP *work)
{
    HUPROCESS *proc = HuPrcCurrentGet();

    work->animProc = HuPrcChildCreate(fn_1_73F0, proc->prio, 0x4000, 0, MBMainProc);
    work->animProc->property = work;
}
/* 0x7330 192 B */
void fn_1_7330(void)
{
    s32 i;
    f32 t;
    W05GRP *work;

    work = HuPrcCurrentGet()->property;
    for (i = 0; i < 12u; i++) {
        t = i / 11.0f;
        HuSprGrpScaleSet(work->grp, 0.8f, 0.8f * t);
        HuPrcVSleep();
    }
    work->animProc = NULL;
    HuPrcEnd();
}
/* 0x73F0 216 B */
void fn_1_73F0(void)
{
    W05GRP *work = HuPrcCurrentGet()->property;
    s32 i;
    f32 t;

    for (i = 0; i < 12u; i++) {
        t = 1.0f - i / 11.0f;
        HuSprGrpScaleSet(work->grp, 0.8f, 0.8f * t);
        HuPrcVSleep();
    }
    work->animProc = NULL;
    HuSprGrpKill(work->grp);
    HuPrcEnd();
}
/* 0x74C8 24 B */
BOOL fn_1_74C8(W05GRP *work)
{
    return work->animProc == NULL;
}
/* 0x74E0 140 B */
BOOL fn_1_74E0(s32 area, s32 playerNo)
{
    s32 i;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (i != playerNo && lbl_1_bss_22434->count[area * 4 + playerNo] <= lbl_1_bss_22434->count[area * 4 + i]) {
            return FALSE;
        }
    }
    return TRUE;
}
/* 0x756C 4620 B */
/* Coin bid for an area: shows the bid counter (fn_1_7038) and the arrow sprites, reads the pad (COM: counts up to
 * target, then waits a random 12..23 frames), asks for confirmation, pays the coins one by one into count[area][grp],
 * then animates the coin board to the new ranks. Returns the coins paid, or -1 when cancelled with B. */
s32 fn_1_756C(s32 playerNo, s32 area, s32 target)
{
    typedef struct W05BidArrow_s {
        /* 0x00 */ f32 scale;
        /* 0x04 */ BOOL dispF;
    } W05BIDARROW;
    s32 bid = 1;
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 grp = W05PlayerGrpGet(playerNo);
    s32 count = lbl_1_bss_22434->count[area * 4 + grp];
    W05PLAYERGRP *board;
    W05GRP *counter;
    s16 arrowGrp;
    W05BIDARROW *arrow;
    s32 i;
    s32 j;
    u16 btn;
    f32 t;
    f32 y0;
    f32 ofs;
    f32 s;
    f32 y1;
    s16 choiceWinId;
    s16 winId;
    s32 prevBid;
    s32 timer;
    s32 choice;
    BOOL decideF;
    BOOL validF;
    s32 rank[4];
    char mes[16];
    HuVec2f pos;
    W05BIDARROW arrows[3];

    OSReport(lbl_1_data_4E7, count, target);
    board = fn_1_64A4(area);
    counter = fn_1_7038(work->rank - 1 == grp, bid + count > work->best);
    arrowGrp = HuSprGrpCreate(3);
    for (arrow = arrows, i = 0; i < 3; i++, arrow++) {
        HuSprGrpMemberSet(arrowGrp, i, HuSprCreate(lbl_1_bss_2004[7], 0x100, lbl_1_rodata_54C[i]));
        HuSprPosSet(arrowGrp, i, lbl_1_rodata_558[i].x, lbl_1_rodata_558[i].y);
        arrow->scale = 1.0f;
        if (i != 2) {
            arrow->dispF = TRUE;
        } else {
            arrow->dispF = FALSE;
            HuSprScaleSet(arrowGrp, i, 0.0f, 0.0f);
        }
    }
    HuSprGrpDrawNoSet(arrowGrp, 32);
    pos.x = 387.2f;
    pos.y = 25.6f + (240.0f + 0.8f * ((board->rank[grp] - 2) * 64));
    HuSprGrpPosSet(counter->grp, pos.x, pos.y);
    HuSprGrpPosSet(arrowGrp, pos.x, pos.y);
    while (board->animProc != NULL) {
        HuPrcVSleep();
    }
    timer = MBRandMod(12) + 12;
    do {
        winId = MBWinCreateHelp(0x170005);
        MBWinPadTrigInsertMesSet(winId, 0, 0);
        MBWinPadStkInsertMesSet(winId, 0, 1);
        MBWinPosGet(winId, &pos);
        MBWinPosSet(winId, pos.x, 352);
        do {
            if (!GwPlayer[playerNo].comF) {
                btn = MBPadBtnRep(playerNo);
                decideF = (MBPadBtnDown(playerNo) & PAD_BUTTON_A) != 0;
            } else {
                btn = 0;
                decideF = FALSE;
                if (bid < target) {
                    btn = PAD_BUTTON_UP;
                } else if (timer == 0) {
                    decideF = TRUE;
                } else {
                    timer--;
                }
            }
            prevBid = bid;
            if ((btn & PAD_BUTTON_DOWN) && bid > 1) {
                bid--;
            }
            if (GWPartyGet() != FALSE) {
                if ((btn & PAD_BUTTON_UP) && bid < MBPlayerGrpCoinGet(grp) && bid + count < 100) {
                    bid++;
                }
                validF = bid + count != work->best;
                arrows[1].dispF = !((bid == MBPlayerGrpCoinGet(grp) || bid + count == 100) || count + MBPlayerGrpCoinGet(grp) == work->best);
            } else {
                if ((btn & PAD_BUTTON_UP) && bid < MBPlayerGrpCoinGet(grp) && bid + count < work->need) {
                    bid++;
                }
                arrows[1].dispF = !(bid == MBPlayerGrpCoinGet(grp) || bid + count >= work->need);
                validF = TRUE;
            }
            arrows[2].dispF = bid != 1;
            if (btn & PAD_BUTTON_B) {
                bid = -1;
                break;
            }
            for (i = 0; i < 3; i++) {
                if (bid + count <= work->best) {
                    HuSprBankSet(counter->grp, i + 2, (bid / lbl_1_data_3D8[i]) % 10 + 12);
                } else {
                    HuSprBankSet(counter->grp, i + 2, (bid / lbl_1_data_3D8[i]) % 10);
                }
                if (!validF) {
                    HuSprColorSet(counter->grp, i + 2, 192, 192, 192);
                    arrows[0].dispF = FALSE;
                } else {
                    HuSprColorSet(counter->grp, i + 2, 255, 255, 255);
                    arrows[0].dispF = TRUE;
                }
            }
            if (bid != prevBid) {
                if (bid > prevBid) {
                    arrows[1].scale = 1.6f;
                } else {
                    arrows[2].scale = 1.6f;
                }
                MBAudFXPlay(0x25);
            }
            for (arrow = arrows, i = 0; i < 3; i++, arrow++) {
                if (!arrow->dispF) {
                    HuSprScaleSet(arrowGrp, i, 0.0f, 0.0f);
                    arrow->scale = 1.0f;
                } else {
                    HuSprScaleSet(arrowGrp, i, arrow->scale, arrow->scale);
                    if (arrow->scale > 1.0f) {
                        arrow->scale -= 0.2f;
                    }
                }
            }
            HuPrcVSleep();
        } while (!decideF || !validF);
        if (bid < 0) {
            MBAudFXPlay(0x28);
        } else {
            MBAudFXPlay(0x27);
        }
        HuSprScaleSet(arrowGrp, 1, 0.0f, 0.0f);
        HuSprScaleSet(arrowGrp, 2, 0.0f, 0.0f);
        MBWinKill(winId);
        if (bid < 0) {
            break;
        }
        sprintf(mes, lbl_1_data_310, bid);
        choiceWinId = MBWinCreateChoice(1, fn_1_398C(0x170004), 0, 0);
        MBWinInsertMesSet(choiceWinId, (u32)mes, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceLeftSet();
        }
        MBWinWait(choiceWinId);
        choice = MBWinChoiceGet(choiceWinId);
    } while (choice != 0);
    OSReport(lbl_1_data_4FF, bid);
    HuSprScaleSet(arrowGrp, 0, 0.0f, 0.0f);
    if (bid > 0) {
        for (i = 0; i < bid; i++) {
            lbl_1_bss_22434->count[area * 4 + grp]++;
            if (bid + count <= work->best) {
                for (j = 0; j < 3; j++) {
                    HuSprBankSet(counter->grp, j + 2, ((bid - (i + 1)) / lbl_1_data_3D8[j]) % 10 + 12);
                }
            } else {
                for (j = 0; j < 3; j++) {
                    HuSprBankSet(counter->grp, j + 2, ((bid - (i + 1)) / lbl_1_data_3D8[j]) % 10);
                }
            }
            MBAudFXPlay(3);
            HuPrcSleep(4);
        }
    }
    fn_1_72C8(counter);
    while (counter->animProc != NULL) {
        HuPrcVSleep();
    }
    fn_1_5544(area, rank);
    HuSprGrpAttrSet(counter->grp, HUSPR_ATTR_DISPOFF);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (board->rank[i] != rank[i]) {
            break;
        }
    }
    if (i < MBPlayerTurnNum) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            for (j = 0; j < 9; j++) {
                HuSprPriSet(board->grp[i], j,
                    ((rank[i] + 1) << 8) | (u8)HuSprData[HuSprGrpData[board->grp[i]].sprId[j]].prio);
            }
        }
        for (i = 0; i < 30u; i++) {
            t = i / 29.0f;
            for (j = 0; j < MBPlayerTurnNum; j++) {
                if (board->rank[j] == rank[j]) {
                    continue;
                }
                if (board->rank[j] < rank[j]) {
                    s = 0.0f;
                } else {
                    s = MBSinDeg(180.0f * t);
                }
                ofs = 96.0f * s;
                ofs = 0.0f;
                y0 = board->rank[j] * 64;
                y1 = rank[j] * 64;
                HuSprGrpPosSet(board->grp[j], 288.0f - 0.8f * (72.0f + ofs), 240.0f + 0.8f * (-96.0f + y0 + t * (y1 - y0)));
            }
            HuPrcVSleep();
        }
        HuPrcSleep(30);
    }
    fn_1_6C1C(board);
    while (board->animProc != NULL) {
        HuPrcVSleep();
    }
    HuSprGrpKill(arrowGrp);
    return bid;
}
/* 0x8778 1004 B */
void fn_1_8778(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    s32 activeNum;

    if (eff->mode == 0) {
        eff->blendMode = MB_EFFECT_BLEND_ADDCOL;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->scale = 0.0f;
            data->time = -MBRandMod(30) - 30;
            data->activeF = 0;
        }
        eff->mode = 1;
        eff->time = 0;
    }
    activeNum = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF < 0) {
            continue;
        }
        if (data->time < 0) {
            if (++data->time != 0) {
                continue;
            }
            data->pos.x = 100.0f * (1.8f * W05_RANDF()) - 90.0f;
            data->pos.y = 100.0f * (1.8f * W05_RANDF()) - 90.0f;
            data->pos.z = 100.0f * (1.8f * W05_RANDF()) - 90.0f;
            data->scale = 20.0f + 20.0f * W05_RANDF();
            data->color = lbl_1_rodata_58C[MBRandMod(3)];
            data->time++;
            data->activeF = 30;
        }
        data->pos.y -= 1.0f / 3.0f;
        data->color.a = 255.0f * data->activeF / 30.0f;
        if (--data->activeF == 0) {
            if (eff->time != 0) {
                data->activeF = -1;
                continue;
            }
            data->time = -1;
        }
        activeNum++;
    }
    if (eff->count > 60) {
        eff->time = 1;
    }
    if (activeNum == 0 && eff->time != 0) {
        eff->mode = 0;
        eff->time = 0;
        eff->count = 0;
        MBEffectDispSet2(eff->modelId, FALSE);
    }
}
/* 0x8B64 252 B */
void fn_1_8B64(void)
{
    W05AREA *work = lbl_1_bss_20A0;
    s32 i;
    f32 speed;
    f32 target;

    for (i = 0; i < 7; i++, work++) {
        speed = MBMotionSpeedGet(work->motModel);
        target = 1.0f + 4.0f * lbl_1_bss_223EC;
        if (speed != target) {
            if (speed < target) {
                speed += 0.01f;
                if (speed > target) {
                    speed = target;
                }
            } else {
                speed -= 0.01f;
                if (speed < target) {
                    speed = target;
                }
            }
        }
        MBMotionSpeedSet(work->motModel, speed);
    }
}
/* 0x8C60 76 B */
void fn_1_8C60(s16 area, BOOL dispF)
{
    W05AREA *work = &lbl_1_bss_20A0[area];

    MBModelDispSet(work->model, dispF);
}
/* 0x8CAC 100 B */
void fn_1_8CAC(BOOL dispF)
{
    s32 i;

    for (i = 0; i < 7; i++) {
        fn_1_8C60(i, dispF);
    }
}
/* 0x8D10 532 B */
f32 fn_1_8D10(s16 area, HuVecF *pos)
{
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 i;
    HuVecF d;
    f32 dist;
    f32 t;

    lbl_1_bss_2000 = (work->type != 2) ? lbl_1_rodata_5AC : lbl_1_rodata_5C4;
    d.x = pos->x - work->center.x;
    d.y = 0.0f;
    d.z = pos->z - work->center.z;
    dist = PSVECMag(&d);
    for (i = 0; i < 3; i++) {
        if (dist < lbl_1_bss_2000[i].dist) {
            break;
        }
    }
    if (i == 0) {
        return work->center.y + lbl_1_bss_2000[i].height;
    }
    if (i > 0 && i < 3) {
        t = (lbl_1_bss_2000[i].dist - dist) / (lbl_1_bss_2000[i].dist - lbl_1_bss_2000[i - 1].dist);
        return work->center.y + lbl_1_bss_2000[i].height + t * (lbl_1_bss_2000[i - 1].height - lbl_1_bss_2000[i].height);
    }
    return work->center.y + lbl_1_bss_2000[2].height;
}
/* 0x8F24 1156 B */
void fn_1_8F24(s32 mode)
{
    s32 playerNo = GwSystem.turnPlayerNo;
    W05AREA *work = lbl_1_bss_20A0;
    s16 *grp = lbl_1_bss_1FF0;
    s32 grpNo = W05PlayerGrpGet(playerNo);
    s32 i;
    s32 j;

    switch (mode) {
    case 0:
        for (i = 0; i < 7; i++, work++, grp++) {
            HuSprGrpScaleSet(*grp, 0.0f, 0.0f);
        }
        break;
    case 2:
        for (i = 0; i < 7; i++, work++, grp++) {
            if ((work->rank != 0 && GWPartyGet() != FALSE) || GWPartyGet() == FALSE) {
                HuSprGrpScaleSet(*grp, 0.5f, 0.5f);
                HuSprAttrReset(*grp, 0, HUSPR_ATTR_DISPOFF);
                if (!GWTeamFGet()) {
                    HuSprBankSet(*grp, 0, GwPlayer[playerNo].charNo);
                } else {
                    HuSprBankSet(*grp, 0, W05GrpOwnerGet(grpNo));
                }
                if (work->rank == grpNo + 1) {
                    HuSprColorSet(*grp, 0, 255, 255, 255);
                } else {
                    HuSprColorSet(*grp, 0, 128, 128, 128);
                }
                for (j = 0; j < 3; j++) {
                    HuSprBankSet(*grp, j + 1, (lbl_1_bss_22434->count[i * 4 + grpNo] / lbl_1_data_3D8[j]) % 10);
                }
            } else {
                HuSprGrpScaleSet(*grp, 0.5f, 0.5f);
                HuSprAttrSet(*grp, 0, HUSPR_ATTR_DISPOFF);
            }
        }
        break;
    case 1:
        for (i = 0; i < 7; i++, work++, grp++) {
            if (work->rank != 0) {
                HuSprGrpScaleSet(*grp, 0.5f, 0.5f);
                HuSprAttrReset(*grp, 0, HUSPR_ATTR_DISPOFF);
                if (!GWTeamFGet()) {
                    HuSprBankSet(*grp, 0, GwPlayer[work->rank - 1].charNo);
                } else {
                    HuSprBankSet(*grp, 0, W05GrpOwnerGet(work->rank - 1));
                }
                HuSprColorSet(*grp, 0, 255, 255, 255);
                for (j = 0; j < 3; j++) {
                    HuSprBankSet(*grp, j + 1, (lbl_1_bss_22434->count[i * 4 + (work->rank - 1)] / lbl_1_data_3D8[j]) % 10);
                }
            } else {
                HuSprGrpScaleSet(*grp, 0.5f, 0.5f);
                HuSprAttrSet(*grp, 0, HUSPR_ATTR_DISPOFF);
            }
        }
        break;
    }
}
/* 0x93A8 540 B */
void fn_1_93A8(s32 mode)
{
    s32 playerNo = GwSystem.turnPlayerNo;
    W05AREA *work = lbl_1_bss_20A0;
    s16 *grp = lbl_1_bss_1FF0;
    s32 grpNo = W05PlayerGrpGet(playerNo);
    s32 i;
    s32 j;

    switch (mode) {
    case 0:
        for (i = 0; i < 7; i++, work++, grp++) {
            HuSprGrpScaleSet(*grp, 0.0f, 0.0f);
        }
        break;
    case 1:
    case 2:
        for (i = 0; i < 7; i++, work++, grp++) {
            if (work->rank != 0) {
                HuSprAttrReset(*grp, 0, HUSPR_ATTR_DISPOFF);
                HuSprBankSet(*grp, 0, GwPlayer[work->rank - 1].charNo);
                HuSprColorSet(*grp, 0, 255, 255, 255);
                for (j = 1; j < 3; j++) {
                    HuSprAttrSet(*grp, j + 1, HUSPR_ATTR_DISPOFF);
                }
            } else {
                for (j = 1; j < 3; j++) {
                    HuSprBankSet(*grp, j + 1, (work->need / lbl_1_data_3D8[j]) % 10);
                    HuSprAttrReset(*grp, j + 1, HUSPR_ATTR_DISPOFF);
                }
                HuSprAttrSet(*grp, 0, HUSPR_ATTR_DISPOFF);
            }
            HuSprGrpScaleSet(*grp, 0.5f, 0.5f);
        }
        break;
    }
}
/* 0x95C4 92 B */
void fn_1_95C4(s32 arg)
{
    BOOL partyF = GwSystem.partyF;

    if (partyF) {
        fn_1_8F24(arg);
    } else {
        fn_1_93A8(arg);
    }
}
/* 0x9620 888 B */
void fn_1_9620(void)
{
    W05AREA *work = lbl_1_bss_20A0;
    s16 *grp = lbl_1_bss_1FF0;
    s32 i;
    s32 j;
    HuVecF pos;

    for (i = 0; i < 7; i++, work++, grp++) {
        *grp = HuSprGrpCreate(7);
        Hu3D3Dto2D(&work->center, 1, &pos);
        HuSprGrpPosSet(*grp, pos.x, pos.y);
        HuSprGrpScaleSet(*grp, 0.5f, 0.5f);
        if (!GWTeamFGet()) {
            HuSprGrpMemberSet(*grp, 0, HuSprCreate(lbl_1_bss_2004[2], 0x100, 0));
            if (W05PartyFGet()) {
                HuSprPosSet(*grp, 0, -40.0f, 0.0f);
            }
        } else {
            HuSprGrpMemberSet(*grp, 0, HuSprCreate(lbl_1_bss_2004[6], 0x100, 0));
            HuSprPosSet(*grp, 0, -40.0f, 0.0f);
        }
        for (j = 0; j < 3; j++) {
            HuSprGrpMemberSet(*grp, j + 1, HuSprCreate(lbl_1_bss_2004[3], 0x100, 0));
            if (W05PartyFGet()) {
                HuSprPosSet(*grp, j + 1, j * 30 + 8, 0.0f);
            } else {
                if (j == 0) {
                    HuSprAttrSet(*grp, 1, HUSPR_ATTR_DISPOFF);
                }
                HuSprPosSet(*grp, j + 1, j * 30 - 45, 0.0f);
            }
            HuSprBankSet(*grp, j + 1, 0);
        }
        if (W05PartyFGet()) {
            for (j = 0; j < 3; j++) {
                HuSprGrpMemberSet(*grp, j + 4, HuSprCreate(lbl_1_bss_2004[5], 0x100, 0));
                HuSprPosSet(*grp, j + 4, j * 20 + 6, -36.0f);
                if (j > work->weight - 1) {
                    HuSprAttrSet(*grp, j + 4, HUSPR_ATTR_DISPOFF);
                }
            }
        }
    }
    fn_1_95C4(1);
}
/* 0x9998 84 B */
void fn_1_9998(void)
{
    s16 *grp = lbl_1_bss_1FF0;
    s32 i;

    for (i = 0; i < 7; i++, grp++) {
        HuSprGrpKill(*grp);
    }
}
/* 0x99EC 636 B */
void fn_1_99EC(void)
{
    W05GATE *gate = lbl_1_bss_1E10;
    s32 i;
    s32 count[2];
    HuVecF pos;
    Mtx mtx;

    count[0] = count[1] = 0;
    for (i = 0; i < 12; i++, gate++) {
        gate->no = lbl_1_rodata_614[i];
        gate->side = lbl_1_rodata_5E4[i];
        gate->group = count[gate->side]++;
        gate->model = MBModelCreate(lbl_1_rodata_644[gate->side], NULL, FALSE);
        MBModelAttrSet(gate->model, 0x40000002);
        Hu3DMotionCalc(MBModelIDGet(gate->model));
        Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_223F0[0]), lbl_1_data_580[i], mtx);
        Hu3DModelObjPosGet(MBModelIDGet(gate->model), lbl_1_data_5B0, &pos);
        PSMTXMultVec(mtx, &pos, &gate->masuPos);
        gate->onF = 0;
        gate->height = 0.0f;
        gate->vel = 0.0f;
        MBModelHookSet(lbl_1_bss_223F0[0], lbl_1_data_580[i], gate->model);
        if (gate->side == 0) {
            gate->masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(gate->group + 1, 0x1C0), 0x1C0);
            if (!(lbl_1_bss_22434->gateF & (1 << gate->no))) {
                MBMotionTimeSet(gate->model, MBMotionMaxTimeGet(gate->model));
            } else {
                MBMasuMoveFlagSet(gate->masuId, 0x2000);
            }
        } else {
            gate->masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(gate->group + 1, 0x3800), 0x3800);
            if (lbl_1_bss_22434->gateF & (1 << gate->no)) {
                MBMotionTimeSet(gate->model, MBMotionMaxTimeGet(gate->model));
            } else {
                MBMasuMoveFlagSet(gate->masuId, 0x2000);
            }
        }
    }
}
/* 0x9C68 4 B */ void fn_1_9C68(void) {}
/* 0x9C6C 488 B */
void fn_1_9C6C(s32 playerNo, s16 masuId)
{
    W05GATE *gate;
    W05GATE *other;
    s32 i;

    omVibrate(playerNo, 20, 4, 4);
    if (MBPlayerMoveFlagTeamCheck2(playerNo)) {
        for (gate = lbl_1_bss_1E10, i = 0; i < 12; i++, gate++) {
            if (gate->masuId == masuId) {
                break;
            }
        }
        for (other = lbl_1_bss_1E10, i = 0; i < 12; i++, other++) {
            if (other->side == (gate->side ^ 1) && other->no == gate->no && other->group == gate->group) {
                break;
            }
        }
        MBModelAttrReset(gate->model, 0x40000002);
        MBMotionSpeedSet(gate->model, -2.0f);
        MBAudFXPlay(0x4C0);
        MBMasuMoveFlagSet(gate->masuId, 0x2000);
        MBModelAttrReset(other->model, 0x40000002);
        MBMotionSpeedSet(other->model, 2.0f);
        MBMasuMoveFlagReset(other->masuId, 0x2000);
        if (gate->side == 0) {
            lbl_1_bss_22434->gateF |= 1 << gate->no;
        } else {
            lbl_1_bss_22434->gateF &= ~(1 << gate->no);
        }
    }
}
/* 0x9E54 496 B */
void fn_1_9E54(void)
{
    W05GATE *gate = lbl_1_bss_1E10;
    s32 i;
    s32 j;
    f32 accel;
    f32 damp;

    for (i = 0; i < 12; i++, gate++) {
        for (j = 0; j < MBPlayerNum; j++) {
            if (gate->masuId == GwPlayer[j].masuId) {
                break;
            }
        }
        accel = -980.0f;
        if (j < MBPlayerNum) {
            damp = 10.0f;
            if (!gate->onF) {
                gate->onF = TRUE;
                accel -= 50000.0f;
            }
        } else {
            damp = 1.0f;
            gate->onF = FALSE;
        }
        accel += (-300.0f * gate->height - 40.0f * gate->vel) / damp;
        gate->vel += 0.016666668f * accel;
        gate->height += 0.016666668f * gate->vel;
        MBModelPosSet(gate->model, 0.0f, 150.0f + gate->height, 0.0f);
        MBMasuPosSet(gate->masuId, gate->masuPos.x, 150.0f + (gate->masuPos.y + gate->height), gate->masuPos.z);
    }
}
/* 0xA044 384 B */
void fn_1_A044(void)
{
    W05HOOKOBJ *work = &lbl_1_bss_1DF4;
    s32 i;
    s32 type;

    work->model = MBModelCreate(0xF50017, NULL, FALSE);
    MBModelAttrSet(work->model, 0x40000002);
    Hu3DMotionCalc(MBModelIDGet(work->model));
    Hu3DModelObjPosGet(MBModelIDGet(work->model), lbl_1_data_491, &work->hookPos);
    work->hookPos.y += 10.0f;
    type = (GWTeamFGet() == FALSE) ? 0 : 1;
    work->markModel = MBModelCreate(lbl_1_rodata_668[type], NULL, TRUE);
    MBModelAttrSet(work->markModel, 0x40000001);
    MBModelDispSet(work->markModel, FALSE);
    for (i = 0; i < 3; i++) {
        work->masuId[i] = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(i + 1, 0x1C000), 0x1C000);
    }
    work->effModel = fn_1_16B0();
    MBModelDispSet(work->effModel, FALSE);
}
/* 0xA1C4 4 B */ void fn_1_A1C4(void) {}
/* 0xA1C8 3724 B */
/* Hook masu: pay 10 coins to ride the hook to one of the three hook masu at random (notes Flow "Hook masu"). */
void fn_1_A1C8(s32 playerNo, s16 masuId)
{
    HuVecF ctrl[3];
    HuVecF masuPos;
    HuVecF playerPos;
    HuVecF pos;
    HuVecF tmp;
    HuVecF startPos;
    HuVecF dir;
    s16 players[3];
    W05HOOKOBJ *work;
    s32 i;
    s32 sum;
    s32 other;
    s32 target;
    s16 winId;
    s32 num;
    s32 grp;
    s32 value;
    s32 choice;
    f32 angle;
    f32 zoom;

    work = &lbl_1_bss_1DF4;
    MBPlayerStopWait(playerNo);
    MBWalkNumDispSet(playerNo, FALSE);
    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    players[num] = -1;
    grp = W05PlayerGrpGet(playerNo);
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(players[i], &playerPos);
        PSVECSubtract(&work->hookPos, &playerPos, &dir);
        angle = 180.0 * (atan2(dir.x, dir.z) / M_PI);
        MBPlayerRotateStart(players[i], angle, 15);
    }
    if (MBPlayerGrpCoinGet(grp) < 10) {
        winId = MBWinCreate(1, 0x170021, 16);
        MBWinWait(winId);
        goto end;
    }
    MBMasuPosGet(masuId, &masuPos);
    MBMasuPosGet(masuId, &masuPos);
    pos.x = 500.0f + masuPos.x;
    pos.y = masuPos.y;
    pos.z = masuPos.z;
    ctrl[0] = work->hookPos;
    startPos = ctrl[0];
    fn_1_1154(work->effModel);
    MBMotionSet(work->effModel, 1, 0x40000001);
    MBModelRotYSet(work->effModel, 0.0f);
    MBModelPosSetV(work->effModel, &ctrl[0]);
    MBModelAttrReset(work->model, 0x40000002);
    MBMotionTimeSet(work->model, 0.0f);
    MBMotionStartEndSet(work->model, 0, 48);
    MBMotionSpeedSet(work->model, 1.0f);
    MBAudFXPlay(0x430);
    ctrl[1].x = ctrl[0].x;
    ctrl[1].y = ctrl[0].y;
    ctrl[1].z = 350.0f + ctrl[0].z;
    ctrl[2].x = ctrl[0].x - 300.0f;
    ctrl[2].y = ctrl[0].y;
    ctrl[2].z = 400.0f + ctrl[0].z;
    HuPrcSleep(24);
    fn_1_1278(fn_1_12A0, (s32)ctrl, 60);
    fn_1_15C4();
    MBMotionSpeedSet(work->effModel, 1.0f);
    MBMotionShiftSet(work->effModel, 3, 0.0f, 8.0f, 0x40000001);
    do {
        MBAudFXPlay(0x362);
        winId = MBWinCreateChoice(2, 0x170020, 16, 0);
        MBWinChoiceGet(winId);
        if (GWPartyGet() != FALSE) {
            target = fn_1_4D28(playerNo, fn_1_5634(masuId));
            sum = 0;
            for (i = 0; i < 3; i++) {
                sum += fn_1_4D28(playerNo, fn_1_5634(work->masuId[i]));
            }
            sum /= 3;
            OSReport(lbl_1_data_5B6, target, sum);
            if (GwPlayer[playerNo].comF) {
                if (sum > target) {
                    MBComChoiceUpSet();
                } else {
                    MBComChoiceDownSet();
                }
            }
        } else {
            target = fn_1_63F8(playerNo, fn_1_5634(masuId));
            if (target == 0) {
                target = 1000;
            }
            if (target <= MBPlayerGrpCoinGet(grp)) {
                MBComChoiceDownSet();
            } else {
                sum = 0;
                for (i = 0; i < 3; i++) {
                    value = fn_1_63F8(playerNo, fn_1_5634(work->masuId[i]));
                    sum += (value > 0) ? value : 1000;
                }
                sum /= 3;
                OSReport(lbl_1_data_5B6, target, sum);
                if (GwPlayer[playerNo].comF) {
                    if (target == sum) {
                        if (MBRandMod(100) < 50) {
                            MBComChoiceUpSet();
                        } else {
                            MBComChoiceDownSet();
                        }
                    } else if (sum < target) {
                        MBComChoiceUpSet();
                    } else {
                        MBComChoiceDownSet();
                    }
                }
            }
        }
        MBWinWait(winId);
        choice = MBWinChoiceGet(winId);
        if (choice == 2) {
            MBScrollExec(playerNo, TRUE);
        }
    } while (choice == 2);
    if (choice < 0 || choice == 1) {
        MBMotionShiftSet(work->effModel, 1, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x364);
        winId = MBWinCreate(1, 0x170022, 16);
        MBWinWait(winId);
        tmp = ctrl[0];
        ctrl[0] = ctrl[2];
        ctrl[2] = tmp;
        fn_1_1278(fn_1_12A0, (s32)ctrl, 60);
        HuPrcSleep(48);
        MBMotionSpeedSet(work->model, -2.0f);
        MBAudFXPlay(0x431);
        fn_1_15C4();
        HuPrcSleep(6);
        fn_1_11D8();
    } else {
        MBMotionShiftSet(work->effModel, 1, 0.0f, 8.0f, 0x40000001);
        MBCoinAddExec(0, grp, -10, 1, TRUE, TRUE, FALSE, TRUE, 1, 1);
        MBStatusDispSetAll(FALSE);
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        tmp = ctrl[0];
        ctrl[0] = ctrl[2];
        ctrl[2] = tmp;
        ctrl[2].z -= 400.0f;
        fn_1_1278(fn_1_12A0, (s32)ctrl, 60);
        HuPrcSleep(12);
        MBTamagoEnableSet(FALSE);
        MBPlayerCmdProcCreate(playerNo);
        MBPlayerCmdProcCreate(other);
        MBPlayerCmdWaitPush(other, 24);
        MBPlayerCmdMoveToVPush(playerNo, 5, 24, &ctrl[0]);
        MBPlayerCmdMoveToVPush(other, 5, 24, &ctrl[0]);
        MBPlayerCmdCallPush(playerNo, fn_1_B054, (s32)ctrl, 48);
        MBPlayerCmdCallPush(other, fn_1_B054, (s32)ctrl, 48);
        MBPlayerCmdWaitPush(playerNo, 12);
        MBPlayerCmdWaitPush(other, 12);
        MBPlayerCmdProcStart(playerNo);
        MBPlayerCmdProcStart(other);
        MBPlayerCmdProcWait(playerNo);
        MBPlayerCmdProcWait(other);
        fn_1_15C4();
        MBPlayerCmdEnd(playerNo);
        MBPlayerCmdEnd(other);
        MBMotionStartEndSet(work->model, 0, 110);
        MBAudFXPlay(0x431);
        for (i = 0; i < num; i++) {
            MBPlayerDispSet(players[i], FALSE);
        }
        fn_1_11D8();
        pos.x = startPos.x;
        pos.y = 900.0f + startPos.y;
        pos.z = startPos.z;
        MBCameraPosViewSet(&pos, MBCameraPlayerViewAngleGet(2), NULL, 4000.0f, -1.0f, 30);
        MBCameraMotionWait();
        MBAudFXPlay(0x363);
        winId = MBWinCreate(1, 0x170023, 16);
        MBWinWait(winId);
        MBMotionStartEndSet(work->model, 0, MBMotionMaxTimeGet(work->model));
        MBAudFXPlay(0x4C3);
        fn_1_B1E0(playerNo, 3.0f * W05_RANDF());
        MBStatusDispSetAll(TRUE);
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        MBTamagoEnableSet(TRUE);
    }
    zoom = MBCameraViewZoomGet(2);
    MBCameraPlayerViewSet(playerNo, MBCameraPlayerViewAngleGet(2), NULL, zoom, -1.0f, 30);
    MBCameraMotionWait();
end:
    MBWalkNumDispSet(playerNo, TRUE);
}
/* 0xB054 396 B */
void fn_1_B054(s32 playerNo, HuVecF *pts, s32 frames)
{
    HuVecF *ctrl;
    s32 i;
    s32 n;
    f32 t;
    HuVecF pos;
    HuVecF prev;
    HuVecF dir;

    n = frames;
    ctrl = pts;
    MBPlayerMotionShiftSet(playerNo, 3, 0.0f, 8.0f, 0x40000001);
    prev = ctrl[0];
    for (i = 1; i < n; i++) {
        t = (f32)i / (f32)n;
        MBBezierCalcV(&ctrl[0], &ctrl[1], &ctrl[2], &pos, t);
        PSVECSubtract(&pos, &prev, &dir);
        MBPlayerRotYSet(playerNo, 180.0 * (atan2(dir.x, dir.z) / M_PI));
        prev = pos;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
}
/* N-point Bezier by de Casteljau. */
static inline void W05BezierCalcN(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF *work = W05DLMalloc(n * sizeof(HuVecF));
    s32 j;
    s32 k;

    memcpy(work, pts, n * sizeof(HuVecF));
    for (j = 1; j < n; j++) {
        for (k = 0; k < n - j; k++) {
            work[k].x = work[k].x + t * (work[k + 1].x - work[k].x);
            work[k].y = work[k].y + t * (work[k + 1].y - work[k].y);
            work[k].z = work[k].z + t * (work[k + 1].z - work[k].z);
        }
    }
    *out = work[0];
    W05Free(work);
}

/* 0xB1E0 2052 B */
/* Hook ride: the player (and partner) fly along lbl_1_data_5C8[hookNo] under the hook model, then jump down the path to the next shown masu. */
void fn_1_B1E0(s32 playerNo, s32 hookNo)
{
    HuVecF pos;
    s16 path[5];
    s16 players[3];
    s16 motId[2];
    W05HOOKOBJ *work;
    s32 other;
    s32 num;
    s32 i;
    s32 l;
    s32 len;
    s16 masuId;
    s32 seNo;
    f32 t;
    f32 scale;
    f32 tpLvl;

    work = &lbl_1_bss_1DF4;
    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    players[num] = -1;
    MBModelDispSet(work->markModel, TRUE);
    MBModelTPLvlSet(work->markModel, 1.0f);
    HuPrcSleep(39);
    for (i = 0; i < num; i++) {
        GwPlayer[players[i]].masuIdNext = work->masuId[hookNo];
        motId[i] = MBPlayerMotionCreate(players[i], 0xAA0068);
        MBPlayerMotionSet(players[i], motId[i], 0x40000001);
        MBPlayerRotYSet(players[i], 0.0f);
        MBPlayerDispSet(players[i], TRUE);
        omVibrate(players[i], 20, 4, 4);
    }
    seNo = MBAudFXPlay(0x4C4);
    MBCameraPlayerViewSet(playerNo, NULL, NULL, 2400.0f, -1.0f, 12);
    for (i = 0; i < 600u; i++) {
        t = sin(M_PI * (90.0f * i / 659.0f) / 180.0);
        W05BezierCalcN(lbl_1_data_5C8[hookNo] + 1, lbl_1_rodata_688[hookNo] - 2, &pos, t);
        for (l = 0; l < num; l++) {
            MBPlayerPosSet(players[l], pos.x, pos.y - 100.0f * (2.0f * l), pos.z);
        }
        MBModelPosSet(work->markModel, pos.x, 100.0f + pos.y, pos.z);
        scale = i / 48.0f;
        if (scale > 1.0f) {
            scale = 1.0f;
        }
        MBModelScaleSet(work->markModel, scale, 1.0f, scale);
        HuPrcVSleep();
    }
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdMasuJumpPush(playerNo, 5, 30, work->masuId[hookNo]);
    MBPlayerCmdMasuJumpPush(other, 5, 30, work->masuId[hookNo]);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBAudFXStop(seNo);
    for (i = 0; i < 30u; i++) {
        tpLvl = i / 29.0f;
        MBModelTPLvlSet(work->markModel, 1.0f - tpLvl);
        HuPrcVSleep();
    }
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    for (i = 0; i < num; i++) {
        GwPlayer[players[i]].masuId = work->masuId[hookNo];
    }
    MBModelDispSet(work->markModel, FALSE);
    MBModelHookReset(MBPlayerModelGet(playerNo));
    len = 0;
    masuId = work->masuId[hookNo];
    do {
        path[len++] = masuId;
        masuId = MBMasuLinkGet(masuId, 0);
    } while (!MBMasuDispCheck(masuId));
    for (i = 0; i < num; i++) {
        GwPlayer[players[i]].masuIdNext = path[len - 1];
    }
    HuPrcSleep(1);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 24);
    for (i = 1; i < len; i++) {
        MBPlayerCmdMasuJumpPush(playerNo, 5, 24, path[i]);
        MBPlayerCmdMasuJumpPush(other, 5, 24, path[i]);
    }
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    for (i = 0; i < num; i++) {
        MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
    }
    for (i = 0; i < num; i++) {
        MBPlayerMotionKill(players[i], motId[i]);
    }
    for (i = 0; i < num; i++) {
        GwPlayer[players[i]].masuId = path[len - 1];
    }
}
/* 0xB9E4 324 B */
void fn_1_B9E4(void)
{
    W05PROP *prop = lbl_1_bss_1C54;
    s32 i;

    lbl_1_bss_1DF0 = MBModelCreate(0xF50016, NULL, FALSE);
    MBMotionSpeedSet(lbl_1_bss_1DF0, 0.0f);
    for (i = 0; i < 10; i++, prop++) {
        prop->model = MBModelCreate(0xF50013, lbl_1_rodata_6A0, TRUE);
        MBMotionSet(prop->model, 0, 0x40000001);
        MBModelScaleSet(prop->model, 0.8f, 0.8f, 0.8f);
    }
    lbl_1_bss_1DE4.x = 960.0f;
    lbl_1_bss_1DE4.y = 0.0f;
    lbl_1_bss_1DE4.z = 3400.0f;
    fn_1_BDD0();
    lbl_1_bss_1760 = NULL;
    fn_1_BB2C();
}
/* 0xBB28 4 B */ void fn_1_BB28(void) {}
/* 0xBB2C 112 B */
void fn_1_BB2C(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();

    if (!lbl_1_bss_1760) {
        lbl_1_bss_1760 = HuPrcChildCreate(fn_1_BB9C, proc->prio, 0x6000, 0, MBMainProc);
    }
}
/* 0xBB9C 564 B */
void fn_1_BB9C(void)
{
    W05PROP *prop = lbl_1_bss_1C54;
    s32 i;
    W05CELLPOS cell;

    memset(lbl_1_bss_1BF4, 0, sizeof(lbl_1_bss_1BF4));
    fn_1_DD58();
    for (i = 0; i < 3; i++, prop++) {
        prop->activeF = TRUE;
        prop->moveF = TRUE;
        prop->state = 1;
        fn_1_EC34(&cell);
        prop->pos.x = 75.0f + ((lbl_1_bss_1DE4.x - 750.0f) + 150.0f * (cell.x - 1));
        prop->pos.y = 0.0f;
        prop->pos.z = 75.0f + ((lbl_1_bss_1DE4.z - 750.0f) + 150.0f * (cell.y - 1));
        prop->target.x = prop->target.y = -1;
        MBModelDispSet(prop->model, TRUE);
    }
    for (; i < 10; i++, prop++) {
        prop->flags = 0;
        prop->state = -1;
        MBModelDispSet(prop->model, FALSE);
    }
    lbl_1_bss_1BE8 = 1;
    lbl_1_bss_1BE4 = 0;
    while (TRUE) {
        for (i = 0; i < 10; i++) {
            fn_1_E0EC(i);
        }
        fn_1_F03C();
        for (prop = lbl_1_bss_1C54, i = 0; i < 10; i++, prop++) {
            MBModelPosSetV(prop->model, &prop->pos);
            MBModelRotYSet(prop->model, prop->rotY);
        }
        HuPrcVSleep();
    }
}
/* 0xBDD0 844 B */
void fn_1_BDD0(void)
{
    W05CELLPOS next;
    HuVecF pos;
    W05CELLPOS queue[100];
    s32 y;
    s32 x;
    s16 readIdx;
    s16 writeIdx;
    s32 dist;

    memset(lbl_1_bss_1764, 0, sizeof(lbl_1_bss_1764));
    pos.z = 0.0f;
    for (y = 0; y < 12; y++) {
        for (x = 0; x < 12; x++) {
            pos.x = 75.0f + (-750.0f + 150.0f * (x - 1));
            pos.y = 75.0f + (-750.0f + 150.0f * (y - 1));
            if (PSVECMag(&pos) < 750.0f) {
                lbl_1_bss_1764[y][x].state = 0;
            } else {
                lbl_1_bss_1764[y][x].state = -1;
            }
        }
    }
    queue[0].x = 1;
    queue[0].y = 6;
    lbl_1_bss_1764[queue[0].y][queue[0].x].dist = 1;
    readIdx = 0;
    writeIdx = 1;
    do {
        dist = lbl_1_bss_1764[queue[readIdx].y][queue[readIdx].x].dist + 1;
        for (y = 0; y < 4; y++) {
            next.x = queue[readIdx].x + lbl_1_rodata_6BC[y].x;
            next.y = queue[readIdx].y + lbl_1_rodata_6BC[y].y;
            if (lbl_1_bss_1764[next.y][next.x].dist == 0 && lbl_1_bss_1764[next.y][next.x].state >= 0) {
                lbl_1_bss_1764[next.y][next.x].dist = dist;
                queue[writeIdx++] = next;
            }
        }
        readIdx++;
    } while (readIdx != writeIdx);
}
/* 0xC11C 916 B */
void fn_1_C11C(s32 playerNo, s16 masuId)
{
    s32 i;
    W05PROP *prop = lbl_1_bss_1C54;
    s32 num;
    s32 other;
    MBMODELID model;
    s16 winId;
    f32 angle;
    HuVecF masuPos;
    HuVecF camPos;
    HuVecF pos;
    HuVecF d;
    HuVecF dir;
    s16 players[3];

    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    MBWipeSpecialFadeInCreate(1, 1);
    MBMotionTimeSet(lbl_1_bss_1DF0, MBMotionMaxTimeGet(lbl_1_bss_1DF0));
    for (i = 0; i < 10; i++, prop++) {
        prop->flags = 0;
        prop->state = -1;
        MBModelDispSet(prop->model, FALSE);
    }
    MBMasuPosGet(masuId, &masuPos);
    PSVECSubtract(&masuPos, &lbl_1_bss_1DE4, &d);
    PSVECNormalize(&d, &dir);
    angle = 180.0 * (atan2(d.x, d.z) / M_PI);
    for (i = 0; i < num; i++) {
        MBPlayerRotYSet(players[i], 180.0f + angle);
    }
    model = fn_1_16B0();
    MBModelRotYSet(model, angle);
    MBMotionSet(model, 1, 0x40000001);
    pos.x = 1000.0f + lbl_1_bss_1DE4.x;
    pos.y = lbl_1_bss_1DE4.y;
    pos.z = 450.0f + lbl_1_bss_1DE4.z;
    MBModelPosSetV(model, &pos);
    camPos.x = 0.5f * (masuPos.x + pos.x);
    camPos.y = 0.5f * (masuPos.y + pos.y);
    camPos.z = 0.5f * (masuPos.z + pos.z);
    MBCameraPosViewSet(&camPos, NULL, NULL, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(1, 60);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x362);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170015, 16);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    MBStatusDispForceSetAll(FALSE);
    MBMotionTimeSet(lbl_1_bss_1DF0, 0.0f);
    MBModelKill(model);
    MBCameraPosViewSet(&lbl_1_bss_1DE4, &lbl_1_rodata_6E0, &lbl_1_rodata_6EC, 3600.0f, -1.0f, -1);
    MBCameraMotionWait();
    fn_1_C4B0(playerNo);
}
static const f32 W05PickBase1[4]; /* defined with the library copy below */

static inline f32 W05GaussRand(void)
{
    return (W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF()
          + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF()) / 12.0f;
}

static inline f32 W05PickRand(s32 index)
{
    f32 v;

    v = W05PickBase1[index] + (W05GaussRand() - 0.5f);
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}
/* 0xC4B0 3088 B */
/* Grid event main: places the player (and partner) on the field, runs the 10 s catch minigame (fn_1_D0C0 child process,
   lbl_1_bss_1BEC counts caught props), or simulates the result for COM-only groups, then pays 1 coin per catch. */
void fn_1_C4B0(s32 playerNo)
{
    W05PLAYERPLACE *place;
    s32 i;
    W05PROP *prop;
    s32 num;
    GMESID gmes;
    s32 time;
    s32 comDif;
    s16 winId;
    s16 helpWin;
    s32 other;
    HUPROCESS *proc;
    HUPROCESS *child;
    s32 grp;
    s32 coin;
    s16 players[3];
    HuVec2f winPos;

    proc = HuPrcCurrentGet();
    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    lbl_1_bss_1BF0 = num;
    HuPrcKill(lbl_1_bss_1760);
    lbl_1_bss_1760 = NULL;
    memset(lbl_1_bss_1BF4, 0, sizeof(lbl_1_bss_1BF4));
    for (place = lbl_1_bss_1BF4, i = 0; i < num; i++, place++) {
        place->activeF = TRUE;
        place->comF = i;
        place->playerNo = players[i];
        MBPlayerPosFixSnapSet(i, FALSE);
        place->rotY = 0.0f;
        MBPlayerRotYSet(place->playerNo, place->rotY);
        place->pos.x = 100.0f * (2.0f * i) + (lbl_1_bss_1DE4.x - 100.0f * (2.0f * (0.5f * (num - 1))));
        place->pos.y = lbl_1_bss_1DE4.y;
        place->pos.z = lbl_1_bss_1DE4.z;
        place->vel.x = place->vel.y = place->vel.z = 0.0f;
        place->unk0C = 0;
        MBPlayerPosSetV(place->playerNo, &place->pos);
    }
    for (prop = lbl_1_bss_1C54, i = 0; i < 10; i++, prop++) {
        prop->flags = 0;
        prop->state = 0;
        prop->wait = i * 16;
        MBModelDispSet(prop->model, FALSE);
    }
    lbl_1_bss_1BEC = 0;
    lbl_1_bss_1BE8 = 1;
    lbl_1_bss_1BE4 = 0;
    child = HuPrcChildCreate(fn_1_D0C0, proc->prio, 0x6000, 0, MBMainProc);
    MBWipeDissolveFadeIn();
    HuPrcSleep(210);
    MBAudFXPlay(0x363);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170017, 16);
    MBWinWait(winId);
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        /* COM group with COM minigames hidden: catch count from the average COM level */
        MBWipeFadeOut();
        comDif = 0;
        for (place = lbl_1_bss_1BF4, i = 0; i < num; i++, place++) {
            comDif += GwPlayer[place->playerNo].comDif;
        }
        comDif /= num;
        lbl_1_bss_1BEC = 10.0f * W05PickRand(comDif);
        for (prop = lbl_1_bss_1C54, i = 0; i < lbl_1_bss_1BEC; i++, prop++) {
            prop->activeF = FALSE;
            prop->moveF = FALSE;
            prop->state = -1;
            MBModelDispSet(prop->model, FALSE);
        }
    } else {
        gmes = GMesCreate(1, 10, -1, -1);
        HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
        helpWin = MBWinCreateHelp(0x17001A);
        MBWinPadTrigInsertMesSet(helpWin, 3, 0);
        MBWinPosGet(helpWin, &winPos);
        MBWinPosSet(helpWin, winPos.x, 400);
        lbl_1_bss_1BE8 = 0;
        time = 600;
        for (i = 0; i < 630u; i++) {
            if (time >= 0) {
                time--;
                if (time >= 0) {
                    GMesDispSet(gmes, 1, (time + 59) / 60);
                } else {
                    GMesDispSet(gmes, 2, -1);
                    gmes = -1;
                    lbl_1_bss_1BE8 = 1;
                }
            }
            if (lbl_1_bss_1BEC >= 10) {
                break;
            }
            HuPrcVSleep();
        }
        if (gmes >= 0) {
            /* all 10 caught before the time ran out */
            GMesDispSet(gmes, 2, -1);
            lbl_1_bss_1BE8 = 1;
            HuPrcSleep(60);
        }
        MBWinKill(helpWin);
        MBWipeDissolveFadeOut();
    }
    lbl_1_bss_1BE4 = 1;
    for (place = lbl_1_bss_1BF4, i = 0; i < num; i++, place++) {
        place->rotY = 0.0f;
        place->pos.x = 100.0f * (2.0f * i) + (lbl_1_bss_1DE4.x - 100.0f * (2.0f * (0.5f * (num - 1))));
        place->pos.y = lbl_1_bss_1DE4.y;
        place->pos.z = lbl_1_bss_1DE4.z;
    }
    MBCameraPosViewSet(&lbl_1_bss_1DE4, &lbl_1_rodata_700, &lbl_1_rodata_70C, 2000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    if (lbl_1_bss_1BEC == 0) {
        MBAudFXPlay(0x364);
        winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170019, 16);
        MBWinWait(winId);
        for (i = 0; i < num; i++) {
            MBPlayerMotionShiftSet(players[i], 10, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[players[i]].charNo, 0x207);
        }
    } else {
        MBAudFXPlay(0x362);
        winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x170018, 16);
        MBWinWait(winId);
        coin = lbl_1_bss_1BEC;
        grp = W05PlayerGrpGet(playerNo);
        MBCoinAddExec(0, grp, coin, 1, 1, 0, 1, 1, 1, 1);
        for (i = 0; i < num; i++) {
            MBPlayerMotionShiftSet(players[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[players[i]].charNo, 0x1FD);
        }
    }
    HuPrcSleep(60);
    HuPrcKill(child);
    fn_1_DD58();
}
/* 0xD0C0 264 B */
void fn_1_D0C0(void)
{
    s32 i;
    W05PLAYERPLACE *place;
    W05PROP *prop;

    while (TRUE) {
        fn_1_DD58();
        if (lbl_1_bss_1BE4 == 0) {
            for (i = 0; i < lbl_1_bss_1BF0; i++) {
                fn_1_D1C8(i);
                fn_1_DDE4(i);
            }
        }
        for (i = 0; i < 10; i++) {
            fn_1_E0EC(i);
        }
        fn_1_ED14();
        fn_1_F03C();
        for (place = lbl_1_bss_1BF4, i = 0; i < lbl_1_bss_1BF0; i++, place++) {
            MBPlayerPosSetV(place->playerNo, &place->pos);
            MBPlayerRotYSet(place->playerNo, place->rotY);
        }
        for (prop = lbl_1_bss_1C54, i = 0; i < 10; i++, prop++) {
            MBModelPosSetV(prop->model, &prop->pos);
            MBModelRotYSet(prop->model, prop->rotY);
        }
        HuPrcVSleep();
    }
}
/* 0xD1C8 1508 B */
void fn_1_D1C8(s32 idx)
{
    f32 stk[4];
    f32 stkX;
    f32 stkY;
    f32 len;
    f32 speed;
    f32 mag;
    W05PLAYERPLACE *place = &lbl_1_bss_1BF4[idx];
    s32 playerNo = place->playerNo;
    s16 motNo = -1;
    u32 attr;

    if (!lbl_1_bss_1BE8) {
        if (!GwPlayer[playerNo].comF) {
            stk[0] = MBPadStkX(playerNo);
            stk[1] = MBPadStkY(playerNo);
        } else {
            fn_1_D7AC(idx, stk);
        }
    } else {
        stk[0] = stk[1] = 0.0f;
    }
    stkX = stk[0];
    stkY = -stk[1];
    len = sqrtf(stkX * stkX + stkY * stkY);
    if (len > 0.0f) {
        stkX /= len;
        stkY /= len;
        if (len > 72.0f) {
            len = 72.0f;
        }
        speed = (10000.0f * len) / 72.0f;
        place->vel.x += 0.016666668f * (stkX * speed);
        place->vel.z += 0.016666668f * (stkY * speed);
        mag = sqrtf(place->vel.x * place->vel.x + place->vel.z * place->vel.z);
        if (mag != 0.0f) {
            place->vel.x /= mag;
            place->vel.z /= mag;
            if (mag > 600.0f) {
                mag = 600.0f;
            }
            place->vel.x *= mag;
            place->vel.z *= mag;
        }
        place->rotY = MBAngleEaseOut(place->rotY, 180.0 * (atan2(place->vel.x, place->vel.z) / M_PI), 0.2f);
        if (mag < 450.0f) {
            motNo = 2;
        } else {
            motNo = 3;
        }
        attr = 0x40000001;
    } else {
        place->vel.x = place->vel.z = 0.0f;
        motNo = 1;
        attr = 0x40000001;
    }
    place->pos.x += 0.016666668f * place->vel.x;
    place->pos.z += 0.016666668f * place->vel.z;
    place->vel.x *= 0.95f;
    place->vel.z *= 0.95f;
    if (motNo >= 0 && MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) < 0) {
        MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 8.0f, attr);
    }
}
/* 0xD7AC 1452 B */
void fn_1_D7AC(s32 idx, f32 *stk)
{
    W05PROP *prop = lbl_1_bss_1C54;
    W05PLAYERPLACE *place = &lbl_1_bss_1BF4[idx];
    s32 i;
    s32 num;
    s32 j;
    s32 sel;
    s32 tmpSel;
    f32 angle;
    f32 speed;
    W05PROPTARGET cand[10];
    HuVecF target;
    HuVecF d;
    W05PROPTARGET tmp;
    W05CELLPOS cur;
    W05CELLPOS next;

    for (prop = lbl_1_bss_1C54, num = 0, i = 0; i < 10; i++, prop++) {
        if (!prop->activeF) {
            continue;
        }
        cand[num].cell.x = (s32)((750.0f + (prop->pos.x - lbl_1_bss_1DE4.x)) / 150.0f) + 1;
        cand[num].cell.y = (s32)((750.0f + (prop->pos.z - lbl_1_bss_1DE4.z)) / 150.0f) + 1;
        cand[num].dist = lbl_1_bss_1764[cand[num].cell.y][cand[num].cell.x].dist;
        num++;
    }
    if (num == 0) {
        stk[0] = stk[1] = 0.0f;
        return;
    }
    for (i = 0; i < num - 1; i++) {
        for (j = i + 1; j < num; j++) {
            if (cand[i].dist < cand[j].dist) {
                tmp = cand[i];
                cand[i] = cand[j];
                cand[j] = tmp;
            }
        }
    }
    if (place->comF == 0) {
        sel = 0;
    } else if (!GwPlayer[MBPlayerGrpFind(place->playerNo)].comF) {
        sel = 0;
    } else {
        sel = (num > 1) ? 1 : 0;
    }
    next = cand[sel].cell;
    cur = next;
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_1764[cur.y][cur.x].dist + 1 == lbl_1_bss_1764[cur.y + lbl_1_rodata_724[i].y][cur.x + lbl_1_rodata_724[i].x].dist) {
            next.x = cur.x + lbl_1_rodata_724[i].x;
            next.y = cur.y + lbl_1_rodata_724[i].y;
        }
    }
    target.x = 75.0f + ((lbl_1_bss_1DE4.x - 750.0f) + 150.0f * (next.x - 1));
    target.y = 0.0f;
    target.z = 75.0f + ((lbl_1_bss_1DE4.z - 750.0f) + 150.0f * (next.y - 1));
    PSVECSubtract(&target, &place->pos, &d);
    angle = 180.0 * (atan2(d.x, d.z) / M_PI);
    speed = 15.0f + 19.0f * GwPlayer[place->playerNo].comDif;
    stk[0] = speed * MBSinDeg(angle);
    stk[1] = speed * -MBCosDeg(angle);
}
/* 0xDD58 140 B */
void fn_1_DD58(void)
{
    s32 i;
    s32 j;

    for (i = 1; i < 11; i++) {
        for (j = 1; j < 11; j++) {
            if (lbl_1_bss_1764[i][j].state >= 0) {
                lbl_1_bss_1764[i][j].state = 0;
            }
        }
    }
}
/* 0xDDE4 776 B */
void fn_1_DDE4(s32 idx)
{
    s32 y;
    s32 x;
    W05PLAYERPLACE *place;
    s32 i;
    s8 heat;
    f32 radius;
    f32 dist;
    HuVecF cellPos;
    HuVecF d;

    place = &lbl_1_bss_1BF4[idx];
    d.z = 0.0f;
    radius = 150.0f + 500.0f * (PSVECMag(&place->vel) / 600.0f);
    for (y = 1; y < 11; y++) {
        for (x = 1; x < 11; x++) {
            if (lbl_1_bss_1764[y][x].state < 0.0f) {
                continue;
            }
            lbl_1_bss_1764[y][x].state = 0;
            for (place = lbl_1_bss_1BF4, i = 0; i < lbl_1_bss_1BF0; i++, place++) {
                cellPos.x = 75.0f + ((lbl_1_bss_1DE4.x - 750.0f) + 150.0f * (x - 1));
                cellPos.y = 75.0f + ((lbl_1_bss_1DE4.z - 750.0f) + 150.0f * (y - 1));
                d.x = cellPos.x - place->pos.x;
                d.y = cellPos.y - place->pos.z;
                dist = PSVECMag(&d);
                if (dist < radius) {
                    heat = (s32)(127.0f * (1.0f - dist / 650.0f));
                    if (heat > lbl_1_bss_1764[y][x].state) {
                        lbl_1_bss_1764[y][x].state = heat;
                    }
                }
            }
        }
    }
}
/* 0xE0EC 2116 B */
/* Grid event prop step: 0 enter from the left, 1 wander / 2 flee from heat, 3 caught (runs off). */
void fn_1_E0EC(s32 idx)
{
    W05PROP *prop = &lbl_1_bss_1C54[idx];
    s16 motNo = -1;
    HuVecF target;
    HuVecF dir;
    W05CELLPOS cur;
    W05CELLPOS dest;
    f32 speed;

    switch (prop->state) {
    case 0:
        if (prop->wait >= 0) {
            if (prop->wait == 0) {
                prop->activeF = TRUE;
                prop->rotY = 90.0f;
                prop->time = 0;
                prop->maxTime = 42;
                prop->pos.x = (lbl_1_bss_1DE4.x - 750.0f) - 300.0f;
                prop->pos.y = lbl_1_bss_1DE4.y;
                prop->pos.z = (lbl_1_bss_1DE4.z + 100.0f * W05_RANDF()) - 50.0f;
                MBModelDispSet(prop->model, TRUE);
                prop->wait = -1;
            } else {
                prop->wait--;
            }
        } else {
            prop->pos.x += 600.0f * (1.0f / 60.0f);
            motNo = 2;
            if (++prop->time > prop->maxTime) {
                prop->moveF = TRUE;
                prop->state = 1;
                prop->target.x = prop->target.y = -1;
                fn_1_EC34(&prop->target);
            }
        }
        break;
    case 1:
    case 2:
        cur.x = (s32)((750.0f + (prop->pos.x - lbl_1_bss_1DE4.x)) / 150.0f) + 1;
        cur.y = (s32)((750.0f + (prop->pos.z - lbl_1_bss_1DE4.z)) / 150.0f) + 1;
        if (prop->state == 1) {
            if (lbl_1_bss_1764[cur.y][cur.x].state > 0) {
                prop->state = 2;
                if ((frand() & 7) == 0) {
                    MBAudFXPosPlay(0x4C5, &prop->pos);
                }
            } else if (W05_RANDF() < 0.02f) {
                fn_1_EC34(&prop->target);
            }
            dest = prop->target;
        } else {
            if (lbl_1_bss_1764[cur.y][cur.x].state == 0) {
                prop->state = 1;
                fn_1_EC34(&prop->target);
            }
            fn_1_E930(&cur, &dest);
        }
        if (cur.x != dest.x || cur.y != dest.y) {
            target.x = 75.0f + ((lbl_1_bss_1DE4.x - 750.0f) + 150.0f * (dest.x - 1));
            target.y = 0.0f;
            target.z = 75.0f + ((lbl_1_bss_1DE4.z - 750.0f) + 150.0f * (dest.y - 1));
            PSVECSubtract(&target, &prop->pos, &dir);
            prop->rotY = MBAngleEaseOut(prop->rotY, 180.0 * (atan2(dir.x, dir.z) / M_PI), 0.05f);
            speed = 2.0f * PSVECMag(&dir);
            if (speed > 600.0f) {
                speed = 600.0f;
            }
            if (speed >= 400.0f) {
                motNo = 2;
            } else {
                motNo = 1;
            }
            prop->pos.x += (1.0f / 60.0f) * (speed * sin(M_PI * prop->rotY / 180.0));
            prop->pos.z += (1.0f / 60.0f) * (speed * cos(M_PI * prop->rotY / 180.0));
        } else {
            motNo = 0;
        }
        dir.x = prop->pos.x - (lbl_1_bss_1DE4.x - 750.0f);
        dir.y = 0.0f;
        dir.z = prop->pos.z - lbl_1_bss_1DE4.z;
        if (!lbl_1_bss_1BE8 && PSVECMag(&dir) < 150.0f) {
            prop->activeF = FALSE;
            prop->moveF = FALSE;
            prop->state = 3;
            prop->time = 0;
            prop->maxTime = 60;
            lbl_1_bss_1BEC++;
        }
        break;
    case 3:
        prop->pos.x += (1.0f / 60.0f) * (600.0 * sin(M_PI * prop->rotY / 180.0));
        prop->pos.z += (1.0f / 60.0f) * (600.0 * cos(M_PI * prop->rotY / 180.0));
        prop->rotY = MBAngleEaseOut(prop->rotY, -90.0f, 0.05f);
        motNo = 2;
        if (++prop->time > prop->maxTime) {
            prop->state = -1;
            MBModelDispSet(prop->model, FALSE);
        }
        break;
    }
    if (motNo >= 0 && motNo != MBMotionGet(prop->model) && MBMotionShiftIDGet(prop->model) == -1) {
        MBMotionShiftSet(prop->model, motNo, 0.0f, 8.0f, 0x40000001);
    }
}
/* 0xE930 772 B */
void fn_1_E930(W05CELLPOS *start, W05CELLPOS *out)
{
    W05CELLPOS next;
    W05CELLPOS best;
    W05CELLPOS queue[100];
    s32 y;
    s32 x;
    s16 readIdx;
    s16 writeIdx;
    s8 state;
    s8 bestState;
    s32 dist;

    for (y = 0; y < 12; y++) {
        for (x = 0; x < 12; x++) {
            lbl_1_bss_1764[y][x].search = 0;
        }
    }
    queue[0] = *start;
    lbl_1_bss_1764[start->y][start->x].search = 1;
    readIdx = 0;
    writeIdx = 1;
    bestState = lbl_1_bss_1764[queue[0].y][queue[0].x].state;
    best = queue[0];
    do {
        state = lbl_1_bss_1764[queue[readIdx].y][queue[readIdx].x].state;
        if (state >= 0 && (bestState < 0 || state < bestState)) {
            bestState = state;
            best = queue[readIdx];
        }
        dist = lbl_1_bss_1764[queue[readIdx].y][queue[readIdx].x].search + 1;
        if (dist > 3) {
            readIdx++;
            continue;
        }
        for (y = 0; y < 8; y++) {
            next.x = queue[readIdx].x + lbl_1_rodata_774[y].x;
            next.y = queue[readIdx].y + lbl_1_rodata_774[y].y;
            if (lbl_1_bss_1764[next.y][next.x].search == 0 && lbl_1_bss_1764[next.y][next.x].state >= 0) {
                lbl_1_bss_1764[next.y][next.x].search = dist;
                queue[writeIdx++] = next;
            }
        }
        readIdx++;
    } while (readIdx != writeIdx);
    *out = best;
}
/* 0xEC34 224 B */
void fn_1_EC34(W05CELLPOS *out)
{
    W05CELLPOS cells[100];
    s32 num = 0;
    s32 y;
    s32 x;

    for (y = 1; y < 10; y++) {
        for (x = 1; x < 10; x++) {
            if (lbl_1_bss_1764[y][x].state == 0) {
                cells[num].x = x;
                cells[num].y = y;
                num++;
            }
        }
    }
    if (num) {
        *out = cells[MBRandMod(num)];
    }
}
/* 0xED14 68 B */
void fn_1_ED14(void)
{
    s32 i;

    for (i = 0; fn_1_ED58() && i < 50; i++) {
    }
}
/* 0xED58 740 B */
s32 fn_1_ED58(void)
{
    W05PLAYERPLACE *place;
    W05PLAYERPLACE *other;
    s32 i;
    s32 j;
    s32 num = 0;
    f32 scale;
    f32 margin = 0.0001f;
    HuVecF dir;
    HuVecF push[2];
    f32 dist;

    for (i = 0; i < lbl_1_bss_1BF0; i++) {
        push[i].x = push[i].y = push[i].z = 0.0f;
    }
    for (i = 0; i < lbl_1_bss_1BF0 - 1; i++) {
        place = &lbl_1_bss_1BF4[i];
        for (j = i + 1; j < lbl_1_bss_1BF0; j++) {
            other = &lbl_1_bss_1BF4[j];
            PSVECSubtract(&place->pos, &other->pos, &dir);
            dist = PSVECMag(&dir);
            if (dist < 100.0f) {
                PSVECNormalize(&dir, &dir);
                scale = 0.5f * (100.0f - dist) + margin;
                PSVECScale(&dir, &dir, scale);
                PSVECAdd(&push[i], &dir, &push[i]);
                PSVECSubtract(&push[j], &dir, &push[j]);
                num++;
            }
        }
    }
    for (i = 0; i < lbl_1_bss_1BF0; i++) {
        place = &lbl_1_bss_1BF4[i];
        PSVECAdd(&place->pos, &push[i], &place->pos);
        dir.x = place->pos.x - lbl_1_bss_1DE4.x;
        dir.y = 0.0f;
        dir.z = place->pos.z - lbl_1_bss_1DE4.z;
        dist = PSVECMag(&dir);
        if (dist > 700.0f) {
            PSVECNormalize(&dir, &dir);
            place->pos.x = lbl_1_bss_1DE4.x + 700.0f * dir.x;
            place->pos.z = lbl_1_bss_1DE4.z + 700.0f * dir.z;
        }
    }
    return num;
}
/* 0xF03C 68 B */
void fn_1_F03C(void)
{
    s32 i;

    for (i = 0; fn_1_F080() && i < 50; i++) {
    }
}
/* 0xF080 1112 B */
s32 fn_1_F080(void)
{
    W05PROP *prop;
    W05PROP *other;
    W05PLAYERPLACE *place;
    s32 i;
    s32 j;
    s32 num = 0;
    f32 margin = 0.0001f;
    HuVecF dir;
    HuVecF push[10];
    f32 dist;
    f32 scale;

    for (i = 0; i < 10; i++) {
        push[i].x = push[i].y = push[i].z = 0.0f;
    }
    for (prop = lbl_1_bss_1C54, i = 0; i < 9; i++, prop++) {
        if (!prop->activeF) {
            continue;
        }
        for (j = i + 1; j < 10; j++) {
            other = &lbl_1_bss_1C54[j];
            if (!other->activeF) {
                continue;
            }
            PSVECSubtract(&prop->pos, &other->pos, &dir);
            dist = PSVECMag(&dir);
            if (dist < 140.0f) {
                if (dist != 0.0f) {
                    PSVECNormalize(&dir, &dir);
                } else {
                    dir.x = dir.y = 0.0f;
                    dir.z = -1.0f;
                }
                scale = 0.5f * (140.0f - dist) + margin;
                PSVECScale(&dir, &dir, scale);
                PSVECAdd(&push[i], &dir, &push[i]);
                PSVECSubtract(&push[j], &dir, &push[j]);
                num++;
            }
        }
    }
    for (prop = lbl_1_bss_1C54, i = 0; i < 10; i++, prop++) {
        if (!prop->activeF) {
            continue;
        }
        for (j = 0; j < lbl_1_bss_1BF0; j++) {
            place = &lbl_1_bss_1BF4[j];
            if (!place->activeF) {
                continue;
            }
            PSVECSubtract(&prop->pos, &place->pos, &dir);
            dist = PSVECMag(&dir);
            if (dist < 120.0f) {
                if (dist != 0.0f) {
                    PSVECNormalize(&dir, &dir);
                } else {
                    dir.x = dir.y = 0.0f;
                    dir.z = -1.0f;
                }
                scale = (120.0f - dist) + margin;
                PSVECScale(&dir, &dir, scale);
                PSVECAdd(&push[i], &dir, &push[i]);
                num++;
            }
        }
    }
    for (prop = lbl_1_bss_1C54, i = 0; i < 10; i++, prop++) {
        if (!prop->moveF) {
            continue;
        }
        PSVECAdd(&prop->pos, &push[i], &prop->pos);
        dir.x = prop->pos.x - lbl_1_bss_1DE4.x;
        dir.y = 0.0f;
        dir.z = prop->pos.z - lbl_1_bss_1DE4.z;
        dist = PSVECMag(&dir);
        if (dist > 680.0f) {
            PSVECNormalize(&dir, &dir);
            prop->pos.x = lbl_1_bss_1DE4.x + 680.0f * dir.x;
            prop->pos.z = lbl_1_bss_1DE4.z + 680.0f * dir.z;
        }
    }
    return num;
}
/* 0xF4D8 888 B */
void fn_1_F4D8(void)
{
    W05PETAL *petal = lbl_1_bss_B5C;
    s32 i;

    for (i = 0; i < 64; i++, petal++) {
        petal->pos.x = 3000.0f * W05_RANDF();
        petal->pos.y = 6000.0f * W05_RANDF();
        petal->pos.z = 2000.0f * W05_RANDF();
        petal->angle = 6.2831855f * W05_RANDF();
        petal->angleSpeed = 0.0f;
        petal->scale = 0.7f + 0.1f * W05_RANDF();
        petal->textureNo = MBRandMod(4);
        petal->rotY = 3.1415927f * (2.0f * W05_RANDF());
        petal->rotYSpeed = 3.1415927f * (0.02f * W05_RANDF());
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_B4C[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_5D4[i], HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(lbl_1_bss_B4C[i]);
    }
    lbl_1_bss_B40 = fn_1_FC18(&lbl_1_bss_B44);
    lbl_1_bss_B48 = Hu3DHookFuncCreate(fn_1_F8D4);
    Hu3DModelCameraSet(lbl_1_bss_B48, 1);
    Hu3DModelLayerSet(lbl_1_bss_B48, 5);
    lbl_1_bss_175C = TRUE;
}
/* 0xF850 132 B */
void fn_1_F850(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_B4C[i]) {
            HuSprAnimKill(lbl_1_bss_B4C[i]);
            lbl_1_bss_B4C[i] = NULL;
        }
    }
}
/* 0xF8D4 836 B */
void fn_1_F8D4(HU3DMODEL *model, Mtx *mtx)
{
    W05PETAL *petal;
    Mtx modelMtx;
    GXColor color;
    s32 i;

    petal = lbl_1_bss_B5C;
    if (!lbl_1_bss_175C) {
        return;
    }
    for (i = 0; i < 4; i++) {
        HuSprTexLoad(lbl_1_bss_B4C[i], 0, i, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    }
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    for (i = 0; i < 64; i++, petal++) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, petal->textureNo, GX_COLOR0A0);
        PSMTXScale(modelMtx, petal->scale, petal->scale, petal->scale);
        MBMtxRotYRad(modelMtx, petal->rotY);
        MBMtxRotZRad(modelMtx, petal->angle);
        mtxTransCat(modelMtx, petal->pos.x, petal->pos.y, petal->pos.z);
        PSMTXConcat(*mtx, modelMtx, modelMtx);
        GXLoadPosMtxImm(modelMtx, GX_PNMTX0);
        if (modelMtx[2][3] <= 0.0f && modelMtx[2][3] > -1000.0f) {
            color.a = 255.0f * (modelMtx[2][3] / -1000.0f);
        } else {
            color.a = 255;
        }
        GXSetTevColor(GX_TEVREG0, color);
        GXCallDisplayList(lbl_1_bss_B44, lbl_1_bss_B40);
    }
}
/* 0xFC18 584 B */
u32 fn_1_FC18(void **out)
{
    void *buf;
    void *dl;
    void *data;
    u32 size;

    buf = HuMemDirectMallocNum(HEAP_SYSTEM, 0x2000, HU_MEMNUM_OVL);
    dl = buf;
    DCInvalidateRange(dl, 0x2000);
    GXBeginDisplayList(dl, 0x2000);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-25.0f, 0.0f, 25.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(25.0f, 0.0f, 25.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(25.0f, 0.0f, -25.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(-25.0f, 0.0f, -25.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    size = GXEndDisplayList();
    data = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    *out = data;
    memcpy(*out, dl, size);
    DCFlushRange(*out, size);
    HuMemDirectFree(dl);
    return size;
}
/* 0xFE60 1436 B */
void fn_1_FE60(void)
{
    W05PETAL *petal = lbl_1_bss_B5C;
    MBCAMERA *cameraP = MBCameraGet();
    HuVecF normal;
    HuVecF windDir;
    HuVecF cross;
    HuVecF wind;
    f32 dot;
    f32 mag;
    s32 i;

    wind.x = 100.0f + 400.0f * lbl_1_bss_223EC;
    wind.y = 0.0f;
    wind.z = 0.0f;
    if (!cameraP->dispOn) {
        return;
    }
    if (!lbl_1_bss_175C) {
        return;
    }
    for (i = 0; i < 64; i++, petal++) {
        normal.x = -MBSinRad(petal->angle);
        normal.y = MBCosRad(petal->angle);
        normal.z = 0.0f;
        windDir.x = -petal->vel.x;
        windDir.y = -petal->vel.y;
        windDir.z = -petal->vel.z;
        PSVECAdd(&windDir, &wind, &windDir);
        mag = PSVECMag(&windDir);
        if (mag != 0.0f) {
            PSVECNormalize(&windDir, &windDir);
        } else {
            windDir.x = windDir.y = windDir.z = 0.0f;
        }
        dot = PSVECDotProduct(&normal, &windDir);
        if (dot < 0.0f) {
            normal.x = -normal.x;
            normal.y = -normal.y;
            normal.z = -normal.z;
            dot = -dot;
        }
        PSVECCrossProduct(&normal, &windDir, &cross);
        if (cross.z < 0.0f) {
            petal->angleSpeed -= 0.002f * ((1.0f / 60.0f) * mag * dot);
        } else {
            petal->angleSpeed += 0.002f * ((1.0f / 60.0f) * mag * dot);
        }
        petal->angle += petal->angleSpeed;
        petal->angleSpeed *= 0.95f;
        petal->rotY += petal->rotYSpeed;
        mag *= 10.0f;
        petal->vel.x += (1.0f / 60.0f) * (mag * (normal.x * dot));
        petal->vel.y += -16.333334f + (1.0f / 60.0f) * (mag * (normal.y * dot));
        petal->vel.z += (1.0f / 60.0f) * (mag * (normal.z * dot));
        petal->pos.x += (1.0f / 60.0f) * petal->vel.x;
        petal->pos.y += (1.0f / 60.0f) * petal->vel.y;
        petal->pos.z += (1.0f / 60.0f) * petal->vel.z;
        PSVECScale(&petal->vel, &petal->vel, 0.95f);
        if (1500.0f + cameraP->eye.x < petal->pos.x) {
            petal->pos.x = -1500.0f + cameraP->eye.x + fmod(petal->pos.x - (1500.0f + cameraP->eye.x), 3000.0);
        } else if (-1500.0f + cameraP->eye.x > petal->pos.x) {
            petal->pos.x = 1500.0f + cameraP->eye.x + fmod(petal->pos.x - (-1500.0f + cameraP->eye.x), 3000.0);
        }
        if (petal->pos.y < 0.0f) {
            petal->pos.y = 6000.0f;
        }
        if (-1000.0f + cameraP->eye.z < petal->pos.z) {
            petal->pos.z = -3000.0f + cameraP->eye.z + fmod(petal->pos.z - (-1000.0f + cameraP->eye.z), 2000.0);
        } else if (-3000.0f + cameraP->eye.z > petal->pos.z) {
            petal->pos.z = -1000.0f + cameraP->eye.z + fmod(petal->pos.z - (-3000.0f + cameraP->eye.z), 2000.0);
        }
    }
}
/* 0x103FC 16 B */
void fn_1_103FC(s32 arg)
{
    lbl_1_bss_175C = arg;
}
/* 0x1040C 688 B */
void fn_1_1040C(void)
{
    W05OBJ *obj = &lbl_1_bss_A78;
    W05OBJROW *row = obj->rows;
    s32 i;
    f32 angle;
    f32 t;

    memset(obj, 0, sizeof(W05OBJ));
    obj->baseModel = MBModelCreate(0xF5000D, NULL, TRUE);
    MBModelHookSet(lbl_1_bss_223F0[0], lbl_1_data_5EC, obj->baseModel);
    Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_223F0[0]), lbl_1_data_5EC, &obj->pos);
    obj->tilt = 0;
    t = asin(0.3142857253551483);
    angle = t;
    C_QUATRotAxisRad(&obj->quat, &lbl_1_rodata_118, angle);
    PSMTXQuat(obj->mtx, &obj->quat);
    obj->model = MBModelCreate(0xF5000E, NULL, TRUE);
    MBModelMtxSet(obj->model, obj->mtx);
    MBModelPosSet(obj->model, obj->pos.x, 140.0f + obj->pos.y, obj->pos.z);
    for (i = 0; i < 2; i++) {
        obj->subModel[i] = MBModelCreate(0xF5000F, NULL, TRUE);
        fn_1_106C0(obj, i, &obj->subPos[i]);
        MBModelPosSetV(obj->subModel[i], &obj->subPos[i]);
    }
    obj->rowModel = MBModelCreate(0xF50010, NULL, TRUE);
    for (row = obj->rows, i = 0; i < 2; i++, row++) {
        if (i == 0) {
            row->pos.x = obj->pos.x - 350.0f;
        } else {
            row->pos.x = 350.0f + obj->pos.x;
        }
        row->pos.y = 30.000002f + obj->subPos[i].y;
        row->pos.z = obj->pos.z;
        row->vel.x = row->vel.y = row->vel.z = 0.0f;
        if (i != 0) {
            row->count = 1;
            row->model[0] = obj->rowModel;
            MBModelPosSetV(row->model[0], &row->pos);
            row->model[1] = 0;
        } else {
            row->count = 0;
            row->model[0] = row->model[1] = 0;
        }
    }
}
/* 0x106BC 4 B */ void fn_1_106BC(void) {}
/* 0x106C0 152 B */
void fn_1_106C0(W05OBJ *obj, s32 side, HuVecF *out)
{
    HuVecF pos;

    PSMTXMultVec(obj->mtx, &lbl_1_rodata_810[side], &pos);
    PSVECAdd(&pos, &obj->pos, &pos);
    pos.y += 140.0f;
    *out = pos;
}
/* 0x10758 664 B */
void fn_1_10758(void)
{
    W05OBJ *obj = &lbl_1_bss_A78;
    W05OBJROW *row;
    s32 i;
    s32 j;
    Quaternion rot;
    f32 angle;
    f32 angle2;
    f32 t;
    f32 t2;

    if (obj->tilt) {
        rot.x = (1.0f / 120.0f) * obj->angVel.x;
        rot.y = (1.0f / 120.0f) * obj->angVel.y;
        rot.z = (1.0f / 120.0f) * obj->angVel.z;
        rot.w = 1.0f;
        PSQUATMultiply(&obj->quat, &rot, &obj->quat);
        fn_800A7FB0(&obj->quat, &obj->quat);
        for (i = 0; i < 2; i++) {
            if (obj->subPos[i].y < 30.000002f + obj->pos.y) {
                if (i == 0) {
                    t = asin(0.3142857253551483);
                    angle = t;
                    C_QUATRotAxisRad(&obj->quat, &lbl_1_rodata_124, angle);
                } else {
                    t2 = asin(0.3142857253551483);
                    angle2 = t2;
                    C_QUATRotAxisRad(&obj->quat, &lbl_1_rodata_118, angle2);
                }
                obj->angVel.z = 0.0f;
            }
        }
        PSMTXQuat(obj->mtx, &obj->quat);
        row = obj->rows;
        for (j = 0; j < 2; j++, row++) {
            row->vel.y += -130.66667f;
            row->pos.y += (1.0f / 60.0f) * row->vel.y;
            row->landF = 0;
            if (row->pos.y < 30.000002f + obj->subPos[j].y && row->vel.y < 0.0f) {
                row->pos.y = 30.000002f + obj->subPos[j].y;
                row->vel.y = -4000.0f;
                row->landF = 1;
            }
        }
        fn_1_109F0();
    }
}
/* 0x109F0 472 B */
void fn_1_109F0(void)
{
    W05OBJ *obj = &lbl_1_bss_A78;
    W05OBJROW *row;
    s32 i;
    s32 j;

    MBModelMtxSet(obj->model, obj->mtx);
    for (i = 0; i < 2; i++) {
        fn_1_106C0(obj, i, &obj->subPos[i]);
        MBModelPosSet(obj->subModel[i], obj->subPos[i].x, obj->subPos[i].y, obj->subPos[i].z);
    }
    row = obj->rows;
    for (i = 0; i < 2; i++, row++) {
        for (j = 0; j < 2; j++) {
            if (row->model[j]) {
                MBModelPosSet(row->model[j], row->pos.x + 50.0f * (row->count - 1) - 100.0f * j, row->pos.y, row->pos.z);
            }
        }
    }
}
/* 0x10BC8 732 B */
void fn_1_10BC8(void)
{
    W05OBJ *obj = &lbl_1_bss_A78;
    W05OBJROW *row;
    s32 i;
    f32 angle;
    f32 t;

    obj->tilt = 0;
    t = asin(0.34285715222358704);
    angle = t;
    C_QUATRotAxisRad(&obj->quat, &lbl_1_rodata_118, angle);
    PSMTXQuat(obj->mtx, &obj->quat);
    for (row = obj->rows, i = 0; i < 2; i++, row++) {
        fn_1_106C0(obj, i, &obj->subPos[i]);
        row->pos.y = 30.000002f + obj->subPos[i].y;
    }
    fn_1_109F0();
}
/* 0x10EA4 1172 B */
static inline void W05PlayerMasuPrevSet(s32 playerNo, s16 masuId)
{
    MBPlayerWorkGet(playerNo)->masuPrev = masuId;
}

void fn_1_10EA4(s32 playerNo, s16 masuId)
{
    W05OBJ *obj = &lbl_1_bss_A78;
    W05OBJROW *row = &obj->rows[0];
    W05OBJROW *row2 = &obj->rows[1];
    s32 other;
    s32 num;
    s32 i;
    s16 link;
    HuVecF dest[2];
    HuVecF corner[2];
    HuVecF pos;
    HuVecF masuPos;
    s16 players[3];

    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    players[num] = -1;
    MBPlayerStopWait(playerNo);
    link = MBMasuLinkGet(masuId, 0);
    obj->tilt = 1;
    for (i = 0; i < num; i++) {
        GwPlayer[players[i]].moveF = TRUE;
        MBPlayerPosFixSnapSet(players[i], FALSE);
        W05PlayerMasuPrevSet(players[i], 100);
        GwPlayer[players[i]].masuIdNext = link;
    }
    MBCameraPlayerViewSet(playerNo, NULL, NULL, 4000.0f, -1.0f, 30);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    if (num != 2) {
        MBPlayerCmdCallPush(playerNo, fn_1_11338, (s32)&row->pos, 30);
    } else {
        dest[0].x = 50.0f + row->pos.x;
        dest[0].y = row->pos.y;
        dest[0].z = row->pos.z;
        MBPlayerCmdCallPush(playerNo, fn_1_11338, (s32)&dest[0], 30);
        dest[1].x = row->pos.x - 50.0f;
        dest[1].y = row->pos.y;
        dest[1].z = row->pos.z;
        MBPlayerCmdCallPush(other, fn_1_11338, (s32)&dest[1], 30);
    }
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    row->count = num;
    for (i = 0; i < num; i++) {
        row->model[i] = MBPlayerModelGet(players[i]);
    }
    row2->vel.y = 4000.0f;
    obj->angVel.x = obj->angVel.y = 0.0f;
    obj->angVel.z = 8.0f;
    while (!row2->landF || !(row2->vel.y <= 0.0f)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x4C2);
    omVibrate(playerNo, 20, 4, 4);
    obj->angVel.z = -8.0f;
    row->count = 0;
    for (i = 0; i < num; i++) {
        row->model[i] = 0;
    }
    MBCameraPlayerViewSet(playerNo, NULL, NULL, MBCameraViewZoomGet(2), -1.0f, 60);
    MBPlayerPosGet(playerNo, &pos);
    MBMasuPosGet(link, &masuPos);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerPosFixCorner(link, players, corner);
    for (i = 0; i < num; i++) {
        MBPlayerCmdCallPush(players[i], fn_1_1153C, (s32)&corner[i], 60);
    }
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    for (i = 0; i < num; i++) {
        GwPlayer[players[i]].masuId = link;
        GwPlayer[players[i]].moveF = FALSE;
        MBPlayerPosFixSnapSet(players[i], TRUE);
    }
    obj->tilt = 0;
}
/* 0x11338 516 B */
void fn_1_11338(s32 playerNo, HuVecF *volatile dest, volatile s32 frames)
{
    s32 n = frames;
    HuVecF *to = dest;
    s32 i;
    f32 rotY;
    f32 t;
    HuVecF pos;
    HuVecF start;

    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosGet(playerNo, &start);
    rotY = MBPlayerRotYGet(playerNo);
    for (i = 0; i < n; i++) {
        t = (f32)i / (n - 1);
        if (i == n - 6u) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 2.0f, 0);
        }
        pos.x = start.x + t * (to->x - start.x);
        pos.y = start.y + t * (to->y - start.y) + 100.0f * (5.0f * MBSinDeg(180.0f * t));
        pos.z = start.z + t * (to->z - start.z);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotYSet(playerNo, MBAngleLerp(rotY, 170.0f, t));
        HuPrcVSleep();
    }
}
/* 0x1153C 528 B */
void fn_1_1153C(s32 playerNo, HuVecF *volatile dest, volatile s32 frames)
{
    s32 n = frames;
    HuVecF *to = dest;
    s32 i;
    f32 rotY;
    f32 t;
    HuVecF pos;
    HuVecF start;

    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosGet(playerNo, &start);
    rotY = MBPlayerRotYGet(playerNo);
    for (i = 2; i < n; i++) {
        t = (f32)i / (n - 1.0f);
        if (i == n - 6u) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 2.0f, 0);
        }
        pos.x = start.x + t * (to->x - start.x);
        pos.y = start.y + t * (to->y - start.y) + 100.0f * (12.0f * MBSinDeg(180.0f * t));
        pos.z = start.z + t * (to->z - start.z);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotYSet(playerNo, MBAngleLerp(rotY, 90.0f, t));
        HuPrcVSleep();
    }
}
/* 0x1174C 1044 B */
void fn_1_1174C(void)
{
    s32 i;
    W05WAVE *wave = lbl_1_bss_718;

    lbl_1_bss_7C = MBModelCreate(0xF50011, NULL, FALSE);
    MBModelAttrSet(lbl_1_bss_7C, 0x40000002);
    Hu3DMotionCalc(MBModelIDGet(lbl_1_bss_7C));
    Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_7C), lbl_1_data_491, &lbl_1_bss_70);
    for (i = 0; i < 3; i++) {
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_7C), lbl_1_data_5F0[i], &lbl_1_bss_18[i]);
    }
    Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_7C), lbl_1_data_497, &lbl_1_bss_40[0]);
    lbl_1_bss_40[1].x = lbl_1_bss_40[0].x - 100.0f;
    lbl_1_bss_40[1].y = 700.0f + lbl_1_bss_40[0].y;
    lbl_1_bss_40[1].z = lbl_1_bss_40[0].z;
    lbl_1_bss_40[2].x = lbl_1_bss_40[0].x - 1200.0f;
    lbl_1_bss_40[2].y = 400.0f + lbl_1_bss_40[0].y;
    lbl_1_bss_40[2].z = lbl_1_bss_40[0].z;
    lbl_1_bss_40[3].x = lbl_1_bss_40[0].x - 2400.0f;
    lbl_1_bss_40[3].y = 800.0f + lbl_1_bss_40[0].y;
    lbl_1_bss_40[3].z = lbl_1_bss_40[0].z;
    memset(wave, 0, sizeof(lbl_1_bss_718));
    for (i = 0; i < 2; i++, wave++) {
        wave->base = lbl_1_bss_18[lbl_1_rodata_850[i].from];
        wave->ctrl[0] = lbl_1_bss_18[lbl_1_rodata_850[i].from];
        wave->ctrl[2] = lbl_1_bss_18[lbl_1_rodata_850[i].to];
        PSVECAdd(&wave->ctrl[0], &wave->ctrl[2], &wave->ctrl[1]);
        PSVECScale(&wave->ctrl[1], &wave->ctrl[1], 0.5f);
        fn_1_11BE4(i);
    }
    for (i = 0; i < 1; i++) {
        lbl_1_bss_C[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_84C[i], HU_MEMNUM_OVL, HEAP_DATA));
        HuSprAnimLock(lbl_1_bss_C[i]);
    }
    lbl_1_bss_4 = fn_1_12074(&lbl_1_bss_8);
    lbl_1_bss_10 = Hu3DHookFuncCreate(fn_1_12248);
    Hu3DModelCameraSet(lbl_1_bss_10, 1);
    Hu3DModelLayerSet(lbl_1_bss_10, 3);
}
/* 0x11B60 132 B */
void fn_1_11B60(void)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        if (lbl_1_bss_C[i]) {
            HuSprAnimKill(lbl_1_bss_C[i]);
            lbl_1_bss_C[i] = NULL;
        }
    }
}
/* 0x11BE4 1168 B */
static inline void W05WaveSegGet(W05WAVE *wave, s32 seg, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1)
{
    HuVecF tan0;
    HuVecF tan1;
    HuVecF *ctrl;

    if (seg > 2) {
        seg = 2;
    }
    /* &wave->ctrl[seg]: ctrl[0] is vector 31 of the record; two steps keep the target's add order */
    ctrl = &wave->base + seg;
    ctrl += 31;
    if (seg == 0) {
        PSVECSubtract(&ctrl[1], &ctrl[0], &tan0);
    } else {
        PSVECSubtract(&ctrl[1], &ctrl[-1], &tan0);
    }
    if (seg == 1) {
        PSVECSubtract(&ctrl[1], &ctrl[0], &tan1);
    } else {
        PSVECSubtract(&ctrl[2], &ctrl[0], &tan1);
    }
    PSVECScale(&tan0, &tan0, 0.5f);
    PSVECScale(&tan1, &tan1, 0.5f);
    *p0 = ctrl[0];
    *p1 = ctrl[1];
    *t0 = tan0;
    *t1 = tan1;
}

void fn_1_11BE4(s32 no)
{
    W05WAVE *wave = &lbl_1_bss_718[no];
    HuVecF p0;
    HuVecF p1;
    HuVecF out;
    HuVecF t0;
    HuVecF t1;
    s32 k;
    s32 n;
    s32 i;
    f32 t;

    W05WaveSegGet(wave, 0, &p0, &p1, &t0, &t1);
    k = 0;
    n = 8;
    for (i = 0; i < n; i++, k += 2) {
        t = (f32)i / (n - 1);
        MBHermiteCalcV(&p0, &p1, &t0, &t1, &out, t);
        wave->vtx[k].x = out.x;
        wave->vtx[k].y = out.y;
        wave->vtx[k].z = 250.0f + out.z;
        wave->vtx[k + 1].x = out.x;
        wave->vtx[k + 1].y = out.y;
        wave->vtx[k + 1].z = out.z - 250.0f;
    }
    W05WaveSegGet(wave, 1, &p0, &p1, &t0, &t1);
    for (i = 1; i < n; i++, k += 2) {
        t = (f32)i / (n - 1);
        MBHermiteCalcV(&p0, &p1, &t0, &t1, &out, t);
        wave->vtx[k].x = out.x;
        wave->vtx[k].y = out.y;
        wave->vtx[k].z = 250.0f + out.z;
        wave->vtx[k + 1].x = out.x;
        wave->vtx[k + 1].y = out.y;
        wave->vtx[k + 1].z = out.z - 250.0f;
    }
    DCFlushRange(wave->vtx, sizeof(wave->vtx));
}
/* 0x12074 468 B */
u32 fn_1_12074(void **out)
{
    u32 size;
    s32 i;
    s32 base;
    void *dl;
    void *buf;
    void *data;
    f32 v;
    f32 step;

    buf = HuMemDirectMallocNum(HEAP_SYSTEM, 0x4000, HU_MEMNUM_OVL);
    dl = buf;
    DCInvalidateRange(dl, 0x4000);
    GXBeginDisplayList(dl, 0x4000);
    step = 1.0f / 14.0f;
    v = 0.0f;
    for (i = 0; i < 14; i++) {
        base = i * 2;
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXWGFifo.u16 = base;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = v;
        GXWGFifo.u16 = base + 1;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = v;
        GXWGFifo.u16 = base + 3;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = v + step;
        GXWGFifo.u16 = base + 2;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = v + step;
        v += step;
    }
    size = GXEndDisplayList();
    OSReport(lbl_1_data_5FC, size);
    data = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    *out = data;
    memcpy(*out, dl, size);
    DCFlushRange(*out, size);
    HuMemDirectFree(dl);
    return size;
}
/* 0x12248 548 B */
void fn_1_12248(HU3DMODEL *model, Mtx *mtx)
{
    s32 i;
    W05WAVE *wave = lbl_1_bss_718;

    HuSprTexLoad(lbl_1_bss_C[0], 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_BACK);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    for (i = 0; i < 2; i++, wave++) {
        GXSetArray(GX_VA_POS, wave->vtx, sizeof(HuVecF));
        GXCallDisplayList(lbl_1_bss_8, lbl_1_bss_4);
    }
}
/* 0x1246C 884 B */
void fn_1_1246C(s32 playerNo, s16 masuId)
{
    HuVecF center;
    HuVecF playerPos;
    HuVecF pos;
    HuVecF masuPos;
    HuVecF dir;
    s16 players[3];
    s32 other;
    s32 i;
    s32 num;
    MBMODELID model;
    s16 winId;

    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    MBWipeSpecialFadeInCreate(1, 1);
    MBMasuPosGet(masuId, &masuPos);
    model = fn_1_16B0();
    MBMotionSet(model, 1, 0x40000001);
    pos.x = lbl_1_bss_70.x - 300.0f;
    pos.y = lbl_1_bss_70.y;
    pos.z = 1000.0f + lbl_1_bss_70.z;
    MBModelPosSetV(model, &pos);
    PSVECSubtract(&masuPos, &pos, &dir);
    MBModelRotYSet(model, 180.0 * (atan2(dir.x, dir.z) / M_PI));
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(players[i], &playerPos);
        PSVECSubtract(&pos, &playerPos, &dir);
        MBPlayerRotYSet(players[i], 180.0 * (atan2(dir.x, dir.z) / M_PI));
    }
    center.x = 0.5f * (pos.x + masuPos.x);
    center.y = 0.5f * (pos.y + masuPos.y);
    center.z = 0.5f * (pos.z + masuPos.z);
    MBCameraPosViewSet(&center, NULL, NULL, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(1, 60);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x362);
    winId = MBWinCreate(1, 0x17001B, 16);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    fn_1_8CAC(FALSE);
    MBStatusDispForceSetAll(FALSE);
    MBModelKill(model);
    MBCameraPosViewSet(&lbl_1_bss_18[1], &lbl_1_rodata_870, &lbl_1_rodata_87C, 4000.0f, -1.0f, -1);
    MBCameraMotionWait();
    fn_1_127E0(playerNo);
}
/* 0x127E0 4644 B */
/* Wave event main (from fn_1_1246C): the player (and partner) each ride a wave band (lbl_1_bss_718 / lbl_1_bss_680),
   twelve shuffled coins (10 coins, 2 bags of 5) swing past on ropes for 750 frames and are caught by jumping (A).
   COM-only groups with COM minigames hidden get a simulated count. Pays each player's catch, +50 for 20 or more. */
void fn_1_127E0(s32 playerNo)
{
    W05COLLECTOR *col;
    s32 i;
    W05COINOBJ *obj;
    s32 j;
    W05WAVE *wave;
    s32 num;
    s16 gmes;
    s32 time;
    s16 helpWin;
    s32 total;
    s16 winId;
    s32 a;
    s32 b;
    s32 other;
    f32 y;
    s32 tmp;
    s16 players[2];
    s32 comDif;
    s32 grp;
    HuVec2f winPos;
    int coins[8];
    int flags[8];
    s32 order[12];

    other = MBPlayerOtherGet(playerNo);
    num = 0;
    players[num++] = playerNo;
    if (other != -171) {
        players[num++] = other;
    }
    lbl_1_bss_14 = num;
    for (wave = lbl_1_bss_718, i = 0; i < 2; i++, wave++) {
        wave->ctrl[1].y = wave->base.y;
        wave->vel.x = wave->vel.y = wave->vel.z = 0.0f;
        wave->accel.x = wave->accel.y = wave->accel.z = 0.0f;
    }
    memset(lbl_1_bss_680, 0, sizeof(lbl_1_bss_680));
    for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
        col->playerNo = players[i];
        col->side = i;
        for (j = 0; j < 2; j++) {
            col->mot[j] = MBPlayerMotionCreate(col->playerNo, lbl_1_rodata_8B8[j]);
        }
        MBPlayerCommonMotionCreate(col->playerNo, 25);
        col->pos = lbl_1_bss_718[i].ctrl[1];
        MBPlayerPosSetV(col->playerNo, &col->pos);
        MBPlayerRotYSet(col->playerNo, 0.0f);
        col->flags = 0;
        col->vel.x = col->vel.y = col->vel.z = 0.0f;
        col->accel.x = col->accel.y = col->accel.z = 0.0f;
        col->target = -1;
    }
    memset(lbl_1_bss_80, 0, sizeof(lbl_1_bss_80));
    for (i = 0; i < 12; i++) {
        order[i] = i;
    }
    for (i = 0; i < 100; i++) {
        a = MBRandMod(12);
        b = MBRandMod(12);
        tmp = order[a];
        order[a] = order[b];
        order[b] = tmp;
    }
    for (obj = lbl_1_bss_80, i = 0; i < 12; i++, obj++) {
        obj->activeF = TRUE;
        obj->type = lbl_1_rodata_8C0.type[order[i]];
        obj->hookModel = MBModelCreate(0xF50012, NULL, TRUE);
        MBModelDispSet(obj->hookModel, FALSE);
        if (obj->type == 0) {
            obj->coinId = MBCoinObjCreate2();
            MBCoinMdlScaleSet(obj->coinId, 1.2f, 1.2f, 1.2f);
        } else {
            obj->model = MBModelCreate(0xF50028, NULL, TRUE);
            MBModelScaleSet(obj->model, 1.2f, 1.2f, 1.2f);
        }
        obj->swing = 1.2566371f * W05_RANDF() - 0.5 * 1.2566371f;
        obj->time = 60.0f * (0.6f * -i);
    }
    for (i = 0; i < 30; i++) {
        fn_1_13A04();
    }
    for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
        if (col->pos.y < lbl_1_bss_718[i].ctrl[1].y) {
            y = lbl_1_bss_718[i].ctrl[1].y;
        } else {
            y = col->pos.y;
        }
        MBPlayerPosSet(col->playerNo, col->pos.x, y, col->pos.z);
    }
    for (i = 0; i < 2; i++) {
        fn_1_11BE4(i);
    }
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x363);
    winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17001D, 16);
    MBWinWait(winId);
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        /* COM group with COM minigames hidden: each collector's coins from its COM level */
        MBWipeFadeOut();
        for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
            comDif = GwPlayer[col->playerNo].comDif;
            col->coin = 0.5f + (20 / num) * W05PickRand(comDif);
        }
    } else {
        gmes = -1;
        helpWin = MBWinCreateHelp(0x17001E);
        MBWinPadStkInsertMesSet(helpWin, 3, 0);
        MBWinPosGet(helpWin, &winPos);
        MBWinPosSet(helpWin, winPos.x, 376);
        lbl_1_bss_3C = 0;
        time = 600;
        for (i = 0; i < 750.0f; i++) {
            fn_1_13A04();
            for (j = 0; j < num; j++) {
                fn_1_147BC(j);
            }
            for (j = 0; j < 12; j++) {
                fn_1_13C60(j);
            }
            fn_1_15354();
            for (j = 0; j < 2; j++) {
                fn_1_11BE4(j);
            }
            for (col = lbl_1_bss_680, j = 0; j < num; j++, col++) {
                if (col->pos.y < lbl_1_bss_718[j].ctrl[1].y) {
                    y = lbl_1_bss_718[j].ctrl[1].y;
                } else {
                    y = col->pos.y;
                }
                MBPlayerPosSet(col->playerNo, col->pos.x, y, col->pos.z);
            }
            for (obj = lbl_1_bss_80, j = 0; j < 12; j++, obj++) {
                if (obj->activeF) {
                    MBModelPosSetV(obj->hookModel, &obj->pos);
                    MBModelRotSet(obj->hookModel, 0.0f, 0.0f, 57.29578f * obj->swing);
                    if (obj->type == 0) {
                        MBCoinMdlPosSet(obj->coinId, obj->pos.x, obj->pos.y, 8.0f + obj->pos.z);
                    } else {
                        MBModelPosSet(obj->model, obj->pos.x, obj->pos.y - 50.0f, obj->pos.z);
                    }
                }
                if (obj->moveF) {
                    MBModelDispSet(obj->hookModel, TRUE);
                    if (!obj->takenF) {
                        if (obj->type == 0) {
                            MBCoinMdlDispSet(obj->coinId, TRUE);
                        } else {
                            MBModelDispSet(obj->model, TRUE);
                        }
                    }
                } else {
                    MBModelDispSet(obj->hookModel, FALSE);
                    if (obj->type == 0) {
                        MBCoinMdlDispSet(obj->coinId, FALSE);
                    } else {
                        MBModelDispSet(obj->model, FALSE);
                    }
                }
            }
            if (gmes < 0 && i == 120U) {
                gmes = GMesCreate(1, 10, -1, -1);
                HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
            }
            if (gmes >= 0 && time >= 0) {
                time--;
                if (time >= 0) {
                    GMesDispSet(gmes, 1, (time + 59) / 60);
                } else {
                    GMesDispSet(gmes, 2, -1);
                    gmes = -1;
                    lbl_1_bss_3C = 1;
                }
            }
            HuPrcVSleep();
        }
        if (gmes >= 0) {
            GMesDispSet(gmes, 2, -1);
            lbl_1_bss_3C = 1;
            HuPrcSleep(30);
        }
        MBWinKill(helpWin);
        MBWipeDissolveFadeOut();
    }
    MBCameraPosViewSet(&lbl_1_bss_18[1], &lbl_1_rodata_8A0, &lbl_1_rodata_8AC, 2000.0f, -1.0f, -1);
    MBCameraMotionWait();
    for (wave = lbl_1_bss_718, i = 0; i < 2; i++, wave++) {
        wave->ctrl[1].y = wave->base.y;
        fn_1_11BE4(i);
    }
    for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
        MBPlayerPosSet(col->playerNo, 100.0f * (4.0f * i) + (lbl_1_bss_18[1].x - 100.0f * (2.0f * (num - 1))),
                       lbl_1_bss_70.y, lbl_1_bss_70.z);
    }
    for (i = 0; i < num; i++) {
        MBPlayerMotionSet(players[i], 1, 0x40000001);
    }
    MBWipeDissolveFadeIn();
    memset(coins, 0, sizeof(coins));
    memset(flags, 0, sizeof(flags));
    for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
        if (col->coin == 0) {
            MBPlayerMotionShiftSet(col->playerNo, 10, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[col->playerNo].charNo, 0x207);
        } else {
            MBPlayerMotionShiftSet(col->playerNo, 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[col->playerNo].charNo, 0x1FD);
        }
        coins[col->playerNo] = col->coin;
        flags[col->playerNo] = 1;
    }
    MBCoinAddAllProcExec(0, coins, flags, TRUE, TRUE, FALSE, TRUE);
    for (col = lbl_1_bss_680, total = 0, i = 0; i < num; i++, col++) {
        total += col->coin;
    }
    if (total >= 20) {
        /* bonus for 20 coins or more */
        MBAudFXPlay(0x362);
        winId = MBWinCreate(MBWIN_TYPE_BLANK, 0x17001F, 16);
        MBWinWait(winId);
        grp = W05PlayerGrpGet(playerNo);
        MBCoinAddExec(0, grp, 50, 1, 1, 0, 1, 1, 1, 1);
        for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
            MBPlayerMotionSet(col->playerNo, 1, 0x40000001);
            MBPlayerMotionShiftSet(col->playerNo, 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[col->playerNo].charNo, 0x1FD);
        }
    }
    HuPrcSleep(60);
    for (col = lbl_1_bss_680, i = 0; i < num; i++, col++) {
        for (j = 0; j < 2; j++) {
            MBPlayerCommonMotionKill(col->playerNo, col->mot[j]);
        }
        MBPlayerCommonMotionKill(col->playerNo, 25);
    }
    for (obj = lbl_1_bss_80, i = 0; i < 12; i++, obj++) {
        MBModelKill(obj->hookModel);
        if (obj->type == 0) {
            MBCoinMdlNumDec(obj->coinId);
        } else {
            MBModelKill(obj->model);
        }
    }
}
/* 0x13A04 604 B */
void fn_1_13A04(void)
{
    W05WAVE *wave;
    W05COLLECTOR *col;
    s32 i;
    s32 step;
    f32 dt = 1.0f / 1200.0f;
    f32 diff;
    HuVecF accel;
    HuVecF vel;

    for (step = 0; step < 20; step++) {
        for (wave = lbl_1_bss_718, col = lbl_1_bss_680, i = 0; i < lbl_1_bss_14; i++, wave++, col++) {
            if (col->activeF) {
                col->accel.y = 0.0f;
            } else {
                col->accel.y = -9800.0f;
            }
            wave->accel.y = -9800.0f;
            diff = col->pos.y - wave->ctrl[1].y;
            if (diff < 0.0f) {
                col->accel.y += -1000.0f * diff - 15.0f * col->vel.y;
                wave->accel.y += 1000.0f * diff - 15.0f * wave->vel.y;
            }
            diff = wave->base.y - wave->ctrl[1].y;
            if (diff >= 0.0f) {
                wave->accel.y += 500.0f * diff - 50.0f * wave->vel.y;
            }
            PSVECScale(&col->accel, &accel, dt);
            PSVECAdd(&col->vel, &accel, &col->vel);
            PSVECScale(&col->vel, &vel, dt);
            PSVECAdd(&col->pos, &vel, &col->pos);
            PSVECScale(&wave->accel, &accel, dt);
            PSVECAdd(&wave->vel, &accel, &wave->vel);
            PSVECScale(&wave->vel, &vel, dt);
            PSVECAdd(&wave->ctrl[1], &vel, &wave->ctrl[1]);
        }
    }
}
/* 0x13C60 2016 B */
/* Segment of a coin's path holding t (same segment math as fn_1_14440). */
static inline void W05CoinPathSegGet(HuVecF *path, s32 n, f32 t, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1)
{
    HuVecF tan0;
    HuVecF tan1;
    HuVecF *cur;
    s32 idx;

    idx = t * (n - 1);
    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &path[idx];
    if (idx == 0) {
        PSVECSubtract(&cur[1], &cur[0], &tan0);
    } else {
        PSVECSubtract(&cur[1], &cur[-1], &tan0);
    }
    if (idx == n - 2) {
        PSVECSubtract(&cur[1], &cur[0], &tan1);
    } else {
        PSVECSubtract(&cur[2], &cur[0], &tan1);
    }
    PSVECScale(&tan0, &tan0, 0.5f);
    PSVECScale(&tan1, &tan1, 0.5f);
    *p0 = cur[0];
    *p1 = cur[1];
    *t0 = tan0;
    *t1 = tan1;
}

/* Hermite point at t along a coin's n-point path. */
static inline void W05CoinPathCalc(HuVecF *path, s32 n, f32 t, HuVecF *out)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF t0;
    HuVecF t1;

    W05CoinPathSegGet(path, n, t, &p0, &p1, &t0, &t1);
    MBHermiteCalcV(&p0, &p1, &t0, &t1, out, fmod(t * (n - 1), 1.0));
}

/* Per-frame update of coin object no: on its first frame builds a random path from lbl_1_bss_40
 * and the frame/height where it crosses each wave; then the hang point follows the path for 360
 * frames (or flies off once taken) while the coin swings below it as a pendulum. */
void fn_1_13C60(s32 no)
{
    W05COINOBJ *obj = &lbl_1_bss_80[no];
    HuVecF out;
    Mtx mtx;
    s32 i;
    f32 t;
    f32 accel;

    if (!obj->activeF) {
        return;
    }
    if (obj->time == 0) {
        obj->activeF = TRUE;
        obj->moveF = TRUE;
        obj->hangPos = lbl_1_bss_40[0];
        obj->vel.x = obj->vel.y = obj->vel.z = 0.0f;
        obj->path[0] = lbl_1_bss_40[0];
        obj->path[3] = lbl_1_bss_40[3];
        for (i = 1; i < 3; i++) {
            obj->path[i].x = lbl_1_bss_40[i].x;
            obj->path[i].z = lbl_1_bss_40[i].z;
            if (obj->type == 0) {
                obj->path[i].y = (100.0f + lbl_1_bss_40[i].y) - 100.0f * W05_RANDF();
            } else {
                obj->path[i].y = (200.0f + lbl_1_bss_40[i].y) + 100.0f * W05_RANDF();
            }
        }
        for (i = 0; i < 2; i++) {
            t = fn_1_1462C((W05SpeedFn)fn_1_14440, (s32)obj->path, 4, 0.0f, 1.0f, lbl_1_bss_718[i].ctrl[1].x, 10);
            W05CoinPathCalc(obj->path, 4, t, &out);
            obj->arrive[i] = 359.0f * t;
            obj->landY[i] = out.y;
        }
    }
    obj->time++;
    if (obj->time < 0) {
        return;
    }
    if (obj->time == 30U) {
        MBAudFXPlay(0x4C1);
    }
    if (!obj->takenF) {
        t = obj->time / 359.0f;
        W05CoinPathCalc(obj->path, 4, t, &obj->hangPos);
        if (obj->time >= 360.0f) {
            obj->moveF = FALSE;
            obj->activeF = FALSE;
        }
    } else {
        obj->vel.y += 10.0f;
        obj->hangPos.x += (1.0f / 60.0f) * obj->vel.x;
        obj->hangPos.y += (1.0f / 60.0f) * obj->vel.y;
        obj->hangPos.z += (1.0f / 60.0f) * obj->vel.z;
        if (obj->hangPos.y > 4000.0f) {
            obj->moveF = FALSE;
            obj->activeF = FALSE;
        }
    }
    accel = -980.0f * MBSinRad(obj->swing) / 200.0f;
    obj->swingVel += (1.0f / 60.0f) * accel;
    obj->swing += (1.0f / 60.0f) * obj->swingVel;
    MBMtxRotAxisRad(mtx, 'Z', obj->swing);
    PSMTXMultVec(mtx, (Vec *)lbl_1_rodata_92C, &out);
    PSVECAdd(&out, &obj->hangPos, &obj->pos);
}
/* 0x14440 492 B */
f32 fn_1_14440(HuVecF *pts, s32 n, f32 t)
{
    s32 idx;
    HuVecF *cur;
    HuVecF out;
    HuVecF t1;
    HuVecF t0;
    HuVecF p1;
    HuVecF p0;
    HuVecF tan1;
    HuVecF tan0;

    idx = t * (n - 1);
    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &pts[idx];
    if (idx == 0) {
        PSVECSubtract(&cur[1], &cur[0], &tan0);
    } else {
        PSVECSubtract(&cur[1], &cur[-1], &tan0);
    }
    if (idx == n - 2) {
        PSVECSubtract(&cur[1], &cur[0], &tan1);
    } else {
        PSVECSubtract(&cur[2], &cur[0], &tan1);
    }
    PSVECScale(&tan0, &tan0, 0.5f);
    PSVECScale(&tan1, &tan1, 0.5f);
    p0 = cur[0];
    p1 = cur[1];
    t0 = tan0;
    t1 = tan1;
    MBHermiteCalcV(&p0, &p1, &t0, &t1, &out, fmod(t * (n - 1), 1.0));
    return out.x;
}
/* 0x1462C 400 B */
f32 fn_1_1462C(W05SpeedFn fn, s32 arg1, s32 arg2, f32 x0, f32 x1, f32 target, s32 maxStep)
{
    s32 k;
    f32 xa;
    f32 xb;
    f32 fa;
    f32 fb;
    f32 next;
    f32 eps;

    eps = 0.0001f;
    xa = x0;
    xb = x1;
    fa = fn(arg1, arg2, xa) - target;
    for (k = 0; k < maxStep; k++) {
        fb = fn(arg1, arg2, xb) - target;
        if (fabs(fb - fa) < eps) {
            break;
        }
        next = (xa * fb - xb * fa) / (fb - fa);
        if (fabs(xb - xa) < eps) {
            break;
        }
        xa = xb;
        xb = next;
        fa = fb;
    }
    return next;
}
/* 0x147BC 1408 B */
void fn_1_147BC(s32 no)
{
    W05COLLECTOR *col;
    s32 motNo;
    s32 playerNo;
    BOOL jumpF;
    s32 attr;
    BOOL onF;
    BOOL holdF;
    W05WAVE *wave;
    f32 height;
    f32 rate;

    col = &lbl_1_bss_680[no];
    wave = &lbl_1_bss_718[no];
    playerNo = col->playerNo;
    motNo = -1;
    if (col->pos.y <= lbl_1_bss_718[no].ctrl[1].y) {
        onF = TRUE;
    } else {
        onF = FALSE;
    }
    switch (col->state) {
    case 0:
        if (lbl_1_bss_3C == 0) {
            if (!GwPlayer[playerNo].comF) {
                jumpF = MBPadBtnADownOther(playerNo);
            } else {
                jumpF = fn_1_14D3C(col);
            }
        } else {
            jumpF = FALSE;
        }
        if (onF) {
            col->jumpF = FALSE;
        }
        if (jumpF && !col->jumpF) {
            col->state = 1;
            col->releaseF = FALSE;
            col->jumpF = TRUE;
            col->vel.y = 3000.0f;
            motNo = 5;
            attr = 0;
        }
        break;
    case 1:
        if (lbl_1_bss_3C == 0) {
            if (!GwPlayer[playerNo].comF) {
                holdF = MBPadBtnAOther(playerNo);
                jumpF = MBPadBtnADownOther(playerNo);
            } else {
                holdF = TRUE;
                if (col->vel.y - lbl_1_rodata_944[GwPlayer[col->playerNo].comDif] * W05_RANDF() < 0.0f) {
                    jumpF = TRUE;
                } else {
                    jumpF = FALSE;
                }
            }
        } else {
            holdF = FALSE;
            jumpF = FALSE;
        }
        if (jumpF) {
            col->state = 2;
            col->activeF = TRUE;
            col->timer = 0;
            col->timerMax = 10;
            col->vel.y = 0.0f;
            motNo = col->mot[0];
            attr = 0;
        } else if (col->vel.y < 0.0f && onF) {
            col->state = 0;
            motNo = 1;
            attr = 0x40000001;
        } else {
            if (!holdF) {
                col->releaseF = TRUE;
            }
            if (col->releaseF && col->vel.y >= 0.0f) {
                col->vel.y -= 400.0f;
            }
        }
        break;
    case 2:
        if (MBPlayerMotionEndCheck(playerNo) && col->timer++ >= col->timerMax) {
            col->state = 3;
            col->activeF = FALSE;
            height = col->pos.y - wave->base.y;
            if (height < 100.0f) {
                height = 100.0f;
            } else if (height > 250.0f) {
                height = 250.0f;
            }
            rate = height / 250.0f;
            col->vel.y = 100.0f * (-190.0f * rate) + 100.0f * (-70.0f * (1.0f - rate));
        }
        break;
    case 3:
        if (onF) {
            col->state = 4;
            motNo = col->mot[1];
            attr = 0;
            omVibrate(col->playerNo, 20, 4, 4);
        }
        break;
    case 4:
        if (!onF) {
            col->state = 5;
            motNo = 25;
            attr = 0x40000001;
        }
        break;
    case 5:
        if (onF) {
            col->state = 0;
            motNo = 1;
            attr = 0x40000001;
        }
        break;
    }
    if (motNo >= 0) {
        if (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) < 0) {
            MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 4.0f, attr);
        } else {
            MBPlayerMotionSet(playerNo, motNo, attr);
        }
    }
}
/* 0x14D3C 1560 B */
BOOL fn_1_14D3C(W05COLLECTOR *col)
{
    s32 list[12];
    W05COINOBJ *obj;
    s32 i;
    s32 num;
    W05COLLECTOR *other;
    s32 frames;
    f32 disc;
    f32 disc2;

    if (col->target < 0) {
        num = 0;
        for (obj = lbl_1_bss_80, i = 0; i < 12; i++, obj++) {
            if (!obj->activeF || obj->takenF || obj->time < 0) {
                continue;
            }
            if (lbl_1_bss_14 == 2) {
                other = &lbl_1_bss_680[col->side ^ 1];
                if (other->target >= 0 && other->target == i) {
                    continue;
                }
            }
            disc = lbl_1_rodata_95C.vel * lbl_1_rodata_95C.vel - -19600.0f * -((obj->landY[col->side] - 200.0f) - lbl_1_rodata_95C.y);
            frames = lbl_1_rodata_95C.frames + 60.0f * (-lbl_1_rodata_95C.vel + sqrtf(disc)) / -9800.0f;
            if (obj->time < obj->arrive[col->side] - frames) {
                list[num++] = i;
            }
        }
        if (num != 0) {
            if (num < lbl_1_rodata_978[GwPlayer[col->playerNo].comDif]) {
                col->target = list[MBRandMod(num)];
            } else {
                col->target = list[MBRandMod(lbl_1_rodata_978[GwPlayer[col->playerNo].comDif])];
            }
            obj = &lbl_1_bss_80[col->target];
            disc2 = lbl_1_rodata_95C.vel * lbl_1_rodata_95C.vel - -19600.0f * -((obj->landY[col->side] - 200.0f) - lbl_1_rodata_95C.y);
            frames = lbl_1_rodata_95C.frames + 60.0f * (-lbl_1_rodata_95C.vel + sqrtf(disc2)) / -9800.0f;
            col->wait = obj->arrive[col->side] - frames - obj->time - MBRandMod(lbl_1_rodata_968[GwPlayer[col->playerNo].comDif]);
            if (col->wait < 1) {
                col->wait = 1;
            }
        } else {
            col->target = -1;
        }
    } else {
        obj = &lbl_1_bss_80[col->target];
        if (obj->takenF) {
            col->target = -1;
            return FALSE;
        }
        col->wait--;
        if (col->wait <= 0) {
            col->target = -1;
            return TRUE;
        }
    }
    return FALSE;
}
/* 0x15354 324 B */
void fn_1_15354(void)
{
    W05COINOBJ *obj = lbl_1_bss_80;
    s32 i;
    W05COLLECTOR *pl;
    s32 j;
    s32 add;
    HuVecF d;
    f32 dist;

    for (i = 0; i < 12; i++, obj++) {
        if (!obj->activeF || obj->takenF) {
            continue;
        }
        for (pl = lbl_1_bss_680, j = 0; j < lbl_1_bss_14; j++, pl++) {
            PSVECSubtract(&obj->pos, &pl->pos, &d);
            d.y -= 60.000004f;
            d.z = 0.0f;
            dist = PSVECMag(&d);
            if (dist < 200.0f) {
                fn_1_15498(i);
                if (obj->type == 0) {
                    add = 1;
                } else {
                    add = 5;
                }
                pl->coin += add;
                pl->num++;
                break;
            }
        }
    }
}
/* 0x15498 148 B */
void fn_1_15498(s32 no)
{
    W05COINOBJ *obj = &lbl_1_bss_80[no];

    if (obj->type == 0) {
        MBCoinCollectEffCreate(&obj->pos);
        MBCoinMdlDispSet(obj->coinId, FALSE);
    } else {
        MBCoin3EffCreate(&obj->pos);
        MBModelDispSet(obj->model, FALSE);
    }
    obj->vel.x = -500.0f;
    obj->takenF = TRUE;
}
/* 0x1552C 272 B */
void fn_1_1552C(void)
{
    W05EVTMODEL *evt = &lbl_1_bss_0;
    s32 i;

    evt->model = MBModelCreate(0xF50027, NULL, TRUE);
    MBModelAttrSet(evt->model, 0x40000001);
    MBMotionSpeedSet(evt->model, 2.5f);
    evt->hookModel = fn_1_16B0();
    MBMotionTimeSet(evt->hookModel, 0.0f);
    MBMotionSet(evt->hookModel, 5, 0x40000001);
    MBMotionSpeedSet(evt->hookModel, 1.25f);
    for (i = 0; i < 2; i++) {
        MBModelHookSet(evt->model, lbl_1_data_60C[i], evt->hookModel);
    }
}
/* 0x1563C 4 B */ void fn_1_1563C(void) {}
/* 0x15640 72 B */
MBMODELID fn_1_15640(void)
{
    MBMODELID model = MBModelCreate(0x110000, lbl_1_data_614, FALSE);

    HuDataDirClose(0x110000);
    return model;
}
/* 0x15688 72 B */
MBMODELID fn_1_15688(void)
{
    MBMODELID model = MBModelDvdFileCreate(0x140000, lbl_1_rodata_998, FALSE);

    HuDataDirClose(0x140000);
    return model;
}
/* 0x156D0 308 B */
void fn_1_156D0(s16 masuId)
{
    s32 players[8];
    s32 num = 0;
    s32 i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == GwPlayer[i].masuId) {
            players[num++] = i;
        }
    }
    for (i = 0; i < num; i++) {
        CharModelVoiceFlagSet(GwPlayer[players[i]].charNo, FALSE);
        MBPlayerCommonMotionCreate(players[i], 14);
        MBPlayerMotionSet(players[i], 14, 0);
        MBPlayerMotionTimeSet(players[i], 20.0f);
        MBPlayerMotionSpeedSet(players[i], 0.0f);
    }
}
static inline void W05PathSegGet(HuVecF *pts, s32 k, s32 num, HuVecF *p0, HuVecF *p1, HuVecF *tan0, HuVecF *tan1)
{
    HuVecF d0;
    HuVecF d1;
    HuVecF *pt;

    if (k > num - 1) {
        k = num - 1;
    }
    pt = &pts[k];
    if (k == 0) {
        PSVECSubtract(&pt[1], &pt[0], &d0);
    } else {
        PSVECSubtract(&pt[1], &pt[-1], &d0);
    }
    if (k == num - 2) {
        PSVECSubtract(&pt[1], &pt[0], &d1);
    } else {
        PSVECSubtract(&pt[2], &pt[0], &d1);
    }
    PSVECScale(&d0, &d0, 0.5f);
    PSVECScale(&d1, &d1, 0.5f);
    *p0 = pt[0];
    *p1 = pt[1];
    *tan0 = d0;
    *tan1 = d1;
}

static inline void W05HermiteSlopeV(HuVecF *p0, HuVecF *p1, HuVecF *tan0, HuVecF *tan1, f32 t, HuVecF *out)
{
    out->x = MBHermiteCalcSlope(p0->x, p1->x, tan0->x, tan1->x, t);
    out->y = MBHermiteCalcSlope(p0->y, p1->y, tan0->y, tan1->y, t);
    out->z = MBHermiteCalcSlope(p0->z, p1->z, tan0->z, tan1->z, t);
}

/* 0x15804 876 B */
void fn_1_15804(MBMODELID model, s16 *masuId, s32 num, s32 frames)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF pos;
    HuVecF tan0;
    HuVecF tan1;
    HuVecF dir;
    f32 speed;
    HuVecF *pts;
    s32 i;
    s32 seg;
    s32 last;
    f32 t;

    last = -1;
    speed = frames / (f32)(num - 1);
    pts = W05DLMalloc(num * sizeof(HuVecF));
    for (i = 0; i < num; i++) {
        MBMasuPosGet(masuId[i], &pts[i]);
    }
    for (i = 0; i < frames; i++) {
        seg = i * (num - 1) / frames;
        if (seg != last) {
            W05PathSegGet(pts, seg, num, &p0, &p1, &tan0, &tan1);
            last = seg;
        }
        t = (f32)((num - 1) * i - seg * frames) / frames;
        pos.x = p0.x + t * (p1.x - p0.x);
        pos.y = p0.y + t * (p1.y - p0.y);
        pos.z = p0.z + t * (p1.z - p0.z);
        MBModelPosSetV(model, &pos);
        W05HermiteSlopeV(&p0, &p1, &tan0, &tan1, t, &dir);
        MBModelRotYSet(model, 180.0 * (atan2(dir.x, dir.z) / M_PI));
        HuPrcVSleep();
    }
    W05Free(pts);
}
/* 0x15B70 2032 B */
/* Coin equalize event: the 0x110000 host model asks, the status panels slide
   out sorted by GwPlayer.level, players at level 0 are named, then every group's
   coins become the average. */
void fn_1_15B70(void)
{
    W05LEVELSORT sort[4];
    s32 lowPlayer[4];
    HuVecF pos;
    W05LEVELSORT tmp;
    MBMODELID model;
    s32 sum;
    s16 masuId;
    s32 avg;
    s32 lowNum;
    s32 j;
    s16 winId;
    s32 i;

    if (!MBWipeSpecialStatGet()) {
        MBWipeSpecialCreate(1, 9, 1);
    }
    MBStatusDispForceSetAll(FALSE);
    model = fn_1_15640();
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    fn_1_156D0(masuId);
    MBMasuPosGet(masuId, &pos);
    MBModelPosSetV(model, &pos);
    MBMotionSet(model, 1, 0x40000001);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_9C0, &lbl_1_rodata_9CC, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMusPlay(0, 22, 127, 0);
    MBWipeFadeInMain(60);
    MBAudFXDelaySet(42);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(model, 5, 0.0f, 8.0f, 0);
    winId = MBWinCreate(1, 0x170024, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        sort[i].playerNo = i;
        sort[i].level = GwPlayer[i].level;
    }
    for (i = 0; i < MBPlayerTurnNum - 1; i++) {
        for (j = i + 1; j < MBPlayerTurnNum; j++) {
            if (sort[i].level > sort[j].level) {
                tmp = sort[i];
                sort[i] = sort[j];
                sort[j] = tmp;
            }
        }
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusMoveSet(sort[i].playerNo, (HuVecF *)&lbl_1_data_638[i][0], (HuVecF *)&lbl_1_data_638[i][1], 1, 15);
        while (!MBStatusMoveCheck(sort[i].playerNo)) {
            HuPrcVSleep();
        }
    }
    lowNum = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (GwPlayer[i].level == 0) {
            lowPlayer[lowNum++] = i;
        }
    }
    switch (lowNum) {
        case 1:
        case 2:
        case 3:
            winId = MBWinCreate(1, 0x170024 + lowNum, 7);
            for (i = 0; i < lowNum; i++) {
                if (!GWTeamFGet()) {
                    MBWinInsertMesSet(winId, MBPlayerNameMesGet(lowPlayer[i]), i);
                } else {
                    MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(lowPlayer[i]), i);
                }
            }
            break;
        case 4:
            winId = MBWinCreate(1, 0x170028, 7);
            break;
    }
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXPlay(0x34E);
    MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x170029, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXDelaySet(42);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(model, 5, 0.0f, 8.0f, 0);
    while (!MBMotionEndCheck(model)) {
        HuPrcVSleep();
    }
    sum = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        sum += MBPlayerGrpCoinGet(i);
    }
    avg = sum / MBPlayerTurnNum;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBPlayerGrpCoinSet(i, avg);
    }
    MBWipeWhiteFadeIn();
    HuPrcSleep(60);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusMoveSet(i, (HuVecF *)&lbl_1_data_638[i][1], (HuVecF *)&lbl_1_data_638[i][0], 1, 15);
    }
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x17002A, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBModelKill(model);
    for (i = 0; i < MBPlayerNum; i++) {
        CharModelVoiceFlagSet(GwPlayer[i].charNo, TRUE);
    }
    HuDataDirClose(0xF50000);
}
/* 0x16360 3716 B */
/* Area crush event: the 0x110000 host jumps up, drops onto a random area and
   flattens it; the area's coin counts are cleared, its owner loses W05AREA.weight
   stars and every sign is refreshed. */
void fn_1_16360(void)
{
    HuVecF pos;
    HuVecF camPos;
    ANIMDATA *anim;
    W05AREA *area;
    MBMODELID model;
    s16 masuId;
    MBMODELID crushModel;
    HU3D_MODELID effModel;
    s32 areaNo;
    s16 winId;
    s32 i;
    s32 j;
    f32 t;

    if (!MBWipeSpecialStatGet()) {
        MBWipeSpecialCreate(1, 9, 1);
    }
    MBStatusDispForceSetAll(FALSE);
    model = fn_1_15640();
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &pos);
    fn_1_156D0(masuId);
    MBModelPosSetV(model, &pos);
    MBMotionSet(model, 1, 0x40000001);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_9D8, &lbl_1_rodata_9E4, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMusPlay(0, 22, 127, 0);
    MBWipeFadeInMain(60);
    MBAudFXDelaySet(42);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(model, 5, 0.0f, 8.0f, 0);
    winId = MBWinCreate(1, 0x170024, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x17002B, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(30);
    MBMotionShiftSet(model, 7, 0.0f, 8.0f, 0);
    HuPrcSleep(20);
    MBAudFXPlay(0x34F);
    winId = MBWinCreate(1, 0x17002C, 7);
    MBWinPlayerDisable(winId, -1);
    for (i = 0; i < 30u; i++) {
        t = i / 29.0f;
        MBModelPosSet(model, pos.x, pos.y + 100.0f * (5.0f * MBSinDeg(90.0f * t)), pos.z);
        HuPrcVSleep();
    }
    MBWinWait(winId);
    MBWipeFadeOut();
    areaNo = MBRandMod(7);
    area = &lbl_1_bss_20A0[areaNo];
    camPos.x = area->center.x;
    camPos.y = 400.0f + area->center.y;
    camPos.z = area->center.z;
    MBCameraPosViewSet(&camPos, &lbl_1_rodata_9F0, NULL, 6000.0f, -1.0f, -1);
    MBCameraMotionWait();
    fn_1_8C60(areaNo, FALSE);
    crushModel = MBModelCreate(lbl_1_rodata_9FC[area->type], NULL, FALSE);
    MBModelPosSetV(crushModel, &area->center);
    MBModelAttrSet(crushModel, 0x40000002);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8006F), HU_MEMNUM_OVL, HEAP_DATA));
    HuSprAnimLock(anim);
    effModel = MBEffectCreate(anim, 100);
    Hu3DModelAttrSet(effModel, 1);
    Hu3DModelLayerSet(effModel, 5);
    MBEffectHookSet(effModel, fn_1_171E4);
    MBMotionSet(model, 1, 0x40000001);
    MBWipeFadeIn();
    HuPrcSleep(30);
    if (area->type != 2) {
        MBCameraPosViewSet(&camPos, &lbl_1_rodata_9F0, NULL, 3000.0f, -1.0f, 60);
    } else {
        MBCameraPosViewSet(&camPos, &lbl_1_rodata_9F0, NULL, 3500.0f, -1.0f, 60);
    }
    MBCameraMotionWait();
    HuPrcSleep(30);
    for (i = 0; i < 60u; i++) {
        if (i == 36u) {
            MBCameraQuakeSet(30, 500.0f);
            MBModelAttrReset(crushModel, 0x40000002);
            MBMotionSpeedSet(crushModel, 0.5f);
            Hu3DModelAttrReset(effModel, 1);
            Hu3DModelPosSetV(effModel, &area->center);
            MBAudFXPlay(0x4C6);
            for (j = 0; j < MBPlayerNum; j++) {
                omVibrate(j, 20, 4, 4);
            }
        }
        t = i / 59.0f;
        MBModelPosSet(model, area->center.x, fn_1_8D10(areaNo, &area->center) + 100.0f * (15.0f * MBCosDeg(90.0f * t)), area->center.z);
        HuPrcVSleep();
    }
    HuPrcSleep(12);
    MBWipeDissolveFadeOut();
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionSet(model, 3, 0x40000001);
    MBModelPosGet(model, &camPos);
    camPos.y += 100.0f;
    MBCameraPosViewSet(&camPos, &lbl_1_rodata_9F0, NULL, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(1, 0x17002D, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeFadeOut();
    HuPrcSleep(60);
    fn_1_8C60(areaNo, TRUE);
    MBCameraPosViewSet(&area->center, MBCameraPlayerViewAngleGet(2), NULL, 4000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBModelKill(model);
    MBModelKill(crushModel);
    if (area->rank > 0) {
        MBPlayerGrpStarSet(area->rank - 1, MBPlayerGrpStarGet(area->rank - 1) - area->weight);
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_22434->count[areaNo * 4 + i] = 0;
    }
    fn_1_3698(areaNo);
    fn_1_3780();
    MBWipeFadeIn();
    winId = MBWinCreate(1, 0x17002E, -1);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    HuSprAnimKill(anim);
    for (i = 0; i < MBPlayerNum; i++) {
        CharModelVoiceFlagSet(GwPlayer[i].charNo, TRUE);
    }
    HuDataDirClose(0xF50000);
}
/* 0x171E4 1036 B */
void fn_1_171E4(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    s32 activeNum;
    HuVecF dir;

    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_UPAUSE;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->pos.x = 100.0f * (6.0f * W05_RANDF()) - 300.0f;
            data->pos.y = 100.0f * (10.0f * W05_RANDF());
            data->pos.z = 100.0f * (6.0f * W05_RANDF()) - 300.0f;
            dir = data->pos;
            dir.y = 0.0f;
            if (dir.x != 0.0f || dir.z != 0.0f) {
                PSVECNormalize(&dir, &dir);
            }
            data->vel.x = 100.0f * (8.0f * dir.x);
            data->vel.z = 100.0f * (8.0f * dir.z);
            data->animTime = 0.0f;
            data->animSpeed = 0.5f;
            data->alpha = 0;
            data->dispF = FALSE;
            data->pauseF = TRUE;
            data->scale = 200.0f + 20.0f * W05_RANDF();
            data->color = lbl_1_data_6B8;
            data->time = MBRandMod(12) + 1;
        }
        eff->mode = 1;
    }
    activeNum = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->pauseF) {
            if (data->time == 0) {
                continue;
            }
            if (--data->time != 0) {
                continue;
            }
            data->pauseF = FALSE;
            data->dispF = TRUE;
        }
        data->pos.x += (1.0f / 60.0f) * data->vel.x;
        data->pos.y += -16.333334f;
        data->pos.z += (1.0f / 60.0f) * data->vel.z;
        activeNum++;
    }
    if (activeNum == 0) {
        MBEffectKill(eff->modelId);
    }
}
/* 0x175F0 1400 B */
void fn_1_175F0(void)
{
    MBMODELID model;
    MBMODELID model2;
    s16 masuId;
    s32 players[8];
    HuVecF pos;
    s32 num;
    s32 i;
    s32 j;
    s16 winId;
    f32 start;
    f32 t;
    f32 target;

    if (!MBWipeSpecialStatGet()) {
        MBWipeSpecialCreate(1, 9, 1);
    }
    MBStatusDispForceSetAll(FALSE);
    model = fn_1_15640();
    model2 = fn_1_15688();
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &pos);
    num = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == GwPlayer[i].masuId) {
            players[num++] = i;
        }
    }
    for (i = 0; i < num; i++) {
        CharModelVoiceFlagSet(GwPlayer[players[i]].charNo, FALSE);
        MBPlayerCommonMotionCreate(players[i], 14);
        MBPlayerMotionSet(players[i], 14, 0);
        MBPlayerMotionTimeSet(players[i], 20.0f);
        MBPlayerMotionSpeedSet(players[i], 0.0f);
    }
    MBModelPosSetV(model, &pos);
    MBMotionSet(model, 1, 0x40000001);
    MBModelPosSet(model2, pos.x - 150.0f, pos.y, 150.0f + pos.z);
    MBMotionSet(model2, 1, 0x40000001);
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_A10, &lbl_1_rodata_A1C, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMusPlay(0, 22, 127, 0);
    MBWipeFadeInMain(60);
    MBAudFXDelaySet(42);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(model, 5, 0.0f, 8.0f, 0);
    HuPrcSleep(30);
    MBMotionIdleSet(model2, 1);
    MBMotionPlay(model2, 7, 0);
    winId = MBWinCreate(1, 0x170024, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    while (MBMotionGet(model2) != 1) {
        HuPrcVSleep();
    }
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    MBMotionShiftSet(model2, 2, 0.0f, 8.0f, 0x40000001);
    target = 180.0 * (atan2(150.0, -150.0) / M_PI);
    start = MBModelRotYGet(model2);
    for (j = 0; j < 30; j++) {
        t = j / 29.0f;
        MBModelRotYSet(model2, MBAngleEaseOut(start, target, t));
        HuPrcVSleep();
    }
    MBMotionShiftSet(model2, 1, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x17002F, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x170030, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXPlay(0x35D);
    MBMotionShiftPlay(model2, 4, 0.0f, 8.0f, 0);
    HuPrcSleep(90);
    MBWipeFadeOut();
    MBModelKill(model);
    MBModelKill(model2);
    fn_1_19234(fn_1_17B68());
    HuDataDirClose(0xF50000);
}
/* 0x17B68 3232 B */
/* Turns the model to face dir over 12 frames. */
static inline void W05ModelTurnTo(MBMODELID model, HuVecF *dir)
{
    f32 target;
    f32 t;
    f32 start;
    s32 i;

    target = 180.0 * (atan2(dir->x, dir->z) / M_PI);
    start = MBModelRotYGet(model);
    for (i = 0; i < 12; i++) {
        t = i / 11.0f;
        MBModelRotYSet(model, MBAngleEaseOut(start, target, t));
        HuPrcVSleep();
    }
}

s32 fn_1_17B68(void)
{
    HuVecF pts[5];
    s32 areas[7];
    s16 srcLink[5];
    HuVecF pos;
    HuVecF srcPos;
    HuVecF start;
    HuVecF linkPos;
    HuVecF dir;
    HuVecF dir2;
    HUPROCESS *proc;
    HUPROCESS *child;
    MBMODELID model;
    s32 i;
    s32 area;
    W05AREA *work;
    s32 num;
    MBMODELID flagModel;
    MBMODELID itemModel;
    s32 j;
    s32 count;
    s16 link;
    f32 scale;
    f32 s;

    proc = HuPrcCurrentGet();
    count = 0;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < MBPlayerTurnNum; j++) {
            if (lbl_1_bss_22434->count[i * 4 + j] != 0) {
                areas[count++] = i;
                break;
            }
        }
    }
    if (count == 0) {
        area = MBRandMod(7);
    } else {
        area = areas[MBRandMod(count)];
    }
    OSReport(lbl_1_data_6BC, area);
    work = &lbl_1_bss_20A0[area];
    MBCameraMasuViewSet(work->masuId, &lbl_1_rodata_A38, &lbl_1_rodata_A44, lbl_1_rodata_A50[area], -1.0f, -1);
    MBCameraMotionWait();
    model = fn_1_15688();
    MBMotionSet(model, 5, 0x40000001);
    itemModel = MBModelCreate(0xF50023, NULL, TRUE);
    MBModelScaleSet(itemModel, 1.0f, 1.0f, 1.0f);
    MBModelRotSet(itemModel, 80.0f, 0.0f, 0.0f);
    MBModelDispSet(itemModel, FALSE);
    MBMasuPosGet(work->masuId, &pos);
    link = MBMasuMoveFlagFindLink(work->masuId, 0x2000);
    MBMasuPosGet(link, &linkPos);
    PSVECSubtract(&linkPos, &pos, &dir);
    if (area != 6) {
        start.x = pos.x + 0.5f * dir.x;
        start.y = pos.y + 0.5f * dir.y;
        start.z = pos.z + 0.5f * dir.z;
    } else {
        start = linkPos;
    }
    MBModelPosSet(model, start.x, fn_1_8D10(area, &start), start.z);
    flagModel = MBModelCreate(0xF5001F, NULL, TRUE);
    MBModelDispSet(flagModel, FALSE);
    MBMasuLinkSrcGet(work->masuId, srcLink);
    MBMasuPosGet(srcLink[0], &srcPos);
    PSVECSubtract(&srcPos, &start, &dir2);
    if (lbl_1_rodata_A6C[area]) {
        child = HuPrcChildCreate(fn_1_18808, proc->prio, 0x6000, 0, MBMainProc);
        child->property = work;
    }
    num = 0;
    pts[num++] = start;
    if (area != 6) {
        pts[num++] = linkPos;
        while ((link = MBMasuMoveFlagFindLink(link, 0x2000)) >= 0) {
            MBMasuPosGet(link, &linkPos);
            pts[num++] = linkPos;
        }
    }
    pts[num++] = work->center;
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBWipeFadeIn();
    HuPrcSleep(180);
    MBMotionShiftSet(model, 2, 0.0f, 8.0f, 0x40000001);
    W05ModelTurnTo(model, &dir);
    MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
    if (lbl_1_rodata_A6C[area]) {
        HuPrcSleep(6);
        MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0);
        W05ModelTurnTo(model, &dir2);
        while (!MBMotionEndCheck(model)) {
            HuPrcVSleep();
        }
        MBMotionShiftSet(model, 8, 0.0f, 8.0f, 0);
        MBModelDispSet(flagModel, TRUE);
        MBModelPosSet(flagModel, start.x, 120.00001f + start.y, start.z);
        for (i = 0; i < 18U; i++) {
            s = i / 17.0f;
            scale = 0.5f * s;
            MBModelScaleSet(flagModel, scale, scale, scale);
            HuPrcVSleep();
        }
        HuPrcSleep(240);
        MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
        for (i = 0; i < 12U; i++) {
            s = 1.0f - i / 11.0f;
            scale = 0.5f * s;
            MBModelScaleSet(flagModel, scale, scale, scale);
            HuPrcVSleep();
        }
        MBMotionShiftSet(model, 2, 0.0f, 8.0f, 0x40000001);
        W05ModelTurnTo(model, &dir);
        MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(6);
    MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
    fn_1_18BF8(model, pts, num, area, 90);
    HuPrcSleep(30);
    MBModelHookSet(model, CharModelItemHookGet(12, 16, 0), itemModel);
    MBModelDispSet(itemModel, TRUE);
    MBMotionSet(model, 9, 0x40000001);
    if (area != 6) {
        pts[0] = pos;
    }
    fn_1_18BF8(model, pts, num, area, -90);
    MBWipeDissolveFadeOut();
    MBModelHookReset(model);
    MBModelKill(model);
    MBModelKill(flagModel);
    MBModelKill(itemModel);
    MBMotionTimeSet(work->model, 0.0f);
    return area;
}
/* 0x18808 1008 B */
void fn_1_18808(void)
{
    MBMODELID model;
    W05AREA *work = HuPrcCurrentGet()->property;
    s16 masuId[5];
    s16 link[5];
    s32 num;

    model = fn_1_16B0();
    MBMotionSet(model, 2, 0x40000001);
    masuId[2] = work->masuId;
    num = MBMasuPathNoLoopCheck(masuId[2], link);
    masuId[3] = link[0];
    num = MBMasuPathNoLoopCheck(masuId[3], link);
    masuId[4] = link[0];
    num = MBMasuLinkSrcGet(work->masuId, link);
    masuId[1] = link[0];
    num = MBMasuLinkSrcGet(masuId[1], link);
    masuId[0] = link[0];
    HuPrcSleep(162);
    fn_1_15804(model, masuId, 5, 480);
    MBModelKill(model);
    HuPrcEnd();
}
/* 0x18BF8 1596 B */
void fn_1_18BF8(MBMODELID model, HuVecF *pts, s32 num, s32 area, s32 frames)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF pos;
    HuVecF tan0;
    HuVecF tan1;
    HuVecF dir;
    HuVecF ofs;
    HuVecF d1;
    HuVecF d0;
    HuVecF *pt;
    s32 i;
    s32 step;
    W05AREA *work;
    s32 k;
    s32 seg;
    s32 last;
    s32 end;
    f32 t;
    f32 dist;
    f32 alpha;

    last = -1;
    work = &lbl_1_bss_20A0[area];
    if (frames >= 0) {
        i = 0;
        end = frames;
        step = 1;
    } else {
        frames = -frames;
        i = frames;
        end = 0;
        step = -1;
    }
    do {
        seg = i * (num - 1) / frames;
        if (seg != last) {
            k = seg;
            if (k > num - 1) {
                k = num - 1;
            }
            pt = &pts[k];
            if (k == 0) {
                PSVECSubtract(&pt[1], &pt[0], &d0);
            } else {
                PSVECSubtract(&pt[1], &pt[-1], &d0);
            }
            if (k == num - 2) {
                PSVECSubtract(&pt[1], &pt[0], &d1);
            } else {
                PSVECSubtract(&pt[2], &pt[0], &d1);
            }
            PSVECScale(&d0, &d0, 0.5f);
            PSVECScale(&d1, &d1, 0.5f);
            p0 = pt[0];
            p1 = pt[1];
            tan0 = d0;
            tan1 = d1;
            last = seg;
        }
        t = (f32)((num - 1) * i - seg * frames) / frames;
        pos.x = p0.x + t * (p1.x - p0.x);
        pos.z = p0.z + t * (p1.z - p0.z);
        pos.y = fn_1_8D10(area, &pos);
        MBModelPosSetV(model, &pos);
        dir.x = MBHermiteCalcSlope(p0.x, p1.x, tan0.x, tan1.x, t);
        dir.y = MBHermiteCalcSlope(p0.y, p1.y, tan0.y, tan1.y, t);
        dir.z = MBHermiteCalcSlope(p0.z, p1.z, tan0.z, tan1.z, t);
        if (step >= 0) {
            MBModelRotYSet(model, 180.0 * (atan2(dir.x, dir.z) / M_PI));
        } else {
            MBModelRotYSet(model, 180.0 * (atan2(-dir.x, -dir.z) / M_PI));
        }
        PSVECSubtract(&work->center, &pos, &ofs);
        ofs.y = 0.0f;
        dist = PSVECMag(&ofs);
        if (dist < 500.0f && step >= 0) {
            MBMotionSpeedSet(work->model, 1.0f);
        } else if (dist > 500.0f && step < 0) {
            MBMotionSpeedSet(work->model, -1.0f);
        }
        alpha = (dist - 100.0f) / 200.0f;
        if (alpha < 0.0f) {
            alpha = 0.0f;
        } else if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        MBModelTPLvlSet(model, alpha);
        HuPrcVSleep();
        i += step;
    } while (i != end);
}
/* 0x19234 2608 B */
/* Steal event after the area chase (fn_1_17B68 picks the area): the area owner takes back a random
 * part of every other group's coins in that area, then the coin board shows the counts dropping. */
void fn_1_19234(s32 area)
{
    s32 i;
    W05AREA *work = &lbl_1_bss_20A0[area];
    s16 winId;
    s32 j;
    W05PLAYERGRP *ui;
    MBMODELID model;
    s32 count;
    MBMODELID model2;
    s16 masuId;
    s32 steal[4];
    HuVecF pos;
    char mes[16];
    s32 bestGrp;
    s32 best;
    s32 max;
    s32 total;
    s32 stealMax;

    if (!MBWipeSpecialStatGet()) {
        MBWipeDissolveFadeOut();
    }
    MBStatusDispForceSetAll(FALSE);
    model = fn_1_15640();
    model2 = fn_1_15688();
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &pos);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    fn_1_156D0(masuId);
    MBModelPosSetV(model, &pos);
    MBMotionSet(model, 1, 0x40000001);
    MBModelPosSet(model2, pos.x - 150.0f, pos.y, 150.0f + pos.z);
    MBMotionSet(model2, 1, 0x40000001);
    MBModelRotYSet(model2, 180.0 * (atan2(150.0, -150.0) / M_PI));
    MBCameraMasuViewSet(masuId, &lbl_1_rodata_A98, &lbl_1_rodata_AA4, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(1, 0x170031, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    if (work->rank != 0) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (i == work->rank - 1) {
                continue;
            }
            count = lbl_1_bss_22434->count[area * 4 + i];
            if (count > 0) {
                steal[i] = MBRandMod(count + 1);
            } else {
                steal[i] = 0;
            }
        }
        bestGrp = 0;
        best = -1;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (i == work->rank - 1) {
                continue;
            }
            count = lbl_1_bss_22434->count[area * 4 + i] - steal[i];
            if (count > best) {
                best = count;
                bestGrp = i;
            }
        }
        max = lbl_1_bss_22434->count[area * 4 + work->rank - 1] - best - 1;
        if (max > 0) {
            steal[work->rank - 1] = MBRandMod(max + 1);
        } else {
            steal[work->rank - 1] = 0;
        }
        total = 0;
        stealMax = 0;
        for (i = 0; i < MBPlayerTurnNum; i++) {
            total += steal[i];
            if (steal[i] > stealMax) {
                stealMax = steal[i];
            }
            OSReport(lbl_1_data_6D0, steal[i]);
        }
        OSReport(lbl_1_data_6D4, stealMax);
        if (total != 0) {
            MBAudFXDelaySet(30);
            MBAudFXPlay(0x34D);
            MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
            winId = MBWinCreate(1, 0x170032, 7);
            MBWinPlayerDisable(winId, -1);
            sprintf(mes, lbl_1_data_310, total);
            MBWinInsertMesSet(winId, (u32)mes, 0);
            MBWinWait(winId);
            goto steal;
        }
    }
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x170033, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBModelKill(model);
    MBModelKill(model2);
    for (i = 0; i < MBPlayerNum; i++) {
        CharModelVoiceFlagSet(GwPlayer[i].charNo, TRUE);
    }
    return;
steal:
    MBWipeFadeOut();
    MBModelKill(model);
    MBModelKill(model2);
    MBCameraPosViewSet(&work->center, MBCameraPlayerViewAngleGet(2), NULL, 4000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    winId = MBWinCreate(1, 0x170034, -1);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(winId, MBPlayerNameMesGet(work->rank - 1), 0);
    } else {
        MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(work->rank - 1), 0);
    }
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    ui = fn_1_64A4(area);
    while (ui->animProc != NULL) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (steal[i] != 0) {
            for (j = 0; j < 3; j++) {
                HuSprColorSet(ui->grp[i], j + 3, 0xC0, 0xC0, 0xC0);
            }
        }
    }
    HuPrcSleep(30);
    for (i = 1; i < stealMax + 1; i++) {
        for (j = 0; j < MBPlayerTurnNum; j++) {
            if (steal[j] >= i) {
                lbl_1_bss_22434->count[area * 4 + j]--;
            }
        }
        MBAudFXPlay(3);
        HuPrcSleep(4);
    }
    HuPrcSleep(30);
    fn_1_6C1C(ui);
    while (ui->animProc != NULL) {
        HuPrcVSleep();
    }
    fn_1_3698(area);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    for (i = 0; i < MBPlayerNum; i++) {
        CharModelVoiceFlagSet(GwPlayer[i].charNo, TRUE);
    }
}
/* Shared board math library (two copies, twins of w02dll), real prototypes. */
f32 fn_1_19C64( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b );
f32 fn_1_19E04(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 n);
f32 fn_1_19F88( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b );
f32 fn_1_1A190(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 limit);
f32 fn_1_1A37C( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b, s32 maxIter );
f32 fn_1_1A69C( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b, s32 maxIter );
f32 fn_1_1A950(W05SpeedFn fn, s32 arg1, s32 arg2, f32 t, f32 target, s32 maxStep);
f32 fn_1_1ABD8(W05SpeedFn fn, s32 arg1, s32 arg2, f32 lo, f32 x0, f32 x1, f32 target, s32 maxStep);
f32 fn_1_1B01C(HuVecF *start, HuVecF *control, HuVecF *end, f32 t);
f32 fn_1_1B0C0(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t);
f32 fn_1_1B17C(HuVecF *pts, s32 n, f32 t);
f32 fn_1_1B2CC(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t);
f32 fn_1_1B388(f32 p1, f32 p2, f32 p3, f32 p4, f32 t);
f32 fn_1_1B410(f32 p1, f32 p2, f32 p3, f32 p4, f32 u);
void fn_1_1B4E8(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t);
void fn_1_1B7A8(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t);
void fn_1_1BB58(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_1BE04(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_1C088(HuVecF *pts, s32 n, HuVecF *out, f32 t);
f32 fn_1_1C1F8(s32 i, s32 k, f32 x);
void fn_1_1C76C(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_1CA28(HuVecF *pts, s32 n, HuVecF *dst, f32 t);
void fn_1_1CB18(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3);
void fn_1_1CCF4(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1);
void fn_1_1CE44(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t);
void fn_1_1CEEC(Quaternion *dst, HuVecF *a, HuVecF *b);
void fn_1_1CFAC(Mtx *dst, HuVecF *a, HuVecF *b);
s32 fn_1_1D078(HuVecF *dst, f32 scale);
s32 fn_1_1D1C8(HuVecF *dst, f32 scale);
s32 fn_1_1D318( const HuVecF *src, s32 triangleCount, float inset, HuVecF *dst );
s32 fn_1_1D6AC(HuVecF *src, s32 count, HuVecF *dst);
void fn_1_1D898(void);
u32 fn_1_1D8C4(void);
void fn_1_1D8F4(HuVecF *a, HuVecF *b, HuVecF *dst, float t);
void fn_1_1D958(s32 playerNo, HuVecF *target, f32 angle, f32 height, s32 frames);
void fn_1_1DBF8(s16 modelId, f32 target, s32 frames);
f32 fn_1_1DCE4(void);
f32 fn_1_1DFEC(s32 index);
f32 fn_1_2134C( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b );
f32 fn_1_214EC(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 n);
f32 fn_1_21670( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b );
f32 fn_1_21878(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 limit);
f32 fn_1_21A64( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b, s32 maxIter );
f32 fn_1_21D84( W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b, s32 maxIter );
f32 fn_1_22038(W05SpeedFn fn, s32 arg1, s32 arg2, f32 t, f32 target, s32 maxStep);
f32 fn_1_222C0(W05SpeedFn fn, s32 arg1, s32 arg2, f32 lo, f32 x0, f32 x1, f32 target, s32 maxStep);
f32 fn_1_22704(HuVecF *start, HuVecF *control, HuVecF *end, f32 t);
f32 fn_1_227A8(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t);
f32 fn_1_22864(HuVecF *pts, s32 n, f32 t);
f32 fn_1_229B4(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t);
f32 fn_1_22A70(f32 p1, f32 p2, f32 p3, f32 p4, f32 t);
f32 fn_1_22AF8(f32 p1, f32 p2, f32 p3, f32 p4, f32 u);
void fn_1_22BD0(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t);
void fn_1_22E90(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t);
void fn_1_23240(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_234EC(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_23770(HuVecF *pts, s32 n, HuVecF *out, f32 t);
f32 fn_1_238E0(s32 i, s32 k, f32 x);
void fn_1_23E54(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_24110(HuVecF *pts, s32 n, HuVecF *dst, f32 t);
void fn_1_24200(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3);
void fn_1_243DC(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1);
void fn_1_2452C(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t);
void fn_1_245D4(Quaternion *dst, HuVecF *a, HuVecF *b);
void fn_1_24694(Mtx *dst, HuVecF *a, HuVecF *b);
s32 fn_1_24760(HuVecF *dst, f32 scale);
s32 fn_1_248B0(HuVecF *dst, f32 scale);
s32 fn_1_24A00( const HuVecF *src, s32 triangleCount, float inset, HuVecF *dst );
s32 fn_1_24D94(HuVecF *src, s32 count, HuVecF *dst);
void fn_1_24F80(void);
u32 fn_1_24FAC(void);
void fn_1_24FDC(HuVecF *a, HuVecF *b, HuVecF *dst, float t);
void fn_1_25040(s32 playerNo, HuVecF *target, f32 angle, f32 height, s32 frames);
void fn_1_252E0(s16 modelId, f32 target, s32 frames);
f32 fn_1_253CC(void);
f32 fn_1_256D4(s32 index);
/* 0x1E38C 44 B */
void fn_1_1E38C(void)
{
    MBCapsuleFuncSet(0x10, lbl_1_data_9DC);
}
/* 0x1E3B8 8176 B */
/* Capsule process work (HuPrcCurrentGet()->property, CAPSULEMAINWORK in capmain.c). */
typedef struct W05CapWork_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 targetNo;
    /* 0x08 */ s32 capsuleNo;
    /* 0x0C */ u8 unk0C[0x20 - 0x0C];
    /* 0x20 */ u8 objWork[0x1E88]; /* CAPSULEDATAAREA */
} W05CAPWORK;

/* One area the user's group has paid coins into (fn_1_1E3B8). */
typedef struct W05CapArea_s {
    /* 0x00 */ s32 area;
    /* 0x04 */ s32 count;
} W05CAPAREA;

extern void MBCapsuleReadyWait(void *work);
extern s32 MBCapsuleModelCreate(void *objWork, u32 dataNum, u32 *motTbl, s32 a, s32 b, s32 c);
extern void MBCapsuleVecChase(float weight, HuVecF *src, HuVecF *target, HuVecF *out);
extern float MBCapsuleAngleSumLerp(float t, float a, float b);
extern void MBCapsulePlayerMotShiftSet(s32 modelId, s32 motNo, u32 attr, BOOL shiftF);
extern void MBCapsulePlayerPosSet(void *objWork, s32 playerNo, s32 masuId, HuVecF *ofs);
extern void MBCapsulePlayerMotionSet(s32 playerNo, s32 time, s32 motNo, s32 nextMotNo, s32 c, u32 attr, s32 d, s32 e);
extern void MBCapsulePlayerWinPlay(int playerNo, int teamF, int motLoadF);
extern void MBCapsulePlayerLosePlay(int playerNo, int teamF, int motLoadF);
int MBPlayerGrpPlayerGet(int grpNo);
int MBPlayerGrpPlayerGetOther(int grpNo);

/* MBCapsuleFuncSet(0x10) main: a digger takes coins from one of the user's paid areas (picked weighted by
   the coins paid there), carries them to the target player and gives them to the target's group. If the area
   changes owner (or loses its owner) the old owner pays and the new owner gets type + 1 coins. */
void fn_1_1E3B8(void)
{
    s32 j;
    s32 i;
    s32 model;
    s32 targetNo;
    s32 steal;
    W05CAPAREA *entry;
    W05AREA *work;
    s32 loserSub;
    s32 area;
    s32 n;
    s32 oldRank;
    W05CAPWORK *cap;
    s32 loser;
    s32 model2;
    s32 other;
    s32 newRank;
    s32 playerNo;
    s32 grp;
    s32 model3;
    s32 masuId;
    s32 masu;
    s32 num;
    s32 sum;
    s32 pick;
    s32 count;
    s32 next;
    s32 rest;
    s32 max;
    s32 winner;
    s32 winnerSub;
    s32 ownerF;
    s32 lostF;
    s32 coinGrp;
    s32 loseGrp;
    s32 loseCoin;
    s32 gainGrp;
    s32 gainCoin;
    s32 loseGrp2;
    s32 loseCoin2;
    W05CAPAREA tmp;
    W05CAPAREA list[7];
    HuVecF path[5];
    HuVecF otherPos;
    HuVecF targetPos;
    HuVecF pos;
    HuVecF to;
    HuVecF from;
    HuVecF pos2;
    HuVecF masuPos;
    HuVecF rot;
    HuVecF dir;
    HuVecF nextPos;
    HuVecF start;
    char buf[16];
    f32 t;
    f32 rotY;
    f32 angle;

    cap = HuPrcCurrentGet()->property;
    ownerF = FALSE;
    lostF = FALSE;
    lbl_1_bss_22444 = (W05AREASAVE *)GwSystem.boardWork;
    playerNo = cap->playerNo;
    grp = W05PlayerGrpGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    targetNo = cap->targetNo;
    MBCapsuleReadyWait(cap);
    num = 0;
    for (entry = list, i = 0; i < 7; i++) {
        if (lbl_1_bss_22444->count[i * 4 + grp] != 0) {
            entry->area = i;
            entry->count = lbl_1_bss_22444->count[i * 4 + grp];
            num++;
            entry++;
        }
    }
    if (num <= 0) {
        area = MBRandMod(7);
    } else {
        for (i = 0; i < num - 1; i++) {
            for (j = i + 1; j < num; j++) {
                if (list[i].count < list[j].count) {
                    tmp = list[i];
                    list[i] = list[j];
                    list[j] = tmp;
                }
            }
        }
        entry = list;
        for (sum = 0, i = 0; i < num; i++, entry++) {
            sum += entry->count;
        }
        pick = sum * W05_RANDF();
        entry = list;
        for (sum = 0, i = 0; i < num; i++, entry++) {
            sum += entry->count;
            if (pick <= sum) {
                break;
            }
        }
        area = list[i].area;
    }
    count = lbl_1_bss_22444->count[area * 4 + grp];
    if (count > 20) {
        steal = count * (0.2f + 0.3f * W05_RANDF());
    } else if (count > 10) {
        steal = count * (0.3f + 0.4f * W05_RANDF());
    } else {
        steal = count * (0.4f + 0.5f * W05_RANDF());
    }
    rest = count - steal;
    max = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (i != grp && lbl_1_bss_22444->count[area * 4 + i] > max) {
            max = lbl_1_bss_22444->count[area * 4 + i];
        }
    }
    if (max > 0 && max == rest) {
        steal++;
    }
    if (steal < 1) {
        steal = 1;
    }
    if (steal > count) {
        steal = count;
    }
    if (steal < 0) {
        steal = 0;
    }
    work = &lbl_1_bss_20A0[area];
    masu = work->masuId;
    next = MBMasuMoveFlagFindLink(work->masuId, 0x2000);
    MBMasuPosGet(masu, &masuPos);
    MBMasuPosGet(next, &nextPos);
    PSVECSubtract(&nextPos, &masuPos, &dir);
    if (area != 6) {
        start.x = masuPos.x + 0.5f * dir.x;
        start.y = masuPos.y + 0.5f * dir.y;
        start.z = masuPos.z + 0.5f * dir.z;
    } else {
        start = masuPos;
    }
    MBWipeDissolveFadeOut();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    model = MBCapsuleModelCreate(cap->objWork, 0x13000D, lbl_1_data_9FC, 0, 0, 0);
    MBModelDispSet(model, FALSE);
    model2 = MBCapsuleModelCreate(cap->objWork, 0x13001B, NULL, 0, 0, 0);
    MBModelDispSet(model2, FALSE);
    model3 = MBCapsuleModelCreate(cap->objWork, 0x13001C, NULL, 1, 0, 0);
    MBModelScaleSet(model3, 1.0f, 1.0f, 1.0f);
    MBModelRotSet(model3, 0.0f, 170.0f, 0.0f);
    MBModelDispSet(model3, FALSE);
    n = 0;
    if (area != 6) {
        path[n++] = start;
        path[n++] = nextPos;
        while ((next = MBMasuMoveFlagFindLink(next, 0x2000)) >= 0) {
            MBMasuPosGet(next, &nextPos);
            path[n++] = nextPos;
        }
    } else {
        dir = nextPos;
        dir.z += 50.0f;
        path[n++] = dir;
        dir = nextPos;
        dir.z -= 100.0f;
        path[n++] = dir;
    }
    path[n++] = work->center;
    dir.x = dir.z = 0.0f;
    if (area != 6) {
        dir.y = 100.0f;
    } else {
        dir.y = 250.0f;
    }
    rot.y = rot.z = 0.0f;
    rot.x = -20.0f;
    MBCameraMasuViewSet(masu, &rot, &dir, 2200.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    from = start;
    to = from;
    to.y += 1000.0f;
    MBModelDispSet(model, TRUE);
    MBMotionSet(model, 5, 0);
    MBMotionSpeedSet(model, 0.3f);
    for (i = 1; i <= 45u; i++) {
        t = i / 45.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &from, &to, &pos);
        MBModelPosSetV(model, &pos);
        HuPrcVSleep();
    }
    MBMotionSpeedSet(model, 1.0f);
    while (MBMotionEndCheck(model) == FALSE) {
        HuPrcVSleep();
    }
    MBCapsulePlayerMotShiftSet(model, 3, 0, TRUE);
    MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x326);
    MBWinCreate(1, 0x1A0017, 6);
    if (!GWTeamFGet()) {
        MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBTopWinInsertMesSet(MBPlayerTagNameMesGet(grp), 0);
    }
    MBTopWinWait();
    HuPrcSleep(6);
    MBMotionShiftSet(model, 2, 0.0f, 8.0f, 0x40000001);
    MBModelRotGet(model, &dir);
    rotY = dir.y;
    PSVECSubtract(&nextPos, &start, &dir);
    angle = 180.0 * (atan2(dir.x, dir.z) / M_PI);
    for (i = 1; i <= 18u; i++) {
        t = i / 18.0f;
        MBModelRotSet(model, 0.0f, MBCapsuleAngleSumLerp(t * t, rotY, angle), 0.0f);
        HuPrcVSleep();
    }
    if (area == 6) {
        MBModelPosGet(model, &pos);
        MBMotionShiftSet(model, 4, 60.0f, 8.0f, 0);
        for (i = 1; i < 45u; i++) {
            t = i / 45.0f;
            MBCapsuleVecChase(t, &pos, &path[0], &dir);
            dir.y += 3.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
            MBModelPosSetV(model, &dir);
            if (i == 30) {
                MBMotionShiftSet(model, 5, 0.0f, 8.0f, 0);
            }
            HuPrcVSleep();
        }
        MBMotionShiftSet(model, 2, 0.0f, 8.0f, 0x40000001);
    }
    fn_1_205C0(model, path, n, area, 90);
    HuPrcSleep(30);
    MBModelHookSet(model, lbl_1_data_A20, model3);
    MBModelDispSet(model3, TRUE);
    MBMotionSet(model, 7, 0x40000001);
    fn_1_205C0(model, path, n, area, -90);
    MBMotionSet(model, 6, 0x40000001);
    if (steal > 0) {
        MBAudFXPlay(0x326);
        MBWinCreate(1, 0x1A0018, 6);
        sprintf(buf, lbl_1_data_A2B, steal);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinWait();
    }
    PSVECSubtract(&start, &nextPos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &dir, 150.0f);
    MBModelPosGet(model, &to);
    PSVECAdd(&to, &dir, &to);
    to.y += 200.0f;
    from = to;
    from.y += 1000.0f;
    MBModelDispSet(model2, TRUE);
    MBModelAttrSet(model2, 0x40000001);
    for (i = 1; i <= 90u; i++) {
        t = i / 90.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &to, &from, &pos2);
        MBModelPosSetV(model2, &pos2);
        HuPrcVSleep();
    }
    HuPrcSleep(12);
    MBModelPosGet(model, &to);
    from = pos2;
    MBMotionSet(model, 8, 0);
    for (i = 1; i <= 30u; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(t, &to, &from, &pos);
        pos.y += 2.5 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
        MBModelPosSetV(model, &pos);
        HuPrcVSleep();
    }
    MBMotionSet(model, 6, 0x40000001);
    dir = pos;
    for (i = 1; i <= 12u; i++) {
        t = i / 12.0f;
        pos = dir;
        pos.y -= 0.3f * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
        pos2 = pos;
        MBModelPosSetV(model, &pos);
        MBModelPosSetV(model2, &pos2);
        HuPrcVSleep();
    }
    HuPrcSleep(12);
    MBModelPosGet(model, &to);
    from = to;
    from.y += 1000.0f;
    for (i = 1; i <= 90u; i++) {
        t = i / 90.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &from, &to, &pos);
        pos2 = pos;
        MBModelPosSetV(model, &pos);
        MBModelPosSetV(model2, &pos2);
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    MBModelDispSet(model2, FALSE);
    MBModelDispSet(model3, FALSE);
    if (steal != 0) {
        oldRank = work->rank - 1;
        fn_1_20DC0(W05PlayerGrpGet(playerNo), area, steal);
        fn_1_20D20(area);
        newRank = work->rank - 1;
        if (newRank >= 0 && newRank != oldRank) {
            fn_1_49C8(area, oldRank, newRank);
            ownerF = TRUE;
        } else if (newRank < 0) {
            fn_1_49C8(area, oldRank, -1);
            lostF = TRUE;
        }
    }
    MBWipeDissolveFadeOut();
    other = MBPlayerOtherGet(targetNo);
    if (other < 0) {
        MBPlayerPosGet(targetNo, &targetPos);
        MBPlayerPosFixSnapSet(targetNo, FALSE);
        MBCapsulePlayerPosSet(cap->objWork, targetNo, GwPlayer[targetNo].masuId, NULL);
        MBPlayerDispSet(targetNo, TRUE);
    } else {
        MBPlayerPosGet(targetNo, &targetPos);
        MBPlayerPosFixSnapSet(targetNo, FALSE);
        dir.y = dir.z = 0.0f;
        dir.x = -65.0f;
        MBCapsulePlayerPosSet(cap->objWork, targetNo, GwPlayer[targetNo].masuId, &dir);
        MBPlayerDispSet(targetNo, TRUE);
        MBPlayerPosGet(other, &otherPos);
        MBPlayerPosFixSnapSet(other, FALSE);
        dir.y = dir.z = 0.0f;
        dir.x = 65.0f;
        MBCapsulePlayerPosSet(cap->objWork, other, GwPlayer[other].masuId, &dir);
        MBPlayerDispSet(other, TRUE);
    }
    MBCameraPlayerViewNextSnapSet(targetNo, 0);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    MBMasuPosGet(GwPlayer[targetNo].masuId, &to);
    to.y += 200.0f;
    to.z -= 150.0f;
    from = to;
    from.y += 800.0f;
    MBModelDispSet(model, TRUE);
    MBModelRotSet(model, 0.0f, 0.0f, 0.0f);
    MBModelDispSet(model2, TRUE);
    MBMotionSet(model, 1, 0x40000001);
    for (i = 1; i <= 75u; i++) {
        t = i / 75.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &to, &from, &pos);
        pos2 = pos;
        MBModelPosSetV(model, &pos);
        MBModelPosSetV(model2, &pos2);
        HuPrcVSleep();
    }
    if (steal > 0) {
        MBAudFXPlay(0x326);
        MBWinCreate(1, 0x1A0019, 6);
        sprintf(buf, lbl_1_data_A2B, steal);
        MBTopWinInsertMesSet((u32)buf, 0);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        MBCapsulePlayerMotShiftSet(model, 4, 0, TRUE);
        coinGrp = W05PlayerGrpGet(targetNo);
        MBCoinAddExec(0, coinGrp, steal, 1, 1, 0, 1, 1, 1, 1);
        MBMotionShiftSet(model, 1, 0.0f, 8.0f, 0x40000001);
        MBCapsulePlayerWinPlay(targetNo, 1, 1);
    } else {
        MBAudFXPlay(0x326);
        MBWinCreate(1, 0x1A001C, 6);
        MBTopWinPlayerDisable(targetNo);
        MBTopWinWait();
        MBCapsulePlayerLosePlay(targetNo, 1, 1);
    }
    for (i = 1; i <= 60u; i++) {
        t = i / 60.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &from, &to, &pos);
        pos2 = pos;
        MBModelPosSetV(model, &pos);
        MBModelPosSetV(model2, &pos2);
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    MBModelDispSet(model2, FALSE);
    MBWipeDissolveFadeOut();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBCapsulePlayerPosSet(cap->objWork, targetNo, -1, NULL);
    MBPlayerPosSetV(targetNo, &targetPos);
    MBPlayerPosFixSnapSet(targetNo, TRUE);
    if (other >= 0) {
        MBCapsulePlayerPosSet(cap->objWork, other, -1, NULL);
        MBPlayerPosSetV(other, &otherPos);
        MBPlayerPosFixSnapSet(other, TRUE);
    }
    dir.x = dir.z = 0.0f;
    dir.y = 100.0f;
    rot.y = rot.z = 0.0f;
    rot.x = -20.0f;
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    winner = winnerSub = loser = loserSub = -1;
    if (ownerF && oldRank == W05PlayerGrpGet(playerNo)) {
        if (!GWTeamFGet()) {
            winner = newRank;
            winnerSub = -1;
            loser = oldRank;
            loserSub = -1;
            MBWinCreate(1, 0x1A001A, 0);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(oldRank), 0);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(newRank), 1);
        } else {
            winner = MBPlayerGrpPlayerGet(newRank);
            winnerSub = MBPlayerGrpPlayerGetOther(newRank);
            loser = MBPlayerGrpPlayerGet(oldRank);
            loserSub = MBPlayerGrpPlayerGetOther(oldRank);
            MBWinCreate(1, 0x1A001B, 0);
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(oldRank), 0);
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(newRank), 1);
        }
        MBTopWinWait();
        loseCoin = -(work->type + 1);
        loseGrp = W05PlayerGrpGet(loser);
        MBCoinAddExec(1, loseGrp, loseCoin, -1, 1, 1, 0, 0, 1, 1);
        gainCoin = work->type + 1;
        gainGrp = W05PlayerGrpGet(winner);
        MBCoinAddExec(1, gainGrp, gainCoin, 1, 1, 1, 0, 0, 1, 1);
        MBPlayerCommonMotionCreate(loser, 13);
        if (loserSub >= 0) {
            MBPlayerCommonMotionCreate(loserSub, 13);
        }
        MBPlayerCommonMotionCreate(winner, 12);
        if (winnerSub >= 0) {
            MBPlayerCommonMotionCreate(winnerSub, 12);
        }
        MBCapsulePlayerMotionSet(loser, 10, 13, 1, 0, 0x40000001, 1, 1);
        if (loserSub >= 0) {
            MBCapsulePlayerMotionSet(loserSub, 10, 13, 1, 0, 0x40000001, 1, 1);
        }
        MBCapsulePlayerMotionSet(winner, 10, 12, 1, 0, 0x40000001, 1, 1);
        if (winnerSub >= 0) {
            MBCapsulePlayerMotionSet(winnerSub, 10, 12, 1, 0, 0x40000001, 1, 1);
        }
        HuPrcSleep(210);
        MBPlayerCommonMotionKill(loser, 13);
        if (loserSub >= 0) {
            MBPlayerCommonMotionKill(loserSub, 13);
        }
        MBPlayerCommonMotionKill(winner, 12);
        if (winnerSub >= 0) {
            MBPlayerCommonMotionKill(winnerSub, 12);
        }
    } else if (lostF) {
        if (!GWTeamFGet()) {
            loser = oldRank;
            loserSub = -1;
            MBWinCreate(1, 0x1A001D, 0);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(oldRank), 0);
        } else {
            loser = MBPlayerGrpPlayerGet(oldRank);
            loserSub = MBPlayerGrpPlayerGetOther(oldRank);
            MBWinCreate(1, 0x1A001E, 0);
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(oldRank), 0);
        }
        MBTopWinWait();
        loseCoin2 = -(work->type + 1);
        loseGrp2 = W05PlayerGrpGet(loser);
        MBCoinAddExec(1, loseGrp2, loseCoin2, -1, 1, 1, 0, 0, 1, 1);
        MBPlayerCommonMotionCreate(loser, 13);
        if (loserSub >= 0) {
            MBPlayerCommonMotionCreate(loserSub, 13);
        }
        MBCapsulePlayerMotionSet(loser, 10, 13, 1, 0, 0x40000001, 1, 1);
        if (loserSub >= 0) {
            MBCapsulePlayerMotionSet(loserSub, 10, 13, 1, 0, 0x40000001, 1, 1);
        }
        HuPrcSleep(210);
        MBPlayerCommonMotionKill(loser, 13);
        if (loserSub >= 0) {
            MBPlayerCommonMotionKill(loserSub, 13);
        }
    } else if (steal != 0) {
        MBCapsulePlayerLosePlay(playerNo, 1, 1);
    }
    HuPrcEnd();
}
/* 0x203A8 4 B */ void fn_1_203A8(void) {}
/* 0x203AC 532 B */
f32 fn_1_203AC(s16 area, HuVecF *pos)
{
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 i;
    HuVecF d;
    f32 dist;
    f32 t;

    lbl_1_bss_22440 = (work->type != 2) ? lbl_1_rodata_C58 : lbl_1_rodata_C70;
    d.x = pos->x - work->center.x;
    d.y = 0.0f;
    d.z = pos->z - work->center.z;
    dist = PSVECMag(&d);
    for (i = 0; i < 3; i++) {
        if (dist < lbl_1_bss_22440[i].dist) {
            break;
        }
    }
    if (i == 0) {
        return work->center.y + lbl_1_bss_22440[i].height;
    }
    if (i > 0 && i < 3) {
        t = (lbl_1_bss_22440[i].dist - dist) / (lbl_1_bss_22440[i].dist - lbl_1_bss_22440[i - 1].dist);
        return work->center.y + lbl_1_bss_22440[i].height + t * (lbl_1_bss_22440[i - 1].height - lbl_1_bss_22440[i].height);
    }
    return work->center.y + lbl_1_bss_22440[2].height;
}
/* 0x205C0 1596 B */
void fn_1_205C0(MBMODELID model, HuVecF *pts, s32 num, s32 area, s32 frames)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF pos;
    HuVecF tan0;
    HuVecF tan1;
    HuVecF dir;
    HuVecF ofs;
    HuVecF d1;
    HuVecF d0;
    HuVecF *pt;
    s32 i;
    s32 step;
    W05AREA *work;
    s32 k;
    s32 seg;
    s32 last;
    s32 end;
    f32 t;
    f32 dist;
    f32 alpha;

    last = -1;
    work = &lbl_1_bss_20A0[area];
    if (frames >= 0) {
        i = 0;
        end = frames;
        step = 1;
    } else {
        frames = -frames;
        i = frames;
        end = 0;
        step = -1;
    }
    do {
        seg = i * (num - 1) / frames;
        if (seg != last) {
            k = seg;
            if (k > num - 1) {
                k = num - 1;
            }
            pt = &pts[k];
            if (k == 0) {
                PSVECSubtract(&pt[1], &pt[0], &d0);
            } else {
                PSVECSubtract(&pt[1], &pt[-1], &d0);
            }
            if (k == num - 2) {
                PSVECSubtract(&pt[1], &pt[0], &d1);
            } else {
                PSVECSubtract(&pt[2], &pt[0], &d1);
            }
            PSVECScale(&d0, &d0, 0.5f);
            PSVECScale(&d1, &d1, 0.5f);
            p0 = pt[0];
            p1 = pt[1];
            tan0 = d0;
            tan1 = d1;
            last = seg;
        }
        t = (f32)((num - 1) * i - seg * frames) / frames;
        pos.x = p0.x + t * (p1.x - p0.x);
        pos.z = p0.z + t * (p1.z - p0.z);
        pos.y = fn_1_203AC(area, &pos);
        MBModelPosSetV(model, &pos);
        dir.x = MBHermiteCalcSlope(p0.x, p1.x, tan0.x, tan1.x, t);
        dir.y = MBHermiteCalcSlope(p0.y, p1.y, tan0.y, tan1.y, t);
        dir.z = MBHermiteCalcSlope(p0.z, p1.z, tan0.z, tan1.z, t);
        if (step >= 0) {
            MBModelRotYSet(model, 180.0 * (atan2(dir.x, dir.z) / M_PI));
        } else {
            MBModelRotYSet(model, 180.0 * (atan2(-dir.x, -dir.z) / M_PI));
        }
        PSVECSubtract(&work->center, &pos, &ofs);
        ofs.y = 0.0f;
        dist = PSVECMag(&ofs);
        if (dist < 500.0f && step >= 0) {
            MBMotionSpeedSet(work->model, 1.0f);
        } else if (dist > 500.0f && step < 0) {
            MBMotionSpeedSet(work->model, -1.0f);
        }
        alpha = (dist - 100.0f) / 200.0f;
        if (alpha < 0.0f) {
            alpha = 0.0f;
        } else if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        MBModelTPLvlSet(model, alpha);
        HuPrcVSleep();
        i += step;
    } while (i != end);
}
/* 0x20D20 160 B */
void fn_1_20D20(s16 area)
{
    W05AREA *work = &lbl_1_bss_20A0[area];
    s32 i;
    s32 count;

    work->rank = 0;
    work->best = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        count = lbl_1_bss_22444->count[area * 4 + i];
        if (count > work->best) {
            work->rank = i + 1;
            work->best = count;
        }
    }
}
void ObjectSetup(void)
{
    MBObjectSetup(4, fn_1_D4, fn_1_578);
}

static inline void *W01Alloc(int size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
}
#define W05KNOT1(j) (((f32 *)lbl_1_bss_2243C)[j])
#define W05KNOT2(j) (((f32 *)lbl_1_bss_2244C)[j])
static const f32 W05PickBase1[4] = {0.3f, 0.5f, 0.7f, 0.9f};
static const f32 W05PickBase2[4] = {0.3f, 0.5f, 0.7f, 0.9f};

/* Trapezoid rule over [a, b] in 10 steps: fn(arg1..arg4, x) is the integrand. */
f32 fn_1_19C64(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b)
{
    s32 i;
    s32 n;
    f32 sum;
    f32 x;
    f32 h;

    n = 10;
    h = (b - a) / n;
    x = a;
    sum = 0.0f;
    for (i = 0; i < n - 1; i++) {
        x += h;
        sum += fn(arg1, arg2, arg3, arg4, x);
    }
    sum = h * 0.5 * (fn(arg1, arg2, arg3, arg4, a) + fn(arg1, arg2, arg3, arg4, b) + (2.0 * sum));
    return sum;
}

/* Trapezoid rule over [a, b] in n steps: fn(arg1, arg2, x) is the integrand. */
f32 fn_1_19E04(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 n)
{
    s32 i;
    s32 count;
    f32 sum;
    f32 x;
    f32 h;

    count = n;
    h = (b - a) / count;
    x = a;
    sum = 0.0f;
    for (i = 0; i < count - 1; i++) {
        x += h;
        sum += fn(arg1, arg2, x);
    }
    sum = h * 0.5f * (fn(arg1, arg2, a) + fn(arg1, arg2, b) + (2.0 * sum));
    return sum;
}

f32 fn_1_19F88(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b)
{
    s32 limit = 10;
    f32 s = 0.0f;
    f32 h = b - a;
    f32 t = h * (fn(arg1, arg2, arg3, arg4, a) + fn(arg1, arg2, arg3, arg4, b)) * 0.5f;
    f32 sum;
    s32 i;
    s32 n;

    for (n = 1; n <= limit; n *= 2) {
        sum = 0.0f;
        for (i = 1; i <= n; i++) {
            sum += fn(arg1, arg2, arg3, arg4, a + h * (i - 0.5f));
        }
        sum *= h;
        s = (1.0f / 3.0f) * (t + (2.0f * sum));
        h *= 0.5f;
        t = (t + sum) * 0.5f;
    }
    return s;
}

f32 fn_1_1A190(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 limit)
{
    f32 s = 0.0f;
    f32 h = b - a;
    f32 t = h * (fn(arg1, arg2, a) + fn(arg1, arg2, b)) * 0.5f;
    f32 sum;
    s32 i;
    s32 n;

    for (n = 1; n <= limit; n *= 2) {
        sum = 0.0f;
        for (i = 1; i <= n; i++) {
            sum += fn(arg1, arg2, a + h * (i - 0.5f));
        }
        sum *= h;
        s = (1.0f / 3.0f) * (t + (2.0f * sum));
        h *= 0.5f;
        t = (t + sum) * 0.5f;
    }
    return s;
}

f32 fn_1_1A37C(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 t, f32 target, s32 maxStep)
{
    s32 iter;
    f32 speed;
    f32 err;
    f32 prev;
    f32 minSpeed;

    minSpeed = 0.1f;
    iter = 0;
    do {
        err = fn_1_19F88(fn, arg1, arg2, arg3, arg4, 0.0f, t) - target;
        if (fabs(speed = fn(arg1, arg2, arg3, arg4, t)) < minSpeed) {
            speed = 1.0f;
        }
        prev = t;
        t -= err / speed;
        iter++;
    } while (t != prev && iter < maxStep);
    return t;
}

f32 fn_1_1A69C(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 t, f32 target, s32 maxStep)
{
    s32 iter;
    f32 speed;
    f32 err;
    f32 prev;
    f32 minSpeed;

    minSpeed = 0.1f;
    iter = 0;
    do {
        err = fn_1_19C64(fn, arg1, arg2, arg3, arg4, 0.0f, t) - target;
        if (fabs(speed = fn(arg1, arg2, arg3, arg4, t)) < minSpeed) {
            speed = 1.0f;
        }
        prev = t;
        t -= err / speed;
        iter++;
    } while (t != prev && iter < maxStep);
    return t;
}

f32 fn_1_1A950(W05SpeedFn fn, s32 arg1, s32 arg2, f32 t, f32 target, s32 maxStep)
{
    s32 iter;
    f32 speed;
    f32 err;
    f32 prev;
    f32 minSpeed;

    minSpeed = 0.1f;
    iter = 0;
    do {
        err = fn_1_19E04(fn, arg1, arg2, 1.0f, t, maxStep) - target;
        if (fabs(speed = fn(arg1, arg2, t)) < minSpeed) {
            speed = 1.0f;
        }
        prev = t;
        t -= err / speed;
        iter++;
    } while (t != prev && iter < maxStep);
    return t;
}

f32 fn_1_1ABD8(W05SpeedFn fn, s32 arg1, s32 arg2, f32 lo, f32 x0, f32 x1, f32 target, s32 maxStep)
{
    s32 k;
    f32 xa;
    f32 xb;
    f32 fa;
    f32 fb;
    f32 next;
    f32 eps;

    eps = 0.0001f;
    xa = x0;
    xb = x1;
    fa = fn_1_1A190(fn, arg1, arg2, lo, xa, maxStep) - target;
    for (k = 0; k < maxStep; k++) {
        fb = fn_1_1A190(fn, arg1, arg2, lo, xb, maxStep) - target;
        if (fabs(fb - fa) < eps) {
            break;
        }
        next = (xa * fb - xb * fa) / (fb - fa);
        if (fabs(xb - xa) < eps) {
            break;
        }
        xa = xb;
        xb = next;
        fa = fb;
    }
    return next;
}

/* Speed along a quadratic Bezier at t: length of its derivative. */
f32 fn_1_1B01C(HuVecF *start, HuVecF *control, HuVecF *end, f32 t)
{
    HuVecF slope;

    slope.x = MBBezierCalcSlope(start->x, control->x, end->x, t);
    slope.y = MBBezierCalcSlope(start->y, control->y, end->y, t);
    slope.z = MBBezierCalcSlope(start->z, control->z, end->z, t);
    return PSVECMag(&slope);
}

f32 fn_1_1B0C0(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t)
{
    HuVecF d;

    d.x = fn_1_1B410(p1->x, p2->x, p3->x, p4->x, t);
    d.y = fn_1_1B410(p1->y, p2->y, p3->y, p4->y, t);
    d.z = fn_1_1B410(p1->z, p2->z, p3->z, p4->z, t);
    return PSVECMag(&d);
}

f32 fn_1_1B17C(HuVecF *pts, s32 n, f32 t)
{
    HuVecF d;

    fn_1_1BE04(pts, n, &d, t);
    return sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

f32 fn_1_1B2CC(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t)
{
    HuVecF d;

    d.x = MBHermiteCalcSlope(p1->x, p2->x, p3->x, p4->x, t);
    d.y = MBHermiteCalcSlope(p1->y, p2->y, p3->y, p4->y, t);
    d.z = MBHermiteCalcSlope(p1->z, p2->z, p3->z, p4->z, t);
    return PSVECMag(&d);
}

f32 fn_1_1B388(f32 p1, f32 p2, f32 p3, f32 p4, f32 t)
{
    f32 v = 1.0f - t;

    return p4 * (t * (t * t))
         + (p3 * (v * ((3.0f * t) * t))
            + (p1 * (v * (v * v)) + p2 * (v * ((3.0f * t) * v))));
}

f32 fn_1_1B410(f32 p1, f32 p2, f32 p3, f32 p4, f32 u)
{
    f32 u2 = u * u;

    return (3.0f * u2) * p4
         + (p3 * ((-9.0f * u2) + (6.0f * u))
            + (p1 * (((-3.0f * u2) - (6.0f * u)) - 3.0f)
               + p2 * (3.0f + ((9.0f * u2) - (12.0f * u)))));
}

void fn_1_1B4E8(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t)
{
    dst->x = fn_1_1B388(p1->x, p2->x, p3->x, p4->x, t);
    dst->y = fn_1_1B388(p1->y, p2->y, p3->y, p4->y, t);
    dst->z = fn_1_1B388(p1->z, p2->z, p3->z, p4->z, t);
}

void fn_1_1B7A8(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t)
{
    dst->x = fn_1_1B410(p1->x, p2->x, p3->x, p4->x, t);
    dst->y = fn_1_1B410(p1->y, p2->y, p3->y, p4->y, t);
    dst->z = fn_1_1B410(p1->z, p2->z, p3->z, p4->z, t);
}

void fn_1_1BB58(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF acc;
    s32 order = 3;
    s32 last = n - 1;
    s32 i;
    s32 idx;
    f32 u;
    f32 a;
    f32 w;

    acc.x = acc.y = acc.z = 0.0f;
    for (i = -((order / 2) * 2); i <= last + (order / 2) * 2; i++) {
        u = t - (f32)i;
        a = (u < 0.0f) ? -u : u;
        if (a >= 0.0f && a <= 1.0f) {
            w = (4.0f + ((3.0f * a) * a * a - (6.0f * a) * a)) / 6.0f;
        } else if (a >= 1.0f && a <= 2.0f) {
            w = ((a - 2.0f) * ((-(a - 2.0f)) * (a - 2.0f))) / 6.0f;
        } else {
            w = 0.0f;
        }
        if (i < 0) {
            idx = 0;
        } else if (i > last) {
            idx = last;
        } else {
            idx = i;
        }
        acc.x = acc.x + w * pts[idx].x;
        acc.y = acc.y + w * pts[idx].y;
        acc.z = acc.z + w * pts[idx].z;
    }
    *out = acc;
}

void fn_1_1BE04(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF acc;
    s32 order = 3;
    s32 last = n - 1;
    s32 i;
    s32 idx;
    f32 u;
    f32 a;
    f32 w;

    acc.x = acc.y = acc.z = 0.0f;
    for (i = -((order / 2) * 2); i <= last + (order / 2) * 2; i++) {
        u = t - (f32)i;
        a = (u < 0.0f) ? -u : u;
        if (a >= 0.0f && a < 1.0f) {
            w = (1.5f * a) * a - 2.0f * a;
        } else if (a >= 1.0f && a < 2.0f) {
            w = ((2.0f * a) + ((-0.5f * a) * a)) - 2.0f;
        } else {
            w = 0.0f;
        }
        if (u >= 0.0f) {
            w = -w;
        }
        if (i < 0) {
            idx = 0;
        } else if (i > last) {
            idx = last;
        } else {
            idx = i;
        }
        acc.x = acc.x + w * pts[idx].x;
        acc.y = acc.y + w * pts[idx].y;
        acc.z = acc.z + w * pts[idx].z;
    }
    *out = acc;
}

void fn_1_1C088(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF *controlPointWork = W01Alloc(n * sizeof(HuVecF));
    int j;
    int k;

    memcpy(controlPointWork, pts, n * sizeof(HuVecF));
    for (j = 1; j < n; j++) {
        for (k = 0; k < n - j; k++) {
            controlPointWork[k].x = controlPointWork[k].x + t * (controlPointWork[k + 1].x - controlPointWork[k].x);
            controlPointWork[k].y = controlPointWork[k].y + t * (controlPointWork[k + 1].y - controlPointWork[k].y);
            controlPointWork[k].z = controlPointWork[k].z + t * (controlPointWork[k + 1].z - controlPointWork[k].z);
        }
    }
    *out = controlPointWork[0];
    HuMemDirectFree(controlPointWork);
}

f32 fn_1_1C1F8(s32 i, s32 k, f32 x)
{
    f32 left;
    f32 right;
    f32 d;

    if (k == 0) {
        if (x >= lbl_1_bss_2243C[i] && x < lbl_1_bss_2243C[i + 1]) {
            return 1.0f;
        }
        return 0.0f;
    }
    d = lbl_1_bss_2243C[i + k] - lbl_1_bss_2243C[i];
    if (d > 0.0f) {
        left = ((x - lbl_1_bss_2243C[i]) * fn_1_1C1F8(i, k - 1, x)) / d;
    } else {
        left = 0.0f;
    }
    d = lbl_1_bss_2243C[i + k + 1] - lbl_1_bss_2243C[i + 1];
    if (d > 0.0f) {
        right = ((lbl_1_bss_2243C[i + k + 1] - x) * fn_1_1C1F8(i + 1, k - 1, x)) / d;
    } else {
        right = 0.0f;
    }
    return left + right;
}

void fn_1_1C76C(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    s32 k;
    s32 order = 3;
    s32 i;
    HuVecF acc;
    f32 w;
    f32 *knotFree;
    f32 *knots;

    if (t < 0.0f) {
        *out = pts[0];
        return;
    }
    if (t >= 1.0f) {
        *out = pts[n - 1];
        return;
    }
    knots = HuMemDirectMallocNum(HEAP_HEAP, (n + order + 1) * sizeof(f32), 0x10000000);
    lbl_1_bss_2243C = knots;
    k = 0;
    for (i = 0; i <= order; i++) {
        lbl_1_bss_2243C[k++] = 0.0f;
    }
    for (i = 0; i < (n - order) - 1; i++) {
        lbl_1_bss_2243C[k++] = (f32)(i + 1) / (n - order);
    }
    for (i = 0; i <= order; i++) {
        lbl_1_bss_2243C[k++] = 1.0f;
    }
    acc.x = acc.y = acc.z = 0.0f;
    for (i = 0; i < n; i++) {
        w = fn_1_1C1F8(i, order, t);
        acc.x += w * pts[i].x;
        acc.y += w * pts[i].y;
        acc.z += w * pts[i].z;
    }
    knotFree = lbl_1_bss_2243C;
    HuMemDirectFree(knotFree);
    *out = acc;
}

void fn_1_1CA28(HuVecF *pts, s32 n, HuVecF *dst, f32 t)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF t0;
    HuVecF t1;

    fn_1_1CCF4(pts, (s32)(t * (f32)(n - 1)), n, &p0, &p1, &t0, &t1);
    MBHermiteCalcV(&p0, &p1, &t0, &t1, dst, (f32)fmod(t * (f32)(n - 1), 1.0));
}

void fn_1_1CB18(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3)
{
    HuVecF *cur;
    HuVecF next;
    HuVecF next2;
    HuVecF next3;

    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &pts[idx];
    if (idx == n - 1) {
        next = cur[0];
        next2 = next;
        next3 = next;
    } else if (idx == n - 2) {
        next = cur[1];
        next2 = next;
        next3 = next;
    } else if (idx == n - 3) {
        next = cur[1];
        next2 = cur[2];
        next3 = next2;
    } else {
        next = cur[1];
        next2 = cur[2];
        next3 = cur[3];
    }
    *p0 = cur[0];
    *p1 = next;
    *p2 = next2;
    *p3 = next3;
}

void fn_1_1CCF4(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1)
{
    HuVecF *cur;
    HuVecF a;
    HuVecF b;

    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &pts[idx];
    if (idx == 0) {
        PSVECSubtract(&cur[1], cur, &a);
    } else {
        PSVECSubtract(&cur[1], &cur[-1], &a);
    }
    if (idx == n - 2) {
        PSVECSubtract(&cur[1], cur, &b);
    } else {
        PSVECSubtract(&cur[2], cur, &b);
    }
    PSVECScale(&a, &a, 0.5f);
    PSVECScale(&b, &b, 0.5f);
    *p0 = *cur;
    *p1 = cur[1];
    *t0 = a;
    *t1 = b;
}

void fn_1_1CE44(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t)
{
    out->x = MBHermiteCalcSlope(p0->x, p1->x, p2->x, p3->x, t);
    out->y = MBHermiteCalcSlope(p0->y, p1->y, p2->y, p3->y, t);
    out->z = MBHermiteCalcSlope(p0->z, p1->z, p2->z, p3->z, t);
}

void fn_1_1CEEC(Quaternion *dst, HuVecF *a, HuVecF *b)
{
    f32 dot;
    f32 theta;
    f32 angle;
    HuVecF na;
    HuVecF nb;
    HuVecF axis;

    PSVECCrossProduct(a, b, &axis);
    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    dot = PSVECDotProduct(&na, &nb);
    theta = (f32)acos(dot);
    angle = theta;
    C_QUATRotAxisRad(dst, &axis, angle);
}

void fn_1_1CFAC(Mtx *dst, HuVecF *a, HuVecF *b)
{
    f32 dot;
    f32 theta;
    f32 angle;
    Quaternion q;
    HuVecF axis;
    HuVecF nb;
    HuVecF na;

    PSVECCrossProduct(a, b, &axis);
    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    dot = PSVECDotProduct(&na, &nb);
    theta = (f32)acos(dot);
    angle = theta;
    C_QUATRotAxisRad(&q, &axis, angle);
    PSMTXQuat(*dst, &q);
}

s32 fn_1_1D078(HuVecF *dst, f32 scale)
{
    s32 i;

    for (i = 0; i < 4; i++, dst += 3) {
        dst[0] = ((HuVecF *)lbl_1_data_1EC)[lbl_1_data_21C[(3 * i) + 0]];
        dst[1] = ((HuVecF *)lbl_1_data_1EC)[lbl_1_data_21C[(3 * i) + 1]];
        dst[2] = ((HuVecF *)lbl_1_data_1EC)[lbl_1_data_21C[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 4;
}

s32 fn_1_1D1C8(HuVecF *dst, f32 scale)
{
    s32 i;

    for (i = 0; i < 8; i++, dst += 3) {
        dst[0] = lbl_1_data_24C[lbl_1_data_294[(3 * i) + 0]];
        dst[1] = lbl_1_data_24C[lbl_1_data_294[(3 * i) + 1]];
        dst[2] = lbl_1_data_24C[lbl_1_data_294[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 8;
}

/* Path builder: splits each source triangle into four, insetting the edge midpoints (MP6 w01Dll fn_1_CCEC). */
s32 fn_1_1D318(
    const HuVecF *src,
    s32 triangleCount,
    float inset,
    HuVecF *dst
)
{
    HuVecF edge;
    HuVecF inner[3];
    s32 outputCount;
    HuVecF *copy;
    s32 allocationSize;
    HuVecF *allocation;
    HuVecF *triangle;
    s32 triangleIndex;
    s32 vertexIndex;
    s32 nextIndex;

    outputCount = 0;
    allocationSize = triangleCount * 3 * sizeof(HuVecF);
    allocation = HuMemDirectMallocNum(HEAP_HEAP, allocationSize, 0x10000000);
    triangle = allocation;
    copy = triangle;
    memcpy(copy, src, allocationSize);

    for (triangleIndex = 0; triangleIndex < triangleCount; triangleIndex++, triangle += 3) {
        for (vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
            nextIndex = vertexIndex + 1;
            if (nextIndex >= 3) {
                nextIndex = 0;
            }
            PSVECSubtract(&triangle[nextIndex], &triangle[vertexIndex], &edge);
            inner[vertexIndex].x = (0.5f * edge.x) + triangle[vertexIndex].x;
            inner[vertexIndex].y = (0.5f * edge.y) + triangle[vertexIndex].y;
            inner[vertexIndex].z = (0.5f * edge.z) + triangle[vertexIndex].z;
            PSVECNormalize(&inner[vertexIndex], &inner[vertexIndex]);
            PSVECScale(&inner[vertexIndex], &inner[vertexIndex], inset);
        }

        dst[outputCount++] = triangle[0];
        dst[outputCount++] = inner[0];
        dst[outputCount++] = inner[2];

        dst[outputCount++] = inner[0];
        dst[outputCount++] = triangle[1];
        dst[outputCount++] = inner[1];

        dst[outputCount++] = inner[2];
        dst[outputCount++] = inner[1];
        dst[outputCount++] = triangle[2];

        dst[outputCount++] = inner[0];
        dst[outputCount++] = inner[1];
        dst[outputCount++] = inner[2];
    }
    HuMemDirectFree(copy);
    return outputCount / 3;
}

s32 fn_1_1D6AC(HuVecF *src, s32 count, HuVecF *dst)
{
    float epsilon = 0.0001f;
    u8 *duplicate;
    HuVecF delta;
    s32 i;
    s32 j;
    s32 result;

    duplicate = MBMalloc(count);
    for (i = 0; i < count - 1; i++) {
        if (duplicate[i] != 0) {
            continue;
        }
        for (j = i + 1; j < count; j++) {
            if (duplicate[j] != 0) {
                continue;
            }
            PSVECSubtract(&src[j], &src[i], &delta);
            if (fabs(delta.x) < epsilon && fabs(delta.y) < epsilon && fabs(delta.z) < epsilon) {
                duplicate[j] = 1;
            }
        }
    }

    result = 0;
    for (i = 0; i < count; i++) {
        if (duplicate[i] == 0) {
            *dst++ = src[i];
            result++;
        }
    }
    HuMemDirectFree(duplicate);
    return result;
}

void fn_1_1D898(void)
{
    lbl_1_bss_22438 = OSGetTick();
}

u32 fn_1_1D8C4(void)
{
    return OSGetTick() - lbl_1_bss_22438;
}

/* Linear interpolation: dst = a + (b - a) * t. */
void fn_1_1D8F4(HuVecF *a, HuVecF *b, HuVecF *dst, float t)
{
    HuVecF d;

    PSVECSubtract(b, a, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(a, &d, dst);
}

void fn_1_1D958(s32 playerNo, HuVecF *target, f32 angle, f32 height, s32 frames)
{
    HuVecF pos;
    HuVecF step;
    HuVecF delta;
    s32 i;
    f32 rot0;
    f32 t;
    f32 turn;

    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosGet(playerNo, &pos);
    rot0 = MBPlayerRotYGet(playerNo);
    PSVECSubtract(target, &pos, &delta);
    for (i = 0; i <= frames; i++) {
        t = i / (f32)frames;
        if ((u32)i == frames - 6) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 2.0f, 0);
        }
        step.x = pos.x + t * delta.x;
        step.y = (pos.y + t * delta.y) + height * sin(M_PI * (180.0f * t) / 180.0);
        step.z = pos.z + t * delta.z;
        MBPlayerPosSetV(playerNo, &step);
        turn = i / 6.0f;
        if (turn > 1.0f) {
            turn = 1.0f;
        }
        MBPlayerRotYSet(playerNo, MBAngleLerp(rot0, angle, turn));
        MBPlayerWorkGet(playerNo)->masuPrev = frames - i;
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 2.0f, 0x40000001);
}

void fn_1_1DBF8(s16 modelId, f32 target, s32 frames)
{
    f32 t;
    f32 start;
    s32 i;

    start = MBModelRotYGet(modelId);
    for (i = 0; i < frames; i++) {
        t = (f32)i / (f32)(frames - 1);
        MBModelRotYSet(modelId, MBAngleEaseOut(start, target, t));
        HuPrcVSleep();
    }
}

/* Approximately normal random value in [0, 1): the mean of twelve W05_RANDF draws. */
f32 fn_1_1DCE4(void)
{
    return (W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF()
          + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF()) / 12.0f;
}

f32 fn_1_1DFEC(s32 index)
{
    f32 v;

    v = W05PickBase1[index] + (fn_1_1DCE4() - 0.5f);
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}

/* Trapezoid rule over [a, b] in 10 steps: fn(arg1..arg4, x) is the integrand. */
f32 fn_1_2134C(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b)
{
    s32 i;
    s32 n;
    f32 sum;
    f32 x;
    f32 h;

    n = 10;
    h = (b - a) / n;
    x = a;
    sum = 0.0f;
    for (i = 0; i < n - 1; i++) {
        x += h;
        sum += fn(arg1, arg2, arg3, arg4, x);
    }
    sum = h * 0.5 * (fn(arg1, arg2, arg3, arg4, a) + fn(arg1, arg2, arg3, arg4, b) + (2.0 * sum));
    return sum;
}

/* Trapezoid rule over [a, b] in n steps: fn(arg1, arg2, x) is the integrand. */
f32 fn_1_214EC(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 n)
{
    s32 i;
    s32 count;
    f32 sum;
    f32 x;
    f32 h;

    count = n;
    h = (b - a) / count;
    x = a;
    sum = 0.0f;
    for (i = 0; i < count - 1; i++) {
        x += h;
        sum += fn(arg1, arg2, x);
    }
    sum = h * 0.5f * (fn(arg1, arg2, a) + fn(arg1, arg2, b) + (2.0 * sum));
    return sum;
}

f32 fn_1_21670(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 a, f32 b)
{
    s32 limit = 10;
    f32 s = 0.0f;
    f32 h = b - a;
    f32 t = h * (fn(arg1, arg2, arg3, arg4, a) + fn(arg1, arg2, arg3, arg4, b)) * 0.5f;
    f32 sum;
    s32 i;
    s32 n;

    for (n = 1; n <= limit; n *= 2) {
        sum = 0.0f;
        for (i = 1; i <= n; i++) {
            sum += fn(arg1, arg2, arg3, arg4, a + h * (i - 0.5f));
        }
        sum *= h;
        s = (1.0f / 3.0f) * (t + (2.0f * sum));
        h *= 0.5f;
        t = (t + sum) * 0.5f;
    }
    return s;
}

f32 fn_1_21878(W05SpeedFn fn, s32 arg1, s32 arg2, f32 a, f32 b, s32 limit)
{
    f32 s = 0.0f;
    f32 h = b - a;
    f32 t = h * (fn(arg1, arg2, a) + fn(arg1, arg2, b)) * 0.5f;
    f32 sum;
    s32 i;
    s32 n;

    for (n = 1; n <= limit; n *= 2) {
        sum = 0.0f;
        for (i = 1; i <= n; i++) {
            sum += fn(arg1, arg2, a + h * (i - 0.5f));
        }
        sum *= h;
        s = (1.0f / 3.0f) * (t + (2.0f * sum));
        h *= 0.5f;
        t = (t + sum) * 0.5f;
    }
    return s;
}

f32 fn_1_21A64(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 t, f32 target, s32 maxStep)
{
    s32 iter;
    f32 speed;
    f32 err;
    f32 prev;
    f32 minSpeed;

    minSpeed = 0.1f;
    iter = 0;
    do {
        err = fn_1_21670(fn, arg1, arg2, arg3, arg4, 0.0f, t) - target;
        if (fabs(speed = fn(arg1, arg2, arg3, arg4, t)) < minSpeed) {
            speed = 1.0f;
        }
        prev = t;
        t -= err / speed;
        iter++;
    } while (t != prev && iter < maxStep);
    return t;
}

f32 fn_1_21D84(W05CurveEval fn, s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 t, f32 target, s32 maxStep)
{
    s32 iter;
    f32 speed;
    f32 err;
    f32 prev;
    f32 minSpeed;

    minSpeed = 0.1f;
    iter = 0;
    do {
        err = fn_1_2134C(fn, arg1, arg2, arg3, arg4, 0.0f, t) - target;
        if (fabs(speed = fn(arg1, arg2, arg3, arg4, t)) < minSpeed) {
            speed = 1.0f;
        }
        prev = t;
        t -= err / speed;
        iter++;
    } while (t != prev && iter < maxStep);
    return t;
}

f32 fn_1_22038(W05SpeedFn fn, s32 arg1, s32 arg2, f32 t, f32 target, s32 maxStep)
{
    s32 iter;
    f32 speed;
    f32 err;
    f32 prev;
    f32 minSpeed;

    minSpeed = 0.1f;
    iter = 0;
    do {
        err = fn_1_214EC(fn, arg1, arg2, 1.0f, t, maxStep) - target;
        if (fabs(speed = fn(arg1, arg2, t)) < minSpeed) {
            speed = 1.0f;
        }
        prev = t;
        t -= err / speed;
        iter++;
    } while (t != prev && iter < maxStep);
    return t;
}

f32 fn_1_222C0(W05SpeedFn fn, s32 arg1, s32 arg2, f32 lo, f32 x0, f32 x1, f32 target, s32 maxStep)
{
    s32 k;
    f32 xa;
    f32 xb;
    f32 fa;
    f32 fb;
    f32 next;
    f32 eps;

    eps = 0.0001f;
    xa = x0;
    xb = x1;
    fa = fn_1_21878(fn, arg1, arg2, lo, xa, maxStep) - target;
    for (k = 0; k < maxStep; k++) {
        fb = fn_1_21878(fn, arg1, arg2, lo, xb, maxStep) - target;
        if (fabs(fb - fa) < eps) {
            break;
        }
        next = (xa * fb - xb * fa) / (fb - fa);
        if (fabs(xb - xa) < eps) {
            break;
        }
        xa = xb;
        xb = next;
        fa = fb;
    }
    return next;
}

/* Speed along a quadratic Bezier at t: length of its derivative. */
f32 fn_1_22704(HuVecF *start, HuVecF *control, HuVecF *end, f32 t)
{
    HuVecF slope;

    slope.x = MBBezierCalcSlope(start->x, control->x, end->x, t);
    slope.y = MBBezierCalcSlope(start->y, control->y, end->y, t);
    slope.z = MBBezierCalcSlope(start->z, control->z, end->z, t);
    return PSVECMag(&slope);
}

f32 fn_1_227A8(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t)
{
    HuVecF d;

    d.x = fn_1_22AF8(p1->x, p2->x, p3->x, p4->x, t);
    d.y = fn_1_22AF8(p1->y, p2->y, p3->y, p4->y, t);
    d.z = fn_1_22AF8(p1->z, p2->z, p3->z, p4->z, t);
    return PSVECMag(&d);
}

f32 fn_1_22864(HuVecF *pts, s32 n, f32 t)
{
    HuVecF d;

    fn_1_234EC(pts, n, &d, t);
    return sqrtf(d.z * d.z + (d.x * d.x + d.y * d.y));
}

f32 fn_1_229B4(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t)
{
    HuVecF d;

    d.x = MBHermiteCalcSlope(p1->x, p2->x, p3->x, p4->x, t);
    d.y = MBHermiteCalcSlope(p1->y, p2->y, p3->y, p4->y, t);
    d.z = MBHermiteCalcSlope(p1->z, p2->z, p3->z, p4->z, t);
    return PSVECMag(&d);
}

f32 fn_1_22A70(f32 p1, f32 p2, f32 p3, f32 p4, f32 t)
{
    f32 v = 1.0f - t;

    return p4 * (t * (t * t))
         + (p3 * (v * ((3.0f * t) * t))
            + (p1 * (v * (v * v)) + p2 * (v * ((3.0f * t) * v))));
}

f32 fn_1_22AF8(f32 p1, f32 p2, f32 p3, f32 p4, f32 u)
{
    f32 u2 = u * u;

    return (3.0f * u2) * p4
         + (p3 * ((-9.0f * u2) + (6.0f * u))
            + (p1 * (((-3.0f * u2) - (6.0f * u)) - 3.0f)
               + p2 * (3.0f + ((9.0f * u2) - (12.0f * u)))));
}

void fn_1_22BD0(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t)
{
    dst->x = fn_1_22A70(p1->x, p2->x, p3->x, p4->x, t);
    dst->y = fn_1_22A70(p1->y, p2->y, p3->y, p4->y, t);
    dst->z = fn_1_22A70(p1->z, p2->z, p3->z, p4->z, t);
}

void fn_1_22E90(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t)
{
    dst->x = fn_1_22AF8(p1->x, p2->x, p3->x, p4->x, t);
    dst->y = fn_1_22AF8(p1->y, p2->y, p3->y, p4->y, t);
    dst->z = fn_1_22AF8(p1->z, p2->z, p3->z, p4->z, t);
}

void fn_1_23240(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF acc;
    s32 order = 3;
    s32 last = n - 1;
    s32 i;
    s32 idx;
    f32 u;
    f32 a;
    f32 w;

    acc.x = acc.y = acc.z = 0.0f;
    for (i = -((order / 2) * 2); i <= last + (order / 2) * 2; i++) {
        u = t - (f32)i;
        a = (u < 0.0f) ? -u : u;
        if (a >= 0.0f && a <= 1.0f) {
            w = (4.0f + ((3.0f * a) * a * a - (6.0f * a) * a)) / 6.0f;
        } else if (a >= 1.0f && a <= 2.0f) {
            w = ((a - 2.0f) * ((-(a - 2.0f)) * (a - 2.0f))) / 6.0f;
        } else {
            w = 0.0f;
        }
        if (i < 0) {
            idx = 0;
        } else if (i > last) {
            idx = last;
        } else {
            idx = i;
        }
        acc.x = acc.x + w * pts[idx].x;
        acc.y = acc.y + w * pts[idx].y;
        acc.z = acc.z + w * pts[idx].z;
    }
    *out = acc;
}

void fn_1_234EC(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF acc;
    s32 order = 3;
    s32 last = n - 1;
    s32 i;
    s32 idx;
    f32 u;
    f32 a;
    f32 w;

    acc.x = acc.y = acc.z = 0.0f;
    for (i = -((order / 2) * 2); i <= last + (order / 2) * 2; i++) {
        u = t - (f32)i;
        a = (u < 0.0f) ? -u : u;
        if (a >= 0.0f && a < 1.0f) {
            w = (1.5f * a) * a - 2.0f * a;
        } else if (a >= 1.0f && a < 2.0f) {
            w = ((2.0f * a) + ((-0.5f * a) * a)) - 2.0f;
        } else {
            w = 0.0f;
        }
        if (u >= 0.0f) {
            w = -w;
        }
        if (i < 0) {
            idx = 0;
        } else if (i > last) {
            idx = last;
        } else {
            idx = i;
        }
        acc.x = acc.x + w * pts[idx].x;
        acc.y = acc.y + w * pts[idx].y;
        acc.z = acc.z + w * pts[idx].z;
    }
    *out = acc;
}

void fn_1_23770(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF *controlPointWork = W01Alloc(n * sizeof(HuVecF));
    int j;
    int k;

    memcpy(controlPointWork, pts, n * sizeof(HuVecF));
    for (j = 1; j < n; j++) {
        for (k = 0; k < n - j; k++) {
            controlPointWork[k].x = controlPointWork[k].x + t * (controlPointWork[k + 1].x - controlPointWork[k].x);
            controlPointWork[k].y = controlPointWork[k].y + t * (controlPointWork[k + 1].y - controlPointWork[k].y);
            controlPointWork[k].z = controlPointWork[k].z + t * (controlPointWork[k + 1].z - controlPointWork[k].z);
        }
    }
    *out = controlPointWork[0];
    HuMemDirectFree(controlPointWork);
}

f32 fn_1_238E0(s32 i, s32 k, f32 x)
{
    f32 left;
    f32 right;
    f32 d;

    if (k == 0) {
        if (x >= lbl_1_bss_2244C[i] && x < lbl_1_bss_2244C[i + 1]) {
            return 1.0f;
        }
        return 0.0f;
    }
    d = lbl_1_bss_2244C[i + k] - lbl_1_bss_2244C[i];
    if (d > 0.0f) {
        left = ((x - lbl_1_bss_2244C[i]) * fn_1_238E0(i, k - 1, x)) / d;
    } else {
        left = 0.0f;
    }
    d = lbl_1_bss_2244C[i + k + 1] - lbl_1_bss_2244C[i + 1];
    if (d > 0.0f) {
        right = ((lbl_1_bss_2244C[i + k + 1] - x) * fn_1_238E0(i + 1, k - 1, x)) / d;
    } else {
        right = 0.0f;
    }
    return left + right;
}

void fn_1_23E54(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    s32 k;
    s32 order = 3;
    s32 i;
    HuVecF acc;
    f32 w;
    f32 *knotFree;
    f32 *knots;

    if (t < 0.0f) {
        *out = pts[0];
        return;
    }
    if (t >= 1.0f) {
        *out = pts[n - 1];
        return;
    }
    knots = HuMemDirectMallocNum(HEAP_HEAP, (n + order + 1) * sizeof(f32), 0x10000000);
    lbl_1_bss_2244C = knots;
    k = 0;
    for (i = 0; i <= order; i++) {
        lbl_1_bss_2244C[k++] = 0.0f;
    }
    for (i = 0; i < (n - order) - 1; i++) {
        lbl_1_bss_2244C[k++] = (f32)(i + 1) / (n - order);
    }
    for (i = 0; i <= order; i++) {
        lbl_1_bss_2244C[k++] = 1.0f;
    }
    acc.x = acc.y = acc.z = 0.0f;
    for (i = 0; i < n; i++) {
        w = fn_1_238E0(i, order, t);
        acc.x += w * pts[i].x;
        acc.y += w * pts[i].y;
        acc.z += w * pts[i].z;
    }
    knotFree = lbl_1_bss_2244C;
    HuMemDirectFree(knotFree);
    *out = acc;
}

void fn_1_24110(HuVecF *pts, s32 n, HuVecF *dst, f32 t)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF t0;
    HuVecF t1;

    fn_1_243DC(pts, (s32)(t * (f32)(n - 1)), n, &p0, &p1, &t0, &t1);
    MBHermiteCalcV(&p0, &p1, &t0, &t1, dst, (f32)fmod(t * (f32)(n - 1), 1.0));
}

void fn_1_24200(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3)
{
    HuVecF *cur;
    HuVecF next;
    HuVecF next2;
    HuVecF next3;

    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &pts[idx];
    if (idx == n - 1) {
        next = cur[0];
        next2 = next;
        next3 = next;
    } else if (idx == n - 2) {
        next = cur[1];
        next2 = next;
        next3 = next;
    } else if (idx == n - 3) {
        next = cur[1];
        next2 = cur[2];
        next3 = next2;
    } else {
        next = cur[1];
        next2 = cur[2];
        next3 = cur[3];
    }
    *p0 = cur[0];
    *p1 = next;
    *p2 = next2;
    *p3 = next3;
}

void fn_1_243DC(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1)
{
    HuVecF *cur;
    HuVecF a;
    HuVecF b;

    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &pts[idx];
    if (idx == 0) {
        PSVECSubtract(&cur[1], cur, &a);
    } else {
        PSVECSubtract(&cur[1], &cur[-1], &a);
    }
    if (idx == n - 2) {
        PSVECSubtract(&cur[1], cur, &b);
    } else {
        PSVECSubtract(&cur[2], cur, &b);
    }
    PSVECScale(&a, &a, 0.5f);
    PSVECScale(&b, &b, 0.5f);
    *p0 = *cur;
    *p1 = cur[1];
    *t0 = a;
    *t1 = b;
}

void fn_1_2452C(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t)
{
    out->x = MBHermiteCalcSlope(p0->x, p1->x, p2->x, p3->x, t);
    out->y = MBHermiteCalcSlope(p0->y, p1->y, p2->y, p3->y, t);
    out->z = MBHermiteCalcSlope(p0->z, p1->z, p2->z, p3->z, t);
}

void fn_1_245D4(Quaternion *dst, HuVecF *a, HuVecF *b)
{
    f32 dot;
    f32 theta;
    f32 angle;
    HuVecF na;
    HuVecF nb;
    HuVecF axis;

    PSVECCrossProduct(a, b, &axis);
    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    dot = PSVECDotProduct(&na, &nb);
    theta = (f32)acos(dot);
    angle = theta;
    C_QUATRotAxisRad(dst, &axis, angle);
}

void fn_1_24694(Mtx *dst, HuVecF *a, HuVecF *b)
{
    f32 dot;
    f32 theta;
    f32 angle;
    Quaternion q;
    HuVecF axis;
    HuVecF nb;
    HuVecF na;

    PSVECCrossProduct(a, b, &axis);
    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    dot = PSVECDotProduct(&na, &nb);
    theta = (f32)acos(dot);
    angle = theta;
    C_QUATRotAxisRad(&q, &axis, angle);
    PSMTXQuat(*dst, &q);
}

s32 fn_1_24760(HuVecF *dst, f32 scale)
{
    s32 i;

    for (i = 0; i < 4; i++, dst += 3) {
        dst[0] = ((HuVecF *)lbl_1_data_8D4)[lbl_1_data_904[(3 * i) + 0]];
        dst[1] = ((HuVecF *)lbl_1_data_8D4)[lbl_1_data_904[(3 * i) + 1]];
        dst[2] = ((HuVecF *)lbl_1_data_8D4)[lbl_1_data_904[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 4;
}

s32 fn_1_248B0(HuVecF *dst, f32 scale)
{
    s32 i;

    for (i = 0; i < 8; i++, dst += 3) {
        dst[0] = lbl_1_data_934[lbl_1_data_97C[(3 * i) + 0]];
        dst[1] = lbl_1_data_934[lbl_1_data_97C[(3 * i) + 1]];
        dst[2] = lbl_1_data_934[lbl_1_data_97C[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 8;
}

/* Path builder: splits each source triangle into four, insetting the edge midpoints (MP6 w01Dll fn_1_CCEC). */
s32 fn_1_24A00(
    const HuVecF *src,
    s32 triangleCount,
    float inset,
    HuVecF *dst
)
{
    HuVecF edge;
    HuVecF inner[3];
    s32 outputCount;
    HuVecF *copy;
    s32 allocationSize;
    HuVecF *allocation;
    HuVecF *triangle;
    s32 triangleIndex;
    s32 vertexIndex;
    s32 nextIndex;

    outputCount = 0;
    allocationSize = triangleCount * 3 * sizeof(HuVecF);
    allocation = HuMemDirectMallocNum(HEAP_HEAP, allocationSize, 0x10000000);
    triangle = allocation;
    copy = triangle;
    memcpy(copy, src, allocationSize);

    for (triangleIndex = 0; triangleIndex < triangleCount; triangleIndex++, triangle += 3) {
        for (vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
            nextIndex = vertexIndex + 1;
            if (nextIndex >= 3) {
                nextIndex = 0;
            }
            PSVECSubtract(&triangle[nextIndex], &triangle[vertexIndex], &edge);
            inner[vertexIndex].x = (0.5f * edge.x) + triangle[vertexIndex].x;
            inner[vertexIndex].y = (0.5f * edge.y) + triangle[vertexIndex].y;
            inner[vertexIndex].z = (0.5f * edge.z) + triangle[vertexIndex].z;
            PSVECNormalize(&inner[vertexIndex], &inner[vertexIndex]);
            PSVECScale(&inner[vertexIndex], &inner[vertexIndex], inset);
        }

        dst[outputCount++] = triangle[0];
        dst[outputCount++] = inner[0];
        dst[outputCount++] = inner[2];

        dst[outputCount++] = inner[0];
        dst[outputCount++] = triangle[1];
        dst[outputCount++] = inner[1];

        dst[outputCount++] = inner[2];
        dst[outputCount++] = inner[1];
        dst[outputCount++] = triangle[2];

        dst[outputCount++] = inner[0];
        dst[outputCount++] = inner[1];
        dst[outputCount++] = inner[2];
    }
    HuMemDirectFree(copy);
    return outputCount / 3;
}

s32 fn_1_24D94(HuVecF *src, s32 count, HuVecF *dst)
{
    float epsilon = 0.0001f;
    u8 *duplicate;
    HuVecF delta;
    s32 i;
    s32 j;
    s32 result;

    duplicate = MBMalloc(count);
    for (i = 0; i < count - 1; i++) {
        if (duplicate[i] != 0) {
            continue;
        }
        for (j = i + 1; j < count; j++) {
            if (duplicate[j] != 0) {
                continue;
            }
            PSVECSubtract(&src[j], &src[i], &delta);
            if (fabs(delta.x) < epsilon && fabs(delta.y) < epsilon && fabs(delta.z) < epsilon) {
                duplicate[j] = 1;
            }
        }
    }

    result = 0;
    for (i = 0; i < count; i++) {
        if (duplicate[i] == 0) {
            *dst++ = src[i];
            result++;
        }
    }
    HuMemDirectFree(duplicate);
    return result;
}

void fn_1_24F80(void)
{
    lbl_1_bss_22448 = OSGetTick();
}

u32 fn_1_24FAC(void)
{
    return OSGetTick() - lbl_1_bss_22448;
}

/* Linear interpolation: dst = a + (b - a) * t. */
void fn_1_24FDC(HuVecF *a, HuVecF *b, HuVecF *dst, float t)
{
    HuVecF d;

    PSVECSubtract(b, a, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(a, &d, dst);
}

void fn_1_25040(s32 playerNo, HuVecF *target, f32 angle, f32 height, s32 frames)
{
    HuVecF pos;
    HuVecF step;
    HuVecF delta;
    s32 i;
    f32 rot0;
    f32 t;
    f32 turn;

    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosGet(playerNo, &pos);
    rot0 = MBPlayerRotYGet(playerNo);
    PSVECSubtract(target, &pos, &delta);
    for (i = 0; i <= frames; i++) {
        t = i / (f32)frames;
        if ((u32)i == frames - 6) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 2.0f, 0);
        }
        step.x = pos.x + t * delta.x;
        step.y = (pos.y + t * delta.y) + height * sin(M_PI * (180.0f * t) / 180.0);
        step.z = pos.z + t * delta.z;
        MBPlayerPosSetV(playerNo, &step);
        turn = i / 6.0f;
        if (turn > 1.0f) {
            turn = 1.0f;
        }
        MBPlayerRotYSet(playerNo, MBAngleLerp(rot0, angle, turn));
        MBPlayerWorkGet(playerNo)->masuPrev = frames - i;
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 2.0f, 0x40000001);
}

void fn_1_252E0(s16 modelId, f32 target, s32 frames)
{
    f32 t;
    f32 start;
    s32 i;

    start = MBModelRotYGet(modelId);
    for (i = 0; i < frames; i++) {
        t = (f32)i / (f32)(frames - 1);
        MBModelRotYSet(modelId, MBAngleEaseOut(start, target, t));
        HuPrcVSleep();
    }
}

/* Approximately normal random value in [0, 1): the mean of twelve W05_RANDF draws. */
f32 fn_1_253CC(void)
{
    return (W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF()
          + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF() + W05_RANDF()) / 12.0f;
}

f32 fn_1_256D4(s32 index)
{
    f32 v;

    v = W05PickBase2[index] + (fn_1_253CC() - 0.5f);
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}
