/* Board pause configuration menu: the eight option panels, the controller (CPU/human) assignment
 * screen, the cursor, and the framebuffer copy drawn behind the menu. */
#include "dolphin.h"
#include "humath.h"
#include "string.h"

#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"

#include "game/board/model.h"

#define PAUSE_MENU_NUM 8
#define PAUSE_MENU_MOVE_TIME 15

#define PAUSE_BTN_A 0x100
#define PAUSE_BTN_B 0x200

typedef struct PauseMenu_s {
    /* 0x00 */ s32 index;
    /* 0x04 */ s32 optionIndex; /* selected choice, also the sprite bank */
    /* 0x08 */ s32 optionCount; /* number of banks in the panel's animation */
    /* 0x0C */ HuVecF pos;
    /* 0x18 */ HuVecF posTarget;
    /* 0x24 */ HuVecF posStart;
    /* 0x30 */ float scale;
    /* 0x34 */ float scaleTarget;
    /* 0x38 */ float scaleStart;
    /* 0x3C */ s16 time;
    /* 0x3E */ s16 maxTime; /* nonzero while sliding */
    /* 0x40 */ s16 scaleTime;
    /* 0x42 */ s16 scaleMaxTime; /* nonzero while resizing */
    /* 0x44 */ s16 flipTime;
    /* 0x46 */ s16 flipMaxTime; /* nonzero while the choice flip plays */
    /* 0x48 */ s16 grpId; /* sprite group, -1 when absent */
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 available; /* zero draws the batsu mark and blocks selection */
} PAUSE_MENU;

typedef struct PausePadEnt_s {
    /* 0x0 */ s8 padNo;
    /* 0x1 */ s8 padErr; /* controller error status at the last confirm */
    /* 0x2 */ s8 player; /* -1 when this half of the slot is unused */
    /* 0x3 */ u8 diff; /* 0 human, 1-4 CPU difficulty + 1 */
    /* 0x4 */ s16 time;
    /* 0x6 */ s16 maxTime;
    /* 0x8 */ s16 arrowTime;
    /* 0xA */ s16 arrowOn;
} PAUSE_PAD_ENT;

typedef struct PausePad_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 tagF; /* two players share this slot */
    /* 0x08 */ s32 unk8;
    /* 0x0C */ PAUSE_PAD_ENT ent[2];
    /* 0x24 */ HuVecF pos;
    /* 0x30 */ HuVecF posTarget;
    /* 0x3C */ HuVecF posStart;
    /* 0x48 */ s16 time;
    /* 0x4A */ s16 maxTime;
    /* 0x4C */ s16 grpId;
    /* 0x4E */ s16 unk4E;
} PAUSE_PAD;

typedef struct PauseCursor_s {
    /* 0x00 */ s32 activeF;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s16 unkC[6];
    /* 0x18 */ s16 time;
    /* 0x1A */ s16 maxTime;
    /* 0x1C */ s16 grpId;
    /* 0x1E */ u8 unk1E[0x60 - 0x1E];
} PAUSE_CURSOR;

typedef struct PauseWork_s {
    /* 0x00 */ s32 playerNo;
    /* 0x04 */ s32 cursorPos; /* highlighted panel, -1 before the first selection */
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 activeF;
    /* 0x14 */ s32 menuEntered;
    /* 0x18 */ s32 exitF;
    /* 0x1C */ s32 helpWinNo; /* help window under the panels */
    /* 0x20 */ s32 mesWinNo; /* message window for the highlighted panel */
    /* 0x24 */ s32 winNo[4]; /* per-player help windows on the assignment screen */
    /* 0x34 */ ANIMDATA *charAnim[8];
    /* 0x54 */ s32 winGrpId; /* player icon group beside the help windows */
    /* 0x58 */ ANIMDATA *batsuAnim;
    /* 0x5C */ ANIMDATA *arrowAnim;
    /* 0x60 */ OMOBJ *obj;
    /* 0x64 */ PAUSE_MENU menu[PAUSE_MENU_NUM];
    /* 0x304 */ PAUSE_PAD pad[4];
    /* 0x444 */ PAUSE_CURSOR cursor;
} PAUSE_WORK;

extern HUPROCESS *MBMainProc;
extern OMOBJMAN *MBObjMan;
extern s32 MBPlayerNum;
extern s32 MBPlayerTurnNum;

void *MBDataRead(u32 dataNum, int heap);
void *MBMallocFlush(s32 size);
s32 MBPlayerGrpFindPlayer(s32 grp, s16 index);
MBMODELID MBPlayerModelGet(int playerNo);
void MBPosNormto2D(HuVecF *src, HuVecF *dst);
int MBAudFXPlay(int seId);
void MBWipeFadeOut(void);
void MBSingleQuit(void);
BOOL GWSaveFlagGet(int flag);
void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime);
void OSReport(const char *msg, ...);

int MBWinCreate(int type, u32 mesNo, int posNo);
int MBWinCreateHelp(u32 mesNo);
int MBWinCreateChoice(int type, u32 mesNo, int posNo, int choice);
void MBWinKill(s16 winId);
void MBWinWait(s16 winId);
void MBWinPause(s16 winId);
void MBWinPriSet(s16 winId, s16 pri);
void MBWinPlayerDisable(s16 winId, s32 player);
void MBWinMesSpeedSet(s16 winId, s16 speed);
void MBWinAttrReset(s16 winId, u32 attr);
int MBWinChoiceGet(s16 winId);
void MBWinInsertMesSet(s16 winId, u32 mesNo, int no);
void MBWinPosGet(s16 winId, HuVec2f *pos);
void MBWinCenterGet(s16 winId, HuVec2f *pos);
void MBWinPosSet(s16 winId, s16 x, s16 y);

static void PauseConfigDestroy(void);
static void PauseConfig(void);
static void PauseConfigObjUpdate(OMOBJ *obj);
static void PauseConfigReset(void);
static void PauseConfigWait(void);
static void PauseConfigOpen(void);
static void PauseConfigCenter(int center);
static void PauseConfigMain(void);
static BOOL PauseConfigQuit(void);
static void PauseConfigMesSet(int menuNo);
static void PauseConfigWinReset(int mode);
static void PauseConfigHelpMesSet(int helpNo);
static void PauseConfigSaveRead(void);
static void PauseConfigSaveWrite(void);
static void PausePadConfigCreate(int slot);
static void PausePadConfigPosSet(int col, float scale, HuVecF *pos);
static void PausePadConfigDiffSprSet(int slot, int col, int diff);
static void PausePadConfigOpen(void);
static void PausePadConfigClose(int center);
static void PausePadConfigMain(int padNo);
static void PauseCursorCreate(void);
static void PauseCursorKill(void);
static void PauseCursorTypeSet(int type);
static void PauseCursorPosNextSet(int menuNo, int mask);
static void PausePadCursorPosNextSet(int row, int col, int mask);
static void PauseDispCopyDraw(HU3D_MODEL *modelP, Mtx *mtx);

