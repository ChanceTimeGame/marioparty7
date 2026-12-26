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
#include "REL/bootmp7dll.h"

char BootSetupMsg[] = "******* Boot ObjectSetup *********\n"; /* 0x00 "******* Boot ObjectSetup *********\n" */
char BootDmsFmt[] = "%dms\n"; /* 0x24 "%dms\n" */
u16 BootProgPos[4] = {
    0x00DD, 0x0137, 0x0165, 0x0137,
}; /* 0x2A prompt positions of BootProgExec */
u16 LangWinPos[7] = {
    0x0001, 0x0002, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
}; /* 0x32 {1, 2, 0, ...}: camera bit masks (CameraOutView) */
#include "bootmp7Dll/nintendoData.inc" /* 0x40 packed Nintendo logo: {size, decodeType, payload...} */
#include "bootmp7Dll/WarningBlob30C0.inc"
#include "bootmp7Dll/WarningBlobA3E0.inc"
#include "bootmp7Dll/WarningBlobAFE0.inc"
#include "bootmp7Dll/WarningBlob12920.inc"
#include "bootmp7Dll/WarningBlob13500.inc"
#include "bootmp7Dll/WarningBlob1A4C0.inc"
#include "bootmp7Dll/WarningBlob1ADE0.inc"
#include "bootmp7Dll/WarningBlob21F80.inc"
#include "bootmp7Dll/WarningBlob22880.inc"
#include "bootmp7Dll/WarningBlob2A5C0.inc"
#include "bootmp7Dll/WarningBlob2B1E0.inc"
#include "bootmp7Dll/WarningBlob32C80.inc"
#include "bootmp7Dll/warningData.inc"
#include "bootmp7Dll/warningPressStartData.inc"
void *WarningBlobTbl[12] = {
    WarningBlob13500,
    WarningBlob2B1E0,
    WarningBlobAFE0,
    WarningBlob22880,
    WarningBlob1ADE0,
    WarningBlob30C0,
    WarningBlob1A4C0,
    WarningBlob32C80,
    WarningBlob12920,
    WarningBlob2A5C0,
    WarningBlob21F80,
    WarningBlobA3E0,
};
HuVecF TitlePosTbl[13] = {
    172.0f, 0.0f, 895.0f, 190.0f, 20.0f, 83.0f, -2.0f, 0.0f,
    150.0f, 160.0f, -11.0f, 185.0f, 353.0f, -12.5f, 150.0f, -295.0f,
    -5.5f, -176.0f, 254.0f, 10.0f, -57.0f, -131.0f, 12.0f, -165.0f,
    15.0f, 12.5f, 499.0f, 350.0f, 245.0f, -340.0f, -156.0f, 0.0f,
    -596.0f, -122.0f, 20.0f, 261.0f, -335.0f, -260.0f, -1200.0f,
}; /* 0x4058C title model positions (3 floats each) */
HuVecF TitleRotTbl[13] = {
    -10.0f, 9.0f, 0.0f, 0.0f, 5.0f, 0.0f, 0.0f, 9.0f,
    0.0f, 0.0f, 12.0f, 0.0f, 0.0f, 12.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 15.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 8.0f, 0.0f, -15.0f, 9.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
}; /* 0x40628 */
char TitleHookName[] = "skl_head"; /* 0x406C4 "skl_head" */
char TitleHookName2[] = "itemhook_C"; /* 0x406CD "itemhook_C" */
u32 TitleDataNumTbl[13] = {
    0x00B00000, 0x00B00001, 0x00F0001D, 0x00F00023, 0x00F0001E, 0x00F0001F, 0x00F00020, 0x00F00021,
    0x00F00025, 0x00B0002A, 0x00F00022, 0x00F00024, 0x00000000,
}; /* 0x406D8 data numbers of the title models, 0 terminated */

f32 OpeningLightTbl[30] = {
    0.0f, 0.0f, 33.0f, 73.0f, 0.0f, 21.0f, -66.0f, 0.0f,
    -110.0f, -100.0f, 0.0f, 22.0f, 170.0f, 0.0f, -45.0f, 140.0f,
    0.0f, -160.0f, 300.0f, 0.0f, -220.0f, -187.0f, 23.0f, -20.0f,
    210.0f, 140.0f, -250.0f, -258.0f, 24.0f, -78.0f,
}; /* 0x4070C light positions/directions used by OpeningEvt_A7F0 */
s16 OpeningWaitTbl[1] = {
    0x0064,
}; /* 0x40784 {100} */

