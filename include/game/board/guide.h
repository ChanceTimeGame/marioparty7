#ifndef _GAME_BOARD_GUIDE_H
#define _GAME_BOARD_GUIDE_H

#include "game/object.h"
#include "game/hu3d.h"

#define MB_GUIDE_ATTR_NONE 0
#define MB_GUIDE_ATTR_SCREEN (1 << 0)
#define MB_GUIDE_ATTR_ALTMTX (1 << 1)
#define MB_GUIDE_ATTR_LAYER (1 << 2)

/* Lives in OMOBJ.work, starting at 0x4C. */
typedef struct GuideWork_s {
    /* 0x00 */ u32 name;
    /* 0x04 */ u16 dispF : 1;
    /* 0x04 */ u16 killF : 1;
    /* 0x04 */ u16 screenF : 1;
    /* 0x04 */ u16 altMtxF : 1;
    /* 0x04 */ u16 motionF : 1;
    /* 0x04 */ u16 mode : 4;
    /* 0x04 */ u16 pad : 7;
    /* 0x06 */ s16 time;
    /* 0x08 */ s16 timeMax;
    /* 0x0A */ s16 phase;
    /* 0x0C */ s16 nextMotion;
} GUIDE_WORK;

void MBGuideInit(void);
OMOBJ *MBGuideCreate(int guideNo, HuVecF *pos, HuVecF *rot, s8 *motTbl, float scale, u32 attr);
OMOBJ *MBGuideCreateFlag(HuVecF *pos, s8 *motTbl, BOOL screenF, BOOL altMtxF, BOOL layerF);
OMOBJ *MBGuideCreateIn(void);
void MBGuideKill(OMOBJ *obj);
void MBGuideEnd(OMOBJ *obj, BOOL endF);
void MBGuideFadeIn(OMOBJ *obj);
void MBGuideFadeOut(OMOBJ *obj);
int MBGuideModelGet(OMOBJ *obj);
void MBGuideScreenSet(OMOBJ *obj, BOOL screenF);
BOOL MBGuideIdleCheck(OMOBJ *obj);
void MBGuideMotionNextSet(OMOBJ *obj, s16 motNo);
void MBGuideMotionSet(OMOBJ *obj, s16 motNo, BOOL shiftF);
void MBGuideMotionShiftSet(OMOBJ *obj, s16 motNo, BOOL shiftF);
void MBGuideMotionStop(OMOBJ *obj);
BOOL MBGuideMotionCheck(OMOBJ *obj);
int MBGuideNoGet(void);
int MBGuideSpeakerNoGet(void);

#endif
