/* Game message system: timer, minigame notices, pause prompt, practice exit icon, score boxes.
 * Ported from the MP6 decomp (iirg4x/marioparty6, CC0) and corrected against MP7 GP7E01 asm.
 * Authored by Claude Sonnet 5.5 - Effort: Medium
 */
#include <string.h>

#include "game/gamemes.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/main.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/window.h"

#define M_PI 3.141592653589793

#define GMES_MESS_PAUSE_HEADER 0x26000F
#define GMES_MESS_PAUSE_EXIT_PROMPT 0x260009
#define GMES_MG_UNSELECTED 65535

/* Data numbers in the gamemes data directory (0x2E0000) and the minigame HUD directory (0xBA0000). */
#define GMES_ANM_timerBack 0x2E0000
#define GMES_ANM_timerDigit 0x2E0001
#define GMES_ANM_practiceExit 0x2E0002
#define GMES_ANM_number0 0x2E0008
#define GMES_ANM_letterAUpper 0x2E0012
#define GMES_ANM_letterALower 0x2E002C
#define GMES_ANM_fontApos 0x2E0047
#define GMES_ANM_fontDash 0x2E0048
#define GMES_ANM_punctExcl 0x2E0049
#define GMES_ANM_punctHatena 0x2E004A
#define GMES_ANM_scoreBoxMask 0xBA0012
#define GMES_ANM_scoreBoxChar 0xBA0000

#define GMES_SUBMODE_NULL -1
#define GMES_SUBMODE_NONE 0
#define GMES_STR_NONE -1

typedef struct GMesEntry_s {
    GMESCREATE create; /* Initializes one message slot from its arguments. */
    GMESEXEC exec; /* Updates and draws the message once per frame. */
    HuVec2f pos; /* Default screen position in pixels. */
    HuVec2f scale; /* Default horizontal and vertical display scale. */
    int timeMax; /* Default lifetime. */
} GMES_ENTRY;

extern double sin(double x);
extern double cos(double x);
extern inline double fabs(double x)
{
    return __fabs(x);
}
extern s16 Hu3DPauseF;
s16 HuSysVWaitGet(s16 vWait);

GAMEMES GMesData[GMES_MAX];
/* Unused; the original .sbss keeps 4 bytes here. */
static s32 GMesPad;
s16 GMesTime;
u8 GMesCloseF;
u8 GMesDebugF;
unsigned int GMesVWait;
static ANIMDATA *ScoreBoxMaskAnim;
static ANIMDATA *ScoreBoxAnim;
static BOOL pauseWaitF;
static BOOL pauseCancelF;
static BOOL pauseEnableF;
static HUPROCESS *pauseProc;
int GMesLanguageNo;

OMOVL GMesOvlPrev = -1;

static char PunctTbl[] = "!?.";

static GMES_ENTRY GMesTbl[] = {
    { NULL, NULL, { 292, 240 }, { 1, 1 }, 60 },
    { GMesTimerInit, GMesTimerExec, { 292, 64 }, { 1, 1 }, 60 },
    { GMesMg4PInit, GMesMg4PExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMg2Vs2Init, GMesMg2Vs2Exec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgWinInit, GMesMgWinExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMg1Vs3Init, GMesMg1Vs3Exec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgBattleInit, GMesMgBattleExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMg4PInit, GMesMg4PExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgKoopaInit, GMesMgKoopaExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgRareInit, GMesMgRareExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgKettouInit, GMesMgKettouExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgDonkeyInit, GMesMgDonkeyExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgSdInit, GMesMgSdExec, { 292, 240 }, { 1, 1 }, 180 },
    { GMesMgDrawInit, GMesMgDrawExec, { 292, 240 }, { 1, 1 }, 60 },
    { GMesMgRecordInit, GMesMgRecordExec, { 292, 240 }, { 1, 1 }, 180 },
    { NULL, NULL, { 292, 240 }, { 1, 1 }, 60 },
};

static s16 StartMesTbl[] = {
    GMES_MES_MG_4P, GMES_MES_MG_1VS3, GMES_MES_MG_2VS2, GMES_MES_MG_BATTLE, GMES_MES_MG_KUPA,
    GMES_MES_MG_LAST, GMES_MES_MG_KETTOU, GMES_MES_MG_DONKEY, GMES_MES_MG_SD, GMES_MES_MG_SD
};

static char AsciiTbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
static char KanaTbl[] =
    "\xB1\xB2\xB3\xB4\xB5\xB6\xB7\xB8\xB9\xBA\xBB\xBC\xBD\xBE\xBF\xC0\xC1\xC2\xC3\xC4\xC5\xC6\xC7"
    "\xC8\xC9\xCA\xCB\xCC\xCD\xCE\xCF\xD0\xD1\xD2\xD3\xD4\xD5\xD6\xD7\xD8\xD9\xDA\xDB\xDC\xA6\xDD"
    "\xA7\xA8\xA9\xAA\xAB\xAC\xAD\xAE\xAF\xB6\xB7\xB8\xB9\xBA\xBB\xBC\xBD\xBE\xBF\xC0\xC1\xC2\xC3"
    "\xC4\xCA\xCB\xCC\xCD\xCE\xCA\xCB\xCC\xCD\xCE\xB0";
static char NumberTbl[] = "0123456789";
static int *FontBufs[5] = {};

static void CreateFontBuf(void);

/* Called during game startup to reset message slots and load message resources. */
void GMesInit(void)
{
    GAMEMES *mes = &GMesData[0];
    int i;
    for (i = GMES_MAX; i; i--, mes++) {
        mes->mesNo = GMES_MES_NULL;
        mes->buf = NULL;
    }
    GMesCloseF = FALSE;
    GMesDebugF = FALSE;
    GMesTime = 30;
    HuAR_DVDtoARAM(0x2E0000);
    HuAR_DVDtoARAM(0xBA0000);
    while (HuARDMACheck())
        ;
    CreateFontBuf();
    GMesOvlPrev = -1;
    GMesLanguageNo = GWLanguageGet();
    MgScoreBoxInit();
}

void *GMesDataRead(unsigned int dataNum)
{
    return HuAR_ARAMtoMRAMFileRead(dataNum, 0x10000000, 2);
}