OMOBJMAN *BootObjMan; /* 0x80 */
s32 gap7C; /* 0x7C: unreferenced, kept by force_active */
HuVecF LangCamRot[2]; /* 0x64 camera rotations (symbol is 0x1C long, only [0] is used) */
HuVecF LangCamView[2]; /* 0x4C camera centers */
f32 LangCamAngle[2]; /* 0x44 camera zoom distances */
s16 BootLightId[6]; /* 0x38 infinity lights */
s32 BootFrameCount; /* 0x34 frames since ObjectSetup, bumped by BootCounterExec */
HUPROCESS *BootCounterProc; /* 0x30 child process running BootCounterExec */
s32 TitleVar2C; /* 0x2C */
s16 TitleSprGrp; /* 0x28 title sprite group id */
s32 TitleVar24; /* 0x24 */
s16 TitleVar22; /* 0x22 */
s16 TitleVar20; /* 0x20 */
f32 TitleVar1C; /* 0x1C */
s16 TitleVar1A; /* 0x1A */
s16 TitleVar18; /* 0x18 */
f32 TitleVar14; /* 0x14 */
s16 TitleVar10; /* 0x10 */
s16 TitleVar0E; /* 0x0E */
s16 TitleVar0C; /* 0x0C title animation state, reset by TitleExec */
OMOBJ *TitleObj; /* 0x08 */
s32 CameraMoveEnable[2]; /* 0x00 */

/* Child process of ObjectSetup: counts one frame per run. */
void BootCounterExec(void)
{
    BootFrameCount++;
    HuPrcVSleep();
}

void ObjectSetup(void)
{
    s32 i;
    OMOVLHIS *history;

    OSReport(BootSetupMsg);
    BootObjMan = omInitObjMan(50, 0x2000);
    Hu3DCameraCreate(1);
    HuPrcCreate(BootExec, 100, 0x3000, 0);
    for (i = 0; i < 6; i++) {
        BootLightId[i] = Hu3DGLightCreate(0.0f, 2000.0f, 100.0f, 0.0f, -1.0f, -0.05f, 160, 160, 160);
        Hu3DGLightInfinitytSet(BootLightId[i]);
    }
    Hu3DBGColorSet(0, 0, 0);
    history = omOvlHisGet(0);
    omOvlHisChg(0, history->ovl, 1, history->stat);
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i].charNo = GwPlayerConf[i].padNo = i;
    }
    BootCounterProc = HuPrcChildCreate(BootCounterExec, 0x2000, 0x2000, 0, (HUPROCESS *)BootObjMan);
}

#define BOOT_SKIP_BTN (PAD_BUTTON_A | PAD_BUTTON_START)
#define BOOT_MS_SINCE(start) OSTicksToMilliseconds(OSGetTick() - (start))

/* Boot process: progressive prompt, warning, Nintendo logo, opening movie and title; leaves via omOvlCallEx(5). */
void BootExec(void)
{
    HUPROCESS *process;
    HUSPR_GROUPID group;
    HUSPRID nintendoSprite;
    HUSPRID titleSprite;
    HUSPRID waitSprite;
    ANIMDATA *anim;
    s32 firstRun;
    s16 asyncStat;
    s16 frame;
    OSTick start;
    void *buf;
    s16 language;

    process = HuPrcCurrentGet();
    firstRun = FALSE;
    asyncStat = -1;

    if (omovlevtno == 0 && VIGetTvFormat() != VI_MPAL) {
        BootProgExec();
    }
    if (omovlevtno == 0) {
        BootWarningExec();
    }

    group = HuSprGrpCreate(3);
    anim = HuSprAnimRead(NintendoDataDecode());
    nintendoSprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 0, nintendoSprite);
    HuSprPosSet(group, 0, 288.0f, 240.0f);
    HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);

    if (omovlevtno != 0) {
        HuAudSndGrpSetSet(8);

        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00004, 0x10000000, 2));
        titleSprite = HuSprCreate(anim, 0, 0);
        HuSprGrpMemberSet(group, 1, titleSprite);
        HuSprPosSet(group, 1, 288.0f, 240.0f);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);

        waitSprite = HuSprCreate(HuSprAnimRead(HuDataSelHeapReadNum(0xF00008, 0x10000000, 2)), 0, 0);
        HuSprGrpMemberSet(group, 2, waitSprite);
        HuSprPosSet(group, 2, 288.0f, 206.0f);
        HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);

        HuWinInit(1);
        TitleCreate();
        OpeningCreate();
        NintendoDispF = TRUE;
        firstRun = TRUE;
        goto title_exec;
    } else {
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
            asyncStat = HuDataDirReadAsync(0xF00000);
            while (BOOT_MS_SINCE(start) < 1500) {
                HuPrcVSleep();
            }
            OSReport(BootDmsFmt, BOOT_MS_SINCE(start));
        } else {
            for (frame = 0; frame < 90; frame++) {
                if (HuPadBtnDown[0] & BOOT_SKIP_BTN) {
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

            anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00004, 0x10000000, 2));
            titleSprite = HuSprCreate(anim, 0, 0);
            HuSprGrpMemberSet(group, 1, titleSprite);
            HuSprPosSet(group, 1, 288.0f, 240.0f);
            HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);

            waitSprite = HuSprCreate(HuSprAnimRead(HuDataSelHeapReadNum(0xF00008, 0x10000000, 2)), 0, 0);
            HuSprGrpMemberSet(group, 2, waitSprite);
            HuSprPosSet(group, 2, 288.0f, 206.0f);
            HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);

            while (BOOT_MS_SINCE(start) < 1000) {
                HuPrcVSleep();
            }
            OSReport(BootDmsFmt, BOOT_MS_SINCE(start));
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
            OpeningCreate();
            while (BOOT_MS_SINCE(start) < 1500) {
                HuPrcVSleep();
            }
            OSReport(BootDmsFmt, BOOT_MS_SINCE(start));
        } else {
            for (frame = 0; frame < 90; frame++) {
                if (HuPadBtnDown[0] & BOOT_SKIP_BTN) {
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
        HuPrcSleep(60);

        HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(group, 2, HUSPR_ATTR_DISPOFF);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }

        if (NintendoDispF == FALSE) {
            HuPrcSleep(60);
        } else {
            for (frame = 0; frame < 60; frame++) {
                if (HuPadBtnDown[0] & BOOT_SKIP_BTN) {
                    break;
                }
                HuPrcVSleep();
            }
        }

        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);

        if (NintendoDispF == FALSE) {
            HuDataDirClose(0xF00000);
            buf = HuMemDirectMallocNum(3, msmSysGetSampSize(0), 0x10000000);
            msmSysLoadGroup(0, buf, 0);
            HuMemDirectFree(buf);
            msmSysSetGroupLoadMode(1);
            HuAudSndGrpSetSet(8);
        }
    }

