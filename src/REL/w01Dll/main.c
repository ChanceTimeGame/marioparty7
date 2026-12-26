/* w01Dll: board module (MBObjectSetup board number 0, data dir 0xF1xxxx). MP7's "w01" board; the
 * MP6 w01Dll (Towering Treetop) is only a distant ancestor: just the star-order shuffle
 * (W01StarOrderInit) is identical. Strings "hookNN" are model object names for MBModelHookSet. */
/* No Hu3D3Dto2D prototype: the original called it undeclared (implicit int return), as
 * board/capmain.c does. The unused int result takes a temporary id at both calls in fn_1_E498,
 * which shifts the cyclic temp numbering of everything after it. */
#define HU3D_3DTO2D_UNDECLARED
#include "dolphin.h"
#include "game/board/audio.h"
#include "game/board/player.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
int Hu3D3Dto2D();
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/memory.h"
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
int MBBoardDataNumGet(int dataNum);
void MBPlayerPosFix2(int playerNo, int masuId, BOOL resetF);
BOOL MBPadBtnADown(int no);
s8 MBPadStkY(int no);
s8 MBPadStkX(int no);
int MBZtarObjCreate(void);
int MBStarObjCreate(void);
void MBPlayerCoinAdd(int playerNo, int coin);
void MBPlayerPosSet(int playerNo, float x, float y, float z);

/* It must not be defined here, or the link duplicates it. */

extern void *memset(void *dst, int val, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);
extern double atan2(double y, double x);
extern int sprintf();

extern BOOL MBKillCheck(void);
extern void HuPrcVSleep(void);
extern void HuPrcSleep(s32 time);
extern void MBBranchFlagSet(u32 flag);
extern u32 MBRandMod(u32 mod);
extern u32 frand(void);
extern float MBSinDeg(float deg);
extern void MBPlayerPosFix(int playerNo, int masuId, int type);
extern void MBStarObjPosSetV(int objNo, HuVecF *pos);
extern void MBStarObjRotSetV(int objNo, HuVecF *rot);
extern void MBStarObjScaleSetV(int objNo, HuVecF *scale);
extern void MBZtarObjPosSetV(int objNo, HuVecF *pos);
extern void MBZtarObjRotSetV(int objNo, HuVecF *rot);
extern void MBZtarObjScaleSetV(int objNo, HuVecF *scale);
extern void MBStarObjDispFlagSet(int objNo, BOOL dispF);
extern int MBAudFXPosPlay(s16 seId, Vec *pos);
extern s32 CharFXPlay(s16 charNo, s16 seId);
extern void MBPlayerCmdProcCreate(int playerNo);
extern void MBPlayerCmdCallPush(int playerNo, void (*func)(), void *arg, int arg2);
extern void MBPlayerCmdProcStart(int playerNo);
extern void MBPlayerCmdProcWait(int playerNo);
extern void MBPlayerCmdEnd(int playerNo);
extern int MBPlayerGrpFindOther(int playerNo);
extern s16 MBPlayerOtherGet(int playerNo);
extern void MBPlayerRotateStart(int playerNo, int endAngle, int maxTime);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern s16 espEntry(unsigned int dataNum, s16 prio, s16 bank);
extern void espDispOn(s16 id);
extern void espKill(s16 id);
extern void MBHermiteCalcV(HuVecF *start, HuVecF *end, HuVecF *startTangent, HuVecF *endTangent, HuVecF *dst, float t);
extern void MBPlayerMotIdleSet(int playerNo);
extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern void MBPlayerPosSetV(int playerNo, HuVecF *pos);
extern void MBPlayerPosFix2(int playerNo, int masuId, int flag);
extern void MBPlayerPosSet(int playerNo, float x, float y, float z);
extern void MBStarObjKill(int objNo);
extern void MBMusPauseFadeOut(int chan, BOOL pauseF, int speed);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern void MBWipeSpecialFadeOutCreate(int type, int time);
extern void MBWipeSpecialFadeInCreate(int type, int time);
extern void MBWipeFadeIn(void);
extern void MBWipeFadeOut(void);
extern void MBWipeFadeInMain(int time);
extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern void MBAudFXStop(int seNo);
extern void MBMusPlay(int chan, int id, s8 vol, u16 fadeSpeed);
extern void MBMusFadeOutSpeed(int chan, u16 speed);
extern void MBZtarObjKill(int objNo);
extern void espPosSet(s16 id, f32 x, f32 y);
extern void espBankSet(s16 id, s16 bank);
extern void espDrawNoSet(s16 id, s16 drawNo);
extern void espAttrSet(s16 id, u16 attr);
extern void MBWipeDissolveFadeOut(void);
extern void MBWipeDissolveFadeIn(void);
extern void MBMusBoardPlay(void);
extern void MBMusJingleWait(int streamNo);
extern int MBPlayerCoinGet(int playerNo);
extern void MBPlayerWinLoseVoicePlay(int playerNo, int type, int seNo);
extern void MBStarGetEvent(int playerNo, int type);
extern void MBStarGetExec(int playerNo);
extern void MBStarGetTeamExec(int grpNo);
extern BOOL MBPlayerPlayerCheck(int playerNo);
extern void MBWalkNumDispSet(int playerNo, int dispF);
extern void MBScrollExec(int playerNo, int flag);
extern void MBStarMapViewForceEvent(int playerNo);
extern u16 MBPadDStkRepGetAll(void);
extern float MBCosDeg(float deg);
extern float MBAngleEaseOut(float startAngle, float endAngle, float t);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern void MBPlayerDispSet(int playerNo, BOOL dispF);
extern s16 MBPlayerModelGet(int playerNo);
extern s8 MBPadStkX2(int playerNo);
extern BOOL MBPadBtnADownOther(int playerNo);
extern void MBPlayerMotionSpeedSet(int playerNo, float speed);
extern void MBPlayerRotYSet(int playerNo, float rotY);
extern s8 MBPadStkY2(int playerNo);
extern void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);

/* Engine functions this module hooks into (declared per use, see MBObjectSetup users). */
extern void MBPlayerEarlyTurnHookSet(MBHOOK hook);
extern void MBPlayerLateTurnHookSet(MBHOOK hook);
extern void MBOpeningHelpHookSet(void (*hook)(void));
extern void MBOpeningStarHookSet(void (*hook)(void));
extern void MBStarMasuFuncSet(void (*func)(void));
extern void MBStarMoveHookSet(void (*hook)(void));
extern void MBTeresaEndHookSet(void (*hook)(void));
extern void MBCapsuleSnapShotHookSet(void (*hook)(int snapF));
extern void MBMapViewCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBKoopaTimeCameraSet(const HuVecF *rot, const HuVecF *pos, float zoom);
extern void MBShopInit(int dataNum);
extern void MBScrollInit(int dataNum);
extern int MBCapsuleColCreate(int dataNum);
extern void MBStarMasuNextSet(int masuId);
extern void MBStarObjPosSet(int objNo, float x, float y, float z);
extern void MBStarObjScaleSet(int objNo, float x, float y, float z);
extern void MBStarObjDispSet(int objNo, BOOL dispF);
extern void MBZtarObjPosSet(int objNo, float x, float y, float z);
extern void MBZtarObjScaleSet(int objNo, float x, float y, float z);
extern void MBZtarObjDispSet(int objNo, BOOL dispF);
extern void MBPlayerPosFixSnapSet(int playerNo, s32 snap);
extern MASU *MBMasuGet(s16 id);
extern int MBPlayerStarGet(int playerNo);
extern void MBSingleWin(int playerNo);

/* Camera point with a trailing float (lbl_1_data_618, 0x10 bytes). */
typedef struct W01CamPos_s {
    HuVecF pos;
    float unk0C;
} W01CAMPOS;

/* Star rotation save data, at GwSystem.boardWork (pointer lbl_1_bss_3410, 0x18 bytes). Same shape as MP6 w01. */
typedef struct W01Save_s {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ u8 starNum; /* number of Star candidate spaces (MBMasuFlagTblGet 0x800) */
    /* 0x05 */ u8 starOrder[8]; /* shuffled indices into the candidate list, built by W01StarOrderInit */
    /* 0x0D */ u8 unk0D[2];
    /* 0x0F */ u8 starCur; /* position in starOrder of the current Star space */
    /* 0x10 */ s32 masuType; /* space type restored when the Star leaves a space */
    /* 0x14 */ s32 unk14; /* -1 at new game */
} W01SAVE; /* size 0x18 */

/* Board work (lbl_1_bss_32E4). Only the fields seen in small functions are named; most of the 0x128 bytes are
 * model ids (s32, -1 = none) written by the create-side helpers listed in the notes. */
typedef struct W01Work_s {
    /* 0x00 */ s32 mdl00[3]; /* fn_1_EA4, hooked onto data_5C objects */
    /* 0x0C */ s32 mdl0C[3];
    /* 0x18 */ s32 mdl18;
    /* 0x1C */ s32 mdl1C[3];
    /* 0x28 */ s32 mdl28[3]; /* fn_1_127A0, hooked onto mdl1C */
    /* 0x34 */ s32 mdl34[3];
    /* 0x40 */ s32 mdl40[4]; /* hooked onto mdl50 (fn_1_2360) */
    /* 0x50 */ s32 mdl50[6]; /* emitter models (fn_1_2360) */
    /* 0x68 */ s32 mdl68; /* killed by fn_1_4178 */
    /* 0x6C */ s32 mdl6C; /* created by fn_1_4574, killed by fn_1_6198 */
    /* 0x70 */ s32 mdl70[2]; /* created by fn_1_90C0 */
    /* 0x78 */ s32 mdl78;
    /* 0x7C */ s32 mdl7C;
    /* 0x80 */ s32 mdl80;
    /* 0x84 */ s32 mdl84;
    /* 0x88 */ s32 mdl88[4];
    /* 0x98 */ s32 mdl98[4];
    /* 0xA8 */ s32 mdlA8[4];
    /* 0xB8 */ s32 mdlB8[4];
    /* 0xC8 */ s32 snapMdl; /* hidden by the capsule snapshot hook (W01CapsuleSnapShotHook) */
    /* 0xCC */ s32 mdlCC[4]; /* hidden models (fn_1_E314) */
    /* 0xDC */ s32 mdlDC[5]; /* ride base models (fn_1_12E8) */
    /* 0xF0 */ s32 mdlF0[5]; /* ride models (fn_1_12E8) */
    /* 0x104 */ s32 mdl104[5]; /* ride models, animated (fn_1_12E8) */
    /* 0x118 */ s32 mdl118; /* created in W01Create */
    /* 0x11C */ s32 mdl11C;
    /* 0x120 */ s32 mdl120[2]; /* created in W01Create */
} W01WORK; /* size 0x128 */

/* Move grid cell (lbl_1_bss_23C, 17 x 17). Same shape as MP6 w04 W04GridCell. */
typedef struct W01GridCell_s {
    /* 0x00 */ s32 dist; /* route length, 0 = unreached */
    /* 0x04 */ float cost; /* 0 = open, -1 = blocked */
} W01GRIDCELL; /* size 0x8 */

/* Move grid coordinate. Same shape as MP6 w04 W04GridPoint. */
typedef struct W01GridPoint_s {
    /* 0x00 */ s32 x; /* column */
    /* 0x04 */ s32 y; /* row, world Z */
} W01GRIDPOINT; /* size 0x8 */

/* Team group of a player (MP6 board/player.h mbPlayerGrpGet). */
static inline int MBPlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

/* Star/Ztar/plain model object slot (lbl_1_bss_321C, 4 entries). kind selects which engine call is used. */
#define W01STAROBJ_MODEL 1
#define W01STAROBJ_STAR 2
#define W01STAROBJ_ZTAR 3
typedef struct W01StarObj_s {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 kind;
    /* 0x08 */ s32 id; /* model id, or Star/Ztar object number */
    /* 0x0C */ u8 unk0C[0x14 - 0x0C];
    /* 0x14 */ HuVecF pos14; /* rest position */
    /* 0x20 */ HuVecF pos20; /* start position of the fly-in */
} W01STAROBJ; /* size 0x2C */

/* Moving model slot of the ride groups (lbl_1_bss_118 x5 driven by fn_1_17B0, lbl_1_bss_40 x4 by fn_1_2724). */
typedef struct W01Ride_s {
    /* 0x00 */ s16 masuId; /* space the model is bound to */
    /* 0x02 */ s16 timer; /* random start offset into timerMax */
    /* 0x04 */ s16 timerMax;
    /* 0x06 */ u8 pad06[2];
    /* 0x08 */ s32 model; /* Hu3D model id of the base model */
    /* 0x0C */ HuVecF pos;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ float velY; /* vertical speed of the bobbing */
    /* 0x20 */ u8 unk20[4];
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 nearF[2]; /* per tracked player: standing on the ride */
} W01RIDE; /* size 0x30 */

/* Player work flags read by fn_1_17B0 (MBPlayerWorkGet). */
typedef struct W01PlayerWork_s {
    /* 0x00 */ u8 unk00[0x18];
    /* 0x18 */ u8 unk18_0 : 2;
    /* 0x18 */ u8 airF : 1;
    /* 0x18 */ u8 unk18_3 : 5;
} W01PLAYERWORK;

/* Particle model of the fn_1_45E4 area (lbl_1_bss_B44, 5 groups of 18). */
typedef struct W01Particle_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 model;
    /* 0x08 */ HuVecF pos;
    /* 0x14 */ HuVecF rot;
    /* 0x20 */ HuVecF vel;
    /* 0x2C */ s32 timer; /* frames left */
    /* 0x30 */ s32 timerMax;
    /* 0x34 */ float alpha;
} W01PARTICLE; /* size 0x38 */

/* Coin effect of the fn_1_45E4 area (lbl_1_bss_2094: 20 coin objects, then 5 model coins). */
typedef struct W01Coin_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 dispF;
    /* 0x08 */ s32 obj; /* coin object (type 0) or model (type 1) */
    /* 0x0C */ s32 shadowMdl;
    /* 0x10 */ HuVecF pos;
    /* 0x1C */ HuVecF rot;
    /* 0x28 */ HuVecF vel;
    /* 0x34 */ s32 timer; /* -1 until it landed, then frames until it vanishes */
    /* 0x38 */ s32 slot; /* random 0..2, index into lbl_1_bss_32CC */
    /* 0x3C */ s32 type; /* 0 coin object, 1 model */
    /* 0x40 */ s32 landed;
} W01COIN; /* size 0x44 */

/* Player state in the fn_1_45E4 area (lbl_1_bss_1EF4, 0x34 per player). Only the fields seen so far. */
typedef struct W01FreePlayer_s {
    /* 0x00 */ W01GRIDPOINT cell; /* current grid cell */
    /* 0x08 */ HuVecF pos;
    /* 0x14 */ HuVecF vel;
    /* 0x20 */ float angle; /* facing */
    /* 0x24 */ s16 stateTimer; /* frames in the current state; in fn_1_6C3C frames left of the knock-down, -1 = none */
    /* 0x26 */ s16 hopTimer;
    /* 0x28 */ s32 timer; /* frames until the next coin spawn is allowed, -1 = none pending */
    /* 0x2C */ s32 state;
    /* 0x30 */ u8 unk30[4];
} W01FREEPLAYER; /* size 0x34 */

/* Data forward declarations. */
extern char lbl_1_data_0[];
extern char lbl_1_data_7[];
extern char lbl_1_data_E[];
extern char lbl_1_data_15[];
extern char lbl_1_data_1C[];
extern u8 lbl_1_data_23[0x9];
extern char *lbl_1_data_2C[6];
extern char lbl_1_data_44[];
extern char lbl_1_data_4B[];
extern u8 lbl_1_data_52[0xA];
extern char *lbl_1_data_5C[3];
extern char lbl_1_data_68[];
extern char lbl_1_data_6F[];
extern char lbl_1_data_76[];
extern char lbl_1_data_7D[];
extern u8 lbl_1_data_84[0x8];
extern char *lbl_1_data_8C[5];
extern char lbl_1_data_A0[];
extern char lbl_1_data_A7[];
extern char lbl_1_data_AE[];
extern char lbl_1_data_B5[];
extern u8 lbl_1_data_BC[0x8];
extern char *lbl_1_data_C4[5];
extern char lbl_1_data_D8[];
extern char lbl_1_data_DE[];
extern char *lbl_1_data_E4[2];
extern HuVecF lbl_1_data_EC[4];
extern float lbl_1_data_11C[3];
extern HuVecF lbl_1_data_128;
extern W01GRIDPOINT lbl_1_data_134[8];
extern u8 lbl_1_data_174[0x30]; /* four HuVecF curve points */
extern int lbl_1_data_1A4[5];
extern int lbl_1_data_1B8[2];
extern void *lbl_1_data_1C0[4];
extern HuVecF lbl_1_data_1D0;
extern HuVecF lbl_1_data_1DC;
extern float lbl_1_data_1E8;
extern HuVecF lbl_1_data_1EC;
extern HuVecF lbl_1_data_1F8;
extern float lbl_1_data_204;
extern HuVecF lbl_1_data_208;
extern HuVecF lbl_1_data_214;
extern float lbl_1_data_220;
extern HuVecF lbl_1_data_224;
extern HuVecF lbl_1_data_230;
extern char lbl_1_data_23C[];
extern char lbl_1_data_23F[]; /* "hook6" */
extern u8 lbl_1_data_245[0x7];
extern s32 lbl_1_data_24C[7];
extern char lbl_1_data_268[];
extern char lbl_1_data_26E[];
extern char lbl_1_data_274[];
extern char lbl_1_data_27A[];
extern char *lbl_1_data_280[4];
extern float lbl_1_data_290[2];
extern HuVecF lbl_1_data_298;
extern HuVecF lbl_1_data_2A4;
extern HuVecF lbl_1_data_2B0[3];
extern HuVecF lbl_1_data_2D4;
extern float lbl_1_data_2E0;
extern HuVecF lbl_1_data_2E4[2];
extern float lbl_1_data_2FC[3];
extern char lbl_1_data_308[];
extern u8 lbl_1_data_30F[0x9];
extern char *lbl_1_data_318[2];
extern char lbl_1_data_320[];
extern u8 lbl_1_data_32B[0xD];
extern char *lbl_1_data_338[2];
extern HuVecF lbl_1_data_340[2];
extern HuVecF lbl_1_data_358[2];
extern HuVecF lbl_1_data_370;
extern HuVecF lbl_1_data_37C;
extern float lbl_1_data_388[2];
extern float lbl_1_data_390[2];
extern float lbl_1_data_398[2];
extern HuVecF lbl_1_data_3A0[2];
extern HuVecF lbl_1_data_3B8[2];
extern char lbl_1_data_3D0[8];
extern u8 lbl_1_data_3D8[0x30];
extern u8 lbl_1_data_408[2][0x14];
extern u8 lbl_1_data_44C[0x10];
extern u8 lbl_1_data_45C[0x10];
extern int lbl_1_data_46C[5];
extern char lbl_1_data_480[8];
extern HuVecF lbl_1_data_488[4];
extern float lbl_1_data_4B8[4];
extern s32 lbl_1_data_4C8[4];
extern u8 lbl_1_data_4D8[0x8];
extern s32 lbl_1_data_4E0[12][2];
extern s32 lbl_1_data_540[12][2];
extern char lbl_1_data_5A0[12];
extern HuVecF lbl_1_data_5AC[3];
extern HuVecF lbl_1_data_5D0[3];
extern HuVecF lbl_1_data_5F4;
extern HuVecF lbl_1_data_600;
extern HuVecF lbl_1_data_60C;
extern W01CAMPOS lbl_1_data_618;
extern float lbl_1_data_628[3];
extern char lbl_1_data_634[12];
extern u8 lbl_1_data_640[0x1C];
extern HuVecF lbl_1_data_65C;
extern HuVecF lbl_1_data_668;
extern GXColor lbl_1_data_674;
extern char lbl_1_data_694[];
extern char lbl_1_data_6A1[];
extern char lbl_1_data_6AC[];
extern char lbl_1_data_6B7[];

extern s16 lbl_1_bss_3414;
extern W01SAVE *lbl_1_bss_3410;
extern s16 lbl_1_bss_340C; /* current Star space */
extern W01WORK lbl_1_bss_32E4;
extern s32 lbl_1_bss_32CC[6]; /* three models, see fn_1_146C8 */
extern W01STAROBJ lbl_1_bss_321C[4];
extern s16 lbl_1_bss_320C[8];
extern s32 lbl_1_bss_31FC[4];
extern s32 lbl_1_bss_31EC[4];
extern s32 lbl_1_bss_31DC[4];
extern s32 lbl_1_bss_31D8;
extern W01COIN lbl_1_bss_2094[65];
extern W01FREEPLAYER lbl_1_bss_1EF4[8];
extern W01PARTICLE lbl_1_bss_B44[5][18];
extern W01GRIDCELL lbl_1_bss_23C[17][17];
extern s32 lbl_1_bss_21C[8];
extern s32 lbl_1_bss_218;
extern s32 lbl_1_bss_210[2];
extern s32 lbl_1_bss_20C;
extern s32 lbl_1_bss_208;
extern W01RIDE lbl_1_bss_118[5];
extern s16 lbl_1_bss_114[2];
extern s32 lbl_1_bss_110;
extern s32 lbl_1_bss_108[2];
extern s32 lbl_1_bss_104;
extern u32 lbl_1_bss_100;
extern W01RIDE lbl_1_bss_40[4];
extern s16 lbl_1_bss_3C[2];
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_30[2];
extern s32 lbl_1_bss_2C;
extern s32 lbl_1_bss_28;
extern s32 lbl_1_bss_24;
extern s32 lbl_1_bss_20;
extern float lbl_1_bss_1C;
extern float lbl_1_bss_18;
extern float lbl_1_bss_14;
extern s32 lbl_1_bss_10;
extern s32 lbl_1_bss_C;
extern s32 lbl_1_bss_8;
extern OMOBJ *lbl_1_bss_4;
extern OMOBJ *lbl_1_bss_0;

/* data the original object defined (needed to link our object) */
s16 lbl_1_bss_3414;
W01SAVE *lbl_1_bss_3410;
s16 lbl_1_bss_340C;
W01WORK lbl_1_bss_32E4;
s32 lbl_1_bss_32CC[6];
W01STAROBJ lbl_1_bss_321C[4];
s16 lbl_1_bss_320C[8];
s32 lbl_1_bss_31FC[4];
s32 lbl_1_bss_31EC[4];
s32 lbl_1_bss_31DC[4];
s32 lbl_1_bss_31D8;
W01COIN lbl_1_bss_2094[65];
W01FREEPLAYER lbl_1_bss_1EF4[8];
W01PARTICLE lbl_1_bss_B44[5][18];
W01GRIDCELL lbl_1_bss_23C[17][17];
s32 lbl_1_bss_21C[8];
s32 lbl_1_bss_218;
s32 lbl_1_bss_210[2];
s32 lbl_1_bss_20C;
s32 lbl_1_bss_208;
W01RIDE lbl_1_bss_118[5];
s16 lbl_1_bss_114[2];
s32 lbl_1_bss_110;
s32 lbl_1_bss_108[2];
s32 lbl_1_bss_104;
u32 lbl_1_bss_100;
W01RIDE lbl_1_bss_40[4];
s16 lbl_1_bss_3C[2];
s32 lbl_1_bss_38;
s32 lbl_1_bss_30[2];
s32 lbl_1_bss_2C;
s32 lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
float lbl_1_bss_1C;
float lbl_1_bss_18;
float lbl_1_bss_14;
s32 lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;
OMOBJ *lbl_1_bss_4;
OMOBJ *lbl_1_bss_0;
char lbl_1_data_0[] = "hook15";

char lbl_1_data_7[] = "hook16";

char lbl_1_data_E[] = "hook17";

char lbl_1_data_15[] = "hook20";

char lbl_1_data_1C[] = "hook18";

u8 lbl_1_data_23[0x9] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x31, 0x39, 0x00, 0x00,
    0x00,
};

char *lbl_1_data_2C[6] = {
    (void *)lbl_1_data_0, (void *)lbl_1_data_7, (void *)lbl_1_data_E, (void *)lbl_1_data_15, (void *)lbl_1_data_1C, (void *)lbl_1_data_23,
};

char lbl_1_data_44[] = "hook12";

char lbl_1_data_4B[] = "hook13";

u8 lbl_1_data_52[0xA] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x31, 0x34, 0x00, 0x00,
    0x00, 0x00,
};

char *lbl_1_data_5C[3] = {
    (void *)lbl_1_data_44, (void *)lbl_1_data_4B, (void *)lbl_1_data_52,
};

char lbl_1_data_68[] = "hook41";

char lbl_1_data_6F[] = "hook43";

char lbl_1_data_76[] = "hook45";

char lbl_1_data_7D[] = "hook47";

u8 lbl_1_data_84[0x8] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x34, 0x39, 0x00, 0x00,
};

char *lbl_1_data_8C[5] = {
    (void *)lbl_1_data_68, (void *)lbl_1_data_6F, (void *)lbl_1_data_76, (void *)lbl_1_data_7D, (void *)lbl_1_data_84,
};

char lbl_1_data_A0[] = "hook40";

char lbl_1_data_A7[] = "hook42";

char lbl_1_data_AE[] = "hook44";

char lbl_1_data_B5[] = "hook46";

u8 lbl_1_data_BC[0x8] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x34, 0x38, 0x00, 0x00,
};

char *lbl_1_data_C4[5] = {
    (void *)lbl_1_data_A0, (void *)lbl_1_data_A7, (void *)lbl_1_data_AE, (void *)lbl_1_data_B5, (void *)lbl_1_data_BC,
};

char lbl_1_data_D8[] = "hook7";

char lbl_1_data_DE[] = "hook8";

char *lbl_1_data_E4[2] = {
    (void *)lbl_1_data_D8, (void *)lbl_1_data_DE,
};

HuVecF lbl_1_data_EC[4] = {
    -2200.0f, 24.0f, -3580.0f, -1957.0f, 24.0f, -1000.0f, -21.0f, 24.0f,
    -686.0f, 490.0f, 24.0f, 1350.0f,
};

float lbl_1_data_11C[3] = {
    210.0f, 135.0f, 600.0f,
};

HuVecF lbl_1_data_128 = {
    -1950.0f, 20.0f, -1680.0f,
};

W01GRIDPOINT lbl_1_data_134[8] = {
    0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 0xFFFFFFFF, 0x00000001, 0xFFFFFFFF, 0x00000001, 0x00000000,
    0x00000001, 0x00000001, 0x00000000, 0x00000001, 0xFFFFFFFF, 0x00000001, 0xFFFFFFFF, 0x00000000,
};

u8 lbl_1_data_174[0x30] = {
    0xC5, 0x03, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xC4, 0xC8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xC4, 0xC8, 0x00, 0x00,
    0x44, 0x96, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xC5, 0x03, 0x40, 0x00, 0x45, 0x03, 0x40, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xC5, 0x03, 0x40, 0x00,
};

int lbl_1_data_1A4[5] = {
    0x00110001, 0x00110005, 0x00110006, 0x00110004, 0xFFFFFFFF,
};

int lbl_1_data_1B8[2] = {
    0x00F10028, 0xFFFFFFFF,
};

void W01KoopaTimeEvent(void); /* 0x12B7C, entry of lbl_1_data_1C0 */
void *lbl_1_data_1C0[4] = { (void *)W01KoopaTimeEvent, (void *)100, NULL, NULL };

HuVecF lbl_1_data_1D0 = {
    -27.2f, 0.0f, 0.0f,
};

HuVecF lbl_1_data_1DC = {
    0.0f, 670.0f, 125.4f,
};

float lbl_1_data_1E8 = 12067.0f;

HuVecF lbl_1_data_1EC = {
    333.0f, 0.0f, 0.0f,
};

HuVecF lbl_1_data_1F8 = {
    -70.5f, 512.56f, 312.95f,
};

float lbl_1_data_204 = 13347.0f;

HuVecF lbl_1_data_208 = {
    329.0f, 0.0f, 0.0f,
};

HuVecF lbl_1_data_214 = {
    0.0f, 1000.0f, 0.0f,
};

float lbl_1_data_220 = 11560.0f;

HuVecF lbl_1_data_224 = {
    202.22f, 389.4f, 2200.33f,
};

HuVecF lbl_1_data_230 = {
    -35.0f, 0.0f, 0.0f,
};

char lbl_1_data_23C[] = "%d";

char lbl_1_data_23F[] = "hook6";

u8 lbl_1_data_245[0x7] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x35, 0x00, 0x00,
};

s32 lbl_1_data_24C[7] = {
    0x00000014, 0x0000000B, 0xFFFFFFFF,
    0x43480000, 0x43FA0000, 0xC3FA0000, 0xC3480000, /* float bits: 200, 500, -500, -200 */
};

char lbl_1_data_268[] = "hook1";

char lbl_1_data_26E[] = "hook2";

char lbl_1_data_274[] = "hook3";

char lbl_1_data_27A[] = "hook4";

char *lbl_1_data_280[4] = {
    (void *)lbl_1_data_268, (void *)lbl_1_data_26E, (void *)lbl_1_data_274, (void *)lbl_1_data_27A,
};

float lbl_1_data_290[2] = {
    -200.0f, 200.0f,
};

HuVecF lbl_1_data_298 = {
    -820.0f, 420.0f, 120.0f,
};

HuVecF lbl_1_data_2A4 = {
    -800.0f, 420.0f, -100.0f,
};

HuVecF lbl_1_data_2B0[3] = {
    395.0f, 420.0f, -100.0f, 200.0f, 420.0f, -100.0f, 0.0f, 420.0f,
    -100.0f,
};

HuVecF lbl_1_data_2D4 = {
    188.8f, 400.8f, 654.2f,
};

float lbl_1_data_2E0 = 2333.0f;

HuVecF lbl_1_data_2E4[2] = {
    -29.0f, 0.0f, 0.0f, -35.0f, 0.0f, 0.0f,
};

float lbl_1_data_2FC[3] = {
    0.9f, 1.0f, 1.1f,
};

char lbl_1_data_308[] = "hook99";

u8 lbl_1_data_30F[0x9] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x39, 0x00, 0x00, 0x00,
    0x00,
};

char *lbl_1_data_318[2] = {
    (void *)lbl_1_data_308, (void *)lbl_1_data_30F,
};

char lbl_1_data_320[] = "itemhook_L";

u8 lbl_1_data_32B[0xD] = {
    0x69, 0x74, 0x65, 0x6D, 0x68, 0x6F, 0x6F, 0x6B,
    0x5F, 0x52, 0x00, 0x00, 0x00,
};

char *lbl_1_data_338[2] = {
    (void *)lbl_1_data_320, (void *)lbl_1_data_32B,
};

HuVecF lbl_1_data_340[2] = {
    -3975.0f, 395.0f, -1680.0f, 3975.0f, 395.0f, -1680.0f,
};

HuVecF lbl_1_data_358[2] = {
    -3665.0f, 395.0f, -1680.0f, 3665.0f, 395.0f, -1680.0f,
};

HuVecF lbl_1_data_370 = {
    -40.0f, 0.0f, 0.0f,
};

HuVecF lbl_1_data_37C = {
    -35.0f, 0.0f, 0.0f,
};

float lbl_1_data_388[2] = {
    -90.0f, 90.0f,
};

float lbl_1_data_390[2] = {
    90.0f, -90.0f,
};

float lbl_1_data_398[2] = {
    0.0f, 0.0f,
};

HuVecF lbl_1_data_3A0[2] = {
    0.0f, 90.0f, 0.0f, 0.0f, 270.0f, 0.0f,
};

HuVecF lbl_1_data_3B8[2] = {
    55.0f, 90.0f, 0.0f, 305.0f, 90.0f, 0.0f,
};

char lbl_1_data_3D0[8] = "hook50";

