#include "dolphin.h"
#include "math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/board/main.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/*
 * mdparty7dll: the MP7 Party Mode setup menu (entered from the mode select menu mdsel7dll).
 * A guide character (bss_10) talks the player through a fixed chain of setup pages: new game or
 * saved game, player count, character and controller choice, COM difficulty, team layout, board,
 * rules (turns, minigame pack, bonus stars), handicap and a final confirmation. Each page is a
 * large sprite and window animator (fn_1_825C family) driven through a script object (bss_18) that
 * runs one "init" callback per sub step; the page functions (fn_1_1C53C .. fn_1_22B04) loop on a
 * step number and return 0 (back), 1 (next) or another code to the dispatcher fn_1_23134.
 * The settings end up in bss_49A (rules) and bss_44A (per player slot); fn_1_6E4 copies them into
 * GwSystem, GwPlayer, GwPlayerConf and GwCommon and calls MBPartyConfigSet / MBSaveInit.
 * The module also carries the same model motion math library and window helper set as mdsel7dll
 * (fn_1_23B78..fn_1_24D58, fn_1_25260..fn_1_260B0).
 */

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

#define MDPARTY_SPROFS_NUM 32
#define MDPARTY_PLAYER_NUM 8
/* GwPlayer is indexed with the data stride 0x110. */
#define MDPARTY_GWPLAYER(i) ((GWPLAYER *)((u8 *)GwPlayer + (i) * 0x110))

/* Sprite group position, with the group's horizontal scale in the third slot. */
typedef struct MdpartySprXform_s {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float scale;
} MDPARTY_SPRXFORM; /* size 0xC */

/* One entry of the sprite offset registry (bss_77C). fn_1_1254 adds x/y to the position of the source
 * group every frame; member == -1 moves the whole group (same registry as mdsel7dll). */
typedef struct MdpartySprOfs_s {
    /* 0x00 */ s16 active; /* nonzero when the slot is in use */
    /* 0x02 */ s16 src; /* group whose position is the home of this entry */
    /* 0x04 */ s16 grp; /* sprite group id */
    /* 0x06 */ s16 member; /* member index, -1 for the whole group */
    /* 0x08 */ float x; /* offset added to the group x */
    /* 0x0C */ float y; /* offset added to the group y */
} MDPARTY_SPROFS; /* size 0x10 */

/* Party rules chosen in the setup pages (bss_49A). fn_1_6E4 copies them into GwSystem/GwCommon. */
typedef struct MdpartySetting_s {
    /* 0x00 */ s8 boardNo; /* GwSystem.boardNo and GwCommon.lastBoard */
    /* 0x01 */ s8 mode; /* 0 = 4 player free for all, 1 = 2v2 teams (GwSystem.tagF), 2 = 8 player teams (tagF and GwSystem.team) */
    /* 0x02 */ s8 turnChoice; /* turn count is 10 + turnChoice * 5 */
    /* 0x03 */ s8 mgPack; /* GwSystem.mgPack and GwCommon.partyMgPack */
    /* 0x04 */ s8 bonusStar; /* GwSystem.bonusStarF and GwCommon.confBonusStar */
    /* 0x05 */ s8 unk5; /* cleared by the page handlers (fn_1_1AD80) */
    /* 0x06 */ s8 unk6;
    /* 0x07 */ s8 unk7; /* cleared by the page handlers (fn_1_C814, fn_1_1AD80) */
} MDPARTY_SETTING; /* size 8 */

/* One player slot of the setup (bss_44A, 8 slots). fn_1_6E4 copies them into GwPlayer/GwPlayerConf. */
typedef struct MdpartyPlayer_s {
    /* 0x00 */ s8 slot; /* slot index, set by ObjectSetup's init loop */
    /* 0x01 */ s8 team; /* GwPlayer.team and GwPlayerConf.grp */
    /* 0x02 */ s8 comF; /* 1 = COM player (GwPlayer.comF) */
    /* 0x03 */ s8 comDif; /* COM difficulty (GwPlayer.comDif) */
    /* 0x04 */ s8 padNo; /* controller port (GwPlayer.padNo) */
    /* 0x05 */ s8 charNo; /* chosen character (GwPlayer.charNo) */
    /* 0x06 */ s8 handicap; /* GwPlayer.handicap (starting stars) */
    /* 0x07 */ s8 order; /* index copy of the slot */
    /* 0x08 */ s8 unk8;
    /* 0x09 */ s8 unk9;
} MDPARTY_PLAYER; /* size 0xA */

/* Per-slot character walker record (only the model id is mapped so far). */
typedef struct {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s16 mtnA; /* shape motion id copied from the owner mtnId[2] */
    /* 0x06 */ s16 mtnB; /* copied from mtnId[3] */
    /* 0x08 */ u8 unk8[4];
    /* 0x0C */ s16 state; /* 0 pick a speed, 1 wait */
    /* 0x0E */ s16 timer;
    /* 0x10 */ s16 limit;
    /* 0x12 */ u8 unk12[0x4A];
} MDPARTY_WALKER; /* size 0x5C */

/* Particle entry used by the setup-scene effect (stride 0x94). */
typedef struct {
    /* 0x00 */ u8 on;
    /* 0x01 */ u8 unk1[3];
    /* 0x04 */ float pos[3];
    /* 0x10 */ float vel[3];
    /* 0x1C */ float scale[3];
    /* 0x28 */ u8 color[4];
    /* 0x2C */ float unk2C[4][2];
    /* 0x4C */ s16 time;
    /* 0x4E */ s16 dur;
    /* 0x50 */ u8 unk50[0x44];
} MDPARTY_FXENT; /* size 0x94 */

/* Particle header of the setup-scene effect (the HU3D_PARTICLE layout differs here). */
typedef struct {
    /* 0x00 */ s16 cnt;
    /* 0x02 */ u16 attr; /* 0x10 refresh camera, 0x20 no dst alpha, 8 z write off, 4 unused, 1/2 blend mode */
    /* 0x04 */ u16 type; /* 1 = larger display list (needs the screen copy texture) */
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ HU3D_PARTICLE_HOOK hook;
    /* 0x10 */ MDPARTY_FXENT *ent;
    /* 0x14 */ float *buf14; /* work buffer, maxCnt * 0x30 bytes */
    /* 0x18 */ float *buf18; /* quad corner table, 8 floats per particle */
    /* 0x1C */ float *buf1C; /* second corner table */
    /* 0x20 */ void *dl; /* display list */
    /* 0x24 */ u32 dlSize;
    /* 0x28 */ float corners[12]; /* copy of data_B60 */
    /* 0x58 */ s16 state;
    /* 0x5A */ s16 variant;
    /* 0x5C */ s16 time;
    /* 0x5E */ s16 dur;
} MDPARTY_FXP;

enum {
    MDPARTY_STEP_INTRO = 0x14,
    MDPARTY_STEP_NEWLOAD = 0x1E,
    MDPARTY_STEP_PLAYERNUM = 0x28,
    MDPARTY_STEP_PAGE3 = 0x32,
    MDPARTY_STEP_PAGE4 = 0x3C,
    MDPARTY_STEP_PAGE5 = 0x46, /* fn_1_1DE48 (skipped when mode == 2), then fn_1_1E32C */
    MDPARTY_STEP_PAGE6 = 0x50,
    MDPARTY_STEP_PAGE7 = 0x5A,
    MDPARTY_STEP_PAGE8 = 0x64,
    MDPARTY_STEP_CONFIRM = 0x6E
};

/* Sprite sheet data numbers (dir 0xB6) loaded by fn_1_13E0. */
u32 lbl_1_data_0[64] = {
    0xB60017, 0xB60018, 0xB60019, 0xB6001A, 0xB6001B, 0xB6001C, 0xB6001D, 0xB6001E, 0xB6001F, 0xB60020, 0xB60021, 0xB60022, 0xB60023, 0xB60024, 0xB60025, 0xB60026,
    0xB60027, 0xB60028, 0xB60029, 0xB6002A, 0xB6002B, 0xB6002C, 0xB6002D, 0xB60047, 0xB60048, 0xB60049, 0xB6004A, 0xB6004B, 0xB6004C, 0xB6004D, 0xB6004E, 0xB6004F,
    0xB60050, 0xB60051, 0xB60053, 0xB60054, 0xB60055, 0xB60017, 0xB6002F, 0xB60030, 0xB60031, 0xB60032, 0xB60033, 0xB60034, 0xB60035, 0xB60036, 0xB60037, 0xB60038,
    0xB60039, 0xB6003A, 0xB6003B, 0xB6003F, 0xB6003E, 0xB6003D, 0xB6003C, 0xB60040, 0xB60041, 0xB60042, 0xB60043, 0xB60044, 0xB60045, 0xB60046, 0xB6002E, 0xB60052,
};
/* Per sprite sheet: sprite count / bank count. */
u8 lbl_1_data_100[59] = {
    0x01, 0x01, 0x01, 0x01, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x01, 0x06,
    0x04, 0x10, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x0A, 0x06, 0x03, 0x03, 0x03, 0x03, 0x03, 0x07, 0x01,
};
/* Sprite table rows of 5 bytes: group, member, sheet index into data_0, priority, bank. */
u8 lbl_1_data_13B[890] = {
    0x00, 0x00, 0x17, 0x5A, 0x00,
    0x01, 0x00, 0x18, 0x5A, 0x00,
    0x02, 0x00, 0x19, 0x5A, 0x00,
    0x03, 0x00, 0x1A, 0x5A, 0x00,
    0x04, 0x00, 0x00, 0x50, 0x00,
    0x04, 0x01, 0x01, 0x50, 0x00,
    0x04, 0x02, 0x02, 0x50, 0x00,
    0x05, 0x00, 0x00, 0x50, 0x00,
    0x05, 0x01, 0x01, 0x50, 0x00,
    0x05, 0x02, 0x02, 0x50, 0x00,
    0x06, 0x00, 0x00, 0x50, 0x00,
    0x06, 0x01, 0x01, 0x50, 0x00,
    0x06, 0x02, 0x02, 0x50, 0x00,
    0x07, 0x00, 0x00, 0x50, 0x00,
    0x07, 0x01, 0x01, 0x50, 0x00,
    0x07, 0x02, 0x02, 0x50, 0x00,
    0x08, 0x00, 0x00, 0x50, 0x00,
    0x08, 0x01, 0x01, 0x50, 0x00,
    0x08, 0x02, 0x02, 0x50, 0x00,
    0x09, 0x00, 0x00, 0x50, 0x00,
    0x09, 0x01, 0x01, 0x50, 0x00,
    0x09, 0x02, 0x02, 0x50, 0x00,
    0x0A, 0x00, 0x00, 0x50, 0x00,
    0x0A, 0x01, 0x01, 0x50, 0x00,
    0x0A, 0x02, 0x02, 0x50, 0x00,
    0x0B, 0x00, 0x00, 0x50, 0x00,
    0x0B, 0x01, 0x01, 0x50, 0x00,
    0x0B, 0x02, 0x02, 0x50, 0x00,
    0x0C, 0x00, 0x00, 0x50, 0x00,
    0x0C, 0x01, 0x11, 0x50, 0x00,
    0x0D, 0x00, 0x00, 0x50, 0x00,
    0x0D, 0x01, 0x12, 0x50, 0x00,
    0x0E, 0x00, 0x00, 0x50, 0x00,
    0x0E, 0x01, 0x13, 0x50, 0x00,
    0x0F, 0x00, 0x00, 0x50, 0x00,
    0x0F, 0x01, 0x14, 0x50, 0x00,
    0x10, 0x00, 0x00, 0x50, 0x00,
    0x10, 0x01, 0x15, 0x50, 0x00,
    0x11, 0x00, 0x00, 0x50, 0x00,
    0x11, 0x01, 0x16, 0x50, 0x00,
    0x12, 0x00, 0x00, 0x50, 0x00,
    0x12, 0x01, 0x03, 0x50, 0x00,
    0x13, 0x00, 0x00, 0x50, 0x00,
    0x13, 0x01, 0x04, 0x50, 0x00,
    0x14, 0x00, 0x00, 0x50, 0x00,
    0x14, 0x01, 0x05, 0x50, 0x00,
    0x15, 0x00, 0x00, 0x50, 0x00,
    0x15, 0x01, 0x06, 0x50, 0x00,
    0x16, 0x00, 0x00, 0x50, 0x00,
    0x16, 0x01, 0x07, 0x50, 0x00,
    0x17, 0x00, 0x00, 0x50, 0x00,
    0x17, 0x01, 0x08, 0x50, 0x00,
    0x18, 0x00, 0x00, 0x50, 0x00,
    0x18, 0x01, 0x09, 0x50, 0x00,
    0x19, 0x00, 0x00, 0x50, 0x00,
    0x19, 0x01, 0x0A, 0x50, 0x00,
    0x1A, 0x00, 0x00, 0x50, 0x00,
    0x1A, 0x01, 0x0B, 0x50, 0x00,
    0x1B, 0x00, 0x00, 0x50, 0x00,
    0x1B, 0x01, 0x0C, 0x50, 0x00,
    0x1C, 0x00, 0x00, 0x50, 0x00,
    0x1C, 0x01, 0x0D, 0x50, 0x00,
    0x1D, 0x00, 0x00, 0x50, 0x00,
    0x1D, 0x01, 0x0E, 0x50, 0x00,
    0x1E, 0x00, 0x1B, 0x46, 0x00,
    0x1F, 0x00, 0x1C, 0x00, 0x00,
    0x1F, 0x01, 0x1D, 0x00, 0x00,
    0x1F, 0x02, 0x1E, 0x00, 0x00,
    0x1F, 0x03, 0x1F, 0x00, 0x00,
    0x1F, 0x04, 0x20, 0x00, 0x00,
    0x1F, 0x05, 0x21, 0x00, 0x00,
    0x20, 0x00, 0x22, 0x00, 0x00,
    0x20, 0x01, 0x22, 0x00, 0x01,
    0x20, 0x02, 0x22, 0x00, 0x02,
    0x20, 0x03, 0x22, 0x00, 0x03,
    0x21, 0x00, 0x23, 0x05, 0x00,
    0x21, 0x01, 0x23, 0x05, 0x00,
    0x21, 0x02, 0x23, 0x05, 0x00,
    0x21, 0x03, 0x23, 0x05, 0x00,
    0x21, 0x04, 0x23, 0x05, 0x00,
    0x21, 0x05, 0x23, 0x05, 0x00,
    0x21, 0x06, 0x23, 0x05, 0x00,
    0x21, 0x07, 0x23, 0x05, 0x00,
    0x21, 0x08, 0x23, 0x05, 0x00,
    0x21, 0x09, 0x23, 0x05, 0x00,
    0x21, 0x0A, 0x23, 0x05, 0x00,
    0x21, 0x0B, 0x23, 0x05, 0x00,
    0x21, 0x0C, 0x23, 0x05, 0x00,
    0x21, 0x0D, 0x23, 0x05, 0x00,
    0x21, 0x0E, 0x23, 0x05, 0x00,
    0x21, 0x0F, 0x23, 0x05, 0x00,
    0x22, 0x00, 0x24, 0x0C, 0x00,
    0x22, 0x01, 0x24, 0x0F, 0x00,
    0x22, 0x02, 0x22, 0x0A, 0x02,
    0x22, 0x03, 0x22, 0x0A, 0x03,
    0x23, 0x00, 0x24, 0x0C, 0x00,
    0x23, 0x01, 0x24, 0x0F, 0x00,
    0x23, 0x02, 0x22, 0x0A, 0x02,
    0x23, 0x03, 0x22, 0x0A, 0x03,
    0x24, 0x00, 0x24, 0x0C, 0x00,
    0x24, 0x01, 0x24, 0x0F, 0x00,
    0x24, 0x02, 0x22, 0x0A, 0x02,
    0x24, 0x03, 0x22, 0x0A, 0x03,
    0x25, 0x00, 0x24, 0x0C, 0x00,
    0x25, 0x01, 0x24, 0x0F, 0x00,
    0x25, 0x02, 0x22, 0x0A, 0x02,
    0x25, 0x03, 0x22, 0x0A, 0x03,
    0x26, 0x00, 0x24, 0x0C, 0x00,
    0x26, 0x01, 0x24, 0x0F, 0x00,
    0x26, 0x02, 0x22, 0x0A, 0x02,
    0x26, 0x03, 0x22, 0x0A, 0x03,
    0x27, 0x00, 0x24, 0x0C, 0x00,
    0x27, 0x01, 0x24, 0x0F, 0x00,
    0x27, 0x02, 0x22, 0x0A, 0x02,
    0x27, 0x03, 0x22, 0x0A, 0x03,
    0x28, 0x00, 0x24, 0x0C, 0x00,
    0x28, 0x01, 0x24, 0x0F, 0x00,
    0x28, 0x02, 0x22, 0x0A, 0x02,
    0x28, 0x03, 0x22, 0x0A, 0x03,
    0x29, 0x00, 0x24, 0x0C, 0x00,
    0x29, 0x01, 0x24, 0x0F, 0x00,
    0x29, 0x02, 0x22, 0x0A, 0x02,
    0x29, 0x03, 0x22, 0x0A, 0x03,
    0x2A, 0x00, 0x24, 0x14, 0x00,
    0x2A, 0x01, 0x24, 0x14, 0x00,
    0x2B, 0x00, 0x24, 0x14, 0x00,
    0x2B, 0x01, 0x24, 0x14, 0x00,
    0x2C, 0x00, 0x24, 0x14, 0x00,
    0x2C, 0x01, 0x24, 0x14, 0x00,
    0x2D, 0x00, 0x24, 0x14, 0x00,
    0x2D, 0x01, 0x24, 0x14, 0x00,
    0x2E, 0x00, 0x24, 0x14, 0x00,
    0x2E, 0x01, 0x24, 0x14, 0x00,
    0x2F, 0x00, 0x00, 0x50, 0x00,
    0x2F, 0x01, 0x26, 0x50, 0x00,
    0x30, 0x00, 0x00, 0x50, 0x00,
    0x30, 0x01, 0x27, 0x50, 0x00,
    0x31, 0x00, 0x00, 0x50, 0x00,
    0x31, 0x01, 0x28, 0x50, 0x00,
    0x32, 0x00, 0x00, 0x50, 0x00,
    0x32, 0x01, 0x29, 0x50, 0x00,
    0x32, 0x02, 0x2A, 0x50, 0x00,
    0x32, 0x03, 0x2B, 0x50, 0x00,
    0x32, 0x04, 0x2C, 0x50, 0x00,
    0x32, 0x05, 0x2D, 0x50, 0x00,
    0x32, 0x06, 0x2E, 0x50, 0x00,
    0x32, 0x07, 0x2F, 0x50, 0x00,
    0x32, 0x08, 0x30, 0x50, 0x00,
    0x32, 0x09, 0x31, 0x50, 0x00,
    0x33, 0x00, 0x00, 0x50, 0x00,
    0x33, 0x01, 0x32, 0x50, 0x00,
    0x33, 0x02, 0x33, 0x50, 0x00,
    0x33, 0x03, 0x34, 0x50, 0x00,
    0x33, 0x04, 0x35, 0x50, 0x00,
    0x33, 0x05, 0x36, 0x50, 0x00,
    0x34, 0x00, 0x00, 0x50, 0x00,
    0x34, 0x01, 0x38, 0x50, 0x00,
    0x34, 0x02, 0x37, 0x50, 0x00,
    0x35, 0x00, 0x39, 0x00, 0x00,
    0x35, 0x01, 0x3A, 0x00, 0x0A,
    0x35, 0x02, 0x3A, 0x00, 0x00,
    0x36, 0x00, 0x39, 0x00, 0x00,
    0x36, 0x01, 0x3A, 0x00, 0x0A,
    0x36, 0x02, 0x3A, 0x00, 0x00,
    0x37, 0x00, 0x39, 0x00, 0x00,
    0x37, 0x01, 0x3A, 0x00, 0x0A,
    0x37, 0x02, 0x3A, 0x00, 0x00,
    0x38, 0x00, 0x39, 0x00, 0x00,
    0x38, 0x01, 0x3A, 0x00, 0x0A,
    0x38, 0x02, 0x3A, 0x00, 0x00,
    0x39, 0x00, 0x3B, 0x00, 0x00,
    0x39, 0x01, 0x3C, 0x00, 0x00,
    0x39, 0x02, 0x3C, 0x00, 0x00,
    0x39, 0x03, 0x3D, 0x00, 0x00,
    0x39, 0x04, 0x3C, 0x00, 0x00,
    0x39, 0x05, 0x3C, 0x00, 0x00,
    0x39, 0x06, 0x3D, 0x00, 0x01,
    0x3A, 0x00, 0x3F, 0x00, 0x00,
};
/* Player order permutations (3 rows of 4). */
s8 lbl_1_data_4B5[3][4] = {
    { 0x00, 0x01, 0x02, 0x03 },
    { 0x00, 0x02, 0x01, 0x03 },
    { 0x00, 0x02, 0x03, 0x01 },
};
/* Player order permutations for 8 player mode (4 rows of 4). */
s8 lbl_1_data_4C1[16] = {
    0x00, 0x01, 0x02, 0x03,
    0x04, 0x05, 0x06, 0x07,
    0x04, 0x06, 0x08, 0x0A,
    0x05, 0x07, 0x09, 0x0B,
};
/* Colors, 4 bytes each (R, G, B, pad); the last entries are -1 terminators. */
u8 lbl_1_data_4D1[155] = {
    0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0xB2, 0xB4, 0x00,
    0xFF, 0x0F, 0x14, 0x00,
    0xFF, 0x0F, 0x14, 0x00,
    0xAE, 0xDC, 0xFF, 0x00,
    0x10, 0x97, 0xFF, 0x00,
    0x10, 0x97, 0xFF, 0x00,
    0xB0, 0xF6, 0xB3, 0x00,
    0x00, 0xF6, 0x0C, 0x00,
    0x00, 0xF6, 0x0C, 0x00,
    0xFC, 0xF4, 0xB3, 0x00,
    0xFC, 0xE4, 0x19, 0x00,
    0xFC, 0xE4, 0x19, 0x00,
    0xA9, 0x26, 0xFF, 0x00,
    0xE4, 0xBA, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xA9, 0x26, 0xFF, 0x00,
    0xE4, 0xBA, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xA9, 0x26, 0xFF, 0x00,
    0xE4, 0xBA, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xA9, 0x26, 0xFF, 0x00,
    0xE4, 0xBA, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0xA9, 0x26, 0xFF, 0x00,
    0xE4, 0xBA, 0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0x00,
    0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
};
/* Message numbers (window message dir 0). */
u32 lbl_1_data_56C[6] = {
    0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
};
/* Data directory numbers 0xF1..0xF6 (one per board). */
u32 lbl_1_data_584[6] = {
    0xF10000, 0xF20000, 0xF30000, 0xF40000, 0xF50000, 0xF60000,
};
/* Board unlocked flags: 0..4 forced to 1 by ObjectSetup, 5 from save flag 0x32. */
u8 lbl_1_data_59C[6] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
char lbl_1_data_5A2[4] = "%d,";
char lbl_1_data_5A6[2] = "\n";
char lbl_1_data_5A8[20] = "BONUS STAR :: %02x\n";
char lbl_1_data_5BC[22] = "# TURN :: %2d / %2d\n";
s16 lbl_1_data_5D2 = -1;
s16 lbl_1_data_5D4 = -1;
/* Two positions (Vec). */
Vec lbl_1_data_5D8[2] = {
    { -155.0f, -120.0f, -600.0f },
    { -155.0f, 120.0f, -600.0f },
};
s32 lbl_1_data_5F0 = -1;
char lbl_1_data_5F4[54] = "# --------------------------------------------------\n";
char lbl_1_data_62A[46] = "# MARIO PARTY 7 :: MP7-SYS-030 PARTY MODE\n";
/* Triples (x, y, scale) of sprite positions. */
float lbl_1_data_658[322] = {
    176.0f, 185.0f, 0.850000024f,
    288.0f, 185.0f, 0.850000024f,
    400.0f, 185.0f, 0.850000024f,
    176.0f, 287.0f, 0.850000024f,
    288.0f, 287.0f, 0.850000024f,
    400.0f, 287.0f, 0.850000024f,
    176.0f, 200.0f, 0.850000024f,
    288.0f, 200.0f, 0.850000024f,
    400.0f, 200.0f, 0.850000024f,
    708.0f, 236.0f, 0.850000024f,
    288.0f, 236.0f, 0.850000024f,
    708.0f, 200.0f, 0.850000024f,
    288.0f, 200.0f, 0.850000024f,
    162.0f, 200.0f, 0.649999976f,
    246.0f, 200.0f, 0.649999976f,
    330.0f, 200.0f, 0.649999976f,
    414.0f, 200.0f, 0.649999976f,
    708.0f, 200.0f, 0.649999976f,
    288.0f, 200.0f, 0.649999976f,
    288.0f, 92.0f, 1.0f,
    288.0f, 164.0f, 1.0f,
    288.0f, 236.0f, 1.0f,
    288.0f, 308.0f, 1.0f,
    744.0f, 92.0f, 1.0f,
    744.0f, 164.0f, 1.0f,
    744.0f, 236.0f, 1.0f,
    744.0f, 308.0f, 1.0f,
    100.0f, 92.0f, 1.0f,
    100.0f, 164.0f, 1.0f,
    100.0f, 236.0f, 1.0f,
    100.0f, 308.0f, 1.0f,
    246.0f, 104.0f, 0.649999976f,
    330.0f, 104.0f, 0.649999976f,
    414.0f, 104.0f, 0.649999976f,
    498.0f, 104.0f, 0.649999976f,
    246.0f, 182.0f, 0.649999976f,
    330.0f, 182.0f, 0.649999976f,
    414.0f, 182.0f, 0.649999976f,
    498.0f, 182.0f, 0.649999976f,
    246.0f, 260.0f, 0.649999976f,
    330.0f, 260.0f, 0.649999976f,
    414.0f, 260.0f, 0.649999976f,
    498.0f, 260.0f, 0.649999976f,
    708.0f, 182.0f, 0.649999976f,
    372.0f, 182.0f, 0.649999976f,
    100.0f, 92.0f, 0.449999988f,
    100.0f, 164.0f, 0.449999988f,
    100.0f, 236.0f, 0.449999988f,
    100.0f, 308.0f, 0.449999988f,
    70.0f, 164.0f, 0.449999988f,
    130.0f, 164.0f, 0.449999988f,
    70.0f, 236.0f, 0.449999988f,
    130.0f, 236.0f, 0.449999988f,
    70.0f, 92.0f, 0.449999988f,
    70.0f, 164.0f, 0.449999988f,
    70.0f, 236.0f, 0.449999988f,
    70.0f, 308.0f, 0.449999988f,
    130.0f, 92.0f, 0.449999988f,
    130.0f, 164.0f, 0.449999988f,
    130.0f, 236.0f, 0.449999988f,
    130.0f, 308.0f, 0.449999988f,
    253.0f, 92.0f, 1.0f,
    253.0f, 164.0f, 1.0f,
    253.0f, 236.0f, 1.0f,
    253.0f, 308.0f, 1.0f,
    278.0f, 92.0f, 1.0f,
    278.0f, 164.0f, 1.0f,
    278.0f, 236.0f, 1.0f,
    278.0f, 308.0f, 1.0f,
    120.0f, 200.0f, 0.850000024f,
    232.0f, 200.0f, 0.850000024f,
    344.0f, 200.0f, 0.850000024f,
    456.0f, 200.0f, 0.850000024f,
    708.0f, 200.0f, 0.850000024f,
    288.0f, 200.0f, 0.850000024f,
    297.0f, 128.0f, 1.0f,
    297.0f, 200.0f, 1.0f,
    297.0f, 272.0f, 1.0f,
    297.0f, 344.0f, 1.0f,
    278.0f, 128.0f, 1.0f,
    278.0f, 200.0f, 1.0f,
    278.0f, 272.0f, 1.0f,
    278.0f, 344.0f, 1.0f,
    744.0f, 128.0f, 1.0f,
    744.0f, 200.0f, 1.0f,
    744.0f, 272.0f, 1.0f,
    744.0f, 344.0f, 1.0f,
    253.0f, 128.0f, 1.0f,
    253.0f, 200.0f, 1.0f,
    253.0f, 272.0f, 1.0f,
    253.0f, 344.0f, 1.0f,
    200.0f, 128.0f, 0.600000024f,
    200.0f, 200.0f, 0.600000024f,
    200.0f, 272.0f, 0.600000024f,
    200.0f, 344.0f, 0.600000024f,
    88.0f, 92.0f, 0.600000024f,
    88.0f, 164.0f, 0.600000024f,
    88.0f, 236.0f, 0.600000024f,
    88.0f, 308.0f, 0.600000024f,
    -132.0f, 128.0f, 0.600000024f,
    -132.0f, 200.0f, 0.600000024f,
    -132.0f, 272.0f, 0.600000024f,
    -132.0f, 344.0f, 0.600000024f,
    -132.0f, 92.0f, 0.600000024f,
    -132.0f, 164.0f, 0.600000024f,
    -132.0f, 236.0f, 0.600000024f,
    -132.0f, 308.0f, 0.600000024f,
    0.0f,
};

