/* Board capsule inventory, selection, throwing, collision, and visual effects. */
#include "dolphin.h"

#include "game/board/model.h"
#include "game/board/camera.h"
#include "game/hsfformat.h"
#include "game/window.h"
#include "game/board/masu.h"
#include "game/board/main.h"
#include "game/board/effect.h"
#include "game/object.h"
#include "game/data.h"
#include "game/sprite.h"
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "game/board/window.h"
#include "game/hsfload.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/gamework.h"
#include "game/printfunc.h"
#include "game/pad.h"

#include "string.h"
static s16 *CapsuleBorderMdl;

static OMOBJ *CapsuleGlowEff;
static OMOBJ *CapsuleRingEff;
static OMOBJ *CapsuleStarEff;
static OMOBJ *CapsuleLightEff;
static OMOBJ *CapsuleThrowMasuEff;
static OMOBJ *CapsuleThrowEff;
static s32 CapsuleRemoveSkipF;
static int CapsuleSearchNextF;
static int ComEraseChoice;
static OMOBJ *CapsuleTrailEffObj;
static OMOBJ *CapsuleCrackEffObj;
static u32 (*CapsuleSelectComGetHook)(int playerNo);
static OMOBJ *CapsuleSelectObj;
static OMOBJ *CapsuleGuideObj;
int CapsulePosSetFirstF_802F3CB0;
static int CapsuleLaunchFade;
static void (*CapsuleLaunchEvent)(BOOL);
static void (*CapsuleThrowHook)(BOOL startF);
static HUPROCESS *CapsuleThrowProc;
int MBCapsulePlayerPlace(int playerNo, int exceptMasu, int checkF);
int MBCapsuleColorGet(int capsuleNo);
int MBCapsuleUseMesGet(int capsuleNo);

#define DATANUM(dir, id) (((dir) << 16) | (id))

#define CAPSULE_OBJ_COLOR_MAX 128
#define CAPSULE_VALUE_TYPE_MASK 0xFF

extern int MBBoardDataNumGet(int dataNum);

typedef struct CapsuleData_s {
    /* 0x00 */ u32 file; /* Item model asset used by capsule selection and use animations. */
    /* 0x04 */ u32 objFile; /* Colored capsule model asset used during flight and other effects. */
    /* 0x08 */ u32 descMes; /* Message describing this capsule in selection and shop windows. */
    /* 0x0C */ u32 useMes; /* Capsule name message inserted into use and discard prompts. */
    /* 0x10 */ int masuPat; /* Space-display pattern for this capsule type. */
    /* 0x14 */ int color; /* Capsule color category, also the border model group. */
    /* 0x18 */ int cost; /* Default coin cost when the board list has no positive price override. */
    /* 0x1C */ u16 useMode; /* Capsule use mode; mode two is trap placement. */
    /* 0x20 */ char *debugName; /* Name shown by the capsule debug screens. */
    /* 0x24 */ u8 listFlag; /* Value returned by the capsule-list exclusion query. */
} CAPSULE_DATA;

typedef struct CapsuleObjColor_s {
    /* 0x00 */ s16 flag; /* Nonzero while this colored capsule model slot is occupied. */
    /* 0x02 */ MBMODELID mdlId; /* Board model ID returned to capsule animations and shop displays. */
    /* 0x04 */ MBMODELID unusedModelId; /* Unused storage; set to MB_MODEL_NONE on release. */
    /* 0x06 */ u8 layer; /* Render layer last assigned through the colored capsule interface. */
    /* 0x08 */ HuVecF pos; /* Stored base position in board world units. */
    /* 0x14 */ HuVecF rot; /* Stored model rotation in degrees. */
    /* 0x20 */ HuVecF scale; /* Stored per-axis model scale. */
} CAPSULE_OBJ_COLOR;

static int capsulePosSetResult = -1;
static int capsuleColMdl = -1;
static int capsuleColMdlId = -1;
static int capsuleThrowEffMdl = -1;

typedef struct CapsuleComChanceRank_s {
    /* 0x00 */ s16 chance; /* Base use weight for one character. */
    /* 0x02 */ s8 code; /* Character-specific modifier code used by capsule decision rules. */
    /* 0x03 */ s8 unusedByte;
} CAPSULE_COM_CHANCE_RANK;

typedef struct CapsuleComChance_s {
    /* 0x00 */ s16 capsuleNo; /* Capsule type; -1 ends the computer-weight table. */
    /* 0x02 */ CAPSULE_COM_CHANCE_RANK rank[12]; /* Base weights and modifier codes by character. */
} CAPSULE_COM_CHANCE;

static CAPSULE_COM_CHANCE CapsuleComSelData[] = {
    { 0, { { 70, ' ' }, { 50, ' ' }, { 30, ' ' }, { 50, ' ' }, { 10, ' ' }, { 30, ' ' }, { 30, ' ' }, { 30, ' ' }, { 10, ' ' }, { 50, ' ' }, { 50, ' ' }, { 30, ' ' } } },
    { 1, { { 50, '*' }, { 50, '*' }, { 10, '*' }, { 30, '*' }, { 30, ' ' }, { 30, '*' }, { 10, ' ' }, { 30, '*' }, { 30, ' ' }, { 30, '*' }, { 30, ' ' }, { 70, ' ' } } },
    { 2, { { 30, 'a' }, { 5, 'b' }, { 10, 'b' }, { 10, 'b' }, { 10, ' ' }, { 5, 'a' }, { 10, ' ' }, { 5, 'a' }, { 30, ' ' }, { 5, 'a' }, { 5, 'a' }, { 30, ' ' } } },
    { 3, { { 0, '*' }, { 0, '*' }, { 0, '*' }, { 0, '*' }, { 0, '*' }, { 0, '*' }, { 30, ' ' }, { 0, '*' }, { 0, '*' }, { 0, '*' }, { 0, '*' }, { 30, ' ' } } },
    { 4, { { 30, ' ' }, { 30, 'a' }, { 30, 'b' }, { 50, ' ' }, { 70, ' ' }, { 30, ' ' }, { 70, ' ' }, { 10, 'b' }, { 70, ' ' }, { 10, 'b' }, { 30, ' ' }, { 30, 'a' } } },
    { 5, { { 30, ' ' }, { 30, '*' }, { 10, ' ' }, { 50, ' ' }, { 10, ' ' }, { 30, ' ' }, { 10, ' ' }, { 10, '*' }, { 50, ' ' }, { 10, '*' }, { 50, ' ' }, { 50, ' ' } } },
    { 7, { { 70, ' ' }, { 10, '*' }, { 30, '*' }, { 30, ' ' }, { 70, ' ' }, { 30, '*' }, { 70, ' ' }, { 10, '*' }, { 50, ' ' }, { 0, '*' }, { 30, ' ' }, { 50, ' ' } } },
    { 6, { { 30, ' ' }, { 50, '*' }, { 30, '*' }, { 50, '*' }, { 30, ' ' }, { 30, '*' }, { 10, ' ' }, { 0, '*' }, { 10, ' ' }, { 0, '*' }, { 10, '*' }, { 70, ' ' } } },
    { 10, { { 50, ' ' }, { 30, ' ' }, { 50, ' ' }, { 30, ' ' }, { 10, ' ' }, { 10, ' ' }, { 70, ' ' }, { 30, ' ' }, { 10, ' ' }, { 50, ' ' }, { 30, ' ' }, { 10, ' ' } } },
    { 11, { { 30, ' ' }, { 50, ' ' }, { 70, ' ' }, { 30, ' ' }, { 30, ' ' }, { 50, ' ' }, { 50, ' ' }, { 50, ' ' }, { 30, ' ' }, { 50, ' ' }, { 30, ' ' }, { 30, ' ' } } },
    { 12, { { 10, ' ' }, { 50, ' ' }, { 50, ' ' }, { 10, ' ' }, { 30, ' ' }, { 30, ' ' }, { 50, ' ' }, { 70, ' ' }, { 50, ' ' }, { 50, ' ' }, { 10, ' ' }, { 50, ' ' } } },
    { 13, { { 30, ' ' }, { 30, '*' }, { 10, ' ' }, { 10, ' ' }, { 10, ' ' }, { 70, ' ' }, { 10, ' ' }, { 10, '*' }, { 30, ' ' }, { 10, '*' }, { 70, ' ' }, { 30, ' ' } } },
    { 14, { { 50, ' ' }, { 10, '*' }, { 10, ' ' }, { 10, ' ' }, { 10, ' ' }, { 70, ' ' }, { 10, ' ' }, { 10, '*' }, { 30, ' ' }, { 10, '*' }, { 70, ' ' }, { 30, ' ' } } },
    { 15, { { 30, ' ' }, { 30, ' ' }, { 30, ' ' }, { 10, ' ' }, { 10, ' ' }, { 50, ' ' }, { 30, ' ' }, { 10, ' ' }, { 70, ' ' }, { 30, ' ' }, { 50, ' ' }, { 70, ' ' } } },
    { 16, { { 30, ' ' }, { 30, ' ' }, { 50, ' ' }, { 30, ' ' }, { 70, ' ' }, { 10, ' ' }, { 50, ' ' }, { 30, ' ' }, { 70, ' ' }, { 50, ' ' }, { 10, ' ' }, { 50, ' ' } } },
    { 17, { { 30, ' ' }, { 10, '*' }, { 30, ' ' }, { 30, ' ' }, { 50, ' ' }, { 30, ' ' }, { 50, ' ' }, { 10, '*' }, { 70, ' ' }, { 10, '*' }, { 50, ' ' }, { 50, ' ' } } },
    { 20, { { 30, ' ' }, { 50, ' ' }, { 50, ' ' }, { 10, ' ' }, { 50, ' ' }, { 50, ' ' }, { 10, ' ' }, { 30, ' ' }, { 10, ' ' }, { 50, ' ' }, { 10, ' ' }, { 10, ' ' } } },
    { 21, { { 10, ' ' }, { 10, ' ' }, { 70, ' ' }, { 10, ' ' }, { 70, ' ' }, { 10, ' ' }, { 30, ' ' }, { 30, ' ' }, { 10, ' ' }, { 70, ' ' }, { 10, ' ' }, { 10, ' ' } } },
    { 22, { { 30, ' ' }, { 10, '*' }, { 30, ' ' }, { 50, ' ' }, { 50, ' ' }, { 30, ' ' }, { 10, ' ' }, { 10, '*' }, { 50, ' ' }, { 10, '*' }, { 30, ' ' }, { 70, ' ' } } },
    { 23, { { 10, ' ' }, { 10, '*' }, { 10, ' ' }, { 50, ' ' }, { 70, ' ' }, { 30, ' ' }, { 10, ' ' }, { 10, '*' }, { 70, ' ' }, { 10, '*' }, { 50, ' ' }, { 70, ' ' } } },
    { 24, { { 50, ' ' }, { 30, '*' }, { 30, ' ' }, { 30, ' ' }, { 50, ' ' }, { 10, ' ' }, { 50, ' ' }, { 10, '*' }, { 70, ' ' }, { 10, '*' }, { 50, ' ' }, { 30, ' ' } } },
    { 25, { { 30, ' ' }, { 50, 'b' }, { 10, ' ' }, { 50, ' ' }, { 50, 'a' }, { 10, ' ' }, { 50, ' ' }, { 50, 'b' }, { 10, 'a' }, { 50, 'b' }, { 30, ' ' }, { 10, 'a' } } },
    { 30, { { 30, '*' }, { 10, '*' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' } } },
    { 31, { { 0, ' ' }, { 0, ' ' }, { 50, '*' }, { 0, ' ' }, { 0, ' ' }, { 30, '*' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' } } },
    { 32, { { 0, ' ' }, { 0, ' ' }, { 10, '*' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 5, '*' }, { 0, ' ' }, { 0, ' ' } } },
    { 33, { { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 30, ' ' }, { 0, ' ' }, { 30, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' } } },
    { 34, { { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 10, '*' }, { 0, ' ' }, { 0, ' ' }, { 50, '*' } } },
    { 35, { { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 10, '*' }, { 0, ' ' }, { 30, '*' }, { 0, ' ' }, { 0, ' ' } } },
    { -1, { { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, ' ' }, { 0, 0 } } },
};

static CAPSULE_DATA CapsuleData[60] = {
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x0), DATANUM(0x1B, 0x42), 0, 0, 5, 0, "KINOKO", 1 },
    { DATANUM(0xF, 0x1), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x1), DATANUM(0x1B, 0x43), 0, 0, 10, 0, "S KINOKO", 1 },
    { DATANUM(0xF, 0x2), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x2), DATANUM(0x1B, 0x44), 0, 0, 10, 0, "P KINOKO", 1 },
    { DATANUM(0xF, 0x3), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x3), DATANUM(0x1B, 0x45), 0, 0, 20, 0, "M KINOKO", 1 },
    { DATANUM(0xF, 0x4), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x4), DATANUM(0x1B, 0x46), 0, 0, 20, 0, "HANACHAN", 1 },
    { DATANUM(0xF, 0x5), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x5), DATANUM(0x1B, 0x47), 0, 0, 20, 0, "TAIHOU", 1 },
    { DATANUM(0xF, 0x7), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x6), DATANUM(0x1B, 0x48), 0, 0, 20, 0, "HONE", 1 },
    { DATANUM(0xF, 0x6), DATANUM(0xF, 0x22), DATANUM(0x1B, 0x7), DATANUM(0x1B, 0x49), 0, 0, 20, 0, "JUGEM", 1 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "NULL", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "NULL", 0 },
    { DATANUM(0xF, 0x8), DATANUM(0xF, 0x23), DATANUM(0x1B, 0x8), DATANUM(0x1B, 0x4A), 1, 1, 5, 1, "HBROTH", 1 },
    { DATANUM(0xF, 0x9), DATANUM(0xF, 0x23), DATANUM(0x1B, 0x9), DATANUM(0x1B, 0x4B), 1, 1, 5, 1, "PAKKUN", 1 },
    { DATANUM(0xF, 0xA), DATANUM(0xF, 0x23), DATANUM(0x1B, 0xA), DATANUM(0x1B, 0x4C), 1, 1, 5, 1, "YARIHO", 1 },
    { DATANUM(0xF, 0xB), DATANUM(0xF, 0x23), DATANUM(0x1B, 0xB), DATANUM(0x1B, 0x4D), 1, 1, 5, 1, "KAMEC", 1 },
    { DATANUM(0xF, 0xC), DATANUM(0xF, 0x23), DATANUM(0x1B, 0xC), DATANUM(0x1B, 0x4E), 1, 1, 5, 1, "KOKAMEC", 1 },
    { DATANUM(0xF, 0xD), DATANUM(0xF, 0x23), DATANUM(0x1B, 0xD), DATANUM(0x1B, 0x4F), 1, 1, 5, 1, "THROWMAN", 1 },
    { DATANUM(0xF, 0xE), DATANUM(0xF, 0x23), DATANUM(0x1B, 0xE), DATANUM(0x1B, 0x50), 1, 1, 5, 1, "BORODO", 1 },
    { DATANUM(0xF, 0xF), DATANUM(0xF, 0x23), DATANUM(0x1B, 0xF), DATANUM(0x1B, 0x51), 1, 1, 5, 1, "TERESA", 1 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 0, "SUKA", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 0, "KARA", 0 },
    { DATANUM(0xF, 0x10), DATANUM(0xF, 0x24), DATANUM(0x1B, 0x10), DATANUM(0x1B, 0x52), 2, 2, 5, 2, "TOGEZO", 1 },
    { DATANUM(0xF, 0x11), DATANUM(0xF, 0x24), DATANUM(0x1B, 0x11), DATANUM(0x1B, 0x53), 2, 2, 5, 2, "BIRIQ", 1 },
    { DATANUM(0xF, 0x12), DATANUM(0xF, 0x24), DATANUM(0x1B, 0x12), DATANUM(0x1B, 0x54), 2, 2, 5, 2, "TUMUJI", 1 },
    { DATANUM(0xF, 0x13), DATANUM(0xF, 0x24), DATANUM(0x1B, 0x13), DATANUM(0x1B, 0x55), 2, 2, 5, 2, "DOSSUN", 1 },
    { DATANUM(0xF, 0x14), DATANUM(0xF, 0x24), DATANUM(0x1B, 0x14), DATANUM(0x1B, 0x56), 2, 2, 5, 2, "DOKAN", 1 },
    { DATANUM(0xF, 0x15), DATANUM(0xF, 0x24), DATANUM(0x1B, 0x15), DATANUM(0x1B, 0x57), 2, 2, 5, 2, "BOMHEI", 1 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "NETA", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "GA  ", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "TUKI", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "TA  ", 0 },
    { DATANUM(0xF, 0x16), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x16), DATANUM(0x1B, 0x58), 3, 3, 5, 0, "FIRE (SP)", 1 },
    { DATANUM(0xF, 0x17), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x17), DATANUM(0x1B, 0x59), 3, 3, 5, 0, "FLOWER", 1 },
    { DATANUM(0xF, 0x18), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x18), DATANUM(0x1B, 0x5A), 3, 3, 5, 0, "TAMAGO", 1 },
    { DATANUM(0xF, 0x19), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x19), DATANUM(0x1B, 0x5B), 3, 3, 5, 0, "VACUUM", 1 },
    { DATANUM(0xF, 0x1A), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x1A), DATANUM(0x1B, 0x5C), 3, 3, 5, 0, "BIKKURI", 1 },
    { DATANUM(0xF, 0x1B), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x1B), DATANUM(0x1B, 0x5D), 3, 3, 5, 0, "TRI KINOKO", 1 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { DATANUM(0xF, 0x1C), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x1C), DATANUM(0x1B, 0x5E), 3, 4, 5, 1, "MINI KOOPA", 1 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x1D), DATANUM(0x1B, 0x5F), 3, 4, 5, 1, "DUEL", 1 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x1E), DATANUM(0x1B, 0x60), 3, 4, 5, 1, "KOOPA", 1 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x1F), DATANUM(0x1B, 0x61), 3, 4, 5, 1, "DONKEY", 1 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x20), DATANUM(0x1B, 0x62), 3, 4, 5, 1, "MIC", 1 },
    { DATANUM(0xF, 0x1C), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x21), DATANUM(0x1B, 0x63), 3, 4, 5, 1, "SNAP SHOT", 1 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x22), DATANUM(0x1B, 0x64), 10, 3, 1, 0, "DEBUG CAM TEST", 0 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x23), DATANUM(0x1B, 0x65), 10, 3, 1, 0, "DEBUG WARP TEST", 0 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x24), DATANUM(0x1B, 0x66), 10, 3, 1, 0, "DEBUG SETPOS TEST", 0 },
    { DATANUM(0xF, 0x0), DATANUM(0xF, 0x25), DATANUM(0x1B, 0x25), DATANUM(0x1B, 0x67), 10, 3, 1, 0, "DEBUG SETCAPSULE TEST", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
    { 0, 0, 0, DATANUM(0x1B, 0x68), 10, 0, 0, 1, "0000", 0 },
};

static CAPSULE_OBJ_COLOR capsuleObj[CAPSULE_OBJ_COLOR_MAX];
static s16 capsuleBorderMdl[6];

// MATCH HACK
static GXColor capsuleUnusedColor5[5] = {
    { 0xC0, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xC0, 0xC0, 0xFF },
    { 0xC0, 0xFF, 0xFF, 0xFF }, { 0xC0, 0x80, 0xFF, 0xFF },
};


void MBCapsuleBorderKill(int modelId);
void MBCapsuleObjLayerSet(int id, u8 layer);
int MBCapsuleBorderCreate(int modelId, int capsuleNo);


typedef struct CapsuleList_s {
    /* 0x00 */ s8 id; /* Capsule type, or -1 at the end of a distribution list. */
    /* 0x01 */ s8 cost[3]; /* Price alternatives used by purchase and sale rank rules. */
    /* 0x04 */ s8 weight[8]; /* Pickup weights: four early-game ranks, then four late-game ranks. */
    /* 0x0C */ s8 shopWeight[4]; /* Shop weights: early and late game. */
} CAPSULE_LIST;

#define CAPSULE_VALUE_PLAYER_SHIFT 8
#define CAPSULE_LIST_MAX 36

extern s32 MBPlayerNum;
extern s32 MBSaveNewF;
extern void *MBDataRead(s32 dataNum, s32 heap);
extern void HuMemDirectFree(void *ptr);
s16 MBCapsuleImageTypeGet(s16 masuId);
s16 MBCapsuleValueMasuIdGet(s16 value);
BOOL MBCapsuleShopDisableFlagGet(s16 capsuleNo);
int MBCapsuleShopPriceMinGet(s16 capsuleNo);

static CAPSULE_LIST capsuleList[CAPSULE_LIST_MAX];
static s16 capsuleNum[36][2];

#define CAPSULE_MAX 54
#define MBCapsuleEffRandF() (MBRandMod(1 << 28) * (1.0f / (1 << 28)))

extern u32 MBRandMod(u32 modulus);
void MBCapsuleThrow(int playerNo, int masuId, int capsuleNo);
void MBCapsuleMdlKill(int modelId);

int MBCapsuleValidFrontMasuNumGet(int masuId);
void MBCapsuleMasuSet(int masuId, int capsuleNo, int playerNo);
BOOL MBCapsuleSpecialCheck(int capsuleNo);
int MBCapsuleCharSpecialGet(int charNo);
int MBCapsuleValidBackMasuNumGet(int masuId);

extern s8 MBPlayerCapsuleGet(s32 playerNo, s32 idx);
extern void MBPlayerCapsuleRemove(s32 playerNo, s32 idx);
extern int MBPlayerCapsuleAdd(s32 playerNo, s32 capsuleNo);
extern s32 MBPlayerCapsuleMaxGet(void);
extern u16 MBBranchMoveFlagGet(void);
extern s32 MBPlayerCapsuleNumGet(s32 playerNo);
extern s32 MBPlayerCapsuleFind(s32 playerNo, s32 capsuleNo);
extern void MBPlayerCapsuleUseSet(s32 capsuleNo);
extern s32 MBPlayerStatusEffGet(s32 playerNo);
extern s32 MBPlayerCoinGet(s32 playerNo);
int MBCapsuleSelectComResultGet(int capsuleNo, int playerNo, int mode);
int MBCapsuleValidMasuNumGet(int masuId);
extern s32 MBPlayerGrpFindPlayer(s32 grp, s32 idx);
int MBCapsulePosSet(int playerNo, int capsuleNo);
extern int MBCapsuleCall(s32 playerNo, s32 capsuleNo);
extern void MBCapsuleSelFocusSet(int playerNo, int capsuleNo, int *mdlId, int *result);
extern void MBCapsuleSelResultSet(s32 playerNo, s32 mdlId, s32 result);
extern void ComEraseChoiceSet(s32 choice);
extern void MBPlayerRotSet(int playerNo, float x, float y, float z);
extern void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
extern void MBPlayerMotionTimeSet(int playerNo, float time);
extern float MBPlayerMotionTimeGet(int playerNo);
extern float MBPlayerMotionMaxTimeGet(int playerNo);
extern void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
extern void MBWipeDissolveFadeInTime(int duration);
extern float MBSinDeg(float deg);
extern float MBCosDeg(float deg);
extern void MBPlayerCommonMotionCreate(int playerNo, int motNo);
extern void MBPlayerCommonMotionKill(int playerNo, int motNo);
extern void MBPlayerPosGet(int playerNo, HuVecF *pos);
extern void MBPlayerRotGet(int playerNo, HuVecF *rot);
extern void MBPlayerRotSetV(int playerNo, HuVecF *rot);
extern void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
extern BOOL MBPlayerRotateCheck(int playerNo);
extern BOOL MBPlayerDispGet(int playerNo);
extern MBMODELID MBPlayerModelGet(int playerNo);
extern u32 MBPlayerNameMesGet(int playerNo);
extern int MBAudFXPlay(s16 seId);
extern void MBAudFXStop(int seNo);
extern int MBTutorialCall(int scene);
static void ComEraseComKeyHook(void);

static int CapsuleUse(int playerNo, int capsuleNo);
static int CapsuleErase(int playerNo, int capsuleNo);
void MBCapsuleSelResultSet(s32 playerNo, s32 mdlId, s32 result);
int MBCapsuleMdlCreate(int capsuleNo, BOOL unused);
BOOL MBCapsuleThrowCheck(void);

static int capsulePosSetFlag[8];
static int capsuleFocusFlag[8];
static s16 capsulePosSetMasuTbl[16];

typedef struct CapsuleUseWin_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int capsuleNo;
} CAPSULE_USE_WIN;

static int CapsuleUseWin(int playerNo, int capsuleNo);

// Handles the selected capsule action and starts its use or throw.
// Called by the capsule-selection flow after the player chooses a capsule.
int MBCapsuleUse(int playerNo, int capsuleNo)
{
    int result;

    capsuleNo = MBCapsuleValueMasuIdGet((s16)capsuleNo);
    capsulePosSetFlag[playerNo] = 0;
    capsuleFocusFlag[playerNo] = 0;
    CapsuleRemoveSkipF = 0;
    if (MBPlayerCapsuleFind(playerNo, capsuleNo) == -1) {
        return TRUE;
    }
    result = MBCapsulePosSet(playerNo, capsuleNo);
    if (result != -1) {
        if (result == -2) {
            if (CapsuleErase(playerNo, capsuleNo)) {
                return TRUE;
            }
            capsulePosSetFlag[playerNo] = 1;
            return FALSE;
        }
        if (result == -3) {
            if (CapsuleUseWin(playerNo, capsuleNo)) {
                MBCapsuleCall(playerNo, capsuleNo);
            } else {
                capsulePosSetFlag[playerNo] = 1;
                return FALSE;
            }
        } else {
            MBCapsuleThrow(playerNo, result, capsuleNo);
            return TRUE;
        }
    } else {
        capsulePosSetFlag[playerNo] = 1;
        return FALSE;
    }
    return TRUE;
}

void fn_801E128C(void)
{
}

BOOL fn_801E1290(void)
{
    return FALSE;
}

static int CapsuleUseWinMain(CAPSULE_USE_WIN *work);

// Presents the selected capsule and updates inventory unless CapsuleRemoveSkipF is set.
static int CapsuleUseWin(int playerNo, int capsuleNo)
{
    CAPSULE_USE_WIN *work;
    int result;
    CAPSULE_USE_WIN *allocatedWork;

    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_USE_WIN), 0x10000000);
    work = allocatedWork;
    memset(work, 0, sizeof(CAPSULE_USE_WIN));
    work->playerNo = playerNo;
    work->capsuleNo = capsuleNo;
    result = CapsuleUseWinMain(work);
    HuMemDirectFree(work);
    return result;
}

typedef struct CapsuleStatusEff_s {
    s32 eff; /* Player status effect id; negative ends the table. */
    s32 mes; /* Capsule message naming the effect, or 0 or less for the generic refusal. */
} CAPSULE_STATUS_EFF;

static CAPSULE_STATUS_EFF CapsuleStatusEffTbl[] = {
    { 1, 0 },
    { 2, 1 },
    { 3, 2 },
    { 4, 3 },
    { 7, 6 },
    { 8, 0x1E },
    { 9, 0x1F },
    { 10, 0x20 },
    { 11, 0x22 },
    { 12, 0x23 },
    { 6, -2 },
    { -1, -1 },
};

// MATCH HACK
static GXColor capsuleUnusedColor4[4] = {
    { 0xC0, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xFF, 0xC0, 0xFF }, { 0xFF, 0xC0, 0xC0, 0xFF }, { 0xC0, 0xFF, 0xFF, 0xFF },
};
static HuVecF capsuleUnusedVec3[3] = {
    { -90.0f, 0.0f, 20.0f }, { -90.0f, 0.0f, 0.0f }, { 0.0f, 10.0f, 60.0f },
};

static inline int CapsulePlayerGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

// Asks whether to use the capsule. Special capsules of another character and player status
// effects block the use with a message; the inventory is updated on success.
static int CapsuleUseWinMain(CAPSULE_USE_WIN *work)
{
    int winId;
    int mdlId;
    int result;
    int grpPlayer;
    int effNo;
    int i;
    int cancelMdlId;
    int playerNo;

    MBCapsuleSelFocusSet(work->playerNo, work->capsuleNo, &mdlId, &result);
    cancelMdlId = mdlId;
    MBModelLayerSet(cancelMdlId, 4);
    MBModelAttrSet(cancelMdlId, (1 << 30) | (1 << 0));
    if (MBCapsuleSpecialCheck(work->capsuleNo)
        && work->capsuleNo != MBCapsuleCharSpecialGet(GwPlayer[work->playerNo].charNo)) {
        playerNo = work->playerNo;
        if (playerNo == MBPlayerGrpFindPlayer(CapsulePlayerGrpGet(playerNo), 0)) {
            grpPlayer = MBPlayerGrpFindPlayer(CapsulePlayerGrpGet(playerNo), 1);
        } else {
            grpPlayer = MBPlayerGrpFindPlayer(CapsulePlayerGrpGet(playerNo), 0);
        }
        if (work->capsuleNo != MBCapsuleCharSpecialGet(GwPlayer[grpPlayer].charNo)) {
            grpPlayer = -1;
        }
        if (grpPlayer < 0) {
            for (i = 0; i < MBPlayerNum; i++) {
                if (work->capsuleNo == MBCapsuleCharSpecialGet(GwPlayer[i].charNo)) {
                    break;
                }
            }
            grpPlayer = i;
        }
        if (grpPlayer >= MBPlayerNum) {
            grpPlayer = 0;
        }
        MBWinCreate(1, DATANUM(0x1B, 0x2B), -1);
        MBTopWinInsertMesSet(MBCapsuleUseMesGet(work->capsuleNo), 0);
        MBTopWinInsertMesSet(MBPlayerNameMesGet(grpPlayer), 1);
        MBTopWinWait();
        MBCapsuleSelResultSet(work->playerNo, mdlId, result);
        cancelMdlId = -1;
        if (cancelMdlId != -1) {
            MBCapsuleMdlKill(cancelMdlId);
        }
        return FALSE;
    }
    effNo = MBPlayerStatusEffGet(work->playerNo);
    if (effNo != 0) {
        for (i = 0; CapsuleStatusEffTbl[i].eff >= 0; i++) {
            if (effNo == CapsuleStatusEffTbl[i].eff) {
                break;
            }
        }
        if (CapsuleStatusEffTbl[i].mes > 0) {
            MBWinCreate(1, DATANUM(0x1B, 0x2C), -1);
            MBTopWinInsertMesSet(MBCapsuleUseMesGet(CapsuleStatusEffTbl[i].mes), 0);
        } else {
            MBWinCreate(1, DATANUM(0x1B, 0x2D), -1);
        }
        MBTopWinWait();
        MBCapsuleSelResultSet(work->playerNo, mdlId, result);
        cancelMdlId = -1;
        if (cancelMdlId != -1) {
            MBCapsuleMdlKill(cancelMdlId);
        }
        return FALSE;
    }
    if (!GwPlayer[work->playerNo].comF) {
        winId = MBWinCreateChoice(1, DATANUM(0x1B, 0x29), -1, 0);
        MBTopWinInsertMesSet(MBCapsuleUseMesGet(work->capsuleNo), 0);
        if (GwPlayer[work->playerNo].comF) {
            ComEraseChoiceSet(0);
        }
        MBTopWinWait();
        if (MBTopWinChoiceGet() != 0 || MBTopWinChoiceGet() == -1) {
            MBCapsuleSelResultSet(work->playerNo, mdlId, result);
            cancelMdlId = -1;
            if (cancelMdlId != -1) {
                MBCapsuleMdlKill(cancelMdlId);
            }
            return FALSE;
        }
    }
    if (!CapsuleRemoveSkipF) {
        MBPlayerCapsuleUseSet(work->capsuleNo);
        i = MBPlayerCapsuleFind(work->playerNo, work->capsuleNo);
        if (i != -1) {
            MBPlayerCapsuleRemove(work->playerNo, i);
        }
    }
    MBCapsuleSelResultSet(work->playerNo, cancelMdlId, result);
    return TRUE;
}

typedef struct CapsuleUseEffWork_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int capsuleNo;
} CAPSULE_USE_EFF_WORK;

typedef struct CapsuleThrowWork_s {
    /* 0x00 */ int playerNo; /* Board player performing the throw. */
    /* 0x04 */ int masuId; /* Destination space chosen by the player. */
    /* 0x08 */ int capsuleNo; /* Capsule type being thrown. */
    /* 0x0C */ int mdlId[3]; /* Hand capsule, hidden camera focus, flight capsule; -1 while unused. */
    /* 0x18 */ int jumpMotId; /* Common player motion used for the throwing pose. */
    /* 0x1C */ int time; /* Elapsed flight frames. */
    /* 0x20 */ int maxTime; /* Flight duration chosen by the arc search, in frames. */
    /* 0x24 */ float yOfs; /* Arc height above the endpoints, capped at 700. */
    /* 0x28 */ HuVecF pos; /* Hand position at release. */
    /* 0x34 */ HuVecF masuPos; /* Destination position, raised 20 units above the space. */
    /* 0x40 */ HuVecF unused;
} CAPSULE_THROW_WORK;

extern HUPROCESS *MBMainProc;

static HUPROCESS *capsuleUseEffObj[8];
static int capsuleUseEffResult[8];
static HuVecF capsuleUseEffPos[8];

OMOBJ *MBCapsuleStarEffCreate(float a, float b);
void MBCapsuleStarEffKill(OMOBJ *obj);
int MBCapsuleStarEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *rotVel, float size, int time);
void MBCapsuleStarEffAlphaSet(OMOBJ *obj, float alpha);
void MBCapsuleStarEffTransformSet(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *scale);
OMOBJ *MBCapsuleShootEffCreate(void);
void MBCapsuleShootEffKill(OMOBJ *obj);
int MBCapsuleShootEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *rotVel, float size, float size2, int time);
void MBCapsuleShootEffTransformSet(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *scale);
OMOBJ *MBCapsuleGlowEffCreate2(void);
void MBCapsuleGlowEffKill(OMOBJ *obj);
int MBCapsuleGlowEffDispGet(OMOBJ *obj);
int MBCapsuleGlowEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, int time, float scale, float f2, float f3, GXColor *color);
void MBCapsuleEffColorSet(GXColor *color, int no);
void MBCapsuleSelResultReset(int playerNo);

typedef struct CapsuleThrowEffWork_s {
    /* 0x00 */ int modelId; /* Engine hook model that advances the path search during rendering. */
    /* 0x04 */ int playerNo; /* Player excluded from collision checks; -2 disables player collision. */
    /* 0x08 */ int maxTime; /* Flight duration in frames, valid once endF is set; at least 24. */
    /* 0x0C */ BOOL endF; /* Nonzero once the path bend and flight time are known. */
    /* 0x10 */ int minNo; /* Initial candidate index. */
    /* 0x14 */ float time; /* Fraction of the arc that must be collision free to accept a candidate. */
    /* 0x18 */ int no; /* Current entry in the 48-candidate bend table. */
    /* 0x1C */ int initF; /* Zero starts a candidate; otherwise its next collision sample index. */
    /* 0x20 */ HuVecF startPos;
    /* 0x2C */ HuVecF endPos;
    /* 0x38 */ HuVecF pos; /* Previous point used by the segment collision tests. */
    /* 0x44 */ float yOfs; /* Extra arc height in world units. */
    /* 0x48 */ u32 tick; /* Tick at the start of the current render-hook search slice. */
    /* 0x4C */ u32 delay; /* Board-specific tick budget checked after each collision-free sample. */
    /* 0x50 */ float x[3]; /* Launch, candidate bend, and destination X coordinates. */
    /* 0x5C */ float y[3];
    /* 0x68 */ float z[3];
} CAPSULE_THROW_EFF_WORK;