opening_exec:
    OpeningExec(1);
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

        HuSprAttrSet(group, 0, HUSPR_ATTR_DISPOFF);
        HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
        HuSprAttrReset(group, 2, HUSPR_ATTR_DISPOFF);
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
        while (WipeCheckEnd()) {
            HuPrcVSleep();
        }
        HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);
        HuPrcSleep(90);
        goto opening_exec;
    }

    HuPrcSleep(60);
    OpeningKill();
    HuDataDirClose(0xF00000);
    HuAudSStreamAllFadeOut(1000);
    asyncStat = HuDataDirReadAsync(0x2D0000);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    while (!HuDataGetAsyncStat(asyncStat)) {
        HuPrcVSleep();
    }

    if (omSysExitReq != 0) {
        omOvlReturnEx(1, 1);
    } else {
        omOvlCallEx(5, 1, 0, 0);
    }

    for (frame = 0; frame < 4; frame++) {
        GwPlayerConf[frame].charNo = -1;
    }
    language = GwLanguage;
    GwCommon.language = language;
    GwCommonOrig.language = GwLanguage;

    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

/* Progressive-scan prompt: first boot on NTSC with a component cable (or B held) asks 480p yes/no. */
void BootProgExec(void)
{
    HUSPR_GROUPID group;
    HUSPRID sprite;
    s16 frame;
    ANIMDATA *anim;
    s16 selection;

    selection = 0;
    if (OSGetResetCode() != 0) {
        return;
    }

    if (VIGetDTVStatus() != 1) {
        RenderMode = &GXNtsc480IntDf;
        VIConfigure(&GXNtsc480IntDf);
        VIFlush();
        return;
    }

    if (OSGetProgressiveMode() == 0) {
        if (!((HuPadBtn[0] | HuPadBtn[1] | HuPadBtn[2] | HuPadBtn[3]) & PAD_BUTTON_B)) {
            return;
        }
    }

    if (OSGetProgressiveMode() == 1) {
        RenderMode = &GXNtsc480IntDf;
        VIConfigure(&GXNtsc480IntDf);
        VIFlush();
    }

    group = HuSprGrpCreate(3);

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00005, 0x10000000, 2));
    sprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 0, sprite);
    HuSprPosSet(group, 0, 288.0f, 240.0f);

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00009, 0x10000000, 2));
    sprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 1, sprite);
    HuSprPosSet(group, 1, BootProgPos[selection * 2], BootProgPos[selection * 2 + 1]);

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF0000A, 0x10000000, 2));
    sprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 2, sprite);
    HuSprPosSet(group, 2, BootProgPos[selection * 2], BootProgPos[selection * 2 + 1]);
    HuSprAttrSet(group, 2, HUSPR_ATTR_DISPOFF);

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    for (frame = 0; frame < 600; frame++) {
        if ((HuPadDStkDown[0] | HuPadDStkDown[1] | HuPadDStkDown[2] | HuPadDStkDown[3]) & 3) {
            selection ^= 1;
            HuSprPosSet(group, 1, BootProgPos[selection * 2], BootProgPos[selection * 2 + 1]);
            frame = 0;
        }
        if ((HuPadBtnDown[0] | HuPadBtnDown[1] | HuPadBtnDown[2] | HuPadBtnDown[3]) & PAD_BUTTON_A) {
            HuSprAttrSet(group, 1, HUSPR_ATTR_DISPOFF);
            HuSprPosSet(group, 2, BootProgPos[selection * 2], BootProgPos[selection * 2 + 1]);
            HuSprAttrReset(group, 2, HUSPR_ATTR_DISPOFF);
            break;
        }
        HuPrcVSleep();
    }

    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    if (selection == 0) {
        OSSetProgressiveMode(1);
        RenderMode = &GXNtsc480Prog;
        VIConfigure(&GXNtsc480Prog);
        VIFlush();
        HuPrcSleep(100);
    } else {
        OSSetProgressiveMode(0);
        GXSetCopyFilter(RenderMode->aa, RenderMode->sample_pattern, GX_TRUE, RenderMode->vfilter);
    }

    HuSprGrpKill(group);

    group = HuSprGrpCreate(1);
    if (selection == 0) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00006, 0x10000000, 2));
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00007, 0x10000000, 2));
    }
    sprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 0, sprite);
    HuSprPosSet(group, 0, 288.0f, 240.0f);

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    HuPrcSleep(60);
    for (frame = 0; frame < 180; frame++) {
        if ((HuPadBtnDown[0] | HuPadBtnDown[1] | HuPadBtnDown[2] | HuPadBtnDown[3]) & PAD_BUTTON_A) {
            break;
        }
        HuPrcVSleep();
    }

    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuSprGrpKill(group);
    HuPrcSleep(30);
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

