/* w06Dll: board module for the Koopa-themed board (board number 5 in MBObjectSetup, data dir
 * 0xF6xxxx). Strings "mb6ev_*" and "W06 Koopa Time" come from the MP6 W06 board this module
 * evolved from. */
#include "dolphin.h"
#include "game/board/audio.h"
#include "game/board/math.h"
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
#include "game/board/model.h"
#include "game/board/opening.h"
#include "game/board/window.h"
#include "game/board/coin.h"
#include "game/board/comchoice.h"
#include "game/board/status.h"
#include "game/flag.h"
BOOL MBPlayerMoveFlagCheck2(int playerNo);
void MBPlayerPosFix2(int playerNo, int masuId, BOOL resetF);
void MBPlayerPosReset(int playerNo);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
void MBPlayerPosSetV(int playerNo, HuVecF *pos);
void MBWipeFadeIn(void);
void MBWipeFadeOut(void);
void MBWipeSpecialFadeInCreate(int type, int time);
void MBWipeSpecialFadeOutCreate(int type, int time);
int MBMgCoinResultGet(int grp);
void MBWipeFadeInMain(int duration);
void MBSingleWin(int player);
void MBPlayerStarAdd(int playerNo, int star);
void MBPlayerMtxSet(int playerNo, Mtx matrix);
void MBPlayerPosFixPosGet(int playerNo, int masuId, BOOL flag1, BOOL flag2, HuVecF *outPos);
void MBStarGetPosEvent(int playerNo, HuVecF *pos);
void *MBMalloc(s32 size);

extern void *memset(void *dst, int val, u32 n);
extern double sin(double x);
extern double atan2(double y, double x);
extern void MBStarLightSet(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material, int *tevStageNum, int *texGenNum);

extern BOOL MBKillCheck(void);
extern void HuPrcVSleep(void);
extern void HuPrcSleep(s32 time);
extern void HuSprAnimLock(ANIMDATA *anim);
extern void MBBranchFlagSet(u32 flag);
extern void MBBranchFlagReset(u32 flag);
extern u32 MBRandMod(u32 mod);

/* Engine functions this module hooks into (declared per use, see MBObjectSetup users). */
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);
extern void MBOpeningHelpHookSet(void (*hook)(void));
extern void MBOpeningStarHookSet(void (*hook)(void));
extern void MBMasuWalkPostHookSet(MASUEVENTHOOK hook);
extern void MBMasuWalkPreHookSet(MASUEVENTHOOK hook);
extern void MBMasuHatenaHookSet(MASUEVENTHOOK hook);
extern void MBStarMasuFuncSet(void (*func)(void));
extern void MBStarMoveHookSet(void (*hook)(void));
extern void MBScrollBeginHookSet(s16 (*hook)(int playerNo));
extern void MBScrollCapsuleHookSet(void (*hook)(BOOL enable));
extern void MBBranchComChoiceHookSet(int (*hook)(int playerNo, int linkNum, s16 *links));
extern void MBShopModelHookInit(int dataNum, MBHOOK hook);
extern void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBKoopaTimeCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBScrollInit(int dataNum);
extern int MBCapsuleColCreate(int dataNum);

/* Hook entry of the character model table (lbl_1_data_100): parent model, child model, bone name. */
typedef struct W06ModelHook_s {
    /* 0x00 */ s16 parent; /* index into W06WORK.modelId, < 0 ends the table */
    /* 0x02 */ s16 child; /* index into W06WORK.modelId */
    /* 0x04 */ char *name; /* bone/object name on the parent */
} W06MODELHOOK; /* size 0x8 */

/* Koopa (bowser) event model state, at W06WORK.koopa. Shared shape with MP5 w07 MB7Ev_Koopa*. */
typedef struct W06Koopa_s {
    /* 0x00 */ u8 unk00[0x38];
    /* 0x38 */ s32 modelId[4]; /* [0] is the Koopa model; entries >= 0 are killed by W06KoopaClose */
    /* 0x48 */ s32 motId[14]; /* motion ids created lazily from lbl_1_data_1D0 (data nums), -1 = not created */
    /* 0x80 */ s32 unk80;
    /* 0x84 */ s32 dataStat; /* MBDataDirReadAsync status of data dir 0x110000 */
    /* 0x88 */ s32 curMotNo; /* last motion set by W06KoopaMotionNoSet */
    /* 0x8C */ s32 unk8C; /* cleared when a looping motion changes */
    /* 0x90 */ u8 unk90[0xB4 - 0x90];
} W06KOOPA; /* size 0xB4 */

/* Board work (lbl_1_bss_124). */
typedef struct W06Work_s {
    /* 0x00 */ s16 modelId[0x1A]; /* board models, created from lbl_1_data_0 in W06Create */
    /* 0x34 */ s16 unk34[4]; /* set to -1 on create */
    /* 0x3C */ s16 starMasu[8]; /* space ids of the Star candidates (MBMasuTypeTblGet type 7) */
    /* 0x4C */ ANIMDATA *anim4C; /* board data 0xF6001D, locked */
    /* 0x50 */ ANIMDATA *anim50; /* board data 0xF6001E, locked */
    /* 0x54 */ W06KOOPA koopa;
} W06WORK; /* size 0x108 */

/* Model material hook work (HU3D_MODEL.hookData) of effect B (fn_1_F7F0, fn_1_10588). */
typedef struct W06FxWork_s {
    /* 0x00 */ u32 magic;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec rot;
    /* 0x1C */ u8 unk1C[0x0C];
    /* 0x28 */ f32 scale;
    /* 0x2C */ u8 unk2C[4];
    /* 0x30 */ GXColor color;
} W06FXWORK; /* size 0x34 */

/* Model material hook work of effect A (fn_1_10860, fn_1_10A44). */
typedef struct W06FxWorkA_s {
    /* 0x00 */ u32 magic;
    /* 0x04 */ Vec pos; /* random offset of the second scrolling layer */
    /* 0x10 */ Vec rot; /* previous offset of the third layer */
    /* 0x1C */ u8 unk1C[4];
    /* 0x20 */ f32 scroll; /* degrees, wraps at 360 */
    /* 0x24 */ u8 unk24[4];
    /* 0x28 */ f32 scale;
    /* 0x2C */ u8 unk2C[4];
    /* 0x30 */ u8 r;
    /* 0x31 */ u8 g;
    /* 0x32 */ u8 b;
    /* 0x33 */ u8 a;
    /* 0x34 */ s16 tick; /* 0..0x7F */
    /* 0x36 */ u8 unk36[2];
} W06FXWORKA; /* size 0x38 */

/* Star light effect (lbl_1_bss_8), driven by fn_1_10624 / fn_1_10A44. */
typedef struct W06EffectA_s {
    /* 0x00 */ ANIMDATA *anim[6]; /* board data 0xF6002E, 31, 33, 2F, 30, 32 */
    /* 0x18 */ s16 modelId;
    /* 0x1A */ u8 unk1A[2];
    /* 0x1C */ s32 hidden; /* 1 while the scroll hook says the effect must not draw */
    /* 0x20 */ s32 tick; /* frame counter, wraps at 0x800 (fn_1_10834) */
    /* 0x24 */ u8 unk24[4];
} W06EFFECTA; /* size 0x28 */

/* Second effect (lbl_1_bss_30), driven by fn_1_EDD4 / fn_1_F0D4 / fn_1_F7F0 / fn_1_FA98. */
typedef struct W06EffectB_s {
    /* 0x00 */ u8 hiddenF : 1; /* set by W06ScrollCapsuleHook while the scroll view is up */
    /* 0x00 */ u8 unk00_1 : 7;
    /* 0x01 */ u8 unk01[3];
    /* 0x04 */ ANIMDATA *anim[3]; /* board data 0xF60026, 0xF60020, 0xF60021 */
    /* 0x10 */ s32 modelNum; /* entries used in modelId */
    /* 0x14 */ s16 modelId[0x19];
    /* 0x46 */ u8 unk46[2];
    /* 0x48 */ f32 unk48; /* -440.0f at create */
    /* 0x4C */ s32 tick;
    /* 0x50 */ s32 cycle; /* frames into the current cycle, reset by fn_1_F0D4 */
    /* 0x54 */ s32 cycleNum; /* cycle length: 60 at create, then MBRandMod(20) + 75 */
    /* 0x58 */ s32 rand[4]; /* MBRandMod(1000) at create */
    /* 0x68 */ s32 param[7]; /* {0x3F, 0x16, 6, 0x12, 0x14, 0xA, 0} at create */
} W06EFFECTB; /* size 0x84 */

/* Work of the Mini Koopa helper process (HUPROCESS.property, 0x3C bytes). Byte 0 flags as tested in
   W06EvMiniKoopa and fn_1_A50C. */
typedef struct W06ProcWork_s {
    /* 0x00 */ u8 unk00_0 : 1;
    /* 0x00 */ u8 unk00_1 : 1;
    /* 0x00 */ u8 unk00_2 : 1;
    /* 0x00 */ u8 flipF : 1; /* 0x10: the event runs mirrored (masu x < 0) */
    /* 0x00 */ u8 readyF : 1; /* 0x08: set by the helper once it is set up */
    /* 0x00 */ u8 fastF : 1; /* 0x04 */
    /* 0x00 */ u8 doneF : 1; /* 0x02: set by W06ProcDestructor when the process dies */
    /* 0x00 */ u8 endF : 1; /* 0x01: the event asks the helper to end */
    /* 0x01 */ u8 loopF : 1; /* 0x80: the helper runs another round (set by W06EvMiniKoopa) */
    /* 0x01 */ u8 slowF : 1; /* 0x40: slower timers, set on the fast round */
    /* 0x01 */ u8 unk01_5 : 6;
    /* 0x02 */ u8 unk02[2];
    /* 0x04 */ s16 timerA; /* frames until the next step, see fn_1_A50C */
    /* 0x06 */ s16 timerB; /* frames until the next pause */
    /* 0x08 */ u8 unk08[4];
    /* 0x0C */ s16 cnt; /* steps taken in the current round */
    /* 0x0E */ s16 idx; /* index into the step table */
    /* 0x10 */ s16 modelId; /* Mini Koopa model, see fn_1_A50C */
    /* 0x12 */ s16 mot[10]; /* motion ids on modelId, mot[7] is the lose motion, mot[8] the win, mot[9] the draw */
    /* 0x26 */ u8 koopa0[0x16]; /* W06MINIKOOPA state of the first Mini Koopa */
} W06PROCWORK; /* size 0x3C */

/* Cannon player flight work (the event's local block, passed to fn_1_418C). */
typedef struct W06CannonWork_s {
    /* 0x00 */ s16 riseF; /* set by the event to end the lift-up */
    /* 0x02 */ s16 launchF; /* set by the event to start the arc */
    /* 0x04 */ s16 masuId; /* landing space */
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 landF; /* set by the event once the player has landed */
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ Mtx mtx; /* cannon bone matrix, refreshed each frame */
} W06CANNONWORK; /* size 0x3C */

/* Four-way gate route entry (lbl_1_bss_B4). */
typedef struct W06Gate_s {
    /* 0x00 */ u8 openF : 1; /* gate is open (no blocker model) */
    /* 0x00 */ u8 unk00_1 : 7;
    /* 0x01 */ u8 unk01;
    /* 0x02 */ s16 modelId;
    /* 0x04 */ u32 flag; /* MBBranchFlag id, reset in fn_1_C2E4 */
    /* 0x08 */ HuVecF pos; /* gate model pos, y animated on open */
} W06GATE; /* size 0x14 */

/* Chase target state used by fn_1_75B0 (lbl_1_bss_104). */
typedef struct W06Chase_s {
    /* 0x00 */ f32 ready; /* >= 0.5 once the target is placed */
    /* 0x04 */ HuVecF target;
    /* 0x10 */ HuVecF vel;
    /* 0x1C */ s32 doneF;
} W06CHASE;

/* Board save data in GwSystem.boardWork (pointer lbl_1_bss_F34). Bytes at +0x1C of GwSystem. */
typedef struct W06Save_s {
    /* 0x00 */ u8 gateOpen : 4; /* bit per gate in lbl_1_data_208, see fn_1_C774 */
    /* 0x00 */ u8 unk00_4 : 4;
    /* 0x01 */ u8 unk01; /* 3 at new game */
    /* 0x02 */ u8 starNum; /* number of Star spaces in the rotation (MBMasuTypeTblGet type 7) */
    /* 0x03 */ u8 starOrder[8]; /* shuffled indices into W06WORK.starMasu, built by fn_1_DFC */
    /* 0x0B */ u8 starCur; /* position in starOrder of the current Star space */
    /* 0x0C */ u8 unk0C[0x20 - 0x0C];
} W06SAVE;

/* Gate model placement record filled by fn_1_6940. */
typedef struct W06GateRec_s {
    /* 0x00 */ s16 masuId;
    /* 0x02 */ s16 modelId;
} W06GATEREC; /* size 0x4 */

/* Data forward declarations. */
extern u32 lbl_1_data_0[];
extern char lbl_1_data_54[];
extern char lbl_1_data_5B[];
extern char lbl_1_data_62[];
extern char lbl_1_data_69[];
extern char lbl_1_data_70[];
extern char lbl_1_data_76[];
extern char lbl_1_data_7C[];
extern char lbl_1_data_83[];
extern char lbl_1_data_8A[];
extern char lbl_1_data_91[];
extern char lbl_1_data_98[];
extern char lbl_1_data_9F[];
extern char lbl_1_data_A6[];
extern char lbl_1_data_AC[];
extern char lbl_1_data_B2[];
extern char lbl_1_data_B9[];
extern char lbl_1_data_C0[];
extern char lbl_1_data_C7[];
extern char lbl_1_data_CE[];
extern char lbl_1_data_D5[];
extern char lbl_1_data_DC[];
extern char lbl_1_data_E3[];
extern char lbl_1_data_EA[];
extern char lbl_1_data_F1[];
extern char lbl_1_data_F8[];
extern u32 lbl_1_data_1D0[];
extern u32 lbl_1_data_208[];
extern void * lbl_1_data_218[];
extern u32 lbl_1_data_228[];
extern f32 lbl_1_data_234[];
extern f32 lbl_1_data_240[];
extern f32 lbl_1_data_244[];
extern f32 lbl_1_data_250[];
extern f32 lbl_1_data_25C[];
extern u32 lbl_1_data_268[];
extern char lbl_1_data_274[];
extern HuVecF lbl_1_data_288[4];
extern HuVecF lbl_1_data_2B8;
extern HuVecF lbl_1_data_2C4;
extern char lbl_1_data_2D0[];
extern u32 lbl_1_data_2D4[];
extern u32 lbl_1_data_2E4[];
extern u32 lbl_1_data_2F4[];
extern f32 lbl_1_data_308[];
extern u32 lbl_1_data_314[];
extern f32 lbl_1_data_328[];
extern f32 lbl_1_data_334[];
extern u32 lbl_1_data_340[][2];
extern char lbl_1_data_368[];
extern char lbl_1_data_36F[];
extern char lbl_1_data_376[];
extern void * lbl_1_data_380[];
extern u32 lbl_1_data_38C[];
extern u32 lbl_1_data_39C[];
extern u32 lbl_1_data_3AC[];
extern f32 lbl_1_data_3BC[];
extern char lbl_1_data_3C8[];
extern char lbl_1_data_3E2[];
extern HuVecF lbl_1_data_3F0;
extern HuVecF lbl_1_data_3FC;
extern W06MODELHOOK lbl_1_data_424[];
extern void Hu3DModelObjMtxGet(HU3D_MODELID modelId, char *objName, Mtx mtx);
extern char lbl_1_data_408[];
extern char lbl_1_data_40F[];
extern char lbl_1_data_416[];
extern char lbl_1_data_41D[];
extern s16 lbl_1_data_44C[3][2];
extern s16 lbl_1_data_458[];
extern char lbl_1_data_45A[];
extern f32 lbl_1_data_478[];
extern char lbl_1_data_484[];
extern char lbl_1_data_4A1[];
extern u32 lbl_1_data_4A8[];
extern f32 lbl_1_data_4B4[];
extern f32 lbl_1_data_4C0[];
extern char lbl_1_data_4CC[];
extern u32 lbl_1_data_4EC[];
extern u32 lbl_1_data_514[];
extern char lbl_1_data_544[];
extern char lbl_1_data_55D[];
extern char lbl_1_data_565[];
extern void * lbl_1_data_570[];
extern void * lbl_1_data_578[];
extern char lbl_1_data_580[];
extern u8 lbl_1_data_588[];
extern s16 lbl_1_data_58C[];
extern char lbl_1_data_594[];
extern char lbl_1_data_59B[];
extern char lbl_1_data_5A2[];
extern char lbl_1_data_5A9[];
extern char lbl_1_data_5B0[];
extern char lbl_1_data_5B7[];
extern char lbl_1_data_5BE[];
extern char lbl_1_data_5C5[];
extern char * lbl_1_data_5CC[4][2];
extern u8 lbl_1_data_5EC[4][2];
extern char lbl_1_data_5F4[];
extern char lbl_1_data_5FB[];
extern f32 lbl_1_data_604[];
extern f32 lbl_1_data_634[];
extern f32 lbl_1_data_640[];
extern f32 lbl_1_data_64C[];
extern f32 lbl_1_data_658[];
extern f32 lbl_1_data_664[];
extern f32 lbl_1_data_670[];
extern f32 lbl_1_data_67C[];
extern f32 lbl_1_data_688[];
extern f32 lbl_1_data_6A0[];
extern f32 lbl_1_data_6AC[];
extern u16 lbl_1_data_6B8[];
extern char lbl_1_data_6C0[];
extern char lbl_1_data_6D2[];
extern s16 lbl_1_data_6E4[];
extern u32 lbl_1_data_704[];
extern f32 lbl_1_data_714[];
extern BOOL matHookCallF;