OMOBJ *MBCapsuleRingEffCreate(void);
OMOBJ *MBCapsuleCoinEffCreate(void);
void MBCapsuleGlowEffAnimSet2(OMOBJ *obj, int dataNum, int a, int b);
void MBMasuRotGet(s16 masuId, HuVecF *rot);
static void CapsuleThrowEffDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void CapsuleTrailEffCreate(int capsuleNo);
static void CapsuleCrackEffCreate(void);
static BOOL CapsuleColCheck(HuVecF *posA, HuVecF *posB, HuVecF *out);
static BOOL CapsuleColMain(int playerNo, HuVecF *posA, HuVecF *posB, HuVecF *out);
extern BOOL MBKillCheck(void);

static void CapsuleUseEffMain(void);
static void CapsuleUseEffDestroy(void);
static void CapsuleThrowMain(void);
static void CapsuleThrowDestroy(void);
static void CapsuleThrowEffKill(void);
static BOOL CapsuleThrowEffCheck(HuVecF *pos, int *maxTime);
char *CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
static void CapsuleThrowEffCreate(int playerNo, float *x, float *y, float *z, float yOfs, int masuId, float time);
static void CapsuleThrowMasuSet(int masuId, int capsuleNo);
static int CapsuleThrowMasuExec(int masuId, int capsuleNo, int playerNo, BOOL bonusF);
static int CapsuleThrowMasuWait(int coinNum);
static int CapsuleThrowMasuWaitMain(int coinNum, BOOL waitF);
extern u32 MBCapsuleEffNum;
extern s16 *MBCapsuleEffData;
int MBCapsuleBonusCoinGet(int playerNo, int capsuleNo);
char *MBCapsuleNameGet(int capsuleNo);
BOOL MBCapsuleValidCheck(int capsuleNo);
BOOL MBCapsulePointCullCheck(HuVecF *pos);
int MBCapsuleRingEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *vel, int a, int b, int c, GXColor *color);
void MBCapsuleCoinShardEffAdd(OMOBJ *obj, HuVecF *pos, int num);
int MBCapsuleCoinEffNumGet(OMOBJ *obj);
void MBCapsuleCoinEffKill(OMOBJ *obj);
void MBCapsuleRingEffKill(OMOBJ *obj);
void MBCapsuleGlowEffSzeSet(OMOBJ *obj, int idx, int size);
int MBWipeSpecialStatGet(void);
void MBWipeDissolveFadeOut(void);
void MBWipeDissolveFadeIn(void);
static void CapsuleCrackEffAdd(HuVecF *pos, HuVecF *rot);
static void CapsuleCrackEffKill(void);
static void CapsuleTrailEffKill(void);
static void CapsuleTrailEffAdd(HuVecF *pos, int capsuleNo);
static void CapsuleTrailEffPosSet(HuVecF *pos);
static void CapsuleCameraSet(float *x, float *y, float *z, int num);
static void CapsuleCameraCalc(float t, float *x, float *y, float *z, HuVecF *out, int num);
void fn_801EC328(int masuId, int capsuleNo);
void MBCapsulePlayerMotShiftWait(int playerNo, int motNo, u32 attr, BOOL waitF);
void MBCapsuleCoinGive(int playerNo, int capsuleNo, int coinNum, BOOL dispF);
extern HUPROCESS *MBMainProc;
static void CapsuleColInt(void);
static void CapsuleColKill(void);
static BOOL CapsuleColCheck(HuVecF *posA, HuVecF *posB, HuVecF *out);

// Starts the capsule-use effect as a child of the main board process.
BOOL MBCapsuleUseEffCreate(int playerNo, int capsuleNo)
{
    CAPSULE_USE_EFF_WORK *effectWork;
    CAPSULE_USE_EFF_WORK *allocatedWork;

    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    capsuleUseEffObj[playerNo] = HuPrcChildCreate(CapsuleUseEffMain, 8196, 24576, 0, MBMainProc);
    allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_USE_EFF_WORK), 0x10000000);
    capsuleUseEffObj[playerNo]->property = effectWork = allocatedWork;
    memset(effectWork, 0, sizeof(CAPSULE_USE_EFF_WORK));
    effectWork->playerNo = playerNo;
    effectWork->capsuleNo = capsuleNo;
    capsuleUseEffResult[playerNo] = 0;
    capsuleUseEffPos[playerNo].x = capsuleUseEffPos[playerNo].y = capsuleUseEffPos[playerNo].z = 0.0f;
    HuPrcDestructorSet2(capsuleUseEffObj[playerNo], CapsuleUseEffDestroy);
    return TRUE;
}

// Returns the current visual-effect phase for a player's capsule.
int MBCapsuleUseEffModeGet(int playerNo)
{
    return capsuleUseEffResult[playerNo];
}

// Returns the capsule-effect position after the effect has entered its active phase.
BOOL MBCapsuleUseEffPosGet(int playerNo, HuVecF *pos)
{
    int mode = capsuleUseEffResult[playerNo];

    if (mode < 1) {
        return FALSE;
    }
    *pos = capsuleUseEffPos[playerNo];
    return TRUE;
}

// Starts the capsule-use effect with a pre-created, hidden capsule model at the given position.
BOOL MBCapsuleUseEffCreate2(int playerNo, int capsuleValue, HuVecF *pos)
{
    CAPSULE_USE_EFF_WORK *effectWork;
    int mdlId;
    CAPSULE_USE_EFF_WORK *allocatedWork;

    capsuleValue = MBCapsuleValueMasuIdGet(capsuleValue);
    capsuleUseEffObj[playerNo] = HuPrcChildCreate(CapsuleUseEffMain, 8196, 24576, 0, MBMainProc);
    allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_USE_EFF_WORK), 0x10000000);
    effectWork = allocatedWork;
    capsuleUseEffObj[playerNo]->property = effectWork;
    memset(effectWork, 0, sizeof(CAPSULE_USE_EFF_WORK));
    effectWork->playerNo = playerNo;
    effectWork->capsuleNo = capsuleValue;
    capsuleUseEffResult[playerNo] = 0;
    capsuleUseEffPos[playerNo].x = capsuleUseEffPos[playerNo].y = capsuleUseEffPos[playerNo].z = 0.0f;
    mdlId = MBCapsuleMdlCreate(capsuleValue, FALSE);
    MBModelPosSetV(mdlId, pos);
    MBModelDispSet(mdlId, FALSE);
    MBCapsuleSelResultSet(effectWork->playerNo, mdlId, FALSE);
    HuPrcDestructorSet2(capsuleUseEffObj[playerNo], CapsuleUseEffDestroy);
    return TRUE;
}

/// Runs the use-effect process started by the capsule-use entry points.
// Shows the capsule, bursts rays and sparkles, then hides and releases it.
static void CapsuleUseEffMain(void)
{
    CAPSULE_USE_EFF_WORK *work = HuPrcCurrentGet()->property;
    OMOBJ *starObj;
    OMOBJ *shootObj;
    OMOBJ *glowObj;
    HuVecF capPos;
    HuVecF playerPos;
    HuVecF rot;
    HuVecF rot2;
    HuVecF pos;
    HuVecF vel;
    GXColor color;
    Mtx mtx;
    int focusMdlId;
    int result;
    int time;
    int i;
    int j;
    int mdlId;
    float scale;
    float t;
    float angle;
    GXColor glowColor;
    HuVecF glowPos;
    HuVecF glowVel;
    GXColor *glowColorP;
    HuVecF *glowVelP;
    HuVecF *glowPosP;

    starObj = MBCapsuleStarEffCreate(0.0f, 0.02f);
    shootObj = MBCapsuleShootEffCreate();
    glowObj = MBCapsuleGlowEffCreate2();
    MBCapsuleSelFocusSet(work->playerNo, work->capsuleNo, &focusMdlId, &result);
    MBCapsuleSelResultReset(work->playerNo);
    mdlId = focusMdlId;
    MBModelLayerSet(mdlId, 4);
    MBModelAttrSet(mdlId, ((1 << 30) | (1 << 0)));
    MBModelPosGet(mdlId, &playerPos);
    capPos = playerPos;
    MBCapsuleStarEffTransformSet(starObj, &playerPos, NULL, NULL);
    MBCapsuleShootEffTransformSet(shootObj, &playerPos, NULL, NULL);
    capsuleUseEffResult[work->playerNo] = 1;
    capsuleUseEffPos[work->playerNo] = playerPos;
    MBAudFXPlay(0x456);
    time = 0;
    while ((float)time < 30.0f) {
        t = (float)time / 30.0f;
        scale = cos((M_PI * (90.0f * t)) / 180.0);
        for (j = 0; j < 3; j++) {
            pos.x = pos.y = pos.z = 0.0f;
            rot.x = 360.0f * MBCapsuleEffRandF();
            rot.y = 360.0f * MBCapsuleEffRandF();
            rot.z = 360.0f * MBCapsuleEffRandF();
            rot2.x = rot.x + (45.0f * (-0.5f + MBCapsuleEffRandF()));
            rot2.y = rot.y + (45.0f * (-0.5f + MBCapsuleEffRandF()));
            rot2.z = rot.z + (45.0f * (-0.5f + MBCapsuleEffRandF()));
            MBCapsuleStarEffAdd(starObj, &pos, &rot, &rot2,
                200.0f * (1.0f + (0.25f * MBCapsuleEffRandF())),
                (int)(15.0f + (5.0f * MBCapsuleEffRandF())));
        }
        MBCapsuleStarEffAlphaSet(starObj, scale);
        for (j = 0; j < 5; j++) {
            pos.x = pos.y = pos.z = 0.0f;
            rot.x = 360.0f * MBCapsuleEffRandF();
            rot.y = 360.0f * MBCapsuleEffRandF();
            rot.z = 360.0f * MBCapsuleEffRandF();
            rot2.x = 360.0f * (-0.5f + MBCapsuleEffRandF());
            rot2.y = 360.0f * (-0.5f + MBCapsuleEffRandF());
            rot2.z = 360.0f * (-0.5f + MBCapsuleEffRandF());
            MBCapsuleShootEffAdd(shootObj, &pos, &rot, &rot2,
                100.0f * scale * (1.5f + MBCapsuleEffRandF()),
                25.0f * scale * (1.0f + (0.5f * MBCapsuleEffRandF())),
                (int)(20.0f + (10.0f * MBCapsuleEffRandF())));
        }
        HuPrcVSleep();
        time++;
    }
    capsuleUseEffResult[work->playerNo] = 2;
    capsuleUseEffPos[work->playerNo] = playerPos;
    mtxRot(mtx, 0.0f, 0.0f, 20.0f);
    for (time = 0; time < 256; time++) {
        pos.x = playerPos.x + (75.0f * (-0.5f + MBCapsuleEffRandF()));
        pos.y = playerPos.y + (75.0f * (-0.5f + MBCapsuleEffRandF()));
        pos.z = playerPos.z + 30.000002f;
        angle = 360.0f * MBCapsuleEffRandF();
        scale = 5.0f * (0.5f + MBCapsuleEffRandF());
        vel.x = scale * sin((M_PI * angle) / 180.0);
        vel.y = scale * (0.3f * (-0.5f + MBCapsuleEffRandF()));
        vel.z = scale * cos((M_PI * angle) / 180.0);
        PSMTXMultVec(mtx, &vel, &vel);
        MBCapsuleEffColorSet(&color, MBRandMod(32768));
        glowColor = color;
        glowColorP = &glowColor;
        glowVel = vel;
        glowVelP = &glowVel;
        glowPos = pos;
        glowPosP = &glowPos;
        MBCapsuleGlowEffAdd(glowObj, glowPosP, glowVelP, (int)(60.0f * (0.4f + (0.5f * MBCapsuleEffRandF()))),
            100.0f * (0.3f + (0.2f * MBCapsuleEffRandF())), 5.0f * (-0.5f + MBCapsuleEffRandF()), 0.0f, glowColorP);
        if (time == 128) {
            HuPrcVSleep();
        }
    }
    capsuleUseEffResult[work->playerNo] = 3;
    capsuleUseEffPos[work->playerNo] = playerPos;
    MBModelDispSet(mdlId, FALSE);
    for (time = 0; time < 20; time++) {
        t = (float)time / 20.0f;
        scale = cos((M_PI * (90.0f * t)) / 180.0);
        MBModelScaleSet(mdlId, scale, scale, scale);
        HuPrcVSleep();
    }
    while (MBCapsuleGlowEffDispGet(glowObj)) {
        HuPrcVSleep();
    }
    if (mdlId != MB_MODEL_NONE) {
        MBCapsuleMdlKill(mdlId);
    }
    MBCapsuleStarEffKill(starObj);
    MBCapsuleShootEffKill(shootObj);
    MBCapsuleGlowEffKill(glowObj);
    HuPrcEnd();
}

static void CapsuleUseEffDestroy(void)
{
    CAPSULE_USE_EFF_WORK *work = HuPrcCurrentGet()->property;

    capsuleUseEffObj[work->playerNo] = NULL;
    capsuleUseEffResult[work->playerNo] = -1;
    HuMemDirectFree(work);
}

// Throws a capsule from the player to a chosen space and waits for the throw to finish.
void MBCapsuleThrow(int playerNo, int masuId, int capsuleNo)
{
    CAPSULE_THROW_WORK *work;
    CAPSULE_THROW_WORK *allocatedWork;

    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    CapsuleLaunchFade = 0;
    CapsuleThrowProc = HuPrcChildCreate(CapsuleThrowMain, 8196, 24576, 0, MBMainProc);
    allocatedWork = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_THROW_WORK), 0x10000000);
    work = allocatedWork;
    CapsuleThrowProc->property = work;
    memset(work, 0, sizeof(CAPSULE_THROW_WORK));
    work->playerNo = playerNo;
    work->capsuleNo = capsuleNo;
    work->masuId = masuId;
    work->mdlId[0] = -1;
    work->mdlId[1] = -1;
    work->mdlId[2] = -1;
    work->time = 0;
    HuPrcDestructorSet2(CapsuleThrowProc, CapsuleThrowDestroy);
    while (!MBCapsuleThrowCheck()) {
        HuPrcVSleep();
    }
}

BOOL MBCapsuleThrowCheck(void)
{
    if (CapsuleThrowProc) {
        return FALSE;
    }
    return TRUE;
}

int MBCapsuleColCreate(int dataNum)
{
    int mdlId;

    if (dataNum != -1) {
        mdlId = MBModelCreate(dataNum, NULL, FALSE);
        MBModelDispSet(mdlId, FALSE);
        capsuleColMdl = mdlId;
        CapsuleColInt();
    } else {
        capsuleColMdl = -1;
        CapsuleColKill();
    }
    return mdlId;
}

BOOL MBCapsuleColCheck(HuVecF *segmentStart, HuVecF *segmentEnd, HuVecF *hitPos)
{
    BOOL result;

    result = CapsuleColCheck(segmentStart, segmentEnd, hitPos);
    return result;
}

// Runs a player's capsule throw: pulls the capsule to the hand, searches for an arc, flies the capsule
// along it, then resolves the landing space and awards any bonus coins.
static void CapsuleThrowMain(void)
{
    static GXColor colorTbl[5] = {
        { 192, 255, 192, 255 },
        { 255, 255, 192, 255 },
        { 255, 192, 192, 255 },
        { 192, 255, 255, 255 },
        { 192, 128, 255, 255 },
    };
    CAPSULE_THROW_WORK *work;
    int motionTime;
    int slot;
    int handTime;
    int playerMotId;
    int seNo;
    int playerModelId;
    int coinNum;
    HuVecF effPos;
    HuVecF playerRot;
    HuVecF mdl2Pos;
    HuVecF dir;
    HuVecF dirOrig;
    HuVecF pos;
    HuVecF vel;
    HuVecF playerPos;
    HuVecF playerPosOrig;
    HuVecF capPos;
    HuVecF handPos;
    float x[3];
    float y[3];
    float z[3];
    HuVecF throwOut;
    Mtx rotMtx;
    Mtx objMtx;
    Mtx handMtx;
    float time;
    float t;
    float arc;
    float scale;
    float startScale;
    float mag;
    float endScale;
    GXColor color;
    float magTemp;
    int mdlId;
    int result;
    GXColor glowColor;
    HuVecF glowPos;
    HuVecF glowVel;
    GXColor *glowColorP;
    HuVecF *glowVelP;
    HuVecF *glowPosP;

    work = HuPrcCurrentGet()->property;
    if (CapsuleThrowHook) {
        CapsuleThrowHook(TRUE);
    }
    CapsuleThrowMasuSet(work->masuId, work->capsuleNo);
    MBPlayerCommonMotionCreate(work->playerNo, 0x11);
    work->jumpMotId = 0x11;
    HuPrcVSleep();
    MBCapsuleSelFocusSet(work->playerNo, work->capsuleNo, &mdlId, &result);
    MBCapsuleSelResultReset(work->playerNo);
    work->mdlId[0] = mdlId;
    MBPlayerPosGet(work->playerNo, &pos);
    MBModelPosSet(work->mdlId[0], pos.x, pos.y + 250.0f, pos.z);
    MBModelLayerSet(work->mdlId[0], 4);
    work->mdlId[1] = MBModelCreate(DATANUM(0xF, 0x53), NULL, FALSE);
    MBModelDispSet(work->mdlId[1], FALSE);
    while (MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) != -1) {
        HuPrcVSleep();
    }
    playerModelId = MBPlayerModelGet(work->playerNo);
    playerMotId = MBModelIDGet(playerModelId);
    motionTime = (int)MBMotionTimeGet(playerModelId);
    MBPlayerRotGet(work->playerNo, &playerRot);
    MBPlayerPosGet(work->playerNo, &work->pos);
    MBMasuPosGet(work->masuId, &work->masuPos);
    PSVECSubtract(&work->masuPos, &work->pos, &dir);
    MBPlayerRotSet(work->playerNo, 0.0f, (float)((atan2(dir.x, dir.z) / M_PI) * 180.0), 0.0f);
    // Sample the future release pose to find the hand position before starting the throw.
    MBPlayerMotionSet(work->playerNo, work->jumpMotId, 0);
    MBPlayerMotionTimeSet(work->playerNo, 0.35f * MBPlayerMotionMaxTimeGet(work->playerNo));
    Hu3DMotionCalc(playerMotId);
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)),
        CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0), handMtx);
    work->pos.x = handMtx[0][3];
    work->pos.y = handMtx[1][3];
    work->pos.z = handMtx[2][3];
    MBPlayerMotionSet(work->playerNo, 1, ((1 << 30) | (1 << 0)));
    MBMotionTimeSet(playerModelId, (float)motionTime);
    MBPlayerRotSetV(work->playerNo, &playerRot);
    Hu3DMotionCalc(playerMotId);
    HuPrcVSleep();
    MBMasuPosGet(work->masuId, &work->masuPos);
    work->masuPos.y += 20.0f;
    PSVECSubtract(&work->masuPos, &work->pos, &dir);
    mag = PSVECMag(&dir);
    work->yOfs = 50.0f + (0.1f * mag);
    if (work->yOfs > 700.0f) {
        work->yOfs = 700.0f;
    }
    playerPosOrig = work->pos;
    playerPos = playerPosOrig;
    x[0] = work->pos.x;
    y[0] = work->pos.y;
    z[0] = work->pos.z;
    x[1] = work->pos.x;
    y[1] = work->pos.y;
    z[1] = work->pos.z;
    x[2] = work->masuPos.x;
    y[2] = work->masuPos.y;
    z[2] = work->masuPos.z;
    CapsuleThrowEffCreate(work->playerNo, x, y, z, work->yOfs, work->masuId, 1.0f);
    if (capsuleFocusFlag[work->playerNo]) {
        pos.x = pos.z = 0.0f;
        pos.y = 100.0f;
        MBCameraPlayerViewSet(work->playerNo, NULL, &pos, 2500.0f, -1.0f, 1);
        MBCameraMotionWait();
        MBWipeDissolveFadeInTime(15);
    } else {
        pos.x = pos.z = 0.0f;
        pos.y = 100.0f;
        MBCameraPlayerViewSet(work->playerNo, NULL, &pos, 2500.0f, -1.0f, 30);
    }
    handTime = 45;
    MBModelPosGet(work->mdlId[0], &capPos);
    Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(work->playerNo)));
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)),
        CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0), handMtx);
    handPos.x = handMtx[0][3];
    handPos.y = handMtx[1][3];
    handPos.z = handMtx[2][3];
    MBAudFXPlay(0x441);
    MBModelScaleGet(work->mdlId[0], &pos);
    startScale = pos.x;
    for (time = 0.0f; time < handTime; time++) {
        Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(work->playerNo)));
        Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)),
            CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0), handMtx);
        handPos.x = handMtx[0][3];
        handPos.y = handMtx[1][3];
        handPos.z = handMtx[2][3];
        t = sin((M_PI * (90.0f * (time / handTime))) / 180.0);
        arc = 100.0 * sin((M_PI * (180.0f * t)) / 180.0);
        pos.x = capPos.x + (t * (handPos.x - capPos.x)) + (arc * sin((M_PI * (180.0f - (270.0f * t))) / 180.0));
        pos.y = capPos.y + (t * (handPos.y - capPos.y));
        pos.z = capPos.z + (t * (handPos.z - capPos.z)) + (arc * cos((M_PI * (180.0f - (270.0f * t))) / 180.0));
        endScale = 0.35f + (0.85f * cos((M_PI * (90.0f * t)) / 180.0));
        scale = startScale + (t * (endScale - startScale));
        MBModelPosSetV(work->mdlId[0], &pos);
        MBModelScaleSet(work->mdlId[0], scale, scale, scale);
        HuPrcVSleep();
    }
    MBModelHookSet(MBPlayerModelGet(work->playerNo), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0),
        work->mdlId[0]);
    MBPlayerRotateStart(work->playerNo, (s16)((atan2(dir.x, dir.z) / M_PI) * 180.0), 15);
    while (!MBPlayerRotateCheck(work->playerNo)) {
        HuPrcVSleep();
    }
    do {
        HuPrcVSleep();
    } while (!CapsuleThrowEffCheck(&pos, &work->maxTime));
    CapsuleThrowEffKill();
    x[1] = pos.x;
    y[1] = pos.y;
    z[1] = pos.z;
    work->time = 0;
    MBPlayerMotionShiftSet(work->playerNo, work->jumpMotId, 0.0f, 8.0f, 0);
    MBAudFXPlay(0x454);
    while (MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) != -1) {
        HuPrcVSleep();
    }
    time = MBPlayerMotionMaxTimeGet(work->playerNo);
    while (MBPlayerMotionTimeGet(work->playerNo) <= (0.35f * time)) {
        HuPrcVSleep();
    }
    Hu3DMotionCalc(MBModelIDGet(MBPlayerModelGet(work->playerNo)));
    Hu3DModelObjMtxGet(MBModelIDGet(MBPlayerModelGet(work->playerNo)),
        CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0), handMtx);
    x[0] = work->pos.x = handMtx[0][3];
    y[0] = work->pos.y = handMtx[1][3];
    z[0] = work->pos.z = handMtx[2][3];
    if (work->mdlId[0] != -1) {
        MBModelHookObjReset(MBPlayerModelGet(work->playerNo), CharModelItemHookGet(GwPlayer[work->playerNo].charNo, 0x10, 0));
        MBModelDispSet(work->mdlId[0], FALSE);
    }
    work->mdlId[2] = MBCapsuleMdlCreate(work->capsuleNo, TRUE);
    MBPlayerPosGet(work->playerNo, &pos);
    MBModelPosSet(work->mdlId[2], pos.x, 100.0f + pos.y, pos.z);
    MBModelScaleSet(work->mdlId[2], 0.5f, 0.5f, 0.5f);
    MBModelLayerSet(work->mdlId[2], 6);
    CapsuleTrailEffAdd(&work->pos, work->capsuleNo);
    CapsuleCameraSet(x, y, z, 3);
    seNo = MBAudFXPlay(0x455);
    do {
        work->time++;
        t = (float)work->time / (float)work->maxTime;
        PSVECSubtract(&work->masuPos, &work->pos, &dir);
        PSVECScale(&dir, &dir, t);
        PSVECAdd(&work->pos, &dir, &effPos);
        mdl2Pos = effPos;
        CapsuleCameraCalc(t, x, y, z, &throwOut, 3);
        effPos.x = throwOut.x;
        effPos.y = throwOut.y;
        effPos.z = throwOut.z;
        PSVECSubtract(&effPos, &mdl2Pos, &pos);
        PSVECScale(&pos, &pos, 0.75f);
        PSVECAdd(&mdl2Pos, &pos, &mdl2Pos);
        MBModelPosSet(work->mdlId[2], effPos.x, effPos.y, effPos.z);
        MBModelScaleSet(work->mdlId[2], 0.5f, 0.5f, 0.5f);
        PSVECSubtract(&work->masuPos, &work->pos, &dir);
        dirOrig = dir;
        dir.x = dirOrig.z;
        dir.y = 0.0f;
        dir.z = -dirOrig.x;
        if ((magTemp = PSVECMag(&dir)) <= 0.0f) {
            dir.z = 1.0f;
        }
        PSMTXRotAxisRad(rotMtx, &dir, 0.1f);
        MBModelMtxGet(work->mdlId[2], objMtx);
        PSMTXConcat(rotMtx, objMtx, objMtx);
        MBModelMtxSet(work->mdlId[2], objMtx);
        CapsuleTrailEffPosSet(&effPos);
        MBModelPosSet(work->mdlId[1], mdl2Pos.x, mdl2Pos.y, mdl2Pos.z);
        // This hidden model follows a softened arc solely as the camera focus.
        MBModelDispSet(work->mdlId[1], FALSE);
        MBCameraFocusModelSet(work->mdlId[1]);
        if (CapsuleGlowEff != NULL) {
            pos.x = effPos.x + ((0.5f - MBCapsuleEffRandF()) * 100.0f * 0.75f);
            pos.y = effPos.y + ((0.5f - MBCapsuleEffRandF()) * 100.0f * 0.75f);
            pos.z = effPos.z + ((0.5f - MBCapsuleEffRandF()) * 100.0f * 0.75f);
            vel.x = vel.y = vel.z = 0.0f;
            color = colorTbl[MBCapsuleColorGet(work->capsuleNo)];
            color.a = (u8)(192.0f + (63.0f * MBCapsuleEffRandF()));
            glowColor = color;
            glowColorP = &glowColor;
            glowVel = vel;
            glowVelP = &glowVel;
            glowPos = pos;
            glowPosP = &glowPos;
            MBCapsuleGlowEffAdd(CapsuleGlowEff, glowPosP, glowVelP, (int)(60.0f * (1.0f + MBCapsuleEffRandF())),
                100.0f * (0.3f + (0.025f * MBCapsuleEffRandF())), 0.05f * (1.0f + (0.25f * MBCapsuleEffRandF())),
                -0.025f, glowColorP);
        }
        HuPrcVSleep();
    } while (work->time < work->maxTime);
    if (seNo != -1) {
        MBAudFXStop(seNo);
    }
    seNo = -1;
    MBAudFXPlay(0x428);
    effPos = work->masuPos;
    effPos.y -= 10000.0f;
    CapsuleTrailEffPosSet(&effPos);
    MBModelDispSet(work->mdlId[0], FALSE);
    MBModelDispSet(work->mdlId[1], FALSE);
    MBModelDispSet(work->mdlId[2], FALSE);
    omVibrate(work->playerNo, 20, 4, 4);
    coinNum = CapsuleThrowMasuExec(work->masuId, work->capsuleNo, work->playerNo, TRUE);
    CapsuleThrowMasuWait(coinNum);
    if (_CheckFlag(0x1000F)) {
        MBTutorialCall(19);
    }
    fn_801EC328(work->masuId, work->capsuleNo);
    MBCapsulePlayerMotShiftWait(work->playerNo, 1, ((1 << 30) | (1 << 0)), TRUE);
    MBPlayerRotateStart(work->playerNo, 0, 15);
    while (!MBPlayerRotateCheck(work->playerNo)) {
        HuPrcVSleep();
    }
    MBCameraPlayerViewNextSnapSet(work->playerNo, 0);
    if (CapsuleThrowHook) {
        CapsuleThrowHook(FALSE);
    }
    MBCameraMotionWait();
    MBCameraSkipSet(TRUE);
    MBCapsuleCoinGive(work->playerNo, work->capsuleNo, coinNum, TRUE);
    if (!CapsuleRemoveSkipF) {
        MBPlayerCapsuleUseSet(work->capsuleNo);
        slot = MBPlayerCapsuleFind(work->playerNo, work->capsuleNo);
        if (slot != -1) {
            MBPlayerCapsuleRemove(work->playerNo, slot);
        }
    }
    if (work->jumpMotId != -1 && !MBKillCheck()) {
        MBPlayerCommonMotionKill(work->playerNo, work->jumpMotId);
    }
    work->jumpMotId = -1;
    HuPrcEnd();
}

// The throw-process destructor releases its path search, capsule models, and work record.
static void CapsuleThrowDestroy(void)
{
    CAPSULE_THROW_WORK *work = HuPrcCurrentGet()->property;

    CapsuleThrowEffKill();
    if (work->mdlId[0] != -1) {
        MBCapsuleMdlKill(work->mdlId[0]);
    }
    if (work->mdlId[1] != -1) {
        MBModelKill(work->mdlId[1]);
    }
    if (work->mdlId[2] != -1) {
        MBCapsuleMdlKill(work->mdlId[2]);
    }
    HuMemDirectFree(work);
    CapsuleThrowProc = NULL;
}

typedef struct CapsuleThrowEffTbl_s {
    /* 0x00 */ float speed; /* Fraction of the straight path where the bend sits. */
    /* 0x04 */ float yOfs; /* Extra height of the bend. */
    /* 0x08 */ float radius; /* Sideways offset of the bend perpendicular to the path. */
    /* 0x0C */ int dir; /* Sideways offset scaled by path length, or zero. */
} CAPSULE_THROW_EFF_TBL;

// Player and scripted throws start a render-hook search for a usable three-point arc.
// The player is unused; player collision starts disabled.
static void CapsuleThrowEffCreate(int playerNo, float *x, float *y, float *z, float yOfs, int masuId, float time)
{
    static int throwDelayTbl[11] = {
        100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000,
    };
    HU3D_MODEL *model;
    CAPSULE_THROW_EFF_WORK *work;
    int boardNoTemp;
    int boardNo;

    capsuleThrowEffMdl = Hu3DHookFuncCreate(CapsuleThrowEffDraw);
    Hu3DModelCameraSet(capsuleThrowEffMdl, 1);
    Hu3DModelLayerSet(capsuleThrowEffMdl, 7);
    model = &Hu3DData[capsuleThrowEffMdl];
    work = HuMemDirectMallocNum(2, sizeof(*work), model->mallocNo);
    model->hookData = work;
    memset(work, 0, sizeof(*work));
    work->modelId = capsuleThrowEffMdl;
    work->playerNo = -2;
    work->maxTime = 0;
    work->endF = FALSE;
    work->minNo = 0;
    if (time < 0.0f) {
        time = 10.0f;
    }
    work->time = time;
    work->no = work->minNo;
    work->initF = FALSE;
    work->startPos.x = x[0];
    work->startPos.y = y[0];
    work->startPos.z = z[0];
    work->endPos.x = x[2];
    work->endPos.y = y[2];
    work->endPos.z = z[2];
    work->pos.x = work->pos.y = work->pos.z = 0.0f;
    work->yOfs = yOfs;
    work->tick = 0;
    boardNoTemp = GwSystem.boardNo;
    boardNo = boardNoTemp;
    if (boardNo < 0) {
        boardNo = 0;
    } else if (boardNo >= 11) {
        boardNo = 10;
    }
    work->delay = throwDelayTbl[boardNo];
    work->x[0] = x[0];
    work->y[0] = y[0];
    work->z[0] = z[0];
    work->x[1] = x[1];
    work->y[1] = y[1];
    work->z[1] = z[1];
    work->x[2] = x[2];
    work->y[2] = y[2];
    work->z[2] = z[2];
}

// The model render hook tests candidate throw arcs in slices of the board's tick budget.
// It keeps the first clear arc, or falls back to the first candidate after all fail.
static void CapsuleThrowEffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static CAPSULE_THROW_EFF_TBL throwFrameTbl[48] = {
    { 0.5f, 0.0f, 0.0f, 0 },
    { 0.2f, 0.0f, 0.0f, 0 },
    { 0.8f, 0.0f, 0.0f, 0 },
    { 0.5f, 500.0f, 0.0f, 0 },
    { 0.2f, 500.0f, 0.0f, 0 },
    { 0.8f, 500.0f, 0.0f, 0 },
    { 1.0f, 500.0f, 0.0f, 0 },
    { 1.2f, 500.0f, 0.0f, 0 },
    { 0.2f, 0.0f, 300.0f, 0 },
    { 0.2f, 0.0f, -300.0f, 0 },
    { 0.0f, 0.0f, 300.0f, 0 },
    { 0.0f, 0.0f, -300.0f, 0 },
    { 0.8f, 0.0f, 300.0f, 0 },
    { 0.8f, 0.0f, -300.0f, 0 },
    { 1.0f, 0.0f, 300.0f, 0 },
    { 1.0f, 0.0f, -300.0f, 0 },
    { 0.2f, 0.0f, 800.0f, 0 },
    { 0.2f, 0.0f, -800.0f, 0 },
    { 0.0f, 0.0f, 800.0f, 0 },
    { 0.0f, 0.0f, -800.0f, 0 },
    { 0.8f, 0.0f, 800.0f, 0 },
    { 0.8f, 0.0f, -800.0f, 0 },
    { 1.0f, 0.0f, 800.0f, 0 },
    { 1.0f, 0.0f, -800.0f, 0 },
    { 0.2f, 500.0f, 300.0f, 0 },
    { 0.2f, 500.0f, -300.0f, 0 },
    { 0.0f, 500.0f, 300.0f, 0 },
    { 0.0f, 500.0f, -300.0f, 0 },
    { 0.8f, 500.0f, 300.0f, 0 },
    { 0.8f, 500.0f, -300.0f, 0 },
    { 1.0f, 500.0f, 300.0f, 0 },
    { 1.0f, 500.0f, -300.0f, 0 },
    { 0.2f, 500.0f, 800.0f, 0 },
    { 0.2f, 500.0f, -800.0f, 0 },
    { 0.0f, 500.0f, 800.0f, 0 },
    { 0.0f, 500.0f, -800.0f, 0 },
    { 0.8f, 500.0f, 800.0f, 0 },
    { 0.8f, 500.0f, -800.0f, 0 },
    { 1.0f, 500.0f, 800.0f, 0 },
    { 1.0f, 500.0f, -800.0f, 0 },
    { 0.5f, 500.0f, 0.0f, 1 },
    { 0.5f, 500.0f, 0.0f, -1 },
    { 0.7f, 500.0f, 0.0f, 1 },
    { 0.7f, 500.0f, 0.0f, -1 },
    { 0.3f, 500.0f, 0.0f, 1 },
    { 0.3f, 500.0f, 0.0f, -1 },
    { 0.7f, 500.0f, 0.0f, 1 },
    { 0.7f, 500.0f, 0.0f, -1 },
    };
    CAPSULE_THROW_EFF_WORK *work = modelP->hookData;
    int i;
    u32 tick;
    HuVecF pos;
    HuVecF dir;
    HuVecF out;
    float mag;
    float t;
    float angle;

    if (work->endF || MBKillCheck()) {
        return;
    }
    if (!work->initF) {
        PSVECSubtract(&work->endPos, &work->startPos, &pos);
        PSVECScale(&pos, &pos, throwFrameTbl[work->no].speed);
        PSVECAdd(&pos, &work->startPos, &pos);
        if (pos.y < work->startPos.y) {
            pos.y = work->startPos.y;
        } else if (pos.y < work->endPos.y) {
            pos.y = work->endPos.y;
        }
        pos.y += work->yOfs + throwFrameTbl[work->no].yOfs;
        if (0.0f != throwFrameTbl[work->no].radius) {
            PSVECSubtract(&work->endPos, &work->startPos, &dir);
            if (PSVECMag(&dir) > 0.0f) {
                PSVECNormalize(&dir, &dir);
            }
            angle = ((atan2(dir.x, dir.z) / M_PI) * 180) + 90;
            dir.x = sin((M_PI * angle) / 180) * throwFrameTbl[work->no].radius;
            dir.z = cos((M_PI * angle) / 180) * throwFrameTbl[work->no].radius;
            pos.x += dir.x;
            pos.z += dir.z;
        } else if (0.0f != throwFrameTbl[work->no].dir) {
            PSVECSubtract(&work->endPos, &work->startPos, &dir);
            mag = PSVECMag(&dir);
            if (PSVECMag(&dir) > 0.0f) {
                PSVECNormalize(&dir, &dir);
            }
            t = dir.z;
            dir.z = (dir.x * mag) * throwFrameTbl[work->no].dir;
            dir.x = (t * mag) * throwFrameTbl[work->no].dir;
            pos.x += dir.x;
            pos.z += dir.z;
        }
        work->x[1] = pos.x;
        work->y[1] = pos.y;
        work->z[1] = pos.z;
        CapsuleCameraSet(work->x, work->y, work->z, 3);
        PSVECSubtract(&pos, &work->startPos, &dir);
        mag = PSVECMag(&dir);
        PSVECSubtract(&work->endPos, &pos, &dir);
        mag += PSVECMag(&dir);
        work->maxTime = mag / 25;
        if (work->maxTime < 24.0f) {
            work->maxTime = 24;
        }
        work->pos = work->startPos;
        work->initF = TRUE;
    }
    work->tick = OSGetTick();
    t = -1.0f;
    // initF also holds the current path sample, resuming where the previous hook stopped.
    for (i = 0; work->initF < (0.5f * work->maxTime); i++) {
        t = work->initF / (0.5f * work->maxTime);
        CapsuleCameraCalc(t, work->x, work->y, work->z, &out, 3);
        pos.x = out.x;
        pos.y = out.y;
        pos.z = out.z;
        if (CapsuleColCheck(&work->pos, &pos, &dir)) {
            break;
        }
        if (work->playerNo != -2 && CapsuleColMain(work->playerNo, &work->pos, &pos, &dir)) {
            break;
        }
        work->pos = pos;
        work->initF++;
        tick = OSGetTick();
        if ((tick - work->tick) > work->delay) {
            return;
        }
    }
    if (t >= work->time || work->initF >= (0.5f * work->maxTime)) {
        work->endF = TRUE;
        return;
    }
    work->initF = FALSE;
    work->no++;
    if (work->no < 48) {
        return;
    }
    if (work->playerNo != -2) {
        work->initF = FALSE;
        work->no = 0;
        work->playerNo = -2;
        return;
    }
    work->no = 0;
    PSVECSubtract(&work->endPos, &work->startPos, &pos);
    PSVECScale(&pos, &pos, throwFrameTbl[work->no].speed);
    PSVECAdd(&pos, &work->startPos, &pos);
    if (pos.y < work->startPos.y) {
        pos.y = work->startPos.y;
    } else if (pos.y < work->endPos.y) {
        pos.y = work->endPos.y;
    }
    pos.y += work->yOfs + throwFrameTbl[work->no].yOfs;
    work->x[1] = pos.x;
    work->y[1] = pos.y;
    work->z[1] = pos.z;
    CapsuleCameraSet(work->x, work->y, work->z, 3);
    PSVECSubtract(&pos, &work->startPos, &dir);
    mag = PSVECMag(&dir);
    PSVECSubtract(&work->endPos, &pos, &dir);
    mag += PSVECMag(&dir);
    work->maxTime = mag / 25;
    if (work->maxTime < 24.0f) {
        work->maxTime = 24;
    }
    work->endF = TRUE;
}