/* Free camera on pad 0 (needs CameraMoveEnable[0]): stick orbits, L/R zoom, sub stick pans. */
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

    eye.x = LangCamView[0].x + (LangCamAngle[0] * (sin(M_PI * LangCamRot[0].y / 180.0) * cos(M_PI * LangCamRot[0].x / 180.0)));
    eye.y = LangCamView[0].y + (LangCamAngle[0] * -sin(M_PI * LangCamRot[0].x / 180.0));
    eye.z = LangCamView[0].z + (LangCamAngle[0] * (cos(M_PI * LangCamRot[0].y / 180.0) * cos(M_PI * LangCamRot[0].x / 180.0)));

    delta.x = LangCamView[0].x - eye.x;
    delta.y = LangCamView[0].y - eye.y;
    delta.z = LangCamView[0].z - eye.z;

    up.x = sin(M_PI * LangCamRot[0].y / 180.0) * sin(M_PI * LangCamRot[0].x / 180.0);
    up.y = cos(M_PI * LangCamRot[0].x / 180.0);
    up.z = cos(M_PI * LangCamRot[0].y / 180.0) * sin(M_PI * LangCamRot[0].x / 180.0);

    rotZ = LangCamRot[0].z;

    roll.x = (up.x * ((delta.x * delta.x) + ((1.0f - (delta.x * delta.x)) * cos(M_PI * rotZ / 180.0)))) +
             (up.y * (((delta.x * delta.y) * (1.0 - cos(M_PI * rotZ / 180.0))) - (delta.z * sin(M_PI * rotZ / 180.0)))) +
             (up.z * (((delta.x * delta.z) * (1.0 - cos(M_PI * rotZ / 180.0))) + (delta.y * sin(M_PI * rotZ / 180.0))));

    roll.y = (up.x * (((delta.x * delta.y) * (1.0 - cos(M_PI * rotZ / 180.0))) + (delta.z * sin(M_PI * rotZ / 180.0)))) +
             (up.y * ((delta.y * delta.y) + ((1.0f - (delta.y * delta.y)) * cos(M_PI * rotZ / 180.0)))) +
             (up.z * (((delta.y * delta.z) * (1.0 - cos(M_PI * rotZ / 180.0))) - (delta.x * sin(M_PI * rotZ / 180.0))));

    roll.z = (up.x * (((delta.x * delta.z) * (1.0 - cos(M_PI * rotZ / 180.0))) - (delta.y * sin(M_PI * rotZ / 180.0)))) +
             (up.y * (((delta.y * delta.z) * (1.0 - cos(M_PI * rotZ / 180.0))) + (delta.x * sin(M_PI * rotZ / 180.0)))) +
             (up.z * ((delta.z * delta.z) + ((1.0f - (delta.z * delta.z)) * cos(M_PI * rotZ / 180.0))));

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

/* Decodes a packed image whose first two words are its size and decode type. */
void *WarningDataDecode(u32 *src)
{
    u32 size;
    void *dst;
    s32 decodeType;

    size = *src++;
    dst = HuMemDirectMalloc(2, size);
    decodeType = *src++;
    if (dst) {
        HuDecodeData(src, dst, size, decodeType);
    }
    return dst;
}

/* First boot only: shows the warning sprite, then a blinking "press start" sprite until any pad
 * button is pressed (after 0x5A frames) or WARNING_MAX_WAIT frames pass. */
