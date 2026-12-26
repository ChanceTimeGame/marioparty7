/* Star Bank (mdbank7dll): the MP7 bank overlay. */
#include "dolphin.h"
#include "math.h"
#include "game/animdata.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgdata.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

int sprintf(char *s, const char *fmt, ...);

typedef void (*MDBANK_VOID_FUNC)(void);

extern const MDBANK_VOID_FUNC _ctors[];
extern const MDBANK_VOID_FUNC _dtors[];

/* One sprite of the bank HUD, read from lbl_1_data_159 (27 entries, 5 bytes each). */
typedef struct MdbankSpriteInit_s {
    /* 0x0 */ s8 group;  /* index into lbl_1_bss_1EC6 (sprite group ids) */
    /* 0x1 */ s8 member; /* member slot inside the group */
    /* 0x2 */ s8 anim;   /* index into lbl_1_bss_1EE0 (loaded animations) */
    /* 0x3 */ s8 prio;   /* HuSprCreate priority */
    /* 0x4 */ s8 bank;   /* HuSprCreate bank */
} MDBANK_SPRITE_INIT; /* size 0x5 */

/* Output of fn_1_122C: a sprite group's position (x, y) and scale. */
typedef struct MdbankSprXform_s {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 scale;
} MDBANK_SPRXFORM; /* size 0xC */

/* One entry of lbl_1_bss_202C (32 entries, 0x10 bytes each): a sprite link keyed by group and member. */
typedef struct MdbankSprLink_s {
    /* 0x0 */ s16 active;
    /* 0x2 */ s16 srcGrp; /* source group for the position (fn_1_143C) */
    /* 0x4 */ s16 grp;
    /* 0x6 */ s16 member;
    /* 0x8 */ f32 x;
    /* 0xC */ f32 y;
} MDBANK_SPRLINK; /* size 0x10 */

/* Argument of fn_1_45BC: a list of ids that sets flags in lbl_1_bss_1D50. */
typedef struct MdbankIdList_s {
    /* 0x0 */ s16 done;
    /* 0x2 */ u8 unk2[2]; /* not read by fn_1_45BC */
    /* 0x4 */ s16 count;
    /* 0x6 */ u8 unk6[2]; /* not read by fn_1_45BC */
    /* 0x8 */ s16 *ids;
} MDBANK_IDLIST; /* size 0xC */

/* One model of lbl_1_bss_1210 (30 entries, 0x60 bytes each), built by fn_1_C6A4. */
typedef struct MdbankModel_s {
    /* 0x00 */ HU3D_MODELID model;
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ s16 motion;   /* Hu3DMotionIDGet of the model */
    /* 0x06 */ s16 joint[3]; /* Hu3DJointMotion results, -1 when the data slot is -1 */
    /* 0x0C */ s16 attrOn;   /* 1 when saveFlag was set at load time (fn_1_C610 reads it) */
    /* 0x0E */ s16 saveFlag; /* GWSaveFlagGet flag */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ HuVecF pos;
    /* 0x24 */ s16 kind;     /* 1, 3, 28 or 29 for those model indices, else 0 */
    /* 0x26 */ s16 state;    /* kind 3 clock motion state (fn_1_AD5C) */
    /* 0x28 */ s16 count;    /* kind 3 chimes left */
    /* 0x2A */ u8 pad2A[2];
    /* 0x2C */ s16 seFlag;   /* kind 3: play data50[2] at motion time 20 */
    /* 0x2E */ u8 pad2E[0x22];
    /* 0x50 */ s32 data50[4];
} MDBANK_MODEL; /* size 0x60 */

/* One entry of lbl_1_data_4C68 (30 entries, 0x2C bytes each): data numbers for fn_1_C6A4. */
typedef struct MdbankModelInit_s {
    /* 0x00 */ s32 modelData;
    /* 0x04 */ s32 jointData[3]; /* joint motion data numbers, -1 for none */
    /* 0x10 */ u8 pad10[2];
    /* 0x12 */ s16 saveFlag;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ u8 pad1A[2];
    /* 0x1C */ s32 data1C[4];
} MDBANK_MODEL_INIT; /* size 0x2C */

/* lbl_1_rodata_168: placement table, 5 rows of 6 models, each row is {x, y, z} (x is offset by column). */
typedef struct MdbankPosTable_s {
    /* 0x00 */ f32 v[5][3];
} MDBANK_POS_TABLE; /* size 0x3C */

/* One 0x2C-byte slot of lbl_1_data_5584 (8 rows of 6 slots): a sprite pair with its position, scale and value. */
typedef struct MdbankSprSlot_s {
    /* 0x00 */ s16 animA;    /* lbl_1_bss_1EE0 index of the first sprite, -1 for none */
    /* 0x02 */ s16 animB;    /* lbl_1_bss_1EE0 index of the second sprite, -1 for none */
    /* 0x04 */ s16 memberA;  /* sprite member of group lbl_1_data_5DC4 */
    /* 0x06 */ s16 memberB;  /* sprite member of group lbl_1_data_5DC4 */
    /* 0x08 */ s16 value;    /* passed to fn_1_170D8 as the number */
    /* 0x0A */ s16 saveFlag; /* GWSaveFlagGet flag that sets flag */
    /* 0x0C */ s16 unk0C;    /* flag read by fn_18EC0 */
    /* 0x0E */ s16 flag;     /* 0: reset the attrs, else set them */
    /* 0x10 */ u32 nameMess; /* item name message */
    /* 0x14 */ u32 textMess;  /* description shown while not bought */
    /* 0x18 */ u32 ownedMess; /* description shown once bought */
    /* 0x1C */ u32 descMess; /* message shown after buying */
    /* 0x20 */ f32 x;
    /* 0x24 */ f32 y;
    /* 0x28 */ f32 scale;
} MDBANK_SPR_SLOT; /* size 0x2C */


/* Data objects. Types come from the symbol file's sizes and hints; see the notes. */
extern s32 lbl_1_rodata_10[0xC];
extern f32 lbl_1_rodata_40;
extern f32 lbl_1_rodata_44;
extern f32 lbl_1_rodata_48;
extern f32 lbl_1_rodata_4C;
extern f32 lbl_1_rodata_50;
extern f32 lbl_1_rodata_54;
extern f32 lbl_1_rodata_58;
extern f32 lbl_1_rodata_5C;
extern f32 lbl_1_rodata_60;
extern f32 lbl_1_rodata_64;
extern f64 lbl_1_rodata_68;
extern f64 lbl_1_rodata_70;
extern f32 lbl_1_rodata_78;
extern f32 lbl_1_rodata_7C;
extern f32 lbl_1_rodata_80;
extern f32 lbl_1_rodata_84;
extern f32 lbl_1_rodata_88;
extern f32 lbl_1_rodata_8C;
extern f32 lbl_1_rodata_90;
extern f32 lbl_1_rodata_94;
extern f32 lbl_1_rodata_98;
extern f32 lbl_1_rodata_9C;
extern f32 lbl_1_rodata_A0;
extern f32 lbl_1_rodata_A4;
extern s32 lbl_1_rodata_A8[0x3];
extern f32 lbl_1_rodata_B4;
extern u16 lbl_1_rodata_B8[0x2];
extern f32 lbl_1_rodata_BC;
extern f32 lbl_1_rodata_C0;
extern s32 lbl_1_rodata_C4[0x5];
extern f32 lbl_1_rodata_D8;
extern s32 lbl_1_rodata_DC[0x5];
extern f32 lbl_1_rodata_F0;
extern f32 lbl_1_rodata_F4;
extern f32 lbl_1_rodata_F8;
extern f32 lbl_1_rodata_FC;
extern f32 lbl_1_rodata_100;
extern s32 lbl_1_rodata_104[0x5];
extern s32 lbl_1_rodata_118[0x5];
extern s32 lbl_1_rodata_12C[0x4];
extern f32 lbl_1_rodata_13C;
extern f32 lbl_1_rodata_140;
extern f32 lbl_1_rodata_144;
extern f32 lbl_1_rodata_148;
extern f32 lbl_1_rodata_14C;
extern f32 lbl_1_rodata_150;
extern f32 lbl_1_rodata_154;
extern f32 lbl_1_rodata_158;
extern f32 lbl_1_rodata_15C;
extern f32 lbl_1_rodata_160;
extern f32 lbl_1_rodata_164;
extern MDBANK_POS_TABLE lbl_1_rodata_168;
extern f32 lbl_1_rodata_1A4;
extern f32 lbl_1_rodata_1A8;
extern f32 lbl_1_rodata_1AC;
extern f32 lbl_1_rodata_1B0;
extern f32 lbl_1_rodata_1B4;
extern f32 lbl_1_rodata_1B8;
extern f32 lbl_1_rodata_1BC;
extern f32 lbl_1_rodata_1C0;
extern f32 lbl_1_rodata_1C4;
extern s32 lbl_1_rodata_1C8[0xC];
extern f32 lbl_1_rodata_1F8;
extern f32 lbl_1_rodata_1FC;
extern s32 lbl_1_rodata_200[0x5];
extern f32 lbl_1_rodata_214;
extern f32 lbl_1_rodata_218;
extern f32 lbl_1_rodata_21C;
extern f32 lbl_1_rodata_220;
extern s32 lbl_1_rodata_224[0x7];
extern f32 lbl_1_rodata_240;
extern f32 lbl_1_rodata_244;
extern f32 lbl_1_rodata_248;
extern f32 lbl_1_rodata_24C;
extern f32 lbl_1_rodata_250;
extern s32 lbl_1_rodata_254[0x4];
extern f32 lbl_1_rodata_264;
extern f32 lbl_1_rodata_268;
extern f32 lbl_1_rodata_26C;
extern f32 lbl_1_rodata_270;
extern f32 lbl_1_rodata_274;
extern f32 lbl_1_rodata_278;
extern f32 lbl_1_rodata_27C;
extern f32 lbl_1_rodata_280;
extern f32 lbl_1_rodata_284;
extern f32 lbl_1_rodata_288;
extern f32 lbl_1_rodata_28C;
extern f32 lbl_1_rodata_290;
extern f32 lbl_1_rodata_294;
extern f32 lbl_1_rodata_298;
extern f32 lbl_1_rodata_29C;
extern f32 lbl_1_rodata_2A0;
extern f32 lbl_1_rodata_2A4;
extern f32 lbl_1_rodata_2A8;
extern f32 lbl_1_rodata_2AC;
extern f32 lbl_1_rodata_2B0;
extern f32 lbl_1_rodata_2B4;
extern f32 lbl_1_rodata_2B8;
extern f32 lbl_1_rodata_2BC;
extern f32 lbl_1_rodata_2C0;
extern f32 lbl_1_rodata_2C4;
extern f32 lbl_1_rodata_2C8;
extern f32 lbl_1_rodata_2CC;
extern f32 lbl_1_rodata_2D0;
extern s32 lbl_1_rodata_2D4[0x6];
extern f32 lbl_1_rodata_2EC;
extern f32 lbl_1_rodata_2F0;
extern f32 lbl_1_rodata_2F4;
extern f64 lbl_1_rodata_2F8;
extern f32 lbl_1_rodata_300;
extern f64 lbl_1_rodata_308;
extern f32 lbl_1_rodata_310;
extern f64 lbl_1_rodata_318;
extern f32 lbl_1_rodata_320;
extern f32 lbl_1_rodata_324;
extern f64 lbl_1_rodata_328;
extern f32 lbl_1_rodata_330;
extern f32 lbl_1_rodata_334;
extern f32 lbl_1_rodata_338;
extern f32 lbl_1_rodata_33C;
extern f32 lbl_1_rodata_340;
extern f32 lbl_1_rodata_344;
extern f32 lbl_1_rodata_348;
extern f64 lbl_1_rodata_350[0x3];
extern s32 lbl_1_data_0[0x53];
extern s8 lbl_1_data_14C[13];
extern MDBANK_SPRITE_INIT lbl_1_data_159[27];
extern char lbl_1_data_1E0[0xF];
extern u8 lbl_1_data_1EF;
extern char lbl_1_data_1F0[0xF];
extern char lbl_1_data_1FF[0xF];
extern char lbl_1_data_20E[0xF];
extern char lbl_1_data_21D[0xF];
extern char lbl_1_data_22C[0xF];
extern char lbl_1_data_23B[0xF];
extern char lbl_1_data_24A[0xF];
extern char lbl_1_data_259[0xF];
extern char lbl_1_data_268[0xF];
extern char lbl_1_data_277[0xF];
extern char lbl_1_data_286[0xF];
extern char lbl_1_data_295[0xF];
extern char lbl_1_data_2A4[0xF];
extern char lbl_1_data_2B3[0xF];
extern char lbl_1_data_2C2[0xF];
extern char lbl_1_data_2D1[0xF];
extern char lbl_1_data_2E0[0x10];
extern char lbl_1_data_2F0[0xF];
extern char lbl_1_data_2FF[0xF];
extern char lbl_1_data_30E[0xF];
extern char lbl_1_data_31D[0xF];
extern char lbl_1_data_32C[0xF];
extern char lbl_1_data_33B[0xF];
extern char lbl_1_data_34A[0xF];
extern char lbl_1_data_359[0xF];
extern char lbl_1_data_368[0xF];
extern char lbl_1_data_377[0xF];
extern char lbl_1_data_386[0xF];
extern char lbl_1_data_395[0xF];
extern char lbl_1_data_3A4[0xF];
extern char lbl_1_data_3B3[0xF];
extern char lbl_1_data_3C2[0xF];
extern char lbl_1_data_3D1[0xF];
extern char lbl_1_data_3E0[0xF];
extern char lbl_1_data_3EF[0xF];
extern char lbl_1_data_3FE[0xF];
extern char lbl_1_data_40D[0x11];
extern char lbl_1_data_41E[0xF];
extern char lbl_1_data_42D[0xF];
extern char lbl_1_data_43C[0x10];
extern char lbl_1_data_44C[0xF];
extern char lbl_1_data_45B[0xF];
extern char lbl_1_data_46A[0xF];
extern char lbl_1_data_479[0xF];
extern char lbl_1_data_488[0xF];
extern char lbl_1_data_497[0xF];
extern char lbl_1_data_4A6[0xF];
extern char lbl_1_data_4B5[0xF];
extern char lbl_1_data_4C4[0xF];
extern char lbl_1_data_4D3[0xF];
extern char lbl_1_data_4E2[0xF];
extern char lbl_1_data_4F1[0xF];
extern char lbl_1_data_500[0xF];
extern char lbl_1_data_50F[0xF];
extern char lbl_1_data_51E[0x10];
extern char lbl_1_data_52E[0xF];
extern char lbl_1_data_53D[0xF];
extern char lbl_1_data_54C[0xF];
extern char lbl_1_data_55B[0xF];
extern char lbl_1_data_56A[0xF];
extern char lbl_1_data_579[0xF];
extern char lbl_1_data_588[0xF];
extern char lbl_1_data_597[0xF];
extern char lbl_1_data_5A6[0xF];
extern char lbl_1_data_5B5[0xF];
extern char lbl_1_data_5C4[0xF];
extern char lbl_1_data_5D3[0xF];
extern char lbl_1_data_5E2[0xF];
extern char lbl_1_data_5F1[0xF];
extern char lbl_1_data_600[0xF];
extern char lbl_1_data_60F[0xF];
extern char lbl_1_data_61E[0xF];
extern char lbl_1_data_62D[0xF];
extern char lbl_1_data_63C[0xF];
extern char lbl_1_data_64B[0x10];
extern char lbl_1_data_65B[0x11];
extern char lbl_1_data_66C[0xF];
extern char lbl_1_data_67B[0xF];
extern char lbl_1_data_68A[0xF];
extern char lbl_1_data_699[0xF];
extern char lbl_1_data_6A8[0xF];
extern char lbl_1_data_6B7[0xF];
extern char lbl_1_data_6C6[0xF];
extern char lbl_1_data_6D5[0xF];
extern char lbl_1_data_6E4[0xF];
extern char lbl_1_data_6F3[0xF];
extern char lbl_1_data_702[0xF];
extern char lbl_1_data_711[0xF];
extern s32 lbl_1_data_720[0x4];
extern MGDATA lbl_1_data_730[92];
extern u16 lbl_1_data_33C0[5];
extern s16 lbl_1_data_33CA[5];
/* One minigame of the record list (lbl_1_data_33D4, 12 entries). */
typedef struct MdbankMgRec_s {
    /* 0x0 */ s16 mgNo;  /* GWMgUnlockGet number, MgDataTbl index + 0x2BD */
    /* 0x2 */ s16 recNo; /* GWMgRecordGet number */
    /* 0x4 */ s16 type;  /* 0 time m:ss:cc, 1 ss.cc, 2 count */
} MDBANK_MGREC; /* size 0x6 */

/* One staff record (lbl_1_data_341C, 12 entries): the three printed fields. */
typedef struct MdbankStaffRec_s {
    /* 0x0 */ s16 v[3];
} MDBANK_STAFFREC; /* size 0x6 */

extern MDBANK_MGREC lbl_1_data_33D4[12];
extern MDBANK_STAFFREC lbl_1_data_341C[12];
extern s32 lbl_1_data_3464[0x18];
extern s32 lbl_1_data_34C4[0x1C];
extern s32 lbl_1_data_3534[0x38];
extern s32 lbl_1_data_3614[0x28];
extern s32 lbl_1_data_36B4[0x24];
extern s32 lbl_1_data_3744[0x30];
extern s32 lbl_1_data_3804[0x3C];
extern s32 lbl_1_data_38F4[0x3C];
extern s32 lbl_1_data_39E4[0x1C];
extern s32 lbl_1_data_3A54[0x3C];
extern s32 lbl_1_data_3B44[0x3C];
extern s32 lbl_1_data_3C34[0x3C];
extern s32 lbl_1_data_3D24[0x3C];
extern s32 lbl_1_data_3E14[0x3C];
extern s32 lbl_1_data_3F04[0x3C];
extern s32 lbl_1_data_3FF4[0x3C];
extern s32 lbl_1_data_40E4[0x3C];
extern s32 lbl_1_data_41D4[0x3C];
extern s32 lbl_1_data_42C4[0x3C];
extern s32 lbl_1_data_43B4[0x3C];
extern s32 lbl_1_data_44A4[0x3C];
extern s32 lbl_1_data_4594[0x34];
extern s32 lbl_1_data_4664[0x34];
extern s32 lbl_1_data_4734[0x2C];
extern s32 lbl_1_data_47E4[0x24];
extern s32 lbl_1_data_4874[0x34];
extern s32 lbl_1_data_4944[0x1B];
extern s32 lbl_1_data_49B0[0x1B];
extern u8 lbl_1_data_4A1C[11][12];
extern s32 lbl_1_data_4AA0[0xF];
extern char lbl_1_data_4ADC[0x19];
extern char lbl_1_data_4AF5[0x37];
extern char lbl_1_data_4B2C[0x21];
extern char lbl_1_data_4B4D[0x37];
extern char lbl_1_data_4B84[0x36];
extern char lbl_1_data_4BBA[0x2A];
extern Vec lbl_1_data_4BE4[11]; /* group animator key points */
extern MDBANK_MODEL_INIT lbl_1_data_4C68[0x1E];
extern char lbl_1_data_5190[0xC];
extern s32 lbl_1_data_519C[0x4];
extern char lbl_1_data_51AC[0x2C];
extern char lbl_1_data_51D8[0x22];
extern char lbl_1_data_51FA[0x2];
extern s16 lbl_1_data_51FC;
extern s16 lbl_1_data_51FE;
extern char lbl_1_data_5200[0x37];
extern char lbl_1_data_5237[0x11];
extern char lbl_1_data_5248[0x5];
extern char lbl_1_data_524D[0x37];
extern char lbl_1_data_5284[0x3];
extern char lbl_1_data_5287[0x5];
extern char lbl_1_data_528C[0x12];
extern char lbl_1_data_529E[0xF];
extern char lbl_1_data_52AD[0xC];
extern char lbl_1_data_52B9[0x36];
extern char lbl_1_data_52EF[0x4];
extern char lbl_1_data_52F3[0x37];
extern char lbl_1_data_532A[0xD];
extern char lbl_1_data_5337[0xD];
extern char lbl_1_data_5344[0x37];
extern char lbl_1_data_537B[0x18];
extern char lbl_1_data_5393[0x5];
/* One 0xC-byte cursor position of lbl_1_data_5398: the sprite x and y for the item cell, then an unused word. */
typedef struct MdbankCursorPos_s {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ s32 unk8;
} MdbankCursorPos;

extern MdbankCursorPos lbl_1_data_5398[10];
extern HuVecF lbl_1_data_5410[8];
extern MdbankCursorPos lbl_1_data_5470[10];
extern HuVecF lbl_1_data_54E8[5];
extern HuVecF lbl_1_data_5524[8];
extern MDBANK_SPR_SLOT lbl_1_data_5584[8][6];
extern s16 lbl_1_data_5DC4;
extern s16 lbl_1_data_5DC6;
extern s16 lbl_1_data_5DC6;
extern s16 lbl_1_data_5DC8;
extern s16 lbl_1_data_5DCA;
extern s16 lbl_1_data_5DCC;
extern s16 lbl_1_data_5DCE;
extern f32 lbl_1_data_5DD0[0x12][3];
extern char lbl_1_data_5EA8[0x20];
extern char lbl_1_data_5EC8[0x21];
extern char lbl_1_data_5EE9[0x21];
extern char lbl_1_data_5F0A[0x21];
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern OMOBJMAN *lbl_1_bss_8;
extern OMOBJ *lbl_1_bss_C;
extern OMOBJ *lbl_1_bss_10;
extern OMOBJ *lbl_1_bss_14;
extern OMOBJ *lbl_1_bss_1C;
extern OMOBJ *lbl_1_bss_20;
extern OMOBJ *lbl_1_bss_24;
extern OMOBJ *lbl_1_bss_28;
extern s16 lbl_1_bss_2C;
extern s8 lbl_1_bss_2E;
extern OMOBJ *lbl_1_bss_30;
extern s32 lbl_1_bss_34;
extern s8 lbl_1_bss_38;
extern s8 lbl_1_bss_39;
extern s8 lbl_1_bss_3A;
extern s8 lbl_1_bss_3B;
extern s32 lbl_1_bss_3C;
extern s16 lbl_1_bss_40;
extern s16 lbl_1_bss_42;
extern s16 lbl_1_bss_44;
extern s16 lbl_1_bss_46;
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern s16 lbl_1_bss_50[0x8];
extern s16 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68[0x1E];
extern s32 lbl_1_bss_E0[0x1E];
extern s16 lbl_1_bss_158;
extern s16 lbl_1_bss_15A;
/* One 0x1A-byte row of the item table: bank selectors for the row's icon and name sprites, and a 0-10000 value shown as five digits. */
typedef struct MdbankItemRow_s {
    /* 0x0 */ s16 iconNo;  /* clamped to 0-9, sprite bank is iconNo % 9 */
    /* 0x2 */ s16 nameNo;  /* -1 becomes 14, else clamped to 0-11, sprite bank is nameNo % 15 */
    /* 0x4 */ s16 mgScore[0xA]; /* per-minigame scores of the decathlon entry */
    /* 0x18 */ s16 value;
} MDBANK_ITEM_ROW;

extern MDBANK_ITEM_ROW lbl_1_bss_15C[10];
/* One 0x18-byte record of the debug report table: entry 0 is the total, entries 1-6 are the per-player counts. */
typedef struct MdbankReportEntry_s {
    /* 0x0 */ s16 valid;
    /* 0x2 */ u8 pad02[0x2];
    /* 0x4 */ u32 value;
    /* 0x8 */ char text[0x10];
} MDBANK_REPORT_ENTRY;

extern MDBANK_REPORT_ENTRY lbl_1_bss_260[7];
/* One 0x20-byte row of a message pair table: two message numbers for the two frames of a row, then three insert texts. */
typedef struct MdbankMesPair_s {
    /* 0x0 */ u32 messNum[2];
    /* 0x8 */ char insText[3][8]; /* inserted on the second frame with insert numbers 0, 1, 2 */
} MdbankMesPair;

extern MdbankMesPair lbl_1_bss_308[12];
extern MdbankMesPair lbl_1_bss_488[12];
extern s32 lbl_1_bss_608[5][5][20];
extern s16 lbl_1_bss_DD8[5][5][20];
extern s16 lbl_1_bss_11C0[5][5];
/* 0x11F2 size 0x1E (0x1C used) */ extern s16 lbl_1_bss_11F2[7][2];
extern MDBANK_MODEL lbl_1_bss_1210[0x1E];
extern s16 lbl_1_bss_1D50[0x40];
extern s16 lbl_1_bss_1DD0;
extern f32 lbl_1_bss_1DD4[0x3];
extern f32 lbl_1_bss_1DE0;
extern f32 lbl_1_bss_1DE4[4];
extern s16 lbl_1_bss_1DF4[4];
extern f32 lbl_1_bss_1DFC[0x3];
extern f32 lbl_1_bss_1E08[0x3];
extern f32 lbl_1_bss_1E14[0x3];
extern f32 lbl_1_bss_1E20[0x3];
extern f32 lbl_1_bss_1E2C[0x3];
extern f32 lbl_1_bss_1E38[0x3];
extern Vec lbl_1_bss_1E44;
extern Vec lbl_1_bss_1E50;
extern Vec lbl_1_bss_1E5C;
extern Vec lbl_1_bss_1E68;
extern Vec lbl_1_bss_1E74;
extern Vec lbl_1_bss_1E80;
/* 0x1E8C size 0x3 (fn_1_2010 reads bytes 1 and 2) */ extern s8 lbl_1_bss_1E8C[0x3];
extern HUSPRID lbl_1_bss_1E90[27];
extern HUSPR_GROUPID lbl_1_bss_1EC6[13];
extern ANIMDATA *lbl_1_bss_1EE0[0x53];
extern MDBANK_SPRLINK lbl_1_bss_202C[0x20];
/* Dialog window work (lbl_1_bss_2230), as mdsel7dll's: windows 1 and 2 are the extended frames of fn_1_1BFDC; msgWin is
 * the message window of fn_1_1BAF4. */
typedef struct MdbankWinWork_s {
    /* 0x00 */ HUWINID ids[3];
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 msgWin; /* window opened by fn_1_1BAF4, -1 when none */
    /* 0x0A */ s16 curWin; /* window opened by fn_1_1BFDC, -1 when none */
    /* 0x0C */ u32 msgMess; /* message last set by fn_1_1BAF4 */
    /* 0x10 */ u32 curMess; /* message last set by fn_1_1BFDC */
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ u8 unk24[0x54 - 0x24];
    /* 0x54 */ s16 padFlag; /* 1 when no human player takes part (windows get COM keys) */
    /* 0x56 */ s16 unk56;
} MDBANK_WINWORK; /* size 0x58 */
extern MDBANK_WINWORK lbl_1_bss_2230;

/* Functions. Parameter types are provisional; see the notes. */
void fn_1_0(s16 index);
void fn_1_9C(s32 dataNum);
void fn_1_114(s32 dataNum);
void fn_1_160(void);
void fn_1_190(void);
void fn_1_1E8(void);
void fn_1_21C(void);
void fn_1_254(void);
void fn_1_2A8(s16 mode);
f32 fn_1_19DD0(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_1A070(f32 start, f32 end, f32 time, f32 duration);
/* Camera pose change for camera 1. Modes 1 (shop shelf), 2 (shop counter) and 3 (shelf, set at once) save the
 * current pose in lbl_1_bss_1E80/1E68/1E50 and pick the end pose; mode 0 returns to that saved pose. The move takes
 * 65 frames (ease-in curve fn_1_1A070 for mode 0, fn_1_19DD0 otherwise). */
void fn_1_2A8(s16 mode)
{
    Vec curPos;
    Vec curUp;
    Vec curTgt;
    Vec fromPos;
    Vec fromUp;
    Vec fromTgt;
    Vec toPos;
    Vec toUp;
    Vec toTgt;
    s16 i;

    if (mode == 1) {
        Hu3DCameraPosGet(1, &lbl_1_bss_1E80, &lbl_1_bss_1E68, &lbl_1_bss_1E50);
        memcpy(&fromPos, &lbl_1_bss_1E80, sizeof(Vec));
        memcpy(&fromUp, &lbl_1_bss_1E68, sizeof(Vec));
        memcpy(&fromTgt, &lbl_1_bss_1E50, sizeof(Vec));
        toPos.x = lbl_1_rodata_40;
        toPos.y = lbl_1_rodata_44;
        toPos.z = lbl_1_rodata_48;
        toUp.x = fromUp.x;
        toUp.y = fromUp.y;
        toUp.z = fromUp.z;
        toTgt.x = lbl_1_rodata_40;
        toTgt.y = lbl_1_rodata_4C;
        toTgt.z = lbl_1_rodata_50;
    }
    if (mode == 2) {
        Hu3DCameraPosGet(1, &lbl_1_bss_1E80, &lbl_1_bss_1E68, &lbl_1_bss_1E50);
        memcpy(&fromPos, &lbl_1_bss_1E80, sizeof(Vec));
        memcpy(&fromUp, &lbl_1_bss_1E68, sizeof(Vec));
        memcpy(&fromTgt, &lbl_1_bss_1E50, sizeof(Vec));
        toPos.x = lbl_1_rodata_54;
        toPos.y = lbl_1_rodata_58;
        toPos.z = lbl_1_rodata_5C;
        toUp.x = fromUp.x;
        toUp.y = fromUp.y;
        toUp.z = fromUp.z;
        toTgt.x = lbl_1_rodata_54;
        toTgt.y = lbl_1_rodata_58;
        toTgt.z = lbl_1_rodata_60;
    }
    if (mode == 3) {
        Hu3DCameraPosGet(1, &lbl_1_bss_1E80, &lbl_1_bss_1E68, &lbl_1_bss_1E50);
        memcpy(&fromPos, &lbl_1_bss_1E80, sizeof(Vec));
        memcpy(&fromUp, &lbl_1_bss_1E68, sizeof(Vec));
        memcpy(&fromTgt, &lbl_1_bss_1E50, sizeof(Vec));
        toPos.x = lbl_1_rodata_40;
        toPos.y = lbl_1_rodata_44;
        toPos.z = lbl_1_rodata_48;
        toUp.x = fromUp.x;
        toUp.y = fromUp.y;
        toUp.z = fromUp.z;
        toTgt.x = lbl_1_rodata_40;
        toTgt.y = lbl_1_rodata_4C;
        toTgt.z = lbl_1_rodata_50;
        Hu3DCameraPosSetV(1, &toPos, &toUp, &toTgt);
        return;
    }
    if (mode == 0) {
        Hu3DCameraPosGet(1, &lbl_1_bss_1E74, &lbl_1_bss_1E5C, &lbl_1_bss_1E44);
        memcpy(&fromPos, &lbl_1_bss_1E74, sizeof(Vec));
        memcpy(&fromUp, &lbl_1_bss_1E5C, sizeof(Vec));
        memcpy(&fromTgt, &lbl_1_bss_1E44, sizeof(Vec));
        memcpy(&toPos, &lbl_1_bss_1E80, sizeof(Vec));
        memcpy(&toUp, &lbl_1_bss_1E68, sizeof(Vec));
        memcpy(&toTgt, &lbl_1_bss_1E50, sizeof(Vec));
        for (i = 0; i <= 65; i++) {
            HuPrcVSleep();
            curPos.x = fn_1_1A070(fromPos.x, toPos.x, (f32)i, lbl_1_rodata_64);
            curPos.y = fn_1_1A070(fromPos.y, toPos.y, (f32)i, lbl_1_rodata_64);
            curPos.z = fn_1_1A070(fromPos.z, toPos.z, (f32)i, lbl_1_rodata_64);
            curUp.x = fn_1_1A070(fromUp.x, toUp.x, (f32)i, lbl_1_rodata_64);
            curUp.y = fn_1_1A070(fromUp.y, toUp.y, (f32)i, lbl_1_rodata_64);
            curUp.z = fn_1_1A070(fromUp.z, toUp.z, (f32)i, lbl_1_rodata_64);
            curTgt.x = fn_1_1A070(fromTgt.x, toTgt.x, (f32)i, lbl_1_rodata_64);
            curTgt.y = fn_1_1A070(fromTgt.y, toTgt.y, (f32)i, lbl_1_rodata_64);
            curTgt.z = fn_1_1A070(fromTgt.z, toTgt.z, (f32)i, lbl_1_rodata_64);
            Hu3DCameraPosSetV(1, &curPos, &curUp, &curTgt);
        }
    } else {
        for (i = 0; i <= 65; i++) {
            HuPrcVSleep();
            curPos.x = fn_1_19DD0(fromPos.x, toPos.x, (f32)i, lbl_1_rodata_64);
            curPos.y = fn_1_19DD0(fromPos.y, toPos.y, (f32)i, lbl_1_rodata_64);
            curPos.z = fn_1_19DD0(fromPos.z, toPos.z, (f32)i, lbl_1_rodata_64);
            curUp.x = fn_1_19DD0(fromUp.x, toUp.x, (f32)i, lbl_1_rodata_64);
            curUp.y = fn_1_19DD0(fromUp.y, toUp.y, (f32)i, lbl_1_rodata_64);
            curUp.z = fn_1_19DD0(fromUp.z, toUp.z, (f32)i, lbl_1_rodata_64);
            curTgt.x = fn_1_19DD0(fromTgt.x, toTgt.x, (f32)i, lbl_1_rodata_64);
            curTgt.y = fn_1_19DD0(fromTgt.y, toTgt.y, (f32)i, lbl_1_rodata_64);
            curTgt.z = fn_1_19DD0(fromTgt.z, toTgt.z, (f32)i, lbl_1_rodata_64);
            Hu3DCameraPosSetV(1, &curPos, &curUp, &curTgt);
        }
    }
}
void fn_1_BE2C(s16 mode);
void fn_1_152EC(s16 mode);
void fn_1_1BAF4(u32 messNum, s16 attrMode);
void fn_1_1BBCC(void);
void fn_1_B60(OMOBJ *obj);
void fn_1_F9C(s16 mode);
void fn_1_1194(void);
void fn_1_1228(void);
void fn_1_122C(s16 grpNo, MDBANK_SPRXFORM *out, s16 *prio);
void fn_1_12A0(s16 grpNo, s16 member, s16 src, f32 x, f32 y);
void fn_1_1378(s16 grpNo, s16 memberNo);
void fn_1_13F4(void);
void fn_1_143C(void);
void fn_1_1568(OMOBJ *obj);
void fn_1_15BC(void);
void fn_1_1858(OMOBJ *obj);
void fn_1_1940(s16 mode);
void fn_1_1A14(u8 mask, s16 grpNo, f32 offX, f32 offY, f32 spanX, f32 spanY);
void fn_1_1E78(f32 value);
void fn_1_1EC8(void);

void fn_1_1F8C(void);
void fn_1_2010(void);
void fn_1_2498(s16 index, s32 unused, s8 flag);
void fn_1_2548(void);
void fn_1_2644(OMOBJ *obj);
void fn_1_26E4(s16 index, MDBANK_SPRXFORM *xf, s16 mode);
void fn_1_27D0(s16 index, s16 memberA, s16 memberB);
void fn_1_2890(s16 index, s16 member, f32 x, f32 y, f32 scale, s16 src);
void fn_1_2A34(s16 index, s16 member);
void fn_1_2AD0(void);
void fn_1_2B18(s16 index, s16 prio);
void fn_1_2BBC(s16 index, s16 memberNo, s16 bank);
void fn_1_2C08(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end);
/* Sets the first motion id of the script object lbl_1_bss_1C. */
void fn_1_312C(s16 value)
{
    OMOBJ *obj = lbl_1_bss_1C;

    obj->mtnId[0] = value;
}
s16 fn_1_3154(void);
void fn_1_318C(OMOBJFUNC callback);
void fn_1_3220(void);
void fn_1_32D0(s16 mode);
/* Sets the reverse attr on part 1 of lbl_1_bss_10 when mode is 0, else clears it; the pause attr is reset in both cases. */
void fn_1_348C(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (mode == 0) {
        Hu3DModelAttrReset(obj->mdlId[1], HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(obj->mdlId[1], HU3D_MOTATTR_REV);
    } else {
        Hu3DModelAttrReset(obj->mdlId[1], HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(obj->mdlId[1], HU3D_MOTATTR_REV);
    }
}
/* Mode 0 sets camera bit 1 on part 0 and clears the loop attr on all six parts; then both
 * parts 0 and 5 start a motion shift with the loop attr. */
void fn_1_3520(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_10;
    s16 i;

    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 6; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
        }
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(obj->mdlId[5], obj->mtnId[5], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_LOOP);
}
void fn_1_3610(OMOBJ *obj);
/* Once the motion on part 0 has ended, shifts part 0 to motion work[0] with the loop attr, then clears work[0] and objFunc. */
void fn_1_37F8(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}
/* Shifts part 0 of lbl_1_bss_14 to motion index `motion` with the given attr and end time; when next is not -1,
 * saves next in work[0] and installs fn_1_37F8 as objFunc to start it once the motion ends. */
void fn_1_3880(s16 motion, f32 time, u32 attr, s16 next)
{
    OMOBJ *obj = lbl_1_bss_14;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], lbl_1_rodata_8C, time, attr);
    if (next != -1) {
        obj->work[0] = next;
        obj->objFunc = (OMOBJFUNC)fn_1_37F8;
    }
}
/* Plays SE 0x347, 0x348 or 0x349 for mode 1, 2 or 3, then shifts part 0 to motion [2] with no attr
 * and queues fn_1_37F8 to run when it ends. */