/* Called by the main game loop to update active messages and their shared timeout. */
void GMesExec(void)
{
    GAMEMES *mes;
    GMES_ENTRY *entry;
    int i;
    u8 stat;
    int slot;
    BOOL keep;
    GMesVWait = HuSysVWaitGet(GMesVWait);
    if (!Hu3DPauseF) {
        keep = FALSE;
        stat = GMES_STAT_NONE;
        mes = &GMesData[0];
        for (slot = 0; slot < GMES_MAX; slot++, mes++) {
            if (mes->stat == GMES_STAT_NONE) {
                continue;
            }
            if (mes->exec) {
                keep = mes->exec(mes);
            } else {
                entry = &GMesTbl[mes->mesNo];
                if (mes->mesNo != GMES_MES_NULL && NULL != entry->exec) {
                    keep = entry->exec(mes);
                }
            }
            if (keep == FALSE) {
                mes->stat = GMES_STAT_NONE;
                if (!GMesDebugF) {
                    for (i = 0; i < GMES_MAX; i++) {
                        if (GMesData[i].stat != GMES_STAT_NONE) {
                            break;
                        }
                    }
                }
                if (!mes->buf) {
                    HuMemDirectFree(mes->buf);
                    mes->buf = NULL;
                }
            }
            stat |= mes->stat;
        }
        if (stat == GMES_STAT_NONE || (stat & GMES_STAT_TIMEEND)) {
            if (GMesTime > 0) {
                GMesTime -= GMesVWait;
            }
        }
    }
}

/* Reserves a free message slot and invokes the selected type's setup callback. */
static GMESID CreateGMes(s16 mesNo, va_list args)
{
    GAMEMES *mes = &GMesData[0];
    GMES_ENTRY *entry = &GMesTbl[(u8)mesNo];
    int i;
    int id;

    for (id = 0; id < GMES_MAX; id++, mes++) {
        if (mes->stat == GMES_STAT_NONE) {
            break;
        }
    }
    if (id >= GMES_MAX) {
        return GMES_ID_NONE;
    }
    mes->stat |= GMES_STAT_EXIST;
    if (mes->buf) {
        HuMemDirectFree(mes->buf);
    }
    mes->buf = NULL;
    mes->mesNo = mesNo;
    mes->time = 0;
    mes->pos.x = entry->pos.x;
    mes->pos.y = entry->pos.y;
    mes->scale.x = entry->scale.x;
    mes->scale.y = entry->scale.y;
    mes->unk18 = 0;
    mes->color.g = 255;
    mes->timeMax = entry->timeMax;
    mes->timerVal = mes->subMode = mes->work = mes->charNum = 0;
    mes->angle = mes->winScale = 0;
    mes->dispMode = mes->dispValue = 0;
    for (i = 0; i < GMES_SPRMAX; i++) {
        mes->sprId[i] = mes->grpId[i] = HUSPR_NONE;
    }
    if (NULL != entry->create) {
        i = entry->create(mes, args);
        if (i == FALSE) {
            mes->stat = GMES_STAT_NONE;
            return GMES_ID_NONE;
        }
    }
    GMesTime = 30;
    return id;
}

/* Called by game, board, and minigame sequences to create a message or timer. */
GMESID GMesCreate(s16 mesNo, ...)
{
    GMESID id;
    va_list args;
    __builtin_va_info(&args);
    GMesLanguageNo = GWLanguageGet();
    if (mesNo == GMES_MES_MG) {
        if (GwSystem.mgNo == GMES_MG_UNSELECTED) {
            mesNo = GMES_MES_MG_4P;
        } else {
            mesNo = StartMesTbl[MgDataTbl[GwSystem.mgNo].type];
        }
    }
    id = CreateGMes(mesNo, args);
    va_end(args);
    return id;
}

/* Returns the message slot for a valid ID. */
GAMEMES *GMesGet(GMESID id)
{
    if (id >= 0 && id < GMES_MAX) {
        return &GMesData[id];
    }
    return NULL;
}

/* Returns one slot's status, or the combined status when passed a negative ID. */
u8 GMesStatGet(GMESID id)
{
    GAMEMES *mes;
    u8 stat;
    stat = GMES_STAT_NONE;
    if (id < 0) {
        int i;
        mes = &GMesData[0];
        for (i = GMES_MAX; i; i--, mes++) {
            stat |= mes->stat;
        }
    } else {
        if (id < GMES_MAX) {
            stat = GMesData[id].stat;
        }
    }
    return stat;
}

void GMesPosSet(GMESID id, float posX, float posY)
{
    if (id < 0) {
        return;
    }
    if (id >= GMES_MAX) {
        return;
    }
    GMesData[id].pos.x = posX;
    GMesData[id].pos.y = posY;
}

void GMesDispSet(GMESID id, s16 mode, s16 value)
{
    if (id < 0) {
        return;
    }
    if (id >= GMES_MAX) {
        return;
    }
    GMesData[id].dispMode = mode;
    GMesData[id].dispValue = value;
}

void GMesKill(GMESID id)
{
    if (id < 0) {
        return;
    }
    if (id >= GMES_MAX) {
        return;
    }
    if (GMesData[id].stat == GMES_STAT_NONE) {
        return;
    }
    GMesData[id].stat = GMES_STAT_KILL;
}

/* Runs one final message update while shutting down the message system. */
void GMesClose(void)
{
    GMesCloseF = TRUE;
    GMesExec();
    GMesCloseF = FALSE;
    GMesStub();
    GMesDebugF = FALSE;
}

BOOL GMesKillCheck(void)
{
    u8 stat = GMesStatGet(GMES_ID_NONE);
    if (stat == GMES_STAT_NONE || (stat & (GMES_STAT_TIMEEND | GMES_STAT_KILL))) {
        if (GMesTime <= 0 || (stat & GMES_STAT_KILL)) {
            return TRUE;
        }
    }
    return FALSE;
}

void GMesStub(void)
{
}

/* Releases all sprite groups and individual sprites owned by a message slot. */
void GMesSprKill(GAMEMES *mes)
{
    int i;
    for (i = 0; i < GMES_SPRMAX; i++) {
        if (mes->grpId[i] >= 0) {
            HuSprGrpKill(mes->grpId[i]);
        }
        if (mes->sprId[i] >= 0) {
            HuSprKill(mes->sprId[i]);
        }
    }
}

#define TIMER_SUBMODE_OFF 1
#define TIMER_SUBMODE_SHOW 2
#define TIMER_SUBMODE_DIGITUP 3

