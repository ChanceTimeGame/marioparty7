/* Board branch (fork in the road) selection. */
#include "dolphin.h"
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "game/gamework.h"
#include "game/object.h"
#include "game/process.h"

#define MASU_LINK_MAX 10
#define MB_BRANCH_MOVE_FLAG_DEFAULT 0x2020

/* Board space; only the fields used here are named. */
typedef struct Masu_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u16 flag;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ u32 mAttr;
    /* 0x18 */ u8 unk18[0x64 - 0x18];
    /* 0x64 */ u16 linkNum;
    /* 0x66 */ u16 linkTbl[MASU_LINK_MAX];
} MASU;

typedef int (*MBBRANCHCOMHOOK)(int playerNo, int linkNum, s16 *linkTbl, BOOL flag);

extern OMOBJMAN *MBObjMan;

extern MASU *MBMasuGet(s16 masuId);
extern void MBMasuPosGet(s16 masuId, Vec *pos);
extern s16 MBMasuLinkSrcGet(s16 masuId, s16 *linkTbl);
extern s32 MBMasuIdSearch(s16 fromId, s16 toId);
extern s32 MBMasuTypeSearchEnd(s32 masuId, s32 type, BOOL a, BOOL b);
extern void MB3Dto2D(Vec *pos, Vec *pos2D);
extern u32 MBRandMod(u32 range);
extern GWPLAYER *MBPlayerWorkGet(int playerNo);
extern s32 MBPlayerPosFixSnapGet(int playerNo);
extern void MBPlayerPosFixSnapSet(int playerNo, s32 snap);
extern void MBPlayerMotIdleSet(int playerNo);
extern BOOL MBPlayerTeamWalkWait(int playerNo);
extern BOOL MBPlayerTeamMoveWait(int playerNo);
extern void MBTamagoEnableSet(BOOL enable);
extern void MBPausePadConfigEnableSet(BOOL enable);
extern void MBWalkNumDispSet(int playerNo, BOOL disp);
extern void MBScrollExec(int playerNo, BOOL up);
extern int MBTutorialCall(int no);
extern int MBAudFXPlay(s16 seId);
extern BOOL MBKillCheck(void);
extern s32 MBBoardDataNumGet(s32 dataNo);
extern s16 MBModelCreate(s32 dataNum, void *motTbl, BOOL a);
extern void MBModelKill(s16 modelId);
extern void MBModelLayerSet(s16 modelId, s32 layer);
extern void MBModelRotSet(s16 modelId, float x, float y, float z);
extern void MBModelPosSetV(s16 modelId, Vec *pos);
extern void MBModelScaleSet(s16 modelId, float x, float y, float z);
extern s32 MBWinCreateHelp(s32 mess);
extern void MBWinPadTrigInsertMesSet(s16 win, s32 a, s32 b);
extern void MBWinPadStkInsertMesSet(s16 win, s32 a, s32 b);
extern void MBTopWinKill(void);
extern float MBCosDeg(float deg);
extern float MBSinDeg(float deg);
extern s8 MBPadStkX(int playerNo);
extern s8 MBPadStkY(int playerNo);
extern u16 MBPadBtnDown(int playerNo);
extern s32 MBPadBtnA(int playerNo);

typedef struct BranchGuideWork_s {
    /* 0x00 */ u8 killF : 1;
    /* 0x00 */ u8 playerNo : 3;
    /* 0x00 */ u8 linkNum : 3;
    /* 0x00 */ u8 flag : 1;
    /* 0x01 */ s8 choice;
    /* 0x02 */ s16 angle;
    /* 0x04 */ s16 mdlTemp;
    /* 0x06 */ s16 modelId[4];
} BRANCHGUIDEWORK;

static OMOBJ *GuideObj[8];
static MBBRANCHCOMHOOK BranchComChoiceHook;
static u32 BranchFlag;
static u16 BranchMoveFlag;

static void BranchGuideUpdate(OMOBJ *obj);
static int BranchComChoiceGet(int playerNo, int linkNum, s16 *linkTbl, BOOL flag);