static s32 PauseCharFile[15] = {
    0x000800BB, 0x000800BC, 0x000800BD, 0x000800BE, 0x000800BF,
    0x000800C0, 0x000800C1, 0x000800C2, 0x000800C3, 0x000800C4,
    0x000800C5, 0x000800C6, 0x000800C6, 0x000800C6, 0x000800C6
};
static s32 MesSpeedValueTbl[4] = { 2, 1, 0, 0 };
static s32 MicValueTbl[3] = { 1, 2, 0 };
static s16 PauseCursorPos[8][2] = {
    { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 },
    { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }
};
static s32 PauseConfigFile[8][2] = {
    { 0x000A0019, 0x000A001A }, { 0x000A001B, 0x000A001C },
    { 0x000A001D, 0x000A001E }, { 0x000A001F, 0x000A0020 },
    { 0x000A0021, 0x000A0022 }, { 0x000A0023, 0x000A0024 },
    { 0x000A0025, 0x000A0026 }, { 0x000A0027, 0x000A0028 }
};
/* Choice counts per panel, then the choice index that shows the batsu mark (-1 never). */
/* Choice count per panel (unused: the count comes from the label animation's banks). */
static s16 PauseOptionNumTbl[8] = { 1, 2, 2, 5, 2, 3, 3, 1 };
/* Choice index that shows the batsu mark, -1 for none. */
static s16 PauseBatsuTbl[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static u32 PauseConfgMes[8][5] = {
    { 0x000D001B, 0x000D0001, 0x000D0002, 0, 0 },
    { 0x000D0003, 0x000D0004, 0, 0, 0 },
    { 0x000D0005, 0x000D0006, 0, 0, 0 },
    { 0x000D0007, 0x000D0008, 0x000D0009, 0x000D000A, 0x000D0017 },
    { 0x000D000B, 0x000D000C, 0, 0, 0 },
    { 0x000D000F, 0x000D000E, 0x000D000D, 0, 0 },
    { 0x000D0010, 0x000D0012, 0x000D0011, 0, 0 },
    { 0x000D0013, 0, 0, 0, 0 }
};

static PAUSE_WORK PauseWork;
static BOOL PlayerDispF[8];

static s16 playerOfsYTbl[4] = { 12, 12, 0, 0 };

static s32 PauseDestroyF;
static s32 PauseQuitF;
static void *PauseDispCopyBuf;
static s32 PauseDispCopyF;
static s32 PauseDispCopyModel;
static s32 PauseMicEnable;
static s32 PausePadConfigEnableF;
static HUPROCESS *PauseConfigProc;

#define W PauseWork

static inline void *PauseDataRead(u32 dataNum)
{
    return MBDataRead(dataNum, 2);
}

static inline BOOL PauseTeamModeGet(void)
{
    return GWTeamFGet() && GwSystem.team;
}

/* Starts the config menu process and blocks until its destructor has run. Returns nonzero if the
 * player chose to quit the board. */
BOOL MBPauseConfig(s32 playerNo)
{
    PauseDestroyF = 0;
    PauseQuitF = 0;
    memset(&W, 0, sizeof(PAUSE_WORK));
    W.helpWinNo = W.mesWinNo = -1;
    W.winNo[0] = W.winNo[1] = -1;
    W.winNo[2] = W.winNo[3] = -1;
    W.winGrpId = -1;
    W.playerNo = playerNo;
    W.cursorPos = -1;
    PauseConfigSaveRead();
    PauseConfigProc = HuPrcChildCreate(PauseConfig, 0x2012, 0x3800, 0, MBMainProc);
    HuPrcSetStat(PauseConfigProc, 0xC);
    HuPrcDestructorSet2(PauseConfigProc, PauseConfigDestroy);
    while (PauseDestroyF == 0) {
        HuPrcVSleep();
    }
    PauseConfigSaveWrite();
    return PauseQuitF;
}

static void PauseConfigDestroy(void)
{
    int i;
    PAUSE_MENU *menu;

    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        if (menu->grpId >= 0) {
            HuSprGrpKill(menu->grpId);
            menu->grpId = -1;
        }
        menu->index = -1;
    }
    PauseConfigWinReset(0);
    if (W.winGrpId >= 0) {
        HuSprGrpKill(W.winGrpId);
        W.winGrpId = -1;
    }
    for (i = 0; i < 8; i++) {
        if (W.charAnim[i]) {
            HuSprAnimKill(W.charAnim[i]);
            W.charAnim[i] = NULL;
        }
    }
    HuSprAnimKill(W.batsuAnim);
    HuSprAnimKill(W.arrowAnim);
    if (W.obj) {
        omDelObjEx(MBObjMan, W.obj);
        W.obj = NULL;
    }
    PauseConfigProc = NULL;
    PauseDestroyF = 1;
}

/* Process body: loads the sprite data, runs the menu, then tears down its UI. */
static void PauseConfig(void)
{
    int i;

    W.batsuAnim = HuSprAnimRead(PauseDataRead(0xA0029));
    HuSprAnimLock(W.batsuAnim);
    W.arrowAnim = HuSprAnimRead(PauseDataRead(0xA0032));
    HuSprAnimLock(W.arrowAnim);
    for (i = 0; i < MBPlayerNum; i++) {
        W.charAnim[i] = HuSprAnimRead(PauseDataRead(PauseCharFile[GwPlayer[i].charNo]));
        HuSprAnimLock(W.charAnim[i]);
    }
    W.obj = omAddObjEx(MBObjMan, 0, 0, 0, -1, PauseConfigObjUpdate);
    omSetStatBit(W.obj, 0xA0);
    PauseCursorCreate();
    PauseConfigReset();
    PauseConfigMain();
    if (W.mesWinNo >= 0) {
        MBWinKill(W.mesWinNo);
        W.mesWinNo = -1;
    }
    PauseConfigHelpMesSet(-1);
    PauseCursorKill();
    W.menuEntered = 0;
    HuPrcEnd();
}

/* Normalised screen position of a panel from its grid cell. */
static void PauseMenuPosGet(int menuNo, HuVecF *pos)
{
    pos->x = -0.7f + 0.46666667f * (float)PauseCursorPos[menuNo][0];
    pos->y = 0.6f - 0.55f * (float)PauseCursorPos[menuNo][1];
    pos->z = -500.0f;
}

static inline void PauseMenuBankSet(int menuNo, int option)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    menu->optionIndex = option;
    HuSprBankSet(menu->grpId, 0, option);
    HuSprBankSet(menu->grpId, 1, option);
}