/* GMesTbl setup callback: creates the two-digit timer and its background sprite. */
BOOL GMesTimerInit(GAMEMES *mes, va_list args)
{
    HUSPR_GROUPID grp;
    ANIMDATA *anim;
    HUSPRID spr;

    int time, x, y;
    s16 i;
    time = va_arg(args, int);
    x = va_arg(args, int);
    y = va_arg(args, int);
    if (time <= 0 && time > 99) {
        time = 99;
    }
    mes->timerVal = time;
    if (x >= 0) {
        mes->pos.x = x;
    }
    if (y >= 0) {
        mes->pos.y = y;
    }
    mes->work = 0;
    mes->subMode = TIMER_SUBMODE_SHOW;
    mes->angle = 0;
    grp = HuSprGrpCreate(3);
    mes->grpId[0] = grp;
    HuSprGrpScaleSet(grp, mes->scale.x, mes->scale.y);
    anim = HuSprAnimRead(GMesDataRead(GMES_ANM_timerDigit));
    x = 11;
    for (i = 0; i < 2; x -= 22, i++) {
        spr = HuSprCreate(anim, 5, 0);
        HuSprGrpMemberSet(grp, i, spr);
        HuSprSpeedSet(grp, i, 0);
        HuSprPosSet(grp, i, x, 1);
        HuSprColorSet(grp, i, 112, 233, 255);
    }
    anim = HuSprAnimRead(GMesDataRead(GMES_ANM_timerBack));
    spr = HuSprCreate(anim, 7, 0);
    HuSprGrpMemberSet(grp, 2, spr);
    HuSprPosSet(grp, 2, 0, 0);
    HuSprTPLvlSet(grp, 2, 1.0f);
    HuSprGrpPosSet(grp, -100, -100);
    return TRUE;
}

/* GMesTbl update callback: applies timer commands, animates digits, and expires the timer. */
BOOL GMesTimerExec(GAMEMES *mes)
{
    HUSPR_GROUPID grp = mes->grpId[0];
    s16 i;
    u8 digits[2];
    float scale, tpLvl;
    if (mes->dispMode != 0 && mes->subMode != GMES_SUBMODE_NULL) {
        switch (mes->dispMode) {
            case GMES_DISP_SET:
                switch (mes->dispValue) {
                    case -1:
                        mes->stat |= GMES_STAT_TIMEEND;
                        mes->subMode = GMES_SUBMODE_NULL;
                        mes->angle = 0;
                        break;

                    case 0:
                        mes->subMode = TIMER_SUBMODE_SHOW;
                        mes->angle = 0;
                        break;

                    case 1:
                        mes->subMode = TIMER_SUBMODE_DIGITUP;
                        mes->angle = 0;
                        break;
                }
                mes->dispMode = GMES_DISP_NONE;
                break;

            case GMES_DISP_UPDATE:
                if (mes->dispValue < 0 && !(mes->stat & GMES_STAT_TIMEEND)) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    mes->subMode = GMES_SUBMODE_NULL;
                    mes->angle = 0;
                } else {
                    if (mes->dispValue > 99) {
                        mes->timerVal = 99;
                    } else {
                        if (mes->timerVal != mes->dispValue) {
                            mes->timerVal = mes->dispValue;
                            if (mes->dispValue <= 5) {
                                HuAudFXPlay(0);
                                mes->subMode = TIMER_SUBMODE_DIGITUP;
                                mes->angle = 0;
                                HuSprColorSet(grp, 0, 255, 112, 160);
                                HuSprColorSet(grp, 1, 255, 112, 160);
                            } else {
                                HuSprColorSet(grp, 0, 112, 233, 255);
                                HuSprColorSet(grp, 1, 112, 233, 255);
                            }
                        }
                    }
                }
                mes->dispMode = GMES_DISP_NONE;
                break;

            case GMES_DISP_HIDE:
                for (i = 0; i < 2; i++) {
                    HuSprDispOn(grp, i);
                }
                mes->subMode = TIMER_SUBMODE_DIGITUP;
                mes->dispMode = GMES_DISP_NONE;
                break;

            default:
                mes->dispMode = GMES_DISP_NONE;
                break;
        }
    }
    if (mes->subMode == TIMER_SUBMODE_OFF) {
        return TRUE;
    }
    if (mes->timerVal > 99) {
        digits[0] = digits[1] = 9;
    } else {
        int tens = mes->timerVal / 10;
        digits[1] = tens;
        digits[0] = mes->timerVal - (tens * 10);
    }
    HuSprGrpPosSet(grp, mes->pos.x, mes->pos.y);
    HuSprGrpScaleSet(grp, mes->scale.x, mes->scale.y);
    for (i = 0; i < 2; i++) {
        HuSprBankSet(grp, i, digits[i]);
    }
    if (mes->subMode != GMES_SUBMODE_NONE) {
        switch (mes->subMode) {
            case TIMER_SUBMODE_SHOW: {
                float scaleX, scaleY;
                scale = fabs(((5 * sin(M_PI * mes->angle / 180.0)) + 1) - (sin(M_PI * 130 / 180.0) * 5));
                scaleX = mes->scale.x * scale;
                scaleY = mes->scale.y * scale;
                mes->angle += 5.0f * GMesVWait;
                if (mes->angle > 130) {
                    mes->subMode = GMES_SUBMODE_NONE;
                } else {
                    HuSprGrpScaleSet(grp, scaleX, scaleY);
                }
            } break;

            case TIMER_SUBMODE_DIGITUP:
                scale = 1 + sin(M_PI * mes->angle / 180.0);
                tpLvl = 1 - (0.5 * sin(M_PI * mes->angle / 180.0));
                mes->angle += 18.0f * GMesVWait;
                if (mes->angle > 180) {
                    mes->subMode = GMES_SUBMODE_NONE;
                    scale = 1;
                    tpLvl = 1;
                }
                for (i = 0; i < 2; i++) {
                    HuSprScaleSet(grp, i, scale, scale);
                    HuSprTPLvlSet(grp, i, tpLvl);
                }
                break;

            case GMES_SUBMODE_NULL:
                HuSprGrpScaleSet(grp, mes->scale.x, mes->scale.y);
                for (i = 0; i < 2; i++) {
                    HuSprScaleSet(grp, i, 1, 1);
                    HuSprTPLvlSet(grp, i, 1);
                }
                mes->angle++;
                if (mes->angle < 60) {
                    break;
                }
                tpLvl = 1.0 - ((mes->angle - 60) / 20);
                if (tpLvl <= 0) {
                    tpLvl = 0;
                    mes->subMode = GMES_SUBMODE_NONE;
                    mes->stat |= GMES_STAT_KILL;
                }
                for (i = 0; i < 3; i++) {
                    HuSprTPLvlSet(grp, i, tpLvl);
                }
                break;
        }
    }
    if (GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        return FALSE;
    }
    return TRUE;
}

