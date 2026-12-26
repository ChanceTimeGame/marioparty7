#include "dolphin.h"
#include "game/board/audio.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/board/camera.h"
#include "game/board/effect.h"
#include "game/board/main.h"
#include "game/board/masu.h"
#include "game/board/math.h"
#include "game/board/model.h"
#include "game/board/opening.h"
#include "game/board/window.h"
#include "game/board/coin.h"
#include "game/board/comchoice.h"
#include "game/board/status.h"
#include "game/flag.h"
#include "game/charman.h"
#include "game/board/player.h"
#include "game/board/sai.h"

/* engine functions with no header in this tree */
s16 MBPlayerOtherGet(int playerNo);
void MBTamagoEnableSet(BOOL enableF);
void MBWalkNumDispSet(int playerNo, BOOL dispF);
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
BOOL MBPlayerRotateCheck(int playerNo);
s16 MBPlayerGrpStarGet(int grp);
u32 MBPlayerNameMesGet(int playerNo);
u32 MBPlayerTagNameMesGet(int tagNo);
s16 MBPlayerGrpCoinGet(int grp);
void MBStarGetExec(int playerNo);
void MBStarGetTeamExec(int grp);
void MBWipeFadeOut(void);
void MBWipeFadeIn(void);
MBMODELID MBPlayerModelGet(int playerNo);
void MBPlayerCmdMoveToObjPush(int playerNo, int type, int time, s16 modelId, char *objName);
void MBPlayerCmdWaitPush(int playerNo, int time);
void MBPlayerCmdMoveToVPush(int playerNo, int type, int time, HuVecF *pos);
void MBWipeDissolveFadeIn(void);
void MBPlayerPosFixPosGet(int playerNo, int masuId, BOOL flag1, BOOL flag2, HuVecF *outPos);
void MBWipeDissolveFadeOut(void);
u16 MBPadBtnDown(int no);
HU3D_MODELID MBPlayerModelIDGet(int playerNo);
BOOL MBPadBtnADownOther(int no);
void MBPlayerCmdMasuJumpPush(int playerNo, int type, int time, s32 masuId);
void MBPlayerRotGet(int playerNo, HuVecF *rot);
u16 MBPadBtn(int no);
void MBPlayerMtxSet(int playerNo, Mtx matrix);
void MBPlayerPosReset(int playerNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
float MBPlayerRotYGet(int playerNo);
BOOL MBPlayerMotionEndCheck(int playerNo);
void MBWipeWhiteFadeOutTime(int duration);
void MBPlayerDispSet(int playerNo, BOOL dispF);
void MBPlayerPosFix(int playerNo, int masuId, BOOL resetF);
BOOL MBModelBiriQKill(HU3D_MODELID modelId);
void MBModelBiriQCreate(HU3D_MODELID modelId);
void MBModelBiriQColorSet(HU3D_MODELID modelId, s32 type, float tpLvl, GXColor *color);
int MBBoardDataNumGet(int dataNum);

extern void *memset(void *dst, int val, u32 n);
extern BOOL MBKillCheck(void);
extern void MBPlayerPreTurnHookSet(int playerNo, MBHOOK hook);
extern int MBWipeSpecialStatGet(void);
extern void MBWipeSpecialCreate(int type, int arg1, int arg2);
extern void MBWipeFadeInMain(int time);
extern int MBPlayerMotionCreate(int playerNo, int dataNum);
extern void MBCoinCollectEffCreate(HuVecF *pos);
extern void MBPlayerPosSet(int playerNo, float x, float y, float z);
extern void HuDataDirClose(int dataNum);
extern OSTick OSGetTick(void);
extern void *MBMalloc(int size);
extern void MBPlayerCoinAdd(int playerNo, int coin);
extern void MBSingleWin(int playerNo);

/* Argument of the coin burst picker fn_1_77F0: the player and the side (0 or 1) of bss_318. */
typedef struct W02BurstArg_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ u8 unk04[0x34];
    /* 0x38 */ s32 side;
} W02BURSTARG; /* size 0x3C */

/* Candidate of fn_1_77F0 (stack array, stride 0x10): a live coin (type 0) or rock (type 1). */
/* Place on the bridge path: column (x) and row (z), set by fn_1_817C. */
typedef struct W02Grid_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 z;
} W02GRID;

typedef struct W02BurstEnt_s {
    /* 0x00 */ s32 hit;
    /* 0x04 */ s32 type;
    /* 0x08 */ W02GRID grid;
} W02BURSTENT;

/* Bridge entry (bss_4, 3 entries). */
typedef struct W02Bridge_s {
    /* 0x00 */ s16 models[3]; /* [0] lit, [1] hook helper, [2] broken */
    /* 0x06 */ s16 effId;     /* effect with hook fn_1_14B60 */
    /* 0x08 */ Mtx mtx;       /* object matrix on the board model */
    /* 0x38 */ s16 masuId[2];
} W02BRIDGE; /* size 0x3C */

/* Flag bits of a coin or rock entry, MSB first: live (0x80), model shown (0x40), flying in (0x20). */
typedef struct W02Flags_s {
    u8 live : 1;
    u8 shown : 1;
    u8 flying : 1;
    u8 pad : 5;
} W02FLAGS;

/* Coin entry of the coin event fn_1_59AC (bss_480, 20 entries). */
typedef struct W02Coin_s {
    /* 0x00 */ union {
        u8 activeF;
        W02FLAGS flags;
    };
    /* 0x01 */ u8 unk01[3];
    /* 0x04 */ W02GRID grid;
    /* 0x0C */ s16 coinId; /* MBCoinObjCreate2 object id */
    /* 0x0E */ u8 unk0E[2];
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ f32 angle; /* random 0..360 */
    /* 0x20 */ f32 unk20;
} W02COIN; /* size 0x24 */

/* Rock model entry of the coin event (bss_340, 10 entries). */
typedef struct W02Rock_s {
    /* 0x00 */ union {
        u8 activeF;
        W02FLAGS flags;
    };
    /* 0x01 */ u8 unk01[3];
    /* 0x04 */ W02GRID grid;
    /* 0x0C */ s16 modelId;
    /* 0x0E */ u8 unk0E[2];
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ f32 angle;
} W02ROCK; /* size 0x20 */

/* Waterfall effect work (bss_C8): two scrolling water models and the splash effect. */
typedef struct W02Water_s {
    /* 0x00 */ s16 modelA; /* material hook fn_1_129F4 */
    /* 0x02 */ s16 modelB; /* material hook fn_1_12BA8 */
    /* 0x04 */ f32 scrollA;
    /* 0x08 */ f32 scrollB;
    /* 0x0C */ u8 unk0C[2];
    /* 0x0E */ s16 effId; /* splash effect, hook fn_1_12E04 */
} W02WATER;               /* size 0x10 */

/* Hooked rock point (bss_23C, 2 entries). */
typedef struct W02RockPt_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ s16 masuId;
    /* 0x12 */ u8 unk12[2];
} W02ROCKPT; /* size 0x14 */

/* Hooked board model entry (bss_D8, 3 entries). */
typedef struct W02Gear_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ Mtx mtx;
} W02GEAR; /* size 0x34 */

/* Fire-rock work (bss_20C). */
typedef struct W02Fire_s {
    /* 0x00 */ s16 models[2];
    /* 0x04 */ s16 effId[4]; /* effects with hooks fn_1_CA44, fn_1_D140, fn_1_D51C, fn_1_D7B0 */
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 spawnCnt;  /* particles still to spawn (fn_1_D140) */
    /* 0x14 */ HuVecF wind;   /* drift direction of the particles */
    /* 0x20 */ s32 pointCnt;  /* number of spawn points in bss_1F4 */
    /* 0x24 */ s16 rockModel; /* model whose vertices are the spawn points */
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ f32 unk28;
    /* 0x2C */ s16 models2[2];
} W02FIRE; /* size 0x30 */

/* Space event players (bss_1B4, 2 entries), built by W02FireEvent. */
typedef struct W02FirePl_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 timer;      /* presses so far, summed over players for the limit */
    /* 0x08 */ f32 progress;   /* 1.0 idle, raised to 3.0 by presses, decays back */
    /* 0x0C */ s32 phase;      /* frames to wait before progress decays */
    /* 0x10 */ s32 motReq;     /* motion wanted: motIds[1] while pressing */
    /* 0x14 */ s32 motCur;     /* motion last requested from the model */
    /* 0x18 */ s16 motIds[2];
    /* 0x1C */ char *hookName; /* hook of the player model that the fire model attaches to */
} W02FIREPL; /* size 0x20 */

/* Fireball work (bss_1A0): follow models and the effects fn_1_F098, fn_1_F398 and fn_1_FAD8. */
typedef struct W02FBall_s {
    /* 0x00 */ s16 models[2];
    /* 0x04 */ s16 effSpark[2]; /* hook fn_1_F098 */
    /* 0x08 */ s16 effFlame[2]; /* hook fn_1_F398 */
    /* 0x0C */ s16 effSmoke[2]; /* hook fn_1_FAD8 */
    /* 0x10 */ s32 pointCnt;    /* vertices of the second model, copied to bss_194 */
} W02FBALL;                     /* size 0x14 */

/* Particle effect slot (bss_870): a model whose \"m401\" object vertices emit the particles. */
typedef struct W02Party_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ s16 effId;
    /* 0x04 */ HSF_OBJECT *obj;
} W02PARTY; /* size 0x8 */

/* Hit entry of the coin event fn_1_59AC (bss_750, 2 entries). */
typedef struct W02Hit_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ HuVecF pos2; /* copy of pos when a rock hits this entry (fn_1_7F94) */
    /* 0x1C */ u8 unk1C[0xC];
    /* 0x28 */ s32 activeF; /* state of fn_1_7188: 1 live, 3 after a rock hit (fn_1_7F94) */
    /* 0x2C */ s32 motA;    /* player motion for state 4 */
    /* 0x30 */ s32 motB;    /* player motion when a state ends (states 2 and 5) */
    /* 0x34 */ s32 motC;    /* player motion when state 0 fires */
    /* 0x38 */ s32 dir;     /* side of bss_318 the hit moves from; 1 when the rock was on the +x side (fn_1_7F94) */
    /* 0x3C */ f32 rotY;    /* target player rotation (fn_1_7188) */
    /* 0x40 */ s16 waitT;
    /* 0x42 */ s16 waitMax;
    /* 0x44 */ s32 hitCount; /* coins collected by this hit entry (fn_1_7E18) */
} W02HIT; /* size 0x48 */

/* Motion process work (bss_854): a looping/ramping model motion driven by child processes. */
typedef struct W02MotWork_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ s32 motNo;
    /* 0x08 */ f32 curSpeed; /* ramped by fn_1_1B24 */
    /* 0x0C */ f32 speed;    /* target speed */
    /* 0x10 */ s32 state;
    /* 0x14 */ HUPROCESS *proc; /* process created by fn_1_1B24 (its work pointer is at proc+0x12C) */
} W02MOTWORK;                   /* size 0x18 */

/* Entry of the Koopa time event table (lbl_1_data_480), terminated by a null entry. */
typedef struct W02KoopaTime_s {
    /* 0x00 */ void (*func)(void);
    /* 0x04 */ s32 arg;
} W02KOOPATIME; /* size 0x8 */

/* State of the effect created by fn_1_FF18 (bss_178). */
typedef struct W02FF18_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ s16 effId;
    /* 0x04 */ HuVecF pos; /* position of the "h_rate0" object on the model */
} W02FF18;                 /* size 0x10 */

/* Work of effect group A (bss_7F8), shared with the hooks fn_1_4054 fn_1_4D04 fn_1_5350. */
typedef struct W02EffA_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ s16 model2;
    /* 0x04 */ s16 models[4];
    /* 0x0C */ s16 layerModels[2];
    /* 0x10 */ s16 effC;    /* hook fn_1_5350 */
    /* 0x12 */ s16 effA;    /* hook fn_1_4054 */
    /* 0x14 */ s16 effB[2]; /* hook fn_1_4D04 */
    /* 0x18 */ HuVecF pos;
    /* 0x24 */ HuVecF pos2; /* other end of the spawn segment (fn_1_4054) */
    /* 0x30 */ Quaternion quat;
    /* 0x40 */ Quaternion quat2; /* other end of the slerp (fn_1_4054) */
    /* 0x50 */ HuVecF dir; /* direction the hook swings from (fn_1_3980), normalized there */
} W02EFFA; /* size 0x5C */

/* Player walking onto the bridge in fn_1_14370 (stack array, stride 0x34). */
typedef struct W02Walker_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ HuVecF pos; /* player position when the walk starts */
    /* 0x10 */ HuVecF dir; /* masu position minus player position */
    /* 0x1C */ f32 angle; /* facing angle of the walk */
    /* 0x20 */ s16 linkNo; /* masu the player walks to */
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ HuVecF masuPos;
    /* 0x30 */ s16 motId[2];
} W02WALKER; /* size 0x34 */

/* Tip of one bridge masu raised in fn_1_147E8 (stack array, stride 0x30). */
typedef struct W02Span_s {
    /* 0x00 */ HuVecF pos;
    /* 0x0C */ HuVecF vel;
    /* 0x18 */ HuVecF rot;
    /* 0x24 */ HuVecF spin;
} W02SPAN; /* size 0x30 */

extern void MBPlayerPosFixSnapSet(int playerNo, s32 snapF);
extern s32 MBPlayerMotionKill(s32 playerNo, s32 motId);
extern void MBPlayerPosGet(s32 playerNo, Vec *pos);
extern void MBPlayerPosSetV(s32 playerNo, Vec *pos);
extern void MBPlayerRotYSet(s32 playerNo, float rotY);
extern void MBPlayerMotionSet(s32 playerNo, s32 motNo, u32 attr);
extern void MBPlayerMotionShiftSet(s32 playerNo, s32 motNo, float start, float end, u32 attr);
extern void MBPlayerMotionTimeSet(s32 playerNo, float time);
extern void MBPlayerMotionSpeedSet(s32 playerNo, float speed);
extern void MBPlayerMotionStartEndSet(s32 playerNo, float start, float end);
extern float MBPlayerMotionTimeGet(s32 playerNo);
extern char *CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
extern float MBPlayerMotionMaxTimeGet(s32 playerNo);
extern void MBPlayerCommonMotionCreate(s32 playerNo, s32 motNo);
extern void MBScrollInit(int dataNum);
extern BOOL MBPlayerMoveFlagCheck(int playerNo);
extern void MBPlayerCmdProcCreate(int playerNo);
extern void MBPlayerCmdCallPush(int playerNo, void *func, s32 arg1, s32 arg2);
extern void MBPlayerPosFixCorner(s32 masuId, s16 *playerNo, Vec *out);
extern void MBPlayerCmdProcStart(int playerNo);
extern void MBPlayerCmdProcWait(int playerNo);
extern void MBPlayerCmdEnd(int playerNo);
extern void MBPlayerCmdMoveToPush(int playerNo, int type, int time, float x, float y, float z);
extern void MBPlayerCmdAngleSetPush(int playerNo, float angle);
extern BOOL MBPlayerPlayerCheck(int playerNo);
extern void MBPlayerTeamWalkStart(int playerNo, int masuId);
extern BOOL MBPlayerStopWait(int playerNo);
extern int MBCapsuleColCreate(int dataNum);
extern void MBShopModelHookInit(int dataNum, void (*hook)(int modelId));
extern void MBShopBackObjCreate(int dataNum, int arg1, int arg2, int arg3);
extern void MBKoopaTimeCameraSet(const HuVecF *pos, const HuVecF *rot, float zoom);
extern void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBScrollBeginHookSet(s16 (*hook)(int playerNo));
extern void MBScrollCapsuleHookSet(void (*hook)(BOOL enable));
extern void MBCapsuleSelectComGetHookSet(int (*hook)(int playerNo));
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);

