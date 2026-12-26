#include "dolphin.h"
#include "game/gamemes.h"
#include "REL/std_views.h"

/*
 * Score box wrapper class: wraps an MgScoreBox sprite group (plain, one character, or several characters) and
 * keeps its position clamped inside a bounding rectangle.
 */

typedef struct ScoreBox_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ s16 gid;
    /* 0x08 */ s32 kind; /* 0 = plain, 1 = single character, n = n characters */
    /* 0x0C */ s32 width;
    /* 0x10 */ s32 height;
    /* 0x14 */ s32 minX; /* -1 = unbounded */
    /* 0x18 */ s32 maxX;
    /* 0x1C */ s32 minY;
    /* 0x20 */ s32 maxY;
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} SCOREBOX;

extern void OpDelete(void *ptr);
SCOREBOX *ScoreBox_Dtor(SCOREBOX *box, s16 del);
void *lbl_1_data_1FA8[4] = { 0, 0, ScoreBox_Dtor, 0 };

extern void ScoreBox_Init(SCOREBOX *box);
extern void ScoreBox_SetBounds(SCOREBOX *box, s32 minX, s32 maxX, s32 minY, s32 maxY);
extern void ScoreBox_SetAlpha(SCOREBOX *box, f32 alpha);
extern void ScoreBox_SetMinX(SCOREBOX *box, s32 v);
extern void ScoreBox_SetMaxX(SCOREBOX *box, s32 v);
extern void ScoreBox_SetMinY(SCOREBOX *box, s32 v);
extern void ScoreBox_SetMaxY(SCOREBOX *box, s32 v);

/* Plain box of the given content size (frame adds 16 / 15 and rounds to 16, at least 48). */
SCOREBOX *ScoreBox_Ctor(SCOREBOX *box, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    box->vtbl = lbl_1_data_1FA8;
    box->gid = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    box->kind = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    box->width = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    box->height = h3;
    ScoreBox_Init(box);
    return box;
}

static inline u32 M782Box_Clamp(u32 v)
{
    u32 r;

    if (v < 0x30) {
        r = 0x30;
    } else {
        r = v;
    }
    return r;
}
SCOREBOX *ScoreBox_CtorChar(SCOREBOX *box, s32 w, s32 unused, s32 charNo)
{
    box->vtbl = lbl_1_data_1FA8;
    box->gid = MgScoreBoxCreateChar(w + 0x2F, 0x30, charNo);
    box->kind = 1;
    box->width = M782Box_Clamp((w + 0x3E) & ~0xF);
    box->height = 0x30;
    ScoreBox_Init(box);
    return box;
}

/* main.c constructs this through a C++ `new M735BoxV(w, unused, charNo, num)`, so it carries that constructor's
 * mangled name. */
/* Several-character box. main.c constructs this through a C++ `new M735BoxV(w, unused, charNo, num)`, so it
 * carries that constructor's mangled name. */
