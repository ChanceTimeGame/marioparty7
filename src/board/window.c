// Board window manager for message, choice, help, pause, and blank windows.

#include "game/board/window.h"

#include "game/disp.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/pad.h"
#include "game/sprite.h"

#include "string.h"

/* Board engine functions used here; no shared board headers exist yet. */
extern HUPROCESS *MBMainProc;
extern s32 MBPlayerNum;
void *MBMalloc(int size);
void MBPauseHookPush(void (*hook)(BOOL dispF));
void MBPausePadConfigEnableSet(BOOL enable);
BOOL MBPlayerAllComCheck(void);
int MBPlayerGrpFind(int playerNo);
int MBPadStkTypeGet(int playerNo);

#define MBWIN_PROCESS_PRIORITY 8207
#define MBWIN_PROCESS_STACK_SIZE 16384
#define MBWIN_PLAYER_DISABLE_RESET_MASK 0xFF

typedef struct MBWinSizeData_s {
    int posX; // Horizontal window origin in pixels.
    int posY; // Vertical window origin in pixels.
    int sizeX; // Window width in 21-pixel layout units, plus 16.
    int sizeY; // Window height in 26-pixel layout units, plus 16.
} MBWINSIZEDATA;

static BOOL winOnF[MBWIN_MAX];
static s8 winChoice[MBWIN_MAX];
static u8 winStack[MBWIN_MAX];

static u8 winTop;
static int MBWinNum;
static int MBWinNo;
static MBWIN *MBWinData;
static s8 topWinChoice;

static const u8 winSpeedTbl[4] = { 0, 1, 4, 0 };

static MBWINSIZEDATA winSizeTbl[MBWIN_TYPE_MAX] = {
    { 16, 372, 25, 2 },
    { 16, 346, 25, 3 },
    { 58, 154, 21, 6 },
    { 121, 346, 18, 3 },
    { 16, 346, 25, 3 },
    { 16, 372, 25, 2 },
    { 16, 346, 25, 3 },
};

static void KeyWaitInit(MBWIN *window);
static void KeyWaitSet(MBWIN *window, int keyWaitCount);
static void MBWinCenterSet(int windowNumber);

// Initializes the board window manager and registers its pause display hook during board setup.
void MBWinInit(void)
{
    MBWIN *firstWindow = &MBWinData[0];
    int windowIndex;

    HuWinInit(1);
    MBWinData = MBMalloc(sizeof(MBWIN) * MBWIN_MAX);
    for (windowIndex = 0; windowIndex < MBWIN_MAX; windowIndex++) {
        MBWinData[windowIndex].winId = HUWIN_NONE;
    }
    memset(winOnF, 0, sizeof(winOnF));
    MBWinNum = 0;
    MBWinNo = 0;
    winTop = 0;
    MBPauseHookPush(MBWinPauseHook);
}

// Closes every board window and releases the manager storage during board teardown.
void MBWinClose(void)
{
    MBWIN *window;

    MBWinKillAll();
    HuWinAllKill();
    window = MBWinData;
    HuMemDirectFree(window);
}