/* Prototypes, in address order. */
void ObjectSetup(void);
void W06Create(void);
int W06ComBranchChoose(int playerNo, int linkNum, s16 *links);
void W06Kill(void);
void W06OpeningHelp(void);
void W06MainObjFunc(OMOBJ *obj);
int W06WalkPreHook(int playerNo, int id);
int W06WalkPostHook(int playerNo, s16 id);
int W06HatenaHook(int playerNo, s16 id);
void W06EarlyTurnHook(void);
void W06LateTurnHook(void);
void W06LightSet(void);
void W06LightReset(void);
void W06ShopModelHook(void);
void W06StarOrderInit(void);
void fn_1_F08(void);
void fn_1_101C(void);
void W06StarMoveHook(void);
s16 W06ScrollBeginHook(int playerNo);
void W06StarMasuFunc(void);
void fn_1_1840(int grpNo, BOOL flag);
int W06EvWalkPost(int playerNo, int masuId);
void W06KoopaMgReturnHook(void);
int W06EvCannon(int playerNo, int masuId);
void fn_1_4020(int playerNo, int modelNo, char *objName);
void fn_1_418C(int playerNo, int shortF, W06CANNONWORK *work);
void fn_1_47FC(int mode);
u32 fn_1_4A78(u32 mask);
void fn_1_4BCC(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_5004(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
void fn_1_53A4(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
int W06EvTobiishi(int playerNo, int masuId);
void fn_1_6940(W06GATEREC *list);
void fn_1_6BF4(void);
void fn_1_6C8C(int playerNo, int masuId);
int W06EvKoopaFire(int playerNo, int masuId);
void fn_1_75B0(int playerNo, u32 arg1, s8 *arg2);
void fn_1_7B18(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx);
int W06EvStarReset(int playerNo, s16 masuId);
int W06EvMiniKoopa(int playerNo, int masuId);
void fn_1_9F6C(int playerNo, int flipF, int modelId);
struct W06MiniKoopa_s;
void fn_1_A1C8(struct W06MiniKoopa_s *work);
void fn_1_A50C(void);
void W06ProcDestructor(void);
s16 fn_1_ABA8(int arg0, HuVecF *arg1);
s16 MBPlayerOtherGet(int playerNo);
int W06EvTruck(int playerNo, int masuId);
void fn_1_B730(void);
void W06HideModels(void);
void fn_1_B924(int playerNo, int masuId);
void fn_1_BB4C(int playerNo, u32 boneNo);
void fn_1_BE78(int count, s16 *coinIds);
void fn_1_C04C(void);
void fn_1_C2E4(void);
void fn_1_C4E4(u32 arg0);
u32 W06GateMaskGet(void);
void fn_1_C7F0(u32 mask, int instantF, s16 *movedList);
void fn_1_CE6C(int arg0);
void fn_1_D2CC(u32 arg0, int arg1);
void fn_1_D370(void);
void W06MasuTypeClear(u32 mask);
void fn_1_D458(u32 mask);
void W06KoopaInit(void);
void W06KoopaCreate(void);
void W06KoopaMotionCreate(int motNo);
void W06KoopaDataClose(void);
void W06KoopaMotionNoSet(int motNo, BOOL loopF);
void W06KoopaMotionShiftSet(int motNo, BOOL loopF);
BOOL W06KoopaMotionCheck(void);
void W06KoopaNop(void);
void W06KoopaClose(void);
int W06KoopaTimeEvent(int arg);
void fn_1_EA34(int playerNo, int arg1, u32 angle);
int W06DebugReport(void);
void fn_1_EDD4(void);
void fn_1_F034(void);
void fn_1_F0D4(void);
void fn_1_F7F0(HU3D_MODELID modelNo, Vec *pos);
void fn_1_F9F0(s16 modelNo);
void fn_1_FA98(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_104B8(HU3D_MODELID modelNo, Vec *pos, Vec *rot);
void fn_1_10588(HU3D_MODELID modelNo, u8 r, u8 g, u8 b, float scale);
void fn_1_10624(void);
void fn_1_107A4(void);
void W06EffectATick(void);
void fn_1_10860(HU3D_MODELID modelNo, Vec *pos);
void fn_1_1099C(s16 modelNo);
void fn_1_10A44(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void W06ScrollCapsuleHook(BOOL enable);

/* .bss, declared in reverse order. */
W06SAVE *lbl_1_bss_F34;
s16 lbl_1_bss_F30;
s32 lbl_1_bss_F2C;
u8 lbl_1_bss_E2C[0x100]; /* space type snapshot, indexed by space id (fn_1_D370) */
HuVecF lbl_1_bss_22C[0x100];
W06WORK lbl_1_bss_124;
W06CHASE lbl_1_bss_104;
W06GATE lbl_1_bss_B4[4];
W06EFFECTB lbl_1_bss_30;
W06EFFECTA lbl_1_bss_8;
GXColor lbl_1_bss_4;
GXColor lbl_1_bss_0;

u32 lbl_1_data_0[] = {0x00F60004, 0x00F60005, 0x00F60006, 0x00F60007, 0x00F60008, 0x00F60009, 0x00F6000C, 0x00F6000D, 0x00F6000E, 0x00F6000E, 0x00F6000F, 0x00F60010, 0x00F60014, 0x00F60015, 0x00F60011, 0x00F60012, 0x00F60013, 0x00F60016, 0x00F60017, 0x00F60018, 0x00F6000A};
char lbl_1_data_54[] = "item27";
char lbl_1_data_5B[] = "item28";
char lbl_1_data_62[] = "item29";
char lbl_1_data_69[] = "item30";
char lbl_1_data_70[] = "item1";
char lbl_1_data_76[] = "item2";
char lbl_1_data_7C[] = "item81";
char lbl_1_data_83[] = "item82";
char lbl_1_data_8A[] = "item83";
char lbl_1_data_91[] = "item84";
char lbl_1_data_98[] = "item85";
char lbl_1_data_9F[] = "item86";
char lbl_1_data_A6[] = "item8";
char lbl_1_data_AC[] = "item9";
char lbl_1_data_B2[] = "item11";
char lbl_1_data_B9[] = "item12";
char lbl_1_data_C0[] = "item80";
char lbl_1_data_C7[] = "item16";
char lbl_1_data_CE[] = "item17";
char lbl_1_data_D5[] = "item21";
char lbl_1_data_DC[] = "item35";
char lbl_1_data_E3[] = "item37";
char lbl_1_data_EA[] = "item40";
char lbl_1_data_F1[] = "item41";
char lbl_1_data_F8[8] = "item52";
W06MODELHOOK lbl_1_data_100[] = {
    { 0, 7, lbl_1_data_54 },
    { 0, 7, lbl_1_data_5B },
    { 0, 7, lbl_1_data_62 },
    { 0, 7, lbl_1_data_69 },
    { 1, 7, lbl_1_data_70 },
    { 1, 7, lbl_1_data_76 },
    { 1, 7, lbl_1_data_7C },
    { 1, 7, lbl_1_data_83 },
    { 1, 7, lbl_1_data_8A },
    { 1, 7, lbl_1_data_91 },
    { 1, 7, lbl_1_data_98 },
    { 1, 7, lbl_1_data_9F },
    { 2, 7, lbl_1_data_A6 },
    { 2, 7, lbl_1_data_AC },
    { 2, 7, lbl_1_data_B2 },
    { 2, 7, lbl_1_data_B9 },
    { 2, 7, lbl_1_data_C0 },
    { 3, 7, lbl_1_data_C7 },
    { 3, 7, lbl_1_data_CE },
    { 4, 7, lbl_1_data_D5 },
    { 3, 10, lbl_1_data_DC },
    { 2, 14, lbl_1_data_E3 },
    { 1, 16, lbl_1_data_EA },
    { 1, 16, lbl_1_data_F1 },
    { 1, 18, lbl_1_data_F8 },
    { -1, -1, NULL },
};
u32 lbl_1_data_1D0[] = {0x00000000, 0x00110001, 0x00110002, 0x00110003, 0x00110004, 0x00110005, 0x00110006, 0x00110007, 0x00110008, 0x00110009, 0x0011000A, 0x0011000B, 0x00110010, 0x00110011};
u32 lbl_1_data_208[] = {0x00000001, 0x00000002, 0x00000004, 0x00000008};
void * lbl_1_data_218[] = {W06KoopaTimeEvent, (void *)0x00000064, 0, 0};
u32 lbl_1_data_228[] = {0x00000000, 0x00000000, 0x00000000};
f32 lbl_1_data_234[] = {-35.0f, 0.0f, 0.0f};
f32 lbl_1_data_240[] = {4000.0f};
f32 lbl_1_data_244[] = {0.0f, 0.0f, 800.0f};
f32 lbl_1_data_250[] = {-40.0f, 0.0f, 0.0f};
f32 lbl_1_data_25C[] = {-28.0f, 0.0f, 0.0f};
u32 lbl_1_data_268[] = {0x00000000, 0x00000000, 0x00000000};
char lbl_1_data_274[20] ="Isle Active %0x\n";
HuVecF lbl_1_data_288[4] = {{0.0f, 50.0f, 3800.0f}, {-3100.0f, 150.0f, 0.0f}, {0.0f, 150.0f, -3000.0f}, {2700.0f, 150.0f, 400.0f}};
HuVecF lbl_1_data_2B8 = {-35.0f, 0.0f, 0.0f};
HuVecF lbl_1_data_2C4 = {0.0f, 2000.0f, 0.0f};
char lbl_1_data_2D0[4] = "%d";
u32 lbl_1_data_2D4[] = {0x00000004, 0x00000002, 0x00000001, 0x00000008};
u32 lbl_1_data_2E4[] = {0x00000004, 0x00000004, 0x00000005, 0x00000004};
u32 lbl_1_data_2F4[] = {0x00110008, 0x00110004, 0x00110005, 0x00110006, 0xFFFFFFFF};
f32 lbl_1_data_308[] = {-25.0f, 0.0f, 0.0f};
u32 lbl_1_data_314[] = {0x00110008, 0x00110004, 0x00110005, 0x00110006, 0xFFFFFFFF};
f32 lbl_1_data_328[] = {-25.0f, 0.0f, 0.0f};
f32 lbl_1_data_334[] = {0.0f, 100.0f, 0.0f};
u32 lbl_1_data_340[][2] = {{0x00000001, 0x00000001}, {0x00000002, 0x00000002}, {0x00000004, 0x00000003}, {0x00000008, 0x00000004}, {0x00000000, 0x00000000}};
char lbl_1_data_368[] = "item50";
char lbl_1_data_36F[] = "item51";
char lbl_1_data_376[10] = "item78";
void * lbl_1_data_380[] = {lbl_1_data_368, lbl_1_data_36F, lbl_1_data_376};
u32 lbl_1_data_38C[] = {0x00140012, 0x0014001E, 0x0014001F, 0xFFFFFFFF};
u32 lbl_1_data_39C[] = {0x00D90000, 0x00D40000, 0x00CE0000, 0x00C80000};
u32 lbl_1_data_3AC[] = {0x00000015, 0x0000001C, 0x0000001D, 0x0000001E};
f32 lbl_1_data_3BC[] = {0.0f, 200.0f, 0.0f};
char lbl_1_data_3C8[] = "Event Start:mb6ev_Cannon\n";
char lbl_1_data_3E2[14] = "kuppahoushin";
HuVecF lbl_1_data_3F0 = {0.0f, 0.0f, 0.0f};
HuVecF lbl_1_data_3FC = {0.0f, 0.0f, 1000.0f};
char lbl_1_data_408[] = "item31";
char lbl_1_data_40F[] = "item32";
char lbl_1_data_416[] = "item33";
char lbl_1_data_41D[] = "item34";
W06MODELHOOK lbl_1_data_424[] = {{1, 9, lbl_1_data_408}, {2, 9, lbl_1_data_40F}, {3, 9, lbl_1_data_416}, {4, 9, lbl_1_data_41D}, {-1, -1, NULL}};
s16 lbl_1_data_44C[3][2] = { { 0x000F, 0x0015 }, { 0x0016, 0x0017 }, { 0x0018, 0x0019 } }; /* model pairs (left, right) of the 3 gates, indices into W06WORK.modelId */
s16 lbl_1_data_458[] = {-1};
char lbl_1_data_45A[30] ="Event Start:mb6ev_Tobiishi\n";
f32 lbl_1_data_478[] = {-35.0f, -30.0f, 0.0f};
char lbl_1_data_484[] = "Event Start:mb6ev_KoopaFire\n";
char lbl_1_data_4A1[] = "item60";
u32 lbl_1_data_4A8[] = {0x00F6001B, 0x00F6001C, 0xFFFFFFFF};
f32 lbl_1_data_4B4[] = {0.0f, 100.0f, 0.0f};
f32 lbl_1_data_4C0[] = {0.0f, -100.0f, 100.0f};
char lbl_1_data_4CC[32] ="Event Start:mb6ev_StarReset\n";
u32 lbl_1_data_4EC[] = {0x00000000, 0x00140002, 0x00140002, 0x0014001A, 0x0014001B, 0x0014001C, 0x0014000F, 0x00140007, 0x00140008, 0x00140011};
u32 lbl_1_data_514[] = {0x4576656E, 0x74205374, 0x6172743A, 0x6D623665, 0x765F5461, 0x696B6574, 0x754D696E, 0x694B6F6F, 0x70610A00, 0x00000000, 0x43480000, 0x00000000};
char lbl_1_data_544[] = "Event Start:mb6ev_Truck\n";
char lbl_1_data_55D[] = "p06m021";
char lbl_1_data_565[11] ="p06m022";
void * lbl_1_data_570[] = {lbl_1_data_55D, lbl_1_data_565};
void * lbl_1_data_578[] = {lbl_1_data_55D, lbl_1_data_565};
char lbl_1_data_580[] = "p06m013";
u8 lbl_1_data_588[] = {1, 2, 3, 4};
s16 lbl_1_data_58C[] = {0, 0x5A, -0x5A, 0xB4};
char lbl_1_data_594[] = "item70";
char lbl_1_data_59B[] = "item71";
char lbl_1_data_5A2[] = "item72";
char lbl_1_data_5A9[] = "item73";
char lbl_1_data_5B0[] = "item74";
char lbl_1_data_5B7[] = "item75";
char lbl_1_data_5BE[] = "item76";
char lbl_1_data_5C5[] = "item77";
char * lbl_1_data_5CC[4][2] = {{lbl_1_data_594, lbl_1_data_59B}, {lbl_1_data_5A2, lbl_1_data_5A9}, {lbl_1_data_5B0, lbl_1_data_5B7}, {lbl_1_data_5BE, lbl_1_data_5C5}};
u8 lbl_1_data_5EC[4][2] = {{2, 1}, {0, 3}, {0, 3}, {1, 2}};
char lbl_1_data_5F4[] = "item62";
char lbl_1_data_5FB[9] ="item61";
f32 lbl_1_data_604[] = {0.0f, 100.0f, -3000.0f, -3400.0f, 100.0f, -350.0f, 3400.0f, 100.0f, -350.0f, 0.0f, 100.0f, 3500.0f};
f32 lbl_1_data_634[] = {-35.0f, 0.0f, 0.0f};
f32 lbl_1_data_640[] = {0.0f, 150.0f, 0.0f};
f32 lbl_1_data_64C[] = {-35.0f, 0.0f, 0.0f};
f32 lbl_1_data_658[] = {0.0f, 150.0f, 0.0f};
f32 lbl_1_data_664[] = {-20.0f, 0.0f, 0.0f};
f32 lbl_1_data_670[] = {0.0f, 150.0f, 0.0f};
f32 lbl_1_data_67C[] = {-35.0f, 0.0f, 0.0f};
f32 lbl_1_data_688[] = {0.0f, 150.0f, 0.0f, 0.0f, 0.0f, 0.0f};
f32 lbl_1_data_6A0[] = {0.0f, 100.0f, 0.0f};
f32 lbl_1_data_6AC[] = {-35.0f, 0.0f, 0.0f};
u16 lbl_1_data_6B8[] = {0x002D, 0x013B, 0x005A, 0x010E};
char lbl_1_data_6C0[] = "W06 Koopa Time 0\n";
char lbl_1_data_6D2[] = "W06 Koopa Time 2\n";
s16 lbl_1_data_6E4[] = {0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x000F, 0x0015, 0x0016, 0x0017, 0x0018, 0x0019, 0x0006, 0x0011, -1, 0x0000};
u32 lbl_1_data_704[] = {0x0000002A, 0x0000002D, 0x00000030, 0x00000033};
f32 lbl_1_data_714[] = {0.5f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f};

/* Copy a vector with a double and a float load/store pair (same helper as board/coin.c). */
static inline void W06VecCopy(register const HuVecF *src, register HuVecF *dst)
{
    register double xy;
    register float z;

    asm {
        lfd xy, 0(src)
        lfs z, 8(src)
        stfd xy, 0(dst)
        stfs z, 8(dst)
    }
}

/* ---- bodies: ObjectSetup and functions under 0x80 bytes ---- */
#pragma dont_inline on


/* ---- job r1p1 ---- */
extern void *MBMallocNum(s32 size, u32 num);
extern s32 MBBoardDataNumGet(s32 dataNum);

#define W06FX_MAGIC 0x4D425456

typedef struct W06SortRec_s {
    /* 0x00 */ u16 key;
    /* 0x02 */ s16 val;
} W06SORTREC; /* size 0x4 */
extern void fn_801567E0(W06SORTREC *base, s32 count);


extern void MBStarObjReset(int masuId);
extern void MBStarMasuNextSet(int masuId);
extern int MBStarIdFind(int masuId);


extern void MBPlayerMetalColorSet(GXColor color1, GXColor color2);


extern int MBPlayerGrpFindOther(int grpNo);
extern void MBPlayerDispSet(int playerNo, BOOL dispF);
extern void MBWipeDissolveFadeOut(void);
extern void MBWipeDissolveFadeIn(void);


extern s32 MBPlayerStarGet(s32 playerNo);
extern s32 MBPlayerCoinGet(s32 playerNo);
extern void MBPlayerWinLoseVoicePlay(s32 playerNo, s32 motNo, s32 voiceNo);
extern void MBPlayerMotionShiftSet(s32 playerNo, s32 motNo, float start, float end, u32 attr);
extern void MBPlayerMotionEndWait(int playerNo);
extern void MBPlayerMotIdleSet(int playerNo);
extern void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern u32 MBPlayerNameMesGet(int playerNo);
extern void MBTamagoEnableSet(BOOL enable);
extern void MBStarGetEvent(int playerNo, HuVecF *pos);
extern void MBStarMapViewForceEvent(int playerNo);


extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBWalkNumDispSet(int playerNo, BOOL disp);
extern void MBSaiRepeat(int playerNo);
extern void MBPlayerMetalSet(int playerNo, int on);
extern void MBPlayerBiriQSet(int playerNo, BOOL on);
extern void MBPlayerGhostSet(int playerNo, BOOL ghostF);
extern void MBPlayerCmdProcCreate(int playerNo);
extern void MBPlayerCmdEnd(int playerNo);
extern void MBPlayerCmdMotSetPush(int playerNo, int time, int motNo, float speed);
extern void MBPlayerCmdMoveOfsPush(int playerNo, int motNo, int time, float x, float y, float z);
extern void MBPlayerCmdMasuFlagJumpPush(int playerNo, int motNo, int time, u32 flag);
extern void MBPlayerCmdAngleSetPush(int playerNo, float angle);
extern void MBPlayerCmdProcStart(int playerNo);
extern void MBPlayerCmdProcWait(int playerNo);
extern void MBPlayerPosFixSnapSet(int playerNo, int snapF);
extern void MBMgCallLast(int playerNo);
extern void MBWipeFadeOutTime(s16 time);


extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBPlayerCmdLoopPush(int playerNo);
extern float MBSinDeg(float deg);


extern void MBPlayerPosSet(int playerNo, float x, float y, float z);
extern float MBAngleWrap2(float angle, float startAngle);
extern float MBPlayerRotYGet(int playerNo);
extern void MBPlayerRotYSet(int playerNo, float rotY);
extern int MBPlayerPosFixSnapGet(int playerNo);
extern void MBPlayerPosFixSnapSet(int playerNo, int snapF);


/* Mini Koopa object state (W06EvMiniKoopa process work + 0x26), driven by fn_1_A1C8. */
typedef struct W06MiniKoopa_s {
    /* 0x00 */ s16 state; /* frames of wait left before the idle motion returns */
    /* 0x02 */ s16 stepTime; /* frames into the walk step, -1 when not stepping */
    /* 0x04 */ s16 time; /* frames into the intro motion, -1 when done */
    /* 0x06 */ s16 count; /* steps counted */
    /* 0x08 */ u8 initF : 1;
    /* 0x08 */ u8 fastF : 1;
    /* 0x08 */ u8 unk08_2 : 1;
    /* 0x08 */ u8 armedF : 1; /* set at init */
    /* 0x08 */ u8 walkF : 1;
    /* 0x08 */ u8 unk08_5 : 1;
    /* 0x08 */ u8 shiftF : 1;
    /* 0x08 */ u8 unk08_7 : 1;
    /* 0x0A */ s16 vibPlayer; /* player that feels the vibration, < 0 for none */
    /* 0x0C */ s16 modelId;
    /* 0x0E */ s16 motIdle;
    /* 0x10 */ s16 motStep;
    /* 0x12 */ s16 motIntro;
    /* 0x14 */ s16 motExtra; /* motion id set by W06EvMiniKoopa */
} W06MINIKOOPA;


/* Job r1p2 engine declarations. */
extern void MBPlayerCmdWaitPush(int playerNo, int time);
extern void MBPlayerCmdMoveToVPush(int playerNo, int motNo, int time, HuVecF *pos);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);


extern void MBPlayerCmdMasuFlagJumpPush(int playerNo, int motNo, int time, u32 flag);
extern void MBPlayerCmdMoveToObjPush(int playerNo, int motNo, int time, int modelId, char *objName);
extern void MBPlayerCmdAngleSetPush(int playerNo, float angle);
extern void MBPlayerCmdProcStart(int playerNo);
extern void MBPlayerCmdProcWait(int playerNo);
extern void Hu3DMotionExec(HU3D_MODELID modelId, HU3D_MOTIONID motId, float time, BOOL copyXFormF);


extern void CharModelVoiceFlagSet(s16 charNo, BOOL fxFlag);
extern BOOL MBPadBtnADownOther(int playerNo);


typedef struct W06SortU8_s {
    /* 0x00 */ u8 key;
    /* 0x01 */ u8 val;
} W06SORTU8; /* matches SORT_U8 in board/math.c */

extern void fn_80156A14(W06SORTU8 *base, s32 count);
extern s16 MBCapsuleImageTypeGet(s16 masuId);


extern float MBCosDeg(float deg);

/* Hatena event "Cannon" (flag 0x80): the players ride a cannon model to the landing space picked by fn_1_4A78. */
extern void MBPlayerCmdCallPush(int playerNo, void *func, int arg, void *data);


extern void MBStarIdDispSetAll(int dispF);
extern void MBStarObjPosSetV(int starId, const HuVecF *pos);
extern void MBStarObjPosGet(int starId, HuVecF *pos);
extern void MBMasuTypeSet(s16 masuId, int type);
extern int MBGuideSpeakerNoGet(void);

/* Hatena event "StarReset" (fallback of W06HatenaHook): the Star drops out of its space, then a new Star space
   is picked from the open gates (not occupied by a player) and the Star rises there. */


extern void MBPlayerCmdMasuJumpPush(int playerNo, int motNo, int time, int masuId);
extern void MBPlayerPosFixCorner(int masuId, s16 *playerList, HuVecF *pos);
extern int MBPlayerPlayerCheck(int playerNo);
extern int MBPadStkTypeGet(int playerNo);
extern u16 MBPadBtnDown(int playerNo);
extern void MBPlayerPosResetAll(void);
extern void MBPlayerRotYSet(int playerNo, float rotY);

/* Hatena event "Truck" (flag 0x800): a truck drops coins over the board; the players catch the coins near them,
   the rest of the coins go to the space next to the flagged space, where the players are moved. */

extern void MBPlayerCmdMoveToPush(int playerNo, int motNo, int time, float x, float y, float z);
extern int MBPlayerCmdMasuGet(int playerNo);
extern int MBPlayerGrpFind(int playerNo);
extern int MBPlayerGrpFindOther(int playerNo);
extern void MBPlayerMotionBackupSet(int playerNo, int motNo, u32 attr);
extern void MBCameraSkipSet(BOOL skipF);
extern BOOL MBPlayerMotionEndCheck(int playerNo);


/* Hatena-style hook after the Koopa minigame (MBKoopaMgReturnHookSet): the winner's stars are paid out
   as coins, the Koopa walks the winner back to the board, and the star coins fly to the player. */

extern s16 MBPlayerGrpStarGet(int grpNo);
extern s16 MBPlayerGrpCoinGet(int grpNo);
extern int MBPlayerGrpFindPlayer(int grpNo, int tagNo);

/* Koopa time event (MBKoopaTimeEventHookSet): the Koopa walks onto the board, the gates close and reopen,
   the Star space is picked again, and the players are moved to the gates and the Star. */

extern MBMODELID MBPlayerModelGet(int playerNo);
extern int MBPlayerMotionCreate(int playerNo, int motNo);

/* Hatena event "TaiketuMiniKoopa" (flag 0x400): a helper process walks a Mini Koopa for each player of the
   duel, the players face each other, and the winner gets the coins or the star. */

/* Helper process of W06EvMiniKoopa (HuPrcChildCreate): sets up the Mini Koopa model and its motions, walks it
   beside the players, and ends when the event sets doneF. The state of the Mini Koopa is W06PROCWORK.koopa0. */


extern float MBCosDeg(float deg);


extern int MBPlayerMoveFlagCheck(int playerNo);


void ObjectSetup(void)
{
    MBObjectSetup(5, W06Create, W06Kill);
}

#pragma dont_inline off
void W06Create(void)
{
    int boardNo;
    W06WORK *work;
    int i;
    W06MODELHOOK *hook;

    work = &lbl_1_bss_124;
    boardNo = GWBoardNoGet();
    HuAudSndGrpSetSet(0x1C);
    lbl_1_bss_F34 = (W06SAVE *)&GwSystem.boardWork;
    lbl_1_bss_124.unk34[0] = lbl_1_bss_124.unk34[1] = lbl_1_bss_124.unk34[2] = lbl_1_bss_124.unk34[3] = -1;
    if (GWPartyGet() == FALSE) {
        MBMasuInit(0xF60001);
    } else {
        MBMasuInit(0xF60000);
    }
    fn_1_D370();
    for (i = 0; i < 0x15; i++) {
        lbl_1_bss_124.modelId[i] = MBModelCreate(lbl_1_data_0[i], NULL, FALSE);
        MBModelAttrSet(lbl_1_bss_124.modelId[i], 0x40000001);
    }
    for (i = 0x15; i <= 0x19; i++) {
        lbl_1_bss_124.modelId[i] = MBModelCreate(lbl_1_data_0[15], NULL, TRUE);
    }
    hook = lbl_1_data_100;
    i = 0;
    for (; hook->parent >= 0;) {
        MBModelHookSet(lbl_1_bss_124.modelId[hook->parent], hook->name, lbl_1_bss_124.modelId[hook->child]);
        i++;
        hook++;
    }
    MBModelAttrSet(lbl_1_bss_124.modelId[19], 0x8000);
    MBModelAttrReset(lbl_1_bss_124.modelId[18], 0x40000001);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[18], 0.0f);
    MBMotionTimeSet(lbl_1_bss_124.modelId[18], 0.0f);
    MBModelAttrReset(lbl_1_bss_124.modelId[10], 0x40000001);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[10], 0.0f);
    MBMotionTimeSet(lbl_1_bss_124.modelId[10], 0.0f);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[7], 2.5f);
    lbl_1_bss_124.anim4C = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF6001D), 0x10000000, 2));
    HuSprAnimLock(lbl_1_bss_124.anim4C);
    lbl_1_bss_124.anim50 = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF6001E), 0x10000000, 2));
    HuSprAnimLock(lbl_1_bss_124.anim50);
    MBScrollInit(0xF60002);
    MBCapsuleColCreate(0xF60003);
    MBLightHookSet(W06LightSet, W06LightReset);
    OSReport(lbl_1_data_274, lbl_1_bss_F34->gateOpen);
    if (MBSaveNewF) {
        memset(lbl_1_bss_F34, 0, 0xC);
        lbl_1_bss_F34->gateOpen = 0xF;
        lbl_1_bss_F34->unk01 = 3;
        if (GWPartyGet() == FALSE) {
            *((u8 *)&GwSystem + 0x16) = 0;
        }
        W06StarOrderInit();
    }
    fn_1_EDD4();
    fn_1_10624();
    MBPlayerEarlyTurnHookSet(W06EarlyTurnHook);
    MBPlayerLateTurnHookSet(W06LateTurnHook);
    i = MBMasuTypeTblGet(7, lbl_1_bss_124.starMasu);
    fn_1_101C();
    MBOpeningHelpHookSet(W06OpeningHelp);
    MBOpeningStarHookSet(NULL);
    MBOpeningViewSet((HuVecF *)lbl_1_data_25C, (HuVecF *)lbl_1_data_268, 10000.0f);
    MBShopModelHookInit(0xF6000B, W06ShopModelHook);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)W06WalkPostHook);
    MBMasuWalkPreHookSet(W06WalkPreHook);
    if (GWPartyGet() == FALSE) {
        MBStarMasuFuncSet(W06StarMasuFunc);
        MBKoopaMgReturnHookSet(W06KoopaMgReturnHook);
    }
    MBMasuHatenaHookSet((MASUEVENTHOOK)W06HatenaHook);
    MBStarMoveHookSet(W06StarMoveHook);
    MBScrollBeginHookSet(W06ScrollBeginHook);
    MBMapViewCameraSet((HuVecF *)lbl_1_data_250, (HuVecF *)lbl_1_data_244, 15000.0f);
    MBScrollCapsuleHookSet(W06ScrollCapsuleHook);
    MBKoopaTimeEventHookSet(lbl_1_data_218);
    MBKoopaTimeCameraSet((HuVecF *)lbl_1_data_228, (HuVecF *)lbl_1_data_234, lbl_1_data_240[0]);
    omAddObjEx(MBObjMan, 0x200C, 0, 0, -1, W06MainObjFunc);
    fn_1_6940(0);
    fn_1_C04C();
    fn_1_47FC(-1);
    fn_1_B730();
    MBBranchFlagSet(0x3040);
    if (GWPartyGet() == FALSE) {
        MBBranchComChoiceHookSet(W06ComBranchChoose);
    }
    HuDataDirClose(0xF60000);
}
#pragma dont_inline on

int W06ComBranchChoose(int playerNo, int linkNum, s16 *links)
{
    int bestDist;
    int dist;
    int best;
    int i;

    bestDist = 9999;
    best = -1;
    if (MBPlayerStarGet(playerNo) == 0) {
        for (i = 0; i < linkNum; i++) {
            dist = MBMasuTypeSearchEnd(links[i], 7, 1, 1);
            if (dist < bestDist) {
                best = i;
                bestDist = dist;
            }
        }
    } else {
        for (i = 0; i < linkNum; i++) {
            dist = MBMasuFlagSearchEnd(links[i], 0x100000, 0x100000, 1, 1);
            if (dist < bestDist) {
                best = i;
                bestDist = dist;
            }
        }
    }
    if (best < 0) {
        best = MBRandMod(linkNum);
    }
    return best;
}

void W06Kill(void)
{
    fn_1_F034();
    fn_1_107A4();
    HuSprAnimKill(lbl_1_bss_124.anim4C);
    HuSprAnimKill(lbl_1_bss_124.anim50);
}

void W06OpeningHelp(void)
{
    HuVecF diff;
    int i;
    int camId;
    int party1;
    int party2;
    int party3;
    s16 win;

    camId = MBCameraPush();
    MBAudFXPlay(0x348);
    party1 = GwSystem.partyF;
    if (party1) {
        win = MBWinCreate(1, 0x180019, 0);
    } else {
        win = MBWinCreate(1, 0x18001C, 0);
    }
    MBWinPlayerDisable(win, -1);
    for (i = 0; i < 4; i++) {
        MBWipeDissolveFadeOut();
        MBCameraPosViewSet(&lbl_1_data_288[i], &lbl_1_data_2B8, NULL, 5000.0f, -1.0f, 1);
        MBWipeDissolveFadeIn();
        HuPrcSleep(60);
    }
    MBWinWait(win);
    MBAudFXPlay(0x348);
    party2 = GwSystem.partyF;
    if (party2) {
        win = MBWinCreate(1, 0x18001A, 0);
    } else {
        win = MBWinCreate(1, 0x18001D, 0);
    }
    MBWinPlayerDisable(win, -1);
    HuPrcSleep(60);
    MBWipeDissolveFadeOut();
    MBModelDispSet(lbl_1_bss_124.modelId[3], FALSE);
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & 4) {
            PSVECSubtract(&lbl_1_data_2C4, &lbl_1_bss_22C[i], &diff);
            MBMasuPosSetV(i, &diff);
        }
    }
    MBWipeDissolveFadeIn();
    MBWinWait(win);
    MBWipeDissolveFadeOut();
    MBModelDispSet(lbl_1_bss_124.modelId[3], TRUE);
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & 4) {
            MBMasuPosSetV(i, &lbl_1_bss_22C[i]);
        }
    }
    MBCameraIdPop(camId, -1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    party3 = GwSystem.partyF;
    if (party3) {
        win = MBWinCreate(1, 0x18001B, 0);
        MBWinPlayerDisable(win, -1);
        MBWinWait(win);
    } else {
        win = MBWinCreate(1, 0x18001E, 0);
        MBWinPlayerDisable(win, -1);
        MBWinWait(win);
        win = MBWinCreate(1, 0x18001F, 0);
        MBWinPlayerDisable(win, -1);
        MBWinWait(win);
    }
}

void W06MainObjFunc(OMOBJ *obj)
{
    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
    } else {
        fn_1_F0D4();
    }
}

int W06WalkPreHook(int playerNo, int id)
{
    return 0;
}

int W06WalkPostHook(int playerNo, s16 id)
{
    u32 flag;
    int ret;
    int party;

    ret = 0;
    flag = MBMasuFlagGet(id);
    party = GwSystem.partyF;
    if (!party && (flag & 0x100000)) {
        W06EvWalkPost(playerNo, (int)id);
    }
    return ret;
}

int W06HatenaHook(int playerNo, s16 id)
{
    int ret;
    u32 flags;
    int party;

    ret = 1;
    if (MBPlayerMoveFlagCheck(playerNo)) {
        return 1;
    }
    flags = MBMasuFlagGet(id);
    if (flags & 0x100) {
        ret = W06EvTobiishi(playerNo, (int)id);
    } else if (flags & 0x200) {
        ret = W06EvKoopaFire(playerNo, (int)id);
    } else if (flags & 0x400) {
        ret = W06EvMiniKoopa(playerNo, (int)id);
    } else if (flags & 0x800) {
        ret = W06EvTruck(playerNo, (int)id);
    } else if (flags & 0x80) {
        ret = W06EvCannon(playerNo, (int)id);
    } else {
        party = GwSystem.partyF;
        if (!party) {
            W06KoopaTimeEvent(0);
        } else {
            ret = W06EvStarReset(playerNo, (int)id);
        }
    }
    return ret;
}

void W06EarlyTurnHook(void)
{
    fn_1_B730();
    fn_1_6940(0);
}

void W06LateTurnHook(void)
{
}

void W06LightSet(void)
{
    W06WORK *unused = &lbl_1_bss_124;
    GXColor color1 = { 0xA0, 0x40, 0x00, 0xFF };
    GXColor color2 = { 0xFF, 0x40, 0x00, 0xFF };

    Hu3DModelLightInfoSet(MBModelIDGet(lbl_1_bss_124.modelId[0]), 1);
    Hu3DFogSet(6000.0f, 70000.0f, 0xC0, 0x30, 0);
    MBPlayerMetalColorSet(color2, color1);
}

void W06LightReset(void)
{
}

void W06ShopModelHook(void)
{
}

void W06StarOrderInit(void)
{
    W06SORTREC rec[8];
    int i;

    lbl_1_bss_F34->starCur = 0;
    lbl_1_bss_F34->starNum = MBMasuTypeTblGet(7, NULL);
    for (i = 0; i < lbl_1_bss_F34->starNum; i++) {
        rec[i].val = i;
        rec[i].key = MBRandMod(0x7FFF);
    }
    fn_801567E0(rec, lbl_1_bss_F34->starNum);
    for (i = 0; i < lbl_1_bss_F34->starNum; i++) {
        lbl_1_bss_F34->starOrder[i] = rec[i].val;
    }
}

#pragma dont_inline off
void fn_1_F08(void)
{
    int cur;
    int i;
    u32 mask;
    int masuId;

    mask = W06GateMaskGet();
    cur = lbl_1_bss_F34->starCur;

    for (;;) {
        cur = (cur + 1) % lbl_1_bss_F34->starNum;
        masuId = lbl_1_bss_124.starMasu[lbl_1_bss_F34->starOrder[cur]];
        if (!(mask & MBMasuFlagGet(masuId))) {
            continue;
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (masuId == GwPlayer[i].masuId) {
                break;
            }
        }
        if (i >= MBPlayerNum) {
            break;
        }
    }
    lbl_1_bss_F34->starCur = cur;
}

void fn_1_101C(void)
{
    int i;
    int masuId;

    for (i = 0; i < lbl_1_bss_F34->starNum; i++) {
        masuId = lbl_1_bss_124.starMasu[lbl_1_bss_F34->starOrder[i]];
        if (i == lbl_1_bss_F34->starCur) {
            lbl_1_bss_F30 = masuId;
            MBMasuTypeSet(lbl_1_bss_F30, 7);
        } else if (W06GateMaskGet() & MBMasuFlagGet(masuId)) {
            MBStarObjReset(masuId);
            MBMasuTypeSet(masuId, 1);
        }
    }
    MBStarMasuNextSet(lbl_1_bss_F30);
    lbl_1_bss_F2C = MBStarIdFind(lbl_1_bss_F30);
}
#pragma dont_inline on

void W06StarMoveHook(void)
{
    int i;
    int j;
    int cur;
    int masuId;
    int masuId2;
    u32 mask;

    MBMasuTypeSet(lbl_1_bss_F30, 1);
    mask = W06GateMaskGet();
    cur = lbl_1_bss_F34->starCur;
    while (1) {
        cur = (cur + 1) % lbl_1_bss_F34->starNum;
        masuId = lbl_1_bss_124.starMasu[lbl_1_bss_F34->starOrder[cur]];
        if (!(mask & MBMasuFlagGet(masuId))) {
            continue;
        }
        for (j = 0; j < MBPlayerNum; j++) {
            if (masuId == GwPlayer[j].masuId) {
                break;
            }
        }
        if (j >= MBPlayerNum) {
            break;
        }
    }
    lbl_1_bss_F34->starCur = cur;
    for (i = 0; i < lbl_1_bss_F34->starNum; i++) {
        masuId2 = lbl_1_bss_124.starMasu[lbl_1_bss_F34->starOrder[i]];
        if (i == lbl_1_bss_F34->starCur) {
            lbl_1_bss_F30 = masuId2;
            MBMasuTypeSet(lbl_1_bss_F30, 7);
        } else if (W06GateMaskGet() & MBMasuFlagGet(masuId2)) {
            MBStarObjReset(masuId2);
            MBMasuTypeSet(masuId2, 1);
        }
    }
    MBStarMasuNextSet(lbl_1_bss_F30);
    lbl_1_bss_F2C = MBStarIdFind(lbl_1_bss_F30);
}