void fn_1_3918(s16 mode)
{
    OMOBJ *obj;

    if (mode == 1) {
        HuAudFXPlay(0x347);
    }
    if (mode == 2) {
        HuAudFXPlay(0x348);
    }
    if (mode == 3) {
        HuAudFXPlay(0x349);
    }
    obj = lbl_1_bss_14;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, 0);
    obj->work[0] = 0;
    obj->objFunc = (OMOBJFUNC)fn_1_37F8;
}
void fn_1_39D4(OMOBJ *obj);
f32 fn_1_19D04(f32 cur, f32 target, s16 frames);
f32 fn_1_19DD0(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_1A070(f32 start, f32 end, f32 time, f32 duration);

/* Scale table copied to the stack by fn_1_3B1C: one scale per bank entry. */
typedef struct MdbankScaleTable_s {
    /* 0x0 */ f32 v[5];
} MdbankScaleTable;

/* Eases part 0 of the bank model toward the entry lbl_1_bss_1E8C: position and scale move over 5 frames (fn_1_19D04),
 * the TP level follows the mode 0 or 1 ease over the counter work[1]. Past frame 5 in any mode other than 1 it
 * resets the attr and clears objFunc. */
void fn_1_3B1C(OMOBJ *obj)
{
    HuVecF pos;
    HuVecF target;
    MdbankScaleTable scales;
    f32 value;

    scales = *(MdbankScaleTable *)lbl_1_rodata_C4;
    Hu3DModelAttrReset(obj->mdlId[0], 1);
    switch (obj->work[0]) {
    case 1:
        value = fn_1_1A070(lbl_1_rodata_8C, lbl_1_rodata_98, (f32)obj->work[1], lbl_1_rodata_D8);
        Hu3DModelTPLvlSet(obj->mdlId[0], value);
        break;
    case 0:
        value = fn_1_19DD0(lbl_1_rodata_98, lbl_1_rodata_8C, (f32)obj->work[1], lbl_1_rodata_D8);
        Hu3DModelTPLvlSet(obj->mdlId[0], value);
        break;
    }
    if (++obj->work[1] > 5) {
        if (obj->work[0] != 1) {
            Hu3DModelAttrSet(obj->mdlId[0], 1);
            obj->objFunc = NULL;
        }
    }
    target.x = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].x;
    target.y = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].y;
    target.z = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].z;
    Hu3DModelPosGet(obj->mdlId[0], &pos);
    pos.x = fn_1_19D04(pos.x, target.x, 5);
    pos.y = fn_1_19D04(pos.y, target.y, 5);
    pos.z = fn_1_19D04(pos.z, target.z, 5);
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    value = scales.v[lbl_1_bss_1E8C[0]];
    Hu3DModelScaleGet(obj->mdlId[0], &pos);
    pos.x = fn_1_19D04(pos.x, value, 5);
    pos.y = fn_1_19D04(pos.y, value, 5);
    pos.z = fn_1_19D04(pos.z, value, 5);
    Hu3DModelScaleSetV(obj->mdlId[0], &pos);
}
/* Resets the ease work of lbl_1_bss_24, sets the part 0 rotation and TP level (mode 0 starts at lbl_1_rodata_8C, other
 * modes at lbl_1_rodata_98), then snaps the position and scale to the lbl_1_bss_1E8C entry and installs fn_1_3B1C. */
void fn_1_3DF8(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_24;
    MdbankScaleTable scales;
    HuVecF vec;

    scales = *(MdbankScaleTable *)lbl_1_rodata_DC;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    Hu3DModelRotSet(obj->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_5C, lbl_1_rodata_8C);
    if (mode == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        Hu3DModelTPLvlSet(obj->mdlId[0], lbl_1_rodata_8C);
    } else {
        obj->work[0] = 1;
        obj->work[1] = 0;
        Hu3DModelTPLvlSet(obj->mdlId[0], lbl_1_rodata_98);
    }
    vec.x = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].x;
    vec.y = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].y;
    vec.z = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].z;
    Hu3DModelPosSetV(obj->mdlId[0], &vec);
    vec.x = scales.v[lbl_1_bss_1E8C[0]];
    vec.y = scales.v[lbl_1_bss_1E8C[0]];
    vec.z = scales.v[lbl_1_bss_1E8C[0]];
    Hu3DModelScaleSetV(obj->mdlId[0], &vec);
    obj->objFunc = (OMOBJFUNC)fn_1_3B1C;
}
/* Reads the position of the model and stores it in lbl_1_bss_1DD4: x less lbl_1_rodata_D8, y and z offset by
 * lbl_1_rodata_48 and lbl_1_rodata_F0. */
void fn_1_4010(s16 model)
{
    HuVecF pos;

    Hu3DModelPosGet(model, &pos);
    lbl_1_bss_1DD4[0] = pos.x - lbl_1_rodata_D8;
    lbl_1_bss_1DD4[1] = lbl_1_rodata_48 + pos.y;
    lbl_1_bss_1DD4[2] = lbl_1_rodata_F0 + pos.z;
}
/* Per-frame ease of a model part: the TP level follows the mode 0 or 1 ease over work[1]; past frame 5 in any
 * mode other than 1 it resets the attr and clears objFunc. Position eases toward lbl_1_bss_1DD4 over 5 frames. */
void fn_1_409C(OMOBJ *obj)
{
    HuVecF pos;
    f32 tpLvl;

    Hu3DModelAttrReset(obj->mdlId[0], 1);
    switch (obj->work[0]) {
    case 1:
        tpLvl = fn_1_1A070(lbl_1_rodata_8C, lbl_1_rodata_98, (f32)obj->work[1], lbl_1_rodata_D8);
        Hu3DModelTPLvlSet(obj->mdlId[0], tpLvl);
        break;
    case 0:
        tpLvl = fn_1_19DD0(lbl_1_rodata_98, lbl_1_rodata_8C, (f32)obj->work[1], lbl_1_rodata_D8);
        Hu3DModelTPLvlSet(obj->mdlId[0], tpLvl);
        break;
    }
    if (++obj->work[1] > 5) {
        if (obj->work[0] != 1) {
            Hu3DModelAttrSet(obj->mdlId[0], 1);
            obj->objFunc = NULL;
        }
    }
    Hu3DModelPosGet(obj->mdlId[0], &pos);
    pos.x = fn_1_19D04(pos.x, lbl_1_bss_1DD4[0], 5);
    pos.y = fn_1_19D04(pos.y, lbl_1_bss_1DD4[1], 5);
    pos.z = fn_1_19D04(pos.z, lbl_1_bss_1DD4[2], 5);
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
}
/* Starts an ease of part 0 of lbl_1_bss_24 (mode 0 from lbl_1_rodata_8C, other modes from lbl_1_rodata_98), sets its
 * scale, stores the position of model into lbl_1_bss_1DD4 with the same offsets as fn_1_4010, applies that position
 * to part 0, then installs fn_1_409C. */
void fn_1_4270(s16 mode, s16 model)
{
    OMOBJ *obj = lbl_1_bss_24;
    HuVecF pos;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    Hu3DModelRotSet(obj->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    if (mode == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        Hu3DModelTPLvlSet(obj->mdlId[0], lbl_1_rodata_8C);
        Hu3DModelScaleSet(obj->mdlId[0], lbl_1_rodata_F4, lbl_1_rodata_F4, lbl_1_rodata_F4);
    } else {
        obj->work[0] = 1;
        obj->work[1] = 0;
        Hu3DModelTPLvlSet(obj->mdlId[0], lbl_1_rodata_98);
        Hu3DModelScaleSet(obj->mdlId[0], lbl_1_rodata_F4, lbl_1_rodata_F4, lbl_1_rodata_F4);
    }
    Hu3DModelPosGet(model, &pos);
    lbl_1_bss_1DD4[0] = pos.x - lbl_1_rodata_D8;
    lbl_1_bss_1DD4[1] = lbl_1_rodata_48 + pos.y;
    lbl_1_bss_1DD4[2] = lbl_1_rodata_F0 + pos.z;
    Hu3DModelPosSetV(obj->mdlId[0], (HuVecF *)lbl_1_bss_1DD4);
    obj->objFunc = (OMOBJFUNC)fn_1_409C;
}
void fn_1_4444(OMOBJ *obj);
/* Clears the 64 flags in lbl_1_bss_1D50; while R is held on pad 0 the first 30 are set to 1. */
void fn_1_4528(void)
{
    s16 i;

    for (i = 0; i < 0x40; i++) {
        lbl_1_bss_1D50[i] = 0;
    }
    if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
        for (i = 0; i < 0x1E; i++) {
            lbl_1_bss_1D50[i] = 1;
        }
    }
}
void fn_1_45BC(MDBANK_IDLIST *list);
/* Resets lbl_1_bss_1DD0 and the flags in lbl_1_bss_1D50, then starts MC by the GwCommon byte 0x6 mode bits: 2 creates
 * the object lbl_1_bss_30 (fn_1_4528), 1 starts the MC context and listener (fn_1_45BC). Same tail as ObjectSetup. */
void fn_1_4630(void)
{
    s16 i;

    lbl_1_bss_1DD0 = -1;
    for (i = 0; i < 0x40; i++) {
        lbl_1_bss_1D50[i] = 0;
    }
    /* Mode bits in GwCommon byte 0x6 (low two bits, the mic field of the GameStat layout). */
    if (((u8)(*((u8 *)&GwCommon + 0x6) & 3)) != 0) {
        if (((u8)(*((u8 *)&GwCommon + 0x6) & 3)) == 2) {
            lbl_1_bss_30 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_4528);
            return;
        } else if (((u8)(*((u8 *)&GwCommon + 0x6) & 3)) == 1) {
            HuMCInit(0);
            lbl_1_bss_1DD0 = HuMCContextCreate(lbl_1_data_4ADC);
            HuMCListenerCreate(lbl_1_bss_1DD0, (MCResponseCallback)fn_1_45BC, 1);
            return;
        }
    }
}
void fn_1_4764(void);
void fn_1_47C8(void);
void fn_1_4834(void);
void fn_1_4898(void);
/* Exit to overlay 0x78: fades the audio out, clears the flag, closes data 0xB10000, starts fn_1_160, waits for the wipe,
 * tears down MC, waits for the flag, then calls overlay 0x78 from the history entry and ends the process. */
void fn_1_49C0(void)
{
    OMOVLHIS *his;

    HuAudSStreamAllFadeOut(1000);
    lbl_1_bss_2E = 0;
    HuDataDirClose(0xB10000);
    HuPrcChildCreate(fn_1_160, 0x100, 0x4000, 0, (HUPROCESS *)lbl_1_bss_8);
    WipeCreate(2, 6, 60);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    if ((u8)(*((u8 *)&GwCommon + 0x6) & 3) == 1) {
        if (lbl_1_bss_1DD0 != -1) {
            HuMCListenerKill();
            HuMCContextKill(lbl_1_bss_1DD0);
            HuMCClose();
        }
    }
    do {
        HuPrcVSleep();
    } while (lbl_1_bss_2E == 0);
    his = omOvlHisGet(0);
    omOvlHisChg(0, his->ovl, 1, 0);
    omOvlCallEx(0x78, 1, 0, 0);
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}
void fn_1_4AE0(void);
void ObjectSetup(void);
void fn_1_57E0(OMOBJ *obj, s16 index, s16 b, s16 c, s16 d, s16 e);
s32 fn_1_661C(void);
/* Model select step for lbl_1_bss_10 (called by fn_1_6914). work[0] counts frames (capped at 100) and work[1] is the
 * "moved" flag. Once work[0] passes 10, the d-pad bit 0x1 moves the selection in lbl_1_bss_1E8C down (wrapping 0..4) and
 * bit 0x2 moves it up, plays SE 0x25, and sets work[1] to 1. While work[1] is 1, the same model reset and shift
 * choice as fn_1_6F1C is applied for the selection (mode 0: reset parts 2 and 4, shift part 3; mode 2: reset 3 and 4,
 * shift 2; mode 3: reset 2 and 3, shift 4; others reset 2, 3 and 4). */
void fn_1_6624(OMOBJ *obj)
{
    OMOBJ *bank;
    s16 mode;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & 0x1) {
            if (--lbl_1_bss_1E8C[0] <= -1) {
                lbl_1_bss_1E8C[0] += 5;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & 0x2) {
            if (++lbl_1_bss_1E8C[0] >= 5) {
                lbl_1_bss_1E8C[0] -= 5;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    if (obj->work[1] == 1) {
        mode = lbl_1_bss_1E8C[0];
        bank = lbl_1_bss_10;
        if (mode == 0) {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[3], bank->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else if (mode == 2) {
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[2], bank->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else if (mode == 3) {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[4], bank->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        }
    }
}
/* Starts a model select (called by fn_1_918C). Applies the mode block of fn_1_6F1C to lbl_1_bss_10, then sets up the
 * ease object lbl_1_bss_24 (rotation, TP level, position and a uniform scale from the lbl_1_bss_1E8C entry, the scale
 * table lbl_1_rodata_DC), installs fn_1_3B1C on it and fn_1_6624 on obj, and sets motion 0 of lbl_1_bss_1C to 1. */
void fn_1_6914(OMOBJ *obj)
{
    OMOBJ *bank;
    OMOBJ *ease;
    MdbankScaleTable scales;
    HuVecF v;
    s16 mode;

    mode = lbl_1_bss_1E8C[0];
    bank = lbl_1_bss_10;
    if (mode == 0) {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[3], bank->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 2) {
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[2], bank->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 3) {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[4], bank->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
    }

    ease = lbl_1_bss_24;
    scales = *(MdbankScaleTable *)lbl_1_rodata_DC;
    ease->work[0] = 0;
    ease->work[1] = 0;
    ease->work[2] = 0;
    ease->work[3] = 0;
    Hu3DModelRotSet(ease->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_5C, lbl_1_rodata_8C);
    ease->work[0] = 1;
    ease->work[1] = 0;
    Hu3DModelTPLvlSet(ease->mdlId[0], lbl_1_rodata_98);
    v.x = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].x;
    v.y = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].y;
    v.z = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].z;
    Hu3DModelPosSetV(ease->mdlId[0], &v);
    v.x = scales.v[lbl_1_bss_1E8C[0]];
    v.y = scales.v[lbl_1_bss_1E8C[0]];
    v.z = scales.v[lbl_1_bss_1E8C[0]];
    Hu3DModelScaleSetV(ease->mdlId[0], &v);
    ease->objFunc = (OMOBJFUNC)fn_1_3B1C;
    obj->objFunc = (OMOBJFUNC)fn_1_6624;
    fn_1_312C(1);

}
static inline void fn_1_6CBC_ModelMode(s16 mode)
{
    OMOBJ *bank = lbl_1_bss_10;

    if (mode == 0) {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[3], bank->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 2) {
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[2], bank->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 3) {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[4], bank->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
    }
}

/* Model transform reset (called by fn_1_918C): resets the attr of parts 2, 3 and 4 of lbl_1_bss_10, then sets up the ease
 * object lbl_1_bss_24 from the lbl_1_bss_1E8C entry (rotation, TP level, position and uniform scale, as fn_1_6914) with
 * counters at 0 and fn_1_3B1C as objFunc. Clears obj->objFunc and sets motion 0 of lbl_1_bss_1C to 1. */
void fn_1_6CBC(OMOBJ *obj)
{
    OMOBJ *ease;
    MdbankScaleTable scales;
    HuVecF v;

    fn_1_6CBC_ModelMode(-1);

    ease = lbl_1_bss_24;
    scales = *(MdbankScaleTable *)lbl_1_rodata_DC;
    ease->work[0] = 0;
    ease->work[1] = 0;
    ease->work[2] = 0;
    ease->work[3] = 0;
    Hu3DModelRotSet(ease->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_5C, lbl_1_rodata_8C);
    ease->work[0] = 0;
    ease->work[1] = 0;
    Hu3DModelTPLvlSet(ease->mdlId[0], lbl_1_rodata_8C);
    v.x = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].x;
    v.y = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].y;
    v.z = ((HuVecF *)lbl_1_data_4AA0)[lbl_1_bss_1E8C[0]].z;
    Hu3DModelPosSetV(ease->mdlId[0], &v);
    v.x = scales.v[lbl_1_bss_1E8C[0]];
    v.y = scales.v[lbl_1_bss_1E8C[0]];
    v.z = scales.v[lbl_1_bss_1E8C[0]];
    Hu3DModelScaleSetV(ease->mdlId[0], &v);
    ease->objFunc = (OMOBJFUNC)fn_1_3B1C;
    obj->objFunc = NULL;
    fn_1_312C(1);

}
/* Per-model motion state of lbl_1_bss_10 (called by fn_1_918C). When obj->work[0] is 0, the mode byte lbl_1_bss_1E8C is
 * cleared and read back: mode 0 resets model parts 2 and 4 and starts a shift on part 3, mode 2 resets parts 3 and 4
 * and shifts part 2, mode 3 resets parts 2 and 3 and shifts part 4, other modes only reset parts 2, 3 and 4. Then
 * clears obj->objFunc and sets motion 0 of lbl_1_bss_1C to 1. */