#undef TIMER_SUBMODE_OFF
#undef TIMER_SUBMODE_SHOW
#undef TIMER_SUBMODE_DIGITUP

/* Called by GMesInit to allocate and clear lookup buffers for message fonts. */
static void CreateFontBuf(void)
{
    if (!FontBufs[0]) {
        FontBufs[0] = HuMemDirectMalloc(HEAP_SYSTEM, strlen(AsciiTbl) * sizeof(int));
        memset(FontBufs[0], 0, strlen(AsciiTbl) * sizeof(int));
    }
    if (!FontBufs[1]) {
        FontBufs[1] = HuMemDirectMalloc(HEAP_SYSTEM, strlen(KanaTbl) * sizeof(int));
        memset(FontBufs[1], 0, strlen(KanaTbl) * sizeof(int));
    }
    if (!FontBufs[2]) {
        FontBufs[2] = HuMemDirectMalloc(HEAP_SYSTEM, strlen(KanaTbl) * sizeof(int));
        memset(FontBufs[2], 0, strlen(KanaTbl) * sizeof(int));
    }
    if (!FontBufs[3]) {
        FontBufs[3] = HuMemDirectMalloc(HEAP_SYSTEM, strlen(NumberTbl) * sizeof(int));
        memset(FontBufs[3], 0, strlen(NumberTbl) * sizeof(int));
    }
    if (!FontBufs[4]) {
        FontBufs[4] = HuMemDirectMalloc(HEAP_SYSTEM, strlen(PunctTbl) * sizeof(int));
        memset(FontBufs[4], 0, strlen(PunctTbl) * sizeof(int));
    }
}

static ANIMDATA *CreateFontChar(char *ch, s16 flag);

#define STR_CHAR_MAX 100

/* Builds a centered sprite group for a message's supported single-byte text. */
int GMesStrCreate(GAMEMES *mes, char *str, s16 flag)
{
    s16 charNum;
    s16 x;
    s16 i;
    s16 slot;
    char *ch;
    ANIMDATA **anims;
    s16 *xPos;
    s16 spaceNum;
    HUSPR_GROUPID grp;

    for (slot = 0; slot < GMES_SPRMAX; slot++) {
        if (mes->grpId[slot] == HUSPR_GROUP_NONE) {
            break;
        }
    }
    if (slot == GMES_SPRMAX) {
        return GMES_STR_NONE;
    }
    anims = HuMemDirectMalloc(HEAP_SYSTEM, STR_CHAR_MAX * sizeof(ANIMDATA *));
    xPos = HuMemDirectMalloc(HEAP_SYSTEM, STR_CHAR_MAX * sizeof(s16));

    for (ch = str, x = 0, charNum = spaceNum = 0; *ch; ch++) {
        if (*ch == ' ') {
            x += 56;
            spaceNum++;
        } else {
            anims[charNum] = CreateFontChar(ch, flag);
            if (anims[charNum]) {
                xPos[charNum] = x;
                x += 56;
                charNum++;
            }
        }
    }
    grp = HuSprGrpCreate(charNum + spaceNum);
    mes->grpId[slot] = grp;
    x = (x / 2) - 28;
    for (i = 0; i < charNum; i++) {
        HUSPRID spr = HuSprCreate(anims[i], 5, 0);
        HuSprGrpMemberSet(grp, i, spr);
        HuSprPosSet(grp, i, xPos[i] - x, 0);
    }
    mes->charNum = charNum;
    HuMemDirectFree(anims);
    HuMemDirectFree(xPos);
    return slot;
}

/* Used by minigame message updates to duplicate an existing text sprite group. */
int GMesStrCopy(GAMEMES *mes, s16 id)
{
    s16 slot;
    for (slot = 0; slot < GMES_SPRMAX; slot++) {
        if (mes->grpId[slot] == HUSPR_GROUP_NONE) {
            break;
        }
    }
    if (slot == GMES_SPRMAX) {
        return GMES_STR_NONE;
    }
    mes->grpId[slot] = HuSprGrpCopy(mes->grpId[id]);
    return slot;
}

/* Resolves one supported character byte to its animation; bytes 222 and 223 are skipped. */
static ANIMDATA *CreateFontChar(char *ch, s16 flag)
{
    char *tbl;
    s16 idx;
    unsigned int dataNum;
    char code;
    code = *ch;
    if (code == 222 || code == 223) {
        return NULL;
    }
    for (idx = 0, tbl = AsciiTbl; *tbl; idx++, tbl++) {
        if (*tbl == code) {
            dataNum = GMES_ANM_letterAUpper + idx;
            return HuSprAnimRead(GMesDataRead(dataNum));
        }
    }
    for (idx = 0, tbl = NumberTbl; *tbl; idx++, tbl++) {
        if (*tbl == code) {
            dataNum = GMES_ANM_number0 + idx;
            return HuSprAnimRead(GMesDataRead(dataNum));
        }
    }
    for (idx = 0, tbl = PunctTbl; *tbl; idx++, tbl++) {
        if (*tbl == code) {
            dataNum = GMES_ANM_punctExcl + idx;
            return HuSprAnimRead(GMesDataRead(dataNum));
        }
    }
    return NULL;
}

static void PauseExec(void);

/* Called by the system pause handler to create the minigame pause prompt process. */
void GMesPauseCreate(void)
{
    GMesPauseEnable(FALSE);
    HuWinInit(1);
    pauseProc = HuPrcCreate(PauseExec, 100, 4096, 0);
    HuPrcSetStat(pauseProc, 0x4 | 0x8);
    pauseEnableF = TRUE;
    pauseCancelF = FALSE;
    pauseWaitF = FALSE;
}

