#include "dolphin.h"
#include "math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/card.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/init.h"
#include "game/memory.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* bootDll: the first overlay. Plays the Nintendo logo, the title screen (14 models + a sprite
 * group, see TitleObj) and then hands off to the next overlay. The language select screen, the
 * ARAM preload helpers and the free camera are left over from the PAL/debug builds and are never
 * started by this NTSC-U build's BootExec. Roles and flow. */

enum {
    TITLE_MODEL_NUM = 14, /* models in TitleObj->mdlId */
    TITLE_HOOK_NUM = 12, /* names in TitleHookName */
    TITLE_WAIT_FRAMES = 0xE10, /* title idle time before it fades back to the logo */
    TITLE_START_BTN = 0x1100, /* A or Start */
    ARAM_DIR_A = 0x300000, /* data dirs copied to ARAM by AramPreloadProc */
    ARAM_DIR_B = 0x320000,
    ARAM_DIR_C = 0xB20000,
    CHAR_MOTION_NUM = 10 /* characters whose motion data is preloaded to ARAM */
};

/*
 * Title screen object (TitleObj, built by TitleObjInit, updated by TitleObjUpdate).
 * It is a plain OMOBJ whose fields are reused:
 *   objFunc 0x14 : TitleObjUpdate while shown, NULL while hidden
 *   mdlId   0x40 : s16* to TITLE_MODEL_NUM model ids (mdlId[8] is the hooked model that gets motion shifts)
 *   mtnId   0x48 : s16* motion ids (TitleObjUpdate uses [8] and [14])
 *   work[0] 0x4C : sprite group id (3 members)
 *   work[2] 0x54 : s32 animation phase for TitleObjUpdate
 *   work[3] 0x58 : u32 index into TitleHookName whose height drives the motion shift
 */

static char ObjectSetupMsg[] = "******* Boot ObjectSetup *********\n";
char BootDmsFmt[] = {
    0x25, 0x64, 0x6D, 0x73, 0x0A, 0x00, 0x00, 0xDD,
    0x01, 0x37, 0x01, 0x65, 0x01, 0x37,
}; /* 0x24 "%dms\n", then s16 table 0xDD, 0x137, 0x165, 0x137 at 0x2A */
u16 LangWinPos[7] = {
    0x0001, 0x0002, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
}; /* 0x32 {1, 2, 0, ...}: camera bit masks (CameraOutView), the rest is for LanguageSelect (language.c) */
#include "bootDll/nintendoData.inc" /* 0x40 packed Nintendo logo: {size, decodeType, payload...} */
char *TitleHookName[TITLE_HOOK_NUM] = {
    "map01-s01", "map01-s02", "map01-s03", "map01-s04", "map01-s05", "map01-s07",
    "map01-s08", "map01-s09", "map01-s11", "map01-s00", "map01-s10", "map01-s06",
}; /* model hook names, 0x3134 */
char AramWriteStartMsg[] = "\n# ---------- ARAM WRITE START!!\n\n"; /* 0x3164 */
char AramWriteEndMsg[] = "\n# ---------- ARAM WRITE END!!\n\n"; /* 0x3187 */
char AramCheckMsg[] = "\n# ---------- ARAM CHECK!!\n\n"; /* 0x31A8 */
char AramCheckOkMsg[0x23] = "\n# ---------- ARAM CHECK OK!!\n\n"; /* 0x31C5 */

OMOBJMAN *BootObjMan; /* 0x8C */
s32 gap88; /* 0x88: unreferenced, kept by force_active */
HuVecF LangCamRot[2]; /* 0x70 camera rotations (the symbol is 0x1C long, only [0] is used) */
HuVecF LangCamView[2]; /* 0x58 camera centers */
f32 LangCamAngle[2]; /* 0x50 camera zoom distances */
s16 BootLightId[2]; /* 0x4C */
s16 LangModelId[16]; /* 0x2C */
s16 TitleStateB[13]; /* 0x12 */
s16 TitleStateA; /* 0x10 */
OMOBJ *TitleObj; /* 0x0C */
static s16 gap0A; /* 0x0A */
s16 AramLoadDone; /* 0x08 */
s32 CameraMoveEnable[2]; /* 0x00 */
extern s32 NintendoDispF; /* main.dol .sbss: set once the Nintendo logo has been shown */