#pragma cplusplus on
namespace std {
namespace __ScoreBox_CtorMulti {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
inline u32 clampMin(u32 v) { return v < 0x30 ? 0x30 : v; }
inline u32 frameWidth(u32 v) { return clampMin(v); }
extern "C" SCOREBOX *__ct__8M735BoxVFllPUcl(SCOREBOX *box, s32 w, s32 unused, u8 *charNo, s32 num)
{
    box->vtbl = lbl_1_data_1FA8;
    box->gid = MgScoreBoxCreateCharMulti(w + iconWidth(num) + 8, 0x30, num, charNo);
    box->kind = num;
    box->width = frameWidth((w + iconWidth(num) + 0x17) & ~0xF);
    box->height = 0x30;
    ScoreBox_Init(box);
    return box;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Starts hidden at (0, 0) with the default screen bounds. */
void ScoreBox_Init(SCOREBOX *box)
{
    ScoreBox_SetAlpha(box, 0.0f);
    ScoreBox_SetBounds(box, 0x10, 0x230, 0x28, 0x1B8);
    box->x = 0.0f;
    box->y = 0.0f;
    MgScoreBoxPosSet((s16)box->gid, 0.0f, 0.0f);
}

SCOREBOX *ScoreBox_Dtor(SCOREBOX *box, s16 del)
{
    if (box != 0) {
        box->vtbl = lbl_1_data_1FA8;
        MgScoreBoxKill((s16)box->gid);
        if (del > 0) {
            OpDelete(box);
        }
    }
    return box;
}

f32 ScoreBox_GetY(SCOREBOX *box)
{
    return box->y;
}

/* Left edge of the content area. */
#pragma cplusplus on
namespace std {
namespace __ScoreBox_GetContentLeft {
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
extern "C" f32 ScoreBox_GetContentLeft(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right edge of the content area. */
f32 ScoreBox_GetContentRight(SCOREBOX *box)
{
    return box->x + (f32)(box->width / 2) - 8.0f;
}

/* Width of the content area. */
#pragma cplusplus on
namespace std {
namespace __ScoreBox_GetContentWidth {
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
extern "C" s32 ScoreBox_GetContentWidth(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Moves the box, clamped to the bounds (unbounded sides follow the request). */
void ScoreBox_SetPos(SCOREBOX *box, f32 x, f32 y)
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

    if (box->minX < 0) {
        a = x;
    } else {
        a = (f32)box->minX;
    }
    minX = a;
    if (box->maxX < 0) {
        b = x;
    } else {
        b = (f32)box->maxX;
    }
    maxX = b;
    if (box->minY < 0) {
        c = y;
    } else {
        c = (f32)box->minY;
    }
    minY = c;
    if (box->maxY < 0) {
        d = y;
    } else {
        d = (f32)box->maxY;
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    box->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    box->y = ny;
    MgScoreBoxPosSet((s16)box->gid, box->x, box->y);
}

void ScoreBox_SetBounds(SCOREBOX *box, s32 minX, s32 maxX, s32 minY, s32 maxY)
{
    ScoreBox_SetMinX(box, minX);
    ScoreBox_SetMaxX(box, maxX);
    ScoreBox_SetMinY(box, minY);
    ScoreBox_SetMaxY(box, maxY);
}

/* The setters convert a screen coordinate of the box centre into the allowed centre range. */
void ScoreBox_SetMinX(SCOREBOX *box, s32 v)
{
    box->minX = (v < 0) ? -1 : v + box->width / 2;
}

void ScoreBox_SetMaxX(SCOREBOX *box, s32 v)
{
    box->maxX = (v < 0) ? -1 : (v - box->width / 2) + 2;
}

typedef struct M737ScoreBox_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 chrNum; /* number of character faces drawn on the left */
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min v, max v, min y, max y of the center (-1 = free) */
    /* 0x24 */ f32 v;
    /* 0x28 */ f32 y;
} M735SCOREBOX;

#pragma auto_inline off
void ScoreBox_SetMinY(SCOREBOX *box, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = ((M735SCOREBOX *)box)->h / 2 - 4;
        r = v + r;
    }
    ((M735SCOREBOX *)box)->lim[2] = r;
}
#pragma auto_inline reset

void ScoreBox_SetMaxY(SCOREBOX *box, s32 v)
{
    box->maxY = (v < 0) ? -1 : (v - box->height / 2) + 5;
}

void ScoreBox_SetCharColor(SCOREBOX *box, s32 charNo)
{
    MgScoreBoxCharColorSet((s16)box->gid, (s16)*(s32 volatile *)&charNo);
}

/* Transparency level; hidden when 0. */
void ScoreBox_SetAlpha(SCOREBOX *box, f32 alpha)
{
    MgScoreBoxTPLvlSet((s16)box->gid, alpha);
    MgScoreBoxDispSet((s16)box->gid, (u8)(alpha > 0.0f));
}

/* Version strings of the next source files. */
const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