void BootWarningExec(void)
{
    HUSPR_GROUPID group;
    HUSPRID sprite;
    s16 phaseSign;
    ANIMDATA *anim;
    u32 *warningPacked;
    u32 warningSize;
    void *warningRawData;
    void *warningAnimData;
    s32 warningDecodeType;
    u32 *pressStartPacked;
    u32 pressStartSize;
    void *pressStartRawData;
    void *pressStartAnimData;
    s32 pressStartDecodeType;
    s16 frame;
    f32 scaleX;
    f32 scaleY;
    f32 tpLevel;
    f32 tpLevelStack[1];
    s16 language;

    language = OSGetLanguage();
    scaleX = 0.94736844f;
    scaleY = 1.0714285f;

    group = HuSprGrpCreate(2);

    warningPacked = (u32 *)warningData;
    warningSize = *warningPacked++;
    warningRawData = HuMemDirectMalloc(2, warningSize);
    warningDecodeType = *warningPacked++;
    if (warningRawData) {
        HuDecodeData(warningPacked, warningRawData, warningSize, warningDecodeType);
    }
    warningAnimData = warningRawData;
    anim = HuSprAnimRead(warningAnimData);
    sprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 0, sprite);
    HuSprPosSet(group, 0, 288.0f, 224.0f * scaleY);
    HuSprScaleSet(group, 0, scaleX, scaleY);

    pressStartPacked = (u32 *)warningPressStartData;
    pressStartSize = *pressStartPacked++;
    pressStartRawData = HuMemDirectMalloc(2, pressStartSize);
    pressStartDecodeType = *pressStartPacked++;
    if (pressStartRawData) {
        HuDecodeData(pressStartPacked, pressStartRawData, pressStartSize, pressStartDecodeType);
    }
    pressStartAnimData = pressStartRawData;
    anim = HuSprAnimRead(pressStartAnimData);
    sprite = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(group, 1, sprite);
    HuSprPosSet(group, 1, 288.0f, 383.0f * scaleY);
    HuSprDispOff(group, 1);
    HuSprScaleSet(group, 1, scaleX, scaleY);

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }

    HuPrcSleep(0x5A);
    tpLevelStack[0] = 0.0f;
    phaseSign = 1;
    HuSprDispOn(group, 1);
    frame = 0;
    while (frame < 0xDB6 && !(HuPadBtnDown[0] | HuPadBtnDown[1] | HuPadBtnDown[2] | HuPadBtnDown[3])) {
        if (frame != 0 && (frame % 30) == 0) {
            phaseSign = -phaseSign;
        }
        tpLevel = (f32)(frame % 30) / 30.0f;
        if (phaseSign < 0) {
            tpLevel = 1.0f - tpLevel;
        }
        HuSprTPLvlSet(group, 1, tpLevel);
        HuPrcVSleep();
        frame++;
    }

    HuSprDispOff(group, 1);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuSprGrpKill(group);
    HuPrcSleep(30);
}

