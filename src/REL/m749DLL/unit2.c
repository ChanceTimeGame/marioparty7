#define MATH_CPLUSPLUS_INLINE
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "game/pad.h"
#include "humath.h"
#include "string.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/animdata.h"
#include "REL/std_views.h"

typedef struct M741ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 f8;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y; -1 = unlimited */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M741SCOREBOX;
typedef struct M708SBox_s M708SBOX;
struct M708SBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 gid;
    /* 0x08 */ s32 visible;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 ax;
    /* 0x18 */ s32 bx;
    /* 0x1C */ s32 ay;
    /* 0x20 */ s32 by;
    /* 0x24 */ f32 posX;
    /* 0x28 */ f32 posY;
};

M741SCOREBOX *fn_1_27800(M741SCOREBOX *self, s32 w, s32 h);
M708SBOX *fn_1_278BC(M708SBOX *self, s32 n, s32 unused, s32 charNo);
typedef struct M701ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box; /* MgScoreBox group id */
    /* 0x08 */ s32 rows; /* 0 = plain box, 1 = one character, n = n characters */
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y of the centre; -1 = no limit */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M701SCOREBOX;

M701SCOREBOX * fn_1_27970(M701SCOREBOX *self, s32 n, s32 unused, u8 *charNo, s32 num);
void fn_1_27A54(M741SCOREBOX *self);
M741SCOREBOX *fn_1_27AEC(M741SCOREBOX *self, s16 del);
f32 fn_1_27B50(M741SCOREBOX *self);
f32 fn_1_27B58(M741SCOREBOX *self);
f32 fn_1_27C24(M741SCOREBOX *self);
s32 fn_1_27C7C(M741SCOREBOX *self);
void fn_1_27CEC(M741SCOREBOX *self, f32 x, f32 y);
void fn_1_27F40(M741SCOREBOX *self, s32 a, s32 b, s32 c, s32 d);
void fn_1_27FA8(M741SCOREBOX *self, s32 x);
void fn_1_27FE4(M741SCOREBOX *self, s32 x);
void fn_1_28024(M741SCOREBOX *self, s32 x);
void fn_1_28064(M741SCOREBOX *self, s32 x);
void fn_1_280A4(M741SCOREBOX *self, s32 color);
void fn_1_280E4(M741SCOREBOX *self, f32 level);
/* unknown prototype: MgScoreBoxCharColorSet <- m725DLL:MgScoreBoxCharColorSet */
/* unknown prototype: MgScoreBoxCreate <- m725DLL:MgScoreBoxCreate */
s16 MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
/* unknown prototype: MgScoreBoxCreateCharMulti <- m725DLL:MgScoreBoxCreateCharMulti */
/* unknown prototype: MgScoreBoxDispSet <- m725DLL:MgScoreBoxDispSet */
/* unknown prototype: MgScoreBoxKill <- m725DLL:MgScoreBoxKill */
/* unknown prototype: MgScoreBoxPosSet <- m725DLL:MgScoreBoxPosSet */
/* unknown prototype: MgScoreBoxTPLvlSet <- m725DLL:MgScoreBoxTPLvlSet */
void fn_1_13F2C(void *obj);
M741SCOREBOX *fn_1_27AEC(M741SCOREBOX *self, s16 del);
void *lbl_1_data_16C8[4] = { 0, 0, fn_1_27AEC, 0 };


#pragma dont_inline on
/* fn_1_27800 <- m725DLL:fn_1_2DD00 (100%) */
/* Score box ctor: the box is 0x10 wider than asked; size is rounded up to 16 with a 0x30 minimum. */
M741SCOREBOX *fn_1_27800(M741SCOREBOX *self, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    self->vtbl = lbl_1_data_16C8;
    self->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    self->f8 = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    self->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    self->h = h3;
    fn_1_27A54(self);
    return self;
}

/* fn_1_278BC <- m725DLL:fn_1_2DDBC (93%) */
/* fn_1_278BC <- m708DLL:fn_1_218D0 (93%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_278BC {
inline u32 minWidth(u32 w) { return w < 0x30 ? 0x30 : w; }
extern "C" M708SBOX *fn_1_278BC(M708SBOX *self, s32 n, s32 unused, s32 charNo)
{
    self->vtbl = lbl_1_data_16C8;
    self->gid = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    self->visible = 1;
    self->w = minWidth((n + 0x3E) & ~0xF);
    self->h = 0x30;
    fn_1_27A54((M741SCOREBOX *)self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_27970 <- m725DLL:fn_1_2DE70 (80%) */
/* Score box ctor with several character faces (n faces of 0x22 pixels plus a 5 pixel margin before the content). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27970 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
inline u32 minWidth(u32 w) { return w < 0x30 ? 0x30 : w; }
inline u32 boxWidth(u32 w) { return minWidth(w); }
extern "C" M701SCOREBOX *fn_1_27970(M701SCOREBOX *self, s32 n, s32 unused, u8 *charNo, s32 num)
{
    self->vtbl = &lbl_1_data_16C8;
    self->box = MgScoreBoxCreateCharMulti(n + iconWidth(num) + 8, 0x30, num, charNo);
    self->rows = num;
    self->w = boxWidth((n + iconWidth(num) + 0x17) & ~0xF);
    self->h = 0x30;
    fn_1_27A54((M741SCOREBOX *)self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_27A54 <- m725DLL:fn_1_2DF54 (100%) */