// MATCH HACK
static float capsuleUnusedCam1[6] = { -90.0f, 0.0f, 0.0f, 0.0f, 10.0f, 60.0f };

// The player throw polls for a finished path search and receives its bend and duration.
static BOOL CapsuleThrowEffCheck(HuVecF *pos, int *maxTime)
{
    HU3D_MODEL *model;
    CAPSULE_THROW_EFF_WORK *work;

    if (capsuleThrowEffMdl == -1) {
        return FALSE;
    }
    model = &Hu3DData[capsuleThrowEffMdl];
    work = model->hookData;
    if (work->endF == FALSE) {
        return FALSE;
    }
    pos->x = work->x[1];
    pos->y = work->y[1];
    pos->z = work->z[1];
    *maxTime = work->maxTime;
    return TRUE;
}

// Throw completion and its process destructor remove the render-hook path search.
static void CapsuleThrowEffKill(void)
{
    if (capsuleThrowEffMdl != -1) {
        Hu3DModelKill(capsuleThrowEffMdl);
    }
    capsuleThrowEffMdl = -1;
}

// Before a player throws, creates the trail and impact effects for its destination space.
static void CapsuleThrowMasuSet(int masuId, int capsuleNo)
{
    HuVecF pos;
    HuVecF rot;

    if (masuId > 0) {
        MBMasuPosGet((s16)masuId, &pos);
        MBMasuRotGet((s16)masuId, &rot);
    }
    CapsuleGlowEff = MBCapsuleGlowEffCreate2();
    CapsuleRingEff = MBCapsuleRingEffCreate();
    CapsuleStarEff = MBCapsuleStarEffCreate(0.0f, 0.02f);
    if (masuId > 0) {
        MBCapsuleStarEffTransformSet(CapsuleStarEff, &pos, &rot, NULL);
    }
    CapsuleLightEff = MBCapsuleShootEffCreate();
    if (masuId > 0) {
        MBCapsuleShootEffTransformSet(CapsuleLightEff, &pos, &rot, NULL);
    }
    CapsuleThrowMasuEff = MBCapsuleCoinEffCreate();
    CapsuleThrowEff = MBCapsuleGlowEffCreate2();
    MBCapsuleGlowEffAnimSet2(CapsuleThrowEff, DATANUM(0xF, 0x3D), 1, 6);
    CapsuleTrailEffCreate(capsuleNo);
    CapsuleCrackEffCreate();
}

#define CAPSULE_EFF_RAND_NEXT() \
    do { \
        if (++MBCapsuleEffNum >= 1024) { \
            MBCapsuleEffNum = 0; \
        } \
    } while (0)

// Landing burst for player and automatic throws: places the capsule at frame 20.
// Returns the bonus-coin count; -1 suppresses coins outside eligible party throws.
static int CapsuleThrowMasuExec(int masuId, int capsuleNo, int playerNo, BOOL bonusF)
{
    HuVecF pos;
    HuVecF rot;
    HuVecF rayRot;
    HuVecF rayRot2;
    HuVecF zeroPos;
    HuVecF basePos;
    HuVecF vel;
    HuVecF glowDir;
    HuVecF ringStartPos;
    HuVecF ringStartRot;
    HuVecF ringStartVel;
    HuVecF ringBurstPos;
    HuVecF ringBurstRot;
    HuVecF ringBurstVel;
    HuVecF glowPos;
    HuVecF glowVel;
    GXColor color;
    int life = 0;
    GXColor ringStartColor;
    GXColor ringBurstColor;
    GXColor glowColor;
    int coinLeft;
    int coinNum = 0;
    int coinDelay;
    int time;
    int i;
    int glowNum;
    int glowIdx;
    float alpha;
    float glowT;
    s16 ringColorRaw;
    s16 glowColorRaw;
    s16 ringVelRaw;
    float ringVelF;
    s16 coinDelayRaw;
    float coinDelayF;
    s16 rayScaleRaw;
    float rayScaleF;
    s16 rayLifeRaw;
    float rayLifeF;
    s16 glowRawY;
    float glowFY;
    s16 glowTimeRaw;
    float glowTimeF;
    s16 glowSizeRaw;
    float glowSizeF;
    s16 glowSpeedRaw;
    float glowSpeedF;
    s16 rayRotXRaw;
    float rayRotXF;
    float rayRotXOffset;
    s16 rayRotYRaw;
    float rayRotYF;
    float rayRotYOffset;
    s16 rayRotZRaw;
    float rayRotZF;
    float rayRotZOffset;
    s16 rayJitterXRaw;
    float rayJitterXF;
    float rayJitterXOffset;
    s16 rayJitterYRaw;
    float rayJitterYF;
    float rayJitterYOffset;
    s16 rayJitterZRaw;
    float rayJitterZF;
    float rayJitterZOffset;
    s16 glowRawX;
    float glowFX;
    float glowOffX;
    s16 glowRawZ;
    float glowFZ;
    float glowOffZ;
    GXColor *ringStartColorP;
    HuVecF *ringStartVelP;
    HuVecF *ringStartRotP;
    HuVecF *ringStartPosP;
    GXColor *ringBurstColorP;
    HuVecF *ringBurstVelP;
    HuVecF *ringBurstRotP;
    HuVecF *ringBurstPosP;

    if (!bonusF) {
        coinNum = 0;
        coinLeft = coinNum;
        coinDelay = 0;
    } else {
        coinNum = MBCapsuleBonusCoinGet(playerNo, capsuleNo);
        coinLeft = coinNum;
        coinDelay = 30;
    }
    zeroPos.x = zeroPos.y = zeroPos.z = 0.0f;
    MBMasuPosGet(masuId, &pos);
    MBMasuRotGet(masuId, &rot);
    CapsuleCrackEffAdd(&pos, &rot);
    basePos = pos;
    MBMasuPosGet(masuId, &pos);
    rot.x = -90.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    vel.x = 2.0f;
    vel.y = 4.0f;
    vel.z = 100.0f * (1.0f + (0.25f * MBCapsuleEffRandF()));
    MBCapsuleEffColorSet(&color, MBRandMod(32768));
    ringStartColor = color;
    ringStartColorP = &ringStartColor;
    ringStartVel = vel;
    ringStartVelP = &ringStartVel;
    ringStartRot = rot;
    ringStartRotP = &ringStartRot;
    ringStartPos = pos;
    ringStartPosP = &ringStartPos;
    MBCapsuleRingEffAdd(CapsuleRingEff, ringStartPosP, ringStartRotP, ringStartVelP, 3, 15, 1, ringStartColorP);
    for (time = 0; (float)time <= 60.0f || coinLeft > 0; time++) {
        // Keep the fading effects at their last frame while any bonus coins remain.
        if ((float)time > 60.0f) {
            time = 60;
        }
        if (CapsuleLaunchFade) {
            if (!MBWipeSpecialStatGet()) {
                if (CapsuleLaunchEvent == NULL) {
                    MBWipeDissolveFadeOut();
                } else {
                    CapsuleLaunchEvent(FALSE);
                }
                HuPrcVSleep();
            }
            MBCapsuleMasuSet(masuId, capsuleNo, playerNo);
            break;
        }
        if (time == 20) {
            MBCapsuleMasuSet(masuId, capsuleNo, playerNo);
        }
        if (time == 10 || time == 20) {
            MBMasuPosGet(masuId, &pos);
            rot.x = -90.0f;
            rot.y = 0.0f;
            rot.z = 0.0f;
            vel.x = 2.0f;
            vel.y = 6.0f;
            CAPSULE_EFF_RAND_NEXT();
            ringVelRaw = MBCapsuleEffData[MBCapsuleEffNum];
            ringVelF = (float)ringVelRaw * (1.0f / 32767.0f);
            vel.z = 100.0f * (1.0f + (0.25f * ringVelF));
            CAPSULE_EFF_RAND_NEXT();
            ringColorRaw = MBCapsuleEffData[MBCapsuleEffNum];
            MBCapsuleEffColorSet(&color, ringColorRaw);
            ringBurstColor = color;
            ringBurstColorP = &ringBurstColor;
            ringBurstVel = vel;
            ringBurstVelP = &ringBurstVel;
            ringBurstRot = rot;
            ringBurstRotP = &ringBurstRot;
            ringBurstPos = pos;
            ringBurstPosP = &ringBurstPos;
            MBCapsuleRingEffAdd(CapsuleRingEff, ringBurstPosP, ringBurstRotP, ringBurstVelP, 3, 10, 2, ringBurstColorP);
        }
        coinDelay--;
        if (coinDelay <= 0 && coinLeft > 0) {
            MBMasuPosGet(masuId, &pos);
            MBCapsuleCoinShardEffAdd(CapsuleThrowMasuEff, &pos, 1);
            coinLeft--;
            CAPSULE_EFF_RAND_NEXT();
            coinDelayRaw = MBCapsuleEffData[MBCapsuleEffNum];
            coinDelayF = (float)coinDelayRaw * (1.0f / 32767.0f);
            coinDelay = (int)(3.0f * coinDelayF);
        }
        if (masuId > 0) {
            MBMasuPosGet(masuId, &pos);
            MBMasuRotGet(masuId, &rot);
            MBCapsuleStarEffTransformSet(CapsuleStarEff, &pos, &rot, NULL);
            MBCapsuleShootEffTransformSet(CapsuleLightEff, &pos, &rot, NULL);
        }
        alpha = cos((M_PI * (90.0f * ((float)time / 60.0f))) / 180.0);
        for (i = 0; (float)i < (2.0f * alpha); i++) {
            pos = zeroPos;
            CAPSULE_EFF_RAND_NEXT();
            rayRotXRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayRotXF = (float)rayRotXRaw * (1.0f / 32767.0f);
            rayRotXOffset = rayRotXF - 0.5f;
            rayRot.x = 180.0f * rayRotXOffset;
            CAPSULE_EFF_RAND_NEXT();
            rayRotYRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayRotYF = (float)rayRotYRaw * (1.0f / 32767.0f);
            rayRotYOffset = rayRotYF - 0.5f;
            rayRot.y = 360.0f * rayRotYOffset;
            CAPSULE_EFF_RAND_NEXT();
            rayRotZRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayRotZF = (float)rayRotZRaw * (1.0f / 32767.0f);
            rayRotZOffset = rayRotZF - 0.5f;
            rayRot.z = 180.0f * rayRotZOffset;
            CAPSULE_EFF_RAND_NEXT();
            rayJitterXRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayJitterXF = (float)rayJitterXRaw * (1.0f / 32767.0f);
            rayJitterXOffset = rayJitterXF - 0.5f;
            rayRot2.x = rayRot.x + (45.0f * rayJitterXOffset);
            CAPSULE_EFF_RAND_NEXT();
            rayJitterYRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayJitterYF = (float)rayJitterYRaw * (1.0f / 32767.0f);
            rayJitterYOffset = rayJitterYF - 0.5f;
            rayRot2.y = rayRot.y + (45.0f * rayJitterYOffset);
            CAPSULE_EFF_RAND_NEXT();
            rayJitterZRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayJitterZF = (float)rayJitterZRaw * (1.0f / 32767.0f);
            rayJitterZOffset = rayJitterZF - 0.5f;
            rayRot2.z = rayRot.z + (45.0f * rayJitterZOffset);
            CAPSULE_EFF_RAND_NEXT();
            rayScaleRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayScaleF = (float)rayScaleRaw * (1.0f / 32767.0f);
            CAPSULE_EFF_RAND_NEXT();
            rayLifeRaw = MBCapsuleEffData[MBCapsuleEffNum];
            rayLifeF = (float)rayLifeRaw * (1.0f / 32767.0f);
            MBCapsuleStarEffAdd(CapsuleStarEff, &pos, &rayRot, &rayRot2, 200.0f * (1.0f + rayScaleF),
                (int)(20.0f + (5.0f * rayLifeF)));
        }
        MBCapsuleStarEffAlphaSet(CapsuleStarEff, alpha);
        glowT = cos((M_PI * (90.0f * ((float)(time - 10) / 60.0f))) / 180.0);
        glowT *= glowT;
        if (time < 10) {
            glowNum = 0;
        } else if (time < 15) {
            glowNum = 16;
        } else {
            glowNum = (int)(3.0f * glowT);
        }
        for (i = 0; i < glowNum; i++) {
            CAPSULE_EFF_RAND_NEXT();
            glowRawX = MBCapsuleEffData[MBCapsuleEffNum];
            glowFX = (float)glowRawX * (1.0f / 32767.0f);
            glowOffX = glowFX - 0.5f;
            pos.x = basePos.x + (glowT * (0.5f * (100.0f * glowOffX)));
            CAPSULE_EFF_RAND_NEXT();
            glowRawY = MBCapsuleEffData[MBCapsuleEffNum];
            glowFY = (float)glowRawY * (1.0f / 32767.0f);
            pos.y = basePos.y + (glowT * (0.5f * (100.0f * glowFY)));
            CAPSULE_EFF_RAND_NEXT();
            glowRawZ = MBCapsuleEffData[MBCapsuleEffNum];
            glowFZ = (float)glowRawZ * (1.0f / 32767.0f);
            glowOffZ = glowFZ - 0.5f;
            pos.z = basePos.z + (glowT * (0.5f * (100.0f * glowOffZ)));
            PSVECSubtract(&pos, &basePos, &glowDir);
            if (PSVECMag(&glowDir) <= 0.0f) {
                glowDir.y = 1.0f;
            }
            PSVECScale(&glowDir, &glowDir, 0.45f * (1.0f + (0.5f * MBCapsuleEffRandF())));
            CAPSULE_EFF_RAND_NEXT();
            glowColorRaw = MBCapsuleEffData[MBCapsuleEffNum];
            MBCapsuleEffColorSet(&color, glowColorRaw);
            glowPos = pos;
            glowVel = glowDir;
            CAPSULE_EFF_RAND_NEXT();
            glowTimeRaw = MBCapsuleEffData[MBCapsuleEffNum];
            glowTimeF = (float)glowTimeRaw * (1.0f / 32767.0f);
            CAPSULE_EFF_RAND_NEXT();
            glowSizeRaw = MBCapsuleEffData[MBCapsuleEffNum];
            glowSizeF = (float)glowSizeRaw * (1.0f / 32767.0f);
            CAPSULE_EFF_RAND_NEXT();
            glowSpeedRaw = MBCapsuleEffData[MBCapsuleEffNum];
            glowSpeedF = (float)glowSpeedRaw * (1.0f / 32767.0f);
            glowColor = color;
            glowIdx = MBCapsuleGlowEffAdd(CapsuleThrowEff, &glowPos, &glowVel, (int)(45.0f * (0.2f + glowTimeF)),
                alpha * (100.0f * (0.5f + (0.025f * glowSizeF))), 0.1f * glowSpeedF, 0.97999996f, &glowColor);
            if (glowIdx >= 0) {
                MBCapsuleGlowEffSzeSet(CapsuleThrowEff, glowIdx, -1);
            }
        }
        HuPrcVSleep();
    }
    return coinNum;
}

// Waits for the throw effects, then releases all of them.
static int CapsuleThrowMasuWait(int coinNum)
{
    return CapsuleThrowMasuWaitMain(coinNum, TRUE);
}

static int CapsuleThrowMasuWaitMain(int coinNum, BOOL waitF)
{
    int time;

    if (waitF && !CapsuleLaunchFade) {
        time = 0;
        do {
            if (CapsuleLaunchFade) {
                if (!MBWipeSpecialStatGet()) {
                    if (CapsuleLaunchEvent == NULL) {
                        MBWipeDissolveFadeOut();
                    } else {
                        CapsuleLaunchEvent(FALSE);
                    }
                    HuPrcVSleep();
                }
                break;
            }
            HuPrcVSleep();
            time++;
        } while ((u32)time < 18 || MBCapsuleCoinEffNumGet(CapsuleThrowMasuEff) > 0
            || MBCapsuleGlowEffDispGet(CapsuleGlowEff) > 0);
    }
    if (CapsuleGlowEff != NULL) {
        MBCapsuleGlowEffKill(CapsuleGlowEff);
    }
    CapsuleGlowEff = NULL;
    if (CapsuleRingEff != NULL) {
        MBCapsuleRingEffKill(CapsuleRingEff);
    }
    CapsuleRingEff = NULL;
    if (CapsuleStarEff != NULL) {
        MBCapsuleStarEffKill(CapsuleStarEff);
    }
    CapsuleStarEff = NULL;
    if (CapsuleLightEff != NULL) {
        MBCapsuleShootEffKill(CapsuleLightEff);
    }
    CapsuleLightEff = NULL;
    if (CapsuleThrowMasuEff != NULL) {
        MBCapsuleCoinEffKill(CapsuleThrowMasuEff);
    }
    CapsuleThrowMasuEff = NULL;
    if (CapsuleThrowEff != NULL) {
        MBCapsuleGlowEffKill(CapsuleThrowEff);
    }
    CapsuleThrowEff = NULL;
    CapsuleCrackEffKill();
    CapsuleTrailEffKill();
    return TRUE;
}

void MBCapsuleThrowHookSet(void (*hook)(BOOL startF))
{
    CapsuleThrowHook = hook;
}


typedef struct CapsuleLaunchWork_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int capsuleNo;
    /* 0x08 */ int masuId;
    /* 0x0C */ int maxTime;
    /* 0x10 */ float startT; /* Initial flight fraction; one or more goes straight to the landing. */
    /* 0x14 */ float speed;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
    /* 0x24 */ HuVecF startPos;
    /* 0x30 */ HuVecF endPos;
    /* 0x3C */ HuVecF masuPos;
} CAPSULE_LAUNCH_WORK;


static void CapsuleThrowEffCreate(int playerNo, float *x, float *y, float *z, float yOfs, int masuId, float time);
void MBCapsuleLandCreate(int playerNo, int masuId, int capsuleNo, int cameraF);
void MBCapsuleLandCreate2(int playerNo, int masuId, int capsuleNo, int cameraF, int fadeF, HuVecF *fromPos);
void MBCapsuleLaunchEventSet(void (*event)(BOOL));
int MBCameraPush(void);
void MBWipeDissolveFadeOut(void);
void MBWipeDissolveFadeIn(void);
static void CapsuleLaunchMain(CAPSULE_LAUNCH_WORK *work);
static void CapsuleLaunchEnd(CAPSULE_LAUNCH_WORK *work);
static void CapsuleLaunchCreate(HuVecF *startPos, HuVecF *endPos, HuVecF *masuPos, int playerNo, int masuId,
    int capsuleNo, int maxTime, float startT, float speed, int unk18, int unk1C, int fadeF, int unk20);

// Starts a standalone throw-path search between positions supplied by a board event.
// Arc height grows with distance and is capped at 700 world units.
void MBCapsuleThrowEffCreate(HuVecF *startPos, HuVecF *endPos, float time)
{
    HuVecF delta;
    float x[3];
    float y[3];
    float z[3];
    float dist;
    float yOfs;

    x[0] = startPos->x;
    x[1] = startPos->x;
    x[2] = endPos->x;
    y[0] = startPos->y;
    y[1] = startPos->y;
    y[2] = endPos->y;
    z[0] = startPos->z;
    z[1] = startPos->z;
    z[2] = endPos->z;
    PSVECSubtract(endPos, startPos, &delta);
    dist = PSVECMag(&delta);
    yOfs = 50.0f + (0.1f * dist);
    if (yOfs > 700.0f) {
        yOfs = 700.0f;
    }
    CapsuleThrowEffCreate(-1, x, y, z, yOfs, -1, time);
}

// Scripted callers poll for the path bend and flight duration; success destroys the search.
BOOL MBCapsuleThrowEffCheck(HuVecF *pos, int *maxTime)
{
    CAPSULE_THROW_EFF_WORK *work;
    HU3D_MODEL *modelP;
    BOOL paramSetF;
    BOOL result;

    if (capsuleThrowEffMdl == -1) {
        paramSetF = FALSE;
    } else {
        modelP = &Hu3DData[capsuleThrowEffMdl];
        work = modelP->hookData;
        if (!work->endF) {
            paramSetF = FALSE;
        } else {
            pos->x = work->x[1];
            pos->y = work->y[1];
            pos->z = work->z[1];
            *maxTime = work->maxTime;
            paramSetF = TRUE;
        }
    }
    result = paramSetF;
    if (result) {
        if (capsuleThrowEffMdl != -1) {
            Hu3DModelKill(capsuleThrowEffMdl);
        }
        capsuleThrowEffMdl = -1;
    }
    return result;
}

// Plays a supplied throw arc with the default speed and a fade.
void MBCapsuleLaunchCreate(HuVecF *startPos, HuVecF *endPos, HuVecF *masuPos, int playerNo, int masuId,
    int capsuleNo, int maxTime, float startT)
{
    CapsuleLaunchCreate(startPos, endPos, masuPos, playerNo, masuId, capsuleNo, maxTime, startT, 1.0f, 1, 0, 0, 1);
}

// Plays a supplied throw arc with caller-supplied speed and fade settings.
void MBCapsuleLaunchTimeCreate(HuVecF *startPos, HuVecF *endPos, HuVecF *masuPos, int playerNo, int masuId,
    int capsuleNo, int maxTime, float startT, float speed, int unk18, int unk1C)
{
    CapsuleLaunchCreate(startPos, endPos, masuPos, playerNo, masuId, capsuleNo, maxTime, startT, speed, unk18, unk1C, 0, 1);
}

static void CapsuleLaunchCreate(HuVecF *startPos, HuVecF *endPos, HuVecF *masuPos, int playerNo, int masuId,
    int capsuleNo, int maxTime, float startT, float speed, int unk18, int unk1C, int fadeF, int unk20)
{
    CAPSULE_LAUNCH_WORK *work;
    CAPSULE_LAUNCH_WORK *workData;

    workData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*work), 0x10000000);
    work = workData;
    memset(work, 0, sizeof(*work));
    work->playerNo = playerNo;
    work->capsuleNo = capsuleNo;
    work->masuId = masuId;
    work->maxTime = maxTime;
    work->startT = startT;
    work->speed = speed;
    work->unk18 = unk18;
    work->unk1C = unk1C;
    work->unk20 = unk20;
    work->startPos = *startPos;
    work->endPos = *endPos;
    work->masuPos = *masuPos;
    if (fadeF) {
        CapsuleLaunchFade = TRUE;
    } else {
        CapsuleLaunchFade = FALSE;
    }
    if (CapsuleLaunchFade == 0) {
        CapsuleLaunchMain(work);
        CapsuleLaunchEnd(work);
    } else if (work->masuId > 0) {
        MBCapsuleMasuSet(work->masuId, work->capsuleNo, work->playerNo);
    }
    HuMemDirectFree(work);
}

// Plays a capsule landing at a space, optionally launched from a position and wrapped in a camera push.
void MBCapsuleLandCreate(int playerNo, int masuId, int capsuleNo, int cameraF)
{
    MBCapsuleLandCreate2(playerNo, masuId, capsuleNo, cameraF, FALSE, NULL);
}

static inline CAPSULE_LAUNCH_WORK *CapsuleLaunchWorkAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_LAUNCH_WORK), 0x10000000);
}

void MBCapsuleLandCreate2(int playerNo, int masuId, int capsuleNo, int cameraF, int fadeF, HuVecF *fromPos)
{
    CAPSULE_LAUNCH_WORK *work;
    CAPSULE_LAUNCH_WORK *workFree;
    HuVecF startPos;
    HuVecF endPos;
    HuVecF masuPos;
    HuVecF from;
    HuVecF dir;
    HuVecF offset1;
    HuVecF offset2;

    if (cameraF && !fadeF) {
        MBCameraPush();
        MBWipeDissolveFadeOut();
    }
    MBCapsuleLaunchEventSet(NULL);
    MBMasuPosGet(masuId, &masuPos);
    endPos = masuPos;
    startPos = endPos;
    startPos.y += 1000.0f;
    endPos.y += 500.0f;
    if (fromPos != NULL) {
        from = *fromPos;
        PSVECSubtract(&from, &masuPos, &dir);
        dir.y = 0.0f;
        if (PSVECMag(&dir) > 0.0f) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &offset1, 400.0f);
        PSVECScale(&dir, &offset2, 200.0f);
        PSVECAdd(&startPos, &offset1, &startPos);
        PSVECAdd(&endPos, &offset2, &endPos);
    }
    work = CapsuleLaunchWorkAlloc();
    memset(work, 0, sizeof(*work));
    work->playerNo = playerNo;
    work->capsuleNo = capsuleNo;
    work->masuId = masuId;
    work->maxTime = 45;
    work->startT = 0.6f;
    work->speed = 1.0f;
    work->unk18 = 1;
    work->unk1C = 1;
    work->unk20 = 1;
    work->startPos = startPos;
    work->endPos = endPos;
    work->masuPos = masuPos;
    if (fadeF) {
        CapsuleLaunchFade = TRUE;
    } else {
        CapsuleLaunchFade = FALSE;
    }
    if (CapsuleLaunchFade == 0) {
        CapsuleLaunchMain(work);
        CapsuleLaunchEnd(work);
    } else if (work->masuId > 0) {
        MBCapsuleMasuSet(work->masuId, work->capsuleNo, work->playerNo);
    }
    workFree = work;
    HuMemDirectFree(workFree);
    if (cameraF && !fadeF) {
        MBCameraPop(1);
        MBCameraMotionWait();
        MBWipeDissolveFadeIn();
    }
}

// Starts a landing at a space without any flight.
void MBCapsuleLaunchMasuCreate(int playerNo, int masuId, int capsuleNo)
{
    CAPSULE_LAUNCH_WORK *work;
    CAPSULE_LAUNCH_WORK *workFree;
    HuVecF masuPos;

    MBMasuPosGet(masuId, &masuPos);
    work = CapsuleLaunchWorkAlloc();
    memset(work, 0, sizeof(*work));
    work->playerNo = playerNo;
    work->capsuleNo = capsuleNo;
    work->masuId = masuId;
    work->maxTime = 1;
    work->startT = 1.0f;
    work->speed = 1.0f;
    work->unk18 = 0;
    work->unk1C = 0;
    work->unk20 = 0;
    work->startPos = masuPos;
    work->endPos = masuPos;
    work->masuPos = masuPos;
    CapsuleLaunchFade = 0;
    if (CapsuleLaunchFade == 0) {
        CapsuleLaunchMain(work);
        CapsuleLaunchEnd(work);
    } else if (work->masuId > 0) {
        MBCapsuleMasuSet(work->masuId, work->capsuleNo, work->playerNo);
    }
    workFree = work;
    HuMemDirectFree(workFree);
}

void MBCapsuleLaunchEventSet(void (*event)(BOOL))
{
    CapsuleLaunchEvent = event;
}

void MBCapsuleLaunchFadeSet(int fade)
{
    CapsuleLaunchFade = fade;
}


// Plays a supplied capsule arc, landing effects, and placement synchronously.
// These event throws request no bonus coins and bracket playback with the throw hook.
static void CapsuleLaunchMain(CAPSULE_LAUNCH_WORK *work)
{
    static GXColor colorTbl[5] = {
        { 192, 255, 192, 255 },
        { 255, 255, 192, 255 },
        { 255, 192, 192, 255 },
        { 192, 255, 255, 255 },
        { 192, 128, 255, 255 },
    };
    int capsuleNo;
    int masuId;
    int i;
    int time;
    int mdlId;
    int seNo;
    float t;
    GXColor color;
    HuVecF effPos;
    HuVecF pos;
    HuVecF vel;
    float x[3];
    float y[3];
    float z[3];
    HuVecF throwOut;
    GXColor glowColor;
    HuVecF glowPos;
    HuVecF glowVel;
    GXColor *glowColorP;
    HuVecF *glowVelP;
    HuVecF *glowPosP;

    if (CapsuleThrowHook) {
        CapsuleThrowHook(TRUE);
    }
    capsuleNo = work->capsuleNo;
    masuId = work->masuId;
    CapsuleThrowMasuSet(masuId, capsuleNo);
    x[0] = work->startPos.x;
    x[1] = work->endPos.x;
    x[2] = work->masuPos.x;
    y[0] = work->startPos.y;
    y[1] = work->endPos.y;
    y[2] = work->masuPos.y;
    z[0] = work->startPos.z;
    z[1] = work->endPos.z;
    z[2] = work->masuPos.z;
    mdlId = MBCapsuleMdlCreate(work->capsuleNo, FALSE);
    MBModelPosSetV(mdlId, &work->startPos);
    MBModelScaleSet(mdlId, 1.0f, 1.0f, 1.0f);
    MBModelLayerSet(mdlId, 6);
    CapsuleCameraSet(x, y, z, 3);
    if (work->startT < 1.0f) {
        if (work->masuId > 0) {
            switch (work->unk20) {
                case 1:
                    pos.x = pos.z = 0.0f;
                    pos.y = 100.0f;
                    MBCameraMasuViewSet(work->masuId, NULL, &pos, 2500.0f, -1.0f, -1);
                    MBCameraMotionWait();
                    break;
                case 2:
                    MBCameraModelViewSet(mdlId, NULL, NULL, 2500.0f, -1.0f, -1);
                    break;
            }
            if (work->unk1C) {
                for (i = work->maxTime; i > 0; i--) {
                    t = (float)i / (float)work->maxTime;
                    CapsuleCameraCalc(t, x, y, z, &throwOut, 3);
                    effPos.x = throwOut.x;
                    effPos.y = throwOut.y;
                    effPos.z = throwOut.z;
                    if (!MBCapsulePointCullCheck(&effPos)) {
                        break;
                    }
                }
                work->startT = t;
            }
        }
        if (work->unk18) {
            if (CapsuleLaunchEvent == NULL) {
                MBWipeDissolveFadeIn();
            } else {
                CapsuleLaunchEvent(TRUE);
            }
        }
    }
    if (work->startT < 1.0f) {
        CapsuleTrailEffAdd(&work->startPos, work->capsuleNo);
    }
    if (work->startT < 1.0f) {
        seNo = MBAudFXPlay(0x455);
    } else {
        seNo = -1;
    }
    time = work->startT * work->maxTime;
    do {
        if (work->startT >= 1.0f) {
            break;
        }
        time++;
        t = (float)time / (float)work->maxTime;
        if (t > work->speed) {
            break;
        }
        CapsuleCameraCalc(t, x, y, z, &throwOut, 3);
        effPos.x = throwOut.x;
        effPos.y = throwOut.y;
        effPos.z = throwOut.z;
        MBModelPosSet(mdlId, effPos.x, effPos.y, effPos.z);
        MBModelScaleSet(mdlId, 0.5f, 0.5f, 0.5f);
        if (work->startT < 1.0f) {
            CapsuleTrailEffPosSet(&effPos);
        }
        if (CapsuleGlowEff != NULL) {
            pos.x = effPos.x + ((0.5f - MBCapsuleEffRandF()) * 100.0f * 0.75f);
            pos.y = effPos.y + ((0.5f - MBCapsuleEffRandF()) * 100.0f * 0.75f);
            pos.z = effPos.z + ((0.5f - MBCapsuleEffRandF()) * 100.0f * 0.75f);
            vel.x = vel.y = vel.z = 0.0f;
            color = colorTbl[MBCapsuleColorGet(work->capsuleNo)];
            color.a = (u8)(192.0f + (63.0f * MBCapsuleEffRandF()));
            glowColor = color;
            glowColorP = &glowColor;
            glowVel = vel;
            glowVelP = &glowVel;
            glowPos = pos;
            glowPosP = &glowPos;
            MBCapsuleGlowEffAdd(CapsuleGlowEff, glowPosP, glowVelP, (int)(60.0f * (1.0f + MBCapsuleEffRandF())),
                100.0f * (0.3f + (0.025f * MBCapsuleEffRandF())), 0.05f * (1.0f + (0.25f * MBCapsuleEffRandF())),
                -0.025f, glowColorP);
        }
        if (CapsuleLaunchFade && !MBWipeSpecialStatGet()) {
            if (CapsuleLaunchEvent == NULL) {
                MBWipeDissolveFadeOut();
            } else {
                CapsuleLaunchEvent(FALSE);
            }
            HuPrcVSleep();
            break;
        }
        HuPrcVSleep();
    } while (time < work->maxTime);
    if (seNo != -1) {
        MBAudFXStop(seNo);
    }
    seNo = -1;
    if (work->speed >= 1.0f && !CapsuleLaunchFade) {
        MBAudFXPlay(0x428);
    }
    effPos = work->endPos;
    effPos.y -= 10000.0f;
    CapsuleTrailEffPosSet(&effPos);
    MBModelDispSet(mdlId, FALSE);
    if (work->startT < 1.0f && work->masuId > 0) {
        omVibrate(work->playerNo, 20, 7, 3);
    }
    if (work->masuId > 0 && CapsuleLaunchFade) {
        MBCapsuleMasuSet(work->masuId, work->capsuleNo, work->playerNo);
        CapsuleThrowMasuWaitMain(0, FALSE);
    } else if (work->masuId > 0) {
        CapsuleThrowMasuExec(work->masuId, work->capsuleNo, work->playerNo, FALSE);
        CapsuleThrowMasuWaitMain(0, TRUE);
        if (work->masuId > 0) {
            fn_801EC328(work->masuId, work->capsuleNo);
        }
    } else {
        CapsuleThrowMasuWaitMain(0, FALSE);
    }
    if (work->unk20 == 2 && !CapsuleLaunchFade) {
        MBCameraMotionWait();
        MBCameraFocusReset();
    }
    MBCapsuleMdlKill(mdlId);
    if (work->startT < 1.0f && !MBWipeSpecialStatGet() && work->unk18) {
        if (CapsuleLaunchEvent == NULL) {
            MBWipeDissolveFadeOut();
        } else {
            CapsuleLaunchEvent(FALSE);
        }
    }
    if (CapsuleThrowHook) {
        CapsuleThrowHook(FALSE);
    }
}