void fn_1_6F1C(OMOBJ *obj)
{
    OMOBJ *bank;
    s16 mode;

    if (obj->work[0] == 0) {
        lbl_1_bss_1E8C[0] = 0;
        mode = lbl_1_bss_1E8C[0];
        bank = lbl_1_bss_10;
        if (mode == 0) {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[3], bank->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else if (mode == 2) {
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[2], bank->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else if (mode == 3) {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[4], bank->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        }
    }
    obj->objFunc = NULL;
    fn_1_312C(1);

}
/* Per-model motion state step (called by fn_1_918C). Same mode block as fn_1_6F1C on lbl_1_bss_10, with no work[0]
 * check: then clears obj->objFunc and sets motion 0 of lbl_1_bss_1C to 1. */
void fn_1_7134(OMOBJ *obj)
{
    OMOBJ *bank;
    s16 mode;

    mode = lbl_1_bss_1E8C[0];
    bank = lbl_1_bss_10;
    if (mode == 0) {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[3], bank->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 2) {
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[2], bank->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 3) {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(bank->mdlId[4], bank->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
    }
    obj->objFunc = NULL;
    fn_1_312C(1);

}
/* Same motion-state step as fn_1_6F1C (the second copy in the bank, called by fn_1_918C): mode byte lbl_1_bss_1E8C picks
 * the reset and shift parts of lbl_1_bss_10, then obj->objFunc is cleared and motion 0 of lbl_1_bss_1C is set to 1. */
void fn_1_7330(OMOBJ *obj)
{
    OMOBJ *bank;
    s16 mode;

    if (obj->work[0] == 0) {
        mode = lbl_1_bss_1E8C[0];
        bank = lbl_1_bss_10;
        if (mode == 0) {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[3], bank->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else if (mode == 2) {
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[2], bank->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else if (mode == 3) {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DMotionShiftSet(bank->mdlId[4], bank->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
        } else {
            Hu3DModelAttrReset(bank->mdlId[2], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[3], HU3D_MOTATTR_LOOP);
            Hu3DModelAttrReset(bank->mdlId[4], HU3D_MOTATTR_LOOP);
        }
    }
    obj->objFunc = NULL;
    fn_1_312C(1);

}
void fn_1_7538(OMOBJ *obj);
s16 fn_1_756C(OMOBJ *obj, s16 mode);
void fn_1_792C(OMOBJ *obj);
/* Panel step 1 (installed by fn_1_792C's setup path): shows member 0 of group lbl_1_bss_1EC6[11] and resets member 1, sets
 * lbl_1_bss_1DE0 and the four lbl_1_bss_1DE4 values to lbl_1_rodata_100, then installs fn_1_792C as the object function
 * and sets motion 1 of the script object lbl_1_bss_1C. */
void fn_1_7DD8(OMOBJ *obj)
{
    OMOBJ *script;
    s16 grp;
    s16 i;

    grp = 11;
    HuSprAttrSet(lbl_1_bss_1EC6[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_1EC6[grp], 1, 4);
    HuSprAttrReset(lbl_1_bss_1EC6[grp], 1, 4);
    lbl_1_bss_1DE0 = lbl_1_rodata_100;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DE4[i] = lbl_1_rodata_100;
    }
    obj->objFunc = fn_1_792C;
    script = lbl_1_bss_1C;
    script->mtnId[0] = 1;
}
/* Clears the four slot flags lbl_1_bss_1DF4 and sets attr 4 on members 0..3 of group lbl_1_bss_1EC6[10] (as fn_1_1C70),
 * then drops the object function of obj and sets motion 0 of lbl_1_bss_1C to 1. */
void fn_1_7F00(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DF4[i] = 0;
        HuSprAttrSet(lbl_1_bss_1EC6[10], i, 4);
    }
    obj->objFunc = NULL;
    script = lbl_1_bss_1C;
    script->mtnId[0] = 1;
}
/* Panel step 0 (page animator): clears the mode choice lbl_1_bss_1E8C[1] on the first frame and runs fn_1_756C in mode 0.
 * When the animator reports done, drops the object function and sets motion 1 of the script object lbl_1_bss_1C. */
void fn_1_7FA4(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        lbl_1_bss_1E8C[1] = 0;
    }
    if (fn_1_756C(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}
/* HUD step: on the first frame (obj->work[0] == 0) sets attr 4 on members 0 and 1 of group lbl_1_bss_1EC6[11];
 * then runs fn_1_756C in mode 1. When it reports done, drops the object function and sets motion 0 of lbl_1_bss_1C to 1. */
void fn_1_8028(OMOBJ *obj)
{
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        grp = 11;
        HuSprAttrSet(lbl_1_bss_1EC6[grp], 0, 4);
        HuSprAttrSet(lbl_1_bss_1EC6[grp], 1, 4);
    }
    if (fn_1_756C(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}
void fn_1_80F0(OMOBJ *obj);
void fn_1_8158(OMOBJ *obj);
s16 fn_1_81C0(OMOBJ *obj, s16 mode);
void fn_1_85D4(OMOBJ *obj);
/* Panel step for the second HUD set (as fn_1_7DD8 with group 12): installs fn_1_85D4. */
void fn_1_8A80(OMOBJ *obj)
{
    OMOBJ *script;
    s16 grp;
    s16 i;

    grp = 12;
    HuSprAttrSet(lbl_1_bss_1EC6[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_1EC6[grp], 1, 4);
    HuSprAttrReset(lbl_1_bss_1EC6[grp], 1, 4);
    lbl_1_bss_1DE0 = lbl_1_rodata_100;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DE4[i] = lbl_1_rodata_100;
    }
    obj->objFunc = fn_1_85D4;
    script = lbl_1_bss_1C;
    script->mtnId[0] = 1;
}
/* Same as fn_1_7F00: hides the four arrow sprites, drops the object function, sets motion 0 of lbl_1_bss_1C. */
void fn_1_8BA8(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DF4[i] = 0;
        HuSprAttrSet(lbl_1_bss_1EC6[10], i, 4);
    }
    obj->objFunc = NULL;
    script = lbl_1_bss_1C;
    script->mtnId[0] = 1;
}
/* Panel step 2 (second HUD set): clears the mode choice lbl_1_bss_1E8C[2] on the first frame and runs fn_1_81C0 in mode 0.
 * When the animator reports done, drops the object function and sets motion 1 of the script object lbl_1_bss_1C. */
void fn_1_8C4C(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        lbl_1_bss_1E8C[2] = 0;
    }
    if (fn_1_81C0(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}
/* As fn_1_8028 for the second HUD set: hides members 0 and 1 of group 12 on the first frame, then fn_1_81C0 mode 1. */
void fn_1_8CD0(OMOBJ *obj)
{
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        grp = 12;
        HuSprAttrSet(lbl_1_bss_1EC6[grp], 0, 4);
        HuSprAttrSet(lbl_1_bss_1EC6[grp], 1, 4);
    }
    if (fn_1_81C0(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}
void fn_1_8D98(OMOBJ *obj);
void fn_1_8E00(OMOBJ *obj);
s16 fn_1_1BF14(s16 flag, s16 dflt);
void fn_1_1BFDC(s16 idx, u32 messNum, s16 mesSpeed, s16 attrMode);
/* Plays SE 0x28 when type is 0, runs the bank model reaction 3 (fn_1_3918), shows message 0x250006 and returns the
 * choice. */
s16 fn_1_8E68(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    fn_1_3918(3);
    fn_1_1BFDC(1, 0x250006, 1, 0);
    return fn_1_1BF14(1, 1);
}
s16 fn_1_8F20(void);
s16 fn_1_9030(void);
s16 fn_1_918C(s16 arg0);
/* Bank list step: bank model reaction 2, message 0x250008, runs the list menu (fn_1_152EC) and closes the message
 * window. Returns 0. */
s16 fn_1_96A8(void)
{
    fn_1_3918(2);
    fn_1_1BFDC(1, 0x250008, 0, 0);
    fn_1_152EC(0);
    fn_1_1BBCC();
    return 0;
}
s16 fn_1_974C(void);
s16 fn_1_976C(s16 mode);
s16 fn_1_9E7C(s16 mode);
/* Deposit/withdraw step: camera pose 1 when mode is 0, title message 0x2000E, bank model reaction 2, message 0x250007,
 * runs fn_1_BE2C(mode), then camera pose 0. Returns 0. */
s16 fn_1_A5D4(s16 mode)
{
    if (mode == 0) {
        fn_1_2A8(1);
    }
    fn_1_1BAF4(0x2000E, 0);
    fn_1_3918(2);
    fn_1_1BFDC(1, 0x250007, 1, 0);
    fn_1_BE2C(mode);
    fn_1_2A8(0);
    return 0;
}
s16 fn_1_A6AC(void);
/* Reads the clock and returns the 12-hour hour plus one (1..12 maps to 2..13), with a debug report. */
s16 fn_1_AB5C(void)
{
    OSCalendarTime cal;
    s16 hour;

    OSTicksToCalendarTime(OSGetTime(), &cal);
    hour = cal.hour % 12;
    if (hour == 0) {
        hour = 12;
    }
    OSReport(lbl_1_data_5190, cal.hour, hour);
    return hour + 1;
}

/* Plays sound effect se into slot (or clears the slot when se is -1) and reports it. */
void fn_1_ABE0(s32 se, s16 slot)
{
    if (se != -1) {
        lbl_1_data_519C[slot] = HuAudFXPlay(se);
    } else {
        lbl_1_data_519C[slot] = -1;
    }
    OSReport(lbl_1_data_51AC, slot, lbl_1_data_519C[slot], se);
}

/* Stops the sound effects in the four slots of lbl_1_data_519C and clears them. */
void fn_1_AC8C(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_data_519C[i] != -1) {
            HuAudFXStop(lbl_1_data_519C[i]);
            OSReport(lbl_1_data_51D8, i, lbl_1_data_519C[i]);
        }
        lbl_1_data_519C[i] = -1;
    }
    OSReport(lbl_1_data_51FA);
}
/* Starts a camera move on lbl_1_bss_28: saves the current camera, sets the end pose (mode 0 or not) and installs fn_1_B60. */
void fn_1_F9C(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_28;

    obj->work[0] = 0;
    obj->work[1] = 30;
    obj->work[2] = 0;
    obj->work[3] = 0;
    Hu3DCameraPosGet(1, (Vec *)lbl_1_bss_1E38, (Vec *)lbl_1_bss_1E20, (Vec *)lbl_1_bss_1E08);
    memcpy(lbl_1_bss_1E2C, lbl_1_bss_1E38, sizeof(Vec));
    memcpy(lbl_1_bss_1E14, lbl_1_bss_1E20, sizeof(Vec));
    memcpy(lbl_1_bss_1DFC, lbl_1_bss_1E08, sizeof(Vec));
    if (mode == 0) {
        lbl_1_bss_1E2C[0] = lbl_1_rodata_78;
        lbl_1_bss_1E2C[1] = lbl_1_rodata_7C;
        lbl_1_bss_1E2C[2] = lbl_1_rodata_80;
        lbl_1_bss_1DFC[0] = lbl_1_rodata_78;
        lbl_1_bss_1DFC[1] = lbl_1_rodata_84;
        lbl_1_bss_1DFC[2] = lbl_1_rodata_88;
    } else {
        lbl_1_bss_1E2C[0] = lbl_1_rodata_40;
        lbl_1_bss_1E2C[1] = lbl_1_rodata_44;
        lbl_1_bss_1E2C[2] = lbl_1_rodata_48;
        lbl_1_bss_1DFC[0] = lbl_1_rodata_40;
        lbl_1_bss_1DFC[1] = lbl_1_rodata_4C;
        lbl_1_bss_1DFC[2] = lbl_1_rodata_50;
    }
    obj->objFunc = fn_1_B60;
}
f32 fn_1_19CA8(f32 p0, f32 p1, f32 p2, f32 t);
f32 fn_1_19D8C(f32 from, f32 to, f32 value, f32 range);
void fn_1_1BDA0(void);
void fn_1_AD5C(MDBANK_MODEL *mdl);
/* 0xAD5C: item view. Flies model mdl to the front of the camera, then lets the player spin it with the C stick while
 * its lbl_1_bss_1D50 flag plays its motions and sounds (kind 29 exits to overlay 0x78, kind 3 runs the clock motion
 * state machine in state/count). B flies it back to its shelf position and returns. */
void fn_1_AD5C(MDBANK_MODEL *mdl)
{
    f32 scale;
    f32 stickY;
    HuVecF cur;
    HuVecF start;
    HuVecF ctrl;
    HuVecF mid;
    s16 played;
    s16 i;
    f32 t;
    f32 spin;

    fn_1_1BDA0();
    start.x = mdl->pos.x;
    start.y = mdl->pos.y;
    start.z = mdl->pos.z;
    mid.x = lbl_1_rodata_78;
    mid.y = lbl_1_rodata_13C;
    mid.z = lbl_1_rodata_140;
    ctrl.x = (start.x + mid.x) / 2.0f;
    ctrl.y = lbl_1_rodata_148 + (start.y + mid.y) / 2.0f;
    ctrl.z = (start.z + mid.z) / 2.0f;
    HuAudFXPlay(0x3FF);
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        t = fn_1_19D8C(lbl_1_rodata_8C, lbl_1_rodata_98, (f32)i, lbl_1_rodata_9C);
        cur.x = fn_1_19CA8(start.x, ctrl.x, mid.x, t);
        cur.y = fn_1_19CA8(start.y, ctrl.y, mid.y, t);
        cur.z = fn_1_19CA8(start.z, ctrl.z, mid.z, t);
        Hu3DModelPosSetV(mdl->model, &cur);
    }
    fn_1_F9C(0);
    HuPrcSleep(30);
    fn_1_1BAF4(0x20011, 0);
    fn_1_1BFDC(1, mdl->unk10, 0, 0);
    if (mdl->kind == 3) {
        mdl->state = 0;
        mdl->count = 0;
    }
    for (i = 0; i < 40; i++) {
        lbl_1_bss_1D50[i] = 0;
    }
    i = played = 0;
    for (;;) {
        HuPrcVSleep();
        spin = lbl_1_rodata_14C * HuPadSubStkX[0];
        stickY = lbl_1_rodata_150 * HuPadSubStkY[0];
        Hu3DModelRotGet(mdl->model, &cur);
        cur.y += spin;
        if (cur.y <= lbl_1_rodata_8C) {
            cur.y += lbl_1_rodata_154;
        }
        if (cur.y > lbl_1_rodata_154) {
            cur.y -= lbl_1_rodata_154;
        }
        Hu3DModelRotSetV(mdl->model, &cur);
        if (lbl_1_bss_1D50[mdl->unk14] != 0 && i == 0) {
            i = 0;
            lbl_1_bss_1D50[mdl->unk14] = 0;
            if (mdl->kind == 29) {
                fn_1_ABE0(mdl->data50[0], 0);
                Hu3DMotionShiftSet(mdl->model, mdl->motion, lbl_1_rodata_8C, lbl_1_rodata_8C, 0);
                HuPrcSleep(30);
                fn_1_49C0();
            }
            if (mdl->kind == 3) {
                if (mdl->state == 0) {
                    mdl->state = 1;
                }
                continue;
            }
            if (played == 0 || Hu3DMotionEndCheck(mdl->model)) {
                Hu3DMotionShiftSet(mdl->model, mdl->motion, lbl_1_rodata_8C, lbl_1_rodata_8C, 0);
                if (mdl->kind == 1) {
                    HuPrcVSleep();
                    if ((u32)frandmod(2) == 0) {
                        Hu3DMotionStartEndSet(mdl->model, lbl_1_rodata_98, lbl_1_rodata_158);
                        fn_1_ABE0(mdl->data50[0], 0);
                    } else {
                        Hu3DMotionStartEndSet(mdl->model, lbl_1_rodata_15C, lbl_1_rodata_154);
                        fn_1_ABE0(mdl->data50[1], 1);
                    }
                } else if (mdl->kind == 28) {
                    HuPrcVSleep();
                    if ((u32)frandmod(2) == 0) {
                        Hu3DMotionStartEndSet(mdl->model, lbl_1_rodata_98, lbl_1_rodata_158);
                        fn_1_ABE0(mdl->data50[0], 0);
                    } else {
                        Hu3DMotionStartEndSet(mdl->model, lbl_1_rodata_F8, lbl_1_rodata_160);
                        fn_1_ABE0(mdl->data50[1], 1);
                    }
                } else {
                    fn_1_ABE0(mdl->data50[0], 0);
                }
                played = 1;
                i = 100;
            }
        } else if ((HuPadBtnDown[0] & PAD_BUTTON_B) && i == 0) {
            HuAudFXPlay(0x28);
            break;
        }
        if (mdl->kind == 3 && mdl->state != 0) {
            switch (mdl->state) {
            case 1:
                Hu3DMotionShiftSet(mdl->model, mdl->joint[0], lbl_1_rodata_8C, lbl_1_rodata_8C, 0);
                mdl->state = 2;
                mdl->count = fn_1_AB5C();
                HuPrcVSleep();
                fn_1_ABE0(mdl->data50[0], 0);
                mdl->seFlag = 0;
                break;
            case 2:
                if (mdl->seFlag == 1 && Hu3DMotionTimeGet(mdl->model) >= lbl_1_rodata_164) {
                    fn_1_ABE0(mdl->data50[2], 2);
                    mdl->seFlag = 0;
                }
                if (Hu3DMotionEndCheck(mdl->model)) {
                    if (--mdl->count == 0) {
                        mdl->state = 3;
                    } else {
                        fn_1_ABE0(mdl->data50[1], 1);
                        Hu3DMotionShiftSet(mdl->model, mdl->joint[1], lbl_1_rodata_8C, lbl_1_rodata_8C, 0);
                        mdl->seFlag = 1;
                    }
                }
                break;
            case 3:
                Hu3DMotionShiftSet(mdl->model, mdl->joint[2], lbl_1_rodata_8C, lbl_1_rodata_8C, 0);
                mdl->state = 0;
                fn_1_ABE0(mdl->data50[0], 0);
                break;
            }
        }
        if (--i <= 0) {
            i = 0;
        }
    }
    fn_1_1BBCC();
    fn_1_1BDA0();
    fn_1_F9C(1);
    if (mdl->kind == 3) {
        Hu3DMotionShiftSet(mdl->model, mdl->joint[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_PAUSE);
        HuPrcVSleep();
        Hu3DMotionTimeSet(mdl->model, lbl_1_rodata_8C);
        HuPrcVSleep();
        Hu3DMotionShiftSet(mdl->model, mdl->joint[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_PAUSE);
    } else {
        Hu3DMotionTimeSet(mdl->model, lbl_1_rodata_8C);
        HuPrcVSleep();
        Hu3DMotionShiftSet(mdl->model, mdl->motion, lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_PAUSE);
    }
    fn_1_AC8C();
    Hu3DModelScaleGet(mdl->model, &cur);
    scale = cur.x;
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        t = fn_1_19D8C(lbl_1_rodata_8C, lbl_1_rodata_98, (f32)i, lbl_1_rodata_9C);
        cur.x = fn_1_19CA8(mid.x, ctrl.x, start.x, t);
        cur.y = fn_1_19CA8(mid.y, ctrl.y, start.y, t);
        cur.z = fn_1_19CA8(mid.z, ctrl.z, start.z, t);
        Hu3DModelPosSetV(mdl->model, &cur);
    }
}
void fn_1_BE2C(s16 mode);
/* Item shelf browser (mode 1 starts on model 29, else 0): the cursor model lbl_1_bss_24 follows the selected shelf
 * model of lbl_1_bss_1210; the d-pad moves over the 5x6 shelf, A opens an owned item in fn_1_AD5C, B leaves. */
void fn_1_BE2C(s16 mode)
{
    s16 sel;
    s16 wait;

    sel = 0;
    wait = 0;
    if (mode == 1) {
        sel = 29;
    }
    fn_1_4270(1, lbl_1_bss_1210[sel].model);
    for (;;) {
        HuPrcVSleep();
        fn_1_4010(lbl_1_bss_1210[sel].model);
        if (++wait <= 10) {
            continue;
        }
        wait = 100;
        if (HuPadDStkDown[0] & 0x8) {
            HuAudFXPlay(0x25);
            sel -= 6;
            if (sel <= -1) {
                sel += 30;
            }
            wait = 0;
        } else if (HuPadDStkDown[0] & 0x4) {
            HuAudFXPlay(0x25);
            sel += 6;
            if (sel >= 30) {
                sel -= 30;
            }
            wait = 0;
        } else if (HuPadDStkDown[0] & 0x1) {
            HuAudFXPlay(0x25);
            sel -= 1;
            if (sel <= -1) {
                sel += 30;
            }
            wait = 0;
        } else if (HuPadDStkDown[0] & 0x2) {
            HuAudFXPlay(0x25);
            sel += 1;
            if (sel >= 30) {
                sel -= 30;
            }
            wait = 0;
        } else if (HuPadBtnDown[0] & 0x200) {
            HuAudFXPlay(0x28);
            break;
        } else if (HuPadBtnDown[0] & 0x100) {
            HuAudFXPlay(0x26);
            if (lbl_1_bss_1210[sel].attrOn == 1) {
                fn_1_1BBCC();
                fn_1_4270(0, lbl_1_bss_1210[sel].model);
                fn_1_AD5C(&lbl_1_bss_1210[sel]);
                fn_1_4270(1, lbl_1_bss_1210[sel].model);
                fn_1_1BAF4(0x2000E, 0);
                fn_1_1BFDC(1, 0x250007, 1, 0);
            }
        }
    }
    fn_1_1BBCC();
    fn_1_4270(0, lbl_1_bss_1210[sel].model);
}
/* Shows the models of lbl_1_bss_1210 whose save flag is set and hides the others, updating attrOn. */
void fn_1_C610(void)
{
    MDBANK_MODEL *mdl;
    s16 i;

    for (i = 0; i < 30; i++) {
        mdl = &lbl_1_bss_1210[i];
        if (GWSaveFlagGet(mdl->saveFlag)) {
            mdl->attrOn = 1;
            Hu3DModelAttrReset(mdl->model, 1);
        } else {
            mdl->attrOn = 0;
            Hu3DModelAttrSet(mdl->model, 1);
        }
    }
}
void fn_1_C6A4(void);
void fn_1_CAD0(OMOBJ *obj);
/* Arrow press: side 0 or 1 plays SE 0x2C, sets the object's flash timer (work[0] or work[1]) to 5 and swaps the arrow
 * bank of group lbl_1_data_51FC. */
void fn_1_CB70(s16 side)
{
    OMOBJ *obj = (OMOBJ *)lbl_1_bss_34;

    if (side == 0) {
        HuAudFXPlay(0x2C);
        obj->work[0] = 5;
        HuSprBankSet(lbl_1_data_51FC, 1, 1);
    }
    if (side == 1) {
        HuAudFXPlay(0x2C);
        obj->work[1] = 5;
        HuSprBankSet(lbl_1_data_51FC, 2, 3);
    }
}

/* Shows (flag != 0) or hides members 1 and 2 (the arrows) of group lbl_1_data_51FC. */
void fn_1_CC14(s16 flag)
{
    s16 grp = lbl_1_data_51FC;

    if (flag) {
        HuSprAttrReset(grp, 1, 4);
        HuSprAttrReset(grp, 2, 4);
    } else {
        HuSprAttrSet(grp, 1, 4);
        HuSprAttrSet(grp, 2, 4);
    }
}

/* Hides window lbl_1_data_51FE (flag 0) or shows it with message mess at instant speed. */
void fn_1_CC98(s16 flag, u32 mess)
{
    s16 win = lbl_1_data_51FE;

    if (flag == 0) {
        HuWinDispOff(win);
        HuWinAttrSet(win, 0x801);
    } else {
        HuWinDispOn(win);
        HuWinAttrSet(win, 0x801);
        HuWinMesSet(win, mess);
        HuWinMesSpeedSet(win, 0);
    }
}
void fn_1_CD20(s16 flag, s16 sel);
/* Cursor of group lbl_1_data_51FC (member 8): hidden when flag is 0, else placed on cell sel of the two-column list. */
void fn_1_CD20(s16 flag, s16 sel)
{
    s16 grp = lbl_1_data_51FC;
    s16 row;
    s16 col;
    HuVecF pos;

    if (flag == 0) {
        HuSprAttrSet(grp, 8, 4);
    } else {
        HuSprAttrReset(grp, 8, 4);
        row = sel / 2;
        col = sel % 2;
        pos.x = col * 260 - 130;
        pos.y = (row + 2) * 28 - 122;
        pos.z = lbl_1_rodata_8C;
        HuSprPosSet(grp, 8, pos.x, pos.y);
    }
}
void fn_1_CE58(void);
void fn_1_D1D8(s16 mode, s16 idx, s16 flag);
/* Shows the page counter "cur / count" with the digit sprites 3-7 of group lbl_1_data_51FC (each clamped to 0..99,
 * the tens digit hidden below 10). */
void fn_1_D660(s16 cur, s16 count)
{
    HUSPR_GROUPID grp = lbl_1_data_51FC;
    s16 tens = 0;
    s16 ones = 0;

    HuSprAttrReset(grp, 3, 4);
    HuSprAttrReset(grp, 4, 4);
    HuSprAttrReset(grp, 5, 4);
    HuSprAttrReset(grp, 6, 4);
    HuSprAttrReset(grp, 7, 4);
    HuSprBankSet(grp, 5, 10);

    if (cur <= 0) {
        cur = 0;
    }
    if (cur >= 99) {
        cur = 99;
    }
    tens = cur / 10;
    ones = cur % 10;
    HuSprBankSet(grp, 3, tens);
    HuSprBankSet(grp, 4, ones);

    if (count <= 0) {
        count = 0;
    }
    if (count >= 99) {
        count = 99;
    }
    tens = count / 10;
    ones = count % 10;
    HuSprBankSet(grp, 6, tens);
    HuSprBankSet(grp, 7, ones);

    if (cur < 10) {
        HuSprAttrSet(grp, 3, 4);
    }
    if (count < 10) {
        HuSprAttrSet(grp, 6, 4);
    }
}
void fn_1_D850(void);
/* TRUE when the minigame whose overlay is ovl is unlocked (looked up in MgDataTbl). */
s16 fn_1_D98C(u16 ovl)
{
    s16 i;
    s16 j; // MATCH HACK

    j = i = 0;
    while (1) {
        if (MgDataTbl[i].ovl == 0xFFFF) {
            break;
        }
        if (ovl == MgDataTbl[i].ovl) {
            if (GWMgUnlockGet(i + 0x2BD)) {
                return TRUE;
            } else {
                return FALSE;
            }
        }
        i++;
    }
    return FALSE;
}
void fn_1_DA34(void);
/* Hides the 14 list window frames of lbl_1_bss_11F2; when mode is not 0, shows up to 7 rows of the list (a, b) from
 * lbl_1_bss_608, starting at entry top. */
void fn_1_DF28(s16 mode, s16 a, s16 b, s16 top)
{
    s16 i;
    s16 j;

    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            HuWinDispOff(lbl_1_bss_11F2[i][j]);
        }
    }
    if (mode != 0) {
        j = 7;
        if (lbl_1_bss_11C0[a][b] < 7) {
            j = lbl_1_bss_11C0[a][b];
        }
        for (i = 0; i < j; i++) {
            HuWinPosSet(lbl_1_bss_11F2[i][0], lbl_1_rodata_1FC, (f32)(i * 0x1C + 0x78));
            HuWinDispOn(lbl_1_bss_11F2[i][0]);
            HuWinMesSet(lbl_1_bss_11F2[i][0], lbl_1_bss_608[a][b][i + top]);
            HuWinMesSpeedSet(lbl_1_bss_11F2[i][0], 0);
        }
    }
}
void fn_1_E130(void);
/* Opens the record list on list arg (lbl_1_bss_39) at column and row 0: resets the step timer, shows the rows when
 * mode is not 0, and shows the help message 0x250025. */
void fn_1_F02C(s16 mode, s16 list)
{
    lbl_1_bss_38 = 0;
    lbl_1_bss_39 = list;
    lbl_1_bss_3A = 0;
    lbl_1_bss_3B = 0;
    fn_1_DF28(mode, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
    fn_1_CC98(1, 0x250025);
}
void fn_1_F2CC(void);
/* Builds the twelve minigame record rows: lbl_1_bss_488 from the player's records (GWMgRecordGet; locked games show
 * 0x250022/0x250021) and lbl_1_bss_308 from the staff records of lbl_1_data_341C. The record type picks the format:
 * 0 is m:ss:cc from frames, 1 is ss.cc, 2 a plain count. Each row is printed to the debug log. */
void fn_1_F2CC(void)
{
    s16 i;
    u32 val;
    u32 rec;

    OSReport(lbl_1_data_524D);
    for (i = 0; i < 12; i++) {
        lbl_1_bss_488[i].messNum[0] = MgDataTbl[lbl_1_data_33D4[i].mgNo - 0x2BD].nameMes;
        rec = GWMgRecordGet(lbl_1_data_33D4[i].recNo);
        sprintf(lbl_1_bss_488[i].insText[0], lbl_1_data_5284, 0);
        sprintf(lbl_1_bss_488[i].insText[1], lbl_1_data_5284, 0);
        sprintf(lbl_1_bss_488[i].insText[2], lbl_1_data_5284, 0);
        if (GWMgUnlockGet(lbl_1_data_33D4[i].mgNo) == 0) {
            lbl_1_bss_488[i].messNum[0] = 0x250022;
            lbl_1_bss_488[i].messNum[1] = 0x250021;
        } else {
            switch (lbl_1_data_33D4[i].type) {
            case 0:
                lbl_1_bss_488[i].messNum[1] = 0x250023;
                val = rec / 3600;

                sprintf(lbl_1_bss_488[i].insText[0], lbl_1_data_5284, val);
                val = (rec % 3600) / 60;
                sprintf(lbl_1_bss_488[i].insText[1], lbl_1_data_5287, val);
                val = (u32)(lbl_1_rodata_21C * ((rec % 3600) % 60));

                sprintf(lbl_1_bss_488[i].insText[2], lbl_1_data_5287, val);
                OSReport(lbl_1_data_528C, lbl_1_data_33D4[i].mgNo, lbl_1_bss_488[i].insText[0], lbl_1_bss_488[i].insText[1], lbl_1_bss_488[i].insText[2]);
                break;
            case 1:
                lbl_1_bss_488[i].messNum[1] = 0x250024;
                val = rec / 100;

                sprintf(lbl_1_bss_488[i].insText[0], lbl_1_data_5287, val);
                val = rec % 100;

                sprintf(lbl_1_bss_488[i].insText[1], lbl_1_data_5287, val);
                OSReport(lbl_1_data_529E, lbl_1_data_33D4[i].mgNo, lbl_1_bss_488[i].insText[0], lbl_1_bss_488[i].insText[1]);
                break;
            case 2:
                lbl_1_bss_488[i].messNum[1] = 0x25002B;
                val = rec;

                sprintf(lbl_1_bss_488[i].insText[0], lbl_1_data_5284, val);
                OSReport(lbl_1_data_52AD, lbl_1_data_33D4[i].mgNo, lbl_1_bss_488[i].insText[0]);
                break;
            }
        }
    }
    OSReport(lbl_1_data_4B84);
    OSReport(lbl_1_data_51FA);
    OSReport(lbl_1_data_52B9);
    for (i = 0; i < 12; i++) {
        lbl_1_bss_308[i].messNum[0] = lbl_1_bss_488[i].messNum[0];
        lbl_1_bss_308[i].messNum[1] = lbl_1_bss_488[i].messNum[1];
        sprintf(lbl_1_bss_308[i].insText[0], lbl_1_data_5284, 0);
        sprintf(lbl_1_bss_308[i].insText[1], lbl_1_data_5284, 0);
        sprintf(lbl_1_bss_308[i].insText[2], lbl_1_data_5284, 0);
        switch (lbl_1_data_33D4[i].type) {
        case 0:
            sprintf(lbl_1_bss_308[i].insText[0], lbl_1_data_5284, lbl_1_data_341C[i].v[0]);
            sprintf(lbl_1_bss_308[i].insText[1], lbl_1_data_5287, lbl_1_data_341C[i].v[1]);
            sprintf(lbl_1_bss_308[i].insText[2], lbl_1_data_5287, lbl_1_data_341C[i].v[2]);
            OSReport(lbl_1_data_528C, lbl_1_data_33D4[i].mgNo, lbl_1_bss_308[i].insText[0], lbl_1_bss_308[i].insText[1], lbl_1_bss_308[i].insText[2]);
            break;
        case 1:
            sprintf(lbl_1_bss_308[i].insText[0], lbl_1_data_5287, lbl_1_data_341C[i].v[0]);
            sprintf(lbl_1_bss_308[i].insText[1], lbl_1_data_5287, lbl_1_data_341C[i].v[1]);
            OSReport(lbl_1_data_529E, lbl_1_data_33D4[i].mgNo, lbl_1_bss_308[i].insText[0], lbl_1_bss_308[i].insText[1]);
            break;
        case 2:
            sprintf(lbl_1_bss_308[i].insText[0], lbl_1_data_5284, lbl_1_data_341C[i].v[0]);
            OSReport(lbl_1_data_52AD, lbl_1_data_33D4[i].mgNo, lbl_1_bss_308[i].insText[0]);
            break;
        }
    }
    OSReport(lbl_1_data_4B84);
}
/* Window message display for seven rows (called by fn_1_101E8, fn_1_10CA4 and fn_1_146BC). Hides all 14 frames of
 * lbl_1_bss_11F2. When arg0 is set, places the rows at x = row * 28 + 120 and shows them. arg2 0 takes the messages and
 * inserts of lbl_1_bss_488, arg2 1 those of lbl_1_bss_308; the table row is row + arg3. Other arg2 values only hide.
 * arg1 is unused. */
void fn_1_FC34(s16 arg0, s32 arg1, s16 arg2, s16 arg3)
{
    s16 i;
    s16 j;

    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            HuWinDispOff(lbl_1_bss_11F2[i][j]);
        }
    }
    if (arg0 != 0) {
        if (arg2 == 0) {
            for (i = 0; i < 7; i++) {
                HuWinPosSet(lbl_1_bss_11F2[i][0], lbl_1_rodata_64, (f32)(i * 0x1C + 0x78));
                HuWinPosSet(lbl_1_bss_11F2[i][1], lbl_1_rodata_220, (f32)(i * 0x1C + 0x78));
                HuWinDispOn(lbl_1_bss_11F2[i][0]);
                HuWinDispOn(lbl_1_bss_11F2[i][1]);
                HuWinMesSet(lbl_1_bss_11F2[i][0], lbl_1_bss_488[i + arg3].messNum[0]);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][0], 0);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_488[i + arg3].insText[0], 0);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_488[i + arg3].insText[1], 1);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_488[i + arg3].insText[2], 2);
                HuWinMesSet(lbl_1_bss_11F2[i][1], lbl_1_bss_488[i + arg3].messNum[1]);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][1], 0);
            }
        }
        if (arg2 == 1) {
            for (i = 0; i < 7; i++) {
                HuWinPosSet(lbl_1_bss_11F2[i][0], lbl_1_rodata_64, (f32)(i * 0x1C + 0x78));
                HuWinPosSet(lbl_1_bss_11F2[i][1], lbl_1_rodata_220, (f32)(i * 0x1C + 0x78));
                HuWinDispOn(lbl_1_bss_11F2[i][0]);
                HuWinDispOn(lbl_1_bss_11F2[i][1]);
                HuWinMesSet(lbl_1_bss_11F2[i][0], lbl_1_bss_308[i + arg3].messNum[0]);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][0], 0);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_308[i + arg3].insText[0], 0);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_308[i + arg3].insText[1], 1);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_308[i + arg3].insText[2], 2);
                HuWinMesSet(lbl_1_bss_11F2[i][1], lbl_1_bss_308[i + arg3].messNum[1]);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][1], 0);
            }
        }
    }
}
void fn_1_101E8(void);
/* List page setup: clears the counter and cursor bytes, sets the list column lbl_1_bss_3A to col, shows the list
 * (fn_1_FC34) and message 0x250016 (col 0) or 0x250018 in window lbl_1_data_51FE. */
void fn_1_10CA4(s16 mode, s16 col)
{
    lbl_1_bss_38 = 0;
    lbl_1_bss_39 = 0;
    lbl_1_bss_3A = col;
    lbl_1_bss_3B = 0;
    fn_1_FC34(mode, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
    if (col == 0) {
        fn_1_CC98(1, 0x250016);
    } else {
        fn_1_CC98(1, 0x250018);
    }
}
void fn_1_10DE0(void);
typedef struct MdbankMesIdTable_s {
    /* 0x0 */ s32 ids[0x7]; /* message numbers of the seven rows, copied from lbl_1_rodata_224 */
} MdbankMesIdTable;

/* Window message step with a save flag (called by fn_1_113E0 and fn_1_146BC). Hides all 14 frames of lbl_1_bss_11F2.
 * When arg0 is set and arg2 is 0, shows the seven rows (x = row * 28 + 120, y from lbl_1_rodata_64 and lbl_1_rodata_220)
 * and sets their messages. Row 6 with save flag 0x32 clear shows messages 0x250022 and 0x250021 instead. The other rows
 * show lbl_1_rodata_224[row] on their first frame and the report text of lbl_1_bss_260[row] inserted on their second.
 * arg1 is unused. */
void fn_1_11088(s16 arg0, s16 arg1, s16 arg2, s16 arg3)
{
    MdbankMesIdTable msgs;
    s16 i;
    s16 j;

    msgs = *(MdbankMesIdTable *)lbl_1_rodata_224;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            HuWinDispOff(lbl_1_bss_11F2[i][j]);
        }
    }
    if (arg0 != 0 && arg2 == 0) {
        for (i = 0; i < 7; i++) {
            HuWinPosSet(lbl_1_bss_11F2[i][0], lbl_1_rodata_64, (f32)(i * 0x1C + 0x78));
            HuWinPosSet(lbl_1_bss_11F2[i][1], lbl_1_rodata_220, (f32)(i * 0x1C + 0x78));
            HuWinDispOn(lbl_1_bss_11F2[i][0]);
            HuWinDispOn(lbl_1_bss_11F2[i][1]);
            if (i == 6 && GWSaveFlagGet(0x32) == 0) {
                HuWinMesSet(lbl_1_bss_11F2[i][0], 0x250022);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][0], 0);
                HuWinMesSet(lbl_1_bss_11F2[i][1], 0x250021);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][1], 0);
            } else {
                HuWinMesSet(lbl_1_bss_11F2[i][0], msgs.ids[i]);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][0], 0);
                HuWinInsertMesSet(lbl_1_bss_11F2[i][1], (u32)lbl_1_bss_260[i].text, 0);
                HuWinMesSet(lbl_1_bss_11F2[i][1], 0x25001A);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][1], 0);
            }
        }
    }
}
void fn_1_113DC(void);
/* Item select setup: clears the counter and the three cursor bytes lbl_1_bss_38..3B, shows the window list
 * (fn_1_11088) and message 0x250013 in window lbl_1_data_51FE. */