void MBBranchMoveFlagInit(void);
void MBBranchFlagInit(void);
u16 MBBranchMoveFlagGet(void);
u32 MBBranchFlagGet(void);
BOOL MBBranchCheck(s32 masuId);

void MBBranchInit(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        GuideObj[i] = NULL;
    }
    BranchComChoiceHook = NULL;
    MBBranchMoveFlagInit();
    MBBranchFlagInit();
}

static void BranchGuideCreate(int playerNo, int masuId, s16 *linkTbl, int linkNum, s16 choiceStart)
{
    BRANCHGUIDEWORK *work;
    OMOBJ *obj;
    Vec pos;
    Vec posLink;
    Vec dirLink;
    float angle;
    int i;

    if (GuideObj[playerNo] || linkNum <= 1) {
        return;
    }
    GuideObj[playerNo] = obj = omAddObjEx(MBObjMan, 0x100, 0, 0, -1, BranchGuideUpdate);
    omSetStatBit(obj, 0x100);
    obj->scale.x = obj->scale.y = obj->scale.z = 3.0f;
    work = (BRANCHGUIDEWORK *)&obj->work[0];
    work->linkNum = linkNum;
    work->killF = FALSE;
    work->flag = FALSE;
    work->playerNo = playerNo;
    work->angle = 0;
    work->choice = choiceStart;
    if (!_CheckFlag(0x1000F)) {
        s32 win = MBWinCreateHelp(0xB0012);
        MBWinPadTrigInsertMesSet(win, 0, 0);
        MBWinPadStkInsertMesSet(win, 0, 1);
    }
    MBMasuPosGet(masuId, &pos);
    pos.y += 350.0f;
    for (i = 0; i < linkNum; i++) {
        work->modelId[i] = MBModelCreate(MBBoardDataNumGet(0x80000), NULL, TRUE);
        MBModelLayerSet(work->modelId[i], 4);
        MBMasuPosGet(linkTbl[i], &posLink);
        PSVECSubtract(&posLink, &pos, &dirLink);
        angle = fmod(180.0 * (atan2(dirLink.x, dirLink.z) / M_PI), 360.0);
        MBModelRotSet(work->modelId[i], 0.0f, angle, 0.0f);
        MBModelLayerSet(work->modelId[i], 4);
        posLink.x = pos.x + (100.0 * sin(M_PI * angle / 180.0));
        posLink.y = pos.y;
        posLink.z = pos.z + (100.0 * cos(M_PI * angle / 180.0));
        MBModelPosSetV(work->modelId[i], &posLink);
        MBModelScaleSet(work->modelId[i], obj->scale.x, obj->scale.y, obj->scale.z);
    }
}

static void BranchGuideUpdate(OMOBJ *obj)
{
    BRANCHGUIDEWORK *work = (BRANCHGUIDEWORK *)&obj->work[0];

    if (work->killF || MBKillCheck()) {
        int i;

        for (i = 0; i < work->linkNum; i++) {
            MBModelKill(work->modelId[i]);
            work->modelId[i] = -1;
        }
        work->linkNum = 0;
        if (!_CheckFlag(0x1000F)) {
            MBTopWinKill();
        }
        GuideObj[work->playerNo] = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    work->angle += 8;
    if (work->angle > 180) {
        work->angle -= 180;
    }
    obj->scale.x = work->angle;
    obj->scale.x = obj->scale.y = obj->scale.z = sin(M_PI * (float)work->angle / 180.0) + 3.0;
    if (work->choice < work->linkNum) {
        MBModelScaleSet(work->modelId[work->choice], obj->scale.x, obj->scale.y, obj->scale.z);
    }
}

static inline void BranchGuideChoiceSet(int playerNo, int choice)
{
    if (GuideObj[playerNo]) {
        BRANCHGUIDEWORK *work = (BRANCHGUIDEWORK *)&GuideObj[playerNo]->work[0];
        work->choice = choice;
    }
}

static inline void BranchGuideKill(int playerNo)
{
    if (GuideObj[playerNo]) {
        BRANCHGUIDEWORK *work = (BRANCHGUIDEWORK *)&GuideObj[playerNo]->work[0];
        work->killF = TRUE;
        HuPrcSleep(10);
    }
}

static inline int GetLinkNoPrev(s16 masuId, s16 prevId, s16 *linkTbl)
{
    int linkNum = 0;
    MASU *masuP = MBMasuGet(masuId);
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *masuLinkP = MBMasuGet(masuP->linkTbl[i]);
        if ((masuLinkP->flag & MBBranchMoveFlagGet()) == 0 && (masuLinkP->mAttr & MBBranchFlagGet()) == 0
            && masuP->linkTbl[i] != prevId) {
            linkTbl[linkNum++] = masuP->linkTbl[i];
        }
    }
    return linkNum;
}

