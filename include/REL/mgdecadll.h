/* mgdecadll: structs, enums, prototypes and shared globals of the Decathlon mode. */
#ifndef _REL_MGDECADLL_H
#define _REL_MGDECADLL_H

#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

int sprintf(char *s, const char *fmt, ...);

#define DECA_PLAYER_MAX 4
#define DECA_ACTOR_MAX 5 /* the four players and the guide (index 4) */
#define DECA_MG_MAX 10
#define DECA_PLAYER_MOT_MAX 10
#define DECA_GUIDE_MOT_MAX 9
#define DECA_BAND_MAX 11
#define DECA_CONFETTI_MAX 240
#define DECA_RECORD_INIT 5940 /* 99 seconds at 60 frames per second */
#define DECA_RECORD_TIME_MAX 5999 /* highest record shown as a time */
#define DECA_RECORD_NUM_MAX 9999 /* highest record shown as a number */

#define DECA_OVL_SELF 0x6A /* mgdecadll in _ovltbl */
#define DECA_OVL_INST 6 /* instdll in _ovltbl */

#define DECA_DATA(no) (0xBB0000 + (no))
#define DECA_MESS(no) (0x230000 + (no))

/* OMOBJ.stat bits of the pause */
#define DECA_OBJ_STAT_FREE 0x1 /* slot not in use */
#define DECA_OBJ_STAT_PAUSE 0x10
#define DECA_OBJ_STAT_NOPAUSE 0x20

/* Voice of the guide, played together with a message. */
#define DECA_SE_GUIDE_GLAD 0x347
#define DECA_SE_GUIDE_TALK 0x348
#define DECA_SE_GUIDE_SAD 0x349

/* DECA_WORK.mode, the choice of the menu page fn_1_26D0. */
enum {
    DECA_MODE_FULL = 0, /* all ten minigames; totals and records are saved */
    DECA_MODE_HALF = 1 /* the first five of the order; nothing is saved */
};

/* lbl_1_bss_134, the state of the result board object fn_1_8270. */
enum {
    DECA_BOARD_IDLE = 0,
    DECA_BOARD_COUNT_START = 1, /* starts the counting sound */
    DECA_BOARD_COUNT = 2, /* moves MgModeInt into MgModeScore, 10 points a frame */
    DECA_BOARD_COUNT_END = 3,
    DECA_BOARD_RANK_HIDE = 4, /* hides the rows that will move, last one first, every 20 frames */
    DECA_BOARD_RANK_MOVE = 5, /* slides the face sprites to their new rows */
    DECA_BOARD_RANK_SHOW = 6 /* shows the rows again, last one first, every 15 frames */
};

/* The mode's saved state; lives in MgModeWork, so it survives the minigame overlays. */
typedef struct DecaWork_s {
    /* 0x00 */ s8 mode; /* DECA_MODE_* */
    /* 0x01 */ s8 unk1; /* only cleared; 0 makes fn_1_12E4 place the players at their default positions */
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s32 humanF[DECA_PLAYER_MAX]; /* 1 when the player is not a COM */
    /* 0x14 */ s8 mgOrder[DECA_MG_MAX]; /* event number (row of lbl_1_data_104) of each round */
} DECA_WORK;

/* One of the ten events (lbl_1_data_104). */
typedef struct DecaMg_s {
    /* 0x00 */ s16 mgNo; /* row of MgDataTbl; add 701 for the public number */
    /* 0x04 */ MGDATA *data;
} DECA_MG;

/* Motion change of an actor at a frame of the camera flight (lbl_1_data_154 to lbl_1_data_824). */
typedef struct DecaMotKey_s {
    /* 0x00 */ s32 motNo;
    /* 0x04 */ s32 frame; /* -1 ends the table */
} DECA_MOTKEY;

/* One player's row on the result board; lbl_1_bss_140->data points at four of them. */
typedef struct DecaBoard_s {
    /* 0x00 */ s16 rank; /* shown rank, ties share one, 0 is first */
    /* 0x02 */ s16 rankNext;
    /* 0x04 */ s16 rankPrev; /* rank before the last update */
    /* 0x06 */ s16 row; /* shown row, 0 to 3 without ties */
    /* 0x08 */ s16 rowNext;
    /* 0x0A */ s16 rowPrev;
    /* 0x0C */ s16 rankSpr[4]; /* one esprite per rank label, one of them shown */
    /* 0x14 */ s16 scoreSpr[5]; /* digits of MgModeScore, highest first */
    /* 0x1E */ s16 awardSpr[4]; /* digits of MgModeInt, highest first */
    /* 0x26 */ s16 faceSpr;
    /* 0x28 */ HuVec2f facePos;
} DECA_BOARD; /* size 0x30 */