/* 0xA0 */ void ObjectSetup(void);
/* 0x264 */ void BootExec(void);
/* 0xB78 */ void BootProgExec(void);
/* 0xCA0 */ void CameraOutView(OMOBJ *obj);
/* 0x1054 */ void CameraMove(OMOBJ *obj);
/* 0x1BDC */ void *NintendoDataDecode(void);
/* 0x1C60 */ void ShuffleS16(s16 *list, s16 num);
/* 0x1D5C */ float EaseSin360(float start, float end, float time, float maxTime);
/* 0x1E38 */ float EaseSinOut(float start, float end, float time, float maxTime);
/* 0x1F20 */ float EaseCosInOut(float start, float end, float time, float maxTime);
/* 0x200C */ void TitleObjUpdate(OMOBJ *obj);
/* 0x2450 */ void TitleObjInit(OMOBJ *obj);
/* 0x2CC0 */ void TitleShow(void);
/* 0x2D68 */ void TitleHide(void);
/* 0x2DEC */ void TitleCreate(void);
/* 0x2E58 */ s32 TitleExec(s32 firstRun);
/* 0x3020 */ void AramLoadDir(s32 dataNum);
/* 0x309C */ void AramPreloadProc(void);
/* 0x3200 */ void AramPreloadStart(void);

void ObjectSetup(void)
{
    s32 i;
    OMOVLHIS *history;

    OSReport(ObjectSetupMsg);
    BootObjMan = omInitObjMan(50, 0x2000);
    HuPrcCreate(BootExec, 100, 0x3000, 0);
    BootLightId[0] = Hu3DGLightCreate(0.0f, 10.0f, 1000.0f, 0.0f, -0.01f, -1.0f, 64, 64, 96);
    Hu3DGLightInfinitytSet(BootLightId[0]);
    BootLightId[1] = Hu3DGLightCreate(0.0f, 2000.0f, 100.0f, 0.0f, -1.0f, -0.05f, 160, 160, 160);
    Hu3DGLightInfinitytSet(BootLightId[1]);
    Hu3DBGColorSet(0, 0, 0);
    history = omOvlHisGet(0);
    omOvlHisChg(0, history->ovl, 1, history->stat);
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i].charNo = GwPlayerConf[i].padNo = i;
    }
}

