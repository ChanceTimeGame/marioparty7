/*
 * Numeric score display for minigames (MP7 game/mgscore.c).
 *
 * Ported from the MP6 decomp (game/mgscore.c) and checked against the MP7 asm.
 * Authored by Claude Sonnet 5.5 - Effort: Medium
 */
#include "game/misc.h"
#include "game/process.h"
#include "game/mgscore.h"
#include "game/sprite.h"

#define SCORE_UNIT_SPRNO (MGSCORE_DIGIT_MAX)
#define SCORE_DOT_SPRNO (MGSCORE_DIGIT_MAX + 1)
#define SCORE_SPRMAX (MGSCORE_DIGIT_MAX + 2)
#define SCORE_MILLIONS_PLACE 1000000

static const float unitOfsTbl[4][4] = {
    8.0f, 20.0f, 24.0f, 8.0f,
    8.0f, 28.0f, 24.0f, 8.0f,
    10.0f, 34.0f, 34.0f, 10.0f,
    12.0f, 40.0f, 40.0f, 12.0f
};

static void ScoreExec(MGSCORE *score);
static void ScoreMain(void);
static void ScoreDispUpdate(MGSCORE *score);

typedef void (*SCOREFUNC)(MGSCORE *score);

static SCOREFUNC modeTbl[1] = { ScoreExec };

#define HuSprAnimDataRead(fileNum) HuSprAnimRead(HuDataSelHeapReadNum(fileNum, 0x10000000, 2))

MGSCORE *MgScoreCreate(int digitFile, int unitFile, BOOL showLeadingZeros)
{
    MGSCORE *score;
    int unitStyle;
    int unitBank;

    unitStyle = -1;
    unitBank = 0;
    unitBank = 1;
    score = MgScoreInit(digitFile);
    if (score == NULL) {
        return NULL;
    }
    if (unitFile != -1) {
        score->sprId[SCORE_UNIT_SPRNO] = (int)HuSprCreate(HuSprAnimDataRead(unitFile), 0, 0);
        HuSprGrpMemberSet(score->grpId, SCORE_UNIT_SPRNO, score->sprId[SCORE_UNIT_SPRNO]);
    }
    switch (unitFile) {
        case -1:
            break;
        case 0xBA001E:
            unitStyle = 0;
            break;
        case 0xBA0020:
            unitStyle = 1;
            break;
        case 0xBA0021:
            unitStyle = 2;
            break;
        case 0xBA001F:
            unitStyle = 3;
            break;
        default:
            unitStyle = 4;
            break;
    }
    if (unitStyle == 4) {
        MgScoreUnitSet(score, 0);
        score->unitOfsX = HuSprData[score->sprId[SCORE_UNIT_SPRNO]].data->pat->centerX;
        score->unitOfsY = HuSprData[score->sprId[SCORE_UNIT_SPRNO]].data->pat->centerY;
    } else if (unitFile != -1) {
        MgScoreUnitSet(score, unitBank);
        score->unitOfsX = unitOfsTbl[unitStyle][unitBank];
        score->unitOfsY = unitOfsTbl[unitStyle][3];
    }
    score->dispLeadZeroF = showLeadingZeros;
    MgScorePriSet(score, 90);
    return score;
}

