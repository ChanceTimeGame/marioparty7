#ifndef _GAME_PRINTFUNC_H
#define _GAME_PRINTFUNC_H

#include "dolphin.h"

#define FONT_COLOR_YELLOW 14
#define FONT_COLOR_WHITE 15

void pfInit(void);
void pfClsScr(void);
void pfDrawFonts(void);

s16 print8(s16 x, s16 y, f32 scale, char *str, ...);
s16 printWin(s16 x, s16 y, s16 w, s16 h, GXColor *color);

extern s32 fontcolor;

#endif