void BootExec(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();
    HUSPR_GROUPID group;
    s16 frame;
    u32 start;
    ANIMDATA *anim;
    HUSPRID titleSprite;
    HUSPRID waitSprite;
    s32 firstRun = 0;
    void *buf;
    s16 asyncStat = -1;
    HUSPRID nintendoSprite;
    s16 language;
    s16 language2;
    if (omovlevtno == 0 && VIGetTvFormat() != VI_MPAL) {
        BootProgExec();
    }
    language = GwLanguage;
    GwCommon.language = language;

    group = HuSprGrpCreate(3);
    anim = HuSprAnimRead(NintendoDataDecode());
    nintendoSprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 0, nintendoSprite);
    HuSprPosSet(group, 0, 288.0f, 240.0f);
    HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);

    if (omovlevtno != 0) {
        HuAudSndGrpSetSet(8);
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xEF0025, 0x10000000, 2));
        titleSprite = HuSprCreate(anim, 0, 0);
        HuSprGrpMemberSet(group, 1, titleSprite);
        HuSprPosSet(group, 1, 288.0f, 240.0f);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
        waitSprite = HuSprCreate(HuSprAnimRead(HuDataSelHeapReadNum(0xEF0029, 0x10000000, 2)), 0, 0);
        HuSprGrpMemberSet(group, 2, waitSprite);
        HuSprPosSet(group, 2, 288.0f, 206.0f);
        HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuWinInit(1);
        TitleCreate();
        NintendoDispF = TRUE;
        firstRun = TRUE;
        goto title_exec;
    }

    for (frame = 0; frame < 4; frame++) {
        GwPlayerConf[frame].padNo = frame;
    }
    HuSprAttrReset(group, 0, HUSPR_ATTR_DISPOFF);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    WipeColorSet(255, 255, 255);

    if (NintendoDispF == FALSE) {
        start = OSGetTick();
        CharInit();
        HuWindowInit();
        GMesInit();
        HuWinInit(1);
        asyncStat = HuDataDirReadAsync(0xEF0000);
        while (OSTicksToMilliseconds(OSGetTick() - start) < 1500) {
            HuPrcVSleep();
        }
        OSReport(BootDmsFmt, OSTicksToMilliseconds(OSGetTick() - start));
    } else {
        for (frame = 0; frame < 90; frame++) {
            if (HuPadBtnDown[0] & TITLE_START_BTN) {
                break;
            }
            HuPrcVSleep();
        }
    }

    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    if (NintendoDispF == FALSE) {
        start = OSGetTick();
        while (!HuDataGetAsyncStat(asyncStat)) {
            HuPrcVSleep();
        }
        TitleCreate();
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xEF0025, 0x10000000, 2));
        titleSprite = HuSprCreate(anim, 0, 0);
        HuSprGrpMemberSet(group, 1, titleSprite);
        HuSprPosSet(group, 1, 288.0f, 240.0f);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
        waitSprite = HuSprCreate(HuSprAnimRead(HuDataSelHeapReadNum(0xEF0029, 0x10000000, 2)), 0, 0);
        HuSprGrpMemberSet(group, 2, waitSprite);
        HuSprPosSet(group, 2, 288.0f, 206.0f);
        HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);
        while (OSTicksToMilliseconds(OSGetTick() - start) < 1000) {
            HuPrcVSleep();
        }
        OSReport(BootDmsFmt, OSTicksToMilliseconds(OSGetTick() - start));
    } else {
        HuPrcSleep(60);
    }

    HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(group, 1, HUSPR_ATTR_DISPOFF);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    if (NintendoDispF == FALSE) {
        start = OSGetTick();
        while (OSTicksToMilliseconds(OSGetTick() - start) < 1500) {
            HuPrcVSleep();
        }
        OSReport(BootDmsFmt, OSTicksToMilliseconds(OSGetTick() - start));
    } else {
        for (frame = 0; frame < 90; frame++) {
            if (HuPadBtnDown[0] & TITLE_START_BTN) {
                break;
            }
            HuPrcVSleep();
        }
    }

    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    if (NintendoDispF == FALSE) {
        HuDataDirClose(0xEF0000);
        buf = HuMemDirectMallocNum(3, msmSysGetSampSize(FALSE), 0x10000000);
        msmSysLoadGroup(0, buf, FALSE);
        HuMemDirectFree(buf);
        msmSysSetGroupLoadMode(TRUE);
        HuAudSndGrpSetSet(8);
    }

title_loop:
    NintendoDispF = TRUE;

title_exec:
    HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
    HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);

    if (TitleExec(firstRun) == 0) {
        firstRun = FALSE;
        HuPrcSleep(120);
        HuSprAttrReset(group, 0, HUSPR_ATTR_DISPOFF);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        WipeColorSet(255, 255, 255);
        HuPrcSleep(90);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(group, 1, HUSPR_ATTR_DISPOFF);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        WipeColorSet(255, 255, 255);
        HuPrcSleep(90);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        HuPrcSleep(90);
        goto title_loop;
    }

    HuPrcSleep(60);
    HuDataDirClose(0xEF0000);
    HuAudSStreamAllFadeOut(1000);
    WipeColorSet(255, 255, 255);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    if (omSysExitReq != 0) {
        omOvlReturnEx(1, 1);
    } else {
        omOvlCallEx(5, 1, 0, 0);
    }
    language2 = GwLanguage;
    GwCommon.language = language2;
    GwCommonOrig.language = GwLanguage;
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

void BootProgExec(void)
{
    s16 unused = 0;

    if (OSGetResetCode() != 0) {
        return;
    }
    if ((HuPadBtn[3] | (HuPadBtn[2] | (HuPadBtn[0] | HuPadBtn[1]))) & PAD_BUTTON_B) {
        OSSetProgressiveMode(0);
        RenderMode = &GXNtsc480IntDf;
        VIConfigure(&GXNtsc480IntDf);
        VIFlush();
        HuPrcSleep(10);
    } else if (VIGetDTVStatus() != 1) {
        OSSetProgressiveMode(0);
        RenderMode = &GXNtsc480IntDf;
        VIConfigure(&GXNtsc480IntDf);
        VIFlush();
        HuPrcSleep(10);
    } else {
        OSSetProgressiveMode(1);
        RenderMode = &GXNtsc480Prog;
        VIConfigure(&GXNtsc480Prog);
        VIFlush();
        HuPrcSleep(10);
    }
}

