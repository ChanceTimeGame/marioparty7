#include "dolphin.h"
#include "math.h"
#include "game/animdata.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/main.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* mdmic7dll: MP7 REL module, overlay entry point, object setup and per-frame states. Split:
 * main.c (this file, .text up to 0x1F8C4) and runtime.c. Names, flow and roles. */

/* Entry points called by the REL loader (_prolog runs the constructors, then ObjectSetup). */
typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* Slot table at lbl_1_bss_660: 32 entries, matched by two keys. */
typedef struct MdmicSlot_s {
    /* 0x00 */ s16 active;
    /* 0x02 */ s16 value;
    /* 0x04 */ s16 keyA;
    /* 0x06 */ s16 keyB;
    /* 0x08 */ f32 fA;
    /* 0x0C */ f32 fB;
} MDMICSLOT; /* size 0x10 */

/* Model record, eight of them at lbl_1_bss_A0. Only the model id at 0x0 is read so far (fn_1_5330). */
typedef struct MdmicModelRec_s {
    /* 0x00 */ s16 modelId;
    /* 0x02 */ u8 unk02[0x5C - 0x02];
} MDMIC_MODEL_REC; /* size 0x5C */

/* Pair of floats, eight of them at lbl_1_bss_380. */
typedef struct MdmicPair_s {
    /* 0x0 */ f32 a;
    /* 0x4 */ f32 b;
} MDMICPAIR; /* size 0x8 */

/* Per-player record in lbl_1_bss_426, eight of them. Written by fn_1_44C. */
typedef struct MdmicPlayerRec_s {
    /* 0x0 */ s8 index;
    /* 0x1 */ s8 team;
    /* 0x2 */ s8 comF;
    /* 0x3 */ s8 comDif;
    /* 0x4 */ s8 padNo;
    /* 0x5 */ s8 charNo;
    /* 0x6 */ u8 unk06;
    /* 0x7 */ s8 unk07;
    /* 0x8 */ u8 count;
    /* 0x9 */ u8 unk09;
} MDMIC_PLAYER_REC; /* size 0xA */

/* Sound effect IDs, twelve u32 at lbl_1_rodata_10. */
typedef struct MdmicSeTable_s {
    /* 0x00 */ u32 value[12];
} MDMIC_SE_TABLE; /* size 0x30 */

/* Three camera vectors, copied from lbl_1_rodata_4C for the shadow. */
typedef struct MdmicVecSet_s {
    /* 0x00 */ HuVecF vec[3];
} MDMIC_VEC_SET; /* size 0x24 */