struct {
    MDPARTY_SPROFS ofs[MDPARTY_SPROFS_NUM];
    s32 unk200; /* unused tail word */
} lbl_1_bss_77C; /* sprite offset registry */
ANIMDATA *lbl_1_bss_67C[64]; /* loaded sprite sheet animations (data_0), built by fn_1_13E0 */
s16 lbl_1_bss_606[59]; /* sprite group id per sprite sheet (data_100), built by fn_1_13E0 */
s16 lbl_1_bss_4A2[178]; /* sprite id per data_13B entry, built by fn_1_13E0 */
MDPARTY_SETTING lbl_1_bss_49A; /* party rules chosen so far */
MDPARTY_PLAYER lbl_1_bss_44A[MDPARTY_PLAYER_NUM]; /* per slot setup */
s16 lbl_1_bss_432[12]; /* page 8b/8c selected cell flags */
s16 lbl_1_bss_430;
s16 lbl_1_bss_418[12]; /* page 8c slot order list, -1 terminated */
s16 lbl_1_bss_410[4]; /* help window id per panel */
u32 lbl_1_bss_400[4];
float lbl_1_bss_3F0[4]; /* per player scale (set to 1.0 / 2.0 by fn_1_236C / fn_1_2344) */
s16 lbl_1_bss_3E8[4]; /* per player state (cleared by fn_1_2A54) */
float lbl_1_bss_3D8[4];
float lbl_1_bss_3D4;
s16 lbl_1_bss_3D0;
float lbl_1_bss_3C0[4];
float lbl_1_bss_380[8][2]; /* per slot x/y scale pairs, reset to 1.0 by fn_1_3DA0 */
MDPARTY_WALKER lbl_1_bss_A0[8]; /* per-slot walker records */
void *lbl_1_bss_9C; /* framebuffer copy texture buffer (fn_1_75E8, fn_1_71C8) */
s16 lbl_1_bss_9A;
static s16 lbl_1_bss_98; /* second hook model, only reached as bss_96[1] */
s16 lbl_1_bss_96; /* hook models (particle layers), two s16 */
s8 lbl_1_bss_86[8][2]; /* per slot pair of bytes: [0] = -2 when unused, [1] = 0 (fn_1_15D0C) */
u8 lbl_1_bss_7E[8];
u8 lbl_1_bss_2E[0x50];
u8 lbl_1_bss_2D; /* board 3 unlocked (save flag 3) */
u8 lbl_1_bss_2C; /* board 2 unlocked (save flag 2) */
u8 lbl_1_bss_2B; /* board 1 unlocked (save flag 1) */
s8 lbl_1_bss_2A; /* 1 once the preload process (fn_1_164) finished reading the directory */
s16 lbl_1_bss_28;
OMOBJ *lbl_1_bss_24; /* camera/script animator object (objfunc fn_1_7700) */
OMOBJ *lbl_1_bss_20; /* hook model object */
OMOBJ *lbl_1_bss_1C; /* page object (objfunc fn_1_15418) */
OMOBJ *lbl_1_bss_18; /* script object: mtnId[0] is the done flag, work[0] a counter (see fn_1_5A64) */
OMOBJ *lbl_1_bss_14;
OMOBJ *lbl_1_bss_10; /* guide character object (model mdlId[0], motions mtnId[]) */
OMOBJ *lbl_1_bss_C;
OMOBJMAN *lbl_1_bss_8;
s32 lbl_1_bss_4; /* omovlstat on entry */
s32 lbl_1_bss_0; /* omovlevtno on entry */

/* ---- prototypes, address order ---- */
/* 0x0 */ void fn_1_0(s16 index);
/* 0x9C */ void fn_1_9C(void);
/* 0xA0 */ void fn_1_A0(s32 dataNum);
/* 0x118 */ void fn_1_118(s32 dataNum);
/* 0x164 */ void fn_1_164(void);
/* 0x2D4 */ void fn_1_2D4(void);
/* 0x32C */ void fn_1_32C(void);
/* 0x378 */ void fn_1_378(void);
/* 0x3B0 */ void fn_1_3B0(void);
/* 0x4DC */ void fn_1_4DC(void);
/* 0x4E0 */ void fn_1_4E0(void);
/* 0x4E4 */ void fn_1_4E4(void);
/* 0x6E4 */ void fn_1_6E4(void);
/* 0xEE8 */ void fn_1_EE8(void);
/* 0xF0C */ void fn_1_F0C(void);
/* 0xFA0 */ void fn_1_FA0(void);
/* 0x1044 */ void fn_1_1044(s16 grpNo, MDPARTY_SPRXFORM *out, s16 *prio);
/* 0x10B8 */ void fn_1_10B8(s16 grpNo, s16 member, s16 src, float x, float y);
/* 0x1190 */ void fn_1_1190(s16 grpNo, s16 member);
/* 0x120C */ void fn_1_120C(void);
/* 0x1254 */ void fn_1_1254(OMOBJ *obj);
/* 0x138C */ void fn_1_138C(OMOBJ *obj);
/* 0x13E0 */ void fn_1_13E0(void);
/* 0x1864 */ void fn_1_1864(OMOBJ *obj);
/* 0x194C */ void fn_1_194C(s16 a1);
/* 0x1A20 */ void fn_1_1A20(OMOBJ *obj);
/* 0x1B8C */ void fn_1_1B8C(s16 a1);
/* 0x1D04 */ void fn_1_1D04(s16 a1, s16 a2, s16 a3);
/* 0x200C */ void fn_1_200C(void);
/* 0x2200 */ void fn_1_2200(s16 a1, s16 a2);
/* 0x2284 */ void fn_1_2284(void);
/* 0x2344 */ void fn_1_2344(s16 index);
/* 0x236C */ void fn_1_236C(void);
/* 0x23BC */ s32 fn_1_23BC(s8 a);
/* 0x23C8 */ s32 fn_1_23C8(s8 a);
/* 0x23D4 */ void fn_1_23D4(void);
/* 0x2500 */ void fn_1_2500(s16 a1, s16 a2);
/* 0x2734 */ void fn_1_2734(void);
/* 0x27F8 */ void fn_1_27F8(u8 mask, s16 sheet, float offX, float offY, float spacingX, float spacingY);
/* 0x2A54 */ void fn_1_2A54(void);
/* 0x2AC4 */ void fn_1_2AC4(void);
/* 0x2C5C */ void fn_1_2C5C(float value);
/* 0x2CAC */ void fn_1_2CAC(void);
/* 0x2D5C */ void fn_1_2D5C(void);
/* 0x2DE0 */ void fn_1_2DE0(void);
/* 0x2F00 */ void fn_1_2F00(s16 a1);
/* 0x3054 */ void fn_1_3054(void);
/* 0x3104 */ void fn_1_3104(s16 a1);
/* 0x31B8 */ void fn_1_31B8(void);
/* 0x3218 */ void fn_1_3218(MDPARTY_PLAYER *player, s8 showA, s8 showB, s8 state);
/* 0x3588 */ void fn_1_3588(MDPARTY_PLAYER *player);
/* 0x36DC */ void fn_1_36DC(MDPARTY_PLAYER *player);
/* 0x3780 */ void fn_1_3780(MDPARTY_PLAYER *player, s8 axis);
/* 0x385C */ void fn_1_385C(void);
/* 0x3DA0 */ void fn_1_3DA0(void);
/* 0x3E14 */ void fn_1_3E14(void);
/* 0x42D0 */ void fn_1_42D0(s16 idx, s16 unused, s8 enable);
/* 0x4380 */ void fn_1_4380(void);
/* 0x44B0 */ void fn_1_44B0(s16 show, u32 mess);
/* 0x4554 */ void fn_1_4554(OMOBJ *obj);
/* 0x4C84 */ void fn_1_4C84(OMOBJ *obj);
/* 0x4EC8 */ void fn_1_4EC8(s16 index, MDPARTY_SPRXFORM *xform, s16 show);
/* 0x4FB4 */ void fn_1_4FB4(s16 index, s16 memberA, s16 memberB);
/* 0x5074 */ void fn_1_5074(s16 index, s16 memberNo, float x, float y, float scale, s16 group);
/* 0x5218 */ void fn_1_5218(s16 index, s16 member);
/* 0x52B4 */ void fn_1_52B4(void);
/* 0x52FC */ void fn_1_52FC(s16 index, s16 prio);
/* 0x53A0 */ void fn_1_53A0(s16 a1, s16 a2, s16 a3);
/* 0x54E0 */ void fn_1_54E0(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end);
/* 0x5A04 */ void fn_1_5A04(s16 value);
/* 0x5A2C */ s16 fn_1_5A2C(void);
/* 0x5A64 */ void fn_1_5A64(OMOBJFUNC callback);
/* 0x5AF8 */ void fn_1_5AF8(void);
/* 0x5BA8 */ void fn_1_5BA8(s16 arg);
/* 0x5E8C */ void fn_1_5E8C(OMOBJ *obj);
/* 0x5FBC */ void fn_1_5FBC(s16 show);
/* 0x6020 */ void fn_1_6020(OMOBJ *obj);
/* 0x6128 */ void fn_1_6128(void);
/* 0x61CC */ void fn_1_61CC(OMOBJ *obj);
/* 0x6254 */ void fn_1_6254(s16 motion, float shift, u32 attr, s16 wait);
/* 0x62EC */ void fn_1_62EC(s16 type);
/* 0x63A8 */ void fn_1_63A8(OMOBJ *obj);
/* 0x65D4 */ void fn_1_65D4(s16 show);
/* 0x6654 */ void fn_1_6654(OMOBJ *obj);
/* 0x678C */ void fn_1_678C(OMOBJ *obj);
/* 0x6B84 */ void fn_1_6B84(s16 show);
/* 0x6CE4 */ void fn_1_6CE4(HU3D_MODEL *model, MDPARTY_FXP *p);
/* 0x71C8 */ void fn_1_71C8(void);
/* 0x7234 */ void fn_1_7234(HU3D_MODEL *model, Mtx *mtx);
/* 0x75E8 */ void fn_1_75E8(void);
/* 0x7700 */ void fn_1_7700(OMOBJ *obj);
/* 0x7878 */ void fn_1_7878(s16 start);
/* 0x78DC */ void fn_1_78DC(void);
/* 0x78E0 */ void fn_1_78E0(void);
/* 0x7A5C */ void fn_1_7A5C(void);
/* 0x80F4 */ void ObjectSetup(void);
/* 0x81BC */ int _prolog(void);
/* 0x8210 */ void _epilog(void);
/* 0x825C */ void fn_1_825C(OMOBJ *obj, s16 a2, s16 a3, s16 a4, s16 a5, s16 a6);
/* 0x90CC */ s16 fn_1_90CC(OMOBJ *obj, s16 a2);
/* 0x9754 */ void fn_1_9754(OMOBJ *obj);
/* 0x9BD8 */ void fn_1_9BD8(OMOBJ *obj);
/* 0x9ECC */ s16 fn_1_9ECC(OMOBJ *obj, s16 a2);
/* 0xA31C */ void fn_1_A31C(OMOBJ *obj);
/* 0xA6E0 */ void fn_1_A6E0(OMOBJ *obj);
/* 0xA718 */ void fn_1_A718(OMOBJ *obj);
/* 0xA7BC */ void fn_1_A7BC(OMOBJ *obj);
/* 0xA940 */ void fn_1_A940(OMOBJ *obj);
/* 0xAAC0 */ void fn_1_AAC0(OMOBJ *obj);
/* 0xAC34 */ void fn_1_AC34(OMOBJ *obj);
/* 0xAD78 */ s16 fn_1_AD78(OMOBJ *obj, s16 step);
/* 0xB138 */ void fn_1_B138(OMOBJ *obj);
/* 0xB2B0 */ void fn_1_B2B0(OMOBJ *obj);
/* 0xB2E8 */ void fn_1_B2E8(OMOBJ *obj);
/* 0xB38C */ void fn_1_B38C(OMOBJ *obj);
/* 0xB410 */ void fn_1_B410(OMOBJ *obj);
/* 0xB4D8 */ void fn_1_B4D8(OMOBJ *obj);
/* 0xB540 */ void fn_1_B540(OMOBJ *obj);
/* 0xB5A8 */ s16 fn_1_B5A8(OMOBJ *obj, s16 step);
/* 0xBA08 */ void fn_1_BA08(OMOBJ *obj);
/* 0xC4D4 */ void fn_1_C4D4(OMOBJ *obj);
/* 0xC568 */ void fn_1_C568(OMOBJ *obj);
/* 0xC670 */ void fn_1_C670(OMOBJ *obj);
/* 0xC724 */ void fn_1_C724(OMOBJ *obj);
/* 0xC814 */ void fn_1_C814(OMOBJ *obj);
/* 0xC898 */ void fn_1_C898(OMOBJ *obj);
/* 0xC900 */ s16 fn_1_C900(OMOBJ *obj, s16 step);
/* 0xCDD4 */ void fn_1_CDD4(OMOBJ *obj);
/* 0xD4F8 */ void fn_1_D4F8(OMOBJ *obj);
/* 0xD58C */ void fn_1_D58C(OMOBJ *obj);
/* 0xD630 */ void fn_1_D630(OMOBJ *obj);
/* 0xD724 */ void fn_1_D724(OMOBJ *obj);
/* 0xD888 */ void fn_1_D888(OMOBJ *obj);
/* 0xD97C */ void fn_1_D97C(OMOBJ *obj);
/* 0xD9E4 */ s16 fn_1_D9E4(OMOBJ *obj, s16 step);
/* 0xE70C */ void fn_1_E70C(OMOBJ *obj);
/* 0xF42C */ void fn_1_F42C(OMOBJ *obj);
/* 0xF4C0 */ void fn_1_F4C0(OMOBJ *obj);
/* 0xF564 */ void fn_1_F564(OMOBJ *obj);
/* 0xF668 */ void fn_1_F668(OMOBJ *obj);
/* 0xF944 */ void fn_1_F944(OMOBJ *obj);
/* 0xF9C8 */ void fn_1_F9C8(OMOBJ *obj);
/* 0xFA30 */ s16 fn_1_FA30(OMOBJ *obj, s16 step);
/* 0x10B74 */ void fn_1_10B74(OMOBJ *obj);
/* 0x1146C */ void fn_1_1146C(OMOBJ *obj);
/* 0x11554 */ void fn_1_11554(OMOBJ *obj);
/* 0x115F8 */ void fn_1_115F8(OMOBJ *obj);
/* 0x116FC */ void fn_1_116FC(OMOBJ *obj);
/* 0x11764 */ void fn_1_11764(OMOBJ *obj);
/* 0x117CC */ void fn_1_117CC(OMOBJ *obj);
/* 0x11834 */ s16 fn_1_11834(OMOBJ *obj, s16 step);
/* 0x13894 */ void fn_1_13894(OMOBJ *obj);
/* 0x141B0 */ void fn_1_141B0(OMOBJ *obj);
/* 0x14280 */ void fn_1_14280(OMOBJ *obj);
/* 0x14324 */ void fn_1_14324(OMOBJ *obj);
/* 0x14558 */ void fn_1_14558(OMOBJ *obj);
/* 0x145C0 */ void fn_1_145C0(OMOBJ *obj);
/* 0x14628 */ void fn_1_14628(OMOBJ *obj);
/* 0x14690 */ s16 fn_1_14690(OMOBJ *obj, s16 step);
/* 0x15028 */ void fn_1_15028(OMOBJ *obj);
/* 0x15190 */ void fn_1_15190(OMOBJ *obj);
/* 0x152D4 */ void fn_1_152D4(OMOBJ *obj);
/* 0x15418 */ void fn_1_15418(OMOBJ *obj);
/* 0x15D0C */ void fn_1_15D0C(void);
/* 0x15D88 */ s16 fn_1_15D88(void);
/* 0x15E74 */ s16 fn_1_15E74(void);
/* 0x15F54 */ void fn_1_15F54(s8 *slot, s8 val);
/* 0x15FFC */ s16 fn_1_15FFC(OMOBJ *obj, s16 step);
/* 0x18368 */ void fn_1_18368(MDPARTY_PLAYER *player, s8 mode);
/* 0x19418 */ s16 fn_1_19418(s8 pad, MDPARTY_SETTING *rules);
/* 0x195FC */ void fn_1_195FC(OMOBJ *obj);
/* 0x19750 */ void fn_1_19750(OMOBJ *obj);
/* 0x1989C */ void fn_1_1989C(OMOBJ *obj);
/* 0x199E0 */ void fn_1_199E0(OMOBJ *obj);
/* 0x19A48 */ void fn_1_19A48(MDPARTY_PLAYER *player);
/* 0x19AE4 */ void fn_1_19AE4(OMOBJ *obj);
/* 0x1A69C */ void fn_1_1A69C(OMOBJ *obj);
/* 0x1ABF0 */ void fn_1_1ABF0(OMOBJ *obj);
/* 0x1AD80 */ void fn_1_1AD80(OMOBJ *obj);
/* 0x1ADD4 */ void fn_1_1ADD4(OMOBJ *obj);
/* 0x1AEE8 */ void fn_1_1AEE8(OMOBJ *obj);
/* 0x1B740 */ void fn_1_1B740(OMOBJ *obj);
/* 0x1BC58 */ void fn_1_1BC58(OMOBJ *obj);
/* 0x1BDB0 */ void fn_1_1BDB0(OMOBJ *obj);
/* 0x1BFDC */ void fn_1_1BFDC(s16 type);
/* 0x1C094 */ s16 fn_1_1C094(void);
/* 0x1C1C8 */ s16 fn_1_1C1C8(void);
/* 0x1C3B8 */ s16 fn_1_1C3B8(void);
/* 0x1C53C */ s16 fn_1_1C53C(s16 step);
/* 0x1C930 */ s16 fn_1_1C930(s16 step);
/* 0x1CED0 */ void fn_1_1CED0(void);
/* 0x1D118 */ s16 fn_1_1D118(s16 step);
/* 0x1D84C */ s16 fn_1_1D84C(s16 step);
/* 0x1DE48 */ s16 fn_1_1DE48(s16 step);
/* 0x1E32C */ s16 fn_1_1E32C(s16 step);
/* 0x1E848 */ s16 fn_1_1E848(s16 step);
/* 0x1ED58 */ s16 fn_1_1ED58(void);
/* 0x215A4 */ s16 fn_1_215A4(s16 step);
/* 0x21BA4 */ s16 fn_1_21BA4(s16 step);
/* 0x221E8 */ s16 fn_1_221E8(s16 step);
/* 0x22518 */ s16 fn_1_22518(s16 step);
/* 0x22B04 */ s16 fn_1_22B04(s16 back);
/* 0x22FE8 */ s16 fn_1_22FE8(void);
/* 0x23134 */ s16 fn_1_23134(void);
/* 0x23B78 */ float fn_1_23B78(float a, float b, float c, float t);
/* 0x23BD4 */ float fn_1_23BD4(float cur, float target, s16 frames);
/* 0x23C5C */ float fn_1_23C5C(float start, float end, float time, float duration);
/* 0x23CA0 */ float fn_1_23CA0(float start, float end, float time, float duration);
/* 0x23D88 */ float fn_1_23D88(float start, float end, float time, float duration);
/* 0x23E64 */ float fn_1_23E64(float start, float end, float time, float duration);
/* 0x23F40 */ float fn_1_23F40(float start, float end, float time, float duration);
/* 0x24038 */ void fn_1_24038(s16 *list, s16 num);
/* 0x24134 */ void fn_1_24134(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
/* 0x24428 */ void fn_1_24428(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
/* 0x247F4 */ void fn_1_247F4(HU3D_MODELID model, float rotY);
/* 0x24938 */ void fn_1_24938(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY);
/* 0x24D58 */ void fn_1_24D58(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY);
/* 0x25260 */ void fn_1_25260(s16 win);
/* 0x252C8 */ void fn_1_252C8(s16 win);
/* 0x25330 */ void fn_1_25330(s16 win);
/* 0x253B8 */ s16 fn_1_253B8(s16 win, s16 attr, s16 choices);
/* 0x25468 */ void fn_1_25468(s16 win, u32 mess, s16 speed, s16 flag);
/* 0x25534 */ void fn_1_25534(s16 win, u32 mess, s16 insert);
/* 0x2559C */ void fn_1_2559C(s16 mode, s16 pad);
/* 0x2572C */ void fn_1_2572C(s16 prio);
/* 0x25790 */ void fn_1_25790(s16 win, s16 x, s16 y, s16 w, s16 h);
/* 0x2580C */ void fn_1_2580C(s16 arg);
/* 0x259C4 */ void fn_1_259C4(u32 mess, s16 align);
/* 0x25A9C */ void fn_1_25A9C(void);
/* 0x25B30 */ void fn_1_25B30(s16 win);
/* 0x25C70 */ void fn_1_25C70(void);
/* 0x25D38 */ void fn_1_25D38(void);
/* 0x25DE4 */ s16 fn_1_25DE4(s16 win, s16 choices);
/* 0x25EAC */ void fn_1_25EAC(s16 win, u32 mess, s16 speed, s16 flag);
/* 0x260B0 */ void fn_1_260B0(s16 win, u32 mess, s16 insert);
/* 0x26278 */ void fn_1_26278(void);
/* 0x26400 */ void fn_1_26400(Vec *in, Vec *out);
/* 0x26514 */ void fn_1_26514(HU3D_MODEL *model, Mtx *mtx);
/* 0x26F84 */ s16 fn_1_26F84(ANIMDATA *anim, s16 maxCnt, HU3D_PARTICLE_HOOK hook, u8 blend);
/* 0x275D0 */ void fn_1_275D0(void);
/* 0x27628 */ void fn_1_27628(s16 arg);

/* ---- functions ---- */

#define D4D1 ((u8 (*)[12])lbl_1_data_4D1)

/* Guide reaction 3 and the yes/no prompt 0x80037. */
static inline void fn_1_1ED58_RetryAsk(void)
{
    fn_1_62EC(3);
    fn_1_25EAC(2, 0x80037, 1, -1);
}

static inline void fn_1_0_Inline(s16 index)
{
    s32 se[12] = { 0x209, 0x1F1, 0x251, 0x2B1, 0x281, 0x1A9, 0x299, 0x1C1, 0x269, 0x1D9, 0x221, 0x239 };

    HuAudFXPlay(se[index]);
}

/* Plays one of twelve system sound effects. */
void fn_1_0(s16 index)
{
    fn_1_0_Inline(index);
}

void fn_1_9C(void)
{
}

/* Loads a data directory into main RAM, copies it to ARAM, then frees the main RAM copy. */
void fn_1_A0(s32 dataNum)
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

/* Starts reading a data directory and waits for the read to finish. */
void fn_1_118(s32 dataNum)
{
    s16 stat = HuDataDirReadAsync(dataNum);

    while (!HuDataGetAsyncStat(stat)) {
        HuPrcVSleep();
    }
}

/* Preload process: character motions, shared ARAM dirs and the chosen board dir, then raises bss_2A. */
void fn_1_164(void)
{
    s16 i;
    s16 num;
    s16 statA;
    s16 statB;
    s16 statC;
    s32 dir;

    num = 4;
    if (lbl_1_bss_49A.mode == 2) {
        num = 8;
    } else {
        num = 4;
    }
    for (i = 0; i < num; i++) {
        CharMotionInitAsync(GwPlayer[i].charNo);
    }
    statA = HuDataDirReadAsync(0x90000);
    while (!HuDataGetAsyncStat(statA)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(0x90000);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(0x90000);
    statB = HuDataDirReadAsync(0xF0000);
    while (!HuDataGetAsyncStat(statB)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(0xF0000);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(0xF0000);
    dir = lbl_1_data_584[GwSystem.boardNo];
    statC = HuDataDirReadAsync(dir);
    while (!HuDataGetAsyncStat(statC)) {
        HuPrcVSleep();
    }
    lbl_1_bss_2A = 1;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* ---- job r1p1 ---- */
/* Clears the preload flag, closes the 0xB6 directory and restarts the preload process fn_1_164. */
void fn_1_2D4(void)
{
    lbl_1_bss_2A = 0;
    HuDataDirClose(0xB60000);
    HuPrcChildCreate(fn_1_164, 0x100, 0x4000, 0, lbl_1_bss_8);
}

/* Frees the character data and the ARAM directories 0x80000, 0x90000 and 0xF0000. */
void fn_1_32C(void)
{
    lbl_1_bss_2A = 0;
    CharDataClose(-1);
    HuARDirFree(0x80000);
    HuARDirFree(0x90000);
    HuARDirFree(0xF0000);
}

/* Waits for the preload process (fn_1_164) to raise bss_2A. */
void fn_1_378(void)
{
    do {
        HuPrcVSleep();
    } while (lbl_1_bss_2A == 0);
}

/* Board unlock flags: boards 1..3 and 6 from the save flags, the first five always on. */
void fn_1_3B0(void)
{
    lbl_1_bss_2B = 0;
    lbl_1_bss_2C = 0;
    lbl_1_bss_2D = 0;
    lbl_1_data_59C[0] = 1;
    lbl_1_data_59C[1] = 1;
    lbl_1_data_59C[2] = 1;
    lbl_1_data_59C[3] = 1;
    lbl_1_data_59C[4] = 1;
    lbl_1_data_59C[5] = 0;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_2B = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_2C = 1;
    }
    if (GWSaveFlagGet(3)) {
        lbl_1_bss_2D = 1;
    }
    if (GWSaveFlagGet(0x32)) {
        lbl_1_data_59C[5] = 1;
    }
}

void fn_1_4DC(void)
{
}

void fn_1_4E0(void)
{
}

/* Same unlock init as fn_1_3B0, then clears the rules and fills the 8 player slots with defaults. */
void fn_1_4E4(void)
{
    MDPARTY_SETTING *rules = &lbl_1_bss_49A;
    MDPARTY_PLAYER *player = lbl_1_bss_44A;
    s16 i;

    lbl_1_bss_2B = 0;
    lbl_1_bss_2C = 0;
    lbl_1_bss_2D = 0;
    lbl_1_data_59C[0] = 1;
    lbl_1_data_59C[1] = 1;
    lbl_1_data_59C[2] = 1;
    lbl_1_data_59C[3] = 1;
    lbl_1_data_59C[4] = 1;
    lbl_1_data_59C[5] = 0;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_2B = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_2C = 1;
    }
    if (GWSaveFlagGet(3)) {
        lbl_1_bss_2D = 1;
    }
    if (GWSaveFlagGet(0x32)) {
        lbl_1_data_59C[5] = 1;
    }
    memset(rules, 0, sizeof(MDPARTY_SETTING));
    memset(player, 0, sizeof(lbl_1_bss_44A));
    for (i = 0; i < MDPARTY_PLAYER_NUM; i++, player++) {
        player->slot = i;
        player->team = i % 4;
        player->comF = 0;
        player->comDif = 1;
        player->padNo = i % 4;
        player->charNo = i;
        player->handicap = 0;
        player->order = i;
    }
}

/* Applies the chosen setup to GwSystem, GwCommon, GwPlayer and GwPlayerConf, then starts the party config. */
void fn_1_6E4(void)
{
    s16 teamIdx[2];
    s16 bonusOrder[6];
    s16 i;
    s16 playerNum = 4;

    switch (lbl_1_bss_49A.mode) {
        case 0:
            GwSystem.tagF = 0;
            GwSystem.team = 0;
            playerNum = 4;
            break;
        case 1:
            GwSystem.tagF = 1;
            GwSystem.team = 0;
            playerNum = 4;
            break;
        case 2:
            GwSystem.tagF = 1;
            GwSystem.team = 1;
            playerNum = 8;
            break;
    }
    GwSystem.bonusStarF = lbl_1_bss_49A.bonusStar;
    GwSystem.mgPack = lbl_1_bss_49A.mgPack;
    GwSystem.turnNo = 1;
    GwSystem.turnMax = lbl_1_bss_49A.turnChoice * 5 + 10;
    GwSystem.boardNo = lbl_1_bss_49A.boardNo;
    for (i = 0; i < 6; i++) {
        bonusOrder[i] = i;
    }
    for (i = 0; i < 16; i++) {
        fn_1_24038(bonusOrder, 6);
    }
    for (i = 0; i < 6; i++) {
        OSReport(lbl_1_data_5A2, bonusOrder[i]);
    }
    OSReport(lbl_1_data_5A6);
    GwSystem.unkB = 0;
    for (i = 0; i < 3; i++) {
        GwSystem.unkB |= 1 << bonusOrder[i];
    }
    OSReport(lbl_1_data_5A8, GwSystem.unkB);
    GwCommon.partyMgPack = lbl_1_bss_49A.mgPack;
    GwCommon.confTag = lbl_1_bss_49A.mode;
    GwCommon.confTurnNum = lbl_1_bss_49A.turnChoice * 5 + 10;
    GwCommon.partyMgPack = lbl_1_bss_49A.mgPack;
    GwCommon.confBonusStar = lbl_1_bss_49A.bonusStar;
    GwCommon.lastBoard = lbl_1_bss_49A.boardNo;
    for (i = 0; i < playerNum; i++) {
        MDPARTY_GWPLAYER(i)->team = lbl_1_bss_44A[i].team;
        MDPARTY_GWPLAYER(i)->comF = lbl_1_bss_44A[i].comF;
        MDPARTY_GWPLAYER(i)->comDif = lbl_1_bss_44A[i].comDif;
        MDPARTY_GWPLAYER(i)->charNo = lbl_1_bss_44A[i].charNo;
        MDPARTY_GWPLAYER(i)->padNo = lbl_1_bss_44A[i].padNo;
        MDPARTY_GWPLAYER(i)->handicap = lbl_1_bss_44A[i].handicap;
    }
    for (i = 0; i < playerNum; i++) {
        GwPlayerConf[i].grp = MDPARTY_GWPLAYER(i)->team;
        GwPlayerConf[i].iscom = MDPARTY_GWPLAYER(i)->comF;
        GwPlayerConf[i].dif = MDPARTY_GWPLAYER(i)->comDif;
        GwPlayerConf[i].charNo = MDPARTY_GWPLAYER(i)->charNo;
        GwPlayerConf[i].padNo = MDPARTY_GWPLAYER(i)->padNo;
    }
    if (lbl_1_bss_49A.mode == 1) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_44A[i].team == 0) {
                teamIdx[0] = i;
                break;
            }
        }
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_44A[i].team == 1) {
                teamIdx[1] = i;
                break;
            }
        }
        for (i = 0; i < 4; i++) {
            (MDPARTY_GWPLAYER(i))->handicap = 0;
        }
        MDPARTY_GWPLAYER(0)->handicap = lbl_1_bss_44A[0].handicap;
        MDPARTY_GWPLAYER(2)->handicap = lbl_1_bss_44A[1].handicap;
    }
    MBPartyConfigSet(GwSystem.tagF, GwSystem.bonusStarF, GwSystem.mgPack, GwSystem.turnMax,
        MDPARTY_GWPLAYER(0)->handicap, MDPARTY_GWPLAYER(1)->handicap,
        MDPARTY_GWPLAYER(2)->handicap, MDPARTY_GWPLAYER(3)->handicap);
    MBSaveInit(GwSystem.boardNo);
    GwCommon.unk487[0] |= 1 << lbl_1_bss_49A.boardNo;
}