void fn_1_113E0(s16 mode)
{
    lbl_1_bss_38 = 0;
    lbl_1_bss_39 = 0;
    lbl_1_bss_3A = 0;
    lbl_1_bss_3B = 0;
    fn_1_11088(mode, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
    fn_1_CC98(1, 0x250013);
}
void fn_1_114BC(void);
void fn_1_11A88(void);
void fn_1_12BA4(s16 arg0);
void fn_1_1301C(s16 show, s16 row);
void fn_1_11CC8(void);
/* Item grid sprites: group lbl_1_bss_15A holds ten cells (frame, icon back, icon, 5-digit price, offsets from
 * lbl_1_data_5410 around each lbl_1_data_5398 cell) and the cursor member 0x50; group lbl_1_bss_158 holds the detail
 * panel (lbl_1_data_5524 offsets), ten digit sprites and four 4-digit counters around the lbl_1_data_5470 cells. */
void fn_1_11CC8(void)
{
    HuVecF pos;
    s16 i;
    s16 grp;
    HUSPRID spr;

    grp = lbl_1_bss_15A = HuSprGrpCreate(0x5A);
    for (i = 0; i < 10; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[5], 100, 0);
        HuSprGrpMemberSet(grp, i + 0, spr); // MATCH HACK
        pos.x = lbl_1_data_5410[0].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[0].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i + 0, pos.x, pos.y);
        HuSprScaleSet(grp, i + 0, lbl_1_rodata_240, lbl_1_rodata_240);
    }
    for (i = 0; i < 10; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[0], 200, 0);
        HuSprGrpMemberSet(grp, i + 10, spr);
        pos.x = lbl_1_data_5410[1].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[1].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i + 10, pos.x, pos.y);
        HuSprScaleSet(grp, i + 10, lbl_1_rodata_244, lbl_1_rodata_244);
        HuSprTPLvlSet(grp, i + 10, lbl_1_rodata_248);
    }
    for (i = 0; i < 10; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[4], 190, 0);
        HuSprGrpMemberSet(grp, i + 20, spr);
        pos.x = lbl_1_data_5410[2].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[2].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i + 20, pos.x, pos.y);
        HuSprScaleSet(grp, i + 20, lbl_1_rodata_244, lbl_1_rodata_244);
    }
    for (i = 0; i < 10; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 5 + 30, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 5 + 31, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 5 + 32, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 5 + 33, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 5 + 34, spr);
        pos.x = lbl_1_data_5410[3].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[3].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i * 5 + 30, pos.x, pos.y);
        pos.x = lbl_1_data_5410[4].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[4].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i * 5 + 31, pos.x, pos.y);
        pos.x = lbl_1_data_5410[5].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[5].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i * 5 + 32, pos.x, pos.y);
        pos.x = lbl_1_data_5410[6].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[6].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i * 5 + 33, pos.x, pos.y);
        pos.x = lbl_1_data_5410[7].x + lbl_1_data_5398[i].x;
        pos.y = lbl_1_data_5410[7].y + lbl_1_data_5398[i].y;
        HuSprPosSet(grp, i * 5 + 34, pos.x, pos.y);
    }
    spr = HuSprCreate(lbl_1_bss_1EE0[0x52], 110, 0);
    HuSprGrpMemberSet(grp, 0x50, spr);

    grp = lbl_1_bss_158 = HuSprGrpCreate(0x44);
    spr = HuSprCreate(lbl_1_bss_1EE0[5], 100, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    pos.x = lbl_1_data_5524[0].x;
    pos.y = lbl_1_data_5524[0].y;
    HuSprPosSet(grp, 0, pos.x, pos.y);
    spr = HuSprCreate(lbl_1_bss_1EE0[0], 200, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    pos.x = lbl_1_data_5524[1].x;
    pos.y = lbl_1_data_5524[1].y;
    HuSprPosSet(grp, 1, pos.x, pos.y);
    HuSprScaleSet(grp, 1, lbl_1_rodata_244, lbl_1_rodata_244);
    HuSprTPLvlSet(grp, 1, lbl_1_rodata_248);
    spr = HuSprCreate(lbl_1_bss_1EE0[4], 100, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    pos.x = lbl_1_data_5524[2].x;
    pos.y = lbl_1_data_5524[2].y;
    HuSprPosSet(grp, 2, pos.x, pos.y);
    HuSprScaleSet(grp, 2, lbl_1_rodata_244, lbl_1_rodata_244);
    spr = HuSprCreate(lbl_1_bss_1EE0[6], 100, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[6], 100, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[6], 100, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[6], 100, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[6], 100, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    pos.x = lbl_1_data_5524[3].x;
    pos.y = lbl_1_data_5524[3].y;
    HuSprPosSet(grp, 3, pos.x, pos.y);
    pos.x = lbl_1_data_5524[4].x;
    pos.y = lbl_1_data_5524[4].y;
    HuSprPosSet(grp, 4, pos.x, pos.y);
    pos.x = lbl_1_data_5524[5].x;
    pos.y = lbl_1_data_5524[5].y;
    HuSprPosSet(grp, 5, pos.x, pos.y);
    pos.x = lbl_1_data_5524[6].x;
    pos.y = lbl_1_data_5524[6].y;
    HuSprPosSet(grp, 6, pos.x, pos.y);
    pos.x = lbl_1_data_5524[7].x;
    pos.y = lbl_1_data_5524[7].y;
    HuSprPosSet(grp, 7, pos.x, pos.y);
    for (i = 0; i < 10; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[8], 100, 9 - i);
        HuSprGrpMemberSet(grp, i + 8, spr);
        pos.x = lbl_1_data_54E8[0].x + lbl_1_data_5470[i].x;
        pos.y = lbl_1_data_54E8[0].y + lbl_1_data_5470[i].y;
        HuSprPosSet(grp, i + 8, pos.x, pos.y);
    }
    for (i = 0; i < 10; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 4 + 18, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 4 + 19, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 4 + 20, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[7], 100, 0);
        HuSprGrpMemberSet(grp, i * 4 + 21, spr);
        pos.x = lbl_1_data_54E8[1].x + lbl_1_data_5470[i].x;
        pos.y = lbl_1_data_54E8[1].y + lbl_1_data_5470[i].y;
        HuSprPosSet(grp, i * 4 + 18, pos.x, pos.y);
        pos.x = lbl_1_data_54E8[2].x + lbl_1_data_5470[i].x;
        pos.y = lbl_1_data_54E8[2].y + lbl_1_data_5470[i].y;
        HuSprPosSet(grp, i * 4 + 19, pos.x, pos.y);
        pos.x = lbl_1_data_54E8[3].x + lbl_1_data_5470[i].x;
        pos.y = lbl_1_data_54E8[3].y + lbl_1_data_5470[i].y;
        HuSprPosSet(grp, i * 4 + 20, pos.x, pos.y);
        pos.x = lbl_1_data_54E8[4].x + lbl_1_data_5470[i].x;
        pos.y = lbl_1_data_54E8[4].y + lbl_1_data_5470[i].y;
        HuSprPosSet(grp, i * 4 + 21, pos.x, pos.y);
    }
    HuSprGrpPosSet(lbl_1_bss_15A, lbl_1_rodata_A0, lbl_1_rodata_58);
    HuSprGrpPosSet(lbl_1_bss_158, lbl_1_rodata_A0, lbl_1_rodata_58);
    lbl_1_bss_3C = (s32)omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_11A88);
    fn_1_12BA4(0);
    fn_1_1301C(0, 0);
}
void fn_1_12AD4(s16 flag, s16 sel);
void fn_1_12BA4(s16 arg0);
/* Shows the detail panel (group lbl_1_bss_158) for item row `row` (clamped to 0-9) of lbl_1_bss_15C: icon bank, name
 * bank, the five-digit value and the four-digit score of each of the ten minigames. With show 0 the group is only
 * hidden. */
void fn_1_1301C(s16 show, s16 row)
{
    s16 val;
    HUSPR_GROUPID grp;
    s16 i;
    MDBANK_ITEM_ROW *item;
    s16 d1000;
    s16 d100;
    s16 d10;
    s16 d1;
    s16 d10000;

    grp = lbl_1_bss_158;
    if (row <= 0) {
        row = 0;
    }
    if (row >= 9) {
        row = 9;
    }
    item = &lbl_1_bss_15C[row];
    HuSprGrpAttrSet(grp, 4);
    if (show == 0) {
        return;
    }
    val = item->iconNo;
    if (val <= 0) {
        val = 0;
    } else if (val >= 9) {
        val = 9;
    }
    HuSprBankSet(grp, 0, val % 9);
    HuSprAttrReset(grp, 0, 4);
    HuSprAttrReset(grp, 1, 4);
    val = item->nameNo;
    if (val == -1) {
        val = 14;
    } else if (val <= 0) {
        val = 0;
    } else if (val >= 11) {
        val = 11;
    }
    HuSprBankSet(grp, 2, val % 15);
    HuSprAttrReset(grp, 2, 4);
    val = item->value;
    if (val <= 0) {
        val = 0;
    } else if (val >= 10000) {
        val = 10000;
    }
    d10000 = val / 10000;
    val = val - d10000 * 10000;
    d1000 = val / 1000;
    val = val - d1000 * 1000;
    d100 = val / 100;
    val = val - d100 * 100;
    d10 = val / 10;
    val = val - d10 * 10;
    d1 = val % 10;
    HuSprBankSet(grp, 3, d10000 % 10);
    HuSprAttrReset(grp, 3, 4);
    HuSprBankSet(grp, 4, d1000 % 10);
    HuSprAttrReset(grp, 4, 4);
    HuSprBankSet(grp, 5, d100 % 10);
    HuSprAttrReset(grp, 5, 4);
    HuSprBankSet(grp, 6, d10 % 10);
    HuSprAttrReset(grp, 6, 4);
    HuSprBankSet(grp, 7, d1 % 10);
    HuSprAttrReset(grp, 7, 4);
    for (i = 0; i < 10; i++) {
        HuSprAttrReset(grp, i + 8, 4);
    }
    for (i = 0; i < 10; i++) {
        val = item->mgScore[i];
        if (val <= 0) {
            val = 0;
        } else if (val >= 9999) {
            val = 9999;
        }
        d1000 = val / 1000;
        val = val - d1000 * 1000;
        d100 = val / 100;
        val = val - d100 * 100;
        d10 = val / 10;
        val = val - d10 * 10;
        d1 = val % 10;
        HuSprBankSet(grp, i * 4 + 0x12, d1000 % 10);
        HuSprAttrReset(grp, i * 4 + 0x12, 4);
        HuSprBankSet(grp, i * 4 + 0x13, d100 % 10);
        HuSprAttrReset(grp, i * 4 + 0x13, 4);
        HuSprBankSet(grp, i * 4 + 0x14, d10 % 10);
        HuSprAttrReset(grp, i * 4 + 0x14, 4);
        HuSprBankSet(grp, i * 4 + 0x15, d1 % 10);
        HuSprAttrReset(grp, i * 4 + 0x15, 4);
    }
}
void fn_1_1BAF4(u32 messNum, s16 attrMode);
/* Item select step (called by fn_1_146BC). Counts lbl_1_bss_38 down; once it reaches 0 the d-pad moves the cursor
 * lbl_1_bss_3B (mask 0x8 back 5, 0x4 forward 5, 0x1 back 1, 0x2 forward 1, wrapping over 10 cells, SE 0x25 and the
 * timer set to 10). Pad mask 0x100 picks the cursor row: a row with nameNo -1 plays SE 0x29; otherwise the item
 * message 0x20007 is shown and SE 0x26 plays, the row's sprite group lbl_1_bss_15A is shown (member 0x50), and the
 * function waits for B (0x200) before SE 0x28 and fn_1_1301C(0, cursor) hide it again and message 0x20003 is set.
 * Every frame the sprite group is placed at the cursor cell of lbl_1_data_5398 with scale lbl_1_rodata_244. */
/* Item cursor (member 0x50 of group lbl_1_bss_15A): hidden when flag is 0, else shown on cell sel. */
void fn_1_12AD4(s16 flag, s16 sel)
{
    s16 grp = lbl_1_bss_15A;

    if (flag == 0) {
        HuSprAttrSet(grp, 0x50, 4);
    } else {
        HuSprAttrReset(grp, 0x50, 4);
        HuSprPosSet(grp, 0x50, lbl_1_data_5398[sel].x, lbl_1_data_5398[sel].y);
        HuSprScaleSet(grp, 0x50, lbl_1_rodata_244, lbl_1_rodata_244);
    }
}

void fn_1_13654(void)
{
    if (--lbl_1_bss_38 <= 0) {
        lbl_1_bss_38 = 0;
        if (HuPadDStkDown[0] & 0x8) {
            lbl_1_bss_3B -= 5;
            if (lbl_1_bss_3B <= -1) {
                lbl_1_bss_3B += 10;
            }
            lbl_1_bss_38 = 10;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & 0x4) {
            lbl_1_bss_3B += 5;
            if (lbl_1_bss_3B >= 10) {
                lbl_1_bss_3B -= 10;
            }
            lbl_1_bss_38 = 10;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & 0x1) {
            if (--lbl_1_bss_3B <= -1) {
                lbl_1_bss_3B += 10;
            }
            lbl_1_bss_38 = 10;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & 0x2) {
            if (++lbl_1_bss_3B >= 10) {
                lbl_1_bss_3B -= 10;
            }
            lbl_1_bss_38 = 10;
            HuAudFXPlay(0x25);
        } else if (HuPadBtnDown[0] & 0x100) {
            if (lbl_1_bss_15C[lbl_1_bss_3B].nameNo != -1) {
                fn_1_1BAF4(0x20007, 0);
                HuAudFXPlay(0x26);
                fn_1_12AD4(0, lbl_1_bss_3B);
                fn_1_12BA4(0);
                fn_1_1301C(1, lbl_1_bss_3B);
                do {
                    HuPrcVSleep();
                } while (!(HuPadBtnDown[0] & 0x200));
                HuAudFXPlay(0x28);
                fn_1_12BA4(1);
                fn_1_1301C(0, lbl_1_bss_3B);
                fn_1_12AD4(1, lbl_1_bss_3B);
                fn_1_1BAF4(0x20003, 0);
            } else {
                HuAudFXPlay(0x29);
            }
        }
    }
    fn_1_12AD4(1, lbl_1_bss_3B);
}
void fn_1_13AD0(void);
void fn_1_13DA0(s16 mode, s16 idx);
struct MdbankMesRow_s;
void fn_1_140E4(struct MdbankMesRow_s *row);
void fn_1_1416C(void);
s16 fn_1_146BC(s16 mode);
void fn_1_1576C(OMOBJ *obj);
/* As fn_1_CB70 for the second arrow group lbl_1_data_5DC6 (object lbl_1_bss_4C, SE 0x3FC). */
void fn_1_15A30(s16 side)
{
    OMOBJ *obj = (OMOBJ *)lbl_1_bss_4C;

    if (side == 0) {
        HuAudFXPlay(0x3FC);
        obj->work[0] = 5;
        HuSprBankSet(lbl_1_data_5DC6, 1, 1);
    }
    if (side == 1) {
        HuAudFXPlay(0x3FC);
        obj->work[1] = 5;
        HuSprBankSet(lbl_1_data_5DC6, 3, 3);
    }
}
void fn_1_15AD4(void);
void fn_1_15D30(void);
void fn_1_170D8(HUSPR_GROUPID grp, s16 base, s16 type, s32 value);
void fn_1_17458(s16 j, MDBANK_SPR_SLOT *slot);
void fn_1_1767C(s16 flag, s16 idx);
void fn_1_17B6C(s16 winNo, s16 col, s16 colShadow);
void fn_1_17BA8(s16 mode, MDBANK_SPR_SLOT *slot);
/* 0x15D30: shop screen setup. Fills row 7 of lbl_1_data_5584 with the unlocked extra items, creates the slot sprites
 * (group lbl_1_data_5DC4), the frame and arrow HUD (lbl_1_data_5DC6), the bank HUD (lbl_1_data_5DC8), three message
 * windows, and the lbl_1_bss_4C object, then shows row 0. */
void fn_1_15D30(void)
{
    s16 grp;
    HUSPRID spr;
    MDBANK_SPR_SLOT *slot;
    s16 n;
    s16 j;
    s16 i;
    HUWIN *win2;
    HUWIN *win1;
    HUWIN *win0;

    lbl_1_bss_48 = GwCommon.bankStar;
    lbl_1_bss_60 = 7;
    lbl_1_bss_50[0] = 6;
    lbl_1_bss_50[1] = 6;
    lbl_1_bss_50[2] = 6;
    lbl_1_bss_50[3] = 6;
    lbl_1_bss_50[4] = 6;
    lbl_1_bss_50[5] = 6;
    lbl_1_bss_50[6] = 6;
    lbl_1_bss_50[7] = 0;
    n = 0;
    if (GwCommon.unk487[0] == 0x3F || GWSaveFlagGet(0x35) != 0) {
        OSReport(lbl_1_data_5EA8, n, 3);
        memcpy(&lbl_1_data_5584[7][n], &lbl_1_data_5584[7][3], sizeof(MDBANK_SPR_SLOT));
        if (GWSaveFlagGet(0x35) == 0) {
            lbl_1_data_5584[7][n].unk0C = 0x35;
        }
        n++;
    }
    if (GwCommon.unk487[2] == 0x3F || GWSaveFlagGet(0x36) != 0) {
        OSReport(lbl_1_data_5EA8, n, 4);
        memcpy(&lbl_1_data_5584[7][n], &lbl_1_data_5584[7][4], sizeof(MDBANK_SPR_SLOT));
        if (GWSaveFlagGet(0x36) == 0) {
            lbl_1_data_5584[7][n].unk0C = 0x36;
        }
        n++;
    }
    if (GwCommon.unk487[1] == 3 || GWSaveFlagGet(0x37) != 0) {
        OSReport(lbl_1_data_5EA8, n, 5);
        memcpy(&lbl_1_data_5584[7][n], &lbl_1_data_5584[7][5], sizeof(MDBANK_SPR_SLOT));
        if (GWSaveFlagGet(0x37) == 0) {
            lbl_1_data_5584[7][n].unk0C = 0x37;
        }
        n++;
    }
    if (n != 0) {
        lbl_1_bss_60 = 8;
        lbl_1_bss_50[7] = n;
    }

    grp = lbl_1_data_5DC4 = HuSprGrpCreate(0x63);
    for (i = 0, n = 0; i < 8; i++) {
        for (j = 0; j < 6; j++) {
            slot = &lbl_1_data_5584[i][j];
            slot->memberA = -1;
            slot->memberB = -1;
            if (slot->animA != -1) {
                spr = HuSprCreate(lbl_1_bss_1EE0[slot->animA], 0x19C8, 0);
                HuSprGrpMemberSet(grp, n, spr);
                slot->memberA = n++;
            }
            if (slot->animB != -1) {
                spr = HuSprCreate(lbl_1_bss_1EE0[slot->animB], 0x19C8, 0);
                HuSprGrpMemberSet(grp, n, spr);
                slot->memberB = n++;
            } else {
                slot->memberB = slot->memberA;
            }
            slot->x = lbl_1_rodata_274;
            slot->y = lbl_1_rodata_274;
            slot->scale = lbl_1_rodata_8C;
            if (lbl_1_bss_50[i] == 6) {
                slot->x = lbl_1_data_5DD0[j][0];
                slot->y = lbl_1_data_5DD0[j][1];
                slot->scale = lbl_1_data_5DD0[j][2];
            }
            if (lbl_1_bss_50[i] == 1 && j <= 0) {
                slot->x = lbl_1_data_5DD0[j + 6][0];
                slot->y = lbl_1_data_5DD0[j + 6][1];
                slot->scale = lbl_1_data_5DD0[j + 6][2];
            }
            if (lbl_1_bss_50[i] == 2 && j <= 1) {
                slot->x = lbl_1_data_5DD0[j + 7][0];
                slot->y = lbl_1_data_5DD0[j + 7][1];
                slot->scale = lbl_1_data_5DD0[j + 7][2];
            }
            if (lbl_1_bss_50[i] == 3 && j <= 2) {
                slot->x = lbl_1_data_5DD0[j + 9][0];
                slot->y = lbl_1_data_5DD0[j + 9][1];
                slot->scale = lbl_1_data_5DD0[j + 9][2];
            }
            if (GWSaveFlagGet(slot->saveFlag) != 0) {
                slot->flag = 1;
            }
        }
    }

    grp = lbl_1_data_5DC6 = HuSprGrpCreate(0x40);
    spr = HuSprCreate(lbl_1_bss_1EE0[0x13], 0x1AF4, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xF], 0x1A90, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0x10], 0x1A90, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xF], 0x1A90, 2);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0x10], 0x1A90, 1);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0x12], 0x1A90, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xE], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 6, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 7, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 8, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 9, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 10, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 11, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 12, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 13, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 14, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 15, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xA], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 16, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0x11], 0x1A90, 0);
    HuSprGrpMemberSet(grp, 17, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xD], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 18, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xD], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 19, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xD], 0x1A2C, 0);
    HuSprGrpMemberSet(grp, 20, spr);
    for (i = 0; i < 6; i++) {
        spr = HuSprCreate(lbl_1_bss_1EE0[0xC], 0x19BE, 0);
        HuSprGrpMemberSet(grp, i * 4 + 0x15, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[0xC], 0x19BE, 0);
        HuSprGrpMemberSet(grp, i * 4 + 0x16, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[0xC], 0x19BE, 0);
        HuSprGrpMemberSet(grp, i * 4 + 0x17, spr);
        spr = HuSprCreate(lbl_1_bss_1EE0[0xC], 0x19BE, 0);
        HuSprGrpMemberSet(grp, i * 4 + 0x18, spr);
    }
    spr = HuSprCreate(lbl_1_bss_1EE0[0x47], 0x19C7, 0);
    HuSprGrpMemberSet(grp, 0x2D, spr);
    HuSprScaleSet(grp, 0, lbl_1_rodata_8C, lbl_1_rodata_8C);
    HuSprScaleSet(grp, 17, lbl_1_rodata_8C, lbl_1_rodata_8C);
    HuSprPosSet(grp, 1, lbl_1_rodata_278, lbl_1_rodata_58);
    HuSprPosSet(grp, 2, lbl_1_rodata_27C, lbl_1_rodata_58);
    HuSprPosSet(grp, 3, lbl_1_rodata_280, lbl_1_rodata_58);
    HuSprPosSet(grp, 4, lbl_1_rodata_284, lbl_1_rodata_58);
    HuSprPosSet(grp, 5, lbl_1_rodata_A0, lbl_1_rodata_288);
    HuSprPosSet(grp, 6, lbl_1_rodata_28C, lbl_1_rodata_288);
    HuSprPosSet(grp, 7, lbl_1_rodata_290, lbl_1_rodata_288);
    HuSprPosSet(grp, 8, lbl_1_rodata_294, lbl_1_rodata_288);
    HuSprPosSet(grp, 9, lbl_1_rodata_298, lbl_1_rodata_288);
    HuSprPosSet(grp, 10, lbl_1_rodata_29C, lbl_1_rodata_288);
    HuSprPosSet(grp, 11, lbl_1_rodata_2A0, lbl_1_rodata_288);
    HuSprPosSet(grp, 12, lbl_1_rodata_290, lbl_1_rodata_288);
    HuSprPosSet(grp, 13, lbl_1_rodata_294, lbl_1_rodata_288);
    HuSprPosSet(grp, 14, lbl_1_rodata_298, lbl_1_rodata_288);
    HuSprPosSet(grp, 15, lbl_1_rodata_29C, lbl_1_rodata_288);
    HuSprPosSet(grp, 16, lbl_1_rodata_2A0, lbl_1_rodata_288);
    HuSprScissorSet(grp, 7, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 8, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 9, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 10, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 11, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 12, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 13, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 14, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 15, 0, 0x32, 0x240, 0x28);
    HuSprScissorSet(grp, 16, 0, 0x32, 0x240, 0x28);
    HuSprPosSet(grp, 18, lbl_1_rodata_2A4, lbl_1_rodata_288);
    HuSprPosSet(grp, 19, lbl_1_rodata_2A8, lbl_1_rodata_288);
    HuSprPosSet(grp, 20, lbl_1_rodata_2AC, lbl_1_rodata_288);

    grp = lbl_1_data_5DC8 = HuSprGrpCreate(0x40);
    spr = HuSprCreate(lbl_1_bss_1EE0[0x14], 0x1964, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xE], 0x1900, 0);
    HuSprGrpMemberSet(grp, 1, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xB], 0x1900, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xB], 0x1900, 0);
    HuSprGrpMemberSet(grp, 3, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xB], 0x1900, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    spr = HuSprCreate(lbl_1_bss_1EE0[0xB], 0x1900, 0);
    HuSprGrpMemberSet(grp, 5, spr);
    HuSprPosSet(grp, 0, lbl_1_rodata_A0, lbl_1_rodata_58);
    HuSprPosSet(grp, 1, lbl_1_rodata_2B0, lbl_1_rodata_2B4);
    HuSprPosSet(grp, 2, lbl_1_rodata_2B8, lbl_1_rodata_2B4);
    HuSprPosSet(grp, 3, lbl_1_rodata_2BC, lbl_1_rodata_2B4);
    HuSprPosSet(grp, 4, lbl_1_rodata_2C0, lbl_1_rodata_2B4);
    HuSprPosSet(grp, 5, lbl_1_rodata_2C4, lbl_1_rodata_2B4);

    lbl_1_data_5DCA = HuWinExCreateFrame(lbl_1_rodata_264, lbl_1_rodata_268, 0x150, 0x20, -1, 0);
    lbl_1_data_5DCC = HuWinExCreateFrame(lbl_1_rodata_264, lbl_1_rodata_26C, 0x150, 0x80, -1, 0);
    lbl_1_data_5DCE = HuWinExCreateFrame(lbl_1_rodata_270, lbl_1_rodata_78, 0x150, 0x20, -1, 0);
    HuWinDispOff(lbl_1_data_5DCA);
    HuWinDispOff(lbl_1_data_5DCC);
    HuWinDispOff(lbl_1_data_5DCE);
    HuWinBGTPLvlSet(lbl_1_data_5DCA, lbl_1_rodata_8C);
    HuWinBGTPLvlSet(lbl_1_data_5DCC, lbl_1_rodata_8C);
    HuWinBGTPLvlSet(lbl_1_data_5DCE, lbl_1_rodata_8C);
    HuWinPriSet(lbl_1_data_5DCA, 0x12C);
    HuWinPriSet(lbl_1_data_5DCC, 0x12C);
    HuWinPriSet(lbl_1_data_5DCE, 0x12C);
    HuWinMesSpeedSet(lbl_1_data_5DCA, 0);
    HuWinMesSpeedSet(lbl_1_data_5DCC, 0);
    HuWinMesSpeedSet(lbl_1_data_5DCE, 0);
    win0 = &winData[lbl_1_data_5DCA];
    win0->mesRectX = 0;
    win0->mesRectY = 0;
    win1 = &winData[lbl_1_data_5DCC];
    win1->mesRectX = 0;
    win1->mesRectY = 0;
    win2 = &winData[lbl_1_data_5DCE];
    win2->mesRectX = 0;
    win2->mesRectY = 0;
    lbl_1_bss_4C = (s32)omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, fn_1_1576C);
    fn_1_1767C(0, 0);
    fn_1_17BA8(0, 0);
}
/* Creates the three shop message windows (lbl_1_data_5DCA, 5DCC, 5DCE) hidden, clear, priority 0x12C, instant text
 * and no message offset. Same block as the tail of fn_1_15D30. */
void fn_1_15AD4(void)
{
    HUWIN *win0;
    HUWIN *win1;
    HUWIN *win2;

    lbl_1_data_5DCA = HuWinExCreateFrame(lbl_1_rodata_264, lbl_1_rodata_268, 0x150, 0x20, -1, 0);
    lbl_1_data_5DCC = HuWinExCreateFrame(lbl_1_rodata_264, lbl_1_rodata_26C, 0x150, 0x80, -1, 0);
    lbl_1_data_5DCE = HuWinExCreateFrame(lbl_1_rodata_270, lbl_1_rodata_78, 0x150, 0x20, -1, 0);
    HuWinDispOff(lbl_1_data_5DCA);
    HuWinDispOff(lbl_1_data_5DCC);
    HuWinDispOff(lbl_1_data_5DCE);
    HuWinBGTPLvlSet(lbl_1_data_5DCA, lbl_1_rodata_8C);
    HuWinBGTPLvlSet(lbl_1_data_5DCC, lbl_1_rodata_8C);
    HuWinBGTPLvlSet(lbl_1_data_5DCE, lbl_1_rodata_8C);
    HuWinPriSet(lbl_1_data_5DCA, 0x12C);
    HuWinPriSet(lbl_1_data_5DCC, 0x12C);
    HuWinPriSet(lbl_1_data_5DCE, 0x12C);
    HuWinMesSpeedSet(lbl_1_data_5DCA, 0);
    HuWinMesSpeedSet(lbl_1_data_5DCC, 0);
    HuWinMesSpeedSet(lbl_1_data_5DCE, 0);
    win0 = &winData[lbl_1_data_5DCA];
    win0->mesRectX = 0;
    win0->mesRectY = 0;
    win1 = &winData[lbl_1_data_5DCC];
    win1->mesRectX = 0;
    win1->mesRectY = 0;
    win2 = &winData[lbl_1_data_5DCE];
    win2->mesRectX = 0;
    win2->mesRectY = 0;
}
/* Hides member 0x2D of group lbl_1_data_5DC6 (flag 0) or shows it at the slot's position and scale. */
void fn_1_18530(s16 flag, MDBANK_SPR_SLOT *slot)
{
    s16 grp = lbl_1_data_5DC6;

    if (flag == 0) {
        HuSprAttrSet(grp, 0x2D, 4);
    } else {
        HuSprAttrReset(grp, 0x2D, 4);
        HuSprPosSet(grp, 0x2D, slot->x, slot->y);
        HuSprScaleSet(grp, 0x2D, slot->scale, slot->scale);
    }
}
/* Buys slot: counts the price down on the HUD (lbl_1_data_5DC8) over 60 frames, marks the slot bought, slides the
 * remaining balance in under the bank total (members 12-16 of lbl_1_data_5DC6), then takes the price from the local
 * and saved bank totals (clamped to 0..99999), sets the slot's save flag and unlocks minigames 0x2E2 / 0x308 for
 * flags 7 / 8. */
void fn_1_185C8(MDBANK_SPR_SLOT *slot)
{
    s16 i;
    f32 y;

    HuAudFXPlay(0x3F8);
    for (i = 0; i <= 60; i++) {
        HuPrcVSleep();
        fn_1_170D8(lbl_1_data_5DC8, 2, 4, fn_1_19D8C((f32)slot->value, lbl_1_rodata_8C, (f32)i, lbl_1_rodata_64));
    }
    slot->flag = 1;
    fn_1_170D8(lbl_1_data_5DC6, 7, 5, lbl_1_bss_48);
    fn_1_170D8(lbl_1_data_5DC6, 12, 5, lbl_1_bss_48 - slot->value);
    HuPrcSleep(60);
    HuSprPosSet(lbl_1_data_5DC6, 12, lbl_1_rodata_290, lbl_1_rodata_9C);
    HuSprPosSet(lbl_1_data_5DC6, 13, lbl_1_rodata_294, lbl_1_rodata_9C);
    HuSprPosSet(lbl_1_data_5DC6, 14, lbl_1_rodata_298, lbl_1_rodata_9C);
    HuSprPosSet(lbl_1_data_5DC6, 15, lbl_1_rodata_29C, lbl_1_rodata_9C);
    HuSprPosSet(lbl_1_data_5DC6, 16, lbl_1_rodata_2A0, lbl_1_rodata_9C);
    HuSprAttrReset(lbl_1_data_5DC6, 12, 4);
    HuSprAttrReset(lbl_1_data_5DC6, 13, 4);
    HuSprAttrReset(lbl_1_data_5DC6, 14, 4);
    HuSprAttrReset(lbl_1_data_5DC6, 15, 4);
    HuSprAttrReset(lbl_1_data_5DC6, 16, 4);
    for (i = 0; i <= 10; i++) {
        HuPrcVSleep();
        y = fn_1_1A070(lbl_1_rodata_9C, lbl_1_rodata_288, (f32)i, lbl_1_rodata_BC);
        HuSprPosSet(lbl_1_data_5DC6, 12, lbl_1_rodata_290, y);
        HuSprPosSet(lbl_1_data_5DC6, 13, lbl_1_rodata_294, y);
        HuSprPosSet(lbl_1_data_5DC6, 14, lbl_1_rodata_298, y);
        HuSprPosSet(lbl_1_data_5DC6, 15, lbl_1_rodata_29C, y);
        HuSprPosSet(lbl_1_data_5DC6, 16, lbl_1_rodata_2A0, y);
        y = fn_1_1A070(lbl_1_rodata_288, lbl_1_rodata_1A8, (f32)i, lbl_1_rodata_BC);
        HuSprPosSet(lbl_1_data_5DC6, 7, lbl_1_rodata_290, y);
        HuSprPosSet(lbl_1_data_5DC6, 8, lbl_1_rodata_294, y);
        HuSprPosSet(lbl_1_data_5DC6, 9, lbl_1_rodata_298, y);
        HuSprPosSet(lbl_1_data_5DC6, 10, lbl_1_rodata_29C, y);
        HuSprPosSet(lbl_1_data_5DC6, 11, lbl_1_rodata_2A0, y);
    }
    lbl_1_bss_48 -= slot->value;
    fn_1_170D8(lbl_1_data_5DC6, 7, 5, lbl_1_bss_48);
    fn_1_170D8(lbl_1_data_5DC6, 12, 5, lbl_1_bss_48);
    HuSprPosSet(lbl_1_data_5DC6, 7, lbl_1_rodata_290, lbl_1_rodata_288);
    HuSprPosSet(lbl_1_data_5DC6, 8, lbl_1_rodata_294, lbl_1_rodata_288);
    HuSprPosSet(lbl_1_data_5DC6, 9, lbl_1_rodata_298, lbl_1_rodata_288);
    HuSprPosSet(lbl_1_data_5DC6, 10, lbl_1_rodata_29C, lbl_1_rodata_288);
    HuSprPosSet(lbl_1_data_5DC6, 11, lbl_1_rodata_2A0, lbl_1_rodata_288);
    HuSprAttrSet(lbl_1_data_5DC6, 12, 4);
    HuSprAttrSet(lbl_1_data_5DC6, 13, 4);
    HuSprAttrSet(lbl_1_data_5DC6, 14, 4);
    HuSprAttrSet(lbl_1_data_5DC6, 15, 4);
    HuSprAttrSet(lbl_1_data_5DC6, 16, 4);
    GWSaveFlagSet(slot->saveFlag);
    GwCommon.bankStar = GwCommon.bankStar - slot->value;
    if (GwCommon.bankStar <= 0) {
        GwCommon.bankStar = 0;
    }
    if (GwCommon.bankStar >= 99999) {
        GwCommon.bankStar = 99999;
    }
    OSReport(lbl_1_data_4B84);
    OSReport(lbl_1_data_5EC8, slot->saveFlag);
    OSReport(lbl_1_data_5EE9, GwCommon.bankStar);
    OSReport(lbl_1_data_5F0A, lbl_1_bss_48);
    OSReport(lbl_1_data_4B84);
    if (slot->saveFlag == 7) {
        GWMgUnlockSet(0x2E2);
    }
    if (slot->saveFlag == 8) {
        GWMgUnlockSet(0x308);
    }
}
void fn_1_185C8(MDBANK_SPR_SLOT *slot);
void fn_1_1BE68(void);
s16 fn_1_1BF14(s16 flag, s16 dflt);
void fn_1_1C1E0(s16 win, u32 mess, s16 insert);
void fn_1_18D68(MDBANK_SPR_SLOT *slot);
/* Buy step for slot: opens the detail view, then either says it is owned, says the bank is short, or asks and on
 * yes buys it (fn_1_185C8) and shows the bought messages; closes the view. */
