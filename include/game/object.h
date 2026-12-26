#ifndef _GAME_OBJECT_H
#define _GAME_OBJECT_H

#include "dolphin.h"
#include "game/process.h"

typedef HUPROCESS OMOBJMAN;
typedef struct omObj_s OMOBJ;
typedef void (*OMOBJFUNC)(OMOBJ *obj);
typedef s32 OMOVL;

/* Member group: a fixed pool of OMOBJ pointers with a free-slot chain. */
typedef struct omObjGrp_s {
    /* 0x00 */ u16 memberNo;
    /* 0x02 */ u16 objMax;
    /* 0x04 */ u16 objNum;
    /* 0x08 */ u16 *memberNext;
    /* 0x0C */ OMOBJ **memberList;
} OMOBJGRP;

/* Stored in OMOBJMAN->property. */
typedef struct omObjWork_s {
    /* 0x00 */ s16 objMax;
    /* 0x02 */ s16 objIdx;
    /* 0x04 */ s16 objNext;
    /* 0x06 */ s16 objLast;
    /* 0x08 */ s16 objFirst;
    /* 0x0C */ OMOBJ *objData;
    /* 0x10 */ OMOBJGRP *grpData;
} OMOBJWORK;

struct omObj_s {
    /* 0x00 */ u16 stat;
    /* 0x02 */ s16 objNext;
    /* 0x04 */ s16 prio;
    /* 0x06 */ s16 prev;
    /* 0x08 */ s16 next;
    /* 0x0A */ s16 nextNo;
    /* 0x0C */ s16 grpNo;
    /* 0x0E */ u16 memberNo;
    /* 0x10 */ u32 mode;
    /* 0x14 */ OMOBJFUNC objFunc;
    /* 0x18 */ Vec trans;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec scale;
    /* 0x3C */ u16 mdlcnt;
    /* 0x40 */ s16 *mdlId;
    /* 0x44 */ u16 mtncnt;
    /* 0x48 */ s16 *mtnId;
    /* 0x4C */ u32 work[4];
    /* 0x5C */ void *data;
};

/* Overlay history entry. */
typedef struct omOvlHis_s {
    /* 0x0 */ OMOVL ovl;
    /* 0x4 */ s32 evtno;
    /* 0x8 */ s32 stat;
} OMOVLHIS;

typedef struct ovlTbl_s {
    char *name;
    s32 entryNum;
} OVLTBL;

/* Camera preset consumed by omCameraViewMove. */
typedef struct omCameraView_s {
    /* 0x00 */ Vec center;
    /* 0x0C */ Vec rot;
    /* 0x18 */ f32 zoom;
} OMCAMERAVIEW;

#define omOvlCall(ovl, evtno, stat) omOvlCallEx(ovl, TRUE, evtno, stat)

void omMasterInit(s32 watchPrio, OVLTBL *ovlTbl, OMOVL ovlMax, OMOVL ovlInit);
void omOvlCallEx(OMOVL ovl, s16 unlinkF, s32 evtno, s32 stat);
void omOvlGotoEx(OMOVL ovl, s16 unlinkF, s32 evtno, s32 stat);
void omOvlReturnEx(s16 hisOfs, s16 unlinkF);
void omOvlKill(s16 unlinkF);
void omOvlHisChg(s32 hisOfs, OMOVL ovl, s32 evtno, s32 stat);
OMOVLHIS *omOvlHisGet(s32 hisOfs);
OMOBJMAN *omInitObjMan(s16 objMax, s32 objManPrio);
OMOBJ *omAddObjEx(OMOBJMAN *objMan, s16 prio, u16 mdlcnt, u16 mtncnt, s16 grpNo, OMOBJFUNC func);
void omAddMember(OMOBJMAN *objMan, u16 grpNo, OMOBJ *obj);
void omDelObjEx(OMOBJMAN *objMan, OMOBJ *obj);
void omDelMember(OMOBJMAN *objMan, OMOBJ *obj);
void omMakeGroupEx(OMOBJMAN *objMan, u16 grpNo, u16 objMax);
OMOBJ **omGetGroupMemberListEx(OMOBJMAN *objMan, s16 grpNo);
void omSetStatBit(OMOBJ *obj, u16 bit);
void omResetStatBit(OMOBJ *obj, u16 bit);
void omSetTra(OMOBJ *obj, f32 x, f32 y, f32 z);
void omSetRot(OMOBJ *obj, f32 x, f32 y, f32 z);
void omSetSca(OMOBJ *obj, f32 x, f32 y, f32 z);
void omMain(void);
void omAllPause(BOOL pauseF);
void omObjManPause(BOOL pauseF);
char omPauseChk(void);
OMOVL omCurrentOvlGet(void);

void omOutView(OMOBJ *object);
void omOutViewMulti(OMOBJ *object);
void omGameSysInit(OMOBJMAN *objman);
void omCameraViewInit(void);
void omCameraViewSetMulti(s16 cameraBits, OMCAMERAVIEW *view);
void omCameraViewSet(OMCAMERAVIEW *view);
s16 omCameraViewMoveMulti(u32 cameraSelection, OMCAMERAVIEW *view, s32 durationFrames,
    s16 interpolationType);
s16 omCameraViewMove(OMCAMERAVIEW *view, s32 durationFrames, s16 interpolationType);
s16 omCameraViewMoveSimpleMulti(u32 cameraSelection, OMCAMERAVIEW *view, s32 durationFrames);
s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 durationFrames);
BOOL omCameraViewCheck(u32 cameraBits);
void omDBGSystemKeyCheckSetup(OMOBJMAN *objman);
void omSystemKeyCheckSetup(OMOBJMAN *objman);
void omSystemKeyCheck(OMOBJ *systemKeyObj);
#if defined(MGRIVERDLL_IMPL)
s32 omSysPauseEnable(u8 flag);
#else
void omSysPauseEnable(u8 flag);
#endif
void omSysPauseCtrl(s16 pauseFlag);

extern s16 omdispinfo;
extern s16 omSysExitReq;
extern u8 omUPauseFlag;
extern OMOBJ *omDBGSysKeyObj;
extern u8 omSysPauseEnableFlag;
extern OMOVL omprevovl;
extern OMOVL omcurovl;
extern s32 omcurdll;
extern s32 omovlhisidx;
extern s32 omovlevtno;
extern s32 omovlstat;

extern Vec CRot;
extern Vec Center;
extern f32 CZoom;
extern Vec CRotM[16];
extern Vec CenterM[16];
extern f32 CZoomM[16];

#endif
