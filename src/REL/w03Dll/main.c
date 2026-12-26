/* w03Dll: board module (MBObjectSetup board number 2, data dir 0xF3xxxx). MP7's "w03" board
 * (desert / pyramid theme: strings "q_sand_h*" quicksand, "sanbo_h*" cactus, "sphinx_h1",
 * "oasis_h*", "storm_h", "hammer_h"). It evolved from MP6 w03Dll (Faire Square) only in its
 * _prolog shape; the bodies are new. Pieces that match MP6 w04Dll (move grid, overlap push) and
 * the engine board branch module (src/board/branch.c, statically copied at 0x1DBDC..0x1F18C) are
 * named after those. */
#include "dolphin.h"
#include "game/board/player.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/board/audio.h"
#include "game/board/camera.h"
#include "game/board/effect.h"
#include "game/board/math.h"
#include "game/board/main.h"
#include "game/board/masu.h"
#include "game/board/model.h"
#include "game/board/opening.h"
#include "game/board/window.h"
#include "game/board/coin.h"
#include "game/board/sai.h"
void MBScrollExec(int playerNo, BOOL mapF);
void MBBonusBlockFadeSet(BOOL fade);
void MBCapsuleMasuDispSet(s32 dispF);
#include "game/board/comchoice.h"
#include "game/board/status.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/charman.h"

s8 MBPadStkX2(int no);
s8 MBPadStkY2(int no);
void MBPausePadConfigEnableSet(s32 enableF);
s8 MBPadStkX(int no);
s8 MBPadStkY(int no);
BOOL MBPadBtnADown(int no);
BOOL MBPadBtnA(int no);
u16 MBPadBtnDown(int no);
void MBSaiRepeat(int playerNo);
BOOL MBPlayerPosFixCheck(void);
int MBPlayerMotionCreate(int playerNo, int dataNum);
int MBPlayerMotionKill(int playerNo, int motNo);
int MBPlayerStatusEffGet(int playerNo);
void MBPlayerStatusEffReset(int playerNo);
BOOL MBPlayerPlayerCheck(int playerNo);
void MBPlayerCoinAdd(int playerNo, int coin);

/* Engine functions this module calls that no included header declares (signatures from src/board). */
void MBPlayerDispSet(int playerNo, BOOL dispF);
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
float MBPlayerRotYGet(int playerNo);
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
void MBBonusBlockDispSet(BOOL disp);
void MBMapViewSprAdd(int type, s16 id);
int MBPlayerGrpFindOther(int playerNo);
int MBPlayerStarGet(int playerNo);

extern void *memset(void *dst, int val, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);
extern double sin(double x);
extern double cos(double x);
extern double atan2(double y, double x);
extern double fmod(double x, double y);
extern int sprintf();

extern BOOL MBKillCheck(void);
extern void HuPrcVSleep(void);
extern void HuPrcSleep(s32 time);
extern void MBBranchFlagSet(u32 flag);
extern u32 MBRandMod(u32 mod);
extern int MBPlayerCoinGet(int playerNo);
extern void MBPlayerCoinSet(int playerNo, int coins);
#define W03RANDF() ((float)(u32)MBRandMod(0x10000000) * (1.0f / 268435456.0f))
#define W03PLAYER_MASU(playerNo) (GwPlayer[playerNo].masuId)
extern int MBShopMasuModelGet(int masuId);
extern MBMODELID MBPlayerModelGet(int playerNo);
extern void *MBMalloc(int size);
extern s32 MBBoardDataNumGet(s32 dataNo);
extern int MBPadStkTypeGet(int playerNo);
extern u16 MBBranchMoveFlagGet(void);
extern u32 MBBranchFlagGet(void);
extern int MBBranchCheck(s16 masuId);
extern s16 MBPlayerGrpStarGet(int grpIdx);
extern void MBPlayerGrpStarSet(int grpIdx, int num);
extern void MBBranchFlagReset(u32 flag);

/* Engine functions this module hooks into (declared per use, see MBObjectSetup users). */
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);
extern void MBOpeningHelpHookSet(void (*hook)(void));
extern void MBOpeningStarHookSet(void (*hook)(void));
extern void MBBranchComChoiceHookSet(int (*hook)(int playerNo, int linkNum, s16 *links));
extern void MBCapsuleSelectComGetHookSet(void (*hook)(void));
extern void MBScrollCapsuleHookSet(void (*hook)(BOOL enable));
extern void MBShopMasuHookInit(int dataNum, void (*hook)(int modelId, int shopNo, int masuId));
extern void MBShopBackObjCreate(int dataNum, int motDataNum, int motNo, BOOL linkF);
extern void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBKoopaTimeCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBScrollInit(int dataNum);
extern int MBCapsuleColCreate(int dataNum);

/* Board save data at GwSystem.boardWork (+0x1C, 0x20 bytes, memset on a new game); pointer W03SaveWork.
 * Star rotation like W01SAVE, but with a different layout (starNum at 0, order from 2). */
typedef struct W03Save_s {
    /* 0x00 */ u8 starNum; /* number of Star candidate spaces (MBMasuFlagTblGet 0x800) */
    /* 0x01 */ u8 flag01; /* new game: 1 when _CheckFlag(0x20001) and not party mode, else 0; >= 1 runs W03StarHostPlace */
    /* 0x02 */ u8 starOrder[8]; /* shuffled indices into the candidate list, built by W03StarOrderInit */
    /* 0x0A */ u8 starCur; /* position in starOrder of the current Star space */
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ s32 unk0C; /* -1 at new game */
    /* 0x10 */ s32 unk10; /* -1 at new game */
    /* 0x14 */ s32 unk14; /* -1 at new game */
    /* 0x18 */ s32 unk18; /* 0 at new game */
    /* 0x1C */ s32 unk1C; /* 0 at new game */
} W03SAVE; /* size 0x20 */

/* Board work (W03BoardWork): model ids (s32, -1 = none) created by the create-side helpers. Offsets seen:
 * 0x00 board main model (data 0xF3003D / 0xF30004), 0x04 killed by W03CreatureKill, 0x20/0x38 W03SandKill,
 * 0x40/0x48 W03OasisKill, 0x4C/0xCC W03DustKill, 0x1C4/0x1C8/0x20C W03SphinxKill (Sphinx), 0x210..0x224 W03BridgeKill,
 * 0x230 model 0xF30033 (sanbo, hooked on [0]), 0x234 model 0x160013 (kuribo, hooked on [0]). */
typedef struct W03Work_s {
    /* 0x000 */ s32 mainMdl;
    /* 0x004 */ s32 mdl04[3]; /* roaming creature models */
    /* 0x010 */ u8 unk010[0x20 - 0x10];
    /* 0x020 */ s32 mdl20[6]; /* quicksand models */
    /* 0x038 */ s32 mdl38[2]; /* quicksand hook models */

    /* 0x040 */ s32 mdl40[2]; 
    /* 0x048 */ s32 mdl48;
    /* 0x04C */ s32 mdl4C[32]; /* W03DustCreate objects (0xF3000E) */
    /* 0x0CC */ s32 mdlCC[32]; /* W03DustCreate objects (0xF30010) */
    /* 0x14C */ s32 mdl14C[8];
    /* 0x16C */ u8 unk16C[0x170 - 0x16C];
    /* 0x170 */ s32 mdl170[2];
    /* 0x178 */ s32 mdl178[2][3];
    /* 0x190 */ s32 mdl190[2][3];
    /* 0x1A8 */ s32 mdl1A8[2];
    /* 0x1B0 */ s32 mdl1B0;
    /* 0x1B4 */ s32 mdl1B4[2];
    /* 0x1BC */ s32 mdl1BC[2];
    /* 0x1C4 */ s32 mdl1C4;
    /* 0x1C8 */ s32 mdl1C8;
    /* 0x1CC */ s32 mdl1CC[4];
    /* 0x1DC */ u8 unk1DC[0x20C - 0x1DC];
    /* 0x20C */ s32 mdl20C;
    /* 0x210 */ s32 mdl210[2]; /* W03BridgeCreate: shop/bridge models, hooked on mainMdl via W03BridgeHookTbl */
    /* 0x218 */ s32 mdl218[2];
    /* 0x220 */ s32 mdl220;
    /* 0x224 */ s32 mdl224;
    /* 0x228 */ s32 mdl228[2];
    /* 0x230 */ s32 sanboMdl;
    /* 0x234 */ s32 kuriboMdl;
} W03WORK; /* size 0x238 */

/* Koopa event model record (W03StarHost, 0x64 bytes), created by W03StarHostCreate. */
typedef struct W03KoopaMdl_s {
    /* 0x00 */ s32 modelId;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 motNo;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float rotY;
    /* 0x2C */ s16 masuId; /* Koopa Star space */
    /* 0x30 */ HuVecF pos;
    /* 0x3C */ u8 unk3C[0x48 - 0x3C];
    /* 0x48 */ HuVecF cornerOfs;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s32 unk60;
} W03KOOPAMDL; /* size 0x64 */

/* Shop record written by W03ShopMasuHook (W03ShopTbl[2]). */
typedef struct W03Shop_s {
    /* 0x00 */ s32 modelId;
    /* 0x04 */ s32 shopNo;
    /* 0x08 */ s32 masuId;
} W03SHOP; /* size 0xC */

/* Per flagged-space record (MBMalloc list W03SpaceMdlTbl, W03SpaceMdlNum entries), built by W03NpcCreate. */
typedef struct W03SpaceMdl_s {
    /* 0x00 */ u8 unk00_0 : 1;
    /* 0x00 */ u8 unk00_1 : 2;
    /* 0x00 */ u8 unk00_3 : 1;
    /* 0x00 */ u8 flag10 : 1;
    /* 0x00 */ u8 unk00_5 : 3;
    /* 0x01 */ u8 unk01;
    /* 0x02 */ s16 mdl02;
    /* 0x04 */ s16 mdl04;
    /* 0x06 */ s16 mdl06;
    /* 0x08 */ s16 mdl08;
    /* 0x0A */ s16 mdl0A;
    /* 0x0C */ s16 masuId;
    /* 0x0E */ s16 masuId2;
    /* 0x10 */ s16 linkMasuId;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ float rotY;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ OMOBJ *unk38; /* MBSaiSNpcNumDispSet object */
} W03SPACEMDL; /* size 0x3C */

/* Movement grid cell and point, same layout as MP6 w04 W04GridCell/W04GridPoint (grid here is 17 x 17). */
typedef struct W03GridCell_s {
    /* 0x0 */ int distance; /* one-based route length, 0 = unreached */
    /* 0x4 */ float cost; /* route penalty, negative = blocked */
} W03GRIDCELL; /* size 0x8 */

typedef struct W03GridPoint_s {
    /* 0x0 */ int x;
    /* 0x4 */ int y;
} W03GridPoint; /* size 0x8 */

/* Branch guide object work (branch module copy, OMOBJ.work[0]), same as src/board/branch.c. */
typedef struct W03BranchGuideWork_s {
    /* 0x00 */ u8 killF : 1;
    /* 0x00 */ u8 playerNo : 3;
    /* 0x00 */ u8 linkNum : 3;
    /* 0x00 */ u8 flag : 1;
    /* 0x01 */ s8 choice;
    /* 0x02 */ s16 angle;
    /* 0x04 */ s16 mdlTemp;
    /* 0x06 */ s16 modelId[4];
} W03BRANCHGUIDEWORK;

/* Walk hook work (W03NpcMove locals). */
typedef struct W03WalkWork_s {
    /* 0x00 */ u8 flagA : 1;
    /* 0x00 */ u8 flagB : 1;
    /* 0x00 */ u8 flagC : 1;
    /* 0x00 */ u8 flagD : 1;
    /* 0x00 */ u8 flagE : 1;
    /* 0x02 */ s16 modelId;
    /* 0x04 */ u8 unk04[0x0C - 0x04];
    /* 0x0C */ s16 masuId;
    /* 0x0E */ s16 masuId2;
    /* 0x10 */ s16 linkMasuId;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ float rotY;
    /* 0x18 */ u8 unk18[0x20 - 0x18];
    /* 0x20 */ s32 kind;
    /* 0x24 */ s32 playerTbl[2];
    /* 0x2C */ s32 playerNum;
    /* 0x30 */ s32 coinNum;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ OMOBJ *npcObj;
} W03WALKWORK;

/* Star object shown and taken during an event (opening help, Koopa time event A, Sphinx event). */
typedef struct W03StarAnim_s {
    /* 0x00 */ s32 obj;
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ HuVecF rot;
    /* 0x1C */ HuVecF scale;
} W03STARANIM; /* size 0x28 */

typedef int (*W03BRANCHCOMHOOK)(int playerNo, int linkNum, s16 *linkTbl, BOOL flag);

typedef struct W03KoopaTimeEvt_s {
    /* 0x00 */ void (*func)(void);
    /* 0x04 */ s32 weight;
} W03KOOPATIMEEVT; /* size 0x8 */

/* Roaming creature record (3 of them), set up by W03CreatureCreate and stepped by W03CreatureUpdate / W03CreatureEarlyTurn. */
typedef struct W03Creature_s {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s16 modelId;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s16 masuId;
    /* 0x26 */ s16 timer;
    /* 0x28 */ s16 timerMax;
    /* 0x2A */ u8 unk2A[2];
    /* 0x2C */ s32 unk2C;
} W03CREATURE; /* size 0x30 */

typedef struct W03OverlapObj_s {
    /* 0x00 */ W03GridPoint cell; /* grid cell the object stands on */
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec vel;
    /* 0x20 */ u8 unk20[4];
    /* 0x24 */ float rotY;
    /* 0x28 */ s16 timer;
    /* 0x2C */ float speed;
    /* 0x30 */ s32 mode; /* 1: wander, 2: chase target */
    /* 0x34 */ s32 stepTimer; /* spawns a dust effect at 60 */
    /* 0x38 */ s32 wait; /* frames until the next target search */
    /* 0x3C */ s32 counter;
    /* 0x40 */ Vec home;
    /* 0x4C */ Vec target;
} W03OVERLAPOBJ; /* size 0x58 */

/* The same 0x58-byte slots as seen by the COM goal search (W03ComGoalSet). */
typedef struct W03ComObj_s {
    /* 0x00 */ W03GridPoint cell;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec goal;
    /* 0x20 */ u8 unk20[0x44 - 0x20];
    /* 0x44 */ s32 state;
    /* 0x48 */ s32 idle;
    /* 0x4C */ s32 coinNum;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 goalKind; /* 0: none, 1: coin, 2: fixed roamer */
} W03COMOBJ; /* size 0x58 */

typedef struct W03COIN_s {
    /* 0x00 */ s32 used;
    /* 0x04 */ s32 dispF;
    /* 0x08 */ s32 mdl;
    /* 0x0C */ s32 shadowMdl;
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ HuVecF rot;
    /* 0x28 */ HuVecF vel;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 kind; /* 0: coin object, 1: plain model */
} W03COIN; /* size 0x48 */

/* Koopa time event model and its position */
typedef struct W03KoopaEvt_s {
    /* 0x00 */ s32 mdlId; /* killed by W03KoopaKill */
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ s32 unk10[4];
} W03KOOPAEVT; /* size 0x20 */

/* Space id lists around the Koopa Star space; also holds the list sizes. */
typedef struct W03StarSpaces_s {
    /* 0x00 */ s16 listA[0x40];
    /* 0x80 */ s16 listB[0x10];
    /* 0xA0 */ s32 numA;
    /* 0xA4 */ s32 numB;
    /* 0xA8 */ s32 unkA8;
} W03STARSPACES; /* size 0xAC */

typedef struct W03HammerMdl_s {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 mdl;
    /* 0x08 */ s32 kind; /* 1 = normal, 2 = special */
    /* 0x0C */ s32 state; /* 0 = unused, 1/2 = open for the COM pick, 4 = taken */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 hole; /* place it popped up at */
    /* 0x1C */ s32 choice;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ HuVecF pos;
} W03HAMMERMDL; /* size 0x30 */

/* Hammer event COM state (the part W03HammerComUpdate touches). */
typedef struct W03HitWork_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ s32 dir; /* 1: down, 2: left, 3: right */
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 maxTime;
    /* 0x10 */ s32 wait; /* frames until the COM acts, 30 + random */
    /* 0x14 */ s32 xDir; /* -50, 0 or 50 */
    /* 0x18 */ s32 zDir; /* -50 or 0 */
    /* 0x1C */ float rotStart;
    /* 0x20 */ float rotDelta;
    /* 0x24 */ float rotTarget;
    /* 0x28 */ HuVecF pos;
    /* 0x34 */ s32 hitF; /* 1: aim at an open target, 0: pick one at random */
    /* 0x38 */ s32 rolledF; /* hitF was decided for this round */
} W03HITWORK;

/* screen position (MB3Dto2D result), padded to a Vec */
typedef struct W03ScreenPos_s {
    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ float pad;
} W03SCREENPOS;

/* Oasis event player slot in W03EventPlayerTbl (same memory as W03OVERLAPOBJ). */
typedef struct W03EventPlayer_s {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ Vec pos;
    /* 0x14 */ u8 unk14[0x30 - 0x14];
    /* 0x30 */ float rotY;
    /* 0x34 */ u8 unk34[2];
    /* 0x36 */ s16 motNo[2];
    /* 0x3C */ s32 sfx;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 state;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ s32 coinNum;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 unk54;
} W03EVENTPLAYER; /* size 0x58 */

s16 W03LightMdl; /* light model id */
W03SAVE *W03SaveWork; /* &GwSystem.boardWork */
W03WORK W03BoardWork;
W03SPACEMDL *W03SpaceMdlTbl; /* MBMalloc list of flagged spaces, freed by W03NpcKill */
s32 W03SpaceMdlNum;
s32 lbl_1_bss_21BC;
s32 lbl_1_bss_21B8;
s16 W03NpcEffectMdl[8]; /* effect model ids */
s32 W03NpcCost[2];
HuVecF W03HammerHolePos[2][3]; /* places the targets pop up at, per side */
W03HAMMERMDL W03HammerTargetTbl[2][3];
s32 W03HammerHoleUseF[2][3]; /* place taken by a target */
s32 lbl_1_bss_201C;
s32 W03SandMasuId[6];
int lbl_1_bss_1FFC[2];
W03STARSPACES W03StarSpaces;
W03SHOP W03ShopTbl[2];
W03KOOPAMDL W03StarHost;
W03KOOPAEVT W03KoopaMdl;
s16 lbl_1_bss_1EB0;
HuVecF W03OasisPos;
W03COIN W03CoinTbl[52];
W03OVERLAPOBJ W03RoamerTbl[2];
W03OVERLAPOBJ W03EventPlayerTbl[8];
s32 W03EventPlayerNo[8];
s32 W03EventPlayerNum;
s32 lbl_1_bss_BF0[32];
s32 lbl_1_bss_B70[32];
s32 lbl_1_bss_AF0[32];
s32 lbl_1_bss_A70[32];
W03CREATURE W03CreatureTbl[3];
s16 lbl_1_bss_9DC[2];
s32 lbl_1_bss_9D8;
s32 lbl_1_bss_9D0[2]; /* player slot ids, see fn_1_F448 */
s32 lbl_1_bss_9CC;
s32 W03StarHostItemMdl;
s32 lbl_1_bss_9C4;
s32 lbl_1_bss_9C0; /* not used */
W03GRIDCELL W03Grid[17][17]; /* movement grid, 17 x 17 */
s32 lbl_1_bss_B4;
s32 lbl_1_bss_B0;
W03KOOPATIMEEVT W03KoopaTimeEvtTbl[16]; /* NULL-terminated table for MBKoopaTimeEventHookSet */
OMOBJ *W03BranchGuideObj[8]; /* branch guide objects, per player */
W03BRANCHCOMHOOK W03BranchComHook; /* branch copy COM hook */
s32 lbl_1_bss_8;
ANIMDATA *W03NpcEffectAnim; /* killed by W03NpcKill */
OMOBJ *W03MainObj; /* main object (W03MainObjFunc) */

/* Shared tables, in address order. The tables of a single function are static in it. */
/* Two loops of positions around the board, high and at ground level; only W03PathTbl points to them. */
HuVecF W03PathHighPos[6] = {
    { 5000.0f, 2000.0f, -5000.0f },
    { -5000.0f, 2000.0f, -5000.0f },
    { -6000.0f, 2000.0f, -1000.0f },
    { -5000.0f, 1500.0f, 3000.0f },
    { 5000.0f, 1500.0f, 3000.0f },
    { 6000.0f, 2000.0f, -1000.0f },
};
HuVecF W03PathLowPos[11] = {
    { 2000.0f, 0.0f, 4000.0f },
    { -0.0f, 0.0f, 3000.0f },
    { -2000.0f, 0.0f, 4000.0f },
    { -5000.0f, 0.0f, 3000.0f },
    { -6500.0f, 0.0f, 0.0f },
    { -5000.0f, 0.0f, -5500.0f },
    { 0.0f, 0.0f, -5500.0f },
    { 1000.0f, 0.0f, -3500.0f },
    { 5000.0f, 0.0f, -5000.0f },
    { 6500.0f, 0.0f, 0.0f },
    { 5000.0f, 0.0f, 3000.0f },
};
/* Motion files of the Koopa time model, the Star host (party mode, normal mode), the kuribo and the hammer host. */
int W03KoopaMotTbl[7] = { 0x00110001, 0x00110004, 0x00110005, 0x00110006, 0x0011000B, 0x00110008, -1 };
int W03StarHostPartyMotTbl[9] = { 0x00140002, 0x00140004, 0x00140007, 0x00140010, 0x00140011, 0x00140013, 0x0014000B, 0x00140005, -1 };
int W03StarHostMotTbl[13] = { 0x00130014, 0x00130015, 0x00130017, 0x00130017, 0x00130018, 0x00130019, 0x00130011, 0x00130010, 0x0013000E, 0x0013000F, 0x00130012, 0x00130013, -1 };
int W03KuriboMotTbl[3] = { 0x00160014, 0x00160016, -1 };
int W03HammerHostMotTbl[5] = { 0x00F3001F, 0x00F30020, 0x00F30021, 0x00F30022, -1 };
/* Objects of the board model that other models hang on. */
char *W03BridgeHookTbl[2] = { "bridge_h1", "bridge_h2" };
char *W03KuriboHookTbl[2] = { "kuribo_h1", "kuribo_h2" };
char *W03OasisHookTbl[2] = { "oasis_h2", "oasis_h3" };
char *W03SandHookTbl[2] = { "q_sand_h1", "q_sand_h2" };
int W03NpcSpeakerTbl[2] = { 9, 10 }; /* window speaker of the ride NPC, by kind */
int W03NpcCostTbl[2] = { 5, 5 }; /* price of a ride, by kind */
/* Places of the two riders around the NPC's hook. */
float W03NpcRiderOfs[2][2] = {
    { 100.0f * -0.6f, 100.0f * 0.6f },
    { 100.0f * 0.6f, 100.0f * -0.6f },
};
/* The eight neighbours of a grid cell. */
W03GridPoint W03GridDirTbl[8] = {
    { -1, -1 },
    { 0, -1 },
    { 1, -1 },
    { 1, 0 },
    { 1, 1 },
    { 0, 1 },
    { -1, 1 },
    { -1, 0 },
};
HuVecF W03CameraOfs = { 0.0f, 100.0f, 0.0f }; /* camera offset */
/* Not used by any function. */
typedef struct W03PathTbl_s {
    /* 0x00 */ HuVecF *highTbl;
    /* 0x04 */ HuVecF *lowTbl;
    /* 0x08 */ int highNum;
    /* 0x0C */ int lowNum;
} W03PATHTBL; /* size 0x10 */
W03PATHTBL W03PathTbl = { W03PathHighPos, W03PathLowPos, 6, 11 };
char *W03SanboHookTbl[3] = { "sanbo_h1", "sanbo_h2", "sanbo_h3" };

/* Function prototypes in address order. */
void ObjectSetup(void); /* 0xA0  */
void W03Create(void); /* 0xD4  */
void W03Kill(void); /* 0x790  */
void W03MainObjFunc(OMOBJ *obj); /* 0x888  */
void W03LightSet(void); /* 0xE1C  */
void W03LightReset(void); /* 0xEDC MBLightHookSet reset */
void W03EarlyTurnHook(int playerNo); /* 0xEE0  */
int W03HatenaHook(int playerNo, s16 masuId); /* 0x10B4  */
int W03StubRet0(void); /* 0x117C returns 0, unreferenced */
int W03WalkPreHook(int playerNo, s16 masuId); /* 0x1184  */
int W03WalkPostHook(int playerNo, s16 masuId); /* 0x1494  */
void W03LateTurnHook(void); /* 0x15F4  */
int W03PathCheckHook(s16 id, u32 mAttr, s16 *linkTbl, BOOL endF); /* 0x1684  */
void W03ScrollCapsuleHook(BOOL enable); /* 0x168C  */
int W03CapsuleSelectComGet(int playerNo); /* 0x1800  */
void W03KoopaTimeInit(void); /* 0x194C  */
int fn_1_1A58(int playerNo, int linkNum, s16 *linkTbl); /* 0x1A58  */
int W03ComBranchChooseParty(int playerNo, int linkNum, s16 *linkTbl); /* 0x1B7C MBBranchComChoiceHook in party mode */
int W03ComBranchChoose(int playerNo, int linkNum, s16 *linkTbl); /* 0x1CD8  */
void W03OpeningHelpParty(void); /* 0x1ED8  */
void W03OpeningHelp(void); /* 0x23A4  */
void fn_1_35F0(void); /* 0x35F0 empty */
void W03OpeningStarHook(void); /* 0x35F4  */
void fn_1_38DC(void); /* 0x38DC empty */
void fn_1_38E0(void); /* 0x38E0 empty */
void fn_1_38E4(void); /* 0x38E4 empty */
void W03ShopMasuHook(int modelId, int shopNo, int masuId); /* 0x38E8  */
void W03NpcCreate(void); /* 0x3928  */
int W03NpcEvent(int playerNo, s16 masuId, int mode); /* 0x3EA8  */
void W03NpcRide(W03WALKWORK *work, int spaceNum); /* 0x4900  */
void W03NpcMove(W03WALKWORK *work, s16 masuId, s16 toMasu); /* 0x5A7C  */
void W03NpcIdleMain(void); /* 0x6858  */
void fn_1_6E24(void); /* 0x6E24  */
void fn_1_6F84(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix); /* 0x6F84  */
void W03NpcKill(void); /* 0x7324  */
int W03StarSpaceDistGet(int playerNo, s16 masuId); /* 0x73C4  */
s16 fn_1_74F8(s16 masuId); /* 0x74F8 pick the next Star candidate space */
s16 W03MasuAdvance(s16 masuId, int num); /* 0x776C  */
s16 W03MasuNextGet(int playerNo, s16 masuId); /* 0x77D0  */
void W03VecLerp(Vec *from, Vec *to, Vec *out, float t); /* 0x7844 out = from + (to - from) * t */
void fn_1_78A8(W03WALKWORK *work, float rot); /* 0x78A8 place walking players around a model node */
void W03BridgeCreate(void); /* 0x7A10  */
void fn_1_7C38(void); /* 0x7C38  */
void W03BridgeKill(void); /* 0x8128  */
void W03SandCreate(void); /* 0x826C  */
void W03SandEvent(int playerNo, s16 masuId); /* 0x84C4  */
void W03SandKill(void); /* 0x9DB4 kills work models at 0x20, 0x38 */
void W03HammerCreate(void); /* 0x9E70  */
void W03HammerEvent(int playerNo, s16 masuId); /* 0xA16C  */
void W03HammerKill(void); /* 0xCD58  */
void W03HammerTargetUpdate(int side, float f); /* 0xCFE0  */
int W03HammerHitCheck(int side, int playerNo, int choice); /* 0xDEEC */
void W03HammerComUpdate(int playerNo, W03HAMMERMDL *hammer, W03HITWORK *work); /* 0xE310 */
void W03CreatureCreate(void); /* 0xE580  */
void W03CreatureUpdate(void); /* 0xE800  */
void W03CreatureKill(void); /* 0xF210 kills work model at 0x4 */
void W03CreatureEarlyTurn(int playerNo); /* 0xF280  */
void W03CreatureHide(void); /* 0xF38C roaming creature late-turn step */
void fn_1_F448(int playerNo, s16 masuId); /* 0xF448  */
void fn_1_F490(int a, s16 b); /* 0xF490  */
void W03OasisCreate(void); /* 0xF5B0  */
void W03OasisEvent(int playerNo, s16 masuId); /* 0xF8DC  */
void W03OasisKill(void); /* 0x11470 kills models at work 0x40, 0x48 */
void W03OasisPlayerUpdate(int idx, int playerNo); /* 0x11554  */
void W03OverlapResolve(int arg); /* 0x11D78  */
int W03OverlapPass(int arg); /* 0x11DC4  */
void W03CoinCreate(void); /* 0x12084  */
void W03CoinUpdate(void); /* 0x12200 oasis event helper */
void W03CoinKill(void); /* 0x12924  */
void W03CoinDrop(int kind); /* 0x129BC oasis event helper */
int W03CoinFadeStart(void); /* 0x12C7C oasis event helper */
void fn_1_12CFC(int idx); /* 0x12CFC oasis event helper */
void W03RoamerUpdate(int a); /* 0x12F64  */
void W03RoamerStkGet(W03OVERLAPOBJ *obj, float *out); /* 0x13C98 roamer helper */
void W03RoamerTargetSet(W03OVERLAPOBJ *obj); /* 0x13D78 roamer helper */
void W03RoamerOverlapResolve(void); /* 0x13F44 roamer helper */
void W03GridStkGet(int idx, int playerNo, float *out); /* 0x14130  */
void W03ComGoalStkGet(W03COMOBJ *obj, float *out); /* 0x1442C grid helper */
void W03ComGoalSet(W03COMOBJ *obj); /* 0x14520 grid helper */
void W03DustCreate(void); /* 0x146BC  */
void W03DustUpdate(void); /* 0x147F8 oasis event helper */
void W03DustKill(void); /* 0x149D4 kills models at work 0x4C, 0xCC */
void W03DustSet(HuVecF *pos, float scale, int kind); /* 0x14A90 */
void W03SphinxCreate(void); /* 0x14D98  */
void W03SphinxEvent(int playerNo, s16 masuId); /* 0x150E0  */
void W03SphinxKill(void); /* 0x168E0 kills work models 0x1C4, 0x1C8, 0x20C */
void W03CoinShare(void); /* 0x169E8  */
void W03SphinxReveal(void); /* 0x16A80 Sphinx event helper */
void W03SphinxTurnReset(void); /* 0x16E8C Sphinx event helper */
void W03PreTurnHook(void); /* 0x17220  */
void W03KoopaCreate(void); /* 0x17C00  */
void W03KoopaTimeStarEvent(void); /* 0x17C80 Koopa time event A */
void W03KoopaTimeStormEvent(void); /* 0x19BB8  */
void W03KoopaKill(void); /* 0x1AE2C kills the Koopa model */
void W03StarHostCreate(void); /* 0x1AE5C  */
void W03StarHostKill(void); /* 0x1B05C kills the Star host and its item model */
void W03StarOrderInit(void); /* 0x1B0E8  */
void W03StarHostPlace(void); /* 0x1B22C  */
void W03StarHostReset(void); /* 0x1B4C4 Koopa model reset: hide at the origin */
void fn_1_1B560(W03WALKWORK *work, s16 masuId); /* 0x1B560 NPC hop to the Koopa Star space */
void fn_1_1B9A0(void); /* 0x1B9A0 Koopa Star space intro sequence */
void fn_1_1BC24(void); /* 0x1BC24 Koopa Star space finale sequence */
void W03KuriboMotShift(void); /* 0x1C12C  */
void W03KuriboUpdate(void); /* 0x1C18C  */
void W03GridInit(void); /* 0x1C220  */
void W03GridDistFill(W03GridPoint *start); /* 0x1C3C0  */
BOOL W03GridGoalPick(W03GridPoint *goal); /* 0x1C5F0  */
void W03GridRoutePlan(W03GridPoint *start, W03GridPoint *goal, W03GridPoint *next); /* 0x1C800  */
void W03GridCostSet(int playerNo);
void W03SandEffectA(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix); /* 0x1D088  */
void W03SandEffectB(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix); /* 0x1D444  */
void W03StormEffect(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix); /* 0x1D800 */
void W03BranchInit(void); /* 0x1DBDC  */
void W03BranchGuideCreate(int playerNo, int masuId, s16 *linkTbl, int linkNum, s16 choiceStart); /* 0x1DC2C branch module copy of BranchGuideCreate */
int W03BranchValidLinkNumGet(s16 masuId, s16 *linkTbl); /* 0x1DF70  */
int W03BranchValidLinkToNumGet(s16 masuId, s16 *linkTbl, s16 toId); /* 0x1E034  */
int W03BranchLinkSrcGet(s16 masuId, s16 *linkTbl); /* 0x1E114 branch module copy of GetLinkSrc */
void W03BranchGuideUpdate(OMOBJ *obj); /* 0x1E1AC branch module copy of BranchGuideUpdate */
void W03BranchGuideKill(int playerNo); /* 0x1E380  */
void W03BranchGuideChoiceSet(int playerNo, int choice); /* 0x1E3FC branch guide choice */
BOOL W03BranchMain(int playerNo, s16 *masuId, BOOL debugF); /* 0x1E44C branch module copy of BranchMain */
BOOL W03BranchEvent(int playerNo, s16 *masuId); /* 0x1EF84 BranchMain(playerNo, masuId, FALSE) */
int W03BranchComChoiceGet(int playerNo, int linkNum, s16 *linkTbl, BOOL flag); /* 0x1EFB8  */
void W03BranchComChoiceHookSet(W03BRANCHCOMHOOK hook); /* 0x1F18C stores the COM hook */
int W03BranchComChoiceHook(int playerNo, int linkNum, s16 *linkTbl); /* 0x1F19C  */

extern void MBStarObjDispFlagSet(int objNo, BOOL dispF);
extern void MBStarObjDispSet(int objNo, BOOL dispF);
extern void MBStarObjKill(int objNo);
extern void MBStarObjPosSet(int objNo, float x, float y, float z);
extern void MBStarObjRotSetV(int objNo, const HuVecF *rot);
extern void MBStarObjScaleSetV(int objNo, const HuVecF *scale);
extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
void MBPlayerPosFix(int playerNo, int masuId, BOOL resetF);
extern void MBPlayerMotionStartEndSet(int playerNo, float start, float end);
extern void MBPlayerMotionTimeSet(int playerNo, float time);
extern float MBPlayerMotionMaxTimeGet(int playerNo);
extern void MBWipeWhiteFadeIn(void);
extern void MBWipeWhiteFadeInTime(int time);
extern BOOL MBPlayerMoveFlagCheck2(int playerNo);
#define W03COMF(p) ((u8)((((u8 *)&GwPlayer[p])[0x00] >> 5) & 1))
void MBPlayerRotSetV(int playerNo, HuVecF *rot);
void MBStarGetTeamExec(int grp);

static inline void *W03HookDataGet(int modelId)
{
    return Hu3DData[modelId].hookData;
}

static inline s16 MBPlayerMasuIdGet(int playerNo)
{
    return W03PLAYER_MASU(playerNo);
}

static inline int MBPlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

static inline void W03CoinTake(int grp)
{
    MBCoinAddExec(1, grp, -1, 0, TRUE, FALSE, FALSE, TRUE, 1, 1);
}

static inline int W03StarDistGet(int playerNo, s16 masuId)
{
    int i;
    int end;
    int best = 9999;
    int grp;
    s16 grpMasu;
    int team;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        team = (*((u8 *)GwPlayer + playerNo * 0x110 + 0xE) >> 5) & 3;
        if (i == team) {
            continue;
        }
        grp = MBPlayerGrpPlayerGet(i);
        if (MBPlayerStarGet(grp) != 0 && (lbl_1_bss_21BC & (1 << grp)) == 0) {
            grpMasu = W03PLAYER_MASU(grp);
            end = MBMasuIdSearchEnd(masuId, grpMasu, 1, 1);
            if (best > end) {
                best = end;
            }
        }
    }
    if (W03StarHost.unk58 != 0) {
        end = MBMasuIdSearchEnd(masuId, W03StarHost.masuId, 1, 1);
        if (best > end) {
            best = end;
        }
    }
    return best;
}

static inline void W03CoinAdd(int grp, int coinNum)
{
    MBCoinAddExec(1, grp, coinNum, 1, 1, 1, 0, 1, 1, 1);
}

static inline s16 W03CoinDispCreate(int playerNo, int coinNum)
{
    return MBCoinDispPlayerCreate(0, playerNo, coinNum, 1, 1);
}

static inline s16 W03CoinDisp(int playerNo, int coinNum)
{
    return W03CoinDispCreate(playerNo, coinNum);
}

/* Stick input for a roaming object steering at its target. */
static inline void W03CoinSpawn(HuVecF *pos)
{
    int j;
    W03COIN *coin;
    float angle;
    float radius;

    coin = W03CoinTbl;
    for (j = 0; j < 52; j++, coin++) {
        if (coin->used == 0 && coin->kind == 0) {
            break;
        }
    }
    if (j < 52) {
        coin->used = 1;
        coin->unk38 = 1;
        angle = 360.0f * W03RANDF();
        radius = 200.0f + 200.0f * W03RANDF();
        coin->pos = *pos;
        coin->vel.x = radius * MBCosDeg(angle);
        coin->vel.y = 1200.0f + 400.0f * W03RANDF();
        coin->vel.z = radius * MBSinDeg(angle);
        coin->rot.x = coin->rot.z = 0.0f;
        coin->rot.y = MBRandMod(360);
        coin->unk34 = -1;
        coin->unk40 = 0;
        coin->unk3C = 0;
        MBCoinMdlDispSet(coin->mdl, TRUE);
        MBModelDispSet(coin->shadowMdl, TRUE);
    }
}

static inline int W03GrpGet(int playerNo)
{
    return (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3;
}

static inline void W03CoinGain(int grp, int coinNum)
{
    MBCoinAddExec(0, grp, coinNum, 1, 1, 0, 1, 1, 1, 1);
}

static inline void W03CoinOne(int grp)
{
    MBCoinAddExec(1, grp, 1, 1, 1, 0, 0, 1, 1, 1);
}

static inline BOOL W03MoveEndCheck(int playerNo)
{
    return MBPlayerWorkGet(playerNo)->moveEndF == TRUE;
}

void ObjectSetup(void)
{
    MBObjectSetup(2, W03Create, W03Kill);
}

void W03Create(void)
{
    static int sanboMotTbl[2] = { 0x00F30034, -1 };
    static HuVecF openingRot = { -34.3f, 0.0f, 0.0f };
    static HuVecF openingPos = { 0.0f, 964.5f, -45.27f };
    static float openingZoom = 15448.0f;
    static HuVecF mapViewRot = { 331.1f, 0.0f, 0.0f };
    static HuVecF mapViewPos = { -70.5f, 499.34f, 224.63f };
    static float mapViewZoom = 15886.0f;
    static HuVecF koopaTimePos = { 331.1f, 0.0f, 0.0f };
    static HuVecF koopaTimeRot = { 0.0f, 1000.0f, 0.0f };
    static float koopaTimeZoom = 10219.0f;
    s32 i;
    int mainMdl;
    s16 mdl29;
    s16 mdl28;
    s32 unk8;
    volatile s32 unk8v;
    int partyA;
    int partyB;
    int partyC;
    int partyD;
    int partyE;
    int partyF;

    unk8 = ((u8 *)&GwSystem)[8] & 0x1F;
    unk8v = unk8;
    HuAudSndGrpSetSet(0x19);
    W03BranchInit();
    W03SaveWork = (W03SAVE *)GwSystem.boardWork;
    partyA = GwSystem.partyF;
    if (partyA == 0) {
        MBMasuInit(0xF3003C);
    } else {
        MBMasuInit(0xF30000);
    }
    partyB = GwSystem.partyF;
    if (partyB == 0) {
        W03LightMdl = MBModelCreate(0xF3003E, NULL, FALSE);
    } else {
        W03LightMdl = MBModelCreate(0xF30003, NULL, FALSE);
    }
    MBModelPosSet(W03LightMdl, 0.0f, 0.0f, 0.0f);
    mdl29 = W03LightMdl;
    MBModelAttrSet(mdl29, 0x40000001);
    MBModelCullRadiusSet(W03LightMdl, -1.0f);
    MBMotionSpeedSet(W03LightMdl, 1.0f);
    MBMotionTimeSet(W03LightMdl, 0.0f);
    mdl28 = W03LightMdl;
    MBModelAttrSet(mdl28, 0x40000001);
    MBShopMasuHookInit(0xF30005, W03ShopMasuHook);
    MBShopBackObjCreate(0xF30006, -1, -1, TRUE);
    MBScrollInit(0xF30001);
    MBLightHookSet(W03LightSet, W03LightReset);
    partyC = GwSystem.partyF;
    if (partyC == 0) {
        mainMdl = MBModelCreate(0xF3003D, NULL, FALSE);
        W03BoardWork.mainMdl = mainMdl;
    } else {
        mainMdl = MBModelCreate(0xF30004, NULL, FALSE);
        W03BoardWork.mainMdl = mainMdl;
    }
    Hu3DMotionCalc(MBModelIDGet((s16)W03BoardWork.mainMdl));
    if (MBSaveNewF != 0) {
        memset(W03SaveWork, 0, sizeof(W03SAVE));
        W03StarOrderInit();
        W03SaveWork->unk0C = -1;
        W03SaveWork->unk10 = -1;
        W03SaveWork->unk14 = -1;
        W03SaveWork->unk18 = 0;
        W03SaveWork->unk1C = 0;
        W03SaveWork->flag01 = 0;
        if (_CheckFlag(0x20001)) {
            partyD = GwSystem.partyF;
            if (partyD == 0) {
                W03SaveWork->flag01 = 1;
            } else {
                W03SaveWork->flag01 = 0;
            }
        }
    }
    W03StarHostCreate();
    if (W03SaveWork->flag01 >= 1) {
        W03StarHostPlace();
    }
    W03BridgeCreate();
    W03NpcCreate();
    W03SphinxCreate();
    W03SandCreate();
    W03HammerCreate();
    W03CreatureCreate();
    W03OasisCreate();
    W03BoardWork.sanboMdl = (s16)MBModelCreate(0xF30033, sanboMotTbl, FALSE);
    MBMotionSet((s16)W03BoardWork.sanboMdl, 1, 0x40000001);
    MBMotionTimeSet((s16)W03BoardWork.sanboMdl, 0.0f);
    MBMotionSpeedSet((s16)W03BoardWork.sanboMdl, 1.0f);
    for (i = 0; i < 3; i++) {
        MBModelHookSet((s16)W03BoardWork.mainMdl, W03SanboHookTbl[i], (s16)W03BoardWork.sanboMdl);
    }
    W03BoardWork.kuriboMdl = (s16)MBModelCreate(0x160013, W03KuriboMotTbl, FALSE);
    MBMotionSet((s16)W03BoardWork.kuriboMdl, 1, 0x40000001);
    for (i = 0; i < 2; i++) {
        MBModelHookSet((s16)W03BoardWork.mainMdl, W03KuriboHookTbl[i], (s16)W03BoardWork.kuriboMdl);
    }
    lbl_1_bss_9C4 = 0;
    MBCapsuleColCreate(0xF30002);
    HuDataDirClose(0xF30000);
    MBMasuWalkPreHookSet((MASUEVENTHOOK)W03WalkPreHook);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)W03WalkPostHook);
    MBPlayerLateTurnHookSet((MBHOOK)W03LateTurnHook);
    MBMasuHatenaHookSet((MASUEVENTHOOK)W03HatenaHook);
    W03KoopaTimeInit();
    MBMasuPathCheckHookSet(W03PathCheckHook);
    W03MainObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, W03MainObjFunc);
    MBOpeningViewSet(&openingRot, &openingPos, openingZoom);
    MBMapViewCameraSet(&mapViewRot, &mapViewPos, mapViewZoom);
    MBKoopaTimeCameraSet(&koopaTimeRot, &koopaTimePos, koopaTimeZoom);
    partyE = GwSystem.partyF;
    if (partyE == 0) {
        MBOpeningHelpHookSet(W03OpeningHelp);
        MBOpeningStarHookSet(W03OpeningStarHook);
    } else {
        MBOpeningHelpHookSet(W03OpeningHelpParty);
    }
    partyF = GwSystem.partyF;
    if (partyF == 0) {
        MBBranchComChoiceHookSet(W03ComBranchChoose);
    } else {
        MBBranchComChoiceHookSet(W03ComBranchChooseParty);
    }
    W03BranchComChoiceHookSet((W03BRANCHCOMHOOK)W03BranchComChoiceHook);
    MBPlayerEarlyTurnHookSet((MBHOOK)W03EarlyTurnHook);
    MBCapsuleSelectComGetHookSet((void (*)(void))W03CapsuleSelectComGet);
    MBScrollCapsuleHookSet(W03ScrollCapsuleHook);
    W03GridInit();
}

void W03Kill(void)
{
    if (W03LightMdl >= 0) {
        MBModelKill(W03LightMdl);
        W03LightMdl = -1;
    }
    if (W03BoardWork.mainMdl != -1) {
        MBModelKill(W03BoardWork.mainMdl);
    }
    W03BridgeKill();
    if (W03BoardWork.sanboMdl != -1) {
        MBModelKill(W03BoardWork.sanboMdl);
    }
    if (W03BoardWork.kuriboMdl != -1) {
        MBModelKill(W03BoardWork.kuriboMdl);
    }
    W03NpcKill();
    W03SandKill();
    W03HammerKill();
    W03CreatureKill();
    W03OasisKill();
    W03SphinxKill();
    W03StarHostKill();
    W03MainObj = NULL;
}

/* Per-frame update of the Koopa event model (slide in/out by cornerOfs, then turn), then the creatures and the kuribo. */
void W03MainObjFunc(OMOBJ *obj)
{
    HuVecF pos;
    float rotY;

    if (W03StarHost.unk58 != 0) {
        if (W03StarHost.unk5C != 0) {
            if (W03StarHost.unk1C <= 1.0f) {
                W03StarHost.unk1C = W03StarHost.unk10 / 15.0f;
                pos.x = W03StarHost.pos.x + W03StarHost.cornerOfs.x * W03StarHost.unk1C;
                pos.y = W03StarHost.pos.y + W03StarHost.cornerOfs.y * W03StarHost.unk1C;
                pos.z = W03StarHost.pos.z + W03StarHost.cornerOfs.z * W03StarHost.unk1C;
                MBModelPosSetV(W03StarHost.modelId, &pos);
                W03StarHost.unk10++;
            } else if (W03StarHost.unk20 <= 1.0f) {
                W03StarHost.unk20 = W03StarHost.unk14 / 10.0f;
                rotY = MBAngleEaseOut(W03StarHost.rotY, 0.0f, W03StarHost.unk20);
                MBModelRotSet(W03StarHost.modelId, 0.0f, rotY, 0.0f);
                W03StarHost.unk14++;
                if (W03StarHost.unk14 >= 10.0f) {
                    MBMotionShiftSet(W03StarHost.modelId, 1, 0.0f, 4.0f, 0x40000001);
                }
            }
        } else if (W03StarHost.unk60 != 0) {
            if (W03StarHost.unk1C >= 0.0f) {
                W03StarHost.unk1C = W03StarHost.unk10 / 15.0f;
                pos.x = W03StarHost.pos.x + W03StarHost.cornerOfs.x * W03StarHost.unk1C;
                pos.y = W03StarHost.pos.y + W03StarHost.cornerOfs.y * W03StarHost.unk1C;
                pos.z = W03StarHost.pos.z + W03StarHost.cornerOfs.z * W03StarHost.unk1C;
                MBModelPosSetV(W03StarHost.modelId, &pos);
                W03StarHost.unk10--;
            } else if (W03StarHost.unk20 <= 1.0f) {
                W03StarHost.unk20 = W03StarHost.unk14 / 10.0f;
                rotY = MBAngleEaseOut(W03StarHost.rotY, 0.0f, W03StarHost.unk20);
                MBModelRotSet(W03StarHost.modelId, 0.0f, rotY, 0.0f);
                W03StarHost.unk14++;
                if (W03StarHost.unk14 >= 10.0f) {
                    MBMotionShiftSet(W03StarHost.modelId, 1, 0.0f, 4.0f, 0x40000001);
                }
            }
        }
    }
    W03CreatureUpdate();
    W03KuriboUpdate();
}

/* MBLightHookSet set: static light on the board model; party mode gives every player 5 extra Stars on a new game. */
void W03LightSet(void)
{
    int i;
    int stars;
    int partyF;

    Hu3DModelLightInfoSet(MBModelIDGet(W03LightMdl), 1);
    if (MBSaveNewF != 0) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            partyF = GwSystem.partyF;
            if (partyF != 0) {
                stars = MBPlayerGrpStarGet(i);
                stars += 5;
                MBPlayerGrpStarSet(i, stars);
            }
        }
    }
    MBPreTurnHookSet(W03PreTurnHook);
}

void W03LightReset(void)
{
}

void W03EarlyTurnHook(int playerNo)
{
    W03SPACEMDL *space;
    int i;
    int last5;
    int partyF;
    int partyF2;

    W03CreatureEarlyTurn(playerNo);
    last5 = GwSystem.last5Effect;
    if (last5 == 6) {
        space = W03SpaceMdlTbl;
        for (i = 0; i < W03SpaceMdlNum; i++, space++) {
            MBModelDispSet(space->mdl06, FALSE);
            MBModelDispSet(space->mdl08, TRUE);
        }
        for (i = 0; i < 2; i++) {
            W03NpcCost[i] = W03NpcCostTbl[i];
        }
        W03SaveWork->unk18 = 1;
    }
    if (W03SaveWork->flag01 >= 1) {
        MBModelDispSet(W03StarHost.modelId, TRUE);
        partyF = GwSystem.partyF;
        if (partyF == 0) {
            MBModelDispSet(W03StarHostItemMdl, TRUE);
            MBModelHookSet(W03StarHost.modelId, "itemhook_R", W03StarHostItemMdl);
        }
    }
    partyF2 = GwSystem.partyF;
    if (partyF2 == 0) {
        MBMotionTimeSet(W03BoardWork.mdl20C, MBMotionMaxTimeGet(W03BoardWork.mdl20C));
        MBMotionSpeedSet(W03BoardWork.mdl20C, 0.0f);
    }
}

/* Dispatch the special space events by flag. */
int W03HatenaHook(int playerNo, s16 masuId)
{
    u32 flag = MBMasuFlagGet(masuId);

    if ((flag & 0x7000) && MBMasuTypeGet(masuId) == 3) {
        W03SandEvent(playerNo, masuId);
    } else if (flag & 0x20) {
        W03HammerEvent(playerNo, masuId);
    } else if (flag & 0x10) {
        W03OasisEvent(playerNo, masuId);
    } else if (flag & 0x40) {
        W03SphinxEvent(playerNo, masuId);
    }
    return TRUE;
}

int W03StubRet0(void)
{
    return 0;
}

int W03WalkPreHook(int playerNo, s16 masuId)
{
    int curMasu = W03PLAYER_MASU(playerNo);
    int other;
    if (W03StarHost.unk58 != 0 && MBPlayerMoveFlagTeamCheck(playerNo)) {
        if (masuId == W03StarHost.masuId) {
            if (W03StarHost.unk5C == 0) {
                W03StarHost.unk5C = 1;
                W03StarHost.unk60 = 0;
                W03StarHost.unk14 = 0;
                W03StarHost.unk1C = 0.0f;
                W03StarHost.unk20 = 0.0f;
                W03StarHost.rotY = 180.0 * (atan2(W03StarHost.cornerOfs.x, W03StarHost.cornerOfs.z) / 3.141592653589793);
                MBModelRotSet(W03StarHost.modelId, 0.0f, W03StarHost.rotY, 0.0f);
                MBMotionSet(W03StarHost.modelId, 2, 0x40000001);
            }
        } else {
            other = MBPlayerOtherGet(playerNo);
            if (other >= 0) {
                curMasu = lbl_1_bss_1EB0;
            } else {
                curMasu = W03PLAYER_MASU(playerNo);
            }
            if ((s16)curMasu == W03StarHost.masuId && W03StarHost.unk5C != 0 && W03StarHost.unk60 == 0) {
                W03StarHost.unk5C = 0;
                W03StarHost.unk60 = 1;
                W03StarHost.unk14 = 0;
                W03StarHost.unk1C = 0.0f;
                W03StarHost.unk20 = 0.0f;
                W03StarHost.rotY -= 180.0f;
                MBModelRotSet(W03StarHost.modelId, 0.0f, W03StarHost.rotY, 0.0f);
                MBMotionSet(W03StarHost.modelId, 2, 0x40000001);
            }
        }
    }
    fn_1_F448(playerNo, masuId);
    return 0;
}

int W03WalkPostHook(int playerNo, s16 masuId)
{
    MASU *masu = MBMasuGet(masuId);
    u32 flag = MBMasuFlagGet(masuId);
    int partyF;

    if (MBPlayerMoveFlagCheck2(playerNo)) {
        lbl_1_bss_1EB0 = masuId;
    }
    if (flag & 4) {
        if (!MBPlayerMoveFlagTeamCheck(playerNo)) {
            return FALSE;
        }
        return W03NpcEvent(playerNo, masuId, 0);
    }
    if (flag & 3) {
        if (!MBPlayerMoveFlagTeamCheck(playerNo)) {
            return FALSE;
        }
        return W03NpcEvent(playerNo, masuId, MBMasuEventValueGet(flag, 3));
    }
    if (flag & 0xC0000) {
        W03KuriboMotShift();
    }
    if (flag & 0x180) {
        MBPlayerPosFixSnapSet(playerNo, TRUE);
    } else {
        MBPlayerPosFixSnapSet(playerNo, FALSE);
    }
    partyF = GwSystem.partyF;
    if (partyF == 0 && (flag & 0x40)) {
        W03SphinxEvent(playerNo, masuId);
    }
    return FALSE;
}

void W03LateTurnHook(void)
{
    int i;

    if (lbl_1_bss_8 != 0) {
        MBModelDispSet(W03BoardWork.mdl1A8[0], FALSE);
        lbl_1_bss_8 = 0;
        for (i = 0; i < MBPlayerNum; i++) {
            MBPlayerDispSet(i, TRUE);
        }
    }
    W03CreatureHide();
}

int W03PathCheckHook(s16 id, u32 mAttr, s16 *linkTbl, BOOL endF)
{
    return -1;
}

void W03ScrollCapsuleHook(BOOL enable)
{
    W03SPACEMDL *space = W03SpaceMdlTbl;
    int i;
    int partyF;
    int partyF2;

    if (enable) {
        if (W03StarHost.unk58 != 0) {
            partyF = GwSystem.partyF;
            if (partyF == 0) {
                MBMapViewSprAdd(5, W03StarHost.masuId);
            } else {
                MBMapViewSprAdd(4, W03StarHost.masuId);
            }
        }
        for (i = 0; i < W03SpaceMdlNum; i++, space++) {
            MBMapViewSprAdd(6, space->masuId);
            if (space->unk00_3) {
                MBSaiSNpcNumDispSet(space->unk38, 0);
                MBModelDispSet(space->mdl02, FALSE);
            }
        }
    } else {
        for (i = 0; i < W03SpaceMdlNum; i++, space++) {
            if (space->unk00_3) {
                MBModelDispSet(space->mdl02, TRUE);
                partyF2 = GwSystem.partyF;
                if (partyF2 == 0) {
                    MBBonusBlockDispSet(0);
                }
            }
        }
    }
}

int W03CapsuleSelectComGet(int playerNo)
{
    static int capsuleTbl[4] = { 7, 9, 11, 13 }; /* unused */
    int i;
    W03SPACEMDL *space;
    int found;
    int end;
    s16 masuId;
    int foundOther;
    int grp;
    int result;
    s16 spaceMasu;

    result = 0;
    masuId = W03PLAYER_MASU(playerNo);
    space = W03SpaceMdlTbl;
    found = FALSE;
    for (i = 0; i < W03SpaceMdlNum; i++, space++) {
        spaceMasu = space->masuId;
        end = MBMasuIdSearchEnd(spaceMasu, masuId, 1, 1);
        if (!found && end <= 10) {
            found = TRUE;
            break;
        }
    }
    if (!found) {
        return 0;
    }
    foundOther = FALSE;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        grp = MBPlayerGrpPlayerGet(i);
        if (playerNo == grp) {
            continue;
        }
        masuId = W03PLAYER_MASU(grp);
        end = MBMasuIdSearchEnd(masuId, spaceMasu, 1, 1);
        if (!foundOther && end <= 10) {
            foundOther = TRUE;
        }
    }
    if (found && foundOther) {
        result |= 8;
    }
}

/* Installs the Koopa time event table: the second event only in party mode before the first Star. */
void W03KoopaTimeInit(void)
{
    int i = 0;
    int partyF;

    W03KoopaTimeEvtTbl[i].func = W03KoopaTimeStormEvent;
    W03KoopaTimeEvtTbl[i].weight = 100;
    i++;
    partyF = GwSystem.partyF;
    if (partyF != 0 && W03SaveWork->flag01 == 0) {
        W03KoopaTimeEvtTbl[i].func = W03KoopaTimeStarEvent;
        W03KoopaTimeEvtTbl[i].weight = 300;
        i++;
    }
    W03KoopaTimeEvtTbl[i].func = NULL;
    W03KoopaTimeEvtTbl[i].weight = 0;
    MBKoopaTimeEventHookSet(W03KoopaTimeEvtTbl);
}

int fn_1_1A58(int playerNo, int linkNum, s16 *linkTbl)
{
    int i;
    s16 choice;
    u32 flag;
    s16 masuId;
    int dist;
    s16 other;
    int best;

    best = 9999;
    choice = -1;
    for (i = 0; i < linkNum; i++) {
        flag = MBMasuFlagGet(linkTbl[i]);
        if ((flag & 8) != 0) {
            choice = i;
        } else {
            other = i;
        }
    }
    if (choice < 0) {
        return MBRandMod(linkNum);
    }
    masuId = W03PLAYER_MASU(playerNo);
    flag = MBMasuFlagGet(masuId);
    if ((flag & 0x300000) != 0) {
        return MBRandMod(linkNum);
    }
    dist = MBMasuFlagSearch(masuId, 7);
    if (dist <= (s8)*((u8 *)GwPlayer + playerNo * 0x110 + 0xF)) {
        return choice;
    }
    if (MBRandMod(100) < 20) {
        return other;
    }
    return choice;
}

int W03ComBranchChooseParty(int playerNo, int linkNum, s16 *linkTbl)
{
    int i;
    W03SPACEMDL *space;
    W03SPACEMDL *bestSpace;
    int dist;
    s16 id;
    int k;
    int best;
    int limit;
    s16 choice;
    s16 bestId;
    u32 flag;

    best = 9999;
    bestSpace = W03SpaceMdlTbl;
    for (i = 0; i < linkNum; i++) {
        id = linkTbl[i];
        space = W03SpaceMdlTbl;
        for (k = 0; k < W03SpaceMdlNum; k++, space++) {
            dist = MBMasuIdSearchEnd(id, space->masuId, 1, 1);
            if (best > dist) {
                best = dist;
                bestId = id;
                bestSpace = space;
                choice = i;
            }
        }
    }
    if (bestSpace->unk20 == 0) {
        limit = 10;
    } else {
        limit = 30;
    }
    dist = W03StarSpaceDistGet(playerNo, bestSpace->masuId);
    if (dist <= limit) {
        return choice;
    }
    id = W03PLAYER_MASU(playerNo);
    flag = MBMasuFlagGet(id);
    if ((flag & 0x300000) != 0) {
        return MBRandMod(linkNum);
    }
    for (i = 0; i < linkNum; i++) {
        if (i != choice) {
            return i;
        }
    }
}

int W03ComBranchChoose(int playerNo, int linkNum, s16 *linkTbl)
{
    int i;
    u32 flag;
    int end;
    s16 choice;
    s16 target;
    int best;
    u32 moveFlag;
    int other;
    s16 masuId;

    best = 9999;
    choice = -1;
    if (MBPlayerStarGet(playerNo) == 0) {
        masuId = W03PLAYER_MASU(playerNo);
        flag = MBMasuFlagGet(masuId);
        other = MBPlayerGrpFindOther(playerNo);
        if ((flag & 0x300000) != 0) {
            if (W03StarHost.unk58 != 0) {
                target = W03StarHost.masuId;
            } else {
                target = W03PLAYER_MASU(other);
                moveFlag = (u16)MBMasuMoveFlagGet(target);
                if ((moveFlag & 0x8000) != 0) {
                    for (i = 0; i < linkNum; i++) {
                        flag = MBMasuFlagGet(linkTbl[i]);
                        if ((flag & 8) != 0) {
                            return i;
                        }
                    }
                    return 0;
                }
            }
            for (i = 0; i < linkNum; i++) {
                end = MBMasuIdSearchEnd(linkTbl[i], target, 1, 1);
                if (best > end) {
                    choice = i;
                    best = end;
                }
            }
        } else {
            for (i = 0; i < linkNum; i++) {
                flag = MBMasuFlagGet(linkTbl[i]);
                if ((flag & 8) != 0) {
                    choice = i;
                }
            }
        }
    } else {
        target = MBMasuFlagFindPath(-1, 0x40);
        for (i = 0; i < linkNum; i++) {
            end = MBMasuIdSearchEnd(linkTbl[i], target, 1, 1);
            if (best > end) {
                choice = i;
                best = end;
            }
        }
    }
    if (choice == -1) {
        return MBRandMod(linkNum);
    }
    return choice;
}

void W03OpeningHelpParty(void)
{
    static HuVecF viewRot = { -35.0f, 0.0f, 0.0f };
    HUPROCESS *cur = HuPrcCurrentGet();
    HUPROCESS *proc;
    W03SPACEMDL *space;
    float scaleAdd;
    float t;
    float arc;
    float scale;
    HuVecF camPos;
    HuVecF posA;
    HuVecF posB;
    HuVecF pos;
    int win;
    int i;
    int k;

    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x150036, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    win = MBWinCreate(1, 0x150037, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBCameraPush();
    for (i = 0; i < 2; i++) {
        MBWipeDissolveFadeOut();
        space = W03SpaceMdlTbl;
        if (i == 1) {
            HuPrcKill(proc);
            MBModelDispSet(space->mdl02, FALSE);
            MBModelRotYSet(space->mdl02, space->rotY);
            for (k = 0; k < W03SpaceMdlNum; k++, space++) {
                if (space->unk20 == 1) {
                    break;
                }
            }
        }
        MBModelPosGet(space->mdl04, &camPos);
        camPos.y -= 100.0f;
        MBCameraPosViewSet(&camPos, &viewRot, NULL, 3000.0f, -1.0f, -1);
        MBWipeDissolveFadeIn();
        HuPrcSleep(10);
        if (i == 0) {
            win = MBWinCreate(1, 0x150038, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
        }
        MBMasuPosGet(space->masuId, &posA);
        MBMasuPosGet(space->linkMasuId, &posB);
        MBModelPosSet(space->mdl02, posB.x, 100.0f * 0.3f + posB.y, posB.z);
        MBMotionSet(space->mdl02, 2, 0x40000001);
        MBModelDispSet(space->mdl02, TRUE);
        proc = HuPrcChildCreate(fn_1_6E24, cur->prio, 0x4000, 0, MBMainProc);
        proc->property = space;
        MBModelScaleSet(space->mdl02, 0.5f, 0.5f, 0.5f);
        if (i == 0) {
            scaleAdd = 0.75f;
        } else if (i == 1) {
            scaleAdd = 1.0f;
        }
        MBAudFXPlay(0x378);
        for (k = 0; (u32)k <= 30; k++) {
            Hu3DMotionCalc(MBModelIDGet(space->mdl02));
            t = (k + 5) / 30.0f;
            if (t > 1.0f) {
                t = 1.0f;
            }
            arc = 100.0f * 0.3f * MBCosDeg(90.0f * t);
            pos.x = posB.x + t * (posA.x - posB.x);
            pos.y = arc + (posB.y + t * (posA.y - posB.y));
            pos.z = posB.z + t * (posA.z - posB.z);
            scale = 0.5f + scaleAdd * t;
            MBModelScaleSet(space->mdl02, scale, scale, scale);
            MBModelPosSet(space->mdl02, pos.x, pos.y, pos.z);
            HuPrcVSleep();
        }
        if (i == 0) {
            win = MBWinCreate(1, 0x150039, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
        } else if (i == 1) {
            win = MBWinCreate(1, 0x15003C, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
        }
    }
    MBWipeDissolveFadeOut();
    HuPrcKill(proc);
    MBModelDispSet(space->mdl02, FALSE);
    MBModelRotYSet(space->mdl02, space->rotY);
    MBCameraPop(1);
    MBWipeDissolveFadeIn();
    win = MBWinCreate(1, 0x15003A, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
}

void W03OpeningHelp(void)
{
    static HuVecF spaceViewRot = { -35.0f, 0.0f, 0.0f };
    static HuVecF starViewRot = { -15.0f, 0.0f, 0.0f };
    void MBStarObjPosSet(int objNo, float x, float y, float z);
    void MBStarObjRotSetV(int objNo, const HuVecF *rot);
    void MBStarObjScaleSetV(int objNo, const HuVecF *scale);
    void MBStarObjDispFlagSet(int objNo, BOOL dispF);
    void MBStarObjDispSet(int objNo, BOOL dispF);
    void MBStarObjKill(int objNo);

    Mtx mtx;
    W03STARANIM star;
    HuVecF camPos;
    HuVecF posB;
    HuVecF pos2;
    HuVecF posA2;
    HuVecF posA;
    HuVecF pos;
    HuVecF rot;
    HuVecF tPos;
    HuVecF diff;
    s16 masuId;
    HUPROCESS *cur = HuPrcCurrentGet();
    HUPROCESS *proc;
    W03SPACEMDL *space;
    int win;
    int i;
    int k;
    int sfx;
    s16 attrSetMdl;
    s16 attrResetMdl;
    float t;
    float scale;
    float scaleAdd;
    float arc;

    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x15003F, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBWipeFadeOut();
    MBCameraPush();
    masuId = MBMasuFlagFindPath(-1, 0x40);
    MBMasuPosGet(masuId, &camPos);
    camPos.y += 150.0f;
    MBCameraPosViewSet(&camPos, &starViewRot, NULL, 2400.0f, -1.0f, -1);
    MBMasuPosGet(masuId, &posA);
    rot.x = rot.y = rot.z = 0.0f;
    MBModelPosSet((s16)W03StarHost.modelId, posA.x, 1000.0f + posA.y, posA.z);
    MBModelRotSetV((s16)W03StarHost.modelId, &rot);
    MBMotionSet((s16)W03StarHost.modelId, 12, 0);
    MBMotionSpeedSet((s16)W03StarHost.modelId, 0.3f);
    MBModelDispSet((s16)W03StarHost.modelId, TRUE);
    MBWipeFadeIn();

    for (k = 0; (u32)k <= 45; k++) {
        t = k / 45.0f;
        pos.x = posA.x;
        pos.y = posA.y + 1000.0f * MBCosDeg(90.0f * t);
        pos.z = posA.z;
        MBModelPosSetV((s16)W03StarHost.modelId, &pos);
        HuPrcVSleep();
    }
    MBMotionSpeedSet((s16)W03StarHost.modelId, 1.0f);
    while (!MBMotionEndCheck((s16)W03StarHost.modelId)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet((s16)W03StarHost.modelId, 7, 0.0f, 4.0f, 0x40000001);
    HuPrcSleep(90);
    MBMotionShiftSet((s16)W03StarHost.modelId, 9, 0.0f, 4.0f, 0x40000001);
    MBAudFXPlay(0x326);
    win = MBWinCreate(1, 0x15004E, 6);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBMotionShiftSet((s16)W03StarHost.modelId, 10, 0.0f, 4.0f, 0x40000001);

    for (k = 0; (u32)k <= 30; k++) {
        t = k / 30.0f;
        rot.x = 0.0f;
        rot.y = 180.0f * t;
        rot.z = 0.0f;
        MBModelRotSetV((s16)W03StarHost.modelId, &rot);
        HuPrcVSleep();
    }

    MBModelPosGet((s16)W03StarHost.modelId, &posA);
    for (k = 0; (u32)k <= 30; k++) {
        t = k / 30.0f;
        pos.x = posA.x;
        pos.y = posA.y;
        pos.z = posA.z - 300.0f * t;
        MBModelPosSetV((s16)W03StarHost.modelId, &pos);
        HuPrcVSleep();
    }

    Hu3DModelObjMtxGet(MBModelIDGet((s16)W03BoardWork.mainMdl), "t_box_h", mtx);
    tPos.x = mtx[0][3];
    tPos.y = mtx[1][3];
    tPos.z = 100.0f * 1.2f + mtx[2][3];
    MBModelPosGet((s16)W03StarHost.modelId, &posA);
    PSVECSubtract(&tPos, &posA, &diff);
    MBMotionShiftSet((s16)W03StarHost.modelId, 12, 0.0f, 4.0f, 0);
    MBMotionSpeedSet((s16)W03StarHost.modelId, 0.3f);

    for (k = 0; (u32)k <= 30; k++) {
        t = k / 30.0f;
        pos.x = posA.x + diff.x * t;
        pos.y = 100.0f * (2.0f * MBSinDeg(180.0f * t)) + (posA.y + diff.y * t);
        pos.z = posA.z + diff.z * t;
        MBModelPosSetV((s16)W03StarHost.modelId, &pos);
        HuPrcVSleep();
    }
    MBMotionSpeedSet((s16)W03StarHost.modelId, 1.0f);
    MBMotionShiftSet((s16)W03StarHost.modelId, 9, 0.0f, 4.0f, 0x40000001);
    HuPrcSleep(30);
    MBMotionShiftSet((s16)W03StarHost.modelId, 7, 0.0f, 4.0f, 0x40000001);
    HuPrcSleep(90);
    MBMotionShiftSet((s16)W03StarHost.modelId, 11, 0.0f, 4.0f, 0);
    while (!MBMotionEndCheck((s16)W03StarHost.modelId)) {
        HuPrcVSleep();
    }
    MBMotionSpeedSet((s16)W03BoardWork.mdl20C, 0.8f);
    while (!MBMotionEndCheck((s16)W03BoardWork.mdl20C)) {
        HuPrcVSleep();
    }

    star.obj = MBStarObjCreate();
    MBModelPosGet((s16)W03StarHost.modelId, &star.pos);
    star.pos.y += 100.0f;
    star.pos.z -= 100.0f;
    star.rot.x = star.rot.y = star.rot.z = 0.0f;
    sfx = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);

    for (k = 0; (u32)k <= 90; k++) {
        t = k / 90.0f;
        MBStarObjPosSet(star.obj, star.pos.x, star.pos.y + 100.0f * (2.0f * t), star.pos.z);
        star.rot.y = 720.0f * t;
        MBStarObjRotSetV(star.obj, &star.rot);
        star.scale.x = star.scale.y = star.scale.z = t;
        MBStarObjScaleSetV(star.obj, &star.scale);
        HuPrcVSleep();
    }
    MBAudFXStop(sfx);
    HuPrcSleep(20);
    MBAudFXPlay(0x1F);
    MBStarObjPosGet(star.obj, &star.pos);

    for (k = 0; (u32)k <= 90; k++) {
        t = k / 90.0f;
        if (t >= 0.6f) {
            MBStarObjDispFlagSet(star.obj, FALSE);
        }
        MBStarObjPosSet(star.obj, star.pos.x, star.pos.y - 100.0f * (2.5f * t), star.pos.z + 100.0f * (1.2f * t));
        star.rot.y = 720.0f * t;
        MBStarObjRotSetV(star.obj, &star.rot);
        star.scale.x = star.scale.y = star.scale.z = 1.0f - t;
        MBStarObjScaleSetV(star.obj, &star.scale);
        HuPrcVSleep();
    }
    MBStarObjDispSet(star.obj, FALSE);
    MBStarObjKill(star.obj);

    MBMotionShiftSet((s16)W03StarHost.modelId, 10, 0.0f, 4.0f, 0x40000001);
    for (k = 0; (u32)k <= 30; k++) {
        t = k / 30.0f;
        rot.x = 0.0f;
        rot.y = 180.0f - 180.0f * t;
        rot.z = 0.0f;
        MBModelRotSetV((s16)W03StarHost.modelId, &rot);
        HuPrcVSleep();
    }
    HuPrcSleep(10);
    MBMotionShiftSet((s16)W03StarHost.modelId, 3, 0.0f, 4.0f, 0);
    while (!MBMotionEndCheck((s16)W03StarHost.modelId)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet((s16)W03StarHost.modelId, 9, 0.0f, 4.0f, 0x40000001);
    HuPrcSleep(30);
    MBAudFXPlay(0x326);
    win = MBWinCreate(1, 0x15004F, 6);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBModelPosGet((s16)W03StarHost.modelId, &posA);
    MBMotionShiftSet((s16)W03StarHost.modelId, 12, 10.0f, 4.0f, 0);
    HuPrcSleep(15);
    MBMotionSpeedSet((s16)W03StarHost.modelId, 0.0f);
    HuPrcSleep(5);
    attrSetMdl = (s16)W03StarHost.modelId;
    MBModelAttrSet(attrSetMdl, 0x40000004);
    MBMotionSpeedSet((s16)W03StarHost.modelId, 1.0f);
    HuPrcSleep(7);

    for (k = 0; (u32)k <= 30; k++) {
        t = k / 30.0f;
        pos.x = posA.x;
        pos.y = posA.y + 1000.0f * MBSinDeg(90.0f * t);
        pos.z = posA.z;
        MBModelPosSetV((s16)W03StarHost.modelId, &pos);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    attrResetMdl = (s16)W03StarHost.modelId;
    MBModelAttrReset(attrResetMdl, 0x40000004);
    win = MBWinCreate(1, 0x150040, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    win = MBWinCreate(1, 0x150041, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);

    for (i = 0; i < 2; i++) {
        MBWipeDissolveFadeOut();
        space = W03SpaceMdlTbl;
        if (i == 1) {
            HuPrcKill(proc);
            MBModelDispSet(space->mdl02, FALSE);
            MBModelRotYSet(space->mdl02, space->rotY);
            for (k = 0; k < W03SpaceMdlNum; k++, space++) {
                if (space->unk20 == 1) {
                    break;
                }
            }
        }
        MBModelPosGet(space->mdl04, &camPos);
        camPos.y -= 100.0f;
        MBCameraPosViewSet(&camPos, &spaceViewRot, NULL, 3000.0f, -1.0f, -1);
        MBWipeDissolveFadeIn();
        HuPrcSleep(10);
        if (i == 0) {
            win = MBWinCreate(1, 0x150038, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
        }
        MBMasuPosGet(space->masuId, &posA2);
        MBMasuPosGet(space->linkMasuId, &posB);
        MBModelPosSet(space->mdl02, posB.x, 100.0f * 0.3f + posB.y, posB.z);
        MBMotionSet(space->mdl02, 2, 0x40000001);
        MBModelDispSet(space->mdl02, TRUE);
        proc = HuPrcChildCreate(fn_1_6E24, cur->prio, 0x4000, 0, MBMainProc);
        proc->property = space;
        MBModelScaleSet(space->mdl02, 0.5f, 0.5f, 0.5f);
        if (i == 0) {
            scaleAdd = 0.75f;
        } else if (i == 1) {
            scaleAdd = 1.0f;
        }
        MBAudFXPlay(0x378);
        for (k = 0; (u32)k <= 30; k++) {
            Hu3DMotionCalc(MBModelIDGet(space->mdl02));
            t = (k + 5) / 30.0f;
            if (t > 1.0f) {
                t = 1.0f;
            }
            arc = 100.0f * 0.3f * MBCosDeg(90.0f * t);
            pos2.x = posB.x + t * (posA2.x - posB.x);
            pos2.y = arc + (posB.y + t * (posA2.y - posB.y));
            pos2.z = posB.z + t * (posA2.z - posB.z);
            scale = 0.5f + scaleAdd * t;
            MBModelScaleSet(space->mdl02, scale, scale, scale);
            MBModelPosSet(space->mdl02, pos2.x, pos2.y, pos2.z);
            HuPrcVSleep();
        }
        if (i == 0) {
            win = MBWinCreate(1, 0x150042, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
        } else if (i == 1) {
            win = MBWinCreate(1, 0x15003C, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
        }
    }

    MBWipeDissolveFadeOut();
    HuPrcKill(proc);
    MBModelDispSet(space->mdl02, FALSE);
    MBModelRotYSet(space->mdl02, space->rotY);
    MBCameraPop(1);
    MBWipeDissolveFadeIn();
    win = MBWinCreate(1, 0x150044, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    win = MBWinCreate(1, 0x150045, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x150046, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
}

void fn_1_35F0(void)
{
}

/* Opening cutscene: show the first Star space with the Koopa model and two intro windows. */
void W03OpeningStarHook(void)
{
    static HuVecF viewRot = { -35.0f, 0.0f, 0.0f };
    HuVecF masuPos;
    HuVecF modelPos;
    HuVecF diff;
    float dist;
    s16 masuId;
    s16 time;
    int win;

    MBWipeFadeOut();
    MBCameraPush();
    MBModelDispSet(W03StarHostItemMdl, TRUE);
    MBModelHookSet(W03StarHost.modelId, "itemhook_R", W03StarHostItemMdl);
    W03SaveWork->flag01 = 1;
    W03StarHostPlace();
    MBModelDispSet(W03StarHost.modelId, TRUE);
    MBModelDispSet(W03StarHostItemMdl, TRUE);
    MBModelHookSet(W03StarHost.modelId, "itemhook_R", W03StarHostItemMdl);
    HuPrcSleep(30);
    MBCameraPosViewSet(NULL, &viewRot, &W03CameraOfs, 3000.0f, -1.0f, -1);
    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &masuPos);
    MBModelPosGet(W03StarHost.modelId, &modelPos);
    modelPos.y -= 100.0f;
    PSVECSubtract(&modelPos, &masuPos, &diff);
    dist = PSVECMag(&diff);
    if (dist > 3000.0f) {
        time = 240;
    } else if (dist > 1500.0f) {
        time = 120;
    } else {
        time = 120;
    }
    MBStatusDispForceSetAll(FALSE);
    MBWipeFadeIn();
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x150047, 0);
    MBWinPlayerDisable(win, -1);
    MBCameraPosViewSet(&modelPos, &viewRot, &W03CameraOfs, -1.0f, -1.0f, time);
    MBCameraMotionWait();
    MBWinWait(win);
    HuPrcSleep(10);
    MBCameraPosViewSet(NULL, NULL, &W03CameraOfs, 1600.0f, -1.0f, 30);
    MBCameraMotionWait();
    win = MBWinCreate(1, 0x150049, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBWipeFadeOut();
    HuPrcSleep(60);
    MBStatusDispForceSetAll(TRUE);
    MBCameraPop(1);
    MBWipeFadeIn();
}

void fn_1_38DC(void)
{
}

void fn_1_38E0(void)
{
}

void fn_1_38E4(void)
{
}

void W03ShopMasuHook(int modelId, int shopNo, int masuId)
{
    W03ShopTbl[shopNo].modelId = modelId;
    W03ShopTbl[shopNo].shopNo = shopNo;
    W03ShopTbl[shopNo].masuId = masuId;
}

void W03NpcCreate(void)
{
    static int last5Cost[2] = { 10, 10 };
    static int npcMotTbl[3] = { 0x00F30031, 0x00F30032, -1 };
    HuVecF pos;
    HuVecF linkPos;
    HuVecF diff;
    s16 masuList[8];
    W03SPACEMDL *space;
    int i;
    int num;
    u32 flag;
    int size;
    int last5;

    W03SpaceMdlNum = MBMasuFlagTblGet(7, masuList);
    size = W03SpaceMdlNum * sizeof(W03SPACEMDL);
    space = MBMalloc(size);
    W03SpaceMdlTbl = space;
    for (i = 0; i < 2; i++) {
        W03NpcCost[i] = last5Cost[i];
    }
    for (i = 0, num = 0; i < W03SpaceMdlNum; i++, space++) {
        flag = MBMasuFlagGet(masuList[i]);
        if (flag & 4) {
            space->mdl02 = MBModelCreate(0xF30030, npcMotTbl, FALSE);
            MBModelDispSet(space->mdl02, FALSE);
            MBMotionSet(space->mdl02, 1, 0x40000001);
            MBModelScaleSet(space->mdl02, 1.5f, 1.5f, 1.5f);
            space->mdl04 = MBModelCreate(0xF30009, NULL, TRUE);
            space->masuId = masuList[i];
            space->masuId2 = space->masuId;
            space->unk20 = 1;
            space->unk1C = 0;
            space->mdl06 = MBModelCreate(0xF30026, NULL, FALSE);
            space->mdl08 = MBModelCreate(0xF30028, NULL, FALSE);
        } else {
            space->mdl02 = MBModelCreate(0xF3002F, npcMotTbl, FALSE);
            MBModelDispSet(space->mdl02, FALSE);
            MBMotionSet(space->mdl02, 1, 0x40000001);
            MBModelScaleSet(space->mdl02, 1.25f, 1.25f, 1.25f);
            space->mdl04 = MBModelCreate(0xF30008, NULL, TRUE);
            flag = MBMasuEventBitGet(num + 1, 3);
            space->masuId = MBMasuFlagMatchFindPath(-1, flag, 3);
            space->masuId2 = space->masuId;
            space->unk20 = 0;
            space->unk1C = ++num;
            space->mdl06 = MBModelCreate(0xF30025, NULL, TRUE);
            space->mdl08 = MBModelCreate(0xF30027, NULL, TRUE);
        }
        space->mdl0A = MBModelCreate(0xF3003B, NULL, TRUE);
        MBModelDispSet(space->mdl0A, FALSE);
        MBMasuPosGet(space->masuId, &pos);
        space->linkMasuId = MBMasuMoveFlagFindLink(space->masuId, 0x2000);
        MBMasuPosGet(space->linkMasuId, &linkPos);
        MBModelPosSet(space->mdl02, linkPos.x, 100.0f * 0.3f + linkPos.y, linkPos.z);
        MBModelPosSetV(space->mdl04, &linkPos);
        MBModelPosSetV(space->mdl06, &linkPos);
        MBModelPosSetV(space->mdl08, &linkPos);
        MBModelDispSet(space->mdl08, FALSE);
        PSVECSubtract(&pos, &linkPos, &diff);
        space->rotY = 180.0 * (atan2(diff.x, diff.z) / 3.141592653589793);
        MBModelRotYSet(space->mdl02, space->rotY);
        MBModelRotYSet(space->mdl04, space->rotY);
        space->unk24 = space->unk28 = -1;
        space->unk2C = 1;
        space->unk34 = -1;
        space->unk00_3 = 0;
        space->unk38 = 0;
    }
    W03NpcEffectAnim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8006F), 0x10000000, 2));
    HuSprAnimLock(W03NpcEffectAnim);
    for (i = 0; i < 8; i++) {
        W03NpcEffectMdl[i] = MBEffectCreate(W03NpcEffectAnim, 20);
        Hu3DModelLayerSet(W03NpcEffectMdl[i], 5);
        MBEffectAttrSet(W03NpcEffectMdl[i], 8);
        MBEffectHookSet(W03NpcEffectMdl[i], fn_1_6F84);
        Hu3DModelAttrSet(W03NpcEffectMdl[i], 1);
    }
    last5 = GwSystem.last5Effect;
    if (last5 == 6) {
        space = W03SpaceMdlTbl;
        for (i = 0; i < W03SpaceMdlNum; i++, space++) {
            MBModelDispSet(space->mdl06, FALSE);
            MBModelDispSet(space->mdl08, TRUE);
        }
        for (i = 0; i < 2; i++) {
            W03NpcCost[i] = W03NpcCostTbl[i];
        }
        W03SaveWork->unk18 = 1;
    }
}

/* Koopa event idle process: loops player and Koopa motions, scales Koopa in and out. */
int W03NpcEvent(int playerNo, s16 masuId, int mode)
{
    static int saiTbl[3] = { 15, 16, 17 };
    static int comRangeTbl[3] = { 7, 14, 28 }; /* spaces the ride can reach, by choice */
    static int saiNumTbl[3] = { 1, 2, 3 };
    int coins[3];
    char buf3[0x10];
    char buf2[0x10];
    char buf1[0x10];
    char buf0[0x10];
    HuVecF pos;
    HuVecF ofs = { 0.0f, 300.0f, 0.0f };
    int plTbl[2];
    volatile s32 vCost2;
    volatile s32 vFocusA;
    volatile s32 vMvA;
    volatile s32 vFlagA;
    volatile s32 vFocusB;
    volatile s32 vMvB;
    volatile s32 vFocusC;
    volatile s32 vMvC;
    volatile s32 vFocusD;
    volatile s32 vMvD;
    volatile s32 vFlagB;
    W03SPACEMDL *space;
    int i;
    int win;
    int choice;
    int need;
    int idx;
    int next;
    int other;
    int r22v;
    int sai;
    int r20v;
    int saiNo;
    int n;
    int r17v;

    space = W03SpaceMdlTbl;
    for (i = 0; i < W03SpaceMdlNum; i++, space++) {
        if (space->unk1C == mode) {
            break;
        }
    }
    r22v = W03NpcSpeakerTbl[space->unk20];
    MBPlayerStopWait(playerNo);
    other = (s16)MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        n = 2;
    } else {
        n = 1;
    }
    plTbl[0] = playerNo;
    plTbl[1] = other;
    for (i = 0; i < n; i++) {
        MBPlayerRotateStart(plTbl[i], 180.0f + space->rotY, 15);
    }
    while (!MBPlayerRotateCheck(plTbl[0])) {
        HuPrcVSleep();
    }
    need = W03NpcCost[space->unk20];
    coins[0] = W03NpcCost[0];
    coins[1] = W03NpcCost[0] * 2;
    coins[2] = W03NpcCost[1];

    if (space->unk20 == 0) {
        if (MBPlayerCoinGet(playerNo) < need) {
            win = MBWinCreate(1, 0x150001, -1);
            sprintf(buf3, "%d", need);
            MBWinInsertMesSet(win, (u32)buf3, 0);
            MBWinWait(win);
            return 0;
        }
        for (i = 0; i < 2; i++) {
            if (coins[i] > MBPlayerCoinGet(playerNo)) {
                break;
            }
            idx = i;
        }
    } else {
        if (MBPlayerCoinGet(playerNo) < need) {
            win = MBWinCreate(1, 0x150001, -1);
            sprintf(buf3, "%d", need);
            MBWinInsertMesSet(win, (u32)buf3, 0);
            MBWinWait(win);
            return 0;
        }
        idx = 2;
    }

    lbl_1_bss_21B8 = 0;
    lbl_1_bss_21BC = 0;
    MBStatusDispSetAll(0);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    vFocusA = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3;
    MBStatusDispFocusSet(vFocusA, 1);
    while (vMvA = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3, !MBStatusMoveCheck(vMvA)) {
        HuPrcVSleep();
    }

    do {
        win = MBWinCreateChoice(2, 0x150000, r22v, 0);
        MBWinChoiceGet(win);
        MBAudFXPlay(0x378);
        if ((u8)((((u8 *)&GwPlayer[playerNo])[0x00] >> 5) & 1)) {
            next = W03StarSpaceDistGet(playerNo, masuId);
            vFlagA = (((u8 *)&GwSystem)[0x00] >> 7) & 1;
            if (vFlagA == 0) {
                if (MBPlayerStarGet(playerNo) >= 1) {
                    MBComChoiceDownSet();
                } else if (next >= 0 && next <= comRangeTbl[idx]) {
                    MBComChoiceUpSet();
                } else {
                    MBComChoiceDownSet();
                }
            } else {
                if (next >= 0 && next <= comRangeTbl[idx]) {
                    MBComChoiceUpSet();
                } else {
                    MBComChoiceDownSet();
                }
            }
        }
        MBWinWait(win);
        choice = MBWinChoiceGet(win);
        if (choice == 2) {
            MBWalkNumDispSet(playerNo, 0);
            MBScrollExec(playerNo, 0);
            MBWalkNumDispSet(playerNo, 1);
        }
    } while (choice == 2);

    if (choice < 0 || choice == 1) {
        vFocusB = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3;
        MBStatusDispFocusSet(vFocusB, 0);
        while (vMvB = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3, !MBStatusMoveCheck(vMvB)) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(1);
        return 0;
    }

    MBWalkNumDispSet(playerNo, 0);
    if (space->unk20 == 0) {
        r20v = saiNumTbl[0];
        r17v = saiNumTbl[1];
        vCost2 = need * 2;
        MBAudFXPlay(0x378);
        win = MBWinCreateChoice(2, 0x150005, r22v, 0);
        sprintf(buf3, "%d", r20v);
        MBWinInsertMesSet(win, (u32)buf3, 0);
        sprintf(buf2, "%d", r17v);
        MBWinInsertMesSet(win, (u32)buf2, 2);
        sprintf(buf1, "%d", need);
        MBWinInsertMesSet(win, (u32)buf1, 1);
        sprintf(buf0, "%d", vCost2);
        MBWinInsertMesSet(win, (u32)buf0, 3);
        for (i = 0; i < 2; i++) {
            if (coins[i] > MBPlayerCoinGet(playerNo)) {
                MBWinChoiceDisable(win, i);
            }
        }
    } else {
        MBAudFXPlay(0x378);
        r20v = saiNumTbl[2];
        win = MBWinCreateChoice(2, 0x150004, r22v, 0);
        sprintf(buf3, "%d", r20v);
        MBWinInsertMesSet(win, (u32)buf3, 0);
        sprintf(buf2, "%d", need);
        MBWinInsertMesSet(win, (u32)buf2, 1);
    }

    if ((u8)((((u8 *)&GwPlayer[playerNo])[0x00] >> 5) & 1)) {
        if (space->unk20 == 0) {
            MBComChoiceListDownSet(idx);
        } else {
            MBComChoiceListDownSet(0);
        }
    }
    MBWinWait(win);
    choice = MBWinChoiceGet(win);

    if (space->unk20 == 0) {
        if (choice < 0 || choice == 2) {
            MBWalkNumDispSet(playerNo, 1);
            vFocusC = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3;
            MBStatusDispFocusSet(vFocusC, 0);
            while (vMvC = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3, !MBStatusMoveCheck(vMvC)) {
                HuPrcVSleep();
            }
            MBStatusDispSetAll(1);
            return 0;
        }
        saiNo = saiTbl[choice];
        if (choice != 0) {
            need <<= 1;
        }
        *(float *)&space->unk18 = 0.8f;
    } else {
        if (choice < 0 || choice == 1) {
            MBWalkNumDispSet(playerNo, 1);
            vFocusD = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3;
            MBStatusDispFocusSet(vFocusD, 0);
            while (vMvD = (((u8 *)&GwPlayer[playerNo])[0x0E] >> 5) & 3, !MBStatusMoveCheck(vMvD)) {
                HuPrcVSleep();
            }
            MBStatusDispSetAll(1);
            return 0;
        }
        saiNo = saiTbl[idx];
        *(float *)&space->unk18 = 2.0f / 3.0f;
    }

    MBSaiRepeat(playerNo);
    vFlagB = (((u8 *)&GwSystem)[0x00] >> 7) & 1;
    if (vFlagB == 0) {
        MBBonusBlockFadeSet(0);
    }
    MBCapsuleMasuDispSet(0);
    MBCoinAddProcExec(0, playerNo, -need, -1, 1, 1, 0, 1);
    MBCameraViewSet(playerNo, 0);
    MBPlayerRotateStart(playerNo, 0, 0x12);
    MBCameraMotionWait();
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    sai = MBSaiMultiExec(playerNo, saiNo, 0, 0, 1, 1, 0, 1);
    MBSaiNumKill(playerNo);
    MBPlayerPosGet(playerNo, &pos);
    space->unk38 = (OMOBJ *)MBSaiSNpcNumObjCreate(&pos, &ofs, sai, 0, 1);
    win = MBWinCreate(1, 0x150006, r22v);
    sprintf(buf3, "%d", sai);
    MBWinInsertMesSet(win, (u32)buf3, 0);
    MBAudFXPlay(0x378);
    MBWinWait(win);
    MBCameraViewSet(playerNo, 2);
    MBCameraMotionWait();
    space->unk24 = playerNo;
    if (other >= 0) {
        space->unk28 = other;
        space->unk2C = 2;
    } else {
        space->unk2C = 1;
    }
    for (i = 0; i < space->unk2C; i++) {
        MBPlayerPosFixSnapSet((&space->unk24)[i], 0);
    }
    W03NpcRide((W03WALKWORK *)space, sai);
    for (i = 0; i < space->unk2C; i++) {
        MBPlayerPosFixSnapSet((&space->unk24)[i], 1);
    }
    MBSaiSNpcNumKill(space->unk38);
    space->unk38 = 0;
    ((u8 *)&GwPlayer[playerNo])[0x0F] = 0;
    space->unk24 = space->unk28 = -1;
    return 1;
}

/* 0x4900 NPC shop action: the NPC flies in, the players ride along the chosen
 * number of spaces, then coins are handed out and the NPC leaves. */
void W03NpcRide(W03WALKWORK *work, int spaceNum)
{
    static HuVecF viewOfs = { 0.0f, 100.0f, 0.0f };
    static HuVecF viewRot = { -35.0f, 0.0f, 0.0f };
    s32 playerNo = work->playerTbl[0];
    HUPROCESS *parent = HuPrcCurrentGet();
    int speaker = W03NpcSpeakerTbl[work->kind];
    int i;
    int j;
    int jingle;
    int win;
    s16 masuId;
    s16 nextMasuId;
    u32 flag;
    HUPROCESS *followProc;
    HUPROCESS *coinProc;
    float t;
    float scale;
    float scaleAdd;
    float angle;
    float arc;
    float sinRot;
    float cosRot;
    HuVecF playerPos[2];
    HuVecF pos;
    HuVecF hookPos;
    HuVecF npcPos;
    HuVecF masuPos;
    HuVecF linkPos;
    HuVecF numOfs;
    HuVecF numOfsAdd;
    HuVecF masuRot;
    HuVecF camPos;
    char buf[16];
    float playerRot[2];
    s16 motId[2];

    HuPrcVSleep();
    while (!MBPlayerPosFixCheck()) {
        HuPrcVSleep();
    }
    for (i = 0; i < work->playerNum; i++) {
        motId[i] = MBPlayerMotionCreate(work->playerTbl[i], 0xAA0044);
        MBPlayerCommonMotionCreate(work->playerTbl[i], 0xC);
        MBPlayerCommonMotionCreate(work->playerTbl[i], 0xD);
        MBPlayerMotionShiftSet(work->playerTbl[i], 5, 0.0f, 8.0f, 0);
        MBPlayerPosGet(work->playerTbl[i], &playerPos[i]);
        playerRot[i] = MBPlayerRotYGet(work->playerTbl[i]);
    }
    MBMasuPosGet(work->masuId, &masuPos);
    MBMasuPosGet(work->linkMasuId, &linkPos);
    MBModelPosSet(work->modelId, linkPos.x, 100.0f * 0.3f + linkPos.y, linkPos.z);
    Hu3DModelObjPosGet(MBModelIDGet(work->modelId), "itemhook_C", &hookPos);
    sinRot = MBSinDeg(work->rotY);
    cosRot = MBCosDeg(work->rotY);
    MBMotionSet(work->modelId, 2, 0x40000001);
    MBSaiSNpcNumOfsGet(work->npcObj, &numOfs);
    MBModelDispSet(work->modelId, TRUE);
    followProc = HuPrcChildCreate(fn_1_6E24, parent->prio, 0x4000, 0, MBMainProc);
    followProc->property = work;
    MBModelScaleSet(work->modelId, 0.5f, 0.5f, 0.5f);
    if (work->kind == 0) {
        scaleAdd = 0.75f;
    } else if (work->kind == 1) {
        scaleAdd = 1.0f;
    }

    for (i = 0; i <= 30U; i++) {
        Hu3DMotionCalc(MBModelIDGet(work->modelId));
        t = (float)(i + 5) / 30.0f;
        if (t > 1.0f) {
            t = 1.0f;
        }
        if (i == 24U) {
            for (j = 0; j < work->playerNum; j++) {
                MBPlayerMotionShiftSet(work->playerTbl[j], motId[j], 0.0f, 8.0f, 0x40000001);
            }
        }
        arc = 100.0f * 0.3f * MBCosDeg(90.0f * t);
        pos.x = linkPos.x + t * (masuPos.x - linkPos.x);
        pos.y = arc + (linkPos.y + t * (masuPos.y - linkPos.y));
        pos.z = linkPos.z + t * (masuPos.z - linkPos.z);
        scale = 0.5f + scaleAdd * t;
        MBModelScaleSet(work->modelId, scale, scale, scale);
        MBModelPosSet(work->modelId, pos.x, pos.y, pos.z);

        t = (float)i / 30.0f;
        for (j = 0; j < work->playerNum; j++) {
            pos.y = playerPos[j].y + t * (hookPos.y - playerPos[j].y) + 100.0f * (3.0f * MBSinDeg(180.0f * t));
            if (work->playerNum == 1) {
                pos.x = playerPos[j].x;
                pos.z = playerPos[j].z;
            } else {
                pos.x = playerPos[j].x + t * (cosRot * W03NpcRiderOfs[j][0]);
                pos.z = playerPos[j].z + t * (sinRot * W03NpcRiderOfs[j][1]);
            }
            MBPlayerPosSetV(work->playerTbl[j], &pos);
            MBPlayerRotYSet(work->playerTbl[j], MBAngleLerp(playerRot[j], work->rotY, t));
        }
        numOfsAdd.x = numOfs.x;
        numOfsAdd.y = numOfs.y + 100.0f * (2.0f * t);
        numOfsAdd.z = numOfs.z;
        MBSaiSNpcNumOfsSet(work->npcObj, &numOfsAdd);
        HuPrcVSleep();
    }

    MBCameraFocusModelSet(work->modelId);
    MBCameraOffsetSet(0.0f, 150.0f, 0.0f);
    work->flagD = TRUE;
    work->flagE = TRUE;
    coinProc = HuPrcChildCreate(W03NpcIdleMain, parent->prio, 0x4000, 0, MBMainProc);
    coinProc->property = work;
    work->coinNum = 0;
    masuId = work->masuId;
    work->masuId2 = masuId;
    while (spaceNum != 0) {
        GwPlayer[work->playerTbl[0]].masuPrev = masuId;
        nextMasuId = W03MasuNextGet(work->playerTbl[0], masuId);
        fn_1_F490(work->playerTbl[0], nextMasuId);
        W03NpcMove(work, masuId, nextMasuId);
        masuId = nextMasuId;
        GwPlayer[work->playerTbl[0]].masuId = masuId;
        if (MBMasuDispCheck(masuId)) {
            spaceNum--;
        }
        MBSaiSNpcNumSet(work->npcObj, spaceNum);
    }
    if (GWPartyGet() == FALSE) {
        MBBonusBlockFadeSet(1);
    }
    MBCapsuleMasuDispSet(1);
    GwPlayer[work->playerTbl[0]].masuIdNext = masuId;
    MBSaiSNpcNumDispSet(work->npcObj, FALSE);
    MBMotionSet(work->modelId, 1, 0x40000001);
    playerRot[0] = MBModelRotYGet(work->modelId);
    for (i = 0; i <= 12U; i++) {
        t = (float)i / 12.0f;
        angle = MBAngleEaseOut(playerRot[0], 0.0f, t);
        MBModelRotYSet(work->modelId, angle);
        fn_1_78A8(work, angle);
        HuPrcVSleep();
    }
    work->flagD = FALSE;

    if (work->coinNum == 0) {
        win = MBWinCreate(1, 0x150003, speaker);
        MBAudFXPlay(0x378);
        MBWinWait(win);
    } else if (GWPartyGet() == FALSE) {
        win = MBWinCreate(1, 0x15004B, speaker);
        MBAudFXPlay(0x378);
        MBWinWait(win);
    } else {
        win = MBWinCreate(1, 0x150002, speaker);
        sprintf(buf, "%d", work->coinNum);
        MBWinInsertMesSet(win, (u32)buf, 0);
        MBAudFXPlay(0x378);
        MBWinWait(win);
    }
    Hu3DModelObjPosGet(MBModelIDGet(work->modelId), "itemhook_C", &hookPos);
    if (work->coinNum > 0) {
        _SetFlag(0x10022);
        MBMusPauseFadeOut(0, TRUE, 1000);
        HuPrcSleep(60);
        jingle = MBMusJinglePlay(0x5F);
    }
    MBCameraPosViewSet(&hookPos, &viewRot, NULL, 1600.0f, -1.0f, 30);
    MBCameraMotionWait();
    if (work->coinNum > 0) {
        for (i = 0; i < work->playerNum; i++) {
            MBPlayerMotionShiftSet(work->playerTbl[i], 0xC, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[work->playerTbl[i]].charNo, 0x1FB);
        }
    } else {
        for (i = 0; i < work->playerNum; i++) {
            MBPlayerMotionShiftSet(work->playerTbl[i], 0xD, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[work->playerTbl[i]].charNo, 0x207);
        }
    }
    W03CoinAdd(MBPlayerGrpGet(playerNo), work->coinNum);
    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }
    HuPrcSleep(12);
    if (work->coinNum > 0) {
        MBMusJingleWait(jingle);
        _ClearFlag(0x10022);
        MBMusBoardPlay();
    }

    MBModelPosGet(work->modelId, &npcPos);
    for (i = 0; i < work->playerNum; i++) {
        MBPlayerPosGet(work->playerTbl[i], &playerPos[i]);
        MBPlayerMotionShiftSet(work->playerTbl[i], 5, 0.0f, 8.0f, 0);
    }
    MBMasuPosGet(masuId, &masuPos);
    MBMasuRotGet(masuId, &masuRot);
    work->flagE = FALSE;
    lbl_1_bss_21B8 = 1;
    MBModelFadeCreate((s16)work->modelId, &masuPos);
    MBModelFadeTexRotSet((s16)work->modelId, &masuPos, &masuRot);
    MBModelFadeTexColorSet((s16)work->modelId, 0, 0, 0, 1.0f);
    for (i = 0; i <= 30U; i++) {
        t = (float)i / 30.0f;
        if (work->kind == 0) {
            pos.y = npcPos.y + 100.0f * (-2.0f * t);
        } else if (work->kind == 1) {
            pos.y = npcPos.y + 100.0f * (-3.0f * t);
        }
        MBModelPosSet(work->modelId, npcPos.x, pos.y, npcPos.z);
        MBModelRotYSet(work->modelId, 720.0f * t);
        if (i == 30U) {
            for (j = 0; j < work->playerNum; j++) {
                MBPlayerMotionShiftSet(work->playerTbl[j], 6, 0.0f, 2.0f, 0);
            }
        }
        for (j = 0; j < work->playerNum; j++) {
            pos.x = playerPos[j].x;
            pos.y = playerPos[j].y + t * (masuPos.y - playerPos[j].y) + 100.0f * MBSinDeg(180.0f * t);
            pos.z = playerPos[j].z + t * (masuPos.z - playerPos[j].z);
            MBPlayerPosSetV(work->playerTbl[j], &pos);
        }
        HuPrcVSleep();
    }

    for (j = 0; j < work->playerNum; j++) {
        MBPlayerPosFixSnapSet(work->playerTbl[j], TRUE);
    }
    HuPrcKill(coinProc);
    HuPrcKill(followProc);
    for (i = 0; i < work->playerNum; i++) {
        GwPlayer[work->playerTbl[i]].masuId = masuId;
        MBPlayerMotionShiftSet(work->playerTbl[i], 1, 0.0f, 8.0f, 0x40000001);
    }
    MBModelDispSet(work->modelId, FALSE);
    MBModelFadeKill((s16)work->modelId);
    MBModelRotYSet(work->modelId, work->rotY);
    for (i = 0; i < work->playerNum; i++) {
        MBPlayerMotionKill(work->playerTbl[i], motId[i]);
        MBPlayerCommonMotionKill(playerNo, 0xC);
        MBPlayerCommonMotionKill(playerNo, 0xD);
    }
    MBPlayerPosGet(work->playerTbl[0], &pos);
    camPos = masuPos;
    camPos.y = pos.y;
    MBCameraPosViewSet(&camPos, NULL, &viewOfs, -1.0f, -1.0f, 30);
    MBCameraMotionWait();
    if (W03StarHost.unk58 && W03StarHost.unk54 && W03SaveWork->flag01 == 0) {
        MBCameraPush();
        if (GWPartyGet() == FALSE) {
            fn_1_1BC24();
        } else {
            fn_1_1B9A0();
        }
        MBWipeDissolveFadeOut();
        W03StarHostReset();
        MBCameraPop(1);
        MBWipeDissolveFadeIn();
    }
    flag = MBMasuFlagGet(masuId);
    if (((flag & 0x10) || (flag & 0x7000)) && MBMasuTypeGet(masuId) == 3) {
        MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), 0);
        while (!MBStatusMoveCheck(MBPlayerGrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(1);
        MBCameraPosViewSet(NULL, NULL, NULL, 3000.0f, -1.0f, 60);
        MBCameraMotionWait();
    } else {
        MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), 0);
        while (!MBStatusMoveCheck(MBPlayerGrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(1);
    }
}

void W03NpcMove(W03WALKWORK *work, s16 masuId, s16 toMasu)
{
    s32 pairs[8][2];
    s32 players[8];
    int a68[4];
    int a58[4];
    Vec pos;
    Vec base;
    Vec dst;
    Vec playerPos;
    Vec diff;
    Vec rot;
    s32 masuFlag;
    float t;
    float angle;
    float rotEnd;
    float rotStart;
    float tc;
    int i;
    int cnt;
    int m;
    s32 *pr;
    int k;
    int slot;
    s16 masu;

    if (toMasu == W03StarHost.masuId && W03StarHost.unk58 != 0 && W03SaveWork->flag01 >= 1) {
        fn_1_1B560(work, toMasu);
        return;
    }

    for (i = 0; i < MBPlayerTurnNum; i++) {
        a68[i] = 0;
        a58[i] = 1;
    }

    cnt = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != work->playerTbl[0] && i != work->playerTbl[1]) {
            if (!(lbl_1_bss_21BC & (1 << i)) && W03PLAYER_MASU(i) == toMasu) {
                players[cnt++] = i;
            }
        }
    }

    MBModelPosGet(work->modelId, &base);
    MBMasuPosGet(toMasu, &dst);
    PSVECSubtract(&dst, &base, &diff);
    rotStart = MBModelRotYGet(work->modelId);
    rotEnd = 180.0 * (atan2(diff.x, diff.z) / M_PI);

    if (cnt == 0) {
        work->flagA = ((u16)MBMasuMoveFlagGet(masuId) & 0xA) != 0;
        for (i = 1; (u32)i <= 24; i++) {
            Hu3DMotionCalc(MBModelIDGet(work->modelId));
            t = i / 24.0f;
            if (!work->flagA) {
                W03VecLerp(&base, &dst, &pos, t);
            } else {
                pos.x = base.x + t * (dst.x - base.x);
                pos.y = base.y + t * (dst.y - base.y) + 100.0f * (2.0f * MBSinDeg(180.0f * t));
                pos.z = base.z + t * (dst.z - base.z);
            }
            tc = i / 24.0f;
            if (tc > 1.0f) {
                tc = 1.0f;
            }
            angle = MBAngleEaseOut(rotStart, rotEnd, tc);
            MBModelRotYSet(work->modelId, angle);
            MBModelPosSetV(work->modelId, &pos);
            fn_1_78A8(work, angle);
            MBSaiSNpcNumPosSet(work->npcObj, &pos);
            if ((i - 1) % 30 == 0) {
                for (k = 0; k < work->playerNum; k++) {
                    omVibrate(work->playerTbl[k], 20, 4, 4);
                }
            }
            HuPrcVSleep();
        }
        if (work->flagA) {
            work->flagB = 1;
            work->flagA = 0;
        }
    } else {
        work->flagC = 1;
        m = 0;
        for (i = 0; i < cnt; i++) {
            if (MBPlayerMoveFlagTeamCheck(players[i])) {
                if (MBPlayerStatusEffGet(players[i]) == 7) {
                    pairs[m][0] = players[i];
                    m++;
                }
            }
        }

        if (m == 0) {
            MBPlayerPosFix2(-1, toMasu, FALSE);
            for (i = 0; (u32)i <= 6; i++) {
                Hu3DMotionCalc(MBModelIDGet(work->modelId));
                t = i / 6.0f;
                angle = MBAngleEaseOut(rotStart, rotEnd, t);
                fn_1_78A8(work, angle);
                HuPrcVSleep();
            }
            work->flagA = 1;
            for (i = 1; (u32)i <= 12; i++) {
                Hu3DMotionCalc(MBModelIDGet(work->modelId));
                t = i / 12.0f;
                pos.x = base.x + t * (dst.x - base.x);
                pos.y = base.y + t * (dst.y - base.y) + 100.0f * (3.0f * MBSinDeg(90.0f * t));
                pos.z = base.z + t * (dst.z - base.z);
                MBModelRotYSet(work->modelId, MBAngleEaseOut(rotStart, rotEnd, t));
                MBModelPosSetV(work->modelId, &pos);
                fn_1_78A8(work, angle);
                MBSaiSNpcNumPosSet(work->npcObj, &pos);
                HuPrcVSleep();
            }
            for (i = 0; (u32)i <= 30; i++) {
                Hu3DMotionCalc(MBModelIDGet(work->modelId));
                t = i / 30.0f;
                angle = MBAngleEaseOut(rotStart, rotEnd, t);
                fn_1_78A8(work, angle);
                HuPrcVSleep();
            }
            for (i = 0; i < cnt; i++) {
                if (MBPlayerMoveFlagTeamCheck(players[i]) && MBPlayerStarGet(players[i]) > 0) {
                    slot = MBPlayerGrpGet(players[i]);
                    a68[slot] = -1;
                    work->coinNum++;
                }
                lbl_1_bss_21BC |= 1 << players[i];
            }
            for (i = 1; (u32)i <= 6; i++) {
                t = i / 6.0f;
                angle = MBAngleEaseOut(rotStart, rotEnd, t);
                pos.y = dst.y + 100.0f * (3.0f * MBCosDeg(90.0f * t));
                MBModelPosSetV(work->modelId, &pos);
                fn_1_78A8(work, angle);
                MBSaiSNpcNumPosSet(work->npcObj, &pos);
                HuPrcVSleep();
            }
            for (i = 0; i < work->playerNum; i++) {
                omVibrate(work->playerTbl[i], 20, 7, 3);
            }
            for (i = 0; i < cnt; i++) {
                omVibrate(players[i], 20, 7, 3);
            }
            work->flagB = 1;
            work->flagA = 0;
            MBCoinAddAllExec(1, a68, a68, 1, 1, 0, 0, a58);
            for (i = 0; (u32)i <= 90; i++) {
                Hu3DMotionCalc(MBModelIDGet(work->modelId));
                fn_1_78A8(work, angle);
                HuPrcVSleep();
            }
            work->flagA = 0;
            work->flagC = 0;
        } else {
            pr = pairs[MBRandMod(m)];
            MBPlayerCommonMotionCreate(pr[0], 0x11);
            MBPlayerPosGet(pr[0], &playerPos);
            PSVECSubtract(&base, &playerPos, &diff);
            MBMotionShiftSet(work->modelId, 1, 0.0f, 8.0f, 0x40000001);
            MBPlayerRotateStart(pr[0], 180.0 * (atan2(diff.x, diff.z) / M_PI), 12);
            while (!MBPlayerRotateCheck(pr[0])) {
                HuPrcVSleep();
            }
            MBPlayerMotionShiftSet(pr[0], 0x11, 0.0f, 4.0f, 0);
            MBAudFXPlay(0x454);
            HuPrcSleep(12);
            masu = fn_1_74F8(toMasu);
            MBMasuPosGet(masu, &pos);
            PSVECSubtract(&pos, &dst, &diff);
            PSVECScale(&diff, &diff, 0.5f);
            PSVECAdd(&dst, &diff, &dst);
            MBModelDispSet(*(s16 *)((u8 *)work + 0x0A), TRUE);
            MBModelRotSet(*(s16 *)((u8 *)work + 0x0A), 0.0f, 0.0f, 0.0f);
            MBPlayerStatusEffReset(pr[0]);
            MBMotionShiftSet(work->modelId, 2, 0.0f, 8.0f, 0x40000001);
            MBPlayerMotionShiftSet(pr[0], 1, 0.0f, 4.0f, 0x40000001);
            MBPlayerRotateStart(pr[0], 0, 15);
            work->flagA = 1;
            for (i = 0; (u32)i < 30; i++) {
                t = i / 30.0f;
                angle = MBAngleEaseOut(rotStart, rotEnd, t);
                if ((u32)i == 24) {
                    MBModelDispSet(*(s16 *)((u8 *)work + 0x0A), FALSE);
                }
                pos.y = 150.0f + playerPos.y + 100.0f * (2.5f * MBSinDeg(180.0f * t));
                MBModelPosSet(*(s16 *)((u8 *)work + 0x0A), playerPos.x, pos.y, playerPos.z);
                MBModelRotGet(*(s16 *)((u8 *)work + 0x0A), &rot);
                rot.x += 5.0f;
                rot.y += 10.0f;
                MBModelRotSetV(*(s16 *)((u8 *)work + 0x0A), &rot);
                MBModelRotYSet(work->modelId, angle);
                pos.x = base.x + t * (dst.x - base.x);
                pos.y = base.y + t * (dst.y - base.y) + 100.0f * (3.0f * MBSinDeg(180.0f * t));
                pos.z = base.z + t * (dst.z - base.z);
                MBModelPosSetV(work->modelId, &pos);
                fn_1_78A8(work, angle);
                HuPrcVSleep();
            }
            work->flagA = 0;
            work->flagB = 1;
            work->flagC = 0;
            MBPlayerCommonMotionKill(pr[0], 0x11);
        }
    }

    masuFlag = MBMasuFlagGet(toMasu);
    *(s16 *)((u8 *)work + 0x0E) = toMasu;
}

void W03NpcIdleMain(void)
{
    int step[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    void *work;
    int i;
    float scale;

    work = HuPrcCurrentGet()->property;
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerCommonMotionCreate(i, 14);
    }
    W03StarHost.unk0C = 0;
    W03StarHost.unk54 = 0;
    while (TRUE) {
        for (i = 0; i < MBPlayerNum; i++) {
            switch (step[i]) {
                case 0:
                    if ((lbl_1_bss_21BC & (1 << i)) && step[i] == 0) {
                        MBPlayerMotionSet(i, 14, 0);
                        MBPlayerMotionStartEndSet(i, -1.0f, 10.0f);
                        step[i] = 1;
                    }
                    break;
                case 1:
                    if (lbl_1_bss_21B8 != 0) {
                        MBPlayerMotionStartEndSet(i, -1.0f, MBPlayerMotionMaxTimeGet(i));
                        MBPlayerMotionTimeSet(i, 50.0f);
                        step[i]++;
                    }
                    break;
                case 2:
                    if (MBPlayerMotionEndCheck(i)) {
                        MBPlayerMotionSet(i, 1, 0x40000001);
                        step[i]++;
                    }
                    break;
            }
        }
        if (W03StarHost.unk58 != 0) {
            switch (W03StarHost.unk0C) {
                case 0:
                    if (W03StarHost.unk54 != 0 && W03StarHost.unk0C == 0) {
                        int party = (*(u8 *)&GwSystem >> 7) & 1;
                        if (!party) {
                            W03StarHost.unk18 = 0;
                        } else {
                            MBMotionSet(W03StarHost.modelId, 6, 0);
                            MBMotionStartEndSet(W03StarHost.modelId, -1, 10);
                        }
                        W03StarHost.unk0C = 1;
                    }
                    break;
                case 1:
                    if (lbl_1_bss_21B8 != 0) {
                        int party = (*(u8 *)&GwSystem >> 7) & 1;
                        if (party) {
                            MBMotionStartEndSet(W03StarHost.modelId, -1, MBMotionMaxTimeGet(W03StarHost.modelId));
                            MBMotionTimeSet(W03StarHost.modelId, 50.0f);
                        }
                        W03StarHost.unk0C++;
                        W03StarHost.unk18 = 0;
                    } else {
                        int party = (*(u8 *)&GwSystem >> 7) & 1;
                        if (!party) {
                            scale = W03StarHost.unk18 / 30.0f;
                            W03StarHost.unk18++;
                            if (scale >= 1.0f) {
                                scale = 1.0f;
                            }
                            MBModelScaleSet(W03StarHost.modelId, 1.0f, 1.02f - scale, 1.0f);
                        }
                    }
                    break;
                case 2: {
                    int party = (*(u8 *)&GwSystem >> 7) & 1;
                    if (!party) {
                        float sc;
                        scale = W03StarHost.unk18 / 18.0f;
                        W03StarHost.unk18++;
                        if (scale >= 1.0f) {
                            scale = 1.0f;
                            W03StarHost.unk0C++;
                        }
                        sc = scale + MBSinDeg(180.0f * scale);
                        MBModelScaleSet(W03StarHost.modelId, 1.0f, sc, 1.0f);
                    } else if (MBMotionEndCheck(W03StarHost.modelId)) {
                        MBMotionSet(W03StarHost.modelId, 1, 0x40000001);
                        W03StarHost.unk0C++;
                    }
                    break;
                }
            }
        }
        HuPrcVSleep();
    }
}

void fn_1_6E24(void)
{
    W03WALKWORK *work = HuPrcCurrentGet()->property;
    MBEFFECT *effect;
    HuVecF pos;
    int i;

    while (TRUE) {
        if ((MBMotionGet(work->modelId) == 2 && MBMotionTimeGet(work->modelId) == 12.0f
                && MBModelDispGet(work->modelId) == TRUE            && !work->flagA)
            || work->flagB) {
            for (i = 0; i < 8; i++) {
                effect = Hu3DData[W03NpcEffectMdl[i]].hookData;
                if (effect->mode == 0) {
                    break;
                }
            }
            if (i < 8) {
                Hu3DModelAttrReset(W03NpcEffectMdl[i], 1);
                MBModelPosGet(work->modelId, &pos);
                Hu3DModelPosSetV(W03NpcEffectMdl[i], &pos);
            }
            work->flagB = FALSE;
            MBAudFXPlay(0x377);
        }
        if (work->flagD) {
            fn_1_78A8(work, MBModelRotYGet(work->modelId));
        }
        HuPrcVSleep();
    }
}

void fn_1_6F84(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix)
{
    GXColor color = { 255, 255, 192, 192 };
    MBEFFECTDATA *particle;
    int index;
    int activeCount;
    float angle;
    float radius;

    if (effect->mode == 0) {
        particle = effect->data;
        for (index = 0; index < effect->num; index++, particle++) {
            angle = 360.0f * W03RANDF();
            radius = 100.0f * (0.5f * W03RANDF());
            particle->pos.x = radius * MBCosDeg(angle);
            particle->pos.y = 0.0f;
            particle->pos.z = radius * MBSinDeg(angle);
            particle->vel.x = 100.0f * (10.0f * MBCosDeg(angle));
            particle->vel.y = 0.0f;
            particle->vel.z = 100.0f * (10.0f * MBSinDeg(angle));
            particle->scale = 200.0f + 20.0f * W03RANDF();
            particle->animTime = 0.0f;
            particle->animSpeed = 0.5f;
            particle->animNo = 0;
            particle->dispF = TRUE;
            particle->pauseF = FALSE;
            particle->color = color;
        }
        effect->mode = 1;
    }
    activeCount = 0;
    particle = effect->data;
    for (index = 0; index < effect->num; index++, particle++) {
        if (!particle->pauseF) {
            particle->pos.x += (1.0f / 60.0f) * particle->vel.x;
            particle->pos.y += (1.0f / 60.0f) * particle->vel.y;
            particle->pos.z += (1.0f / 60.0f) * particle->vel.z;
            particle->vel.x *= 0.9f;
            particle->vel.y *= 0.9f;
            particle->vel.z *= 0.9f;
            activeCount++;
        }
    }
    if (activeCount == 0) {
        effect->mode = 0;
        Hu3DModelAttrSet(effect->modelId, 1);
    }
}

void W03NpcKill(void)
{
    W03SPACEMDL *list;
    int i;

    if (W03SpaceMdlTbl) {
        list = W03SpaceMdlTbl;
        HuMemDirectFree(list);
        W03SpaceMdlTbl = NULL;
    }
    for (i = 0; i < 8; i++) {
        MBEffectKill(W03NpcEffectMdl[i]);
    }
    HuSprAnimKill(W03NpcEffectAnim);
}

int W03StarSpaceDistGet(int playerNo, s16 masuId)
{
    int i;
    int end;
    int best = 9999;
    int grp;
    s16 grpMasu;
    int team;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        team = (*((u8 *)GwPlayer + playerNo * 0x110 + 0xE) >> 5) & 3;
        if (i == team) {
            continue;
        }
        grp = MBPlayerGrpPlayerGet(i);
        if (MBPlayerStarGet(grp) != 0 && (lbl_1_bss_21BC & (1 << grp)) == 0) {
            grpMasu = W03PLAYER_MASU(grp);
            end = MBMasuIdSearchEnd(masuId, grpMasu, 1, 1);
            if (best > end) {
                best = end;
            }
        }
    }
    if (W03StarHost.unk58 != 0) {
        end = MBMasuIdSearchEnd(masuId, W03StarHost.masuId, 1, 1);
        if (best > end) {
            best = end;
        }
    }
    return best;
}

s16 fn_1_74F8(s16 masuId)
{
    s16 pathTbl[5];
    s16 candTbl[5];
    int pathNum;
    int candNum;
    int numBest;
    u32 moveFlag;
    int playerNo;
    u32 flag;
    int i;
    int bestAll;
    int best;
    s16 sel;
    s16 id;

    candNum = 0;
    pathNum = MBMasuPathNoLoopCheck(masuId, pathTbl);
    moveFlag = MBMasuMoveFlagGet(masuId);
    if (moveFlag & 0x4000) {
        return pathTbl[1];
    }
    for (i = 0; i < pathNum; i++) {
        moveFlag = (u16)MBMasuMoveFlagGet(pathTbl[i]);
        flag = MBMasuFlagGet(pathTbl[i]);
        if ((moveFlag & (u16)MBBranchMoveFlagGet()) == 0 && (flag & MBBranchFlagGet()) == 0) {
            candTbl[candNum++] = pathTbl[i];
        }
    }
    if (candNum == 1) {
        return candTbl[0];
    }
    bestAll = 9999;
    numBest = 0;
    playerNo = GwSystem.turnPlayerNo;
    for (i = 0; i < candNum; i++) {
        id = candTbl[i];
        best = W03StarDistGet(playerNo, id);
        if (bestAll > best) {
            sel = candTbl[i];
            bestAll = best;
            numBest++;
        }
    }
    if (numBest < 1) {
        sel = candTbl[MBRandMod(candNum)];
    }
    return sel;
}

s16 W03MasuAdvance(s16 masuId, int num)
{
    while (num != 0) {
        masuId = fn_1_74F8(masuId);
        if (MBMasuDispCheck(masuId)) {
            num--;
        }
    }
    return masuId;
}

s16 W03MasuNextGet(int playerNo, s16 masuId)
{
    s16 linkTbl[10];
    int linkNum;
    s16 out[2];
    u32 moveFlag;

    linkNum = MBMasuPathNoLoopCheck(masuId, linkTbl);
    moveFlag = MBMasuMoveFlagGet(masuId);
    if (moveFlag & 0x4000) {
        return linkTbl[1];
    }
    W03BranchEvent(playerNo, out);
    return out[0];
}

void W03VecLerp(Vec *from, Vec *to, Vec *out, float t)
{
    Vec diff;

    PSVECSubtract(to, from, &diff);
    PSVECScale(&diff, &diff, t);
    PSVECAdd(from, &diff, out);
}

void fn_1_78A8(W03WALKWORK *work, float rot)
{
    HuVecF base;
    HuVecF pos;
    float sinV;
    float cosV;
    int i;

    Hu3DMotionCalc(MBModelIDGet(work->modelId));
    sinV = MBSinDeg(rot);
    cosV = MBCosDeg(rot);
    Hu3DModelObjPosGet(MBModelIDGet(work->modelId), "itemhook_C", &base);
    if (work->playerNum == 1) {
        MBPlayerPosSetV(work->playerTbl[0], &base);
        MBPlayerRotYSet(work->playerTbl[0], rot);
    } else {
        for (i = 0; i < work->playerNum; i++) {
            pos = base;
            pos.x += cosV * W03NpcRiderOfs[i][0];
            pos.z += sinV * W03NpcRiderOfs[i][1];
            MBPlayerPosSetV(work->playerTbl[i], &pos);
            MBPlayerRotYSet(work->playerTbl[i], rot);
        }
    }
}

void W03BridgeCreate(void)
{
    static int bridgeEventTbl[2] = { 2, 5 };
    int i;
    int mdl;
    u32 eventBit;
    s16 masuId;
    HuVecF pos;

    for (i = 0; i < 2; i++) {
        mdl = MBModelCreate(0xF3002A, NULL, FALSE);
        W03BoardWork.mdl210[i] = mdl;
        mdl = MBModelCreate(0xF3002B, NULL, FALSE);
        W03BoardWork.mdl218[i] = mdl;
        MBMotionTimeSet(mdl, 0.0f);
        MBMotionSpeedSet(mdl, 0.0f);
        MBModelHookSet(W03BoardWork.mainMdl, W03BridgeHookTbl[i], mdl);
    }
    mdl = MBModelCreate(0xF3002C, NULL, FALSE);
    W03BoardWork.mdl220 = mdl;
    MBMotionTimeSet(mdl, 0.0f);
    MBMotionSpeedSet(mdl, 0.0f);
    MBModelDispSet(mdl, FALSE);
    MBModelLayerSet(mdl, 3);
    W03BoardWork.mdl224 = MBModelCreate(0xF3002D, NULL, FALSE);
    for (i = 0; i < 2; i++) {
        W03BoardWork.mdl228[i] = MBModelCreate(0xF3002E, NULL, FALSE);
        eventBit = MBMasuEventBitGet(bridgeEventTbl[i], 0xE00);
        masuId = MBMasuFlagMatchFindPath(-1, eventBit, 0xE00);
        MBMasuPosGet(masuId, &pos);
        MBModelPosSetV(W03BoardWork.mdl228[i], &pos);
    }
    fn_1_7C38();
}

void fn_1_7C38(void)
{
    s16 masuList[16];
    int count;
    int diff;
    int i;

    if (W03SaveWork->unk0C == -1) {
        return;
    }
    diff = GwSystem.turnNo - W03SaveWork->unk0C;
    for (i = 0; i < 2; i++) {
        W03ShopTbl[i].modelId = MBShopMasuModelGet(W03ShopTbl[i].masuId);
    }
    if (diff == 0 || diff == 1 || diff == 2) {
        count = MBMasuFlagTblGet(0xE00, masuList);
        for (i = 0; i < count; i++) {
            MBMasuFlowerSkipSet(masuList[i], FALSE);
        }
        MBBranchFlagSet(0xE00);
        MBModelDispSet(W03BoardWork.mdl224, FALSE);
    }
    switch (diff) {
        case 0:
            for (i = 0; i < 2; i++) {
                MBMotionTimeSet(W03BoardWork.mdl218[i], 70.0f);
                MBMotionSpeedSet(W03BoardWork.mdl218[i], 0.0f);
                MBModelDispSet(W03BoardWork.mdl228[i], FALSE);
                MBModelDispSet(W03ShopTbl[i].modelId, FALSE);
            }
            break;
        case 1:
            for (i = 0; i < 2; i++) {
                MBMotionTimeSet(W03BoardWork.mdl218[i], 80.0f);
                MBMotionSpeedSet(W03BoardWork.mdl218[i], 0.0f);
                MBModelDispSet(W03BoardWork.mdl228[i], FALSE);
                MBModelDispSet(W03ShopTbl[i].modelId, FALSE);
            }
            break;
        case 2:
            for (i = 0; i < 2; i++) {
                MBMotionTimeSet(W03BoardWork.mdl218[i], 90.0f);
                MBMotionSpeedSet(W03BoardWork.mdl218[i], 0.0f);
                MBModelDispSet(W03BoardWork.mdl228[i], FALSE);
                MBModelDispSet(W03ShopTbl[i].modelId, TRUE);
            }
            break;
        case 3:
            for (i = 0; i < 2; i++) {
                MBMotionTimeSet(W03BoardWork.mdl218[i], 0.0f);
                MBMotionSpeedSet(W03BoardWork.mdl218[i], 0.0f);
            }
            count = MBMasuFlagTblGet(0xE00, masuList);
            for (i = 0; i < count; i++) {
                MBMasuFlowerSkipSet(masuList[i], TRUE);
            }
            MBModelDispSet(W03BoardWork.mdl224, TRUE);
            for (i = 0; i < 2; i++) {
                MBModelDispSet(W03BoardWork.mdl228[i], TRUE);
            }
            MBBranchFlagReset(0xE00);
            for (i = 0; i < 2; i++) {
                MBModelDispSet(W03BoardWork.mdl218[i], TRUE);
                MBMotionSpeedSet(W03BoardWork.mdl218[i], 0.0f);
                MBMotionTimeSet(W03BoardWork.mdl218[i], 0.0f);
                MBModelHookSet(W03BoardWork.mainMdl, W03BridgeHookTbl[i], W03BoardWork.mdl218[i]);
            }
            break;
    }
}

void W03BridgeKill(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (W03BoardWork.mdl210[i] != -1) {
            MBModelKill(W03BoardWork.mdl210[i]);
        }
        if (W03BoardWork.mdl218[i] != -1) {
            MBModelKill(W03BoardWork.mdl218[i]);
        }
    }
    if (W03BoardWork.mdl220 != -1) {
        MBModelKill(W03BoardWork.mdl220);
    }
    if (W03BoardWork.mdl224 != -1) {
        MBModelKill(W03BoardWork.mdl224);
    }
    for (i = 0; i < 2; i++) {
        if (W03BoardWork.mdl228[i] != -1) {
            MBModelKill(W03BoardWork.mdl228[i]);
        }
    }
}

/* Creates the six quicksand pits and the two quicksand hook models. */
void W03SandCreate(void)
{
    Vec pos;
    Mtx mtx;
    Vec emitPos;
    int mdl;
    int i;
    int eventBit;

    for (i = 0; i < 6; i++) {
        W03BoardWork.mdl20[i] = MBModelCreate(0xF3000A, NULL, FALSE);
        eventBit = MBMasuEventBitGet(i + 1, 0x7000);
        W03SandMasuId[i] = MBMasuFlagMatchFindPath(-1, eventBit, 0x7000);
        MBMasuPosGet(W03SandMasuId[i], &pos);
        MBModelPosSetV(W03BoardWork.mdl20[i], &pos);
    }
    for (i = 0; i < 2; i++) {
        mdl = MBModelCreate(0xF3000B, NULL, FALSE);
        W03BoardWork.mdl38[i] = mdl;
        MBModelHookSet(W03BoardWork.mainMdl, W03SandHookTbl[i], mdl);
        MBMotionTimeSet(mdl, 0.0f);
        MBMotionSpeedSet(mdl, 1.0f);
        MBModelAttrSet(mdl, 0x40000001);
        Hu3DMotionCalc(MBModelIDGet(W03BoardWork.mainMdl));
        Hu3DModelObjMtxGet(MBModelIDGet(W03BoardWork.mainMdl), W03SandHookTbl[i], mtx);
        emitPos.x = mtx[0][3];
        emitPos.y = mtx[1][3];
        emitPos.z = mtx[2][3];
        lbl_1_bss_1FFC[i] = MBAudFXObjEmitterPlay(0x4A1, &emitPos);
        if (lbl_1_bss_1FFC[i] & MB_AUD_FXNO_DEFER) {
            MBAudFXObjRefSet(lbl_1_bss_1FFC[i], &lbl_1_bss_1FFC[i]);
        }
    }
}

void W03SandEvent(int playerNo, s16 masuId)
{
    static HuVecF rollTbl[6] = { { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { -1.0f, 0.0f, 0.0f } };
    static float rotTbl[6] = { 180.0f, 90.0f, 0.0f, 0.0f, -90.0f, 180.0f };
    static HuVecF moveTbl[6] = { { 0.0f, 0.0f, -450.0f }, { 450.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 450.0f }, { 0.0f, 0.0f, 450.0f }, { -450.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -450.0f } };
    static float viewZoom = 4500.0f;
    s16 mdlId;
    HuVecF posA[8];
    s32 j;
    HuVecF offs[8];
    HuVecF posB[8];
    Mtx mtx;
    HuVecF mdlPos[3];
    s32 m;
    HuVecF mdlRot[3];
    float rot[8];
    s16 pathA;
    s16 mainId;
    s16 eff;
    float t;
    s16 *data;
    s32 k;
    s32 flag;
    s32 val;
    s32 split;
    s32 other;
    s32 nRot;
    s32 cntF;
    s32 sfx;
    ANIMDATA *anim;
    ANIMDATA *anim2;
    s32 slot[8];
    s32 base;
    float f26;
    float f30;
    s32 rotI[8];
    s32 motId[8];
    s16 ids[9];
    s16 idsB[8];
    s16 pathB;
    HuVecF p;
    s16 eff2;
    s32 which;
    HuVecF vec2;
    s32 i;
    HuVecF camOfs;
    float f25;
    float f29;
    float f28;
    HuVecF vec;
    s32 rotPlayers[2];
    s32 cnt;
    s32 cntB;
    float f27;

    cnt = 0;
    cntB = 0;
    for (i = 0; i < 8; i++) {
        ids[i] = -1;
        idsB[i] = -1;
        slot[i] = -1;
        rot[i] = 0.0f;
    }
    ids[8] = -1;

    other = MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        nRot = 2;
    } else {
        nRot = 1;
    }
    rotPlayers[0] = playerNo;
    rotPlayers[1] = other;

    flag = MBMasuFlagGet(masuId);
    val = MBMasuEventValueGet(flag, 0x7000);

    if (val < 4) {
        base = 0;
        split = 3;
        which = 1;
        pathA = MBMasuFlagFindPath(-1, 0x20000);
        pathB = MBMasuFlagFindPath(-1, 0x10000);
        f26 = 180.0f;
        camOfs.y = -150.0f;
        f25 = 3500.0f;
    } else {
        base = 3;
        split = 0;
        which = 0;
        pathA = MBMasuFlagFindPath(-1, 0x10000);
        pathB = MBMasuFlagFindPath(-1, 0x20000);
        f26 = 0.0f;
        camOfs.y = 50.0f;
        f25 = 3000.0f;
    }

    for (i = base; i < base + 3; i++) {
        for (k = 0; k < MBPlayerNum; k++) {
            if (W03PLAYER_MASU(k) == W03SandMasuId[i]) {
                MBPlayerPosFixSnapSet(k, 0);
                ids[cnt] = k;
                slot[cnt] = i;
                MBPlayerPosGet(k, &posA[cnt]);
                cnt++;
            }
        }
    }

    for (i = split; i < split + 3; i++) {
        for (k = 0; k < MBPlayerNum; k++) {
            if (W03PLAYER_MASU(k) == W03SandMasuId[i]) {
                MBPlayerPosFixSnapSet(k, 0);
                idsB[cntB] = k;
                cntB++;
            }
        }
    }

    anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x2B0003), 0x10000000, 2));
    HuSprAnimLock(anim);
    eff = MBEffectCreate(anim, 0x20);
    Hu3DModelLayerSet(eff, 5);
    MBEffectHookSet(eff, W03SandEffectA);
    Hu3DModelAttrSet(eff, 1);
    lbl_1_bss_B4 = 0;

    for (i = 0; i < cnt; i++) {
        motId[i] = MBPlayerMotionCreate(ids[i], 0xB0000E);
        MBPlayerCommonMotionCreate(ids[i], 0x14);
        MBPlayerCommonMotionCreate(ids[i], 0x0B);
        MBPlayerCommonMotionCreate(ids[i], 0x1C);
    }

    for (i = base, k = 0; i < base + 3; i++, k++) {
        MBModelPosGet(W03BoardWork.mdl20[i], &mdlPos[k]);
        MBModelRotGet(W03BoardWork.mdl20[i], &mdlRot[k]);
    }

    MBStatusDispSetAll(FALSE);

    for (i = 0; i < nRot; i++) {
        MBPlayerRotateStart(rotPlayers[i], 0, 15);
    }
    while (!MBPlayerRotateCheck(rotPlayers[0])) {
        HuPrcVSleep();
    }

    for (i = 0; i < cnt; i++) {
        MBPlayerMotionShiftSet(ids[i], 4, 0.0f, 8.0f, 0);
    }

    MBMotionSpeedSet(W03BoardWork.mdl38[0], 2.0f);
    MBMotionSpeedSet(W03BoardWork.mdl38[1], 2.0f);

    mainId = MBModelIDGet(W03BoardWork.mainMdl);
    if (which == 0) {
        Hu3DModelObjMtxGet(mainId, W03SandHookTbl[1], mtx);
    } else if (which == 1) {
        Hu3DModelObjMtxGet(mainId, W03SandHookTbl[0], mtx);
    }
    vec.x = mtx[0][3];
    vec.y = mtx[1][3];
    vec.z = mtx[2][3];

    data = W03HookDataGet(eff);
    *data = 0;
    Hu3DModelPosSet(eff, vec.x, vec.y - 250.0f, vec.z);
    Hu3DModelAttrReset(eff, 1);
    lbl_1_bss_B4 = 1;
    MBCameraQuakeSet(0x186, 100.0f);
    sfx = MBAudFXPlay(0x4A2);

    while (!MBPlayerMotionEndCheck(playerNo)) {
        HuPrcVSleep();
    }

    for (i = 0; i < cnt; i++) {
        MBPlayerMotionShiftSet(ids[i], 0x14, 0.0f, 8.0f, 0x40000001);
        omVibrate(ids[i], 0x96, 4, 4);
    }

    MBCameraFocusPlayerSet(-1);
    if (MBCameraViewNoGet() != 2) {
        MBCameraPosViewSet(NULL, NULL, NULL, 3000.0f, -1.0f, 60);
    }

    cntF = 0;
    for (i = 0; i < 300U; i++) {
        t = (float)i / 300.0f;
        f29 = (float)i / 12.0f;
        if (f29 >= 1.0f) {
            f29 = 1.0f;
        }
        if (t >= 0.6f) {
            f30 = (float)cntF / 60.0f;
            if (f30 >= 1.0f) {
                f30 = 1.0f;
            }
            cntF++;
        }
        if (t >= 0.8f) {
            lbl_1_bss_B4 = 0;
        }

        for (k = 0; k < cnt; k++) {
            rot[k] = f29 * rotTbl[slot[k]];
            MBPlayerRotYSet(ids[k], rot[k]);
        }

        for (k = base, j = 0; k < base + 3; k++, j++) {
            f28 = (float)(u32)frandmod(20) - 10.0f;
            f27 = (float)(u32)frandmod(20) - 10.0f;

            p.x = mdlPos[j].x + f28;
            p.z = mdlPos[j].z + f27;
            if (t < 0.5f) {
                p.y = mdlPos[j].y;
            } else {
                p.y = mdlPos[j].y - 10.0f * (t - 0.5f) * 100.0f * 2.0f;
                mdlRot[j].x += rollTbl[k].x;
                mdlRot[j].y += rollTbl[k].y;
                mdlRot[j].z += rollTbl[k].z;
            }

            MBModelPosSetV(W03BoardWork.mdl20[k], &p);
            MBModelRotSetV(W03BoardWork.mdl20[k], &mdlRot[j]);
            mdlId = MBModelIDGet(W03BoardWork.mdl20[k]);
            Hu3DModelObjMtxGet(mdlId, "rock_h", mtx);
            MBMasuMtxSet(W03SandMasuId[k], mtx);

            for (m = 0; m < cnt; m++) {
                if (slot[m] == k) {
                    if (t < 0.5f) {
                        p.x = posA[m].x + f28;
                        p.y = posA[m].y;
                        p.z = posA[m].z + f27;
                    } else if (t < 0.6f) {
                        p.x = posA[m].x + f28;
                        p.z = posA[m].z + f27;
                        p.y = posA[m].y - 10.0f * (t - 0.5f) * 100.0f * 2.0f;
                    } else {
                        if (f30 == 0.0f) {
                            posA[m].y -= 10.0f * (t - 0.5f) * 100.0f * 2.0f;
                            MBPlayerMotionShiftSet(ids[m], 0x1C, 0.0f, 4.0f, 0);
                        }
                        p.x = posA[m].x + MBSinDeg(90.0f * f30) * moveTbl[k].x;
                        p.z = posA[m].z + MBSinDeg(90.0f * f30) * moveTbl[k].z;
                        p.y = posA[m].y + 100.0f * (0.5f * MBSinDeg(270.0f * f30)) + 100.0f * (5.0f * MBSinDeg(180.0f + 90.0f * f30));
                    }
                    MBPlayerPosSetV(ids[m], &p);
                }
            }
        }
        HuPrcVSleep();
    }

    if (MBCameraViewNoGet() != 2) {
        MBCameraViewWarp(playerNo, 2);
        MBCameraFocusPlayerSet(-1);
    }
    MBAudFXStop(sfx);

    for (i = 0; i < 6; i++) {
        MBModelDispSet(W03BoardWork.mdl20[i], FALSE);
        MBMasuFlowerSkipSet(W03SandMasuId[i], FALSE);
    }
    for (i = 0; i < cntB; i++) {
        MBPlayerDispSet(idsB[i], FALSE);
    }

    mainId = MBModelIDGet(W03BoardWork.mainMdl);
    Hu3DModelObjMtxGet(mainId, W03SandHookTbl[which], mtx);
    vec2.x = mtx[0][3];
    vec2.y = mtx[1][3] + camOfs.y;
    vec2.z = mtx[2][3];

    for (i = cnt - 1; i > -1; i--) {
        if (MBPlayerMoveFlagTeamCheck(ids[i])) {
            MBPlayerPosFix(ids[i], pathA, TRUE);
        }
        W03PLAYER_MASU(ids[i]) = pathA;
    }
    MBPlayerPosFix2(-2, pathA, TRUE);

    for (i = 0; i < cnt; i++) {
        MBPlayerPosGet(ids[i], &posB[i]);
    }

    for (i = 0; i < cnt; i++) {
        posA[i].x = mtx[0][3] + 100.0f * MBSinDeg(W03RANDF() * 360.0f);
        posA[i].y = mtx[1][3] - 800.0f;
        posA[i].z = mtx[2][3] + 100.0f * MBCosDeg(W03RANDF() * 360.0f);
        PSVECSubtract(&posB[i], &posA[i], &offs[i]);
        MBPlayerPosSetV(ids[i], &posA[i]);
        MBPlayerRotYSet(ids[i], f26);
        rotI[i] = (s32)(-1.0f * (float)(i * 15));
    }

    MBEffectKill(eff);
    HuSprAnimKill(anim);

    anim2 = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x2B0003), 0x10000000, 2));
    HuSprAnimLock(anim2);
    eff2 = MBEffectCreate(anim2, 0x10);
    Hu3DModelLayerSet(eff2, 5);
    MBEffectHookSet(eff2, W03SandEffectB);
    Hu3DModelAttrSet(eff2, 1);

    lbl_1_bss_B0 = 0;
    MBCameraPosViewSet(NULL, NULL, NULL, viewZoom, -1.0f, 60);
    MBCameraMotionWait();
    HuPrcSleep(15);
    MBCameraPosViewSet(&vec2, NULL, NULL, -1.0f, -1.0f, 180);
    MBCameraMotionWait();
    HuPrcSleep(15);
    MBCameraPosViewSet(NULL, NULL, NULL, f25, -1.0f, 60);
    MBCameraMotionWait();

    data = W03HookDataGet(eff2);
    *data = 0;
    Hu3DModelPosSet(eff2, mtx[0][3], mtx[1][3] - 250.0f, mtx[2][3]);
    Hu3DModelAttrReset(eff2, 1);
    lbl_1_bss_B0 = 1;
    sfx = MBAudFXPlay(0x4A2);
    MBCameraQuakeSet(0x5A, 200.0f);
    HuPrcSleep(30);

    i = 0;
    while (i < cnt) {
        for (k = 0; k < cnt; k++) {
            if (rotI[k] == 0) {
                MBPlayerMotionShiftSet(ids[k], motId[k], 0.0f, 8.0f, 0);
                omVibrate(ids[k], 0x14, 4, 4);
            }
            rotI[k]++;
            if (rotI[k] >= 0 && (u32)rotI[k] <= 0x24) {
                t = (float)rotI[k] / 36.0f;
                if (t >= 1.0f) {
                    MBPlayerMotionShiftSet(ids[i], 0x0B, 0.0f, 8.0f, 0x40000001);
                    i++;
                }
                p.x = posA[k].x + t * offs[k].x;
                p.y = posA[k].y + t * offs[k].y + 8.0f * (100.0f * MBSinDeg(180.0f * t));
                p.z = posA[k].z + t * offs[k].z;
                MBPlayerPosSetV(ids[k], &p);
            }
        }
        HuPrcVSleep();
    }

    MBAudFXStop(sfx);
    lbl_1_bss_B0 = 0;
    HuPrcSleep(45);
    MBWipeSpecialFadeInCreate(1, 60);
    MBEffectKill(eff2);
    HuSprAnimKill(anim2);
    MBStatusDispSetAll(TRUE);
    MBMotionSpeedSet(W03BoardWork.mdl38[0], 1.0f);
    MBMotionSpeedSet(W03BoardWork.mdl38[1], 1.0f);

    for (i = 0; i < 6; i++) {
        MBModelDispSet(W03BoardWork.mdl20[i], TRUE);
        MBMasuFlowerSkipSet(W03SandMasuId[i], TRUE);
    }
    for (i = 0; i < cntB; i++) {
        MBPlayerDispSet(idsB[i], TRUE);
    }
    for (i = 0; i < cnt; i++) {
        MBPlayerMotionShiftSet(ids[i], 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerRotYSet(ids[i], 0.0f);
    }
    for (i = 0; i < cntB; i++) {
        MBPlayerMotionShiftSet(idsB[i], 1, 0.0f, 8.0f, 0x40000001);
    }

    for (i = base, k = 0; i < base + 3; i++, k++) {
        MBModelPosSetV(W03BoardWork.mdl20[i], &mdlPos[k]);
        MBModelRotSet(W03BoardWork.mdl20[i], 0.0f, 0.0f, 0.0f);
        mdlId = MBModelIDGet(W03BoardWork.mdl20[i]);
        Hu3DModelObjMtxGet(mdlId, "rock_h", mtx);
        MBMasuMtxSet(W03SandMasuId[i], mtx);
    }

    MBCameraViewWarp(playerNo, 1);
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcVSleep();

    for (i = 0; i < cnt; i++) {
        MBPlayerMotionKill(ids[i], motId[i]);
        MBPlayerCommonMotionKill(ids[i], 0x14);
        MBPlayerCommonMotionKill(ids[i], 0x0B);
        MBPlayerCommonMotionKill(ids[i], 0x1C);
        MBPlayerPosFixSnapSet(ids[i], TRUE);
    }
    for (i = 0; i < cntB; i++) {
        MBPlayerPosFixSnapSet(idsB[i], TRUE);
    }
}

void W03SandKill(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (W03BoardWork.mdl20[i] != -1) {
            MBModelKill(W03BoardWork.mdl20[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        if (W03BoardWork.mdl38[i] != -1) {
            MBModelKill(W03BoardWork.mdl38[i]);
        }
    }
}

/* Creates the models of the hammer/hit event (killed by W03HammerKill). */
void W03HammerCreate(void)
{
    static float ofsTbl[3] = { 0.0f, -1.0f, 1.0f };
    int hmdl;
    Vec pos;
    Mtx mtx;
    int num;
    int p;
    int i;
    int mdl;

    hmdl = MBModelIDGet(W03BoardWork.mainMdl);
    Hu3DModelObjMtxGet(hmdl, "cobra_h1", mtx);
    pos.x = mtx[0][3];
    pos.y = mtx[1][3];
    pos.z = mtx[2][3];
    if (GWTeamFGet()) {
        num = 2;
    } else {
        num = 1;
    }
    for (p = 0; p < num; p++) {
        for (i = 0; i < 3; i++) {
            W03HammerTargetTbl[p][i].mdl = MBModelCreate(0xF3001D, NULL, TRUE);
        }
        W03BoardWork.mdl170[p] = mdl = MBModelCreate(0xF30012, NULL, FALSE);
        MBModelDispSet(mdl, FALSE);
        for (i = 0; i < 3; i++) {
            W03BoardWork.mdl178[p][i] = mdl = MBModelCreate(0xF30013 + i, NULL, TRUE);
            MBModelPosSet(mdl, pos.x + 100.0 * (1.65 * ofsTbl[i]), pos.y, pos.z);
            if (p == 1) {
                MBModelDispSet(mdl, FALSE);
            }
            W03BoardWork.mdl190[p][i] = mdl = MBModelCreate(0xF30016 + i, NULL, TRUE);
            MBModelDispSet(mdl, FALSE);
        }
        W03BoardWork.mdl1A8[p] = mdl = MBModelCreate(0xF3001E, W03HammerHostMotTbl, FALSE);
        MBModelDispSet(mdl, FALSE);
        W03BoardWork.mdl1B4[p] = mdl = MBModelCreate(0xF3001B, NULL, FALSE);
        MBModelDispSet(mdl, FALSE);
        W03BoardWork.mdl1BC[p] = mdl = MBModelCreate(0xF3001C, NULL, FALSE);
    }
    W03BoardWork.mdl1B0 = mdl = MBModelCreate(0xF3001A, NULL, FALSE);
    MBModelPosSet(mdl, pos.x, pos.y, 300.0f + pos.z);
}

void W03HammerEvent(int playerNo, s16 masuId)
{
    static int coinTbl[4] = { 5, 6, 8, 10 };
    static HuVecF holeOfs[3] = { { 0.0f, 0.0f, 1.65f }, { -1.65f, 0.0f, 0.0f }, { 1.65f, 0.0f, 0.0f } };
    static HuVecF sideOfs[2] = { { -3.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, 0.0f } };
    static float ofsTbl[3] = { 0.0f, -1.0f, 1.0f };
    static HuVecF viewPos = { 3311.2f, 913.2f, -939.1f };
    static float viewZoom = 2000.0f;
    static HuVecF viewRot = { -23.0f, 0.0f, 0.0f };
    static HuVecF masuViewRot = { -35.0f, 0.0f, 0.0f };
    W03HITWORK hitWork[2];
    Mtx mtx;
    HuVecF posP[2];
    int mot[2][2];
    char msg[16];
    HuVecF tmpPos;
    HuVecF pos;
    HuVecF nodePos;
    HuVecF rotV;
    int players[2];
    int ctype[2];
    int hit[2];
    int flag[2];
    int cobra;
    int choice;
    int a;
    int b;
    int shuf;
    int sec;
    int tmp;
    int i;
    int j;
    W03HAMMERMDL *hm;
    int win;
    int numPlayers;
    int cnt;
    GMESID mes;
    int k;
    int timer;
    int res;
    int winner;
    int total;
    int mdl;
    int done;
    float t;
    extern s32 MBPlayerNum;

    MBPlayerStopWait(playerNo);
    tmp = (s16)MBPlayerOtherGet(playerNo);
    if (tmp >= 0) {
        numPlayers = 2;
    } else {
        numPlayers = 1;
    }
    players[0] = playerNo;
    players[1] = tmp;

    for (i = 0; i < 2; i++) {
        flag[i] = 0;
    }

    for (i = 0; i < numPlayers; i++) {
        MBPlayerRotateStart(players[i], 180, 15);
    }
    while (!MBPlayerRotateCheck(players[0])) {
        HuPrcVSleep();
    }

    MBStatusDispSetAll(0);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }

    MBStatusDispFocusSet(W03GrpGet(playerNo), 1);

    MBModelPosGet(W03BoardWork.mdl1B0, &pos);
    MBModelDispSet(W03BoardWork.mdl1A8[0], TRUE);
    MBMotionSet(W03BoardWork.mdl1A8[0], 1, 0);

    for (i = 0; (u32)i <= 18; i++) {
        t = (float)i / 18.0f;
        MBModelPosSet(W03BoardWork.mdl1A8[0], pos.x, pos.y + (100.0f * 0.6f) * t, pos.z);
        HuPrcVSleep();
    }

    MBMotionShiftSet(W03BoardWork.mdl1A8[0], 2, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(30);
    MBAudFXPlay(0x327);

    win = MBWinCreateChoice(2, 0x150007, 0x17, 0);
    if (W03COMF(playerNo)) {
        MBComChoiceUpSet();
    }
    MBWinWait(win);
    choice = MBWinChoiceGet(win);

    if (choice == 1 || choice == -1) {
        MBStatusDispFocusSet(W03GrpGet(playerNo), 0);
        while (!MBStatusMoveCheck(W03GrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(1);
        HuPrcSleep(10);
        lbl_1_bss_8 = 1;
        return;
    }

    if ((((u8 *)&GwSystem)[2] >> 5 & 1) == 0 && MBPlayerPlayerCheck(playerNo)) {
        MBWipeSpecialFadeInCreate(1, 60);
        MBModelDispSet(W03BoardWork.mdl1A8[0], FALSE);
        for (i = 0; i < numPlayers; i++) {
            MBPlayerRotYSet(players[i], 0.0f);
        }
        MBWipeSpecialFadeOutCreate(1, 60);

        total = 0;
        for (i = 0; i < numPlayers; i++) {
            ctype[i] = (((u8 *)&GwPlayer[players[i]])[0x00] >> 6) & 3;
            total += MBRandMod(3) + coinTbl[ctype[i]];
        }

        if (numPlayers == 2 && ctype[0] == 3 && ctype[1] == 3) {
            if (MBRandMod(100) < 10) {
                W03CoinOne(W03GrpGet(playerNo));
            } else {
                W03CoinGain(W03GrpGet(playerNo), total);
            }
        } else {
            W03CoinGain(W03GrpGet(playerNo), total);
        }

        for (i = 0; i < numPlayers; i++) {
            MBPlayerMotionShiftSet(players[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay((((u8 *)&GwPlayer[players[i]])[0x00] >> 1) & 0xF, 0x201);
        }
        while (!MBPlayerMotionEndCheck(players[0])) {
            HuPrcVSleep();
        }
        goto tail;
    }

    MBWipeSpecialFadeInCreate(1, 60);
    for (i = 0; i < numPlayers; i++) {
        mot[i][0] = MBPlayerMotionCreate(players[i], 0xAA0040);
        mot[i][1] = MBPlayerMotionCreate(players[i], 0xAA009F);
        MBPlayerMotionSet(players[i], mot[i][0], 0x40000001);
        MBModelDispSet(W03BoardWork.mdl170[i], TRUE);
        mdl = MBPlayerModelGet(players[i]);
        MBModelHookSet(mdl, "a-itemhook-r", W03BoardWork.mdl170[i]);
        MBPlayerPosGet(players[i], &posP[i]);
    }

    cobra = MBModelIDGet(W03BoardWork.mainMdl);
    Hu3DModelObjMtxGet(cobra, "cobra_h1", mtx);
    nodePos.x = mtx[0][3];
    nodePos.y = mtx[1][3];
    nodePos.z = mtx[2][3];

    if (numPlayers == 1) {
        for (i = 0; i < 3; i++) {
            tmpPos.x = nodePos.x + 100.0f * holeOfs[i].x;
            tmpPos.y = nodePos.y + 100.0f * holeOfs[i].y;
            tmpPos.z = nodePos.z + 100.0f * holeOfs[i].z;
            MBModelPosSetV(W03BoardWork.mdl178[0][i], &tmpPos);
            W03HammerHoleUseF[0][i] = 0;
            W03HammerHolePos[0][i] = tmpPos;
        }
        MBModelDispSet(W03BoardWork.mdl1B4[0], TRUE);
        MBModelPosSetV(W03BoardWork.mdl1B4[0], &nodePos);
        hitWork[0].pos.x = nodePos.x;
        hitWork[0].pos.y = 80.0f + nodePos.y;
        hitWork[0].pos.z = nodePos.z;
        MBPlayerPosSetV(players[0], &hitWork[0].pos);
        MBPlayerRotYSet(players[0], 0.0f);
    } else {
        for (i = 0; i < numPlayers; i++) {
            for (j = 0; j < 3; j++) {
                tmpPos.x = nodePos.x + 100.0f * holeOfs[j].x + 100.0f * sideOfs[i].x;
                tmpPos.y = nodePos.y + 100.0f * holeOfs[j].y + 100.0f * sideOfs[i].y;
                tmpPos.z = nodePos.z + 100.0f * holeOfs[j].z + 100.0f * sideOfs[i].z;
                MBModelPosSetV(W03BoardWork.mdl178[i][j], &tmpPos);
                W03HammerHoleUseF[i][j] = 0;
                W03HammerHolePos[i][j] = tmpPos;
                MBModelDispSet(W03BoardWork.mdl178[i][j], TRUE);
            }
            tmpPos.x = nodePos.x + 100.0f * sideOfs[i].x;
            tmpPos.y = nodePos.y + 100.0f * sideOfs[i].y;
            tmpPos.z = nodePos.z + 100.0f * sideOfs[i].z;
            MBModelDispSet(W03BoardWork.mdl1B4[i], TRUE);
            MBModelPosSetV(W03BoardWork.mdl1B4[i], &tmpPos);
            hitWork[i].pos.x = tmpPos.x;
            hitWork[i].pos.y = 80.0f + tmpPos.y;
            hitWork[i].pos.z = tmpPos.z;
            MBPlayerPosSetV(players[i], &hitWork[i].pos);
            MBPlayerRotYSet(players[i], 0.0f);
        }
    }

    MBModelDispSet(W03BoardWork.mdl1B0, FALSE);

    for (i = 0; i < numPlayers; i++) {
        for (j = 0; j < 2; j++) {
            W03HammerTargetTbl[i][j].unk00 = W03BoardWork.mdl190[i][j];
            W03HammerTargetTbl[i][j].kind = 1;
        }
        W03HammerTargetTbl[i][2].unk00 = W03BoardWork.mdl1A8[i];
        W03HammerTargetTbl[i][2].kind = 2;
        MBModelScaleSet(W03BoardWork.mdl1A8[i], 0.85f, 0.85f, 0.85f);
        for (j = 0; j < 3; j++) {
            W03HammerTargetTbl[i][j].state = 0;
            *(float *)&W03HammerTargetTbl[i][j].unk20 = 0.0f;
            W03HammerTargetTbl[i][j].pos.x = 0.0f;
            W03HammerTargetTbl[i][j].pos.y = 0.0f;
            W03HammerTargetTbl[i][j].pos.z = 0.0f;
            W03HammerTargetTbl[i][j].unk14 = 0;
            W03HammerTargetTbl[i][j].unk10 = 60 + MBRandMod(60);
            W03HammerTargetTbl[i][j].choice = -1;
            W03HammerTargetTbl[i][j].hole = i;
            MBModelDispSet((s16)W03HammerTargetTbl[i][j].unk00, FALSE);
        }
        for (j = 0; j < 10; j++) {
            a = MBRandMod(3);
            b = MBRandMod(3);
            shuf = W03HammerTargetTbl[i][a].hole;
            W03HammerTargetTbl[i][a].hole = W03HammerTargetTbl[i][b].hole;
            W03HammerTargetTbl[i][b].hole = shuf;
        }
    }

    MBCameraPosViewSet(&viewPos, &viewRot, NULL, viewZoom, -1.0f, -1);
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != players[0] && i != players[1]) {
            MBPlayerDispSet(i, FALSE);
        }
    }
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcVSleep();

    MBAudFXPlay(0x327);
    win = MBWinCreate(1, 0x150008, 0x17);
    MBWinWait(win);
    MBAudFXPlay(0x327);
    win = MBWinCreate(1, 0x150009, 0x17);
    MBWinWait(win);
    MBAudFXPlay(0x327);
    win = MBWinCreate(1, 0x15000A, 0x17);
    MBWinWait(win);

    timer = 900;
    sec = 15;
    mes = GMesCreate(1, sec, -1, -1);
    HuSprGrpDrawNoSet(*(s16 *)((u8 *)GMesGet(mes) + 0x3A), 0x20);
    win = MBWinCreateHelp(0x150034);
    MBWinPosSet(win, 0xBC, 0x178);
    MBWinPadTrigInsertMesSet(win, 3, 0);

    for (i = 0; i < numPlayers; i++) {
        hitWork[i].state = 0;
        hitWork[i].dir = 1;
        hitWork[i].rotDelta = hitWork[i].rotStart = 0.0f;
        hitWork[i].timer = hitWork[i].maxTime = 0;
        hitWork[i].rolledF = 0;
        hit[i] = 0;
        if (W03COMF(players[i])) {
            hitWork[i].wait = 60 + MBRandMod(30);
        }
    }

    cnt = 0;
    lbl_1_bss_201C = 0;
    done = 0;
    while (!done) {
        if (mes == -1) {
            if (win != -1) {
                MBWinKill(win);
                win = -1;
            }
            done = 1;
            break;
        }
        for (i = 0; i < numPlayers; i++) {
            if (!W03COMF(players[i])) {
                hitWork[i].xDir = MBPadStkX2(players[i]);
                hitWork[i].zDir = MBPadStkY2(players[i]);
            } else {
                hitWork[i].xDir = hitWork[i].zDir = 0;
                if (--hitWork[i].wait <= 0) {
                    W03HammerComUpdate(players[i], &W03HammerTargetTbl[i][0], &hitWork[i]);
                }
            }

            switch (hitWork[i].state) {
                case 0:
                    if (hitWork[i].xDir < -30 && hitWork[i].dir != 2) {
                        hitWork[i].rotTarget = 270.0f;
                        hitWork[i].dir = 2;
                        hit[i] = 1;
                    } else if (hitWork[i].xDir < -30 && hitWork[i].dir == 2) {
                        hit[i] = 0;
                        hitWork[i].state = 1;
                        hitWork[i].timer = hitWork[i].maxTime = 1;
                    } else if (hitWork[i].xDir > 30 && hitWork[i].dir != 3) {
                        hitWork[i].rotTarget = 90.0f;
                        hitWork[i].dir = 3;
                        hit[i] = 1;
                    } else if (hitWork[i].xDir > 30 && hitWork[i].dir == 3) {
                        hit[i] = 0;
                        hitWork[i].state = 1;
                        hitWork[i].timer = hitWork[i].maxTime = 1;
                    } else if (hitWork[i].zDir < -30 && hitWork[i].dir != 1) {
                        hitWork[i].rotTarget = 0.0f;
                        hitWork[i].dir = 1;
                        hit[i] = 1;
                    } else if (hitWork[i].zDir < -30 && hitWork[i].dir == 1) {
                        hit[i] = 0;
                        hitWork[i].state = 1;
                        hitWork[i].timer = hitWork[i].maxTime = 1;
                    }

                    if (hit[i] != 0) {
                        hitWork[i].rotStart = MBPlayerRotYGet(players[i]);
                        hitWork[i].rotDelta = (float)fmod((double)(hitWork[i].rotTarget - hitWork[i].rotStart), 360.0);
                        if (hitWork[i].rotDelta < 0.0f) {
                            hitWork[i].rotDelta += 360.0f;
                        }
                        if (hitWork[i].rotDelta > 180.0f) {
                            hitWork[i].rotDelta -= 360.0f;
                        }
                        hit[i] = 0;
                        hitWork[i].state = 1;
                        hitWork[i].timer = 0;
                        hitWork[i].maxTime = 4;
                    }
                    break;

                case 1:
                    t = (float)hitWork[i].timer / (float)hitWork[i].maxTime;
                    if (t > 1.0f) {
                        MBAudFXPlay(0x4A0);
                        hitWork[i].state = 2;
                        hitWork[i].timer = 0;
                        hitWork[i].maxTime = 0;
                        MBPlayerMotionShiftSet(players[i], mot[i][1], 0.0f, 4.0f, 0);
                    } else {
                        rotV.x = rotV.z = 0.0f;
                        rotV.y = hitWork[i].rotStart + t * hitWork[i].rotDelta;
                        MBPlayerRotSetV(players[i], &rotV);
                        hitWork[i].timer++;
                    }
                    break;

                case 2:
                    if (MBPlayerMotionEndCheck(players[i])) {
                        hitWork[i].state = 3;
                        hitWork[i].timer = 5;
                        MBPlayerMotionShiftSet(players[i], mot[i][0], 0.0f, 4.0f, 0x40000001);
                    }
                    break;

                case 3:
                    if (--hitWork[i].timer < 0) {
                        hitWork[i].state = 0;
                        hitWork[i].timer = 0;
                    }
                    break;
            }

            W03HammerTargetUpdate(i, (float)timer);
            if (hitWork[i].state == 2) {
                res = W03HammerHitCheck(i, players[i], hitWork[i].dir);
            } else {
                res = -1;
            }
            if (res != -1) {
                MBAudFXPlay(0x49F);
                omVibrate((s16)players[i], 0x14, 4, 4);
            }
            if (res == 1) {
                cnt++;
            } else if (res == 2) {
                MBAudFXPlay(0x328);
                MBMotionShiftSet(W03BoardWork.mdl1A8[i], 3, 0.0f, 4.0f, 0x40000001);
                flag[i] = 1;
            }
            if (flag[i] != 0) {
                done = 1;
                break;
            }
        }

        if (timer >= 0) {
            timer--;
            if (timer >= 0) {
                GMesDispSet(mes, 1, (timer + 59) / 60);
            } else if (mes >= 0) {
                GMesDispSet(mes, 2, -1);
                mes = -1;
            }
        }
        HuPrcVSleep();
    }

    if (win != -1) {
        MBWinKill(win);
        win = -1;
    }
    if (mes >= 0) {
        GMesDispSet(mes, 2, -1);
        mes = -1;
    }
    HuPrcVSleep();

    for (i = 0; i < numPlayers; i++) {
        for (j = 0; j < 3; j++) {
            MBModelPosGet((s16)W03HammerTargetTbl[i][j].unk00, &W03HammerTargetTbl[i][j].pos);
        }
    }

    for (i = 0; (u32)i <= 18; i++) {
        t = (float)i / 18.0f;
        for (j = 0; j < numPlayers; j++) {
            for (k = 0; k < 3; k++) {
                if (flag[j] == 0 || W03HammerTargetTbl[j][k].kind != 2) {
                    tmpPos.x = W03HammerTargetTbl[j][k].pos.x;
                    tmpPos.z = W03HammerTargetTbl[j][k].pos.z;
                    tmpPos.y = W03HammerTargetTbl[j][k].pos.y - 80.0f * MBSinDeg(90.0f * t);
                    MBModelPosSetV((s16)W03HammerTargetTbl[j][k].unk00, &tmpPos);
                }
            }
        }
        HuPrcVSleep();
    }

    if (flag[0] != 0 || flag[1] != 0) {
        if (flag[0] != 0) {
            winner = 0;
        } else if (flag[1] != 0) {
            winner = 1;
        }
        for (i = 0; i < 3; i++) {
            if (W03HammerTargetTbl[winner][i].kind == 2) {
                hm = &W03HammerTargetTbl[winner][i];
                hm->pos = W03HammerHolePos[winner][hm->hole];
            }
        }

        if (hm->state == 1) {
            while ((u32)hm->unk14 < 18) {
                t = (float)hm->unk14 / 18.0f;
                tmpPos.x = hm->pos.x;
                tmpPos.z = hm->pos.z;
                tmpPos.y = hm->pos.y + 115.0f * MBSinDeg(90.0f * t);
                MBModelPosSetV((s16)hm->unk00, &tmpPos);
                MBModelPosSetV((s16)hm->mdl, &tmpPos);
                hm->unk14++;
                HuPrcVSleep();
            }
        } else if (hm->state == 3) {
            while (hm->unk14 > 0) {
                t = (float)hm->unk14 / 18.0f;
                tmpPos.x = hm->pos.x;
                tmpPos.z = hm->pos.z;
                tmpPos.y = hm->pos.y + 115.0f * MBCosDeg(90.0f * t);
                MBModelPosSetV((s16)hm->unk00, &tmpPos);
                MBModelPosSetV((s16)hm->mdl, &tmpPos);
                hm->unk14--;
                HuPrcVSleep();
            }
        }

        MBAudFXPlay(0x327);
        win = MBWinCreate(1, 0x15000D, 0x17);
        MBWinWait(win);
    }

    for (i = 0; i < numPlayers; i++) {
        hitWork[i].rotStart = MBPlayerRotYGet(players[i]);
        hitWork[i].rotDelta = (float)fmod((double)(-hitWork[i].rotStart), 360.0);
        if (hitWork[i].rotDelta < 0.0f) {
            hitWork[i].rotDelta += 360.0f;
        }
        if (hitWork[i].rotDelta > 180.0f) {
            hitWork[i].rotDelta -= 360.0f;
        }
    }

    for (i = 0; (u32)i <= 6; i++) {
        t = (float)i / 6.0f;
        for (j = 0; j < numPlayers; j++) {
            rotV.x = rotV.z = 0.0f;
            rotV.y = hitWork[j].rotStart + t * hitWork[j].rotDelta;
            MBPlayerRotSetV(players[j], &rotV);
        }
        HuPrcVSleep();
    }

    HuPrcSleep(10);
    MBWipeSpecialFadeInCreate(1, 60);

    for (i = 0; i < numPlayers; i++) {
        MBPlayerRotYSet(players[i], 180.0f);
        MBPlayerPosSetV(players[i], &posP[i]);
        mdl = MBPlayerModelGet(players[i]);
        MBModelHookObjReset(mdl, "a-itemhook-r");
        MBModelDispSet(W03BoardWork.mdl170[i], FALSE);
        MBPlayerMotionSet(players[i], 1, 0x40000001);
        MBPlayerMotionKill(players[i], mot[i][0]);
        MBPlayerMotionKill(players[i], mot[i][1]);
        for (j = 0; j < 3; j++) {
            W03HammerTargetTbl[i][j].state = 0;
            *(float *)&W03HammerTargetTbl[i][j].unk20 = 0.0f;
            W03HammerTargetTbl[i][j].pos.x = 0.0f;
            W03HammerTargetTbl[i][j].pos.y = 0.0f;
            W03HammerTargetTbl[i][j].pos.z = 0.0f;
            W03HammerTargetTbl[i][j].unk14 = 0;
            W03HammerTargetTbl[i][j].unk10 = 0;
            W03HammerTargetTbl[i][j].choice = -1;
            MBModelDispSet((s16)W03HammerTargetTbl[i][j].unk00, FALSE);
        }
    }

    for (i = 0; i < 3; i++) {
        MBModelPosSet(W03BoardWork.mdl178[0][i],
                      nodePos.x + 100.0 * (1.65 * ofsTbl[i]),
                      nodePos.y, nodePos.z);
    }
    MBModelDispSet(W03BoardWork.mdl1B4[0], FALSE);
    if (numPlayers >= 2) {
        for (i = 0; i < 3; i++) {
            MBModelDispSet(W03BoardWork.mdl178[1][i], FALSE);
        }
        MBModelDispSet(W03BoardWork.mdl1B4[1], FALSE);
    }
    MBModelDispSet(W03BoardWork.mdl1B0, TRUE);
    MBModelPosSet(W03BoardWork.mdl1B0, nodePos.x, nodePos.y, 300.0f + nodePos.z);
    MBModelScaleSet(W03BoardWork.mdl1A8[0], 1.0f, 1.0f, 1.0f);
    MBModelDispSet(W03BoardWork.mdl1A8[0], TRUE);
    MBModelPosGet(W03BoardWork.mdl1B0, &pos);
    pos.y += 100.0f * 0.6f;
    MBModelPosSetV(W03BoardWork.mdl1A8[0], &pos);
    MBModelAttrReset(W03BoardWork.mdl1A8[0], 0x40000004);
    MBMotionSet(W03BoardWork.mdl1A8[0], 2, 0x40000001);
    MBMotionTimeSet(W03BoardWork.mdl1A8[0], 0.0f);
    MBMotionSpeedSet(W03BoardWork.mdl1A8[0], 1.0f);

    MBCameraMasuViewSet(masuId, &masuViewRot, NULL, 3000.0f, -1.0f, -1);
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcVSleep();

    if (GWPartyGet() == FALSE) {
        if (cnt == 0) {
            MBAudFXPlay(0x327);
            win = MBWinCreate(1, 0x15000C, 0x17);
            MBWinWait(win);
        } else {
            MBAudFXPlay(0x327);
            win = MBWinCreate(1, 0x15000B, 0x17);
            sprintf(msg, "%d", cnt);
            MBWinInsertMesSet(win, (u32)msg, 0);
            MBWinWait(win);
            MBCoinAddProcExec(0, playerNo, cnt, 1, 1, 0, 1, 1);
            MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
            CharFXPlay((((u8 *)&GwPlayer[playerNo])[0x00] >> 1) & 0xF, 0x201);
            while (!MBPlayerMotionEndCheck(playerNo)) {
                HuPrcVSleep();
            }
            HuPrcSleep(10);
            MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        }
    } else if (cnt == 0) {
        MBAudFXPlay(0x327);
        win = MBWinCreate(1, 0x15000C, 0x17);
        MBWinWait(win);
    } else if (cnt >= lbl_1_bss_201C && numPlayers >= 2) {
        MBAudFXPlay(0x327);
        win = MBWinCreate(1, 0x15000F, 0x17);
        MBWinWait(win);
        MBAudFXPlay(0x327);
        win = MBWinCreate(1, 0x150010, 0x17);
        MBWinWait(win);
        for (i = 0; i < numPlayers; i++) {
            MBPlayerRotateStart(players[i], 0, 15);
        }
        while (!MBPlayerRotateCheck(players[0])) {
            HuPrcVSleep();
        }
        MBStarGetTeamExec(W03GrpGet(playerNo));
    } else {
        MBAudFXPlay(0x327);
        win = MBWinCreate(1, 0x15000B, 0x17);
        sprintf(msg, "%d", cnt);
        MBWinInsertMesSet(win, (u32)msg, 0);
        MBWinWait(win);
        W03CoinGain(W03GrpGet(playerNo), cnt);
        for (i = 0; i < numPlayers; i++) {
            MBPlayerMotionShiftSet(players[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay((((u8 *)&GwPlayer[players[i]])[0x00] >> 1) & 0xF, 0x201);
        }
        while (!MBPlayerMotionEndCheck(players[0])) {
            HuPrcVSleep();
        }
        HuPrcSleep(10);
        for (i = 0; i < numPlayers; i++) {
            MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
        }
    }

    MBMotionShiftSet(W03BoardWork.mdl1A8[0], 4, 0.0f, 6.0f, 0);
    MBAudFXPlay(0x327);
    win = MBWinCreate(1, 0x15000E, 0x17);
    MBWinWait(win);
    MBMotionShiftSet(W03BoardWork.mdl1A8[0], 2, 0.0f, 8.0f, 0x40000001);
    lbl_1_bss_8 = 1;

tail:
    for (i = 0; i < numPlayers; i++) {
        MBPlayerRotateStart(players[i], 0, 15);
    }
    MBStatusDispFocusSet(W03GrpGet(playerNo), 0);
    while (!MBStatusMoveCheck(W03GrpGet(playerNo))) {
        HuPrcVSleep();
    }
    MBStatusDispSetAll(1);
    while (!MBPlayerRotateCheck(players[0])) {
        HuPrcVSleep();
    }
    HuPrcSleep(10);
}

void W03HammerKill(void)
{
    int num;
    int p;
    int i;

    if (((*(u8 *)&GwSystem) >> 6) & 1) {
        num = 2;
    } else {
        num = 1;
    }
    for (p = 0; p < num; p++) {
        for (i = 0; i < 3; i++) {
            if (W03HammerTargetTbl[p][i].mdl != -1) {
                MBModelKill(W03HammerTargetTbl[p][i].mdl);
            }
        }
        if (W03BoardWork.mdl170[p] != -1) {
            MBModelKill(W03BoardWork.mdl170[p]);
        }
        for (i = 0; i < 3; i++) {
            if (W03BoardWork.mdl178[p][i] != -1) {
                MBModelKill(W03BoardWork.mdl178[p][i]);
            }
        }
        for (i = 0; i < 3; i++) {
            if (W03BoardWork.mdl190[p][i] != -1) {
                MBModelKill(W03BoardWork.mdl190[p][i]);
            }
        }
        if (W03BoardWork.mdl1A8[p] != -1) {
            MBModelKill(W03BoardWork.mdl1A8[p]);
        }
        if (W03BoardWork.mdl1B4[p] != -1) {
            MBModelKill(W03BoardWork.mdl1B4[p]);
        }
        if (W03BoardWork.mdl1BC[p] != -1) {
            MBModelKill(W03BoardWork.mdl1BC[p]);
        }
    }
    if (W03BoardWork.mdl1B0 != -1) {
        MBModelKill(W03BoardWork.mdl1B0);
    }
}

/* hammer event helper: moves the hammer model onto the player's hand item hook; returns the hammer kind hit, or -1. */
void W03HammerTargetUpdate(int side, float f)
{
    static int choiceTbl[3] = { 1, 2, 3 };
    int i;
    int j;
    int k;
    int a;
    int b;
    int tmp;
    int arr[3];
    float f28;
    float f29;
    float f31;
    float rate;
    HuVecF vec;

    f28 = 900.0f - f;
    if (f <= 600.0f) {
        f29 = 1.0f - f / 600.0f;
    }
    for (j = 0; j < 3; j++) {
        if (f28 < 300.0f && W03HammerTargetTbl[side][j].kind == 2) {
            continue;
        }
        switch (W03HammerTargetTbl[side][j].state) {
        case 0:
            if (W03HammerTargetTbl[side][j].unk10-- > 0) {
                break;
            }
            if (f <= 60.0f) {
                break;
            }
            for (i = 0; i < 3; i++) {
                arr[i] = i;
            }
            for (i = 0; i < 10; i++) {
                a = MBRandMod(3);
                b = MBRandMod(3);
                tmp = arr[a];
                arr[a] = arr[b];
                arr[b] = tmp;
            }
            for (i = 0; i < 3; i++) {
                k = arr[i];
                if (W03HammerHoleUseF[side][k] == 1) {
                    continue;
                }
                W03HammerHoleUseF[side][k] = 1;
                W03HammerTargetTbl[side][j].hole = k;
                W03HammerTargetTbl[side][j].state = 1;
                W03HammerTargetTbl[side][j].unk10 = 0;
                W03HammerTargetTbl[side][j].unk14 = 0;
                W03HammerTargetTbl[side][j].pos = W03HammerHolePos[side][k];
                W03HammerTargetTbl[side][j].state = 1;
                W03HammerTargetTbl[side][j].choice = choiceTbl[k];
                MBModelPosSetV((s16)W03HammerTargetTbl[side][j].unk00, &W03HammerTargetTbl[side][j].pos);
                MBModelPosSetV((s16)W03HammerTargetTbl[side][j].mdl, &W03HammerTargetTbl[side][j].pos);
                MBModelDispSet((s16)W03HammerTargetTbl[side][j].unk00, 1);
                if (W03HammerTargetTbl[side][j].kind == 2) {
                    MBMotionSet((s16)W03HammerTargetTbl[side][j].unk00, 1, 0);
                    MBMotionTimeSet((s16)W03HammerTargetTbl[side][j].unk00, 0.0f);
                    MBMotionSpeedSet((s16)W03HammerTargetTbl[side][j].unk00, 1.0f);
                } else {
                    lbl_1_bss_201C++;
                }
                break;
            }
            break;
        case 1:
            rate = 0.5f + 0.5f * (1.0f - f29);
            f31 = (float)W03HammerTargetTbl[side][j].unk14 / 18.0f;
            vec.x = W03HammerTargetTbl[side][j].pos.x;
            vec.z = W03HammerTargetTbl[side][j].pos.z;
            if (W03HammerTargetTbl[side][j].kind == 1) {
                vec.y = W03HammerTargetTbl[side][j].pos.y + 80.0f * MBSinDeg(90.0f * f31);
            } else if (W03HammerTargetTbl[side][j].kind == 2) {
                vec.y = W03HammerTargetTbl[side][j].pos.y + 115.0f * MBSinDeg(90.0f * f31);
            }
            MBModelPosSetV((s16)W03HammerTargetTbl[side][j].unk00, &vec);
            MBModelPosSetV((s16)W03HammerTargetTbl[side][j].mdl, &vec);
            W03HammerTargetTbl[side][j].unk14++;
            if (f31 >= 1.0f) {
                W03HammerTargetTbl[side][j].state = 2;
                if (W03HammerTargetTbl[side][j].kind == 2) {
                    W03HammerTargetTbl[side][j].unk10 = 17;
                } else {
                    W03HammerTargetTbl[side][j].unk10 = 17;
                }
                W03HammerTargetTbl[side][j].unk14 = 0;
            }
            break;
        case 2:
            if (--W03HammerTargetTbl[side][j].unk10 < 0) {
                W03HammerTargetTbl[side][j].state = 3;
                W03HammerTargetTbl[side][j].unk10 = 0;
                W03HammerTargetTbl[side][j].unk14 = 0;
                if (W03HammerTargetTbl[side][j].kind == 2) {
                    MBModelAttrSet((s16)W03HammerTargetTbl[side][j].unk00, 0x40000004);
                }
            }
            break;
        case 3:
            f31 = (float)W03HammerTargetTbl[side][j].unk14 / 18.0f;
            vec.x = W03HammerTargetTbl[side][j].pos.x;
            vec.z = W03HammerTargetTbl[side][j].pos.z;
            if (W03HammerTargetTbl[side][j].kind == 1) {
                vec.y = W03HammerTargetTbl[side][j].pos.y + 80.0f * MBCosDeg(90.0f * f31);
            } else if (W03HammerTargetTbl[side][j].kind == 2) {
                vec.y = W03HammerTargetTbl[side][j].pos.y + 115.0f * MBCosDeg(90.0f * f31);
            }
            MBModelPosSetV((s16)W03HammerTargetTbl[side][j].unk00, &vec);
            MBModelPosSetV((s16)W03HammerTargetTbl[side][j].mdl, &vec);
            W03HammerTargetTbl[side][j].unk14++;
            if (f31 >= 1.0f) {
                W03HammerTargetTbl[side][j].state = 0;
                if (f <= 300.0f) {
                    W03HammerTargetTbl[side][j].unk10 = (int)(10.0f + 10.0f * f29);
                } else {
                    W03HammerTargetTbl[side][j].unk10 = MBRandMod(60) + 60;
                }
                W03HammerTargetTbl[side][j].choice = -1;
                W03HammerHoleUseF[side][W03HammerTargetTbl[side][j].hole] = 0;
                W03HammerTargetTbl[side][j].unk14 = 0;
                MBModelDispSet((s16)W03HammerTargetTbl[side][j].unk00, 0);
                if (W03HammerTargetTbl[side][j].kind == 2) {
                    MBMotionTimeSet((s16)W03HammerTargetTbl[side][j].unk00, 0.0f);
                    MBMotionSpeedSet((s16)W03HammerTargetTbl[side][j].unk00, 0.0f);
                    MBModelAttrReset((s16)W03HammerTargetTbl[side][j].unk00, 0x40000004);
                }
            }
            break;
        case 4:
            f31 = (float)W03HammerTargetTbl[side][j].unk14 / 9.0f;
            vec.x = W03HammerTargetTbl[side][j].pos.x;
            vec.z = W03HammerTargetTbl[side][j].pos.z;
            vec.y = W03HammerTargetTbl[side][j].pos.y - 80.0f * MBSinDeg(90.0f * f31);
            MBModelPosSetV((s16)W03HammerTargetTbl[side][j].unk00, &vec);
            MBModelPosSetV((s16)W03HammerTargetTbl[side][j].mdl, &vec);
            W03HammerTargetTbl[side][j].unk14++;
            if (f31 >= 1.0f) {
                W03HammerTargetTbl[side][j].state = 0;
                W03HammerTargetTbl[side][j].unk10 = MBRandMod(60) + 60;
                W03HammerTargetTbl[side][j].choice = -1;
                W03HammerHoleUseF[side][W03HammerTargetTbl[side][j].hole] = 0;
                W03HammerTargetTbl[side][j].unk14 = 0;
                MBModelDispSet((s16)W03HammerTargetTbl[side][j].unk00, 0);
            }
            break;
        }
    }
}

int W03HammerHitCheck(int side, int playerNo, int choice)
{
    Vec offsets[3];
    Mtx mtx;
    Vec posB;
    Vec posA;
    Vec basePos;
    Vec tmp;
    int found;
    int i;
    int mdl;
    float dist;

    MBModelPosGet(W03BoardWork.mdl178[0][0], &basePos);
    mdl = MBModelIDGet(W03BoardWork.mdl170[side]);
    Hu3DModelObjMtxGet(mdl, "hammer_h", mtx);
    posA.x = mtx[0][3];
    posA.y = mtx[1][3];
    posA.z = mtx[2][3];
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(playerNo)), CharModelItemHookGet(GwPlayer[playerNo].charNo, 0x10, 0), mtx);
    PSMTXMultVec(mtx, &posA, &posB);
    found = 0;
    for (i = 0; i < 3; i++) {
        if (W03HammerTargetTbl[side][i].state != 0 && W03HammerTargetTbl[side][i].state != 4
            && choice == W03HammerTargetTbl[side][i].choice) {
            mdl = MBModelIDGet(W03HammerTargetTbl[side][i].mdl);
            Hu3DModelObjMtxGet(mdl, "hit_h", mtx);
            offsets[i].x = mtx[0][3];
            offsets[i].y = mtx[1][3];
            offsets[i].z = mtx[2][3];
            PSVECSubtract(&posB, &offsets[i], &posA);
            dist = PSVECMag(&posA);
            if (dist < 100.0f && offsets[i].y > 150.0f + basePos.y) {
                W03HammerTargetTbl[side][i].unk10 = 0;
                if (W03HammerTargetTbl[side][i].kind != 2) {
                    W03HammerTargetTbl[side][i].unk14 = 0;
                    W03HammerTargetTbl[side][i].state = 4;
                }
                MBModelPosGet(W03HammerTargetTbl[side][i].unk00, &W03HammerTargetTbl[side][i].pos);
                tmp = offsets[i];
                tmp.z += 100.0f;
                MBModelPosSetV(W03BoardWork.mdl1BC[side], &tmp);
                MBModelDispSet(W03BoardWork.mdl1BC[side], TRUE);
                MBMotionTimeSet(W03BoardWork.mdl1BC[side], 0.0f);
                MBMotionSpeedSet(W03BoardWork.mdl1BC[side], 1.0f);
                found = 1;
                return W03HammerTargetTbl[side][i].kind;
            }
        }
    }
    if (!found) {
        return -1;
    }
}

/* hammer event helper: COM picks its next hammer target (random among open ones or any), and a wait time by difficulty. */
void W03HammerComUpdate(int playerNo, W03HAMMERMDL *hammer, W03HITWORK *work)
{
    static int choiceTbl[3] = { 1, 2, 3 };
    static float missRate[4] = { 0.8f, 0.5f, 0.35f, 0.1f }; /* by COM difficulty */
    static int waitTbl[4] = { 60, 50, 40, 30 };
    int choice = -1;
    int listA[3];
    int listB[3];
    int numA;
    int numB;
    int i;
    int dif = GwPlayer[playerNo].comDif;

    if (work->rolledF == 0) {
        if ((float)(frand() & 0xFFFF) * (1.0f / 65536.0f) >= missRate[dif]) {
            work->hitF = 1;
        } else {
            work->hitF = 0;
        }
        work->rolledF = 1;
    }
    numA = numB = 0;
    for (i = 0; i < 3; i++) {
        listA[i] = -1;
        listB[i] = -1;
    }
    for (i = 0; i < 3; i++, hammer++) {
        if (hammer->kind == 1 && (hammer->state == 2 || hammer->state == 1)) {
            listA[numA] = hammer->choice;
            numA++;
        } else {
            listB[numB] = hammer->choice;
            numB++;
        }
    }
    if (work->hitF != 0) {
        if (numA == 0) {
            choice = -1;
        } else {
            choice = listA[MBRandMod(numA)];
        }
    } else {
        choice = choiceTbl[MBRandMod(3)];
    }
    if (choice != -1) {
        work->wait = MBRandMod(waitTbl[dif]) + 30;
        work->rolledF = 0;
    }
    if (choice == -1) {
        work->xDir = work->zDir = 0;
    } else {
        switch (choice) {
            case 1:
                work->zDir = -50;
                work->xDir = 0;
                break;
            case 2:
                work->xDir = -50;
                work->zDir = 0;
                break;
            case 3:
                work->xDir = 50;
                work->zDir = 0;
                break;
        }
    }
}

/* Creates the three roaming creature models and places them on flagged spaces. */
void W03CreatureCreate(void)
{
    Vec pos;
    s16 masuList[8];
    int num;
    int mdl;
    int i;

    for (i = 0; i < 3; i++) {
        mdl = MBModelCreate(0xF30007, NULL, TRUE);
        W03BoardWork.mdl04[i] = mdl;
        W03CreatureTbl[i].modelId = MBModelIDGet(mdl);
        MBMotionSpeedSet(mdl, 0.0f);
        MBMotionTimeSet(mdl, 0.0f);
    }
    num = MBMasuFlagTblGet(0x180, masuList);
    for (i = 0; i < num; i++) {
        MBMasuPosGet(masuList[i], &pos);
        W03CreatureTbl[i].pos = pos;
        W03CreatureTbl[i].pos.y += 1000.0f;
        MBModelPosSet(W03BoardWork.mdl04[i], W03CreatureTbl[i].pos.x, W03CreatureTbl[i].pos.y - 1000.0f, W03CreatureTbl[i].pos.z);
        W03CreatureTbl[i].masuId = masuList[i];
        W03CreatureTbl[i].timerMax = 240;
        W03CreatureTbl[i].timer = MBRandMod(W03CreatureTbl[i].timerMax);
        W03CreatureTbl[i].unk00 = W03CreatureTbl[i].unk04 = 0;
        W03CreatureTbl[i].unk2C = 0;
    }
    lbl_1_bss_9DC[0] = lbl_1_bss_9DC[1] = -1;
    lbl_1_bss_9CC = -1;
}

void W03CreatureUpdate(void)
{
    W03CREATURE *cre;
    s32 j;
    W03SPACEMDL *match;
    W03SPACEMDL *spc;
    s32 k;
    s32 s;
    s32 q;
    s32 playerNo;
    s32 matchModel;
    u8 found;
    s32 noFlag;
    u8 spFlag;
    float f29;
    float rotY;
    float f27;
    float thr;
    float yMin;
    float t;
    float f22;
    float cosV;
    float sinV;
    Vec pos4c;
    Vec pos40;
    Vec diff34;
    Vec diff28;
    Vec tmp;
    Vec pos10;
    Vec playerPos[2];
    Mtx mtx;

    cre = W03CreatureTbl;
    if (lbl_1_bss_9CC == -1) {
        playerNo = *(s8 *)((u8 *)&GwSystem + 0x0A);
    } else {
        playerNo = lbl_1_bss_9CC;
    }
    if (playerNo >= 0) {
        lbl_1_bss_9D0[0] = playerNo;
        lbl_1_bss_9D0[1] = (s16)MBPlayerOtherGet(playerNo);
        if (lbl_1_bss_9D0[1] >= 0) {
            lbl_1_bss_9D8 = 2;
        } else {
            lbl_1_bss_9D8 = 1;
        }
        for (k = 0; k < lbl_1_bss_9D8; k++) {
            MBPlayerPosGet(lbl_1_bss_9D0[k], &playerPos[k]);
        }
    }

    for (k = 0; k < 3; k++, cre++) {
        MBModelPosGet((s16)W03BoardWork.mdl04[k], &pos4c);
        MBMasuPosGet(cre->masuId, &pos40);
        f29 = -980.0f;

        if (playerNo >= 0) {
            for (j = 0; j < lbl_1_bss_9D8; j++) {
                thr = 170.0f;
                yMin = 0.0f;
                spc = W03SpaceMdlTbl;
                found = 0;
                for (s = 0; s < W03SpaceMdlNum; s++, spc++) {
                    if (lbl_1_bss_9D0[j] != -1 &&
                        *(s32 *)((u8 *)spc + 0x24 + j * 4) == lbl_1_bss_9D0[j]) {
                        thr = 100.0f * 0.3f;
                        yMin = -6.0f;
                        MBModelPosGet(spc->mdl02, &playerPos[j]);
                        found = 1;
                        spFlag = spc->flag10;
                        if (spc->unk00_0 != 0) {
                            noFlag = 0;
                        } else {
                            noFlag = 1;
                        }
                    }
                }

                PSVECSubtract(&pos4c, &playerPos[j], &diff34);
                PSVECSubtract(&pos40, &playerPos[j], &diff28);

                if (!found) {
                    noFlag = W03MoveEndCheck(lbl_1_bss_9D0[j]);
                }

                if (((s32 *)cre)[j] != 0) {
                    if (cre->masuId != lbl_1_bss_9DC[j]) {
                        ((s32 *)cre)[j] = 0;
                        if (j == 0 && lbl_1_bss_9D8 != 1 && !found) {
                            cre->unk2C = 30;
                        }
                    }
                } else {
                    if (sqrtf(diff34.x * diff34.x + diff34.z * diff34.z) < thr && (diff28.y > yMin || noFlag) &&
                        cre->masuId == lbl_1_bss_9DC[j]) {
                        ((s32 *)cre)[j] = 1;
                        f29 -= 50000.0f;
                        cre->unk2C = 0;
                    } else {
                        ((s32 *)cre)[j] = 0;
                    }
                }
            }
        }

        if (--cre->unk2C <= 0) {
            cre->unk2C = 0;
            t = (float)cre->timer++ / (float)cre->timerMax;

            f27 = 5.0f + 5.0f * (1.0f + MBSinDeg(360.0f * t));
            if (cre->unk00 != 0 || cre->unk04 != 0) {
                f27 += 10.0f;
            }

            f22 = cre->pos.y - pos4c.y;
            f29 += (500.0f * (f22 - 1000.0f)) / f27;
            *(float *)&cre->unk18[4] += (1.0f / 60.0f) * f29;
            pos4c.y += (1.0f / 60.0f) * *(float *)&cre->unk18[4];
            *(float *)&cre->unk18[4] *= 0.9f;
            MBModelPosSetV((s16)W03BoardWork.mdl04[k], &pos4c);
        }

        Hu3DMotionCalc(W03CreatureTbl[k].modelId);
        Hu3DModelObjMtxGet(W03CreatureTbl[k].modelId, "pyramid_h", mtx);
        MBMasuMtxSet(W03CreatureTbl[k].masuId, mtx);

        for (j = 0; j < lbl_1_bss_9D8; j++) {
            if (((s32 *)cre)[j] == 0) {
                continue;
            }

            matchModel = -1;
            spc = W03SpaceMdlTbl;
            for (s = 0; s < W03SpaceMdlNum; s++, spc++) {
                if (lbl_1_bss_9D0[j] != -1 &&
                    *(s32 *)((u8 *)spc + 0x24 + j * 4) == lbl_1_bss_9D0[j]) {
                    MBModelPosGet(spc->mdl02, &playerPos[j]);
                    matchModel = spc->mdl02;
                    match = spc;
                }
            }

            if (matchModel == -1) {
                playerPos[j].y = mtx[1][3];
                continue;
            }
            playerPos[j].y = mtx[1][3];

            if (match->flag10 == 1) {
                MBModelPosSetV((s16)matchModel, &playerPos[j]);
            }

            if (match->unk00_3 == 0 && match->flag10 == 1) {
                if (lbl_1_bss_9D8 == 1) {
                    Hu3DModelObjPosGet(MBModelIDGet((s16)matchModel), "itemhook_C", &pos4c);
                    MBPlayerPosSetV(lbl_1_bss_9D0[j], &pos4c);
                } else if (lbl_1_bss_9D8 == 2) {
                    rotY = MBModelRotYGet((s16)matchModel);
                    Hu3DMotionCalc(MBModelIDGet(match->mdl02));
                    sinV = MBSinDeg(rotY);
                    cosV = MBCosDeg(rotY);
                    Hu3DModelObjPosGet(MBModelIDGet(match->mdl02), "itemhook_C", &pos10);
                    if (match->unk2C == 1) {
                        MBPlayerPosSetV(match->unk24, &pos10);
                        MBPlayerRotYSet(match->unk24, rotY);
                    } else {
                        for (q = 0; q < match->unk2C; q++) {
                            tmp = pos10;
                            tmp.x += cosV * W03NpcRiderOfs[q][0];
                            tmp.z += sinV * W03NpcRiderOfs[q][1];
                            MBPlayerPosSetV(*(s32 *)((u8 *)match + 0x24 + q * 4), &tmp);
                            MBPlayerRotYSet(*(s32 *)((u8 *)match + 0x24 + q * 4), rotY);
                        }
                    }
                }
            }
        }
    }
}

void W03CreatureKill(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (W03BoardWork.mdl04[i] != -1) {
            MBModelKill(W03BoardWork.mdl04[i]);
        }
    }
}

void W03CreatureEarlyTurn(int playerNo)
{
    int i;

    lbl_1_bss_9D0[0] = playerNo;
    lbl_1_bss_9D0[1] = (s16)MBPlayerOtherGet(playerNo);
    if (lbl_1_bss_9D0[1] >= 0) {
        lbl_1_bss_9D8 = 2;
    } else {
        lbl_1_bss_9D8 = 1;
    }
    for (i = 0; i < lbl_1_bss_9D8; i++) {
        lbl_1_bss_9DC[i] = GwPlayer[lbl_1_bss_9D0[i]].masuId;
    }
    lbl_1_bss_9CC = playerNo;
    for (i = 0; i < 100; i++) {
        W03CreatureUpdate();
    }
}

void W03CreatureHide(void)
{
    W03CREATURE *creature;
    int i;

    creature = W03CreatureTbl;
    i = 0;
    while (i < 3) {
        creature->unk00 = creature->unk04 = 0;
        MBModelPosSet(W03BoardWork.mdl04[i], creature->pos.x, creature->pos.y - 1000.0f, creature->pos.z);
        i++;
        creature++;
    }
    lbl_1_bss_9DC[0] = lbl_1_bss_9DC[1] = -1;
    lbl_1_bss_9CC = -1;
}

void fn_1_F448(int playerNo, s16 masuId)
{
    if (lbl_1_bss_9D0[0] == playerNo) {
        lbl_1_bss_9DC[0] = masuId;
    } else if (lbl_1_bss_9D0[1] == playerNo) {
        lbl_1_bss_9DC[1] = masuId;
    }
}

void fn_1_F490(int playerNo, s16 masuId)
{
    int i;
    W03CREATURE *creature = W03CreatureTbl;

    lbl_1_bss_9CC = playerNo;
    lbl_1_bss_9D0[0] = playerNo;
    lbl_1_bss_9D0[1] = (s16)MBPlayerOtherGet(playerNo);
    if (lbl_1_bss_9D0[1] >= 0) {
        lbl_1_bss_9D8 = 2;
    } else {
        lbl_1_bss_9D8 = 1;
    }
    for (i = 0; i < lbl_1_bss_9D8; i++) {
        lbl_1_bss_9DC[i] = masuId;
    }
    for (i = 0; i < 3; i++, creature++) {
        if ((s16)creature->masuId == (s16)masuId) {
            creature->unk00 = creature->unk04 = 0;
        }
    }
}

/* Creates the cloud/effect models above the board (0x40, 0x48, 0x14C list). */
void W03OasisCreate(void)
{
    static HuVecF cloudPos = { 0.0f, 0.0f, 0.0f }; /* this and the next three are unused */
    static HuVecF cloudSize = { 1000.0f, 200.0f, 1000.0f };
    static GXColor cloudColor = { 255, 255, 255, 255 };
    static float cloudTexMtx[2][3] = { { 0.02f, 0.0f, 0.0f }, { 0.0f, 0.02f, 0.0f } };
    static int roamerMotTbl[3] = { 0x00F30039, 0x00F3003A, -1 };
    Mtx mtx;
    Vec posA;
    Vec posB;
    int mdl;
    int i;
    int hmdl;
    s16 m48;

    for (i = 0; i < 2; i++) {
        mdl = MBModelCreate(0xF30038, roamerMotTbl, FALSE);
        W03BoardWork.mdl40[i] = mdl;
        MBMotionSet(mdl, 2, 0x40000001);
        MBModelScaleSet(mdl, 1.5f, 1.5f, 1.5f);
        MBMotionSpeedSet(mdl, 1.0f);
        MBMotionTimeSet(mdl, 0.0f);
        MBModelAttrSet(mdl, 0x40000001);
        MBModelDispSet(mdl, FALSE);
    }
    W03BoardWork.mdl48 = MBModelCreate(0xF3000C, NULL, FALSE);
    MBMotionSpeedSet(W03BoardWork.mdl48, 1.0f);
    MBMotionTimeSet(W03BoardWork.mdl48, 0.0f);
    m48 = W03BoardWork.mdl48;
    MBModelAttrSet(m48, 0x40000001);
    MBModelLayerSet(W03BoardWork.mdl48, 4);
    hmdl = MBModelIDGet(W03BoardWork.mainMdl);
    Hu3DModelObjMtxGet(hmdl, "oasis_h1", mtx);
    W03OasisPos.x = mtx[0][3];
    W03OasisPos.y = mtx[1][3];
    W03OasisPos.z = mtx[2][3];
    MBModelPosSetV(W03BoardWork.mdl48, &W03OasisPos);
    for (i = 0; i < 8; i++) {
        mdl = MBModelCreate(0xF3000F, NULL, TRUE);
        W03BoardWork.mdl14C[i] = mdl;
        MBModelDispSet(mdl, FALSE);
        MBModelScaleSet(mdl, 0.8f, 0.8f, 0.8f);
        MBModelAttrSet(mdl, 0x40000001);
        MBModelLayerSet(mdl, 5);
    }
    posA.x = W03OasisPos.x - 650.0f;
    posA.y = 100.0f * 0.6f;
    posA.z = 1050.0f;
    posB.x = 650.0f + W03OasisPos.x;
    posB.y = 100.0f * 0.6f;
    posB.z = 2200.0f;
}

void W03OasisEvent(int playerNo, s16 masuId)
{
    static float playerAngle[2] = { 135.0f, 45.0f };
    static float roamerAngle[2] = { 225.0f, 315.0f };
    s32 tbl78[20];
    HuVecF masuPos;
    HuVecF coinPos;
    HuVecF loopPos;
    HuVecF pos;
    int grp[2];
    s32 motList[2];
    s32 coinList[2];
    s32 tbl28[2];
    int sec;
    s16 masuList[2];
    s16 mdlA;
    s16 mdlB;
    s16 mdlC;
    s16 mdlD;
    W03EVENTPLAYER *obj;
    W03OVERLAPOBJ *side;
    int cnt23;
    int cnt22;
    int cnt21;
    int cnt20;
    int count;
    int coinAmt;
    int other;
    int i;
    int pl;
    int win;
    GMESID gmes;
    int timer;
    float angSin;
    float angCos;
    float rotZero;

    other = MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        count = 2;
    } else {
        count = 1;
    }
    grp[0] = playerNo;
    grp[1] = other;
    W03EventPlayerNum = 0;
    for (i = 0; i < count; i++) {
        W03EventPlayerNo[i] = grp[i];
        W03EventPlayerNum++;
    }
    for (i = 0; i < count; i++) {
        MBPlayerRotateStart(grp[i], 180, 15);
    }
    while (!MBPlayerRotateCheck(grp[0])) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x359);
    win = MBWinCreate(1, 0x150012, 14);
    MBWinWait(win);

    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo)) {
        MBWipeSpecialFadeInCreate(1, 60);
        MBMotionSet((s16)W03BoardWork.kuriboMdl, 2, 0x40000001);
        for (i = 0; i < 2; i++) {
            MBModelHookSet((s16)W03BoardWork.mainMdl, W03OasisHookTbl[i], (s16)W03BoardWork.kuriboMdl);
        }
        W03DustCreate();
        MBCameraFocusPlayerSet(-1);
        pos = W03OasisPos;
        pos.y += 65.0f;
        MBCameraPosViewSet(&pos, NULL, NULL, 3000.0f, -1.0f, -1);
        for (i = 0; i < 32; i++) {
            mdlA = (s16)W03BoardWork.mdl4C[i];
            MBModelAttrSet(mdlA, 0x40000001);
        }
        for (i = 0; i < W03EventPlayerNum; i++) {
            pl = W03EventPlayerNo[i];
            masuList[i] = W03PLAYER_MASU(pl);
            MBPlayerPosFixSnapSet(pl, 0);
            if (W03EventPlayerNum == 1) {
                loopPos.x = W03OasisPos.x + 300.0f * MBCosDeg(90.0f);
                loopPos.z = W03OasisPos.z + 300.0f * MBSinDeg(90.0f);
            } else {
                loopPos.x = W03OasisPos.x + 300.0f * MBCosDeg(playerAngle[i]);
                loopPos.z = W03OasisPos.z + 300.0f * MBSinDeg(playerAngle[i]);
            }
            loopPos.y = W03OasisPos.y;
            MBPlayerPosSetV(pl, &loopPos);
            rotZero = 0.0f;
            MBPlayerRotYSet(pl, rotZero);
            W03DustSet(&loopPos, 0.7f, 0);
            MBModelDispSet((s16)W03BoardWork.mdl14C[i], TRUE);
            MBModelPosSetV((s16)W03BoardWork.mdl14C[i], &loopPos);
            motList[i] = MBPlayerMotionCreate(pl, 0x00AA0020);
            MBPlayerMotionSet(pl, motList[i], 0x40000001);
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        coinAmt = 0;
        for (i = 0; i < W03EventPlayerNum; i++) {
            coinAmt = MBRandMod(5) + 5;
            MBPlayerCoinAdd(W03EventPlayerNo[i], coinAmt);
            coinList[i] = W03CoinDisp(W03EventPlayerNo[i], coinAmt);
        }
        while (!MBCoinDispKillCheck((s16)coinList[0])) {
            HuPrcVSleep();
        }
        HuPrcSleep(20);
        MBWipeSpecialFadeInCreate(1, 60);
        for (i = 0; i < W03EventPlayerNum; i++) {
            pl = W03EventPlayerNo[i];
            MBCameraFocusPlayerSet(playerNo);
            MBCameraViewWarp(playerNo, TRUE);
            MBPlayerPosFixSnapSet(pl, 1);
            MBMasuPosGet(masuList[i], &masuPos);
            MBPlayerPosSetV(pl, &masuPos);
            W03PLAYER_MASU(pl) = masuList[i];
            MBPlayerMotionSet(pl, 1, 0x40000001);
            MBPlayerMotionKill(pl, motList[i]);
        }
    } else {
        MBWipeSpecialFadeInCreate(1, 60);
        MBMotionSet((s16)W03BoardWork.kuriboMdl, 2, 0x40000001);
        for (i = 0; i < 2; i++) {
            MBModelHookSet((s16)W03BoardWork.mainMdl, W03OasisHookTbl[i], (s16)W03BoardWork.kuriboMdl);
        }
        W03CoinCreate();
        W03DustCreate();
        cnt23 = 0;
        for (i = 0; i < 20; i++) {
            tbl78[i] = (u32)(i * 0x294) / 20;
        }
        cnt22 = 0;
        for (i = 0; i < 2; i++) {
            tbl28[i] = (u32)(i * 0x186) / 2;
        }
        MBCameraFocusPlayerSet(-1);
        pos = W03OasisPos;
        pos.y += 65.0f;
        MBCameraPosViewSet(&pos, NULL, NULL, 3000.0f, -1.0f, -1);
        for (i = 0; i < 32; i++) {
            mdlB = (s16)W03BoardWork.mdl4C[i];
            MBModelAttrSet(mdlB, 0x40000001);
        }
        memset(W03EventPlayerTbl, 0, W03EventPlayerNum * 0x58);
        obj = (W03EVENTPLAYER *)W03EventPlayerTbl;
        for (i = 0; i < W03EventPlayerNum; i++, obj++) {
            pl = W03EventPlayerNo[i];
            obj->coinNum = 0;
            masuList[i] = W03PLAYER_MASU(pl);
            MBPlayerPosFixSnapSet(pl, 0);
            if (W03EventPlayerNum == 1) {
                obj->pos.x = W03OasisPos.x + 300.0f * MBCosDeg(90.0f);
                obj->pos.z = W03OasisPos.z + 300.0f * MBSinDeg(90.0f);
            } else {
                obj->pos.x = W03OasisPos.x + 300.0f * MBCosDeg(playerAngle[i]);
                obj->pos.z = W03OasisPos.z + 300.0f * MBSinDeg(playerAngle[i]);
            }
            obj->pos.y = W03OasisPos.y;
            MBPlayerPosSetV(pl, &obj->pos);
            obj->rotY = 0.0f;
            obj->unk50 = 0;
            MBPlayerRotYSet(pl, obj->rotY);
            obj->motNo[0] = (s16)MBPlayerMotionCreate(pl, 0x00AA0020);
            obj->motNo[1] = (s16)MBPlayerMotionCreate(pl, 0x00AA0021);
            MBPlayerMotionShiftSet(pl, obj->motNo[0], 0.0f, 8.0f, 0x40000001);
            obj->state = 0;
            obj->sfx = -1;
            W03DustSet(&obj->pos, 0.7f, 0);
            MBModelPosSetV((s16)W03BoardWork.mdl14C[i], &obj->pos);
            MBModelDispSet((s16)W03BoardWork.mdl14C[i], TRUE);
            MBMotionTimeSet((s16)W03BoardWork.mdl14C[i], 0.0f);
            MBMotionSpeedSet((s16)W03BoardWork.mdl14C[i], 1.0f);
            if ((u8)GwPlayer[pl].comF) {
                obj->unk48 = 0;
                obj->unk40 = 0;
                obj->unk54 = 0;
            } else {
                obj->unk48 = -1;
                obj->unk40 = -1;
            }
        }
        MBStatusDispForceSetAll(0);
        MBModelDispSet((s16)W03BoardWork.mdl1C8, FALSE);
        side = W03RoamerTbl;
        for (i = 0; i < 2; i++, side++) {
            *(float *)((u8 *)side + 0x24) = 0.0f;
            side->pos.x = W03OasisPos.x + 300.0f * MBCosDeg(roamerAngle[i]);
            side->pos.z = W03OasisPos.z + 300.0f * MBSinDeg(roamerAngle[i]);
            side->pos.y = W03OasisPos.y;
            *(s32 *)((u8 *)side + 0x34) = 0;
            *(s32 *)((u8 *)side + 0x38) = 0;
            *(s32 *)((u8 *)side + 0x3C) = 0;
            *(s32 *)((u8 *)side + 0x30) = 0;
            *(s16 *)((u8 *)side + 0x28) = (s16)(MBRandMod(15) + 15);
            MBModelPosSetV((s16)W03BoardWork.mdl40[i], &side->pos);
            MBModelDispSet((s16)W03BoardWork.mdl40[i], TRUE);
            MBModelRotSet((s16)W03BoardWork.mdl40[i], 0.0f, 0.0f, 0.0f);
            MBMotionSet((s16)W03BoardWork.mdl40[i], 2, 0x40000001);
            W03DustSet(&side->pos, 0.7f, 0);
            angSin = MBSinDeg(*(float *)((u8 *)side + 0x24));
            angCos = MBCosDeg(*(float *)((u8 *)side + 0x24));
            loopPos = side->pos;
            loopPos.x -= 20.0f * angSin;
            loopPos.z -= 20.0f * angCos;
            MBModelPosSetV((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], &loopPos);
            MBModelRotSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], 0.0f, *(float *)((u8 *)side + 0x24), 0.0f);
            MBModelDispSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], TRUE);
            MBModelScaleSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], 0.9f, 1.0f, 1.6f);
            MBMotionTimeSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], 0.0f);
            MBMotionSpeedSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], 1.0f);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != grp[0] && i != grp[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        HuPrcVSleep();
        MBAudFXPlay(0x359);
        win = MBWinCreate(1, 0x150013, 14);
        MBWinWait(win);
        MBAudFXPlay(0x359);
        win = MBWinCreate(1, 0x150014, 14);
        MBWinWait(win);
        MBAudFXPlay(0x359);
        win = MBWinCreate(1, 0x150015, 14);
        MBWinWait(win);
        side = W03RoamerTbl;
        for (i = 0; i < 2; i++, side++) {
            MBMotionSet((s16)W03BoardWork.mdl40[i], 1, 0x40000001);
        }
        for (i = 0; i < 32; i++) {
            mdlC = (s16)W03BoardWork.mdl4C[i];
            MBModelAttrReset(mdlC, 0x40000001);
        }
        timer = 900;
        sec = 15;
        gmes = GMesCreate(1, sec, -1, -1);
        HuSprGrpDrawNoSet(*(s16 *)((u8 *)GMesGet(gmes) + 0x3A), 0x20);
        win = MBWinCreateHelp(0x150035);
        MBWinPadTrigInsertMesSet(win, 3, 0);
        cnt21 = 0;
        cnt20 = -1;
        while (1) {
            if (gmes == -1) {
                if (win != -1) {
                    MBWinKill(win);
                    win = -1;
                }
                break;
            }
            if (cnt23 < 20 && tbl78[cnt23] == cnt21) {
                W03CoinDrop(0);
                cnt23++;
            }
            if (cnt22 < 2 && tbl28[cnt22] == cnt20) {
                W03CoinDrop(1);
                cnt22++;
            }
            for (i = 0; i < W03EventPlayerNum; i++) {
                pl = W03EventPlayerNo[i];
                W03OasisPlayerUpdate(i, pl);
            }
            W03OverlapResolve(W03EventPlayerNum);
            side = W03RoamerTbl;
            for (i = 0; i < 2; i++, side++) {
                W03RoamerUpdate(i);
                angSin = MBSinDeg(*(float *)((u8 *)side + 0x24));
                angCos = MBCosDeg(*(float *)((u8 *)side + 0x24));
                loopPos = side->pos;
                loopPos.x -= 20.0f * angSin;
                loopPos.z -= 20.0f * angCos;
                MBModelPosSetV((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], &loopPos);
                MBModelRotSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], 0.0f, *(float *)((u8 *)side + 0x24), 0.0f);
            }
            W03CoinUpdate();
            W03DustUpdate();
            obj = (W03EVENTPLAYER *)W03EventPlayerTbl;
            for (i = 0; i < W03EventPlayerNum; i++, obj++) {
                pl = W03EventPlayerNo[i];
                MBPlayerPosSetV(pl, &obj->pos);
                MBPlayerRotYSet(pl, obj->rotY);
                if (obj->state == 2) {
                    MBModelDispSet((s16)W03BoardWork.mdl14C[i], FALSE);
                } else {
                    MBModelDispSet((s16)W03BoardWork.mdl14C[i], TRUE);
                    MBModelPosSetV((s16)W03BoardWork.mdl14C[i], &obj->pos);
                }
            }
            if (timer >= 0) {
                timer--;
                if (timer >= 0) {
                    GMesDispSet(gmes, 1, (s16)((timer + 59) / 60));
                } else if (gmes >= 0) {
                    GMesDispSet(gmes, 2, -1);
                    gmes = -1;
                }
            }
            cnt21++;
            if ((u32)timer <= 600) {
                cnt20++;
            }
            HuPrcVSleep();
        }
        if (win != -1) {
            MBWinKill(win);
            win = -1;
        }
        if (gmes >= 0) {
            GMesDispSet(gmes, 2, -1);
            gmes = -1;
        }
        obj = (W03EVENTPLAYER *)W03EventPlayerTbl;
        for (i = 0; i < W03EventPlayerNum; i++, obj++) {
            pl = W03EventPlayerNo[i];
            MBPlayerMotionShiftSet(pl, obj->motNo[0], 0.0f, 8.0f, 0x40000001);
            MBPlayerDispSet(pl, TRUE);
            if (obj->sfx != -1) {
                MBAudFXStop(obj->sfx);
            }
        }
        while (!W03CoinFadeStart()) {
            W03CoinUpdate();
            HuPrcVSleep();
        }
        HuPrcSleep(20);
        MBWipeSpecialFadeInCreate(1, 60);
        W03CoinKill();
        for (i = 0; i < 32; i++) {
            mdlD = (s16)W03BoardWork.mdl4C[i];
            MBModelAttrSet(mdlD, 0x40000001);
        }
        for (i = 0; i < 32; i++) {
            MBModelDispSet((s16)W03BoardWork.mdl4C[i], FALSE);
            MBMotionTimeSet((s16)W03BoardWork.mdl4C[i], 0.0f);
            MBMotionSpeedSet((s16)W03BoardWork.mdl4C[i], 0.0f);
        }
        obj = (W03EVENTPLAYER *)W03EventPlayerTbl;
        for (i = 0; i < W03EventPlayerNum; i++, obj++) {
            pl = W03EventPlayerNo[i];
            MBPlayerPosFixSnapSet(pl, 0);
            if (W03EventPlayerNum == 1) {
                obj->pos.x = W03OasisPos.x + 300.0f * MBCosDeg(90.0f);
                obj->pos.z = W03OasisPos.z + 300.0f * MBSinDeg(90.0f);
            } else {
                obj->pos.x = W03OasisPos.x + 300.0f * MBCosDeg(playerAngle[i]);
                obj->pos.z = W03OasisPos.z + 300.0f * MBSinDeg(playerAngle[i]);
            }
            obj->pos.y = W03OasisPos.y;
            MBPlayerPosSetV(pl, &obj->pos);
            obj->rotY = 0.0f;
            MBPlayerRotYSet(pl, obj->rotY);
            W03DustSet(&obj->pos, 0.7f, 0);
            MBModelDispSet((s16)W03BoardWork.mdl14C[i], TRUE);
            MBModelPosSetV((s16)W03BoardWork.mdl14C[i], &obj->pos);
        }
        for (i = 0; i < 2; i++) {
            MBModelDispSet((s16)W03BoardWork.mdl14C[W03EventPlayerNum + i], FALSE);
        }
        MBStatusDispForceSetAll(1);
        MBModelDispSet((s16)W03BoardWork.mdl1C8, TRUE);
        for (i = 0; i < 2; i++) {
            MBModelDispSet((s16)W03BoardWork.mdl40[i], FALSE);
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        HuPrcVSleep();
        obj = (W03EVENTPLAYER *)W03EventPlayerTbl;
        for (i = 0; i < W03EventPlayerNum; i++, obj++) {
            pl = W03EventPlayerNo[i];
            MBPlayerPosGet(pl, &coinPos);
            coinPos.y += 250.0f;
            MBPlayerCoinAdd(pl, obj->coinNum);
            coinList[i] = W03CoinDisp(pl, obj->coinNum);
        }
        while (!MBCoinDispKillCheck((s16)coinList[0])) {
            HuPrcVSleep();
        }
        HuPrcSleep(20);
        MBWipeSpecialFadeInCreate(1, 60);
        obj = (W03EVENTPLAYER *)W03EventPlayerTbl;
        for (i = 0; i < W03EventPlayerNum; i++, obj++) {
            pl = W03EventPlayerNo[i];
            MBCameraFocusPlayerSet(playerNo);
            MBCameraViewWarp(playerNo, TRUE);
            MBPlayerPosFixSnapSet(pl, 1);
            MBMasuPosGet(masuList[i], &masuPos);
            MBPlayerPosSetV(pl, &masuPos);
            W03PLAYER_MASU(pl) = masuList[i];
            MBPlayerMotionSet(pl, 1, 0x40000001);
            MBPlayerMotionKill(pl, obj->motNo[0]);
            MBPlayerMotionKill(pl, obj->motNo[1]);
        }
    }

    for (i = 0; i < W03EventPlayerNum; i++) {
        MBPlayerPosFix2(-2, masuList[i], TRUE);
    }
    for (i = 0; i < 32; i++) {
        MBModelDispSet((s16)W03BoardWork.mdl4C[i], FALSE);
        MBMotionTimeSet((s16)W03BoardWork.mdl4C[i], 0.0f);
        MBMotionSpeedSet((s16)W03BoardWork.mdl4C[i], 0.0f);
    }
    for (i = 0; i < W03EventPlayerNum; i++) {
        MBModelDispSet((s16)W03BoardWork.mdl14C[i], FALSE);
        MBMotionSpeedSet((s16)W03BoardWork.mdl14C[i], 0.0f);
    }
    MBMotionSet((s16)W03BoardWork.kuriboMdl, 1, 0x40000001);
    for (i = 0; i < 2; i++) {
        MBModelHookObjReset((s16)W03BoardWork.mainMdl, W03OasisHookTbl[i]);
        MBModelHookSet((s16)W03BoardWork.mainMdl, W03KuriboHookTbl[i], (s16)W03BoardWork.kuriboMdl);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != grp[0] && i != grp[1]) {
            MBPlayerDispSet(i, TRUE);
        }
    }
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcVSleep();
    W03DustKill();
}

void W03OasisKill(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (W03BoardWork.mdl40[i] != -1) {
            MBModelKill(W03BoardWork.mdl40[i]);
        }
    }
    if (W03BoardWork.mdl48 != -1) {
        MBModelKill(W03BoardWork.mdl48);
    }
    for (i = 0; i < 8; i++) {
        if (W03BoardWork.mdl14C[i] != -1) {
            MBModelKill(W03BoardWork.mdl14C[i]);
        }
    }
}

void W03OasisPlayerUpdate(int idx, int playerNo)
{
    typedef struct W03OvObjX_s {
        u8 unk00[0x08];
        HuVecF pos;     /* 0x08 */
        u8 unk14[0x0C];
        float velX;     /* 0x20 */
        float unk24;
        float velZ;     /* 0x28 */
        u8 unk2C[0x04];
        float rot;      /* 0x30 */
        s16 timer;      /* 0x34 */
        s16 mot36;      /* 0x36 */
        s16 mot38;      /* 0x38 */
        u8 unk3A[0x02];
        s32 audio;      /* 0x3C */
        u8 unk40[0x04];
        s32 state;      /* 0x44 */
        u8 unk48[0x08];
        s32 counter;    /* 0x50 */
    } W03OVOBJ;

    typedef struct W03PlyBits_s {
        u8 pad0 : 2;
        u8 flag : 1;
        u8 pad1 : 5;
    } W03PLYBITS;

    W03OVOBJ *obj;
    HuVecF dir;
    float dx;
    float dz;
    float len;
    float speed;
    float vlen;
    float vlen2;
    s16 motNo;
    u32 attr;

    obj = (W03OVOBJ *)&W03EventPlayerTbl[idx];
    motNo = -1;

    switch (obj->state) {
    case 0:
    case 1:
    case 4:
        if (obj->state == 4 && (u32)obj->timer < 12) {
            obj->state = 0;
        }

        if (((W03PLYBITS *)&GwPlayer[playerNo])->flag == 0) {
            dir.x = (float)(s8)MBPadStkX2(playerNo);
            dir.y = (float)(s8)MBPadStkY2(playerNo);
        } else {
            W03GridStkGet(idx, playerNo, (float *)&dir);
        }

        dx = dir.x;
        dz = -dir.y;
        len = sqrtf(dx * dx + dz * dz);

        if (len > 0.0f) {
            dx = dx / len;
            dz = dz / len;
            if (len > 64.0f) {
                len = 64.0f;
            }
            speed = len * 7000.0f / 64.0f;
            obj->velX = obj->velX + (1.0f / 60.0f) * (dx * speed);
            obj->velZ = obj->velZ + (1.0f / 60.0f) * (dz * speed);

            vlen2 = obj->velX * obj->velX + obj->velZ * obj->velZ;
            vlen = sqrtf(vlen2);
            if (vlen != 0.0f) {
                obj->velX = obj->velX / vlen;
                obj->velZ = obj->velZ / vlen;
                if (vlen > 300.0f) {
                    vlen = 300.0f;
                }
                obj->velX = obj->velX * vlen;
                obj->velZ = obj->velZ * vlen;
            }

            obj->rot = MBAngleEaseOut(obj->rot,
                (float)(180.0 * (atan2(obj->velX, obj->velZ) / 3.141592653589793)), 0.2f);

            motNo = obj->mot38;
            attr = 0x40000001;
            if (obj->state != 4) {
                obj->state = 1;
            }
            obj->counter = obj->counter + 5;
            if (obj->audio == -1) {
                obj->audio = MBAudFXPosPlay(0x4A3, &obj->pos);
            } else {
                MBAudFXPosPanning(obj->audio, &obj->pos);
            }
        } else {
            obj->velX = obj->velZ = 0.0f;

            motNo = obj->mot36;
            attr = 0x40000001;
            if (obj->state != 4) {
                obj->state = 0;
            }
            obj->counter = obj->counter + 2;
            if (obj->audio != -1) {
                MBAudFXStop(obj->audio);
                obj->audio = -1;
            }
        }

        if (obj->counter >= 60) {
            W03DustSet(&obj->pos, 0.6f + 0.1f * W03RANDF(), 0);
            obj->counter = 0;
        }
        break;

    case 2:
        MBPlayerMotionShiftSet(playerNo, 4, 0.0f, 8.0f, 0);
        obj->state = 3;
        obj->timer = 0x19;
        obj->velX = obj->velZ = 0.0f;
        omVibrate((s16)playerNo, 0x14, 4, 4);
        break;

    case 3:
        if (--obj->timer <= 0) {
            W03DustSet(&obj->pos, 1.25f, 1);
            obj->state = 4;
            obj->timer = 0x78;
            MBPlayerMotionShiftSet(playerNo, obj->mot36, 0.0f, 8.0f, 0x40000001);
        }
        break;
    }

    if (obj->timer != -1) {
        if (obj->state >= 4) {
            MBPlayerDispSet(playerNo, (obj->timer & 4) != 0);
            obj->timer--;
        }
    }
    if (obj->timer <= -1) {
        MBPlayerDispSet(playerNo, 1);
        obj->timer = -1;
    }

    obj->pos.x = obj->pos.x + (1.0f / 60.0f) * obj->velX;
    obj->pos.z = obj->pos.z + (1.0f / 60.0f) * obj->velZ;
    obj->velX *= 0.95f;
    obj->velZ *= 0.95f;

    if (motNo >= 0) {
        if (MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) < 0) {
            MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 8.0f, attr);
        }
    }
}

void W03OverlapResolve(int arg)
{
    int i = 0;
    while (W03OverlapPass(arg) != 0 && i < 50) {
        i++;
    }
}

int W03OverlapPass(int arg)
{
    Vec dir;
    Vec offset[8];
    int i;
    int j;
    W03OVERLAPOBJ *a;
    int count;
    W03OVERLAPOBJ *b;
    float dist;
    float push;
    float min;

    count = 0;
    min = 0.0001f;
    for (i = 0; i < arg; i++) {
        offset[i].x = offset[i].y = offset[i].z = 0.0f;
    }
    for (i = 0; i < arg; i++) {
        a = &W03EventPlayerTbl[i];
        for (j = i + 1; j < MBPlayerNum; j++) {
            b = &W03EventPlayerTbl[j];
            PSVECSubtract(&a->pos, &b->pos, &dir);
            dist = PSVECMag(&dir);
            if (dist < 160.0f) {
                PSVECNormalize(&dir, &dir);
                push = 0.5f * (160.0f - dist) + min;
                PSVECScale(&dir, &dir, push);
                PSVECAdd(&offset[i], &dir, &offset[i]);
                PSVECSubtract(&offset[j], &dir, &offset[j]);
                count++;
            }
        }
    }
    for (i = 0; i < arg; i++) {
        a = &W03EventPlayerTbl[i];
        PSVECAdd(&a->pos, &offset[i], &a->pos);
        dir.x = a->pos.x - W03OasisPos.x;
        dir.y = 0.0f;
        dir.z = a->pos.z - W03OasisPos.z;
        dist = PSVECMag(&dir);
        if (dist > 570.0f) {
            PSVECNormalize(&dir, &dir);
            a->pos.x = W03OasisPos.x + 570.0f * dir.x;
            a->pos.z = W03OasisPos.z + 570.0f * dir.z;
        }
    }
    return count;
}

void W03CoinCreate(void)
{
    W03COIN *coin;
    int i;

    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        coin->used = 0;
        coin->dispF = 0;
        coin->unk34 = -1;
        coin->unk3C = 0;
        coin->unk40 = 0;
        coin->unk38 = -1;
        if (i < 50) {
            coin->mdl = MBCoinObjCreate2();
            coin->kind = 0;
            MBCoinMdlDispSet(coin->mdl, coin->dispF);
            MBCoinMdlScaleSet(coin->mdl, 0.8f, 0.8f, 0.8f);
        } else {
            coin->mdl = MBModelCreate(0xF30011, NULL, TRUE);
            coin->kind = 1;
            MBModelDispSet(coin->mdl, coin->dispF);
            MBModelScaleSet(coin->mdl, 0.8f, 0.8f, 0.8f);
        }
        coin->shadowMdl = MBModelCreate(0xF3000D, NULL, TRUE);
        MBModelLayerSet(coin->shadowMdl, 3);
        MBModelDispSet(coin->shadowMdl, FALSE);
    }
}

/* Release every coin model and its shadow. */
void W03CoinUpdate(void)
{
    int cand[8];
    HuVecF pos;
    HuVecF pdiff;
    HuVecF diff;
    HuVecF nrm;
    HuVecF tmp;
    W03COIN *coin;
    float dist;
    float dot;
    int j;
    W03OVERLAPOBJ *obj;
    int nCand;
    int i;
    int idx;
    int playerNo;

    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->used == 0) {
            continue;
        }
        if (coin->unk38 == 0) {
            coin->vel.y += (1.0f / 60.0f) * -980.0f;
            coin->pos.x += (1.0f / 60.0f) * coin->vel.x;
            coin->pos.y += (1.0f / 60.0f) * coin->vel.y;
            coin->pos.z += (1.0f / 60.0f) * coin->vel.z;
        } else if (coin->unk38 == 1) {
            coin->vel.y += (1.0f / 60.0f) * (3.0f * -980.0f);
            coin->pos.x += (1.0f / 60.0f) * coin->vel.x;
            coin->pos.y += (1.0f / 60.0f) * coin->vel.y;
            coin->pos.z += (1.0f / 60.0f) * coin->vel.z;
        }

        diff.x = coin->pos.x - W03OasisPos.x;
        diff.y = 0.0f;
        diff.z = coin->pos.z - W03OasisPos.z;
        dist = PSVECMag(&diff);
        if (dist > 600.0f) {
            PSVECNormalize(&diff, &nrm);
            coin->pos.x = W03OasisPos.x + 600.0f * nrm.x;
            coin->pos.z = W03OasisPos.z + 600.0f * nrm.z;
            PSVECNormalize(&diff, &diff);
            dot = (-coin->vel.x) * diff.x + (-coin->vel.z) * diff.z;
            coin->vel.x = coin->vel.x + diff.x * dot;
            coin->vel.z = coin->vel.z + diff.z * dot;
        }

        coin->rot.y += 3.0f;
        if (coin->rot.y >= 360.0f) {
            coin->rot.y -= 360.0f;
        }

        if (coin->pos.y < W03OasisPos.y) {
            if (coin->vel.y < 0.0f) {
                coin->vel.y = 0.15f * -coin->vel.y;
                coin->vel.x = coin->vel.z = 0.0f;
                coin->pos.y = W03OasisPos.y;
                coin->unk40++;
                if (coin->unk34 < 0) {
                    coin->unk34 = 180;
                }
                if (coin->unk40 == 1) {
                    tmp = coin->pos;
                    tmp.y = W03OasisPos.y;
                    W03DustSet(&tmp, 0.9f, 1);
                    coin->unk3C = 60;
                }
            }
        }

        if (coin->unk40 >= 3) {
            coin->unk3C++;
            if (coin->unk3C >= 60) {
                tmp = coin->pos;
                tmp.y = W03OasisPos.y;
                W03DustSet(&tmp, 0.5f, 0);
                coin->unk3C = 0;
            }
        }

        if (coin->unk34 > 0 && coin->unk40 >= 1) {
            if ((u32)coin->unk34 < 60) {
                if (coin->kind == 0) {
                    MBCoinMdlDispSet(coin->mdl, (coin->unk34 & 4) != 0);
                } else if (coin->kind == 1) {
                    MBModelDispSet(coin->mdl, (coin->unk34 & 4) != 0);
                }
            }
            if (--coin->unk34 == 0) {
                coin->used = 0;
                if (coin->kind == 0) {
                    MBCoinMdlDispSet(coin->mdl, FALSE);
                } else if (coin->kind == 1) {
                    MBModelDispSet(coin->mdl, FALSE);
                }
                MBModelDispSet(coin->shadowMdl, FALSE);
                continue;
            }
        }

        if (coin->used != 0) {
            if (coin->kind == 0) {
                MBCoinMdlPosSetV(coin->mdl, &coin->pos);
                MBCoinMdlRotSetV(coin->mdl, &coin->rot);
            } else if (coin->kind == 1) {
                MBModelPosSetV(coin->mdl, &coin->pos);
                MBModelRotSetV(coin->mdl, &coin->rot);
            }
            MBModelPosSet(coin->shadowMdl, coin->pos.x, W03OasisPos.y, coin->pos.z);
        }

        for (j = 0, nCand = 0; j < W03EventPlayerNum; j++) {
            playerNo = W03EventPlayerNo[j];
            obj = &W03EventPlayerTbl[j];
            MBPlayerPosGet(playerNo, &pos);
            PSVECSubtract(&pos, &coin->pos, &pdiff);
            dist = PSVECMag(&pdiff);
            if (dist < 100.0f) {
                if (*(s32 *)((u8 *)obj + 0x44) <= 1 || *(s32 *)((u8 *)obj + 0x44) >= 4) {
                    cand[nCand++] = j;
                }
            }
        }

        if (nCand != 0) {
            coin->used = 0;
            coin->unk38 = -1;
            idx = cand[MBRandMod(nCand)];
            obj = &W03EventPlayerTbl[idx];
            if (coin->kind == 0) {
                MBCoinCollectEffCreate(&coin->pos);
                *(s32 *)((u8 *)obj + 0x4C) = *(s32 *)((u8 *)obj + 0x4C) + 1;
            } else if (coin->kind == 1) {
                MBCoin3EffCreate(&coin->pos);
                *(s32 *)((u8 *)obj + 0x4C) = *(s32 *)((u8 *)obj + 0x4C) + 5;
            }
            if (coin->kind == 0) {
                MBCoinMdlDispSet(coin->mdl, FALSE);
            } else if (coin->kind == 1) {
                MBModelDispSet(coin->mdl, FALSE);
            }
            MBModelDispSet(coin->shadowMdl, FALSE);
        }
    }
}

void W03CoinKill(void)
{
    W03COIN *coin;
    int i;

    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->kind == 0) {
            MBCoinMdlNumDec(coin->mdl);
        } else if (coin->kind == 1) {
            MBModelKill(coin->mdl);
        }
        if (coin->shadowMdl != -1) {
            MBModelKill(coin->shadowMdl);
        }
    }
}

void W03CoinDrop(int kind)
{
    W03COIN *coin;
    float angle;
    float radius;
    int i;

    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->used == 0 && coin->kind == kind) {
            break;
        }
    }
    if (i >= 52) {
        return;
    }
    coin->used = 1;
    coin->unk38 = 0;
    angle = 360.0f * W03RANDF();
    radius = 650.0f * W03RANDF() - 50.0f;
    coin->pos.x = W03OasisPos.x + radius * MBCosDeg(angle);
    coin->pos.y = 1000.0f + W03OasisPos.y;
    coin->pos.z = W03OasisPos.z + radius * MBSinDeg(angle);
    coin->vel.x = coin->vel.y = coin->vel.z = 0.0f;
    coin->rot.x = coin->rot.z = 0.0f;
    coin->rot.y = MBRandMod(360);
    coin->unk34 = -1;
    coin->unk40 = 0;
    coin->unk3C = 0;
    if (coin->kind == 0) {
        MBCoinMdlPosSetV(coin->mdl, &coin->pos);
        MBCoinMdlRotSetV(coin->mdl, &coin->rot);
        MBCoinMdlDispSet(coin->mdl, TRUE);
    } else if (coin->kind == 1) {
        MBModelPosSetV(coin->mdl, &coin->pos);
        MBModelRotSetV(coin->mdl, &coin->rot);
        MBModelDispSet(coin->mdl, TRUE);
    }
    MBModelDispSet(coin->shadowMdl, TRUE);
    MBModelPosSet(coin->shadowMdl, coin->pos.x, W03OasisPos.y, coin->pos.z);
}

/* Start every live coin's fall-away timer; returns TRUE once no coin is left in use. */
int W03CoinFadeStart(void)
{
    W03COIN *coin;
    int i;
    int usedNum;

    coin = W03CoinTbl;
    usedNum = 0;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->used != 0) {
            usedNum++;
            if (coin->unk40 == 0) {
                coin->unk34 = 60;
            }
        }
    }
    if (usedNum == 0) {
        return TRUE;
    }
    return FALSE;
}

void fn_1_12CFC(int idx)
{
    W03OVERLAPOBJ *obj = &W03EventPlayerTbl[idx];
    W03COIN *coin;
    float angle;
    float radius;
    int i;

    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->used == 0 && coin->kind == 0) {
            break;
        }
    }
    if (i >= 52) {
        return;
    }
    coin->used = 1;
    coin->unk38 = 1;
    angle = 360.0f * W03RANDF();
    radius = 200.0f + 200.0f * W03RANDF();
    coin->pos = obj->pos;
    coin->vel.x = radius * MBCosDeg(angle);
    coin->vel.y = 1200.0f + 400.0f * W03RANDF();
    coin->vel.z = radius * MBSinDeg(angle);
    coin->rot.x = coin->rot.z = 0.0f;
    coin->rot.y = MBRandMod(360);
    coin->unk34 = -1;
    coin->unk40 = 0;
    coin->unk3C = 0;
    MBCoinMdlDispSet(coin->mdl, TRUE);
    MBModelDispSet(coin->shadowMdl, TRUE);
}

void W03RoamerUpdate(int a)
{
    volatile float eps;
    float dir[3];
    HuVecF pp;
    HuVecF d;
    HuVecF vec;
    int cand[8];
    Mtx mtx;
    W03OVERLAPOBJ *obj;
    int pick;
    int cnt;
    W03OVERLAPOBJ *ov;
    float fx;
    float step;
    float motTime;
    float spd;
    float scale;
    float fz;
    float len;
    int player;
    int i;
    W03COMOBJ *com;
    int n;

    obj = &W03RoamerTbl[a];
    eps = 0.0001f;

    switch (obj->mode) {
    case 0:
        obj->timer -= 1;
        obj->stepTimer += 1;
        if (obj->timer <= 0) {
            obj->mode = 1;
            obj->timer = 0;
        }
        break;

    case 1:
        obj->target.x = W03OasisPos.x + MBCosDeg(360.0f * W03RANDF()) * (500.0f * W03RANDF());
        obj->target.z = W03OasisPos.z + MBSinDeg(360.0f * W03RANDF()) * (500.0f * W03RANDF());
        obj->target.y = W03OasisPos.y;
        obj->speed = 2.0f;
        obj->timer = 300;
        obj->mode = 3;
        break;

    case 2:
    case 3:
        W03RoamerStkGet(obj, dir);
        fx = dir[0];
        fz = -dir[1];
        len = sqrtf(fx * fx + fz * fz);
        if (len > 0.0f) {
            fx = fx / len;
            fz = fz / len;
            if (len > 64.0f) {
                len = 64.0f;
            }
            step = 7000.0f * len / 64.0f;
            obj->vel.x = obj->vel.x + (1.0f / 60.0f) * (fx * step);
            obj->vel.z = obj->vel.z + (1.0f / 60.0f) * (fz * step);
            spd = sqrtf(obj->vel.x * obj->vel.x
                + obj->vel.z * obj->vel.z);
            if (spd != 0.0f) {
                obj->vel.x = obj->vel.x / spd;
                obj->vel.z = obj->vel.z / spd;
                if (spd > 300.0f) {
                    spd = 300.0f;
                }
                obj->vel.x = obj->vel.x * spd;
                obj->vel.z = obj->vel.z * spd;
            }
            obj->rotY = MBAngleEaseOut(
                obj->rotY,
                (float)(180.0 * (atan2(obj->vel.x, obj->vel.z) / 3.1415926535897931)),
                0.2f);
            obj->stepTimer += 4;
        } else {
            obj->vel.x = obj->vel.z = 0.0f;
            obj->stepTimer += 1;
        }
        obj->pos.x = obj->pos.x + (1.0f / 60.0f) * obj->vel.x;
        obj->pos.z = obj->pos.z + (1.0f / 60.0f) * obj->vel.z;
        W03RoamerOverlapResolve();
        vec.x = obj->pos.x - W03OasisPos.x;
        vec.y = 0.0f;
        vec.z = obj->pos.z - W03OasisPos.z;
        len = PSVECMag(&vec);
        if (len > 550.0f) {
            PSVECNormalize(&vec, &vec);
            obj->pos.x = W03OasisPos.x + 550.0f * vec.x;
            obj->pos.z = W03OasisPos.z + 550.0f * vec.z;
        }
        MBModelPosSetV(W03BoardWork.mdl40[a], &obj->pos);
        MBModelRotSet(W03BoardWork.mdl40[a], 0.0f, obj->rotY, 0.0f);
        motTime = MBMotionTimeGet(W03BoardWork.mdl40[a]);
        if (motTime == 20.0f || motTime == MBMotionMaxTimeGet(W03BoardWork.mdl40[a]) - 2.0f) {
            MBAudFXPosPlay(0x4A4, &obj->pos);
        }
        obj->timer -= 1;
        Hu3DModelObjMtxGet(MBModelIDGet(W03BoardWork.mdl40[a]), "itemhook_M", mtx);
        obj->home.x = mtx[0][3];
        obj->home.y = mtx[1][3];
        obj->home.z = mtx[2][3];
        vec.x = obj->pos.x - obj->target.x;
        vec.y = 0.0f;
        vec.z = obj->pos.z - obj->target.z;
        len = PSVECMag(&vec);
        if (len <= 50.0f || obj->timer <= 0) {
            obj->mode = 1;
        }
        break;
    }

    if (obj->stepTimer >= 60) {
        W03DustSet(&obj->pos, 0.7f, 0);
        obj->stepTimer = 0;
    }

    for (i = 0, cnt = 0; i < W03EventPlayerNum; i++) {
        player = W03EventPlayerNo[i];
        com = (W03COMOBJ *)&W03EventPlayerTbl[i];
        MBPlayerPosGet(player, &pp);
        PSVECSubtract(&pp, &obj->home, &d);
        len = PSVECMag(&d);
        if (len < 100.0f * 0.6f && com->state <= 1) {
            cand[cnt++] = i;
        } else {
            PSVECSubtract(&pp, &obj->pos, &d);
            len = PSVECMag(&d);
            if (len < 100.0f) {
                PSVECNormalize(&d, &d);
                scale = 0.5f * (100.0f - len) + eps;
                PSVECScale(&d, &d, scale);
                PSVECAdd(&com->pos, &d, &com->pos);
                PSVECSubtract(&obj->pos, &d, &obj->pos);
            }
        }
    }

    if (cnt != 0) {
        pick = cand[MBRandMod(cnt)];
        com = (W03COMOBJ *)&W03EventPlayerTbl[pick];
        com->state = 2;
        n = MBRandMod(3) + 1;
        for (i = 0; i < n; i++) {
            if (com->coinNum == 0) {
                continue;
            }
            ov = &W03EventPlayerTbl[pick];
            W03CoinSpawn(&ov->pos);
            com->coinNum--;
        }
        obj->mode = 0;
        obj->timer = MBRandMod(30) + 30;
        obj->wait = MBRandMod(120) + 120;
        obj->counter = 0;
    }
}

void W03RoamerStkGet(W03OVERLAPOBJ *obj, float *out)
{
    HuVecF diff;
    float angle;

    obj->wait--;
    if (obj->wait <= 0) {
        W03RoamerTargetSet(obj);
    }
    PSVECSubtract(&obj->target, &obj->pos, &diff);
    diff.y = 0.0f;
    angle = 180.0 * (atan2(diff.x, diff.z) / 3.141592653589793);
    out[0] = obj->speed * MBSinDeg(angle);
    out[1] = obj->speed * -MBCosDeg(angle);
}

/* Pick the nearest human-or-COM player within 300 units as the roamer's target, otherwise go idle. */
void W03RoamerTargetSet(W03OVERLAPOBJ *obj)
{
    HuVecF diff;
    float dist[8];
    HuVecF pos[8];
    float minDist;
    int found;
    int i;
    int playerNo;

    for (i = 0; i < W03EventPlayerNum; i++) {
        playerNo = W03EventPlayerNo[i];
        MBPlayerPosGet(playerNo, &pos[i]);
        PSVECSubtract(&pos[i], &obj->home, &diff);
        dist[i] = PSVECMag(&diff);
    }
    minDist = 9999.9f;
    found = 0;
    for (i = 0; i < W03EventPlayerNum; i++) {
        if (dist[i] < 300.0f && dist[i] < minDist) {
            obj->target = pos[i];
            obj->speed = 10.0f;
            obj->mode = 2;
            minDist = dist[i];
            found = 1;
            obj->counter++;
        }
    }
    if ((u32)obj->counter >= 180 || (obj->mode == 2 && !found)) {
        obj->mode = 1;
        if (obj->counter >= 120) {
            obj->wait = 120 + MBRandMod(120);
            obj->counter = 0;
        }
    }
}

/* Push the two fixed roamers apart when they get closer than 160 units. */
void W03RoamerOverlapResolve(void)
{
    HuVecF diff;
    HuVecF push[2];
    int i;
    int j;
    W03OVERLAPOBJ *a;
    int count;
    W03OVERLAPOBJ *b;
    float dist;
    float scale;
    float eps;

    count = 0;
    eps = 0.0001f;
    for (i = 0; i < 2; i++) {
        push[i].x = push[i].y = push[i].z = 0.0f;
    }
    for (i = 0; i < 2; i++) {
        a = &W03RoamerTbl[i];
        for (j = i + 1; j < 2; j++) {
            b = &W03RoamerTbl[j];
            PSVECSubtract(&a->pos, &b->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 160.0f) {
                PSVECNormalize(&diff, &diff);
                scale = 0.5f * (160.0f - dist) + eps;
                PSVECScale(&diff, &diff, scale);
                PSVECAdd(&push[i], &diff, &push[i]);
                PSVECSubtract(&push[j], &diff, &push[j]);
                count++;
            }
        }
    }
    a = W03RoamerTbl;
    for (i = 0; i < 2; i++, a++) {
        PSVECAdd(&a->pos, &push[i], &a->pos);
    }
}

/* COM stick input towards the next grid cell on the cheapest route. */
void W03GridStkGet(int idx, int playerNo, float *out)
{
    W03OVERLAPOBJ *player = &W03EventPlayerTbl[idx];
    HuVecF target;
    HuVecF cur;
    HuVecF diff;
    W03GridPoint goal;
    W03GridPoint next;
    float angle;

    player->cell.x = (int)((650.0f + (player->pos.x - W03OasisPos.x)) / 86.666664f) + 1;
    player->cell.y = (int)((650.0f + (player->pos.z - W03OasisPos.z)) / 86.666664f) + 1;
    W03GridCostSet(playerNo);
    W03GridDistFill(&player->cell);
    if (W03GridGoalPick(&goal)) {
        W03GridRoutePlan(&player->cell, &goal, &next);
        target.x = 43.333332f + ((W03OasisPos.x - 650.0f) + 86.666664f * (next.x - 1));
        target.y = 0.0f;
        target.z = 43.333332f + ((W03OasisPos.z - 650.0f) + 86.666664f * (next.y - 1));
        MBPlayerPosGet(playerNo, &cur);
        PSVECSubtract(&target, &cur, &diff);
        diff.y = 0.0f;
        if (player->cell.x != goal.x || player->cell.y != goal.y) {
            angle = 180.0 * (atan2(diff.x, diff.z) / 3.141592653589793);
            out[0] = 70.0f * MBSinDeg(angle);
            out[1] = 70.0f * -MBCosDeg(angle);
        } else {
            out[0] = out[1] = 0.0f;
        }
    } else {
        out[0] = out[1] = 0.0f;
    }
}

/* COM stick input towards the goal chosen by W03ComGoalSet. */
void W03ComGoalStkGet(W03COMOBJ *obj, float *out)
{
    HuVecF diff;
    float angle;

    W03ComGoalSet(obj);
    PSVECSubtract(&obj->goal, &obj->pos, &diff);
    diff.y = 0.0f;
    angle = 180.0 * (atan2(diff.x, diff.z) / 3.141592653589793);
    if (obj->goalKind == 2) {
        angle -= 180.0f;
    }
    out[0] = 70.0f * MBSinDeg(angle);
    out[1] = 70.0f * -MBCosDeg(angle);
}

/* Pick the nearest coin (mode 1) or fixed roamer (mode 2) as the COM object's goal. */
void W03ComGoalSet(W03COMOBJ *obj)
{
    W03COIN *coin;
    W03OVERLAPOBJ *fixedObj;
    HuVecF diff;
    float dist;
    float minDist;
    int found;
    int i;

    found = 0;
    minDist = 9999.9f;
    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->used == 0) {
            continue;
        }
        PSVECSubtract(&coin->pos, &obj->pos, &diff);
        dist = PSVECMag(&diff);
        if (dist < 300.0f && dist < minDist) {
            obj->goal = coin->pos;
            obj->goalKind = 1;
            minDist = dist;
            found = 1;
        }
    }
    minDist = 9999.9f;
    fixedObj = W03RoamerTbl;
    for (i = 0; i < 2; i++, fixedObj++) {
        PSVECSubtract(&fixedObj->pos, &obj->pos, &diff);
        dist = PSVECMag(&diff);
        if (dist < 500.0f && dist < minDist) {
            obj->goal = fixedObj->pos;
            obj->goalKind = 2;
            minDist = dist;
            found = 1;
        }
    }
    if (!found && obj->goalKind != 0) {
        obj->goalKind = 0;
        obj->idle = 1;
    }
}

/* oasis event helper: creates the 32 + 32 hidden objects (models 0xF3000E and 0xF30010) with alpha 255, free flag 0. */
void W03DustCreate(void)
{
    int i;
    int mdl;

    for (i = 0; i < 32; i++) {
        mdl = MBModelCreate(0xF3000E, NULL, TRUE);
        W03BoardWork.mdl4C[i] = mdl;
        MBModelDispSet(mdl, FALSE);
        MBModelLayerSet(mdl, 5);
        lbl_1_bss_BF0[i] = 0;
        lbl_1_bss_B70[i] = 255;
    }
    for (i = 0; i < 32; i++) {
        mdl = MBModelCreate(0xF30010, NULL, TRUE);
        W03BoardWork.mdlCC[i] = mdl;
        MBModelDispSet(mdl, FALSE);
        MBModelLayerSet(mdl, 5);
        lbl_1_bss_AF0[i] = 0;
        lbl_1_bss_A70[i] = 255;
    }
}

/* Hide finished effect models and release their slots. */
void W03DustUpdate(void)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (lbl_1_bss_BF0[i] != 0 && MBMotionEndCheck(W03BoardWork.mdl4C[i])) {
            MBModelDispSet(W03BoardWork.mdl4C[i], FALSE);
            MBMotionTimeSet(W03BoardWork.mdl4C[i], 0.0f);
            MBMotionSpeedSet(W03BoardWork.mdl4C[i], 0.0f);
            lbl_1_bss_BF0[i] = 0;
        }
    }
    for (i = 0; i < 32; i++) {
        if (lbl_1_bss_AF0[i] != 0 && MBMotionEndCheck(W03BoardWork.mdlCC[i])) {
            MBModelDispSet(W03BoardWork.mdlCC[i], FALSE);
            MBMotionTimeSet(W03BoardWork.mdlCC[i], 0.0f);
            MBMotionSpeedSet(W03BoardWork.mdlCC[i], 0.0f);
            lbl_1_bss_AF0[i] = 0;
        }
    }
}

/* Kill the dust effect models. */
void W03DustKill(void)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (W03BoardWork.mdl4C[i] != -1) {
            MBModelKill(W03BoardWork.mdl4C[i]);
        }
    }
    for (i = 0; i < 32; i++) {
        if (W03BoardWork.mdlCC[i] != -1) {
            MBModelKill(W03BoardWork.mdlCC[i]);
        }
    }
}

/* oasis event helper: takes the first free object of kind 0 (0xF3000E set) or 1 (0xF30010 set), shows it at pos. */
void W03DustSet(HuVecF *pos, float scale, int kind)
{
    int i;

    switch (kind) {
        case 0:
            for (i = 0; i < 32; i++) {
                if (lbl_1_bss_BF0[i] == 0) {
                    lbl_1_bss_BF0[i] = 1;
                    lbl_1_bss_B70[i] = 255;
                    MBModelDispSet(W03BoardWork.mdl4C[i], TRUE);
                    MBModelPosSetV(W03BoardWork.mdl4C[i], pos);
                    MBModelScaleSet(W03BoardWork.mdl4C[i], scale, scale, scale);
                    MBModelAlphaSet(W03BoardWork.mdl4C[i], lbl_1_bss_B70[i]);
                    MBMotionTimeSet(W03BoardWork.mdl4C[i], 25.0f);
                    MBMotionSpeedSet(W03BoardWork.mdl4C[i], 1.0f);
                    break;
                }
            }
            break;
        case 1:
            for (i = 0; i < 32; i++) {
                if (lbl_1_bss_AF0[i] == 0) {
                    lbl_1_bss_AF0[i] = 1;
                    lbl_1_bss_A70[i] = 255;
                    MBModelDispSet(W03BoardWork.mdlCC[i], TRUE);
                    MBModelPosSetV(W03BoardWork.mdlCC[i], pos);
                    MBModelScaleSet(W03BoardWork.mdlCC[i], scale, scale, scale);
                    MBModelAlphaSet(W03BoardWork.mdlCC[i], lbl_1_bss_A70[i]);
                    MBMotionTimeSet(W03BoardWork.mdlCC[i], 5.0f);
                    MBMotionSpeedSet(W03BoardWork.mdlCC[i], 0.9f);
                    break;
                }
            }
            break;
    }
}

/* Creates the Sphinx event models (W03SphinxKill kills them) and syncs the space types. */
void W03SphinxCreate(void)
{
    int partyF = GwSystem.partyF;
    int i;
    int mdl;

    if (partyF == 0) {
        mdl = MBModelCreate(0xF3003F, NULL, FALSE);
        W03BoardWork.mdl1C8 = mdl;
        MBModelHookSet(W03BoardWork.mainMdl, "sphinx_h1", W03BoardWork.mdl1C8);
        MBMotionTimeSet(mdl, 0.0f);
        MBMotionSpeedSet(mdl, 0.0f);
        mdl = MBModelCreate(0xF30040, NULL, FALSE);
        W03BoardWork.mdl20C = mdl;
        MBModelHookSet(W03BoardWork.mdl1C8, "t_box_h", mdl);
        MBMotionTimeSet(mdl, 0.0f);
        MBMotionSpeedSet(mdl, 0.0f);
        if (MBSaveNewF == 0) {
            MBMotionTimeSet(W03BoardWork.mdl20C, MBMotionMaxTimeGet(W03BoardWork.mdl20C));
            MBMotionSpeedSet(W03BoardWork.mdl20C, 0.0f);
        }
    } else {
        mdl = MBModelCreate(0xF30023, NULL, FALSE);
        W03BoardWork.mdl1C8 = mdl;
        MBModelHookSet(W03BoardWork.mainMdl, "sphinx_h1", W03BoardWork.mdl1C8);
        MBMotionTimeSet(mdl, 0.0f);
        MBMotionSpeedSet(mdl, 0.0f);
    }
    mdl = MBModelCreate(0xF30024, NULL, FALSE);
    W03BoardWork.mdl1C4 = mdl;
    MBMotionTimeSet(mdl, 0.0f);
    MBMotionSpeedSet(mdl, 1.0f);
    MBModelAttrSet(mdl, 0x40000001);
    MBModelHookSet(W03BoardWork.mdl1C8, "eye_h", mdl);
    for (i = 0; i < 4; i++) {
        mdl = MBModelCreate(0xF30029, NULL, TRUE);
        W03BoardWork.mdl1CC[i] = mdl;
        MBModelDispSet(mdl, FALSE);
        MBMotionTimeSet(mdl, 0.0f);
        MBMotionSpeedSet(mdl, 0.0f);
        MBModelAttrSet(mdl, 0x40000001);
    }
    W03StarSpaces.numA = MBMasuTypeTblGet(1, W03StarSpaces.listA);
    W03StarSpaces.numB = MBMasuTypeTblGet(2, W03StarSpaces.listB);
    W03SphinxTurnReset();
}

/* Hatena flag 0x40 (Sphinx) event: camera and windows, then the coin or Star result. */
void W03SphinxEvent(int playerNo, s16 masuId)
{
    static HuVecF ofsTbl[4] = { { -500.0f, 400.0f, -400.0f }, { 500.0f, 400.0f, -400.0f }, { -200.0f, 400.0f, -200.0f }, { 200.0f, 400.0f, -200.0f } };
    static float viewZoom = 2500.0f;
    static float viewZoomFar = 5500.0f;
    static HuVecF viewRot = { -10.0f, 0.0f, 0.0f };
    static HuVecF viewRotFar = { -35.0f, 0.0f, 0.0f };
    int i;
    int win;
    int n;
    int r27;
    int r26;
    int r25;
    int r24;
    int snd;
    s16 mdlA;
    s16 mdlB;
    s16 mdlC;
    s16 mdlD;
    s16 mdlE;
    s16 mdlF;
    s16 mdlG;
    s16 mdlH;
    s16 mdlI;
    s16 mdlJ;
    s16 mdlK;
    s16 mdlL;
    float t;
    float f30;
    float f29;
    HuVecF posF0[4];
    W03STARANIM star;
    Mtx mtx;
    HuVecF pos8C;
    HuVecF pos80;
    HuVecF pos74;
    HuVecF pos68;
    HuVecF dir;
    HuVecF tgt;
    s32 players[2];
    HuVec2f winPos;

    if (GWPartyGet() == FALSE) {
        MBWalkNumDispSet(playerNo, 0);
    }
    MBCameraPush();
    MBMasuPosGet(masuId, &pos74);
    pos74.y += 400.0f;
    MBPlayerStopWait(playerNo);
    players[0] = playerNo;
    players[1] = (s16)MBPlayerOtherGet(playerNo);
    if (players[1] >= 0) {
        n = 2;
    } else {
        n = 1;
    }
    for (i = 0; i < n; i++) {
        MBPlayerRotateStart(players[i], 180, 15);
    }
    while (!MBPlayerRotateCheck(players[0])) {
        HuPrcVSleep();
    }
    if (GWPartyGet() == FALSE) {
        MBWipeDissolveFadeOut();
    } else {
        MBWipeSpecialFadeInCreate(1, 60);
    }
    if (GWPartyGet() != FALSE) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != players[0] && i != players[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
    }
    MBPlayerPosGet(playerNo, &pos68);
    pos74.y += 100.0f;
    MBCameraPosViewSet(&pos74, &viewRot, NULL, viewZoom, -1.0f, -1);
    MBMotionTimeSet((s16)W03BoardWork.mdl1C4, 0.0f);
    MBMotionSpeedSet((s16)W03BoardWork.mdl1C4, 0.0f);
    MBPlayerPosGet(playerNo, &pos8C);
    MBStatusDispForceSetAll(FALSE);
    if (GWPartyGet() == FALSE) {
        MBWipeDissolveFadeIn();
    } else {
        MBWipeSpecialFadeOutCreate(1, 60);
    }
    HuPrcVSleep();
    HuPrcSleep(10);
    MBPlayerMotionShiftSet(playerNo, 2, 0.0f, 8.0f, 0x40000001);
    for (i = 0; i <= 30U; i++) {
        t = (float)i / 30.0f;
        pos80 = pos8C;
        pos80.z -= 150.0f * t;
        MBPlayerPosSetV(playerNo, &pos80);
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) {
        posF0[i].x = pos68.x + ofsTbl[i].x;
        posF0[i].y = pos68.y + ofsTbl[i].y;
        posF0[i].z = pos68.z + ofsTbl[i].z;
    }

    if (GWPartyGet() == FALSE && MBPlayerStarGet(playerNo) >= 1) {
        MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
        mdlA = (s16)W03BoardWork.mdl1C8;
        MBModelAttrSet(mdlA, 0x40000001);
        MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        MBAudFXPlay(0x4A5);
        win = MBWinCreate(1, 0x150050, -1);
        MBWinWait((s16)win);
        mdlB = (s16)W03BoardWork.mdl1C8;
        MBModelAttrReset(mdlB, 0x40000001);
        while (!MBMotionEndCheck((s16)W03BoardWork.mdl1C8)) {
            HuPrcVSleep();
        }
        HuPrcSleep(10);
        star.obj = MBStarObjCreate();
        MBPlayerPosGet(playerNo, &star.pos);
        star.pos.y += 100.0f;
        star.rot.x = star.rot.y = star.rot.z = 0.0f;
        snd = MBAudFXPlay(0x21);
        MBAudFXPlay(0x22);
        for (i = 0; i <= 90U; i++) {
            t = (float)i / 90.0f;
            MBStarObjPosSet(star.obj, star.pos.x, star.pos.y + 100.0f * (3.0f * t), star.pos.z);
            star.rot.y = 720.0f * t;
            MBStarObjRotSetV(star.obj, &star.rot);
            star.scale.x = star.scale.y = star.scale.z = t;
            MBStarObjScaleSetV(star.obj, &star.scale);
            HuPrcVSleep();
        }
        MBAudFXStop(snd);
        HuPrcSleep(20);
        MBStarObjPosGet(star.obj, &star.pos);
        Hu3DModelObjMtxGet(MBModelIDGet((s16)W03BoardWork.mainMdl), "t_box_h", mtx);
        tgt.x = mtx[0][3];
        tgt.y = mtx[1][3];
        tgt.z = mtx[2][3];
        dir.x = tgt.x - star.pos.x;
        dir.y = tgt.y - star.pos.y;
        dir.z = tgt.z - star.pos.z;
        MBAudFXPlay(0x1F);
        for (i = 0; i <= 90U; i++) {
            t = (float)i / 90.0f;
            if (t >= 0.6f) {
                MBStarObjDispFlagSet(star.obj, FALSE);
            }
            pos80.x = star.pos.x + dir.x * t;
            pos80.y = star.pos.y + dir.y * t + 100.0 * (2.0 * MBSinDeg(180.0f * t));
            pos80.z = star.pos.z + dir.z * t;
            MBStarObjPosSetV(star.obj, &pos80);
            star.rot.y = 720.0f * t;
            MBStarObjRotSetV(star.obj, &star.rot);
            star.scale.x = star.scale.y = star.scale.z = 1.0f - t;
            MBStarObjScaleSetV(star.obj, &star.scale);
            HuPrcVSleep();
        }
        HuPrcSleep(30);
        mdlC = (s16)W03BoardWork.mdl20C;
        MBModelAttrSet(mdlC, 0x40000004);
        MBMotionSpeedSet((s16)W03BoardWork.mdl20C, 0.8f);
        HuPrcSleep(60);
        mdlD = (s16)W03BoardWork.mdl1C8;
        MBModelAttrSet(mdlD, 0x40000001);
        MBAudFXPlay(0x4A5);
        win = MBWinCreate(1, 0x150051, -1);
        MBWinWait((s16)win);
        mdlE = (s16)W03BoardWork.mdl1C8;
        MBModelAttrReset(mdlE, 0x40000001);
        while (!MBMotionEndCheck((s16)W03BoardWork.mdl1C8)) {
            HuPrcVSleep();
        }
        HuPrcSleep(10);
        MBSingleWin(playerNo);
    } else {
        MBAudFXPlay(0x4A5);
        MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x2D);
        MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
        MBMotionTimeSet((s16)W03BoardWork.mdl1C8, 0.0f);
        for (i = 0; i < n; i++) {
            MBPlayerMotionShiftSet(players[i], 4, 0.0f, 8.0f, 0);
            omVibrate(players[i], 20, 7, 3);
        }
        MBCameraQuakeSet(60, 200.0f);
        win = MBWinCreate(1, 0x150017, -1);
        MBWinPosGet(win, &winPos);
        for (i = 0; i < 60U; i++) {
            MBPlayerMotionEndCheck(players[0]);
            if (MBWinDoneCheck(win)) {
                break;
            }
            t = (float)i / 60.0f;
            f30 = (float)(u32)frandmod(20) - 10.0f;
            f29 = (float)(u32)frandmod(20) - 10.0f;
            MBWinPosSet(win, (winPos.x + f30), (winPos.y + f29));
            HuPrcVSleep();
        }
        if (!MBWinDoneCheck(win)) {
            MBWinPosSet(win, winPos.x, winPos.y);
        }
        MBWinWait((s16)win);
        while (!MBPlayerMotionEndCheck(players[0])) {
            HuPrcVSleep();
        }
        for (i = 0; i < n; i++) {
            MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
        }
        HuPrcSleep(60);
        while (!MBMotionEndCheck((s16)W03BoardWork.mdl1C8)) {
            HuPrcVSleep();
        }
        MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
        mdlF = (s16)W03BoardWork.mdl1C8;
        MBModelAttrSet(mdlF, 0x40000001);
    }

    if (GWPartyGet() == FALSE) {
        MBAudFXPlay(0x4A5);
        win = MBWinCreate(1, 0x15004A, -1);
        MBWinWait((s16)win);
    } else {
        MBAudFXPlay(0x4A5);
        win = MBWinCreate(1, 0x150018, -1);
        MBWinWait((s16)win);
    }
    mdlG = (s16)W03BoardWork.mdl1C8;
    MBModelAttrReset(mdlG, 0x40000001);
    while (!MBMotionEndCheck((s16)W03BoardWork.mdl1C8)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x4A5);
    MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x2D);
    MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
    MBMotionTimeSet((s16)W03BoardWork.mdl1C8, 0.0f);
    while (!MBMotionEndCheck((s16)W03BoardWork.mdl1C8)) {
        HuPrcVSleep();
    }
    r27 = MBRandMod(3);
    if (r27 == 0) {
        r26 = 1;
        r24 = MBPlayerGrpCoinGet(0);
        for (i = 1; i < MBPlayerTurnNum; i++) {
            if (r24 != (s16)MBPlayerGrpCoinGet(i)) {
                r26 = 0;
            }
        }
    } else if (r27 == 2 && W03SaveWork->unk18 != 0) {
        r26 = 1;
    } else if (r27 == 1 && W03SaveWork->unk1C != 0) {
        r26 = 1;
    } else {
        r26 = 0;
    }

    if (r26) {
        HuPrcSleep(60);
        win = MBWinCreate(1, 0x15001D, -1);
        MBWinWait((s16)win);
        MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
        mdlH = (s16)W03BoardWork.mdl1C8;
        MBModelAttrSet(mdlH, 0x40000001);
        MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
        switch (r27) {
            case 0:
                MBAudFXPlay(0x4A5);
                win = MBWinCreate(1, 0x150020, -1);
                MBWinWait((s16)win);
                break;
            case 1:
                MBAudFXPlay(0x4A5);
                win = MBWinCreate(1, 0x15001E, -1);
                MBWinWait((s16)win);
                break;
            case 2:
                MBAudFXPlay(0x4A5);
                win = MBWinCreate(1, 0x15001F, -1);
                MBWinWait((s16)win);
                break;
        }
        MBAudFXPlay(0x4A5);
        win = MBWinCreate(1, 0x150021, -1);
        MBWinWait((s16)win);
    } else {
        MBAudFXPlay(0x4A6);
        for (i = 0; i < n; i++) {
            omVibrate(players[i], 20, 7, 3);
        }
        for (i = 0; i < 2; i++) {
            MBMotionSpeedSet((s16)W03BoardWork.mdl1CC[i], 1.0f);
            MBMotionTimeSet((s16)W03BoardWork.mdl1CC[i], 0.0f);
            MBModelDispSet((s16)W03BoardWork.mdl1CC[i], TRUE);
            MBModelPosSetV((s16)W03BoardWork.mdl1CC[i], &posF0[i]);
        }
        MBWipeWhiteFadeInTime(15);
        MBAudFXPlay(0x4A6);
        for (i = 0; i < n; i++) {
            omVibrate(players[i], 20, 7, 3);
        }
        for (i = 2; i < 4; i++) {
            MBMotionSpeedSet((s16)W03BoardWork.mdl1CC[i], 1.0f);
            MBMotionTimeSet((s16)W03BoardWork.mdl1CC[i], 0.0f);
            MBModelDispSet((s16)W03BoardWork.mdl1CC[i], TRUE);
            MBModelPosSetV((s16)W03BoardWork.mdl1CC[i], &posF0[i]);
        }
        MBWipeWhiteFadeOutTime(20);
        for (i = 0; i < 4; i++) {
            MBModelDispSet((s16)W03BoardWork.mdl1CC[i], FALSE);
        }
        switch (r27) {
            case 0:
                MBStatusDispForceSetAll(TRUE);
                r25 = 0;
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    r25 += (s16)MBPlayerGrpCoinGet(i);
                }
                r24 = r25 / MBPlayerTurnNum;
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    MBPlayerGrpCoinSet(i, r24);
                }
                MBWipeWhiteFadeIn();
                MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
                mdlI = (s16)W03BoardWork.mdl1C8;
                MBModelAttrSet(mdlI, 0x40000001);
                MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
                MBAudFXPlay(0x4A5);
                win = MBWinCreate(1, 0x15001A, -1);
                MBWinWait((s16)win);
                break;
            case 1:
                for (i = 0; i < W03StarSpaces.numA; i++) {
                    if (W03StarSpaces.listA[i] != W03StarHost.masuId) {
                        MBMasuTypeSet(W03StarSpaces.listA[i], 2);
                    }
                }
                for (i = 0; i < W03StarSpaces.numB; i++) {
                    if (W03StarSpaces.listB[i] != W03StarHost.masuId) {
                        MBMasuTypeSet(W03StarSpaces.listB[i], 1);
                    }
                }
                MBCameraPosViewSet(NULL, &viewRotFar, NULL, viewZoomFar, -1.0f, -1);
                MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
                mdlJ = (s16)W03BoardWork.mdl1C8;
                MBModelAttrSet(mdlJ, 0x40000001);
                MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
                HuPrcSleep(60);
                MBWipeWhiteFadeIn();
                MBAudFXPlay(0x4A5);
                win = MBWinCreate(1, 0x150019, -1);
                MBWinWait((s16)win);
                W03SaveWork->unk1C = 1;
                W03SaveWork->unk10 = GwSystem.turnNo;
                break;
            case 2:
                W03SphinxReveal();
                MBWipeFadeOut();
                MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
                mdlK = (s16)W03BoardWork.mdl1C8;
                MBModelAttrSet(mdlK, 0x40000001);
                MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 1.0f);
                MBCameraPosViewSet(&pos74, &viewRot, NULL, viewZoom, -1.0f, -1);
                MBWipeFadeIn();
                MBAudFXPlay(0x4A5);
                win = MBWinCreate(1, 0x15001B, -1);
                MBWinWait((s16)win);
                if (GWPartyGet() != FALSE) {
                    MBAudFXPlay(0x4A5);
                    win = MBWinCreate(1, 0x15001C, -1);
                    MBWinWait((s16)win);
                }
                W03SaveWork->unk18 = 1;
                W03SaveWork->unk14 = GwSystem.turnNo;
                break;
        }
    }

    if (GWPartyGet() == FALSE) {
        MBWipeDissolveFadeOut();
    } else {
        MBWipeSpecialFadeInCreate(1, 60);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != players[0] && i != players[1]) {
            MBPlayerDispSet(i, TRUE);
        }
    }
    MBMotionStartEndSet((s16)W03BoardWork.mdl1C8, 0, 0x3C);
    MBMotionSpeedSet((s16)W03BoardWork.mdl1C8, 0.0f);
    MBMotionTimeSet((s16)W03BoardWork.mdl1C8, 0.0f);
    mdlL = (s16)W03BoardWork.mdl1C8;
    MBModelAttrReset(mdlL, 0x40000001);
    MBMotionTimeSet((s16)W03BoardWork.mdl1C4, 0.0f);
    MBMotionSpeedSet((s16)W03BoardWork.mdl1C4, 0.0f);
    MBPlayerPosSetV(playerNo, &pos68);
    if (GWPartyGet() == FALSE) {
        MBCameraPop(1);
        MBWalkNumDispSet(playerNo, 1);
    } else {
        MBCameraViewWarp(playerNo, 1);
    }
    for (i = 0; i < n; i++) {
        MBPlayerMotionSet(players[i], 1, 0x40000001);
        MBPlayerRotYSet(players[i], 0.0f);
    }
    HuPrcSleep(5);
    MBStatusDispForceSetAll(TRUE);
    if (GWPartyGet() == FALSE) {
        MBWipeDissolveFadeIn();
    } else {
        MBWipeSpecialFadeOutCreate(1, 60);
    }
    HuPrcVSleep();
}

void W03SphinxKill(void)
{
    int i;
    int partyF;

    if (W03BoardWork.mdl1C8 != -1) {
        MBModelKill(W03BoardWork.mdl1C8);
    }
    if (W03BoardWork.mdl1C4 != -1) {
        MBModelKill(W03BoardWork.mdl1C4);
    }
    for (i = 0; i < 4; i++) {
        if (W03BoardWork.mdl1CC[i] != -1) {
            MBModelKill(W03BoardWork.mdl1CC[i]);
        }
    }
    partyF = GwSystem.partyF;
    if (partyF == 0 && W03BoardWork.mdl20C != -1) {
        MBModelKill(W03BoardWork.mdl20C);
    }
}

/* Pool all coins and split them evenly between the four players. */
void W03CoinShare(void)
{
    int i;
    int total = 0;
    int share;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        total += MBPlayerCoinGet(i);
    }
    share = total / 4;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBPlayerCoinSet(i, share);
    }
}

/* Sphinx event: camera swoop to the flagged space, drop in the Sphinx model, then reveal. */
void W03SphinxReveal(void)
{
    static int costTbl[2] = { 5, 5 };
    static float viewZoomFar = 4000.0f;
    static float viewZoom = 2500.0f;
    static HuVecF viewRot = { -35.0f, 0.0f, 0.0f };
    static HuVecF ofsTbl[2] = { { 275.0f, 0.0f, 320.0f }, { 325.0f, 0.0f, 380.0f } };
    HuVecF pos2;
    HuVecF pos;
    W03SPACEMDL *sel;
    W03SPACEMDL *p;
    int j;
    int k;
    s16 mdl;

    p = W03SpaceMdlTbl;
    p = W03SpaceMdlTbl;
    MBModelPosGet(p->mdl06, &pos);
    pos.x += 100.0f;
    MBCameraPosViewSet(&pos, &viewRot, NULL, viewZoomFar, -1.0f, -1);
    MBWipeWhiteFadeIn();
    HuPrcSleep(30);
    MBCameraPosViewSet(NULL, NULL, NULL, viewZoom, -1.0f, 60);
    MBCameraMotionWait();
    for (j = 0; j < W03SpaceMdlNum; j++, p++) {
        if (p->unk20 == 1) {
            sel = p;
        }
    }
    p = W03SpaceMdlTbl;
    for (j = 0; j < 2; j++) {
        MBModelPosGet(p->mdl06, &pos2);
        pos2.x += ofsTbl[j].x;
        pos2.y += 400.0f;
        pos2.z += ofsTbl[j].z;
        MBAudFXPlay(0x4A6);
        MBModelDispSet(W03BoardWork.mdl1CC[0], TRUE);
        MBMotionSpeedSet(W03BoardWork.mdl1CC[0], 1.0f);
        MBMotionTimeSet(W03BoardWork.mdl1CC[0], 0.0f);
        MBModelPosSetV(W03BoardWork.mdl1CC[0], &pos2);
        mdl = W03BoardWork.mdl1CC[0];
        MBModelAttrReset(mdl, 0x40000001);
        MBModelDispSet(p->mdl06, FALSE);
        MBModelDispSet(p->mdl08, TRUE);
        for (k = 0; k < MBPlayerNum; k++) {
            omVibrate(j, 20, 7, 3);
        }
        MBWipeWhiteFadeInTime(15);
        while (!MBMotionEndCheck(W03BoardWork.mdl1CC[0])) {
            HuPrcVSleep();
        }
        MBModelDispSet(W03BoardWork.mdl1CC[0], FALSE);
        HuPrcSleep(30);
        if (j == 0) {
            p = sel;
            MBModelPosGet(p->mdl06, &pos);
            pos.x += 100.0f;
            MBCameraPosViewSet(NULL, NULL, NULL, viewZoomFar, -1.0f, 60);
            MBCameraMotionWait();
            MBCameraPosViewSet(&pos, NULL, NULL, -1.0f, -1.0f, 120);
            MBCameraMotionWait();
            MBCameraPosViewSet(NULL, NULL, NULL, viewZoom, -1.0f, 60);
            MBCameraMotionWait();
        }
        for (k = 0; k < 2; k++) {
            W03NpcCost[k] = costTbl[k];
        }
    }
    p = W03SpaceMdlTbl;
    for (j = 0; j < W03SpaceMdlNum; j++, p++) {
        if (p->unk20 != 1) {
            MBModelDispSet(p->mdl06, FALSE);
            MBModelDispSet(p->mdl08, TRUE);
        }
    }
}

/* Every turn: restore space types around the Koopa Star space and swap the flagged-space models. */
void W03SphinxTurnReset(void)
{
    static int costTbl[2] = { 10, 10 };
    W03SPACEMDL *space;
    int diff;
    int i;

    if (W03SaveWork->unk10 != -1) {
        diff = GwSystem.turnNo - W03SaveWork->unk10;
        if (diff >= 2) {
            for (i = 0; i < W03StarSpaces.numA; i++) {
                if (W03StarHost.masuId != W03StarSpaces.listA[i]) {
                    MBMasuTypeSet(W03StarSpaces.listA[i], 1);
                }
            }
            for (i = 0; i < W03StarSpaces.numB; i++) {
                if (W03StarSpaces.listB[i] != W03StarHost.masuId) {
                    MBMasuTypeSet(W03StarSpaces.listB[i], 2);
                }
            }
        } else if (W03SaveWork->unk1C != 0) {
            for (i = 0; i < W03StarSpaces.numA; i++) {
                if (W03StarHost.masuId != W03StarSpaces.listA[i]) {
                    MBMasuTypeSet(W03StarSpaces.listA[i], 2);
                }
            }
            for (i = 0; i < W03StarSpaces.numB; i++) {
                if (W03StarSpaces.listB[i] != W03StarHost.masuId) {
                    MBMasuTypeSet(W03StarSpaces.listB[i], 1);
                }
            }
        }
    }
    if (W03SaveWork->unk14 != -1) {
        diff = GwSystem.turnNo - W03SaveWork->unk14;
        if (diff >= 2) {
            space = W03SpaceMdlTbl;
            for (i = 0; i < W03SpaceMdlNum; i++, space++) {
                MBModelDispSet(space->mdl06, TRUE);
                MBModelDispSet(space->mdl08, FALSE);
            }
            for (i = 0; i < 2; i++) {
                W03NpcCost[i] = costTbl[i];
            }
        } else if (W03SaveWork->unk18 != 0) {
            space = W03SpaceMdlTbl;
            for (i = 0; i < W03SpaceMdlNum; i++, space++) {
                MBModelDispSet(space->mdl06, FALSE);
                MBModelDispSet(space->mdl08, TRUE);
            }
            for (i = 0; i < 2; i++) {
                W03NpcCost[i] = W03NpcCostTbl[i];
            }
        }
    }
}

void W03PreTurnHook(void)
{
    static int costTbl[2] = { 10, 10 };
    static HuVecF mainViewRot = { -20.0f, 0.0f, 0.0f };
    static HuVecF spaceViewRot = { -35.0f, 0.0f, 0.0f };
    static HuVecF mainViewPos = { 0.0f, 864.1f, 612.0f };
    static HuVecF mainViewOfs = { 0.0f, 100.0f, 100.0f }; /* unused */
    int i;
    int win;
    int n;
    W03SPACEMDL *space;
    int diff;
    s16 time;
    s16 masuIdB;
    s16 masuIdA;
    int modT;
    int partyB;
    int boardNo;
    int partyA;
    HuVecF masuPos;
    HuVecF modelPos;
    HuVecF pos;
    HuVecF diffVec;
    float dist;

    n = 0;
    W03KoopaTimeEvtTbl[n].func = W03KoopaTimeStormEvent;
    W03KoopaTimeEvtTbl[n].weight = 100;
    n++;
    partyB = GwSystem.partyF;
    if (partyB && W03SaveWork->flag01 == 0) {
        W03KoopaTimeEvtTbl[n].func = W03KoopaTimeStarEvent;
        W03KoopaTimeEvtTbl[n].weight = 300;
        n++;
    }
    W03KoopaTimeEvtTbl[n].func = 0;
    W03KoopaTimeEvtTbl[n].weight = 0;
    MBKoopaTimeEventHookSet(W03KoopaTimeEvtTbl);

    if (W03SaveWork->unk0C != -1) {
        diff = GwSystem.turnNo - W03SaveWork->unk0C;
        if (diff >= 3) {
            MBStatusDispForceSetAll(FALSE);
            for (i = 0; i < MBPlayerNum; i++) {
                MBPlayerDispSet(i, FALSE);
            }
            MBCameraPosViewSet(&mainViewPos, &mainViewRot, NULL, 5000.0f, -1.0f, -1);
            MBWipeFadeIn();
            win = MBWinCreate(1, 0x150027, -1);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
            MBWipeFadeOut();
            for (i = 0; i < MBPlayerNum; i++) {
                MBPlayerDispSet(i, TRUE);
            }
            MBStatusDispForceSetAll(TRUE);
            W03SaveWork->unk0C = -1;
        }
    }

    if (W03SaveWork->unk10 != -1) {
        diff = GwSystem.turnNo - W03SaveWork->unk10;
        if (diff >= 2) {
            if (W03SaveWork->unk1C != 0) {
                for (i = 0; i < W03StarSpaces.numA; i++) {
                    if (W03StarHost.masuId != W03StarSpaces.listA[i]) {
                        MBMasuTypeSet(W03StarSpaces.listA[i], 1);
                    }
                }
                for (i = 0; i < W03StarSpaces.numB; i++) {
                    if (W03StarSpaces.listB[i] != W03StarHost.masuId) {
                        MBMasuTypeSet(W03StarSpaces.listB[i], 2);
                    }
                }
                MBStatusDispForceSetAll(FALSE);
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, FALSE);
                }
                masuIdA = MBMasuFlagFindPath(-1, 0x40);
                MBMasuPosGet(masuIdA, &pos);
                pos.y += 400.0f;
                MBCameraPosViewSet(&pos, &spaceViewRot, NULL, 5500.0f, -1.0f, -1);
                MBWipeFadeIn();
                win = MBWinCreate(1, 0x150023, -1);
                MBWinPlayerDisable(win, -1);
                MBWinWait(win);
                MBWipeFadeOut();
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, TRUE);
                }
                MBStatusDispForceSetAll(TRUE);
            }
            W03SaveWork->unk10 = -1;
            W03SaveWork->unk1C = 0;
        }
    }

    if (W03SaveWork->unk14 != -1) {
        diff = GwSystem.turnNo - W03SaveWork->unk14;
        space = W03SpaceMdlTbl;
        if (diff >= 2) {
            boardNo = *(s8 *)((u8 *)&GwSystem + 9);
            if (boardNo != 6 && W03SaveWork->unk18 != 0) {
                for (i = 0; i < W03SpaceMdlNum; i++, space++) {
                    MBModelDispSet(space->mdl06, TRUE);
                    MBModelDispSet(space->mdl08, FALSE);
                }
                for (i = 0; i < 2; i++) {
                    W03NpcCost[i] = costTbl[i];
                }
                MBStatusDispForceSetAll(FALSE);
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, FALSE);
                }
                space = W03SpaceMdlTbl;
                MBModelPosGet(space->mdl04, &pos);
                pos.y -= 100.0f;
                MBCameraPosViewSet(&pos, &spaceViewRot, NULL, 3000.0f, -1.0f, -1);
                MBWipeFadeIn();
                win = MBWinCreate(1, 0x150022, -1);
                MBWinPlayerDisable(win, -1);
                MBWinWait(win);
                MBWipeFadeOut();
                for (i = 0; i < MBPlayerNum; i++) {
                    MBPlayerDispSet(i, TRUE);
                }
                MBStatusDispForceSetAll(TRUE);
            }
            W03SaveWork->unk14 = -1;
            W03SaveWork->unk18 = 0;
        }
    }

    partyA = GwSystem.partyF;
    if (partyA == 0) {
        modT = GwSystem.turnNo % 5;
        if (modT == 0 && W03SaveWork->flag01 >= 1) {
            MBModelDispSet(W03StarHostItemMdl, TRUE);
            MBModelHookSet(W03StarHost.modelId, "itemhook_R", W03StarHostItemMdl);
            MBMasuTypeSet(W03StarHost.masuId, 1);
            W03StarHostReset();
            W03SaveWork->starCur = (W03SaveWork->starCur + 1) % W03SaveWork->starNum;
            W03StarHostPlace();
            MBModelDispSet(W03StarHost.modelId, TRUE);
            MBModelDispSet(W03StarHostItemMdl, TRUE);
            MBModelHookSet(W03StarHost.modelId, "itemhook_R", W03StarHostItemMdl);
            HuPrcSleep(30);
            masuIdB = MBMasuMoveFlagFindPath(-1, 0x8000);
            MBMasuPosGet(masuIdB, &masuPos);
            MBCameraPosViewSet(&masuPos, &spaceViewRot, &W03CameraOfs, 3000.0f, -1.0f, -1);
            MBModelPosGet(W03StarHost.modelId, &modelPos);
            modelPos.y -= 100.0f;
            PSVECSubtract(&modelPos, &masuPos, &diffVec);
            dist = PSVECMag(&diffVec);
            if (dist > 3000.0f) {
                time = 240;
            } else if (dist > 1500.0f) {
                time = 120;
            } else {
                time = 120;
            }
            MBStatusDispForceSetAll(FALSE);
            MBWipeFadeIn();
            MBAudFXPlay(0x348);
            win = MBWinCreate(1, 0x150048, 0);
            MBWinPlayerDisable(win, -1);
            MBCameraPosViewSet(&modelPos, &spaceViewRot, &W03CameraOfs, -1.0f, -1.0f, time);
            MBCameraMotionWait();
            MBWinWait(win);
            HuPrcSleep(10);
            MBCameraPosViewSet(NULL, NULL, &W03CameraOfs, 1600.0f, -1.0f, 30);
            MBCameraMotionWait();
            win = MBWinCreate(1, 0x150049, 0);
            MBWinPlayerDisable(win, -1);
            MBWinWait(win);
            MBWipeFadeOut();
        }
    }
}

void W03KoopaCreate(void)
{
    W03KoopaMdl.mdlId = MBModelCreate(0x110000, W03KoopaMotTbl, FALSE);
    MBMotionSet(W03KoopaMdl.mdlId, 1, 0x40000001);
    MBMotionIdleSet(W03KoopaMdl.mdlId, 1);
    HuDataDirClose(0x110000);
}

/* 0x17C80 Koopa time event A: the Koopa model walks to the Star space, the
 * chosen player(s) react, the Star is created and then taken. */
void W03KoopaTimeStarEvent(void)
{
    static int motTbl[5] = { 20, 26, 14, 11, -1 };
    static HuVecF viewRot = { -20.0f, 0.0f, 0.0f };
    static HuVecF starViewRot = { -35.0f, 0.0f, 0.0f };
    static HuVecF viewOfs = { 0.0f, 100.0f, 100.0f };
    s32 flag20;
    s32 snd;
    s32 nPlayers;
    s32 pl;
    s32 win;
    s32 cnt;
    s32 i;
    s32 j;
    s32 k;
    s32 grp;
    float angle;
    float t;
    float s;
    s16 goal;
    s16 masu;
    s16 effect;
    void *hsf;
    ANIMDATA *anim;
    s32 players[2];
    s16 chain[2];
    W03STARANIM star;
    s32 cand[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
    HuVecF pos94[2];
    HuVecF pos88;
    HuVecF pos7C;
    HuVecF pos70;
    HuVecF unusedVec = { 0.0f, 0.0f, 0.0f };
    HuVecF camOfs;
    HuVecF pos4C;
    s32 links[3];
    HuVecF dir;

    MBCameraOffsetGet(&camOfs);
    MBStatusDispForceSetAll(FALSE);
    W03KoopaMdl.mdlId = (s16)MBModelCreate(0x110000, W03KoopaMotTbl, FALSE);
    MBMotionSet((s16)W03KoopaMdl.mdlId, 1, 0x40000001);
    MBMotionIdleSet((s16)W03KoopaMdl.mdlId, 1);
    HuDataDirClose(0x110000);
    for (i = 0; i < MBPlayerNum; i++) {
        if (MBMasuMoveFlagGet(MBPlayerMasuIdGet(i)) & 0x8000) {
            MBPlayerDispSet(i, FALSE);
        }
        MBPlayerPosFixSnapSet(i, FALSE);
    }
    goal = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(goal, &pos88);
    W03KoopaMdl.pos = pos88;
    MBModelPosSetV((s16)W03KoopaMdl.mdlId, &W03KoopaMdl.pos);
    MBCameraFocusPlayerSet(-1);
    MBCameraMasuViewSet(goal, &viewRot, &viewOfs, 1000.0f, -1.0f, -1);

    cnt = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        pl = MBPlayerGrpPlayerGet(i);
        if ((s16)MBPlayerGrpRankGet(MBPlayerGrpGet(pl)) == 0) {
            cand[cnt++] = pl;
        }
    }
    if (cnt == 1) {
        players[0] = cand[0];
    } else {
        players[0] = cand[MBRandMod(cnt)];
    }
    players[1] = (s16)MBPlayerOtherGet(players[0]);
    if (players[1] >= 0) {
        nPlayers = 2;
        grp = MBPlayerGrpGet(players[0]);
        players[0] = MBPlayerGrpFindPlayer(grp, 0);
        players[1] = MBPlayerGrpFindPlayer(grp, 1);
    } else {
        nPlayers = 1;
    }

    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(0x3C);
    HuPrcSleep(10);
    MBAudFXPlay(0x351);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 4, 0.0f, 8.0f, 0);
    win = MBWinCreate(1, 0x13001F, 7);
    MBWinPlayerDisable((s16)win, -1);
    MBWinWait((s16)win);
    MBMotionShiftPlay((s16)W03KoopaMdl.mdlId, 3, 0.0f, 12.0f, 0);
    MBAudFXPlay(0x34D);
    win = MBWinCreate(1, 0x150029, 7);
    MBWinPlayerDisable((s16)win, -1);
    MBWinWait((s16)win);

    if (players[1] >= 0) {
        MBAudFXPlay(0x351);
        win = MBWinCreate(1, 0x15002A, 7);
        MBWinInsertMesSet((s16)win, MBPlayerTagNameMesGet(grp), 0);
        MBWinPlayerDisable((s16)win, -1);
        MBWinWait((s16)win);
        MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 6, 70.0f, 8.0f, 0);
        MBAudFXPlay(0x34F);
        win = MBWinCreate(1, 0x15002B, 7);
        MBWinInsertMesSet((s16)win, MBPlayerTagNameMesGet(grp), 0);
        MBWinPlayerDisable((s16)win, -1);
        MBWinWait((s16)win);
    } else {
        MBAudFXPlay(0x351);
        win = MBWinCreate(1, 0x15002A, 7);
        MBWinInsertMesSet((s16)win, MBPlayerNameMesGet(players[0]), 0);
        MBWinPlayerDisable((s16)win, -1);
        MBWinWait((s16)win);
        MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 6, 70.0f, 8.0f, 0);
        MBAudFXPlay(0x34F);
        win = MBWinCreate(1, 0x15002B, 7);
        MBWinInsertMesSet((s16)win, MBPlayerNameMesGet(players[0]), 0);
        MBWinPlayerDisable((s16)win, -1);
        MBWinWait((s16)win);
    }

    HuPrcSleep(30);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 2, 0.0f, 8.0f, 0);
    HuPrcSleep(25);
    MBMotionStartEndSet((s16)W03KoopaMdl.mdlId, 0x1A, 0x23);
    MBAudFXPlay(0x350);
    for (k = 0; k < 30; k++) {
        t = (float)k / 30.0f;
        MBModelPosSet((s16)W03KoopaMdl.mdlId, W03KoopaMdl.pos.x, W03KoopaMdl.pos.y + 100.0f * (8.0f * MBSinDeg(90.0f * t)), W03KoopaMdl.pos.z);
        HuPrcVSleep();
    }
    MBModelDispSet((s16)W03KoopaMdl.mdlId, FALSE);
    MBWipeFadeOut();
    anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x8006F), 0x10000000, 2));
    HuSprAnimLock(anim);
    effect = MBEffectCreate(anim, 0x40);
    Hu3DModelLayerSet(effect, 5);
    MBEffectAttrSet(effect, 8);
    MBEffectHookSet(effect, fn_1_6F84);
    Hu3DModelAttrSet(effect, 1);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, FALSE);
    }
    for (i = 0; i < nPlayers; i++) {
        MBPlayerPosGet(players[i], &pos94[i]);
        MBPlayerDispSet(players[i], TRUE);
        for (j = 0; motTbl[j] >= 0; j++) {
            MBPlayerCommonMotionCreate(players[i], motTbl[j]);
        }
        MBPlayerPosFixSnapSet(players[i], TRUE);
    }

    masu = W03PLAYER_MASU(players[0]);
    MBMasuPosGet(masu, &pos70);
    MBPlayerPosFix2(players[0], masu, TRUE);
    pos7C = pos70;
    pos7C.y += 100.0f;
    MBCameraPosViewSet(&pos7C, &starViewRot, NULL, 1900.0f, -1.0f, -1);
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionShiftSet(players[i], 0x14, 0.0f, 8.0f, 0x40000001);
    }
    MBWipeFadeIn();
    HuPrcSleep(60);
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionShiftSet(players[i], 0x1A, 0.0f, 8.0f, 0);
    }
    MBMotionSet((s16)W03KoopaMdl.mdlId, 5, 0);
    MBMotionTimeSet((s16)W03KoopaMdl.mdlId, 0.0f);
    MBMotionSpeedSet((s16)W03KoopaMdl.mdlId, 0.0f);
    MBModelDispSet((s16)W03KoopaMdl.mdlId, TRUE);

    flag20 = TRUE;
    for (i = 0; i <= 18U; i++) {
        t = (float)i / 18.0f;
        if (t >= 0.8f && flag20) {
            MBMotionSpeedSet((s16)W03KoopaMdl.mdlId, 1.0f);
            MBCameraQuakeSet(0x2A, 200.0f);
            for (j = 0; j < nPlayers; j++) {
                MBPlayerMotionShiftSet(players[j], 0xE, 0.0f, 6.0f, 0);
                MBPlayerMotionSpeedSet(players[j], 1.0f);
                MBPlayerMotionStartEndSet(players[j], 0.0f, 20.0f);
                omVibrate(players[j], 0x14, 7, 3);
            }
            flag20 = FALSE;
        }
        MBModelPosSet((s16)W03KoopaMdl.mdlId, pos70.x, pos70.y + 100.0f * (5.0f * MBCosDeg(90.0f * t)), pos70.z);
        HuPrcVSleep();
    }

    MBAudFXPlay(0x34C);
    hsf = W03HookDataGet(effect);
    *(s16 *)hsf = 0;
    Hu3DModelPosSetV(effect, &pos70);
    Hu3DModelAttrReset(effect, 1);
    while (!MBMotionEndCheck((s16)W03KoopaMdl.mdlId)) {
        HuPrcVSleep();
    }
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionSpeedSet(players[i], 0.0f);
    }
    HuPrcSleep(30);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 3, 0.0f, 12.0f, 0);
    MBAudFXPlay(0x34D);
    while (!MBMotionEndCheck((s16)W03KoopaMdl.mdlId)) {
        HuPrcVSleep();
    }
    MBAudFXPlay(0x351);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 4, 0.0f, 12.0f, 0);
    while (!MBMotionEndCheck((s16)W03KoopaMdl.mdlId)) {
        HuPrcVSleep();
    }

    star.obj = MBStarObjCreate();
    star.pos = pos70;
    star.pos.y += 100.0f;
    star.pos.z += 150.0f;
    star.rot.x = star.rot.y = star.rot.z = 0.0f;
    snd = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);
    for (i = 0; i <= 90U; i++) {
        t = (float)i / 90.0f;
        s = MBSinDeg(90.0f * t);
        MBStarObjPosSet(star.obj, star.pos.x, star.pos.y + 100.0f * (2.5f * s), star.pos.z);
        star.rot.y = 720.0f * s;
        MBStarObjRotSetV(star.obj, &star.rot);
        star.scale.x = star.scale.y = star.scale.z = s;
        MBStarObjScaleSetV(star.obj, &star.scale);
        HuPrcVSleep();
    }
    MBAudFXStop(snd);
    HuPrcSleep(20);
    MBAudFXPlay(0x1F);
    for (i = 0; i <= 90U; i++) {
        t = (float)i / 90.0f;
        if (t >= 0.8f) {
            MBStarObjDispFlagSet(star.obj, FALSE);
        }
        s = MBSinDeg(90.0f * t);
        star.rot.y = 720.0f * s;
        MBStarObjRotSetV(star.obj, &star.rot);
        star.scale.x = star.scale.y = star.scale.z = 1.0f - s;
        MBStarObjScaleSetV(star.obj, &star.scale);
        HuPrcVSleep();
    }
    MBStarObjDispSet(star.obj, FALSE);

    W03CoinTake(MBPlayerGrpGet(players[0]));
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 2, 0.0f, 8.0f, 0);
    HuPrcSleep(25);
    MBMotionStartEndSet((s16)W03KoopaMdl.mdlId, 0x1A, 0x23);
    MBModelPosGet((s16)W03KoopaMdl.mdlId, &W03KoopaMdl.pos);
    MBAudFXPlay(0x350);
    for (k = 0; k < 30; k++) {
        t = (float)k / 30.0f;
        t = MBSinDeg(80.0f * t);
        MBModelPosSet((s16)W03KoopaMdl.mdlId, W03KoopaMdl.pos.x, W03KoopaMdl.pos.y + 100.0f * (8.0f * t), W03KoopaMdl.pos.z);
        HuPrcVSleep();
    }
    MBModelDispSet((s16)W03KoopaMdl.mdlId, FALSE);
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionSpeedSet(players[i], 1.0f);
    }
    while (!MBPlayerMotionEndCheck(players[0])) {
        HuPrcVSleep();
    }
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionShiftSet(players[i], 0xB, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(60);
    MBWipeFadeOut();
    MBEffectKill(effect);
    HuSprAnimKill(anim);
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
        MBPlayerDispSet(players[i], FALSE);
    }

    MBMasuPosGet(goal, &pos88);
    W03StarHost.pos = pos88;
    W03StarHost.pos.x -= 150.0f;
    MBModelDispSet((s16)W03StarHost.modelId, TRUE);
    MBModelPosSetV((s16)W03StarHost.modelId, &W03StarHost.pos);
    MBModelRotSet((s16)W03StarHost.modelId, 0.0f, 90.0f, 0.0f);
    W03KoopaMdl.pos = pos88;
    W03KoopaMdl.pos.x += 150.0f;
    MBModelPosSetV((s16)W03KoopaMdl.mdlId, &W03KoopaMdl.pos);
    MBModelRotSet((s16)W03KoopaMdl.mdlId, 0.0f, 270.0f, 0.0f);
    MBMotionSet((s16)W03KoopaMdl.mdlId, 1, 0x40000001);
    MBModelDispSet((s16)W03KoopaMdl.mdlId, TRUE);
    pos88.y += 100.0f;
    MBCameraPosViewSet(&pos88, &viewRot, &viewOfs, 1200.0f, -1.0f, -1);
    MBWipeFadeIn();
    HuPrcSleep(30);

    if (W03SaveWork->flag01 == 0) {
        MBAudFXPlay(0x351);
        win = MBWinCreate(1, 0x15002C, 7);
        MBWinPlayerDisable((s16)win, -1);
        MBWinWait((s16)win);
    } else {
        MBAudFXPlay(0x351);
        win = MBWinCreate(1, 0x15002D, 7);
        MBWinPlayerDisable((s16)win, -1);
        MBWinWait((s16)win);
    }

    MBAudFXPlay(0x351);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 4, 0.0f, 8.0f, 0);
    while (!MBMotionEndCheck((s16)W03KoopaMdl.mdlId)) {
        HuPrcVSleep();
    }
    star.pos = W03StarHost.pos;
    star.pos.y += 250.0f;
    MBStarObjPosSetV(star.obj, &star.pos);
    MBStarObjDispSet(star.obj, TRUE);
    snd = MBAudFXPlay(0x21);
    MBAudFXPlay(0x22);
    for (i = 0; i <= 90U; i++) {
        t = (float)i / 90.0f;
        s = MBSinDeg(90.0f * t);
        star.rot.y = 720.0f * s;
        MBStarObjRotSetV(star.obj, &star.rot);
        star.scale.x = star.scale.y = star.scale.z = s;
        MBStarObjScaleSetV(star.obj, &star.scale);
        HuPrcVSleep();
    }
    MBAudFXStop(snd);
    HuPrcSleep(30);
    MBAudFXPlay(0x1F);
    for (i = 0; i <= 90U; i++) {
        t = (float)i / 90.0f;
        if (t >= 0.7f) {
            MBStarObjDispFlagSet(star.obj, FALSE);
        }
        s = MBSinDeg(90.0f * t);
        MBStarObjPosSet(star.obj, star.pos.x, star.pos.y - 100.0f * (1.5f * s), star.pos.z);
        star.rot.y = 720.0f * s;
        MBStarObjRotSetV(star.obj, &star.rot);
        star.scale.x = star.scale.y = star.scale.z = 1.0f - s;
        MBStarObjScaleSetV(star.obj, &star.scale);
        HuPrcVSleep();
    }
    MBStarObjDispSet(star.obj, FALSE);
    HuPrcSleep(10);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 1, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x35F);
    MBMotionShiftSet((s16)W03StarHost.modelId, 3, 0.0f, 8.0f, 0);
    W03SaveWork->flag01++;
    while (!MBMotionEndCheck((s16)W03StarHost.modelId)) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBMotionShiftSet((s16)W03StarHost.modelId, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(30);
    MBAudFXPlay(0x351);
    win = MBWinCreate(1, 0x15002E, 7);
    MBWinPlayerDisable((s16)win, -1);
    MBWinWait((s16)win);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 6, 70.0f, 8.0f, 0);
    MBAudFXPlay(0x351);
    win = MBWinCreate(1, 0x15002F, 7);
    MBWinPlayerDisable((s16)win, -1);
    MBWinWait((s16)win);
    while (!MBMotionEndCheck((s16)W03KoopaMdl.mdlId)) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBMotionShiftSet((s16)W03KoopaMdl.mdlId, 1, 0.0f, 8.0f, 0x40000001);
    MBMotionShiftSet((s16)W03StarHost.modelId, 2, 0.0f, 8.0f, 0x40000001);

    links[0] = goal;
    for (i = 0; i < 2; i++) {
        links[i + 1] = (s16)MBMasuLinkGet((s16)links[i], 0);
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            chain[j] = (s16)links[i + j];
            if (i == 0 && j == 0) {
                pos94[j] = W03StarHost.pos;
            } else {
                MBMasuPosGet(chain[j], &pos94[j]);
            }
        }
        PSVECSubtract(&pos94[1], &pos94[0], &dir);
        angle = (float)(180.0 * (atan2(dir.x, dir.z) / 3.141592653589793));
        MBModelRotSet((s16)W03StarHost.modelId, 0.0f, angle, 0.0f);
        for (j = 0; j <= 20; j++) {
            t = (float)j / 20.0f;
            pos88.x = W03StarHost.pos.x + dir.x * t;
            pos88.y = W03StarHost.pos.y + dir.y * t;
            pos88.z = W03StarHost.pos.z + dir.z * t;
            MBModelPosSetV((s16)W03StarHost.modelId, &pos88);
            HuPrcVSleep();
        }
        W03StarHost.pos = pos88;
    }

    MBWipeFadeOut();
    W03SaveWork->starCur = (W03SaveWork->starCur + 1) % W03SaveWork->starNum;
    W03StarHostPlace();
    MBModelDispSet((s16)W03StarHost.modelId, TRUE);
    W03KoopaKill();
    MBCameraPosViewSet(NULL, &starViewRot, &camOfs, 3000.0f, -1.0f, -1);
    MBWipeFadeIn();
    HuPrcSleep(30);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x150030, 0);
    MBWinPlayerDisable((s16)win, -1);
    MBMasuPosGet(W03StarHost.masuId, &pos4C);
    MBCameraPosViewSet(&pos4C, &starViewRot, &camOfs, -1.0f, -1.0f, 0x78);
    MBCameraMotionWait();
    MBWinWait((s16)win);
    HuPrcSleep(10);
    MBCameraPosViewSet(NULL, NULL, NULL, 1600.0f, -1.0f, 30);
    MBCameraMotionWait();
    MBAudFXPlay(0x35D);
    MBMotionShiftSet((s16)W03StarHost.modelId, 4, 0.0f, 8.0f, 0);
    while (!MBMotionEndCheck((s16)W03StarHost.modelId)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet((s16)W03StarHost.modelId, 1, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x150031, 0);
    MBWinPlayerDisable((s16)win, -1);
    MBWinWait((s16)win);
    HuPrcSleep(10);
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    for (i = 0; i < nPlayers; i++) {
        MBPlayerPosSetV(players[i], &pos94[i]);
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
        MBPlayerPosFixSnapSet(i, TRUE);
    }
    for (i = 0; i < nPlayers; i++) {
        MBPlayerMotionShiftSet(players[i], 1, 0.0f, 6.0f, 0x40000001);
        for (j = 0; motTbl[j] >= 0; j++) {
            MBPlayerCommonMotionKill(players[i], motTbl[j]);
        }
    }
    MBStarObjKill(star.obj);
}

void W03KoopaTimeStormEvent(void)
{
    static HuVecF viewRot = { -10.0f, 0.0f, 0.0f };
    static HuVecF viewRot2 = { -35.0f, 0.0f, 0.0f }; /* unused */
    static HuVecF stormViewPos = { 0.0f, 864.1f, 612.0f };
    static HuVecF viewOfs = { 0.0f, 100.0f, 100.0f };
    static float stormViewZoom = 5000.0f; /* unused */
    static float waitTbl[2] = { 290.0f, 90.0f };
    extern void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
    extern void MBPlayerPosSet(int playerNo, float x, float y, float z);
    extern void omVibrate(s16 playerNo, int a, int b, int c);
    extern void MBMotionShiftPlay(s16 modelId, int motNo, float start, float end, u32 attr);
    extern void MBPlayerRotGet(int playerNo, HuVecF *rot);
    HuVecF posArr[8];
    HuVecF rotArr[8];
    int playerList[8];
    int moverList[8];
    int ints[8];
    s16 flagList[16];
    HuVecF mdlPos[2];
    HuVecF loopPos;
    HuVecF tmpPos;
    HuVecF rotVec;
    HuVecF mdlRot;
    HuVecF effPos;
    HuVecF camPos;
    char buf[16];
    int i;
    int j;
    int grp;
    int win;
    int n;
    int cnt;
    int flagCnt;
    s16 masuId;
    s16 effect;
    int p;
    s16 masu;
    s16 playerMasu;
    u32 flag;
    void *anim;
    s16 *hu3dPtr;
    int snd;
    float t;

    for (i = 0; i < 2; i++) {
        W03ShopTbl[i].modelId = MBShopMasuModelGet(W03ShopTbl[i].masuId);
    }

    W03KoopaMdl.mdlId = MBModelCreate(0x110000, W03KoopaMotTbl, 0);
    MBMotionSet(W03KoopaMdl.mdlId, 1, 0x40000001);
    MBMotionIdleSet(W03KoopaMdl.mdlId, 1);
    HuDataDirClose(0x110000);

    for (i = 0; i < MBPlayerNum; i++) {
        masu = W03PLAYER_MASU(i);
        if ((MBMasuFlagGet(masu) & 0xE00) == 0) {
            MBPlayerDispSet(i, FALSE);
        }
    }

    masuId = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(masuId, &tmpPos);
    W03KoopaMdl.pos = tmpPos;
    MBModelPosSetV(W03KoopaMdl.mdlId, &W03KoopaMdl.pos);
    MBCameraFocusPlayerSet(-1);
    MBCameraMasuViewSet(masuId, &viewRot, &viewOfs, 1000.0f, -1.0f, -1);

    MBStatusDispForceSetAll(0);
    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    HuPrcSleep(10);

    MBAudFXPlay(0x351);
    MBMotionShiftSet(W03KoopaMdl.mdlId, 4, 0.0f, 8.0f, 0);
    win = MBWinCreate(1, 0x13001F, 7);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBMotionShiftPlay(W03KoopaMdl.mdlId, 3, 0.0f, 12.0f, 0);
    MBAudFXPlay(0x34D);
    win = MBWinCreate(1, 0x150024, 7);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBAudFXPlay(0x351);
    MBMotionShiftSet(W03KoopaMdl.mdlId, 4, 0.0f, 8.0f, 0);
    while (!MBMotionEndCheck(W03KoopaMdl.mdlId)) {
        HuPrcVSleep();
    }
    HuPrcSleep(60);
    MBWipeFadeOut();
    W03KoopaKill();

    n = 0;
    for (i = 0; i < MBPlayerNum; i++) {
        playerMasu = W03PLAYER_MASU(i);
        flag = MBMasuFlagGet(playerMasu);
        if (flag & 0xE00) {
            playerList[n] = i;
            MBPlayerCommonMotionCreate(i, 0x14);
            MBPlayerCommonMotionCreate(i, 0x19);
            MBPlayerCommonMotionCreate(i, 0xB);
            MBPlayerMotionSet(i, 0x14, 0x40000001);
            MBPlayerPosFixSnapSet(i, 0);
            n++;
        }
    }

    MBCameraPosViewSet(&stormViewPos, NULL, NULL, 5000.0f, -1.0f, -1);
    MBMotionStartEndSet(W03BoardWork.mdl218[0], 0, 0x46);
    MBMotionStartEndSet(W03BoardWork.mdl218[1], 0, 0x46);
    MBModelDispSet(W03BoardWork.mdl224, FALSE);
    for (i = 0; i < 2; i++) {
        MBModelDispSet(W03BoardWork.mdl228[i], FALSE);
    }

    flagCnt = MBMasuFlagTblGet(0xE00, flagList);
    for (i = 0; i < flagCnt; i++) {
        MBMasuFlowerSkipSet(flagList[i], 0);
    }

    anim = HuSprAnimRead(HuDataSelHeapReadNum(MBBoardDataNumGet(0x2B0003), 0x10000000, 2));
    HuSprAnimLock(anim);
    effect = MBEffectCreate(anim, 0x20);
    Hu3DModelLayerSet(effect, 5);
    MBEffectHookSet(effect, W03StormEffect);
    MBModelDispSet(W03BoardWork.mdl220, TRUE);
    MBMotionSpeedSet(W03BoardWork.mdl220, 1.0f);
    MBMotionTimeSet(W03BoardWork.mdl220, 0.0f);
    Hu3DMotionCalc(MBModelIDGet(W03BoardWork.mdl220));
    hu3dPtr = (s16 *)W03HookDataGet(effect);
    *hu3dPtr = 0;
    Hu3DModelPosSet(effect, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(effect, 1);
    MBModelPosGet(W03BoardWork.mdl220, &effPos);
    snd = MBAudFXPlay(0x4A7);
    MBWipeFadeIn();

    for (grp = 0; grp < 2; grp++) {
        HuPrcSleep((int)waitTbl[grp]);
        cnt = 0;
        for (i = grp * 3; i < grp * 3 + 3; i++) {
            flag = MBMasuEventBitGet(i + 1, 0xE00);
            masu = MBMasuFlagMatchFindPath(-1, flag, 0xE00);
            for (j = 0; j < n; j++) {
                playerMasu = GwPlayer[playerList[j]].masuId;
                if (masu == playerMasu) {
                    moverList[cnt] = playerList[j];
                    MBPlayerPosGet(playerList[j], &posArr[cnt]);
                    MBPlayerRotGet(playerList[j], &rotArr[cnt]);
                    cnt++;
                }
            }
        }

        MBAudFXPlay(0x4A8);
        MBMotionTimeSet(W03BoardWork.mdl218[grp], 0.0f);
        MBMotionSpeedSet(W03BoardWork.mdl218[grp], 1.0f);
        MBModelPosGet(W03ShopTbl[grp].modelId, &mdlPos[grp]);
        MBModelRotGet(W03ShopTbl[grp].modelId, &mdlRot);
        MBCameraQuakeSet(0x2A, 200.0f);
        for (i = 0; i < cnt; i++) {
            MBPlayerMotionShiftSet(moverList[i], 0x19, 0.0f, 4.0f, 0x40000001);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            omVibrate(i, 0x14, 0x14, 0);
        }

        for (i = 0; (u32)i <= 30; i++) {
            t = i / 30.0f;
            for (j = 0; j < cnt; j++) {
                p = moverList[j];
                loopPos.x = posArr[j].x + 5.0f * (100.0f * (MBSinDeg(270.0f * t) * MBSinDeg(180.0f * t)));
                loopPos.y = posArr[j].y + 100.0f * (25.0f * MBSinDeg(90.0f * t));
                loopPos.z = posArr[j].z + 5.0f * (100.0f * (MBCosDeg(270.0f * t) * MBSinDeg(180.0f * t)));
                MBPlayerPosSetV(p, &loopPos);
            }
            loopPos.x = mdlPos[grp].x + 7.0f * (100.0f * (MBSinDeg(270.0f * t) * MBSinDeg(180.0f * t)));
            loopPos.y = mdlPos[grp].y + 100.0f * (20.0f * MBSinDeg(90.0f * t));
            loopPos.z = mdlPos[grp].z + 7.0f * (100.0f * (MBCosDeg(270.0f * t) * MBSinDeg(180.0f * t)));
            rotVec.x = mdlRot.x + 360.0f * MBSinDeg(90.0f * t);
            rotVec.y = mdlRot.y + 720.0f * MBSinDeg(90.0f * t);
            rotVec.z = mdlRot.z;
            MBModelPosSetV(W03ShopTbl[grp].modelId, &loopPos);
            HuPrcVSleep();
        }
        for (i = 0; i < cnt; i++) {
            MBPlayerDispSet(moverList[i], FALSE);
        }
    }

    HuPrcSleep(60);
    MBAudFXPlay(0x349);
    win = MBWinCreate(1, 0x150026, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    sprintf(buf, "%d", 3);
    win = MBWinCreate(1, 0x150028, 0);
    MBWinInsertMesSet(win, (u32)buf, 0);
    MBWinPlayerDisable(win, -1);
    MBWinWait(win);
    MBAudFXStop(snd);

    if (n >= 1) {
        MBMasuPosGet(masuId, &camPos);
        camPos.y += 100.0f;
        MBCameraPosViewSet(&camPos, NULL, NULL, -1.0f, -1.0f, 120);
        MBCameraMotionWait();
        HuPrcSleep(20);
        MBCameraPosViewSet(NULL, NULL, NULL, 2000.0f, -1.0f, 60);
        MBCameraMotionWait();

        for (i = n - 1; i > -1; i--) {
            if (MBPlayerMoveFlagTeamCheck(playerList[i])) {
                MBPlayerPosFix(playerList[i], masuId, 1);
            }
            GwPlayer[playerList[i]].masuId = masuId;
        }
        MBPlayerPosFix2(-2, masuId, 1);

        for (i = 0; i < n; i++) {
            MBPlayerPosGet(playerList[i], &posArr[i]);
            MBPlayerPosSet(playerList[i], posArr[i].x, 1000.0f + posArr[i].y, posArr[i].z);
            MBPlayerPosFixSnapSet(playerList[i], 0);
            MBPlayerDispSet(playerList[i], TRUE);
            ints[i] = i * 15 * -1;
        }

        i = 0;
        while (i < n) {
            for (j = 0; j < n; j++) {
                ints[j]++;
                if (ints[j] >= 0 && ints[j] <= 0x2AU) {
                    t = (float)ints[j] / 42.0f;
                    if (t >= 1.0f) {
                        MBPlayerMotionShiftSet(playerList[j], 0xB, 0.0f, 4.0f, 0x40000001);
                        i++;
                    }
                    tmpPos.x = posArr[j].x;
                    tmpPos.y = posArr[j].y + 100.0f * (10.0f * MBCosDeg(90.0f * t));
                    tmpPos.z = posArr[j].z;
                    MBPlayerPosSetV(playerList[j], &tmpPos);
                }
            }
            HuPrcVSleep();
        }
        HuPrcSleep(60);
    }

    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }

    for (i = 0; i < 2; i++) {
        MBModelDispSet(W03ShopTbl[i].modelId, FALSE);
        MBModelPosSetV(W03ShopTbl[i].modelId, &mdlPos[i]);
        MBModelRotSet(W03ShopTbl[i].modelId, 0.0f, 0.0f, 0.0f);
    }

    for (i = 0; i < 2; i++) {
        MBMotionStartEndSet(W03BoardWork.mdl218[i], 0, 0x5A);
        MBMotionTimeSet(W03BoardWork.mdl218[i], 70.0f);
        MBMotionSpeedSet(W03BoardWork.mdl218[i], 0.0f);
    }
    MBModelDispSet(W03BoardWork.mdl220, FALSE);
    MBMotionSpeedSet(W03BoardWork.mdl220, 0.0f);
    MBMotionTimeSet(W03BoardWork.mdl220, 0.0f);
    MBEffectKill(effect);
    HuSprAnimKill(anim);
    MBBranchFlagSet(0xE00);
    MBStatusDispSetAll(1);
    W03SaveWork->unk0C = *((u8 *)&GwSystem + 4);

    for (i = 0; i < n; i++) {
        MBPlayerMotionSet(playerList[i], 1, 0x40000001);
        MBPlayerCommonMotionKill(playerList[i], 0x14);
        MBPlayerCommonMotionKill(playerList[i], 0x19);
        MBPlayerCommonMotionKill(playerList[i], 0xB);
        MBPlayerPosFixSnapSet(playerList[i], 1);
    }

    p = GwSystem.turnPlayerNo;
    MBCameraFocusPlayerSet(p);
    MBCameraViewWarp(p, 1);
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
    }
}

void W03KoopaKill(void)
{
    MBModelKill(W03KoopaMdl.mdlId);
}

void W03StarHostCreate(void)
{
    int partyF = GwSystem.partyF;
    int partyF2;

    if (partyF == 0) {
        W03StarHost.modelId = MBModelCreate(0x13000D, W03StarHostMotTbl, FALSE);
        W03StarHostItemMdl = MBModelCreate(0x13001C, NULL, FALSE);
        MBModelRotSet(W03StarHostItemMdl, 0.0f, 180.0f, 0.0f);
        MBModelDispSet(W03StarHostItemMdl, FALSE);
    } else {
        W03StarHost.modelId = MBModelCreate(0x140001, W03StarHostPartyMotTbl, FALSE);
    }
    W03StarHost.motNo = 1;
    MBMotionIdleSet(W03StarHost.modelId, 1);
    MBMotionSet(W03StarHost.modelId, W03StarHost.motNo, 0x40000001);
    W03StarHost.unk10 = 0;
    W03StarHost.unk1C = 0.0f;
    partyF2 = GwSystem.partyF;
    if (partyF2 == 0) {
        HuDataDirClose(0x130000);
    } else {
        HuDataDirClose(0x140000);
    }
    W03StarHost.unk5C = W03StarHost.unk60 = W03StarHost.unk54 = 0;
    W03StarHost.unk58 = 0;
    MBModelDispSet(W03StarHost.modelId, FALSE);
}

void W03StarHostKill(void)
{
    int partyF;

    if (W03StarHost.modelId != -1) {
        MBModelKill(W03StarHost.modelId);
    }
    partyF = GwSystem.partyF;
    if (partyF == 0 && W03StarHostItemMdl != -1) {
        MBModelKill(W03StarHostItemMdl);
    }
}

void W03StarOrderInit(void)
{
    int i;
    int idx1;
    int idx2;
    u8 tmp;

    W03SaveWork->starCur = 0;
    W03SaveWork->starNum = MBMasuFlagTblGet(0x8000, NULL);
    for (i = 0; i < W03SaveWork->starNum; i++) {
        W03SaveWork->starOrder[i] = i;
    }
    for (i = 0; i < 100; i++) {
        idx1 = MBRandMod(W03SaveWork->starNum);
        idx2 = MBRandMod(W03SaveWork->starNum);
        tmp = W03SaveWork->starOrder[idx1];
        W03SaveWork->starOrder[idx1] = W03SaveWork->starOrder[idx2];
        W03SaveWork->starOrder[idx2] = tmp;
    }
}

void W03StarHostPlace(void)
{
    int count;
    s16 masuList[8];
    HuVecF corner;
    BOOL found;
    int i;
    s16 masuId;

    count = MBMasuFlagTblGet(0x8000, masuList);
    for (;;) {
        W03StarHost.masuId = masuList[W03SaveWork->starOrder[W03SaveWork->starCur]];
        i = 0;
        found = FALSE;
        for (; i < MBPlayerNum; i++) {
            masuId = GwPlayer[i].masuId;
            if (W03StarHost.masuId == masuId) {
                found = TRUE;
            }
        }
        if (!found) {
            break;
        }
        W03SaveWork->starCur = (W03SaveWork->starCur + 1) % W03SaveWork->starNum;
    }
    MBMasuCapsuleSet(W03StarHost.masuId, -1);
    MBMasuTypeSet(W03StarHost.masuId, 0);
    MBMasuPosGet(W03StarHost.masuId, &W03StarHost.pos);
    MBModelPosSetV(W03StarHost.modelId, &W03StarHost.pos);
    MBModelRotSet(W03StarHost.modelId, 0.0f, 0.0f, 0.0f);
    MBMotionSet(W03StarHost.modelId, 1, 0x40000001);
    MBMasuCornerRotPosGet(W03StarHost.masuId, 0, &corner);
    W03StarHost.cornerOfs.x = corner.x - W03StarHost.pos.x;
    W03StarHost.cornerOfs.y = corner.y - W03StarHost.pos.y;
    W03StarHost.cornerOfs.z = corner.z - W03StarHost.pos.z;
    W03StarHost.unk24 = 0.0f;
    W03StarHost.unk58 = 1;
    W03StarHost.unk54 = 0;
}

/* Resets the Koopa model record: space cleared, model parked at the origin and hidden. */
void W03StarHostReset(void)
{
    W03StarHost.masuId = 0;
    MBModelPosSet(W03StarHost.modelId, 0.0f, 0.0f, 0.0f);
    MBModelDispSet(W03StarHost.modelId, FALSE);
    W03StarHost.unk58 = 0;
    W03StarHost.unk54 = 0;
}

void fn_1_1B560(W03WALKWORK *work, s16 masuId)
{
    float t;
    float rotStart;
    float rotEnd;
    float angle;
    Vec pos;
    Vec base;
    Vec dst;
    Vec coinPos;
    Vec diff;
    int i;
    int coinId;

    MBModelPosGet(work->modelId, &base);
    MBMasuPosGet(masuId, &dst);
    PSVECSubtract(&dst, &base, &diff);
    rotStart = MBModelRotYGet(work->modelId);
    rotEnd = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    HuPrcSleep(6);
    work->flagA = TRUE;
    work->flagC = TRUE;
    for (i = 1; (u32)i <= 12; i++) {
        t = i / 12.0f;
        angle = MBAngleEaseOut(rotStart, rotEnd, t);
        pos.x = base.x + t * (dst.x - base.x);
        pos.y = base.y + t * (dst.y - base.y) + 100.0f * (3.0f * MBSinDeg(90.0f * t));
        pos.z = base.z + t * (dst.z - base.z);
        MBModelRotYSet(work->modelId, angle);
        MBModelPosSetV(work->modelId, &pos);
        MBSaiSNpcNumPosSet(work->npcObj, &pos);
        HuPrcVSleep();
    }
    for (i = 1; (u32)i <= 30; i++) {
        Hu3DMotionCalc(MBModelIDGet(work->modelId));
        angle = MBAngleEaseOut(rotStart, rotEnd, t);
        HuPrcVSleep();
    }
    if (W03SaveWork->flag01 >= 1) {
        work->coinNum++;
        W03StarHost.unk54 = 1;
        W03SaveWork->flag01--;
    }
    for (i = 1; (u32)i <= 6; i++) {
        Hu3DMotionCalc(MBModelIDGet(work->modelId));
        t = i / 6.0f;
        angle = MBAngleEaseOut(rotStart, rotEnd, t);
        pos.y = dst.y + 100.0f * (3.0f * MBCosDeg(90.0f * t));
        MBModelPosSetV(work->modelId, &pos);
        MBSaiSNpcNumPosSet(work->npcObj, &pos);
        HuPrcVSleep();
    }
    for (i = 0; i < work->playerNum; i++) {
        omVibrate(work->playerTbl[i], 20, 7, 3);
    }
    work->flagB = TRUE;
    MBModelPosGet(W03StarHost.modelId, &coinPos);
    coinPos.y += 250.0f;
    MBAudFXPlay(10);
    coinId = MBCoinDispCreate(1, (HuVecF *)&coinPos, -1, 0, 0);
    while (!MBCoinDispKillCheck(coinId)) {
        Hu3DMotionCalc(MBModelIDGet(work->modelId));
        HuPrcVSleep();
    }
    work->flagA = FALSE;
    work->flagC = FALSE;
}

void fn_1_1B9A0(void)
{
    HuVecF pos;
    HuVecF loopPos;
    float t;
    int i;
    int win;

    MBWipeDissolveFadeOut();
    MBMasuTypeSet(W03StarHost.masuId, 1);
    MBMasuPosGet(W03StarHost.masuId, &pos);
    MBCameraPosViewSet(&pos, NULL, NULL, -1.0f, -1.0f, -1);
    MBWipeDissolveFadeIn();
    HuPrcSleep(10);
    MBMotionShiftPlay(W03StarHost.modelId, 5, 0.0f, 8.0f, 0);
    MBAudFXPlay(0x35E);
    win = MBWinCreate(1, 0x150032, 0x15);
    MBWinWait(win);
    MBMotionShiftSet(W03StarHost.modelId, 7, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(60);
    MBAudFXPlay(0x35D);
    win = MBWinCreate(1, 0x150033, 0x15);
    MBWinWait(win);
    MBMotionShiftSet(W03StarHost.modelId, 8, 0.0f, 4.0f, 0);
    for (i = 0; (u32)i <= 36; i++) {
        t = i / 36.0f;
        loopPos.x = W03StarHost.pos.x;
        loopPos.y = W03StarHost.pos.y + 100.0f * (8.0f * MBSinDeg(90.0f * t));
        loopPos.z = W03StarHost.pos.z;
        MBModelPosSetV(W03StarHost.modelId, &loopPos);
        HuPrcVSleep();
    }
    MBMotionSet(W03StarHost.modelId, 1, 0x40000001);
}

void fn_1_1BC24(void)
{
    HuVecF pos;
    HuVecF dst;
    HuVecF loopPos;
    HuVecF diff;
    float t;
    float dist;
    float time;
    int i;
    int win;
    s16 dstId;
    int other;
    s16 mdlA;
    s16 mdlB;

    MBWipeDissolveFadeOut();
    MBMasuTypeSet(W03StarHost.masuId, 1);
    MBMasuPosGet(W03StarHost.masuId, &pos);
    MBCameraPosViewSet(&pos, NULL, NULL, -1.0f, -1.0f, -1);
    MBMotionSet(W03StarHost.modelId, 9, 0x40000001);
    MBModelHookReset(W03StarHost.modelId);
    MBWipeDissolveFadeIn();
    HuPrcSleep(10);
    MBAudFXPlay(0x326);
    MBMotionShiftSet(W03StarHost.modelId, 5, 0.0f, 8.0f, 0);
    win = MBWinCreate(1, 0x150052, 6);
    MBWinWait(win);
    while (!MBMotionEndCheck(W03StarHost.modelId)) {
        HuPrcVSleep();
    }
    MBMotionShiftSet(W03StarHost.modelId, 9, 0.0f, 8.0f, 0x40000001);
    MBAudFXPlay(0x326);
    win = MBWinCreate(1, 0x150053, 6);
    MBWinWait(win);
    MBMotionShiftSet(W03StarHost.modelId, 12, 10.0f, 4.0f, 0);
    HuPrcSleep(15);
    MBMotionSpeedSet(W03StarHost.modelId, 0.0f);
    HuPrcSleep(5);
    mdlA = W03StarHost.modelId;
    MBModelAttrSet(mdlA, 0x40000004);
    MBMotionSpeedSet(W03StarHost.modelId, 1.0f);
    HuPrcSleep(7);
    for (i = 0; (u32)i <= 45; i++) {
        t = i / 45.0f;
        loopPos.x = W03StarHost.pos.x;
        loopPos.y = W03StarHost.pos.y + 1000.0f * MBSinDeg(90.0f * t);
        loopPos.z = W03StarHost.pos.z;
        MBModelPosSetV(W03StarHost.modelId, &loopPos);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    mdlB = W03StarHost.modelId;
    MBModelAttrReset(mdlB, 0x40000004);
    MBModelDispSet(W03StarHost.modelId, FALSE);
    MBCameraPosViewSet(NULL, NULL, NULL, 4000.0f, -1.0f, 60);
    MBCameraMotionWait();
    HuPrcSleep(30);
    dstId = MBMasuFlagFindPath(-1, 0x40);
    MBMasuPosGet(dstId, &dst);
    dst.y += 350.0f;
    PSVECSubtract(&dst, &pos, &diff);
    dist = PSVECMag(&diff);
    if (dist > 3000.0f) {
        time = 180.0f;
    } else if (dist > 1500.0f) {
        time = 120.0f;
    } else {
        time = 90.0f;
    }
    MBAudFXPlay(0x348);
    win = MBWinCreate(1, 0x15004C, 0);
    MBCameraPosViewSet(&dst, NULL, NULL, -1.0f, -1.0f, time);
    MBCameraMotionWait();
    MBWinWait(win);
    other = MBPlayerGrpFindOther(GwSystem.turnPlayerNo);
    win = MBWinCreate(1, 0x15004D, 0);
    MBWinInsertMesSet(win, MBPlayerNameMesGet(other), 0);
    MBWinWait(win);
}

void W03KuriboMotShift(void)
{
    MBMotionShiftSet(W03BoardWork.kuriboMdl, 2, 0.0f, 4.0f, 0);
    lbl_1_bss_9C4 = 1;
}

/* Once the Koopa-free kuribo finishes its motion, loop its idle motion. */
void W03KuriboUpdate(void)
{
    if (lbl_1_bss_9C4 != 0 && MBMotionEndCheck(W03BoardWork.kuriboMdl)) {
        MBMotionShiftSet(W03BoardWork.kuriboMdl, 1, 0.0f, 16.0f, 0x40000001);
        lbl_1_bss_9C4 = 0;
    }
}

/* Marks the 17 x 17 grid cells inside radius 650 of the origin as open and the rest as blocked. */
void W03GridInit(void)
{
    Vec pos;
    int i;
    int j;
    float dist;

    pos.z = 0.0f;
    for (i = 0; i < 17; i++) {
        for (j = 0; j < 17; j++) {
            pos.x = 43.333332f + (-650.0f + 86.666664f * (j - 1));
            pos.y = 43.333332f + (-650.0f + 86.666664f * (i - 1));
            dist = PSVECMag(&pos);
            if (dist < 650.0f) {
                W03Grid[i][j].cost = 0.0f;
            } else {
                W03Grid[i][j].cost = -1.0f;
            }
        }
    }
}

/* Breadth-first fill of route lengths from start over the grid (same as MP6 w04 W04GridDistFill). */
void W03GridDistFill(W03GridPoint *start)
{
    W03GridPoint queue[225];
    W03GridPoint next;
    int row;
    int column;
    s16 readIndex;
    s16 writeIndex;
    int nextDistance;

    for (row = 0; row < 17; row++) {
        for (column = 0; column < 17; column++) {
            W03Grid[row][column].distance = 0;
        }
    }
    queue[0] = *start;
    W03Grid[start->y][start->x].distance = 1;
    readIndex = 0;
    writeIndex = 1;
    do {
        nextDistance = W03Grid[queue[readIndex].y][queue[readIndex].x].distance + 1;
        for (row = 0; row < 8; row++) {
            next.x = queue[readIndex].x + W03GridDirTbl[row].x;
            next.y = queue[readIndex].y + W03GridDirTbl[row].y;
            if (W03Grid[next.y][next.x].distance == 0 && W03Grid[next.y][next.x].cost >= 0.0f) {
                W03Grid[next.y][next.x].distance = nextDistance;
                queue[writeIndex++] = next;
            }
        }
        readIndex++;
    } while (readIndex != writeIndex);
}

/* Pick the cheapest open cell within 6 steps and drop the cells at or beyond its distance. */
BOOL W03GridGoalPick(W03GridPoint *goal)
{
    W03GridPoint selected;
    int row;
    int column;
    int selectedDist;
    float minCost = 9999.0f;

    for (row = 1; row < 16; row++) {
        for (column = 1; column < 16; column++) {
            if (W03Grid[row][column].distance != 0 && W03Grid[row][column].distance < 6
                && W03Grid[row][column].cost >= 0.0f && W03Grid[row][column].cost < minCost) {
                minCost = W03Grid[row][column].cost;
                selected.x = column;
                selected.y = row;
            }
        }
    }
    if (minCost == 9999.0f) {
        return FALSE;
    }
    selectedDist = W03Grid[selected.y][selected.x].distance;
    for (row = 1; row < 16; row++) {
        for (column = 1; column < 16; column++) {
            if (W03Grid[row][column].distance >= selectedDist) {
                W03Grid[row][column].distance = 0;
            }
        }
    }
    W03Grid[selected.y][selected.x].distance = selectedDist;
    *goal = selected;
    return TRUE;
}

/* Walk every shortest route from start to goal and keep the one with the lowest worst cell cost. */
void W03GridRoutePlan(W03GridPoint *start, W03GridPoint *goal, W03GridPoint *nextStep)
{
    W03GridPoint pending[225];
    W03GridPoint path[15];
    W03GridPoint bestPath[15];
    W03GridPoint next;
    W03GridPoint current;
    int pendingCount;
    int goalDist;
    int index;
    float bestCost;
    float maxCost;

    pending[0] = *start;
    pendingCount = 1;
    bestCost = 1.0f;
    goalDist = W03Grid[goal->y][goal->x].distance;
    do {
        current = pending[--pendingCount];
        path[W03Grid[current.y][current.x].distance - 1] = current;
        if (current.x == goal->x && current.y == goal->y) {
            maxCost = 0.0f;
            for (index = 1; index < goalDist; index++) {
                if (W03Grid[path[index].y][path[index].x].cost > maxCost) {
                    maxCost = W03Grid[path[index].y][path[index].x].cost;
                }
            }
            if (maxCost < bestCost) {
                bestCost = maxCost;
                memcpy(bestPath, path, goalDist * sizeof(W03GridPoint));
            }
        } else {
            for (index = 0; index < 8; index++) {
                next.x = current.x + W03GridDirTbl[index].x;
                next.y = current.y + W03GridDirTbl[index].y;
                if (W03Grid[current.y][current.x].distance + 1 == W03Grid[next.y][next.x].distance) {
                    pending[pendingCount++] = next;
                }
            }
        }
    } while (pendingCount != 0);
    nextStep->x = bestPath[1].x;
    nextStep->y = bestPath[1].y;
}

/* Rebuild the cost of every grid cell: cells near other players and near fallen coins get costlier, cells holding a coin get cheaper. */
void W03GridCostSet(int playerNo)
{
    int i;
    int j;
    W03COIN *coin;
    int k;
    W03OVERLAPOBJ *obj;
    W03OVERLAPOBJ *fixedObj;
    float dist;
    float cost;
    HuVecF cellPos;
    HuVecF diff;
    W03GridPoint cell;

    diff.z = 0.0f;
    for (i = 1; i < 16; i++) {
        for (j = 1; j < 16; j++) {
            if (W03Grid[i][j].cost < 0.0f) {
                continue;
            }
            W03Grid[i][j].cost = 0.0f;
            obj = W03EventPlayerTbl;
            for (k = 0; k < W03EventPlayerNum; k++, obj++) {
                if (playerNo != W03EventPlayerNo[k]) {
                    cellPos.x = 43.333332f + ((W03OasisPos.x - 650.0f) + 86.666664f * (j - 1));
                    cellPos.y = 43.333332f + ((W03OasisPos.z - 650.0f) + 86.666664f * (i - 1));
                    diff.x = cellPos.x - obj->pos.x;
                    diff.y = cellPos.y - obj->pos.z;
                    dist = PSVECMag(&diff);
                    if (dist < 1300.0f) {
                        cost = MBCosDeg(90.0f * (dist / 1300.0f));
                        cost = cost * cost;
                        if (cost > W03Grid[i][j].cost) {
                            W03Grid[i][j].cost = cost;
                        }
                    }
                }
            }
            fixedObj = W03RoamerTbl;
            for (k = 0; k < 2; k++, fixedObj++) {
                cellPos.x = 43.333332f + ((W03OasisPos.x - 650.0f) + 86.666664f * (j - 1));
                cellPos.y = 43.333332f + ((W03OasisPos.z - 650.0f) + 86.666664f * (i - 1));
                diff.x = cellPos.x - fixedObj->pos.x;
                diff.y = cellPos.y - fixedObj->pos.z;
                dist = PSVECMag(&diff);
                if (dist < 1300.0f) {
                    cost = MBCosDeg(90.0f * (dist / 1300.0f));
                    cost = cost * cost;
                    if (cost > W03Grid[i][j].cost) {
                        W03Grid[i][j].cost = cost;
                    }
                }
            }
        }
    }
    coin = W03CoinTbl;
    for (i = 0; i < 52; i++, coin++) {
        if (coin->used != 0 && !(coin->pos.y >= 200.0f + W03OasisPos.y)) {
            cell.x = (int)((650.0f + (coin->pos.x - W03OasisPos.x)) / 86.666664f) + 1;
            cell.y = (int)((650.0f + (coin->pos.z - W03OasisPos.z)) / 86.666664f) + 1;
            cost = W03Grid[cell.y][cell.x].cost;
            if (cost >= 0.0f) {
                cost -= 1.0f;
                if (cost < 0.0f) {
                    cost = 0.0f;
                }
                W03Grid[cell.y][cell.x].cost = cost;
            }
        }
    }
}

/* Quicksand effect hook A: dust puffs around the origin of the hooked model; only spawn while lbl_1_bss_B4 is set. */
void W03SandEffectA(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix)
{
    GXColor color = { 255, 255, 192, 192 };
    MBEFFECTDATA *particle;
    int count;
    int i;
    float angle;
    float radius;
    float t;

    if (effect->mode == 0) {
        particle = effect->data;
        for (i = 0; i < effect->num; i++, particle++) {
            particle->vel.y = 0.0f;
            particle->scale = 0.0f;
            particle->color = color;
            particle->time = 0;
            particle->no = -1;
        }
        effect->mode = 1;
    }
    count = 0;
    particle = effect->data;
    for (i = 0; i < effect->num; i++, particle++) {
        if (lbl_1_bss_B4 == 0 && particle->no < 0) {
            continue;
        }
        if (particle->no < 0) {
            angle = 360.0f * W03RANDF();
            radius = 100.0f * (4.5f * W03RANDF());
            particle->pos.x = radius * MBCosDeg(angle);
            particle->pos.y = 0.0f;
            particle->pos.z = radius * MBSinDeg(angle);
            particle->scale = 15.0f + 10.0f * W03RANDF();
            particle->dispF = TRUE;
            particle->color = color;
            particle->no = MBRandMod(30) + 18;
            particle->time = 0;
        }
        t = (float)particle->time++ / (float)particle->no;
        particle->color.a = (u8)(s32)(255.0f * MBSinDeg(180.0f * t));
        particle->scale += 15.0f;
        if (particle->time > particle->no) {
            particle->scale = 0.0f;
            particle->no = -1;
        }
        count++;
    }
}

/* Quicksand effect hook B: like W03SandEffectA but tighter and driven by lbl_1_bss_B0. */
void W03SandEffectB(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix)
{
    GXColor color = { 255, 255, 192, 192 };
    MBEFFECTDATA *particle;
    int count;
    int i;
    float angle;
    float radius;
    float t;

    if (effect->mode == 0) {
        particle = effect->data;
        for (i = 0; i < effect->num; i++, particle++) {
            particle->vel.y = 0.0f;
            particle->scale = 0.0f;
            particle->color = color;
            particle->time = 0;
            particle->no = -1;
        }
        effect->mode = 1;
    }
    count = 0;
    particle = effect->data;
    for (i = 0; i < effect->num; i++, particle++) {
        if (lbl_1_bss_B0 == 0 && particle->no < 0) {
            continue;
        }
        if (particle->no < 0) {
            angle = 360.0f * W03RANDF();
            radius = 100.0f * (2.0f * W03RANDF());
            particle->pos.x = radius * MBCosDeg(angle);
            particle->pos.y = 0.0f;
            particle->pos.z = radius * MBSinDeg(angle);
            particle->scale = 25.0f + 10.0f * W03RANDF();
            particle->dispF = TRUE;
            particle->color = color;
            particle->no = MBRandMod(30) + 18;
            particle->time = 0;
        }
        t = (float)particle->time++ / (float)particle->no;
        particle->color.a = (u8)(s32)(255.0f * MBSinDeg(180.0f * t));
        particle->scale += 10.0f;
        if (particle->time > particle->no) {
            particle->scale = 0.0f;
            particle->no = -1;
        }
        count++;
    }
}

/* Effect hook: dust puffs that spawn at the hooked bone, rise and fade. */
void W03StormEffect(HU3D_MODEL *model, MBEFFECT *effect, Mtx matrix)
{
    GXColor color = { 255, 255, 192, 192 };
    Vec base;
    Mtx mtx;
    MBEFFECTDATA *particle;
    int count;
    int i;
    float angle;
    float radius;
    float t;

    if (effect->mode == 0) {
        particle = effect->data;
        for (i = 0; i < effect->num; i++, particle++) {
            particle->vel.y = 0.0f;
            particle->scale = 0.0f;
            particle->color = color;
            particle->time = 0;
            particle->no = -1;
        }
        effect->mode = 1;
    }
    count = 0;
    particle = effect->data;
    for (i = 0; i < effect->num; i++, particle++) {
        if (particle->no < 0) {
            Hu3DModelObjMtxGet(MBModelIDGet(W03BoardWork.mdl220), "storm_h", mtx);
            base.x = mtx[0][3];
            base.y = mtx[1][3];
            base.z = mtx[2][3];
            angle = 360.0f * W03RANDF();
            radius = 100.0f * (2.5f * W03RANDF());
            particle->pos.x = base.x + radius * MBCosDeg(angle);
            particle->pos.y = base.y;
            particle->pos.z = base.z + radius * MBSinDeg(angle);
            particle->scale = 130.0f + 50.0f * W03RANDF();
            particle->dispF = TRUE;
            particle->color = color;
            particle->no = MBRandMod(12) + 18;
            particle->time = 0;
        }
        t = (float)particle->time++ / (float)particle->no;
        particle->color.a = (u8)(s32)(255.0f * (1.0f - t));
        particle->scale += 30.0f;
        if (particle->time > particle->no) {
            particle->scale = 0.0f;
            particle->no = -1;
        }
        count++;
    }
}

void W03BranchInit(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        W03BranchGuideObj[i] = NULL;
    }
    W03BranchComHook = NULL;
}

void W03BranchGuideCreate(int playerNo, int masuId, s16 *linkTbl, int linkNum, s16 choiceStart)
{
    W03BRANCHGUIDEWORK *work;
    OMOBJ *obj;
    Vec pos;
    Vec posLink;
    Vec dirLink;
    float angle;
    int i;
    s32 win;

    if (W03BranchGuideObj[playerNo] || linkNum <= 1) {
        return;
    }
    W03BranchGuideObj[playerNo] = obj = omAddObjEx(MBObjMan, 0x100, 0, 0, -1, W03BranchGuideUpdate);
    omSetStatBit(obj, 0x100);
    obj->scale.x = obj->scale.y = obj->scale.z = 3.0f;
    work = (W03BRANCHGUIDEWORK *)&obj->work[0];
    work->linkNum = linkNum;
    work->killF = FALSE;
    work->flag = FALSE;
    work->playerNo = playerNo;
    work->angle = 0;
    work->choice = choiceStart;
    win = MBWinCreateHelp(0xB0012);
    MBWinPadTrigInsertMesSet(win, MBPadStkTypeGet(playerNo), 0);
    MBWinPadStkInsertMesSet(win, MBPadStkTypeGet(playerNo), 1);
    MBMasuPosGet(masuId, &pos);
    pos.y += 350.0f;
    for (i = 0; i < linkNum; i++) {
        work->modelId[i] = MBModelCreate(MBBoardDataNumGet(0x80000), NULL, TRUE);
        MBModelLayerSet(work->modelId[i], 4);
        MBMasuPosGet(linkTbl[i], &posLink);
        PSVECSubtract(&posLink, &pos, &dirLink);
        angle = fmod(180.0 * (atan2(dirLink.x, dirLink.z) / M_PI), 360.0);
        MBModelRotSet(work->modelId[i], 0.0f, angle, 0.0f);
        MBModelLayerSet(work->modelId[i], 4);
        posLink.x = pos.x + (100.0 * sin(M_PI * angle / 180.0));
        posLink.y = pos.y;
        posLink.z = pos.z + (100.0 * cos(M_PI * angle / 180.0));
        MBModelPosSetV(work->modelId[i], &posLink);
        MBModelScaleSet(work->modelId[i], obj->scale.x, obj->scale.y, obj->scale.z);
    }
}

int W03BranchValidLinkNumGet(s16 masuId, s16 *linkTbl)
{
    int num = 0;
    MASU *masu = MBMasuGet(masuId);
    int i;

    for (i = 0; i < masu->linkNum; i++) {
        MASU *link = MBMasuGet(masu->linkTbl[i]);
        if ((link->flag & MBBranchMoveFlagGet()) == 0 && (link->mAttr & MBBranchFlagGet()) == 0) {
            linkTbl[num++] = masu->linkTbl[i];
        }
    }
    return num;
}

int W03BranchValidLinkToNumGet(s16 masuId, s16 *linkTbl, s16 toId)
{
    int num = 0;
    MASU *masu = MBMasuGet(masuId);
    int i;

    for (i = 0; i < masu->linkNum; i++) {
        MASU *link = MBMasuGet(masu->linkTbl[i]);
        if ((link->flag & MBBranchMoveFlagGet()) == 0 && (link->mAttr & MBBranchFlagGet()) == 0
            && masu->linkTbl[i] != toId) {
            linkTbl[num++] = masu->linkTbl[i];
        }
    }
    return num;
}

int W03BranchLinkSrcGet(s16 masuId, s16 *linkTbl)
{
    int num = 0;
    int i;

    num = MBMasuLinkSrcGet(masuId, linkTbl);
    for (i = 0; i < num; i++) {
        if (MBBranchCheck(linkTbl[i]) == 0) {
            linkTbl[i] = linkTbl[i + 1];
            num--;
            i--;
        }
    }
    return num;
}

void W03BranchGuideUpdate(OMOBJ *obj)
{
    W03BRANCHGUIDEWORK *work = (W03BRANCHGUIDEWORK *)&obj->work[0];

    if (work->killF || MBKillCheck()) {
        int i;

        for (i = 0; i < work->linkNum; i++) {
            MBModelKill(work->modelId[i]);
            work->modelId[i] = -1;
        }
        work->linkNum = 0;
        MBTopWinKill();
        W03BranchGuideObj[work->playerNo] = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    work->angle += 8;
    if (work->angle > 180) {
        work->angle -= 180;
    }
    obj->scale.x = work->angle;
    obj->scale.x = obj->scale.y = obj->scale.z = sin(M_PI * (float)work->angle / 180.0) + 3.0;
    if (work->choice < work->linkNum) {
        MBModelScaleSet(work->modelId[work->choice], obj->scale.x, obj->scale.y, obj->scale.z);
    }
}

void W03BranchGuideKill(int playerNo)
{
    if (W03BranchGuideObj[playerNo]) {
        W03BRANCHGUIDEWORK *work = (W03BRANCHGUIDEWORK *)&W03BranchGuideObj[playerNo]->work[0];
        work->killF = TRUE;
        HuPrcSleep(10);
    }
}

void W03BranchGuideChoiceSet(int playerNo, int choice)
{
    if (W03BranchGuideObj[playerNo]) {
        W03BRANCHGUIDEWORK *work = (W03BRANCHGUIDEWORK *)&W03BranchGuideObj[playerNo]->work[0];
        work->choice = choice;
    }
}

BOOL W03BranchMain(int playerNo, s16 *masuId, BOOL debugF)
{
    static const s8 chanceTbl[] = { 0, 0, 0, 0 };
    static s16 angleTbl[9] = { 135, 90, 45, 180, 0, 0, 225, 270, 315 }; /* unused, as in board/branch.c */
    float angles[20];
    s16 linkTbl[20];
    HuVecF stick;
    HuVecF dir2;
    HuVecF pos3;
    HuVecF pos2;
    HuVecF posLink3;
    HuVecF posLink2;
    int i;
    int num;
    int linkNum;
    int choice;
    s16 curMasu;
    int multiF;
    int padNo;
    int pick;
    int wait;
    int best;
    u16 down;
    u16 btn;
    s16 prevMasu;
    float bestAbs;
    float ang;
    float d;
    W03SPACEMDL *sp;

    wait = -1;
    curMasu = W03PLAYER_MASU(playerNo);
    linkTbl[0] = -1;
    prevMasu = GwPlayer[playerNo].masuPrev;

    num = W03BranchValidLinkToNumGet(curMasu, linkTbl, prevMasu);

    if (debugF && num == 0) {
        num = W03BranchValidLinkNumGet(curMasu, linkTbl);
    }
    linkNum = num;

    if (!debugF && num <= 1) {
        *masuId = linkTbl[0];
        return FALSE;
    }

    choice = 0;
    multiF = 0;
    if (num > 0) {
        choice = W03BranchComChoiceGet(playerNo, num, linkTbl, TRUE);
        W03BranchGuideCreate(playerNo, curMasu, linkTbl, num, choice);
        if (num > 1) {
            multiF = 1;
        }
    }

    if (debugF) {
        num += W03BranchLinkSrcGet(curMasu, &linkTbl[num]);
    }

    MBMasuPosGet(curMasu, &pos3);
    MB3Dto2D(&pos3, &pos2);
    for (i = 0; i < num; i++) {
        MBMasuPosGet(linkTbl[i], &posLink3);
        MB3Dto2D(&posLink3, &posLink2);
        PSVECSubtract(&posLink2, &pos2, &dir2);
        angles[i] = fmod(180.0 * (atan2(-dir2.y, dir2.x) / M_PI), 360.0);
    }

    MBPausePadConfigEnableSet(0);
    if (!debugF || multiF) {
        HuPrcSleep(10);
    }
    padNo = *(s8 *)((u8 *)&GwPlayer[playerNo] + 0x5);
    btn = 0;

    for (;;) {
        if ((u8)((((u8 *)&GwPlayer[playerNo])[0] >> 5) & 1) && !debugF) {
            if (wait < 0) {
                if (GWPartyGet() != FALSE) {
                    pick = W03BranchComChoiceGet(playerNo, num, linkTbl, FALSE);
                } else {
                    if (MBRandMod(100) < chanceTbl[(((u8 *)&GwPlayer[playerNo])[0] >> 6) & 3]) {
                        pick = MBRandMod(num);
                    } else {
                        pick = choice;
                    }
                }
                stick.x = 64.0 * cos(M_PI * angles[pick] / 180.0);
                stick.y = 64.0 * sin(M_PI * angles[pick] / 180.0);
                down = 0;
                wait = 6;
            } else {
                if (--wait == 0) {
                    btn = 1;
                }
            }
        } else {
            stick.x = MBPadStkX(playerNo);
            stick.y = MBPadStkY(playerNo);
            btn = MBPadBtnADown(playerNo);
            if (debugF) {
                btn = MBPadBtnA(playerNo);
            }
        }

        if (btn != 0) {
            *masuId = linkTbl[choice];
            if (multiF) {
                MBAudFXPlay(0x27);
            }
            W03BranchGuideKill(playerNo);
            goto done;
        }

        down = MBPadBtnDown(playerNo);
        if (down == 0x800 || down == 0x400) {
            MBAudFXPlay(0x26);
            sp = W03SpaceMdlTbl;
            for (i = 0; i < W03SpaceMdlNum; i++, sp++) {
                if (sp->unk00_3) {
                    MBSaiSNpcNumDispSet(sp->unk38, FALSE);
                }
            }
            if (multiF) {
                W03BranchGuideKill(playerNo);
            }
            MBScrollExec(playerNo, (down == 0x800) ? 1 : 0);
            sp = W03SpaceMdlTbl;
            for (i = 0; i < W03SpaceMdlNum; i++, sp++) {
                if (sp->unk00_3) {
                    MBSaiSNpcNumDispSet(sp->unk38, TRUE);
                }
            }
            if (multiF) {
                W03BranchGuideCreate(playerNo, curMasu, linkTbl, linkNum, choice);
            }
            continue;
        }

        if (debugF && MBPadBtnDown(playerNo) == 0x200) {
            W03BranchGuideKill(playerNo);
            MBPausePadConfigEnableSet(1);
            return TRUE;
        }

        if (stick.x != 0.0f || stick.y != 0.0f) {
            ang = (180.0 * (atan2(stick.y, stick.x) / M_PI));
            best = -1;
            bestAbs = 9999.0f;
            for (i = 0; i < num; i++) {
                d = fmod(angles[i] - ang, 360.0);
                if (d < -180.0f) {
                    d += 360.0f;
                } else if (d > 180.0f) {
                    d -= 360.0f;
                }
                if (fabs(d) < bestAbs) {
                    best = i;
                    bestAbs = fabs(d);
                }
            }

            if (bestAbs < 60.0f) {
                if (choice != best) {
                    if (multiF) {
                        MBAudFXPlay(0x25);
                    }
                    choice = best;
                    W03BranchGuideChoiceSet(playerNo, choice);
                }

                if (debugF) {
                    *masuId = linkTbl[choice];
                    W03BranchGuideKill(playerNo);
                    goto done;
                }
            }
        }

        HuPrcVSleep();
    }

done:
    W03BranchGuideKill(playerNo);
    MBPausePadConfigEnableSet(1);
    return FALSE;
}

BOOL W03BranchEvent(int playerNo, s16 *masuId)
{
    return W03BranchMain(playerNo, masuId, FALSE);
}

int W03BranchComChoiceGet(int playerNo, int linkNum, s16 *linkTbl, BOOL flag)
{
    int choice;
    int len;
    int bestLen;
    int i;
    int masuNext;
    /* MP7 table in rodata is all zero, so the random branch below never triggers */
    static const s8 chanceTbl[] = { 0, 0, 0, 0 };

    choice = -1;
    bestLen = 9999;
    if (!flag && (*(s16 *)((u8 *)MBPlayerWorkGet(playerNo) + 0x16)) != 0) {
        for (i = 0; i < linkNum; i++) {
            masuNext = (*(s16 *)((u8 *)MBPlayerWorkGet(playerNo) + 0x16));
            len = MBMasuIdSearch(linkTbl[i], masuNext);
            if (len < bestLen) {
                choice = i;
                bestLen = len;
            }
        }
        return choice;
    }
    if (W03BranchComHook != NULL) {
        choice = W03BranchComHook(playerNo, linkNum, linkTbl, flag);
    } else {
        for (i = 0; i < linkNum; i++) {
            len = MBMasuTypeSearchEnd(linkTbl[i], 7, TRUE, TRUE);
            if (len < bestLen) {
                choice = i;
                bestLen = len;
            }
        }
        if (choice < 0 || (bestLen > 20 && MBRandMod(100) < chanceTbl[(*((u8 *)GwPlayer + playerNo * 0x110) >> 6) & 3] && !flag)) {
            i = 0;
            while (linkNum > 1) {
                if (MBMasuGet(linkTbl[i])->linkNum != 0 && MBRandMod(1000) < 500) {
                    break;
                }
                i++;
                if (i >= linkNum) {
                    i = 0;
                }
            }
            choice = i;
        }
    }
    return choice;
}

void W03BranchComChoiceHookSet(W03BRANCHCOMHOOK hook)
{
    W03BranchComHook = hook;
}

int W03BranchComChoiceHook(int playerNo, int linkNum, s16 *linkTbl)
{
    int i;
    int choice;
    s16 masuId = W03PLAYER_MASU(playerNo);
    s16 nextMasu;

    nextMasu = fn_1_74F8(masuId);
    choice = 0;
    for (i = 0; i < linkNum; i++) {
        if (nextMasu == linkTbl[i]) {
            choice = i;
        }
    }
    return choice;
}
