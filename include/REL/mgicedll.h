/* mgicedll: structs, prototypes and shared globals of the 8 player "Ice Battle" cruise mode (MP7_8M_801). */
#ifndef _REL_MGICEDLL_H
#define _REL_MGICEDLL_H

#include "dolphin.h"
#include "math.h"
#include "humath.h"
#include "game/animdata.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/mgdata.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/thpmain.h"
#include "game/window.h"
#include "game/wipe.h"

/* One 0x20-byte record of the bss_10F4 table (18 records, one per sound of fn_1_4). */
typedef struct Ice10F4Rec_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 a[3];
    /* 0x10 */ f32 b[3];
    /* 0x1C */ s32 snd;
} ICE10F4REC;

/* THP movie control block lbl_1_bss_1380 (0x8C bytes). fn_1_12E40 runs the movie sprite; fn_1_1336C and fn_1_1335C also set thpMode. */
typedef struct IceMovieCtrl_s {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 cur; /* current entry index into mgIdx */
    /* 0x02 */ u8 mgIdx[0x82 - 0x02]; /* MgDataTbl index per entry; mgIdx[cur] picks the movie */
    /* 0x82 */ HUSPR_GROUPID sprGrp; /* sprite group: member 0 is the pop-up sprite, member 1 the movie */
    /* 0x84 */ s16 thpMode; /* 0 idle, 1 sprite cycle, 2 movie start, 3 movie run, 4 done */
    /* 0x86 */ s16 cycle; /* frame counter of the sprite cycle */
    /* 0x88 */ ANIMDATA **anims; /* anims[0] for the movie frame, anims[rand % 5] for the cycle */
} ICEMOVIECTRL;

/* One 0x14-byte record of the stage model rows (lbl_1_bss_D78 and lbl_1_bss_BE8). fn_1_1A08 creates the models, fn_1_BA4C moves block A. */
typedef struct IceStageRec_s {
    /* 0x00 */ HuVecF pos; /* current position of model A */
    /* 0x0C */ s16 mdlA;
    /* 0x0E */ s16 mdlB;
    /* 0x10 */ s16 mdlC;
    /* 0x12 */ u8 unk12[2];
} ICESTAGEREC;
/* One 9-byte record of lbl_1_bss_1338, copied from GwPlayerConf by fn_1_984. */
typedef struct IcePlayerRec_s {
    /* 0x00 */ s8 playerNo;
    /* 0x01 */ s8 grp;
    /* 0x02 */ s8 iscom;
    /* 0x03 */ s8 dif;
    /* 0x04 */ s8 charNo;
    /* 0x05 */ s8 padNo;
    /* 0x06 */ s8 winCnt; /* ice blocks won so far */
    /* 0x07 */ s8 mate; /* other player on the same pad */
    /* 0x08 */ s8 posNo; /* standing position, index into lbl_1_data_53C */
} ICEPLAYERREC;

/* Window control block. Every message helper works on it. */
typedef struct IceWinCtrl_s {
    /* 0x00 */ s16 winId[4]; /* 0 top box, 1 and 2 talk windows */
    /* 0x08 */ s16 topNo; /* -1 closed, 0 open */
    /* 0x0A */ s16 curNo; /* open talk window, -1 none */
    /* 0x0C */ s32 topMes; /* message shown in the top box */
    /* 0x10 */ s32 curMes; /* message shown in the talk window */
    /* 0x14 */ s32 insertMes[16];
    /* 0x54 */ s16 comKeyF; /* no human can answer: press the keys for the players */
    /* 0x56 */ s16 unk56;
} ICEWINCTRL;