// Creates one board window, waits for its message or choice, and runs as the child process from
// MBWinCreate. SUN and MOON speakers force frames 4 and 3, ignoring the frame stored by the caller.
// A paused window keeps this process asleep after display completion until the manager kills it.
static void MBWinProc(void)
{
    HUPROCESS *process = HuPrcCurrentGet();
    MBWIN *window = process->property;
    HuVec2f pos;
    HUWIN *windowData;
    int entryIndex;

    MBWinCenterSet(window->no);
    pos.x = window->pos.x + window->centerOfs.x;
    pos.y = window->pos.y + window->centerOfs.y;
    switch (window->type) {
        case MBWIN_TYPE_HELP:
            window->winId = HuWinCreate(pos.x, pos.y, window->size.x, window->size.y, 0);
            HuWinBGTPLvlSet(window->winId, 0.0f);
            HuWinMesSpeedSet(window->winId, 0);
            break;

        case MBWIN_TYPE_CAPSULE:
            window->winId =
                HuWinCreate(pos.x, pos.y, window->size.x, window->size.y, window->frame);
            HuWinMesSpeedSet(window->winId, 0);
            break;

        case MBWIN_TYPE_SIDE:
            window->winId = HuWinCreate(pos.x, pos.y, window->size.x, window->size.y, HUWIN_FRAME_SIDE);
            HuWinMesSpeedSet(window->winId, 0);
            break;

        default:
            if (window->speakerNo == -1) {
                window->winId = HuWinExCreateFrame(pos.x, pos.y, window->size.x, window->size.y,
                                                  -1, window->frame);
            } else if (window->type == MBWIN_TYPE_EVENT) {
                window->winId = HuWinExCreateFrame(pos.x, pos.y, window->size.x, window->size.y,
                                                  window->speakerNo, 0);
            } else {
                window->winId = HuWinExCreate(pos.x, pos.y, window->size.x, window->size.y,
                                              window->speakerNo);
            }
            if (window->speakerNo == -1) {
                HuWinExOpen(window->winId);
            } else {
                HuWinExOpen(window->winId);
            }
            HuWinMesSpeedSet(window->winId, window->mesSpeed);
            break;
    }
    if (window->prio != -1) {
        HuWinPriSet(window->winId, window->prio);
    }
    HuWinAttrSet(window->winId, window->attr);
    for (entryIndex = 0; entryIndex < HUWIN_INSERTMES_MAX; entryIndex++) {
        if (window->insertMes[entryIndex] != MBWIN_MES_NONE) {
            HuWinInsertMesSet(window->winId, window->insertMes[entryIndex], entryIndex);
        }
    }
    HuWinMesSet(window->winId, window->mess);
    HuWinPushKeySet(window->winId, PAD_BUTTON_A);
    for (entryIndex = 0; entryIndex < HUWIN_CHOICE_MAX; entryIndex++) {
        if (window->choiceDisable[entryIndex]) {
            HuWinChoiceDisable(window->winId, entryIndex);
        }
    }
    MBWinPlayerDisable(window->no, window->playerNo);
    if (window->playerNo < 0 || GwPlayer[window->playerNo].comF) {
        KeyWaitInit(window);
        if (window->choiceF && window->comKeyHook) {
            window->comKeyHook();
        }
    }
    windowData = &winData[window->winId];
    while (windowData->stat != HUWIN_STAT_NONE) {
        // On the first message-wait clear, request one more automatic A press when this window's
        // computer-player rules allow it, then mark the clear handled.
        if ((windowData->attr & HUWIN_ATTR_KEYWAIT_CLEAR)
            && !(window->attr & HUWIN_ATTR_KEYWAIT_CLEAR)) {
            KeyWaitSet(window, 1);
            window->attr |= HUWIN_ATTR_KEYWAIT_CLEAR;
        }
        HuPrcVSleep();
    }
    if (window->pauseF) {
        HuPrcSleep(-1);
    }
    if (window->choiceNo != HUWIN_CHOICE_NONE) {
        winChoice[window->no] = topWinChoice = HuWinChoiceGet(window->winId, window->choiceNo);
    }
    if (window->speakerNo != -1) {
        HuWinExClose(window->winId);
    }
    HuPrcEnd();
}

// Destroys a window process and removes its record from the active and stacking lists as its
// destructor callback.
static void MBWinDestroy(void)
{
    HUPROCESS *process = HuPrcCurrentGet();
    MBWIN *window = process->property;
    int stackIndex;

    if (window->winId >= 0) {
        if (window->speakerNo == -1) {
            HuWinExKill(window->winId);
        } else {
            HuWinExKill(window->winId);
            window->speakerNo = -1;
        }
        window->winId = HUWIN_NONE;
    }
    if (window->choiceF) {
        MBPausePadConfigEnableSet(TRUE);
    }
    window->mess = 0;
    window->proc = NULL;
    if (winOnF[window->no]) {
        winOnF[window->no] = FALSE;
        for (stackIndex = 0; stackIndex < winTop; stackIndex++) {
            if (winStack[stackIndex] == window->no) {
                break;
            }
        }
        for (; stackIndex < winTop - 1; stackIndex++) {
            winStack[stackIndex] = winStack[stackIndex + 1];
        }
        winTop--;
    }
    MBWinNum--;
}

// Expands a window to fit its message and inserted text, then repositions the live window after
// size changes.
static void MBWinCenterSet(int winNo)
{
    MBWIN *window = &MBWinData[winNo];
    HuVec2f size;
    int insertIndex;

    for (insertIndex = 0; insertIndex < HUWIN_INSERTMES_MAX; insertIndex++) {
        if (window->insertMes[insertIndex] != MBWIN_MES_NONE) {
            HuWinInsertMesSizeGet(window->insertMes[insertIndex], insertIndex);
        }
    }
    HuWinMesMaxSizeGet(1, &size, window->mess);
    if (window->size.x < size.x) {
        window->centerOfs.x = -(size.x - window->size.x) * 0.5f;
        window->size.x = size.x;
    }
    if (window->size.y < size.y) {
        window->centerOfs.y = -(size.y - window->size.y) * 0.5f;
        window->size.y = size.y;
    }
    if (window->winId >= 0) {
        HuWinPosSet(window->winId, window->pos.x + window->centerOfs.x,
                    window->pos.y + window->centerOfs.y);
    }
}

