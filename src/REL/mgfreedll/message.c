/* mgfreedll: message and help windows, wipes and the camera move. */
#include "dolphin.h"
#include "REL/mgfreedll.h"

/* Name message of each character (not used). */
u32 lbl_1_data_3618[12] = {
    0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009, 0x1000A, 0x1000B
};

/* .bss, declared last address first. */
HUWINID lbl_1_bss_AD4;
HUWINID lbl_1_bss_AD2;
HUWINID lbl_1_bss_AD0;

/* Create the message window (AD4) and the help window (AD2, starts hidden). */
void fn_1_8B64(void)
{
    HuWinInit(1);
    lbl_1_bss_AD4 = HuWinExCreateFrame(16.0f, 380.0f, 456, 64, -1, 7);
    HuWinAttrSet(lbl_1_bss_AD4, 0x800);
    HuWinMesSpeedSet(lbl_1_bss_AD4, 1);
    fn_1_8F8C();
    HuWinAttrSet(lbl_1_bss_AD4, 0x4000);
    HuWinPriSet(lbl_1_bss_AD4, 0);
    lbl_1_bss_AD0 = -1;
    lbl_1_bss_AD2 = HuWinExCreateFrame(16.0f, 406.0f, 456, 64, -1, 6);
    HuWinBGTPLvlSet(lbl_1_bss_AD2, 0.0f);
    HuWinMesSpeedSet(lbl_1_bss_AD2, 0);
    HuWinAttrSet(lbl_1_bss_AD2, 0x800);
    HuWinPriSet(lbl_1_bss_AD2, 3);
    if (lbl_1_data_3388 != 0) {
        HuWinMesSet(lbl_1_bss_AD2, 0x20005);
    } else {
        HuWinMesSet(lbl_1_bss_AD2, 0x20003);
    }
    HuWinDispOff(lbl_1_bss_AD2);
}

/* Set the attribute bits of the current message window. */
void WinAttrSet(u32 attr)
{
    HuWinAttrSet(lbl_1_bss_AD4, attr);
}

/* Clear the attribute bits of the current message window. */
void WinAttrReset(u32 attr)
{
    HuWinAttrReset(lbl_1_bss_AD4, attr);
}

/* Set the message of the current message window. */
void WinMesSet(u32 messNum)
{
    HuWinMesSet(lbl_1_bss_AD4, messNum);
}

/* Show the confirm window. */
void ConfirmWinOn(void)
{
    HuWinDispOn(lbl_1_bss_AD2);
}

/* Hide the confirm window. */
void ConfirmWinOff(void)
{
    HuWinDispOff(lbl_1_bss_AD2);
}

/* Open the current message window when it differs from the last one opened (bss_AD0). */
void WinOpenIfChanged(void)
{
    if (lbl_1_bss_AD0 != lbl_1_bss_AD4) {
        HuWinExOpen(lbl_1_bss_AD4);
        lbl_1_bss_AD0 = lbl_1_bss_AD4;
    }
}

/* Close the current message window when one is open, and clear bss_AD0. */
void WinCloseCurrent(void)
{
    if (lbl_1_bss_AD0 != -1) {
        HuWinExClose(lbl_1_bss_AD0);
        lbl_1_bss_AD0 = -1;
    }
}

/* Wait for the current message window to finish its message. */
void WinWaitCurrent(void)
{
    if (lbl_1_bss_AD0 != -1) {
        HuWinMesWait(lbl_1_bss_AD0);
    }
}

/* Return the choice selected in the current message window. */
s16 WinChoiceGet(s16 choiceNo)
{
    return HuWinChoiceGet(lbl_1_bss_AD0, choiceNo);
}

/* Insert a message into the current message window. */
void WinInsertMesSet(u32 messNum, s16 insertMesNo)
{
    HuWinInsertMesSet(lbl_1_bss_AD4, messNum, insertMesNo);
}

/* Sleep for 120 frames. */
void MenuSleep120(void)
{
    HuPrcSleep(120);
}

/* Let only human players control the message window. */
void fn_1_8F8C(void)
{
    s32 i;
    u8 comBits;

    comBits = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom != 0) {
            comBits |= 1 << i;
        }
    }
    HuWinDisablePlayerReset(lbl_1_bss_AD4, 0xFF);
    HuWinDisablePlayerSet(lbl_1_bss_AD4, comBits);
}

/* Start wipe mode 1 and wait until it ends. */
void WipeWait1(void)
{
    WipeCreate(1, 0, 60);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
}

/* Start wipe mode 2 and wait until it ends. */
void WipeWait2(void)
{
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
}

/* Move the cameras to a view over the given frames and wait out the move. */
void CameraMoveWait(OMCAMERAVIEW *view, s32 frames, u32 cameraSelection)
{
    s32 i;

    omCameraViewMoveSimpleMulti(cameraSelection, view, frames);
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
    }
}
