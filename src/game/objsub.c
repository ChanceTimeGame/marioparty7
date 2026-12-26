// Object-system helpers: minigame/mode system setup, rumble and pad status.
#include "game/object.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/window.h"

#define OM_GAME_EXIT_CHECK_PRIO 32732

// Set by minigame mode flow when its pause menu should offer an exit action.
extern BOOL MgPauseExitF;

void GMesExitCheck(OMOBJ *obj);

// Called by mode and minigame setup after creating its object manager.
// Resets each player's minigame coin and score (8 players in MP7), and the
// bonus coins unless flag 0x10010 (practice mode in MP6) is set. Sets the
// default viewport and pause behavior, initializes the message windows and
// installs the optional pause-menu exit callback.
void omGameSysInit(HUPROCESS *objman)
{
    int playerNo;
    OMOBJ *exitCheckObj;

    omSystemKeyCheckSetup(objman);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    omSysPauseEnable(0);

    for (playerNo = 0; playerNo < 8; playerNo++) {
        if (!_CheckFlag(0x10010)) {
            GwPlayer[playerNo].mgCoinBonus = 0;
        }
        GwPlayer[playerNo].mgCoin = 0;
        GwPlayer[playerNo].mgScore = 0;
    }

    if (MgPauseExitF) {
        exitCheckObj = omAddObjEx(objman, OM_GAME_EXIT_CHECK_PRIO, 0, 0, -1, GMesExitCheck);
        // Keep the exit callback active while pause handling stops other objects.
        omSetStatBit(exitCheckObj, (1 << 5) | (1 << 7));
    }
    HuWinInit(0);
}

// Requests rumble on the player's pad only when no wipe transition is active,
// vibration is enabled and the player is human.
void omVibrate(s16 playerNo, s16 maxTime, s16 offTime, s16 onTime)
{
    if (!WipeStatGet() && GWVibrateGet() != FALSE && GwPlayerConf[playerNo].iscom == 0) {
        HuPadRumbleSet(GwPlayerConf[playerNo].padNo, maxTime, offTime, onTime);
    }
}

// Reads a pad status; the legacy -4 status is mapped to 0 (no error).
s16 omPadDisableChk(s16 padNo)
{
    s16 padStatus = HuPadStatGet(padNo);
    if (padStatus == -4) {
        return 0;
    }
    return padStatus;
}