/* Creates the camera. */
void fn_1_EE8(void)
{
    Hu3DCameraCreate(1);
}

/* Creates the infinity light. */
void fn_1_F0C(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

static inline void fn_1_FA0_Inline(void)
{
    Vec v[3] = { { 0.0f, 3000.0f, 3000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&v[0], &v[1], &v[2]);
}

/* Creates the shadow camera. */
void fn_1_FA0(void)
{
    fn_1_FA0_Inline();
}

/* Reads the sprite group position and scale and, when requested, the first member's priority. */
void fn_1_1044(s16 grpNo, MDPARTY_SPRXFORM *out, s16 *prio)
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

/* Adds (or replaces) the registry entry of a group/member. */
void fn_1_10B8(s16 grpNo, s16 member, s16 src, float x, float y)
{
    MDPARTY_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpNo && ofs->member == member) {
            break;
        }
    }
    if (i == MDPARTY_SPROFS_NUM) {
        for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM; i++, ofs++) {
            if (ofs->active == 0) {
                break;
            }
        }
        if (i == MDPARTY_SPROFS_NUM) {
            return;
        }
    }
    ofs->active = 1;
    ofs->x = x;
    ofs->y = y;
    ofs->src = src;
    ofs->grp = grpNo;
    ofs->member = member;
}

/* Removes the registry entry of a group/member. */
void fn_1_1190(s16 grpNo, s16 member)
{
    MDPARTY_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpNo && ofs->member == member) {
            ofs->active = 0;
        }
    }
}

/* Clears the sprite offset registry. */
void fn_1_120C(void)
{
    MDPARTY_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM; i++, ofs++) {
        ofs->active = 0;
    }
}

/* Objfunc of the sprite offset object: moves every registered sprite to its source group's position
 * plus the entry offset, then runs the four player panel updates. */
void fn_1_1254(OMOBJ *obj)
{
    MDPARTY_SPROFS *ofs;
    MDPARTY_SPRXFORM xform;
    float x;
    float y;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM;) {
        if (ofs->active != 0) {
            fn_1_1044(ofs->src, &xform, NULL);
            x = xform.x + ofs->x;
            y = xform.y + ofs->y;
            if (ofs->member == -1) {
                HuSprGrpPosSet(ofs->grp, x, y);
            } else {
                HuSprPosSet(ofs->grp, ofs->member, x, y);
            }
        }
        i++;
        ofs++;
    }
    fn_1_23D4();
    fn_1_200C();
    fn_1_2DE0();
    fn_1_3E14();
}

/* Init objfunc of the sprite offset object: clears the registry and installs fn_1_1254. */
void fn_1_138C(OMOBJ *obj)
{
    MDPARTY_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM; i++, ofs++) {
        ofs->active = 0;
    }
    obj->objFunc = fn_1_1254;
}

/* Loads the 64 sprite sheets, creates the 59 sprite groups and fills them from the data_13B table
 * (5 bytes each: group, member, sheet, x, y), then creates the offset object. */
void fn_1_13E0(void)
{
    s8 *ent = (s8 *)lbl_1_data_13B;
    s16 i;

    for (i = 0; i < 64; i++) {
        lbl_1_bss_67C[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_0[i], HU_MEMNUM_OVL, 2));
    }
    for (i = 0; i < 59; i++) {
        lbl_1_bss_606[i] = HuSprGrpCreate(*(s8 *)&lbl_1_data_100[i]);
    }
    for (i = 0; i < 178; i++, ent += 5) {
        if (ent[2] == 13 && lbl_1_bss_2B == 0) {
            ent[2] = 15;
        }
        if (ent[2] == 14 && lbl_1_bss_2C == 0) {
            ent[2] = 16;
        }
        lbl_1_bss_4A2[i] = HuSprCreate(lbl_1_bss_67C[ent[2]], ent[3], ent[4]);
        HuSprGrpMemberSet(lbl_1_bss_606[ent[0]], ent[1], lbl_1_bss_4A2[i]);
        HuSprPosSet(lbl_1_bss_606[ent[0]], ent[1], 0.0f, 0.0f);
        HuSprScaleSet(lbl_1_bss_606[ent[0]], ent[1], 1.0f, 1.0f);
        HuSprZRotSet(lbl_1_bss_606[ent[0]], ent[1], 0.0f);
        if (ent[2] == 0) {
            HuSprTPLvlSet(lbl_1_bss_606[ent[0]], ent[1], 0.9f);
        }
        if (ent[2] >= 23 && ent[2] <= 26) {
            HuSprPosSet(lbl_1_bss_606[ent[0]], ent[1], 0.0f, 0.0f);
            HuSprAttrReset(lbl_1_bss_606[ent[0]], ent[1], 8);
        }
    }
    for (i = 0; i < 59; i++) {
        HuSprGrpAttrSet(lbl_1_bss_606[i], 4);
    }
    for (i = 0; i < 4; i++) {
        HuSprPosSet(lbl_1_bss_606[53 + i], 0, -20.0f, 0.0f);
        HuSprPosSet(lbl_1_bss_606[53 + i], 1, 0.0f, 0.0f);
        HuSprPosSet(lbl_1_bss_606[53 + i], 2, 20.0f, 0.0f);
    }
    omAddObjEx(lbl_1_bss_8, 0x4000, 2, 2, -1, fn_1_138C);
}

/* Fades out the guide sprite group over 30 frames, then detaches itself. */
void fn_1_1864(OMOBJ *obj)
{
    float f = fn_1_23CA0(1.0f, 0.0f, (float)obj->work[0], 30.0f);
    HuSprGrpTPLvlSet(lbl_1_bss_606[30], f);
    if (++obj->work[0] > 30) {
        HuSprGrpTPLvlSet(lbl_1_bss_606[30], 0.0f);
        HuSprGrpAttrSet(lbl_1_bss_606[30], 4);
        obj->objFunc = NULL;
    }
}

/* Shows the guide sprite group; arg 0 starts the fade-out. */
void fn_1_194C(s16 arg)
{
    OMOBJ *obj = lbl_1_bss_C;
    if (lbl_1_bss_0 == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(lbl_1_bss_606[30], 288.0f, 164.0f);
        HuSprGrpAttrReset(lbl_1_bss_606[30], 4);
        HuSprBankSet(lbl_1_bss_606[30], 0, 0);
        if (arg == 0) {
            obj->objFunc = fn_1_1864;
        }
    }
}

/* Fades the board-select sprite group in (work[1]==1) or out over 10 frames. */
void fn_1_1A20(OMOBJ *obj)
{
    float f;
    s16 i;
    switch (obj->work[1]) {
        case 1:
            f = fn_1_23CA0(0.0f, 1.0f, (float)obj->work[0], 10.0f);
            break;
        case 0:
            f = fn_1_23CA0(1.0f, 0.0f, (float)obj->work[0], 10.0f);
            break;
    }
    for (i = 0; i < 6; i++) {
        HuSprTPLvlSet(lbl_1_bss_606[31], i, f);
    }
    if (++obj->work[0] > 10) {
        obj->objFunc = NULL;
        if (obj->work[1] == 0) {
            HuSprGrpAttrSet(lbl_1_bss_606[31], 4);
        }
    }
}

/* Positions the board-select sprite group (arg 1: y 92, else 56) and starts its fade. */
void fn_1_1B8C(s16 arg)
{
    OMOBJ *obj = lbl_1_bss_C;
    s16 i;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (arg != 0) {
        if (arg == 1) {
            HuSprGrpPosSet(lbl_1_bss_606[31], 288.0f, 92.0f);
        } else {
            HuSprGrpPosSet(lbl_1_bss_606[31], 288.0f, 56.0f);
        }
    }
    for (i = 0; i < 6; i++) {
        if (i != lbl_1_bss_49A.boardNo) {
            HuSprAttrSet(lbl_1_bss_606[31], i, 4);
        } else {
            HuSprAttrReset(lbl_1_bss_606[31], i, 4);
        }
        HuSprTPLvlSet(lbl_1_bss_606[31], i, 0.0f);
    }
    if (arg != 0) {
        obj->work[1] = 1;
    }
    obj->objFunc = fn_1_1A20;
}

/* Lays out the 6-member number/title sprite group (bss_606[57]); show!=0 also sets the two digit banks of a and b (tens, ones). */
void fn_1_1D04(s16 show, s16 a, s16 b)
{
    s16 digit;
    OSReport(lbl_1_data_5BC, a, b);
    if (a > b) {
        return;
    }
    HuSprGrpPosSet(lbl_1_bss_606[57], 288.0f, 308.0f);
    HuSprPosSet(lbl_1_bss_606[57], 6, -116.0f, 0.0f);
    HuSprPosSet(lbl_1_bss_606[57], 1, -44.0f, 0.0f);
    HuSprPosSet(lbl_1_bss_606[57], 2, -4.0f, 0.0f);
    HuSprPosSet(lbl_1_bss_606[57], 3, 36.0f, 0.0f);
    HuSprPosSet(lbl_1_bss_606[57], 4, 76.0f, 0.0f);
    HuSprPosSet(lbl_1_bss_606[57], 5, 116.0f, 0.0f);
    if (show == 0) {
        HuSprGrpAttrSet(lbl_1_bss_606[57], 4);
        return;
    }
    HuSprGrpAttrReset(lbl_1_bss_606[57], 4);
    digit = a / 10;
    HuSprBankSet(lbl_1_bss_606[57], 1, digit);
    if (digit == 0) {
        HuSprAttrSet(lbl_1_bss_606[57], 1, 4);
    }
    digit = a % 10;
    HuSprBankSet(lbl_1_bss_606[57], 2, digit);
    digit = b / 10;
    HuSprBankSet(lbl_1_bss_606[57], 4, digit);
    if (digit == 0) {
        HuSprAttrSet(lbl_1_bss_606[57], 4, 4);
    }
    digit = b % 10;
    HuSprBankSet(lbl_1_bss_606[57], 5, digit);
}

/* Places each panel's badge group bss_606[53 + i] beside bss_606[i] (mode 0 uses a wider offset) and sets its bank from the player's entry. */
void fn_1_200C(void)
{
    MDPARTY_SPRXFORM xf;
    s16 i;

    for (i = 0; i < 4; i++) {
        fn_1_1044(lbl_1_bss_606[i], &xf, NULL);
        if (lbl_1_bss_49A.mode == 0) {
            HuSprGrpPosSet(lbl_1_bss_606[53 + i], 70.0f + xf.x, 14.0f + xf.y);
            HuSprBankSet(lbl_1_bss_606[53 + i], 2, lbl_1_bss_44A[i].handicap);
        } else {
            HuSprGrpPosSet(lbl_1_bss_606[53 + i], 100.0f + xf.x, 14.0f + xf.y);
            HuSprBankSet(lbl_1_bss_606[53 + i], 2, lbl_1_bss_44A[i].handicap);
        }
    }
}

/* Shows (hide==0 -> attr set) or hides the sprite group of player panel idx. */
void fn_1_2200(s16 idx, s16 hide)
{
    if (hide == 0) {
        HuSprGrpAttrSet(lbl_1_bss_606[53 + idx], 4);
    } else {
        HuSprGrpAttrReset(lbl_1_bss_606[53 + idx], 4);
    }
}

/* Eases the 4 panel scales toward 1.0 and applies them to the panel sprite groups. */
void fn_1_2284(void)
{
    s16 i;
    float scale;
    for (i = 0; i < 4; i++) {
        scale = lbl_1_bss_3F0[i] = fn_1_23BD4(lbl_1_bss_3F0[i], 1.0f, 5);
        HuSprScaleSet(lbl_1_bss_606[53 + i], 2, scale, scale);
    }
}

/* Sets the scale of player slot index to 2.0. */
void fn_1_2344(s16 index)
{
    lbl_1_bss_3F0[index] = 2.0f;
}

/* Resets the scale of all four player slots to 1.0. */
void fn_1_236C(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3F0[i] = 1.0f;
    }
}

/* Data number builders: 0x4xxxx and 0x1xxxx, indexed by a signed byte. */
s32 fn_1_23BC(s8 a)
{
    return a + 0x40000;
}

s32 fn_1_23C8(s8 a)
{
    return a + 0x10000;
}

/* Moves the four help windows to sit relative to the panel sprite groups bss_606[0..3]. */
void fn_1_23D4(void)
{
    MDPARTY_SPRXFORM xf;
    s16 i;

    for (i = 0; i < 4; i++) {
        fn_1_1044(lbl_1_bss_606[i], &xf, NULL);
        HuWinPosSet(lbl_1_bss_410[i], 100.0f + xf.x - 30.0f - 8.0f, xf.y - 32.0f);
    }
}

/* Sets the help message id for panel idx by mode (0: per character, 1: ordered pair, else per slot) and shows/hides its window. */
void fn_1_2500(s16 idx, s16 show)
{
    s16 i;
    s16 order[4];

    if (lbl_1_bss_49A.mode == 0) {
        for (i = 0; i < 4; i++) {
            lbl_1_bss_400[i] = fn_1_23C8(lbl_1_bss_44A[i].charNo);
        }
        return;
    } else if (lbl_1_bss_49A.mode == 1) {
        for (i = 0; i < 4; i++) {
            order[lbl_1_bss_44A[i].order] = lbl_1_bss_44A[i].charNo;
        }
        lbl_1_bss_400[0] = 0x40000;
        lbl_1_bss_400[1] = 0x40001;
    } else {
        for (i = 0; i < 4; i++) {
            lbl_1_bss_400[i] = fn_1_23BC(i);
        }
    }
    if (show == 0) {
        HuWinDispOff(lbl_1_bss_410[idx]);
    } else {
        HuWinDispOn(lbl_1_bss_410[idx]);
        HuWinPriSet(lbl_1_bss_410[idx], 10);
        HuWinMesSet(lbl_1_bss_410[idx], lbl_1_bss_400[idx]);
        HuWinMesSpeedSet(lbl_1_bss_410[idx], 0);
    }
}

/* Creates the 4 hidden, fully transparent help windows (one per panel). */
void fn_1_2734(void)
{
    s16 i;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_410[i] = HuWinExCreateFrame(0.0f, 0.0f, 544, 32, -1, 0);
        HuWinDispOff(lbl_1_bss_410[i]);
        HuWinBGTPLvlSet(lbl_1_bss_410[i], 0.0f);
    }
}

/* Shows the members of the bss_606[32] group selected by mask and places them around the base group's position (sprite sheet index, or origin if -1). */
void fn_1_27F8(u8 mask, s16 sheet, float offX, float offY, float spacingX, float spacingY)
{
    MDPARTY_SPRXFORM xf = { 0.0f, 0.0f, 0.0f };
    s16 i;

    if (sheet != -1) {
        fn_1_1044(lbl_1_bss_606[sheet], &xf, NULL);
    }
    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            lbl_1_bss_3E8[i] = 1;
            HuSprAttrReset(lbl_1_bss_606[32], i, 4);
            if (i == 0) {
                HuSprPosSet(lbl_1_bss_606[32], 0, xf.x + offX, (xf.y + offY) - spacingY);
            }
            if (i == 1) {
                HuSprPosSet(lbl_1_bss_606[32], 1, xf.x + offX, spacingY + (xf.y + offY));
            }
            if (i == 2) {
                HuSprPosSet(lbl_1_bss_606[32], 2, (xf.x + offX) - spacingX, xf.y + offY);
            }
            if (i == 3) {
                HuSprPosSet(lbl_1_bss_606[32], 3, spacingX + (xf.x + offX), xf.y + offY);
            }
        }
    }
}

/* Clears the four player states and sets attribute 4 on the first four members of the page group. */
void fn_1_2A54(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        HuSprAttrSet(lbl_1_bss_606[32], i, 4);
    }
}

void fn_1_2AC4(void)
{
    if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
        lbl_1_bss_3D8[0] = 2.0f * lbl_1_bss_3D4;
        if (lbl_1_bss_3E8[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
        lbl_1_bss_3D8[1] = 2.0f * lbl_1_bss_3D4;
        if (lbl_1_bss_3E8[1] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
        lbl_1_bss_3D8[2] = 2.0f * lbl_1_bss_3D4;
        if (lbl_1_bss_3E8[2] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
        lbl_1_bss_3D8[3] = 2.0f * lbl_1_bss_3D4;
        if (lbl_1_bss_3E8[3] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

/* Sets bss_3D4 and the four bss_3D8 entries to value. */
void fn_1_2C5C(float value)
{
    s16 i;

    lbl_1_bss_3D4 = value;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D8[i] = value;
    }
}

/* Eases the 4 member scales (3D8) toward the base scale (3D4) and applies them to the bss_606[32] group. */
void fn_1_2CAC(void)
{
    s16 i;
    float scale;
    for (i = 0; i < 4; i++) {
        scale = lbl_1_bss_3D8[i] = fn_1_23BD4(lbl_1_bss_3D8[i], lbl_1_bss_3D4, 5);
        HuSprScaleSet(lbl_1_bss_606[32], i, scale, scale);
    }
}

/* Resets the 4 member states and scales (and the base scale) to 1.0. */
void fn_1_2D5C(void)
{
    s16 i;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        lbl_1_bss_3D8[i] = 1.0f;
    }
    lbl_1_bss_3D4 = 1.0f;
}

/* Places the 8 members of the bss_606[33] group 26 pixels above the 8 sprite groups bss_606[4..11]. */
void fn_1_2DE0(void)
{
    MDPARTY_SPRXFORM xf;
    s16 i;
    float x;
    float y;
    for (i = 0; i < 8; i++) {
        fn_1_1044(lbl_1_bss_606[4 + i], &xf, NULL);
        x = xf.x;
        y = xf.y - 26.0f;
        HuSprPosSet(lbl_1_bss_606[33], i, x, y);
    }
}

/* Shows (or hides all 8 members of) the slot icon group bss_606[33]; each shown member takes its bank from the slot's entry in data_4C1 (second row for 8 player teams). */
void fn_1_2F00(s16 show)
{
    s16 i;
    s16 num = 4;
    MDPARTY_PLAYER *player = lbl_1_bss_44A;

    if (lbl_1_bss_49A.mode == 2) {
        num = 8;
    }
    if (show == 0) {
        for (i = 0; i < 8; i++) {
            HuSprAttrSet(lbl_1_bss_606[33], i, 4);
        }
        return;
    }
    for (i = 0; i < num; i++, player++) {
        HuSprAttrReset(lbl_1_bss_606[33], i, 4);
        if (lbl_1_bss_49A.mode == 2) {
            HuSprBankSet(lbl_1_bss_606[33], i, (lbl_1_data_4C1 + 8)[player->slot]);
        } else {
            HuSprBankSet(lbl_1_bss_606[33], i, lbl_1_data_4C1[player->slot]);
        }
    }
}

/* Eases the 4 icon scales (3C0) toward 1.0 and applies them to the bss_606[33] group. */
void fn_1_3054(void)
{
    s16 i;
    float scale;
    for (i = 0; i < 4; i++) {
        scale = lbl_1_bss_3C0[i] = fn_1_23BD4(lbl_1_bss_3C0[i], 1.0f, 5);
        HuSprScaleSet(lbl_1_bss_606[33], i, scale, scale);
    }
}

/* Selects row sel of data_4B5; slots whose entry differs from the previous row get their icon scale (3C0) popped to 2.0. */
void fn_1_3104(s16 sel)
{
    s16 i;
    for (i = 0; i < 4; i++) {
        if (lbl_1_data_4B5[lbl_1_bss_3D0][i] != lbl_1_data_4B5[sel][i]) {
            lbl_1_bss_3C0[i] = 2.0f;
        }
    }
    lbl_1_bss_3D0 = sel;
}

void fn_1_31B8(void)
{
    s16 i;

    lbl_1_bss_3D0 = 0;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3C0[i] = 1.0f;
    }
}

/* Shows the slot's cursor/frame: two sprites of the slot group (0x22 + slot, members 0 and 1, shown by showA and showB), copies the position and scale of the character's group (0x12 + charNo) onto it and
 * places the badge sprite (group 0x21) 32 above; state 2 banks the badge by COM level, otherwise by slot type. */
void fn_1_3218(MDPARTY_PLAYER *player, s8 showA, s8 showB, s8 state)
{
    s16 grp = 0x22 + player->slot;
    s16 src = 0x12 + player->charNo;
    s16 badge = 0x21;
    MDPARTY_SPRXFORM xf;

    HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    if (showA) {
        HuSprAttrReset(lbl_1_bss_606[grp], 0, 4);
    }
    if (showB) {
        HuSprAttrReset(lbl_1_bss_606[grp], 1, 4);
    }
    HuSprAttrSet(lbl_1_bss_606[badge], 8 + player->slot, 4);
    if (state) {
        HuSprAttrReset(lbl_1_bss_606[badge], 8 + player->slot, 4);
    }
    fn_1_1044(lbl_1_bss_606[src], &xf, NULL);
    HuSprGrpPosSet(lbl_1_bss_606[grp], xf.x, xf.y);
    HuSprGrpScaleSet(lbl_1_bss_606[grp], xf.scale, xf.scale);
    HuSprPosSet(lbl_1_bss_606[badge], 8 + player->slot, xf.x, xf.y - 32.0f);
    if (lbl_1_bss_49A.mode == 2) {
        HuSprBankSet(lbl_1_bss_606[badge], 8 + player->slot, (lbl_1_data_4C1 + 8)[player->slot]);
    } else {
        HuSprBankSet(lbl_1_bss_606[badge], 8 + player->slot, lbl_1_data_4C1[player->slot]);
    }
    if (state == 2) {
        HuSprBankSet(lbl_1_bss_606[badge], 8 + player->slot, 13 + player->comDif);
    }
}

/* Shows the two portrait members (2, 3) of the player's sprite group (0x22 + slot) and positions them, then banks the badge sprite (group 0x21). */
void fn_1_3588(MDPARTY_PLAYER *player)
{
    s16 grp = 0x22 + player->slot;
    s16 unused = 0x12 + player->charNo;
    s16 badge = 0x21;

    HuSprAttrReset(lbl_1_bss_606[grp], 2, 4);
    HuSprAttrReset(lbl_1_bss_606[grp], 3, 4);
    HuSprPosSet(lbl_1_bss_606[grp], 2, -52.0f, -48.0f);
    HuSprPosSet(lbl_1_bss_606[grp], 3, 52.0f, -48.0f);
    HuSprBankSet(lbl_1_bss_606[badge], 8 + player->slot, 13 + player->comDif);
}

/* Hides the two portrait members of the player's sprite group. */
void fn_1_36DC(MDPARTY_PLAYER *player)
{
    s16 grp = 0x22 + player->slot;
    s16 unused0 = 0x12 + player->charNo;
    s16 unused1 = 0x21;

    HuSprAttrSet(lbl_1_bss_606[grp], 2, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 3, 4);
}

/* Banks the badge sprite for the player and pops its scale on one axis (0 = x, 1 = y) to 2.0. */
void fn_1_3780(MDPARTY_PLAYER *player, s8 axis)
{
    s16 grp = 0x22 + player->slot;
    s16 unused = 0x12 + player->charNo;
    s16 badge = 0x21;

    HuSprBankSet(lbl_1_bss_606[badge], 8 + player->slot, 13 + player->comDif);
    HuAudFXPlay(0x25);
    lbl_1_bss_380[player->slot][axis] = 2.0f;
}

/* Per frame: eases the 8 slot portrait scales (380) toward 1.0, mirrors the larger axis onto the badge sprite, and pulses the portrait color (data_4D1 rows of 12: from rgb at +0, to rgb at +4, flash rgb at +8). */
void fn_1_385C(void)
{
    s16 i;
    s16 row;
    s32 r;
    s32 g;
    s32 b;
    float sx;
    float sy;

    for (i = 0; i < 8; i++) {
        sx = lbl_1_bss_380[i][0] = fn_1_23BD4(lbl_1_bss_380[i][0], 1.0f, 5);
        sy = lbl_1_bss_380[i][1] = fn_1_23BD4(lbl_1_bss_380[i][1], 1.0f, 5);
        HuSprScaleSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[i].slot], 2, sx, sx);
        HuSprScaleSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[i].slot], 3, sy, sy);
        if (sx < sy) {
            HuSprScaleSet(lbl_1_bss_606[33], lbl_1_bss_44A[i].slot + 8, sy, sy);
        } else {
            HuSprScaleSet(lbl_1_bss_606[33], lbl_1_bss_44A[i].slot + 8, sx, sx);
        }
        row = (i % 4) + 2;
        r = D4D1[row][8];
        g = D4D1[row][9];
        b = D4D1[row][10];
        HuSprColorSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[i].slot], 0, r, g, b);
        row = (i % 4) + 2;
        r = fn_1_23D88(D4D1[row][0], D4D1[row][4], lbl_1_bss_28, 30.0f);
        g = fn_1_23D88(D4D1[row][1], D4D1[row][5], lbl_1_bss_28, 30.0f);
        b = fn_1_23D88(D4D1[row][2], D4D1[row][6], lbl_1_bss_28, 30.0f);
        HuSprColorSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[i].slot], 1, r, g, b);
    }
}

/* Resets the eight x/y scale pairs to 1.0. */
void fn_1_3DA0(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_380[i][0] = 1.0f;
        lbl_1_bss_380[i][1] = 1.0f;
    }
}

/* Panel update: for each of the 5 panel groups copies the position, scale and priority of the base group
 * (bss_606 ids picked by board and mode) onto the overlay group (id 42 + i) and pulses its color with the
 * sine hump fn_1_23D88 between two rows of data_4D1. */
void fn_1_3E14(void)
{
    MDPARTY_SPRXFORM xf;
    s16 grps[6] = { 12, 47, 50, 51, 52, 42 };
    s16 prio;
    s16 i;
    s16 j;
    s16 row;
    s32 r;
    s32 g;
    s32 b;

    grps[0] += lbl_1_bss_49A.boardNo;
    grps[1] += lbl_1_bss_49A.mode;
    for (i = 0; i < 5; i++) {
        fn_1_1044(lbl_1_bss_606[grps[i]], &xf, &prio);
        HuSprGrpPosSet(lbl_1_bss_606[grps[5] + i], xf.x, xf.y);
        HuSprGrpScaleSet(lbl_1_bss_606[grps[5] + i], xf.scale, xf.scale);
        for (j = 0; j < 2; j++) {
            HuSprPriSet(lbl_1_bss_606[grps[5] + i], j, prio + j - 5);
        }
        row = i + 6;
        r = D4D1[row][8];
        g = D4D1[row][9];
        b = D4D1[row][10];
        HuSprColorSet(lbl_1_bss_606[grps[5] + i], 0, r, g, b);
        row = i + 6;
        r = fn_1_23D88(D4D1[row][0], D4D1[row][4], lbl_1_bss_28, 30.0f);
        g = fn_1_23D88(D4D1[row][1], D4D1[row][5], lbl_1_bss_28, 30.0f);
        b = fn_1_23D88(D4D1[row][2], D4D1[row][6], lbl_1_bss_28, 30.0f);
        HuSprColorSet(lbl_1_bss_606[grps[5] + i], 1, r, g, b);
    }
}

/* Hides members 0 and 1 of the sprite group bss_606[0x2A + idx]; member 1 comes back when enable is set. */
void fn_1_42D0(s16 idx, s16 unused, s8 enable)
{
    s16 grp = 0x2A + idx;
    HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    if (enable) {
        HuSprAttrReset(lbl_1_bss_606[grp], 1, 4);
    }
}

/* Creates the hidden banner window (data_5D2) and its single-sprite group (data_5D4, sprite from dir 0xB60016). */
void fn_1_4380(void)
{
    s16 grp;
    s16 spr;
    ANIMDATA *anim;

    lbl_1_data_5D2 = HuWinExCreateFrame(242.0f, 306.0f, 252, 32, -1, 0);
    HuWinBGTPLvlSet(lbl_1_data_5D2, 0.0f);
    HuWinDispOff(lbl_1_data_5D2);
    HuWinAttrSet(lbl_1_data_5D2, 0x4800);
    grp = lbl_1_data_5D4 = HuSprGrpCreate(5);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB60016, HU_MEMNUM_OVL, 2));
    spr = HuSprCreate(anim, 6000, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprGrpPosSet(grp, 372.0f, 326.0f);
    HuSprGrpAttrSet(grp, 4);
}

/* Shows the banner (window data_5D2 with message mess, plus group data_5D4) or hides both. */
void fn_1_44B0(s16 show, u32 mess)
{
    if (show == 0) {
        HuWinDispOff(lbl_1_data_5D2);
        HuSprGrpAttrSet(lbl_1_data_5D4, 4);
    } else {
        HuWinDispOn(lbl_1_data_5D2);
        HuSprGrpAttrReset(lbl_1_data_5D4, 4);
        HuWinMesSet(lbl_1_data_5D2, mess);
        HuWinMesSpeedSet(lbl_1_data_5D2, 0);
    }
}

/* Per frame of the main object: eases the pop scales of the four player markers (bss_3F0), the four panel
 * sprites (bss_3C0) and the four help sprites (bss_3D8, toward bss_3D4) and the 8 slot portrait scales, then
 * pulses the portrait colors with the sine hump fn_1_23D88 (data_4D1 rows) and advances the color clock bss_28
 * (period 31). */