/* Data, as dtk emitted it. Element types come from the data hints; see the notes for open ones. */
/* rodata: 95 objects */
const u32 pad_03_00000000_rodata[4] = { 0x3FE00000, 0x00000000, 0x40080000, 0x00000000 };
const u32 lbl_1_rodata_10[12] = { 0x00000209, 0x000001F1, 0x00000251, 0x000002B1, 0x00000281, 0x000001A9, 0x00000299, 0x000001C1, 0x00000269, 0x000001D9, 0x00000221, 0x00000239 };
const f32 lbl_1_rodata_40 = 0;
const f32 lbl_1_rodata_44 = 100;
const f32 lbl_1_rodata_48 = -1;
const u32 lbl_1_rodata_4C[9] = { 0x00000000, 0x453B8000, 0x453B8000, 0x00000000, 0x3F800000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
const f32 lbl_1_rodata_70 = 30;
const f32 lbl_1_rodata_74 = 10;
const f32 lbl_1_rodata_78 = 10000;
const f32 lbl_1_rodata_7C = 1;
const f32 lbl_1_rodata_80 = 0.9;
const u32 gap_03_00000084_rodata = 0x00000000;
const f64 lbl_1_rodata_88 = 4503599627370496;
const f32 lbl_1_rodata_90 = 288;
const f32 lbl_1_rodata_94 = 164;
const f32 lbl_1_rodata_98 = 372;
const f32 lbl_1_rodata_9C = 92;
const u32 lbl_1_rodata_A0[3] = { 0x00000000, 0x00000000, 0x00000000 };
const f32 lbl_1_rodata_AC = 2;
const f32 lbl_1_rodata_B0 = 26;
const f32 lbl_1_rodata_B4 = 32;
const f32 lbl_1_rodata_B8 = -52;
const f32 lbl_1_rodata_BC = -48;
const f32 lbl_1_rodata_C0 = 52;
const u32 gap_03_000000C4_rodata = 0x00000000;
const f64 lbl_1_rodata_C8 = 4503601774854144;
const u16 lbl_1_rodata_D0[6] = { 0x000C, 0x000C, 0x000C, 0x000C, 0x000C, 0x0022 };
const f32 lbl_1_rodata_DC = 242;
const f32 lbl_1_rodata_E0 = 306;
const f32 lbl_1_rodata_E4 = 326;
const u32 lbl_1_rodata_E8[6] = { 0x00000000, 0x00000000, 0x43960000, 0xC3910000, 0x00000000, 0x44480000 };
const f32 lbl_1_rodata_100 = 60;
const f32 lbl_1_rodata_104 = 300;
const f32 lbl_1_rodata_108 = 1.45;
const f32 lbl_1_rodata_10C = -290;
const f32 lbl_1_rodata_110 = 800;
const f32 lbl_1_rodata_114 = 360;
const f32 lbl_1_rodata_118 = 50;
const u32 gap_03_0000011C_rodata = 0x00000000;
const f64 lbl_1_rodata_120 = 3.141592653589793;
const f64 lbl_1_rodata_128 = 180;
const f32 lbl_1_rodata_130 = 180;
const f32 lbl_1_rodata_134 = 90;
const f64 lbl_1_rodata_138 = 0.5;
const f64 lbl_1_rodata_140 = 3;
const f32 lbl_1_rodata_148 = 0.75;
const f32 lbl_1_rodata_14C = 0.2;
const f32 lbl_1_rodata_150 = 40;
const f32 lbl_1_rodata_154 = 20;
const f32 lbl_1_rodata_158 = -300;
const f32 lbl_1_rodata_15C = 450;
const f32 lbl_1_rodata_160 = 255;
const f32 lbl_1_rodata_164 = 480;
const f32 lbl_1_rodata_168 = 640;
const f32 lbl_1_rodata_16C = -30;
const f32 lbl_1_rodata_170 = 0.45;
const f32 lbl_1_rodata_174 = -4;
const f32 lbl_1_rodata_178 = 36;
const f32 lbl_1_rodata_17C = 84;
const f32 lbl_1_rodata_180 = 24;
const f32 lbl_1_rodata_184 = -32;
const f32 lbl_1_rodata_188 = -26;
const u16 lbl_1_rodata_18C[24] = { 0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x0000, 0x0004, 0x0001, 0x0005, 0x0002, 0x0006, 0x0003, 0x0007 };
const f32 lbl_1_rodata_1BC = 999;
const f32 lbl_1_rodata_1C0 = 864;
const f32 lbl_1_rodata_1C4 = 200;
const f32 lbl_1_rodata_1C8[2] = { -288, 0 };
const f32 lbl_1_rodata_1D0 = 1;
const f32 lbl_1_rodata_1D4 = 2;
const f64 lbl_1_rodata_1D8 = 4503601774854144;
const f32 lbl_1_rodata_1E0 = 0;
const u32 gap_03_000001E4_rodata = 0x00000000;
const f64 lbl_1_rodata_1E8 = 3.141592653589793;
const f32 lbl_1_rodata_1F0 = 90;
const u32 gap_03_000001F4_rodata = 0x00000000;
const f64 lbl_1_rodata_1F8 = 180;
const f32 lbl_1_rodata_200 = 180;
const f32 lbl_1_rodata_204 = 360;
const f64 lbl_1_rodata_208 = 1;
const f32 lbl_1_rodata_210 = -180;
const f32 lbl_1_rodata_214 = 9;
const f32 lbl_1_rodata_218 = 10;
const f32 lbl_1_rodata_21C = 16;
const f32 lbl_1_rodata_220 = 346;
const f32 lbl_1_rodata_224 = 380;
const f32 lbl_1_rodata_228 = 103;
const u32 gap_03_0000022C_rodata = 0x00000000;
const f64 lbl_1_rodata_230 = 1.2000000476837158;
const f32 lbl_1_rodata_238 = 0.5;
const f32 lbl_1_rodata_23C = 320;
const f32 lbl_1_rodata_240 = 640;
const f32 lbl_1_rodata_244 = 240;
const f32 lbl_1_rodata_248 = 480;
const u32 gap_03_0000024C_rodata = 0x00000000;
const f64 lbl_1_rodata_250[3] = { 0, 4294967296, 2147483648 };

/* data: 21 objects */
u32 lbl_1_data_0[39] = { 0x00B30014, 0x00B30015, 0x00B30016, 0x00B30017, 0x00B30018, 0x00B30019, 0x00B3001A, 0x00B3001B, 0x00B3001C, 0x00B3001D, 0x00B3001E, 0x00B3001F, 0x00B30020, 0x00B30021, 0x00B30022, 0x00B30023, 0x00B30024, 0x00B30025, 0x00B30026, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B30027, 0x00B30028, 0x00B30029, 0x00B3002A, 0x00B3002B, 0x00B3002C, 0x00B3002D, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B3002F, 0x00B30030, 0x00B30031, 0x00B30014, 0x00B3002E };
u32 lbl_1_data_9C[11] = { 0x01010101, 0x03030303, 0x03030303, 0x02020101, 0x01010202, 0x02020202, 0x02020202, 0x02020102, 0x04100204, 0x04040404, 0x04040401 };
u8 lbl_1_data_C8[0x24E] = { 0x00, 0x00, 0x17, 0x5A, 0x00, 0x01, 0x00, 0x18, 0x5A, 0x00, 0x02, 0x00, 0x19, 0x5A, 0x00, 0x03, 0x00, 0x1A, 0x5A, 0x00, 0x04, 0x00, 0x00, 0x50, 0x00, 0x04, 0x01, 0x01, 0x50, 0x00, 0x04, 0x02, 0x02, 0x50, 0x00, 0x05, 0x00, 0x00, 0x50, 0x00, 0x05, 0x01, 0x01, 0x50, 0x00, 0x05, 0x02, 0x02, 0x50, 0x00, 0x06, 0x00, 0x00, 0x50, 0x00, 0x06, 0x01, 0x01, 0x50, 0x00, 0x06, 0x02, 0x02, 0x50, 0x00, 0x07, 0x00, 0x00, 0x50, 0x00, 0x07, 0x01, 0x01, 0x50, 0x00, 0x07, 0x02, 0x02, 0x50, 0x00, 0x08, 0x00, 0x00, 0x50, 0x00, 0x08, 0x01, 0x01, 0x50, 0x00, 0x08, 0x02, 0x02, 0x50, 0x00, 0x09, 0x00, 0x00, 0x50, 0x00, 0x09, 0x01, 0x01, 0x50, 0x00, 0x09, 0x02, 0x02, 0x50, 0x00, 0x0A, 0x00, 0x00, 0x50, 0x00, 0x0A, 0x01, 0x01, 0x50, 0x00, 0x0A, 0x02, 0x02, 0x50, 0x00, 0x0B, 0x00, 0x00, 0x50, 0x00, 0x0B, 0x01, 0x01, 0x50, 0x00, 0x0B, 0x02, 0x02, 0x50, 0x00, 0x0C, 0x00, 0x00, 0x50, 0x00, 0x0C, 0x01, 0x11, 0x50, 0x00, 0x0D, 0x00, 0x00, 0x50, 0x00, 0x0D, 0x01, 0x12, 0x50, 0x00, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x50, 0x00, 0x12, 0x01, 0x03, 0x50, 0x00, 0x13, 0x00, 0x00, 0x50, 0x00, 0x13, 0x01, 0x04, 0x50, 0x00, 0x14, 0x00, 0x00, 0x50, 0x00, 0x14, 0x01, 0x05, 0x50, 0x00, 0x15, 0x00, 0x00, 0x50, 0x00, 0x15, 0x01, 0x06, 0x50, 0x00, 0x16, 0x00, 0x00, 0x50, 0x00, 0x16, 0x01, 0x07, 0x50, 0x00, 0x17, 0x00, 0x00, 0x50, 0x00, 0x17, 0x01, 0x08, 0x50, 0x00, 0x18, 0x00, 0x00, 0x50, 0x00, 0x18, 0x01, 0x09, 0x50, 0x00, 0x19, 0x00, 0x00, 0x50, 0x00, 0x19, 0x01, 0x0A, 0x50, 0x00, 0x1A, 0x00, 0x00, 0x50, 0x00, 0x1A, 0x01, 0x0B, 0x50, 0x00, 0x1B, 0x00, 0x00, 0x50, 0x00, 0x1B, 0x01, 0x0C, 0x50, 0x00, 0x1C, 0x00, 0x00, 0x50, 0x00, 0x1C, 0x01, 0x0D, 0x50, 0x00, 0x1D, 0x00, 0x00, 0x50, 0x00, 0x1D, 0x01, 0x0E, 0x50, 0x00, 0x1E, 0x00, 0x1B, 0x46, 0x00, 0x1F, 0x00, 0x1C, 0x46, 0x00, 0x1F, 0x01, 0x1D, 0x46, 0x00, 0x20, 0x00, 0x22, 0x00, 0x00, 0x20, 0x01, 0x22, 0x00, 0x01, 0x20, 0x02, 0x22, 0x00, 0x02, 0x20, 0x03, 0x22, 0x00, 0x03, 0x21, 0x00, 0x23, 0x05, 0x00, 0x21, 0x01, 0x23, 0x05, 0x00, 0x21, 0x02, 0x23, 0x05, 0x00, 0x21, 0x03, 0x23, 0x05, 0x00, 0x21, 0x04, 0x23, 0x05, 0x00, 0x21, 0x05, 0x23, 0x05, 0x00, 0x21, 0x06, 0x23, 0x05, 0x00, 0x21, 0x07, 0x23, 0x05, 0x00, 0x21, 0x08, 0x23, 0x05, 0x00, 0x21, 0x09, 0x23, 0x05, 0x00, 0x21, 0x0A, 0x23, 0x05, 0x00, 0x21, 0x0B, 0x23, 0x05, 0x00, 0x21, 0x0C, 0x23, 0x05, 0x00, 0x21, 0x0D, 0x23, 0x05, 0x00, 0x21, 0x0E, 0x23, 0x05, 0x00, 0x21, 0x0F, 0x23, 0x05, 0x00, 0x22, 0x00, 0x24, 0x14, 0x00, 0x22, 0x01, 0x24, 0x14, 0x00, 0x23, 0x00, 0x24, 0x0C, 0x00, 0x23, 0x01, 0x24, 0x0F, 0x00, 0x23, 0x02, 0x22, 0x0A, 0x02, 0x23, 0x03, 0x22, 0x0A, 0x03, 0x24, 0x00, 0x24, 0x0C, 0x00, 0x24, 0x01, 0x24, 0x0F, 0x00, 0x24, 0x02, 0x22, 0x0A, 0x02, 0x24, 0x03, 0x22, 0x0A, 0x03, 0x25, 0x00, 0x24, 0x0C, 0x00, 0x25, 0x01, 0x24, 0x0F, 0x00, 0x25, 0x02, 0x22, 0x0A, 0x02, 0x25, 0x03, 0x22, 0x0A, 0x03, 0x26, 0x00, 0x24, 0x0C, 0x00, 0x26, 0x01, 0x24, 0x0F, 0x00, 0x26, 0x02, 0x22, 0x0A, 0x02, 0x26, 0x03, 0x22, 0x0A, 0x03, 0x27, 0x00, 0x24, 0x0C, 0x00, 0x27, 0x01, 0x24, 0x0F, 0x00, 0x27, 0x02, 0x22, 0x0A, 0x02, 0x27, 0x03, 0x22, 0x0A, 0x03, 0x28, 0x00, 0x24, 0x0C, 0x00, 0x28, 0x01, 0x24, 0x0F, 0x00, 0x28, 0x02, 0x22, 0x0A, 0x02, 0x28, 0x03, 0x22, 0x0A, 0x03, 0x29, 0x00, 0x24, 0x0C, 0x00, 0x29, 0x01, 0x24, 0x0F, 0x00, 0x29, 0x02, 0x22, 0x0A, 0x02, 0x29, 0x03, 0x22, 0x0A, 0x03, 0x2A, 0x00, 0x24, 0x0C, 0x00, 0x2A, 0x01, 0x24, 0x0F, 0x00, 0x2A, 0x02, 0x22, 0x0A, 0x02, 0x2A, 0x03, 0x22, 0x0A, 0x03, 0x2B, 0x00, 0x26, 0x00, 0x00 };
/* Two rows of eight bank numbers: row 0 for the normal layout, row 1 when lbl_1_bss_476[1] is 2. */
s8 lbl_1_data_316[2][8] = {
    { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 },
    { 0x04, 0x06, 0x08, 0x0A, 0x05, 0x07, 0x09, 0x0B },
};
u8 lbl_1_data_326[0x86] = { 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xB2, 0xB4, 0x00, 0xFF, 0x0F, 0x14, 0x00, 0xFF, 0x0F, 0x14, 0x00, 0xAE, 0xDC, 0xFF, 0x00, 0x10, 0x97, 0xFF, 0x00, 0x10, 0x97, 0xFF, 0x00, 0xB0, 0xF6, 0xB3, 0x00, 0x00, 0xF6, 0x0C, 0x00, 0x00, 0xF6, 0x0C, 0x00, 0xFC, 0xF4, 0xB3, 0x00, 0xFC, 0xE4, 0x19, 0x00, 0xFC, 0xE4, 0x19, 0x00, 0xA9, 0x26, 0xFF, 0x00, 0xE4, 0xBA, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xA9, 0x26, 0xFF, 0x00, 0xE4, 0xBA, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xA9, 0x26, 0xFF, 0x00, 0xE4, 0xBA, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xA9, 0x26, 0xFF, 0x00, 0xE4, 0xBA, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xA9, 0x26, 0xFF, 0x00, 0xE4, 0xBA, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00 };
u32 lbl_1_data_3AC[5] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
u32 lbl_1_data_3C0[2] = { 0x0000006B, 0x0000006D };
u32 lbl_1_data_3C8[2] = { 0x00BC0000, 0x00BE0000 };
char lbl_1_data_3D0[] = "# --------------------------------------------------\n";
u8 lbl_1_data_406[0x1] = { 0x00 };
u8 gap_04_00000407_data[0x1] = { 0x00 };
s16 lbl_1_data_408 = -1;
s16 lbl_1_data_40A = -1;
u32 lbl_1_data_40C[6] = { 0x447A0000, 0x00000000, 0x00000000, 0xC47A0000, 0x00000000, 0x00000000 };
u32 lbl_1_data_424[9] = { 0x42700000, 0x44318000, 0xC46B0000, 0xC2FA0000, 0x00000000, 0xC432C000, 0xC3F50000, 0x00000000, 0xC3C80000 };
char lbl_1_data_448[] = "\n# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n";
char lbl_1_data_47F[] = "# SAVE :: Mileage point (%5d)\n";
char lbl_1_data_49E[] = "# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n\n";
char lbl_1_data_4D5[43] = "# MARIO PARTY 7 :: MP7-SYS-\?\?\? MIC MODE\n\0\0\0";
f32 lbl_1_data_500[156] = { 288, 92, 1, 288, 164, 1, 288, 236, 1, 288, 308, 1, 100, 92, 1, 100, 164, 1, 100, 236, 1, 100, 308, 1, 246, 104, 0.65, 330, 104, 0.65, 414, 104, 0.65, 498, 104, 0.65, 246, 182, 0.65, 330, 182, 0.65, 414, 182, 0.65, 498, 182, 0.65, 246, 260, 0.65, 330, 260, 0.65, 414, 260, 0.65, 498, 260, 0.65, 70, 92, 0.45, 70, 164, 0.45, 70, 236, 0.45, 70, 308, 0.45, 130, 92, 0.45, 130, 164, 0.45, 130, 236, 0.45, 130, 308, 0.45, 316, 236, 0.85, 428, 236, 0.85, 316, 236, 0.85, 428, 236, 0.85, 316, 236, 0.85, 428, 236, 0.85, 744, 92, 1, 744, 164, 1, 744, 236, 1, 744, 308, 1, 708, 182, 0.65, 372, 182, 0.65, 708, 236, 0.85, 372, 236, 0.85, 160, 92, 1, 160, 164, 1, 160, 236, 1, 160, 308, 1, 372, 236, 1.25, -168, 92, 1, -168, 164, 1, -168, 236, 1, -168, 308, 1, 708, 236, 1.25 };
u32 lbl_1_data_770[12] = { 0xBF000000, 0x3F000000, 0x00000000, 0x3F000000, 0x3F000000, 0x00000000, 0x3F000000, 0xBF000000, 0x00000000, 0xBF000000, 0xBF000000, 0x00000000 };

/* bss: 41 objects */
s32 lbl_1_bss_0; /* size 0x4 */
s32 lbl_1_bss_4; /* size 0x4 */
HUPROCESS *lbl_1_bss_8; /* size 0x4 */
OMOBJ *lbl_1_bss_C; /* size 0x4 */
OMOBJ *lbl_1_bss_10; /* size 0x4 */
OMOBJ *lbl_1_bss_14; /* size 0x4 */
OMOBJ *lbl_1_bss_18; /* size 0x4 */
OMOBJ *lbl_1_bss_1C; /* size 0x4 */
OMOBJ *lbl_1_bss_20; /* size 0x4 */
u32 lbl_1_bss_24; /* size 0x4 */
s16 lbl_1_bss_28; /* size 0x2 */
u8 lbl_1_bss_2A[0x1];
u8 lbl_1_bss_2B[0x1];
u8 lbl_1_bss_2C[0x1];
u8 lbl_1_bss_2D[0x1];
u8 lbl_1_bss_2E[0x50];
u8 lbl_1_bss_7E[0x8];
s8 lbl_1_bss_86[0x10];
s16 lbl_1_bss_96[2]; /* size 0x4 */
u8 gap_05_00000098_bss[0x2];
s16 lbl_1_bss_9A; /* size 0x2 */
void *lbl_1_bss_9C; /* size 0x4 */
MDMIC_MODEL_REC lbl_1_bss_A0[8]; /* size 0x2E0 */
MDMICPAIR lbl_1_bss_380[8]; /* size 0x40 */
f32 lbl_1_bss_3C0; /* size 0x4 */
f32 lbl_1_bss_3C4[4]; /* size 0x10 */
s16 lbl_1_bss_3D4[16]; /* size 0x20 */
u8 lbl_1_bss_3F4[0x18];
u16 lbl_1_bss_40C; /* size 0x2 */
u8 lbl_1_bss_40E[0x18];
MDMIC_PLAYER_REC lbl_1_bss_426[8]; /* size 0x50 */
s8 lbl_1_bss_476[0x8];
u8 lbl_1_bss_47E[0xEC];
s16 lbl_1_bss_56A[45]; /* size 0x5A */
u8 lbl_1_bss_5C4[0x9C];
MDMICSLOT lbl_1_bss_660[32]; /* size 0x200 */
void *lbl_1_bss_860; /* size 0x4 */
f32 lbl_1_bss_864; /* size 0x4 */
f32 lbl_1_bss_868; /* size 0x4 */
u8 lbl_1_bss_86C[0x30];
s16 lbl_1_bss_89C[44]; /* size 0x58 */


/* Functions, in address order. Arg names are placeholders; see the notes. */
/* 0x00000, 156 bytes */ void fn_1_0(s16 cueIndex);
/* 0x0009C, 120 bytes */ void fn_1_9C(s32 dataNo);
/* 0x00114, 256 bytes */ void fn_1_114(void);
/* 0x00214, 124 bytes */ void fn_1_214(void);
/* 0x00290, 180 bytes */ void fn_1_290(void);
/* 0x00344, 56 bytes */ void fn_1_344(void);
/* 0x0037C, 204 bytes */ void fn_1_37C(void);
/* 0x00448, 4 bytes */ void fn_1_448(void);
/* 0x0044C, 508 bytes */ void fn_1_44C(void);
/* 0x00648, 948 bytes */ void fn_1_648(void);
/* 0x009FC, 664 bytes */ void fn_1_9FC(void);
/* 0x00C94, 36 bytes */ void fn_1_C94(void);
/* 0x00CB8, 148 bytes */ void fn_1_CB8(void);
/* 0x00D4C, 164 bytes */ void fn_1_D4C(void);
/* 0x00DF0, 116 bytes */ void fn_1_DF0(s16 grpNo, HuVecF *pos, s16 *prio);
/* 0x00E64, 216 bytes */ void fn_1_E64(s16 keyA, s16 keyB, s16 value, f32 fA, f32 fB);
/* 0x00F3C, 124 bytes */ void fn_1_F3C(s16 keyA, s16 keyB);
/* 0x00FB8, 72 bytes */ void fn_1_FB8(void);
/* 0x01000, 304 bytes */ void fn_1_1000(OMOBJ *obj);
/* 0x01130, 84 bytes */ void fn_1_1130(OMOBJ *obj);
/* 0x01184, 964 bytes */ void fn_1_1184(void);
/* 0x01548, 232 bytes */ void fn_1_1548(OMOBJ *obj);
/* 0x01630, 212 bytes */ void fn_1_1630(s16 arg);
/* 0x01704, 364 bytes */ void fn_1_1704(OMOBJ *obj);
/* 0x01870, 320 bytes */ void fn_1_1870(s16 arg);
/* 0x019B0, 604 bytes */ void fn_1_19B0(u8 flags, s16 slot, f32 cx, f32 cy, f32 dx, f32 dy);
/* 0x01C0C, 112 bytes */ void fn_1_1C0C(void);
/* 0x01C7C, 408 bytes */ void fn_1_1C7C(void);
/* 0x01E14, 80 bytes */ void fn_1_1E14(f32 value);
/* 0x01E64, 196 bytes */ void fn_1_1E64(void);
/* 0x01F28, 132 bytes */ void fn_1_1F28(void);
/* 0x01FAC, 288 bytes */ typedef struct MdpartySprXform_s {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float scale;
} MDPARTY_SPRXFORM;

void fn_1_1FAC(void);
/* 0x020CC, 340 bytes */ void fn_1_20CC(s16 flag);
/* 0x02220, 880 bytes */ void fn_1_2220(s32 arg1, s32 arg2, s32 arg3, s32 arg4);
/* 0x02590, 340 bytes */ void fn_1_2590(MDMIC_PLAYER_REC *rec);
/* 0x026E4, 164 bytes */ void fn_1_26E4(MDMIC_PLAYER_REC *rec);
/* 0x02788, 220 bytes */ void fn_1_2788(MDMIC_PLAYER_REC *rec, s8 sel);
/* 0x02864, 1348 bytes */ void fn_1_2864(void);
/* 0x02DA8, 116 bytes */ void fn_1_2DA8(void);
/* 0x02E1C, 1212 bytes */ void fn_1_2E1C(f32 farg1, f32 farg2);
/* 0x032D8, 176 bytes */ void fn_1_32D8(s16 index, s32 unusedArg, s8 flag);
/* 0x03388, 304 bytes */ void fn_1_3388(void);
/* 0x034B8, 164 bytes */ void fn_1_34B8(s16 show, u32 messNum);
/* 0x0355C, 1564 bytes */ void fn_1_355C(f32 farg1, f32 farg2);
/* 0x03B78, 264 bytes */ void fn_1_3B78(OMOBJ *obj);
/* 0x03C80, 236 bytes */ void fn_1_3C80(s16 grpNo, HuVecF *pos, s16 flag);
/* 0x03D6C, 192 bytes */ void fn_1_3D6C(s16 grpNo, s16 memberA, s16 memberB);
/* 0x03E2C, 420 bytes */ void fn_1_3E2C(s16 grpNo, s16 memberNo, f32 x, f32 y, f32 scale, s16 valueNo);
/* 0x03FD0, 156 bytes */ void fn_1_3FD0(s16 slot, s16 keyB);
/* 0x0406C, 72 bytes */ void fn_1_406C(void);
/* 0x040B4, 164 bytes */ void fn_1_40B4(s16 slot, s16 prio);
/* 0x04158, 76 bytes */ void fn_1_4158(s16 index, s16 memberNo, s16 bank);
/* 0x041A4, 1316 bytes */ void fn_1_41A4(s16 index, s16 time, s16 dur, HuVecF *start, HuVecF *via, HuVecF *end);
/* 0x046C8, 40 bytes */ void fn_1_46C8(s16 mtnNo);
/* 0x046F0, 56 bytes */ s32 fn_1_46F0(void);
/* 0x04728, 148 bytes */ void fn_1_4728(OMOBJFUNC callback);
/* 0x047BC, 176 bytes */ void fn_1_47BC(void);
/* 0x0486C, 612 bytes */ void fn_1_486C(s16 mode);
/* 0x04AD0, 584 bytes */ void fn_1_4AD0(s32 arg1);
/* 0x04D18, 100 bytes */ void fn_1_4D18(s16 flag);
/* 0x04D7C, 264 bytes */ void fn_1_4D7C(OMOBJ *obj);
/* 0x04E84, 164 bytes */ void fn_1_4E84(void);
/* 0x04F28, 136 bytes */ void fn_1_4F28(OMOBJ *obj);
/* 0x04FB0, 152 bytes */ void fn_1_4FB0(s16 mtnIdx, f32 shiftEnd, u32 attr, s16 nextIdx);
/* 0x05048, 188 bytes */ void fn_1_5048(s16 type);
/* 0x05104, 556 bytes */ void fn_1_5104(s32 arg1);
/* 0x05330, 168 bytes */ void fn_1_5330(s16 mode);
/* 0x053D8, 1556 bytes */ void fn_1_53D8(s32 arg1, s32 arg2, s32 arg3, f32 farg1);
/* 0x059EC, 1072 bytes */ void fn_1_59EC(void);
/* 0x05E1C, 1428 bytes */ void fn_1_5E1C(s32 arg1);
/* 0x063B0, 636 bytes */ void fn_1_63B0(s16 mode);
/* 0x0662C, 1252 bytes */ void fn_1_662C(s32 arg1, s32 arg2);
/* 0x06B10, 108 bytes */ void fn_1_6B10(void);
/* 0x06B7C, 948 bytes */ void fn_1_6B7C(HU3D_MODEL *model, Mtx *mtx);
/* 0x06F30, 280 bytes */ void fn_1_6F30(void);
/* 0x07048, 248 bytes */ void fn_1_7048(void);
/* 0x07140, 4 bytes */ void fn_1_7140(void);
/* 0x07144, 784 bytes */ void fn_1_7144(void);
/* 0x07454, 2080 bytes */ void fn_1_7454(void);
/* 0x07C74, 308 bytes */ void ObjectSetup(void);
/* 0x07E48, 3652 bytes */ void fn_1_7E48(s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
/* 0x08C8C, 2936 bytes */ s16 fn_1_8C8C(OMOBJ *obj, s16 step);
/* 0x09804, 3360 bytes */ void fn_1_9804(s32 arg1);
/* 0x0A524, 148 bytes */ void fn_1_A524(void);
/* 0x0A5B8, 164 bytes */ void fn_1_A5B8(OMOBJ *obj);
/* 0x0A65C, 260 bytes */ void fn_1_A65C(s32 arg1);
/* 0x0A760, 732 bytes */ void fn_1_A760(s32 arg1);
/* 0x0AA3C, 132 bytes */ void fn_1_AA3C(s32 arg1);
/* 0x0AAC0, 104 bytes */ void fn_1_AAC0(OMOBJ *obj);
/* 0x0AB28, 5264 bytes */ s16 fn_1_AB28(OMOBJ *obj, s16 step);
/* 0x0BFB8, 700 bytes */ void fn_1_BFB8(OMOBJ *obj);
/* 0x0C274, 56 bytes */ void fn_1_C274(OMOBJ *obj);
/* 0x0C2AC, 164 bytes */ void fn_1_C2AC(s32 arg1);
/* 0x0C350, 388 bytes */ void fn_1_C350(s32 arg1, f32 farg1, f32 farg2);
/* 0x0C4D4, 200 bytes */ void fn_1_C4D4(s32 arg1);
/* 0x0C59C, 104 bytes */ void fn_1_C59C(OMOBJ *obj);
/* 0x0C604, 324 bytes */ void fn_1_C604(s32 arg1);
/* 0x0C748, 688 bytes */ s16 fn_1_C748(OMOBJ *obj, s16 step);
/* 0x0C9F8, 104 bytes */ void fn_1_C9F8(OMOBJ *obj);
/* 0x0CA60, 324 bytes */ void fn_1_CA60(s32 arg1);
/* 0x0CBA4, 104 bytes */ void fn_1_CBA4(OMOBJ *obj);
/* 0x0CC0C, 9956 bytes */ void fn_1_CC0C(s32 arg1, s32 arg2);
/* 0x0F2F0, 372 bytes */ void fn_1_F2F0(s32 arg1, f32 farg1, f32 farg2);
/* 0x0F464, 2292 bytes */ void fn_1_F464(OMOBJ *obj);
/* 0x0FD58, 124 bytes */ void fn_1_FD58(void);
/* 0x0FDD4, 236 bytes */ void fn_1_FDD4(void);
/* 0x0FEC0, 224 bytes */ void fn_1_FEC0(void);
/* 0x0FFA0, 168 bytes */ void fn_1_FFA0(void *arg1, s32 arg2);
/* 0x10048, 9068 bytes */ s16 fn_1_10048(OMOBJ *obj, s16 step);
/* 0x123B4, 4272 bytes */ void fn_1_123B4(s32 arg1, s32 arg2);
/* 0x13464, 484 bytes */ void fn_1_13464(s32 arg1, void *arg2);
/* 0x13648, 340 bytes */ void fn_1_13648(s32 arg1);
/* 0x1379C, 332 bytes */ void fn_1_1379C(s32 arg1);
/* 0x138E8, 324 bytes */ void fn_1_138E8(s32 arg1);
/* 0x13A2C, 104 bytes */ void fn_1_13A2C(OMOBJ *obj);
/* 0x13A94, 156 bytes */ void fn_1_13A94(s32 arg1);
/* 0x13B30, 3000 bytes */ void fn_1_13B30(s32 arg1);
/* 0x146E8, 1364 bytes */ void fn_1_146E8(s32 arg1);
/* 0x14C3C, 400 bytes */ void fn_1_14C3C(s32 arg1);
/* 0x14DCC, 84 bytes */ void fn_1_14DCC(OMOBJ *obj);
/* 0x14E20, 276 bytes */ void fn_1_14E20(s32 arg1);
/* 0x14F34, 2136 bytes */ void fn_1_14F34(s32 arg1);
/* 0x1578C, 1304 bytes */ void fn_1_1578C(s32 arg1);
/* 0x15CA4, 344 bytes */ void fn_1_15CA4(s32 arg1);
/* 0x15DFC, 556 bytes */ void fn_1_15DFC(void);
/* 0x16028, 184 bytes */ void fn_1_16028(s32 arg1);
/* 0x160E0, 284 bytes */ void fn_1_160E0(void);
/* 0x161FC, 584 bytes */ void fn_1_161FC(f32 farg1, f32 farg2);
/* 0x16444, 1032 bytes */ void fn_1_16444(void);
/* 0x1684C, 1308 bytes */ void fn_1_1684C(s32 arg1);
/* 0x16D68, 10316 bytes */ void fn_1_16D68(void);
/* 0x195B4, 1536 bytes */ void fn_1_195B4(s32 arg1);
/* 0x19BB4, 1580 bytes */ void fn_1_19BB4(s32 arg1);
/* 0x1A1E0, 816 bytes */ void fn_1_1A1E0(s32 arg1);
/* 0x1A510, 1576 bytes */ void fn_1_1A510(s32 arg1);
/* 0x1AB38, 2364 bytes */ void fn_1_1AB38(void);
/* 0x1B474, 620 bytes */ void fn_1_1B474(void);
/* 0x1B6E0, 1616 bytes */ void fn_1_1B6E0(void);
/* 0x1BD30, 92 bytes */ f32 fn_1_1BD30(f32 start, f32 middle, f32 end, f32 time);
/* 0x1BD8C, 136 bytes */ f32 fn_1_1BD8C(s16 n, f32 a, f32 b);
/* 0x1BE14, 68 bytes */ f32 fn_1_1BE14(f32 start, f32 end, f32 time, f32 duration);
/* 0x1BE58, 232 bytes */ f32 fn_1_1BE58(f32 start, f32 end, f32 time, f32 duration);
/* 0x1BF40, 220 bytes */ f32 fn_1_1BF40(f32 start, f32 end, f32 time, f32 duration);
/* 0x1C01C, 220 bytes */ f32 fn_1_1C01C(f32 start, f32 end, f32 time, f32 duration);
/* 0x1C0F8, 248 bytes */ f32 fn_1_1C0F8(f32 start, f32 end, f32 time, f32 duration);
/* 0x1C1F0, 252 bytes */ void fn_1_1C1F0(s16 *list, s16 num);
/* 0x1C2EC, 756 bytes */ void fn_1_1C2EC(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
/* 0x1C5E0, 972 bytes */ void fn_1_1C5E0(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
/* 0x1C9AC, 324 bytes */ void fn_1_1C9AC(HU3D_MODELID model, float rotY);
/* 0x1CAF0, 1056 bytes */ void fn_1_1CAF0(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY);
/* 0x1CF10, 1288 bytes */ void fn_1_1CF10(s32 arg1, s32 arg2, s32 arg3, s32 arg4, f32 farg1, f32 farg2, f32 farg3);
/* 0x1D418, 104 bytes */ void fn_1_1D418(s16 index);
/* 0x1D480, 104 bytes */ void fn_1_1D480(s16 index);
/* 0x1D4E8, 136 bytes */ void fn_1_1D4E8(s32 arg1);
/* 0x1D570, 176 bytes */ void fn_1_1D570(s32 arg1, s32 arg2, s32 arg3);
/* 0x1D620, 204 bytes */ void fn_1_1D620(s32 arg1, s32 arg2, s32 arg3, s32 arg4);
/* 0x1D6EC, 104 bytes */ void fn_1_1D6EC(s16 index, u32 messNum, s16 insertMesNo);
/* 0x1D754, 400 bytes */ void fn_1_1D754(s16 mode, s16 pad);
/* 0x1D8E4, 100 bytes */ void fn_1_1D8E4(s16 prio);
/* 0x1D948, 124 bytes */ void fn_1_1D948(s16 index, s16 x, s16 y, s16 w, s16 h);
/* 0x1D9C4, 440 bytes */ void fn_1_1D9C4(s16 prio);
/* 0x1DB7C, 216 bytes */ void fn_1_1DB7C(s32 arg1, s32 arg2);
/* 0x1DC54, 148 bytes */ void fn_1_1DC54(void);
/* 0x1DCE8, 320 bytes */ void fn_1_1DCE8(s32 arg1);
/* 0x1DE28, 200 bytes */ void fn_1_1DE28(void);
/* 0x1DEF0, 172 bytes */ void fn_1_1DEF0(void);
/* 0x1DF9C, 200 bytes */ void fn_1_1DF9C(s32 arg1, s32 arg2);
/* 0x1E064, 516 bytes */ void fn_1_1E064(s32 arg1, s32 arg2, s32 arg3, s32 arg4);
/* 0x1E268, 456 bytes */ void fn_1_1E268(s32 arg1, s32 arg2, s32 arg3);
/* 0x1E430, 392 bytes */ void fn_1_1E430(void);
/* 0x1E5B8, 276 bytes */ void fn_1_1E5B8(s32 arg1, s32 arg2);
/* 0x1E6CC, 2672 bytes */ void fn_1_1E6CC(s32 arg1, s32 arg2);
/* 0x1F13C, 1612 bytes */ void fn_1_1F13C(s32 arg1, s32 arg2, s32 arg3, s32 arg4);
/* 0x1F788, 88 bytes */ void fn_1_1F788(void);
/* 0x1F7E0, 136 bytes */ void fn_1_1F7E0(s16 arg);
/* 0x1F868, 92 bytes */ void fn_1_1F868(f32 farg1);


/* 0x07DA8 _prolog: run the constructors, then ObjectSetup. Returns 0. */
int _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

/* 0x07DFC _epilog: run the destructors. */
void _epilog(void)
{
    const VoidFunc *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

void fn_1_A5B8(OMOBJ *obj)
{
    s16 i;
    OMOBJ *scr;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D4[i] = 0;
        HuSprAttrSet(lbl_1_bss_56A[32], i, 4);
    }
    obj->objFunc = NULL;
    scr = lbl_1_bss_18;
    scr->mtnId[0] = 1;
}

/* 0x07C74 fn_1_7C74 (named ObjectSetup): module setup. Logs, saves the overlay event and status,
 * frees the six cached data directories, then runs the main setup fn_1_7454. */
void ObjectSetup(void)
{
    s16 i;

    OSReport(lbl_1_data_3D0);
    OSReport(lbl_1_data_4D5);
    OSReport(lbl_1_data_3D0);
    lbl_1_bss_0 = omovlevtno;
    lbl_1_bss_4 = omovlstat;
    if (lbl_1_bss_0 == 0) {
        GWMgPlayNumSet(0);
    }
    CharDataClose(-1);
    for (i = 0; i < 6; i++) {
        if (lbl_1_data_3C8[i] != 0) {
            HuARDirFree(lbl_1_data_3C8[i]);
        }
    }
    lbl_1_bss_2A[0] = 0;
    OSReport(lbl_1_data_3D0);
    HuAMemDump();
    OSReport(lbl_1_data_3D0);
    fn_1_7454();
}

/* 0x0AAC0 fn_1_AAC0: object callback. Once fn_1_8C8C reports step 3 done, clears the callback and
 * sets the first motion flag of the script object in lbl_1_bss_18. */
void fn_1_AAC0(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_8C8C(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* 0x0C59C fn_1_C59C: object callback. Once fn_1_AB28 reports step 2 done, clears the callback and
 * sets the first motion flag of the script object in lbl_1_bss_18. */
void fn_1_C59C(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_AB28(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* 0x0C9F8 fn_1_C9F8: object callback. Once fn_1_C748 reports step 0 done, clears the callback and
 * sets the first motion flag of the script object in lbl_1_bss_18. */
void fn_1_C9F8(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_C748(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* 0x0CBA4 fn_1_CBA4: object callback. Once fn_1_C748 reports step 3 done, clears the callback and
 * sets the first motion flag of the script object in lbl_1_bss_18. */
void fn_1_CBA4(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_C748(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* 0x13A2C fn_1_13A2C: object callback. Once fn_1_10048 reports step 3 done, clears the callback and
 * sets the first motion flag of the script object in lbl_1_bss_18. */
void fn_1_13A2C(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_10048(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* 0x00000 fn_1_0: plays sound effect cueIndex from the table lbl_1_rodata_10. */
void fn_1_0(s16 cueIndex)
{
    MDMIC_SE_TABLE table = *(const MDMIC_SE_TABLE *) lbl_1_rodata_10;

    HuAudFXPlay(table.value[cueIndex]);
}

/* 0x00114 fn_1_114: child process started by fn_1_214: loads character motion and data directories, then dumps memory. */
void fn_1_114(void)
{
    s16 i;
    s16 readNo;
    s32 dataNo;

    for (i = 0; i < 8; i++) {
        CharMotionInitAsync(GwPlayer[i].charNo);
    }
    dataNo = lbl_1_data_3C8[(s8) lbl_1_bss_476[0]];
    readNo = HuDataDirReadAsync(dataNo);
    while (HuDataGetAsyncStat(readNo) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNo);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNo);
    lbl_1_bss_2A[0] = 1;
    OSReport(lbl_1_data_3D0);
    HuAMemDump();
    OSReport(lbl_1_data_3D0);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* 0x00290 fn_1_290: releases character data and the six cached directories (teardown mirror of ObjectSetup). */
void fn_1_290(void)
{
    s16 i;

    CharDataClose(-1);
    for (i = 0; i < 6; i++) {
        if (lbl_1_data_3C8[i] != 0) {
            HuARDirFree(lbl_1_data_3C8[i]);
        }
    }
    lbl_1_bss_2A[0] = 0;
    OSReport(lbl_1_data_3D0);
    HuAMemDump();
    OSReport(lbl_1_data_3D0);
}

/* 0x0037C fn_1_37C: reads save flags 1 to 3 into lbl_1_bss_2B..2D and sets the two lbl_1_data_406 bytes. */
void fn_1_37C(void)
{
    lbl_1_bss_2B[0] = 0;
    lbl_1_bss_2C[0] = 0;
    lbl_1_bss_2D[0] = 0;
    lbl_1_data_406[0] = 1;
    lbl_1_data_406[1] = 1;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_2B[0] = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_2C[0] = 1;
    }
    if (GWSaveFlagGet(3)) {
        lbl_1_bss_2D[0] = 1;
    }
}

/* 0x0044C fn_1_44C: copies each player's team, COM flags, pad and character into lbl_1_bss_426, then counts
   the players that are not COM-controlled. */
void fn_1_44C(void)
{
    s16 i;

    lbl_1_bss_476[0] = lbl_1_bss_4;
    for (i = 0; i < 8; i++) {
        lbl_1_bss_426[i].team = GwPlayer[i].team;
        lbl_1_bss_426[i].comF = GwPlayer[i].comF;
        lbl_1_bss_426[i].comDif = GwPlayer[i].comDif;
        lbl_1_bss_426[i].padNo = GwPlayer[i].padNo;
        lbl_1_bss_426[i].charNo = GwPlayer[i].charNo;
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_426[i].comF == 0) {
            lbl_1_bss_426[i].count++;
        }
        if (lbl_1_bss_426[i + 4].comF == 0) {
            lbl_1_bss_426[i + 4].count++;
        }
    }
}

/* 0x00648 fn_1_648: mode state setup: clears the save-flag bytes, seeds the eight player records, and when
   lbl_1_bss_0 is 1 copies the player data again (same as fn_1_44C). */
void fn_1_648(void)
{
    s16 i;
    MDMIC_PLAYER_REC *rec;

    lbl_1_bss_2B[0] = 0;
    lbl_1_bss_2C[0] = 0;
    lbl_1_bss_2D[0] = 0;
    lbl_1_data_406[0] = 1;
    lbl_1_data_406[1] = 1;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_2B[0] = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_2C[0] = 1;
    }
    if (GWSaveFlagGet(3)) {
        lbl_1_bss_2D[0] = 1;
    }
    memset(lbl_1_bss_476, 0, sizeof(lbl_1_bss_476));
    memset(lbl_1_bss_426, 0, sizeof(lbl_1_bss_426));
    lbl_1_bss_476[1] = 2;
    rec = lbl_1_bss_426;
    for (i = 0; i < 8; i++) {
        rec->index = (s8) i;
        rec->team = (s8) (i % 4);
        rec->comF = 0;
        rec->comDif = 1;
        rec->padNo = (s8) (i % 4);
        rec->charNo = (s8) i;
        rec->unk06 = 0;
        rec->unk07 = (s8) i;
        rec++;
    }
    if (lbl_1_bss_0 == 1) {
        lbl_1_bss_476[0] = lbl_1_bss_4;
        for (i = 0; i < 8; i++) {
            lbl_1_bss_426[i].team = GwPlayer[i].team;
            lbl_1_bss_426[i].comF = GwPlayer[i].comF;
            lbl_1_bss_426[i].comDif = GwPlayer[i].comDif;
            lbl_1_bss_426[i].padNo = GwPlayer[i].padNo;
            lbl_1_bss_426[i].charNo = GwPlayer[i].charNo;
        }
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_426[i].comF == 0) {
                lbl_1_bss_426[i].count++;
            }
            if (lbl_1_bss_426[i + 4].comF == 0) {
                lbl_1_bss_426[i + 4].count++;
            }
        }
    }
}

/* 0x009FC fn_1_9FC: writes the player records back into GwPlayer and GwPlayerConf, then sets the bit for
   lbl_1_bss_476[0] in GwCommon (byte 0x488). */
void fn_1_9FC(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        GwPlayer[i].team = lbl_1_bss_426[i].team;
        GwPlayer[i].comF = lbl_1_bss_426[i].comF;
        GwPlayer[i].comDif = lbl_1_bss_426[i].comDif;
        GwPlayer[i].charNo = lbl_1_bss_426[i].charNo;
        GwPlayer[i].padNo = lbl_1_bss_426[i].padNo;
    }
    for (i = 0; i < 8; i++) {
        GwPlayerConf[i].grp = lbl_1_bss_426[i].team;
        GwPlayerConf[i].iscom = lbl_1_bss_426[i].comF;
        GwPlayerConf[i].dif = lbl_1_bss_426[i].comDif;
        GwPlayerConf[i].charNo = lbl_1_bss_426[i].charNo;
        GwPlayerConf[i].padNo = lbl_1_bss_426[i].padNo;
    }
    GwCommon.unk487[1] = (u8) (GwCommon.unk487[1] | (1 << lbl_1_bss_476[0]));
}

/* 0x00CB8 fn_1_CB8: creates the infinite, static 3D light with constant position, direction and white color. */
void fn_1_CB8(void)
{
    HU3D_LIGHTID lightId;

    lightId = Hu3DGLightCreate(lbl_1_rodata_40, lbl_1_rodata_44, lbl_1_rodata_44, lbl_1_rodata_40,
                               lbl_1_rodata_48, lbl_1_rodata_48, 255, 255, 255);
    Hu3DGLightInfinitytSet(lightId);
    Hu3DGLightStaticSet(lightId, 1);
}

/* 0x00D4C fn_1_D4C: creates the 3D shadow (fov, near, far from the rodata) and sets its camera vectors. */
void fn_1_D4C(void)
{
    MDMIC_VEC_SET vecs = *(const MDMIC_VEC_SET *) lbl_1_rodata_4C;

    Hu3DShadowCreate(lbl_1_rodata_70, lbl_1_rodata_74, lbl_1_rodata_78);
    Hu3DShadowPosSet(&vecs.vec[0], &vecs.vec[1], &vecs.vec[2]);
}

/* 0x00E64 fn_1_E64: finds the slot for keyA and keyB, or the first free slot, and stores the entry there.
   Does nothing when no slot matches and none is free. */
void fn_1_E64(s16 keyA, s16 keyB, s16 value, f32 fA, f32 fB)
{
    s16 i;
    MDMICSLOT *slot;

    i = 0;
    slot = lbl_1_bss_660;
    for (; i < 32; i++, slot++) {
        if (slot->active != 0 && slot->keyA == keyA && slot->keyB == keyB) {
            break;
        }
    }
    if (i == 32) {
        i = 0;
        slot = lbl_1_bss_660;
        for (; i < 32; i++, slot++) {
            if (slot->active == 0) {
                break;
            }
        }
        if (i == 32) {
            return;
        }
    }
    slot->active = 1;
    slot->fA = fA;
    slot->fB = fB;
    slot->value = value;
    slot->keyA = keyA;
    slot->keyB = keyB;
}

/* 0x00448 fn_1_448: empty. */
void fn_1_448(void)
{
}

/* 0x00344 fn_1_344: waits a frame at a time until the byte in lbl_1_bss_2A is set. */
void fn_1_344(void)
{
    do {
        HuPrcVSleep();
    } while ((s8)lbl_1_bss_2A[0] == 0);
}

/* 0x07140 fn_1_7140: empty. */
void fn_1_7140(void)
{
}

/* 0x00C94 fn_1_C94: creates the 3D camera with bit 1. */
void fn_1_C94(void)
{
    Hu3DCameraCreate(1);
}

/* 0x046C8 fn_1_46C8: sets the first motion number of the script object in lbl_1_bss_18. */
void fn_1_46C8(s16 mtnNo)
{
    OMOBJ *script = lbl_1_bss_18;

    script->mtnId[0] = mtnNo;
}

/* 0x046F0 fn_1_46F0: returns 1 once the script object's work[0] has reached 10, else 0. */
s32 fn_1_46F0(void)
{
    OMOBJ *script = lbl_1_bss_18;

    if (script->work[0] >= 10) {
        return 1;
    }
    return 0;
}

/* 0x00214 fn_1_214: resets the byte in lbl_1_bss_2A, closes directory 0xB3, starts fn_1_114 as a
 * child process of lbl_1_bss_8, then logs a memory dump. */
void fn_1_214(void)
{
    lbl_1_bss_2A[0] = 0;
    HuDataDirClose(0xB30000);
    HuPrcChildCreate(fn_1_114, 0x100, 0x4000, 0, lbl_1_bss_8);
    OSReport(lbl_1_data_3D0);
    HuAMemDump();
    OSReport(lbl_1_data_3D0);
}

/* 0x0009C fn_1_9C: reads a data directory asynchronously, waits for it, moves it to ARAM, waits for
 * the DMA, then closes the directory. */
void fn_1_9C(s32 dataNo)
{
    s16 stat;

    stat = HuDataDirReadAsync(dataNo);
    while (HuDataGetAsyncStat(stat) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNo);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNo);
}

/* 0x00DF0 fn_1_DF0: copies the position of sprite group grpNo to pos and, if prio is given, the
 * priority of the group's first sprite. Offsets come from the HuSprGroup and HuSprite headers. */
void fn_1_DF0(s16 grpNo, HuVecF *pos, s16 *prio)
{
    HUSPR_GROUP *grp;
    HUSPRITE *sp;

    grp = &HuSprGrpData[grpNo];
    sp = &HuSprData[*grp->sprId];
    pos->x = grp->pos.x;
    pos->y = grp->pos.y;
    pos->z = grp->scale.x;
    if (prio) {
        *prio = sp->prio;
    }
}

/* 0x00F3C fn_1_F3C: clears the active flag of every slot whose two keys match. */
void fn_1_F3C(s16 keyA, s16 keyB)
{
    MDMICSLOT *slot;
    s16 i;

    for (i = 0, slot = lbl_1_bss_660; i < 0x20; i++, slot++) {
        if (slot->active != 0 && slot->keyA == keyA && slot->keyB == keyB) {
            slot->active = 0;
        }
    }
}

/* 0x00FB8 fn_1_FB8: clears the active flag of every slot. */
void fn_1_FB8(void)
{
    MDMICSLOT *slot;
    s16 i;

    for (i = 0, slot = lbl_1_bss_660; i < 0x20; i++, slot++) {
        slot->active = 0;
    }
}

/* 0x01130 fn_1_1130: clears every slot, then installs fn_1_1000 as the callback of obj. */
void fn_1_1130(OMOBJ *obj)
{
    MDMICSLOT *slot;
    s16 i;

    for (i = 0, slot = lbl_1_bss_660; i < 0x20; i++, slot++) {
        slot->active = 0;
    }
    obj->objFunc = fn_1_1000;
}

/* 0x019B0 fn_1_19B0: when slot is not -1, reads the position of group lbl_1_bss_56A[slot]. For each
 * bit of flags, marks member i active (lbl_1_bss_3D4[i] = 1), shows it on lbl_1_bss_56A[32] and places
 * it around (cx, cy): member 0 above, 1 below, 2 left, 3 right, offset by dy or dx. */
void fn_1_19B0(u8 flags, s16 slot, f32 cx, f32 cy, f32 dx, f32 dy)
{
    HuVecF pos = { 0.0f, 0.0f, 0.0f };
    s16 i;

    if (slot != -1) {
        fn_1_DF0(lbl_1_bss_56A[slot], &pos, NULL);
    }
    for (i = 0; i < 4; i++) {
        if (flags & (1 << i)) {
            lbl_1_bss_3D4[i] = 1;
            HuSprAttrReset(lbl_1_bss_56A[32], i, HUSPR_ATTR_DISPOFF);
            if (i == 0) {
                HuSprPosSet(lbl_1_bss_56A[32], 0, pos.x + cx, pos.y + cy - dy);
            }
            if (i == 1) {
                HuSprPosSet(lbl_1_bss_56A[32], 1, pos.x + cx, dy + (pos.y + cy));
            }
            if (i == 2) {
                HuSprPosSet(lbl_1_bss_56A[32], 2, (pos.x + cx) - dx, pos.y + cy);
            }
            if (i == 3) {
                HuSprPosSet(lbl_1_bss_56A[32], 3, dx + (pos.x + cx), pos.y + cy);
            }
        }
    }
}

/* 0x01C0C fn_1_1C0C: for the first four members of group lbl_1_bss_56A[32], clears the entries of
 * lbl_1_bss_3D4 and sets attribute 4 on each member. */
void fn_1_1C0C(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D4[i] = 0;
        HuSprAttrSet(lbl_1_bss_56A[32], i, 4);
    }
}

/* 0x01C7C fn_1_1C7C: reads the pad's stick-down bits in order 0x8, 0x4, 0x1, 0x2. */
void fn_1_1C7C(void)
{
    if (HuPadDStkDown[0] & 0x8) {
        lbl_1_bss_3C4[0] = lbl_1_rodata_AC * lbl_1_bss_3C0;
        if (lbl_1_bss_3D4[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & 0x4) {
        lbl_1_bss_3C4[1] = lbl_1_rodata_AC * lbl_1_bss_3C0;
        if (lbl_1_bss_3D4[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & 0x1) {
        lbl_1_bss_3C4[2] = lbl_1_rodata_AC * lbl_1_bss_3C0;
        if (lbl_1_bss_3D4[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & 0x2) {
        lbl_1_bss_3C4[3] = lbl_1_rodata_AC * lbl_1_bss_3C0;
        if (lbl_1_bss_3D4[0] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

/* 0x01E14 fn_1_1E14: stores value in lbl_1_bss_3C0 and in the four lbl_1_bss_3C4 slots. */
void fn_1_1E14(f32 value)
{
    s16 i;

    lbl_1_bss_3C0 = value;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3C4[i] = value;
    }
}

/* 0x01E64 fn_1_1E64: for each of the four lbl_1_bss_3C4 slots, folds lbl_1_bss_3C0 into the slot
 * with fn_1_1BD8C(5, slot, lbl_1_bss_3C0), then sets member i of group lbl_1_bss_56A[32] to that
 * value on both axes. */
void fn_1_1E64(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3C4[i] = fn_1_1BD8C(5, lbl_1_bss_3C4[i], lbl_1_bss_3C0);
        HuSprScaleSet(lbl_1_bss_56A[32], i, lbl_1_bss_3C4[i], lbl_1_bss_3C4[i]);
    }
}

/* 0x01F28 fn_1_1F28: clears lbl_1_bss_3D4[i] and sets lbl_1_bss_3C4[i] to lbl_1_rodata_7C for the
 * four slots, then sets lbl_1_bss_3C0 to lbl_1_rodata_7C. */
void fn_1_1F28(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D4[i] = 0;
        lbl_1_bss_3C4[i] = lbl_1_rodata_7C;
    }
    lbl_1_bss_3C0 = lbl_1_rodata_7C;
}

void fn_1_1FAC(void)
{
    MDPARTY_SPRXFORM xf;
    s16 i;
    float x;
    float y;
    for (i = 0; i < 8; i++) {
        fn_1_DF0(lbl_1_bss_56A[4 + i], (HuVecF *)(&xf), NULL);
        x = xf.x;
        y = xf.y - 26.0f;
        HuSprPosSet(lbl_1_bss_56A[33], i, x, y);
    }
}

/* 0x020CC fn_1_20CC: on flag 0, sets display-off on the eight members of lbl_1_bss_56A[33]. Otherwise
 * clears display-off on the first count members (4, or 8 when lbl_1_bss_476[1] is 2) and sets each
 * member's bank from lbl_1_data_316 by the index in its player record. */
void fn_1_20CC(s16 flag)
{
    MDMIC_PLAYER_REC *rec;
    s16 count;
    s16 i;

    count = 4;
    rec = lbl_1_bss_426;
    if (lbl_1_bss_476[1] == 2) {
        count = 8;
    }
    if (flag == 0) {
        for (i = 0; i < 8; i++) {
            HuSprAttrSet(lbl_1_bss_56A[33], i, HUSPR_ATTR_DISPOFF);
        }
    } else {
        for (i = 0; i < count; i++, rec++) {
            HuSprAttrReset(lbl_1_bss_56A[33], i, HUSPR_ATTR_DISPOFF);
            if (lbl_1_bss_476[1] == 2) {
                HuSprBankSet(lbl_1_bss_56A[33], i, lbl_1_data_316[1][rec->index]);
            } else {
                HuSprBankSet(lbl_1_bss_56A[33], i, lbl_1_data_316[0][rec->index]);
            }
        }
    }
}

/* 0x02590 fn_1_2590: sets up the member of group lbl_1_bss_56A[index + 35] for one player record.
 * Members 2 and 3 lose display-off and get fixed positions, and member index + 8 of
 * lbl_1_bss_56A[33] gets the bank from comDif + 13. */
void fn_1_2590(MDMIC_PLAYER_REC *rec)
{
    s16 slot;
    s16 bankGrp;
    volatile s16 unused;

    slot = rec->index + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 33;
    HuSprAttrReset(lbl_1_bss_56A[slot], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(lbl_1_bss_56A[slot], 3, HUSPR_ATTR_DISPOFF);
    HuSprPosSet(lbl_1_bss_56A[slot], 2, lbl_1_rodata_B8, lbl_1_rodata_BC);
    HuSprPosSet(lbl_1_bss_56A[slot], 3, lbl_1_rodata_C0, lbl_1_rodata_BC);
    HuSprBankSet(lbl_1_bss_56A[bankGrp], rec->index + 8, rec->comDif + 13);
}

/* 0x026E4 fn_1_26E4: sets display-off on members 2 and 3 of group lbl_1_bss_56A[index + 35] for one
 * player record. Like fn_1_2590, the original keeps two dead stack stores (charNo + 18 and 33); the
 * volatile locals reproduce them so the frame matches. */
void fn_1_26E4(MDMIC_PLAYER_REC *rec)
{
    s16 slot;
    volatile s16 charTmp;
    volatile s16 grpTmp;

    slot = rec->index + 0x23;
    charTmp = rec->charNo + 0x12;
    grpTmp = 33;
    HuSprAttrSet(lbl_1_bss_56A[slot], 2, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(lbl_1_bss_56A[slot], 3, HUSPR_ATTR_DISPOFF);
}

/* 0x02788 fn_1_2788: sets member index + 8 of lbl_1_bss_56A[33] to the bank from comDif + 13, plays
 * SE 0x25, then stores lbl_1_rodata_AC in the float of lbl_1_bss_380[index] picked by sel (0 is a, 1 is b).
 * Like fn_1_26E4, the original keeps two dead stack stores (index + 35 and charNo + 18); the volatile
 * locals reproduce them so the frame matches. */
void fn_1_2788(MDMIC_PLAYER_REC *rec, s8 sel)
{
    volatile s16 slotTmp;
    volatile s16 charTmp;
    s16 grp;

    slotTmp = rec->index + 0x23;
    charTmp = rec->charNo + 0x12;
    grp = 33;
    HuSprBankSet(lbl_1_bss_56A[grp], rec->index + 8, rec->comDif + 13);
    HuAudFXPlay(0x25);
    (&lbl_1_bss_380[rec->index].a)[sel] = lbl_1_rodata_AC;
}

/* 0x02864 fn_1_2864: per frame, for each of the eight player records: eases the two scale floats of
 * lbl_1_bss_380[i] toward 1 with fn_1_1BD8C, sets the scale of the record's group (lbl_1_bss_56A[index + 35],
 * members 2 and 3), scales the badge member 8 + index of lbl_1_bss_56A[33] by the larger axis, then sets
 * the two colors of the group's member 0 (rgb from table row) and member 1 (the bump between the from and
 * to colors at time lbl_1_bss_28 over 30 frames). */
void fn_1_2864(void)
{
    s16 i;
    s16 row;
    s32 r;
    s32 g;
    s32 b;
    f32 sx;
    f32 sy;

    for (i = 0; i < 8; i++) {
        sx = lbl_1_bss_380[i].a = fn_1_1BD8C(5, lbl_1_bss_380[i].a, lbl_1_rodata_7C);
        sy = lbl_1_bss_380[i].b = fn_1_1BD8C(5, lbl_1_bss_380[i].b, lbl_1_rodata_7C);
        HuSprScaleSet(lbl_1_bss_56A[0x23 + lbl_1_bss_426[i].index], 2, sx, sx);
        HuSprScaleSet(lbl_1_bss_56A[0x23 + lbl_1_bss_426[i].index], 3, sy, sy);
        if (sx < sy) {
            HuSprScaleSet(lbl_1_bss_56A[33], lbl_1_bss_426[i].index + 8, sy, sy);
        } else {
            HuSprScaleSet(lbl_1_bss_56A[33], lbl_1_bss_426[i].index + 8, sx, sx);
        }
        row = (i % 4) + 2;
        r = lbl_1_data_326[row * 12 + 8];
        g = lbl_1_data_326[row * 12 + 9];
        b = lbl_1_data_326[row * 12 + 10];
        HuSprColorSet(lbl_1_bss_56A[0x23 + lbl_1_bss_426[i].index], 0, r, g, b);
        row = (i % 4) + 2;
        r = fn_1_1BF40(lbl_1_data_326[row * 12 + 0], lbl_1_data_326[row * 12 + 4], lbl_1_bss_28,
                       lbl_1_rodata_70);
        g = fn_1_1BF40(lbl_1_data_326[row * 12 + 1], lbl_1_data_326[row * 12 + 5], lbl_1_bss_28,
                       lbl_1_rodata_70);
        b = fn_1_1BF40(lbl_1_data_326[row * 12 + 2], lbl_1_data_326[row * 12 + 6], lbl_1_bss_28,
                       lbl_1_rodata_70);
        HuSprColorSet(lbl_1_bss_56A[0x23 + lbl_1_bss_426[i].index], 1, r, g, b);
    }
}

/* 0x032D8 fn_1_32D8: sets display-off on members 0 and 1 of group lbl_1_bss_56A[index + 34], then
 * turns member 1 back on when flag is nonzero. */
void fn_1_32D8(s16 index, s32 unusedArg, s8 flag)
{
    s16 grp;

    grp = index + 0x22;
    HuSprAttrSet(lbl_1_bss_56A[grp], 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(lbl_1_bss_56A[grp], 1, HUSPR_ATTR_DISPOFF);
    if (flag != 0) {
        HuSprAttrReset(lbl_1_bss_56A[grp], 1, HUSPR_ATTR_DISPOFF);
    }
}

/* 0x03388 fn_1_3388: builds the screen's message window (lbl_1_data_408) and its sprite group
 * (lbl_1_data_40A). The group gets one sprite loaded from data 0xB30013 and sits at a fixed position. */
void fn_1_3388(void)
{
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *anim;

    lbl_1_data_408 = HuWinExCreateFrame(lbl_1_rodata_DC, lbl_1_rodata_E0, 0xFC, 0x20, -1, 0);
    HuWinBGTPLvlSet(lbl_1_data_408, lbl_1_rodata_40);
    HuWinDispOff(lbl_1_data_408);
    HuWinAttrSet(lbl_1_data_408, 0x4800);
    grp = lbl_1_data_40A = HuSprGrpCreate(5);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB30013, 0x10000000, 2));
    spr = HuSprCreate(anim, 0x1770, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprGrpPosSet(grp, lbl_1_rodata_98, lbl_1_rodata_E4);
    HuSprGrpAttrSet(grp, 4);
}

/* 0x034B8 fn_1_34B8: show is 0 to hide the message window lbl_1_data_408 and set display-off on its sprite
 * group lbl_1_data_40A. Otherwise shows the window, clears display-off on the group, sets message messNum
 * and a speed of 0. */
void fn_1_34B8(s16 show, u32 messNum)
{
    if (show == 0) {
        HuWinDispOff(lbl_1_data_408);
        HuSprGrpAttrSet(lbl_1_data_40A, 4);
    } else {
        HuWinDispOn(lbl_1_data_408);
        HuSprGrpAttrReset(lbl_1_data_40A, 4);
        HuWinMesSet(lbl_1_data_408, messNum);
        HuWinMesSpeedSet(lbl_1_data_408, 0);
    }
}

/* 0x03C80 fn_1_3C80: for group lbl_1_bss_56A[grpNo], when pos is not NULL, moves the group to pos x and y
 * and sets both scale axes to pos z. When flag is not -1, sets display-off on the group if flag is 0,
 * otherwise clears it. */
void fn_1_3C80(s16 grpNo, HuVecF *pos, s16 flag)
{
    if (pos) {
        HuSprGrpPosSet(lbl_1_bss_56A[grpNo], pos->x, pos->y);
        HuSprGrpScaleSet(lbl_1_bss_56A[grpNo], pos->z, pos->z);
    }
    if (flag != -1) {
        if (flag == 0) {
            HuSprGrpAttrSet(lbl_1_bss_56A[grpNo], 4);
        } else {
            HuSprGrpAttrReset(lbl_1_bss_56A[grpNo], 4);
        }
    }
}

/* 0x03D6C fn_1_3D6C: sets display-off on group lbl_1_bss_56A[grpNo], then clears display-off on
 * memberA and memberB when each is not -1. */
void fn_1_3D6C(s16 grpNo, s16 memberA, s16 memberB)
{
    HuSprGrpAttrSet(lbl_1_bss_56A[grpNo], 4);
    if (memberA != -1) {
        HuSprAttrReset(lbl_1_bss_56A[grpNo], memberA, 4);
    }
    if (memberB != -1) {
        HuSprAttrReset(lbl_1_bss_56A[grpNo], memberB, 4);
    }
}

/* 0x03E2C fn_1_3E2C: registers a slot for group lbl_1_bss_56A[grpNo] and member memberNo (keys), with
 * position x and y and value group lbl_1_bss_56A[valueNo]. The slot is an active one with the same keys
 * when it exists, otherwise the first inactive one; nothing is written when all 32 are active. Then
 * scales the group (memberNo -1) or the member to scale on both axes. */
void fn_1_3E2C(s16 grpNo, s16 memberNo, f32 x, f32 y, f32 scale, s16 valueNo)
{
    fn_1_E64(lbl_1_bss_56A[grpNo], memberNo, lbl_1_bss_56A[valueNo], x, y);
    if (memberNo == -1) {
        HuSprGrpScaleSet(lbl_1_bss_56A[grpNo], scale, scale);
    } else {
        HuSprScaleSet(lbl_1_bss_56A[grpNo], memberNo, scale, scale);
    }
}

/* 0x03FD0 fn_1_3FD0: clears the active flag of every slot whose keyA is the group id lbl_1_bss_56A[slot]
   and whose keyB is keyB. */
void fn_1_3FD0(s16 slot, s16 keyB)
{
    MDMICSLOT *entry;
    s16 group;
    s16 i;

    group = lbl_1_bss_56A[slot];
    for (i = 0, entry = lbl_1_bss_660; i < 0x20; i++, entry++) {
        if (entry->active != 0 && entry->keyA == group && entry->keyB == keyB) {
            entry->active = 0;
        }
    }
}

/* 0x0406C fn_1_406C: clears every slot. */
void fn_1_406C(void)
{
    MDMICSLOT *slot;
    s16 i;

    for (i = 0, slot = lbl_1_bss_660; i < 0x20; i++, slot++) {
        slot->active = 0;
    }
}

/* 0x040B4 fn_1_40B4: sets the priority of every sprite of group lbl_1_bss_56A[slot] to prio. */
void fn_1_40B4(s16 slot, s16 prio)
{
    HUSPR_GROUP *grp;
    s16 i;

    grp = &HuSprGrpData[lbl_1_bss_56A[slot]];
    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(lbl_1_bss_56A[slot], i, prio);
    }
}

/* 0x04158 fn_1_4158: sets the bank of member memberNo in the group whose id is lbl_1_bss_56A[index]. */
void fn_1_4158(s16 index, s16 memberNo, s16 bank)
{
    HuSprBankSet(lbl_1_bss_56A[index], memberNo, bank);
}

/* 0x041A4 fn_1_41A4: moves and scales sprite group lbl_1_bss_56A[index] along start -> via (-> end when
   given) at frame time of dur. Without end the path is start -> via; with end it is start -> via -> end. */
void fn_1_41A4(s16 index, s16 time, s16 dur, HuVecF *start, HuVecF *via, HuVecF *end)
{
    HuVecF v;

    if (!end) {
        if (time <= 0) {
            memcpy(&v, start, sizeof(HuVecF));
        } else if (time >= dur) {
            memcpy(&v, via, sizeof(HuVecF));
        } else {
            v.x = fn_1_1BE58(start->x, via->x, time, dur);
            v.y = fn_1_1BE58(start->y, via->y, time, dur);
            v.z = fn_1_1BE58(start->z, via->z, time, dur);
        }
    } else {
        if (time <= 0) {
            memcpy(&v, start, sizeof(HuVecF));
        } else if (time >= dur) {
            memcpy(&v, end, sizeof(HuVecF));
        } else if (time <= dur / 2) {
            v.x = fn_1_1BE58(start->x, via->x, time, dur / 2);
            v.y = fn_1_1BE58(start->y, via->y, time, dur / 2);
            v.z = fn_1_1BE58(start->z, via->z, time, dur / 2);
        } else {
            v.x = fn_1_1BE58(via->x, end->x, time - dur / 2, dur / 2);
            v.y = fn_1_1BE58(via->y, end->y, time - dur / 2, dur / 2);
            v.z = fn_1_1BE58(via->z, end->z, time - dur / 2, dur / 2);
        }
    }
    HuSprGrpPosSet(lbl_1_bss_56A[index], v.x, v.y);
    HuSprGrpScaleSet(lbl_1_bss_56A[index], v.z, v.z);
}

/* 0x063B0 fn_1_63B0: model state machine. Mode 0 sets the attr on the two models in lbl_1_bss_96 and clears
   lbl_1_bss_9A. Otherwise it plays two sounds, resets those two models, sets the flag at +0x58 of the work
   pointer at +0x120 of their Hu3DData record, sets lbl_1_bss_9A, waits a frame, and shifts the lbl_1_bss_C
   models to their motions. Then it sets the attr on lbl_1_bss_10's model, clears objFunc of lbl_1_bss_14,
   sets the attr on the eight model records in lbl_1_bss_A0, and sleeps 300 frames. */
void fn_1_63B0(s16 mode)
{
    HU3D_MODEL *model = NULL;
    void *work = NULL;
    OMOBJ *obj;
    OMOBJ *guide;
    MDMIC_MODEL_REC *rec;
    s16 i;
    s16 j;

    if (mode == 0) {
        Hu3DModelAttrSet(lbl_1_bss_96[0], 1);
        Hu3DModelAttrSet(lbl_1_bss_96[1], 1);
        lbl_1_bss_9A = 0;
    } else {
        HuAudFXPlay(0x38C);
        HuAudFXPlay(0x38F);
        Hu3DModelAttrReset(lbl_1_bss_96[0], 1);
        Hu3DModelAttrReset(lbl_1_bss_96[1], 1);
        model = &Hu3DData[lbl_1_bss_96[0]];
        work = *(void **) ((u8 *) model + 0x120);
        *(s16 *) ((u8 *) work + 0x58) = 1;
        lbl_1_bss_9A = 1;
        HuPrcVSleep();
        obj = lbl_1_bss_C;
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrSet(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], lbl_1_rodata_40, lbl_1_rodata_40, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], lbl_1_rodata_40, lbl_1_rodata_40,
                               HU3D_MOTATTR_LOOP);
        }
        guide = lbl_1_bss_10;
        Hu3DModelAttrSet(guide->mdlId[0], 1);
        lbl_1_bss_14->objFunc = NULL;
        for (j = 0, rec = lbl_1_bss_A0; j < 8; j++, rec++) {
            Hu3DModelAttrSet(rec->modelId, 1);
        }
        HuPrcSleep(300);
    }
}

/* 0x05330 fn_1_5330: on mode 0 clears objFunc of lbl_1_bss_14. Then every model record in lbl_1_bss_A0 gets
   attr 1 set on mode 0 and reset otherwise. */
void fn_1_5330(s16 mode)
{
    MDMIC_MODEL_REC *rec = NULL;
    s16 i;

    if (mode == 0) {
        lbl_1_bss_14->objFunc = NULL;
    }
    for (i = 0, rec = lbl_1_bss_A0; i < 8; i++, rec++) {
        if (mode == 0) {
            Hu3DModelAttrSet(rec->modelId, 1);
        } else {
            Hu3DModelAttrReset(rec->modelId, 1);
        }
    }
}

/* 0x05048 fn_1_5048: plays sound effect 0x347, 0x348 or 0x349 for type 1, 2 or 3, then shifts lbl_1_bss_10's
   model to mtnId[2] over 10 frames (no attr) and installs fn_1_4F28 to wait for the motion to end. */
void fn_1_5048(s16 type)
{
    OMOBJ *obj;

    if (type == 1) {
        HuAudFXPlay(0x347);
    }
    if (type == 2) {
        HuAudFXPlay(0x348);
    }
    if (type == 3) {
        HuAudFXPlay(0x349);
    }
    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], lbl_1_rodata_40, lbl_1_rodata_74, 0);
    obj->work[0] = 0;
    obj->objFunc = fn_1_4F28;
}

/* 0x04FB0 fn_1_4FB0: shifts lbl_1_bss_10's model to motion mtnId[mtnIdx] with the given end time and attr. When
   nextIdx is not -1, stores it in work[0] and installs fn_1_4F28 to wait for the motion to end. */
void fn_1_4FB0(s16 mtnIdx, f32 shiftEnd, u32 attr, s16 nextIdx)
{
    OMOBJ *obj;

    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[mtnIdx], lbl_1_rodata_40, shiftEnd, attr);
    if (nextIdx != -1) {
        obj->work[0] = nextIdx;
        obj->objFunc = fn_1_4F28;
    }
}

/* 0x04F28 fn_1_4F28: once the model's motion has ended, shifts it to the loop motion mtnId[work[0]] over 10
   frames, clears work[0] and objFunc. */
void fn_1_4F28(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], lbl_1_rodata_40, lbl_1_rodata_74, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

/* 0x04E84 fn_1_4E84: starts the walk on lbl_1_bss_10. Sets the second motion (loop, from 0 to 10 frames), the
   motion speed lbl_1_rodata_AC, installs fn_1_4D7C and waits until that callback clears objFunc. */
void fn_1_4E84(void)
{
    OMOBJ *obj;

    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], lbl_1_rodata_40, lbl_1_rodata_74, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], lbl_1_rodata_AC);
    obj->work[0] = 0;
    obj->objFunc = fn_1_4D7C;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
}

/* 0x04D7C fn_1_4D7C: walks the model along the two-point track for 90 frames (time is work[0]), then sets its
   loop motion and clears objFunc. */
void fn_1_4D7C(OMOBJ *obj)
{
    HuVecF track[2] = { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, 800.0f } };

    fn_1_1CAF0(obj->mdlId[0], &track[0], &track[1], (f32) obj->work[0], lbl_1_rodata_100, lbl_1_rodata_70);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], lbl_1_rodata_40, lbl_1_rodata_74, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

/* 0x1CAF0 fn_1_1CAF0: moves model from start to end at time of duration (eased linearly) and turns it toward
   its travel direction; past duration it only turns the model toward rotY. Turns are eased over 10 frames. */
void fn_1_1CAF0(HU3D_MODELID model, HuVecF *start, HuVecF *end, f32 time, f32 duration, f32 rotY)
{
    HuVecF pos;
    HuVecF rot;
    HuVecF newPos;
    HuVecF newRot;
    f32 startX;
    f32 endX;
    f32 startZ;
    f32 endZ;

    if (time <= duration) {
        Hu3DModelPosGet(model, &pos);
        Hu3DModelRotGet(model, &rot);
        endX = end->x;
        startX = start->x;
        if (time <= 0.0f) {
            newPos.x = startX;
        } else if (time >= duration) {
            newPos.x = endX;
        } else {
            newPos.x = startX + (time / duration) * (endX - startX);
        }
        newPos.y = pos.y;
        endZ = end->z;
        startZ = start->z;
        if (time <= 0.0f) {
            newPos.z = startZ;
        } else if (time >= duration) {
            newPos.z = endZ;
        } else {
            newPos.z = startZ + (time / duration) * (endZ - startZ);
        }
        pos.x -= newPos.x;
        pos.z -= newPos.z;
        newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
        if (rot.y - newRot.y > 180.0f) {
            rot.y -= 360.0f;
        } else if (rot.y - newRot.y < -180.0f) {
            rot.y += 360.0f;
        }
        newRot.x = rot.x;
        if (rot.y != newRot.y) {
            newRot.y = (newRot.y + rot.y * 9.0f) / 10.0f;
        }
        newRot.z = rot.z;
        Hu3DModelPosSetV(model, &newPos);
        Hu3DModelRotSetV(model, &newRot);
    } else {
        Hu3DModelRotGet(model, &rot);
        newRot.y = rotY;
        if (rot.y - newRot.y > 180.0f) {
            rot.y -= 360.0f;
        } else if (rot.y - newRot.y < -180.0f) {
            rot.y += 360.0f;
        }
        newRot.x = rot.x;
        if (rot.y != newRot.y) {
            newRot.y = (newRot.y + rot.y * 9.0f) / 10.0f;
        }
        newRot.z = rot.z;
        Hu3DModelRotSetV(model, &newRot);
    }
}

/* 0x0486C fn_1_486C: 3D model setup for lbl_1_bss_C. Mode 0 sets camera info on model 0, resets attributes on
   models 0-3 and sets them on models 4-6; mode 1 swaps the two. Every model gets a Hu3DMotionShiftSet to its motion id. */
void fn_1_486C(s16 mode)
{
    OMOBJ *obj;
    s16 i;

    obj = lbl_1_bss_C;
    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], lbl_1_rodata_40, lbl_1_rodata_40, 0x40000001);
        }
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrSet(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], lbl_1_rodata_40, lbl_1_rodata_40, 0x40000001);
        }
    }
    if (mode == 1) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrSet(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], lbl_1_rodata_40, lbl_1_rodata_40, 0x40000001);
        }
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], lbl_1_rodata_40, lbl_1_rodata_40, 0x40000001);
        }
    }
}

