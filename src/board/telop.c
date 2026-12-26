/* Board speech bubbles, turn notices, Koopa time telop, taunt input effects, pad wrappers and board data loading. */
#include "string.h"

#include "game/animdata.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/board/effect.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"

/* Engine functions from units that are not ported yet. */
extern OMOBJMAN *MBObjMan;
extern BOOL MBKillCheck(void);
extern int MBBoardDataNumGet(int dataNum);
extern int MBAudFXPlay(s16 seId);
extern float MBSinDeg(float deg);
extern int MBPlayerGrpFind(int playerNo);
extern int MBPlayerGrpFindPlayer(int grp, int idx);
extern int MBPlayerGrpPlayerGet(int grp);
extern BOOL MBPadBtnADown(int playerNo);

#define MB_TELOP_BOARD_BASE 12

/* Work for the speech bubble objects, stored in OMOBJ::work. */
typedef struct TelopWork_s {
    /* 0x00 */ u8 killF : 1; /* Set after the bubble finishes leaving. */
    /* 0x00 */ u8 partnerF : 1; /* Two character bubbles (tag team). */
    /* 0x00 */ u8 noSeF : 1; /* Skip the appear sound. */
    /* 0x00 */ u8 mode : 3; /* 0 init, 1..3 enter, 4 wait for input, 5 exit. */
    /* 0x01 */ s8 playerNo; /* Player that dismisses the bubble, -1 for automatic. */
    /* 0x02 */ s8 telopNo; /* Character number, or board number + MB_TELOP_BOARD_BASE. */
    /* 0x03 */ s8 partnerTelopNo;
    /* 0x04 */ s8 delay; /* Frames before input is accepted. */
    /* 0x06 */ s16 time;
    /* 0x08 */ s16 maxTime;
} TELOP_WORK;

static s32 telopUnusedF; /* Unused 4-byte slot kept for the original .sbss layout. */
static OMOBJ *tauntObj;
static OMOBJ *telopTurnObj;
static OMOBJ *telopObj;

const u32 lbl_80244998[23] = {
    0x80053, 0x80055, 0x80057, 0x80059, 0x8005B, 0x8005D, 0x8005F, 0x80061, 0x80063, 0x80065, 0x80067, 0x80069,
    0x8004D, 0x8004E, 0x8004F, 0x80050, 0x80051, 0x80052, 0x8004D, 0x8004D, 0x8004D, 0x8004D, 0x8004D,
};
const u32 lbl_802449F4[24] = {
    0x80053, 0x80054, 0x80055, 0x80056, 0x80057, 0x80058, 0x80059, 0x8005A, 0x8005B, 0x8005C, 0x8005D, 0x8005E,
    0x8005F, 0x80060, 0x80061, 0x80062, 0x80063, 0x80064, 0x80065, 0x80066, 0x80067, 0x80068, 0x80069, 0x8006A,
};


static void TelopObjCreate(OMOBJ *obj);
static void TelopObjUpdate(OMOBJ *obj);
static void TelopPlayerObjOpen(OMOBJ *obj);
static void TelopPlayerObjWait(OMOBJ *obj);

static inline OMOBJ *TelopStart(int playerNo, int telopNo)
{
    TELOP_WORK *work;

    telopObj = omAddObjEx(MBObjMan, 262, 1, 0, -1, TelopObjCreate);
    omSetStatBit(telopObj, 0x100);
    work = (TELOP_WORK *)&telopObj->work[0];
    work->killF = FALSE;
    work->playerNo = playerNo;
    work->mode = 1;
    work->telopNo = telopNo;
    if ((playerNo >= 0 && GwPlayer[playerNo].comF) || playerNo < 0) {
        work->delay = 30;
    } else {
        work->delay = 0;
    }
    telopObj->mdlId[0] = espEntry(MBBoardDataNumGet(lbl_80244998[telopNo]), 100, 0);
    espDrawNoSet(telopObj->mdlId[0], 32);
    if (telopNo < MB_TELOP_BOARD_BASE) {
        MBAudFXPlay(0x423);
    }
    return telopObj;
}

void MBTelopCreate(int playerNo, int telopNo, BOOL waitF)
{
    TelopStart(playerNo, telopNo);
    if (waitF) {
        while (telopObj) {
            HuPrcVSleep();
        }
    }
}

void MBTelopPlayerMain(int playerNo, int charNo, int partnerCharNo, BOOL waitF)
{
    static s16 sprOfs[2][2] = { { 0x70, 0x6C }, { 0x50, 0x6C } };
    TELOP_WORK *work;
    HUSPR_GROUP *grp;
    int i;

    telopObj = omAddObjEx(MBObjMan, 262, 3, 0, -1, TelopPlayerObjOpen);
    omSetStatBit(telopObj, 0x100);
    work = (TELOP_WORK *)&telopObj->work[0];
    work->killF = FALSE;
    work->partnerF = FALSE;
    work->noSeF = FALSE;
    work->playerNo = playerNo;
    work->mode = 0;
    if ((playerNo >= 0 && GwPlayer[playerNo].comF) || playerNo < 0) {
        work->delay = 30;
    } else {
        work->delay = 0;
    }
    telopObj->mdlId[0] = espEntry(MBBoardDataNumGet(lbl_802449F4[charNo * 2]), 100, 0);
    telopObj->mdlId[1] = -1;
    if (partnerCharNo >= 0) {
        telopObj->mdlId[1] = espEntry(MBBoardDataNumGet(lbl_802449F4[partnerCharNo * 2 + 1]), 101, 0);
        work->partnerF = TRUE;
    }
    telopObj->mdlId[2] = espEntry(MBBoardDataNumGet(0x8006B), 99, 0);
    i = espGrpIDGet();
    grp = &HuSprGrpData[i];
    for (i = 0; i < 2; i++) {
        if (telopObj->mdlId[i] >= 0) {
            HUSPRITE *sp = &HuSprData[grp->sprId[telopObj->mdlId[i]]];

            sp->data->pat->centerX = sprOfs[i][0];
            sp->data->pat->centerY = sprOfs[i][1];
        }
    }
    for (i = 0; i < 3; i++) {
        espDrawNoSet(telopObj->mdlId[i], 32);
        espAttrSet(telopObj->mdlId[i], 8);
        espDispOff(telopObj->mdlId[i]);
    }
    if (!work->noSeF) {
        MBAudFXPlay(0x423);
    }
    if (work->partnerF) {
        telopObj->objFunc = TelopPlayerObjWait;
    }
    if (waitF) {
        while (telopObj) {
            HuPrcVSleep();
        }
    }
}

void MBTelopPlayerSkipCreate(int playerNo)
{
    int charNo = GwPlayer[playerNo].charNo;

    MBTelopCreate(playerNo, charNo, TRUE);
}

void MBTelopPlayerProc(int grp)
{
    int partnerChar = -1;
    int charNo = GwPlayer[MBPlayerGrpFindPlayer(grp, 0)].charNo;

    if (GWTeamFGet()) {
        partnerChar = GwPlayer[MBPlayerGrpFindPlayer(grp, 1)].charNo;
    }
    MBTelopPlayerMain(MBPlayerGrpPlayerGet(grp), charNo, partnerChar, TRUE);
}

void MBTelopPlayerCreate(int boardNo)
{
    TelopStart(-1, boardNo + MB_TELOP_BOARD_BASE);
}

static void TelopObjCreate(OMOBJ *obj)
{
    TELOP_WORK *work = (TELOP_WORK *)&obj->work[0];

    work->mode = 1;
    work->time = 0;
    work->maxTime = work->telopNo >= MB_TELOP_BOARD_BASE ? 60 : 15;
    espPosSet(obj->mdlId[0], 288.0f, 240.0f);
    espTPLvlSet(obj->mdlId[0], 0.0f);
    espScaleSet(obj->mdlId[0], 0.0f, 0.0f);
    espDispOn(obj->mdlId[0]);
    obj->objFunc = TelopObjUpdate;
}