static inline int GetLinkAll(s16 masuId, s16 *linkTbl)
{
    int linkNum = 0;
    MASU *masuP = MBMasuGet(masuId);
    int i;

    for (i = 0; i < masuP->linkNum; i++) {
        MASU *masuLinkP = MBMasuGet(masuP->linkTbl[i]);
        if ((masuLinkP->flag & MBBranchMoveFlagGet()) == 0 && (masuLinkP->mAttr & MBBranchFlagGet()) == 0) {
            linkTbl[linkNum++] = masuP->linkTbl[i];
        }
    }
    return linkNum;
}

static inline int GetLinkSrc(s16 masuId, s16 *linkTbl)
{
    int srcNum = 0;
    int j;

    srcNum = MBMasuLinkSrcGet(masuId, linkTbl);
    for (j = 0; j < srcNum; j++) {
        if (!MBBranchCheck(linkTbl[j])) {
            linkTbl[j] = linkTbl[j + 1];
            srcNum--;
            j--;
        }
    }
    return srcNum;
}

static BOOL BranchMain(int playerNo, s16 *masuId, BOOL debugF)
{
    static s16 angleTbl[12] = {
        135, 90, 45,
        180, 0, 0,
        225, 270, 315,
        0, 0, 0,
    };
    float anglePath[MASU_LINK_MAX * 2];
    s16 branchLinkTbl[MASU_LINK_MAX * 2];
    Vec dir;
    Vec dir2D;
    Vec pos;
    Vec pos2D;
    Vec posLink;
    Vec posLink2D;
    int i;
    int j;
    int linkNum;
    int guideNum;
    int choice;
    int choiceTime;
    int choiceAuto;
    int teamF;
    int padNo;
    int branchDir;
    int fixSnap;
    u16 btnA;
    u16 btnDown;
    s16 masuPlayer;
    s16 masuPrev;

    choiceTime = -1;
    masuPlayer = GwPlayer[playerNo].masuId;
    branchLinkTbl[0] = -1;
    masuPrev = GwPlayer[playerNo].masuPrev;
    linkNum = GetLinkNoPrev(masuPlayer, masuPrev, branchLinkTbl);
    if (debugF && linkNum == 0) {
        linkNum = GetLinkAll(masuPlayer, branchLinkTbl);
    }
    guideNum = linkNum;
    if (!debugF && linkNum <= 1) {
        *masuId = branchLinkTbl[0];
        return FALSE;
    }
    choice = 0;
    fixSnap = MBPlayerPosFixSnapGet(playerNo);
    teamF = FALSE;
    if (linkNum > 0) {
        choice = BranchComChoiceGet(playerNo, linkNum, branchLinkTbl, TRUE);
        BranchGuideCreate(playerNo, masuPlayer, branchLinkTbl, linkNum, choice);
        if (linkNum > 1) {
            teamF = TRUE;
        }
        if (teamF) {
            MBPlayerPosFixSnapSet(playerNo, TRUE);
            MBPlayerTeamWalkWait(playerNo);
        }
    }
    if (debugF) {
        linkNum += GetLinkSrc(masuPlayer, &branchLinkTbl[linkNum]);
    }
    MBMasuPosGet(masuPlayer, &pos);
    MB3Dto2D(&pos, &pos2D);
    for (i = 0; i < linkNum; i++) {
        MBMasuPosGet(branchLinkTbl[i], &posLink);
        MB3Dto2D(&posLink, &posLink2D);
        PSVECSubtract(&posLink2D, &pos2D, &dir2D);
        anglePath[i] = fmod(180.0 * (atan2(-dir2D.y, dir2D.x) / M_PI), 360.0);
    }
    MBPausePadConfigEnableSet(FALSE);
    if (!debugF || teamF) {
        MBPlayerMotIdleSet(playerNo);
        HuPrcSleep(10);
    }
    if (teamF) {
        MBTamagoEnableSet(FALSE);
        MBPlayerTeamMoveWait(playerNo);
    }
    padNo = GwPlayer[playerNo].padNo;
    btnA = 0;
    while (TRUE) {
        if (_CheckFlag(0x1000F)) {
            if (choiceTime < 0) {
                i = MBTutorialCall(14);

                if (i < 0) {
                    i = 0;
                }
                choiceAuto = 4;
                if (i & 8) {
                    choiceAuto -= 3;
                }
                if (i & 4) {
                    choiceAuto += 3;
                }
                if (i & 1) {
                    choiceAuto--;
                }
                if (i & 2) {
                    choiceAuto++;
                }
                dir.x = 64.0f * MBCosDeg(angleTbl[choiceAuto]);
                dir.y = 64.0f * MBSinDeg(angleTbl[choiceAuto]);
                choiceTime = 30;
            } else {
                if (--choiceTime == 0) {
                    btnA = 1;
                }
            }
        } else if (GwPlayer[playerNo].comF && !debugF) {
            if (choiceTime < 0) {
                choiceAuto = BranchComChoiceGet(playerNo, linkNum, branchLinkTbl, FALSE);
                dir.x = 64.0 * cos(M_PI * anglePath[choiceAuto] / 180.0);
                dir.y = 64.0 * sin(M_PI * anglePath[choiceAuto] / 180.0);
                btnDown = 0;
                choiceTime = 6;
            } else {
                if (--choiceTime == 0) {
                    btnA = 1;
                }
            }
        } else {
            dir.x = MBPadStkX(playerNo);
            dir.y = MBPadStkY(playerNo);
            btnA = MBPadBtnDown(playerNo) & PAD_BUTTON_A;
            if (debugF) {
                btnA = MBPadBtnA(playerNo);
            }
        }
        if (btnA) {
            *masuId = branchLinkTbl[choice];
            if (teamF) {
                MBAudFXPlay(0x27);
            }
            BranchGuideKill(playerNo);
            break;
        }
        btnDown = MBPadBtnDown(playerNo);
        if (btnDown == 0x800 || btnDown == 0x400) {
            MBAudFXPlay(0x26);
            MBWalkNumDispSet(playerNo, FALSE);
            if (teamF) {
                BranchGuideKill(playerNo);
            }
            MBPlayerMotIdleSet(playerNo);
            MBScrollExec(playerNo, (btnDown == 0x800) ? TRUE : FALSE);
            MBWalkNumDispSet(playerNo, TRUE);
            if (teamF) {
                BranchGuideCreate(playerNo, masuPlayer, branchLinkTbl, guideNum, choice);
            }
            continue;
        }
        if (debugF && MBPadBtnDown(playerNo) == 0x200) {
            BranchGuideKill(playerNo);
            MBPausePadConfigEnableSet(TRUE);
            if (teamF) {
                MBTamagoEnableSet(TRUE);
            }
            return TRUE;
        }
        if (dir.x != 0.0f || dir.y != 0.0f) {
            float angle = (180.0 * (atan2(dir.y, dir.x) / M_PI));
            float bestDiff;

            branchDir = -1;
            bestDiff = 9999.0f;

            for (i = 0; i < linkNum; i++) {
                float angleDiff = fmod(anglePath[i] - angle, 360.0);

                if (angleDiff < -180.0f) {
                    angleDiff += 360.0f;
                } else if (angleDiff > 180.0f) {
                    angleDiff -= 360.0f;
                }
                if (fabs(angleDiff) < bestDiff) {
                    branchDir = i;
                    bestDiff = fabs(angleDiff);
                }
            }
            if (bestDiff < 60.0f) {
                if (choice != branchDir) {
                    if (teamF) {
                        MBAudFXPlay(0x25);
                    }
                    choice = branchDir;
                    BranchGuideChoiceSet(playerNo, choice);
                }
                if (debugF) {
                    *masuId = branchLinkTbl[choice];
                    BranchGuideKill(playerNo);
                    break;
                }
            }
        } else {
            MBPlayerMotIdleSet(playerNo);
        }
        HuPrcVSleep();
    }
    BranchGuideKill(playerNo);
    MBPlayerPosFixSnapSet(playerNo, fixSnap);
    MBPausePadConfigEnableSet(TRUE);
    if (teamF) {
        MBTamagoEnableSet(TRUE);
    }
    return FALSE;
}