static void PauseMenuCreate(int menuNo)
{
    PAUSE_MENU *menu;
    int grpId;
    int j;
    ANIMDATA *anim;
    int available;
    int option;

    menu = &W.menu[menuNo];
    available = menu->available;
    option = menu->optionIndex;
    memset(menu, 0, sizeof(PAUSE_MENU));
    menu->index = menuNo;
    menu->available = available;
    menu->optionIndex = option;
    menu->scale = menu->scaleTarget = menu->scaleStart = 0.85f;
    menu->grpId = grpId = HuSprGrpCreate(3);
    HuSprGrpMemberSet(grpId, 0,
        HuSprCreate(HuSprAnimRead(PauseDataRead(PauseConfigFile[menuNo][0])), menuNo * 4 + 0x67, 0));
    anim = HuSprAnimRead(PauseDataRead(PauseConfigFile[menuNo][1]));
    HuSprGrpMemberSet(grpId, 1, HuSprCreate(anim, menuNo * 4 + 0x66, 0));
    HuSprPosSet(grpId, 1, 0.0f, 36.0f);
    HuSprGrpMemberSet(grpId, 2, HuSprCreate(W.batsuAnim, menuNo * 4 + 0x65, 0));
    for (j = 0; j < 3; j++) {
        HuSprAttrSet(grpId, j, HUSPR_ATTR_LINEAR);
    }
    HuSprAttrSet(grpId, 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(grpId, 2, HUSPR_ATTR_DISPOFF);
    menu->optionCount = anim->bankNum;
    PauseMenuBankSet(menuNo, menu->optionIndex);
}

/* Per-frame animation of the panels, the assignment slots, and the cursor glow. */
static void PauseConfigObjUpdate(OMOBJ *obj)
{
    static u8 colorTbl[3][4] = {
        { 0xE4, 0xBA, 0xFF, 0x00 },
        { 0xA9, 0x26, 0xFF, 0x00 },
        { 0xE4, 0xBA, 0xFF, 0x00 }
    };
    PAUSE_MENU *menu;
    PAUSE_PAD *pad;
    PAUSE_PAD_ENT *ent;
    PAUSE_CURSOR *cursor;
    HuVecF tmp;
    HuVecF pos2D;
    GXColor color;
    float t;
    float s;
    float arrowScale;
    int i;
    int j;

    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        if (menu->grpId <= 0) {
            continue;
        }
        if (menu->maxTime != 0) {
            menu->time++;
            if (menu->time < menu->maxTime) {
                t = (float)menu->time / (float)menu->maxTime;
            } else {
                menu->time = menu->maxTime = 0;
                menu->posStart = menu->posTarget;
                t = 1.0f;
            }
            PSVECSubtract(&menu->posTarget, &menu->posStart, &tmp);
            PSVECScale(&tmp, &tmp, t);
            PSVECAdd(&menu->posStart, &tmp, &menu->pos);
            menu->pos.z = -500.0f;
        }
        MBPosNormto2D(&menu->pos, &pos2D);
        HuSprGrpPosSet(menu->grpId, pos2D.x, pos2D.y);
        if (menu->scaleMaxTime != 0) {
            menu->scaleTime++;
            if (menu->scaleTime < menu->scaleMaxTime) {
                t = (float)menu->scaleTime / (float)menu->scaleMaxTime;
            } else {
                menu->scaleTime = menu->scaleMaxTime = 0;
                menu->scaleStart = menu->scaleTarget;
                t = 1.0f;
            }
            menu->scale = menu->scaleStart + t * (menu->scaleTarget - menu->scaleStart);
        }
        HuSprGrpScaleSet(menu->grpId, menu->scale, menu->scale);
        if (menu->flipMaxTime != 0) {
            menu->flipTime++;
            if (menu->flipTime < menu->flipMaxTime) {
                t = (float)menu->flipTime / (float)menu->flipMaxTime;
            } else {
                menu->flipTime = menu->flipMaxTime = 0;
                t = 1.0f;
            }
            s = 1.5f - 0.5f * t;
            HuSprScaleSet(menu->grpId, 1, s, s);
        }
    }

    pad = W.pad;
    for (i = 0; i < MBPlayerTurnNum; i++, pad++) {
        if (pad->active == 0 || pad->grpId < 0) {
            continue;
        }
        if (pad->maxTime != 0) {
            pad->time++;
            if (pad->time < pad->maxTime) {
                t = (float)pad->time / (float)pad->maxTime;
            } else {
                pad->time = pad->maxTime = 0;
                pad->posStart = pad->posTarget;
                t = 1.0f;
            }
            PSVECSubtract(&pad->posTarget, &pad->posStart, &tmp);
            PSVECScale(&tmp, &tmp, t);
            PSVECAdd(&pad->posStart, &tmp, &pad->pos);
            pad->pos.z = -500.0f;
        }
        MBPosNormto2D(&pad->pos, &pos2D);
        HuSprGrpPosSet(pad->grpId, pos2D.x, pos2D.y);
        ent = pad->ent;
        for (j = 0; j < 2; j++, ent++) {
            if (ent->player < 0) {
                continue;
            }
            if (ent->arrowOn != 0) {
                if (ent->arrowTime < 4) {
                    ent->arrowTime++;
                }
            } else if (ent->arrowTime > 0) {
                ent->arrowTime--;
            }
            arrowScale = 1.0f + 0.3f * (0.25f * (float)ent->arrowTime);
            HuSprScaleSet(pad->grpId, j + 3, arrowScale, arrowScale);
            if (ent->maxTime != 0) {
                ent->time++;
                if (ent->time < ent->maxTime) {
                    t = (float)ent->time / (float)ent->maxTime;
                } else {
                    ent->time = ent->maxTime = 0;
                    t = 1.0f;
                }
                s = 1.5f - 0.5f * t;
                s *= arrowScale;
                HuSprScaleSet(pad->grpId, j + 3, s, s);
            }
        }
    }

    cursor = &W.cursor;
    if (cursor->grpId >= 0) {
        cursor->time++;
        if (cursor->time >= cursor->maxTime) {
            cursor->time = 0;
        }
        t = (float)cursor->time / (float)cursor->maxTime;
        i = 0;
        if (t >= 0.5f) {
            i++;
            t -= 0.5f;
        }
        t *= 2.0f;
        color.r = colorTbl[i][0] + t * (colorTbl[i + 1][0] - colorTbl[i][0]);
        color.g = colorTbl[i][1] + t * (colorTbl[i + 1][1] - colorTbl[i][1]);
        color.b = colorTbl[i][2] + t * (colorTbl[i + 1][2] - colorTbl[i][2]);
        HuSprColorSet(cursor->grpId, 0, color.r, color.g, color.b);
    }
}

static void PauseConfigReset(void)
{
    PAUSE_MENU *menu;
    int i;

    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        menu->grpId = -1;
    }
    W.activeF = 0;
    PauseConfigWait();
}

/* Sleeps until no panel is sliding, resizing or flipping. */
static inline BOOL PauseMenuIdleCheck(void)
{
    PAUSE_MENU *menu;
    int i;
    BOOL idleF = TRUE;

    idleF = TRUE;
    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        if (menu->grpId >= 0
            && (menu->maxTime != 0 || menu->scaleMaxTime != 0 || menu->flipMaxTime != 0)) {
            idleF = FALSE;
            break;
        }
    }
    return idleF;
}

static void PauseConfigWait(void)
{
    while (!PauseMenuIdleCheck()) {
        HuPrcVSleep();
    }
}

static inline void PauseMenuMoveSet(int menuNo, HuVecF *target)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    menu->posStart = menu->pos;
    menu->posTarget = *target;
    (void)menu->time; // MATCH HACK
    menu->time = 0;
    menu->maxTime = PAUSE_MENU_MOVE_TIME;
}

static inline void PauseMenuPosSnap(int menuNo, HuVecF *pos)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    menu->pos = menu->posTarget = menu->posStart = *pos;
    menu->time = menu->maxTime = 0;
}

/* Shows the panel's choice label; a non-negative option also selects it. Plays the flip. */
static inline void PauseMenuOptionSet(int menuNo, int option)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    if (option >= 0) {
        PauseMenuBankSet(menuNo, option);
    }
    HuSprAttrReset(menu->grpId, 1, HUSPR_ATTR_DISPOFF);
    menu->flipTime = 0;
    menu->flipMaxTime = PAUSE_MENU_MOVE_TIME;
}

static inline void PauseMenuPriBaseSet(int menuNo, int base)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    HuSprPriSet(menu->grpId, 0, base + 5);
    HuSprPriSet(menu->grpId, 1, base);
    HuSprPriSet(menu->grpId, 2, base + 2);
}


static inline void PauseMenuPriSet(int menuNo, int topF)
{
    PAUSE_MENU *menu = &W.menu[menuNo];
    int base = menuNo * 6 + 0x64;

    if (topF) {
        base = 0x5A;
    }
    HuSprPriSet(menu->grpId, 0, base + 5);
    HuSprPriSet(menu->grpId, 1, base);
    HuSprPriSet(menu->grpId, 2, base + 2);
}

static inline void PauseMenuScaleSet(int menuNo, float scale)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    menu->scaleStart = menu->scale;
    menu->scaleTarget = scale;
    (void)menu->scaleTime; // MATCH HACK
    menu->scaleTime = 0;
    menu->scaleMaxTime = PAUSE_MENU_MOVE_TIME;
}

static inline void PauseMenuBatsuShow(int menuNo)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    HuSprAttrReset(menu->grpId, 2, HUSPR_ATTR_DISPOFF);
}

static inline void PauseMenuOptionShow(int menuNo)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    HuSprAttrReset(menu->grpId, 1, HUSPR_ATTR_DISPOFF);
    menu->flipTime = 0;
    menu->flipMaxTime = PAUSE_MENU_MOVE_TIME;
}

/* Creates any missing panels and slides them in from the right. A panel that already exists
 * (the one left behind by the controller screen) stays put and the others start at its position. */
static void PauseConfigOpen(void)
{
    static HuVecF configStartPos = { 1.2f, 0.32500002f, -500.0f };
    static HuVecF configEndPos = { 0.0f, 0.32500002f, -500.0f };
    PAUSE_MENU *menu;
    PAUSE_MENU *keep;
    HuVecF target;
    int keepNo;
    int i;

    keepNo = -1;
    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        if (menu->grpId >= 0) {
            keepNo = i;
            continue;
        }
        PauseMenuCreate(i);
        PauseMenuPriSet(i, FALSE);
    }
    if (keepNo < 0) {
        for (i = 0; i < PAUSE_MENU_NUM; i++) {
            PauseMenuPosSnap(i, &configStartPos);
            PauseMenuMoveSet(i, &configEndPos);
        }
        PauseConfigWait();
    } else {
        keep = &W.menu[keepNo];
        for (i = 0; i < PAUSE_MENU_NUM; i++) {
            if (i != keepNo) {
                PauseMenuPosSnap(i, &keep->pos);
            }
        }
    }
    for (i = 0; i < PAUSE_MENU_NUM; i++) {
        PauseMenuPosGet(i, &target);
        PauseMenuMoveSet(i, &target);
        PauseMenuScaleSet(i, 0.85f);
    }
    PauseConfigWait();
    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        if (menu->available == 0 || menu->optionIndex == PauseBatsuTbl[i]) {
            PauseMenuBatsuShow(i);
        }
    }
    for (i = 0; i < PAUSE_MENU_NUM; i++) {
        PauseMenuOptionShow(i);
    }
    PauseConfigWait();
    if (keepNo >= 0) {
        PauseMenuPriSet(keepNo, FALSE);
    }
}