void fn_1_4554(OMOBJ *obj)
{
    float s0;
    s16 i;
    s16 j;
    s16 k;
    float sy;
    s16 m;
    float sx;
    s32 b;
    s16 row;
    float s1;
    s32 g;
    float s2;
    s32 r;

    for (i = 0; i < 4; i++) {
        s0 = lbl_1_bss_3F0[i] = fn_1_23BD4(lbl_1_bss_3F0[i], 1.0f, 5);
        HuSprScaleSet(lbl_1_bss_606[i + 0x35], 2, s0, s0);
    }
    for (j = 0; j < 4; j++) {
        s1 = lbl_1_bss_3C0[j] = fn_1_23BD4(lbl_1_bss_3C0[j], 1.0f, 5);
        HuSprScaleSet(lbl_1_bss_606[33], j, s1, s1);
    }
    for (k = 0; k < 4; k++) {
        s2 = lbl_1_bss_3D8[k] = fn_1_23BD4(lbl_1_bss_3D8[k], lbl_1_bss_3D4, 5);
        HuSprScaleSet(lbl_1_bss_606[32], k, s2, s2);
    }
    for (m = 0; m < 8; m++) {
        sx = lbl_1_bss_380[m][0] = fn_1_23BD4(lbl_1_bss_380[m][0], 1.0f, 5);
        sy = lbl_1_bss_380[m][1] = fn_1_23BD4(lbl_1_bss_380[m][1], 1.0f, 5);
        HuSprScaleSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[m].slot], 2, sx, sx);
        HuSprScaleSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[m].slot], 3, sy, sy);
        if (sx < sy) {
            HuSprScaleSet(lbl_1_bss_606[33], lbl_1_bss_44A[m].slot + 8, sy, sy);
        } else {
            HuSprScaleSet(lbl_1_bss_606[33], lbl_1_bss_44A[m].slot + 8, sx, sx);
        }
        row = (m % 4) + 2;
        r = D4D1[row][8];
        g = D4D1[row][9];
        b = D4D1[row][10];
        HuSprColorSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[m].slot], 0, r, g, b);
        row = (m % 4) + 2;
        r = fn_1_23D88(D4D1[row][0], D4D1[row][4], lbl_1_bss_28, 30.0f);
        g = fn_1_23D88(D4D1[row][1], D4D1[row][5], lbl_1_bss_28, 30.0f);
        b = fn_1_23D88(D4D1[row][2], D4D1[row][6], lbl_1_bss_28, 30.0f);
        HuSprColorSet(lbl_1_bss_606[0x22 + lbl_1_bss_44A[m].slot], 1, r, g, b);
    }
    if (++lbl_1_bss_28 > 30) {
        lbl_1_bss_28 = 0;
    }
}

/* Resets the member-group state, creates the four hidden help windows and starts the main object func. */
void fn_1_4C84(OMOBJ *obj)
{
    s16 i;
    s16 l;
    s16 m;
    s16 j;
    s16 k;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_410[i] = HuWinExCreateFrame(0.0f, 0.0f, 0x220, 0x20, -1, 0);
        HuWinDispOff(lbl_1_bss_410[i]);
        HuWinBGTPLvlSet(lbl_1_bss_410[i], 0.0f);
    }
    for (j = 0; j < 4; j++) {
        lbl_1_bss_3F0[j] = 1.0f;
    }
    lbl_1_bss_3D0 = 0;
    for (k = 0; k < 4; k++) {
        lbl_1_bss_3C0[k] = 1.0f;
    }
    for (l = 0; l < 4; l++) {
        lbl_1_bss_3E8[l] = 0;
        lbl_1_bss_3D8[l] = 1.0f;
    }
    lbl_1_bss_3D4 = 1.0f;
    for (m = 0; m < 8; m++) {
        lbl_1_bss_380[m][0] = 1.0f;
        lbl_1_bss_380[m][1] = 1.0f;
    }
    lbl_1_bss_28 = 0;
    obj->objFunc = fn_1_4554;
}

/* Sets the position and scale of a sprite group from an xform, then shows or hides it (-1 keeps it). */
void fn_1_4EC8(s16 index, MDPARTY_SPRXFORM *xform, s16 show)
{
    if (xform) {
        HuSprGrpPosSet(lbl_1_bss_606[index], xform->x, xform->y);
        HuSprGrpScaleSet(lbl_1_bss_606[index], xform->scale, xform->scale);
    }
    if (show != -1) {
        if (show == 0) {
            HuSprGrpAttrSet(lbl_1_bss_606[index], 4);
        } else {
            HuSprGrpAttrReset(lbl_1_bss_606[index], 4);
        }
    }
}

/* Hides the group and shows up to two of its members. */
void fn_1_4FB4(s16 index, s16 memberA, s16 memberB)
{
    HuSprGrpAttrSet(lbl_1_bss_606[index], 4);
    if (memberA != -1) {
        HuSprAttrReset(lbl_1_bss_606[index], memberA, 4);
    }
    if (memberB != -1) {
        HuSprAttrReset(lbl_1_bss_606[index], memberB, 4);
    }
}

/* Registers an offset (x, y) of a group/member relative to another group's position and scales it. */
void fn_1_5074(s16 index, s16 member, float x, float y, float scale, s16 group)
{
    fn_1_10B8(lbl_1_bss_606[index], member, lbl_1_bss_606[group], x, y);
    if (member == -1) {
        HuSprGrpScaleSet(lbl_1_bss_606[index], scale, scale);
    } else {
        HuSprScaleSet(lbl_1_bss_606[index], member, scale, scale);
    }
}

/* Removes the registry entries of a group's member. */
void fn_1_5218(s16 index, s16 member)
{
    fn_1_1190(lbl_1_bss_606[index], member);
}

/* Clears the sprite offset registry (duplicate of fn_1_120C). */
void fn_1_52B4(void)
{
    MDPARTY_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_77C.ofs; i < MDPARTY_SPROFS_NUM; i++, ofs++) {
        ofs->active = 0;
    }
}

/* Sets the priority of every member of a group. */
void fn_1_52FC(s16 index, s16 prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[lbl_1_bss_606[index]];
    s16 i;

    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(lbl_1_bss_606[index], i, prio);
    }
}

/* Sets a slot icon's bank; variant 99 resets it to 0 and moves it to x=35, variant 1 moves it to x=105. */
void fn_1_53A0(s16 index, s16 bank, s16 variant)
{
    if (index >= 0 && index <= 4) {
        if (variant == 99) {
            variant = 0;
            HuSprPosSet(lbl_1_bss_606[index], 0, 35, 0);
        } else if (variant == 1) {
            HuSprPosSet(lbl_1_bss_606[index], 0, 105, 0);
        } else {
            HuSprPosSet(lbl_1_bss_606[index], 0, 0, 0);
        }
    }
    HuSprBankSet(lbl_1_bss_606[index], bank, variant);
}

/* Moves and scales a sprite group along start -> via (-> end) at the given time. */
void fn_1_54E0(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end)
{
    Vec v;

    if (!end) {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, via, sizeof(Vec));
        } else {
            v.x = fn_1_23CA0(start->x, via->x, time, dur);
            v.y = fn_1_23CA0(start->y, via->y, time, dur);
            v.z = fn_1_23CA0(start->z, via->z, time, dur);
        }
    } else {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, end, sizeof(Vec));
        } else if (time <= dur / 2) {
            v.x = fn_1_23CA0(start->x, via->x, time, dur / 2);
            v.y = fn_1_23CA0(start->y, via->y, time, dur / 2);
            v.z = fn_1_23CA0(start->z, via->z, time, dur / 2);
        } else {
            v.x = fn_1_23CA0(via->x, end->x, time - dur / 2, dur / 2);
            v.y = fn_1_23CA0(via->y, end->y, time - dur / 2, dur / 2);
            v.z = fn_1_23CA0(via->z, end->z, time - dur / 2, dur / 2);
        }
    }
    HuSprGrpPosSet(lbl_1_bss_606[index], v.x, v.y);
    HuSprGrpScaleSet(lbl_1_bss_606[index], v.z, v.z);
}

/* Writes the done flag of the script object bss_18. */
void fn_1_5A04(s16 value)
{
    OMOBJ *obj = lbl_1_bss_18;

    obj->mtnId[0] = value;
}

/* Tests whether the script object's frame counter reached 10. */
s16 fn_1_5A2C(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    if (obj->work[0] >= 10) {
        return 1;
    }
    return 0;
}

/* Runs a callback on the script object and waits for it to raise the done flag. */
void fn_1_5A64(OMOBJFUNC callback)
{
    OMOBJ *obj = lbl_1_bss_18;

    fn_1_5A04(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = callback;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

/* Creates the two script objects and the main object. */
void fn_1_5AF8(void)
{
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, fn_1_4C84);
}

/* Switches the model set of the setup scene: mode 0 shows models 0-4, mode 1 shows models 5-12 (and one of 7-12). */
void fn_1_5BA8(s16 mode)
{
    s16 i;
    OMOBJ *obj = lbl_1_bss_C;

    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 8; i++) {
            Hu3DModelAttrSet(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
    }
    if (mode == 1) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrSet(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 8; i++) {
            Hu3DModelAttrReset(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        for (i = 0; i < 6; i++) {
            if (i != lbl_1_bss_49A.boardNo) {
                Hu3DModelAttrSet(obj->mdlId[i + 7], 1);
            } else {
                Hu3DModelAttrReset(obj->mdlId[i + 7], 1);
            }
        }
    }
    Hu3DModelAttrSet(obj->mdlId[4], 1);
}

/* Init objfunc of the setup scene object bss_C: loads 13 character models (dir 0xB6, numbers 0-4 and 5-12),
 * remembers their motion ids, enables the shadow map on model 1 and poses the scene with mode 0. */
void fn_1_5E8C(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 5; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB60000 + i, HU_MEMNUM_OVL, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }
    for (i = 0; i < 8; i++) {
        obj->mdlId[i + 5] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB60005 + i, HU_MEMNUM_OVL, 2));
        obj->mtnId[i + 5] = Hu3DMotionIDGet(obj->mdlId[i + 5]);
    }
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    fn_1_5BA8(0);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Shows (nonzero) or hides (zero) the guide model. */
void fn_1_5FBC(s16 show)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (show == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

/* Walks the model along a fixed path for 90 frames, then shifts to its loop motion and stops. */
void fn_1_6020(OMOBJ *obj)
{
    Vec v[2] = { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, 800.0f } };

    fn_1_24938(obj->mdlId[0], &v[0], &v[1], obj->work[0], 60.0f, 30.0f);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

/* Starts the guide walking along its path (second motion, double speed) and waits until it finishes. */
void fn_1_6128(void)
{
    OMOBJ *obj = lbl_1_bss_10;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = fn_1_6020;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
}

/* Once the current motion ends, shifts to the motion indexed by work[0] and stops. */
void fn_1_61CC(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

/* Shifts the guide to the given motion; if wait != -1, queues the follow-up motion index. */
void fn_1_6254(s16 motion, float shift, u32 attr, s16 wait)
{
    OMOBJ *obj = lbl_1_bss_10;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], 0.0f, shift, attr);
    if (wait != -1) {
        obj->work[0] = wait;
        obj->objFunc = fn_1_61CC;
    }
}

/* Plays a reaction sound for type 1 to 3 and shifts the guide to its third motion. */
void fn_1_62EC(s16 type)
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
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], 0.0f, 10.0f, 0);
    obj->work[0] = 0;
    obj->objFunc = fn_1_61CC;
}

/* Init objfunc of the guide object (bss_10): creates the guide model and its three motions, puts
 * it on the shadow layer and places it (a different spot when the menu is entered fresh). */
void fn_1_63A8(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB6000D, HU_MEMNUM_OVL, 2));
    for (i = 0; i < 3; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB6000E + i, HU_MEMNUM_OVL, 2));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(obj->mdlId[0]);
    if (lbl_1_bss_0 == 0) {
        Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 300.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    } else {
        Hu3DModelPosSet(obj->mdlId[0], -290.0f, 0.0f, 800.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 30.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Shows (nonzero) or hides (0) the eight walker models. */
void fn_1_65D4(s16 show)
{
    MDPARTY_WALKER *w = NULL;
    s16 i = 0;

    for (w = lbl_1_bss_A0; i < 8; i++, w++) {
        if (show == 0) {
            Hu3DModelAttrSet(w->model, 1);
        } else {
            Hu3DModelAttrReset(w->model, 1);
        }
    }
}

/* Objfunc of the crowd object bss_14: every frame each of the two crowd members waits a random time, then
 * picks a new random motion speed (1 or 2). */
void fn_1_6654(OMOBJ *obj)
{
    MDPARTY_WALKER *w;
    s16 i;
    s16 speed;

    for (i = 0; i < 2; i++) {
        w = &lbl_1_bss_A0[i];
        switch (w->state) {
            case 0:
                speed = frandmod(2) + 1;
                Hu3DMotionSpeedSet(w->model, speed);
                Hu3DMotionShapeSpeedSet(w->model, speed);
                w->timer = 0;
                w->limit = frandmod(180) + 180;
                w->state = 1;
                break;
            case 1:
                if (++w->timer > w->limit) {
                    w->state = 0;
                }
                break;
        }
    }
}

/* Init objfunc of the crowd object bss_14: creates the two crowd models with their motions, 8 scaled
 * shape-animated background models and 2 front models placed on a circle (data_5D8). */
void fn_1_678C(OMOBJ *obj)
{
    float val;
    MDPARTY_WALKER *w;
    float rad;
    Vec pos;
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB60011, HU_MEMNUM_OVL, 2));
    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB60011, HU_MEMNUM_OVL, 2));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB60014, HU_MEMNUM_OVL, 2));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB60015, HU_MEMNUM_OVL, 2));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[1], HuDataSelHeapReadNum(0xB60012, HU_MEMNUM_OVL, 2));
    obj->mtnId[3] = Hu3DJointMotion(obj->mdlId[1], HuDataSelHeapReadNum(0xB60013, HU_MEMNUM_OVL, 2));
    i = 0;
    w = lbl_1_bss_A0;
    for (; i < 8; i++, w++) {
        w->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB60011, HU_MEMNUM_OVL, 2));
        w->mtnA = obj->mtnId[2];
        w->mtnB = obj->mtnId[3];
        val = 1.0f + 0.2f * frandf();
        Hu3DModelPosSet(w->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(w->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(w->model, val, val, val);
        Hu3DModelAttrSet(w->model, 1);
        Hu3DMotionShapeSet(w->model, w->mtnA);
        Hu3DModelAttrSet(w->model, 0x40000040);
        Hu3DModelShadowSet(w->model);
    }
    for (i = 0; i < 2; i++) {
        w = &lbl_1_bss_A0[i];
        val = lbl_1_data_5D8[i].y;
        rad = 100.0f;
        pos.x = lbl_1_data_5D8[i].x + rad * sin(M_PI * val / 180.0);
        pos.y = 0.0f;
        pos.z = lbl_1_data_5D8[i].z + rad * cos(M_PI * val / 180.0);
        val -= 180.0f;
        Hu3DModelPosSetV(w->model, &pos);
        Hu3DModelRotSet(w->model, 0.0f, val, 0.0f);
        Hu3DModelAttrReset(w->model, 1);
        Hu3DMotionShapeSet(w->model, w->mtnA);
        Hu3DModelAttrSet(w->model, 0x40000040);
    }
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    Hu3DModelAttrSet(obj->mdlId[1], 1);
    obj->objFunc = fn_1_6654;
    omSetStatBit(obj, 0x100);
}

/* show == 0 hides the two hook models; otherwise plays the sounds, shows them and starts the hook effect. */
void fn_1_6B84(s16 show)
{
    HU3D_MODEL *model = NULL;
    s16 *hook = NULL;
    s32 unused = 0;

    if (show == 0) {
        Hu3DModelAttrSet((&lbl_1_bss_96)[0], 1);
        Hu3DModelAttrSet((&lbl_1_bss_96)[1], 1);
        lbl_1_bss_9A = 0;
    } else {
        HuAudFXPlay(0x38C);
        HuAudFXPlay(0x38D);
        Hu3DModelAttrReset((&lbl_1_bss_96)[0], 1);
        Hu3DModelAttrReset((&lbl_1_bss_96)[1], 1);
        model = &Hu3DData[(&lbl_1_bss_96)[0]];
        hook = model->hookData;
        hook[0x2C] = 1;
        lbl_1_bss_9A = 1;
        HuPrcVSleep();
        fn_1_5BA8(1);
        fn_1_5FBC(0);
        fn_1_65D4(0);
        HuPrcSleep(300);
    }
}

/* Particle hook for the setup-scene effect: lays out a 9 column grid, eases it in, then fades it. Raw offsets, the HU3D_PARTICLE header differs here. */
void fn_1_6CE4(HU3D_MODEL *model, MDPARTY_FXP *p)
{
    MDPARTY_FXENT *ent;
    s16 i;
    float v;

    if (p->state == 0) {
        return;
    }
    p->attr = 12;
    if (p->state == 1) {
        p->variant = frandmod(4);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->on = 1;
            ent->pos[0] = (float)((i % 9) * 200 - 0x32A);
            ent->pos[1] = (float)(0x43C - (i / 9) * 200);
            ent->pos[2] = -300.0f;
            ent->vel[0] = 0.0f;
            ent->vel[1] = 0.0f;
            ent->vel[2] = 0.0f;
            ent->scale[0] = 0.0f;
            ent->scale[1] = 0.0f;
            ent->scale[2] = 0.0f;
            ent->unk2C[0][0] = ent->unk2C[0][1] = 0.0f;
            ent->unk2C[1][0] = ent->unk2C[1][1] = 0.0f;
            ent->unk2C[2][0] = ent->unk2C[2][1] = 0.0f;
            ent->unk2C[3][0] = ent->unk2C[3][1] = 0.0f;
            ent->color[0] = 0xFF;
            ent->color[1] = 0xFF;
            ent->color[2] = 0xFF;
            ent->color[3] = 0xFF;
            ent->time = 0;
            switch (p->variant) {
            case 0:
                ent->time = i * -1;
                break;
            case 1:
                ent->time = (0x50 - i) * -1;
                break;
            case 2:
                ent->time = i * -1;
                break;
            case 3:
                ent->time = (0x50 - i) * -1;
                break;
            default:
                ent->time = i * -1;
                break;
            }
            ent->dur = 60;
        }
        p->state = 2;
        p->time = 0;
        p->dur = 180;
    }
    if (p->state == 2) {
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            v = fn_1_23CA0(0.0f, 450.0f, ent->time, ent->dur);
            ent->scale[0] = v;
            ent->scale[1] = v;
            ent->scale[2] = v;
            if (++ent->time > ent->dur) {
                ent->time = ent->dur + 10;
            }
        }
        if (++p->time > p->dur) {
            p->state = 3;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet((&lbl_1_bss_96)[1], 1);
        }
    }
    if (p->state == 3) {
        v = fn_1_23C5C(255.0f, 0.0f, p->time, p->dur);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->color[3] = (u8)v;
        }
        if (++p->time > p->dur) {
            p->state = 4;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet((&lbl_1_bss_96)[0], 1);
        }
    }
}

/* Copies the screen into the hook texture bss_9C while bss_9A is 0. */
void fn_1_71C8(void)
{
    if (lbl_1_bss_9C && lbl_1_bss_9A == 0) {
        Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, 1, lbl_1_bss_9C);
    }
}

/* Hook layer draw: full-screen textured quad from the copied framebuffer bss_9C. */
void fn_1_7234(HU3D_MODEL *model, Mtx *mtx)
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

/* Setup-scene effect: particle grid model plus the framebuffer-copy hook layer. */
void fn_1_75E8(void)
{
    ANIMDATA *anim;
    s16 m;

    fn_1_27628(4);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB60056, HU_MEMNUM_OVL, 2));
    m = fn_1_26F84(anim, 0x51, (HU3D_PARTICLE_HOOK)fn_1_6CE4, 1);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 7);
    (&lbl_1_bss_96)[0] = m;
    lbl_1_bss_9C = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
    Hu3DLayerHookSet(5, (HU3D_LAYER_HOOK)fn_1_71C8);
    m = Hu3DHookFuncCreate(fn_1_7234);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 6);
    (&lbl_1_bss_96)[1] = m;
    lbl_1_bss_9A = 0;
}

/* Sound pan object func: plays the effect when the guide motion passes a time, then pans it over 360 frames. */
void fn_1_7700(OMOBJ *obj)
{
    float t = Hu3DMotionTimeGet(lbl_1_bss_C->mdlId[2]);
    s16 pan;

    if (t >= 100.0f && obj->work[0] == 0) {
        obj->work[0] = 1;
        obj->work[2] = 0;
        lbl_1_data_5F0 = HuAudFXPlay(0x390);
    }
    if (obj->work[0] == 1) {
        pan = (s16)fn_1_23C5C(88.0f, 40.0f, (float)obj->work[2]++, 360.0f);
        if (lbl_1_data_5F0 != -1 && obj->work[2] <= 360) {
            HuAudFXPanning(lbl_1_data_5F0, pan);
        } else {
            obj->work[2] = 500;
        }
    }
    if (t <= 10.0f) {
        obj->work[0] = 0;
        obj->work[1] = 0;
    }
}

/* Clears the animator object bss_24 and installs fn_1_7700 (start != 0) or removes the objfunc. */
void fn_1_7878(s16 start)
{
    OMOBJ *obj = lbl_1_bss_24;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (start == 0) {
        obj->objFunc = NULL;
    } else {
        obj->objFunc = fn_1_7700;
    }
}

void fn_1_78DC(void)
{
}

/* Main process: runs the setup (fn_1_23134), fades out, then by result returns to the caller (0), calls the game
 * start overlay 0x80 (1) or goes to the board overlay once the preload is done (2, 3). */
void fn_1_78E0(void)
{
    s16 result;
    OMOVLHIS *his;
    OMOVLHIS *his2;

    result = fn_1_23134();
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_IN + 1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    switch (result) {
        case 0:
            omOvlReturnEx(1, 1);
            break;
        case 1:
            his = omOvlHisGet(0);
            omOvlHisChg(0, his->ovl, 1, lbl_1_bss_49A.boardNo);
            MBSaveInit(9);
            omOvlCallEx(0x80, 1, 0, 0);
            break;
        case 2:
        case 3:
            _ClearFlag(0x1000F);
            do {
                HuPrcVSleep();
            } while (lbl_1_bss_2A == 0);
            his2 = omOvlHisGet(0);
            omOvlHisChg(0, lbl_1_data_56C[GwSystem.boardNo], his2->evtno, his2->stat);
            omOvlGotoEx(lbl_1_data_56C[GwSystem.boardNo], 1, 0, 0);
            break;
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Main process setup: object manager, default setup values, camera, light, shadow, the script/page/guide objects,
 * the hook model of the scene effect, the dialog window frame and the 3 D background sprite, then the main
 * process fn_1_78E0. */
void fn_1_7A5C(void)
{
    MDPARTY_SETTING *rules;
    MDPARTY_PLAYER *player;
    s16 i;
    HU3D_LIGHTID light;
    HU3D_MODELID model;
    ANIMDATA *anim;
    ANIMDATA *anim2;
    HUSPR_GROUPID grpId;
    HUSPRID sprId;

    lbl_1_bss_8 = omInitObjMan(0x20, 0x2000);
    omGameSysInit(lbl_1_bss_8);
    rules = &lbl_1_bss_49A;
    player = lbl_1_bss_44A;
    lbl_1_bss_2B = 0;
    lbl_1_bss_2C = 0;
    lbl_1_bss_2D = 0;
    lbl_1_data_59C[0] = 1;
    lbl_1_data_59C[1] = 1;
    lbl_1_data_59C[2] = 1;
    lbl_1_data_59C[3] = 1;
    lbl_1_data_59C[4] = 1;
    lbl_1_data_59C[5] = 0;
    if (GWSaveFlagGet(1)) {
        lbl_1_bss_2B = 1;
    }
    if (GWSaveFlagGet(2)) {
        lbl_1_bss_2C = 1;
    }
    if (GWSaveFlagGet(3)) {
        lbl_1_bss_2D = 1;
    }
    if (GWSaveFlagGet(0x32)) {
        lbl_1_data_59C[5] = 1;
    }
    memset(rules, 0, sizeof(MDPARTY_SETTING));
    memset(player, 0, sizeof(lbl_1_bss_44A));
    for (i = 0; i < MDPARTY_PLAYER_NUM; i++, player++) {
        player->slot = i;
        player->team = i % 4;
        player->comF = 0;
        player->comDif = 1;
        player->padNo = i % 4;
        player->charNo = i;
        player->handicap = 0;
        player->order = i;
    }
    Hu3DCameraCreate(1);
    light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 255, 255, 255);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
    fn_1_FA0_Inline();
    fn_1_13E0();
    fn_1_2580C(10);
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, fn_1_4C84);
    fn_1_27628(4);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB60056, HU_MEMNUM_OVL, HEAP_DATA));
    model = fn_1_26F84(anim, 0x51, (HU3D_PARTICLE_HOOK)fn_1_6CE4, 1);
    Hu3DModelAttrSet(model, 1);
    Hu3DModelLayerSet(model, 7);
    (&lbl_1_bss_96)[0] = model;
    lbl_1_bss_9C = HuMemDirectMallocNum(HEAP_SYSTEM, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
    Hu3DLayerHookSet(5, (HU3D_LAYER_HOOK)fn_1_71C8);
    model = Hu3DHookFuncCreate(fn_1_7234);
    Hu3DModelAttrSet(model, 1);
    Hu3DModelLayerSet(model, 6);
    (&lbl_1_bss_96)[1] = model;
    lbl_1_bss_9A = 0;
    lbl_1_data_5D2 = HuWinExCreateFrame(242.0f, 306.0f, 0xFC, 0x20, -1, 0);
    HuWinBGTPLvlSet(lbl_1_data_5D2, 0.0f);
    HuWinDispOff(lbl_1_data_5D2);
    HuWinAttrSet(lbl_1_data_5D2, 0x4800);
    grpId = lbl_1_data_5D4 = HuSprGrpCreate(5);
    anim2 = HuSprAnimRead(HuDataSelHeapReadNum(0xB60016, HU_MEMNUM_OVL, HEAP_DATA));
    sprId = HuSprCreate(anim2, 0x1770, 0);
    HuSprGrpMemberSet(grpId, 0, sprId);
    HuSprGrpPosSet(grpId, 372.0f, 326.0f);
    HuSprGrpAttrSet(grpId, 4);
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, fn_1_5E8C);
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, fn_1_63A8);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_8, 0x1000, 0x10, 0x10, -1, fn_1_678C);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_8, 0x1000, 0, 0, -1, NULL);
    HuPrcChildCreate(fn_1_78E0, 0x3000, 0x3000, 0, lbl_1_bss_8);
}

#pragma dont_inline on
/* Entry body called by _prolog: prints the banner, saves the entry event/stat, frees the character data
 * and ARAM dirs, then builds the scene. */
void ObjectSetup(void)
{
    OSReport(lbl_1_data_5F4);
    OSReport(lbl_1_data_62A);
    OSReport(lbl_1_data_5F4);
    lbl_1_bss_0 = omovlevtno;
    lbl_1_bss_4 = omovlstat;
    _ClearFlag(0x1000F);
    _ClearFlag(0x10023);
    lbl_1_bss_2A = 0;
    CharDataClose(-1);
    HuARDirFree(0x80000);
    HuARDirFree(0x90000);
    HuARDirFree(0xF0000);
    fn_1_7A5C();
}

#pragma dont_inline reset
/* REL prolog: runs the constructors, then ObjectSetup (kept in main.c, not the shared executor). */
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
/* REL epilog: runs the destructors. */
void _epilog(void)
{
    const VoidFunc *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* Shared page layout animator step. Moves and scales the page sprite group a2 along the data_658 rows a4 -> a5
 * (-> a6 when a6 != -1) at the frame obj->work[0]; a3 selects the staggered form (20 frames, delayed by five
 * frames times the slot index obj->work[2]) over the plain 30 frame form, and obj->work[1] overrides the length. */
void fn_1_825C(OMOBJ *obj, s16 a2, s16 a3, s16 a4, s16 a5, s16 a6)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 delay;

    if (a3) {
        dur = 20;
    }
    delay = 0;
    if (a3) {
        delay = obj->work[2];
    }
    if (obj->work[1] != 0) {
        dur = obj->work[1];
        if (a3) {
            dur = obj->work[1] - 10;
        }
    }
    if (a6 == -1) {
        fn_1_54E0(a2, time - delay * 5, dur, &((Vec *)lbl_1_data_658)[a4],
            &((Vec *)lbl_1_data_658)[a5], NULL);
    } else {
        fn_1_54E0(a2, time - delay * 5, dur, &((Vec *)lbl_1_data_658)[a4],
            &((Vec *)lbl_1_data_658)[a5], &((Vec *)lbl_1_data_658)[a6]);
    }
}

/* Page 1 element animator (rules page: three panel groups 0x2F..0x31 and three value groups 0x32..0x34). Mode 0 sets
 * the page up (priorities, hides the value groups except the chosen members) and slides it in along rows 0x49 -> 0x4A,
 * mode 1 slides it out and hides the groups again. Returns 1 after 36 frames. */