MGSCORE *MgScoreInit(int digitFile)
{
    MGSCORE *score;
    HUSPR_GROUP *grp;
    int digitIndex;

    score = HuMemDirectMallocNum(0, sizeof(MGSCORE), 0x10000000);
    if (score == NULL) {
        return NULL;
    }
    score->posX = 0.0f;
    score->posY = 0.0f;
    score->scaleX = 1.0f;
    score->scaleY = 1.0f;
    score->digitScaleX = 1.0f;
    score->digitScaleY = 1.0f;
    score->zRot = 0.0f;
    score->tpLvl = 1.0f;
    score->mode = 0;
    score->value = 0.0f;
    score->digitNum = 5;
    score->decimals = 0;
    score->r = 255;
    score->g = 216;
    score->b = 21;
    score->dispF = 1;
    score->validF = 0;
    score->dispLeadZeroF = 0;
    score->unitOfsX = 0.0f;
    score->unitOfsY = 0.0f;
    score->grpId = HuSprGrpCreate(SCORE_SPRMAX);
    grp = &HuSprGrpData[score->grpId];
    grp->work[0] = 0;
    grp->work[1] = 0;
    score->sprId = HuMemDirectMallocNum(0, SCORE_SPRMAX * sizeof(HUSPRID), 0x10000000);
    score->digitAnim = HuSprAnimDataRead(digitFile);

    for (digitIndex = 0; digitIndex < MGSCORE_DIGIT_MAX; digitIndex++) {
        score->sprId[digitIndex] = (int)HuSprCreate(score->digitAnim, 0, 0);
        HuSprGrpMemberSet(score->grpId, digitIndex, score->sprId[digitIndex]);
    }
    score->sprId[SCORE_UNIT_SPRNO] = HUSPR_NONE;
    score->sprId[SCORE_DOT_SPRNO] = (int)HuSprCreate(score->digitAnim, 0, 0);
    HuSprGrpMemberSet(score->grpId, SCORE_DOT_SPRNO, score->sprId[SCORE_DOT_SPRNO]);
    HuSprBankSet(score->grpId, SCORE_DOT_SPRNO, 12);
    HuSprAttrSet(score->grpId, SCORE_DOT_SPRNO, HUSPR_ATTR_DISPOFF);
    score->digitW = HuSprData[score->sprId[0]].data->pat->sizeX;
    MgScorePriSet(score, 90);
    ScoreDispUpdate(score);
    score->proc = HuPrcChildCreate(ScoreMain, 0x1000, 0x1000, 0, HuPrcCurrentGet());
    score->proc->property = score;
    return score;
}

void MgScoreKill(MGSCORE *score)
{
    HuSprGrpKill(score->grpId);
    HuPrcKill(score->proc);
    HuMemDirectFree(score->sprId);
    HuMemDirectFree(score);
}

int MgScoreModeGet(MGSCORE *score)
{
    return score->mode;
}

void MgScoreValueIntSet(MGSCORE *score, int value)
{
    score->value = value;
    score->validF = FALSE;
}

void MgScoreValueSet(MGSCORE *score, float value)
{
    score->value = value;
    score->validF = FALSE;
}

void MgScoreValueNowSet(MGSCORE *score, int value)
{
    HUSPR_GROUP *grp = &HuSprGrpData[score->grpId];

    grp->work[0] = 1;
    score->value = value;
    score->validF = FALSE;
}

int MgScoreValueIntGet(MGSCORE *score)
{
    return score->value;
}

float MgScoreValueGet(MGSCORE *score)
{
    return score->value;
}

void MgScorePosSet(MGSCORE *score, float posX, float posY)
{
    score->posX = posX;
    score->posY = posY;
    score->validF = FALSE;
}

void MgScorePosGet(MGSCORE *score, float *posX, float *posY)
{
    *posX = score->posX;
    *posY = score->posY;
}

void MgScoreScaleSet(MGSCORE *score, float scaleX, float scaleY)
{
    score->scaleX = scaleX;
    score->scaleY = scaleY;
    score->validF = FALSE;
}

void MgScoreScaleGet(MGSCORE *score, float *scaleX, float *scaleY)
{
    *scaleX = score->scaleX;
    *scaleY = score->scaleY;
}

void MgScoreDigitScaleSet(MGSCORE *score, float scaleX, float scaleY)
{
    score->digitScaleX = scaleX;
    score->digitScaleY = scaleY;
    score->validF = FALSE;
}

void MgScoreZRotSet(MGSCORE *score, float zRot)
{
    score->zRot = zRot;
    score->validF = FALSE;
}

void MgScoreZRotGet(MGSCORE *score, float *zRot)
{
    *zRot = score->zRot;
}

void MgScoreTPLvlSet(MGSCORE *score, float tpLvl)
{
    score->tpLvl = tpLvl;
    score->validF = FALSE;
}

