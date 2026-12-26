/*
 * bdresultdll unit 4 (.text 0x1DC48..0x1E684): host dialogue steps called from main.c.
 * Own constant pool (8.0f at .rodata 0x1118) and data table (C70).
 */

#include "REL/bdresultdll.h"

/* Data (.data) */
u32 lbl_1_data_C70[12][12] = { 0xA000D, 0xA000E, 0xA000F, 0xA0010, 0xA0011, 0xA0012, 0xA0013, 0xA0014, 0xA0015, 0xA0014, 0x0, 0x0, 0xA0016, 0xA000E, 0xA0017, 0xA0010, 0xA0018, 0xA0012, 0xA0013, 0xA0014, 0xA0019, 0xA0014, 0x0, 0x0, 0xA001A, 0xA000E, 0xA001B, 0xA0010, 0xA001C, 0xA0012, 0xA0013, 0xA0014, 0xA001D, 0xA0014, 0x0, 0x0, 0xA001E, 0xA000E, 0xA001F, 0xA0010, 0xA0020, 0xA0012, 0xA0013, 0xA0014, 0xA0021, 0xA0014, 0x0, 0x0, 0xA0022, 0xA000E, 0xA0023, 0xA0010, 0xA0024, 0xA0012, 0xA0013, 0xA0014, 0xA0025, 0xA0014, 0x0, 0x0, 0xA0026, 0xA000E, 0xA0027, 0xA0010, 0xA0028, 0xA0012, 0xA0013, 0xA0014, 0xA0029, 0xA0014, 0x0, 0x0, 0xA0031, 0xA0032, 0xA0036, 0xA0037, 0xA0038, 0xA0039, 0xA003A, 0xA0034, 0xA0035, 0xA0034, 0xA0033, 0xA0034, 0xA003B, 0xA0032, 0xA003D, 0xA0037, 0xA003E, 0xA0039, 0xA003A, 0xA0034, 0xA003C, 0xA0034, 0xA0033, 0xA0034, 0xA003F, 0xA0032, 0xA0041, 0xA0037, 0xA0042, 0xA0039, 0xA003A, 0xA0034, 0xA0040, 0xA0034, 0xA0033, 0xA0034, 0xA0043, 0xA0032, 0xA0045, 0xA0037, 0xA0046, 0xA0039, 0xA003A, 0xA0034, 0xA0044, 0xA0034, 0xA0033, 0xA0034, 0xA0047, 0xA0032, 0xA0049, 0xA0037, 0xA004A, 0xA0039, 0xA003A, 0xA0034, 0xA0048, 0xA0034, 0xA0033, 0xA0034, 0xA004B, 0xA0032, 0xA004D, 0xA0037, 0xA004E, 0xA0039, 0xA003A, 0xA0034, 0xA004C, 0xA0034, 0xA0033, 0xA0034 };

/* Host dialogue steps: set motion, open the window, show a message, wait, return to idle. */
void fn_1_1DC48(void)
{
    fn_1_CAEC(3, 8.0f, 0);
    fn_1_17048();
    fn_1_16E80(0xA0000);
    fn_1_17100();
}

void fn_1_1DC8C(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA0001);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}
void fn_1_1DCF4(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA0002);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

void fn_1_1DD5C(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA0003);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

void fn_1_1DDC4(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA0004);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

void fn_1_1DE2C(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA0005);
    fn_1_17100();
    fn_1_16E80(0xA0006);
    fn_1_17100();
    fn_1_16E80(0xA0007);
    fn_1_17100();
    fn_1_16E80(0xA0008);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

/* Same dialogue shape, but three message slots are filled with the given player-name messages first. */
void fn_1_1DEC4(s32 nameA, s32 nameB, s32 nameC)
{
    fn_1_171BC(0xA0064 + nameA, 0);
    fn_1_171BC(0xA0064 + nameB, 1);
    fn_1_171BC(0xA0064 + nameC, 2);
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA0009);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

