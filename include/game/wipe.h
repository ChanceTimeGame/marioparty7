#ifndef _GAME_WIPE_H
#define _GAME_WIPE_H

#include "dolphin.h"

#define WIPE_TYPE_MASK 0x7F
#define WIPE_TYPE_FBKEEP 0x80

typedef enum {
    WIPE_TYPE_NORMAL, //0
    WIPE_TYPE_CROSS, //1
    WIPE_TYPE_DISSOLVE_IN, //2
    WIPE_TYPE_DISSOLVE_OUT, //3
    WIPE_TYPE_VIEW_SHIFT, //4
    WIPE_TYPE_PREV, //5
    WIPE_TYPE_WHITE, //6
    WIPE_TYPE_MOONSUN, //7
    WIPE_TYPE_WAVE, //8
    WIPE_TYPE_KOOPA, //9
    WIPE_TYPE_MAX, //10

    WIPE_TYPE_CROSS_COPY = (WIPE_TYPE_CROSS | WIPE_TYPE_FBKEEP),
    WIPE_TYPE_DISSOLVE_IN_BLUR = (WIPE_TYPE_DISSOLVE_IN | WIPE_TYPE_FBKEEP),
    WIPE_TYPE_DISSOLVE_OUT_BLUR = (WIPE_TYPE_DISSOLVE_OUT | WIPE_TYPE_FBKEEP),
} WIPETYPE;

typedef enum {
    WIPE_MODE_DUMMY, //0
    WIPE_MODE_IN, //1
    WIPE_MODE_OUT, //2
    WIPE_MODE_END //3
} WIPEMODE;

typedef struct WipeWork_s {
    /* 0x00 */ void *image[2];
    /* 0x08 */ void *unk08[8];
    /* 0x28 */ float time;
    /* 0x2C */ float maxTime;
    /* 0x30 */ u32 unk30;
    /* 0x34 */ GXColor color;
    /* 0x38 */ u8 type;
    /* 0x39 */ u8 mode;
    /* 0x3A */ u8 unk3A[2];
} WIPEWORK;

void WipeInit(GXRenderModeObj *rmode);
void WipeExecAlways(void);
void WipeCreate(s16 mode, s16 type, s16 maxTime);
void WipeColorSet(u8 r, u8 g, u8 b);
u8 WipeTypeGet(void);
u8 WipeCheckEnd(void);
BOOL WipeStatGet(void);

void WipeLoadCreate(void);
void WipeLoadKill(void);

extern WIPEWORK wipeData;
extern BOOL wipeFadeInF;

#endif