// Allocates a window slot, fills its board defaults, and starts the child process used to display
// the window.
int MBWinCreate(int type, u32 mess, int speakerNo)
{
    MBWIN *window;
    HuVec2f size;
    int slotIndex;

    window = &MBWinData[1];
    for (slotIndex = 1; slotIndex < MBWIN_MAX; slotIndex++, window++) {
        if (window->proc == NULL) {
            break;
        }
    }
    if (slotIndex >= MBWIN_MAX) {
        return MBWIN_NONE;
    }
    memset(window, 0, sizeof(MBWIN));
    window->proc = HuPrcChildCreate(MBWinProc, MBWIN_PROCESS_PRIORITY,
                                    MBWIN_PROCESS_STACK_SIZE, 0, MBMainProc);
    HuPrcDestructorSet2(window->proc, MBWinDestroy);
    window->proc->property = window;
    window->winId = HUWIN_NONE;
    window->mess = mess;
    window->no = slotIndex;
    window->attr = HUWIN_ATTR_NONE;
    window->mesSpeed = GWMessSpeedGet();
    window->prio = -1;
    window->type = type;
    window->speakerNo = speakerNo;
    window->pauseF = window->choiceF = FALSE;
    window->choiceNo = HUWIN_CHOICE_NONE;
    window->scale.x = window->scale.y = 1.0f;
    window->comKeyHook = NULL;
    window->attr |= HUWIN_ATTR_NOCANCEL;
    window->frame = 0;
    window->playerNo = (_CheckFlag(65551) == FALSE) ? GwSystem.turnPlayerNo : -1;
    for (slotIndex = 0; slotIndex < HUWIN_CHOICE_MAX; slotIndex++) {
        window->choiceDisable[slotIndex] = FALSE;
    }
    for (slotIndex = 0; slotIndex < HUWIN_INSERTMES_MAX; slotIndex++) {
        window->insertMes[slotIndex] = MBWIN_MES_NONE;
    }
    HuWinMesMaxSizeGet(1, &size, window->mess);
    if (window->type != MBWIN_TYPE_HELP) {
        window->pos.x = winSizeTbl[window->type].posX;
        window->pos.y = winSizeTbl[window->type].posY;
        window->size.x = winSizeTbl[window->type].sizeX * 21 + 16;
        window->size.y = winSizeTbl[window->type].sizeY * 26 + 16;
    } else {
        window->pos.x = HU_DISP_CENTERX - ((size.x * 0.5f) - 16.0f);
        window->pos.y = 440.0f - size.y;
        window->size = size;
    }
    window->centerOfs.x = window->centerOfs.y = 0.0f;
    winChoice[window->no] = 0;
    winStack[winTop++] = window->no;
    window->frame = 0;
    winOnF[window->no] = TRUE;
    MBWinNum++;
    return window->no;
}

// Creates a choice window when a slot is available, records its choice, and enables pad input
// globally.
int MBWinCreateChoice(int type, u32 mess, int speakerNo, int choiceNo)
{
    int windowNumber = MBWinCreate(type, mess, speakerNo);

    if (windowNumber > 0) {
        MBWIN *window = &MBWinData[windowNumber];
        window->choiceF = TRUE;
        window->choiceNo = choiceNo;
        window->attr &= ~HUWIN_ATTR_NOCANCEL;
    }
    MBPausePadConfigEnableSet(FALSE);
    return windowNumber;
}

// Creates a help message window that pauses the board until the player dismisses it.
int MBWinCreateHelp(u32 mess)
{
    int windowNumber = MBWinCreate(MBWIN_TYPE_HELP, mess, -1);
    MBWIN *window = &MBWinData[windowNumber];

    window->pauseF = TRUE;
    return windowNumber;
}

// Stores a frame for window types that use a caller-selected frame; SUN and MOON speakers override
// it when the child creates the window.
int MBWinCreateFrame(int type, u32 mess, int speakerNo, int frame)
{
    int windowNumber = MBWinCreate(type, mess, speakerNo);

    if (windowNumber > 0) {
        MBWIN *window = &MBWinData[windowNumber];
        window->frame = frame;
    }
    return windowNumber;
}