s16 fn_1_90CC(OMOBJ *obj, s16 mode)
{
    s16 i;
    s16 j;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 3; i++) {
            fn_1_52FC(i + 0x2F, i * 10 + 0x14);
        }
        fn_1_52FC(lbl_1_bss_49A.mode + 0x2F, 10);
        for (i = 0; i < 3; i++) {
            fn_1_52FC(i + 0x32, i * 10 + 0x1E);
        }
        if (mode == 0) {
            for (i = 0; i < 3; i++) {
                fn_1_4EC8(i + 0x2F, NULL, 1);
            }
            fn_1_4FB4(0x32, 0, lbl_1_bss_49A.turnChoice + 1);
            fn_1_4FB4(0x33, 0, lbl_1_bss_49A.mgPack + 1);
            fn_1_4FB4(0x34, 0, lbl_1_bss_49A.bonusStar + 1);
        }
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            if (i == 0) {
                for (j = 0; j < 3; j++) {
                    fn_1_825C(obj, j + 0x2F, 0, 0x49, 0x4A, i + 0x45);
                }
            } else {
                fn_1_825C(obj, i + 0x31, 0, 0x49, 0x4A, i + 0x45);
            }
        }
    }
    if (mode == 1) {
        for (i = 0; i < 4; i++) {
            if (i == 0) {
                for (j = 0; j < 3; j++) {
                    fn_1_825C(obj, j + 0x2F, 0, i + 0x45, 0x4A, 0x49);
                }
            } else {
                fn_1_825C(obj, i + 0x31, 0, i + 0x45, 0x4A, 0x49);
            }
        }
    }
    if (++obj->work[0] > 0x23) {
        if (mode == 1) {
            for (i = 0; i < 3; i++) {
                fn_1_4EC8(i + 0x2F, NULL, 0);
            }
            for (i = 0; i < 3; i++) {
                fn_1_4EC8(i + 0x32, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 1 objfunc A: on the first frame shows the board-select group and hides panel groups 43-46; once the
 * slide in animator fn_1_90CC(0) finishes it shows the turn counter and tells the script object to go on. */
void fn_1_9754(OMOBJ *obj)
{
    s16 i;
    s16 no;
    s16 turn;
    s16 turnMax;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        fn_1_1B8C(1);
        for (i = 1; i < 5; i++) {
            no = i + 42;
            HuSprAttrSet(lbl_1_bss_606[no], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[no], 1, 4);
        }
    }
    if (fn_1_90CC(obj, 0)) {
        turnMax = GwSystem.turnMax;
        turn = GwSystem.turnNo;
        fn_1_1D04(1, turn, turnMax);
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 1 objfunc B: like fn_1_9754 but starts with the counter hidden and the slide animator in mode 1. */
void fn_1_9BD8(OMOBJ *obj)
{
    s16 i;
    s16 no;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        fn_1_1B8C(0);
        fn_1_1D04(0, 0, 0);
    }
    if (fn_1_90CC(obj, 1)) {
        for (i = 1; i < 5; i++) {
            no = i + 42;
            HuSprAttrSet(lbl_1_bss_606[no], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[no], 1, 4);
        }
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 2 element animator: for mode 0/2 slides the six element groups (12-17) in, for 1/3 slides them out
 * (fn_1_825C per group), sets their priorities and dims the locked ones on the first frame. Returns 1 after 36
 * frames. */
s16 fn_1_9ECC(OMOBJ *obj, s16 mode)
{
    HUSPR_GROUP *grp;
    HUSPR_GROUP *selGrp;
    s16 i;
    s16 j;
    s16 k;
    s16 sel;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 6; i++) {
            grp = &HuSprGrpData[lbl_1_bss_606[(s16)(12 + i)]];
            for (j = 0; j < grp->sprNum; j++) {
                HuSprPriSet(lbl_1_bss_606[(s16)(12 + i)], j, 80 + i * 10);
            }
        }
        sel = 12 + lbl_1_bss_49A.boardNo;
        selGrp = &HuSprGrpData[lbl_1_bss_606[sel]];
        for (k = 0; k < selGrp->sprNum; k++) {
            HuSprPriSet(lbl_1_bss_606[sel], k, 70);
        }
        for (i = 0; i < 6; i++) {
            if (lbl_1_data_59C[i] == 0) {
                HuSprColorSet(lbl_1_bss_606[12 + i], 1, 128, 128, 128);
            } else {
                HuSprColorSet(lbl_1_bss_606[12 + i], 1, 255, 255, 255);
            }
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 6; i++) {
                fn_1_4EC8(12 + i, NULL, 1);
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 6; i++) {
            fn_1_825C(obj, 12 + i, 0, 9, 10, (s16)i);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 6; i++) {
            fn_1_825C(obj, 12 + i, 0, (s16)i, 10, 9);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 6; i++) {
                fn_1_4EC8(12 + i, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

#pragma dont_inline on
/* Page 2 input objfunc: the D-pad moves the board selection on a 2x3 grid (up/down by 3, left/right by 1, wrapping),
 * then refreshes the board sheet highlight and keeps group 42 hidden. */
void fn_1_A31C(OMOBJ *obj)
{
    OMOBJ *setup;
    s16 i;
    s16 grp;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            lbl_1_bss_49A.boardNo -= 3;
            if (lbl_1_bss_49A.boardNo <= -1) {
                lbl_1_bss_49A.boardNo += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            lbl_1_bss_49A.boardNo += 3;
            if (lbl_1_bss_49A.boardNo >= 6) {
                lbl_1_bss_49A.boardNo -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if ((lbl_1_bss_49A.boardNo -= 1) <= -1) {
                lbl_1_bss_49A.boardNo += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if ((lbl_1_bss_49A.boardNo += 1) >= 6) {
                lbl_1_bss_49A.boardNo -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    if (obj->work[1] == 1) {
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        HuSprGrpPosSet(lbl_1_bss_606[31], 288.0f, 92.0f);
        for (i = 0; i < 6; i++) {
            if (i != lbl_1_bss_49A.boardNo) {
                HuSprAttrSet(lbl_1_bss_606[31], i, 4);
            } else {
                HuSprAttrReset(lbl_1_bss_606[31], i, 4);
            }
            HuSprTPLvlSet(lbl_1_bss_606[31], i, 0.0f);
        }
        setup->work[1] = 1;
        setup->objFunc = fn_1_1A20;
    }
    grp = 42;
    HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    HuSprAttrReset(lbl_1_bss_606[grp], 1, 4);
}

#pragma dont_inline reset
/* Page callback: installs the page animator fn_1_A31C and raises the script done flag. */
void fn_1_A6E0(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_A31C;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Cursor hide objfunc (page 2): hides members 0 and 1 of panel group 42 and tells the script object to go on. */
void fn_1_A718(OMOBJ *obj)
{
    s16 grp = 42;
    OMOBJ *scr;

    HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    obj->objFunc = NULL;
    scr = lbl_1_bss_18;
    scr->mtnId[0] = 1;
}

#pragma dont_inline on
/* Page 2 step 0: resets the selection, parks the element sheet and slides the elements in. */
void fn_1_A7BC(OMOBJ *obj)
{
    OMOBJ *setup;
    OMOBJ *script;
    s16 i;
    s16 grp;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.boardNo = 0;
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        HuSprGrpPosSet(lbl_1_bss_606[31], 288.0f, 92.0f);
        for (i = 0; i < 6; i++) {
            if (i != lbl_1_bss_49A.boardNo) {
                HuSprAttrSet(lbl_1_bss_606[31], i, 4);
            } else {
                HuSprAttrReset(lbl_1_bss_606[31], i, 4);
            }
            HuSprTPLvlSet(lbl_1_bss_606[31], i, 0.0f);
        }
        setup->work[1] = 1;
        setup->objFunc = fn_1_1A20;
    }
    if (fn_1_9ECC(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 2 step 1: slides the elements out and hides group 42. */
void fn_1_A940(OMOBJ *obj)
{
    OMOBJ *setup;
    s16 i;
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        for (i = 0; i < 6; i++) {
            if (i != lbl_1_bss_49A.boardNo) {
                HuSprAttrSet(lbl_1_bss_606[31], i, 4);
            } else {
                HuSprAttrReset(lbl_1_bss_606[31], i, 4);
            }
            HuSprTPLvlSet(lbl_1_bss_606[31], i, 0.0f);
        }
        setup->objFunc = fn_1_1A20;
        grp = 42;
        HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
        HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    }
    if (fn_1_9ECC(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 2 step 2: slides the elements in without moving the group. */
void fn_1_AAC0(OMOBJ *obj)
{
    OMOBJ *setup;
    OMOBJ *script;
    s16 i;
    s16 grp;

    if (obj->work[0] == 0) {
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        HuSprGrpPosSet(lbl_1_bss_606[31], 288.0f, 92.0f);
        for (i = 0; i < 6; i++) {
            if (i != lbl_1_bss_49A.boardNo) {
                HuSprAttrSet(lbl_1_bss_606[31], i, 4);
            } else {
                HuSprAttrReset(lbl_1_bss_606[31], i, 4);
            }
            HuSprTPLvlSet(lbl_1_bss_606[31], i, 0.0f);
        }
        setup->work[1] = 1;
        setup->objFunc = fn_1_1A20;
    }
    if (fn_1_9ECC(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 2 step 3: slides the elements out. */
void fn_1_AC34(OMOBJ *obj)
{
    OMOBJ *setup;
    OMOBJ *script;
    s16 i;
    s16 grp;

    if (obj->work[0] == 0) {
        setup = lbl_1_bss_C;
        setup->work[0] = 0;
        setup->work[1] = 0;
        setup->work[2] = 0;
        setup->work[3] = 0;
        for (i = 0; i < 6; i++) {
            if (i != lbl_1_bss_49A.boardNo) {
                HuSprAttrSet(lbl_1_bss_606[31], i, 4);
            } else {
                HuSprAttrReset(lbl_1_bss_606[31], i, 4);
            }
            HuSprTPLvlSet(lbl_1_bss_606[31], i, 0.0f);
        }
        setup->objFunc = fn_1_1A20;
    }
    if (fn_1_9ECC(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline reset
s16 fn_1_AD78(OMOBJ *obj, s16 mode)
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
        for (i = 0; i < 3; i++) {
            fn_1_52FC(47 + i, 80 + i * 10);
        }
        fn_1_52FC(47 + lbl_1_bss_49A.mode, 70);
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 3; i++) {
                fn_1_4EC8(47 + i, NULL, 1);
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 3; i++) {
            fn_1_825C(obj, 47 + i, 0, 11, 12, 6 + i);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 3; i++) {
            fn_1_825C(obj, 47 + i, 0, 6 + i, 12, 11);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 3; i++) {
                fn_1_4EC8(47 + i, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 3 member animator: for mode 0/2 slides the three mode groups (47-49) in, for 1/3 slides them out
 * (fn_1_825C per group), sets their priorities on the first frame. Returns 1 after 36 frames. */
#pragma dont_inline on
/* Page 3 input objfunc: left/right move the mode choice (0..2, wrapping) and group 43 stays hidden. */
void fn_1_B138(OMOBJ *obj)
{
    s16 grp;

    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--lbl_1_bss_49A.mode <= -1) {
                lbl_1_bss_49A.mode += 3;
            }
            obj->work[0] = 0;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++lbl_1_bss_49A.mode >= 3) {
                lbl_1_bss_49A.mode -= 3;
            }
            obj->work[0] = 0;
            HuAudFXPlay(0x25);
        }
    }
    grp = 43;
    HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    HuSprAttrReset(lbl_1_bss_606[grp], 1, 4);
}

#pragma dont_inline reset
/* Page callback: installs the page animator fn_1_B138 and raises the script done flag. */
void fn_1_B2B0(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = fn_1_B138;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Same as fn_1_A718 for panel group 43. */
void fn_1_B2E8(OMOBJ *obj)
{
    s16 grp = 43;
    OMOBJ *scr;

    HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
    HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    obj->objFunc = NULL;
    scr = lbl_1_bss_18;
    scr->mtnId[0] = 1;
}

#pragma dont_inline on
/* Page 3 step 0: clears the mode choice and runs the animator in mode 0. */
void fn_1_B38C(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.mode = 0;
    }
    if (fn_1_AD78(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 3 step 1: hides the member sheet group 43 and runs the animator in mode 1. */
void fn_1_B410(OMOBJ *obj)
{
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        grp = 43;
        HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
        HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    }
    if (fn_1_AD78(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline reset
/* Page exit handlers: when the page animator reports its step finished, remove the objfunc and
 * raise the script done flag. The same shape repeats for every page (step number differs). */
void fn_1_B4D8(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_AD78(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

void fn_1_B540(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_AD78(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 4 option animator: for mode 0/2 slides the three option groups (50-52) in, for 1/3 slides them out,
 * sets priorities and shows the current choices on the first frame. Returns 1 after 36 frames. */
s16 fn_1_B5A8(OMOBJ *obj, s16 mode)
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
        for (i = 0; i < 3; i++) {
            fn_1_52FC(50 + i, 80 + i * 10);
        }
        fn_1_52FC(50 + lbl_1_bss_49A.unk7, 70);
        if (mode == 0 || mode == 2) {
            fn_1_4FB4(50, 0, lbl_1_bss_49A.turnChoice + 1);
            fn_1_4FB4(51, 0, lbl_1_bss_49A.mgPack + 1);
            fn_1_4FB4(52, 0, lbl_1_bss_49A.bonusStar + 1);
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 3; i++) {
            fn_1_825C(obj, 50 + i, 0, 11, 12, 6 + i);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 3; i++) {
            fn_1_825C(obj, 50 + i, 0, 6 + i, 12, 11);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 3; i++) {
                fn_1_4EC8(50 + i, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 4 input objfunc: up/down changes the value of the selected rule row (turns, minigame pack, bonus star; the
 * row count wraps), left/right moves the row cursor bss_49A.unk7 (0 = turns, 1 = pack, 2 = bonus). Refreshes the
 * rule value groups, the arrow sprites around the selected row (members 2/3 beside the page, 0/1 above and below
 * the value group) and the row highlight. work[1] = a row move happened, work[2] = a value changed. */
void fn_1_BA08(OMOBJ *obj)
{
    s16 count;
    s16 grp2;
    s16 turn;
    s16 i;
    s16 pack;
    s16 grp;
    s16 bonus;
    s16 value;
    s16 sheet;

    obj->work[1] = 0;
    obj->work[2] = 0;
    switch (lbl_1_bss_49A.unk7) {
        case 0:
            value = lbl_1_bss_49A.turnChoice;
            count = 9;
            break;
        case 1:
            value = lbl_1_bss_49A.mgPack;
            count = 5;
            break;
        case 2:
            value = lbl_1_bss_49A.bonusStar;
            count = 2;
            break;
    }
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            value++;
            if (value >= count) {
                value -= count;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            obj->work[2] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            value--;
            if (value <= -1) {
                value += count;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            obj->work[2] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--lbl_1_bss_49A.unk7 <= -1) {
                lbl_1_bss_49A.unk7 += 3;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++lbl_1_bss_49A.unk7 >= 3) {
                lbl_1_bss_49A.unk7 -= 3;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        }
    }
    if (obj->work[2] == 1) {
        switch (lbl_1_bss_49A.unk7) {
            case 0:
                lbl_1_bss_49A.turnChoice = value;
                break;
            case 1:
                lbl_1_bss_49A.mgPack = value;
                break;
            case 2:
                lbl_1_bss_49A.bonusStar = value;
                break;
        }
    }
    turn = lbl_1_bss_49A.turnChoice + 1;
    fn_1_4FB4(0x32, 0, turn);
    pack = lbl_1_bss_49A.mgPack + 1;
    fn_1_4FB4(0x33, 0, pack);
    bonus = lbl_1_bss_49A.bonusStar + 1;
    fn_1_4FB4(0x34, 0, bonus);
    fn_1_27F8(0xC, -1, 288.0f, 200.0f, 198.0f, 0.0f);
    sheet = lbl_1_bss_49A.unk7 + 0x32;
    fn_1_27F8(3, sheet, 0.0f, 0.0f, 0.0f, 81.0f);
    if (obj->work[1] == 1) {
        fn_1_2AC4();
    }
    for (i = 0; i < 3; i++) {
        if (i == lbl_1_bss_49A.unk7) {
            grp = (s16)(i + 2) + 0x2A;
            HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
            HuSprAttrReset(lbl_1_bss_606[grp], 1, 4);
        } else {
            grp2 = (s16)(i + 2) + 0x2A;
            HuSprAttrSet(lbl_1_bss_606[grp2], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[grp2], 1, 4);
        }
    }
}

#pragma dont_inline on
/* Page 4 init: resets the pop scales and installs the page 4 input objfunc. */
void fn_1_C4D4(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    lbl_1_bss_3D4 = 1.5f;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D8[i] = 1.5f;
    }
    obj->objFunc = fn_1_BA08;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page 4 init callback: deactivates the four members, hides the member sheet and groups 44-46, ends the objfunc. */
void fn_1_C568(OMOBJ *obj)
{
    s16 i;
    s16 j;
    s16 grp;
    OMOBJ *script;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        HuSprAttrSet(lbl_1_bss_606[32], i, 4);
    }
    for (j = 0; j < 3; j++) {
        grp = 42 + (s16)(j + 2);
        HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
        HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
    }
    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page 4 step 0: sets the default turn count, minigame pack and bonus star, then runs the animator in mode 0. */
void fn_1_C670(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.turnChoice = 1;
        lbl_1_bss_49A.mgPack = 0;
        lbl_1_bss_49A.bonusStar = 1;
        lbl_1_bss_49A.unk7 = 0;
    }
    if (fn_1_B5A8(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 4 step 1: hides groups 44-46 on the first frame and runs the animator in mode 1. */
void fn_1_C724(OMOBJ *obj)
{
    s16 i;
    s16 grp;
    OMOBJ *script;

    if (obj->work[0] == 0) {
        for (i = 0; i < 3; i++) {
            grp = 42 + (s16)(i + 2);
            HuSprAttrSet(lbl_1_bss_606[grp], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[grp], 1, 4);
        }
    }
    if (fn_1_B5A8(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 4 step 2: clears unk7 and runs the animator in mode 2. */
void fn_1_C814(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk7 = 0;
    }
    if (fn_1_B5A8(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline reset
void fn_1_C898(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_B5A8(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 5 slot animator: for mode 0/2 slides the four slot groups (4-7) in, for 1/3 slides them out. Shows the
 * active slot count (unk6) and clears the sprite offset registry on the first and last frame. Returns 1 after
 * 36 frames. */
s16 fn_1_C900(OMOBJ *obj, s16 mode)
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
            fn_1_52FC(4 + i, 80 + i * 10);
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 4; i++) {
                if (i < lbl_1_bss_49A.unk6) {
                    fn_1_4FB4(4 + i, 0, 1);
                } else {
                    fn_1_4FB4(4 + i, 0, 2);
                }
            }
            fn_1_2F00(0);
            fn_1_120C();
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 4; i++) {
            fn_1_825C(obj, 4 + i, 0, 17, 18, 13 + i);
        }
    }
    if (mode == 1 || mode == 3) {
        for (i = 0; i < 4; i++) {
            fn_1_825C(obj, 4 + i, 0, 13 + i, 18, 17);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1 || mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_4EC8(4 + i, NULL, 0);
            }
            fn_1_2F00(0);
            fn_1_120C();
        }
        return 1;
    }
    return 0;
}

/* Page 5 input objfunc (number of COM players): the highest value is the number of free pads (HuPadStatGet == 0, at
 * least 1). Left/right steps bss_49A.unk6 inside 1..that count (wrapping), the first unk6 panels show the human
 * icon and the rest the COM icon, the slot flag `order` marks which panels take a free pad, and the arrow sprites
 * (members 2/3 beside the page) show when more than one choice exists. work[1] = value changed. */
void fn_1_CDD4(OMOBJ *obj)
{
    s16 num = 1;
    s16 cnt = 0;
    s16 i;

    obj->work[1] = 0;
    for (i = 0; i < 4; i++) {
        if (HuPadStatGet(i) == 0) {
            cnt++;
        }
    }
    if (cnt < num) {
        cnt = num;
    }
    if (cnt >= lbl_1_bss_49A.unk6) {
        if (++obj->work[0] > 10) {
            obj->work[0] = 100;
            if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                if (--lbl_1_bss_49A.unk6 < num) {
                    lbl_1_bss_49A.unk6 = cnt;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                if (++lbl_1_bss_49A.unk6 > cnt) {
                    lbl_1_bss_49A.unk6 = num;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    } else {
        lbl_1_bss_49A.unk6 = cnt;
        obj->work[0] = 0;
    }
    for (i = 0, num = lbl_1_bss_49A.unk6; i < 4; i++) {
        if (i < lbl_1_bss_49A.unk6) {
            fn_1_4FB4(i + 4, 0, 1);
        } else {
            fn_1_4FB4(i + 4, 0, 2);
        }
        if (i == 0 || (num > 0 && HuPadStatGet(i) == 0)) {
            num--;
            lbl_1_bss_44A[i].order = 0;
        } else {
            lbl_1_bss_44A[i].order = 1;
        }
    }
    fn_1_2A54();
    if (cnt > 1) {
        fn_1_27F8(0xC, -1, 288.0f, 200.0f, 198.0f, 0.0f);
    }
    if (obj->work[1] == 1) {
        fn_1_2AC4();
    }
}

#pragma dont_inline on
/* Page 5 init: resets the pop scales and installs the page 5 input objfunc. */
void fn_1_D4F8(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    lbl_1_bss_3D4 = 1.5f;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D8[i] = 1.5f;
    }
    obj->objFunc = fn_1_CDD4;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

#pragma dont_inline reset
/* Clears the four player slots' state and hides the four members of sprite group 32. */
void fn_1_D58C(OMOBJ *obj)
{
    s16 i;
    OMOBJ *scr;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        HuSprAttrSet(lbl_1_bss_606[32], i, 4);
    }
    obj->objFunc = NULL;
    scr = lbl_1_bss_18;
    scr->mtnId[0] = 1;
}

#pragma dont_inline on
/* Page 5 step 0: counts the connected controllers into unk6 (at least 1) on the first frame, then runs the animator in mode 0. */
void fn_1_D630(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk6 = 0;
        for (i = 0; i < 4; i++) {
            if (HuPadStatGet(i) == 0) {
                lbl_1_bss_49A.unk6++;
            }
        }
        if (lbl_1_bss_49A.unk6 < 1) {
            lbl_1_bss_49A.unk6 = 1;
        }
    }
    if (fn_1_C900(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 5 step 1: resets the 8 player slots to COM defaults (team = slot, slot 0 stays human) and runs the animator in mode 1. */
void fn_1_D724(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            lbl_1_bss_44A[i].comF = 1;
            lbl_1_bss_44A[i].comDif = 1;
            lbl_1_bss_44A[i].team = i;
            if (lbl_1_bss_44A[i].order == 0) {
                lbl_1_bss_44A[i].comF = 0;
            } else {
                lbl_1_bss_44A[i].comF = 1;
            }
            lbl_1_bss_44A[i].order = i;
        }
    }
    if (fn_1_C900(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 5 step 2: counts the connected controllers into unk6 (at least 1) on the first frame, then runs the animator in mode 2. */
void fn_1_D888(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk6 = 0;
        for (i = 0; i < 4; i++) {
            if (HuPadStatGet(i) == 0) {
                lbl_1_bss_49A.unk6++;
            }
        }
        if (lbl_1_bss_49A.unk6 < 1) {
            lbl_1_bss_49A.unk6 = 1;
        }
    }
    if (fn_1_C900(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline reset
void fn_1_D97C(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_C900(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 6 element animator (eight player layout: panels 0-3 with their character icons in groups 4-7 and 8-11,
 * like fn_1_FA30 for the four player layout). Mode 0 sets the page up (priorities, icon placement beside the
 * panel through the sprite offset registry, icon members by the slot state unk8) and slides it in, 3 slides it out
 * and hides everything again (clearing the registry), 1 and 2 slide between layouts. Returns 1 after 36 frames. */
s16 fn_1_D9E4(OMOBJ *obj, s16 mode)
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
            fn_1_52FC(i, 0x5A);
        }
        for (i = 0; i < 8; i++) {
            fn_1_52FC(i + 4, 0x50);
        }
        if (mode == 0) {
            for (i = 0; i < 4; i++) {
                fn_1_53A0(i, 0, 0);
                fn_1_4EC8(i, NULL, 1);
            }
            for (i = 0; i < 4; i++) {
                fn_1_5074(i + 4, -1, -30.0f, 0.0f, 0.45f, i);
                fn_1_5074(i + 8, -1, 30.0f, 0.0f, 0.45f, i);
                if (lbl_1_bss_44A[i].unk8 == 0) {
                    fn_1_4FB4(i + 4, 0, 2);
                    fn_1_4FB4(i + 8, 0, 2);
                }
                if (lbl_1_bss_44A[i].unk8 == 1) {
                    fn_1_4FB4(i + 4, 0, 1);
                    fn_1_4FB4(i + 8, 0, 2);
                }
                if (lbl_1_bss_44A[i].unk8 == 2) {
                    fn_1_4FB4(i + 4, 0, 1);
                    fn_1_4FB4(i + 8, 0, 1);
                }
            }
            fn_1_2F00(1);
        }
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_825C(obj, (s32)i, 1, i + 0x17, i + 0x13, -1); // MATCH HACK
        }
    }
    if (mode == 3) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_825C(obj, (s32)i, 1, i + 0x13, i + 0x17, -1); // MATCH HACK
        }
    }
    if (mode == 1) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_825C(obj, (s32)i, 1, i + 0x13, i + 0x1B, -1); // MATCH HACK
        }
    }
    if (mode == 2) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_825C(obj, (s32)i, 1, i + 0x1B, i + 0x13, -1); // MATCH HACK
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_4EC8(i, NULL, 0);
            }
            for (i = 0; i < 8; i++) {
                fn_1_4EC8(i + 4, NULL, 0);
            }
            fn_1_2F00(0);
            fn_1_120C();
        }
        return 1;
    }
    return 0;
}

/* Page 6 input: D-pad moves the cursor between the four pad slots (up/down) and changes the selected pad's unk8
 * (left/right); the slot markers and the row sprites follow. */
void fn_1_E70C(OMOBJ *obj)
{
    s16 lo;
    s16 hi;
    s16 i;

    lo = 0;
    hi = 3;
    obj->work[1] = 0;
    if (lbl_1_bss_49A.unk7 == 0) {
        lo = 1;
        hi = 2;
    }
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            if (--lbl_1_bss_49A.unk7 <= -1) {
                lbl_1_bss_49A.unk7 += 4;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            if (++lbl_1_bss_49A.unk7 >= 4) {
                lbl_1_bss_49A.unk7 -= 4;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (HuPadStatGet(lbl_1_bss_49A.unk7) == 0) {
                if (--lbl_1_bss_44A[lbl_1_bss_49A.unk7].unk8 < lo) {
                    lbl_1_bss_44A[lbl_1_bss_49A.unk7].unk8 += hi;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (HuPadStatGet(lbl_1_bss_49A.unk7) == 0) {
                if (++lbl_1_bss_44A[lbl_1_bss_49A.unk7].unk8 > 2) {
                    lbl_1_bss_44A[lbl_1_bss_49A.unk7].unk8 -= hi;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }
    for (i = 1; i < 4; i++) {
        if (HuPadStatGet(i) != 0) {
            lbl_1_bss_44A[i].unk8 = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_44A[i].unk8 == 0) {
            HuSprGrpAttrSet(lbl_1_bss_606[(s16)(i + 4)], 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 4)], 0, 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 4)], 2, 4);
            HuSprGrpAttrSet(lbl_1_bss_606[(s16)(i + 8)], 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 8)], 0, 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 8)], 2, 4);
        }
        if (lbl_1_bss_44A[i].unk8 == 1) {
            HuSprGrpAttrSet(lbl_1_bss_606[(s16)(i + 4)], 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 4)], 0, 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 4)], 1, 4);
            HuSprGrpAttrSet(lbl_1_bss_606[(s16)(i + 8)], 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 8)], 0, 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 8)], 2, 4);
        }
        if (lbl_1_bss_44A[i].unk8 == 2) {
            HuSprGrpAttrSet(lbl_1_bss_606[(s16)(i + 4)], 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 4)], 0, 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 4)], 1, 4);
            HuSprGrpAttrSet(lbl_1_bss_606[(s16)(i + 8)], 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 8)], 0, 4);
            HuSprAttrReset(lbl_1_bss_606[(s16)(i + 8)], 1, 4);
        }
    }
    fn_1_2A54();
    if (lbl_1_bss_49A.unk7 == 0 || HuPadStatGet(lbl_1_bss_49A.unk7) == 0) {
        fn_1_27F8(0xF, lbl_1_bss_49A.unk7, 0.0f, -4.0f, 84.0f, 36.0f);
    } else {
        fn_1_27F8(3, lbl_1_bss_49A.unk7, 0.0f, -4.0f, 84.0f, 36.0f);
    }
    if (obj->work[1] == 1) {
        fn_1_2AC4();
    }
}

#pragma dont_inline on
/* Page 6 init: resets the pop scales and installs the page 6 input objfunc. */
void fn_1_F42C(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    lbl_1_bss_3D4 = 1.0f;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D8[i] = 1.0f;
    }
    obj->objFunc = fn_1_E70C;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page cursor hide objfunc: hides the four cursor sprites of group 32 (same body as fn_1_D58C). */
void fn_1_F4C0(OMOBJ *obj)
{
    s16 i;
    OMOBJ *scr;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        HuSprAttrSet(lbl_1_bss_606[32], i, 4);
    }
    obj->objFunc = NULL;
    scr = lbl_1_bss_18;
    scr->mtnId[0] = 1;
}

/* Page 6 step 0: counts the connected controllers into slot unk8 flags of the four human slots (slot 0 is always 1), then runs the animator in mode 0. */
void fn_1_F564(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk7 = 0;
        for (i = 0; i < 4; i++) {
            if (HuPadStatGet(i) == 0) {
                lbl_1_bss_44A[i].unk8 = 1;
            } else {
                lbl_1_bss_44A[i].unk8 = 0;
            }
        }
        lbl_1_bss_44A[0].unk8 = 1;
    }
    if (fn_1_D9E4(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 6 step 1: fills the eight slots (slot i and i + 4 share team i % 4, all COM) and sets comF from the slot unk8 mode, then runs the animator in mode 1. */
void fn_1_F668(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            lbl_1_bss_44A[i].team = i % 4;
            lbl_1_bss_44A[i].comF = 1;
            lbl_1_bss_44A[i].comDif = 1;
            lbl_1_bss_44A[i].order = (s16)i; // MATCH HACK
            lbl_1_bss_44A[i + 4].team = i % 4;
            lbl_1_bss_44A[i + 4].comF = 1;
            lbl_1_bss_44A[i + 4].comDif = 1;
            lbl_1_bss_44A[i + 4].order = i + 4;
            if (lbl_1_bss_44A[i].unk8 == 0) {
                lbl_1_bss_44A[i].comF = 1;
                lbl_1_bss_44A[i + 4].comF = 1;
            }
            if (lbl_1_bss_44A[i].unk8 == 1) {
                lbl_1_bss_44A[i].comF = 0;
                lbl_1_bss_44A[i + 4].comF = 1;
            }
            if (lbl_1_bss_44A[i].unk8 == 2) {
                lbl_1_bss_44A[i].comF = 0;
                lbl_1_bss_44A[i + 4].comF = 0;
            }
        }
    }
    if (fn_1_D9E4(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 6 step 2: clears unk7 on the first frame, then runs the animator in mode 2. */
void fn_1_F944(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk7 = 0;
    }
    if (fn_1_D9E4(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline reset
void fn_1_F9C8(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_D9E4(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 7 element animator (player slot panels 0-3 with their character icons 4-11). Mode 0 sets the panels up
 * (priorities, variant banks, character icons placed beside their panel through the sprite offset registry, the
 * COM state decides which icon members show) and slides them in, 3 slides them out and hides everything again
 * (clearing the registry), 1 and 2 slide the panels between the layouts. Returns 1 after 36 frames. */
s16 fn_1_FA30(OMOBJ *obj, s16 mode)
{
    s16 lo = 0;
    s16 count = 4;
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (lbl_1_bss_49A.mode == 1) {
        lo = 1;
        count = 2;
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < count; i++) {
            fn_1_52FC(i, 0x5A);
        }
        for (i = 0; i < 4; i++) {
            fn_1_52FC(i + 4, 0x50);
        }
        if (mode == 0) {
            if (lbl_1_bss_49A.mode == 0) {
                for (i = 0; i < count; i++) {
                    fn_1_53A0(i, 0, 2);
                    fn_1_4EC8(i, NULL, 1);
                }
                for (i = 0; i < 4; i++) {
                    fn_1_5074(i + 4, -1, 0.0f, 0.0f, 0.45f, i);
                    if (lbl_1_bss_44A[i].comF == 0) {
                        fn_1_4FB4(i + 4, 0, 1);
                    } else {
                        fn_1_4FB4(i + 4, 0, 2);
                    }
                }
            } else {
                for (i = 0; i < count; i++) {
                    fn_1_53A0(i, 0, 0);
                    fn_1_4EC8(i, NULL, 1);
                }
                for (i = 0; i < 4; i++) {
                    if (lbl_1_bss_44A[i].order % 2 == 0) {
                        fn_1_5074(i + 4, -1, -30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                    } else {
                        fn_1_5074(i + 4, -1, 30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                    }
                    if (lbl_1_bss_44A[i].comF == 0) {
                        fn_1_4FB4(i + 4, 0, 1);
                    } else {
                        fn_1_4FB4(i + 4, 0, 2);
                    }
                }
            }
            fn_1_2F00(1);
        }
    }
    if (mode == 0) {
        if (lbl_1_bss_49A.mode == 0) {
            for (i = 0; i < count; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s32)i, 1, 0x17 + lo + i, 0x1B + lo + i, -1); // MATCH HACK
            }
        } else {
            for (i = 0; i < count; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s32)i, 1, 0x17 + lo + i, 0x13 + lo + i, -1); // MATCH HACK
            }
        }
    }
    if (mode == 3) {
        for (i = 0; i < count; i++) {
            obj->work[2] = i;
            fn_1_825C(obj, (s32)i, 1, 0x13 + lo + i, 0x17 + lo + i, -1); // MATCH HACK
        }
    }
    if (mode == 1) {
        for (i = 0; i < count; i++) {
            obj->work[2] = i;
            fn_1_825C(obj, (s32)i, 1, 0x13 + lo + i, 0x1B + lo + i, -1); // MATCH HACK
        }
    }
    if (mode == 2) {
        if (lbl_1_bss_49A.mode == 0) {
            for (i = 0; i < count; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s32)i, 1, 0x1B + lo + i, 0x17 + lo + i, -1); // MATCH HACK
            }
        } else {
            for (i = 0; i < count; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s32)i, 1, 0x1B + lo + i, 0x13 + lo + i, -1); // MATCH HACK
            }
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_4EC8(i, NULL, 0);
            }
            for (i = 0; i < 8; i++) {
                fn_1_4EC8(i + 4, NULL, 0);
            }
            fn_1_2F00(0);
            fn_1_120C();
        }
        return 1;
    }
    return 0;
}

/* Page 7 input objfunc (team layout, mode 1): left/right steps the layout row bss_49A.unk6 of data_4B5 (0..2,
 * wrapping), which assigns each of the four players its slot order and team (order / 2). The character icons of
 * the pair sit left or right of their team panel (registry offset -30 / +30, scale 0.45); arrows beside the page
 * pop on a D-pad press and icons whose entry changed get their pop scale. work[1] = the layout changed. */
void fn_1_10B74(OMOBJ *obj)
{
    s16 sel;
    s16 i;
    s16 k;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--lbl_1_bss_49A.unk6 <= -1) {
                lbl_1_bss_49A.unk6 += 3;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++lbl_1_bss_49A.unk6 >= 3) {
                lbl_1_bss_49A.unk6 -= 3;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_44A[i].order = lbl_1_data_4B5[lbl_1_bss_49A.unk6][i];
        lbl_1_bss_44A[i].team = lbl_1_bss_44A[i].order / 2;
        if (lbl_1_bss_44A[i].order % 2 == 0) {
            fn_1_5074(i + 4, -1, -30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
        } else {
            fn_1_5074(i + 4, -1, 30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
        }
    }
    fn_1_27F8(0xC, -1, 288.0f, 200.0f, 114.0f, 0.0f);
    if (obj->work[1] == 1) {
        fn_1_2AC4();
    }
    if (obj->work[1] == 1) {
        sel = lbl_1_bss_49A.unk6;
        fn_1_3104(sel);
    }
}

#pragma dont_inline on
/* Page 7 init: resets the pop scales to 1.5, the other scale list to 1.0 and installs the page 7 input objfunc. */
void fn_1_1146C(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;
    s16 j;

    lbl_1_bss_3D4 = 1.5f;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_3D8[i] = 1.5f;
    }
    lbl_1_bss_3D0 = 0;
    for (j = 0; j < 4; j++) {
        lbl_1_bss_3C0[j] = 1.0f;
    }
    obj->objFunc = fn_1_10B74;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page cursor hide objfunc: hides the four cursor sprites of group 32 (same body as fn_1_D58C). */
void fn_1_11554(OMOBJ *obj)
{
    s16 i;
    OMOBJ *scr;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        HuSprAttrSet(lbl_1_bss_606[32], i, 4);
    }
    obj->objFunc = NULL;
    scr = lbl_1_bss_18;
    scr->mtnId[0] = 1;
}

/* Page 7 step 0: in 2v2 mode on the first frame, pairs the slots (team = slot / 2), then runs the animator in mode 0. */
void fn_1_115F8(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (lbl_1_bss_49A.mode == 1 && obj->work[0] == 0) {
        lbl_1_bss_49A.unk6 = 0;
        for (i = 0; i < 4; i++) {
            lbl_1_bss_44A[i].team = i / 2;
            lbl_1_bss_44A[i].order = i;
        }
    }
    if (fn_1_FA30(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline reset
void fn_1_116FC(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_FA30(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

void fn_1_11764(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_FA30(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

void fn_1_117CC(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_FA30(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 9 element animator (the confirmation page of the party setup). Mode 0 slides the panels in one after the
 * other (five frames apart) and shows the help window per panel, 3 slides them out, hides the windows and resets
 * the character groups; 1 and 2 only play a sound and finish at once. Returns 1 when done. */
s16 fn_1_11834(OMOBJ *obj, s16 mode)
{
    s16 lo = 0;
    s16 count = 4;
    s16 i;
    s16 k;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (lbl_1_bss_49A.mode == 1) {
        lo = 1;
        count = 2;
    }
    if (obj->work[0] == 0) {
        obj->work[1] = 60;
    }
    if (mode == 0) {
        for (i = 0; i < count; i++) {
            obj->work[2] = i;
            if (lbl_1_bss_49A.mode == 0) {
                fn_1_825C(obj, (s32)i, 1, 0x1B + lo + i, 0x17 + lo + i, 0x3D + lo + i); // MATCH HACK
            } else {
                fn_1_825C(obj, (s32)i, 1, 0x1B + lo + i, 0x17 + lo + i, 0x41 + lo + i); // MATCH HACK
            }
            if (obj->work[0] - i * 5 == 25) {
                if (lbl_1_bss_49A.mode == 0) {
                    fn_1_53A0(i, 0, 99);
                } else {
                    fn_1_53A0(i, 0, 1);
                }
                fn_1_2500(i, 1);
                HuSprGrpAttrReset(lbl_1_bss_606[i + 0x35], 4);
            }
        }
    }
    if (mode == 3) {
        i = 0;
        while (i < count) {
            obj->work[2] = i;
            if (lbl_1_bss_49A.mode == 0) {
                fn_1_825C(obj, (s32)i, 1, 0x3D + lo + i, 0x17 + lo + i, 0x1B + lo + i); // MATCH HACK
            } else {
                fn_1_825C(obj, (s32)i, 1, 0x41 + lo + i, 0x17 + lo + i, 0x1B + lo + i); // MATCH HACK
            }
            if (obj->work[0] - i * 5 == 25) {
                if (lbl_1_bss_49A.mode == 0) {
                    fn_1_53A0(i, 0, 2);
                    fn_1_4EC8(lbl_1_bss_44A[i].charNo + 0x12, NULL, 0);
                    fn_1_3218(&lbl_1_bss_44A[i], 0, 0, 0);
                } else if (lbl_1_bss_49A.mode == 1) {
                    fn_1_53A0(i, 0, 0);
                    for (k = 0; k < 4; k++) {
                        if (i == lbl_1_bss_44A[k].team) {
                            fn_1_4EC8(lbl_1_bss_44A[k].charNo + 0x12, NULL, 0);
                            fn_1_3218(&lbl_1_bss_44A[k], 0, 0, 0);
                        }
                    }
                } else {
                    fn_1_53A0(i, 0, 0);
                    fn_1_4EC8(lbl_1_bss_44A[i].charNo + 0x12, NULL, 0);
                    fn_1_3218(&lbl_1_bss_44A[i], 0, 0, 0);
                    fn_1_4EC8(lbl_1_bss_44A[i + 4].charNo + 0x12, NULL, 0);
                    fn_1_3218(&lbl_1_bss_44A[i + 4], 0, 0, 0);
                }
                fn_1_2500(i, 0);
                HuSprGrpAttrSet(lbl_1_bss_606[i + 0x35], 4);
            }
            i++;
        }
    }
    if (mode == 1) {
        obj->work[0] = 70;
    }
    if (mode == 2) {
        obj->work[0] = 70;
    }
    if (++obj->work[0] > 65) {
        if (mode == 3) {
            for (i = 0; i < 12; i++) {
                fn_1_4EC8(0x12 + i, NULL, 0);
                fn_1_5218(0x12 + i, -1);
            }
            for (i = 0; i < 8; i++) {
                fn_1_3218(&lbl_1_bss_44A[i], 0, 0, 0);
                fn_1_5218(i + 0x22, -1);
                fn_1_5218(33, i + 8);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 9 input objfunc (handicap per player): up/down moves the selected slot bss_49A.unk7 (wrapping inside the
 * 4 or 2 listed players), left/right steps that slot's handicap 0..9. The arrow sprites follow the slot's row
 * (group 0x35 + slot) and pop on a D-pad press; the selected slot's scale is set to 2.0. work[1] = changed. */
void fn_1_13894(OMOBJ *obj)
{
    s16 count = 4;
    s16 sheet;
    s16 sheet2;
    s16 sel;

    obj->work[1] = 0;
    if (lbl_1_bss_49A.mode == 1) {
        count = 2;
    }
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            if (--lbl_1_bss_49A.unk7 <= -1) {
                lbl_1_bss_49A.unk7 += count;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            if (++lbl_1_bss_49A.unk7 >= count) {
                lbl_1_bss_49A.unk7 -= count;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--lbl_1_bss_44A[lbl_1_bss_49A.unk7].handicap <= -1) {
                lbl_1_bss_44A[lbl_1_bss_49A.unk7].handicap += 10;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++lbl_1_bss_44A[lbl_1_bss_49A.unk7].handicap >= 10) {
                lbl_1_bss_44A[lbl_1_bss_49A.unk7].handicap -= 10;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        }
    }
    sheet = lbl_1_bss_49A.unk7 + 0x35;
    fn_1_27F8(0xC, sheet, -2.0f, 0.0f, 42.0f, 20.0f);
    sheet2 = lbl_1_bss_49A.unk7 + 0x35;
    fn_1_27F8(3, sheet2, 0.0f, 0.0f, 42.0f, 20.0f);
    if (obj->work[1] == 1) {
        fn_1_2AC4();
    }
    if (obj->work[1] == 1) {
        sel = lbl_1_bss_49A.unk7;
        fn_1_2344(sel);
    }
}

/* Page 9 intro done: zeroes the scales, scales the current slot and hands over to fn_1_13894. */
void fn_1_141B0(OMOBJ *obj)
{
    OMOBJ *script;

    fn_1_2C5C(0.65f);
    fn_1_2344(lbl_1_bss_49A.unk7);
    obj->objFunc = fn_1_13894;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page 9 exit: clears the per player states and hides the sprites, then signals the script. */
void fn_1_14280(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_3E8[i] = 0;
        HuSprAttrSet(lbl_1_bss_606[32], i, 4);
    }
    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page 9 closing step: builds the help messages for the mode, hides the help windows, waits on fn_1_11834. */
void fn_1_14324(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk7 = 0;
        for (i = 0; i < 4; i++) {
            lbl_1_bss_44A[i].handicap = 0;
        }
        for (i = 0; i < 4; i++) {
            fn_1_2500(i, 0);
        }
    }
    if (fn_1_11834(obj, 0)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

void fn_1_14558(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_11834(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

void fn_1_145C0(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_11834(obj, 2)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

void fn_1_14628(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_11834(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 10 element animator (confirmation page: panel groups 0-3, the rule groups 0x2F..0x34 and the layout rows
 * 0x3D..0x67 of data_658; the rows used depend on the party mode). Mode 0 slides the page in (and hides the rule
 * value groups except the chosen members), 3 slides the panels out again, 1 slides everything out. After 36
 * frames returns 1; mode 1 then hides all groups, loads the per slot help messages and clears the registry. */
s16 fn_1_14690(OMOBJ *obj, s16 mode)
{
    int lo = 0;
    s16 count = 4;
    s16 i;
    s16 j;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (lbl_1_bss_49A.mode == 1) {
        lo = 1;
        count = 2;
    }
    if (obj->work[0] == 0 && mode == 0) {
        for (i = 0; i < 3; i++) {
            fn_1_4EC8(i + 0x2F, NULL, 1);
        }
        fn_1_4FB4(0x32, 0, (lbl_1_bss_49A.turnChoice + 1));
        fn_1_4FB4(0x33, 0, (lbl_1_bss_49A.mgPack + 1));
        fn_1_4FB4(0x34, 0, (lbl_1_bss_49A.bonusStar + 1));
    }
    if (lbl_1_bss_49A.mode == 0) {
        if (mode == 0) {
            for (i = 0; i < 4; i++) {
                obj->work[2] = 3 - i;
                fn_1_825C(obj, (s16)i, 1, i + 0x3D, i + 0x57, i + 0x4B);
            }
            for (i = 0; i < 4; i++) {
                obj->work[2] = 3 - i;
                if (i == 0) {
                    for (j = 0; j < 3; j++) {
                        fn_1_825C(obj, j + 0x2F, 1, i + 0x63, i + 0x5B, -1);
                    }
                } else {
                    fn_1_825C(obj, i + 0x31, 1, i + 0x63, i + 0x5B, -1);
                }
            }
        }
        if (mode == 3) {
            for (i = 0; i < 4; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s32)i, 1, i + 0x4B, i + 0x57, i + 0x3D); // MATCH HACK
            }
        }
        if (mode == 1) {
            for (i = 0; i < 4; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s16)i, 1, i + 0x4B, i + 0x53, -1);
            }
        }
        if (mode == 3 || mode == 1) {
            for (i = 0; i < 4; i++) {
                obj->work[2] = i;
                if (i == 0) {
                    for (j = 0; j < 3; j++) {
                        fn_1_825C(obj, j + 0x2F, 1, i + 0x5B, i + 0x63, -1);
                    }
                } else {
                    fn_1_825C(obj, i + 0x31, 1, i + 0x5B, i + 0x63, -1);
                }
            }
        }
    } else {
        if (mode == 0) {
            for (i = 0; i < count; i++) {
                obj->work[2] = 3 - i;
                fn_1_825C(obj, (s16)i, 1, 0x41 + lo + i, 0x4F + lo + i, -1);
            }
            for (i = 0; i < 4; i++) {
                obj->work[2] = 3 - i;
                if (i == 0) {
                    for (j = 0; j < 3; j++) {
                        fn_1_825C(obj, j + 0x2F, 1, i + 0x67, i + 0x5F, -1);
                    }
                } else {
                    fn_1_825C(obj, i + 0x31, 1, i + 0x67, i + 0x5F, -1);
                }
            }
        }
        if (mode == 3) {
            for (i = 0; i < count; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s16)i, 1, 0x4F + lo + i, 0x41 + lo + i, -1);
            }
        }
        if (mode == 1) {
            for (i = 0; i < count; i++) {
                obj->work[2] = i;
                fn_1_825C(obj, (s16)i, 1, 0x4F + lo + i, 0x53 + lo + i, -1);
            }
        }
        if (mode == 3 || mode == 1) {
            for (i = 0; i < 4; i++) {
                obj->work[2] = i;
                if (i == 0) {
                    for (j = 0; j < 3; j++) {
                        fn_1_825C(obj, j + 0x2F, 1, i + 0x5F, i + 0x67, -1);
                    }
                } else {
                    fn_1_825C(obj, i + 0x31, 1, i + 0x5F, i + 0x67, -1);
                }
            }
        }
    }
    if (++obj->work[0] > 0x23) {
        if (mode == 1) {
            for (i = 0; i < 0x3B; i++) {
                HuSprGrpAttrSet(lbl_1_bss_606[i], 4);
            }
            for (i = 0; i < 4; i++) {
                fn_1_2500(i, 0);
                HuSprGrpAttrSet(lbl_1_bss_606[i + 0x35], 4);
            }
            fn_1_120C();
        }
        return 1;
    }
    return 0;
}

/* Page 10 intro step: runs fn_1_14690 (step 0), then shows the board-select group at its upper position. */
void fn_1_15028(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_14690(obj, 0)) {
        fn_1_1B8C(2);
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 10 step 1: on its first frame resets the board-select group, then runs fn_1_14690 (step 1). */
void fn_1_15190(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        fn_1_1B8C(0);
    }
    if (fn_1_14690(obj, 1)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 10 step 3: same as fn_1_15190 but runs fn_1_14690 (step 3). */
void fn_1_152D4(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        fn_1_1B8C(0);
    }
    if (fn_1_14690(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

/* Page 8 slot list objfunc (script object bss_1C): every slot whose bss_86 state is 1 (sliding in) or -1 (sliding
 * out) moves its character group, its slot group and its slot marker along the data_658 rows (charNo + 0x1F ->
 * order + the first row of the party mode) over 10 frames, easing in or out and sinking the marker by a scale
 * term; when the ten frames are done the state becomes 2 (in) or -2 (out, which also resets the character
 * priority). */
void fn_1_15418(OMOBJ *obj)
{
    Vec out;
    s16 t;
    s16 pri;
    HUSPR_GROUP *grpData;
    s16 i;
    s16 k;
    s16 grp;
    MDPARTY_PLAYER *p;
    Vec from;
    HUSPR_GROUP *grpData2;
    Vec to;
    s16 homeRow = 0x1F;
    s16 k2;
    s16 dur;
    s16 grp2;
    s16 slotRow = 0x14;

    switch (lbl_1_bss_49A.mode) {
        case 0:
            slotRow = 0x2D;
            break;
        case 1:
            slotRow = 0x31;
            break;
        case 2:
            slotRow = 0x35;
            break;
    }
    for (i = 0; i < 8; i++) {
        p = &lbl_1_bss_44A[i];
        if (lbl_1_bss_86[i][0] == 1 || lbl_1_bss_86[i][0] == -1) {
            from.x = ((Vec *)lbl_1_data_658)[homeRow + p->charNo].x;
            from.y = ((Vec *)lbl_1_data_658)[homeRow + p->charNo].y;
            from.z = ((Vec *)lbl_1_data_658)[homeRow + p->charNo].z;
            to.x = ((Vec *)lbl_1_data_658)[slotRow + p->order].x;
            to.y = ((Vec *)lbl_1_data_658)[slotRow + p->order].y;
            to.z = ((Vec *)lbl_1_data_658)[slotRow + p->order].z;
            t = lbl_1_bss_86[p->slot][1];
            dur = 10;
            if (lbl_1_bss_86[i][0] == 1) {
                out.x = fn_1_23CA0(from.x, to.x, t, dur);
                out.y = fn_1_23CA0(from.y, to.y, t, dur);
                out.z = fn_1_23CA0(from.z, to.z, t, dur);
            } else {
                out.x = fn_1_23F40(to.x, from.x, t, dur);
                out.y = fn_1_23F40(to.y, from.y, t, dur);
                out.z = fn_1_23F40(to.z, from.z, t, dur);
            }
            HuSprGrpPosSet(lbl_1_bss_606[p->charNo + 0x12], out.x, out.y);
            HuSprGrpScaleSet(lbl_1_bss_606[p->charNo + 0x12], out.z, out.z);
            HuSprGrpPosSet(lbl_1_bss_606[p->slot + 0x22], out.x, out.y);
            HuSprGrpScaleSet(lbl_1_bss_606[p->slot + 0x22], out.z, out.z);
            if (p->comF == 1) {
                if (lbl_1_bss_86[i][0] == 1) {
                    out.z = fn_1_23CA0(-32.0f, 24.0f, t, dur);
                } else {
                    out.z = fn_1_23F40(24.0f, -32.0f, t, dur);
                }
            } else {
                if (lbl_1_bss_86[i][0] == 1) {
                    out.z = fn_1_23CA0(-26.0f, 24.0f, t, dur);
                } else {
                    out.z = fn_1_23F40(-26.0f, -32.0f, t, dur);
                }
            }
            HuSprPosSet(lbl_1_bss_606[33], p->slot + 8, out.x, out.y + out.z);
            grp = p->charNo + 0x12;
            grpData = &HuSprGrpData[lbl_1_bss_606[grp]];
            for (k = 0; k < grpData->sprNum; k++) {
                HuSprPriSet(lbl_1_bss_606[grp], k, 0x32);
            }
            if (++lbl_1_bss_86[i][1] > 10) {
                if (lbl_1_bss_86[i][0] == 1) {
                    lbl_1_bss_86[i][0] = 2;
                } else {
                    lbl_1_bss_86[i][0] = -2;
                    pri = p->charNo + 0x3C;
                    grp2 = p->charNo + 0x12;
                    grpData2 = &HuSprGrpData[lbl_1_bss_606[grp2]];
                    for (k2 = 0; k2 < grpData2->sprNum; k2++) {
                        HuSprPriSet(lbl_1_bss_606[grp2], k2, pri);
                    }
                }
            }
        }
    }
}

/* Clears the page slot table (bss_86) and installs the page animator fn_1_15418 on bss_1C. */
void fn_1_15D0C(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_86[i][0] = -2;
        lbl_1_bss_86[i][1] = 0;
    }
    lbl_1_bss_1C->objFunc = fn_1_15418;
}

/* Page 8 slot table check: returns 1 when the page object has finished, otherwise stops it once every slot is
 * unused or empty and returns 0. */
s16 fn_1_15D88(void)
{
    s16 count = 4;
    s16 i;

    if (lbl_1_bss_49A.mode == 2) {
        count = 8;
    }
    if (lbl_1_bss_1C->objFunc == NULL) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (lbl_1_bss_86[i][0] != 2 && lbl_1_bss_86[i][0] != -2) {
            break;
        }
    }
    if (i == count) {
        lbl_1_bss_1C->objFunc = NULL;
    }
    return 0;
}

/* Page 8 slot table check: returns 1 when the page object has finished or every slot is unused or empty. */
s16 fn_1_15E74(void)
{
    s16 count = 4;
    s16 i;

    if (lbl_1_bss_49A.mode == 2) {
        count = 8;
    }
    if (lbl_1_bss_1C->objFunc == NULL) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (lbl_1_bss_86[i][0] != 2 && lbl_1_bss_86[i][0] != -2) {
            break;
        }
    }
    if (i == count) {
        return 1;
    }
    return 0;
}

/* Page 8 slot table setter: stores val for slot *slot unless it already points that way (negative with -1,
 * positive with 1), and clears the second byte. */
void fn_1_15F54(s8 *slot, s8 val)
{
    if (lbl_1_bss_86[*slot][0] >= 0 || val != -1) {
        if (lbl_1_bss_86[*slot][0] <= 0 || val != 1) {
            lbl_1_bss_86[*slot][0] = val;
            lbl_1_bss_86[*slot][1] = 0;
        }
    }
}

/* Page 8 element animator. Per mode: 0 and 2 slide the twelve character sprite groups (0x12..0x1D) in from the
 * data_658 rows 0x2B/0x2C, 3 slides them out again, 1 slides in the characters nobody picked and first places
 * the picked ones (character group, slot marker group and the slot's bank sprite of group 33) next to the team
 * group of their slot through the sprite offset registry. Mode 3 first undoes those registry entries and moves
 * the slot marker groups onto the characters. Returns 1 after 36 frames. */
s16 fn_1_15FFC(OMOBJ *obj, s16 mode)
{
    s16 k;
    s16 lo = 0;
    s16 hi = 4;
    s16 count = 4;
    HUSPR_GROUP *grp;
    s16 i;
    s16 j;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (lbl_1_bss_49A.mode == 2) {
        count = 8;
    }
    if (lbl_1_bss_49A.mode == 1) {
        lo = 1;
        hi = 2;
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            grp = &HuSprGrpData[lbl_1_bss_606[(s16)(0x12 + i)]];
            for (j = 0; j < grp->sprNum; j++) {
                HuSprPriSet(lbl_1_bss_606[(s16)(0x12 + i)], j, 0x3C + i);
            }
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 12; i++) {
                fn_1_4EC8(0x12 + i, NULL, 1);
            }
        }
        if (mode == 3) {
            for (i = 0; i < 8; i++) {
                fn_1_3218(&lbl_1_bss_44A[i], 0, 0, 0);
                fn_1_5218(i + 0x22, -1);
                fn_1_5218(33, i + 8);
            }
        }
        if (mode == 1) {
            switch (lbl_1_bss_49A.mode) {
                case 0:
                    for (i = 0; i < 4; i++) {
                        fn_1_5074(lbl_1_bss_44A[i].charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                        fn_1_5074(lbl_1_bss_44A[i].slot + 0x22, -1, 0.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                        fn_1_5074(33, lbl_1_bss_44A[i].slot + 8, 0.0f, 24.0f, 1.0f, lbl_1_bss_44A[i].team);
                    }
                    break;
                case 1:
                    for (i = 0; i < 4; i++) {
                        if (lbl_1_bss_44A[i].order % 2 == 0) {
                            fn_1_5074(lbl_1_bss_44A[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                            fn_1_5074(lbl_1_bss_44A[i].slot + 0x22, -1, -30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                            fn_1_5074(33, lbl_1_bss_44A[i].slot + 8, -30.0f, 24.0f, 1.0f, lbl_1_bss_44A[i].team);
                        } else {
                            fn_1_5074(lbl_1_bss_44A[i].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                            fn_1_5074(lbl_1_bss_44A[i].slot + 0x22, -1, 30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                            fn_1_5074(33, lbl_1_bss_44A[i].slot + 8, 30.0f, 24.0f, 1.0f, lbl_1_bss_44A[i].team);
                        }
                    }
                    break;
                case 2:
                    for (i = 0; i < 4; i++) {
                        fn_1_5074(lbl_1_bss_44A[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                        fn_1_5074(lbl_1_bss_44A[i].slot + 0x22, -1, -30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                        fn_1_5074(33, lbl_1_bss_44A[i].slot + 8, -30.0f, 24.0f, 1.0f, lbl_1_bss_44A[i].team);
                        fn_1_5074(lbl_1_bss_44A[i + 4].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                        fn_1_5074(lbl_1_bss_44A[i + 4].slot + 0x22, -1, 30.0f, 0.0f, 0.45f, lbl_1_bss_44A[i].team);
                        fn_1_5074(33, lbl_1_bss_44A[i + 4].slot + 8, 30.0f, 24.0f, 1.0f, lbl_1_bss_44A[i].team);
                    }
                    break;
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 12; i++) {
            fn_1_825C(obj, 0x12 + i, 0, 0x2B, 0x2C, 0x1F + i);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 12; i++) {
            fn_1_825C(obj, 0x12 + i, 0, 0x1F + i, 0x2C, 0x2B);
        }
    }
    if (mode == 1) {
        for (i = 0; i < 12; i++) {
            for (k = 0; k < count; k++) {
                if (i == lbl_1_bss_44A[k].charNo) {
                    break;
                }
            }
            if (k == count) {
                fn_1_825C(obj, 0x12 + i, 0, 0x1F + i, 0x2C, 0x2B);
            }
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 12; i++) {
                fn_1_4EC8(0x12 + i, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Per slot sprite state of the player pages (fn_1_3218 with fixed flags): mode 0 hides the slot marker, 1 shows
 * the second marker member and the badge, 2 and 4 show the first member and the badge banked by COM level, 3 shows
 * the first member only. The slot table entry bss_86 (see fn_1_15F54) is set to -1 for modes 0 to 2 and to 1 for
 * 3 and 4. */
void fn_1_18368(MDPARTY_PLAYER *player, s8 mode)
{
    switch (mode) {
        case 0:
            fn_1_3218(player, 0, 0, 0);
            fn_1_15F54(&player->slot, -1);
            break;
        case 1:
            fn_1_3218(player, 0, 1, 1);
            fn_1_15F54(&player->slot, -1);
            break;
        case 2:
            fn_1_3218(player, 1, 0, 2);
            fn_1_15F54(&player->slot, -1);
            break;
        case 3:
            fn_1_3218(player, 1, 0, 0);
            fn_1_15F54(&player->slot, 1);
            break;
        case 4:
            fn_1_3218(player, 1, 0, 2);
            fn_1_15F54(&player->slot, 1);
            break;
    }
}

/* Moves the cell cursor (12 cells, 4 per row) with the d-stick of pad, skipping to the next candidate. Returns 0 if the
 * cursor did not move, 1 if it did. */
s16 fn_1_19418(s8 pad, MDPARTY_SETTING *rules)
{
    s16 ret = 1;
    s16 j;
    s16 dx = 0;
    s16 dy = 0;
    s16 idx = rules->unk5;

    if (HuPadDStkDown[pad] & PAD_BUTTON_UP) {
        dy = -1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_DOWN) {
        dy = 1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_LEFT) {
        dx = -1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_RIGHT) {
        dx = 1;
    }
    if (dx == 0 && dy == 0) {
        return 0;
    }
    lbl_1_bss_432[rules->unk5] = 0;
    while (TRUE) {
        idx += dx;
        idx = idx + dy * 4;
        if (idx <= -1) {
            idx += 12;
        }
        if (idx >= 12) {
            idx -= 12;
        }
        if (idx == rules->unk5) {
            break;
        }
        for (j = 0; j < 12; j++) {
            if (lbl_1_bss_432[idx] == 0) {
                break;
            }
        }
        if (j != 12) {
            break;
        }
    }
    if (idx == rules->unk5) {
        ret = 0;
    }
    rules->unk5 = idx;
    lbl_1_bss_432[rules->unk5] = 1;
    return ret;
}

/* Page 8 step 0: on the first frame frees every cell, resets the 8 slots to human setup (comDif 1, charNo = slot,
 * unk9 = 0) and installs the page animator, then runs the page 8 animator in mode 0. */
void fn_1_195FC(OMOBJ *obj)
{
    OMOBJ *guide;
    MDPARTY_PLAYER *p;
    s16 i;
    s16 j;
    s16 k;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            lbl_1_bss_432[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            p = &lbl_1_bss_44A[i];
            p->comDif = 1;
            p->charNo = i;
            p->unk9 = 0;
        }
        fn_1_15D0C();
    }
    if (fn_1_15FFC(obj, 0)) {
        obj->objFunc = NULL;
        guide = lbl_1_bss_18;
        guide->mtnId[0] = 1;
    }
}

/* Page 8 step 1: once every used slot (4, or 8 in mode 2) is placed (bss_86[i][0] is 2 or -2) it releases the page
 * animator; otherwise it keeps running the page 8 animator in mode 1. */
void fn_1_19750(OMOBJ *obj)
{
    s16 run;
    s16 unused = 4;
    s16 count = 4;
    s16 i;
    OMOBJ *guide;

    if (lbl_1_bss_49A.mode == 2) {
        count = 8;
    }
    if (lbl_1_bss_1C->objFunc == NULL) {
        run = 1;
    } else {
        for (i = 0; i < count; i++) {
            if (lbl_1_bss_86[i][0] != 2 && lbl_1_bss_86[i][0] != -2) {
                break;
            }
        }
        if (i == count) {
            lbl_1_bss_1C->objFunc = NULL;
        }
        run = 0;
    }
    if (run) {
        if (fn_1_15FFC(obj, 1)) {
            obj->objFunc = NULL;
            guide = lbl_1_bss_18;
            guide->mtnId[0] = 1;
        }
    }
}

/* Page 8 step 2: like step 0 but only clears the cells and the slot placement (unk9), then runs the page 8 animator
 * in mode 2. */
void fn_1_1989C(OMOBJ *obj)
{
    MDPARTY_PLAYER *p;
    OMOBJ *guide;
    s16 i;
    s16 j;
    s16 k;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            lbl_1_bss_432[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            p = &lbl_1_bss_44A[i];
            p->unk9 = 0;
        }
        fn_1_15D0C();
    }
    if (fn_1_15FFC(obj, 2)) {
        obj->objFunc = NULL;
        guide = lbl_1_bss_18;
        guide->mtnId[0] = 1;
    }
}

void fn_1_199E0(OMOBJ *obj)
{
    OMOBJ *script;

    if (fn_1_15FFC(obj, 3)) {
        obj->objFunc = NULL;
        script = lbl_1_bss_18;
        script->mtnId[0] = 1;
    }
}

#pragma dont_inline on
void fn_1_19A48(MDPARTY_PLAYER *player)
{
    s16 i;

    for (i = 0; i < 12; i++) {
        if (lbl_1_bss_432[i] == 0) {
            lbl_1_bss_432[i] = 1;
            break;
        }
    }
    player->charNo = i;
    fn_1_18368(player, 1);
}

/* Gives the player the first free cell (marks it taken) as its character slot and refreshes its marker. */
#pragma dont_inline reset
/* Page 8b main objfunc A (character pick for the human slots, one cooldown counter work[slot] per pad). unk9 is the
 * slot state: 0 browsing the character cells (d-stick via fn_1_19418, A takes the cell unless it is a locked
 * character, then goes to the COM level state, or straight to "ready" for a COM slot), 1 choosing the COM level
 * (left/right, A confirms, B goes back), 2 ready (B releases the pick; in mode 2 the second slot of the pair is
 * handled through the flag). Afterwards bss_49A.unk5 is set to 1 when every human slot is ready, which also makes
 * the next input pass run at once. */
void fn_1_19AE4(OMOBJ *obj)
{
    MDPARTY_PLAYER *p;
    s16 n;
    s16 flag;
    s16 i;
    s16 ch;

    n = 3;
    if (lbl_1_bss_2D == 1) {
        n = 4;
    }
    for (i = 0; i < 4; i++) {
        p = &lbl_1_bss_44A[i];
        if (p->comF == 1) {
            continue;
        }
        flag = 0;
        if (p->unk9 == 2 && lbl_1_bss_49A.mode == 2) {
            flag = 1;
            p = &lbl_1_bss_44A[i + 4];
        }
        if (++obj->work[i] <= 10) {
            continue;
        }
        obj->work[i] = 100;
        switch (p->unk9) {
            case 0:
                if (fn_1_19418(p->padNo, (MDPARTY_SETTING *)p)) {
                    fn_1_18368(p, 1);
                    obj->work[i] = 0;
                    HuAudFXPlay(0x25);
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_A) {
                    if (p->charNo == 10 && lbl_1_bss_2B == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    if (p->charNo == 11 && lbl_1_bss_2C == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    ch = p->charNo;
                    fn_1_0_Inline(ch);
                    lbl_1_bss_432[p->charNo] = 1;
                    p->unk9 = 2;
                    if (p->comF == 1) {
                        p->unk9 = 1;
                    }
                    if (p->unk9 == 2) {
                        if (flag == 0 && lbl_1_bss_49A.mode == 2) {
                            fn_1_19A48(&lbl_1_bss_44A[i + 4]);
                        }
                        fn_1_18368(p, 3);
                    } else {
                        fn_1_18368(p, 2);
                        fn_1_3588(p);
                    }
                    obj->work[i] = 0;
                } else if (flag == 1) {
                    if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                        HuAudFXPlay(0x28);
                        lbl_1_bss_432[p->charNo] = 0;
                        p->unk9 = 0;
                        fn_1_18368(p, 0);
                        obj->work[i] = 0;
                        p = &lbl_1_bss_44A[i];
                        lbl_1_bss_432[p->charNo] = 1;
                        p->unk9 = 0;
                        fn_1_18368(p, 1);
                    }
                }
                break;
            case 1:
                if (HuPadDStkDown[p->padNo] & PAD_BUTTON_LEFT) {
                    if (--p->comDif <= -1) {
                        p->comDif += n;
                    }
                    fn_1_18368(p, 2);
                    fn_1_3780(p, 0);
                    obj->work[i] = 0;
                } else if (HuPadDStkDown[p->padNo] & PAD_BUTTON_RIGHT) {
                    if (++p->comDif >= n) {
                        p->comDif -= n;
                    }
                    fn_1_18368(p, 2);
                    fn_1_3780(p, 1);
                    obj->work[i] = 0;
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_A) {
                    HuAudFXPlay(0x26);
                    p->unk9 = 2;
                    fn_1_18368(p, 4);
                    fn_1_36DC(p);
                    obj->work[i] = 0;
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    p->unk9 = 0;
                    fn_1_18368(p, 1);
                    fn_1_36DC(p);
                    obj->work[i] = 0;
                }
                break;
            case 2:
                if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    if (p->comF == 0) {
                        p->unk9 = 0;
                        fn_1_18368(p, 1);
                        obj->work[i] = 0;
                    } else if (p->comF == 1) {
                        p->unk9 = 1;
                        fn_1_18368(p, 2);
                        fn_1_3588(p);
                        obj->work[i] = 0;
                    }
                }
                break;
        }
    }
    n = 4;
    if (lbl_1_bss_49A.mode == 2) {
        n = 8;
    }
    lbl_1_bss_49A.unk5 = 0;
    if (lbl_1_bss_44A[0].unk9 == 0) {
        lbl_1_bss_49A.unk5 = -1;
    }
    for (i = 0; i < n; i++) {
        if (lbl_1_bss_44A[i % 4].comF == 0 && lbl_1_bss_44A[i].unk9 != 2) {
            break;
        }
    }
    if (i == n) {
        lbl_1_bss_49A.unk5 = 1;
    }
    if (lbl_1_bss_49A.unk5 == 1) {
        obj->work[0] = 100;
    }
}

/* Page 8b init objfunc B: for each of the 4 human setup slots, assigns the first free cell if the slot is unplaced
 * (unk9 == 0), or, if it is placed (unk9 == 1), refreshes its sprite group from the cell group and sets the face/ready
 * banks. Then switches to the page 8b main objfunc (fn_1_19AE4) and sets the guide motion. */
void fn_1_1A69C(OMOBJ *obj)
{
    MDPARTY_PLAYER *p;
    MDPARTY_SPRXFORM xf;
    OMOBJ *guide;
    HUSPR_GROUP *grp;
    HUSPRITE *spr;
    s16 slotA;
    s16 slotB;
    s16 cellA;
    s16 cellB;
    s16 j;
    s16 bank;
    s16 bankB;
    s16 src;
    s16 i;

    for (i = 0; i < 4; i++) {
        p = &lbl_1_bss_44A[i];
        if (p->comF == 1) {
            continue;
        }
        if (p->unk9 == 2 && lbl_1_bss_49A.mode == 2) {
            p = &lbl_1_bss_44A[i + 4];
        }
        if (p->unk9 == 0) {
            for (j = 0; j < 12; j++) {
                if (lbl_1_bss_432[j] == 0) {
                    lbl_1_bss_432[j] = 1;
                    break;
                }
            }
            p->charNo = j;
            fn_1_18368(p, 1);
        } else if (p->unk9 == 1) {
            slotA = p->slot + 34;
            cellA = p->charNo + 18;
            bank = 33;
            HuSprAttrSet(lbl_1_bss_606[slotA], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[slotA], 1, 4);
            HuSprAttrReset(lbl_1_bss_606[slotA], 0, 4);
            HuSprAttrSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), 4);
            HuSprAttrReset(lbl_1_bss_606[bank], (s16)(p->slot + 8), 4);
            src = lbl_1_bss_606[cellA];
            grp = &HuSprGrpData[src];
            spr = &HuSprData[grp->sprId[0]];
            xf.x = grp->pos.x;
            xf.y = grp->pos.y;
            xf.scale = grp->scale.x;
            if ((void *)0) {
                *(s16 *)0 = spr->prio;
            }
            HuSprGrpPosSet(lbl_1_bss_606[slotA], xf.x, xf.y);
            HuSprGrpScaleSet(lbl_1_bss_606[slotA], xf.scale, xf.scale);
            HuSprPosSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), xf.x, xf.y - 32.0f);
            if (lbl_1_bss_49A.mode == 2) {
                HuSprBankSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), (lbl_1_data_4C1 + 8)[p->slot]);
            } else {
                HuSprBankSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), lbl_1_data_4C1[p->slot]);
            }
            HuSprBankSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), (s16)(p->comDif + 13));
            slotB = p->slot + 34;
            cellB = p->charNo + 18;
            bankB = 33;
            HuSprAttrReset(lbl_1_bss_606[slotB], 2, 4);
            HuSprAttrReset(lbl_1_bss_606[slotB], 3, 4);
            HuSprPosSet(lbl_1_bss_606[slotB], 2, -52.0f, -48.0f);
            HuSprPosSet(lbl_1_bss_606[slotB], 3, 52.0f, -48.0f);
            HuSprBankSet(lbl_1_bss_606[bankB], (s16)(p->slot + 8), (s16)(p->comDif + 13));
        }
    }
    obj->objFunc = fn_1_19AE4;
    guide = lbl_1_bss_18;
    guide->mtnId[0] = 1;
}

/* Page 8b exit objfunc: frees the cell of each unplaced slot (unk9 == 0), hides the ready markers of placed slots
 * (unk9 == 1), then ends itself and sets the guide motion. */
void fn_1_1ABF0(OMOBJ *obj)
{
    MDPARTY_PLAYER *p;
    s16 bank;
    s16 cell;
    s16 slot;
    OMOBJ *guide;
    s16 i;
    for (i = 0; i < 4; i++) {
        p = &lbl_1_bss_44A[i];
        if (p->comF == 1) {
            continue;
        }
        if (p->unk9 == 2 && lbl_1_bss_49A.mode == 2) {
            p = &lbl_1_bss_44A[i + 4];
        }
        if (p->unk9 == 0) {
            lbl_1_bss_432[p->charNo] = 0;
            fn_1_18368(p, 0);
        } else if (p->unk9 == 1) {
            slot = p->slot + 34;
            cell = p->charNo + 18;
            bank = 33;
            HuSprAttrSet(lbl_1_bss_606[slot], 2, 4);
            HuSprAttrSet(lbl_1_bss_606[slot], 3, 4);
        }
    }
    obj->objFunc = NULL;
    guide = lbl_1_bss_18;
    guide->mtnId[0] = 1;
}

/* Page callback: clears two rule bytes, removes the objfunc and raises the script done flag. */
void fn_1_1AD80(OMOBJ *obj)
{
    OMOBJ *script;

    lbl_1_bss_49A.unk7 = 0;
    lbl_1_bss_49A.unk5 = 0;
    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Page 8b init objfunc: clears the cursor state and every slot's marker, then ends itself 16 frames later. */
void fn_1_1ADD4(OMOBJ *obj)
{
    MDPARTY_PLAYER *player;
    OMOBJ *guide;
    s16 i;

    if (obj->work[0] == 0) {
        lbl_1_bss_49A.unk7 = 0;
        lbl_1_bss_49A.unk5 = 0;
        for (i = 0; i < 12; i++) {
            lbl_1_bss_432[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            player = &lbl_1_bss_44A[i];
            player->unk9 = 0;
            fn_1_18368(player, 0);
        }
    }
    if (++obj->work[0] > 15) {
        obj->objFunc = NULL;
        guide = lbl_1_bss_18;
        guide->mtnId[0] = 1;
    }
}

/* Page 8c main objfunc (character pick for the extra slots of mode 2, one slot at a time: bss_49A.unk7 indexes the
 * pick order bss_418, bss_430 is the number of picks). Same slot states as fn_1_19AE4 but on pad 0 only: 0 browsing the
 * cells (A takes the cell, B steps back to the previous slot or, from the first, leaves with unk5 = -1), 1 choosing
 * the COM level (A confirms and advances to the next slot, or finishes with unk5 = 1; B goes back). Hands control to
 * fn_1_1B740 for each new slot and removes itself when done. */
void fn_1_1AEE8(OMOBJ *obj)
{
    s16 n;
    MDPARTY_PLAYER *p;
    s16 ch;

    n = 3;
    p = &lbl_1_bss_44A[lbl_1_bss_418[lbl_1_bss_49A.unk7]];
    if (lbl_1_bss_2D == 1) {
        n = 4;
    }
    lbl_1_bss_49A.unk5 = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        switch (p->unk9) {
            case 0:
                if (fn_1_19418(0, (MDPARTY_SETTING *)p)) {
                    fn_1_18368(p, 1);
                    obj->work[0] = 0;
                    HuAudFXPlay(0x25);
                } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    s16 bankGrp;
                    s16 charGrp;
                    s16 slotGrp;

                    if (p->charNo == 10 && lbl_1_bss_2B == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    if (p->charNo == 11 && lbl_1_bss_2C == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    ch = p->charNo;
                    fn_1_0_Inline(ch);
                    lbl_1_bss_432[p->charNo] = 1;
                    p->unk9 = 1;
                    fn_1_18368(p, 2);
                    slotGrp = p->slot + 0x22;
                    charGrp = p->charNo + 0x12;
                    bankGrp = 0x21;
                    HuSprAttrReset(lbl_1_bss_606[slotGrp], 2, 4);
                    HuSprAttrReset(lbl_1_bss_606[slotGrp], 3, 4);
                    HuSprPosSet(lbl_1_bss_606[slotGrp], 2, -52.0f, -48.0f);
                    HuSprPosSet(lbl_1_bss_606[slotGrp], 3, 52.0f, -48.0f);
                    HuSprBankSet(lbl_1_bss_606[bankGrp], p->slot + 8, p->comDif + 13);
                    obj->work[0] = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    lbl_1_bss_432[p->charNo] = 0;
                    p->unk9 = 0;
                    fn_1_18368(p, 0);
                    obj->work[0] = 0;
                    if (--lbl_1_bss_49A.unk7 >= 0) {
                        p = &lbl_1_bss_44A[lbl_1_bss_418[lbl_1_bss_49A.unk7]];
                        lbl_1_bss_432[p->charNo] = 1;
                        p->unk9 = 1;
                        obj->objFunc = fn_1_1B740;
                    } else {
                        lbl_1_bss_49A.unk7 = -1;
                        lbl_1_bss_49A.unk5 = -1;
                        obj->objFunc = NULL;
                    }
                }
                break;
            case 1:
                if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                    s16 bankGrp;
                    s16 charGrp;
                    s16 slotGrp;

                    if (--p->comDif <= -1) {
                        p->comDif += n;
                    }
                    fn_1_18368(p, 2);
                    slotGrp = p->slot + 0x22;
                    charGrp = p->charNo + 0x12;
                    bankGrp = 0x21;
                    HuSprBankSet(lbl_1_bss_606[bankGrp], p->slot + 8, p->comDif + 13);
                    HuAudFXPlay(0x25);
                    lbl_1_bss_380[p->slot][0] = 2.0f;
                    obj->work[0] = 0;
                } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                    s16 bankGrp;
                    s16 charGrp;
                    s16 slotGrp;

                    if (++p->comDif >= n) {
                        p->comDif -= n;
                    }
                    fn_1_18368(p, 2);
                    slotGrp = p->slot + 0x22;
                    charGrp = p->charNo + 0x12;
                    bankGrp = 0x21;
                    HuSprBankSet(lbl_1_bss_606[bankGrp], p->slot + 8, p->comDif + 13);
                    HuAudFXPlay(0x25);
                    lbl_1_bss_380[p->slot][1] = 2.0f;
                    obj->work[0] = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    s16 bankGrp;
                    s16 charGrp;
                    s16 slotGrp;

                    HuAudFXPlay(0x26);
                    p->unk9 = 2;
                    fn_1_18368(p, 4);
                    slotGrp = p->slot + 0x22;
                    charGrp = p->charNo + 0x12;
                    bankGrp = 0x21;
                    HuSprAttrSet(lbl_1_bss_606[slotGrp], 2, 4);
                    HuSprAttrSet(lbl_1_bss_606[slotGrp], 3, 4);
                    obj->work[0] = 0;
                    if (++lbl_1_bss_49A.unk7 < lbl_1_bss_430) {
                        obj->objFunc = fn_1_1B740;
                    } else {
                        lbl_1_bss_49A.unk7 = -1;
                        lbl_1_bss_49A.unk5 = 1;
                        obj->objFunc = NULL;
                    }
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    s16 bankGrp;
                    s16 charGrp;
                    s16 slotGrp;

                    HuAudFXPlay(0x28);
                    p->unk9 = 0;
                    fn_1_18368(p, 1);
                    slotGrp = p->slot + 0x22;
                    charGrp = p->charNo + 0x12;
                    bankGrp = 0x21;
                    HuSprAttrSet(lbl_1_bss_606[slotGrp], 2, 4);
                    HuSprAttrSet(lbl_1_bss_606[slotGrp], 3, 4);
                    obj->work[0] = 0;
                }
                break;
        }
        if (lbl_1_bss_49A.unk5 == 1 || lbl_1_bss_49A.unk5 == -1) {
            obj->work[0] = 100;
        }
    }
}

/* Page 8c init objfunc B: for the slot under the cursor assigns the first free cell if unplaced (unk9 == 0), or, if
 * placed (unk9 == 1), refreshes its sprite group from the cell group and sets the face/ready banks. Then switches to
 * the page 8c main objfunc (fn_1_1AEE8) and sets the guide motion. */
void fn_1_1B740(OMOBJ *obj)
{
    MDPARTY_PLAYER *p;
    MDPARTY_SPRXFORM xf;
    OMOBJ *guide;
    HUSPR_GROUP *grp;
    HUSPRITE *spr;
    s16 slotA;
    s16 slotB;
    s16 cellA;
    s16 cellB;
    s16 j;
    s16 bank;
    s16 bankB;
    s16 src;

    p = &lbl_1_bss_44A[lbl_1_bss_418[lbl_1_bss_49A.unk7]];
    if (p->unk9 == 0) {
        for (j = 0; j < 12; j++) {
            if (lbl_1_bss_432[j] == 0) {
                lbl_1_bss_432[j] = 1;
                break;
            }
        }
        p->charNo = j;
        fn_1_18368(p, 1);
    } else if (p->unk9 == 1) {
        fn_1_18368(p, 2);
        slotA = p->slot + 34;
        cellA = p->charNo + 18;
        bank = 33;
        HuSprAttrSet(lbl_1_bss_606[slotA], 0, 4);
        HuSprAttrSet(lbl_1_bss_606[slotA], 1, 4);
        HuSprAttrReset(lbl_1_bss_606[slotA], 0, 4);
        HuSprAttrSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), 4);
        HuSprAttrReset(lbl_1_bss_606[bank], (s16)(p->slot + 8), 4);
        src = lbl_1_bss_606[cellA];
        grp = &HuSprGrpData[src];
        spr = &HuSprData[grp->sprId[0]];
        xf.x = grp->pos.x;
        xf.y = grp->pos.y;
        xf.scale = grp->scale.x;
        if ((void *)0) {
            *(s16 *)0 = spr->prio;
        }
        HuSprGrpPosSet(lbl_1_bss_606[slotA], xf.x, xf.y);
        HuSprGrpScaleSet(lbl_1_bss_606[slotA], xf.scale, xf.scale);
        HuSprPosSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), xf.x, xf.y - 32.0f);
        if (lbl_1_bss_49A.mode == 2) {
            HuSprBankSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), (lbl_1_data_4C1 + 8)[p->slot]);
        } else {
            HuSprBankSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), lbl_1_data_4C1[p->slot]);
        }
        HuSprBankSet(lbl_1_bss_606[bank], (s16)(p->slot + 8), (s16)(p->comDif + 13));
        slotB = p->slot + 34;
        cellB = p->charNo + 18;
        bankB = 33;
        HuSprAttrReset(lbl_1_bss_606[slotB], 2, 4);
        HuSprAttrReset(lbl_1_bss_606[slotB], 3, 4);
        HuSprPosSet(lbl_1_bss_606[slotB], 2, -52.0f, -48.0f);
        HuSprPosSet(lbl_1_bss_606[slotB], 3, 52.0f, -48.0f);
        HuSprBankSet(lbl_1_bss_606[bankB], (s16)(p->slot + 8), (s16)(p->comDif + 13));
    }
    obj->objFunc = fn_1_1AEE8;
    guide = lbl_1_bss_18;
    guide->mtnId[0] = 1;
}

/* Page 8c exit objfunc: for the slot under the cursor frees its cell if unplaced (unk9 == 0) or hides its ready
 * markers if placed (unk9 == 1), then ends itself and sets the guide motion. */
void fn_1_1BC58(OMOBJ *obj)
{
    MDPARTY_PLAYER *p;
    s16 bank;
    s16 cell;
    s16 slot;
    OMOBJ *guide;

    p = &lbl_1_bss_44A[lbl_1_bss_418[lbl_1_bss_49A.unk7]];
    if (p->unk9 == 0) {
        lbl_1_bss_432[p->charNo] = 0;
        fn_1_18368(p, 0);
    } else if (p->unk9 == 1) {
        slot = p->slot + 34;
        cell = p->charNo + 18;
        bank = 33;
        HuSprAttrSet(lbl_1_bss_606[slot], 2, 4);
        HuSprAttrSet(lbl_1_bss_606[slot], 3, 4);
    }
    obj->objFunc = NULL;
    guide = lbl_1_bss_18;
    guide->mtnId[0] = 1;
}

/* Page 8c init objfunc: builds the list of slots (bss_418, count in bss_430, -1 terminated) that are not already set
 * to unk9 == 2, in the display order for the current mode (4 slots, or 8 in mode 2). Ends itself and sets the guide
 * motion. */
void fn_1_1BDB0(OMOBJ *obj)
{
    s16 count = 4;
    s16 num;
    s16 i;
    OMOBJ *guide;
    s16 order[3][8] = {
        { 0, 1, 2, 3, 4, 5, 6, 7 },
        { 0, 1, 2, 3, 4, 5, 6, 7 },
        { 0, 4, 1, 5, 2, 6, 3, 7 },
    };

    lbl_1_bss_49A.unk7 = 0;
    lbl_1_bss_49A.unk5 = 0;
    if (lbl_1_bss_49A.mode == 2) {
        count = 8;
    }
    for (i = 0, num = 0; i < count; i++) {
        if (lbl_1_bss_44A[order[lbl_1_bss_49A.mode][i]].unk9 != 2) {
            lbl_1_bss_418[num++] = order[lbl_1_bss_49A.mode][i];
        }
    }
    lbl_1_bss_430 = num;
    lbl_1_bss_418[num] = -1;
    obj->objFunc = NULL;
    guide = lbl_1_bss_18;
    guide->mtnId[0] = 1;
}

/* Guide reaction (type 0 also plays SE 0x28) and the window prompt 0x80037 with a yes/no choice. */
void fn_1_1BFDC(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    fn_1_62EC(3);
    fn_1_25EAC(2, 0x80037, 1, -1);
    fn_1_25DE4(1, 1);
}

/* Page 0 intro: waits five frames, on a first entry (evtno 0) clears the setup object and shows sprite group 30 at (288, 164),
 * starts BGM 4, runs the camera script (fn_1_7700) and fades in. Returns 1. */
s16 fn_1_1C094(void)
{
    HuPrcSleep(5);
    fn_1_194C(1);
    HuAudBGMPlay(4);
    fn_1_7878(1);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return 1;
}

/* Intro line (skipped when re-entering from a mode): guide greeting (SE 0x347), window message 0x80000, then shows
 * sprite group 30, starts the page object (fn_1_1864) and walks the guide (fn_1_6128), waits 60 frames. Returns 1. */
s16 fn_1_1C1C8(void)
{
    if (lbl_1_bss_0 == 1) {
        return 1;
    }
    fn_1_62EC(1);
    fn_1_25EAC(1, 0x80000, 1, -1);
    fn_1_25D38();
    fn_1_25C70();
    fn_1_194C(0);
    fn_1_6128();
    HuPrcSleep(60);
    return 1;
}

/* Yes/no confirm: guide asks (message 0x80003), yes returns 1 (via 25DE4), no returns 4, a third answer (2) re-asks
 * with message 0x80037 and returns 3 if declined. */
s16 fn_1_1C3B8(void)
{
    s16 ret;

    while (TRUE) {
        HuPrcVSleep();
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x80003, 1, -1);
        ret = fn_1_25DE4(1, 2);
        if (ret == 0) {
            HuAudFXPlay(0x27);
            fn_1_25C70();
            return 4;
        }
        if (ret == 1) {
            break;
        }
        if (ret == 2) {
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1) == 0) {
                return 3;
            }
        }
    }
    return 1;
}

/* Page 1: new game or saved game? Without save data returns 1. Otherwise loads the board save, copies the saved
 * rules into bss_49A and asks "continue the saved game?". Returns 6 (saved game chosen, preload restarted),
 * 1 (new game) or 0 (back). */
s16 fn_1_1C53C(s16 step)
{
    s16 choice;

    if (!GwCommon.saveEnableF) {
        return 1;
    }
    SLBoardLoad();
    if (GwSystem.tagF) {
        if (GwSystem.team) {
            lbl_1_bss_49A.mode = 2;
        } else {
            lbl_1_bss_49A.mode = 1;
        }
    } else {
        lbl_1_bss_49A.mode = 0;
    }
    lbl_1_bss_49A.boardNo = GwSystem.boardNo;
    lbl_1_bss_49A.turnChoice = GwSystem.turnMax / 5 - 2;
    lbl_1_bss_49A.mgPack = GwSystem.mgPack;
    lbl_1_bss_49A.bonusStar = GwSystem.bonusStarF;
    if (lbl_1_bss_49A.turnChoice < 0) {
        lbl_1_bss_49A.turnChoice = 0;
    }
    fn_1_5A64(fn_1_9754);
    while (1) {
        HuPrcVSleep();
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x80001, 1, -1);
        choice = fn_1_25DE4(1, 2);
        if (choice == 0) {
            HuAudFXPlay(0x27);
            _SetFlag(0x10023);
            fn_1_2D4();
            fn_1_25C70();
            choice = 6;
            break;
        } else if (choice == 1) {
            fn_1_62EC(2);
            fn_1_25EAC(2, 0x80002, 1, -1);
            choice = fn_1_25DE4(1, 1);
            if (choice == 0) {
                choice = 1;
                break;
            }
        } else if (choice == 2) {
            choice = 0;
            break;
        }
    }
    fn_1_5A64(fn_1_9BD8);
    return choice;
}

/* Page 2 flow: slides the element page in (step 0 or 1), lets the player pick a board with the D-pad objfunc and
 * A (locked boards refuse), B (back) or X (help). Returns 1 for a pick, 0 for back, 3 when help was shown. */
s16 fn_1_1C930(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_A7BC);
    } else if (step == 1) {
        fn_1_5A64(fn_1_AAC0);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_A6E0);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        if (lbl_1_data_59C[lbl_1_bss_49A.boardNo] == 1) {
            fn_1_25EAC(2, 0x80004 + lbl_1_bss_49A.boardNo, 0, -1);
        } else {
            fn_1_25EAC(2, 0x8000A, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (lbl_1_data_59C[lbl_1_bss_49A.boardNo] == 1) {
                fn_1_25EAC(2, 0x80004 + lbl_1_bss_49A.boardNo, 0, -1);
            } else {
                fn_1_25EAC(2, 0x8000A, 0, -1);
            }
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (lbl_1_data_59C[lbl_1_bss_49A.boardNo] == 1) {
                    HuAudFXPlay(0x26);
                    choice = 1;
                    break;
                }
                HuAudFXPlay(0x29);
                continue;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_A718);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_A940);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_AC34);
        }
        break;
    }
    return choice;
}

/* Outro line: slides sprite group 58 in from the right over 31 frames, the guide says message 0x8003A, then the group
 * slides back out to the left and is hidden off screen. */
void fn_1_1CED0(void)
{
    OMOBJ *obj;
    s16 i;
    float x;

    HuSprGrpPosSet(lbl_1_bss_606[58], 999.0f, 999.0f);
    HuSprGrpAttrReset(lbl_1_bss_606[58], 4);
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        x = fn_1_23CA0(864.0f, 288.0f, i, 30.0f);
        HuSprGrpPosSet(lbl_1_bss_606[58], x, 200.0f);
    }
    HuAudFXPlay(0x348);
    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], 0.0f, 10.0f, 0);
    obj->work[0] = 0;
    obj->objFunc = fn_1_61CC;
    fn_1_25EAC(2, 0x8003A, 1, -1);
    fn_1_25D38();
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        x = fn_1_23F40(288.0f, -288.0f, i, 30.0f);
        HuSprGrpPosSet(lbl_1_bss_606[58], x, 200.0f);
    }
    HuSprGrpPosSet(lbl_1_bss_606[58], 999.0f, 999.0f);
    HuSprGrpAttrSet(lbl_1_bss_606[58], 4);
}

/* Page 3 flow: slides the page in (step 0 or 1), shows the help text of the chosen mode and lets the player
 * confirm (A), go back (B) or ask for help (X). On a confirm in the 8 player mode the sprite group bss_606[58]
 * slides across the screen. Returns 1 for confirm, 0 for back. */
s16 fn_1_1D118(s16 step)
{
    s16 choice;
    s16 i;
    float x;

    if (step == 0) {
        fn_1_5A64(fn_1_B38C);
    } else if (step == 1) {
        fn_1_5A64(fn_1_B4D8);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_B2B0);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x8000B + lbl_1_bss_49A.mode, 0, -1);
        while (1) {
            HuPrcVSleep();
            fn_1_25EAC(2, 0x8000B + lbl_1_bss_49A.mode, 0, -1);
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_B2E8);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_B410);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_B540);
        }
        break;
    }
    if (choice == 1 && lbl_1_bss_49A.mode == 2) {
        HuSprGrpPosSet(lbl_1_bss_606[58], 999.0f, 999.0f);
        HuSprGrpAttrReset(lbl_1_bss_606[58], 4);
        for (i = 0; i <= 30; i++) {
            HuPrcVSleep();
            x = fn_1_23CA0(864.0f, 288.0f, i, 30.0f);
            HuSprGrpPosSet(lbl_1_bss_606[58], x, 200.0f);
        }
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x8003A, 1, -1);
        fn_1_25D38();
        for (i = 0; i <= 30; i++) {
            HuPrcVSleep();
            x = fn_1_23F40(288.0f, -288.0f, i, 30.0f);
            HuSprGrpPosSet(lbl_1_bss_606[58], x, 200.0f);
        }
        HuSprGrpPosSet(lbl_1_bss_606[58], 999.0f, 999.0f);
        HuSprGrpAttrSet(lbl_1_bss_606[58], 4);
    }
    return choice;
}

/* Page 4 flow: slides the option page in (step 0 or 1), then lets the player ask about the current option with
 * A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 fn_1_1D84C(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_C670);
    } else if (step == 1) {
        fn_1_5A64(fn_1_C814);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_C4D4);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        switch (lbl_1_bss_49A.unk7) {
            case 0:
                fn_1_25EAC(2, 0x8000E + lbl_1_bss_49A.turnChoice, 0, -1);
                break;
            case 1:
                fn_1_25EAC(2, 0x80017 + lbl_1_bss_49A.mgPack, 0, -1);
                break;
            case 2:
                fn_1_25EAC(2, 0x8001C + lbl_1_bss_49A.bonusStar, 0, -1);
                break;
        }
        while (1) {
            HuPrcVSleep();
            switch (lbl_1_bss_49A.unk7) {
                case 0:
                    fn_1_25EAC(2, 0x8000E + lbl_1_bss_49A.turnChoice, 0, -1);
                    break;
                case 1:
                    fn_1_25EAC(2, 0x80017 + lbl_1_bss_49A.mgPack, 0, -1);
                    break;
                case 2:
                    fn_1_25EAC(2, 0x8001C + lbl_1_bss_49A.bonusStar, 0, -1);
                    break;
            }
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_C568);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_C724);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_C898);
        }
        break;
    }
    return choice;
}

/* Page 5a flow (not for mode 2): animates the page in (step 0 or 1), then asks about the controller count (unk6)
 * with A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 fn_1_1DE48(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_D630);
    } else if (step == 1) {
        fn_1_5A64(fn_1_D888);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_D4F8);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x8001E + lbl_1_bss_49A.unk6, 0, -1);
        while (1) {
            HuPrcVSleep();
            fn_1_25EAC(2, 0x8001E + lbl_1_bss_49A.unk6, 0, -1);
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_D58C);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_D724);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_D97C);
        }
        break;
    }
    return choice;
}

/* Page 5b flow: animates the page in (step 0 or 1), then asks about the slot type of the current slot (unk7)
 * with A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 fn_1_1E32C(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_F564);
    } else if (step == 1) {
        fn_1_5A64(fn_1_F944);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_F42C);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x80025 - lbl_1_bss_44A[lbl_1_bss_49A.unk7].unk8, 0, -1);
        while (1) {
            HuPrcVSleep();
            fn_1_25EAC(2, 0x80025 - lbl_1_bss_44A[lbl_1_bss_49A.unk7].unk8, 0, -1);
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_F4C0);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_F668);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_F9C8);
        }
        break;
    }
    return choice;
}

/* Page 6 flow: animates the page in (step 0 or 1), then asks about the team setup
 * with A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 fn_1_1E848(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_115F8);
    } else if (step == 1) {
        fn_1_5A64(fn_1_11764);
    }
    if (lbl_1_bss_49A.mode == 0) {
        if (step == 0) {
            choice = 1;
        } else if (step == 1) {
            choice = 0;
        }
        return choice;
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_1146C);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x80038, 0, -1);
        while (1) {
            HuPrcVSleep();
            fn_1_25EAC(2, 0x80038, 0, -1);
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_11554);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_116FC);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_117CC);
        }
        break;
    }
    return choice;
}

/* Shows the setup window with message 0x20008 and the guide prompt 0x80039. */
static inline void fn_1_1ED58_MesOpen(void)
{
    fn_1_259C4(0x20000, 1);
    HuWinDispOn(lbl_1_data_5D2);
    HuSprGrpAttrReset(lbl_1_data_5D4, 4);
    HuWinMesSet(lbl_1_data_5D2, 0x20008);
    HuWinMesSpeedSet(lbl_1_data_5D2, 0);
    fn_1_62EC(2);
    fn_1_25EAC(2, 0x80039, 0, -1);
}

/* Closes the setup window and asks the 0x80037 question. */
static inline void fn_1_1ED58_Retry(void)
{
    fn_1_25A9C();
    HuWinDispOff(lbl_1_data_5D2);
    HuSprGrpAttrSet(lbl_1_data_5D4, 4);
    HuAudFXPlay(0x28);
    fn_1_1ED58_RetryAsk();
}

/* Page 8 character picker (shared by page flows 7a/7b). Gives every slot a character (kept ones, unk9 2 or 3, stay;
 * the rest get a random free one), shows the slot sprites for the mode (mode 1 splits slots by order parity, mode 2 puts
 * slots 4..7 on the right), then waits for a button: R resets the unlocked slots and restarts, A confirms (returns 1),
 * B restores the saved settings and returns 0, X asks a help question and returns 3 when answered no.
 * unk9: 0 free, 1 placed, 2 random pick, 3 kept. */
s16 fn_1_1ED58(void)
{
    MDPARTY_PLAYER *p;
    s16 ret;
    s16 count;
    s16 used[12];
    s16 i;

    ret = 0;
    memcpy(lbl_1_bss_7E, &lbl_1_bss_49A, 8);
    for (i = 0; i < 8; i++) {
        memcpy(&lbl_1_bss_2E[i * 10], &lbl_1_bss_44A[i], 10);
    }
    fn_1_1ED58_MesOpen();
    do {
        for (i = 0; i < 12; i++) {
            used[i] = 0;
        }
        if (lbl_1_bss_2B == 0) {
            used[10] = 1;
        }
        if (lbl_1_bss_2C == 0) {
            used[11] = 1;
        }
        if (lbl_1_bss_49A.mode == 2) {
            count = 8;
        } else {
            count = 4;
        }
        for (i = 0; i < count; i++) {
            p = &lbl_1_bss_44A[i];
            if (p->unk9 == 2 || p->unk9 == 3) {
                used[p->charNo] = 1;
                p->unk9 = 3;
            }
        }
        for (i = 0; i < count; i++) {
            p = &lbl_1_bss_44A[i];
            if (p->unk9 != 3) {
                p->comDif = 1;
                p->unk9 = 2;
                do {
                    p->charNo = frandmod(12);
                } while (used[p->charNo] != 0);
                used[p->charNo] = 1;
            }
        }
        switch (lbl_1_bss_49A.mode) {
            case 0:
                for (i = 0; i < 4; i++) {
                    p = &lbl_1_bss_44A[i];
                    if (p->comF == 1) {
                        fn_1_3218(p, 1, 0, 2);
                    } else {
                        fn_1_3218(p, 1, 0, 0);
                    }
                    fn_1_5074(p->charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, p->team);
                    fn_1_5074(p->slot + 0x22, -1, 0.0f, 0.0f, 0.45f, p->team);
                    fn_1_5074(33, p->slot + 8, 0.0f, 24.0f, 1.0f, p->team);
                }
                break;
            case 1:
                for (i = 0; i < 4; i++) {
                    p = &lbl_1_bss_44A[i];
                    if (p->comF == 1) {
                        fn_1_3218(p, 1, 0, 2);
                    } else {
                        fn_1_3218(p, 1, 0, 0);
                    }
                    if (lbl_1_bss_44A[i].order % 2 == 0) {
                        fn_1_5074(p->charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, p->team);
                        fn_1_5074(p->slot + 0x22, -1, -30.0f, 0.0f, 0.45f, p->team);
                        fn_1_5074(33, p->slot + 8, -30.0f, 24.0f, 1.0f, p->team);
                    } else {
                        fn_1_5074(p->charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, p->team);
                        fn_1_5074(p->slot + 0x22, -1, 30.0f, 0.0f, 0.45f, p->team);
                        fn_1_5074(33, p->slot + 8, 30.0f, 24.0f, 1.0f, p->team);
                    }
                }
                break;
            case 2:
                for (i = 0; i < 4; i++) {
                    p = &lbl_1_bss_44A[i];
                    if (p->comF == 1) {
                        fn_1_3218(p, 1, 0, 2);
                    } else {
                        fn_1_3218(p, 1, 0, 0);
                    }
                    fn_1_5074(p->charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, p->team);
                    fn_1_5074(p->slot + 0x22, -1, -30.0f, 0.0f, 0.45f, p->team);
                    fn_1_5074(33, p->slot + 8, -30.0f, 24.0f, 1.0f, p->team);
                    p = &lbl_1_bss_44A[i + 4];
                    if (p->comF == 1) {
                        fn_1_3218(p, 1, 0, 2);
                    } else {
                        fn_1_3218(p, 1, 0, 0);
                    }
                    fn_1_5074(p->charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, p->team);
                    fn_1_5074(p->slot + 0x22, -1, 30.0f, 0.0f, 0.45f, p->team);
                    fn_1_5074(33, p->slot + 8, 30.0f, 24.0f, 1.0f, p->team);
                }
                break;
        }
        while (1) {
            HuPrcVSleep();
            if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                HuAudFXPlay(0x2C);
                for (i = 0; i < count; i++) {
                    p = &lbl_1_bss_44A[i];
                    if (p->unk9 != 3) {
                        fn_1_3218(p, 0, 0, 0);
                        fn_1_5218(p->charNo + 0x12, -1);
                        fn_1_5218(p->slot + 0x22, -1);
                        fn_1_5218(33, p->slot + 8);
                        HuSprGrpPosSet(lbl_1_bss_606[p->charNo + 0x12],
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].x,
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].y);
                        HuSprGrpScaleSet(lbl_1_bss_606[p->charNo + 0x12],
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].scale,
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].scale);
                        p->unk9 = 0;
                    }
                }
                ret = 7;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                ret = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                for (i = 0; i < count; i++) {
                    p = &lbl_1_bss_44A[i];
                    if (p->unk9 != 3) {
                        fn_1_3218(p, 0, 0, 0);
                        fn_1_5218(p->charNo + 0x12, -1);
                        fn_1_5218(p->slot + 0x22, -1);
                        fn_1_5218(33, p->slot + 8);
                        HuSprGrpPosSet(lbl_1_bss_606[p->charNo + 0x12],
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].x,
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].y);
                        HuSprGrpScaleSet(lbl_1_bss_606[p->charNo + 0x12],
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].scale,
                            ((MDPARTY_SPRXFORM *)lbl_1_data_658)[p->charNo + 0x1F].scale);
                        p->unk9 = 0;
                    } else {
                        fn_1_5218(p->charNo + 0x12, -1);
                        fn_1_5218(p->slot + 0x22, -1);
                        fn_1_5218(33, p->slot + 8);
                        p->unk9 = 2;
                    }
                }
                memcpy(&lbl_1_bss_49A, lbl_1_bss_7E, 8);
                for (i = 0; i < 8; i++) {
                    memcpy(&lbl_1_bss_44A[i], &lbl_1_bss_2E[i * 10], 10);
                }
                ret = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                fn_1_1ED58_Retry();
                if (fn_1_25DE4(1, 1) != 0) {
                    fn_1_1ED58_MesOpen();
                } else {
                    ret = 3;
                    break;
                }
            }
        }
    } while (ret == 7);
    if (ret != 0) {
        fn_1_25A9C();
        HuWinDispOff(lbl_1_data_5D2);
        HuSprGrpAttrSet(lbl_1_data_5D4, 4);
    }
    return ret;
}