u8 lbl_1_data_3D8[0x30] = {
    0x43, 0x16, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xC3, 0x16, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

u8 lbl_1_data_408[2][0x14] = {
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
    0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
};

/* Prototypes in address order. Hooks installed by W01Create are marked. */
void ObjectSetup(void); /* 0xA0 */
void W01Create(void); /* 0xD4 board create hook */
void W01Kill(void); /* 0x52C board kill hook */
void W01MainObjFunc(OMOBJ *obj); /* 0x62C per-frame object func */
void W01LightSet(void); /* 0x768 light hook set */
void W01LightReset(void); /* 0x800 light hook reset */
void W01EarlyTurnHook(int playerNo); /* 0x804 */
int W01HatenaHook(int playerNo, s16 masuId); /* 0x83C */
int W01StubRet0(void); /* 0x910, unreferenced */
int W01WalkPreHook(int playerNo, s16 masuId); /* 0x918 */
int W01WalkPostHook(int playerNo, s16 masuId); /* 0x974 */
void W01LateTurnHook(void); /* 0xA00 */
int W01PathCheckHook(s16 id, u32 mAttr, s16 *linkTbl, BOOL endF); /* 0xBB8 */
void W01OpeningHelpParty(void); /* 0xBC0 */
void W01OpeningHelp(void); /* 0xCEC */
void W01CapsuleSnapShotHook(int snapF); /* 0xE44 */
void fn_1_EA4(void);
void fn_1_1240(void);
void fn_1_12E8(void);
void fn_1_17B0(void);
void fn_1_1F18(void);
void fn_1_1FF8(int playerNo);
void fn_1_213C(void);
void fn_1_21F8(int playerNo, s16 masuId);
void fn_1_2240(int playerNo, s16 masuId);
void fn_1_2360(void);
void fn_1_2724(void);
void fn_1_2DF4(void);
void fn_1_2EB0(int playerNo);
void fn_1_2FBC(void);
void fn_1_3078(int playerNo, s16 masuId);
void fn_1_30C0(int playerNo, s16 masuId);
void fn_1_31E0(void);
void fn_1_32B8(int playerNo, s16 masuId);
void fn_1_4178(void);
s16 W01SpaceChoose(int playerNo, s16 masuId);
extern float MBHermiteCalcSlope(float start, float end, float startTangent, float endTangent, float t);
extern u16 MBBranchMoveFlagGet(void);
extern s16 MBCapsuleImageTypeGet(s16 masuId);
extern s16 MBCapsuleMasuPlayerGet(s16 masuId);
void fn_1_4574(void);
void fn_1_45E4(int playerNo, s16 masuId);
void fn_1_6198(void);
void fn_1_61DC(void);
void fn_1_6350(int arg);
void fn_1_68B0(void);
void fn_1_6944(int type, int idx);
void fn_1_6C3C(int playerNo, int arg);
void W01OverlapResolve(int arg);
int W01OverlapStep(int num);
void fn_1_7680(void);
void fn_1_77A8(void);
void fn_1_7B98(void);
void fn_1_7C24(HuVecF *pos, int num);
void W01GridInit(void);
void fn_1_808C(int arg);
void W01GridDistFill(W01GRIDPOINT *start);
int W01GridGoalPick(W01GRIDPOINT *goal);
void W01GridRoutePlan(W01GRIDPOINT *start, W01GRIDPOINT *goal, W01GRIDPOINT *nextStep);
void fn_1_8DC4(int idx, int playerNo, float *out);
void fn_1_90C0(void);
void fn_1_92DC(int playerNo, s16 masuId);
void fn_1_B534(void);
void fn_1_B61C(int playerNo, HuVecF *origin);
void fn_1_BB70(OMOBJ *obj);
void fn_1_BF20(void);
void fn_1_BF34(int idx, int playerNo, int enable);
int fn_1_C638(int idx, int playerNo);
void fn_1_C7CC(void);
void fn_1_CB10(int playerNo, s16 masuId);
void fn_1_D368(void);
void fn_1_D4A8(int playerNo, HuVecF *offset, u32 delay);
void fn_1_E314(void);
void fn_1_E498(int playerNo, s16 masuId);
void fn_1_10B68(void);
void fn_1_10C00(int a);
void fn_1_11B14(int playerNo, int idx, int flag);
void W01StarObjPosSet(int idx, HuVecF *pos); /* 0x12584: idx into lbl_1_bss_321C, calls Model/Star/Ztar PosSet by kind */
void W01StarObjDispSet(int idx, BOOL dispF);
void W01StarObjScaleSet(int idx, HuVecF *scale);
void fn_1_127A0(void);
void fn_1_14598(void);
void fn_1_146C8(void);
void fn_1_1477C(void);
void W01PreTurnHook(void); /* 0x147EC, installed by W01LightSet */
void W01StarOrderInit(void); /* 0x148E4 */
void W01StarSpaceInit(void); /* 0x14A24 */
void W01StarMoveHook(void); /* 0x14BCC */
void W01StarMasuFunc(void); /* 0x14DEC */
void W01TeresaEndHook(void); /* 0x156B4 */
void W01FogDebug(void);
typedef float (*W01CURVEEVALFUNC)();
float fn_1_15D48(W01CURVEEVALFUNC speedEval, HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut,
                 float t);
float fn_1_15EF0(W01CURVEEVALFUNC speedEval, HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut,
                 float t, float distance, int maxStep);
float fn_1_161A4(W01CURVEEVALFUNC speedEval, HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut,
                 float t);
float W01CurveEval(HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut, float t);
void fn_1_16470(HuVecF *points, int pointIndex, int pointCount, HuVecF *pointA, HuVecF *pointB, HuVecF *tangentA,
                HuVecF *tangentB);
void fn_1_165C0(HuVecF *points, int count, HuVecF *dst, float t);

#define W01_RAND01() (MBRandMod(0x10000000) * (1.0f / 0x10000000))

void ObjectSetup(void)
{
    MBObjectSetup(0, W01Create, W01Kill);
}

void W01Create(void)
{
    s32 modelId;
    int i;
    s16 mdlA;
    s16 mdlB;
    int boardNo = GWBoardNoGet();
    
    HuAudSndGrpSetSet(0x17);
    lbl_1_bss_3410 = (W01SAVE *)GwSystem.boardWork;
    if (GWPartyGet() == 0) {
    MBMasuInit(0xF1002A);
    } else {
    MBMasuInit(0xF10000);
    }
    lbl_1_bss_3414 = MBModelCreate(0xF10003, NULL, FALSE);
    MBModelPosSet(lbl_1_bss_3414, 0.0f, 0.0f, 0.0f);
    mdlA = lbl_1_bss_3414;
    MBModelAttrSet(mdlA, 0x40000001);
    MBModelCullRadiusSet(lbl_1_bss_3414, -1.0f);
    MBMotionSpeedSet(lbl_1_bss_3414, 1.0f);
    MBMotionTimeSet(lbl_1_bss_3414, 0.0f);
    mdlB = lbl_1_bss_3414;
    MBModelAttrSet(mdlB, 0x40000001);
    MBShopInit(0xF10004);
    MBScrollInit(0xF10001);
    MBLightHookSet(W01LightSet, W01LightReset);
    if (MBSaveNewF) {
    memset(lbl_1_bss_3410, 0, sizeof(W01SAVE));
    W01StarOrderInit();
    lbl_1_bss_3410->unk14 = -1;
    }
    modelId = (s16)MBModelCreate(0xF1001C, NULL, FALSE);
    lbl_1_bss_32E4.mdl118 = modelId;
    for (i = 0; i < 2; i++) {
    modelId = (s16)MBModelCreate(0xF10029, NULL, FALSE);
    lbl_1_bss_32E4.mdl120[i] = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    MBModelDispSet(modelId, FALSE);
    MBModelScaleSet(modelId, 1.5f, 1.5f, 1.5f);
    }
    fn_1_EA4();
    fn_1_90C0();
    fn_1_12E8();
    fn_1_2360();
    fn_1_31E0();
    fn_1_4574();
    fn_1_C7CC();
    fn_1_E314();
    fn_1_146C8();
    MBCapsuleColCreate(0xF10002);
    W01StarSpaceInit();
    HuDataDirClose(0xF10000);
    MBPlayerEarlyTurnHookSet((MBHOOK)W01EarlyTurnHook);
    MBMasuWalkPreHookSet((MASUEVENTHOOK)W01WalkPreHook);
    MBMasuWalkPostHookSet((MASUEVENTHOOK)W01WalkPostHook);
    MBMasuHatenaHookSet((MASUEVENTHOOK)W01HatenaHook);
    MBPlayerLateTurnHookSet(W01LateTurnHook);
    MBKoopaTimeEventHookSet(lbl_1_data_1C0);
    MBMasuPathCheckHookSet((MASUPATHCHECKHOOK)W01PathCheckHook);
    MBStarMoveHookSet(W01StarMoveHook);
    lbl_1_bss_0 = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, W01MainObjFunc);
    MBOpeningViewSet(&lbl_1_data_1D0, &lbl_1_data_1DC, lbl_1_data_1E8);
    MBMapViewCameraSet(&lbl_1_data_1EC, &lbl_1_data_1F8, lbl_1_data_204);
    MBKoopaTimeCameraSet(&lbl_1_data_214, &lbl_1_data_208, lbl_1_data_220);
    if (GWPartyGet() == 0) {
    MBOpeningHelpHookSet(W01OpeningHelp);
    } else {
    MBOpeningHelpHookSet(W01OpeningHelpParty);
    }
    MBOpeningStarHookSet(NULL);
    MBBranchFlagSet(0x400);
    W01GridInit();
    MBCapsuleSnapShotHookSet(W01CapsuleSnapShotHook);
    if (GWPartyGet() == 0) {
    MBStarMasuFuncSet(W01StarMasuFunc);
    MBTeresaEndHookSet(W01TeresaEndHook);
    }
    }
    
    void W01Kill(void)
    {
    int i;
    
    if (lbl_1_bss_3414 >= 0) {
    MBModelKill(lbl_1_bss_3414);
    lbl_1_bss_3414 = -1;
    }
    lbl_1_bss_0 = NULL;
    for (i = 0; i < 2; i++) {
    if (lbl_1_bss_32E4.mdl120[i] != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdl120[i]);
    }
    }
    if (lbl_1_bss_32E4.mdl118 != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdl118);
    }
    fn_1_1240();
    fn_1_1F18();
    fn_1_2DF4();
    fn_1_4178();
    fn_1_6198();
    fn_1_B534();
    fn_1_D368();
    fn_1_10B68();
    fn_1_1477C();
    }
    
    void W01MainObjFunc(OMOBJ *obj)
    {
    HuVecF pos;
    float t;
    
    fn_1_2724();
    fn_1_17B0();
    if (lbl_1_bss_24 == 0) {
    if (lbl_1_bss_100 >= 0x78) {
    lbl_1_bss_100 = 0;
    } else {
    lbl_1_bss_100++;
    }
    t = (int)lbl_1_bss_100 / 120.0f;
    MBModelPosGet((s16)lbl_1_bss_32E4.mdl78, &pos);
    pos.y = lbl_1_data_128.y;
    pos.y += 5.0f * MBSinDeg(360.0f * t);
    MBModelPosSetV((s16)lbl_1_bss_32E4.mdl78, &pos);
    }
    }
    
    void W01LightSet(void)
    {
    Hu3DModelLightInfoSet(MBModelIDGet(lbl_1_bss_3414), 1);
    lbl_1_bss_1C = 10000.0f;
    lbl_1_bss_18 = 100000.0f;
    Hu3DFogSet(lbl_1_bss_1C, lbl_1_bss_18, 255, 255, 255);
    MBPreTurnHookSet(W01PreTurnHook);
    }
    
    void W01LightReset(void)
    {
    }
    
    void W01EarlyTurnHook(int playerNo)
    {
    fn_1_1FF8(playerNo);
    fn_1_2EB0(playerNo);
    }
    
    /* Space hook: dispatches each space flag to its event handler. */
    int W01HatenaHook(int playerNo, s16 masuId)
    {
    u32 flag = MBMasuFlagGet(masuId);
    
    if ((flag & 0x3040) && MBMasuTypeGet(masuId) == 3) {
    fn_1_32B8(playerNo, masuId);
    }
    if (flag & 0x20) {
    fn_1_E498(playerNo, masuId);
    }
    if (flag & 0x10) {
    fn_1_CB10(playerNo, masuId);
    }
    if (flag & 0x4004) {
    fn_1_92DC(playerNo, masuId);
    }
    if (flag & 0x8) {
    fn_1_45E4(playerNo, masuId);
    }
    return 1;
    }
    
    int W01StubRet0(void)
    {
    return 0;
    }
    
    int W01WalkPreHook(int playerNo, s16 masuId)
    {
    u32 flag = MBMasuFlagGet(masuId);
    
    fn_1_21F8(playerNo, masuId);
    fn_1_3078(playerNo, masuId);
    return 0;
    }
    
    int W01WalkPostHook(int playerNo, s16 masuId)
    {
    MASU *masu = MBMasuGet(masuId);
    u32 flag = MBMasuFlagGet(masuId);
    
    if ((flag & 0x38000) || (flag & 0x380)) {
    MBPlayerPosFixSnapSet(playerNo, 1);
    } else {
    MBPlayerPosFixSnapSet(playerNo, 0);
    }
    return 0;
    }
    
    /* Late turn hook: resets model/motion state of the board models, then the effect areas. */
    void W01LateTurnHook(void)
    {
    int i;
    
    for (i = 0; i < 3; i++) {
    MBModelDispSet((s16)lbl_1_bss_32CC[i], FALSE);
    MBMotionSet((s16)lbl_1_bss_32CC[i], 1, 0x40000001);
    MBMotionSpeedSet((s16)lbl_1_bss_32CC[i], 1.0f);
    }
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl78, 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl78, 0.0f);
    for (i = 0; i < 2; i++) {
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl70[i], 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[i], 0.0f);
    MBModelAttrReset((s16)lbl_1_bss_32E4.mdl70[i], 0x40000004);
    }
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
    fn_1_213C();
    fn_1_2FBC();
    }
    
    int W01PathCheckHook(s16 id, u32 mAttr, s16 *linkTbl, BOOL endF)
    {
    return -1;
    }
    
    void W01OpeningHelpParty(void)
    {
    int winId;
    
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, 0x130029, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    winId = MBWinCreate(1, 0x13002A, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBCameraPush();
    winId = MBWinCreate(1, 0x13002B, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    MBCameraPosViewSet(&lbl_1_data_224, &lbl_1_data_230, NULL, 3000.0f, -1.0f, -1);
    MBWipeDissolveFadeIn();
    winId = MBWinCreate(1, 0x13002C, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBWipeDissolveFadeOut();
    MBCameraPop(1);
    MBWipeDissolveFadeIn();
    }
    
    void W01OpeningHelp(void)
    {
    int winId;
    char buf[0x10];
    
    sprintf(buf, lbl_1_data_23C, 2);
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, 0x13003B, 0);
    MBWinInsertMesSet(winId, (u32)buf, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    winId = MBWinCreate(1, 0x13003C, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    winId = MBWinCreate(1, 0x13003D, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    winId = MBWinCreate(1, 0x13003E, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    sprintf(buf, lbl_1_data_23C, 2);
    MBAudFXPlay(0x348);
    winId = MBWinCreate(1, 0x13003F, 0);
    MBWinInsertMesSet(winId, (u32)buf, 0);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    }
    
    void W01CapsuleSnapShotHook(int snapF)
    {
    if (snapF != 0) {
    MBModelDispSet((s16)lbl_1_bss_32E4.snapMdl, FALSE);
    } else {
    MBModelDispSet((s16)lbl_1_bss_32E4.snapMdl, TRUE);
    }
    }
    
    void fn_1_EA4(void)
    {
    s16 list[16];
    s32 modelId;
    s32 cnt;
    s32 flag;
    int diff;
    int i;
    int j;
    
    for (i = 0; i < 3; i++) {
    modelId = (s16)MBModelCreate(0xF10005, NULL, TRUE);
    lbl_1_bss_32E4.mdl00[i] = modelId;
    MBModelHookSet(lbl_1_bss_32E4.mdl118, lbl_1_data_5C[i], modelId);
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    modelId = (s16)MBModelCreate(0xF10006, NULL, TRUE);
    lbl_1_bss_32E4.mdl0C[i] = modelId;
    MBModelDispSet(modelId, FALSE);
    }
    if (lbl_1_bss_3410->unk14 != -1) {
    diff = GwSystem.turnNo - lbl_1_bss_3410->unk14;
    if (diff < 3) {
    for (i = 0; i < 3; i++) {
    MBMotionTimeSet(lbl_1_bss_32E4.mdl00[i], 0.0f);
    MBMotionSpeedSet(lbl_1_bss_32E4.mdl00[i], 0.0f);
    MBModelDispSet(lbl_1_bss_32E4.mdl00[i], FALSE);
    MBModelDispSet(lbl_1_bss_32E4.mdl0C[i], TRUE);
    MBModelHookSet(lbl_1_bss_32E4.mdl118, lbl_1_data_5C[i], lbl_1_bss_32E4.mdl0C[i]);
    flag = MBMasuEventBitGet(i + 1, 3);
    cnt = MBMasuFlagMatchTblGet(flag, 3, list);
    for (j = 0; j < cnt; j++) {
    MBMasuTypeSet(list[j], 4);
    MBMasuFlowerSkipSet(list[j], TRUE);
    MBMasuCapsuleSet(list[j], -1);
    }
    }
    } else {
    for (i = 0; i < 3; i++) {
    MBModelDispSet(lbl_1_bss_32E4.mdl0C[i], FALSE);
    MBModelDispSet(lbl_1_bss_32E4.mdl00[i], TRUE);
    MBModelHookSet(lbl_1_bss_32E4.mdl118, lbl_1_data_5C[i], lbl_1_bss_32E4.mdl00[i]);
    flag = MBMasuEventBitGet(i + 1, 3);
    cnt = MBMasuFlagMatchTblGet(flag, 3, list);
    for (j = 0; j < cnt; j++) {
    MBMasuTypeSet(list[j], 1);
    MBMasuFlowerSkipSet(list[j], TRUE);
    MBMasuCapsuleSet(list[j], -1);
    }
    }
    }
    }
    }
    
    void fn_1_1240(void)
    {
    int i;
    for (i = 0; i < 3; i++) {
    if (lbl_1_bss_32E4.mdl00[i] != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdl00[i]);
    }
    if (lbl_1_bss_32E4.mdl0C[i] != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdl0C[i]);
    }
    }
    }
    
    void fn_1_12E8(void)
    {
    HuVecF pos;
    s16 masuList[16];
    Mtx mtx;
    s32 modelId;
    int count;
    int i;
    
    for (i = 0; i < 5; i++) {
    modelId = (s16)MBModelCreate(0xF1001D + i, NULL, FALSE);
    lbl_1_bss_32E4.mdlDC[i] = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    modelId = (s16)MBModelCreate(0xF10022, NULL, FALSE);
    lbl_1_bss_32E4.mdlF0[i] = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    if (i >= 3) {
    MBModelRotSet(modelId, 0.0f, 90.0f, 0.0f);
    }
    modelId = (s16)MBModelCreate(0xF10022, NULL, FALSE);
    lbl_1_bss_32E4.mdl104[i] = modelId;
    MBMotionSpeedSet(modelId, 0.2f);
    MBModelAttrSet(modelId, 0x40000001);
    if (i >= 3) {
    MBModelRotSet(modelId, 0.0f, 90.0f, 0.0f);
    }
    lbl_1_bss_118[i].model = (s16)MBModelIDGet(lbl_1_bss_32E4.mdlDC[i]);
    lbl_1_bss_118[i].unk24 = 0;
    lbl_1_bss_118[i].nearF[0] = lbl_1_bss_118[i].nearF[1] = 0;
    Hu3DMotionCalc(lbl_1_bss_118[i].model);
    Hu3DModelObjMtxGet(lbl_1_bss_118[i].model, lbl_1_data_8C[i], mtx);
    pos.x = mtx[0][3];
    pos.y = mtx[1][3];
    pos.z = mtx[2][3];
    MBModelPosSetV(lbl_1_bss_32E4.mdlF0[i], &pos);
    MBModelPosSetV(lbl_1_bss_32E4.mdl104[i], &pos);
    lbl_1_bss_118[i].pos.x = 0.0f;
    lbl_1_bss_118[i].pos.y = 20.0f;
    lbl_1_bss_118[i].pos.z = 0.0f;
    lbl_1_bss_118[i].pos.y += 2000.0f;
    MBModelPosSet(lbl_1_bss_32E4.mdlDC[i], lbl_1_bss_118[i].pos.x, lbl_1_bss_118[i].pos.y - 2000.0f,
    lbl_1_bss_118[i].pos.z);
    lbl_1_bss_118[i].timerMax = 0x78;
    lbl_1_bss_118[i].timer = MBRandMod(lbl_1_bss_118[i].timerMax);
    MBMotionTimeSet(lbl_1_bss_32E4.mdl104[i], lbl_1_bss_118[i].timer);
    }
    count = MBMasuFlagTblGet(0x38000, masuList);
    for (i = 0; i < count; i++) {
    lbl_1_bss_118[i].masuId = masuList[i];
    }
    lbl_1_bss_114[0] = lbl_1_bss_114[1] = -1;
    lbl_1_bss_104 = -1;
    }
    
    void fn_1_17B0(void)
    {
    HuVecF pos;
    HuVecF diff;
    HuVecF playerPos[2];
    Mtx mtx;
    W01RIDE *ride = lbl_1_bss_118;
    int i;
    int j;
    int turnPlayer;
    int playerNo;
    float accel;
    float t;
    float rate;
    float dy;
    float dist;
    
    if (lbl_1_bss_104 == -1) {
    turnPlayer = GwSystem.turnPlayerNo;
    } else {
    turnPlayer = lbl_1_bss_104;
    }
    if (turnPlayer >= 0) {
    lbl_1_bss_108[0] = turnPlayer;
    lbl_1_bss_108[1] = (s16)MBPlayerOtherGet(turnPlayer);
    if (lbl_1_bss_108[1] >= 0) {
    lbl_1_bss_110 = 2;
    } else {
    lbl_1_bss_110 = 1;
    }
    for (i = 0; i < lbl_1_bss_110; i++) {
    MBPlayerPosGet(lbl_1_bss_108[i], &playerPos[i]);
    }
    }
    for (i = 0; i < 5; i++, ride++) {
    accel = -980.0f;
    Hu3DMotionCalc((s16)lbl_1_bss_118[i].model);
    Hu3DModelObjMtxGet((s16)lbl_1_bss_118[i].model, lbl_1_data_C4[i], mtx);
    MBMasuMtxSet(lbl_1_bss_118[i].masuId, mtx);
    MBMasuPosGet(ride->masuId, &pos);
    if (turnPlayer >= 0) {
    for (j = 0; j < lbl_1_bss_110; j++) {
    PSVECSubtract(&pos, &playerPos[j], &diff);
    if (ride->nearF[j]) {
    if (ride->masuId != lbl_1_bss_114[j]) {
    ride->nearF[j] = 0;
    }
    } else {
    dist = sqrtf(diff.x * diff.x + diff.z * diff.z);
    if (dist < 170.0f
    && (diff.y > 0.0f
    || (playerNo = lbl_1_bss_108[j],
    ((W01PLAYERWORK *)MBPlayerWorkGet(playerNo))->airF == 1))
    && ride->masuId == lbl_1_bss_114[j]) {
    ride->nearF[j] = 1;
    if (ride->unk24 == 0) {
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlDC[i], 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlDC[i], 1.0f);
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlF0[i], 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlF0[i], 1.0f);
    ride->unk24 = 1;
    }
    } else {
    ride->nearF[j] = 0;
    }
    }
    if (ride->nearF[j] && !MBMotionEndCheck((s16)lbl_1_bss_32E4.mdlDC[i])) {
    playerPos[j].y = mtx[1][3];
    if (lbl_1_bss_28) {
    MBPlayerPosSetV(lbl_1_bss_108[j], &playerPos[j]);
    }
    }
    }
    }
    if (MBMotionEndCheck((s16)lbl_1_bss_32E4.mdlDC[i])) {
    ride->unk24 = 0;
    }
    if (ride->unk24 == 0) {
    MBModelPosGet((s16)lbl_1_bss_32E4.mdlDC[i], &pos);
    t = (float)ride->timer++ / (float)ride->timerMax;
    rate = 5.0f + 5.0f * (1.0f + MBSinDeg(360.0f * t));
    dy = ride->pos.y - pos.y;
    accel += 1000.0f * (dy - 2000.0f) / rate;
    ride->velY += 0.016666668f * accel;
    pos.y += 0.016666668f * ride->velY;
    ride->velY *= 0.9f;
    MBModelPosSetV((s16)lbl_1_bss_32E4.mdlDC[i], &pos);
    }
    Hu3DModelObjMtxGet((s16)ride->model, lbl_1_data_8C[i], mtx);
    pos.x = mtx[0][3];
    pos.y = mtx[1][3];
    pos.z = mtx[2][3];
    MBModelPosSetV((s16)lbl_1_bss_32E4.mdl104[i], &pos);
    }
    }
    
    void fn_1_1F18(void)
    {
    int i;
    for (i = 0; i < 5; i++) {
    if (lbl_1_bss_32E4.mdlDC[i] != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdlDC[i]);
    }
    if (lbl_1_bss_32E4.mdlF0[i] != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdlF0[i]);
    }
    if (lbl_1_bss_32E4.mdl104[i] != -1) {
    MBModelKill((s16)lbl_1_bss_32E4.mdl104[i]);
    }
    }
    }
    
    void fn_1_1FF8(int playerNo)
    {
    W01RIDE *ride = lbl_1_bss_118;
    int i;
    
    lbl_1_bss_104 = playerNo;
    lbl_1_bss_108[0] = playerNo;
    lbl_1_bss_108[1] = (s16)MBPlayerOtherGet(playerNo);
    if (lbl_1_bss_108[1] >= 0) {
    lbl_1_bss_110 = 2;
    } else {
    lbl_1_bss_110 = 1;
    }
    for (i = 0; i < lbl_1_bss_110; i++) {
    lbl_1_bss_114[i] = GwPlayer[lbl_1_bss_108[i]].masuId;
    }
    for (i = 0; i < 5; i++, ride++) {
    if (ride->masuId == lbl_1_bss_114[0]) {
    ride->nearF[0] = ride->nearF[1] = 1;
    }
    }
    }
    
    void fn_1_213C(void)
    {
    W01RIDE *ride = lbl_1_bss_118;
    int i;
    
    for (i = 0; i < 5; i++, ride++) {
    ride->nearF[0] = ride->nearF[1] = 0;
    MBModelPosSet(lbl_1_bss_32E4.mdlDC[i], ride->pos.x, ride->pos.y - 2000.0f, ride->pos.z);
    }
    lbl_1_bss_114[0] = lbl_1_bss_114[1] = -1;
    lbl_1_bss_104 = -1;
    }
    
    void fn_1_21F8(int playerNo, s16 masuId)
    {
    if (lbl_1_bss_108[0] == playerNo) {
    lbl_1_bss_114[0] = masuId;
    } else if (lbl_1_bss_108[1] == playerNo) {
    lbl_1_bss_114[1] = masuId;
    }
    }
    
    static inline void W01PlayerAirSet(int playerNo, int airF)
    {
    ((W01PLAYERWORK *)MBPlayerWorkGet(playerNo))->airF = airF;
    }
    
    /* Event on the type 3 spaces with flag 0x3040: the players of each turn group standing on such a space are
    * thrown up by the ride model (mdl68), carried to the space chosen by W01SpaceChoose and dropped there. */
    void fn_1_2240(int playerNo, s16 masuId)
    {
    int i;
    W01RIDE *ride = lbl_1_bss_118;
    
    lbl_1_bss_104 = playerNo;
    lbl_1_bss_108[0] = playerNo;
    lbl_1_bss_108[1] = (s16)MBPlayerOtherGet(playerNo);
    if (lbl_1_bss_108[1] >= 0) {
    lbl_1_bss_110 = 2;
    } else {
    lbl_1_bss_110 = 1;
    }
    for (i = 0; i < lbl_1_bss_110; i++) {
    lbl_1_bss_114[i] = masuId;
    }
    for (i = 0; i < 5; i++, ride++) {
    if (ride->masuId == masuId) {
    ride->nearF[0] = ride->nearF[1] = 0;
    }
    }
    }
    
    void fn_1_2360(void)
    {
    s32 seId[6];
    Mtx mtx;
    HuVecF pos[6];
    s32 modelId;
    u32 flag;
    int i;

    for (i = 0; i < 6; i++) {
        modelId = (s16)MBModelCreate(0xF10008, NULL, FALSE);
        lbl_1_bss_32E4.mdl50[i] = modelId;
        Hu3DMotionCalc(MBModelIDGet(lbl_1_bss_32E4.mdl118));
        Hu3DModelObjMtxGet(MBModelIDGet(lbl_1_bss_32E4.mdl118), lbl_1_data_2C[i], mtx);
        pos[i].x = mtx[0][3];
        pos[i].y = mtx[1][3];
        pos[i].z = mtx[2][3];
        MBModelPosSetV(modelId, &pos[i]);
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 1.0f);
        MBModelAttrSet(modelId, 0x40000001);
        seId[i] = MBAudFXObjEmitterPlay(0x487, &pos[i]);
    }
    for (i = 0; i < 4; i++) {
        modelId = (s16)MBModelCreate(0xF10007, NULL, TRUE);
        lbl_1_bss_32E4.mdl40[i] = modelId;
        MBModelHookSet(lbl_1_bss_32E4.mdl50[i], lbl_1_data_23F, modelId);
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 1.0f);
        MBModelAttrSet(modelId, 0x40000001);
    }
    for (i = 0; i < 4; i++) {
        flag = MBMasuEventBitGet(i + 1, 0x380);
        lbl_1_bss_40[i].pos = pos[i];
        lbl_1_bss_40[i].pos.y += 1000.0f;
        MBModelPosSet(lbl_1_bss_32E4.mdl50[i], lbl_1_bss_40[i].pos.x, lbl_1_bss_40[i].pos.y - 1000.0f,
                      lbl_1_bss_40[i].pos.z);
        lbl_1_bss_40[i].masuId = MBMasuFlagMatchFindPath(-1, flag, 0x380);
        lbl_1_bss_40[i].timerMax = 0xF0;
        lbl_1_bss_40[i].timer = MBRandMod(lbl_1_bss_40[i].timerMax);
        lbl_1_bss_40[i].nearF[0] = lbl_1_bss_40[i].nearF[1] = 0;
        lbl_1_bss_40[i].unk24 = 0;
    }
    lbl_1_bss_3C[0] = lbl_1_bss_3C[1] = -1;
    lbl_1_bss_2C = -1;
}

void fn_1_2724(void)
{
    Mtx mtxA;
    Mtx mtxB;
    Mtx mtxC;
    HuVecF playerPos[2];
    HuVecF modelPos;
    HuVecF masuPos;
    HuVecF diffA;
    HuVecF diffB;
    W01RIDE *ride = lbl_1_bss_40;
    int j;
    int i;
    int turnPlayer;
    int mdlA;
    s16 mdlB;
    int playerNo;
    float accel;
    float rate;
    float t;
    float dy;

    if (lbl_1_bss_2C == -1) {
        turnPlayer = GwSystem.turnPlayerNo;
    } else {
        turnPlayer = lbl_1_bss_2C;
    }
    if (turnPlayer >= 0) {
        lbl_1_bss_30[0] = turnPlayer;
        lbl_1_bss_30[1] = (s16)MBPlayerOtherGet(turnPlayer);
        if (lbl_1_bss_30[1] >= 0) {
            lbl_1_bss_38 = 2;
        } else {
            lbl_1_bss_38 = 1;
        }
        for (i = 0; i < lbl_1_bss_38; i++) {
            MBPlayerPosGet(lbl_1_bss_30[i], &playerPos[i]);
        }
    }
    for (i = 0; i < 4; i++, ride++) {
        MBModelPosGet((s16)lbl_1_bss_32E4.mdl50[i], &modelPos);
        MBMasuPosGet(ride->masuId, &masuPos);
        accel = -980.0f;
        if (turnPlayer >= 0) {
            for (j = 0; j < lbl_1_bss_38; j++) {
                PSVECSubtract(&modelPos, &playerPos[j], &diffA);
                PSVECSubtract(&masuPos, &playerPos[j], &diffB);
                if (ride->nearF[j]) {
                    if (ride->masuId != lbl_1_bss_3C[j]) {
                        ride->nearF[j] = 0;
                        if (j == 0 && lbl_1_bss_38 != 1) {
                            ride->unk24 = 30;
                        }
                    }
                } else {
                    if (sqrtf(diffA.x * diffA.x + diffA.z * diffA.z) < 170.0f
                        && (diffB.y > 0.0f
                            || (playerNo = lbl_1_bss_30[j],
                                ((W01PLAYERWORK *)MBPlayerWorkGet(playerNo))->airF == 1))
                        && ride->masuId == lbl_1_bss_3C[j]) {
                        ride->nearF[j] = 1;
                        accel -= 50000.0f;
                        ride->unk24 = 0;
                    } else {
                        ride->nearF[j] = 0;
                    }
                }
            }
        }
        if (--ride->unk24 <= 0) {
            ride->unk24 = 0;
            t = (float)ride->timer++ / (float)ride->timerMax;
            rate = 5.0f + 5.0f * (1.0f + MBSinDeg(360.0f * t));
            if (ride->nearF[0] || ride->nearF[1]) {
                rate += 10.0f;
            }
            dy = ride->pos.y - modelPos.y;
            accel += 500.0f * (dy - 1000.0f) / rate;
            ride->velY += 0.016666668f * accel;
            modelPos.y += 0.016666668f * ride->velY;
            ride->velY *= 0.9f;
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl50[i], &modelPos);
        }
        Hu3DMotionCalc(mdlA = MBModelIDGet((s16)lbl_1_bss_32E4.mdl50[i]));
        Hu3DModelObjMtxGet(mdlA, lbl_1_data_23F, mtxA);
        mdlB = (s16)MBModelIDGet((s16)lbl_1_bss_32E4.mdl40[i]);
        Hu3DModelObjMtxGet(mdlB, (char *)lbl_1_data_245, mtxB);
        PSMTXConcat(mtxA, mtxB, mtxC);
        MBMasuMtxSet(lbl_1_bss_40[i].masuId, mtxC);
        for (j = 0; j < lbl_1_bss_38; j++) {
            if (ride->nearF[j]) {
                playerPos[j].y = mtxC[1][3];
                if (lbl_1_bss_28) {
                    MBPlayerPosSetV(lbl_1_bss_30[j], &playerPos[j]);
                }
            }
        }
    }
}

