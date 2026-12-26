#include "game/pad.h"

u16 MBPadDStkRepGetAll(void)
{
    u16 btn = 0;
    int i;
    for (i = 0; i < 4; i++) {
        if (!HuPadStatGet(i)) {
            btn |= HuPadDStkDown[i];
        }
    }
    return btn;
}

u16 MBPadBtnDownGetAll(void)
{
    u16 btn = 0;
    int i;
    for (i = 0; i < 4; i++) {
        if (!HuPadStatGet(i)) {
            btn |= HuPadBtnDown[i];
        }
    }
    return btn;
}