static void CapsuleLaunchEnd(CAPSULE_LAUNCH_WORK *work)
{
}

// MATCH HACK
static float capsuleUnusedCam2[6] = { -90.0f, 0.0f, 0.0f, 0.0f, 10.0f, 50.0f };

// Installs a board's supplied capsule list, retaining only entries enabled for distribution.
// Existing-save setup also clears the two capsule counters.
typedef struct CapsulePosSetMasu_s {
    /* 0x00 */ s16 flag; /* Bit 0: selectable destination, bit 15: visited but blocked. */
    /* 0x02 */ s16 nextNum; /* Spaces reached forward from this one. */
    /* 0x04 */ s16 next[16];
    /* 0x24 */ s16 prevNum; /* Spaces that reach this one. */
    /* 0x26 */ s16 prev[16];
} CAPSULE_POSSET_MASU;

extern BOOL MBCapsuleMasuMoveCheck(int masuId);

static void PosSetMasuPathCheck(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 prevId);
static void PosSetMasuPath(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 num, s16 prevId);
static void PosSetMasuPathForward(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 num, s16 prevId);
static BOOL PosSetMasuListCheck(CAPSULE_POSSET_MASU *masuFlag, s16 masuId);
static void PosSetMasuLoopCheck(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 linkId, s16 mode);
static BOOL PosSetMasuCheck(int masuId);
static BOOL PosSetMasuDispCheck(int masuId);
static void PosSetMasuListGet(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 backMax, s16 frontMax);
static int PosSetMasuPathComSearch(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 targetId, s16 depth);
static int PosSetMasuPathComSearchEnd(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 targetId, s16 depth);
static int PosSetMasuPathComSearchExec(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 targetId);

s16 MBCapsuleMasuIdGet(s16 masuId);
s16 MBCapsuleUseModeGet(s16 capsuleNo);
static void CapsuleGuideObjCreate(void);
static void CapsuleGuideObjKill(void);
static void CapsuleSelectObjCreate(void);
static void CapsuleSelectObjKill(void);
static void CapsuleGuideObjRotYSet(int masuId, float rotY);
static void CapsuleGuideObjGrowSet(void);
static void CapsuleSelectObjAddAll(s16 unused, s16 masuFlag[][35]);
static void CapsuleSelectObjDispSet(BOOL dispF);
static void CapsuleSelectObjPosSet(HuVecF *pos, int masuId);
static void CapsuleSelectObjNext(void);
static float AngleSumWrap(float targetAngle, float stickAngle);
static float CameraXZAngleGet(float angle);
s8 MBPadStkX(int playerNo);
s8 MBPadStkY(int playerNo);
u16 MBPadBtnDown(int playerNo);
int MBCapsuleMdlDataNumGet(int capsuleNo);

typedef struct CapsulePosSetWork_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int unusedResult; /* Initialized to -1 and otherwise unused. */
    /* 0x08 */ int capsuleNo;
    /* 0x0C */ int capObjId; /* Preview capsule model. */
    /* 0x10 */ int cameraObjId; /* Hidden model the camera follows. */
    /* 0x14 */ int helpWinId; /* Help window. */
    /* 0x18 */ int messageWinId; /* Prompt window. */
} CAPSULE_POSSET_WORK;

static int capsuleSearchBackF[8];

static void PosSetMain(CAPSULE_POSSET_WORK *work);
static void PosSetComMain(CAPSULE_POSSET_WORK *work);
static void PosSetKill(CAPSULE_POSSET_WORK *work);

// Called by MBCapsuleUse to choose a capsule destination or route to use/discard prompts.
// Returns a space ID, -1 for cancel, -2 for discard, or -3 for use on the player.
int MBCapsulePosSet(int playerNo, int capsuleNo)
{
    CAPSULE_POSSET_WORK *workData;
    CAPSULE_POSSET_WORK *work;

    capsuleNo = (u8)capsuleNo;
    switch (MBCapsuleUseModeGet((s16)capsuleNo)) {
        case 0:
            capsulePosSetResult = -3;
            return capsulePosSetResult;
        case 3:
        case 4:
            capsulePosSetResult = -2;
            return capsulePosSetResult;
    }

    capsulePosSetResult = -1;
    workData = HuMemDirectMallocNum(HEAP_SYSTEM, 32, 0x10000000);
    work = workData;
    work->playerNo = playerNo;
    work->unusedResult = -1;
    work->capsuleNo = capsuleNo;
    work->capObjId = -1;
    work->cameraObjId = -1;
    work->helpWinId = -1;
    work->messageWinId = -1;
    if (!GwPlayer[playerNo].comF || (_CheckFlag(0x1000F) && CapsulePosSetFirstF_802F3CB0)) {
        CapsulePosSetFirstF_802F3CB0 = 0;
        PosSetMain(work);
    } else {
        PosSetComMain(work);
    }
    HuMemDirectFree(work);
    if (capsulePosSetResult == -1) {
        capsulePosSetFlag[playerNo] = 1;
    }
    return capsulePosSetResult;
}

// Scans reachable placement counts from every space during capsule initialization.
void MBCapsulePosSetInit(void)
{
    int maxNum = 0;
    CAPSULE_POSSET_MASU *masuFlagData;
    CAPSULE_POSSET_MASU *masuFlag;
    int masuId;
    int i;
    int num;

    masuFlagData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_POSSET_MASU) * 256, 0x10000000);
    masuFlag = masuFlagData;
    for (masuId = 1; masuId <= MBMasuRawNumGet(); masuId++) {
        memset(masuFlag, 0, sizeof(CAPSULE_POSSET_MASU) * 256);
        CapsuleSearchNextF = TRUE;
        PosSetMasuListGet(masuFlag, masuId, 5, 5);
        for (i = 0, num = 1; i < 256; i++) {
            if (masuFlag[masuId].flag & 1) {
                num++;
            }
        }
        if (num > maxNum) {
            maxNum = num;
        }
    }
    HuMemDirectFree(masuFlag);
}

// Releases route guides, space markers, camera focus model, and selection windows.

// Computer capsule placement: prefers spaces holding a Hone capsule, then empty spaces.
static char capsulePosSetInsertMes[16];
static char capsulePosSetInsertMes2[16];

// Runs destination selection for a capsule: the cursor walks the selectable spaces along the board's
// links. A computer player in the tutorial walks to a precomputed destination by pressing the stick.
static inline CAPSULE_POSSET_MASU *PosSetMasuAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_POSSET_MASU) * 256, 0x10000000);
}

static void PosSetMain(CAPSULE_POSSET_WORK *work)
{
    s16 list[256];
    float candidateRot[24];
    float candidateAngle[24];
    float candidateDir[24];
    s16 candidates[24];
    HuVecF cameraOffset;
    HuVecF playerPos;
    HuVecF moveTargetPos;
    HuVecF moveDelta;
    float t;
    HuVecF targetPos;
    HuVecF currentPos;
    HuVecF delta;
    CAPSULE_POSSET_MASU *masuFlag;
    HuVecF stickDir;
    int comNext;
    int i;
    int j;
    int id;
    int previousMasuId;
    int validF;
    int masuId;
    int direction;
    int maxTime;
    int time;
    int mdlId;
    int result;
    int aF;
    s16 count;
    s16 heading;
    float bestAngle;
    s16 targetId;
    s16 frontNum;
    int capsuleMes;
    int btn;
    s16 linkNum;
    int capsuleMesPrev;
    int comWait;
    int initialF;
    float cameraZoom;
    float angleEnd;
    s16 validParentNum;
    float angle;
    s16 selectedId;
    float diffAngle;
    s16 tutorialResult;
    int directF;

    masuId = GwPlayer[work->playerNo].masuId;
    previousMasuId = masuId;
    validF = FALSE;
    directF = FALSE;
    direction = 1;
    masuFlag = PosSetMasuAlloc();
    PosSetMasuListGet(masuFlag, masuId, 5, 5);
    for (i = 1, count = 0; i < MBMasuNumGet(); i++) {
        if (masuFlag[i].flag & 1) {
            list[count] = i;
            count += 1;
        }
    }
    targetId = list[MBRandMod(count)];
    comWait = MBRandMod(30);
    if (_CheckFlag(0x1000F)) {
        tutorialResult = MBTutorialCall(0x12);
        if (tutorialResult > 0) {
            targetId = tutorialResult;
        }
    }
    MBCapsuleSelFocusSet(work->playerNo, work->capsuleNo, &mdlId, &result);
    work->capObjId = mdlId;
    MBModelLayerSet(work->capObjId, 4);
    MBModelAttrSet(work->capObjId, ((1 << 30) | (1 << 0)));
    cameraZoom = MBCameraZoomGet();
    MBCameraOffsetGet(&cameraOffset);
    work->cameraObjId = MBModelCreate(MBCapsuleMdlDataNumGet(work->capsuleNo), NULL, TRUE);
    MBModelDispSet(work->cameraObjId, FALSE);
    MBPlayerPosGet(work->playerNo, &playerPos);
    MBModelPosSetV(work->cameraObjId, &playerPos);
    MBCameraModelViewSet(work->cameraObjId, NULL, NULL, 3200.0f, -1.0f, 15);
    initialF = TRUE;
    work->helpWinId = MBWinCreateHelp(DATANUM(0x1B, 0x26));
    capsulePosSetInsertMes[0] = 14;
    capsulePosSetInsertMes[1] = 1;
    capsulePosSetInsertMes[2] = 0;
    MBTopWinInsertMesSet((u32)capsulePosSetInsertMes, 0);
    capsulePosSetInsertMes2[0] = 14;
    capsulePosSetInsertMes2[1] = 3;
    capsulePosSetInsertMes2[2] = 0;
    MBTopWinInsertMesSet((u32)capsulePosSetInsertMes2, 1);
    MBWinAttrSet(work->helpWinId, 2048);
    work->messageWinId = -1;
    capsuleMes = capsuleMesPrev = -1;
    CapsuleGuideObjCreate();
    CapsuleSelectObjCreate();
    CapsuleSelectObjAddAll(masuId, (s16(*)[35])masuFlag);
    CapsuleSelectObjDispSet(TRUE);
    for (;;) {
        MBMasuPosGet(masuId, &currentPos);
        if (masuFlag[masuId].flag & 1) {
            validF = TRUE;
            CapsuleSelectObjPosSet(&currentPos, masuId);
        } else {
            validF = FALSE;
        }
        frontNum = validParentNum = linkNum = 0;
        for (i = 0; i < masuFlag[masuId].nextNum; i++) {
            id = masuFlag[masuId].next[i];
            if (id > 0 && masuFlag[id].flag != 0) {
                candidates[linkNum] = id;
                linkNum++;
                frontNum++;
            }
        }
        for (i = 0; i < masuFlag[masuId].prevNum; i++) {
            id = masuFlag[masuId].prev[i];
            if (id > 0 && masuFlag[id].flag != 0) {
                candidates[linkNum] = id;
                linkNum += 1;
                validParentNum += 1;
            }
        }
        if (!validF && frontNum == 1 && validParentNum == 1 && masuId != GwPlayer[work->playerNo].masuId) {
            directF = TRUE;
        } else {
            directF = FALSE;
        }
        for (j = 0; j < linkNum; j++) {
            MBMasuPosGet(candidates[j], &targetPos);
            PSVECSubtract(&targetPos, &currentPos, &delta);
            angleEnd = (float)(90.0 - ((atan2(delta.z, delta.x) / M_PI) * 180.0));
            OSf32tos16(&angleEnd, &heading);
            if (heading < 0) {
                heading += 360;
            }
            if (heading > 360) {
                heading -= 360;
            }
            candidateRot[j] = (float)heading;
            candidateAngle[j] = CameraXZAngleGet((float)heading);
            heading = ((heading + 22) / 45) * 45;
            candidateDir[j] = (float)heading;
        }
        if (!directF) {
            for (j = 0; j < linkNum; j++) {
                CapsuleGuideObjRotYSet(masuId, candidateRot[j]);
            }
        }
        if (validF) {
            MBAudFXPlay(0x25);
        }
        do {
            stickDir.x = (float)MBPadStkX(work->playerNo);
            stickDir.y = 0.0f;
            stickDir.z = (float)MBPadStkY(work->playerNo);
            btn = MBPadBtnDown(work->playerNo);
            if (btn & PAD_BUTTON_A) {
                aF = TRUE;
            } else {
                aF = FALSE;
            }
            if (initialF) {
                MBModelDispSet(work->capObjId, TRUE);
                MBCameraMotionWait();
                initialF = FALSE;
            }
            comNext = -1;
            if (GwPlayer[work->playerNo].comF && !_CheckFlag(0x1000F)) {
                capsulePosSetResult = -1;
                goto cleanup;
            }
            if (GwPlayer[work->playerNo].comF) {
                if (--comWait > 0) {
                    stickDir.x = stickDir.y = stickDir.z = 0.0f;
                    btn = 0;
                    aF = btn;
                } else {
                    if (masuId == targetId) {
                        aF = TRUE;
                    } else {
                        comNext = PosSetMasuPathComSearchExec(masuFlag, masuId, targetId);
                        if (comNext <= 0 || comNext == masuId) {
                            btn = PAD_BUTTON_B;
                        }
                    }
                    comWait = MBRandMod(30);
                }
            }
            if (directF) {
                if (direction > 0) {
                    masuId = candidates[0];
                } else {
                    masuId = candidates[1];
                }
            } else if (aF) {
                if (validF) {
                    MBAudFXPlay(0x26);
                    capsulePosSetResult = masuId;
                    goto cleanup;
                }
            } else if (btn & PAD_BUTTON_B) {
                capsulePosSetResult = -1;
                goto cleanup;
            } else if (comNext >= 0) {
                masuId = comNext;
            } else if (fabs(stickDir.x) >= 8.0 || fabs(stickDir.z) >= 8.0) {
                angle = (float)((atan2(stickDir.x, -stickDir.z) / M_PI) * 180.0);
                diffAngle = 180.0f;
                bestAngle = 180.0f;
                selectedId = -1;
                for (j = 0; j < linkNum; j++) {
                    diffAngle = AngleSumWrap(candidateAngle[j], angle);
                    if (fabs(diffAngle) < 45.0 && fabs(diffAngle) < bestAngle) {
                        selectedId = candidates[j];
                    }
                }
                if (selectedId != -1) {
                    masuId = selectedId;
                }
            }
            HuPrcVSleep();
        } while (masuId == previousMasuId);
        CapsuleGuideObjGrowSet();
        CapsuleSelectObjNext();
        playerPos = currentPos;
        MBMasuPosGet(masuId, &moveTargetPos);
        PSVECSubtract(&moveTargetPos, &playerPos, &moveDelta);
        t = PSVECMag(&moveDelta);
        maxTime = (int)(t / 30.000002f);
        for (time = 1; time < maxTime; time++) {
            t = (float)time / (float)maxTime;
            PSVECSubtract(&moveTargetPos, &playerPos, &moveDelta);
            PSVECScale(&moveDelta, &moveDelta, t);
            PSVECAdd(&playerPos, &moveDelta, &moveDelta);
            MBModelPosSet(work->cameraObjId, moveDelta.x, moveDelta.y, moveDelta.z);
            HuPrcVSleep();
        }
        for (time = 0; time < linkNum; time++) {
            if (masuId == candidates[time]) {
                break;
            }
        }
        if (time < frontNum) {
            direction = 1;
        } else {
            direction = -1;
        }
        previousMasuId = masuId;
    }
cleanup:
    HuMemDirectFree(masuFlag);
    if (work->helpWinId != -1) {
        MBWinKill(work->helpWinId);
    }
    work->helpWinId = -1;
    if (work->messageWinId != -1) {
        MBWinKill(work->messageWinId);
    }
    work->messageWinId = -1;
    if (capsulePosSetResult != -1) {
        MBWipeDissolveFadeOut();
        capsuleFocusFlag[work->playerNo] = 1;
    }
    work->capObjId = -1;
    MBCameraMasuViewSet(GwPlayer[work->playerNo].masuId, NULL, &cameraOffset, cameraZoom, -1.0f, -1);
    MBCameraMotionWait();
    PosSetKill(work);
}

static void PosSetComMain(CAPSULE_POSSET_WORK *work)
{
    int padNo;
    int masuId;
    int startId;
    s16 targetId;
    CAPSULE_POSSET_MASU *masuFlagData;
    s16 *masuListData;
    CAPSULE_POSSET_MASU *masuFlag;
    s16 *masuList;
    s16 count;
    int i;
    int mdlId;
    int result;
    int tutorialResult;

    padNo = GwPlayer[work->playerNo].padNo;
    masuId = GwPlayer[work->playerNo].masuId;
    masuFlagData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_POSSET_MASU) * 256, 0x10000000);
    masuFlag = masuFlagData;
    memset(masuFlag, 0, sizeof(CAPSULE_POSSET_MASU) * 256);
    masuListData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(s16) * 256, 0x10000000);
    masuList = masuListData;
    memset(masuList, 0, sizeof(s16) * 256);
    count = 0;
    if (capsuleSearchBackF[work->playerNo]) {
        CapsuleSearchNextF = TRUE;
        PosSetMasuPathForward(masuFlag, masuId, 5, -1);
        startId = (s16)MBMasuMoveFlagFindPath(-1, 0x8000);
        if (startId != masuId) {
            PosSetMasuPathCheck(masuFlag, MBMasuTypeFindLink(startId, 0), -1);
        }
    } else {
        CapsuleSearchNextF = TRUE;
        PosSetMasuListGet(masuFlag, masuId, 5, 5);
    }
    masuFlag[masuId].flag = 0x8000;
    for (i = 1, count = 0; i < 256; i++) {
        if (i != masuId && (masuFlag[i].flag & 1) && MBCapsuleMasuIdGet(i) == 0x28) {
            masuList[count] = i;
            count++;
        }
    }
    if (100.0f * MBCapsuleEffRandF() < 70.0f) {
        count = 0;
    }
    if (count <= 0) {
        for (i = 1, count = 0; i < 256; i++) {
            if (i != masuId && (masuFlag[i].flag & 1) && MBMasuCapsuleGet(i) == -1) {
                masuList[count] = i;
                count++;
            }
        }
    }
    if (count <= 0) {
        for (i = 1, count = 0; i < 256; i++) {
            if (i != masuId && (masuFlag[i].flag & 1)) {
                masuList[count] = i;
                count++;
            }
        }
    }
    if (count <= 0) {
        targetId = -1;
    } else if (count <= 1) {
        targetId = masuList[0];
    } else {
        targetId = masuList[MBRandMod(count)];
    }
    capsulePosSetResult = targetId;
    MBCapsuleSelFocusSet(work->playerNo, work->capsuleNo, &mdlId, &result);
    work->capObjId = mdlId;
    MBModelLayerSet(work->capObjId, 4);
    MBModelAttrSet(work->capObjId, ((1 << 30) | (1 << 0)));
    CapsuleGuideObjCreate();
    CapsuleSelectObjCreate();
    HuMemDirectFree(masuFlag);
    HuMemDirectFree(masuList);
    if (capsulePosSetResult != -1 && _CheckFlag(0x1000F)) {
        tutorialResult = MBTutorialCall(0x12);
        if (tutorialResult > 0) {
            capsulePosSetResult = tutorialResult;
        }
    }
    work->capObjId = -1;
    PosSetKill(work);
}

static void PosSetKill(CAPSULE_POSSET_WORK *work)
{
    CapsuleGuideObjKill();
    CapsuleSelectObjKill();
    if (work->cameraObjId != -1) {
        MBModelKill(work->cameraObjId);
    }
    work->cameraObjId = -1;
    if (work->helpWinId != -1) {
        MBWinKill(work->helpWinId);
    }
    work->helpWinId = -1;
    if (work->messageWinId != -1) {
        MBWinKill(work->messageWinId);
    }
    work->messageWinId = -1;
}


// Candidate enumeration accepts regular spaces with compatible capsules and no player on them.
static BOOL PosSetMasuCheck(int masuId)
{
    int masuType;
    u32 masuMAttr;
    int i;

    masuType = MBMasuTypeGet(masuId);
    masuMAttr = MBMasuFlagGet(masuId);
    if (masuType == 1 || masuType == 2) {
        if (MBCapsuleImageTypeGet(masuId) == 0 || MBCapsuleImageTypeGet(masuId) == 1) {
            for (i = 0; i < MBPlayerNum; i++) {
                if (masuId == GwPlayer[i].masuId) {
                    return FALSE;
                }
            }
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL PosSetMasuDispCheck(int masuId)
{
    return MBMasuDispCheck(masuId);
}

// Builds the forward and backward destination table for selection and range-count queries.
static void PosSetMasuListGet(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 backMax, s16 frontMax)
{
    s16 startId;

    memset(masuFlag, 0, sizeof(CAPSULE_POSSET_MASU) * 256);
    CapsuleSearchNextF = TRUE;
    PosSetMasuPath(masuFlag, masuId, backMax, -1);
    CapsuleSearchNextF = TRUE;
    PosSetMasuPathForward(masuFlag, masuId, frontMax, -1);
    startId = MBMasuMoveFlagFindPath(-1, 0x8000);
    if (startId != masuId) {
        PosSetMasuPathCheck(masuFlag, MBMasuTypeFindLink(startId, 0), -1);
    }
}

// Walks backward links while building the capsule destination table.
static void PosSetMasuPath(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 num, s16 prevId)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    s16 link[10];
    s16 linkNum;
    int i;

    linkNum = MBMasuPathNoLoopCheck(masuId, link);
    if (PosSetMasuCheck(masuId)) {
        masu->flag |= 1;
    } else {
        masu->flag |= 0x8000;
    }
    if (PosSetMasuDispCheck(masuId) && !CapsuleSearchNextF) {
        num--;
    }
    CapsuleSearchNextF = FALSE;
    if (num > 0) {
        for (i = 0; i < linkNum; i++) {
            if (prevId == link[i]) {
                continue;
            }
            if (MBCapsuleMasuMoveCheck(link[i])) {
                continue;
            }
            if (i == 0 && (MBMasuMoveFlagGet(masuId) & 0x4000)) {
                continue;
            }
            PosSetMasuLoopCheck(masuFlag, masuId, link[i], 1);
            PosSetMasuLoopCheck(masuFlag, link[i], masuId, 0);
            PosSetMasuPath(masuFlag, link[i], num, masuId);
        }
    }
}

// Walks forward links while building the capsule destination table.
static void PosSetMasuPathForward(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 num, s16 prevId)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    s16 link[10];
    s16 linkNum;
    s16 searchF;
    int count;
    int i;

    if (PosSetMasuCheck(masuId)) {
        masu->flag |= 1;
    } else {
        masu->flag |= 0x8000;
    }
    if (MBMasuDispCheck(masuId) && MBCapsuleMasuMoveCheck(masuId)) {
        num = 0;
    }
    if (PosSetMasuDispCheck(masuId) && !CapsuleSearchNextF) {
        num--;
    }
    searchF = CapsuleSearchNextF;
    CapsuleSearchNextF = FALSE;
    count = 0;
    if (num > 0) {
        linkNum = MBMasuLinkSrcGet(masuId, link);
        for (i = 0; i < linkNum; i++) {
            if (prevId == link[i]) {
                continue;
            }
            if (MBCapsuleMasuMoveCheck(link[i])) {
                continue;
            }
            MBMasuPathNoLoopCheck(link[i], capsulePosSetMasuTbl);
            if ((MBMasuMoveFlagGet(link[i]) & 0x4000) && capsulePosSetMasuTbl[0] == masuId) {
                continue;
            }
            PosSetMasuLoopCheck(masuFlag, masuId, link[i], 0);
            PosSetMasuLoopCheck(masuFlag, link[i], masuId, 1);
            PosSetMasuPathForward(masuFlag, link[i], num, masuId);
            count++;
        }
    }
    if (!searchF && count <= 0 && MBMasuTypeGet(masuId) == 0) {
        PosSetMasuPathCheck(masuFlag, masuId, masuId);
    }
}

// Trims marked type-zero connector routes during destination enumeration.
static void PosSetMasuPathCheck(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 prevId)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    s16 link[24];
    s16 linkNum;
    int i;

    if (masuId >= 1) {
        linkNum = MBMasuPathNoLoopCheck(masuId, link);
        if (masu->flag != 0) {
            if (MBMasuTypeGet(masuId) == 0 && PosSetMasuListCheck(masuFlag, masuId)) {
                masu->flag = 0;
            } else {
                return;
            }
            for (i = 0; i < linkNum; i++) {
                if (MBCapsuleMasuMoveCheck(link[i])) {
                    continue;
                }
                if (MBMasuTypeGet(link[i]) == 9) {
                    continue;
                }
                if (prevId == link[i]) {
                    continue;
                }
                PosSetMasuPathCheck(masuFlag, link[i], link[i]);
            }
        }
    }
}

// True when no space leading to this one is still marked.
static BOOL PosSetMasuListCheck(CAPSULE_POSSET_MASU *masuFlag, s16 masuId)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    s16 link[24];
    s16 linkNum;
    int i;

    linkNum = MBMasuLinkSrcGet(masuId, link);
    for (i = 0; i < linkNum; i++) {
        if (masuFlag[link[i]].flag != 0) {
            return FALSE;
        }
    }
    return TRUE;
}

// Records a link between two spaces in the forward or backward list once.
static void PosSetMasuLoopCheck(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 linkId, s16 mode)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    int i;

    if (mode > 0) {
        for (i = 0; i < masu->nextNum; i++) {
            if (masu->next[i] == linkId) {
                break;
            }
        }
        if (i >= masu->nextNum) {
            masu->next[masu->nextNum] = linkId;
            masu->nextNum++;
        }
    } else {
        for (i = 0; i < masu->prevNum; i++) {
            if (masu->prev[i] == linkId) {
                break;
            }
        }
        if (i >= masu->prevNum) {
            masu->prev[masu->prevNum] = linkId;
            masu->prevNum++;
        }
    }
}

static int PosSetMasuPathComSearchExec(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 targetId)
{
    int result;

    result = PosSetMasuPathComSearch(masuFlag, masuId, targetId, 32);
    if (result != -1) {
        return result;
    }
    result = PosSetMasuPathComSearchEnd(masuFlag, masuId, targetId, 32);
    if (result != -1) {
        return result;
    }
    return -1;
}

// Searches marked forward links for the computer player's destination; returns the first step or -1.
static int PosSetMasuPathComSearch(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 targetId, s16 depth)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    s16 i;
    s16 result;

    if (masuId == targetId) {
        return masuId;
    }
    if (--depth < 0) {
        return -1;
    }
    for (i = 0; masu->nextNum != 0; i++) {
        if ((result = PosSetMasuPathComSearch(masuFlag, masu->next[i], targetId, depth)) != -1) {
            return masu->next[i];
        }
    }
    return -1;
}

// Searches marked backward links when the forward search fails.
static int PosSetMasuPathComSearchEnd(CAPSULE_POSSET_MASU *masuFlag, s16 masuId, s16 targetId, s16 depth)
{
    CAPSULE_POSSET_MASU *masu = &masuFlag[masuId];
    s16 i;
    s16 result;

    if (masuId == targetId) {
        return masuId;
    }
    if (--depth < 0) {
        return -1;
    }
    for (i = 0; masu->prevNum != 0; i++) {
        if ((result = PosSetMasuPathComSearchEnd(masuFlag, masu->prev[i], targetId, depth)) != -1) {
            return masu->prev[i];
        }
    }
    return -1;
}


typedef struct CapsuleEraseWork_s {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int unusedModelId;
    /* 0x08 */ int capsuleNo;
    /* 0x0C */ int capObjId; /* Preview capsule model. */
    /* 0x10 */ int auxModelId;
    /* 0x14 */ int primaryWinId;
    /* 0x18 */ int secondaryWinId;
    /* 0x1C */ int unused1C;
} CAPSULE_ERASE_WORK;

extern OMOBJ *MBCapsuleExplodeEffCreate(void);
extern void MBCapsuleDustMultiAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot, int num);
extern int MBCapsuleExplodeEffAnimGet(OMOBJ *obj);
extern void MBCapsuleExplodeEffKill(OMOBJ *obj);
extern void MBCapsuleSelResultReset(int playerNo);

static int CapsuleEraseMain(CAPSULE_ERASE_WORK *work);
static void CapsuleEraseKill(CAPSULE_ERASE_WORK *work);

// Called by MBCapsuleUse to confirm and play a capsule discard.
static int CapsuleErase(int playerNo, int capsuleNo)
{
    CAPSULE_ERASE_WORK *work;
    int result;
    CAPSULE_ERASE_WORK *workData;

    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    workData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*work), 0x10000000);
    work = workData;
    memset(work, 0, sizeof(*work));
    work->playerNo = playerNo;
    work->unusedModelId = -1;
    work->capsuleNo = capsuleNo;
    result = CapsuleEraseMain(work);
    HuMemDirectFree(work);
    return result;
}

// Runs the discard confirmation and removal effect; cancellation restores the saved preview.
static int CapsuleEraseMain(CAPSULE_ERASE_WORK *work)
{
    HuVecF playerPos;
    HuVecF zeroPos;
    HuVecF rot;
    HuVecF pos;
    HuVecF *rotP;
    HuVecF *posP;
    int choice;
    OMOBJ *effObj;
    int mdlId;
    int result;
    int capsuleSlot;

    choice = -1;
    MBCapsuleSelFocusSet(work->playerNo, work->capsuleNo, &mdlId, &result);
    MBCapsuleSelResultReset(work->playerNo);
    work->capObjId = mdlId;
    MBModelLayerSet(work->capObjId, 4);
    MBModelAttrSet(work->capObjId, ((1 << 30) | (1 << 0)));
    work->auxModelId = -1;
    work->primaryWinId = -1;
    work->secondaryWinId = -1;
    MBModelDispSet(work->capObjId, TRUE);
    MBWinCreateChoice(1, DATANUM(0x1B, 0x28), -1, TRUE);
    MBTopWinInsertMesSet(MBCapsuleUseMesGet(work->capsuleNo), 0);
    if (GwPlayer[work->playerNo].comF) {
        ComEraseChoiceSet(-1);
    }
    MBTopWinWait();
    choice = MBTopWinChoiceGet();
    if (choice == 0) {
        MBAudFXPlay(0x342);
        MBModelDispSet(work->capObjId, FALSE);
        MBModelPosGet(work->capObjId, &playerPos);
        zeroPos.x = zeroPos.y = zeroPos.z = 0.0f;
        effObj = MBCapsuleExplodeEffCreate();
        rot = zeroPos;
        rotP = &rot;
        pos = playerPos;
        posP = &pos;
        MBCapsuleDustMultiAdd(effObj, posP, rotP, 32);
        while (MBCapsuleExplodeEffAnimGet(effObj) > 0) {
            HuPrcVSleep();
        }
        MBCapsuleExplodeEffKill(effObj);
        omVibrate(work->playerNo, 20, 4, 4);
        if (!CapsuleRemoveSkipF) {
            MBPlayerCapsuleUseSet(work->capsuleNo);
            capsuleSlot = MBPlayerCapsuleFind(work->playerNo, work->capsuleNo);
            if (capsuleSlot != -1) {
                MBPlayerCapsuleRemove(work->playerNo, capsuleSlot);
            }
        }
    } else {
        MBCapsuleSelResultSet(work->playerNo, mdlId, result);
        work->capObjId = -1;
    }
    if (work->primaryWinId != -1) {
        MBWinKill(work->primaryWinId);
    }
    work->primaryWinId = -1;
    if (work->secondaryWinId != -1) {
        MBWinKill(work->secondaryWinId);
    }
    work->secondaryWinId = -1;
    if (work->capObjId != -1) {
        MBCapsuleMdlKill(work->capObjId);
    }
    work->capObjId = -1;
    CapsuleEraseKill(work);
    if (choice == 0) {
        return TRUE;
    }
    return FALSE;
}

// Releases remaining preview models and optional windows after the discard prompt.
static void CapsuleEraseKill(CAPSULE_ERASE_WORK *work)
{
    if (work->capObjId != -1) {
        MBCapsuleMdlKill(work->capObjId);
    }
    work->capObjId = -1;
    if (work->auxModelId != -1) {
        MBModelKill(work->auxModelId);
    }
    work->auxModelId = -1;
    if (work->primaryWinId != -1) {
        MBWinKill(work->primaryWinId);
    }
    work->primaryWinId = -1;
    if (work->secondaryWinId != -1) {
        MBWinKill(work->secondaryWinId);
    }
    work->secondaryWinId = -1;
}

void MBCapsuleListInit(CAPSULE_LIST *list)
{
    int entryIndex;
    int entryCount;

    for (entryIndex = 0, entryCount = 0; entryIndex < CAPSULE_LIST_MAX; entryIndex++) {
        if (list[entryIndex].id == -1) {
            break;
        }
        if (MBCapsuleShopDisableFlagGet(list[entryIndex].id)) {
            capsuleList[entryCount] = list[entryIndex];
            entryCount++;
        }
    }
    capsuleList[entryCount].id = -1;
    if (!MBSaveNewF) {
        memset(capsuleNum, 0, sizeof(capsuleNum));
    }
}

typedef struct CapsuleListFile_s {
    s32 boardNo;
    s32 dataNo;
} CAPSULE_LIST_FILE;

// Capsule-event initialization loads the current board's distribution list and filters it.
// Existing-save setup also clears the two capsule counters.
static inline void *CapsuleListDataRead(int dataNo)
{
    return MBDataRead(dataNo, 2);
}