void fn_1_18D68(MDBANK_SPR_SLOT *slot)
{
    fn_1_17BA8(1, slot);
    HuPrcSleep(15);
    if (slot->flag == 1) {
        fn_1_1C1E0(1, slot->nameMess, 0);
        fn_1_1BFDC(1, 0x25002D, 1, 0);
        fn_1_1BE68();
    } else if ((s32)(lbl_1_bss_48 - slot->value) < 0) {
        HuAudFXPlay(0x3F9);
        fn_1_1BFDC(1, 0x25002F, 1, 0);
        fn_1_1BE68();
    } else {
        fn_1_1BFDC(1, 0x25002E, 1, 0);
        if (fn_1_1BF14(1, 1) == 0) {
            fn_1_185C8(slot);
            fn_1_17BA8(2, slot);
            HuAudFXPlay(0x3F7);
            fn_1_1C1E0(1, slot->nameMess, 0);
            fn_1_1BFDC(1, 0x250032, 1, 0);
            fn_1_1BE68();
            fn_1_1BFDC(1, slot->descMess, 1, 0);
            fn_1_1BE68();
        }
    }
    fn_1_17BA8(0, slot);
}
s16 fn_1_18EC0(void);
/* Announces the extra items of row 7 that were just unlocked (unk0C holds their save flag, set by fn_1_15D30): for each
 * of the three slots, shows the slot, its name and message 0x250031, then hides it, sets the save flag and clears
 * unk0C. */
s32 fn_1_18F1C(void) // MATCH HACK
{
    if (lbl_1_data_5584[7][0].unk0C != 0) {
        fn_1_17BA8(1, &lbl_1_data_5584[7][0]);
        fn_1_1C1E0(1, lbl_1_data_5584[7][0].nameMess, 0);
        fn_1_1BFDC(1, 0x250031, 1, 0);
        fn_1_1BE68();
        fn_1_17BA8(0, &lbl_1_data_5584[7][0]);
        fn_1_1BE68();
        GWSaveFlagSet(lbl_1_data_5584[7][0].unk0C);
        lbl_1_data_5584[7][0].unk0C = 0;
        HuPrcSleep(15);
    }
    if (lbl_1_data_5584[7][1].unk0C != 0) {
        fn_1_17BA8(1, &lbl_1_data_5584[7][1]);
        fn_1_1C1E0(1, lbl_1_data_5584[7][1].nameMess, 0);
        fn_1_1BFDC(1, 0x250031, 1, 0);
        fn_1_1BE68();
        fn_1_17BA8(0, &lbl_1_data_5584[7][1]);
        GWSaveFlagSet(lbl_1_data_5584[7][1].unk0C);
        lbl_1_data_5584[7][1].unk0C = 0;
        HuPrcSleep(15);
    }
    if (lbl_1_data_5584[7][2].unk0C != 0) {
        fn_1_17BA8(1, &lbl_1_data_5584[7][2]);
        fn_1_1C1E0(1, lbl_1_data_5584[7][2].nameMess, 0);
        fn_1_1BFDC(1, 0x250031, 1, 0);
        fn_1_1BE68();
        fn_1_17BA8(0, &lbl_1_data_5584[7][2]);
        GWSaveFlagSet(lbl_1_data_5584[7][2].unk0C);
        lbl_1_data_5584[7][2].unk0C = 0;
        HuPrcSleep(15);
    }
}
s16 fn_1_19104(void);
f32 fn_1_19CA8(f32 p0, f32 p1, f32 p2, f32 t);
f32 fn_1_19D04(f32 cur, f32 target, s16 frames);
f32 fn_1_19D8C(f32 from, f32 to, f32 value, f32 range);
f32 fn_1_19DD0(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_19EB8(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_19F94(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_1A070(f32 start, f32 end, f32 time, f32 duration);

void fn_1_1A168(s16 *list, s16 num);
void fn_1_1A168(s16 *list, s16 num);
void fn_1_1A264(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration);
void fn_1_1A558(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration);
void fn_1_1A924(HU3D_MODELID model, f32 rotY);
void fn_1_1AA68(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY);
void fn_1_1AE88(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY);
void fn_1_1B390(s16 index);
void fn_1_1B3F8(s16 index);
void fn_1_1B460(s16 index);

s16 fn_1_1B4E8(s16 index, s16 attr, s16 dflt);

void fn_1_1B598(s16 index, u32 messNum, s16 speed, s16 flag);
void fn_1_1B664(s16 index, u32 messNum, s16 insertMesNo);
void fn_1_1B6CC(s16 mode, s16 pad);
void fn_1_1B85C(s16 prio);
void fn_1_1B8C0(s16 index, s16 x, s16 y, s16 w, s16 h);
void fn_1_1B93C(s16 prio);
void fn_1_1BAF4(u32 messNum, s16 attrMode);
void fn_1_1BBCC(void);
void fn_1_1BC60(s16 win);
void fn_1_1BDA0(void);
void fn_1_1BE68(void);
s16 fn_1_1BF14(s16 flag, s16 dflt);
void fn_1_1BFDC(s16 idx, u32 messNum, s16 mesSpeed, s16 attrMode);
void fn_1_1C1E0(s16 win, u32 mess, s16 insert);

/* REL entry: run the constructors, set up the bank, return 0. Same as the shared REL/executor.c. */
int _prolog(void)
{
    const MDBANK_VOID_FUNC *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

/* REL exit: run the destructors. */
void _epilog(void)
{
    const MDBANK_VOID_FUNC *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}


/* Copies the save-flag gated rows of lbl_1_data_4944 and lbl_1_data_49B0 into lbl_1_bss_E0 and lbl_1_bss_68: row 0 always,
 * rows 1-4 when flag 10 is set, rows 5-8 when flag 11 is set, rows 9-25 when flag 12 is set (rows 19 and 20 also need
 * flags 1 and 2). Then zeroes the next slot, clears lbl_1_bss_40, _42 and _44, and stores the count in lbl_1_bss_46. */
void fn_1_13AD0(void)
{
    s16 i;
    s16 n;

    n = 0;
    i = 0;
    lbl_1_bss_E0[n] = lbl_1_data_4944[0];
    lbl_1_bss_68[n] = lbl_1_data_49B0[0];
    n++;
    if (GWSaveFlagGet(10)) {
        for (i = 1; i <= 4; i++) {
            lbl_1_bss_E0[n] = lbl_1_data_4944[i];
            lbl_1_bss_68[n] = lbl_1_data_49B0[i];
            n++;
        }
    }
    if (GWSaveFlagGet(11)) {
        for (i = 5; i <= 8; i++) {
            lbl_1_bss_E0[n] = lbl_1_data_4944[i];
            lbl_1_bss_68[n] = lbl_1_data_49B0[i];
            n++;
        }
    }
    if (GWSaveFlagGet(12)) {
        for (i = 9; i <= 25; i++) {
            if (i == 19 && !GWSaveFlagGet(1)) {
                continue;
            }
            if (i == 20 && !GWSaveFlagGet(2)) {
                continue;
            }
            lbl_1_bss_E0[n] = lbl_1_data_4944[i];
            lbl_1_bss_68[n] = lbl_1_data_49B0[i];
            n++;
        }
    }
    lbl_1_bss_E0[n] = 0;
    lbl_1_bss_68[n] = 0;
    lbl_1_bss_40 = 0;
    lbl_1_bss_42 = 0;
    lbl_1_bss_44 = 0;
    lbl_1_bss_46 = n;
}

/* Four HUD group positions (x, y, z) copied from lbl_1_rodata_1C8: row 3 is the start of the move, rows 0-2 are targets. */
typedef struct MdbankVecTable_s {
    /* 0x0 */ s32 raw[12];
} MdbankVecTable;

/* HUD group move (called by fn_1_146BC, fn_1_14E4C and fn_1_152EC). Mode 0 shows window idx and sprite group
 * lbl_1_data_51FC (members 3-8 on), sets the group to row 3 and eases it to row idx over 21 frames (x with fn_1_19DD0,
 * y and z with fn_1_1A070), then sets attr 4. Mode 1 resets member 0 (and 1, 2 when flag is set), sets the group to
 * row idx and eases it back to row 3 (x with fn_1_1A070, y and z with fn_1_19DD0). The group position is (x, y) and the
 * scale is z. */
void fn_1_D1D8(s16 mode, s16 idx, s16 flag)
{
    MdbankVecTable tbl;
    HUSPR_GROUPID grp;
    s16 win;
    s16 n;
    f32 pos[3];

    grp = lbl_1_data_51FC;
    tbl = *(MdbankVecTable *)lbl_1_rodata_1C8;
    if (mode == 0) {
        win = lbl_1_data_51FE;
        HuWinDispOff(win);
        HuWinAttrSet(win, 0x801);
        HuSprAttrSet(grp, 3, 4);
        HuSprAttrSet(grp, 4, 4);
        HuSprAttrSet(grp, 5, 4);
        HuSprAttrSet(grp, 6, 4);
        HuSprAttrSet(grp, 7, 4);
        HuSprAttrSet(grp, 8, 4);
        HuSprGrpPosSet(grp, ((HuVecF *)tbl.raw)[3].x, ((HuVecF *)tbl.raw)[3].y);
        HuSprGrpScaleSet(grp, ((HuVecF *)tbl.raw)[3].z, ((HuVecF *)tbl.raw)[3].z);
        HuAudFXPlay(0x3fb);
        for (n = 0; n <= 20; n++) {
            HuPrcVSleep();
            pos[0] = fn_1_19DD0(((HuVecF *)tbl.raw)[3].x, ((HuVecF *)tbl.raw)[idx].x, (f32)n, lbl_1_rodata_164);
            pos[1] = fn_1_1A070(((HuVecF *)tbl.raw)[3].y, ((HuVecF *)tbl.raw)[idx].y, (f32)n, lbl_1_rodata_164);
            pos[2] = fn_1_1A070(((HuVecF *)tbl.raw)[3].z, ((HuVecF *)tbl.raw)[idx].z, (f32)n, lbl_1_rodata_164);
            HuSprGrpPosSet(grp, pos[0], pos[1]);
            HuSprGrpScaleSet(grp, pos[2], pos[2]);
        }
        HuSprGrpAttrSet(grp, 4);
    } else {
        HuSprAttrReset(grp, 0, 4);
        if (flag != 0) {
            HuSprAttrReset(grp, 1, 4);
            HuSprAttrReset(grp, 2, 4);
        }
        HuSprGrpPosSet(grp, ((HuVecF *)tbl.raw)[idx].x, ((HuVecF *)tbl.raw)[idx].y);
        HuSprGrpScaleSet(grp, ((HuVecF *)tbl.raw)[idx].z, ((HuVecF *)tbl.raw)[idx].z);
        HuAudFXPlay(0x3fa);
        for (n = 0; n <= 20; n++) {
            HuPrcVSleep();
            pos[0] = fn_1_1A070(((HuVecF *)tbl.raw)[idx].x, ((HuVecF *)tbl.raw)[3].x, (f32)n, lbl_1_rodata_164);
            pos[1] = fn_1_19DD0(((HuVecF *)tbl.raw)[idx].y, ((HuVecF *)tbl.raw)[3].y, (f32)n, lbl_1_rodata_164);
            pos[2] = fn_1_19DD0(((HuVecF *)tbl.raw)[idx].z, ((HuVecF *)tbl.raw)[3].z, (f32)n, lbl_1_rodata_164);
            HuSprGrpPosSet(grp, pos[0], pos[1]);
            HuSprGrpScaleSet(grp, pos[2], pos[2]);
        }
    }
}

/* One message row of the table that lbl_1_bss_64 points to (16-byte rows, read by fn_1_13DA0). */
typedef struct MdbankMesRow_s {
    /* 0x0 */ s16 head; /* -1 ends the list */
    /* 0x2 */ u8 unk2[0x6];
    /* 0x8 */ u32 messNum;
    /* 0xC */ s32 sndNo; /* SE number (head other than 0) or stream number (head 0), read by fn_1_1416C */
} MdbankMesRow;

/* Plays the sound of a message row: fades the streams out, then after 20 frames plays stream sndNo (head 0) or SE
 * sndNo (other heads) and waits 20 more frames. Nothing for the end row (head -1). */
void fn_1_140E4(MdbankMesRow *row)
{
    if (row->head != -1) {
        HuAudSStreamAllFadeOut(150);
        HuAudStreamFadeOut(10);
        if (row->head == 0) {
            HuPrcSleep(20);
            HuAudSStreamPlay(row->sndNo);
            HuPrcSleep(20);
        } else {
            HuPrcSleep(20);
            HuAudFXPlay(row->sndNo);
            HuPrcSleep(20);
        }
    }
}

/* Window message step for the bank (called by fn_1_152EC). Hides all 14 window frames of lbl_1_bss_11F2. When mode is not 0,
 * points lbl_1_bss_64 at row idx of lbl_1_bss_E0, fills the frames from the message rows (even rows in column 0 at
 * lbl_1_rodata_24C, odd rows in column 1 at lbl_1_rodata_250, both at y = row * 28 + 113) until a row head of -1, then
 * shows window lbl_1_data_51FE with the message from lbl_1_bss_68[idx]. Stores the row count in lbl_1_bss_42. */
void fn_1_13DA0(s16 mode, s16 idx)
{
    s16 i;
    s16 j;
    s16 m;

    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            HuWinDispOff(lbl_1_bss_11F2[i][j]);
        }
    }
    if (mode != 0) {
        lbl_1_bss_64 = lbl_1_bss_E0[idx];
        i = j = 0;
        for (m = 0; m < 14; m++) {
            if (((MdbankMesRow *)lbl_1_bss_64)[m].head == -1) {
                break;
            }
            i = m / 2;
            j = m % 2;
            if (j == 0) {
                HuWinPosSet(lbl_1_bss_11F2[i][0], lbl_1_rodata_24C, (f32)(i * 0x1C + 0x71));
                HuWinDispOn(lbl_1_bss_11F2[i][0]);
                HuWinMesSet(lbl_1_bss_11F2[i][0], ((MdbankMesRow *)lbl_1_bss_64)[m].messNum);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][0], 0);
            } else if (j == 1) {
                HuWinPosSet(lbl_1_bss_11F2[i][1], lbl_1_rodata_250, (f32)(i * 0x1C + 0x71));
                HuWinDispOn(lbl_1_bss_11F2[i][1]);
                HuWinMesSet(lbl_1_bss_11F2[i][1], ((MdbankMesRow *)lbl_1_bss_64)[m].messNum);
                HuWinMesSpeedSet(lbl_1_bss_11F2[i][1], 0);
            }
        }
        fn_1_CC98(1, lbl_1_bss_68[idx]);
        lbl_1_bss_40 = 0;
        lbl_1_bss_42 = m;
    }
}

/* Bank list step (called by fn_1_152EC). Once lbl_1_bss_38 counts down to 0: the d-pad moves the cursor lbl_1_bss_40
 * (mask 0x8 back 2, 0x4 forward 2, 0x1 back 1, 0x2 forward 1; SE 0x25 when it moves; clamped to 0 or lbl_1_bss_42 - 1)
 * and sets lbl_1_bss_38 to 10. A (PAD_BUTTON_A) plays the row under the cursor: head 0 plays stream sndNo, another head plays
 * SE sndNo, after fading the streams out. Either way sprite member 8 of group lbl_1_data_51FC is placed at the cursor cell
 * (two columns 260 apart, rows 28 apart, from y -122 at row 0). */
/* Sound test cursor (member 8 of group lbl_1_data_51FC): hidden when flag is 0, else placed on list entry idx (two
 * columns, 28 px rows). */
static inline void fn_1_1416C_CursorDisp(s16 flag, s16 idx)
{
    HuVecF pos;
    HUSPR_GROUPID grp = lbl_1_data_51FC;
    s16 row;
    s16 col;

    if (flag == 0) {
        HuSprAttrSet(grp, 8, 4);
    } else {
        HuSprAttrReset(grp, 8, 4);
        row = idx / 2;
        col = idx % 2;
        pos.x = (f32)(col * 0x104 - 0x82);
        pos.y = (f32)((row + 2) * 0x1C - 0x7A);
        pos.z = 0.0f;
        HuSprPosSet(grp, 8, pos.x, pos.y);
    }
}

void fn_1_1416C(void)
{
    if (--lbl_1_bss_38 <= 0) {
        lbl_1_bss_38 = 0;
        if (HuPadDStkDown[0] & 0x8) {
            if (lbl_1_bss_40 > 0) {
                HuAudFXPlay(0x25);
            }
            lbl_1_bss_40 -= 2;
            if (lbl_1_bss_40 <= -1) {
                lbl_1_bss_40 = 0;
            }
            lbl_1_bss_38 = 10;
        } else if (HuPadDStkDown[0] & 0x4) {
            if (lbl_1_bss_40 < lbl_1_bss_42 - 1) {
                HuAudFXPlay(0x25);
            }
            lbl_1_bss_40 += 2;
            if (lbl_1_bss_40 >= lbl_1_bss_42) {
                lbl_1_bss_40 = lbl_1_bss_42 - 1;
            }
            lbl_1_bss_38 = 10;
        } else if (HuPadDStkDown[0] & 0x1) {
            if (lbl_1_bss_40 > 0) {
                HuAudFXPlay(0x25);
            }
            if (--lbl_1_bss_40 <= -1) {
                lbl_1_bss_40 = 0;
            }
            lbl_1_bss_38 = 10;
        } else if (HuPadDStkDown[0] & 0x2) {
            if (lbl_1_bss_40 < lbl_1_bss_42 - 1) {
                HuAudFXPlay(0x25);
            }
            if (++lbl_1_bss_40 >= lbl_1_bss_42) {
                lbl_1_bss_40 = lbl_1_bss_42 - 1;
            }
            lbl_1_bss_38 = 10;
        } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            fn_1_1416C_CursorDisp(0, lbl_1_bss_40);
            fn_1_140E4(&((MdbankMesRow *)lbl_1_bss_64)[lbl_1_bss_40]);
            fn_1_1416C_CursorDisp(1, lbl_1_bss_40);
        }
    }
    fn_1_1416C_CursorDisp(1, lbl_1_bss_40);
}

void fn_1_14E4C(s32 arg0);

/* Bank list menu step (called by fn_1_96A8 and fn_1_A6AC). Fades the streams out, shows the list through fn_1_D1D8 and
 * fn_1_13DA0, then loops once per frame: fn_1_1416C handles the cursor and playback. L (PAD_TRIGGER_L) moves the cursor
 * back and R (PAD_TRIGGER_R) forward, both wrapping over lbl_1_bss_46 rows, and each sets a work counter on the object in
 * lbl_1_bss_34 (work[0] for L, work[1] for R). Rows are not navigable when lbl_1_bss_46 is 1. B (PAD_BUTTON_B) leaves the
 * loop. The cursor (1-based) and row count are drawn as two-digit counters on sprite members 3-4 and 6-7 of group
 * lbl_1_data_51FC, with the separator on member 5; a counter below 10 hides its tens digit. Exit fades out, hides the
 * windows and rows, then plays BGM 0x4B. */
void fn_1_152EC(s16 mode)
{

    fn_1_13AD0();
    HuAudSStreamAllFadeOut(0x1F4);
    HuPrcVSleep(0x2D);
    if (lbl_1_bss_46 == 1) {
        fn_1_D1D8(1, 0, 0);
    } else {
        fn_1_D1D8(1, 0, 1);
    }
    fn_1_13DA0(1, 0);
    fn_1_1BAF4(0x2000D, 0);

    for (;;) {
        HuPrcVSleep();
        fn_1_1416C();
        if (lbl_1_bss_46 != 1 && (HuPadBtnDown[0] & PAD_TRIGGER_L)) {
            if (--lbl_1_bss_44 <= -1) {
                lbl_1_bss_44 += lbl_1_bss_46;
            }
            fn_1_CB70(0);
            fn_1_13DA0(1, lbl_1_bss_44);
        } else if (lbl_1_bss_46 != 1 && (HuPadBtnDown[0] & PAD_TRIGGER_R)) {
            if (++lbl_1_bss_44 >= lbl_1_bss_46) {
                lbl_1_bss_44 -= lbl_1_bss_46;
            }
            fn_1_CB70(1);
            fn_1_13DA0(1, lbl_1_bss_44);
        } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(0x28);
            break;
        }

        fn_1_D660(lbl_1_bss_44 + 1, lbl_1_bss_46);
    }

    fn_1_1BBCC();
    HuAudSStreamAllFadeOut(0x1F4);
    fn_1_13DA0(0, 0);
    fn_1_D1D8(0, 0, 1);
    HuPrcSleep(0xF);
    HuAudBGMPlay(0x4B);
    fn_1_1BAF4(0x20000, 0);
}

/* Plays the sound effect for index (table at lbl_1_rodata_10, copied to the stack). */
void fn_1_0(s16 index)
{
    s32 se[12] = { 0x201, 0x1E9, 0x249, 0x2A9, 0x279, 0x1A1, 0x291, 0x1B9, 0x261, 0x1D1, 0x219, 0x231 };

    HuAudFXPlay(se[index]);
}

/* Reads a data directory into main memory and waits for the read to finish. */
void fn_1_114(s32 dataNum)
{
    s16 stat = HuDataDirReadAsync(dataNum);

    while (!HuDataGetAsyncStat(stat)) {
        HuPrcVSleep();
    }
}

/* Reads a data directory, copies it from MRAM to ARAM, waits for the DMA and closes the directory. */
void fn_1_9C(s32 dataNum)
{
    s16 stat = HuDataDirReadAsync(dataNum);

    while (!HuDataGetAsyncStat(stat)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNum);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNum);
}

/* Empty callback. */
void fn_1_1228(void)
{
}

/* Copies a sprite group's position and scale into out and, when given, the priority of its first sprite. */
void fn_1_122C(s16 grpNo, MDBANK_SPRXFORM *out, s16 *prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[grpNo];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];

    out->x = grp->pos.x;
    out->y = grp->pos.y;
    out->scale = grp->scale.x;
    if (prio) {
        *prio = spr->prio;
    }
}

/* Clears the active flag of every link whose group and member match. */
void fn_1_1378(s16 grpNo, s16 memberNo)
{
    MDBANK_SPRLINK *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        if (link->active != 0 && link->grp == grpNo && link->member == memberNo) {
            link->active = 0;
        }
    }
}

/* Clears the active flag of every link. */
void fn_1_13F4(void)
{
    MDBANK_SPRLINK *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        link->active = 0;
    }
}

/* Keeps the bank in its sleep state: clears the flag, ends the process, then idles. */
void fn_1_160(void)
{
    CharMotionInitAsync(0);
    lbl_1_bss_2E = 1;
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}

/* Clears the flag, closes data directory 0xB10000 and starts the fn_1_160 process. */
void fn_1_190(void)
{
    lbl_1_bss_2E = 0;
    HuDataDirClose(0xB10000);
    HuPrcChildCreate(fn_1_160, 0x100, 0x4000, 0, (HUPROCESS *)lbl_1_bss_8);
}

/* Clears the flag and frees the character data. */
void fn_1_1E8(void)
{
    lbl_1_bss_2E = 0;
    CharDataClose(-1);
}

/* Waits until the flag is set. */
void fn_1_21C(void)
{
    do {
        HuPrcVSleep();
    } while (lbl_1_bss_2E == 0);
}

/* Creates the camera and the object that the bank camera work runs from. */
void fn_1_254(void)
{
    Hu3DCameraCreate(1);
    lbl_1_bss_28 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, NULL);
}

/* Sets lbl_1_bss_1D50[id] = 1 for each id in the list, while the list is not done. */
void fn_1_45BC(MDBANK_IDLIST *list)
{
    s16 i;

    if (list->done != 0 || list->count == 0) {
        return;
    }
    for (i = 0; i < list->count; i++) {
        lbl_1_bss_1D50[list->ids[i]] = 1;
    }
}

/* Places the four arrow sprites (members 0..3 of lbl_1_bss_1EC6[10]) around a centre. The centre is the group pos
 * of grpNo plus (offX, offY), or lbl_1_rodata_A8 when grpNo is HUSPR_GROUP_NONE. Bit i of mask sets lbl_1_bss_1DF4[i]
 * and resets its attr. */
void fn_1_1A14(u8 mask, s16 grpNo, f32 offX, f32 offY, f32 spanX, f32 spanY)
{
    MDBANK_SPRXFORM base;
    s16 i;

    base = *(MDBANK_SPRXFORM *)lbl_1_rodata_A8;
    if (grpNo != HUSPR_GROUP_NONE) {
        fn_1_122C(lbl_1_bss_1EC6[grpNo], &base, NULL);
    }

    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            lbl_1_bss_1DF4[i] = 1;
            HuSprAttrReset(lbl_1_bss_1EC6[10], i, 4);
            if (i == 0) {
                HuSprPosSet(lbl_1_bss_1EC6[10], 0, base.x + offX, (base.y + offY) - spanY);
            }
            if (i == 1) {
                HuSprPosSet(lbl_1_bss_1EC6[10], 1, base.x + offX, spanY + (base.y + offY));
            }
            if (i == 2) {
                HuSprPosSet(lbl_1_bss_1EC6[10], 2, (base.x + offX) - spanX, base.y + offY);
            }
            if (i == 3) {
                HuSprPosSet(lbl_1_bss_1EC6[10], 3, spanX + (base.x + offX), base.y + offY);
            }
        }
    }
}

/* Clears lbl_1_bss_1DF4[0..3] and sets attr 4 on members 0..3 of group lbl_1_bss_1EC6[10]. */
void fn_1_1C70(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DF4[i] = 0;
        HuSprAttrSet(lbl_1_bss_1EC6[10], i, 4);
    }
}

/* Resets the loop attr of the model parts of lbl_1_bss_10 and starts a motion shift on one part, chosen by mode:
 * 0 shifts part 3, 2 shifts part 2, 3 shifts part 4; other modes only reset the three parts. */