s16 W06ScrollBeginHook(int playerNo)
{
    return MBMasuTypeFindPathEnd(GwPlayer[playerNo].masuId, 7, TRUE, TRUE);
}

/* Status window focus for a player's group. */
static inline void W06StatusDispFocusSet(int playerNo, BOOL focusF)
{
    int grp = GwPlayer[playerNo].grp;

    MBStatusDispFocusSet(grp, focusF);
}

/* Status window move check for a player's group. */
static inline BOOL W06StatusMoveCheck(int playerNo)
{
    int grp = GwPlayer[playerNo].grp;

    return MBStatusMoveCheck(grp);
}

#pragma dont_inline off
void W06StarMasuFunc(void)
{
    HuVecF pos;
    HuVecF offset;
    char buf[16];
    int playerNo;
    int win;
    int se;
    int cost;
    int bought;
    int done;
    int other;
    int masuId;
    int afford;

    bought = 0;
    done = 0;
    afford = 0;
    cost = 20;
    MBCameraOffsetGet(&offset);
    playerNo = GwSystem.turnPlayerNo;
    other = MBPlayerGrpFindOther(playerNo);
    se = MBAudFXPlay(0x1E);
    MBStatusDispSetAll(FALSE);
    MBPlayerRotateStart(playerNo, 0, 15);
    MBTamagoEnableSet(FALSE);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBCameraMotionWait();
    W06StatusDispFocusSet(playerNo, TRUE);
    while (!W06StatusMoveCheck(playerNo)) {
        HuPrcVSleep();
    }
    masuId = GwPlayer[playerNo].masuId;
    if (MBPlayerStarGet(playerNo) > 0) {
        done = 1;
    } else if (MBPlayerCoinGet(playerNo) < cost) {
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 8.0f, 0);
        sprintf(buf, lbl_1_data_2D0, cost);
        MBAudFXPlay(0x349);
        win = MBWinCreate(1, 0x180021, 0);
        MBWinInsertMesSet(win, (u32)buf, 0);
        MBPlayerMotionEndWait(playerNo);
        MBPlayerMotIdleSet(playerNo);
        MBWinWait(win);
    } else {
        afford = 1;
    }
    if (afford) {
        MBAudFXPlay(0x347);
        win = MBWinCreate(1, 0x180020, 0);
        MBWinInsertMesSet(win, MBPlayerNameMesGet(playerNo), 0);
        MBWinWait(win);
        sprintf(buf, lbl_1_data_2D0, cost);
        win = MBWinCreateChoice(2, 0x180022, 0, 0);
        MBWinInsertMesSet(win, (u32)buf, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceUpSet();
        }
        MBWinWait(win);
        if (MBWinChoiceGet(win) == -1 || MBWinChoiceGet(win) == 1) {
            MBAudFXPlay(0x349);
            win = MBWinCreate(1, 0x180027, 0);
            MBWinWait(win);
        } else {
            MBAudFXPlay(0x347);
            win = MBWinCreate(1, 0x180023, 0);
            MBWinWait(win);
            MBCoinAddProcExec(0, playerNo, -cost, -cost, 0, 0, 0, 0);
            if (se != -1) {
                MBAudFXStop(se);
            }
            se = -1;
            masuId = GwPlayer[playerNo].masuId;
            MBMasuPosGet(masuId, &pos);
            _SetFlag(0x1001C);
            MBStarGetEvent(playerNo, NULL);
            MBStarMapViewForceEvent(playerNo);
            _ClearFlag(0x1001C);
            done = 1;
            bought = 1;
        }
    }
    if (done) {
        fn_1_1840(playerNo, bought);
    } else if (MBPlayerStarGet(other) > 0) {
        MBAudFXPlay(0x348);
        win = MBWinCreate(1, 0x180026, 0);
        MBWinInsertMesSet(win, MBPlayerNameMesGet(other), 0);
        MBWinWait(win);
    }
    if (se != -1) {
        MBAudFXStop(se);
    }
    se = -1;
    if (!bought) {
        W06StatusDispFocusSet(playerNo, FALSE);
        while (!W06StatusMoveCheck(playerNo)) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
    }
    _ClearFlag(0x1001C);
    MBCameraFocusPlayerSet(GwSystem.turnPlayerNo);
    MBTamagoEnableSet(TRUE);
    MBCameraMotionWait();
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
}
#pragma dont_inline on

void fn_1_1840(int grpNo, BOOL flag)
{
    int win;
    int other;
    int masuId;

    other = MBPlayerGrpFindOther(grpNo);
    if (flag) {
        win = MBWinCreate(1, 0x180024, 0);
    } else {
        MBAudFXPlay(0x347);
        win = MBWinCreate(1, 0x180028, 0);
    }
    MBWinWait(win);
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    if (masuId == GwPlayer[other].masuId) {
        MBWipeDissolveFadeOut();
        MBPlayerDispSet(other, FALSE);
        MBWipeDissolveFadeIn();
    }
    MBCameraPush();
    MBCameraMasuViewSet(masuId, NULL, NULL, MBCameraViewZoomGet(2), -1.0f, 0x78);
    MBCameraMotionWait();
    win = MBWinCreate(1, 0x180025, 0);
    MBWinWait(win);
    HuPrcSleep(30);
    MBWipeDissolveFadeOut();
    MBPlayerDispSet(other, TRUE);
    MBCameraPop(1);
    MBWipeDissolveFadeIn();
}

/* Walk-post event on a flagged space: asks the player to enter the gate, then plays the warp cutscene. */
int W06EvWalkPost(int playerNo, int masuId)
{
    HuVecF pos;
    float rot;
    float scale;
    int maxT;
    int t;
    int i;
    int jingle;
    int other;
    u32 flags;
    int win;
    int dstMasu;
    int mdlA;
    int mdlB;

    jingle = -1;
    other = MBPlayerGrpFindOther(playerNo);
    flags = MBMasuFlagGet(masuId);
    if (MBPlayerStarGet(playerNo) <= 0) {
        return 0;
    }
    MBPlayerMotIdleSet(playerNo);
    MBWalkNumDispSet(playerNo, FALSE);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x180029, 0);
    MBWinWait(win);
    win = MBWinCreateChoice(2, 0x18002A, 0, 0);
    if (GwPlayer[playerNo].comF) {
        MBComChoiceUpSet();
    }
    MBWinWait(win);
    if (MBWinChoiceGet(win) == -1 || MBWinChoiceGet(win) == 1) {
        MBAudFXPlay(0x349);
        win = MBWinCreate(1, 0x18002C, 0);
        MBWinWait(win);
        MBWalkNumDispSet(playerNo, TRUE);
        return 0;
    }
    MBAudFXPlay(0x347);
    win = MBWinCreate(1, 0x18002B, 0);
    MBWinWait(win);
    MBSaiRepeat(playerNo);
    dstMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    HuPrcSleep(30);
    MBWipeDissolveFadeOut();
    fn_1_C4E4(flags & 0xF);
    if (dstMasu == GwPlayer[other].masuId) {
        MBPlayerDispSet(other, FALSE);
        MBPlayerPosFixSnapSet(other, 0);
    }
    MBWipeDissolveFadeIn();
    MBStatusDispSetAll(FALSE);
    MBPlayerMetalSet(playerNo, 0);
    MBPlayerBiriQSet(playerNo, 0);
    MBPlayerGhostSet(playerNo, 0);
    mdlA = MBModelCreate(0x110000, (const int *)lbl_1_data_2F4, FALSE);
    MBMotionSet(mdlA, 2, 0);
    MBMotionTimeSet(mdlA, 50.0f);
    MBMotionSpeedSet(mdlA, 0.0f);
    MBModelDispSet(mdlA, FALSE);
    mdlB = MBModelCreate(0x110023, NULL, FALSE);
    MBModelDispSet(mdlB, FALSE);
    HuDataDirClose(0x110000);
    i = 0;
    for (; i < 4;) {
        if (flags & lbl_1_data_208[i]) {
            break;
        }
        i++;
    }
    MBPlayerCommonMotionCreate(playerNo, 0x14);
    MBPlayerCommonMotionCreate(playerNo, 4);
    MBPlayerCommonMotionCreate(playerNo, 0x15);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdMasuFlagJumpPush(playerNo, lbl_1_data_2E4[i], 0, lbl_1_data_2D4[i]);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 5, 0, lbl_1_data_2D4[i]);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 4, 0, lbl_1_data_2D4[i]);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 4, 0, lbl_1_data_2D4[i]);
    MBPlayerCmdProcWait(playerNo);
    GwPlayer[playerNo].walkNum = 0;
    GwPlayer[playerNo].masuId = dstMasu;
    MBCameraMasuViewSet(dstMasu, (HuVecF *)lbl_1_data_308, NULL, MBCameraViewZoomGet(0), -1.0f, 0x3C);
    MBMusFadeOutSpeed(0, 1000);
    MBPlayerCmdMotSetPush(playerNo, 0x3C, 0x14, 1.0f);
    MBPlayerCmdProcWait(playerNo);
    jingle = MBMusJinglePlay(0x5E);
    MBPlayerCmdMotSetPush(playerNo, 0, 4, 1.0f);
    MBPlayerCmdMoveOfsPush(playerNo, 4, 0, -200.0f, 0.0f, 200.0f);
    MBPlayerCmdAngleSetPush(playerNo, 180.0 * (atan2(300.0, -300.0) / 3.141592653589793));
    omVibrate(playerNo, 20, 4, 4);
    MBMasuPosGet(dstMasu, &pos);
    MBModelPosSetV(mdlB, &pos);
    MBModelDispSet(mdlB, TRUE);
    maxT = 60;
    for (t = 1; t <= maxT; t++) {
        scale = (float)t / (float)maxT;
        scale *= 2.0f;
        MBModelScaleSet(mdlB, scale, scale, scale);
        HuPrcVSleep();
    }
    MBModelDispSet(mdlA, TRUE);
    MBMotionSpeedSet(mdlA, 0.25f);
    maxT = 60;
    for (t = 1; t <= maxT; t++) {
        scale = 1.0f - (float)t / (float)maxT;
        MBModelPosSet(mdlA, pos.x, pos.y - 100.0f * (2.0f * scale), pos.z);
        HuPrcVSleep();
    }
    MBMotionShiftSet(mdlA, 3, 0.0f, 16.0f, 0x40000001);
    MBAudFXPlay(0x34D);
    maxT = 15;
    for (t = 1; t < maxT; t++) {
        scale = 1.0f - (float)t / (float)maxT;
        scale *= 2.0f;
        MBModelScaleSet(mdlB, scale, scale, scale);
        HuPrcVSleep();
    }
    MBModelDispSet(mdlB, FALSE);
    MBPlayerCmdProcWait(playerNo);
    MBMusJingleWait(jingle);
    MBMusPlay(0, 0x21, 0x7F, 0);
    win = MBWinCreate(1, 0x18002D, 7);
    MBWinWait(win);
    MBMotionShiftSet(mdlA, 1, 110.0f, 16.0f, 0);
    MBAudFXPlay(0x34F);
    win = MBWinCreate(1, 0x18002E, 7);
    MBWinWait(win);
    while (!MBMotionEndCheck(mdlA)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet(mdlA, 4, 0.0f, 16.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    MBModelDispSet(mdlB, TRUE);
    rot = 0.0f;
    maxT = 30;
    for (t = 1; t <= maxT; t++) {
        scale = (float)t / (float)maxT;
        scale *= 3.5f;
        MBModelScaleSet(mdlB, scale, scale, scale);
        rot += 10.0f;
        if (rot >= 360.0f) {
            rot -= 360.0f;
        }
        MBModelRotSet(mdlB, 0.0f, rot, 0.0f);
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, 0x15, 0);
    MBPlayerCmdMoveOfsPush(playerNo, 0, 0x3C, 0.0f, -20.0f, 0.0f);
    maxT = 60;
    for (t = 1; t <= maxT; t++) {
        scale = (float)t / (float)maxT;
        MBModelPosSet(mdlA, pos.x, pos.y - 100.0f * (3.0f * scale), pos.z);
        rot += 10.0f;
        if (rot >= 360.0f) {
            rot -= 360.0f;
        }
        MBModelRotSet(mdlB, 0.0f, rot, 0.0f);
        HuPrcVSleep();
    }
    maxT = 15;
    for (t = 1; t < maxT; t++) {
        scale = 1.0f - (float)t / (float)maxT;
        scale *= 3.5f;
        MBModelScaleSet(mdlB, scale, scale, scale);
        rot += 10.0f;
        if (rot >= 360.0f) {
            rot -= 360.0f;
        }
        MBModelRotSet(mdlB, 0.0f, rot, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet(mdlB, FALSE);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeSpecialFadeInCreate(3, 1);
    MBCameraFocusReset();
    MBCameraPosTargetSet(0.0f, 3000.0f, -100.0f);
    MBCameraRotSet(80.0f, 0.0f, 0.0f);
    MBCameraZoomSet(500.0f);
    MBWipeSpecialFadeOutCreate(3, 60);
    MBWipeFadeOutTime(1);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCommonMotionKill(playerNo, 0x14);
    MBPlayerCommonMotionKill(playerNo, 4);
    MBPlayerCommonMotionKill(playerNo, 0x15);
    MBModelKill(mdlA);
    MBModelKill(mdlB);
    MBPlayerDispSet(other, TRUE);
    MBMgCallLast(playerNo);
    return 1;
}

void W06KoopaMgReturnHook(void)
{
    HuVecF pos14;
    HuVecF pos8;
    s32 coinIds[8];
    s32 i;
    MBCOINOBJ *coin;
    int playerNo;
    s32 maxTime;
    int ringMdl;
    int other;
    int koopaMdl;
    int masuFlag;
    s32 timer;
    s32 added;
    s32 live;
    int win;
    s32 stars;
    s16 coinDisp;
    f32 t;
    f32 rotY;

    playerNo = GwSystem.turnPlayerNo;
    other = MBPlayerGrpFindOther(playerNo);
    masuFlag = MBMasuMoveFlagFindPath(-1, 0x8000);
    ringMdl = MBModelCreate(0x110023, NULL, FALSE);
    MBModelDispSet(ringMdl, FALSE);
    MBCameraSkipSet(FALSE);
    MBCameraMasuViewSet(masuFlag, (HuVecF *)lbl_1_data_328, (HuVecF *)lbl_1_data_334, MBCameraViewZoomGet(0), -1.0f, 1);
    MBCameraSkipSet(TRUE);

    if (MBMgCoinResultGet(playerNo) > 0) {
        HuDataDirClose(0x110000);
        MBMasuPosGet(masuFlag, &pos14);
        MBPlayerPosFixSnapSet(playerNo, 0);
        MBPlayerPosSet(playerNo, pos14.x, pos14.y - 220.0f, pos14.z);
        MBPlayerCmdProcCreate(playerNo);
        MBPlayerCmdProcStart(playerNo);
        MBWipeFadeInMain(60);
        if (GwPlayer[other].masuId == masuFlag) {
            MBPlayerCmdProcCreate(other);
            MBPlayerCmdProcStart(other);
            MBPlayerCmdMoveToPush(other, 4, 0, pos14.x - 200.0f, pos14.y, pos14.z - 200.0f);
            MBPlayerCmdAngleSetPush(other, 0.0f);
            MBPlayerCmdEnd(other);
        }
        MBModelPosSetV(ringMdl, &pos14);
        MBModelDispSet(ringMdl, TRUE);
        maxTime = 30;
        for (i = 1; i <= maxTime; i++) {
            t = (f32)i / maxTime;
            t *= 2.0f;
            MBModelScaleSet(ringMdl, t, t, t);
            HuPrcVSleep();
        }
        MBPlayerCmdMoveToPush(playerNo, 5, 60, pos14.x, pos14.y, pos14.z + 200.0f);
        MBPlayerCmdWaitPush(playerNo, 30);
        maxTime = 30;
        for (i = 1; i < maxTime; i++) {
            t = 1.0f - (f32)i / maxTime;
            t *= 2.0f;
            MBModelScaleSet(ringMdl, t, t, t);
            HuPrcVSleep();
        }
        MBModelDispSet(ringMdl, FALSE);
        MBPlayerCmdEnd(playerNo);
        MBPlayerCmdProcWait(playerNo);
        MBModelKill(ringMdl);
        MBSingleWin(playerNo);
    }

    koopaMdl = MBModelCreate(0x110000, (const int *)lbl_1_data_314, FALSE);
    MBMotionSet(koopaMdl, 2, 0);
    MBMotionTimeSet(koopaMdl, 50.0f);
    MBMotionSpeedSet(koopaMdl, 0.0f);
    MBModelDispSet(koopaMdl, FALSE);
    HuDataDirClose(0x110000);
    MBPlayerCommonMotionCreate(playerNo, 11);
    MBPlayerCommonMotionCreate(playerNo, 25);
    MBMasuPosGet(masuFlag, &pos14);
    MBPlayerPosFixSnapSet(playerNo, 0);
    MBPlayerPosSet(playerNo, pos14.x - 100.0f, pos14.y - 150.0f, pos14.z + 100.0f);
    MBPlayerDispSet(playerNo, FALSE);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcStart(playerNo);
    MBMusPlay(1, 0x21, 0x7F, 0);
    MBWipeFadeInMain(60);
    if (GwPlayer[other].masuId == masuFlag) {
        MBPlayerCmdProcCreate(other);
        MBPlayerCmdProcStart(other);
        MBPlayerCmdMoveToPush(other, 4, 0, pos14.x - 200.0f, pos14.y, pos14.z - 200.0f);
        MBPlayerCmdAngleSetPush(other, 0.0f);
        MBPlayerCmdEnd(other);
    }
    MBModelPosSetV(ringMdl, &pos14);
    MBModelDispSet(ringMdl, TRUE);
    rotY = 0.0f;
    maxTime = 30;
    for (i = 1; i <= maxTime; i++) {
        t = (f32)i / maxTime;
            t *= 3.0f;
        MBModelScaleSet(ringMdl, t, t, t);
        rotY += 10.0f;
        if (rotY >= 360.0f) {
            rotY -= 360.0f;
        }
        MBModelRotSet(ringMdl, 0.0f, rotY, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet(koopaMdl, TRUE);
    MBMotionSpeedSet(koopaMdl, 0.25f);
    maxTime = 60;
    for (i = 1; i <= maxTime; i++) {
        t = 1.0f - (f32)i / maxTime;
        MBModelPosSet(koopaMdl, pos14.x, pos14.y - 100.0f * (2.0f * t), pos14.z);
        rotY += 10.0f;
        if (rotY >= 360.0f) {
            rotY -= 360.0f;
        }
        MBModelRotSet(ringMdl, 0.0f, rotY, 0.0f);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x352);
    MBMotionShiftSet(koopaMdl, 3, 0.0f, 16.0f, 0x40000001);
    MBPlayerDispSet(playerNo, TRUE);
    MBPlayerMotionSet(playerNo, 0x19, 0x40000001);
    MBPlayerCmdMoveToPush(playerNo, 7, 60, pos14.x - 250.0f, pos14.y, pos14.z + 250.0f);
    MBPlayerCmdMotSetPush(playerNo, 1, 11, 1.0f);
    maxTime = 60;
    for (i = 1; i < maxTime; i++) {
        t = 1.0f - (f32)i / maxTime;
            t *= 3.0f;
        MBModelScaleSet(ringMdl, t, t, t);
        rotY += 10.0f;
        if (rotY >= 360.0f) {
            rotY -= 360.0f;
        }
        MBModelRotSet(ringMdl, 0.0f, rotY, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet(ringMdl, FALSE);
    MBModelKill(ringMdl);
    MBAudFXPlay(0x351);
    win = MBWinCreate(1, 0x18002F, 7);
    MBWinWait(win);
    MBMotionShiftSet(koopaMdl, 4, 0.0f, 16.0f, 0);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    MBPlayerPosGet(playerNo, &pos14);
    MBModelPosGet(koopaMdl, &pos8);
    pos14.y += 50.0f;
    pos8.y += 200.0f;
    stars = MBPlayerStarGet(playerNo);
    live = timer = added = 0;
    maxTime = 60;
    for (i = 0; i < 8; i++) {
        coinIds[i] = 0;
    }
    while (stars > added || live != 0) {
        timer--;
        if (stars > added && timer <= 0) {
            for (i = 0; i < 8; i++) {
                if (coinIds[i] == 0) {
                    break;
                }
            }
            if (i < 8) {
                coinIds[i] = MBStarMdlCreate();
                coin = MBCoinMdlGet(coinIds[i]);
                coin->work[0] = 0;
                coin->work[1] = maxTime;
                timer = 15;
                maxTime = 30;
                if (added <= 0) {
                    timer = 60;
                }
                added++;
                MBPlayerStarAdd(playerNo, -1);
            }
        }
        live = 0;
        for (i = 0; i < 8; i++) {
            if (coinIds[i] == 0) {
                continue;
            }
            live++;
            coin = MBCoinMdlGet(coinIds[i]);
            coin->work[0]++;
            t = (f32)coin->work[0] / (f32)coin->work[1];
            PSVECSubtract(&pos8, &pos14, &coin->pos);
            PSVECScale(&coin->pos, &coin->pos, t);
            PSVECAdd(&coin->pos, &pos14, &coin->pos);
            coin->pos.y += 100.0f * (3.0f * MBSinDeg(180.0f * t));
            coin->scale.x = coin->scale.y = coin->scale.z = MBSinDeg(180.0f * t);
            coin->rot.y = 360.0f * t - 180.0f;
            if (coin->work[0] >= coin->work[1]) {
                MBCoinMdlNumDec(coinIds[i]);
                coinIds[i] = 0;
            }
        }
        HuPrcVSleep();
    }

    coinDisp = MBCoinDispPlayerCreate(1, playerNo, -stars, -1, 1);
    i = coinDisp;
    while (!MBCoinDispKillCheck(i)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet(koopaMdl, 3, 0.0f, 16.0f, 0x40000001);
    MBAudFXPlay(0x34D);
    win = MBWinCreate(1, 0x180030, 7);
    MBWinWait(win);
    HuPrcSleep(30);
    MBMusFadeOutSpeed(1, 1000);
    HuPrcSleep(6);
    MBWipeSpecialFadeInCreate(3, 1);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdProcWait(playerNo);
    MBModelKill(koopaMdl);
    MBPlayerRotYSet(playerNo, 0.0f);
    MBPlayerPosResetAll();
    HuPrcSleep(1);
}

int W06EvCannon(int playerNo, int masuId)
{
    W06CANNONWORK work0;
    W06CANNONWORK work1;
    Mtx mtx;
    HuVecF masuPos;
    HuVecF modelPos;
    s16 modelId[2];
    s16 playerList[2];
    s16 rotY[2];
    s16 cannonNo[2];
    f32 angle;
    f32 scale;
    int win;
    int k;
    int dst;
    int i;
    int n;
    u32 flag;
    int eff25;
    int other;
    int eff24;
    f32 step;
    u32 se;
    int modeIdx;

    flag = MBMasuFlagGet(masuId);
    if (MBPlayerMoveFlagCheck(playerNo)) {
        return 0;
    }
    OSReport(lbl_1_data_3C8);
    for (i = 0; lbl_1_data_340[i][0] != 0; i++) {
        if (flag & lbl_1_data_340[i][0]) {
            break;
        }
    }
    modeIdx = i;
    fn_1_47FC(lbl_1_data_340[modeIdx][1]);
    HuPrcVSleep();

    MBMasuPosGet(masuId, &masuPos);
    MBModelPosGet(lbl_1_bss_124.modelId[8], &modelPos);
    angle = (f32)(180.0 * (atan2(modelPos.x - masuPos.x, modelPos.z - masuPos.z) / 3.141592653589793));

    other = MBPlayerOtherGet(playerNo);
    n = 1;
    if (other >= 0) {
        n++;
    }
    playerList[0] = playerNo;
    playerList[1] = other;
    cannonNo[0] = cannonNo[1] = 0;
    if (other >= 0) {
        cannonNo[0] = cannonNo[1] = MBRandMod(3) + 1;
        while (cannonNo[0] == cannonNo[1]) {
            cannonNo[1] = MBRandMod(3) + 1;
        }
    }
    modelId[0] = modelId[1] = -1;
    for (i = 0; i < n; i++) {
        modelId[i] = MBModelCreate(lbl_1_data_39C[cannonNo[i]], (const int *)lbl_1_data_38C, FALSE);
        MBModelRotSet(modelId[i], 0.0f, angle, 0.0f);
        MBMotionSet(modelId[i], 3, 0x40000001);
        MBPlayerPosGet(playerList[i], &masuPos);
        MBModelPosSetV(modelId[i], &masuPos);
        MBModelScaleSet(modelId[i], 1.0f, 0.01f, 1.0f);
        MBModelDispSet(modelId[i], FALSE);
        HuDataDirClose(lbl_1_data_39C[cannonNo[i]]);
    }
    HuDataDirClose(0x140000);

    for (i = 0; i < n; i++) {
        MBPlayerCommonMotionCreate(playerList[i], 0x19);
        MBPlayerCommonMotionCreate(playerList[i], 0x14);
        MBPlayerMotionShiftSet(playerList[i], 0x14, 0.0f, 18.0f, 0x40000001);
        MBPlayerPosFixSnapSet(playerList[i], 0);
        rotY[i] = (s16)MBPlayerRotYGet(playerList[i]);
    }
    MBCameraViewSet(playerNo, 0);
    HuPrcSleep(60);
    for (i = 0; i < n; i++) {
        MBModelDispSet(modelId[i], TRUE);
        MBPlayerMotionShiftSet(playerList[i], 0x19, 0.0f, 18.0f, 0x40000001);
    }
    MBAudFXPlay(0x35F);

    for (i = 1; i < 18U; i++) {
        scale = 0.055555556f * (f32)i;
        for (k = 0; k < n; k++) {
            MBModelScaleSet(modelId[k], 1.0f, scale, 1.0f);
            MBModelPosGet(modelId[k], &masuPos);
            masuPos.y += 100.0f * (1.2f * scale);
            MBPlayerPosSetV(playerList[k], &masuPos);
            MBPlayerRotSet(playerList[k], 0.0f, (f32)rotY[k] + scale * MBAngleWrap2(angle, (f32)rotY[k]), 0.0f);
        }
        HuPrcVSleep();
    }

    MBCameraViewSet(playerNo, 2);
    win = MBWinCreate(1, 0x180000, lbl_1_data_3AC[cannonNo[0]]);
    MBWinWait(win);
    MBCameraPush();
    MBCameraModelViewSet(lbl_1_bss_124.modelId[8], NULL, (HuVecF *)lbl_1_data_3BC, 3500.0f, -1.0f, 60);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[8], 1.0f);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdCallPush(playerNo, fn_1_4020, lbl_1_bss_124.modelId[8], lbl_1_data_380[0]);
    MBPlayerCmdCallPush(playerNo, fn_1_4020, lbl_1_bss_124.modelId[8], lbl_1_data_380[1]);
    MBPlayerCmdLoopPush(playerNo);
    MBPlayerCmdProcStart(playerNo);
    MBMotionIdleSet(modelId[0], 1);
    MBMotionPlay(modelId[0], 2, 0x40000004);
    MBMotionSpeedSet(modelId[0], 1.75f);
    MBAudFXPlay(0x35D);
    if (other >= 0) {
        HuPrcSleep(30);
        MBPlayerCmdProcCreate(other);
        MBPlayerCmdCallPush(other, fn_1_4020, lbl_1_bss_124.modelId[8], lbl_1_data_380[0]);
        MBPlayerCmdCallPush(other, fn_1_4020, lbl_1_bss_124.modelId[8], lbl_1_data_380[2]);
        MBPlayerCmdLoopPush(other);
        MBPlayerCmdProcStart(other);
        MBMotionIdleSet(modelId[1], 1);
        MBMotionPlay(modelId[1], 2, 0x40000004);
        MBMotionSpeedSet(modelId[1], 1.75f);
        MBAudFXPlay(0x35D);
    }
    while (MBMotionTimeGet(lbl_1_bss_124.modelId[8]) < 130.0f) {
        HuPrcVSleep();
    }
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);

    dst = fn_1_4A78(lbl_1_data_340[modeIdx][0] ^ 0xF);
    work0.masuId = work1.masuId = dst;
    MBPlayerCmdCallPush(playerNo, fn_1_418C, 0, &work0);
    MBPlayerCmdCallPush(other, fn_1_418C, 1, &work1);

    se = MBAudFXPlay(0x4C7);
    MBModelPosGet(lbl_1_bss_124.modelId[8], &masuPos);
    MBMasuPosGet(dst, &modelPos);
    PSVECSubtract(&modelPos, &masuPos, &masuPos);
    modelPos.x = modelPos.z = 0.0f;
    modelPos.y = (f32)(180.0 * (atan2(masuPos.x, masuPos.z) / 3.141592653589793));
    MBModelRotGet(lbl_1_bss_124.modelId[8], &masuPos);
    k = (int)(2.0f * MBAngleWrap2(modelPos.y, masuPos.y));
    for (i = 0; i < abs(k); i++) {
        if (k >= 0) {
            step = 0.5f;
        } else {
            step = -0.5f;
        }
        masuPos.y += step;
        MBModelRotSetV(lbl_1_bss_124.modelId[8], &masuPos);
        if (MBMotionTimeGet(lbl_1_bss_124.modelId[8]) >= 238.0f) {
            MBMotionSpeedSet(lbl_1_bss_124.modelId[8], 0.0f);
        }
        HuPrcVSleep();
    }
    MBAudFXStop(se);
    while (MBMotionTimeGet(lbl_1_bss_124.modelId[8]) < 238.0f) {
        HuPrcVSleep();
    }
    MBMotionSpeedSet(lbl_1_bss_124.modelId[8], 0.0f);
    HuPrcSleep(30);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[8], 2.0f);

    eff25 = MBEffectColorCreate(lbl_1_bss_124.anim4C, 50, fn_1_4BCC, 5, 0);
    MBModelPosGet(lbl_1_bss_124.modelId[8], &masuPos);
    MBModelRotGet(lbl_1_bss_124.modelId[8], &modelPos);
    Hu3DModelPosSetV(eff25, &masuPos);
    Hu3DModelRotSetV(eff25, &modelPos);
    eff24 = MBEffectColorCreate(lbl_1_bss_124.anim4C, 30, fn_1_5004, 5, 0);
    Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_124.modelId[8]), lbl_1_data_3E2, mtx);
    MBModelRotGet(lbl_1_bss_124.modelId[8], &modelPos);
    modelPos.x = -35.0f;
    Hu3DModelRotSetV(eff24, &modelPos);
    masuPos.x = masuPos.y = 0.0f;
    masuPos.z = 600.0f;
    PSMTXMultVec(mtx, &masuPos, &masuPos);
    Hu3DModelPosSetV(eff24, &masuPos);
    MBAudFXPlay(0x4C8);
    MBCameraQuakeSet(18, 300.0f);
    work0.riseF = 1;
    HuPrcSleep(6);
    work1.riseF = 1;
    HuPrcSleep(60);
    MBWipeDissolveFadeOut();
    MBEffectKill(eff25);
    MBEffectKill(eff24);
    for (i = 0; i < n; i++) {
        if (modelId[i] >= 0) {
            MBModelKill(modelId[i]);
        }
        MBPlayerCommonMotionKill(playerList[i], 0x19);
        MBPlayerCommonMotionKill(playerList[i], 0x14);
    }
    fn_1_47FC(-1);
    MBCameraMasuViewSet(dst, 0, 0, 2000.0f, -1.0f, 0);
    MBWipeDissolveFadeIn();
    work0.launchF = 1;
    HuPrcSleep(6);
    work1.launchF = 1;
    HuPrcSleep(90);
    MBCameraMasuViewSet(dst, 0, 0, 5000.0f, -1.0f, 60);
    MBCameraMotionWait();
    HuPrcSleep(60);
    GwPlayer[playerNo].masuId = dst;
    MBWipeSpecialFadeInCreate(1, 1);
    work0.landF = work1.landF = 1;
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    if (other >= 0) {
        GwPlayer[other].masuId = dst;
    }
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBWipeSpecialFadeOutCreate(1, 60);
    return 1;
}

/* Cannon player arc: the player slides towards the bone position along a sine hump for 24 frames. */
void fn_1_4020(int playerNo, int modelNo, char *objName)
{
    HuVecF posA;
    HuVecF posB;
    float t;
    int i;

    MBPlayerPosGet(playerNo, &posA);
    for (i = 1; i < 24; i++) {
        t = 0.041666668f * i;
        Hu3DModelObjPosGet(MBModelIDGet(modelNo), objName, &posB);
        PSVECSubtract(&posB, &posA, &posB);
        PSVECScale(&posB, &posB, t);
        PSVECAdd(&posA, &posB, &posB);
        posB.y += 100.0 * (3.0 * sin(3.141592653589793 * (180.0f * t) / 180.0));
        MBPlayerPosSetV(playerNo, &posB);
        HuPrcVSleep();
    }
    omVibrate(playerNo, 20, 4, 4);
}

/* Cannon flight: the player is lifted under the cannon, then flies along an arc to the landing space. */
void fn_1_418C(int playerNo, int shortF, W06CANNONWORK *work)
{
    Mtx mtx;
    Mtx rotM;
    HuVecF pos;
    HuVecF rot;
    HuVecF fixPos;
    HuVecF axis = { 0.0f, 0.0f, 1.0f }; // MATCH HACK
    f32 height;
    f32 limit;
    f32 t;
    int i;
    int effId;

    height = 0.0f;
    work->unk06 = work->riseF = work->launchF = work->landF = 0;
    MBPlayerMotionSet(playerNo, 1, 0x40000001);
    MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
    MBPlayerCommonMotionCreate(playerNo, 11);
    limit = 450.0f;
    if (shortF) {
        limit -= 200.0f;
    }
    while (work->riseF == 0) {
        if (height < limit) {
            height += 10.0f;
        }
        Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_124.modelId[8]), lbl_1_data_3E2, work->mtx);
        MBMtxRotAxisDeg(mtx, 'X', 90.0f);
        PSMTXConcat(work->mtx, mtx, work->mtx);
        pos.x = pos.z = 0.0f;
        pos.y = height;
        PSMTXMultVec(work->mtx, &pos, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        PSMTXCopy(work->mtx, mtx);
        mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
        MBPlayerMtxSet(playerNo, mtx);
        HuPrcVSleep();
    }
    omVibrate(playerNo, 20, 4, 4);
    for (i = 0; i < 60U; i++) { // MATCH HACK
        height += 50.0f;
        pos.x = pos.z = 0.0f;
        pos.y = height;
        PSMTXMultVec(work->mtx, &pos, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        PSMTXCopy(work->mtx, mtx);
        mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
        MBMtxRotAxisDeg(rotM, 'Y', (f32)fmod((double)(i * 50), 360.0));
        PSMTXConcat(mtx, rotM, mtx);
        MBPlayerMtxSet(playerNo, mtx);
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, FALSE);
    GwPlayer[playerNo].masuTarget = work->masuId;
    while (work->launchF == 0) {
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, TRUE);
    MBModelRotGet(lbl_1_bss_124.modelId[8], &rot);
    pos.x = -MBSinDeg(rot.y);
    pos.y = 0.0f;
    pos.z = -MBCosDeg(rot.y);
    MBPlayerPosFixPosGet(playerNo, work->masuId, 0, 0, &fixPos);

    for (i = 1; i <= 60U; i++) { // MATCH HACK
        MBMasuPosGet(work->masuId, &rot);
        t = (f32)i / 60.0f;
        rot.x = fixPos.x + 100.0f * (20.0f * (pos.x * (1.0f - t)));
        rot.y = fixPos.y + 100.0f * (20.0f * MBSinDeg(60.0f * (1.0f - t)));
        rot.z = fixPos.z + 100.0f * (20.0f * (pos.z * (1.0f - t)));
        MBPlayerPosSetV(playerNo, &rot);
        PSMTXCopy(work->mtx, mtx);
        mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
        MBMtxRotAxisDeg(rotM, 'X', 90.0f * t);
        PSMTXConcat(mtx, rotM, mtx);
        MBMtxRotAxisDeg(rotM, 'Y', (f32)fmod((double)(i * 50), 360.0));
        PSMTXConcat(mtx, rotM, mtx);
        MBPlayerMtxSet(playerNo, mtx);
        HuPrcVSleep();
    }
    PSMTXIdentity(mtx);
    MBPlayerMtxSet(playerNo, mtx);
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    effId = MBEffectColorCreate(lbl_1_bss_124.anim50, 100, fn_1_53A4, 5, 1);
    MBPlayerPosGet(playerNo, &pos);
    Hu3DModelPosSetV(effId, &pos);
    MBAudFXPlay(0x4C9);
    omVibrate(playerNo, 20, 4, 4);
    if (MBPlayerMoveFlagTeamCheck(playerNo)) {
        MBCameraQuakeSet(30, 100.0f);
    }
    while (work->landF == 0) {
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, 1, 0x40000001);
    MBPlayerCommonMotionKill(playerNo, 11);
    MBEffectKill(effId);
}

void fn_1_47FC(int mode)
{
    W06MODELHOOK *hook;
    int found;
    int model;
    Mtx mtx;
    HuVecF pos;
    HuVecF dir;

    MBModelAttrReset(lbl_1_bss_124.modelId[8], 0x40000001);
    MBMotionTimeSet(lbl_1_bss_124.modelId[8], 0.0f);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[8], 0.0f);
    MBModelAttrSet(lbl_1_bss_124.modelId[9], 0x40000002);
    MBMotionTimeSet(lbl_1_bss_124.modelId[9], 0.0f);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[9], 0.0f);
    for (hook = lbl_1_data_424; hook->parent >= 0; hook++) {
        MBModelHookObjReset(lbl_1_bss_124.modelId[hook->parent], hook->name);
    }
    found = 0;
    for (hook = lbl_1_data_424; hook->parent >= 0; hook++) {
        if (hook->parent == mode) {
            found = 1;
            model = lbl_1_bss_124.modelId[8];
            MBModelDispSet(model, TRUE);
            Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_124.modelId[hook->parent]), hook->name, mtx);
            PSMTXMultVec(mtx, &lbl_1_data_3F0, &pos);
            MBModelPosSetV(model, &pos);
            PSMTXMultVec(mtx, &lbl_1_data_3FC, &dir);
            PSVECSubtract(&dir, &pos, &dir);
            dir.y = 180.0 * (atan2(dir.x, dir.z) / 3.141592653589793);
            MBModelRotSet(model, 0.0f, dir.y, 0.0f);
        } else {
            MBModelHookSet(lbl_1_bss_124.modelId[hook->parent], hook->name, lbl_1_bss_124.modelId[hook->child]);
        }
    }
    if (!found) {
        MBModelDispSet(lbl_1_bss_124.modelId[8], FALSE);
    }
}