BOOL MBBranchEvent(int playerNo, s16 *masuId)
{
    return BranchMain(playerNo, masuId, FALSE);
}

BOOL MBBranchEventDebug(int playerNo, s16 *masuId)
{
    return BranchMain(playerNo, masuId, TRUE);
}

void MBBranchMoveFlagSet(u16 flag)
{
    BranchMoveFlag |= flag;
}

void MBBranchFlagSet(u32 flag)
{
    BranchFlag |= flag;
}

void MBBranchMoveFlagReset(u16 flag)
{
    BranchMoveFlag &= ~flag;
}

void MBBranchFlagReset(u32 flag)
{
    BranchFlag &= ~flag;
}

void MBBranchMoveFlagInit(void)
{
    BranchMoveFlag = MB_BRANCH_MOVE_FLAG_DEFAULT;
}

void MBBranchFlagInit(void)
{
    BranchFlag = 0;
}

u16 MBBranchMoveFlagGet(void)
{
    return BranchMoveFlag;
}

u32 MBBranchFlagGet(void)
{
    return BranchFlag;
}

BOOL MBBranchCheck(s32 masuId)
{
    MASU *masuP = MBMasuGet(masuId);
    u16 moveFlag = BranchMoveFlag;
    u32 flag;

    if ((masuP->flag & moveFlag) != 0) {
        return FALSE;
    }
    flag = BranchFlag;
    if ((masuP->mAttr & flag) != 0) {
        return FALSE;
    }
    return TRUE;
}