/* Moves every panel except `center` (or all of them when it is negative) off screen and frees
 * their sprites. The kept panel is the one the controller screen continues from. */
static inline void PauseMenuSprDispSet(int menuNo, int member, BOOL dispF)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    if (dispF) {
        HuSprAttrReset(menu->grpId, member, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrSet(menu->grpId, member, HUSPR_ATTR_DISPOFF);
    }
}

/* Frees one panel's sprites and stops its animations. */
static inline void PauseMenuKill(int menuNo)
{
    PAUSE_MENU *menu = &W.menu[menuNo];

    if (menu->grpId >= 0) {
        HuSprGrpKill(menu->grpId);
        menu->grpId = -1;
    }
    menu->flipTime = menu->flipMaxTime = 0;
    menu->scaleTime = menu->scaleMaxTime = 0;
    menu->time = menu->maxTime = 0;
}

static void PauseConfigCenter(int center)
{
    static HuVecF configStartPos = { 0.0f, 0.32500002f, -500.0f };
    static HuVecF configEndPos = { -1.2f, 0.32500002f, -500.0f };
    int unused; /* set but never read in the original */
    PAUSE_MENU *keep;
    PAUSE_MENU *menu;
    int i;

    unused = 0;
    keep = NULL;
    if (center >= 0) {
        keep = &W.menu[center];
    }
    menu = W.menu;
    for (i = 0; i < PAUSE_MENU_NUM; i++, menu++) {
        if (i != center && menu->grpId != 0) {
            if (keep) {
                PauseMenuMoveSet(i, &keep->pos);
            } else {
                PauseMenuMoveSet(i, &configStartPos);
            }
            PauseMenuSprDispSet(i, 1, FALSE);
            PauseMenuSprDispSet(i, 2, FALSE);
        }
    }
    PauseConfigWait();
    if (keep == NULL) {
        for (i = 0; i < PAUSE_MENU_NUM; i++) {
            PauseMenuMoveSet(i, &configEndPos);
        }
        PauseConfigWait();
    }
    for (i = 0; i < PAUSE_MENU_NUM; i++) {
        if (i != center) {
            PauseMenuKill(i);
        }
    }
    HuPrcSleep(2);
}


/* Runs the eight-panel menu until the player leaves it. */

static void PauseConfigMain(void)
{
    int stickMask[8] = { 6, 7, 7, 5, 10, 11, 11, 9 };
    int unused; /* set but never read in the original */
    BOOL padErr;
    int option;
    int speed;
    BOOL vibrateF;
    int cursor;
    int prev;
    int padNo;
    int stick;
    BOOL openF;

    W.menuEntered = 1;
    openF = TRUE;
    while (W.exitF == 0) {
        if (openF) {
            prev = -1;
            cursor = W.cursorPos;
            if (cursor < 0) {
                cursor = 0;
            }
            PauseConfigOpen();
            PauseMenuPriSet(cursor, 1);
            PauseCursorTypeSet(0);
            PauseCursorPosNextSet(cursor, stickMask[W.cursorPos]);
            PauseConfigMesSet(cursor);
            PauseConfigHelpMesSet(0);
            openF = FALSE;
        }
        HuPrcVSleep();
        padNo = GwPlayer[W.playerNo].padNo;
        padErr = HuPadStatGet(padNo) != 0;
        prev = cursor = W.cursorPos;
        if (cursor < 0) {
            cursor = 0;
        }
        stick = HuPadDStkDown[padNo] & stickMask[cursor];
        if (padErr) {
            stick = 0;
        }
        if (prev >= 0) {
            if (stick & 8) {
                MBAudFXPlay(0x25);
                cursor = (cursor + 4) & 7;
            } else if (stick & 4) {
                MBAudFXPlay(0x25);
                cursor = (cursor - 4) & 7;
            }
            if (stick & 2) {
                MBAudFXPlay(0x25);
                cursor = (cursor + 1) & 7;
            } else if (stick & 1) {
                MBAudFXPlay(0x25);
                cursor = (cursor - 1) & 7;
            }
        }
        W.cursorPos = cursor;
        if (prev != cursor) {
            PauseCursorPosNextSet(cursor, stickMask[cursor]);
            if (prev >= 0) {
                PauseMenuPriSet(prev, 0);
            }
            PauseMenuPriSet(cursor, 1);
            PauseConfigMesSet(cursor);
        }
        unused = 0;
        if (HuPadBtnDown[padNo] & PAUSE_BTN_A) {
            if (W.menu[cursor].available == 0) {
                MBAudFXPlay(0x29);
            } else if (cursor == 0) {
                MBAudFXPlay(0x27);
                PauseCursorTypeSet(-1);
                PauseConfigCenter(0);
                PausePadConfigMain(padNo);
                openF = TRUE;
                continue;
            } else if (cursor == 7) {
                MBAudFXPlay(0x26);
                if (PauseConfigQuit()) {
                    MBWipeFadeOut();
                    _SetFlag(0x10021);
                    W.exitF = 1;
                    if (GWPartyGet() == FALSE) {
                        MBSingleQuit();
                    }
                } else {
                    openF = TRUE;
                    continue;
                }
            } else {
                MBAudFXPlay(0x26);
                if (W.menu[cursor].optionCount > 1) {
                    option = W.menu[cursor].optionIndex;
                    W.menu[cursor].optionIndex++;
                    if (W.menu[cursor].optionIndex >= W.menu[cursor].optionCount) {
                        W.menu[cursor].optionIndex = 0;
                    }
                    if (W.menu[cursor].index == 6 && W.menu[cursor].optionIndex == 0 && HuMCProbe(1)) {
                        W.menu[cursor].optionIndex = 1;
                    }
                    PauseMenuOptionSet(W.menu[cursor].index, W.menu[cursor].optionIndex);
                    if (W.menu[cursor].optionIndex == PauseBatsuTbl[W.menu[cursor].index]) {
                        PauseMenuSprDispSet(W.menu[cursor].index, 2, TRUE);
                    } else {
                        PauseMenuSprDispSet(W.menu[cursor].index, 2, FALSE);
                    }
                }
                if (cursor == 5) {
                    speed = MesSpeedValueTbl[W.menu[5].optionIndex];
                    GwSystem.messSpeed = speed;
                    switch (speed) {
                        case 0:
                            GwSystem.comKeyDelay = 16;
                            break;
                        case 2:
                            GwSystem.comKeyDelay = 48;
                            break;
                        default:
                            GwSystem.comKeyDelay = 32;
                            break;
                    }
                } else if (cursor == 4) {
                    vibrateF = (W.menu[4].optionIndex == 0);
                    GwCommon.vibrateF = vibrateF;
                    if (!vibrateF) {
                        HuPadRumbleAllStop();
                    }
                    omVibrate(W.playerNo, 20, 7, 3);
                } else if (cursor == 6) {
                    HuMCMicSet(MicValueTbl[W.menu[6].optionIndex]);
                }
                PauseConfigMesSet(cursor);
            }
        }
        if ((HuPadBtnDown[padNo] & PAUSE_BTN_B) && !padErr && W.exitF == 0) {
            W.exitF = 1;
            MBAudFXPlay(0x28);
            OSReport("-------------------- Config Exit! ----------------------\n");
        }
    }
    PauseConfigHelpMesSet(-1);
    PauseConfigMesSet(-1);
    PauseCursorTypeSet(-1);
    PauseConfigCenter(-1);
}