/* 0x047BC fn_1_47BC: creates the two script objects lbl_1_bss_18 and lbl_1_bss_1C (no callback), and the
   object lbl_1_bss_20 whose callback is fn_1_3B78. All three pass lbl_1_bss_8 as the first omAddObjEx argument. */
void fn_1_47BC(void)
{
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, fn_1_3B78);
}

/* 0x03B78 fn_1_3B78: object setup. Clears the four cursor directions (lbl_1_bss_3D4 to 0 and lbl_1_bss_3C4 to
   1.0), sets lbl_1_bss_3C0 and both floats of the eight pairs in lbl_1_bss_380 to 1.0, clears lbl_1_bss_28 and
   installs fn_1_355C as obj->objFunc. */
void fn_1_3B78(OMOBJ *obj)
{
    s16 i;
    s16 j;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D4[i] = 0;
        lbl_1_bss_3C4[i] = lbl_1_rodata_7C;
    }
    lbl_1_bss_3C0 = lbl_1_rodata_7C;
    for (j = 0; j < 8; j++) {
        lbl_1_bss_380[j].a = lbl_1_rodata_7C;
        lbl_1_bss_380[j].b = lbl_1_rodata_7C;
    }
    lbl_1_bss_28 = 0;
    obj->objFunc = (OMOBJFUNC) fn_1_355C;
}