void MBCapsuleListRead(void)
{
    CAPSULE_LIST_FILE *file;
    CAPSULE_LIST *listBase;
    CAPSULE_LIST *list;
    int i;
    int num;

    if (GWPartyGet() != FALSE) {
        static CAPSULE_LIST_FILE capsuleListFile[] = {
            { 0, DATANUM(0xF, 0x59) },
            { 1, DATANUM(0xF, 0x5A) },
            { 2, DATANUM(0xF, 0x5B) },
            { 3, DATANUM(0xF, 0x5C) },
            { 4, DATANUM(0xF, 0x5D) },
            { 5, DATANUM(0xF, 0x5E) },
            { 9, DATANUM(0xF, 0x65) },
            { 10, DATANUM(0xF, 0x66) },
            { -1, -1 },
        };
        file = capsuleListFile;
    } else {
        static CAPSULE_LIST_FILE capsuleListFile[] = {
            { 0, DATANUM(0xF, 0x5F) },
            { 1, DATANUM(0xF, 0x60) },
            { 2, DATANUM(0xF, 0x61) },
            { 3, DATANUM(0xF, 0x62) },
            { 4, DATANUM(0xF, 0x63) },
            { 5, DATANUM(0xF, 0x64) },
            { 9, DATANUM(0xF, 0x65) },
            { 10, DATANUM(0xF, 0x66) },
            { -1, -1 },
        };
        file = capsuleListFile;
    }
    i = 0;
    for (; file->boardNo >= 0; i++, file++) {
        if (file->boardNo == GWBoardNoGet()) {
            break;
        }
    }
    list = CapsuleListDataRead(file->dataNo);
    listBase = list;
    i = 0;
    num = 0;
    for (; i < CAPSULE_LIST_MAX; i++, list++) {
        if (list->id == -1) {
            break;
        }
        if (MBCapsuleShopDisableFlagGet(list->id)) {
            capsuleList[num] = *list;
            num++;
        }
    }
    capsuleList[num].id = -1;
    HuMemDirectFree(listBase);
    if (!MBSaveNewF) {
        memset(capsuleNum, 0, sizeof(capsuleNum));
    }
}

// Copies active distribution entries for a caller and returns their count.
int MBCapsuleListCopy(CAPSULE_LIST *list)
{
    int i;

    for (i = 0; i < 35; i++) {
        if (capsuleList[i].id == -1) {
            break;
        }
        list[i] = capsuleList[i];
    }
    capsuleList[i].id = -1;
    return i;
}

// The capsule debug screen edits distribution entries and commits them on both triggers.
// A accepts a row edit, B restores it, and Y prints the edited list.
void MBCapsuleListDebug(void)
{
    static GXColor winColor = { 0, 0, 144, 192 };
    static int widthTbl[16] = { 128, 32, 32, 48, 32, 32, 32, 32, 32, 32, 32, 48, 32, 32, 32, 48 };
    CAPSULE_LIST *listBase;
    CAPSULE_LIST *list;
    CAPSULE_LIST listTemp;
    u8 debugDataA[15][8];
    u8 debugDataB[15][8];
    s16 total;
    int copyNum;
    int num;
    int mode;
    int row;
    int col;
    int directionY;
    int color;
    int prevColor;
    int directionX;
    CAPSULE_LIST *listData;
    int i;
    int j;
    int x;
    int y;
    s8 *value;

    listData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*listBase) * 36, 0x10000000);
    listBase = listData;
    list = listBase;
    memset(listBase, 0, sizeof(*listBase) * 36);
    i = 0;
    list = listBase;
    for (; i < 36; i++, list++) {
        list->id = -1;
    }
    {
        int num;

        for (num = 0; num < 35; num++) {
            if (capsuleList[num].id == -1) {
                break;
            }
            listBase[num] = capsuleList[num];
        }
        capsuleList[num].id = -1;
    }
    num = mode = 0;
    row = mode;
    col = row;
    memset(debugDataA, 0, sizeof(debugDataA));
    memset(debugDataB, 0, sizeof(debugDataB));

    do {
        printWin(4, 96, 630, 270, &winColor);
        x = 8;
        y = 100;
        color = -1;
        prevColor = color;
        i = 0;
        list = listBase;
        for (; i < 15; i++, list++) {
            value = (s8 *)list;
            x = 8;
            for (j = 0; j < 14; j++) {
                switch (mode) {
                    case 0:
                        if (row == i) {
                            color = 14;
                        } else {
                            color = 15;
                        }
                        break;

                    case 1:
                        if (row == i) {
                            if (col == j) {
                                color = 14;
                            } else {
                                color = 10;
                            }
                        } else {
                            color = 15;
                        }
                        break;
                }
                if (color != prevColor) {
                    fontcolor = color;
                }
                prevColor = color;
                if (j == 0) {
                    if (list->id != -1) {
                        print8((s16)x, (s16)y, 1.5f, "%s", MBCapsuleNameGet(list->id));
                    } else {
                        print8((s16)x, (s16)y, 1.5f, "NULL");
                    }
                } else {
                    print8((s16)x, (s16)y, 1.5f, "%02d", value[j]);
                }
                x += widthTbl[j];
            }
            y += 16;
        }
        x = 8;
        for (j = 0; j < 14; j++) {
            if (mode == 1 && j == col) {
                color = 14;
            } else {
                color = 13;
            }
            if (color != prevColor) {
                fontcolor = color;
            }
            prevColor = color;
            total = 0;
            i = 0;
            list = listBase;
            for (; i < 15; i++, list++) {
                if (list->id != -1) {
                    value = (s8 *)list;
                    total += value[j];
                }
            }
            if (j >= 4) {
                if (total < 100) {
                    print8((s16)x, (s16)y, 1.5f, "%02d", total);
                } else {
                    print8((s16)(x - 8), (s16)y, 1.5f, "%02d", total);
                }
            }
            x += widthTbl[j];
        }
        directionY = 0;
        directionX = directionY;
        if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            directionX = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            directionX = -1;
        }
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            directionY = -1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            directionY = 1;
        }
        switch (mode) {
            case 0:
                if (directionY > 0) {
                    row++;
                } else if (directionY < 0) {
                    row--;
                }
                if (row >= 15) {
                    row = 0;
                } else if (row < 0) {
                    row = 14;
                }
                break;

            case 1:
                if (directionX > 0) {
                    col++;
                } else if (directionX < 0) {
                    col--;
                }
                if (col >= 14) {
                    col = 0;
                } else if (col < 0) {
                    col = 13;
                }
                value = (s8 *)&listBase[row];
                if (directionY > 0) {
                    value[col]--;
                } else if (directionY < 0) {
                    value[col]++;
                }
                if (col == 0) {
                    if (directionY < 0) {
                        while (!MBCapsuleValidCheck(value[col]) && value[col] < 35) {
                            value[col]++;
                        }
                    } else if (directionY > 0) {
                        while (!MBCapsuleValidCheck(value[col]) && value[col] > -1) {
                            value[col]--;
                        }
                    }
                    if (value[col] > 35) {
                        value[col] = 35;
                    } else if (value[col] < -1) {
                        value[col] = -1;
                    }
                } else {
                    if (value[col] > 99) {
                        value[col] = 99;
                    } else if (value[col] < 0) {
                        value[col] = 0;
                    }
                }
                break;
        }
        switch (mode) {
            case 0:
                if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    memcpy(&listTemp, &listBase[row], sizeof(listTemp));
                    mode++;
                }
                break;

            case 1:
                if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    mode = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    memcpy(&listBase[row], &listTemp, sizeof(listTemp));
                    mode = 0;
                }
                break;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_Y) {
            OSReport("static CAPSULE_LIST capsuleList[] = { \n");
            i = 0;
            list = listBase;
            for (; i < 15; i++, list++) {
                if (list->id != -1) {
                    value = (s8 *)list;
                    OSReport("  { %s, ", MBCapsuleNameGet(list->id));
                    OSReport("{%d,%d,%d}, ", value[1], value[2], value[3]);
                    OSReport("{%d,%d,%d,%d,%d,%d,%d,%d}, ", value[4], value[5], value[6], value[7], value[8],
                        value[9], value[10], value[11]);
                    OSReport("{%d,%d} }, \n", value[12], value[13]);
                }
            }
            OSReport("\t{ CAPSULE_NULL, ");
            OSReport("{%d,%d,%d}, ", 0, 0, 0);
            OSReport("{%d,%d,%d,%d,%d,%d,%d,%d}, ", 0, 0, 0, 0, 0, 0, 0, 0);
            OSReport("{%d,%d} }, \n", 0, 0);
            OSReport("};\n");
        }
        HuPrcVSleep();
    } while (!(HuPadBtn[0] & PAD_TRIGGER_R) || !(HuPadBtn[0] & PAD_TRIGGER_L));

    {
        i = 0;
        copyNum = 0;
        list = listBase;
        for (; i < 36; i++, list++) {
            if (list->id != -1) {
                capsuleList[copyNum] = *list;
                copyNum++;
            }
        }
        capsuleList[copyNum].id = -1;
    }
    HuMemDirectFree(listBase);
}

// Counts one use (mode 0) or one other event (mode 1) for a capsule type.
void MBCapsuleNumInc(int capsuleNo, int mode)
{
    capsuleNum[capsuleNo][mode]++;
}

// The capsule debug counter screen shows each entry's two counts and their sum.
// It waits for both controller-zero triggers before returning.
void MBCapsuleNumDebug(void)
{
    static GXColor winColor = { 0, 0, 144, 192 };
    static int widthTbl[16] = { 108, 32, 32, 48, 32, 32, 32, 32, 32, 32, 32, 48, 32, 32, 32, 48 };
    CAPSULE_LIST *list;
    float x;
    float y;
    int color;
    int i;
    int prevColor;
    int j;

    do {
        printWin(4, 96, 630, 270, &winColor);
        x = 8.0f;
        y = 100.0f;
        prevColor = -1;
        color = prevColor;
        i = 0;
        list = capsuleList;
        for (; i < 15; i++, list++) {
            x = 80.0f;
            for (j = 0; j < 4; j++) {
                if (color != prevColor) {
                    fontcolor = color;
                }
                prevColor = color;
                if (j == 0) {
                    if (list->id != -1) {
                        print8(x, y, 1.5f, "%s", MBCapsuleNameGet(list->id));
                    } else {
                        print8(x, y, 1.5f, "NULL");
                    }
                } else if (j == 3) {
                    print8(x, y, 1.5f, "%02d", capsuleNum[list->id][0] + capsuleNum[list->id][1]);
                } else {
                    print8(x, y, 1.5f, "%02d", capsuleNum[list->id][j - 1]);
                }
                x += widthTbl[j];
            }
            y += 16.0f;
        }
        HuPrcVSleep();
    } while (!(HuPadBtn[0] & PAD_TRIGGER_R) || !(HuPadBtn[0] & PAD_TRIGGER_L));
}

s16 MBCapsuleValueMasuIdGet(s16 value)
{
    return value & CAPSULE_VALUE_TYPE_MASK;
}

s16 MBCapsuleMasuIdGet(s16 masuId)
{
    return MBCapsuleValueMasuIdGet(MBMasuCapsuleGet(masuId));
}

s16 MBCapsuleValuePlayerIdGet(s16 value)
{
    return (value >> CAPSULE_VALUE_PLAYER_SHIFT) & CAPSULE_VALUE_TYPE_MASK;
}

s16 MBCapsuleMasuPlayerGet2(s16 masuId)
{
    return MBMasuCapsuleGet(masuId) >> 8;
}

// Owner bits are ORed into the existing value, so this does not clear an earlier owner.
void MBCapsuleMasuPlayerSet(s16 masuId, s16 playerNo)
{
    s16 capsuleValue = (s16)MBMasuCapsuleGet(masuId);

    capsuleValue |= (playerNo & CAPSULE_VALUE_TYPE_MASK) << CAPSULE_VALUE_PLAYER_SHIFT;
    MBMasuCapsuleSet(masuId, capsuleValue);
}

void MBCapsuleMasuParamSet(s16 masuId, s16 capsuleNo, s16 playerNo)
{
    MBMasuCapsuleSet(masuId, capsuleNo);
    MBCapsuleMasuPlayerSet(masuId, playerNo);
}

s16 MBCapsuleMasuPlayerGet(s16 masuId)
{
    return MBMasuCapsuleGet(masuId) >> 8;
}

// Returns the owning player's group (-1 for an empty or invalid owner).
s16 MBCapsuleMasuPlayerNoGet(s16 masuId)
{
    s16 playerNo = MBMasuCapsuleGet(masuId) >> 8;
    int no = playerNo;
    int grp;

    if (no < 0 || no >= MBPlayerNum) {
        return -1;
    }
    grp = GwPlayer[no].grp;
    return grp;
}

s16 MBCapsuleUseModeGet(s16 capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].useMode;
}

// Capsule rule callers test whether the type uses trap placement mode.
BOOL MBCapsuleTrapCheck(s16 capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    if (MBCapsuleUseModeGet(capsuleNo) == 2) {
        return TRUE;
    }
    return FALSE;
}

// The capsule shop reads a rank price, falling back to the base cost.
int MBCapsuleShopPriceGet(s16 capsuleNo, s16 playerNo)
{
    int cost;
    int i;
    int costNo;

    cost = -1;
    switch (GwPlayer[playerNo].level) {
        case 0:
            costNo = 0;
            break;
        case 1:
            costNo = 1;
            break;
        default:
            costNo = 2;
            break;
    }
    for (i = 0; i < 35; i++) {
        if (capsuleList[i].id == -1) {
            break;
        }
        if (capsuleNo == capsuleList[i].id) {
            if (capsuleList[i].cost[costNo] > 0) {
                cost = capsuleList[i].cost[costNo];
            }
            break;
        }
    }
    if (cost > 0) {
        return cost;
    }
    return MBCapsuleShopPriceMinGet(capsuleNo);
}

// Sale-price callers select the player's rank price, falling back to the base capsule cost.
int MBCapsuleSellPriceGet(s16 capsuleNo, s16 playerNo)
{
    int cost;
    int costNo;
    int i;

    cost = -1;
    switch (GwPlayer[playerNo].level) {
        case 0:
            costNo = 2;
            break;
        case 1:
            costNo = 1;
            break;
        default:
            costNo = 0;
            break;
    }
    for (i = 0; i < 35; i++) {
        if (capsuleList[i].id == -1) {
            break;
        }
        if (capsuleNo == capsuleList[i].id) {
            if (capsuleList[i].cost[costNo] > 0) {
                cost = capsuleList[i].cost[costNo];
            }
            break;
        }
    }
    if (cost > 0) {
        return cost;
    }
    return MBCapsuleShopPriceMinGet(capsuleNo);
}

int MBCapsuleShopPriceMinGet(s16 capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].cost;
}

BOOL MBCapsuleShopDisableFlagGet(s16 capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].listFlag;
}

// Placement accepts an unoccupied blue/red space with no displayed trap.
BOOL MBCapsuleMasuNewCheck(int masuId)
{
    BOOL result;
    int masuType;
    u32 masuFlag;
    int i;

    masuType = MBMasuTypeGet(masuId);
    masuFlag = MBMasuFlagGet(masuId);
    if (masuType != 1 && masuType != 2) {
        goto result_false;
    }
    if (MBCapsuleImageTypeGet(masuId) != 0 && MBCapsuleImageTypeGet(masuId) != 1) {
        goto result_false;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == GwPlayer[i].masuId) {
            result = FALSE;
            goto done;
        }
    }
    result = TRUE;
    goto done;

result_false:
    result = FALSE;
done:
    return result;
}

void MBCapsuleSelectComGetHookSet(u32 (*hook)(int playerNo))
{
    CapsuleSelectComGetHook = hook;
}


extern s32 MBPlayerStarGet(s32 playerNo);
extern s32 MBPlayerGrpPlayerGet(s32 grp);
extern u16 MBBranchMoveFlagGet(void);
extern u32 MBBranchFlagGet(void);
static BOOL CapsuleComPathCheck(int playerNo, int max, int mode);

// Weights how much a computer player wants to use a capsule in the given mode.
// Mode 0 is the use weight, 1 divides the base weight by owned copies, 2 is the discard weight.
static inline int CapsuleLast5EffectGet(void)
{
    return GwSystem.last5Effect;
}

int MBCapsuleSelectComResultGet(int capsuleNo, int playerNo, int mode)
{
    int chance;
    s8 code;
    int i;
    CAPSULE_COM_CHANCE *data;
    int step;
    int rank;
    int step2;
    int num;
    int turnLimit;

    data = CapsuleComSelData;
    if (mode == 0) {
        capsuleSearchBackF[playerNo] = FALSE;
    }
    i = 0;
    while (data->capsuleNo != -1) {
        if (data->capsuleNo == capsuleNo) {
            break;
        }
        i++;
        data++;
    }
    if (data->capsuleNo < 0) {
        return 0;
    }
    rank = GwPlayer[playerNo].charNo;
    if (rank > 11) {
        rank = 11;
    }
    chance = data->rank[rank].chance;
    code = data->rank[rank].code;
    step = MBMasuTypeSearch(GwPlayer[playerNo].masuId, 7);
    switch (capsuleNo) {
        case 1:
            if (code == '*' && CapsuleComPathCheck(playerNo, 15, 0)) {
                chance = 0;
            }
            break;
        case 2:
            step2 = MBMasuTypeSearch(GwPlayer[playerNo].masuId, 3);
            if (step2 >= 1 && step2 <= 10) {
                if (code == 'a') {
                    chance = 80;
                } else if (code == 'b') {
                    chance = 50;
                }
            }
            break;
        case 3:
            if (code == '*' && CapsuleComPathCheck(playerNo, 10, 1)) {
                chance = 80;
            }
            break;
        case 4:
            if (CapsuleLast5EffectGet() == 4) {
                turnLimit = 10;
            } else {
                turnLimit = 20;
            }
            if (GWPartyGet() == FALSE && GWBoardNoGet() == 5 && MBPlayerStarGet(playerNo) >= 1) {
                chance = 0;
                break;
            }
            if (MBPlayerCoinGet(playerNo) < turnLimit) {
                chance = 0;
                break;
            }
            if (code == 'a') {
                if (GwSystem.turnNo >= GwSystem.turnMax - 5) {
                    chance = 80;
                }
            } else if (code == 'b') {
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    step2 = MBMasuTypeSearch(GwPlayer[MBPlayerGrpPlayerGet(i)].masuId, 7);
                    if (step2 >= 1 && step2 <= 5) {
                        chance = 80;
                    }
                }
            }
            break;
        case 5:
            if (code == '*' && CapsuleSelectComGetHook != NULL && (CapsuleSelectComGetHook(playerNo) & 1)) {
                chance = 80;
            }
            break;
        case 7:
            if (code == '*' && CapsuleSelectComGetHook != NULL && (CapsuleSelectComGetHook(playerNo) & 0x10)) {
                chance = 80;
            }
            break;
        case 6:
            if (MBPlayerStarGet(playerNo) <= 0) {
                chance = 0;
                break;
            }
            if (code == '*' && CapsuleSelectComGetHook != NULL && (CapsuleSelectComGetHook(playerNo) & 8)) {
                chance = 100;
            }
            break;
        case 13:
            if (code == '*' && GwSystem.turnNo >= 10) {
                chance = 50;
            }
            break;
        case 14:
            if (code == '*') {
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    if (MBPlayerCapsuleNumGet(MBPlayerGrpPlayerGet(i)) > 0) {
                        chance = 80;
                    }
                }
            }
            break;
        case 17:
            if (code == '*') {
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    if (MBPlayerStarGet(MBPlayerGrpPlayerGet(i)) > 0) {
                        chance = 80;
                    }
                }
            }
            break;
        case 22:
            if (code == '*' && step >= 1 && step <= 5) {
                chance = 80;
                capsuleSearchBackF[playerNo] = TRUE;
            }
            break;
        case 23:
            if (code == '*' && step >= 1 && step <= 5) {
                chance = 80;
                capsuleSearchBackF[playerNo] = TRUE;
            }
            break;
        case 24:
            if (code == '*' && step >= 1 && step <= 5) {
                chance = 80;
                capsuleSearchBackF[playerNo] = TRUE;
            }
            break;
        case 25:
            if (code == '*' && CapsuleSelectComGetHook != NULL) {
                if (code == 'a') {
                    if (CapsuleSelectComGetHook(playerNo) & 2) {
                        chance = 80;
                    }
                } else if (code == 'b') {
                    if (CapsuleSelectComGetHook(playerNo) & 4) {
                        chance = 0;
                    }
                }
            }
            break;
        case 30:
            if (code == '*' && CapsuleComPathCheck(playerNo, 10, 3)) {
                chance = 100;
            }
            break;
        case 31:
            if (code == '*' && CapsuleComPathCheck(playerNo, 10, 1)) {
                chance = 80;
            }
            break;
        case 32:
            if (code == '*' && CapsuleComPathCheck(playerNo, 10, 2)) {
                chance = 80;
            }
            break;
        case 34:
            if (code == '*' && CapsuleComPathCheck(playerNo, 20, 1)) {
                chance = 80;
            }
            break;
        case 35:
            if (code == '*' && step >= 20) {
                chance = 80;
            }
            break;
    }
    switch (mode) {
        case 0:
            return chance;
        case 1:
            for (i = 0, num = 0; i < MBPlayerCapsuleMaxGet(); i++) {
                if (capsuleNo == (s8)MBPlayerCapsuleGet(playerNo, i)) {
                    num++;
                }
            }
            return data->rank[rank].chance / (num + 1);
        case 2:
            return 100 - chance;
        default:
            return 0;
    }
}

// Computer weights search reachable forward routes within a displayed-space budget.
// Modes seek another team's capsule 23, any capsule of another team, a capsule space, or another team's player.

static BOOL CapsuleComPathCheck(int playerNo, int max, int mode)
{
    s16 masuStack[32];
    s16 maxStack[32];
    s8 visited[256];
    int maxWork;
    int masuId;
    int nextMasu;
    int startMasu;
    s16 stackNum;
    int linkNum;
    int i;
    BOOL endF;
    int owner;
    int type;
    BOOL result;

    masuId = startMasu = GwPlayer[playerNo].masuId;
    maxWork = max;
    result = FALSE;
    endF = FALSE;
    stackNum = 0;
    memset(visited, 0, sizeof(visited));
    do {
loopTop:
        visited[masuId] = TRUE;
        if (masuId != startMasu
            && ((MBMasuMoveFlagGet(masuId) & MBBranchMoveFlagGet()) || (MBMasuFlagGet(masuId) & MBBranchFlagGet()))) {
            maxWork = 0;
        } else {
            if (MBMasuDispCheck(masuId)) {
                maxWork--;
            }
            if (startMasu != masuId) {
                switch (mode) {
                    case 0:
                        owner = MBCapsuleMasuPlayerGet2(masuId);
                        type = MBCapsuleValueMasuIdGet(MBMasuCapsuleGet(masuId));
                        if (MBCapsuleImageTypeGet(masuId) == 2 && type == 23 && owner >= 0 && owner < MBPlayerNum
                            && CapsulePlayerGrpGet(playerNo) != CapsulePlayerGrpGet(owner)) {
                            return TRUE;
                        }
                        break;
                    case 1:
                        owner = MBCapsuleMasuPlayerGet2(masuId);
                        type = MBCapsuleValueMasuIdGet(MBMasuCapsuleGet(masuId));
                        if (MBCapsuleImageTypeGet(masuId) == 2 && owner >= 0 && owner < MBPlayerNum
                            && CapsulePlayerGrpGet(playerNo) != CapsulePlayerGrpGet(owner)) {
                            return TRUE;
                        }
                        break;
                    case 2:
                        owner = MBCapsuleMasuPlayerGet2(masuId);
                        type = MBCapsuleValueMasuIdGet(MBMasuCapsuleGet(masuId));
                        if ((MBCapsuleImageTypeGet(masuId) == 2 || MBCapsuleImageTypeGet(masuId) == 1) && owner >= 0
                            && owner < MBPlayerNum && CapsulePlayerGrpGet(playerNo) != CapsulePlayerGrpGet(owner)) {
                            return TRUE;
                        }
                        break;
                    case 3:
                        for (i = 0; i < MBPlayerNum; i++) {
                            if (CapsulePlayerGrpGet(i) != CapsulePlayerGrpGet(playerNo) && masuId == GwPlayer[i].masuId) {
                                break;
                            }
                        }
                        if (i < MBPlayerNum) {
                            return TRUE;
                        }
                        break;
                }
            }
            if (MBMasuLinkNumGet(masuId) <= 0 || maxWork <= 0) {
                maxWork = 0;
            } else {
                linkNum = MBMasuLinkNumGet(masuId);
                for (i = 0; i < linkNum; i++) {
                    nextMasu = MBMasuLinkGet(masuId, i);
                    if (!visited[nextMasu]) {
                        if (i < MBMasuLinkNumGet(masuId) - 1) {
                            masuStack[stackNum] = masuId;
                            maxStack[stackNum] = maxWork;
                            stackNum++;
                        }
                        masuId = nextMasu;
                        break;
                    }
                }
                if (i >= linkNum) {
                    maxWork = 0;
                }
                if (MBMasuLinkNumGet(masuId) <= 0) {
                    visited[masuId] = TRUE;
                }
                if (maxWork > 0) {
                    goto loopTop;
                }
            }
        }
        if (stackNum <= 0) {
            endF = TRUE;
        } else {
            stackNum--;
            masuId = masuStack[stackNum];
            maxWork = maxStack[stackNum];
        }
    } while (!endF);
    return FALSE;
}

typedef struct CapsuleComChoiceBack_s {
    /* 0x00 */ int index; /* Position in the caller's capsule inventory list. */
    /* 0x04 */ int capsuleNo; /* Capsule type at that position. */
    /* 0x08 */ int chance; /* Adjusted computer use weight. */
    /* 0x0C */ BOOL back; /* TRUE when this choice favors a backward destination. */
} CAPSULE_COM_CHOICE_BACK;

// Capsule selection chooses a computer player's inventory index by adjusted use weights.
// It can decline a choice, follows tutorial control, and remembers a backward throw choice.
int MBCapsuleSelectComGet(int playerNo, int *capsuleTbl, int capsuleNum)
{
    CAPSULE_COM_CHOICE_BACK temp;
    CAPSULE_COM_CHOICE_BACK choice[10];
    CAPSULE_COM_CHOICE_BACK *choiceP;
    float random;
    int chance;
    int i;
    int j;

    if (_CheckFlag(0x1000F)) {
        i = MBTutorialCall(0x10);
        return i;
    }
    if (capsulePosSetFlag[playerNo]) {
        capsulePosSetFlag[playerNo] = 0;
        return -1;
    }
    if (capsuleNum <= 0) {
        return -1;
    }
    if (GwSystem.turnNo >= GwSystem.turnMax && MBPlayerCoinGet(playerNo) >= 20) {
        for (i = 0; i < capsuleNum; i++) {
            if (capsuleTbl[i] == 4) {
                break;
            }
        }
        if (i < capsuleNum) {
            return i;
        }
    }
    if (MBPlayerCapsuleNumGet(playerNo) < MBPlayerCapsuleMaxGet() && (100.0f * MBCapsuleEffRandF()) < 30.0f) {
        return -1;
    }
    i = 0;
    choiceP = choice;
    for (; i < capsuleNum; i++, choiceP++) {
        choiceP->index = i;
        choiceP->capsuleNo = capsuleTbl[i];
        choiceP->chance = MBCapsuleSelectComResultGet(choiceP->capsuleNo, playerNo, 0);
        if (capsuleSearchBackF[playerNo]) {
            choiceP->back = TRUE;
        } else {
            choiceP->back = FALSE;
        }
        if (MBPlayerStatusEffGet(playerNo) != 0 && MBCapsuleUseModeGet(choiceP->capsuleNo) == 0) {
            choiceP->chance = 0;
        }
        if ((MBCapsuleUseModeGet(choiceP->capsuleNo) == 1 || MBCapsuleUseModeGet(choiceP->capsuleNo) == 2)
            && MBCapsuleValidMasuNumGet(GwPlayer[playerNo].masuId) <= 0) {
            choiceP->chance = 0;
        }
    }
    for (i = 0; i < capsuleNum; i++) {
        for (j = i + 1; j < capsuleNum; j++) {
            if (choice[i].chance < choice[j].chance) {
                temp = choice[i];
                choice[i] = choice[j];
                choice[j] = temp;
            }
        }
    }
    j = capsuleNum;
    capsuleNum = 0;
    chance = 0;
    for (i = 0; i < j; i++) {
        if (choice[i].chance > 0) {
            chance += choice[i].chance;
            capsuleNum++;
        }
    }
    if (capsuleNum <= 0) {
        return -1;
    }
    random = (float)chance * MBCapsuleEffRandF();
    i = 0;
    choiceP = choice;
    for (; i < capsuleNum; i++, choiceP++) {
        random -= choiceP->chance;
        if (random <= 0.0f) {
            break;
        }
    }
    if (i >= capsuleNum) {
        return -1;
    }
    if (choiceP->chance <= 0) {
        return -1;
    }
    if (choiceP->back) {
        capsuleSearchBackF[playerNo] = TRUE;
    } else {
        capsuleSearchBackF[playerNo] = FALSE;
    }
    return choiceP->index;
}

typedef struct CapsuleComChoice_s {
    /* 0x00 */ int index; /* Inventory slot this choice came from. */
    /* 0x04 */ int capsuleNo; /* Capsule type in that slot. */
    /* 0x08 */ int chance; /* Weight used to rank this choice. */
} CAPSULE_COM_CHOICE;

int MBCapsuleSelectComResultGet(int capsuleNo, int playerNo, int mode);

// The discard selection chooses the inventory index with the greatest discard weight.
int MBCapsuleRemoveComGet(int playerNo, int *capsuleTbl, int capsuleNum)
{
    CAPSULE_COM_CHOICE temp;
    CAPSULE_COM_CHOICE choice[10];
    CAPSULE_COM_CHOICE *choiceP;
    int i;
    int j;

    if (capsuleNum <= 0) {
        return -1;
    }
    i = 0;
    choiceP = choice;
    for (; i < capsuleNum; i++, choiceP++) {
        choiceP->index = i;
        choiceP->capsuleNo = capsuleTbl[i];
        choiceP->chance = MBCapsuleSelectComResultGet(choiceP->capsuleNo, playerNo, 2);
    }
    for (i = 0; i < capsuleNum; i++) {
        for (j = i + 1; j < capsuleNum; j++) {
            if (choice[i].chance < choice[j].chance) {
                temp = choice[i];
                choice[i] = choice[j];
                choice[j] = temp;
            }
        }
    }
    return choice[0].index;
}

// The shop selection chooses the inventory index with the greatest base weight.
int MBCapsuleShopComGet(int playerNo, int *capsuleTbl, int capsuleNum)
{
    CAPSULE_COM_CHOICE temp;
    CAPSULE_COM_CHOICE choice[10];
    CAPSULE_COM_CHOICE *choiceP;
    int i;
    int j;

    if (capsuleNum <= 0) {
        return -1;
    }
    i = 0;
    choiceP = choice;
    for (; i < capsuleNum; i++, choiceP++) {
        choiceP->index = i;
        choiceP->capsuleNo = capsuleTbl[i];
        choiceP->chance = MBCapsuleSelectComResultGet(choiceP->capsuleNo, playerNo, 1);
    }
    for (i = 0; i < capsuleNum; i++) {
        for (j = i + 1; j < capsuleNum; j++) {
            if (choice[i].chance < choice[j].chance) {
                temp = choice[i];
                choice[i] = choice[j];
                choice[j] = temp;
            }
        }
    }
    return choice[0].index;
}

// Board event callers fill blue/red spaces with throw capsules and selected or random owners.
// A negative type picks randomly; checkF zero preserves spaces that already hold a capsule.
void MBCapsuleThrowAdd(int capsuleNo, int playerNo, int checkF)
{
    static int capsuleTbl[4] = { 10, 11, 13, 15 };
    int masuId;
    int masuType;
    int value;
    int owner;

    for (masuId = 1; masuId < MBMasuNumGet(); masuId++) {
        masuType = MBMasuTypeGet(masuId);
        if (checkF == 0 && MBMasuCapsuleGet(masuId) != -1) {
            continue;
        }
        if (masuType != 1 && masuType != 2) {
            continue;
        }
        if (capsuleNo >= 0) {
            value = capsuleTbl[(capsuleNo - 10) % 4];
        } else {
            value = capsuleTbl[MBRandMod(4)];
        }
        if (playerNo >= 0) {
            owner = playerNo;
        } else {
            owner = MBRandMod(MBPlayerNum);
        }
        MBCapsuleMasuSet(masuId, value, owner);
    }
}

// Board event callers fill blue/red spaces with traps and selected or random owners.
void MBCapsuleTrapAdd(int capsuleNo, int playerNo, int checkF)
{
    static int capsuleTbl[4] = { 20, 21, 22, 23 };
    int masuId;
    int masuType;
    int value;
    int owner;

    for (masuId = 1; masuId < MBMasuNumGet(); masuId++) {
        masuType = MBMasuTypeGet(masuId);
        if (checkF == 0 && MBMasuCapsuleGet(masuId) != -1) {
            continue;
        }
        if (masuType != 1 && masuType != 2) {
            continue;
        }
        if (capsuleNo >= 0) {
            value = capsuleTbl[(capsuleNo - 20) % 4];
        } else {
            value = capsuleTbl[MBRandMod(4)];
        }
        if (playerNo >= 0) {
            owner = playerNo;
        } else {
            owner = MBRandMod(MBPlayerNum);
        }
        MBCapsuleMasuSet(masuId, value, owner);
    }
}

// Placement writes the capsule type and owner into a space. The Hone type (0x28) forces owner 8.
void MBCapsuleMasuSet(int masuId, int capsuleNo, int playerNo)
{
    s16 value;

    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    switch (capsuleNo) {
        case 0x28:
            playerNo = 8;
            break;
    }
    MBMasuCapsuleSet(masuId, (s16)capsuleNo);
    value = MBMasuCapsuleGet(masuId);
    value |= ((s16)playerNo & CAPSULE_VALUE_TYPE_MASK) << CAPSULE_VALUE_PLAYER_SHIFT;
    MBMasuCapsuleSet(masuId, value);
}

// Dead remainder of the space-set code: masks the capsule value and discards it.
void fn_801EC328(int masuId, int capsuleNo)
{
    s16 value;

    value = (s16)capsuleNo & CAPSULE_VALUE_TYPE_MASK;
    capsuleNo = value;
}

int MBCapsuleMdlDataNumGet(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return MBBoardDataNumGet(CapsuleData[capsuleNo].file);
}

int MBCapsuleDescMesGet(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].descMes;
}

int MBCapsuleUseMesGet(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].useMes;
}

char *MBCapsuleNameGet(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].debugName;
}

int MBCapsuleMasuImageGet(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].masuPat;
}

int MBCapsuleColorGet(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    return CapsuleData[capsuleNo].color;
}

int MBCapsuleUseCostGet(void)
{
    return 0;
}

// Capsule rule callers test whether this type is used directly on the player.
BOOL MBCapsuleUseOffCheck(int capsuleNo)
{
    if (MBCapsuleUseModeGet(capsuleNo) == 0) {
        return TRUE;
    }
    return FALSE;
}

// Distribution and debug callers accept capsule types that have a model file assigned.
BOOL MBCapsuleValidCheck(int capsuleNo)
{
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    if (capsuleNo < 0 || capsuleNo >= CAPSULE_MAX) {
        return FALSE;
    }
    if (CapsuleData[capsuleNo].file == 0) {
        return FALSE;
    }
    return TRUE;
}

// Placement and board effects classify blue/red spaces as empty, a throw capsule, or a trap.
// Capsules on other space types are hidden from this classification.
s16 MBCapsuleImageTypeGet(s16 masuId)
{
    s16 capsuleNo;

    capsuleNo = MBMasuCapsuleGet(masuId);
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    if (capsuleNo == 0xFF) {
        return 0;
    }
    if (MBMasuTypeGet(masuId) != 1 && MBMasuTypeGet(masuId) != 2) {
        return 0;
    }
    if (MBCapsuleUseModeGet(capsuleNo) == 1) {
        return 1;
    }
    return 2;
}

int MBCapsuleValidMasuNumGet(int masuId)
{
    return MBCapsuleValidBackMasuNumGet(masuId) + MBCapsuleValidFrontMasuNumGet(masuId);
}

// Computer selection counts eligible capsule destinations within five spaces behind the player.
int MBCapsuleValidBackMasuNumGet(int masuId)
{
    s16 (*masuFlag)[35];
    s16 *masuFlagData;
    int i;
    int num;

    masuFlagData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(s16) * 35 * 256, 0x10000000);
    masuFlag = (s16 (*)[35])masuFlagData;
    memset(masuFlag, 0, sizeof(s16) * 35 * 256);
    CapsuleSearchNextF = TRUE;
    PosSetMasuPath((CAPSULE_POSSET_MASU *)masuFlag, masuId, 5, -1);
    for (i = 0, num = 0; i < 256; i++) {
        if (masuFlag[i][0] & 1) {
            num++;
        }
    }
    HuMemDirectFree(masuFlag);
    return num;
}

