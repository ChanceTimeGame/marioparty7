/* Builds and animates minigame notices, draw and winner messages, and score/time record
 * displays. */

#include "game/gamemes.h"
#include "game/audio.h"
#include "game/gamework.h"
#include "game/flag.h"
#include "game/sprite.h"


#define MSM_SE_CMN_READY_BANNER 0x31D
#define MSM_SE_CMN_START_BANNER 0x31E
#define MSM_SE_CMN_RECORD_BANNER 0x31F
#define MSM_SE_CMN_FINISH_BANNER 0x320
#define GMES_MG_TYPE_START 0
#define GMES_MG_TYPE_FINISH 1
#define GMES_MG_TYPE_DRAW 2
#define GMES_MG_TYPE_WIN 3
#define GMES_MG_TYPE_LOSE 4
#define GMES_MG_TYPE_CHAMPION 5
#define GMES_MG_WINNER_NONE -1
#define GMES_MESS_MINIGAME_START (0x260000 + 10)
#define GMES_MESS_MINIGAME_FINISH (0x260000 + 11)
#define GMES_MESS_WINNER (0x260000 + 12)
#define GMES_MESS_DRAW (0x260000 + 13)
#define GMES_RECORD_VALUE_MAX 999999
#define GMES_RECORD_HUNDRED_THOUSANDS 100000

#define M_PI 3.141592653589793
double sin(double x);
double cos(double x);

#define sind(x) sin((M_PI * (x)) / 180.0)
#define cosd(x) cos((M_PI * (x)) / 180.0)

static HuVec2f LetterOfs[15]; /* Per-letter slide offsets (x, y). */
static float LetterAngle[15];
static HuVec2f LetterOfs2[15]; /* Per-letter start X offsets; both members get the same value. */
static HuVec2f LetterOfs3[15]; /* Per-letter start Y offsets; both members get the same value. */
static HuVec2f LetterAngle2[15]; /* Per-letter main angle, two phases. */
static int GMesDrawArg[15];
static int GMesDrawTime[15][6];
static float GMesDrawLetterY[15][6];
static float SdMesSprPosX[15];
static float SdMesSprPosY[15];
static s16 WinnerMesSprWidth[10];
static int WinnerMesSprNum[9];
static int WinCharNo[8];
static float WinPosX[8];
static float WinPosY[8];
static float SdMesTPLvl[6][15];
static float SdMesUnk[6];
static int SdMesScaleTime[15];
static float SdMesScale[15];
static int GMesLetterNum;
static int WinTime;
static float LetterScale;
static float LetterTPLvl;
static int LetterTime;
static int LetterLayerNum;
static int DrawLetterNum[2];
static int RecordValue;
static int RecordType;
static int WinLanguageNo;
static int WinPlayerNum;

/* Most characters use the same name in all five non-Japanese languages. */
#define WINNER_NAME_REPEAT(name) name, name, name, name, name
#define WINNER_KID_JP "\xD0\xC6\xB8\xAF\xCA\xDF"

static void FixWinCharNameOfs(int grpId, int charNo, float scale, int sprNum);
static float GetGMesOfsX(GAMEMES *mes, int type, int no, float scale);
static float GetGMesOfsY(GAMEMES *mes, int type, int no, float scale);

/* Initializes the four-player start or finish message from the callback table; draw mode delegates
 * to the draw initializer. */