/* Function prototypes, address order. */
void ObjectSetup(void);
void W02Create(void);
void W02Kill(void);
void fn_1_6BC(void);
void fn_1_744(void);
void fn_1_748(BOOL dispF, int arg);
void fn_1_794(s16 model, Vec *pos);
void fn_1_8D4(s16 model, Vec *pos);
void W02OpeningHelp(void);
void W02OpeningStar(void);
void W02MainObjFunc(OMOBJ *obj);
int W02WalkPreHook(int playerNo, s16 id);
int W02WalkPostHook(int playerNo, s16 id);
int W02HatenaHook(int playerNo, s16 id);
int W02PathCheckHook(
    s16 id,
    u32 attr,
    s16 *linkTbl,
    BOOL endF
);
s16 W02ScrollBeginHook(int playerNo);
void W02PreTurnHook(void);
void W02EarlyTurnHook(int playerNo);
void W02LateTurnHook(void);
int fn_1_1168(void);
void W02LightSet(void);
void W02LightReset(void);
void W02ShopModelHook(int modelId);
void W02ScrollCapsuleHook(BOOL enable);
int W02CapsuleSelectComHook(int playerNo);
void fn_1_13E4(void);
void fn_1_1448(void);
s16 fn_1_1498(int modelId);
void fn_1_1614(s16 modelId);
void fn_1_169C(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_19D4(s16 modelId, int dispF);
void fn_1_1A60(void);
void fn_1_1B10(void);
s16 fn_1_1B14(void);
void fn_1_1B24(f32 rate);
void fn_1_1C28(int motNo, float speed);
void fn_1_1CA0(void);
int fn_1_1E2C(void);
void fn_1_1E3C(int motNo);
void fn_1_1F8C(void);
void fn_1_2058(void);
void fn_1_238C(void);
void fn_1_2450(int playerNo, s16 masuId);
int fn_1_284C(int playerNo);
void fn_1_2D80(int playerNo, int id);
void fn_1_3980(int playerNo, s32 arg, int idx);
void fn_1_3E38(MBEFFECTDATA *data, W02EFFA *fx);
void fn_1_4054(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
s32 fn_1_4940(HuVecF **out);
void fn_1_4D04(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_5350(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_56A0(void);
void fn_1_59A8(void);
void fn_1_59AC(int playerNo, s16 id);
void fn_1_6AB0(int playerNo);
void fn_1_7188(int idx);
int fn_1_77F0(W02BURSTARG *arg);
int fn_1_7C7C(void);
void fn_1_7CDC(W02HIT *hit, int side);
void fn_1_7DC0(int idx);
void fn_1_7E18(void);
void fn_1_7F94(void);
void fn_1_817C(int num);
void fn_1_8420(float lateral, float progress, HuVecF *out);
void fn_1_8634(void);
void fn_1_900C(void);
void fn_1_908C(void);
void fn_1_90DC(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_9428(Vec *pos, f32 speed);
void fn_1_9500(Vec *pos);
void fn_1_95D4(void);
void fn_1_970C(void);
void W02RockEvent(int playerNo, s16 id);
void fn_1_A554(void);
void fn_1_A900(void);
void W02FireEvent(int playerNo, s16 id);
void W02JumpEvent(int playerNo, s16 id, int arg2);
void fn_1_C454(void);
void fn_1_C6AC(void);
void fn_1_CA44(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_D140(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_D51C(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_D7B0(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_DC50(void);
void fn_1_DCF0(void);
void fn_1_E104(void);
void fn_1_E1C8(int playerNo, s16 id);
void fn_1_E7F0(int playerNo, int idx);
void fn_1_EB6C(int playerNo, s32 arg);
void fn_1_F098(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_F398(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
s16 fn_1_F9B8(s16 modelId);
void fn_1_FA70(int slot);
void fn_1_FAD8(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_FF18(void);
void fn_1_10050(void);
void fn_1_100D4(int playerNo, s16 id);
void fn_1_10B64(int playerNo, s16 id);
void fn_1_115B8(int playerNo);
void fn_1_11E8C(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_123F8(void);
void fn_1_124C4(void);
void fn_1_124C8(int playerNo, s16 masuId);
void fn_1_126B8(int playerNo, int gearNo, int frames);
void fn_1_127B4(void);
void fn_1_12970(void);
void fn_1_129F4(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_12BA8(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_12E04(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_132D8(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_1359C(void);
void fn_1_135F4(void);
void fn_1_135F8(int playerNo, s16 masuId);
void fn_1_13798(int playerNo, int landMot, int frames);
void fn_1_13A3C(int playerNo, int arg1, int arg2);
void fn_1_13C40(int playerNo, Vec *end, int frames);
void fn_1_13EA0(void);
void fn_1_14034(void);
void fn_1_14084(int idx, HuVecF *out);
void fn_1_140C0(void);
void fn_1_14234(int bridgeNo);
void fn_1_14370(void);
void fn_1_147E8(void);
void fn_1_14B60(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_152BC(void);
s16 fn_1_15548(void);
void fn_1_15590(s16 masuId);
void fn_1_156C4(void);
void fn_1_15F10(void);
void fn_1_16708(void);
f32 fn_1_16AE0(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b
);
f32 fn_1_16C80(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 a,
    f32 b,
    s32 steps
);
f32 fn_1_16E04(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b
);
f32 fn_1_1700C(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 a,
    f32 b,
    s32 limit
);
f32 fn_1_171F8(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b,
    s32 maxIter
);
f32 fn_1_17518(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b,
    s32 maxIter
);
f32 fn_1_177CC(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 a,
    f32 b,
    s32 maxStep
);
f32 fn_1_17A54(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 lo,
    f32 x0,
    f32 x1,
    f32 target,
    s32 maxStep
);
f32 fn_1_17E98(HuVecF *start, HuVecF *control, HuVecF *end, f32 t);
f32 fn_1_17F3C(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t);
f32 fn_1_17FF8(HuVecF *pts, s32 n, f32 t);
f32 fn_1_18148(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t);
f32 fn_1_18204(f32 p1, f32 p2, f32 p3, f32 p4, f32 t);
f32 fn_1_1828C(f32 p1, f32 p2, f32 p3, f32 p4, f32 u);
void fn_1_18364(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t);
void fn_1_18624(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t);
void fn_1_189D4(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_18C80(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_18F04(HuVecF *pts, s32 n, HuVecF *out, f32 t);
f32 fn_1_19074(s32 i, s32 k, f32 x);
void fn_1_195E8(HuVecF *pts, s32 n, HuVecF *out, f32 t);
void fn_1_198A4(HuVecF *pts, s32 n, HuVecF *dst, f32 t);
void fn_1_19994(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3);
void fn_1_19B70(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1);
void fn_1_19CC0(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t);
void fn_1_19D68(Quaternion *dst, HuVecF *a, HuVecF *b);
void fn_1_19E28(Mtx *dst, HuVecF *a, HuVecF *b);
s32 fn_1_19EF4(HuVecF *dst, f32 scale);
s32 fn_1_1A044(HuVecF *dst, f32 scale);
s32 fn_1_1A194(
    const HuVecF *src,
    s32 triangleCount,
    float inset,
    HuVecF *dst
);
s32 fn_1_1A528(HuVecF *src, s32 count, HuVecF *dst);
void fn_1_1A714(void);
u32 fn_1_1A740(void);
void fn_1_1A770(HuVecF *a, HuVecF *b, HuVecF *dst, float t);
void fn_1_1A7D4(s32 playerNo, HuVecF *target, f32 angle, f32 height, s32 frames);
void fn_1_1AA74(s16 modelId, f32 target, s32 frames);
f32 fn_1_1AB60(void);
f32 fn_1_1AE68(s32 index);

/* .bss, declared in reverse order. */
u32 lbl_1_bss_8B8;
u32 lbl_1_bss_8B4;         /* tick timer start (fn_1_1A714) */
void *lbl_1_bss_8B0;       /* GwSystem board work pointer (save data) */
/* Board models made by W02Create: the map and the models hooked onto it. */
typedef struct W02BoardModels_s {
    /* 0x00 */ s16 map;
    /* 0x02 */ s16 sub[16];
} W02BOARDMDL;

W02BOARDMDL lbl_1_bss_88E; /* board model ids (W02Create) */
s16 lbl_1_bss_88C;         /* shop back model id (W02Create) */
s16 lbl_1_bss_888[2];      /* model pair of fn_1_6BC */
s32 lbl_1_bss_880[2];      /* player motions created by fn_1_1168 */
W02PARTY lbl_1_bss_870[2]; /* particle effect per slot (fn_1_1498) */
ANIMDATA *lbl_1_bss_86C;   /* particle sprite anim (fn_1_13E4), killed by fn_1_1448 */
W02MOTWORK lbl_1_bss_854;  /* motion process work (fn_1_1B24, fn_1_1C28, fn_1_1CA0, fn_1_1F8C) */
W02EFFA lbl_1_bss_7F8;
ANIMDATA *lbl_1_bss_7E8[4];  /* anims of effect group A, killed by fn_1_238C */
s32 lbl_1_bss_7E4;           /* vertex count of bss_7E0 */
HuVecF *lbl_1_bss_7E0;       /* path vertices of effect group A (fn_1_4940), freed by fn_1_238C */
W02HIT lbl_1_bss_750[2];     /* hit entries of event fn_1_59AC, stride 0x48 */
W02COIN lbl_1_bss_480[0x14]; /* coin entries of event fn_1_59AC, stride 0x24 */
W02ROCK lbl_1_bss_340[10];
s32 lbl_1_bss_33C; /* number of active bss_750 entries */
s32 lbl_1_bss_338;
f32 lbl_1_bss_334;
s32 lbl_1_bss_330;
HuVecF lbl_1_bss_318[2];
HuVecF lbl_1_bss_30C;
f32 lbl_1_bss_2BC[0x14];
f32 lbl_1_bss_26C[0x14];
s16 lbl_1_bss_268;       /* effect created by fn_1_900C */
ANIMDATA *lbl_1_bss_264; /* anim of fn_1_900C, killed by fn_1_908C */
W02ROCKPT lbl_1_bss_23C[2];
W02FIRE lbl_1_bss_20C;
ANIMDATA *lbl_1_bss_1F8[5]; /* fire-rock effect anims */
HuVecF *lbl_1_bss_1F4;      /* fire-rock work (fn_1_A554), freed by fn_1_A900 */
W02FIREPL lbl_1_bss_1B4[2]; /* space event players (W02FireEvent) */
W02FBALL lbl_1_bss_1A0;
ANIMDATA *lbl_1_bss_198[2]; /* anims of the fireball effects (fn_1_DCF0) */
void *lbl_1_bss_194;        /* fireball work (fn_1_DCF0), freed by fn_1_E104 */
HuVecF lbl_1_bss_188;       /* direction derived from the rot of fn_1_DCF0 */
W02FF18 lbl_1_bss_178;
ANIMDATA *lbl_1_bss_174[1]; /* anim of fn_1_FF18, killed by fn_1_10050 */
W02GEAR lbl_1_bss_D8[3];
W02WATER lbl_1_bss_C8;
ANIMDATA *lbl_1_bss_BC[3]; /* anims of fn_1_127B4, killed by fn_1_12970 */
s16 lbl_1_bss_B8;          /* model id created by fn_1_1359C */
W02BRIDGE lbl_1_bss_4[3];  /* bridge entries, stride 0x3C (fn_1_13EA0, fn_1_14084) */
ANIMDATA *lbl_1_bss_0;     /* bridge effect anim (fn_1_13EA0), killed by fn_1_14034 */

f32 lbl_1_data_0[] = {-518.597f, 2532.899f, -15.79f, -518.597f, 2533.052f, 146.1f, -518.597f, 2527.496f, 307.87f, -518.597f, 2498.929f, 466.78f, -518.597f, 2411.333f, 600.74f, -518.597f, 2275.11f, 686.7f, -518.597f, 2119.222f, 728.6f, -518.597f, 1958.019f, 743.03f, -518.597f, 1796.259f, 749.69f, -518.597f, 1634.405f, 753.56f, -518.597f, 1472.519f, 755.72f, -518.597f, 1310.621f, 756.78f, -518.597f, 1148.721f, 757.21f, -518.597f, 986.819f, 757.28f, -518.597f, 824.918f, 757.13f, -518.597f, 663.017f, 756.82f, -518.597f, 501.116f, 756.41f, -518.597f, 339.216f, 755.93f, -518.597f, 177.315f, 755.41f, -518.597f, 15.415f, 754.88f};
u32 lbl_1_data_F0[] = {0x442E7AE1, 0x44E42000, 0x4532C1EC, 0x43D526E9, 0x453FD039, 0x452F3F0A, 0xC41657DF, 0x456F3E3D, 0x4526DE66, 0xC4E12429, 0x458112A2, 0x45399800, 0xC521FC7F, 0x455FF160, 0x456A3E14, 0xC4FEC22D, 0x452F5E00, 0x45530029, 0xC4950E5E, 0x452E2421, 0x4515BBD7, 0xC3D06375, 0x454B0F58, 0x44B9A23D, 0x4385FAA0, 0x458210B4, 0x4459A1EC, 0x4499F579, 0x45995856, 0x43EC7AE1, 0x4514B2E5, 0x458EFF35, 0x43FC6CCD, 0x4534D189, 0x45688968, 0x449F0148, 0x44FA2225, 0x4575D344, 0x44DF9666, 0x4488F88B, 0x45928BD3, 0x449E47AE, 0x43F1CF5C, 0x45A85CE1, 0x43BABEB8, 0x43C7028F, 0x45B2FC52, 0xC455A666, 0x443F0106, 0x45AD2CA2, 0xC501D70A, 0x44A03971, 0x459F9CB2, 0xC547270A};
u32 lbl_1_data_1C8[] = {0x442E7AE1, 0x44E42000, 0x4532C1EC, 0x43F803D7, 0x4538E8D9, 0x453025C3, 0xC3BA29FC, 0x456776F2, 0x4527799A, 0xC4B5B873, 0x457F41D7, 0x452F8666, 0xC514F90E, 0x45759BFC, 0x4556EB0A, 0xC520E923, 0x4542BF4C, 0x458272CD, 0xC4C33B12, 0x452ED933, 0x4583991F, 0xC45B9666, 0x4556C62D, 0x455DCCA4, 0xC1FC9375, 0x457E630A, 0x4542D2E1, 0x4488D419, 0x4579D950, 0x453438A4, 0x44D0AA04, 0x4548FD33, 0x4546BE8F, 0x445DD179, 0x4526DB6D, 0x456BB6E1, 0x4387878D, 0x454FDC04, 0x456D10A4, 0x44A865A2, 0x455E581D, 0x4569E000, 0x4505231B, 0x453C7431, 0x458549EC, 0x44976EFA, 0x451C93DF, 0x4587DA52, 0x42C49917, 0x45131BD7, 0x457C030A, 0xC47BF99A, 0x450CD039, 0x45659214};
f32 lbl_1_data_2A0[] = {-433.443f, 6317.808f, -4596.31f, -1099.296f, 6394.078f, -4375.28f, -1585.73f, 6278.921f, -3876.8f, -1877.184f, 6026.518f, -3280.57f, -2037.805f, 5702.008f, -2667.38f, -2132.739f, 5355.472f, -2052.08f, -2184.271f, 4996.984f, -1438.44f, -2207.553f, 4609.588f, -840.83f, -2210.146f, 4202.475f, -255.93f, -2193.712f, 3795.817f, 329.07f, -2156.974f, 3391.684f, 914.88f, -2089.863f, 2986.131f, 1496.95f, -1977.872f, 2577.031f, 2069.42f, -1803.465f, 2173.574f, 2630.02f, -1555.047f, 1810.202f, 3189.64f, -1218.002f, 1549.38f, 3758.53f, -804.349f, 1429.504f, 4324.85f, -355.897f, 1394.638f, 4877.45f};
u32 lbl_1_data_378[] = {0x00000000, 0x00000000, 0x3F1CC471, 0x3F13CD3A, 0x00000000, 0xBE5105EB, 0xBE93CD3A, 0x3F000000, 0xBE5105EB, 0xBE93CD3A, 0xBF000000, 0xBE5105EB};
u32 lbl_1_data_3A8[] = {0x00000000, 0x00000002, 0x00000001, 0x00000000, 0x00000003, 0x00000002, 0x00000000, 0x00000001, 0x00000003, 0x00000001, 0x00000002, 0x00000003};
HuVecF lbl_1_data_3D8[6] = {{0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}; /* octahedron vertices */
s32 lbl_1_data_420[24] = {0, 5, 2, 0, 4, 5, 0, 3, 4, 0, 2, 3, 1, 2, 5, 1, 5, 4, 1, 4, 3, 1, 3, 2};                                                      /* octahedron triangles */
W02KOOPATIME lbl_1_data_480[] = {{fn_1_156C4, 100}, {fn_1_15F10, 100}, {NULL, 0}};
u32 lbl_1_data_498[] = {0x00000000};
char lbl_1_data_49C[] = "h_nokonoko1";
char lbl_1_data_4A8[12] = "h_nokonoko";
u32 lbl_1_data_4B4[] = {0x00F20036, 0x00F20037, 0x00F20038, 0x00F20039, 0x00F2003A, 0xFFFFFFFF};
u32 lbl_1_data_4CC[] = {0xC1A00000, 0x00000000, 0x00000000};
u32 lbl_1_data_4D8[] = {0x00000000, 0x43480000, 0x00000000};
char lbl_1_data_4E4[] = "h_rantan1";
char lbl_1_data_4EE[] = "h_rantan2";
f32 lbl_1_data_4F8[] = {0.75f, 1.0f};
char lbl_1_data_500[8] = "m401";
void *lbl_1_data_508[] = {(void *)lbl_1_data_F0, (void *)lbl_1_data_1C8};
u32 lbl_1_data_510[] = {0x00000012, 0x00000012};
u32 lbl_1_data_518[] = {0x00000000, 0xC2C80000, 0x00000000};
u8 lbl_1_data_524[] = {0xFF, 0xE6, 0x8E, 0xFF}; /* RGBA color */
u8 lbl_1_data_528[] = {0x63, 0x17, 0x0D, 0x80}; /* RGBA color */
s32 lbl_1_data_52C[] = {0x00000010, 0x0000000C, 0x00000006, 0x00000004};
u32 lbl_1_data_53C[] = {0x00000101, 0x02000000, 0x00000000, 0x00000100, 0x00010000, 0x00000002, 0x02000000, 0x00000100, 0x00000000, 0x00000000, 0x01010000, 0x00000100, 0x00020000, 0x00000000, 0x00010100, 0x00000000};
u32 lbl_1_data_57C[] = {0x01000100, 0x00000000, 0x00000001, 0x00000000, 0x01000000, 0x00000200, 0x01000000, 0x00000000, 0x00000001, 0x02000000, 0x00000000, 0x00010100, 0x00000000, 0x00020001, 0x00000000, 0x01000000};
u32 lbl_1_data_5BC[] = {0x00010000, 0x02000001, 0x00000000, 0x01000000, 0x00000200, 0x00000000, 0x00000001, 0x00010000, 0x00000001, 0x00020000, 0x00000000, 0x01000001, 0x00000200, 0x00010000, 0x00000000, 0x01000000};
void *lbl_1_data_5FC[] = {(void *)lbl_1_data_53C, (void *)lbl_1_data_57C, (void *)lbl_1_data_5BC};
u8 lbl_1_data_608[] = {0xFF, 0x00, 0x00, 0xFF}; /* RGBA color */
u8 lbl_1_data_60C[] = {0x00, 0xFF, 0x00, 0x00}; /* RGBA color */
char lbl_1_data_610[] = "h_dora0";
char lbl_1_data_618[] = "h_dora1";
void *lbl_1_data_620[] = {(void *)lbl_1_data_610, (void *)lbl_1_data_618};
char lbl_1_data_628[] = "h_rate1";
char lbl_1_data_630[] = "%d";
char lbl_1_data_633[] = "firerock vtx %d\n";
char lbl_1_data_644[] = "fireball vCnt = %d\n";
char lbl_1_data_658[] = "h_fire";
char lbl_1_data_65F[] = "h_dragon";
char lbl_1_data_668[] = "h_rate0";
u32 lbl_1_data_670[] = {0x44656D65, 0x2025640A, 0x00000000};
u32 lbl_1_data_67C[] = {0xC20C0000, 0x00000000, 0x00000000};
char lbl_1_data_688[] = "h_cloud0";
char lbl_1_data_691[11] = "h_cloud1";
void *lbl_1_data_69C[] = {(void *)lbl_1_data_688, (void *)lbl_1_data_691};
char lbl_1_data_6A4[] = "h_bamboo0";
char lbl_1_data_6AE[] = "h_bamboo1";
char lbl_1_data_6B8[12] = "h_bamboo2";
void *lbl_1_data_6C4[] = {(void *)lbl_1_data_6A4, (void *)lbl_1_data_6AE, (void *)lbl_1_data_6B8};
char lbl_1_data_6D0[] = "h_cha";
u8 lbl_1_data_6D6[] = {0xFF, 0xFF, 0xFF, 0xFF}; /* RGBA color */
u8 lbl_1_data_6DA[] = {0xFF, 0xFF, 0xFF, 0x80}; /* RGBA color */
char lbl_1_data_6DE[] = "h_branch";
char lbl_1_data_6E7[] = "h_bridge0";
char lbl_1_data_6F1[] = "h_bridge1";
char lbl_1_data_6FB[13] = "h_bridge2";
void *lbl_1_data_708[] = {(void *)lbl_1_data_6E7, (void *)lbl_1_data_6F1, (void *)lbl_1_data_6FB};
u32 lbl_1_data_714[] = {0x00B00011, 0x00B00012};
u8 lbl_1_data_71C[] = {0xFF, 0xFF, 0xFF, 0xFF}; /* RGBA color */
u32 lbl_1_data_720[] = {0x00110001, 0x00110002, 0x00110008, 0x00110005, 0x00110010, 0x00110006, 0x00110011, 0x0011000A, 0x0011000B, 0xFFFFFFFF};

void ObjectSetup(void)
{
    MBObjectSetup(1, W02Create, W02Kill);
}

const u32 W02_modelTbl0140[2] = { 0x00F20008, 0x00000000 };
const int W02_hookIdxTbl[2] = { 0x00000000, -1 };
const int W02_motTbl0150[2] = { 0x00F2003F, -1 };
const int W02_motTbl0158[2] = { 0x00F20043, -1 };
const HuVecF W02_mapRot = { -35.0f, 0.0f, 0.0f };
const HuVecF W02_mapPos = { 0.0f, 1420.52f, -1561.46f };
const HuVecF W02_openRot = { -7.7f, 0.0f, 0.0f };
const HuVecF W02_openPos = { 0.0f, 2867.79f, -949.91f };
const HuVecF W02_koopaRot = { -18.0f, 0.0f, 0.0f };
const HuVecF W02_koopaPos = { 0.0f, 1500.0f, 0.0f };

/* Board create hook: loads the masus and the board models, installs every hook, then starts the 14 subsystems. */
void W02Create(void)
{
    W02BOARDMDL *models = &lbl_1_bss_88E;
    s32 boardNo;
    s32 prevLayer;
    s32 k;
    u32 i;

    boardNo = GWBoardNoGet();
    HuAudSndGrpSetSet(0x18);
    lbl_1_bss_8B0 = GwSystem.boardWork;
    if (GWPartyGet() != FALSE) {
        MBMasuInit(0xF20000);
    } else {
        MBMasuInit(0xF20002);
    }
    prevLayer = MBMasuLayerGet();
    MBMasuLayerSet(1);
    if (GWPartyGet() != FALSE) {
        MBMasuDataRead(0xF20001);
    } else {
        MBMasuDataRead(0xF20003);
    }
    MBMasuLayerSet(prevLayer);
    models->map = MBModelCreate(0xF20006, NULL, 0);
    MBModelAttrSet(models->map, 0x40000001);
    k = 0;
    for (i = 0; W02_modelTbl0140[i] != 0; i++) {
        models->sub[k] = MBModelCreate(W02_modelTbl0140[i], NULL, 1);
        MBModelAttrSet(models->sub[k], 0x40000041);
        k++;
    }
    for (i = 0; W02_hookIdxTbl[i] >= 0; i++) {
        if (lbl_1_data_498[i] != 0) {
            MBModelHookSet(lbl_1_bss_88E.map, (char *)lbl_1_data_498[i], models->sub[W02_hookIdxTbl[i]]);
        }
    }
    models->sub[k] = MBModelCreate(0xF20007, NULL, 0);
    MBModelLayerSet(models->sub[k], 1);
    k++;
    models->sub[k] = MBModelCreate(0xF2003E, W02_motTbl0150, 0);
    MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_49C, models->sub[k]);
    MBMotionSet(models->sub[k], 1, 0x40000001);
    MBModelLayerSet(models->sub[k], 3);
    k++;
    models->sub[k] = MBModelCreate(0xF2003E, W02_motTbl0158, 0);
    MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_4A8, models->sub[k]);
    MBMotionSet(models->sub[k], 1, 0x40000001);
    MBModelLayerSet(models->sub[k], 3);
    k++;
    MBScrollInit(0xF20004);
    MBCapsuleColCreate(0xF20005);
    MBLightHookSet((MBHOOK)W02LightSet, (MBHOOK)W02LightReset);
    if (MBSaveNewF) {
        memset(lbl_1_bss_8B0, 0, 1);
    }
    MBPreTurnHookSet((MBHOOK)W02PreTurnHook);
    MBPlayerEarlyTurnHookSet((MBHOOK)W02EarlyTurnHook);
    MBPlayerLateTurnHookSet((MBHOOK)W02LateTurnHook);
    if (GWPartyGet() != FALSE) {
        MBOpeningHelpHookSet(W02OpeningHelp);
    } else {
        MBOpeningHelpHookSet(W02OpeningStar);
    }
    MBOpeningStarHookSet(NULL);
    MBOpeningViewSet((HuVecF *)&W02_openRot, (HuVecF *)&W02_openPos, 16760.0f);
    lbl_1_bss_88C = MBModelCreate(0xF20024, NULL, 1);
    MBModelAttrSet(lbl_1_bss_88C, 0x40000001);
    MBShopModelHookInit(0xF20022, W02ShopModelHook);
    MBShopBackObjCreate(0xF20023, -1, -1, 1);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)W02WalkPostHook);
    MBMasuWalkPreHookSet((MASUEVENTHOOK)W02WalkPreHook);
    MBMasuPathCheckHookSet(W02PathCheckHook);
    MBMasuHatenaHookSet((MASUEVENTHOOK)W02HatenaHook);
    MBKoopaTimeEventHookSet(lbl_1_data_480);
    MBKoopaTimeCameraSet((HuVecF *)&W02_koopaPos, (HuVecF *)&W02_koopaRot, 11000.0f);
    if (GWPartyGet() != FALSE) {
        MBScrollBeginHookSet(W02ScrollBeginHook);
    }
    MBMapViewCameraSet(&W02_mapRot, &W02_mapPos, 27438.0f);
    MBScrollCapsuleHookSet(W02ScrollCapsuleHook);
    MBCapsuleSelectComGetHookSet(W02CapsuleSelectComHook);
    omAddObjEx(MBObjMan, 0x200C, 0, 0, -1, W02MainObjFunc);
    fn_1_1A60();
    fn_1_FF18();
    fn_1_2058();
    fn_1_56A0();
    fn_1_127B4();
    fn_1_95D4();
    fn_1_123F8();
    fn_1_1359C();
    fn_1_13EA0();
    fn_1_A554();
    fn_1_DCF0();
    fn_1_900C();
    fn_1_13E4();
    fn_1_6BC();
    HuDataDirClose(0xF20000);
}

void W02Kill(void)
{
    fn_1_1B10();
    fn_1_10050();
    fn_1_238C();
    fn_1_59A8();
    fn_1_12970();
    fn_1_970C();
    fn_1_744();
    fn_1_1448();
    fn_1_124C4();
    fn_1_135F4();
    fn_1_14034();
    fn_1_A900();
    fn_1_E104();
    fn_1_908C();
}

void fn_1_744(void)
{
}

void fn_1_748(BOOL dispF, int arg)
{
    s16 *models = lbl_1_bss_888;

    MBModelDispSet(models[0], dispF);
    fn_1_19D4(models[1], arg);
}

/* Rock pair rise: the model and its partner (models[1]) come down from 900 * (1 + cos) above pos
 * over 48 frames. */
void fn_1_794(s16 model, Vec *pos)
{
    s16 *models = lbl_1_bss_888;
    Vec tmp;
    f32 t;
    u32 i;

    MBMotionSet(model, 1, 0x40000001);
    MBAudFXPosPlay(0x489, pos);
    for (i = 0; i < 48; i++) {
        t = (f32)(s32)i / 47.0f;
        tmp.x = pos->x;
        tmp.y = pos->y + 900.0f * (1.0f + MBCosDeg(90.0f + 90.0f * t));
        tmp.z = pos->z;
        MBModelPosSetV(model, (HuVecF *)&tmp);
        MBModelPosSetV(models[1], (HuVecF *)&tmp);
        HuPrcVSleep();
    }
}

/* Sibling of fn_1_794: the same cosine curve run backwards (the pair leaves upward). */
void fn_1_8D4(s16 model, Vec *pos)
{
    s16 *models = lbl_1_bss_888;
    Vec tmp;
    f32 t;
    u32 i;

    for (i = 0; i < 48; i++) {
        t = (f32)(s32)i / 47.0f;
        tmp.x = pos->x;
        tmp.y = pos->y + 900.0f * (1.0f + MBCosDeg(90.0f + 90.0f * (1.0f - t)));
        tmp.z = pos->z;
        MBModelPosSetV(model, (HuVecF *)&tmp);
        MBModelPosSetV(models[1], (HuVecF *)&tmp);
        HuPrcVSleep();
    }
}


void W02MainObjFunc(OMOBJ *obj)
{
    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
}

int W02WalkPreHook(int playerNo, s16 id)
{
    u32 flag = MBMasuFlagGet(id);
    return 0;
}

/* Walk hook after a step: the space flags run the branch, Koopa and item events, then close data dir 0xF2. */
int W02WalkPostHook(int playerNo, s16 id)
{
    u32 flag;
    s32 closeF = 0;
    s32 partyF;

    flag = MBMasuFlagGet(id);
    if (flag & 0x2000) {
        fn_1_135F8(playerNo, id);
    }
    if (MBPlayerMoveFlagCheck(playerNo)) {
        return 0;
    }
    if (flag & 0x8000) {
        fn_1_124C8(playerNo, id);
    }
    if (flag & 0x10000) {
        partyF = GwSystem.partyF;
        if (partyF) {
            fn_1_100D4(playerNo, id);
        } else {
            fn_1_10B64(playerNo, id);
        }
        closeF = 1;
    }
    if (closeF) {
        HuDataDirClose(0xF20000);
    }
    return 0;
}

/* Hatena space hook: runs the first event whose space flag is set (returns 0) or none (returns 1), then closes data dir 0xF2. */
int W02HatenaHook(int playerNo, s16 id)
{
    u32 flag;
    s32 ret = 1;

    flag = MBMasuFlagGet(id);
    if (flag & 0x80000000) {
        fn_1_2450(playerNo, id);
        ret = 0;
    }
    if (flag & 0x10000000) {
        fn_1_59AC(playerNo, id);
        ret = 0;
    }
    if (flag & 0x60000) {
        W02RockEvent(playerNo, id);
        ret = 0;
    }
    if (flag & 0x4000000) {
        W02FireEvent(playerNo, id);
        ret = 0;
    }
    if (flag & 0x2000000) {
        fn_1_E1C8(playerNo, id);
        ret = 0;
    }
    HuDataDirClose(0xF20000);
    return ret;
}

/* Path check hook: collects the linked space that carries the 0xE00000 flags when the path is checked at its end. */
int W02PathCheckHook(s16 id, u32 attr, s16 *linkTbl, BOOL endF)
{
    s32 n = 0;
    s16 link;

    if (endF != 3) {
        return 0;
    }
    link = MBMasuFlagFindLink(id, 0x00E00000);
    if (link >= 0) {
        linkTbl[n++] = link;
    }
    return n;
}


s16 W02ScrollBeginHook(int playerNo)
{
    return MBMasuFlagFindPath(-1, 0x10000);
}

void W02PreTurnHook(void)
{
    fn_1_152BC();
}

void W02EarlyTurnHook(int playerNo)
{
    MBPlayerPreTurnHookSet(playerNo, (MBHOOK)fn_1_1168);
}

void W02LateTurnHook(void)
{
    fn_1_DC50();
}

void W02LightSet(void)
{
    W02BOARDMDL *models = &lbl_1_bss_88E;

    Hu3DModelLightInfoSet(MBModelIDGet(models->map), 1);
    Hu3DFogSet(
        12000.0f,
        60000.0f,
        200,
        200,
        200
    );
}

void W02LightReset(void)
{
}

void W02ShopModelHook(int modelId)
{
    MBModelHookSet(modelId, lbl_1_data_4E4, lbl_1_bss_88C);
    MBModelHookSet(modelId, lbl_1_data_4EE, lbl_1_bss_88C);
}

void W02ScrollCapsuleHook(BOOL enable)
{
    if (enable) {
        Hu3DFogClear();
        MBCameraNearFarSet(100.0f, 38000.0f);
    } else {
        Hu3DFogSet(
            12000.0f,
            60000.0f,
            200,
            200,
            200
        );
    }
}

void fn_1_13E4(void)
{
    memset(lbl_1_bss_870, 0, sizeof(lbl_1_bss_870));
    lbl_1_bss_86C = HuSprAnimRead(HuDataSelHeapReadNum(0xF20029, 0x10000000, 2));
    HuSprAnimLock(lbl_1_bss_86C);
}

void fn_1_1448(void)
{
    if (lbl_1_bss_86C) {
        HuSprAnimKill(lbl_1_bss_86C);
        lbl_1_bss_86C = NULL;
    }
}

void fn_1_1B10(void)
{
}

s16 fn_1_1B14(void)
{
    return lbl_1_bss_854.modelId;
}

void fn_1_1B24(f32 rate)
{
    W02MOTWORK *work = &lbl_1_bss_854;
    s32 frames;
    HUPROCESS *cur = HuPrcCurrentGet();

    work->proc = HuPrcChildCreate(fn_1_1F8C, cur->prio, 0x6000, 0, MBMainProc);
    work->proc->property = work;
    MBModelAttrReset(work->modelId, 0x40000002);
    work->state = 0;
    work->speed = rate;
    work->curSpeed = 0.0f;
    for (frames = 0, work->curSpeed = 0.0f; work->curSpeed < 1.0f; work->curSpeed += rate) {
        MBMotionSpeedSet(work->modelId, work->curSpeed);
        HuPrcVSleep();
        frames++;
    }
}

void fn_1_1C28(int motNo, float speed)
{
    W02MOTWORK *work = &lbl_1_bss_854;
    HUPROCESS *cur = HuPrcCurrentGet();

    work->motNo = motNo;
    work->speed = speed;
    HuPrcChildCreate(
        fn_1_1CA0,
        cur->prio,
        0x4000,
        0,
        MBMainProc
    );
}

int fn_1_1E2C(void)
{
    return lbl_1_bss_854.state;
}

/* Starts the motion: ramps the speed up, then spawns the slowdown process for the given stage. */
void fn_1_1E3C(int motNo)
{
    fn_1_1B24(0.2f);
    fn_1_1C28(motNo, 0.1f);
}

void fn_1_1359C(void)
{
    s16 *model = &lbl_1_bss_B8;

    *model = MBModelCreate(0xF2000A, NULL, 0);
    MBMotionSpeedSet(*model, 0.0f);
}

void fn_1_59A8(void)
{
}

void fn_1_908C(void)
{
    if (lbl_1_bss_264) {
        HuSprAnimKill(lbl_1_bss_264);
        lbl_1_bss_264 = NULL;
    }
}

void fn_1_7DC0(int idx)
{
    W02COIN *coin = &lbl_1_bss_480[idx];
    MBCoinCollectEffCreate(&coin->pos);
    MBCoinMdlDispSet(coin->coinId, 0);
    coin->activeF = 0;
}

void fn_1_970C(void)
{
}

void fn_1_124C4(void)
{
}

void fn_1_135F4(void)
{
}

void fn_1_14034(void)
{
    if (lbl_1_bss_0) {
        HuSprAnimKill(lbl_1_bss_0);
        lbl_1_bss_0 = NULL;
    }
}

void fn_1_14084(int idx, HuVecF *out)
{
    W02BRIDGE *bridge = &lbl_1_bss_4[idx];
    out->x = bridge->mtx[0][3];
    out->y = bridge->mtx[1][3];
    out->z = bridge->mtx[2][3];
}

s16 fn_1_15548(void)
{
    s16 id = MBModelCreate(0x110000, (const int *)lbl_1_data_720, 0);
    HuDataDirClose(0x110000);
    return id;
}

void fn_1_1A714(void)
{
    lbl_1_bss_8B4 = OSGetTick();
}

u32 fn_1_1A740(void)
{
    return OSGetTick() - lbl_1_bss_8B4;
}

/* Board save data in GwSystem.boardWork (pointer lbl_1_bss_8B0). */
typedef struct W02Save_s {
    /* 0x00 */ u8 bridgeBits : 3; /* bit n set when bridge n is open */
    /* 0x00 */ u8 stage : 2;      /* progress stage 0..3, picks the start motion time of the model in fn_1_1A60 */
    /* 0x00 */ u8 unk0_5 : 3;
} W02SAVE;

/* COM capsule choice: scores the space the COM stands on (bit 0 early in the board, bit 1 near a 0x10000 space, bit 2 near the move path). */
int W02CapsuleSelectComHook(int playerNo)
{
    s32 ret;
    s16 masuId;

    masuId = GwPlayer[playerNo].masuId;
    ret = 0;
    if (((W02SAVE *)lbl_1_bss_8B0)->stage < 2) {
        ret |= 1;
    }
    if (MBMasuFlagSearch(masuId, 0x10000) <= 10) {
        ret |= 2;
    }
    if (MBMasuIdSearch(MBMasuMoveFlagFindPath(-1, 0x8000), masuId) <= 15) {
        ret |= 4;
    }
    return ret;
}

const f32 W02_stageTime[5] = { 0.0f, 9.0f, 19.0f, 29.0f, 9999.0f };

void fn_1_1A60(void)
{
    s16 *model = &lbl_1_bss_854.modelId;
    BOOL partyF;

    *model = MBModelCreate(0xF20014, NULL, 0);
    MBModelAttrSet(*model, 0x40000003);
    MBMotionTimeSet(*model, W02_stageTime[((W02SAVE *)lbl_1_bss_8B0)->stage]);
    partyF = GwSystem.partyF;
    if (!partyF) {
        MBModelDispSet(*model, 0);
    }
}

#define W02_RANDF() (3.7252903e-9f * (float)(u32)MBRandMod(0x10000000))

const GXColor W02_color11E8C = {0xFF, 0xFF, 0xFF, 0xC0};

/* Effect hook of fn_1_FF18: particles fly along a bezier path from vel through accel to guideAccel. */
void fn_1_11E8C(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    int i;
    int cnt;
    float t;

    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_UPAUSE;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->pos.x = data->vel.x = 100.0f * (2.0f * W02_RANDF()) - 100.0f;
            data->pos.y = data->vel.y = 100.0f * (2.0f * W02_RANDF()) - 100.0f;
            data->pos.z = data->vel.z = 100.0f * (2.0f * W02_RANDF()) - 100.0f;
            data->accel.x = data->vel.x;
            data->accel.y = 0.0f;
            data->accel.z = 500.0f;
            data->guideAccel.x = 100.0f * (10.0f * W02_RANDF()) - 500.0f;
            data->guideAccel.y = -50.0f;
            data->guideAccel.z = 700.0f + (100.0f * W02_RANDF() - 50.0f);
            data->scale = 100.0f + 50.0f * W02_RANDF();
            data->dispF = 0;
            data->pauseF = 1;
            data->alpha = 4;
            data->color = W02_color11E8C;
            data->time = -i / 3;
            data->activeF = 0;
        }
        eff->mode = 1;
    }
    cnt = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF < 0) {
            continue;
        }
        cnt++;
        if (data->activeF == 0) {
            if (data->time < 0) {
                data->time++;
                continue;
            }
            if (data->time == 0) {
                data->dispF = 1;
                data->time = 0;
                data->activeF = MBRandMod(30) + 0x30;
            }
        }
        t = (float)data->time++ / (float)(data->activeF - 1);
        MBBezierCalcV(
            &data->vel,
            &data->accel,
            &data->guideAccel,
            &data->pos,
            t
        );
        if (t > 0.8f) {
            data->color.a = (float)W02_color11E8C.a * (1.0f - t) / 0.2f;
        }
        if (data->time >= data->activeF) {
            data->activeF = -1;
        }
    }
    if (cnt == 0) {
        eff->mode = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

const s32 W02_animTblFF18[1] = {0x0008006F};

void fn_1_FF18(void)
{
    W02FF18 *work = &lbl_1_bss_178;
    s16 motModel;
    int i;

    for (i = 0; i < 1; i++) {
        lbl_1_bss_174[i] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(W02_animTblFF18[i]), 0x10000000, 2));
        HuSprAnimLock(lbl_1_bss_174[i]);
    }
    work->modelId = MBModelCreate(0xF20025, NULL, 0);
    MBModelAttrSet(work->modelId, 0x40000002);
    work->effId = MBEffectColorCreate(
        lbl_1_bss_174[0],
        200,
        fn_1_11E8C,
        5,
        0
    );
    MBEffectDispSet2(work->effId, 0);
    motModel = lbl_1_bss_854.modelId;
    MBModelHookSet(work->modelId, lbl_1_data_668, motModel);
    Hu3DModelObjPosGet(MBModelIDGet(work->modelId), lbl_1_data_668, &work->pos);
}

/* Speed along a quadratic Bezier at t: length of its derivative. */
f32 fn_1_17E98(HuVecF *start, HuVecF *control, HuVecF *end, f32 t)
{
    HuVecF slope;

    slope.x = MBBezierCalcSlope(start->x, control->x, end->x, t);
    slope.y = MBBezierCalcSlope(start->y, control->y, end->y, t);
    slope.z = MBBezierCalcSlope(start->z, control->z, end->z, t);
    return PSVECMag(&slope);
}

void fn_1_10050(void)
{
    int i;

    for (i = 0; i < 1; i++) {
        if (lbl_1_bss_174[i]) {
            HuSprAnimKill(lbl_1_bss_174[i]);
            lbl_1_bss_174[i] = NULL;
        }
    }
}

/* Path builder: splits each source triangle into four, insetting the edge midpoints (MP6 w01Dll fn_1_CCEC). */
s32 fn_1_1A194(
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

/* Expands a scaled octahedron into its eight triangles. */
static s32 W02OctahedronBuild(HuVecF *dst, float scale)
{
    s32 i;

    for (i = 0; i < 8; i++, dst += 3) {
        dst[0] = lbl_1_data_3D8[lbl_1_data_420[(3 * i) + 0]];
        dst[1] = lbl_1_data_3D8[lbl_1_data_420[(3 * i) + 1]];
        dst[2] = lbl_1_data_3D8[lbl_1_data_420[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 8;
}

/* Compacts coincident vertices, keeping the first within the tolerance. */
static inline void W02Free(void *ptr)
{
    HuMemDirectFree(ptr);
}

static s32 W02VertexDedup(HuVecF *src, s32 count, HuVecF *dst)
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
    W02Free(duplicate);
    return result;
}

const HuVecF W02_offset4054 = { 0.0f, -100.0f, 0.0f };

/* Effect A hook: sparks spawn on the segment pos2..pos, fly out in a ring around the spawn point and fade. */
void fn_1_4054(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    W02EFFA *work;
    MBEFFECTDATA *data;
    Quaternion q;
    Mtx rotMtx;
    HuVecF ring;
    HuVecF spawn;
    f32 speed;
    f32 weight;
    f32 t;
    f32 radius;
    f32 angle;
    s32 cnt;
    s32 i;

    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_ROT3D;
        eff->blendMode = MB_EFFECT_BLEND_ADDCOL;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->scale = 0.0f;
            data->time = (s16)(12.0f * -W02_RANDF());
            data->activeF = (s16)(6.0f + 6.0f * W02_RANDF());
        }
        eff->mode = 1;
        eff->time = 0;
    }
    cnt = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF < 0) {
            continue;
        }
        if (data->time < 0) {
            if (++data->time < 0) {
                continue;
            }
            data->scale = 30.0f + 10.0f * W02_RANDF();
            data->time = data->activeF + 1;
        }
        if (data->time > data->activeF) {
            if (eff->time != 0) {
                data->activeF = -1;
                continue;
            }
            work = eff->hookData;
            t = W02_RANDF();
            spawn.x = work->pos2.x + t * (work->pos.x - work->pos2.x);
            spawn.y = work->pos2.y + t * (work->pos.y - work->pos2.y);
            spawn.z = work->pos2.z + t * (work->pos.z - work->pos2.z);
            C_QUATSlerp(&work->quat2, &work->quat, &q, t);
            PSMTXQuat(rotMtx, &q);
            angle = 360.0f * W02_RANDF();
            radius = 100.0f * (7.0f * W02_RANDF());
            ring.x = radius * MBCosDeg(angle);
            ring.y = -1000.0f;
            ring.z = radius * MBSinDeg(angle);
            PSMTXMultVec(rotMtx, &ring, &data->vel);
            rotMtx[0][3] = spawn.x;
            rotMtx[1][3] = spawn.y;
            rotMtx[2][3] = spawn.z;
            PSMTXMultVec(rotMtx, &W02_offset4054, &data->pos);
            data->time = 0;
        }
        weight = (f32)data->time++ / (f32)data->activeF;
        data->vel.y += -16.333334f;
        data->pos.x += (1.0f / 60.0f) * data->vel.x;
        data->pos.y += (1.0f / 60.0f) * data->vel.y;
        data->pos.z += (1.0f / 60.0f) * data->vel.z;
        speed = data->vel.z * data->vel.z + data->vel.x * data->vel.x;
        data->rot.x = 180.0 * (atan2(data->vel.y, sqrtf(speed)) / 3.141592653589793) - 90.0;
        data->rot.y = 180.0 * (atan2(-data->vel.x, -data->vel.z) / 3.141592653589793);
        data->rot.z = 0.0f;
        data->color.r = (u8)(lbl_1_data_524[0] + (lbl_1_data_528[0] - lbl_1_data_524[0]) * weight);
        data->color.g = (u8)(lbl_1_data_524[1] + (lbl_1_data_528[1] - lbl_1_data_524[1]) * weight);
        data->color.b = (u8)(lbl_1_data_524[2] + (lbl_1_data_528[2] - lbl_1_data_524[2]) * weight);
        data->color.a = (u8)(lbl_1_data_524[3] + (lbl_1_data_528[3] - lbl_1_data_524[3]) * weight);
        cnt++;
    }
    if (cnt == 0 && eff->time != 0) {
        eff->mode = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

/* Builds the vertex list of a three times subdivided octahedron (effect A path data) into a new buffer. */
static inline void *W02Alloc(int size)
{
    return HuMemDirectMallocNum(HEAP_HEAP, size, 0x10000000);
}

/* Free of the W02CurvePoint work buffer. */
static inline void W02FreeP(void *ptr)
{
    HuMemDirectFree(ptr);
}

/* de Casteljau point of the n control points pts at t. */
static inline void W02CurvePoint(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    HuVecF *work = W02Alloc(n * sizeof(HuVecF));
    int j;
    int k;

    memcpy(work, pts, n * sizeof(HuVecF));
    for (j = 1; j < n; j++) {
        for (k = 0; k < n - j; k++) {
            work[k].x = work[k].x + t * (work[k + 1].x - work[k].x);
            work[k].y = work[k].y + t * (work[k + 1].y - work[k].y);
            work[k].z = work[k].z + t * (work[k + 1].z - work[k].z);
        }
    }
    *out = work[0];
    W02FreeP(work);
}

s32 fn_1_4940(HuVecF **out)
{
    HuVecF *vertices;
    s32 triangleCount;
    s32 vertexCount;
    s32 i;
    u32 size;

    vertices = W02Alloc(0x6000);
    triangleCount = W02OctahedronBuild(vertices, 1.0f);
    for (i = 0; i < 3; i++) {
        triangleCount = fn_1_1A194(
            vertices,
            triangleCount,
            1.0f,
            vertices
        );
    }
    vertexCount = W02VertexDedup(vertices, triangleCount * 3, vertices);
    size = vertexCount * sizeof(HuVecF);
    *out = W02Alloc(size);
    memcpy(*out, vertices, size);
    if (vertices) {
        HuMemDirectFree(vertices);
        vertices = NULL;
    }
    return vertexCount;
}

const GXColor W02_color4D04a = { 0xFF, 0xFF, 0xFF, 0xFF };
const GXColor W02_color4D04b = { 0x20, 0x20, 0x20, 0xFF };
const GXColor W02_color4D04c = { 0xFF, 0x80, 0xC0, 0xFF };
const GXColor W02_color4D04d = { 0xC0, 0x40, 0x80, 0xFF };

/* Effect B hook of effect group A: sparks fly out of the path vertices, arc down and fade as they expire. */
void fn_1_4D04(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    f32 speed;
    f32 fade;
    f32 scale;
    f32 weight;
    s32 cnt;
    s32 i;

    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_ROT3D;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->pos.x = data->pos.y = data->pos.z = 0.0f;
            scale = 1000.0f - 100.0f * (4.0f * eff->time);
            data->vel.x = lbl_1_bss_7E0[i].x * scale;
            data->vel.y = lbl_1_bss_7E0[i].y * scale;
            data->vel.z = lbl_1_bss_7E0[i].z * scale;
            data->scale = data->accel.x = 100.0f;
            data->color = W02_color4D04a;
            data->color2 = W02_color4D04b;
            data->time = 0;
            data->activeF = 60;
        }
        eff->mode = 1;
        eff->tevColor[0] = W02_color4D04c;
        eff->tevColor[1] = W02_color4D04d;
        eff->colorIn[0] = GX_CC_C1;
        eff->colorIn[1] = GX_CC_C0;
        eff->colorIn[2] = GX_CC_TEXC;
        eff->colorIn[3] = GX_CC_ZERO;
        eff->alphaIn[0] = GX_CA_ZERO;
        eff->alphaIn[1] = GX_CA_RASA;
        eff->alphaIn[2] = GX_CA_TEXA;
        eff->alphaIn[3] = GX_CA_ZERO;
    }
    cnt = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->time >= data->activeF) {
            continue;
        }
        weight = (f32)data->time++ / (f32)data->activeF; // MATCH HACK
        data->vel.y += -16.333334f;
        data->pos.x += (1.0f / 60.0f) * data->vel.x;
        data->pos.y += (1.0f / 60.0f) * data->vel.y;
        data->pos.z += (1.0f / 60.0f) * data->vel.z;
        speed = data->vel.z * data->vel.z + data->vel.x * data->vel.x;
        data->rot.x = 180.0 * (atan2(data->vel.y, sqrtf(speed)) / 3.141592653589793) - 90.0;
        data->rot.y = 180.0 * (atan2(-data->vel.x, -data->vel.z) / 3.141592653589793);
        data->rot.z = 0.0f;
        if ((u32)(data->activeF - data->time) < 12) {
            fade = 0.083333336f * (f32)(data->activeF - data->time);
            data->color.a = (u8)(W02_color4D04a.a * fade);
            data->color2.a = (u8)(data->color2.a * fade);
        }
        data->vel.x *= 0.999f;
        data->vel.y *= 0.999f;
        data->vel.z *= 0.999f;
        cnt++;
    }
    if (cnt == 0) {
        eff->mode = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

const GXColor W02_color5350 = { 0xFF, 0xFF, 0xFF, 0x80 };
const HuVecF W02_offset5350 = { 0.0f, -50.0f, 0.0f };

/* Effect A third hook: sparkles that appear around a point offset from the work position. */
void fn_1_5350(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    int i;
    W02EFFA *work = eff->hookData;
    HuVecF base;
    Mtx rot;
    int cnt;

    PSMTXQuat(rot, &work->quat);
    rot[0][3] = work->pos.x;
    rot[1][3] = work->pos.y;
    rot[2][3] = work->pos.z;
    PSMTXMultVec(rot, &W02_offset5350, &base);
    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_UPAUSE;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->scale = 100.0f + 20.0f * W02_RANDF();
            data->dispF = 0;
            data->pauseF = 1;
            data->color = W02_color5350;
            data->time = data->activeF = MBRandMod(30) + 1;
        }
        eff->mode = 1;
        eff->time = 0;
    }
    cnt = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->pauseF != 0) {
            if (eff->time != 0) {
                continue;
            }
            if (--data->time == 0) {
                data->pos.x = base.x + 100.0f * W02_RANDF() - 50.0f;
                data->pos.y = base.y + 100.0f * W02_RANDF() - 50.0f;
                data->pos.z = base.z + 100.0f * W02_RANDF() - 50.0f;
                data->animTime = 0.0f;
                data->animSpeed = 0.5f;
                data->animNo = 0;
                data->dispF = 1;
                data->pauseF = 0;
                data->time = data->activeF;
            }
        }
        cnt++;
    }
    if (cnt == 0 && eff->time != 0) {
        eff->mode = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

const s32 W02_animTbl2058[4] = {0x00F20028, 0x00F2002A, 0x00F2002B, 0x0008006F};
const s32 W02_modelTbl2058[4] = {0x00F2000F, 0x00F2000E, 0x00F2000F, 0x00F2000E};

/* Kill of effect group A: frees the anims and the path vertices. */
void fn_1_238C(void)
{
    int i;
    HuVecF *verts;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_7E8[i]) {
            HuSprAnimKill(lbl_1_bss_7E8[i]);
            lbl_1_bss_7E8[i] = NULL;
        }
    }
    if (lbl_1_bss_7E0) {
        verts = lbl_1_bss_7E0;
        HuMemDirectFree(verts);
        lbl_1_bss_7E0 = NULL;
    }
}

/* Init of effect group A: models, sparkle effects and the octahedron path data. */
#pragma dont_inline on
void fn_1_2058(void)
{
    W02EFFA *work = &lbl_1_bss_7F8;
    int i;
    MBEFFECT *eff;
    MBEFFECT *effA;
    MBEFFECT *effC;
    s16 effIdA;
    s16 effId;
    s16 effIdC;
    void *hookA;
    void *hook;
    MBEFFECT *effTmp;
    void *hookC;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_7E8[i] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(W02_animTbl2058[i]), 0x10000000, 2));
        HuSprAnimLock(lbl_1_bss_7E8[i]);
    }
    work->modelId = MBModelCreate(0xF2000C, NULL, 0);
    MBModelDispSet(work->modelId, 0);
    for (i = 0; i < 4; i++) {
        work->models[i] = MBModelCreate(W02_modelTbl2058[i], NULL, 1);
        MBModelDispSet(work->models[i], 0);
    }
    work->model2 = MBModelCreate(0xF20027, NULL, 0);
    MBModelDispSet(work->model2, 0);
    for (i = 0; i < 2; i++) {
        work->layerModels[i] = MBModelCreate(0xF2000D, NULL, 1);
        MBModelLayerSet(work->layerModels[i], 5);
        MBModelDispSet(work->layerModels[i], 0);
    }
    work->effA = MBEffectColorCreate(
        lbl_1_bss_7E8[0],
        500,
        fn_1_4054,
        5,
        0
    );
    MBEffectDispSet2(work->effA, 0);
    effIdA = work->effA;
    hookA = Hu3DData[effIdA].hookData;
    effA = hookA;
    effA->hookData = work;
    lbl_1_bss_7E4 = fn_1_4940(&lbl_1_bss_7E0);
    for (i = 0; i < 2; i++) {
        work->effB[i] = MBEffectColorCreate(
            lbl_1_bss_7E8[1],
            (s16)lbl_1_bss_7E4,
            fn_1_4D04,
            5,
            0
        );
        MBEffectDispSet2(work->effB[i], 0);
        MBEffectLink(work->effB[i], lbl_1_bss_7E8[2], 1);
        MBEffectDispSet(work->effB[i]);
        effId = work->effB[i];
        hook = Hu3DData[effId].hookData;
        effTmp = hook;
        eff = effTmp;
        eff->hookData = work;
        eff->time = i;
    }
    work->effC = MBEffectColorCreate(
        lbl_1_bss_7E8[3],
        32,
        fn_1_5350,
        5,
        0
    );
    MBEffectDispSet2(work->effC, 0);
    effIdC = work->effC;
    hookC = Hu3DData[effIdC].hookData;
    effC = hookC;
    effC->hookData = work;
}
#pragma dont_inline reset

/* Coin event init: picks the path link, builds the coin/rock objects and the cumulative path length table. */
void fn_1_56A0(void)
{
    W02COIN *coin = lbl_1_bss_480;
    W02ROCK *rock = lbl_1_bss_340;
    s16 masu;
    s16 link;
    f32 total;
    s32 i;
    HuVecF diff;
    BOOL tagF;

    masu = MBMasuMoveFlagFindLink(MBMasuFlagFindPath(-1, 0x10000000), 0x2000);
    link = masu;
    MBMasuPosGet(link, &lbl_1_bss_318[0]);
    link = MBMasuLinkGet(link, 0);
    MBMasuPosGet(link, &lbl_1_bss_318[1]);
    lbl_1_bss_318[0].x = floor(lbl_1_bss_318[0].x);
    lbl_1_bss_318[1].x = floor(lbl_1_bss_318[1].x);
    lbl_1_bss_30C.x = 0.5f * (lbl_1_bss_318[0].x + lbl_1_bss_318[1].x);
    lbl_1_bss_30C.y = 0.5f * (lbl_1_bss_318[0].y + lbl_1_bss_318[1].y);
    lbl_1_bss_30C.z = 0.5f * (lbl_1_bss_318[0].z + lbl_1_bss_318[1].z);
    for (i = 0; i < 20; i++, coin++) {
        coin->coinId = MBCoinObjCreate2();
        MBCoinMdlDispSet(coin->coinId, 0);
        coin->angle = 360.0f * (3.7252903e-9f * (float)(u32)MBRandMod(0x10000000));
    }
    for (i = 0; i < 10; i++, rock++) {
        rock->modelId = MBModelCreate(0xF20010, NULL, 1);
        MBModelLayerSet(rock->modelId, 3);
        MBModelDispSet(rock->modelId, 0);
    }
    total = 0.0f;
    for (i = 0; (u32)i < 19; i++) {
        PSVECSubtract((Vec *)&((HuVecF *)lbl_1_data_0)[i + 1], (Vec *)&((HuVecF *)lbl_1_data_0)[i], &diff);
        lbl_1_bss_2BC[i] = PSVECMag(&diff);
        total += lbl_1_bss_2BC[i];
        lbl_1_bss_26C[i] = total;
    }
    tagF = GwSystem.tagF;
    lbl_1_bss_33C = (tagF == 0) ? 1 : 2;
}

const s32 W02_animTbl127B4[3] = {0x00F20031, 0x00F20032, 0x0008006F};

/* Creates the waterfall models, loads the water anims and starts the splash effect and its sound. */
void fn_1_127B4(void)
{
    W02WATER *water = &lbl_1_bss_C8;
    s32 i;

    water->modelA = MBModelCreate(0xF20012, NULL, 0);
    MBModelLayerSet(water->modelA, 2);
    MBModelTPLvlSet(water->modelA, 0.5f);
    Hu3DModelMatHookSet(MBModelIDGet(water->modelA), fn_1_129F4);
    water->modelB = MBModelCreate(0xF20011, NULL, 0);
    MBModelLayerSet(water->modelB, 3);
    Hu3DModelMatHookSet(MBModelIDGet(water->modelB), fn_1_12BA8);
    water->scrollA = water->scrollB = 0.0f;
    for (i = 0; i < 3; i++) {
        lbl_1_bss_BC[i] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(W02_animTbl127B4[i]), 0x10000000, 2));
        HuSprAnimLock(lbl_1_bss_BC[i]);
    }
    water->effId = MBEffectColorCreate(
        lbl_1_bss_BC[1],
        200,
        fn_1_12E04,
        5,
        0
    );
    Hu3DModelPosSet(
        water->effId,
        lbl_1_data_0[9] - 50.0f,
        lbl_1_data_0[10],
        lbl_1_data_0[11] - 100.0f
    );
    MBAudFXObjEmitterPlay(0x49E, (Vec *)&lbl_1_data_0[24]);
}

void fn_1_12970(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (lbl_1_bss_BC[i]) {
            HuSprAnimKill(lbl_1_bss_BC[i]);
            lbl_1_bss_BC[i] = NULL;
        }
    }
}

const GXColor W02_color129F4 = { 0xF0, 0xF0, 0xF0, 0x80 };

/* Material hook of the first water model: scrolling texture, constant color. */
void fn_1_129F4(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    W02WATER *water = &lbl_1_bss_C8;
    HU3D_CAMERA *cam = Hu3DCamera;
    Mtx mtx;

    GXSetNumTexGens(1);
    PSMTXTrans(
        mtx,
        0.0f,
        water->scrollA,
        0.0f
    );
    GXLoadTexMtxImm(mtx, 0x1E, GX_MTX2x4);
    GXSetTexCoordGen2(
        GX_TEXCOORD0,
        GX_TG_MTX2x4,
        GX_TG_TEX0,
        0x1E,
        GX_FALSE,
        0x7D
    );
    GXSetTevColor(GX_TEVREG0, W02_color129F4);
    GXSetNumTevStages(1);
    GXSetTevOrder(
        GX_TEVSTAGE0,
        GX_TEXCOORD0,
        GX_TEXMAP0,
        GX_COLOR0A0
    );
    GXSetTevColorIn(
        GX_TEVSTAGE0,
        GX_CC_ZERO,
        GX_CC_ZERO,
        GX_CC_ZERO,
        GX_CC_TEXC
    );
    GXSetTevColorOp(
        GX_TEVSTAGE0,
        GX_TEV_ADD,
        GX_TB_ZERO,
        GX_CS_SCALE_1,
        GX_TRUE,
        GX_TEVPREV
    );
    GXSetTevAlphaIn(
        GX_TEVSTAGE0,
        GX_CA_ZERO,
        GX_CA_RASA,
        GX_CA_A0,
        GX_CA_ZERO
    );
    GXSetTevAlphaOp(
        GX_TEVSTAGE0,
        GX_TEV_ADD,
        GX_TB_ZERO,
        GX_CS_SCALE_1,
        GX_TRUE,
        GX_TEVPREV
    );
    GXSetNumChans(1);
    GXSetChanCtrl(
        GX_COLOR0A0,
        GX_FALSE,
        GX_SRC_REG,
        GX_SRC_VTX,
        0,
        GX_DF_CLAMP,
        GX_AF_SPOT
    );
    if (!MBPauseFlagCheck()) {
        water->scrollA = fmod(water->scrollA - 0.02f, 1.0);
    }
}

const GXColor W02_color12BA8 = {0xFF, 0xFF, 0xFF, 0x40};

/* Material hook of the second water model: additive scrolling texture. */
void fn_1_12BA8(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    W02WATER *water = &lbl_1_bss_C8;
    Mtx mtx;

    HuSprTexLoad(
        lbl_1_bss_BC[0],
        0,
        0,
        GX_REPEAT,
        GX_REPEAT,
        GX_LINEAR
    );
    GXSetBlendMode(
        GX_BM_BLEND,
        GX_BL_SRCALPHA,
        GX_BL_ONE,
        GX_LO_NOOP
    );
    GXSetNumTexGens(1);
    PSMTXTrans(
        mtx,
        0.0f,
        water->scrollB,
        0.0f
    );
    GXLoadTexMtxImm(mtx, 0x1E, GX_MTX2x4);
    GXSetTexCoordGen2(
        GX_TEXCOORD0,
        GX_TG_MTX2x4,
        GX_TG_TEX0,
        0x1E,
        GX_FALSE,
        0x7D
    );
    GXSetTevColor(GX_TEVREG0, W02_color12BA8);
    GXSetNumTevStages(2);
    GXSetTevOrder(
        GX_TEVSTAGE0,
        GX_TEXCOORD0,
        GX_TEXMAP0,
        GX_COLOR0A0
    );
    GXSetTevColorIn(
        GX_TEVSTAGE0,
        GX_CC_ZERO,
        GX_CC_ZERO,
        GX_CC_ZERO,
        GX_CC_C0
    );
    GXSetTevColorOp(
        GX_TEVSTAGE0,
        GX_TEV_ADD,
        GX_TB_ZERO,
        GX_CS_SCALE_1,
        GX_TRUE,
        GX_TEVPREV
    );
    GXSetTevAlphaIn(
        GX_TEVSTAGE0,
        GX_CA_ZERO,
        GX_CA_RASA,
        GX_CA_TEXA,
        GX_CA_ZERO
    );
    GXSetTevAlphaOp(
        GX_TEVSTAGE0,
        GX_TEV_ADD,
        GX_TB_ZERO,
        GX_CS_SCALE_1,
        GX_TRUE,
        GX_TEVPREV
    );
    GXSetTevOrder(
        GX_TEVSTAGE1,
        GX_TEXCOORD0,
        GX_TEXMAP0,
        GX_COLOR0A0
    );
    GXSetTevColorIn(
        GX_TEVSTAGE1,
        GX_CC_ZERO,
        GX_CC_ZERO,
        GX_CC_ZERO,
        GX_CC_CPREV
    );
    GXSetTevColorOp(
        GX_TEVSTAGE1,
        GX_TEV_ADD,
        GX_TB_ZERO,
        GX_CS_SCALE_1,
        GX_TRUE,
        GX_TEVPREV
    );
    GXSetTevAlphaIn(
        GX_TEVSTAGE1,
        GX_CA_ZERO,
        GX_CA_APREV,
        GX_CA_A0,
        GX_CA_ZERO
    );
    GXSetTevAlphaOp(
        GX_TEVSTAGE1,
        GX_TEV_ADD,
        GX_TB_ZERO,
        GX_CS_SCALE_1,
        GX_TRUE,
        GX_TEVPREV
    );
    GXSetNumChans(1);
    GXSetChanCtrl(
        GX_COLOR0A0,
        GX_FALSE,
        GX_SRC_REG,
        GX_SRC_VTX,
        0,
        GX_DF_CLAMP,
        GX_AF_SPOT
    );
    if (!MBPauseFlagCheck()) {
        water->scrollB = fmod(water->scrollB - 0.015f, 1.0);
    }
}

/* Effect hook of the splash effect: droplets spray up and fall with gravity while fading in. */
void fn_1_12E04(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    f32 t;

    if (eff->mode == 0) {
        eff->blendMode = 1;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->dispF = 0;
            data->color = *(GXColor *)lbl_1_data_6D6;
            data->time = -i / 2;
            data->activeF = 0;
        }
        eff->mode = 1;
    }
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF == 0) {
            if (data->time >= 0) {
                data->pos.x = 100.0f * (4.0f * W02_RANDF()) - 200.0f;
                data->pos.y = -30.000002f;
                data->pos.z = 0.0f;
                data->vel.x = 100.0f * (5.0f * W02_RANDF()) - 250.0f;
                data->vel.y = 0.0f;
                data->vel.z = 700.0f + 100.0f * (2.0f * W02_RANDF());
                data->rndNo = MBRandMod(4);
                data->scale = data->accel.x = 100.0f + 50.0f * W02_RANDF();
                data->dispF = 1;
                data->time = 0;
                data->activeF = 60.0f + 30.0f * W02_RANDF();
                data->color.a = 0;
            } else {
                data->time++;
            }
        } else {
            t = (f32)data->time++ / (f32)(data->activeF - 1);
            if (data->color.a < lbl_1_data_6D6[3]) {
                data->color.a += 4;
            }
            data->vel.y += -49.000004f;
            data->pos.x += (1.0f / 60.0f) * data->vel.x;
            data->pos.y += (1.0f / 60.0f) * data->vel.y;
            data->pos.z += (1.0f / 60.0f) * data->vel.z;
            data->scale = data->accel.x * (1.0f - t);
            data->time++;
            if (data->time >= data->activeF) {
                data->time = 0;
                data->activeF = 0;
            }
        }
    }
}