/* One sine period: returns to start. */
f32 EaseSin360(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

static f32 AbsF(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

/* The title OMOBJ's objFunc. After BootFrameCount reaches 600 it bounces model 10 (TitleVar1A, 0..0x78), swings
 * the head hook of model 12 with a state machine (TitleVar24: 0 sway, 1 fade out, 2 wait, 3 rest), walks model 13
 * along a bezier (TitleVar18) and then bobs it (TitleVar10), and always pulses the title sprite (TitleVar0C/0E). */
void TitleObjUpdate(OMOBJ *obj)
{
    f32 swing;
    f32 absSin;
    f32 scale;
    f32 scaleX;
    f32 scaleY;
    s16 total;

    if (BootFrameCount >= 0x258) {
        if (TitleVar1A == 0x78) {
            TitleVar1A = 0;
        } else {
            if (TitleVar1A >= 0 && TitleVar1A <= 0x3C) {
                absSin = sin(M_PI * (TitleVar1A * 6) / 180.0);
                absSin = AbsF(absSin);
                TitleVar1C = 200.0 * absSin;
                Hu3DModelPosSet(obj->mdlId[10], TitlePosTbl[10].x, TitlePosTbl[10].y + TitleVar1C, TitlePosTbl[10].z);
                if (TitleVar1A == 0) {
                    Hu3DMotionSet(obj->mdlId[10], obj->mtnId[12]);
                    Hu3DMotionTimeSet(obj->mdlId[10], 30.0f);
                } else if (TitleVar1A == 0x1E) {
                    Hu3DMotionTimeSet(obj->mdlId[10], 29.0f);
                }
                Hu3DModelAttrReset(obj->mdlId[10], 1);
            } else if (TitleVar1A == 0x3D) {
                Hu3DMotionSet(obj->mdlId[10], obj->mtnId[10]);
                Hu3DModelAttrSet(obj->mdlId[10], 0x40000001);
                Hu3DModelAttrSet(obj->mdlId[10], 1);
            }
            TitleVar1A++;
        }
    }
    swing = 0.0f;
    switch (TitleVar24) {
        case 0: {
            s16 ang = TitleVar22;
            swing = 10.0 + 10.0 * sin(M_PI * ((TitleVar22 + 270) % 360) / 180.0);
            Hu3DMotionForceSet(obj->mdlId[12], TitleHookName, 0x100, swing);
            TitleVar22++;
            TitleVar20++;
            if (TitleVar20 > 0x12C && swing < 0.001) {
                Hu3DMotionAttrSet(obj->mtnId[14], 1);
                Hu3DMotionShiftSet(obj->mdlId[12], obj->mtnId[14], 40.0f, 12.0f, 0x40000001);
                TitleVar24 = 3;
                TitleVar20 = 0;
            }
            break;
        }
        case 1:
            TitleVar22++;
            if (TitleVar22 >= 0xB4) {
                total = TitleVar22 - 0xB4;
                swing = 10.0 + 10.0 * sin(M_PI * ((total * 10 + 270) % 360) / 180.0);
                if (fabs(swing - 20.0) < 0.001) {
                    swing = 20.0f;
                    TitleVar22 = 0;
                    TitleVar2C = TitleVar24;
                    TitleVar24 = 2;
                }
                Hu3DMotionForceSet(obj->mdlId[12], TitleHookName, 0x100, swing);
            }
            break;
        case 2:
            if (TitleVar22++ == 0x78) {
                if (TitleVar2C == 1) {
                    TitleVar22 = 0xB4;
                } else {
                    TitleVar22 = 0;
                }
                if (TitleVar2C == 1) {
                    TitleVar2C = TitleVar24;
                    TitleVar24 = 0;
                } else {
                    TitleVar2C = TitleVar24;
                    TitleVar24 = frandmod(2) == 0 ? 0 : 1;
                }
            }
            break;
        case 3:
            if (TitleVar20 > 0x78) {
                Hu3DMotionSpeedSet(obj->mdlId[12], 1.0f);
                Hu3DMotionShiftSet(obj->mdlId[12], obj->mtnId[13], 0.0f, 20.0f, 0x40000001);
                TitleVar20 = 0;
                TitleVar22 = 0;
                TitleVar2C = TitleVar24;
                TitleVar24 = 2;
            } else {
                TitleVar20++;
            }
            break;
    }
    if (BootFrameCount == 0) {
        HuVecF initPos = { -335.0f, -260.0f, -1200.0f };
        TitleVar18 = 0;
    } else if (BootFrameCount >= 0x258) {
        HuVecF start = { -335.0f, -260.0f, -1200.0f };
        HuVecF control;
        HuVecF end = { -337.0f, 266.0f, -730.0f };
        s16 frames;

        control.x = (start.x + end.x) / 2.0;
        control.y = (start.y + end.y) / 2.0;
        control.z = (start.z + end.z) / 2.0;
        control.y += 800.0;
        frames = 0x78;
        Hu3DModelAttrReset(obj->mdlId[13], 1);
        if (TitleVar18 == frames) {
            Hu3DModelPosSetV(obj->mdlId[13], &end);
            Hu3DModelScaleSet(obj->mdlId[13], 2.0f / 3.0f, 2.0f / 3.0f, 2.0f / 3.0f);
        } else {
            scale = 2.0 / 3.0 * (f32)TitleVar18 / (f32)frames;
            ModelMoveBezierFace(obj->mdlId[13], &start, &control, &end, (f32)TitleVar18++, (f32)frames, 0.0f);
            Hu3DModelScaleSet(obj->mdlId[13], scale, scale, scale);
        }
    }
    if (BootFrameCount >= 0x258 && TitleVar18 >= 0x78) {
        HuVecF pos;

        Hu3DModelPosGet(obj->mdlId[13], &pos);
        TitleVar14 = 30.0 * sin(M_PI * (TitleVar10++ + 180) / 180.0);
        TitleVar10 = TitleVar10 % 360;
        pos.y += TitleVar14;
        Hu3DModelPosSetV(obj->mdlId[13], &pos);
    }
    if (Hu3DMotionEndCheck(obj->mdlId[17])) {
        Hu3DModelAttrSet(obj->mdlId[17], 1);
        Hu3DModelAttrSet(obj->mdlId[17], 0x40000002);
        Hu3DModelAttrReset(obj->mdlId[18], 1);
        Hu3DModelAttrReset(obj->mdlId[18], 0x40000002);
        Hu3DModelAttrSet(obj->mdlId[18], 0x40000001);
    }
    scaleX = EaseSin360(1.2f, 1.1f, TitleVar0C, 30.0f);
    scaleY = EaseSin360(1.2f, 1.1f, TitleVar0E, 30.0f);
    HuSprScaleSet(TitleSprGrp, 0, scaleX, scaleY);
    TitleVar0C++;
    if (TitleVar0C >= 30) {
        TitleVar0C -= 30;
    }
    TitleVar0E++;
    if (TitleVar0E >= 30) {
        TitleVar0E -= 30;
    }
}

/* omAddObjEx callback of TitleCreate: builds the 12 title character/prop models, the two hook models
 * and the sprite group; everything starts hidden (TitleShow reveals it). */
void TitleObjInit(OMOBJ *obj)
{
    HUSPR_GROUPID group;
    HUSPRID sprite;
    ANIMDATA *anim;
    s16 j;
    s16 i;

    obj->mdlId[0xE] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0004A, 0x10000000, 2));
    Hu3DModelAttrSet(obj->mdlId[0xE], 0x40000001);
    obj->mdlId[0xF] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0004B, 0x10000000, 2));
    Hu3DModelAttrSet(obj->mdlId[0xF], 0x40000001);
    obj->mdlId[0x10] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0004F, 0x10000000, 2));
    Hu3DModelAttrSet(obj->mdlId[0x10], 0x40000002);
    obj->mdlId[0x11] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0004D, 0x10000000, 2));
    obj->mdlId[0x12] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0004E, 0x10000000, 2));
    Hu3DModelAttrSet(obj->mdlId[0x11], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[0x12], 0x40000002);
    Hu3DModelAttrSet(obj->mdlId[0x11], 0x10000000);
    Hu3DModelAttrSet(obj->mdlId[0x12], 0x10000000);

    {
        s16 charId[12] = { 2, 8, 8, 8, 8, -1, 8, 16, 16, 16, -1, 16 };

        for (i = 0, j = 0; i <= 11; i++) {
            if (i == 5 || i == 10) {
                obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF00050 + i, 0x10000000, 2));
                obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[i], HuDataSelHeapReadNum(0xF0005E + i, 0x10000000, 2));
            } else if (i == 0) {
                if (CharMotionAMemPGet(0) == 0) {
                    CharMotionInit(0);
                }
                obj->mdlId[i] = CharModelMotListCreate(0, charId[0], TitleDataNumTbl, OpeningCharMdl);
                obj->mtnId[i] = CharMotionCreate(0, 0xF0005E);
                CharModelVoiceFlagSet(0, 0);
                CharModelVoiceVolSet(0, 0);
                j++;
            } else {
                if (CharMotionAMemPGet(j) == 0) {
                    CharMotionInit(j);
                }
                obj->mdlId[i] = CharModelCreate(j, charId[i]);
                obj->mtnId[i] = CharMotionCreate(j, 0xF0005E + i);
                CharModelVoiceFlagSet(j, 0);
                CharModelVoiceVolSet(j, 0);
                j++;
            }
        }
    }
    obj->mtnId[0xC] = Hu3DJointMotion(obj->mdlId[0xA], HuDataSelHeapReadNum(0xF0006A, 0x10000000, 2));
    obj->mdlId[0xC] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0005C, 0x10000000, 2));
    obj->mtnId[0xD] = Hu3DJointMotion(obj->mdlId[0xC], HuDataSelHeapReadNum(0xF0006B, 0x10000000, 2));
    obj->mtnId[0xE] = Hu3DJointMotion(obj->mdlId[0xC], HuDataSelHeapReadNum(0xF0002B, 0x10000000, 2));
    Hu3DMotionSet(obj->mdlId[0xC], obj->mtnId[0xD]);
    Hu3DModelAttrSet(obj->mdlId[0xC], 0x40000001);
    Hu3DModelAttrSet(obj->mdlId[0xC], 0x10000000);
    obj->mdlId[0xD] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0005D, 0x10000000, 2));
    {
        HuVecF pos = { -335.0f, -260.0f, -1200.0f };

        Hu3DModelPosSetV(obj->mdlId[0xD], &pos);
    }
    Hu3DModelRotSetV(obj->mdlId[0xD], &TitleRotTbl[12]);
    Hu3DModelAttrSet(obj->mdlId[0xD], 0x40000001);
    Hu3DModelAttrSet(obj->mdlId[0xD], 0x10000000);
    Hu3DModelHookSet(obj->mdlId[0xD], TitleHookName2, obj->mdlId[0xC]);
    Hu3DModelScaleSet(obj->mdlId[0xD], 2.0f / 3.0f, 2.0f / 3.0f, 2.0f / 3.0f);

    group = HuSprGrpCreate(2);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00001, 0x10000000, 2));
    sprite = HuSprCreate(anim, 0x2000, 0);
    HuSprGrpMemberSet(group, 0, sprite);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF00002, 0x10000000, 2));
    sprite = HuSprCreate(anim, 0x2000, 0);
    HuSprGrpMemberSet(group, 1, sprite);
    HuSprGrpPosSet(group, 288.0f, 0.0f);
    HuSprPosSet(group, 0, 0.0f, 390.0f);
    HuSprPosSet(group, 1, 0.0f, 428.0f);
    TitleSprGrp = group;

    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    HuSprGrpAttrSet(TitleSprGrp, 4);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Shows the title scene: resets models to their start poses and motions, sets lights, layers and the title state. */