/* Cannon landing space: among open-gate spaces of type 1/2, the lowest score (capsule +1, player standing +1)
 * wins; ties are broken at random. Returns the space id. */
u32 fn_1_4A78(u32 mask)
{
    W06SORTU8 list[260];
    W06SORTU8 *p;
    int i;
    int j;
    int n;
    int type;
    int key;

    mask &= W06GateMaskGet();
    i = 1;
    n = 0;
    p = list;
    for (; i < MBMasuNumGet(); i++) {
        type = MBMasuTypeGet(i);
        if (type == 1 || type == 2) {
            if (mask & MBMasuFlagGet(i)) {
                key = 10;
                if (MBCapsuleImageTypeGet(i) != 0) {
                    key++;
                }
                for (j = 0; j < MBPlayerNum; j++) {
                    if (i == GwPlayer[j].masuId) {
                        key++;
                        break;
                    }
                }
                p->key = key;
                p->val = i;
                p++;
                n++;
            }
        }
    }
    fn_80156A14(list, n);
    key = list[0].key;
    i = 1;
    for (; i < n; i++) {
        if (key != list[i].key) {
            break;
        }
    }
    key = MBRandMod(i);
    return list[key].val;
}

/* Cannon particle hook, variant 1: ring of particles that fly out and fade. */
void fn_1_4BCC(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    HuVecF dir;
    int num = eff->num;
    int i;

    if (eff->count == 0) {
        eff->count = 1;
        i = 0;
        data = eff->data;
        for (; i < num;) {
            dir.x = MBCosDeg(i * (360.0f / num));
            dir.y = 0.0f;
            dir.z = MBSinDeg(i * (360.0f / num));
            data->pos.x = 100.0f * (3.5f * dir.x);
            data->pos.y = 75.0f;
            data->pos.z = 100.0f * (3.5f * dir.z);
            data->vel.x = 1.6666666f * (4.0f * dir.x);
            data->vel.y = 1.6666666f * (1.0f + 3.7252903e-9f * MBRandMod(0x10000000));
            data->vel.z = 1.6666666f * (6.0f * dir.z) - 8.333333f;
            data->scaleStep = 1.6666666f * (2.0f * (1.5f + -0.5f * dir.z));
            data->scale = 90.0f - 100.0f * (0.3f * dir.z);
            data->color.r = MBRandMod(50) + 200;
            data->color.g = MBRandMod(50) + 200;
            data->color.b = MBRandMod(50) + 200;
            data->color.a = MBRandMod(50) + 200;
            data->time = MBRandMod(10) + 40;
            i++;
            data++;
        }
    }
    i = 0;
    data = eff->data;
    for (; i < num;) {
        PSVECAdd(&data->pos, &data->vel, &data->pos);
        data->vel.x *= 0.97f;
        data->vel.z *= 0.97f;
        data->scale += data->scaleStep;
        if (data->color.a > 5) {
            data->color.a -= 5;
        }
        if (data->time < 5) {
            data->color.a *= 0.8f;
        }
        if (data->time != 0) {
            data->time--;
        }
        i++;
        data++;
    }
}

/* Cannon particle hook, variant 2: ring of particles that rise and fade. */
void fn_1_5004(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    HuVecF dir;
    int num = eff->num;
    int i;

    if (eff->count == 0) {
        eff->count = 1;
        i = 0;
        data = eff->data;
        for (; i < num;) {
            dir.x = MBCosDeg(i * (360.0f / num));
            dir.y = MBSinDeg(i * (360.0f / num));
            dir.z = 0.0f;
            data->pos.x = 100.0f * dir.x;
            data->pos.y = 100.0f * dir.y;
            data->pos.z = -50.0f;
            data->vel.x = 1.6666666f * (8.0f * dir.x);
            data->vel.y = 1.6666666f * (8.0f * dir.y);
            data->vel.z = 1.6666666f * (1.0f + 3.7252903e-9f * MBRandMod(0x10000000));
            data->scale = 75.0f + 0.0f;
            data->color.r = MBRandMod(50) + 200;
            data->color.g = MBRandMod(50) + 200;
            data->color.b = MBRandMod(50) + 200;
            data->color.a = MBRandMod(50) + 200;
            data->time = MBRandMod(15) + 35;
            i++;
            data++;
        }
    }
    i = 0;
    data = eff->data;
    for (; i < num;) {
        PSVECAdd(&data->pos, &data->vel, &data->pos);
        data->vel.x *= 0.93f;
        data->vel.y *= 0.93f;
        data->scale += 5.0f;
        if (data->color.a > 5) {
            data->color.a -= 5;
        }
        if (data->time < 5) {
            data->color.a *= 0.8f;
        }
        if (data->time != 0) {
            data->time--;
        }
        i++;
        data++;
    }
}

/* Cannon particle hook used by fn_1_418C: hemisphere burst of particles around the flight path. */
void fn_1_53A4(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    HuVecF dir;
    int num = eff->num;
    int i;
    float ang;
    float elev;

    if (eff->count == 0) {
        eff->count = 1;
        eff->colorIn[0] = 2;
        eff->colorIn[1] = 10;
        eff->colorIn[2] = 8;
        eff->colorIn[3] = 15;
        eff->tevColor[0].r = MBRandMod(20) + 110;
        eff->tevColor[0].g = MBRandMod(20) + 110;
        eff->tevColor[0].b = MBRandMod(20) + 110;
        i = 0;
        data = eff->data;
        for (; i < num;) {
            ang = i * (360.0f / num);
            elev = 89.0f * (3.7252903e-9f * MBRandMod(0x10000000));
            dir.x = MBCosDeg(ang) * MBCosDeg(elev);
            dir.y = MBSinDeg(elev);
            dir.z = MBSinDeg(ang) * MBCosDeg(elev);
            data->pos.x = 100.0f * (0.5f * dir.x);
            data->pos.y = 20.0f + 100.0f * (0.6f * dir.y);
            data->pos.z = 100.0f * (0.5f * dir.z);
            data->vel.x = 1.6666666f * (2.0f * dir.x);
            data->vel.y = 1.6666666f * (2.2f * dir.y);
            data->vel.z = 1.6666666f * (2.0f * dir.z);
            data->alphaF = 1.6666666f * (0.5f * (3.7252903e-9f * MBRandMod(0x10000000)));
            data->rot.z = MBRandMod(360);
            data->scale = 40.0f + 100.0f * (0.5f * (3.7252903e-9f * MBRandMod(0x10000000)));
            data->color.r = MBRandMod(30) + 220;
            data->color.g = MBRandMod(30) + 220;
            data->color.b = MBRandMod(30) + 220;
            data->color.a = MBRandMod(50) + 200;
            data->time = MBRandMod(10) + 30;
            i++;
            data++;
        }
    }
    i = 0;
    data = eff->data;
    for (; i < num;) {
        PSVECAdd(&data->pos, &data->vel, &data->pos);
        data->scale += 1.5f;
        if (data->color.a > 2) {
            data->color.a -= 2;
        }
        if (data->time < 10 && data->color.a > 12) {
            data->color.a -= 12;
        }
        if (data->time != 0) {
            data->time--;
        }
        i++;
        data++;
    }
}

/* Hatena event "Tobiishi" (flag 0x100): the players cross stepping stones, one left/right choice per stone. */
/* Team group of a player (MP6 board/player.h mbPlayerGrpGet). */
static inline int W06PlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline int W06CoinAddGrp(int grp, int coin, int sign)
{
    return MBCoinAddExec(0, grp, coin, sign, 1, 0, 1, 0, 1, 1);
}

static inline int W06StarAddGrp(int grp, int num, int sign)
{
    return MBCoinAddExec(1, grp, num, sign, 1, 0, 0, 0, 1, 1);
}

#pragma dont_inline off
/* Story mode: shows the Koopa space to the player, hiding the partner if it stands there. */
static inline void W06KoopaMasuShow(int playerNo)
{
    int grpOther;
    int masuId;
    int win;

    grpOther = MBPlayerGrpFindOther(playerNo);
    win = MBWinCreate(1, 0x180024, 0);
    MBWinWait(win);
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    if (masuId == GwPlayer[grpOther].masuId) {
        MBWipeDissolveFadeOut();
        MBPlayerDispSet(grpOther, FALSE);
        MBWipeDissolveFadeIn();
    }
    MBCameraPush();
    MBCameraMasuViewSet(masuId, NULL, NULL, MBCameraViewZoomGet(2), -1.0f, 120);
    MBCameraMotionWait();
    win = MBWinCreate(1, 0x180025, 0);
    MBWinWait(win);
    HuPrcSleep(30);
    MBWipeDissolveFadeOut();
    MBPlayerDispSet(grpOther, TRUE);
    MBCameraPop(1);
    MBWipeDissolveFadeIn();
}

int W06EvTobiishi(int playerNo, int masuId)
{
    HuVecF pos9c;
    s16 stepPick[3];     /* 0x88: side of each stone (0 left, 1 right), -1 while unknown */
    s16 stepFlag[3];     /* 0x82: 1 once a stone was missed */
    s16 route[4];        /* 0x7A: space reached after each stone, [3] is the path end */
    HuVecF pos90;
    MBVIEW view;
    W06GATEREC gates[6]; /* 0xA8: stone spaces and models from fn_1_6940 */
    int k;
    int stepNum;
    int btnMask;
    int masuNext;
    int masuStart;
    int winHelp;
    int stoneModel;
    int idleCnt;
    int sfx;
    s16 masuEnd;
    int other;
    int teamOther; /* second MBPlayerOtherGet: a separate variable from other in the target */
    int cur;
    int i; /* loop counter, also the coin display id of the COM-skip branch */
    int stepIdx;
    int win;
    int pick;
    int correct; /* also the lucky flag of the COM-skip branch */
    int gmes;
    int timer;
    int partner;

    OSReport(lbl_1_data_45A);
    other = MBPlayerOtherGet(playerNo);
    MBPlayerRotateStart(playerNo, -90, 15);
    if (other >= 0) {
        MBPlayerRotateStart(other, -90, 15);
    }
    MBAudFXPlay(0x347);
    win = MBWinCreate(1, 0x180003, MBGuideSpeakerNoGet());
    MBWinWait(win);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (other >= 0) {
        while (!MBPlayerRotateCheck(other)) {
            HuPrcVSleep();
        }
    }

    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        MBWipeFadeOut();
        MBPlayerRotYSet(playerNo, 0.0f);
        MBPlayerCommonMotionCreate(playerNo, 12);
        if (other >= 0) {
            MBPlayerRotYSet(other, 0.0f);
            MBPlayerCommonMotionCreate(other, 12);
        }
        MBCameraPlayerViewNextSnapSet(playerNo, 0);
        MBWipeFadeIn();

        correct = 0;
        if (other < 0) {
            if (MBRandMod(1000) <= 125) {
                correct = 1;
            }
        } else {
            if (MBRandMod(1000) <= 500) {
                correct = 1;
            }
        }
        if (correct) {
            i = W06StarAddGrp(W06PlayerGrpGet(playerNo), 1, 1);
            MBPlayerWinLoseVoicePlay(playerNo, 12, 0x1FB);
            MBPlayerMotionSet(playerNo, 12, 0);
            if (other >= 0) {
                MBPlayerWinLoseVoicePlay(other, 12, 0x1FB);
                MBPlayerMotionSet(other, 12, 0);
            }
        } else {
            i = W06CoinAddGrp(W06PlayerGrpGet(playerNo), (other < 0) ? -10 : -20, -1);
            MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
            MBPlayerMotionSet(playerNo, 10, 0);
            if (other >= 0) {
                MBPlayerWinLoseVoicePlay(other, 10, 0x207);
                MBPlayerMotionSet(other, 10, 0);
            }
        }
        while (!MBPlayerMotionEndCheck(playerNo)) {
            HuPrcVSleep();
        }
        if (other >= 0) {
            while (!MBPlayerMotionEndCheck(other)) {
                HuPrcVSleep();
            }
        }
        if (correct) {
            HuPrcSleep(30);
        }
        MBPlayerMotIdleSet(playerNo);
        if (other >= 0) {
            MBPlayerMotIdleSet(other);
        }
        while (!MBCoinDispKillCheck(i)) {
            HuPrcVSleep();
        }
        return 1;
    }

    teamOther = (s16)MBPlayerOtherGet(playerNo);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(teamOther);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 4, 0, 1);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 5, 0, 1);
    MBPlayerCmdWaitPush(playerNo, 1);
    MBPlayerCmdWaitPush(teamOther, 18);
    MBPlayerCmdMasuFlagJumpPush(teamOther, 4, 0, 1);
    MBPlayerCmdWaitPush(teamOther, 1);
    MBCameraViewSet(playerNo, 2);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(teamOther);
    MBPlayerCmdProcWait(playerNo);
    masuStart = (s16)MBPlayerCmdMasuGet(playerNo);

    for (i = 0; i < 3; i++) {
        stepPick[i] = -1;
        stepFlag[i] = -1;
    }
    stepNum = 1;
    if (teamOther >= 0) {
        stepNum = 2;
    }
    masuEnd = (s16)masuStart;
    while (MBMasuLinkNumGet(masuEnd) != 0) {
        masuEnd = MBMasuLinkGet(masuEnd, 0);
    }
    MBStarMasuNextSet(masuEnd);
    fn_1_6940(gates);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x180004, MBGuideSpeakerNoGet());
    MBWinWait(win);

    for (k = 0; k < stepNum; k++) {
        cur = playerNo;
        if (k > 0) {
            cur = teamOther;
        }
        MBPlayerCommonMotionCreate(cur, 20);
        HuPrcVSleep();
        gmes = GMesCreate(1, 10, -1, -1);
        HuSprGrpDrawNoSet(*(s16 *)((u8 *)GMesGet(gmes) + 0x3A), 0x20);
        timer = 600;
        winHelp = -1;
        if (MBPadStkTypeGet(cur) == 2) {
            winHelp = MBWinCreateHelp(0x180009);
        } else {
            winHelp = MBWinCreateHelp(0x180008);
        }
        correct = 1;

        for (stepIdx = 0; stepIdx < 3; stepIdx++) {
            if (!(stepFlag[stepIdx] >= 0)) {
                btnMask = 4;
                idleCnt = 0;
                while (timer >= 0) {
                    if (timer >= 0) {
                        timer--;
                        if (timer >= 0) {
                            GMesDispSet(gmes, 1, (timer + 59) / 60);
                        } else {
                            GMesDispSet(gmes, 2, -1);
                            gmes = -1;
                            break;
                        }
                    }
                    if (GwPlayer[cur].comF) {
                        idleCnt++;
                        if (idleCnt > 60 && MBRandMod(1000) < 100) {
                            if (!(stepPick[stepIdx] >= 0)) {
                                btnMask = (MBRandMod(1000) < 500) ? 8 : 4;
                            } else {
                                btnMask = (stepPick[stepIdx] == 0) ? 8 : 4;
                            }
                            break;
                        }
                    } else {
                        btnMask = MBPadBtnDown(cur) & 0x0C;
                        if (btnMask != 0) {
                            break;
                        }
                    }
                    HuPrcVSleep();
                }
                pick = 0;
                if (btnMask & 4) {
                    pick = 1;
                }
            } else {
                pick = stepPick[stepIdx];
            }

            if (pick == 0) {
                MBPlayerCmdMasuFlagJumpPush(cur, 5, 0, 9);
            } else {
                MBPlayerCmdMasuFlagJumpPush(cur, 5, 0, 5);
            }
            MBPlayerCmdWaitPush(cur, 1);
            MBPlayerCmdProcWait(cur);
            masuNext = (s16)MBPlayerCmdMasuGet(cur);
            for (i = 0; i < 6; i++) {
                if (masuNext == gates[i].masuId) {
                    stoneModel = gates[i].modelId;
                    break;
                }
            }
            route[stepIdx] = (s16)masuNext;
            if (stepPick[stepIdx] < 0) {
                stepPick[stepIdx] = pick;
                if (!(timer > 0 && MBRandMod(1000) >= 500)) {
                    stepPick[stepIdx] = 1 - pick;
                }
            }
            if (pick != stepPick[stepIdx]) {
                stepFlag[stepIdx] = 1;
                correct = 0;
                break;
            }
            MBCameraQuakeSet(60, 100.0f);
            sfx = MBAudFXPlay(0x4CA);
            MBPlayerCmdMotSetPush(cur, 60, 20, 1.0f);
            HuPrcSleep(60);
            MBAudFXStop(sfx);
            HuPrcSleep(30);
            MBPlayerCmdWaitPush(cur, 1);
        }

        if (gmes >= 0) {
            GMesDispSet(gmes, 2, -1);
            gmes = -1;
        }
        if (winHelp >= 0) {
            MBWinKill(winHelp);
        }

        if (correct) {
            MBPlayerCmdMasuFlagJumpPush(cur, 5, 0, 1);
            MBPlayerCmdProcWait(cur);
            route[stepIdx] = masuEnd;
            GwPlayer[cur].masuId = masuEnd;
            MBCameraPlayerViewNextSet(cur, 2);
            if (teamOther < 0) {
                MBPlayerCmdAngleSetPush(cur, 0.0f);
                MBPlayerCmdProcWait(cur);
            } else {
                MBPlayerPosGet(cur, &pos9c);
                MBPlayerCmdMoveToPush(cur, 4, 0, pos9c.x - 75.0f, pos9c.y, pos9c.z);
                MBPlayerCmdAngleSetPush(cur, 0.0f);
                partner = MBPlayerGrpFind(cur);
                if (partner == teamOther) {
                    MBPlayerCmdMasuFlagJumpPush(partner, 5, 0, 1);
                }
                for (i = 0; i < 3; i++) {
                    MBPlayerCmdMasuJumpPush(partner, 5, 0, route[i]);
                }
                MBPlayerCmdMoveToPush(partner, 5, 0, pos9c.x + 75.0f, pos9c.y, pos9c.z);
                MBPlayerCmdAngleSetPush(partner, 0.0f);
                MBPlayerCmdProcWait(partner);
                GwPlayer[partner].masuId = masuEnd;
            }
            MBAudFXPlay(0x347);
            win = MBWinCreate(1, 0x180005, MBGuideSpeakerNoGet());
            MBWinInsertMesSet(win, MBPlayerNameMesGet(cur), 0);
            MBWinPlayerDisable(win, cur);
            MBWinWait(win);
            if (!(teamOther >= 0)) {
                MBStarGetEvent(cur, 0);
            } else {
                MBStarGetPosEvent(cur, 0);
            }
            MBMusBoardPlay();
            break;
        } else {
            MBPlayerCommonMotionCreate(cur, 15);
            HuPrcVSleep();
            MBPlayerCommonMotionCreate(cur, 11);
            HuPrcVSleep();
            MBCameraQuakeSet(120, 100.0f);
            sfx = MBAudFXPlay(0x4CA);
            MBPlayerCmdMotSetPush(cur, 120, 20, 1.0f);
            for (i = 0; i < 60U; i++) { // MATCH HACK
                HuPrcVSleep();
            }
            MBMasuPosGet(masuNext, &pos90);
            W06VecCopy(&pos90, &pos9c);
            for (i = 0; i < 60U; i++) { // MATCH HACK
                pos9c.y -= 10.0f;
                MBModelPosSetV(stoneModel, &pos9c);
                MBMasuPosSetV(masuNext, &pos9c);
                HuPrcVSleep();
            }
            MBAudFXStop(sfx);
            MBPlayerCmdCallPush(cur, fn_1_6C8C, masuStart, NULL);
            MBPlayerCmdProcWait(cur);
            MBMasuPosSetV(masuNext, &pos90);
            MBCoinAddProcExec(0, cur, -10, -1, 1, 0, 1, 1);
            if (k == 0 && stepNum > 1) {
                GwPlayer[playerNo].masuId = masuStart;
                MBCameraPlayerViewNextSet(playerNo, 2);
                MBPlayerPosGet(playerNo, &pos9c);
                pos9c.z -= 125.0f;
                MBPlayerCmdMoveToVPush(playerNo, 4, 0, &pos9c);
                MBPlayerCmdAngleSetPush(playerNo, 0.0f);
                MBPlayerCmdWaitPush(playerNo, 1);
                MBPlayerCmdMasuFlagJumpPush(teamOther, 5, 0, 1);
                MBPlayerCmdWaitPush(teamOther, 1);
                MBAudFXPlay(0x349);
                win = MBWinCreate(1, 0x180006, MBGuideSpeakerNoGet());
                MBWinInsertMesSet(win, MBPlayerNameMesGet(teamOther), 0);
                MBWinPlayerDisable(win, teamOther);
                MBWinWait(win);
                MBPlayerCmdProcWait(teamOther);
                MBCameraSkipSet(1);
                MBCameraViewSet(teamOther, 2);
            }
        }
    }

    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(teamOther);
    MBWipeSpecialFadeInCreate(1, 1);
    GwPlayer[playerNo].masuId = masuId;
    MBPlayerRotYSet(playerNo, 0.0f);
    MBPlayerMotionBackupSet(playerNo, 1, 0x40000001);
    MBPlayerCommonMotionKill(playerNo, 13);
    MBPlayerCommonMotionKill(playerNo, 20);
    MBPlayerCommonMotionKill(playerNo, 15);
    MBPlayerCommonMotionKill(playerNo, 11);
    if (teamOther >= 0) {
        GwPlayer[teamOther].masuId = masuId;
        MBPlayerRotYSet(teamOther, 0.0f);
        MBPlayerMotionBackupSet(teamOther, 1, 0x40000001);
        MBPlayerCommonMotionKill(teamOther, 13);
        MBPlayerCommonMotionKill(teamOther, 20);
        MBPlayerCommonMotionKill(teamOther, 15);
        MBPlayerCommonMotionKill(teamOther, 11);
    }
    MBPlayerPosResetAll();
    MBMasuTypeSet(masuEnd, 0);
    MBStarObjReset(masuEnd);
    MBCameraViewGet(0, &view);
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBCameraRotSet((f32)view.rotX, 0.0f, 0.0f);
    MBWipeSpecialFadeOutCreate(1, 60);

    if (correct == 0) {
        MBAudFXPlay(0x348);
        win = MBWinCreate(1, 0x180007, MBGuideSpeakerNoGet());
        MBWinPlayerDisable(win, playerNo);
        MBWinWait(win);
    } else if (GWPartyGet() == FALSE) {
        W06KoopaMasuShow(playerNo);
    }
    HuPrcSleep(30);
    return 1;
}
#pragma dont_inline on