static int BranchComChoiceGet(int playerNo, int linkNum, s16 *linkTbl, BOOL flag)
{
    int choice;
    int len;
    int bestLen;
    int i;
    static const s8 chanceTbl[] = { 30, 20, 10, 0 };

    choice = -1;
    bestLen = 9999;

    if (!flag && MBPlayerWorkGet(playerNo)->masuNext != 0) {
        for (i = 0; i < linkNum; i++) {
            int masuNext = MBPlayerWorkGet(playerNo)->masuNext;

            len = MBMasuIdSearch(linkTbl[i], masuNext);
            if (len < bestLen) {
                choice = i;
                bestLen = len;
            }
        }
        return choice;
    }
    if (BranchComChoiceHook != NULL) {
        choice = BranchComChoiceHook(playerNo, linkNum, linkTbl, flag);
    } else {
        for (i = 0; i < linkNum; i++) {
            len = MBMasuTypeSearchEnd(linkTbl[i], 7, TRUE, TRUE);
            if (len < bestLen) {
                choice = i;
                bestLen = len;
            }
        }
        if (choice < 0 || (bestLen > 20 && MBRandMod(100) < chanceTbl[GwPlayer[playerNo].comDif] && !flag)) {
            i = 0;
            while (linkNum > 1) {
                if (MBMasuGet(linkTbl[i])->linkNum != 0 && MBRandMod(1000) < 500) {
                    break;
                }
                i++;
                if (i >= linkNum) {
                    i = 0;
                }
            }
            choice = i;
        }
    }
    return choice;
}

void MBBranchComChoiceHookSet(MBBRANCHCOMHOOK hook)
{
    BranchComChoiceHook = hook;
}

BOOL MBBranchValidLinkNumGet(s32 masuId)
{
    s16 linkTbl[MASU_LINK_MAX];
    int linkNum = GetLinkAll(masuId, linkTbl);

    return linkNum > 1;
}

BOOL MBBranchValidLinkToNumGet(s32 masuId, s32 toId)
{
    s16 linkTbl[MASU_LINK_MAX + 6];
    int linkNum = GetLinkNoPrev(masuId, toId, linkTbl);

    return linkNum > 1;
}