static void TelopObjUpdate(OMOBJ *obj)
{
    TELOP_WORK *work = (TELOP_WORK *)&obj->work[0];
    int maxTime;
    float t;

    if (work->killF || MBKillCheck()) {
        espKill(obj->mdlId[0]);
        telopObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    switch (work->mode) {
        case 1:
            if (++work->time >= work->maxTime) {
                work->mode = 4;
            }
            t = (float)work->time / (float)work->maxTime;
            espTPLvlSet(obj->mdlId[0], t);
            espScaleSet(obj->mdlId[0], t, t);
            break;
        case 4:
            if (work->delay != 0) {
                work->delay--;
                break;
            }
            if (work->playerNo < 0) {
                work->mode = 5;
                work->time = 0;
                if (work->telopNo >= MB_TELOP_BOARD_BASE) {
                    maxTime = 60;
                } else {
                    maxTime = 30;
                }
                work->maxTime = maxTime;
                (void)(work->telopNo < MB_TELOP_BOARD_BASE);
            } else {
                BOOL dismissF = FALSE;
                BOOL tagF;
                int padNo = GwPlayer[work->playerNo].padNo;

                if (MBPadBtnADown(work->playerNo) || GwPlayer[work->playerNo].comF) {
                    dismissF = TRUE;
                }
                tagF = FALSE;
                {
                    BOOL tf = GwSystem.tagF;

                    if (tf) {
                        if (GwSystem.team) {
                            tagF = TRUE;
                        }
                    }
                }
                if (tagF) {
                    if (MBPadBtnADown(MBPlayerGrpFind(work->playerNo))) {
                        dismissF = TRUE;
                    }
                }
                if (dismissF) {
                    work->mode = 5;
                    work->time = 0;
                    work->maxTime = work->telopNo >= MB_TELOP_BOARD_BASE ? 30 : 15;
                    (void)(work->telopNo < MB_TELOP_BOARD_BASE);
                }
            }
            break;
        case 5:
            if (++work->time >= work->maxTime) {
                work->killF = TRUE;
            }
            t = (float)work->time / (float)work->maxTime;
            espTPLvlSet(obj->mdlId[0], 1.0f - t);
            espScaleSet(obj->mdlId[0], 1.0f + t, 1.0f + t);
            break;
    }
}

static void TelopPlayerObjOpen(OMOBJ *obj)
{
    TELOP_WORK *work = (TELOP_WORK *)&obj->work[0];
    s16 pos[3][2] = { { 0x120, 0xF0 }, { 0x120, 0xF0 }, { 0x120, 0x140 } };
    float t;
    int i;

    if (work->killF || MBKillCheck()) {
        for (i = 0; i < 3; i++) {
            if (obj->mdlId[i] >= 0) {
                espKill(obj->mdlId[i]);
                obj->mdlId[i] = -1;
            }
        }
        telopObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    switch (work->mode) {
        case 0:
            work->time = 0;
            work->maxTime = 9;
            for (i = 0; i < 3; i++) {
                if (obj->mdlId[i] >= 0) {
                    espPosSet(obj->mdlId[i], pos[i][0], pos[i][1]);
                    espTPLvlSet(obj->mdlId[i], 0.0f);
                    espScaleSet(obj->mdlId[i], 0.0f, 0.0f);
                    espDispOn(obj->mdlId[i]);
                }
            }
            work->mode = 1;
            /* fallthrough */
        case 1:
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            espTPLvlSet(obj->mdlId[0], t);
            espScaleSet(obj->mdlId[0], t, t);
            if (work->time >= work->maxTime) {
                work->mode = 2;
                work->time = 0;
                work->maxTime = 9;
            }
            break;
        case 2:
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            espTPLvlSet(obj->mdlId[2], t);
            espScaleSet(obj->mdlId[2], 3.0f - 2.0f * t, 3.0f - 2.0f * t);
            if (work->time >= work->maxTime) {
                work->mode = 3;
                work->time = 0;
                work->maxTime = 12;
            }
            break;
        case 3:
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            t = (1.0f - t) * (20.0f * MBSinDeg(2000.0f * t));
            espZRotSet(obj->mdlId[2], t);
            if (work->time >= work->maxTime) {
                work->mode = 4;
            }
            break;
        case 4:
            if (work->delay != 0) {
                work->delay--;
                break;
            }
            if (MBPadBtnADown(work->playerNo) || GwPlayer[work->playerNo].comF) {
                work->mode = 5;
                work->time = 0;
                work->maxTime = 15;
            }
            break;
        case 5:
            if (++work->time >= work->maxTime) {
                work->killF = TRUE;
            }
            t = (float)work->time / (float)work->maxTime;
            espTPLvlSet(obj->mdlId[0], 1.0f - t);
            espScaleSet(obj->mdlId[0], 1.0f + t, 1.0f + t);
            espTPLvlSet(obj->mdlId[2], (1.0f - t) * (1.0f - t));
            espPosSet(obj->mdlId[2], pos[2][0] * (1.0f - 1.5f * t), pos[2][1]);
            break;
    }
}

static void TelopPlayerObjWait(OMOBJ *obj)
{
    TELOP_WORK *work = (TELOP_WORK *)&obj->work[0];
    BOOL dismissF = FALSE;
    s16 pos[3][2] = { { 0xD8, 0xF0 }, { 0x168, 0xF0 }, { 0x120, 0x140 } };
    float t;
    int i;

    if (work->killF || MBKillCheck()) {
        for (i = 0; i < 3; i++) {
            if (obj->mdlId[i] >= 0) {
                espKill(obj->mdlId[i]);
                obj->mdlId[i] = -1;
            }
        }
        telopObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    switch (work->mode) {
        case 0:
            work->time = 0;
            work->maxTime = 9;
            for (i = 0; i < 3; i++) {
                if (obj->mdlId[i] >= 0) {
                    espPosSet(obj->mdlId[i], pos[i][0], pos[i][1]);
                    espTPLvlSet(obj->mdlId[i], 0.0f);
                    espScaleSet(obj->mdlId[i], 0.0f, 0.0f);
                    espDispOn(obj->mdlId[i]);
                }
            }
            work->mode = 1;
            /* fallthrough */
        case 1:
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            for (i = 0; i < 2; i++) {
                espTPLvlSet(obj->mdlId[i], t);
                espScaleSet(obj->mdlId[i], 1.0f, 1.0f);
            }
            espPosSet(obj->mdlId[0], pos[0][0] - 192.0f * (1.0f - t), pos[0][1]);
            espPosSet(obj->mdlId[1], pos[1][0] + 192.0f * (1.0f - t), pos[1][1]);
            if (work->time >= work->maxTime) {
                work->mode = 2;
                work->time = 0;
                work->maxTime = 9;
            }
            break;
        case 2:
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            espTPLvlSet(obj->mdlId[2], t);
            espScaleSet(obj->mdlId[2], 3.0f - 2.0f * t, 3.0f - 2.0f * t);
            if (work->time >= work->maxTime) {
                work->mode = 3;
                work->time = 0;
                work->maxTime = 12;
            }
            break;
        case 3:
            work->time++;
            t = (float)work->time / (float)work->maxTime;
            t = (1.0f - t) * (20.0f * MBSinDeg(2000.0f * t));
            espZRotSet(obj->mdlId[2], t);
            if (work->time >= work->maxTime) {
                work->mode = 4;
            }
            break;
        case 4:
            if (work->delay != 0) {
                work->delay--;
                break;
            }
            dismissF = FALSE;
            if (MBPadBtnADown(work->playerNo) || GwPlayer[work->playerNo].comF) {
                dismissF = TRUE;
            }
            {
                BOOL tagF = FALSE;

                {
                    BOOL tf = GwSystem.tagF;

                    if (tf) {
                        if (GwSystem.team) {
                            tagF = TRUE;
                        }
                    }
                }
                if (tagF) {
                    if (MBPadBtnADown(MBPlayerGrpFind(work->playerNo))) {
                        dismissF = TRUE;
                    }
                }
            }
            if (dismissF) {
                work->mode = 5;
                work->time = 0;
                work->maxTime = 15;
            }
            break;
        case 5:
            if (++work->time >= work->maxTime) {
                work->killF = TRUE;
            }
            t = (float)work->time / (float)work->maxTime;
            for (i = 0; i < 2; i++) {
                espTPLvlSet(obj->mdlId[i], 1.0f - t);
                espScaleSet(obj->mdlId[i], 1.0f + t, 1.0f + t);
            }
            espPosSet(obj->mdlId[0], pos[0][0] - 96.0f * t, pos[0][1] - 57.6f * t);
            espPosSet(obj->mdlId[1], pos[1][0] + 96.0f * t, pos[1][1] - 57.6f * t);
            espTPLvlSet(obj->mdlId[2], (1.0f - t) * (1.0f - t));
            espPosSet(obj->mdlId[2], pos[2][0] * (1.0f - 1.5f * t), pos[2][1]);
            break;
    }
}

extern void MBSprCreate(int dataNum, int prio, void *unused, s16 *sprId);
extern void MBPauseHookPush(void (*hook)(BOOL dispF));
extern void MBPauseHookPop(void (*hook)(BOOL dispF));
extern int MBLanguageGet(void);

/* Work for the turn counter notice. */
typedef struct TelopTurnWork_s {
    /* 0x00 */ u8 killF : 1;
    /* 0x00 */ u8 mode : 3; /* 0 fade in, 1 spin the number, 2 fade out. */
    /* 0x00 */ u8 lastF : 1; /* Final turn notice (no turn number sprite). */
    /* 0x01 */ u8 delay;
    /* 0x02 */ s16 angle;
    /* 0x04 */ s16 grpId;
    /* 0x06 */ s16 sprId[2];
} TELOP_TURN_WORK;

static u32 telopTurnFile[2] = { 0x80085, 0x80086 };
static u32 finalTurnFile[2] = { 0x80087, 0x80086 };
static s16 telopTurnPrio[2] = { 1400, 1000 };
static s16 TelopXOfsTbl[6] = { 0, -112, -112, -112, -112, -112 };

static void TelopTurnObjUpdate(OMOBJ *obj);
static void TelopTurnPauseHook(BOOL dispF);

BOOL MBTelopCheck(void)
{
    return telopObj == NULL;
}

void MBTelopTurnCreate(void)
{
    OMOBJ *obj;
    TELOP_TURN_WORK *work;
    int turnsLeft;
    int finalF;
    int lang;
    int i;

    turnsLeft = GwSystem.turnMax - GwSystem.turnNo;
    obj = omAddObjEx(MBObjMan, 0, 0, 0, -1, TelopTurnObjUpdate);
    telopTurnObj = obj;
    work = (TELOP_TURN_WORK *)&obj->work[0];
    work->killF = FALSE;
    work->delay = 0;
    work->angle = 0;
    work->grpId = HuSprGrpCreate(2);
    if (turnsLeft == 0) {
        work->lastF = TRUE;
        finalF = TRUE;
    } else {
        work->lastF = FALSE;
        finalF = FALSE;
    }
    lang = MBLanguageGet();
    for (i = 0; i < 2; i++) {
        if (finalF) {
            MBSprCreate(MBBoardDataNumGet(finalTurnFile[i]), telopTurnPrio[i], NULL, &work->sprId[i]);
        } else {
            MBSprCreate(MBBoardDataNumGet(telopTurnFile[i]), telopTurnPrio[i], NULL, &work->sprId[i]);
        }
        HuSprGrpMemberSet(work->grpId, i, work->sprId[i]);
        HuSprAttrSet(work->grpId, i, HUSPR_ATTR_LINEAR);
    }
    if (!work->lastF) {
        HuSprBankSet(work->grpId, 1, turnsLeft - 1);
        HuSprPosSet(work->grpId, 1, TelopXOfsTbl[lang], 0.0f);
    } else {
        HuSprAttrSet(work->grpId, 1, HUSPR_ATTR_DISPOFF);
    }
    obj->trans.x = 0.0f;
    HuSprGrpTPLvlSet(work->grpId, obj->trans.x);
    HuSprGrpPosSet(work->grpId, 288.0f, 96.0f);
    MBAudFXPlay(0x429);
    MBPauseHookPush(TelopTurnPauseHook);
}

static void TelopTurnObjUpdate(OMOBJ *obj)
{
    TELOP_TURN_WORK *work = (TELOP_TURN_WORK *)&obj->work[0];
    float t;

    if (work->killF || MBKillCheck()) {
        HuSprGrpKill(work->grpId);
        MBPauseHookPop(TelopTurnPauseHook);
        telopTurnObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (work->delay != 0) {
        work->delay--;
        return;
    }
    switch (work->mode) {
        case 0:
            obj->trans.x += 0.033333335f;
            if (obj->trans.x > 1.0f) {
                obj->trans.x = 1.0f;
                work->mode = 1;
            }
            HuSprGrpTPLvlSet(work->grpId, obj->trans.x);
            break;
        case 1:
            t = 0.0125f * work->angle;
            obj->trans.y = 1.0f + 0.5f * FloatAbs(MBSinDeg(720.0f * t));
            if (work->lastF) {
                HuSprGrpScaleSet(work->grpId, obj->trans.y, obj->trans.y);
            } else {
                HuSprScaleSet(work->grpId, 1, obj->trans.y, obj->trans.y);
            }
            if (t >= 1.0f) {
                work->mode = 2;
                work->delay = 90;
            } else {
                work->angle++;
            }
            break;
        case 2:
            obj->trans.x -= 0.033333335f;
            if (obj->trans.x < 0.0f) {
                obj->trans.x = 0.0f;
                work->killF = TRUE;
            }
            HuSprGrpTPLvlSet(work->grpId, obj->trans.x);
            break;
    }
}

static void TelopTurnPauseHook(BOOL dispF)
{
    TELOP_TURN_WORK *work = (TELOP_TURN_WORK *)&telopTurnObj->work[0];
    int i;

    for (i = 0; i < 2; i++) {
        if (dispF) {
            HuSprAttrReset(work->grpId, i, HUSPR_ATTR_DISPOFF);
        } else {
            HuSprAttrSet(work->grpId, i, HUSPR_ATTR_DISPOFF);
        }
        if (work->lastF) {
            HuSprAttrSet(work->grpId, 1, HUSPR_ATTR_DISPOFF);
        }
    }
}

extern s32 MBPlayerNum;
extern BOOL MBPauseProcCheck(void);
extern void *MBMalloc(s32 size);
extern void *MBDataRead(int dataNum, int heap);
extern void MBPosNormto3D(Vec *src, int camNo, HuVecF *out);
extern void MBPosNormto2D(HuVecF *src, HuVecF *out);
extern u32 MBRandMod(u32 range);
extern float MBCosDeg(float deg);
extern void HuSprAnimKill(ANIMDATA *anim);
extern void HuMemDirectFree(void *ptr);

/* Work for the Koopa time telop (the bar sweep, dust burst and star sprite), stored in OMOBJ::data. */
typedef struct KoopaTimeWork_s {
    /* 0x00 */ u8 killF : 1;
    /* 0x00 */ u8 busyF : 1; /* Set while an effect, rise, shake or sprite is running. */
    /* 0x04 */ ANIMDATA *anim[5]; /* Bar textures 0-2, particle texture, star sprite. */
    /* 0x18 */ float riseY; /* Current bar offset. */
    /* 0x1C */ float riseT; /* 0 to 1 progress of the current rise, shifts the bar texture. */
    /* 0x20 */ float alpha;
    /* 0x24 */ s16 frame;
    /* 0x26 */ s16 unk26;
    /* 0x28 */ s16 time; /* Frames elapsed in the current rise. */
    /* 0x2A */ s16 maxTime; /* Rise length, 0 when idle. */
    /* 0x2C */ s16 sprTime;
    /* 0x2E */ s16 sprMode; /* 0 idle, 1 start, 2 pop in, 3 wobble. */
    /* 0x30 */ s16 shakeTime;
    /* 0x32 */ s16 shakeNum; /* Remaining shakes. */
    /* 0x34 */ s16 riseTarget;
    /* 0x36 */ s16 riseCur;
} KOOPA_TIME_WORK;

static HuVecF KoopaTimePos[4];
static HuVec2f KoopaTimeST[4];
static HuVec2f KoopaTimeSTBackup[4];

static HuVecF basePos[4] = {
    { -0.5f, 0.5f, 0.0f },
    { 0.5f, 0.5f, 0.0f },
    { 0.5f, -0.5f, 0.0f },
    { -0.5f, -0.5f, 0.0f },
};

static HuVec2f baseST[4] = {
    { 0.0f, 0.0f },
    { 2.0f, 0.0f },
    { 2.0f, 1.0f },
    { 0.0f, 1.0f },
};

static void KoopaTimeTelopUpdate(OMOBJ *obj);
static void KoopaTimeTelopDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void KoopaTimeTelopEffectHook(HU3D_MODEL *modelP, MBEFFECT *eff, Mtx mtx);

static inline MBEFFECT *KoopaTimeEffGet(s16 id)
{
    return Hu3DData[id].hookData;
}

static inline void *KoopaTimeDataRead(int dataNum)
{
    return MBDataRead(dataNum, 2);
}

static inline void KoopaTimeRiseYSet(KOOPA_TIME_WORK *work, float rate)
{
    work->riseY = work->riseTarget * rate;
}

OMOBJ *MBKoopaTimeTelopCreate(HuVec2f *pos, float scale, float alpha, int rise)
{
    OMOBJ *obj;
    KOOPA_TIME_WORK *work;
    HuVecF mdlPos;
    int hookId;
    MBEFFECT *eff;
    ANIMPAT *pat;
    int grpId;
    int i;

    obj = omAddObjEx(MBObjMan, 0, 3, 0, -1, KoopaTimeTelopUpdate);
    obj->data = MBMalloc(sizeof(KOOPA_TIME_WORK));
    omSetStatBit(obj, 0x100);
    obj->trans.x = pos->x;
    obj->trans.y = pos->y;
    obj->trans.z = -500.0f;
    obj->scale.x = scale;
    obj->scale.y = 1.0f;
    work = obj->data;
    work->anim[0] = HuSprAnimRead(KoopaTimeDataRead(0x80089));
    work->anim[1] = HuSprAnimRead(KoopaTimeDataRead(0x8008A));
    work->anim[2] = HuSprAnimRead(KoopaTimeDataRead(0x8008C));
    work->anim[3] = HuSprAnimRead(KoopaTimeDataRead(0x8007D));
    work->anim[4] = HuSprAnimRead(KoopaTimeDataRead(0x80088));
    HuSprAnimLock(work->anim[0]);
    HuSprAnimLock(work->anim[1]);
    HuSprAnimLock(work->anim[2]);
    HuSprAnimLock(work->anim[3]);
    HuSprAnimLock(work->anim[4]);
    hookId = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)KoopaTimeTelopDraw);
    obj->mdlId[0] = hookId;
    Hu3DData[hookId].hookData = obj;
    obj->mdlId[1] = MBEffectColorCreate(work->anim[3], 0x100, KoopaTimeTelopEffectHook, 5, 1);
    MBPosNormto3D(&obj->trans, 4, &mdlPos);
    for (i = 0; i < 2; i++) {
        Hu3DModelCameraSet(obj->mdlId[i], 4);
        Hu3DModelPosSetV(obj->mdlId[i], &mdlPos);
        Hu3DModelScaleSet(obj->mdlId[i], obj->scale.x, obj->scale.x, obj->scale.x);
        if (MBPauseProcCheck()) {
            Hu3DModelLayerSet(obj->mdlId[i], 5);
            Hu3DModelAttrSet(obj->mdlId[i], 0x200000);
        }
    }
    work->riseTarget = work->riseCur = rise;
    KoopaTimeRiseYSet(work, 0.2f);
    work->alpha = alpha;
    KoopaTimeEffGet(obj->mdlId[1])->alpha = alpha;
    pat = work->anim[0]->pat;
    for (i = 0; i < 4; i++) {
        KoopaTimePos[i].x = 2.0f * (pat->sizeX * basePos[i].x);
        KoopaTimePos[i].y = pat->sizeY * basePos[i].y;
        KoopaTimePos[i].z = basePos[i].z;
        KoopaTimeST[i].x = baseST[i].x;
        KoopaTimeST[i].y = baseST[i].y;
        KoopaTimeSTBackup[i] = KoopaTimeST[i];
    }
    DCFlushRangeNoSync(KoopaTimePos, sizeof(KoopaTimePos));
    DCFlushRangeNoSync(KoopaTimeST, sizeof(KoopaTimeST));
    DCFlushRangeNoSync(KoopaTimeSTBackup, sizeof(KoopaTimeSTBackup));
    grpId = HuSprGrpCreate(1);
    obj->mdlId[2] = grpId;
    HuSprGrpMemberSet(grpId, 0, HuSprCreate(work->anim[4], 100, 0));
    HuSprAttrSet(grpId, 0, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
    if (MBPauseProcCheck()) {
        HuSprDrawNoSet(grpId, 0, 0x40);
    }
    return obj;
}

void MBKoopaTimeTelopPosSet(OMOBJ *obj, float x, float y)
{
    HuVecF pos;

    obj->trans.x = x;
    obj->trans.y = y;
    MBPosNormto3D(&obj->trans, 4, &pos);
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    Hu3DModelPosSetV(obj->mdlId[1], &pos);
}

void MBKoopaTimeTelopTPLvlSet(OMOBJ *obj, float scale, float alpha)
{
    KOOPA_TIME_WORK *work = obj->data;
    float s;

    obj->scale.x = scale;
    work->alpha = alpha;
    s = obj->scale.x * obj->scale.y;
    Hu3DModelScaleSet(obj->mdlId[0], s, s, s);
    Hu3DModelScaleSet(obj->mdlId[1], obj->scale.x, obj->scale.x, obj->scale.x);
    KoopaTimeEffGet(obj->mdlId[1])->alpha = alpha;
}

void MBKoopaTimeTelopRise(OMOBJ *obj, u16 rise)
{
    KOOPA_TIME_WORK *work = obj->data;

    work->riseTarget = rise;
    work->busyF = TRUE;
}

void MBKoopaTimeTelopDustStart(OMOBJ *obj, u32 num)
{
    KOOPA_TIME_WORK *work = obj->data;
    float burstF;

    MBAudFXPlay(0x45F);
    KoopaTimeEffGet(obj->mdlId[1])->mode = num;
    work->busyF = TRUE;
    if (num > 72) {
        burstF = 1.0f;
    } else {
        burstF = 0.0f;
    }
    KoopaTimeEffGet(obj->mdlId[1])->burstF = burstF;
}

void MBKoopaTimeTelopFocus(OMOBJ *obj, u16 num)
{
    KOOPA_TIME_WORK *work = obj->data;

    work->shakeTime = 0;
    work->shakeNum = num;
    work->busyF = TRUE;
}

void MBKoopaTimeTelopSprStart(OMOBJ *obj)
{
    KOOPA_TIME_WORK *work = obj->data;

    work->sprTime = 0;
    work->sprMode = 1;
    work->busyF = TRUE;
    MBAudFXPlay(0x436);
}

BOOL MBKoopaTimeTelopCheck(OMOBJ *obj)
{
    KOOPA_TIME_WORK *work = obj->data;

    return work->busyF == 0;
}

void MBKoopaTimeTelopKill(OMOBJ *obj)
{
    KOOPA_TIME_WORK *work = obj->data;

    work->killF = TRUE;
    work->alpha = 0.0f;
}

static void KoopaTimeTelopUpdate(OMOBJ *obj)
{
    KOOPA_TIME_WORK *work = obj->data;
    MBEFFECT *eff;
    HuVecF pos;
    int shakeT;
    int i;
    int grpId;
    void *data;
    float t;
    float s;

    if (MBKillCheck() || work->killF) {
        if (obj->mdlId[0] > 0) {
            Hu3DModelKill(obj->mdlId[0]);
            obj->mdlId[0] = -1;
        }
        if (obj->mdlId[1] > 0) {
            MBEffectKill(obj->mdlId[1]);
            obj->mdlId[1] = -1;
        }
        if (obj->mdlId[2] >= 0) {
            HuSprGrpKill(obj->mdlId[2]);
            obj->mdlId[2] = -1;
        }
        HuSprAnimKill(work->anim[0]);
        HuSprAnimKill(work->anim[1]);
        HuSprAnimKill(work->anim[2]);
        HuSprAnimKill(work->anim[3]);
        HuSprAnimKill(work->anim[4]);
        data = obj->data;
        HuMemDirectFree(data);
        obj->data = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (work->maxTime == 0 && work->riseCur != work->riseTarget) {
        work->time = 0;
        work->maxTime = 60;
        MBAudFXPlay(0x433);
    }
    if (work->maxTime != 0) {
        work->time++;
        t = (float)work->time / (float)work->maxTime;
        work->riseT = 0.5f + 0.5f * MBSinDeg(360.0f * t - 90.0f);
        s = 0.5f + 0.5f * MBSinDeg(180.0f * t - 90.0f);
        s = work->riseCur + s * ((float)work->riseTarget - (float)work->riseCur);
        s *= 0.2f;
        work->riseY = s;
        if (work->time >= work->maxTime) {
            work->time = work->maxTime = 0;
            work->riseCur = work->riseTarget;
            if (work->riseTarget >= 5) {
                MBAudFXPlay(0x434);
            }
        }
    }
    if (work->shakeNum != 0) {
        if (work->shakeTime == 0) {
            for (i = 0; i < MBPlayerNum; i++) {
                omVibrate(i, 20, 4, 4);
            }
        }
        work->shakeTime++;
        shakeT = work->shakeTime;
        if (shakeT <= 4) {
            t = shakeT / 4.0f;
            t = MBSinDeg(90.0f * t);
        } else if (shakeT <= 20) {
            t = (shakeT - 4) / 16.0f;
            t = (1.0f - t) * (1.0f - t);
        } else {
            t = 0.0f;
        }
        s = 0.4f;
        obj->scale.y = 1.0f + t * s;
        if (work->shakeTime >= 30) {
            work->shakeTime = 0;
            work->shakeNum--;
        }
    } else {
        work->shakeTime = 0;
        obj->scale.y = 1.0f;
    }
    if (work->sprMode != 0) {
        grpId = obj->mdlId[2];
        switch (work->sprMode) {
            case 1:
                MBPosNormto2D(&obj->trans, &pos);
                pos.y += 48.0f * obj->scale.x;
                obj->rot.x = pos.x;
                obj->rot.y = pos.y;
                HuSprPosSet(grpId, 0, obj->rot.x, obj->rot.y);
                HuSprAttrReset(grpId, 0, HUSPR_ATTR_DISPOFF);
                work->sprTime = 0;
                work->sprMode++;
                /* fallthrough */
            case 2:
                work->sprTime++;
                t = work->sprTime / 20.0f;
                t = 2.0f * MBSinDeg(90.0f * t);
                HuSprScaleSet(grpId, 0, t, t);
                if (work->sprTime >= 20.0f) {
                    work->sprTime = 0;
                    work->sprMode++;
                }
                break;
            case 3:
                work->sprTime++;
                t = work->sprTime / 30.0f;
                s = 2.0f + -0.75f * t;
                t = (1.0f - t) * MBSinDeg(3600.0f * t);
                t = s + 0.5f * t;
                HuSprScaleSet(grpId, 0, t, t);
                if (work->sprTime >= 30.0f) {
                    work->sprTime = 0;
                    work->sprMode++;
                }
                break;
            default:
                work->sprMode = 0;
                break;
        }
    }
    work->busyF = FALSE;
    if (work->maxTime != 0) {
        work->busyF = TRUE;
    }
    if (work->shakeNum != 0) {
        work->busyF = TRUE;
    }
    if (work->sprMode != 0) {
        work->busyF = TRUE;
    }
    eff = KoopaTimeEffGet(obj->mdlId[1]);
    if (eff->mode != 0 || eff->time != 0) {
        work->busyF = TRUE;
    }
    work->frame++;
    MBPosNormto3D(&obj->trans, 4, &pos);
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    t = obj->scale.x * obj->scale.y;
    Hu3DModelScaleSet(obj->mdlId[0], t, t, t);
}

static void KoopaTimeTelopDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static GXColor colorFade = { 0x90, 0, 0, 0 };
    OMOBJ *obj = modelP->hookData;
    KOOPA_TIME_WORK *work = obj->data;
    Mtx texMtx;
    float scroll;
    float inv;

    if (work->alpha <= 0.001f) {
        return;
    }
    HuSprTexLoad(work->anim[0], 0, GX_TEXMAP0, GX_MIRROR, GX_CLAMP, GX_LINEAR);
    HuSprTexLoad(work->anim[1], 0, GX_TEXMAP1, GX_MIRROR, GX_CLAMP, GX_LINEAR);
    HuSprTexLoad(work->anim[2], 0, GX_TEXMAP2, GX_REPEAT, GX_CLAMP, GX_LINEAR);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    scroll = 0.015625f * (work->frame & 0x7F);
    inv = 1.0f - work->riseT;
    PSMTXTrans(texMtx, scroll, work->riseY - 1.0f, 0.0f);
    PSMTXScaleApply(texMtx, texMtx, 1.5f, 12.0f + 32.0f * inv, 1.0f);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
    GXSetNumTevStages(3);
    colorFade.a = (u8)(255.0f * work->alpha);
    GXSetTevColor(GX_TEVREG1, colorFade);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXA, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXA, GX_CC_C0, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetArray(GX_VA_POS, KoopaTimePos, sizeof(HuVecF));
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, KoopaTimeST, sizeof(HuVec2f));
    GXSetCullMode(GX_CULL_NONE);
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2u16(0, 0);
    GXPosition2u16(1, 1);
    GXPosition2u16(2, 2);
    GXPosition2u16(3, 3);
}

static void KoopaTimeTelopEffectHook(HU3D_MODEL *modelP, MBEFFECT *eff, Mtx mtx)
{
    MBEFFECTDATA *p;
    int num;
    BOOL burstF = FALSE;
    int spawnN;
    int i;
    num = eff->num;

    if (eff->count == 0) {
        eff->count = 1;
        for (i = 0, p = eff->data; i < num; i++, p++) {
            p->time = 0;
            p->color.a = 0;
            p->scale = 0.0f;
        }
        eff->colorIn[0] = 2;
        eff->colorIn[1] = 10;
        eff->colorIn[2] = 8;
        eff->colorIn[3] = 15;
        eff->tevColor[0].r = 110;
        eff->tevColor[0].g = 110;
        eff->tevColor[0].b = 110;
        eff->mode = eff->time = 0;
    }
    if (eff->burstF > 0.0f) {
        burstF = TRUE;
    }
    if (eff->mode != 0) {
        eff->mode--;
        spawnN = 2;
        if (burstF) {
            spawnN = 4;
        }
        for (; spawnN != 0; spawnN--) {
            for (i = 0, p = eff->data; i < num; i++, p++) {
                if (p->time == 0) {
                    float speed = 5.0f;
                    float ramp = 0.0f;
                    float ang;
                    HuVecF dir;

                    if (eff->time > 20) {
                        ramp = (eff->time - 20) / 20.0f;
                        if (ramp > 1.0f) {
                            ramp = 1.0f;
                        }
                        speed += 40.0f * ramp;
                        if (burstF) {
                            speed *= 0.6f;
                        }
                    }
                    ang = -35.0f + speed * (MBRandMod(0x10000000) * 3.7252903e-9f - 0.5f);
                    dir.x = MBCosDeg(ang);
                    dir.y = MBSinDeg(ang);
                    dir.z = 0.0f;
                    p->pos.x = 16.0f;
                    p->pos.y = 4.0f;
                    p->pos.z = 0.0f;
                    p->vel.x = 2.5f * dir.x;
                    p->vel.y = 2.5f * dir.y;
                    p->vel.z = 0.0f;
                    p->scaleStep = 1.6f * (0.8f + 0.2f * (MBRandMod(0x10000000) * 3.7252903e-9f));
                    p->scale = 8.0f + 4.0f * ramp;
                    p->color.r = MBRandMod(20) + 230;
                    p->color.g = MBRandMod(20) + 230;
                    p->color.b = MBRandMod(20) + 230;
                    p->color.a = MBRandMod(30) + 140;
                    p->alphaF = p->color.a;
                    p->weight = MBRandMod(360);
                    p->time = MBRandMod(5) + 20;
                    if (burstF) {
                        if (spawnN >= 2) {
                            PSVECAdd(&p->pos, &p->vel, &p->pos);
                        }
                        PSVECScale(&p->vel, &p->vel, 2.0f);
                        p->scale *= 1.5f;
                    }
                    if (spawnN & 1) {
                        p->pos.x *= -1.0f;
                        p->vel.x *= -1.0f;
                    }
                    break;
                }
            }
        }
    }
    eff->time = 0;
    for (i = 0, p = eff->data; i < num; i++, p++) {
        if (p->time != 0) {
            PSVECAdd(&p->pos, &p->vel, &p->pos);
            if (p->time < 10) {
                p->vel.x *= 0.85f;
                p->vel.y *= 0.85f;
                p->scale += 2.0f;
                p->vel.y += 0.3f;
            }
            p->scale += p->scaleStep;
            if (p->alphaF > 5.0f) {
                p->alphaF -= 5.0f;
            }
            if (p->time < 5) {
                p->alphaF *= 0.8f;
            }
            if (p->time != 0) {
                p->time--;
            }
            if (p->time == 0) {
                p->alphaF = 0.0f;
                p->scale = 0.0f;
            }
            p->color.a = (u8)(p->alphaF * eff->alpha);
            eff->time++;
        }
    }
}

extern s32 MBPlayerTurnNum;
extern int abs(int x);
extern void MBAudFXStop(int seNo);
extern u8 WipeCheckEnd(void);
extern int GWSaveFlagGet(int flagNo);
extern int MBPlayerMoveFlagTeamCheck(int playerNo);
extern int MBPauseDataNumGet(int dataNum);
extern BOOL MBPadBtnADownOther(int playerNo);

#define FLAG_BOARD_WALKDONE 0x10013
#define FLAG_BOARD_TAUNT_OFF 0x1000F

typedef struct TauntWork_s {
    /* 0x00 */ u8 killF : 1;
} TAUNT_WORK;

static const s32 TauntSeIdTbl[15] = {
    0x20B, 0x1F3, 0x253, 0x2B3, 0x283, 0x1AB, 0x29B, 0x1C3, 0x26B, 0x1DB, 0x223, 0x23B, 0x23B, 0x23B, 0x23B,
};

static s32 TauntSeNo[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };

static void TauntObjUpdate(OMOBJ *obj);

void MBTauntInit(void)
{
    int i;

    tauntObj = omAddObjEx(MBObjMan, 0x7E00, 0, 0, -1, TauntObjUpdate);
    for (i = 0; i < 8; i++) {
        TauntSeNo[i] = -1;
    }
    _SetFlag(FLAG_BOARD_WALKDONE);
}

void MBTauntClose(void)
{
    if (tauntObj) {
        TAUNT_WORK *work = (TAUNT_WORK *)&tauntObj->work[0];

        work->killF = TRUE;
        _SetFlag(FLAG_BOARD_WALKDONE);
    }
}

static void TauntObjUpdate(OMOBJ *obj)
{
    int padNo;
    TAUNT_WORK *work = (TAUNT_WORK *)&obj->work[0];
    int i;

    if (work->killF || MBKillCheck()) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (TauntSeNo[i] >= 0) {
                MBAudFXStop(TauntSeNo[i]);
                TauntSeNo[i] = -1;
            }
        }
        tauntObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (TauntSeNo[i] >= 0 && HuAudFXStatusGet(TauntSeNo[i]) == 0) {
            TauntSeNo[i] = -1;
        }
    }
    if (MBPauseProcCheck() || _CheckFlag(FLAG_BOARD_WALKDONE) || WipeCheckEnd() || GwSystem.turnPlayerNo == -1
        || _CheckFlag(FLAG_BOARD_TAUNT_OFF)) {
        return;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        int charNo;
        int unlockF;
        BOOL tagF;

        if (GwPlayer[i].padNo == GwPlayer[GwSystem.turnPlayerNo].padNo) {
            continue;
        }
        if (GwPlayer[i].comF) {
            continue;
        }
        padNo = GwPlayer[i].padNo;
        charNo = GwPlayer[i].charNo;
        unlockF = GWSaveFlagGet(9);
        if (unlockF == 0) {
            continue;
        }
        if (TauntSeNo[i] >= 0) {
            continue;
        }
        tagF = FALSE;
        {
            BOOL tf = GwSystem.tagF;

            if (tf) {
                if (GwSystem.team) {
                    tagF = TRUE;
                }
            }
        }
        if (tagF) {
            if (MBPadBtnADownOther(i)) {
                TauntSeNo[i] = MBAudFXPlay((s16)TauntSeIdTbl[charNo]);
            }
        } else if (HuPadBtnDown[padNo] & 0x4000) {
            TauntSeNo[i] = MBAudFXPlay((s16)TauntSeIdTbl[charNo]);
        }
    }
}