void fn_1_2DF4(void)
{
    int i;
    for (i = 0; i < 6; i++) {
        if (lbl_1_bss_32E4.mdl50[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl50[i]);
        }
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_32E4.mdl40[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl40[i]);
        }
    }
}

void fn_1_2EB0(int playerNo)
{
    int i;

    lbl_1_bss_30[0] = playerNo;
    lbl_1_bss_30[1] = (s16)MBPlayerOtherGet(playerNo);
    if (lbl_1_bss_30[1] >= 0) {
        lbl_1_bss_38 = 2;
    } else {
        lbl_1_bss_38 = 1;
    }
    for (i = 0; i < lbl_1_bss_38; i++) {
        lbl_1_bss_3C[i] = GwPlayer[lbl_1_bss_30[i]].masuId;
    }
    lbl_1_bss_2C = playerNo;
    for (i = 0; i < 100; i++) {
        fn_1_2724();
    }
}

void fn_1_2FBC(void)
{
    W01RIDE *ride = lbl_1_bss_40;
    int i;

    for (i = 0; i < 4; i++, ride++) {
        ride->nearF[0] = ride->nearF[1] = 0;
        MBModelPosSet(lbl_1_bss_32E4.mdl50[i], ride->pos.x, ride->pos.y - 1000.0f, ride->pos.z);
    }
    lbl_1_bss_3C[0] = lbl_1_bss_3C[1] = -1;
    lbl_1_bss_2C = -1;
}

void fn_1_3078(int playerNo, s16 masuId)
{
    if (lbl_1_bss_30[0] == playerNo) {
        lbl_1_bss_3C[0] = masuId;
    } else if (lbl_1_bss_30[1] == playerNo) {
        lbl_1_bss_3C[1] = masuId;
    }
}

void fn_1_30C0(int playerNo, s16 masuId)
{
    int i;
    W01RIDE *ride = lbl_1_bss_40;

    lbl_1_bss_2C = playerNo;
    lbl_1_bss_30[0] = playerNo;
    lbl_1_bss_30[1] = (s16)MBPlayerOtherGet(playerNo);
    if (lbl_1_bss_30[1] >= 0) {
        lbl_1_bss_38 = 2;
    } else {
        lbl_1_bss_38 = 1;
    }
    for (i = 0; i < lbl_1_bss_38; i++) {
        lbl_1_bss_3C[i] = masuId;
    }
    for (i = 0; i < 4; i++, ride++) {
        if (ride->masuId == masuId) {
            ride->nearF[0] = ride->nearF[1] = 0;
        }
    }
}

void fn_1_31E0(void)
{
    s32 flag;
    s32 modelId;
    int i;

    modelId = (s16)MBModelCreate(0xF10009, NULL, FALSE);
    lbl_1_bss_32E4.mdl68 = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    for (i = 0; i < 4; i++) {
        flag = MBMasuEventBitGet(i + 1, 0x3040);
        lbl_1_bss_320C[i] = MBMasuFlagMatchFindPath(-1, flag, 0x3040);
    }
    lbl_1_bss_28 = 0;
}

void fn_1_32B8(int playerNo, s16 masuId)
{
    Mtx mtx[4];
    HuVecF pos[4][2];
    Mtx tmpMtx;
    s32 grp[4][2];
    s32 evVal[4][2];
    s32 timer[4][2];
    HuVecF diff[2];
    HuVecF pos44;
    HuVecF tmp38;
    HuVecF pos2c;
    s32 pl2[2];
    s32 pl[2];
    s32 other;
    int mdlId = MBModelIDGet((s16)lbl_1_bss_32E4.mdl68);
    s16 dest;
    s16 gMasu;
    u32 flag;
    int nPl;
    int nGrp;
    int i;
    int j;
    int k;
    float t;
    int done;

    for (i = 0; i < 4; i++) {
        Hu3DModelObjMtxGet(mdlId, lbl_1_data_280[i], mtx[i]);
    }
    MBPlayerStopWait(playerNo);
    other = (s16)MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        nPl = 2;
    } else {
        nPl = 1;
    }
    pl[0] = playerNo;
    pl[1] = other;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        grp[i][0] = grp[i][1] = -1;
        evVal[i][0] = evVal[i][1] = 0;
    }
    nGrp = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        gMasu = GwPlayer[MBPlayerGrpPlayerGet(i)].masuId;
        flag = MBMasuFlagGet(gMasu);
        if ((flag & 0x3040) != 0) {
            grp[nGrp][0] = MBPlayerGrpPlayerGet(i);
            grp[nGrp][1] = (s16)MBPlayerOtherGet(grp[nGrp][0]);
            for (j = 0; j < nPl; j++) {
                evVal[nGrp][j] = MBMasuEventValueGet(flag, 0x3040);
                MBPlayerPosGet(grp[nGrp][j], &pos[nGrp][j]);
                for (k = 0; lbl_1_data_24C[k] >= 0; k++) {
                    MBPlayerCommonMotionCreate(grp[nGrp][j], lbl_1_data_24C[k]);
                }
                MBPlayerPosFixSnapSet(grp[nGrp][j], 0);
            }
            nGrp++;
        }
    }
    MBStatusDispSetAll(FALSE);
    MBCameraFocusPlayerSet(-1);
    for (i = 0; i < nPl; i++) {
        MBPlayerRotateStart(pl[i], 0, 15);
    }
    while (!MBPlayerRotateCheck(pl[0])) {
        HuPrcVSleep();
    }
    MBMasuPosGet(masuId, &pos2c);
    for (i = 0; i < nPl; i++) {
        MBPlayerPosGet(pl[i], &tmp38);
        PSVECSubtract(&tmp38, &pos2c, &diff[i]);
    }
    for (i = 0; i < nPl; i++) {
        MBPlayerMotionShiftSet(pl[i], 0x14, 0.0f, 8.0f, 0x40000001);
    }
    MBCameraPosViewSet(NULL, NULL, NULL, 3200.0f, -1.0f, 60);
    HuPrcSleep(120);
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl68, 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl68, 1.0f);
    MBAudFXPlay(0x484);
    for (i = 0; i < nPl; i++) {
        MBPlayerMotionShiftSet(pl[i], 1, 0.0f, 8.0f, 0x40000001);
    }
    for (i = 0; (u32)i <= 0x24; i++) {
        t = i / 36.0f;
        for (j = 0; j < nGrp; j++) {
            for (k = 0; k < nPl; k++) {
                pos44.x = pos[j][k].x;
                pos44.y = pos[j][k].y + 100.0f * (20.0f * MBSinDeg(90.0f * t));
                pos44.z = pos[j][k].z;
                MBPlayerPosSetV(grp[j][k], &pos44);
                if (i == 0) {
                    CharFXPlay(GwPlayer[grp[j][k]].charNo, 0x1FE);
                    omVibrate(grp[j][k], 20, 4, 4);
                }
            }
        }
        Hu3DMotionCalc(mdlId);
        for (j = 0; j < 4; j++) {
            Hu3DModelObjMtxGet(mdlId, lbl_1_data_280[j], tmpMtx);
            MBMasuMtxSet(lbl_1_bss_320C[j], tmpMtx);
        }
        HuPrcVSleep();
    }
    lbl_1_bss_28 = 1;
    pl2[0] = pl2[1] = -1;
    for (i = 0; i < nGrp; i++) {
        MBWipeSpecialFadeInCreate(1, 60);
        if (i == 0) {
            MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl68, 0.0f);
            MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl68, 0.0f);
            for (j = 0; j < 4; j++) {
                MBMasuMtxSet(lbl_1_bss_320C[j], mtx[j]);
            }
        }
        if (pl2[0] != -1) {
            for (j = 0; j < nPl; j++) {
                MBPlayerMotionShiftSet(pl2[j], 1, 0.0f, 8.0f, 0x40000001);
            }
        }
        dest = W01SpaceChoose(grp[i][0], GwPlayer[grp[i][0]].masuId);
        flag = MBMasuFlagGet(dest);
        MBMasuPosGet(dest, &pos2c);
        MBCameraMasuViewSet(dest, NULL, NULL, 2400.0f, -1.0f, -1);
        MBPlayerPosFix(grp[i][0], dest, 1);
        for (j = 0; j < nPl; j++) {
            PSVECAdd(&pos2c, &diff[j], &pos[i][j]);
            if ((flag & 0x380) != 0 || (flag & 0x38000) != 0) {
                pos[i][j].y -= 200.0f;
            }
            MBPlayerPosSet(grp[i][j], pos[i][j].x, 1000.0f + pos[i][j].y, pos[i][j].z);
            MBPlayerMotionSet(grp[i][j], 0xB, 0x40000001);
            timer[i][j] = (int)(-1.0f * (j * 10));
            W01PlayerAirSet(grp[i][j], 0);
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        HuPrcVSleep();
        if ((flag & 0x380) != 0) {
            fn_1_30C0(grp[i][0], dest);
        } else if ((flag & 0x38000) != 0) {
            fn_1_2240(grp[i][0], dest);
        }
        do {
            for (j = 0, done = 0; j < nPl; j++) {
                timer[i][j]++;
                if (timer[i][j] >= 0) {
                    t = timer[i][j] / 18.0f;
                    if (t >= 1.0f) {
                        t = 1.0f;
                        done++;
                    }
                    pos44.x = pos[i][j].x;
                    pos44.y = pos[i][j].y + 100.0f * (10.0f * MBCosDeg(90.0f * t));
                    pos44.z = pos[i][j].z;
                    MBPlayerPosSetV(grp[i][j], &pos44);
                }
            }
            if (done >= nPl) {
                break;
            }
            HuPrcVSleep();
        } while (TRUE);
        for (j = 0; j < nPl; j++) {
            MBPlayerPosSetV(grp[i][j], &pos[i][j]);
            GwPlayer[grp[i][j]].masuId = dest;
            pl2[j] = grp[i][j];
            W01PlayerAirSet(grp[i][j], 1);
            MBPlayerPosFixSnapSet(grp[i][j], 1);
        }
        HuPrcSleep(90);
    }
    MBWipeSpecialFadeInCreate(1, 60);
    if (pl2[0] != -1) {
        for (j = 0; j < nPl; j++) {
            MBPlayerMotionShiftSet(pl2[j], 1, 0.0f, 8.0f, 0x40000001);
        }
    }
    MBCameraFocusPlayerSet(playerNo);
    MBCameraViewWarp(playerNo, 1);
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcVSleep();
    for (i = 0; i < nGrp; i++) {
        for (j = 0; j < nPl; j++) {
            for (k = 0; lbl_1_data_24C[k] >= 0; k++) {
                MBPlayerCommonMotionKill(grp[i][j], lbl_1_data_24C[k]);
            }
        }
    }
    lbl_1_bss_28 = 0;
}

void fn_1_4178(void)
{
    if (lbl_1_bss_32E4.mdl68 != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl68);
    }
}

s16 W01SpaceChoose(int playerNo, s16 masuId)
{
    s16 list[256];
    int id;
    s16 a;
    s16 b;
    s16 tmp;
    u32 flag;
    int cnt;
    int i;

    cnt = 0;
    for (i = 1; i < MBMasuNumGet(); i++) {
        id = i;
        if (id == masuId) {
            continue;
        }
        if ((MBMasuFlagGet(id) & MBBranchMoveFlagGet()) != 0) {
            continue;
        }
        if (MBCapsuleImageTypeGet(id) == 1 || MBCapsuleImageTypeGet(id) == 2) {
            continue;
        }
        if (MBMasuTypeGet(id) != 1 && MBMasuTypeGet(id) != 2) {
            continue;
        }
        flag = MBMasuFlagGet(id);
        if ((flag & 0x3040) != 0) {
            continue;
        }
        list[cnt] = id;
        cnt++;
    }
    if (cnt <= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            id = i;
            if (id == masuId) {
                continue;
            }
            if ((MBMasuFlagGet(id) & MBBranchMoveFlagGet()) != 0) {
                continue;
            }
            if (MBCapsuleImageTypeGet(id) == 2) {
                continue;
            }
            if (MBMasuTypeGet(id) != 1 && MBMasuTypeGet(id) != 2) {
                continue;
            }
            flag = MBMasuFlagGet(id);
            if ((flag & 0x3040) != 0) {
                continue;
            }
            list[cnt] = id;
        cnt++;
        }
    }
    if (cnt <= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            id = i;
            if (id == masuId) {
                continue;
            }
            if ((MBMasuFlagGet(id) & MBBranchMoveFlagGet()) != 0) {
                continue;
            }
            if (playerNo >= 0 && (MBCapsuleImageTypeGet(id) == 1 || MBCapsuleImageTypeGet(id) == 2)
                && playerNo != MBCapsuleMasuPlayerGet(id)) {
                continue;
            }
            if (MBMasuTypeGet(id) != 1 && MBMasuTypeGet(id) != 2) {
                continue;
            }
            flag = MBMasuFlagGet(id);
            if ((flag & 0x3040) != 0) {
                continue;
            }
            list[cnt] = id;
        cnt++;
        }
    }
    if (cnt <= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            id = i;
            if (id == masuId) {
                continue;
            }
            if ((MBMasuFlagGet(id) & MBBranchMoveFlagGet()) != 0) {
                continue;
            }
            if (MBMasuTypeGet(id) != 1 && MBMasuTypeGet(id) != 2) {
                continue;
            }
            flag = MBMasuFlagGet(id);
            if ((flag & 0x3040) != 0) {
                continue;
            }
            list[cnt] = id;
        cnt++;
        }
    }
    if (cnt <= 0) {
        return MBRandMod(MBMasuNumGet() - 1) + 1;
    }
    for (i = 0; i < cnt * 10; i++) {
        a = i % cnt;
        b = MBRandMod(cnt);
        tmp = list[a];
        list[a] = list[b];
        list[b] = tmp;
    }
    return list[MBRandMod(cnt)];
}

void fn_1_4574(void)
{
    s32 modelId = (s16)MBModelCreate(0xF1000A, NULL, FALSE);
    lbl_1_bss_32E4.mdl6C = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
}

static inline void W01CoinAddGrp(int grp, int num)
{
    MBCoinAddExec(0, grp, num, 1, TRUE, FALSE, TRUE, TRUE, 1, 1);
}

static inline s16 W01CoinDispCreate(int playerNo, int coin)
{
    return MBCoinDispPlayerCreate(0, playerNo, coin, 1, FALSE);
}

static inline void W01CoinAddPlayer(int playerNo, int num)
{
    MBCoinAddProcExec(0, playerNo, num, 1, TRUE, TRUE, FALSE, TRUE);
}

static inline void W01StarAddPlayer(int playerNo, int num)
{
    MBCoinAddProcExec(1, playerNo, num, 1, TRUE, TRUE, FALSE, TRUE);
}

static inline void W01StarAddGrp(int grp)
{
    MBCoinAddExec(1, grp, 1, 1, TRUE, FALSE, FALSE, TRUE, 1, 1);
}

/* Event on the type 8 spaces (flag 0x8): the turn group (one player, or two in team mode) is put into a small
 * arena where the players walk by stick and collect coins and Star pieces for 10 seconds (bss_1EF4 state,
 * fn_1_6C3C/W01OverlapResolve per frame). A big collection (bss_8 >= 20) in party mode offers a Star instead of
 * coins. Shortened to a plain random coin gain when GwSystem.mgComDispF is clear and the player is human. */
void fn_1_45E4(int playerNo, s16 masuId)
{
    s32 coinSched[20];
    s32 starSched[5];
    HuVecF playerPos[2];
    s32 delay[3];
    s32 timer[3];
    s32 state[3];
    float coinScale[3];
    HuVecF diff;
    HuVecF pos;
    HuVecF camTarget;
    HuVecF camRot;
    float zoom;
    W01FREEPLAYER *player;
    int other;
    int i;
    int choice;
    int done;
    int frame;
    int coinIdx;
    int starIdx;
    int countdown;
    int winId;
    int mesId;
    int sec;
    float t;
    float mt;
    float speed;

    MBPlayerStopWait(playerNo);
    other = MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        lbl_1_bss_218 = 2;
    } else {
        lbl_1_bss_218 = 1;
    }
    lbl_1_bss_21C[0] = playerNo;
    lbl_1_bss_21C[1] = other;
    for (i = 0; i < lbl_1_bss_218; i++) {
        MBPlayerRotateStart(lbl_1_bss_21C[i], 180, 15);
    }
    while (!MBPlayerRotateCheck(lbl_1_bss_21C[0])) {
        HuPrcVSleep();
    }
    zoom = MBCameraZoomGet();
    MBCameraRotGet(&camRot);
    MBCameraPosTargetGet(&camTarget);
    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), TRUE);
    MBModelDispSet((s16)lbl_1_bss_32CC[0], TRUE);
    MBModelRotSet((s16)lbl_1_bss_32CC[0], 0.0f, 0.0f, 0.0f);
    MBModelPosSetV((s16)lbl_1_bss_32CC[0], &lbl_1_data_298);
    MBMotionShiftSet((s16)lbl_1_bss_32CC[0], 1, 0.0f, 8.0f, 0x40000001);
    HuPrcVSleep();
    MBAudFXPosPlay(0x430, &lbl_1_data_298);
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl6C, 1.0f);
    while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl6C)) {
        HuPrcVSleep();
    }
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
    MBAudFXPlay(0x33A);
    winId = MBWinCreate(1, 0x130000, 12);
    MBWinWait(winId);
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo) != 0) {
        MBWipeSpecialFadeInCreate(1, 60);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32CC[0], FALSE);
        for (i = 0; i < lbl_1_bss_218; i++) {
            MBPlayerRotYSet(lbl_1_bss_21C[i], 0.0f);
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        if (GWTeamFGet()) {
            if (MBRandMod(100) < 10) {
                W01StarAddGrp(MBPlayerGrpGet(playerNo));
            } else {
                lbl_1_bss_8 = MBRandMod(5) + 15;
                W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
            }
        } else {
            lbl_1_bss_8 = MBRandMod(7) + 10;
            W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
        }
        for (i = 0; i < lbl_1_bss_218; i++) {
            MBPlayerMotionShiftSet(lbl_1_bss_21C[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[lbl_1_bss_21C[i]].charNo, 0x201);
        }
        while (!MBPlayerMotionEndCheck(lbl_1_bss_21C[0])) {
            HuPrcVSleep();
        }
    } else {
        for (i = 0; i < lbl_1_bss_218; i++) {
            MBPlayerPosFixSnapSet(lbl_1_bss_21C[i], 0);
        }
        MBWipeSpecialFadeInCreate(1, 60);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
        coinIdx = 0;
        starIdx = 0;
        for (i = 0; i < 20; i++) {
            coinSched[i] = ((u32)(i * 360)) / 20;
        }
        for (i = 0; i < 5; i++) {
            starSched[i] = ((u32)(i * 360)) / 5;
        }
        for (i = 0; i < 3; i++) {
            MBModelDispSet((s16)lbl_1_bss_32CC[i], TRUE);
            MBModelRotSet((s16)lbl_1_bss_32CC[i], 0.0f, 90.0f, 0.0f);
            MBModelPosSetV((s16)lbl_1_bss_32CC[i], &lbl_1_data_2A4);
            MBMotionShiftSet((s16)lbl_1_bss_32CC[i], 2, 0.0f, 8.0f, 0x40000001);
            delay[i] = i * 20;
            timer[i] = 0;
            state[i] = 0;
            speed = 3.5f - 0.3f * i;
            coinScale[i] = (u32)(60.0f * speed);
        }
        player = lbl_1_bss_1EF4;
        for (i = 0; i < lbl_1_bss_218; i++, player++) {
            MBPlayerPosGet(lbl_1_bss_21C[i], &playerPos[i]);
            player->pos = *(HuVecF *)lbl_1_data_11C;
            if (lbl_1_bss_218 > 1) {
                player->pos.x += lbl_1_data_290[i];
            }
            player->state = 0;
            player->angle = 180.0f;
            player->stateTimer = -1;
            MBPlayerPosSetV(lbl_1_bss_21C[i], &player->pos);
            MBPlayerCommonMotionCreate(lbl_1_bss_21C[i], 0xB);
        }
        fn_1_61DC();
        fn_1_7680();
        lbl_1_bss_8 = 0;
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != lbl_1_bss_21C[0] && i != lbl_1_bss_21C[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        MBCameraFocusPlayerSet(-1);
        MBCameraPosViewSet(&lbl_1_data_2D4, lbl_1_data_2E4, NULL, lbl_1_data_2E0, -1.0f, -1);
        MBWipeSpecialFadeOutCreate(1, 60);
        do {
            done = 0;
            for (i = 0; i < 3; i++) {
                switch (state[i]) {
                    case 0:
                        if (--delay[i] < 0) {
                            state[i] = 1;
                        }
                        break;
                    case 1:
                        t = (float)timer[i] / coinScale[i];
                        if (t >= 1.0f) {
                            state[i] = 2;
                            timer[i] = 0;
                            MBMotionShiftSet((s16)lbl_1_bss_32CC[i], 3, 0.0f, 4.0f, FALSE);
                        }
                        diff.x = lbl_1_data_2B0[i].x - lbl_1_data_2A4.x;
                        diff.y = lbl_1_data_2B0[i].y - lbl_1_data_2A4.y;
                        diff.z = lbl_1_data_2B0[i].z - lbl_1_data_2A4.z;
                        pos.x = lbl_1_data_2A4.x + diff.x * t;
                        pos.y = lbl_1_data_2A4.y + diff.y * t;
                        pos.z = lbl_1_data_2A4.z + diff.z * t;
                        MBModelPosSetV((s16)lbl_1_bss_32CC[i], &pos);
                        timer[i]++;
                        mt = MBMotionTimeGet((s16)lbl_1_bss_32CC[i]);
                        if (30.0f == mt || mt == MBMotionMaxTimeGet((s16)lbl_1_bss_32CC[i]) - 2.0f) {
                            MBAudFXPlay(0x337);
                        }
                        break;
                    case 2:
                        t = (float)timer[i] / 24.0f;
                        if (t >= 1.0f) {
                            state[i] = 3;
                            timer[i] = 0;
                            MBMotionShiftSet((s16)lbl_1_bss_32CC[i], 1, 0.0f, 8.0f, 0x40000001);
                            (&lbl_1_bss_32CC[i])[3] = 1;
                            MBAudFXPlay(0x337);
                        }
                        MBModelRotSet((s16)lbl_1_bss_32CC[i], 0.0f, 90.0f * MBCosDeg(90.0f * t), 0.0f);
                        timer[i]++;
                        break;
                    case 3:
                        done++;
                        break;
                }
            }
            if (done >= 3) {
                break;
            }
            HuPrcVSleep();
        } while (TRUE);
        HuPrcSleep(10);
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130002, 12);
        MBWinWait(winId);
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130003, 12);
        MBWinWait(winId);
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130004, 12);
        MBWinWait(winId);
        countdown = 600;
        sec = 10;
        HuSprGrpDrawNoSet(GMesGet(mesId = GMesCreate(1, sec, -1, -1))->grpId[0], 0x20);
        HuPrcVSleep();
        winId = MBWinCreateHelp(0x130024);
        MBWinPadTrigInsertMesSet(winId, 3, 0);
        MBWinPosSet(winId, 253, 376);
        for (i = 0; i < 3; i++) {
            MBMotionShiftSet((s16)lbl_1_bss_32CC[i], 4, 0.0f, 4.0f, 0x40000001);
            MBMotionSpeedSet((s16)lbl_1_bss_32CC[i], lbl_1_data_2FC[i]);
        }
        frame = 0;
        while (TRUE) {
            if (mesId == -1) {
                if (winId != -1) {
                    MBWinKill(winId);
                    winId = -1;
                }
                break;
            }
            if (coinIdx < 20 && frame == coinSched[coinIdx]) {
                fn_1_6944(0, coinIdx);
                coinIdx++;
                if (coinIdx >= 20) {
                    for (i = 0; i < 3; i++) {
                        MBMotionShiftSet((s16)lbl_1_bss_32CC[i], 1, 0.0f, 4.0f, 0x40000001);
                        MBMotionSpeedSet((s16)lbl_1_bss_32CC[i], 1.0f);
                    }
                }
            }
            if (starIdx < 5 && frame == starSched[starIdx]) {
                fn_1_6944(1, starIdx);
                starIdx++;
            }
            player = lbl_1_bss_1EF4;
            for (i = 0; i < lbl_1_bss_218; i++, player++) {
                fn_1_6C3C(i, lbl_1_bss_21C[i]);
                W01OverlapResolve(lbl_1_bss_218);
                MBPlayerPosSetV(lbl_1_bss_21C[i], &player->pos);
                MBPlayerRotYSet(lbl_1_bss_21C[i], player->angle);
            }
            fn_1_6350(lbl_1_bss_218);
            fn_1_77A8();
            if (countdown >= 0) {
                countdown--;
                if (countdown >= 0) {
                    GMesDispSet((s16)mesId, 1, (s16)((countdown + 59) / 60));
                } else if (mesId >= 0) {
                    GMesDispSet((s16)mesId, 2, -1);
                    mesId = -1;
                }
            }
            frame++;
            HuPrcVSleep();
        }
        if (winId != -1) {
            MBWinKill(winId);
            winId = -1;
        }
        if (mesId >= 0) {
            GMesDispSet((s16)mesId, 2, -1);
            mesId = -1;
        }
        for (i = 0; i < lbl_1_bss_218; i++) {
            MBPlayerMotIdleSet(lbl_1_bss_21C[i]);
        }
        HuPrcSleep(30);
        MBWipeSpecialFadeInCreate(1, 60);
        for (i = 0; i < 3; i++) {
            MBModelDispSet((s16)lbl_1_bss_32CC[i], FALSE);
        }
        fn_1_68B0();
        fn_1_7B98();
        for (i = 0; i < lbl_1_bss_218; i++) {
            MBPlayerPosSetV(lbl_1_bss_21C[i], &playerPos[i]);
            MBPlayerRotYSet(lbl_1_bss_21C[i], 0.0f);
            MBPlayerCommonMotionKill(lbl_1_bss_21C[i], 0xB);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != lbl_1_bss_21C[0] && i != lbl_1_bss_21C[1]) {
                MBPlayerDispSet(i, TRUE);
            }
        }
        if (lbl_1_bss_8 >= 20 && GWPartyGet() != 0) {
            MBModelDispSet((s16)lbl_1_bss_32CC[0], TRUE);
            MBModelRotSet((s16)lbl_1_bss_32CC[0], 0.0f, 0.0f, 0.0f);
            MBModelPosSetV((s16)lbl_1_bss_32CC[0], &lbl_1_data_298);
            MBMotionSet((s16)lbl_1_bss_32CC[0], 1, 0x40000001);
            MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl6C, MBMotionMaxTimeGet((s16)lbl_1_bss_32E4.mdl6C));
            MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl6C, 0.0f);
            for (i = 0; i < lbl_1_bss_218; i++) {
                MBPlayerRotYSet(lbl_1_bss_21C[i], 180.0f);
            }
        }
        MBCameraPosViewSet(&camTarget, &camRot, NULL, 2500.0f, -1.0f, -1);
        MBWipeSpecialFadeOutCreate(1, 60);
        if (lbl_1_bss_8 != 0) {
            if (GWPartyGet() != 0) {
                if (lbl_1_bss_8 >= 20) {
                    MBAudFXPlay(0x339);
                    winId = MBWinCreate(1, 0x130005, 12);
                    MBWinWait(winId);
                    do {
                        MBAudFXPlay(0x33A);
                        winId = MBWinCreateChoice(2, 0x130006, 12, 0);
                        MBWinChoiceGet(winId);
                        if (GwPlayer[playerNo].comF) {
                            MBComChoiceUpSet();
                        }
                        MBWinWait(winId);
                        choice = MBWinChoiceGet(winId);
                    } while (choice == 2);
                    if (choice < 0 || choice == 1) {
                        MBAudFXPlay(0x33A);
                        winId = MBWinCreate(1, 0x130008, 12);
                        MBWinWait(winId);
                        for (i = 0; i < lbl_1_bss_218; i++) {
                            MBPlayerRotateStart(lbl_1_bss_21C[i], 0, 15);
                        }
                        while (!MBPlayerRotateCheck(lbl_1_bss_21C[0])) {
                            HuPrcVSleep();
                        }
                        W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
                        for (i = 0; i < lbl_1_bss_218; i++) {
                            MBPlayerMotionShiftSet(lbl_1_bss_21C[i], 9, 0.0f, 8.0f, 0);
                            CharFXPlay(GwPlayer[lbl_1_bss_21C[i]].charNo, 0x201);
                        }
                        while (!MBPlayerMotionEndCheck(lbl_1_bss_21C[0])) {
                            HuPrcVSleep();
                        }
                    } else {
                        MBAudFXPlay(0x33A);
                        winId = MBWinCreate(1, 0x130007, 12);
                        MBWinWait(winId);
                        for (i = 0; i < lbl_1_bss_218; i++) {
                            MBPlayerRotateStart(lbl_1_bss_21C[i], 0, 15);
                        }
                        while (!MBPlayerRotateCheck(lbl_1_bss_21C[0])) {
                            HuPrcVSleep();
                        }
                        MBMotionShiftSet((s16)lbl_1_bss_32CC[0], 4, 0.0f, 4.0f, FALSE);
                        MBMotionSpeedSet((s16)lbl_1_bss_32CC[0], 1.0f);
                        MBMotionTimeSet((s16)lbl_1_bss_32CC[0], 0.0f);
                        HuPrcSleep(40);
                        MBMotionSpeedSet((s16)lbl_1_bss_32CC[0], 0.0f);
                        if (lbl_1_bss_218 == 1) {
                            MBStarGetExec(playerNo);
                        } else if (lbl_1_bss_218 == 2) {
                            MBStarGetTeamExec(MBPlayerGrpGet(playerNo));
                        }
                        MBMotionShiftSet((s16)lbl_1_bss_32CC[0], 1, 0.0f, 4.0f, 0x40000001);
                        HuPrcSleep(10);
                    }
                } else {
                    W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
                    for (i = 0; i < lbl_1_bss_218; i++) {
                        MBPlayerMotionShiftSet(lbl_1_bss_21C[i], 9, 0.0f, 8.0f, 0);
                        CharFXPlay(GwPlayer[lbl_1_bss_21C[i]].charNo, 0x201);
                    }
                    while (!MBPlayerMotionEndCheck(lbl_1_bss_21C[0])) {
                        HuPrcVSleep();
                    }
                }
            } else {
                W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
                for (i = 0; i < lbl_1_bss_218; i++) {
                    MBPlayerMotionShiftSet(lbl_1_bss_21C[i], 9, 0.0f, 8.0f, 0);
                    CharFXPlay(GwPlayer[lbl_1_bss_21C[i]].charNo, 0x201);
                }
                while (!MBPlayerMotionEndCheck(lbl_1_bss_21C[0])) {
                    HuPrcVSleep();
                }
            }
        }
    }
    MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), FALSE);
  while (!MBStatusMoveCheck(MBPlayerGrpGet(playerNo))) {
        HuPrcVSleep();
    }
    MBStatusDispSetAll(TRUE);
    HuPrcSleep(10);
}