void fn_1_6940(W06GATEREC *list)
{
    int n;
    HuVecF pos;
    int unused;
    MASU *masu;
    MASU *next;
    int i;

    if (!(W06GateMaskGet() & 8)) {
        fn_1_6BF4();
        return;
    }
    for (i = 1; i < MBMasuNumGet(); i++) {
        masu = MBMasuGet(i);
        if (masu->type == 3 && (masu->mAttr & 0x100)) {
            break;
        }
    }
    if (i >= MBMasuNumGet()) {
        fn_1_6BF4();
        return;
    }
    unused = i;
    lbl_1_data_458[0] = i;
    masu = MBMasuGet(i);
    for (i = 0; i < masu->linkNum; i++) {
        next = MBMasuGet(masu->linkTbl[i]);
        if (next->mAttr & 0x1000) {
            break;
        }
    }
    next = MBMasuGet(next->linkTbl[0]);
    n = 0;
    for (i = 0; i < 3; i++) {
        MBMasuPosGet(next->linkTbl[0], &pos);
        MBModelPosSetV(lbl_1_bss_124.modelId[lbl_1_data_44C[i][0]], &pos);
        MBModelDispSet(lbl_1_bss_124.modelId[lbl_1_data_44C[i][0]], TRUE);
        MBMasuPosGet(next->linkTbl[1], &pos);
        MBModelPosSetV(lbl_1_bss_124.modelId[lbl_1_data_44C[i][1]], &pos);
        MBModelDispSet(lbl_1_bss_124.modelId[lbl_1_data_44C[i][1]], TRUE);
        if (list) {
            list[n].masuId = next->linkTbl[0];
            list[n++].modelId = lbl_1_bss_124.modelId[lbl_1_data_44C[i][0]];
            list[n].masuId = next->linkTbl[1];
            list[n++].modelId = lbl_1_bss_124.modelId[lbl_1_data_44C[i][1]];
        }
        next = MBMasuGet(next->linkTbl[0]);
    }
}

void fn_1_6BF4(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        MBModelDispSet(lbl_1_bss_124.modelId[lbl_1_data_44C[i][0]], FALSE);
        MBModelDispSet(lbl_1_bss_124.modelId[lbl_1_data_44C[i][1]], FALSE);
    }
}

void fn_1_6C8C(int playerNo, int masuId)
{
    HuVecF src;
    HuVecF dst;
    HuVecF pos;
    float t;
    int max;
    int i;

    MBPlayerMotionSet(playerNo, 15, 0x40000001);
    MBMasuPosGet(masuId, &dst);
    MBPlayerPosGet(playerNo, &src);
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerCmdLoopPush(playerNo);
    max = 60;
    for (i = 1; i <= max; i++) {
        t = (float)i / (float)max;
        PSVECSubtract(&dst, &src, &pos);
        PSVECScale(&pos, &pos, t);
        PSVECAdd(&src, &pos, &pos);
        pos.y += 100.0f * (5.0f * MBSinDeg(180.0f * t));
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    max = 18;
    for (i = 1; i <= max; i++) {
        t = (float)i / (float)max;
        pos.y = dst.y + 100.0f * MBSinDeg(180.0f * t);
        MBPlayerPosSetV(playerNo, &pos);
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
}

/* Hatena event "KoopaFire" (flag 0x200): the Koopa fire chases the players, the chase state is in lbl_1_bss_104. */
#pragma dont_inline off
int W06EvKoopaFire(int playerNo, int masuId)
{
    s16 playerList[9];
    s8 grpArr[6];
    HuVecF itemPos;
    HuVecF masuPos;
    MBVIEW view;
    f32 angle;
    int other;
    int eff;
    s32 sfx;
    int n;
    int i;
    int win;

    OSReport(lbl_1_data_484);
    n = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        if (MBMasuFlagGet(GwPlayer[i].masuId) & 0x200) {
            playerList[n] = i;
            MBPlayerCmdProcCreate(i);
            n++;
        }
    }
    playerList[n] = -1;
    memset(&lbl_1_bss_104, 0, 0x20);
    Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_124.modelId[3]), lbl_1_data_DC, &itemPos);

    MBPlayerPosGet(playerNo, &masuPos);
    other = MBPlayerOtherGet(playerNo);
    MBMasuPosGet(masuId, &masuPos);
    angle = (f32)(180.0 * (atan2(itemPos.x - masuPos.x, itemPos.z - masuPos.z) / 3.141592653589793));
    MBPlayerRotateStart(playerNo, (s16)angle, 15);
    if (other >= 0) {
        MBPlayerRotateStart(other, (s16)angle, 15);
    }
    itemPos.y = masuPos.y + 400.0f;
    PSVECAdd(&itemPos, &masuPos, &itemPos);
    PSVECScale(&itemPos, &itemPos, 0.5f);
    MBCameraFocusPlayerSet(-1);
    MBCameraPosViewSet(&itemPos, (HuVecF *)lbl_1_data_478, NULL, 3500.0f, -1.0f, 60);
    MBAudFXPlay(0x355);
    win = MBWinCreate(1, 0x180013, 7);
    MBWinWait(win);
    fn_1_D2CC(4, 0);
    eff = (s16)MBEffectColorCreate(HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80078), 0x10000000, 2)), 500, fn_1_7B18, 5, 1);
    MBEffectLink(eff, HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x80078), 0x10000000, 2)), 1);

    MBPlayerPosGet(playerNo, &itemPos);
    itemPos.y += 200.0f;
    Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_124.modelId[3]), lbl_1_data_DC, &itemPos);
    Hu3DModelPosSetV(eff, &itemPos);
    lbl_1_bss_104.target = itemPos;

    for (i = 0; i < 4; i++) {
        grpArr[i] = GWTeamFGet() ? 2 : 1;
    }
    grpArr[4] = grpArr[5] = 0;
    for (i = 0; i < n; i++) {
        MBPlayerCmdCallPush(playerList[i], fn_1_75B0, i, grpArr);
    }
    for (i = 0; i < n; i++) {
        MBPlayerCmdWaitPush(playerList[i], 12);
        MBPlayerCmdProcStart(playerList[i]);
    }
    HuPrcSleep(30);
    MBAudFXPlay(0x4CB);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[10], 1.0f);
    MBMotionTimeSet(lbl_1_bss_124.modelId[10], 0.0f);

    i = 0;
    sfx = -1;
    while (MBMotionTimeGet(lbl_1_bss_124.modelId[10]) < 60.0f) {
        i++;
        if (i == 30) {
            sfx = MBAudFXPlay(0x4CC);
        }
        if (lbl_1_bss_104.ready < 1.0f) {
            lbl_1_bss_104.ready += 0.02f;
        } else {
            lbl_1_bss_104.ready = 1.0f;
        }
        if (sfx >= 0) {
            if (HuAudFXStatusGet(sfx) == 0) {
                sfx = -1;
            } else {
                PSVECAdd(&lbl_1_bss_104.target, &lbl_1_bss_104.vel, &itemPos);
                MBAudFXPosPanning(sfx, &itemPos);
            }
        }
        HuPrcVSleep();
    }
    lbl_1_bss_104.ready = 1.0f;
    while (MBMotionTimeGet(lbl_1_bss_124.modelId[10]) < 360.0f) {
        HuPrcVSleep();
    }
    lbl_1_bss_104.doneF = 1;
    lbl_1_bss_104.ready = 0.0f;

    for (i = 0; i < n; i++) {
        MBPlayerCmdProcWait(playerList[i]);
    }
    MBWipeSpecialFadeInCreate(1, 1);
    fn_1_D2CC(4, 1);
    MBEffectKill(eff);
    for (i = 0; i < n; i++) {
        MBPlayerCmdEnd(playerList[i]);
    }
    for (i = 0; i < n; i++) {
        MBPlayerCmdProcWait(playerList[i]);
    }
    for (i = 0; i < n; i++) {
        MBPlayerRotYSet(playerList[i], 0.0f);
    }
    MBMotionSpeedSet(lbl_1_bss_124.modelId[10], 0.0f);
    MBMotionTimeSet(lbl_1_bss_124.modelId[10], 0.0f);
    MBCameraViewGet(0, &view);
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBCameraRotSet((f32)view.rotX, 0.0f, 0.0f);
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcSleep(30);
    return 1;
}
#pragma dont_inline on

void fn_1_75B0(int playerNo, u32 arg1, s8 *arg2)
{
    int i;
    int grp;
    int snap;
    int grp2;
    float t;
    float angA;
    float angB;
    HuVecF pos;
    HuVecF diff;

    for (i = 0; i < 8; i++) {
        if (i == arg1) {
            MBPlayerCommonMotionCreate(playerNo, 15);
        }
        HuPrcVSleep();
        if (i == arg1) {
            MBPlayerCommonMotionCreate(playerNo, 11);
        }
        HuPrcVSleep();
        if (i == arg1) {
            MBPlayerCommonMotionCreate(playerNo, 18);
        }
        HuPrcVSleep();
    }
    while (lbl_1_bss_104.ready < 0.5f) {
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, 18, 0x40000001);
    while (1) {
        MBPlayerPosGet(playerNo, &pos);
        PSVECSubtract(&pos, &lbl_1_bss_104.target, &pos);
        angA = 180.0 * (atan2(pos.x, pos.z) / 3.141592653589793);
        angB = MBPlayerRotYGet(playerNo);
        angA = angB + 0.1f * MBAngleWrap2(angA, angB);
        MBPlayerRotYSet(playerNo, angA);
        PSVECAdd(&lbl_1_bss_104.target, &lbl_1_bss_104.vel, &diff);
        MBPlayerPosGet(playerNo, &pos);
        PSVECSubtract(&pos, &diff, &diff);
        diff.y = 0.0f;
        if (PSVECMag(&diff) < 175.0f) {
            break;
        }
        if (lbl_1_bss_104.ready > 0.98f) {
            angA = 180.0 * (atan2(lbl_1_bss_104.vel.x, lbl_1_bss_104.vel.z) / 3.141592653589793);
            angB = 180.0 * (atan2(pos.x - lbl_1_bss_104.target.x, pos.z - lbl_1_bss_104.target.z) / 3.141592653589793);
            if (MBAngleWrap2(angA, angB) >= 0.0f) {
                break;
            }
        }
        if (lbl_1_bss_104.doneF) {
            break;
        }
        HuPrcVSleep();
    }
    snap = MBPlayerPosFixSnapGet(playerNo);
    MBPlayerPosFixSnapSet(playerNo, 0);
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerMotionSet(playerNo, 15, 0x40000001);
    MBPlayerPosGet(playerNo, &pos);
    for (i = 1; i <= 60; i++) {
        t = (float)i / 60.0f;
        angA = 100.0f * (4.0f * MBSinDeg(180.0f * t));
        MBPlayerPosSet(playerNo, pos.x, pos.y + angA, pos.z);
        HuPrcVSleep();
    }
    MBPlayerCommonMotionKill(playerNo, 18);
    for (i = 1; i <= 30; i++) {
        t = (float)i / 30.0f;
        angA = 100.0f * MBSinDeg(180.0f * t);
        MBPlayerPosSet(playerNo, pos.x, pos.y + angA, pos.z);
        HuPrcVSleep();
    }
    MBPlayerPosFixSnapSet(playerNo, snap);
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    HuPrcSleep(9);
    MBPlayerCommonMotionKill(playerNo, 15);
    grp2 = GwPlayer[playerNo].grp;
    grp = grp2;
    arg2[grp]--;
    if (arg2[grp] == 0) {
        i = arg2[4]++;
        while (i > arg2[5]) {
            HuPrcVSleep();
        }
        MBCoinAddExec(0, grp, -10, -1, 1, 0, 1, 0, 1, 1);
        HuPrcSleep(30);
        arg2[5]++;
        HuPrcSleep(30);
        arg2[grp] = -1;
    } else {
        while (arg2[grp] >= 0) {
            HuPrcVSleep();
        }
    }
    HuPrcSleep(30);
}

/* Koopa fire spark hook (MBEFFECT per-frame hook): sparks spawn while the chase is ready and drift towards the target. */
void fn_1_7B18(HU3D_MODEL *model, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *data;
    HuVecF tmp;
    f32 pitch;
    f32 speed;
    f32 yaw;
    int num;
    int spawnLeft;
    int i;

    num = eff->num;
    if (eff->count == 0) {
        eff->count = 1;
        i = 0;
        data = eff->data;
        while (i < num) {
            data->time = 0;
            data->scale = 0.0f;
            data->color.a = 0;
            i++;
            data++;
        }
    }

    if (lbl_1_bss_104.ready > 0.1f) {
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_124.modelId[10]), lbl_1_data_4A1, &eff->vel);
        lbl_1_bss_104.vel = eff->vel;
        spawnLeft = 7;
        i = 0;
        data = eff->data;
        while (i < num && spawnLeft != 0) {
            if (data->time == 0) {
                data->activeF = 0;
                if (spawnLeft > 5) {
                    data->activeF = 1;
                }
                yaw = (f32)MBRandMod(360);
                pitch = (f32)(MBRandMod(120) - 60);
                speed = 0.7f + 0.3f * (3.7252903e-9f * (f32)MBRandMod(0x10000000));
                speed *= 0.3f + 0.7f * lbl_1_bss_104.ready;

                tmp.x = MBCosDeg(pitch) * MBCosDeg(yaw);
                tmp.y = MBSinDeg(pitch);
                tmp.z = MBCosDeg(pitch) * MBSinDeg(yaw);
                PSVECScale(&tmp, &tmp, speed);

                data->pos = eff->vel;
                data->pos.y -= 20.0f + 100.0f * (3.7252903e-9f * (f32)MBRandMod(0x10000000));
                data->guideAccel = data->pos;
                data->guideAccel.y = 0.0f;

                data->vel.x = 1.6666666f * (8.5f * tmp.x);
                data->vel.y = 1.6666666f * (7.5f * tmp.y);
                data->vel.z = 1.6666666f * (8.5f * tmp.z);
                PSVECAdd(&data->pos, &data->vel, &data->pos);
                PSVECAdd(&data->pos, &data->vel, &data->pos);
                PSVECAdd(&data->pos, &data->vel, &data->pos);
                PSVECAdd(&data->pos, &data->vel, &data->pos);

                data->rndNo = (s16)MBRandMod(8);
                data->scale = 100.0f * (1.5f * (0.5f + 0.5f * (3.7252903e-9f * (f32)MBRandMod(0x10000000))));
                data->scale *= 0.3f + 0.7f * lbl_1_bss_104.ready;

                data->color.r = (u8)(MBRandMod(50) + 200);
                data->color.g = (u8)(MBRandMod(50) + 200);
                data->color.b = (u8)(MBRandMod(50) + 170);
                data->color.a = (u8)(MBRandMod(50) + 150);
                data->rot.z = (f32)MBRandMod(360);
                data->time = (s16)(MBRandMod(10) + 55);
                data->time = (s16)((f32)data->time * (0.3f + 0.7f * lbl_1_bss_104.ready));

                data->color2 = data->color;
                data->color2.b = (u8)(data->color2.b + MBRandMod(20));
                data->color2.a = (u8)(MBRandMod(20) + 40);
                if (data->activeF) {
                    data->scale *= 0.5f;
                    data->color.a += 5;
                    data->color2.a += 5;
                }
                spawnLeft--;
            }
            i++;
            data++;
        }
    }

    i = 0;
    data = eff->data;
    while (i < num) {
        if (data->time != 0) {
            PSVECAdd(&data->pos, &data->vel, &data->pos);
            data->vel.y += 0.22222222f;
            PSVECSubtract(&data->guideAccel, &data->pos, &tmp);
            tmp.y = 0.0f;
            if (data->guideAccel.y < 0.2f) {
                data->guideAccel.y += 0.003f;
            }
            PSVECScale(&tmp, &tmp, data->guideAccel.y);
            PSVECAdd(&data->pos, &tmp, &data->pos);
            if (data->activeF) {
                data->scale += 1.2f;
            } else {
                data->scale += 1.4f;
            }
            if (data->color.a > 2) {
                data->color.a -= 2;
            }
            if (data->time < 25 && data->vel.y > 1.6666666f) {
                if (data->color.r >= 20) {
                    data->color.r -= 20;
                }
                if (data->color.g >= 20) {
                    data->color.g -= 20;
                }
                if (data->color.b >= 20) {
                    data->color.b -= 20;
                }
                if (data->color2.a >= 6) {
                    data->color2.a -= 6;
                }
            }
            if (data->time < 14) {
                if (data->color.a >= 10) {
                    data->color.a -= 10;
                } else {
                    data->color.a = 0;
                }
                if (data->color2.a >= 2) {
                    data->color2.a -= 2;
                } else {
                    data->color2.a = 0;
                }
            }
            if (data->time != 0) {
                data->time--;
                if (data->time == 0) {
                    data->scale = 0.0f;
                    data->color.a = 0;
                }
            }
        }
        i++;
        data++;
    }
}