int MBLanguageGet(void)
{
    static s32 LanguageTbl[6][2] = {
        { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 }, { 5, 5 },
    };
    int lang = GWLanguageGet();
    int i;

    for (i = 0; i < 6; i++) {
        if (lang == LanguageTbl[i][0]) {
            break;
        }
    }
    return LanguageTbl[i][1];
}

void MBLanguageSet(int lang)
{
    static s32 LanguageTblSet[6][2] = {
        { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 }, { 5, 5 },
    };
    int i;
    int val;

    for (i = 0; i < 6; i++) {
        if (lang == LanguageTblSet[i][0]) {
            break;
        }
    }
    val = LanguageTblSet[i][1];
    GwCommon.language = val;
}

static u32 BoardDirTbl[6] = { 0x80000, 0x90000, 0x80000, 0x80000, 0x80000, 0x80000 };

static inline u32 BoardDirGet(int no)
{
    if (no < 0) {
        no = 0;
    }
    return BoardDirTbl[no];
}

int MBBoardDataNumGet(int dataNum)
{
    int lang = MBLanguageGet();

    if ((dataNum & 0xFFFF0000) != 0x80000) {
        return MBPauseDataNumGet(dataNum);
    }
    if (lang < 0) {
        lang = 0;
    }
    return (dataNum & 0xFFFF) | BoardDirGet(lang);
}