/* Page 7a flow: slides the page in (step 0 or 1), shows the player slot help window and lets the player confirm
 * (unk5 == 1), go back (B, only with unk5 == -1), ask for help (X) or open the slot setup with R (when every slot
 * is placed). The slot setup fn_1_1ED58 returns 1 (done, flow result 7) or 3 (help). Returns 0 back, 1 or 7 done,
 * 3 help. */
s16 fn_1_215A4(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_1AD80);
    } else if (step == 1) {
        fn_1_5A64(fn_1_1ADD4);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_1A69C);
        fn_1_259C4(0x20000, 1);
        HuWinDispOn(lbl_1_data_5D2);
        HuSprGrpAttrReset(lbl_1_data_5D4, 4);
        HuWinMesSet(lbl_1_data_5D2, 0x20008);
        HuWinMesSpeedSet(lbl_1_data_5D2, 0);
        fn_1_62EC(2);
        if (lbl_1_bss_49A.mode != 2) {
            fn_1_25EAC(2, 0x80026, 0, -1);
        } else {
            fn_1_25EAC(2, 0x80027, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (lbl_1_bss_49A.mode != 2) {
                fn_1_25EAC(2, 0x80026, 0, -1);
            } else {
                fn_1_25EAC(2, 0x80027, 0, -1);
            }
            if (!fn_1_5A2C()) {
                continue;
            }
            if (lbl_1_bss_49A.unk5 == 1) {
                choice = 1;
                break;
            } else if (lbl_1_bss_49A.unk5 == -1 && (HuPadBtnDown[0] & PAD_BUTTON_B)) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_15E74()) {
                    HuAudFXPlay(0x2C);
                    choice = 7;
                    break;
                }
            }
        }
        if (choice != 7 && choice != 1) {
            fn_1_25A9C();
            HuWinDispOff(lbl_1_data_5D2);
            HuSprGrpAttrSet(lbl_1_data_5D4, 4);
        }
        fn_1_5A64(fn_1_1ABF0);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1) != 0) {
                continue;
            }
        }
        if (choice == 7) {
            choice = fn_1_1ED58();
            if (choice == 1) {
                choice = 7;
            } else if (choice != 3) {
                continue;
            }
        }
        break;
    }
    return choice;
}