/* Creates the two hooked rock models and finds their board spaces. */
void fn_1_95D4(void)
{
    W02ROCKPT *pt = lbl_1_bss_23C;
    s32 i;
    s16 hookModel;

    memset(pt, 0, sizeof(lbl_1_bss_23C));
    for (i = 0; i < 2; i++, pt++) {
        pt->modelId = MBModelCreate(0xF20013, NULL, 1);
        MBModelAttrSet(pt->modelId, 0x40000002);
        MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_620[i], pt->modelId);
        hookModel = lbl_1_bss_854.modelId;
        MBModelHookSet(pt->modelId, lbl_1_data_628, hookModel);
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_88E.map), lbl_1_data_620[i], &pt->pos);
        pt->pos.y += 250.0f;
        pt->masuId = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(i + 1, 0x60000), 0x60000);
    }
}

/* Creates the three hooked models on the board model and reads their object matrices. */
void fn_1_123F8(void)
{
    W02GEAR *gear = lbl_1_bss_D8;
    s32 i;

    for (i = 0; i < 3; i++, gear++) {
        gear->modelId = MBModelCreate(0xF20009, NULL, 1);
        MBMotionSpeedSet(gear->modelId, 0.0f);
        MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_6C4[i], gear->modelId);
        Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_88E.map), lbl_1_data_6C4[i], gear->mtx);
    }
}

/* Shows the lit or broken model of each bridge from the save bits and blocks or opens its spaces. */
void fn_1_140C0(void)
{
    W02BRIDGE *bridge = lbl_1_bss_4;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++, bridge++) {
        if ((((W02SAVE *)lbl_1_bss_8B0)->bridgeBits & (1 << i)) == 0) {
            MBModelDispSet(bridge->models[0], 1);
            MBModelDispSet(bridge->models[2], 0);
            MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_708[i], bridge->models[0]);
            for (j = 0; j < 2; j++) {
                MBMasuFlowerSkipSet(bridge->masuId[j], 1);
            }
            MBMasuMoveFlagReset(bridge->masuId[0], 0x2000);
        } else {
            MBModelDispSet(bridge->models[0], 0);
            MBModelDispSet(bridge->models[2], 1);
            MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_708[i], bridge->models[2]);
            for (j = 0; j < 2; j++) {
                MBMasuFlowerSkipSet(bridge->masuId[j], 0);
            }
            MBMasuMoveFlagSet(bridge->masuId[0], 0x2000);
        }
        MBModelDispSet(bridge->models[1], 0);
    }
}

const s32 W02_modelTbl13EA0[3] = {0x00F2001D, 0x00F2001E, 0x00F2001F};

#pragma dont_inline on
/* Loads the bridge effect anim, creates the models and effect of each bridge, then applies the save state. */
void fn_1_13EA0(void)
{
    W02BRIDGE *bridge = lbl_1_bss_4;
    s32 j;
    s32 i;
    MBEFFECT *eff;
    u32 evBit;
    s16 effId;
    void *hook;
    MBEFFECT *effTmp;

    lbl_1_bss_0 = HuSprAnimRead(HuDataSelHeapReadNum(0xF20034, 0x10000000, 2));
    HuSprAnimLock(lbl_1_bss_0);
    for (i = 0; i < 3;) {
        for (j = 0; j < 3; j++) {
            bridge->models[j] = MBModelCreate(W02_modelTbl13EA0[j], NULL, 1);
        }
        Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_88E.map), lbl_1_data_708[i], bridge->mtx);
        bridge->effId = MBEffectColorCreate(
            lbl_1_bss_0,
            100,
            fn_1_14B60,
            5,
            0
        );
        Hu3DModelAttrSet(bridge->effId, 1);
        effId = bridge->effId;
        hook = Hu3DData[effId].hookData;
        effTmp = hook;
        eff = effTmp;
        eff->hookData = bridge;
        for (j = 0; j < 2; j++) {
            evBit = MBMasuEventBitGet(i * 2 + j + 1, 0xE00000);
            bridge->masuId[j] = MBMasuFlagMatchFindPath(-1, evBit, 0xE00000);
        }
        i++;
        bridge++;
    }
    fn_1_140C0();
}
#pragma dont_inline reset

const GXColor W02_colorCA44a = { 0xFF, 0xFF, 0xFF, 0xE0 };
const GXColor W02_colorCA44b = { 0x60, 0x60, 0x60, 0xFF };
const GXColor W02_colorCA44c = { 0xFF, 0xF0, 0x60, 0xFF };
const GXColor W02_colorCA44d = { 0xFF, 0x20, 0x10, 0xFF };

/* Effect hook of the fire-rock stream: sparks start at the rock vertices, sway with the wind and fade out. */
void fn_1_CA44(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    W02FIRE *fire = &lbl_1_bss_20C;
    MBEFFECTDATA *data;
    f32 windF;
    f32 weight;
    f32 sinV;
    s32 i;

    if (eff->mode == 0) {
        eff->attr |= 0x9;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->pos.x = data->vel.x = lbl_1_bss_1F4[i].x;
            data->pos.y = data->vel.y = lbl_1_bss_1F4[i].y - 150.0f;
            data->pos.z = data->vel.z = lbl_1_bss_1F4[i].z;
            data->animTime = 16.0f * W02_RANDF();
            data->animSpeed = 0.5f + 0.2f * W02_RANDF();
            data->alpha = 0;
            data->dispF = 1;
            data->pauseF = 0;
            data->scale = data->unk1C = 500.0f + 100.0f * W02_RANDF();
            data->vel.x = 0.5f + 0.5f * W02_RANDF();
            data->vel.y = 45.0f + 45.0f * W02_RANDF();
            data->vel.z = 360.0f * W02_RANDF();
            data->alphaF = 15.0f + 15.0f * W02_RANDF();
            data->color = W02_colorCA44a;
            data->color2 = W02_colorCA44b;
            data->time = 0;
            data->activeF = 0;
        }
        eff->mode = 1;
        eff->tevColor[0] = W02_colorCA44c;
        eff->tevColor[1] = W02_colorCA44d;
        eff->colorIn[0] = GX_CC_C1;
        eff->colorIn[1] = GX_CC_C0;
        eff->colorIn[2] = GX_CC_TEXC;
        eff->colorIn[3] = GX_CC_ZERO;
        eff->alphaIn[0] = GX_CA_ZERO;
        eff->alphaIn[1] = GX_CA_RASA;
        eff->alphaIn[2] = GX_CA_TEXA;
        eff->alphaIn[3] = GX_CA_ZERO;
    }
    windF = PSVECMag(&fire->wind) / 7000.0f;
    if (windF > 1.0f) {
        windF = 1.0f;
    }
    PSVECScale(&fire->wind, &fire->wind, 0.95f);
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF < 0) {
            continue;
        }
        if (data->activeF == 0) {
            if (fire->unk0C == 0) {
                data->time = 0;
                data->activeF = 30 + MBRandMod(30);
            }
        } else {
            weight = (f32)data->time / (f32)data->activeF;
            data->color.a = (u8)(W02_colorCA44a.a * (1.0f - weight));
            data->color2.a = (u8)(data->color2.a * (1.0f - weight));
            data->time++;
            if (data->time >= data->activeF) {
                data->activeF = -1;
            }
        }
        sinV = windF * (data->vel.x * (data->vel.y + data->alphaF * MBSinDeg(data->vel.z)));
        data->rot.z = MBAngleLerp(data->rot.z, sinV, 0.2f);
        data->vel.z = fmod(30.0f + data->vel.z, 360.0);
        data->scale = 0.5f * data->unk1C * (1.0f + fire->unk28);
    }
}

const GXColor W02_colorD140a = { 0xFF, 0xFF, 0xFF, 0xFF };
const GXColor W02_colorD140b = { 0xFF, 0xFF, 0xE0, 0xFF };
const GXColor W02_colorD140c = { 0xFF, 0x72, 0x00, 0xFF };

/* Effect hook of the fire-rock sparks: embers rise from random rock vertices and drift with the wind. */
void fn_1_D140(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    W02FIRE *fire = &lbl_1_bss_20C;
    MBEFFECTDATA *data;
    s32 i;
    f32 f;
    HuVecF vec;

    if (eff->mode == 0) {
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->scale = 0.0f;
            data->dispF = 1;
            data->time = 0;
            data->activeF = 0;
        }
        eff->mode = 1;
        eff->tevColor[0] = W02_colorD140b;
        eff->tevColor[1] = W02_colorD140c;
        eff->colorIn[0] = GX_CC_C1;
        eff->colorIn[1] = GX_CC_C0;
        eff->colorIn[2] = GX_CC_TEXC;
        eff->colorIn[3] = GX_CC_ZERO;
        eff->alphaIn[0] = GX_CA_ZERO;
        eff->alphaIn[1] = GX_CA_RASA;
        eff->alphaIn[2] = GX_CA_TEXA;
        eff->alphaIn[3] = GX_CA_ZERO;
    }
    if (fire->spawnCnt != 0) {
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            if (data->activeF == 0) {
                break;
            }
        }
        if (i < eff->num) {
            data->pos = lbl_1_bss_1F4[MBRandMod(fire->pointCnt)];
            data->vel.y = 0.0f;
            data->color = W02_colorD140a;
            data->rndNo = MBRandMod(4);
            data->scale = 100.0f + 50.0f * W02_RANDF();
            data->vel.z = data->scale;
            data->time = 0;
            data->activeF = MBRandMod(18) + 18;
            fire->spawnCnt--;
        }
    }
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF == 0) {
            continue;
        }
        data->vel.y += 80.0f;
        data->pos.y += (1.0f / 60.0f) * data->vel.y;
        PSVECScale(&fire->wind, &vec, (1.0f / 60.0f) * W02_RANDF());
        PSVECAdd(&data->pos, &vec, &data->pos);
        if (data->activeF - data->time < 8) {
            f = (f32)(data->activeF - data->time) / 8.0f;
            data->scale = data->vel.z * f;
        }
        if (data->time++ > data->activeF) {
            data->activeF = 0;
        }
    }
}

const s32 W02_modelTblA554[2] = {0x00F20015, 0x00F20017};
const s32 W02_animTblA554[5] = {0x00F2002E, 0x00F2002F, 0x00F20030, 0x0008006F, 0x002B0001};

/* Kill of the fire-rock effects: frees the anims and the spawn points. */
void fn_1_A900(void)
{
    int i;
    HuVecF *work;

    for (i = 0; i < 5; i++) {
        if (lbl_1_bss_1F8[i]) {
            HuSprAnimKill(lbl_1_bss_1F8[i]);
            lbl_1_bss_1F8[i] = NULL;
        }
    }
    if (lbl_1_bss_1F4) {
        work = lbl_1_bss_1F4;
        HuMemDirectFree(work);
        lbl_1_bss_1F4 = NULL;
    }
}

/* Creates the fire-rock models, anims and effects, and collects the rock vertices in world space. */
void fn_1_A554(void)
{
    W02FIRE *fire = &lbl_1_bss_20C;
    s32 i;
    s32 j;
    s32 k;
    s32 total;
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    void *vtx;
    Mtx mtx;
    HuVecF pos;

    for (i = 0; i < 2; i++) {
        fire->models[i] = MBModelCreate(W02_modelTblA554[i], NULL, 0);
    }
    MBModelAttrSet(fire->models[0], 0x40000001);
    MBModelDispSet(fire->models[1], 0);
    for (i = 0; i < 5; i++) {
        lbl_1_bss_1F8[i] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(W02_animTblA554[i]), 0x10000000, 2));
        HuSprAnimLock(lbl_1_bss_1F8[i]);
    }
    fire->rockModel = MBModelCreate(0xF20018, NULL, 0);
    MBModelDispSet(fire->rockModel, 0);
    hsf = Hu3DData[MBModelIDGet(fire->rockModel)].hsf;
    obj = hsf->object;
    vtx = hsf->vertex;
    total = 0;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        total += obj->mesh.vertex->count;
    }
    lbl_1_bss_1F4 = MBMalloc(total * sizeof(HuVecF));
    obj = hsf->object;
    vtx = hsf->vertex;
    k = 0;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        Hu3DModelObjMtxGet(MBModelIDGet(fire->rockModel), obj->name, mtx);
        for (j = 0; j < obj->mesh.vertex->count; j++) {
            PSMTXMultVec(mtx, &obj->mesh.vertex->positions[j], &lbl_1_bss_1F4[k++]);
        }
    }
    OSReport(lbl_1_data_633, total);
    fire->effId[0] = MBEffectColorCreate(
        lbl_1_bss_1F8[0],
        (s16)total,
        fn_1_CA44,
        5,
        0
    );
    MBEffectLink(fire->effId[0], lbl_1_bss_1F8[1], 1);
    MBEffectDispSet(fire->effId[0]);
    fire->effId[1] = MBEffectColorCreate(
        lbl_1_bss_1F8[2],
        0x20,
        fn_1_D140,
        5,
        0
    );
    MBEffectDispSet2(fire->effId[1], 0);
    fire->effId[2] = MBEffectColorCreate(
        lbl_1_bss_1F8[3],
        (s16)total,
        fn_1_D51C,
        5,
        0
    );
    MBEffectDispSet2(fire->effId[2], 0);
    fire->effId[3] = MBEffectColorCreate(
        lbl_1_bss_1F8[4],
        0x20,
        fn_1_D7B0,
        5,
        0
    );
    MBEffectDispSet2(fire->effId[3], 0);
    fire->wind.x = fire->wind.y = fire->wind.z = 0.0f;
    fire->pointCnt = total;
    fire->unk0C = 1;
    fire->unk28 = 1.0f;
    for (i = 0; i < 2; i++) {
        fire->models2[i] = MBModelCreate(0xF20016, NULL, 1);
        MBModelDispSet(fire->models2[i], 0);
    }
    MBMasuPosGet(MBMasuMoveFlagFindLink(MBMasuFlagFindPath(-1, 0x4000000), 0x2000), &pos);
    MBAudFXObjEmitterPlay(0x490, &pos);
}

const GXColor W02_colorD51C = {0xFF, 0xFF, 0xFF, 0x80};

/* Effect hook of the fire-rock glow: a puff rises from each rock vertex in turn. */
void fn_1_D51C(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;

    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_UPAUSE;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->vel = lbl_1_bss_1F4[i];
            data->dispF = 0;
            data->pauseF = 1;
            data->color = W02_colorD51C;
            data->time = -i;
        }
        eff->mode = 1;
    }
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->time < 0) {
            data->time++;
            continue;
        }
        if (data->time == 0) {
            data->pos = data->vel;
            data->accel.y = 0.0f;
            data->animTime = 0.0f;
            data->animSpeed = 0.25f + 0.25f * W02_RANDF();
            data->animNo = 0;
            data->dispF = 1;
            data->pauseF = 0;
            data->scale = 200.0f + 50.0f * W02_RANDF();
            data->time++;
        }
        data->accel.y += 33.333336f;
        data->pos.y += (1.0f / 60.0f) * data->accel.y;
        if (data->pauseF != 0) {
            data->time = 0;
        }
    }
}

const GXColor W02_colorD7B0 = {0xFF, 0xFF, 0xC0, 0xC0};

/* Effect hook of the fire embers: sparks burst around the model, fall and fade. */
void fn_1_D7B0(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    s32 count;
    s16 modelId;
    f32 weight;
    HuVecF pos;
    HuVecF dir;
    HuVecF scale;

    modelId = (s32)eff->hookData;
    MBModelPosGet(modelId, &pos);
    MBModelScaleGet(modelId, &scale);
    if (eff->mode == 0) {
        data = eff->data;
        eff->blendMode = 1;
        for (i = 0; i < eff->num; i++, data++) {
            data->vel.y = 0.0f;
            data->scale = 0.0f;
            data->color = W02_colorD7B0;
            data->time = -i;
            data->activeF = -1;
        }
        eff->mode = 1;
        eff->time = 0;
    }
    count = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (eff->time != 0 && data->activeF < 0) {
            continue;
        }
        if (data->activeF < 0) {
            if (data->time < 0) {
                data->time++;
            } else {
                dir.x = W02_RANDF() - W02_RANDF();
                dir.y = W02_RANDF() - W02_RANDF();
                dir.z = W02_RANDF() - W02_RANDF();
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &data->pos, 80.0f * scale.x);
                PSVECAdd(&data->pos, &pos, &data->pos);
                data->vel.y = 0.0f;
                data->scale = 20.0f + (f32)(u32)MBRandMod(20);
                data->time = 0;
                data->activeF = 18 + MBRandMod(12);
            }
        }
        weight = (f32)data->time++ / (f32)data->activeF;
        data->pos.y += (1.0f / 60.0f) * data->vel.y;
        data->vel.y += -16.333334f;
        data->color.a = 255.0f * (1.0f - weight);
        if (data->time > data->activeF) {
            data->scale = 0.0f;
            data->activeF = -1;
        }
        count++;
    }
    if (count == 0 && eff->time != 0) {
        MBEffectDispSet2(eff->modelId, 0);
        eff->mode = 0;
    }
}

void MBPlayerMtxGet(int playerNo, Mtx mtx);

const GXColor W02_colorF098a = {0xFF, 0xFF, 0xFF, 0x80};
const GXColor W02_colorF098b = {0x20, 0x20, 0x20, 0x80};
const GXColor W02_colorF098c = {0xA0, 0xF1, 0xFF, 0xFF};
const GXColor W02_colorF098d = {0x10, 0x40, 0xFF, 0xFF};

/* Effect hook of the player-follow sparkle: particles start at the fireball points and track the player. */
void fn_1_F098(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    W02FBALL *work = &lbl_1_bss_1A0;
    Mtx playerMtx;
    MBEFFECTDATA *data;
    s32 i;

    MBPlayerPosGet(eff->time, &model->pos);
    MBPlayerMtxGet(eff->time, playerMtx);
    playerMtx[0][3] = playerMtx[1][3] = playerMtx[2][3] = 0.0f;
    PSMTXCopy(playerMtx, model->mtx);
    if (eff->mode == 0) {
        eff->attr |= 0xD;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->vel = ((HuVecF *)lbl_1_bss_194)[i];
            data->pos = data->vel;
            data->scale = 400.0f + 100.0f * W02_RANDF();
            data->color = W02_colorF098a;
            data->color2 = W02_colorF098b;
            data->animTime = 16.0f * W02_RANDF();
            data->animSpeed = 0.5f + 0.2f * W02_RANDF();
            data->alpha = 0;
        }
        eff->mode = 1;
        eff->tevColor[0] = W02_colorF098c;
        eff->tevColor[1] = W02_colorF098d;
        eff->colorIn[0] = GX_CC_C1;
        eff->colorIn[1] = GX_CC_C0;
        eff->colorIn[2] = GX_CC_TEXC;
        eff->colorIn[3] = GX_CC_ZERO;
        eff->alphaIn[0] = GX_CA_ZERO;
        eff->alphaIn[1] = GX_CA_RASA;
        eff->alphaIn[2] = GX_CA_TEXA;
        eff->alphaIn[3] = GX_CA_ZERO;
    }
}

/* Effect hook of the fireball flames: flames spawn at the fireball points, rise and fade with a sine of their life. */
void fn_1_F398(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    W02FBALL *work = &lbl_1_bss_1A0;
    MBEFFECTDATA *data;
    f32 weight;
    f32 sinV;
    s32 i;
    s32 count;

    if (eff->mode == 0) {
        eff->attr |= 0x9;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->pos.x = 100.0f * (10.0f * W02_RANDF()) - 500.0f;
            data->pos.y = 100.0f * (10.0f * W02_RANDF()) - 500.0f;
            data->pos.z = -1500.0f - 100.0f * (10.0f * W02_RANDF());
            data->vel = data->pos;
            data->scale = 300.0f + 100.0f * W02_RANDF();
            data->color = W02_colorF098a;
            data->color2 = W02_colorF098b;
            data->animTime = 16.0f * W02_RANDF();
            data->animSpeed = 0.5f + 0.2f * W02_RANDF();
            data->alpha = 0;
            data->dispF = 0;
            data->pauseF = 1;
            data->time = -i / 2;
            data->activeF = 0;
        }
        eff->mode = 1;
        eff->tevColor[0] = W02_colorF098c;
        eff->tevColor[1] = W02_colorF098d;
        eff->colorIn[0] = GX_CC_C1;
        eff->colorIn[1] = GX_CC_C0;
        eff->colorIn[2] = GX_CC_TEXC;
        eff->colorIn[3] = GX_CC_ZERO;
        eff->alphaIn[0] = GX_CA_ZERO;
        eff->alphaIn[1] = GX_CA_RASA;
        eff->alphaIn[2] = GX_CA_TEXA;
        eff->alphaIn[3] = GX_CA_ZERO;
    }
    count = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->activeF < 0) {
            continue;
        }
        if (data->time <= 0) {
            if (data->time == 0) {
                data->dispF = 1;
                data->pauseF = 0;
                data->activeF = 30;
            } else {
                data->time++;
                continue;
            }
        }
        weight = (f32)data->time++ / (f32)data->activeF;
        data->pos.x = data->vel.x + weight * -data->vel.x;
        data->pos.y = data->vel.y + weight * -data->vel.y;
        data->pos.z = data->vel.z + weight * -data->vel.z;
        sinV = MBSinDeg(180.0f * weight);
        data->color.a = (u8)(W02_colorF098a.a * sinV);
        data->color2.a = (u8)(W02_colorF098b.a * sinV);
        if (data->time >= data->activeF) {
            data->activeF = -1;
        }
        count++;
    }
    if (count == 0) {
        eff->mode = 0;
        eff->time = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

const GXColor W02_colorFAD8 = { 0x00, 0x00, 0x00, 0xC0 };

/* Effect hook of the smoke puffs: dark puffs spawn around the model, rise and slow down. */
void fn_1_FAD8(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    s32 count;
    s16 modelId;
    HuVecF pos;

    modelId = (s32)eff->hookData;
    MBModelPosGet(modelId, &pos);
    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_UPAUSE;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->time = -i * 10;
            data->dispF = 0;
        }
        eff->mode = 1;
    }
    count = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->time <= 0) {
            if (eff->time != 0) {
                continue;
            }
            if (data->time == 0) {
                data->pos.x = pos.x + 100.0f * (0.4f * W02_RANDF()) - 20.0f;
                data->pos.y = pos.y + 100.0f * (0.4f * W02_RANDF()) - 20.0f;
                data->pos.z = pos.z + 100.0f * (0.4f * W02_RANDF()) - 20.0f;
                data->vel.x = data->vel.y = data->vel.z = 0.0f;
                data->scale = 200.0f + 20.0f * W02_RANDF();
                data->animTime = 0.0f;
                data->animSpeed = 0.5f;
                data->alpha = 0;
                data->dispF = 1;
                data->pauseF = 0;
                data->color = W02_colorFAD8;
                data->time++;
            } else {
                data->time++;
                continue;
            }
        }
        if (data->pauseF != 0) {
            data->time = 0;
        }
        data->vel.y += 100.0f;
        data->pos.x += (1.0f / 60.0f) * data->vel.x;
        data->pos.y += (1.0f / 60.0f) * data->vel.y;
        data->pos.z += (1.0f / 60.0f) * data->vel.z;
        data->vel.x *= 0.9f;
        data->vel.y *= 0.9f;
        data->vel.z *= 0.9f;
        count++;
    }
    if (count == 0 && eff->time != 0) {
        eff->mode = 0;
        eff->time = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

const s32 W02_animTblDCF0[2] = {0x00F20033, 0x0008006F};
const HuVecF W02_rotDCF0 = {15.0f, 165.0f, 0.0f};

/* Kill of the fireball effects: frees the anims and the vertex copy. */
void fn_1_E104(void)
{
    int i;
    void *work;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_198[i]) {
            HuSprAnimKill(lbl_1_bss_198[i]);
            lbl_1_bss_198[i] = NULL;
        }
    }
    if (lbl_1_bss_194) {
        work = lbl_1_bss_194;
        HuMemDirectFree(work);
        lbl_1_bss_194 = NULL;
    }
}

/* Creates the fireball models, anims and effects and collects the vertices of the second model. */
void fn_1_DCF0(void)
{
    s32 i;
    W02FBALL *fb = &lbl_1_bss_1A0;
    HSF_OBJECT *obj;
    HSF_DATA *hsf;
    s32 total;
    s32 j;
    s32 k;
    void *vtx;
    Mtx mtx;

    fb->models[0] = MBModelCreate(0xF2001B, NULL, 0);
    MBModelAttrSet(fb->models[0], 0x40000002);
    for (i = 0; i < 2; i++) {
        lbl_1_bss_198[i] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(W02_animTblDCF0[i]), 0x10000000, 2));
        HuSprAnimLock(lbl_1_bss_198[i]);
    }
    fb->models[1] = MBModelCreate(0xF2001C, NULL, 1);
    MBModelDispSet(fb->models[1], 0);
    hsf = Hu3DData[MBModelIDGet(fb->models[1])].hsf;
    obj = hsf->object;
    vtx = hsf->vertex;
    total = 0;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        total += obj->mesh.vertex->count;
    }
    lbl_1_bss_194 = MBMalloc(total * sizeof(HuVecF));
    obj = hsf->object;
    vtx = hsf->vertex;
    k = 0;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        Hu3DModelObjMtxGet(MBModelIDGet(fb->models[1]), obj->name, mtx);
        for (j = 0; j < obj->mesh.vertex->count; j++) {
            PSMTXMultVec(mtx, &obj->mesh.vertex->positions[j], &((HuVecF *)lbl_1_bss_194)[k++]);
        }
    }
    OSReport(lbl_1_data_644, total);
    fb->pointCnt = total;
    for (i = 0; i < 2; i++) {
        fb->effSpark[i] = MBEffectColorCreate(
            lbl_1_bss_198[0],
            (s16)total,
            fn_1_F098,
            5,
            1
        );
        MBEffectDispSet2(fb->effSpark[i], 0);
        MBEffectLink(fb->effSpark[i], lbl_1_bss_198[0], 1);
        MBEffectDispSet(fb->effSpark[i]);
    }
    for (i = 0; i < 2; i++) {
        fb->effFlame[i] = MBEffectColorCreate(
            lbl_1_bss_198[0],
            0x32,
            fn_1_F398,
            5,
            0
        );
        MBEffectDispSet2(fb->effFlame[i], 0);
        MBEffectLink(fb->effFlame[i], lbl_1_bss_198[0], 1);
        MBEffectDispSet(fb->effFlame[i]);
        Hu3DModelRotSetV(fb->effFlame[i], (HuVecF *)&W02_rotDCF0);
    }
    for (i = 0; i < 2; i++) {
        fb->effSmoke[i] = MBEffectColorCreate(
            lbl_1_bss_198[1],
            0xA,
            fn_1_FAD8,
            5,
            0
        );
        MBEffectDispSet2(fb->effSmoke[i], 0);
    }
    lbl_1_bss_188.x = -MBSinDeg(W02_rotDCF0.y) * MBCosDeg(W02_rotDCF0.x);
    lbl_1_bss_188.y = MBSinDeg(W02_rotDCF0.x);
    lbl_1_bss_188.z = -MBCosDeg(W02_rotDCF0.y) * MBCosDeg(W02_rotDCF0.x);
}