void MBBoardDataDirRead(void)
{
    int lang = MBLanguageGet();
    int i;

    if (lang < 0) {
        lang = 0;
    }
    for (i = 0; i < 6; i++) {
        if (BoardDirGet(i) == BoardDirGet(lang)) {
            continue;
        }
        if ((void *)HuARDirCheck(BoardDirGet(i)) != NULL) {
            HuARDirFree(BoardDirGet(i));
        }
        if (HuDataReadChk(BoardDirGet(i)) >= 0) {
            HuDataDirClose(BoardDirGet(i));
        }
    }
    if ((void *)HuARDirCheck(BoardDirGet(lang)) == NULL) {
        HuAR_DVDtoARAM(BoardDirGet(lang));
        while (HuARDMACheck() != 0) {
        }
    }
}

void MBBoardARDirClose(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        if ((void *)HuARDirCheck(BoardDirGet(i)) != NULL) {
            HuARDirFree(BoardDirGet(i));
        }
    }
}

/* One controller snapshot; PadData has one entry per player and PadTurnData one per turn group. */
typedef struct PadData_s {
    /* 0x00 */ u16 btn;
    /* 0x02 */ u16 btnPrev;
    /* 0x04 */ u16 btnDown;
    /* 0x06 */ u16 btnRep;
    /* 0x08 */ u16 repState;
    /* 0x0A */ s8 stkX;
    /* 0x0B */ s8 stkY;
    /* 0x0C */ s8 stkX2;
    /* 0x0D */ s8 stkY2;
    /* 0x0E */ u8 btnA : 1;
    /* 0x0E */ u8 btnADown : 1;
    /* 0x0E */ u8 btnARep : 1;
    /* 0x0E */ u8 btnARepState : 1;
    /* 0x0E */ u8 btnAOther : 1;
    /* 0x0E */ u8 btnADownOther : 1;
    /* 0x0E */ u8 btnARepOther : 1;
    /* 0x0E */ u8 btnARepStateOther : 1;
    /* 0x0F */ u8 repCnt; /* A repeat delay. */
    /* 0x10 */ u8 repCntOther;
    /* 0x11 */ u8 repCntUD; /* d-stick up/down repeat delay in PadADConv8P. */
    /* 0x12 */ u8 repCntLR;
} PAD_DATA;

