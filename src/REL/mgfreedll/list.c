/* mgfreedll: menu messages and the name windows of the minigame list. */
#include "dolphin.h"
#include "REL/mgfreedll.h"

/* .bss, declared last address first. */
HUWINID lbl_1_bss_AE4[8];
HUWINID lbl_1_bss_AD8[6];

/* Show a message in the current window (mode 0 or other) and wait for it to finish. */
void MenuMesShow(s32 mode)
{
    WinOpenIfChanged();
    if (mode != 0) {
        WinMesSet(0x1F0000);
    } else {
        WinMesSet(0x1F0009);
    }
    WinWaitCurrent();
}

/* Show message 0x230001 and return the choice picked in it. */
s16 MenuChoiceMesA(void)
{
    WinOpenIfChanged();
    WinMesSet(0x230001);
    WinWaitCurrent();
    return WinChoiceGet(-1);
}

/* Show message 0x1F000A (mode 0) or 0x1F0001 and return the choice, defaulting to 1 when none. */
s16 MenuChoiceMesB(s32 mode)
{
    s16 choice;

    choice = 0;
    WinOpenIfChanged();
    if (mode != 0) {
        WinMesSet(0x1F0001);
    } else {
        WinMesSet(0x1F000A);
    }
    WinWaitCurrent();
    choice = WinChoiceGet(-1);
    if (choice == -1) {
        choice = 1;
    }
    return choice;
}
/* Create the eight name windows (two columns of four) and the counter window below them. */
void fn_1_920C(void)
{
    s16 i;

    for (i = 0; i < MGFREE_VIEW_MAX; i++) {
        lbl_1_bss_AE4[i] = HuWinExCreateFrame((i % 2) * 262 + 25, (i / 2) * 32 + 242, 300, 42, -1, 0);
        HuWinPriSet(lbl_1_bss_AE4[i], 8);
        HuWinBGTPLvlSet(lbl_1_bss_AE4[i], 0.0f);
    }
    lbl_1_bss_AD8[0] = HuWinExCreateFrame(476.0f, (i / 2) * 32 + 244, 300, 42, -1, 0);
    HuWinPriSet(lbl_1_bss_AD8[0], 8);
    HuWinBGTPLvlSet(lbl_1_bss_AD8[0], 0.0f);
    HuWinScaleSet(lbl_1_bss_AD8[0], 0.6f, 0.6f);
    fn_1_7D48();
}

/* Show the name windows row by row, faster for each row, then the counter window. */
void fn_1_93FC(void)
{
    s32 delay[MGFREE_VIEW_MAX] = { 4, 4, 3, 3, 2, 2, 1, 1 };
    s16 i;

    for (i = 0; i < MGFREE_VIEW_MAX; i += 2) {
        HuWinDispOn(lbl_1_bss_AE4[i]);
        HuWinDispOn(lbl_1_bss_AE4[i + 1]);
        HuPrcSleep(delay[i]);
    }
    HuWinDispOn(lbl_1_bss_AD8[0]);
}

/* Show all name windows and the counter window at once. */
void fn_1_94E0(void)
{
    s16 i;

    for (i = 0; i < MGFREE_VIEW_MAX; i += 2) {
        HuWinDispOn(lbl_1_bss_AE4[i]);
        HuWinDispOn(lbl_1_bss_AE4[i + 1]);
    }
    HuWinDispOn(lbl_1_bss_AD8[0]);
}

/* Hide the eight-window message set and the single window at AD8. */
void WinHideSet8(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        HuWinDispOff(lbl_1_bss_AE4[i]);
    }
    HuWinDispOff(lbl_1_bss_AD8[0]);
}