// Creates an empty board window that pauses the board while it is active.
int MBWinCreateBlank(void)
{
    int windowNumber = MBWinCreate(MBWIN_TYPE_BLANK, 0, -1);
    MBWIN *window = &MBWinData[windowNumber];

    window->pauseF = TRUE;
    return windowNumber;
}

// Creates an empty pausing window with an explicitly selected frame variant.
int MBWinCreateBlankFrame(int frame)
{
    int windowNumber = MBWinCreateFrame(MBWIN_TYPE_BLANK, 0, -1, frame);
    MBWIN *window = &MBWinData[windowNumber];

    window->pauseF = TRUE;
    return windowNumber;
}

// Returns the manager record for a board window number.
MBWIN *MBWinGet(int winNo)
{
    return &MBWinData[winNo];
}

// Stops one board window process and removes its number from the window stack.
void MBWinKill(s16 winNo)
{
    MBWIN *window = &MBWinData[winNo];
    int stackIndex;

    if (window->proc) {
        HuPrcKill(window->proc);
    }
    winOnF[window->no] = FALSE;
    for (stackIndex = 0; stackIndex < winTop; stackIndex++) {
        if (winStack[stackIndex] == window->no) {
            break;
        }
    }
    for (; stackIndex < winTop - 1; stackIndex++) {
        winStack[stackIndex] = winStack[stackIndex + 1];
    }
    winTop--;
}

// Stops the board window currently at the top of the stack.
void MBTopWinKill(void)
{
    MBWinKill(winStack[winTop - 1]);
}

// Stops every active board window and clears the stack during reset or shutdown.
void MBWinKillAll(void)
{
    MBWIN *window = MBWinData;
    int windowIndex;

    for (windowIndex = 0; windowIndex < MBWIN_MAX; windowIndex++, window++) {
        if (winOnF[windowIndex]) {
            if (window->proc) {
                HuPrcKill(window->proc);
            }
            winOnF[windowIndex] = FALSE;
        }
    }
    winTop = 0;
}

// Stores a window position and applies it immediately when the window has been created.
void MBWinPosSet(s16 winNo, s16 posX, s16 posY)
{
    MBWIN *window = &MBWinData[winNo];

    window->pos.x = posX;
    window->pos.y = posY;
    if (window->winId >= 0) {
        HuWinPosSet(window->winId, posX, posY);
    }
}

// Moves the board window currently at the top of the stack.
void MBTopWinPosSet(s16 posX, s16 posY)
{
    MBWinPosSet(winStack[winTop - 1], posX, posY);
}

// Copies a board window position into the caller's output vector.
void MBWinPosGet(s16 winNo, HuVec2f *pos)
{
    MBWIN *window = &MBWinData[winNo];

    pos->x = window->pos.x;
    pos->y = window->pos.y;
}

// Copies the position of the board window currently at the top of the stack.
void MBTopWinPosGet(HuVec2f *pos)
{
    MBWinPosGet(winStack[winTop - 1], pos);
}

// Stores the requested size, enforces the main message minimum, rounds live dimensions up to 16
// pixels, and updates the window geometry and sprites.
void MBWinSizeSet(s16 winNo, s16 sizeX, s16 sizeY)
{
    MBWIN *window = &MBWinData[winNo];
    HUWIN *windowData;
    HUSPRITE *spriteData;
    float backgroundAlpha0;
    float backgroundAlpha1;

    window->size.x = sizeX;
    window->size.y = sizeY;
    if (window->winId >= 0) {
        windowData = &winData[window->winId];
        MBWinCenterSet(winNo);
        sizeX = ((s16)window->size.x + 15) & 0xFFF0;
        sizeY = ((s16)window->size.y + 15) & 0xFFF0;
        windowData->winW = sizeX;
        windowData->winH = sizeY;
        windowData->mesRectX = 8;
        windowData->mesRectY = 8;
        windowData->mesRectW = sizeX - 8;
        windowData->mesRectH = sizeY - 8;
        spriteData = &HuSprData[HuSprGrpData[windowData->grpId].sprId[0]];
        backgroundAlpha0 = spriteData->a;
        spriteData = &HuSprData[HuSprGrpData[windowData->grpId].sprId[1]];
        backgroundAlpha1 = spriteData->a;
        HuSprGrpCenterSet(windowData->grpId, sizeX / 2, sizeY / 2);
        windowData->charEntryMax = (sizeX / 8) * (sizeY / 24) * 5;
        if (windowData->charEntry) {
            HuMemDirectFree(windowData->charEntry);
            windowData->charEntry = HuMemDirectMalloc(HEAP_HEAP,
                                                   sizeof(WINCHARENTRY) * windowData->charEntryMax);
        }
        HuWinFrameSet(window->winId, window->frame);
        HuSprTPLvlSet(windowData->grpId, 0, backgroundAlpha0 / 255.0f);
        HuSprTPLvlSet(windowData->grpId, 1, backgroundAlpha1 / 255.0f);
    }
}