/* Effect hook of the board burst: each particle grows and blends from the first color to the second. */
void fn_1_90DC(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    f32 weight;

    if (eff->mode == 0) {
        eff->blendMode = 1;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->dispF = 0;
        }
        eff->mode = 1;
    }
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->dispF == 0) {
            continue;
        }
        weight = (f32)data->time++ / (f32)data->activeF;
        data->scale = data->vel.x + 0.5f * data->vel.x * weight;
        data->color.r = lbl_1_data_608[0] + weight * (f32)(lbl_1_data_60C[0] - lbl_1_data_608[0]);
        data->color.g = lbl_1_data_608[1] + weight * (f32)(lbl_1_data_60C[1] - lbl_1_data_608[1]);
        data->color.b = lbl_1_data_608[2] + weight * (f32)(lbl_1_data_60C[2] - lbl_1_data_608[2]);
        data->color.a = lbl_1_data_608[3] + weight * (f32)(lbl_1_data_60C[3] - lbl_1_data_608[3]);
        if (data->time > data->activeF) {
            data->dispF = 0;
        }
    }
}

/* Loads the burst anim and creates its effect. */
void fn_1_900C(void)
{
    lbl_1_bss_264 = HuSprAnimRead(HuDataSelHeapReadNum(0xF2002D, 0x10000000, 2));
    HuSprAnimLock(lbl_1_bss_264);
    lbl_1_bss_268 = MBEffectColorCreate(
        lbl_1_bss_264,
        0x10,
        fn_1_90DC,
        5,
        0
    );
}

const GXColor W02_color169C = {0xFF, 0xFF, 0xFF, 0xC0};

/* Effect hook of the particles that rise from the vertices of a slot's model and sway. */
void fn_1_169C(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;
    W02PARTY *party;
    HSF_BUFFER *vtx;
    f32 weight;
    f32 sway;
    HuVecF pos;
    HuVecF dir;
    HuVecF scale;
    GXColor color = W02_color169C;

    party = &lbl_1_bss_870[eff->time];
    MBModelPosGet(party->modelId, &pos);
    vtx = party->obj->mesh.vertex;
    if (eff->mode == 0) {
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            MBModelScaleGet(party->modelId, &scale);
            data->vel = vtx->positions[i];
            data->vel.x *= scale.x;
            data->vel.y *= scale.y;
            data->vel.z *= scale.z;
            dir.x = data->vel.x;
            dir.y = 44.0f + data->vel.y;
            dir.z = data->vel.z;
            PSVECNormalize(&dir, &data->guideAccel);
            data->scale = 100.0f + 20.0f * W02_RANDF();
            data->color = color;
            data->activeF = 60 + MBRandMod(60);
            data->time = MBRandMod(data->activeF);
        }
        eff->mode = 1;
    }
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        weight = (f32)data->time++ / (f32)data->activeF;
        if (data->time > data->activeF) {
            data->time = 0;
        }
        sway = 100.0f * (0.15f * MBSinDeg(180.0f * weight));
        data->pos.x = pos.x + data->vel.x + sway * (data->guideAccel.x * weight);
        data->pos.y = pos.y + data->vel.y + sway * (data->guideAccel.y * weight);
        data->pos.z = pos.z + data->vel.z + sway * (data->guideAccel.z * weight);
    }
}

static inline void *W02EffWorkGet(s16 effId)
{
    return Hu3DData[effId].hookData;
}

static inline MBEFFECT *W02EffectGet(s16 effId)
{
    return Hu3DData[effId].hookData;
}

/* Creates the model for a slot and its vertex particle effect, returning the model id. */
s16 fn_1_1498(int modelId)
{
    W02PARTY *party = lbl_1_bss_870;
    s32 i;
    HSF_OBJECT *obj;
    HSF_DATA *hsf;
    s32 slot;

    for (i = 0; i < 2; i++, party++) {
        if (party->modelId == 0) {
            break;
        }
    }
    slot = i;
    party->modelId = MBModelCreate(0xF20026, NULL, 0);
    MBModelScaleSet(
        party->modelId,
        lbl_1_data_4F8[modelId],
        lbl_1_data_4F8[modelId],
        lbl_1_data_4F8[modelId]
    );
    hsf = Hu3DData[MBModelIDGet(party->modelId)].hsf;
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (strcmp(lbl_1_data_500, obj->name) == 0) {
            break;
        }
    }
    party->obj = obj;
    party->effId = MBEffectColorCreate(
        lbl_1_bss_86C,
        (s16)obj->mesh.vertex->count,
        fn_1_169C,
        6,
        0
    );
    W02EffectGet(party->effId)->time = slot;
    return party->modelId;
}

/* Kills the model modelId and its particle effect in the party slot holding it, then frees the slot. */
void fn_1_1614(s16 modelId)
{
    W02PARTY *party = lbl_1_bss_870;
    s32 i;

    for (i = 0; i < 2; i++, party++) {
        if (modelId == party->modelId) {
            break;
        }
    }
    MBModelKill(modelId);
    Hu3DModelKill(party->effId);
    party->modelId = 0;
    party->effId = -1;
}

/* Shows or hides a particle model and its effect. */
void fn_1_19D4(s16 modelId, int dispF)
{
    W02PARTY *party = lbl_1_bss_870;
    s32 i;

    for (i = 0; i < 2; i++, party++) {
        if (modelId == party->modelId) {
            break;
        }
    }
    MBModelDispSet(modelId, dispF);
    MBEffectDispSet2(party->effId, dispF);
}

static inline s32 W02PlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

/* Coins a player must hold to pay the walk-post toll, by W02SAVE stage. */
const s32 W02_coinNeed[4] = { 10, 20, 30, 40 };
const HuVecF W02_camRotDown = { -20.0f, 0.0f, 0.0f };
const HuVecF W02_camOffsetUp = { 0.0f, 200.0f, 0.0f };
const HuVecF W02_camRotFire = { -18.0f, 0.0f, 0.0f };
const HuVecF W02_camOffsetFire = { -300.0f, 100.0f, 0.0f };

/* Walk-post event for space flag 0x10000 (mode A): the player stops, a board model rises
   from the masu of the walk, the player asks whether to pay the toll (choice window), and on
   yes the coins go and the player is sent to the masu by fn_1_115B8. */
void fn_1_100D4(int playerNo, s16 id)
{
    W02FF18 *fx = &lbl_1_bss_178;
    HuVecF pos;
    char msg[16];
    s32 grp;
    s32 other;
    s32 choice;
    s32 i;
    s32 payGrp;
    s32 required;
    f32 t;
    s16 mdl;
    s16 win;

    grp = W02PlayerGrpGet(playerNo);
    other = MBPlayerOtherGet(playerNo);
    MBTamagoEnableSet(0);
    MBPlayerStopWait(playerNo);

    required = W02_coinNeed[((W02SAVE *)lbl_1_bss_8B0)->stage];
    sprintf(msg, lbl_1_data_630, required);
    MBWalkNumDispSet(playerNo, 0);
    MBMasuPosGet(id, &pos);

    mdl = lbl_1_bss_888[0];
    fn_1_748(1, 0);
    MBModelPosSet(mdl, pos.x, pos.y + 68.0f, pos.z - 700.0f);
    MBMotionSet(mdl, 1, 0x40000001);
    MBModelRotYSet(mdl, 0.0f);
    MBPlayerRotateStart(playerNo, 180, 15);
    if (other != -171) {
        MBPlayerRotateStart(other, 180, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }

    MBCameraMasuViewSet(id, &W02_camRotDown, &W02_camOffsetUp, 2200.0f, -1.0f, 30);
    MBCameraMotionWait();
    MBModelAttrReset(fx->modelId, 0x40000002);
    MBAudFXPlay(0x48E);
    Hu3DModelPosSet(fx->effId, pos.x, pos.y + 50.0f, pos.z - 700.0f);
    MBEffectDispSet2(fx->effId, 1);
    HuPrcSleep(30);
    MBMotionShiftSet(mdl, 2, 0.0f, 4.0f, 0x40000001);

    for (i = 0; i < 120U; i++) {
        t = (f32)i / 119.0f;
        MBModelPosSet(mdl, pos.x, pos.y + 68.0f, pos.z - 700.0f + 300.0f * t);
        HuPrcVSleep();
    }
    MBMotionShiftSet(mdl, 3, 0.0f, 4.0f, 0x40000001);

    if ((s16)MBPlayerGrpStarGet(grp) >= 999) {
        win = MBWinCreate(1, 0x14000D, 8);
        MBWinWait(win);
        goto mainEnd;
    }
    MBAudFXPlay(0x362);
    win = MBWinCreate(1, 0x140007, 8);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBWinInsertMesSet(win, MBPlayerTagNameMesGet(W02PlayerGrpGet(playerNo)), 0);
    }
    MBWinInsertMesSet(win, (u32)msg, 1);
    MBWinWait(win);

    if ((s16)MBPlayerGrpCoinGet(grp) < required) {
        MBAudFXPlay(0x364);
        win = MBWinCreate(1, 0x14000B, 8);
        MBWinWait(win);
        goto mainEnd;
    }
    win = MBWinCreateChoice(2, 0x140008, 8, 0);
    MBWinInsertMesSet(win, (u32)msg, 0);
    if (GwPlayer[playerNo].comF) {
        MBComChoiceUpSet();
    }
    MBWinWait(win);
    choice = MBWinChoiceGet(win);
    if (choice < 0 || choice == 1) {
        win = MBWinCreate(1, 0x14000C, 8);
        MBWinWait(win);
        goto mainEnd;
    }
    win = MBWinCreate(1, 0x140009, 8);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBWinInsertMesSet(win, MBPlayerTagNameMesGet(W02PlayerGrpGet(playerNo)), 0);
    }
    MBWinWait(win);

    MBMotionShiftSet(mdl, 4, 0.0f, 4.0f, 0);
    payGrp = W02PlayerGrpGet(playerNo);
    MBCoinAddExec(0, payGrp, -required, -required, 0, 0, 0, 0, 1, 1);
    MBPlayerRotateStart(playerNo, 0, 15);
    if (other != -171) {
        MBPlayerRotateStart(other, 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (!GWTeamFGet()) {
        MBStarGetExec(playerNo);
    } else {
        MBStarGetTeamExec(grp);
    }
    MBWipeFadeOut();

    ((W02SAVE *)lbl_1_bss_8B0)->stage += 1;
    MBMotionSet(mdl, 1, 0x40000001);
    MBCameraPosViewSet(&fx->pos, &W02_camRotDown, NULL, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();

    fn_1_1E3C(((W02SAVE *)lbl_1_bss_8B0)->stage);
    HuPrcSleep(30);
    MBWipeFadeOut();
    MBPlayerRotYSet(playerNo, 180.0f);
    if (other != -171) {
        MBPlayerRotYSet(other, 180.0f);
    }

    MBCameraModelViewSet(MBPlayerModelGet(playerNo), MBCameraPlayerViewAngleGet(2), NULL, 2000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    MBMotionShiftSet(mdl, 3, 0.0f, 4.0f, 0x40000001);
    win = MBWinCreate(1, 0x14000A, 8);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBWinInsertMesSet(win, MBPlayerTagNameMesGet(W02PlayerGrpGet(playerNo)), 0);
    }
    MBWinWait(win);

mainEnd:
    MBMotionShiftSet(mdl, 5, 0.0f, 4.0f, 0x40000001);
    fn_1_115B8(playerNo);
    MBModelAttrSet(fx->modelId, 0x40000002);
    MBMotionTimeSet(fx->modelId, 0.0f);

    fn_1_748(0, 0);
    MBCameraViewSet(playerNo, 2);
    MBWalkNumDispSet(playerNo, 1);
    MBTamagoEnableSet(1);
}

/* Coin of the walk-post toll paid in fn_1_10B64 (stack array, stride 6). */
typedef struct W02TollCoin_s {
    /* 0x00 */ u8 activeF;
    /* 0x02 */ s16 coinId;
    /* 0x04 */ s16 time;
} W02TOLLCOIN;

const HuVecF W02_tollCamRot = { -20.0f, 0.0f, 0.0f };
const HuVecF W02_tollCamOffset = { 0.0f, 200.0f, 0.0f };
const s8 W02_tollUnusedTbl[5] = { 2, 3, 4, 5, -1 };
/* Coins won on the toll dice block, by face. */
const s8 W02_tollSaiCoin[7] = { 0, 1, 3, 5, 10, 20, 30 };
const SAI_BLOCK_DATA W02_tollSaiData = { 0x8002A, 6, 0, W02_tollSaiCoin, 0, 1, 1 };

/* Walk-post event for space flag 0x10000 (mode B): the board model rises like in fn_1_100D4;
   a player holding 100 coins or more is burned for all of them (fire process fn_1_C6AC),
   then everyone hits a dice block for a coin prize and is sent on by fn_1_115B8. */
void fn_1_10B64(int playerNo, s16 id)
{
    W02FF18 *fx = &lbl_1_bss_178;
    s32 grp;
    s32 state;
    s32 sfx;
    s32 other;
    HUPROCESS *cur;
    HUPROCESS *child;
    s32 num;
    W02TOLLCOIN coins[100];
    W02TOLLCOIN *coin;
    HuVecF pos;
    HuVecF coinPos;
    char msg[16];
    s32 result;
    s32 active;
    s32 i;
    f32 t;
    s16 mdl;
    s16 win;

    cur = HuPrcCurrentGet();
    grp = W02PlayerGrpGet(playerNo);
    other = (s16)MBPlayerOtherGet(playerNo);
    MBTamagoEnableSet(0);
    MBPlayerStopWait(playerNo);
    MBWalkNumDispSet(playerNo, 0);
    MBMasuPosGet(id, &pos);

    mdl = lbl_1_bss_888[0];
    fn_1_748(1, 0);
    MBModelPosSet(mdl, pos.x, pos.y + 68.0f, pos.z - 700.0f);
    MBMotionSet(mdl, 1, 0x40000001);
    MBModelRotYSet(mdl, 0.0f);
    MBPlayerRotateStart(playerNo, 180, 15);
    if (other != -171) {
        MBPlayerRotateStart(other, 180, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }

    MBCameraMasuViewSet(id, &W02_tollCamRot, &W02_tollCamOffset, 2200.0f, -1.0f, 30);
    MBCameraMotionWait();
    MBModelAttrReset(fx->modelId, 0x40000002);
    MBAudFXPlay(0x48E);
    Hu3DModelPosSet(fx->effId, pos.x, pos.y + 50.0f, pos.z - 700.0f);
    MBEffectDispSet2(fx->effId, 1);
    HuPrcSleep(30);
    MBMotionShiftSet(mdl, 2, 0.0f, 4.0f, 0x40000001);
    for (i = 0; i < 120U; i++) {
        t = (f32)i / 119.0f;
        MBModelPosSet(mdl, pos.x, pos.y + 68.0f, pos.z - 700.0f + 300.0f * t);
        HuPrcVSleep();
    }
    MBMotionShiftSet(mdl, 3, 0.0f, 4.0f, 0x40000001);

    MBAudFXPlay(0x362);
    win = MBWinCreate(1, 0x140027, 8);
    MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    MBWinWait(win);
    if ((s16)MBPlayerGrpCoinGet(grp) >= 100) {
        win = MBWinCreate(1, 0x140036, 8);
        MBWinWait(win);
        MBPlayerRotateStart(playerNo, 0, 15);
        state = 0;
        child = HuPrcChildCreate(fn_1_C6AC, cur->prio, 0x6000, 0, MBMainProc);
        child->property = &state;
        sfx = MBAudFXPlay(0x21);
        MBAudFXPlay(0x22);
        HuPrcSleep(60);
        MBPlayerMotionShiftSet(playerNo, 7, 0.0f, 8.0f, 0);
        HuPrcSleep(30);
        MBAudFXPlay(0x1F);
        MBAudFXStop(sfx);
        state = 4;
        HuPrcSleep(30);
        MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
        CharFXPlay(GwPlayer[playerNo].charNo, 0x1FD);
        while (!MBPlayerMotionEndCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        win = MBWinCreate(1, 0x140037, 8);
        MBPlayerRotateStart(playerNo, 180, 15);
        MBWinWait(win);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }

        for (coin = coins, i = 0; i < 100; i++, coin++) {
            coin->activeF = 1;
            coin->coinId = MBCoinObjCreate2();
            coin->time = -i;
            MBCoinMdlDispSet(coin->coinId, 0);
            MBCoinMdlRotSet(coin->coinId, 0.0f, MBRandMod(360), 0.0f);
            MBCoinMdlScaleSet(coin->coinId, 0.8f, 0.8f, 0.8f);
        }
        do {
            active = 0;
            for (coin = coins, i = 0; i < 100; i++, coin++) {
                if (!coin->activeF) {
                    continue;
                }
                if (coin->time < 0) {
                    coin->time++;
                    continue;
                }
                if (coin->time == 0) {
                    MBPlayerCoinAdd(playerNo, -1);
                    MBCoinMdlDispSet(coin->coinId, 1);
                }
                t = coin->time / 12.0f;
                coinPos.x = pos.x;
                coinPos.y = 68.0f + (100.0f + pos.y) + 100.0f * (2.0f * (1.0f - t));
                coinPos.z = pos.z - 400.0f;
                MBCoinMdlPosSetV(coin->coinId, &coinPos);
                if (++coin->time == 12U) {
                    coin->activeF = 0;
                    MBCoinCollectEffCreate(&coinPos);
                    MBCoinMdlDispSet(coin->coinId, 0);
                }
                active++;
            }
            HuPrcVSleep();
        } while (active != 0);

        MBPlayerRotateStart(playerNo, 0, 15);
        win = MBWinCreate(1, 0x140038, 8);
        MBWinWait(win);
        while (!MBPlayerRotateCheck(playerNo)) {
            HuPrcVSleep();
        }
        win = MBWinCreate(1, 0x140029, 8);
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
        MBWinPlayerDisable(win, -1);
        MBWinWait(win);
        MBSingleWin(playerNo);
    }
    MBAudFXPlay(0x364);
    win = MBWinCreate(1, 0x14002A, 8);
    MBWinWait(win);
    MBCameraMasuViewSet(-1, NULL, &W02_tollCamOffset, 1600.0f, -1.0f, 30);
    MBCameraMotionWait();
    win = MBWinCreate(1, 0x140033, 8);
    MBWinWait(win);
    MBMotionShiftSet(mdl, 4, 0.0f, 4.0f, 0);
    result = MBSaiExec(playerNo, (SAI_BLOCK_DATA *)&W02_tollSaiData, NULL, -1, NULL);
    sprintf(msg, lbl_1_data_630, W02_tollSaiCoin[result]);
    OSReport((char *)lbl_1_data_670, result);
    win = MBWinCreate(1, 0x140034, 8);
    MBWinInsertMesSet(win, (u32)msg, 0);
    MBWinWait(win);
    MBSaiNumKill(playerNo);
    num = W02_tollSaiCoin[result];
    MBCoinAddProcExec(0, playerNo, num, num, 0, 0, 1, 0);

    MBMotionShiftSet(mdl, 5, 0.0f, 4.0f, 0x40000001);
    fn_1_115B8(playerNo);
    MBModelAttrSet(fx->modelId, 0x40000002);
    MBMotionTimeSet(fx->modelId, 0.0f);
    fn_1_748(0, 0);
    MBCameraViewSet(playerNo, 2);
    MBWalkNumDispSet(playerNo, 1);
    MBTamagoEnableSet(1);
}


/* Control points of the masu path curve (lbl_1_data_2A0): 18 Vec3 entries. */
#define W02_CTRL_NUM ((s32)(sizeof(lbl_1_data_2A0) / sizeof(HuVecF)))

/* Walk-post event shared by fn_1_100D4 and fn_1_10B64: the camera frames the players and a
   particle model (fn_1_1498) swings in and drops in front of them; the players are sent to
   that model, then to the masu found by MBMasuMoveFlagFindPath, and the model is removed. */
void fn_1_115B8(int playerNo)
{
    f32 t;
    HuVecF pos38;
    s32 level;
    s32 k;
    s32 other;
    s16 players[3];
    f32 u;
    HuVecF pos[3];
    s32 i;
    HuVecF dir;
    s32 count;
    s16 masuId;
    HuVecF *tmp;
    s16 modelId;
    s32 sndId;

    other = (s16)MBPlayerOtherGet(playerNo);
    count = 0;
    players[count++] = playerNo;
    if (other != -171) {
        players[count++] = other;
    }
    players[count] = -1;

    MBCameraModelViewSet(MBPlayerModelGet(playerNo), (const HuVecF *)lbl_1_data_67C, NULL, 2000.0f, -1.0f, 30);
    MBCameraMotionWait();
    for (i = 0; i < count; i++) {
        MBPlayerRotateStart(players[i], 0, 15);
    }

    modelId = fn_1_1498(1);
    sndId = MBAudFXPlay(0x49A);
    for (i = 0; i < 120U; i++) {
        t = (f32)i / 119.0f;
        u = 1.0f - t;
        pos38.x = lbl_1_data_2A0[0] + 100.0f * (4.0f * (u * MBCosDeg(720.0f * t)));
        pos38.y = lbl_1_data_2A0[1] + 800.0f * u;
        pos38.z = 50.0f + (lbl_1_data_2A0[2] + 100.0f * (4.0f * (u * MBSinDeg(720.0f * t))));
        MBModelPosSetV(modelId, &pos38);
        HuPrcVSleep();
    }
    MBAudFXStop(sndId);

    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBPlayerPosFixCorner(masuId, players, pos);
    for (i = 0; i < count; i++) {
        GwPlayer[players[i]].masuIdNext = masuId;
    }

    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    if (other == -171) {
        MBPlayerCmdMoveToObjPush(playerNo, 5, 30, modelId, NULL);
    } else {
        MBPlayerCmdMoveToObjPush(playerNo, 5, 30, modelId, (char *)lbl_1_data_69C[0]);
        MBPlayerCmdMoveToObjPush(other, 5, 30, modelId, (char *)lbl_1_data_69C[1]);
    }
    MBPlayerCmdAngleSetPush(playerNo, 0.0f);
    MBPlayerCmdAngleSetPush(other, 0.0f);
    MBPlayerCmdWaitPush(playerNo, 0x114);
    MBPlayerCmdWaitPush(other, 0x114);
    MBPlayerCmdMoveToVPush(playerNo, 5, 30, &pos[0]);
    MBPlayerCmdMoveToVPush(other, 5, 30, &pos[1]);
    MBPlayerCmdAngleSetPush(playerNo, 0.0f);
    MBPlayerCmdAngleSetPush(other, 0.0f);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    HuPrcSleep(30);
    sndId = MBAudFXPlay(0x49A);

    for (i = 1; i < 300U; i++) {
        t = (f32)i / 299.0f;
        W02CurvePoint((HuVecF *)lbl_1_data_2A0, W02_CTRL_NUM, &pos38, t);
        MBModelPosSetV(modelId, &pos38);
        HuPrcVSleep();
    }

    PSVECSubtract((Vec *)&((HuVecF *)lbl_1_data_2A0)[17], (Vec *)&((HuVecF *)lbl_1_data_2A0)[16], (Vec *)&dir);
    PSVECNormalize((Vec *)&dir, (Vec *)&dir);
    for (i = 1; i < 60U; i++) {
        t = (f32)i / 59.0f;
        pos38.x = ((HuVecF *)lbl_1_data_2A0)[17].x + 100.0f * (20.0f * (t * dir.x));
        pos38.y = ((HuVecF *)lbl_1_data_2A0)[17].y + 100.0f * (20.0f * (t * dir.y)) + 100.0f * (4.0f * MBSinDeg(90.0f * t));
        pos38.z = ((HuVecF *)lbl_1_data_2A0)[17].z + 100.0f * (20.0f * (t * dir.z));
        MBModelPosSetV(modelId, &pos38);
        HuPrcVSleep();
    }
    MBAudFXStop(sndId);

    fn_1_1614(modelId);

    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    for (i = 0; i < count; i++) {
        GwPlayer[players[i]].masuId = masuId;
    }
}

#pragma dont_inline on
/* Creates the model pair (main model and particle model) and hides them. */
void fn_1_6BC(void)
{
    s16 *models = lbl_1_bss_888;

    memset(models, 0, 4);
    models[0] = MBModelCreate(0xF20035, (const int *)lbl_1_data_4B4, 0);
    MBModelLayerSet(models[0], 3);
    models[1] = fn_1_1498(0);
    MBModelLayerSet(models[1], 3);
    fn_1_748(0, 0);
}
#pragma dont_inline reset

/* Pre-turn hook: creates the motions of the current player and of the other player. */
int fn_1_1168(void)
{
    s32 playerNo = GwSystem.turnPlayerNo;
    s32 other = (s16)MBPlayerOtherGet(playerNo);

    lbl_1_bss_880[0] = MBPlayerMotionCreate(playerNo, 0xAA003A);
    if (other != -171) {
        lbl_1_bss_880[1] = MBPlayerMotionCreate(other, 0xAA003A);
    }
    return 0;
}

/* Starts the fire effects of the opening: the sparks restart and the rock model is shown. */
void fn_1_DC50(void)
{
    W02FIRE *fire = &lbl_1_bss_20C;
    MBEFFECT *eff;
    s16 effId;
    void *hook;
    MBEFFECT *effTmp;

    fire->unk0C = 1;
    fire->unk28 = 1.0f;
    MBEffectDispSet2(fire->effId[2], 0);
    effId = fire->effId[0];
    hook = Hu3DData[effId].hookData;
    effTmp = hook;
    eff = effTmp;
    eff->mode = 0;
    MBModelDispSet(fire->models[0], 1);
    MBModelDispSet(fire->models[1], 0);
}

const GXColor W02_color14B60 = { 0xFF, 0xFF, 0xFF, 0xFF };

/* Effect hook of the bridge sparkles: sparks start around the bridge, spin and rise, then fade in the second half. */
void fn_1_14B60(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    W02BRIDGE *bridge = eff->hookData;
    MBEFFECTDATA *data;
    HuVecF vec;
    f32 angle;
    f32 speed;
    f32 weight;
    s32 cnt;
    s32 i;

    if (eff->mode == 0) {
        eff->attr |= MB_EFFECT_ATTR_ROT3D;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            vec.x = 800.0f * W02_RANDF() - 400.0f;
            vec.y = 0.0f;
            vec.z = 450.0f * W02_RANDF() - 225.0f;
            PSMTXMultVec(bridge->mtx, &vec, &data->pos);
            angle = 360.0f * W02_RANDF();
            speed = 200.0f + 100.0f * (2.0f * W02_RANDF());
            data->vel.x = speed * MBCosDeg(angle);
            data->vel.y = 1000.0f + 100.0f * (10.0f * W02_RANDF());
            data->vel.z = speed * MBSinDeg(angle);
            data->rot.x = 360.0f * W02_RANDF();
            data->rot.y = 360.0f * W02_RANDF();
            data->rot.z = 360.0f * W02_RANDF();
            data->accel.x = 8.0f * W02_RANDF() - 4.0f;
            data->accel.y = 8.0f * W02_RANDF() - 4.0f;
            data->accel.z = 8.0f * W02_RANDF() - 4.0f;
            data->scale = 100.0f + 20.0f * W02_RANDF();
            data->color = W02_color14B60;
            data->time = 0;
            data->activeF = (s16)(60.0f + 30.0f * W02_RANDF());
        }
        eff->mode = 1;
    }
    cnt = 0;
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->time > data->activeF) {
            continue;
        }
        weight = (f32)data->time++ / (f32)data->activeF;
        data->vel.y += -163.33334f;
        data->pos.x += (1.0f / 60.0f) * data->vel.x;
        data->pos.y += (1.0f / 60.0f) * data->vel.y;
        data->pos.z += (1.0f / 60.0f) * data->vel.z;
        data->rot.x += data->accel.x;
        data->rot.y += data->accel.y;
        data->rot.z += data->accel.z;
        if (weight > 0.5f) {
            data->color.a = (u8)(255.0f * (2.0f - 2.0f * weight));
        }
        cnt++;
    }
    if (cnt == 0) {
        eff->mode = 0;
        MBEffectDispSet2(eff->modelId, 0);
    }
}

/* Applies the saved bridge state: shows the lit or broken bridge models and shows each changed bridge. */
void fn_1_152BC(void)
{
    W02BRIDGE *bridge;
    s32 k;
    s32 i;
    W02BRIDGE *b;
    s32 j;
    s16 win;
    u8 bits;
    HuVecF pos;

    if (((W02SAVE *)lbl_1_bss_8B0)->bridgeBits == 0) {
        return;
    }
    bits = ((W02SAVE *)lbl_1_bss_8B0)->bridgeBits;
    ((W02SAVE *)lbl_1_bss_8B0)->bridgeBits = 0;
    bridge = lbl_1_bss_4;
    for (i = 0; i < 3; i++, bridge++) {
        if ((((W02SAVE *)lbl_1_bss_8B0)->bridgeBits & (1 << i)) == 0) {
            MBModelDispSet(bridge->models[0], 1);
            MBModelDispSet(bridge->models[2], 0);
            MBModelHookSet(lbl_1_bss_88E.map, (char *)lbl_1_data_708[i], bridge->models[0]);
            for (k = 0; k < 2; k++) {
                MBMasuFlowerSkipSet(bridge->masuId[k], 1);
            }
            MBMasuMoveFlagReset(bridge->masuId[0], 0x2000);
        } else {
            MBModelDispSet(bridge->models[0], 0);
            MBModelDispSet(bridge->models[2], 1);
            MBModelHookSet(lbl_1_bss_88E.map, (char *)lbl_1_data_708[i], bridge->models[2]);
            for (k = 0; k < 2; k++) {
                MBMasuFlowerSkipSet(bridge->masuId[k], 0);
            }
            MBMasuMoveFlagSet(bridge->masuId[0], 0x2000);
        }
        MBModelDispSet(bridge->models[1], 0);
    }
    win = MBWinCreate(1, 0x140024, -1);
    MBWinPlayerDisable(win, -1);
    for (j = 0; j < 3; j++) {
        if (bits & (1 << j)) {
            if (MBWipeSpecialStatGet() == 0) {
                MBWipeFadeOut();
            }
            b = &lbl_1_bss_4[j];
            pos.x = b->mtx[0][3];
            pos.y = b->mtx[1][3];
            pos.z = b->mtx[2][3];
            MBCameraPosViewSet(
                &pos,
                MBCameraPlayerViewAngleGet(2),
                NULL,
                4000.0f,
                -1.0f,
                -1
            );
            MBCameraMotionWait();
            MBWipeFadeIn();
        }
    }
    MBWinWait(win);
    MBWipeFadeOut();
}

/* Raises bridge bridgeNo: its hook model and effect are shown and the two bridge processes
   (fn_1_14370, fn_1_147E8) start with the bridge as their work; every player gets a vibration. */
void fn_1_14234(int bridgeNo)
{
    W02BRIDGE *bridge = &lbl_1_bss_4[bridgeNo];
    s32 i;
    HUPROCESS *proc = HuPrcCurrentGet();
    HUPROCESS *raiseProc;
    HUPROCESS *moveProc;

    MBModelDispSet(bridge->models[0], 0);
    MBMotionTimeSet(bridge->models[1], 0.0f);
    MBModelDispSet(bridge->models[1], 1);
    MBModelHookSet(lbl_1_bss_88E.map, lbl_1_data_708[bridgeNo], bridge->models[1]);
    Hu3DModelAttrReset(bridge->effId, 1);
    moveProc = HuPrcChildCreate(fn_1_14370, proc->prio, 0x4000, 0, MBMainProc);
    moveProc->property = bridge;
    raiseProc = HuPrcChildCreate(fn_1_147E8, proc->prio, 0x4000, 0, MBMainProc);
    raiseProc->property = bridge;
    MBAudFXPlay(0x49B);
    for (i = 0; i < MBPlayerNum; i++) {
        omVibrate(i, 0x14, 4, 4);
    }
}

/* Bridge process: walks the players on the bridge masus onto the link masus, turns them, then hands control back. */
void fn_1_14370(void)
{
    W02BRIDGE *bridge;
    W02WALKER walker[8];
    W02WALKER *w;
    s16 linkTbl[MASU_LINK_MAX];
    HuVecF pos;
    s32 count;
    s32 i;
    s32 k;
    f32 t;

    bridge = HuPrcCurrentGet()->property;
    w = walker;
    for (i = 0; i < MBPlayerNum; i++) {
        if (GwPlayer[i].masuId == bridge->masuId[0]) {
            w->playerNo = i;
            MBMasuLinkSrcGet(bridge->masuId[0], linkTbl);
            w->linkNo = linkTbl[0];
            w++;
        } else if (GwPlayer[i].masuId == bridge->masuId[1]) {
            w->playerNo = i;
            w->linkNo = MBMasuLinkGet(bridge->masuId[1], 0);
            w++;
        }
    }
    count = w - walker;
    if (count == 0) {
        HuPrcEnd();
    }
    for (w = walker, i = 0; i < count; i++, w++) {
        MBPlayerPosFixSnapSet(w->playerNo, 0);
        MBPlayerPosGet(w->playerNo, &w->pos);
        GwPlayer[w->playerNo].masuIdNext = w->linkNo;
        MBMasuPosGet(w->linkNo, &w->masuPos);
        PSVECSubtract(&w->masuPos, &w->pos, &w->dir);
        w->angle = 180.0 * (atan2(w->dir.x, w->dir.z) / 3.141592653589793);
        for (k = 0; k < 2; k++) {
            w->motId[k] = MBPlayerMotionCreate(w->playerNo, lbl_1_data_714[k]);
        }
        MBPlayerMotionShiftSet(w->playerNo, w->motId[0], 0.0f, 4.0f, 0);
    }
    for (i = 0; i <= 30U; i++) {
        t = (f32)i / 30.0f;
        for (w = walker, k = 0; k < count; k++, w++) {
            pos.x = w->pos.x + t * w->dir.x;
            pos.y = w->pos.y + t * w->dir.y + 100.0f * (2.0f * MBSinDeg(180.0f * t));
            pos.z = w->pos.z + t * w->dir.z;
            MBPlayerPosSetV(w->playerNo, &pos);
            MBPlayerRotYSet(w->playerNo, t * w->angle);
        }
        HuPrcVSleep();
    }
    for (w = walker, i = 0; i < count; i++, w++) {
        MBPlayerMotionShiftSet(w->playerNo, w->motId[1], 0.0f, 4.0f, 0);
    }
    for (i = 0; i <= 30U; i++) {
        t = (f32)i / 30.0f;
        for (w = walker, k = 0; k < count; k++, w++) {
            MBPlayerRotYSet(w->playerNo, (1.0f - t) * w->angle);
        }
        HuPrcVSleep();
    }
    for (w = walker, i = 0; i < count; i++, w++) {
        MBPlayerMotionSet(w->playerNo, 1, 0x40000001);
        MBPlayerRotYSet(w->playerNo, 0.0f);
        GwPlayer[w->playerNo].masuId = w->linkNo;
        MBPlayerPosFixSnapSet(w->playerNo, 1);
        for (k = 0; k < 2; k++) {
            MBPlayerMotionKill(w->playerNo, w->motId[k]);
        }
    }
    HuPrcEnd();
}