void CameraOutView(OMOBJ *obj)
{
    s16 i;
    float rotX;
    float rotY;
    float rotZ;
    HuVecF pos;
    HuVecF target;
    HuVecF up;

    for (i = 0; i < 1; i++) {
        rotX = LangCamRot[i].x;
        rotY = LangCamRot[i].y;
        rotZ = LangCamRot[i].z;

        pos.x = LangCamView[i].x + (LangCamAngle[i] * (sin(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0)));
        pos.y = LangCamView[i].y + (LangCamAngle[i] * -sin(M_PI * rotX / 180.0));
        pos.z = LangCamView[i].z + (LangCamAngle[i] * (cos(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0)));

        target.x = LangCamView[i].x;
        target.y = LangCamView[i].y;
        target.z = LangCamView[i].z;

        up.x = sin(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
        up.y = cos(M_PI * rotX / 180.0);
        up.z = cos(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);

        Hu3DCameraPosSet(LangWinPos[i], pos.x, pos.y, pos.z, up.x, up.y, up.z, target.x, target.y, target.z);
    }
}

void CameraMove(OMOBJ *obj)
{
    HuVecF eye;
    HuVecF delta;
    HuVecF up;
    HuVecF roll;
    s8 subStick;
    float rotZ;

    if (!CameraMoveEnable[0]) {
        return;
    }

    LangCamRot[0].y += 0.1f * (float)HuPadStkX[0];
    LangCamRot[0].x += 0.1f * (float)HuPadStkY[0];
    LangCamAngle[0] += (float)(HuPadTrigL[0] / 2);
    LangCamAngle[0] -= (float)(HuPadTrigR[0] / 2);
    if (LangCamAngle[0] < 100.0f) {
        LangCamAngle[0] = 100.0f;
    }

    eye.x = LangCamView[0].x + (LangCamAngle[0] *
        (sin(M_PI * LangCamRot[0].y / 180.0) *
         cos(M_PI * LangCamRot[0].x / 180.0)));
    eye.y = LangCamView[0].y + (LangCamAngle[0] *
        -sin(M_PI * LangCamRot[0].x / 180.0));
    eye.z = LangCamView[0].z + (LangCamAngle[0] *
        (cos(M_PI * LangCamRot[0].y / 180.0) *
         cos(M_PI * LangCamRot[0].x / 180.0)));

    delta.x = LangCamView[0].x - eye.x;
    delta.y = LangCamView[0].y - eye.y;
    delta.z = LangCamView[0].z - eye.z;

    up.x = sin(M_PI * LangCamRot[0].y / 180.0) *
           sin(M_PI * LangCamRot[0].x / 180.0);
    up.y = cos(M_PI * LangCamRot[0].x / 180.0);
    up.z = cos(M_PI * LangCamRot[0].y / 180.0) *
           sin(M_PI * LangCamRot[0].x / 180.0);

    rotZ = LangCamRot[0].z;

    roll.x = (up.x * ((delta.x * delta.x) +
               ((1.0f - (delta.x * delta.x)) *
                cos(M_PI * rotZ / 180.0)))) +
             (up.y * (((delta.x * delta.y) *
               (1.0 - cos(M_PI * rotZ / 180.0))) -
               (delta.z * sin(M_PI * rotZ / 180.0)))) +
             (up.z * (((delta.x * delta.z) *
               (1.0 - cos(M_PI * rotZ / 180.0))) +
               (delta.y * sin(M_PI * rotZ / 180.0))));

    roll.y = (up.x * (((delta.x * delta.y) *
               (1.0 - cos(M_PI * rotZ / 180.0))) +
               (delta.z * sin(M_PI * rotZ / 180.0)))) +
             (up.y * ((delta.y * delta.y) +
               ((1.0f - (delta.y * delta.y)) *
                cos(M_PI * rotZ / 180.0)))) +
             (up.z * (((delta.y * delta.z) *
               (1.0 - cos(M_PI * rotZ / 180.0))) -
               (delta.x * sin(M_PI * rotZ / 180.0))));

    roll.z = (up.x * (((delta.x * delta.z) *
               (1.0 - cos(M_PI * rotZ / 180.0))) -
               (delta.y * sin(M_PI * rotZ / 180.0)))) +
             (up.y * (((delta.y * delta.z) *
               (1.0 - cos(M_PI * rotZ / 180.0))) +
               (delta.x * sin(M_PI * rotZ / 180.0)))) +
             (up.z * ((delta.z * delta.z) +
               ((1.0f - (delta.z * delta.z)) *
                cos(M_PI * rotZ / 180.0))));

    PSVECCrossProduct(&up, &delta, &delta);
    PSVECNormalize(&delta, &delta);

    subStick = HuPadSubStkX[0] & 0xF8;
    if (subStick != 0) {
        LangCamView[0].x += (delta.x * (float)subStick) * 0.05f;
        LangCamView[0].y += (delta.y * (float)subStick) * 0.05f;
        LangCamView[0].z += (delta.z * (float)subStick) * 0.05f;
    }

    PSVECNormalize(&roll, &delta);

    subStick = -(HuPadSubStkY[0] & 0xF8);
    if (subStick != 0) {
        LangCamView[0].x += (delta.x * (float)subStick) * 0.05f;
        LangCamView[0].y += (delta.y * (float)subStick) * 0.05f;
        LangCamView[0].z += (delta.z * (float)subStick) * 0.05f;
    }
}

void *NintendoDataDecode(void)
{
    u32 *src;
    u32 size;
    void *dst;
    s32 decodeType;

    src = (u32 *)nintendoData;
    size = *src++;
    dst = HuMemDirectMalloc(2, size);
    decodeType = *src++;
    if (dst) {
        HuDecodeData(src, dst, size, decodeType);
    }
    return dst;
}

void ShuffleS16(s16 *list, s16 num)
{
    s16 copy[68];
    s16 i;
    s16 j;

    for (i = 0; i < num; i++) {
        copy[i] = list[i];
    }
    for (i = 0; i < num; i++) {
        j = rand8() % (num - i);
        list[i] = copy[j];
        copy[j] = copy[num - 1 - i];
    }
}

float EaseSin360(float start, float end, float time, float maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / maxTime * time) / 180.0);
}