/* Asks for confirmation to quit the board. Returns nonzero when the player accepts. */
static BOOL PauseConfigQuit(void)
{
    static HuVecF configEndPos = { 0.0f, 0.32500002f, -500.0f };
    int winNo;
    int choice;
    int padStat;
    BOOL comF;
    int padEnableF;

    PauseCursorTypeSet(-1);
    PauseConfigMesSet(-1);
    PauseConfigHelpMesSet(-1);
    PauseConfigCenter(7);
    PauseMenuMoveSet(7, &configEndPos);
    PauseMenuScaleSet(7, 1.25f);
    PauseConfigWait();
    comF = GwPlayer[W.playerNo].comF;
    GwPlayer[W.playerNo].comF = 0;
    GwPlayerConf[W.playerNo].iscom = 0;
    padStat = HuPadStatGet(GwPlayer[W.playerNo].padNo);
    padEnableF = PausePadConfigEnableF;
    if (SLSaveFlagGet() && saveExecF) {
        winNo = MBWinCreate(6, 0xD0019, -1);
        MBWinPriSet(winNo, 100);
        MBWinPlayerDisable(winNo, W.playerNo);
        MBWinMesSpeedSet(winNo, 0);
        MBWinAttrReset(winNo, 0x10);
        MBWinWait(winNo);
        HuPrcSleep(2);
    }
    winNo = MBWinCreateChoice(6, 0xD0014, -1, 0);
    MBWinPriSet(winNo, 100);
    MBWinPlayerDisable(winNo, W.playerNo);
    MBWinMesSpeedSet(winNo, 0);
    PauseConfigHelpMesSet(2);
    if (padStat == 0) {
        MBWinAttrReset(winNo, 0x10);
        MBWinWait(winNo);
        choice = MBWinChoiceGet(winNo);
        PauseConfigHelpMesSet(-1);
    } else {
        choice = 0;
        MBWinKill(winNo);
        PauseConfigHelpMesSet(-1);
    }
    GwPlayer[W.playerNo].comF = comF;
    GwPlayerConf[W.playerNo].iscom = comF;
    PausePadConfigEnableF = padEnableF;
    PauseQuitF = 0;
    if (choice > 0) {
        PauseQuitF = 1;
    }
    return PauseQuitF;
}

/* Shows the description window for the highlighted panel (or removes it when menuNo is negative). */
static void PauseConfigMesSet(int menuNo)
{
    u32 *mesTbl;

    if (W.mesWinNo >= 0) {
        MBWinKill(W.mesWinNo);
        W.mesWinNo = -1;
    }
    PauseConfigWinReset(0);
    if (menuNo < 0) {
        return;
    }
    mesTbl = PauseConfgMes[menuNo];
    if (menuNo == 0) {
        if (GWPartyGet() == FALSE) {
            W.mesWinNo = MBWinCreate(6, 0xD001C, -1);
        } else {
            W.mesWinNo = MBWinCreate(6, mesTbl[0], -1);
            PauseConfigWinReset(1);
        }
    } else {
        if (GWPartyGet() == FALSE) {
            if (menuNo == 3) {
                W.mesWinNo = MBWinCreate(6, 0xD001C, -1);
            } else if (menuNo == 7) {
                W.mesWinNo = MBWinCreate(6, 0xD001D, -1);
            }
        }
        if (W.mesWinNo < 0) {
            W.mesWinNo = MBWinCreate(6, mesTbl[W.menu[menuNo].optionIndex], -1);
        }
    }
    MBWinPause(W.mesWinNo);
}

/* mode 0 removes the per-player help windows and icons; otherwise builds them, laid out for
 * the normal, tag or team arrangement. */
static void PauseConfigWinReset(int mode)
{
    static s8 playerOrder[3][4][2] = {
        { { 0, -1 }, { 1, -1 }, { 2, -1 }, { 3, -1 } },
        { { 0, -1 }, { 1, -1 }, { 2, -1 }, { 3, -1 } },
        { { 0, 2 }, { 4, 6 }, { 1, 3 }, { 5, 7 } }
    };
    static s16 playerPos[3][4] = {
        { 0, 120, 240, 360 },
        { 0, 110, 260, 370 },
        { 0, 110, 260, 370 }
    };
    s8 order[4][2];
    HuVec2f pos;
    int layout;
    int yOfs;
    int i;

    if (mode == 0) {
        if (W.winGrpId >= 0) {
            HuSprGrpKill(W.winGrpId);
            W.winGrpId = -1;
        }
        for (i = 0; i < 4; i++) {
            if (W.winNo[i] >= 0) {
                MBWinKill(W.winNo[i]);
                W.winNo[i] = -1;
            }
        }
        return;
    }
    MBWinPosGet(W.mesWinNo, &pos);
    if (W.winGrpId < 0) {
        W.winGrpId = HuSprGrpCreate(8);
        HuSprGrpPosSet(W.winGrpId, pos.x, pos.y);
        for (i = 0; i < MBPlayerNum; i++) {
            HuSprGrpMemberSet(W.winGrpId, i, HuSprCreate(W.charAnim[i], 0x5A, 0));
            HuSprAttrSet(W.winGrpId, i, HUSPR_ATTR_LINEAR);
            HuSprScaleSet(W.winGrpId, i, 1.2f, 1.2f);
        }
    }
    layout = 0;
    if (GWTeamFGet()) {
        layout++;
        if (PauseTeamModeGet()) {
            layout++;
        }
    }
    for (i = 0; i < 4; i++) {
        order[i][0] = playerOrder[layout][i][0];
        order[i][1] = playerOrder[layout][i][1];
    }
    yOfs = playerOfsYTbl[layout];
    for (i = 0; i < 4; i++) {
        W.winNo[i] = MBWinCreateHelp(0xD001A);
        if (order[i][0] >= 0) {
            MBWinInsertMesSet(W.winNo[i], GwPlayer[order[i][0]].comF ? 0xD0002 : 0xD0001, 0);
            HuSprPosSet(W.winGrpId, order[i][0], playerPos[layout][i] + 0x30, yOfs + 0x2E);
        }
        if (order[i][1] >= 0) {
            MBWinInsertMesSet(W.winNo[i], GwPlayer[order[i][1]].comF ? 0xD0002 : 0xD0001, 1);
            HuSprPosSet(W.winGrpId, order[i][1], playerPos[layout][i] + 0x30, yOfs + 0x4A);
        }
        MBWinPriSet(W.winNo[i], 0x5F);
        MBWinPosSet(W.winNo[i], (s16)(86.0f + pos.x + (float)playerPos[layout][i]),
            (s16)(28.0f + pos.y + (float)yOfs));
    }
}

static void PauseConfigHelpMesSet(int helpNo)
{
    static u32 helpMesTbl[4] = { 0x000D0015, 0x000D0016, 0x000D0016, 0x000D0016 };
    static float posTbl[4][2] = {
        { 64.0f, 304.0f },
        { 64.0f, 304.0f },
        { 64.0f, 304.0f },
        { 0.0f, 212.0f }
    };
    HuVec2f pos;

    if (W.helpWinNo >= 0) {
        MBWinKill(W.helpWinNo);
        W.helpWinNo = -1;
    }
    if (helpNo < 0) {
        return;
    }
    W.helpWinNo = MBWinCreateHelp(helpMesTbl[helpNo]);
    MBWinCenterGet(W.helpWinNo, &pos);
    pos.y = posTbl[helpNo][1];
    MBWinPosSet(W.helpWinNo, (s16)pos.x, (s16)pos.y);
}

/* Loads the current system settings into the panel choices. */
static void PauseConfigSaveRead(void)
{
    int i;
    int mic;

    W.menu[0].optionIndex = 0;
    W.menu[1].optionIndex = GWMgInstDispGet() ? 0 : 1;
    W.menu[2].optionIndex = GWMgComDispGet() ? 0 : 1;
    W.menu[3].optionIndex = GWMgPackGet();
    W.menu[4].optionIndex = GWVibrateGet() ? 0 : 1;
    W.menu[5].optionIndex = MesSpeedValueTbl[GWMessSpeedGet()];
    mic = HuMCMicGet();
    for (i = 0; i < 3; i++) {
        if (mic == MicValueTbl[i]) {
            break;
        }
    }
    if (i >= 3) {
        i = 0;
    }
    W.menu[6].optionIndex = i;
    for (i = 0; i < PAUSE_MENU_NUM; i++) {
        W.menu[i].available = 1;
    }
    if (GWPartyGet() == FALSE) {
        W.menu[0].available = 0;
        W.menu[3].available = 0;
        W.menu[3].optionIndex = 0;
    }
    if (PausePadConfigEnableF == 0) {
        W.menu[0].available = 0;
    }
    if (PauseMicEnable == 0) {
        W.menu[6].available = 0;
    }
}