BOOL GMesMg4PInit(GAMEMES *mes, va_list args)
{
    s16 i;
    u32 messageId;
    GMESID spriteGroupSlot;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    messageId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                        : GMES_MESS_MINIGAME_FINISH;
    /* Creation sets up the message sprites; this path does not use the returned group slot. */
    spriteGroupSlot = GMesStrWinCreate(mes, messageId);
    for(i=0; i<mes->charNum; i++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = GetGMesOfsX(mes, 0, i, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
            if(i < 3) {
                LetterOfs[i].x = LetterOfs[i].y = (56.0f + 2.0f * mes->pos.x) - GetGMesOfsX(mes, 0, 0, 1.0f);
                x += LetterOfs[i].x;
                LetterAngle[i] = 600.0f;
            } else {
                LetterOfs[i].y = (56.0f + 2.0f * mes->pos.x) - GetGMesOfsX(mes, 0, 0, 1.0f);
                LetterOfs[i].x = -1.0f * ((56.0f + 2.0f * mes->pos.x) - GetGMesOfsX(mes, 0, 0, 1.0f));
                x += LetterOfs[i].x;
                LetterAngle[i] = -600.0f;
            }
            HuSprZRotSet(mes->grpId[0], i, LetterAngle[i]);
            HuSprScaleSet(mes->grpId[0], i, mes->scale.x, mes->scale.y);
        } else {
            x = GetGMesOfsX(mes, 2, i, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
            LetterOfs[i].x = 0.0f;
            LetterOfs[i].y = 2.0f * mes->pos.x - GetGMesOfsX(mes, 0, 0, 1.0f);
            LetterScale = 0.0f;
            HuSprScaleSet(mes->grpId[0], i, LetterScale, LetterScale);
            LetterAngle[i] = 0.0f;
        }
        HuSprPosSet(mes->grpId[0], i, x, y);
        HuSprPriSet(mes->grpId[0], i, i);
    }
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* Advances the four-player message animation each frame from the callback table. */
BOOL GMesMg4PExec(GAMEMES *mes)
{
    s16 i;
    float spriteY;
    float spriteX;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    for(i=0; i<mes->charNum; i++) {
                        if(i < 3) {
                            LetterOfs[i].x -= LetterOfs[i].y / 60.0f;
                            spriteX = LetterOfs[i].x + GetGMesOfsX(mes, 0, i, 1.0f);
                            if(spriteX < GetGMesOfsX(mes, 0, i, 1.0f)) {
                                spriteX = GetGMesOfsX(mes, 0, i, 1.0f);
                            }
                            spriteY = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                            HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                            if(mes->time < 57) {
                                LetterAngle[i] -= 30.0f;
                                HuSprZRotSet(mes->grpId[0], i, LetterAngle[i]);
                            }
                        } else {
                            LetterOfs[i].x += LetterOfs[i].y / 60.0f;
                            spriteX = LetterOfs[i].x + GetGMesOfsX(mes, 0, i, 1.0f);
                            if(spriteX > GetGMesOfsX(mes, 0, i, 1.0f)) {
                                spriteX = GetGMesOfsX(mes, 0, i, 1.0f);
                            }
                            spriteY = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                            HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                            if(mes->time < 57) {
                                LetterAngle[i] += 30.0f;
                                HuSprZRotSet(mes->grpId[0], i, LetterAngle[i]);
                            }
                        }
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        spriteX = GetGMesOfsX(mes, 0, i, LetterScale);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        spriteX = GetGMesOfsX(mes, 2, i, LetterScale);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    for(i=0; i<mes->charNum; i++) {
                        if(i < 4) {
                            LetterOfs[i].x += LetterOfs[i].y / 20.0f;
                            LetterAngle[i] += 30.0f;
                        } else {
                            LetterOfs[i].x -= LetterOfs[i].y / 20.0f;
                            LetterAngle[i] -= 30.0f;
                        }
                        spriteX = LetterOfs[i].x + GetGMesOfsX(mes, 2, i, 1.0f);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprZRotSet(mes->grpId[0], i, LetterAngle[i]);
                    }
                    if(mes->time >= 120) {
                        mes->mesMode = 0;
                        mes->stat |= GMES_STAT_KILL;
                    }
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* Initializes the one-versus-three message from the callback table; draw mode delegates to the draw
 * initializer. */
BOOL GMesMg1Vs3Init(GAMEMES *mes, va_list args)
{
    s16 i;
    u32 messageId;
    GMESID spriteGroupSlot;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    messageId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                        : GMES_MESS_MINIGAME_FINISH;
    /* Creation sets up the message sprites; this path does not use the returned group slot. */
    spriteGroupSlot = GMesStrWinCreate(mes, messageId);
    for(i=0; i<mes->charNum; i++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = GetGMesOfsX(mes, 0, i, 0.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
            LetterOfs2[i].x = LetterOfs2[i].y = 56.0f + (2.0f * mes->pos.x - GetGMesOfsX(mes, 0, 1, 0.0f));
            LetterOfs3[i].x = LetterOfs3[i].y = 56.0f + mes->pos.y;
            x += LetterOfs2[i].x;
            y -= LetterOfs3[i].x;
            HuSprScaleSet(mes->grpId[0], i, mes->scale.x, mes->scale.y);
        } else {
            x = GetGMesOfsX(mes, 0, i, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
            LetterOfs2[i].x = LetterOfs2[i].y = 56.0f + (2.0f * mes->pos.x - GetGMesOfsX(mes, 0, 1, 1.0f));
            LetterOfs3[i].x = LetterOfs3[i].y = 56.0f + mes->pos.y;
            HuSprScaleSet(mes->grpId[0], i, 0.0f, 0.0f);
        }
        HuSprPosSet(mes->grpId[0], i, x, y);
        HuSprPriSet(mes->grpId[0], i, 5);
        LetterAngle2[i].x = LetterAngle2[i].y = 0.0f;
    }
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* Advances the one-versus-three message animation each frame from the callback table. */
BOOL GMesMg1Vs3Exec(GAMEMES *mes)
{
    s16 i;
    float baseOfs;
    float radius;
    float angle;
    float cosOfs;
    float sinOfs;
    float firstX;
    float spriteX;
    float spriteY;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    LetterScale = sind(1.5f * mes->time);
                    firstX = GetGMesOfsX(mes, 0, 0, LetterScale);
                    baseOfs = GetGMesOfsX(mes, 0, mes->charNum, LetterScale) - firstX;
                    baseOfs *= 0.5f;
                    for(i=0; i<mes->charNum; i++) {
                        switch(i) {
                            case 0:
                                radius = baseOfs;
                                angle = 180.0f;
                                break;
                            case 1:
                                radius = baseOfs / 2.0f;
                                angle = 180.0f;
                                break;
                            case 2:
                                radius = 0.0f;
                                angle = 180.0f;
                                break;
                            case 3:
                                radius = baseOfs / 2.0f;
                                angle = 0.0f;
                                break;
                            case 4:
                                radius = baseOfs;
                                angle = 0.0f;
                                break;
                        }
                        LetterAngle2[i].x += 90.0f / 60.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        angle += (360.0f / 60.0f) * mes->time;
                        if(angle >= 540.0f && i < 3) {
                            angle = 540.0f;
                        }
                        if(angle >= 360.0f && i >= 3) {
                            angle = 360.0f;
                        }
                        cosOfs = radius * cosd(angle);
                        sinOfs = radius * sind(angle);
                        if(i >= 3) {
                            radius = -radius;
                        }
                        spriteX = radius + (cosOfs + GetGMesOfsX(mes, 0, i, LetterScale));
                        spriteY = mes->pos.y + sinOfs + GetGMesOfsY(mes, 0, i, 1.0f);
                        LetterOfs2[i].x = LetterOfs2[i].y * sind(90.0f - LetterAngle2[i].x);
                        LetterOfs3[i].x = LetterOfs3[i].y * (1.0 - sind(LetterAngle2[i].x));
                        spriteX += LetterOfs2[i].x;
                        spriteY -= LetterOfs3[i].x;
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        spriteX = GetGMesOfsX(mes, 0, i, LetterScale);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        spriteX = GetGMesOfsX(mes, 2, i, LetterScale);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    LetterScale = sind(90.0f - (90.0f / 70.0f) * (mes->time - 50));
                    firstX = GetGMesOfsX(mes, 2, 0, LetterScale);
                    baseOfs = GetGMesOfsX(mes, 2, mes->charNum, LetterScale) - firstX;
                    baseOfs *= 0.5f;
                    for(i=0; i<mes->charNum; i++) {
                        switch(i) {
                            case 0:
                                radius = baseOfs;
                                angle = 180.0f;
                                break;
                            case 1:
                                radius = 2.0f * baseOfs / 3.0f;
                                angle = 180.0f;
                                break;
                            case 2:
                                radius = baseOfs / 3.0f;
                                angle = 180.0f;
                                break;
                            case 3:
                                radius = 0.0f;
                                angle = 0.0f;
                                break;
                            case 4:
                                radius = baseOfs / 3.0f;
                                angle = 0.0f;
                                break;
                            case 5:
                                radius = 2.0f * baseOfs / 3.0f;
                                angle = 0.0f;
                                break;
                            case 6:
                                radius = baseOfs;
                                angle = 0.0f;
                                break;
                        }
                        LetterAngle2[i].x += 90.0f / 70.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        angle += (360.0f / 70.0f) * (mes->time - 50);
                        cosOfs = radius * cosd(angle);
                        sinOfs = radius * sind(angle);
                        if(i > 3) {
                            radius = -radius;
                        }
                        spriteX = radius + (cosOfs + GetGMesOfsX(mes, 2, i, LetterScale));
                        spriteY = mes->pos.y + sinOfs + GetGMesOfsY(mes, 2, i, 1.0f);
                        LetterOfs2[i].x = LetterOfs2[i].y * sind(90.0f - LetterAngle2[i].x);
                        LetterOfs3[i].x = LetterOfs3[i].y * (1.0 - 0.6f * sind(LetterAngle2[i].x));
                        spriteX -= LetterOfs2[i].y;
                        spriteX += LetterOfs2[i].x;
                        spriteY -= LetterOfs3[i].y;
                        spriteY += LetterOfs3[i].x;
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* Initializes the two-versus-two message from the callback table; draw mode delegates to the draw
 * initializer. */
BOOL GMesMg2Vs2Init(GAMEMES *mes, va_list args)
{
    s16 i;
    u32 messageId;
    GMESID spriteGroupSlot;
    float spriteX;
    float spriteY;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    messageId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                        : GMES_MESS_MINIGAME_FINISH;
    /* Creation sets up the message sprites; this path does not use the returned group slot. */
    spriteGroupSlot = GMesStrWinCreate(mes, messageId);
    for(i=0; i<mes->charNum; i++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            LetterScale = 1.0f;
            LetterOfs2[i].x = LetterOfs2[i].y = GetGMesOfsX(mes, 0, i, LetterScale);
            LetterOfs3[i].x = LetterOfs3[i].y = mes->pos.y;
            switch(i) {
                case 0:
                    LetterOfs2[i].x = spriteX = -28.0f;
                    LetterOfs3[i].x = spriteY = -28.0f;
                    break;
                case 1:
                    LetterOfs2[i].x = spriteX = -28.0f;
                    LetterOfs3[i].x = spriteY = 28.0f + 2.0f * mes->pos.y;
                    break;
                case 2:
                    LetterOfs2[i].x = spriteX = GetGMesOfsX(mes, 0, i, LetterScale);
                    LetterOfs3[i].x = spriteY = -28.0f;
                    break;
                case 3:
                    LetterOfs2[i].x = spriteX = 28.0f + 2.0f * mes->pos.x;
                    LetterOfs3[i].x = spriteY = -28.0f;
                    break;
                case 4:
                    LetterOfs2[i].x = spriteX = 28.0f + 2.0f * mes->pos.x;
                    LetterOfs3[i].x = spriteY = 28.0f + 2.0f * mes->pos.y;
                    break;
            }
            HuSprScaleSet(mes->grpId[0], i, mes->scale.x, mes->scale.y);
        } else {
            LetterOfs2[i].x = spriteX = GetGMesOfsX(mes, 2, i, LetterScale);
            LetterOfs3[i].x = spriteY = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
            switch(i) {
                case 0:
                    LetterOfs2[i].y = -28.0f;
                    LetterOfs3[i].y = mes->pos.y;
                    break;
                case 1:
                    LetterOfs2[i].y = -28.0f;
                    LetterOfs3[i].y = -28.0f;
                    break;
                case 2:
                    LetterOfs2[i].y = -28.0f;
                    LetterOfs3[i].y = 28.0f + 2.0f * mes->pos.y;
                    break;
                case 3:
                    LetterOfs2[i].y = GetGMesOfsX(mes, 2, i, LetterScale);
                    LetterOfs3[i].y = 28.0f + 2.0f * mes->pos.y;
                    break;
                case 4:
                    LetterOfs2[i].y = 28.0f + 2.0f * mes->pos.x;
                    LetterOfs3[i].y = -28.0f;
                    break;
                case 5:
                    LetterOfs2[i].y = 28.0f + 2.0f * mes->pos.x;
                    LetterOfs3[i].y = 28.0f + 2.0f * mes->pos.y;
                    break;
                case 6:
                    LetterOfs2[i].y = 28.0f + 2.0f * mes->pos.x;
                    LetterOfs3[i].y = mes->pos.y;
                    break;
            }
            HuSprScaleSet(mes->grpId[0], i, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
        HuSprPriSet(mes->grpId[0], i, 5);
        LetterAngle2[i].x = LetterAngle2[i].y = 0.0f;
        LetterAngle[i] = 0.0f;
    }
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* Advances the two-versus-two message animation each frame from the callback table. */
BOOL GMesMg2Vs2Exec(GAMEMES *mes)
{
    s16 i;
    float spriteX;
    float spriteY;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    for(i=0; i<mes->charNum; i++) {
                        LetterAngle2[i].x += 90.0f / 60.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        spriteX = LetterOfs2[i].x +
                                  (LetterOfs2[i].y - LetterOfs2[i].x) * sind(LetterAngle2[i].x);
                        spriteY = LetterOfs3[i].x +
                                  (LetterOfs3[i].y - LetterOfs3[i].x) * sind(LetterAngle2[i].x);
                        switch(i) {
                            case 0:
                            case 1:
                                LetterScale = 1.0f;
                                LetterAngle[i] -= 24.0f;
                                if(LetterAngle[i] <= -1440.0f) {
                                    LetterAngle[i] = -1440.0f;
                                }
                                break;
                            case 2:
                                LetterScale = sind(LetterAngle2[i].x);
                                LetterAngle[i] = 0.0f;
                                break;
                            case 3:
                            case 4:
                                LetterScale = 1.0f;
                                LetterAngle[i] += 24.0f;
                                if(LetterAngle[i] >= 1440.0f) {
                                    LetterAngle[i] = 1440.0f;
                                }
                                break;
                        }
                        HuSprZRotSet(mes->grpId[0], i, LetterAngle[i]);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        spriteX = GetGMesOfsX(mes, 0, i, LetterScale);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        spriteX = GetGMesOfsX(mes, 2, i, LetterScale);
                        spriteY = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    for(i=0; i<mes->charNum; i++) {
                        LetterAngle2[i].x += 90.0f / 70.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        LetterOfs2[i].x = GetGMesOfsX(mes, 2, i, LetterScale);
                        spriteX = LetterOfs2[i].x +
                                  (LetterOfs2[i].y - LetterOfs2[i].x) * sind(LetterAngle2[i].x);
                        spriteY = mes->pos.y +
                                  (LetterOfs3[i].y - LetterOfs3[i].x) * sind(LetterAngle2[i].x) + GetGMesOfsY(mes, 2, i, 1.0f);
                        switch(i) {
                            case 0:
                            case 1:
                            case 2:
                                LetterScale = 1.0f;
                                LetterAngle[i] -= 1440.0f / 70.0f;
                                break;
                            case 3:
                                LetterScale = 1.0 - sind(LetterAngle2[i].x);
                                LetterAngle[i] = 0.0f;
                                break;
                            case 4:
                            case 5:
                            case 6:
                                LetterScale = 1.0f;
                                LetterAngle[i] += 1440.0f / 70.0f;
                                break;
                        }
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                        HuSprZRotSet(mes->grpId[0], i, LetterAngle[i]);
                        HuSprPosSet(mes->grpId[0], i, spriteX, spriteY);
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl for the Battle minigame message. */
BOOL GMesMgBattleInit(GAMEMES *mes, va_list args)
{
    s16 j;
    u32 mesId;
    GMESID strMes;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    mesId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                    : GMES_MESS_MINIGAME_FINISH;
    /* Creation fills the message's sprites and character count;
     * the returned group slot is unused. */
    strMes = GMesStrWinCreate(mes, mesId);
    for(j=0; j<mes->charNum; j++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = GetGMesOfsX(mes, 0, j, 1.0f);
            y = 28.0f + 2.0f * mes->pos.y + GetGMesOfsY(mes, 0, j, 1.0f);
            LetterOfs3[j].x = LetterOfs3[j].y = 28.0f + mes->pos.y;
            HuSprScaleSet(mes->grpId[0], j, mes->scale.x, mes->scale.y);
        } else {
            x = GetGMesOfsX(mes, 2, j, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 2, j, 1.0f);
            LetterOfs3[j].x = LetterOfs3[j].y = 84.0f + mes->pos.y;
            LetterScale = 1.0f;
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], j, x, y);
        HuSprPriSet(mes->grpId[0], j, 5);
        LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
    }
    LetterLayerNum = 1;
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* GMesExec animates Battle letters each frame: start timeouts fade,
 * while finish letters gather and orbit away. */
BOOL GMesMgBattleExec(GAMEMES *mes)
{
    s16 i;
    s16 k;
    float x;
    float y;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    if(mes->time > 0 && mes->time % 8 == 0) {
                        if(++LetterLayerNum > mes->charNum) {
                            LetterLayerNum = mes->charNum;
                        }
                    }
                    for(i=0; i<LetterLayerNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, 1.0f);
                        y = 28.0f + 2.0f * mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        if(mes->time <= 10.0f + (i * 8)) {
                            LetterAngle2[i].x += 9.0f;
                            if(LetterAngle2[i].x >= 90.0f) {
                                LetterAngle2[i].x = 90.0f;
                            }
                            y -= (y - 168.0f) * sind(LetterAngle2[i].x);
                        } else {
                            LetterAngle2[i].y += 9.0f;
                            y = (28.0f + 2.0f * mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f)) -
                                (28.0f + 2.0f * mes->pos.y - 168.0f);
                            if(LetterAngle2[i].y >= 90.0f) {
                                LetterAngle2[i].y = 90.0f;
                            }
                            LetterOfs3[i].x = (LetterOfs3[i].y - (28.0f + 2.0f * mes->pos.y - 168.0f)) *
                                              sind(LetterAngle2[i].y);
                            y -= LetterOfs3[i].x;
                        }
                        HuSprPosSet(mes->grpId[0], i, x, y);
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    k = mes->time - 50;
                    if(k <= 8) {
                        for(i=0; i<mes->charNum; i++) {
                            x = GetGMesOfsX(mes, 2, i, 1.0f);
                            y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                            LetterAngle2[i].x += 9.0f;
                            if(LetterAngle2[i].x >= 90.0f) {
                                LetterAngle2[i].x = 90.0f;
                            }
                            LetterOfs3[i].x = (LetterOfs3[i].y - y) * sind(LetterAngle2[i].x);
                            y += LetterOfs3[i].x;
                            HuSprPosSet(mes->grpId[0], i, x, y);
                        }
                    }
                    if(k > 8) {
                        if(k % 8 == 0) {
                            if(++LetterLayerNum > mes->charNum) {
                                LetterLayerNum = mes->charNum;
                            }
                        }
                        for(i=0; i<LetterLayerNum; i++) {
                            if(k >= 10.0f + (i * 4)) {
                                x = GetGMesOfsX(mes, 2, i, 1.0f);
                                y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                                LetterAngle2[i].y += 9.0f;
                                if(LetterAngle2[i].y >= 90.0f) {
                                    LetterAngle2[i].y = 90.0f;
                                }
                                LetterOfs3[i].x = (168.0f + LetterOfs3[i].y) * sind(LetterAngle2[i].y);
                                y += 168.0f;
                                y -= LetterOfs3[i].x;
                                HuSprPosSet(mes->grpId[0], i, x, y);
                            }
                        }
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl for the Koopa minigame message. */
BOOL GMesMgKoopaInit(GAMEMES *mes, va_list args)
{
    s16 j;
    u32 mesId;
    GMESID strMes;
    float x;
    float y;
    float radius;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    mesId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                    : GMES_MESS_MINIGAME_FINISH;
    /* Creation fills the message's sprites and character count;
     * the returned group slot is unused. */
    strMes = GMesStrWinCreate(mes, mesId);
    for(j=0; j<mes->charNum; j++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            LetterScale = 0.0f;
            LetterOfs[j].x = LetterOfs[j].y = 0.0f;
            radius = 56.0f * LetterScale;
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            x = GetGMesOfsX(mes, 0, j, LetterScale);
            y = -28.0f;
            LetterAngle2[j].x = (360.0f / mes->charNum) * j;
            x += radius * cosd(LetterAngle2[j].x);
            y += radius * sind(LetterAngle2[j].x);
            HuSprScaleSet(mes->grpId[0], j, mes->scale.x * LetterScale, mes->scale.y * LetterScale);
        } else {
            LetterScale = 0.0f;
            LetterOfs[j].x = LetterOfs[j].y = 0.0f;
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterOfs[j].y = (360.0f / mes->charNum) * j;
            x = GetGMesOfsX(mes, 0, j, LetterScale);
            y = mes->pos.y + GetGMesOfsY(mes, 2, j, 1.0f);
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], j, x, y);
        HuSprPriSet(mes->grpId[0], j, 5);
    }
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* GMesExec calls this each frame to slide Koopa letters into and out of the message line. */
BOOL GMesMgKoopaExec(GAMEMES *mes)
{
    s16 i;
    float x;
    float y;
    float radius;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    for(i=0; i<mes->charNum; i++) {
                        if(LetterAngle2[i].x >= -440.0f) {
                            LetterOfs[i].x += 90.0f / 60.0f;
                            if(LetterOfs[i].x >= 90.0f) {
                                LetterOfs[i].x = 90.0f;
                            }
                            LetterAngle2[i].y += 90.0f / 60.0f;
                            if(LetterAngle2[i].y >= 90.0f) {
                                LetterAngle2[i].y = 90.0f;
                            }
                            LetterScale = sind(LetterAngle2[i].y);
                            radius = mes->pos.x - GetGMesOfsX(mes, 0, 0, LetterScale);
                            x = mes->pos.x;
                            y = (mes->pos.y - -28.0f) * sind(LetterOfs[i].x);
                            LetterAngle2[i].x -= 24.0f;
                            x += radius * cosd(LetterAngle2[i].x);
                            y += radius * sind(LetterAngle2[i].x);
                            LetterOfs2[i].x = x;
                            LetterOfs3[i].x = y;
                            HuSprPosSet(mes->grpId[0], i, x, y);
                            HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                          mes->scale.y * LetterScale);
                        } else {
                            LetterAngle2[i].y += 90.0f / 60.0f;
                            if(LetterAngle2[i].y >= 90.0f) {
                                LetterAngle2[i].y = 90.0f;
                            }
                            LetterScale = sind(LetterAngle2[i].y);
                            LetterOfs[i].y += 18.0f;
                            if(LetterOfs[i].y >= 90.0f) {
                                LetterOfs[i].y = 90.0f;
                            }
                            x = LetterOfs2[i].x +
                                (GetGMesOfsX(mes, 0, i, LetterScale) - LetterOfs2[i].x) * sind(LetterOfs[i].y);
                            y = LetterOfs3[i].x +
                                ((mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f)) - LetterOfs3[i].x) * sind(LetterOfs[i].y);
                            HuSprPosSet(mes->grpId[0], i, x, y);
                            HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                          mes->scale.y * LetterScale);
                        }
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    for(i=0; i<mes->charNum; i++) {
                        LetterOfs[i].x += 90.0f / 70.0f;
                        if(LetterOfs[i].x >= 90.0f) {
                            LetterOfs[i].x = 90.0f;
                        }
                        LetterAngle2[i].y += 2.25f;
                        if(LetterAngle2[i].y >= 90.0f) {
                            LetterAngle2[i].y = 90.0f;
                        }
                        LetterScale = cosd(LetterAngle2[i].y);
                        radius = mes->pos.x - GetGMesOfsX(mes, 2, 0, LetterScale);
                        y = mes->pos.y + ((-56.0f - mes->pos.y) + GetGMesOfsY(mes, 2, i, 1.0f)) * sind(LetterOfs[i].x);
                        LetterAngle2[i].x += 3.0f;
                        LetterOfs[i].y += 15.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        if(mes->time - 50 <= 70.0f) {
                            x = GetGMesOfsX(mes, 2, i, 1.0f) +
                                ((mes->pos.x + radius * cosd(LetterOfs[i].y)) - GetGMesOfsX(mes, 2, i, 1.0f)) *
                                    sind(LetterAngle2[i].x);
                            y += ((mes->pos.y + radius * sind(LetterOfs[i].y)) - mes->pos.y) *
                                 sind(LetterAngle2[i].x);
                        }
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl for the Rare minigame message. */
BOOL GMesMgRareInit(GAMEMES *mes, va_list args)
{
    s16 j;
    u32 mesId;
    GMESID strMes;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    mesId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                    : GMES_MESS_MINIGAME_FINISH;
    /* Creation fills the message's sprites and character count;
     * the returned group slot is unused. */
    strMes = GMesStrWinCreate(mes, mesId);
    for(j=0; j<mes->charNum; j++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = GetGMesOfsX(mes, 0, 2, 1.0f);
            y = 3.0f * mes->pos.y + GetGMesOfsY(mes, 0, j, 1.0f);
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterOfs[j].x = LetterOfs[j].y = 0.0f;
            LetterScale = 1.0f;
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        } else {
            x = GetGMesOfsX(mes, 2, j, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 2, j, 1.0f);
            LetterOfs[j].x = LetterOfs[j].y = 0.0f;
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterScale = 0.0f;
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], j, x, y);
        HuSprPriSet(mes->grpId[0], j, j);
    }
    LetterLayerNum = 1;
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* GMesExec calls this each frame to roll Rare minigame letters into and away from the line. */
BOOL GMesMgRareExec(GAMEMES *mes)
{
    s16 i;
    float x;
    float y;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, 2, 1.0f);
                        y = 3.0f * mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        if(mes->time >= 30.0f) {
                            x = x + (GetGMesOfsX(mes, 0, i, 1.0f) - x) * sind(LetterAngle2[i].x);
                            LetterAngle2[i].x += 4.5f;
                            if(LetterAngle2[i].x >= 90.0f) {
                                LetterAngle2[i].x = 90.0f;
                            }
                        }
                        LetterAngle2[i].y += 1.8f;
                        if(LetterAngle2[i].y >= 90.0f) {
                            LetterAngle2[i].y = 90.0f;
                        }
                        y = y + (mes->pos.y - y) * sind(LetterAngle2[i].y);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, 1.0f);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        LetterAngle2[i].x += 9.0f;
                        LetterAngle2[i].y += 1.8f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        if(LetterAngle2[i].y >= 90.0f) {
                            LetterAngle2[i].y = 90.0f;
                        }
                        x = x + (GetGMesOfsX(mes, 2, 3, 1.0f) - x) * sind(LetterAngle2[i].x);
                        y = y + (-mes->pos.y - y) * sind(LetterAngle2[i].y);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl for the Kettou minigame message. */
BOOL GMesMgKettouInit(GAMEMES *mes, va_list args)
{
    s16 j;
    u32 mesId;
    GMESID strMes;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    mesId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                    : GMES_MESS_MINIGAME_FINISH;
    /* Creation fills the message's sprites and character count;
     * the returned group slot is unused. */
    strMes = GMesStrWinCreate(mes, mesId);
    for(j=0; j<mes->charNum; j++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = 28.0f + 2.0f * mes->pos.x;
            y = mes->pos.y + GetGMesOfsY(mes, 0, j, 1.0f);
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterOfs[j].x = LetterOfs[j].y = 0.0f;
            LetterScale = 1.0f;
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        } else {
            x = GetGMesOfsX(mes, 2, j, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 2, j, 1.0f);
            LetterOfs[j].x = LetterOfs[j].y = 0.0f;
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterScale = 0.0f;
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], j, x, y);
        HuSprPriSet(mes->grpId[0], j, j);
    }
    LetterLayerNum = 1;
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* GMesExec calls this each frame to bring the center Kettou letter forward during the reveal. */
BOOL GMesMgKettouExec(GAMEMES *mes)
{
    s16 i;
    s16 k;
    float x;
    float y;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    if(mes->time > 0 && mes->time % 4 == 0) {
                        if(++LetterLayerNum > mes->charNum) {
                            LetterLayerNum = mes->charNum;
                        }
                    }
                    if(LetterAngle2[mes->charNum - 1].x < 90.0f) {
                        for(i=0; i<LetterLayerNum; i++) {
                            LetterAngle2[i].x += 4.5f;
                            if(LetterAngle2[i].x >= 90.0f) {
                                LetterAngle2[i].x = 90.0f;
                            }
                            x = 28.0f + 2.0f * mes->pos.x;
                            x = x + (GetGMesOfsX(mes, 0, 0, 1.0f) - (28.0f + 2.0f * mes->pos.x)) *
                                    sind(LetterAngle2[i].x);
                            y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                            y = y + ((mes->pos.y - 112.0f) - mes->pos.y) * sind(2.0f * LetterAngle2[i].x);
                            HuSprPosSet(mes->grpId[0], i, x, y);
                        }
                    } else {
                        for(i=0; i<mes->charNum; i++) {
                            LetterAngle2[i].y += 6.0f;
                            if(LetterAngle2[i].y >= 90.0f) {
                                LetterAngle2[i].y = 90.0f;
                            }
                            x = GetGMesOfsX(mes, 0, 0, 1.0f) +
                                sind(LetterAngle2[i].y) * (GetGMesOfsX(mes, 0, i, 1.0f) - GetGMesOfsX(mes, 0, 0, 1.0f));
                            y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                            HuSprPosSet(mes->grpId[0], i, x, y);
                        }
                    }
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    k = mes->time - 50;
                    if(LetterAngle2[0].x < 90.0f) {
                        for(i=0; i<mes->charNum; i++) {
                            LetterAngle2[i].x += 9.0f;
                            if(LetterAngle2[i].x >= 90.0f) {
                                LetterAngle2[i].x = 90.0f;
                            }
                            x = GetGMesOfsX(mes, 2, i, 1.0f) +
                                sind(LetterAngle2[i].x) * (GetGMesOfsX(mes, 2, 0, 1.0f) - GetGMesOfsX(mes, 2, i, 1.0f));
                            y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                            HuSprPosSet(mes->grpId[0], i, x, y);
                        }
                    } else {
                        for(i=mes->charNum-1; i>=0; i--) {
                            if(k >= 10.0f + ((mes->charNum - i) * 4)) {
                                LetterAngle2[i].y += 2.25;
                                if(LetterAngle2[i].y >= 90.0f) {
                                    LetterAngle2[i].y = 90.0f;
                                }
                                x = GetGMesOfsX(mes, 2, 0, 1.0f);
                                x += (3.0f * mes->pos.x - GetGMesOfsX(mes, 2, 0, 1.0f)) * sind(LetterAngle2[i].y);
                                y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                                y = y + ((mes->pos.y - 112.0f) - mes->pos.y) * sind(2.0f * LetterAngle2[i].y);
                                HuSprPosSet(mes->grpId[0], i, x, y);
                            }
                        }
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl for the Donkey minigame message. */
BOOL GMesMgDonkeyInit(GAMEMES *mes, va_list args)
{
    s16 j;
    u32 mesId;
    GMESID strMes;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    mesId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                    : GMES_MESS_MINIGAME_FINISH;
    /* Creation fills the message's sprites and character count;
     * the returned group slot is unused. */
    strMes = GMesStrWinCreate(mes, mesId);
    for(j=0; j<mes->charNum; j++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = GetGMesOfsX(mes, 0, j, 1.0f);
            y = -28.0f + GetGMesOfsY(mes, 0, j, 1.0f);
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterOfs3[j].x = LetterOfs3[j].y = 28.0f + mes->pos.y;
            HuSprScaleSet(mes->grpId[0], j, mes->scale.x, mes->scale.y);
        } else {
            x = GetGMesOfsX(mes, 0, j, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 2, j, 1.0f);
            LetterAngle2[j].x = LetterAngle2[j].y = 0.0f;
            LetterScale = 0.0f;
            HuSprScaleSet(mes->grpId[0], j, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], j, x, y);
        HuSprPriSet(mes->grpId[0], j, 5);
    }
    LetterLayerNum = 1;
    LetterTime = 0;
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* GMesExec calls this each frame as Donkey message letters enter, pulse, and leave. */
BOOL GMesMgDonkeyExec(GAMEMES *mes)
{
    s16 i;
    s16 k;
    float x;
    float y;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    if(mes->time > 0 && mes->time % 8 == 0) {
                        if(++LetterLayerNum > mes->charNum) {
                            LetterLayerNum = mes->charNum;
                        }
                    }
                }
                for(i=0; i<LetterLayerNum; i++) {
                    if(mes->time <= 10.0f + (i * 8)) {
                        x = GetGMesOfsX(mes, 0, i, 1.0f);
                        y = -28.0f;
                        LetterAngle2[i].x += 9.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        y = y + ((mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f)) - y) * sind(LetterAngle2[i].x);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                    }
                    LetterAngle2[i].y += 30.0f;
                    if(LetterAngle2[i].y >= 810.0f) {
                        LetterAngle2[i].y = 810.0f;
                    }
                    LetterScale = sind(LetterAngle2[i].y);
                    HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale, mes->scale.y);
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    k = mes->time - 50;
                    if(k > 0 && k % 8 == 0) {
                        if(++LetterLayerNum > mes->charNum) {
                            LetterLayerNum = mes->charNum;
                        }
                    }
                    for(i=0; i<LetterLayerNum; i++) {
                        if(k >= 10.0f + (i * 8)) {
                            x = GetGMesOfsX(mes, 2, i, 1.0f);
                            y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                            LetterAngle2[i].x += 9.0f;
                            if(LetterAngle2[i].x >= 90.0f) {
                                LetterAngle2[i].x = 90.0f;
                            }
                            y = y + ((28.0f + 2.0f * mes->pos.y) - y) * sind(LetterAngle2[i].x);
                            HuSprPosSet(mes->grpId[0], i, x, y);
                        } else if(k >= i * 4) {
                            LetterAngle2[i].y += 30.0f;
                            LetterScale = sind(LetterAngle2[i].y);
                            HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale, mes->scale.y);
                        }
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl for the layered minigame message,
 * which can contain up to 15 characters. */
BOOL GMesMgSdInit(GAMEMES *mes, va_list args)
{
    s16 i;
    u32 messageId;
    GMESID spriteGroupSlot;
    float x;
    float y;

    mes->subMode = va_arg(args, int);
    if(mes->subMode == GMES_MG_TYPE_DRAW) {
        GMesMgDrawInit(mes, args);
        return TRUE;
    }
    mes->mesMode = 1;
    mes->angle = 0;
    messageId = (mes->subMode == GMES_MG_TYPE_START) ? GMES_MESS_MINIGAME_START
                                                        : GMES_MESS_MINIGAME_FINISH;
    /* Creation sets up the message sprites; this path does not use the returned group slot. */
    spriteGroupSlot = GMesStrWinCreate(mes, messageId);
    for(i=0; i<mes->charNum; i++) {
        if(mes->subMode == GMES_MG_TYPE_START) {
            x = GetGMesOfsX(mes, 0, i, 1.0f);
            y = -28.0f;
            LetterAngle2[i].x = LetterAngle2[i].y = 0.0f;
            LetterScale = -1.0f;
            LetterOfs3[i].x = LetterOfs3[i].y = 28.0f + (mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f));
            HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale, mes->scale.y);
        } else {
            LetterOfs[i].x = LetterOfs[i].y = 0.0f;
            LetterAngle2[i].x = LetterAngle2[i].y = 0.0f;
            x = GetGMesOfsX(mes, 0, i, 1.0f);
            LetterOfs[i].y = y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
            LetterScale = 0.0f;
            HuSprScaleSet(mes->grpId[0], i, LetterScale, LetterScale);
        }
        HuSprPosSet(mes->grpId[0], i, x, y);
        HuSprPriSet(mes->grpId[0], i, 5);
    }
    LetterLayerNum = 1;
    LetterTime = 0;
    GMesPauseEnable(FALSE);
    return TRUE;
}

/* GMesExec calls this each frame to reveal or dismiss the layered minigame text. */
BOOL GMesMgSdExec(GAMEMES *mes)
{
    s16 i;
    s16 k;
    float x;
    float y;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->subMode == GMES_MG_TYPE_START) {
                if(mes->time <= 60) {
                    if(mes->time > 0 && mes->time % 8 == 0) {
                        if(++LetterLayerNum > mes->charNum) {
                            LetterLayerNum = mes->charNum;
                        }
                    }
                }
                for(i=0; i<LetterLayerNum; i++) {
                    x = GetGMesOfsX(mes, 0, i, 1.0f);
                    y = -28.0f;
                    if(mes->time <= 10.0f + (i * 8)) {
                        LetterAngle2[i].x += 9.0f;
                        if(LetterAngle2[i].x >= 90.0f) {
                            LetterAngle2[i].x = 90.0f;
                        }
                        y = y + ((112.0f + (mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f))) - y) *
                                    sind(LetterAngle2[i].x);
                    } else {
                        LetterAngle2[i].y += 9.0f;
                        if(LetterAngle2[i].y >= 90.0f) {
                            LetterAngle2[i].y = 90.0f;
                        }
                        y = 112.0 + (mes->pos.y +
                                     ((mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f)) - (112.0f + mes->pos.y)) *
                                         sind(LetterAngle2[i].y));
                        LetterScale = 1.0f;
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale, mes->scale.y);
                    }
                    HuSprPosSet(mes->grpId[0], i, x, y);
                }
                if(mes->time >= 60) {
                    LetterScale = (sind(9.0f * (mes->time - 60)) * 0.5) + 1.0;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 0, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 0, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 60) {
                    HuAudFXPlay(MSM_SE_CMN_READY_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time == 80) {
                    mes->stat |= GMES_STAT_TIMEEND;
                    GMesEnd();
                }
                if(mes->time >= 80) {
                    mes->mesMode = 0;
                    mes->timeMax = 110;
                }
            } else {
                if(mes->time <= 20) {
                    LetterScale = sind(4.5f * mes->time);
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, LetterScale);
                        y = mes->pos.y + GetGMesOfsY(mes, 2, i, 1.0f);
                        HuSprPosSet(mes->grpId[0], i, x, y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale,
                                      mes->scale.y * LetterScale);
                    }
                }
                if(mes->time == 20) {
                    if(mes->subMode == GMES_MG_TYPE_FINISH) {
                        HuAudFXPlay(MSM_SE_CMN_START_BANNER);
                    } else {
                        HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                    }
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 50) {
                    k = mes->time - 50;
                    for(i=0; i<mes->charNum; i++) {
                        x = GetGMesOfsX(mes, 2, i, 1.0f);
                        if(k >= 20.0f) {
                            LetterOfs[i].x += 1.0f;
                            if(i % 2 == 0) {
                                y = (LetterOfs[i].y -= LetterOfs[i].x);
                            } else {
                                y = (LetterOfs[i].y += LetterOfs[i].x);
                            }
                            HuSprPosSet(mes->grpId[0], i, x, y);
                        }
                        LetterAngle2[i].x += 5.0f;
                        LetterAngle2[i].y += LetterAngle2[i].x;
                        LetterScale = sind(LetterAngle2[i].y);
                        HuSprScaleSet(mes->grpId[0], i, mes->scale.x * LetterScale, mes->scale.y);
                    }
                }
                if(mes->time >= 120) {
                    mes->mesMode = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
            }
            break;

        case -1:
            mes->angle += 0.1f*GMesVWait;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprTPLvlSet(mes->grpId[0], i, LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        if(mes->subMode == GMES_MG_TYPE_START) {
            GMesPauseEnable(TRUE);
        }
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl to build the draw message layers. */
BOOL GMesMgDrawInit(GAMEMES *mes, va_list args)
{
    s16 i;
    s16 j;
    float x;
    float y;
    float scale;
    GMESID strMes;

    /* Ignore args and force the draw submode and message type,
     * including requests delegated by another initializer. */
    mes->subMode = GMES_MG_TYPE_DRAW;
    mes->mesNo = GMES_MES_MG_DRAW;
    mes->mesMode = 1;
    mes->angle = 0;
    for(j=0; j<15; j++) {
        GMesDrawArg[j] = 0;
        for(i=0; i<6; i++) {
            GMesDrawTime[j][i] = 0;
            GMesDrawLetterY[j][i] = mes->pos.y;
        }
    }
    LetterScale = 0;
    DrawLetterNum[0] = 1;
    DrawLetterNum[1] = 0;
    for(i=0; i<6; i++) {
        if(i == 0) {
            strMes = GMesStrWinCreate(mes, GMES_MESS_DRAW);
        } else {
            strMes = GMesStrCopy(mes, (s16)(int)strMes);
        }
        for(j=0; j<mes->charNum; j++) {
            x = GetGMesOfsX(mes, 1, j, 1.0f);
            y = mes->pos.y + GetGMesOfsY(mes, 1, j, 1.0f);
            if(i == 0) {
                SdMesSprPosX[j] = x;
                SdMesSprPosY[j] = y;
            }
            HuSprPosSet(mes->grpId[i], j, x, y);
            HuSprPriSet(mes->grpId[i], j, 5+i);
            HuSprTPLvlSet(mes->grpId[i], j, 1.0f/(i+1));
            if(mes->charNum <= 6) {
                scale = 1.0f;
            } else {
                scale = 6.0f/mes->charNum;
            }
            /* Replace horizontal scale after positioning this glyph;
             * subsequent glyph positions use the fitted scale. */
            mes->scale.x = scale;
            if(i == 0) {
                HuSprScaleSet(mes->grpId[i], j, 0, 0);
            } else {
                HuSprScaleSet(mes->grpId[i], j, mes->scale.x, mes->scale.y);
                HuSprDispOff(mes->grpId[i], j);
            }
        }
    }
    return TRUE;
}

/* GMesExec calls this each frame to animate the draw text and its trailing copies. */
BOOL GMesMgDrawExec(GAMEMES *mes)
{
    s16 i;
    s16 j;
    s16 k;
    float x;
    float y;
    float t;

    mes->time += GMesVWait;
    switch(mes->mesMode) {
        case 1:
            if(mes->time <= 20) {
                LetterScale = sind(mes->time*4.5f);
                for(j=0; j<mes->charNum; j++) {
                    x = GetGMesOfsX(mes, 1, j, LetterScale);
                    y = mes->pos.y + GetGMesOfsY(mes, 1, j, 1.0f);
                    HuSprPosSet(mes->grpId[0], j, x, y);
                    HuSprScaleSet(mes->grpId[0], j, mes->scale.x * LetterScale,
                                  mes->scale.y * LetterScale);
                }
            }
            if(mes->time == 20) {
                HuAudFXPlay(MSM_SE_CMN_FINISH_BANNER);
                mes->stat |= GMES_STAT_FXPLAY;
            }
            if(mes->time >= 140) {
                for(i=0; i<6; i++) {
                    for(j=0; j<DrawLetterNum[0]; j++) {
                        GMesDrawTime[j][i]++;
                        x = GetGMesOfsX(mes, 1, j, 1.0f);
                        if(i == 0) {
                            t = GMesDrawTime[j][i];
                            y = mes->pos.y + GetGMesOfsY(mes, 1, j, 1.0f) - ((36.0f*t)-(1.8f*t*t));
                            for(k=5; k>0; k--) {
                                GMesDrawLetterY[j][k] = GMesDrawLetterY[j][k-1];
                            }
                            GMesDrawLetterY[j][0] = y;
                        } else {
                            y = GMesDrawLetterY[j][i];
                        }
                        HuSprPosSet(mes->grpId[i], j, x, y);
                        HuSprDispOn(mes->grpId[i], j);
                        GMesDrawLetterY[j][i] = y;
                    }
                }
                if(DrawLetterNum[0] < mes->charNum && ++DrawLetterNum[1] == 10) {
                    DrawLetterNum[0]++;
                    DrawLetterNum[1] = 0;
                }
            }
            if(mes->time >= 210) {
                mes->mesMode = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl to format a supplied score or time;
 * overlay 0x6B instead loads that subgame's saved record. */
BOOL GMesMgRecordInit(GAMEMES *mes, va_list args)
{
    s16 no;
    int num;
    s16 i;
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    ANIMDATA *animP;
    s16 x;
    int spaceB;
    int spaceA;
    s16 separatorNo[2];

    RecordValue = va_arg(args, int);
    mes->mesMode = 1;
    mes->angle = 0;
    switch(omcurovl) {
        case 0x0A:
        case 0x0C:
        case 0x12:
        case 0x14:
        case 0x27:
        case 0x29:
        case 0x2D:
        case 0x2F:
        case 0x38:
        case 0x3C:
        case 0x43:
            RecordType = 2;
            num = 0;
            break;

        case 0x2E:
        case 0x3D:
            RecordType = -2;
            num = 2;
            break;

        case 0x51:
            RecordType = 0;
            num = 0;
            break;

        default:
            RecordType = -1;
            num = 0;
            break;
    }
    grpId = mes->grpId[0] = HuSprGrpCreate(num+10);
    animP = HuSprAnimRead(GMesDataRead(0x2E0000 + 3));
    sprId = HuSprCreate(animP, 2, 0);
    HuSprGrpMemberSet(grpId, 0, sprId);
    HuSprPosSet(grpId, 0, 0, -32);
    animP = HuSprAnimRead(GMesDataRead(0x2E0000 + 4));
    sprId = HuSprCreate(animP, 2, 0);
    HuSprGrpMemberSet(grpId, 1, sprId);
    animP = HuSprAnimRead(GMesDataRead(0x2E0000 + 5));
    for(i=2; i<10; i++) {
        sprId = HuSprCreate(animP, 2, 0);
        HuSprGrpMemberSet(grpId, i, sprId);
    }
    if(RecordType == 1 || RecordType == -2) {
        animP = HuSprAnimRead(GMesDataRead(0x2E0000 + 7));
        sprId = HuSprCreate(animP, 2, 0);
        HuSprGrpMemberSet(grpId, 10, sprId);
    }
    if(RecordType == -2) {
        animP = HuSprAnimRead(GMesDataRead(0x2E0000 + 5));
        sprId = HuSprCreate(animP, 2, 12);
        HuSprGrpMemberSet(grpId, 11, sprId);
    }
    /* Integer records cap at 999999; both formatting paths consume
     * RecordValue while extracting digits. */
    if(RecordType < 2) {
        no = 0;
        if(RecordValue > GMES_RECORD_VALUE_MAX) {
            RecordValue = GMES_RECORD_VALUE_MAX;
        }
        if(RecordValue < 0) {
            RecordValue = 0;
        }
        num = RecordValue/GMES_RECORD_HUNDRED_THOUSANDS;
        if(num != 0) {
            HuSprBankSet(grpId, no+2, num);
            RecordValue -= num*GMES_RECORD_HUNDRED_THOUSANDS;
            no += 1;
        }
        num = RecordValue/10000;
        if(num != 0 || no != 0) {
            HuSprBankSet(grpId, no+2, num);
            RecordValue -= num*10000;
            no += 1;
        }
        num = RecordValue/1000;
        if(num != 0 || no != 0) {
            HuSprBankSet(grpId, no+2, num);
            RecordValue -= num*1000;
            no += 1;
        }
        num = RecordValue/100;
        if(num != 0 || no != 0) {
            HuSprBankSet(grpId, no+2, num);
            RecordValue -= num*100;
            no += 1;
        }
        num = RecordValue/10;
        if(num != 0 || no != 0) {
            HuSprBankSet(grpId, no+2, num);
            RecordValue -= num*10;
            no += 1;
        }
        num = RecordValue;
        HuSprBankSet(grpId, no+2, num);
        no += 1;
        for(i=no; i<8; i++) {
            HuSprAttrSet(grpId, i+2, 4);
        }
        if(RecordType == -2) {
            spaceA = (no == 5) ? 3 : 2;
            spaceB = 10;
            HuSprPosSet(grpId, 11, (no == 5) ? 40 : 18, 32);
            num = 20;
            HuSprPosSet(grpId, 10, (-((no*44)+56)/2)+56+(no*44)+num+spaceB, 32);
            HuSprPosSet(grpId, 1, (-((no*44)+56)/2)+28-num-spaceB, 32);
            for(i=0; i<no; i++) {
                if(i < spaceA) {
                    HuSprPosSet(grpId, i+2, (-((no*44)+56)/2)+78+(i*44)-num-spaceB, 32);
                } else {
                    HuSprPosSet(grpId, i+2, (-((no*44)+56)/2)+78+(i*44)-num+spaceB, 32);
                }
            }
        } else {
            if(RecordType == 1) {
                num = 20;
                HuSprPosSet(grpId, 10, (-((no*44)+56)/2)+56+(no*44)+num, 32);
            } else {
                num = 0;
            }
            HuSprPosSet(grpId, 1, (-((no*44)+56)/2)+28-num, 32);
            for(i=0; i<no; i++) {
                HuSprPosSet(grpId, i+2, (-((no*44)+56)/2)+78+(i*44)-num, 32);
                if(RecordType == -1) {
                    HuSprAttrSet(grpId, i+2, 4);
                }
            }
        }
    } else if(RecordType == 2) {
        no = 0;
        /* Interpret the record as 60-Hz frames and extract minutes, seconds,
         * and truncated hundredths. */
        num = RecordValue/36000;
        if(num != 0) {
            HuSprBankSet(grpId, no+2, num);
            RecordValue -= num*36000;
            no += 1;
        }
        num = RecordValue/3600;
        HuSprBankSet(grpId, no+2, num);
        RecordValue -= num*3600;
        no += 1;

        HuSprBankSet(grpId, no+2, 11);
        separatorNo[0] = no++;

        num = RecordValue/600;
        HuSprBankSet(grpId, no+2, num);
        RecordValue -= num*600;
        no += 1;

        num = RecordValue/60;
        HuSprBankSet(grpId, no+2, num);
        RecordValue -= num*60;
        no += 1;

        HuSprBankSet(grpId, no+2, 10);
        separatorNo[1] = no++;

        RecordValue = (100.0f/60.0f)*(float)RecordValue;

        num = RecordValue/10;
        HuSprBankSet(grpId, no+2, num);
        RecordValue -= num*10;
        no += 1;

        num = RecordValue;
        HuSprBankSet(grpId, no+2, num);
        no += 1;
        for(i=no; i<8; i++) {
            HuSprAttrSet(grpId, i+2, 4);
        }
        HuSprPosSet(grpId, 1, (-((no*44)+47)/2)+28, 32);
        for(x=(-((no*44)+47)/2)+78, i=0; i<no; i++) {
            HuSprPosSet(grpId, i+2, x, 32);
            if(separatorNo[0] == i) {
                x += 26;
            } else if(separatorNo[1] == i) {
                x += 40;
            } else {
                x += 44;
            }
        }
    }
    HuSprGrpScaleSet(grpId, 0, 0);
    return TRUE;
}

/* GMesExec animates and closes the record display; practice mode marks it ended
 * and removes its sprites immediately. */
BOOL GMesMgRecordExec(GAMEMES *mes)
{
    if(!_CheckFlag(0x10010)) {
        mes->time += GMesVWait;
        if(mes->time >= mes->timeMax && mes->mesMode == 0) {
            mes->stat |= GMES_STAT_TIMEEND;
            mes->mesMode = -1;
            mes->angle = 0;
        }
        switch(mes->mesMode) {
            case 1:
                if(mes->time <= 20) {
                    LetterScale = sind(mes->time*4.5f);
                    /* The reveal fixes this group's position at (288, 240), ignoring mes->pos. */
                    HuSprGrpPosSet(mes->grpId[0], 288, 240);
                    HuSprGrpScaleSet(mes->grpId[0], mes->scale.x * LetterScale,
                                     mes->scale.y * LetterScale);
                }
                if(mes->time == 20) {
                    HuAudFXPlay(MSM_SE_CMN_RECORD_BANNER);
                    mes->stat |= GMES_STAT_FXPLAY;
                }
                if(mes->time >= 100) {
                    mes->mesMode = 0;
                    mes->timeMax = 140;
                }
                break;

            case -1:
                mes->angle += 0.1f*GMesVWait;
                LetterTPLvl = 1.0f-mes->angle;
                if(LetterTPLvl <= 0.0f) {
                    LetterTPLvl = 0;
                }
                HuSprGrpTPLvlSet(mes->grpId[0], LetterTPLvl);
                LetterScale = 1.0f-mes->angle;
                if(LetterScale <= 0.0f) {
                    LetterScale = 0;
                    mes->stat |= GMES_STAT_KILL;
                }
                HuSprGrpScaleSet(mes->grpId[0], mes->scale.x * LetterScale,
                                 mes->scale.y * LetterScale);
                break;
        }
    } else {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->stat |= GMES_STAT_KILL;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        return FALSE;
    }
    return TRUE;
}

/* GMesCreate selects this initializer from GMesTbl to build the winner name display. */
static char *WinCharNameTbl[18 * 6] = {
    "\xCF\xD8\xB5", WINNER_NAME_REPEAT("MARIO"),
    "\xD9\xB2\xB0\xBC\xDE", WINNER_NAME_REPEAT("LUIGI"),
    "\xCB\xDF\xB0\xC1", WINNER_NAME_REPEAT("PEACH"),
    "\xD6\xAF\xBC\xB0", WINNER_NAME_REPEAT("YOSHI"),
    "\xDC\xD8\xB5", WINNER_NAME_REPEAT("WARIO"),
    "\xC3\xDE\xB2\xBC\xDE\xB0", WINNER_NAME_REPEAT("DAISY"),
    "\xDC\xD9\xB2\xB0\xBC\xDE", WINNER_NAME_REPEAT("WALUIGI"),
    "\xB7\xC9\xCB\xDF\xB5", WINNER_NAME_REPEAT("TOAD"),
    "\xC3\xDA\xBB", "BOO", "BUU HUU", "BOO", "BOO", "BOO",
    "\xB7\xC9\xCB\xDF\xBA", WINNER_NAME_REPEAT("TOADETTE"),
    "\xB7\xAC\xBB\xD8\xDD", "BIRDO", "CATHERINE", "CATHERINE", "CATHERINE", "CATHERINE",
    "\xB6\xDB\xDD", "DRY BONES", "KARON", "KARON", "KARON", "KARON",
    WINNER_KID_JP "R", "RED K.KID", "M.BOWSER R", "MINI B.ROUGE", "MINI B.ROSSO", "MINI B.ROJO",
    WINNER_KID_JP "G", "GREEN K.KID", "M.BOWSER G", "MINI B.VERT", "MINI B.VERDE", "MINI B.VERDE",
    WINNER_KID_JP "B", "BLUE K.KID", "M.BOWSER B", "MINI B.BLEU", "MINI B.BLU", "MINI B.AZUL",
    WINNER_KID_JP, "KOOPA KID", "MINI BOWSER", "MINI BOWSER", "MINI BOWSER", "MINI BOWSER",
    "\xC4\xDE\xDD\xB7\xB0", "DK", "DONKEY KONG\0", "DK", "DK", "DK",
    "\xB8\xAF\xCA\xDF", WINNER_NAME_REPEAT("BOWSER")
};

static int WinCharNameFlagTbl[18 * 6] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x30, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x30, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x30, 0x80, 0x40, 0x40, 0x40,
    0xFF, 0x50, 0x80, 0x40, 0x40, 0x40,
    0xFF, 0x40, 0x80, 0x40, 0x40, 0x40,
    0xFF, 0x50, 0x40, 0x40, 0x40, 0x40,
    0xFF, 0xFF, 0x60, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

static s16 WinOfsTbl[2][8][9][2] = {
    {
        {{0, -35}, {0, 35}},
        {{0, -35}, {-144, 35}, {144, 35}},
        {{0, -105}, {0, 105}, {-144, 0}, {144, 0}},
        {{0, -105}, {-144, 0}, {144, 0}, {-144, 105}, {144, 105}},
        {{0, -105}, {0, 105}, {-144, 35}, {144, 35}, {-144, -35}, {144, -35}},
        {{0, -105}, {-144, 105}, {144, 105}, {-144, 35}, {144, 35}, {-144, -35}, {144, -35}},
        {{0, -105}, {0, 105}, {-144, 35}, {144, 35}, {-144, 0}, {144, 0}, {-144, -35}, {144, -35}},
        {{0, -105}, {-144, 70}, {144, 70}, {-144, 35}, {144, 35}, {-144, 0}, {144, 0}, {-144, -35}, {144, -35}}
    },
    {
        {{144, 0}, {-144, 0}},
        {{0, 35}, {-144, -35}, {144, -35}},
        {{0, 105}, {0, -105}, {-144, 0}, {144, 0}},
        {{0, 105}, {-144, -105}, {144, -105}, {-144, 0}, {144, 0}},
        {{0, 105}, {0, -105}, {-144, -35}, {144, -35}, {-144, 35}, {144, 35}},
        {{0, 105}, {-144, -105}, {144, -105}, {-144, -35}, {144, -35}, {-144, 35}, {144, 35}},
        {{0, 140}, {0, -140}, {-144, -70}, {144, -70}, {-144, 0}, {144, 0}, {-144, 70}, {144, 70}},
        {{0, 140}, {-144, -140}, {144, -140}, {-144, -70}, {144, -70}, {-144, 0}, {144, 0}, {-144, 70}, {144, 70}}
    }
};

BOOL GMesMgWinInit(GAMEMES *mes, va_list args)
{
    int i;
    int charNo;
    int type;
    int nameLen;
    GMESID strMes;
    s16 nameFlag;
    char *nameMes;
    u32 mesId;
    int chars[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
    int charCount = 0;
    float x;
    float y;
    float ofs;
    float scale;

    type = va_arg(args, int);
    /* This condition rejects no value; the consumed type does not select text,
     * which is always the winner message. */
    if(type < 0 && type >= 6) {
        return FALSE;
    }
    mesId = GMES_MESS_WINNER;
    /* The text creators populate grpId and charNum; their returned group slots
     * are assigned but unused here. */
    strMes = GMesStrWinCreate(mes, mesId);
    WinnerMesSprWidth[0] = mes->charNum*56;
    WinnerMesSprNum[0] = mes->charNum;
    if(mes->charNum <= 6) {
        scale = 1.0f;
    } else {
        scale = 6.0f/mes->charNum;
    }
    mes->scale.x = scale;
    for(i=0; i<8; i++) {
        charNo = va_arg(args, int);
        if(charNo >= 0) {
            chars[charCount] = charNo;
            charCount++;
        }
    }
    WinPlayerNum = 0;
    for(i=0; i<8; i++) {
        charNo = chars[i];
        if(charNo < 0) {
            continue;
        }
        WinLanguageNo = (GMesLanguageNo == 0) ? 0
            : (GMesLanguageNo == 1) ? 1
            : (GMesLanguageNo == 2) ? 2
            : (GMesLanguageNo == 3) ? 3
            : (GMesLanguageNo == 4) ? 4
            : 5;
        nameMes = WinCharNameTbl[(charNo*6)+WinLanguageNo];
        nameFlag = 0;
        strMes = GMesStrCreate(mes, nameMes, nameFlag);
        /* Restore the space in these localized names to the layout count;
         * GMesStrCreate counts only their non-space glyphs. */
        if(GMesLanguageNo == 1) {
            if(charNo == 12 || charNo == 13 || charNo == 14 || charNo == 11) {
                mes->charNum++;
            }
        } else if(GMesLanguageNo == 2) {
            if(charNo == 8 || charNo == 12 || charNo == 13 || charNo == 14 || charNo == 15) {
                mes->charNum++;
            }
        } else if(GMesLanguageNo == 3 || GMesLanguageNo == 4 || GMesLanguageNo == 5) {
            if(charNo == 12 || charNo == 13 || charNo == 14) {
                mes->charNum++;
            }
        }
        WinCharNo[WinPlayerNum] = charNo;
        WinPlayerNum++;
        WinnerMesSprWidth[WinPlayerNum] = mes->charNum*56;
        WinnerMesSprNum[WinPlayerNum] = mes->charNum;
    }
    if(WinPlayerNum == 0) {
        return FALSE;
    }
    /* From here charNum counts text groups:
     * the winner heading followed by one group per winner. */
    mes->charNum = WinPlayerNum+1;
    mes->mesMode = 1;
    mes->angle = 0;
    WinTime = 600;
    for(y=0, i=0; i<mes->charNum; i++) {
        if(WinPlayerNum == 1) {
            nameLen = WinnerMesSprWidth[1]/56;
            if(nameLen <= 5) {
                mes->winScale = 1;
                ofs = WinnerMesSprWidth[1];
            } else {
                mes->winScale = 5.0f/nameLen;
                ofs = 280;
            }
            if(i != 0) {
                FixWinCharNameOfs(mes->grpId[i], WinCharNo[i - 1], mes->winScale,
                                 WinnerMesSprWidth[i] / 56);
            }
            x = ofs+WinnerMesSprWidth[0]+32.0f;
            if(i == 0) {
                x = ((576.0f-x)/2)+(x-(WinnerMesSprWidth[0]/2));
            } else {
                x = ((576.0f-x)/2)+(ofs/2);
            }
        } else if(i == 0) {
            x = 288.0f;
        } else if(WinPlayerNum == 3 || WinPlayerNum == 5 || WinPlayerNum == 7) {
            if(WinnerMesSprWidth[i]/56 <= 4) {
                mes->winScale = 1;
            } else {
                mes->winScale = 4.0f/(WinnerMesSprWidth[i]/56);
            }
            if(i != 0) {
                FixWinCharNameOfs(mes->grpId[i], WinCharNo[i - 1], mes->winScale,
                                 WinnerMesSprWidth[i] / 56);
            }
            if(i == 1) {
                x = 288.0f;
            } else if((i%2) == 0) {
                x = 272.0f-((WinnerMesSprWidth[i]*mes->winScale)/2);
                if(WinnerMesSprWidth[i]/56 < 4) {
                    x -= ((4-(WinnerMesSprWidth[i]/56))*56)/2.0f;
                }
            } else {
                x = 304.0f+((WinnerMesSprWidth[i]*mes->winScale)/2);
                if(WinnerMesSprWidth[i]/56 < 4) {
                    x += ((4-(WinnerMesSprWidth[i]/56))*56)/2.0f;
                }
            }
        } else if(WinPlayerNum == 2 || WinPlayerNum == 4 || WinPlayerNum == 6 || WinPlayerNum == 8) {
            if(WinnerMesSprWidth[i]/56 <= 4) {
                mes->winScale = 1;
            } else {
                mes->winScale = 4.0f/(WinnerMesSprWidth[i]/56);
            }
            if(i != 0) {
                FixWinCharNameOfs(mes->grpId[i], WinCharNo[i - 1], mes->winScale,
                                 WinnerMesSprWidth[i] / 56);
            }
            if((i%2) != 0) {
                x = 272.0f-((WinnerMesSprWidth[i]*mes->winScale)/2);
                if(WinnerMesSprWidth[i]/56 < 4) {
                    x -= ((4-(WinnerMesSprWidth[i]/56))*56)/2.0f;
                }
            } else {
                x = 304.0f+((WinnerMesSprWidth[i]*mes->winScale)/2);
                if(WinnerMesSprWidth[i]/56 < 4) {
                    x += ((4-(WinnerMesSprWidth[i]/56))*56)/2.0f;
                }
            }
        }
        WinPosX[i] = x;
        if(WinPlayerNum == 1) {
            switch(omcurovl) {
                case 0x0C: case 0x13: case 0x15: case 0x17: case 0x1F: case 0x3A: case 0x41:
                case 0x53: case 0x5D: case 0x60:
                    WinPosY[i] = 123.0f;
                    break;

                case 0x0A: case 0x11: case 0x14: case 0x19: case 0x1C: case 0x1E: case 0x22:
                case 0x23: case 0x24: case 0x34: case 0x38: case 0x3F: case 0x54: case 0x55:
                case 0x56: case 0x5B:
                    WinPosY[i] =
                        240.0f +
                        WinOfsTbl[(GMesLanguageNo == 3 || GMesLanguageNo == 4) ? 0 : 1]
                                 [WinPlayerNum - 1][i][1];
                    break;

                case 0x07: case 0x08: case 0x09: case 0x0E: case 0x0F: case 0x10: case 0x12:
                case 0x16: case 0x18: case 0x1A: case 0x1B: case 0x1D: case 0x21: case 0x25:
                case 0x26: case 0x33: case 0x39: case 0x3B: case 0x3C: case 0x40: case 0x42:
                case 0x43: case 0x5E:
                    WinPosY[i] = 357.0f;
                    break;

                default:
                    WinPosY[i] =
                        240.0f +
                        WinOfsTbl[(GMesLanguageNo == 3 || GMesLanguageNo == 4) ? 0 : 1]
                                 [WinPlayerNum - 1][i][1];
                    break;
            }
        } else if(WinPlayerNum == 2) {
            switch(omcurovl) {
                case 0x13: case 0x32: case 0x52: case 0x53: case 0x56: case 0x60:
                    WinPosY[i] = 123.0f;
                    if(i == 0) {
                        WinPosY[0] += 70.0f;
                    }
                    break;

                case 0x08: case 0x0D: case 0x10: case 0x11: case 0x17: case 0x28: case 0x29:
                case 0x2A: case 0x2D: case 0x2E: case 0x2F: case 0x30: case 0x54: case 0x55:
                case 0x57: case 0x58: case 0x59: case 0x5D:
                    WinPosY[i] =
                        240.0f +
                        WinOfsTbl[(GMesLanguageNo == 3 || GMesLanguageNo == 4) ? 0 : 1]
                                 [WinPlayerNum - 1][i][1];
                    break;

                case 0x07: case 0x09: case 0x16: case 0x18: case 0x27: case 0x2C: case 0x5E:
                case 0x5F:
                    WinPosY[i] = 357.0f;
                    if(i != 0) {
                        WinPosY[i] -= 70.0f;
                    }
                    break;

                default:
                    WinPosY[i] =
                        240.0f +
                        WinOfsTbl[(GMesLanguageNo == 3 || GMesLanguageNo == 4) ? 0 : 1]
                                 [WinPlayerNum - 1][i][1];
                    break;
            }
        } else {
            WinPosY[i] =
                240.0f +
                WinOfsTbl[(GMesLanguageNo == 3 || GMesLanguageNo == 4) ? 0 : 1]
                         [WinPlayerNum - 1][i][1];
        }
        x = WinPosX[i];
        y = WinPosY[i];
        if(WinPlayerNum == 1) {
            if(GMesLanguageNo == 3 || GMesLanguageNo == 4) {
                if(i == 1) {
                    y += WinTime;
                }
            } else {
                if(i == 1) {
                    x -= WinTime;
                }
            }
        } else if(WinPlayerNum == 2) {
            if(i == 1) {
                x -= WinTime;
            } else if(i == 2) {
                x += WinTime;
            }
        } else if(WinPlayerNum == 3) {
            if(GMesLanguageNo == 3 || GMesLanguageNo == 4) {
                if(i == 1) {
                    y += WinTime;
                } else if(i == 2) {
                    x -= WinTime;
                } else if(i == 3) {
                    x += WinTime;
                }
            } else {
                if(i == 1) {
                    y -= WinTime;
                } else if(i == 2) {
                    x -= WinTime;
                } else if(i == 3) {
                    x += WinTime;
                }
            }
        } else if(WinPlayerNum == 4) {
            if(i == 1) {
                x -= WinTime;
            } else if(i == 2) {
                x += WinTime;
            } else if(i == 3) {
                x -= WinTime;
            } else if(i == 4) {
                x += WinTime;
            }
        } else if(WinPlayerNum == 5) {
            if(i == 1) {
                y -= WinTime;
            } else if(i == 2) {
                x -= WinTime;
            } else if(i == 3) {
                x += WinTime;
            } else if(i == 4) {
                x -= WinTime;
            } else if(i == 5) {
                x += WinTime;
            }
        } else if(WinPlayerNum == 6) {
            if(i == 1) {
                x -= WinTime;
            } else if(i == 2) {
                x += WinTime;
            } else if(i == 3) {
                x -= WinTime;
            } else if(i == 4) {
                x += WinTime;
            } else if(i == 5) {
                x -= WinTime;
            } else if(i == 6) {
                x += WinTime;
            }
        } else if(WinPlayerNum == 7) {
            if(i == 1) {
                y -= WinTime;
            } else if(i == 2) {
                x -= WinTime;
            } else if(i == 3) {
                x += WinTime;
            } else if(i == 4) {
                x -= WinTime;
            } else if(i == 5) {
                x += WinTime;
            } else if(i == 6) {
                x -= WinTime;
            } else if(i == 7) {
                x += WinTime;
            }
        } else if(WinPlayerNum == 8) {
            if(i == 1) {
                x -= WinTime;
            } else if(i == 2) {
                x += WinTime;
            } else if(i == 3) {
                x -= WinTime;
            } else if(i == 4) {
                x += WinTime;
            } else if(i == 5) {
                x -= WinTime;
            } else if(i == 6) {
                x += WinTime;
            } else if(i == 7) {
                x -= WinTime;
            } else if(i == 8) {
                x += WinTime;
            }
        }
        HuSprGrpPosSet(mes->grpId[i], x, y);
        if(i == 0) {
            HuSprGrpScaleSet(mes->grpId[0], 0, 0);
        } else {
            HuSprGrpScaleSet(mes->grpId[i], mes->winScale, 1.0f);
        }
        /* Restored name spaces include an empty member with sprite ID -1 in this loop; HuSprPriSet
         * does not skip it. */
        for(charNo=0; charNo<WinnerMesSprNum[i]; charNo++) {
            HuSprPriSet(mes->grpId[i], charNo, 2);
        }
    }
    return TRUE;
}

/* GMesExec calls this each frame to animate and close the winner name display. */
BOOL GMesMgWinExec(GAMEMES *mes)
{
    int i;
    float x;
    float y;
    float t;
    float scale;
    float zRot;

    mes->time += GMesVWait;
    if(mes->time >= mes->timeMax && mes->mesMode == 0) {
        mes->stat |= GMES_STAT_TIMEEND;
        mes->mesMode = -1;
        mes->angle = 0;
    }
    switch(mes->mesMode) {
        case 1:
            if(mes->time <= 20) {
                t = mes->time;
                zRot = (t/20.0f)*360.0f;
                HuSprGrpZRotSet(mes->grpId[0], zRot);
                scale = sind((t/20.0f)*90.0f);
                HuSprGrpScaleSet(mes->grpId[0], mes->scale.x*scale, mes->scale.y*scale);
                WinTime -= 30;
                for(i=1; i<mes->charNum; i++) {
                    x = WinPosX[i];
                    y = WinPosY[i];
                    if(WinPlayerNum == 1) {
                        if(GMesLanguageNo == 3 || GMesLanguageNo == 4) {
                            if(i == 1) {
                                y += WinTime;
                            }
                        } else {
                            if(i == 1) {
                                x -= WinTime;
                            }
                        }
                    } else if(WinPlayerNum == 2) {
                        if(i == 1) {
                            x -= WinTime;
                        } else if(i == 2) {
                            x += WinTime;
                        }
                    } else if(WinPlayerNum == 3) {
                        if(GMesLanguageNo == 3 || GMesLanguageNo == 4) {
                            if(i == 1) {
                                y += WinTime;
                            } else if(i == 2) {
                                x -= WinTime;
                            } else if(i == 3) {
                                x += WinTime;
                            }
                        } else {
                            if(i == 1) {
                                y -= WinTime;
                            } else if(i == 2) {
                                x -= WinTime;
                            } else if(i == 3) {
                                x += WinTime;
                            }
                        }
                    } else if(WinPlayerNum == 4) {
                        if(i == 1) {
                            x -= WinTime;
                        } else if(i == 2) {
                            x += WinTime;
                        } else if(i == 3) {
                            x -= WinTime;
                        } else if(i == 4) {
                            x += WinTime;
                        }
                    } else if(WinPlayerNum == 5) {
                        if(i == 1) {
                            y -= WinTime;
                        } else if(i == 2) {
                            x -= WinTime;
                        } else if(i == 3) {
                            x += WinTime;
                        } else if(i == 4) {
                            x -= WinTime;
                        } else if(i == 5) {
                            x += WinTime;
                        }
                    } else if(WinPlayerNum == 6) {
                        if(i == 1) {
                            x -= WinTime;
                        } else if(i == 2) {
                            x += WinTime;
                        } else if(i == 3) {
                            x -= WinTime;
                        } else if(i == 4) {
                            x += WinTime;
                        } else if(i == 5) {
                            x -= WinTime;
                        } else if(i == 6) {
                            x += WinTime;
                        }
                    } else if(WinPlayerNum == 7) {
                        if(i == 1) {
                            y -= WinTime;
                        } else if(i == 2) {
                            x -= WinTime;
                        } else if(i == 3) {
                            x += WinTime;
                        } else if(i == 4) {
                            x -= WinTime;
                        } else if(i == 5) {
                            x += WinTime;
                        } else if(i == 6) {
                            x -= WinTime;
                        } else if(i == 7) {
                            x += WinTime;
                        }
                    } else if(WinPlayerNum == 8) {
                        if(i == 1) {
                            x -= WinTime;
                        } else if(i == 2) {
                            x += WinTime;
                        } else if(i == 3) {
                            x -= WinTime;
                        } else if(i == 4) {
                            x += WinTime;
                        } else if(i == 5) {
                            x -= WinTime;
                        } else if(i == 6) {
                            x += WinTime;
                        } else if(i == 7) {
                            x -= WinTime;
                        } else if(i == 8) {
                            x += WinTime;
                        }
                    }
                    HuSprGrpPosSet(mes->grpId[i], x, y);
                }
            }
            if(mes->time == 140) {
                mes->mesMode = 0;
                mes->timeMax = 170;
            }
            break;

        case -1:
            mes->angle += GMesVWait*0.1f;
            LetterTPLvl = 1.0f-mes->angle;
            if(LetterTPLvl <= 0) {
                LetterTPLvl = 0;
                mes->stat |= GMES_STAT_KILL;
            }
            for(i=0; i<mes->charNum; i++) {
                HuSprGrpTPLvlSet(mes->grpId[i], LetterTPLvl);
            }
            break;

        default:
            break;
    }
    if(GMesCloseF || (mes->stat & GMES_STAT_KILL)) {
        GMesSprKill(mes);
        return FALSE;
    }
    return TRUE;
}

/* Winner-name layout calls this after sprite setup to center split names in some languages. */
static void FixWinCharNameOfs(int grpId, int charNo, float scale, int sprNum)
{
    int i;
    HUSPRITE *sp;
    BOOL flag;
    int half;
    int shift;

    flag = FALSE;
    shift = 0;
    if(GMesLanguageNo == 1) {
        if(charNo == 11) {
            flag = TRUE;
        }
        if(charNo == 0 || charNo == 4) {
            shift = 3;
        }
        if(charNo == 1) {
            shift = 2;
        }
        if(charNo == 5) {
            shift = 2;
        }
        if(charNo == 6) {
            shift = 4;
        }
        if(charNo == 10) {
            shift = 1;
        }
    } else if(GMesLanguageNo == 2) {
        if(charNo == 8 || charNo == 15) {
            flag = TRUE;
        }
    } else if(GMesLanguageNo == 3 || GMesLanguageNo == 4 || GMesLanguageNo == 5) {
    }
    if(flag != FALSE) {
        half = (WinCharNameFlagTbl[WinLanguageNo + charNo * 6] & 0xF0) >> 4;
        for(i=0; i<half; i++) {
            sp = &HuSprData[HuSprGrpData[grpId].sprId[i]];
            sp->pos.x += (56.0f * scale) / 2.0f;
        }
        for(i=half; i<sprNum-1; i++) {
            sp = &HuSprData[HuSprGrpData[grpId].sprId[i]];
            sp->pos.x -= (56.0f * scale) / 2.0f;
        }
    }
    if(shift != 0) {
        for(i=0; i<sprNum; i++) {
            if(i > shift) {
                if(charNo != 6) {
                    sp = &HuSprData[HuSprGrpData[grpId].sprId[i]];
                    sp->pos.x -= (56.0f * scale) / 2.8f;
                } else {
                    sp = &HuSprData[HuSprGrpData[grpId].sprId[i]];
                    sp->pos.x -= (56.0f * scale) / 2.0f;
                }
            }
        }
    }
}

/* Horizontal position of letter `no` of a centered message; Japanese layouts add per-kind spacing. */
static float GetGMesOfsX(GAMEMES *mes, int type, int no, float scale)
{
    float x;
    int width;

    width = 16;
    x = mes->pos.x + scale * (mes->scale.x * (((-mes->charNum * 56) / 2) + (no * 56) + 28));
    if(GMesLanguageNo == 1) {
        switch(type) {
            case 0:
                if(no == 0) {
                    x += scale * ((width / 2) * mes->scale.x);
                }
                if(no == 1) {
                    x += scale * ((width / 2) * mes->scale.x);
                }
                if(no == 2) {
                    x -= scale * ((width / 4) * mes->scale.x);
                }
                break;

            case 1:
                if(no == 0) {
                    x += scale * (mes->scale.x * (width + (width / 2)));
                }
                if(no == 1) {
                    x += scale * (mes->scale.x * (width + (width / 2)));
                }
                if(no == 2) {
                    x -= mes->scale.x * scale;
                }
                if(no == 3) {
                    x -= scale * ((width / 2) * mes->scale.x);
                }
                break;

            case 2:
                if(no == 0) {
                    x += scale * (mes->scale.x * (width * 3 - width / 8));
                } else if(no == 1) {
                    x += scale * (mes->scale.x * (width / 4 + width * 2 + 6));
                } else if(no == 2) {
                    x += scale * (mes->scale.x * (width + width / 8 + 2));
                } else if(no == 3) {
                    x += scale * ((width / 2) * mes->scale.x);
                } else if(no == 4) {
                    x -= scale * (width * mes->scale.x);
                } else if(no == 5) {
                    x -= scale * (mes->scale.x * (width + width / 2));
                } else if(no == 6) {
                    x -= scale * (mes->scale.x * (width + width));
                }
                break;
        }
    }
    return x;
}

/* Vertical counterpart of GetGMesOfsX; only Japanese layouts shift letters. */
static float GetGMesOfsY(GAMEMES *mes, int type, int no, float scale)
{
    float y;
    int height;

    y = 0.0f;
    height = 4;
    if(GMesLanguageNo == 1) {
        switch(type) {
            case 0:
                if(no == 1) {
                    y += scale * (height * mes->scale.x);
                }
                break;

            case 1:
                if(no == 1) {
                    y += scale * (height * mes->scale.x);
                }
                if(no == 2) {
                    y += scale * (height * mes->scale.x);
                }
                break;

            case 2:
                if(no == 1) {
                    y += scale * (height * mes->scale.x);
                }
                if(no == 2) {
                    y += scale * (height * mes->scale.x);
                }
                if(no == 3) {
                    y += scale * (height * mes->scale.x);
                }
                if(no == 4) {
                    y += scale * (height * mes->scale.x);
                }
                if(no == 5) {
                    y += scale * (height * mes->scale.x);
                }
                break;
        }
    }
    return y;
}