static PAD_DATA PadData[8];
static PAD_DATA PadTurnData[4];

static void PadRead(PAD_DATA *d, int padNo);
static void PadRead8P(PAD_DATA *d, int padNo, int team, int sub);
static void PadADConv(PAD_DATA *d, int padNo);
static void PadADConv8P(PAD_DATA *d);

/* Applies the dead zone and rescales a raw stick axis to the -127..127 range. */
static inline s8 PadStkNorm(int v, float k)
{
    int raw = v;

    v = abs(raw) - 8;
    if (v > 0) {
        v = (int)(127.0f * (k * v));
        if (v > 127) {
            v = 127;
        }
        if (raw < 0) {
            v = -v;
        }
    } else {
        v = 0;
    }
    return v;
}

typedef struct PadRepeat_s {
    u16 btn;
    u16 rep;
    u16 state;
} PAD_REPEAT;

void MBPadInit(void)
{
    memset(PadData, 0, sizeof(PadData));
    memset(PadTurnData, 0, sizeof(PadTurnData));
}

int MBPadStkTypeGet(int padBtn)
{
    BOOL teamF = FALSE;
    int type;
    BOOL f = FALSE;
    BOOL tf = GwSystem.tagF;

    if (tf) {
        if (GwSystem.team) {
            f = TRUE;
        }
    }
    if (f) {
        teamF = TRUE;
    }
    type = 0;
    if (teamF) {
        type = 1;
        if (padBtn & 4) {
            type++;
        }
    }
    return type;
}