float EaseSinOut(float start, float end, float time, float maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / maxTime * time) / 180.0);
}

float EaseCosInOut(float start, float end, float time, float maxTime)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= maxTime) {
        return start;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (180.0f / maxTime * time) / 180.0));
}

void TitleObjUpdate(OMOBJ *obj)
{
    HuVecF pos;
    float scaleX;
    float scaleY;
    s16 i;

    Hu3DModelObjPosGet(obj->mdlId[0], TitleHookName[obj->work[3]], &pos);
    if (obj->work[2] == 0) {
        if (pos.y >= 45.0f) {
            Hu3DMotionShiftSet(obj->mdlId[8], obj->mtnId[14], 0.0f, 30.0f, 0x40000001);
            obj->work[2] = 1;
        }
    } else if (pos.y <= 25.0f) {
        Hu3DMotionShiftSet(obj->mdlId[8], obj->mtnId[8], 0.0f, 30.0f, 0x40000001);
        Hu3DMotionShiftStartEndSet(obj->mdlId[8], 30.0f, 90.0f);
        obj->work[2] = 0;
    }
    scaleX = EaseSin360(1.2f, 1.1f, TitleStateA, 30.0f);
    scaleY = EaseSin360(1.2f, 1.1f, TitleStateB[0], 30.0f);
    HuSprScaleSet(obj->work[0], 1, scaleX, scaleY);
    TitleStateA++;
    if (TitleStateA >= 30) {
        TitleStateA -= 30;
    }
    TitleStateB[0]++;
    if (TitleStateB[0] >= 30) {
        TitleStateB[0] -= 30;
    }
    for (i = 0; i < 2; i++) {
        Hu3DModelObjPosGet(obj->mdlId[0], TitleHookName[i], &pos);
    }
}