/* Stores the panel choices back into the system settings. */
static void PauseConfigSaveWrite(void)
{
    BOOL instF;
    BOOL comF;
    int mgPack;
    BOOL vibrateF;
    int speed;

    instF = (W.menu[1].optionIndex == 0);
    GwSystem.mgInstDispF = instF;
    comF = (W.menu[2].optionIndex == 0);
    GwSystem.mgComDispF = comF;
    if (GWPartyGet() != FALSE) {
        mgPack = W.menu[3].optionIndex;
        GwSystem.mgPack = mgPack;
    }
    vibrateF = (W.menu[4].optionIndex == 0);
    GwCommon.vibrateF = vibrateF;
    if (!vibrateF) {
        HuPadRumbleAllStop();
    }
    speed = MesSpeedValueTbl[W.menu[5].optionIndex];
    GwSystem.messSpeed = speed;
    switch (speed) {
        case 0:
            GwSystem.comKeyDelay = 16;
            break;
        case 2:
            GwSystem.comKeyDelay = 48;
            break;
        default:
            GwSystem.comKeyDelay = 32;
            break;
    }
    HuMCMicSet(MicValueTbl[W.menu[6].optionIndex]);
}

/* Builds one controller-assignment slot (one or two players) with its icons. */
static void PausePadConfigCreate(int slot)
{
    static s32 charFileTbl[15] = {
        0x000A0003, 0x000A0004, 0x000A0005, 0x000A0006, 0x000A0007,
        0x000A0008, 0x000A0009, 0x000A000A, 0x000A000B, 0x000A000C,
        0x000A000D, 0x000A000E, 0x000A000E, 0x000A000E, 0x000A000E
    };
    static s32 curveFileTbl[8] = {
        0x000A002A, 0x000A002B, 0x000A002C, 0x000A002D,
        0x000A002E, 0x000A002F, 0x000A0030, 0x000A0031
    };
    PAUSE_PAD *pad;
    HuVecF pos;
    int grpId;
    int i; /* also the frame file index */
    int p;

    pad = &W.pad[slot];
    memset(pad, 0, sizeof(PAUSE_PAD));
    pad->active = 1;
    pad->tagF = GWTeamFGet();
    pad->ent[0].player = MBPlayerGrpFindPlayer(slot, 0);
    pad->ent[1].player = -1;
    if (pad->tagF != 0) {
        pad->ent[1].player = MBPlayerGrpFindPlayer(slot, 1);
    }
    for (i = 0; i < 2; i++) {
        if (pad->ent[i].player >= 0) {
            p = pad->ent[i].player;
            pad->ent[i].padNo = GwPlayer[p].padNo;
            pad->ent[i].diff = 0;
            if (GwPlayer[p].comF) {
                pad->ent[i].diff = GwPlayer[p].comDif + 1;
            }
        }
    }
    grpId = HuSprGrpCreate(5);
    pad->grpId = grpId;
    i = slot;
    if (pad->tagF != 0) {
        i += 4;
    }
    HuSprGrpMemberSet(grpId, 0,
        HuSprCreate(HuSprAnimRead(PauseDataRead(curveFileTbl[i])), slot * 8 + 0x6B, 0));
    HuSprAttrSet(grpId, 0, HUSPR_ATTR_LINEAR);
    for (i = 0; i < 2; i++) {
        if (pad->ent[i].player >= 0) {
            p = pad->ent[i].player;
            PausePadConfigPosSet(i, 1.0f, &pos);
            HuSprGrpMemberSet(grpId, i + 1,
                HuSprCreate(HuSprAnimRead(PauseDataRead(charFileTbl[GwPlayer[p].charNo])), slot * 8 + 0x69, 0));
            HuSprAttrSet(grpId, i + 1, HUSPR_ATTR_LINEAR);
            HuSprPosSet(grpId, i + 1, pos.x, 12.0f);
            HuSprGrpMemberSet(grpId, i + 3, HuSprCreate(W.arrowAnim, slot * 8 + 0x67, 0));
            HuSprAttrSet(grpId, i + 3, HUSPR_ATTR_LINEAR);
            HuSprPosSet(grpId, i + 3, pos.x, pos.y);
            PausePadConfigDiffSprSet(slot, i, pad->ent[i].diff);
        }
    }
}

/* Normalised screen position of an assignment slot (2x2 grid in team mode, else a row of four). */
static void PausePadPosGet(int padNo, HuVecF *pos)
{
    float colF;
    float rowF;

    pos->x = 0.25f;
    pos->y = 0.32500002f;
    if (GWTeamFGet()) {
        colF = (float)(padNo & 1) - 0.5f;
        if (MBPlayerTurnNum == 2) {
            rowF = 0.0f;
        } else {
            rowF = -((float)(padNo >> 1) - 0.5f);
        }
        pos->x += 0.7f * colF;
        pos->y += 0.5f * rowF;
    } else {
        colF = 0.33333334f * ((float)padNo - 1.5f);
        pos->x += 1.05f * colF;
    }
}

/* Offset of the character/difficulty sprites for one half of a slot. */
static void PausePadConfigPosSet(int col, float scale, HuVecF *pos)
{
    if (GWTeamFGet()) {
        pos->x = 40.0f;
        if (col == 0) {
            pos->x *= -1.0f;
        }
    } else {
        pos->x = 0.0f;
    }
    pos->y = -32.0f;
    pos->x *= scale;
    pos->y *= scale;
}

static void PausePadConfigDiffSprSet(int slot, int col, int diff)
{
    PAUSE_PAD *pad;
    int bank;

    pad = &W.pad[slot];
    bank = 0;
    if (diff == 0) {
        pad->ent[col].diff = diff;
        if (pad->tagF != 0) {
            if (PauseTeamModeGet()) {
                bank = GwPlayer[pad->ent[col].player].padNo * 2 + 4 + col;
            } else {
                bank = GwPlayer[pad->ent[col].player].padNo;
            }
        } else {
            bank = GwPlayer[pad->ent[0].player].padNo;
        }
    } else {
        pad->ent[col].diff = diff;
        bank = diff + 12;
    }
    HuSprBankSet(pad->grpId, col + 3, bank);
}

static inline void PausePadConfigWait(void)
{
    PAUSE_PAD *pad;
    BOOL busyF;
    int i;
    int j;

    busyF = TRUE;
    while (busyF) {
        busyF = FALSE;
        pad = W.pad;
        for (i = 0; i < MBPlayerTurnNum; i++, pad++) {
            if (pad->active != 0) {
                if (pad->maxTime != 0) {
                    busyF = TRUE;
                }
                for (j = 0; j < 2; j++) {
                    if (pad->ent[j].player >= 0 && pad->ent[j].maxTime != 0) {
                        busyF = TRUE;
                    }
                }
            }
        }
        HuPrcVSleep();
    }
}

static inline void PausePadMoveSet(int padNo, HuVecF *target)
{
    PAUSE_PAD *pad = &W.pad[padNo];

    pad->posStart = pad->pos;
    pad->posTarget = *target;
    pad->time = 0;
    pad->maxTime = 9;
}

static inline void PausePadPosInit(int padNo, HuVecF *pos)
{
    PAUSE_PAD *pad = &W.pad[padNo];

    pad->pos = pad->posTarget = pad->posStart = *pos;
    pad->time = pad->maxTime = 0;
}

/* Restarts the pop-in of one slot half; diff >= 0 also stores a new difficulty. */
static inline void PausePadDiffSet(int padNo, int col, int diff)
{
    PAUSE_PAD *pad = &W.pad[padNo];

    if (diff >= 0) {
        PausePadConfigDiffSprSet(padNo, col, diff);
    }
    pad->ent[col].time = 0;
    pad->ent[col].maxTime = 15;
}

/* Unreferenced in the original; kept for the .data layout. */
static s16 padOfsTbl[5][2] = { { 0, 0 }, { 20, -30 }, { 42, -70 }, { 0, 0 }, { 0, 0 } };