void MBPadRead(void)
{
    PAD_DATA *d = PadData;
    int i;
    int j;
    int padNo;
    int sub;
    int team;

    for (i = 0; i < MBPlayerNum; i++, d++) {
        BOOL teamF;
        BOOL f;
        BOOL g;

        padNo = GwPlayer[i].padNo;
        teamF = FALSE;
        f = FALSE;

        {
            BOOL tf = GwSystem.tagF;

            if (tf) {
                if (GwSystem.team) {
                    f = TRUE;
                }
            }
        }
        if (f) {
            teamF = TRUE;
        }
        if (!teamF) {
            g = FALSE;

            {
                BOOL tf = GwSystem.tagF;

                if (tf) {
                    if (GwSystem.team) {
                        g = TRUE;
                    }
                }
            }
            if (g) {
                PadRead8P(d, padNo, 1, 0);
            } else {
                PadRead(d, padNo);
            }
        } else {
            sub = (i & 4) != 0;
            team = MBPlayerMoveFlagTeamCheck(i);

            PadRead8P(d, padNo, team, sub);
        }
    }
    d = PadTurnData;
    for (j = 0; j < MBPlayerTurnNum; j++, d++) {
        int playerNo = MBPlayerGrpFindPlayer(j, 0);

        padNo = GwPlayer[playerNo].padNo;

        PadADConv(d, padNo);
    }
    d = PadData;
    for (i = 0; i < MBPlayerNum; i++, d++) {
        PadADConv8P(d);
    }
    d = PadTurnData;
    for (j = 0; j < MBPlayerTurnNum; j++, d++) {
        PadADConv8P(d);
    }
}