static void PauseExec(void)
{
    GAMEMES mes;
    s16 charNo[4][4];
    s16 charNum[4];
    HUWINID winId[3] = { HUWIN_NONE, HUWIN_NONE, HUWIN_NONE };

    s16 i;
    u32 *instMes;
    s16 j;
    s16 insertMesNo;
    s16 mgNo;
    float time;

    HuAudFXPlay(42);
    for (i = 0; i < GMES_SPRMAX; i++) {
        mes.sprId[i] = mes.grpId[i] = HUSPR_NONE;
    }
    GMesStrWinCreate(&mes, GMES_MESS_PAUSE_HEADER);
    for (i = 0; i < mes.charNum; i++) {
        HuSprPriSet(mes.grpId[0], i, 0);
    }
    mgNo = MgNoGet(omcurovl);
    if (MgDataTbl[mgNo].type == MG_TYPE_678) {
        for (i = 0; i < 4; i++) {
            charNum[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].grp >= 0 && GwPlayerConf[i].grp <= 3 && GwPlayerConf[i].charNo >= 0
                && GwPlayerConf[i].charNo <= 11) {
                j = i / 4;
                charNo[j][charNum[j]] = GwPlayerConf[i].charNo;
                charNum[j]++;
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            charNum[i] = 0;
        }
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].grp >= 0 && GwPlayerConf[i].grp <= 3 && GwPlayerConf[i].charNo >= 0
                && GwPlayerConf[i].charNo <= 11) {
                charNo[GwPlayerConf[i].grp][charNum[GwPlayerConf[i].grp]] = GwPlayerConf[i].charNo;
                charNum[GwPlayerConf[i].grp]++;
            }
        }
    }
    if (_CheckFlag(0x30002)) {
        instMes = MgDataTbl[mgNo].instMes[MG_INST_TYPE_DECATHLON];
    } else {
        s16 night = GwMgNightF;
        if (night == 0) {
            instMes = MgDataTbl[mgNo].instMes[MG_INST_TYPE_DAY];
        } else {
            instMes = MgDataTbl[mgNo].instMes[MG_INST_TYPE_NIGHT];
        }
    }
    if (!instMes[1] && !instMes[2]) {
        for (i = 1; i <= 20; i++) {
            time = sin(M_PI * (i * (90.0f / 20.0f)) / 180.0);
            HuSprGrpPosSet(mes.grpId[0], 288, (290 * time) - 50);
            HuPrcVSleep();
        }
    } else {
        if (MgPauseExitF && !_CheckFlag(0x10010)) {
            winId[2] = HuWinExCreateFrame(-10000, 400, 412, 42, -1, 0);
            HuWinPriSet(winId[2], 5);
            HuWinDispOn(winId[2]);
            HuWinMesSpeedSet(winId[2], 0);
            HuWinAttrSet(winId[2], 0x800);
            HuWinMesSet(winId[2], GMES_MESS_PAUSE_EXIT_PROMPT);
        }
        if (instMes[2]) {
            winId[0] = HuWinExCreateFrame(-10000, 140, 412, 120, -1, 0);
            HuWinPriSet(winId[0], 5);
            HuWinDispOn(winId[0]);
            HuWinMesSpeedSet(winId[0], 0);
            HuWinMesSet(winId[0], instMes[1]);
            winId[1] = HuWinExCreateFrame(-10000, 276, 412, 120, -1, 0);
            HuWinPriSet(winId[1], 5);
            HuWinDispOn(winId[1]);
            HuWinMesSpeedSet(winId[1], 0);
            HuWinMesSet(winId[1], instMes[2]);
            for (i = insertMesNo = 0; i < 4; i++) {
                for (j = 0; j < charNum[i]; j++) {
                    HuWinInsertMesSet(winId[0], charNo[i][j] + 0x10000, (int)insertMesNo);
                    HuWinInsertMesSet(winId[1], charNo[i][j] + 0x10000, (int)insertMesNo);
                    insertMesNo++;
                }
            }
            for (i = 1; i <= 20; i++) {
                time = sin(M_PI * (i * (90.0f / 20.0f)) / 180.0);
                HuSprGrpPosSet(mes.grpId[0], 288, (150 * time) - 50);
                HuWinPosSet(winId[0], (482 * time) - 400, 140);
                HuWinPosSet(winId[1], (-318 * time) + 400, 272);
                if (winId[2] != HUWIN_NONE) {
                    HuWinPosSet(winId[2], 82, (100 * (1.0 - time)) + 404);
                }
                HuPrcVSleep();
            }
        } else {
            winId[0] = HuWinExCreateFrame(-10000, 170, 412, 120, -1, 0);
            HuWinPriSet(winId[0], 5);
            HuWinDispOn(winId[0]);
            HuWinMesSpeedSet(winId[0], 0);
            HuWinMesSet(winId[0], instMes[1]);
            for (i = 1; i <= 20; i++) {
                time = sin(M_PI * (i * (90.0f / 20.0f)) / 180.0);
                HuSprGrpPosSet(mes.grpId[0], 288, (150 * time) - 50);
                HuWinPosSet(winId[0], (482 * time) - 400, 170);
                if (winId[2] != HUWIN_NONE) {
                    HuWinPosSet(winId[2], (-318 * time) + 400, 404);
                }
                HuPrcVSleep();
            }
        }
    }
    GMesPauseEnable(TRUE);
    pauseWaitF = TRUE;
    while (!pauseCancelF) {
        HuPrcVSleep();
    }
    pauseWaitF = FALSE;
    if (winId[0] == HUWIN_NONE && winId[1] == HUWIN_NONE) {
        for (i = 1; i <= 10; i++) {
            time = cos(M_PI * (i * (90.0f / 10.0f)) / 180.0);
            HuSprGrpPosSet(mes.grpId[0], 288, (290 * time) - 50);
            HuPrcVSleep();
        }
    } else if (winId[1] != HUWIN_NONE) {
        for (i = 1; i <= 10; i++) {
            time = cos(M_PI * (i * (90.0f / 10.0f)) / 180.0);
            HuSprGrpPosSet(mes.grpId[0], 288, (150 * time) - 50);
            HuWinPosSet(winId[0], (482 * time) - 400, 140);
            HuWinPosSet(winId[1], (-318 * time) + 400, 272);
            if (winId[2] != HUWIN_NONE) {
                HuWinPosSet(winId[2], 82, (100 * (1.0 - time)) + 404);
            }
            HuPrcVSleep();
        }
    } else {
        for (i = 1; i <= 10; i++) {
            time = cos(M_PI * (i * (90.0f / 10.0f)) / 180.0);
            HuSprGrpPosSet(mes.grpId[0], 288, (150 * time) - 50);
            HuWinPosSet(winId[0], (482 * time) - 400, 170);
            if (winId[2] != HUWIN_NONE) {
                HuWinPosSet(winId[2], (-318 * time) + 400, 404);
            }
            HuPrcVSleep();
        }
    }
    omSysPauseCtrl(FALSE);
    if (winId[0] != HUWIN_NONE) {
        HuWinKill(winId[0]);
    }
    if (winId[1] != HUWIN_NONE) {
        HuWinKill(winId[1]);
    }
    if (winId[2] != HUWIN_NONE) {
        HuWinKill(winId[2]);
    }
    HuSprGrpKill(mes.grpId[0]);
    pauseProc = NULL;
    pauseEnableF = FALSE;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void GMesPauseCancel(void)
{
    pauseCancelF = TRUE;
}