// Computer selection counts eligible capsule destinations within five spaces ahead.
int MBCapsuleValidFrontMasuNumGet(int masuId)
{
    s16 (*masuFlag)[35];
    s16 *masuFlagData;
    int i;
    int num;

    masuFlagData = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(s16) * 35 * 256, 0x10000000);
    masuFlag = (s16 (*)[35])masuFlagData;
    memset(masuFlag, 0, sizeof(s16) * 35 * 256);
    CapsuleSearchNextF = TRUE;
    PosSetMasuPathForward((CAPSULE_POSSET_MASU *)masuFlag, masuId, 5, -1);
    for (i = 0, num = 0; i < 256; i++) {
        if (masuFlag[i][0] & 1) {
            num++;
        }
    }
    HuMemDirectFree(masuFlag);
    return num;
}

// Capsule generation collects the valid types below 36 for its caller.
int MBCapsuleValidListGet(int *list)
{
    int i;
    int num;

    i = 0;
    num = 0;
    for (; i < 36; i++) {
        if (MBCapsuleValidCheck(i)) {
            list[num] = i;
            num++;
        }
    }
    return num;
}


// Landing on a capsule space selects a pickup using rank and the first or second game half.
// Each copy already carried by the player halves that capsule's selection weight.
// The Hone capsule (0x28) is withheld early and made rarer once many already sit on the board.
// Same as MBCapsuleValueMasuIdGet; kept separate so the hack below does not touch its other callers.
static inline s16 CapsuleHoneValueGet(s16 value)
{
    (void)value; // MATCH HACK
    return value & CAPSULE_VALUE_TYPE_MASK;
}

static inline CAPSULE_LIST *CapsuleListAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULE_LIST) * CAPSULE_LIST_MAX, 0x10000000);
}

int MBCapsuleNextGet(int playerNo)
{
    int partyF;
    int honeNum;
    int i;
    int weightNo;
    int listNo;
    CAPSULE_LIST *listWork;
    CAPSULE_LIST swappedEntry;
    int otherListNo;
    int count;
    int j;
    int capsuleNo;
    int total;
    CAPSULE_LIST *listBase;

    partyF = GwSystem.partyF;
    if (partyF) {
        if (GwSystem.turnNo <= GwSystem.turnMax / 2) {
            weightNo = GwPlayer[playerNo].level;
        } else {
            weightNo = GwPlayer[playerNo].level + 4;
        }
    } else {
        if (GwSystem.turnNo <= 7) {
            weightNo = GwPlayer[playerNo].level;
        } else {
            weightNo = GwPlayer[playerNo].level + 4;
        }
        if (weightNo == 2 || weightNo == 3) {
            weightNo = 2;
        }
        if (weightNo == 6 || weightNo >= 7) {
            weightNo = 5;
        }
    }
    for (i = 1, honeNum = 0; i < MBMasuNumGet(); i++) {
        if (CapsuleHoneValueGet(MBMasuCapsuleGet(i)) == 0x28) {
            honeNum++;
        }
    }
    listBase = CapsuleListAlloc();
    listWork = listBase;
    i = 0;
    count = 0;
    total = 0;
    for (; i < CAPSULE_LIST_MAX; i++) {
        if (capsuleList[i].id == -1) {
            break;
        }
        if (capsuleList[i].weight[weightNo] > 0) {
            *listWork = capsuleList[i];
            for (j = 0; j < MBPlayerCapsuleNumGet(playerNo); j++) {
                if (listWork->id == (s8)MBPlayerCapsuleGet(playerNo, j)) {
                    break;
                }
            }
            if (j < MBPlayerCapsuleNumGet(playerNo)) {
                listWork->weight[weightNo] /= 2;
            }
            if (GwSystem.turnNo <= 2 && listWork->id == 0x28) {
                listWork->weight[weightNo] = 0;
            } else if (honeNum >= 10 && listWork->id == 0x28) {
                listWork->weight[weightNo] = 0;
            } else if (honeNum >= 5 && listWork->id == 0x28) {
                listWork->weight[weightNo] /= 2;
            }
            if (listWork->weight[weightNo] > 0) {
                total += listWork->weight[weightNo];
                listWork++;
                count++;
            }
        }
    }
    if (count >= 2) {
        for (i = 0; i < 256; i++) {
            listNo = MBRandMod(count);
            otherListNo = MBRandMod(count);
            if (listNo != otherListNo) {
                swappedEntry = listBase[listNo];
                listBase[listNo] = listBase[otherListNo];
                listBase[otherListNo] = swappedEntry;
            }
        }
    } else {
        if (count == 1) {
            capsuleNo = listBase[0].id;
        } else {
            capsuleNo = -1;
        }
        goto cleanup;
    }
    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            if (listBase[i].weight[weightNo] > listBase[j].weight[weightNo]) {
                swappedEntry = listBase[i];
                listBase[i] = listBase[j];
                listBase[j] = swappedEntry;
            }
        }
    }
    capsuleNo = (int)((float)total * MBCapsuleEffRandF());
    for (i = 0; i < count; i++) {
        capsuleNo -= listBase[i].weight[weightNo];
        if (capsuleNo <= 0) {
            break;
        }
    }
    if (i < count) {
        capsuleNo = listBase[i].id;
    } else {
        capsuleNo = listBase[0].id;
    }
cleanup:
    HuMemDirectFree(listBase);
    if (MBCapsuleSpecialCheck(capsuleNo)) {
        capsuleNo = MBCapsuleCharSpecialGet(GwPlayer[playerNo].charNo);
    }
    return capsuleNo;
}

// Shop stock generation chooses a capsule while excluding the two preceding offers.
// Eligibility and final selection use shop weights; the total uses adjusted pickup weights.
static int CapsuleShopNextGet(int playerNo, int firstExcludedCapsule, int secondExcludedCapsule)
{
    int partyF;
    CAPSULE_LIST *listBase;
    CAPSULE_LIST *list;
    CAPSULE_LIST *listWork;
    CAPSULE_LIST swappedEntry;
    int rank;
    int capsuleNo;
    int count;
    int i;
    int j;
    int listNo;
    int otherListNo;
    int total;

    if (GwSystem.turnNo <= GwSystem.turnMax / 2) {
        rank = 0;
    } else {
        rank = 1;
    }
    partyF = GwSystem.partyF;
    if (!partyF) {
        rank = 0;
    }
    listBase = CapsuleListAlloc();
    listWork = listBase;
    i = 0;
    count = 0;
    total = 0;
    for (; i < CAPSULE_LIST_MAX; i++) {
        if (capsuleList[i].id == -1) {
            break;
        }
        if (capsuleList[i].id == firstExcludedCapsule || capsuleList[i].id == secondExcludedCapsule) {
            continue;
        }
        if (capsuleList[i].shopWeight[rank] <= 0) {
            continue;
        }
        *listWork = capsuleList[i];
        for (j = 0; j < MBPlayerCapsuleNumGet(playerNo); j++) {
            if (listWork->id == (s8)MBPlayerCapsuleGet(playerNo, j)) {
                listWork->shopWeight[rank] /= 2;
            }
        }
        total += listWork->shopWeight[rank];
        listWork++;
        count++;
    }
    if (count >= 2) {
        for (i = 0; i < 256; i++) {
            listNo = i % count;
            otherListNo = MBRandMod(count);
            if (listNo != otherListNo) {
                swappedEntry = listBase[listNo];
                listBase[listNo] = listBase[otherListNo];
                listBase[otherListNo] = swappedEntry;
            }
        }
    } else {
        if (count == 1) {
            capsuleNo = listBase[0].id;
        } else {
            capsuleNo = -1;
        }
        goto cleanup;
    }
    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            if (listBase[i].shopWeight[rank] < listBase[j].shopWeight[rank]) {
                swappedEntry = listBase[i];
                listBase[i] = listBase[j];
                listBase[j] = swappedEntry;
            }
        }
    }
    capsuleNo = (int)((float)total * MBCapsuleEffRandF());
    for (i = 0; i < count; i++) {
        capsuleNo -= listBase[i].shopWeight[rank];
        if (capsuleNo <= 0) {
            break;
        }
    }
    if (i < count) {
        capsuleNo = listBase[i].id;
    } else {
        capsuleNo = listBase[0].id;
    }
cleanup:
    HuMemDirectFree(listBase);
    return capsuleNo;
}

// A shop visit fills the caller's stock list with up to three distinct weighted offers.
int MBCapsuleShopListGet(int playerNo, CAPSULE_LIST *list)
{
    int capsuleNo[36];
    int i;
    int j;

    capsuleNo[0] = CapsuleShopNextGet(playerNo, -1, -1);
    capsuleNo[1] = CapsuleShopNextGet(playerNo, capsuleNo[0], -1);
    capsuleNo[2] = CapsuleShopNextGet(playerNo, capsuleNo[0], capsuleNo[1]);
    for (i = 0; i < 3; i++) {
        if (capsuleNo[i] == -1) {
            break;
        }
        for (j = 0; j < CAPSULE_LIST_MAX; j++) {
            if (capsuleList[j].id == -1) {
                break;
            }
            if (capsuleList[j].id == capsuleNo[i]) {
                if (MBCapsuleSpecialCheck(capsuleList[j].id)) {
                    capsuleList[j].id = MBCapsuleCharSpecialGet(GwPlayer[playerNo].charNo);
                }
                *list = capsuleList[j];
                list++;
                break;
            }
        }
        if (j >= CAPSULE_LIST_MAX) {
            break;
        }
    }
    return i;
}

// Last-five-turn capsule placement reads up to maxNum IDs from a shuffled capsule list.
// Output stops at an encountered -1 ID rather than at the number of copied entries.
int MBCapsuleShuffleListGet(int *capsuleListOut, int maxNum)
{
    CAPSULE_LIST *listBase;
    CAPSULE_LIST *list;
    int count;
    CAPSULE_LIST *listWork;
    CAPSULE_LIST swappedEntry;
    int i;
    int listNo;
    int otherListNo;
    int num;

    listBase = CapsuleListAlloc();
    listWork = listBase;
    memset(listBase, 0, sizeof(*listBase) * CAPSULE_LIST_MAX);
    i = 0;
    count = 0;
    for (; i < CAPSULE_LIST_MAX; i++, listWork++) {
        if (capsuleList[i].id == -1) {
            break;
        }
        *listWork = capsuleList[i];
        count++;
    }
    if (count >= 2) {
        for (i = 0; i < 256; i++) {
            listNo = MBRandMod(count);
            otherListNo = MBRandMod(count);
            if (listNo != otherListNo) {
                swappedEntry = listBase[listNo];
                listBase[listNo] = listBase[otherListNo];
                listBase[otherListNo] = swappedEntry;
            }
        }
    }
    i = 0;
    num = 0;
    for (; i < maxNum; i++) {
        if (listBase[i].id == -1) {
            break;
        }
        capsuleListOut[i] = listBase[i].id;
        num++;
    }
    HuMemDirectFree(listBase);
    return num;
}

// Capsule use and throwing effects roll bonus coins from the player's rank and use mode.
// A failed roll returns zero; lower-ranked players have larger chances and coin ranges.
// The two bonus-star boards (9 and 10) never give bonus coins.
int MBCapsuleBonusCoinGet(int playerNo, int capsuleNo)
{
    int rank;
    int bonus;

    rank = 0;
    bonus = 0;
    if (GWBoardNoGet() == 9 || GWBoardNoGet() == 10) {
        return 0;
    }
    switch (GwPlayer[playerNo].level) {
        case 0:
            rank = 0;
            break;
        case 1:
            rank = 1;
            break;
        case 2:
            rank = 2;
            break;
        case 3:
            rank = 3;
            break;
    }
    switch (MBCapsuleUseModeGet(capsuleNo)) {
        case 0:
            if ((100.0f * MBCapsuleEffRandF()) < (20.0f + (10 * rank))) {
                bonus = MBRandMod(rank / 2 + 2) + 1;
                if (bonus > 3) {
                    bonus = 3;
                }
            }
            break;

        case 1:
            if ((100.0f * MBCapsuleEffRandF()) < (40.0f + (10 * rank))) {
                bonus = MBRandMod(rank / 2 + 2) + 3;
                if (bonus > 5) {
                    bonus = 5;
                }
            }
            break;

        case 2:
            if ((100.0f * MBCapsuleEffRandF()) < (30.0f + (10 * rank))) {
                bonus = MBRandMod(rank / 2 + 2) + 2;
                if (bonus > 4) {
                    bonus = 4;
                }
            }
            break;
    }
    return bonus;
}

// Capsule selection and shop displays create a paused, instant-text description window.
// Packed owner bits are discarded, and the window is moved eight pixels above its default.
int MBCapsuleDescWinCreate(int capsuleNo)
{
    HuVec2f pos;
    int winId;

    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    winId = MBWinCreate(4, MBCapsuleDescMesGet(capsuleNo), -1);
    MBWinMesSpeedSet(winId, 0);
    MBWinPause(winId);
    MBWinPosGet(winId, &pos);
    pos.y -= 8.0f;
    MBWinPosSet(winId, (s16)pos.x, (s16)pos.y);
    return winId;
}

// Capsule types 30 to 35 are the character-specific special capsules.
BOOL MBCapsuleSpecialCheck(int capsuleNo)
{
    if (capsuleNo >= 30 && capsuleNo <= 35) {
        return TRUE;
    }
    return FALSE;
}


// Looks up the special capsule type tied to a character, or -1 if none.
int MBCapsuleCharSpecialGet(int charNo)
{
    static int capsuleCharTbl[13][2] = {
        { 0, 0x1E },
        { 1, 0x1E },
        { 2, 0x1F },
        { 3, 0x20 },
        { 4, 0x21 },
        { 5, 0x1F },
        { 6, 0x21 },
        { 7, 0x23 },
        { 8, 0x22 },
        { 9, 0x23 },
        { 10, 0x20 },
        { 11, 0x22 },
        { -1, -1 },
    };
    int (*tbl)[2] = capsuleCharTbl;
    int i;

    for (i = 0; tbl[0][0] != -1; i++, tbl++) {
        if (tbl[0][0] == charNo) {
            return tbl[0][1];
        }
    }
    return -1;
}


void MBCapsuleSpecialReplace(int playerNo)
{
    int list[6];
    int i;

    for (i = 0; i < MBPlayerCapsuleMaxGet(); i++) {
        list[i] = (s8)MBPlayerCapsuleGet(playerNo, 0);
        MBPlayerCapsuleRemove(playerNo, 0);
        if (MBCapsuleSpecialCheck(list[i])) {
            if (list[i] != MBCapsuleCharSpecialGet(GwPlayer[playerNo].charNo)) {
                list[i] = MBCapsuleCharSpecialGet(GwPlayer[playerNo].charNo);
            }
        }
    }
    for (i = 0; i < MBPlayerCapsuleMaxGet(); i++) {
        MBPlayerCapsuleAdd(playerNo, list[i]);
    }
}

static inline s16 CapsuleImageTypeInline(s16 masuId)
{
    s16 capsuleNo;

    capsuleNo = MBMasuCapsuleGet(masuId);
    capsuleNo = MBCapsuleValueMasuIdGet(capsuleNo);
    if (capsuleNo == 0xFF) {
        return 0;
    }
    if (MBMasuTypeGet(masuId) != 1 && MBMasuTypeGet(masuId) != 2) {
        return 0;
    }
    if (MBCapsuleUseModeGet(capsuleNo) == 1) {
        return 1;
    }
    return 2;
}

int MBCapsulePlace(int playerNo, int exceptMasu)
{
    return MBCapsulePlayerPlace(playerNo, exceptMasu, 0);
}

// Picks a random space to place a capsule on, skipping the excluded space and branch-move spaces.
// Empty blue/red spaces are preferred, then spaces without traps, then spaces the player already owns.
// With checkF set, spaces with a player standing on them are rejected.
int MBCapsulePlayerPlace(int playerNo, int exceptMasu, int checkF)
{
    s16 list[256];
    int i;
    int j;
    int num;
    int masuId;
    s16 idx;
    s16 other;
    s16 swap;

    num = 0;
    for (i = 1; i < MBMasuNumGet(); i++) {
        masuId = i;
        if (masuId == exceptMasu) {
            continue;
        }
        if (MBMasuFlagGet(masuId) & MBBranchMoveFlagGet()) {
            continue;
        }
        if (CapsuleImageTypeInline(masuId) == 1) {
            continue;
        }
        if (CapsuleImageTypeInline(masuId) == 2) {
            continue;
        }
        if (MBMasuTypeGet(masuId) == 1 || MBMasuTypeGet(masuId) == 2) {
            if (checkF) {
                for (j = 0; j < MBPlayerNum; j++) {
                    if (i == GwPlayer[j].masuId) {
                        break;
                    }
                }
                if (j < MBPlayerNum) {
                    continue;
                }
            }
            list[num] = masuId;
            num++;
        }
    }
    if (num <= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            masuId = i;
            if (masuId == exceptMasu) {
                continue;
            }
            if (MBMasuFlagGet(masuId) & MBBranchMoveFlagGet()) {
                continue;
            }
            if (CapsuleImageTypeInline(masuId) == 2) {
                continue;
            }
            if (MBMasuTypeGet(masuId) == 1 || MBMasuTypeGet(masuId) == 2) {
                if (checkF) {
                    for (j = 0; j < MBPlayerNum; j++) {
                        if (i == GwPlayer[j].masuId) {
                            break;
                        }
                    }
                    if (j < MBPlayerNum) {
                        continue;
                    }
                }
                list[num] = masuId;
                num++;
            }
        }
    }
    if (num <= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            masuId = i;
            if (masuId == exceptMasu) {
                continue;
            }
            if (MBMasuFlagGet(masuId) & MBBranchMoveFlagGet()) {
                continue;
            }
            if (playerNo >= 0) {
                if (CapsuleImageTypeInline(masuId) == 1 || CapsuleImageTypeInline(masuId) == 2) {
                    if (playerNo != MBCapsuleMasuPlayerGet2(masuId)) {
                        continue;
                    }
                }
            }
            if (MBMasuTypeGet(masuId) == 1 || MBMasuTypeGet(masuId) == 2) {
                if (checkF) {
                    for (j = 0; j < MBPlayerNum; j++) {
                        if (i == GwPlayer[j].masuId) {
                            break;
                        }
                    }
                    if (j < MBPlayerNum) {
                        continue;
                    }
                }
                list[num] = masuId;
                num++;
            }
        }
    }
    if (num <= 0) {
        for (i = 1; i < MBMasuNumGet(); i++) {
            masuId = i;
            if (masuId == exceptMasu) {
                continue;
            }
            if (MBMasuFlagGet(masuId) & MBBranchMoveFlagGet()) {
                continue;
            }
            if (MBMasuTypeGet(masuId) == 1 || MBMasuTypeGet(masuId) == 2) {
                list[num] = masuId;
                num++;
            }
        }
    }
    if (num <= 0) {
        return MBRandMod(MBMasuNumGet() - 1) + 1;
    }
    for (i = 0; i < num * 10; i++) {
        idx = i % num;
        other = MBRandMod(num);
        swap = list[idx];
        list[idx] = list[other];
        list[other] = swap;
    }
    return list[MBRandMod(num)];
}

BOOL MBCapsuleComCheck(int playerNo)
{
    BOOL comF;

    if (!GWTeamFGet()) {
        comF = GwPlayer[playerNo].comF;
    } else {
        comF = GwPlayer[playerNo].comF;
    }
    return comF;
}

// Board setup clears capsule model tracking and creates the hidden linked model source.
void MBCapsuleInit(void)
{
    int i;
    int j;
    CAPSULE_OBJ_COLOR *objColorData;
    int objId;
    s16 *borderObjData;
    s16 *borderId;

    objColorData = capsuleObj;
    memset(objColorData, 0, sizeof(capsuleObj));
    for (i = 0; i < 6; i++) {
        capsuleBorderMdl[i] = MB_MODEL_NONE;
    }
    CapsuleBorderMdl = borderObjData = HuMemDirectMallocNum(HEAP_SYSTEM, 768, 0x10000000);
    borderId = borderObjData;
    memset(CapsuleBorderMdl, 0, 768);
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 64; j++, borderId++) {
            *borderId = MB_MODEL_NONE;
        }
    }
    objId = MBModelCreate(DATANUM(0xF, 0x49), NULL, TRUE);
    MBModelDispSet(objId, FALSE);
}


/* Creates the item model for a capsule and attaches the shared border for its color group. */
int MBCapsuleMdlCreate(int capsuleNo, BOOL unused)
{
    int no;
    s16 value;
    int fileNo;
    int file;
    int modelId;

    no = capsuleNo;
    value = (s16)no & CAPSULE_VALUE_TYPE_MASK;
    no = value;
    fileNo = MBBoardDataNumGet(CapsuleData[no].file);
    file = fileNo;
    modelId = (s16)MBModelCreate(file, NULL, FALSE);
    MBCapsuleBorderCreate(modelId, capsuleNo);
    return modelId;
}
int MBCapsuleBorderCreate(int objId, int capsuleNo)
{
    static int borderFileTbl[6] = {
        DATANUM(0xF, 0x1D), DATANUM(0xF, 0x1E), DATANUM(0xF, 0x1F),
        DATANUM(0xF, 0x20), DATANUM(0xF, 0x21), DATANUM(0xF, 0x1D),
};
    HSF_DATA *hsf;
    HSF_OBJECT *object;
    HSF_OBJECT *objectP;
    char name[256];
    int i;
    int j;
    int groupNo;
    int modelId;
    s16 *borderId;

    modelId = MBModelIDGet(objId);
    hsf = Hu3DData[modelId].hsf;
    object = hsf->object;
    strcpy(name, MakeObjectName((s8 *)"center"));
    for (i = 0; i < hsf->objectNum; i++, object++) {
        objectP = object;
        if (objectP->constData && strcmp(name, objectP->name) == 0) {
            break;
        }
    }
    if (i >= hsf->objectNum) {
        return -1;
    }
    groupNo = MBCapsuleColorGet(capsuleNo);
    if (capsuleBorderMdl[groupNo] < 0 && borderFileTbl[groupNo] != 0) {
        capsuleBorderMdl[groupNo] = MBModelCreate(borderFileTbl[groupNo], NULL, TRUE);
    }
    if (capsuleBorderMdl[groupNo] >= 0) {
        MBModelHookSet(objId, "center", capsuleBorderMdl[groupNo]);
        borderId = &CapsuleBorderMdl[groupNo * 64];
        for (j = 0; j < 64; j++, borderId++) {
            if (*borderId == -1) {
                *borderId = objId;
                break;
            }
        }
    }
    return capsuleBorderMdl[groupNo];
}

// Releases an item model and its border reference.
void MBCapsuleMdlKill(int modelId)
{
    MBCapsuleBorderKill(modelId);
    MBModelKill(modelId);
}

// Item-model cleanup removes its border reference and releases borders with no remaining users.
void MBCapsuleBorderKill(int objId)
{
    s16 *borderId = CapsuleBorderMdl;
    int i;
    int j;

    for (i = 0; i < 6; i++) {
        for (j = 0; j < 64; j++, borderId++) {
            if (*borderId == objId) {
                *borderId = -1;
            }
        }
    }
    for (i = 0; i < 6; i++) {
        borderId = &CapsuleBorderMdl[i * 64];
        for (j = 0; j < 64; j++, borderId++) {
            if (*borderId >= 0) {
                break;
            }
        }
        if (j >= 64 && capsuleBorderMdl[i] >= 0) {
            MBModelKill(capsuleBorderMdl[i]);
            capsuleBorderMdl[i] = -1;
        }
    }
}

static inline void CapsuleObjUnitScaleSet(CAPSULE_OBJ_COLOR *obj)
{
    obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
}

// Throwing, capsule events, and shops allocate a colored capsule model on render layer four.
// Packed owner bits are discarded; a full model-slot table returns -1.
int MBCapsuleObjCreate(int capsuleNo, BOOL createF)
{
    CAPSULE_OBJ_COLOR *obj;
    int i;
    int capValue;
    u32 file;
    s16 initialValue;
    s16 capValueShort;
    int objFile;
    int fileNo;

    obj = capsuleObj;
    initialValue = (s16)capsuleNo & CAPSULE_VALUE_TYPE_MASK;
    capsuleNo = initialValue;
    for (i = 0; i < CAPSULE_OBJ_COLOR_MAX; i++, obj++) {
        if (!obj->flag) {
            break;
        }
    }
    if (i >= CAPSULE_OBJ_COLOR_MAX) {
        return -1;
    }
    capValue = capsuleNo;
    capValueShort = (s16)capValue & CAPSULE_VALUE_TYPE_MASK;
    capValue = capValueShort;
    objFile = CapsuleData[capValue].objFile;
    fileNo = objFile;
    file = fileNo;
    obj->flag = TRUE;
    obj->mdlId = MBModelCreate(file, NULL, createF);
    obj->layer = 4;
    obj->pos.x = obj->pos.y = obj->pos.z = 0.0f;
    obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
    CapsuleObjUnitScaleSet(obj);
    MBCapsuleObjLayerSet(obj->mdlId, obj->layer);
    return obj->mdlId;
}

// Colored capsule accessors find the occupied slot for a board model ID, or return -1.
static inline int CapsuleObjSearch(int id)
{
    CAPSULE_OBJ_COLOR *obj;
    int i;

    for (obj = capsuleObj, i = 0; i < CAPSULE_OBJ_COLOR_MAX; i++, obj++) {
        if (obj->flag && obj->mdlId == id) {
            break;
        }
    }
    if (i < CAPSULE_OBJ_COLOR_MAX) {
        return i;
    } else {
        return -1;
    }
}

// Throwing, capsule events, and shop cleanup release a tracked colored capsule model.
void MBCapsuleObjKill(int id)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        if (obj->flag) {
            MBModelKill(obj->mdlId);
            obj->mdlId = MB_MODEL_NONE;
            obj->unusedModelId = MB_MODEL_NONE;
            obj->flag = FALSE;
        }
    }
}

// Capsule animations store and apply a colored model's base position in board world units.
void MBCapsuleObjPosSet(int id, float posX, float posY, float posZ)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        obj->pos.x = posX;
        obj->pos.y = posY;
        obj->pos.z = posZ;
        MBModelPosSetV(obj->mdlId, &obj->pos);
    }
}

// Capsule animations store and apply a colored model's three rotation angles in degrees.
void MBCapsuleObjRotSet(int id, float rotX, float rotY, float rotZ)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        obj->rot.x = rotX;
        obj->rot.y = rotY;
        obj->rot.z = rotZ;
        MBModelRotSetV(obj->mdlId, &obj->rot);
    }
}

// Capsule animations store and apply a colored model's per-axis scale.
void MBCapsuleObjScaleSet(int id, float scaleX, float scaleY, float scaleZ)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        obj->scale.x = scaleX;
        obj->scale.y = scaleY;
        obj->scale.z = scaleZ;
        MBModelScaleSetV(obj->mdlId, &obj->scale);
    }
}

// Flight trails and capsule animations set a colored model's base position from a vector.
void MBCapsuleObjPosSetV(int id, HuVecF *pos)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBCapsuleObjPosSet(id, pos->x, pos->y, pos->z);
    }
}

// Capsule animations set a colored model's stored rotation from a vector of degree angles.
void MBCapsuleObjRotSetV(int id, HuVecF *rot)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBCapsuleObjRotSet(id, rot->x, rot->y, rot->z);
    }
}

// Capsule animations set a colored model's stored per-axis scale from a vector.
void MBCapsuleObjScaleSetV(int id, HuVecF *scale)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBCapsuleObjScaleSet(id, scale->x, scale->y, scale->z);
    }
}

// Capsule animation callers read the colored model's stored base position; unknown IDs do nothing.
void MBCapsuleObjPosGet(int id, HuVecF *pos)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        *pos = obj->pos;
    }
}

// Capsule animation callers read the stored rotation in degrees; unknown IDs leave rot unchanged.
void MBCapsuleObjRotGet(int id, HuVecF *rot)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        *rot = obj->rot;
    }
}

// Capsule animation callers read the stored per-axis scale; unknown IDs leave scale unchanged.
void MBCapsuleObjScaleGet(int id, HuVecF *scale)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        *scale = obj->scale;
    }
}

// Colored model creation and capsule animations store and apply the requested render layer.
void MBCapsuleObjLayerSet(int id, u8 layer)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        obj->layer = layer;
        MBModelLayerSet(obj->mdlId, obj->layer);
    }
}

// Colored capsule callers read the last assigned render layer, or zero for an unknown model ID.
u8 MBCapsuleObjLayerGet(int id)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) == -1) {
        return 0;
    }
    obj = &capsuleObj[idx];
    return obj->layer;
}

// Capsule animations enable supplied engine model or motion attribute bits on a colored model.
void MBCapsuleObjAttrSet(int id, u32 attr)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBModelAttrSet(obj->mdlId, attr);
    }
}

// Capsule animations clear supplied engine model or motion attribute bits on a colored model.
void MBCapsuleObjAttrReset(int id, u32 attr)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;
    MBMODELID mdlId;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        mdlId = obj->mdlId;
        MBModelAttrReset(mdlId, attr);
    }
}

// Capsule animations request colored model visibility for the next board object-manager update.
void MBCapsuleObjDispSet(int id, BOOL dispF)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBModelDispSet(obj->mdlId, dispF);
    }
}

// Capsule animations set colored model opacity from zero (transparent) to 255 (opaque).
void MBCapsuleObjAlphaSet(int id, u8 alpha)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBModelAlphaSet(obj->mdlId, alpha);
    }
}

// Capsule animations replace a colored model's engine transformation matrix directly.
void MBCapsuleObjMtxSet(int id, Mtx mtx)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBModelMtxSet(obj->mdlId, mtx);
    }
}

// Capsule animation callers copy a colored model's current engine transformation matrix.
void MBCapsuleObjMtxGet(int id, Mtx mtx)
{
    CAPSULE_OBJ_COLOR *obj;
    int idx;

    if ((idx = CapsuleObjSearch(id)) != -1) {
        obj = &capsuleObj[idx];
        MBModelMtxGet(obj->mdlId, mtx);
    }
}

extern BOOL MBKillCheck(void);

typedef struct CapsuleGuide_s {
    /* 0x00 */ int objId; /* Hidden route-guide model. */
    /* 0x04 */ int state; /* Zero while growing, one while pulsing. */
    /* 0x08 */ int rotY; /* Pulse phase in degrees. */
    /* 0x0C */ float scale; /* Current guide scale. */
} CAPSULE_GUIDE;


static void CapsuleGuideObjUpdate(OMOBJ *obj);
static void CapsuleSelectObjUpdate(OMOBJ *obj);

// Creates ten hidden route-guide models when capsule destination selection starts.
static void CapsuleGuideObjCreate(void)
{
    CAPSULE_GUIDE *work;
    CAPSULE_GUIDE *workBase;
    int i;

    workBase = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPSULE_GUIDE) * 10, 0x10000000);
    work = workBase;
    memset(work, 0, sizeof(CAPSULE_GUIDE) * 10);
    CapsuleGuideObj = omAddObjEx(MBObjMan, -32768, 0, 0, -1, CapsuleGuideObjUpdate);
    CapsuleGuideObj->work[0] = FALSE;
    CapsuleGuideObj->data = work;
    for (i = 0; i < 10; i++, work++) {
        work->objId = MBModelCreate(DATANUM(0xF, 0x27), NULL, TRUE);
        MBModelLayerSet(work->objId, 5);
        MBModelDispSet(work->objId, FALSE);
        work->state = 0;
        work->rotY = 0;
        work->scale = 0.0f;
    }
}

// Human destination selection places a guide toward a linked space.
static void CapsuleGuideObjRotYSet(int masuId, float rotY)
{
    CAPSULE_GUIDE *work = CapsuleGuideObj->data;
    HuVecF masuPos;
    HuVecF pos;
    int zOfs;
    int i;

    if (CapsuleGuideObj != NULL) {
        MBMasuPosGet(masuId, &masuPos);
        for (i = 0; i < 10; i++, work++) {
            if (MBModelDispGet(work->objId) == TRUE) {
                continue;
            }
            zOfs = 0;
            MBModelRotSet(work->objId, 0.0f, rotY, 0.0f);
            pos.x = masuPos.x + 150.0f * sin(M_PI * rotY / 180.0);
            pos.y = masuPos.y + 10.0f;
            pos.z = masuPos.z + 150.0f * cos(M_PI * rotY / 180.0) + zOfs;
            MBModelPosSetV(work->objId, &pos);
            MBModelScaleSet(work->objId, 0.0f, 0.0f, 0.0f);
            MBModelDispSet(work->objId, TRUE);
            MBModelLayerSet(work->objId, 5);
            MBModelAttrSet(work->objId, (1 << 22));
            work->state = 0;
            work->rotY = 0;
            work->scale = 0.0f;
            break;
        }
        CapsuleGuideObj->work[0] = FALSE;
        CapsuleGuideObj->work[1] = TRUE;
    }
}

// Grows or shrinks route guides and advances their pulse phase.
static void CapsuleGuideObjUpdate(OMOBJ *obj)
{
    CAPSULE_GUIDE *work = obj->data;
    int i;
    int rotY;

    if (MBKillCheck() || CapsuleGuideObj == NULL) {
        for (i = 0; i < 10; i++, work++) {
            MBModelKill(work->objId);
        }
        omDelObjEx(MBObjMan, obj);
        CapsuleGuideObj = NULL;
        return;
    }
    if (CapsuleGuideObj->work[1] != 0) {
        CapsuleGuideObj->work[1]--;
        return;
    }
    for (i = 0; i < 10; i++, work++) {
        if (!MBModelDispGet(work->objId)) {
            continue;
        }
        if (CapsuleGuideObj->work[0] == 0) {
            switch (work->state) {
                case 0:
                    if (work->scale < 2.0f) {
                        work->scale += 0.2;
                    } else {
                        work->scale = 2.0f;
                        work->state = 1;
                    }
                    MBModelScaleSet(work->objId, work->scale, work->scale, work->scale);
                case 1:
                    if ((work->rotY += 20) > 360) {
                        work->rotY -= 360;
                    }
                    rotY = work->rotY;
                    work->scale = (float)(1.0 + (0.20000000298023224 * sin((M_PI * rotY) / 180.0)));
                    break;
            }
        } else {
            if ((work->scale -= 0.2f) < 0.0f) {
                work->state = 0;
                MBModelDispSet(work->objId, FALSE);
            }
            MBModelScaleSet(work->objId, work->scale, work->scale, work->scale);
        }
    }
}

// Requests route-guide shrink when human selection moves to another space.
static void CapsuleGuideObjGrowSet(void)
{
    void *work = CapsuleGuideObj->data;

    if (CapsuleGuideObj != NULL) {
        CapsuleGuideObj->work[0] = TRUE;
    }
}

static void CapsuleGuideObjKill(void)
{
    CapsuleGuideObj = NULL;
}

typedef struct CapsuleSelect_s {
    /* 0x00 */ int mdlId; /* Eligible-space marker model, or the current-space effect in slot 32. */
    /* 0x04 */ int state; /* Marker animation state. */
    /* 0x08 */ int masuId; /* Space this marker follows. */
    /* 0x0C */ int unusedWord;
    /* 0x10 */ float scale; /* Animated scale of the current-space marker. */
} CAPSULE_SELECT;

static inline MBEFFECT *CapsuleEffGet(s16 modelId)
{
    return Hu3DData[modelId].hookData;
}

