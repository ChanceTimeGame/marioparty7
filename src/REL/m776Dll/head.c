#include "dolphin.h"

/* m776Dll head: table-based trig helpers. */

extern f32 lbl_1_bss_54[4096];

/* cosine, angle in radians */
f32 fn_1_0(f32 angle)
{
    return lbl_1_bss_54[((s32)(0.5 * (0.3183098861837907 * (4096.0f * angle)) - 0.5) + 0x40000000) % 4096];
}

/* sine, angle in radians */
f32 fn_1_84(f32 angle)
{
    return lbl_1_bss_54[((s32)(0.5 * (0.3183098861837907 * (4096.0f * angle)) - 0.5) + 0x40000000 - 0x400) % 4096];
}

/* cosine, angle in degrees */
f32 fn_1_10C(f32 deg)
{
    return lbl_1_bss_54[((s32)((1.0f / 360.0f) * (4096.0f * deg) - 0.5f) + 0x40000000) % 4096];
}

/* sine, angle in degrees */
f32 fn_1_180(f32 deg)
{
    return lbl_1_bss_54[((s32)((1.0f / 360.0f) * (4096.0f * deg) - 0.5f) + 0x40000000 - 0x400) % 4096];
}