/* One point of an event's score curve; the award is interpolated between two points. */
typedef struct DecaBand_s {
    /* 0x00 */ s32 validF; /* 0 ends the table */
    /* 0x04 */ s32 score; /* minigame score */
    /* 0x08 */ s32 award; /* decathlon points */
} DECA_BAND;

typedef struct DecaConfetti_s {
    /* 0x00 */ HU3D_MODELID mdlId; /* hidden model with the shape and material of a piece */
    /* 0x02 */ HU3D_MODELID hookMdlId; /* hook model that draws every piece (fn_1_B4F8) */
    /* 0x04 */ f32 floorY;
    /* 0x08 */ s32 num; /* live pieces */
} DECA_CONFETTI; /* size 0xC */

typedef struct DecaConfettiPiece_s {
    /* 0x00 */ s32 on;
    /* 0x04 */ s32 landF;
    /* 0x08 */ HuVecF pos;
    /* 0x14 */ HuVecF vel;
    /* 0x20 */ HuVecF rot;
    /* 0x2C */ HuVecF rotVel;
    /* 0x38 */ GXColor color;
    /* 0x3C */ s32 landTime;
} DECA_CONFETTI_PIECE; /* size 0x40 */

/* Prototypes, address order. fn_1_5884, fn_1_67A8, fn_1_680C and fn_1_A24C are missing: the files that call them
 * declare them with int where the definition has s8 or s16. */

/* main.c */
void ObjectSetup(void);
void fn_1_938(void);
void fn_1_D74(void);
void fn_1_1068(void);
void fn_1_122C(OMOBJ *obj);
void fn_1_1284(OMOBJ *obj);
void fn_1_12E4(void);
void fn_1_1544(void);
void fn_1_16F0(void);
void fn_1_1C6C(void);
s32 fn_1_1D04(void);
void fn_1_1E24(void);
void fn_1_2264(void);
void fn_1_227C(void);
void fn_1_2320(void);
void fn_1_25C8(s32 instDispF);
s32 fn_1_26D0(void);
s32 fn_1_3344(void);
void fn_1_3518(s32 mode);
void fn_1_36E8(void);
void fn_1_3840(void);
void fn_1_3AAC(void);
void fn_1_3D24(void);
void fn_1_409C(void);
void fn_1_424C(void);
void fn_1_437C(s32 flightF);
void fn_1_4468(s32 flightF);
void fn_1_44D8(void);
void fn_1_4A20(s32 actorNo, s32 motNo);
void fn_1_4ACC(s32 playerNo, s32 motNo, f32 shiftTime, u32 attr);
void fn_1_4BC0(s32 motNo, f32 shiftTime, u32 attr);
void fn_1_4C64(f32 rot1, f32 rot2, f32 rot3, f32 rot4, f32 rotGuide);
f32 fn_1_515C(f32 start, f32 end, s32 time);

/* window.c */
void fn_1_5260(void);
void fn_1_545C(void);
void fn_1_5488(void);
void fn_1_54B8(void);
void fn_1_54E8(u32 attr);
void fn_1_551C(u32 attr);
void fn_1_5550(u32 mess);
void fn_1_5584(u32 mess);
void fn_1_55B8(void);
void fn_1_55E4(void);
void fn_1_5610(void);
void fn_1_5654(void);
void fn_1_56A8(s32 helpNo);
void fn_1_5724(void);
void fn_1_5760(void);
void fn_1_57C8(void);
void fn_1_5818(void);
void fn_1_5858(void);
void fn_1_58B8(u32 mess, s16 insertNo);
void fn_1_58F4(u32 mess, s16 insertNo);
void fn_1_5930(void);
void fn_1_5954(void);
void fn_1_5A08(s32 type, s32 time);
void fn_1_5A7C(s32 type, s32 time);
s32 fn_1_5AE8(s32 playerNo);
void fn_1_5B10(HU3D_MODELID mdlId, char *objName, HuVecF *pos);
void fn_1_5B54(HU3D_MODELID mdlId, char *objName, HuVecF *rot);
void fn_1_5B98(HU3D_MODELID mdlId, char *objName, HuVecF *scale);
void fn_1_5BDC(HU3D_MODELID mdlId);
void fn_1_5C58(HU3D_MODELID mdlId);
void fn_1_5CD4(HU3D_MODELID mdlId, f32 time);
f32 fn_1_5D50(HU3D_MODELID mdlId);
f32 fn_1_5DC0(HU3D_MODELID mdlId);
void fn_1_5E30(s32 pauseF);
void fn_1_5F38(void);
void fn_1_65B4(void);
void fn_1_661C(s16 enableF);