void fn_1_32D0(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (mode == 0) {
        Hu3DModelAttrReset(obj->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(obj->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(obj->mdlId[3], obj->mtnId[3], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 2) {
        Hu3DModelAttrReset(obj->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(obj->mdlId[4], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(obj->mdlId[2], obj->mtnId[2], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else if (mode == 3) {
        Hu3DModelAttrReset(obj->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(obj->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(obj->mdlId[4], obj->mtnId[4], lbl_1_rodata_8C, lbl_1_rodata_BC, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrReset(obj->mdlId[2], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(obj->mdlId[3], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrReset(obj->mdlId[4], HU3D_MOTATTR_LOOP);
    }
}

/* Creates the script object lbl_1_bss_1C and the objects lbl_1_bss_20 and lbl_1_bss_24; the last runs fn_1_2644. */
void fn_1_3220(void)
{
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, (OMOBJFUNC)fn_1_2644);
}

/* Object func setup: clears the four lbl_1_bss_1DF4 flags, sets the four lbl_1_bss_1DE4 scales and lbl_1_bss_1DE0
 * to lbl_1_rodata_98, resets lbl_1_bss_2C, then installs fn_1_2548 as obj's object function. */
void fn_1_2644(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DF4[i] = 0;
        lbl_1_bss_1DE4[i] = lbl_1_rodata_98;
    }
    lbl_1_bss_1DE0 = lbl_1_rodata_98;
    lbl_1_bss_2C = 0;
    obj->objFunc = (OMOBJFUNC)fn_1_2548;
}

/* Per frame: eases the four lbl_1_bss_1DE4 scales toward lbl_1_bss_1DE0 (fn_1_19D04), applies each to member i of
 * lbl_1_bss_1EC6[10], then advances the frame counter lbl_1_bss_2C, which wraps to 0 after 30. */
void fn_1_2548(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DE4[i] = fn_1_19D04(lbl_1_bss_1DE4[i], lbl_1_bss_1DE0, 5);
        HuSprScaleSet(lbl_1_bss_1EC6[10], i, lbl_1_bss_1DE4[i], lbl_1_bss_1DE4[i]);
    }
    if (++lbl_1_bss_2C > 30) {
        lbl_1_bss_2C = 0;
    }
}

/* Per frame: eases each lbl_1_bss_1DE4 scale slot toward lbl_1_bss_1DE0 over 5 frames (fn_1_19D04) and applies it
 * as the uniform scale of member i of lbl_1_bss_1EC6[10]. */
void fn_1_1EC8(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DE4[i] = fn_1_19D04(lbl_1_bss_1DE4[i], lbl_1_bss_1DE0, 5);
        HuSprScaleSet(lbl_1_bss_1EC6[10], i, lbl_1_bss_1DE4[i], lbl_1_bss_1DE4[i]);
    }
}

f32 fn_1_19D04(f32 cur, f32 target, s16 frames);

/* Per frame: each d-pad bit held (0x8, 0x4, 0x1, 0x2 of HuPadDStkDown[0]) sets its lbl_1_bss_1DE4 slot to
 * lbl_1_rodata_B4 * lbl_1_bss_1DE0 and plays SE 0x25 when that slot's lbl_1_bss_1DF4 flag is set. */
void fn_1_1CE0(void)
{
    if (HuPadDStkDown[0] & 0x8) {
        lbl_1_bss_1DE4[0] = lbl_1_rodata_B4 * lbl_1_bss_1DE0;
        if (lbl_1_bss_1DF4[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & 0x4) {
        lbl_1_bss_1DE4[1] = lbl_1_rodata_B4 * lbl_1_bss_1DE0;
        if (lbl_1_bss_1DF4[1] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & 0x1) {
        lbl_1_bss_1DE4[2] = lbl_1_rodata_B4 * lbl_1_bss_1DE0;
        if (lbl_1_bss_1DF4[2] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & 0x2) {
        lbl_1_bss_1DE4[3] = lbl_1_rodata_B4 * lbl_1_bss_1DE0;
        if (lbl_1_bss_1DF4[3] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

/* Five message numbers, one per list column (lbl_1_rodata_200). */
typedef struct MdbankColMes_s {
    /* 0x00 */ u32 mess[5];
} MDBANK_COLMES; /* size 0x14 */

/* List page step (run each frame by the list loop). Counts lbl_1_bss_38 down; once it reaches 0, d-pad up and
 * down scroll the list row lbl_1_bss_3B (0..count - 7) and L/R (0x40, 0x20) step the column lbl_1_bss_3A (wrapping
 * over 5), showing its title message and flashing its arrow. Then the scroll arrows are placed for the row position
 * and the seven visible rows are redrawn. */
void fn_1_E130(void)
{
    s16 max = lbl_1_bss_11C0[lbl_1_bss_39][lbl_1_bss_3A] - 7;
    MDBANK_COLMES colMes = *(MDBANK_COLMES *)lbl_1_rodata_200;

    if (max <= 0) {
        max = 0;
    }
    if (--lbl_1_bss_38 <= 0) {
        lbl_1_bss_38 = 0;
        if (HuPadDStkDown[0] & 0x8) {
            if (--lbl_1_bss_3B <= -1) {
                lbl_1_bss_3B = 0;
            }
            fn_1_1CE0();
            lbl_1_bss_38 = 10;
        } else if (HuPadDStkDown[0] & 0x4) {
            if (++lbl_1_bss_3B >= max) {
                lbl_1_bss_3B = max;
            }
            fn_1_1CE0();
            lbl_1_bss_38 = 10;
        } else if (HuPadBtnDown[0] & 0x40) {
            max = 0;
            lbl_1_bss_3B = 0;
            if (--lbl_1_bss_3A <= -1) {
                lbl_1_bss_3A += 5;
            }
            fn_1_CC98(1, colMes.mess[lbl_1_bss_3A]);
            fn_1_CB70(0);
            lbl_1_bss_38 = 10;
        } else if (HuPadBtnDown[0] & 0x20) {
            max = 0;
            lbl_1_bss_3B = 0;
            if (++lbl_1_bss_3A >= 5) {
                lbl_1_bss_3A -= 5;
            }
            fn_1_CC98(1, colMes.mess[lbl_1_bss_3A]);
            fn_1_CB70(1);
            lbl_1_bss_38 = 10;
        }
    }
    fn_1_1C70();
    if (max != 0) {
        if (lbl_1_bss_3B == 0) {
            fn_1_1A14(2, HUSPR_GROUP_NONE, 288.0f, 216.0f, 0.0f, 116.0f);
        } else if (lbl_1_bss_3B == max) {
            fn_1_1A14(1, HUSPR_GROUP_NONE, 288.0f, 216.0f, 0.0f, 116.0f);
        } else {
            fn_1_1A14(3, HUSPR_GROUP_NONE, 288.0f, 216.0f, 0.0f, 116.0f);
        }
    }
    fn_1_DF28(1, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
}

/* Deposit list step (as fn_1_E130 for the fixed 12-entry list): counts lbl_1_bss_38 down; once it reaches 0, d-pad
 * up and down scroll the row lbl_1_bss_3B (0..5). Then the scroll arrows are placed and the rows redrawn (fn_1_FC34). */
void fn_1_101E8(void)
{
    s16 max = 12 - 7;

    if (max <= 0) {
        max = 0;
    }
    if (--lbl_1_bss_38 <= 0) {
        lbl_1_bss_38 = 0;
        if (HuPadDStkDown[0] & 0x8) {
            if (--lbl_1_bss_3B <= -1) {
                lbl_1_bss_3B = 0;
            }
            fn_1_1CE0();
            lbl_1_bss_38 = 10;
        } else if (HuPadDStkDown[0] & 0x4) {
            if (++lbl_1_bss_3B >= max) {
                lbl_1_bss_3B = max;
            }
            fn_1_1CE0();
            lbl_1_bss_38 = 10;
        }
    }
    fn_1_1C70();
    if (max != 0) {
        if (lbl_1_bss_3B == 0) {
            fn_1_1A14(2, HUSPR_GROUP_NONE, 288.0f, 216.0f, 0.0f, 116.0f);
        } else if (lbl_1_bss_3B == max) {
            fn_1_1A14(1, HUSPR_GROUP_NONE, 288.0f, 216.0f, 0.0f, 116.0f);
        } else {
            fn_1_1A14(3, HUSPR_GROUP_NONE, 288.0f, 216.0f, 0.0f, 116.0f);
        }
    }
    fn_1_FC34(1, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
}

/* Page step for the bank list (fn_1_7FA4 sets it up). work[0] counts frames (100 once past 10). With no 0x08 or 0x04 held,
 * 0x01 or 0x02 steps the selection lbl_1_bss_1E8C[1] (wraps by 5) and sets work[1] to 1. The four row sprites of group
 * lbl_1_bss_1EC6[10] are reset and placed around lbl_1_rodata_A8 for the bits in 0x0C, with lbl_1_bss_1DF4 set. When work[1]
 * is 1, the held direction scales lbl_1_bss_1DE4 by lbl_1_rodata_B4 * lbl_1_bss_1DE0 and plays SE 0x25 when its flag is set. */
void fn_1_792C(OMOBJ *obj)
{
    s16 i;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (!(HuPadDStkDown[0] & 0x08) && !(HuPadDStkDown[0] & 0x04)) {
            if (HuPadDStkDown[0] & 0x01) {
                if (--lbl_1_bss_1E8C[1] <= -1) {
                    lbl_1_bss_1E8C[1] += 5;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & 0x02) {
                if ((s8)++lbl_1_bss_1E8C[1] >= 5) {
                    lbl_1_bss_1E8C[1] -= 5;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }

    fn_1_1A14(0x0C, HUSPR_GROUP_NONE, 288.0f, 200.0f, 254.0f, 0.0f);

    if (obj->work[1] == 1) {
        fn_1_1CE0();
    }
}

/* Same as fn_1_792C for the second HUD set: steps lbl_1_bss_1E8C[2] (wraps by 4). */
void fn_1_85D4(OMOBJ *obj)
{
    s16 i;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (!(HuPadDStkDown[0] & 0x08) && !(HuPadDStkDown[0] & 0x04)) {
            if (HuPadDStkDown[0] & 0x01) {
                if (--lbl_1_bss_1E8C[2] <= -1) {
                    lbl_1_bss_1E8C[2] += 4;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & 0x02) {
                if ((s8)++lbl_1_bss_1E8C[2] >= 4) {
                    lbl_1_bss_1E8C[2] -= 4;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }

    fn_1_1A14(0x0C, HUSPR_GROUP_NONE, 288.0f, 200.0f, 254.0f, 0.0f);

    if (obj->work[1] == 1) {
        fn_1_1CE0();
    }
}

/* Sets attr 4 on group lbl_1_bss_1EC6[index], then resets attr 4 on memberA and memberB when each is not -1. */
void fn_1_27D0(s16 index, s16 memberA, s16 memberB)
{
    HuSprGrpAttrSet(lbl_1_bss_1EC6[index], 4);
    if (memberA != -1) {
        HuSprAttrReset(lbl_1_bss_1EC6[index], memberA, 4);
    }
    if (memberB != -1) {
        HuSprAttrReset(lbl_1_bss_1EC6[index], memberB, 4);
    }
}

/* Applies xf (when not NULL) to group lbl_1_bss_1EC6[index]: position x, y and uniform scale. mode -1 leaves attr
 * alone, 0 sets attr 4 on the group, any other value resets it. */
void fn_1_26E4(s16 index, MDBANK_SPRXFORM *xf, s16 mode)
{
    if (xf) {
        HuSprGrpPosSet(lbl_1_bss_1EC6[index], xf->x, xf->y);
        HuSprGrpScaleSet(lbl_1_bss_1EC6[index], xf->scale, xf->scale);
    }
    if (mode != -1) {
        if (mode == 0) {
            HuSprGrpAttrSet(lbl_1_bss_1EC6[index], 4);
        } else {
            HuSprGrpAttrReset(lbl_1_bss_1EC6[index], 4);
        }
    }
}

/* Moves and scales group lbl_1_bss_1EC6[index] along a path by time out of dur. With end, the path is start to via
 * over the first half and via to end over the second; without end it is start to via over the whole duration.
 * The sampled x, y give the group position and z the uniform scale. */
void fn_1_2C08(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end)
{
    Vec v;

    if (!end) {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, via, sizeof(Vec));
        } else {
            v.x = fn_1_19DD0(start->x, via->x, time, dur);
            v.y = fn_1_19DD0(start->y, via->y, time, dur);
            v.z = fn_1_19DD0(start->z, via->z, time, dur);
        }
    } else {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, end, sizeof(Vec));
        } else if (time <= dur / 2) {
            v.x = fn_1_19DD0(start->x, via->x, time, dur / 2);
            v.y = fn_1_19DD0(start->y, via->y, time, dur / 2);
            v.z = fn_1_19DD0(start->z, via->z, time, dur / 2);
        } else {
            v.x = fn_1_19DD0(via->x, end->x, time - dur / 2, dur / 2);
            v.y = fn_1_19DD0(via->y, end->y, time - dur / 2, dur / 2);
            v.z = fn_1_19DD0(via->z, end->z, time - dur / 2, dur / 2);
        }
    }
    HuSprGrpPosSet(lbl_1_bss_1EC6[index], v.x, v.y);
    HuSprGrpScaleSet(lbl_1_bss_1EC6[index], v.z, v.z);
}

/* Group animator: plays the fn_1_2C08 path (data_4BE4[c] -> data_4BE4[d] -> data_4BE4[e], e == -1 for a single
 * segment) on sprite group index, timed from obj->work[0] (offset by work[2] * 5 when b). Copy of MDSEL fn_1_54C0. */
void fn_1_57E0(OMOBJ *obj, s16 index, s16 b, s16 c, s16 d, s16 e)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 base = 0;

    if (b) {
        dur = 20;
        base = obj->work[2];
    }
    if (e == -1) {
        fn_1_2C08(index, time - base * 5, dur, &lbl_1_data_4BE4[c], &lbl_1_data_4BE4[d], NULL);
    } else {
        fn_1_2C08(index, time - base * 5, dur, &lbl_1_data_4BE4[c], &lbl_1_data_4BE4[d],
                  &lbl_1_data_4BE4[e]);
    }
}

/* Sets the priority of every member of lbl_1_bss_1EC6[index]'s group. */
void fn_1_2B18(s16 index, s16 prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[lbl_1_bss_1EC6[index]];
    s16 i;

    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(lbl_1_bss_1EC6[index], i, prio);
    }
}

/* Panel animator for the three mode groups (sprite groups lbl_1_bss_1EC6[5..9]) and the group of the selected row
 * (lbl_1_bss_1E8C[1] + 5). On the first frame (work[0] 0) it plays the slide SE for mode 0/2 (0x2D) or 1/3 (0x2E),
 * sets member priorities and, for mode 0/2, resets the groups' attr 4. Each frame for mode 0/2 slides in and for 1/3
 * slides out through fn_1_57E0. work[0] counts frames; after 35 frames 1/3 hides the groups and it returns 1. */
s16 fn_1_756C(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 5; i++) {
            fn_1_2B18(i + 5, i * 10 + 0x50);
        }
        fn_1_2B18(lbl_1_bss_1E8C[1] + 5, 0x46);
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 5; i++) {
                fn_1_26E4(i + 5, NULL, 1);
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 5; i++) {
            fn_1_57E0(obj, i + 5, 0, 0, 1, i + 2);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 5; i++) {
            fn_1_57E0(obj, i + 5, 0, i + 2, 1, 0);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 5; i++) {
                fn_1_26E4(i + 5, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Panel animator for the second HUD set (sprite groups lbl_1_bss_1EC6[1..4], the group of the selected entry
 * lbl_1_bss_1E8C[2] + 1, and the colour group lbl_1_bss_1EC6[4]). On the first frame (work[0] 0) it plays the slide SE for
 * mode 0/2 (0x2D) or 1/3 (0x2E), sets member priorities (80 + i * 10 for the four groups, 70 for the selected one), sets
 * colour 0xFF or 0x80 by GWSaveFlagGet(6) and, for mode 0/2, resets attr 4 of the four groups. Each frame mode 0/2 slides
 * in and mode 1/3 slides out through fn_1_57E0. work[0] counts frames; after 35 frames 1/3 hides the groups and it returns 1. */
s16 fn_1_81C0(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            fn_1_2B18(i + 1, i * 10 + 0x50);
        }
        fn_1_2B18(lbl_1_bss_1E8C[2] + 1, 0x46);
        if (GWSaveFlagGet(6) == 0) {
            HuSprColorSet(lbl_1_bss_1EC6[4], 1, 0x80, 0x80, 0x80);
        } else {
            HuSprColorSet(lbl_1_bss_1EC6[4], 1, 0xff, 0xff, 0xff);
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 4; i++) {
                fn_1_26E4(i + 1, NULL, 1);
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 4; i++) {
            fn_1_57E0(obj, i + 1, 0, 0, 1, i + 7);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 4; i++) {
            fn_1_57E0(obj, i + 1, 0, i + 7, 1, 0);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_26E4(i + 1, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Deactivates the sprite links of lbl_1_bss_1EC6[index]'s member. */
void fn_1_2A34(s16 index, s16 member)
{
    s16 grp;
    MDBANK_SPRLINK *link;
    s16 i;

    grp = lbl_1_bss_1EC6[index];
    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        if (link->active != 0 && link->grp == grp && link->member == member) {
            link->active = 0;
        }
    }
}


/* Sets attr 4 on members 0 and 1 of group lbl_1_bss_1EC6[index + 11]; with flag set, resets attr 4 on member 1.
 * The second argument is not read. */
void fn_1_2498(s16 index, s32 unused, s8 flag)
{
    s16 i;

    i = index + 0xB;
    HuSprAttrSet(lbl_1_bss_1EC6[i], 0, 4);
    HuSprAttrSet(lbl_1_bss_1EC6[i], 1, 4);
    if (flag) {
        HuSprAttrReset(lbl_1_bss_1EC6[i], 1, 4);
    }
}

/* Resets the scale easing: clears the four lbl_1_bss_1DF4 flags, sets the four lbl_1_bss_1DE4 slots and
 * lbl_1_bss_1DE0 to lbl_1_rodata_98. */
void fn_1_1F8C(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DF4[i] = 0;
        lbl_1_bss_1DE4[i] = lbl_1_rodata_98;
    }
    lbl_1_bss_1DE0 = lbl_1_rodata_98;
}

/* Stores value in lbl_1_bss_1DE0 and in the four lbl_1_bss_1DE4 slots. */
void fn_1_1E78(f32 value)
{
    s16 i;

    lbl_1_bss_1DE0 = value;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_1DE4[i] = value;
    }
}

/* Four message numbers, one per fn_1_146BC mode (lbl_1_rodata_254). */
typedef struct MdbankModeMes_s {
    /* 0x00 */ u32 mess[4];
} MDBANK_MODEMES; /* size 0x10 */

/* Record/list screen loop for mode (0 item list, 1 deposit list, 2 item grid, 3 list column 1): sets the lists up,
 * then each frame shows the mode's title and help message and runs its step until B, then hides everything. */
s16 fn_1_146BC(s16 mode)
{
    s16 n = 3;
    MDBANK_MODEMES modeMes = *(MDBANK_MODEMES *)&lbl_1_rodata_254;

    fn_1_D1D8(1, 2, 0);
    fn_1_113E0(0);
    fn_1_10CA4(0, 0);
    fn_1_12BA4(0);
    fn_1_1301C(0, 0);
    switch (mode) {
    case 0:
        fn_1_113E0(1);
        break;
    case 1:
        fn_1_10CA4(1, 0);
        break;
    case 2:
        fn_1_12BA4(1);
        break;
    case 3:
        fn_1_10CA4(1, 1);
        break;
    }
    fn_1_1E78(1.0f);
    if (GWSaveFlagGet(6)) {
        n = 4;
    }
    for (;;) {
        HuPrcVSleep();
        switch (mode) {
        case 0:
            fn_1_1BAF4(0x20007, 0);
            break;
        case 1:
            fn_1_1BAF4(0x2000F, 0);
            break;
        case 2:
            fn_1_1BAF4(0x20003, 0);
            break;
        case 3:
            fn_1_1BAF4(0x2000F, 0);
            break;
        }
        fn_1_1BFDC(1, modeMes.mess[mode], 0, 0);
        if (HuPadBtnDown[0] & 0x200) {
            HuAudFXPlay(0x28);
            fn_1_1C70();
            break;
        }
        switch (mode) {
        case 0:
            break;
        case 1:
            fn_1_101E8();
            break;
        case 2:
            fn_1_13654();
            break;
        case 3:
            fn_1_101E8();
            break;
        }
    }
    fn_1_1BBCC();
    fn_1_113E0(0);
    fn_1_10CA4(0, 0);
    fn_1_12BA4(0);
    fn_1_1301C(0, 0);
    fn_1_D1D8(0, 2, 0);
    return mode;
}

/* Clears the active flag of every link (same as fn_1_13F4). */
void fn_1_2AD0(void)
{
    MDBANK_SPRLINK *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        link->active = 0;
    }
}

/* Sets the bank of member memberNo of group lbl_1_bss_1EC6[index]. */
void fn_1_2BBC(s16 index, s16 memberNo, s16 bank)
{
    HuSprBankSet(lbl_1_bss_1EC6[index], memberNo, bank);
}


/* Starts a script object callback: clears the done flag (fn_1_312C), zeroes the four work words, installs callback as
 * objFunc and waits (VSleep) until the first motion id is set. */
void fn_1_318C(OMOBJFUNC callback)
{
    OMOBJ *obj = lbl_1_bss_1C;

    fn_1_312C(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = callback;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

/* True once the script object's frame counter has reached ten. */
s16 fn_1_3154(void)
{
    OMOBJ *obj = lbl_1_bss_1C;

    if (obj->work[0] >= 10) {
        return TRUE;
    }
    return FALSE;
}

/* Bank deposit menu: mode 0 opens the page animator (fn_1_7FA4), mode 1 the second HUD set (fn_1_80F0). Then shows
 * the panel and the per-choice message until A (purchase flow through fn_1_14E4C), B (returns 0) or X (returns 2 when
 * the quit question fn_1_8E68 is answered no-quit... else restarts). */
s16 fn_1_976C(s16 mode)
{
    MDBANK_COLMES mes = *(MDBANK_COLMES *)lbl_1_rodata_118;
    s16 result;

    if (mode == 0) {
        fn_1_318C((OMOBJFUNC)fn_1_7FA4);
    } else if (mode == 1) {
        fn_1_318C((OMOBJFUNC)fn_1_80F0);
    }
    while (TRUE) {
        HuPrcVSleep();
        fn_1_318C((OMOBJFUNC)fn_1_7DD8);
        fn_1_1BAF4(0x20000, 0);
        fn_1_3918(2);
        fn_1_1BFDC(1, mes.mess[lbl_1_bss_1E8C[1]], 0, 0);
        while (TRUE) {
            HuPrcVSleep();
            fn_1_1BFDC(1, mes.mess[lbl_1_bss_1E8C[1]], 0, 0);
            if (!fn_1_3154()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                fn_1_1BBCC();
                HuAudFXPlay(0x26);
                fn_1_318C((OMOBJFUNC)fn_1_7F00);
                fn_1_318C((OMOBJFUNC)fn_1_8158);
                fn_1_14E4C(lbl_1_bss_1E8C[1]);
                fn_1_318C((OMOBJFUNC)fn_1_80F0);
                fn_1_318C((OMOBJFUNC)fn_1_7DD8);
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                result = 0;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        fn_1_1BBCC();
        fn_1_318C((OMOBJFUNC)fn_1_7F00);
        if (result == 2) {
            HuAudFXPlay(0x28);
            fn_1_3918(3);
            fn_1_1BFDC(1, 0x250006, 1, 0);
            if (fn_1_1BF14(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (result == 1) {
        fn_1_318C((OMOBJFUNC)fn_1_8028);
    } else if (result == 0) {
        fn_1_318C((OMOBJFUNC)fn_1_8028);
    }
    return result;
}

/* Four message numbers, one per withdraw choice (lbl_1_rodata_12C). */
typedef struct MdbankChoiceMes_s {
    /* 0x00 */ u32 mess[4];
} MDBANK_CHOICEMES; /* size 0x10 */

/* Bank withdraw menu, the counterpart of fn_1_976C: mode 0 opens fn_1_8C4C, mode 1 fn_1_8D98. A runs the choice
 * lbl_1_bss_1E8C[2] through fn_1_146BC (choice 3 is refused with SE 0x29 until save flag 6 is set), B returns 0,
 * X asks the quit question and returns 2 or restarts. */
s16 fn_1_9E7C(s16 mode)
{
    MDBANK_CHOICEMES mes = *(MDBANK_CHOICEMES *)lbl_1_rodata_12C;
    s16 result;

    if (mode == 0) {
        fn_1_318C((OMOBJFUNC)fn_1_8C4C);
    } else if (mode == 1) {
        fn_1_318C((OMOBJFUNC)fn_1_8D98);
    }
    while (TRUE) {
        HuPrcVSleep();
        fn_1_318C((OMOBJFUNC)fn_1_8A80);
        fn_1_1BAF4(0x20000, 0);
        fn_1_3918(2);
        fn_1_1BFDC(1, mes.mess[lbl_1_bss_1E8C[2]], 0, 0);
        while (TRUE) {
            HuPrcVSleep();
            fn_1_1BFDC(1, mes.mess[lbl_1_bss_1E8C[2]], 0, 0);
            if (!fn_1_3154()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (!GWSaveFlagGet(6) && lbl_1_bss_1E8C[2] == 3) {
                    HuAudFXPlay(0x29);
                    continue;
                }
                fn_1_1BBCC();
                HuAudFXPlay(0x26);
                fn_1_318C((OMOBJFUNC)fn_1_8BA8);
                fn_1_318C((OMOBJFUNC)fn_1_8E00);
                lbl_1_bss_1E8C[2] = (s8)fn_1_146BC(lbl_1_bss_1E8C[2]);
                fn_1_318C((OMOBJFUNC)fn_1_8D98);
                fn_1_318C((OMOBJFUNC)fn_1_8A80);
                fn_1_1BAF4(0x20000, 0);
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                result = 0;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        fn_1_1BBCC();
        fn_1_318C((OMOBJFUNC)fn_1_8BA8);
        if (result == 2) {
            HuAudFXPlay(0x28);
            fn_1_3918(3);
            fn_1_1BFDC(1, 0x250006, 1, 0);
            if (fn_1_1BF14(1, 1) != 0) {
                continue;
            }
        }
        break;
    }
    if (result == 1) {
        fn_1_318C((OMOBJFUNC)fn_1_8CD0);
    } else if (result == 0) {
        fn_1_318C((OMOBJFUNC)fn_1_8CD0);
    }
    return result;
}


/* Camera move object func: eases pos, up and target from their saved start to end values over 35 frames, then sets the camera. Frame count is work[0], duration is work[1]. */
void fn_1_B60(OMOBJ *obj)
{
    Vec pos;
    Vec up;
    Vec target;

    pos.x = fn_1_19DD0(lbl_1_bss_1E38[0], lbl_1_bss_1E2C[0], (f32)obj->work[0], (f32)obj->work[1]);
    pos.y = fn_1_19DD0(lbl_1_bss_1E38[1], lbl_1_bss_1E2C[1], (f32)obj->work[0], (f32)obj->work[1]);
    pos.z = fn_1_19DD0(lbl_1_bss_1E38[2], lbl_1_bss_1E2C[2], (f32)obj->work[0], (f32)obj->work[1]);
    up.x = fn_1_19DD0(lbl_1_bss_1E20[0], lbl_1_bss_1E14[0], (f32)obj->work[0], (f32)obj->work[1]);
    up.y = fn_1_19DD0(lbl_1_bss_1E20[1], lbl_1_bss_1E14[1], (f32)obj->work[0], (f32)obj->work[1]);
    up.z = fn_1_19DD0(lbl_1_bss_1E20[2], lbl_1_bss_1E14[2], (f32)obj->work[0], (f32)obj->work[1]);
    target.x = fn_1_19DD0(lbl_1_bss_1E08[0], lbl_1_bss_1DFC[0], (f32)obj->work[0], (f32)obj->work[1]);
    target.y = fn_1_19DD0(lbl_1_bss_1E08[1], lbl_1_bss_1DFC[1], (f32)obj->work[0], (f32)obj->work[1]);
    target.z = fn_1_19DD0(lbl_1_bss_1E08[2], lbl_1_bss_1DFC[2], (f32)obj->work[0], (f32)obj->work[1]);

    if (++obj->work[0] >= 35) {
        obj->objFunc = NULL;
        memcpy(&pos, lbl_1_bss_1E2C, sizeof(Vec));
        memcpy(&up, lbl_1_bss_1E14, sizeof(Vec));
        memcpy(&target, lbl_1_bss_1DFC, sizeof(Vec));
    }
    Hu3DCameraPosSetV(1, &pos, &up, &target);
}

/* Sets the sprite link for grpNo/member. */
void fn_1_12A0(s16 grpNo, s16 member, s16 src, f32 x, f32 y)
{
    MDBANK_SPRLINK *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        if (link->active != 0 && link->grp == grpNo && link->member == member) {
            break;
        }
    }
    if (i == 0x20) {
        for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
            if (link->active == 0) {
                break;
            }
        }
        if (i == 0x20) {
            return;
        }
    }
    link->active = 1;
    link->x = x;
    link->y = y;
    link->srcGrp = src;
    link->grp = grpNo;
    link->member = member;
}

/* Links member (or the group when -1) of group lbl_1_bss_1EC6[index] to group lbl_1_bss_1EC6[src] at offset (x, y)
 * (fn_1_12A0), then scales it by scale. */
void fn_1_2890(s16 index, s16 member, f32 x, f32 y, f32 scale, s16 src)
{
    fn_1_12A0(lbl_1_bss_1EC6[index], member, lbl_1_bss_1EC6[src], x, y);
    if (member == -1) {
        HuSprGrpScaleSet(lbl_1_bss_1EC6[index], scale, scale);
    } else {
        HuSprScaleSet(lbl_1_bss_1EC6[index], member, scale, scale);
    }
}

/* Creates the second light (white, from 0, 100, 100 toward -1, -1): infinite and static. */
void fn_1_1194(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(lbl_1_rodata_8C, lbl_1_rodata_90, lbl_1_rodata_90, lbl_1_rodata_8C, lbl_1_rodata_94, lbl_1_rodata_94, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Loads the bank HUD: 83 animations, 13 sprite groups, 27 sprites from lbl_1_data_159 (added to their groups at
 * the origin, scale lbl_1_rodata_98, z rot 0), sets all groups' attrs to 4, then creates the link object fn_1_1568. */
void fn_1_15BC(void)
{
    MDBANK_SPRITE_INIT *init = lbl_1_data_159;
    s16 i;

    for (i = 0; i < 0x53; i++) {
        lbl_1_bss_1EE0[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_0[i], 0x10000000, HEAP_DATA));
    }
    for (i = 0; i < 13; i++) {
        lbl_1_bss_1EC6[i] = HuSprGrpCreate(lbl_1_data_14C[i]);
    }
    for (i = 0; i < 27; i++, init++) {
        lbl_1_bss_1E90[i] = HuSprCreate(lbl_1_bss_1EE0[init->anim], init->prio, init->bank);
        HuSprGrpMemberSet(lbl_1_bss_1EC6[init->group], init->member, lbl_1_bss_1E90[i]);
        HuSprPosSet(lbl_1_bss_1EC6[init->group], init->member, lbl_1_rodata_8C, lbl_1_rodata_8C);
        HuSprScaleSet(lbl_1_bss_1EC6[init->group], init->member, lbl_1_rodata_98, lbl_1_rodata_98);
        HuSprZRotSet(lbl_1_bss_1EC6[init->group], init->member, lbl_1_rodata_8C);
    }
    for (i = 0; i < 13; i++) {
        HuSprGrpAttrSet(lbl_1_bss_1EC6[i], 4);
    }
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_8, 0x4000, 2, 2, -1, fn_1_1568);
}

/* Object func for the HUD fade: eases the group tint of lbl_1_bss_1EC6[0] from lbl_1_rodata_98 to 0 over 30 frames
 * (work[0] is the frame count); then clears the tint, sets attr 4 and drops objFunc. */
void fn_1_1858(OMOBJ *obj)
{
    f32 tint = fn_1_19DD0(lbl_1_rodata_98, lbl_1_rodata_8C, (f32)obj->work[0], lbl_1_rodata_9C);

    HuSprGrpTPLvlSet(lbl_1_bss_1EC6[0], tint);
    if (++obj->work[0] > 30) {
        HuSprGrpTPLvlSet(lbl_1_bss_1EC6[0], lbl_1_rodata_8C);
        HuSprGrpAttrSet(lbl_1_bss_1EC6[0], 4);
        obj->objFunc = NULL;
    }
}

/* Resets the HUD fade group (lbl_1_bss_1EC6[0]) and zeroes the work words of the bank object when lbl_1_bss_0 is 0.
 * mode 0 also installs fn_1_1858 as the object func. */
void fn_1_1940(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (lbl_1_bss_0 == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(lbl_1_bss_1EC6[0], lbl_1_rodata_A0, lbl_1_rodata_A4);
        HuSprGrpAttrReset(lbl_1_bss_1EC6[0], 4);
        HuSprBankSet(lbl_1_bss_1EC6[0], 0, 5);
        if (mode == 0) {
            obj->objFunc = fn_1_1858;
        }
    }
}

/* Intro step: waits 5 frames, moves the camera (pose 3) when lbl_1_bss_0 is 1, resets the HUD fade group, starts BGM
 * 0x4B and fades in. Returns 1. */
s16 fn_1_8F20(void)
{
    HuPrcSleep(5);
    if (lbl_1_bss_0 == 1) {
        fn_1_2A8(3);
    }
    fn_1_1940(1);
    HuAudBGMPlay(0x4B);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return 1;
}

/* Greeting step (skipped when lbl_1_bss_0 is 1): bank model reaction 1, message 0x250000, closes the window and starts
 * the HUD fade. Returns 1. */
s16 fn_1_9030(void)
{
    if (lbl_1_bss_0 == 1) {
        return 1;
    }
    fn_1_3918(1);
    fn_1_1BFDC(1, 0x250000, 1, 0);
    fn_1_1BE68();
    fn_1_1940(0);
    return 1;
}

/* Per frame: places every active sprite link at its source group's position plus the link offset (group or member
 * sprite), then runs fn_1_2010. */
void fn_1_143C(void)
{
    MDBANK_SPRLINK *link;
    MDBANK_SPRXFORM xf;
    f32 x;
    f32 y;
    s16 i;

    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        if (link->active == 0) {
            continue;
        }
        fn_1_122C(link->srcGrp, &xf, NULL);
        x = xf.x + link->x;
        y = xf.y + link->y;
        if (link->member == -1) {
            HuSprGrpPosSet(link->grp, x, y);
        } else {
            HuSprPosSet(link->grp, link->member, x, y);
        }
    }
    fn_1_2010();
}

/* Clears the active flag of every link, then installs the sprite-link object function fn_1_143C. */
void fn_1_1568(OMOBJ *obj)
{
    MDBANK_SPRLINK *link;
    s16 i;

    for (i = 0, link = lbl_1_bss_202C; i < 0x20; i++, link++) {
        link->active = 0;
    }
    obj->objFunc = (OMOBJFUNC)fn_1_143C;
}

/* MC teardown: kills the listener, the context and closes MC when the mode bits are 1 and a context exists. */
void fn_1_4764(void)
{
    if ((u8)(*((u8 *)&GwCommon + 0x6) & 3) == 1) {
        if (lbl_1_bss_1DD0 != -1) {
            HuMCListenerKill();
            HuMCContextKill(lbl_1_bss_1DD0);
            HuMCClose();
        }
    }
}

/* Same as fn_1_4764. */
void fn_1_4834(void)
{
    if ((u8)(*((u8 *)&GwCommon + 0x6) & 3) == 1) {
        if (lbl_1_bss_1DD0 != -1) {
            HuMCListenerKill();
            HuMCContextKill(lbl_1_bss_1DD0);
            HuMCClose();
        }
    }
}

/* Sets attr 4 on the 13 HUD sprite groups, runs fn_1_1BBCC and fn_1_1BDA0, then sleeps 5 frames. */
void fn_1_47C8(void)
{
    s16 i;

    for (i = 0; i < 13; i++) {
        HuSprGrpAttrSet(lbl_1_bss_1EC6[i], 4);
    }
    fn_1_1BBCC();
    fn_1_1BDA0();
    HuPrcSleep(5);
}

/* Top-level bank process: runs the bank menu (fn_1_A6AC), fades out, tears down the memory card and HUD, then returns
 * to the previous overlay. */
void fn_1_4898(void)
{
    s16 result;

    result = fn_1_A6AC();
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_4764();
    fn_1_47C8();
    OSReport(lbl_1_data_4AF5);
    OSReport(lbl_1_data_4B2C);
    OSReport(lbl_1_data_4B4D);
    SLSaveMode(0);
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Returns TRUE; used as a step check. */
s32 fn_1_661C(void)
{
    return 1;
}

/* Clears the object function and sets the first motion id of the script object. */
void fn_1_7538(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = NULL;
    script = lbl_1_bss_1C;
    script->mtnId[0] = 1;
}

/* Object function: when fn_1_756C(obj, 2) reports done, clears the object function and sets motion id 1. */
void fn_1_80F0(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_756C(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}

/* Object function: when fn_1_756C(obj, 3) reports done, clears the object function and sets motion id 1. */
void fn_1_8158(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_756C(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}

/* Object function: when fn_1_81C0(obj, 2) reports done, clears the object function and sets motion id 1. */
void fn_1_8D98(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_81C0(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}

/* Object function: when fn_1_81C0(obj, 3) reports done, clears the object function and sets motion id 1. */
void fn_1_8E00(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_81C0(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_1C;
        script->mtnId[0] = 1;
    }
}

/* Window message numbers in lbl_1_rodata_104, one per model select entry (lbl_1_bss_1E8C). */
typedef struct MdbankIdTable_s {
    /* 0x0 */ s32 v[5];
} MdbankIdTable;

/* Character and model state step (called by fn_1_A6AC). arg0 0 or 1 starts the model step
 * fn_1_6F1C or fn_1_7330 on lbl_1_bss_1C first. Then the model select (fn_1_6914) runs, the
 * window message is shown once work[0] reaches 10 and A, B or X picks the choice. Returns the
 * choice. */
s16 fn_1_918C(s16 arg0)
{
    MdbankIdTable tbl;
    s16 choice;

    tbl = *(MdbankIdTable *)lbl_1_rodata_104;
    if (arg0 == 0) {
        fn_1_318C((OMOBJFUNC)fn_1_6F1C);
    } else if (arg0 == 1) {
        fn_1_318C((OMOBJFUNC)fn_1_7330);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_318C((OMOBJFUNC)fn_1_6914);
        fn_1_1BAF4(0x20000, 0);
        fn_1_3918(2);
        fn_1_1BFDC(1, tbl.v[lbl_1_bss_1E8C[0]], 0, 0);
        while (1) {
            HuPrcVSleep();
            fn_1_1BFDC(1, tbl.v[lbl_1_bss_1E8C[0]], 0, 0);
            if (!fn_1_3154()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 2;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 2;
                break;
            }
        }
        fn_1_1BBCC();
        fn_1_318C((OMOBJFUNC)fn_1_6CBC);
        if (choice == 2) {
            if (fn_1_8E68(0)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_318C((OMOBJFUNC)fn_1_7134);
        } else if (choice == 0) {
            fn_1_318C((OMOBJFUNC)fn_1_7538);
        }
        break;
    }
    return choice;
}

/* Forwards to fn_1_19104 (the Star Bank state machine). */
s16 fn_1_974C(void)
{
    return fn_1_19104();
}

/* Bank menu: intro and greeting, then alternates the model select (state 20, fn_1_918C) and the chosen menu
 * (state 30, by lbl_1_bss_1E8C[0]: list, state machine, deposit, withdraw, deposit/withdraw step) until one returns 2.
 * When lbl_1_bss_0 is 1 it starts straight in menu 4. */
s16 fn_1_A6AC(void)
{
    s16 result = 0;
    s16 state = 20;
    s16 mode = 0;

    fn_1_8F20();
    fn_1_9030();
    if (lbl_1_bss_0 == 1) {
        mode = 1;
        state = 30;
        lbl_1_bss_1E8C[0] = 4;
    }
    do {
        HuPrcVSleep();
        switch (state) {
        case 20:
            result = fn_1_918C(mode);
            if (result == 1) {
                mode = 0;
                state = 30;
            }
            break;
        case 30:
            if (lbl_1_bss_1E8C[0] == 0) {
                result = fn_1_96A8();
            } else if (lbl_1_bss_1E8C[0] == 1) {
                result = fn_1_974C();
            } else if (lbl_1_bss_1E8C[0] == 2) {
                result = fn_1_976C(0);
            } else if (lbl_1_bss_1E8C[0] == 3) {
                result = fn_1_9E7C(0);
            } else if (lbl_1_bss_1E8C[0] == 4) {
                result = fn_1_A5D4(mode);
            }
            if (result == 0) {
                mode = 1;
                state = 20;
            }
            break;
        }
    } while (result != 2);
    return 0;
}

/* Empty callback. */
void fn_1_113DC(void)
{
}

/* Sets the message colour and shadow colour of window winNo and turns on its attr bit 0x80. */
void fn_1_17B6C(s16 winNo, s16 col, s16 colShadow)
{
    HUWIN *win = &winData[winNo];

    win->mesCol = col;
    win->mesColShadow = colShadow;
    win->attr |= 0x80;
}

/* Two positions copied from lbl_1_rodata_2D4 by fn_1_17BA8; only the first (x, y, scale of the detail view) is read. */
typedef struct MdbankViewPos_s {
    /* 0x00 */ HuVecF pos[2];
} MDBANK_VIEWPOS; /* size 0x18 */

/* Shop detail view for slot. NULL hides the windows and the bank HUD. Mode 0 closes it: hides the windows, shrinks
 * the HUD panel and moves the slot sprites back to their cell over 15 frames. Modes 1 and 2 open it (2 skips the
 * zoom and shows the bought sprite): the slot sprites zoom to the detail position, then the name, text and price
 * windows are shown (the price HUD only while the slot is not bought). */
void fn_1_17BA8(s16 mode, MDBANK_SPR_SLOT *slot)
{
    HuVecF cur;
    MDBANK_VIEWPOS view = *(MDBANK_VIEWPOS *)&lbl_1_rodata_2D4;
    s16 i;
    s16 frames;
    f32 t;

    if (slot == NULL) {
        HuWinDispOff(lbl_1_data_5DCA);
        HuWinDispOff(lbl_1_data_5DCC);
        HuWinDispOff(lbl_1_data_5DCE);
        HuSprGrpAttrSet(lbl_1_data_5DC8, 4);
        return;
    }
    if (mode == 0) {
        HuWinDispOff(lbl_1_data_5DCA);
        HuWinDispOff(lbl_1_data_5DCC);
        HuWinDispOff(lbl_1_data_5DCE);
        HuSprAttrSet(lbl_1_data_5DC8, 1, 4);
        HuSprAttrSet(lbl_1_data_5DC8, 2, 4);
        HuSprAttrSet(lbl_1_data_5DC8, 3, 4);
        HuSprAttrSet(lbl_1_data_5DC8, 4, 4);
        HuSprAttrSet(lbl_1_data_5DC8, 5, 4);
        i = 0;
        frames = 15;
        HuAudFXPlay(0x3FB);
        for (i = 0; i <= frames; i++) {
            HuPrcVSleep();
            t = fn_1_1A070(lbl_1_rodata_98, lbl_1_rodata_8C, (f32)i, (f32)frames);
            HuSprScaleSet(lbl_1_data_5DC8, 0, lbl_1_rodata_2EC * t, t);
            cur.x = fn_1_1A070(view.pos[0].x, slot->x, (f32)i, (f32)frames);
            cur.y = fn_1_1A070(view.pos[0].y, slot->y, (f32)i, (f32)frames);
            cur.z = fn_1_1A070(view.pos[0].z, slot->scale, (f32)i, (f32)frames);
            HuSprPosSet(lbl_1_data_5DC4, slot->memberA, cur.x, cur.y);
            HuSprPosSet(lbl_1_data_5DC4, slot->memberB, cur.x, cur.y);
            HuSprScaleSet(lbl_1_data_5DC4, slot->memberA, cur.z, cur.z);
            HuSprScaleSet(lbl_1_data_5DC4, slot->memberB, cur.z, cur.z);
        }
        HuSprPriSet(lbl_1_data_5DC4, slot->memberA, 0x19C8);
        HuSprPriSet(lbl_1_data_5DC4, slot->memberB, 0x19C8);
        HuSprGrpAttrSet(lbl_1_data_5DC8, 4);
    }
    if (mode == 1 || mode == 2) {
        HuSprAttrReset(lbl_1_data_5DC8, 0, 4);
        if (mode == 2) {
            HuWinDispOff(lbl_1_data_5DCA);
            HuWinDispOff(lbl_1_data_5DCC);
            HuWinDispOff(lbl_1_data_5DCE);
            HuSprAttrSet(lbl_1_data_5DC8, 1, 4);
            HuSprAttrSet(lbl_1_data_5DC8, 2, 4);
            HuSprAttrSet(lbl_1_data_5DC8, 3, 4);
            HuSprAttrSet(lbl_1_data_5DC8, 4, 4);
            HuSprAttrSet(lbl_1_data_5DC8, 5, 4);
            HuSprAttrSet(lbl_1_data_5DC4, slot->memberB, 4);
            HuSprAttrReset(lbl_1_data_5DC4, slot->memberA, 4);
        }
        HuSprPriSet(lbl_1_data_5DC4, slot->memberA, 0x17D4);
        HuSprPriSet(lbl_1_data_5DC4, slot->memberB, 0x17D4);
        if (mode != 2) {
            i = 0;
            frames = 15;
            HuSprScaleSet(lbl_1_data_5DC8, 0, lbl_1_rodata_8C, lbl_1_rodata_8C);
            HuAudFXPlay(0x3FA);
            for (i = 0; i <= frames; i++) {
                HuPrcVSleep();
                t = fn_1_19DD0(lbl_1_rodata_8C, lbl_1_rodata_98, (f32)i, (f32)frames);
                HuSprScaleSet(lbl_1_data_5DC8, 0, lbl_1_rodata_2EC * t, t);
                cur.x = fn_1_19DD0(slot->x, view.pos[0].x, (f32)i, (f32)frames);
                cur.y = fn_1_19DD0(slot->y, view.pos[0].y, (f32)i, (f32)frames);
                cur.z = fn_1_19DD0(slot->scale, view.pos[0].z, (f32)i, (f32)frames);
                HuSprPosSet(lbl_1_data_5DC4, slot->memberA, cur.x, cur.y);
                HuSprPosSet(lbl_1_data_5DC4, slot->memberB, cur.x, cur.y);
                HuSprScaleSet(lbl_1_data_5DC4, slot->memberA, cur.z, cur.z);
                HuSprScaleSet(lbl_1_data_5DC4, slot->memberB, cur.z, cur.z);
            }
        }
        if (slot->flag == 0) {
            HuWinDispOn(lbl_1_data_5DCA);
            HuWinDispOn(lbl_1_data_5DCC);
            HuWinDispOff(lbl_1_data_5DCE);
            HuWinMesSet(lbl_1_data_5DCA, slot->nameMess);
            HuWinMesSet(lbl_1_data_5DCC, slot->textMess);
            HuWinMesSet(lbl_1_data_5DCE, 0x250035);
            HuSprAttrReset(lbl_1_data_5DC8, 1, 4);
            HuSprAttrReset(lbl_1_data_5DC8, 2, 4);
            HuSprAttrReset(lbl_1_data_5DC8, 3, 4);
            HuSprAttrReset(lbl_1_data_5DC8, 4, 4);
            HuSprAttrReset(lbl_1_data_5DC8, 5, 4);
            fn_1_170D8(lbl_1_data_5DC8, 2, 4, slot->value);
        } else {
            HuWinDispOn(lbl_1_data_5DCA);
            HuWinDispOn(lbl_1_data_5DCC);
            HuWinDispOn(lbl_1_data_5DCE);
            HuWinMesSet(lbl_1_data_5DCA, slot->nameMess);
            HuWinMesSet(lbl_1_data_5DCC, slot->ownedMess);
            HuWinMesSet(lbl_1_data_5DCE, 0x250035);
        }
    }
}

/* TRUE when any of the three lbl_1_data_5584 flags at 0x744, 0x770 or 0x79C is set. */
s16 fn_1_18EC0(void)
{
    if (((s16 *)lbl_1_data_5584)[0x744 / sizeof(s16)] != 0) {
        return TRUE;
    }
    if (((s16 *)lbl_1_data_5584)[0x770 / sizeof(s16)] != 0) {
        return TRUE;
    }
    if (((s16 *)lbl_1_data_5584)[0x79C / sizeof(s16)] != 0) {
        return TRUE;
    }
    return FALSE;
}

/* Quit question of the shop loop: cancel SE, bank model reaction 3 and message 0x250006. */
static inline void fn_1_19104_Quit(void)
{
    HuAudFXPlay(0x28);
    fn_1_3918(3);
    fn_1_1BFDC(1, 0x250006, 1, 0);
}

/* 0x19104: shop main loop. Wipes in on the shop camera, first hands out the unlocked row-7 extras (fn_1_18EC0), then
 * runs the cursor (col) over the rows (row) of lbl_1_data_5584: d-pad moves, L/R change the row, A buys the slot,
 * B wipes back to the bank and returns 0, X asks to leave (returns 2 when confirmed). */
s16 fn_1_19104(void)
{
    MDBANK_SPR_SLOT *slot;
    s16 row;
    s16 col;
    s16 wait;

    row = 0;
    col = 0;
    wait = 0;
    fn_1_1BDA0();
    fn_1_1BBCC();
    fn_1_348C(1);
    fn_1_2A8(2);
    HuAudFXPlay(0x3F6);
    WipeCreate(2, 6, 10);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_1BC60(1);
    if (fn_1_18EC0()) {
        row = 7;
    }
    fn_1_1767C(1, row);
    WipeCreate(1, 6, 10);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    if (row == 7) {
        HuPrcSleep(60);
        fn_1_1BFDC(1, 0x250030, 1, 0);
        fn_1_1BE68();
        fn_1_18F1C();
    }
    for (;;) {
        HuPrcVSleep();
        slot = &lbl_1_data_5584[row][col];
        fn_1_1C1E0(1, slot->nameMess, 0);
        fn_1_1BFDC(1, 0x25002C, 0, 0);
        fn_1_1BAF4(0x20000, 0);
        fn_1_18530(1, slot);
        if (--wait > 0) {
            continue;
        }
        wait = 0;
        if (HuPadDStkDown[0] & 0x8) {
            HuAudFXPlay(0x25);
            col -= 3;
            if (col <= -1) {
                col += lbl_1_bss_50[row];
            }
            wait = 10;
        } else if (HuPadDStkDown[0] & 0x4) {
            HuAudFXPlay(0x25);
            col += 3;
            if (col >= lbl_1_bss_50[row]) {
                col -= lbl_1_bss_50[row];
            }
            wait = 10;
        } else if (HuPadDStkDown[0] & 0x1) {
            HuAudFXPlay(0x25);
            col -= 1;
            if (col <= -1) {
                col += lbl_1_bss_50[row];
            }
            wait = 10;
        } else if (HuPadDStkDown[0] & 0x2) {
            HuAudFXPlay(0x25);
            col += 1;
            if (col >= lbl_1_bss_50[row]) {
                col -= lbl_1_bss_50[row];
            }
            wait = 10;
        } else if (HuPadBtnDown[0] & 0x40) {
            row -= 1;
            if (row <= -1) {
                row += lbl_1_bss_60;
            }
            wait = 10;
            if (col >= lbl_1_bss_50[row]) {
                col = lbl_1_bss_50[row] - 1;
            }
            fn_1_15A30(0);
            fn_1_1767C(1, row);
        } else if (HuPadBtnDown[0] & 0x20) {
            row += 1;
            if (row >= lbl_1_bss_60) {
                row -= lbl_1_bss_60;
            }
            wait = 10;
            if (col >= lbl_1_bss_50[row]) {
                col = lbl_1_bss_50[row] - 1;
            }
            fn_1_15A30(1);
            fn_1_1767C(1, row);
        } else if (HuPadBtnDown[0] & 0x100) {
            fn_1_1BBCC();
            if (slot->saveFlag == 5 && GWSaveFlagGet(0x32) == 0) {
                HuAudFXPlay(0x3F9);
                fn_1_1BFDC(1, 0x250037, 1, 0);
                fn_1_1BE68();
            } else {
                HuAudFXPlay(0x26);
                fn_1_18530(0, slot);
                fn_1_18D68(slot);
                fn_1_18530(1, slot);
            }
            fn_1_1767C(1, row);
        } else if (HuPadBtnDown[0] & 0x200) {
            HuAudFXPlay(0x28);
            fn_1_18530(0, slot);
            break;
        } else if (HuPadBtnDown[0] & 0x400) {
            fn_1_18530(0, slot);
            fn_1_1BBCC();
            fn_1_19104_Quit();
            if (fn_1_1BF14(1, 1) == 0) {
                return 2;
            }
        }
        if (col <= -1) {
            col = 0;
        }
        if (col >= lbl_1_bss_50[row]) {
            col = lbl_1_bss_50[row] - 1;
        }
    }
    WipeCreate(2, 6, 10);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_1BDA0();
    fn_1_1BBCC();
    fn_1_1767C(0, row);
    fn_1_C610();
    WipeCreate(1, 6, 10);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_348C(0);
    fn_1_2A8(0);
    return 0;
}

/* Draws the 4-digit value of slot j (members 0x15 + j * 4 .. 0x18 + j * 4 of group lbl_1_data_5DC6) next to the
 * slot position, shown when the slot flag is 0. */
void fn_1_17458(s16 j, MDBANK_SPR_SLOT *slot)
{
    HUSPR_GROUPID grp = lbl_1_data_5DC6;

    fn_1_170D8(grp, j * 4 + 0x15, 4, slot->value);
    if (slot->flag == 0) {
        HuSprAttrReset(grp, j * 4 + 0x15, 4);
        HuSprAttrReset(grp, j * 4 + 0x16, 4);
        HuSprAttrReset(grp, j * 4 + 0x17, 4);
        HuSprAttrReset(grp, j * 4 + 0x18, 4);
    } else {
        HuSprAttrSet(grp, j * 4 + 0x15, 4);
        HuSprAttrSet(grp, j * 4 + 0x16, 4);
        HuSprAttrSet(grp, j * 4 + 0x17, 4);
        HuSprAttrSet(grp, j * 4 + 0x18, 4);
    }
    HuSprPosSet(grp, j * 4 + 0x15, slot->x - lbl_1_rodata_2C8, lbl_1_rodata_2CC + slot->y);
    HuSprPosSet(grp, j * 4 + 0x16, slot->x - lbl_1_rodata_2D0, lbl_1_rodata_2CC + slot->y);
    HuSprPosSet(grp, j * 4 + 0x17, lbl_1_rodata_2D0 + slot->x, lbl_1_rodata_2CC + slot->y);
    HuSprPosSet(grp, j * 4 + 0x18, lbl_1_rodata_2C8 + slot->x, lbl_1_rodata_2CC + slot->y);
}

/* 0x1767C: sprite setup for one row (idx 0-7) of lbl_1_data_5584. With flag set it sets the group attrs, places and scales the 6 slot pairs and writes the HUD bank numbers. */
void fn_1_1767C(s16 flag, s16 idx)
{
    MDBANK_SPR_SLOT *slot;
    s16 i;
    s16 next;

    next = idx + 1;
    HuSprGrpAttrSet(lbl_1_data_5DC4, 4);
    HuSprGrpAttrSet(lbl_1_data_5DC6, 4);
    if (flag != 0) {
        HuSprGrpAttrReset(lbl_1_data_5DC6, 4);
        for (i = 0; i < 6; i++) {
            HuSprAttrSet(lbl_1_data_5DC6, i * 4 + 0x15, 4);
            HuSprAttrSet(lbl_1_data_5DC6, i * 4 + 0x16, 4);
            HuSprAttrSet(lbl_1_data_5DC6, i * 4 + 0x17, 4);
            HuSprAttrSet(lbl_1_data_5DC6, i * 4 + 0x18, 4);
        }
        for (i = 0; i < 6; i++) {
            slot = &lbl_1_data_5584[idx][i];
            if (slot->flag == 0) {
                HuSprAttrReset(lbl_1_data_5DC4, slot->memberB, 4);
            } else {
                HuSprAttrReset(lbl_1_data_5DC4, slot->memberA, 4);
            }
            HuSprPosSet(lbl_1_data_5DC4, slot->memberA, slot->x, slot->y);
            HuSprPosSet(lbl_1_data_5DC4, slot->memberB, slot->x, slot->y);
            HuSprScaleSet(lbl_1_data_5DC4, slot->memberA, slot->scale, slot->scale);
            HuSprScaleSet(lbl_1_data_5DC4, slot->memberB, slot->scale, slot->scale);

            fn_1_17458(i, slot);
        }

        HuSprBankSet(lbl_1_data_5DC6, 0x12, next);
        HuSprBankSet(lbl_1_data_5DC6, 0x13, 0xA);
        HuSprBankSet(lbl_1_data_5DC6, 0x14, lbl_1_bss_60);
        HuSprAttrSet(lbl_1_data_5DC6, 0xC, 4);
        HuSprAttrSet(lbl_1_data_5DC6, 0xD, 4);
        HuSprAttrSet(lbl_1_data_5DC6, 0xE, 4);
        HuSprAttrSet(lbl_1_data_5DC6, 0xF, 4);
        HuSprAttrSet(lbl_1_data_5DC6, 0x10, 4);
        fn_1_170D8(lbl_1_data_5DC6, 7, 5, lbl_1_bss_48);
        HuSprAttrSet(lbl_1_data_5DC6, 0x2D, 4);
    }
}

/* 0x1576C: colour update for the group lbl_1_data_5DC6. Each channel is fn_1_19EB8 over one colour byte pair of row 6 of lbl_1_data_4A1C and lbl_1_bss_2C; obj work[0] and work[1] count down, then set banks at members 1 and 3. */
void fn_1_1576C(OMOBJ *obj)
{
    s32 r;
    s32 g;
    s32 b;

    r = (s32)fn_1_19EB8(lbl_1_data_4A1C[6][0], lbl_1_data_4A1C[6][4], lbl_1_bss_2C, lbl_1_rodata_9C);
    g = (s32)fn_1_19EB8(lbl_1_data_4A1C[6][1], lbl_1_data_4A1C[6][5], lbl_1_bss_2C, lbl_1_rodata_9C);
    b = (s32)fn_1_19EB8(lbl_1_data_4A1C[6][2], lbl_1_data_4A1C[6][6], lbl_1_bss_2C, lbl_1_rodata_9C);
    HuSprColorSet(lbl_1_data_5DC6, 0x2D, r, g, b);

    if (obj->work[0] != 0) {
        obj->work[0]--;
    } else {
        obj->work[0] = 0;
        HuSprBankSet(lbl_1_data_5DC6, 1, 0);
    }

    if (obj->work[1] != 0) {
        obj->work[1]--;
    } else {
        obj->work[1] = 0;
        HuSprBankSet(lbl_1_data_5DC6, 3, 2);
    }
}

/* 0x3610: object function of lbl_1_bss_10. Loads the 6 models (data 0xB10000 + i) and their motions into obj, then sets the camera, attrs, shift and time of the bank models and clears objFunc. */
void fn_1_3610(OMOBJ *obj)
{
    OMOBJ *sub;
    s16 i;
    s16 j;

    for (i = 0; i < 6; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB10000 + i, 0x10000000, HEAP_DATA));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }

    sub = lbl_1_bss_10;
    Hu3DModelCameraInfoSet(sub->mdlId[0], 1);
    for (j = 0; j < 6; j++) {
        Hu3DModelAttrReset(sub->mdlId[j], 1);
    }
    Hu3DMotionShiftSet(sub->mdlId[0], sub->mtnId[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(sub->mdlId[5], sub->mtnId[5], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(obj->mdlId[1], obj->mtnId[1], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_PAUSE);

    Hu3DMotionTimeSet(obj->mdlId[2], Hu3DMotionMaxTimeGet(obj->mdlId[2]));
    Hu3DMotionTimeSet(obj->mdlId[3], Hu3DMotionMaxTimeGet(obj->mdlId[3]));
    Hu3DMotionTimeSet(obj->mdlId[4], Hu3DMotionMaxTimeGet(obj->mdlId[4]));

    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* 0x39D4: object function of lbl_1_bss_14. Loads the model (data 0xB10007), its 3 joint motions (data 0xB10008 + i), then shifts, positions and rotates the model and clears objFunc. */
void fn_1_39D4(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB10007, 0x10000000, HEAP_DATA));
    for (i = 0; i < 3; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB10008 + i, 0x10000000, HEAP_DATA));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(obj->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_C0, lbl_1_rodata_8C);
    Hu3DModelRotSet(obj->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_5C, lbl_1_rodata_8C);

    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* 0x4444: object function of lbl_1_bss_24. Loads one model (data 0xB10006), sets its rot, attr and loop shift, then clears objFunc. */
void fn_1_4444(OMOBJ *obj)
{
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB10006, 0x10000000, HEAP_DATA));
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    Hu3DModelRotSet(obj->mdlId[0], lbl_1_rodata_8C, lbl_1_rodata_5C, lbl_1_rodata_8C);
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_LOOP);

    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

f32 fn_1_19CA8(f32 p0, f32 p1, f32 p2, f32 t);

f32 fn_1_19D8C(f32 from, f32 to, f32 value, f32 range);

/* Quarter sine ease from start to end over duration; start at or before 0, end from duration on. */
f32 fn_1_19DD0(f32 start, f32 end, f32 time, f32 duration);

/* Sine ease from start to end over duration, like fn_1_19DD0 but using 180 / duration; returns start from duration on. */
f32 fn_1_19EB8(f32 start, f32 end, f32 time, f32 duration);

f32 fn_1_19F94(f32 start, f32 end, f32 time, f32 duration);

void fn_1_1A264(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration);

void fn_1_1A558(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration);

void fn_1_1A924(HU3D_MODELID model, f32 rotY);

void fn_1_1AA68(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY);

void fn_1_1AE88(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY);

/* Two sprite group indices (lbl_1_rodata_B8). */
typedef struct MdbankGrpPair_s {
    /* 0x0 */ s16 v[2];
} MDBANK_GRPPAIR; /* size 0x4 */

/* Per frame of the sprite layout: places the two groups from lbl_1_rodata_B8 (offset by bss_1E8C) at their
 * prio, then colors each with the eased table row lbl_1_data_4A1C[i + 6] (time lbl_1_bss_2C, period 30). */
void fn_1_2010(void)
{
    MDBANK_SPRXFORM xf;
    s16 prio;
    MDBANK_GRPPAIR off = *(MDBANK_GRPPAIR *)lbl_1_rodata_B8;
    s16 i;
    s16 j;
    s16 row;
    s32 r;
    s32 g;
    s32 b;

    off.v[0] += lbl_1_bss_1E8C[1];
    off.v[1] += lbl_1_bss_1E8C[2];
    for (i = 0; i < 2; i++) {
        fn_1_122C(lbl_1_bss_1EC6[off.v[i]], &xf, &prio);
        HuSprGrpPosSet(lbl_1_bss_1EC6[i + 11], xf.x, xf.y);
        HuSprGrpScaleSet(lbl_1_bss_1EC6[i + 11], xf.scale, xf.scale);
        for (j = 0; j < 2; j++) {
            HuSprPriSet(lbl_1_bss_1EC6[i + 11], j, prio + j - 5);
        }
        row = i + 6;
        r = lbl_1_data_4A1C[row][8];
        g = lbl_1_data_4A1C[row][9];
        b = lbl_1_data_4A1C[row][10];
        HuSprColorSet(lbl_1_bss_1EC6[i + 11], 0, r, g, b);
        row = i + 6;
        r = fn_1_19EB8(lbl_1_data_4A1C[row][0], lbl_1_data_4A1C[row][4], lbl_1_bss_2C, lbl_1_rodata_9C);
        g = fn_1_19EB8(lbl_1_data_4A1C[row][1], lbl_1_data_4A1C[row][5], lbl_1_bss_2C, lbl_1_rodata_9C);
        b = fn_1_19EB8(lbl_1_data_4A1C[row][2], lbl_1_data_4A1C[row][6], lbl_1_bss_2C, lbl_1_rodata_9C);
        HuSprColorSet(lbl_1_bss_1EC6[i + 11], 1, r, g, b);
    }
}

void fn_1_1B390(s16 index);

void fn_1_1B3F8(s16 index);

void fn_1_1B664(s16 index, u32 messNum, s16 insertMesNo);

void fn_1_1B85C(s16 prio);

void fn_1_1B8C0(s16 index, s16 x, s16 y, s16 w, s16 h);

/* Second setup path: the ObjectSetup init sequence without the overlay variables and the character data close. */
void fn_1_4AE0(void)
{
    lbl_1_bss_8 = omInitObjMan(0x20, 0x2000);
    fn_1_254();
    fn_1_1194();
    fn_1_15BC();
    fn_1_1B93C(10);
    fn_1_3220();
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_3610);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_39D4);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_4444);
    HuPrcChildCreate(fn_1_4898, 0x3000, 0x3000, 0, (HUPROCESS *)lbl_1_bss_8);
    fn_1_DA34();
    fn_1_F2CC();
    fn_1_10DE0();
    fn_1_114BC();
    fn_1_D850();
    fn_1_CE58();
    fn_1_C6A4();
    fn_1_15D30();
    fn_1_4630();
}

/* Module setup (fn_1_50D4): copies the overlay exit state, creates the Star Bank object manager,
 * camera, light, the HUD sprite groups and animations, the bank objects and the init processes,
 * then starts the Mimic (MC) listener when the GwCommon mode bits ask for it. */
void ObjectSetup(void)
{
    OSReport(lbl_1_data_4B84);
    OSReport(lbl_1_data_4BBA);
    OSReport(lbl_1_data_4B84);
    lbl_1_bss_0 = omovlevtno;
    lbl_1_bss_4 = omovlstat;
    lbl_1_bss_2E = 0;
    CharDataClose(-1);
    lbl_1_bss_8 = omInitObjMan(0x20, 0x2000);
    fn_1_254();
    fn_1_1194();
    fn_1_15BC();
    fn_1_1B93C(10);
    fn_1_3220();
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_3610);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_39D4);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_4444);
    HuPrcChildCreate(fn_1_4898, 0x3000, 0x3000, 0, (HUPROCESS *)lbl_1_bss_8);
    fn_1_DA34();
    fn_1_F2CC();
    fn_1_10DE0();
    fn_1_114BC();
    fn_1_D850();
    fn_1_CE58();
    fn_1_C6A4();
    fn_1_15D30();
    fn_1_4630();
}

/* 0xDA34: debug report of the minigame unlock states. Builds, per (group j, slot k), the list of
 * lbl_1_data_730 entries whose type matches lbl_1_data_33CA[k], then OSReports the lists. */
void fn_1_DA34(void)
{
    s16 idx;
    s16 k;
    s16 j;
    s16 i;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++) {
            lbl_1_bss_11C0[i][j] = 0;
            for (k = 0; k < 20; k++) {
                lbl_1_bss_608[i][j][k] = 0;
                lbl_1_bss_DD8[i][j][k] = 0;
            }
        }
    }

    i = j = k = idx = 0;
    while (1) {
        if (lbl_1_data_730[i].ovl == 0xFFFF) {
            break;
        }
        for (j = 0; j < 5; j++) {
            if ((lbl_1_data_730[i].flag & lbl_1_data_33C0[j]) == 0 && lbl_1_data_33C0[j] != 0) {
                continue;
            }
            if (lbl_1_data_730[i].flag & 0x80) {
                continue;
            }
            for (k = 0; k < 5; k++) {
                if (lbl_1_data_730[i].type != lbl_1_data_33CA[k]) {
                    continue;
                }
                idx = lbl_1_bss_11C0[j][k];
                lbl_1_bss_DD8[j][k][idx] = i;
                if (fn_1_D98C(lbl_1_data_730[i].ovl) == 1) {
                    lbl_1_bss_608[j][k][idx] = lbl_1_data_730[i].nameMes;
                } else {
                    lbl_1_bss_608[j][k][idx] = 0x250022;
                }
                lbl_1_bss_11C0[j][k] = idx + 1;
            }
        }
        i++;
    }

    OSReport(lbl_1_data_51FA);
    for (i = 0; i < 5; i++) {
        OSReport(lbl_1_data_5200, i);
        for (j = 0; j < 5; j++) {
            OSReport(lbl_1_data_5237, j, lbl_1_bss_11C0[i][j]);
            for (k = 0; k < lbl_1_bss_11C0[i][j]; k++) {
                OSReport(lbl_1_data_5248, lbl_1_bss_DD8[i][j][k] + 0x2BD);
            }
            OSReport(lbl_1_data_51FA);
        }
    }
    OSReport(lbl_1_data_4B84);
}

/* 0x10DE0: debug report of the per-player counts (GwCommon.boardPlayNum) and their total. */
void fn_1_10DE0(void)
{
    u32 total;
    s32 unused;
    s16 i;

    total = 0;
    unused = 0; // MATCH HACK
    for (i = 0; i < 6; i++) {
        lbl_1_bss_260[i + 1].valid = 1;
        lbl_1_bss_260[i + 1].value = GwCommon.boardPlayNum[i];
        if (lbl_1_bss_260[i + 1].value == 0) {
            lbl_1_bss_260[i + 1].value = 0;
        }
        if (lbl_1_bss_260[i + 1].value >= 999) {
            lbl_1_bss_260[i + 1].value = 999;
        }
        sprintf(lbl_1_bss_260[i + 1].text, lbl_1_data_52EF, lbl_1_bss_260[i + 1].value);
        total += lbl_1_bss_260[i + 1].value;
    }

    lbl_1_bss_260[0].valid = 1;
    lbl_1_bss_260[0].value = total;
    if (lbl_1_bss_260[0].value == 0) {
        lbl_1_bss_260[0].value = 0;
    }
    if (lbl_1_bss_260[0].value >= 9999) {
        lbl_1_bss_260[0].value = 9999;
    }
    sprintf(lbl_1_bss_260[0].text, lbl_1_data_52EF, lbl_1_bss_260[0].value);
    OSReport(lbl_1_data_52F3);
    for (i = 0; i < 6; i++) {
        OSReport(lbl_1_data_532A, i + 1, lbl_1_bss_260[i + 1].value);
    }
    OSReport(lbl_1_data_5337, lbl_1_bss_260[0].value);
    OSReport(lbl_1_data_4B84);
}

/* 0x12BA4: item row update. Sets the group attr, then for each of the 10 rows sets its icon, name and digit sprite banks. */
void fn_1_12BA4(s16 arg0)
{
    s16 grp;
    s16 i;
    s16 v;
    s16 d0;
    s16 d1;
    s16 d2;
    s16 d3;
    s16 d4;
    MDBANK_ITEM_ROW *row;

    grp = lbl_1_bss_15A;
    HuSprGrpAttrSet(grp, 4);
    if (arg0 != 0) {
        for (i = 0; i < 10; i++) {
            row = &lbl_1_bss_15C[i];
            v = row->iconNo;
            if (v <= 0) {
                v = 0;
            } else if (v >= 9) {
                v = 9;
            }
            HuSprBankSet(grp, i + 0, v % 9); // MATCH HACK
            HuSprAttrReset(grp, i + 0, 4); // MATCH HACK
            HuSprAttrReset(grp, i + 10, 4);

            v = row->nameNo;
            if (v == -1) {
                v = 14;
            } else if (v <= 0) {
                v = 0;
            } else if (v >= 11) {
                v = 11;
            }
            HuSprBankSet(grp, i + 20, v % 15);
            HuSprAttrReset(grp, i + 20, 4);

            v = row->value;
            if (v <= 0) {
                v = 0;
            } else if (v >= 10000) {
                v = 10000;
            }
            d0 = v / 10000;
            v = v - d0 * 10000;
            d1 = v / 1000;
            v = v - d1 * 1000;
            d2 = v / 100;
            v = v - d2 * 100;
            d3 = v / 10;
            v = v - d3 * 10;
            d4 = v % 10;

            HuSprBankSet(grp, i * 5 + 30, d0 % 10);
            HuSprAttrReset(grp, i * 5 + 30, 4);
            HuSprBankSet(grp, i * 5 + 31, d1 % 10);
            HuSprAttrReset(grp, i * 5 + 31, 4);
            HuSprBankSet(grp, i * 5 + 32, d2 % 10);
            HuSprAttrReset(grp, i * 5 + 32, 4);
            HuSprBankSet(grp, i * 5 + 33, d3 % 10);
            HuSprAttrReset(grp, i * 5 + 33, 4);
            HuSprBankSet(grp, i * 5 + 34, d4 % 10);
            HuSprAttrReset(grp, i * 5 + 34, 4);
        }
        fn_1_12AD4(0, 0);
        fn_1_CC98(1, 0x250017);
    }
}

/* 0x11A88: sprite colour of group lbl_1_bss_15A, member 0x50, from the sine pulse of row 6 of lbl_1_data_4A1C. */
void fn_1_11A88(void)
{
    s32 r;
    s32 g;
    s32 b;

    r = fn_1_19EB8(lbl_1_data_4A1C[6][0], lbl_1_data_4A1C[6][4], lbl_1_bss_2C, lbl_1_rodata_9C);
    g = fn_1_19EB8(lbl_1_data_4A1C[6][1], lbl_1_data_4A1C[6][5], lbl_1_bss_2C, lbl_1_rodata_9C);
    b = fn_1_19EB8(lbl_1_data_4A1C[6][2], lbl_1_data_4A1C[6][6], lbl_1_bss_2C, lbl_1_rodata_9C);
    HuSprColorSet(lbl_1_bss_15A, 0x50, r, g, b);
}

/* 0x114BC: decathlon result report. Ranks the GwCommon.decaScore entries by final score, fills the item rows
 * (lbl_1_bss_15C) and prints them, then calls fn_1_11CC8. */
void fn_1_114BC(void)
{
    s16 i;
    s16 j;
    s16 tmp;
    s16 order[10];
    s16 score[10];
    s16 rank[10];

    for (i = 0; i < 10; i++) {
        order[i] = i;
        if (GwCommon.decaScore[i].charNo != -1) {
            score[i] = GwCommon.decaScore[i].finalScore;
            rank[i] = 0;
            if (score[i] <= 0) {
                score[i] = 0;
            }
            if (score[i] >= 10000) {
                score[i] = 10000;
            }
        } else {
            score[i] = -1;
            rank[i] = 0;
        }
    }

    for (i = 0; i < 10; i++) {
        for (j = i + 1; j < 10; j++) {
            if (score[i] <= score[j]) {
                tmp = score[i];
                score[i] = score[j];
                score[j] = tmp;
                tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    for (i = 1, j = 0; i < 10; i++) {
        if (score[i] != score[i - 1]) {
            j = i;
        }
        rank[i] = j;
    }

    OSReport(lbl_1_data_5344);
    for (i = 0; i < 10; i++) {
        lbl_1_bss_15C[i].iconNo = rank[i];
        lbl_1_bss_15C[i].nameNo = GwCommon.decaScore[order[i]].charNo;
        for (j = 0; j < 11; j++) {
            if (lbl_1_bss_15C[i].nameNo != -1) {
                if (j == 10) {
                    lbl_1_bss_15C[i].value = GwCommon.decaScore[order[i]].finalScore;
                } else {
                    lbl_1_bss_15C[i].mgScore[j] = GwCommon.decaScore[order[i]].mgScore[j];
                }
            } else {
                if (j == 10) {
                    lbl_1_bss_15C[i].value = 0;
                } else {
                    lbl_1_bss_15C[i].mgScore[j] = 0;
                }
            }
            /* MATCH HACK */
            if (lbl_1_bss_15C[i].mgScore[j] <= 0) {
                lbl_1_bss_15C[i].mgScore[j] = 0;
            }
            if (lbl_1_bss_15C[i].mgScore[j] >= 10000) {
                lbl_1_bss_15C[i].mgScore[j] = 10000;
            }
        }
        OSReport(lbl_1_data_537B, order[i], lbl_1_bss_15C[i].iconNo, lbl_1_bss_15C[i].nameNo, lbl_1_bss_15C[i].value);
        for (j = 0; j < 10; j++) {
            OSReport(lbl_1_data_5393, lbl_1_bss_15C[i].mgScore[j]);
        }
        OSReport(lbl_1_data_51FA);
    }
    OSReport(lbl_1_data_4B84);
    fn_1_11CC8();
}

/* 0xD850: creates the bank window frames: 7 rows of 2 frames at x = 0x1F8 and y = 26 * row + 100. */
void fn_1_D850(void)
{
    HUWIN *win;
    s16 i;
    s16 j;
    s16 winId;

    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            winId = lbl_1_bss_11F2[i][j] = HuWinExCreateFrame(lbl_1_rodata_1F8, (f32)(i * 0x1A + 0x64), 0x1B0, 0x20, -1, 0);
            win = &winData[winId];
            win->mesRectX = 0;
            win->mesRectY = 0;
            win->charPadX = 0;
            HuWinAttrSet(winId, 1);
            HuWinBGTPLvlSet(winId, lbl_1_rodata_8C);
            HuWinPriSet(winId, 0x2BC);
        }
    }
}

/* 0xCAD0: counts down two object work counters. */
void fn_1_CAD0(OMOBJ *obj)
{
    if (obj->work[0] != 0) {
        obj->work[0]--;
    } else {
        obj->work[0] = 0;
        HuSprBankSet(lbl_1_data_51FC, 1, 0);
    }

    if (obj->work[1] != 0) {
        obj->work[1]--;
    } else {
        obj->work[1] = 0;
        HuSprBankSet(lbl_1_data_51FC, 2, 2);
    }
}

/* 0xCE58: creates the HUD sprite group (10 members) and its window frame, then the link object fn_1_CAD0. */
void fn_1_CE58(void)
{
    HUSPRID sprId;
    HUSPR_GROUPID grp;
    HUWINID winId;
    HUWIN *win;

    grp = lbl_1_data_51FC = HuSprGrpCreate(0xA);

    sprId = HuSprCreate(lbl_1_bss_1EE0[2], 0x384, 0);
    HuSprGrpMemberSet(grp, 0, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[3], 0x320, 0);
    HuSprGrpMemberSet(grp, 1, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[3], 0x320, 2);
    HuSprGrpMemberSet(grp, 2, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[9], 0x2BC, 0);
    HuSprGrpMemberSet(grp, 3, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[9], 0x2BC, 0);
    HuSprGrpMemberSet(grp, 4, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[9], 0x2BC, 0);
    HuSprGrpMemberSet(grp, 5, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[9], 0x2BC, 0);
    HuSprGrpMemberSet(grp, 6, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[9], 0x2BC, 0);
    HuSprGrpMemberSet(grp, 7, sprId);
    sprId = HuSprCreate(lbl_1_bss_1EE0[70], 0x32A, 0);
    HuSprGrpMemberSet(grp, 8, sprId);

    HuSprGrpAttrSet(grp, 4);

    HuSprPosSet(grp, 0, lbl_1_rodata_1A4, lbl_1_rodata_8C);
    HuSprPosSet(grp, 3, lbl_1_rodata_1A8, lbl_1_rodata_1AC);
    HuSprPosSet(grp, 4, lbl_1_rodata_1B0, lbl_1_rodata_1AC);
    HuSprPosSet(grp, 5, lbl_1_rodata_1B4, lbl_1_rodata_1AC);
    HuSprPosSet(grp, 6, lbl_1_rodata_1B8, lbl_1_rodata_1AC);
    HuSprPosSet(grp, 7, lbl_1_rodata_1BC, lbl_1_rodata_1AC);

    winId = lbl_1_data_51FE = HuWinExCreateFrame(lbl_1_rodata_1C0, lbl_1_rodata_1C4, 0x220, 0x20, -1, 0);
    HuWinPriSet(winId, 0x2BC);
    HuWinDispOff(winId);
    win = &winData[winId];
    win->mesRectX = 0;
    win->mesRectY = 0;
    HuWinBGTPLvlSet(winId, lbl_1_rodata_8C);

    lbl_1_bss_34 = (s32)omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, (OMOBJFUNC)fn_1_CAD0);
}

/* 0xC6A4: builds the 30 bank models from lbl_1_data_4C68 (model and joint motions), places each from lbl_1_rodata_168 and sets its attr flag. Called by ObjectSetup and fn_1_4AE0. */
void fn_1_C6A4(void)
{
    MDBANK_POS_TABLE table;
    MDBANK_MODEL *model;
    MDBANK_MODEL *attr;
    MDBANK_MODEL_INIT *init;
    s16 i;
    s16 j;
    s16 k;

    table = lbl_1_rodata_168;

    for (i = 0; i < 0x1E; i++) {
        model = &lbl_1_bss_1210[i];
        init = &lbl_1_data_4C68[i];

        model->model = Hu3DModelCreate(HuDataSelHeapReadNum(init->modelData, 0x10000000, HEAP_DATA));
        model->motion = Hu3DMotionIDGet(model->model);
        model->joint[0] = -1;
        model->joint[1] = -1;
        model->joint[2] = -1;
        if (init->jointData[0] != -1) {
            model->joint[0] = Hu3DJointMotion(model->model, HuDataSelHeapReadNum(init->jointData[0], 0x10000000, HEAP_DATA));
        }
        if (init->jointData[1] != -1) {
            model->joint[1] = Hu3DJointMotion(model->model, HuDataSelHeapReadNum(init->jointData[1], 0x10000000, HEAP_DATA));
        }
        if (init->jointData[2] != -1) {
            model->joint[2] = Hu3DJointMotion(model->model, HuDataSelHeapReadNum(init->jointData[2], 0x10000000, HEAP_DATA));
        }

        model->saveFlag = init->saveFlag;
        model->unk10 = init->unk14;
        model->unk14 = init->unk18;

        model->kind = 0;
        if (i == 1) {
            model->kind = 1;
        }
        if (i == 3) {
            model->kind = 3;
        }
        if (i == 0x1D) {
            model->kind = 0x1D;
        }
        if (i == 0x1C) {
            model->kind = 0x1C;
        }

        for (k = 0; k < 4; k++) {
            model->data50[k] = init->data1C[k];
        }

        if (i == 3) {
            Hu3DMotionShiftSet(model->model, model->joint[0], lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_PAUSE);
        } else {
            Hu3DMotionShiftSet(model->model, model->motion, lbl_1_rodata_8C, lbl_1_rodata_8C, HU3D_MOTATTR_PAUSE);
        }

        model->pos.x = table.v[i / 6][0] + (f32)((i % 6) * 0x40 - 0xA0);
        model->pos.y = table.v[i / 6][1];
        model->pos.z = table.v[i / 6][2];
        Hu3DModelPosSetV(model->model, &model->pos);
        Hu3DModelScaleSet(model->model, lbl_1_rodata_144, lbl_1_rodata_144, lbl_1_rodata_144);
    }

    for (j = 0; j < 0x1E; j++) {
        attr = &lbl_1_bss_1210[j];
        if (GWSaveFlagGet(attr->saveFlag)) {
            attr->attrOn = 1;
            Hu3DModelAttrReset(attr->model, 1);
        } else {
            attr->attrOn = 0;
            Hu3DModelAttrSet(attr->model, 1);
        }
    }
}

/* 0x170D8: writes a number as sprite banks: type 4 is 4 digits (max 9999) at members base..base+3, type 5 is 5 digits (max 99999) at base..base+4. Other types do nothing. */
void fn_1_170D8(HUSPR_GROUPID grp, s16 base, s16 type, s32 value)
{
    s32 top;
    s32 d0;
    s32 d1;
    s32 d2;
    s32 d3;

    if (type == 4) {
        if (value <= 0) {
            value = 0;
        }
        if (value >= 9999) {
            value = 9999;
        }
        d0 = value / 1000;
        value -= d0 * 1000;
        d1 = value / 100;
        value -= d1 * 100;
        d2 = value / 10;
        value -= d2 * 10;
        d3 = value % 10;
        HuSprBankSet(grp, base + 0, d0 % 10);
        HuSprBankSet(grp, base + 1, d1 % 10);
        HuSprBankSet(grp, base + 2, d2 % 10);
        HuSprBankSet(grp, base + 3, d3 % 10);
    } else if (type == 5) {
        if (value <= 0) {
            value = 0;
        }
        if (value >= 99999) {
            value = 99999;
        }
        top = value / 10000;
        value -= top * 10000;
        d0 = value / 1000;
        value -= d0 * 1000;
        d1 = value / 100;
        value -= d1 * 100;
        d2 = value / 10;
        value -= d2 * 10;
        d3 = value % 10;
        HuSprBankSet(grp, base + 0, top % 10);
        HuSprBankSet(grp, base + 1, d0 % 10);
        HuSprBankSet(grp, base + 2, d1 % 10);
        HuSprBankSet(grp, base + 3, d2 % 10);
        HuSprBankSet(grp, base + 4, d3 % 10);
    }
}

/* Purchase state step (called by fn_1_976C). Hides the seven item rows of lbl_1_bss_11F2, saves arg0 in lbl_1_bss_39
 * and clears the flags at lbl_1_bss_38, _3A and _3B, then places the rows for the item block selected by lbl_1_bss_39
 * and lbl_1_bss_3A: up to lbl_1_bss_11C0 rows (7 at most), each with its message from lbl_1_bss_608 at offset
 * lbl_1_bss_3B. Shows the window lbl_1_data_51FE, then loops until B is pressed (fn_1_E130 runs each frame), clears
 * the four slot flags and exits by hiding the rows again and returning window lbl_1_data_51FE to the default message. */
void fn_1_14E4C(s32 arg0)
{
    s16 i = 0; // MATCH HACK

    fn_1_D1D8(1, 1, 1);
    lbl_1_bss_38 = 0;
    lbl_1_bss_39 = arg0;
    lbl_1_bss_3A = 0;
    lbl_1_bss_3B = 0;
    fn_1_DF28(1, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
    fn_1_CC98(1, 0x250025);
    fn_1_1E78(1.0f);
    fn_1_1BAF4(0x20010, 0);
    do {
        HuPrcVSleep();
        fn_1_E130();
    } while (!(HuPadBtnDown[0] & PAD_BUTTON_B));
    HuAudFXPlay(0x28);
    fn_1_1C70();
    fn_1_1BBCC();
    lbl_1_bss_38 = 0;
    lbl_1_bss_39 = arg0;
    lbl_1_bss_3A = 0;
    lbl_1_bss_3B = 0;
    fn_1_DF28(0, lbl_1_bss_39, lbl_1_bss_3A, lbl_1_bss_3B);
    fn_1_CC98(1, 0x250025);
    fn_1_D1D8(0, 1, 1);
    fn_1_1BAF4(0x20000, 0);
}


/* ---- Shared library (sub) functions, 0x19CA8 onward */

/* Quadratic Bezier sample: p0 and p2 at the ends, p1 as the control, t in [0, 1] (constants 1.0 and 2.0). */
f32 fn_1_19CA8(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 u = lbl_1_rodata_2F0 - t;

    return p2 * (t * t) + (p0 * (u * u) + lbl_1_rodata_2F4 * (p1 * (u * t)));
}

/* Running-average step: returns target when cur equals target or frames <= 1, else (target + cur * (frames - 1)) / frames. */
f32 fn_1_19D04(f32 cur, f32 target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Moves from -> to by value / range once value is past the 0 threshold; returns to when value is below range. */
f32 fn_1_19D8C(f32 from, f32 to, f32 value, f32 range)
{
    if (value <= 0.0f) {
        return from;
    }
    if (value >= range) {
        return to;
    }
    return from + (value / range) * (to - from);
}

#pragma dont_inline on
f32 fn_1_19DD0(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}
#pragma dont_inline off

f32 fn_1_19EB8(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

f32 fn_1_19F94(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Cos ease from start to end over duration; start at or before 0, end from duration on. */
f32 fn_1_1A070(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

#pragma dont_inline on
void fn_1_1A168(s16 *list, s16 num)
{
    s16 copy[132];
    s16 i;
    s16 j;

    for (i = 0; i < num; i++) {
        copy[i] = list[i];
    }
    for (i = 0; i < num; i++) {
        j = rand8() % (num - i);
        list[i] = copy[j];
        copy[j] = copy[num - 1 - i];
    }
}
#pragma dont_inline off

/* Moves the model from start to end by time/duration and turns it toward its travel direction. */
void fn_1_1A264(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = fn_1_19D8C(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = fn_1_19D8C(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_19D04(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Moves the model along a quadratic bezier and turns it toward its travel direction. */
void fn_1_1A558(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration)
{
    f32 t;
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = fn_1_19D8C(0.0f, 1.0f, time, duration);
    newPos.x = fn_1_19CA8(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = fn_1_19CA8(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_19D04(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Smooths the model Y rotation toward rotY (wrapping the shorter way). */
void fn_1_1A924(HU3D_MODELID model, f32 rotY)
{
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelRotGet(model, &rot);
    newRot.y = rotY;
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_19D04(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

/* Moves from start to end while time <= duration, then settles at rotY. */
void fn_1_1AA68(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        fn_1_1A264(model, start, end, time, duration);
    } else {
        fn_1_1A924(model, rotY);
    }
}

/* Bezier twin of fn_1_1AA68: moves along the bezier while time <= duration, then settles at rotY. */
void fn_1_1AE88(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        fn_1_1A558(model, start, control, end, time, duration);
    } else {
        fn_1_1A924(model, rotY);
    }
}

void fn_1_1B390(s16 win);
void fn_1_1B3F8(s16 win);
void fn_1_1B460(s16 win);
s16 fn_1_1B4E8(s16 win, s16 attr, s16 choices);
void fn_1_1B598(s16 win, u32 mess, s16 speed, s16 flag);
void fn_1_1B664(s16 win, u32 mess, s16 insert);
void fn_1_1B6CC(s16 mode, s16 pad);
void fn_1_1B85C(s16 prio);
void fn_1_1B8C0(s16 win, s16 x, s16 y, s16 w, s16 h);
void fn_1_1B93C(s16 prio);
void fn_1_1BAF4(u32 mess, s16 align);
void fn_1_1BBCC(void);
void fn_1_1BC60(s16 win);
void fn_1_1BDA0(void);
void fn_1_1BE68(void);
s16 fn_1_1BF14(s16 noCancel, s16 dflt);
void fn_1_1BFDC(s16 win, u32 mess, s16 speed, s16 flag);
void fn_1_1C1E0(s16 win, u32 mess, s16 insert);

/* Quadratic bezier through three control values. */
float fn_1_798C(float a, float b, float c, float t)
{
    float inv = 1.0f - t;

    return c * (t * t) + (a * (inv * inv) + 2.0f * (b * (inv * t)));
}

float fn_1_79E8(float cur, float target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Linear interpolation clamped to [start, end]. */
float fn_1_7A70(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Sine ease-out from start to end. Same as bootDll EaseSinOut. */
float fn_1_7AB4(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* Sine hump over 180 degrees: start, up to end and back to start. */
float fn_1_7B9C(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* One full sine period from start, returning to start. Same as bootDll EaseSin360. */
float fn_1_7C78(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Cosine ease from start to end. Same as bootDll EaseCosInOut. */
float fn_1_7D54(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* Shuffles list[0..num) in place (copy then random pick without replacement). */
void fn_1_7E4C(s16 *list, s16 num)
{
    s16 copy[132];
    s16 i;
    s16 j;

    for (i = 0; i < num; i++) {
        copy[i] = list[i];
    }
    for (i = 0; i < num; i++) {
        j = rand8() % (num - i);
        list[i] = copy[j];
        copy[j] = copy[num - 1 - i];
    }
}

/* Moves the model from start to end by time/duration and turns it toward its travel direction. */
void fn_1_7F48(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = fn_1_7A70(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = fn_1_7A70(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_79E8(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Moves the model along a quadratic bezier and turns it toward its travel direction. */
void fn_1_823C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration)
{
    float t;
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = fn_1_7A70(0.0f, 1.0f, time, duration);
    newPos.x = fn_1_798C(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = fn_1_798C(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_79E8(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

/* Smooths the model Y rotation toward rotY (wrapping the shorter way). */
void fn_1_8608(HU3D_MODELID model, float rotY)
{
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelRotGet(model, &rot);
    newRot.y = rotY;
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = fn_1_79E8(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

void fn_1_874C(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        fn_1_7F48(model, start, end, time, duration);
    } else {
        fn_1_8608(model, rotY);
    }
}

/* Bezier twin of fn_1_874C: moves along the bezier while time <= duration, then settles at rotY. */
void fn_1_8B6C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY)
{
    if (time <= duration) {
        fn_1_823C(model, start, control, end, time, duration);
    } else {
        fn_1_8608(model, rotY);
    }
}

/* Opens window `win`: window 0 is a plain window, the others are extended windows. */
void fn_1_1B390(s16 win)
{
    HUWINID *ids = lbl_1_bss_2230.ids;

    if (win == 0) {
        HuWinDispOn(ids[win]);
    } else {
        HuWinExOpen(ids[win]);
    }
}

/* Closes window `win` (see fn_1_1B390). */
void fn_1_1B3F8(s16 win)
{
    HUWINID *ids = lbl_1_bss_2230.ids;

    if (win == 0) {
        HuWinDispOff(ids[win]);
    } else {
        HuWinExClose(ids[win]);
    }
}

/* Waits for the window message to end (with no human player it feeds eight COM keys first). */
void fn_1_1B460(s16 win)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    if (work->padFlag == 1) {
        for (i = 0; i < 8; i++) {
            HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
        }
    }
    HuWinMesWait(work->ids[win]);
    HuWinComKeyReset();
}

/* Sets (attr == 0) or clears (attr != 0) the no-cancel attribute, runs the choice and returns it
 * (`choices` when it was cancelled). */
s16 fn_1_1B4E8(s16 win, s16 attr, s16 choices)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 choice;

    if (attr != 0) {
        HuWinAttrReset(work->ids[win], HUWIN_ATTR_NOCANCEL);
    } else {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_NOCANCEL);
    }
    choice = HuWinChoiceGet(work->ids[win], -1);
    if (choice == -1) {
        return choices;
    }
    return choice;
}

/* Sets message `mess` on window `win` with text speed and alignment `flag` (0 center, 1 right). */
void fn_1_1B598(s16 win, u32 mess, s16 speed, s16 flag)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;

    HuWinAttrReset(work->ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
    if (flag == 0) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_CENTER);
    } else if (flag == 1) {
        HuWinAttrSet(work->ids[win], HUWIN_ATTR_ALIGN_RIGHT);
    }
    HuWinMesSet(work->ids[win], mess);
    HuWinMesSpeedSet(work->ids[win], speed);
}

/* Clears the window's home text and sets an insert message. */
void fn_1_1B664(s16 win, u32 mess, s16 insert)
{
    HUWINID *ids = lbl_1_bss_2230.ids;

    HuWinHomeClear(ids[win]);
    HuWinInsertMesSet(ids[win], mess, insert);
}

/* Sets the active pad mask of the three dialog windows. Mode 0: all pads (padFlag when every slot
 * is a COM); 1: the pads of human players; 2: none, padFlag set; 3: the single pad given. */
void fn_1_1B6CC(s16 mode, s16 pad)
{
    s16 mask = 0;
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    work->padFlag = 0;
    switch (mode) {
        case 0:
            mask = 0xF;
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    break;
                }
            }
            if (i == 4) {
                work->padFlag = 1;
            }
            break;
        case 1:
            for (i = 0; i < 4; i++) {
                if (GwPlayerConf[i].iscom == 0) {
                    mask |= 1 << GwPlayerConf[i].padNo;
                }
            }
            if (mask == 0) {
                work->padFlag = 1;
            }
            break;
        case 2:
            work->padFlag = 1;
            break;
        case 3:
            mask = 1 << pad;
            break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(work->ids[i], mask);
    }
}

/* Sets the priority of the three dialog windows. */
void fn_1_1B85C(s16 prio)
{
    HUWINID *ids = lbl_1_bss_2230.ids;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(ids[i], prio);
    }
}

/* Sets the message rectangle of window `win`; non-positive values keep the current one. */
void fn_1_1B8C0(s16 win, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *winP = &winData[lbl_1_bss_2230.ids[win]];

    if (x > 0) {
        winP->mesRectX = x;
    }
    if (y > 0) {
        winP->mesRectY = y;
    }
    if (w > 0) {
        winP->mesRectW = w;
    }
    if (h > 0) {
        winP->mesRectH = h;
    }
}


/* Initializes HuWin, creates the three dialog windows (hidden), resets the state and sets the pads;
 * a non-negative prio is applied to all three. */
void fn_1_1B93C(s16 prio)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    HuWinInit(0);
    work->ids[0] = HuWinExCreateFrame(16.0f, 346.0f, 0x220, 0x20, -1, 0);
    work->ids[1] = HuWinExCreateFrame(16.0f, 380.0f, 0xA0, 0x40, -1, 7);
    work->ids[2] = HuWinExCreateFrame(103.0f, 380.0f, 0xA0, 0x40, -1, 7);
    HuWinDispOff(work->ids[0]);
    HuWinDispOff(work->ids[1]);
    HuWinDispOff(work->ids[2]);
    HuWinAttrSet(work->ids[0], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->ids[1], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(work->ids[2], HUWIN_ATTR_UPAUSE);
    HuWinBGTPLvlSet(work->ids[0], 0.0f);
    work->curWin = -1;
    work->msgWin = -1;
    work->curMess = -1;
    work->msgMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
    fn_1_1B6CC(3, 0);
    if (prio >= 0) {
        HUWINID *ids = lbl_1_bss_2230.ids;
        s16 j;

        for (j = 0; j < 3; j++) {
            HuWinPriSet(ids[j], prio);
        }
    }
}

/* Opens the message window (window 0) once and sets its text; align 0 centers, 1 right-aligns. */
void fn_1_1BAF4(u32 mess, s16 align)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;

    if (work->msgWin == -1) {
        fn_1_1B390(0);
        work->msgWin = 0;
        work->msgMess = -1;
    }
    if (work->msgMess != mess) {
        HUWINID *ids = lbl_1_bss_2230.ids;

        HuWinAttrReset(ids[0], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
        if (align == 0) {
            HuWinAttrSet(ids[0], HUWIN_ATTR_ALIGN_CENTER);
        } else if (align == 1) {
            HuWinAttrSet(ids[0], HUWIN_ATTR_ALIGN_RIGHT);
        }
        HuWinMesSet(ids[0], mess);
        HuWinMesSpeedSet(ids[0], 0);
        work->msgMess = mess;
    }
}

/* Closes the message window opened by fn_1_1BAF4. */
void fn_1_1BBCC(void)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;

    if (work->msgWin != -1) {
        fn_1_1B3F8(work->msgWin);
    }
    work->msgWin = -1;
    work->msgMess = -1;
}

/* Makes window `win` (1 or 2) the current one: closes the previous one, opens this one. */
void fn_1_1BC60(s16 win)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    if (work->curWin != -1 && work->curWin != win) {
        fn_1_1B3F8(work->curWin);
    }
    if (work->curWin == -1 || work->curWin != win) {
        fn_1_1B390(win);
        work->curWin = win;
        work->curMess = -1;
        for (i = 0; i < 4; i++) {
            work->unk14[i] = -1;
        }
    }
}

/* Closes the window opened by fn_1_1BFDC and resets its state. */
void fn_1_1BDA0(void)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    if (work->curWin != -1) {
        fn_1_1B3F8(work->curWin);
    }
    work->curWin = -1;
    work->curMess = -1;
    for (i = 0; i < 4; i++) {
        work->unk14[i] = -1;
    }
}

/* Waits for the current window's message; with no human player it also feeds eight COM keys. */
void fn_1_1BE68(void)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;

    if (work->curWin != -1) {
        s16 win = work->curWin;
        MDBANK_WINWORK *w = &lbl_1_bss_2230;
        s16 i;

        if (w->padFlag == 1) {
            for (i = 0; i < 8; i++) {
                HuWinComKeyWait(0x100, 0x100, 0x100, 0x100, 30);
            }
        }
        HuWinMesWait(w->ids[win]);
        HuWinComKeyReset();
    }
}

/* Runs a choice on the current window; noCancel == 0 forbids cancelling. Returns dflt on cancel. */
s16 fn_1_1BF14(s16 noCancel, s16 dflt)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;

    if (work->curWin != -1) {
        s16 win = work->curWin;
        HUWINID *ids = lbl_1_bss_2230.ids;
        s16 choice;

        if (noCancel != 0) {
            HuWinAttrReset(ids[win], HUWIN_ATTR_NOCANCEL);
        } else {
            HuWinAttrSet(ids[win], HUWIN_ATTR_NOCANCEL);
        }
        return (choice = HuWinChoiceGet(ids[win], -1)) == -1 ? dflt : choice;
    }
    return 0;
}

/* Opens window `win` (1 or 2) if it is not the current one, then sets message `mess` once. */
void fn_1_1BFDC(s16 win, u32 mess, s16 speed, s16 align)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        MDBANK_WINWORK *w = &lbl_1_bss_2230;

        if (win > 0 && win < 3) {
            if (w->curWin != -1 && w->curWin != win) {
                fn_1_1B3F8(w->curWin);
            }
            if (w->curWin == -1 || w->curWin != win) {
                fn_1_1B390(win);
                w->curWin = win;
                w->curMess = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->curMess != mess) {
        HUWINID *ids = lbl_1_bss_2230.ids;

        HuWinAttrReset(ids[win], HUWIN_ATTR_ALIGN_CENTER | HUWIN_ATTR_ALIGN_RIGHT);
        if (align == 0) {
            HuWinAttrSet(ids[win], HUWIN_ATTR_ALIGN_CENTER);
        } else if (align == 1) {
            HuWinAttrSet(ids[win], HUWIN_ATTR_ALIGN_RIGHT);
        }
        HuWinMesSet(ids[win], mess);
        HuWinMesSpeedSet(ids[win], speed);
        work->curMess = mess;
    }
}

/* Opens window `win` (1 or 2) as in fn_1_1BFDC, then sets insert message `mess` in slot `insert`. */
void fn_1_1C1E0(s16 win, u32 mess, s16 insert)
{
    MDBANK_WINWORK *work = &lbl_1_bss_2230;
    s16 i;

    if (win <= 0 || win >= 3) {
        return;
    }
    {
        MDBANK_WINWORK *w = &lbl_1_bss_2230;

        if (win > 0 && win < 3) {
            if (w->curWin != -1 && w->curWin != win) {
                fn_1_1B3F8(w->curWin);
            }
            if (w->curWin == -1 || w->curWin != win) {
                fn_1_1B390(win);
                w->curWin = win;
                w->curMess = -1;
                for (i = 0; i < 4; i++) {
                    w->unk14[i] = -1;
                }
            }
        }
    }
    if (work->unk14[insert] != mess) {
        HUWINID *ids = lbl_1_bss_2230.ids;

        HuWinHomeClear(ids[win]);
        HuWinInsertMesSet(ids[win], mess, insert);
        work->curMess = -1;
        work->unk14[insert] = mess;
    }
}