#pragma dont_inline off
int W06EvStarReset(int playerNo, s16 masuId)
{
    HuVecF pos;
    HuVecF starPos;
    int model;
    int other;
    int snd;
    int win;
    u32 i;

    OSReport(lbl_1_data_4CC);
    other = (s16)MBPlayerOtherGet(playerNo);
    MBPlayerRotateStart(playerNo, 0, 15);
    if (other >= 0) {
        MBPlayerRotateStart(other, 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (other >= 0) {
        while (!MBPlayerRotateCheck(other)) {
            HuPrcVSleep();
        }
    }

    model = MBModelDvdFileCreate(0xF6001A, (const int *)lbl_1_data_4A8, TRUE);
    HuDataDirClose(0xF6001A);
    MBModelDispSet(model, FALSE);
    MBWipeDissolveFadeOut();
    MBCameraMasuViewSet(lbl_1_bss_F30, NULL, (HuVecF *)lbl_1_data_4B4, 3000.0f, -1.0f, 0);
    MBWipeDissolveFadeIn();
    MBStarObjPosGet(lbl_1_bss_F2C, &starPos);
    PSVECSubtract(&starPos, (HuVecF *)lbl_1_data_4C0, &pos);
    pos.y += 800.0f;
    MBMotionSet(model, 1, 0x40000001);
    MBModelDispSet(model, TRUE);
    MBMotionTimeSet(model, 0.0f);

    snd = 0;
    for (;;) {
        pos.y -= 3.3333333f;
        MBModelPosSetV(model, &pos);
        MBStarObjPosGet(lbl_1_bss_F2C, &starPos);
        if (MBMotionTimeGet(model) > 10.0f) {
            if (!snd) {
                MBAudFXPlay(0x341);
            }
            snd = 1;
        } else {
            snd = 0;
        }
        if (100.0f + starPos.y > pos.y) {
            break;
        }
        HuPrcVSleep();
    }
    MBStarIdDispSetAll(0);
    for (i = 0; i < 0x5A; i++) {
        pos.y += 13.333333f;
        MBModelPosSetV(model, &pos);
        PSVECAdd(&pos, (HuVecF *)lbl_1_data_4C0, &starPos);
        MBStarObjPosSetV(lbl_1_bss_F2C, &starPos);
        if (MBMotionTimeGet(model) > 10.0f) {
            if (!snd) {
                MBAudFXPlay(0x341);
            }
            snd = 1;
        } else {
            snd = 0;
        }
        HuPrcVSleep();
    }
    MBWipeDissolveFadeOut();
    MBStarObjReset(lbl_1_bss_F30);
    MBMasuTypeSet(lbl_1_bss_F30, 1);
    MBWipeDissolveFadeIn();
    HuPrcSleep(12);
    MBWipeDissolveFadeOut();

    fn_1_F08();
    fn_1_101C();
    MBStarIdDispSetAll(0);
    MBCameraMasuViewSet(lbl_1_bss_F30, NULL, (HuVecF *)lbl_1_data_4B4, 2500.0f, -1.0f, 0);
    MBStarObjPosGet(lbl_1_bss_F2C, &starPos);
    PSVECSubtract(&starPos, (HuVecF *)lbl_1_data_4C0, &pos);
    pos.y += 800.0f;
    MBModelPosSetV(model, &pos);
    PSVECAdd(&pos, (HuVecF *)lbl_1_data_4C0, &starPos);
    MBStarObjPosSetV(lbl_1_bss_F2C, &starPos);
    MBWipeDissolveFadeIn();
    MBMotionTimeSet(model, 0.0f);

    snd = 0;
    for (i = 0; i <= 0x3C; i++) {
        pos.y -= 13.333333f;
        MBModelPosSetV(model, &pos);
        PSVECAdd(&pos, (HuVecF *)lbl_1_data_4C0, &starPos);
        MBStarObjPosSetV(lbl_1_bss_F2C, &starPos);
        if (MBMotionTimeGet(model) > 10.0f) {
            if (!snd) {
                MBAudFXPlay(0x341);
            }
            snd = 1;
        } else {
            snd = 0;
        }
        HuPrcVSleep();
    }
    MBStarIdDispSetAll(1);
    for (i = 0; i <= 0x3C; i++) {
        pos.y += 13.333333f;
        MBModelPosSetV(model, &pos);
        if (MBMotionTimeGet(model) > 10.0f) {
            if (!snd) {
                MBAudFXPlay(0x341);
            }
            snd = 1;
        } else {
            snd = 0;
        }
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    MBAudFXPlay(0x349);
    win = MBWinCreate(1, 0x180018, MBGuideSpeakerNoGet());
    MBCameraMasuViewSet(lbl_1_bss_F30, NULL, NULL, 5500.0f, -1.0f, 60);
    MBWinWait(win);
    MBCameraMotionWait();
    HuPrcSleep(30);
    MBModelKill(model);
    return 1;
}

int W06EvMiniKoopa(int playerNo, int masuId)
{
    int timer;
    f32 angle;
    f32 f29;
    W06MINIKOOPA *koopa0;
    int helpWin;
    int gmes;
    int count;
    HUPROCESS *proc;
    int flip = 0;
    int stepCnt = 0;
    int unused = 0; // MATCH HACK
    int tie = 0;
    int draw = 1;
    int mode = 0;
    HuVecF vecC4;
    HuVecF vecB8;
    HuVecF vecAC;
    HuVecF midPos;
    HuVecF offCam = { 0.0f, 150.0f, 0.0f };
    HuVecF rotCam = { -25.0f, 0.0f, 0.0f };
    MBVIEW view;
    int i;
    int k; /* loop counter, also the message, rival roll and coin object temp */
    f32 t;
    int other;
    int rLv;
    f32 f30;
    W06MINIKOOPA *koopa;
    int win;
    int winLv;
    W06MINIKOOPA *mover;
    W06PROCWORK *work;
    f32 f28;
    int cur;
    int syncA; // MATCH HACK
    int syncB;
    W06MINIKOOPA *winner;
    int lost;

    OSReport((char *)lbl_1_data_514);

    MBMasuPosGet(masuId, &vecB8);
    if (vecB8.x >= 0.0f) {
        flip = 1;
    }
    proc = HuPrcChildCreate(fn_1_A50C, 0x200D, 0x2000, 0, MBMainProc);
    work = (W06PROCWORK *)MBMalloc(0x3C);
    proc->property = work;
    work->flipF = flip;
    HuPrcDestructorSet2(proc, W06ProcDestructor);
    while (!work->readyF) {
        HuPrcVSleep();
    }

    other = MBPlayerOtherGet(playerNo);
    angle = flip ? -90.0f : 90.0f;
    MBPlayerRotateStart(playerNo, (s16)angle, 15);
    if (other >= 0) {
        MBPlayerRotateStart(other, (s16)angle, 15);
    }
    MBAudFXPlay(0x35D);
    win = MBWinCreate(1, 0x18000A, 0x15);
    MBWinWait(win);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (other >= 0) {
        while (!MBPlayerRotateCheck(other)) {
            HuPrcVSleep();
        }
    }
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdCallPush(playerNo, fn_1_9F6C, flip, (void *)lbl_1_bss_124.modelId[18]);
    MBPlayerCmdProcWait(playerNo);
    MBWipeFadeOut();

    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        mode = 1;
        work->doneF = 1;
    } else {
        fn_1_ABA8(0, &vecB8);
        fn_1_ABA8(1, &vecAC);
        PSVECAdd(&vecB8, &vecAC, &vecC4);
        PSVECScale(&vecC4, &midPos, 0.5f);
        MBCameraPosViewSet(&midPos, &rotCam, &offCam, 1500.0f, -1.0f, 0);
        count = (other >= 0) ? 2 : 1;
        koopa0 = (W06MINIKOOPA *)work->koopa0;

        for (i = 0; i < count; i++) {
            cur = playerNo;
            if (i != 0) {
                cur = other;
            }
            fn_1_ABA8(flip, &vecB8);
            MBPlayerPosSetV(cur, &vecB8);
            MBPlayerRotSet(cur, 0.0f, !flip ? 90.0f : 270.0f, 0.0f);

            koopa = (W06MINIKOOPA *)MBMalloc(0x16);
            koopa->vibPlayer = (s16)cur;
            koopa->modelId = MBPlayerModelGet(cur);
            koopa->motIdle = (s16)MBPlayerMotionCreate(cur, 0xAA007F);
            koopa->motStep = (s16)MBPlayerMotionCreate(cur, 0xAA0080);
            koopa->motIntro = (s16)MBPlayerMotionCreate(cur, 0xAA0081);
            koopa->motExtra = (s16)MBPlayerMotionCreate(cur, 0xB0001B);
            MBPlayerMotionSet(cur, koopa->motIdle, 0x40000001);
            fn_1_A1C8(koopa);
            MBWipeFadeIn();
            MBAudFXPlay(0x348);
            win = MBWinCreate(1, 0x18000B, 0);
            MBWinInsertMesSet(win, MBPlayerNameMesGet(cur), 0);
            MBWinPlayerDisable(win, cur);
            MBWinWait(win);
            MBAudFXPlay(0x4CF);
            helpWin = MBWinCreateHelp(0x180012);
            gmes = GMesCreate(1, 10, -1, -1);
            HuSprGrpDrawNoSet(*(s16 *)((u8 *)GMesGet(gmes) + 0x3A), 0x20);
            timer = 600;
            rLv = (GwPlayer[cur].comDif * 3 + MBRandMod(12)) >> 2;
            if (rLv > 7) {
                rLv = 7;
            }
            stepCnt = 0;
            work->fastF = 1;

            while (timer >= 0) {
                if (timer >= 0) {
                    timer--;
                    if (timer >= 0) {
                        GMesDispSet(gmes, 1, (timer + 59) / 60);
                    } else {
                        GMesDispSet(gmes, 2, -1);
                        break;
                    }
                }

                if (GwPlayer[cur].comF) {
                    koopa->walkF = 0;
                    if (koopa->stepTime < 0 && koopa->state < 3) {
                        if (MBRandMod(10) < (u32)(rLv + 2)) {
                            stepCnt = 1;
                        }
                    }
                    if (--stepCnt <= 0) {
                        koopa->walkF = 1;
                        k = 7 - rLv; // MATCH HACK
                        stepCnt = (MBRandMod(10 - rLv) + 4) - rLv / 4;
                    }
                } else {
                    koopa->walkF = 0;
                    if (HuPadBtnDown[GwPlayer[cur].padNo] & 0x0100) {
                        koopa->walkF = 1;
                    }
                }
                fn_1_A1C8(koopa);

                syncA = 0;
                syncB = 0;
                if (koopa0->shiftF) {
                    if (koopa->stepTime > 1) {
                        koopa0->time = 0;
                    }
                } else if (koopa->shiftF) {
                    if (koopa0->stepTime > 1) {
                        koopa->time = 0;
                    }
                }

                f29 = 1.0f - (f32)timer / 600.0f;
                if (i != 0) {
                    f29 *= 0.5f;
                }
                tie = koopa->count - koopa0->count;
                f30 = (f32)tie / 80.0f;
                f28 = 0.9f * f29;
                f28 = ((f32)koopa->count - 80.0f * f28) / (80.0f * (1.0f - f28));
                f30 = f30 + f29 * (f28 - f30);
                if (FloatAbs(f30) >= 0.99f) {
                    timer = 0;
                    draw = 0;
                    tie = -1;
                    if (f30 >= 0.0f) {
                        tie = 1;
                    }
                }

                vecB8.y = vecB8.z = 0.0f;
                vecB8.x = 100.0f * (0.75f * f30);
                if (flip) {
                    vecB8.x *= -1.0f;
                }
                fn_1_ABA8(flip, &vecAC);
                PSVECAdd(&vecAC, &vecB8, &vecAC);
                MBPlayerPosGet(cur, &vecC4);
                vecC4.x = vecC4.x + 0.2f * (vecAC.x - vecC4.x);
                MBPlayerPosSetV(cur, &vecC4);
                fn_1_ABA8(flip ^ 1, &vecAC);
                PSVECAdd(&vecAC, &vecB8, &vecAC);
                MBModelPosGet(work->modelId, &vecC4);
                vecC4.x = vecC4.x + 0.2f * (vecAC.x - vecC4.x);
                MBModelPosSetV(work->modelId, &vecC4);
                HuPrcVSleep();
            }

            work->fastF = 0;
            if (helpWin >= 0) {
                MBWinKill(helpWin);
            }
            MBAudFXPlay(0x4D0);

            if (draw == 0) {
                lost = 0;
                if (tie >= 0) {
                    winner = koopa;
                    mover = koopa0;
                    MBAudFXPlay(0x35E);
                } else {
                    lost = 1;
                    mover = koopa;
                    winner = koopa0;
                }
                winner->walkF = mover->walkF = 0;
                MBMotionSet(mover->modelId, mover->motExtra, 0x40000001);
                MBModelPosGet(mover->modelId, &vecB8);
                if (mover->vibPlayer >= 0) {
                    omVibrate(mover->vibPlayer, 20, 4, 4);
                }
                vecAC.x = 200.0f;
                vecAC.y = -500.0f;
                vecAC.z = 0.0f;
                if ((lost && !flip) || (!lost && flip)) {
                    vecAC.x *= -1.0f;
                }
                for (k = 1; k < 60U; k++) {
                    t = (f32)k / 60.0f;
                    PSVECScale(&vecAC, &vecC4, t);
                    PSVECAdd(&vecC4, &vecB8, &vecC4);
                    vecC4.y += 100.0f * (2.0f * MBSinDeg(180.0f * t));
                    MBModelPosSetV(mover->modelId, &vecC4);
                    fn_1_A1C8(winner);
                    HuPrcVSleep();
                }
                if (mover->vibPlayer >= 0) {
                    omVibrate(mover->vibPlayer, 20, 4, 4);
                }
            } else {
                for (k = 0; k < 60U; k++) {
                    koopa->walkF = koopa0->walkF = 0;
                    fn_1_A1C8(koopa);
                    fn_1_A1C8(koopa0);
                    HuPrcVSleep();
                }
            }

            MBWipeDissolveFadeOut();
            HuPrcVSleep();
            fn_1_ABA8(flip, &vecB8);
            MBPlayerPosSetV(cur, &vecB8);
            MBPlayerRotSet(cur, 0.0f, 0.0f, 0.0f);
            MBPlayerMotionBackupSet(cur, 1, 0x40000001);
            work->endF = 1;
            HuPrcVSleep();
            MBWipeDissolveFadeIn();

            if (draw != 0) {
                MBPlayerWinLoseVoicePlay(cur, 10, 0x207);
                MBPlayerMotionSet(cur, 10, 0);
                MBMotionSet(work->modelId, work->mot[9], 0);
                MBAudFXPlay(0x35E);
                win = MBWinCreate(1, 0x18000E, 0x15);
                MBWinPlayerDisable(win, cur);
                MBWinWait(win);
            } else if (tie >= 0) {
                MBPlayerCommonMotionCreate(cur, 12);
                MBCoinAddProcExec(0, cur, 20, 1, 1, 0, 1, 0);
                MBPlayerWinLoseVoicePlay(cur, 12, 0x201);
                MBPlayerMotionSet(cur, 12, 0);
                MBMotionSet(work->modelId, work->mot[8], 0);
                MBAudFXPlay(0x35E);
                k = (i == 0) ? 0x18000C : 0x180010;
                win = MBWinCreate(1, k, 0x15);
                MBWinPlayerDisable(win, cur);
                MBWinWait(win);
            } else {
                MBPlayerCommonMotionCreate(cur, 13);
                MBCoinAddProcExec(0, cur, -10, -1, 1, 0, 1, 0);
                MBPlayerWinLoseVoicePlay(cur, 13, 0x207);
                MBPlayerMotionSet(cur, 13, 0);
                MBMotionSet(work->modelId, work->mot[7], 0);
                MBAudFXPlay(0x35F);
                k = (i == 0) ? 0x18000D : 0x180011;
                win = MBWinCreate(1, k, 0x15);
                MBWinPlayerDisable(win, cur);
                MBWinWait(win);
            }
            MBPlayerMotionEndWait(cur);
            HuPrcSleep(30);

            if ((draw != 0 || tie < 0) && other >= 0 && i < 1) {
                MBAudFXPlay(0x348);
                win = MBWinCreate(1, 0x18000F, 0);
                MBWinInsertMesSet(win, MBPlayerNameMesGet(other), 0);
                MBWinPlayerDisable(win, cur);
                MBWinWait(win);
                MBWipeFadeOut();
                MBPlayerDispSet(playerNo, FALSE);
                work->loopF = 1;
            } else {
                MBWipeSpecialFadeInCreate(1, 1);
                i = count;
            }

            work->doneF = 1;
            MBPlayerCommonMotionKill(cur, koopa->motIdle);
            MBPlayerCommonMotionKill(cur, koopa->motStep);
            MBPlayerCommonMotionKill(cur, koopa->motIntro);
            MBPlayerCommonMotionKill(cur, koopa->motExtra);
            MBPlayerCommonMotionKill(cur, 12);
            MBPlayerCommonMotionKill(cur, 13);
            HuMemDirectFree(koopa);
        }
    }

    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerDispSet(playerNo, TRUE);
    GwPlayer[playerNo].masuId = masuId;
    MBPlayerRotYSet(playerNo, 0.0f);
    MBPlayerMotionSet(playerNo, 1, 0x40000001);
    if (other >= 0) {
        GwPlayer[other].masuId = masuId;
        MBPlayerRotYSet(other, 0.0f);
        MBPlayerMotionSet(other, 1, 0x40000001);
    }
    MBPlayerPosResetAll();
    while (!work->doneF) {
        HuPrcVSleep();
    }
    HuMemDirectFree(work);
    MBCameraViewGet(0, &view);
    MBCameraPlayerViewNextSnapSet(playerNo, 0);
    MBCameraRotSet((f32)view.rotX, 0.0f, 0.0f);

    if (mode == 0) {
        MBWipeSpecialFadeOutCreate(1, 60);
    } else {
        winLv = -1;
        MBWipeFadeIn();
        k = GwPlayer[playerNo].comDif * 3 + MBRandMod(12);
        if (k >= 6) {
            winLv = 0;
        }
        if (k >= 13) {
            winLv = 1;
        }
        if (other >= 0 && winLv <= 0) {
            if ((k = GwPlayer[other].comDif * 3 + MBRandMod(12)) >= 8) {
                if (winLv == 0) {
                    winLv = 2;
                } else {
                    winLv = 1;
                }
            } else if (k >= 2) {
                winLv = 0;
            }
        } else if (winLv > 0) {
            winLv = 2;
        }
        if (winLv > 0) {
            k = W06CoinAddGrp(W06PlayerGrpGet(playerNo), winLv * 10, 1);
            MBPlayerWinLoseVoicePlay(playerNo, 9, 0x201);
            MBPlayerMotionSet(playerNo, 9, 0);
            if (other >= 0) {
                MBPlayerWinLoseVoicePlay(other, 9, 0x201);
                MBPlayerMotionSet(other, 9, 0);
            }
        } else {
            if (winLv < 0) {
                k = W06CoinAddGrp(W06PlayerGrpGet(playerNo), -10, -1);
            } else {
                k = W06CoinAddGrp(W06PlayerGrpGet(playerNo), 0, 1);
            }
            MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
            MBPlayerMotionSet(playerNo, 10, 0);
            if (other >= 0) {
                MBPlayerWinLoseVoicePlay(other, 10, 0x207);
                MBPlayerMotionSet(other, 10, 0);
            }
        }
        while (!MBPlayerMotionEndCheck(playerNo)) {
            HuPrcVSleep();
        }
        if (other >= 0) {
            while (!MBPlayerMotionEndCheck(other)) {
                HuPrcVSleep();
            }
        }
        MBPlayerMotIdleSet(playerNo);
        if (other >= 0) {
            MBPlayerMotIdleSet(other);
        }
        while (!MBCoinDispKillCheck(k)) {
            HuPrcVSleep();
        }
    }
    return 1;
}

void fn_1_9F6C(int playerNo, int flipF, int modelId)
{
    HuVecF mid;
    HuVecF posA;
    HuVecF posB;
    float rot;

    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 1.0f);
    MBAudFXPlay(0x4D2);
    fn_1_ABA8(flipF, &mid);
    posA.y = posA.z = posB.y = posB.z = 0.0f;
    posA.x = -800.0f;
    posB.x = -250.0f;
    if (flipF) {
        posA.x *= -1.0f;
        posB.x *= -1.0f;
    }
    PSVECAdd(&mid, &posA, &posA);
    PSVECAdd(&mid, &posB, &posB);
    MBMasuPosGet(GwPlayer[playerNo].masuId, &mid);
    posA.y = posB.y = mid.y;
    MBPlayerCmdMoveToVPush(playerNo, 4, 0, &posA);
    MBPlayerCmdWaitPush(playerNo, 1);
    while (MBMotionTimeGet(modelId) < 60.0f) {
        HuPrcVSleep();
    }
    MBMotionSpeedSet(modelId, 0.0f);
    MBPlayerCmdMoveToVPush(playerNo, 4, 0, &posB);
    MBMotionSpeedSet(modelId, 1.0f);
    MBAudFXPlay(0x4D2);
    fn_1_ABA8(flipF, &mid);
    MBPlayerCmdMoveToVPush(playerNo, 5, 0, &mid);
    MBPlayerCmdWaitPush(playerNo, 1);
    fn_1_ABA8(flipF, &posA);
    MBPlayerPosSetV(playerNo, &posA);
    if (!flipF) {
        rot = 90.0f;
    } else {
        rot = 270.0f;
    }
    MBPlayerRotSet(playerNo, 0.0f, rot, 0.0f);
}

void fn_1_A1C8(W06MINIKOOPA *koopa)
{
    int stepF;

    if (!koopa->initF) {
        koopa->armedF = TRUE;
        koopa->stepTime = -1;
        koopa->state = 4;
        koopa->initF = TRUE;
        koopa->time = -1;
        koopa->shiftF = FALSE;
        Hu3DMotionAttrSet(MBMotionIDGet(koopa->modelId, koopa->motIdle), 1);
    }
    if (koopa->time >= 0) {
        koopa->shiftF = FALSE;
        if (koopa->time == 0) {
            MBMotionSet(koopa->modelId, koopa->motIntro, 0);
            MBMotionSpeedSet(koopa->modelId, 0.5f);
            koopa->time = 1;
            if (!koopa->fastF && koopa->vibPlayer >= 0) {
                omVibrate(koopa->vibPlayer, 20, 4, 4);
            }
        } else {

            if (++koopa->time >= 30) {
                koopa->time = -1;
                koopa->state = 1;
            } else if (koopa->fastF) {
                if (koopa->time % 4 == 0) {
                    koopa->count--;
                }
            } else {
                if (koopa->time % 6 == 0) {
                    koopa->count--;
                }
            }
        }
    } else if (koopa->stepTime >= 0) {
        koopa->shiftF = FALSE;
        if (koopa->walkF) {
            koopa->stepTime++;
            koopa->count++;
        }
        if (MBMotionEndCheck(koopa->modelId)) {
            koopa->stepTime = -1;
            koopa->state = 6;
        }
    } else {
        stepF = 0;
        if (koopa->walkF) {
            koopa->count++;
            koopa->stepTime = 1;
            koopa->shiftF = FALSE;
            stepF = 1;
            MBMotionShiftSet(koopa->modelId, koopa->motStep, 0.0f, 0.0f, 0);
            MBMotionTimeSet(koopa->modelId, 0.0f);
            MBMotionSpeedSet(koopa->modelId, 1.0f);
            MBAudFXPlay(0x4D3);
        }
        if (stepF == 0 && koopa->state != 0) {
            koopa->state--;
            if (koopa->state == 0) {
                MBMotionShiftSet(koopa->modelId, koopa->motIdle, 30.0f, 8.0f, 0x40000001);
                koopa->shiftF = TRUE;
            }
        }
    }
}

#pragma dont_inline off
void fn_1_A50C(void)
{
    HuVecF pos;
    int masuId;
    int val;
    int i;
    W06PROCWORK *work = HuPrcCurrentGet()->property;
    W06MINIKOOPA *koopa = (W06MINIKOOPA *)work->koopa0;
    int unused = 0;
    int stopF = 0;
    u8 tbl[16] = {5, 3, 7, 5, 3, 6, 5, 6, 5, 6, 4, 5, 4, 2, 8, 6};

    work->modelId = MBModelCreate(0x140000, NULL, TRUE);
    HuPrcVSleep();
    for (i = 1; i < 10; i++) {
        work->mot[i] = MBMotionCreate(work->modelId, lbl_1_data_4EC[i]);
        HuPrcVSleep();
    }
    MBMotionSet(work->modelId, 1, 0x40000001);
    HuDataDirClose(0x140000);

    koopa->modelId = work->modelId;
    koopa->motIdle = work->mot[3];
    koopa->motStep = work->mot[4];
    koopa->motIntro = work->mot[5];
    koopa->motExtra = work->mot[6];
    work->readyF = 1;
    koopa->vibPlayer = -1;
    koopa->fastF = 1;
    work->loopF = 1;

    while (work->loopF) {
        work->loopF = 0;
        work->endF = 0;
        work->doneF = 0;
        masuId = fn_1_ABA8(!work->flipF, &pos);
        MBModelPosSetV(work->modelId, &pos);
        MBModelRotSet(work->modelId, 0.0f, work->flipF ? 90.0f : 270.0f, 0.0f);
        work->cnt = 0;
        work->idx = MBRandMod(16);
        MBMotionSet(work->modelId, 3, 0x40000001);
        koopa->initF = 0;
        fn_1_A1C8(koopa);

        while (!work->fastF && !stopF) {
            if (work->doneF) {
                stopF = 1;
            }
            HuPrcVSleep();
        }
        if (stopF) {
            break;
        }

        while (work->fastF) {
            koopa->walkF = 0;
            val = tbl[work->idx];
            if (work->slowF) {
                val = (int)((f32)val / 2.0f);
            }
            if (work->cnt < val && koopa->time < 0) {
                if (koopa->stepTime < 0) {
                    koopa->walkF = 1;
                    work->cnt++;
                    work->timerA = 4;
                    if (work->slowF) {
                        work->timerA += MBRandMod(4);
                    }
                }
                work->timerB = MBRandMod(20) + 30;
                if (work->slowF) {
                    work->timerB += MBRandMod(20);
                }
            } else if (koopa->stepTime < 0) {
                work->timerA = 0;
                if (koopa->time >= 0) {
                    work->timerB = 1;
                    if (work->slowF) {
                        work->timerB += MBRandMod(4);
                    }
                } else if (--work->timerB <= 0) {
                    work->cnt = 1;
                    work->idx = (work->idx + 1) & 0xF;
                    koopa->walkF = 1;
                    work->timerA = 4;
                    if (work->slowF) {
                        work->timerA += MBRandMod(4);
                    }
                }
            }
            if (koopa->stepTime >= 0) {
                if (--work->timerA <= 0) {
                    work->timerA = 16;
                    if (work->slowF) {
                        work->timerA += MBRandMod(4);
                    }
                    koopa->walkF = 1;
                }
            }
            fn_1_A1C8(koopa);
            HuPrcVSleep();
        }

        while (!work->endF) {
            HuPrcVSleep();
        }
        fn_1_ABA8(!work->flipF, &pos);
        MBModelPosSetV(work->modelId, &pos);
        MBModelRotSet(work->modelId, 0.0f, 0.0f, 0.0f);
        MBMotionSet(work->modelId, work->mot[1], 0x40000001);
        while (!work->doneF) {
            HuPrcVSleep();
        }
        work->slowF = 1;
        HuPrcVSleep();
    }
    MBModelKill(work->modelId);
    HuPrcEnd();
}
#pragma dont_inline on

void W06ProcDestructor(void)
{
    W06PROCWORK *work = HuPrcCurrentGet()->property;

    work->doneF = TRUE;
    HuPrcCurrentGet()->property = NULL;
}

s16 fn_1_ABA8(int arg0, HuVecF *arg1)
{
    int list[2];
    HuVecF posA;
    HuVecF posB;
    HuVecF mid;
    int found;
    int i;
    int swap;
    float off;

    swap = 0;
    i = 1;
    found = 0;
    for (; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & 0x2000) {
            list[found++] = i;
            if (found >= 2) {
                break;
            }
        }
    }
    MBMasuPosGet(list[0], &posA);
    MBMasuPosGet(list[1], &posB);
    if (posA.x > posB.x) {
        swap = 1;
    }
    if (arg0) {
        swap = !swap;
    }
    if (swap) {
        i = list[0];
        list[0] = list[1];
        list[1] = i;
    }
    PSVECAdd(&posA, &posB, &mid);
    PSVECScale(&mid, arg1, 0.5f);
    if (arg0) {
        off = 65.0f;
    } else {
        off = -65.0f;
    }
    arg1->x += off;
    return list[0];
}

static inline void W06CoinAdd(int playerNo, int coin)
{
    MBCoinAddProcExec(0, playerNo, coin, 1, 1, 0, 1, 0);
}

#pragma dont_inline off
int W06EvTruck(int playerNo, int masuId)
{
    HuVecF cornerPos[8];
    s16 coinIds[22];
    HuVecF pos;
    HuVecF vec;
    s16 corner[8];
    int winHelp = -1;
    int coins[2] = { 0, 0 };
    int first;
    int i;
    int win;
    int frames;
    int count;
    f32 speed;
    u32 se;
    int other;

    OSReport(lbl_1_data_544);
    first = (s16)MBPlayerOtherGet(playerNo);
    MBPlayerRotateStart(playerNo, -90, 15);
    if (first >= 0) {
        MBPlayerRotateStart(first, -90, 15);
    }
    MBAudFXPlay(0x347);
    win = MBWinCreate(1, 0x180001, MBGuideSpeakerNoGet());
    MBWinWait(win);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    if (first >= 0) {
        while (!MBPlayerRotateCheck(first)) {
            HuPrcVSleep();
        }
    }
    other = (s16)MBPlayerOtherGet(playerNo);

    if (GWMgComDispGet() || !MBPlayerPlayerCheck(playerNo)) {
        count = 20;
        if (!GWTeamFGet()) {
            count -= 5;
        }
        fn_1_BE78(count, coinIds);
        MBStatusDispSetAll(0);
        MBPlayerCmdProcCreate(playerNo);
        MBPlayerCmdProcCreate(other);
        MBCameraViewSet(playerNo, 2);
        fn_1_B924(playerNo, masuId);

        speed = 1.0f;
        frames = speed * MBMotionMaxTimeGet(lbl_1_bss_124.modelId[11]);
        MBWipeDissolveFadeOut();
        MBCameraFocusReset(lbl_1_bss_124.modelId[11]);
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_124.modelId[12]), lbl_1_data_55D, &pos);
        pos.y += 300.0f;
        MBCameraPosTargetSetV(&pos);
        MBWipeDissolveFadeIn();
        MBMotionSpeedSet(lbl_1_bss_124.modelId[11], 1.0f / speed);
        MBMotionSpeedSet(lbl_1_bss_124.modelId[12], 1.0f / speed);
        MBMotionSpeedSet(lbl_1_bss_124.modelId[13], 1.0f / speed);
        MBModelAttrReset(lbl_1_bss_124.modelId[11], 0x40000002);
        MBModelAttrReset(lbl_1_bss_124.modelId[12], 0x40000002);
        MBModelAttrReset(lbl_1_bss_124.modelId[13], 0x40000002);
        MBMotionSpeedSet(lbl_1_bss_124.modelId[14], 1.0f);
        MBAudFXPlay(0x4CD);
        se = MBAudFXPlay(0x4CE);
        MBPlayerCmdCallPush(playerNo, fn_1_BB4C, 0, NULL);
        MBPlayerCmdCallPush(other, fn_1_BB4C, 1, NULL);
        winHelp = MBWinCreateHelp(0x180002);

        i = other;
        if (i < 0) {
            i = playerNo;
        }
        if (MBPadStkTypeGet(playerNo) > 0 || MBPadStkTypeGet(i) > 0) {
            MBWinPadStkInsertMesSet(win, 3, 0);
        } else {
            MBWinPadStkInsertMesSet(win, 0, 0);
        }

        for (;;) {
            Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_124.modelId[12]), lbl_1_data_55D, &pos);
            pos.y += 300.0f;
            MBCameraPosTargetSetV(&pos);
            for (i = 0; i < count; i++) {
                if (coinIds[i] > 0) {
                    MBCoinMdlRotGet(coinIds[i], &vec);
                    vec.y += 5.0f;
                    if (vec.y >= 360.0f) {
                        vec.y -= 360.0f;
                    }
                    MBCoinMdlRotSetV(coinIds[i], &vec);
                    MBCoinMdlPosGet(coinIds[i], &pos);
                    MBPlayerPosGet(playerNo, &vec);
                    vec.y += 100.0f;
                    PSVECSubtract(&vec, &pos, &vec);
                    if (PSVECMag(&vec) < 100.0f) {
                        MBCoinMdlKill(coinIds[i]);
                        coinIds[i] = 0;
                        coins[0]++;
                    } else if (other >= 0) {
                        MBPlayerPosGet(other, &vec);
                        vec.y += 150.0f;
                        PSVECSubtract(&vec, &pos, &vec);
                        if (PSVECMag(&vec) < 100.0f) {
                            MBCoinMdlKill(coinIds[i]);
                            coinIds[i] = 0;
                            coins[1]++;
                        }
                    }
                }
            }
            frames--;
            if (MBMotionEndCheck(lbl_1_bss_124.modelId[11]) && MBMotionEndCheck(lbl_1_bss_124.modelId[12]) &&
                MBMotionEndCheck(lbl_1_bss_124.modelId[13]) && frames <= 0) {
                break;
            }
            HuPrcVSleep();
        }

        MBAudFXStop(se);
        MBWinKill(winHelp);
        MBMotionSpeedSet(lbl_1_bss_124.modelId[14], -1.0f);
        MBCameraFocusModelSet(-1);
        for (i = 0; i < count; i++) {
            if (coinIds[i] > 0) {
                MBCoinMdlPosGet(coinIds[i], &pos);
                MBCoinEffCreate(&pos);
                MBCoinMdlNumDec(coinIds[i]);
                coinIds[i] = 0;
            }
        }
        MBStatusDispSetAll(1);

        i = MBMasuFlagFindPath(-1, 0x4000);
        masuId = MBMasuGet(i)->linkTbl[0];
        GwPlayer[playerNo].masuTarget = masuId;
        if (other >= 0) {
            GwPlayer[other].masuTarget = masuId;
        }
        corner[1] = corner[2] = -1;
        corner[0] = playerNo;
        corner[1] = other;
        MBPlayerPosFixCorner(masuId, corner, cornerPos);
        MBPlayerCmdMasuJumpPush(playerNo, 5, 0, i);
        MBPlayerCmdWaitPush(other, 30);
        MBPlayerCmdMasuJumpPush(other, 5, 0, i);
        MBPlayerCmdMoveToVPush(playerNo, 4, 0, &cornerPos[0]);
        MBPlayerCmdMoveToVPush(other, 4, 0, &cornerPos[1]);
        MBPlayerCmdAngleSetPush(playerNo, 0.0f);
        MBPlayerCmdAngleSetPush(other, 0.0f);
        MBPlayerCmdEnd(playerNo);
        MBPlayerCmdEnd(other);
        MBPlayerCmdProcWait(playerNo);
        MBPlayerCmdProcWait(other);
        GwPlayer[playerNo].masuId = masuId;
        MBCameraPlayerViewNextSet(playerNo, 0);
    } else {
        MBWipeFadeOut();
        i = MBMasuFlagFindPath(-1, 0x4000);
        masuId = MBMasuGet(i)->linkTbl[0];
        GwPlayer[playerNo].masuId = masuId;
        GwPlayer[playerNo].masuTarget = masuId;
        MBPlayerRotYSet(playerNo, 0.0f);
        coins[0] = MBRandMod(6) + 6;
        if (other >= 0) {
            coins[1] = MBRandMod(5) + 3;
            GwPlayer[other].masuId = masuId;
            GwPlayer[other].masuTarget = masuId;
            MBPlayerRotYSet(other, 0.0f);
        }
        MBPlayerPosResetAll();
        MBCameraPlayerViewNextSnapSet(playerNo, 0);
        MBWipeFadeIn();
    }

    W06CoinAdd(playerNo, coins[0]);
    MBPlayerWinLoseVoicePlay(playerNo, coins[0] != 0 ? 9 : 10, coins[0] != 0 ? 0x201 : 0x207);
    MBPlayerMotionShiftSet(playerNo, coins[0] != 0 ? 9 : 10, 0.0f, 4.0f, 0);
    if (other >= 0) {
        GwPlayer[other].masuId = masuId;
        W06CoinAdd(other, coins[1]);
        MBPlayerWinLoseVoicePlay(other, coins[1] != 0 ? 9 : 10, coins[1] != 0 ? 0x201 : 0x207);
        MBPlayerMotionShiftSet(other, coins[1] != 0 ? 9 : 10, 0.0f, 4.0f, 0);
    }
    while (!MBCoinDispKillAllCheck()) {
        HuPrcVSleep();
    }
    return 1;
}
#pragma dont_inline on