void MgScoreTPLvlGet(MGSCORE *score, float *tpLvl)
{
    *tpLvl = score->tpLvl;
}

void MgScoreColorSet(MGSCORE *score, u8 red, u8 green, u8 blue)
{
    score->r = red;
    score->g = green;
    score->b = blue;
    score->validF = FALSE;
}

void MgScoreDigitNumSet(MGSCORE *score, int digitNum)
{
    score->digitNum = digitNum;
    score->validF = FALSE;
}

void MgScoreDigitNumGet(MGSCORE *score, int *digitNum)
{
    *digitNum = score->digitNum;
}

/* Sets the number of decimal places shown (value is scaled by 10^decimals). */
void MgScoreSpeedSet(MGSCORE *score, int decimals)
{
    score->decimals = decimals;
    score->validF = FALSE;
}

void MgScoreDigitWidthSet(MGSCORE *score, float digitW)
{
    score->digitW = digitW;
    score->validF = FALSE;
}

void MgScoreDigitWidthGet(MGSCORE *score, float *digitW)
{
    *digitW = score->digitW;
}

void MgScoreDispOn(MGSCORE *score)
{
    score->dispF = TRUE;
    score->validF = FALSE;
}

void MgScoreDispOff(MGSCORE *score)
{
    score->dispF = FALSE;
    score->validF = FALSE;
}

void MgScorePriSet(MGSCORE *score, s16 priority)
{
    int spriteIndex;

    score->prio = priority;
    for (spriteIndex = 0; spriteIndex < SCORE_SPRMAX; spriteIndex++) {
        if (score->sprId[spriteIndex] != HUSPR_NONE) {
            HuSprPriSet(score->grpId, spriteIndex, priority);
        }
    }
}

void MgScoreUnitSet(MGSCORE *score, s16 bank)
{
    if (score->sprId[SCORE_UNIT_SPRNO] != HUSPR_NONE) {
        HuSprBankSet(score->grpId, SCORE_UNIT_SPRNO, bank);
    }
}

static void ScoreMain(void)
{
    MGSCORE *score;

    score = HuPrcCurrentGet()->property;
    while (TRUE) {
        modeTbl[score->mode](score);
    }
}

void MgScoreModeDefaultSet(MGSCORE *score)
{
    score->mode = 0;
}

static void ScoreExec(MGSCORE *score)
{
    s32 framePass;
    s16 mode;
    s32 passLimit;
    s16 prevMode;

    while (1) {
        for (passLimit = 1, framePass = 0; framePass < passLimit; framePass++) {
            ScoreDispUpdate(HuPrcCurrentGet()->property);
            HuPrcVSleep();

            mode = ((MGSCORE *)HuPrcCurrentGet()->property)->mode;
            prevMode = ((MGSCORE *)HuPrcCurrentGet()->property)->prevMode;
            ((MGSCORE *)HuPrcCurrentGet()->property)->prevMode = mode;

            if (mode != prevMode) {
                return;
            }
        }
    }
}