/* Creates the slots (if needed), slides them in and plays the icon pop-in. */
static void PausePadConfigOpen(void)
{
    static HuVecF configStartPos = { 1.5f, 0.32500002f, -500.0f };
    static HuVecF configEndPos = { 0.25f, 0.32500002f, -500.0f };
    HuVecF target;
    int keepNo;
    PAUSE_PAD *pad;
    PAUSE_PAD *keepPad;
    int i;

    keepNo = -1;
    pad = W.pad;
    for (i = 0; i < MBPlayerTurnNum; i++, pad++) {
        if (pad->active != 0) {
            keepNo = i;
        } else {
            PausePadConfigCreate(i);
        }
    }
    if (keepNo < 0) {
        for (i = 0; i < MBPlayerTurnNum; i++) {
            PausePadPosInit(i, &configStartPos);
            PausePadMoveSet(i, &configEndPos);
        }
        PausePadConfigWait();
    } else {
        keepPad = &W.pad[keepNo];
        for (i = 0; i < MBPlayerTurnNum; i++) {
            if (i != keepNo) {
                PausePadPosInit(i, &keepPad->pos);
            }
        }
    }
    for (i = 0; i < MBPlayerTurnNum; i++) {
        PausePadPosGet(i, &target);
        PausePadMoveSet(i, &target);
    }
    PausePadConfigWait();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        PausePadDiffSet(i, 0, -1);
        if (GWTeamFGet()) {
            PausePadDiffSet(i, 1, -1);
        }
    }
    PausePadConfigWait();
}

/* Applies one slot's human/CPU choices to its players and frees the slot. */
static inline void PausePadKill(int padNo)
{
    PAUSE_PAD *pad;
    PAUSE_PAD_ENT *ent;
    int j;

    pad = &W.pad[padNo];
    if (pad->active == 0) {
        return;
    }
    for (j = 0; j < 2; j++) {
        ent = &pad->ent[j];
        if (ent->player < 0) {
            continue;
        }
        if (ent->diff == 0) {
            GwPlayer[ent->player].comF = 0;
            GwPlayerConf[ent->player].iscom = 0;
        } else {
            GwPlayer[ent->player].comF = 1;
            GwPlayerConf[ent->player].iscom = 1;
            GwPlayer[ent->player].comDif = ent->diff - 1;
            GwPlayerConf[ent->player].dif = ent->diff - 1;
        }
    }
    if (pad->grpId >= 0) {
        HuSprGrpKill(pad->grpId);
        pad->grpId = -1;
    }
    pad->active = 0;
}

/* Slides the slots out, applies the chosen human/CPU settings to the players, and frees them. */
static void PausePadConfigClose(int center) /* center is never read; the only caller passes -1 (cf. PauseConfigCenter) */
{
    static HuVecF configEndPos = { 0.25f, 0.32500002f, -500.0f };
    static HuVecF configStartPos = { 1.5f, 0.32500002f, -500.0f };
    PAUSE_PAD *pad;
    int i;
    int unused; /* set but never read in the original */

    unused = 0;
    pad = W.pad;
    for (i = 0; i < MBPlayerTurnNum; i++, pad++) {
        if (pad->active != 0) {
            PausePadMoveSet(i, &configEndPos);
        }
    }
    PausePadConfigWait();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        PausePadMoveSet(i, &configStartPos);
    }
    PausePadConfigWait();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        PausePadKill(i);
    }
    HuPrcSleep(2);
}

static inline int PausePadDiffGet(int padNo, int col)
{
    PAUSE_PAD *pad = &W.pad[padNo];

    return pad->ent[col].diff;
}

/* Clears every slot's arrow highlight, then lights the one at (padNo, col) if valid. */
static inline void PausePadArrowSet(int padNo, int col)
{
    PAUSE_PAD *pad;
    int i;

    pad = W.pad;
    for (i = 0; i < MBPlayerTurnNum; i++, pad++) {
        pad->ent[0].arrowOn = 0;
        pad->ent[1].arrowOn = 0;
    }
    if (padNo >= 0 && col >= 0) {
        pad = &W.pad[padNo];
        pad->ent[col].arrowOn = 1;
    }
}

/* Controller assignment screen: the player picks who is human or CPU (and its level). */
static void PausePadConfigMain(int padNo)
{
    static HuVecF configBasePos = { -0.7f, 0.32500002f, -500.0f };
    /* MATCH HACK */
    static s32 configDStkTbl[8] = { 2, 3, 3, 1, 6, 7, 7, 5 };
    static s32 configDStkTblTeam[4] = { 10, 11, 11, 9 };
    int i; /* also the chosen difficulty while confirming */
    int j;
    int prev;
    int stick;
    int tblBase;
    PAUSE_PAD *pad;
    PAUSE_PAD_ENT *ent;
    int tagRows;
    int humanNum;
    int cursor;
    int row;
    int col;
    BOOL padErr;
    BOOL doneF;

    tagRows = 0;
    tblBase = 0;
    if (GWTeamFGet()) {
        tagRows++;
        if (PauseTeamModeGet()) {
            tagRows++;
            tblBase = 4;
        }
    }
    PauseMenuMoveSet(0, &configBasePos);
    PauseMenuScaleSet(0, 1.0f);
    PausePadConfigOpen();
    PauseCursorTypeSet(1);
    humanNum = 0;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        for (j = 0; j < 2; j++) {
            if (tagRows != 0 || j <= 0) {
                if (PausePadDiffGet(i, j) == 0) {
                    humanNum++;
                }
            }
        }
    }
    doneF = FALSE;
    prev = -1;
    cursor = 0;
    col = 0;
    row = col;
    while (!doneF) {
        padErr = HuPadStatGet(padNo) != 0;
        if (cursor < 0) {
            cursor = 0;
        }
        stick = HuPadDStkDown[padNo] & configDStkTbl[tblBase + cursor];
        if (padErr) {
            stick = 0;
        }
        if (prev >= 0) {
            if (stick & 8) {
                MBAudFXPlay(0x25);
                cursor = (cursor + 4) & 7;
            } else if (stick & 4) {
                MBAudFXPlay(0x25);
                cursor = (cursor - 4) & 7;
            }
            if (stick & 2) {
                MBAudFXPlay(0x25);
                cursor = (cursor + 1) & 7;
            } else if (stick & 1) {
                MBAudFXPlay(0x25);
                cursor = (cursor - 1) & 7;
            }
        }
        if (prev != cursor) {
            prev = cursor;
            if (tagRows == 0) {
                row = cursor;
                col = 0;
            } else {
                row = cursor >> 1;
                col = cursor & 1;
            }
            PausePadArrowSet(row, col);
            PausePadCursorPosNextSet(row, col, configDStkTbl[tblBase + cursor]);
        }
        if (HuPadBtnDown[padNo] & PAUSE_BTN_A) {
            pad = &W.pad[row];
            ent = &pad->ent[col];
            ent->padErr = HuPadStatGet(GwPlayer[ent->player].padNo) != 0;
            i = PausePadDiffGet(row, col);
            if (i != 0 || humanNum > 1) {
                if (i == 0) {
                    humanNum--;
                }
                i++;
                if (!GWSaveFlagGet(3) && i == 4) {
                    i++;
                }
                if (i > 4) {
                    i = 0;
                }
                if (ent->padErr != 0 && i == 0) {
                    i++;
                }
                PausePadDiffSet(row, col, i);
                if (i == 0) {
                    humanNum++;
                }
            }
            if (ent->diff == 0) {
                GwPlayer[ent->player].comF = 0;
                GwPlayerConf[ent->player].iscom = 0;
            } else {
                GwPlayer[ent->player].comF = 1;
                GwPlayerConf[ent->player].iscom = 1;
                GwPlayer[ent->player].comDif = ent->diff - 1;
                GwPlayerConf[ent->player].dif = ent->diff - 1;
            }
            PauseConfigMesSet(0);
        }
        if (HuPadBtnDown[padNo] & PAUSE_BTN_B) {
            doneF = TRUE;
            MBAudFXPlay(0x28);
        }
        HuPrcVSleep();
    }
    PausePadConfigWait();
    PauseCursorTypeSet(-1);
    PausePadArrowSet(-1, -1);
    PausePadConfigClose(-1);
}

