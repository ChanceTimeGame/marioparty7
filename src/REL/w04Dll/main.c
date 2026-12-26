/* w04Dll: board module for board number 3 in MBObjectSetup (data dir 0xF4xxxx), Neon Heights
 * (UFO, aliens, shooting-gallery targets, door/echa/beam/camera hook models). Descends from the
 * MP6 w04Dll skeleton (party/story save accessors, Koopa time table) but most of the events are
 * new in MP7. */
#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/board/audio.h"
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

/* Engine functions this module calls that no included header declares (signatures from src/board). */
void MBPlayerDispSet(int playerNo, BOOL dispF);
BOOL MBPlayerDispGet(int playerNo);
void MBZtarObjDispSet(int objNo, BOOL dispF);
void MBCapsuleGlowEffKill(OMOBJ *obj);
int MBPlayerGrpPlayerGet(int grpNo);
s16 MBPlayerGrpRankGet(int grp);
s16 MBPlayerOtherGet(int playerNo);
int MBPlayerGrpFindPlayer(int grp, int index);
void MBWipeFadeInMain(int duration);
u32 MBPlayerTagNameMesGet(int tagNo);
u32 MBPlayerNameMesGet(int playerNo);
void MBWipeFadeOut(void);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerPosFix2(int playerNo, int masuId, BOOL resetF);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
void MBWipeFadeIn(void);
void MBPlayerMotionSpeedSet(int playerNo, float speed);
int MBStarObjCreate(void);
BOOL MBPlayerMotionEndCheck(int playerNo);
void MBStarObjPosSetV(int objNo, const HuVecF *pos);
void MBPlayerPosSetV(int playerNo, HuVecF *pos);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
void MBSaiSNpcNumPosSet(OMOBJ *obj, HuVecF *pos);
void MBPlayerRotYSet(int playerNo, float rotY);
void MBWipeDissolveFadeOut(void);
void MBWipeDissolveFadeIn(void);
void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
void MBWalkNumDispSet(int playerNo, BOOL dispF);
BOOL MBPlayerStopWait(int playerNo);
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
BOOL MBPlayerRotateCheck(int playerNo);
void MBWipeSpecialFadeInCreate(int type, int duration);
void MBWipeSpecialFadeOutCreate(int type, int duration);
void MBStarObjPosGet(int objNo, HuVecF *pos);
void MBSingleWin(int player);
s16 MBPlayerGrpCoinGet(int grp);
void MBWipeWhiteFadeOutTime(int duration);
void MBPlayerGrpCoinSet(int grp, int coin);
void MBSaiSNpcNumDispSet(OMOBJ *obj, BOOL dispF);
extern void MBCapsuleBezierGetV(float t, Vec *p0, Vec *p1, Vec *p2, Vec *out);
void MBSingleWin(int player);
int MBShopVoicePlayPos(int type, int no, HuVecF *pos);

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

extern int MBAudFXPlay(s16 seId);
extern void MBAudFXStop(int seNo);
extern s16 MBCapsuleMasuNextGet(s16 masuId, HuVecF *pos);
extern void MBPlayerCmdAngleSetPush(int playerNo, float angle);
extern void MBPlayerCmdEnd(int playerNo);
extern void MBPlayerCmdMasuJumpPush(int playerNo, int type, int time, s32 masuId);
extern void MBPlayerCmdMoveToObjPush(int playerNo, int type, int time, s16 modelId, char *objName);
extern void MBPlayerCmdMoveToVPush(int playerNo, int type, int time, HuVecF *pos);
extern void MBPlayerCmdProcCreate(int playerNo);
extern void MBPlayerCmdProcStart(int playerNo);
extern void MBPlayerCmdProcWait(int playerNo);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern u32 MBPlayerNameMesGet(int playerNo);
extern s16 MBPlayerOtherGet(int playerNo);
extern OMOBJ *MBCapsuleCoinManCreate(void);
extern int MBCapsuleCoinManAdd(OMOBJ *obj, HuVecF *from, HuVecF *to, int playerNo, BOOL soundF);
extern int MBCapsuleCoinManNumGet(OMOBJ *obj);
extern void MBCapsuleCoinManKill(OMOBJ *obj);
extern void MBCapsulePlayerWinPlay(int playerNo, int teamF, int motLoadF);
extern void MBPlayerPosFixSnapSet(int playerNo, s32 snap);
extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
extern BOOL MBPlayerStopWait(int playerNo);
extern u32 MBPlayerTagNameMesGet(int tagNo);
extern void MBPlayerWalkExec(int playerNo, HuVecF *srcPos, HuVecF *dstPos, s16 maxTime, HuVecF *rot, BOOL waitF);
extern float MBPlayerWalkSpeedGet(void);
extern void MBScrollExec(int playerNo, BOOL up);
extern void MBWalkNumDispSet(int playerNo, BOOL disp);
extern void MBTamagoEnableSet(BOOL enable);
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

extern void MBTeresaEndHookSet(void (*hook)(void));
extern void MBCapsuleSelectComGetHookSet(void (*hook)(void));
extern void MBBikkuriMasuHookSet(BOOL (*hook)(int));
extern void MBCapsuleFuncSet(int capsuleNo, const void *funcTbl);
extern void MBShopInit(int dataNum);
extern void MBShopBackObjCreate(int dataNum, int motDataNum, int motNo, BOOL linkF);
extern void MBOpeningViewSet(HuVecF *rot, HuVecF *pos, float zoom);
extern void MBOpeningNearFarSet(float near, float far);
extern BOOL MBPlayerMoveFlagCheck2(int playerNo);
extern s16 MBMasuFlagFindPath(s16 id, u32 attr);
extern void MBMasuCapsuleSet(s16 id, int capsuleNo);
extern void MBMapViewSprAdd(int type, s16 id);
extern void Hu3DAnmNoSet(HU3D_ANIMID animId, u16 anmNo);
extern void HuMemDirectFree(void *ptr);
extern s32 Hu3DModelLightInfoSet(HU3D_MODELID modelId, s16 staticF);
extern s32 MBPlayerStarGet(s32 playerNo);
extern s32 MBPlayerCoinGet(s32 playerNo);

/* Board save data lives in GwSystem.boardWork (0x1C, 0x20 bytes). Its layout depends on GwSystem.partyF:
 * party mode (partyF set) uses W04SAVEPARTY through lbl_1_bss_4C4, otherwise W04SAVESTORY through lbl_1_bss_4C0. */

/* One of the three party slots, size 0x4. */
typedef struct W04PartySlot_s {
    /* 0x0 */ u8 value;
    /* 0x1 */ u8 level : 3; /* W04SaveLevelSet/Get */
    /* 0x1 */ u8 flags : 5;
    /* 0x2 */ u16 count : 13; /* W04SaveCountSet/Get, capped at 999 */
    /* 0x2 */ u16 unk2 : 3;
} W04PARTYSLOT;

/* Party-mode board save, size 0x20. */
typedef struct W04SaveParty_s {
    /* 0x00 */ W04PARTYSLOT slot[3];
    /* 0x0C */ u8 byte[8]; /* W04SaveByteSet/Get */
    /* 0x14 */ s8 last; /* W04SaveLastSet/Get */
    /* 0x15 */ s8 last2; /* W04SaveLast2Set/Get */
    /* 0x16 */ u8 unk16[0x20 - 0x16];
} W04SAVEPARTY;

/* Non-party (story) board save, size 0x20. slot and byte are the same array here. */
typedef struct W04SaveStory_s {
    /* 0x00 */ u8 slot[8];
    /* 0x08 */ s8 level[8];
    /* 0x10 */ s8 last;
    /* 0x11 */ s8 last2;
    /* 0x12 */ u8 unk12[0x20 - 0x12];
} W04SAVESTORY;

/* Box hooked on a random space (fn_1_2A3C), size 0x34. One per save slot. */
typedef struct W04Box_s {
    /* 0x00 */ s16 modelId; /* "t_box_h" box model */
    /* 0x02 */ s16 hookModel; /* model attached to the box hook */
    /* 0x04 */ s16 markModel; /* 0xF4000F marker model, layer 3 */
    /* 0x06 */ s16 masuId; /* space picked from the save slot */
    /* 0x08 */ s16 masuId2; /* copy of masuId */
    /* 0x0A */ s16 angle; /* random 0..359 */
    /* 0x0C */ s16 hidden; /* 1 when the slot level is 0 */
    /* 0x0E */ u8 unk0E[2];
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ HuVecF masuPos;
    /* 0x28 */ HuVecF offset;
} W04BOX;

/* Board work (lbl_1_bss_A0): model ids and per-event object pointers, cleared in W04Create. */
typedef struct W04Work_s {
    /* 0x000 */ s16 modelId[3]; /* board models 0xF40004, 0xF40005 (layer 1), 0xF40007 */
    /* 0x006 */ u8 unk06[0x22 - 0x06];
    /* 0x022 */ s16 model22;
    /* 0x024 */ s16 hookParent; /* model that carries hookChild (set by fn_1_22F78/fn_1_23038) */
    /* 0x026 */ s16 hookChild; /* -1 when absent; killed by fn_1_23180 */
    /* 0x028 */ s16 tbl28[4];
    /* 0x030 */ W04BOX box[8]; /* fn_1_2A3C, one per save slot (8 in story mode, 3 in party) */
    /* 0x1D0 */ s16 modelTbl1D0[14];
    /* 0x1EC */ s16 modelTbl1EC[14];
    /* 0x208 */ s16 modelTbl208[14];
    /* 0x224 */ s16 model224;
    /* 0x226 */ s16 model226;
    /* 0x228 */ s16 model228;
    /* 0x22A */ s16 model22A;
    /* 0x22C */ s16 model22C;
    /* 0x22E */ s16 model22E;
    /* 0x230 */ s16 model230;
    /* 0x232 */ s16 model232;
    /* 0x234 */ s16 model234;
    /* 0x236 */ s16 model236;
    /* 0x238 */ s16 model238;
    /* 0x23A */ s16 model23A;
    /* 0x23C */ s16 model23C; /* fn_1_DAD4: player/space marker, -1 if none */
    /* 0x23E */ u8 unk23E[0x240 - 0x23E];
    /* 0x240 */ s32 unk240;
    /* 0x244 */ f32 unk244;
    /* 0x248 */ HuVecF targetPos[3][2]; /* target_h1l..h3r hook positions (fn_1_D80C) */
    /* 0x290 */ void *obj290; /* fn_1_F9B4 object work, cleared by fn_1_FE68 */
    /* 0x294 */ s16 tbl294[0x40 / 2];
    /* 0x2D4 */ s16 tbl2D4[4];
    /* 0x2DC */ void *obj2DC; /* fn_1_10360 object work, cleared by fn_1_106A0 */
    /* 0x2E0 */ s16 tbl2E0[2]; /* Hu3D hook models (fn_1_10990, fn_1_114E8) */
    /* 0x2E4 */ void *obj2E4; /* fn_1_11948 object work, cleared by fn_1_12130 */
    /* 0x2E8 */ s16 tbl2E8[4];
    /* 0x2F0 */ void *buf2F0[2];
    /* 0x2F8 */ s16 pathModel[2]; /* fn_1_12B68: one marker model, two when tagF */
    /* 0x2FC */ HuVecF pathPos; /* hook position taken from the board model */
    /* 0x308 */ HuVecF pathRot; /* y is the heading towards the flagged space */
    /* 0x314 */ HuVecF pathPosA;
    /* 0x320 */ HuVecF pathPosB;
    /* 0x32C */ OMOBJ *obj32C; /* fn_1_14CCC object work, cleared by fn_1_15D90 */
    /* 0x330 */ void *obj330;
    /* 0x334 */ void *obj334;
    /* 0x338 */ s32 unk338[2];
    /* 0x340 */ f32 unk340[2];
    /* 0x348 */ s16 unk348[4];
    /* 0x350 */ void *obj350; /* fn_1_16C48 object work, cleared by fn_1_17018 */
    /* 0x354 */ void *buf354[2];
    /* 0x35C */ s16 shuttle[3]; /* fn_1_17730: 0xF40026, 0xF40020, 0xF40021 (hook parent) */
    /* 0x362 */ s16 pump[2]; /* 0xF40022 x2, hooked on shuttle[2], motion per player in fn_1_179B8 */
    /* 0x366 */ s16 shuttleB[2]; /* 0xF40023, 0xF40024, placed at the base hook */
    /* 0x36A */ u8 unk36A[2];
    /* 0x36C */ HuVecF shuttlePos;
    /* 0x378 */ s16 coinCnt[2]; /* [0] coins, [1] stars */
    /* 0x37C */ void *obj37C; /* fn_1_1BB5C object work, cleared by fn_1_1C47C */
    /* 0x380 */ void *obj380;
    /* 0x384 */ void *buf384[2];
    /* 0x38C */ HuVecF hookOffset[2]; /* fn_1_1B9AC: added to the hook matrix position */
    /* 0x3A4 */ char hookName[2][0x10]; /* fn_1_1B9AC: Hu3D object names passed to Hu3DModelObjMtxGet */
    /* 0x3C4 */ s32 pushF[2]; /* fn_1_1B9AC: 1 while the player follows the hook */
    /* 0x3CC */ s16 sinkeiModel; /* "sinkei_h" hook model, animated by animId (fn_1_1D0BC) */
    /* 0x3CE */ s16 animId[0x12 / 2]; /* Hu3D animations created in fn_1_1D0BC */
    /* 0x3E0 */ ANIMDATA *sinkeiAnim;
    /* 0x3E4 */ s16 tbl3E4[0x0E / 2];
    /* 0x3F2 */ s16 tbl3F2[0x12 / 2]; /* per-slot anim numbers, set in fn_1_1F97C (1..8) */
    /* 0x404 */ s8 animOn[0x0C]; /* set by fn_1_1F1E8, cleared by fn_1_1F264 */
    /* 0x410 */ s32 unk410; /* set to 1 by fn_1_1D0BC */
    /* 0x414 */ OMOBJ *obj414; /* fn_1_1F578 object: plays the anim order table, cleared by itself */
    /* 0x418 */ void *buf418; /* fn_1_1FD68 alloc, freed by fn_1_20514 */
} W04WORK; /* size 0x41C */

/* W04WORK.buf384 entry (0x14 bytes), allocated by fn_1_1CBA0. */
typedef struct W04PlayerBuf_s {
    /* 0x00 */ s32 player; /* GwPlayer index */
    /* 0x04 */ s32 comDif; /* GwPlayer[player].comDif */
    /* 0x08 */ s32 phase; /* 0..3, see fn_1_1CC5C */
    /* 0x0C */ s32 timer;
    /* 0x10 */ s32 duration;
} W04PlayerBuf;

/* W04WORK.buf418 (0x60 bytes): ring of anim picks, filled by fn_1_1FD68 and walked by fn_1_20574. */
typedef struct W04PickEntry_s {
    /* 0x00 */ s16 key; /* anim pick index (the arg of fn_1_20574) */
    /* 0x02 */ s16 anmNo; /* W04WORK.tbl3F2[key] */
} W04PickEntry;

typedef struct W04PickBuf_s {
    /* 0x00 */ s32 player; /* GwPlayer index */
    /* 0x04 */ s32 comDif; /* GwPlayer[player].comDif */
    /* 0x08 */ s32 count; /* ring size: min(comDif * 2 + 3, 9) */
    /* 0x0C */ s32 head; /* next write slot */
    /* 0x10 */ s32 phase; /* state of fn_1_1FF84 (0..4) */
    /* 0x14 */ s32 timer; /* frames in the current phase */
    /* 0x18 */ s32 duration; /* timer limit for the current phase */
    /* 0x1C */ s32 pick; /* chosen slot (0..8), -1 at alloc */
    /* 0x20 */ s32 counter; /* phase 2 picks done */
    /* 0x24 */ s32 counterMax; /* phase 2 picks to make */
    /* 0x28 */ s16 slotAnm[9]; /* anim number per slot, -1 when free (set in fn_1_1FF84 phase 0) */
    /* 0x3A */ W04PickEntry entry[(0x60 - 0x3A) / 4];
} W04PickBuf;

/* .data objects (declared where used). */
extern s32 lbl_1_data_0[]; /* motion file table, terminated by -1 (0x14xxxx) */
extern s32 lbl_1_data_34[]; /* motion file table (0x11xxxx) */
extern void *lbl_1_data_50[]; /* MBCapsuleFuncSet(7) table: event, end, ... */
extern HuVecF lbl_1_data_70; /* map view camera pos */
extern HuVecF lbl_1_data_7C; /* map view camera rot */
extern HuVecF lbl_1_data_88; /* opening view rot */
extern HuVecF lbl_1_data_94; /* opening view pos */
extern char lbl_1_data_100[]; /* "%d" */
extern u32 lbl_1_data_E94[]; /* motion file table for the hook parent, terminated by -1 */
extern u32 lbl_1_data_EB4[]; /* four model data numbers (0xF4xxxx) */
extern u32 lbl_1_data_E50[4]; /* four values, one picked at random in fn_1_1FF84 phase 2 */

/* Save slot init entry (fn_1_21AC), size 0x8. */
typedef struct W04SpaceInit_s {
    /* 0x0 */ s32 level; /* slot level (3 bits in party mode) */
    /* 0x4 */ s32 count; /* party slot count, capped at 999 */
} W04SPACEINIT;
extern W04SPACEINIT lbl_1_data_A0[3]; /* party mode: level and count per slot */
extern W04SPACEINIT lbl_1_data_B8[8]; /* story mode: level per slot */
extern char lbl_1_data_1A0[]; /* "door_h1" */
extern char lbl_1_data_1A8[]; /* "door_h2" */
extern char lbl_1_data_200[]; /* "ryoukin_h" */
extern char *lbl_1_data_1C0[2]; /* "echa_h1", "echa_h2" */
extern char *lbl_1_data_1DC[2]; /* "echa_h1l", "echa_h2l" */
extern char *lbl_1_data_1F8[2]; /* "echa_h1r", "echa_h2r" */
extern HuVecF lbl_1_data_188[2]; /* start positions of the two rows of 7 models (fn_1_A0B0) */
extern char *lbl_1_data_274[3][2]; /* "target_h1l" .. "target_h3r" */
extern char lbl_1_data_28C[]; /* "gunman_h" */
extern char lbl_1_data_295[]; /* "camall_h" */
extern char lbl_1_data_29E[]; /* "camera_h1" */
extern char lbl_1_data_2A8[]; /* "camera_h" */
extern char lbl_1_data_2B1[]; /* "noko_h" */
extern char lbl_1_data_2B8[]; /* "itemhook_R" */
extern u32 lbl_1_data_224[]; /* motion file table for noko_h */
extern char lbl_1_data_950[]; /* hook name for fn_1_12B68 */
extern char lbl_1_data_BF0[]; /* "shuttle_h" */
extern char lbl_1_data_BFA[]; /* "pump_h_l" */
extern char lbl_1_data_C03[]; /* "pump_h_r" */
extern char lbl_1_data_D28[]; /* "sinkei_h" */
extern char *lbl_1_data_D04[9]; /* animation bitmap names */
extern char *lbl_1_data_D34[9]; /* same names, second copy */
extern HuVecF lbl_1_data_114; /* camera offset */
extern HuVecF lbl_1_data_120; /* camera rot for the Koopa scene */
extern HuVecF lbl_1_data_12C; /* camera rot for a given space */
extern int MBZtarObjCreate(void);
extern void MBZtarObjPosSetV(int objNo, const HuVecF *pos);
extern void MBZtarObjRotSet(int objNo, float x, float y, float z);
extern void MBZtarObjScaleSet(int objNo, float x, float y, float z);
extern void MBZtarObjKill(int objNo);
extern void MBCapsuleVecChase(float t, HuVecF *src, HuVecF *dst, HuVecF *out);
extern char lbl_1_data_F8[]; /* "t_box_h" */
extern char lbl_1_data_103[]; /* "itemhook_C" */
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern s8 HuPadSubStkY[4];
extern s32 fontcolor;
extern s16 print8(s16 x, s16 y, f32 scale, char *str, ...);
extern char lbl_1_data_800[]; /* "gun_h1" */
extern char lbl_1_data_807[]; /* "gun_h2" */
extern char lbl_1_data_90C[]; /* "GUN LAModule TEST MODE" */
extern char lbl_1_data_923[]; /* "ROT > X%3.3f Y%3.3f Z%3.3f" */
static u32 lbl_1_data_DC8[9] = {
    0x00160042, 0x00160043, 0x00160044, 0x00160045, 0x00160046, 0x00160047, 0x00160048, 0x00160049, 0x0016004A,
}; /* table read by fn_1_1F314 */

/* Koopa time event table entry, size 0x8 (lbl_1_bss_20 holds 16). */
typedef struct W04KoopaTime_s {
    /* 0x0 */ void (*func)(void);
    /* 0x4 */ s32 weight;
} W04KOOPATIME;

/* .bss, declared in reverse order. */
W04SAVEPARTY *lbl_1_bss_4C4; /* GwSystem.boardWork when partyF, else NULL */
W04SAVESTORY *lbl_1_bss_4C0; /* GwSystem.boardWork when not partyF, else NULL */
s32 lbl_1_bss_4BC; /* save slot count: 3 in party mode, 8 otherwise */
W04WORK lbl_1_bss_A0;
W04KOOPATIME lbl_1_bss_20[0x80 / sizeof(W04KOOPATIME)]; /* Koopa time event table (W04KoopaTimeInit) */
u8 lbl_1_bss_10[0x10];
u8 lbl_1_bss_0[0x10];

/* Prototypes, in address order. */
void ObjectSetup(void);
void W04Create(void);
void W04Kill(void);
void W04OpeningHelp(void);
void W04MainObjFunc(OMOBJ *obj);
int W04WalkPreHook(int playerNo, s16 masuId);
int W04WalkPostHook(int playerNo, s16 masuId);
int W04HatenaHook(int playerNo, s16 masuId);
int W04ComBranchChoose(int playerNo, int linkNum, s16 *links, BOOL flag);
void W04EarlyTurnHook(int playerNo);
void W04LateTurnHook(void);
void W04TeresaEndHook(void);
void W04LightSet(void);
void W04LightReset(void);
void W04ScrollCapsuleHook(BOOL enterF);
void W04PreTurnHook(void);
void W04SaveLastSet(s32 value);
s32 W04SaveLastGet(void);
void W04SaveLast2Set(s32 value);
s32 W04SaveLast2Get(void);
void W04SaveByteSet(int index, int value);
s32 W04SaveByteGet(int index);
void W04SaveSlotSet(int index, int value);
s32 W04SaveSlotGet(int index);
void W04SaveLevelSet(int index, int value);
s32 W04SaveLevelGet(int index);
void W04SaveCountSet(int index, int value);
s32 W04SaveCountGet(int index);
s32 W04SaveFreeTotal(void);
s32 W04SaveUsedCount(void);
s32 W04SaveUsedCount2(void);
void fn_1_1800(void);
void fn_1_21AC(void);
void fn_1_2A3C(void);
void fn_1_2CD0(void);
void fn_1_2E78(void);
void W04StarMasuFunc(void);
s16 W04PathToFlag1(int playerNo);
int W04CapsuleSelectComGet(void);
void W04OpeningStarHook(void);
BOOL W04BikkuriMasuHook(int masuId);
void fn_1_3E70(int playerNo, int a, int b);
void fn_1_44A8(int slot, int model, int flag);
void fn_1_472C(int playerNo, int a);
void fn_1_4DCC(int slot, int playerNo);
void fn_1_53D4(int slot, int playerNo);
void fn_1_5670(int playerNo, int a);
void fn_1_6294(int playerNo, int a);
void fn_1_6C88(int playerNo);
void fn_1_734C(int playerNo, int mode);
void fn_1_749C(s32 mode);
void W04KoopaTimeInit(void);
void W04KoopaTimeEvent0(void);
void W04KoopaTimeEvent1(void);
void W04KoopaTimeEvent2(void);
void W04KoopaTimeEvent(int type);
s32 fn_1_8538(int koopaMdl, int ufoMdl, int boxMdl);
void fn_1_8F78(int koopaMdl, int ufoMdl, int boxMdl);
void fn_1_97CC(int playerNo, int modelA, int modelB);
s32 fn_1_9D9C(int playerNo);
void fn_1_9FFC(int masuId, int time);
void fn_1_A0B0(void);
void fn_1_A48C(void);
void fn_1_A650(void);
void fn_1_A76C(int playerNo, int masuId);
void fn_1_AD60(void);
void fn_1_AE98(int playerNo, int masuId);
void fn_1_B42C(void);
void fn_1_B490(int playerNo, s16 masuId);
void fn_1_C994(int playerNo, int masuId);
void fn_1_D80C(void);
void fn_1_DAD4(int playerNo, int masuId);
void fn_1_DB38(void);
void fn_1_DC8C(int playerNo, int masuId);
void fn_1_F6C0(int modelId);
void fn_1_F748(OMOBJ *obj);
void fn_1_F9B4(void);
void fn_1_FB0C(OMOBJ *obj);
void fn_1_FE68(void);
void fn_1_FE8C(int a, int b, int c, int d);
s32 fn_1_10078(HuVecF *p0, HuVecF *p1, HuVecF *hitOut, HuVecF *rotOut, BOOL flag);
void fn_1_10360(void);
void fn_1_10400(OMOBJ *obj);
void fn_1_106A0(void);
s32 fn_1_106C4(s32 value, HuVecF *pos, HuVecF *vel);
void fn_1_10990(int index, int arg, HuVecF *start, HuVecF *end);
void fn_1_10BF0(HU3D_MODEL *model, Mtx mtx);
void fn_1_11440(int index);
void fn_1_114E8(int index, u32 value);
void fn_1_11550(s32 index, s32 modelId, HuVecF *rot);
void fn_1_11948(void);
void fn_1_11B34(OMOBJ *obj);
void fn_1_12130(void);
void fn_1_12154(int index, int playerNo, HuVecF *src, HuVecF *dst);
void fn_1_12344(int index, int playerNo, HuVecF *src, HuVecF *dst);
void fn_1_12444(int index, BOOL flag, int *out);
void fn_1_12508(int index);
void fn_1_12594(int index, int mode, int side, int cnt, int flip, int arg);
void fn_1_12B68(void);
void fn_1_12FF8(int playerNo, int masuId);
void fn_1_14CCC(void);
void fn_1_14E5C(OMOBJ *obj);
void fn_1_15D90(void);
void fn_1_15DB4(int a, int b, float c, HuVecF *vel, float e);
s32 fn_1_15FF0(void);
/* Effect item used by fn_1_14E5C (child of the object work at W04WORK.obj32C), size at least 0x38. */
typedef struct W04Fx16070_s {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ s32 modelId;
    /* 0x14 */ u8 unk14[0x2C - 0x14];
    /* 0x2C */ HuVecF pos;
} W04FX16070;

void fn_1_16070(W04FX16070 *fx);
void fn_1_160E8(HuVecF *pos);
void fn_1_165D4(HuVecF *pos);
void fn_1_16C48(void);
void fn_1_16E68(OMOBJ *obj);
void fn_1_17018(void);
void fn_1_1703C(int a);
void fn_1_170E4(int masuId);
void fn_1_17284(int a, int b);
void fn_1_17348(int a, int *out);
void fn_1_17418(int a);
void fn_1_174B0(int a, float b);
void fn_1_17730(void);
void fn_1_179B8(int playerNo, int masuId);
void fn_1_1B9AC(s32 playerNo, s32 arg1, s32 idx);
void fn_1_1BB5C(void);
void fn_1_1BC34(OMOBJ *obj);
void fn_1_1C47C(void);
void fn_1_1C4A0(s32 kind, HuVecF *pos);
void fn_1_1C6F0(HuVecF *pos);
void fn_1_1CBA0(s32 index, s32 player);
void fn_1_1CC5C(s32 index, s32 player, s32 *arg2);
void fn_1_1D024(s32 index);
void fn_1_1D0BC(void);
void fn_1_1D1E0(int playerNo, int masuId);
void fn_1_1F198(int index, int animNo);
void fn_1_1F1E8(int index);
void fn_1_1F264(int index);
int fn_1_1F2CC(int base, int count);
void fn_1_1F2D8(s32 value, s32 *mod, s32 *div);
u32 fn_1_1F314(int index);
void fn_1_1F340(void);
void fn_1_1F4E4(void);
void fn_1_1F578(OMOBJ *obj);
void fn_1_1F674(void);
void fn_1_1F708(OMOBJ *obj);
void fn_1_1F810(s32 index);
void fn_1_1F8BC(OMOBJ *obj);
void fn_1_1F97C(s32 mode);
void fn_1_1FBEC(OMOBJ *obj);
void fn_1_1FD68(s32 player);
void fn_1_1FF84(s32 arg0, s32 arg1, s32 arg2, s32 *arg3, s32 *arg4);
void fn_1_20514(void);
void fn_1_20574(int a);
void fn_1_2070C(void);
void W04CapsuleEvent(void);
void W04CapsuleEventEnd(void);
s32 fn_1_224E8(s32 modelA, s32 modelB, s32 modelC, char *nameB, char *nameC);
void fn_1_225F8(s32 index, HuVecF *pos0, HuVecF *pos1, HuVecF *pos2);
void fn_1_226E4(int modelId, u32 value);
void fn_1_2271C(int modelId);
void fn_1_22748(HU3D_MODEL *model, Mtx *mtx);
OMOBJ *fn_1_22AF0(s32 modelId, s32 model4, s32 masuId, f32 scaleStart, HuVecF *offset, s16 *finish);
void fn_1_22C3C(OMOBJ *obj);
void fn_1_22F78(void);
s32 fn_1_23038(int a, int b);
void fn_1_23180(void);
s32 fn_1_231DC(int async);
s32 fn_1_232E4(int async);
/* Shooting gallery script entry (lbl_1_data_2C4, 19 per table), size 0x14. */
typedef struct W04ShootEntry_s {
    /* 0x00 */ s32 delay; /* frames after the previous entry; < 0 ends the table */
    /* 0x04 */ s32 target; /* < 0: no target */
    /* 0x08 */ s32 side;
    /* 0x0C */ float speed;
    /* 0x10 */ s32 flip;
} W04SHOOTENTRY;

extern W04SHOOTENTRY lbl_1_data_2C4[3][19];
extern float lbl_1_data_738[2];
extern u32 lbl_1_data_740[12];
extern HuVecF lbl_1_data_770[12];
extern char lbl_1_data_800[];
extern char lbl_1_data_807[];
int MBShopVoicePlay(int type, int no);
BOOL MBPadBtnADownOther(int no);
void MBCoinAddAllProcExec(int type, int *addNum, int *sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF);
void MBCapsulePlayerLosePlay(int playerNo, int teamF, int motLoadF);
void MBCapsulePlayerMotionSet(int playerNo, int time, int motNo, int nextMotNo, u32 attr, int unk1C, BOOL shiftF, u32 nextAttr);
int MBPlayerMotionKill(int playerNo, int motNo);
BOOL MBPlayerPlayerCheck(int playerNo);
extern MBMODELID MBPlayerModelGet(int playerNo);
extern float MBCapsuleAngleSumLerp(float t, float a, float b);
void MBPlayerRotSet(int playerNo, float x, float y, float z);
int MBPlayerMotionCreate(int playerNo, int dataNum);
void MBCameraModelViewSet(MBMODELID modelId, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime);

/* Shooting gallery space (flag 0x80000000): play the gallery for coins, or skip it. */
extern void MBMasuPosGet(s16 masuId, HuVecF *pos);

void fn_1_DC8C(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 linkId;
    s32 win;
    s32 arg = 0;
    s32 skipF = FALSE;
    int btn;
    s32 player[2];
    s32 gun[2];
    s32 state[2];
    s32 stand[2];
    float unused[2];
    HuVecF playerPos;
    HuVecF masuPos;
    HuVecF linkPos;
    HuVecF rot;
    HuVecF diff;
    HuVecF hostPos;
    HuVecF dst;
    HuVecF src;
    HuVecF standPos[2];
    HuVecF savedPos[2];
    s32 mot[2][4];
    int coins[8];
    Mtx mtx;
    HuVecF seg[2][2];
    W04SHOOTENTRY *entry;
    s32 num;
    s32 i;
    s32 choice;
    s32 timer;
    s32 gmes;
    s32 cnt;
    s32 total;
    s32 host;
    float angle;
    float a;
    float f;

    player[0] = playerNo;
    if ((player[1] = MBPlayerOtherGet(player[0])) >= 0) {
        num = 2;
        MBPlayerStopWait(playerNo);
    } else {
        num = 1;
    }
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(player[i], &savedPos[i]);
        mot[i][0] = -1;
        mot[i][1] = -1;
        mot[i][2] = -1;
        mot[i][3] = -1;
        gun[i] = -1;
        stand[i] = -1;
    }
    if (player[1] >= 0) {
        if ((GwPlayer[player[0]].comF && !GwPlayer[player[1]].comF) || (!GwPlayer[player[0]].comF && GwPlayer[player[1]].comF)) {
            arg = 0;
        }
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBMasuPosGet((s16)masuId, &masuPos);
    linkId = MBMasuMoveFlagFindLink((s16)masuId, 0x2000);
    MBMasuPosGet(linkId, &linkPos);
    PSVECSubtract(&linkPos, &masuPos, &diff);
    angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerRotateStart(playerNo, 180, 15);
    if (num > 1) {
        MBPlayerRotateStart(player[1], 180, 15);
    }
    MBCameraViewSet(playerNo, 1);
    MBCameraMotionWait();
    host = fn_1_23038(1, 0);
    MBMotionSet(host, 2, 0x40000001);
    MBMotionSpeedSet(host, 3.0f);
    dst = linkPos;
    src.x = 1200.0f + dst.x;
    src.y = dst.y;
    src.z = dst.z - 150.0f;
    MBModelRotSet(host, 0.0f, -87.0f, 0.0f);
    MBMotionSpeedSet(work->hookChild, 0.0f);
    MBMotionTimeSet(work->hookChild, 0.0f);
    for (i = 1; (u32)i <= 60; i++) {
        f = i / 60.0f;
        MBCapsuleVecChase(f, &src, &dst, &hostPos);
        MBModelPosSetV(host, &hostPos);
        if (i % 10 == 0) {
            MBShopVoicePlayPos(-1, 4, &hostPos);
        }
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 18; i++) {
        f = i / 18.0f;
        MBModelRotSet(host, 0.0f, MBCapsuleAngleSumLerp(f, -87.0f, 0.0f), 0.0f);
        HuPrcVSleep();
    }
    do {
        MBShopVoicePlay(-1, 1);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreateChoice(2, lbl_1_data_740[GwPlayer[playerNo].charNo], 0xB, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceLeftSet();
        }
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        choice = MBTopWinChoiceGet();
        if (choice == 2) {
            MBScrollExec(playerNo, FALSE);
        }
    } while (choice == 2);
    if (choice != 0 || choice == -1) {
        MBShopVoicePlay(-1, 2);
        MBWinCreate(1, 0x160068, 0xB);
        MBTopWinWait();
    } else {
        MBWipeDissolveFadeOut();
        if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
            skipF = TRUE;
            if (!GWTeamFGet()) {
                work->tbl2E8[0] = GwPlayer[player[0]].comDif * 3 + MBRandMod(6);
                work->tbl2E8[1] = 0;
            } else {
                work->tbl2E8[0] = GwPlayer[player[0]].comDif * 2 + MBRandMod(2);
                work->tbl2E8[1] = GwPlayer[player[0]].comDif * 2 + MBRandMod(1);
            }
            if ((float)((3 - GwPlayer[player[0]].comDif) * 20) > 100.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000))) {
                work->tbl2E8[2] = 1;
            } else {
                work->tbl2E8[2] = 0;
            }
        }
        MBStatusDispSetAll(FALSE);
        fn_1_F9B4();
        fn_1_10360();
        fn_1_11948();
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != player[0] && i != player[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        rot.x = -13.0f;
        rot.y = 180.0f + angle;
        rot.z = 0.0f;
        diff.x = diff.z = 0.0f;
        diff.y = 200.0f;
        MBCameraMasuViewSet(linkId, &rot, &diff, 1300.0f, -1.0f, -1);
        MBCameraMotionWait();
        for (i = 0; i < num; i++) {
            a = angle + lbl_1_data_738[i];
            if (num == 1) {
                standPos[i] = linkPos;
            } else {
                standPos[i].x = linkPos.x + 100.0 * sin(M_PI * a / 180.0);
                standPos[i].y = linkPos.y;
                standPos[i].z = linkPos.z + 100.0 * cos(M_PI * a / 180.0);
            }
            MBPlayerPosFixSnapSet(player[i], FALSE);
            MBPlayerPosSetV(player[i], &standPos[i]);
            MBPlayerRotSet(player[i], 0.0f, angle, 0.0f);
            mot[i][0] = MBPlayerMotionCreate(player[i], 0xAA00AE);
            mot[i][1] = MBPlayerMotionCreate(player[i], 0xAA0024);
            mot[i][2] = MBPlayerMotionCreate(player[i], 0xAA0023);
            mot[i][3] = MBPlayerMotionCreate(player[i], 0xAA0025);
            MBPlayerMotionSet(player[i], mot[i][3], 0x40000001);
            if (GwPlayer[player[i]].charNo == 7 || GwPlayer[player[i]].charNo == 9) {
                stand[i] = MBModelDvdFileCreate(0xF4001D, NULL, TRUE);
                MBModelPosSetV(stand[i], &standPos[i]);
                standPos[i].y += 40.0f;
                MBPlayerPosSetV(player[i], &standPos[i]);
            }
            gun[i] = MBModelDvdFileCreate(0xF40013, NULL, TRUE);
            PSMTXIdentity(mtx);
            rot = lbl_1_data_770[GwPlayer[player[i]].charNo];
            mtxRot(mtx, rot.x, rot.y, rot.z);
            MBModelMtxSet(gun[i], mtx);
            Hu3DMotionCalc(MBModelIDGet(gun[i]));
            Hu3DModelObjMtxGet(MBModelIDGet(gun[i]), lbl_1_data_800, mtx);
            seg[i][0].x = mtx[0][3];
            seg[i][0].y = mtx[1][3];
            seg[i][0].z = mtx[2][3];
            Hu3DModelObjMtxGet(MBModelIDGet(gun[i]), lbl_1_data_807, mtx);
            seg[i][1].x = mtx[0][3];
            seg[i][1].y = mtx[1][3];
            seg[i][1].z = mtx[2][3];
            MBModelHookSet(MBPlayerModelGet(player[i]), CharModelItemHookGet(GwPlayer[player[i]].charNo, 0x10, 0), gun[i]);
            fn_1_10990(i, player[i], &seg[i][0], &seg[i][1]);
            fn_1_114E8(i, 0);
            fn_1_12344(i, player[i], &seg[i][0], &seg[i][1]);
        }
        hostPos.x = 300.0f + linkPos.x;
        hostPos.y = linkPos.y;
        hostPos.z = linkPos.z;
        MBModelPosSetV(host, &hostPos);
        MBModelRotSet(host, 0.0f, -45.0f, 0.0f);
        if (!skipF) {
            MBWipeDissolveFadeIn();
            MBShopVoicePlay(-1, 1);
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x160069, 0xB);
            MBTopWinWait();
            MBShopVoicePlay(-1, 1);
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x16006A, 0xB);
            MBTopWinWait();
            fn_1_F6C0(host);
            for (i = 0; i < num; i++) {
                MBCapsulePlayerMotionSet(player[i], 0, mot[i][2], mot[i][0], 0, 0x40000001, TRUE, TRUE);
            }
            HuPrcSleep(18);
            timer = 600;
            cnt = 0;
            work->tbl2E8[0] = work->tbl2E8[1] = 0;
            work->tbl2E8[2] = 0;
            entry = lbl_1_data_2C4[MBRandMod(3)];
            for (i = 0; i < num; i++) {
                unused[i] = 0.0f;
                state[i] = 0;
            }
            MBMotionShiftSet(work->model23A, 2, 0.0f, 8.0f, 0x40000001);
            work->unk240 = 1;
            work->unk244 = 270.0f;
            win = MBWinCreateHelp(0x160072);
            MBWinPadStkInsertMesSet(win, 3, 0);
            gmes = GMesCreate(1, timer / 60, -1, -1);
            HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
            do {
                if (entry->delay >= 0) {
                    if (++cnt >= entry->delay) {
                        if (entry->target >= 0) {
                            fn_1_FE8C(entry->target, entry->side, (s32)(240.0f * (1.0f / entry->speed)), entry->flip);
                        }
                        for (i = 0; i < num; i++) {
                            if (GwPlayer[player[i]].comF) {
                                fn_1_12594(i, entry->target, entry->side, (s32)(240.0f * (1.0f / entry->speed)), entry->flip, arg);
                            }
                        }
                        cnt = 0;
                        entry++;
                    }
                }
                for (i = 0; i < num; i++) {
                    if (!GwPlayer[player[i]].comF) {
                        btn = MBPadBtnADownOther(player[i]);
                    } else {
                        btn = 0;
                        fn_1_12444(i, state[i] == 0 ? TRUE : FALSE, &btn);
                    }
                    switch (state[i]) {
                    case 0:
                        if (btn) {
                            MBAudFXPlay(0x4B4);
                            fn_1_12154(i, player[i], &seg[i][0], &seg[i][1]);
                            MBPlayerMotionSet(player[i], mot[i][1], 0);
                            MBPlayerMotionSpeedSet(player[i], 6.0f);
                            state[i]++;
                        }
                        break;
                    case 1:
                        if (MBPlayerMotionEndCheck(player[i])) {
                            MBPlayerMotionShiftSet(player[i], mot[i][0], 0.0f, 8.0f, 0x40000001);
                            state[i] = 0;
                        }
                        break;
                    }
                }
                GMesDispSet(gmes, 1, (--timer + 59) / 60);
                HuPrcVSleep();
            } while (timer > 0 && work->tbl2E8[2] == 0);
            MBWinKill(win);
            GMesDispSet(gmes, 2, -1);
            for (i = 0; i < num; i++) {
                fn_1_114E8(i, 0);
            }
            MBShopVoicePlay(-1, 1);
            if (work->tbl2E8[2] == 0) {
                MBWinCreate(1, 0x16006B, 0xB);
            } else {
                MBWinCreate(1, 0x16006C, 0xB);
            }
            MBTopWinWait();
            MBWipeDissolveFadeOut();
        }
        MBMotionShiftSet(work->model23A, 1, 0.0f, 8.0f, 0x40000001);
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        work->unk240 = 0;
        MBStatusDispSetAll(TRUE);
        for (i = 0; i < num; i++) {
            MBPlayerRotSet(player[i], 0.0f, 180.0f + angle, 0.0f);
            MBPlayerMotionSet(player[i], 1, 0x40000001);
            if (gun[i] != -1) {
                MBModelHookReset(MBPlayerModelGet(player[i]));
                MBModelKill(gun[i]);
                fn_1_11440(i);
            }
            fn_1_12508(i);
        }
        MBModelPosSetV(host, &hostPos);
        MBModelRotSet(host, 0.0f, -45.0f, 0.0f);
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        MBWipeDissolveFadeIn();
        if (work->tbl2E8[2] != 0) {
            work->tbl2E8[0] = work->tbl2E8[1] = 0;
        }
        total = work->tbl2E8[0] + work->tbl2E8[1];
        if (total > 0) {
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            if (total >= 15) {
                MBShopVoicePlay(-1, 0);
                MBWinCreate(1, 0x16006D, 0xB);
            } else if (total >= 10) {
                MBShopVoicePlay(-1, 1);
                MBWinCreate(1, 0x16006E, 0xB);
            } else if (total >= 7) {
                MBShopVoicePlay(-1, 1);
                MBWinCreate(1, 0x16006F, 0xB);
            } else {
                MBShopVoicePlay(-1, 2);
                MBWinCreate(1, 0x160070, 0xB);
            }
            MBTopWinWait();
            MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
            for (i = 0; i < MBPlayerNum; i++) {
                coins[i] = 0;
            }
            for (i = 0; i < num; i++) {
                coins[player[i]] = work->tbl2E8[i];
            }
            MBCoinAddAllProcExec(0, coins, coins, TRUE, FALSE, TRUE, TRUE);
            MBCapsulePlayerWinPlay(player[0], 1, 0);
        } else {
            MBShopVoicePlay(-1, 2);
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x160071, 0xB);
            MBTopWinWait();
            MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
            MBCapsulePlayerLosePlay(player[0], 1, 0);
        }
        fn_1_FE68();
        fn_1_106A0();
        fn_1_12130();
    }
    MBWipeDissolveFadeOut();
    fn_1_23180();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    for (i = 0; i < num; i++) {
        MBPlayerPosSetV(player[i], &savedPos[i]);
        MBPlayerRotSet(player[i], 0.0f, 0.0f, 0.0f);
        MBPlayerPosFixSnapSet(player[i], TRUE);
        MBPlayerMotionSet(player[i], 1, 0x40000001);
        if (mot[i][0] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][0]);
        }
        if (mot[i][1] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][1]);
        }
        if (mot[i][2] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][2]);
        }
        if (mot[i][3] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][3]);
        }
        if (stand[i] != -1) {
            MBModelKill(stand[i]);
            stand[i] = -1;
        }
    }
    MBCameraViewWarp(playerNo, 2);
    MBCameraMotionWait();
    MBWalkNumDispSet(playerNo, TRUE);
    MBWipeDissolveFadeIn();
}

void fn_1_F6C0(int modelId)
{
    OMOBJ *obj;
    s32 *p;
    s32 *mem;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_F748);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, 4, 0x10000000);
    obj->data = mem;
    p = mem;
    *p = modelId;
}

void fn_1_F748(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 *model = obj->data;
    HuVecF pos;

    if (MBKillCheck() || obj->work[3] != 0) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (obj->work[2]) {
        case 0:
            MBMotionSet(*model, 5, 0);
            MBMotionSpeedSet(*model, 2.0f);
            obj->work[1] = 0;
            obj->work[2]++;
            break;
        case 1:
            if (MBMotionEndCheck(*model)) {
                MBAudFXPlay(0x4B7);
                MBMotionSpeedSet(work->hookChild, 1.0f);
                obj->work[1] = 0;
                obj->work[2]++;
            }
            break;
        case 2:
            if (MBMotionEndCheck(work->hookChild)) {
                MBMotionShiftSet(*model, 2, 0.0f, 8.0f, 0x40000001);
                obj->work[1] = 0;
                obj->work[2]++;
            }
            break;
        case 3:
            MBModelPosGet(*model, &pos);
            pos.x += 10.0f;
            pos.z += 10.0f;
            MBModelPosSetV(*model, &pos);
            MBModelRotSet(*model, 0.0f, 45.0f, 0.0f);
            if (obj->work[1] % 10 == 0) {
                MBShopVoicePlayPos(-1, 4, &pos);
            }
            if (++obj->work[1] >= 120) {
                obj->work[1] = 0;
                obj->work[2]++;
            }
            break;
        default:
            obj->work[3] = 1;
            break;
    }
}

s32 fn_1_233FC(Vec *p0, Vec *p1, Vec *tri, Vec *out);

/* Bodies of ObjectSetup and the small functions. */

void ObjectSetup(void)
{
    MBObjectSetup(3, W04Create, W04Kill);
}

void W04Kill(void)
{
}

void W04MainObjFunc(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    fn_1_DB38();
    fn_1_2E78();
    fn_1_A48C();
    if (work->obj414 == NULL && work->unk410 != 0) {
        switch (obj->work[1]) {
        case 0:
            if (++obj->work[2] >= 60) {
                obj->work[1]++;
                obj->work[2] = 0;
            }
            break;
        case 1:
            fn_1_1F97C(0);
            if (100.0f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f) < 50.0f) {
                obj->work[1]++;
            } else {
                obj->work[1] = 0;
            }
            obj->work[2] = 0;
            break;
        case 2:
            if (++obj->work[2] >= 60) {
                obj->work[1]++;
                obj->work[2] = 0;
            }
            break;
        case 3:
            fn_1_1F97C(1);
            obj->work[1] = 0;
            obj->work[2] = 0;
            break;
        }
    }
}

extern s32 MBSaveNewF;

void W04Create(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 boardNo;
    s32 party;
    s32 p2;
    s32 p3;
    s32 p4;
    volatile s32 boardNoVol;

    boardNo = GwSystem.boardNo;
    boardNoVol = boardNo;
    HuAudSndGrpSetSet(0x1A);
    party = GwSystem.partyF;
    if (party) {
        lbl_1_bss_4C4 = (W04SAVEPARTY *)GwSystem.boardWork;
        lbl_1_bss_4C0 = NULL;
    } else {
        lbl_1_bss_4C0 = (W04SAVESTORY *)GwSystem.boardWork;
        lbl_1_bss_4C4 = NULL;
    }
    p2 = GwSystem.partyF;
    if (p2) {
        MBMasuInit(0xF40000);
    } else {
        MBMasuInit(0xF40001);
    }
    memset(work, 0, sizeof(W04WORK));
    work->modelId[0] = MBModelCreate(0xF40004, NULL, FALSE);
    MBModelAttrSet(work->modelId[0], 0x40000001);
    work->modelId[1] = MBModelCreate(0xF40005, NULL, FALSE);
    MBModelLayerSet(work->modelId[1], 1);
    work->modelId[2] = MBModelCreate(0xF40007, NULL, FALSE);
    MBModelAttrSet(work->modelId[2], 0x40000001);
    work->model22 = MBModelCreate(0xF40006, NULL, FALSE);
    MBModelAttrSet(work->modelId[0], 0x40000001);
    MBScrollInit(0xF40002);
    MBCapsuleColCreate(0xF40003);
    MBLightHookSet(W04LightSet, W04LightReset);
    p3 = GwSystem.partyF;
    if (p3) {
        lbl_1_bss_4BC = 3;
    } else {
        lbl_1_bss_4BC = 8;
    }
    if (MBSaveNewF != 0) {
        fn_1_1800();
    }
    fn_1_2A3C();
    MBPlayerEarlyTurnHookSet((MBHOOK)W04EarlyTurnHook);
    MBPlayerLateTurnHookSet((MBHOOK)W04LateTurnHook);
    p4 = GwSystem.partyF;
    if (p4 == 0) {
        MBTeresaEndHookSet(W04TeresaEndHook);
    }
    MBOpeningHelpHookSet(W04OpeningHelp);
    MBCapsuleSelectComGetHookSet((void (*)(void))W04CapsuleSelectComGet);
    MBOpeningStarHookSet(W04OpeningStarHook);
    MBOpeningViewSet(&lbl_1_data_88, &lbl_1_data_94, 17339.0f);
    MBOpeningNearFarSet(10.0f, 35000.0f);
    MBShopInit(0xF40030);
    MBShopBackObjCreate(0xF40031, -1, -1, TRUE);
    MBCapsuleFuncSet(7, lbl_1_data_50);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)W04WalkPostHook);
    MBMasuWalkPreHookSet((MASUEVENTHOOK)W04WalkPreHook);
    MBBranchComChoiceHookSet((int (*)(int, int, s16 *))W04ComBranchChoose);
    MBMasuHatenaHookSet((MASUEVENTHOOK)W04HatenaHook);
    MBStarMasuFuncSet(W04StarMasuFunc);
    MBScrollBeginHookSet(0);
    MBBikkuriMasuHookSet((BOOL (*)(int))W04BikkuriMasuHook);
    MBPreTurnHookSet((MBHOOK)W04PreTurnHook);
    MBMapViewCameraSet(&lbl_1_data_7C, &lbl_1_data_70, 33275.0f);
    MBScrollCapsuleHookSet((void (*)(BOOL))W04ScrollCapsuleHook);
    omAddObjEx(MBObjMan, 0x200C, 0, 0, -1, W04MainObjFunc);
    fn_1_22F78();
    fn_1_A650();
    fn_1_AD60();
    fn_1_A0B0();
    fn_1_D80C();
    fn_1_12B68();
    fn_1_17730();
    fn_1_1D0BC();
    MBBranchFlagSet(0x30002000);
    HuDataDirClose(0xF40000);
}

int W04WalkPreHook(int playerNo, s16 masuId)
{
    if (MBPlayerMoveFlagCheck2(playerNo)) {
        return 0;
    }
    fn_1_DAD4(playerNo, masuId);
    return 0;
}

#define W04_WALK_ENTER()                                      \
    do {                                                      \
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 4.0f, 0x40000001); \
        MBTamagoEnableSet(FALSE);                             \
    } while (0)

int W04WalkPostHook(int playerNo, s16 masuId)
{
    s32 flag;

    if (MBPlayerMoveFlagCheck2(playerNo)) {
        return 0;
    }
    flag = MBMasuFlagGet(masuId);
    if (flag & 0x2800000) {
        W04_WALK_ENTER();
        fn_1_A76C(playerNo, (s16)masuId);
        MBTamagoEnableSet(TRUE);
        return 1;
    }
    if (flag & 0x4000) {
        W04_WALK_ENTER();
        fn_1_AE98(playerNo, (s16)masuId);
        MBTamagoEnableSet(TRUE);
    } else if (flag & 0x4000000) {
        W04_WALK_ENTER();
        fn_1_12FF8(playerNo, (s16)masuId);
        MBTamagoEnableSet(TRUE);
    } else if (flag & 0x80000000) {
        W04_WALK_ENTER();
        fn_1_DC8C(playerNo, (s16)masuId);
        MBTamagoEnableSet(TRUE);
    } else if (flag & 1) {
        W04_WALK_ENTER();
        MBWalkNumDispSet(playerNo, FALSE);
        W04StarMasuFunc();
        MBTamagoEnableSet(TRUE);
        MBWalkNumDispSet(playerNo, TRUE);
        return 1;
    }
    HuDataDirClose(0xF40000);
    return 0;
}

extern float MBCapsuleAngleSumLerp(float t, float a, float b);
void MBPlayerRotSet(int playerNo, float x, float y, float z);
int MBPlayerMotionCreate(int playerNo, int dataNum);
void MBCameraModelViewSet(MBMODELID modelId, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime);

void fn_1_DB38(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF rot;
    HuVecF modelPos;
    HuVecF playerPos;
    HuVecF d;
    f32 angle;

    if (work->model23C < 0) {
        angle = 0.0f;
    } else {
        MBModelPosGet(work->model238, &modelPos);
        MBPlayerPosGet(work->model23C, &playerPos);
        PSVECSubtract(&playerPos, &modelPos, &d);
        angle = 180.0 * (atan2(d.x, d.z) / M_PI);
    }
    if (work->unk240 != 0) {
        angle = angle + (22.0 + 22.0 * sin(M_PI * (work->unk244 += 0.75f) / 180.0));
    }
    MBModelRotGet(work->model238, &rot);
    rot.y = MBCapsuleAngleSumLerp(0.1f, rot.y, angle);
    MBModelRotSetV(work->model238, &rot);
}

void fn_1_2E78(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box;
    HuVecF modelPos;
    HuVecF scale;
    HuVecF rot;
    HuVecF masuPos;
    f32 dy;
    f32 one;
    s32 i;

    box = work->box;
    for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
        if (box->hidden == 0) {
            MBMasuPosGet(box->masuId2, &box->masuPos);
            box->pos = box->masuPos;
            box->pos.y = box->pos.y + (300.0 + 10.0 * sin(M_PI * box->angle / 180.0));
            box->pos.z += -100.0f;
            box->angle += 2;
            PSVECAdd(&box->pos, &box->offset, &box->pos);
            MBModelPosSetV(box->modelId, &box->pos);
            MBModelDispSet(box->modelId, TRUE);
        }
        MBModelDispSet(box->markModel, MBModelDispGet(box->modelId));
        if (MBModelDispGet(box->markModel)) {
            MBModelPosGet(box->modelId, &modelPos);
            MBModelRotGet(box->modelId, &rot);
            MBModelScaleGet(box->modelId, &scale);
            MBMasuPosGet(box->masuId2, &masuPos);
            dy = modelPos.y - masuPos.y;
            one = 1.0f;
            modelPos.x = masuPos.x;
            modelPos.y = 10.0f + masuPos.y;
            modelPos.z = masuPos.z;
            scale.x = 1.5f * one;
            scale.z = 1.5f * one;
            scale.y = 1.0f;
            rot.x = rot.y = rot.z = 0.0f;
            MBModelPosSetV(box->markModel, &modelPos);
            MBModelRotSetV(box->markModel, &rot);
            MBModelScaleSetV(box->markModel, &scale);
        }
    }
}

void fn_1_A48C(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF pos;
    HuVecF mpos;
    HuVecF d;
    s32 i;

    if (work->model224 != -1) {
        MBPlayerPosGet(work->model224, &pos);
    } else {
        pos.x = pos.y = pos.z = 0.0f;
    }
    for (i = 0; i < 14; i++) {
        MBModelPosGet(work->modelTbl1D0[i], &mpos);
        PSVECSubtract(&pos, &mpos, &d);
        d.y = 0.0f;
        if (PSVECMag(&d) < 100.0f) {
            MBMotionTimeSet(work->modelTbl1D0[i], MBMotionMaxTimeGet(work->modelTbl1D0[i]));
            MBModelDispSet(work->modelTbl1D0[i], TRUE);
            MBModelDispSet(work->modelTbl1EC[i], FALSE);
            work->modelTbl208[i] = (s16)MBMotionMaxTimeGet(work->modelTbl1D0[i]);
        } else {
            if (MBModelDispGet(work->modelTbl1D0[i])) {
                MBMotionSpeedSet(work->modelTbl1D0[i], -1.0f);
                if (MBMotionTimeGet(work->modelTbl1D0[i]) <= 0.0f) {
                    MBModelDispSet(work->modelTbl1D0[i], FALSE);
                    MBModelDispSet(work->modelTbl1EC[i], TRUE);
                }
            }
        }
    }
}

int W04HatenaHook(int playerNo, s16 masuId)
{
    u32 flag;
    s32 party;

    flag = MBMasuFlagGet(masuId);
    if (flag & 0x8000) {
        party = GwSystem.partyF;
        if (party) {
            fn_1_B490(playerNo, (s16)masuId);
        } else {
            fn_1_C994(playerNo, (s16)masuId);
        }
    } else if (flag & 0x08000000) {
        fn_1_1D1E0(playerNo, (s16)masuId);
    } else if (flag & 0x40000000) {
        fn_1_179B8(playerNo, (s16)masuId);
    }
    HuDataDirClose(0xF40000);
    return 1;
}

int W04ComBranchChoose(int playerNo, int linkNum, s16 *links, BOOL flag)
{
    s32 dist[24];
    s32 best;
    s32 bestIdx;
    s32 threshold;
    s32 i;

    for (i = 0; i < linkNum; i++) {
        dist[i] = MBMasuFlagSearch(links[i], 1);
    }
    bestIdx = 0;
    if (flag) {
        best = 999;
        bestIdx = 0;
        for (i = 0; i < linkNum; i++) {
            if (best > dist[i]) {
                best = dist[i];
                bestIdx = i;
            }
        }
    } else {
        switch (GwPlayer[playerNo].comDif) {
            case 0:
                threshold = 30;
                break;
            case 1:
                threshold = 20;
                break;
            case 2:
                threshold = 10;
                break;
            case 3:
                threshold = 5;
                break;
        }
        best = 999;
        bestIdx = 0;
        for (i = 0; i < linkNum; i++) {
            if (best > dist[i]) {
                best = dist[i];
                bestIdx = i;
            }
        }
    }
    return bestIdx;
}

void W04LateTurnHook(void)
{
}

void W04LightSet(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    W04KoopaTimeInit();
    Hu3DModelLightInfoSet(MBModelIDGet(work->modelId[0]), 1);
}

void W04LightReset(void)
{
}

void W04ScrollCapsuleHook(BOOL enterF)
{
    s32 i;

    if (enterF != 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            if (MBMasuFlagGet(i) & 1) {
                MBMapViewSprAdd(7, i);
            }
        }
    }
}

void W04PreTurnHook(void)
{
    W04KoopaTimeInit();
}

static inline BOOL W04PartyFGet(void)
{
    BOOL party = GwSystem.partyF;

    return party;
}

void W04SaveLastSet(s32 value)
{
    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4C4->last = value;
    } else {
        lbl_1_bss_4C0->last = value;
    }
}

s32 W04SaveLastGet(void)
{
    if (GWPartyGet() != FALSE) {
        return lbl_1_bss_4C4->last;
    }
    return lbl_1_bss_4C0->last;
}

void W04SaveLast2Set(s32 value)
{
    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4C4->last2 = value;
    } else {
        lbl_1_bss_4C0->last2 = value;
    }
}

s32 W04SaveLast2Get(void)
{
    if (GWPartyGet() != FALSE) {
        return lbl_1_bss_4C4->last2;
    }
    return lbl_1_bss_4C0->last2;
}

void W04SaveByteSet(int index, int value)
{
    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4C4->byte[index] = value;
    } else {
        lbl_1_bss_4C0->slot[index] = value;
    }
}

s32 W04SaveByteGet(int index)
{
    if (GWPartyGet() != FALSE) {
        return lbl_1_bss_4C4->byte[index];
    }
    return lbl_1_bss_4C0->slot[index];
}

void W04SaveSlotSet(int index, int value)
{
    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4C4->slot[index].value = value;
    } else {
        lbl_1_bss_4C0->slot[index] = value;
    }
}

s32 W04SaveSlotGet(int index)
{
    if (GWPartyGet() != FALSE) {
        return lbl_1_bss_4C4->slot[index].value;
    }
    return lbl_1_bss_4C0->slot[index];
}

void W04SaveLevelSet(int index, int value)
{
    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4C4->slot[index].level = value;
    } else {
        lbl_1_bss_4C0->level[index] = value;
    }
}

s32 W04SaveLevelGet(int index)
{
    if (GWPartyGet() != FALSE) {
        return lbl_1_bss_4C4->slot[index].level;
    }
    return lbl_1_bss_4C0->level[index];
}

void W04SaveCountSet(int index, int value)
{
    if (value > 999) {
        value = 999;
    }
    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4C4->slot[index].count = value;
    }
}

s32 W04SaveCountGet(int index)
{
    if (GWPartyGet() != FALSE) {
        return lbl_1_bss_4C4->slot[index].count;
    }
    return 1;
}

s32 W04SaveFreeTotal(void)
{
    if (GWPartyGet() != FALSE) {
        return 10;
    }
    return (W04SaveUsedCount2() + 1) * 5;
}

s32 W04SaveUsedCount2(void)
{
    s32 i = 0;
    s32 used = 0;
    s32 n;

    for (; i < lbl_1_bss_4BC; i++) {
        s32 level;
        s32 idx = i;
        BOOL party = GwSystem.partyF;

        if (party) {
            level = lbl_1_bss_4C4->slot[idx].level;
        } else {
            level = lbl_1_bss_4C0->level[idx];
        }
        if (level != 0) {
            used++;
        }
    }
    n = used;
    return lbl_1_bss_4BC - n;
}

s32 W04SaveUsedCount(void)
{
    s32 i = 0;
    s32 used = 0;

    for (; i < lbl_1_bss_4BC; i++) {
        s32 level;
        BOOL party = GwSystem.partyF;

        if (party) {
            level = lbl_1_bss_4C4->slot[i].level;
        } else {
            level = lbl_1_bss_4C0->level[i];
        }
        if (level != 0) {
            used++;
        }
    }
    return used;
}

void MBCameraModelViewSet(MBMODELID modelId, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime);
void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seId);
void MBStarObjRotSet(int objNo, float x, float y, float z);
void MBStarObjScaleSet(int objNo, float x, float y, float z);
void MBStarObjKill(int objNo);
void MBStarObjDispSet(int objNo, BOOL dispF);
void MBCapsuleModelMotionSet(int modelId, int time, int motNo, int nextMotNo, u32 attr, u32 nextAttr, BOOL shiftF, BOOL nextShiftF);
int MBCoinAddExec(int type, int grpNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF, int unused, int splitF);

/* Star price: 10 in party mode, else 5 per empty save slot plus 5. */
static s32 W04StarPriceGet(void)
{
    s32 i;
    s32 used;

    if (GwSystem.partyF) {
        return 10;
    }
    for (i = 0, used = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) != 0) {
            used++;
        }
    }
    return (lbl_1_bss_4BC - used + 1) * 5;
}

/* Save slots holding a box. */
static inline s32 W04SaveUsedCountI(void)
{
    s32 i;
    s32 used;

    for (i = 0, used = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) != 0) {
            used++;
        }
    }
    return used;
}

/* Save slots without a box. */
static inline s32 W04SaveEmptyCountI(void)
{
    return lbl_1_bss_4BC - W04SaveUsedCountI();
}

static inline s32 W04SaveFreeTotalI(void)
{
    if (GWPartyGet() != FALSE) {
        return 10;
    }
    return (W04SaveEmptyCountI() + 1) * 5;
}

static inline int W04PlayerGrpGet(int playerNo){    return GwPlayer[playerNo].grp;}

static inline int W04PlayerGrpGetL(int playerNo)
{
    int grp = GwPlayer[playerNo].grp;

    return grp;
}

/* Pay for the Star: coins taken from the buyer's group, no coin rain. */
static inline void W04StarCoinPay(int grp, int coin)
{
    MBCoinAddExec(0, grp, coin, -1, TRUE, FALSE, FALSE, TRUE, 1, 1);
}

/* MBStarMasuFuncSet: the Star box on the current player's space comes down; buy a Star with coins. */
void W04StarMasuFunc(void)
{
    HuVecF masuPos;
    HuVecF pos;
    HuVecF vel;
    HuVecF boxPos;
    HuVecF src;
    HuVecF dst;
    HuVecF camOfs;
    char mes[0x20];
    s32 choice;
    s32 j;
    s32 model;
    W04BOX *box;
    s32 masuId;
    s32 boxModel;
    W04WORK *work = &lbl_1_bss_A0;
    s32 slot;
    s32 rival;
    s32 other;
    s32 playerNo;
    float t;

    box = &work->box[0];
    playerNo = GwSystem.turnPlayerNo;
    other = MBPlayerOtherGet(playerNo);
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet(masuId, &masuPos);
    for (j = 0; j < lbl_1_bss_4BC; j++, box++) {
        if (box->masuId == masuId) {
            break;
        }
    }
    slot = j;
    boxModel = box->modelId;
    if (GWTeamFGet()) {
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerStopWait(playerNo);
    }
    MBPlayerRotateStart(playerNo, 0, 15);
    if (other >= 0) {
        MBPlayerRotateStart(other, 0, 15);
    }
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    camOfs.x = camOfs.z = 0.0f;
    camOfs.y = 150.0f;
    MBCameraMasuViewSet(masuId, NULL, &camOfs, 1500.0f, -1.0f, 30);
    MBCameraMotionWait();
    model = fn_1_232E4(1);
    MBMotionSet(model, 2, 0);
    MBModelDispSet(model, FALSE);
    MBModelPosGet(boxModel, &boxPos);
    pos = boxPos;
    pos.y += 1000.0f;
    vel.x = vel.y = vel.z = 0.0f;
    do {
        HuPrcVSleep();
        PSVECAdd(&pos, &vel, &pos);
        vel.y -= 3.266667f;
        MBModelPosSetV(model, &pos);
        MBModelDispSet(model, TRUE);
        MBModelPosGet(boxModel, &boxPos);
    } while (pos.y > 140.0f + boxPos.y);
    box->hidden = 1;
    MBModelPosGet(boxModel, &src);
    dst = src;
    dst.y = 200.0f + masuPos.y;
    MBCapsuleModelMotionSet(model, 0, 3, 1, 0, 0x40000001, FALSE, TRUE);
    for (j = 1; (u32)j < 30; j++) {
        t = j / 30.0f;
        MBCapsuleVecChase(t, &src, &dst, &boxPos);
        boxPos.y += -100.0 * sin(M_PI * (180.0f * t) / 180.0);
        pos = boxPos;
        pos.y += 140.0f;
        MBModelPosSetV(model, &pos);
        MBModelPosSetV(boxModel, &boxPos);
        HuPrcVSleep();
    }
    {
        if (MBPlayerCoinGet(playerNo) < W04SaveFreeTotalI()) {
            MBAudFXPlay(0x35E);
            MBCapsuleModelMotionSet(model, 0, 7, 1, 0, 0x40000001, TRUE, TRUE);
            MBWinCreate(1, 0x160008, 0x15);
            sprintf(mes, lbl_1_data_100, W04SaveFreeTotalI());
            MBTopWinInsertMesSet((u32)mes, 0);
            MBTopWinWait();
            fn_1_44A8(slot, model, 1);
            if (GWPartyGet() == FALSE) {
                fn_1_734C(playerNo, 1);
            }
        } else if (MBPlayerStarGet(playerNo) >= 999) {
            MBAudFXPlay(0x35E);
            MBCapsuleModelMotionSet(model, 0, 7, 1, 0, 0x40000001, TRUE, TRUE);
            MBWinCreate(1, 0x160015, 0x15);
            MBTopWinWait();
            fn_1_44A8(slot, model, 1);
            if (GWPartyGet() == FALSE) {
                fn_1_734C(playerNo, 1);
            }
        } else {
                    do {
                MBAudFXPlay(0x35D);
                MBWinCreateChoice(2, 0x160007, 0x15, 0);
                sprintf(mes, lbl_1_data_100, W04SaveFreeTotalI());
                MBTopWinInsertMesSet((u32)mes, 0);
                if (GwPlayer[playerNo].comF) {
                    MBComChoiceLeftSet();
                }
                MBTopWinWait();
                choice = MBTopWinChoiceGet();
                if (choice == 2) {
                    MBScrollExec(playerNo, FALSE);
                }
            } while (choice == 2);
            if (choice != 0 || choice == -1) {
                MBAudFXPlay(0x35E);
                MBCapsuleModelMotionSet(model, 0, 7, 1, 0, 0x40000001, TRUE, TRUE);
                MBWinCreate(1, 0x16000A, 0x15);
                MBTopWinWait();
                fn_1_44A8(slot, model, 1);
                if (GWPartyGet() == FALSE) {
                    fn_1_734C(playerNo, 1);
                    if (playerNo == 0) {
                        rival = 1;
                    } else {
                        rival = 0;
                    }
                    if (MBPlayerStarGet(playerNo) == 2) {
                        MBAudFXPlay(0x349);
                        MBWinCreate(1, 0x16001E, 0);
                        MBTopWinWait();
                    } else if (MBPlayerStarGet(playerNo) < MBPlayerStarGet(rival)) {
                        MBAudFXPlay(0x349);
                        MBWinCreate(1, 0x16001D, 0);
                        MBTopWinWait();
                    } else if (MBPlayerStarGet(playerNo) < MBPlayerStarGet(rival)) {
                        MBAudFXPlay(0x349);
                        MBWinCreate(1, 0x16001C, 0);
                        MBTopWinWait();
                    }
                }
            } else {
                {
                    W04StarCoinPay(W04PlayerGrpGet(playerNo), -W04SaveFreeTotalI());
                }
                MBAudFXPlay(0x35F);
                MBCapsuleModelMotionSet(model, 0, 6, 1, 0, 0x40000001, TRUE, TRUE);
                MBWinCreate(1, 0x160009, 0x15);
                MBTopWinWait();
                fn_1_44A8(slot, model, 0);
                MBModelKill(model);
                model = -1;
                fn_1_3E70(slot, playerNo, boxModel);
            }
        }
    }
    if (model != -1) {
        MBModelKill(model);
    }
    MBCameraViewSet(playerNo, 2);
    MBCameraMotionWait();
}

/* After a box is opened: its contents by level (1 Star, 2 coins, 3 fn_1_5670, 4 fn_1_4DCC), then the box goes. */
void fn_1_3E70(int slot, int playerNo, int boxModel)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = &work->box[slot];

    MBMotionSpeedSet(boxModel, 1.0f);
    MBMotionTimeSet(boxModel, 0.0f);
    while (!MBMotionEndCheck(boxModel)) {
        HuPrcVSleep();
    }
    {
        BOOL party = GwSystem.partyF;
        s32 level;

        if (party) {
            level = lbl_1_bss_4C4->slot[slot].level;
        } else {
            level = lbl_1_bss_4C0->level[slot];
        }
        switch (level) {
        case 1:
            fn_1_472C(slot, playerNo);
            break;
        case 2:
            fn_1_53D4(slot, playerNo);
            break;
        case 3:
            fn_1_5670(slot, playerNo);
            break;
        case 4:
            fn_1_4DCC(slot, playerNo);
            break;
        default:
            return;
        }
    }
    {
        BOOL partyA = GwSystem.partyF;

        if (partyA) {
            {
                BOOL party = GwSystem.partyF;
                s32 level;

                if (party) {
                    level = lbl_1_bss_4C4->slot[slot].level;
                } else {
                    level = lbl_1_bss_4C0->level[slot];
                }
                if (level == 1) {
                    MBWipeFadeOut();
                    fn_1_6294(0, playerNo);
                    MBCameraViewWarp(playerNo, 2);
                    MBCameraMotionWait();
                    MBMusBoardFadeOut(0, 0, 1000, 1000, -1, FALSE);
                    MBWipeFadeIn();
                    return;
                }
            }
            MBWipeDissolveFadeOut();
            box->hidden = 1;
            {
                BOOL party = GwSystem.partyF;

                if (party) {
                    lbl_1_bss_4C4->slot[slot].level = 0;
                } else {
                    lbl_1_bss_4C0->level[slot] = 0;
                }
            }
            MBModelDispSet(boxModel, FALSE);
            {
                BOOL party = GwSystem.partyF;
                s32 value;

                if (party) {
                    value = lbl_1_bss_4C4->slot[slot].value;
                } else {
                    value = lbl_1_bss_4C0->slot[slot];
                }
                MBMasuTypeSet((s16)value, 1);
            }
            {
                BOOL party = GwSystem.partyF;
                s32 value;

                if (party) {
                    value = lbl_1_bss_4C4->slot[slot].value;
                } else {
                    value = lbl_1_bss_4C0->slot[slot];
                }
                MBMasuFlagReset((s16)value, 1);
            }
            MBWipeDissolveFadeIn();
            return;
        }
    }
    {
        BOOL party = GwSystem.partyF;
        s32 level;

        if (party) {
            level = lbl_1_bss_4C4->slot[slot].level;
        } else {
            level = lbl_1_bss_4C0->level[slot];
        }
        if (level == 1) {
            if (MBPlayerStarGet(playerNo) >= 3) {
                MBSingleWin(playerNo);
            }
            MBWipeFadeOut();
            box->hidden = 1;
            {
                BOOL party2 = GwSystem.partyF;

                if (party2) {
                    lbl_1_bss_4C4->slot[slot].level = 0;
                } else {
                    lbl_1_bss_4C0->level[slot] = 0;
                }
            }
            MBModelDispSet(boxModel, FALSE);
            {
                BOOL party3 = GwSystem.partyF;
                s32 value;

                if (party3) {
                    value = lbl_1_bss_4C4->slot[slot].value;
                } else {
                    value = lbl_1_bss_4C0->slot[slot];
                }
                MBMasuTypeSet((s16)value, 1);
            }
            {
                BOOL party4 = GwSystem.partyF;
                s32 value;

                if (party4) {
                    value = lbl_1_bss_4C4->slot[slot].value;
                } else {
                    value = lbl_1_bss_4C0->slot[slot];
                }
                MBMasuFlagReset((s16)value, 1);
            }
            fn_1_6C88(playerNo);
            MBCameraViewWarp(playerNo, 2);
            MBCameraMotionWait();
            MBMusBoardFadeOut(0, 0, 1000, 1000, -1, FALSE);
            MBWipeFadeIn();
            return;
        }
    }
    MBWipeDissolveFadeOut();
    box->hidden = 1;
    {
        BOOL party = GwSystem.partyF;

        if (party) {
            lbl_1_bss_4C4->slot[slot].level = 0;
        } else {
            lbl_1_bss_4C0->level[slot] = 0;
        }
    }
    MBModelDispSet(boxModel, FALSE);
    {
        BOOL party = GwSystem.partyF;
        s32 value;

        if (party) {
            value = lbl_1_bss_4C4->slot[slot].value;
        } else {
            value = lbl_1_bss_4C0->slot[slot];
        }
        MBMasuTypeSet((s16)value, 1);
    }
    {
        BOOL party = GwSystem.partyF;
        s32 value;

        if (party) {
            value = lbl_1_bss_4C4->slot[slot].value;
        } else {
            value = lbl_1_bss_4C0->slot[slot];
        }
        MBMasuFlagReset((s16)value, 1);
    }
    MBWipeDissolveFadeIn();
    fn_1_734C(playerNo, 1);
}

static void W04StarBoxPlayerMid(int playerNo, int other, HuVecF *out)
{
    HuVecF otherPos;

    MBPlayerPosGet(playerNo, out);
    if (other >= 0) {
        MBPlayerPosGet(other, &otherPos);
        PSVECAdd(out, &otherPos, out);
        PSVECScale(out, out, 0.5f);
    }
}

/* Star box: a Star rises out of the box and flies into the player (and partner). */
void fn_1_472C(int slot, int playerNo)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box;
    s32 other;
    s32 boxModel;
    s32 masu;
    s32 seNo;
    s32 starObj;
    s32 jingle;
    s32 i;
    s32 cnt;
    s32 grp;
    s32 num;
    BOOL party;
    u32 grpBits;
    float t;
    float s;
    HuVecF src;
    HuVecF dst;
    HuVecF pos;
    HuVecF tmp;
    HuVecF otherPos;

    box = &work->box[slot];
    other = MBPlayerOtherGet(playerNo);
    MBPlayerCommonMotionCreate(playerNo, 12);
    if (other >= 0) {
        MBPlayerCommonMotionCreate(other, 12);
    }
    boxModel = box->modelId;
    masu = box->masuId;
    MBModelPosGet(boxModel, &tmp);
    src = tmp;
    src.y += 50.0f;
    MBPlayerPosGet(playerNo, &dst);
    if (other >= 0) {
        MBPlayerPosGet(other, &otherPos);
        PSVECAdd(&dst, &otherPos, &dst);
        PSVECScale(&dst, &dst, 0.5f);
    }
    dst.y += 250.0f;
    seNo = MBAudFXPlay(0x1E);
    starObj = MBStarObjCreate();
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        s = sin(M_PI * (90.0f * t) / 180.0);
        MBCapsuleVecChase(t, &src, &dst, &pos);
        pos.y += 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBStarObjPosSetV(starObj, &pos);
        MBStarObjRotSet(starObj, 0.0f, 360.0f * t, 0.0f);
        MBStarObjScaleSet(starObj, s, s, s);
        HuPrcVSleep();
    }
    MBWinCreate(1, 0x16000B, -1);
    MBTopWinWait();
    MBMusFadeOutSpeed(0, 1000);
    MBAudFXPlay(0x1F);
    src = dst;
    MBPlayerPosGet(playerNo, &dst);
    if (other >= 0) {
        MBPlayerPosGet(other, &otherPos);
        PSVECAdd(&dst, &otherPos, &dst);
        PSVECScale(&dst, &dst, 0.5f);
    }
    dst.y += 100.0f;
    for (i = 0; (u32)i <= 60; i++) {
        t = i / 60.0f;
        s = cos(M_PI * (90.0f * t) / 180.0);
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &src, &dst, &pos);
        pos.y += 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBStarObjPosSetV(starObj, &pos);
        MBStarObjRotSet(starObj, 0.0f, 360.0f * t, 0.0f);
        MBStarObjScaleSet(starObj, s, s, s);
        HuPrcVSleep();
    }
    MBStarObjDispSet(starObj, FALSE);
    omVibrate(playerNo, 20, 7, 3);
    if (other >= 0) {
        omVibrate(other, 20, 7, 3);
    }
    if (seNo >= 0) {
        MBAudFXStop(seNo);
    }
    jingle = MBMusJinglePlay(0x5F);
    MBPlayerWinLoseVoicePlay(playerNo, 12, 0x1FB);
    MBPlayerMotionShiftSet(playerNo, 12, 0.0f, 8.0f, 0);
    if (other >= 0) {
        MBPlayerWinLoseVoicePlay(other, 12, 0x1FB);
        MBPlayerMotionShiftSet(other, 12, 0.0f, 8.0f, 0);
    }
    party = GwSystem.partyF;
    if (party) {
        cnt = lbl_1_bss_4C4->slot[slot].count;
    } else {
        cnt = 1;
    }
    num = cnt;
    grpBits = ((u8 *)&GwPlayer[playerNo])[0xE] >> 5 & 3;
    grp = grpBits;
    MBCoinAddExec(1, grp, num, 1, TRUE, FALSE, FALSE, TRUE, 1, 1);
    HuPrcSleep(30);
    MBMusJingleWait(jingle);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (other >= 0) {
        MBPlayerMotionShiftSet(other, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(10);
    MBStarObjKill(starObj);
    MBPlayerCommonMotionKill(playerNo, 12);
    if (other >= 0) {
        MBPlayerCommonMotionKill(other, 12);
    }
}

/* Tour entry of fn_1_6294, size 0x1C. */
typedef struct W04TourEntry_s {
    /* 0x00 */ s32 index;
    /* 0x04 */ s32 masuId;
    /* 0x08 */ s32 order; /* visit order, -1 until picked */
    /* 0x0C */ float dist;
    /* 0x10 */ HuVecF pos;
} W04TOURENTRY;

/* Party mode, after the Star box: the boxes are dealt again (fn_1_21AC) and the camera tours them. */
void fn_1_6294(int mode, int playerNo)
{
    W04TOURENTRY tour[8];
    W04TOURENTRY tmp;
    HuVecF masuPos;
    HuVecF cur;
    HuVecF next;
    HuVecF rot;
    HuVecF ofs;
    s32 value;
    s32 k;
    s32 j;
    s32 i;
    s32 time;
    s32 host;
    s32 marker;
    s32 masuId;
    float dist;
    float t;

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    host = fn_1_231DC(0);
    MBMasuPosGet(masuId, &masuPos);
    MBModelPosSetV(host, &masuPos);
    MBMotionSet(host, 1, 0x40000001);
    marker = MBModelCreate(0xF004A, NULL, FALSE);
    MBMasuPosGet(masuId, &masuPos);
    MBModelPosSetV(marker, &masuPos);
    MBModelDispSet(marker, FALSE);
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    rot.x = -10.0f;
    rot.y = rot.z = 0.0f;
    MBCameraMasuViewSet(masuId, &rot, &ofs, 1200.0f, -1.0f, -1);
    MBCameraMotionWait();
    fn_1_21AC();
    {
        W04WORK *work = &lbl_1_bss_A0;
        W04BOX *box = work->box;
        s32 boxModel;
        s32 i;
        s32 idx;

        for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
            BOOL party;
            s32 value;

            boxModel = box->modelId;
            MBMotionSpeedSet(boxModel, 0.0f);
            MBMotionTimeSet(boxModel, 0.0f);
            MBModelDispSet(boxModel, TRUE);
            idx = i;
            party = GwSystem.partyF;
            if (party) {
                value = lbl_1_bss_4C4->slot[idx].value;
            } else {
                value = lbl_1_bss_4C0->slot[idx];
            }
            box->masuId = value;
            box->angle = MBRandMod(360);
            box->masuId2 = box->masuId;
            box->hidden = 0;
            MBMasuPosGet(box->masuId2, &box->masuPos);
            box->pos = box->masuPos;
            box->pos.y += 300.0f;
            box->pos.z += -100.0f;
            box->offset.x = box->offset.y = box->offset.z = 0.0f;
            PSVECAdd(&box->pos, &box->offset, &box->pos);
            MBModelPosSetV(boxModel, &box->pos);
            MBMasuTypeSet(box->masuId, 0);
            MBMasuFlagSet(box->masuId, 1);
            MBMasuCapsuleSet(box->masuId, -1);
        }
    }
    MBWipeFadeIn();
    MBMusPlay(0, 10, 127, 0);
    if (mode != 0) {
        MBAudFXPlay(0x34D);
        MBCapsuleModelMotionSet(host, 0, 3, 1, 0, 0x40000001, TRUE, TRUE);
        MBWinCreate(1, 0x16000F, 7);
    } else {
        MBAudFXPlay(0x354);
        MBCapsuleModelMotionSet(host, 0, 5, 1, 0, 0x40000001, TRUE, TRUE);
        MBWinCreate(1, 0x160010, 7);
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
        } else {
            s32 grp = GwPlayer[playerNo].grp;
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(grp), 0);
        }
    }
    MBTopWinWait();
    rot.x = -30.0f;
    MBCameraModelViewSet(marker, &rot, &ofs, 3000.0f, -1.0f, 60);
    MBAudFXPlay(0x348);
    if (mode != 0) {
        MBWinCreate(1, 0x160011, 0);
    } else {
        MBWinCreate(1, 0x160012, 0);
    }
    MBTopWinWait();
    MBCameraMotionWait();
    for (i = 0; i < lbl_1_bss_4BC; i++) {
        BOOL party;

        tour[i].index = i;
        party = GwSystem.partyF;
        if (party) {
            value = lbl_1_bss_4C4->slot[i].value;
        } else {
            value = lbl_1_bss_4C0->slot[i];
        }
        tour[i].masuId = value;
        tour[i].order = -1;
        tour[i].dist = 0.0f;
        MBMasuPosGet(tour[i].masuId, &tour[i].pos);
    }
    /* Nearest-neighbour order from the host's space. */
    MBMasuPosGet(masuId, &cur);
    for (i = 0; i < lbl_1_bss_4BC; i++) {
        for (j = 0; j < lbl_1_bss_4BC; j++) {
            PSVECSubtract(&cur, &tour[j].pos, &ofs);
            tour[j].dist = PSVECMag(&ofs);
        }
        for (j = 0; j < lbl_1_bss_4BC - 1; j++) {
            for (k = j + 1; k < lbl_1_bss_4BC; k++) {
                if ((tour[j].dist > tour[k].dist || (tour[j].order >= 0 && tour[k].order < 0)) && tour[k].order < 0) {
                    tmp = tour[j];
                    tour[j] = tour[k];
                    tour[k] = tmp;
                }
            }
        }
        tour[0].order = i;
        cur = tour[0].pos;
    }
    for (i = 0; i < lbl_1_bss_4BC; i++) {
        if (tour[i].order < 0) {
            break;
        }
    }
    MBMasuPosGet(masuId, &cur);
    for (i = 0; i < lbl_1_bss_4BC; i++) {
        /* The search for the entry with order i is unused. */
        for (j = 0; j < lbl_1_bss_4BC; j++) {
            if (tour[j].order == i) {
                break;
            }
        }
        MBMasuPosGet(tour[i].masuId, &next);
        PSVECSubtract(&cur, &next, &ofs);
        dist = PSVECMag(&ofs);
        time = dist / 75.0f;
        if ((u32)time < 60) {
            time = 60;
        }
        for (j = 1; j <= time; j++) {
            t = (float)j / (float)time;
            MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &cur, &next, &ofs);
            MBModelPosSetV(marker, &ofs);
            HuPrcVSleep();
        }
        MBCameraMotionWait();
        cur = next;
        if (i < lbl_1_bss_4BC - 1) {
            MBWinCreate(1, 0x160013, 0);
            MBTopWinWait();
        }
    }
    MBWinCreate(1, 0x160014, 0);
    MBTopWinWait();
    MBWipeFadeOut();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBModelKill(host);
    MBModelKill(marker);
}

void MBCapsuleTamago(void);
int MBPlayerMotionCreate(int playerNo, int dataNum);
void MBPlayerRotSet(int playerNo, float x, float y, float z);
int MBPlayerStatusEffGet(int playerNo);

/* Pipe box: the player (and partner) is shot up and drops onto the Star host's space. */
void fn_1_5670(int slot, int playerNo)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = &work->box[slot];
    s32 other;
    s32 boxModel;
    s32 masu;
    s32 mot;
    s32 otherMot;
    s32 pipe;
    s32 item;
    s32 smoke;
    s32 masuId;
    s32 i;
    float t;
    float s;
    HuVecF src;
    HuVecF dst;
    HuVecF ctl;
    HuVecF pos;
    HuVecF arc;
    HuVecF tmp;
    HuVecF vel;
    HuVecF ofs;
    HuVecF masuPos;
    HuVecF oSrc;
    HuVecF oDst;
    HuVecF oCtl;

    other = MBPlayerOtherGet(playerNo);
    boxModel = box->modelId;
    masu = box->masuId;
    MBModelPosGet(boxModel, &tmp);
    src = tmp;
    src.y += 50.0f;
    MBPlayerPosGet(playerNo, &dst);
    if (other >= 0) {
        MBPlayerPosGet(other, &ofs);
        PSVECAdd(&dst, &ofs, &dst);
        PSVECScale(&dst, &dst, 0.5f);
    }
    dst.y += 250.0f;
    MBPlayerCommonMotionCreate(playerNo, 11);
    HuPrcVSleep();
    mot = MBPlayerMotionCreate(playerNo, 0xAA008F);
    HuPrcVSleep();
    if (other >= 0) {
        MBPlayerCommonMotionCreate(other, 11);
        HuPrcVSleep();
        otherMot = MBPlayerMotionCreate(other, 0xAA008F);
        HuPrcVSleep();
    }
    MBCameraFocusReset();
    pipe = MBModelDvdFileCreate(0xF40036, NULL, FALSE);
    MBModelLayerSet(pipe, 3);
    MBModelAttrSet(pipe, 0x40000001);
    MBModelDispSet(pipe, FALSE);
    HuPrcVSleep();
    item = MBModelCreate(0xF0043, NULL, FALSE);
    MBModelAttrSet(item, 0x40000001);
    MBModelLayerSet(item, 5);
    MBModelHookSet(pipe, lbl_1_data_103, item);
    HuPrcVSleep();
    MBModelDispSet(pipe, TRUE);
    MBAudFXPlay(0x324);
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        s = sin(M_PI * (90.0f * t) / 180.0);
        MBCapsuleVecChase(t, &src, &dst, &arc);
        arc.y += 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBModelPosSetV(pipe, &arc);
        MBModelRotSet(pipe, 0.0f, 360.0f * t, 0.0f);
        MBModelScaleSet(pipe, s, s, s);
        HuPrcVSleep();
    }
    MBWinCreate(1, 0x16000D, -1);
    MBTopWinWait();
    MBPlayerMotionShiftSet(playerNo, mot, 0.0f, 8.0f, 0x40000001);
    if (other >= 0) {
        MBPlayerMotionShiftSet(other, otherMot, 0.0f, 8.0f, 0x40000001);
    }
    src = dst;
    if (other < 0) {
        MBPlayerPosGet(playerNo, &dst);
    } else {
        MBPlayerPosGet(playerNo, &dst);
        MBPlayerPosGet(other, &ofs);
        PSVECAdd(&dst, &ofs, &dst);
        PSVECScale(&dst, &dst, 0.5f);
    }
    dst.y += 150.0f;
    dst.z += 75.0f;
    MBModelDispSet(pipe, TRUE);
    for (i = 0; (u32)i < 39; i++) {
        t = i / 39.0f;
        MBCapsuleVecChase(t, &src, &dst, &arc);
        arc.y += 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBModelPosSetV(pipe, &arc);
        MBModelRotSet(pipe, 0.0f, 360.0f * t, 0.0f);
        HuPrcVSleep();
    }
    MBModelDispSet(pipe, FALSE);
    smoke = MBModelCreate(0xF0042, NULL, FALSE);
    MBModelLayerSet(smoke, 3);
    MBModelScaleSet(smoke, 1.2f, 1.2f, 1.2f);
    MBMotionTimeSet(smoke, 5.0f);
    MBMotionSpeedSet(smoke, 1.0f);
    MBPlayerPosGet(playerNo, &pos);
    pos.y += 50.0f;
    MBModelPosSetV(smoke, &pos);
    omVibrate(playerNo, 20, 7, 3);
    if (other >= 0) {
        omVibrate(other, 20, 7, 3);
    }
    MBAudFXPlay(0x323);
    MBPlayerPosGet(playerNo, &src);
    dst = src;
    dst.y += 500.0f;
    ctl = src;
    ctl.y += 600.0f;
    ctl.z += 1000.0f;
    MBPlayerMotionSet(playerNo, 4, 0);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    if (other >= 0) {
        MBPlayerPosGet(other, &oSrc);
        oDst = oSrc;
        oDst.y += 500.0f;
        oCtl = oSrc;
        oCtl.y += 600.0f;
        oCtl.z += 1000.0f;
        MBPlayerMotionSet(other, 4, 0);
        MBPlayerPosFixSnapSet(other, FALSE);
    }
    for (i = 1; (u32)i <= 39; i++) {
        t = i / 39.0f;
        MBCapsuleBezierGetV(t, &src, &dst, &ctl, &pos);
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotSet(playerNo, 0.0f, 360.0f * t, 0.0f);
        if (other >= 0) {
            MBCapsuleBezierGetV(t, &oSrc, &oDst, &oCtl, &pos);
            MBPlayerPosSetV(other, &pos);
            MBPlayerRotSet(other, 0.0f, 360.0f * -t, 0.0f);
        }
        HuPrcVSleep();
    }
    MBPlayerDispSet(playerNo, FALSE);
    if (other >= 0) {
        MBPlayerDispSet(other, FALSE);
    }
    MBWipeDissolveFadeOut();
    if (MBPlayerStatusEffGet(playerNo) == 9) {
        MBCapsuleTamago();
    }
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    GwPlayer[playerNo].masuIdNext = masuId;
    ofs.x = ofs.z = 0.0f;
    ofs.y = 100.0f;
    MBCameraMasuViewSet(masuId, NULL, &ofs, -1.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBMasuNextSet(masuId);
    MBWipeDissolveFadeIn();
    MBPlayerMotionSet(playerNo, 11, 0x40000001);
    MBMasuPosGet(masuId, &masuPos);
    pos = masuPos;
    if (other >= 0) {
        pos.x -= 65.0f;
    }
    pos.y += 1000.0f;
    vel.x = vel.y = vel.z = 0.0f;
    do {
        HuPrcVSleep();
        PSVECAdd(&pos, &vel, &pos);
        vel.y -= 4.9000006f;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerDispSet(playerNo, TRUE);
    } while (pos.y > masuPos.y);
    GwPlayer[playerNo].masuId = masuId;
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    if (other >= 0) {
        MBPlayerMotionSet(other, 11, 0x40000001);
        MBMasuPosGet(masuId, &masuPos);
        pos = masuPos;
        pos.x += 65.0f;
        pos.y += 1000.0f;
        vel.x = vel.y = vel.z = 0.0f;
        do {
            HuPrcVSleep();
            PSVECAdd(&pos, &vel, &pos);
            vel.y -= 4.9000006f;
            MBPlayerPosSetV(other, &pos);
            MBPlayerDispSet(other, TRUE);
        } while (pos.y > masuPos.y);
        GwPlayer[other].masuId = masuId;
        MBPlayerPosFixSnapSet(other, TRUE);
    }
    HuPrcSleep(60);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (other >= 0) {
        MBPlayerMotionShiftSet(other, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(10);
    MBPlayerCommonMotionKill(playerNo, 11);
    MBPlayerCommonMotionKill(playerNo, mot);
    if (other >= 0) {
        MBPlayerCommonMotionKill(other, 11);
        MBPlayerCommonMotionKill(other, otherMot);
    }
    MBModelKill(pipe);
    MBModelKill(item);
    MBModelKill(smoke);
}

s16 W04PathToFlag1(int playerNo)
{
    return MBMasuFlagFindPath(GwPlayer[playerNo].masuId, 1);
}

void W04OpeningStarHook(void)
{
}

BOOL W04BikkuriMasuHook(int masuId)
{
    if (MBMasuFlagGet(masuId) & 1) {
        return TRUE;
    }
    return FALSE;
}

void W04KoopaTimeInit(void)
{
    s32 n = 0;

    if (fn_1_9D9C(1)) {
        lbl_1_bss_20[n].func = W04KoopaTimeEvent0;
        lbl_1_bss_20[n].weight = 0x4B;
        n++;
    }
    if (fn_1_9D9C(2)) {
        lbl_1_bss_20[n].func = W04KoopaTimeEvent1;
        lbl_1_bss_20[n].weight = 0x64;
        n++;
    }
    if (fn_1_9D9C(4)) {
        lbl_1_bss_20[n].func = W04KoopaTimeEvent2;
        lbl_1_bss_20[n].weight = 0x64;
        n++;
    }
    if (n > 0) {
        lbl_1_bss_20[n].func = NULL;
        lbl_1_bss_20[n].weight = 0;
        MBKoopaTimeEventHookSet(lbl_1_bss_20);
    } else {
        MBKoopaTimeEventHookSet(NULL);
    }
}

void W04KoopaTimeEvent0(void)
{
    W04KoopaTimeEvent(0);
}

void W04KoopaTimeEvent1(void)
{
    W04KoopaTimeEvent(1);
}

void W04KoopaTimeEvent2(void)
{
    W04KoopaTimeEvent(2);
}

void fn_1_FE68(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    work->obj290 = NULL;
}

void fn_1_106A0(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    work->obj2DC = NULL;
}

void fn_1_114E8(int index, u32 value)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (work->tbl2E0[index] != -1) {
        HU3D_MODEL *model = &Hu3DData[work->tbl2E0[index]];
        u32 *data = model->hookData;

        data[0] = value;
    }
}

void fn_1_12130(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    work->obj2E4 = NULL;
}

#pragma dont_inline on
void fn_1_15D90(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    work->obj32C = NULL;
}

void fn_1_17018(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    work->obj350 = NULL;
}
#pragma dont_inline reset

void fn_1_1BC34(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    struct W04Coin1BC_s {
        s32 active;
        s32 coinMdl;
        s32 model;
        s32 star;
        s32 state;
        s32 timer;
        s32 player;
        HuVecF pos;
        HuVecF rot;
        HuVecF vec;
    } *fx = obj->data;
    extern char lbl_1_data_C58[];
    Mtx mtx;
    HuVecF tmp;
    HuVecF base;
    HuVecF diff;
    float tt;
    float t;
    s32 i;
    s32 j;

    if (MBKillCheck() || work->obj37C == NULL) {
        if (!MBKillCheck()) {
            for (i = 0; i < 0x40; i++, fx++) {
                if (fx->coinMdl != -1) {
                    MBCoinMdlNumDec(fx->coinMdl);
                }
                if (fx->model != -1) {
                    MBModelKill(fx->model);
                }
                if (fx->star != -1) {
                    MBStarObjKill(fx->star);
                }
            }
        }
        if (work->obj380 != 0) {
            MBCapsuleGlowEffKill(work->obj380);
        }
        work->obj380 = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }

    Hu3DModelObjMtxGet(MBModelIDGet(work->shuttle[0]), lbl_1_data_C58, mtx);
    base.x = mtx[0][3];
    base.y = 140.0f + mtx[1][3];
    base.z = mtx[2][3];

    for (i = 0; i < 0x40; i++, fx++) {
        if (fx->active != 0) {
            if (fx->coinMdl != -1) {
                fx->rot.y += 5.0f;
                MBCoinMdlRotSetV(fx->coinMdl, &fx->rot);
                for (j = 0; j < MBPlayerNum; j++) {
                    if (MBPlayerDispGet(j)) {
                        tmp = base;
                        PSVECSubtract(&tmp, &fx->pos, &diff);
                        if (sqrtf(diff.x * diff.x + diff.z * diff.z) < 100.0f) {
                            if (150.0f + tmp.y > fx->pos.y) {
                                MBCoinMdlNumDec(fx->coinMdl);
                                fx->coinMdl = -1;
                                fx->active = 0;
                                MBCoinCollectEffCreate(&fx->pos);
                                work->coinCnt[0] += 1;
                                break;
                            }
                        }
                    }
                }
            }

            if (fx->model != -1) {
                for (j = 0; j < MBPlayerNum; j++) {
                    if (MBPlayerDispGet(j)) {
                        tmp = base;
                        PSVECSubtract(&tmp, &fx->pos, &diff);
                        if (sqrtf(diff.x * diff.x + diff.z * diff.z) < 100.0f) {
                            if (150.0f + tmp.y > fx->pos.y) {
                                MBModelKill(fx->model);
                                fx->model = -1;
                                fx->active = 0;
                                MBCoin3EffCreate(&fx->pos);
                                work->coinCnt[0] += 5;
                                break;
                            }
                        }
                    }
                }
            }

            if (fx->star != -1) {
                switch (fx->state) {
                case 0:
                    for (j = 0; j < MBPlayerNum; j++) {
                        if (MBPlayerDispGet(j)) {
                            tmp = base;
                            PSVECSubtract(&tmp, &fx->pos, &diff);
                            if (sqrtf(diff.x * diff.x + diff.z * diff.z) < 100.0f) {
                                if (200.0f + tmp.y > fx->pos.y) {
                                    MBAudFXPlay(9);
                                    diff = fx->pos;
                                    diff.y += -50.0f;
                                    fn_1_1C6F0(&diff);
                                    fx->state = 1;
                                    fx->timer = 0;
                                    fx->player = j;
                                    MBPlayerPosGet(j, &tmp);
                                    PSVECSubtract(&fx->pos, &tmp, &fx->vec);
                                    work->coinCnt[1] += 1;
                                    break;
                                }
                            }
                        }
                    }
                    break;
                default:
                    t = (float)(++fx->timer) / 30.0f;
                    tt = t * t;
                    fx->rot.y = (float)(720.0 * cos(M_PI * sin(M_PI * (90.0f * t) / 180.0) / 180.0));
                    MBStarObjDispSet(fx->star, 0);
                    if (t >= 1.0f) {
                        MBStarObjKill(fx->star);
                        fx->star = -1;
                        fx->active = 0;
                    }
                    break;
                }
            }
        }
    }
}

#pragma dont_inline on
void fn_1_1C47C(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    work->obj37C = NULL;
}
#pragma dont_inline reset

static s32 lbl_1_data_D58[18] = {
    0, 4, 8, 6, 3, 2, 7, 1, 5, 6, 8, 2, 0, 3, 4, 1, 7, 5,
};
static u32 lbl_1_data_DA0[4] = {
    0x00160034, 0x00160035, 0x00160036, 0x00160037,
};
static s32 lbl_1_data_DB0[6] = {
    0, 5, 10, 15, 20, 500,
};


static inline void W04CoinAddGrp(int grp, int coin)
{
    MBCoinAddExec(0, grp, coin, -1, TRUE, FALSE, TRUE, TRUE, 1, 1);
}

static inline void W04CoinPay(int coin, int playerNo)
{
    int grp = W04PlayerGrpGet(playerNo);

    MBCoinAddExec(0, grp, coin, 1, TRUE, FALSE, TRUE, TRUE, 1, 1);
}

void MB3Dto2D(HuVecF *worldPos, HuVecF *screenPos);
extern int MBBoardDataNumGet(int dataNum);
extern u16 MBPadBtn(int playerNo);
extern u16 MBPadBtnDown(int playerNo);
extern void MBStarGetExec(int playerNo);
extern void MBStarGetTeamExec(int grpNo);
extern void espAttrSet(s16 id, u16 attr);
extern void espDispOff(s16 id);
extern void espDispOn(s16 id);
extern void espDrawNoSet(s16 id, s16 drawNo);
extern s16 espEntry(unsigned int dataNum, s16 prio, s16 bank);
extern void espKill(s16 id);
extern void espPosSet(s16 id, f32 x, f32 y);
extern void espScaleSet(s16 id, f32 x, f32 y);

void fn_1_1D1E0(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF scr[9];
    HuVecF tmpPos;
    HuVecF startPos;
    HuVecF farPos;
    HuVecF masuPos;
    HuVecF linkPos;
    HuVecF outPos;
    HuVecF rot;
    HuVecF ofs;
    HuVec2f winPos;
    Mtx mtxA;
    Mtx mtxB;
    Mtx mtxC;
    char buf1[16];
    char buf2[16];
    int count;
    int masu;
    s32 linkId;
    int choice;
    s8 sel[18];
    int helpWin;
    s32 gmes;
    int timer;
    s32 btn;
    s32 aBtn;
    int dx;
    int dy;
    int lastCursor;
    int moveTimer;
    int from;
    int to;
    int lastKey;
    s32 picks;
    int playerCnt;
    int lives;
    int doneF;
    int pressedF;
    int compF = 0;
    int col;
    int row;
    int win2;
    int cur;
    s32 host;
    int other;
    int player;
    int wins;
    s32 esp;
    int i;
    int j;
    s32 cursor;
    int bomb;
    float t;
    float f;

    MBWipeSpecialFadeInCreate(1, 30);
    MBStatusDispSetAll(FALSE);
    player = playerNo;
    other = MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        playerCnt = 2;
    } else {
        playerCnt = 1;
    }
    masu = masuId;
    linkId = MBMasuMoveFlagFindLink((s16)masuId, 0x2000);
    MBMasuPosGet((s16)masu, &masuPos);
    MBMasuPosGet((s16)linkId, &linkPos);
    host = fn_1_23038(1, 3);
    MBMotionSet(host, 1, 0x40000001);
    MBModelPosSetV(host, &linkPos);
    MBPlayerRotateStart(player, 180, 1);
    if (other >= 0) {
        MBPlayerRotateStart(other, 180, 1);
    }
    MBCameraPlayerViewNextSnapSet(player, 1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(1, 30);
    work->unk410 = 0;
    HuPrcVSleep();
    fn_1_1F4E4();
    do {
        MBShopVoicePlay(-1, 1);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreateChoice(2, 0x16002D, 0xB, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceLeftSet();
        }
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        choice = MBTopWinChoiceGet();
        if (choice == 2) {
            MBScrollExec(playerNo, FALSE);
        }
    } while (choice == 2);
    if (choice != 0 || choice == -1) {
        MBShopVoicePlay(-1, 2);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x160031, 0xB);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        goto finish;
    }
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        compF = 1;
        while (work->obj414 != NULL) {
            HuPrcVSleep();
        }
        MBWipeSpecialFadeInCreate(1, 30);
        startPos = linkPos;
        farPos = startPos;
        farPos.x += 400.0f;
        farPos.z -= 100.0f;
        MBModelPosSetV(host, &farPos);
        MBModelRotSet(host, 0.0f, -45.0f, 0.0f);
        farPos = linkPos;
        if (other >= 0) {
            farPos.x -= 65.0f;
        }
        MBPlayerPosFixSnapSet(playerNo, 0);
        MBPlayerPosSetV(playerNo, &farPos);
        MBPlayerRotSet(playerNo, 0.0f, 0.0f, 0.0f);
        if (other >= 0) {
            farPos = linkPos;
            farPos.x += 65.0f;
            MBPlayerPosFixSnapSet(other, 0);
            MBPlayerPosSetV(other, &farPos);
            MBPlayerRotSet(other, 0.0f, 0.0f, 0.0f);
        }
        ofs.x = ofs.z = 0.0f;
        ofs.y = 400.0f;
        rot.x = -5.0f;
        rot.y = rot.z = 0.0f;
        MBCameraMasuViewSet(linkId, &rot, &ofs, 2000.0f, -1.0f, -1);
        MBCameraMotionWait();
        fn_1_1F340();
        wins = 0;
        bomb = 0;
        wins = MBRandMod(GwPlayer[playerNo].comDif + 2);
        if (other >= 0) {
            wins += MBRandMod(GwPlayer[other].comDif + 2);
        }
        if (wins > 4) {
            wins = 4;
        }
        if ((float)((3 - GwPlayer[playerNo].comDif) * 20) > 100.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000))) {
            bomb = 1;
        }
        if (other >= 0) {
            /* The original rolls the partner's bomb chance with playerNo's level again. */
            if ((float)((3 - GwPlayer[playerNo].comDif) * 20) > 100.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000))) {
                bomb = 1;
            }
        }
        for (i = 0; i < wins; i++) {
            for (j = 0; j < 9; j++) {
                if (work->tbl3F2[j] == work->tbl3E4[i]) {
                    fn_1_1F1E8(j);
                }
            }
        }
        for (j = 0; j < 9; j++) {
            if (work->tbl3F2[j] == 1) {
                fn_1_1F1E8(j);
            }
        }
    } else {
        startPos = linkPos;
        farPos = startPos;
        farPos.x += 400.0f;
        farPos.z -= 100.0f;
        MBModelRotSet(host, 0.0f, 110.0f, 0.0f);
        MBMotionShiftSet(host, 2, 0.0f, 8.0f, 0x40000001);
        MBMotionSpeedSet(host, 3.0f);
        for (i = 1; (u32)i < 0x2A; i++) {
            t = (float)i / 42.0f;
            MBCapsuleVecChase(t, &startPos, &farPos, &outPos);
            MBModelPosSetV(host, &outPos);
            if (i % 10 == 0) {
                MBShopVoicePlay(-1, 4);
            }
            HuPrcVSleep();
        }
        for (i = 1; (u32)i < 0x12; i++) {
            t = (float)i / 18.0f;
            MBModelRotSet(host, 0.0f, MBCapsuleAngleSumLerp(t, 110.0f, -45.0f), 0.0f);
            if (i % 10 == 0) {
                MBShopVoicePlay(-1, 3);
            }
            HuPrcVSleep();
        }
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerPosGet(player, &startPos);
        farPos = linkPos;
        if (other >= 0) {
            farPos.x -= 65.0f;
        }
        MBPlayerPosFixSnapSet(playerNo, 0);
        MBPlayerMotionSet(playerNo, 5, 0);
        for (i = 1; (u32)i <= 0x1E; i++) {
            t = (float)i / 30.0f;
            MBCapsuleVecChase(t, &startPos, &farPos, &tmpPos);
            tmpPos.y = (float)(tmpPos.y + 2.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0)));
            MBPlayerPosSetV(playerNo, &tmpPos);
            HuPrcVSleep();
        }
        MBPlayerMotionSet(playerNo, 1, 0x40000001);
        if (other >= 0) {
            MBPlayerPosGet(other, &startPos);
            farPos = linkPos;
            farPos.x += 65.0f;
            MBPlayerPosFixSnapSet(other, 0);
            MBPlayerMotionSet(other, 5, 0);
            for (i = 1; (u32)i <= 0x1E; i++) {
                t = (float)i / 30.0f;
                MBCapsuleVecChase(t, &startPos, &farPos, &tmpPos);
                tmpPos.y = (float)(tmpPos.y + 2.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0)));
                MBPlayerPosSetV(other, &tmpPos);
                HuPrcVSleep();
            }
            MBPlayerMotionSet(other, 1, 0x40000001);
        }
        ofs.x = ofs.z = 0.0f;
        ofs.y = 400.0f;
        rot.x = -5.0f;
        rot.y = rot.z = 0.0f;
        MBCameraMasuViewSet(linkId, &rot, &ofs, 2000.0f, -1.0f, 30);
        MBCameraMotionWait();
        Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_D28, mtxA);
        for (i = 0; i < 9; i++) {
            Hu3DModelObjMtxGet(MBModelIDGet(work->sinkeiModel), lbl_1_data_D34[i], mtxB);
            PSMTXConcat(mtxA, mtxB, mtxC);
            scr[i].x = mtxC[0][3];
            scr[i].y = mtxC[1][3];
            scr[i].z = mtxC[2][3];
            MB3Dto2D(&scr[i], &scr[i]);
        }
        fn_1_1F340();
        j = MBRandMod(18);
        for (i = 0, count = 0; i < 18; i++) {
            sel[i] = (s8)lbl_1_data_D58[(i + j) % 18];
            if (work->tbl3F2[sel[i]] == 1) {
                if (++count >= 2) {
                    sel[i] = -1;
                }
            }
        }
        for (i = 0; i < 18; i++) {
            if (sel[i] >= 0) {
                fn_1_1F810(sel[i]);
                HuPrcSleep(2);
            }
        }
        MBShopVoicePlay(-1, 1);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        if (!GWTeamFGet()) {
            MBWinCreate(1, 0x16002E, 0xB);
        } else {
            MBWinCreate(1, 0x16002F, 0xB);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(player), 0);
        }
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        doneF = 0;
        bomb = lastKey = -1;
        picks = wins = 0;
        for (i = 0; i < 9; i++) {
            work->animOn[i] = 0;
        }
        fn_1_1FD68(playerNo);
        timer = 0x708;
        gmes = GMesCreate(1, timer / 60, -1, -1);
        HuSprGrpDrawNoSet(GMesGet((s16)gmes)->grpId[0], 0x20);
        win2 = MBWinCreate(1, 0x160032, 0xB);
        MBWinPause((s16)win2);
        cur = player;
        lives = playerCnt;
        do {
            helpWin = MBWinCreateHelp(0x16004B);
            lbl_1_bss_10[0] = 0xE;
            lbl_1_bss_10[1] = 1;
            lbl_1_bss_10[2] = 0;
            MBTopWinInsertMesSet(MESSNUM_PTR(lbl_1_bss_10), 0);
            lbl_1_bss_0[0] = 0xE;
            lbl_1_bss_0[1] = 3;
            lbl_1_bss_0[2] = 0;
            MBTopWinInsertMesSet(MESSNUM_PTR(lbl_1_bss_0), 1);
            MBWinPosGet((s16)helpWin, &winPos);
            winPos.y -= 86.0f;
            MBWinPosSet((s16)helpWin, winPos.x, winPos.y);
            esp = espEntry(MBBoardDataNumGet(0x80001), -0x8000, 0);
            espDrawNoSet(esp, 0x20);
            espAttrSet(esp, 9);
            espDispOff(esp);
            col = 1;
            row = 1;
            cursor = fn_1_1F2CC(col, row);
            espPosSet(esp, scr[cursor].x, scr[cursor].y);
            espDispOn(esp);
            dx = 0;
            dy = 0;
            moveTimer = 0;
            espPosSet(esp, scr[cursor].x, scr[cursor].y);
            for (i = 1; (u32)i <= 0xC; i++) {
                t = (float)i / 12.0f;
                f = (float)(sin(M_PI * (90.0f * t) / 180.0) + sin(M_PI * (180.0f * t) / 180.0));
                espScaleSet(esp, f, f);
                HuPrcVSleep();
            }
            pressedF = 0;
            do {
                if (!GwPlayer[cur].comF) {
                    btn = MBPadBtn(cur);
                    if (MBPadBtnDown(playerNo) & 0x100) {
                        aBtn = 1;
                    } else {
                        aBtn = 0;
                    }
                } else {
                    btn = 0;
                    aBtn = 0;
                    fn_1_1FF84(picks, lastKey, cursor, &btn, &aBtn);
                }
                if (moveTimer <= 0) {
                    if ((btn & 2) && col < 2) {
                        dx = 1;
                    }
                    if ((btn & 1) && col > 0) {
                        dx = -1;
                    }
                    if ((btn & 4) && row < 2) {
                        dy = 1;
                    }
                    if ((btn & 8) && row > 0) {
                        dy = -1;
                    }
                    if (dx != 0 || dy != 0) {
                        moveTimer = 10;
                        from = fn_1_1F2CC(col, row);
                        to = fn_1_1F2CC(col + dx, row + dy);
                    } else if (aBtn != 0 && work->animOn[cursor] == 0) {
                        MBAudFXPlay(0x4A9);
                        fn_1_1F1E8(cursor);
                        pressedF = 1;
                    }
                } else {
                    t = (float)--moveTimer / 10.0f;
                    MBCapsuleVecChase(t, &scr[to], &scr[from], &ofs);
                    espPosSet(esp, ofs.x, ofs.y);
                    if (t <= 0.0f) {
                        col += dx;
                        row += dy;
                        if (col >= 3) {
                            col = 2;
                        } else if (col < 0) {
                            col = 0;
                        }
                        if (row >= 3) {
                            row = 2;
                        } else if (row < 0) {
                            row = 0;
                        }
                        dx = 0;
                        dy = 0;
                        cursor = to;
                        moveTimer = 0;
                    }
                }
                GMesDispSet(gmes, 1, (--timer + 59) / 60);
                HuPrcVSleep();
            } while (timer > 0 && pressedF == 0);
            MBWinKill((s16)helpWin);
            MBWinKill((s16)win2);
            helpWin = -1;
            win2 = -1;
            espKill(esp);
            HuPrcSleep(0x12);
            if (pressedF == 0) {
                MBCapsulePlayerLosePlay(cur, 1, 0);
                MBShopVoicePlay(-1, 2);
                MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
                MBWinCreate(1, 0x16003B, 0xB);
                MBTopWinWait();
                MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
                doneF = 1;
                break;
            }
            bomb = work->tbl3F2[cursor];
            picks++;
            fn_1_20574(cursor);
            if (bomb == 1) {
                MBAudFXPlay(0x4AC);
                MBCapsulePlayerMotionSet(cur, 0, 4, 1, 0, 0x40000001, TRUE, TRUE);
                MBShopVoicePlay(-1, 2);
                MBWinCreate(1, 0x16003C, 0xB);
                MBTopWinWait();
                doneF = 1;
                break;
            }
            if (picks <= 1) {
                lastKey = bomb;
                lastCursor = cursor;
                MBShopVoicePlay(-1, 1);
                win2 = MBWinCreate(1, 0x160033, 0xB);
                MBTopWinInsertMesSet(fn_1_1F314(bomb), 0);
                MBTopWinPause();
            } else if (lastKey == bomb) {
                MBAudFXPlay(0xC);
                MBShopVoicePlay(-1, 0);
                win2 = -1;
                if (wins < 3) {
                    win2 = MBWinCreate(1, lbl_1_data_DA0[wins], 0xB);
                    MBTopWinPause();
                }
                MBCapsulePlayerWinPlay(cur, 0, 0);
                wins++;
                picks = 0;
                if (wins >= 4) {
                    doneF = 1;
                    break;
                }
            } else {
                MBAudFXPlay(0xD);
                MBCapsulePlayerLosePlay(cur, 0, 0);
                if (--lives > 0) {
                    MBShopVoicePlay(-1, 2);
                    win2 = MBWinCreate(1, 0x16003A, 0xB);
                    MBTopWinInsertMesSet(MBPlayerNameMesGet(player), 0);
                    MBWinPause((s16)win2);
                    picks = 0;
                    fn_1_1F810(lastCursor);
                    HuPrcSleep(10);
                    fn_1_1F810(cursor);
                    for (i = 0; (u32)i < 0x78; i++) {
                        if (MBPadBtnDown(playerNo) & 0x100) {
                            break;
                        }
                        HuPrcVSleep();
                    }
                    MBWinKill((s16)win2);
                    win2 = -1;
                    cur = other;
                    win2 = MBWinCreate(1, 0x160030, 0xB);
                    MBTopWinInsertMesSet(MBPlayerNameMesGet(other), 0);
                    MBTopWinInsertMesSet(MBPlayerNameMesGet(player), 1);
                    MBWinPause((s16)win2);
                } else {
                    MBShopVoicePlay(-1, 2);
                    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
                    MBWinCreate(1, 0x160039, 0xB);
                    MBTopWinWait();
                    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
                    doneF = 1;
                    break;
                }
            }
        } while (doneF == 0);
        if (wins >= 4) {
            MBShopVoicePlay(-1, 0);
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x160037, 0xB);
            MBTopWinWait();
            MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        }
        fn_1_20514();
        GMesDispSet(gmes, 2, -1);
        if (win2 != -1) {
            MBWinKill((s16)win2);
        }
        fn_1_1F674();
        MBStatusDispSetAll(TRUE);
    }
    if (compF != 0) {
        fn_1_1F674();
        MBStatusDispSetAll(TRUE);
        MBWipeSpecialFadeOutCreate(1, 30);
    }
    MBPlayerRotateStart(player, 0, 15);
    if (other >= 0) {
        MBPlayerRotateStart(other, 0, 15);
    }
    while (!MBPlayerRotateCheck(player)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
    if (bomb == 1) {
        MBShopVoicePlay(-1, 2);
        MBWinCreate(1, 0x160041, 0xB);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        W04CoinAddGrp(W04PlayerGrpGet(player), -10);
        MBCapsulePlayerLosePlay(player, 1, 0);
    } else if (wins >= 4 && GWPartyGet() != FALSE) {
        MBShopVoicePlay(-1, 0);
        if (!GWTeamFGet()) {
            MBWinCreate(1, 0x16003D, 0xB);
            MBTopWinInsertMesSet(MBPlayerNameMesGet(player), 0);
        } else {
            MBWinCreate(1, 0x16003E, 0xB);
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(W04PlayerGrpGet(player)), 0);
        }
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        if (!GWTeamFGet()) {
            MBStarGetExec(player);
        } else {
            MBStarGetTeamExec(W04PlayerGrpGet(player));
        }
    } else if (wins > 0) {
        MBShopVoicePlay(-1, 1);
        MBWinCreate(1, 0x16003F, 0xB);
        sprintf(buf1, lbl_1_data_100, wins);
        sprintf(buf2, lbl_1_data_100, lbl_1_data_DB0[wins]);
        MBTopWinInsertMesSet(MESSNUM_PTR(buf1), 0);
        MBTopWinInsertMesSet(MESSNUM_PTR(buf2), 1);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        W04CoinAddGrp(W04PlayerGrpGet(player), lbl_1_data_DB0[wins]);
        MBCapsulePlayerWinPlay(player, 1, 0);
    } else {
        MBShopVoicePlay(-1, 2);
        MBWinCreate(1, 0x160040, 0xB);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        MBCapsulePlayerLosePlay(player, 1, 0);
    }
finish:
    MBWipeSpecialFadeInCreate(1, 30);
    MBStatusDispSetAll(TRUE);
    if (other < 0) {
        MBMasuPosGet((s16)masu, &masuPos);
        MBPlayerPosSetV(playerNo, &masuPos);
        MBPlayerPosFixSnapSet(playerNo, 1);
        MBPlayerRotateStart(playerNo, 0, 1);
    } else {
        MBMasuPosGet((s16)masu, &masuPos);
        masuPos.x -= 65.0f;
        MBPlayerPosSetV(player, &masuPos);
        MBPlayerPosFixSnapSet(player, 1);
        MBPlayerRotateStart(player, 0, 1);
        MBMasuPosGet((s16)masu, &masuPos);
        masuPos.x += 65.0f;
        MBPlayerPosSetV(other, &masuPos);
        MBPlayerPosFixSnapSet(other, 1);
        MBPlayerRotateStart(other, 0, 1);
    }
    MBCameraViewWarp(playerNo, 0);
    MBCameraMotionWait();
    work->unk410 = 1;
    fn_1_1F4E4();
    fn_1_23180();
    MBWipeSpecialFadeOutCreate(1, 30);
}

void fn_1_1F198(int index, int animNo)
{
    W04WORK *work = &lbl_1_bss_A0;

    Hu3DAnmNoSet(work->animId[index], animNo);
}

void fn_1_1F1E8(int index)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04WORK *work2;
    s16 animNo;

    animNo = work->tbl3F2[index];
    work2 = &lbl_1_bss_A0;
    Hu3DAnmNoSet(work2->animId[index], animNo);
    work->animOn[index] = 1;
}

void fn_1_1F264(int index)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04WORK *work2 = &lbl_1_bss_A0;

    Hu3DAnmNoSet(work2->animId[index], 0);
    work->animOn[index] = 0;
}

extern s32 lbl_1_data_DEC[7];
extern s8 lbl_1_data_E08[2][9];
extern s8 lbl_1_data_E1A[2][9]; /* anim index order table, 9 per row (fn_1_1F708) */

void fn_1_1F340(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 i;
    s32 a;
    s32 b;
    s32 n;
    s32 tmp;

    for (i = 0, n = 0; i < 7; i++) {
        if (lbl_1_data_DEC[i] != 8) {
            work->tbl3E4[n] = lbl_1_data_DEC[i];
            n++;
        }
    }
    for (i = 0; i < 70; i++) {
        a = i % n;
        b = MBRandMod(n);
        tmp = work->tbl3E4[a];
        work->tbl3E4[a] = work->tbl3E4[b];
        work->tbl3E4[b] = tmp;
    }
    for (i = 0; i < 8; i++) {
        work->tbl3F2[i] = work->tbl3E4[i / 2];
    }
    work->tbl3F2[8] = 1;
    for (i = 0; i < 90; i++) {
        a = i % 9;
        b = MBRandMod(9);
        tmp = work->tbl3F2[a];
        work->tbl3F2[a] = work->tbl3F2[b];
        work->tbl3F2[b] = tmp;
    }
}

void fn_1_1F4E4(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (work->obj414 == NULL) {
        work->obj414 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_1F578);
        work->obj414->work[2] = MBRandMod(2);
        work->obj414->work[0] = work->obj414->work[1] = work->obj414->work[3] = 0;
    }
}

void fn_1_1F578(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04WORK *work2;
    W04WORK *work3;
    s32 anim;

    if (MBKillCheck() || obj->work[3] != 0) {
        work->obj414 = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (++obj->work[0] >= 10) {
        anim = lbl_1_data_E08[obj->work[2]][obj->work[1]];
        work2 = &lbl_1_bss_A0;
        work3 = &lbl_1_bss_A0;
        Hu3DAnmNoSet(work3->animId[anim], 0);
        work2->animOn[anim] = 0;
        obj->work[0] = 0;
        if (++obj->work[1] >= 9) {
            obj->work[3] = 1;
        }
    }
}

void fn_1_1F708(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04WORK *work2;
    W04WORK *work3;
    s32 anim;
    s16 anmNo;

    if (MBKillCheck() || obj->work[3] != 0) {
        work->obj414 = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (++obj->work[0] >= 10) {
        anim = lbl_1_data_E1A[obj->work[2]][obj->work[1]];
        work2 = &lbl_1_bss_A0;
        anmNo = work2->tbl3F2[anim];
        work3 = &lbl_1_bss_A0;
        Hu3DAnmNoSet(work3->animId[anim], (u16)anmNo);
        work2->animOn[anim] = 1;
        obj->work[0] = 0;
        if (++obj->work[1] >= 9) {
            obj->work[3] = 1;
        }
    }
}

void fn_1_1F674(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (work->obj414 == NULL) {
        work->obj414 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_1F708);
        work->obj414->work[2] = MBRandMod(2);
        work->obj414->work[0] = work->obj414->work[1] = work->obj414->work[3] = 0;
    }
}

extern s8 lbl_1_data_E2C[][9]; /* anim index rows, 9 per row (fn_1_1FBEC) */

/* obj->data of the fn_1_1FBEC object (0x10 bytes), made in fn_1_1F97C. */
typedef struct W04AnimSeq_s {
    /* 0x00 */ s32 row; /* row of lbl_1_data_E2C */
    /* 0x04 */ s32 mode; /* 0: play the anim, else stop it */
    /* 0x08 */ s32 timer; /* frames until the next step (step every 10) */
    /* 0x0C */ s32 col; /* column of lbl_1_data_E2C, 9 steps per row */
} W04ANIMSEQ;

void fn_1_1F97C(s32 mode)
{
    W04WORK *work = &lbl_1_bss_A0;
    void *mem;
    W04ANIMSEQ *seq;
    s32 a;
    s32 b;
    s32 c;
    s32 i;

    if (work->obj414 == NULL) {
        work->obj414 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_1FBEC);
        mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04ANIMSEQ), 0x10000000);
        work->obj414->data = mem;
        seq = mem;
        memset(seq, 0, sizeof(W04ANIMSEQ));
        seq->row = MBRandMod(4);
        seq->mode = mode;
        seq->timer = 0;
        seq->col = 0;
        a = MBRandMod(8) + 1;
        b = MBRandMod(8) + 1;
        c = MBRandMod(8) + 1;
        if (a == 8) {
            a = 2;
        }
        if (b == 8) {
            b = 2;
        }
        if (c == 8) {
            c = 2;
        }
        if (a == b) {
            b++;
            if (b >= 9) {
                b -= 8;
            }
        }
        if (b == c) {
            c++;
            if (c >= 9) {
                c -= 8;
            }
        }
        switch (MBRandMod(4)) {
        case 0:
            for (i = 0; i < 9; i++) {
                work->tbl3F2[i] = a;
            }
            break;
        case 1:
            for (i = 0; i < 9; i++) {
                work->tbl3F2[i] = a;
            }
            work->tbl3F2[1] = b;
            work->tbl3F2[3] = b;
            work->tbl3F2[5] = b;
            work->tbl3F2[7] = b;
            break;
        case 2:
            work->tbl3F2[0] = a;
            work->tbl3F2[4] = a;
            work->tbl3F2[8] = a;
            work->tbl3F2[2] = a;
            work->tbl3F2[6] = a;
            work->tbl3F2[1] = b;
            work->tbl3F2[5] = b;
            work->tbl3F2[3] = c;
            work->tbl3F2[7] = c;
            break;
        default:
            work->tbl3F2[0] = a;
            work->tbl3F2[1] = a;
            work->tbl3F2[2] = a;
            work->tbl3F2[3] = b;
            work->tbl3F2[4] = b;
            work->tbl3F2[5] = b;
            work->tbl3F2[6] = c;
            work->tbl3F2[7] = c;
            work->tbl3F2[8] = c;
            break;
        }
    }
}

void fn_1_1FBEC(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04WORK *work2;
    W04WORK *work3;
    W04WORK *work4;
    W04WORK *work5;
    W04ANIMSEQ *seq;
    s16 anmNo;
    s32 anim;
    s32 anim2;

    seq = obj->data;
    if (MBKillCheck() || obj->work[3] != 0 || work->unk410 == 0) {
        work->obj414 = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (++seq->timer >= 10) {
        if (seq->mode == 0) {
            anim = lbl_1_data_E2C[seq->row][seq->col];
            work2 = &lbl_1_bss_A0;
            anmNo = work2->tbl3F2[anim];
            work4 = &lbl_1_bss_A0;
            Hu3DAnmNoSet(work4->animId[anim], (u16)anmNo);
            work2->animOn[anim] = 1;
        } else {
            anim2 = lbl_1_data_E2C[seq->row][seq->col];
            work3 = &lbl_1_bss_A0;
            work5 = &lbl_1_bss_A0;
            Hu3DAnmNoSet(work5->animId[anim2], 0);
            work3->animOn[anim2] = 0;
        }
        seq->timer = 0;
        if (++seq->col >= 9) {
            obj->work[3] = 1;
        }
    }
}

void fn_1_1F8BC(OMOBJ *obj)
{
    W04WORK *work2;
    W04WORK *work3;
    s32 idx;

    if (MBKillCheck() || obj->work[3] != 0) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (++obj->work[0] > 5) {
        idx = obj->work[2];
        work2 = &lbl_1_bss_A0;
        work3 = &lbl_1_bss_A0;
        Hu3DAnmNoSet(work3->animId[idx], 0);
        work2->animOn[idx] = 0;
        obj->work[3] = 1;
    }
}

void fn_1_1F810(s32 index)
{
    W04WORK *work2;
    W04WORK *work3;
    OMOBJ *obj;
    s16 anmNo;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_1F8BC);
    work2 = &lbl_1_bss_A0;
    anmNo = work2->tbl3F2[index];
    work3 = &lbl_1_bss_A0;
    Hu3DAnmNoSet(work3->animId[index], (u16)anmNo);
    work2->animOn[index] = 1;
    obj->work[2] = index;
    obj->work[0] = obj->work[1] = obj->work[3] = 0;
}

void fn_1_1FD68(s32 player)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 k;
    s32 pick;
    s32 tmp;
    void *mem;
    W04PickBuf *buf;
    s32 order[9];
    s32 i;

    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04PickBuf), 0x10000000);
    buf = work->buf418 = mem;
    memset(buf, 0, sizeof(W04PickBuf));
    buf->player = player;
    buf->comDif = GwPlayer[player].comDif;
    buf->count = buf->comDif * 2 + 3;
    if (buf->count > 9) {
        buf->count = 9;
    }
    buf->head = 0;
    buf->phase = 0;
    buf->timer = 0;
    buf->duration = 0;
    buf->pick = -1;
    buf->counter = 0;
    buf->counterMax = 0;
    for (i = 0; i < 9; i++) {
        buf->entry[i].key = -1;
        buf->entry[i].anmNo = -1;
    }
    for (i = 0; i < 9; i++) {
        buf->slotAnm[i] = -1;
    }
    for (i = 0; i < 9; i++) {
        order[i] = i;
    }
    for (i = 0; i < 9; i++) {
        k = i % 9;
        pick = MBRandMod(9);
        tmp = order[k];
        order[k] = order[pick];
        order[pick] = tmp;
    }
    for (i = 0; i < 9; i++) {
        fn_1_20574(order[i]);
    }
    for (i = 0; i < 9; i++) {
        if (work->tbl3F2[i] == 1) {
            fn_1_20574(i);
        }
    }
}

void fn_1_1FF84(s32 arg0, s32 arg1, s32 arg2, s32 *arg3, s32 *arg4)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04PickBuf *buf;
    s32 i;
    s32 ncand;
    s32 j;
    s32 ax;
    s32 ay;
    s32 bx;
    s32 by;
    s32 found;
    s32 pending;
    s32 pick;
    s32 t;
    s8 cand[9];

    buf = work->buf418;
    found = 0;
    pending = 0;
    if (work->buf418 == NULL) {
        return;
    }
    switch (buf->phase) {
    case 0:
        for (i = 0; i < 9; i++) {
            buf->slotAnm[i] = -1;
        }
        for (i = 0; i < buf->count; i++) {
            if (buf->entry[i].key != -1 && buf->entry[i].anmNo != -1) {
                buf->slotAnm[buf->entry[i].key] = buf->entry[i].anmNo;
            }
        }
        buf->phase++;
        buf->timer = 0;
        buf->duration = MBRandMod(10) + 5 + (4 - buf->comDif) * 3;
        buf->counter = 0;
        buf->counterMax = MBRandMod(4 - buf->comDif);
        if (arg0 == 0) {
            for (i = 0; i < 8; i++) {
                if (buf->slotAnm[i] == -1 || work->animOn[i] != 0) {
                    continue;
                }
                for (j = i + 1; j < 9; j++) {
                    if (work->animOn[j] == 0) {
                        if (buf->slotAnm[i] == buf->slotAnm[j]) {
                            buf->pick = j;
                            found = 1;
                        }
                        if (found) {
                            break;
                        }
                    }
                }
                if (found) {
                    break;
                }
            }
            if (!found) {
                pending = 1;
            }
        } else {
            for (i = 0; i < 9; i++) {
                if (buf->slotAnm[i] == arg1 && work->animOn[i] == 0) {
                    break;
                }
            }
            if (i < 9) {
                buf->pick = i;
            } else {
                pending = 1;
            }
        }
        if (pending) {
            for (i = 0, ncand = 0; i < 9; i++) {
                if (buf->slotAnm[i] == -1 && work->animOn[i] == 0) {
                    cand[ncand] = i;
                    ncand++;
                }
            }
            if (ncand > 0) {
                buf->pick = cand[MBRandMod(ncand)];
            } else {
                for (i = 0, ncand = 0; i < 9; i++) {
                    if (work->animOn[i] == 0) {
                        cand[ncand] = i;
                        ncand++;
                    }
                }
                buf->pick = cand[MBRandMod(ncand)];
            }
        }
        break;
    case 1:
        if (++buf->timer >= buf->duration) {
            buf->phase++;
            buf->timer = 0;
            buf->duration = MBRandMod(15) + 5 + (4 - buf->comDif) * 3;
        }
        break;
    case 2:
        if (++buf->timer >= buf->duration) {
            *arg3 = lbl_1_data_E50[MBRandMod(4)];
            buf->timer = 0;
            buf->duration = MBRandMod(15) + 5 + (4 - buf->comDif) * 3;
            if (++buf->counter >= buf->counterMax) {
                buf->phase++;
            }
        }
        break;
    case 3:
        ax = arg2 % 3;
        ay = arg2 / 3;
        pick = buf->pick;
        bx = pick % 3;
        by = pick / 3;
        if (ax == bx && ay == by) {
            buf->phase++;
            buf->timer = 0;
            buf->duration = MBRandMod(15) + 5 + (4 - buf->comDif) * 3;
        } else {
            if (++buf->timer >= buf->duration) {
                if (ay > by) {
                    *arg3 = 8;
                } else if (ay < by) {
                    *arg3 = 4;
                }
                if (ax > bx) {
                    *arg3 = 1;
                } else if (ax < bx) {
                    *arg3 = 2;
                }
                buf->timer = 0;
                buf->duration = MBRandMod(15) + 5 + (4 - buf->comDif) * 3;
            }
        }
        break;
    case 4:
        if (++buf->timer >= buf->duration) {
            *arg4 = 0x100;
            buf->phase = 0;
            buf->timer = 0;
        }
        fn_1_2070C();
        break;
    }
}

void fn_1_2070C(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04PickBuf *buf = work->buf418;
    s32 count;
    s32 i;
    s32 last;

    if (work->buf418 == NULL) {
        return;
    }
    for (i = 0, count = 0; i < 9; i++) {
        if (buf->slotAnm[i] == -1) {
            last = i;
            count++;
        }
    }
    if (count == 1) {
        fn_1_20574(last);
    }
}

#pragma dont_inline on
void fn_1_1CC5C(s32 index, s32 player, s32 *arg2)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04PlayerBuf *buf;

    buf = work->buf384[index];
    if (buf == NULL) {
        return;
    }
    switch (buf->phase) {
    case 0:
        buf->phase++;
        buf->timer = 0;
        buf->duration = 5 - buf->comDif * MBRandMod(5);
        break;
    case 1:
        if (++buf->timer >= buf->duration) {
            buf->phase++;
            buf->timer = 0;
            buf->duration = (s32)((f32)(s32)(0.7f * (f32)player) + (0.3f * (f32)player) * ((4.0f - (f32)buf->comDif) + 0.1f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f)));
        }
        break;
    case 2:
        *arg2 = 0x100;
        if (++buf->timer >= buf->duration) {
            buf->phase++;
            buf->timer = 0;
            buf->duration = (s32)((f32)(s32)(0.9f * (f32)player) + (0.2f * (f32)player) * ((4.0f - (f32)buf->comDif) + 0.1f * ((f32)MBRandMod(0x10000000) * 3.7252903e-09f)));
        }
        break;
    case 3:
        if (++buf->timer >= buf->duration) {
            buf->phase = 0;
            buf->timer = 0;
            buf->duration = 0;
        }
        break;
    }
}

void fn_1_1D024(s32 index)
{
    W04WORK *work = &lbl_1_bss_A0;
    void *mem;
    void *mem2;

    mem = work->buf384[index];
    if (mem != NULL) {
        if (work->buf384[index]) {
            mem2 = work->buf384[index];
            HuMemDirectFree(mem2);
        }
        work->buf384[index] = NULL;
    }
}
#pragma dont_inline reset

#define W04_179B8_RND() ((float)MBRandMod(0x10000000) * 3.7252903e-09f)

/* .data 0xC0C: flags searched with MBMasuFlagFindPath(-1, flag), one per player */
static u32 w04_179B8_data_C0C[2] = { 0x20000000, 0x10000000 };
/* .data 0xC14: side sign per player */
static float w04_179B8_data_C14[2] = { -1.0f, 1.0f };
/* .data 0xC48: hook object names on the shuttle, [playerCount - 1][player] */
static char *w04_179B8_data_C48[2][2] = {
    { "s_position_h", "s_position_h" },
    { "s_position_h_l", "s_position_h_r" },
};
/* .data 0xC78: shuttle hook names the players ride, [playerCount - 1][player] */
static char *w04_179B8_data_C78[2][2] = {
    { "pilot_h_c", "pilot_h_c" },
    { "pilot_h_l", "pilot_h_r" },
};
/* .data 0xC88: score weight per player count */
static float w04_179B8_data_C88[2] = { 0.65f, 0.55f };
/* .data 0xC90: number of coin/model drops per player count */
static s32 w04_179B8_data_C90[2] = { 11, 11 };

extern void MBCameraPlayerViewSet(s16 playerNo, const HuVecF *rot, const HuVecF *offset, float zoom, float fov, s16 maxTime);
extern int MBCapsuleExplodeEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, float size, float angleStep, float fadeStep, GXColor color);
extern OMOBJ *MBCapsuleExplodeEffCreate(void);
extern void MBCapsuleExplodeEffKill(OMOBJ *obj);
extern BOOL MBPadBtnAOther(int no);
extern void MBPlayerCmdCallPush(int playerNo, void *func, s32 arg1, s32 arg2);
extern void MBPlayerCmdMoveToPush(int playerNo, int type, int time, float x, float y, float z);
float MBPlayerMotionMaxTimeGet(int playerNo);
float MBPlayerMotionTimeGet(int playerNo);
void MBPlayerMotionTimeSet(int playerNo, float time);
extern void MBStarGetExec(int playerNo);
extern void MBStarGetTeamExec(int grpNo);

void fn_1_179B8(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    int player[2];
    int masuIds[2];
    int maxT[2];
    int cnt[2];
    float animT[2];
    float speedAvg[2];
    int btnF[2];
    HuVecF playerPos[2];
    HuVecF diff[2];
    HuVecF masuPos[2];
    HuVecF basePos;
    HuVecF hostPos;
    HuVecF rot;
    HuVecF vel;
    HuVecF pos;
    HuVecF effPos;
    int mot[2][2];
    Mtx mtx;
    char buf[16];
    int win;
    OMOBJ *explodeEff;
    GXColor color;
    int host;
    int count;
    int skipF = 0;
    int choice;
    int seNo;
    int j;
    int timer;
    s32 btn;
    int gmes;
    s32 i;
    float f25;
    float f26;
    float f27;
    float f29;
    float f28;
    float f31;
    float f30;

    MBWipeSpecialFadeInCreate(1, 30);
    MBStatusDispSetAll(FALSE);
    MBMasuPosGet(masuId, &basePos);
    player[0] = playerNo;
    if ((player[1] = (s16)MBPlayerOtherGet(player[0])) >= 0) {
        count = 2;
    } else {
        count = 1;
    }
    for (i = 0; i < count; i++) {
        masuIds[i] = (s16)MBMasuFlagFindPath(-1, w04_179B8_data_C0C[i]);
        MBMasuPosGet((s16)masuIds[i], &masuPos[i]);
        MBPlayerPosGet(player[i], &playerPos[i]);
        PSVECSubtract(&playerPos[i], &basePos, &diff[i]);
        MBPlayerCmdProcCreate(player[i]);
        MBPlayerCmdProcStart(player[i]);
        MBPlayerRotSet(player[i], 0.0f, 180.0f, 0.0f);
        mot[i][0] = MBPlayerMotionCreate(player[i], 0xAA009E);
        mot[i][1] = MBPlayerMotionCreate(player[i], 0xAA004C);
    }
    host = fn_1_23038(1, 2);
    MBMotionSet(host, 1, 0x40000001);
    hostPos = masuPos[0];
    hostPos.x = basePos.x;
    MBModelPosSetV(host, &hostPos);
    explodeEff = MBCapsuleExplodeEffCreate();
    MBCameraViewWarp(playerNo, 1);
    MBCameraMotionWait();
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != player[0] && i != player[1]) {
            MBPlayerDispSet(i, FALSE);
        }
    }
    MBMotionTimeSet(work->shuttle[1], 0.0f);
    MBMotionSpeedSet(work->shuttle[1], 0.0f);
    MBModelPosSet(work->model22, 0.0f, 3000.0f, 0.0f);
    MBWipeSpecialFadeOutCreate(1, 30);
    do {
        MBShopVoicePlay(-1, 1);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreateChoice(2, 0x16004C, 0xB, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceLeftSet();
        }
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        choice = MBTopWinChoiceGet();
        if (choice == 2) {
            MBScrollExec(playerNo, FALSE);
        }
    } while (choice == 2);
    if (choice != 0 || choice == -1) {
        MBShopVoicePlay(-1, 2);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x160057, 0xB);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        goto finish;
    }
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        skipF = 1;
        MBWipeSpecialFadeInCreate(1, 30);
        choice = GwPlayer[player[0]].comDif * 2 + MBRandMod(3);
        if (GWTeamFGet()) {
            choice <<= 1;
        }
        if (choice > 13) {
            choice = 13;
        }
        work->coinCnt[0] = 0;
        work->coinCnt[1] = 0;
        for (i = 0; i < choice; i++) {
            if (i == 6) {
                work->coinCnt[0] += 5;
            } else if (i == 12) {
                work->coinCnt[1]++;
            } else {
                work->coinCnt[0]++;
            }
        }
        goto payout;
    }
    if (count == 1) {
        pos.x = pos.z = 0.0f;
        pos.y = 100.0f;
        rot.x = -10.0f;
        rot.y = rot.z = 0.0f;
        MBCameraMasuViewSet((s16)masuIds[0], &rot, &pos, 1700.0f, -1.0f, 30);
    } else {
        pos.x = 0.0f;
        pos.z = -500.0f;
        pos.y = 200.0f;
        rot.x = -10.0f;
        rot.y = rot.z = 0.0f;
        MBCameraMasuViewSet(masuId, &rot, &pos, 2200.0f, -1.0f, 30);
    }
    for (i = 0; i < count; i++) {
        MBPlayerPosFixSnapSet(player[i], 0);
        pos.x = basePos.x + 100.0f * w04_179B8_data_C14[i];
        pos.y = basePos.y;
        pos.z = -300.0f + basePos.z;
        MBPlayerCmdMoveToVPush(player[i], 4, 0, &pos);
        pos.x = hostPos.x + 100.0f * w04_179B8_data_C14[i];
        pos.y = hostPos.y;
        pos.z = hostPos.z;
        MBPlayerCmdMoveToVPush(player[i], 4, 0, &pos);
        pos = masuPos[i];
        MBPlayerCmdMoveToVPush(player[i], 4, 0, &pos);
        MBPlayerCmdAngleSetPush(player[i], 0.0f);
    }
    for (i = 0; i < count; i++) {
        MBPlayerCmdProcWait(player[i]);
        MBPlayerMotionShiftSet(player[i], mot[i][0], 0.0f, 8.0f, 0x40000001);
        fn_1_1CBA0(i, player[i]);
    }
    if (count == 1) {
        MBMotionShiftSet(host, 2, 0.0f, 8.0f, 0x40000001);
        for (i = 1; (u32)i < 30; i++) {
            f30 = (float)i / 30.0f;
            MBModelRotSet(host, 0.0f, MBCapsuleAngleSumLerp(f30, 0.0f, -45.0f), 0.0f);
            if (i % 10 == 0) {
                MBShopVoicePlay(-1, 3);
            }
            HuPrcVSleep();
        }
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
    }
    MBShopVoicePlay(-1, 1);
    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x16004D, 0xB);
    MBTopWinWait();
    MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
    for (i = 0; i < count; i++) {
        f30 = MBPlayerMotionTimeGet(player[i]);
        MBPlayerMotionSet(player[i], mot[i][1], 0);
        maxT[i] = (s32)MBPlayerMotionMaxTimeGet(player[i]);
        MBPlayerMotionSet(player[i], mot[i][0], 0x40000001);
        MBPlayerMotionTimeSet(player[i], f30);
        animT[i] = 0.0f;
        cnt[i] = 0;
        speedAvg[i] = 0.0f;
    }
    f25 = MBMotionMaxTimeGet(work->pump[0]);
    timer = 600;
    f27 = 0.0f;
    win = MBWinCreateHelp(0x160058);
    MBWinPadStkInsertMesSet(win, 3, 0);
    gmes = GMesCreate(1, timer / 60, -1, -1);
    HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
    do {
        for (i = 0; i < count; i++) {
            btnF[i] = 0;
            if (!GwPlayer[player[i]].comF) {
                btn = MBPadBtnAOther(player[i]);
            } else {
                btn = 0;
                fn_1_1CC5C(i, maxT[i], &btn);
            }
            if (btn) {
                if (cnt[i] <= 0) {
                    MBAudFXPlay(0x4AD);
                }
                if (animT[i] < (float)maxT[i]) {
                    cnt[i]++;
                    btnF[i] = 1;
                    animT[i] += 1.0f;
                    if (animT[i] > (float)maxT[i]) {
                        animT[i] = (float)maxT[i];
                    }
                    MBPlayerMotionSet(player[i], mot[i][1], 0);
                    MBPlayerMotionTimeSet(player[i], animT[i]);
                    f30 = animT[i] / (float)maxT[i];
                    MBMotionTimeSet(work->pump[i], f30 * f25);
                    f27 = f27 + w04_179B8_data_C88[count - 1] * ((float)cnt[i] / (float)maxT[i]);
                }
            } else {
                cnt[i] = 0;
                if (animT[i] > 0.0f) {
                    animT[i] -= 1.0f;
                    if (animT[i] <= 0.0f) {
                        MBPlayerMotionShiftSet(player[i], mot[i][0], 0.0f, 1.0f, 0x40000001);
                        animT[i] = 0.0f;
                    } else {
                        MBPlayerMotionSet(player[i], mot[i][1], 0);
                        MBPlayerMotionTimeSet(player[i], animT[i]);
                    }
                    f30 = animT[i] / (float)maxT[i];
                    MBMotionTimeSet(work->pump[i], f30 * f25);
                }
            }
            f30 = (float)sin(3.141592653589793 * (90.0f * ((float)cnt[i] / (float)maxT[i])) / 180.0);
            speedAvg[i] = speedAvg[i] + 0.1f * (f30 - speedAvg[i]);
            MBMotionSpeedSet(work->shuttleB[i], 0.5f + speedAvg[i]);
            if (btnF[i]) {
                MBModelAttrSet(work->shuttleB[i], 0x40000001);
            } else {
                MBModelAttrReset(work->shuttleB[i], 0x40000001);
            }
        }
        GMesDispSet(gmes, 1, (--timer + 59) / 60);
        HuPrcVSleep();
    } while (timer > 0);
    for (i = 0; i < count; i++) {
        fn_1_1D024(i);
    }
    MBModelAttrReset(work->shuttleB[0], 0x40000001);
    MBModelAttrReset(work->shuttleB[1], 0x40000001);
    if (f27 > 150.0f) {
        f27 = 150.0f;
    }
    if (GWPartyGet() == FALSE && f27 > 100.0f) {
        f27 = 100.0f;
    }
    MBWinKill((s16)win);
    GMesDispSet(gmes, 2, -1);
    for (i = 0; i < count; i++) {
        MBPlayerMotionShiftSet(player[i], 1, 0.0f, 8.0f, 0x40000001);
    }
    MBShopVoicePlay(-1, 1);
    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x16004E, 0xB);
    MBTopWinWait();
    MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
    pos.x = pos.z = 0.0f;
    pos.y = 700.0f;
    MBCameraModelViewSet(work->shuttle[0], NULL, &pos, 3500.0f, -1.0f, 60);
    for (i = 0; i < count; i++) {
        pos.x = masuPos[i].x;
        pos.y = masuPos[i].y;
        pos.z = -250.0f + masuPos[i].z;
        MBPlayerCmdMoveToVPush(player[i], 4, 0, &pos);
        pos.x = masuPos[i].x + -0.25f * (100.0f * w04_179B8_data_C14[i]);
        pos.y = 150.0f + masuPos[i].y;
        pos.z = -300.0f + masuPos[i].z;
        MBPlayerCmdMoveToVPush(player[i], 5, 0, &pos);
        pos.x = masuPos[i].x;
        pos.y = 350.0f + masuPos[i].y;
        pos.z = -400.0f + masuPos[i].z;
        MBPlayerCmdMoveToVPush(player[i], 5, 0, &pos);
        pos.x = masuPos[i].x;
        pos.y = 700.0f + masuPos[i].y;
        pos.z = -410.0f + masuPos[i].z;
        MBPlayerCmdMoveToVPush(player[i], 6, 0, &pos);
        MBPlayerCmdMoveToObjPush(player[i], 5, 0, work->shuttle[1], w04_179B8_data_C48[count - 1][i]);
        MBPlayerCmdAngleSetPush(player[i], 0.0f);
    }
    MBModelRotGet(host, &rot);
    for (i = 1; (u32)i < 30; i++) {
        f30 = (float)i / 30.0f;
        MBModelRotSet(host, 0.0f, MBCapsuleAngleSumLerp(f30, rot.y, 180.0f), 0.0f);
        if (i % 10 == 0) {
            MBShopVoicePlay(-1, 3);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < count; i++) {
        MBPlayerCmdProcWait(player[i]);
    }
    MBMotionSpeedSet(work->shuttle[1], 1.0f);
    while (!MBMotionEndCheck(work->shuttle[1])) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    for (i = 0; i < count; i++) {
        MBPlayerPosGet(player[i], &pos);
        MBPlayerCmdMoveToPush(player[i], 8, 1, pos.x, pos.y - 500.0f, pos.z);
        Hu3DModelObjMtxGet(MBModelIDGet(work->shuttle[0]), w04_179B8_data_C78[count - 1][i], mtx);
        MBPlayerCmdMoveToPush(player[i], 8, 1, mtx[0][3], mtx[1][3] - 200.0f, mtx[2][3]);
        work->hookOffset[i].x = work->hookOffset[i].z = 0.0f;
        switch (GwPlayer[player[i]].charNo) {
        case 2:
        case 5:
            work->hookOffset[i].y = -40.0f;
            break;
        case 3:
            work->hookOffset[i].y = -20.0f;
            break;
        case 6:
            work->hookOffset[i].y = -15.000001f;
            break;
        case 7:
        case 9:
            work->hookOffset[i].y = 30.000002f;
            break;
        default:
            break;
        }
        sprintf(work->hookName[i], "%s", w04_179B8_data_C78[count - 1][i]);
        work->pushF[i] = 0;
        MBPlayerCmdCallPush(player[i], fn_1_1B9AC, W04PlayerGrpGet(player[i]), i);
    }
    for (i = 0; i < count; i++) {
        while (work->pushF[i] < 1) {
            HuPrcVSleep();
        }
    }
    MBShopVoicePlay(-1, 1);
    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x16004F, 0xB);
    MBTopWinWait();
    MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
    fn_1_1BB5C();
    for (j = 0; j < w04_179B8_data_C90[count - 1]; j++) {
        f30 = (float)j / (float)w04_179B8_data_C90[count - 1];
        Hu3DModelObjMtxGet(MBModelIDGet(work->shuttle[0]), w04_179B8_data_C78[0][0], mtx);
        pos.x = mtx[0][3];
        pos.y = mtx[1][3];
        pos.z = mtx[2][3];
        pos.y = pos.y + (1000.0f + 1700.0f * f30);
        if (j != 6) {
            fn_1_1C4A0(0, &pos);
        } else {
            fn_1_1C4A0(1, &pos);
        }
    }
    MBPlayerPosGet(player[0], &pos);
    pos.y += 2800.0f;
    pos.x = hostPos.x;
    fn_1_1C4A0(2, &pos);
    MBAudFXPlay(0x4AE);
    omVibrate((s16)player[0], 60, 20, 0);
    if (player[1] >= 0) {
        omVibrate((s16)player[1], 60, 20, 0);
    }
    MBCameraQuakeSet(90, 50.0f);
    for (i = 0; (u32)i < 60; i++) {
        f31 = (float)i / 60.0f;
        for (j = 0; j < (s32)(10.0f * f31) + 5; j++) {
            f30 = 0.75f * (100.0f * (0.5f * W04_179B8_RND()));
            f29 = 360.0f * W04_179B8_RND();
            f28 = 0.05f * (100.0f * (0.5f * f31 + W04_179B8_RND()));
            effPos.x = hostPos.x + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            effPos.y = (100.0f + hostPos.y) + 100.0f * (0.5f * W04_179B8_RND());
            effPos.z = (100.0f + hostPos.z) + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            vel.x = (float)(f28 * sin(3.141592653589793 * f29 / 180.0));
            vel.y = 0.0f;
            vel.z = (float)(f28 * cos(3.141592653589793 * f29 / 180.0));
            color.r = color.g = color.b = color.a = 0xC0;
            MBCapsuleExplodeEffAdd(explodeEff, effPos, vel, 100.0f * (2.0f + 0.5f * (-0.5f + W04_179B8_RND())), (-0.5f + W04_179B8_RND()), (0.33f + 0.2f * W04_179B8_RND()), color);
        }
        HuPrcVSleep();
    }
    timer = (s32)(600.0f * (f27 / 150.0f));
    if ((u32)timer < 60) {
        timer = 60;
    }
    f26 = 3000.0f * (f27 / 150.0f);
    work->coinCnt[0] = 0;
    work->coinCnt[1] = 0;
    if (!(f27 > 10.0f)) {
        goto lose;
    }
    omVibrate((s16)player[0], 30, 7, 3);
    if (player[1] >= 0) {
        omVibrate((s16)player[1], 30, 7, 3);
    }
    MBCameraQuakeSet(60, 400.0f);
    for (i = 0; (u32)i < 30; i++) {
        f31 = (float)i / 30.0f;
        for (j = 0; j < 10; j++) {
            f30 = 0.75f * (100.0f * (0.5f * W04_179B8_RND()));
            f29 = 360.0f * W04_179B8_RND();
            f28 = 0.05f * (100.0f * (1.0f + W04_179B8_RND()));
            effPos.x = hostPos.x + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            effPos.y = (100.0f + hostPos.y) + 100.0f * (0.5f * W04_179B8_RND());
            effPos.z = (100.0f + hostPos.z) + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            vel.x = (float)(f28 * sin(3.141592653589793 * f29 / 180.0));
            vel.y = 0.0f;
            vel.z = (float)(f28 * cos(3.141592653589793 * f29 / 180.0));
            color.r = color.g = color.b = color.a = 0xC0;
            MBCapsuleExplodeEffAdd(explodeEff, effPos, vel, 100.0f * (3.5f + 0.5f * (-0.5f + W04_179B8_RND())), (-0.5f + W04_179B8_RND()), (0.33f + 0.2f * W04_179B8_RND()), color);
        }
        HuPrcVSleep();
    }
    MBCameraQuakeSet(timer / 2, 200.0f);
    seNo = MBAudFXPlay(0x4AF);
    omVibrate((s16)player[0], (s16)timer, 20, 0);
    if (player[1] >= 0) {
        omVibrate((s16)player[1], (s16)timer, 20, 0);
    }
    for (i = 1; i < timer; i++) {
        f30 = (float)i / (float)timer;
        f31 = (float)(0.20000000298023224 + cos(3.141592653589793 * (90.0f * f30) / 180.0));
        if (i == timer / 2) {
            MBCameraQuakeSet(timer / 3, 100.0f);
        }
        pos.x = work->shuttlePos.x;
        pos.y = (float)((double)work->shuttlePos.y + (double)f26 * sin(3.141592653589793 * (90.0f * f30) / 180.0));
        pos.z = work->shuttlePos.z;
        MBModelPosSetV(work->shuttle[0], &pos);
        for (j = 0; j < 10; j++) {
            f30 = 0.75f * (100.0f * (0.5f * W04_179B8_RND()));
            f29 = 360.0f * W04_179B8_RND();
            f28 = 0.05f * (100.0f * (1.0f + W04_179B8_RND()));
            effPos.x = pos.x + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            effPos.y = (100.0f + pos.y) + 100.0f * (0.5f * W04_179B8_RND());
            effPos.z = (300.0f + pos.z) + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            vel.x = (float)(f31 * (f28 * sin(3.141592653589793 * f29 / 180.0)));
            vel.y = f31 * (-0.5f * (100.0f * (0.5f + 0.25f * W04_179B8_RND())));
            vel.z = (float)(f31 * (f28 * cos(3.141592653589793 * f29 / 180.0)));
            color.r = color.g = color.b = color.a = 192.0f * f31;
            MBCapsuleExplodeEffAdd(explodeEff, effPos, vel, f31 * (100.0f * (3.5f + 0.5f * (-0.5f + W04_179B8_RND()))), (-0.5f + W04_179B8_RND()), (0.33f + 0.2f * W04_179B8_RND()), color);
        }
        HuPrcVSleep();
    }
    if (seNo >= 0) {
        MBAudFXStop(seNo);
    }
    seNo = -1;
    if (work->coinCnt[1] <= 0) {
        HuPrcSleep(30);
        MBCameraFocusReset();
        for (i = 0; i < timer / 3; i++) {
            f30 = 1.0f - (float)i / (float)timer;
            pos.x = work->shuttlePos.x;
            pos.y = (float)((double)work->shuttlePos.y + (double)f26 * sin(3.141592653589793 * (90.0f * f30) / 180.0));
            pos.z = work->shuttlePos.z;
            MBModelPosSetV(work->shuttle[0], &pos);
            HuPrcVSleep();
        }
    } else {
        MBCameraFocusReset();
        MBCameraQuakeSet(timer / 3, 200.0f);
        seNo = MBAudFXPlay(0x4AF);
        omVibrate((s16)player[0], (s16)(timer / 3), 20, 0);
        if (player[1] >= 0) {
            omVibrate((s16)player[1], (s16)(timer / 3), 20, 0);
        }
        for (i = 1; i < timer / 3; i++) {
            f30 = (float)sin(3.141592653589793 * (90.0f * ((float)i / (float)timer)) / 180.0);
            f31 = (float)cos(3.141592653589793 * (90.0f * f30) / 180.0);
            pos.x = work->shuttlePos.x;
            pos.y = (float)((double)(work->shuttlePos.y + f26)
                + (double)f26 * sin(3.141592653589793 * (90.0f * f30) / 180.0));
            pos.z = work->shuttlePos.z;
            MBModelPosSetV(work->shuttle[0], &pos);
            for (j = 0; j < 10; j++) {
            f30 = 0.75f * (100.0f * (0.5f * W04_179B8_RND()));
            f29 = 360.0f * W04_179B8_RND();
            f28 = 0.05f * (100.0f * (1.0f + W04_179B8_RND()));
            effPos.x = pos.x + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            effPos.y = (100.0f + pos.y) + 100.0f * (0.5f * W04_179B8_RND());
            effPos.z = (300.0f + pos.z) + 100.0f * (2.0f * (-0.5f + W04_179B8_RND()));
            vel.x = (float)(f31 * (f28 * sin(3.141592653589793 * f29 / 180.0)));
            vel.y = f31 * (-0.5f * (100.0f * (0.5f + 0.25f * W04_179B8_RND())));
            vel.z = (float)(f31 * (f28 * cos(3.141592653589793 * f29 / 180.0)));
            color.r = color.g = color.b = color.a = 192.0f * f31;
            MBCapsuleExplodeEffAdd(explodeEff, effPos, vel, f31 * (100.0f * (3.5f + 0.5f * (-0.5f + W04_179B8_RND()))), (-0.5f + W04_179B8_RND()), (0.33f + 0.2f * W04_179B8_RND()), color);
        }
            HuPrcVSleep();
        }
        if (seNo >= 0) {
            MBAudFXStop(seNo);
        }
        seNo = -1;
    }
    MBWipeSpecialFadeInCreate(1, 30);
    MBStatusDispSetAll(TRUE);
    MBModelPosSetV(work->shuttle[0], &work->shuttlePos);
    HuPrcVSleep();
payout:
    for (i = 0; i < count; i++) {
        work->pushF[i] = 2;
    }
    for (i = 0; i < count; i++) {
        if (i == 0) {
            pos.x = hostPos.x - 175.0f;
        } else {
            pos.x = hostPos.x - 50.0f;
        }
        pos.y = hostPos.y;
        if (i == 0) {
            pos.z = hostPos.z;
        } else {
            pos.z = 75.0f + hostPos.z;
        }
        MBPlayerCmdMoveToVPush(player[i], 4, 1, &pos);
        MBPlayerCmdAngleSetPush(player[i], 0.0f);
    }
    for (i = 0; i < count; i++) {
        MBPlayerCmdProcWait(player[i]);
    }
    if (count == 1) {
        pos.x = pos.z = 0.0f;
        pos.y = 100.0f;
        rot.x = -10.0f;
        rot.y = rot.z = 0.0f;
        MBCameraPlayerViewSet((s16)player[0], &rot, &pos, 1700.0f, -1.0f, -1);
        MBModelRotSet(host, 0.0f, -45.0f, 0.0f);
    } else {
        pos.x = 0.0f;
        pos.z = -500.0f;
        pos.y = 200.0f;
        rot.x = -10.0f;
        rot.y = rot.z = 0.0f;
        MBCameraMasuViewSet(masuId, &rot, &pos, 2200.0f, -1.0f, -1);
        MBModelRotSet(host, 0.0f, -45.0f, 0.0f);
        MBModelPosGet(host, &pos);
        pos.x += 150.0f;
        MBModelPosSetV(host, &pos);
    }
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(1, 30);
    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
    if (work->coinCnt[0] == 0 && work->coinCnt[1] == 0) {
        MBShopVoicePlay(-1, 2);
        MBWinCreate(1, 0x160056, 0xB);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        MBCapsulePlayerLosePlay(player[0], 1, 0);
    } else if (work->coinCnt[1] == 0) {
        MBShopVoicePlay(-1, 1);
        if (GWTeamFGet()) {
            if (work->coinCnt[0] < 12) {
                MBWinCreate(1, 0x160052, 0xB);
            } else {
                MBWinCreate(1, 0x160053, 0xB);
            }
        } else {
            if (work->coinCnt[0] < 12) {
                MBWinCreate(1, 0x160054, 0xB);
            } else {
                MBWinCreate(1, 0x160055, 0xB);
            }
        }
        sprintf(buf, lbl_1_data_100, work->coinCnt[0]);
        MBTopWinInsertMesSet(MESSNUM_PTR(buf), 0);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        W04CoinPay(work->coinCnt[0], player[0]);
        MBCapsulePlayerWinPlay(player[0], 1, 0);
    } else {
        MBShopVoicePlay(-1, 0);
        MBWinCreate(1, 0x160050, 0xB);
        sprintf(buf, lbl_1_data_100, work->coinCnt[0]);
        MBTopWinInsertMesSet(MESSNUM_PTR(buf), 0);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        if (work->coinCnt[0] > 0) {
            W04CoinPay(work->coinCnt[0], player[0]);
            MBCapsulePlayerWinPlay(player[0], 1, 0);
        }
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreate(1, 0x160051, 0xB);
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        if (!GWTeamFGet()) {
            MBStarGetExec(player[0]);
        } else {
            MBStarGetTeamExec(W04PlayerGrpGet(player[0]));
        }
    }
    goto reset;
lose:
    omVibrate((s16)player[0], 30, 20, 0);
    if (player[1] >= 0) {
        omVibrate((s16)player[1], 30, 20, 0);
    }
    MBCameraQuakeSet(30, 400.0f);
    HuPrcSleep(150);
    MBShopVoicePlay(-1, 2);
    MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, 0x160056, 0xB);
    MBTopWinWait();
    MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
    MBCapsulePlayerLosePlay(player[0], 1, 0);
reset:
    for (i = 0; i < count; i++) {
        work->pushF[i] = 2;
    }
finish:
    MBWipeSpecialFadeInCreate(1, 30);
    MBStatusDispSetAll(TRUE);
    fn_1_23180();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    for (i = 0; i < count; i++) {
        MBPlayerCmdEnd(player[i]);
        MBPlayerCmdProcWait(player[i]);
        MBPlayerPosSetV(player[i], &playerPos[i]);
        MBPlayerPosFixSnapSet(player[i], 1);
        MBPlayerRotSet(player[i], 0.0f, 0.0f, 0.0f);
        MBPlayerMotionSet(player[i], 1, 0x40000001);
        MBPlayerMotionKill(player[i], mot[i][0]);
        MBPlayerMotionKill(player[i], mot[i][1]);
    }
    MBMotionTimeSet(work->pump[0], 0.0f);
    MBMotionTimeSet(work->pump[1], 0.0f);
    MBModelPosSet(work->model22, 0.0f, 0.0f, 0.0f);
    MBCameraViewWarp(playerNo, 2);
    MBCameraMotionWait();
    MBCapsuleExplodeEffKill(explodeEff);
    fn_1_1C47C();
    MBWipeSpecialFadeOutCreate(1, 30);
}

void fn_1_1B9AC(s32 playerNo, s32 arg1, s32 idx)
{
    W04WORK *work = &lbl_1_bss_A0;
    Mtx mtx;
    HuVecF out;
    HuVecF playerPos;
    HuVecF hookPos;
    s32 i;
    f32 t;

    HuPrcSleep(idx * 0x12 + 1);
    Hu3DModelObjMtxGet(MBModelIDGet(work->shuttle[0]), work->hookName[idx], mtx);
    hookPos.x = mtx[0][3];
    hookPos.y = mtx[1][3];
    hookPos.z = mtx[2][3];
    PSVECAdd(&hookPos, &work->hookOffset[idx], &hookPos);
    MBPlayerPosGet(playerNo, &playerPos);
    for (i = 1; (u32)i <= 0x1E; i++) {
        t = (f32)i / 30.0f;
        MBCapsuleVecChase(t, &playerPos, &hookPos, &out);
        MBPlayerPosSetV(playerNo, &out);
        HuPrcVSleep();
    }
    work->pushF[idx] = 1;
    while (work->pushF[idx] == 1) {
        Hu3DModelObjMtxGet(MBModelIDGet(work->shuttle[0]), work->hookName[idx], mtx);
        out.x = mtx[0][3];
        out.y = mtx[1][3];
        out.z = mtx[2][3];
        PSVECAdd(&out, &work->hookOffset[idx], &out);
        MBPlayerPosSetV(playerNo, &out);
        HuPrcVSleep();
    }
}

extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBCapsuleEffColorSet(GXColor *color, u32 rnd);
extern int MBCapsuleGlowEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, u32 time, float scale, float rot, float unk, GXColor color);

/* One slot of the 64 in obj37C->data (0x40 bytes each), set up by fn_1_1BB5C. */
typedef struct W04CapFx_s {
    /* 0x00 */ s32 activeF; /* 0 at alloc, 1 once fn_1_1C4A0 uses the slot */
    /* 0x04 */ s32 coinObj; /* kind 0: MBCoinObjCreate id, -1 at alloc */
    /* 0x08 */ s32 modelId; /* kind 1: model id, -1 at alloc */
    /* 0x0C */ s32 starObj; /* kind 2: MBStarObjCreate id, -1 at alloc */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18; /* -1 at alloc */
    /* 0x1C */ HuVecF pos;
    /* 0x28 */ HuVecF rot;
    /* 0x34 */ u8 unk34[0x40 - 0x34];
} W04CAPFX; /* sizeof == 0x40 */

extern OMOBJ *MBCapsuleGlowEffCreate2(void);

extern s16 MBCoinObjCreate(void);
extern void MBCoinMdlPosSetV(s16 objId, HuVecF *pos);
extern void MBCoinMdlRotSetV(s16 objId, HuVecF *rot);
extern void MBStarObjRotSetV(int objNo, const HuVecF *rot);

void fn_1_1C4A0(s32 kind, HuVecF *pos)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj;
    W04CAPFX *fx;
    s32 i;

    obj = work->obj37C;
    fx = obj->data;
    for (i = 0; i < 0x40; i++, fx++) {
        if (fx->activeF == 0) {
            break;
        }
    }
    if (i >= 0x40) {
        return;
    }
    fx->activeF = 1;
    fx->unk10 = 0;
    fx->unk14 = 0;
    fx->unk18 = -1;
    if (kind == 0) {
        fx->coinObj = MBCoinObjCreate();
        fx->modelId = -1;
        fx->starObj = -1;
        fx->pos = *pos;
        fx->rot.x = fx->rot.z = 0.0f;
        fx->rot.y = 360.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        MBCoinMdlPosSetV(fx->coinObj, &fx->pos);
        MBCoinMdlRotSetV(fx->coinObj, &fx->rot);
    } else if (kind == 1) {
        fx->coinObj = -1;
        fx->modelId = MBModelDvdFileCreate(0xF40027, NULL, TRUE);
        fx->starObj = -1;
        fx->pos = *pos;
        fx->pos.y = fx->pos.y - 50.0f;
        fx->rot.x = fx->rot.y = fx->rot.z = 0.0f;
        MBModelPosSetV(fx->modelId, &fx->pos);
        MBModelRotSetV(fx->modelId, &fx->rot);
    } else {
        fx->coinObj = -1;
        fx->modelId = -1;
        fx->starObj = MBStarObjCreate();
        fx->pos = *pos;
        fx->rot.x = fx->rot.y = fx->rot.z = 0.0f;
        MBStarObjPosSetV(fx->starObj, &fx->pos);
        MBStarObjRotSetV(fx->starObj, &fx->rot);
    }
}

void fn_1_1BB5C(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 i;
    OMOBJ *obj;
    W04CAPFX *mem;
    W04CAPFX *fx;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_1BC34);
    work->obj37C = obj;
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04CAPFX) * 0x40, 0x10000000);
    obj->data = mem;
    fx = mem;
    memset(fx, 0, sizeof(W04CAPFX) * 0x40);
    work->obj380 = MBCapsuleGlowEffCreate2();
    for (i = 0; i < 0x40; i++, fx++) {
        fx->activeF = 0;
        fx->coinObj = -1;
        fx->modelId = -1;
        fx->starObj = -1;
        fx->unk18 = -1;
    }
}

void fn_1_1C6F0(HuVecF *pos)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF effPos;
    HuVecF vel;
    GXColor color;
    float ang1;
    float ang2;
    float speed;
    int i;

    for (i = 0; i < 0x100; i++) {
        effPos.x = pos->x + 75.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        effPos.y = 70.0f + (pos->y + 75.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        effPos.z = 30.000002f + pos->z;
        ang1 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        ang2 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        speed = 5.0f * (0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        vel.x = speed * (MBSinDeg(ang2) * MBSinDeg(ang1));
        vel.y = speed * MBCosDeg(ang1);
        vel.z = speed * (MBCosDeg(ang2) * MBSinDeg(ang1));
        MBCapsuleEffColorSet(&color, MBRandMod(0x8000));
        /* Arguments are evaluated right to left: spin, then size, then life. */
        MBCapsuleGlowEffAdd(work->obj380, effPos, vel,
            (u32)(60.0f * (1.0f + 0.5f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))),
            100.0f * (0.5f + 0.3f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))),
            5.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)), 0.0f, color);
    }
}

void fn_1_1CBA0(s32 index, s32 player)
{
    W04WORK *work = &lbl_1_bss_A0;
    void *mem;
    W04PlayerBuf *buf;

    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04PlayerBuf), 0x10000000);
    work->buf384[index] = mem;
    buf = mem;
    memset(buf, 0, sizeof(W04PlayerBuf));
    buf->player = player;
    buf->comDif = GwPlayer[player].comDif;
    buf->phase = 0;
    buf->timer = 0;
    buf->duration = 0;
}

void fn_1_20574(int a)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04PickBuf *buf = work->buf418;
    s32 i;
    s32 found;
    s32 dst;
    s32 src;
    s32 tail;

    if (work->buf418 == NULL) {
        return;
    }
    for (i = 0; i < buf->count; i++) {
        if (buf->entry[i].key == a) {
            break;
        }
    }
    if (i < buf->count) {
        tail = buf->head - 1;
        while (tail < 0) {
            tail += buf->count;
        }
        found = i;
        for (i = 0; i < buf->count; i++) {
            dst = found - i;
            src = found - i - 1;
            while (dst < 0) {
                dst += buf->count;
            }
            while (src < 0) {
                src += buf->count;
            }
            buf->entry[dst] = buf->entry[src];
            if (src == tail) {
                break;
            }
        }
        buf->entry[tail].key = a;
        buf->entry[tail].anmNo = work->tbl3F2[a];
    } else {
        buf->entry[buf->head].key = a;
        buf->entry[buf->head].anmNo = work->tbl3F2[a];
        if (++buf->head >= buf->count) {
            buf->head = 0;
        }
    }
}

int fn_1_1F2CC(int base, int count)
{
    return base + count * 3;
}

u32 fn_1_1F314(int index)
{
    W04WORK *work = &lbl_1_bss_A0;

    return *(u32 *)((u8 *)lbl_1_data_DC8 + index * 4);
}

void fn_1_20514(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    void *buf = work->buf418;

    if (work->buf418 != NULL) {
        void *buf2 = work->buf418;

        HuMemDirectFree(buf2);
        work->buf418 = NULL;
    }
}

extern u32 lbl_1_data_E60[];
extern char *lbl_1_data_E80;
extern char *lbl_1_data_E90;
extern s32 MBCapsuleModelCreate(void *objWork, u32 dataNum, u32 *motTbl, s32 a, s32 b, s32 c);
extern void MBCapsuleReadyWait(void *work);
extern int MBCapsuleUseEffCreate(int playerNo, int capsuleNo);
extern int MBCapsuleUseEffModeGet(int playerNo);

/* Capsule work of the running capsule process (HuPrcCurrentGet()->property). */
typedef struct W04CapWork_s {
    /* 0x0000 */ s32 playerNo;
    /* 0x0004 */ u8 unk4[4];
    /* 0x0008 */ s32 capsuleNo;
    /* 0x000C */ u8 unkC[0x14];
    /* 0x0020 */ u8 objWork[0x1EF0];
    /* 0x1F10 */ OMOBJ *explodeEff;
} W04CAPWORK;

/* MBCapsuleFunc(7): ray hook capsule; a hooked box is pulled over to the user and fn_1_3E70 runs. */
void W04CapsuleEvent(void)
{
    W04CAPWORK *cap = HuPrcCurrentGet()->property;
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 playerNo = cap->playerNo;
    s32 capsuleNo = cap->capsuleNo;
    s32 masuId = GwPlayer[playerNo].masuId;
    s32 i;
    s32 n;
    s32 pick;
    s32 masu;
    s32 slot;
    s32 model0;
    s32 model1;
    s32 line;
    s32 model2;
    s32 boxModel;

    OMOBJ *mover;
    Mtx mtx;
    int cands[8];
    HuVecF pos;
    HuVecF posC;
    HuVecF from;
    HuVecF boxPos;
    HuVecF boxCur;
    HuVecF boxFrom;
    HuVecF pos2;
    HuVecF linePos;
    HuVecF vel;
    HuVecF masuPos;
    GXColor color;
    float f31;
    float t;
    float ang;
    float dist;
    float head;
    float cA;
    float sA;
    float cV;
    float sV;
    float cB;
    float sB;
    float cW;
    float sW;

    MBCapsuleReadyWait(cap);
    cap->explodeEff = MBCapsuleExplodeEffCreate();
    MBPlayerPosGet(playerNo, &pos);
    pos.y += 250.0f;
    model0 = MBCapsuleModelCreate(&cap->objWork, 0x10000A, lbl_1_data_E60, 0, 2, 0);
    MBMotionSet(model0, 1, 0x40000001);
    MBModelPosSetV(model0, &pos);
    MBModelDispSet(model0, FALSE);
    model1 = MBCapsuleModelCreate(&cap->objWork, 0x100010, NULL, 0, 2, 0);
    MBModelDispSet(model1, FALSE);
    MBCapsuleUseEffCreate(playerNo, capsuleNo);
    while (MBCapsuleUseEffModeGet(playerNo) < 3) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x342);
    for (i = 0; (u32)i < 60; i++) {
        t = (float)i / 60.0f;
        ang = 360.0f * W04_179B8_RND();
        f31 = t * (0.75f * (100.0f * (0.5f * W04_179B8_RND())));
        cA = MBCosDeg(ang);
        pos2.x = pos.x + f31 * cA;
        sA = MBSinDeg(ang);
        pos2.y = 50.0f + (pos.y + f31 * sA);
        pos2.z = 50.0f + pos.z;
        f31 = t * (100.0f * (0.0025f + 0.02f * W04_179B8_RND()));
        cV = MBCosDeg(ang);
        vel.x = f31 * cV;
        sV = MBSinDeg(ang);
        vel.y = f31 * sV;
        vel.z = 0.0f;
        f31 = W04_179B8_RND();
        color.r = (u8)(32.0f + 32.0f * f31);
        color.g = (u8)(32.0f + 32.0f * f31);
        color.b = (u8)(32.0f + 32.0f * f31);
        color.a = (u8)(128.0f + 63.0f * W04_179B8_RND());
        MBCapsuleExplodeEffAdd(cap->explodeEff, pos2, vel, t * (100.0f * (1.0f + 0.5f * W04_179B8_RND())), 0.5f * (-0.5f + W04_179B8_RND()), 0.33f + 0.66f * W04_179B8_RND(), color);
        HuPrcVSleep();
    }
    for (i = 0; (u32)i < 60; i++) {
        t = (float)i / 60.0f;
        ang = 360.0f * W04_179B8_RND();
        f31 = 0.75f * (100.0f * (0.5f * W04_179B8_RND()));
        cB = MBCosDeg(ang);
        pos2.x = pos.x + f31 * cB;
        sB = MBSinDeg(ang);
        pos2.y = 50.0f + (pos.y + f31 * sB);
        pos2.z = 50.0f + pos.z;
        f31 = t * (100.0f * (0.0025f + 0.02f * W04_179B8_RND()));
        cW
 = MBCosDeg(ang);
        vel.x = f31 * cW;
        sW = MBSinDeg(ang);
        vel.y = f31 * sW;
        vel.z = 0.0f;
        f31 = W04_179B8_RND();
        color.r = (u8)(32.0f + 32.0f * f31);
        color.g = (u8)(32.0f + 32.0f * f31);
        color.b = (u8)(32.0f + 32.0f * f31);
        color.a = (u8)(128.0f + 63.0f * W04_179B8_RND());
        MBCapsuleExplodeEffAdd(cap->explodeEff, pos2, vel, 100.0f * (1.0f + 0.5f * W04_179B8_RND()), 0.5f * (-0.5f + W04_179B8_RND()), 0.33f + 0.66f * W04_179B8_RND(), color);
        f31 = (float)sin(M_PI * (90.0f * t) / 180.0);
        MBModelDispSet(model0, TRUE);
        MBModelScaleSet(model0, f31, f31, f31);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x343);
    MBWinCreate(1, 0x160076, 3);
    MBTopWinWait();
    for (i = 0, n = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) != 0) {
            cands[n] = i;
            n++;
        }
    }
    if (n > 0) {
        i = MBRandMod(n);
        pick = cands[i];
        masu = W04SaveSlotGet(pick);
        for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
            if (box->masuId == masu) {
                break;
            }
        }
        slot = i;
        boxModel = box->modelId;
    } else {
        MBAudFXPlay(0x344);
        MBWinCreate(1, 0x160079, 3);
        MBTopWinWait();
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBCapsulePlayerMotionSet(playerNo, 0, 10, 1, 0, 0x40000001, TRUE, TRUE);
        HuPrcSleep(72);
    }
    MBModelPosGet(model0, &posC);
    from = posC;
    from.y += 700.0f;
    for (i = 1; (u32)i <= 60; i++) {
        t = (float)i / 60.0f;
        MBCapsuleVecChase((float)cos(M_PI * (90.0f * t) / 180.0), &from, &posC, &pos);
        MBModelPosSetV(model0, &pos);
        HuPrcVSleep();
    }
    MBModelDispSet(model0, FALSE);
    if (n > 0) {
        MBWipeDissolveFadeOut();
        pos2.x = 0.0f;
        pos2.y = 300.0f;
        pos2.z = -300.0f;
        MBCameraMasuViewSet(masu, NULL, &pos2, 2000.0f, -1.0f, -1);
        MBCameraMotionWait();
        model2 = fn_1_232E4(0);
        MBMotionSet(model2, 0xB, 0x40000001);
        MBMasuPosGet(masu, &pos2);
        MBModelPosSetV(model2, &pos2);
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, FALSE);
        }
        MBWipeDissolveFadeIn();
        MBMasuPosGet(masu, &posC);
        posC.y += 500.0f;
        posC.z += -200.0f;
        from = posC;
        from.y += 700.0f;
        MBModelDispSet(model0, TRUE);
        for (i = 1; (u32)i <= 60; i++) {
            t = (float)i / 60.0f;
            MBCapsuleVecChase((float)sin(M_PI * (90.0f * t) / 180.0), &from, &posC, &pos);
            MBModelPosSetV(model0, &pos);
            HuPrcVSleep();
        }
        MBAudFXPlay(0x343);
        MBWinCreate(1, 0x160077, 3);
        MBTopWinWait();
        line = fn_1_224E8(model1, boxModel, model0, lbl_1_data_E80, lbl_1_data_E90);
        fn_1_225F8(line, NULL, NULL, &posC);
        MBModelDispSet(model1, TRUE);
        MBModelPosSetV(model1, &posC);
        MBModelScaleSet(model1, 0.01f, 0.01f, 0.01f);
        for (i = 1; (u32)i <= 120; i++) {
            t = (float)i / 120.0f;
            f31 = 0.25 + 0.75 * sin(M_PI * (90.0f * t) / 180.0);
            fn_1_225F8(line, NULL, &from, &posC);
            MBCapsuleVecChase(t, &posC, &from, &pos2);
            MBModelPosSetV(model1, &pos2);
            MBModelRotSet(model1, 0.0f, 360.0f * t, 0.0f);
            MBModelScaleSet(model1, f31, f31, f31);
            HuPrcVSleep();
        }
        box->hidden = 1;
        fn_1_226E4(line, 1);
        MBModelDispSet(model1, FALSE);
        MBMotionShiftSet(model2, 0xC, 0.0f, 8.0f, 0x40000001);
        for (i = 1; (u32)i < 15; i++) {
            t = (float)i / 15.0f;
            MBModelRotSet(model2, 0.0f, 180.0f * t, 0.0f);
            HuPrcVSleep();
        }
        MBMotionShiftSet(model2, 4, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x35E);
        MBMotionShiftSet(model0, 2, 0.0f, 8.0f, 0);
        HuPrcSleep(15);
        for (i = 1; (u32)i < 15; i++) {
            t = (float)i / 15.0f;
            ang = 20.0 * sin(M_PI * (90.0f * t) / 180.0);
            mtxRot(mtx, -ang, 0.0f, 0.25f * ang);
            MBModelMtxSet(model0, mtx);
            HuPrcVSleep();
        }
        MBModelPosGet(model0, &posC);
        from = posC;
        from.y += 700.0f;
        MBModelPosGet(boxModel, &boxCur);
        boxFrom = boxCur;
        boxFrom.y += 700.0f;
        fn_1_225F8(line, NULL, &linePos, &pos2);
        PSVECSubtract(&linePos, &pos2, &pos2);
        pos2.z = 0.0f;
        dist = PSVECMag(&pos2);
        head = 180.0 * (atan2(pos2.x, pos2.y) / M_PI);
        for (i = 1; (u32)i <= 90; i++) {
            t = (float)i / 90.0f;
            MBCapsuleVecChase((float)cos(M_PI * (90.0f * t) / 180.0), &from, &posC, &pos);
            MBModelPosSetV(model0, &pos);
            ang = 20.0 * sin(M_PI * (360.0f * t) / 180.0);
            MBCapsuleVecChase((float)cos(M_PI * (90.0f * t) / 180.0), &boxFrom, &boxCur, &boxPos);
            fn_1_225F8(line, NULL, NULL, &pos2);
            pos2.x += dist * sin(M_PI * (head + ang) / 180.0);
            pos2.y += dist * cos(M_PI * (head + ang) / 180.0);
            pos2.z = boxPos.z;
            MBCapsuleVecChase((float)sin(M_PI * (90.0f * t) / 180.0), &boxPos, &pos2, &boxPos);
            MBModelPosSetV(boxModel, &boxPos);
            MBModelRotSet(boxModel, 0.0f, 0.0f, -ang * sin(M_PI * (90.0f * t) / 180.0));
            HuPrcVSleep();
        }
        MBModelDispSet(model0, FALSE);
        MBWipeDissolveFadeOut();
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
        MBModelKill(model2);
        model2 = -1;
        fn_1_2271C(line);
        line = -1;
        PSMTXIdentity(mtx);
        MBModelMtxSet(boxModel, mtx);
        MBModelRotSet(boxModel, 0.0f, 0.0f, 0.0f);
        box->masuId2 = masuId;
        MBMasuPosGet(masuId, &masuPos);
        pos.x = masuPos.x;
        pos.y = 200.0f + masuPos.y;
        pos.z = masuPos.z - 100.0f;
        MBModelPosSetV(model0, &pos);
        MBModelRotSet(model0, 0.0f, 0.0f, 0.0f);
        MBModelDispSet(model0, TRUE);
        MBMotionSet(model0, 3, 0x40000001);
        HuPrcVSleep();
        boxPos.x = pos.x - 5.0f;
        boxPos.y = 75.0f + pos.y;
        boxPos.z = 35.0f + pos.z;
        MBModelPosSetV(boxModel, &boxPos);
        f31 = 0.3f;
        MBModelScaleSet(boxModel, f31, f31, f31);
        mover = fn_1_22AF0(model0, boxModel, masuId, f31, &boxPos, (s16 *)box);
        MBCameraPlayerViewNextSnapSet(playerNo, 1);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
        MBAudFXPlay(0x343);
        MBWinCreate(1, 0x160078, 3);
        MBTopWinWait();
        MBMotionShiftSet(model0, 4, 0.0f, 8.0f, 0);
        HuPrcSleep(27);
        mover->work[0]++;

        while (!MBMotionEndCheck(model0)) {
            HuPrcVSleep();
        }
        MBMotionShiftSet(model0, 5, 0.0f, 8.0f, 0x40000001);
        MBModelPosGet(model0, &posC);
        from = posC;
        from.z -= 150.0f;
        for (i = 1; (u32)i <= 30; i++) {
            t = (float)i / 30.0f;
            MBCapsuleVecChase((float)sin(M_PI * (90.0f * t) / 180.0), &posC, &from, &pos);
            MBModelPosSetV(model0, &pos);
            HuPrcVSleep();
        }
        MBModelPosGet(model0, &posC);
        from = posC;
        from.y += 700.0f;
        for (i = 1; (u32)i <= 60; i++) {
            t = (float)i / 60.0f;
            MBCapsuleVecChase((float)cos(M_PI * (90.0f * t) / 180.0), &from, &posC, &pos);
            MBModelPosSetV(model0, &pos);
            HuPrcVSleep();
        }
        MBModelDispSet(model0, FALSE);
        box->hidden = 1;
        MBModelPosGet(boxModel, &boxCur);
        boxFrom = boxCur;
        boxFrom.y = 200.0f + masuPos.y;
        for (i = 1; (u32)i <= 60; i++) {
            t = (float)i / 60.0f;
            MBCapsuleVecChase((float)sin(M_PI * (90.0f * t) / 180.0), &boxCur, &boxFrom, &boxPos);
            MBModelPosSetV(boxModel, &boxPos);
            HuPrcVSleep();
        }
        fn_1_3E70(slot, playerNo, boxModel);
    }
    HuPrcEnd();
}

void W04CapsuleEventEnd(void)
{
}

/* New game: numbers the saved spaces into the save slots (party: byte[], story: slot[]), shuffles them,
 * then deals the slots with fn_1_21AC. */
void fn_1_1800(void)
{
    s32 i;
    s32 idx;
    s32 rnd;
    s8 a;

    if (GWPartyGet() != FALSE) {
        lbl_1_bss_4BC = 3;
        memset(lbl_1_bss_4C4, 0, sizeof(W04SAVEPARTY) - sizeof(lbl_1_bss_4C4->unk16));
        W04SaveLastSet(0);

        for (i = 1; i < MBMasuNumGet(); i++) {
            if (MBMasuFlagGet(i) & 0x70000) {
                W04SaveByteSet(W04SaveLastGet(), i);
                W04SaveLastSet(W04SaveLastGet() + 1);
            }
        }

        for (i = 0; i < W04SaveLastGet() * 5; i++) {
            idx = i % W04SaveLastGet();
            rnd = MBRandMod(W04SaveLastGet());
            a = W04SaveByteGet(idx);
            W04SaveByteSet(idx, W04SaveByteGet(rnd));
            W04SaveByteSet(rnd, a);
        }

        W04SaveLast2Set(0);
        fn_1_21AC();
    } else {
        lbl_1_bss_4BC = 8;
        memset(lbl_1_bss_4C0, 0, sizeof(W04SAVESTORY) - sizeof(lbl_1_bss_4C0->unk12));
        W04SaveLastSet(0);

        for (i = 1; i < MBMasuNumGet(); i++) {
            if (MBMasuFlagGet(i) & 0x70000) {
                W04SaveByteSet(W04SaveLastGet(), i);
                W04SaveLastSet(W04SaveLastGet() + 1);
            }
        }

        for (i = 0; i < W04SaveLastGet() * 5; i++) {
            idx = i % W04SaveLastGet();
            rnd = MBRandMod(W04SaveLastGet());
            a = W04SaveByteGet(idx);
            W04SaveByteSet(idx, W04SaveByteGet(rnd));
            W04SaveByteSet(rnd, a);
        }

        W04SaveLast2Set(0);
        fn_1_21AC();
    }
}

/* Party-mode test wrapped around W04PartyFGet. */
static inline BOOL W04IsParty(void)
{
    return W04PartyFGet();
}

void fn_1_21AC(void)
{
    s32 picks[8];
    s32 i;
    s32 j;
    s32 cur;
    s32 p;
    s32 masu;
    s32 a;
    s32 b;
    s32 isFree;
    s32 tmp;

    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & 0x70000) {
            MBMasuTypeSet(i, 1);
            MBMasuFlagReset(i, 1);
        }
    }

    if (W04IsParty()) {
        for (i = 0; i < lbl_1_bss_4BC; i++) {
            for (j = 0, isFree = 1; j < W04SaveLastGet(); j++) {
                cur = W04SaveLast2Get();
                masu = W04SaveByteGet(cur);
                for (p = 0, isFree = 1; p < MBPlayerNum; p++) {
                    if (GwPlayer[p].masuId == masu) {
                        isFree = 0;
                    }
                }
                if (++cur >= W04SaveLastGet()) {
                    cur = 0;
                }
                W04SaveLast2Set(cur);
                if (isFree) {
                    break;
                }
            }
            picks[i] = masu;
        }

        for (i = 0; i < lbl_1_bss_4BC * 10; i++) {
            a = i % lbl_1_bss_4BC;
            b = MBRandMod(lbl_1_bss_4BC);
            tmp = picks[a];
            picks[a] = picks[b];
            picks[b] = tmp;
        }

        for (i = 0; i < lbl_1_bss_4BC; i++) {
            W04SaveSlotSet(i, picks[i]);
            W04SaveLevelSet(i, lbl_1_data_A0[i].level);
            W04SaveCountSet(i, lbl_1_data_A0[i].count);
        }
    } else {
        for (i = 0; i < lbl_1_bss_4BC; i++) {
            for (j = 0, isFree = 1; j < W04SaveLastGet(); j++) {
                cur = W04SaveLast2Get();
                masu = W04SaveByteGet(cur);
                if (++cur >= W04SaveLastGet()) {
                    cur = 0;
                }
                W04SaveLast2Set(cur);
                if (isFree) {
                    break;
                }
            }
            picks[i] = masu;
        }

        for (i = 0; i < lbl_1_bss_4BC * 10; i++) {
            a = i % lbl_1_bss_4BC;
            b = MBRandMod(lbl_1_bss_4BC);
            tmp = picks[a];
            picks[a] = picks[b];
            picks[b] = tmp;
        }

        for (i = 0; i < lbl_1_bss_4BC; i++) {
            W04SaveSlotSet(i, picks[i]);
            W04SaveLevelSet(i, lbl_1_data_B8[i].level);
            W04SaveCountSet(i, lbl_1_data_B8[i].count);
        }
    }
}

void fn_1_226E4(int modelId, u32 value)
{
    u32 *data;
    HU3D_MODEL *model;

    model = &Hu3DData[modelId];
    data = model->hookData;
    data[1] = value;
}

void fn_1_2271C(int modelId)
{
    Hu3DModelKill(modelId);
}

#pragma dont_inline on
void fn_1_23180(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (work->hookChild >= 0) {
        MBModelHookReset(work->hookParent);
        MBModelKill(work->hookChild);
        work->hookChild = -1;
    }
    MBModelDispSet(work->hookParent, 0);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_B42C(void)
{
    W04WORK *work = &lbl_1_bss_A0;

    MBMotionSpeedSet(work->model228, 0.0f);
    MBMotionTimeSet(work->model228, 0.0f);
    MBBranchFlagReset(0x1000);
    MBBranchFlagSet(0x2000);
}

void fn_1_DAD4(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (MBMasuFlagGet(masuId) & 0x200000) {
        work->model23C = playerNo;
    } else {
        work->model23C = -1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_16070(W04FX16070 *fx)
{
    MBModelPosSetV(fx->modelId, &fx->pos);
    MBModelDispSet(fx->modelId, 1);
    MBMotionTimeSet(fx->modelId, 0.0f);
    MBMotionSpeedSet(fx->modelId, 1.0f);
}
#pragma dont_inline reset

/* Koopa time eligibility for mask 1 (stars), 2 (coins and a slot at level 2), 4 (slot at level 3 or 4). */
s32 fn_1_9D9C(int mask)
{
    s32 i;
    s32 count;

    if (mask & 1) {
        i = 0;
        count = 0;
        for (; i < MBPlayerNum; i++) {
            if (MBPlayerStarGet(i) >= 2) {
                count++;
            }
        }
        if (count >= 1) {
            return 1;
        }
    }
    if (mask & 2) {
        i = 0;
        count = 0;
        for (; i < MBPlayerNum; i++) {
            if (MBPlayerCoinGet(i) >= 10) {
                count++;
            }
        }
        for (i = 0; i < lbl_1_bss_4BC; i++) {
            if (W04SaveLevelGet(i) == 2) {
                break;
            }
        }
        if (count >= 2 && i < lbl_1_bss_4BC) {
            return 1;
        }
    }
    if (mask & 4) {
        for (i = 0; i < lbl_1_bss_4BC; i++) {
            if (W04SaveLevelGet(i) == 3 || W04SaveLevelGet(i) == 4) {
                break;
            }
        }
        if (i < lbl_1_bss_4BC) {
            return 1;
        }
    }
    return 0;
}

void fn_1_2A3C(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 i;

    for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
        s32 model;
        s32 value;
        s32 level;

        model = MBModelCreate(0xF40010, NULL, TRUE);
        box->modelId = model;
        MBMotionSpeedSet(model, 0.0f);
        box->hookModel = MBModelCreate(0xF40011, NULL, TRUE);
        MBModelAttrSet(box->hookModel, 0x40000001);
        MBModelHookSet(box->modelId, lbl_1_data_F8, box->hookModel);
        {
            BOOL party = GwSystem.partyF;

            if (party) {
                value = lbl_1_bss_4C4->slot[i].value;
            } else {
                value = lbl_1_bss_4C0->slot[i];
            }
        }
        box->masuId = value;
        box->angle = MBRandMod(360);
        box->masuId2 = box->masuId;
        box->hidden = 0;
        MBMasuPosGet(box->masuId2, &box->masuPos);
        box->pos = box->masuPos;
        box->pos.y += 300.0f;
        box->pos.z += -100.0f;
        box->markModel = MBModelCreate(0xF4000F, NULL, TRUE);
        MBModelLayerSet(box->markModel, 3);
        MBModelPosSet(box->markModel, box->masuPos.x, 5.0f + box->masuPos.y, box->masuPos.z);
        box->offset.x = box->offset.y = box->offset.z = 0.0f;
        PSVECAdd(&box->pos, &box->offset, &box->pos);
        MBModelPosSetV(model, &box->pos);
        {
            BOOL party2 = GwSystem.partyF;

            if (party2) {
                level = lbl_1_bss_4C4->slot[i].level;
            } else {
                level = lbl_1_bss_4C0->level[i];
            }
        }
        if (level == 0) {
            MBModelDispSet(box->modelId, 0);
            box->hidden = 1;
        } else {
            MBMasuTypeSet(box->masuId, 0);
            MBMasuFlagSet(box->masuId, 1);
            MBMasuCapsuleSet(box->masuId, -1);
        }
    }
}

void fn_1_2CD0(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 i;

    for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
        s32 model = box->modelId;
        BOOL party;
        s32 value;

        MBMotionSpeedSet(model, 0.0f);
        MBMotionTimeSet(model, 0.0f);
        MBModelDispSet(model, TRUE);
        party = GwSystem.partyF;
        if (party) {
            value = lbl_1_bss_4C4->slot[i].value;
        } else {
            value = lbl_1_bss_4C0->slot[i];
        }
        box->masuId = value;
        box->angle = MBRandMod(360);
        box->masuId2 = box->masuId;
        box->hidden = 0;
        MBMasuPosGet(box->masuId2, &box->masuPos);
        box->pos = box->masuPos;
        box->pos.y += 300.0f;
        box->pos.z += -100.0f;
        box->offset.x = box->offset.y = box->offset.z = 0.0f;
        PSVECAdd(&box->pos, &box->offset, &box->pos);
        MBModelPosSetV(model, &box->pos);
        MBMasuTypeSet(box->masuId, 0);
        MBMasuFlagSet(box->masuId, 1);
        MBMasuCapsuleSet(box->masuId, -1);
    }
}

void fn_1_749C(s32 mode)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 i;

    if (mode == 0) {
        for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
            MBModelDispSet(box->modelId, FALSE);
            box->hidden = 1;
            {
                BOOL party = GwSystem.partyF;
                s32 value;

                if (party) {
                    value = lbl_1_bss_4C4->slot[i].value;
                } else {
                    value = lbl_1_bss_4C0->slot[i];
                }
                MBMasuTypeSet((s16)value, 1);
            }
            {
                BOOL party = GwSystem.partyF;
                s32 value;

                if (party) {
                    value = lbl_1_bss_4C4->slot[i].value;
                } else {
                    value = lbl_1_bss_4C0->slot[i];
                }
                MBMasuFlagReset((s16)value, 1);
            }
        }
    } else {
        for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
            s32 level;
            BOOL party = GwSystem.partyF;

            if (party) {
                level = lbl_1_bss_4C4->slot[i].level;
            } else {
                level = lbl_1_bss_4C0->level[i];
            }
            if (level != 0) {
                MBModelDispSet(box->modelId, TRUE);
                box->hidden = 0;
                {
                    BOOL party2 = GwSystem.partyF;
                    s32 value;

                    if (party2) {
                        value = lbl_1_bss_4C4->slot[i].value;
                    } else {
                        value = lbl_1_bss_4C0->slot[i];
                    }
                    MBMasuTypeSet((s16)value, 0);
                }
                {
                    BOOL party3 = GwSystem.partyF;
                    s32 value;

                    if (party3) {
                        value = lbl_1_bss_4C4->slot[i].value;
                    } else {
                        value = lbl_1_bss_4C0->slot[i];
                    }
                    MBMasuFlagSet((s16)value, 1);
                }
            }
        }
    }
}

void fn_1_1F2D8(s32 value, s32 *mod, s32 *div)
{
    *mod = value % 3;
    *div = value / 3;
}

void fn_1_44A8(int slot, int model, int flag)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box;
    s32 boxModel;
    s32 masu;
    s32 i;
    HuVecF src;
    HuVecF dst;
    HuVecF out;
    float t;

    box = &work->box[slot];
    boxModel = box->modelId;
    masu = box->masuId;
    MBMotionShiftSet(model, 2, 0.0f, 8.0f, 0);
    HuPrcSleep(8);
    MBModelPosGet(model, &src);
    dst = src;
    dst.y += 500.0f;
    for (i = 1; (u32)i < 30; i++) {
        t = i / 30.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &src, &dst, &out);
        MBModelPosSetV(model, &out);
        HuPrcVSleep();
    }
    MBModelDispSet(model, FALSE);
    if (flag) {
        MBModelPosGet(boxModel, &src);
        MBMasuPosGet(masu, &dst);
        dst.y += 300.0f;
        dst.z += -100.0f;
        for (i = 1; (u32)i < 30; i++) {
            t = i / 30.0f;
            MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &src, &dst, &out);
            MBModelPosSetV(boxModel, &out);
            HuPrcVSleep();
        }
        box->angle = 0;
        box->hidden = 0;
    }
}

extern s16 MBGuideModelGet(int guide);

void fn_1_6C88(int playerNo)
{
    extern char lbl_1_data_10E[];
    char mes[0x20];
    HuVecF masuPos;
    HuVecF camRot;
    HuVecF camPos;
    volatile s32 spill;
    s32 model;
    s32 i;
    s32 other;
    s32 rem;
    s32 j;
    s32 count;
    s32 guide;
    s32 masuId;
    s32 n;

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, 0);
    }
    masuId = (s16)MBMasuMoveFlagFindPath(-1, 0x8000);
        model = fn_1_231DC(0);
    MBMasuPosGet(masuId, &masuPos);
    MBModelPosSetV(model, &masuPos);
    MBMotionSet(model, 1, 0x40000001);

    camPos.x = camPos.z = 0.0f;
    camPos.y = 100.0f;
    camRot.x = -10.0f;
    camRot.y = camRot.z = 0.0f;
    MBCameraMasuViewSet(masuId, &camRot, &camPos, 1200.0f, -1.0f, -1);
    MBCameraMotionWait();
    MBWipeFadeIn();
    MBMusPlay(0, 10, 0x7F, 0);
    MBAudFXPlay(0x354);
    MBCapsuleModelMotionSet(model, 0, 5, 1, 0, 0x40000001, 1, 1);
    MBWinCreate(1, 0x160010, 7);
    MBTopWinInsertMesSet((u32)MBPlayerNameMesGet(playerNo), 0);
    MBTopWinWait();
    MBWipeSpecialFadeInCreate(7, 30);
    MBModelKill(model);

    guide = MBGuideCreateFlag(&masuPos, lbl_1_data_10E, 0, 0, 1);
    model = MBGuideModelGet(guide);
    MBMotionSet(model, 1, 0x40000001);
    MBWipeSpecialFadeOutCreate(7, 30);

    for (j = 0, count = 0; j < lbl_1_bss_4BC; j++) {
        s32 level;
        s32 idx = j;
        BOOL party = GwSystem.partyF;

        if (party) {
            level = lbl_1_bss_4C4->slot[idx].level;
        } else {
            level = lbl_1_bss_4C0->level[idx];
        }
        if (level != 0) {
            count++;
        }
    }
    n = count;
    spill = n;

    rem = 3 - MBPlayerStarGet(playerNo);
    sprintf(mes, lbl_1_data_100, rem);

    if (playerNo == 0) {
        other = 1;
    } else {
        other = 0;
    }
    if (MBPlayerStarGet(playerNo) == 1 && MBPlayerStarGet(other) == 1) {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 1);
    } else if (rem == 1 && MBPlayerStarGet(other) == 2) {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 0);
        MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x16001A, 0);
        MBTopWinWait();
    } else if (rem == 1 && MBPlayerStarGet(other) == 0) {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 0);
        MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x160017, 0);
        MBTopWinInsertMesSet((u32)mes, 0);
        MBTopWinWait();
    } else if (rem == 1) {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 0);
        MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x160019, 0);
        MBTopWinInsertMesSet((u32)mes, 0);
        MBTopWinWait();
    } else if (MBPlayerStarGet(playerNo) < MBPlayerStarGet(other)) {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 0);
        MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x160018, 0);
        MBTopWinInsertMesSet((u32)mes, 0);
        MBTopWinWait();
    } else if (MBPlayerStarGet(playerNo) > MBPlayerStarGet(other)) {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 0);
        MBMotionShiftSet(model, 6, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x160017, 0);
        MBTopWinInsertMesSet((u32)mes, 0);
        MBTopWinWait();
    } else {
        MBMotionShiftSet(model, 3, 0.0f, 8.0f, 0x40000001);
        fn_1_734C(playerNo, 1);
    }

    MBWipeFadeOut();
    MBGuideKill(guide);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, 1);
    }
}

void fn_1_734C(int playerNo, int mode)
{
    s32 i;
    s32 count;
    s32 idx;
    s32 b;
    s32 c;
    s32 a;
    char mesA[0x20];
    char mesB[0x20];

    for (i = 0, count = 0; i < lbl_1_bss_4BC; i++) {
        idx = i;
        if (W04SaveLevelGet(idx) != 0) {
            count++;
        }
    }
    a = count;
    b = a;
    sprintf(mesA, lbl_1_data_100, b);
    c = 3 - MBPlayerStarGet(playerNo);
    sprintf(mesB, lbl_1_data_100, c);
    MBAudFXPlay(0x348);
    if (mode == 0) {
        MBWinCreate(1, 0x160016, 0);
    } else {
        MBWinCreate(1, 0x16001B, 0);
    }
    MBTopWinInsertMesSet((u32)mesA, 0);
    MBTopWinInsertMesSet((u32)mesB, 1);
    MBTopWinWait();
}

void fn_1_4DCC(int slot, int playerNo)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box;
    s32 other;
    s32 boxModel;
    s32 masu;
    s32 tgt;
    s32 i;
    s32 coinNum;
    s32 comDif;
    float t;
    float s;
    HuVecF boxPos;
    HuVecF playerPos;
    HuVecF out;
    HuVecF tmp;
    HuVecF otherPos;

    box = &work->box[slot];
    other = MBPlayerOtherGet(playerNo);
    MBPlayerCommonMotionCreate(playerNo, 13);
    if (other >= 0) {
        MBPlayerCommonMotionCreate(other, 13);
    }
    boxModel = box->modelId;
    masu = box->masuId;
    MBModelPosGet(boxModel, &tmp);
    boxPos = tmp;
    boxPos.y += 50.0f;
    MBPlayerPosGet(playerNo, &playerPos);
    if (other >= 0) {
        MBPlayerPosGet(other, &otherPos);
        PSVECAdd(&playerPos, &otherPos, &playerPos);
        PSVECScale(&playerPos, &playerPos, 0.5f);
    }
    playerPos.y += 250.0f;
    tgt = MBZtarObjCreate();
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        s = sin(M_PI * (90.0f * t) / 180.0);
        MBCapsuleVecChase(t, &boxPos, &playerPos, &out);
        out.y += 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBZtarObjPosSetV(tgt, &out);
        MBZtarObjRotSet(tgt, 0.0f, 360.0f * t, 0.0f);
        MBZtarObjScaleSet(tgt, s, s, s);
        HuPrcVSleep();
    }
    MBWinCreate(1, 0x16000E, -1);
    MBTopWinWait();
    boxPos = playerPos;
    MBPlayerPosGet(playerNo, &playerPos);
    if (other >= 0) {
        MBPlayerPosGet(other, &otherPos);
        PSVECAdd(&playerPos, &otherPos, &playerPos);
        PSVECScale(&playerPos, &playerPos, 0.5f);
    }
    playerPos.y += 100.0f;
    for (i = 0; (u32)i < 60; i++) {
        t = i / 60.0f;
        s = cos(M_PI * (90.0f * t) / 180.0);
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &boxPos, &playerPos, &out);
        out.y += 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        MBZtarObjPosSetV(tgt, &out);
        MBZtarObjRotSet(tgt, 0.0f, 360.0f * t, 0.0f);
        MBZtarObjScaleSet(tgt, s, s, s);
        HuPrcVSleep();
    }
    MBZtarObjDispSet(tgt, FALSE);
    MBPlayerWinLoseVoicePlay(playerNo, 13, 0x208);
    MBPlayerMotionShiftSet(playerNo, 13, 0.0f, 8.0f, 0);
    if (other >= 0) {
        MBPlayerWinLoseVoicePlay(other, 13, 0x208);
        MBPlayerMotionShiftSet(other, 13, 0.0f, 8.0f, 0);
    }
    comDif = ((u8 *)&GwPlayer[playerNo])[0xE] >> 5 & 3;
    coinNum = comDif;
    MBCoinAddExec(1, coinNum, -1, -1, TRUE, FALSE, FALSE, TRUE, 1, 1);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (other >= 0) {
        MBPlayerMotionShiftSet(other, 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(10);
    MBZtarObjKill(tgt);
    MBPlayerCommonMotionKill(playerNo, 13);
    if (other >= 0) {
        MBPlayerCommonMotionKill(other, 13);
    }
}

void fn_1_53D4(int slot, int playerNo)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box;
    s32 other;
    OMOBJ *coinMan;
    s32 boxModel;
    s32 masu;
    s32 num;
    s32 added;
    s32 cnt;
    HuVecF boxPos;
    HuVecF playerPos;
    HuVecF otherPos;
    HuVecF tmp;

    box = &work->box[slot];
    other = MBPlayerOtherGet(playerNo);
    boxModel = box->modelId;
    masu = box->masuId;
    MBModelPosGet(boxModel, &tmp);
    boxPos = tmp;
    boxPos.y += 50.0f;
    MBPlayerPosGet(playerNo, &playerPos);
    playerPos.y += 100.0f;
    if (other >= 0) {
        MBPlayerPosGet(other, &otherPos);
        otherPos.y += 100.0f;
    }
    coinMan = MBCapsuleCoinManCreate();
    num = W04SaveCountGet(slot);
    do {
        if (other >= 0) {
            if (num & 1) {
                added = MBCapsuleCoinManAdd(coinMan, &boxPos, &otherPos, other, TRUE);
            } else {
                added = MBCapsuleCoinManAdd(coinMan, &boxPos, &playerPos, playerNo, TRUE);
            }
        } else {
            added = MBCapsuleCoinManAdd(coinMan, &boxPos, &playerPos, playerNo, TRUE);
        }
        num -= added;
        HuPrcVSleep();
    } while (num > 0);
    while (MBCapsuleCoinManNumGet(coinMan) > 0) {
        HuPrcVSleep();
    }
    MBWinCreate(1, 0x16000C, -1);
    MBTopWinWait();
    if (other >= 0) {
        PSVECAdd(&playerPos, &otherPos, &playerPos);
        PSVECScale(&playerPos, &playerPos, 0.5f);
    }
    playerPos.y += 150.0f;
    cnt = W04SaveCountGet(slot);
    MBCoinDispCreate(0, &playerPos, cnt, 1, 1);
    MBCapsulePlayerWinPlay(playerNo, 1, 0);
    MBCapsuleCoinManKill(coinMan);
}

void fn_1_22F78(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 i;

    work->hookParent = MBModelCreate(0xF4003B, (const int *)lbl_1_data_E94, FALSE);
    MBModelDispSet(work->hookParent, 0);
    work->hookChild = -1;
    for (i = 0; i < 4; i++) {
        work->tbl28[i] = MBModelCreate((lbl_1_data_EB4[i] & 0xFFFF) | 0xF40000, NULL, TRUE);
        MBModelDispSet(work->tbl28[i], 0);
    }
}

void fn_1_A650(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 model;

    work->model22A = model = MBModelCreate(0xF40008, NULL, FALSE);
    MBModelHookSet(work->modelId[0], lbl_1_data_1A0, model);
    MBMotionSpeedSet(model, 0.0f);
    work->model22C = model = MBModelCreate(0xF40009, NULL, FALSE);
    MBMotionSpeedSet(model, 0.0f);
    work->model22E = model = MBModelCreate(0xF40008, NULL, FALSE);
    MBModelHookSet(work->modelId[0], lbl_1_data_1A8, model);
    MBMotionSpeedSet(model, 0.0f);
    work->model230 = model = MBModelCreate(0xF4000A, NULL, FALSE);
    MBMotionSpeedSet(model, 0.0f);
}

void fn_1_AD60(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    Mtx mtx;
    s32 model;

    Hu3DMotionCalc(MBModelIDGet(work->modelId[0]));
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_200, mtx);
    work->model228 = model = MBModelCreate(0xF4000D, NULL, FALSE);
    MBModelPosSet(model, mtx[0][3], mtx[1][3], mtx[2][3]);
    MBModelRotSet(model, 0.0f, -45.0f, 0.0f);
    MBMotionSpeedSet(model, 0.0f);
    model = MBModelCreate(0xF4000E, NULL, FALSE);
    work->model226 = model;
    MBModelPosSet(model, mtx[0][3], mtx[1][3], mtx[2][3]);
    MBModelRotSet(model, 0.0f, -45.0f, 0.0f);
    MBMotionSpeedSet(model, 0.0f);
}

void fn_1_A0B0(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF pos;
    s32 i;

    for (i = 0; i < 7; i++) {
        work->modelTbl1D0[i] = MBModelCreate(0xF4000B, NULL, TRUE);
        pos = lbl_1_data_188[0];
        pos.x += 141.421356474619 * i;
        pos.z -= 141.421356474619 * i;
        MBModelPosSetV(work->modelTbl1D0[i], &pos);
        MBModelRotSet(work->modelTbl1D0[i], 0.0f, -45.0f, 0.0f);
        MBMotionSpeedSet(work->modelTbl1D0[i], 0.0f);
        MBModelDispSet(work->modelTbl1D0[i], 0);
        work->modelTbl1EC[i] = MBModelCreate(0xF4000C, NULL, TRUE);
        MBModelPosSetV(work->modelTbl1EC[i], &pos);
        MBModelRotSet(work->modelTbl1EC[i], 0.0f, -45.0f, 0.0f);
        work->modelTbl208[i] = 0;
    }
    for (i = 7; i < 14; i++) {
        work->modelTbl1D0[i] = MBModelCreate(0xF4000B, NULL, TRUE);
        pos = lbl_1_data_188[1];
        pos.x -= 141.421356474619 * (i - 7);
        pos.z -= 141.421356474619 * (i - 7);
        MBModelPosSetV(work->modelTbl1D0[i], &pos);
        MBModelRotSet(work->modelTbl1D0[i], 0.0f, 45.0f, 0.0f);
        MBMotionSpeedSet(work->modelTbl1D0[i], 0.0f);
        MBModelDispSet(work->modelTbl1D0[i], 0);
        work->modelTbl1EC[i] = MBModelCreate(0xF4000C, NULL, TRUE);
        MBModelPosSetV(work->modelTbl1EC[i], &pos);
        MBModelRotSet(work->modelTbl1EC[i], 0.0f, 45.0f, 0.0f);
        work->modelTbl208[i] = 0;
    }
    work->model224 = -1;
}

/* PC behavior C (not matched) */
#ifndef W04_HATENA_COMMON
#define W04_HATENA_COMMON
/* sin/cos of 90 degrees * t, rounded to float as the GC code does */
#define W04_HATENA_SIN(t) ((float)sin(3.141592653589793 * (90.0f * (t)) / 180.0))
#define W04_HATENA_COS(t) ((float)cos(3.141592653589793 * (90.0f * (t)) / 180.0))
static char lbl_1_data_20A_s[] = "beam_h";
static char lbl_1_data_211_s[] = "alien_h";
static char lbl_1_data_219_s[] = "antenna_h";
extern void MBPlayerPosFixSnapSet(int playerNo, s32 snap);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBCameraPlayerViewNextSet(int playerNo, int viewNo);
#endif

extern void MBCameraPlayerViewNextSet(int playerNo, int viewNo);

void fn_1_B490(int playerNo, s16 masuId)
{
    extern char lbl_1_data_20A[];
    extern char lbl_1_data_211[];
    extern char lbl_1_data_219[];
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 j;
    s32 cand;
    s32 alien;
    s32 p;
    s32 ok = 0;
    s32 pick[8];
    HuVecF masuPos;
    HuVecF startPos;
    HuVecF to;
    HuVecF from;
    HuVecF out;
    HuVecF camOfs;
    s32 beam;
    s32 antenna;
    s32 extra;
    s32 unusedSlot;
    s32 sndBeam;
    s32 sndAlien;
    s32 i;
    s32 last2;
    s32 used;
    s32 k;
    float t;
    float sc;

    MBPlayerPosGet(playerNo, &startPos);
    to = startPos;
    to.y += 200.0f;
    to.z -= 200.0f;
    from = startPos;
    from.y += 1000.0f;
    from.z -= 200.0f;

    beam = MBModelCreate(0xF4002D, NULL, FALSE);
    MBMotionSpeedSet(beam, 0.0f);
    MBModelDispSet(beam, FALSE);
    MBModelLayerSet(beam, 3);
    HuPrcVSleep();
    antenna = MBModelCreate(0xF4002E, NULL, FALSE);
    MBModelAttrSet(antenna, 0x40000001);
    MBModelLayerSet(antenna, 5);
    MBModelHookSet(beam, lbl_1_data_20A, antenna);
    MBModelDispSet(antenna, FALSE);
    HuPrcVSleep();
    alien = MBModelCreate(0xF40037, NULL, FALSE);
    MBModelAttrSet(alien, 0x40000001);
    MBModelHookSet(beam, lbl_1_data_211, alien);
    HuPrcVSleep();
    extra = MBModelCreate(0xF4002F, NULL, FALSE);
    MBModelAttrSet(extra, 0x40000001);
    MBModelHookSet(beam, lbl_1_data_219, extra);
    HuPrcVSleep();

    MBPlayerRotateStart(playerNo, 180, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCameraViewSet(playerNo, 1);
    MBCameraMotionWait();
    sndBeam = MBAudFXPlay(0x4BB);
    MBModelDispSet(beam, TRUE);
    for (i = 1; i <= 0x5AU; i++) {
        t = (float)i / 90.0f;
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &from, &to, &out);
        MBModelPosSetV(beam, &out);
        HuPrcVSleep();
    }
    MBMotionSpeedSet(beam, 1.0f);
    while (!MBMotionEndCheck(beam)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x373);
    HuPrcSleep(30);
    MBWipeSpecialFadeInCreate(1, 30);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    MBModelDispSet(beam, FALSE);
    MBMotionSpeedSet(beam, 0.0f);
    MBMotionTimeSet(beam, 0.0f);

    for (i = 0, used = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) != 0) {
            used++;
        }
    }

    for (i = 0; i < used; i++) {
        j = 0;
        ok = 1;
        while (j < W04SaveLastGet()) {
            last2 = W04SaveLast2Get();
            cand = W04SaveByteGet(last2);
            for (p = 0, ok = 1; p < MBPlayerNum; p++) {
                if (cand == GwPlayer[p].masuId) {
                    ok = 0;
                }
            }
            if (++last2 >= W04SaveLastGet()) {
                last2 = 0;
            }
            W04SaveLast2Set(last2);
            if (ok) {
                break;
            }
            j++;
        }
        pick[i] = cand;
    }

    for (i = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) == 0) {
            continue;
        }
        box = &work->box[i];
        unusedSlot = i; // MATCH HACK
        camOfs.x = camOfs.z = 0.0f;
        camOfs.y = 500.0f;
        MBCameraMasuViewSet((s16)W04SaveSlotGet(i), NULL, &camOfs, 2000.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBMasuPosGet((s16)W04SaveSlotGet(i), &masuPos);
        to = masuPos;
        to.y += 600.0f;
        to.z += -100.0f;
        MBModelPosSetV(beam, &to);
        MBModelDispSet(beam, TRUE);
        MBWipeSpecialFadeOutCreate(1, 30);
        sndAlien = MBAudFXPlay(0x4BC);
        MBModelDispSet(antenna, TRUE);
        MBMotionSpeedSet(antenna, -1.0f);
        for (j = 0; j <= 0x15U; j++) {
            t = (float)j / 21.0f;
            MBModelScaleSet(antenna, 1.0f, sin(M_PI * (90.0f * t) / 180.0), 1.0f);
            HuPrcVSleep();
        }
        HuPrcSleep(15);
        box->hidden = 1;
        MBModelPosGet(box->modelId, &to);
        from = to;
        from.y += 300.0f;
        for (j = 0; j < 0x2DU; j++) {
            t = (float)j / 45.0f;
            sc = cos(M_PI * (90.0f * t) / 180.0);
            MBCapsuleVecChase(t, &to, &from, &camOfs);
            MBModelPosSetV(box->modelId, &camOfs);
            MBModelRotSet(box->modelId, 0.0f, 720.0f * t, 0.0f);
            MBModelScaleSet(box->modelId, sc, sc, sc);
            HuPrcVSleep();
        }
        MBModelDispSet(box->modelId, FALSE);
        for (j = 0; j < 0x15U; j++) {
            t = (float)j / 21.0f;
            MBModelScaleSet(antenna, 1.0f, cos(M_PI * (90.0f * t) / 180.0), 1.0f);
            HuPrcVSleep();
        }
        MBModelDispSet(antenna, FALSE);
        if (sndAlien != -1) {
            MBAudFXStop(sndAlien);
        }
        MBWipeSpecialFadeInCreate(1, 30);
        MBMasuTypeSet((s16)W04SaveSlotGet(i), 1);
        MBMasuFlagReset((s16)W04SaveSlotGet(i), 1);
    }

    for (i = 0, k = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) == 0) {
            continue;
        }
        box = &work->box[i];
        unusedSlot = i; // MATCH HACK
        W04SaveSlotSet(i, pick[k]);
        box->masuId = (s16)pick[k];
        box->masuId2 = box->masuId;
        camOfs.x = camOfs.z = 0.0f;
        camOfs.y = 500.0f;
        MBCameraMasuViewSet((s16)pick[k], NULL, &camOfs, 2000.0f, -1.0f, -1);
        MBCameraMotionWait();
        MBMasuPosGet((s16)pick[k], &masuPos);
        to = masuPos;
        to.y += 600.0f;
        to.z += -100.0f;
        MBModelPosSetV(beam, &to);
        MBModelDispSet(beam, TRUE);
        MBWipeSpecialFadeOutCreate(1, 30);
        sndAlien = MBAudFXPlay(0x4BC);
        MBModelDispSet(antenna, TRUE);
        MBMotionSpeedSet(antenna, 1.0f);
        for (j = 0; j <= 0x15U; j++) {
            t = (float)j / 21.0f;
            MBModelScaleSet(antenna, 1.0f, sin(M_PI * (90.0f * t) / 180.0), 1.0f);
            HuPrcVSleep();
        }
        HuPrcSleep(15);
        to = masuPos;
        to.y += 300.0f;
        to.z += -100.0f;
        from = to;
        from.y += 300.0f;
        MBModelDispSet(box->modelId, TRUE);
        for (j = 1; j <= 0x2DU; j++) {
            t = (float)j / 45.0f;
            sc = sin(M_PI * (90.0f * t) / 180.0);
            MBCapsuleVecChase(t, &from, &to, &camOfs);
            MBModelPosSetV(box->modelId, &camOfs);
            MBModelRotSet(box->modelId, 0.0f, (float)(720.0 * sin(M_PI * (90.0f * t) / 180.0)), 0.0f);
            MBModelScaleSet(box->modelId, sc, sc, sc);
            HuPrcVSleep();
        }
        MBModelDispSet(box->modelId, FALSE);
        box->hidden = 0;
        box->angle = 0;
        for (j = 0; j < 0x15U; j++) {
            t = (float)j / 21.0f;
            MBModelScaleSet(antenna, 1.0f, cos(M_PI * (90.0f * t) / 180.0), 1.0f);
            HuPrcVSleep();
        }
        MBModelDispSet(antenna, FALSE);
        if (sndAlien != -1) {
            MBAudFXStop(sndAlien);
        }
        MBWipeSpecialFadeInCreate(1, 30);
        MBMasuTypeSet((s16)W04SaveSlotGet(i), 0);
        MBMasuFlagSet((s16)W04SaveSlotGet(i), 1);
        MBMasuCapsuleSet((s16)W04SaveSlotGet(i), -1);
        k++;
    }

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    MBPlayerPosGet(playerNo, &startPos);
    to = startPos;
    to.y += 200.0f;
    to.z -= 200.0f;
    from = startPos;
    from.y += 1000.0f;
    from.z += 500.0f;
    MBModelPosSetV(beam, &to);
    MBModelDispSet(beam, TRUE);
    MBMotionSpeedSet(beam, 1.0f);
    while (!MBMotionEndCheck(beam)) {
        HuPrcVSleep();
    }
    MBCameraViewWarp(playerNo, 1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(1, 30);
    MBAudFXPlay(0x373);
    HuPrcSleep(30);
    MBAudFXPlay(0x348);
    MBWinCreate(1, 0x16002B, 0);
    MBTopWinWait();
    if (sndBeam != -1) {
        MBAudFXStop(sndBeam);
    }
    MBAudFXPlay(0x4BD);
    for (i = 1; i <= 0x5AU; i++) {
        t = (float)i / 90.0f;
        MBCapsuleVecChase(cos(M_PI * (90.0f * t) / 180.0), &from, &to, &out);
        MBModelPosSetV(beam, &out);
        HuPrcVSleep();
    }
    MBModelKill(alien);
    MBModelKill(antenna);
    MBModelKill(beam);
}

/* PC behavior C (not matched) */
#ifndef W04_HATENA_COMMON
#define W04_HATENA_COMMON
/* sin/cos of 90 degrees * t, rounded to float as the GC code does */
#define W04_HATENA_SIN(t) ((float)sin(3.141592653589793 * (90.0f * (t)) / 180.0))
#define W04_HATENA_COS(t) ((float)cos(3.141592653589793 * (90.0f * (t)) / 180.0))
static char lbl_1_data_20A_s[] = "beam_h";
static char lbl_1_data_211_s[] = "alien_h";
static char lbl_1_data_219_s[] = "antenna_h";
extern void MBPlayerPosFixSnapSet(int playerNo, s32 snap);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBCameraPlayerViewNextSet(int playerNo, int viewNo);
#endif

void fn_1_C994(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    int unusedN = 0;
    HuVecF startPos; /* 0x58 scratch */
    HuVecF d; /* 0x4C */
    HuVecF c; /* 0x40 */
    HuVecF out; /* 0x34 */
    HuVecF a; /* 0x28 */
    HuVecF b; /* 0x1C */
    HuVecF camOfs; /* 0x10 */
    int target;
    int i;
    int sndBeam;
    int beam;
    int antenna;
    int alien;
    int extra;
    int sndAlien;
    float t;

    /* find another space with flag 0x8000 */
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (i == masuId) {
            continue;
        }
        if (MBMasuFlagGet((s16)i) & 0x8000) {
            break;
        }
    }
    if (i >= MBMasuNumGet()) {
        i = masuId;
    }
    target = i;

    MBPlayerCommonMotionCreate(playerNo, 0xB);
    MBPlayerCommonMotionCreate(playerNo, 0x19);
    MBPlayerPosGet(playerNo, &startPos);
    a = startPos;
    a.y += 200.0f;
    a.z -= 200.0f;
    b = startPos;
    b.y += 1000.0f;
    b.z -= 200.0f;

    beam = MBModelCreate(0xF4002D, NULL, FALSE);
    MBMotionSpeedSet(beam, 0.0f);
    MBModelDispSet(beam, FALSE);
    MBModelLayerSet(beam, 3);
    HuPrcVSleep();
    antenna = MBModelCreate(0xF4002E, NULL, FALSE);
    MBModelAttrSet(antenna, 0x40000001);
    MBModelLayerSet(antenna, 5);
    MBModelHookSet(beam, lbl_1_data_20A_s, antenna);
    MBModelDispSet(antenna, FALSE);
    HuPrcVSleep();
    alien = MBModelCreate(0xF40037, NULL, FALSE);
    MBModelAttrSet(alien, 0x40000001);
    MBModelHookSet(beam, lbl_1_data_211_s, alien);
    HuPrcVSleep();
    extra = MBModelCreate(0xF4002F, NULL, FALSE);
    MBModelAttrSet(extra, 0x40000001);
    MBModelHookSet(beam, lbl_1_data_219_s, extra);
    HuPrcVSleep();

    MBPlayerRotateStart(playerNo, 180, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCameraPlayerViewNextSet(playerNo, 1);
    MBCameraMotionWait();
    sndBeam = MBAudFXPlay(0x4BB);
    MBModelDispSet(beam, TRUE);
    for (i = 1; i <= 0x5AU; i++) {
        t = (float)i / 90.0f;
        MBCapsuleVecChase(W04_HATENA_SIN(t), &b, &a, &out);
        MBModelPosSetV(beam, &out);
        HuPrcVSleep();
    }
    MBMotionSpeedSet(beam, 1.0f);
    while (!MBMotionEndCheck(beam)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x373);
    HuPrcSleep(30);
    MBMotionSpeedSet(beam, -1.0f);
    MBModelPosGet(beam, &a);
    MBPlayerPosGet(playerNo, &b);
    b.y += 300.0f;
    for (i = 1; i <= 0x3CU; i++) {
        t = (float)i / 60.0f;
        MBCapsuleVecChase(W04_HATENA_SIN(t), &a, &b, &out);
        MBModelPosSetV(beam, &out);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    sndAlien = MBAudFXPlay(0x4BC);
    MBModelDispSet(antenna, TRUE);
    MBMotionSpeedSet(antenna, -1.0f);
    for (i = 0; i <= 0x1EU; i++) {
        t = (float)i / 30.0f;
        MBModelScaleSet(antenna, 1.0f, W04_HATENA_SIN(t), 1.0f);
        HuPrcVSleep();
    }
    HuPrcSleep(15);
    MBPlayerMotionShiftSet(playerNo, 0x19, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosGet(playerNo, &d);
    c = d;
    c.y += 100.0f;
    MBPlayerPosFixSnapSet(playerNo, 0);
    for (i = 0; i <= 0x1EU; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(t, &d, &c, &startPos);
        MBPlayerPosSetV(playerNo, &startPos);
        MBPlayerRotSet(playerNo, 0.0f, 360.0f * t, 0.0f);
        HuPrcVSleep();
    }
    for (i = 0; i <= 0x1EU; i++) {
        t = (float)i / 30.0f;
        MBPlayerRotSet(playerNo, 0.0f, 360.0f * t, 0.0f);
        HuPrcVSleep();
    }
    MBModelPosGet(beam, &a);
    b = a;
    b.y += 800.0f;
    b.z += 800.0f;
    if (sndBeam != -1) {
        MBAudFXStop(sndBeam);
    }
    MBAudFXPlay(0x4BD);
    for (i = 1; i <= 0x5AU; i++) {
        t = (float)i / 90.0f;
        MBCapsuleVecChase(W04_HATENA_COS(t), &b, &a, &out);
        MBModelPosSetV(beam, &out);
        startPos = out;
        startPos.y -= 200.0f;
        MBPlayerPosSetV(playerNo, &startPos);
        MBPlayerRotSet(playerNo, 0.0f, 3.0f * (360.0f * t), 0.0f);
        HuPrcVSleep();
    }
    MBWipeSpecialFadeInCreate(1, 30);

    /* arrive at the other space */
    GwPlayer[playerNo].masuIdNext = (s16)target;
    camOfs.x = camOfs.z = 0.0f;
    camOfs.y = 100.0f;
    MBCameraMasuViewSet((s16)target, NULL, &camOfs, -1.0f, -1.0f, 1);
    MBCameraMotionWait();
    MBWipeSpecialFadeOutCreate(1, 30);
    MBMasuPosGet((s16)target, &startPos);
    a = startPos;
    a.y += 300.0f;
    b = startPos;
    b.y += 1000.0f;
    sndBeam = MBAudFXPlay(0x4BB);
    MBModelDispSet(beam, TRUE);
    for (i = 1; i <= 0x5AU; i++) {
        t = (float)i / 90.0f;
        MBCapsuleVecChase(W04_HATENA_SIN(t), &b, &a, &out);
        MBModelPosSetV(beam, &out);
        startPos = out;
        startPos.y -= 200.0f;
        MBPlayerPosSetV(playerNo, &startPos);
        MBPlayerRotSet(playerNo, 0.0f, 3.0f * (360.0f * t), 0.0f);
        HuPrcVSleep();
    }
    MBPlayerPosGet(playerNo, &d);
    MBMasuPosGet((s16)target, &c);
    for (i = 0; i <= 0x1EU; i++) {
        t = (float)i / 30.0f;
        MBCapsuleVecChase(t, &d, &c, &startPos);
        MBPlayerPosSetV(playerNo, &startPos);
        MBPlayerRotSet(playerNo, 0.0f, 360.0f * t, 0.0f);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 0xB, 0.0f, 8.0f, 0x40000001);
    GwPlayer[playerNo].masuId = (s16)target;
    GwPlayer[playerNo].masuPrev = (s16)target;
    MBPlayerPosFixSnapSet(playerNo, 1);
    MBMotionSpeedSet(antenna, -1.0f);
    for (i = 0; i <= 0x1EU; i++) {
        t = (float)i / 30.0f;
        MBModelScaleSet(antenna, 1.0f, W04_HATENA_COS(t), 1.0f);
        HuPrcVSleep();
    }
    MBModelDispSet(antenna, FALSE);
    HuPrcSleep(15);
    if (sndAlien != -1) {
        MBAudFXStop(sndAlien);
    }
    MBModelPosGet(beam, &a);
    b = a;
    b.y += 1000.0f;
    b.z += 500.0f;
    MBMotionSpeedSet(beam, 1.0f);
    while (!MBMotionEndCheck(beam)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x373);
    HuPrcSleep(30);
    MBAudFXPlay(0x348);
    MBWinCreate(1, 0x16002C, 0);
    MBTopWinWait();
    MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
    if (sndBeam != -1) {
        MBAudFXStop(sndBeam);
    }
    MBAudFXPlay(0x4BD);
    for (i = 1; i <= 0x5AU; i++) {
        t = (float)i / 90.0f;
        MBCapsuleVecChase(W04_HATENA_COS(t), &b, &a, &out);
        MBModelPosSetV(beam, &out);
        HuPrcVSleep();
    }
    MBPlayerCommonMotionKill(playerNo, 0xB);
    MBPlayerCommonMotionKill(playerNo, 0x19);
    MBModelKill(alien);
    MBModelKill(antenna);
    MBModelKill(beam);
}

void fn_1_D80C(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    Mtx mtx;
    s32 model;
    s32 i;
    s32 j;

    Hu3DMotionCalc(MBModelIDGet(work->modelId[0]));
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_28C, mtx);
    model = MBModelCreate(0xF40012, NULL, FALSE);
    work->model232 = model;
    MBModelPosSet(model, mtx[0][3], mtx[1][3], mtx[2][3]);
    model = MBModelCreate(0xF40032, NULL, FALSE);
    work->model234 = model;
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_295, mtx);
    MBModelPosSet(work->model234, mtx[0][3], mtx[1][3], mtx[2][3]);
    Hu3DMotionCalc(MBModelIDGet(model));
    Hu3DModelObjMtxGet(MBModelIDGet(model), lbl_1_data_29E, mtx);
    model = MBModelCreate(0xF40034, NULL, FALSE);
    work->model238 = model;
    MBModelPosSet(model, mtx[0][3], mtx[1][3], mtx[2][3]);
    model = MBModelCreate(0xF40033, NULL, FALSE);
    work->model236 = model;
    MBModelHookSet(work->model238, lbl_1_data_2A8, model);
    model = MBModelCreate(0xF40038, (const int *)lbl_1_data_224, FALSE);
    work->model23A = model;
    MBMotionSet(model, 1, 0x40000001);
    MBModelHookSet(work->model236, lbl_1_data_2B1, model);
    model = MBModelCreate(0xF4001C, NULL, TRUE);
    MBModelHookSet(work->model23A, lbl_1_data_2B8, model);
    PSMTXIdentity(mtx);
    mtxRot(mtx, -45.0f, 180.0f, 90.0f);
    MBModelMtxSet(model, mtx);
    Hu3DMotionCalc(MBModelIDGet(work->model232));
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            Hu3DModelObjMtxGet(MBModelIDGet(work->model232), lbl_1_data_274[i][j], mtx);
            work->targetPos[i][j].x = mtx[0][3];
            work->targetPos[i][j].y = mtx[1][3];
            work->targetPos[i][j].z = mtx[2][3];
        }
    }
    work->model23C = -1;
}

void fn_1_12B68(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    Mtx mtx;
    HuVecF v;
    s32 id;
    s32 model;
    float ang;

    Hu3DMotionCalc(MBModelIDGet(work->modelId[0]));
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_950, mtx);
    work->pathPos.x = mtx[0][3];
    work->pathPos.y = mtx[1][3];
    work->pathPos.z = mtx[2][3];
    id = MBMasuFlagFindPath(-1, 0x4000000);
    MBMasuPosGet(id, &v);
    PSVECSubtract(&v, &work->pathPos, &v);
    work->pathRot.x = work->pathRot.z = 0.0f;
    work->pathRot.y = 180.0 * (atan2(v.x, v.z) / M_PI);
    if (!GWTeamFGet()) {
        model = MBModelCreate(0xF40028, NULL, FALSE);
        work->pathModel[0] = model;
        MBModelLayerSet(model, 3);
        MBModelPosSetV(model, &work->pathPos);
        MBModelRotSetV(model, &work->pathRot);
        MBMotionSpeedSet(model, 0.0f);
        MBMasuPosGet(id, &work->pathPosA);
    } else {
        ang = work->pathRot.y - 90.0f;
        model = MBModelCreate(0xF40028, NULL, TRUE);
        work->pathModel[0] = model;
        MBModelLayerSet(model, 3);
        v.x = work->pathPos.x + 100.0 * sin(M_PI * ang / 180.0);
        v.z = work->pathPos.z + 100.0 * cos(M_PI * ang / 180.0);
        v.y = work->pathPos.y;
        MBModelPosSetV(model, &v);
        MBModelRotSetV(model, &work->pathRot);
        MBMotionSpeedSet(model, 0.0f);
        MBMasuPosGet(id, &work->pathPosA);
        work->pathPosA.x += 100.0 * sin(M_PI * ang / 180.0);
        work->pathPosA.z += 100.0 * cos(M_PI * ang / 180.0);
        ang = 90.0f + work->pathRot.y;
        model = MBModelCreate(0xF40028, NULL, TRUE);
        work->pathModel[1] = model;
        MBModelLayerSet(model, 3);
        v.x = work->pathPos.x + 100.0 * sin(M_PI * ang / 180.0);
        v.z = work->pathPos.z + 100.0 * cos(M_PI * ang / 180.0);
        v.y = work->pathPos.y;
        MBModelPosSetV(model, &v);
        MBModelRotSetV(model, &work->pathRot);
        MBMotionSpeedSet(model, 0.0f);
        MBMasuPosGet(id, &work->pathPosB);
        work->pathPosB.x += 100.0 * sin(M_PI * ang / 180.0);
        work->pathPosB.z += 100.0 * cos(M_PI * ang / 180.0);
    }
}

void fn_1_17730(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    Mtx mtxA;
    Mtx mtxB;
    Mtx mtxC;
    s32 model;

    model = MBModelCreate(0xF40021, NULL, FALSE);
    work->shuttle[2] = model;
    MBModelHookSet(work->modelId[0], lbl_1_data_BF0, model);
    Hu3DMotionCalc(MBModelIDGet(work->modelId[0]));
    Hu3DMotionCalc(MBModelIDGet(work->shuttle[2]));
    model = MBModelCreate(0xF40026, NULL, FALSE);
    work->shuttle[0] = model;
    Hu3DMotionCalc(MBModelIDGet(work->shuttle[2]));
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_BF0, mtxA);
    Hu3DModelObjMtxGet(MBModelIDGet(work->shuttle[2]), lbl_1_data_BF0, mtxB);
    PSMTXConcat(mtxA, mtxB, mtxC);
    MBModelPosSet(model, mtxC[0][3], mtxC[1][3], mtxC[2][3]);
    work->shuttlePos.x = mtxC[0][3];
    work->shuttlePos.y = mtxC[1][3];
    work->shuttlePos.z = mtxC[2][3];
    model = MBModelCreate(0xF40020, NULL, FALSE);
    work->shuttle[1] = model;
    MBModelPosSet(model, mtxC[0][3], mtxC[1][3], mtxC[2][3]);
    MBMotionTimeSet(model, MBMotionMaxTimeGet(model));
    model = MBModelCreate(0xF40022, NULL, FALSE);
    work->pump[0] = model;
    MBModelHookSet(work->shuttle[2], lbl_1_data_BFA, model);
    MBMotionSpeedSet(model, 0.0f);
    model = MBModelCreate(0xF40022, NULL, FALSE);
    work->pump[1] = model;
    MBModelHookSet(work->shuttle[2], lbl_1_data_C03, model);
    MBMotionSpeedSet(model, 0.0f);
    model = MBModelCreate(0xF40023, NULL, FALSE);
    work->shuttleB[0] = model;
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_BF0, mtxB);
    MBModelPosSet(model, mtxB[0][3], mtxB[1][3], mtxB[2][3]);
    MBMotionTimeSet(model, MBMotionMaxTimeGet(model));
    model = MBModelCreate(0xF40024, NULL, FALSE);
    work->shuttleB[1] = model;
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId[0]), lbl_1_data_BF0, mtxB);
    MBModelPosSet(model, mtxB[0][3], mtxB[1][3], mtxB[2][3]);
    MBMotionTimeSet(model, MBMotionMaxTimeGet(model));
}

void fn_1_1D0BC(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 model;
    s32 i;

    model = MBModelCreate(0xF4001E, NULL, FALSE);
    work->sinkeiModel = model;
    MBModelHookSet(work->modelId[0], lbl_1_data_D28, model);
    work->sinkeiAnim = HuSprAnimRead(HuDataSelHeapReadNum(0xF40035, 0x10000000, 2));
    work->animId[0] = Hu3DAnimCreate(work->sinkeiAnim, MBModelIDGet(work->sinkeiModel), lbl_1_data_D04[0]);
    Hu3DAnmNoSet(work->animId[0], 0);
    for (i = 1; i < 9; i++) {
        work->animId[i] = Hu3DAnimLink(work->animId[0], MBModelIDGet(work->sinkeiModel), lbl_1_data_D04[i]);
        Hu3DAnmNoSet(work->animId[i], i);
    }
    work->unk410 = 1;
    work->obj414 = NULL;
}

#pragma dont_inline on
s32 fn_1_231DC(int async)
{
    s32 model;
    s32 statId;
    s32 i;

    if (async == 0) {
        model = MBModelCreate(0x110000, (const int *)lbl_1_data_34, FALSE);
    } else {
        statId = MBDataDirReadAsync(0x110000);
        if (statId >= 0) {
            MBDataAsyncWait(statId);
        }
        HuPrcSleep(2);
        model = MBModelCreate(0x110000, NULL, FALSE);
        MBModelDispSet(model, 0);
        HuPrcVSleep();
        for (i = 0; lbl_1_data_34[i] >= 0; i++) {
            MBMotionCreate(model, lbl_1_data_34[i]);
            HuPrcVSleep();
        }
        MBModelDispSet(model, 1);
    }
    HuDataDirClose(0x110000);
    return model;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_232E4(int async)
{
    s32 model;
    s32 statId;
    s32 i;

    if (async == 0) {
        model = MBModelCreate(0x140001, (const int *)lbl_1_data_0, FALSE);
    } else {
        statId = MBDataDirReadAsync(0x140001);
        if (statId >= 0) {
            MBDataAsyncWait(statId);
        }
        HuPrcSleep(2);
        model = MBModelCreate(0x140001, NULL, FALSE);
        MBModelDispSet(model, 0);
        HuPrcSleep(2);
        for (i = 0; lbl_1_data_0[i] >= 0; i++) {
            MBMotionCreate(model, lbl_1_data_0[i]);
            HuPrcVSleep();
        }
        MBModelDispSet(model, 1);
    }
    HuDataDirClose(0x140000);
    return model;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_9FFC(int masuId, int time)
{
    if (masuId == -1) {
        MBCameraMasuViewSet(MBMasuMoveFlagFindPath(-1, 0x8000), &lbl_1_data_120, &lbl_1_data_114, 1200.0f, -1.0f, time);
    } else {
        MBCameraMasuViewSet(masuId, &lbl_1_data_12C, &lbl_1_data_114, 1500.0f, -1.0f, time);
    }
}
#pragma dont_inline reset

/* Koopa time sub-event, Ztar scene: the Ztar object spins up above modelA, then flies to the space and the
 * slots at level 3 or 4 are promoted (level 3 -> 4 with count 1, level 4 -> count + 1). */
/* PC behavior C (not matched) */
extern void MBPlayerStarAdd(int playerNo, int star);
/* Koopa Time event kind 0: Koopa takes one Star from the leading team (the one that holds the most Stars).
 * koopaMdl, ufoMdl and boxMdl are model ids (the Koopa, the UFO and the box with the Star hook).
 * Returns the group index of the team that lost a Star. */

/* PC behavior C (not matched) */
extern void MBCapsulePlayerMotShiftSet(s32 modelId, s32 motNo, s32 a, s32 b);
extern float MBCapsuleAngleSumLerp(float t, float a, float b);

static s32 lbl_1_data_138[10] = { 0, 0, 1, 1, 1, 1, 1, 2, 2, 2 };
static u32 lbl_1_data_160[3] = { 0x160020, 0x160021, 0x160022 };
static u32 lbl_1_data_16C[3] = { 0x160024, 0x160025, 0x160026 };
static char lbl_1_data_178[13] = "a-itemhook-r";

/* Hides the box of every save slot and resets its space (the mode == 0 half of fn_1_749C). */
static inline void W04BoxHideAll(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 i;

    for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
        (void)i; // MATCH HACK
        MBModelDispSet(box->modelId, FALSE);
        box->hidden = 1;
        MBMasuTypeSet(W04SaveSlotGet(i), 1);
        MBMasuFlagReset(W04SaveSlotGet(i), 1);
    }
}

/* Shows the box of every save slot with a level and marks its space (the mode != 0 half of fn_1_749C). */
static inline void W04BoxShowAll(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04BOX *box = work->box;
    s32 i;

    for (i = 0; i < lbl_1_bss_4BC; i++, box++) {
        if (W04SaveLevelGet(i) != 0) {
            MBModelDispSet(box->modelId, TRUE);
            box->hidden = 0;
            MBMasuTypeSet(W04SaveSlotGet(i), 0);
            MBMasuFlagSet(W04SaveSlotGet(i), 1);
        }
    }
}

void W04KoopaTimeEvent(int type)
{
    Mtx mtx;
    HuVecF pos[5];
    int list[10];
    HuVecF pos70;
    HuVecF pos64;
    HuVecF pos58;
    HuVecF v4c;
    s32 i;
    s32 koopa;
    s32 ufo;
    s32 boxMdl;
    s32 cnt;
    s32 j;
    s32 winner;
    s32 masuId;
    s32 kind;
    s32 cur;
    float t;
    float rotY;

    i = 0;
    cnt = 0;
    for (; i < 10; i++) {
        if (lbl_1_data_138[i] == 0 && !fn_1_9D9C(1)) {
            continue;
        }
        if (lbl_1_data_138[i] == 1 && !fn_1_9D9C(2)) {
            continue;
        }
        if (lbl_1_data_138[i] == 2 && !fn_1_9D9C(4)) {
            continue;
        }
        if (type >= 0 && type != lbl_1_data_138[i]) {
            continue;
        }
        list[cnt] = lbl_1_data_138[i];
        cnt++;
    }
    if (cnt <= 0) {
        return;
    }
    kind = list[MBRandMod(cnt)];
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &pos[0]);
    pos[0].x -= 150.0f;
    cur = masuId;
    for (i = 1; i < 5; i++) {
        cur = (s16)MBCapsuleMasuNextGet((s16)cur, &pos[i]);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, 0);
    }
    koopa = fn_1_231DC(0);
    MBMotionSet(koopa, 1, 0x40000001);
    MBMasuPosGet((s16)masuId, &pos70);
    pos64 = pos70;
    pos64.x += 150.0f;
    MBModelPosSetV(koopa, &pos64);
    MBCameraModelViewSet(koopa, &lbl_1_data_120, &lbl_1_data_114, 1000.0f, -1.0f, -1);
    MBCameraMotionWait();
    ufo = fn_1_232E4(0);
    MBModelDispSet(ufo, 0);
    MBMotionSpeedSet(boxMdl = MBModelDvdFileCreate(0xF40010, NULL, 1), 0.0f);
    MBMotionTimeSet(boxMdl, 0.0f);
    PSMTXIdentity(mtx);
    mtxTransCat(mtx, 50.0f, 0.0f, 0.0f);
    MBModelMtxSet(boxMdl, mtx);
    MBModelScaleSet(boxMdl, 0.7f, 0.7f, 0.7f);
    MBModelRotSet(boxMdl, 0.0f, -90.0f, 0.0f);
    MBModelHookSet(ufo, lbl_1_data_178, boxMdl);
    W04BoxHideAll();
    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    MBAudFXPlay(0x34D);
    MBCapsulePlayerMotShiftSet(koopa, 6, 0, 1);
    MBWinCreate(1, 0x16001F, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBMotionShiftSet(koopa, 1, 0.0f, 8.0f, 0x40000001);
    MBMotionSet(ufo, 9, 0x40000001);
    MBModelDispSet(ufo, 1);
    pos58 = pos[4];
    for (i = 3; i >= 0; i--) {
        PSVECSubtract(&pos[i], &pos58, &v4c);
        rotY = 180.0 * (atan2(v4c.x, v4c.z) / 3.141592653589793);
        for (j = 1; (u32)j <= 0x1B; j++) {
            t = (float)j / 27.0f;
            MBCapsuleVecChase(t, &pos58, &pos[i], &v4c);
            MBModelPosSetV(ufo, &v4c);
            MBModelRotSet(ufo, 0.0f, rotY, 0.0f);
            HuPrcVSleep();
        }
        pos58 = pos[i];
    }
    for (i = 1; (u32)i <= 0x12; i++) {
        t = (float)i / 18.0f;
        MBModelRotSet(ufo, 0.0f, MBCapsuleAngleSumLerp(t, rotY, 30.0f), 0.0f);
        HuPrcVSleep();
    }
    MBMotionShiftSet(ufo, 8, 0.0f, 16.0f, 0x40000001);
    fn_1_9FFC(-1, 60);
    MBMotionShiftSet(koopa, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 1; (u32)i <= 0x1E; i++) {
        t = (float)i / 30.0f;
        MBModelRotSet(koopa, 0.0f, MBCapsuleAngleSumLerp(t, 0.0f, -30.0f), 0.0f);
        if (MBMotionTimeGet(koopa) == 9.0f || MBMotionTimeGet(koopa) == 29.0f) {
            MBAudFXPlay(0x34B);
        }
        HuPrcVSleep();
    }
    MBAudFXPlay(0x352);
    MBCapsulePlayerMotShiftSet(koopa, 3, 0, 1);
    MBMotionShiftSet(koopa, 1, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, lbl_1_data_160[kind], 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBAudFXPlay(0x351);
    MBWinCreate(1, 0x160023, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBAudFXPlay(0x34F);
    MBCapsulePlayerMotShiftSet(koopa, 4, 0, 1);
    winner = -1;
    switch (kind) {
        case 0:
            winner = fn_1_8538(koopa, ufo, boxMdl);
            break;
        case 1:
            fn_1_8F78(koopa, ufo, boxMdl);
            break;
        case 2:
            fn_1_97CC(koopa, ufo, boxMdl);
            break;
        default:
            break;
    }
    MBMotionSpeedSet(boxMdl, -1.0f);
    while (MBMotionTimeGet(boxMdl) > 0.0f) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x352);
    MBCapsulePlayerMotShiftSet(koopa, 3, 0, 1);
    MBMotionShiftSet(koopa, 1, 0.0f, 8.0f, 0x40000001);
    MBWinCreate(1, lbl_1_data_16C[kind], 7);
    if (winner >= 0) {
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(MBPlayerGrpPlayerGet(winner)), 0);
        } else {
            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(winner), 0);
        }
    }
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBAudFXPlay(0x351);
    MBWinCreate(1, 0x160027, 7);
    MBTopWinPlayerDisable(-1);
    MBTopWinWait();
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    W04BoxShowAll();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, 1);
    }
    HuDataDirClose(0xF40000);
    HuDataDirClose(0x140000);
    MBModelKill(koopa);
    MBModelKill(ufo);
    MBModelKill(boxMdl);
}

s32 fn_1_8538(int koopaMdl, int ufoMdl, int boxMdl)
{
    s32 list[8];
    s32 flag[8];
    HuVecF out;
    HuVecF pos;
    HuVecF vA;
    HuVecF vB;
    HuVecF vC;
    HuVecF mpos;
    HuVecF mrot;
    s32 k;
    s32 i;
    s32 starObj;
    s32 cnt;
    s32 j;
    s32 total;
    s32 p;
    s32 maxStar;
    s32 winner;
    float t;
    float s;

    MBWipeDissolveFadeOut();
    MBModelDispSet(koopaMdl, FALSE);
    MBModelDispSet(ufoMdl, FALSE);
    starObj = MBStarObjCreate();
    MBStarObjDispSet(starObj, FALSE);

    maxStar = 0;
    winner = -1;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        p = MBPlayerGrpPlayerGet(i);
        if (MBPlayerStarGet(p) > maxStar) {
            maxStar = MBPlayerStarGet(p);
        }
    }

    for (i = 0, cnt = 0; i < MBPlayerTurnNum; i++) {
        p = MBPlayerGrpPlayerGet(i);
        if (MBPlayerStarGet(p) == maxStar) {
            list[cnt] = i;
            cnt++;
        }
    }
    winner = list[MBRandMod(cnt)];

    total = 0;
    for (i = 1; i < MBMasuNumGet(); i++) {
        s32 grp;

        for (k = 0, cnt = 0; k < MBPlayerNum; k++) {
            flag[k] = 0;
            if (((s16 *)&GwPlayer[k])[8] == i) {
                if (MBPlayerStarGet(k) > 0) {
                    grp = (((u8 *)&GwPlayer[k])[0xE] >> 5) & 3;
                    if (winner == grp) {
                        MBPlayerCommonMotionCreate(k, 13);
                        flag[k] = 1;
                        if (MBPlayerMoveFlagTeamCheck(k)) {
                            list[cnt] = k;
                            cnt++;
                        }
                    }
                }
            }
        }

        if (cnt > 0) {
            fn_1_9FFC(i, -1);
            MBCameraMotionWait();
            for (k = 0; k < MBPlayerNum; k++) {
                if (((s16 *)&GwPlayer[k])[8] == i) {
                    MBPlayerDispSet(k, TRUE);
                }
            }
            MBWipeDissolveFadeIn();

            for (k = 0; k < cnt; k++) {
                MBAudFXPlay(0xA);
                MBPlayerStarAdd(list[k], -1);
                MBPlayerPosGet(list[k], &pos);
                vA = pos;
                vA.y += 100.0f;
                vB = pos;
                vB.y += 250.0f;
                vC = pos;
                vC.y += 700.0f;

                MBStarObjDispSet(starObj, TRUE);
                for (j = 1; (u32)j <= 60; j++) {
                    t = j / 60.0f;
                    s = sin(M_PI * (90.0f * t) / 180.0);
                    MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &vA, &vB, &out);
                    MBStarObjPosSetV(starObj, &out);
                    MBStarObjRotSet(starObj, 0.0f, 360.0f * t, 0.0f);
                    MBStarObjScaleSet(starObj, s, s, s);
                    HuPrcVSleep();
                }
                MBAudFXPlay(0x1F);
                HuPrcSleep(0x12);
                for (j = 1; (u32)j <= 60; j++) {
                    t = j / 60.0f;
                    MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &vB, &vC, &out);
                    MBStarObjPosSetV(starObj, &out);
                    MBStarObjRotSet(starObj, 0.0f, 360.0f * t, 0.0f);
                    HuPrcVSleep();
                }
                MBStarObjDispSet(starObj, FALSE);
                total++;
            }

            for (k = 0; k < MBPlayerNum; k++) {
                if (flag[k] != 0) {
                    MBPlayerWinLoseVoicePlay(k, 13, 0x208);
                    MBPlayerMotionShiftSet(k, 13, 0.0f, 8.0f, 0);
                    if (MBPlayerMoveFlagTeamCheck(k)) {
                        MBCoinDispPlayerCreate(1, k, -1, TRUE, TRUE);
                    }
                }
            }
            HuPrcSleep(0xD2);
            MBWipeDissolveFadeOut();
            for (k = 0; k < MBPlayerNum; k++) {
                if (flag[k] != 0) {
                    MBPlayerMotionSet(k, 1, 0x40000001);
                    MBPlayerCommonMotionKill(k, 13);
                }
            }
            for (k = 0; k < MBPlayerNum; k++) {
                if (((s16 *)&GwPlayer[k])[8] == i) {
                    MBPlayerDispSet(k, FALSE);
                }
            }
        }
    }

    fn_1_9FFC(-1, -1);
    MBCameraMotionWait();
    MBModelDispSet(koopaMdl, TRUE);
    MBModelDispSet(ufoMdl, TRUE);
    MBWipeDissolveFadeIn();
    MBMotionSpeedSet(boxMdl, 1.0f);

    for (i = 0; i < total; i++) {
        MBModelPosGet(ufoMdl, &mpos);
        MBModelRotGet(ufoMdl, &mrot);
        vA.x = mpos.x + (100.0f * 0.6f) * sin(M_PI * mrot.y / 180.0);
        vA.y = mpos.y + 75.0f;
        vA.z = mpos.z + (100.0f * 0.6f) * cos(M_PI * mrot.y / 180.0);
        vB = vA;
        vB.y += 700.0f;

        MBAudFXPlay(0x1F);
        MBStarObjDispSet(starObj, TRUE);
        for (k = 0; (u32)k < 60; k++) {
            t = k / 60.0f;
            s = cos(M_PI * (90.0f * t) / 180.0);
            MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &vB, &vA, &out);
            MBStarObjPosSetV(starObj, &out);
            MBStarObjRotSet(starObj, 0.0f, 360.0f * t, 0.0f);
            MBStarObjScaleSet(starObj, s, s, s);
            HuPrcVSleep();
        }
    }

    for (i = 0; i < lbl_1_bss_4BC; i++) {
        s32 level;
        s32 slotCnt;
        s32 newCnt;
        BOOL party = GwSystem.partyF;

        if (party) {
            level = lbl_1_bss_4C4->slot[i].level;
        } else {
            level = lbl_1_bss_4C0->level[i];
        }
        if (level == 1) {
            BOOL party2 = GwSystem.partyF;
            if (party2) {
                slotCnt = lbl_1_bss_4C4->slot[i].count;
            } else {
                slotCnt = 1;
            }
            newCnt = total + slotCnt;
            if (newCnt > 999) {
                newCnt = 999;
            }
            {
                BOOL party3 = GwSystem.partyF;
                if (party3) {
                    lbl_1_bss_4C4->slot[i].count = newCnt;
                }
            }
            break;
        }
    }

    MBStarObjKill(starObj);
    return winner;
}

extern OMOBJ *MBCapsuleGlowEffCreate(void);

/* PC behavior C (not matched) */
extern int MBCapsuleGlowEffDispGet(OMOBJ *obj);
extern OMOBJ *MBCapsuleCoinEffCreate(void);
extern void MBCapsuleCoinEffKill(OMOBJ *obj);
extern int MBCapsuleCoinEffNumGet(OMOBJ *obj);
extern int MBCapsuleCoinEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float scale, float gravity, int time, int arg);
extern BOOL MBCapsuleCoinEffMaxYSet(OMOBJ *obj, int coinNo, float maxY);
extern void MBCapsuleCoinGlowSet(OMOBJ *obj, OMOBJ *glowObj);
/* Koopa Time event kind 1: Koopa takes up to 10 coins from each team standing on the same space,
 * then the coins fly out of the box. koopaMdl, ufoMdl and boxMdl are model ids (the Koopa, the
 * UFO and the box). */

void fn_1_8F78(int koopaMdl, int ufoMdl, int boxMdl)
{
    Mtx mtx;
    int list[8];
    int addNum[8];
    int sign[8];
    int split[8];
    HuVecF spawn;
    HuVecF target;
    HuVecF pos;
    HuVecF rot;
    HuVecF vel;
    OMOBJ *glowObj;
    OMOBJ *coinObj;
    int totalCoins;
    int masu;
    int i;
    int cnt;
    int grp;
    int effNo;

    MBWipeDissolveFadeOut();
    MBModelDispSet(koopaMdl, FALSE);
    MBModelDispSet(ufoMdl, FALSE);
    totalCoins = 0;
    for (masu = 1; masu < MBMasuNumGet(); masu++) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            addNum[i] = sign[i] = 0;
        }
        for (i = 0, cnt = 0; i < MBPlayerNum; i++) {
            if (masu == GwPlayer[i].masuId) {
                list[cnt] = i;
                MBPlayerCommonMotionCreate(list[cnt], 10);
                if (MBPlayerMoveFlagTeamCheck(list[cnt])) {
                    grp = W04PlayerGrpGet(list[cnt]);
                    addNum[grp] = -10;
                    sign[grp] = -1;
                    split[i] = 1;
                    if (MBPlayerCoinGet(list[cnt]) >= 10) {
                        totalCoins += 10;
                    } else {
                        totalCoins += MBPlayerCoinGet(list[cnt]);
                    }
                }
                cnt++;
            }
        }
        if (cnt <= 0) {
            continue;
        }
        fn_1_9FFC(masu, -1);
        MBCameraMotionWait();
        for (i = 0; i < MBPlayerNum; i++) {
            if (masu == GwPlayer[i].masuId) {
                MBPlayerDispSet(i, TRUE);
            }
        }
        MBWipeDissolveFadeIn();
        MBCoinAddAllExec(0, addNum, sign, TRUE, FALSE, TRUE, TRUE, split);
        for (i = 0; i < cnt; i++) {
            MBPlayerWinLoseVoicePlay(list[i], 10, 0x207);
            MBPlayerMotionShiftSet(list[i], 10, 0.0f, 8.0f, 0);
        }
        HuPrcSleep(0x48);
        MBWipeDissolveFadeOut();
        for (i = 0; i < cnt; i++) {
            MBPlayerMotionSet(list[i], 1, 0x40000001);
            MBPlayerCommonMotionKill(list[i], 10);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (masu == GwPlayer[i].masuId) {
                MBPlayerDispSet(i, FALSE);
            }
        }
    }
    fn_1_9FFC(-1, -1);
    MBCameraMotionWait();
    MBModelDispSet(koopaMdl, TRUE);
    MBModelDispSet(ufoMdl, TRUE);
    if (totalCoins >= 30) {
        PSMTXIdentity(mtx);
        mtxRotCat(mtx, 152.0f, 19.0f, -53.0f);
        mtxTransCat(mtx, 43.75f, -44.625f, -35.125f);
        MBModelMtxSet(boxMdl, mtx);
        MBModelRotSet(boxMdl, 0.0f, 0.0f, 0.0f);
        MBMotionSet(ufoMdl, 10, 0x40000001);
        MBMotionSpeedSet(ufoMdl, 0.5f);
        MBModelPosGet(ufoMdl, &pos);
        MBModelRotGet(ufoMdl, &rot);
        target.x = (float)(pos.x + 60.000003814697266 * sin(M_PI * rot.y / 180.0));
        target.y = 50.0f + pos.y;
        target.z = (float)(pos.z + 60.000003814697266 * cos(M_PI * rot.y / 180.0));
    } else {
        MBModelPosGet(ufoMdl, &pos);
        MBModelRotGet(ufoMdl, &rot);
        target.x = pos.x;
        target.y = 150.0f + pos.y;
        target.z = pos.z;
    }
    MBWipeDissolveFadeIn();
    if (totalCoins != 0) {
        MBMotionSpeedSet(boxMdl, 1.0f);
        glowObj = MBCapsuleGlowEffCreate();
        coinObj = MBCapsuleCoinEffCreate();
        MBCapsuleCoinGlowSet(coinObj, glowObj);
        for (masu = 0; masu < totalCoins; masu++) {
            spawn.x = pos.x + 0.5f * (100.0f * (-0.5f + 3.7252903e-9f * (float)MBRandMod(0x10000000)));
            spawn.y = 1000.0f + pos.y;
            spawn.z = pos.z + 0.5f * (100.0f * (-0.5f + 3.7252903e-9f * (float)MBRandMod(0x10000000)));
            vel.x = vel.y = vel.z = 0.0f;
            effNo = MBCapsuleCoinEffAdd(coinObj, &spawn, &vel, 0.75f, 4.9f, 30, 4);
            if (effNo >= 0) {
                MBCapsuleCoinEffMaxYSet(coinObj, effNo, 150.0f + pos.y);
            }
            HuPrcVSleep();
        }
        while (MBCapsuleCoinEffNumGet(coinObj) > 0) {
            HuPrcVSleep();
        }
        while (MBCapsuleGlowEffDispGet(glowObj) > 0) {
            HuPrcVSleep();
        }
        MBCapsuleCoinEffKill(coinObj);
        MBCapsuleGlowEffKill(glowObj);
    }
    for (masu = 0; masu < lbl_1_bss_4BC; masu++) {
        if (W04SaveLevelGet(masu) == 2) {
            W04SaveCountSet(masu, totalCoins + W04SaveCountGet(masu));
            break;
        }
    }
}

void fn_1_97CC(int playerNo, int modelA, int modelB)
{
    HuVecF pos;
    HuVecF dst;
    HuVecF src;
    HuVecF rot;
    HuVecF out;
    s32 obj;
    s32 i;
    float t;
    float scale;

    MBMotionSpeedSet(modelB, 1.0f);
    MBModelPosGet(modelA, &pos);
    MBModelRotGet(modelA, &rot);
    dst.x = pos.x + 60.000003814697266 * sin(M_PI * rot.y / 180.0);
    dst.y = 75.0f + pos.y;
    dst.z = pos.z + 60.000003814697266 * cos(M_PI * rot.y / 180.0);
    src = dst;
    src.y += 250.0f;
    obj = MBZtarObjCreate();
    for (i = 1; (u32)i <= 60; i++) {
        t = i / 60.0f;
        scale = sin(M_PI * (90.0f * t) / 180.0);
        MBZtarObjPosSetV(obj, &src);
        MBZtarObjRotSet(obj, 0.0f, 360.0f * t, 0.0f);
        MBZtarObjScaleSet(obj, scale, scale, scale);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBAudFXPlay(31);
    for (i = 0; (u32)i < 60; i++) {
        t = i / 60.0f;
        scale = cos(M_PI * (90.0f * t) / 180.0);
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &src, &dst, &out);
        MBZtarObjPosSetV(obj, &out);
        MBZtarObjRotSet(obj, 0.0f, 360.0f * t, 0.0f);
        MBZtarObjScaleSet(obj, scale, scale, scale);
        HuPrcVSleep();
    }
    for (i = 0; i < lbl_1_bss_4BC; i++) {
        if (W04SaveLevelGet(i) == 3 || W04SaveLevelGet(i) == 4) {
            if (W04SaveLevelGet(i) == 3) {
                W04SaveLevelSet(i, 4);
                W04SaveCountSet(i, 1);
            } else {
                W04SaveCountSet(i, W04SaveCountGet(i) + 1);
            }
            break;
        }
    }
    MBZtarObjKill(obj);
}

/* Early turn hook: when the player's move flag check is false, park the toll booth gate. */
void W04EarlyTurnHook(int playerNo)
{
    W04WORK *work = &lbl_1_bss_A0;

    if (!MBPlayerMoveFlagCheck2(playerNo)) {
        fn_1_B42C();
        MBMotionTimeSet(work->model22C, 0.0f);
        MBMotionSpeedSet(work->model22C, 0.0f);
        MBMotionTimeSet(work->model230, 0.0f);
        MBMotionSpeedSet(work->model230, 0.0f);
        work->model224 = playerNo;
        fn_1_DAD4(playerNo, GwPlayer[playerNo].masuId);
    }
}

void W04TeresaEndHook(void)
{
    s32 i;
    BOOL party = GwSystem.partyF;

    if (!party) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (MBPlayerStarGet(i) >= 3) {
                MBWipeDissolveFadeOut();
                MBCameraPlayerViewNextSnapSet(i, 0);
                MBCameraMotionWait();
                MBWipeDissolveFadeIn();
                MBSingleWin(i);
            }
        }
    }
}

/* Returns 0x10 when exactly one slot is in use. */
int W04CapsuleSelectComGet(void)
{
    s32 i = 0;
    s32 count = 0;

    for (; i < lbl_1_bss_4BC; i++) {
        s32 level;
        BOOL party = GwSystem.partyF;

        if (party) {
            level = lbl_1_bss_4C4->slot[i].level;
        } else {
            level = lbl_1_bss_4C0->level[i];
        }
        if (level != 0) {
            count++;
        }
    }
    if (count == 1) {
        return 0x10;
    }
    return 0;
}

typedef struct {
    /* 0x0 */ s32 masuId;
    /* 0x4 */ float dist;
} W04MASUDIST; /* size 0x8 */

/* Opening help: a model flies from the camera to the nearest space in the list sorted by distance, with help
 * windows. */
void W04OpeningHelp(void)
{
    W04MASUDIST list[8];
    HuVecF camPos;
    HuVecF masuPos;
    HuVecF diff;
    HuVecF rot;
    HuVecF offset;
    W04MASUDIST tmp;
    MBVIEW view;
    float zoom;
    float t;
    float camZoom;
    s16 i;
    s16 j;
    MBMODELID model;
    s16 count;
    s16 maxTime;
    BOOL party;
    BOOL party2;
    BOOL party3;

    model = MBModelCreate(0xF004A, NULL, FALSE);
    MBModelDispSet(model, FALSE);
    MBAudFXPlay(0x348);
    party = GwSystem.partyF;
    if (party) {
        MBWinCreate(1, 0x160000, 0);
    } else {
        MBWinCreate(1, 0x160004, 0);
    }
    MBTopWinWait();
    MBCameraPush();
    zoom = MBCameraZoomGet();
    MBCameraViewGet(2, &view);
    camZoom = 3000.0f;
    MBCameraPosGet(&camPos);
    MBModelPosSetV(model, &camPos);
    offset.x = offset.z = 0.0f;
    offset.y = 100.0f;
    rot.y = rot.z = 0.0f;
    rot.x = -30.0f;
    MBCameraModelViewSet(model, &rot, &offset, camZoom, -1.0f, 60);
    MBCameraMotionWait();
    for (i = 1, count = 0; i < MBMasuNumGet(); i++) {
        if (MBMasuFlagGet(i) & 1) {
            MBMasuPosGet(i, &masuPos);
            PSVECSubtract(&masuPos, &camPos, &diff);
            list[count].masuId = i;
            list[count].dist = PSVECMag(&diff);
            count++;
        }
    }
    for (i = 0; i < lbl_1_bss_4BC; i++) {
        for (j = i + 1; j < lbl_1_bss_4BC; j++) {
            if (list[i].dist > list[j].dist) {
                tmp = list[i];
                list[i] = list[j];
                list[j] = tmp;
            }
        }
    }
    maxTime = list[0].dist / 75.0f;
    if ((u32)maxTime < 30) {
        maxTime = 30;
    }
    MBModelPosGet(model, &camPos);
    MBMasuPosGet(list[0].masuId, &masuPos);
    for (i = 1; i <= maxTime; i++) {
        t = (float)i / (float)maxTime;
        MBCapsuleVecChase(sin(M_PI * (90.0f * t) / 180.0), &camPos, &masuPos, &offset);
        MBModelPosSetV(model, &offset);
        HuPrcVSleep();
    }
    MBCameraMotionWait();
    party2 = GwSystem.partyF;
    if (party2) {
        MBWinCreate(1, 0x160001, 0);
        MBTopWinWait();
        MBWinCreate(1, 0x160002, 0);
        MBTopWinWait();
    } else {
        MBWinCreate(1, 0x160005, 0);
        MBTopWinWait();
    }
    MBWipeDissolveFadeOut();
    MBCameraPop(1);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
    party3 = GwSystem.partyF;
    if (party3) {
        MBWinCreate(1, 0x160003, 0);
        MBTopWinWait();
    } else {
        MBAudFXPlay(0x348);
        MBWinCreate(1, 0x160006, 0);
        MBTopWinWait();
    }
    MBModelKill(model);
}

/* Walk-post event A (space flag 0x02800000): the player (and partner) goes through a door or jump pad. */
void fn_1_A76C(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    Mtx mtx;
    HuVecF playerPos;
    HuVecF hookPos;
    HuVecF diff;
    s32 seNo;
    s32 seNo2;
    s32 masuNext;
    s32 masuNext2;
    s32 masuNext3;
    s32 otherNo;
    s32 doorModel;
    s32 doorModel2;
    s32 side;
    s32 done;
    float angle;

    done = 0;
    MBWalkNumDispSet(playerNo, 0);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcStart(playerNo);
    otherNo = MBPlayerOtherGet(playerNo);
    if (otherNo >= 0) {
        MBPlayerCmdProcCreate(otherNo);
        MBPlayerCmdProcStart(otherNo);
    }
    masuNext = MBCapsuleMasuNextGet(masuId, NULL);
    masuNext2 = MBCapsuleMasuNextGet(masuNext, NULL);
    masuNext3 = MBCapsuleMasuNextGet(masuNext2, NULL);
    if (MBMasuFlagGet(masuId) & 0x2000000) {
        side = 0;
        doorModel2 = work->model22A;
        doorModel = work->model22C;
    } else {
        side = 1;
        doorModel2 = work->model22E;
        doorModel = work->model230;
    }
    if (otherNo >= 0) {
        MBPlayerStopWait(playerNo);
    }
    Hu3DModelObjMtxGet(MBModelIDGet(doorModel), lbl_1_data_1C0[side], mtx);
    hookPos.x = mtx[0][3];
    hookPos.y = mtx[1][3];
    hookPos.z = mtx[2][3];
    MBPlayerPosGet(playerNo, &playerPos);
    done = 0;
    if (MBMotionTimeGet(doorModel) > 0.0f) {
        PSVECSubtract(&hookPos, &playerPos, &diff);
        angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
        MBPlayerCmdAngleSetPush(playerNo, angle);
        MBPlayerCmdProcWait(playerNo);
        seNo = MBAudFXPlay(0x4B9);
        MBMotionSpeedSet(doorModel, -1.0f);
        while (MBMotionTimeGet(doorModel) > 0.0f) {
            HuPrcVSleep();
        }
        if (seNo != -1) {
            MBAudFXStop(seNo);
        }
        done = 1;
    }
    if (side == 0) {
        if (done == 0) {
            PSVECSubtract(&hookPos, &playerPos, &diff);
            angle = 180.0 * (atan2(diff.x, diff.z) / M_PI);
            MBPlayerCmdAngleSetPush(playerNo, angle);
            MBPlayerCmdProcWait(playerNo);
        }
        MBAudFXPlay(0x4B8);
        MBMotionSpeedSet(doorModel2, 1.0f);
        while (!MBMotionEndCheck(doorModel2)) {
            HuPrcVSleep();
        }
    }
    if (otherNo >= 0) {
        MBPlayerCmdMoveToObjPush(playerNo, 4, 0, doorModel, lbl_1_data_1DC[side]);
        MBPlayerCmdMoveToObjPush(otherNo, 4, 0, doorModel, lbl_1_data_1F8[side]);
    } else {
        MBPlayerCmdMoveToObjPush(playerNo, 4, 0, doorModel, lbl_1_data_1C0[side]);
    }
    MBPlayerCmdAngleSetPush(playerNo, 0.0f);
    MBPlayerCmdAngleSetPush(otherNo, 0.0f);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(otherNo);
    if (side == 0) {
        MBAudFXPlay(0x4B8);
        MBMotionSpeedSet(doorModel2, -1.0f);
        while (MBMotionTimeGet(doorModel2) > 0.0f) {
            HuPrcVSleep();
        }
    }
    GwPlayer[playerNo].masuIdNext = masuNext2;
    seNo = MBAudFXPlay(0x4B9);
    omVibrate(playerNo, 60, 4, 4);
    if (otherNo >= 0) {
        omVibrate(otherNo, 60, 4, 4);
    }
    MBMotionSpeedSet(doorModel, 1.0f);
    while (!MBMotionEndCheck(doorModel)) {
        HuPrcVSleep();
    }
    if (seNo != -1) {
        MBAudFXStop(seNo);
    }
    GwPlayer[playerNo].masuId = masuNext2;
    if (side == 1) {
        MBAudFXPlay(0x4B8);
        MBMotionSpeedSet(doorModel2, 1.0f);
        while (!MBMotionEndCheck(doorModel2)) {
            HuPrcVSleep();
        }
        GwPlayer[playerNo].masuIdNext = masuNext3;
        if (otherNo >= 0) {
            MBPlayerCmdMasuJumpPush(playerNo, 4, 0, masuNext3);
            MBMasuPosGet(masuNext3, &hookPos);
            hookPos.z += -100.0f;
            MBPlayerCmdMoveToVPush(otherNo, 4, 0, &hookPos);
        } else {
            MBPlayerCmdMasuJumpPush(playerNo, 4, 0, masuNext3);
        }
        MBPlayerCmdAngleSetPush(playerNo, 0.0f);
        MBPlayerCmdAngleSetPush(otherNo, 0.0f);
        MBPlayerCmdProcWait(playerNo);
        MBPlayerCmdProcWait(otherNo);
        GwPlayer[playerNo].masuId = masuNext3;
        if (otherNo >= 0) {
            GwPlayer[playerNo].masuId = masuNext3;
        }
        MBAudFXPlay(0x4B8);
        MBMotionSpeedSet(doorModel2, -1.0f);
        while (MBMotionTimeGet(doorModel2) > 0.0f) {
            HuPrcVSleep();
        }
    }
    MBWalkNumDispSet(playerNo, 1);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(otherNo);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(otherNo);
}

/* Walk-post event B (space flag 0x4000): toll booth. Paying 10 coins sends the player down the other branch. */
void fn_1_AE98(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 choice;
    s32 i;
    s32 pathA;
    s32 pathB;
    s32 comPrefer;
    s32 used;
    s32 idx;
    s32 masuNext;
    s32 paid;
    s32 cost;
    s32 free;
    s32 used2;

    paid = 0;
    comPrefer = 0;
    MBWalkNumDispSet(playerNo, 0);
    if (GWTeamFGet()) {
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerStopWait(playerNo);
    }
    MBCameraViewSet(playerNo, 1);
    MBPlayerRotateStart(playerNo, -135, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBMotionTimeSet(work->model226, 0.0f);
    MBMotionSpeedSet(work->model226, 1.0f);
    while (!MBMotionEndCheck(work->model226)) {
        HuPrcVSleep();
    }
    choice = 2;
    while (choice == 2 && MBPlayerCoinGet(playerNo) >= 10) {
        MBAudFXPlay(0x35D);
        MBWinCreateChoice(2, 0x160073, 0x15, 0);
        if (!GWTeamFGet()) {
            MBTopWinInsertMesSet(MBPlayerNameMesGet(playerNo), 0);
        } else {
            s32 grp = GwPlayer[playerNo].grp;

            MBTopWinInsertMesSet(MBPlayerTagNameMesGet(grp), 0);
        }
        if (GwPlayer[playerNo].comF) {
            pathA = MBMasuFlagSearch(MBMasuFlagFindPath(-1, 0x2000), 1);
            pathB = MBMasuFlagSearch(MBMasuFlagFindPath(-1, 0x1000), 1);
            if (pathA > 0xFF || pathB > 0xFF) {
                if (pathB > 0xFF) {
                    comPrefer = 1;
                }
            } else if (pathA < pathB) {
                comPrefer = 1;
            }
            if (comPrefer) {
                if (pathA <= GwPlayer[playerNo].walkNum) {
                    BOOL party = GwSystem.partyF;

                    if (party) {
                        cost = 10;
                    } else {
                        for (i = 0, used = 0; i < lbl_1_bss_4BC; i++) {
                            idx = i;
                            if (W04SaveLevelGet(idx) != 0) {
                                used++;
                            }
                        }
                        used2 = used;
                        free = lbl_1_bss_4BC - used2;
                        cost = (free + 1) * 5;
                    }
                    if (MBPlayerCoinGet(playerNo) >= cost + 10) {
                        goto up;
                    }
                    MBComChoiceDownSet();
                    goto done;
                }
up:
                MBComChoiceUpSet();
            } else {
                MBComChoiceDownSet();
            }
done:
            ;
        }
        MBTopWinWait();
        choice = MBTopWinChoiceGet();
        if (choice == 0) {
            paid = 1;
        }
        if (choice == 2) {
            MBScrollExec(playerNo, 0);
        }
        HuPrcVSleep();
    }
    if (paid == 0) {
        MBAudFXPlay(0x35E);
        MBWinCreate(1, 0x160075, 0x15);
        MBTopWinWait();
        MBMotionSpeedSet(work->model226, -1.0f);
        MBWalkNumDispSet(playerNo, 1);
        MBCameraViewSet(playerNo, 2);
    } else {
        MBCoinAddProcExec(0, playerNo, -10, -1, 1, 0, 0, 1);
        MBMotionTimeSet(work->model228, 0.0f);
        MBMotionSpeedSet(work->model228, 1.0f);
        while (!MBMotionEndCheck(work->model228)) {
            HuPrcVSleep();
        }
        MBAudFXPlay(0x35F);
        MBWinCreate(1, 0x160074, 0x15);
        MBTopWinWait();
        MBMotionSpeedSet(work->model226, -1.0f);
        MBBranchFlagReset(0x2000);
        MBBranchFlagSet(0x1000);
        masuNext = MBCapsuleMasuNextGet(masuId, NULL);
        GwPlayer[playerNo].masuIdNext = (s16)masuNext;
        MBPlayerWalkExec(playerNo, NULL, NULL, (s16)MBPlayerWalkSpeedGet(), NULL, 1);
        GwPlayer[playerNo].masuId = (s16)masuNext;
        MBPlayerPosFixSnapSet(playerNo, 1);
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        if (MBPlayerOtherGet(playerNo) >= 0) {
            MBPlayerStopWait(playerNo);
        }
        MBMotionSpeedSet(work->model228, -1.0f);
        while (MBMotionTimeGet(work->model228) > 0.0f) {
            HuPrcVSleep();
        }
        MBBranchFlagReset(0x1000);
        MBBranchFlagSet(0x2000);
        MBWalkNumDispSet(playerNo, 1);
        MBCameraViewSet(playerNo, 2);
    }
}

extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBCapsuleEffColorSet(GXColor *color, u32 rnd);
extern int MBCapsuleGlowEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, u32 time, float scale, float rot, float unk, GXColor color);
extern u32 lbl_1_data_EC4[4];
extern HuVecF lbl_1_data_B30[8];
extern HuVecF lbl_1_data_B90[8];

#pragma dont_inline on
s32 fn_1_23038(int a, int b)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 hook = work->hookParent;
    s32 child;

    MBModelDispSet(hook, 1);
    MBModelPosSet(hook, 0.0f, 0.0f, 0.0f);
    MBModelRotSet(hook, 0.0f, 0.0f, 0.0f);
    MBModelScaleSet(hook, 1.0f, 1.0f, 1.0f);
    child = MBModelDvdFileCreate(lbl_1_data_EC4[b], NULL, TRUE);
    work->hookChild = child;
    MBModelHookSet(hook, lbl_1_data_2B8, child);
    MBMotionSpeedSet(child, 0.0f);
    if (a) {
        HuPrcVSleep();
    }
    HuDataDirClose(0xF40000);
    return hook;
}
#pragma dont_inline reset

typedef struct W04EventBuf_s {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
} W04EVENTBUF;

#pragma dont_inline on
void fn_1_17284(int a, int b)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04EVENTBUF *mem;
    W04EVENTBUF *buf;

    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04EVENTBUF), 0x10000000);
    buf = work->buf354[a] = mem;
    memset(buf, 0, sizeof(W04EVENTBUF));
    buf->unk00 = b;
    if (b < 0) {
        buf->unk04 = GwPlayer[b].comDif;
    }
    buf->unk08 = 0;
    buf->unk0C = 0;
    buf->unk10 = 0;
}
#pragma dont_inline reset

typedef struct W04EventCell_s {
    /* 0x00 */ s32 modelId;
    /* 0x04 */ s32 timer;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 state;
    /* 0x14 */ HuVecF pos;
    /* 0x20 */ HuVecF rot;
} W04EVENTCELL; /* sizeof == 0x2C */

void fn_1_16E68(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04EVENTCELL *cell;
    s32 i;

    cell = obj->data;
    if (MBKillCheck() || work->obj350 == NULL) {
        if (!MBKillCheck()) {
            for (i = 0; i < 8; i++, cell++) {
                if (cell->modelId != -1) {
                    MBModelKill(cell->modelId);
                }
            }
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 8; i++, cell++) {
        switch (cell->state) {
            case 0:
                break;
            case 1:
                if (++cell->timer >= cell->unk0C) {
                    MBMotionShiftSet(cell->modelId, 2, 0.0f, 8.0f, 0x40000001);
                    cell->timer = 0;
                    cell->state++;
                }
                break;
            case 2:
                if (++cell->timer >= cell->unk08) {
                    MBMotionShiftSet(cell->modelId, 1, 0.0f, 8.0f, 0x40000001);
                    cell->timer = 0;
                    cell->state = 0;
                }
                break;
        }
    }
}

#pragma dont_inline on
void fn_1_165D4(HuVecF *pos)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF effPos;
    HuVecF vel;
    GXColor color;
    float ang1;
    float ang2;
    float speed;
    int i;

    for (i = 0; i < 0x7F; i++) {
        effPos.x = pos->x + 50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        effPos.y = pos->y + 50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        effPos.z = pos->z + 50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        ang1 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        ang2 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        speed = 5.0f * (0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        vel.x = speed * (MBSinDeg(ang2) * MBSinDeg(ang1));
        vel.y = speed * MBCosDeg(ang1);
        vel.z = speed * (MBCosDeg(ang2) * MBSinDeg(ang1));
        color.r = (u8)(192.0f + 63.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        color.g = (u8)(192.0f + 63.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        color.b = (u8)(64.0f + 127.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        color.a = (u8)(192.0f + 63.0f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)));
        MBCapsuleGlowEffAdd(work->obj330, effPos, vel,
            (u32)(60.0f * (0.5f + 0.2f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))),
            100.0f * (0.2f + 0.05f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))),
            5.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)), 0.0f, color);
    }
}
#pragma dont_inline reset

void fn_1_16C48(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 i;
    OMOBJ *obj;
    W04EVENTCELL *mem;
    W04EVENTCELL *cell;

    work->obj350 = obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_16E68);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04EVENTCELL) * 8, 0x10000000);
    cell = obj->data = mem;
    memset(cell, 0, sizeof(W04EVENTCELL) * 8);
    for (i = 0; i < 8; i++, cell++) {
        int motTbl[8];

        cell->pos = lbl_1_data_B30[i];
        cell->pos.x += 350.0f;
        cell->pos.z -= 50.0f;
        cell->rot = lbl_1_data_B90[i];
        motTbl[0] = 0xF40042;
        motTbl[1] = 0xF40044;
        motTbl[2] = -1;
        cell->modelId = MBModelDvdFileCreate(0xF40041, motTbl, FALSE);
        MBModelPosSetV(cell->modelId, &cell->pos);
        MBModelRotSetV(cell->modelId, &cell->rot);
        MBMotionSet(cell->modelId, 1, 0x40000001);
        MBMotionTimeSet(cell->modelId, MBMotionMaxTimeGet(cell->modelId) * (3.7252903e-9f * MBRandMod(0x10000000)));
        cell->timer = 0;
        cell->unk08 = 0;
        cell->unk0C = 0;
        cell->state = 0;
    }
}

#pragma dont_inline on
void fn_1_160E8(HuVecF *pos)
{
    W04WORK *work = &lbl_1_bss_A0;
    HuVecF effPos;
    HuVecF vel;
    GXColor color;
    float ang1;
    float ang2;
    float speed;
    int i;

    for (i = 0; i < 0x7F; i++) {
        effPos.x = pos->x + 50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        effPos.y = pos->y + 50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        effPos.z = pos->z + 50.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        ang1 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        ang2 = 180.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        speed = 5.0f * (0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        vel.x = speed * (MBSinDeg(ang2) * MBSinDeg(ang1));
        vel.y = speed * MBCosDeg(ang1);
        vel.z = speed * (MBCosDeg(ang2) * MBSinDeg(ang1));
        MBCapsuleEffColorSet(&color, MBRandMod(0x8000));
        MBCapsuleGlowEffAdd(work->obj330, effPos, vel,
            (u32)(60.0f * (0.5f + 0.2f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f)))),
            100.0f * (0.2f + 0.05f * (MBRandMod(0x10000000) * (1.0f / 268435456.0f))),
            5.0f * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f)), 0.0f, color);
    }
}
#pragma dont_inline reset

extern char lbl_1_data_B22[];
extern OMOBJ *MBCapsuleGlowEffCreate(void);
extern OMOBJ *MBCapsuleRingHitEffCreate(void);
extern void MBMasuPosGet(s16 masuId, HuVecF *pos);

typedef struct W04GlowFx_s {
    /* 0x00 */ s32 activeF;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 modelId;
    /* 0x10 */ s32 modelId2;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 time;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ HuVecF pos;
    /* 0x38 */ HuVecF posStart;
    /* 0x44 */ HuVecF vel;
    /* 0x50 */ HuVecF rot;
    /* 0x5C */ HuVecF posCopy;
    /* 0x68 */ Mtx mtx;
} W04GLOWFX; /* sizeof == 0x98 */

/* Engine functions not declared by main.c or its headers (signatures from src/board). */
void MBBonusBlockDispSet(BOOL disp);
void MBPlayerMotionTimeSet(int playerNo, float time);
float MBPlayerMotionTimeGet(int playerNo);
float MBPlayerMotionMaxTimeGet(int playerNo);

/* Gun step table entry (.data 0x95C, 5 rows of 11 entries, 0x58 bytes per row): frames to wait, then target speed. */
typedef struct W04GunStep_s {
    /* 0x0 */ s32 frames; /* < 0 ends the row */
    /* 0x4 */ float speed; /* <= 0: random 1.0 .. 2.5 */
} W04GUNSTEP;

static W04GUNSTEP w04_gunStepTbl[5][11] = {
    { { 90, 1.0f }, { 90, 1.3f }, { 90, 1.6f }, { 90, 1.9f }, { 90, 2.2f }, { -1, 0.0f } },
    { { 90, 1.0f }, { 90, 1.3f }, { 90, 2.5f }, { 90, 1.0f }, { 90, 2.5f }, { -1, 0.0f } },
    { { 90, 1.0f }, { 90, 1.6f }, { 90, 0.0f }, { 90, 2.5f }, { 90, 0.0f }, { -1, 0.0f } },
    { { 90, 1.0f }, { 90, 1.5f }, { 90, 2.0f }, { 90, 2.5f }, { 90, 2.5f }, { -1, 0.0f } },
    { { 90, 1.0f }, { 90, 1.5f }, { 90, 0.0f }, { 90, 1.0f }, { 90, 2.5f }, { -1, 0.0f } },
};
/* .data 0xB14: heading offset per player index */
static float w04_standAngle[2] = { -90.0f, 90.0f };
static char w04_batHook[6] = "bat_h";

#pragma inline_max_size(40)
void fn_1_12FF8(int playerNo, int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    extern char lbl_1_data_B1C[];
    extern char lbl_1_data_95C[];
    extern float lbl_1_data_B14[];
    struct {
        s32 frames;
        float speed;
    } *step[2];
    int player[2];
    s32 hookModel[2];
    int shotState[2];
    int aimState[2];
    int waitCnt[2];
    int pick[2];
    float speed[2];
    HuVecF playerPos;
    HuVecF masuPos;
    HuVecF camRot;
    HuVecF cam;
    HuVecF vecC;
    HuVecF hookOfs;
    HuVecF vecD;
    HuVecF vecB;
    HuVecF vecA;
    Mtx mtx;
    HuVecF standPos[2];
    HuVecF savedPos[2];
    HuVecF hookPos[2];
    int mot[2][3];
    int coinAdd[8];
    int pressed;
    s32 gmes;
    int num;
    int choice;
    int i;
    int avg;
    int timer;
    s32 winHelp;
    int skipF;
    int host;
    float a;
    float t;
    float half;

    skipF = FALSE;
    player[0] = playerNo;
    if ((player[1] = MBPlayerOtherGet(player[0])) >= 0) {
        num = 2;
        MBPlayerStopWait(playerNo);
    } else {
        num = 1;
    }
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(player[i], &savedPos[i]);
        mot[i][0] = -1;
        mot[i][1] = -1;
        mot[i][2] = -1;
        hookModel[i] = -1;
    }
    MBPlayerPosGet(playerNo, &playerPos);
    MBMasuPosGet(masuId, &masuPos);
    MBWalkNumDispSet(playerNo, FALSE);
    MBPlayerRotateStart(playerNo, 90, 15);
    if (num > 1) {
        MBPlayerRotateStart(player[1], 90, 15);
    }
    MBCameraViewSet(playerNo, 1);
    host = fn_1_23038(1, 1);
    MBMotionSet(host, 2, 0x40000001);
    MBMotionSpeedSet(host, 3.0f);
    vecB.x = 200.0f + playerPos.x;
    vecB.y = playerPos.y;
    vecB.z = playerPos.z;
    vecA.x = 1000.0f + playerPos.x;
    vecA.y = playerPos.y;
    vecA.z = playerPos.z;
    MBModelRotSet(host, 0.0f, -90.0f, 0.0f);
    for (i = 1; (u32)i < 60; i++) {
        t = i / 60.0f;
        MBCapsuleVecChase(t, &vecA, &vecB, &vecC);
        MBModelPosSetV(host, &vecC);
        if ((s32)(i % 10) == 0) {
            MBShopVoicePlayPos(-1, 4, &vecC);
        }
        HuPrcVSleep();
    }
    do {
        MBShopVoicePlay(-1, 1);
        MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
        MBWinCreateChoice(2, 0x160059, 0xB, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceLeftSet();
        }
        MBTopWinWait();
        MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
        choice = MBTopWinChoiceGet();
        if (choice == 2) {
            MBScrollExec(playerNo, FALSE);
        }
    } while (choice == 2);
    if (choice != 0 || choice == -1) {
        MBShopVoicePlay(-1, 2);
        MBWinCreate(1, 0x160061, 0xB);
        MBTopWinWait();
    } else {
        MBWipeDissolveFadeOut();
        if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
            skipF = TRUE;
            if (!GWTeamFGet()) {
                work->unk348[0] = (s16)(GwPlayer[player[0]].comDif * 2 + MBRandMod(4));
                work->unk348[1] = 0;
                if (work->unk348[0] & 1) {
                    work->unk348[0]++;
                }
            } else {
                work->unk348[0] = (s16)(GwPlayer[player[0]].comDif * 2 + MBRandMod(4));
                work->unk348[1] = (s16)(GwPlayer[player[0]].comDif * 2 + MBRandMod(4));
                if (work->unk348[0] & 1) {
                    work->unk348[0]++;
                }
                if (work->unk348[1] & 1) {
                    work->unk348[1]++;
                }
            }
            if (work->unk348[0] > 10) {
                work->unk348[0] = 10;
            }
            if (work->unk348[1] > 10) {
                work->unk348[1] = 10;
            }
        }
        if (GWPartyGet() == FALSE) {
            MBBonusBlockDispSet(FALSE);
        }
        for (i = 1; i < MBMasuNumGet(); i++) {
            MBMasuFlowerSkipSet((s16)i, FALSE);
        }
        MBModelDispSet(work->modelId[1], FALSE);
        MBStatusDispSetAll(FALSE);
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != player[0] && i != player[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        camRot.x = -30.0f;
        camRot.y = work->pathRot.y;
        camRot.z = 0.0f;
        cam.x = cam.z = 0.0f;
        cam.y = 300.0f;
        MBCameraMasuViewSet(masuId, &camRot, &cam, 1800.0f, -1.0f, -1);
        MBCameraMotionWait();
        for (i = 0; i < num; i++) {
            if (i == 0) {
                a = work->pathRot.y - 90.0f;
            } else {
                a = 90.0f + work->pathRot.y;
            }
            standPos[i].x = (float)((&work->pathPosA)[i].x + 1.25 * (100.0 * sin(3.141592653589793 * a / 180.0)));
            standPos[i].y = (&work->pathPosA)[i].y;
            standPos[i].z = (float)((&work->pathPosA)[i].z + 1.25 * (100.0 * cos(3.141592653589793 * a / 180.0)));
            MBPlayerPosFixSnapSet(player[i], FALSE);
            MBPlayerPosSetV(player[i], &standPos[i]);
            MBPlayerRotSet(player[i], 0.0f, 180.0f + work->pathRot.y, 0.0f);
            HuPrcVSleep();
            if (i == 0) {
                mot[i][0] = MBPlayerMotionCreate(player[i], 0xAA0051);
                mot[i][1] = MBPlayerMotionCreate(player[i], 0xAA0052);
            } else {
                mot[i][0] = MBPlayerMotionCreate(player[i], 0xAA00C5);
                mot[i][1] = MBPlayerMotionCreate(player[i], 0xAA00B6);
            }
            hookModel[i] = MBModelDvdFileCreate(0xF4002A, 0, 0);
            Hu3DMotionCalc(MBModelIDGet(hookModel[i]));
            Hu3DModelObjMtxGet(MBModelIDGet((s16)hookModel[i]), lbl_1_data_B1C, mtx);
            hookOfs.x = mtx[0][3];
            hookOfs.y = mtx[1][3];
            hookOfs.z = mtx[2][3];
            if (i == 0) {
                MBPlayerMotionSet(player[i], mot[i][1], 0);
                MBPlayerMotionTimeSet(player[i], 10.0f);
                Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(player[i])));
                Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(player[i])), CharModelItemHookGet(GwPlayer[player[i]].charNo, 0x10, 1), mtx);
                PSMTXMultVec(mtx, (Vec *)&hookOfs, (Vec *)&hookPos[i]);
                MBModelHookSet(MBPlayerModelGet(player[i]), CharModelItemHookGet(GwPlayer[player[i]].charNo, 0x10, 1), (s16)hookModel[i]);
            } else {
                MBPlayerMotionSet(player[i], mot[i][1], 0);
                MBPlayerMotionTimeSet(player[i], 10.0f);
                Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(player[i])));
                Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(player[i])), CharModelItemHookGet(GwPlayer[player[i]].charNo, 0x10, 0), mtx);
                PSMTXMultVec(mtx, (Vec *)&hookOfs, (Vec *)&hookPos[i]);
                MBModelHookSet(MBPlayerModelGet(player[i]), CharModelItemHookGet(GwPlayer[player[i]].charNo, 0x10, 0), (s16)hookModel[i]);
            }
            MBPlayerMotionSet(player[i], mot[i][0], 0x40000001);
            fn_1_17284(i, player[i]);
        }
        a = 180.0f + work->pathRot.y;
        vecB.x = (float)(masuPos.x + 2.0 * (100.0 * sin(3.141592653589793 * a / 180.0)));
        vecB.y = masuPos.y;
        vecB.z = (float)(masuPos.z + 2.0 * (100.0 * cos(3.141592653589793 * a / 180.0)));
        a = 120.0f + work->pathRot.y;
        vecA.x = (float)(masuPos.x + 10.0 * (100.0 * sin(3.141592653589793 * a / 180.0)));
        vecA.y = masuPos.y;
        vecA.z = (float)(masuPos.z + 10.0 * (100.0 * cos(3.141592653589793 * a / 180.0)));
        MBModelPosSetV(host, &vecB);
        MBModelRotSet(host, 0.0f, work->pathRot.y, 0.0f);
        fn_1_16C48();
        fn_1_14CCC();
        if (!skipF) {
            MBWipeDissolveFadeIn();
            MBShopVoicePlay(-1, 1);
            MBWinCreate(1, 0x16005A, 0xB);
            MBTopWinWait();
            PSVECSubtract((Vec *)&vecA, (Vec *)&vecB, (Vec *)&cam);
            MBModelRotSet(host, 0.0f, 180.0 * (atan2(cam.x, cam.z) / 3.141592653589793), 0.0f);
            MBMotionShiftSet(host, 2, 0.0f, 8.0f, 0x40000001);
            MBMotionSpeedSet(host, 3.0f);
            for (i = 1; (u32)i < 60; i++) {
                t = i / 60.0f;
                MBCapsuleVecChase(t, &vecB, &vecA, &vecC);
                MBModelPosSetV(host, &vecC);
                if ((s32)(i % 10) == 0) {
                    MBShopVoicePlayPos(-1, 4, &vecC);
                }
                HuPrcVSleep();
            }
            MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
            MBShopVoicePlay(-1, 1);
            MBWinCreate(1, 0x16005B, 0xB);
            MBTopWinWait();
            work->unk348[0] = work->unk348[1] = 0;
            work->unk348[2] = 0;
            timer = 600;
            for (i = 0; i < num; i++) {
                shotState[i] = 0;
                aimState[i] = 0;
                waitCnt[i] = 0;
                speed[i] = 0.0f;
                pick[i] = MBRandMod(5);
                step[i] = (void *)(lbl_1_data_95C + pick[i] * 0x58);
            }
            winHelp = MBWinCreateHelp(0x160063);
            MBWinPadStkInsertMesSet(winHelp, 3, 0);
            gmes = GMesCreate(1, timer / 60, -1, -1);
            HuSprGrpDrawNoSet(GMesGet(gmes)->grpId[0], 0x20);
            do {
                for (i = 0; i < num; i++) {
                    work->unk338[i] = 0;
                    work->unk340[i] = 10.0f;
                    switch (aimState[i]) {
                    case 0:
                        if (++waitCnt[i] > step[i]->frames) {
                            speed[i] = step[i]->speed;
                            if (speed[i] <= 0.0f) {
                                speed[i] = 1.0f + 1.5f * (3.7252903e-9f * (float)MBRandMod(0x10000000));
                            }
                            MBMotionSpeedSet(work->pathModel[i], speed[i]);
                            MBMotionTimeSet(work->pathModel[i], 0.0f);
                            fn_1_174B0(i, speed[i]);
                            aimState[i]++;
                            waitCnt[i] = 0;
                        }
                        break;
                    case 1:
                        if (MBMotionEndCheck(work->pathModel[i])) {
                            MBAudFXPlay(0x4B0);
                            MBPlayerPosGet(player[i], &cam);
                            vecD = (&work->pathPosA)[i];
                            vecD.y = hookPos[i].y;
                            fn_1_15DB4(i, player[i], speed[i], &vecD, 30.000002f + cam.y);
                            aimState[i] = 0;
                            waitCnt[i] = 0;
                            step[i]++;
                            if (step[i]->frames < 0) {
                                aimState[i] = 99;
                            }
                        }
                        break;
                    }
                }
                for (i = 0; i < num; i++) {
                    switch (shotState[i]) {
                    case 0:
                        if (!GwPlayer[player[i]].comF) {
                            pressed = MBPadBtnADownOther(player[i]);
                        } else {
                            pressed = 0;
                            fn_1_17348(i, &pressed);
                        }
                        if (pressed) {
                            MBPlayerMotionSet(player[i], mot[i][1], 0);
                            MBPlayerMotionSpeedSet(player[i], 1.25f);
                            shotState[i]++;
                        }
                        break;
                    case 1:
                        work->unk338[i] = 1;
                        if (MBPlayerMotionEndCheck(player[i])) {
                            MBPlayerMotionSpeedSet(player[i], -1.0f);
                            shotState[i]++;
                        }
                        break;
                    case 2:
                        half = 0.5f * MBPlayerMotionMaxTimeGet(player[i]);
                        if (MBPlayerMotionTimeGet(player[i]) < half) {
                            MBPlayerMotionShiftSet(player[i], mot[i][0], 0.0f, 8.0f, 0x40000001);
                            shotState[i]++;
                        }
                        break;
                    case 3:
                        if (MBMotionShiftIDGet(MBPlayerModelGet(player[i])) == -1) {
                            shotState[i] = 0;
                        }
                        break;
                    }
                }
                GMesDispSet(gmes, 1, (s16)((--timer + 59) / 60));
                HuPrcVSleep();
            } while (timer >= 0);
            MBWinKill(winHelp);
            GMesDispSet(gmes, 2, -1);
            MBShopVoicePlay(-1, 1);
            MBWinCreate(1, 0x160062, 0xB);
            MBTopWinWait();
            while (fn_1_15FF0() != 0) {
                HuPrcVSleep();
            }
            MBWipeDissolveFadeOut();
        }
        MBStatusDispSetAll(TRUE);
        camRot.x = -30.0f;
        camRot.y = work->pathRot.y;
        camRot.z = 0.0f;
        cam.x = cam.z = 0.0f;
        cam.y = 100.0f;
        MBCameraMasuViewSet(masuId, &camRot, &cam, 1500.0f, -1.0f, -1);
        MBCameraMotionWait();
        for (i = 0; i < num; i++) {
            MBPlayerMotionSet(player[i], 1, 0x40000001);
            MBPlayerRotSet(player[i], 0.0f, work->pathRot.y, 0.0f);
            a = work->pathRot.y + lbl_1_data_B14[i];
            standPos[i].x = (float)(masuPos.x + 1.5 * (100.0 * sin(3.141592653589793 * a / 180.0)));
            standPos[i].y = masuPos.y;
            standPos[i].z = (float)(masuPos.z + 1.5 * (100.0 * cos(3.141592653589793 * a / 180.0)));
            MBPlayerPosSetV(player[i], &standPos[i]);
            if (hookModel[i] >= 0) {
                MBModelHookReset(MBPlayerModelGet(player[i]));
                MBModelKill((s16)hookModel[i]);
            }
            fn_1_17418(i);
        }
        MBModelPosSetV(host, &vecB);
        MBModelRotSet(host, 0.0f, work->pathRot.y, 0.0f);
        MBMotionSet(host, 1, 0x40000001);
        fn_1_170E4(masuId);
        MBWipeDissolveFadeIn();
        avg = (work->unk348[0] + work->unk348[1]) / num;
        if (avg > 0) {
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            if (avg >= 10) {
                MBShopVoicePlay(-1, 0);
                MBWinCreate(1, 0x16005C, 0xB);
            } else if (avg >= 7) {
                MBShopVoicePlay(-1, 1);
                MBWinCreate(1, 0x16005D, 0xB);
            } else if (avg >= 4) {
                MBShopVoicePlay(-1, 1);
                MBWinCreate(1, 0x16005E, 0xB);
            } else {
                MBShopVoicePlay(-1, 2);
                MBWinCreate(1, 0x16005F, 0xB);
            }
            MBTopWinWait();
            MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
            for (i = 0; i < MBPlayerNum; i++) {
                coinAdd[i] = 0;
            }
            for (i = 0; i < num; i++) {
                coinAdd[player[i]] = work->unk348[i];
            }
            MBCoinAddAllProcExec(0, coinAdd, coinAdd, TRUE, FALSE, TRUE, TRUE);
            MBCapsulePlayerWinPlay(player[0], TRUE, FALSE);
        } else {
            MBShopVoicePlay(-1, 2);
            MBMotionShiftSet(host, 3, 0.0f, 8.0f, 0x40000001);
            MBWinCreate(1, 0x160060, 0xB);
            MBTopWinWait();
            MBMotionShiftSet(host, 1, 0.0f, 8.0f, 0x40000001);
            MBCapsulePlayerLosePlay(player[0], TRUE, FALSE);
        }
    }
    MBWipeDissolveFadeOut();
    MBStatusDispSetAll(TRUE);
    fn_1_23180();
    fn_1_17018();
    fn_1_15D90();
    MBWalkNumDispSet(playerNo, TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
    for (i = 1; i < MBMasuNumGet(); i++) {
        MBMasuFlowerSkipSet((s16)i, TRUE);
    }
    MBModelDispSet(work->modelId[1], TRUE);
    if (GWPartyGet() == FALSE) {
        MBBonusBlockDispSet(TRUE);
    }
    for (i = 0; i < num; i++) {
        MBPlayerPosSetV(player[i], &savedPos[i]);
        MBPlayerRotSet(player[i], 0.0f, 0.0f, 0.0f);
        MBPlayerPosFixSnapSet(player[i], TRUE);
        MBPlayerMotionSet(player[i], 1, 0x40000001);
        if (mot[i][0] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][0]);
        }
        if (mot[i][1] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][1]);
        }
        if (mot[i][2] >= 0) {
            MBPlayerMotionKill(player[i], mot[i][2]);
        }
    }
    MBCameraViewSet(playerNo, 2);
    MBCameraMotionWait();
    MBWipeDissolveFadeIn();
}
#pragma inline_max_size(512)

void fn_1_14CCC(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    s32 i;
    OMOBJ *obj;
    W04GLOWFX *mem;
    W04GLOWFX *fx;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_14E5C);
    work->obj32C = obj;
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04GLOWFX) * 16, 0x10000000);
    obj->data = mem;
    fx = mem;
    memset(fx, 0, sizeof(W04GLOWFX));
    for (i = 0; i < 16; i++, fx++) {
        fx->activeF = 0;
        fx->unk04 = -1;
        fx->unk08 = -1;
        fx->modelId = MBModelDvdFileCreate(0xF40029, NULL, TRUE);
        MBModelLayerSet(fx->modelId, 3);
        MBModelDispSet(fx->modelId, FALSE);
        fx->modelId2 = MBModelDvdFileCreate(0xF4002C, NULL, TRUE);
        MBModelLayerSet(fx->modelId2, 5);
        MBModelDispSet(fx->modelId2, FALSE);
        fx->unk14 = 0;
        fx->time = 0;
        fx->unk1C = 0;
        fx->unk20 = 0.0f;
        fx->unk24 = 0.0f;
        fx->unk28 = 0.0f;
    }
    work->obj330 = MBCapsuleGlowEffCreate();
    work->obj334 = MBCapsuleRingHitEffCreate();
}

void fn_1_15DB4(int a, int b, float c, HuVecF *vel, float e)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj = work->obj32C;
    W04GLOWFX *fx;
    Mtx mtx;
    s32 i;

    if (obj != NULL) {
        fx = obj->data;
        for (i = 0; i < 16; i++, fx++) {
            if (fx->activeF == 0) {
                break;
            }
        }
        if (i < 16) {
            fx->activeF = 1;
            fx->unk04 = a;
            fx->unk08 = b;
            fx->unk14 = 0;
            fx->time = (s32)(120.0f * (1.0f / c));
            fx->unk1C = 0;
            fx->unk20 = 125.0f * (1.0f / c);
            fx->unk24 = 0.0f;
            fx->unk28 = e;
            Hu3DMotionCalc(MBModelIDGet(work->pathModel[a]));
            Hu3DModelObjMtxGet(MBModelIDGet(work->pathModel[a]), lbl_1_data_B22, mtx);
            fx->posStart.x = mtx[0][3];
            fx->posStart.y = mtx[1][3];
            fx->posStart.z = mtx[2][3];
            fx->vel = *vel;
            fx->posCopy = fx->posStart;
            fx->pos = fx->posCopy;
            fx->rot = work->pathRot;
            PSMTXIdentity(fx->mtx);
            MBModelDispSet(fx->modelId, TRUE);
            MBModelPosSetV(fx->modelId, &fx->pos);
            MBModelRotSet(fx->modelId, 0.0f, 0.0f, 0.0f);
            MBModelMtxSet(fx->modelId, fx->mtx);
        }
    }
}

s32 fn_1_15FF0(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj = work->obj32C;
    W04GLOWFX *fx;
    s32 i;
    s32 count = 0;

    if (obj == NULL) {
        return 0;
    }
    fx = obj->data;
    for (i = 0; i < 16; i++, fx++) {
        if (fx->activeF != 0) {
            count++;
        }
    }
    return count;
}

extern void MBCapsuleRingEffKill(OMOBJ *obj);

void fn_1_14E5C(OMOBJ *obj)
{
    typedef struct W04FxItem_s {
        s32 active;
        s32 index;
        s32 playerNo;
        s32 modelId;
        s32 model10;
        s32 counter;
        s32 duration;
        s32 phase;
        f32 scale;
        f32 prevT;
        f32 minY;
        HuVecF pos;
        HuVecF start;
        HuVecF target;
        f32 unk50;
        u8 unk54[8];
        HuVecF last;
        Mtx mtx;
    } W04FXITEM;
    W04WORK *work = &lbl_1_bss_A0;
    W04FXITEM *fx = obj->data;
    s32 i;
    f32 t;
    f32 ease;
    f32 d;
    f32 angle;
    HuVecF diff;
    HuVecF axis;
    Mtx rot;

    if (MBKillCheck() || work->obj32C == NULL) {
        if (!MBKillCheck()) {
            for (i = 0; i < 16; i++, fx++) {
                if (fx->modelId != -1) {
                    MBModelKill(fx->modelId);
                }
                if (fx->model10 != -1) {
                    MBModelKill(fx->model10);
                }
            }
        }
        MBCapsuleGlowEffKill(work->obj330);
        work->obj330 = NULL;
        MBCapsuleRingEffKill(work->obj334);
        work->obj334 = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }

    for (i = 0; i < 16; i++, fx++) {
        if (fx->active == 0) {
            continue;
        }
        switch (fx->phase) {
            case 0:
                t = (f32)++fx->counter / (f32)fx->duration;
                ease = 2.0 * sin(M_PI * (90.0f * t) / 180.0);
                MBCapsuleVecChase(ease, &fx->start, &fx->target, &fx->pos);
                fx->pos.y += fx->scale * sin(M_PI * (180.0f * ease) / 180.0);
                if (fx->pos.y < fx->minY) {
                    fx->pos.y = fx->minY;
                }
                MBModelPosSetV(fx->modelId, &fx->pos);
                if (fx->prevT < 1.0f && ease >= 1.0f && work->unk338[fx->index] != 0) {
                    d = MBPlayerMotionTimeGet(fx->playerNo) - work->unk340[fx->index];
                    if (fabs(d) < 3.0) {
                        MBAudFXPlay(0x4B1);
                        omVibrate(fx->playerNo, 0x14, 4, 4);
                        fn_1_160E8(&fx->pos);
                        fn_1_16070((W04FX16070 *)fx);
                        fn_1_1703C(0xB4);
                        work->unk348[fx->index] += 2;
                        fx->start = fx->pos;
                                                fx->target.x = fx->start.x + 15.0 * (100.0 * sin(M_PI * (180.0f + work->pathRot.y) / 180.0)) + 5.0f * (100.0f * (-0.5f + 3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                                                fx->target.z = fx->start.z + 15.0 * (100.0 * cos(M_PI * (180.0f + work->pathRot.y) / 180.0)) + 5.0f * (100.0f * (-0.5f + 3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                        fx->target.y = fx->start.y + 500.0f * (1.0f + 0.3f * (3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                        fx->duration *= 0.75f;
                        fx->scale *= 2.0f;
                        fx->phase = 1;
                        fx->counter = 0;
                    } else if (fabs(d) < 7.0) {
                        MBAudFXPlay(0x4B1);
                        omVibrate(fx->playerNo, 0x14, 7, 3);
                        fn_1_165D4(&fx->pos);
                        fn_1_16070((W04FX16070 *)fx);
                        fn_1_1703C(0x78);
                        work->unk348[fx->index] += 2;
                        fx->start = fx->pos;
                                                fx->target.x = fx->start.x + 10.0 * (100.0 * sin(M_PI * (180.0f + work->pathRot.y) / 180.0)) + 10.0f * (100.0f * (-0.5f + 3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                                                fx->target.z = fx->start.z + 10.0 * (100.0 * cos(M_PI * (180.0f + work->pathRot.y) / 180.0)) + 10.0f * (100.0f * (-0.5f + 3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                        fx->target.y = fx->start.y + 500.0f * (1.0f + 0.3f * (3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                        fx->duration *= 0.75f;
                        fx->scale *= 2.0f;
                        fx->phase = 1;
                        fx->counter = 0;
                    } else if (fabs(d) < 13.0) {
                        MBAudFXPlay(0x4B2);
                        omVibrate(fx->playerNo, 0x14, 0x14, 0);
                        fn_1_16070((W04FX16070 *)fx);
                        fx->start = fx->pos;
                                                fx->target.x = fx->start.x + 10.0 * (100.0 * sin(M_PI * work->pathRot.y / 180.0)) + 9.0f * (100.0f * (-0.5f + 3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                                                fx->target.z = fx->start.z + 10.0 * (100.0 * cos(M_PI * work->pathRot.y / 180.0)) + 9.0f * (100.0f * (-0.5f + 3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                        fx->target.y = fx->start.y + 700.0f * (1.0f + 0.5f * (3.7252903e-9f * (f32)(u32)MBRandMod(0x10000000)));
                        fx->duration *= 0.75f;
                        fx->scale *= 2.0f;
                        fx->phase = 4;
                        fx->counter = 0;
                    }
                }
                fx->prevT = ease;
                if (ease > 1.2f) {
                    work->unk348[2] = 1;
                }
                if (t >= 1.0f) {
                    fx->phase = 5;
                    fx->counter = 0;
                }
                break;
            case 1:
            case 2:
                t = (f32)++fx->counter / (f32)fx->duration;
                ease = t;
                MBCapsuleVecChase(ease, &fx->start, &fx->target, &fx->pos);
                fx->pos.y += fx->scale * sin(M_PI * (180.0f * ease) / 180.0);
                MBModelPosSetV(fx->modelId, &fx->pos);
                if (t >= 1.0f) {
                    fx->phase = 5;
                    fx->counter = 0;
                }
                break;
            case 3:
                break;
            case 4:
                t = (f32)++fx->counter / (f32)fx->duration;
                ease = t;
                MBCapsuleVecChase(ease, &fx->start, &fx->target, &fx->pos);
                fx->pos.y += fx->scale * sin(M_PI * (180.0f * ease) / 180.0);
                MBModelPosSetV(fx->modelId, &fx->pos);
                if (t >= 1.0f) {
                    fx->phase = 5;
                    fx->counter = 0;
                }
                break;
            case 5:
                MBModelDispSet(fx->modelId, FALSE);
                fx->active = 0;
                break;
        }

        PSVECSubtract(&fx->pos, &fx->last, &diff);
        axis.x = diff.z;
        axis.y = 0.0f;
        axis.z = -diff.x;
        angle = 0.01f * PSVECMag(&axis);
        fx->last = fx->pos;
        PSMTXRotAxisRad(rot, &axis, angle);
        PSMTXConcat(rot, fx->mtx, fx->mtx);
        MBModelMtxSet(fx->modelId, fx->mtx);
    }
}

void fn_1_1703C(int a)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj = work->obj350;
    W04EVENTCELL *cell;
    s32 i;

    if (obj != NULL) {
        cell = obj->data;
        MBAudFXPlay(0x4B3);
        for (i = 0; i < 8; i++, cell++) {
            cell->timer = 0;
            cell->state = 1;
            cell->unk0C = MBRandMod(20);
            if (cell->state != 2) {
                cell->unk08 = a;
            } else {
                cell->unk08 += a;
            }
        }
    }
}

void fn_1_170E4(int masuId)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj = work->obj350;
    W04EVENTCELL *cell;
    HuVecF pos2;
    HuVecF pos;
    HuVecF diff;
    s32 i;

    if (obj != NULL) {
        cell = obj->data;
        MBMasuPosGet(masuId, &pos);
        MBAudFXPlay(0x4B3);
        for (i = 0; i < 8; i++, cell++) {
            cell->timer = 0;
            cell->state = 0x63;
            cell->unk0C = -1;
            cell->unk08 = -1;
            MBMotionSet(cell->modelId, 2, 0x40000001);
            MBMotionTimeSet(cell->modelId, (3.7252903e-9f * MBRandMod(0x10000000)) * MBMotionMaxTimeGet(cell->modelId));
            MBModelPosGet(cell->modelId, &pos2);
            PSVECSubtract(&pos, &pos2, &diff);
            MBModelRotSet(cell->modelId, 0.0f, 180.0 * (atan2(diff.x, diff.z) / M_PI), 0.0f);
        }
    }
}

void fn_1_17348(int a, int *out)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04EVENTBUF *buf = work->buf354[a];

    if (buf != NULL) {
        switch (buf->unk08) {
            case 0:
                break;
            case 1:
                if (++buf->unk0C >= buf->unk10) {
                    buf->unk08++;
                    buf->unk0C = 0;
                    buf->unk10 = 0;
                }
                break;
            case 2:
                *out = 0x100;
                if (++buf->unk0C >= buf->unk10) {
                    buf->unk08 = 0;
                    buf->unk0C = 0;
                    buf->unk10 = 0;
                }
                break;
        }
    }
}

void fn_1_17418(int a)
{
    W04WORK *work = &lbl_1_bss_A0;
    void *buf = work->buf354[a];

    if (buf != NULL) {
        if (work->buf354[a]) {
            void *p = work->buf354[a];

            HuMemDirectFree(p);
        }
        work->buf354[a] = NULL;
    }
}

void fn_1_174B0(int a, float b)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04EVENTBUF *buf = work->buf354[a];
    s32 n;
    s32 wobble = 0;
    s32 i;

    if (buf != NULL) {
        buf->unk08 = 1;
        buf->unk0C = 0;
        buf->unk10 = MBMotionMaxTimeGet(work->pathModel[a]) / b;
        n = 120.0f * (1.0f / b);
        for (i = 1; i < n; i++) {
            if (2.0 * sin(M_PI * (90.0f * ((float)i / (float)n)) / 180.0) >= 1.0) {
                break;
            }
        }
        buf->unk10 += i;
        buf->unk10 = buf->unk10 - work->unk340[a];
        if (MBRandMod(5 - buf->unk04) != 0) {
            wobble = (5 - buf->unk04) * 8 * (-0.5f + MBRandMod(0x10000000) * (1.0f / 268435456.0f));
        }
        buf->unk10 += wobble;
    }
}

extern u32 lbl_1_data_810[4];

typedef struct W04ChaseFx_s {
    /* 0x00 */ s32 activeF;
    /* 0x04 */ s32 rotF;
    /* 0x08 */ s32 modelId;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 timer;
    /* 0x14 */ s32 time;
    /* 0x18 */ HuVecF pos;
    /* 0x24 */ HuVecF rot;
    /* 0x30 */ HuVecF src;
    /* 0x3C */ HuVecF dst;
} W04CHASEFX; /* sizeof == 0x48 */

void fn_1_F9B4(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj;
    W04CHASEFX *mem;
    W04CHASEFX *fx;
    s32 i;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_FB0C);
    work->obj290 = obj;
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04CHASEFX) * 32, 0x10000000);
    obj->data = mem;
    fx = mem;
    memset(fx, 0, sizeof(W04CHASEFX) * 32);
    for (i = 0; i < 4; i++) {
        work->tbl2D4[i] = MBModelDvdFileCreate((lbl_1_data_810[i] & 0xFFFF) | 0xF40000, NULL, TRUE);
        MBModelDispSet(work->tbl2D4[i], FALSE);
    }
    for (i = 0; i < 32; i++, fx++) {
        fx->activeF = 0;
        fx->rotF = 0;
        fx->modelId = -1;
        fx->unk0C = 0;
        fx->timer = 0;
        fx->time = 0;
    }
    for (i = 0; i < 32; i++) {
        work->tbl294[i] = -1;
    }
}

void fn_1_FB0C(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04CHASEFX *fx = obj->data;
    s32 i;
    s32 j;
    s32 count;
    float t;

    if (MBKillCheck() || work->obj290 == NULL) {
        if (!MBKillCheck()) {
            for (i = 0; i < 32; i++, fx++) {
                if (fx->modelId >= 0) {
                    MBModelKill(fx->modelId);
                }
            }
            for (i = 0; i < 4; i++) {
                if (work->tbl2D4[i] >= 0) {
                    MBModelKill(work->tbl2D4[i]);
                }
                work->tbl2D4[i] = -1;
            }
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 32; i++, fx++) {
        if (fx->activeF != 0) {
            t = (float)++fx->timer / (float)fx->time;
            if (fx->rotF != 0 && fx->rot.x > -90.0f) {
                fx->rot.x -= 5.0f;
                if (fx->rot.x < -90.0f) {
                    fx->rot.x = -90.0f;
                }
            }
            MBCapsuleVecChase(t, &fx->src, &fx->dst, &fx->pos);
            MBModelPosSetV(fx->modelId, &fx->pos);
            MBModelRotSetV(fx->modelId, &fx->rot);
            if (t >= 1.0f) {
                fx->activeF = 0;
                if (fx->modelId >= 0) {
                    MBModelKill(fx->modelId);
                }
                fx->modelId = -1;
            }
        }
    }
    fx = obj->data;
    for (i = 0, count = 0; i < 32; i++, fx++) {
        if (fx->activeF != 0) {
            work->tbl294[count] = i;
            count++;
        }
    }
    for (i = count; i < 32; i++) {
        work->tbl294[i] = -1;
    }
    fx = obj->data;
    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            W04CHASEFX *a = &fx[work->tbl294[i]];
            W04CHASEFX *b = &fx[work->tbl294[j]];

            if (a->pos.z < b->pos.z) {
                s32 tmp = work->tbl294[i];

                work->tbl294[i] = work->tbl294[j];
                work->tbl294[j] = tmp;
            }
        }
    }
}

typedef struct W04CoinFx_s {
    /* 0x00 */ s32 activeF;
    /* 0x04 */ s32 coinId[4];
    /* 0x14 */ s32 coinNum;
    /* 0x18 */ s32 value; /* coin amount shown, sign selects the first model */
    /* 0x1C */ s32 timer;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ HuVecF basePos;
    /* 0x30 */ HuVecF vel;
    /* 0x3C */ HuVecF offset[4]; /* digit model offsets (lbl_1_data_88C) */
} W04COINFX; /* sizeof == 0x6C */

void fn_1_FE8C(int a, int b, int c, int d)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04CHASEFX *fx;
    s32 i;
    s32 j;
    s32 k;
    s32 t;

    if (work->obj290 == NULL) {
        return;
    }
    fx = ((OMOBJ *)work->obj290)->data;
    for (i = 0; i < 32; i++, fx++) {
        if (fx->activeF == 0) {
            break;
        }
    }
    if (i >= 32) {
        return;
    }
    if (b == 1) {
        j = 1;
        k = 0;
    } else {
        j = 0;
        k = 1;
    }
    if (d != 0) {
        t = j;
        j = k;
        k = t;
    }
    fx->activeF = 1;
    fx->rotF = 0;
    fx->unk0C = a;
    fx->timer = 0;
    fx->time = c;
    fx->src = work->targetPos[b][j];
    fx->dst = work->targetPos[b][k];
    if (d != 0) {
        fx->src.z -= 30.000002f;
        fx->dst.z -= 30.000002f;
    }
    fx->pos = fx->src;
    fx->rot.x = fx->rot.y = fx->rot.z = 0.0f;
    fx->modelId = MBModelDvdFileCreate((lbl_1_data_810[a] & 0xFFFF) | 0xF40000, NULL, TRUE);
    MBModelPosSetV(fx->modelId, &fx->pos);
    MBModelRotSetV(fx->modelId, &fx->rot);
}

void fn_1_10360(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj;
    W04COINFX *fx;
    W04COINFX *mem;

    work->obj2DC = obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_10400);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04COINFX) * 16, 0x10000000);
    fx = obj->data = mem;
    memset(fx, 0, sizeof(W04COINFX) * 16);
}

void fn_1_10400(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04COINFX *fx = obj->data;
    HuVecF pos;
    float t;
    s32 i;
    s32 j;

    if (MBKillCheck() || work->obj2DC == NULL) {
        if (!MBKillCheck()) {
            for (i = 0; i < 16; i++, fx++) {
                if (fx->activeF != 0) {
                    for (j = 0; j < fx->coinNum; j++) {
                        MBCoinMdlNumDec(fx->coinId[j]);
                    }
                }
            }
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 16; i++, fx++) {
        if (fx->activeF != 0) {
            t = (float)(fx->timer++) / 30.0f;
            pos = fx->basePos;
            pos.y += 100.0 + 2.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
            MBCoinMdlPosSetV(fx->coinId[0], &pos);
            MBCoinMdlRotSet(fx->coinId[0], 0.0f, 720.0f * t, 0.0f);
            MBCoinMdlAlphaSet(fx->coinId[0], cos(M_PI * (90.0f * t) / 180.0));
            if (t >= 1.0f) {
                for (j = 0; j < fx->coinNum; j++) {
                    MBCoinMdlNumDec(fx->coinId[j]);
                }
                fx->activeF = 0;
            }
        }
    }
}

extern s32 lbl_1_data_850[2][3];
extern HuVecF lbl_1_data_820[4];
extern HuVecF lbl_1_data_88C[4];

s32 fn_1_106C4(s32 value, HuVecF *pos, HuVecF *vel)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj = work->obj2DC;
    W04COINFX *fx = obj->data;
    s32 i;
    s32 j;
    s32 type;
    s32 absValue;
    HuVecF p;

    for (i = 0; i < 16; i++, fx++) {
        if (fx->activeF == 0) {
            break;
        }
    }
    if (i >= 16) {
        return -1;
    }
    fx->activeF = 1;
    fx->value = value;
    fx->timer = 0;
    fx->unk20 = 0;
    fx->basePos = *pos;
    fx->vel = *vel;
    if (value >= 0) {
        type = 1;
    } else {
        type = 2;
    }
    if (value >= 0) {
        absValue = value;
    } else {
        absValue = -value;
    }
    fx->coinId[0] = MBCoinObjCreate2();
    fx->coinId[1] = MBCoinMdlCreate2((u32)value >> 31, type);
    if (value < 10 && value > -10) {
        fx->coinNum = 3;
        fx->coinId[2] = MBCoinMdlCreate(absValue % 10, type);
    } else {
        fx->coinNum = 4;
        fx->coinId[2] = MBCoinMdlCreate((absValue / 10) % 10, type);
        fx->coinId[3] = MBCoinMdlCreate(absValue % 10, type);
    }
    for (j = 0; j < fx->coinNum; j++) {
        fx->offset[j] = lbl_1_data_88C[j];
    }
    for (j = 0; j < fx->coinNum; j++) {
        PSVECAdd(&fx->basePos, &fx->offset[j], &p);
        MBCoinMdlPosSetV(fx->coinId[j], &p);
        MBCoinMdlAlphaSet(fx->coinId[j], 0.0f);
        MBCoinMdlScaleSet(fx->coinId[j], 0.75f, 0.75f, 0.75f);
    }
    return i;
}

s32 fn_1_10078(HuVecF *p0, HuVecF *p1, HuVecF *hitOut, HuVecF *rotOut, BOOL flag)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04CHASEFX *base;
    W04CHASEFX *fx;
    HuVecF tri[3];
    HuVecF dir;
    HuVecF vel;
    s32 i;
    s32 j;

    if (work->obj290 == NULL) {
        return 0;
    }
    base = ((OMOBJ *)work->obj290)->data;
    PSVECSubtract(p0, p1, &dir);
    if (PSVECMag(&dir) <= 0.0f) {
        return 0;
    }
    for (i = 0; i < 32; i++) {
        if (work->tbl294[i] >= 0) {
            fx = &base[work->tbl294[i]];
            for (j = 0; j < 2; j++) {
                tri[0] = lbl_1_data_820[lbl_1_data_850[j][0]];
                tri[1] = lbl_1_data_820[lbl_1_data_850[j][1]];
                tri[2] = lbl_1_data_820[lbl_1_data_850[j][2]];
                PSVECAdd(&tri[0], &fx->pos, &tri[0]);
                PSVECAdd(&tri[1], &fx->pos, &tri[1]);
                PSVECAdd(&tri[2], &fx->pos, &tri[2]);
                if (fn_1_233FC(p0, p1, tri, hitOut)) {
                    if (rotOut != NULL) {
                        *rotOut = fx->rot;
                    }
                    if (fx->rotF == 0) {
                        if (flag) {
                            fx->rotF = 1;
                        }
                        if (fx->unk0C != 3) {
                            if (flag) {
                                PSVECSubtract(&fx->dst, &fx->src, &vel);
                                PSVECScale(&vel, &vel, 1.0f / fx->time);
                                fn_1_106C4(1, &fx->pos, &vel);
                            }
                            return 1;
                        }
                        if (flag) {
                            work->tbl2E8[2] = 1;
                        }
                        return 2;
                    }
                    if (fx->unk0C != 3) {
                        return 3;
                    }
                    return 4;
                }
            }
        }
    }
    return 0;
}

extern void MBCapsuleVecRotGet(HuVecF *vec, HuVecF *rot);
extern MBMODELID MBPlayerModelGet(int playerNo);

/* Projectile of the ray gun event (fn_1_11948 creates 32 of them), size 0x54. */
typedef struct W04Proj_s {
    /* 0x00 */ s32 activeF;
    /* 0x04 */ s32 modelId; /* projectile model 0xF40014 */
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 playerNo; /* index into W04WORK.tbl2E8 */
    /* 0x10 */ s32 hitModelA; /* 0xF40019 hit effect */
    /* 0x14 */ s32 hitModelB; /* 0xF4001A hit effect */
    /* 0x18 */ s32 state; /* 0 flying, 1 blinking out after a hit */
    /* 0x1C */ s32 timer;
    /* 0x20 */ s32 time;
    /* 0x24 */ HuVecF pos;
    /* 0x30 */ HuVecF vel;
    /* 0x3C */ HuVecF rot;
    /* 0x48 */ HuVecF rotVel;
} W04PROJ; /* sizeof == 0x54 */

void fn_1_11948(void)
{
    W04WORK *work = &lbl_1_bss_A0;
    OMOBJ *obj;
    W04PROJ *mem;
    W04PROJ *fx;
    s32 i;

    obj = work->obj2E4 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_11B34);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04PROJ) * 32, 0x10000000);
    obj->data = mem;
    fx = mem;
    memset(fx, 0, sizeof(W04PROJ) * 32);
    for (i = 0; i < 32; i++, fx++) {
        fx->activeF = 0;
        fx->unk08 = -1;
        fx->playerNo = -1;
        fx->state = 0;
        fx->timer = 0;
        fx->time = 0;
        fx->modelId = MBModelDvdFileCreate(0xF40014, NULL, TRUE);
        MBModelDispSet(fx->modelId, FALSE);
        MBModelScaleSet(fx->modelId, 2.0f, 2.0f, 2.0f);
        fx->hitModelA = MBModelDvdFileCreate(0xF40019, NULL, TRUE);
        MBModelScaleSet(fx->hitModelA, 1.5f, 1.5f, 1.5f);
        MBModelDispSet(fx->hitModelA, FALSE);
        fx->hitModelB = MBModelDvdFileCreate(0xF4001A, NULL, TRUE);
        MBModelScaleSet(fx->hitModelB, 1.5f, 1.5f, 1.5f);
        MBModelDispSet(fx->hitModelB, FALSE);
    }
}

void fn_1_11B34(OMOBJ *obj)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04PROJ *fx = obj->data;
    HuVecF prev;
    HuVecF hit;
    s32 ret;
    s32 i;

    if (MBKillCheck() || work->obj2E4 == NULL) {
        if (!MBKillCheck()) {
            for (i = 0; i < 32; i++, fx++) {
                if (fx->modelId != -1) {
                    MBModelKill(fx->modelId);
                }
                if (fx->hitModelA != -1) {
                    MBModelKill(fx->hitModelA);
                }
                if (fx->hitModelB != -1) {
                    MBModelKill(fx->hitModelB);
                }
            }
        }
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 32; i++, fx++) {
        if (fx->activeF == 0) {
            continue;
        }
        switch (fx->state) {
            case 0:
                prev = fx->pos;
                PSVECAdd(&fx->pos, &fx->vel, &fx->pos);
                fx->vel.y -= 0.49f;
                MBCapsuleVecRotGet(&fx->vel, &fx->rot);
                ret = fn_1_10078(&prev, &fx->pos, &hit, NULL, TRUE);
                if (ret == 1 || ret == 2) {
                    if (ret == 1) {
                        MBAudFXPlay(0x4B5);
                        MBModelPosSetV(fx->hitModelA, &hit);
                        MBModelDispSet(fx->hitModelA, TRUE);
                        MBMotionTimeSet(fx->hitModelA, 0.0f);
                        MBMotionSpeedSet(fx->hitModelA, 1.0f);
                        work->tbl2E8[fx->playerNo] += 1;
                    }
                    if (ret == 2) {
                        MBAudFXPlay(0x4B6);
                        MBModelPosSetV(fx->hitModelB, &hit);
                        MBModelDispSet(fx->hitModelB, TRUE);
                        MBMotionTimeSet(fx->hitModelB, 0.0f);
                        MBMotionSpeedSet(fx->hitModelB, 1.0f);
                        work->tbl2E8[fx->playerNo] -= 15;
                        if (work->tbl2E8[fx->playerNo] < 0) {
                            work->tbl2E8[fx->playerNo] = 0;
                        }
                    }
                    fx->timer = 0;
                    fx->time = 60;
                    fx->state = 1;
                    fx->pos = hit;
                    fx->vel.x = -0.2f * fx->vel.x + 0.2f * (100.0f * (-0.5f + 3.7252903e-9f * MBRandMod(0x10000000)));
                    fx->vel.z = -0.2f * fx->vel.z;
                    fx->vel.y = 0.3f * (100.0f * (0.7f + 0.3f * (3.7252903e-9f * MBRandMod(0x10000000))));
                    fx->rotVel.x = 5.0f * (-0.5f + 3.7252903e-9f * MBRandMod(0x10000000));
                    fx->rotVel.y = 5.0f * (-0.5f + 3.7252903e-9f * MBRandMod(0x10000000));
                    fx->rotVel.z = 5.0f * (-0.5f + 3.7252903e-9f * MBRandMod(0x10000000));
                }
                if (++fx->timer >= fx->time) {
                    fx->activeF = 0;
                    MBModelDispSet(fx->modelId, FALSE);
                }
                break;
            case 1:
                PSVECAdd(&fx->pos, &fx->vel, &fx->pos);
                PSVECAdd(&fx->rot, &fx->rotVel, &fx->rot);
                fx->vel.y -= 1.6333334f;
                if (fx->timer & 1) {
                    MBModelDispSet(fx->modelId, FALSE);
                } else {
                    MBModelDispSet(fx->modelId, TRUE);
                }
                if (++fx->timer >= fx->time) {
                    fx->activeF = 0;
                    MBModelDispSet(fx->modelId, FALSE);
                }
                break;
        }
        MBModelPosSetV(fx->modelId, &fx->pos);
        MBModelRotSetV(fx->modelId, &fx->rot);
    }
}

extern float lbl_1_data_940[];

/* Work of the ray draw hook (fn_1_10990), size 0x370. */
typedef struct W04Ray_s {
    /* 0x000 */ s32 activeF;
    /* 0x004 */ s32 index; /* slot in W04WORK.tbl2E0 */
    /* 0x008 */ s32 modelId; /* the hook model */
    /* 0x00C */ s32 arg;
    /* 0x010 */ float progress;
    /* 0x014 */ HuVecF start;
    /* 0x020 */ HuVecF end;
    /* 0x02C */ HuVecF vtx[0x30];
    /* 0x26C */ GXColor vtxColor[0x30];
    /* 0x32C */ HuVecF vtx2[4];
    /* 0x35C */ GXColor vtx2Color[4];
    /* 0x36C */ ANIMDATA *anim;
} W04RAY; /* sizeof == 0x370 */

/* Aim state of one shooter (fn_1_12344), size 0x5C. timer holds the frames until each shot lands, -1 when free. */
typedef struct W04Aim_s {
    /* 0x00 */ s16 playerNo;
    /* 0x02 */ s16 comDif; /* GwPlayer comDif, index into the hit chance table lbl_1_data_940 */
    /* 0x04 */ HuVecF src;
    /* 0x10 */ HuVecF dst;
    /* 0x1C */ s16 timer[32];
} W04AIM;

BOOL MBPauseProcCheck(void);
extern HuVecF lbl_1_data_8BC[4];
extern float lbl_1_data_8EC[4][2];

/* Ray draw hook (fn_1_10990): fades the beam in or out, trails the gun barrel over 24 segments and
 * draws a hit marker where the beam meets a target (fn_1_10078). */
void fn_1_10BF0(HU3D_MODEL *model, Mtx mtx)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04RAY *ray;
    s32 i;
    BOOL hitF = FALSE;
    s32 half;
    Mtx objMtx;
    HuVecF corner[4];
    HuVecF end;
    HuVecF start;
    HuVecF dir;
    HuVecF hit;
    HuVecF rot;

    if (MBKillCheck()) {
        return;
    }
    ray = model->hookData;
    GXLoadPosMtxImm(mtx, 0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetZMode(0, 3, 0);
    GXSetTevColorIn(0, 0xA, 0xF, 0xF, 0xF);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 5, 7, 7, 7);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 1, 1, 0, 2, 2);
    GXSetAlphaCompare(6, 1, 0, 6, 1);
    GXSetZCompLoc(0);
    GXSetZMode(1, 3, 0);
    GXSetBlendMode(1, 4, 1, 5);
    GXSetCullMode(0);
    if (!MBPauseProcCheck()) {
        if (ray->activeF == 0) {
            ray->progress -= 0.02f;
            if (ray->progress < 0.0f) {
                ray->progress = 0.0f;
            }
        } else {
            ray->progress += 0.02f;
            if (ray->progress > 1.0f) {
                ray->progress = 1.0f;
            }
        }
        for (i = 0; i < 0x30; i++) {
            half = (i + 2) / 2;
            ray->vtxColor[i].a = (127.0f * ray->progress) / half;
        }
        for (i = 0; i < 4; i++) {
            ray->vtx2Color[i].a = 127.0f * ray->progress;
        }
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(ray->arg)),
                           CharModelItemHookGet(GwPlayer[ray->arg].charNo, 0x10, 0), objMtx);
        PSMTXMultVec(objMtx, &ray->start, &end);
        PSMTXMultVec(objMtx, &ray->end, &start);
        PSVECSubtract(&start, &end, &dir);
        if (PSVECMag(&dir)) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 2000.0f);
        PSVECAdd(&start, &dir, &end);
        if (fn_1_10078(&start, &end, &hit, &rot, FALSE)) {
            hitF = TRUE;
            end = hit;
            PSMTXIdentity(objMtx);
            mtxRot(objMtx, rot.x, rot.y, rot.z);
            PSMTXMultVec(objMtx, &lbl_1_data_8BC[0], &corner[0]);
            PSMTXMultVec(objMtx, &lbl_1_data_8BC[1], &corner[1]);
            PSMTXMultVec(objMtx, &lbl_1_data_8BC[2], &corner[2]);
            PSMTXMultVec(objMtx, &lbl_1_data_8BC[3], &corner[3]);
            PSVECAdd(&end, &corner[0], &ray->vtx2[0]);
            PSVECAdd(&end, &corner[1], &ray->vtx2[1]);
            PSVECAdd(&end, &corner[2], &ray->vtx2[2]);
            PSVECAdd(&end, &corner[3], &ray->vtx2[3]);
        }
        for (i = 0x17; i >= 2; i--) {
            ray->vtx[i] = ray->vtx[i - 2];
        }
        ray->vtx[0] = start;
        ray->vtx[1] = end;
    }
    DCFlushRangeNoSync(ray->vtx, sizeof(ray->vtx));
    DCFlushRangeNoSync(ray->vtxColor, sizeof(ray->vtxColor));
    GXClearVtxDesc();
    GXSetVtxDesc(9, 3);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetArray(9, ray->vtx, sizeof(HuVecF));
    GXSetVtxDesc(0xB, 3);
    GXSetVtxAttrFmt(0, 0xB, 1, 5, 0);
    GXSetArray(0xB, ray->vtxColor, 4);
    for (i = 0; i < 0x18; i++) {
        GXSetLineWidth(i * 2 + 0x14, 0);
        GXBegin(0xA8, 0, 2);
        GXWGFifo.u16 = i * 2;
        GXWGFifo.u16 = i * 2;
        GXWGFifo.u16 = i * 2 + 1;
        GXWGFifo.u16 = i * 2 + 1;
    }
    if (hitF) {
        GXLoadPosMtxImm(mtx, 0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetZMode(0, 3, 0);
        GXSetTevColorIn(0, 0xF, 0xC, 0xA, 0xF);
        GXSetTevColorOp(0, 0, 0, 0, 1, 0);
        GXSetTevAlphaIn(0, 7, 4, 5, 7);
        GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
        GXSetNumChans(1);
        GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
        HuSprTexLoad(ray->anim, 0, 0, 1, 1, 1);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 3);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetArray(9, ray->vtx2, sizeof(HuVecF));
        GXSetVtxDesc(0xB, 3);
        GXSetVtxAttrFmt(0, 0xB, 1, 5, 0);
        GXSetArray(0xB, ray->vtx2Color, 4);
        GXSetVtxDesc(0xD, 3);
        GXSetVtxAttrFmt(0, 0xD, 1, 4, 0);
        GXSetArray(0xD, lbl_1_data_8EC, 8);
        GXBegin(0x80, 0, 4);
        GXWGFifo.u16 = 0;
        GXWGFifo.u16 = 0;
        GXWGFifo.u16 = 0;
        GXWGFifo.u16 = 1;
        GXWGFifo.u16 = 1;
        GXWGFifo.u16 = 1;
        GXWGFifo.u16 = 2;
        GXWGFifo.u16 = 2;
        GXWGFifo.u16 = 2;
        GXWGFifo.u16 = 3;
        GXWGFifo.u16 = 3;
        GXWGFifo.u16 = 3;
    }
}

void fn_1_10990(int index, int arg, HuVecF *start, HuVecF *end)
{
    W04WORK *work = &lbl_1_bss_A0;
    HU3D_MODEL *model;
    W04RAY *ray;
    u32 mallocNo;
    W04RAY *mem;
    W04RAY *p;
    s32 i;

    work->tbl2E0[index] = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)fn_1_10BF0);
    Hu3DModelCameraSet(work->tbl2E0[index], 1);
    Hu3DModelLayerSet(work->tbl2E0[index], 5);
    model = &Hu3DData[work->tbl2E0[index]];
    mallocNo = model->mallocNo;
    mem = HuMemDirectMallocNum(HEAP_DATA, sizeof(W04RAY), mallocNo);
    model->hookData = p = mem;
    ray = p;
    memset(ray, 0, sizeof(W04RAY));
    ray->activeF = 1;
    ray->index = index;
    ray->modelId = work->tbl2E0[index];
    ray->arg = arg;
    ray->progress = 0.0f;
    ray->start = *start;
    ray->end = *end;
    ray->anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF0035, 0x10000000, HEAP_DATA));
    for (i = 0; i < 0x30; i++) {
        ray->vtx[i].x = ray->vtx[i].y = ray->vtx[i].z = 0.0f;
        ray->vtxColor[i].r = 0xFF;
        ray->vtxColor[i].g = 0x20;
        ray->vtxColor[i].b = 0x20;
        ray->vtxColor[i].a = 0;
    }
    for (i = 0; i < 4; i++) {
        ray->vtx2[i].x = ray->vtx2[i].y = ray->vtx2[i].z = 0.0f;
        ray->vtx2Color[i].r = 0xFF;
        ray->vtx2Color[i].g = 0x20;
        ray->vtx2Color[i].b = 0x20;
        ray->vtx2Color[i].a = 0;
    }
}

void fn_1_11550(s32 index, s32 modelId, HuVecF *rot)
{
    W04WORK *work = &lbl_1_bss_A0;
    HU3D_MODEL *model;
    W04RAY *ray;
    HuVecF vec;
    Mtx mtx;

    vec = *rot;
    if (work->tbl2E0[index] == -1) {
        return;
    }
    model = &Hu3DData[work->tbl2E0[index]];
    ray = model->hookData;
    for (;;) {
        if (fabs((f64)HuPadStkX[0]) > 8.0) {
            vec.x = vec.x + (f32)HuPadStkX[0] / 100.0f;
        }
        if (fabs((f64)HuPadStkY[0]) > 8.0) {
            vec.y = vec.y + (f32)HuPadStkY[0] / 100.0f;
        }
        if (fabs((f64)HuPadSubStkY[0]) > 8.0) {
            vec.z = vec.z + (f32)HuPadSubStkY[0] / 100.0f;
        }
        fontcolor = 0xF;
        print8(8, 0x78, 1.5f, lbl_1_data_90C);
        print8(8, 0x90, 1.5f, lbl_1_data_923, vec.x, vec.y, vec.z);
        mtxRot(mtx, vec.x, vec.y, vec.z);
        MBModelMtxSet(modelId, mtx);
        Hu3DMotionCalc(MBModelIDGet(modelId));
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), lbl_1_data_800, mtx);
        ray->start.x = mtx[0][3];
        ray->start.y = mtx[1][3];
        ray->start.z = mtx[2][3];
        Hu3DModelObjMtxGet(MBModelIDGet(modelId), lbl_1_data_807, mtx);
        ray->end.x = mtx[0][3];
        ray->end.y = mtx[1][3];
        ray->end.z = mtx[2][3];
        HuPrcVSleep();
    }
}

/* Hook line of a Hu3D model (hookData of the hook model made by fn_1_224E8), size 0x3C. fn_1_22748 draws it. */
typedef struct W04Line_s {
    /* 0x00 */ s32 modelId; /* this hook model's Hu3D slot */
    /* 0x04 */ s32 index; /* 0 draws from modelA, otherwise from modelB */
    /* 0x08 */ s32 modelA; /* MBModelPosGet id for index 0 */
    /* 0x0C */ s32 modelB; /* model id for index 1 */
    /* 0x10 */ char *nameB; /* object name for modelB */
    /* 0x14 */ s32 modelC; /* model id for the second end */
    /* 0x18 */ char *nameC; /* object name for modelC */
    /* 0x1C */ HuVecF pos[2]; /* the two line ends */
    /* 0x34 */ u8 color[2][4]; /* RGBA8 per vertex, 0xFF from fn_1_224E8 */
} W04LINE;

void fn_1_22748(HU3D_MODEL *model, Mtx *mtx)
{
    W04LINE *line;

    if (MBKillCheck()) {
        return;
    }
    line = model->hookData;
    if (line->index == 0) {
        s32 idx = line->modelId;
        HU3D_MODEL *partner = &Hu3DData[idx];
        W04LINE *pair = partner->hookData;
        Mtx local;

        if (&line->pos[0] != NULL) {
            MBModelPosGet(pair->modelA, &line->pos[0]);
        }
        if (NULL != NULL) {
            Hu3DModelObjMtxGet(MBModelIDGet(pair->modelB), pair->nameB, local);
            ((HuVecF *)NULL)->x = local[0][3];
            ((HuVecF *)NULL)->y = local[1][3];
            ((HuVecF *)NULL)->z = local[2][3];
        }
        if (&line->pos[1] != NULL) {
            Hu3DModelObjMtxGet(MBModelIDGet(pair->modelC), pair->nameC, local);
            line->pos[1].x = local[0][3];
            line->pos[1].y = local[1][3];
            line->pos[1].z = local[2][3];
        }
    } else {
        s32 idx = line->modelId;
        HU3D_MODEL *partner = &Hu3DData[idx];
        W04LINE *pair = partner->hookData;
        Mtx local;

        if (NULL != NULL) {
            MBModelPosGet(pair->modelA, NULL);
        }
        if (&line->pos[0] != NULL) {
            Hu3DModelObjMtxGet(MBModelIDGet(pair->modelB), pair->nameB, local);
            line->pos[0].x = local[0][3];
            line->pos[0].y = local[1][3];
            line->pos[0].z = local[2][3];
        }
        if (&line->pos[1] != NULL) {
            Hu3DModelObjMtxGet(MBModelIDGet(pair->modelC), pair->nameC, local);
            line->pos[1].x = local[0][3];
            line->pos[1].y = local[1][3];
            line->pos[1].z = local[2][3];
        }
    }

    GXLoadPosMtxImm(*mtx, 0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetZMode(0, 3, 0);
    GXSetTevColorIn(0, 0xA, 0xF, 0xF, 0xF);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 5, 7, 7, 7);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 1, 1, 0, 2, 2);
    GXSetAlphaCompare(6, 1, 0, 6, 1);
    GXSetZCompLoc(0);
    GXSetLineWidth(12, 0);
    GXSetBlendMode(1, 4, 5, 5);
    GXSetCullMode(0);
    DCFlushRangeNoSync(line->pos, sizeof(line->pos));
    DCFlushRangeNoSync(line->color, sizeof(line->color));
    GXClearVtxDesc();
    GXSetVtxDesc(9, 3);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetArray(9, line->pos, sizeof(HuVecF));
    GXSetVtxDesc(0xB, 3);
    GXSetVtxAttrFmt(0, 0xB, 1, 5, 0);
    GXSetArray(0xB, line->color, 4);
    GXBegin(0xA8, 0, 2);
    GXWGFifo.u16 = 0;
    GXWGFifo.u16 = 0;
    GXWGFifo.u16 = 1;
    GXWGFifo.u16 = 1;
}

s32 fn_1_224E8(s32 modelA, s32 modelB, s32 modelC, char *nameB, char *nameC)
{
    s32 modelId;
    HU3D_MODEL *model;
    s32 mallocNo;
    W04LINE *mem;
    W04LINE *tmp;
    W04LINE *line;

    modelId = Hu3DHookFuncCreate(fn_1_22748);
    Hu3DModelCameraSet(modelId, 1);
    Hu3DModelLayerSet(modelId, 5);
    model = &Hu3DData[modelId];
    mallocNo = model->mallocNo;
    mem = HuMemDirectMallocNum(HEAP_DATA, sizeof(W04LINE), mallocNo);
    model->hookData = tmp = mem;
    line = tmp;
    memset(line, 0, sizeof(W04LINE));
    line->modelId = modelId;
    line->index = 0;
    line->modelA = modelA;
    line->modelB = modelB;
    line->nameB = nameB;
    line->modelC = modelC;
    line->nameC = nameC;
    line->color[0][0] = line->color[0][1] = line->color[0][2] = line->color[0][3] = 0xFF;
    line->color[1][0] = line->color[1][1] = line->color[1][2] = line->color[1][3] = 0xFF;
    return modelId;
}

void fn_1_225F8(s32 index, HuVecF *pos0, HuVecF *pos1, HuVecF *pos2)
{
    HU3D_MODEL *model;
    W04LINE *line;
    Mtx mtx;

    model = &Hu3DData[index];
    line = model->hookData;
    if (pos0 != NULL) {
        MBModelPosGet(line->modelA, pos0);
    }
    if (pos1 != NULL) {
        Hu3DModelObjMtxGet(MBModelIDGet(line->modelB), line->nameB, mtx);
        pos1->x = mtx[0][3];
        pos1->y = mtx[1][3];
        pos1->z = mtx[2][3];
    }
    if (pos2 != NULL) {
        Hu3DModelObjMtxGet(MBModelIDGet(line->modelC), line->nameC, mtx);
        pos2->x = mtx[0][3];
        pos2->y = mtx[1][3];
        pos2->z = mtx[2][3];
    }
}

/* Object work of fn_1_22C3C (OMOBJ.data), size 0x70. The object moves a model along a capsule bezier. */
typedef struct W04CapObj_s {
    /* 0x00 */ s32 modelId; /* bone model, object name lbl_1_data_103 */
    /* 0x04 */ s32 model4; /* model moved along the curve */
    /* 0x08 */ s32 masuId; /* space the curve ends on */
    /* 0x0C */ s32 state; /* 0 wait, 1 curve, 2 finish, 3 and up do nothing */
    /* 0x10 */ s32 timer; /* frames in state 1 */
    /* 0x14 */ f32 scaleStart; /* start scale, lerped to 1.0 in state 1 */
    /* 0x18 */ HuVecF pos;
    /* 0x24 */ HuVecF posA;
    /* 0x30 */ HuVecF posB;
    /* 0x3C */ HuVecF masuPos;
    /* 0x48 */ HuVecF offset;
    /* 0x54 */ HuVecF base;
    /* 0x60 */ HuVecF bone;
    /* 0x6C */ s16 *finish; /* s16 record: [4] and [6] set in state 2 */
} W04CAPOBJ;

void fn_1_22C3C(OMOBJ *obj)
{
    W04CAPOBJ *work;
    Mtx mtx;
    HuVecF diff;
    f32 t;
    f32 scale;

    work = obj->data;
    if (MBKillCheck() || obj->work[3] != 0) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    switch (work->state) {
    case 0:
        Hu3DModelObjMtxGet(MBModelIDGet(work->modelId), lbl_1_data_103, mtx);
        work->bone.x = mtx[0][3];
        work->bone.y = mtx[1][3];
        work->bone.z = mtx[2][3];
        PSVECSubtract(&work->bone, &work->base, &diff);
        PSVECAdd(&work->offset, &diff, &work->pos);
        MBModelPosSetV(work->model4, &work->pos);
        if (obj->work[0] != 0) {
            work->posA = work->pos;
            work->posB = work->posA;
            work->posB.y += 500.0f;
            work->posB.z += 500.0f;
            MBMasuPosGet(work->masuId, &work->masuPos);
            work->masuPos.y += 300.0f;
            work->masuPos.z += -100.0f;
            obj->work[0] = 0;
            work->timer = 0;
            work->state++;
        }
        break;
    case 1:
        t = (float)(++work->timer) / 90.0f;
        scale = work->scaleStart + t * (1.0f - work->scaleStart);
        MBCapsuleBezierGetV(t, &work->posA, &work->posB, &work->masuPos, &work->pos);
        MBModelPosSetV(work->model4, &work->pos);
        MBModelRotSet(work->model4, 0.0f, (f32)(720.0 * sin(M_PI * (90.0f * t) / 180.0)), 0.0f);
        MBModelScaleSet(work->model4, scale, scale, scale);
        if (t >= 1.0f) {
            work->timer = 0;
            work->state++;
        }
        break;
    case 2:
        work->finish[6] = 0;
        work->finish[4] = work->masuId;
        obj->work[3] = 1;
        break;
    }
}

OMOBJ *fn_1_22AF0(s32 modelId, s32 model4, s32 masuId, f32 scaleStart, HuVecF *offset, s16 *finish)
{
    OMOBJ *obj;
    W04CAPOBJ *mem;
    W04CAPOBJ *work;
    Mtx mtx;

    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, fn_1_22C3C);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04CAPOBJ), 0x10000000);
    obj->data = mem;
    work = mem;
    memset(work, 0, sizeof(W04CAPOBJ));
    work->modelId = modelId;
    work->model4 = model4;
    work->masuId = masuId;
    work->state = 0;
    work->timer = 0;
    work->scaleStart = scaleStart;
    work->offset = *offset;
    work->pos = work->offset;
    work->finish = finish;
    Hu3DModelObjMtxGet(MBModelIDGet(work->modelId), lbl_1_data_103, mtx);
    work->base.x = mtx[0][3];
    work->base.y = mtx[1][3];
    work->base.z = mtx[2][3];
    return obj;
}

void fn_1_11440(int index)
{
    W04WORK *work = &lbl_1_bss_A0;
    HU3D_MODEL *model;
    W04RAY *ray;

    if (work->tbl2E0[index] != -1) {
        model = &Hu3DData[work->tbl2E0[index]];
        ray = model->hookData;
        HuSprAnimKill(ray->anim);
        Hu3DModelKill(work->tbl2E0[index]);
        work->tbl2E0[index] = -1;
    }
}

void fn_1_12154(int index, int playerNo, HuVecF *src, HuVecF *dst)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04PROJ *fx;
    Mtx mtx;
    HuVecF from;
    HuVecF to;
    HuVecF dir;
    char *hookName;
    s32 i;

    if (work->obj2E4 != NULL) {
        fx = ((OMOBJ *)work->obj2E4)->data;
        for (i = 0; i < 32; i++, fx++) {
            if (fx->activeF == 0) {
                break;
            }
        }
        if (i < 32) {
            fx->activeF = 1;
            fx->unk08 = playerNo;
            fx->playerNo = index;
            fx->state = 0;
            fx->timer = 0;
            fx->time = 120;
            hookName = CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0);
            Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), hookName, mtx);
            PSMTXMultVec(mtx, src, &from);
            PSMTXMultVec(mtx, dst, &to);
            PSVECSubtract(&to, &from, &dir);
            dir.y = 0.0f;
            if (PSVECMag(&dir)) {
                PSVECNormalize(&dir, &dir);
            }
            PSVECScale(&dir, &dir, 50.0f);
            dir.y += 5.0f;
            fx->pos = to;
            fx->vel = dir;
            MBModelDispSet(fx->modelId, TRUE);
            MBModelPosSetV(fx->modelId, &fx->pos);
            MBModelRotSetV(fx->modelId, &fx->rot);
        }
    }
}

void fn_1_12344(int index, int playerNo, HuVecF *src, HuVecF *dst)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04AIM *buf;
    W04AIM *mem;
    s32 i;

    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(W04AIM), 0x10000000);
    buf = work->buf2F0[index] = mem;
    memset(buf, 0, sizeof(W04AIM));
    buf->playerNo = playerNo;
    if (playerNo >= 0) {
        buf->comDif = GwPlayer[playerNo].comDif;
    }
    buf->src = *src;
    buf->dst = *dst;
    for (i = 0; i < 32; i++) {
        buf->timer[i] = -1;
    }
}

void fn_1_12444(int index, BOOL flag, int *out)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04AIM *buf = work->buf2F0[index];
    s32 i;

    if (work->buf2F0[index] != NULL) {
        for (i = 0; i < 32; i++) {
            if (buf->timer[i] >= 0) {
                if (buf->timer[i] > 0) {
                    buf->timer[i]--;
                } else if (flag) {
                    *out = 0x100;
                    buf->timer[i] = -1;
                }
            }
        }
    }
}

void fn_1_12508(int index)
{
    W04WORK *work = &lbl_1_bss_A0;
    void *buf = work->buf2F0[index];

    if (work->buf2F0[index] != NULL) {
        void *p = work->buf2F0[index];

        HuMemDirectFree(p);
        work->buf2F0[index] = NULL;
    }
}

void fn_1_12594(int index, int mode, int side, int cnt, int flip, int arg)
{
    W04WORK *work = &lbl_1_bss_A0;
    W04AIM *buf = work->buf2F0[index];
    BOOL hit = FALSE;
    s32 slot;
    s32 dist;
    s32 frames;
    BOOL rev;
    float speed;
    float len;
    Mtx mtx;
    HuVecF q[4];
    HuVecF tri1[3];
    HuVecF tri2[3];
    HuVecF from;
    HuVecF to;
    HuVecF dir;
    HuVecF hitPos;

    if (work->buf2F0[index] != NULL) {
        for (slot = 0; slot < 32; slot++) {
            if (buf->timer[slot] < 0) {
                break;
            }
        }
        if (slot < 32) {
            if (mode == 3) {
                if (arg != 0) {
                    return;
                }
                if (3.7252903e-9f * MBRandMod(0x10000000) > lbl_1_data_940[buf->comDif]) {
                    return;
                }
            }
            Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(buf->playerNo)),
                CharModelItemHookGet(GwPlayer[buf->playerNo].charNo, 0x10, 0), mtx);
            PSMTXMultVec(mtx, &buf->src, &from);
            PSMTXMultVec(mtx, &buf->dst, &to);
            PSVECSubtract(&to, &from, &dir);
            dir.y = 0.0f;
            if (PSVECMag(&dir)) {
                PSVECNormalize(&dir, &dir);
            }
            PSVECScale(&dir, &dir, 2000.0f);
            from = to;
            PSVECAdd(&from, &dir, &to);
            q[0] = work->targetPos[side][0];
            q[0].y += 250.0f;
            q[1] = work->targetPos[side][1];
            q[1].y += 250.0f;
            q[2] = work->targetPos[side][1];
            q[3] = work->targetPos[side][0];
            tri1[0] = q[0];
            tri1[1] = q[1];
            tri1[2] = q[3];
            tri2[0] = q[3];
            tri2[1] = q[1];
            tri2[2] = q[2];
            if (fn_1_233FC(&from, &to, tri1, &hitPos)) {
                hit = TRUE;
            } else if (fn_1_233FC(&from, &to, tri2, &hitPos)) {
                hit = TRUE;
            }
            if (hit) {
                PSVECSubtract(&from, &hitPos, &dir);
                len = PSVECMag(&dir);
                dist = 0.02f * len;
                if (side == 1) {
                    rev = TRUE;
                } else {
                    rev = FALSE;
                }
                if (flip != 0) {
                    rev ^= 1;
                }
                PSVECSubtract(&work->targetPos[side][0], &work->targetPos[side][1], &dir);
                speed = PSVECMag(&dir) / cnt;
                if (!rev) {
                    from = work->targetPos[side][0];
                    from.x += 75.0f;
                    from.y = hitPos.y;
                    PSVECSubtract(&from, &hitPos, &dir);
                    len = PSVECMag(&dir);
                    frames = (s32)(len * (1.0f / speed)) + 1;
                } else {
                    from = work->targetPos[side][1];
                    from.x -= 75.0f;
                    from.y = hitPos.y;
                    PSVECSubtract(&from, &hitPos, &dir);
                    len = PSVECMag(&dir);
                    frames = (s32)(len * (1.0f / speed)) + 1;
                }
                buf->timer[slot] = frames - dist;
                if (MBRandMod(5 - buf->comDif) != 0) {
                    buf->timer[slot] += MBRandMod((5 - buf->comDif) * 8);
                }
            }
        }
    }
}

s32 fn_1_233FC(Vec *p0, Vec *p1, Vec *tri, Vec *out)
{
    Vec w;
    Vec v;
    Vec u;
    Vec e1;
    Vec e2;
    Vec d;
    Vec n;
    Vec hit;
    Vec dots;
    float dist;
    float denom;
    float t;
    float ratio;
    float s0;
    float s1;

    PSVECSubtract(p0, p1, &d);
    PSVECSubtract(&tri[1], &tri[0], &e1);
    PSVECSubtract(&tri[2], &tri[0], &e2);
    PSVECCrossProduct(&e1, &e2, &n);
    if (PSVECMag(&n) > 0.0f) {
        PSVECNormalize(&n, &n);
    }
    dist = -PSVECDotProduct(&n, &tri[0]);
    s0 = dist + (n.z * p0->z + (n.x * p0->x + n.y * p0->y));
    s1 = dist + (n.z * p1->z + (n.x * p1->x + n.y * p1->y));
    if (s0 * s1 > 0.0f) {
        return 0;
    }
    t = -(dist + (n.z * p0->z + (n.x * p0->x + n.y * p0->y)));
    denom = n.z * d.z + (n.x * d.x + n.y * d.y);
    if (denom == 0.0f) {
        return 0;
    }
    ratio = t / denom;
    PSVECScale(&d, &hit, ratio);
    PSVECAdd(&hit, p0, &hit);
    *out = hit;
    PSVECSubtract(&tri[1], &tri[0], &u);
    PSVECSubtract(&hit, &tri[0], &v);
    PSVECCrossProduct(&u, &v, &w);
    dots.x = PSVECDotProduct(&n, &w);
    PSVECSubtract(&tri[2], &tri[1], &u);
    PSVECSubtract(&hit, &tri[1], &v);
    PSVECCrossProduct(&u, &v, &w);
    dots.y = PSVECDotProduct(&n, &w);
    PSVECSubtract(&tri[0], &tri[2], &u);
    PSVECSubtract(&hit, &tri[2], &v);
    PSVECCrossProduct(&u, &v, &w);
    dots.z = PSVECDotProduct(&n, &w);
    if ((dots.x > 0.0f && dots.y > 0.0f && dots.z > 0.0f) || (dots.x < 0.0f && dots.y < 0.0f && dots.z < 0.0f)) {
        return 1;
    }
    return 0;
}

