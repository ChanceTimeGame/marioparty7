#include "dolphin.h"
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

/* No math.h: it would emit sqrtf's _half/_three statics into this unit's .rodata, which the original has once (main.c). */
#define M_PI 3.141592653589793
extern double sin(double x);
extern double cos(double x);
extern double atan2(double y, double x);
extern double acos(double x);
extern double fabs(double x);
extern float sqrtf(float x);

s32 LangFlagData[LANG_NUM] = {
    0x00F0000D, 0x00F00011, 0x00F00010, 0x00F0000F, 0x00F0000E,
}; /* 0x40788 data numbers 0xF0000D.. of the 5 flag bitmaps */
char LangFlagBmpName[] = "flag"; /* 0x4079C "flag" */
char OsLanguageFmt[] = "OS Language %d\n"; /* 0x407A1 "OS Language %d\n" */

/* Leftover language picker: 5 flag models on a circle (72 deg apart), the front one is the choice. */
s32 LanguageSelect(void)
{
    HU3D_MODELID mdl[LANG_NUM];
    HUWINID win[3];
    HuVec2f size;
    s16 sel;
    s16 i;
    s16 j;
    s16 changed;
    HUSPR_GROUPID grp;
    ANIMDATA *anim;
    void *buf;
    HUWIN *w;
    HUSPRID spr;
    s16 choice;
    OMOBJ *camObj;
    s16 lang;
    f32 t;
    f32 x;
    f32 z;

    if (GwLanguage == -1) {
        sel = 0;
    } else {
        sel = GwLanguage - 1;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i].charNo = i;
    }
    grp = HuSprGrpCreate(1);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xF0000B, 0x10000000, 2));
    spr = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprDrawNoSet(grp, 0, 127);
    HuSprPosSet(grp, 0, 288.0f, 240.0f);
    HuSprTPLvlSet(grp, 0, 1.0f);
    Hu3DFogSet(350.0f, 2000.0f, 128, 128, 128);
    LangCamRot[0].x = -20.0f;
    LangCamRot[0].y = 0.0f;
    LangCamRot[0].z = 0.0f;
    LangCamView[0].x = 0.0f;
    LangCamView[0].y = 20.0f;
    LangCamView[0].z = -7.0f;
    LangCamAngle[0] = 600.0f;
    Hu3DCameraPerspectiveSet(1, 60.0f, 20.0f, 5000.0f, 1.2f);
    camObj = omAddObjEx(BootObjMan, 0x7FDA, 0, 0, -1, CameraOutView);
    WipeCreate(1, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    if (!NintendoDispF) {
        HuWindowInit();
        buf = HuMemDirectMalloc(2, msmSysGetSampSize(0));
        msmSysLoadGroup(0, buf, 0);
        HuMemDirectFree(buf);
    }
    for (i = 0; i < LANG_NUM; i++) {
        mdl[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xF0000C, 0x10000000, 2));
        anim = HuSprAnimRead(HuDataSelHeapReadNum(LangFlagData[i], 0x10000000, 2));
        Hu3DAnimCreate(anim, mdl[i], LangFlagBmpName);
        Hu3DModelPosSet(mdl[i], 200.0 * sin(M_PI * (i * 72) / 180.0), 70.0f, (200.0 * cos(M_PI * (i * 72) / 180.0)));
        Hu3DModelRotSet(mdl[i], -20.0f, 0.0f, 0.0f);
    }
    for (j = 1; j <= 30; j++) {
        t = 1.0 - j / 30.0;
        for (i = 0; i < LANG_NUM; i++) {
            Hu3DModelPosSet(mdl[i], (200.0f + 300.0f * t) * sin(M_PI * (180.0f * t + (i * 72) + (sel * 72)) / 180.0), 70.0f, ((200.0f + 300.0f * t) * cos(M_PI * (180.0f * t + (i * 72) + (sel * 72)) / 180.0)));
        }
        HuPrcVSleep();
    }
    HuWinInit(0);
    HuWinMesMaxSizeGet(5, &size, 0x300000, 0x300003, 0x300006, 0x300009, 0x30000C);
    win[0] = HuWinExCreateFrame(-10000.0f, 50.0f, size.x, size.y, -1, 0);
    HuWinAttrSet(win[0], 0x800);
    HuWinMesSet(win[0], 0x300000 + sel * 3);
    HuWinBGTPLvlSet(win[0], 0.0f);
    HuWinMesSpeedSet(win[0], 0);
    HuWinDispOn(win[0]);
    HuWinMesMaxSizeGet(5, &size, 0x300001, 0x300004, 0x300007, 0x30000A, 0x30000D);
    win[1] = HuWinExCreateFrame(-10000.0f, 340.0f, size.x, size.y, -1, 0);
    HuWinAttrSet(win[1], 0x800);
    HuWinMesSet(win[1], 0x300001 + sel * 3);
    HuWinBGTPLvlSet(win[1], 0.0f);
    HuWinMesSpeedSet(win[1], 0);
    HuWinDispOn(win[1]);
    HuWinMesMaxSizeGet(5, &size, 0x300002, 0x300005, 0x300008, 0x30000A, 0x30000E);
    win[2] = HuWinExCreateFrame(-10000.0f, 448.0f - size.y - 10.0f, size.x, size.y, -1, 0);
    HuWinAttrSet(win[2], 0x800);
    w = &winData[win[2]];
    w->padMask = 1;
    changed = 0;
    while (1) {
        if (HuPadDStkDown[0] & 2) {
            HuAudFXPlay(0x25);
            for (j = 0; j <= 10; j++) {
                for (i = 0; i < LANG_NUM; i++) {
                    x = 200.0 * sin(M_PI * (72.0 * sel + (i * 72) - 72.0 * (j / 10.0)) / 180.0);
                    z = 200.0 * cos(M_PI * (72.0 * sel + (i * 72) - 72.0 * (j / 10.0)) / 180.0);
                    Hu3DModelPosSet(mdl[i], x, 70.0f, z);
                }
                HuPrcVSleep();
            }
            sel--;
            if (sel < 0) {
                sel = 4;
            }
            changed = 1;
        } else if (HuPadDStkDown[0] & 1) {
            HuAudFXPlay(0x25);
            for (j = 0; j <= 10; j++) {
                for (i = 0; i < LANG_NUM; i++) {
                    x = 200.0 * sin(M_PI * (72.0 * (j / 10.0) + (72.0 * sel + (i * 72))) / 180.0);
                    z = 200.0 * cos(M_PI * (72.0 * (j / 10.0) + (72.0 * sel + (i * 72))) / 180.0);
                    Hu3DModelPosSet(mdl[i], x, 70.0f, z);
                }
                HuPrcVSleep();
            }
            sel++;
            if (sel >= 5) {
                sel = 0;
            }
            changed = 1;
        }
        if (changed) {
            HuWinMesSet(win[0], 0x300000 + sel * 3);
            HuWinMesSet(win[1], 0x300001 + sel * 3);
            changed = 0;
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(0x27);
            HuWinHomeClear(win[2]);
            HuWinExOpen(win[2]);
            HuWinMesSet(win[2], 0x300002 + sel * 3);
            HuWinMesWait(win[2]);
            choice = HuWinChoiceGet(win[2], 0);
            if (choice == 0) {
                GwLanguage = sel + 1;
                lang = GwLanguage;
                GwCommon.language = lang;
                break;
            }
            HuWinExClose(win[2]);
        }
        if (GwLanguage != -1 && (HuPadBtnDown[0] & PAD_BUTTON_B)) {
            HuAudFXPlay(0x28);
            break;
        }
        HuPrcVSleep();
    }
    WipeCreate(2, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    HuSprGrpKill(grp);
    for (i = 0; i < LANG_NUM; i++) {
        Hu3DModelKill(mdl[i]);
    }
    omDelObjEx(BootObjMan, camObj);
    if (!NintendoDispF) {
        CharInit();
        GMesInit();
    }
    HuWinAllKill();
    HuPrcSleep(2);
    HuWinInit(0);
    Hu3DFogClear();
    return 1;
}

s32 SaveLanguageGet(void)
{
    CARDFileInfo fileInfo;
    s16 lang = -1;

    if (HuCardSlotCheck(0) >= 0 && HuCardMount(0) == 0 && HuCardOpen(0, SLSaveFileName, &fileInfo) == 0
        && HuCardRead(&fileInfo, saveBuf, 0xC000, 0) == 0) {
        SLCurSlotNoSet(0);
        lang = SLSaveLanguageGet();
        if (lang != -1 && lang >= 1 && lang <= LANG_NUM) {
            return lang;
        }
        lang = -1;
    }
    HuCardUnMount(0);
    if (lang == -1) {
        OSReport(OsLanguageFmt, OSGetLanguage());
        switch (OSGetLanguage()) {
            case 0:
                lang = 1;
                break;
            case 1:
                lang = 2;
                break;
            case 2:
                lang = 3;
                break;
            case 3:
                lang = 5;
                break;
            case 4:
                lang = 4;
                break;
            default:
                lang = -1;
                break;
        }
    }
    return lang;
}