static void PauseCursorCreate(void)
{
    int i;
    PAUSE_CURSOR *cursor;
    ANIMDATA *arrowAnim;
    void *data1;
    void *data2;
    int grpId;

    cursor = &W.cursor;
    cursor->activeF = 0;
    cursor->type = -1;
    cursor->unkC[0] = cursor->unkC[1] = 0;
    cursor->unkC[2] = cursor->unkC[3] = 0;
    cursor->unkC[4] = cursor->unkC[5] = 0;
    cursor->time = cursor->maxTime = 0;
    cursor->maxTime = 0x3C;
    data1 = MBDataRead(0xA0001, 2);
    arrowAnim = HuSprAnimRead(data1);
    grpId = HuSprGrpCreate(5);
    cursor->grpId = grpId;
    data2 = MBDataRead(0xA0002, 2);
    HuSprGrpMemberSet(grpId, 0, HuSprCreate(HuSprAnimRead(data2), 0x5E, 0));
    HuSprScaleSet(grpId, 0, 0.92f, 0.95f);
    HuSprGrpMemberSet(grpId, 1, HuSprCreate(arrowAnim, 0x5B, 0));
    HuSprBankSet(grpId, 1, 0);
    HuSprGrpMemberSet(grpId, 2, HuSprCreate(arrowAnim, 0x5B, 0));
    HuSprBankSet(grpId, 2, 1);
    HuSprGrpMemberSet(grpId, 3, HuSprCreate(arrowAnim, 0x5B, 0));
    HuSprBankSet(grpId, 3, 2);
    HuSprGrpMemberSet(grpId, 4, HuSprCreate(arrowAnim, 0x5B, 0));
    HuSprBankSet(grpId, 4, 3);
    for (i = 0; i < 5; i++) {
        HuSprAttrSet(grpId, i, HUSPR_ATTR_NOPAUSE | HUSPR_ATTR_LINEAR | HUSPR_ATTR_DISPOFF);
    }
}

static void PauseCursorKill(void)
{
    PAUSE_CURSOR *cursor;

    cursor = &W.cursor;
    if (cursor->grpId >= 0) {
        HuSprGrpKill(cursor->grpId);
        cursor->grpId = -1;
    }
}

/* Selects the cursor style: 0 for the panel menu, 1 for the assignment screen, negative hides it. */
static void PauseCursorTypeSet(int type)
{
    static s16 cursorOfsTbl[2][4][2] = {
        { { 0, -58 }, { 0, 72 }, { -62, 0 }, { 62, 0 } },
        { { 0, -32 }, { 0, 90 }, { -48, 0 }, { 48, 0 } }
    };
    static s32 cursorMaskTbl[4] = { 8, 4, 2, 1 };
    PAUSE_CURSOR *cursor;
    int i;

    cursor = &W.cursor;
    cursor->activeF = 0;
    if (type >= 0) {
        cursor->activeF = 1;
    }
    if (type == 0) {
        HuSprAttrReset(cursor->grpId, 0, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrSet(cursor->grpId, 0, HUSPR_ATTR_DISPOFF);
    }
    for (i = 0; i < 4; i++) {
        HuSprAttrSet(cursor->grpId, i + 1, HUSPR_ATTR_DISPOFF);
    }
    if (type >= 0) {
        for (i = 0; i < 4; i++) {
            HuSprPosSet(cursor->grpId, i + 1, (float)cursorOfsTbl[type][i][0],
                (float)cursorOfsTbl[type][i][1]);
        }
    }
}

/* Moves the cursor onto a panel and shows only the arrows allowed by `mask`. */
static void PauseCursorPosNextSet(int menuNo, int mask)
{
    static u32 cursorMaskTbl[4] = { 8, 4, 1, 2 };
    PAUSE_CURSOR *cursor;
    HuVecF pos;
    int i;

    cursor = &W.cursor;
    PauseMenuPosGet(menuNo, &pos);
    MBPosNormto2D(&pos, &pos);
    HuSprGrpPosSet(cursor->grpId, pos.x, pos.y);
    for (i = 0; i < 4; i++) {
        if (mask & cursorMaskTbl[i]) {
            HuSprAttrReset(cursor->grpId, i + 1, HUSPR_ATTR_DISPOFF);
        } else {
            HuSprAttrSet(cursor->grpId, i + 1, HUSPR_ATTR_DISPOFF);
        }
    }
}

/* Moves the cursor onto one half of an assignment slot. */
static void PausePadCursorPosNextSet(int row, int col, int mask)
{
    static u32 cursorMaskTbl[4] = { 8, 4, 1, 2 };
    PAUSE_CURSOR *cursor;
    HuVecF pos;
    HuVecF ofs;
    int i;

    cursor = &W.cursor;
    PausePadPosGet(row, &pos);
    MBPosNormto2D(&pos, &pos);
    PausePadConfigPosSet(col, 1.0f, &ofs);
    HuSprGrpPosSet(cursor->grpId, pos.x + ofs.x, pos.y + ofs.y);
    for (i = 0; i < 4; i++) {
        if (mask & cursorMaskTbl[i]) {
            HuSprAttrReset(cursor->grpId, i + 1, HUSPR_ATTR_DISPOFF);
        } else {
            HuSprAttrSet(cursor->grpId, i + 1, HUSPR_ATTR_DISPOFF);
        }
    }
}

void MBPausePadConfigEnableSet(s32 enableF)
{
    PausePadConfigEnableF = enableF;
}

void MBPauseMicEnableSet(s32 enableF)
{
    PauseMicEnable = enableF;
}

/* Allocates the half-size framebuffer copy and hides the players so the menu is drawn over a
 * still image of the board. */
void MBPauseDispCopyCreate(void)
{
    int i;
    u32 size;

    PauseDispCopyBuf = NULL;
    PauseDispCopyF = 0;
    size = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
    PauseDispCopyBuf = MBMallocFlush(size);
    PauseDispCopyModel = Hu3DHookFuncCreate(PauseDispCopyDraw);
    Hu3DModelCameraSet(PauseDispCopyModel, 4);
    Hu3DModelLayerSet(PauseDispCopyModel, 2);
    HuPrcVSleep();
    for (i = 0; i < MBPlayerNum; i++) {
        PlayerDispF[i] = MBModelDispGet(MBPlayerModelGet(i));
        MBModelDispSet(MBPlayerModelGet(i), FALSE);
    }
}

void MBPauseDispCopyKill(void)
{
    int i;

    PauseDispCopyF = 0;
    HuMemDirectFree(PauseDispCopyBuf);
    PauseDispCopyBuf = NULL;
    Hu3DModelKill(PauseDispCopyModel);
    for (i = 0; i < MBPlayerNum; i++) {
        if (PlayerDispF[i]) {
            MBModelDispSet(MBPlayerModelGet(i), TRUE);
        }
    }
}

/* The first draw copies the framebuffer; later draws paint that copy full screen. */
static void PauseDispCopyDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    Mtx modelview;
    Mtx44 proj;
    GXTexObj texObj;

    if (PauseDispCopyF == 0) {
        GXSetTexCopySrc(0, 0, 640, 480);
        GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
        GXCopyTex(PauseDispCopyBuf, GX_FALSE);
        GXPixModeSync();
        PauseDispCopyF++;
    } else {
        MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 100.0f);
        GXSetProjection(proj, GX_ORTHOGRAPHIC);
        GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
        GXSetScissor(0, 0, 640, 480);
        MTXIdentity(modelview);
        GXLoadPosMtxImm(modelview, GX_PNMTX0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP,
            GX_AF_NONE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET);
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GXInitTexObj(&texObj, PauseDispCopyBuf, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP,
            GX_TRUE);
        GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
            GX_ANISO_1);
        GXLoadTexObj(&texObj, GX_TEXMAP0);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3s16(0, 0, -50);
        GXTexCoord2s16(0, 0);
        GXPosition3s16(640, 0, -50);
        GXTexCoord2s16(256, 0);
        GXPosition3s16(640, 480, -50);
        GXTexCoord2s16(256, 256);
        GXPosition3s16(0, 480, -50);
        GXTexCoord2s16(0, 256);
        GXEnd();
    }
}