void TitleObjInit(OMOBJ *obj)
{
    s16 copy[67];
    s16 order[9];
    s16 i;
    s16 j;
    s16 k;
    s16 n;
    s16 sprId;
    HUSPR_GROUPID group;
    ANIMDATA *anim;

    for (i = 0; i < 2; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xEF0000 + i, 0x10000000, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }
    Hu3DCameraCreate(1);
    Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
    for (i = 0, n = 2; i < 10; i++, n++) {
        obj->mdlId[n] = Hu3DModelCreate(HuDataSelHeapReadNum(0xEF0002 + i, 0x10000000, 2));
        if (i == 0) {
            obj->mtnId[n] = Hu3DJointMotion(obj->mdlId[n], HuDataSelHeapReadNum(0xEF001B, 0x10000000, 2));
        } else if (i == 2) {
            obj->mtnId[n] = Hu3DJointMotion(obj->mdlId[n], HuDataSelHeapReadNum(0xEF001E, 0x10000000, 2));
        } else if (i == 5) {
            obj->mtnId[n] = Hu3DJointMotion(obj->mdlId[n], HuDataSelHeapReadNum(0xEF001F, 0x10000000, 2));
        } else {
            obj->mtnId[n] = Hu3DJointMotion(obj->mdlId[n], HuDataSelHeapReadNum(0xEF000D + i, 0x10000000, 2));
        }
    }
    obj->mdlId[12] = Hu3DModelCreate(HuDataSelHeapReadNum(0xEF000C, 0x10000000, 2));
    obj->mtnId[12] = Hu3DJointMotion(obj->mdlId[12], HuDataSelHeapReadNum(0xEF001D, 0x10000000, 2));
    obj->mdlId[13] = Hu3DModelCreate(HuDataSelHeapReadNum(0xEF0019, 0x10000000, 2));
    obj->mtnId[13] = Hu3DJointMotion(obj->mdlId[13], HuDataSelHeapReadNum(0xEF001A, 0x10000000, 2));
    Hu3DModelPosSet(obj->mdlId[6], 0.0f, 0.0f, 40.0f);
    Hu3DModelPosSet(obj->mdlId[8], 0.0f, 0.0f, 40.0f);
    Hu3DModelPosSet(obj->mdlId[12], 0.0f, 0.0f, 40.0f);
    obj->mtnId[14] = Hu3DJointMotion(obj->mdlId[8], HuDataSelHeapReadNum(0xEF001C, 0x10000000, 2));
    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        if (i >= 3 && i <= 11) {
            Hu3DMotionShiftStartEndSet(obj->mdlId[i], 30.0f, 90.0f);
        }
    }
    HuPrcVSleep();
    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DMotionTimeSet(obj->mdlId[i], rand8() % 60 + 30);
    }
    order[0] = 3;
    order[1] = 4;
    order[2] = 5;
    order[3] = 6;
    order[4] = 7;
    order[5] = 8;
    order[6] = 9;
    order[7] = 10;
    order[8] = 11;
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 9; j++) {
            copy[j] = order[j];
        }
        for (j = 0; j < 9; j++) {
            k = rand8() % (9 - j);
            order[j] = copy[k];
            copy[k] = copy[8 - j];
        }
    }
    for (i = 0; i < 9; i++) {
        if (order[i] == 8) {
            obj->work[3] = i;
        }
    }
    obj->work[2] = 0;
    Hu3DModelHookSet(obj->mdlId[0], TitleHookName[9], obj->mdlId[2]);
    Hu3DModelHookSet(obj->mdlId[0], TitleHookName[10], obj->mdlId[12]);
    Hu3DModelHookSet(obj->mdlId[0], TitleHookName[11], obj->mdlId[13]);
    for (i = 0; i < 9; i++) {
        LangModelId[i] = order[i];
    }
    LangModelId[9] = 2;
    LangModelId[10] = 12;
    LangModelId[11] = 13;
    for (i = 0; i < 9; i++) {
        Hu3DModelHookSet(obj->mdlId[0], TitleHookName[i], obj->mdlId[order[i]]);
    }
    group = HuSprGrpCreate(3);
    for (i = 0; i < 3; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xEF0020 + i, 0x10000000, 2));
        sprId = HuSprCreate(anim, 0x2000, 0);
        HuSprGrpMemberSet(group, i, sprId);
    }
    HuSprGrpPosSet(group, 288.0f, 0.0f);
    HuSprPosSet(group, 0, 0.0f, 112.0f);
    HuSprPosSet(group, 1, 0.0f, 396.0f);
    HuSprPosSet(group, 2, 0.0f, 428.0f);
    obj->work[0] = group;
    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    HuSprGrpAttrSet(obj->work[0], 4);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void TitleShow(void)
{
    OMOBJ *obj = TitleObj;
    s16 i;

    TitleStateA = 0;
    TitleStateB[0] = 0;
    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DModelAttrReset(obj->mdlId[i], 1);
    }
    HuSprGrpAttrReset(obj->work[0], 4);
    obj->objFunc = TitleObjUpdate;
    HuPrcVSleep();
}