/* 0x04728 fn_1_4728: starts a script step. Clears the done flag mtnId[0] and work[0..3] of the script object
   lbl_1_bss_18, installs callback as its objFunc, then sleeps a frame at a time until the flag is set. */
void fn_1_4728(OMOBJFUNC callback)
{
    OMOBJ *obj;
    OMOBJ *flag;

    obj = lbl_1_bss_18;
    flag = lbl_1_bss_18;
    flag->mtnId[0] = 0;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = callback;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

/* 0x02DA8 fn_1_2DA8: sets both floats of the eight pairs in lbl_1_bss_380 to lbl_1_rodata_7C. */
void fn_1_2DA8(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_380[i].a = lbl_1_rodata_7C;
        lbl_1_bss_380[i].b = lbl_1_rodata_7C;
    }
}

/* 0x04D18 fn_1_4D18: turns the attribute 1 of the model of lbl_1_bss_10 on (flag 0) or off. */
void fn_1_4D18(s16 flag)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (flag == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

/* 0x0C274 fn_1_C274: installs fn_1_BFB8 as the callback of obj and sets the first motion flag of the
 * script object in lbl_1_bss_18. */
void fn_1_C274(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_BFB8;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* 0x14DCC fn_1_14DCC: clears two flag bytes, drops the callback of obj and sets the first motion flag
 * of the script object in lbl_1_bss_18. */
void fn_1_14DCC(OMOBJ *obj)
{
    OMOBJ *script;

    lbl_1_bss_476[7] = 0;
    lbl_1_bss_476[5] = 0;
    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* 0x06B10 fn_1_6B10: copies the framebuffer to lbl_1_bss_9C when that buffer is set and lbl_1_bss_9A
 * is zero. */
void fn_1_6B10(void)
{
    if (lbl_1_bss_9C && lbl_1_bss_9A == 0) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, lbl_1_bss_9C);
    }
}

void fn_1_6B7C(HU3D_MODEL *model, Mtx *mtx)
{
    Mtx pos;
    Mtx44 proj;

    if (lbl_1_bss_9C) {
        C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
        GXSetProjection(proj, GX_ORTHOGRAPHIC);
        Hu3DTexLoad(lbl_1_bss_9C, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP0);
        GXSetNumChans(0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        PSMTXIdentity(pos);
        GXLoadPosMtxImm(pos, GX_PNMTX0);
        GXSetZCompLoc(GX_FALSE);
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetCullMode(GX_CULL_NONE);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(640.0f, 0.0f, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(640.0f, 480.0f, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(0.0f, 480.0f, 0.0f);
        GXTexCoord2f32(0.0f, 1.0f);
    }
}

/* 0x01BD30 fn_1_1BD30: quadratic Bezier between start, middle and end at time. Same body as MP6
 * fn_1_10AC. */
f32 fn_1_1BD30(f32 start, f32 middle, f32 end, f32 time)
{
    f32 inverse = 1.0f - time;

    return end * (time * time)
        + (start * (inverse * inverse)
        + 2.0f * (middle * (inverse * time)));
}

/* 0x01630 fn_1_1630: on the first pass (lbl_1_bss_0 is 0) clears the object's work words, positions and resets
 * group 30, and when arg is 0 installs fn_1_1548 as the object's callback. */
void fn_1_1630(s16 arg)
{
    OMOBJ *obj;

    obj = lbl_1_bss_C;
    if (lbl_1_bss_0 == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(lbl_1_bss_56A[30], lbl_1_rodata_90, lbl_1_rodata_94);
        HuSprGrpAttrReset(lbl_1_bss_56A[30], 4);
        HuSprBankSet(lbl_1_bss_56A[30], 0, 3);
        if (arg == 0) {
            obj->objFunc = fn_1_1548;
        }
    }
}

/* 0x01548 fn_1_1548: sprite group update for an object: sets the TP level of group 30 from the eased value
 * for work[0], and after 30 frames sets the group's attribute and clears objFunc. */
void fn_1_1548(OMOBJ *obj)
{
    float f = fn_1_1BE58(1.0f, 0.0f, (float)obj->work[0], 30.0f);
    HuSprGrpTPLvlSet(lbl_1_bss_56A[30], f);
    if (++obj->work[0] > 30) {
        HuSprGrpTPLvlSet(lbl_1_bss_56A[30], 0.0f);
        HuSprGrpAttrSet(lbl_1_bss_56A[30], 4);
        obj->objFunc = NULL;
    }
}

/* 0x01704 fn_1_1704: sprite group state helper. work[1] picks the eased TP level (1 fades in, 0 fades out, other
 * values leave the level unset); after 10 frames it clears objFunc and sets group 31's attribute when work[1] is 0. */
void fn_1_1704(OMOBJ *obj)
{
    s16 i;
    f32 tpLvl;

    if ((s32) obj->work[1] == 1) {
        tpLvl = fn_1_1BE58(lbl_1_rodata_40, lbl_1_rodata_7C, (f32) obj->work[0], lbl_1_rodata_74);
    } else if ((s32) obj->work[1] > 1) {
        /* tpLvl is not set on this path. */
    } else if ((s32) obj->work[1] >= 0) {
        tpLvl = fn_1_1BE58(lbl_1_rodata_7C, lbl_1_rodata_40, (f32) obj->work[0], lbl_1_rodata_74);
    }
    for (i = 0; i < 2; i++) {
        HuSprTPLvlSet(lbl_1_bss_56A[31], i, tpLvl);
    }
    obj->work[0]++;
    if (obj->work[0] > 10) {
        obj->objFunc = NULL;
        if (obj->work[1] == 0) {
            HuSprGrpAttrSet(lbl_1_bss_56A[31], 4);
        }
    }
}

/* 0x01870 fn_1_1870: sprite position helper built on fn_1_1704. Clears the object's work words, sets group 31's
 * position when arg is nonzero, sets the member attributes from lbl_1_bss_476[0] and installs fn_1_1704. */
void fn_1_1870(s16 arg)
{
    s16 i;
    OMOBJ *obj;

    obj = lbl_1_bss_C;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (arg != 0) {
        HuSprGrpPosSet(lbl_1_bss_56A[31], lbl_1_rodata_98, lbl_1_rodata_9C);
    }
    for (i = 0; i < 2; i++) {
        if (i != (s8) lbl_1_bss_476[0]) {
            HuSprAttrSet(lbl_1_bss_56A[31], i, 4);
        } else {
            HuSprAttrReset(lbl_1_bss_56A[31], i, 4);
        }
        HuSprTPLvlSet(lbl_1_bss_56A[31], i, lbl_1_rodata_40);
    }
    if (arg != 0) {
        obj->work[1] = 1;
    }
    obj->objFunc = fn_1_1704;
}

/* 0x01BD8C fn_1_1BD8C: returns b when a equals b or n is 1 or less. Otherwise returns
 * (b + a * (n - 1)) / n, one averaging step that folds the value a into the running value b over n samples. */
f32 fn_1_1BD8C(s16 n, f32 a, f32 b)
{
    if (a == b || n <= 1) {
        return b;
    }
    return (b + a * (f32) (n - 1)) / (f32) n;
}

/* 0x01BE14 fn_1_1BE14: interpolates start toward end over duration; returns start while time is
 * above the lbl_1_rodata_1E0 threshold and end past the duration. */
f32 fn_1_1BE14(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* 0x01BE58 fn_1_1BE58: eased sine interpolation from start to end over duration; returns start while time
 * is at or below zero and end once time reaches duration. */
#pragma dont_inline on
f32 fn_1_1BE58(f32 start, f32 end, f32 time, f32 duration)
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

/* 0x01BF40 fn_1_1BF40: half-sine bump from start toward end. Returns start when time is at or below zero
 * or at or past duration; in between it returns start + (end - start) * sin(pi * time / duration). */
f32 fn_1_1BF40(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

static inline float mdparty_smooth(float cur, float target, s16 frames)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}
static inline float mdparty_lerp(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}
static inline float mdparty_bezier(float a, float b, float c, float t)
{
    float inv = 1.0f - t;

    return c * (t * t) + (a * (inv * inv) + 2.0f * (b * (inv * t)));
}
void fn_1_1C5E0(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;
    float t;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    t = mdparty_lerp(0.0f, 1.0f, time, duration);
    newPos.x = mdparty_bezier(start->x, control->x, end->x, t);
    newPos.y = pos.y;
    newPos.z = mdparty_bezier(start->z, control->z, end->z, t);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = mdparty_smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}

void fn_1_1C9AC(HU3D_MODELID model, float rotY)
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
    newRot.y = mdparty_smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelRotSetV(model, &newRot);
}

f32 fn_1_1C01C(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

#pragma dont_inline on
void fn_1_1C1F0(s16 *list, s16 num)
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
void fn_1_1C2EC(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration)
{
    HuVecF pos;
    HuVecF newPos;
    HuVecF rot;
    HuVecF newRot;

    Hu3DModelPosGet(model, &pos);
    Hu3DModelRotGet(model, &rot);
    newPos.x = mdparty_lerp(start->x, end->x, time, duration);
    newPos.y = pos.y;
    newPos.z = mdparty_lerp(start->z, end->z, time, duration);
    pos.x -= newPos.x;
    pos.z -= newPos.z;
    newRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - newRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - newRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    newRot.x = rot.x;
    newRot.y = mdparty_smooth(rot.y, newRot.y, 10);
    newRot.z = rot.z;
    Hu3DModelPosSetV(model, &newPos);
    Hu3DModelRotSetV(model, &newRot);
}
#pragma dont_inline on
#pragma dont_inline off

f32 fn_1_1C0F8(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* 0x01D418 fn_1_1D418: shows window index (display on for index 0, else open). */
void fn_1_1D418(s16 index)
{
    s16 *win = lbl_1_bss_89C;

    if (index == 0) {
        HuWinDispOn(win[index]);
    } else {
        HuWinExOpen(win[index]);
    }
}

/* 0x01D480 fn_1_1D480: hides window index (display off for index 0, else close). */
void fn_1_1D480(s16 index)
{
    s16 *win = lbl_1_bss_89C;

    if (index == 0) {
        HuWinDispOff(win[index]);
    } else {
        HuWinExClose(win[index]);
    }
}

/* 0x01D6EC fn_1_1D6EC: clears the home of window index, then inserts message messNum into it. */
void fn_1_1D6EC(s16 index, u32 messNum, s16 insertMesNo)
{
    s16 *win = lbl_1_bss_89C;

    HuWinHomeClear(win[index]);
    HuWinInsertMesSet(win[index], messNum, insertMesNo);
}

void fn_1_1D754(s16 mode, s16 pad)
{
    HUWINID *ids;
    s16 mask;
    s16 i;

    mask = 0;
    ids = lbl_1_bss_89C;
    ids[0x2A] = 0;
    switch (mode) {
    case 0:
        mask = 0xF;
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                break;
            }
        }
        if (i == 4) {
            ids[0x2A] = 1;
        }
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                mask |= 1 << GwPlayerConf[i].padNo;
            }
        }
        if (mask == 0) {
            ids[0x2A] = 1;
        }
        break;
    case 2:
        ids[0x2A] = 1;
        break;
    case 3:
        mask = 1 << pad;
        break;
    }
    for (i = 0; i < 3; i++) {
        HuWinActivePadSet(ids[i], mask);
    }
}

/* 0x01D8E4 fn_1_1D8E4: sets the priority of the first three windows in lbl_1_bss_89C. */
void fn_1_1D8E4(s16 prio)
{
    s16 *win = lbl_1_bss_89C;
    s16 i;

    for (i = 0; i < 3; i++) {
        HuWinPriSet(win[i], prio);
    }
}

/* 0x01D948 fn_1_1D948: sets the message rectangle of window index. Each value is applied only when
 * it is positive. */
void fn_1_1D948(s16 index, s16 x, s16 y, s16 w, s16 h)
{
    HUWIN *win = &winData[lbl_1_bss_89C[index]];

    if (x > 0) {
        win->mesRectX = x;
    }
    if (y > 0) {
        win->mesRectY = y;
    }
    if (w > 0) {
        win->mesRectW = w;
    }
    if (h > 0) {
        win->mesRectH = h;
    }
}

void fn_1_1D9C4(s16 prio)
{
    HUWINID *tbl;
    s16 i;

    tbl = lbl_1_bss_89C;
    HuWinInit(0);
    tbl[0] = HuWinExCreateFrame(lbl_1_rodata_21C, lbl_1_rodata_220, 0x220, 0x20, -1, 0);
    tbl[1] = HuWinExCreateFrame(lbl_1_rodata_21C, lbl_1_rodata_224, 0xA0, 0x40, -1, 7);
    tbl[2] = HuWinExCreateFrame(lbl_1_rodata_228, lbl_1_rodata_224, 0xA0, 0x40, -1, 7);
    HuWinDispOff(tbl[0]);
    HuWinDispOff(tbl[1]);
    HuWinDispOff(tbl[2]);
    HuWinAttrSet(tbl[0], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(tbl[1], HUWIN_ATTR_UPAUSE);
    HuWinAttrSet(tbl[2], HUWIN_ATTR_UPAUSE);
    HuWinBGTPLvlSet(tbl[0], lbl_1_rodata_1E0);
    tbl[5] = -1;
    tbl[4] = -1;
    *(s32 *)&tbl[8] = -1;
    *(s32 *)&tbl[6] = -1;
    for (i = 0; i < 4; i++) {
        *(s32 *)&tbl[10 + i * 2] = -1;
    }
    fn_1_1D754(3, 0);
    if (prio >= 0) {
        for (i = 0; i < 3; i++) {
            HuWinPriSet(tbl[i], prio);
        }
    }
}

/* 0x01F788 fn_1_1F788: copies the framebuffer to lbl_1_bss_860 when that buffer is set. */
void fn_1_1F788(void)
{
    if (lbl_1_bss_860) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, lbl_1_bss_860);
    }
}

void fn_1_1F7E0(s16 arg)
{
    lbl_1_bss_860 = NULL;
    if (arg != -1) {
        lbl_1_bss_860 = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
        Hu3DLayerHookSet(arg, (HU3D_LAYER_HOOK)fn_1_1F788);
    }
}

/* 0x0FD58 fn_1_FD58: resets the eight two-byte flags in lbl_1_bss_86 to (-2, 0) and installs fn_F464
 * as the callback of the object in lbl_1_bss_1C. */
void fn_1_FD58(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        *(lbl_1_bss_86 + (i * 2)) = -2;
        *(lbl_1_bss_86 + (i * 2) + 1) = 0;
    }
    lbl_1_bss_1C->objFunc = (OMOBJFUNC) fn_1_F464;
}