// Resizes the board window currently at the top of the stack.
void MBTopWinSizeSet(s16 sizeX, s16 sizeY)
{
    MBWinSizeSet(winStack[winTop - 1], sizeX, sizeY);
}

// Gets the maximum rendered size of a window's main message, including the message data layout.
void MBWinMesMaxSizeGet(s16 winNo, HuVec2f *size)
{
    MBWIN *window = &MBWinData[winNo];

    HuWinMesMaxSizeGet(1, size, window->mess);
}

// Gets the maximum main message size for the board window at the top of the stack.
void MBTopWinMesMaxSizeGet(HuVec2f *size)
{
    MBWinMesMaxSizeGet(winStack[winTop - 1], size);
}

// Stores a window scale and applies it immediately to an existing window.
void MBWinScaleSet(s16 winNo, float scaleX, float scaleY)
{
    MBWIN *window = &MBWinData[winNo];

    window->scale.x = scaleX;
    window->scale.y = scaleY;
    if (window->winId >= 0) {
        HuWinScaleSet(window->winId, scaleX, scaleY);
    }
}

// Scales the board window currently at the top of the stack.
void MBTopWinScaleSet(float scaleX, float scaleY)
{
    MBWinScaleSet(winStack[winTop - 1], scaleX, scaleY);
}

// Copies a board window's stored scale into the caller's output vector.
void MBWinScaleGet(s16 winNo, HuVec2f *scale)
{
    MBWIN *window = &MBWinData[winNo];

    scale->x = window->scale.x;
    scale->y = window->scale.y;
}

// Copies the scale of the board window currently at the top of the stack.
void MBTopWinScaleGet(HuVec2f *scale)
{
    MBWinScaleGet(winStack[winTop - 1], scale);
}

// Returns the most recently completed choice from the window manager.
int MBTopWinChoiceGet(void)
{
    return topWinChoice;
}

// Returns the completed choice stored for a board window number.
int MBWinChoiceGet(s16 winNo)
{
    return winChoice[winNo];
}

// Marks a board window to hold the process after its message has finished.
void MBWinPause(s16 winNo)
{
    MBWIN *window = &MBWinData[winNo];

    window->pauseF = TRUE;
}

// Marks the board window currently at the top of the stack to pause.
void MBTopWinPause(void)
{
    MBWinPause(winStack[winTop - 1]);
}

// Stores an inserted message and updates the live window when that slot is already visible.
void MBWinInsertMesSet(s16 winNo, u32 insertMes, int insertMesNo)
{
    MBWIN *window = &MBWinData[winNo];

    window->insertMes[insertMesNo] = insertMes;
    if (window->winId >= 0 && window->insertMes[insertMesNo] != MBWIN_MES_NONE) {
        HuWinInsertMesSet(window->winId, window->insertMes[insertMesNo], insertMesNo);
    }
}

// Sets an inserted message in the board window currently at the top of the stack.
void MBTopWinInsertMesSet(u32 insertMes, int insertMesNo)
{
    MBWinInsertMesSet(winStack[winTop - 1], insertMes, insertMesNo);
}

// Reports whether a board window process has finished and cleared its active flag.
BOOL MBWinDoneCheck(s16 winNo)
{
    return winOnF[winNo] == FALSE;
}

// Reports whether the stack is empty or its top board window has finished.
BOOL MBTopWinDoneCheck(void)
{
    if (winTop == 0) {
        return TRUE;
    }
    return MBWinDoneCheck(winStack[winTop - 1]);
}

// Sleeps once per frame until the selected board window finishes.
void MBWinWait(s16 winNo)
{
    while (winOnF[winNo]) {
        HuPrcVSleep();
    }
}

// Waits for the board window currently at the top of the stack when one exists.
void MBTopWinWait(void)
{
    if (winTop == 0) {
        return;
    }
    MBWinWait(winStack[winTop - 1]);
}