/* Bridge process: raises both bridge masus (tips swing with random spin), holds them, then puts them back down. */
void fn_1_147E8(void)
{
    W02BRIDGE *bridge;
    W02SPAN span[2];
    HuVecF origPos[2];
    HuVecF origRot[2];
    W02SPAN *sp;
    s32 i;
    s32 k;

    bridge = HuPrcCurrentGet()->property;
    sp = span;
    for (i = 0; i < 2; i++, sp++) {
        sp->vel.x = sp->vel.y = sp->vel.z = 0.0f;
        MBMasuPosGet(bridge->masuId[i], &sp->pos);
        MBMasuRotGet(bridge->masuId[i], &sp->rot);
        origPos[i] = sp->pos;
        origRot[i] = sp->rot;
        sp->spin.x = 8.0f * W02_RANDF() - 4.0f;
        sp->spin.y = 8.0f * W02_RANDF() - 4.0f;
        sp->spin.z = 8.0f * W02_RANDF() - 4.0f;
    }
    for (i = 0; i < 60U; i++) {
        sp = span;
        for (k = 0; k < 2; k++, sp++) {
            sp->vel.y += -163.33334f;
            sp->pos.x += (1.0f / 60.0f) * sp->vel.x;
            sp->pos.y += (1.0f / 60.0f) * sp->vel.y;
            sp->pos.z += (1.0f / 60.0f) * sp->vel.z;
            sp->rot.x += sp->spin.x;
            sp->rot.y += sp->spin.y;
            sp->rot.z += sp->spin.z;
            MBMasuPosSetV(bridge->masuId[k], &sp->pos);
            MBMasuRotSetV(bridge->masuId[k], &sp->rot);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        MBMasuFlowerSkipSet(bridge->masuId[i], 0);
        MBMasuCapsuleSet(bridge->masuId[i], -1);
        MBMasuPosSetV(bridge->masuId[i], &origPos[i]);
        MBMasuRotSetV(bridge->masuId[i], &origRot[i]);
    }
    HuPrcEnd();
}

const HuVecF W02_camRotZero = { 0.0f, 0.0f, 0.0f };
const HuVecF W02_camOffset = { 0.0f, 100.0f, 100.0f };
const HuVecF W02_camRotLeft = { -15.0f, 0.0f, 0.0f };

/* Koopa time event (lbl_1_data_480): the Koopa walks onto the masu, a random bridge breaks or opens and the camera follows it. */
void fn_1_156C4(void)
{
    s16 modelId;
    s16 masuId;
    s16 winId;
    HuVecF pos;
    HuVecF vec;
    s32 idx;
    s32 i;
    f32 t;

    if (MBWipeSpecialStatGet() == 0) {
        MBWipeSpecialCreate(1, 9, 1);
    }
    MBStatusDispForceSetAll(0);
    modelId = fn_1_15548();
    masuId = MBMasuFlagFindPath(-1, 0x10000);
    MBMasuPosGet(masuId, &pos);
    MBModelPosSetV(modelId, &pos);
    MBMotionSet(modelId, 1, 0x40000001);
    MBCameraMasuViewSet(masuId, &W02_camRotZero, &W02_camOffset, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(modelId, 6, 0.0f, 8.0f, 0);
    winId = MBWinCreate(1, 0x140020, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionShiftSet(modelId, 4, 0.0f, 8.0f, 0x40000001);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    winId = MBWinCreate(1, 0x140021, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBModelAttrReset(modelId, 0x40000001);
    while (!MBMotionEndCheck(modelId)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet(modelId, 8, 0.0f, 8.0f, 0);
    HuPrcSleep(20);
    MBAudFXPlay(0x49C);
    for (i = 0; i <= 30U; i++) {
        t = (f32)i / 30.0f;
        MBModelPosSet(modelId, pos.x, pos.y + 100.0f * (10.0f * MBSinDeg(90.0f * t)), pos.z);
        HuPrcVSleep();
    }
    MBWipeFadeOut();
    idx = MBRandMod(3);
    fn_1_14084(idx, &vec);
    MBCameraPosViewSet(&vec, &W02_camRotLeft, NULL, 2500.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    for (i = 0; i <= 60U; i++) {
        t = (f32)i / 60.0f;
        if (i == 30U) {
            MBCameraQuakeSet(6, 500.0f);
            fn_1_14234(idx);
        }
        MBModelPosSet(modelId, vec.x, vec.y + 100.0f * (25.0f * MBCosDeg(90.0f * t)) - 1500.0f, vec.z);
        MBModelRotSet(modelId, 180.0f, 1440.0f * t, 0.0f);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBWipeFadeOut();
    MBModelPosSetV(modelId, &pos);
    MBModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
    MBMotionSet(modelId, 4, 0x40000001);
    MBCameraMasuViewSet(masuId, &W02_camRotZero, &W02_camOffset, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    MBAudFXPlay(0x34D);
    winId = MBWinCreate(1, 0x140022, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeFadeOut();
    MBCameraPosViewSet(&vec, MBCameraPlayerViewAngleGet(2), NULL, 4000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBModelKill(modelId);
    ((W02SAVE *)lbl_1_bss_8B0)->bridgeBits |= 1 << idx;
    fn_1_140C0();
    MBWipeFadeIn();
    winId = MBWinCreate(1, 0x140023, -1);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    HuDataDirClose(0xF20000);
}

const HuVecF W02_camRotBack = { -35.0f, 0.0f, 0.0f };

/* Koopa time event 2 (lbl_1_data_480): the Koopa walks to the two masus of the bridge, the players there turn and the camera follows. */
void fn_1_15F10(void)
{
    s16 modelId;
    s16 masuId;
    s16 winId;
    s32 players[8];
    s16 masuTbl[8];
    s32 nPlayers;
    HuVecF pos;
    HuVecF savePos;
    HuVecF masuPos;
    HuVecF dir;
    f32 angle;
    f32 t;
    s32 i;
    s32 j;
    s32 p;
    s32 n;

    if (MBWipeSpecialStatGet() == 0) {
        MBWipeSpecialCreate(1, 9, 1);
    }
    MBStatusDispForceSetAll(0);
    modelId = fn_1_15548();
    masuId = MBMasuFlagFindPath(-1, 0x10000);
    MBMasuPosGet(masuId, &pos);
    MBModelPosSetV(modelId, &pos);
    MBMotionSet(modelId, 1, 0x40000001);
    MBCameraMasuViewSet(masuId, &W02_camRotZero, &W02_camOffset, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34F);
    MBMotionShiftSet(modelId, 6, 0.0f, 8.0f, 0);
    winId = MBWinCreate(1, 0x140020, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXDelaySet(30);
    MBAudFXPlay(0x34D);
    MBMotionShiftSet(modelId, 4, 0.0f, 8.0f, 0x40000001);
    winId = MBWinCreate(1, 0x140025, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBModelAttrReset(modelId, 0x40000001);
    while (!MBMotionEndCheck(modelId)) {
        HuPrcVSleep();
    }
    n = 0;
    for (j = 0; j < 1; j++) {
        masuTbl[n++] = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(j + 2, 0x180000), 0x180000);
    }
    masuTbl[n++] = MBMasuMoveFlagFindPath(-1, 0x8000);
    savePos = pos;
    for (j = 0; j < 2; j++) {
        MBMasuPosGet(masuTbl[j], &masuPos);
        PSVECSubtract(&masuPos, &savePos, &dir);
        angle = 180.0 * (atan2(dir.x, dir.z) / 3.141592653589793);
        HuPrcSleep(12);
        MBMotionShiftSet(modelId, 8, 0.0f, 8.0f, 0);
        HuPrcSleep(20);
        MBAudFXPlay(0x49C);
        for (i = 0; i < 30U; i++) {
            t = (f32)i / 29.0f;
            MBModelPosSet(modelId, savePos.x, savePos.y + 100.0f * (10.0f * MBSinDeg(90.0f * t)), savePos.z);
            HuPrcVSleep();
        }
        MBWipeFadeOut();
        MBModelRotYSet(modelId, angle);
        savePos = masuPos;
        nPlayers = 0;
        for (i = 0; i < MBPlayerNum; i++) {
            if (GwPlayer[i].masuId == masuTbl[j]) {
                players[nPlayers++] = i;
            }
        }
        for (i = 0; i < nPlayers; i++) {
            MBPlayerCommonMotionCreate(players[i], 0xE);
            MBPlayerMotionSet(players[i], 0xE, 0);
            MBPlayerMotionTimeSet(players[i], 0.0f);
            MBPlayerMotionSpeedSet(players[i], 0.0f);
            MBPlayerMotionStartEndSet(players[i], 0.0f, 40.0f);
        }
        MBCameraPosViewSet(&savePos, &W02_camRotBack, NULL, 2000.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBMotionSet(modelId, 1, 0x40000001);
        MBWipeFadeIn();
        for (i = 0; i < 30U; i++) {
            t = (f32)i / 29.0f;
            if (i == 4U) {
                MBMotionShiftSet(modelId, 9, 0.0f, 8.0f, 0);
            }
            if (i == 20U) {
                for (p = 0; p < nPlayers; p++) {
                    MBPlayerMotionSpeedSet(players[p], 1.0f);
                }
            }
            MBModelPosSet(modelId, savePos.x, savePos.y + 100.0f * (10.0f * MBCosDeg(90.0f * t)), savePos.z);
            HuPrcVSleep();
        }
        MBAudFXPlay(0x49D);
        for (j = 0; j < MBPlayerNum; j++) {
            omVibrate(j, 0x14, 4, 4);
        }
        MBCameraQuakeSet(30, 500.0f);
        HuPrcSleep(42);
    }
    MBWipeFadeOut();
    MBModelDispSet(modelId, 0);
    for (j = 0; j < nPlayers; j++) {
        MBPlayerMotionSet(players[j], 1, 0x40000001);
    }
    fn_1_16708();
    MBModelDispSet(modelId, 1);
    MBModelPosSetV(modelId, &pos);
    MBModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
    MBMotionSet(modelId, 4, 0x40000001);
    MBCameraMasuViewSet(masuId, &W02_camRotZero, &W02_camOffset, 900.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x34D);
    winId = MBWinCreate(1, 0x140026, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    MBModelKill(modelId);
    HuDataDirClose(0xF20000);
}

/* Koopa time event 2, part 2: each player on a masu with a next link walks over to it while the camera warps to them. */
void fn_1_16708(void)
{
    s32 p;
    s32 f;
    s16 masuId;
    f32 t;
    s16 linkTbl[8];
    s16 mot[2];
    HuVecF startPos;
    HuVecF tmpPos;
    HuVecF pos;
    HuVecF dir;

    MBMasuLayerSet(1);
    for (p = 0; p < MBPlayerNum; p++) {
        masuId = GwPlayer[p].masuId;
        if (MBMasuLinkNumGet(masuId) != 0) {
            linkTbl[p] = MBMasuLinkGet(masuId, 0);
        } else {
            linkTbl[p] = 0;
        }
    }
    MBMasuLayerSet(0);
    for (p = 0; p < MBPlayerNum; p++) {
        if (linkTbl[p] == 0) {
            continue;
        }
        mot[0] = MBPlayerMotionCreate(p, 0xB00011);
        mot[1] = MBPlayerMotionCreate(p, 0xB00012);
        MBCameraViewWarp(p, 2);
        MBCameraQuakeSet(30, 500.0f);
        MBWipeDissolveFadeIn();
        MBPlayerMotionShiftSet(p, mot[0], 0.0f, 4.0f, 0);
        MBPlayerPosGet(p, &startPos);
        GwPlayer[p].masuIdNext = linkTbl[p];
        MBPlayerPosFixPosGet(p, linkTbl[p], 0, 0, &tmpPos);
        PSVECSubtract(&tmpPos, &startPos, &dir);
        MBPlayerRotYSet(p, 180.0 * (atan2(dir.x, dir.z) / 3.141592653589793));
        MBPlayerPosFixSnapSet(p, 0);
        HuPrcVSleep();
        for (f = 0; f < 48U; f++) {
            t = (f32)f / 47.0f;
            pos.x = startPos.x + t * (tmpPos.x - startPos.x);
            pos.y = startPos.y + t * (tmpPos.y - startPos.y) + 100.0f * (7.5f * MBSinDeg(180.0f * t));
            pos.z = startPos.z + t * (tmpPos.z - startPos.z);
            MBPlayerPosSetV(p, &pos);
            HuPrcVSleep();
        }
        CharFXPlay(GwPlayer[p].charNo, 0xBD);
        omVibrate(p, 0x14, 7, 3);
        MBPlayerMotionShiftSet(p, mot[1], 0.0f, 4.0f, 0);
        HuPrcSleep(30);
        MBWipeDissolveFadeOut();
        MBPlayerRotYSet(p, 0.0f);
        MBPlayerMotionSet(p, 1, 0x40000001);
        MBPlayerPosFixSnapSet(p, 1);
        MBPlayerMotionKill(p, mot[0]);
        MBPlayerMotionKill(p, mot[1]);
        GwPlayer[p].masuId = linkTbl[p];
    }
}

/* Motion process: plays a sound each time the motion time passes one of the stage times. */
void fn_1_1F8C(void)
{
    s32 idx;
    s32 j;
    W02MOTWORK *work;
    s32 seNo;
    f32 t;

    work = HuPrcCurrentGet()->property;
    t = MBMotionTimeGet(work->modelId) - 5.0f;
    idx = 0;
    for (idx = 0; W02_stageTime[idx] < t; idx++) {
    }
    while (1) {
        t = MBMotionTimeGet(work->modelId) - 5.0f;
        for (j = 0; W02_stageTime[j] < t; j++) {
        }
        if (j != idx) {
            seNo = MBAudFXPlay(0x48D);
            idx = j;
        }
        HuPrcVSleep();
    }
}

/* Motion process: waits for the motion to reach its stage time while slowing down, then stops it. */
void fn_1_1CA0(void)
{
    HUPROCESS *cur = HuPrcCurrentGet();
    W02MOTWORK *work = &lbl_1_bss_854;
    s32 i;
    f32 rem;
    f32 maxTime;
    f32 target;
    f32 dist;

    maxTime = MBMotionMaxTimeGet(work->modelId);
    target = W02_stageTime[work->motNo];
    dist = work->curSpeed * work->curSpeed / (2.0f * work->speed);
    rem = fmod(target - dist - MBMotionTimeGet(work->modelId), maxTime);
    if (rem < 0.0f) {
        rem += maxTime;
    }
    for (i = 0; i < (s32)rem; i++) {
        HuPrcVSleep();
    }
    while (work->curSpeed >= 0.0f) {
        MBMotionSpeedSet(work->modelId, work->curSpeed);
        HuPrcVSleep();
        work->curSpeed -= work->speed;
    }
    HuPrcKill(work->proc);
    MBMotionTimeSet(work->modelId, target);
    MBModelAttrSet(work->modelId, 0x40000002);
    work->state = 1;
    HuPrcEnd();
}


const Vec W02_masuViewRot = { -20.0f, 0.0f, 0.0f };
const Vec W02_masuViewOfs = { 0.0f, 300.0f, -200.0f };
const Vec W02_rockOfs[2] = { { -400.0f, 150.0f, -400.0f }, { 500.0f, 250.0f, -200.0f } };
const s32 W02_stageNum[4] = { 10, 20, 30, 40 };

/* Starts the motion ramp of bss_854: a child process (fn_1_1F8C) takes the work, the model's
 * motion attribute is reset, and the motion speed rises by rate per frame until it reaches 1. */
/* Space event (flags 0x60000): camera on the hooked rock point, both players turn to it, the rock model rises and sinks, the player is carried over to it. */
static inline void W02RockCoinAdd(int playerNo)
{
    s32 coin = MBRandMod(10) + 1;
    s32 grp = W02PlayerGrpGet(playerNo);

    MBCoinAddExec(0, grp, coin, 1, 1, 0, 1, 1, 1, 1);
}

void W02RockEvent(int playerNo, s16 id)
{
    s32 stageNum;
    s32 prevStage;
    s32 flag;
    HUPROCESS *cur;
    W02ROCKPT *ent;
    Vec masuPos;
    Vec rockPos;
    Vec outPos;
    Vec plPos;
    Vec diff;
    char buf[16];
    f32 t;
    s16 helpWin;
    f32 ang;
    f32 zoom;
    s32 idx;
    s32 i;
    s32 timeout;
    s32 other;
    s16 motId;
    s16 m0;
    s16 win;

    cur = HuPrcCurrentGet();
    ent = lbl_1_bss_23C;
    for (i = 0; i < 2; i++, ent++) {
        if (id == ent->masuId) {
            break;
        }
    }
    idx = i;
    if (idx == 0) {
        zoom = 2400.0f;
    } else {
        zoom = 3000.0f;
    }
    MBCameraMasuViewSet(id, &W02_masuViewRot, &W02_masuViewOfs, zoom, -1.0f, 30);
    MBCameraMotionWait();
    MBStatusDispSetAll(0);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBMasuPosGet(id, &masuPos);
    PSVECSubtract(&ent->pos, &masuPos, &diff);
    other = MBPlayerOtherGet(playerNo);
    ang = (f32)(180.0 * (atan2(diff.x, diff.z) / M_PI));
    MBPlayerRotateStart(playerNo, (s16)ang, 15);
    if (other != -171) {
        MBPlayerRotateStart(other, (s16)ang, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    motId = MBPlayerMotionCreate(playerNo, 0xAA003B);
    m0 = lbl_1_bss_888[0];
    fn_1_748(TRUE, TRUE);
    MBMotionSet(m0, 1, 0x40000001);
    MBModelRotYSet(m0, (f32)(180.0 * (atan2(-W02_rockOfs[idx].x, -W02_rockOfs[idx].z) / M_PI)));
    PSVECAdd(&masuPos, &W02_rockOfs[idx], &rockPos);
    fn_1_794(m0, &rockPos);
    MBMotionShiftSet(m0, 3, 0.0f, 4.0f, 0x40000001);
    MBAudFXPlay(0x362);
    win = MBWinCreate(1, 0x140012, 8);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBWinInsertMesSet(win, MBPlayerTagNameMesGet(W02PlayerGrpGet(playerNo)), 0);
    }
    MBWinWait(win);
    win = MBWinCreate(1, 0x140013, 8);
    MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    MBWinWait(win);
    prevStage = ((W02SAVE *)lbl_1_bss_8B0)->stage;
    fn_1_1B24(0.01f);
    helpWin = MBWinCreateHelp(0x140014);
    MBWinPadStkInsertMesSet(helpWin, 0, 0);
    timeout = MBRandMod(30) + 30;
    do {
        if (GwPlayer[playerNo].comF) {
            flag = 0;
            if (timeout == 0) {
                flag = 1;
            }
        } else {
            flag = (MBPadBtnDown(playerNo) & PAD_BUTTON_A) != 0;
        }
        if (timeout != 0) {
            timeout--;
        }
        ((W02SAVE *)lbl_1_bss_8B0)->stage = MBRandMod(4);
        HuPrcVSleep();
    } while (!flag);
    MBWinKill(helpWin);
    MBPlayerMotionShiftSet(playerNo, motId, 0.0f, 4.0f, 0);
    MBPlayerPosGet(playerNo, &plPos);
    for (i = 0; (u32)i < 24; i++) {
        t = i / 23.0f;
        outPos.x = plPos.x + t * (ent->pos.x - plPos.x);
        outPos.y = plPos.y + t * (ent->pos.y - plPos.y) + 100.0f * (1.5f * MBSinDeg(180.0f * t));
        outPos.z = plPos.z + t * (ent->pos.z - plPos.z);
        MBPlayerPosSetV(playerNo, &outPos);
        HuPrcVSleep();
    }
    MBCameraQuakeSet(30, 200.0f);
    fn_1_1C28(((W02SAVE *)lbl_1_bss_8B0)->stage, 0.01f);
    MBModelAttrReset(ent->modelId, 0x40000002);
    MBAudFXPlay(0x48E);
    omVibrate(playerNo, 0x14, 4, 4);
    for (i = 0; (u32)i < 30; i++) {
        t = 1.0f - i / 29.0f;
        if (i == 24U) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 2.0f, 0);
        }
        outPos.x = plPos.x + t * (ent->pos.x - plPos.x);
        outPos.y = plPos.y + t * (ent->pos.y - plPos.y) + 100.0f * (3.0f * MBSinDeg(180.0f * t));
        outPos.z = plPos.z + t * (ent->pos.z - plPos.z);
        MBPlayerPosSetV(playerNo, &outPos);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    while (lbl_1_bss_854.state == 0) {
        HuPrcVSleep();
    }
    stageNum = W02_stageNum[((W02SAVE *)lbl_1_bss_8B0)->stage];
    sprintf(buf, lbl_1_data_630, stageNum);
    MBMotionShiftSet(m0, 4, 0.0f, 4.0f, 0);
    MBAudFXPlay(0x363);
    win = MBWinCreate(1, 0x140015, 8);
    MBWinInsertMesSet(win, (u32)buf, 0);
    MBWinWait(win);
    MBMotionShiftSet(m0, 3, 0.0f, 4.0f, 0x40000001);
    if (((W02SAVE *)lbl_1_bss_8B0)->stage == prevStage) {
        win = MBWinCreate(1, 0x140016, 8);
        MBWinWait(win);
    }
    win = MBWinCreate(1, 0x140017, 8);
    MBWinWait(win);
    MBPlayerRotateStart(playerNo, 0, 15);
    if (other != -171) {
        MBPlayerRotateStart(other, 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    W02RockCoinAdd(playerNo);
    MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
    CharFXPlay(GwPlayer[playerNo].charNo, 0x1FD);
    if (other != -171) {
        MBPlayerMotionShiftSet(other, 9, 0.0f, 8.0f, 0);
        CharFXPlay(GwPlayer[other].charNo, 0x1FD);
    }
    HuPrcSleep(30);
    MBMotionShiftSet(m0, 5, 0.0f, 4.0f, 0x40000001);
    fn_1_8D4(m0, &rockPos);
    fn_1_748(FALSE, FALSE);
    MBPlayerMotionKill(playerNo, motId);
    MBMotionTimeSet(ent->modelId, 0.0f);
    MBModelAttrSet(ent->modelId, 0x40000002);
}

/* Approximately normal random number in 0..1 (mean of 12 uniform samples). */
static inline f32 W02RandGauss(void)
{
    return (W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF()
               + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF())
        / 12.0f;
}

static const f32 W02PickBase[4] = {0.3f, 0.5f, 0.7f, 0.9f};

static inline f32 W02RandRate(s32 index)
{
    f32 v;

    v = W02PickBase[index] + (W02RandGauss() - 0.5f);
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}

const s32 W02_jumpMotTbl[2] = { 0xAA0089, 0xAA008B };

/* Space event for flag 0x4000000: the player (and COM partner) walk to the linked masu, the
 * camera turns, then a press-to-move fire game runs and W02JumpEvent shows the result. */
void W02FireEvent(int playerNo, s16 id)
{
    W02FIRE *fire = &lbl_1_bss_20C;
    W02FIREPL *ent = lbl_1_bss_1B4;
    static const Vec camRot = { -10.0f, 0.0f, 0.0f };
    static const Vec camOff = { -400.0f, 300.0f, 0.0f };
    static const Vec lostRot = { -30.0f, 0.0f, 0.0f };
    static const f32 tblThr[4] = { 0.12f, 0.15f, 0.17f, 0.19f };
    static const s32 tblPartyMode[3] = { 10, 80, 100 };
    static const s32 tblStoryMode[2] = { 80, 100 };
    static const s32 motDataTbl[2] = { 0xAA0082, 0xAA0083 };
    Vec jumpB;
    Vec jumpA;
    Vec pos2;
    Vec pos1;
    Vec pos3;
    Vec dir;
    Vec norm;
    Mtx tmp;
    Mtx mtxs[2];
    s16 players[4];
    s32 other;
    s32 total;
    s16 next;
    s16 win;
    s16 helpWin;
    GMESID gmes;
    s32 count;
    s32 i;
    s32 k;
    s16 link;
    s32 rnd;
    s32 countdown;
    s32 avgDif;
    s32 motTime;
    s32 sfx;
    s32 limit;
    s32 press;
    s32 pressed;
    s32 grp;
    f32 t;

    count = 0;
    players[count++] = playerNo;
    other = MBPlayerOtherGet(playerNo);
    if (other != -171) {
        players[count++] = other;
    }
    MBStatusDispSetAll(0);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    sfx = -1;
    MBMasuPosGet(id, &pos1);
    link = MBMasuMoveFlagFindLink(id, 0x2000);
    MBMasuPosGet(link, &pos2);
    PSVECSubtract(&pos2, &pos1, &dir);
    next = MBMasuLinkGet(link, 0);
    MBMasuPosGet(next, &pos3);
    for (i = 0; i < count; i++) {
        GwPlayer[players[i]].masuTarget = link;
    }
    PSVECNormalize(&dir, &norm);
    if (count == 1) {
        jumpA = pos2;
    } else {
        jumpA.x = 60.000004f + pos2.x;
        jumpA.y = pos2.y;
        jumpA.z = pos2.z - 60.000004f;
        jumpB.x = pos2.x - 60.000004f;
        jumpB.y = pos2.y;
        jumpB.z = 60.000004f + pos2.z;
    }
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 0x18);
    MBPlayerCmdMoveToVPush(playerNo, 5, 0x18, &jumpA);
    MBPlayerCmdMoveToVPush(other, 5, 0x18, &jumpB);
    MBPlayerCmdWaitPush(playerNo, 0x18);
    MBPlayerCmdWaitPush(other, 0x18);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    MBCameraPosViewSet(&pos2, &camRot, &camOff, 3500.0f, -1.0f, 0x30);
    MBCameraMotionWait();
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x140018, 0);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
    } else {
        grp = GwPlayer[playerNo].grp;
        MBWinInsertMesSet(win, MBPlayerTagNameMesGet(grp), 0);
    }
    MBWinWait(win);
    win = MBWinCreate(1, 0x140019, 0);
    MBWinWait(win);
    memset(lbl_1_bss_1B4, 0, sizeof(lbl_1_bss_1B4));
    ent = lbl_1_bss_1B4;
    for (i = 0; i < count; i++, ent++) {
        ent->playerNo = players[i];
        ent->progress = 1.0f;
        ent->timer = 0;
        ent->phase = 0;
        for (k = 0; k < 2; k++) {
            ent->motIds[k] = MBPlayerMotionCreate(ent->playerNo, motDataTbl[k]);
        }
        ent->motReq = ent->motCur = ent->motIds[0];
        ent->hookName = CharModelItemHookGet(GwPlayer[ent->playerNo].charNo, 0x10, 0);
        motTime = (s32)MBPlayerMotionTimeGet(ent->playerNo);
        MBPlayerMotionSet(ent->playerNo, ent->motIds[0], 0);
        MBPlayerMotionTimeSet(ent->playerNo, MBPlayerMotionMaxTimeGet(ent->playerNo));
        Hu3DMotionCalc(MBPlayerModelIDGet(ent->playerNo));
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(ent->playerNo)), ent->hookName, mtxs[i]);
        MBPlayerMotionSet(ent->playerNo, 1, 0x40000001);
        MBPlayerMotionTimeSet(ent->playerNo, (f32)motTime);
        Hu3DMotionCalc(MBPlayerModelIDGet(ent->playerNo));
        MBMotionClusterSpeedSet(fire->models2[i], 0, 0.0f);
        MBModelDispSet(fire->models2[i], 1);
    }
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        MBWipeFadeOut();
        avgDif = 0;
        ent = lbl_1_bss_1B4;
        for (i = 0; i < count; i++, ent++) {
            avgDif += GwPlayer[ent->playerNo].comDif;
        }
        avgDif /= count;
        fire->unk0C = !(W02_RANDF() < 0.1f + W02RandRate(avgDif));
        if (fire->unk0C == 0) {
            MBEffectDispSet2(fire->effId[2], 1);
            *(s16 *)W02EffWorkGet(fire->effId[2]) = 0;
        }
        HuPrcSleep(30);
    } else {
        ent = lbl_1_bss_1B4;
        for (i = 0; i < count; i++, ent++) {
            MBPlayerMotionShiftSet(ent->playerNo, ent->motIds[0], 0.0f, 30.0f, 0x40000001);
        }
        for (i = 0; (u32)i < 30; i++) {
            t = (f32)i / 29.0f;
            ent = lbl_1_bss_1B4;
            for (k = 0; k < count; k++, ent++) {
                PSMTXCopy(mtxs[k], tmp);
                tmp[0][3] = mtxs[k][0][3] + 100.0f * (6.0f * (1.0f - t));
                tmp[1][3] = mtxs[k][1][3] + 100.0f * (8.0f * MBCosDeg(90.0f * t));
                tmp[2][3] = mtxs[k][2][3];
                MBModelMtxSet(fire->models2[k], tmp);
            }
            HuPrcVSleep();
        }
        PSMTXIdentity(tmp);
        ent = lbl_1_bss_1B4;
        for (i = 0; i < count; i++, ent++) {
            MBModelMtxSet(fire->models2[i], tmp);
            MBModelHookSet(MBPlayerModelGet(ent->playerNo), ent->hookName, fire->models2[i]);
        }
        gmes = GMesCreate(1, 10, -1, -1);
        HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
        helpWin = MBWinCreateHelp(0x14001C);
        MBWinPadStkInsertMesSet(helpWin, 3, 0);
        countdown = 600;
        limit = MBRandMod(10) + 60;
        MBEffectDispSet2(fire->effId[1], 1);
        *(s16 *)W02EffWorkGet(fire->effId[1]) = 0;
        for (i = 0; i <= 660.0f; i++) {
            total = 0;
            pressed = 0;
            ent = lbl_1_bss_1B4;
            for (k = 0; k < count; k++, ent++) {
                if (countdown >= 0) {
                    if (GwPlayer[ent->playerNo].comF) {
                        press = W02_RANDF() < tblThr[GwPlayer[ent->playerNo].comDif];
                    } else {
                        press = MBPadBtnADownOther(ent->playerNo);
                    }
                } else {
                    press = 0;
                }
                if (press) {
                    ent->motReq = ent->motIds[1];
                    if (ent->progress < 3.0f) {
                        ent->progress += 0.1f;
                        if (ent->progress > 3.0f) {
                            ent->progress = 3.0f;
                        }
                    }
                    ent->timer++;
                    ent->phase = 12;
                    fire->unk28 = 1.0f - (f32)ent->timer / (f32)limit;
                    pressed = 1;
                    MBAudFXPlay(0x491);
                } else if (ent->phase == 0) {
                    if (ent->progress > 1.0f) {
                        ent->progress -= 0.1f;
                        if (ent->progress <= 1.0f) {
                            ent->motReq = ent->motIds[0];
                            ent->progress = 1.0f;
                        }
                    }
                } else {
                    ent->phase--;
                }
                if (ent->motReq != ent->motCur) {
                    if (MBMotionShiftIDGet(MBPlayerModelGet(ent->playerNo)) < 0) {
                        MBPlayerMotionShiftSet(ent->playerNo, ent->motReq, 0.0f, 8.0f, 0x40000001);
                        ent->motCur = ent->motReq;
                    }
                }
                MBPlayerMotionSpeedSet(ent->playerNo, ent->progress);
                total += ent->timer;
            }
            if (countdown >= 0) {
                countdown--;
                if (countdown >= 0) {
                    GMesDispSet(gmes, 1, (countdown + 59) / 60);
                } else {
                    GMesDispSet(gmes, 2, -1);
                    gmes = -1;
                }
            }
            if (total >= limit) {
                fire->unk0C = 0;
                _SetFlag(0x10022);
                sfx = MBAudFXPlay(0x493);
                MBEffectDispSet2(fire->effId[2], 1);
                *(s16 *)W02EffWorkGet(fire->effId[2]) = 0;
                break;
            }
            if (pressed) {
                fire->wind.x = 100.0f * (50.0f * norm.x);
                fire->wind.y = 0.0f;
                fire->wind.z = 100.0f * (50.0f * norm.z);
                fire->spawnCnt = MBRandMod(5) + 3;
                MBAudFXPlay(0x492);
            }
            HuPrcVSleep();
        }
        MBWinKill(helpWin);
        if (gmes >= 0) {
            GMesDispSet(gmes, 2, -1);
            gmes = -1;
            for (i = 0; i < count; i++, ent++) {
                MBPlayerMotionSpeedSet(players[i], 0.0f);
            }
            HuPrcSleep(60);
        }
        MBWipeDissolveFadeOut();
    }
    ent = lbl_1_bss_1B4;
    for (i = 0; i < count; i++, ent++) {
        MBModelHookReset(MBPlayerModelGet(ent->playerNo));
        MBModelDispSet(fire->models2[i], 0);
        MBPlayerMotionSet(ent->playerNo, 1, 0x40000001);
        for (k = 0; k < 2; k++) {
            MBPlayerMotionKill(ent->playerNo, ent->motIds[k]);
        }
        MBPlayerCommonMotionCreate(ent->playerNo, 0xC);
    }
    MBEffectDispSet2(fire->effId[1], 0);
    if (fire->unk0C == 0) {
        MBModelDispSet(fire->models[0], 0);
        MBModelDispSet(fire->models[1], 1);
        fire->unk28 = 0.0f;
    } else {
        fire->unk28 = 1.0f;
    }
    MBWipeDissolveFadeIn();
    if (fire->unk0C != 0) {
        MBAudFXPlay(0x349);
        win = MBWinCreate(1, 0x14001B, 0);
        MBWinWait(win);
    } else {
        MBAudFXPlay(0x347);
        win = MBWinCreate(1, 0x14001A, 0);
        MBWinWait(win);
        MBWipeDissolveFadeOut();
        MBStatusDispForceSetAll(1);
        MBCameraPlayerViewSet(playerNo, &lostRot, NULL, 2400.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBCameraFocusModelSet(-1);
        MBWipeDissolveFadeIn();
        rnd = MBRandMod(100);
        if (GWPartyGet() != FALSE) {
            for (i = 0; i < 2; i++) {
                if (rnd < tblPartyMode[i]) {
                    break;
                }
            }
        } else {
            for (i = 0; i < 1; i++) {
                if (rnd < tblStoryMode[i]) {
                    break;
                }
            }
            i++;
        }
        W02JumpEvent(playerNo, id, i);
        fire->wind.x = fire->wind.y = fire->wind.z = 0.0f;
        HuPrcSleep(60);
    }
    if (sfx >= 0) {
        MBAudFXStop(sfx);
        sfx = -1;
    }
    _ClearFlag(0x10022);
}

/* Space event part (W02FireEvent): the players jump to the linked masu, the camera turns and the result (mode) is shown. */
void W02JumpEvent(int playerNo, s16 id, int mode)
{
    s32 state;
    s16 motIds[2];
    s16 players[2];
    W02FIRE *fire = &lbl_1_bss_20C;
    s32 n;
    Vec playerPos;
    Vec nextPos;
    Vec pos;
    Vec diff;
    f32 ang;
    f32 rot;
    f32 t;
    s32 cnt;
    s32 i;
    s32 grp;
    HUPROCESS *child;
    s32 other;
    s16 link;
    s16 next;
    HUPROCESS *proc;
    s16 win;
    char buf[16];

    proc = HuPrcCurrentGet();
    cnt = 0;
    players[cnt++] = playerNo;
    other = MBPlayerOtherGet(playerNo);
    if (other != -171) {
        players[cnt++] = other;
    }
    grp = W02PlayerGrpGet(playerNo);
    for (i = 0; i < 2; i++) {
        motIds[i] = MBPlayerMotionCreate(playerNo, W02_jumpMotTbl[i]);
    }
    link = MBMasuMoveFlagFindLink(id, 0x2000);
    MBPlayerPosGet(playerNo, &playerPos);
    next = MBMasuLinkGet(link, 0);
    MBMasuPosGet(next, &nextPos);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdMasuJumpPush(playerNo, 4, 0x3C, next);
    MBPlayerCmdWaitPush(playerNo, 0x3C);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdEnd(playerNo);
    state = 0;
    child = HuPrcChildCreate(fn_1_C454, proc->prio, 0x6000, 0, MBMainProc);
    child->property = &state;
    MBPlayerMotionShiftSet(playerNo, motIds[1], 0.0f, 8.0f, 0x40000001);
    PSVECSubtract(&playerPos, &nextPos, &diff);
    ang = (f32)(180.0 * (atan2(diff.x, diff.z) / M_PI));
    MBPlayerRotYSet(playerNo, ang);
    for (i = 0; i < 60U; i++) {
        t = i / 59.0f;
        pos.x = nextPos.x + t * diff.x;
        pos.y = nextPos.y + t * diff.y;
        pos.z = nextPos.z + t * diff.z;
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, motIds[0], 0.0f, 8.0f, 0x40000001);
    if (other != -171) {
        MBPlayerRotateStart(other, 0, 12);
    }
    for (i = 0; i < 12U; i++) {
        t = i / 11.0f;
        rot = MBAngleLerp(ang, 0.0f, t);
        MBPlayerRotYSet(playerNo, rot);
        HuPrcVSleep();
    }
    HuPrcSleep(12);
    state = 1;
    while (state != 2) {
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, 1, 0x40000001);
    MBWipeFadeInMain(-1);
    switch (mode) {
    case 0:
        if (!GWTeamFGet()) {
            MBStarGetExec(playerNo);
        } else {
            MBStarGetTeamExec(W02PlayerGrpGet(playerNo));
        }
        win = MBWinCreate(0, 0x14001D, -1);
        MBWinWait(win);
        break;
    case 1:
        n = MBRandMod(16) + 5;
        if (!GWTeamFGet()) {
            MBCoinAddProcExec(0, playerNo, n, n, 0, 0, 1, 0);
        } else {
            MBCoinAddExec(0, grp, n, n, 0, 0, 1, 0, 1, 1);
        }
        for (i = 0; i < cnt; i++) {
            MBPlayerMotionShiftSet(players[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[players[i]].charNo, 0x1FD);
        }
        win = MBWinCreate(0, 0x14001E, -1);
        sprintf(buf, lbl_1_data_630, n);
        MBWinInsertMesSet(win, (u32)buf, 0);
        MBWinWait(win);
        break;
    case 2:
        child = HuPrcChildCreate(fn_1_C6AC, proc->prio, 0x6000, 0, MBMainProc);
        child->property = &state;
        HuPrcSleep(60);
        win = MBWinCreate(0, 0x14001F, -1);
        MBWinWait(win);
        for (i = 0; i < cnt; i++) {
            MBPlayerMotionShiftSet(players[i], 10, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[players[i]].charNo, 0x207);
        }
        state = 3;
        HuPrcSleep(12);
        break;
    }
    for (i = 0; i < 2; i++) {
        MBPlayerMotionKill(playerNo, motIds[i]);
    }
}

extern void MBStarScrollExec(HuVecF *from, HuVecF *to, s32 time);

#pragma dont_inline on
/* Opening help: explains the path and the star after the camera moves to the bridge. */
void W02OpeningHelp(void)
{
    s16 win;
    s32 i;
    s16 *models;
    s16 *models2;
    s16 model;
    s16 masu;
    s32 camId;
    HuVecF pos;

    camId = MBCameraPush();
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x14002B, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBWipeDissolveFadeOut();
    masu = MBMasuFlagFindPath(-1, 0x10000);
    MBCameraMasuViewSet(
        masu,
        (HuVecF *)lbl_1_data_4CC,
        (HuVecF *)lbl_1_data_4D8,
        2200.0f,
        -1.0f,
        -1
    );
    MBCameraMotionWait();
    models = lbl_1_bss_888;
    MBModelDispSet(models[0], 1);
    fn_1_19D4(models[1], 0);
    model = lbl_1_bss_888[0];
    MBMasuPosGet(masu, &pos);
    MBModelPosSetV(model, &pos);
    MBMotionSet(model, 1, 0x40000001);
    MBModelRotYSet(model, 0.0f);
    MBWipeDissolveFadeIn();
    win = MBWinCreate(1, 0x14002C, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    win = MBWinCreate(1, 0x14002D, 0);
    MBWinPlayerDisable(win, -1);
    for (i = 1; i < 4; i++) {
        fn_1_1E3C(i);
        HuPrcSleep(30);
    }
    MBWinWait(win);
    win = MBWinCreate(1, 0x14002E, 0);
    MBWinPlayerDisable(win, -1);
    fn_1_1E3C(0);
    MBWinWait(win);
    MBWipeDissolveFadeOut();
    MBCameraIdPop(camId, -1);
    MBCameraMotionWait();
    models2 = lbl_1_bss_888;
    MBModelDispSet(models2[0], 0);
    fn_1_19D4(models2[1], 0);
    MBWipeDissolveFadeIn();
    win = MBWinCreate(1, 0x14002F, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
}

const HuVecF W02_rotStar[2] = {{-20.0f, 0.0f, 0.0f}, {0.0f, 200.0f, 0.0f}};

/* Opening star: scrolls from the start path to the star path and explains the star. */
void W02OpeningStar(void)
{
    s32 camId;
    s16 win;
    s16 *models;
    s16 *models2;
    s16 model;
    HuVecF posA;
    HuVecF posB;

    camId = MBCameraPush();
    MBMasuPosGet(MBMasuMoveFlagFindPath(-1, 0x8000), &posA);
    MBMasuPosGet(MBMasuFlagFindPath(-1, 0x10000), &posB);
    models = lbl_1_bss_888;
    MBModelDispSet(models[0], 1);
    fn_1_19D4(models[1], 0);
    model = lbl_1_bss_888[0];
    MBModelPosSetV(model, &posB);
    MBMotionSet(model, 1, 0x40000001);
    MBModelRotYSet(model, 0.0f);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x140030, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBStarScrollExec(&posA, &posB, 300);
    HuPrcSleep(30);
    MBCameraPosViewSet(
        &posB,
        &W02_rotStar[0],
        NULL,
        2200.0f,
        -1.0f,
        30
    );
    MBCameraMotionWait();
    win = MBWinCreate(1, 0x140031, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBWipeDissolveFadeOut();
    MBCameraIdPop(camId, -1);
    MBCameraMotionWait();
    models2 = lbl_1_bss_888;
    MBModelDispSet(models2[0], 0);
    fn_1_19D4(models2[1], 0);
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x140032, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
}
#pragma dont_inline reset

extern void MBPlayerMotionShiftSet(
    s32 playerNo,
    s32 motNo,
    float start,
    float end,
    u32 attr
);
extern void MBPlayerPosSetV(s32 playerNo, Vec *pos);
extern void MBPlayerRotSet(
    s32 playerNo,
    float x,
    float y,
    float z
);

const HuVecF W02_offset13798 = {0.0f, -90.0f, -60.000003814697266f};

/* Player jumps along an arc to the branch object, then switches to the landing motion near the end. */
void fn_1_13798(int playerNo, int landMot, int frames)
{
    s32 n = frames;
    Mtx mtx;
    HuVecF end;
    HuVecF start;
    HuVecF pos;
    HuVecF off;
    HuVecF diff;
    f32 ang;
    f32 t;
    s32 i;
    s16 *model = &lbl_1_bss_B8;

    MBPlayerMotionShiftSet(
        playerNo,
        5,
        0.0f,
        8.0f,
        0
    );
    Hu3DModelObjPosGet(MBModelIDGet(*model), lbl_1_data_6DE, &end);
    MBPlayerPosGet(playerNo, &start);
    PSVECSubtract(&end, &start, &diff);
    ang = 180.0 * (atan2(diff.x, diff.z) / 3.141592653589793);
    MBMtxRot(
        mtx,
        90.0f,
        ang,
        0.0f
    );
    PSMTXMultVec(mtx, &W02_offset13798, &off);
    PSVECAdd(&end, &off, &end);
    for (i = 0; i < n; i++) {
        t = (f32)i / (f32)(n - 1);
        if (i == n - 4) {
            MBPlayerMotionShiftSet(
                playerNo,
                landMot,
                0.0f,
                4.0f,
                0
            );
        }
        pos.x = start.x + t * (end.x - start.x);
        pos.y = start.y + t * (end.y - start.y) + 100.0f * (3.0f * MBSinDeg(180.0f * t));
        pos.z = start.z + t * (end.z - start.z);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(
            playerNo,
            90.0f * t,
            ang,
            0.0f
        );
        HuPrcVSleep();
    }
}

const HuVecF W02_offset13A3C = {0.0f, -90.0f, -60.000003814697266f};

/* Branch hop, second part: sets the motion time and speed, plays SE, then moves the player
   along the sine arc while turning it, once per frame. */
void fn_1_13A3C(int playerNo, int arg1, int frames)
{
    s32 n = frames;
    Mtx mtx;
    HuVecF end;
    HuVecF off;
    HuVecF pos;
    HuVecF rot;
    f32 t;
    f32 s;
    f32 ang;
    s32 i;
    s16 *model = &lbl_1_bss_B8;

    MBMotionTimeSet(*model, 0.0f);
    MBMotionSpeedSet(*model, 0.7f);
    MBAudFXPlay(0x498);
    MBPlayerRotGet(playerNo, &rot);
    for (i = 0; i < n; i++) {
        t = (f32)i / (f32)(n - 1);
        Hu3DMotionCalc(MBModelIDGet(*model));
        Hu3DModelObjPosGet(MBModelIDGet(*model), lbl_1_data_6DE, &end);
        ang = 180.0f * t;
        s = MBSinDeg(ang);
        if (ang > 90.0f) {
            s = 2.0f - s;
        }
        rot.x = 90.0f + -270.0f * s;
        MBPlayerRotSet(playerNo, rot.x, rot.y, rot.z);
        MBMtxRot(mtx, rot.x, rot.y, rot.z);
        PSMTXMultVec(mtx, &W02_offset13A3C, &off);
        PSVECAdd(&end, &off, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
}

/* Branch hop, final part: vibrates the pad, then walks the player from its position to end
   (a Vec the caller fills in) with a 100-unit sine lift, turning it toward the target. */
void fn_1_13C40(int playerNo, Vec *end, int frames)
{
    s32 n = frames;
    Vec start;
    Vec pos;
    Vec diff;
    Vec rot;
    Vec dstRot;
    s16 *model = &lbl_1_bss_B8;
    Vec *dst = end;
    f32 t;
    f32 rotY;
    s32 i;

    MBPlayerMotionShiftSet(
        playerNo,
        5,
        0.0f,
        4.0f,
        0
    );
    MBAudFXPlay(0x499);
    omVibrate(playerNo, 0x14, 4, 4);
    MBPlayerPosGet(playerNo, &start);
    MBPlayerRotGet(playerNo, &rot);
    PSVECSubtract(dst, &start, &diff);
    dstRot.y = 180.0 * (atan2(diff.x, diff.z) / 3.141592653589793);
    for (i = 0; i < n; i++) {
        t = (f32)i / (f32)(n - 1);
        pos.x = start.x + t * (dst->x - start.x);
        pos.y = start.y + t * (dst->y - start.y) + 100.0f * (6.0f * MBSinDeg(180.0f * t));
        pos.z = start.z + t * (dst->z - start.z);
        MBPlayerPosSetV(playerNo, &pos);
        rotY = MBAngleLerp(rot.y, dstRot.y, t);
        MBPlayerRotSet(playerNo, MBAngleLerp(rot.x, 0.0f, t), rotY, 0.0f);
        HuPrcVSleep();
    }
}

/* Walk-post event for the "h_branch" space: queues the branch hop (13798, 13A3C, 13C40)
   as player commands, then walks the player on to masuId unless the move is already set. */
void fn_1_135F8(int playerNo, s16 masuId)
{
    Vec pos;
    s32 other;
    s16 links[2];
    s16 *model;
    s32 n;
    s16 next;
    s32 idx;

    other = (s16)MBPlayerOtherGet(playerNo);
    n = 0;
    links[n++] = playerNo;
    links[n] = -1;
    next = MBMasuLinkGet(masuId, 0);
    model = &lbl_1_bss_B8;
    MBMotionTimeSet(*model, 0.0f);
    MBMotionSpeedSet(*model, 0.0f);
    GwPlayer[playerNo].masuIdNext = next;
    MBPlayerCmdProcCreate(playerNo);
    if (MBPlayerMoveFlagCheck(playerNo) == 0) {
        idx = 0;
    } else {
        idx = 1;
    }
    MBPlayerCmdCallPush(playerNo, (void *)fn_1_13798, lbl_1_bss_880[idx], 0x1e);
    MBPlayerCmdCallPush(playerNo, (void *)fn_1_13A3C, 0, 0x2a);
    MBPlayerPosFixCorner(next, links, &pos);
    MBPlayerCmdCallPush(playerNo, (void *)fn_1_13C40, (s32)&pos, 0x1e);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdEnd(playerNo);
    GwPlayer[playerNo].masuId = next;
    if (!MBPlayerMoveFlagCheck(playerNo)) {
        MBPlayerTeamWalkStart(playerNo, masuId);
        MBPlayerStopWait(playerNo);
    }
}

/* Gear event: restarts the gear's motion, then for `frames` frames places the player on the
   gear's "h_cha" bone (through its matrix); plays SE and rumble at the end. */
void fn_1_126B8(int playerNo, int gearNo, volatile int frames)
{
    s32 n = frames;
    W02GEAR *gear = &lbl_1_bss_D8[gearNo];
    Vec pos;
    s32 i;

    MBMotionTimeSet(gear->modelId, 0.0f);
    MBMotionSpeedSet(gear->modelId, 1.0f);
    for (i = 0; i < n; i++) {
        Hu3DMotionCalc(MBModelIDGet(gear->modelId));
        Hu3DModelObjPosGet(MBModelIDGet(gear->modelId), lbl_1_data_6D0, &pos);
        PSMTXMultVec(gear->mtx, &pos, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x497);
    omVibrate(playerNo, 0x14, 4, 4);
}

/* Walk-post event for space flag 0x8000: the player and the other player (when there is one)
   queue the three gear moves and a masu jump to masuId as player commands. */
void fn_1_124C8(int playerNo, s16 masuId)
{
    s32 other = (s16)MBPlayerOtherGet(playerNo);
    s16 next = MBMasuLinkGet(masuId, 0);
    W02GEAR *gear = lbl_1_bss_D8;
    HuVecF pos;
    s32 i;

    for (i = 0; i < 3; i++, gear++) {
        MBMotionTimeSet(gear->modelId, 0.0f);
        MBMotionSpeedSet(gear->modelId, 0.0f);
    }
    GwPlayer[playerNo].masuIdNext = next;
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 0x18);
    gear = lbl_1_bss_D8;
    for (i = 0; i < 3; i++, gear++) {
        Hu3DModelObjPosGet(MBModelIDGet(gear->modelId), lbl_1_data_6D0, &pos);
        PSMTXMultVec(gear->mtx, &pos, &pos);
        MBPlayerCmdMoveToVPush(playerNo, 5, 0x18, &pos);
        MBPlayerCmdMoveToVPush(other, 5, 0x18, &pos);
        MBPlayerCmdCallPush(playerNo, fn_1_126B8, i, 0);
        MBPlayerCmdCallPush(other, fn_1_126B8, i, 0);
    }
    MBPlayerCmdMasuJumpPush(playerNo, 5, 0x1E, next);
    MBPlayerCmdMasuJumpPush(other, 5, 0x1E, next);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    GwPlayer[playerNo].masuId = next;
    if (other != -171) {
        GwPlayer[other].masuId = next;
    }
}

/* Fire-rock event: a rock model rises from the turn player over the fire effect, spins up and
   hovers while the process state is below 3; then it fades its TP level (state 3) or shrinks away,
   and the process ends. The state is the process property word. */
void fn_1_C6AC(void)
{
    s32 playerNo = GwSystem.turnPlayerNo;
    HUPROCESS *proc = HuPrcCurrentGet();
    s32 *state;
    W02FIRE *fire = &lbl_1_bss_20C;
    HuVecF pos;
    MBMODELID model;
    s32 sfx;
    MBEFFECT *eff;
    f32 t;
    f32 s;
    u32 i;
    s32 angle;
    s16 effId;
    void *hook;
    MBEFFECT *effTmp;

    state = proc->property;
    MBPlayerPosGet(playerNo, &pos);
    model = MBModelCreate(0xF2001A, NULL, 0);
    MBModelPosSet(model, pos.x, 250.0f + pos.y, pos.z);
    sfx = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);
    MBEffectDispSet2(fire->effId[3], 1);
    effId = fire->effId[3];
    hook = Hu3DData[effId].hookData;
    effTmp = hook;
    eff = effTmp;
    eff->hookData = (void *)(s32)model;

    for (i = 0; i < 60; i++) {
        t = (f32)(s32)i / 59.0f;
        MBModelRotYSet(model, 720.0f * MBSinDeg(90.0f * t));
        MBModelScaleSet(model, t, t, t);
        HuPrcVSleep();
    }
    for (angle = 0; *state < 3;) {
        MBModelPosSet(model, pos.x, (250.0f + pos.y) + 100.0f * (0.2f * MBSinDeg((f32)(angle % 360))), pos.z);
        angle += 4;
        HuPrcVSleep();
    }
    eff->time = 1;
    if (*state == 3) {
        for (i = 0; i < 12; i++) {
            t = (f32)(s32)i / 11.0f;
            MBModelTPLvlSet(model, 1.0f - t);
            HuPrcVSleep();
        }
    } else {
        for (i = 0; i < 60; i++) {
            t = (f32)(s32)i / 59.0f;
            s = 1.0f - t;
            MBModelRotYSet(model, 720.0f * MBSinDeg(90.0f * t));
            MBModelScaleSet(model, s, s, s);
            MBModelPosSet(model, pos.x, pos.y + 250.0f * s, pos.z);
            HuPrcVSleep();
        }
    }
    MBAudFXStop(sfx);
    MBModelKill(model);
    HuPrcEnd();
}

/* Yes/no choice event: opens the help window and a message, then each frame reads the human
   pad or, for a COM player, a random choice. Left/right move the pending choice; a choice change
   turns the player toward it and slides it along x. Returns the chosen index (0 or 1). */
int fn_1_284C(int playerNo)
{
    HuVecF pos;
    s32 comTime;
    s32 timeout;
    s16 frame;
    s16 dur;
    s32 sel;
    s32 pending;
    GMESID gmes;
    s16 win;
    u16 btn;
    s8 padNo;
    s32 phase;
    f32 x0;
    f32 t;
    f32 angle;
    f32 x;
    f32 x1;

    MBPlayerPosGet(playerNo, &pos);
    comTime = (s32)(60.0f + 60.0f * W02_RANDF());
    phase = 0;
    sel = pending = 0;
    padNo = GwPlayer[playerNo].padNo;
    gmes = GMesCreate(1, 10, -1, -1);
    HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
    win = MBWinCreateHelp(0x140006);
    MBWinPadTrigInsertMesSet(win, 0, 0);
    MBWinPadStkInsertMesSet(win, 0, 1);
    timeout = 600;

    while (1) {
        if (phase == 0) {
            if (GwPlayer[playerNo].comF) {
                if (comTime == 0) {
                    btn = 0x100;
                } else {
                    if (W02_RANDF() < 0.05f) {
                        if (W02_RANDF() < 0.5f) {
                            btn = 1;
                        } else {
                            btn = 2;
                        }
                    }
                }
            } else {
                btn = MBPadBtnDown(playerNo);
                btn = (u16)(btn | (MBPadBtn(playerNo) & 3));
            }
            if (timeout < 0 || (btn & 0x100)) {
                break;
            }
            if (sel > 0 && (btn & 1)) {
                pending--;
            }
            if (sel < 1 && (btn & 2)) {
                pending++;
            }
            if (sel != pending) {
                phase = 1;
                frame = 0;
                dur = 30;
                angle = (sel < pending) ? 90.0f : -90.0f;
                MBPlayerRotYSet(playerNo, angle);
                MBPlayerMotionShiftSet(playerNo, 3, 0.0f, 4.0f, 0x40000001);
                x0 = pos.x + 300.0f * (f32)sel;
                x1 = pos.x + 300.0f * (f32)pending;
                MBAudFXPlay(0x25);
            }
        } else {
            t = (f32)frame++ / (f32)dur;
            x = x0 + (x1 - x0) * t;
            MBPlayerPosSet(playerNo, x, pos.y, pos.z);
            if (frame > dur) {
                sel = pending;
                MBPlayerRotateStart(playerNo, 180, 15);
                while (!MBPlayerRotateCheck(playerNo)) {
                    HuPrcVSleep();
                }
                phase = 0;
            }
        }
        if (comTime != 0) {
            comTime--;
        }
        if (timeout >= 0) {
            timeout--;
            if (timeout >= 0) {
                GMesDispSet(gmes, 1, (timeout + 59) / 60);
            } else {
                GMesDispSet(gmes, 2, -1);
                gmes = -1;
            }
        }
        HuPrcVSleep();
    }
    MBAudFXPlay(0x27);
    MBWinKill(win);
    if (gmes >= 0) {
        GMesDispSet(gmes, 2, -1);
        gmes = -1;
    }
    return sel;
}

static inline f32 W02AcosF(f32 x)
{
    return acos(x);
}

const HuVecF W02_offsetC454 = {0.0f, 80.0f, 80.0f};
const HuVecF W02_vecUp3980 = {0.0f, 1.0f, 0.0f};
const HuVecF W02_vecTop3980 = {0.0f, 300.0f, 0.0f};
const HuVecF W02_vecDown3980 = {0.0f, -300.0f, 0.0f};

/* Hook event: the layer model jumps up for 4 frames, then the player is carried from the
   spot below the hook to `from` (plus an offset) along an arc that swings (a damped pendulum
   with the angle between the hook direction and up). */
void fn_1_3980(int playerNo, s32 arg, int idx)
{
    s16 unused = arg;
    W02EFFA *work = &lbl_1_bss_7F8;
    HuVecF pos;
    Vec pt;
    Vec top;
    Vec src;
    Vec d;
    Vec cross;
    Vec vel;
    Vec dir;
    Quaternion q;
    Mtx mtx;
    f32 angle;
    f32 w;
    f32 acc;
    f32 t;
    s32 i;

    src = *(Vec *)arg;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    MBPlayerPosGet(playerNo, &pos);
    MBModelDispSet(work->layerModels[idx], 1);
    MBMotionTimeSet(work->layerModels[idx], 0.0f);
    MBMotionSpeedSet(work->layerModels[idx], 4.0f);
    MBPlayerMtxGet(playerNo, mtx);
    mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
    MBModelMtxSet(work->layerModels[idx], mtx);
    for (i = 0; i < 4; i++) {
        vel.y += -16.33333396911621f;
        pos.x += vel.x;
        pos.y += vel.y;
        pos.z += vel.z;
        MBPlayerPosSetV(playerNo, &pos);
        MBModelPosSetV(work->layerModels[idx], &pos);
        HuPrcVSleep();
    }
    MBMotionTimeSet(work->layerModels[idx], 16.0f);
    MBMotionSpeedSet(work->layerModels[idx], 0.0f);
    mtx[0][3] = pos.x;
    mtx[1][3] = pos.y;
    mtx[2][3] = pos.z;
    PSMTXMultVec(mtx, &W02_vecTop3980, &top);
    PSVECNormalize(&work->dir, &dir);
    PSVECCrossProduct(&W02_vecUp3980, &dir, &cross);
    angle = W02AcosF(PSVECDotProduct(&W02_vecUp3980, &dir));
    w = 0.0f;
    d.x = src.x - top.x;
    d.y = (400.0f + src.y) - top.y;
    d.z = (src.z - top.z) - 100.0f;
    for (i = 0; i <= 120U; i++) {
        t = (f32)i / 120.0f;
        pt.x = top.x + t * d.x;
        pt.y = top.y + t * d.y;
        pt.z = top.z + t * d.z;
        acc = -5880.0f * MBSinRad(angle) / 300.0f;
        w = w + 0.016666668f * acc;
        angle = angle + 0.016666668f * w;
        w *= 0.95f;
        C_QUATRotAxisRad(&q, &cross, angle);
        PSMTXQuat(mtx, &q);
        MBPlayerMtxSet(playerNo, mtx);
        MBModelMtxSet(work->layerModels[idx], mtx);
        mtx[0][3] = pt.x;
        mtx[1][3] = pt.y;
        mtx[2][3] = pt.z;
        PSMTXMultVec(mtx, &W02_vecDown3980, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        MBModelPosSetV(work->layerModels[idx], &pos);
        HuPrcVSleep();
    }
    PSMTXIdentity(mtx);
    MBPlayerMtxSet(playerNo, mtx);
    MBMotionSpeedSet(work->layerModels[idx], 1.0f);
}

/* Path choice 0x2D80 (set by 2450): the player and the other player (when there is one) are
   carried along a 120-frame arc through the 18-point curve of table id; each frame is a de
   Casteljau point at t = frame/119 with the heading from the previous point. Afterwards both
   players walk to the two ends of the arc through fn_1_3980. */
static const s32 W02_altModelChar2D80[16] = {0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1};

void fn_1_2D80(int playerNo, int id)
{
    W02EFFA *work = &lbl_1_bss_7F8;
    s16 mot[2][2];
    s16 players[3];
    s16 sel[2];
    s32 sfx[2];
    f32 ang[2];
    s32 other;
    s16 linkMasu;
    s16 win;
    s16 model;
    s32 n;
    s32 j;
    s32 k;
    f32 t;
    f32 dot;
    f32 rad;
    f32 angle;
    HuVecF pos60;
    HuVecF cross;
    HuVecF nrm;
    Vec out[2];
    Mtx mtxB4;
    Mtx mtx84;

    other = MBPlayerOtherGet(playerNo);
    n = 0;
    players[n++] = playerNo;
    if (other != -171) {
        players[n++] = other;
    }
    players[n] = -1;
    linkMasu = MBMasuFlagMatchFindPath(-1, MBMasuEventBitGet(id + 1, 0x60000000), 0x60000000);
    GwPlayer[playerNo].masuIdNext = linkMasu;
    MBModelDispSet(work->modelId, 1);
    work->pos = *(HuVecF *)lbl_1_data_508[id];
    MBModelPosSetV(work->modelId, &work->pos);

    for (j = 0; j < n; j++) {
        MBPlayerPosSetV(players[j], &work->pos);
        mot[j][0] = MBPlayerMotionCreate(players[j], 0xAA007C);
        mot[j][1] = MBPlayerMotionCreate(players[j], 0xAA003C);
        MBPlayerMotionSet(players[j], mot[j][0], 0x40000001);
        if (W02_altModelChar2D80[GwPlayer[players[j]].charNo] == 0) {
            model = work->models[2 * j];
        } else {
            model = work->models[2 * j + 1];
        }
        sel[j] = model;
        MBModelDispSet(sel[j], 1);
        MBModelPosSetV(sel[j], &work->pos);
        if (!GWTeamFGet()) {
            ang[j] = 0.0f;
        } else {
            ang[j] = (j == 0) ? -45.0f : 45.0f;
        }
        MBPlayerRotSet(players[j], 0.0f, 0.0f, 0.0f);
        MBMtxRot(mtxB4, 0.0f, ang[j], 0.0f);
        MBPlayerMtxSet(players[j], mtxB4);
        MBModelMtxSet(sel[j], mtxB4);
    }

    MBPlayerPosGet(playerNo, &pos60);
    MBCameraPosViewSet(&work->pos, MBCameraPlayerViewAngleGet(2), NULL, 1200.0f, -1.0f, -1);
    MBCameraMotionWait();
    HuPrcSleep(30);
    MBWipeFadeIn();
    HuPrcSleep(30);
    MBCameraModelViewSet(MBPlayerModelGet(playerNo), MBCameraPlayerViewAngleGet(2), NULL, 2400.0f, -1.0f, 30);
    MBCameraMotionWait();
    win = MBWinCreate(1, 0x140005, 0);
    MBWinWait(win);
    MBEffectDispSet2(work->effA, 1);
    MBEffectDispSet2(work->effC, 1);
    work->pos = *(HuVecF *)lbl_1_data_508[id];
    work->quat.x = work->quat.y = work->quat.z = 0.0f;
    work->quat.w = 1.0f;
    sfx[0] = MBAudFXPlay(0x48A);
    sfx[1] = MBAudFXPlay(0x48B);

    for (j = 1; j < 120U; j++) {
        t = (f32)j / 119.0f;
        work->pos2 = work->pos;
        work->quat2 = work->quat;
        W02CurvePoint(lbl_1_data_508[id], lbl_1_data_510[id], &work->pos, t);
        PSVECSubtract(&work->pos, &work->pos2, &work->dir);
        PSVECNormalize(&work->dir, &nrm);
        PSVECCrossProduct(&W02_vecUp3980, &nrm, &cross);
        dot = PSVECDotProduct(&W02_vecUp3980, &nrm);
        rad = (f32)acos(dot);
        angle = rad;
        C_QUATRotAxisRad(&work->quat, &cross, angle);
        PSMTXQuat(mtxB4, &work->quat);
        MBModelMtxSet(work->modelId, mtxB4);
        MBModelPosSetV(work->modelId, &work->pos);
        for (k = 0; k < n; k++) {
            MBMtxRot(mtx84, 0.0f, ang[k], 0.0f);
            PSMTXConcat(mtxB4, mtx84, mtx84);
            MBPlayerMtxSet(players[k], mtx84);
            MBPlayerPosSetV(players[k], &work->pos);
            MBModelMtxSet(sel[k], mtx84);
            MBModelPosSetV(sel[k], &work->pos);
            if ((j & 7) == 0) {
                omVibrate(players[k], 0x14, 4, 4);
            }
        }
        if (j == 114U) {
            MBMotionTimeSet(work->model2, 0.0f);
            MBModelDispSet(work->model2, 1);
            for (k = 0; k < 2; k++) {
                if (sfx[k] >= 0) {
                    MBAudFXStop(sfx[k]);
                    sfx[k] = -1;
                }
            }
            MBAudFXPlay(0x48C);
        }
        MBModelPosSet(work->model2, work->pos.x, work->pos.y - 75.0f, work->pos.z);
        HuPrcVSleep();
    }

    W02EffectGet(work->effA)->time = 1;
    W02EffectGet(work->effC)->time = 1;
    for (j = 0; j < 2; j++) {
        MBEffectDispSet2(work->effB[j], 1);
        Hu3DModelPosSetV(work->effB[j], &work->pos);
    }
    MBModelDispSet(work->modelId, 0);
    PSMTXIdentity(mtxB4);
    MBModelMtxSet(work->modelId, mtxB4);
    for (j = 0; j < n; j++) {
        MBPlayerMotionSet(players[j], mot[j][1], 0x40000001);
        MBModelDispSet(sel[j], 0);
    }
    MBPlayerPosFixCorner(linkMasu, players, out);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 4);
    MBPlayerCmdCallPush(playerNo, (void *)fn_1_3980, (s32)&out[0], 0);
    MBPlayerCmdCallPush(other, (void *)fn_1_3980, (s32)&out[1], 1);
    MBPlayerCmdMoveToVPush(playerNo, 5, 30, &out[0]);
    MBPlayerCmdMoveToVPush(other, 5, 30, &out[1]);
    MBPlayerCmdAngleSetPush(playerNo, 0.0f);
    MBPlayerCmdAngleSetPush(other, 0.0f);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    for (j = 0; j < 2; j++) {
        MBModelDispSet(work->layerModels[j], 0);
    }
    for (j = 0; j < n; j++) {
        if (id == 0) {
            MBPlayerMotionShiftSet(players[j], 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[players[j]].charNo, 0x1FD);
        } else {
            MBPlayerMotionShiftSet(players[j], 10, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[players[j]].charNo, 0x207);
        }
    }
    HuPrcSleep(60);
    for (j = 0; j < n; j++) {
        MBPlayerMotionKill(players[j], mot[j][0]);
        MBPlayerMotionKill(players[j], mot[j][1]);
        GwPlayer[players[j]].masuId = linkMasu;
    }
}

/* Space event for flag 0x80000000: the camera moves to the linked masu, the player and the other
   player (when there is one) are set beside it, and two models appear. Then a yes/no choice:
   no (or cancel) warps the player back; yes runs the fn_1_284C choice and a random follow-up
   (fn_1_2D80). */
void fn_1_2450(int playerNo, s16 masuId)
{
    HuVecF masuPos;
    HuVecF linkPos;
    s32 result;
    s16 models[2];
    s32 other;
    s16 linkMasu;
    s32 grp;
    s16 win;
    s32 choice;
    s32 pick;
    s32 i;

    MBMasuPosGet(masuId, &masuPos);
    linkMasu = MBMasuMoveFlagFindLink(masuId, 0x2000);
    MBMasuPosGet(linkMasu, &linkPos);
    MBWipeDissolveFadeOut();
    MBStatusDispForceSetAll(0);
    MBCameraMasuViewSet(linkMasu, NULL, NULL, 2400.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBPlayerPosSet(playerNo, linkPos.x - 150.0f, linkPos.y, 100.0f + linkPos.z);
    MBPlayerRotYSet(playerNo, 180.0f);
    other = (s16)MBPlayerOtherGet(playerNo);
    if (other != -171) {
        MBPlayerPosSet(other, 200.0f + linkPos.x, linkPos.y, 300.0f + linkPos.z);
        MBPlayerRotYSet(other, 200.0f);
    }
    for (i = 0; i < 2; i++) {
        models[i] = MBModelCreate(0xF2000B, NULL, 1);
        MBModelPosSet(models[i], (linkPos.x - 150.0f) + 300.0f * (f32)i, 150.0f + linkPos.y, linkPos.z - 100.0f);
    }
    MBWipeDissolveFadeIn();
    linkMasu = MBMasuMoveFlagFindLink(masuId, 0x2000);
    grp = GwPlayer[playerNo].grp;
    MBStatusDispFocusSet(grp, 1);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x140001, 0);
    MBWinWait(win);
    win = MBWinCreateChoice(1, 0x140002, 0, 0);
    if (GwPlayer[playerNo].comF) {
        MBComChoiceLeftSet();
    }
    MBWinWait(win);
    choice = MBWinChoiceGet(win);
    if (choice < 0 || choice == 1) {
        MBWipeDissolveFadeOut();
        MBPlayerPosReset(playerNo);
        MBCameraViewWarp(playerNo, 2);
        MBCameraMotionWait();
        for (i = 0; i < 2; i++) {
            MBModelKill(models[i]);
        }
        MBWipeDissolveFadeIn();
        MBStatusDispSetAll(0);
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(1);
        while (!MBStatusOffCheckAll()) {
            HuPrcVSleep();
        }
        MBWalkNumDispSet(playerNo, 1);
    } else {
        MBAudFXPlay(0x348);
        win = MBWinCreate(1, 0x140003, 0);
        MBWinWait(win);
        result = fn_1_284C(playerNo); // MATCH HACK
        MBAudFXPlay(0x348);
        win = MBWinCreate(1, 0x140004, 0);
        MBWinWait(win);
        MBWipeFadeOut();
        MBStatusDispForceSetAll(0);
        for (i = 0; i < 2; i++) {
            MBModelKill(models[i]);
        }
        if (MBRandMod(100) < 75) {
            pick = 0;
        } else {
            pick = 1;
        }
        fn_1_2D80(playerNo, pick);
    }
}

/* Lays out the coin and rock entries of the coin event from grid num (16 rows of 4 cells):
   1 = coin, 2 = rock, 0 = empty. Clears the old entries first. */
void fn_1_817C(int num)
{
    u8 (*grid)[4];
    W02COIN *coin;
    W02ROCK *rock;
    s32 i;
    s32 col;

    grid = lbl_1_data_5FC[num];
    coin = lbl_1_bss_480;
    for (i = 0; i < 0x14; i++, coin++) {
        coin->activeF = 0;
        MBCoinMdlDispSet(coin->coinId, 0);
    }
    rock = lbl_1_bss_340;
    for (i = 0; i < 10; i++, rock++) {
        rock->activeF = 0;
        MBModelDispSet(rock->modelId, 0);
    }
    lbl_1_bss_330 = 0;
    coin = lbl_1_bss_480;
    rock = lbl_1_bss_340;
    for (i = 0; i < 0x10; i++) {
        for (col = 0; col < 4; col++) {
            switch (grid[i][col]) {
            case 1:
                coin->activeF = 0;
                coin->flags.live = 1;
                coin->grid.x = (f32)col / 3.0f;
                coin->grid.z = (f32)i / 10.0f;
                coin->pos.x = coin->pos.y = coin->pos.z = 0.0f;
                coin->unk20 = 0.0f;
                coin++;
                lbl_1_bss_330++;
                break;
            case 2:
                rock->activeF = 0;
                rock->flags.live = 1;
                rock->grid.x = (f32)col / 3.0f;
                rock->grid.z = (f32)i / 10.0f;
                rock->pos.x = rock->pos.y = rock->pos.z = 0.0f;
                rock->angle = 0.0f;
                rock++;
                break;
            }
        }
    }
}

/* Point on the path (lbl_1_data_0) for progress (0..1 of the total length, bss_26C[18]): finds
   the segment, lerps the segment's points, and sets x from the start point bss_30C with the
   lateral offset (0.5 is the centre). */
void fn_1_8420(float lateral, float progress, HuVecF *out)
{
    f32 dist;
    f32 frac;
    s32 i;

    dist = progress * lbl_1_bss_26C[18];
    for (i = 0; i < 19U; i++) {
        if (dist < lbl_1_bss_26C[i]) {
            break;
        }
    }
    if (i > 0) {
        frac = (dist - lbl_1_bss_26C[i - 1]) / lbl_1_bss_2BC[i];
    } else {
        frac = dist / lbl_1_bss_2BC[i];
    }
    out->x = 300.0f * (lateral - 0.5f) + (((HuVecF *)lbl_1_data_0)[i].x + frac * (((HuVecF *)lbl_1_data_0)[i + 1].x - ((HuVecF *)lbl_1_data_0)[i].x));
    out->y = ((HuVecF *)lbl_1_data_0)[i].y + frac * (((HuVecF *)lbl_1_data_0)[i + 1].y - ((HuVecF *)lbl_1_data_0)[i].y);
    out->z = ((HuVecF *)lbl_1_data_0)[i].z + frac * (((HuVecF *)lbl_1_data_0)[i + 1].z - ((HuVecF *)lbl_1_data_0)[i].z);
    out->x = lbl_1_bss_30C.x + 300.0f * (lateral - 0.5f);
}

/* Path tangent at progress (0..1) on the lbl_1_data_0 path (Hermite slope between the two
   path points around the segment that fn_1_8420 picks) and the matrix that turns up onto it. */
static inline void W02PathMtxGet(f32 progress, HuVecF *tan, Mtx mtx)
{
    static const HuVecF up = {0.0f, -1.0f, 0.0f};
    HuVecF *pts;
    HuVecF upN;
    HuVecF tanN;
    HuVecF axis;
    Quaternion q;
    HuVecF v1;
    HuVecF v2;
    HuVecF p0;
    HuVecF p1;
    HuVecF m0;
    HuVecF m1;
    f32 t;
    f32 dist;
    f32 frac;
    s32 k;
    s32 idx;

    dist = progress * lbl_1_bss_26C[18];
    for (k = 0; k < 19U; k++) {
        if (dist < lbl_1_bss_26C[k]) {
            break;
        }
    }
    if (k > 0) {
        frac = (dist - lbl_1_bss_26C[k - 1]) / lbl_1_bss_2BC[k];
    } else {
        frac = dist / lbl_1_bss_2BC[k];
    }
    idx = k;
    if (idx > 0x13) {
        idx = 0x13;
    }

    pts = &((HuVecF *)lbl_1_data_0)[idx];
    if (idx == 0) {
        PSVECSubtract(&pts[1], &pts[0], &v1);
    } else {
        PSVECSubtract(&pts[1], &pts[-1], &v1);
    }
    if (idx == 18) {
        PSVECSubtract(&pts[1], &pts[0], &v2);
    } else {
        PSVECSubtract(&pts[2], &pts[0], &v2);
    }
    PSVECScale(&v1, &v1, 0.5f);
    PSVECScale(&v2, &v2, 0.5f);

    p0 = pts[0];
    p1 = pts[1];
    m0 = v1;
    m1 = v2;
    t = frac;
    tan->x = MBHermiteCalcSlope(p0.x, p1.x, m0.x, m1.x, t);
    tan->y = MBHermiteCalcSlope(p0.y, p1.y, m0.y, m1.y, t);
    tan->z = MBHermiteCalcSlope(p0.z, p1.z, m0.z, m1.z, t);

    PSVECCrossProduct(&up, tan, &axis);
    PSVECNormalize(&up, &upN);
    PSVECNormalize(tan, &tanN);
    C_QUATRotAxisRad(&q, &axis, W02AcosF(PSVECDotProduct(&upN, &tanN)));
    PSMTXQuat(mtx, &q);
}

/* Coin event flight (fn_1_59AC): lbl_1_bss_334 is the shared progress that advances each frame.
   A coin or rock is placed on the path at gridZ + progress. Below 0 nothing happens, below 0.6 the
   object is hidden and cleared, and from 0.6 it is shown and placed. Coins spin by 4 degrees a
   frame. Rocks also turn to the path tangent: a Hermite slope between the path points, the
   rotation axis is up x tangent. Under 0.1 the object fades in (alpha or TP level is 10 * progress). */
void fn_1_8634(void)
{
    W02COIN *coin = lbl_1_bss_480;
    W02ROCK *rock = lbl_1_bss_340;
    Mtx mtx;
    HuVecF tan;
    f32 prog;
    s32 i;

    for (i = 0; i < 20; i++, coin++) {
        prog = coin->grid.z + lbl_1_bss_334;
        if (!coin->flags.live || prog < 0.0f) {
            continue;
        }
        if (prog >= 0.6f) {
            MBCoinMdlDispSet(coin->coinId, 0);
            coin->activeF = 0;
        } else {
            if (!coin->flags.shown) {
                MBCoinMdlDispSet(coin->coinId, 1);
                coin->flags.shown = 1;
                coin->flags.flying = 1;
            }
            fn_1_8420(coin->grid.x, prog, &coin->pos);
            MBCoinMdlPosSetV(coin->coinId, &coin->pos);
            coin->angle += 4.0f;
            MBCoinMdlRotSet(coin->coinId, 0.0f, coin->angle, 0.0f);
            if (prog < 0.1f) {
                MBCoinMdlAlphaSet(coin->coinId, 10.0f * prog);
            } else {
                MBCoinMdlAlphaSet(coin->coinId, 1.0f);
            }
        }
    }

    for (i = 0; i < 10; i++, rock++) {
        prog = rock->grid.z + lbl_1_bss_334;
        if (!rock->flags.live || prog < 0.0f) {
            continue;
        }
        if (prog >= 0.6f) {
            MBModelDispSet(rock->modelId, 0);
            rock->activeF = 0;
        } else {
            if (!rock->flags.shown) {
                MBModelDispSet(rock->modelId, 1);
                rock->flags.shown = 1;
                rock->flags.flying = 1;
            }
            fn_1_8420(rock->grid.x, prog, &rock->pos);
            W02PathMtxGet(prog, &tan, mtx);
            MBModelMtxSet(rock->modelId, mtx);
            MBModelPosSetV(rock->modelId, &rock->pos);
            if (prog < 0.1f) {
                MBModelTPLvlSet(rock->modelId, 10.0f * prog);
            } else {
                MBModelTPLvlSet(rock->modelId, 1.0f);
            }
        }
    }

    lbl_1_bss_334 += 0.0036666668f;
}

/* Coin event (space flag 0x10000000): the player and partner are posed for the event, the camera
   swings in on the start point, and the hit entries of bss_750 are set up (one per player). Hit
   entries get their coin share (outside mgComDispF with a player check), then run the hit timer
   (fn_1_7188 and the flight helpers) until fn_1_7C7C reports every entry done. Then the coins are
   added and fn_1_6AB0 runs when the total reaches lbl_1_bss_330. */
void fn_1_59AC(int playerNo, s16 id)
{
    static const HuVecF rot338 = {-20.0f, 0.0f, 0.0f};
    static const HuVecF rot344 = {-10.0f, 0.0f, 0.0f};
    static const s32 motTable[3] = {0xB00012, 0xAA007D, 0xAA003B};
    s32 timer;
    GMESID gmesId;
    s32 other;
    s16 winHelp;
    W02HIT *hit;
    HuVecF center;
    s16 winId;
    s16 model0;
    int addNum[8];
    HuVecF pos;
    int sign[8];
    W02COIN *coin;
    s32 i;
    W02PARTY *party;
    W02ROCK *rock;
    s32 coinSum;
    s32 j;

    other = MBPlayerOtherGet(playerNo);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 30);
    MBPlayerCmdMoveToPush(playerNo, 5, 30, lbl_1_bss_318[0].x - 300.0f, lbl_1_bss_318[0].y,
                          lbl_1_bss_318[0].z + 100.0f);
    MBPlayerCmdMoveToPush(other, 5, 30, lbl_1_bss_318[0].x - 100.0f - 300.0f, lbl_1_bss_318[0].y,
                          lbl_1_bss_318[0].z - 50.0f);
    MBPlayerCmdAngleSetPush(playerNo, 90.0f);
    MBPlayerCmdAngleSetPush(other, 90.0f);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);

    pos.x = lbl_1_bss_318[0].x + 200.0f - 300.0f;
    pos.y = lbl_1_bss_318[0].y + 100.0f;
    pos.z = lbl_1_bss_318[0].z;
    MBCameraPosViewSet(&pos, (HuVecF *)&rot338, NULL, 1600.0f, -1.0f, 30);
    MBCameraMotionWait();

    model0 = lbl_1_bss_888[0];
    fn_1_748(TRUE, TRUE);
    MBMotionSet(model0, 1, 0x40000001);
    MBModelRotYSet(model0, -30.0f);
    pos.x = lbl_1_bss_318[0].x + 100.0f;
    pos.y = lbl_1_bss_318[0].y + 150.0f;
    pos.z = lbl_1_bss_318[0].z;
    fn_1_794(model0, &pos);
    MBMotionShiftSet(model0, 3, 0.0f, 16.0f, 0x40000001);
    MBAudFXPlay(0x362);

    winId = MBWinCreate(1, 0x14000E, 8);
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(W02PlayerGrpGet(playerNo)), 0);
    }
    MBWinWait(winId);
    winId = MBWinCreate(1, 0x14000F, 8);
    MBWinWait(winId);
    MBWipeFadeOut();

    fn_1_748(FALSE, FALSE);
    MBStatusDispForceSetAll(0);

    center.x = 0.5f * (lbl_1_bss_318[0].x + lbl_1_bss_318[1].x);
    center.y = 300.0f + 0.5f * (lbl_1_bss_318[0].y + lbl_1_bss_318[1].y);
    center.z = 0.5f * (lbl_1_bss_318[0].z + lbl_1_bss_318[1].z);
    MBCameraPosViewSet(&center, (HuVecF *)&rot344, NULL, 1800.0f, -1.0f, -1);
    MBCameraMotionWait();

    hit = lbl_1_bss_750;
    for (i = 0; i < lbl_1_bss_33C; i++, hit++) {
        memset(hit, 0, sizeof(W02HIT));
        if (i == 0) {
            hit->playerNo = playerNo;
        } else {
            hit->playerNo = other;
        }
        for (j = 0; j < 3; j++) {
            (&hit->motA)[j] = MBPlayerMotionCreate(hit->playerNo, motTable[j]);
        }
        MBPlayerCommonMotionCreate(hit->playerNo, 0xB);
        hit->dir = i;
        if (lbl_1_bss_33C == 1) {
            hit->pos = lbl_1_bss_318[hit->dir];
        } else {
            hit->pos.x = lbl_1_bss_318[hit->dir].x;
            hit->pos.y = lbl_1_bss_318[hit->dir].y;
            if (i == 0) {
                hit->pos.z = lbl_1_bss_318[hit->dir].z + 75.0f;
            } else {
                hit->pos.z = lbl_1_bss_318[hit->dir].z - 75.0f;
            }
        }
        MBPlayerPosSetV(hit->playerNo, &hit->pos);
        MBPlayerRotYSet(hit->playerNo, (i != 0) ? -90.0f : 90.0f);
        MBPlayerMotionSet(hit->playerNo, hit->motB, 0x40000001);
    }

    lbl_1_bss_334 = -1.6f;
    fn_1_817C(MBRandMod(3));

    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        hit = lbl_1_bss_750;
        for (i = 0; i < lbl_1_bss_33C; i++, hit++) {
            hit->hitCount = (s32)(0.5f + W02RandRate(GwPlayer[hit->playerNo].comDif) * (f32)(lbl_1_bss_330 / lbl_1_bss_33C));
        }
    } else {
        lbl_1_bss_338 = 0;
        MBWipeFadeIn();
        winHelp = MBWinCreateHelp(0x140011);
        MBWinPadStkInsertMesSet(winHelp, 3, 0);
        gmesId = GMesCreate(1, 10, -1, -1);
        HuSprGrpDrawNoSet(GMesGet(gmesId)->grpId[0], 0x20);

        timer = 600;
        do {
            hit = lbl_1_bss_750;
            for (j = 0; j < lbl_1_bss_33C; j++, hit++) {
                fn_1_7188(j);
                MBPlayerPosSetV(hit->playerNo, &hit->pos);
            }
            fn_1_8634();
            fn_1_7E18();
            fn_1_7F94();
            if (timer >= 0) {
                timer--;
                if (timer >= 0) {
                    GMesDispSet(gmesId, 1, (timer + 59) / 60);
                } else {
                    lbl_1_bss_338 = 1;
                    GMesDispSet(gmesId, 2, -1);
                }
            }
            HuPrcVSleep();
            if (lbl_1_bss_338 != 0 && fn_1_7C7C()) {
                MBWinKill(winHelp);
                MBWipeFadeOut();
                break;
            }
        } while (1);
    }

    hit = lbl_1_bss_750;
    coinSum = 0;
    for (i = 0; i < lbl_1_bss_33C; i++, hit++) {
        MBPlayerMotionSet(hit->playerNo, 1, 0x40000001);
        for (j = 0; j < 3; j++) {
            MBPlayerMotionKill(hit->playerNo, (&hit->motA)[j]);
        }
        MBPlayerCommonMotionKill(hit->playerNo, 0xB);
        hit->dir = i;
        coinSum += hit->hitCount;
    }
    coin = lbl_1_bss_480;
    for (i = 0; i < 0x14; i++, coin++) {
        MBCoinMdlDispSet(coin->coinId, 0);
    }
    rock = lbl_1_bss_340;
    for (i = 0; i < 0xA; i++, rock++) {
        MBModelDispSet(rock->modelId, 0);
    }
    MBCameraPosViewSet(&center, (HuVecF *)&rot344, NULL, 1800.0f, -1.0f, -1);
    MBCameraMotionWait();

    hit = lbl_1_bss_750;
    for (i = 0; i < lbl_1_bss_33C; i++, hit++) {
        MBPlayerMotionSet(hit->playerNo, 1, 0x40000001);
        MBPlayerPosSetV(hit->playerNo, &lbl_1_bss_318[hit->dir]);
        MBPlayerRotYSet(hit->playerNo, 0.0f);
    }
    MBWipeFadeIn();
    memset(addNum, 0, sizeof(addNum));
    memset(sign, 0, sizeof(sign));
    hit = lbl_1_bss_750;
    for (i = 0; i < lbl_1_bss_33C; i++, hit++) {
        if (hit->hitCount > 0) {
            MBPlayerMotionShiftSet(hit->playerNo, 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[hit->playerNo].charNo, 0x1FD);
        } else {
            MBPlayerMotionShiftSet(hit->playerNo, 10, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[hit->playerNo].charNo, 0x207);
        }
        addNum[hit->playerNo] = hit->hitCount;
        sign[hit->playerNo] = 1;
    }
    MBCoinAddAllProcExec(0, addNum, sign, 1, 1, 0, 1);
    HuPrcSleep(30);
    if (coinSum >= lbl_1_bss_330) {
        fn_1_6AB0(playerNo);
    }
}

int fn_1_7C7C(void)
{
    W02HIT *hit = lbl_1_bss_750;
    int i;

    for (i = 0; i < lbl_1_bss_33C; i++, hit++) {
        if (hit->activeF != 0) {
            return 0;
        }
    }
    return 1;
}

/* Coin event cutscene (fn_1_59AC): wipes out, sets the player (and the partner, if any) to the
   start pose, shows the model pair and its party effect, aims the camera at the start point, and
   opens the message window. Then the players rotate and either the star exec runs (party mode) or
   a coin add with a motion. Last, the model pair sweeps 48 steps around the start point. */
void fn_1_6AB0(int playerNo)
{
    static const HuVecF camRot = {-20.0f, 0.0f, 0.0f};
    static const HuVecF partyOfs[2] = {{-300.0f, 0.0f, 100.0f}, {-400.0f, 0.0f, -50.0f}};
    s32 other;
    s16 *models = lbl_1_bss_888;
    s16 mdl0;
    s16 ids[2];
    s16 winId;
    HuVecF camPos;
    HuVecF pos;
    s32 grp;
    s32 n;
    s32 i;

    MBWipeFadeOut();
    n = 0;
    ids[n++] = playerNo;
    other = MBPlayerOtherGet(playerNo);
    if (other != -0xab) {
        ids[n++] = other;
    }

    for (i = 0; i < n; i++) {
        MBPlayerPosSet(ids[i], lbl_1_bss_318[0].x + partyOfs[i].x, lbl_1_bss_318[0].y + partyOfs[i].y,
                       lbl_1_bss_318[0].z + partyOfs[i].z);
        MBPlayerRotYSet(ids[i], 90.0f);
    }

    mdl0 = lbl_1_bss_888[0];
    fn_1_748(1, 1);
    MBMotionSet(mdl0, 1, 0x40000001);
    MBModelRotYSet(mdl0, -30.0f);
    pos.x = lbl_1_bss_318[0].x + 100.0f;
    pos.y = lbl_1_bss_318[0].y + 150.0f;
    pos.z = lbl_1_bss_318[0].z;
    MBModelPosSetV(mdl0, &pos);
    MBModelPosSetV(models[1], &pos);

    camPos.x = lbl_1_bss_318[0].x - 100.0f;
    camPos.y = lbl_1_bss_318[0].y + 100.0f;
    camPos.z = lbl_1_bss_318[0].z;
    MBCameraPosViewSet(&camPos, (HuVecF *)&camRot, NULL, 1600.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    MBMotionShiftSet(mdl0, 3, 0.0f, 16.0f, 0x40000001);

    if (GWPartyGet() != FALSE) {
        winId = MBWinCreate(1, 0x140010, 8);
    } else {
        winId = MBWinCreate(1, 0x140035, 8);
    }
    if (!GWTeamFGet()) {
        MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
    } else {
        MBWinInsertMesSet(winId, MBPlayerTagNameMesGet(W02PlayerGrpGet(playerNo)), 0);
    }
    MBWinWait(winId);
    for (i = 0; i < n; i++) {
        MBPlayerRotateStart(ids[i], 0, 30);
    }

    if (GWPartyGet() != FALSE) {
        if (!GWTeamFGet()) {
            MBStarGetExec(playerNo);
        } else {
            MBStarGetTeamExec(W02PlayerGrpGet(playerNo));
        }
    } else {
        HuPrcSleep(30);
        grp = W02PlayerGrpGet(playerNo);
        MBCoinAddExec(0, grp, 50, 1, 1, 0, 1, 1, 1, 1);
        for (i = 0; i < n; i++) {
            MBPlayerMotionSet(ids[i], 1, 0x40000001);
            MBPlayerMotionShiftSet(ids[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[ids[i]].charNo, 0x1FD);
        }
        HuPrcSleep(60);
    }
    for (i = 0; i < n; i++) {
        MBPlayerMotionShiftSet(ids[i], 1, 0.0f, 8.0f, 0x40000001);
    }

    fn_1_8D4(mdl0, &pos);

    fn_1_748(0, 0);
}

/* Picks the coin burst for arg->side: lists the live coins and rocks, then for 15 offsets k sweeps
   30 ticks along the bridge path (fn_1_8420) and counts the candidates within 120 units of the
   sweep point. The offset with the most coin hits and no rock hits wins; returns 1 if it is k 0. */
#pragma dont_inline on
int fn_1_77F0(W02BURSTARG *arg)
{
    W02BURSTENT ents[30];
    s32 counts[2];
    Vec out;
    Vec sweep;
    Vec diff;
    W02BURSTENT *e;
    u32 k;
    u32 r;
    f32 t;
    s32 other;
    s32 offs;
    s32 bestCount;
    s32 bestK;
    s32 tick;
    W02COIN *coin;
    s32 i;
    W02ROCK *rock;
    f32 u;
    f32 prog;
    s32 count;

    other = arg->side ^ 1;
    e = ents;
    coin = lbl_1_bss_480;
    i = 0;
    while (i < 0x14) {
        if (coin->flags.flying) {
            e->type = 0;
            e->grid = coin->grid;
            e++;
        }
        i++;
        coin++;
    }
    rock = lbl_1_bss_340;
    i = 0;
    while (i < 10) {
        if (rock->flags.flying) {
            e->type = 1;
            e->grid = rock->grid;
            e++;
        }
        i++;
        rock++;
    }
    count = e - ents;
    offs = MBRandMod(lbl_1_data_52C[GwPlayer[arg->playerNo].comDif] + 1) - lbl_1_data_52C[GwPlayer[arg->playerNo].comDif] / 2;

    bestCount = 0;
    bestK = 0;
    for (k = 0; k < 15; k++) {
        counts[0] = counts[1] = 0;
        e = ents;
        i = 0;
        while (i < count) {
            e->hit = 0;
            i++;
            e++;
        }
        for (r = 0; r < 30; r++) {
            t = (f32)(s32)r / 29.0f;
            sweep.x = lbl_1_bss_318[arg->side].x + t * (lbl_1_bss_318[other].x - lbl_1_bss_318[arg->side].x);
            u = t - 0.5f;
            sweep.y = 200.0f + ((lbl_1_bss_318[arg->side].y + t * (lbl_1_bss_318[other].y - lbl_1_bss_318[arg->side].y))
                                - 100.0f * (8.0f * (u * u)));
            tick = k + r + offs;
            e = ents;
            i = 0;
            while (i < count) {
                if (e->hit == 0) {
                    prog = 0.0036666668f * (f32)tick + (lbl_1_bss_334 + e->grid.z);
                    if (!(prog < 0.0f || prog >= 1.0f)) {
                        fn_1_8420(e->grid.x, prog, &out);
                        diff.x = out.x - sweep.x;
                        diff.y = out.y - sweep.y - 100.0f * 0.6f;
                        if (diff.x * diff.x + diff.y * diff.y < (100.0f * 1.2f) * (100.0f * 1.2f)) {
                            counts[e->type]++;
                            e->hit = 1;
                        }
                    }
                }
                i++;
                e++;
            }
        }
        if (counts[0] > bestCount && counts[1] == 0) {
            bestCount = counts[0];
            bestK = k;
        }
    }
    if (bestCount != 0 && bestK == 0) {
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

/* State machine of hit entry idx (bss_750), run each frame by the coin event. State 0 waits for a
   choice (pad, or fn_1_77F0 for a COM player) and then starts the jump; 1 and 2 are the rise
   (lerp along bss_318 plus a parabola) and the turn back; 3 to 5 are the rock hit (a sine arc,
   the turn, then wait for the motion to end). */
void fn_1_7188(int idx)
{
    s32 other;
    s32 pl;
    s32 choice;
    s32 pick;
    W02HIT *hit;
    s8 padNo;
    f32 t;
    f32 h;

    hit = &lbl_1_bss_750[idx];
    pl = hit->playerNo;
    padNo = GwPlayer[pl].padNo;
    pick = -1;
    switch (hit->activeF) {
    case 0:
        if (lbl_1_bss_338 == 0) {
            if (!GwPlayer[pl].comF) {
                choice = MBPadBtnADownOther(pl);
            } else {
                choice = fn_1_77F0((W02BURSTARG *)hit);
            }
        } else {
            choice = 0;
        }
        if (choice) {
            hit->activeF = 1;
            hit->waitT = 1;
            hit->waitMax = 30;
            MBPlayerMotionShiftSet(pl, hit->motC, 0.0f, 4.0f, 0);
            pick = -1;
            MBPlayerRotYSet(hit->playerNo, hit->dir ? -90.0f : 90.0f);
        }
        break;
    case 1:
        t = (f32)hit->waitT++ / (f32)(hit->waitMax - 1);
        other = hit->dir ^ 1;
        hit->pos.x = lbl_1_bss_318[hit->dir].x + t * (lbl_1_bss_318[other].x - lbl_1_bss_318[hit->dir].x);
        h = t - 0.5f;
        hit->pos.y = 200.0f + ((lbl_1_bss_318[hit->dir].y + t * (lbl_1_bss_318[other].y - lbl_1_bss_318[hit->dir].y))
                               - 100.0f * (8.0f * (h * h)));
        if (hit->waitT >= hit->waitMax) {
            hit->activeF = 2;
            hit->waitT = 0;
            hit->waitMax = 6;
            MBPlayerMotionShiftSet(pl, 2, 0.0f, 4.0f, 0x40000001);
            hit->dir = other;
            hit->rotY = hit->dir ? -90.0f : 90.0f;
        }
        break;
    case 2:
        t = (f32)hit->waitT++ / (f32)hit->waitMax;
        MBPlayerRotYSet(hit->playerNo, MBAngleLerp(MBPlayerRotYGet(hit->playerNo), hit->rotY, t));
        if (hit->waitT > hit->waitMax) {
            hit->activeF = 0;
            MBPlayerMotionShiftSet(pl, hit->motB, 0.0f, 4.0f, 0x40000001);
        }
        break;
    case 3:
        t = (f32)hit->waitT++ / (f32)hit->waitMax;
        hit->pos.x = hit->pos2.x + t * (lbl_1_bss_318[hit->dir].x - hit->pos2.x);
        hit->pos.y = (hit->pos2.y + t * (lbl_1_bss_318[hit->dir].y - hit->pos2.y)) + 100.0f * (1.5f * MBSinDeg(180.0f * t));
        if (hit->waitT > hit->waitMax) {
            hit->activeF = 4;
            hit->waitT = 0;
            hit->waitMax = 30;
            MBPlayerMotionShiftSet(pl, 11, 0.0f, 8.0f, 0x40000001);
            MBPlayerMotionSpeedSet(pl, 1.0f);
        }
        break;
    case 4:
        if (++hit->waitT > hit->waitMax) {
            hit->activeF = 5;
            MBPlayerMotionShiftSet(pl, hit->motA, 0.0f, 8.0f, 0);
        }
        break;
    case 5:
        if (MBPlayerMotionEndCheck(pl)) {
            hit->activeF = 0;
            MBPlayerMotionShiftSet(pl, hit->motB, 0.0f, 4.0f, 0x40000001);
        }
        break;
    }
}

/* Each live coin within 120 units (in x/z, height ignored apart from 60) of an active hit entry
   is collected: a random close hit entry gets the count and the coin is removed. */
void fn_1_7E18(void)
{
    W02HIT *hit;
    s32 j;
    W02COIN *got;
    s32 i;
    s32 cnt;
    W02COIN *coin;
    Vec diff;
    f32 mag;
    s32 list[8];

    coin = lbl_1_bss_480;
    for (i = 0; i < 0x14; i++, coin++) {
        if (coin->flags.flying) {
            cnt = 0;
            hit = lbl_1_bss_750;
            for (j = 0; j < lbl_1_bss_33C; j++, hit++) {
                if (hit->activeF == 1) {
                    PSVECSubtract((Vec *)&coin->pos, (Vec *)&hit->pos, &diff);
                    diff.y = diff.y - 100.0f * 0.6f;
                    diff.z = 0.0f;
                    mag = PSVECMag(&diff);
                    if (mag < 100.0f * 1.2f) {
                        list[cnt++] = j;
                    }
                }
            }
            if (cnt != 0) {
                j = list[MBRandMod(cnt)];
                got = &lbl_1_bss_480[i];
                MBCoinCollectEffCreate(&got->pos);
                MBCoinMdlDispSet(got->coinId, 0);
                got->activeF = 0;
                hit = &lbl_1_bss_750[j];
                hit->hitCount++;
            }
        }
    }
}

#pragma dont_inline on
/* Spawns one particle at pos in the first free data slot of the effect lbl_1_bss_268 (slots are
   free when dispF is 0): time 0, no 9, vel.x 100. Does nothing when no slot is free. */
void fn_1_9500(Vec *pos)
{
    MBEFFECTDATA *data;
    MBEFFECT *eff;
    s32 i;
    s16 effId;
    void *hook;
    MBEFFECT *effTmp;

    effId = lbl_1_bss_268;
    hook = Hu3DData[effId].hookData;
    effTmp = hook;
    eff = effTmp;
    data = eff->data;
    i = 0;
    while (i < eff->num) {
        if (data->dispF == 0) {
            break;
        }
        i++;
        data++;
    }
    if (i < eff->num) {
        data->dispF = 1;
        data->pos = *(HuVecF *)pos;
        data->time = 0;
        data->no = 9;
        data->vel.x = 100.0f;
    }
}

#pragma dont_inline reset

void fn_1_7CDC(W02HIT *hit, int side)
{
    Vec vec;

    hit->activeF = 3;
    hit->waitT = 0;
    hit->waitMax = 24;
    hit->pos2 = hit->pos;
    hit->dir = side;
    vec = *(Vec *)&hit->pos;
    vec.y += 50.0f;
    fn_1_9500(&vec);
    MBAudFXPlay(0x48F);
    omVibrate(hit->playerNo, 0x14, 4, 4);
    CharFXPlay(GwPlayer[hit->playerNo].charNo, 0x206);
}

/* Rock hit test of the coin event: a live rock within 120 units (x/z, with 60 taken off its
   height) of a live hit entry fires that entry: it records the side the rock is on, spawns a
   particle 50 above the hit point, and plays SE and rumble for the hit's player. */
void fn_1_7F94(void)
{
    W02ROCK *rock;
    W02HIT *hit;
    s32 seen;
    s32 side;
    Vec diff;
    f32 mag;
    s32 i;
    s32 j;

    rock = lbl_1_bss_340;
    for (i = 0; i < 10; i++, rock++) {
        if (rock->flags.flying) {
            seen = 0;
            hit = lbl_1_bss_750;
            for (j = 0; j < lbl_1_bss_33C; j++, hit++) {
                if (hit->activeF == 1) {
                    PSVECSubtract((Vec *)&rock->pos, (Vec *)&hit->pos, &diff);
                    diff.y = diff.y - 100.0f * 0.6f;
                    diff.z = 0.0f;
                    mag = PSVECMag(&diff);
                    if (mag < 100.0f * 1.2f) {
                        side = diff.x >= 0.0f ? 0 : 1;
                        fn_1_7CDC(hit, side);
                    }
                }
            }
        }
    }
}


/* Pair of the fire-rock event: the rock model follows the turn player while the process state is 0,
   then rises over the fire effect for 120 frames and fades out; the state becomes 2 and the process
   ends. The state is the process property word. */
void fn_1_C454(void)
{
    s32 playerNo = GwSystem.turnPlayerNo;
    HUPROCESS *prc = HuPrcCurrentGet();
    u32 i;
    s32 *state;
    W02FIRE *fire = &lbl_1_bss_20C;
    HuVecF vec;
    HuVecF pos;
    Mtx mtx;
    MBMODELID model;
    s32 sfx;
    MBEFFECT *eff;
    f32 rotY;
    f32 t;
    s16 effId;
    void *hook;
    MBEFFECT *effTmp;

    state = prc->property;
    model = MBModelCreate(0xF20019, NULL, 0);
    MBModelAttrSet(model, 0x40000002);
    while (*state == 0) {
        rotY = MBPlayerRotYGet(playerNo);
        MBPlayerPosGet(playerNo, &pos);
        MBMtxRot(mtx, 0.0f, rotY, 0.0f);
        PSMTXMultVec(mtx, &W02_offsetC454, &vec);
        PSVECAdd(&vec, &pos, &vec);
        MBModelPosSetV(model, &vec);
        MBModelRotYSet(model, rotY);
        HuPrcVSleep();
    }
    MBEffectDispSet2(fire->effId[3], 1);
    effId = fire->effId[3];
    hook = Hu3DData[effId].hookData;
    effTmp = hook;
    eff = effTmp;
    eff->hookData = (void *)(s32)model;
    sfx = MBAudFXPlay(0x1E);
    for (i = 0; i < 120; i++) {
        t = (f32)(s32)i / 119.0f;
        vec.y = 80.0f + pos.y + 100.0f * (3.0f * MBSinDeg(90.0f * t));
        MBModelPosSetV(model, &vec);
        HuPrcVSleep();
    }
    eff->time = 1;
    MBModelAttrReset(model, 0x40000002);
    HuPrcSleep(18);
    MBWipeWhiteFadeOutTime(1);
    MBAudFXStop(sfx);
    *state = 2;
    MBModelKill(model);
    HuPrcEnd();
}

/* Dragon space event: the players and the fire model gather at the masu, the dragon model moves
   through the players' positions while they are rotated towards it, then fn_1_E7F0 and fn_1_EB6C
   carry the players out and the event ends with the players placed on the flagged path. */
void fn_1_E1C8(int playerNo, s16 id)
{
    W02FBALL *fb = &lbl_1_bss_1A0;
    Vec offs[2];
    Vec corner[2];
    Vec masuPos;
    Vec pos;
    Vec dragonPos;
    Vec firePos;
    Vec vec14;
    s16 ids[3];
    f32 ang;
    f32 t;
    s32 count;
    s32 i;
    s32 j;
    s32 other;
    s16 path;

    MBStatusDispSetAll(0);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }

    count = 0;
    ids[count++] = playerNo;
    other = MBPlayerOtherGet(playerNo);
    if (other != -171) {
        ids[count++] = other;
    }
    ids[count] = -1;
    MBMasuPosGet(id, &masuPos);

    for (i = 0; i < count; i++) {
        MBPlayerPosGet(ids[i], &pos);
        PSVECSubtract(&pos, &masuPos, &offs[i]);
    }

    MBCameraFocusModelSet(-1);
    Hu3DModelObjPosGet(MBModelIDGet(fb->models[0]), lbl_1_data_658, &firePos);
    PSVECSubtract(&firePos, &masuPos, &vec14);
    ang = 180.0 * (atan2(vec14.x, vec14.z) / 3.141592653589793);
    for (i = 0; i < count; i++) {
        MBPlayerRotateStart(ids[i], (s16)ang, 15);
    }

    MBModelAttrReset(fb->models[0], 0x40000002);
    if (count == 1) {
        MBMotionStartEndSet(fb->models[0], 0, (s16)(MBMotionMaxTimeGet(fb->models[0]) - 36.0f));
    }
    MBAudFXPlay(0x494);

    for (i = 0; i < 60U; i++) {
        t = i / 59.0f;
        Hu3DModelObjPosGet(MBModelIDGet(fb->models[0]), lbl_1_data_65F, &dragonPos);
        for (j = 0; j < count; j++) {
            PSVECAdd(&dragonPos, &offs[j], &pos);
            MBPlayerPosSetV(ids[j], &pos);
        }
        MBMasuPosSetV(id, &dragonPos);
        HuPrcVSleep();
    }

    for (i = 0; i < count; i++) {
        MBPlayerDispSet(ids[i], 0);
    }
    MBCameraMasuViewSet(id, &W02_camRotFire, &W02_camOffsetFire, 3500.0f, -1.0f, 30);
    MBCameraMotionWait();
    Hu3DModelObjPosGet(MBModelIDGet(fb->models[0]), lbl_1_data_658, &firePos);
    HuPrcSleep(30);
    for (i = 0; i < count; i++) {
        MBPlayerPosSetV(ids[i], &firePos);
        MBPlayerRotYSet(ids[i], 0.0f);
    }

    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 0x32);
    MBPlayerCmdCallPush(playerNo, fn_1_E7F0, 0, 0);
    MBPlayerCmdCallPush(other, fn_1_E7F0, 1, 0);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);

    MBWipeFadeOut();
    MBModelAttrSet(fb->models[0], 0x40000002);
    MBMotionTimeSet(fb->models[0], 0.0f);
    MBMasuPosSetV(id, &masuPos);

    for (i = 0; i < 2; i++) {
        MBEffectDispSet2(fb->effSpark[i], 0);
        W02EffectGet(fb->effSpark[i])->mode = 0;
    }

    path = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBCameraMasuViewSet(path, MBCameraPlayerViewAngleGet(2), MBCameraPlayerViewOfsGet(), 2000.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBPlayerPosSetV(playerNo, &pos);
    MBPlayerCommonMotionCreate(playerNo, 0x1c);
    MBPlayerCommonMotionCreate(playerNo, 0x0b);
    if (other != -171) {
        GwPlayer[other].masuIdNext = path;
        MBPlayerPosSetV(other, &pos);
        MBPlayerCommonMotionCreate(other, 0x1c);
        MBPlayerCommonMotionCreate(other, 0x0b);
    }

    MBPlayerPosFix(-1, path, 1);
    MBWipeFadeIn();
    MBPlayerPosFixCorner(path, ids, corner);

    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdWaitPush(other, 0x3c);
    MBPlayerCmdCallPush(playerNo, fn_1_EB6C, (s32)&corner[0], 0);
    MBPlayerCmdCallPush(other, fn_1_EB6C, (s32)&corner[1], 0);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    HuPrcSleep(120);

    for (i = 0; i < count; i++) {
        GwPlayer[ids[i]].masuId = path;
    }
    MBModelBiriQKill(MBPlayerModelGet(playerNo));
    if (other != -171) {
        MBModelBiriQKill(MBPlayerModelGet(other));
    }
}

/* Dragon grab, player part: the player is shown and turned by the biriq model, the spark and
   flame effects of slot idx follow it; the player is carried along the direction bss_188 over 54
   frames while it is rotated around that axis. */
const GXColor W02_colE7F0 = {0, 0, 0, 255};

void fn_1_E7F0(int playerNo, int idx)
{
    W02FBALL *fb = &lbl_1_bss_1A0;
    Mtx mtx;
    Mtx rot;
    HuVecF pos;
    Quaternion q;
    Vec cross;
    HuVecF dirN;
    HuVecF up;
    GXColor col;
    MBEFFECT *eff;
    s16 effId;
    GXColor *colP;
    void *hook;
    f32 t;
    u32 i;

    MBPlayerPosGet(playerNo, &pos);
    MBAudFXPlay(0x495);
    MBEffectDispSet2(fb->effFlame[idx], 1);
    Hu3DModelPosSetV(fb->effFlame[idx], &pos);
    HuPrcSleep(60);
    MBPlayerPosFixSnapSet(playerNo, 0);
    MBModelBiriQCreate(MBPlayerModelGet(playerNo));
    col = W02_colE7F0;
    colP = &col;
    MBModelBiriQColorSet(MBPlayerModelGet(playerNo), 0, 1.0f, colP);
    MBPlayerRotYSet(playerNo, 0.0f);
    MBPlayerDispSet(playerNo, 1);
    MBEffectDispSet2(fb->effSpark[idx], 1);
    effId = fb->effSpark[idx];
    hook = Hu3DData[effId].hookData;
    eff = hook;
    eff->time = playerNo;
    Hu3DModelPosSetV(fb->effSpark[idx], &pos);
    MBCameraQuakeSet(18, 500.0f);
    MBAudFXPlay(0x496);
    omVibrate(playerNo, 0x14, 4, 4);
    for (i = 0; i < 54; i++) {
        t = (f32)(s32)i / 53.0f;
        pos.x = pos.x + 100.0f * (0.8f * lbl_1_bss_188.x);
        pos.y = pos.y + 100.0f * (0.8f * lbl_1_bss_188.y);
        pos.z = pos.z + 100.0f * (0.8f * lbl_1_bss_188.z);
        MBPlayerPosSetV(playerNo, &pos);
        PSVECCrossProduct(&W02_vecUp3980, &lbl_1_bss_188, &cross);
        PSVECNormalize(&W02_vecUp3980, &up);
        PSVECNormalize(&lbl_1_bss_188, &dirN);
        C_QUATRotAxisRad(&q, &cross, W02AcosF(PSVECDotProduct(&up, &dirN)));
        PSMTXQuat(mtx, &q);
        MBMtxRotAxisDeg(rot, 'y', 1440.0f * t);
        PSMTXConcat(mtx, rot, mtx);
        MBPlayerMtxSet(playerNo, mtx);
        HuPrcVSleep();
    }
}

#pragma dont_inline on
/* Binds the model modelId to the first idle smoke effect of bss_1A0 (mode 0) and shows it.
   Returns the effect index, or -1 when both are busy. */
s16 fn_1_F9B8(s16 modelId)
{
    s32 i;
    W02FBALL *fb = &lbl_1_bss_1A0;
    MBEFFECT *eff;
    s16 effId;
    void *hook;
    MBEFFECT *effTmp;

    for (i = 0; i < 2; i++) {
        effId = fb->effSmoke[i];
        hook = Hu3DData[effId].hookData;
        effTmp = hook;
        eff = effTmp;
        if (eff->mode == 0) {
            break;
        }
    }
    if (i >= 2) {
        return -1;
    }
    eff->hookData = (void *)(s32)modelId;
    MBEffectDispSet2(fb->effSmoke[i], 1);
    return i;
}

#pragma dont_inline reset

#pragma dont_inline on
/* Marks the smoke effect idx of bss_1A0 (time 1) so that its effect process ends. */
void fn_1_FA70(int idx)
{
    W02FBALL *fb = &lbl_1_bss_1A0;
    s16 id = fb->effSmoke[idx];
    void *raw = Hu3DData[id].hookData;
    MBEFFECT *eff = raw;

    eff->time = 1;
}

#pragma dont_inline reset

const Quaternion W02_identEB6C = {0.0f, 0.0f, 0.0f, 1.0f};
const HuVecF W02_dn3E38 = {0.0f, -100.0f, 0.0f};

/* Same as fn_1_9500 with the particle speed given: vel.x is 100 * speed. Unused. */
void fn_1_9428(Vec *pos, f32 speed)
{
    MBEFFECTDATA *data;
    MBEFFECT *eff;
    s32 i;

    eff = W02EffectGet(lbl_1_bss_268);
    data = eff->data;
    i = 0;
    while (i < eff->num) {
        if (data->dispF == 0) {
            break;
        }
        i++;
        data++;
    }
    if (i < eff->num) {
        data->dispF = 1;
        data->pos = *(HuVecF *)pos;
        data->time = 0;
        data->no = 9;
        data->vel.x = 100.0f * speed;
    }
}

static inline GXColor *W02BiriColorGet(GXColor *col)
{
    *col = W02_colE7F0;
    return col;
}

static inline void W02BiriColorSet(int playerNo, f32 alpha)
{
    GXColor col;

    MBModelBiriQColorSet(MBPlayerModelGet(playerNo), 0, alpha, W02BiriColorGet(&col));
}

/* Dragon flight, player part: the player flies a quadratic Bezier curve to dest (the start is
   above and behind dest), turning with the path, then slerps back to upright over 30 frames while
   it sways; a smoke effect is bound for the flight and released at the end. */
void fn_1_EB6C(int playerNo, s32 arg)
{
    HuVecF *dest = (HuVecF *)arg;
    Mtx mtx;
    Mtx rot;
    HuVecF out;
    HuVecF ctrlA;
    HuVecF ctrlB;
    HuVecF ctrlC;
    HuVecF p;
    Vec d;
    Quaternion q0;
    Quaternion qs;
    Quaternion q;
    Vec axis;
    Vec dirN;
    Vec up;
    s16 smoke;
    s32 i;
    f32 t;

    smoke = fn_1_F9B8(MBPlayerModelGet(playerNo));
    ctrlA.x = dest->x;
    ctrlA.y = dest->y + 1200.0f;
    ctrlA.z = dest->z - 2000.0f;
    ctrlB.x = dest->x;
    ctrlB.y = 500.0f + dest->y;
    ctrlB.z = dest->z - 500.0f;
    ctrlC.x = dest->x;
    ctrlC.y = 100.0f + dest->y;
    ctrlC.z = dest->z - 500.0f;
    p = ctrlA;
    for (i = 1; i < 30U; i++) {
        t = (f32)i / 29.0f;
        MBBezierCalcV(&ctrlA, &ctrlB, &ctrlC, &out, t);
        PSVECSubtract((Vec *)&out, (Vec *)&p, &d);
        MBPlayerPosSetV(playerNo, &out);
        p = out;
        PSVECCrossProduct(&W02_vecUp3980, &d, &axis);
        PSVECNormalize(&W02_vecUp3980, &up);
        PSVECNormalize(&d, &dirN);
        C_QUATRotAxisRad(&q, &axis, W02AcosF(PSVECDotProduct(&up, &dirN)));
        PSMTXQuat(mtx, &q);
        MBMtxRotAxisDeg(rot, 'y', 1440.0f * t);
        PSMTXConcat(mtx, rot, mtx);
        MBPlayerMtxSet(playerNo, mtx);
        HuPrcVSleep();
    }
    fn_1_9428(&ctrlC, 5.0f);
    MBCameraQuakeSet(6, 500.0f);
    C_QUATMtx(&q0, mtx);
    MBPlayerMotionSet(playerNo, 0x1C, 0);
    for (i = 0; i < 30U; i++) {
        t = (f32)i / 29.0f;
        out.x = ctrlC.x + t * (dest->x - ctrlC.x);
        out.y = (ctrlC.y + t * (dest->y - ctrlC.y)) + 100.0f * (2.0f * MBSinDeg(180.0f * t));
        out.z = ctrlC.z + t * (dest->z - ctrlC.z);
        MBPlayerPosSetV(playerNo, &out);
        p = out;
        C_QUATSlerp(&q0, &W02_identEB6C, &qs, t);
        PSMTXQuat(mtx, &qs);
        MBPlayerMtxSet(playerNo, mtx);
        W02BiriColorSet(playerNo, 1.0f - t);
        HuPrcVSleep();
    }
    PSMTXIdentity(mtx);
    MBPlayerMtxSet(playerNo, mtx);
    MBPlayerPosSetV(playerNo, dest);
    MBPlayerMotionShiftSet(playerNo, 0xB, 0.0f, 4.0f, 0x40000001);
    fn_1_FA70(smoke);
}

/* Unused particle update. */
void fn_1_3E38(MBEFFECTDATA *data, W02EFFA *fx)
{
    HuVecF lerp;
    HuVecF off;
    Quaternion q;
    Mtx mtx;
    f32 t;
    f32 phi;
    f32 rad;

    t = (f32)MBRandMod(0x10000000) * 3.7252903e-09f;
    lerp.x = fx->pos2.x + t * (fx->pos.x - fx->pos2.x);
    lerp.y = fx->pos2.y + t * (fx->pos.y - fx->pos2.y);
    lerp.z = fx->pos2.z + t * (fx->pos.z - fx->pos2.z);
    C_QUATSlerp(&fx->quat2, &fx->quat, &q, t);
    PSMTXQuat(mtx, &q);
    phi = 360.0f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f);
    rad = 100.0f * (7.0f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f));
    off.x = rad * MBCosDeg(phi);
    off.y = -1000.0f;
    off.z = rad * MBSinDeg(phi);
    PSMTXMultVec(mtx, &off, &data->vel);
    mtx[0][3] = lerp.x;
    mtx[1][3] = lerp.y;
    mtx[2][3] = lerp.z;
    PSMTXMultVec(mtx, &W02_dn3E38, &data->pos);
}

/* Rock hit of the coin event, same as the fire part of fn_1_7F94 with the side given: fires the
   hit entry, spawns a particle 50 above it, plays SE and rumble and the character's effect. */


/* Particle effect hook (no caller): on the first call every particle gets a random x offset
   (-300..300), a random animation time and speed, a random scale (400..500) and the colour of
   lbl_1_data_6DA; then every frame particles rise by 6.67, and a particle that was paused is
   reset to its start height. */
void fn_1_132D8(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    s32 i;

    if (eff->mode == 0) {
        eff->attr = eff->attr | 8;
        data = eff->data;
        for (i = 0; i < eff->num; i++, data++) {
            data->pos.x = 100.0f * (6.0f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f)) - 300.0f;
            data->pos.y = data->vel.y = 0.0f;
            data->pos.z = 0.0f;
            data->animTime = (f32)MBRandMod(MBEffectUnkTotalGet(eff->anim, 0));
            data->animSpeed = 0.1f + 0.4f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f);
            data->alpha = 0;
            data->dispF = 1;
            data->pauseF = 0;
            data->scale = 400.0f + 100.0f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f);
            data->color = *(GXColor *)lbl_1_data_6DA;
        }
        eff->mode = 1;
        eff->time = 0;
    }
    data = eff->data;
    for (i = 0; i < eff->num; i++, data++) {
        if (data->pauseF != 0) {
            data->animTime = 0.0f;
            data->animSpeed = 0.5f;
            data->alpha = 0;
            data->dispF = 1;
            data->pauseF = 0;
            data->pos.y = data->vel.y;
        }
        data->pos.y += 6.6666669845581055f;
    }
}


/* Koopa time: every player standing on masuId gets the common motion 0xE (time 20, speed 0)
   and its character's voice flag cleared. */
void fn_1_15590(s16 masuId)
{
    s32 list[8];
    s32 n = 0;
    s32 i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (GwPlayer[i].masuId == masuId) {
            list[n++] = i;
        }
    }
    for (i = 0; i < n; i++) {
        CharModelVoiceFlagSet(GwPlayer[list[i]].charNo, 0);
        MBPlayerCommonMotionCreate(list[i], 0xE);
        MBPlayerMotionSet(list[i], 0xE, 0);
        MBPlayerMotionTimeSet(list[i], 20.0f);
        MBPlayerMotionSpeedSet(list[i], 0.0f);
    }
}

/* Linear interpolation: dst = a + (b - a) * t. */
void fn_1_1A770(HuVecF *a, HuVecF *b, HuVecF *dst, float t)
{
    HuVecF d;

    PSVECSubtract(b, a, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(a, &d, dst);
}

/* Trapezoid rule over [a, b] in 10 steps: fn(arg1..arg4, x) is the integrand. */
f32 fn_1_16AE0(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b
)
{
    f32 sum;
    f32 x;
    f32 h;
    s32 i;
    s32 n;

    n = 10;
    h = (b - a) / (f32)n;
    x = a;
    sum = 0.0f;
    for (i = 0; i < n - 1; i++) {
        x += h;
        sum += fn(arg1, arg2, arg3, arg4, x);
    }
    sum = (0.5 * h) * (2.0 * sum + (fn(arg1, arg2, arg3, arg4, a) + fn(arg1, arg2, arg3, arg4, b)));
    return sum;
}

/* Trapezoid rule over [a, b] in n steps: fn(arg1, arg2, x) is the integrand. */
f32 fn_1_16C80(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 a,
    f32 b,
    s32 steps
)
{
    f32 sum;
    f32 x;
    f32 h;
    s32 i;
    s32 n;

    n = steps;
    h = (b - a) / (f32)n;
    x = a;
    sum = 0.0f;
    for (i = 0; i < n - 1; i++) {
        x += h;
        sum += fn(arg1, arg2, x);
    }
    sum = (0.5f * h) * (2.0 * sum + (fn(arg1, arg2, a) + fn(arg1, arg2, b)));
    return sum;
}

/* Romberg-style Simpson estimate over [a, b]: trapezoid T for 1, 2, 4, 8 intervals
   (refined by midpoints), each step gives S = (T + 2 * new midpoint sum) / 3;
   returns the S of the last step (16 intervals). */
f32 fn_1_16E04(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b
)
{
    f32 sum;
    f32 h;
    f32 t;
    f32 s;
    s32 i;
    s32 n;
    s32 limit;

    limit = 10;
    s = 0.0f;
    h = b - a;
    t = 0.5f * (h * (fn(arg1, arg2, arg3, arg4, a) + fn(arg1, arg2, arg3, arg4, b)));
    for (n = 1; n <= limit; n <<= 1) {
        sum = 0.0f;
        for (i = 1; i <= n; i++) {
            sum += fn(arg1, arg2, arg3, arg4, a + h * ((f32)i - 0.5f));
        }
        sum *= h;
        s = (t + 2.0f * sum) * (1.0f / 3.0f);
        h *= 0.5f;
        t = 0.5f * (t + sum);
    }
    return s;
}

/* Romberg-style Simpson estimate over [a, b] with a 2-int integrand; the step
   count limit (arg3) bounds the midpoint refinement (see fn_1_16E04). */
f32 fn_1_1700C(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 a,
    f32 b,
    s32 limit
)
{
    f32 sum;
    f32 h;
    f32 t;
    f32 s;
    s32 i;
    s32 n;

    s = 0.0f;
    h = b - a;
    t = 0.5f * (h * (fn(arg1, arg2, a) + fn(arg1, arg2, b)));
    for (n = 1; n <= limit; n <<= 1) {
        sum = 0.0f;
        for (i = 1; i <= n; i++) {
            sum += fn(arg1, arg2, a + h * ((f32)i - 0.5f));
        }
        sum *= h;
        s = (t + 2.0f * sum) * (1.0f / 3.0f);
        h *= 0.5f;
        t = 0.5f * (t + sum);
    }
    return s;
}

/* Newton solve of Integral(0..x) fn = b from start x = a. The integral is the
   Simpson estimate of fn_1_16E04 (10 refinement levels, lower bound 0); the
   derivative fn(x) is floored at 1.0 when |fn(x)| < 0.1. Returns x after at
   most maxIter steps or when a step no longer moves x. */
f32 fn_1_171F8(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b,
    s32 maxIter
)
{
    f32 diff;
    f32 prev;
    f32 eps = 0.1f;
    s32 iter = 0;
    f32 g;

    do {
        diff = fn_1_16E04(fn, arg1, arg2, arg3, arg4, 0.0, a) - b;
        if (fabs(g = fn(arg1, arg2, arg3, arg4, a)) < eps) {
            g = 1.0f;
        }
        prev = a;
        a -= diff / g;
        iter++;
        if (a == prev) {
            break;
        }
    } while (iter < maxIter);
    return a;
}

/* Newton solve of Integral(0..x) fn = b from start x = a, with the integral a
   10-step trapezoid rule (fn_1_16AE0 shape, lower bound 0). Same step rules as
   fn_1_171F8: |fn(x)| below 0.1 is floored to 1.0; stops after maxIter steps or
   when x no longer moves. */
f32 fn_1_17518(
    f32 (*fn)(),
    s32 arg1,
    s32 arg2,
    s32 arg3,
    s32 arg4,
    f32 a,
    f32 b,
    s32 maxIter
)
{
    f32 diff;
    f32 prev;
    f32 eps = 0.1f;
    s32 iter = 0;
    f32 g;

    do {
        diff = fn_1_16AE0(fn, arg1, arg2, arg3, arg4, 0.0, a) - b;
        if (fabs(g = fn(arg1, arg2, arg3, arg4, a)) < eps) {
            g = 1.0f;
        }
        prev = a;
        a -= diff / g;
        iter++;
        if (a == prev) {
            break;
        }
    } while (iter < maxIter);
    return a;
}

/* Newton solve of Integral(0..x) fn = b from start x = a, with the integral a
   maxStep-step trapezoid rule (lower bound 1 here). Each step floors |fn(x)| below 0.1
   to 1.0; stops after maxStep steps or when x no longer moves. */
f32 fn_1_177CC(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 a,
    f32 b,
    s32 maxStep
)
{
    f32 diff;
    f32 prev;
    f32 eps = 0.1f;
    s32 iter = 0;
    f32 g;

    do {
        diff = fn_1_16C80(fn, arg1, arg2, 1.0, a, maxStep) - b;
        if (fabs(g = fn(arg1, arg2, a)) < eps) {
            g = 1.0f;
        }
        prev = a;
        a -= diff / g;
        iter++;
        if (a == prev) {
            break;
        }
    } while (iter < maxStep);
    return a;
}

/* Secant solve of Integral(lo..x) fn = target from two starts x0 and x1. The
   integral is the Simpson estimate of fn_1_16E04 with maxStep refinement levels;
   maxStep also caps the secant iterations. Stops when the function values or
   the x values stop changing by more than 1e-4. */
f32 fn_1_17A54(
    f32 (*fn)(s32, s32, f32),
    s32 arg1,
    s32 arg2,
    f32 lo,
    f32 x0,
    f32 x1,
    f32 target,
    s32 maxStep
)
{
    s32 k;
    f32 xa;
    f32 xb;
    f32 fa;
    f32 fb;
    f32 next;
    f32 eps = 0.0001f;

    xa = x0;
    xb = x1;
    fa = fn_1_1700C(fn, arg1, arg2, lo, xa, maxStep) - target;
    for (k = 0; k < maxStep; k++) {
        fb = fn_1_1700C(fn, arg1, arg2, lo, xb, maxStep) - target;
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

/* Weighted sum of four values at parameter u: quadratic in u, coefficients from the rodata
 * constants 3, -9, 6, -3, 9, -12; used by fn_1_17F3C. */
#pragma dont_inline on
f32 fn_1_1828C(f32 p1, f32 p2, f32 p3, f32 p4, f32 u)
{
    f32 u2 = u * u;

    return (3.0f * u2) * p4
         + (p3 * ((-9.0f * u2) + (6.0f * u))
            + (p1 * (((-3.0f * u2) - (6.0f * u)) - 3.0f)
               + p2 * (3.0f + ((9.0f * u2) - (12.0f * u)))));
}
#pragma dont_inline reset

/* Speed of the cubic segment p1..p4 at t: the length of the derivative vector,
   built per axis by fn_1_1828C. */
f32 fn_1_17F3C(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t)
{
    HuVecF d;

    d.x = fn_1_1828C(p1->x, p2->x, p3->x, p4->x, t);
    d.y = fn_1_1828C(p1->y, p2->y, p3->y, p4->y, t);
    d.z = fn_1_1828C(p1->z, p2->z, p3->z, p4->z, t);
    return PSVECMag(&d);
}

/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis (odd in its argument). End points are repeated. */
/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis (odd in its argument). End points are repeated. */
/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis (odd in its argument). End points are repeated. */
/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis (odd in its argument). End points are repeated. */
/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis (odd in its argument). End points are repeated. */
/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis (odd in its argument). End points are repeated. */
/* Tangent of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * dN(t - i) for i = -2 .. n + 1, where dN is the derivative of
   the cubic B-spline basis with its sign flipped for u >= 0 (end points repeated). */
void fn_1_18C80(HuVecF *pts, s32 n, HuVecF *out, f32 t)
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
        a = u < 0.0f ? -u : u;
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

/* Speed of the B-spline curve through pts at t: the length of its tangent
   (fn_1_18C80), or the squared length when that is not positive. */
/* Speed of the B-spline curve through pts at t: the length of its tangent
   (fn_1_18C80), or the squared length when that is not positive. */
f32 fn_1_17FF8(HuVecF *pts, s32 n, f32 t)
{
    HuVecF d;
    f32 len2;

    fn_1_18C80(pts, n, &d, t);
    len2 = d.z * d.z + (d.x * d.x + d.y * d.y);
    return sqrtf(len2);
}

/* Speed of the Hermite segment p1..p4 at t: the length of the per-axis slope
   (MBHermiteCalcSlope) vector. Same shape as fn_1_17F3C for the Bezier case. */
f32 fn_1_18148(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, f32 t)
{
    HuVecF d;

    d.x = MBHermiteCalcSlope(p1->x, p2->x, p3->x, p4->x, t);
    d.y = MBHermiteCalcSlope(p1->y, p2->y, p3->y, p4->y, t);
    d.z = MBHermiteCalcSlope(p1->z, p2->z, p3->z, p4->z, t);
    return PSVECMag(&d);
}

/* Cubic Bezier value of four scalars p1..p4 at t (Bernstein weights (1-t)^3,
   3t(1-t)^2, 3t^2(1-t), t^3). */
#pragma dont_inline on
f32 fn_1_18204(f32 p1, f32 p2, f32 p3, f32 p4, f32 t)
{
    f32 v = 1.0f - t;

    return p4 * (t * (t * t))
         + (p3 * (v * ((3.0f * t) * t))
            + (p1 * (v * (v * v)) + p2 * (v * ((3.0f * t) * v))));
}
#pragma dont_inline reset

/* Cubic Bezier point of four HuVecF control points at t, written per axis by
   fn_1_18204. */
/* Cubic Bezier point of four HuVecF control points at t, per axis with the Bernstein weights of
 * fn_1_18204. */
static inline f32 W02BezierAxis(f32 a, f32 b, f32 c, f32 d, f32 t)
{
    f32 v = 1.0f - t;

    return d * (t * (t * t))
         + (c * (v * ((3.0f * t) * t)) + (a * (v * (v * v)) + b * (v * ((3.0f * t) * v))));
}

void fn_1_18364(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t)
{
    dst->x = W02BezierAxis(p1->x, p2->x, p3->x, p4->x, t);
    dst->y = W02BezierAxis(p1->y, p2->y, p3->y, p4->y, t);
    dst->z = W02BezierAxis(p1->z, p2->z, p3->z, p4->z, t);
}

/* Tangent of the cubic Bezier of four HuVecF control points at t, per axis with the weights of
 * fn_1_1828C. */
static inline f32 W02BezierSlopeAxis(f32 a, f32 b, f32 c, f32 d, f32 t)
{
    f32 u2 = t * t;

    return (3.0f * u2) * d
         + (c * ((-9.0f * u2) + (6.0f * t))
            + (a * (((-3.0f * u2) - (6.0f * t)) - 3.0f)
               + b * (3.0f + ((9.0f * u2) - (12.0f * t)))));
}

void fn_1_18624(HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *p4, HuVecF *dst, f32 t)
{
    dst->x = W02BezierSlopeAxis(p1->x, p2->x, p3->x, p4->x, t);
    dst->y = W02BezierSlopeAxis(p1->y, p2->y, p3->y, p4->y, t);
    dst->z = W02BezierSlopeAxis(p1->z, p2->z, p3->z, p4->z, t);
}

/* Position of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * N(t - i) for i = -2 .. n + 1 (end points repeated), with N the
   cubic B-spline basis (support |u| < 2). */
/* Position of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * N(t - i) for i = -2 .. n + 1 (end points repeated), with N the
   cubic B-spline basis (support |u| < 2). */
/* Position of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * N(t - i) for i = -2 .. n + 1 (end points repeated), with N the
   cubic B-spline basis (support |u| < 2). */
/* Position of the uniform cubic B-spline through pts[0..n-1] at t: the sum of
   pts[clamp(i)] * N(t - i) for i = -2 .. n + 1 (end points repeated), with N the
   cubic B-spline basis (support |u| < 2). */
void fn_1_189D4(HuVecF *pts, s32 n, HuVecF *out, f32 t)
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
        a = u < 0.0f ? -u : u;
        if (a >= 0.0f && a <= 1.0f) {
            w = (4.0f + (a * (3.0f * a * a) - 6.0f * a * a)) / 6.0f;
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

/* de Casteljau point of the n control points pts at t: a work copy is folded
   down (p[j] += t * (p[j+1] - p[j])) and its first point is written to out. */
static inline void *W01Alloc(int size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
}
void fn_1_18F04(HuVecF *pts, s32 n, HuVecF *out, f32 t)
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

/* Cox-de Boor B-spline basis N(i, k) at x over the knot array lbl_1_bss_8B8.
   Degree 0 is the half-open interval test T[i] <= x < T[i + 1]; higher degrees
   blend the two lower-degree bases, each term guarded against a zero span. */
/* Cox-de Boor B-spline basis N(i, k) at x over the knot array lbl_1_bss_8B8
   (W02KNOT). Degree 0 is the half-open test T[i] <= x < T[i + 1]; higher degrees
   blend the two lower-degree bases, each term guarded against a zero span. */
#define W02KNOT(j) (((f32 *)lbl_1_bss_8B8)[j])
/* Cox-de Boor B-spline basis N(i, k) at x over the knot array lbl_1_bss_8B8
   (W02KNOT). Degree 0 is the half-open test T[i] <= x < T[i + 1]; higher degrees
   blend the two lower-degree bases, each term guarded against a zero span. */
#define W02KNOT(j) (((f32 *)lbl_1_bss_8B8)[j])
f32 fn_1_19074(s32 i, s32 k, f32 x)
{
    f32 left;
    f32 right;
    f32 d;

    if (k == 0) {
        if (x >= W02KNOT(i)) {
            if (x < W02KNOT(i + 1)) {
                return 1.0f;
            }
        }
        return 0.0f;
    }
    d = W02KNOT(i + k) - W02KNOT(i);
    if (d > 0.0f) {
        left = (x - W02KNOT(i)) * fn_1_19074(i, k - 1, x) / d;
    } else {
        left = 0.0f;
    }
    d = W02KNOT(i + k + 1) - W02KNOT(i + 1);
    if (d > 0.0f) {
        right = (W02KNOT(i + k + 1) - x) * fn_1_19074(i + 1, k - 1, x) / d;
    } else {
        right = 0.0f;
    }
    return left + right;
}

/* Cubic B-spline point at t over n control points pts: t below 0 or at/after 1
   returns the end point; otherwise a clamped uniform knot vector (4 zeros,
   (i + 1) / (n - 3) interior knots, 4 ones) is built in a heap buffer kept in
   lbl_1_bss_8B8 and out = sum_j N(j, 3)(t) * pts[j]. */
/* Cubic B-spline point at t over n control points pts: t below 0 or at/after 1
   returns the end point; otherwise a clamped uniform knot vector (4 zeros,
   (i + 1) / (n - 3) interior knots, 4 ones) is built in a heap buffer kept in
   lbl_1_bss_8B8 and out = sum_j N(j, 3)(t) * pts[j]. */
/* Cubic B-spline point at t over n control points pts: t below 0 or at/after 1
   returns the end point; otherwise a clamped uniform knot vector (4 zeros,
   (i + 1) / (n - 3) interior knots, 4 ones) is built in a heap buffer kept in
   lbl_1_bss_8B8 and out = sum_j N(j, 3)(t) * pts[j]. */
void fn_1_195E8(HuVecF *pts, s32 n, HuVecF *out, f32 t)
{
    s32 k;
    s32 order = 3;
    void *buf;
    f32 *knots;
    s32 i;
    f32 w;
    HuVecF acc;

    if (t < 0.0f) {
        *out = pts[0];
        return;
    }
    if (t >= 1.0f) {
        *out = pts[n - 1];
        return;
    }
    knots = HuMemDirectMallocNum(HEAP_HEAP, (n + order + 1) * sizeof(f32), 0x10000000);
    lbl_1_bss_8B8 = (u32)knots;
    k = 0;
    for (i = 0; i <= order; i++) {
        W02KNOT(k++) = 0.0f;
    }
    for (i = 0; i < n - order - 1; i++) {
        W02KNOT(k++) = (f32)(i + 1) / (f32)(n - order);
    }
    for (i = 0; i <= order; i++) {
        W02KNOT(k++) = 1.0f;
    }
    acc.x = acc.y = acc.z = 0.0f;
    for (i = 0; i < n; i++) {
        w = fn_1_19074(i, order, t);
        acc.x = acc.x + w * pts[i].x;
        acc.y = acc.y + w * pts[i].y;
        acc.z = acc.z + w * pts[i].z;
    }
    buf = (void *)lbl_1_bss_8B8;
    HuMemDirectFree(buf);
    *out = acc;
}

/* Segment setup on a point array: idx (clamped to n - 1) selects segment start
   P0 = pts[idx] and P1 = pts[idx + 1]; the tangents are half the central
   differences (one-sided at the ends): t0 = (P1 - pts[idx - 1]) / 2 and
   t1 = (pts[idx + 2] - P0) / 2, with the one-sided forms at the array ends. */
/* Segment setup on a point array: idx (clamped to n - 1) selects segment start
   P0 = pts[idx] and P1 = pts[idx + 1]; the tangents are half the central
   differences (one-sided at the ends): t0 = (P1 - pts[idx - 1]) / 2 and
   t1 = (pts[idx + 2] - P0) / 2, with the one-sided forms at the array ends. */
#pragma dont_inline on
void fn_1_19B70(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *t0, HuVecF *t1)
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
#pragma dont_inline reset

/* Hermite curve point at t over n points: the segment index is floor(t * (n - 1)),
   the local parameter is the fractional part (fmod), and the segment endpoints and
   tangents come from fn_1_19B70. */
/* Hermite curve point at t over n points: the segment index is (int)(t * (n - 1)),
   the local parameter is the fractional part (fmod), and the segment endpoints and
   tangents come from fn_1_19B70. */
void fn_1_198A4(HuVecF *pts, s32 n, HuVecF *dst, f32 t)
{
    HuVecF p0;
    HuVecF p1;
    HuVecF t0;
    HuVecF t1;

    fn_1_19B70(pts, (s32)(t * (f32)(n - 1)), n, &p0, &p1, &t0, &t1);
    MBHermiteCalcV(&p0, &p1, &t0, &t1, dst, (f32)fmod(t * (f32)(n - 1), 1.0));
}

/* Four consecutive control points of a segment starting at idx: p0..p3 are
   pts[idx..idx + 3] with indices past n - 1 clamped to the last point. */
void fn_1_19994(HuVecF *pts, s32 idx, s32 n, HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3)
{
    HuVecF *cur;
    HuVecF c1;
    HuVecF c2;
    HuVecF c3;

    if (idx > n - 1) {
        idx = n - 1;
    }
    cur = &pts[idx];
    if (idx == n - 1) {
        c1 = *cur;
        c2 = c1;
        c3 = c1;
    } else if (idx == n - 2) {
        c1 = cur[1];
        c2 = c1;
        c3 = c1;
    } else if (idx == n - 3) {
        c1 = cur[1];
        c2 = cur[2];
        c3 = c2;
    } else {
        c1 = cur[1];
        c2 = cur[2];
        c3 = cur[3];
    }
    *p0 = *cur;
    *p1 = c1;
    *p2 = c2;
    *p3 = c3;
}

/* Hermite slope vector at t from four points (start, end, start and end tangent
   points), per axis with MBHermiteCalcSlope. */
void fn_1_19CC0(HuVecF *p0, HuVecF *p1, HuVecF *p2, HuVecF *p3, HuVecF *out, f32 t)
{
    out->x = MBHermiteCalcSlope(p0->x, p1->x, p2->x, p3->x, t);
    out->y = MBHermiteCalcSlope(p0->y, p1->y, p2->y, p3->y, t);
    out->z = MBHermiteCalcSlope(p0->z, p1->z, p2->z, p3->z, t);
}

/* Rotation quaternion from vector a to vector b: the axis is a x b, the angle is
   acos of the dot product of the normalized inputs. */
void fn_1_19D68(Quaternion *dst, HuVecF *a, HuVecF *b)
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

/* Rotation matrix from vector a to vector b: the quaternion of fn_1_19D68's
   rotation (axis a x b, angle acos of the normalized dot product), written by PSMTXQuat. */
/* Rotation matrix from vector a to vector b: the quaternion of fn_1_19D68's
   rotation (axis a x b, angle acos of the normalized dot product), written by PSMTXQuat. */
void fn_1_19E28(Mtx *dst, HuVecF *a, HuVecF *b)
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

/* Expands the scaled tetrahedron (vertices lbl_1_data_378, triangle indices
   lbl_1_data_3A8) into its four triangles in dst. Returns the triangle count. */
s32 fn_1_19EF4(HuVecF *dst, f32 scale)
{
    s32 i;

    for (i = 0; i < 4; i++, dst += 3) {
        dst[0] = ((HuVecF *)lbl_1_data_378)[lbl_1_data_3A8[(3 * i) + 0]];
        dst[1] = ((HuVecF *)lbl_1_data_378)[lbl_1_data_3A8[(3 * i) + 1]];
        dst[2] = ((HuVecF *)lbl_1_data_378)[lbl_1_data_3A8[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 4;
}

/* Expands the scaled octahedron (vertices lbl_1_data_3D8, triangle indices
   lbl_1_data_420) into its eight triangles in dst. Returns the triangle count. */
s32 fn_1_1A044(HuVecF *dst, f32 scale)
{
    s32 i;

    for (i = 0; i < 8; i++, dst += 3) {
        dst[0] = lbl_1_data_3D8[lbl_1_data_420[(3 * i) + 0]];
        dst[1] = lbl_1_data_3D8[lbl_1_data_420[(3 * i) + 1]];
        dst[2] = lbl_1_data_3D8[lbl_1_data_420[(3 * i) + 2]];
        PSVECScale(&dst[0], &dst[0], scale);
        PSVECScale(&dst[1], &dst[1], scale);
        PSVECScale(&dst[2], &dst[2], scale);
    }
    return 8;
}

/* Compacts coincident vertices, keeping the first within the tolerance (same code
   as the static W02VertexDedup above). */
s32 fn_1_1A528(HuVecF *src, s32 count, HuVecF *dst)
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

/* Player turn-over step: walks the player from its position to target over
   frames steps (a sine hop of height over the walk), turns its Y rotation toward
   angle over the first six steps, and sleeps one process frame per step. */
/* Player turn-over step: walks the player from its position to target over
   frames steps (a sine hop of height over the walk), turns its Y rotation toward
   angle over the first six steps, and sleeps one process frame per step. */
/* Player turn-over step: walks the player from its position to target over
   frames steps (a sine hop of height over the walk), turns its Y rotation toward
   angle over the first six steps, and sleeps one process frame per step. */
/* Player turn-over step: walks the player from its position to target over
   frames steps (a sine hop of height over the walk), turns its Y rotation toward
   angle over the first six steps, and sleeps one process frame per step. */
/* Player turn-over step: walks the player from its position to target over
   frames steps (a sine hop of height over the walk), turns its Y rotation toward
   angle over the first six steps, and sleeps one process frame per step. */
void fn_1_1A7D4(s32 playerNo, HuVecF *target, f32 angle, f32 height, s32 frames)
{
    HuVecF pos;
    HuVecF step;
    HuVecF delta;
    f32 rot0;
    f32 t;
    f32 turn;
    s32 i;

    MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
    MBPlayerPosGet(playerNo, &pos);
    rot0 = MBPlayerRotYGet(playerNo);
    PSVECSubtract(target, &pos, &delta);
    for (i = 0; i <= frames; i++) {
        t = (f32)i / (f32)frames;
        if ((u32)i == (u32)(frames - 6)) {
            MBPlayerMotionShiftSet(playerNo, 6, 0.0f, 2.0f, 0);
        }
        step.x = pos.x + t * delta.x;
        step.y = (pos.y + t * delta.y) + height * sin(M_PI * (180.0f * t) / 180.0);
        step.z = pos.z + t * delta.z;
        MBPlayerPosSetV(playerNo, &step);
        turn = (f32)i / 6.0f;
        if (turn > 1.0f) {
            turn = 1.0f;
        }
        MBPlayerRotYSet(playerNo, MBAngleLerp(rot0, angle, turn));
        MBPlayerWorkGet(playerNo)->masuPrev = frames - i;
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 2.0f, 0x40000001);
}

/* Eases a model's Y rotation from its current angle to target over frames steps,
   one process frame per step. */
/* Eases a model's Y rotation from its current angle to target over frames steps,
   one process frame per step. */
/* Eases a model's Y rotation from its current angle to target over frames steps,
   one process frame per step. */
void fn_1_1AA74(s16 modelId, f32 target, s32 frames)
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

/* Approximately normal random value in [0, 1): the mean of twelve W02_RANDF draws. */
f32 fn_1_1AB60(void)
{
    return (W02_RANDF() + (W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF()
                           + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF() + W02_RANDF())) / 12.0f;
}

/* Random offset for a table entry: the table value at index (0.3, 0.5, 0.7, 0.9) plus (mean of
 * twelve random draws - 0.5), clamped to [0, 1]. */
f32 fn_1_1AE68(s32 index)
{
    f32 v;

    v = W02PickBase[index] + (fn_1_1AB60() - 0.5f);
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}