void fn_1_6198(void)
{
    if (lbl_1_bss_32E4.mdl6C != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl6C);
    }
}

void fn_1_61DC(void)
{
    W01COIN *coin = lbl_1_bss_2094;
    int i;

    for (i = 0; i < 20; i++, coin++) {
        coin->obj = MBCoinObjCreate2();
        coin->active = 0;
        coin->dispF = 0;
        coin->timer = -1;
        coin->landed = 0;
        coin->type = 0;
        MBCoinMdlDispSet(coin->obj, coin->dispF);
        coin->shadowMdl = MBModelCreate(0xF10024, NULL, TRUE);
        MBModelLayerSet(coin->shadowMdl, 3);
        MBModelDispSet(coin->shadowMdl, FALSE);
    }
    for (i = 0; i < 5; i++, coin++) {
        coin->obj = MBModelCreate(0xF10025, NULL, TRUE);
        coin->active = 0;
        coin->dispF = 0;
        coin->timer = -1;
        coin->landed = 0;
        coin->type = 1;
        MBModelDispSet(coin->obj, coin->dispF);
        coin->shadowMdl = MBModelCreate(0xF10024, NULL, TRUE);
        MBModelLayerSet(coin->shadowMdl, 3);
        MBModelDispSet(coin->shadowMdl, FALSE);
    }
}

void fn_1_6350(int arg)
{
    W01COIN *coin = lbl_1_bss_2094;
    W01FREEPLAYER *player;
    HuVecF diff;
    int list[8];
    int i;
    int j;
    int n;
    int pick;
    float dist;

    for (i = 0; i < 25; i++, coin++) {
        if (coin->active == 0) {
            continue;
        }
        coin->vel.y += -16.333334f;
        coin->pos.x += (1.0f / 60.0f) * coin->vel.x;
        coin->pos.y += 2.0f * ((1.0f / 60.0f) * coin->vel.y);
        coin->pos.z += (1.0f / 60.0f) * coin->vel.z;
        coin->rot.y += 3.0f;
        if (coin->rot.y >= 360.0f) {
            coin->rot.y -= 360.0f;
        }
        if (coin->pos.y < 50.0f + lbl_1_data_11C[1] && coin->vel.y < 0.0f) {
            coin->vel.y = 0.3f * -coin->vel.y;
            coin->vel.x = coin->vel.z = 0.0f;
            coin->pos.y = 50.0f + lbl_1_data_11C[1];
            if (coin->timer < 0) {
                if (coin->type == 0) {
                    coin->timer = 120;
                    MBAudFXPlay(5);
                } else if ((coin->type = 1) != 0) {
                    coin->timer = 120;
                }
            }
        }
        if (coin->timer > 0) {
            if ((u32)coin->timer < 60) {
                if (coin->type == 0) {
                    MBCoinMdlDispSet(coin->obj, (coin->timer & 4) != 0);
                } else if (coin->type == 1) {
                    MBModelDispSet(coin->obj, (coin->timer & 4) != 0);
                }
            }
            if (--coin->timer == 0) {
                coin->active = 0;
                if (coin->type == 0) {
                    MBCoinMdlDispSet(coin->obj, FALSE);
                } else if (coin->type == 1) {
                    MBModelDispSet(coin->obj, FALSE);
                }
                MBModelDispSet(coin->shadowMdl, FALSE);
                continue;
            }
        }
        if (coin->active != 0) {
            if (coin->type == 0) {
                MBCoinMdlPosSetV(coin->obj, &coin->pos);
                MBCoinMdlRotSetV(coin->obj, &coin->rot);
            } else if (coin->type == 1) {
                MBModelPosSetV(coin->obj, &coin->pos);
                MBModelRotSetV(coin->obj, &coin->rot);
            }
        }
        MBModelPosSet(coin->shadowMdl, coin->pos.x, lbl_1_data_11C[1], coin->pos.z);
        j = 0;
        for (n = 0; j < arg; j++) {
            player = &lbl_1_bss_1EF4[j];
            PSVECSubtract(&player->pos, &coin->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 100.0f && (player->state <= 1 || player->state >= 6)) {
                list[n++] = j;
            }
        }
        if (n == 0) {
            continue;
        }
        pick = list[MBRandMod(n)];
        player = &lbl_1_bss_1EF4[pick];
        if (coin->type == 0) {
            coin->active = 0;
            MBCoinCollectEffCreate(&coin->pos);
            lbl_1_bss_8++;
            MBCoinMdlDispSet(coin->obj, FALSE);
            MBModelDispSet(coin->shadowMdl, FALSE);
        } else if (coin->type == 1) {
            if (player->state <= 1 && coin->landed == 0) {
                coin->vel.y = 500.0f + 100.0f * (2.0f * W01_RAND01());
                coin->vel.x = coin->vel.z = 0.0f;
                coin->pos.y = 50.0f + player->pos.y;
                coin->timer = 60;
                coin->landed = 1;
                player->state = 3;
            }
        }
    }
}

void fn_1_68B0(void)
{
    W01COIN *coin = lbl_1_bss_2094;
    int i;

    for (i = 0; i < 20; i++, coin++) {
        MBCoinMdlNumDec(coin->obj);
        MBModelKill(coin->shadowMdl);
    }
    for (i = 0; i < 5; i++, coin++) {
        MBModelKill(coin->obj);
        MBModelKill(coin->shadowMdl);
    }
}

void fn_1_6944(int type, int idx)
{
    W01COIN *coin;
    HuVecF pos;

    if (type == 0) {
        coin = &lbl_1_bss_2094[idx];
    } else if (type == 1) {
        coin = &lbl_1_bss_2094[idx + 20];
    }
    coin->active = 1;
    coin->slot = MBRandMod(3);
    MBModelPosGet(lbl_1_bss_32CC[coin->slot], &pos);
    coin->pos = pos;
    coin->vel.y = 500.0f + 100.0f * (2.0f * W01_RAND01());
    coin->vel.x = 100.0f * (2.0f * W01_RAND01() - 1.0f);
    coin->vel.z = 400.0f + 100.0f * (2.0f * W01_RAND01());
    coin->rot.x = coin->rot.z = 0.0f;
    coin->rot.y = MBRandMod(360);
    if (type == 0) {
        MBCoinMdlPosSetV(coin->obj, &coin->pos);
        MBCoinMdlRotSetV(coin->obj, &coin->rot);
        MBCoinMdlDispSet(coin->obj, TRUE);
    } else if (type == 1) {
        MBModelPosSetV(coin->obj, &coin->pos);
        MBModelRotSetV(coin->obj, &coin->rot);
        MBModelDispSet(coin->obj, TRUE);
    }
    MBModelDispSet(coin->shadowMdl, TRUE);
    MBModelPosSet(coin->shadowMdl, coin->pos.x, lbl_1_data_11C[1], coin->pos.z);
    fn_1_7C24(&pos, 3);
}

/* COM move decision in the area: aims at the next grid cell of the route; out receives the stick x/y. */
void fn_1_6C3C(int idx, int playerNo)
{
    float stk[4];
    float stkX;
    float stkY;
    float len;
    float speed;
    float mag;
    W01FREEPLAYER *player = &lbl_1_bss_1EF4[idx];
    s16 motNo = -1;
    u32 attr;

    switch (player->state) {
        case 0:
        case 1:
            if (!((GWPLAYER *)((u8 *)GwPlayer + playerNo * 0x110))->comF) {
                stk[0] = MBPadStkX2(playerNo);
                stk[1] = MBPadStkY2(playerNo);
            } else {
                fn_1_8DC4(idx, playerNo, stk);
            }
            stkX = stk[0];
            stkY = -stk[1];
            len = sqrtf(stkX * stkX + stkY * stkY);
            if (len > 0.0f) {
                stkX /= len;
                stkY /= len;
                if (len > 64.0f) {
                    len = 64.0f;
                }
                speed = (7000.0f * len) / 64.0f;
                player->vel.x += 0.016666668f * (stkX * speed);
                player->vel.z += 0.016666668f * (stkY * speed);
                mag = sqrtf(player->vel.x * player->vel.x + player->vel.z * player->vel.z);
                if (mag != 0.0f) {
                    player->vel.x /= mag;
                    player->vel.z /= mag;
                    if (mag > 500.0f) {
                        mag = 500.0f;
                    }
                    player->vel.x *= mag;
                    player->vel.z *= mag;
                }
                player->angle = MBAngleEaseOut(player->angle,
                                               180.0 * (atan2(player->vel.x, player->vel.z) / 3.141592653589793),
                                               0.2f);
                motNo = 3;
                attr = 0x40000001;
                player->state = 1;
            } else {
                player->vel.x = player->vel.z = 0.0f;
                motNo = 1;
                attr = 0x40000001;
                player->state = 0;
            }
            break;
        case 3:
            MBPlayerMotionShiftSet(playerNo, 4, 0.0f, 8.0f, 0);
            player->state = 4;
            player->stateTimer = 25;
            player->vel.x = player->vel.z = 0.0f;
            omVibrate(playerNo, 20, 4, 4);
            break;
        case 4:
            if (--player->stateTimer <= 0) {
                player->state = 6;
                player->stateTimer = 90;
                MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
            }
            break;
        case 6:
            if ((u32)player->stateTimer < 30) {
                player->state = 0;
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
            }
            break;
    }
    if (player->stateTimer != -1 && player->state >= 6) {
        MBPlayerDispSet(playerNo, (player->stateTimer & 4) != 0);
        player->stateTimer--;
    }
    if (player->stateTimer <= -1) {
        MBPlayerDispSet(playerNo, TRUE);
        player->stateTimer = -1;
    }
    player->pos.x += 0.016666668f * player->vel.x;
    player->pos.z += 0.016666668f * player->vel.z;
    player->vel.x *= 0.95f;
    player->vel.z *= 0.95f;
    if (motNo >= 0 && MBMotionShiftIDGet(MBPlayerModelGet(playerNo)) < 0) {
        MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 8.0f, attr);
    }
}

void W01OverlapResolve(int arg)
{
    int i = 0;
    while (W01OverlapStep(arg) != 0 && i < 50) {
        i++;
    }
}

/* One pass of overlap separation between area players (less than 100 apart), then clamp to radius 425. */
int W01OverlapStep(int num)
{
    HuVecF push[8];
    HuVecF diff;
    W01FREEPLAYER *a;
    W01FREEPLAYER *b;
    int moved = 0;
    int i;
    int j;
    float dist;
    float amount;
    float minAmount = 0.0001f;

    for (i = 0; i < num; i++) {
        push[i].x = push[i].y = push[i].z = 0.0f;
    }
    for (i = 0; i < num; i++) {
        a = &lbl_1_bss_1EF4[i];
        for (j = i + 1; j < num; j++) {
            b = &lbl_1_bss_1EF4[j];
            PSVECSubtract(&a->pos, &b->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 100.0f) {
                PSVECNormalize(&diff, &diff);
                amount = 0.5f * (100.0f - dist) + minAmount;
                PSVECScale(&diff, &diff, amount);
                PSVECAdd(&push[i], &diff, &push[i]);
                PSVECSubtract(&push[j], &diff, &push[j]);
                moved++;
            }
        }
    }
    for (i = 0; i < num; i++) {
        a = &lbl_1_bss_1EF4[i];
        PSVECAdd(&a->pos, &push[i], &a->pos);
        diff.x = a->pos.x - lbl_1_data_11C[0];
        diff.y = 0.0f;
        diff.z = a->pos.z - lbl_1_data_11C[2];
        dist = PSVECMag(&diff);
        if (dist > 425.0f) {
            PSVECNormalize(&diff, &diff);
            a->pos.x = lbl_1_data_11C[0] + 425.0f * diff.x;
            a->pos.z = lbl_1_data_11C[2] + 425.0f * diff.z;
        }
    }
    return moved;
}

void fn_1_7680(void)
{
    int i;
    int j;
    W01PARTICLE *p;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 18; j++) {
            p = &lbl_1_bss_B44[i][j];
            p->model = MBModelCreate(0xF10017 + i, NULL, TRUE);
            p->active = 0;
            p->timer = 0;
            p->alpha = 1.0f;
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            p->rot.x = p->rot.y = p->rot.z = 0.0f;
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
            MBModelDispSet(p->model, FALSE);
            MBModelPosSetV(p->model, &p->pos);
            MBModelRotSetV(p->model, &p->rot);
        }
    }
}

void fn_1_77A8(void)
{
    int i;
    int j;
    W01PARTICLE *p;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 18; j++) {
            p = &lbl_1_bss_B44[i][j];
            if (p->active == 0) {
                continue;
            }
            if (p->timer < p->timerMax - 30) {
                p->vel.y += -0.8166667f;
            } else {
                p->vel.y += -16.333334f;
            }
            p->pos.x += (1.0f / 60.0f) * p->vel.x;
            if (p->timer < p->timerMax - 10) {
                p->pos.y += 2.0f * ((1.0f / 60.0f) * p->vel.y);
            } else {
                p->pos.y += 3.0f * ((1.0f / 60.0f) * p->vel.y);
            }
            p->pos.z += (1.0f / 60.0f) * p->vel.z;
            p->rot.y += 9.0f;
            if (p->rot.y >= 360.0f) {
                p->rot.y -= 360.0f;
            }
            p->rot.x += 9.0f;
            if (p->rot.x >= 360.0f) {
                p->rot.x -= 360.0f;
            }
            p->rot.z += 9.0f;
            if (p->rot.z >= 360.0f) {
                p->rot.z -= 360.0f;
            }
            if (p->timer < 0.3f * p->timerMax) {
                p->alpha = p->timer / (0.3f * p->timerMax);
            }
            if (--p->timer <= 0) {
                p->active = 0;
                p->timer = 0;
                p->alpha = 1.0f;
                p->pos.x = p->pos.y = p->pos.z = 0.0f;
                p->rot.x = p->rot.y = p->rot.z = 0.0f;
                p->vel.x = p->vel.y = p->vel.z = 0.0f;
                MBModelDispSet(p->model, FALSE);
            }
            MBModelPosSetV(p->model, &p->pos);
            MBModelRotSetV(p->model, &p->rot);
            MBModelTPLvlSet(p->model, p->alpha);
        }
    }
}

void fn_1_7B98(void)
{
    int i;
    int j;
    W01PARTICLE *p;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 18; j++) {
            p = &lbl_1_bss_B44[i][j];
            if (p->model != -1) {
                MBModelKill(p->model);
            }
        }
    }
}

void fn_1_7C24(HuVecF *pos, int num)
{
    int i;
    int j;
    int count;
    W01PARTICLE *p;

    for (i = 0; i < 5; i++) {
        count = 0;
        for (j = 0; j < 18; j++) {
            p = &lbl_1_bss_B44[i][j];
            if (p->active == 0 && count < num) {
                p->active = 1;
                p->pos.x = pos->x;
                p->pos.y = pos->y;
                p->pos.z = pos->z;
                p->timer = p->timerMax = 150;
                p->vel.y = 400.0f + 100.0f * (3.0f * W01_RAND01());
                p->vel.x = 100.0f * (2.0f * (2.0f * W01_RAND01() - 1.0f));
                p->vel.z = 100.0f + 100.0f * (2.0f * W01_RAND01());
                p->rot.x = MBRandMod(360);
                p->rot.y = MBRandMod(360);
                p->rot.z = MBRandMod(360);
                MBModelDispSet(p->model, TRUE);
                MBModelPosSetV(p->model, &p->pos);
                MBModelRotSetV(p->model, &p->rot);
                count++;
            }
        }
    }
}

void W01GridInit(void)
{
    HuVecF pos;
    int i;
    int j;
    float dist;

    pos.z = 0.0f;
    for (i = 0; i < 17; i++) {
        for (j = 0; j < 17; j++) {
            pos.x = 31.666666f + (-475.0f + 63.333332f * (j - 1));
            pos.y = 31.666666f + (-475.0f + 63.333332f * (i - 1));
            dist = PSVECMag(&pos);
            if (dist < 475.0f) {
                lbl_1_bss_23C[i][j].cost = 0.0f;
            } else {
                lbl_1_bss_23C[i][j].cost = -1.0f;
            }
        }
    }
}

/* Fill step distances (1 = start) of the cells reachable from start. */
void fn_1_808C(int playerNo)
{
    W01COIN *coin;
    int j;
    int i;
    int k;
    W01FREEPLAYER *player;
    float dist;
    float cost;
    W01GRIDPOINT cell;
    HuVecF cellPos;
    HuVecF diff;

    diff.z = 0.0f;
    for (i = 1; i < 16; i++) {
        for (j = 1; j < 16; j++) {
            if (!(lbl_1_bss_23C[i][j].cost < 0.0f)) {
                lbl_1_bss_23C[i][j].cost = 1.0f;
                player = lbl_1_bss_1EF4;
                for (k = 0; k < lbl_1_bss_218; k++, player++) {
                    if (playerNo != lbl_1_bss_21C[k]) {
                        cellPos.x = 31.666666f + ((lbl_1_data_11C[0] - 475.0f) + 63.333332f * (j - 1));
                        cellPos.y = 31.666666f + ((lbl_1_data_11C[2] - 475.0f) + 63.333332f * (i - 1));
                        diff.x = cellPos.x - player->pos.x;
                        diff.y = cellPos.y - player->pos.z;
                        dist = PSVECMag(&diff);
                        if (dist < 950.0f) {
                            cost = MBCosDeg(90.0f * (dist / 950.0f));
                            cost = cost * cost;
                            cost += 1.0f;
                            if (cost > lbl_1_bss_23C[i][j].cost) {
                                lbl_1_bss_23C[i][j].cost = cost;
                            }
                        }
                    }
                }
                coin = lbl_1_bss_2094;
                for (k = 0; k < 25; k++, coin++) {
                    if (coin->active != 0 && coin->type != 0 && !(coin->pos.y >= 200.0f + lbl_1_data_11C[1])) {
                        cellPos.x = 31.666666f + ((lbl_1_data_11C[0] - 475.0f) + 63.333332f * (j - 1));
                        cellPos.y = 31.666666f + ((lbl_1_data_11C[2] - 475.0f) + 63.333332f * (i - 1));
                        diff.x = cellPos.x - coin->pos.x;
                        diff.y = cellPos.y - coin->pos.z;
                        dist = PSVECMag(&diff);
                        if (dist < 950.0f) {
                            cost = MBCosDeg(90.0f * (dist / 950.0f));
                            cost = cost * cost;
                            cost += 1.0f;
                            if (cost > lbl_1_bss_23C[i][j].cost) {
                                lbl_1_bss_23C[i][j].cost = cost;
                            }
                        }
                    }
                }
            }
        }
    }
    coin = lbl_1_bss_2094;
    for (i = 0; i < 25; i++, coin++) {
        if (coin->active != 0 && coin->type != 1 && !(coin->pos.y >= 200.0f + lbl_1_data_11C[1])) {
            cell.x = (int)((475.0f + (coin->pos.x - lbl_1_data_11C[0])) / 63.333332f) + 1;
            cell.y = (int)((475.0f + (coin->pos.z - lbl_1_data_11C[2])) / 63.333332f) + 1;
            cost = lbl_1_bss_23C[cell.y][cell.x].cost;
            if (cost >= 0.0f) {
                cost -= 1.0f;
                if (cost < 0.0f) {
                    cost = 0.0f;
                }
                lbl_1_bss_23C[cell.y][cell.x].cost = cost;
            }
        }
    }
}

void W01GridDistFill(W01GRIDPOINT *start)
{
    W01GRIDPOINT queue[225];
    W01GRIDPOINT next;
    int row;
    int column;
    s16 readIndex;
    s16 writeIndex;
    int nextDistance;

    for (row = 0; row < 17; row++) {
        for (column = 0; column < 17; column++) {
            lbl_1_bss_23C[row][column].dist = 0;
        }
    }
    queue[0] = *start;
    lbl_1_bss_23C[start->y][start->x].dist = 1;
    readIndex = 0;
    writeIndex = 1;
    do {
        nextDistance = lbl_1_bss_23C[queue[readIndex].y][queue[readIndex].x].dist + 1;
        for (row = 0; row < 8; row++) {
            next.x = queue[readIndex].x + lbl_1_data_134[row].x;
            next.y = queue[readIndex].y + lbl_1_data_134[row].y;
            if (lbl_1_bss_23C[next.y][next.x].dist == 0 && lbl_1_bss_23C[next.y][next.x].cost >= 0.0f) {
                lbl_1_bss_23C[next.y][next.x].dist = nextDistance;
                queue[writeIndex++] = next;
            }
        }
        readIndex++;
    } while (readIndex != writeIndex);
}

/* Pick the cheapest open cell within 8 steps and drop the cells at or beyond its distance. */
int W01GridGoalPick(W01GRIDPOINT *goal)
{
    W01GRIDPOINT selected;
    int row;
    int column;
    int selectedDist;
    float minCost = 9999.0f;

    for (row = 1; row < 16; row++) {
        for (column = 1; column < 16; column++) {
            if (lbl_1_bss_23C[row][column].dist != 0 && lbl_1_bss_23C[row][column].dist < 8
                && lbl_1_bss_23C[row][column].cost >= 0.0f && lbl_1_bss_23C[row][column].cost < minCost) {
                minCost = lbl_1_bss_23C[row][column].cost;
                selected.x = column;
                selected.y = row;
            }
        }
    }
    if (minCost == 9999.0f) {
        return FALSE;
    }
    selectedDist = lbl_1_bss_23C[selected.y][selected.x].dist;
    for (row = 1; row < 16; row++) {
        for (column = 1; column < 16; column++) {
            if (lbl_1_bss_23C[row][column].dist >= selectedDist) {
                lbl_1_bss_23C[row][column].dist = 0;
            }
        }
    }
    lbl_1_bss_23C[selected.y][selected.x].dist = selectedDist;
    *goal = selected;
    return TRUE;
}

/* Walk every shortest route from start to goal and keep the one with the lowest worst cell cost. */
void W01GridRoutePlan(W01GRIDPOINT *start, W01GRIDPOINT *goal, W01GRIDPOINT *nextStep)
{
    W01GRIDPOINT pending[225];
    W01GRIDPOINT path[15];
    W01GRIDPOINT bestPath[15];
    W01GRIDPOINT next;
    W01GRIDPOINT current;
    int pendingCount;
    int goalDist;
    int index;
    float bestCost;
    float maxCost;

    pending[0] = *start;
    pendingCount = 1;
    bestCost = 9999.0f;
    goalDist = lbl_1_bss_23C[goal->y][goal->x].dist;
    do {
        current = pending[--pendingCount];
        path[lbl_1_bss_23C[current.y][current.x].dist - 1] = current;
        if (current.x == goal->x && current.y == goal->y) {
            maxCost = 1.0f;
            for (index = 1; index < goalDist; index++) {
                if (lbl_1_bss_23C[path[index].y][path[index].x].cost > maxCost) {
                    maxCost = lbl_1_bss_23C[path[index].y][path[index].x].cost;
                }
            }
            if (maxCost < bestCost) {
                bestCost = maxCost;
                memcpy(bestPath, path, goalDist * sizeof(W01GRIDPOINT));
            }
        } else {
            for (index = 0; index < 8; index++) {
                next.x = current.x + lbl_1_data_134[index].x;
                next.y = current.y + lbl_1_data_134[index].y;
                if (lbl_1_bss_23C[current.y][current.x].dist + 1 == lbl_1_bss_23C[next.y][next.x].dist) {
                    pending[pendingCount++] = next;
                }
            }
        }
    } while (pendingCount != 0);
    nextStep->x = bestPath[1].x;
    nextStep->y = bestPath[1].y;
}