void TitleShow(void)
{
    OMOBJ *obj = TitleObj;
    s16 i;
    s16 j;

    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        if (i != 10) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
        }
    }
    HuSprGrpAttrReset(TitleSprGrp, 4);
    for (i = 0, j = 0; i < 12; i++, j++) {
        Hu3DModelPosSetV(obj->mdlId[j], &TitlePosTbl[i]);
        Hu3DModelRotSetV(obj->mdlId[j], &TitleRotTbl[i]);
        Hu3DMotionSet(obj->mdlId[j], obj->mtnId[j]);
        Hu3DModelAttrSet(obj->mdlId[j], 0x40000001);
        Hu3DModelAttrSet(obj->mdlId[j], 0x10000000);
        if (j != 0) {
            if (TitlePosTbl[i].x > 20.0) {
                Hu3DModelRotSet(obj->mdlId[j], TitleRotTbl[i].x, 10.0 + TitleRotTbl[i].y, TitleRotTbl[i].z);
            } else {
                Hu3DModelRotSet(obj->mdlId[j], TitleRotTbl[i].x, TitleRotTbl[i].y - 10.0, TitleRotTbl[i].z);
            }
        } else {
            Hu3DModelScaleSet(obj->mdlId[0], 1.2f, 1.2f, 1.2f);
        }
    }
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    Hu3DGLightPosSet(BootLightId[0], 0.0f, 250.0f, 2000.0f, 0.0f, -0.5f, -1.0f);
    Hu3DGLightColorSet(BootLightId[0], 0x70, 0x70, 0x70, 0xFF);
    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        for (j = 1; j <= 5; j++) {
            Hu3DModelLightBitReset(obj->mdlId[i], BootLightId[j]);
        }
        Hu3DModelLightBitSet(obj->mdlId[i], BootLightId[0]);
    }
    Hu3DModelCameraInfoSet(obj->mdlId[14], 1);
    Hu3DMotionTimeSet(obj->mdlId[8], Hu3DMotionMaxTimeGet(obj->mdlId[8]) / 2.0);
    Hu3DModelAttrReset(obj->mdlId[16], 0x40000002);
    Hu3DMotionTimeSet(obj->mdlId[17], 0.0f);
    Hu3DModelAttrReset(obj->mdlId[17], 0x40000002);
    Hu3DMotionTimeSet(obj->mdlId[18], 0.0f);
    Hu3DModelAttrSet(obj->mdlId[18], 1);
    Hu3DModelAttrSet(obj->mdlId[18], 0x40000002);
    Hu3DModelLayerSet(obj->mdlId[14], 0);
    Hu3DModelLayerSet(obj->mdlId[15], 1);
    Hu3DModelLayerSet(obj->mdlId[16], 2);
    Hu3DModelLayerSet(obj->mdlId[17], 3);
    Hu3DModelLayerSet(obj->mdlId[18], 3);
    TitleVar10 = 0;
    TitleVar14 = 0.0f;
    TitleVar18 = 0;
    TitleVar1A = 0;
    TitleVar1C = 0.0f;
    TitleVar22 = 0;
    TitleVar24 = 0;
    TitleVar2C = TitleVar24;
    obj->objFunc = TitleObjUpdate;
    HuPrcVSleep();
}