// Adds window attributes to the stored state and applies them to a live window.
void MBWinAttrSet(s16 winNo, u32 attr)
{
    MBWIN *window = &MBWinData[winNo];

    window->attr |= attr;
    if (window->winId >= 0) {
        HuWinAttrSet(window->winId, window->attr);
    }
}

// Adds attributes to the board window currently at the top of the stack.
void MBTopWinAttrSet(u32 attr)
{
    MBWinAttrSet(winStack[winTop - 1], attr);
}

// Removes window attributes from the stored state and applies the result to a live window.
void MBWinAttrReset(s16 winNo, u32 attr)
{
    MBWIN *window = &MBWinData[winNo];

    window->attr &= ~attr;
    if (window->winId >= 0) {
        HuWinAttrSet(window->winId, window->attr);
    }
}

// Removes attributes from the board window currently at the top of the stack.
void MBTopWinAttrReset(u32 attr)
{
    MBWinAttrReset(winStack[winTop - 1], attr);
}

// Disables one choice entry in the stored window state before or during display.
void MBWinChoiceDisable(s16 winNo, int choiceNo)
{
    MBWIN *window = &MBWinData[winNo];

    window->choiceDisable[choiceNo] = TRUE;
}

// Disables one choice entry in the board window currently at the top of the stack.
void MBTopWinChoiceDisable(int choiceNo)
{
    MBWinChoiceDisable(winStack[winTop - 1], choiceNo);
}

// Selects a message speed and applies the corresponding engine value to a live window.
void MBWinMesSpeedSet(s16 winNo, int speed)
{
    MBWIN *window = &MBWinData[winNo];

    window->mesSpeed = winSpeedTbl[speed];
    if (window->winId >= 0) {
        HuWinMesSpeedSet(window->winId, window->mesSpeed);
    }
}

// Sets message speed for the board window currently at the top of the stack.
void MBTopWinMesSpeedSet(int speed)
{
    MBWinMesSpeedSet(winStack[winTop - 1], speed);
}

// Sets the message color on a live board window.
void MBWinMesColSet(s16 winNo, int mesCol)
{
    MBWIN *window = &MBWinData[winNo];

    HuWinMesColSet(window->winId, mesCol);
}

// Sets the message color on the board window currently at the top of the stack.
void MBTopWinMesColSet(int mesCol)
{
    MBWinMesColSet(winStack[winTop - 1], mesCol);
}

// Returns the currently highlighted choice from a live board window.
s16 MBWinChoiceNowGet(s16 winNo)
{
    MBWIN *window = &MBWinData[winNo];

    return HuWinChoiceNowGet(window->winId);
}

// Returns the currently highlighted choice from the board window at the top of the stack.
s16 MBTopWinChoiceNowGet(void)
{
    return MBWinChoiceNowGet(winStack[winTop - 1]);
}

// Stores a window priority and applies it immediately when the window is live.
void MBWinPriSet(s16 winNo, s16 prio)
{
    MBWIN *window = &MBWinData[winNo];

    window->prio = prio;
    if (window->winId >= 0) {
        HuWinPriSet(window->winId, window->prio);
    }
}

// Sets priority on the board window currently at the top of the stack.
void MBTopWinPriSet(s16 prio)
{
    MBWinPriSet(winStack[winTop - 1], prio);
}

// Returns the highlighted choice, or -1 when the selected board window is not live.
s16 MBWinChoiceNowGet2(s16 winNo)
{
    MBWIN *window = &MBWinData[winNo];

    if (window->winId < 0) {
        return -1;
    }
    return HuWinChoiceNowGet(window->winId);
}

// Returns the guarded current choice from the board window at the top of the stack.
s16 MBTopWinChoiceNowGet2(void)
{
    return MBWinChoiceNowGet2(winStack[winTop - 1]);
}

// In tutorial mode, forces player 0; otherwise allows all human-player pads for -1, disables all
// pads for a computer player, or allows only the selected human player's pad, then applies the
// mask.
void MBWinPlayerDisable(s16 winNo, int playerNo)
{
    MBWIN *window = &MBWinData[winNo];
    u8 disabledPlayers;
    int playerIndex;

    if (_CheckFlag(65551)) {
        window->playerNo = 0;
        disabledPlayers = ~HUWIN_PLAYER_1;
    } else {
        window->playerNo = playerNo;
        if (window->playerNo == -1) {
            disabledPlayers = HUWIN_PLAYER_ALL;
            for (playerIndex = 0; playerIndex < MBPlayerNum; playerIndex++) {
                if (GwPlayer[playerIndex].comF == FALSE) {
                    disabledPlayers &= ~(1 << GwPlayer[playerIndex].padNo);
                }
            }
        } else if (GwPlayer[window->playerNo].comF) {
            disabledPlayers = HUWIN_PLAYER_ALL;
        } else {
            disabledPlayers = ~(1 << GwPlayer[window->playerNo].padNo);
        }
    }
    if (window->winId >= 0) {
        HuWinDisablePlayerReset(window->winId, MBWIN_PLAYER_DISABLE_RESET_MASK);
        HuWinDisablePlayerSet(window->winId, disabledPlayers);
    }
}