void fn_1_8DC4(int idx, int playerNo, float *out)
{
    W01FREEPLAYER *player = &lbl_1_bss_1EF4[idx];
    HuVecF target;
    HuVecF cur;
    HuVecF diff;
    W01GRIDPOINT goal;
    W01GRIDPOINT next;
    float angle;

    player->cell.x = (int)((475.0f + (player->pos.x - lbl_1_data_11C[0])) / 63.333332f) + 1;
    player->cell.y = (int)((475.0f + (player->pos.z - lbl_1_data_11C[2])) / 63.333332f) + 1;
    fn_1_808C(playerNo);
    W01GridDistFill(&player->cell);
    if (W01GridGoalPick(&goal)) {
        W01GridRoutePlan(&player->cell, &goal, &next);
        target.x = 31.666666f + ((lbl_1_data_11C[0] - 475.0f) + 63.333332f * (next.x - 1));
        target.y = 0.0f;
        target.z = 31.666666f + ((lbl_1_data_11C[2] - 475.0f) + 63.333332f * (next.y - 1));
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

void fn_1_90C0(void)
{
    s32 modelId;
    int i;

    for (i = 0; i < 2; i++) {
        modelId = (s16)MBModelCreate(0xF1000B + i, NULL, TRUE);
        lbl_1_bss_32E4.mdl70[i] = modelId;
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 0.0f);
    }
    modelId = (s16)MBModelCreate(0xF1000D, NULL, FALSE);
    lbl_1_bss_32E4.mdl78 = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    MBModelPosSetV(modelId, &lbl_1_data_128);
    lbl_1_bss_100 = 0;
    MBModelRotSet(modelId, 0.0f, 90.0f, 0.0f);
    modelId = (s16)MBModelCreate(0xF1000E, NULL, FALSE);
    lbl_1_bss_32E4.mdl80 = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    MBMotionStartEndSet(modelId, 0, 0x77);
    MBModelAttrSet(modelId, 0x40000001);
    MBModelDispSet(modelId, FALSE);
    modelId = (s16)MBModelCreate(0xF10013, NULL, FALSE);
    lbl_1_bss_32E4.mdl7C = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    MBModelAttrSet(modelId, 0x40000001);
    MBModelDispSet(modelId, FALSE);
    lbl_1_bss_24 = 0;
}

/* Event on the two curve ride spaces (flag 4 / 0x4000, ride model bss_32CC[0] at the data_340/358 stations): the
 * turn group is asked whether to ride (window 0x130009 + side); declined -> the ride model flies back. Accepted ->
 * short random coins when GwSystem.mgComDispF is clear and the player is human, otherwise the players ride the
 * curve (data_174 points, mdl78) steering with fn_1_BF34 while fn_1_B61C's coin shower pays out (bss_8). */
void fn_1_92DC(int playerNo, s16 masuId)
{
    Mtx mtx3;
    Mtx mtx2;
    Mtx mtx1;
    HuVecF pts[4];
    s16 list[16];
    HuVecF off[2];
    HuVecF movePos;
    HuVecF diff;
    HuVecF rot;
    HuVecF pos118;
    HuVecF pos10c;
    HuVecF pos100;
    HuVecF posF4;
    HuVecF posE8;
    HuVecF camPos;
    HuVecF pos;
    HuVecF tmp;
    HuVecF pointA;
    HuVecF pointB;
    HuVecF tangentA;
    HuVecF tangentB;
    HuVecF prevPos;
    s32 coinDisp[2];
    s32 pl[2];
    float segLen[4];
    W01FREEPLAYER *player;
    s16 destMasu;
    int m;
    int id78;
    int id22;
    int type;
    int side;
    u32 flag;
    int choice;
    int i;
    int j;
    int humCnt;
    int nList;
    int winId;
    int seg;
    int nPl;
    int other;
    int comCnt;
    int alpha;
    int typeNum;
    int motNo;
    int lastSeg;
    float t;
    float dist;
    float yaw;
    float rotY;
    float maxTime;

    flag = MBMasuFlagGet(masuId);
    if ((flag & 4) != 0) {
        type = 0;
        side = 1;
        destMasu = MBMasuFlagFindPath(-1, 0x4000);
        motNo = 6;
    } else if ((flag & 0x4000) != 0) {
        type = 1;
        side = 0;
        destMasu = MBMasuFlagFindPath(-1, 4);
        motNo = 5;
    }
    MBPlayerStopWait(playerNo);
    other = MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        nPl = 2;
    } else {
        nPl = 1;
    }
    pl[0] = playerNo;
    pl[1] = other;
    for (i = 0; i < nPl; i++) {
        MBPlayerRotateStart(pl[i], (int)lbl_1_data_388[type], 15);
    }
    while (!MBPlayerRotateCheck(pl[0])) {
        HuPrcVSleep();
    }
    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), TRUE);
    MBAudFXPosPlay(0x430, &lbl_1_data_358[type]);
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl70[type], 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[type], 1.0f);
    while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl70[type])) {
        HuPrcVSleep();
    }
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[type], 0.0f);
    m = lbl_1_bss_32CC[0];
    MBModelDispSet(m, TRUE);
    MBModelRotSet(m, 0.0f, lbl_1_data_390[type], 0.0f);
    MBModelPosSetV(m, &lbl_1_data_340[type]);
    MBMotionShiftSet(m, 3, 0.0f, 8.0f, 0x40000001);
    PSVECSubtract(&lbl_1_data_358[type], &lbl_1_data_340[type], &diff);
    for (i = 0; (u32)i <= 0x54; i++) {
        t = i / 84.0f;
        movePos.x = lbl_1_data_340[type].x + diff.x * t;
        movePos.y = lbl_1_data_340[type].y + diff.y * t;
        movePos.z = lbl_1_data_340[type].z + diff.z * t;
        MBModelPosSetV(m, &movePos);
        HuPrcVSleep();
    }
    MBAudFXPlay(0x337);
    MBMotionShiftSet(m, 1, 0.0f, 8.0f, 0x40000001);
    HuPrcSleep(10);
    do {
        MBAudFXPlay(0x33A);
        winId = MBWinCreateChoice(2, 0x130009 + side, 12, 0);
        MBWinChoiceGet(winId);
        if (GwPlayer[playerNo].comF) {
            typeNum = MBMasuTypeSearch(masuId, 7);
            if (typeNum <= 10) {
                MBComChoiceDownSet();
            } else {
                MBComChoiceUpSet();
            }
        }
        MBWinWait(winId);
        if ((choice = MBWinChoiceGet(winId)) == 2) {
            MBWalkNumDispSet(playerNo, 0);
            MBScrollExec(playerNo, 0);
            MBWalkNumDispSet(playerNo, 1);
        }
    } while (choice == 2);
    if (choice < 0 || choice == 1) {
        MBWalkNumDispSet(playerNo, 1);
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x13000D, 12);
        MBWinWait(winId);
        MBModelRotGet(m, &rot);
        for (i = 0; (u32)i <= 0x12; i++) {
            t = i / 18.0f;
            rotY = rot.y - 180.0f * t;
            MBModelRotSet(m, rot.x, rotY, rot.z);
            HuPrcVSleep();
        }
        HuPrcSleep(5);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[type], 0.0f);
        MBMotionShiftSet(m, 3, 0.0f, 8.0f, 0x40000001);
        PSVECSubtract(&lbl_1_data_340[type], &lbl_1_data_358[type], &diff);
        for (i = 0; (u32)i <= 0x54; i++) {
            t = i / 84.0f;
            movePos.x = lbl_1_data_358[type].x + diff.x * t;
            movePos.y = lbl_1_data_358[type].y + diff.y * t;
            movePos.z = lbl_1_data_358[type].z + diff.z * t;
            MBModelPosSetV(m, &movePos);
            HuPrcVSleep();
        }
        MBAudFXPlay(0x337);
        MBMotionShiftSet(m, 1, 0.0f, 8.0f, 0x40000001);
        MBModelAttrSet((s16)lbl_1_bss_32E4.mdl70[type], 0x40000004);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[type], 1.0f);
        while (MBMotionTimeGet((s16)lbl_1_bss_32E4.mdl70[type]) > 0.0f) {
            HuPrcVSleep();
        }
        MBModelAttrReset((s16)lbl_1_bss_32E4.mdl70[type], 0x40000004);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[type], 0.0f);
        MBAudFXPosPlay(0x431, &lbl_1_data_358[type]);
        MBModelDispSet(lbl_1_bss_32CC[0], FALSE);
        MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), FALSE);
        while (!MBStatusMoveCheck(MBPlayerGrpGet(playerNo))) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
        for (i = 0; i < nPl; i++) {
            MBPlayerRotateStart(pl[i], 0, 15);
        }
        while (!MBPlayerRotateCheck(pl[0])) {
            HuPrcVSleep();
        }
        return;
    }
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo) != 0) {
        MBWipeSpecialFadeInCreate(1, 60);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl70[type], 0.0f);
        MBModelDispSet(m, FALSE);
        MBMasuPosGet(masuId, &pos100);
        for (i = 0; i < nPl; i++) {
            MBPlayerPosGet(pl[i], &tmp);
            PSVECSubtract(&tmp, &pos100, &off[i]);
            MBPlayerPosFixSnapSet(pl[i], 0);
        }
        MBPlayerPosFix(playerNo, destMasu, 0);
        MBMasuPosGet(destMasu, &pos100);
        for (i = 0; i < nPl; i++) {
            PSVECAdd(&pos100, &off[i], &tmp);
            MBPlayerPosSetV(pl[i], &tmp);
            GwPlayer[pl[i]].masuId = destMasu;
            MBPlayerRotYSet(pl[i], 0.0f);
            MBPlayerPosFixSnapSet(pl[i], 1);
        }
        MBCameraViewWarp(playerNo, 2);
        MBWipeSpecialFadeOutCreate(1, 60);
        if (GWTeamFGet()) {
            lbl_1_bss_8 = MBRandMod(8) + 15;
            W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
        } else {
            lbl_1_bss_8 = MBRandMod(5) + 10;
            W01CoinAddGrp(MBPlayerGrpGet(playerNo), lbl_1_bss_8);
        }
        for (i = 0; i < nPl; i++) {
            MBPlayerMotionShiftSet(pl[i], 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[pl[i]].charNo, 0x201);
        }
        while (!MBPlayerMotionEndCheck(pl[0])) {
            HuPrcVSleep();
        }
    } else {
        MBWipeSpecialFadeInCreate(1, 60);
        lbl_1_bss_24 = 1;
        MBMasuPosGet(masuId, &pos100);
        for (i = 0; i < nPl; i++) {
            MBPlayerPosGet(pl[i], &tmp);
            PSVECSubtract(&tmp, &pos100, &off[i]);
            MBPlayerPosFixSnapSet(pl[i], 0);
        }
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl78, TRUE);
        if (type == 0) {
            for (i = 0; i < 4; i++) {
                pts[i] = ((HuVecF *)lbl_1_data_174)[i];
            }
        } else if (type == 1) {
            for (i = 0, j = 3; i < 4; i++, j--) {
                pts[i] = ((HuVecF *)lbl_1_data_174)[j];
            }
        }
        pos10c = pts[0];
        MBModelPosSetV((s16)lbl_1_bss_32E4.mdl78, &pos10c);
        MBModelRotSetV((s16)lbl_1_bss_32E4.mdl78, &lbl_1_data_3A0[type]);
        id78 = MBModelIDGet((s16)lbl_1_bss_32E4.mdl78);
        Hu3DMotionCalc(id78);
        player = lbl_1_bss_1EF4;
        for (i = 0; i < nPl; i++, player++) {
            Hu3DModelObjMtxGet(id78, lbl_1_data_E4[i], mtx3);
            player->pos.x = mtx3[0][3];
            player->pos.y = mtx3[1][3];
            player->pos.z = mtx3[2][3];
            player->state = 0;
            player->angle = lbl_1_data_388[type] - 180.0f;
            player->stateTimer = 0;
            player->hopTimer = 0;
            MBPlayerPosSetV(pl[i], &player->pos);
            MBPlayerRotYSet(pl[i], player->angle);
            MBPlayerCommonMotionCreate(pl[i], 0xB);
            if (GwPlayer[pl[i]].comF) {
                player->timer = -1;
            }
        }
        Hu3DModelObjMtxGet(id78, lbl_1_data_318[type], mtx3);
        pos118.x = mtx3[0][3];
        pos118.y = mtx3[1][3];
        pos118.z = mtx3[2][3];
        MBModelPosSetV(m, &pos118);
        MBModelRotSet(m, 0.0f, lbl_1_data_398[type], 0.0f);
        MBMotionSet(m, motNo, 0x40000001);
        MBMotionTimeSet(m, 0.0f);
        MBMotionSpeedSet(m, 0.0f);
        id22 = MBModelIDGet(m);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl80, TRUE);
        Hu3DMotionCalc(id78);
        Hu3DMotionCalc(id22);
        Hu3DModelObjMtxGet(id22, lbl_1_data_338[type], mtx2);
        posF4.x = mtx2[0][3];
        posF4.y = mtx2[1][3];
        posF4.z = mtx2[2][3];
        MBModelPosSetV((s16)lbl_1_bss_32E4.mdl80, &posF4);
        MBModelRotSetV((s16)lbl_1_bss_32E4.mdl80, &lbl_1_data_3B8[type]);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl80, 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl80, 0.0f);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl80, 60.0f);
        Hu3DModelObjMtxGet(id78, lbl_1_data_3D0, mtx1);
        posE8.x = mtx1[0][3];
        posE8.y = mtx1[1][3];
        posE8.z = mtx1[2][3];
        MBModelPosSetV((s16)lbl_1_bss_32E4.mdl7C, &posE8);
        MBModelRotSet((s16)lbl_1_bss_32E4.mdl7C, 0.0f, lbl_1_data_390[type], 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl7C, TRUE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl7C, 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl7C, 0.0f);
        alpha = 0;
        MBModelAlphaSet((s16)lbl_1_bss_32E4.mdl7C, (u8)alpha);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl68, MBMotionMaxTimeGet((s16)lbl_1_bss_32E4.mdl68));
        nList = MBMasuFlagTblGet(0x3040, list);
        for (i = 0; i < nList; i++) {
            MBMasuFlowerSkipSet(list[i], FALSE);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != pl[0] && i != pl[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        MBCameraFocusPlayerSet(-1);
        camPos = pos10c;
        camPos.y += 150.0f;
        MBCameraPosViewSet(&camPos, &lbl_1_data_370, NULL, 3000.0f, -1.0f, -1);
        fn_1_B61C(type, &pos10c);
        for (i = 0; i < 3; i++) {
            fn_1_16470(pts, i, 4, &pointA, &pointB, &tangentA, &tangentB);
            dist = fn_1_161A4((W01CURVEEVALFUNC)W01CurveEval, &pointA, &pointB, &tangentA, &tangentB, 1.0f);
            segLen[i] = dist;
        }
        dist = 0.0f;
        seg = 0;
        for (i = 0, comCnt = 0, humCnt = 0; i < nPl; i++) {
            if (GwPlayer[pl[i]].comF) {
                comCnt++;
            } else if (!GwPlayer[pl[i]].comF) {
                humCnt++;
            }
        }
        if (comCnt >= nPl) {
            lbl_1_bss_20C = 1;
        } else {
            lbl_1_bss_20C = 0;
        }
        if (humCnt >= nPl) {
            lbl_1_bss_208 = 1;
        } else {
            lbl_1_bss_208 = 0;
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        HuPrcSleep(30);
        if (nPl == 2 && MBPlayerTurnNum == 4) {
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x13000F, 12);
            MBWinWait(winId);
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x130010, 12);
            MBWinWait(winId);
        } else {
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x13000E, 12);
            MBWinWait(winId);
            if (nPl == 2) {
                MBAudFXPlay(0x33A);
                winId = MBWinCreate(1, 0x130010, 12);
                MBWinWait(winId);
            }
        }
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x13000B, 12);
        MBWinWait(winId);
        HuPrcSleep(10);
        MBMotionSpeedSet(m, 1.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl80, 1.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl7C, 1.0f);
        winId = MBWinCreateHelp(0x130026);
        MBWinPadStkInsertMesSet(winId, 3, 0);
        yaw = lbl_1_data_3A0[type].y;
        lastSeg = -1;
        while (seg < 3) {
            fn_1_16470(pts, seg, 4, &pointA, &pointB, &tangentA, &tangentB);
            t = fn_1_15EF0((W01CURVEEVALFUNC)W01CurveEval, &pointA, &pointB, &tangentA, &tangentB, t, dist, 10);
            MBHermiteCalcV(&pointA, &pointB, &tangentA, &tangentB, &pos, t);
            if (dist != 0.0f && seg == lastSeg) {
                PSVECSubtract(&pos, &prevPos, &rot);
                yaw = 180.0 * (atan2(rot.x, rot.z) / 3.141592653589793);
            }
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl78, &pos);
            MBModelRotSet((s16)lbl_1_bss_32E4.mdl78, 0.0f, yaw, 0.0f);
            camPos = pos;
            camPos.y += 150.0f;
            MBCameraPosTargetSetV(&camPos);
            lastSeg = seg;
            dist += 6.0f;
            if (dist >= segLen[seg]) {
                dist -= segLen[seg];
                seg++;
                t -= 1.0f;
            }
            prevPos = pos;
            Hu3DMotionCalc(id78);
            for (i = 0; i < nPl; i++) {
                fn_1_BF34(i, pl[i], 1);
            }
            Hu3DModelObjMtxGet(id78, lbl_1_data_318[type], mtx3);
            pos118.x = mtx3[0][3];
            pos118.y = mtx3[1][3];
            pos118.z = mtx3[2][3];
            MBModelPosSetV(m, &pos118);
            Hu3DMotionCalc(id22);
            Hu3DModelObjMtxGet(id22, lbl_1_data_338[type], mtx2);
            posF4.x = mtx2[0][3];
            posF4.y = mtx2[1][3];
            posF4.z = mtx2[2][3];
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl80, &posF4);
            MBModelRotSetV((s16)lbl_1_bss_32E4.mdl80, &lbl_1_data_3B8[type]);
            Hu3DModelObjMtxGet(id78, lbl_1_data_3D0, mtx1);
            posE8.x = mtx1[0][3];
            posE8.y = mtx1[1][3];
            posE8.z = mtx1[2][3];
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl7C, &posE8);
            MBModelRotSet((s16)lbl_1_bss_32E4.mdl7C, 0.0f, yaw, 0.0f);
            alpha += 3;
            if (alpha >= 0xFF) {
                alpha = 0xFF;
            }
            MBModelAlphaSet((s16)lbl_1_bss_32E4.mdl7C, (u8)alpha);
            HuPrcVSleep();
        }
        MBMotionSpeedSet(m, 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl80, 0.0f);
        do {
            for (i = 0; i < nPl; i++) {
                fn_1_BF34(i, pl[i], 0);
            }
            player = lbl_1_bss_1EF4;
            i = 0;
            comCnt = 0;
            for (; i < nPl; i++, player++) {
                if (player->state == 0) {
                    comCnt++;
                }
            }
            alpha -= 5;
            if (alpha <= 0) {
                alpha = 0;
            }
            MBModelAlphaSet((s16)lbl_1_bss_32E4.mdl7C, (u8)alpha);
            Hu3DModelObjMtxGet(id78, lbl_1_data_318[type], mtx3);
            pos118.x = mtx3[0][3];
            pos118.y = mtx3[1][3];
            pos118.z = mtx3[2][3];
            MBModelPosSetV(m, &pos118);
            Hu3DMotionCalc(id22);
            Hu3DModelObjMtxGet(id22, lbl_1_data_338[type], mtx2);
            posF4.x = mtx2[0][3];
            posF4.y = mtx2[1][3];
            posF4.z = mtx2[2][3];
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl80, &posF4);
            MBModelRotSetV((s16)lbl_1_bss_32E4.mdl80, &lbl_1_data_3B8[type]);
            HuPrcVSleep();
        } while (comCnt < nPl);
        while (alpha > 0) {
            alpha -= 5;
            if (alpha <= 0) {
                alpha = 0;
            }
            MBModelAlphaSet((s16)lbl_1_bss_32E4.mdl7C, (u8)alpha);
            for (i = 0; i < nPl; i++) {
                fn_1_BF34(i, pl[i], 0);
            }
            Hu3DModelObjMtxGet(id78, lbl_1_data_318[type], mtx3);
            pos118.x = mtx3[0][3];
            pos118.y = mtx3[1][3];
            pos118.z = mtx3[2][3];
            MBModelPosSetV(m, &pos118);
            Hu3DMotionCalc(id22);
            Hu3DModelObjMtxGet(id22, lbl_1_data_338[type], mtx2);
            posF4.x = mtx2[0][3];
            posF4.y = mtx2[1][3];
            posF4.z = mtx2[2][3];
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl80, &posF4);
            MBModelRotSetV((s16)lbl_1_bss_32E4.mdl80, &lbl_1_data_3B8[type]);
            HuPrcVSleep();
        }
        if (MBMotionTimeGet((s16)lbl_1_bss_32E4.mdl78) > 0.0f) {
            while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl78)) {
                for (i = 0; i < nPl; i++) {
                    fn_1_BF34(i, pl[i], 0);
                }
                Hu3DModelObjMtxGet(id78, lbl_1_data_318[type], mtx3);
                pos118.x = mtx3[0][3];
                pos118.y = mtx3[1][3];
                pos118.z = mtx3[2][3];
                MBModelPosSetV(m, &pos118);
                Hu3DMotionCalc(id22);
                Hu3DModelObjMtxGet(id22, lbl_1_data_338[type], mtx2);
                posF4.x = mtx2[0][3];
                posF4.y = mtx2[1][3];
                posF4.z = mtx2[2][3];
                MBModelPosSetV((s16)lbl_1_bss_32E4.mdl80, &posF4);
                MBModelRotSetV((s16)lbl_1_bss_32E4.mdl80, &lbl_1_data_3B8[type]);
                HuPrcVSleep();
            }
        }
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl7C, 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl7C, FALSE);
        MBWinKill(winId);
        winId = -1;
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x13000C, 12);
        MBWinWait(winId);
        MBWipeSpecialFadeInCreate(1, 60);
        lbl_1_bss_24 = 0;
        MBPlayerPosFix(playerNo, destMasu, 0);
        MBMasuPosGet(destMasu, &pos100);
        for (i = 0; i < nPl; i++) {
            PSVECAdd(&pos100, &off[i], &tmp);
            MBPlayerPosSetV(pl[i], &tmp);
            GwPlayer[pl[i]].masuId = destMasu;
        }
        MBModelHookReset((s16)lbl_1_bss_32E4.mdl78);
        MBModelPosSetV(m, &lbl_1_data_358[side]);
        MBModelRotSet(m, 0.0f, lbl_1_data_390[side], 0.0f);
        MBMotionSet(m, 1, 0x40000001);
        MBMotionTimeSet(m, 0.0f);
        MBMotionSpeedSet(m, 1.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl80, FALSE);
        MBModelPosSet((s16)lbl_1_bss_32E4.mdl80, 0.0f, 0.0f, 0.0f);
        MBModelHookReset(m);
        maxTime = MBMotionMaxTimeGet((s16)lbl_1_bss_32E4.mdl70[side]);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl70[side], maxTime);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl70[side], 0.0f);
        MBModelAttrSet((s16)lbl_1_bss_32E4.mdl70[side], 0x40000004);
        MBCameraFocusPlayerSet(playerNo);
        MBCameraPlayerViewSet(playerNo, &lbl_1_data_37C, NULL, -1.0f, -1.0f, -1);
        fn_1_BF20();
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl68, 0.0f);
        for (i = 0; i < nList; i++) {
            MBMasuFlowerSkipSet(list[i], TRUE);
        }
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != playerNo) {
                MBPlayerDispSet(i, TRUE);
            }
        }
        for (i = 0; i < nPl; i++) {
            MBPlayerMotionSet(playerNo, 1, 0x40000001);
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        HuPrcSleep(10);
        for (i = 0; i < nPl; i++) {
            MBPlayerCommonMotionKill(pl[i], 0xB);
            MBPlayerPosFixSnapSet(pl[i], 1);
        }
        MBAudFXPlay(0x1C);
        coinDisp[0] = W01CoinDispCreate(playerNo, lbl_1_bss_8);
        while (!MBCoinDispKillCheck(coinDisp[0])) {
            HuPrcVSleep();
        }
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x13000D, 12);
        MBWinWait(winId);
        for (i = 0; i < nPl; i++) {
            MBPlayerRotateStart(pl[i], 0, 15);
        }
        while (!MBPlayerRotateCheck(pl[0])) {
            HuPrcVSleep();
        }
    }
    MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), FALSE);
    while (!MBStatusMoveCheck(MBPlayerGrpGet(playerNo))) {
        HuPrcVSleep();
    }
    MBStatusDispSetAll(TRUE);
}

void fn_1_B534(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_32E4.mdl70[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl70[i]);
        }
    }
    if (lbl_1_bss_32E4.mdl78 != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl78);
    }
    if (lbl_1_bss_32E4.mdl80 != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl80);
    }
    if (lbl_1_bss_32E4.mdl7C != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl7C);
    }
}

/* Coin shower: lays the coins out along a curve through the area and hooks the object func. */
void fn_1_B61C(int playerNo, HuVecF *origin)
{
    HuVecF pts[4];
    Mtx mtx1;
    Mtx mtx2;
    HuVecF off[2];
    float segLen[4];
    HuVecF pos;
    HuVecF tmp;
    HuVecF pointA;
    HuVecF pointB;
    HuVecF tangentA;
    HuVecF tangentB;
    int count[2];
    OMOBJ *obj;
    W01COIN *coin;
    int model;
    float total;
    float step;
    float accum;
    float t;
    int seg;
    int num;
    int i;

    for (i = 0; i < 4; i++) {
        PSVECAdd(&((HuVecF *)lbl_1_data_174)[i], &((HuVecF *)lbl_1_data_3D8)[i], &pts[i]);
    }
    PSVECSubtract(&pts[3], &pts[0], &pos);
    total = PSVECMag(&pos);
    step = total / 20.0f;
    for (i = 0; i < 3; i++) {
        fn_1_16470(pts, i, 4, &pointA, &pointB, &tangentA, &tangentB);
        accum = fn_1_161A4((W01CURVEEVALFUNC)W01CurveEval, &pointA, &pointB, &tangentA, &tangentB, 1.0f);
        segLen[i] = accum;
    }
    seg = 0;
    accum = step;
    obj = lbl_1_bss_4 = omAddObjEx(MBObjMan, 0x8000, 0, 0, -1, fn_1_BB70);
    coin = obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xAA0, 0x10000000);
    memset(coin, 0, 0xAA0);
    lbl_1_bss_8 = 0;
    Hu3DMotionCalc(model = MBModelIDGet(lbl_1_bss_32E4.mdl78));
    Hu3DModelObjMtxGet(model, lbl_1_data_D8, mtx1);
    off[0].x = mtx1[0][3];
    off[0].y = mtx1[1][3];
    off[0].z = mtx1[2][3];
    PSVECSubtract(origin, &off[0], &off[0]);
    Hu3DModelObjMtxGet(model, lbl_1_data_DE, mtx2);
    off[1].x = mtx2[0][3];
    off[1].y = mtx2[1][3];
    off[1].z = mtx2[2][3];
    PSVECSubtract(origin, &off[1], &off[1]);
    if (GWTeamFGet()) {
        num = 2;
    } else {
        num = 1;
    }
    for (i = 0; i < num; i++) {
        lbl_1_bss_210[i] = 0;
    }
    for (i = 0; i < 40; i++, coin++) {
        coin->active = 0;
        coin->type = -1;
    }
    coin = obj->data;
    count[0] = count[1] = 0;
    while (seg < 3) {
        fn_1_16470(pts, seg, 4, &pointA, &pointB, &tangentA, &tangentB);
        t = fn_1_15EF0((W01CURVEEVALFUNC)W01CurveEval, &pointA, &pointB, &tangentA, &tangentB, t, accum, 10);
        MBHermiteCalcV(&pointA, &pointB, &tangentA, &tangentB, &pos, t);
        for (i = 0; i < num; i++) {
            PSVECSubtract(&pos, &off[i], &tmp);
            coin->pos = tmp;
            coin->pos.y += 500.0f;
            coin->rot.x = coin->rot.z = 0.0f;
            coin->rot.y = MBRandMod(360);
            coin->active = 1;
            coin->dispF = 1;
            coin->timer = 0;
            if (num == 2 && lbl_1_data_408[playerNo][count[i]] == 1) {
                coin->obj = MBModelCreate(0xF10025, NULL, TRUE);
                coin->type = 1;
                MBModelPosSetV(coin->obj, &coin->pos);
                MBModelRotSetV(coin->obj, &coin->rot);
            } else {
                coin->obj = MBCoinObjCreate2();
                coin->type = 0;
                MBCoinMdlPosSetV(coin->obj, &coin->pos);
                MBCoinMdlRotSetV(coin->obj, &coin->rot);
            }
            coin->slot = i;
            coin++;
            count[i]++;
        }
        accum += step;
        if (accum >= segLen[seg]) {
            accum -= segLen[seg];
            seg++;
            t -= 1.0f;
        }
    }
    for (i = 0; i < 2; i++) {
        MBModelDispSet(lbl_1_bss_32E4.mdl120[i], FALSE);
    }
}

/* Coin shower object func: spins the coins, and collects those near the turn player (and partner). */
void fn_1_BB70(OMOBJ *obj)
{
    W01COIN *coin = obj->data;
    HuVecF playerPos[2];
    HuVecF diff;
    int players[2];
    int i;
    int j;
    int first;
    int second;
    int num;
    float dist;

    if (MBKillCheck() || lbl_1_bss_4 == NULL) {
        for (i = 0; i < 40; i++, coin++) {
            if (coin->active) {
                if (coin->type == 0) {
                    MBCoinMdlNumDec(coin->obj);
                } else if (coin->type == 1) {
                    MBModelKill(coin->obj);
                }
            }
        }
        omDelObjEx(MBObjMan, obj);
        lbl_1_bss_4 = NULL;
        return;
    }
    for (i = 0; i < 40; i++, coin++) {
        if (!coin->active || !coin->dispF) {
            continue;
        }
        if (coin->type == 0) {
            coin->rot.y += 3.0f;
            if (coin->rot.y >= 360.0f) {
                coin->rot.y -= 360.0f;
            }
            MBCoinMdlRotSetV(coin->obj, &coin->rot);
        } else if (coin->type == 1) {
            coin->rot.y += 1.5f;
            if (coin->rot.y >= 360.0f) {
                coin->rot.y -= 360.0f;
            }
            MBModelRotSetV(coin->obj, &coin->rot);
        }
        first = GwSystem.turnPlayerNo;
        second = (s16)MBPlayerOtherGet(first);
        if (second >= 0) {
            num = 2;
        } else {
            num = 1;
        }
        players[0] = first;
        players[1] = second;
        for (j = 0; j < num; j++) {
            MBPlayerPosGet(players[j], &playerPos[j]);
            PSVECSubtract(&playerPos[j], &coin->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 150.0f) {
                if (coin->type == 0) {
                    MBCoinCollectEffCreate(&coin->pos);
                    MBCoinMdlDispSet(coin->obj, FALSE);
                    MBPlayerCoinAdd(players[j], 1);
                    lbl_1_bss_8++;
                } else if (coin->type == 1) {
                    MBModelDispSet(coin->obj, FALSE);
                    lbl_1_bss_210[j] = 1;
                    MBModelDispSet(lbl_1_bss_32E4.mdl120[j], TRUE);
                    MBMotionTimeSet(lbl_1_bss_32E4.mdl120[j], 0.0f);
                    MBMotionSpeedSet(lbl_1_bss_32E4.mdl120[j], 1.0f);
                    MBModelPosSetV(lbl_1_bss_32E4.mdl120[j], &coin->pos);
                }
                coin->dispF = 0;
            }
        }
    }
}

void fn_1_BF20(void)
{
    lbl_1_bss_4 = NULL;
}

/* COM decision helper: when the player is close to a coin that is its own, sometimes decide to wait (timer). */
void fn_1_BF34(int idx, int playerNo, int enable)
{
    Mtx mtx;
    W01FREEPLAYER *player = &lbl_1_bss_1EF4[idx];
    s16 unused = -1;
    int mdl;
    int btn;
    float t;
    float t2;
    float rot;

    Hu3DMotionCalc(mdl = MBModelIDGet((s16)lbl_1_bss_32E4.mdl78));
    Hu3DModelObjMtxGet(mdl, lbl_1_data_E4[idx], mtx);
    player->pos.x = mtx[0][3];
    player->pos.y = mtx[1][3];
    player->pos.z = mtx[2][3];
    switch (player->state) {
        case 0:
            if (!((GWPLAYER *)((u8 *)GwPlayer + playerNo * 0x110))->comF) {
                btn = MBPadBtnADownOther(playerNo);
            } else {
                btn = fn_1_C638(idx, playerNo);
            }
            if (enable == 0) {
                btn = 0;
            }
            if (btn != 0 && player->stateTimer <= 0) {
                MBPlayerMotionShiftSet(playerNo, 5, 0.0f, 8.0f, 0);
                player->state = 2;
                player->stateTimer = 0;
            }
            player->stateTimer--;
            break;
        case 2:
            t = (float)player->stateTimer++ / 35.0f;
            if (t < 1.0f) {
                player->pos.y += 400.0f * MBSinDeg(180.0f * t);
            } else {
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
                player->state = 0;
                player->stateTimer = 5;
                if (MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl78)
                    || MBMotionTimeGet((s16)lbl_1_bss_32E4.mdl78) == 0.0f) {
                    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl78, 0.0f);
                    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl78, 1.0f);
                }
            }
            if (lbl_1_bss_210[idx]) {
                player->state = 3;
                lbl_1_bss_210[idx] = 0;
            }
            break;
        case 3:
            MBPlayerMotionShiftSet(playerNo, 4, 10.0f, 4.0f, 0);
            player->state = 4;
            t = (float)player->stateTimer / 35.0f;
            player->pos.y += 400.0f * MBSinDeg(180.0f * t);
            player->hopTimer = 0;
            omVibrate(playerNo, 20, 4, 4);
            break;
        case 4:
            if (player->hopTimer >= 12) {
                player->state = 5;
                MBPlayerMotionSpeedSet(playerNo, 0.0f);
            }
            t = (float)player->stateTimer / 35.0f;
            player->pos.y += 400.0f * MBSinDeg(180.0f * t);
            t2 = (float)player->hopTimer++ / 12.0f;
            if (t2 >= 1.0f) {
                t2 = 1.0f;
            }
            player->pos.y += 40.0f * MBSinDeg(180.0f * t2);
            break;
        case 5:
            t = (float)player->stateTimer-- / 35.0f;
            if (t > 0.0f) {
                player->pos.y += 400.0f * MBSinDeg(180.0f * t);
            } else {
                MBPlayerMotionSpeedSet(playerNo, 1.0f);
                MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 4.0f, 0x40000001);
                player->state = 6;
                player->stateTimer = 0;
                if (MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl78)
                    || MBMotionTimeGet((s16)lbl_1_bss_32E4.mdl78) == 0.0f) {
                    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl78, 0.0f);
                    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl78, 1.0f);
                }
            }
            break;
        case 6:
            if ((u32)player->stateTimer++ >= 60) {
                player->state = 0;
                player->stateTimer = 12;
                MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 4.0f, 0x40000001);
            }
            break;
    }
    MBPlayerPosSetV(playerNo, &player->pos);
    rot = MBModelRotYGet((s16)lbl_1_bss_32E4.mdl78);
    MBPlayerRotYSet(playerNo, rot);
}

u8 lbl_1_data_44C[0x10] = {
    0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x0F,
    0x00, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x05,
};

u8 lbl_1_data_45C[0x10] = {
    0x00, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x0A,
    0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x02,
};

int lbl_1_data_46C[5] = {
    0x00000014, 0x0000001C, 0x00000019, 0x0000000B, 0xFFFFFFFF,
};

char lbl_1_data_480[8] = "hook10";

HuVecF lbl_1_data_488[4] = {
    -400.0f, 775.0f, -5460.0f, -190.0f, 775.0f, -5245.0f, 190.0f, 775.0f,
    -5245.0f, 400.0f, 775.0f, -5460.0f,
};

float lbl_1_data_4B8[4] = {
    -90.0f, -45.0f, 45.0f, 90.0f,
};

s32 lbl_1_data_4C8[4] = {
    0x00000001, 0x00000003, 0x00000003, 0x00000003,
};

u8 lbl_1_data_4D8[0x8] = {
    0x68, 0x6F, 0x6F, 0x6B, 0x31, 0x31, 0x00, 0x00,
};

s32 lbl_1_data_4E0[12][2] = {
    0x00000000, 0x00000001, 0x00000000, 0x00000002, 0x00000000, 0x00000003, 0x00000001, 0x00000000,
    0x00000001, 0x00000002, 0x00000001, 0x00000003, 0x00000002, 0x00000000, 0x00000002, 0x00000001,
    0x00000002, 0x00000003, 0x00000003, 0x00000000, 0x00000003, 0x00000001, 0x00000003, 0x00000002,
};

s32 lbl_1_data_540[12][2] = {
    0x00000002, 0x00000003, 0x00000001, 0x00000003, 0x00000001, 0x00000002, 0x00000003, 0x00000002,
    0x00000000, 0x00000003, 0x00000000, 0x00000002, 0x00000003, 0x00000001, 0x00000003, 0x00000000,
    0x00000000, 0x00000001, 0x00000002, 0x00000001, 0x00000002, 0x00000000, 0x00000001, 0x00000000,
};

char lbl_1_data_5A0[12] = "itemhook_C";

HuVecF lbl_1_data_5AC[3] = {
    200.0f, 600.0f, 1735.0f, -2870.0f, 600.0f, -690.0f, 2870.0f, 600.0f,
    -690.0f,
};

HuVecF lbl_1_data_5D0[3] = {
    202.22f, 389.4f, 2200.33f, -3337.81f, 392.39f, -723.11f, 3295.4f, 388.65f,
    -696.99f,
};

HuVecF lbl_1_data_5F4 = {
    -10.0f, 0.0f, 0.0f,
};

HuVecF lbl_1_data_600 = {
    -35.0f, 0.0f, 0.0f,
};

HuVecF lbl_1_data_60C = {
    332.0f, 0.0f, 0.0f,
};

W01CAMPOS lbl_1_data_618 = {
    { 0.0f, 100.0f, 100.0f }, 3000.0f,
};

float lbl_1_data_628[3] = {
    0.0f, -90.0f, 90.0f,
};

char lbl_1_data_634[12] = "hikou_pos";

u8 lbl_1_data_640[0x1C] = {
    0x00, 0x16, 0x00, 0x01, 0x00, 0x16, 0x00, 0x02,
    0x00, 0x16, 0x00, 0x03, 0x00, 0x16, 0x00, 0x06,
    0x00, 0x16, 0x00, 0x07, 0x00, 0x16, 0x00, 0x0A,
    0xFF, 0xFF, 0xFF, 0xFF,
};

HuVecF lbl_1_data_65C = {
    202.22f, 389.4f, 2200.33f,
};

HuVecF lbl_1_data_668 = {
    -35.0f, 0.0f, 0.0f,
};

GXColor lbl_1_data_674 = {
    0x00, 0x00, 0x90, 0xC0,
};

/* Name strings "start", "end" and "add" are separate objects; the pointer table follows "add" unaligned at 0x688 (the 0x682 object is 0x12 bytes). */
char lbl_1_data_678[6] = "start";
char lbl_1_data_67E[4] = "end";
char lbl_1_data_682[6] = "add";
char *lbl_1_data_688[3] = {
    lbl_1_data_678, lbl_1_data_67E, lbl_1_data_682,
};

char lbl_1_data_694[] = "start->%3.1f";

char lbl_1_data_6A1[] = "end->%3.1f";

char lbl_1_data_6AC[] = "add->%3.1f";

char lbl_1_data_6B7[] = ">";

int fn_1_C638(int idx, int playerNo)
{
    OMOBJ *obj = lbl_1_bss_4;
    W01COIN *coin = obj->data;
    W01FREEPLAYER *player = &lbl_1_bss_1EF4[idx];
    HuVecF diff;
    int i;
    int dif;
    float dist;

    for (i = 0; i < 40; i++, coin++) {
        if (!coin->active || !coin->dispF || coin->slot != idx) {
            continue;
        }
        PSVECSubtract(&player->pos, &coin->pos, &diff);
        dist = PSVECMag(&diff);
        if (dist <= 520.0f && coin->type == 0 && player->timer < 0) {
            dif = GwPlayer[playerNo].comDif;
            if (lbl_1_bss_20C) {
                player->timer = ((s32 *)lbl_1_data_44C)[dif] + MBRandMod(15);
            } else {
                player->timer = ((s32 *)lbl_1_data_45C)[dif] + MBRandMod(5);
            }
        }
        if (player->timer == 0) {
            player->timer = -1;
            return 1;
        }
    }
    player->timer--;
    return 0;
}

