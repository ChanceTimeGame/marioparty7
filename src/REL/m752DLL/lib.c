#include "dolphin.h"
#include "game/gamemes.h"
#include "REL/std_views.h"

/*
 * scorebox.cpp of the m701 C++ engine: a wrapper class around an MgScoreBox sprite group that remembers its size
 * and clamps its position to screen margins. Same code as m708DLL (mid.c) and m741DLL (main2.c). The rcs id
 * strings of startup.cpp, subthread.cpp and thread.cpp follow its constants in .rodata.
 */

typedef struct M701ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box; /* MgScoreBox group id */
    /* 0x08 */ s32 rows; /* 0 = plain box, 1 = one character, n = n characters */
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y of the centre; -1 = no limit */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M701SCOREBOX; /* size 0x2C */

typedef struct M701ScoreBoxVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M701SCOREBOX *(*dtor)(M701SCOREBOX *this, s16 del);
    /* 0xC */ void *unkC;
} M701SCOREBOXVTBL;

extern void fn_1_186F0(void *ptr); /* operator delete (main.c) */

M701SCOREBOX *fn_1_298E4(M701SCOREBOX *this, s32 w, s32 h);
M701SCOREBOX *fn_1_299A0(M701SCOREBOX *this, s32 n, s32 unused, s32 charNo);
M701SCOREBOX *fn_1_29A54(M701SCOREBOX *this, s32 n, s32 unused, u8 *charNo, s32 num);
void fn_1_29B38(M701SCOREBOX *this);
M701SCOREBOX *fn_1_29BD0(M701SCOREBOX *this, s16 del);
f32 fn_1_29C34(M701SCOREBOX *this);
f32 fn_1_29C3C(M701SCOREBOX *this);
f32 fn_1_29D08(M701SCOREBOX *this);
s32 fn_1_29D60(M701SCOREBOX *this);
void fn_1_29DD0(M701SCOREBOX *this, f32 x, f32 y);
void fn_1_2A024(M701SCOREBOX *this, s32 a, s32 b, s32 c, s32 d);
void fn_1_2A08C(M701SCOREBOX *this, s32 v);
void fn_1_2A0C8(M701SCOREBOX *this, s32 v);
void fn_1_2A108(M701SCOREBOX *this, s32 v);
void fn_1_2A148(M701SCOREBOX *this, s32 v);
void fn_1_2A188(M701SCOREBOX *this, s32 color);
void fn_1_2A1C8(M701SCOREBOX *this, f32 level);

M701SCOREBOXVTBL lbl_1_data_12B8 = { { 0, 0 }, fn_1_29BD0, 0 };


/* Plain box: the box is 0x10 wider than asked; the stored size is rounded up to 16 with a 0x30 minimum. */
M701SCOREBOX *fn_1_298E4(M701SCOREBOX *this, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    this->vtbl = &lbl_1_data_12B8;
    this->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    this->rows = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    this->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    this->h = h3;
    fn_1_29B38(this);
    return this;
}

/* Stored width of a one-character box: n plus the face, rounded up to 16, at least 0x30. */
static inline s32 CharBoxWidth(s32 n) { return (u32)((n + 0x3E) & ~0xF) < 0x30 ? 0x30 : (n + 0x3E) & ~0xF; }

/* Box with one character face on the left. */
M701SCOREBOX *fn_1_299A0(M701SCOREBOX *this, s32 n, s32 unused, s32 charNo)
{
    this->vtbl = &lbl_1_data_12B8;
    this->box = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    this->rows = 1;
    this->w = CharBoxWidth(n);
    this->h = 0x30;
    fn_1_29B38(this);
    return this;
}

/* Box with num character faces. */
#pragma cplusplus on
namespace std {
namespace __fn_1_29A54 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
inline u32 minWidth(u32 w) { return w < 0x30 ? 0x30 : w; }
inline u32 boxWidth(u32 w) { return minWidth(w); }
extern "C" M701SCOREBOX *fn_1_29A54(M701SCOREBOX *self, s32 n, s32 unused, u8 *charNo, s32 num)
{
    self->vtbl = &lbl_1_data_12B8;
    self->box = MgScoreBoxCreateCharMulti(n + iconWidth(num) + 8, 0x30, num, charNo);
    self->rows = num;
    self->w = boxWidth((n + iconWidth(num) + 0x17) & ~0xF);
    self->h = 0x30;
    fn_1_29B38(self);
    return self;
}
class __done;
}
}
#pragma cplusplus reset