/* Reset to the default layout: hidden, margins 0x10/0x230/0x28/0x1B8, at the origin. */
void fn_1_27A54(M741SCOREBOX *self)
{
    fn_1_280E4(self, 0.0f);
    fn_1_27F40(self, 0x10, 0x230, 0x28, 0x1B8);
    self->x = 0.0f;
    self->y = 0.0f;
    MgScoreBoxPosSet((s16)self->box, 0.0f, 0.0f);
}

/* fn_1_27AEC <- m725DLL:fn_1_2DFEC (89%) */
/* Score box dtor. */
M741SCOREBOX *fn_1_27AEC(M741SCOREBOX *self, s16 del)
{
    if (self != 0) {
        self->vtbl = lbl_1_data_16C8;
        MgScoreBoxKill((s16)self->box);
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}

/* fn_1_27B50 <- m725DLL:fn_1_2E050 (100%) */
/* fn_1_27B50 <- m741DLL:fn_1_27480 (100%) */
f32 fn_1_27B50(M741SCOREBOX *self)
{
    return self->y;
}

/* fn_1_27B58 <- m725DLL:fn_1_2E058 (64%) */
/* Y of the first row: box y minus half the height plus the header/row offset. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27B58 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};
inline s32 iconsOf(s32 count) { return iconWidth(count); }
extern "C" f32 fn_1_27B58(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_27C24 <- m725DLL:fn_1_2E124 (100%) */
/* Right end of the content: box x plus half the width minus 8. */
f32 fn_1_27C24(M741SCOREBOX *self)
{
    return self->x + (self->w / 2) - 8.0f;
}

/* fn_1_27C7C <- m725DLL:fn_1_2E17C (70%) */
/* Content width: the box width minus the face column (or a 16 pixel margin without faces). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_27C7C {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};
inline s32 iconsOf(s32 count) { return iconWidth(count); }
extern "C" s32 fn_1_27C7C(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_27CEC <- m725DLL:fn_1_2E1EC (100%) */
/* Move the box, clamped to the margins. */
void fn_1_27CEC(M741SCOREBOX *self, f32 x, f32 y)
{
    f32 minX;
    f32 maxX;
    f32 minY;
    f32 maxY;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 nx;
    f32 ny;

    if (self->lim[0] < 0) {
        a = x;
    } else {
        a = (f32)self->lim[0];
    }
    minX = a;
    if (self->lim[1] < 0) {
        b = x;
    } else {
        b = (f32)self->lim[1];
    }
    maxX = b;
    if (self->lim[2] < 0) {
        c = y;
    } else {
        c = (f32)self->lim[2];
    }
    minY = c;
    if (self->lim[3] < 0) {
        d = y;
    } else {
        d = (f32)self->lim[3];
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    self->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    self->y = ny;
    MgScoreBoxPosSet((s16)self->box, self->x, self->y);
}

/* fn_1_27F40 <- m725DLL:fn_1_2E440 (100%) */
/* Margins: left/right/top/bottom screen limits for the box centre. */
void fn_1_27F40(M741SCOREBOX *self, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_27FA8(self, *(s32 volatile *)&a);
    fn_1_27FE4(self, *(s32 volatile *)&b);
    fn_1_28024(self, *(s32 volatile *)&c);
    fn_1_28064(self, *(s32 volatile *)&d);
}

/* fn_1_27FA8 <- m725DLL:fn_1_2E4A8 (100%) */
/* fn_1_27FA8 <- m741DLL:fn_1_278D8 (100%) */
void fn_1_27FA8(M741SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = x + self->w / 2;
    }
    self->lim[0] = r;
}

/* fn_1_27FE4 <- m725DLL:fn_1_2E4E4 (100%) */
/* fn_1_27FE4 <- m741DLL:fn_1_27914 (100%) */
void fn_1_27FE4(M741SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - self->w / 2) + 2;
    }
    self->lim[1] = r;
}

/* fn_1_28024 <- m725DLL:fn_1_2E524 (100%) */
/* fn_1_28024 <- m741DLL:fn_1_27954 (100%) */
void fn_1_28024(M741SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = self->h / 2 - 4;
        r = x + r;
    }
    self->lim[2] = r;
}

/* fn_1_28064 <- m725DLL:fn_1_2E564 (100%) */
/* fn_1_28064 <- m741DLL:fn_1_27994 (100%) */
void fn_1_28064(M741SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - self->h / 2) + 5;
    }
    self->lim[3] = r;
}

/* fn_1_280A4 <- m725DLL:fn_1_2E5A4 (100%) */
/* fn_1_280A4 <- m741DLL:fn_1_279D4 (100%) */
void fn_1_280A4(M741SCOREBOX *self, s32 color)
{
    MgScoreBoxCharColorSet((s16)self->box, (s16)*(s32 volatile *)&color);
}

/* fn_1_280E4 <- m725DLL:fn_1_2E5E4 (100%) */
/* fn_1_280E4 <- m741DLL:fn_1_27A14 (100%) */
void fn_1_280E4(M741SCOREBOX *self, f32 level)
{
    MgScoreBoxTPLvlSet((s16)self->box, level);
    MgScoreBoxDispSet((s16)self->box, (u8)(level > 0.0f));
}

/* Version strings of the next source files. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