void fn_1_C7CC(void)
{
    HuVecF pos;
    s32 modelId;
    int i;

    modelId = (s16)MBModelCreate(0xF1000F, NULL, FALSE);
    lbl_1_bss_32E4.mdl84 = modelId;
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 0.0f);
    for (i = 0; i < 4; i++) {
        modelId = (s16)MBModelCreate(0xF10027, lbl_1_data_1B8, FALSE);
        lbl_1_bss_32E4.mdl88[i] = modelId;
        MBModelDispSet(modelId, FALSE);
        MBMotionTimeSet(modelId, 5.0f);
        MBMotionSpeedSet(modelId, 0.0f);
        MBMotionSet(modelId, 1, 0x40000001);
        pos = lbl_1_data_EC[i];
        pos.y -= 150.0f;
        MBModelPosSetV(modelId, &pos);
        MBModelRotSet(modelId, -45.0f, 0.0f, 0.0f);
        MBModelScaleSet(modelId, 2.0f, 2.0f, 2.0f);
        modelId = (s16)MBModelCreate(0xF10015, NULL, TRUE);
        lbl_1_bss_32E4.mdl98[i] = modelId;
        MBModelPosSetV(modelId, &lbl_1_data_EC[i]);
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 0.0f);
        MBModelAttrSet(modelId, 0x40000001);
        MBModelDispSet(modelId, FALSE);
        modelId = (s16)MBModelCreate(0xF10016, NULL, TRUE);
        lbl_1_bss_32E4.mdlA8[i] = modelId;
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 0.0f);
        MBModelDispSet(modelId, FALSE);
        MBModelScaleSet(modelId, 2.0f, 2.0f, 2.0f);
        modelId = (s16)MBModelCreate(0xF10014, NULL, TRUE);
        lbl_1_bss_32E4.mdlB8[i] = modelId;
        MBModelDispSet(modelId, FALSE);
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 0.0f);
        MBModelPosSetV(modelId, &lbl_1_data_EC[i]);
        MBModelAttrSet(modelId, 0x40000001);
    }
}

void fn_1_CB10(int playerNo, s16 masuId)
{
    HuVecF modelPos[4];
    HuVecF startPos[4];
    Mtx mtx;
    HuVecF offs[2];
    int zero[4];
    HuVecF basePos;
    HuVecF masuPos;
    HuVecF pos;
    int players[2];
    float unused;
    int num;
    int i;
    int j;
    int other;
    int mdl;

    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    num = 0;
    players[0] = playerNo;
    other = MBPlayerOtherGet(playerNo);
    if (other != -0xAB) {
        players[1] = other;
        num = 2;
    } else {
        players[1] = -1;
        num = 1;
    }
    for (i = 0; i < num; i++) {
        for (j = 0; lbl_1_data_46C[j] >= 0; j++) {
            MBPlayerCommonMotionCreate(players[i], lbl_1_data_46C[j]);
        }
    }
    for (i = 0; i < 4; i++) {
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl88[i], TRUE);
        MBModelTPLvlSet((s16)lbl_1_bss_32E4.mdl88[i], 0.0f);
        MBModelPosGet((s16)lbl_1_bss_32E4.mdl88[i], &modelPos[i]);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl98[i], FALSE);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdlA8[i], FALSE);
        zero[i] = 0;
        startPos[i] = lbl_1_data_EC[i];
    }
    unused = 0.0f;
    for (i = 0; i < num; i++) {
        MBPlayerRotateStart(players[i], 0, 15);
    }
    while (!MBPlayerRotateCheck(players[0])) {
        HuPrcVSleep();
    }
    MBMasuPosGet(masuId, &masuPos);
    for (i = 0; i < num; i++) {
        MBPlayerPosGet(players[i], &pos);
        PSVECSubtract(&pos, &masuPos, &offs[i]);
    }
    for (i = 0; i < num; i++) {
        MBPlayerMotionShiftSet(players[i], 20, 0.0f, 8.0f, 0x40000001);
    }
    MBCameraQuakeSet(90, 100.0f);
    if (MBCameraViewNoGet() != 2) {
        MBCameraPosViewSet(NULL, NULL, NULL, 3000.0f, -1.0f, 60);
    }
    MBAudFXPlay(0x482);
    for (i = 0; i < num; i++) {
        omVibrate(players[i], 20, 4, 4);
    }
    HuPrcSleep(60);
    MBCameraQuakeReset();
    HuPrcSleep(60);
    if (MBCameraViewNoGet() != 2) {
        MBCameraViewWarp(playerNo, 2);
    }
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl84, 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl84, 1.0f);
    mdl = (s16)MBModelIDGet((s16)lbl_1_bss_32E4.mdl84);
    while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl84)) {
        Hu3DModelObjMtxGet(mdl, lbl_1_data_480, mtx);
        MBMasuMtxSet(masuId, mtx);
        basePos.x = mtx[0][3];
        basePos.y = mtx[1][3];
        basePos.z = mtx[2][3];
        for (i = 0; i < num; i++) {
            PSVECAdd(&basePos, &offs[i], &basePos);
            MBPlayerPosSetV(players[i], &basePos);
        }
        HuPrcVSleep();
    }
    MBCameraQuakeSet(6, 100.0f);
    MBPlayerCmdProcCreate(playerNo);
    MBPlayerCmdProcCreate(other);
    MBPlayerCmdCallPush(playerNo, fn_1_D4A8, &offs[0], 0);
    MBPlayerCmdCallPush(other, fn_1_D4A8, &offs[1], 6);
    MBPlayerCmdProcStart(playerNo);
    MBPlayerCmdProcStart(other);
    MBPlayerCmdProcWait(playerNo);
    MBPlayerCmdProcWait(other);
    MBPlayerCmdEnd(playerNo);
    MBPlayerCmdEnd(other);
    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl84, 0.0f);
    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl84, 0.0f);
    HuPrcSleep(60);
    for (i = 0; i < num; i++) {
        MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
    }
    HuPrcSleep(30);
    Hu3DModelObjMtxGet(mdl, lbl_1_data_480, mtx);
    MBMasuMtxSet(masuId, mtx);
    for (i = 0; i < num; i++) {
        for (j = 0; lbl_1_data_46C[j] >= 0; j++) {
            MBPlayerCommonMotionKill(players[i], lbl_1_data_46C[j]);
        }
    }
    for (i = 0; i < 4; i++) {
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl88[i], 5.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl88[i], 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl88[i], FALSE);
        MBModelPosSet((s16)lbl_1_bss_32E4.mdl88[i], lbl_1_data_EC[i].x, lbl_1_data_EC[i].y - 150.0f,
                      lbl_1_data_EC[i].z);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl98[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl98[i], 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl98[i], FALSE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlA8[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlA8[i], 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdlA8[i], FALSE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlB8[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlB8[i], 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdlB8[i], FALSE);
    }
}

void fn_1_D368(void)
{
    int i;
    if (lbl_1_bss_32E4.mdl84 != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl84);
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_32E4.mdl88[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl88[i]);
        }
        if (lbl_1_bss_32E4.mdl98[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl98[i]);
        }
        if (lbl_1_bss_32E4.mdlA8[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdlA8[i]);
        }
        if (lbl_1_bss_32E4.mdlB8[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdlB8[i]);
        }
    }
}

void fn_1_D4A8(int playerNo, HuVecF *offset, u32 delay)
{
    int cnt[4];
    HuVecF modelPos[4];
    HuVecF startPos[4];
    HuVecF playerPos;
    HuVecF diff;
    HuVecF pos;
    HuVecF endPos;
    float rotY;
    float dur;
    float t;
    float s;
    float t2;
    float rotRest;
    int i;
    int j;
    s16 dest;
    HuVecF *off = offset;

    for (i = 0; (u32)i < delay; i++) {
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 28, 0.0f, 8.0f, 0x40000001);
    for (i = 0; i < 4; i++) {
        cnt[i] = 0;
        startPos[i] = lbl_1_data_EC[i];
        MBModelPosGet((s16)lbl_1_bss_32E4.mdl88[i], &modelPos[i]);
    }
    rotY = 0.0f;
    MBPlayerPosGet(playerNo, &playerPos);
    diff.x = lbl_1_data_EC[0].x - playerPos.x;
    diff.y = 500.0f + lbl_1_data_EC[0].y - playerPos.y;
    diff.z = lbl_1_data_EC[0].z - playerPos.z;
    for (i = 0; (u32)i <= 30; i++) {
        t = (float)i / 30.0f;
        s = MBSinDeg(90.0f * t);
        pos.x = playerPos.x + diff.x * s;
        pos.y = playerPos.y + diff.y * s + 4.0f * (100.0f * MBSinDeg(180.0f * t));
        pos.z = playerPos.z + diff.z * s;
        MBPlayerPosSetV(playerNo, &pos);
        if (MBPlayerMoveFlagTeamCheck(playerNo)) {
            if (i == 0) {
                MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl88[0], 1.0f);
            }
            MBModelTPLvlSet((s16)lbl_1_bss_32E4.mdl88[0], t);
            MBModelPosSet((s16)lbl_1_bss_32E4.mdl88[0], modelPos[0].x, modelPos[0].y + 100.0f * s, modelPos[0].z);
        }
        if ((u32)i > 18) {
            if (MBPlayerMoveFlagTeamCheck(playerNo)) {
                if (cnt[0] == 0) {
                    MBModelDispSet((s16)lbl_1_bss_32E4.mdl98[0], TRUE);
                    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl98[0], 0.0f);
                    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl98[0], 4.0f);
                    MBModelDispSet((s16)lbl_1_bss_32E4.mdlB8[0], TRUE);
                    MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlB8[0], 0.0f);
                    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlB8[0], 1.0f);
                }
                t2 = (float)cnt[0] / 12.0f;
                MBModelPosSet((s16)lbl_1_bss_32E4.mdl98[0], startPos[0].x, startPos[0].y + 100.0f * (5.0f * t2),
                              startPos[0].z);
            }
            cnt[0]++;
        }
        HuPrcVSleep();
    }
    startPos[0].y += 500.0f;
    if (MBPlayerMoveFlagTeamCheck(playerNo)) {
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl98[0], FALSE);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdlA8[0], TRUE);
        MBModelPosSetV((s16)lbl_1_bss_32E4.mdlA8[0], &startPos[0]);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlA8[0], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlA8[0], 1.0f);
        MBAudFXPlay(0x483);
    }
    omVibrate(playerNo, 20, 4, 4);
    MBPlayerMotionShiftSet(playerNo, 25, 0.0f, 8.0f, 0x40000001);
    for (i = 0; i < 3; i++) {
        diff.x = lbl_1_data_EC[i + 1].x - lbl_1_data_EC[i].x;
        diff.y = (500.0f + lbl_1_data_EC[i + 1].y) - (500.0f + lbl_1_data_EC[i].y);
        diff.z = lbl_1_data_EC[i + 1].z - lbl_1_data_EC[i].z;
        MBPlayerPosGet(playerNo, &playerPos);
        dur = 120.0f * (1.0f - 0.1f * (float)i);
        for (j = 0; (float)j <= dur; j++) {
            t = (float)j / dur;
            s = MBSinDeg(90.0f * t);
            pos.x = playerPos.x + diff.x * s;
            pos.y = playerPos.y + diff.y * s + 10.0f * (100.0f * MBSinDeg(180.0f * t));
            pos.z = playerPos.z + diff.z * s;
            MBPlayerPosSetV(playerNo, &pos);
            rotY += 12.0f;
            if (rotY > 360.0f) {
                rotY -= 360.0f;
            }
            MBPlayerRotYSet(playerNo, rotY);
            if (MBPlayerMoveFlagTeamCheck(playerNo)) {
                if (j == 0) {
                    MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl88[i + 1], 1.0f);
                }
                MBModelTPLvlSet((s16)lbl_1_bss_32E4.mdl88[i + 1], t);
                MBModelPosSet((s16)lbl_1_bss_32E4.mdl88[i + 1], modelPos[i + 1].x, 100.0f * s + modelPos[i + 1].y,
                              modelPos[i + 1].z);
            }
            if ((float)j > 0.8f * dur) {
                if (MBPlayerMoveFlagTeamCheck(playerNo)) {
                    if (cnt[i + 1] == 0) {
                        MBModelDispSet((s16)lbl_1_bss_32E4.mdl98[i + 1], TRUE);
                        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl98[i + 1], 0.0f);
                        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl98[i + 1], 4.0f);
                        MBModelDispSet((s16)lbl_1_bss_32E4.mdlB8[i + 1], TRUE);
                        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlB8[i + 1], 0.0f);
                        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlB8[i + 1], 1.0f);
                    }
                    t2 = (float)cnt[i + 1] / (0.2f * dur);
                    MBModelPosSet((s16)lbl_1_bss_32E4.mdl98[i + 1], startPos[i + 1].x,
                                  startPos[i + 1].y + 100.0f * (5.0f * t2), startPos[i + 1].z);
                }
                cnt[i + 1]++;
            }
            HuPrcVSleep();
        }
        startPos[i + 1].y += 500.0f;
        if (MBPlayerMoveFlagTeamCheck(playerNo)) {
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl98[i + 1], FALSE);
            MBModelDispSet((s16)lbl_1_bss_32E4.mdlA8[i + 1], TRUE);
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdlA8[i + 1], &startPos[i + 1]);
            MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlA8[i + 1], 0.0f);
            MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlA8[i + 1], 1.0f);
            MBAudFXPlay(0x483);
        }
        CharFXPlay(GwPlayer[playerNo].charNo, 0x1FE);
        omVibrate(playerNo, 20, 4, 4);
    }
    dest = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(dest, &endPos);
    PSVECAdd(&endPos, off, &endPos);
    MBPlayerPosGet(playerNo, &playerPos);
    diff.x = endPos.x - playerPos.x;
    diff.y = endPos.y - playerPos.y;
    diff.z = endPos.z - playerPos.z;
    if (MBPlayerMoveFlagTeamCheck(playerNo)) {
        MBPlayerPosFix(playerNo, dest, 0);
    }
    rotRest = 1440.0f - rotY;
    for (i = 0; (float)i <= dur; i++) {
        t = (float)i / dur;
        s = MBSinDeg(90.0f * t);
        pos.x = playerPos.x + diff.x * s;
        pos.y = playerPos.y + diff.y * s + 10.0f * (100.0f * MBSinDeg(180.0f * t));
        pos.z = playerPos.z + diff.z * s;
        MBPlayerPosSetV(playerNo, &pos);
        MBPlayerRotYSet(playerNo, rotY + rotRest * t);
        HuPrcVSleep();
    }
    MBPlayerMotionShiftSet(playerNo, 11, 0.0f, 8.0f, 0x40000001);
    MBPlayerPosSetV(playerNo, &endPos);
    GwPlayer[playerNo].masuId = dest;
    omVibrate(playerNo, 20, 4, 4);
}

void fn_1_E314(void)
{
    s32 modelId;
    int i;

    modelId = (s16)MBModelCreate(0xF10010, NULL, FALSE);
    lbl_1_bss_32E4.snapMdl = modelId;
    MBModelAttrSet(modelId, 0x40000001);
    MBMotionShapeSet(modelId, 0, 0x40000040);
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 1.5f);
    MBMotionShapeTimeSet(modelId, 0.0f);
    MBMotionShapeSpeedSet(modelId, 1.5f);
    for (i = 0; i < 4; i++) {
        modelId = (s16)MBModelCreate(0xF10011, NULL, FALSE);
        lbl_1_bss_32E4.mdlCC[i] = modelId;
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 0.0f);
        MBModelPosSetV(modelId, &lbl_1_data_488[i]);
        MBModelRotSet(modelId, 0.0f, lbl_1_data_4B8[i], 0.0f);
        MBModelDispSet(modelId, FALSE);
    }
}

/* Big event on the type 0x20 spaces: four hidden prize objects (nothing, model, Star, Ztar by the shuffled order[])
 * rise next to the board, are shuffled by fn_1_10C00 hops, and each player of the turn group (one, or two in team
 * mode) picks one with the stick and A (COM pickers use random stick timers). A picked object flies to the player
 * and pays out through fn_1_11B14. Shortened to a win/lose reaction with coins when GwSystem.mgComDispF is clear
 * and the player is human. */
void fn_1_E498(int playerNo, s16 masuId)
{
    Mtx mtx;
    HuVecF base[4];
    int order[4];
    int choice[4];
    HuVecF pos;
    HuVecF objPos;
    HuVecF cursorPos;
    HuVecF target;
    HuVecF scale;
    HuVecF camPos = { 0.0f, 1347.5f, -4794.4f };
    HuVecF camRot = { -20.0f, 0.0f, 0.0f };
    int players[2];
    int id;
    int comTarget;
    int a, b, tmp;
    int timer;
    int comDir;
    int comTimer;
    int stkX, stkY, stkU;
    int lastPick;
    int prevKind;
    int kindTmp;
    int other;
    int mesNo;
    int btn;
    int num;
    int k;
    int cnt;
    int mdl;
    s16 mesId;
    int hold;
    int i, j;
    int cursor;
    int slot, slot2;
    int winId;
    int esp;
    int nChoice;
    float t, s;

    lbl_1_bss_20 = -1;
    MBPlayerStopWait(playerNo);
    other = MBPlayerOtherGet(playerNo);
    if (other >= 0) {
        num = 2;
    } else {
        num = 1;
    }
    players[0] = playerNo;
    players[1] = other;
    for (i = 0; i < num; i++) {
        MBPlayerRotateStart(players[i], 180, 15);
    }

    while (!MBPlayerRotateCheck(players[0])) {
        HuPrcVSleep();
    }
    MBCameraFocusPlayerSet(-1);
    MBCameraPosViewSet(&camPos, &camRot, NULL, 2000.0f, -1.0f, 30);
    MBCameraMotionWait();
    if (GWPartyGet() != FALSE) {
        for (i = 0; i < 4; i++) {
            order[i] = i;
        }
    } else {
        for (i = 0; i < 4; i++) {
            order[i] = lbl_1_data_4C8[i];
        }
    }
    for (i = 0; i < 100; i++) {
        a = MBRandMod(4);
        b = MBRandMod(4);
        tmp = order[a];
        order[a] = order[b];
        order[b] = tmp;
    }
    if (!GWMgComDispGet() && MBPlayerPlayerCheck(playerNo) != 0) {
        MBWipeSpecialFadeInCreate(1, 60);
        for (i = 0; i < num; i++) {
            MBPlayerRotYSet(players[i], 0.0f);
            MBPlayerCommonMotionCreate(players[i], 12);
            MBPlayerCommonMotionCreate(players[i], 13);
        }
        MBStatusDispForceSetAll(FALSE);
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != players[0] && i != players[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        for (i = 0; i < num; i++) {
            kindTmp = order[i];
            switch (kindTmp) {
                case 0:
                    MBPlayerWinLoseVoicePlay(players[i], 10, 0x207);
                    MBPlayerMotionShiftSet(players[i], 10, 0.0f, 8.0f, 0);
                    break;
                case 1:
                    MBPlayerMotionShiftSet(players[i], 9, 0.0f, 8.0f, 0);
                    CharFXPlay(GwPlayer[players[i]].charNo, 0x201);
                    W01CoinAddPlayer(players[i], 5);
                    break;
                case 2:
                    MBPlayerMotionShiftSet(players[i], 12, 0.0f, 8.0f, 0);
                    CharFXPlay(GwPlayer[players[i]].charNo, 0x1FB);
                    W01StarAddPlayer(players[i], 1);
                    break;
                case 3:
                    CharFXPlay(GwPlayer[players[i]].charNo, 0x207);
                    MBPlayerMotionShiftSet(players[i], 13, 0.0f, 8.0f, 0);
                    W01StarAddPlayer(players[i], -1);
                    break;
            }
            while (!MBPlayerMotionEndCheck(players[i])) {
                HuPrcVSleep();
            }
        }
        HuPrcSleep(30);
        MBWipeSpecialFadeInCreate(1, 60);
        for (i = 0; i < num; i++) {
            MBPlayerMotionSet(players[i], 1, 0x40000001);
            MBPlayerCommonMotionKill(players[i], 12);
            MBPlayerCommonMotionKill(players[i], 13);
        }
    } else {
        MBWipeSpecialFadeInCreate(1, 60);
        MBModelDispSet((s16)lbl_1_bss_32E4.snapMdl, FALSE);
        for (i = 0; i < 4; i++) {
            MBModelDispSet((s16)lbl_1_bss_32E4.mdlCC[i], TRUE);
            lbl_1_bss_321C[i].unk00 = mdl = MBModelCreate(0xF10012, NULL, TRUE);
            MBMotionTimeSet(mdl, 0.0f);
            MBMotionSpeedSet(mdl, 0.0f);
            switch (order[i]) {
                case 0:
                    lbl_1_bss_321C[i].id = -1;
                    lbl_1_bss_321C[i].kind = 0;
                    break;
                case 1:
                    lbl_1_bss_321C[i].id = mdl = MBModelCreate(0xF10023, NULL, FALSE);
                    MBModelDispSet(mdl, FALSE);
                    lbl_1_bss_321C[i].kind = W01STAROBJ_MODEL;
                    break;
                case 2:
                    lbl_1_bss_321C[i].id = mdl = MBStarObjCreate();
                    MBStarObjDispSet(mdl, FALSE);
                    lbl_1_bss_321C[i].kind = W01STAROBJ_STAR;
                    break;
                case 3:
                    lbl_1_bss_321C[i].id = mdl = MBZtarObjCreate();
                    MBZtarObjDispSet(mdl, FALSE);
                    lbl_1_bss_321C[i].kind = W01STAROBJ_ZTAR;
                    break;
            }
            lbl_1_bss_31FC[i] = i;
        }
        HuDataDirClose(0xF10000);
        for (i = 0; i < 4; i++) {
            id = (s16)MBModelIDGet((s16)lbl_1_bss_32E4.mdlCC[i]);
            Hu3DModelObjMtxGet(id, (char *)lbl_1_data_4D8, mtx);
            lbl_1_bss_321C[i].pos14.x = mtx[0][3];
            lbl_1_bss_321C[i].pos14.y = mtx[1][3];
            lbl_1_bss_321C[i].pos14.z = mtx[2][3];
            MBModelPosSetV((s16)lbl_1_bss_321C[i].unk00, &lbl_1_bss_321C[i].pos14);
            lbl_1_bss_321C[i].pos20 = lbl_1_bss_321C[i].pos14;
            W01StarObjPosSet(i, &lbl_1_bss_321C[i].pos20);
        }
        MBStatusDispForceSetAll(FALSE);
        for (i = 0; i < MBPlayerNum; i++) {
            if (i != players[0] && i != players[1]) {
                MBPlayerDispSet(i, FALSE);
            }
        }
        MBWipeSpecialFadeOutCreate(1, 60);
        HuPrcVSleep();
        if (GWPartyGet() == FALSE) {
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x130040, 12);
            MBWinWait(winId);
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x130041, 12);
            MBWinWait(winId);
        } else {
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x130011, 12);
            MBWinWait(winId);
            MBAudFXPlay(0x33A);
            winId = MBWinCreate(1, 0x130012, 12);
            MBWinWait(winId);
        }
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130013, 12);
        MBWinWait(winId);
        for (i = 0; i < 4; i++) {
            MBMotionTimeSet((s16)lbl_1_bss_321C[i].unk00, 0.0f);
            MBMotionSpeedSet((s16)lbl_1_bss_321C[i].unk00, 1.0f);
            MBAudFXPosPlay(0x485, (Vec *)&lbl_1_bss_321C[i].pos14);
        }
        while (!MBMotionEndCheck((s16)lbl_1_bss_321C[0].unk00)) {
            HuPrcVSleep();
        }
        for (i = 0; i < 4; i++) {
            W01StarObjDispSet(i, TRUE);
            scale.x = scale.y = scale.z = 0.0f;
            W01StarObjScaleSet(i, &scale);
        }
        lbl_1_bss_20 = MBAudFXPlay(0x21);
        MBAudFXPlay(0x22);
        for (i = 0; (u32)i < 60; i++) {
            t = i / 60.0f;
            for (j = 0; j < 4; j++) {
                pos = lbl_1_bss_321C[j].pos20;
                pos.y += 100.0f * (2.0f * MBSinDeg(90.0f * t));
                W01StarObjPosSet(j, &pos);
                scale.x = scale.y = scale.z = 0.3f + 0.7f * MBSinDeg(90.0f * t);
                W01StarObjScaleSet(j, &scale);
            }
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        for (i = 0; (u32)i < 60; i++) {
            t = i / 60.0f;
            for (j = 0; j < 4; j++) {
                pos = lbl_1_bss_321C[j].pos20;
                pos.y += 100.0f * (2.0f * MBCosDeg(90.0f * t));
                W01StarObjPosSet(j, &pos);
                scale.x = scale.y = scale.z = 0.3f + 0.7f * MBCosDeg(90.0f * t);
                W01StarObjScaleSet(j, &scale);
            }
            HuPrcVSleep();
        }
        MBAudFXStop(lbl_1_bss_20);
        lbl_1_bss_20 = -1;
        for (i = 0; i < 4; i++) {
            W01StarObjDispSet(i, FALSE);
            MBModelAttrSet((s16)lbl_1_bss_321C[i].unk00, 0x40000004);
            MBMotionSpeedSet((s16)lbl_1_bss_321C[i].unk00, 1.0f);
        }
        HuPrcSleep(120);
        for (i = 0; i < 4; i++) {
            lbl_1_bss_31EC[i] = 0;
            lbl_1_bss_31DC[i] = 0;
        }
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130014, 12);
        MBWinWait(winId);
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130015, 12);
        MBWinWait(winId);
        lbl_1_bss_31D8 = 20;
        cnt = 0;
        while (lbl_1_bss_31D8 != 0) {
            MBAudFXPlay(0x488);
            fn_1_10C00(++cnt);
            lbl_1_bss_31D8 = lbl_1_bss_31D8 - 1;
        }
        for (i = 0, cnt = 0; i < 4; i++) {
            MBModelPosGet((s16)lbl_1_bss_32E4.mdlCC[i], &base[i]);
            if (lbl_1_bss_31EC[i] != 0) {
                cnt++;
            }
        }
        while (cnt != 0) {
            for (i = 0, cnt = 0; i < 4; i++) {
                if (lbl_1_bss_31EC[i] != 0) {
                    t = (float)lbl_1_bss_31DC[i] / 12.0f;
                    s = MBSinDeg(90.0f * t);
                    MBModelPosSet((s16)lbl_1_bss_32E4.mdlCC[i], base[i].x, 100.0f * s + base[i].y, base[i].z);
                    id = (s16)MBModelIDGet((s16)lbl_1_bss_32E4.mdlCC[i]);
                    Hu3DModelObjMtxGet(id, (char *)lbl_1_data_4D8, mtx);
                    lbl_1_bss_321C[lbl_1_bss_31FC[i]].pos14.x = mtx[0][3];
                    lbl_1_bss_321C[lbl_1_bss_31FC[i]].pos14.y = mtx[1][3];
                    lbl_1_bss_321C[lbl_1_bss_31FC[i]].pos14.z = mtx[2][3];
                    MBModelPosSetV((s16)lbl_1_bss_321C[lbl_1_bss_31FC[i]].unk00,
                                   &lbl_1_bss_321C[lbl_1_bss_31FC[i]].pos14);
                    lbl_1_bss_31DC[i]++;
                    if ((float)lbl_1_bss_31DC[i] > 12.0f) {
                        lbl_1_bss_31EC[i] = 0;
                    }
                    if (lbl_1_bss_31EC[i] != 0) {
                        cnt++;
                    }
                }
            }
            HuPrcVSleep();
        }
        lastPick = -1;
        prevKind = -1;
        for (i = 0; i < num; i++) {
            for (j = 0; j < 4; j++) {
                choice[j] = -1;
            }
            for (j = 0, nChoice = 0; j < 4; j++) {
                if (lastPick != j) {
                    choice[nChoice] = j;
                    nChoice++;
                }
            }
            if (num == 1) {
                MBAudFXPlay(0x33A);
                winId = MBWinCreate(1, 0x130016, 12);
                MBWinWait(winId);
            } else {
                MBAudFXPlay(0x33A);
                winId = MBWinCreate(1, 0x130019 + i, 12);
                MBWinInsertMesSet(winId, MBPlayerNameMesGet(players[i]), 0);
                MBWinWait(winId);
            }
            winId = MBWinCreateHelp(0x130028);
            MBWinPosSet(winId, 188, 376);
            MBWinPadTrigInsertMesSet(winId, 0, 0);
            MBWinPadStkInsertMesSet(winId, 0, 1);
            esp = espEntry(MBBoardDataNumGet(0x80001), 2000, 0);
            espDispOn(esp);
            espDrawNoSet(esp, 0x20);
            espAttrSet(esp, 1);
            espBankSet(esp, 0);
            hold = 0;
            cursor = 0;
            if (lastPick == 0) {
                objPos = lbl_1_bss_321C[lbl_1_bss_31FC[1]].pos14;
            } else {
                objPos = lbl_1_bss_321C[lbl_1_bss_31FC[0]].pos14;
            }
            objPos.x -= 100.0f;
            objPos.y += 200.0f;
            Hu3D3Dto2D(&objPos, 1, &cursorPos);
            espPosSet(esp, cursorPos.x, cursorPos.y);
            timer = 600;
            mesNo = 10;
            mesId = GMesCreate(1, mesNo, -1, -1);
            HuSprGrpDrawNoSet(GMesGet(mesId)->grpId[0], 0x20);
            HuPrcVSleep();
            if (GwPlayer[players[i]].comF) {
                comTarget = MBRandMod(nChoice);
            }
            if ((float)(u32)(frand() & 0xFFFF) * (1.0f / 65536.0f) >= 0.5f) {
                comDir = 10;
            } else {
                comDir = -10;
            }
            comTimer = MBRandMod(20) + 20;
            while (TRUE) {
                if (mesId == -1) {
                    break;
                }
                if (!GwPlayer[players[i]].comF) {
                    if (hold <= 0) {
                        stkX = MBPadStkX(players[i]);
                        stkY = MBPadStkY(players[i]);
                        btn = MBPadBtnADown(players[i]);
                    } else {
                        stkX = stkY = stkU = 0;
                        hold--;
                    }
                    if (btn != 0) {
                        break;
                    }
                } else {
                    if (cursor == comTarget && hold <= 0 && comTimer <= 0) {
                        btn = 1;
                        break;
                    }
                    if (hold <= 0) {
                        if (comTimer-- <= 0) {
                            stkX = comDir;
                            comTimer = MBRandMod(20) + 20;
                        }
                    } else {
                        stkX = stkY = stkU = 0;
                        hold--;
                    }
                }
                if (stkX < -8) {
                    hold = 19;
                    cursor--;
                } else if (stkX > 8) {
                    hold = 19;
                    cursor++;
                }
                if (cursor < 0) {
                    cursor = nChoice - 1;
                } else if (cursor > nChoice - 1) {
                    cursor = 0;
                }
                objPos = lbl_1_bss_321C[lbl_1_bss_31FC[choice[cursor]]].pos14;
                objPos.x -= 100.0f;
                objPos.y += 200.0f;
                Hu3D3Dto2D(&objPos, 1, &target);
                cursorPos.x = cursorPos.x + 0.1f * (target.x - cursorPos.x);
                cursorPos.y = cursorPos.y + 0.1f * (target.y - cursorPos.y);
                espPosSet(esp, cursorPos.x, cursorPos.y);
                if (timer >= 0) {
                    timer--;
                    if (timer >= 0) {
                        GMesDispSet(mesId, 1, (s16)((timer + 59) / 60));
                    } else {
                        GMesDispSet(mesId, 2, -1);
                        mesId = -1;
                    }
                }
                HuPrcVSleep();
            }
            if (mesId >= 0) {
                GMesDispSet(mesId, 2, -1);
                mesId = -1;
            }
            MBWinKill(winId);
            winId = -1;
            espKill(esp);
            slot = lbl_1_bss_31FC[choice[cursor]];
            lastPick = cursor;
            MBAudFXPosPlay(0x485, (Vec *)&lbl_1_bss_321C[slot].pos14);
            MBModelAttrReset((s16)lbl_1_bss_321C[slot].unk00, 0x40000004);
            MBMotionTimeSet((s16)lbl_1_bss_321C[slot].unk00, 0.0f);
            MBMotionSpeedSet((s16)lbl_1_bss_321C[slot].unk00, 1.0f);
            MBPlayerRotateStart(players[i], 0, 15);
            while (!MBMotionEndCheck((s16)lbl_1_bss_321C[slot].unk00)) {
                HuPrcVSleep();
            }
            if (lbl_1_bss_321C[slot].kind == 0) {
                MBAudFXPlay(0x33B);
                winId = MBWinCreate(1, 0x13001E, 12);
                MBWinWait(winId);
                MBPlayerWinLoseVoicePlay(players[i], 10, 0x207);
                MBPlayerMotionShiftSet(players[i], 10, 0.0f, 8.0f, 0);
                while (!MBPlayerMotionEndCheck(players[i])) {
                    HuPrcVSleep();
                }
                MBPlayerMotionShiftSet(players[i], 1, 0.0f, 8.0f, 0x40000001);
            } else {
                lbl_1_bss_321C[slot].pos20 = lbl_1_bss_321C[slot].pos14;
                W01StarObjPosSet(slot, &lbl_1_bss_321C[slot].pos20);
                W01StarObjDispSet(slot, TRUE);
                if (lbl_1_bss_321C[slot].kind == W01STAROBJ_STAR) {
                    lbl_1_bss_20 = MBAudFXPlay(0x21);
                    MBAudFXPlay(0x22);
                } else {
                    lbl_1_bss_20 = -1;
                }
                for (j = 0; (u32)j <= 60; j++) {
                    t = j / 60.0f;
                    pos = lbl_1_bss_321C[slot].pos20;
                    pos.y += 100.0f * (2.0f * MBSinDeg(90.0f * t));
                    W01StarObjPosSet(slot, &pos);
                    scale.x = scale.y = scale.z = 0.3f + 0.7f * MBSinDeg(90.0f * t);
                    W01StarObjScaleSet(slot, &scale);
                    HuPrcVSleep();
                }
                lbl_1_bss_321C[slot].pos20 = pos;
                HuPrcSleep(30);
                switch (lbl_1_bss_321C[slot].kind) {
                    case W01STAROBJ_MODEL:
                        MBAudFXPlay(0x33A);
                        winId = MBWinCreate(1, 0x13001C, 12);
                        MBWinWait(winId);
                        break;
                    case W01STAROBJ_STAR:
                        MBAudFXPlay(0x339);
                        winId = MBWinCreate(1, 0x13001B, 12);
                        MBWinWait(winId);
                        _SetFlag(0x10022);
                        MBMusPauseFadeOut(0, 1, 1000);
                        break;
                    case W01STAROBJ_ZTAR:
                        MBAudFXPlay(0x33B);
                        winId = MBWinCreate(1, 0x13001D, 12);
                        MBWinWait(winId);
                        break;
                }
                MBStatusDispFocusSet(MBPlayerGrpGet(playerNo), TRUE);
                while (!MBStatusMoveCheck(MBPlayerGrpGet(playerNo))) {
                    HuPrcVSleep();
                }
            }
            if (GWPartyGet() != FALSE) {
                if (num == 1) {
                    if (lbl_1_bss_321C[slot].kind != W01STAROBJ_STAR) {
                        fn_1_11B14(players[i], slot, 1);
                    } else {
                        fn_1_11B14(players[i], slot, 0);
                    }
                } else if (num == 2) {
                    if (i == 0) {
                        fn_1_11B14(players[i], slot, 0);
                    } else if (prevKind == 2 || lbl_1_bss_321C[slot].kind == W01STAROBJ_STAR) {
                        fn_1_11B14(players[i], slot, 0);
                    } else {
                        fn_1_11B14(players[i], slot, 1);
                    }
                }
            } else {
                fn_1_11B14(playerNo, slot, 0);
                if (lbl_1_bss_321C[slot].kind == W01STAROBJ_ZTAR) {
                    MBAudFXPlay(0x33A);
                    winId = MBWinCreate(1, 0x130042, 12);
                    MBWinWait(winId);
                    for (j = 0; j < 4; j++) {
                        slot2 = lbl_1_bss_31FC[choice[j]];
                        if (slot != slot2) {
                            MBModelAttrReset((s16)lbl_1_bss_321C[slot2].unk00, 0x40000004);
                            MBMotionTimeSet((s16)lbl_1_bss_321C[slot2].unk00, 0.0f);
                            MBMotionSpeedSet((s16)lbl_1_bss_321C[slot2].unk00, 1.0f);
                            MBAudFXPosPlay(0x485, (Vec *)&lbl_1_bss_321C[slot2].pos14);
                        }
                    }
                    HuPrcSleep((int)MBMotionMaxTimeGet((s16)lbl_1_bss_321C[0].unk00));
                    for (j = 0; j < 4; j++) {
                        slot2 = lbl_1_bss_31FC[choice[j]];
                        if (slot != slot2) {
                            W01StarObjDispSet(slot2, TRUE);
                            scale.x = scale.y = scale.z = 0.0f;
                            W01StarObjScaleSet(slot2, &scale);
                        }
                    }
                    for (j = 0; (u32)j < 60; j++) {
                        t = j / 60.0f;
                        for (k = 0; k < 4; k++) {
                            slot2 = lbl_1_bss_31FC[choice[k]];
                            if (slot != slot2) {
                                pos = lbl_1_bss_321C[slot2].pos14;
                                pos.y += 100.0f * (2.0f * MBSinDeg(90.0f * t));
                                W01StarObjPosSet(slot2, &pos);
                                scale.x = scale.y = scale.z = 0.3f + 0.7f * MBSinDeg(90.0f * t);
                                W01StarObjScaleSet(slot2, &scale);
                            }
                        }
                        HuPrcVSleep();
                    }
                    HuPrcSleep(60);
                    for (j = 0; (u32)j < 60; j++) {
                        t = j / 60.0f;
                        for (k = 0; k < 4; k++) {
                            slot2 = lbl_1_bss_31FC[choice[k]];
                            if (slot != slot2) {
                                pos = lbl_1_bss_321C[slot2].pos14;
                                pos.y += 100.0f * (2.0f * MBCosDeg(90.0f * t));
                                W01StarObjPosSet(slot2, &pos);
                                scale.x = scale.y = scale.z = 0.3f + 0.7f * MBCosDeg(90.0f * t);
                                W01StarObjScaleSet(slot2, &scale);
                            }
                        }
                        HuPrcVSleep();
                    }
                    for (j = 0; j < 4; j++) {
                        slot2 = lbl_1_bss_31FC[choice[j]];
                        if (slot != slot2) {
                            W01StarObjDispSet(slot2, FALSE);
                            MBModelAttrSet((s16)lbl_1_bss_321C[slot2].unk00, 0x40000004);
                            MBMotionSpeedSet((s16)lbl_1_bss_321C[slot2].unk00, 1.0f);
                        }
                    }
                    HuPrcSleep(60);
                }
            }
            prevKind = lbl_1_bss_321C[slot].kind;
        }
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130017, 12);
        MBWinWait(winId);
        if (lbl_1_bss_20 != -1) {
            MBAudFXStop(lbl_1_bss_20);
        }
        for (i = 0; i < num; i++) {
            MBPlayerRotateStart(players[i], 0, 15);
        }
        while (!MBPlayerRotateCheck(players[0])) {
            HuPrcVSleep();
        }
        if (num == 2) {
            while (!MBPlayerRotateCheck(players[1])) {
                HuPrcVSleep();
            }
        }
        HuPrcSleep(10);
        MBWipeSpecialFadeInCreate(1, 60);
        MBPlayerRotYSet(playerNo, 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.snapMdl, TRUE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.snapMdl, 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.snapMdl, 1.5f);
        for (i = 0; i < 4; i++) {
            MBModelDispSet((s16)lbl_1_bss_32E4.mdlCC[i], FALSE);
            MBModelKill((s16)lbl_1_bss_321C[i].unk00);
            switch (order[i]) {
                case 0:
                    break;
                case 1:
                    MBModelKill((s16)lbl_1_bss_321C[i].id);
                    break;
                case 2:
                    MBStarObjKill(lbl_1_bss_321C[i].id);
                    break;
                case 3:
                    MBZtarObjKill(lbl_1_bss_321C[i].id);
                    break;
            }
        }
    }
    MBCameraViewWarp(playerNo, 1);
    MBStatusDispForceSet(MBPlayerGrpGet(playerNo), FALSE);
    MBStatusDispForceSetAll(TRUE);
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != players[0] && i != players[1]) {
            MBPlayerDispSet(i, TRUE);
        }
    }
    MBWipeSpecialFadeOutCreate(1, 60);
    HuPrcVSleep();
}