static void ScoreDispUpdate(MGSCORE *score)
{
    int digitIndex;
    int digitCount;
    int remainingValue;
    int placeValue;
    int currentDigit;
    BOOL significantDigitSeen;
    int decIndex;
    int slot;
    float digitPosX;
    HUSPR_GROUP *grp;
    float scaled;
    int digitBank[SCORE_SPRMAX];

    if (score->validF == 0) {
        digitIndex = 0;
        remainingValue = score->value;
        placeValue = SCORE_MILLIONS_PLACE;
        digitCount = 0;
        significantDigitSeen = 0;
        grp = &HuSprGrpData[score->grpId];
        if (score->decimals > 0) {
            scaled = score->value;
            if (grp->work[0] != 1) {
                for (decIndex = 0; decIndex < score->decimals; decIndex++) {
                    scaled *= 10.0f;
                }
            }
            remainingValue = scaled;
        }
        if (remainingValue == 0 && score->decimals == 0) {
            if (score->dispLeadZeroF) {
                for (digitIndex = 0; digitIndex < MGSCORE_DIGIT_MAX; digitIndex++) {
                    digitBank[digitIndex] = 0;
                    digitCount++;
                }
            } else {
                digitBank[digitIndex++] = 0;
                digitCount++;
            }
        } else {
            slot = MGSCORE_DIGIT_MAX;
            do {
                currentDigit = remainingValue / placeValue;
                remainingValue = remainingValue - (currentDigit * placeValue);
                if ((currentDigit > 0) || (significantDigitSeen) || (score->dispLeadZeroF)
                    || (score->decimals > 0 && score->decimals + 1 >= slot)) {
                    significantDigitSeen = 1;
                    digitBank[digitIndex++] = currentDigit % 10;
                    digitCount++;
                }
                slot--;
                placeValue = placeValue / 10;
            } while (placeValue > 0);
        }
        while (digitIndex < MGSCORE_DIGIT_MAX) {
            digitBank[digitIndex] = -1;
            digitIndex++;
        }
        digitPosX = score->digitW * (score->digitNum - digitCount);
        if (score->decimals > 0) {
            digitPosX -= score->digitW / 4.0f;
        }

        for (digitIndex = 0; digitIndex < MGSCORE_DIGIT_MAX; digitIndex++) {
            if (score->decimals > 0 && digitIndex == digitCount - score->decimals) {
                if (score->dispF) {
                    HuSprDispOn(score->grpId, SCORE_DOT_SPRNO);
                } else {
                    HuSprDispOff(score->grpId, SCORE_DOT_SPRNO);
                }
                HuSprPosSet(score->grpId, SCORE_DOT_SPRNO, digitPosX - score->digitW / 12.0f, 0.0f);
                HuSprScaleSet(score->grpId, SCORE_DOT_SPRNO, score->digitScaleX, score->digitScaleY);
                HuSprColorSet(score->grpId, SCORE_DOT_SPRNO, score->r, score->g, score->b);
                digitPosX += score->digitW / 4.0f;
            } else if (score->decimals == 0) {
                HuSprDispOff(score->grpId, SCORE_DOT_SPRNO);
            }
            HuSprPosSet(score->grpId, digitIndex, digitPosX, 0.0f);
            digitPosX += score->digitW;
            if ((digitBank[digitIndex] != -1)
                && ((score->dispLeadZeroF == 0) || (digitIndex >= (MGSCORE_DIGIT_MAX - score->digitNum)))) {
                HuSprBankSet(score->grpId, digitIndex, digitBank[digitIndex]);
                if (score->dispF) {
                    HuSprDispOn(score->grpId, digitIndex);
                } else {
                    HuSprDispOff(score->grpId, digitIndex);
                }
                HuSprScaleSet(score->grpId, digitIndex, score->digitScaleX, score->digitScaleY);
                HuSprColorSet(score->grpId, digitIndex, score->r, score->g, score->b);
            } else {
                HuSprDispOff(score->grpId, digitIndex);
            }
        }
        if (score->sprId[SCORE_UNIT_SPRNO] != HUSPR_NONE) {
            HuSprPosSet(score->grpId, SCORE_UNIT_SPRNO,
                        (score->unitOfsX + (score->digitNum * score->digitW)) - score->unitOfsY, 0.0f);
            HuSprColorSet(score->grpId, SCORE_UNIT_SPRNO, score->r, score->g, score->b);
            HuSprScaleSet(score->grpId, SCORE_UNIT_SPRNO, score->digitScaleX, score->digitScaleY);
            if (score->dispF) {
                HuSprDispOn(score->grpId, SCORE_UNIT_SPRNO);
            } else {
                HuSprDispOff(score->grpId, SCORE_UNIT_SPRNO);
            }
        }
        HuSprGrpPosSet(score->grpId, score->posX, score->posY);
        HuSprGrpZRotSet(score->grpId, score->zRot);
        HuSprGrpScaleSet(score->grpId, score->scaleX, score->scaleY);
        HuSprGrpTPLvlSet(score->grpId, score->tpLvl);
        score->validF = 1;
    }
}