/* Enables or blocks the system pause controls unless the current mode disables pausing. */
void GMesPauseEnable(BOOL enable)
{
    if (_CheckFlag(0x1000C) || _CheckFlag(0x30006)) {
        return;
    }
    omSysPauseEnable(enable);
}

#define PRACTICE_POS_NUM 5

typedef struct Practice_s {
    s16 ovl;
    s16 posNo;
} PRACTICE;

static PRACTICE PracticeTbl[] = {
    7, 1, 8, 1, 9, 1, 10, 1, 11, 1, 12, 1,
    13, 1, 14, 1, 15, 1, 16, 1, 17, 1, 18, 1,
    19, 1, 20, 1, 21, 1, 22, 1, 23, 1, 24, 1,
    25, 1, 26, 1, 27, 1, 28, 1, 29, 1, 30, 1,
    31, 1, 32, 1, 33, 1, 34, 1, 35, 1, 36, 1,
    37, 1, 38, 1, 39, 1, 40, 1, 41, 1, 42, 1,
    43, 1, 44, 1, 45, 1, 46, 1, 47, 1, 48, 1,
    49, 1, 50, 1, 51, 1, 52, 1, 53, 1, 54, 1,
    55, 0, 56, 1, 57, 1, 58, 1, 59, 1, 60, 1,
    61, 1, 62, 1, 63, 1, 64, 1, 65, 1, 66, 1,
    67, 1, 68, 1, 69, 1, 70, 1, 71, 1, 72, 1,
    73, 1, 74, 1, 75, 1, 76, 1, 77, 1, 78, 1,
    79, 1, 80, 1, 81, 1, 82, 1, 83, 1, 84, 1,
    85, 1, 86, 1, 87, 1, 88, 1, 89, 1, 90, 1,
    91, 1, 93, 1, 94, 1, 95, 1, 96, 1, -1, 0,
};

static void PracticeExec(void);

/* Called when a practice minigame overlay loads to start its exit-icon child process. */
void GMesPracticeCreate(void)
{
    HUPROCESS *parent = HuPrcCurrentGet();
    s16 i;
    if (!_CheckFlag(0x10010)) {
        return;
    }
    wipeFadeInF = FALSE;
    for (i = 0; PracticeTbl[i].ovl != -1; i++) {
        if (omcurovl == PracticeTbl[i].ovl) {
            break;
        }
    }
    if (PracticeTbl[i].ovl != -1) {
        HuPrcSetStat(HuPrcChildCreate(PracticeExec, 10, 8192, 0, parent), 0x4 | 0x8);
    }
}

/* Shows the practice exit icon and watches for the practice mode's human-player Z-button exit input. */
static void PracticeExec(void)
{
    float angle;
    s16 id;
    HUSPR_GROUPID grp;
    MGDATA *mg;
    BOOL exitF;
    PRACTICE *entry;
    HUSPRID spr;
    ANIMDATA *anim;

    static float posTbl[PRACTICE_POS_NUM] = { 53, 424, 240, 384, 102 };

    angle = 0;
    for (id = 0; PracticeTbl[id].ovl != -1; id++) {
        if (omcurovl == PracticeTbl[id].ovl) {
            break;
        }
    }
    entry = &PracticeTbl[id];
    id = MgNoGet(omcurovl);
    if (id != -1) {
        mg = &MgDataTbl[id];
    } else {
        mg = &MgDataTbl[0];
    }
    grp = HuSprGrpCreate(1);
    HuSprGrpPosSet(grp, 0, 0);
    anim = HuSprAnimRead(GMesDataRead(GMES_ANM_practiceExit));
    spr = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprPosSet(grp, 0, 288, posTbl[entry->posNo]);
    do {
        if (!wipeFadeInF || (u8)WipeStatGet() || omPauseChk()) {
            HuSprAttrSet(grp, 0, 4);
            HuPrcVSleep();
            continue;
        }
        HuSprAttrReset(grp, 0, 4);
        exitF = FALSE;
        switch (mg->type) {
            case MG_TYPE_4P:
            case MG_TYPE_1VS3:
            case MG_TYPE_2VS2:
            case MG_TYPE_BATTLE:
            case MG_TYPE_KUPA:
            case MG_TYPE_LAST:
            case MG_TYPE_DONKEY:
            case MG_TYPE_678:
                for (id = 0; id < 4; id++) {
                    if ((HuPadBtnDown[GwPlayerConf[id].padNo] & 0x10) && GwPlayerConf[id].iscom == 0) {
                        break;
                    }
                }
                if (id != 4) {
                    exitF = TRUE;
                }
                break;

            case MG_TYPE_KETTOU:
                for (id = 0; id < 4; id++) {
                    if ((HuPadBtnDown[GwPlayerConf[id].padNo] & 0x10) && GwPlayerConf[id].iscom == 0
                        && GwPlayerConf[id].grp < 2) {
                        break;
                    }
                }
                if (id != 4) {
                    exitF = TRUE;
                }
                break;

            default:
                break;
        }
        if (exitF) {
            break;
        }
        HuSprTPLvlSet(grp, 0, fabs(sin(M_PI * angle / 180.0)));
        angle += 2;
        HuPrcVSleep();
    } while (1);
    HuSprAttrSet(grp, 0, 4);
    omSysExitReq = TRUE;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void GMesEnd(void)
{
}

/* Called by the minigame exit-check object to leave after Z during a pause prompt. */
void GMesExitCheck(OMOBJ *obj)
{
    MgExitReq = FALSE;
    if (obj->work[0] == 0) {
        if (MgNoGet(omcurovl) == -1) {
            omDelObjEx(HuPrcCurrentGet(), obj);
            return;
        } else {
            obj->work[0]++;
        }
    }
    if (!omPauseChk() || _CheckFlag(0x10010) || !pauseWaitF) {
        return;
    }
    if (HuPadBtnDown[omDBGSysKeyObj->work[1]] & 0x10) {
        HuAudFXPlay(40);
        GMesPauseCancel();
        omSysPauseCtrl(FALSE);
        omSysExitReq = TRUE;
        MgExitReq = TRUE;
        omDelObjEx(HuPrcCurrentGet(), obj);
    }
}

static void ScoreBoxBGMake(ANIMDATA *anim, s16 charNum, s16 flag);


#define BGIDX(col, row) (((col) & 7) + (((col) >> 3) << 5) + ((row) >> 2) * (blockW * 4) + ((row) & 3) * 8)

/* ScoreBoxCreate calls this to build the indirect tile map for a panel's background. */
static void ScoreBoxBGMake(ANIMDATA *anim, s16 charNum, s16 flag)
{
    s16 row, col;
    u8 *data;
    s16 blockW;
    s16 w;
    s16 blockH;
    s16 h;

    w = anim->bmp->sizeX;
    h = anim->bmp->sizeY;
    blockW = (w + 7) & 0xF8;
    blockH = (h + 3) & 0xFC;
    data = anim->bmp->data = HuMemDirectMallocNum(HEAP_SYSTEM, blockW * blockH, 0x10000000);
    for (row = 0; row < h; row++) {
        if (row == 0) {
            for (col = 0; col < w; col++) {
                if (col == 0) {
                    data[BGIDX(col, row)] = flag * 32;
                } else if (col == 1) {
                    data[BGIDX(col, row)] = flag * 32 + 16;
                } else if (col == w - 1) {
                    data[BGIDX(col, row)] = 0x40;
                } else {
                    data[BGIDX(col, row)] = 0x30;
                }
            }
        } else if (row == 1) {
            for (col = 0; col < w; col++) {
                if (col == 0) {
                    data[BGIDX(col, row)] = flag * 32 + 1;
                } else if (col == w - 1) {
                    data[BGIDX(col, row)] = 0x41;
                } else {
                    data[BGIDX(col, row)] = 0x31;
                }
            }
        } else if (row == h - 1) {
            for (col = 0; col < w; col++) {
                if (col == 0) {
                    data[BGIDX(col, row)] = flag * 32 + 2;
                } else if (col == 1) {
                    data[BGIDX(col, row)] = flag * 32 + 18;
                } else if (col == w - 1) {
                    data[BGIDX(col, row)] = 0x42;
                } else {
                    data[BGIDX(col, row)] = 0x32;
                }
            }
        } else {
            for (col = 0; col < w; col++) {
                if (col == 0) {
                    data[BGIDX(col, row)] = 0x21;
                } else if (col == w - 1) {
                    data[BGIDX(col, row)] = 0x41;
                } else {
                    data[BGIDX(col, row)] = 0x31;
                }
            }
        }
    }
    DCStoreRangeNoSync(anim->bmp->data, blockW * blockH);
}

void MgScoreBoxInit(void)
{
    ScoreBoxMaskAnim = ScoreBoxAnim = NULL;
}

static HUSPR_GROUPID ScoreBoxCreate(s16 sizeX, s16 sizeY, s16 num, u8 *chars, s16 flag);

HUSPR_GROUPID MgScoreBoxCreate(s16 sizeX, s16 sizeY)
{
    return ScoreBoxCreate(sizeX, sizeY, 0, NULL, 1);
}

HUSPR_GROUPID MgScoreBoxCreateRound(s16 sizeX, s16 sizeY, s16 round)
{
    return ScoreBoxCreate(sizeX, sizeY, 0, NULL, round);
}

/* Called by minigame score setup to create a panel containing one character tile. */
HUSPR_GROUPID MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo)
{
    u8 chars[1];
    chars[0] = charNo;
    return ScoreBoxCreate(sizeX, sizeY, 1, chars, 0);
}