void fn_1_10B68(void)
{
    int i;
    if (lbl_1_bss_32E4.snapMdl != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.snapMdl);
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_32E4.mdlCC[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdlCC[i]);
        }
    }
}

/* Effect for fn_1_E498: hops pairs of the four hidden models (mdlCC) over their Star/Ztar objects and swaps the
 * object slots of each pair. The pair is chosen at random from data_4E0 (and data_540 when four models move). */
void fn_1_10C00(int a)
{
    HuVecF diff[4];
    HuVecF base[4];
    Mtx mtx;
    int arrIdx[4];
    int arrObj[4];
    int objB[4];
    int objA[4];
    int idxB[4];
    int idxA[4];
    HuVecF pos;
    int sa;
    int sb;
    int n;
    int i1;
    int i0;
    int r;
    int j0;
    int j1;
    int tmp;
    s16 id;
    int sc;
    int sd;
    int partyF;
    int j;
    int k;
    float t;
    float steps;
    float s;

    r = MBRandMod(12);
    if (a >= 15) {
        n = 4;
    } else {
        n = 2;
    }
    partyF = GwSystem.partyF;
    if (partyF != 0) {
        if (n == 2) {
            i0 = lbl_1_data_4E0[r][0];
            sa = lbl_1_bss_31FC[i0];
            if (lbl_1_bss_321C[sa].kind == W01STAROBJ_STAR) {
                i1 = lbl_1_data_4E0[r][1];
                sb = lbl_1_bss_31FC[i1];
            } else {
                for (k = 0; k < 4; k++) {
                    if (k != i0 && lbl_1_bss_321C[lbl_1_bss_31FC[k]].kind == W01STAROBJ_STAR) {
                        i1 = k;
                        sb = lbl_1_bss_31FC[i1];
                    }
                }
            }
        } else {
            i0 = lbl_1_data_4E0[r][0];
            i1 = lbl_1_data_4E0[r][1];
            sa = lbl_1_bss_31FC[i0];
            sb = lbl_1_bss_31FC[i1];
        }
    } else {
        i0 = lbl_1_data_4E0[r][0];
        i1 = lbl_1_data_4E0[r][1];
        sa = lbl_1_bss_31FC[i0];
        sb = lbl_1_bss_31FC[i1];
    }
    j0 = lbl_1_data_540[r][0];
    j1 = lbl_1_data_540[r][1];
    sc = lbl_1_bss_31FC[j0];
    sd = lbl_1_bss_31FC[j1];
    objB[0] = objA[1] = sa;
    objB[1] = objA[0] = sb;
    objB[2] = objA[3] = sc;
    objB[3] = objA[2] = sd;
    idxB[0] = idxA[1] = i0;
    idxB[1] = idxA[0] = i1;
    idxB[2] = idxA[3] = j0;
    idxB[3] = idxA[2] = j1;
    for (k = 0; k < n; k++) {
        PSVECSubtract(&lbl_1_bss_321C[objA[k]].pos14, &lbl_1_bss_321C[objB[k]].pos14, &diff[k]);
        if (diff[k].y < 0.0f) {
            diff[k].y = 0.0f;
        }
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], 1.5f);
        MBModelAttrSet((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], 0);
        if (lbl_1_bss_31EC[idxB[k]] != 0 && lbl_1_bss_31EC[idxA[k]] != 0) {
            diff[k].y += 100.0f;
        }
    }
    t = (float)a / (float)lbl_1_bss_31D8;
    if (t >= 1.0f) {
        t = 1.0f;
    }
    steps = 30.0f * MBCosDeg(55.0f * t);
    for (j = 0; j < 4; j++) {
        MBModelPosGet((s16)lbl_1_bss_32E4.mdlCC[j], &base[j]);
    }
    for (k = 0; (float)k <= steps; k++) {
        t = (float)k / steps;
        s = MBSinDeg(90.0f * t);
        for (j = 0; j < n; j++) {
            pos.x = s * diff[j].x + lbl_1_bss_321C[objB[j]].pos14.x;
            pos.z = s * diff[j].z + lbl_1_bss_321C[objB[j]].pos14.z;
            if (j % 2 == 0) {
                pos.y = s * diff[j].y + lbl_1_bss_321C[objB[j]].pos14.y + 5.0f * (100.0f * MBSinDeg(180.0f * t));
            } else {
                pos.y = s * diff[j].y + lbl_1_bss_321C[objB[j]].pos14.y + 2.5f * (100.0f * MBSinDeg(180.0f * t));
            }
            MBModelPosSetV((s16)lbl_1_bss_321C[objB[j]].unk00, &pos);
        }
        if (t >= 0.5f) {
            for (j = 0; j < n; j++) {
                MBModelAttrSet((s16)lbl_1_bss_32E4.mdlCC[idxB[j]], 0x40000004);
            }
        }
        for (j = 0; j < 4; j++) {
            if (lbl_1_bss_31EC[j] != 0) {
                float sn;
                s = (float)lbl_1_bss_31DC[j] / 12.0f;
                sn = MBSinDeg(90.0f * s);
                MBModelPosSet((s16)lbl_1_bss_32E4.mdlCC[j], base[j].x, 100.0f * sn + base[j].y, base[j].z);
                lbl_1_bss_31DC[j]++;
                if ((float)lbl_1_bss_31DC[j] > 12.0f) {
                    lbl_1_bss_31EC[j] = 0;
                }
                if (n <= 2 && sa != lbl_1_bss_31FC[j] && sb != lbl_1_bss_31FC[j]) {
                    id = (s16)MBModelIDGet((s16)lbl_1_bss_32E4.mdlCC[j]);
                    Hu3DModelObjMtxGet(id, (char *)lbl_1_data_4D8, mtx);
                    lbl_1_bss_321C[lbl_1_bss_31FC[j]].pos14.x = mtx[0][3];
                    lbl_1_bss_321C[lbl_1_bss_31FC[j]].pos14.y = mtx[1][3];
                    lbl_1_bss_321C[lbl_1_bss_31FC[j]].pos14.z = mtx[2][3];
                    MBModelPosSetV((s16)lbl_1_bss_321C[lbl_1_bss_31FC[j]].unk00, &lbl_1_bss_321C[lbl_1_bss_31FC[j]].pos14);
                }
            }
        }
        HuPrcVSleep();
    }
    for (k = 0; k < n; k++) {
        PSVECAdd(&lbl_1_bss_321C[objB[k]].pos14, &diff[k], &lbl_1_bss_321C[objB[k]].pos14);
        MBModelPosSetV((s16)lbl_1_bss_321C[objB[k]].unk00, &lbl_1_bss_321C[objB[k]].pos14);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], 0.0f);
        MBModelAttrReset((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], 0x40000004);
    }
    tmp = lbl_1_bss_31FC[i0];
    lbl_1_bss_31FC[i0] = lbl_1_bss_31FC[i1];
    lbl_1_bss_31FC[i1] = tmp;
    if (n > 2) {
        tmp = lbl_1_bss_31FC[j0];
        lbl_1_bss_31FC[j0] = lbl_1_bss_31FC[j1];
        lbl_1_bss_31FC[j1] = tmp;
    }
    for (k = 0; k < n; k++) {
        MBModelPosGet((s16)lbl_1_bss_32E4.mdlCC[idxB[k]], &base[idxB[k]]);
        arrIdx[k] = idxB[k];
        arrObj[k] = lbl_1_bss_31FC[idxB[k]];
    }
    for (k = 2; (u32)k <= 6; k++) {
        t = (float)k / 6.0f;
        s = MBSinDeg(90.0f * t);
        for (j = 0; j < n; j++) {
            sa = arrIdx[j];
            sb = arrObj[j];
            MBModelPosSet((s16)lbl_1_bss_32E4.mdlCC[sa], base[sa].x, base[sa].y - 100.0f * s, base[sa].z);
            id = (s16)MBModelIDGet((s16)lbl_1_bss_32E4.mdlCC[sa]);
            Hu3DModelObjMtxGet(id, (char *)lbl_1_data_4D8, mtx);
            lbl_1_bss_321C[sb].pos14.x = mtx[0][3];
            lbl_1_bss_321C[sb].pos14.y = mtx[1][3];
            lbl_1_bss_321C[sb].pos14.z = mtx[2][3];
            MBModelPosSetV((s16)lbl_1_bss_321C[sb].unk00, &lbl_1_bss_321C[sb].pos14);
        }
        HuPrcVSleep();
    }
    for (k = 0; k < n; k++) {
        lbl_1_bss_31EC[idxB[k]] = 1;
        lbl_1_bss_31DC[idxB[k]] = 0;
    }
}

void fn_1_11B14(int playerNo, int idx, int flag)
{
    W01STAROBJ *obj = &lbl_1_bss_321C[idx];
    HuVecF playerPos;
    HuVecF rot;
    HuVecF scale;
    HuVecF pos;
    HuVecF diff;
    int i;
    float t;
    float s;
    float c;
    int starIdx;
    int winId;
    int jingle;

    rot.x = rot.y = rot.z = 0.0f;
    MBPlayerPosGet(playerNo, &playerPos);
    playerPos.y += 300.0f;
    if (obj->kind != 0) {
        diff.x = playerPos.x - obj->pos20.x;
        diff.y = playerPos.y - obj->pos20.y;
        diff.z = playerPos.z - obj->pos20.z;
        for (i = 0; (u32)i <= 42; i++) {
            t = i / 42.0f;
            s = MBSinDeg(90.0f * t);
            pos.x = obj->pos20.x + diff.x * s;
            pos.y = obj->pos20.y + diff.y * s + 100.0 * (3.0 * MBSinDeg(180.0f * t));
            pos.z = obj->pos20.z + diff.z * s;
            W01StarObjPosSet(idx, &pos);
            HuPrcVSleep();
        }
        HuPrcSleep(30);
    }
    switch (obj->kind) {
        case 0:
            break;
        case W01STAROBJ_MODEL:
            for (i = 0; (u32)i <= 42; i++) {
                t = i / 42.0f;
                c = MBCosDeg(90.0f * t);
                pos.x = playerPos.x + 2.0f * (100.0f * (MBSinDeg(270.0f * t) * MBSinDeg(180.0f * t)));
                pos.z = playerPos.z + 2.0f * (100.0f * (MBCosDeg(270.0f * t) * MBSinDeg(180.0f * t)));
                pos.y = playerPos.y - 2.0f * (100.0f * MBSinDeg(90.0f * t));
                scale.x = scale.y = scale.z = c;
                MBModelPosSetV((s16)obj->id, &pos);
                MBModelScaleSetV((s16)obj->id, &scale);
                HuPrcVSleep();
            }
            MBPlayerMotionShiftSet(playerNo, 9, 0.0f, 8.0f, 0);
            CharFXPlay(GwPlayer[playerNo].charNo, 0x201);
            MBCoinAddProcExec(0, playerNo, 5, -1, 1, 1, 0, 1);
            while (!MBPlayerMotionEndCheck(playerNo)) {
                HuPrcVSleep();
            }
            MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
            break;
        case W01STAROBJ_STAR:
        case W01STAROBJ_ZTAR:
            MBPlayerCommonMotionCreate(playerNo, 12);
            MBPlayerCommonMotionCreate(playerNo, 13);
            for (i = 0; (u32)i <= 60; i++) {
                t = i / 60.0f;
                c = MBCosDeg(90.0f * t);
                s = MBSinDeg(90.0f * t);
                rot.y = 720.0f * c;
                pos = playerPos;
                pos.y = playerPos.y - 200.0f * s;
                scale.x = scale.y = scale.z = c;
                if (obj->kind == W01STAROBJ_STAR) {
                    MBStarObjPosSetV(obj->id, &pos);
                    MBStarObjRotSetV(obj->id, &rot);
                    MBStarObjScaleSetV(obj->id, &scale);
                } else if (obj->kind == W01STAROBJ_ZTAR) {
                    MBZtarObjPosSetV(obj->id, &pos);
                    MBZtarObjRotSetV(obj->id, &rot);
                    MBZtarObjScaleSetV(obj->id, &scale);
                }
                if (t >= 0.8f && obj->kind == W01STAROBJ_STAR) {
                    MBStarObjDispFlagSet(obj->id, FALSE);
                }
                HuPrcVSleep();
            }
            if (obj->kind == W01STAROBJ_STAR && lbl_1_bss_20 != -1) {
                MBAudFXStop(lbl_1_bss_20);
                lbl_1_bss_20 = -1;
                MBAudFXPlay(0x1F);
            }
            if (obj->kind == W01STAROBJ_STAR) {
                jingle = MBMusJinglePlay(0x5F);
                MBStarObjDispSet(obj->id, FALSE);
                MBPlayerMotionShiftSet(playerNo, 12, 0.0f, 8.0f, 0);
                CharFXPlay(GwPlayer[playerNo].charNo, 0x1FB);
                MBCoinAddProcExec(1, playerNo, 1, 1, 1, 1, 0, 1);
                MBMusJingleWait(jingle);
                _ClearFlag(0x10022);
                MBMusBoardPlay();
            } else if (obj->kind == W01STAROBJ_ZTAR) {
                MBZtarObjDispSet(obj->id, FALSE);
                MBPlayerMotionShiftSet(playerNo, 13, 0.0f, 8.0f, 0);
                CharFXPlay(GwPlayer[playerNo].charNo, 0x207);
                MBCoinAddProcExec(1, playerNo, -1, 1, 1, 1, 0, 1);
            }
            while (!MBPlayerMotionEndCheck(playerNo)) {
                HuPrcVSleep();
            }
            HuPrcSleep(10);
            MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
            HuPrcSleep(10);
            MBPlayerCommonMotionKill(playerNo, 12);
            MBPlayerCommonMotionKill(playerNo, 13);
            break;
    }
    if (flag != 0 && obj->kind != W01STAROBJ_STAR) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_321C[lbl_1_bss_31FC[i]].kind == W01STAROBJ_STAR) {
                starIdx = lbl_1_bss_31FC[i];
            }
        }
        MBAudFXPlay(0x33A);
        winId = MBWinCreate(1, 0x130018, 12);
        MBWinWait(winId);
        MBAudFXPosPlay(0x485, &lbl_1_bss_321C[starIdx].pos14);
        MBModelAttrReset((s16)lbl_1_bss_321C[starIdx].unk00, 0x40000004);
        MBMotionTimeSet((s16)lbl_1_bss_321C[starIdx].unk00, 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_321C[starIdx].unk00, 1.0f);
        while (!MBMotionEndCheck((s16)lbl_1_bss_321C[starIdx].unk00)) {
            HuPrcVSleep();
        }
        W01StarObjDispSet(starIdx, TRUE);
        scale.x = scale.y = scale.z = 0.0f;
        W01StarObjScaleSet(starIdx, &scale);
        lbl_1_bss_20 = MBAudFXPlay(0x21);
        MBAudFXPlay(0x22);
        for (i = 0; (u32)i < 60; i++) {
            t = i / 60.0f;
            playerPos = lbl_1_bss_321C[starIdx].pos14;
            playerPos.y += 100.0f * (2.0f * MBSinDeg(90.0f * t));
            W01StarObjPosSet(starIdx, &playerPos);
            scale.x = scale.y = scale.z = 0.3f + 0.7f * MBSinDeg(90.0f * t);
            W01StarObjScaleSet(starIdx, &scale);
            HuPrcVSleep();
        }
        HuPrcSleep(60);
    }
}

void W01StarObjPosSet(int idx, HuVecF *pos)
{
    W01STAROBJ *obj = &lbl_1_bss_321C[idx];

    switch (obj->kind) {
        case 0:
            break;
        case W01STAROBJ_MODEL:
            MBModelPosSet(obj->id, pos->x, pos->y, pos->z);
            break;
        case W01STAROBJ_STAR:
            MBStarObjPosSet(obj->id, pos->x, pos->y, pos->z);
            break;
        case W01STAROBJ_ZTAR:
            MBZtarObjPosSet(obj->id, pos->x, pos->y, pos->z);
            break;
    }
}

void W01StarObjDispSet(int idx, BOOL dispF)
{
    W01STAROBJ *obj = &lbl_1_bss_321C[idx];

    switch (obj->kind) {
        case 0:
            break;
        case W01STAROBJ_MODEL:
            MBModelDispSet(obj->id, dispF);
            break;
        case W01STAROBJ_STAR:
            MBStarObjDispSet(obj->id, dispF);
            break;
        case W01STAROBJ_ZTAR:
            MBZtarObjDispSet(obj->id, dispF);
            break;
    }
}

void W01StarObjScaleSet(int idx, HuVecF *scale)
{
    W01STAROBJ *obj = &lbl_1_bss_321C[idx];

    switch (obj->kind) {
        case 0:
            break;
        case W01STAROBJ_MODEL:
            MBModelScaleSet(obj->id, scale->x, scale->y, scale->z);
            break;
        case W01STAROBJ_STAR:
            MBStarObjScaleSet(obj->id, scale->x, scale->y, scale->z);
            break;
        case W01STAROBJ_ZTAR:
            MBZtarObjScaleSet(obj->id, scale->x, scale->y, scale->z);
            break;
    }
}

void fn_1_127A0(void)
{
    s32 modelId;
    int i;
    s16 mdlA;
    s16 mdlB;

    lbl_1_bss_32E4.mdl11C = (s16)MBModelCreate(0x110000, lbl_1_data_1A4, FALSE);
    MBMotionSet((s16)lbl_1_bss_32E4.mdl11C, 1, 0x40000001);
    MBMotionIdleSet((s16)lbl_1_bss_32E4.mdl11C, 1);
    modelId = (s16)MBModelCreate(0xF10026, NULL, FALSE);
    lbl_1_bss_32E4.mdl18 = modelId;
    MBModelDispSet(modelId, FALSE);
    MBMotionTimeSet(modelId, 0.0f);
    MBMotionSpeedSet(modelId, 1.0f);
    MBModelAttrSet(modelId, 0x40000001);
    HuDataDirClose(0x110000);
    for (i = 0; i < 3; i++) {
        lbl_1_bss_32E4.mdl1C[i] = (s16)MBModelCreate(0xF0041, NULL, TRUE);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl1C[i], FALSE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl1C[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl1C[i], 1.0f);
        mdlA = lbl_1_bss_32E4.mdl1C[i];
        MBModelAttrSet(mdlA, 0x40000001);
        lbl_1_bss_32E4.mdl28[i] = (s16)MBModelCreate(0xF0043, NULL, TRUE);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl28[i], FALSE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl28[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl28[i], 1.0f);
        mdlB = lbl_1_bss_32E4.mdl28[i];
        MBModelAttrSet(mdlB, 0x40000001);
        MBModelHookSet((s16)lbl_1_bss_32E4.mdl1C[i], lbl_1_data_5A0, (s16)lbl_1_bss_32E4.mdl28[i]);
        lbl_1_bss_32E4.mdl34[i] = (s16)MBModelCreate(0xF0042, NULL, TRUE);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl34[i], FALSE);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl34[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl34[i], 0.0f);
        MBModelScaleSet((s16)lbl_1_bss_32E4.mdl34[i], 4.0f, 4.0f, 4.0f);
        MBModelLayerSet((s16)lbl_1_bss_32E4.mdl34[i], 3);
    }
}

/* Koopa time event of the board (first entry of lbl_1_data_1C0): Koopa flies over three groups of spaces (event
 * bits 1..3, flag 3), throws something at each group, the players on those spaces are blown up and fall back,
 * and the group's spaces become type 4 flower-skip spaces without capsules. Ends by storing the current turn
 * in W01SAVE.unk14. */