/* Page 7b flow: like page 7a for a single slot (rules.unk7 indexes the slot order list bss_418). A free slot
 * (unk9 == 0) shows its numbered help, otherwise the text 0x80031. Returns 0 back, 1 or 7 done, 3 help. */
s16 fn_1_21BA4(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_1BDB0);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_1B740);
        fn_1_259C4(0x20000, 1);
        HuWinDispOn(lbl_1_data_5D2);
        HuSprGrpAttrReset(lbl_1_data_5D4, 4);
        HuWinMesSet(lbl_1_data_5D2, 0x20008);
        HuWinMesSpeedSet(lbl_1_data_5D2, 0);
        fn_1_62EC(2);
        if (lbl_1_bss_44A[lbl_1_bss_418[lbl_1_bss_49A.unk7]].unk9 == 0) {
            fn_1_260B0(2, 0x80028 + lbl_1_bss_430 - lbl_1_bss_49A.unk7, 0);
            fn_1_25EAC(2, 0x80028, 0, -1);
        } else {
            fn_1_25EAC(2, 0x80031, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (lbl_1_bss_49A.unk5 != -1) {
                if (lbl_1_bss_44A[lbl_1_bss_418[lbl_1_bss_49A.unk7]].unk9 == 0 && lbl_1_bss_49A.unk5 == 0) {
                    fn_1_260B0(2, 0x80028 + lbl_1_bss_430 - lbl_1_bss_49A.unk7, 0);
                    fn_1_25EAC(2, 0x80028, 0, -1);
                } else {
                    fn_1_25EAC(2, 0x80031, 0, -1);
                }
            }
            if (!fn_1_5A2C()) {
                continue;
            }
            if (lbl_1_bss_49A.unk5 == 1) {
                choice = 1;
                break;
            } else if (lbl_1_bss_49A.unk5 == -1) {
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_15E74()) {
                    HuAudFXPlay(0x2C);
                    choice = 7;
                    break;
                }
            }
        }
        if (choice != 7) {
            fn_1_25A9C();
            HuWinDispOff(lbl_1_data_5D2);
            HuSprGrpAttrSet(lbl_1_data_5D4, 4);
        }
        fn_1_5A64(fn_1_1BC58);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1) != 0) {
                continue;
            }
        }
        if (choice == 7) {
            choice = fn_1_1ED58();
            if (choice == 1) {
                choice = 7;
            } else if (choice != 3) {
                continue;
            }
        }
        break;
    }
    return choice;
}