/* Prototypes. */
void fn_1_4(void);
s32 fn_1_2CC(s32 a0);
s32 fn_1_3A0(s32 a0);
void fn_1_474(void);
void fn_1_65C(void);
void fn_1_984(void);
void fn_1_10AC(void);
void fn_1_1138(void);
void fn_1_1530(void);
void fn_1_179C(void);
void fn_1_1830(void);
void fn_1_18EC(s16 mode);
void fn_1_19A4(OMOBJ *obj);
void fn_1_1A08(OMOBJ *obj);
void fn_1_284C(OMOBJ *obj);
void fn_1_30E4(OMOBJ *obj);
void fn_1_35C4(void);
void fn_1_3894(OMOBJ *obj);
void fn_1_3CC0(OMOBJ *obj);
void fn_1_3DC0(void);
void fn_1_3E38(OMOBJ *obj);
void fn_1_3EC0(s16 idx, f32 end, u32 attr, s16 next);
void fn_1_3F58(OMOBJ *obj);
void fn_1_40F8(OMOBJ *obj);
void fn_1_427C(s16 idx, HuVecF *src);
void fn_1_4354(OMOBJ *obj);
void fn_1_447C(s16 idx);
void fn_1_4504(OMOBJ *obj);
void fn_1_458C(s16 idx, s16 motIdx, f32 time, u32 attr, s16 next);
void fn_1_4634(OMOBJ *obj);
void fn_1_491C(OMOBJ *obj);
void fn_1_4A9C(s16 idx);
void fn_1_4CE8(OMOBJ *obj);
void fn_1_4DE4(s16 grpNo, s16 memberNo);
void fn_1_4EAC(s16 grpNo, s16 memberNo);
void fn_1_4F74(s16 grpNo, s16 memberNo);
void fn_1_51A0(s16 grpNo, s16 memberNo);
s16 fn_1_53C4(void);
s16 fn_1_5EF0(void);
s16 fn_1_6528(void);
s16 fn_1_7078(void);
void fn_1_7630(s32 a0);
void fn_1_7738(void);
void fn_1_7E50(void);
void fn_1_832C(void);
void fn_1_872C(void);
int _prolog(void);
s32 fn_1_902C(void);
s16 fn_1_912C(void);
s16 fn_1_9BC4(void);
s16 fn_1_A3A0(void);
s16 fn_1_A6F4(void);
void fn_1_B8F8(Vec *p0, Vec *p1, Vec *p2, Vec *p3, f32 t, Vec *out);
void fn_1_BA4C(void);
s16 fn_1_E29C(void);
s16 fn_1_EB1C(void);
s16 fn_1_10A38(void);
f32 fn_1_11064(f32 f1, f32 f2, f32 f3, f32 f4);
f32 fn_1_11120(f32 f1, f32 f2, f32 f3, f32 f4);
f32 fn_1_111D8(f32 f1, f32 f2, f32 f3, f32 f4);
void fn_1_112A4(s16 *p0, s16 a1);
void fn_1_113F4(HU3D_MODELID modelId, HuVecF *from, HuVecF *to, f32 t, f32 dur);
void fn_1_11678(HU3D_MODELID modelId, HuVecF *p1, HuVecF *p2, HuVecF *p3, f32 t, f32 dur);
void fn_1_118DC(HU3D_MODELID modelId, f32 angle);
void fn_1_119DC(HU3D_MODELID modelId, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY);
void fn_1_11D48(HU3D_MODELID modelId, HuVecF *p1, HuVecF *p2, HuVecF *p3, f32 t, f32 dur, f32 angle);
void fn_1_1212C(s32 a0);
s16 fn_1_121BC(s16 a0, s16 a1, s16 a2);
void fn_1_1225C(s16 a0, s32 a1, s16 a2, s16 a3);
void fn_1_12364(s16 a0, s16 a1);
void fn_1_125C4(s16 a0);
void fn_1_12790(s32 a0, s16 a1);
void fn_1_128D4(s16 a0);
void fn_1_129C0(void);
void fn_1_12A38(void);
s16 fn_1_12ACC(s16 a0, s16 a1);
void fn_1_12B70(s16 a0, s32 a1, s16 a2, s16 a3);
void fn_1_12CEC(s16 a0, s32 a1, s16 a2);
void fn_1_12E40(void);
HUSPR_GROUPID fn_1_13040(HUPROCESS *parent, u8 count, u8 *src, u8 cur);
void fn_1_1336C(void);
HUSPR_GROUPID fn_1_134AC(HUPROCESS *parent);
void fn_1_13548(s32 a0);
void fn_1_0(void);
void fn_1_4DC4(void);
void fn_1_7E20(void);
f32 fn_1_10F70(f32 f1, f32 f2, f32 f3, f32 f4);
void _epilog(void);
void fn_1_60C(void);
void fn_1_7E10(s16 a0);
void fn_1_1335C(s16 a0);
void fn_1_1331C(void);
f32 fn_1_11024(f32 f1, f32 f2, f32 f3, f32 f4);
f32 fn_1_10FB4(s16 a0, f32 f1, f32 f2);
void fn_1_13654(void);
void fn_1_A6B8(s32 a0);
void fn_1_7DA8(void);
void fn_1_12094(s16 a0);
void fn_1_120E0(s16 a0);
void fn_1_1286C(void);
void fn_1_124F4(s16 a0);
void fn_1_122F8(s16 a0, s32 a1, s16 a2);
void fn_1_1255C(s16 a0, s16 a1, s16 a2, s16 a3, s16 a4);

/* Globals of sub.c. */
extern ICEMOVIECTRL lbl_1_bss_1380;
extern ICEWINCTRL lbl_1_bss_140C;

#endif