void W01KoopaTimeEvent(void)
{
    HuVecF playerPos[8];
    HuVecF offset[8];
    HuVecF playerPos0[8];
    HuVecF masuPos[3];
    HuVecF diff[3];
    HuVecF startPos[3];
    int playerList[8];
    int timer[8];
    int cnt[3];
    s16 masuList[8];
    HuVecF pos;
    HuVecF camPos;
    int i;
    int k;
    int p;
    int n;
    int cntP;
    int done;
    int winId;
    s16 koopaMasu;
    u32 flag;
    s16 masuId;
    s16 id;
    float t;
    float u;

    MBStatusDispForceSetAll(FALSE);
    fn_1_127A0();
    for (i = 0; i < MBPlayerNum; i++) {
        masuId = GwPlayer[i].masuId;
        if ((MBMasuFlagGet(masuId) & 3) != 0) {
            MBPlayerPosFixSnapSet(i, 0);
            MBPlayerCommonMotionCreate(i, 0xB);
        }
        playerList[i] = -1;
        MBPlayerPosGet(i, &playerPos0[i]);
        MBPlayerDispSet(i, FALSE);
    }
    cntP = 0;
    koopaMasu = MBMasuMoveFlagFindPath(-1, 0x8000);
    MBMasuPosGet(koopaMasu, &pos);
    MBModelPosSetV((s16)lbl_1_bss_32E4.mdl11C, &pos);
    MBCameraFocusPlayerSet(-1);
    MBCameraMasuViewSet(koopaMasu, &lbl_1_data_5F4, &lbl_1_data_618.pos, 1000.0f, -1.0f, -1);
    MBMusPlay(0, 0x16, 0x7F, 0);
    MBWipeFadeInMain(60);
    HuPrcSleep(10);
    MBAudFXPlay(0x351);
    MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 3, 0.0f, 8.0f, FALSE);
    winId = MBWinCreate(1, 0x13001F, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBMotionShiftPlay((s16)lbl_1_bss_32E4.mdl11C, 2, 0.0f, 12.0f, 0);
    MBAudFXPlay(0x34D);
    winId = MBWinCreate(1, 0x130020, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXPlay(0x350);
    MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 4, 0.0f, 12.0f, FALSE);
    HuPrcSleep(25);
    MBModelPosGet((s16)lbl_1_bss_32E4.mdl11C, &pos);
    for (i = 0; i < 30; i++) {
        t = i / 30.0f;
        MBModelPosSet((s16)lbl_1_bss_32E4.mdl11C, pos.x, pos.y + 100.0f * (8.0f * MBSinDeg(90.0f * t)), pos.z);
        HuPrcVSleep();
    }
    MBModelDispSet((s16)lbl_1_bss_32E4.mdl11C, FALSE);
    MBWipeFadeOut();
    for (i = 0; i < 3; i++) {
        flag = MBMasuEventBitGet(i + 1, 3);
        n = MBMasuFlagMatchTblGet(flag, 3, masuList);
        for (k = 0; k < n; k++) {
            MBPlayerPosFix2(-1, masuList[k], 1);
        }
    }
    MBCameraPosViewSet(lbl_1_data_5D0, &lbl_1_data_600, NULL, 3000.0f, -1.0f, -1);
    camPos = lbl_1_data_5AC[0];
    MBModelDispSet((s16)lbl_1_bss_32E4.mdl11C, TRUE);
    MBModelDispSet((s16)lbl_1_bss_32E4.mdl18, TRUE);
    MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 1, 0.0f, 8.0f, 0x40000001);
    MBModelHookSet((s16)lbl_1_bss_32E4.mdl18, lbl_1_data_634, (s16)lbl_1_bss_32E4.mdl11C);
    MBModelPosSet((s16)lbl_1_bss_32E4.mdl18, camPos.x, 800.0f + camPos.y, camPos.z);
    for (i = 0; i < MBPlayerNum; i++) {
        masuId = GwPlayer[i].masuId;
        if ((MBMasuFlagGet(masuId) & 3) != 0) {
            MBPlayerDispSet(i, TRUE);
        }
    }
    MBWipeFadeIn();
    for (i = 0; i < 3; i++) {
        MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 1, 0.0f, 8.0f, 0x40000001);
        MBModelRotSet((s16)lbl_1_bss_32E4.mdl18, 0.0f, lbl_1_data_628[i], 0.0f);
        flag = MBMasuEventBitGet(i + 1, 3);
        n = MBMasuFlagMatchTblGet(flag, 3, masuList);
        cntP = 0;
        for (k = 0; k < n; k++) {
            for (p = 0; p < MBPlayerNum; p++) {
                masuId = GwPlayer[p].masuId;
                if (masuId == masuList[k]) {
                    playerList[cntP] = p;
                    MBPlayerPosGet(p, &playerPos[cntP]);
                    offset[cntP].x = 100.0f * (4.0f * MBSinDeg(360.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000))));
                    offset[cntP].y = 3000.0f;
                    offset[cntP].z = 100.0f * (4.0f * MBSinDeg(360.0f * (3.7252903e-9f * (float)MBRandMod(0x10000000))));
                    cntP++;
                }
            }
        }
        for (k = 0; (u32)k <= 0x2A; k++) {
            t = k / 42.0f;
            u = MBCosDeg(90.0f * t);
            MBModelPosSet((s16)lbl_1_bss_32E4.mdl18, camPos.x, camPos.y + 900.0f * u, camPos.z);
            HuPrcVSleep();
        }
        MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 3, 0.0f, 8.0f, FALSE);
        while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl11C)) {
            HuPrcVSleep();
        }
        for (k = 0; k < n; k++) {
            MBMasuPosGet(masuList[k], &masuPos[k]);
        }
        for (k = 0; k < 3; k++) {
            startPos[k] = camPos;
            diff[k].x = masuPos[k].x - startPos[k].x;
            diff[k].y = masuPos[k].y - startPos[k].y;
            diff[k].z = masuPos[k].z - startPos[k].z;
            MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl1C[k], 0.0f);
            MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl1C[k], 1.0f);
            id = (s16)lbl_1_bss_32E4.mdl1C[k];
            MBModelAttrSet(id, 0x40000001);
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl1C[k], TRUE);
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl28[k], TRUE);
            MBAudFXPlay(0x324);
        }
        for (k = 0; (u32)k <= 0x18; k++) {
            t = k / 24.0f;
            for (p = 0; p < 3; p++) {
                MBModelPosSet((s16)lbl_1_bss_32E4.mdl1C[p], startPos[p].x + t * diff[p].x,
                              startPos[p].y + t * diff[p].y + 100.0f * (2.0f * MBSinDeg(180.0f * t)),
                              startPos[p].z + t * diff[p].z);
            }
            if (k == 0x14) {
                MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 1, 0.0f, 8.0f, 0x40000001);
            }
            HuPrcVSleep();
        }
        HuPrcSleep(25);
        MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 2, 0.0f, 12.0f, 0x40000001);
        MBAudFXPlay(0x34D);
        HuPrcSleep(5);
        for (k = 0; k < 3; k++) {
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl1C[k], FALSE);
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl28[k], FALSE);
            MBModelPosGet((s16)lbl_1_bss_32E4.mdl1C[k], &startPos[k]);
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl34[k], TRUE);
            MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl34[k], 0.0f);
            MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl34[k], 1.0f);
            MBModelPosSetV((s16)lbl_1_bss_32E4.mdl34[k], &startPos[k]);
            MBMasuFlowerSkipSet(masuList[k], FALSE);
            MBCameraQuakeSet(24, 200.0f);
        }
        MBAudFXPlay(0x323);
        HuPrcSleep(5);
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl00[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl00[i], 1.0f);
        for (k = 0; (u32)k <= 0x24; k++) {
            t = k / 36.0f;
            for (p = 0; p < cntP; p++) {
                if (k == 0) {
                    CharFXPlay(GwPlayer[playerList[p]].charNo, 0x1FE);
                    omVibrate(playerList[p], 20, 4, 4);
                }
                pos.x = playerPos[p].x + t * offset[p].x;
                pos.y = playerPos[p].y + t * offset[p].y;
                pos.z = playerPos[p].z + t * offset[p].z;
                MBPlayerPosSetV(playerList[p], &pos);
            }
            HuPrcVSleep();
        }
        while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl00[i])) {
            HuPrcVSleep();
        }
        while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl34[0])) {
            HuPrcVSleep();
        }
        for (k = 0; k < 3; k++) {
            MBModelDispSet((s16)lbl_1_bss_32E4.mdl34[k], FALSE);
        }
        for (k = 0; (u32)k <= 0x2A; k++) {
            t = k / 42.0f;
            MBModelPosSet((s16)lbl_1_bss_32E4.mdl18, camPos.x, camPos.y + 1300.0f * t, camPos.z);
            HuPrcVSleep();
        }
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl00[i], FALSE);
        if (i != 2) {
            MBCameraPosViewSet(&lbl_1_data_5D0[i + 1], NULL, NULL, 3000.0f, -1.0f, 90);
            MBCameraMotionWait();
            camPos = lbl_1_data_5AC[i + 1];
        }
    }
    MBWipeFadeOut();
    MBMasuPosGet(koopaMasu, &pos);
    camPos = pos;
    pos.y += 200.0f;
    MBCameraPosViewSet(&pos, &lbl_1_data_60C, &lbl_1_data_618.pos, 2100.0f, -1.0f, -1);
    camPos.y += 300.0f;
    MBModelRotSet((s16)lbl_1_bss_32E4.mdl18, 0.0f, 0.0f, 0.0f);
    MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 1, 0.0f, 1.0f, 0x40000001);
    for (i = 0; i < 3; i++) {
        MBMotionTimeSet((s16)lbl_1_bss_32E4.mdl00[i], 0.0f);
        MBMotionSpeedSet((s16)lbl_1_bss_32E4.mdl00[i], 0.0f);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl00[i], FALSE);
        MBModelDispSet((s16)lbl_1_bss_32E4.mdl0C[i], TRUE);
        MBModelHookSet((s16)lbl_1_bss_32E4.mdl118, lbl_1_data_5C[i], (s16)lbl_1_bss_32E4.mdl0C[i]);
    }
    MBWipeFadeIn();
    for (i = 0; (u32)i <= 0x3C; i++) {
        t = i / 60.0f;
        u = MBCosDeg(90.0f * t);
        MBModelPosSet((s16)lbl_1_bss_32E4.mdl18, camPos.x, camPos.y + 800.0f * u, camPos.z);
        HuPrcVSleep();
    }
    MBMotionShiftPlay((s16)lbl_1_bss_32E4.mdl11C, 2, 0.0f, 12.0f, 0);
    HuPrcSleep(10);
    MBAudFXPlay(0x34D);
    winId = MBWinCreate(1, 0x130021, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    MBAudFXPlay(0x351);
    MBMotionShiftSet((s16)lbl_1_bss_32E4.mdl11C, 3, 0.0f, 8.0f, FALSE);
    while (!MBMotionEndCheck((s16)lbl_1_bss_32E4.mdl11C)) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    MBWipeFadeOut();
    for (i = 0; i < 3; i++) {
        flag = MBMasuEventBitGet(i + 1, 3);
        n = MBMasuFlagMatchTblGet(flag, 3, masuList);
        for (k = 0; k < n; k++) {
            MBMasuTypeSet(masuList[k], 4);
            MBMasuFlowerSkipSet(masuList[k], TRUE);
            MBMasuCapsuleSet(masuList[k], -1);
        }
    }
    MBCameraPosViewSet(lbl_1_data_5D0, &lbl_1_data_600, NULL, 2600.0f, -1.0f, -1);
    MBWipeFadeIn();
    for (i = 0; i < 3; i++) {
        flag = MBMasuEventBitGet(i + 1, 3);
        n = MBMasuFlagMatchTblGet(flag, 3, masuList);
        for (k = 0; k < n; k++) {
            cnt[k] = -1;
        }
        cntP = 0;
        for (k = 0; k < MBPlayerNum; k++) {
            masuId = GwPlayer[k].masuId;
            for (p = 0; p < n; p++) {
                if (masuId == masuList[p]) {
                    playerList[cntP] = k;
                    playerPos[cntP] = playerPos0[k];
                    MBPlayerPosSet(k, playerPos[cntP].x, 1100.0f + playerPos[cntP].y, playerPos[cntP].z);
                    MBPlayerMotionSet(k, 0xB, 0x40000001);
                    timer[cntP] = (int)(-1.0f * (float)(cntP * 10));
                    cnt[p]++;
                    cntP++;
                }
            }
        }
        while (TRUE) {
            k = 0;
            done = 0;
            for (; k < cntP; k++) {
                timer[k]++;
                if (timer[k] >= 0) {
                    t = timer[k] / 24.0f;
                    if (t >= 1.0f) {
                        t = 1.0f;
                        done++;
                    }
                    pos.x = playerPos[k].x;
                    pos.y = playerPos[k].y + 100.0f * (11.0f * MBCosDeg(90.0f * t));
                    pos.z = playerPos[k].z;
                    MBPlayerPosSetV(playerList[k], &pos);
                }
            }
            if (done >= cntP) {
                break;
            }
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        MBWipeFadeOut();
        if (i != 2) {
            MBCameraPosViewSet(&lbl_1_data_5D0[i + 1], &lbl_1_data_600, NULL, 2600.0f, -1.0f, -1);
            MBWipeFadeIn();
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotionSet(i, 1, 0x40000001);
    }
    MBMasuPosGet(koopaMasu, &pos);
    pos.y += 200.0f;
    MBCameraPosViewSet(&pos, &lbl_1_data_60C, &lbl_1_data_618.pos, 2100.0f, -1.0f, -1);
    MBWipeFadeIn();
    MBMotionShiftPlay((s16)lbl_1_bss_32E4.mdl11C, 2, 0.0f, 12.0f, 0);
    MBAudFXPlay(0x34D);
    winId = MBWinCreate(1, 0x130022, 7);
    MBWinPlayerDisable(winId, -1);
    MBWinWait(winId);
    for (i = 0; (u32)i <= 0x3C; i++) {
        t = i / 60.0f;
        MBModelPosSet((s16)lbl_1_bss_32E4.mdl18, camPos.x, camPos.y + 800.0f * t, camPos.z);
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    lbl_1_bss_3410->unk14 = GwSystem.turnNo;
    MBMusFadeOutSpeed(0, 1000);
    MBWipeFadeOut();
    while (MBMusCheck(0)) {
        HuPrcVSleep();
    }
    fn_1_14598();
    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerDispSet(i, TRUE);
        MBPlayerMotionSet(i, 1, 0x40000001);
        MBPlayerCommonMotionKill(i, 0xB);
    }
}

void fn_1_14598(void)
{
    int i;
    if (lbl_1_bss_32E4.mdl11C != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl11C);
    }
    if (lbl_1_bss_32E4.mdl18 != -1) {
        MBModelKill((s16)lbl_1_bss_32E4.mdl18);
    }
    for (i = 0; i < 3; i++) {
        if (lbl_1_bss_32E4.mdl1C[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl1C[i]);
        }
        if (lbl_1_bss_32E4.mdl28[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl28[i]);
        }
        if (lbl_1_bss_32E4.mdl34[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32E4.mdl34[i]);
        }
    }
}

void fn_1_146C8(void)
{
    int i;
    s32 modelId;

    for (i = 0; i < 3; i++) {
        lbl_1_bss_32CC[i] = modelId = (s16)MBModelCreate(0x160000, (int *)lbl_1_data_640, TRUE);
        MBMotionSet(modelId, 1, 0x40000001);
        MBMotionTimeSet(modelId, 0.0f);
        MBMotionSpeedSet(modelId, 1.0f);
        MBModelDispSet(modelId, FALSE);
    }
}

void fn_1_1477C(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        if (lbl_1_bss_32CC[i] != -1) {
            MBModelKill((s16)lbl_1_bss_32CC[i]);
        }
    }
}

void W01PreTurnHook(void)
{
    s32 diff;
    int winId;

    if (lbl_1_bss_3410->unk14 != -1) {
        diff = GwSystem.turnNo - lbl_1_bss_3410->unk14;
        if (diff >= 3) {
            MBStatusDispForceSetAll(FALSE);
            MBCameraPosViewSet(&lbl_1_data_65C, &lbl_1_data_668, NULL, 3000.0f, -1.0f, -1);
            MBWipeFadeIn();
            winId = MBWinCreate(1, 0x130023, -1);
            MBWinPlayerDisable(winId, -1);
            MBWinWait(winId);
            MBWipeFadeOut();
            MBStatusDispForceSetAll(TRUE);
            lbl_1_bss_3410->unk14 = -1;
        }
    }
}

void W01StarOrderInit(void)
{
    int i;
    int idx1;
    int idx2;
    u8 tmp;

    lbl_1_bss_3410->starCur = 0;
    lbl_1_bss_3410->starNum = MBMasuFlagTblGet(0x800, NULL);
    for (i = 0; i < lbl_1_bss_3410->starNum; i++) {
        lbl_1_bss_3410->starOrder[i] = i;
    }
    for (i = 0; i < 100; i++) {
        idx1 = MBRandMod(lbl_1_bss_3410->starNum);
        idx2 = MBRandMod(lbl_1_bss_3410->starNum);
        tmp = lbl_1_bss_3410->starOrder[idx1];
        lbl_1_bss_3410->starOrder[idx1] = lbl_1_bss_3410->starOrder[idx2];
        lbl_1_bss_3410->starOrder[idx2] = tmp;
    }
}

void W01StarSpaceInit(void)
{
    s16 masuList[8];
    int count;
    int i;
    BOOL found;
    s16 masuId;

    count = MBMasuFlagTblGet(0x800, masuList);
    while (TRUE) {
        lbl_1_bss_340C = masuList[lbl_1_bss_3410->starOrder[lbl_1_bss_3410->starCur]];
        found = FALSE;
        for (i = 0; i < MBPlayerNum; i++) {
            masuId = GwPlayer[i].masuId;
            if (lbl_1_bss_340C == masuId) {
                found = TRUE;
            }
        }
        if (!found) {
            break;
        }
        lbl_1_bss_3410->starCur = (lbl_1_bss_3410->starCur + 1) % lbl_1_bss_3410->starNum;
    }
    lbl_1_bss_340C = masuList[lbl_1_bss_3410->starOrder[lbl_1_bss_3410->starCur]];
    lbl_1_bss_3410->masuType = MBMasuTypeGet(lbl_1_bss_340C);
    MBMasuTypeSet(lbl_1_bss_340C, 7);
    MBStarMasuNextSet(lbl_1_bss_340C);
}

void W01StarMoveHook(void)
{
    int count;
    s16 masuList[8];
    HuVecF pos;
    int i;
    BOOL found;
    s16 masuId;

    MBMasuPosGet(lbl_1_bss_340C, &pos);
    MBMasuTypeSet(lbl_1_bss_340C, lbl_1_bss_3410->masuType);
    lbl_1_bss_3410->starCur = (lbl_1_bss_3410->starCur + 1) % lbl_1_bss_3410->starNum;
    count = MBMasuFlagTblGet(0x800, masuList);
    while (TRUE) {
        lbl_1_bss_340C = masuList[lbl_1_bss_3410->starOrder[lbl_1_bss_3410->starCur]];
        found = FALSE;
        for (i = 0; i < MBPlayerNum; i++) {
            masuId = GwPlayer[i].masuId;
            if (lbl_1_bss_340C == masuId) {
                found = TRUE;
            }
        }
        if (found) {
            lbl_1_bss_3410->starCur = (lbl_1_bss_3410->starCur + 1) % lbl_1_bss_3410->starNum;
            continue;
        }
        break;
    }
    lbl_1_bss_340C = masuList[lbl_1_bss_3410->starOrder[lbl_1_bss_3410->starCur]];
    lbl_1_bss_3410->masuType = MBMasuTypeGet(lbl_1_bss_340C);
    MBMasuTypeSet(lbl_1_bss_340C, 7);
    MBStarMasuNextSet(lbl_1_bss_340C);
}

void W01StarMasuFunc(void)
{
    int cost = 20;
    int speaker;
    int playerNo;
    int stars;
    int need;
    int other;
    int otherStars;
    int otherNeed;
    int sndHandle;
    int winId;
    int masuId;
    HuVecF offset;
    char buf[16];
    int g1, g2, g3, g4, g5, g6, g7, g8;

    MBCameraOffsetGet(&offset);
    speaker = 0;
    playerNo = GwSystem.turnPlayerNo;
    stars = MBPlayerStarGet(playerNo);
    need = 2 - stars;
    other = MBPlayerGrpFindOther(playerNo);
    otherStars = MBPlayerStarGet(other);
    otherNeed = 2 - otherStars;
    sndHandle = MBAudFXPlay(0x1E);
    MBPlayerMotIdleSet(playerNo);
    MBPlayerRotateStart(playerNo, 0, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBCameraMotionWait();
    MBStatusDispSetAll(FALSE);
    while (!MBStatusOffCheckAll()) {
        HuPrcVSleep();
    }
    g1 = GwPlayer[playerNo].grp;
    MBStatusDispFocusSet(g1, TRUE);
    while (g2 = GwPlayer[playerNo].grp, !MBStatusMoveCheck(g2)) {
        HuPrcVSleep();
    }
    masuId = GwPlayer[playerNo].masuId;
    if (MBPlayerCoinGet(playerNo) < cost) {
        MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
        MBPlayerMotionShiftSet(playerNo, 10, 0.0f, 8.0f, 0);
        MBAudFXPlay(0x349);
        sprintf(buf, lbl_1_data_23C, cost);
        winId = MBWinCreate(1, 0xC0002, speaker);
        MBWinInsertMesSet(winId, (u32)buf, 0);
        MBWinWait(winId);
        MBPlayerMotionShiftSet(playerNo, 1, 0.0f, 8.0f, 0x40000001);
        if (need == 1 && otherNeed == 1) {
            MBAudFXPlay(0x348);
            winId = MBWinCreate(1, 0x13002F, speaker);
            MBWinWait(winId);
        } else if (stars > otherStars) {
            MBAudFXPlay(0x348);
            sprintf(buf, lbl_1_data_23C, need);
            winId = MBWinCreate(1, 0x13002D, speaker);
            MBWinInsertMesSet(winId, (u32)buf, 0);
            MBWinWait(winId);
        } else {
            MBAudFXPlay(0x348);
            sprintf(buf, lbl_1_data_23C, need);
            winId = MBWinCreate(1, 0x13002D, speaker);
            MBWinInsertMesSet(winId, (u32)buf, 0);
            MBWinWait(winId);
        }
        g3 = GwPlayer[playerNo].grp;
        MBStatusDispFocusSet(g3, FALSE);
        while (g4 = GwPlayer[playerNo].grp, !MBStatusMoveCheck(g4)) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
    } else {
        MBAudFXPlay(0x348);
        winId = MBWinCreate(1, 0xC0000, speaker);
        MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
        MBWinWait(winId);
        sprintf(buf, lbl_1_data_23C, cost);
        MBAudFXPlay(0x348);
        winId = MBWinCreateChoice(2, 0xC0001, speaker, 0);
        MBWinInsertMesSet(winId, (u32)buf, 0);
        if (GwPlayer[playerNo].comF) {
            if (MBPlayerCoinGet(playerNo) >= cost) {
                MBComChoiceUpSet();
            } else {
                MBComChoiceDownSet();
            }
        }
        MBWinWait(winId);
        if (MBWinChoiceGet(winId) == -1) {
            MBAudFXPlay(0x349);
            winId = MBWinCreate(1, 0x130030, speaker);
            MBWinWait(winId);
            if (need == 1) {
                MBAudFXPlay(0x349);
                winId = MBWinCreate(1, 0x130033, speaker);
                MBWinWait(winId);
            } else if (stars > otherStars) {
                winId = MBWinCreate(1, 0x130031, speaker);
                MBWinWait(winId);
            } else if (stars <= otherStars) {
                MBAudFXPlay(0x349);
                winId = MBWinCreate(1, 0x130032, speaker);
                MBWinWait(winId);
            }
        g5 = GwPlayer[playerNo].grp;
        MBStatusDispFocusSet(g5, FALSE);
        while (g6 = GwPlayer[playerNo].grp, !MBStatusMoveCheck(g6)) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
        } else switch (MBWinChoiceGet(winId)) {
        case 1:
            MBAudFXPlay(0x349);
            winId = MBWinCreate(1, 0x130030, speaker);
            MBWinWait(winId);
            if (need == 1) {
                MBAudFXPlay(0x349);
                winId = MBWinCreate(1, 0x130033, speaker);
                MBWinWait(winId);
            } else if (stars > otherStars) {
                winId = MBWinCreate(1, 0x130031, speaker);
                MBWinWait(winId);
            } else if (stars <= otherStars) {
                MBAudFXPlay(0x349);
                winId = MBWinCreate(1, 0x130032, speaker);
                MBWinWait(winId);
            }
        g7 = GwPlayer[playerNo].grp;
        MBStatusDispFocusSet(g7, FALSE);
        while (g8 = GwPlayer[playerNo].grp, !MBStatusMoveCheck(g8)) {
            HuPrcVSleep();
        }
        MBStatusDispSetAll(TRUE);
            break;
        default:
            MBAudFXPlay(0x347);
            winId = MBWinCreate(1, 0xC0003, speaker);
            MBWinWait(winId);
            MBCoinAddProcExec(0, playerNo, -cost, -cost, 0, 0, 0, 0);
            if (sndHandle != -1) {
                MBAudFXStop(sndHandle);
            }
            sndHandle = -1;
            _SetFlag(0x1001C);
            MBStarGetEvent(playerNo, 0);
            stars = MBPlayerStarGet(playerNo);
            need = 2 - stars;
            MBMusBoardPlay();
            if (stars >= 2) {
                MBAudFXPlay(0x347);
                winId = MBWinCreate(1, 0x130039, speaker);
                MBWinWait(winId);
                winId = MBWinCreate(1, 0x13003A, speaker);
                MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
                MBWinPlayerDisable(winId, -1);
                MBWinWait(winId);
                MBSingleWin(playerNo);
            } else {
                sprintf(buf, lbl_1_data_23C, need);
                winId = MBWinCreate(1, 0x130034, speaker);
                MBWinInsertMesSet(winId, MBPlayerNameMesGet(playerNo), 0);
                MBWinInsertMesSet(winId, (u32)buf, 1);
                MBWinWait(winId);
                if (need == 1 && otherNeed == 1) {
                    winId = MBWinCreate(1, 0x130038, speaker);
                    MBWinWait(winId);
                } else if (need == 1) {
                    winId = MBWinCreate(1, 0x130037, speaker);
                    MBWinWait(winId);
                } else if (stars <= otherStars) {
                    winId = MBWinCreate(1, 0x130036, speaker);
                    MBWinWait(winId);
                } else if (stars > otherStars) {
                    winId = MBWinCreate(1, 0x130035, speaker);
                    MBWinWait(winId);
                }
                MBStarMapViewForceEvent(playerNo);
            }
        }
    }
    if (sndHandle != -1) {
        MBAudFXStop(sndHandle);
    }
    sndHandle = -1;
    _ClearFlag(0x1001C);
    MBCameraFocusPlayerSet(GwSystem.turnPlayerNo);
    MBCameraMotionWait();
}

void W01TeresaEndHook(void)
{
    int i;
    int winId;
    int starNum;

    for (i = 0; i < MBPlayerNum; i++) {
        starNum = MBPlayerStarGet(i);
        if (starNum >= 2) {
            MBWipeDissolveFadeOut();
            MBCameraPlayerViewNextSnapSet(i, 1);
            MBCameraMotionWait();
            MBWipeDissolveFadeIn();
            HuPrcSleep(10);
            MBAudFXPlay(0x347);
            winId = MBWinCreate(1, 0x130039, 0);
            MBWinPlayerDisable(winId, i);
            MBWinWait(winId);
            winId = MBWinCreate(1, 0x13003A, 0);
            MBWinInsertMesSet(winId, MBPlayerNameMesGet(i), 0);
            MBWinPlayerDisable(winId, -1);
            MBWinWait(winId);
            MBSingleWin(i);
        }
    }
}

void W01FogDebug(void)
{
    int i;
    int x;
    int y;
    int btn;
    int menuNum;
    int dstk;
    int w;
    int h;

    dstk = (u16)MBPadDStkRepGetAll();
    btn = HuPadBtnRep[0];
    if (btn & 0x1) {
        lbl_1_bss_10 ^= 1;
    }
    if (lbl_1_bss_10) {
        menuNum = 3;
        x = 16;
        y = 160;
        w = 160;
        h = 12.0f + 1.5f * (menuNum * 8);
        printWin(x, y, w, h, &lbl_1_data_674);
        for (i = 0; i < 3; i++) {
            if (lbl_1_bss_C == i) {
                fontcolor = 12;
            } else {
                fontcolor = 14;
            }
            switch (i) {
                case 0:
                    print8(x + 22, 6 + y + i * 12, 1.5f, lbl_1_data_694, 0.01f * lbl_1_bss_1C);
                    break;
                case 1:
                    print8(x + 22, 6 + y + i * 12, 1.5f, lbl_1_data_6A1, 0.01f * lbl_1_bss_18);
                    break;
                case 2:
                    print8(x + 22, 6 + y + i * 12, 1.5f, lbl_1_data_6AC, 0.01f * lbl_1_bss_14);
                    break;
            }
        }
        fontcolor = 15;
        print8(x + 6, 6 + y + lbl_1_bss_C * 12, 1.5f, lbl_1_data_6B7);
        if (btn & 0x20) {
            switch (lbl_1_bss_C) {
                case 0:
                    lbl_1_bss_1C += lbl_1_bss_14;
                    break;
                case 1:
                    lbl_1_bss_18 += lbl_1_bss_14;
                    break;
                case 2:
                    lbl_1_bss_14 += 10.0f;
                    break;
            }
        }
        if (btn & 0x40) {
            switch (lbl_1_bss_C) {
                case 0:
                    lbl_1_bss_1C -= lbl_1_bss_14;
                    break;
                case 1:
                    lbl_1_bss_18 -= lbl_1_bss_14;
                    break;
                case 2:
                    lbl_1_bss_14 -= 10.0f;
                    break;
            }
        }
        if (lbl_1_bss_1C <= 0.0f) {
            lbl_1_bss_1C = 0.0f;
        }
        if (lbl_1_bss_18 <= 0.0f) {
            lbl_1_bss_18 = 0.0f;
        }
        if (lbl_1_bss_14 <= 0.0f) {
            lbl_1_bss_14 = 0.0f;
        }
        if (dstk & 0x8) {
            if (--lbl_1_bss_C < 0) {
                lbl_1_bss_C = menuNum - 1;
            }
        }
        if (dstk & 0x4) {
            if (++lbl_1_bss_C >= menuNum) {
                lbl_1_bss_C = 0;
            }
        }
        Hu3DFogClear();
        Hu3DFogSet(lbl_1_bss_1C, lbl_1_bss_18, 255, 255, 255);
    }
}

/* Trapezoid estimate of the curve length up to t (ten intervals). */
float fn_1_15D48(W01CURVEEVALFUNC speedEval, HuVecF *start, HuVecF *end, HuVecF *tangentIn,
                 HuVecF *tangentOut, float t)
{
    int i;
    int div;
    float sampleLength;
    float baseT;
    float sampleT;
    float deltaT;

    div = 10;
    baseT = 0.0f;
    deltaT = (t - baseT) / div;
    sampleT = baseT;
    sampleLength = 0.0f;
    for (i = 0; i < div - 1; i++) {
        sampleT += deltaT;
        sampleLength += speedEval(start, end, tangentIn, tangentOut, sampleT);
    }
    sampleLength = deltaT * 0.5
                   * (speedEval(start, end, tangentIn, tangentOut, baseT)
                      + speedEval(start, end, tangentIn, tangentOut, t) + (2.0 * sampleLength));
    return sampleLength;
}

/* Newton step: solve for the curve parameter that gives the traveled distance. */
float fn_1_15EF0(W01CURVEEVALFUNC speedEval, HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut,
                 float t, float distance, int maxStep)
{
    int step;
    float sampleLength;
    float pathLength;
    float oldT;
    float minLength;

    minLength = 0.1f;
    step = 0;
    do {
        pathLength = fn_1_15D48(speedEval, start, end, tangentIn, tangentOut, t) - distance;
        if (fabs(sampleLength = speedEval(start, end, tangentIn, tangentOut, t)) < minLength) {
            sampleLength = 1.0f;
        }
        oldT = t;
        t -= pathLength / sampleLength;
        step++;
    } while (t != oldT && step < maxStep);
    return t;
}

/* Romberg-style estimate of the curve length up to t. */
float fn_1_161A4(W01CURVEEVALFUNC speedEval, HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut,
                 float t)
{
    int div = 10;
    float baseT = 0.0f;
    float pathLength = 0.0f;
    float deltaT = t - baseT;
    float edgeLength = deltaT
                       * (speedEval(start, end, tangentIn, tangentOut, baseT)
                          + speedEval(start, end, tangentIn, tangentOut, t))
                       * 0.5f;
    float sampleLength;
    int j;
    int i;

    for (i = 1; i <= div; i *= 2) {
        sampleLength = 0.0f;
        for (j = 1; j <= i; j++) {
            sampleLength += speedEval(start, end, tangentIn, tangentOut, baseT + deltaT * (j - 0.5f));
        }
        sampleLength *= deltaT;
        pathLength = (1.0f / 3.0f) * (edgeLength + (2.0f * sampleLength));
        deltaT *= 0.5f;
        edgeLength = (edgeLength + sampleLength) * 0.5f;
    }
    return pathLength;
}

/* Hermite speed |dP/dt| at t. */
float W01CurveEval(HuVecF *start, HuVecF *end, HuVecF *tangentIn, HuVecF *tangentOut, float t)
{
    HuVecF slope;

    slope.x = MBHermiteCalcSlope(start->x, end->x, tangentIn->x, tangentOut->x, t);
    slope.y = MBHermiteCalcSlope(start->y, end->y, tangentIn->y, tangentOut->y, t);
    slope.z = MBHermiteCalcSlope(start->z, end->z, tangentIn->z, tangentOut->z, t);
    return PSVECMag(&slope);
}

/* Hermite endpoints and averaged tangents for one board path segment. */
void fn_1_16470(HuVecF *points, int pointIndex, int pointCount, HuVecF *pointA, HuVecF *pointB, HuVecF *tangentA,
                HuVecF *tangentB)
{
    HuVecF *currentPoint;
    HuVecF firstTangent;
    HuVecF secondTangent;

    if (pointIndex > pointCount - 1) {
        pointIndex = pointCount - 1;
    }
    currentPoint = &points[pointIndex];
    if (pointIndex == 0) {
        PSVECSubtract(&currentPoint[1], &currentPoint[0], &firstTangent);
    } else {
        PSVECSubtract(&currentPoint[1], &currentPoint[-1], &firstTangent);
    }
    if (pointIndex == pointCount - 2) {
        PSVECSubtract(&currentPoint[1], &currentPoint[0], &secondTangent);
    } else {
        PSVECSubtract(&currentPoint[2], &currentPoint[0], &secondTangent);
    }
    PSVECScale(&firstTangent, &firstTangent, 0.5f);
    PSVECScale(&secondTangent, &secondTangent, 0.5f);
    *pointA = currentPoint[0];
    *pointB = currentPoint[1];
    *tangentA = firstTangent;
    *tangentB = secondTangent;
}

/* Evaluates the Bezier curve through the control points at t by repeated interpolation. */
static inline void *W01Alloc(int size)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
}

void fn_1_165C0(HuVecF *points, int count, HuVecF *dst, float t)
{
    HuVecF *controlPointWork = W01Alloc(count * sizeof(HuVecF));
    int j;
    int k;

    memcpy(controlPointWork, points, count * sizeof(HuVecF));
    for (j = 1; j < count; j++) {
        for (k = 0; k < count - j; k++) {
            controlPointWork[k].x = controlPointWork[k].x + t * (controlPointWork[k + 1].x - controlPointWork[k].x);
            controlPointWork[k].y = controlPointWork[k].y + t * (controlPointWork[k + 1].y - controlPointWork[k].y);
            controlPointWork[k].z = controlPointWork[k].z + t * (controlPointWork[k + 1].z - controlPointWork[k].z);
        }
    }
    *dst = controlPointWork[0];
    HuMemDirectFree(controlPointWork);
}