// Sets controller access for the board window currently at the top of the stack.
void MBTopWinPlayerDisable(int playerNo)
{
    MBWinPlayerDisable(winStack[winTop - 1], playerNo);
}

// Reads the message's computer wait count and prepares automatic A presses outside the tutorial.
static void KeyWaitInit(MBWIN *window)
{
    int keyWaitCount;

    if (_CheckFlag(65551)) {
        return;
    }
    keyWaitCount = HuWinKeyWaitNumGet(window->mess);
    if (keyWaitCount) {
        HuWinComKeyReset();
        KeyWaitSet(window, keyWaitCount);
    }
}

// Queues the requested message waits for all-computer games or a selected computer player; returns
// without queuing if the count is zero or no eligible computer player is selected.
static void KeyWaitSet(MBWIN *window, int keyWaitCount)
{
    s32 key[8] = {};
    int playerIndex;
    int delayFrames;

    if (keyWaitCount == 0) {
        return;
    }
    if (MBPlayerAllComCheck()) {
        key[0] = key[1] = key[2] = key[3] = PAD_BUTTON_A;
    } else {
        if (window->playerNo == -1) {
            return;
        }
        if (!GwPlayer[window->playerNo].comF) {
            return;
        }
        for (playerIndex = 0; playerIndex < MBPlayerNum; playerIndex++) {
            int padNumber = GwPlayer[playerIndex].padNo;
            if (window->playerNo == playerIndex) {
                key[padNumber] |= PAD_BUTTON_A;
            }
        }
    }
    delayFrames = GWComKeyDelayGet() * 1.5f;
    for (playerIndex = 0; playerIndex < keyWaitCount; playerIndex++) {
        HuWinComKeyWait(key[0], key[1], key[2], key[3], delayFrames);
    }
}

// Installs the computer choice hook on the board window currently at the top of the stack.
void MBTopWinComKeyHookSet(MBWINCOMKEYHOOK comKeyHook)
{
    s16 windowNumber = winStack[winTop - 1];
    MBWIN *window = &MBWinData[windowNumber];

    window->comKeyHook = comKeyHook;
}

// Shows or hides a live board window while preserving the requested process state.
void MBWinDispSet(s16 winNo, BOOL dispF)
{
    MBWIN *window = &MBWinData[winNo];

    if (window->proc == NULL || window->winId < 0) {
        return;
    }
    if (dispF) {
        HuWinDispOn(window->winId);
    } else {
        HuWinDispOff(window->winId);
    }
}

// Shows or hides the board window currently at the top of the stack.
void MBTopWinDispSet(BOOL dispF)
{
    MBWinDispSet(winStack[winTop - 1], dispF);
}

// Applies pause display visibility to every active board window.
void MBWinPauseHook(BOOL dispF)
{
    int windowIndex;

    for (windowIndex = 1; windowIndex < MBWIN_MAX; windowIndex++) {
        if (winOnF[windowIndex]) {
            MBWinDispSet(windowIndex, dispF);
        }
    }
}

// Returns the engine window ID stored for a board window number.
HUWINID MBWinIDGet(s16 winNo)
{
    MBWIN *window = &MBWinData[winNo];

    return window->winId;
}

// Returns the engine window ID for the board window at the top of the stack.
HUWINID MBTopWinIDGet(void)
{
    return MBWinIDGet(winStack[winTop - 1]);
}

// Computes the screen centered position needed for a board window's message and stored minimum
void MBWinCenterGet(s16 winNo, HuVec2f *pos)
{
    MBWIN *window = &MBWinData[winNo];
    HuVec2f size;

    MBWinMesMaxSizeGet(winNo, &size);
    if (window->size.x > size.x) {
        size.x = window->size.x;
    }
    if (window->size.y > size.y) {
        size.y = window->size.y;
    }
    pos->x = HU_DISP_CENTERX - (size.x / 2);
    pos->y = HU_DISP_CENTERY - (size.y / 2);
}