u16 MBPadBtn(int no)
{
    return PadData[no].btn;
}

u16 MBPadBtnDown(int no)
{
    return PadData[no].btnDown;
}

u16 MBPadBtnRep(int no)
{
    return PadData[no].btnRep;
}

BOOL MBPadBtnA(int no)
{
    return PadData[no].btnA;
}

BOOL MBPadBtnAOther(int no)
{
    return PadData[no].btnAOther;
}

BOOL MBPadBtnADown(int no)
{
    return PadData[no].btnADown;
}

BOOL MBPadBtnADownOther(int no)
{
    return PadData[no].btnADownOther;
}

BOOL MBPadBtnARep(int no)
{
    return PadData[no].btnARep;
}

BOOL MBPadBtnARepOther(int no)
{
    return PadData[no].btnARepOther;
}

s8 MBPadStkX(int no)
{
    return PadData[no].stkX;
}

s8 MBPadStkY(int no)
{
    return PadData[no].stkY;
}

s8 MBPadStkX2(int no)
{
    return PadData[no].stkX2;
}

s8 MBPadStkY2(int no)
{
    return PadData[no].stkY2;
}

u16 MBPadTurnBtn(int no)
{
    return PadTurnData[no].btn;
}

u16 MBPadTurnBtnDown(int no)
{
    return PadTurnData[no].btnDown;
}