void fn_1_B730(void)
{
    MBMotionTimeSet(lbl_1_bss_124.modelId[14], 0.0f);
    MBMotionSpeedSet(lbl_1_bss_124.modelId[14], 0.0f);
    MBModelAttrReset(lbl_1_bss_124.modelId[14], 0x40000001);
    if (W06GateMaskGet() & 2) {
        MBModelDispSet(lbl_1_bss_124.modelId[11], TRUE);
        MBModelDispSet(lbl_1_bss_124.modelId[12], TRUE);
        MBModelDispSet(lbl_1_bss_124.modelId[13], TRUE);
        MBMotionTimeSet(lbl_1_bss_124.modelId[11], 0.0f);
        MBMotionTimeSet(lbl_1_bss_124.modelId[12], 0.0f);
        MBMotionTimeSet(lbl_1_bss_124.modelId[13], 0.0f);
        MBModelAttrReset(lbl_1_bss_124.modelId[11], 0x40000001);
        MBModelAttrReset(lbl_1_bss_124.modelId[12], 0x40000001);
        MBModelAttrReset(lbl_1_bss_124.modelId[13], 0x40000001);
        MBModelAttrSet(lbl_1_bss_124.modelId[11], 0x40000002);
        MBModelAttrSet(lbl_1_bss_124.modelId[12], 0x40000002);
        MBModelAttrSet(lbl_1_bss_124.modelId[13], 0x40000002);
    }
}

void W06HideModels(void)
{
    MBModelDispSet(lbl_1_bss_124.modelId[11], FALSE);
    MBModelDispSet(lbl_1_bss_124.modelId[12], FALSE);
    MBModelDispSet(lbl_1_bss_124.modelId[13], FALSE);
}

/* Truck player command script: both team members wait, jump, then walk to the truck bone and face it. */
void fn_1_B924(int playerNo, int masuId)
{
    Mtx mtx;
    HuVecF posA;
    HuVecF posB;
    int other;
    float ang;

    other = (s16)MBPlayerOtherGet(playerNo);
    MBPlayerCmdWaitPush(other, 30);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 4, 0, 1);
    MBPlayerCmdMasuFlagJumpPush(other, 4, 0, 1);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 6, 0, 8);
    MBPlayerCmdMasuFlagJumpPush(other, 6, 0, 8);
    MBPlayerCmdMasuFlagJumpPush(playerNo, 5, 0, 8);
    MBPlayerCmdMasuFlagJumpPush(other, 5, 0, 8);
    MBPlayerCmdMoveToObjPush(playerNo, 5, 0, lbl_1_bss_124.modelId[12], lbl_1_data_570[0]);
    MBPlayerCmdMoveToObjPush(other, 5, 0, lbl_1_bss_124.modelId[13], lbl_1_data_570[1]);
    Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_124.modelId[12]), lbl_1_data_570[0], mtx);
    posA.x = posA.y = posA.z = 0.0f;
    PSMTXMultVec(mtx, &posA, &posA);
    posB.x = posB.y = 0.0f;
    posB.z = 100.0f;
    PSMTXMultVec(mtx, &posB, &posB);
    PSVECSubtract(&posB, &posA, &posB);
    ang = 90.0 + 180.0 * (atan2(posB.x, posB.z) / 3.141592653589793);
    MBPlayerCmdAngleSetPush(playerNo, ang);
    MBPlayerCmdAngleSetPush(other, ang);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
}

/* Truck throw script: the player rides the truck bone (arg1 picks the bone), a button press (or a COM roll)
 * makes them jump up in a sine arc until the motion ends. */
void fn_1_BB4C(int playerNo, u32 boneNo)
{
    Mtx mtx;
    HuVecF posA;
    HuVecF posB;
    u32 time;
    int phase;
    int flyF;
    int btnF;
    int modelId;
    int endF;
    int modelNo;
    float f;

    time = 0;
    endF = 0;
    flyF = 0;
    btnF = 0;
    CharModelVoiceFlagSet(GwPlayer[playerNo].charNo, FALSE);
    phase = 0;
    btnF = 0;
    while (endF == 0 || flyF != 0) {
        time++;
        if (boneNo < 1) {
            modelNo = 12;
        } else {
            modelNo = 13;
        }
        modelId = lbl_1_bss_124.modelId[modelNo];
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), lbl_1_data_578[boneNo], mtx);
        posA.x = posA.y = posA.z = 0.0f;
        PSMTXMultVec(mtx, &posA, &posA);
        posB.x = posB.y = 0.0f;
        posB.z = 100.0f;
        PSMTXMultVec(mtx, &posB, &posB);
        PSVECSubtract(&posB, &posA, &posB);
        MBPlayerPosSetV(playerNo, &posA);
        MBPlayerRotYSet(playerNo, 90.0 + 180.0 * (atan2(posB.x, posB.z) / 3.141592653589793));
        if (phase == 0 || (u32)phase > 0x25) {
            if (GwPlayer[playerNo].comF) {
                if (time > 0x4B && flyF == 0 && MBRandMod(1000) < 200) {
                    btnF = 1;
                }
            } else if (MBPadBtnADownOther(playerNo)) {
                btnF = 1;
            }
        } else {
            btnF = 0;
        }
        if (flyF != 0) {
            phase++;
            f = phase / 42.0f;
            MBPlayerPosSet(playerNo, posA.x, posA.y + 500.0f * MBSinDeg(180.0f * f), posA.z);
            if ((u32)phase == 0x25) {
                MBPlayerMotionSet(playerNo, 6, 0);
            } else if ((u32)phase == 0x2A) {
                MBPlayerMotIdleSet(playerNo);
                phase = 0;
                flyF = 0;
            }
        } else if (btnF != 0) {
            flyF = 1;
            phase = 0;
            MBPlayerMotionSet(playerNo, 5, 0);
        }
        if (MBMotionEndCheck(modelId)) {
            endF = 1;
        }
        HuPrcVSleep();
    }
    CharModelVoiceFlagSet(GwPlayer[playerNo].charNo, TRUE);
}

/* Truck coin drops: count coin models, each posed on the truck bone motion at a rising time. */
void fn_1_BE78(int count, s16 *coinIds)
{
    float maxTime;
    float rate;
    HU3D_MODEL *model;
    HuVecF pos;
    int coin;
    int i;

    maxTime = MBMotionMaxTimeGet(lbl_1_bss_124.modelId[11]);
    for (i = 0; i < count; i++) {
        rate = (float)i / (float)count;
        rate = 0.1f + 0.8 * rate + 0.02f * (3.7252903e-9f * (u32)MBRandMod(0x10000000));
        model = &Hu3DData[MBModelIDGet(lbl_1_bss_124.modelId[11])];
        Hu3DMotionExec(MBModelIDGet(lbl_1_bss_124.modelId[11]), model->motId, rate * maxTime, FALSE);
        Hu3DModelObjPosGet(MBModelIDGet(lbl_1_bss_124.modelId[11]), lbl_1_data_580, &pos);
        coin = MBCoinObjCreate2();
        coinIds[i] = coin;
        pos.y += 550.0f;
        MBCoinMdlPosSetV(coin, &pos);
    }
}

void fn_1_C04C(void)
{
    int bits;
    int i;
    int party;
    int masu;
    W06GATE *gate;

    memset(lbl_1_bss_B4, 0, sizeof(lbl_1_bss_B4));
    memset(lbl_1_bss_22C, 0, sizeof(lbl_1_bss_22C));
    for (i = 1; i < MBMasuNumGet(); i++) {
        MBMasuPosGet(i, &lbl_1_bss_22C[i]);
    }
    bits = lbl_1_bss_F34->gateOpen;
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        gate->openF = bits & 1;
        gate->flag = lbl_1_data_208[i];
        gate->modelId = lbl_1_bss_124.modelId[lbl_1_data_588[i]];
        bits >>= 1;
        i++;
        gate++;
    }
    party = GwSystem.partyF;
    if (!party) {
        i = 0;
        gate = lbl_1_bss_B4;
        for (; i < 4;) {
            masu = MBMasuFlagMatchFindPath(-1, gate->flag | 0x100000, 0x10000F);
            if (masu > 0) {
                lbl_1_bss_124.unk34[i] = MBModelCreate(0xF60019, NULL, TRUE);
                MBModelMasuHookSet(lbl_1_bss_124.unk34[i], masu);
                MBModelRotSet(lbl_1_bss_124.unk34[i], 0.0f, lbl_1_data_58C[i], 0.0f);
            }
            i++;
            gate++;
        }
    }
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (!gate->openF) {
            fn_1_C7F0(lbl_1_data_208[i], 1, NULL);
        }
        i++;
        gate++;
    }
    fn_1_C2E4();
    fn_1_C4E4(lbl_1_bss_B4[lbl_1_bss_F34->unk01].flag);
}

void fn_1_C2E4(void)
{
    W06GATE *gate;
    HSF_OBJECT *obj;
    HSF_CONSTDATA *cd;
    int i;

    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        MBBranchFlagReset(gate->flag);
        i++;
        gate++;
    }
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (!gate->openF) {
            MBBranchFlagSet(gate->flag);
        }
        i++;
        gate++;
    }
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        obj = Hu3DModelObjPtrGet(MBModelIDGet(gate->modelId), lbl_1_data_5CC[i][0]);
        cd = obj->constData;
        cd->hookMdlId = -1;
        obj = Hu3DModelObjPtrGet(MBModelIDGet(gate->modelId), lbl_1_data_5CC[i][1]);
        cd = obj->constData;
        cd->hookMdlId = -1;
        i++;
        gate++;
    }
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (!lbl_1_bss_B4[lbl_1_data_5EC[i][0]].openF) {
            MBModelHookSet(gate->modelId, lbl_1_data_5CC[i][0], lbl_1_bss_124.modelId[0x13]);
        }
        if (!lbl_1_bss_B4[lbl_1_data_5EC[i][1]].openF) {
            MBModelHookSet(gate->modelId, lbl_1_data_5CC[i][1], lbl_1_bss_124.modelId[0x13]);
        }
        i++;
        gate++;
    }
}

#pragma dont_inline off
void fn_1_C4E4(u32 arg0)
{
    int found;
    W06GATE *gate;
    int mdl;
    u32 flags = 0;
    s16 rot[4] = {0xB4, 0x10E, 0x5A, 0};
    HuVecF pos;
    HuVecF pos2;
    int i;
    int masu;
    int masu2;
    u16 masu3;
    int closed;

    closed = 1;
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (gate->flag & arg0) {
            mdl = lbl_1_bss_124.modelId[0x11];
            MBModelRotSet((s16)mdl, 0.0f, rot[i], 0.0f);
            pos.x = pos.y = pos.z = 0.0f;
            Hu3DModelObjPosGet(MBModelIDGet(mdl), lbl_1_data_5F4, &pos);
            if (PSVECMag(&pos) > 0.001f) {
                closed = 0;
                pos.y += 50.0f;
                masu = MBMasuFlagFindPath(-1, 0x10000);
                MBMasuPosSetV(masu, &pos);
            }
            Hu3DModelObjPosGet(MBModelIDGet(mdl), lbl_1_data_5FB, &pos);
            masu = MBMasuFlagFindPath(-1, 0x20000);
            pos.y += 30.000002f;
            MBMasuPosSetV(masu, &pos);
            if (closed) {
                pos.x *= 0.5f;
                pos.z *= 0.5f;
                masu2 = MBMasuFlagFindPath(-1, 0x10000);
                MBMasuPosGet(masu2, &pos2);
                pos.y = pos2.y;
                MBMasuPosSetV(masu2, &pos);
            }
            found = -2;
            flags = 0;
            while (!(flags & gate->flag)) {
                found++;
                found = MBMasuFlagFindPath(found, 0x8000);
                flags = MBMasuFlagGet(found);
            }
            masu3 = found;
            MBMasuGet(masu)->linkTbl[0] = masu3;
            lbl_1_bss_F34->unk01 = i;
            break;
        }
        i++;
        gate++;
    }
}

u32 W06GateMaskGet(void)
{
    int i;
    u32 bits;
    u32 mask;

    mask = 0;
    bits = lbl_1_bss_F34->gateOpen;

    for (i = 0; i < 4; i++) {
        if (bits & 1) {
            mask |= lbl_1_data_208[i];
        }
        bits >>= 1;
    }
    return mask;
}
#pragma dont_inline on

/* Close the gate whose flag is mask: optionally plays the lowering cutscene (instantF == 0), then moves
 * players standing on the gate spaces to a free space (their ids stored in movedList, -1 terminated). */
void fn_1_C7F0(u32 mask, int instantF, s16 *movedList)
{
    int se;
    int i;
    int n;
    int i2;
    int k;
    int m;
    HSF_CONSTDATA *cd;
    HSF_OBJECT *obj;
    f32 t;
    W06GATE *gate2;
    int j;
    HuVecF pos;
    W06GATE *gate;

    se = -1;
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (gate->flag == mask) {
            lbl_1_bss_F34->gateOpen &= ~(1 << i);
            break;
        }
        i++;
        gate++;
    }
    switch (mask) {
        case 1:
            break;
        case 2:
            MBModelDispSet(lbl_1_bss_124.modelId[11], FALSE);
            MBModelDispSet(lbl_1_bss_124.modelId[12], FALSE);
            MBModelDispSet(lbl_1_bss_124.modelId[13], FALSE);
            break;
        case 4:
            break;
        case 8:
            for (m = 0; m < 3; m++) {
                MBModelDispSet(lbl_1_bss_124.modelId[lbl_1_data_44C[m][0]], FALSE);
                MBModelDispSet(lbl_1_bss_124.modelId[lbl_1_data_44C[m][1]], FALSE);
            }
            break;
    }
    if (instantF == 0) {
        MBCameraPosViewSet((HuVecF *)lbl_1_data_604 + i, (HuVecF *)lbl_1_data_634, (HuVecF *)lbl_1_data_640,
                           6000.0f, -1.0f, 0);
        MBWipeDissolveFadeIn();
        se = MBAudFXPlay(0x4D1);
        MBCameraQuakeSet(0xF0, 250.0f);
        for (i = 1; (u32)i <= 0xF0; i++) {
            t = i / 240.0f;
            gate->pos.y = 100.0f * (10.0f * -t);
            MBModelPosSetV(gate->modelId, &gate->pos);
            for (j = 1; j < MBMasuNumGet(); j++) {
                if (gate->flag & MBMasuFlagGet(j)) {
                    PSVECAdd(&gate->pos, &lbl_1_bss_22C[j], &pos);
                    MBMasuPosSetV(j, &pos);
                }
            }
            if ((i & 0xF) == 0) {
                for (k = 0; k < MBPlayerNum; k++) {
                    omVibrate(k, 20, 4, 4);
                }
            }
            HuPrcVSleep();
        }
        if (HuAudFXStatusGet(se)) {
            MBAudFXStop(se);
            se = -1;
        }
        MBWipeDissolveFadeOut();
    }
    gate->pos.y = -2000.0f;
    MBModelDispSet(gate->modelId, FALSE);
    for (j = 1; j < MBMasuNumGet(); j++) {
        if (gate->flag & MBMasuFlagGet(j)) {
            PSVECAdd(&gate->pos, &lbl_1_bss_22C[j], &pos);
            MBMasuPosSetV(j, &pos);
        }
    }
    gate->openF = 0;
    if (instantF == 0) {
        j = MBMasuMoveFlagFindPath(-1, 0x8000);
        i = 0;
        n = 0;
        for (; i < MBPlayerNum;) {
            if (mask & MBMasuFlagGet(GwPlayer[i].masuId)) {
                GwPlayer[i].masuId = j;
                MBPlayerPosReset(i);
                if (movedList) {
                    movedList[n++] = i;
                }
            }
            i++;
        }
        if (movedList) {
            movedList[n] = -1;
        }
        MBPlayerPosFix2(-2, j, TRUE);
        if (mask & MBMasuFlagGet(lbl_1_bss_F30)) {
            MBStarObjReset(lbl_1_bss_F30);
        }
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        MBBranchFlagReset(gate2->flag);
        i2++;
        gate2++;
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        if (!gate2->openF) {
            MBBranchFlagSet(gate2->flag);
        }
        i2++;
        gate2++;
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        obj = Hu3DModelObjPtrGet(MBModelIDGet(gate2->modelId), lbl_1_data_5CC[i2][0]);
        cd = obj->constData;
        cd->hookMdlId = -1;
        obj = Hu3DModelObjPtrGet(MBModelIDGet(gate2->modelId), lbl_1_data_5CC[i2][1]);
        cd = obj->constData;
        cd->hookMdlId = -1;
        i2++;
        gate2++;
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        if (!lbl_1_bss_B4[lbl_1_data_5EC[i2][0]].openF) {
            MBModelHookSet(gate2->modelId, lbl_1_data_5CC[i2][0], lbl_1_bss_124.modelId[0x13]);
        }
        if (!lbl_1_bss_B4[lbl_1_data_5EC[i2][1]].openF) {
            MBModelHookSet(gate2->modelId, lbl_1_data_5CC[i2][1], lbl_1_bss_124.modelId[0x13]);
        }
        i2++;
        gate2++;
    }
    W06MasuTypeClear(mask);
}

void fn_1_CE6C(int flag)
{
    HuVecF pos;
    W06GATE *gate;
    HSF_CONSTDATA *cd;
    HSF_OBJECT *obj;
    f32 t;
    int se;
    int i;
    int j;
    int k;
    W06GATE *gate2;
    int i2;

    se = -1;
    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (gate->flag == flag) {
            lbl_1_bss_F34->gateOpen |= 1 << i;
            break;
        }
        i++;
        gate++;
    }
    gate->pos.y = -1000.0f;
    MBModelPosSetV(gate->modelId, &gate->pos);
    MBModelDispSet(gate->modelId, TRUE);
    fn_1_D458(flag);
    MBCameraPosViewSet((HuVecF *)lbl_1_data_604 + i, (HuVecF *)lbl_1_data_64C, (HuVecF *)lbl_1_data_658,
                       6000.0f, -1.0f, 0);
    MBWipeDissolveFadeIn();
    se = MBAudFXPlay(0x4D1);
    MBCameraQuakeSet(0xF0, 250.0f);
    for (i = 1; (u32)i <= 0xF0; i++) {
        t = 1.0f - i / 240.0f;
        gate->pos.y = 100.0f * (10.0f * -t);
        MBModelPosSetV(gate->modelId, &gate->pos);
        for (j = 1; j < MBMasuNumGet(); j++) {
            if (gate->flag & MBMasuFlagGet(j)) {
                PSVECAdd(&gate->pos, &lbl_1_bss_22C[j], &pos);
                MBMasuPosSetV(j, &pos);
            }
        }
        if ((i & 0xF) == 0) {
            for (k = 0; k < MBPlayerNum; k++) {
                omVibrate(k, 20, 4, 4);
            }
        }
        HuPrcVSleep();
    }
    gate->openF = 1;
    if (HuAudFXStatusGet(se)) {
        MBAudFXStop(se);
        se = -1;
    }
    MBWipeDissolveFadeOut();
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        MBBranchFlagReset(gate2->flag);
        i2++;
        gate2++;
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        if (!gate2->openF) {
            MBBranchFlagSet(gate2->flag);
        }
        i2++;
        gate2++;
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        obj = Hu3DModelObjPtrGet(MBModelIDGet(gate2->modelId), lbl_1_data_5CC[i2][0]);
        cd = obj->constData;
        cd->hookMdlId = -1;
        obj = Hu3DModelObjPtrGet(MBModelIDGet(gate2->modelId), lbl_1_data_5CC[i2][1]);
        cd = obj->constData;
        cd->hookMdlId = -1;
        i2++;
        gate2++;
    }
    i2 = 0;
    gate2 = lbl_1_bss_B4;
    for (; i2 < 4;) {
        if (!lbl_1_bss_B4[lbl_1_data_5EC[i2][0]].openF) {
            MBModelHookSet(gate2->modelId, lbl_1_data_5CC[i2][0], lbl_1_bss_124.modelId[0x13]);
        }
        if (!lbl_1_bss_B4[lbl_1_data_5EC[i2][1]].openF) {
            MBModelHookSet(gate2->modelId, lbl_1_data_5CC[i2][1], lbl_1_bss_124.modelId[0x13]);
        }
        i2++;
        gate2++;
    }
}

void fn_1_D2CC(u32 arg0, int arg1)
{
    W06GATE *gate;
    int i;

    i = 0;
    gate = lbl_1_bss_B4;
    for (; i < 4;) {
        if (gate->flag != arg0 && gate->openF) {
            if (arg1) {
                MBModelDispSet(gate->modelId, arg1);
            } else {
                MBModelDispSet(gate->modelId, arg1);
            }
        }
        i++;
        gate++;
    }
}

void fn_1_D370(void)
{
    int i;

    for (i = 1; i < MBMasuNumGet(); i++) {
        lbl_1_bss_E2C[i] = MBMasuTypeGet(i);
        if (lbl_1_bss_E2C[i] == 7) {
            lbl_1_bss_E2C[i] = 1;
        }
    }
}

void W06MasuTypeClear(u32 mask)
{
    int i;

    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & mask) {
            MBMasuTypeSet(i, 0);
        }
    }
}

/* Counterpart of W06MasuTypeClear: restore the saved space types, except Star spaces (type 7). */
void fn_1_D458(u32 mask)
{
    int i;

    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & mask) {
            if (MBMasuTypeGet(i) != 7) {
                MBMasuTypeSet(i, lbl_1_bss_E2C[i]);
            }
        }
    }
}

#pragma dont_inline off
void W06KoopaInit(void)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;
    int i;

    memset(koopa, 0, sizeof(W06KOOPA));
    koopa->curMotNo = -1;
    koopa->unk8C = 0;
    koopa->modelId[0] = koopa->modelId[1] = koopa->modelId[2] = koopa->modelId[3] = -1;
    for (i = 0; i < 14; i++) {
        koopa->motId[i] = -1;
    }
    koopa->dataStat = MBDataDirReadAsync(0x110000);
}

void W06KoopaCreate(void)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;

    MBDataAsyncWait(koopa->dataStat);
    koopa->modelId[0] = MBModelCreate(0x110000, NULL, TRUE);
    MBModelDispSet(koopa->modelId[0], FALSE);
    HuPrcVSleep();
    W06KoopaMotionCreate(1);
    W06KoopaMotionNoSet(1, TRUE);
    HuPrcVSleep();
}

void W06KoopaMotionCreate(int motNo)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;

    if (koopa->motId[motNo] < 0) {
        koopa->motId[motNo] = MBMotionCreate(koopa->modelId[0], lbl_1_data_1D0[motNo]);
    }
}

void W06KoopaDataClose(void)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;

    HuDataDirClose(koopa->dataStat);
}

void W06KoopaMotionNoSet(int motNo, BOOL loopF)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;
    u32 attr = 0;

    if (loopF) {
        attr = 0x40000001;
        if (motNo == koopa->curMotNo) {
            return;
        }
        koopa->unk8C = 0;
    }
    MBMotionSet(koopa->modelId[0], koopa->motId[motNo], attr);
    koopa->curMotNo = motNo;
}

void W06KoopaMotionShiftSet(int motNo, BOOL loopF)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;
    u32 attr = 0;

    if (loopF) {
        attr = 0x40000001;
        if (motNo == koopa->curMotNo) {
            return;
        }
        koopa->unk8C = 0;
    }
    MBMotionShiftSet(koopa->modelId[0], koopa->motId[motNo], 0.0f, 8.0f, attr);
    koopa->curMotNo = motNo;
}

BOOL W06KoopaMotionCheck(void)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;

    if (MBMotionShiftIDGet(koopa->modelId[0]) >= 0) {
        return FALSE;
    }
    return MBMotionEndCheck(koopa->modelId[0]);
}

void W06KoopaNop(void)
{
}

void W06KoopaClose(void)
{
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;
    int i;

    for (i = 0; i < 4; i++) {
        if (koopa->modelId[i] >= 0) {
            MBModelKill(koopa->modelId[i]);
        }
        koopa->modelId[i] = -1;
    }
}