/* One name slot, then one of three messages chosen by `variant`. */
s32 fn_1_1DF74(s32 name, s32 variant)
{
    u32 mess;

    fn_1_171BC(0xA0064 + name, 0);
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    if (variant == 0) {
        mess = 0xA000A;
    } else if (variant == 1) {
        mess = 0xA000B;
    } else if (variant == 2) {
        mess = 0xA000C;
    }
    fn_1_16E80(mess);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

/* Shows the first message of row `row` in the dialogue table. */
s32 fn_1_1E03C(s32 row)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(lbl_1_data_C70[row][0]);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

/* Plays the dialog lines for a result case (kind 2 or 3), `alt` selects the second row set at +6. */
s32 fn_1_1E0B8(s32 idx, s32 kind, s32 alt, s32 team)
{
    s32 offset = 0;

    if (alt != 0) {
        offset = 6;
    }
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    if (kind == 2) {
        fn_1_16E80(lbl_1_data_C70[idx + offset][2]);
        fn_1_17100();
        if (alt == 1) {
            fn_1_16E80(lbl_1_data_C70[idx + offset][3]);
            fn_1_17100();
        }
    } else if (kind == 3) {
        fn_1_16E80(lbl_1_data_C70[idx + offset][4]);
        fn_1_17100();
        if (alt == 1) {
            fn_1_16E80(lbl_1_data_C70[idx + offset][5]);
            fn_1_17100();
        }
    }
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

/* Plays the dialog lines for a result case (kind 0 to 4), `alt` selects the second row set at +6. */
s32 fn_1_1E1EC(s32 idx, s32 kind, s32 alt, s32 team)
{
    s32 offset = 0;
    volatile s32 kindCopy = kind;

    if (alt != 0) {
        offset = 6;
    }
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    if (kind == 1) {
        fn_1_16E80(lbl_1_data_C70[idx + offset][1]);
        fn_1_17100();
    } else if (kind == 2) {
        if (alt == 0) {
            fn_1_16E80(lbl_1_data_C70[idx + offset][3]);
            fn_1_17100();
        } else {
            fn_1_16E80(lbl_1_data_C70[idx + offset][10]);
            fn_1_17100();
            fn_1_16E80(lbl_1_data_C70[idx + offset][11]);
            fn_1_17100();
        }
    } else if (kind == 3) {
        fn_1_16E80(lbl_1_data_C70[idx + offset][5]);
        fn_1_17100();
    } else if (kind == 4) {
        fn_1_16E80(lbl_1_data_C70[idx + offset][6]);
        fn_1_17100();
        fn_1_16E80(lbl_1_data_C70[idx + offset][7]);
        fn_1_17100();
    } else if (kind == 0) {
        fn_1_16E80(lbl_1_data_C70[idx + offset][8]);
        fn_1_17100();
        fn_1_16E80(lbl_1_data_C70[idx + offset][9]);
        fn_1_17100();
    }
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

void fn_1_1E3E4(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_17048();
    fn_1_16E80(0xA002A);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

/* Plays the closing dialog lines, choosing the opening line from `first` and `alt`. */
void fn_1_1E44C(s32 first, s32 alt)
{
    fn_1_17048();
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    if (first == 0) {
        fn_1_16E80(0xA002B);
        fn_1_17100();
    } else {
        if (alt == 0) {
            fn_1_16E80(0xA004F);
        } else {
            fn_1_16E80(0xA006A);
        }
        fn_1_17100();
    }
    fn_1_16E80(0xA002C);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

void fn_1_1E508(s32 arg)
{
    fn_1_CAEC(2, 8.0f, 0x40000001);
    fn_1_17048();
    if (arg == 0) {
        fn_1_16E80(0xA002D);
        fn_1_17100();
    } else {
        fn_1_16E80(0xA0050);
        fn_1_17100();
    }
    fn_1_CAEC(0, 8.0f, 0x40000001);
}

void fn_1_1E594(void)
{
    fn_1_CAEC(2, 8.0f, HU3D_MOTATTR_LOOP);
    fn_1_16E80(0xA002E);
    fn_1_17100();
    fn_1_CAEC(0, 8.0f, HU3D_MOTATTR_LOOP);
}

void fn_1_1E5F8(s32 arg)
{
    fn_1_CAEC(2, 8.0f, 0x40000001);
    fn_1_17048();
    if (arg == 0) {
        fn_1_16E80(0xA002F);
        fn_1_17100();
    } else {
        fn_1_16E80(0xA0051);
        fn_1_17100();
    }
    fn_1_CAEC(0, 8.0f, 0x40000001);
}