HUSPR_GROUPID MgScoreBoxCreateCharMulti(s16 sizeX, s16 sizeY, s16 num, u8 *chars)
{
    return ScoreBoxCreate(sizeX, sizeY, num, chars, 0);
}

/* Allocates a score panel, generates its background, and adds any requested character tiles. */
static HUSPR_GROUPID ScoreBoxCreate(s16 sizeX, s16 sizeY, s16 num, u8 *chars, s16 flag)
{
    HUSPR_GROUPID gid;
    HUSPRID sprid;
    ANIMDATA *anim;
    s16 i;
    if (!flag) {
        sizeY = 48;
    }
    sizeX = (sizeX + 15) & 0xFFF0;
    sizeY = (sizeY + 15) & 0xFFF0;
    if (sizeX < 48) {
        sizeX = 48;
    }
    if (sizeY < 48) {
        sizeY = 48;
    }
    gid = HuSprGrpCreate(num + 1);
    if (!ScoreBoxMaskAnim) {
        ScoreBoxMaskAnim = HuSprAnimRead(HuDataSelHeapReadNum(GMES_ANM_scoreBoxMask, 0x10000000, 2));
    }
    sprid = HuSprCreate(ScoreBoxMaskAnim, 100, 0);
    HuSprGrpMemberSet(gid, 0, sprid);
    HuSprPosSet(gid, 0, 0, 4);
    anim = HuSprAnimMake(sizeX / 16, sizeY / 16, 6);
    HuSprSprBGSet(sprid, anim, 0);
    ScoreBoxBGMake(anim, num, flag);
    HuSprTPLvlSet(gid, 0, 1.0f);
    for (i = 0; i < num; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(GMES_ANM_scoreBoxChar + chars[i], 0x10000000, 2));
        sprid = HuSprCreate(anim, 100, 0);
        HuSprGrpMemberSet(gid, i + 1, sprid);
        HuSprPosSet(gid, i + 1, -(sizeX / 2) + 22 + (i * 34), 0);
        HuSprTPLvlSet(gid, i + 1, 1.0f);
    }
    return gid;
}

void MgScoreBoxKill(HUSPR_GROUPID gid)
{
    HuSprGrpKill(gid);
}

void MgScoreBoxColorSet(HUSPR_GROUPID gid, u8 r, u8 g, u8 b)
{
    HuSprColorSet(gid, 0, r, g, b);
}

void MgScoreBoxCharColorSet(HUSPR_GROUPID gid, s16 charNo)
{
    u8 colorTbl[5][4] = {
        { 0xFF, 0x0F, 0x14, 0xFF }, { 0x10, 0x97, 0xFF, 0xFF }, { 0x00, 0xF6, 0x0C, 0xFF },
        { 0xFC, 0xE4, 0x19, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }
    };
    if (charNo <= -1 || charNo >= 4) {
        charNo = 4;
    }
    HuSprColorSet(gid, 0, colorTbl[charNo][0], colorTbl[charNo][1], colorTbl[charNo][2]);
}

void MgScoreBoxTPLvlSet(HUSPR_GROUPID gid, float tpLvl)
{
    HuSprGrpTPLvlSet(gid, tpLvl);
}

void MgScoreBoxPosSet(HUSPR_GROUPID gid, float posX, float posY)
{
    HuSprGrpPosSet(gid, posX, posY);
}