/* message.c */
void fn_1_662C(void);
s32 fn_1_6660(void);
s32 fn_1_66A0(void);
void fn_1_66E0(void);
void fn_1_6718(void);
void fn_1_6744(void);
void fn_1_6770(void);
s32 fn_1_6874(void);
void fn_1_68B4(void);
void fn_1_68EC(void);
void fn_1_6924(s32 score);
void fn_1_6984(s32 charNo);
void fn_1_69E0(s32 charNo1, s32 charNo2);
void fn_1_6A60(s32 charNo1, s32 charNo2, s32 charNo3);
void fn_1_6B04(void);
void fn_1_6B3C(s32 charNo);
void fn_1_6B9C(s32 charNo1, s32 charNo2);
void fn_1_6C20(s32 charNo1, s32 charNo2, s32 charNo3);
void fn_1_6CC8(void);
s32 fn_1_6D04(void);
void fn_1_6D3C(void);
void fn_1_6D74(void);
void fn_1_6DA4(s16 eventNo);
void fn_1_7334(void);
s16 fn_1_7848(s16 *playerNo);
s16 fn_1_79A8(s32 playerNo);
s16 fn_1_7AA8(s32 roundNum);
s16 fn_1_7BEC(s32 roundNum, s16 *playerNo);
s16 fn_1_7D7C(s16 *list, s16 value);
s32 fn_1_7DD8(s32 average, s32 score, s32 range);
s32 fn_1_7E00(void);
s32 fn_1_7E6C(void);

/* board.c */
void fn_1_7F2C(void);
void fn_1_8270(OMOBJ *obj);
void fn_1_9028(void);
void fn_1_90F4(s16 playerNo);
void fn_1_9400(void);
void fn_1_9440(s16 playerNo);
void fn_1_94B0(s16 playerNo);
void fn_1_95B0(s16 dispF);
void fn_1_9614(void);
void fn_1_9780(void);
void fn_1_9880(s16 playerNo);
void fn_1_99A4(void);
void fn_1_9A4C(s16 *playerNo, s16 *rank);
void fn_1_9C30(s16 *playerNo, s16 *rank);
s32 fn_1_9E18(s16 eventNo, s16 playerNo);
void fn_1_A3BC(void);
void fn_1_A488(s16 playerNo);
void fn_1_A850(void);
void fn_1_AA38(void);
void fn_1_AC30(void);
void fn_1_AE18(s16 playerNo, s16 row);
s32 fn_1_B338(void);
void fn_1_B398(void);
s16 fn_1_B3F0(void);
void fn_1_B414(void);
void fn_1_B46C(void);

/* confetti.c */
void fn_1_B4F8(HU3D_MODEL *modelP, Mtx *mtx);
void fn_1_B650(void);
void fn_1_B77C(void);
void fn_1_B898(void);
void fn_1_B8D4(f32 floorY);
void fn_1_B8E4(HuVecF *pos, s32 num);

/* Globals of main.c. */
extern OMOBJMAN *lbl_1_bss_114;
extern s16 lbl_1_bss_100[DECA_PLAYER_MAX];
extern s16 lbl_1_bss_20[DECA_PLAYER_MAX];
extern s16 lbl_1_bss_18[DECA_PLAYER_MAX];
extern DECA_MG lbl_1_data_104[DECA_MG_MAX];
extern s32 lbl_1_data_AEC[DECA_PLAYER_MAX];
extern s32 lbl_1_data_B0C[2];

/* Globals of board.c. */
extern OMOBJ *lbl_1_bss_140;

#endif