u16 MBPadTurnBtnRep(int no)
{
    return PadTurnData[no].btnRep;
}

s8 MBPadTurnStkX(int no)
{
    return PadTurnData[no].stkX;
}

s8 MBPadTurnStkY(int no)
{
    return PadTurnData[no].stkY;
}

static void PadRead(PAD_DATA *d, int padNo)
{
    int x;
    int x2;

    d->btnPrev = d->btn;
    d->btn = HuPadBtn[padNo] & 0x7F60;
    d->btnDown = HuPadBtnDown[padNo] & 0x7F60;
    d->btnRep = HuPadBtnRep[padNo] & 0x7F60;
    d->btnA = (d->btn & 0x100) != 0;
    d->btnADown = (d->btnDown & 0x100) != 0;
    d->btnARep = (d->btnRep & 0x100) != 0;
    d->btnAOther = d->btnA;
    d->btnADownOther = d->btnADown;
    d->btnARepOther = d->btnARep;
    x = PadStkNorm(HuPadStkX[padNo], 1.0f / 48.0f);
    x2 = PadStkNorm(HuPadSubStkX[padNo], 1.0f / 36.0f);
    d->stkX2 = d->stkX = abs(x) >= abs(x2) ? x : x2;
    x = PadStkNorm(HuPadStkY[padNo], 1.0f / 48.0f);
    x2 = PadStkNorm(HuPadSubStkY[padNo], 1.0f / 36.0f);
    d->stkY2 = d->stkY = abs(x) >= abs(x2) ? x : x2;
}

/* Auto repeat for one group of buttons: initial delay 20 frames, then every 2 frames. */
static inline int PadRepeat(int mask, PAD_REPEAT *r, int cnt)
{
    int inv = ~mask;
    int tbl[2] = { 20, 2 };
    u32 m = r->btn & mask;

    if (m) {
        if (cnt) {
            cnt--;
            m = 0;
        } else {
            int idx = (m != (r->state & mask)) ? 0 : 1;

            cnt = tbl[idx];
            r->state = (r->state & inv) | m;
        }
    } else {
        cnt = 0;
        r->state = r->state & inv;
    }
    r->rep = (r->rep & inv) | m;
    return cnt;
}

static void PadRead8P(PAD_DATA *d, int padNo, int team, int sub)
{
    u16 mask;
    u32 prevA;
    u32 prevAOther;
    PAD_REPEAT r;
    int x;
    int x2;
    d->btnPrev = d->btn;

    mask = 0x7F60;
    d->btn = mask & HuPadBtn[padNo];
    d->btnDown = mask & HuPadBtnDown[padNo];
    d->btnRep = mask & HuPadBtnRep[padNo];
    prevA = d->btnA;
    prevAOther = d->btnAOther;
    d->btnA = (d->btn & 0x100) != 0;
    d->btnAOther = 0;
    if (HuPadBtn[padNo] & 0x2000) {
        d->btnA |= 1;
        if (sub) {
            d->btnAOther |= 1;
        }
    }
    if (HuPadBtn[padNo] & 0x4000) {
        d->btnA |= 1;
        if (!sub) {
            d->btnAOther |= 1;
        }
    }
    d->btnADown = d->btnA & ~prevA;
    d->btnADownOther = d->btnAOther & ~prevAOther;
    r.btn = d->btnA;
    r.rep = 0;
    r.state = d->btnARepState;
    d->repCnt = PadRepeat(1, &r, d->repCnt);
    d->btnARep = r.rep;
    d->btnARepState = r.state;
    r.btn = d->btnAOther;
    r.rep = 0;
    r.state = d->btnARepStateOther;
    d->repCntOther = PadRepeat(1, &r, d->repCntOther);
    d->btnARepOther = r.rep;
    d->btnARepStateOther = r.state;
    x = PadStkNorm(HuPadStkX[padNo], 1.0f / 48.0f);
    x2 = PadStkNorm(HuPadSubStkX[padNo], 1.0f / 36.0f);
    d->stkX = abs(x) >= abs(x2) ? x : x2;
    d->stkX2 = sub ? x2 : x;
    x = PadStkNorm(HuPadStkY[padNo], 1.0f / 48.0f);
    x2 = PadStkNorm(HuPadSubStkY[padNo], 1.0f / 36.0f);
    d->stkY = abs(x) >= abs(x2) ? x : x2;
    d->stkY2 = sub ? x2 : x;
}

static void PadADConv(PAD_DATA *d, int padNo)
{
    u32 prevA;
    PAD_REPEAT r;
    int x;
    int x2;

    d->btnPrev = d->btn;
    d->btn = HuPadBtn[padNo] & 0x7F60;
    d->btnDown = HuPadBtnDown[padNo] & 0x7F60;
    d->btnRep = HuPadBtnRep[padNo] & 0x7F60;
    prevA = d->btnA;
    d->btnA = (HuPadBtn[padNo] & 0x100) != 0;
    d->btnADown = d->btnA & ~prevA;
    r.btn = d->btnA;
    r.rep = 0;
    r.state = d->btnARepState;
    d->repCnt = PadRepeat(1, &r, d->repCnt);
    d->btnARep = r.rep;
    d->btnARepState = r.state;
    x = PadStkNorm(HuPadStkX[padNo], 1.0f / 48.0f);
    x2 = PadStkNorm(HuPadSubStkX[padNo], 1.0f / 36.0f);
    d->stkX = abs(x) >= abs(x2) ? x : x2;
    x = PadStkNorm(HuPadStkY[padNo], 1.0f / 48.0f);
    x2 = PadStkNorm(HuPadSubStkY[padNo], 1.0f / 36.0f);
    d->stkY = abs(x) >= abs(x2) ? x : x2;
}

/* Builds d-stick direction bits (1 left, 2 right, 4 down, 8 up) from the stick and adds auto repeat. */
static void PadADConv8P(PAD_DATA *d)
{
    int dir = 0;
    int ax = abs(d->stkX);
    int ay = abs(d->stkY);
    BOOL diagF = FALSE;
    PAD_REPEAT r;

    if (ax >= 36 && ay >= 36 && ay >= 86 - ax) {
        diagF = TRUE;
    }
    if (ax > 50 || diagF) {
        dir = d->stkX >= 0 ? 2 : 1;
    }
    if (ay > 50 || diagF) {
        dir |= d->stkY >= 0 ? 8 : 4;
    }
    d->btn = (d->btn & ~0xF) | dir;
    dir &= ~d->btnPrev;
    d->btnDown = (d->btnDown & ~0xF) | dir;
    r.btn = d->btn;
    r.state = d->repState;
    r.rep = d->btnRep;
    d->repCntLR = PadRepeat(3, &r, d->repCntLR);
    d->repCntUD = PadRepeat(0xC, &r, d->repCntUD);
    d->btnRep = r.rep;
    d->repState = r.state;
}

s8 MBPadStkXGet(int padNo)
{
    s8 x = HuPadStkX[padNo];
    s8 x2 = HuPadSubStkX[padNo];

    if (abs(x) > abs(x2)) {
        if (abs(x) < 8) {
            return 0;
        }
        return x;
    }
    if (abs(x2) < 8) {
        return 0;
    }
    return x2;
}

s8 MBPadStkYGet(int padNo)
{
    s8 y = HuPadStkY[padNo];
    s8 y2 = HuPadSubStkY[padNo];

    if (abs(y) > abs(y2)) {
        if (abs(y) < 8) {
            return 0;
        }
        return y;
    }
    if (abs(y2) < 8) {
        return 0;
    }
    return y2;
}