int W06KoopaTimeEvent(int arg)
{
    s16 movedList[5];
    HuVecF pos;
    s16 groups[5];
    int masuKoopa;
    int model;
    u32 gateMask;
    W06KOOPA *koopa = &lbl_1_bss_124.koopa;
    int no; /* player number or group number: one variable for both */
    int cur; /* gate of the current star space, compared with the next gate at the end */
    int i;
    int j;
    int gateIdx;
    int win;

    OSReport(lbl_1_data_6C0);

    gateMask = W06GateMaskGet();
    gateIdx = 0;
    while (gateIdx < 4) {
        if (!(gateMask & lbl_1_data_208[gateIdx])) {
            break;
        }
        /* first closed gate */
        gateIdx++;
    }
    if (gateIdx >= 4) {
        gateIdx = -1;
    }
    if (GWPartyGet() == FALSE) {
        MBWipeSpecialFadeInCreate(1, 1);
        MBMusFadeOutSpeed(0, 1000);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerRotYSet(i, 0.0f);
        MBPlayerDispSet(i, FALSE);
    }
    masuKoopa = MBMasuMoveFlagFindPath(-1, 0x8000);

    W06KoopaInit();
    W06KoopaCreate();
    W06KoopaMotionCreate(5);
    W06KoopaMotionCreate(6);
    W06KoopaDataClose();

    model = koopa->modelId[0];
    MBMasuPosGet(masuKoopa, &pos);
    MBModelPosSetV(model, &pos);
    MBModelDispSet(model, TRUE);
    MBCameraMasuViewSet(masuKoopa, (HuVecF *)lbl_1_data_664, (HuVecF *)lbl_1_data_670, 1500.0f, -1.0f, 0);
    MBMusPlay(1, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    W06KoopaMotionNoSet(5, TRUE);
    MBAudFXPlay(0x34D);
    if (GWPartyGet() == FALSE) {
        win = MBWinCreate(1, 0x180015, 7);
    } else {
        win = MBWinCreate(1, 0x180014, 7);
    }
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);

    W06KoopaMotionShiftSet(6, FALSE);
    HuPrcSleep(30);
    MBAudFXPlay(0x350);
    while (!W06KoopaMotionCheck()) {
        HuPrcVSleep();
    }
    MBCameraMasuViewSet(masuKoopa, NULL, (HuVecF *)lbl_1_data_670, 550.0f, -1.0f, 12);
    HuPrcSleep(11);
    MBWipeDissolveFadeOut();

    gateMask = MBMasuFlagGet(lbl_1_bss_F30);
    cur = 0;
    while (cur < 4) {
        if (gateMask & lbl_1_data_208[cur]) {
            break;
        }
        cur++;
    }
    W06KoopaMotionNoSet(1, TRUE);
    fn_1_C7F0(lbl_1_data_208[cur], 0, movedList);
    if (gateIdx >= 0) {
        fn_1_CE6C(lbl_1_data_208[gateIdx]);
    }

    if (movedList[0] >= 0) {
        MBCameraMasuViewSet(masuKoopa, (HuVecF *)lbl_1_data_6AC, (HuVecF *)lbl_1_data_6A0, 2000.0f, -1.0f, 0);
        groups[0] = -1;
        for (i = 0; movedList[i] >= 0; i++) {
            no = movedList[i];
            no = W06PlayerGrpGet(no);
            for (j = 0; groups[j] >= 0; j++) {
                if (groups[j] == no) {
                    break;
                }
            }
            if (groups[j] < 0) {
                groups[j++] = no;
                groups[j] = -1;
            }
        }
        for (i = 0; groups[i] >= 0; i++) {
            no = MBPlayerGrpFindPlayer(groups[i], 0);
            MBPlayerCmdProcCreate(no);
            MBPlayerCmdCallPush(no, fn_1_EA34, i, (void *)lbl_1_data_6B8[i]);
            MBPlayerCmdProcStart(no);
            if (GWTeamFGet()) {
                no = MBPlayerGrpFindPlayer(groups[i], 1);
                MBPlayerCmdProcCreate(no);
                MBPlayerCmdCallPush(no, fn_1_EA34, i, (void *)lbl_1_data_6B8[i]);
                MBPlayerCmdProcStart(no);
            }
        }
        MBWipeDissolveFadeIn();
        HuPrcSleep(0x60);

        for (i = 0; groups[i] >= 0; i++) {
            no = groups[i];
            if (GWPartyGet() == FALSE && MBPlayerGrpStarGet(no) > 0) {
                W06StarAddGrp(no, -MBPlayerGrpStarGet(no), -1);
            } else {
                W06CoinAddGrp(no, -(MBPlayerGrpCoinGet(no) + 1) / 2, -1);
            }
            HuPrcSleep(30);
        }
        HuPrcSleep(120);
        for (i = 0; groups[i] >= 0; i++) {
            no = MBPlayerGrpFindPlayer(groups[i], 0);
            MBPlayerCmdEnd(no);
            MBPlayerCmdProcWait(no);
            if (GWTeamFGet()) {
                no = MBPlayerGrpFindPlayer(groups[i], 1);
                MBPlayerCmdEnd(no);
                MBPlayerCmdProcWait(no);
            }
        }
        MBWipeDissolveFadeOut();
    }

    MBCameraMasuViewSet(masuKoopa, (HuVecF *)lbl_1_data_664, (HuVecF *)lbl_1_data_670, 1500.0f, -1.0f, 0);
    W06KoopaMotionNoSet(5, TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
        MBPlayerMotionSet(i, 1, 0x40000001);
    }
    MBWipeDissolveFadeIn();
    MBAudFXPlay(0x352);
    win = MBWinCreate(1, 0x180017, 7);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBWipeDissolveFadeOut();

    fn_1_F08();
    fn_1_101C();
    MBCameraMasuViewSet(lbl_1_bss_F30, (HuVecF *)lbl_1_data_67C, (HuVecF *)lbl_1_data_688, 5500.0f, -1.0f, 0);
    MBWipeDissolveFadeIn();
    HuPrcSleep(30);
    MBCameraMasuViewSet(lbl_1_bss_F30, NULL, (HuVecF *)lbl_1_data_688, 2000.0f, -1.0f, 30);
    MBAudFXPlay(0x349);
    win = MBWinCreate(1, 0x180016, MBGuideSpeakerNoGet());
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBCameraMasuViewSet(lbl_1_bss_F30, NULL, NULL, 5500.0f, -1.0f, 60);
    MBCameraMotionWait();
    HuPrcSleep(30);
    MBMusFadeOutSpeed(1, 1000);
    if (GWPartyGet() == FALSE) {
        MBWipeSpecialFadeInCreate(1, 1);
    } else {
        MBWipeFadeOut();
    }
    W06KoopaClose();

    i = lbl_1_bss_F34->unk01;
    if (cur == i) {
        i = MBRandMod(4);
        if (i == cur) {
            i++;
        }
        if (i >= 4) {
            i = 0;
        }
        lbl_1_bss_F34->unk01 = i;
    }
    fn_1_C4E4(lbl_1_bss_B4[lbl_1_bss_F34->unk01].flag);

    if (movedList[0] >= 0) {
        for (i = 0; movedList[i] >= 0; i++) {
            MBPlayerCommonMotionKill(movedList[i], 15);
            MBPlayerCommonMotionKill(movedList[i], 11);
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerRotYSet(i, 0.0f);
        MBPlayerDispSet(i, TRUE);
    }
    MBPlayerPosResetAll();
    return 0;
}
#pragma dont_inline on

void fn_1_EA34(int playerNo, int arg1, u32 angle)
{
    HuVecF pos;
    HuVecF masuPos;
    f32 t;
    f32 offset;
    f32 dy;
    int i;
    int masu;
    int step;

    step = arg1 * 2;
    if (MBPlayerMoveFlagCheck2(playerNo)) {
        step++;
    }
    step++;
    for (i = 0; i < 16; i++) {
        if (i == step) {
            MBPlayerCommonMotionCreate(playerNo, 0xF);
        }
        HuPrcVSleep();
        if (i == step) {
            MBPlayerCommonMotionCreate(playerNo, 0xB);
        }
        HuPrcVSleep();
    }
    masu = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masu, &masuPos);
    pos.x = masuPos.x + 100.0f * (3.0f * MBSinDeg(angle));
    pos.y = masuPos.y;
    pos.z = masuPos.z + 100.0f * (3.0f * MBCosDeg(angle));
    if ((int)GwSystem.tagF != 0) {
        if (step & 1) {
            offset = 1.0f;
        } else {
            offset = -1.0f;
        }
        pos.x = pos.x + 75.0f * offset;
    }
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    MBPlayerPosSetV(playerNo, &pos);
    MBPlayerMotionSet(playerNo, 0xF, 0x40000001);
    MBPlayerDispSet(playerNo, TRUE);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        dy = 100.0f * (10.0f * MBCosDeg(90.0f * t));
        MBPlayerPosSet(playerNo, pos.x, pos.y + dy, pos.z);
        HuPrcVSleep();
    }
    omVibrate(playerNo, 20, 4, 4);
    for (i = 1; i <= 30; i++) {
        t = i / 30.0f;
        dy = 100.0f * MBSinDeg(180.0f * t);
        MBPlayerPosSet(playerNo, pos.x, pos.y + dy, pos.z);
        HuPrcVSleep();
    }
    MBPlayerMotionSet(playerNo, 0xB, 0x40000001);
}

int W06DebugReport(void)
{
    OSReport(lbl_1_data_6D2);
    return 0;
}

void fn_1_EDD4(void)
{
    Vec pos = { 0, 0, 0 };
    int modelNo;
    int i;

    memset(&lbl_1_bss_30, 0, sizeof(W06EFFECTB));
    lbl_1_bss_30.rand[0] = MBRandMod(1000);
    lbl_1_bss_30.rand[1] = MBRandMod(1000);
    lbl_1_bss_30.rand[2] = MBRandMod(1000);
    lbl_1_bss_30.rand[3] = MBRandMod(1000);
    lbl_1_bss_30.cycleNum = 60;
    lbl_1_bss_30.anim[1] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60020), 0x10000000, 2));
    lbl_1_bss_30.anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60026), 0x10000000, 2));
    lbl_1_bss_30.anim[2] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60021), 0x10000000, 2));
    lbl_1_bss_30.unk48 = -440.0f;
    for (i = 0; lbl_1_data_6E4[i] >= 0; i++) {
        modelNo = lbl_1_bss_124.modelId[lbl_1_data_6E4[i]];
        lbl_1_bss_30.modelId[i] = modelNo;
        fn_1_F7F0(modelNo, &pos);
        fn_1_10588(modelNo, 255, 255, 255, 3.0f);
    }
    lbl_1_bss_30.modelNum = i;
    lbl_1_bss_30.param[6] = 0;
    lbl_1_bss_30.param[0] = 0x3F;
    lbl_1_bss_30.param[3] = 0x12;
    lbl_1_bss_30.param[1] = 0x16;
    lbl_1_bss_30.param[4] = 0x14;
    lbl_1_bss_30.param[2] = 6;
    lbl_1_bss_30.param[5] = 0xA;
}

void fn_1_F034(void)
{
    int i;

    for (i = 0; i < lbl_1_bss_30.modelNum; i++) {
        fn_1_F9F0((int)lbl_1_bss_30.modelId[i]);
    }
    lbl_1_bss_30.modelNum = 0;
    HuSprAnimKill(lbl_1_bss_30.anim[2]);
    HuSprAnimKill(lbl_1_bss_30.anim[1]);
    HuSprAnimKill(lbl_1_bss_30.anim[0]);
}

void fn_1_F0D4(void)
{
    Vec pos;
    Vec rot;
    u8 color[5]; // MATCH HACK
    f32 phase;
    int modelNo;
    int i;

    lbl_1_bss_30.tick++;
    lbl_1_bss_30.rand[0] = (lbl_1_bss_30.rand[0] + 1) % 971;
    phase = 0.0020597323f * (f32)lbl_1_bss_30.rand[0];
    pos.x = 100.0f * (4.0f * phase) + 100.0f * (0.2f * MBSinDeg(360.0f * phase));
    lbl_1_bss_30.rand[1] = (lbl_1_bss_30.rand[1] + 1) % 853;
    phase = 0.0023446658f * (f32)lbl_1_bss_30.rand[1];
    pos.y = 100.0f * (-10.0f * phase) + 100.0f * (0.1f * MBSinDeg(720.0f * phase));
    lbl_1_bss_30.rand[2] = (lbl_1_bss_30.rand[2] + 1) % 839;
    phase = 0.0023837902f * (f32)lbl_1_bss_30.rand[2];
    rot.x = 100.0f * (-6.0f * phase) + 100.0f * (0.11f * MBSinDeg(720.0f * phase));
    lbl_1_bss_30.rand[3] = (lbl_1_bss_30.rand[3] + 1) % 1033;
    phase = 0.0019361085f * (f32)lbl_1_bss_30.rand[3];
    rot.y = 100.0f * (-12.0f * phase) + 100.0f * (0.12f * MBSinDeg(60.0f + 720.0f * phase));
    pos.z = rot.z = 0.0f;

    lbl_1_bss_30.cycle++;
    if (lbl_1_bss_30.cycle >= lbl_1_bss_30.cycleNum) {
        lbl_1_bss_30.cycle = 0;
        lbl_1_bss_30.cycleNum = MBRandMod(20) + 75;
    }
    phase = (f32)lbl_1_bss_30.cycle / (f32)lbl_1_bss_30.cycleNum;
    color[0] = (u8)(196.0f + 28.0f * MBSinDeg(360.0f * phase));
    phase = 0.5f + 0.5f * MBSinDeg(360.0f * phase);
    color[1] = (u8)(0.65f * ((f32)lbl_1_bss_30.param[0] + phase * (f32)lbl_1_bss_30.param[3]));
    color[2] = (u8)(0.65f * ((f32)lbl_1_bss_30.param[1] + phase * (f32)lbl_1_bss_30.param[4]));
    color[3] = (u8)(0.65f * ((f32)lbl_1_bss_30.param[2] + phase * (f32)lbl_1_bss_30.param[5]));

    for (i = 0; i < lbl_1_bss_30.modelNum; i++) {
        modelNo = lbl_1_bss_30.modelId[i];
        fn_1_104B8(modelNo, &pos, &rot);
        fn_1_10588(modelNo, (u8)color[1], (u8)color[2], (u8)color[3], 2.0f); // MATCH HACK
    }
}

#pragma dont_inline off
void fn_1_F7F0(HU3D_MODELID modelNo, Vec *pos)
{
    s32 id = MBModelIDGet((s16)modelNo);
    s32 i;
    HU3D_MODEL *modelP;
    W06FXWORK *work;
    HSF_DATA *hsf;

    modelP = &Hu3DData[id];
    if (modelP->attr & 0x100000) {
        work = MBMallocNum(sizeof(W06FXWORK), modelP->mallocNoLink);
        modelP->hookData = work;
    } else {
        work = MBMallocNum(sizeof(W06FXWORK), modelP->mallocNo);
        modelP->hookData = work;
    }
    work->magic = W06FX_MAGIC;
    W06VecCopy(pos, &work->pos);
    work->scale = 1.0f;
    work->color.r = work->color.g = work->color.b = 255;
    Hu3DModelMatHookSet(id, fn_1_FA98);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        if (hsf->material[i].refAlpha >= 0.01f) {
            if (hsf->material[i].refAlpha >= 0.05f) {
                hsf->material[i].flags |= 0x2000;
                hsf->material[i].unk18 = hsf->material[i].refAlpha;
            } else {
                hsf->material[i].flags |= 0x2000;
                hsf->material[i].unk18 = 0.0f;
            }
        }
        hsf->material[i].refAlpha = 0.0f;
    }
}
#pragma dont_inline on

void fn_1_F9F0(s16 modelNo)
{
    void *work;
    HU3D_MODEL *modelP;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelNo);

    modelP = &Hu3DData[id];
    work = modelP->hookData;
    Hu3DModelMatHookSet(id, NULL);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags &= ~0x2000;
    }
    HuMemDirectFree(work);
    modelP->hookData = NULL;
}

#pragma dont_inline off
void fn_1_FA98(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    Mtx mtxD;
    Mtx mtxE;
    Mtx mtxB;
    Mtx mtxA;
    Mtx mtxC;
    HuVecF center;
    HuVecF camPos;
    HuVecF viewPos;
    int tevStage;
    int texGen;
    int idx;
    HSF_OBJECT *obj;
    W06FXWORK *work;
    float scaleY;
    float yaw;
    float width;
    int mode1 = 0;
    int mode2 = 1;
    int behind = 0;

    work = drawObj->model->hookData;
    MBStarLightSet(drawObj, material, &tevStage, &texGen);
    idx = 0;
    if (lbl_1_bss_30.hiddenF) {
        return;
    }
    HuSprTexLoad(lbl_1_bss_30.anim[0], 0, 4, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    scaleY = 1.0f;
    if (material->unk18 == 0.0f) {
        mode1 = 1;
        mode2 = 0;
    } else {
        scaleY = 1.0f / (100.0f * (10.0f * material->unk18));
    }
    PSMTXInverse(Hu3DCameraMtx, mtxA);
    PSMTXConcat(mtxA, drawObj->matrix, mtxA);
    PSMTXScaleApply(mtxA, mtxB, 1.0f, -1.0f, 1.0f);
    obj = drawObj->object;
    PSVECAdd(&obj->mesh.mesh.min, &obj->mesh.mesh.max, &center);
    PSVECScale(&center, &center, 0.5f);
    PSMTXMultVec(drawObj->matrix, &center, &viewPos);
    if (viewPos.z < -5000.0f) {
        behind = 1;
    }
    PSMTXMultVec(mtxA, &center, &center);
    MBCameraPosGet(&camPos);
    camPos.x = center.x - camPos.x;
    camPos.z = center.z - camPos.z;
    yaw = 180.0 * (atan2(camPos.x, camPos.z) / 3.141592653589793);
    PSMTXRotRad(mtxC, 'Y', 0.017453292f * -yaw);
    mtxA[0][3] -= center.x;
    mtxA[1][3] -= center.y;
    mtxA[2][3] -= center.z;
    PSMTXConcat(mtxC, mtxA, mtxA);
    PSVECSubtract(&obj->mesh.mesh.max, &obj->mesh.mesh.min, &viewPos);
    yaw = MBAngleWrap2(180.0f, yaw);
    width = 3.1415927f * (0.75f * viewPos.z);
    width = width * (0.0027777778f * yaw);
    PSMTXTransApply(mtxA, mtxD, -work->pos.x + width, work->pos.y, -work->pos.z);
    PSMTXTransApply(mtxA, mtxE, -work->rot.x + width, work->rot.y, -work->rot.z);
    if (behind) {
        HuSprTexLoad(lbl_1_bss_30.anim[2], 0, 5, GX_MIRROR, GX_MIRROR, GX_LINEAR);
    } else {
        HuSprTexLoad(lbl_1_bss_30.anim[1], 0, 5, GX_MIRROR, GX_MIRROR, GX_LINEAR);
    }
    PSMTXScaleApply(mtxD, mtxD, 0.0025f, 0.001f, 1.0f);
    PSMTXScaleApply(mtxE, mtxE, 0.0016666667f, 0.00083333335f, 1.0f);

    GXLoadTexMtxImm(mtxD, lbl_1_data_704[idx], GX_MTX2x4);
    GXSetTexCoordGen(texGen, GX_TG_MTX2x4, GX_TG_POS, lbl_1_data_704[idx]);
    GXSetTevOrder(tevStage, texGen, GX_TEXMAP5, GX_COLOR_NULL);
    GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0 + 2);
    GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    idx++;
    texGen++;
    tevStage++;

    GXLoadTexMtxImm(mtxE, lbl_1_data_704[idx], GX_MTX2x4);
    GXSetTexCoordGen(texGen, GX_TG_MTX2x4, GX_TG_POS, lbl_1_data_704[idx]);
    GXSetTevOrder(tevStage, texGen, GX_TEXMAP5, GX_COLOR_NULL);
    GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_ZERO);
    GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0 + 2);
    GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    idx++;
    texGen++;
    tevStage++;

    if (mode2) {
        scaleY = 100.0f * (10.0f * material->unk18);
        scaleY += 50.0f;
        scaleY = 1.0f / (1.2f * scaleY);
        PSMTXTransApply(mtxB, mtxA, 0.0f, lbl_1_bss_30.unk48, 0.0f);
        scaleY = 1.0f / (100.0f * (10.0f * material->unk18));
        PSMTXScaleApply(mtxA, mtxA, 0.001f, scaleY, 1.0f);
        mtxA[1][3] += 1.0f;
        GXLoadTexMtxImm(mtxA, lbl_1_data_704[idx], GX_MTX2x4);
        GXSetTexCoordGen(texGen, GX_TG_MTX2x4, GX_TG_POS, lbl_1_data_704[idx]);
        GXSetTevOrder(tevStage, texGen, GX_TEXMAP4, GX_COLOR_NULL);
        GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_ZERO);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0 + 2);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        idx++;
        texGen++;
        tevStage++;
    }
    if (mode1) {
        PSMTXScaleApply(mtxB, mtxB, 1.0f / drawObj->scale.x, 1.0f / drawObj->scale.y, 1.0f / drawObj->scale.z);
        mtxB[0][3] = 0.0f;
        mtxB[1][3] = 0.5f;
        mtxB[2][3] = 0.0f;
        GXLoadTexMtxImm(mtxB, lbl_1_data_704[idx], GX_MTX2x4);
        GXSetTexCoordGen(texGen, GX_TG_MTX2x4, GX_TG_NRM, lbl_1_data_704[idx]);
        GXSetTevOrder(tevStage, texGen, GX_TEXMAP4, GX_COLOR_NULL);
        GXSetTevColorIn(tevStage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_ZERO);
        GXSetTevColorOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0 + 2);
        GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        idx++;
        texGen++;
        tevStage++;
    }
    GXSetTevKColor(GX_KCOLOR3, work->color);
    GXSetTevKColorSel(tevStage, GX_TEV_KCSEL_K3);
    GXSetTevOrder(tevStage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevColorIn(tevStage, GX_CC_C2, GX_CC_KONST, GX_CC_C2, GX_CC_CPREV);
    GXSetTevColorOp(tevStage, GX_TEV_COMP_RGB8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(tevStage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(tevStage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    texGen++;
    tevStage++;
    GXSetNumTexGens(texGen);
    GXSetNumTevStages(tevStage);
}

void fn_1_104B8(HU3D_MODELID modelNo, Vec *pos, Vec *rot)
{
    W06FXWORK *work;
    HU3D_MODEL *modelP;
    s32 id = MBModelIDGet((s16)modelNo);

    modelP = &Hu3DData[id];
    work = modelP->hookData;
    W06VecCopy(pos, &work->pos);
    W06VecCopy(rot, &work->rot);
}
#pragma dont_inline on

void fn_1_10588(HU3D_MODELID modelNo, u8 r, u8 g, u8 b, float scale)
{
    HU3D_MODEL *modelP;
    W06FXWORK *work;
    s32 id = MBModelIDGet((s16)modelNo);

    modelP = &Hu3DData[id];
    work = modelP->hookData;
    work->color.r = (u8)r;
    work->color.g = (u8)g;
    work->color.b = (u8)b;
    work->scale = scale;
}

void fn_1_10624(void)
{
    Vec pos = { 0, 0, 0 };
    int modelNo;

    memset(&lbl_1_bss_8, 0, 0x24);
    lbl_1_bss_8.hidden = 1;
    lbl_1_bss_8.anim[3] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF6002F), 0x10000000, 2));
    lbl_1_bss_8.anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF6002E), 0x10000000, 2));
    lbl_1_bss_8.anim[4] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60030), 0x10000000, 2));
    lbl_1_bss_8.anim[1] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60031), 0x10000000, 2));
    lbl_1_bss_8.anim[5] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60032), 0x10000000, 2));
    lbl_1_bss_8.anim[2] = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0xF60033), 0x10000000, 2));
    modelNo = lbl_1_bss_124.modelId[20];
    lbl_1_bss_8.modelId = modelNo;
    fn_1_10860(modelNo, &pos);
}

void fn_1_107A4(void)
{
    fn_1_1099C((int)lbl_1_bss_8.modelId);
    HuSprAnimKill(lbl_1_bss_8.anim[3]);
    HuSprAnimKill(lbl_1_bss_8.anim[0]);
    HuSprAnimKill(lbl_1_bss_8.anim[4]);
    HuSprAnimKill(lbl_1_bss_8.anim[1]);
    HuSprAnimKill(lbl_1_bss_8.anim[5]);
    HuSprAnimKill(lbl_1_bss_8.anim[2]);
}

void W06EffectATick(void)
{
    lbl_1_bss_8.tick++;
    lbl_1_bss_8.tick &= 0x7FF;
}

#pragma dont_inline off
void fn_1_10860(HU3D_MODELID modelNo, Vec *pos)
{
    HU3D_MODEL *modelP;
    W06FXWORKA *work;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelNo);

    modelP = &Hu3DData[id];
    if (modelP->attr & 0x100000) {
        work = MBMallocNum(sizeof(W06FXWORKA), modelP->mallocNoLink);
        modelP->hookData = work;
    } else {
        work = MBMallocNum(sizeof(W06FXWORKA), modelP->mallocNo);
        modelP->hookData = work;
    }
    work->magic = W06FX_MAGIC;
    W06VecCopy(pos, &work->pos);
    work->scale = 1.0f;
    work->r = work->g = work->b = 255;
    Hu3DModelMatHookSet(id, fn_1_10A44);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags |= 0x2000;
    }
}
#pragma dont_inline on

void fn_1_1099C(s16 modelNo)
{
    void *work;
    HU3D_MODEL *modelP;
    HSF_DATA *hsf;
    s32 i;
    s32 id = MBModelIDGet((s16)modelNo);

    modelP = &Hu3DData[id];
    work = modelP->hookData;
    Hu3DModelMatHookSet(id, NULL);
    hsf = modelP->hsf;
    for (i = 0; i < hsf->materialNum; i++) {
        hsf->material[i].flags &= ~0x2000;
    }
    HuMemDirectFree(work);
    modelP->hookData = NULL;
}

#pragma dont_inline off
void fn_1_10A44(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    int tevStage;
    int texGen;
    Vec rnd;
    Mtx mtxA;
    Mtx mtxC;
    Mtx mtxB;
    f32 indMtx[2][3];
    W06FXWORKA *work;
    int zoomLevel;
    int indScale;
    f32 s;
    f32 u;
    f32 sinV;
    int mode1 = 0;
    int mode2 = 1;

    work = drawObj->model->hookData;
    if (!lbl_1_bss_8.hidden) {
        MBStarLightSet(drawObj, material, &tevStage, &texGen);
        return;
    }
    work->tick++;
    work->tick &= 0x7F;
    if ((work->tick & 0x3F) == 0) {
        rnd.x = 0.5f * (3.7252903e-9f * MBRandMod(0x10000000));
        rnd.y = 0.5f * (3.7252903e-9f * MBRandMod(0x10000000));
        rnd.z = 0.5f * (3.7252903e-9f * MBRandMod(0x10000000));
        if (work->tick & 0x40) {
            W06VecCopy(&work->pos, &work->rot);
        } else {
            W06VecCopy(&rnd, &work->pos);
        }
    }
    zoomLevel = 0;
    if (MBCameraZoomGet() < 2500.0f) {
        HuSprTexLoad(lbl_1_bss_8.anim[3], 0, 0, GX_MIRROR, GX_MIRROR, GX_LINEAR);
        HuSprTexLoad(lbl_1_bss_8.anim[0], 0, 1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    } else if (MBCameraZoomGet() < 4500.0f) {
        HuSprTexLoad(lbl_1_bss_8.anim[4], 0, 0, GX_MIRROR, GX_MIRROR, GX_LINEAR);
        HuSprTexLoad(lbl_1_bss_8.anim[1], 0, 1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
        zoomLevel = 1;
    } else {
        HuSprTexLoad(lbl_1_bss_8.anim[5], 0, 0, GX_MIRROR, GX_MIRROR, GX_LINEAR);
        HuSprTexLoad(lbl_1_bss_8.anim[2], 0, 1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
        zoomLevel = 2;
    }
    GXSetNumTexGens(3);
    work->scroll += 0.06f;
    if (work->scroll >= 360.0f) {
        work->scroll -= 360.0f;
    }
    PSMTXScale(mtxA, 0.0009765625f, 0.0009765625f, 0.0009765625f);
    MBMtxRotAxisDeg(mtxB, 'X', 90.0f);
    PSMTXConcat(mtxB, mtxA, mtxA);
    sinV = 100.0f * (5.0f * MBSinDeg(work->scroll));
    PSMTXTrans(mtxB, 100.0f * (5.0f * MBCosDeg(work->scroll)), 0.0f, sinV);
    PSMTXConcat(mtxA, mtxB, mtxA);
    GXLoadTexMtxImm(mtxA, GX_TEXMTX0 + 0x0, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_POS, 0x1E, GX_FALSE, 0x7D);

    PSMTXScale(mtxC, 0.001953125f, -0.001953125f, 0.001953125f);
    MBMtxRotAxisDeg(mtxB, 'X', 90.0f);
    PSMTXConcat(mtxC, mtxB, mtxC);
    PSMTXTrans(mtxB, work->pos.x, work->pos.y, work->pos.z);
    PSMTXConcat(mtxB, mtxC, mtxC);
    GXLoadTexMtxImm(mtxC, 0x21, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_POS, 0x21, GX_FALSE, 0x7D);

    PSMTXScale(mtxC, 0.001953125f, -0.001953125f, 0.001953125f);
    MBMtxRotAxisDeg(mtxB, 'X', 90.0f);
    PSMTXConcat(mtxC, mtxB, mtxC);
    PSMTXTrans(mtxB, work->rot.x, work->rot.y, work->rot.z);
    PSMTXConcat(mtxB, mtxC, mtxC);
    GXLoadTexMtxImm(mtxC, 0x24, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_POS, 0x24, GX_FALSE, 0x7D);

    GXSetNumIndStages(2);
    matHookCallF = TRUE;
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD2, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);

    indScale = -zoomLevel;

    memcpy(indMtx, lbl_1_data_714, sizeof(indMtx));
    s = 0.0078125f * work->tick;
    s = 1.0f - 0.9f * s;
    indMtx[0][0] = indMtx[0][0] * (0.85f * s);
    indMtx[1][1] = indMtx[1][1] * (-0.65f * (0.2f + s));
    GXSetIndTexMtx(GX_ITM_0, indMtx, (s8)indScale);

    memcpy(indMtx, lbl_1_data_714, sizeof(indMtx));
    s = 0.0078125f * ((work->tick + 0x40) & 0x7F);
    s = 1.0f - 0.9f * s;
    indMtx[0][0] = indMtx[0][0] * (0.85f * s);
    indMtx[1][1] = indMtx[1][1] * (-0.65f * (0.2f + s));
    GXSetIndTexMtx(GX_ITM_1, indMtx, (s8)indScale);

    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE1, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetNumTevStages(2);

    if ((s = work->tick) >= 64.0f) {
        s = 0.015625f * (128.0f - s);
    } else {
        u = 0.015625f * s;
        s = u;
    }
    lbl_1_bss_4.r = lbl_1_bss_4.g = lbl_1_bss_4.b = (u8)(255.0f * s);

    if ((s = (work->tick + 0x40) & 0x7F) >= 64.0f) {
        s = 0.015625f * (128.0f - s);
    } else {
        u = 0.015625f * s;
        s = u;
        s = 1.0f - s;
        s = 1.0f - s * s;
        s = s + u * (u - s);
    }
    lbl_1_bss_0.r = lbl_1_bss_0.g = lbl_1_bss_0.b = (u8)(255.0f * s);
    DCStoreRange(&lbl_1_bss_4, 4);
    DCStoreRange(&lbl_1_bss_0, 4);
    GXSetTevColor(GX_TEVREG0, lbl_1_bss_4);
    GXSetTevColor(GX_TEVREG1, lbl_1_bss_0);

    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_SET);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}
#pragma dont_inline on

void W06ScrollCapsuleHook(BOOL enable)
{
    if (enable) {
        lbl_1_bss_8.hidden = 0;
        lbl_1_bss_30.hiddenF = 1;
    } else {
        lbl_1_bss_8.hidden = 1;
        lbl_1_bss_30.hiddenF = 0;
    }
}