// Creates 32 eligible-space markers and one animated current-space marker for selection.
static void CapsuleSelectObjCreate(void)
{
    OMOBJ *obj;
    CAPSULE_SELECT *work;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    int i;

    obj = CapsuleSelectObj = omAddObjEx(MBObjMan, -32768, 0, 0, -1, CapsuleSelectObjUpdate);
    work = obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(*work) * 33, 0x10000000);
    memset(work, 0, sizeof(*work) * 33);
    for (i = 0; i < 32; i++, work++) {
        work->mdlId = MBModelCreate(DATANUM(0xF, 0x28), NULL, TRUE);
        MBModelDispSet(work->mdlId, FALSE);
        MBModelAttrSet(work->mdlId, ((1 << 30) | (1 << 0)));
        MBModelLayerSet(work->mdlId, 5);
        MBModelScaleSet(work->mdlId, 2.0f, 2.0f, 2.0f);
        work->masuId = 0;
        work->state = 0;
        work->unusedWord = 0;
        work->scale = 0.0f;
    }
    work->mdlId = MBEffectCreate(HuSprAnimRead(HuDataReadNum(DATANUM(0xF, 0x2B), 0x10000000)), 1);
    Hu3DModelLayerSet(work->mdlId, 5);
    effP = CapsuleEffGet(work->mdlId);
    effP->blendMode = 1;
    effP->attr |= 0x10;
    effDataP = effP->data;
    effDataP->dispF = 1;
    effDataP->scale = 0.0f;
    effDataP->color.r = 255;
    effDataP->color.g = 255;
    effDataP->color.b = 0;
    effDataP->color.a = 255;
    effDataP->time = 0;
    effDataP->pos.x = 0.0f;
    effDataP->pos.y = 0.0f;
    effDataP->pos.z = 0.0f;
    effDataP->weight = 360.0f * (MBCapsuleEffRandF());
    effDataP->animBank = 0;
    work->masuId = 0;
    work->state = 0;
    work->unusedWord = 0;
    work->scale = 0.0f;
}

// Human selection assigns the eligible-space markers from its destination table.
static void CapsuleSelectObjAddAll(s16 unused, s16 masuFlag[][35])
{
    OMOBJ *obj = CapsuleSelectObj;
    CAPSULE_SELECT *work = obj->data;
    HuVecF pos;
    HuVecF rot;
    s16 *flagP = (s16 *)masuFlag;
    int masuId;
    int count;

    for (masuId = 1, count = 0; masuId <= MBMasuNumGet(); masuId++) {
        flagP = masuFlag[masuId];
        if (*flagP & 1) {
            MBMasuPosGet(masuId, &pos);
            MBMasuRotGet(masuId, &rot);
            pos.y += 10.0f;
            MBModelPosSetV(work->mdlId, &pos);
            MBModelRotSetV(work->mdlId, &rot);
            work->masuId = masuId;
            work->state = 1;
            count++;
            work++;
        }
    }
}

// Follows marked spaces and animates the current-space marker.
static void CapsuleSelectObjUpdate(OMOBJ *obj)
{
    CAPSULE_SELECT *work = obj->data;
    MBEFFECT *effP;
    MBEFFECTDATA *effDataP;
    HuVecF pos;
    HuVecF rot;
    int i;

    if (MBKillCheck() || CapsuleSelectObj == NULL) {
        for (i = 0; i < 32; i++, work++) {
            MBModelKill(work->mdlId);
        }
        MBEffectKill(work->mdlId);
        omDelObjEx(MBObjMan, obj);
        CapsuleSelectObj = NULL;
        return;
    }
    for (i = 0; i < 32; i++, work++) {
        if (work->masuId > 0) {
            MBMasuPosGet(work->masuId, &pos);
            MBMasuRotGet(work->masuId, &rot);
            pos.y += 10.0f;
            MBModelPosSetV(work->mdlId, &pos);
            MBModelRotSetV(work->mdlId, &rot);
        }
    }
    effP = CapsuleEffGet(work->mdlId);
    effDataP = effP->data;
    if (work->masuId > 0) {
        MBMasuPosGet(work->masuId, &pos);
        MBMasuRotGet(work->masuId, &rot);
        pos.y += 10.0f;
        effDataP->pos = pos;
        effDataP->rot.x = 90.0f;
        effDataP->rot.y += 2.5f;
        effDataP->rot.z = 0.0f;
        if (effDataP->rot.y > 360.0f) {
            effDataP->rot.y -= 360.0f;
        }
    }
    switch (work->state) {
        case 1:
            work->state++;
            effDataP->dispF = 1;
            break;

        case 2:
            work->scale += 0.2f;
            if (work->scale >= 1.0f) {
                work->scale = 1.0f;
                work->state++;
            }
            effDataP->scale = 300.0f * work->scale;
            break;

        case 10:
            work->scale -= 0.2f;
            if (work->scale <= 0.001f) {
                effDataP->dispF = 0;
                work->scale = 0.001f;
                work->state++;
            }
            effDataP->scale = 300.0f * work->scale;
            break;
    }
}

// Shows or hides eligible-space markers; the current marker is separate.
static void CapsuleSelectObjDispSet(BOOL dispF)
{
    OMOBJ *obj = CapsuleSelectObj;
    CAPSULE_SELECT *work = obj->data;
    int i;

    for (i = 0; i < 32; i++, work++) {
        if (work->state == 1 && dispF) {
            MBModelDispSet(work->mdlId, TRUE);
        } else {
            MBModelDispSet(work->mdlId, FALSE);
        }
    }
}

static void CapsuleSelectObjKill(void)
{
    CapsuleSelectObj = NULL;
}

// Places the current-space marker above a valid destination and starts its growth.
static void CapsuleSelectObjPosSet(HuVecF *pos, int masuId)
{
    HuVecF markerPos;
    OMOBJ *obj = CapsuleSelectObj;
    CAPSULE_SELECT *work = obj->data;

    work += 32;
    markerPos = *pos;
    markerPos.y += 10.0f;
    work->masuId = masuId;
    work->state = 1;
    work->scale = 0.0f;
}

// Starts the current-space marker shrinking when selection moves.
static void CapsuleSelectObjNext(void)
{
    OMOBJ *obj = CapsuleSelectObj;
    CAPSULE_SELECT *work = obj->data;

    work += 32;
    work->state = 10;
}

typedef struct CapsuleTrailWork_s {
    /* 0x00 */ HuVecF prevPos[24]; /* Ring buffer of the thrown capsule's recent world positions. */
} CAPSULE_TRAIL_WORK;

typedef struct CapsuleTrailPoint_s {
    /* 0x00 */ HuVecF start; /* More recent endpoint of this recorded flight segment. */
    /* 0x0C */ HuVecF end; /* Older endpoint of this recorded flight segment. */
    /* 0x18 */ float mag; /* Segment length in board world units. */
    /* 0x1C */ float totalMag; /* Distance from the trail head to this segment's start. */
} CAPSULE_TRAIL_POINT;


static void CapsuleTrailEffUpdate(OMOBJ *obj);

typedef struct CapsuleCrackData_s {
    /* 0x00 */ BOOL flag; /* TRUE while this shell triangle is visible. */
    /* 0x04 */ float scale; /* Triangle size multiplier, reduced during the outward burst. */
    /* 0x08 */ float angle; /* Triangle rotation in degrees around the effect's Z axis. */
    /* 0x0C */ float angleSpeed; /* Degrees added per update after the delay expires. */
    /* 0x10 */ float scaleSpeed; /* Scale removed per update during the burst. */
    /* 0x14 */ int delay; /* Updates remaining before this triangle starts moving. */
    /* 0x18 */ HuVecF prevVel; /* Initial triangle center used when raising the flat shell into a dome. */
    /* 0x24 */ HuVecF prevPos[3]; /* Initial vertex offsets from the triangle center. */
    /* 0x48 */ HuVecF accel; /* Outward displacement added to the triangle center each update. */
    /* 0x54 */ HuVecF vel; /* Current triangle center in effect-local world units. */
    /* 0x60 */ HuVecF pos[3]; /* Current vertex offsets from the triangle center. */
    /* 0x84 */ HuVec2f uv[3]; /* Texture coordinates for the triangle's three vertices. */
    /* 0x9C */ GXColor color; /* Triangle tint and opacity. */
} CAPSULE_CRACK_DATA;

typedef struct CapsuleCrackWork_s {
    /* 0x00 */ s32 modelId; /* Engine model whose draw hook renders the capsule shell. */
    /* 0x04 */ s32 state; /* 0 idle, 1 flatten, 2 expand, 3 raise, 4 burst; 5 leaves it unchanged. */
    /* 0x08 */ s32 time; /* Update counter for the expanding and raising phases. */
    /* 0x0C */ s32 num; /* Number of shell triangles. */
    /* 0x10 */ s32 vtxNum; /* Three render vertices per shell triangle. */
    /* 0x14 */ s32 segNum; /* Cleared at creation and otherwise unused. */
    /* 0x18 */ HuVecF *vtx; /* Render vertex buffer rebuilt by the draw hook. */
    /* 0x1C */ HuVec2f *st; /* Render texture-coordinate buffer rebuilt by the draw hook. */
    /* 0x20 */ CAPSULE_CRACK_DATA *data; /* Motion, shape, and color of each shell triangle. */
    /* 0x24 */ ANIMDATA *animP; /* Shell texture animation. */
    /* 0x28 */ GXColor color; /* Additional color used while the shell rises and bursts. */
    /* 0x2C */ u32 dlSize; /* Size of the triangle display list in bytes. */
    /* 0x30 */ void *dl; /* Indexed triangle display list. */
} CAPSULE_CRACK_WORK;

static void CapsuleCrackEffUpdate(OMOBJ *obj);
static void CapsuleCrackEffDraw(HU3D_MODEL *modelP, Mtx *mtx);


// Shell construction calculates positive lengths, storing the float result before returning it.
// Nonpositive values pass through unchanged and leave result untouched.
static inline float CapsuleCrackEffSqrt(
    float value, volatile float *result)
{
    if (value > 0.0f) {
        double sqrtGuess = __frsqrte((double)value);
        sqrtGuess = 0.5 * sqrtGuess
            * (3.0 - (sqrtGuess * sqrtGuess * value));
        sqrtGuess = 0.5 * sqrtGuess
            * (3.0 - (sqrtGuess * sqrtGuess * value));
        sqrtGuess = 0.5 * sqrtGuess
            * (3.0 - (sqrtGuess * sqrtGuess * value));
        *result = (float)(value * sqrtGuess);
        return *result;
    }
    return value;
}

// Shell construction calculates a positive length and copies the stored float to output.
// Nonpositive values are copied directly to output and leave result untouched.
static inline void CapsuleCrackEffSqrtStore(
    float value, volatile float *result, volatile float *output)
{
    if (value > 0.0f) {
        double sqrtGuess = __frsqrte((double)value);
        sqrtGuess = 0.5 * sqrtGuess
            * (3.0 - (sqrtGuess * sqrtGuess * value));
        sqrtGuess = 0.5 * sqrtGuess
            * (3.0 - (sqrtGuess * sqrtGuess * value));
        sqrtGuess = 0.5 * sqrtGuess
            * (3.0 - (sqrtGuess * sqrtGuess * value));
        *result = (float)(value * sqrtGuess);
        *output = *result;
    } else {
        *output = value;
    }
}

// Throw setup builds a textured dome from a twenty-four-by-twenty-four grid of triangle pairs.
// The shell remains idle until the landing burst starts its expansion and breakup.
static void CapsuleCrackEffCreate(void)
{
    static HuVecF borderVtx[2][3] = {
        { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 1.0f } },
    };
    static GXColor crackVtxColor = { 0xFF, 0xFF, 0x80, 0x40 };
    CAPSULE_CRACK_DATA *data;
    CAPSULE_CRACK_WORK *work;
    int l;
    int i;
    HU3D_MODEL *model;
    int k;
    int j;
    void *dlBuf;
    OMOBJ *obj;
    void *dlBegin;
    int dataSize;
    u32 dataHeap;
    int vtxSize;
    u32 vtxHeap;
    int stSize;
    u32 stHeap;
    volatile float sqrtScaleResult;
    volatile float sqrtHeightResult;
    volatile float sqrtVelocityValue;
    volatile float sqrtVelocityResult;
    u32 dlBufHeap;
    u32 dlSizeData;
    u32 dlDataHeap;
    CAPSULE_CRACK_WORK *workData;
    CAPSULE_CRACK_DATA *dataBuf;
    CAPSULE_CRACK_DATA *dataP;
    HuVecF *vtxBuf;
    HuVecF *vtxP;
    HuVec2f *stBuf;
    HuVec2f *stP;
    void *dlBufData;
    void *dlBeginData;
    void *dlData;
    void *dlP;
    float yOfs;
    float y;
    float ofsX;
    float ofsZ;
    float scale;
    float scaleX;
    float scaleZ;
    HuVecF vtxPos;
    float scaleTbl[3];

    obj = CapsuleCrackEffObj = omAddObjEx(MBObjMan, -32768, 0, 0,
        -1, CapsuleCrackEffUpdate);
    workData = HuMemDirectMallocNum(
        HEAP_HEAP, sizeof(*work), 0x10000000);
    work = obj->data = workData;
    memset(work, 0, sizeof(*work));
    work->modelId = Hu3DHookFuncCreate(CapsuleCrackEffDraw);
    Hu3DModelCameraSet(work->modelId, 1);
    Hu3DModelLayerSet(work->modelId, 3);
    model = &Hu3DData[work->modelId];
    model->hookData = work;
    work->state = 0;
    work->time = 0;
    work->num = 10 * 10 * 2;
    work->vtxNum = work->num * 3;
    dataHeap = model->mallocNo;
    dataSize = work->num * sizeof(*work->data);
    dataBuf = HuMemDirectMallocNum(2, dataSize, dataHeap);
    dataP = dataBuf;
    data = work->data = dataP;
    memset(data, 0, work->num * sizeof(*work->data));
    vtxHeap = model->mallocNo;
    vtxSize = work->vtxNum * sizeof(*work->vtx);
    vtxBuf = HuMemDirectMallocNum(2, vtxSize, vtxHeap);
    vtxP = vtxBuf;
    work->vtx = vtxP;
    memset(work->vtx, 0, work->vtxNum * sizeof(*work->vtx));
    stHeap = model->mallocNo;
    stSize = work->vtxNum * sizeof(*work->st);
    stBuf = HuMemDirectMallocNum(2, stSize, stHeap);
    stP = stBuf;
    work->st = stP;
    memset(work->st, 0, work->vtxNum * sizeof(*work->st));
    work->animP = HuSprAnimRead(HuDataReadNum(DATANUM(0xF, 0x2F),
        0x10000000));
    work->color.r = 0;
    work->color.g = 0;
    work->color.b = 0;
    work->color.a = 0;

    scaleX = 20.0f;
    scaleZ = 20.0f;
    ofsX = -100.0f;
    ofsZ = -100.0f;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 10; j++) {
            for (k = 0; k < 2; data++, k++) {
                data->flag = TRUE;
                data->scale = 1.0f;
                data->angle = 0.0f;
                if (MBRandMod(0x8000) & 1) {
                    data->angleSpeed = (2.0f * MBCapsuleEffRandF()) + 5.0f;
                } else {
                    data->angleSpeed = -((2.0f * MBCapsuleEffRandF()) + 5.0f);
                }
                data->scaleSpeed = 0.035f + (0.035f * MBCapsuleEffRandF());
                data->delay = MBRandMod(0x8000) & 15;
                for (l = 0; l < 3; l++) {
                    data->pos[l].x = ofsX + (scaleX * borderVtx[k][l].x);
                    data->pos[l].z = ofsZ + (scaleZ * borderVtx[k][l].z);
                    data->pos[l].y = 0.0f;
                    scale = CapsuleCrackEffSqrt(
                        (data->pos[l].x * data->pos[l].x)
                            + (data->pos[l].z * data->pos[l].z),
                        &sqrtScaleResult) / 100.0f;
                    scaleTbl[l] = scale;
                    // Clamp the circular rim before lifting each point onto the dome.
                    if (scaleTbl[l] > 1.0f) {
                        scale = 1.0f;
                        if (PSVECMag(&data->pos[l]) > 0.0f) {
                            PSVECNormalize(&data->pos[l], &data->pos[l]);
                        }
                        PSVECScale(&data->pos[l], &data->pos[l], 100.0f);
                    }
                    yOfs = 100.0f;
                    y = 100.0f * scale;
                    data->pos[l].y = CapsuleCrackEffSqrt(
                        (yOfs * yOfs) - (y * y), &sqrtHeightResult);
                    yOfs = 100.0f;
                    data->uv[l].x = (data->pos[l].x + yOfs) / 200.0f;
                    data->uv[l].y = (data->pos[l].z + yOfs) / 200.0f;
                }
                vtxPos = data->pos[0];
                PSVECAdd(&vtxPos, &data->pos[1], &vtxPos);
                PSVECAdd(&vtxPos, &data->pos[2], &vtxPos);
                PSVECScale(&vtxPos, &data->vel, 0.333333f);
                CapsuleCrackEffSqrtStore(
                    (data->vel.x * data->vel.x)
                        + (data->vel.z * data->vel.z),
                    &sqrtVelocityResult, &sqrtVelocityValue);
                yOfs = sqrtVelocityValue / 100;
                // This second delay draw replaces the earlier sixteen-step delay.
                data->delay = MBRandMod(0x8000) & 7;
                if (PSVECMag(&data->vel) > 0.0f) {
                    PSVECNormalize(&data->vel, &data->accel);
                }
                PSVECScale(&data->accel, &data->accel,
                    (0.5f + (0.5f * MBCapsuleEffRandF())) * 10.0f);
                data->prevVel = data->vel;
                for (l = 0; l < 3; l++) {
                    PSVECSubtract(&data->pos[l], &data->vel, &data->pos[l]);
                    data->prevPos[l] = data->pos[l];
                }
                data->color = crackVtxColor;
                if (scaleTbl[0] > 1.0f && scaleTbl[1] > 1.0f
                    && scaleTbl[2] > 1.0f) {
                    data->flag = FALSE;
                    data->scale = 0.0f;
                }
            }
            ofsX += scaleX;
        }
        ofsX = -100.0f;
        ofsZ += scaleZ;
    }

    dlBufHeap = model->mallocNo;
    dlBufData = HuMemDirectMallocNum(2, 65536, dlBufHeap);
    dlBeginData = dlBufData;
    dlBegin = dlBuf = dlBeginData;
    DCFlushRange(dlBuf, 65536);
    GXBeginDisplayList(dlBegin, 65536);
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, work->vtxNum);
    for (i = 0; i < work->vtxNum / 3; i++) {
        GXPosition1x16(3 * i);
        GXColor1x16(i);
        GXTexCoord1x16(3 * i);
        GXPosition1x16((3 * i) + 1);
        GXColor1x16(i);
        GXTexCoord1x16((3 * i) + 1);
        GXPosition1x16((3 * i) + 2);
        GXColor1x16(i);
        GXTexCoord1x16((3 * i) + 2);
    }
    GXEnd();
    work->dlSize = GXEndDisplayList();
    // The size comparison has no effect; the display list is copied at its returned size.
    work->dlSize > 65536;
    dlDataHeap = model->mallocNo;
    dlSizeData = work->dlSize;
    dlData = HuMemDirectMallocNum(2, dlSizeData, dlDataHeap);
    dlP = dlData;
    work->dl = dlP;
    memcpy(work->dl, dlBuf, work->dlSize);
    DCFlushRange(work->dl, work->dlSize);
    HuMemDirectFree(dlBuf);
}

// Object-manager updates flatten, expand, raise, and disperse the landing burst's shell triangles.
// Each triangle waits its own delay, then moves outward, spins, shrinks, and fades away.
static void CapsuleCrackEffUpdate(OMOBJ *obj)
{
    CAPSULE_CRACK_WORK *work;
    CAPSULE_CRACK_DATA *data;
    float scale;
    int i;
    int no;

    no = -1;
    work = obj->data;

    if (MBKillCheck() || CapsuleCrackEffObj == NULL) {
        HuSprAnimKill(work->animP);
        Hu3DModelKill(work->modelId);
        omDelObjEx(MBObjMan, obj);
        CapsuleCrackEffObj = NULL;
        return;
    }
    data = work->data;
    switch (work->state) {
        case 0:
            break;

        case 1:
            for (i = 0, data = work->data; i < work->num; i++, data++) {
                data->color.a = 64;
                data->vel.y = 0.0f;
                data->pos[0].y = 0.0f;
                data->pos[1].y = 0.0f;
                data->pos[2].y = 0.0f;
            }
            Hu3DModelScaleSet(work->modelId, 0.0f, 1.0f, 0.0f);
            work->time = 0;
            work->state++;
            break;

        case 2:
            scale = (float)++work->time / 6.0f;
            if (scale >= 1.0f) {
                scale = 1.0f;
            }
            Hu3DModelScaleSet(work->modelId, scale, 1.0f, scale);
            if ((float)work->time >= 6.0f) {
                work->time = 0;
                work->state++;
            }
            break;

        case 3:
            scale = (1.0f / 18.0f) * (float)++work->time;
            if (scale >= 1.0f) {
                scale = 1.0f;
            }
            for (i = 0, data = work->data; i < work->num; i++, data++) {
                data->color.a = (u8)(64.0f + (191.0f * scale));
                data->vel.y = data->prevVel.y * scale;
                data->pos[0].y = data->prevPos[0].y * scale;
                data->pos[1].y = data->prevPos[1].y * scale;
                data->pos[2].y = data->prevPos[2].y * scale;
            }
            work->color.r = work->color.g = work->color.b =
                (u8)(64.0f * scale);
            work->color.a = (u8)(255.0f * scale);
            if ((float)work->time >= 18.0f) {
                work->time = 0;
                work->state++;
            }
            break;

        case 4:
            if (work->color.a > 20) {
                work->color.a -= 20;
            } else {
                work->color.a = 0;
            }
            for (i = 0, data = work->data; i < work->num; i++, data++) {
                if (!data->flag) {
                    continue;
                }
                if (data->delay != 0) {
                    data->delay--;
                    continue;
                }
                PSVECAdd(&data->vel, &data->accel, &data->vel);
                data->angle += data->angleSpeed;
                if ((data->scale -= data->scaleSpeed) <= 0.0f) {
                    data->flag = FALSE;
                    continue;
                }
                if (data->scale > 1.0f) {
                    data->color.a = 255;
                } else {
                    data->color.a = (u8)(255.0f * data->scale);
                }
            }
            break;

        case 5:
            break;
    }
}

// Throw cleanup requests shell-effect deletion on the next object-manager update.
static void CapsuleCrackEffKill(void)
{
    CapsuleCrackEffObj = NULL;
}

// The capsule landing burst starts shell expansion at the supplied position and degree rotation.
// Either missing vector defaults to zero; an absent shell object makes the request a no-op.
static void CapsuleCrackEffAdd(HuVecF *pos, HuVecF *rot)
{
    OMOBJ *obj;
    CAPSULE_CRACK_WORK *work;

    obj = CapsuleCrackEffObj;
    if (CapsuleCrackEffObj == NULL) {
        return;
    }
    work = obj->data;
    work->state = 1;
    if (pos != NULL) {
        obj->trans.x = pos->x;
        obj->trans.y = pos->y;
        obj->trans.z = pos->z;
    } else {
        obj->trans.x = obj->trans.y = obj->trans.z = 0.0f;
    }
    if (rot != NULL) {
        obj->rot.x = rot->x;
        obj->rot.y = rot->y;
        obj->rot.z = rot->z;
    } else {
        obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
    }
    Hu3DModelPosSet(work->modelId, obj->trans.x, obj->trans.y, obj->trans.z);
    Hu3DModelRotSet(work->modelId, obj->rot.x, obj->rot.y, obj->rot.z);
}

// The shell model's render hook rebuilds triangle vertices and draws them with additive blending.
// Idle shells and shadow passes are skipped; inactive triangles collapse to zero-sized faces.
static void CapsuleCrackEffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static GXColor crackColor1 = { 0xFF, 0xFF, 0xFF, 0xFF };
    static GXColor crackColor2 = { 0xFF, 0xFF, 0xFF, 0xFF };
    CAPSULE_CRACK_WORK *work;
    CAPSULE_CRACK_DATA *data;
    int j;
    HuVecF *vtx;
    HuVec2f *st;
    int i;
    float sin;
    float cos;
    float sinAngle;
    float cosAngle;
    float sinResult;
    float sinValue;
    float cosResult;
    float cosValue;
    HuVecF pos;

    work = modelP->hookData;
    data = work->data;
    if (work->state == 0) {
        return;
    }
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY,
        GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    if (shadowModelDrawF) {
        return;
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetTevColor(GX_TEVREG2, work->color);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_C2);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A2);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetChanAmbColor(GX_COLOR0A0, crackColor2);
    GXSetChanMatColor(GX_COLOR0A0, crackColor1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
        GX_DF_CLAMP, GX_AF_NONE);
    HuSprTexLoad(work->animP, 0, GX_TEXMAP0, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);

    for (vtx = work->vtx, st = work->st, i = 0;
        i < work->num;
         i++, data++) {
        if (data->flag) {
            if (!data->angle) {
                for (j = 0; j < 3; j++) {
                    PSVECScale(&data->pos[j], &pos, data->scale);
                    PSVECAdd(&pos, &data->vel, vtx);
                    vtx++;
                    *st = data->uv[j];
                    st++;
                }
            } else {
                // Rotating triangles use their full vertex offsets rather than the shrinking scale.
                sinAngle = data->angle;
                sinResult = MBSinDeg(sinAngle);
                sinValue = sinResult;
                sin = sinValue;
                cosAngle = data->angle;
                cosResult = MBCosDeg(cosAngle);
                cosValue = cosResult;
                cos = cosValue;
                for (j = 0; j < 3; j++) {
                    PSVECScale(&data->pos[j], &pos, data->scale);
                    vtx->x = (data->vel.x + (data->pos[j].x * cos)) -
                        (data->pos[j].y * sin);
                    vtx->y = (data->vel.y + (data->pos[j].x * sin)) +
                        (data->pos[j].y * cos);
                    vtx->z = data->vel.z + data->pos[j].z;
                    vtx++;
                    *st = data->uv[j];
                    st++;
                }
            }
        } else {
            vtx->x = vtx->y = vtx->z = 0.0f;
            vtx++;
            vtx->x = vtx->y = vtx->z = 0.0f;
            vtx++;
            vtx->x = vtx->y = vtx->z = 0.0f;
            vtx++;
            st += 3;
        }
    }
    data = work->data;
    DCFlushRangeNoSync(work->vtx, work->vtxNum * sizeof(HuVecF));
    DCFlushRangeNoSync(work->st, work->vtxNum * sizeof(HuVec2f));
    DCFlushRangeNoSync(work->data, work->num * sizeof(CAPSULE_CRACK_DATA));
    PPCSync();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetArray(GX_VA_POS, work->vtx, sizeof(*work->vtx));
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetArray(GX_VA_CLR0, &work->data->color, sizeof(*work->data));
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, work->st, sizeof(*work->st));
    GXCallDisplayList(work->dl, work->dlSize);
}

// Throw setup allocates a twelve-position flight history and two twelve-particle trail layers.
static void CapsuleTrailEffCreate(int capsuleNo)
{
    OMOBJ *obj;
    int i;
    MBEFFECTDATA *effDataP;
    CAPSULE_TRAIL_WORK *work;
    s16 value;
    CAPSULE_TRAIL_WORK *workData;
    MBEFFECT *effP;
    HU3D_MODEL *modelP;

    value = (s16)capsuleNo & CAPSULE_VALUE_TYPE_MASK;
    capsuleNo = value;
    obj = CapsuleTrailEffObj = omAddObjEx(MBObjMan, -32768, 25, 0, -1, CapsuleTrailEffUpdate);
    obj->stat |= (1 << 8);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(*workData), 0x10000000);
    work = obj->data = workData;
    memset(work, 0, sizeof(*work));
    for (i = 0; i < 24; i++) {
        obj->mdlId[i] = MB_MODEL_NONE;
        work->prevPos[i].x = work->prevPos[i].y = work->prevPos[i].z = 0.0f;
    }
    obj->mdlId[24] = MBEffectCreate(HuSprAnimRead(HuDataReadNum(DATANUM(0xF, 0x2E), 0x10000000)), 48);
    Hu3DModelCameraSet(obj->mdlId[24], 1);
    Hu3DModelLayerSet(obj->mdlId[24], 5);
    modelP = &Hu3DData[obj->mdlId[24]];
    effP = modelP->hookData;
    effDataP = effP->data;
    effP->blendMode = MB_EFFECT_BLEND_ADDCOL;
    for (i = 0; i < effP->num; i++, effDataP++) {
        effDataP->scale = 0.0f;
        effDataP->pos.x = effDataP->pos.y = effDataP->pos.z = 0.0f;
    }
    obj->stat |= (1 << 8);
    obj->work[0] = 0;
    obj->work[1] = 0;
}

// Records the capsule's flight position and redistributes its trail behind it.
static void CapsuleTrailEffUpdate(OMOBJ *obj)
{
    int i;
    CAPSULE_TRAIL_POINT *trailPoint;
    MBEFFECTDATA *effDataP;
    CAPSULE_TRAIL_WORK *work;
    int pointNo;
    MBEFFECT *effP;
    int trailPointNo;
    float totalMag;
    float nextDist;
    float scale;
    CAPSULE_TRAIL_POINT trailData[24];
    HuVecF pointHis[24];
    HuVecF dir;
    int j;
    int nextTrailPoint;
    HU3D_MODEL *modelP;

    work = obj->data;
    if (MBKillCheck() || CapsuleTrailEffObj == NULL) {
        for (i = 0; i < 24; i++) {
            if (obj->mdlId[i] != MB_MODEL_NONE) {
                MBModelKill(obj->mdlId[i]);
            }
            obj->mdlId[i] = MB_MODEL_NONE;
        }
        MBEffectKill(obj->mdlId[24]);
        obj->mdlId[24] = MB_MODEL_NONE;
        omDelObjEx(MBObjMan, obj);
        CapsuleTrailEffObj = NULL;
        return;
    }
    if (!obj->work[0]) {
        return;
    }
    pointNo = obj->work[1];
    work->prevPos[pointNo].x = obj->trans.x;
    work->prevPos[pointNo].y = obj->trans.y;
    work->prevPos[pointNo].z = obj->trans.z;
    for (trailPoint = trailData, totalMag = 0.0f, i = 0; i < 23; i++, trailPoint++) {
        if ((trailPointNo = i + obj->work[1]) >= 24) {
            trailPointNo -= 24;
        }
        if ((nextTrailPoint = trailPointNo + 1) >= 24) {
            nextTrailPoint -= 24;
        }
        PSVECSubtract(&work->prevPos[trailPointNo], &work->prevPos[nextTrailPoint], &dir);
        trailPoint->start = work->prevPos[trailPointNo];
        trailPoint->end = work->prevPos[nextTrailPoint];
        trailPoint->mag = PSVECMag(&dir);
        trailPoint->totalMag = totalMag;
        totalMag += trailPoint->mag;
    }
    for (i = 0; i < 24; i++) {
        if (totalMag <= 0.0f) {
            nextDist = 0.0f;
        } else if (totalMag <= 240.0f) {
            nextDist = (totalMag / 24.0f) * (float)i;
        } else {
            nextDist = 10.0f * (float)i;
        }
        for (j = 0, trailPoint = trailData; j < 23; j++, trailPoint++) {
            if (nextDist < trailPoint->totalMag + trailPoint->mag) {
                break;
            }
        }
        if (j < 23) {
            nextDist -= trailPoint->totalMag;
            if (trailPoint->mag > 0.0f) {
                scale = nextDist / trailPoint->mag;
                PSVECSubtract(&trailPoint->end, &trailPoint->start, &dir);
                PSVECScale(&dir, &dir, scale);
                PSVECAdd(&trailPoint->start, &dir, &pointHis[i]);
            } else {
                pointHis[i] = trailPoint->start;
            }
        } else {
            pointHis[i] = trailData[22].end;
        }
    }
    for (i = 0; i < 24; i++) {
        /* MP7 no longer moves per-point models here; the empty loop remains in the binary. */
    }
    modelP = &Hu3DData[obj->mdlId[24]];
    effP = modelP->hookData;
    effDataP = effP->data;
    work = obj->data;
    for (i = 0; i < effP->num / 2; i++, effDataP++) {
        effDataP->pos.x = pointHis[i].x;
        effDataP->pos.y = pointHis[i].y;
        effDataP->pos.z = pointHis[i].z;
    }
    for (i = 0; i < effP->num / 2; i++, effDataP++) {
        effDataP->pos.x = pointHis[i].x;
        effDataP->pos.y = pointHis[i].y;
        effDataP->pos.z = pointHis[i].z;
    }
    pointNo--;
    if (pointNo < 0) {
        pointNo = 23;
    }
    obj->work[1] = pointNo;
}

static void CapsuleTrailEffKill(void)
{
    CapsuleTrailEffObj = NULL;
}

// Flight start seeds the trail at one position and tints both layers to the capsule's color.
static void CapsuleTrailEffAdd(HuVecF *pos, int capsuleNo)
{
    static GXColor colorTbl[5][2] = {
        { { 128, 255, 128, 255 }, { 192, 255, 192, 255 } },
        { { 255, 255, 128, 255 }, { 255, 255, 192, 255 } },
        { { 255, 128, 128, 255 }, { 255, 192, 192, 255 } },
        { { 128, 255, 255, 255 }, { 192, 255, 255, 255 } },
        { { 192, 128, 255, 255 }, { 255, 192, 255, 255 } },
    };
    OMOBJ *obj = CapsuleTrailEffObj;
    CAPSULE_TRAIL_WORK *work;
    MBEFFECT *effP;
    HU3D_MODEL *modelP;
    MBEFFECTDATA *data;
    GXColor color;
    float time;
    int i;

    if (CapsuleTrailEffObj == NULL) {
        return;
    }
    work = obj->data;
    for (i = 0; i < 24; i++) {
        work->prevPos[i] = *pos;
    }
    modelP = &Hu3DData[obj->mdlId[24]];
    effP = modelP->hookData;
    data = effP->data;
    work = obj->data;
    color = colorTbl[MBCapsuleColorGet(capsuleNo)][0];
    for (i = 0; i < effP->num / 2; i++, data++) {
        time = (float)i / 24.0f;
        data->scale = 100.0f * (0.9f + ((0.4f - 0.9f) * time));
        data->pos.x = pos->x;
        data->pos.y = pos->y;
        data->pos.z = pos->z;
        data->color.r = color.r;
        data->color.g = color.g;
        data->color.b = color.b;
        data->color.a = (u8)(32.0f * (1.0f - time));
    }
    color = colorTbl[MBCapsuleColorGet(capsuleNo)][1];
    for (i = 0; i < effP->num / 2; i++, data++) {
        time = (float)i / 24.0f;
        data->scale = 0.75f * (100.0f * (0.9f + ((0.4f - 0.9f) * time)));
        data->pos.x = pos->x;
        data->pos.y = pos->y;
        data->pos.z = pos->z;
        data->color.r = color.r;
        data->color.g = color.g;
        data->color.b = color.b;
        data->color.a = (u8)(64.0f * (1.0f - time));
    }
    obj->work[0] = 1;
}

// Flight animation supplies the position that the trail records on its next update.
static void CapsuleTrailEffPosSet(HuVecF *pos)
{
    OMOBJ *obj = CapsuleTrailEffObj;

    if (CapsuleTrailEffObj != NULL) {
        obj->trans.x = pos->x;
        obj->trans.y = pos->y;
        obj->trans.z = pos->z;
    }
}

typedef struct CapsuleRouletteEntry_s {
    /* 0x00 */ int index; /* Slot on the wheel. */
    /* 0x04 */ int player; /* Player that owns the slot. */
    /* 0x08 */ int value; /* Weight: coins held, or board spaces to the next star space. */
} CAPSULE_ROULETTE_ENTRY;