/* Page 8 flow: animates the page in (step 0 or 1) and, when no slot is a COM player, runs the slot picker once;
 * otherwise runs it (and the follow up picker) until the user confirms. Returns 1 to confirm, 0 to go back. */
s16 fn_1_221E8(s16 step)
{
    s16 count = 0;
    s16 ret;
    s16 i;

    if (step == 0) {
        fn_1_5A64(fn_1_195FC);
    } else if (step == 1) {
        fn_1_5A64(fn_1_1989C);
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_44A[i].comF == 1) {
            count++;
        }
    }
    if (count == 0) {
        ret = fn_1_215A4(0);
        if (ret == 7) {
            ret = 1;
        }
        fn_1_25A9C();
        HuWinDispOff(lbl_1_data_5D2);
        HuSprGrpAttrSet(lbl_1_data_5D4, 4);
    } else {
        while (1) {
            HuPrcVSleep();
            ret = fn_1_215A4(step);
            step = 0;
            if (ret == 7) {
                ret = 1;
            } else if (ret == 1) {
                ret = fn_1_21BA4(0);
                if (ret == 0) {
                    step = 1;
                    continue;
                } else if (ret == 7) {
                    ret = 1;
                }
            }
            break;
        }
        fn_1_25A9C();
        HuWinDispOff(lbl_1_data_5D2);
        HuSprGrpAttrSet(lbl_1_data_5D4, 4);
    }
    if (ret == 1) {
        fn_1_5A64(fn_1_19750);
    } else if (ret == 0) {
        fn_1_5A64(fn_1_199E0);
    }
    return ret;
}

/* Page 9 flow: animates the page in (step 0 or 1), then shows the help line for the current slot (unk7) by mode
 * and waits for A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 fn_1_22518(s16 step)
{
    s16 choice;

    if (step == 0) {
        fn_1_5A64(fn_1_14324);
    } else if (step == 1) {
        fn_1_5A64(fn_1_145C0);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_5A64(fn_1_141B0);
        fn_1_259C4(0x20000, 1);
        fn_1_62EC(2);
        if (lbl_1_bss_49A.mode == 0) {
            fn_1_260B0(2, lbl_1_bss_400[lbl_1_bss_49A.unk7], 0);
            fn_1_25EAC(2, 0x80032, 0, -1);
        } else {
            fn_1_260B0(2, lbl_1_bss_400[lbl_1_bss_49A.unk7], 0);
            fn_1_25EAC(2, 0x80033, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (lbl_1_bss_49A.mode == 0) {
                fn_1_260B0(2, lbl_1_bss_400[lbl_1_bss_49A.unk7], 0);
                fn_1_25EAC(2, 0x80032, 0, -1);
            } else {
                fn_1_260B0(2, lbl_1_bss_400[lbl_1_bss_49A.unk7], 0);
                fn_1_25EAC(2, 0x80033, 0, -1);
            }
            if (!fn_1_5A2C()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        fn_1_25A9C();
        fn_1_5A64(fn_1_14280);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            fn_1_62EC(3);
            fn_1_25EAC(2, 0x80037, 1, -1);
            if (fn_1_25DE4(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_5A64(fn_1_14558);
        } else if (choice == 0) {
            fn_1_5A64(fn_1_14628);
        }
        break;
    }
    return choice;
}

/* Page 10 flow (confirmation): shows the confirm window. Choice 0 saves the settings, restarts the preload and
 * returns 5 (start); choice 1 returns 0 (back); choice 2 returns 2 (cancel), which resets all settings.
 * Any other result asks again. */
s16 fn_1_22B04(s16 back)
{
    s16 ret;
    s16 i;
    MDPARTY_SETTING *rules;
    MDPARTY_PLAYER *player;

    fn_1_5A64(fn_1_15028);
    while (1) {
        HuPrcVSleep();
        fn_1_62EC(2);
        fn_1_25EAC(2, 0x80034, 1, -1);
        ret = fn_1_25DE4(1, 1);
        if (ret == 0) {
            HuAudFXPlay(0x27);
            fn_1_6E4();
            fn_1_2D4();
            fn_1_62EC(1);
            fn_1_25EAC(2, 0x80036, 1, -1);
            HuPrcSleep(180);
            ret = 5;
            break;
        } else if (ret == 1) {
            ret = 0;
            break;
        } else if (ret == 2) {
            ret = 2;
            break;
        }
    }
    if (ret == 2 || ret == 5) {
        fn_1_25C70();
        fn_1_5A64(fn_1_15190);
    }
    if (ret == 0) {
        fn_1_5A64(fn_1_152D4);
    }
    if (ret == 2) {
        rules = &lbl_1_bss_49A;
        player = lbl_1_bss_44A;
        lbl_1_bss_2B = 0;
        lbl_1_bss_2C = 0;
        lbl_1_bss_2D = 0;
        lbl_1_data_59C[0] = 1;
        lbl_1_data_59C[1] = 1;
        lbl_1_data_59C[2] = 1;
        lbl_1_data_59C[3] = 1;
        lbl_1_data_59C[4] = 1;
        lbl_1_data_59C[5] = 0;
        if (GWSaveFlagGet(1)) {
            lbl_1_bss_2B = 1;
        }
        if (GWSaveFlagGet(2)) {
            lbl_1_bss_2C = 1;
        }
        if (GWSaveFlagGet(3)) {
            lbl_1_bss_2D = 1;
        }
        if (GWSaveFlagGet(0x32)) {
            lbl_1_data_59C[5] = 1;
        }
        memset(rules, 0, sizeof(MDPARTY_SETTING));
        memset(player, 0, sizeof(lbl_1_bss_44A));
        for (i = 0; i < MDPARTY_PLAYER_NUM; i++, player++) {
            player->slot = i;
            player->team = i % 4;
            player->comF = 0;
            player->comDif = 1;
            player->padNo = i % 4;
            player->charNo = i;
            player->handicap = 0;
            player->order = i;
        }
    }
    return ret;
}

/* Ending camera script: resets the script object, then shows the hook models like fn_1_6B84(1) and waits 300 frames. */
s16 fn_1_22FE8(void)
{
    fn_1_7878(0);
    fn_1_6B84(1);
    return 1;
}

/* Setup dispatcher: plays the intro (fade in, guide greeting), then walks the pages by step
 * number with a "came back" flag until a page returns an exit code: 3 leave (0), 4 start the
 * saved game (1), 5 and 6 show the ending scene and return 2 or 3. */
s16 fn_1_23134(void)
{
    s16 ret = 0;
    s16 step = MDPARTY_STEP_INTRO;
    s16 back = 0;

    fn_1_1C094();
    fn_1_1C1C8();
    if (lbl_1_bss_0 == 0) {
        step = MDPARTY_STEP_INTRO;
        back = 0;
    } else {
        step = MDPARTY_STEP_NEWLOAD;
        back = 0;
    }
    while (1) {
        HuPrcVSleep();
        switch (step) {
            case MDPARTY_STEP_INTRO: {
                ret = fn_1_1C3B8();
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_NEWLOAD;
                }
                break;
            }
            case MDPARTY_STEP_NEWLOAD:
                ret = fn_1_1C53C(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_PLAYERNUM;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_INTRO;
                }
                break;
            case MDPARTY_STEP_PLAYERNUM:
                ret = fn_1_1C930(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_PAGE3;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_INTRO;
                }
                break;
            case MDPARTY_STEP_PAGE3:
                ret = fn_1_1D118(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_PAGE4;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_PLAYERNUM;
                }
                break;
            case MDPARTY_STEP_PAGE4:
                ret = fn_1_1D84C(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_PAGE5;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_PAGE3;
                }
                break;
            case MDPARTY_STEP_PAGE5:
                if (lbl_1_bss_49A.mode != 2) {
                    ret = fn_1_1DE48(back);
                } else {
                    ret = fn_1_1E32C(back);
                }
                if (ret == 1) {
                    if (lbl_1_bss_49A.mode != 2) {
                        back = 0;
                        step = MDPARTY_STEP_PAGE6;
                    } else {
                        back = 0;
                        step = MDPARTY_STEP_PAGE7;
                    }
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_PAGE4;
                }
                break;
            case MDPARTY_STEP_PAGE6:
                ret = fn_1_1E848(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_PAGE7;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_PAGE5;
                }
                break;
            case MDPARTY_STEP_PAGE7:
                ret = fn_1_221E8(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_PAGE8;
                }
                if (ret == 0) {
                    if (lbl_1_bss_49A.mode != 2) {
                        back = 1;
                        step = MDPARTY_STEP_PAGE6;
                    } else {
                        back = 1;
                        step = MDPARTY_STEP_PAGE5;
                    }
                }
                break;
            case MDPARTY_STEP_PAGE8:
                ret = fn_1_22518(back);
                if (ret == 1) {
                    back = 0;
                    step = MDPARTY_STEP_CONFIRM;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_PAGE7;
                }
                break;
            case MDPARTY_STEP_CONFIRM:
                ret = fn_1_22B04(back);
                if (ret == 2) {
                    back = 0;
                    step = MDPARTY_STEP_PLAYERNUM;
                }
                if (ret == 0) {
                    back = 1;
                    step = MDPARTY_STEP_PAGE8;
                }
                break;
        }
        if (ret == 3) {
            return 0;
        }
        if (ret == 4) {
            return 1;
        }
        if (ret == 5) {
            fn_1_22FE8();
            return 2;
        }
        if (ret == 6) {
            fn_1_22FE8();
            return 3;
        }
    }
}