/* Called by minigame HUD updates to show or hide every sprite in a score panel. */
void MgScoreBoxDispSet(HUSPR_GROUPID gid, BOOL disp)
{
    if (disp) {
        HuSprGrpAttrReset(gid, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprGrpAttrSet(gid, HUSPR_ATTR_DISPOFF);
    }
}

#define FONT_NUMBER(c) (GMES_ANM_number0 + ((c) - '0'))
#define FONT_LETTERUPPER(c) (GMES_ANM_letterAUpper + ((c) - 'A'))
#define FONT_LETTERLOWER(c) (GMES_ANM_letterALower + ((c) - 'a'))

/* Maps a message byte to its glyph data number. */
static unsigned int FontFileTbl[] = {
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    FONT_NUMBER('0'), FONT_NUMBER('1'), FONT_NUMBER('2'), FONT_NUMBER('3'),
    FONT_NUMBER('4'), FONT_NUMBER('5'), FONT_NUMBER('6'), FONT_NUMBER('7'),
    FONT_NUMBER('8'), FONT_NUMBER('9'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), GMES_ANM_fontDash, FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_LETTERUPPER('A'), FONT_LETTERUPPER('B'), FONT_LETTERUPPER('C'),
    FONT_LETTERUPPER('D'), FONT_LETTERUPPER('E'), FONT_LETTERUPPER('F'), FONT_LETTERUPPER('G'),
    FONT_LETTERUPPER('H'), FONT_LETTERUPPER('I'), FONT_LETTERUPPER('J'), FONT_LETTERUPPER('K'),
    FONT_LETTERUPPER('L'), FONT_LETTERUPPER('M'), FONT_LETTERUPPER('N'), FONT_LETTERUPPER('O'),
    FONT_LETTERUPPER('P'), FONT_LETTERUPPER('Q'), FONT_LETTERUPPER('R'), FONT_LETTERUPPER('S'),
    FONT_LETTERUPPER('T'), FONT_LETTERUPPER('U'), FONT_LETTERUPPER('V'), FONT_LETTERUPPER('W'),
    FONT_LETTERUPPER('X'), FONT_LETTERUPPER('Y'), FONT_LETTERUPPER('Z'), FONT_LETTERUPPER('O'),
    GMES_ANM_fontApos, FONT_LETTERUPPER('O'), FONT_LETTERUPPER('O'), FONT_LETTERUPPER('O'),
    FONT_LETTERUPPER('O'), FONT_LETTERLOWER('a'), FONT_LETTERLOWER('b'), FONT_LETTERLOWER('c'),
    FONT_LETTERLOWER('d'), FONT_LETTERLOWER('e'), FONT_LETTERLOWER('f'), FONT_LETTERLOWER('g'),
    FONT_LETTERLOWER('h'), FONT_LETTERLOWER('i'), FONT_LETTERLOWER('j'), FONT_LETTERLOWER('k'),
    FONT_LETTERLOWER('l'), FONT_LETTERLOWER('m'), FONT_LETTERLOWER('n'), FONT_LETTERLOWER('o'),
    FONT_LETTERLOWER('p'), FONT_LETTERLOWER('q'), FONT_LETTERLOWER('r'), FONT_LETTERLOWER('s'),
    FONT_LETTERLOWER('t'), FONT_LETTERLOWER('u'), FONT_LETTERLOWER('v'), FONT_LETTERLOWER('w'),
    FONT_LETTERLOWER('x'), FONT_LETTERLOWER('y'), FONT_LETTERLOWER('z'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), 0x2e004c, FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    GMES_ANM_fontDash, 0x2e004b, FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'), FONT_NUMBER('0'),
    FONT_NUMBER('0'), FONT_NUMBER('0'), GMES_ANM_punctExcl, GMES_ANM_punctHatena,
    FONT_NUMBER('0'), FONT_NUMBER('0'),
};

/* Reads a window's current message and builds its centered glyph sprites in a message slot. */
GMESID GMesStrWinCreate(GAMEMES *mes, u32 winMessId)
{
    char *text;
    s16 x;
    s16 *yPos;
    unsigned int *fontFile;
    s16 charNum;
    s16 i;
    GMESID slot;
    unsigned int dataNum;
    s16 *xPos;
    ANIMDATA **anims;
    HUSPR_GROUPID grp;
    HUSPRID spr;
    HuWinInit(0);
    for (slot = 0; slot < GMES_SPRMAX; slot++) {
        if (mes->grpId[slot] == HUSPR_GROUP_NONE) {
            break;
        }
    }
    if (slot == GMES_SPRMAX) {
        return GMES_STR_NONE;
    }
    fontFile = FontFileTbl;
    anims = HuMemDirectMalloc(HEAP_SYSTEM, STR_CHAR_MAX * sizeof(ANIMDATA *));
    xPos = HuMemDirectMalloc(HEAP_SYSTEM, STR_CHAR_MAX * sizeof(s16));
    yPos = HuMemDirectMalloc(HEAP_SYSTEM, STR_CHAR_MAX * sizeof(s16));
    for (text = HuWinMesPtrGet(winMessId), x = 0, charNum = 0; *text; text++) {
        if (text[0] < 48 && text[0] != ' ' && text[0] != 16) {
            continue;
        }
        dataNum = fontFile[text[0]];
        anims[charNum] = HuSprAnimRead(GMesDataRead(dataNum & 0x7FFFFFFF));
        xPos[charNum] = x;
        if (text[0] == ' ' || text[0] == 16) {
            yPos[charNum] = 0;
            x += 28;
        } else if (text[0] >= 'a' && text[0] <= 'z') {
            yPos[charNum] = 4;
            x += 42;
        } else if (text[0] == 194 || text[0] == 195) {
            yPos[charNum] = 0;
            x += 56;
        } else if (text[0] == '\\') {
            yPos[charNum] = 0;
            x += 56;
        } else if (dataNum & 0x80000000) {
            yPos[charNum] = -2;
            x += 56;
        } else {
            yPos[charNum] = 0;
            x += 56;
        }
        charNum++;
    }
    grp = HuSprGrpCreate(charNum);
    mes->grpId[slot] = grp;
    x = (x / 2) - 28;
    for (i = 0; i < charNum; i++) {
        spr = HuSprCreate(anims[i], 0, 0);
        HuSprGrpMemberSet(grp, i, spr);
        HuSprPosSet(grp, i, xPos[i] - x, yPos[i]);
    }
    mes->charNum = charNum;
    HuMemDirectFree(anims);
    HuMemDirectFree(xPos);
    HuMemDirectFree(yPos);
    return slot;
}