// Replaces a window's main message, reapplies inserted messages, and recenters the live window.
void MBWinCenterInsertGet(s16 winNo, u32 mess)
{
    MBWIN *window = &MBWinData[winNo];
    int insertIndex;

    window->mess = mess;
    if (window->winId >= 0) {
        for (insertIndex = 0; insertIndex < HUWIN_INSERTMES_MAX; insertIndex++) {
            if (window->insertMes[insertIndex] != MBWIN_MES_NONE) {
                HuWinInsertMesSet(window->winId, window->insertMes[insertIndex], insertIndex);
            }
        }
        HuWinMesSet(window->winId, window->mess);
    }
    MBWinCenterSet(winNo);
}

// Replaces the main message in the board window currently at the top of the stack and recenters it.
void MBTopWinCenterInsertGet(u32 mess)
{
    MBWinCenterInsertGet(winStack[winTop - 1], mess);
}

// Builds a button icon message in the window's trigger buffer and installs it as an inserted message.
void MBWinPadTrigInsertMesSet(s16 winNo, int padType, int insertMesNo)
{
    int playerNo = GwSystem.turnPlayerNo;
    MBWIN *window = &MBWinData[winNo];
    u8 *buf = window->padTrigMes;
    int grpNo;
    int grpComF;
    int comF;
    int teamF;

    if (padType == 3) {
        BOOL useTeam = FALSE;

        teamF = GwSystem.tagF;
        if (teamF && GwSystem.team) {
            useTeam = TRUE;
        }
        if (!useTeam) {
            padType = 0;
        } else if (playerNo >= 0) {
            grpNo = MBPlayerGrpFind(playerNo);
            comF = GwPlayer[playerNo].comF;
            grpComF = GwPlayer[grpNo].comF;
            if (comF ^ grpComF) {
                if (grpComF) {
                    padType = MBPadStkTypeGet(playerNo);
                } else {
                    padType = MBPadStkTypeGet(grpNo);
                }
            }
        }
    }
    if (padType <= 0) {
        *buf++ = 0xE;
        *buf++ = 1;
        *buf++ = 0;
    } else {
        if (padType & 1) {
            *buf++ = 0xE;
            *buf++ = 1;
        }
        if (padType & 2) {
            *buf++ = 0xE;
            *buf++ = 0xB;
        }
        *buf++ = 0;
    }
    window->insertMes[insertMesNo] = MESSNUM_PTR(window->padTrigMes);
    if (window->winId >= 0 && window->insertMes[insertMesNo] != MBWIN_MES_NONE) {
        HuWinInsertMesSet(window->winId, window->insertMes[insertMesNo], insertMesNo);
    }
}

// Same as MBWinPadTrigInsertMesSet, but builds control stick icon messages.
void MBWinPadStkInsertMesSet(s16 winNo, int padType, int insertMesNo)
{
    int playerNo = GwSystem.turnPlayerNo;
    MBWIN *window = &MBWinData[winNo];
    u8 *buf = window->padStkMes;
    int grpNo;
    int grpComF;
    int comF;
    int teamF;

    if (padType == 3) {
        BOOL useTeam = FALSE;

        teamF = GwSystem.tagF;
        if (teamF && GwSystem.team) {
            useTeam = TRUE;
        }
        if (!useTeam) {
            padType = 0;
        } else if (playerNo >= 0) {
            grpNo = MBPlayerGrpFind(playerNo);
            comF = GwPlayer[playerNo].comF;
            grpComF = GwPlayer[grpNo].comF;
            if (comF ^ grpComF) {
                if (grpComF) {
                    padType = MBPadStkTypeGet(playerNo);
                } else {
                    padType = MBPadStkTypeGet(grpNo);
                }
            }
        }
    }
    if (padType <= 0) {
        *buf++ = 0xE;
        *buf++ = 3;
        *buf++ = 0;
    } else {
        if (padType & 1) {
            *buf++ = 0xE;
            *buf++ = 9;
        }
        if (padType & 2) {
            *buf++ = 0xE;
            *buf++ = 7;
        }
        *buf++ = 0;
    }
    window->insertMes[insertMesNo] = MESSNUM_PTR(window->padStkMes);
    if (window->winId >= 0 && window->insertMes[insertMesNo] != MBWIN_MES_NONE) {
        HuWinInsertMesSet(window->winId, window->insertMes[insertMesNo], insertMesNo);
    }
}

// Unreferenced stub that returns zero.
int fn_801716AC(void)
{
    return 0;
}