extern s16 espEntry(unsigned int dataNum, s16 prio, s16 bank);
extern void espKill(s16 id);
extern void espAttrSet(s16 id, u16 attr);
extern void espPosSet(s16 id, f32 x, f32 y);
extern void espScaleSet(s16 id, f32 x, f32 y);
extern void espZRotSet(s16 id, f32 zRot);
extern void espDrawNoSet(s16 id, s16 drawNo);
extern int MBPlayerGrpPlayerGetOther(int grpNo);

// Character wheel shown for the capsule that picks a player. Returns the chosen slot (or the id from ids).
// winner: slot to stop on, -1 for the stop to be random from the spin. A human stops the wheel with A.
static int CapsuleRouletteMain(int playerNo, int num, int *ids, int winner, int *fileTbl, int *arrowTbl, int *iconTbl, int *chars, int *partnerChars)
{
    static int charFileTbl[13] = {
        DATANUM(8, 0x90), DATANUM(8, 0x91), DATANUM(8, 0x92), DATANUM(8, 0x93), DATANUM(8, 0x94), DATANUM(8, 0x95),
        DATANUM(8, 0x96), DATANUM(8, 0x97), DATANUM(8, 0x98), DATANUM(8, 0x99), DATANUM(8, 0x9A), DATANUM(8, 0x9B), -1
    };
    static float charIcon1Pos[4][4][2] = {
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { 55, -32 }, { 0, 65 }, { -55, -32 }, { 0, 0 } },
        { { 70, 0 }, { 0, -70 }, { -70, 0 }, { 0, 70 } },
    };
    static float charIcon2Pos[4][4][2] = {
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { -20, -20 }, { 28, 0 }, { 20, -20 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    };
    static float charIcon3Pos[4][4][2] = {
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { 20, 20 }, { -28, 0 }, { -20, 20 }, { 0, 0 } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    };
    static int roulette3File[2] = { DATANUM(8, 0x8D), -1 };
    static int roulette4File[2] = { DATANUM(8, 0x8E), -1 };
    static int rouletteArrowFile[2] = { DATANUM(8, 0x8F), -1 };
    int n;
    u8 insertMes[16];
    int stopFrame;
    int padNo;
    int stopIdx;
    int winId;
    int seNo;
    int decelFrame;
    int simIdx;
    int result;
    int mainSpr[16];
    int arrowSpr[16];
    int partnerSpr[16];
    int iconSpr[16];
    int charNo[16];
    int partnerChar[16];
    float iconPos[2][16][2];
    float (*basePos)[2];
    float rot;
    float speed;
    float simSpeed;
    float simRot;
    float scale;
    float t;
    u32 frame;
    int mainNum;
    int arrowNum;
    int i;

    if (fileTbl == NULL) {
        if (num == 3) {
            fileTbl = roulette3File;
        } else {
            fileTbl = roulette4File;
        }
    }
    if (arrowTbl == NULL) {
        arrowTbl = rouletteArrowFile;
    }
    if (iconTbl == NULL) {
        iconTbl = charFileTbl;
    }
    if (chars == NULL) {
        if (iconTbl == NULL) {
            if (num == 3) {
                for (i = n = 0; i < MBPlayerTurnNum; i++) {
                    if (i != CapsulePlayerGrpGet(playerNo)) {
                        charNo[n] = GwPlayer[MBPlayerGrpPlayerGet(i)].charNo;
                        n++;
                    }
                }
            } else {
                for (i = 0; i < MBPlayerTurnNum; i++) {
                    charNo[i] = GwPlayer[MBPlayerGrpPlayerGet(i)].charNo;
                }
            }
        } else {
            for (i = 0; i < num; i++) {
                charNo[i] = i;
            }
        }
    } else {
        for (i = 0; i < num; i++) {
            charNo[i] = chars[i];
            if (partnerChars) {
                partnerChar[i] = partnerChars[i];
            }
        }
    }
    rot = 0.0f;
    speed = 0.0f;
    basePos = charIcon1Pos[num - 1];
    if (GwPlayer[playerNo].comF) {
        padNo = -1;
    } else {
        padNo = GwPlayer[playerNo].padNo;
    }
    for (i = 0, mainNum = 0; fileTbl[i] >= 0; i++) {
        mainSpr[i] = espEntry(MBBoardDataNumGet(fileTbl[i]), 0x40 - i, 0);
        espAttrSet(mainSpr[i], 9);
        espPosSet(mainSpr[i], 288.0f, 240.0f);
        espDrawNoSet(mainSpr[i], 0x20);
        mainNum++;
    }
    for (i = 0, arrowNum = 0; arrowTbl[i] >= 0; i++) {
        arrowSpr[i] = espEntry(MBBoardDataNumGet(arrowTbl[i]), 0x10 - i, 0);
        espAttrSet(arrowSpr[i], 9);
        espPosSet(arrowSpr[i], 288.0f, 240.0f);
        espDrawNoSet(arrowSpr[i], 0x20);
        arrowNum++;
    }
    if (partnerChars == NULL) {
        for (i = 0; i < num; i++) {
            iconSpr[i] = espEntry(MBBoardDataNumGet(iconTbl[charNo[i]]), 0x20 - i, 0);
            espAttrSet(iconSpr[i], 9);
            espDrawNoSet(iconSpr[i], 0x20);
            iconPos[0][i][0] = basePos[i][0];
            iconPos[0][i][1] = basePos[i][1];
            espPosSet(iconSpr[i], 288.0f + iconPos[0][i][0], 240.0f + iconPos[0][i][1]);
        }
    } else {
        for (i = 0; i < num; i++) {
            iconSpr[i] = espEntry(MBBoardDataNumGet(iconTbl[charNo[i]]), 0x20 - i, 0);
            espAttrSet(iconSpr[i], 9);
            espDrawNoSet(iconSpr[i], 0x20);
            iconPos[0][i][0] = basePos[i][0] + charIcon2Pos[num - 1][i][0];
            iconPos[0][i][1] = basePos[i][1] + charIcon2Pos[num - 1][i][1];
            espPosSet(iconSpr[i], 288.0f + iconPos[0][i][0], 240.0f + iconPos[0][i][1]);
        }
        for (i = 0; i < num; i++) {
            partnerSpr[i] = espEntry(MBBoardDataNumGet(iconTbl[partnerChar[i]]), 0x20 - i, 0);
            espAttrSet(partnerSpr[i], 9);
            espDrawNoSet(partnerSpr[i], 0x20);
            iconPos[1][i][0] = basePos[i][0] + charIcon3Pos[num - 1][i][0];
            iconPos[1][i][1] = basePos[i][1] + charIcon3Pos[num - 1][i][1];
            espPosSet(partnerSpr[i], 288.0f + iconPos[1][i][0], 240.0f + iconPos[1][i][1]);
        }
    }
    for (frame = 1; frame <= 30; frame++) {
        t = (float)(s32)frame / 30.0f;
        scale = t + sin((M_PI * (180.0f * t)) / 180.0);
        for (i = 0; i < mainNum; i++) {
            espScaleSet(mainSpr[i], scale, scale);
        }
        for (i = 0; i < arrowNum; i++) {
            espScaleSet(arrowSpr[i], scale, scale);
            espZRotSet(arrowSpr[i], rot);
        }
        for (i = 0; i < num; i++) {
            espScaleSet(iconSpr[i], scale, scale);
            espPosSet(iconSpr[i], 288.0f + (scale * iconPos[0][i][0]), 240.0f + (scale * iconPos[0][i][1]));
        }
        if (partnerChars != NULL) {
            for (i = 0; i < num; i++) {
                espScaleSet(partnerSpr[i], scale, scale);
                espPosSet(partnerSpr[i], 288.0f + (iconPos[1][i][0] * scale), 240.0f + (iconPos[1][i][1] * scale));
            }
        }
        HuPrcVSleep();
    }
    winId = MBWinCreateHelp(DATANUM(0x1B, 0x41));
    insertMes[0] = 14;
    insertMes[1] = 3;
    insertMes[2] = 0;
    MBTopWinInsertMesSet((u32)insertMes, 0);
    seNo = MBAudFXPlay(0x45A);
    for (frame = 1; frame <= 30; frame++) {
        t = (float)(s32)frame / 30.0f;
        speed = 20.0f * (t * t);
        rot += speed;
        if (rot >= 360.0f) {
            rot -= 360.0f;
        }
        for (i = 0; i < arrowNum; i++) {
            espZRotSet(arrowSpr[i], rot);
        }
        HuPrcVSleep();
    }
    stopFrame = 60.0f + (90.0f * MBCapsuleEffRandF());
    for (frame = 1; frame <= 36000; frame++) {
        rot += speed;
        if (rot >= 360.0f) {
            rot -= 360.0f;
        }
        for (i = 0; i < arrowNum; i++) {
            espZRotSet(arrowSpr[i], rot);
        }
        if (padNo == -1 && (s32)frame >= stopFrame) {
            break;
        }
        if (MBPadBtnDown(playerNo) & 0x100) {
            break;
        }
        HuPrcVSleep();
    }
    if (seNo != -1) {
        MBAudFXStop(seNo);
    }
    seNo = -1;
    MBWinKill(winId);
    if (padNo == -1) {
        decelFrame = 60.0f * (1.0f + (0.3f * MBCapsuleEffRandF()));
    } else {
        if (winner < 0) {
            stopIdx = MBRandMod(num);
        } else {
            stopIdx = winner;
        }
        decelFrame = 60;
        do {
            decelFrame += 2;
            simSpeed = speed;
            simRot = rot;
            while (simSpeed > 0.0f) {
                simSpeed -= 20.0f * (1.0f / decelFrame);
                if (simSpeed < 0.0f) {
                    simSpeed = 0.0f;
                }
                simRot += simSpeed;
                if (simRot >= 360.0f) {
                    simRot -= 360.0f;
                }
            }
            simIdx = (45.0f + simRot) / 90.0f;
            if (simIdx < 0) {
                simIdx += 4;
            } else if (simIdx >= 4) {
                simIdx -= 4;
            }
        } while (simIdx != stopIdx);
        decelFrame = (float)decelFrame + (6.0f * MBCapsuleEffRandF());
    }
    while (speed > 0.0f) {
        speed -= 20.0f * (1.0f / decelFrame);
        if (speed < 0.0f) {
            speed = 0.0f;
        }
        rot += speed;
        if (rot >= 360.0f) {
            rot -= 360.0f;
        }
        for (i = 0; i < arrowNum; i++) {
            espZRotSet(arrowSpr[i], rot);
        }
        HuPrcVSleep();
    }
    MBAudFXPlay(0x42C);
    if (num == 4) {
        result = (45.0f + rot) / 90.0f;
    } else {
        result = rot / 120.0f;
    }
    if (result < 0) {
        result += num;
    } else if (result >= num) {
        result -= num;
    }
    for (frame = 1; frame <= 180; frame += 3) {
        t = (float)(s32)frame / 180.0f;
        scale = 1.0 + (0.3f * sin((M_PI * (3.0f * (360.0f * t))) / 180.0));
        espScaleSet(iconSpr[result], scale, scale);
        if (partnerChars != NULL) {
            espScaleSet(partnerSpr[result], scale, scale);
        }
        HuPrcVSleep();
    }
    for (frame = 1; frame <= 30; frame++) {
        t = (float)(s32)frame / 30.0f;
        scale = cos((M_PI * (90.0f * t)) / 180.0);
        for (i = 0; i < mainNum; i++) {
            espScaleSet(mainSpr[i], scale, scale);
        }
        for (i = 0; i < arrowNum; i++) {
            espScaleSet(arrowSpr[i], scale, scale);
            espZRotSet(arrowSpr[i], rot);
        }
        for (i = 0; i < num; i++) {
            espScaleSet(iconSpr[i], scale, scale);
            espPosSet(iconSpr[i], 288.0f + (scale * iconPos[0][i][0]), 240.0f + (scale * iconPos[0][i][1]));
        }
        if (partnerChars != NULL) {
            for (i = 0; i < num; i++) {
                espScaleSet(partnerSpr[i], scale, scale);
                espPosSet(partnerSpr[i], 288.0f + (iconPos[1][i][0] * scale), 240.0f + (iconPos[1][i][1] * scale));
            }
        }
        HuPrcVSleep();
    }
    for (i = 0; i < mainNum; i++) {
        espKill(mainSpr[i]);
    }
    for (i = 0; i < arrowNum; i++) {
        espKill(arrowSpr[i]);
    }
    for (i = 0; i < num; i++) {
        espKill(iconSpr[i]);
    }
    if (partnerChars != NULL) {
        for (i = 0; i < num; i++) {
            espKill(partnerSpr[i]);
        }
    }
    if (ids != NULL) {
        return ids[result];
    }
    return result;
}

// Picks the player a roulette-style capsule lands on: weighted by coins held (stars-space distance when mode is set).
// Returns the player number of the chosen slot.
s32 MBCapsuleRoulette(s32 playerNo, BOOL threeF, s32 mode)
{
    CAPSULE_ROULETTE_ENTRY entry[8];
    CAPSULE_ROULETTE_ENTRY tmp;
    CAPSULE_ROULETTE_ENTRY *e;
    int ids[8];
    int charNo[8];
    int partnerChar[8];
    float total;
    float pick;
    int num;
    int winner;
    int step;
    int i;
    int j;

    if (threeF) {
        num = 3;
    } else {
        num = 4;
    }
    if (num == 3) {
        for (i = j = 0; i < MBPlayerTurnNum; i++) {
            if (i != CapsulePlayerGrpGet(playerNo)) {
                ids[j] = MBPlayerGrpPlayerGet(i);
                charNo[j] = GwPlayer[ids[j]].charNo;
                if (GWTeamFGet()) {
                    partnerChar[j] = GwPlayer[MBPlayerGrpPlayerGetOther(i)].charNo;
                }
                j++;
            }
        }
    } else {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            ids[i] = MBPlayerGrpPlayerGet(i);
            charNo[i] = GwPlayer[ids[i]].charNo;
            if (GWTeamFGet()) {
                partnerChar[i] = GwPlayer[MBPlayerGrpPlayerGetOther(i)].charNo;
            }
        }
    }
    if (mode) {
        for (i = 0, e = entry; i < num; i++, e++) {
            e->index = i;
            e->player = ids[i];
            step = MBMasuTypeSearch(GwPlayer[e->player].masuId, 7);
            if (step < 500) {
                e->value = MBMasuNumGet() - step;
            } else {
                e->value = MBRandMod(50) + 10;
            }
        }
    } else {
        for (i = 0, e = entry; i < num; i++, e++) {
            e->index = i;
            e->player = ids[i];
            e->value = MBPlayerCoinGet(e->player);
        }
    }
    for (i = 0; i < num; i++) {
        for (j = i + 1; j < num; j++) {
            if (entry[i].value < entry[j].value) {
                tmp = entry[i];
                entry[i] = entry[j];
                entry[j] = tmp;
            }
        }
    }
    for (i = 0, total = 0.0f, e = entry; i < num; i++, e++) {
        total += entry[i].value;
    }
    pick = total * MBCapsuleEffRandF();
    for (i = 0, e = entry; i < num; i++, e++) {
        pick -= e->value;
        if (pick <= 0.0f) {
            break;
        }
    }
    if (i < num) {
        winner = e->index;
    } else {
        winner = -1;
    }
    if (!GWTeamFGet()) {
        return CapsuleRouletteMain(playerNo, num, ids, winner, NULL, NULL, NULL, charNo, NULL);
    }
    return CapsuleRouletteMain(playerNo, num, ids, winner, NULL, NULL, NULL, charNo, partnerChar);
}

// Human selection uses the signed heading difference to choose a route near the stick angle.
static float AngleSumWrap(float targetAngle, float stickAngle)
{
    float result;

    if (targetAngle >= 360.0f) {
        targetAngle -= 360.0f;
    } else if (targetAngle < 0.0f) {
        targetAngle += 360.0f;
    }
    if (stickAngle >= 360.0f) {
        stickAngle -= 360.0f;
    } else if (stickAngle < 0.0f) {
        stickAngle += 360.0f;
    }
    result = targetAngle - stickAngle;
    if (result <= -180.0f) {
        result += 360.0f;
    } else if (result >= 180.0f) {
        result -= 360.0f;
    }
    return result;
}

// Converts a route heading through the current camera rotation for human stick selection.
static float CameraXZAngleGet(float angle)
{
    MBCAMERA *cameraP = MBCameraGet();
    Mtx cameraRotation;
    HuVecF heading;

    mtxRot(cameraRotation, cameraP->rot.x, cameraP->rot.y, cameraP->rot.z);
    heading.x = sin(M_PI * angle / 180.0);
    heading.y = 0.0f;
    heading.z = cos(M_PI * angle / 180.0);
    PSMTXMultVec(cameraRotation, &heading, &heading);
    return (180.0 * (atan2(heading.x, heading.z) / M_PI));
}


// Computer capsule decisions attach a scripted left/right choice hook to the current board window.
void ComEraseChoiceSet(s32 choice)
{
    ComEraseChoice = choice;
    MBTopWinComKeyHookSet(ComEraseComKeyHook);
}

// The board window invokes this hook to queue the computer player's choice steps and A confirmation.
static void ComEraseComKeyHook(void)
{
    s32 key[8];
    s32 playerNo;
    s32 i;
    s32 padNo;
    s16 time;
    s32 keyValue;

    key[0] = key[1] = key[2] = key[3] = 0;
    playerNo = GwSystem.turnPlayerNo;
    padNo = GwPlayer[playerNo].padNo;
    time = GWComKeyDelayGet();
    if (ComEraseChoice >= 0) {
        keyValue = PAD_BUTTON_RIGHT;
    } else {
        keyValue = PAD_BUTTON_LEFT;
    }
    key[padNo] = keyValue;
    for (i = 0; i < abs(ComEraseChoice); i++) {
        key[padNo] = keyValue;
        HuWinComKeyWait(key[0], key[1], key[2], key[3], time);
    }
    key[padNo] = PAD_BUTTON_A;
    HuWinComKeyWait(key[0], key[1], key[2], key[3], time);
}

static float capsuleTime[8];
static float capsuleBezierX[8];
static float capsuleBezierY[8];
static float capsuleBezierZ[8];

// Throw-path setup solves smooth cubic coefficients for one axis, with zero end curvature.
static inline void CalcThrowCameraParam(float *pos, float *paramOut, float *paramIn, int num)
{
    int i;
    float delta[8];
    float speed[8];

    paramOut[0] = 0;
    paramOut[num - 1] = 0;
    for (i = 0; i < num - 1; i++) {
        delta[i] = paramIn[i + 1] - paramIn[i];
        speed[i + 1] = (pos[i + 1] - pos[i]) / delta[i];
    }
    paramOut[1] = (speed[2] - speed[1]) - (delta[0] * paramOut[0]);
    speed[1] = 2 * (paramIn[2] - paramIn[0]);
    for (i = 1; i < num - 2; i++) {
        double t = delta[i] / speed[i];

        paramOut[i + 1] = (speed[i + 2] - speed[i + 1]) - (paramOut[i] * t);
        speed[i + 1] = (2 * (paramIn[i + 2] - paramIn[i])) - (delta[i] * t);
    }
    paramOut[num - 2] -= delta[num - 2] * paramOut[num - 1];
    for (i = num - 2; i > 0; i--) {
        paramOut[i] = (paramOut[i] - (delta[i] * paramOut[i + 1])) / speed[i];
    }
}

// A candidate throw path prepares the shared interpolation coefficients for all three axes.
// Point spacing uses only X and Y distances, even when Z changes along the throw.
static void CapsuleCameraSet(float *x, float *y, float *z, int num)
{
    int i;
    float dx;
    float dy;

    capsuleTime[0] = 0;
    for (i = 1; i < num; i++) {
        dx = x[i] - x[i - 1];
        dy = y[i] - y[i - 1];
        capsuleTime[i] = capsuleTime[i - 1] + sqrt((dx * dx) + (dy * dy));
    }
    for (i = 1; i < num; i++) {
        capsuleTime[i] /= capsuleTime[num - 1];
    }
    CalcThrowCameraParam(x, capsuleBezierX, capsuleTime, num);
    CalcThrowCameraParam(y, capsuleBezierY, capsuleTime, num);
    CalcThrowCameraParam(z, capsuleBezierZ, capsuleTime, num);
}

// Path search and flight playback evaluate the prepared throw curve at fraction t.
static void CapsuleCameraCalc(float t, float *x, float *y, float *z, HuVecF *out, int num)
{
    int lowX;
    int midX;
    int highX;
    int lowY;
    int midY;
    int highY;
    int lowZ;
    int midZ;
    int highZ;
    float spanX;
    float relX;
    float spanY;
    float relY;
    float spanZ;
    float relZ;
    float outX;
    float outY;
    float outZ;

    lowX = 0;
    highX = num - 1;
    while (lowX < highX) {
        midX = (lowX + highX) / 2;
        if (capsuleTime[midX] < t) {
            lowX = midX + 1;
        } else {
            highX = midX;
        }
    }
    if (lowX > 0) {
        lowX--;
    }
    spanX = capsuleTime[lowX + 1] - capsuleTime[lowX];
    relX = t - capsuleTime[lowX];
    outX = x[lowX] + (relX *
        ((relX * ((3.0f * capsuleBezierX[lowX]) +
            ((relX * (capsuleBezierX[lowX + 1] - capsuleBezierX[lowX])) /
                spanX))) +
            (((x[lowX + 1] - x[lowX]) / spanX) -
                (spanX * ((2.0f * capsuleBezierX[lowX]) +
                    capsuleBezierX[lowX + 1])))));
    out->x = outX;

    lowY = 0;
    highY = num - 1;
    while (lowY < highY) {
        midY = (lowY + highY) / 2;
        if (capsuleTime[midY] < t) {
            lowY = midY + 1;
        } else {
            highY = midY;
        }
    }
    if (lowY > 0) {
        lowY--;
    }
    spanY = capsuleTime[lowY + 1] - capsuleTime[lowY];
    relY = t - capsuleTime[lowY];
    outY = y[lowY] + (relY *
        ((relY * ((3.0f * capsuleBezierY[lowY]) +
            ((relY * (capsuleBezierY[lowY + 1] - capsuleBezierY[lowY])) /
                spanY))) +
            (((y[lowY + 1] - y[lowY]) / spanY) -
                (spanY * ((2.0f * capsuleBezierY[lowY]) +
                    capsuleBezierY[lowY + 1])))));
    out->y = outY;

    lowZ = 0;
    highZ = num - 1;
    while (lowZ < highZ) {
        midZ = (lowZ + highZ) / 2;
        if (capsuleTime[midZ] < t) {
            lowZ = midZ + 1;
        } else {
            highZ = midZ;
        }
    }
    if (lowZ > 0) {
        lowZ--;
    }
    spanZ = capsuleTime[lowZ + 1] - capsuleTime[lowZ];
    relZ = t - capsuleTime[lowZ];
    outZ = z[lowZ] + (relZ *
        ((relZ * ((3.0f * capsuleBezierZ[lowZ]) +
            ((relZ * (capsuleBezierZ[lowZ + 1] - capsuleBezierZ[lowZ])) /
                spanZ))) +
            (((z[lowZ + 1] - z[lowZ]) / spanZ) -
                (spanZ * ((2.0f * capsuleBezierZ[lowZ]) +
                    capsuleBezierZ[lowZ + 1])))));
    out->z = outZ;
}


void MBCapsuleCameraSet(Vec *start, Vec *camEnd, Vec *end)
{
    float x[3];
    float y[3];
    float z[3];

    x[0] = start->x;
    x[1] = camEnd->x;
    x[2] = end->x;
    y[0] = start->y;
    y[1] = camEnd->y;
    y[2] = end->y;
    z[0] = start->z;
    z[1] = camEnd->z;
    z[2] = end->z;
    CapsuleCameraSet(x, y, z, 3);
}

void MBCapsuleCameraCalc(float t, Vec *start, Vec *camEnd, Vec *end, HuVecF *out)
{
    float x[3];
    float y[3];
    float z[3];

    x[0] = start->x;
    x[1] = camEnd->x;
    x[2] = end->x;
    y[0] = start->y;
    y[1] = camEnd->y;
    y[2] = end->y;
    z[0] = start->z;
    z[1] = camEnd->z;
    z[2] = end->z;
    CapsuleCameraCalc(t, x, y, z, out, 3);
}


static void CapsuleColInt(void)
{
    int boardNo = GWBoardNoGet();

    if (capsuleColMdl != -1) {
        capsuleColMdlId = MBModelIDGet(capsuleColMdl);
    }
}

static BOOL CapsuleColCheck(HuVecF *posA, HuVecF *posB, HuVecF *out)
{
    HSF_FACE *faceP;
    HSF_DATA *hsfP;
    HSF_BUFFER *faceBufP;
    HSF_BUFFER *vtxBufP;
    BOOL quadF;
    int i;
    int j;
    HU3D_MODEL *modelP;
    float dot;
    float dotEdge;
    float dotA;
    float dotB;
    float invDotA;
    float scale;
    HuVecF faceVtx[4];
    HuVecF faceNorm;
    HuVecF faceCA;
    HuVecF faceBA;
    HuVecF faceBAQuad;
    HuVecF faceCAQuad;
    HuVecF faceNormQuad;
    HuVecF dir;
    HuVecF outPos;
    HuVecF dotVec;
    float mag;
    int temp;

    quadF = FALSE;
    temp = 0;
    if (capsuleColMdlId == -1) {
        return FALSE;
    }
    modelP = &Hu3DData[capsuleColMdlId];
    hsfP = modelP->hsf;
    faceBufP = hsfP->face;
    vtxBufP = hsfP->vertex;
    PSVECSubtract(posA, posB, &dir);
    if (PSVECMag(&dir) <= 0.0f) {
        return FALSE;
    }
    PSVECNormalize(&dir, &dir);
    mag = PSVECMag(&dir);
    for (i = 0; i < hsfP->faceNum; i++, faceBufP++) {
        faceP = faceBufP->data;
        for (j = 0; j < faceBufP->count; j++, faceP++) {
            switch (faceP->type & 0x7) {
            case 0:
                quadF = TRUE;
                break;

            case 1:
                quadF = TRUE;
                break;

            case 2:
                quadF = FALSE;
                faceVtx[0] =
                    *(vtxBufP->positions + faceP->index[0].vertex);
                faceVtx[1] =
                    *(vtxBufP->positions + faceP->index[1].vertex);
                faceVtx[2] =
                    *(vtxBufP->positions + faceP->index[2].vertex);
                break;

            case 3:
                quadF = TRUE;
                break;

            default:
                break;
            }
            if (!quadF) {
                PSVECSubtract(&faceVtx[1], &faceVtx[0], &faceBAQuad);
                PSVECSubtract(&faceVtx[2], &faceVtx[0], &faceCAQuad);
                PSVECCrossProduct(&faceBAQuad, &faceCAQuad, &faceNormQuad);
                if (PSVECMag(&faceNormQuad) > 0.0f) {
                    PSVECNormalize(&faceNormQuad, &faceNormQuad);
                }
                dot = -PSVECDotProduct(&faceNormQuad, &faceVtx[0]);
                dotA = (faceNormQuad.x * posA->x)
                    + (faceNormQuad.y * posA->y)
                    + (faceNormQuad.z * posA->z) + dot;
                dotB = (faceNormQuad.x * posB->x)
                    + (faceNormQuad.y * posB->y)
                    + (faceNormQuad.z * posB->z) + dot;
                if (dotA * dotB > 0) {
                    continue;
                }
                invDotA = -((faceNormQuad.x * posA->x)
                    + (faceNormQuad.y * posA->y)
                    + (faceNormQuad.z * posA->z) + dot);
                dotEdge = (faceNormQuad.x * dir.x)
                    + (faceNormQuad.y * dir.y)
                    + (faceNormQuad.z * dir.z);
                if (dotEdge != 0.0f) {
                    scale = invDotA / dotEdge;
                    PSVECScale(&dir, &outPos, scale);
                    PSVECAdd(&outPos, posA, &outPos);
                    *out = outPos;
                    PSVECSubtract(&faceVtx[1], &faceVtx[0], &faceBA);
                    PSVECSubtract(&outPos, &faceVtx[0], &faceCA);
                    PSVECCrossProduct(&faceBA, &faceCA, &faceNorm);
                    dotVec.x = PSVECDotProduct(&faceNormQuad, &faceNorm);
                    PSVECSubtract(&faceVtx[2], &faceVtx[1], &faceBA);
                    PSVECSubtract(&outPos, &faceVtx[1], &faceCA);
                    PSVECCrossProduct(&faceBA, &faceCA, &faceNorm);
                    dotVec.y = PSVECDotProduct(&faceNormQuad, &faceNorm);
                    PSVECSubtract(&faceVtx[0], &faceVtx[2], &faceBA);
                    PSVECSubtract(&outPos, &faceVtx[2], &faceCA);
                    PSVECCrossProduct(&faceBA, &faceCA, &faceNorm);
                    dotVec.z = PSVECDotProduct(&faceNormQuad, &faceNorm);
                    if (dotVec.x > 0 && dotVec.y > 0 && dotVec.z > 0) {
                        return TRUE;
                    }
                    if (dotVec.x < 0 && dotVec.y < 0 && dotVec.z < 0) {
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

static GXColor capsuleCrackEffColor = { 0, 0, 0, 0 };


static void CapsuleColKill(void)
{
    capsuleColMdlId = -1;
}

static BOOL CapsuleColMain(int playerNo, HuVecF *posA, HuVecF *posB, HuVecF *out)
{
    static HuVecF colVtx[18] = {
        { -0.5f, 0.0f, 0.5f }, { -0.5f, 1.0f, 0.5f }, { 0.5f, 1.0f, 0.5f },
        { -0.5f, 0.0f, 0.5f }, { 0.5f, 1.0f, 0.5f }, { 0.5f, 0.0f, 0.5f },
        { 0.5f, 0.0f, 0.5f }, { 0.5f, 1.0f, 0.5f }, { 0.0f, 1.0f, -0.5f },
        { 0.5f, 0.0f, 0.5f }, { 0.0f, 1.0f, -0.5f }, { 0.0f, 0.0f, -0.5f },
        { 0.0f, 0.0f, -0.5f }, { 0.0f, 1.0f, -0.5f }, { -0.5f, 1.0f, 0.5f },
        { 0.0f, 0.0f, -0.5f }, { -0.5f, 1.0f, 0.5f }, { -0.5f, 0.0f, 0.5f },
    };

    static HuVec2f colSize[15] = {
        { 100.0f, 175.0f }, { 100.0f, 200.0f }, { 110.0f, 220.0f }, { 100.0f, 175.0f }, { 175.0f, 175.0f },
        { 110.0f, 220.0f }, { 200.0f, 260.0f }, { 100.0f, 150.0f }, { 175.0f, 175.0f }, { 100.0f, 150.0f },
        { 100.0f, 175.0f }, { 100.0f, 175.0f }, { 150.0f, 125.0f }, { 150.0f, 125.0f }, { 150.0f, 125.0f },
    };
    HuVecF faceVtx[4];
    HuVecF edgeNorm;
    HuVecF edgeCA;
    HuVecF edgeBA;
    HuVecF faceBA;
    HuVecF faceCA;
    HuVecF faceNorm;
    HuVecF dir;
    HuVecF outPos;
    HuVecF playerPos;
    float dot;
    float dotEdge;
    float dotA;
    float dotB;
    float invDotA;
    float scale;
    float mag;
    float dotVec[3];
    BOOL partyF;
    int i;
    int j;
    int temp;
    int temp2;

    temp = 0;
    temp2 = 0;
    PSVECSubtract(posA, posB, &dir);
    if (PSVECMag(&dir) <= 0.0f) {
        return FALSE;
    }
    PSVECNormalize(&dir, &dir);
    mag = PSVECMag(&dir);
    for (i = 0; i < MBPlayerNum; i++) {
        if (i == playerNo ||
            !MBPlayerDispGet(i)) {
            continue;
        }
        MBPlayerPosGet(i, &playerPos);
        for (j = 0; j < 6; j++) {
            faceVtx[0].x = colVtx[j * 3].x *
                colSize[GwPlayer[i].charNo].x;
            faceVtx[0].y = colVtx[j * 3].y *
                colSize[GwPlayer[i].charNo].y;
            faceVtx[0].z = colVtx[j * 3].z *
                colSize[GwPlayer[i].charNo].x;
            faceVtx[1].x = colVtx[j * 3 + 1].x *
                colSize[GwPlayer[i].charNo].x;
            faceVtx[1].y = colVtx[j * 3 + 1].y *
                colSize[GwPlayer[i].charNo].y;
            faceVtx[1].z = colVtx[j * 3 + 1].z *
                colSize[GwPlayer[i].charNo].x;
            faceVtx[2].x = colVtx[j * 3 + 2].x *
                colSize[GwPlayer[i].charNo].x;
            faceVtx[2].y = colVtx[j * 3 + 2].y *
                colSize[GwPlayer[i].charNo].y;
            faceVtx[2].z = colVtx[j * 3 + 2].z *
                colSize[GwPlayer[i].charNo].x;
            PSVECAdd(&faceVtx[0], &playerPos, &faceVtx[0]);
            PSVECAdd(&faceVtx[1], &playerPos, &faceVtx[1]);
            PSVECAdd(&faceVtx[2], &playerPos, &faceVtx[2]);
            PSVECSubtract(&faceVtx[1], &faceVtx[0], &faceBA);
            PSVECSubtract(&faceVtx[2], &faceVtx[0], &faceCA);
            PSVECCrossProduct(&faceBA, &faceCA, &faceNorm);
            if (PSVECMag(&faceNorm) > 0.0f) {
                PSVECNormalize(&faceNorm, &faceNorm);
            }
            dot = -PSVECDotProduct(&faceNorm, &faceVtx[0]);
            dotA = (faceNorm.x * posA->x) +
                (faceNorm.y * posA->y) + (faceNorm.z * posA->z) + dot;
            dotB = (faceNorm.x * posB->x) +
                (faceNorm.y * posB->y) + (faceNorm.z * posB->z) + dot;
            if (dotA * dotB > 0.0f) {
                continue;
            }
            invDotA = -((faceNorm.x * posA->x) +
                (faceNorm.y * posA->y) + (faceNorm.z * posA->z) + dot);
            dotEdge = (faceNorm.x * dir.x) +
                (faceNorm.y * dir.y) + (faceNorm.z * dir.z);
            if (dotEdge == 0.0f) {
                continue;
            }
            scale = invDotA / dotEdge;
            PSVECScale(&dir, &outPos, scale);
            PSVECAdd(&outPos, posA, &outPos);
            *out = outPos;
            PSVECSubtract(&faceVtx[1], &faceVtx[0], &edgeBA);
            PSVECSubtract(&outPos, &faceVtx[0], &edgeCA);
            PSVECCrossProduct(&edgeBA, &edgeCA, &edgeNorm);
            dotVec[0] = PSVECDotProduct(&faceNorm, &edgeNorm);
            PSVECSubtract(&faceVtx[2], &faceVtx[1], &edgeBA);
            PSVECSubtract(&outPos, &faceVtx[1], &edgeCA);
            PSVECCrossProduct(&edgeBA, &edgeCA, &edgeNorm);
            dotVec[1] = PSVECDotProduct(&faceNorm, &edgeNorm);
            PSVECSubtract(&faceVtx[0], &faceVtx[2], &edgeBA);
            PSVECSubtract(&outPos, &faceVtx[2], &edgeCA);
            PSVECCrossProduct(&edgeBA, &edgeCA, &edgeNorm);
            dotVec[2] = PSVECDotProduct(&faceNorm, &edgeNorm);
            if (dotVec[0] > 0.0f && dotVec[1] > 0.0f && dotVec[2] > 0.0f) {
                return TRUE;
            }
            if (dotVec[0] < 0.0f && dotVec[1] < 0.0f && dotVec[2] < 0.0f) {
                return TRUE;
            }
        }
    }
    return FALSE;
}