/* Default layout: hidden, margins 0x10/0x230/0x28/0x1B8, at the origin. */
void fn_1_29B38(M701SCOREBOX *this)
{
    fn_1_2A1C8(this, 0.0f);
    fn_1_2A024(this, 0x10, 0x230, 0x28, 0x1B8);
    this->x = 0.0f;
    this->y = 0.0f;
    MgScoreBoxPosSet((s16)this->box, 0.0f, 0.0f);
}

M701SCOREBOX *fn_1_29BD0(M701SCOREBOX *this, s16 del)
{
    if (this != 0) {
        this->vtbl = &lbl_1_data_12B8;
        MgScoreBoxKill((s16)this->box);
        if (del > 0) {
            fn_1_186F0(this);
        }
    }
    return this;
}

f32 fn_1_29C34(M701SCOREBOX *this)
{
    return this->y;
}

/* X of the text area: left edge plus the character faces (8 if none). */
#pragma cplusplus on
namespace std {
namespace __fn_1_29C3C {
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
extern "C" f32 fn_1_29C3C(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right edge of the text area. */
f32 fn_1_29D08(M701SCOREBOX *this)
{
    return (this->x + (f32)(this->w / 2)) - 8.0f;
}

/* Width of the text area. */
#pragma cplusplus on
namespace std {
namespace __fn_1_29D60 {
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
extern "C" s32 fn_1_29D60(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Move the box, clamped to the margins. */
#pragma dont_inline on
void fn_1_29DD0(M701SCOREBOX *this, f32 x, f32 y)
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

    if (this->lim[0] < 0) {
        a = x;
    } else {
        a = (f32)this->lim[0];
    }
    minX = a;
    if (this->lim[1] < 0) {
        b = x;
    } else {
        b = (f32)this->lim[1];
    }
    maxX = b;
    if (this->lim[2] < 0) {
        c = y;
    } else {
        c = (f32)this->lim[2];
    }
    minY = c;
    if (this->lim[3] < 0) {
        d = y;
    } else {
        d = (f32)this->lim[3];
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    this->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    this->y = ny;
    MgScoreBoxPosSet((s16)this->box, this->x, this->y);
}
#pragma dont_inline off

/* Margins: left/right/top/bottom screen limits for the box centre. */
void fn_1_2A024(M701SCOREBOX *this, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_2A08C(this, *(s32 volatile *)&a);
    fn_1_2A0C8(this, *(s32 volatile *)&b);
    fn_1_2A108(this, *(s32 volatile *)&c);
    fn_1_2A148(this, *(s32 volatile *)&d);
}

void fn_1_2A08C(M701SCOREBOX *this, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v + this->w / 2;
    }
    this->lim[0] = r;
}

void fn_1_2A0C8(M701SCOREBOX *this, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v - this->w / 2 + 2;
    }
    this->lim[1] = r;
}

void fn_1_2A108(M701SCOREBOX *this, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = this->h / 2 - 4;
        r = v + r;
    }
    this->lim[2] = r;
}

void fn_1_2A148(M701SCOREBOX *this, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v - this->h / 2 + 5;
    }
    this->lim[3] = r;
}

void fn_1_2A188(M701SCOREBOX *this, s32 color)
{
    MgScoreBoxCharColorSet((s16)this->box, (s16)*(s32 volatile *)&color);
}

void fn_1_2A1C8(M701SCOREBOX *this, f32 level)
{
    MgScoreBoxTPLvlSet((s16)this->box, level);
    MgScoreBoxDispSet((s16)this->box, (u8)(level > 0.0f));
}

const char lbl_1_rodata_F60[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char lbl_1_rodata_F98[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char lbl_1_rodata_FD8[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