/* Hides the title scene: shows every title model again, restores the first model's pose and clears the title state. */
void TitleHide(void)
{
    OMOBJ *obj = TitleObj;
    s16 i;

    for (i = 0; i < TITLE_MODEL_NUM; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
    }
    HuSprGrpAttrSet(TitleSprGrp, 4);
    Hu3DMotionTimeSet(obj->mdlId[16], 0.0f);
    Hu3DModelAttrSet(obj->mdlId[16], 0x40000002);
    Hu3DAmbColorSet(1.0f, 1.0f, 1.0f);
    Hu3DModelScaleSet(obj->mdlId[0], 1.0f, 1.0f, 1.0f);
    Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelPosSetV(obj->mdlId[13], &TitlePosTbl[12]);
    obj->objFunc = NULL;
    TitleVar0C = 0;
    TitleVar0E = 0;
    TitleVar10 = 0;
    TitleVar14 = 0.0f;
    TitleVar18 = 0;
    TitleVar1A = 0;
    TitleVar1C = 0.0f;
    TitleVar20 = 0;
    TitleVar22 = 0;
    TitleVar24 = 0;
    TitleVar2C = TitleVar24;
    HuPrcVSleep();
}

void TitleCreate(void)
{
    if (TitleObj == NULL) {
        TitleObj = omAddObjEx(BootObjMan, 0x1000, 0x20, 0x20, -1, TitleObjInit);
        HuPrcVSleep();
    }
}

/* Runs the title screen: shows it, waits for Start for TITLE_WAIT_FRAMES and returns 1 if pressed, 0 on timeout. */
s32 TitleExec(s32 firstRun)
{
    s16 i;

    HuPrcSleep(5);
    OpeningCamMotionOff();
    TitleShow();
    WipeCreate(1, 0, 30);
    HuPrcSleep(10);
    HuAudSStreamPlay(1);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    for (i = 0; i < TITLE_WAIT_FRAMES; i++) {
        HuPrcVSleep();
        if (HuPadBtnDown[0] & PAD_BUTTON_START) {
            HuAudFXPlay(0x38B);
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