void TitleHide(void)
{
    OMOBJ *obj = TitleObj;
    s16 i;

    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    HuSprGrpAttrSet(obj->work[0], 4);
    obj->objFunc = NULL;
    HuPrcVSleep();
}

void TitleCreate(void)
{
    if (TitleObj == NULL) {
        TitleObj = omAddObjEx(BootObjMan, 0x1000, 0x20, 0x20, -1, TitleObjInit);
        HuPrcVSleep();
    }
}

s32 TitleExec(s32 firstRun)
{
    s16 frame;

    HuPrcSleep(5);
    TitleShow();
    WipeCreate(1, 0, 30);
    HuPrcSleep(10);
    HuAudSStreamPlay(1);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for (frame = 0; frame < TITLE_WAIT_FRAMES; frame++) {
        HuPrcVSleep();
        if (HuPadBtnDown[0] & TITLE_START_BTN) {
            HuAudFXPlay(0x801);
            return 1;
        }
    }
    HuAudSStreamAllFadeOut(1000);
    WipeColorSet(255, 255, 255);
    WipeCreate(2, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    TitleHide();
    return 0;
}

void AramLoadDir(s32 dataNum)
{
    s16 status = HuDataDirReadAsync(dataNum);

    while (!HuDataGetAsyncStat(status)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNum);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNum);
    HuPrcVSleep();
}

void AramPreloadProc(void)
{
    s16 i;
    s16 statusA;
    s16 statusB;
    s16 statusC;

    OSReport(AramWriteStartMsg);
    statusA = HuDataDirReadAsync(ARAM_DIR_A);
    while (!HuDataGetAsyncStat(statusA)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(ARAM_DIR_A);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(ARAM_DIR_A);
    HuPrcVSleep();
    statusB = HuDataDirReadAsync(ARAM_DIR_B);
    while (!HuDataGetAsyncStat(statusB)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(ARAM_DIR_B);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(ARAM_DIR_B);
    HuPrcVSleep();
    statusC = HuDataDirReadAsync(ARAM_DIR_C);
    while (!HuDataGetAsyncStat(statusC)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(ARAM_DIR_C);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(ARAM_DIR_C);
    HuPrcVSleep();
    for (i = 0; i < CHAR_MOTION_NUM; i++) {
        HuPrcVSleep();
        CharMotionInitAsync(i);
    }
    HuAMemDump();
    OSReport(AramWriteEndMsg);
    AramLoadDone = 1;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void AramPreloadStart(void)
{
    s16 missing = 0;
    s16 i;

    AramLoadDone = 0;
    OSReport(AramCheckMsg);
    HuAMemDump();
    for (i = 0; i < CHAR_MOTION_NUM; i++) {
        if (CharMotionAMemPGet(i) == 0) {
            missing = 1;
        }
    }
    if ((s32)HuARDirCheck(ARAM_DIR_A) == 0) {
        missing = 1;
    }
    if ((s32)HuARDirCheck(ARAM_DIR_B) == 0) {
        missing = 1;
    }
    if ((s32)HuARDirCheck(ARAM_DIR_C) == 0) {
        missing = 1;
    }
    if (missing == 0) {
        OSReport(AramCheckOkMsg);
        AramLoadDone = 1;
        return;
    }
    CharDataClose(-1);
    HuARDirFree(ARAM_DIR_A);
    HuARDirFree(ARAM_DIR_B);
    HuARDirFree(ARAM_DIR_C);
    HuPrcChildCreate(AramPreloadProc, 0x100, 0x4000, 0, BootObjMan);
}

