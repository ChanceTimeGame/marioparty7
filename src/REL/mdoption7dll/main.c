#include "dolphin.h"
#include "math.h"
#include "REL/mdoption7dll.h"

/* mdoption7dll: the options menu (MP7-SYS). Four items: microphone, rumble, sound mode and
 * microphone test. main.c is the menu; sub.c has easing and model movement and the message
 * windows (the same helpers as in mdmini7dll and mdsing7dll). Functions are in address order. */

/* Sprite sheets of the menu, in the order of OptionAnim. */
s32 OptionSprFileTbl[22] = {
    0x00B5000B, 0x00B5000C, 0x00B5000D, 0x00B5000E, 0x00B50010, 0x00B50011,
    0x00B50014, 0x00B50013, 0x00B50015, 0x00B50017, 0x00B50019, 0x00B5001A,
    0x00B5001C, 0x00B5000B, 0x00B5001D, 0x00B5001E, 0x00B5001F, 0x00B50020,
    0x00B5000F, 0x00B50012, 0x00B50016, 0x00B50018,
};
/* Number of members of each sprite group. */
s8 OptionGrpMemberNumTbl[17] = {
    3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 4, 2, 2, 2, 2, 10, 6,
};
/* Every sprite of the menu: group, member, sheet, priority, bank. */
OPTION_SPRENTRY OptionSprTbl[56] = {
    { 0, 0, 0, 80, 0 }, /* microphone: use */
    { 0, 1, 1, 80, 0 },
    { 0, 2, 18, 0, 0 },
    { 1, 0, 0, 80, 0 }, /* microphone: do not use */
    { 1, 1, 2, 80, 0 },
    { 1, 2, 18, 0, 2 },
    { 2, 0, 0, 80, 0 }, /* microphone: use the controller */
    { 2, 1, 3, 80, 0 },
    { 2, 2, 18, 0, 1 },
    { 3, 0, 0, 80, 0 }, /* rumble on */
    { 3, 1, 4, 80, 0 },
    { 3, 2, 19, 0, 0 },
    { 4, 0, 0, 80, 0 }, /* rumble off */
    { 4, 1, 5, 80, 0 },
    { 4, 2, 19, 0, 1 },
    { 5, 0, 0, 80, 0 }, /* mono */
    { 5, 1, 6, 80, 0 },
    { 5, 2, 20, 0, 1 },
    { 6, 0, 0, 80, 0 }, /* stereo */
    { 6, 1, 7, 80, 0 },
    { 6, 2, 20, 0, 0 },
    { 7, 0, 0, 80, 0 }, /* surround */
    { 7, 1, 8, 80, 0 },
    { 7, 2, 20, 0, 2 },
    { 8, 0, 0, 80, 0 }, /* microphone test */
    { 8, 1, 9, 80, 0 },
    { 8, 2, 21, 0, 0 },
    { 9, 0, 10, 70, 0 }, /* title */
    { 10, 0, 11, 0, 0 }, /* arrows */
    { 10, 1, 11, 0, 1 },
    { 10, 2, 11, 0, 2 },
    { 10, 3, 11, 0, 3 },
    { 11, 0, 12, 20, 0 }, /* frame of the microphone item */
    { 11, 1, 12, 20, 0 },
    { 12, 0, 12, 20, 0 }, /* frame of the rumble item */
    { 12, 1, 12, 20, 0 },
    { 13, 0, 12, 20, 0 }, /* frame of the sound item */
    { 13, 1, 12, 20, 0 },
    { 14, 0, 12, 20, 0 }, /* frame of the microphone test */
    { 14, 1, 12, 20, 0 },
    { 15, 0, 14, 90, 0 }, /* volume meter */
    { 15, 1, 15, 85, 0 },
    { 15, 2, 17, 85, 0 },
    { 15, 3, 17, 85, 0 },
    { 15, 4, 17, 85, 0 },
    { 15, 5, 17, 85, 0 },
    { 15, 6, 17, 85, 0 },
    { 15, 7, 17, 85, 0 },
    { 15, 8, 17, 85, 0 },
    { 15, 9, 17, 85, 0 },
    { 16, 0, 16, 80, 0 }, /* waves of the microphone */
    { 16, 1, 16, 80, 0 },
    { 16, 2, 16, 80, 0 },
    { 16, 3, 16, 80, 0 },
    { 16, 4, 16, 80, 0 },
    { 16, 5, 16, 80, 0 },
};
/* Frame colours: the outer frame pulses from the first to the second one, the inner frame has the third.
 * The rows are those of mdmini7dll; this menu uses 6 to 9 (item frames) and 10 (microphone waves). */
GXColor OptionColorTbl[11][3] = {
    { { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } },
    { { 0xFF, 0xB2, 0xB4, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 }, { 0xFF, 0x0F, 0x14, 0x00 } },
    { { 0xAE, 0xDC, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 }, { 0x10, 0x97, 0xFF, 0x00 } },
    { { 0xB0, 0xF6, 0xB3, 0x00 }, { 0x00, 0xF6, 0x0C, 0x00 }, { 0x00, 0xF6, 0x0C, 0x00 } },
    { { 0xFC, 0xF4, 0xB3, 0x00 }, { 0xFC, 0xE4, 0x19, 0x00 }, { 0xFC, 0xE4, 0x19, 0x00 } },
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } }, /* microphone */
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } }, /* rumble */
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } }, /* sound */
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } }, /* microphone test */
    { { 0xA9, 0x26, 0xFF, 0x00 }, { 0xE4, 0xBA, 0xFF, 0x00 }, { 0xFF, 0xFF, 0xFF, 0x00 } }, /* waves */
};

/* ---- .bss, last address first ---- */
OPTION_SPROFS OptionSprOfs[32];
ANIMDATA *OptionAnim[22];
s16 OptionGrp[17];
s16 OptionSpr[56];
OPTION_SETTING OptionSetting;
s16 OptionArrowF[4];
f32 OptionArrowScale[4];
f32 OptionArrowScaleHome;
OPTION_WALKER OptionWalker[8];
OPTION_WAVE OptionWave[6];
f32 OptionMeterLevel; /* microphone volume of this frame */
f32 OptionMeterDisp; /* the same, smoothed: number of lit bars */
s16 OptionColorTimer;
OMOBJ *OptionStageSeObj;
OMOBJ *OptionCameraObj;
OMOBJ *OptionCursorObj;
OMOBJ *OptionSlotObj;
OMOBJ *OptionPageObj;
OMOBJ *OptionMeterObj;
OMOBJ *OptionWalkerObj;
OMOBJ *OptionGuideObj;
OMOBJ *OptionStageObj;
OMOBJ *OptionSprOfsObj;
OMOBJMAN *OptionObjMan;
s32 OptionEvtStat;
s32 OptionEvtNo;

/* Plays the voice of character charNo. Not called. */
void OptionCharSePlay(s16 charNo)
{
    s32 se[12] = {
        0x201, 0x1E9, 0x249, 0x2A9, 0x279, 0x1A1, 0x291, 0x1B9, 0x261, 0x1D1, 0x219, 0x231,
    };

    HuAudFXPlay(se[charNo]);
}

void fn_1_9C(void)
{
}

/* Reads the current settings into OptionSetting. A console set to mono forces mono; a saved mono on a console set
 * to stereo becomes stereo. */
void OptionWorkInit(void)
{
    OptionSetting.item = 0;
    switch (GwCommon.vibrateF) {
        case FALSE:
            OptionSetting.rumble = 1;
            break;
        case TRUE:
            OptionSetting.rumble = 0;
            break;
    }
    if (OSGetSoundMode() == OS_SOUND_MODE_MONO) {
        OptionSetting.sound = (GwCommon.outputMode = 0);
    } else if (GwCommon.outputMode != 0) {
        OptionSetting.sound = GwCommon.outputMode;
    } else {
        OptionSetting.sound = (GwCommon.outputMode = 1);
    }
    switch (HuMCMicGet()) {
        case 0:
            OptionSetting.mic = 1;
            break;
        case 1:
            OptionSetting.mic = 0;
            break;
        case 2:
            OptionSetting.mic = 2;
            break;
    }
}

void OptionCameraInit(void)
{
    Hu3DCameraCreate(1);
    OptionCameraObj = omAddObjEx(OptionObjMan, 0x1000, 0x10, 0x10, -1, NULL);
}

/* White static light at (0, 100, 100) along (0, -1, -1). */
void OptionLightInit(void)
{
    HU3D_LIGHTID light;

    light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, TRUE);
}

void OptionShadowInit(void)
{
    OPTION_SHADOW cam = { { 0.0f, 3000.0f, 3000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&cam.camPos, &cam.camUp, &cam.camTarget);
}

/* Reads position and scale of a sprite group and, when prio is set, the priority of its first member. */
void OptionSprGrpInfoGet(s16 grpId, OPTION_SPRXFORM *xform, s16 *prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[grpId];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];

    xform->x = grp->pos.x;
    xform->y = grp->pos.y;
    xform->scale = grp->scale.x;
    if (prio) {
        *prio = spr->prio;
    }
}

/* Ties group grpId (or its member, when not -1) to the position of group src, moved by x and y. */
void OptionSprOfsSet(s16 grpId, s16 member, s16 src, f32 x, f32 y)
{
    s16 i;
    OPTION_SPROFS *ofs;

    for (i = 0, ofs = OptionSprOfs; i < 32; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpId && ofs->member == member) {
            break;
        }
    }
    if (i == 32) {
        for (i = 0, ofs = OptionSprOfs; i < 32; i++, ofs++) {
            if (ofs->active == 0) {
                break;
            }
        }
        if (i == 32) {
            return;
        }
    }
    ofs->active = 1;
    ofs->x = x;
    ofs->y = y;
    ofs->src = src;
    ofs->grp = grpId;
    ofs->member = member;
}

void OptionSprOfsReset(s16 grpId, s16 member)
{
    s16 i;
    OPTION_SPROFS *ofs;

    for (i = 0, ofs = OptionSprOfs; i < 32; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpId && ofs->member == member) {
            ofs->active = 0;
        }
    }
}

void OptionSprOfsClear(void)
{
    s16 i;
    OPTION_SPROFS *ofs;

    for (i = 0, ofs = OptionSprOfs; i < 32; i++, ofs++) {
        ofs->active = 0;
    }
}

/* Every frame: moves the tied sprites with their source group, then the item frames. */
void OptionSprOfsMain(OMOBJ *obj)
{
    OPTION_SPROFS *ofs;
    OPTION_SPRXFORM xform;
    f32 x;
    f32 y;
    s16 i;

    for (i = 0, ofs = OptionSprOfs; i < 32; i++, ofs++) {
        if (ofs->active != 0) {
            OptionSprGrpInfoGet(ofs->src, &xform, NULL);
            x = xform.x + ofs->x;
            y = xform.y + ofs->y;
            if (ofs->member == -1) {
                HuSprGrpPosSet(ofs->grp, x, y);
            } else {
                HuSprPosSet(ofs->grp, ofs->member, x, y);
            }
        }
    }
    OptionFrameMain();
}

void OptionSprOfsInit(OMOBJ *obj)
{
    OptionSprOfsClear();
    obj->objFunc = OptionSprOfsMain;
}

/* Loads the sprite sheets and creates every group and sprite, hidden. */
void OptionSprInit(void)
{
    OPTION_SPRENTRY *ent = OptionSprTbl;
    s16 i;

    for (i = 0; i < 22; i++) {
        OptionAnim[i] = HuSprAnimRead(HuDataSelHeapReadNum(OptionSprFileTbl[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    for (i = 0; i < 17; i++) {
        OptionGrp[i] = HuSprGrpCreate(OptionGrpMemberNumTbl[i]);
    }
    for (i = 0; i < 56; i++, ent++) {
        OptionSpr[i] = HuSprCreate(OptionAnim[ent->anim], ent->prio, ent->bank);
        HuSprGrpMemberSet(OptionGrp[ent->grp], ent->member, OptionSpr[i]);
        HuSprPosSet(OptionGrp[ent->grp], ent->member, 0.0f, 0.0f);
        HuSprScaleSet(OptionGrp[ent->grp], ent->member, 1.0f, 1.0f);
        HuSprZRotSet(OptionGrp[ent->grp], ent->member, 0.0f);
        if (ent->anim == 0) {
            HuSprTPLvlSet(OptionGrp[ent->grp], ent->member, 0.9f);
        }
        if (ent->anim >= 18 && ent->anim <= 21) {
            HuSprPosSet(OptionGrp[ent->grp], ent->member, 0.0f, 34.0f);
        }
    }
    for (i = 0; i < 17; i++) {
        HuSprGrpAttrSet(OptionGrp[i], HUSPR_ATTR_DISPOFF);
    }
    OptionSprOfsObj = omAddObjEx(OptionObjMan, 0x4000, 2, 2, -1, OptionSprOfsInit);
}

/* Fades the title out in 30 frames. */
void OptionTitleFade(OMOBJ *obj)
{
    f32 f = OptionEaseOut(1.0f, 0.0f, obj->work[0], 30.0f);

    HuSprGrpTPLvlSet(OptionGrp[9], f);
    if (++obj->work[0] > 30) {
        HuSprGrpTPLvlSet(OptionGrp[9], 0.0f);
        HuSprGrpAttrSet(OptionGrp[9], HUSPR_ATTR_DISPOFF);
        obj->objFunc = NULL;
    }
}

/* Shows the title (stay != 0) or starts its fade. */
void OptionTitleShow(s16 stay)
{
    OMOBJ *obj = OptionStageObj;

    if (OptionEvtNo == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(OptionGrp[9], 288.0f, 164.0f);
        HuSprGrpAttrReset(OptionGrp[9], HUSPR_ATTR_DISPOFF);
        HuSprBankSet(OptionGrp[9], 0, 4);
        if (stay == 0) {
            obj->objFunc = OptionTitleFade;
        }
    }
}

/* Shows the arrows in mask (1 up, 2 down, 4 left, 8 right) around x, y, relative to group grpNo unless it is -1. */
void OptionArrowShow(u8 mask, s16 grpNo, f32 x, f32 y, f32 distX, f32 distY)
{
    OPTION_SPRXFORM pos = { 0.0f, 0.0f, 0.0f };
    s16 i;

    if (grpNo != -1) {
        OptionSprGrpInfoGet(OptionGrp[grpNo], &pos, NULL);
    }
    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            OptionArrowF[i] = 1;
            HuSprDispOn(OptionGrp[10], i);
            if (i == 0) {
                HuSprPosSet(OptionGrp[10], 0, pos.x + x, pos.y + y - distY);
            }
            if (i == 1) {
                HuSprPosSet(OptionGrp[10], 1, pos.x + x, distY + (pos.y + y));
            }
            if (i == 2) {
                HuSprPosSet(OptionGrp[10], 2, (pos.x + x) - distX, pos.y + y);
            }
            if (i == 3) {
                HuSprPosSet(OptionGrp[10], 3, distX + (pos.x + x), pos.y + y);
            }
        }
    }
}

void OptionArrowHide(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        OptionArrowF[i] = 0;
        HuSprDispOff(OptionGrp[10], i);
    }
}

/* The arrow of the pressed direction jumps to twice its size, with the cursor sound. */
void OptionArrowPush(void)
{
    if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
        OptionArrowScale[0] = 2.0f * OptionArrowScaleHome;
        if (OptionArrowF[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
        OptionArrowScale[1] = 2.0f * OptionArrowScaleHome;
        if (OptionArrowF[1] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
        OptionArrowScale[2] = 2.0f * OptionArrowScaleHome;
        if (OptionArrowF[2] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
        OptionArrowScale[3] = 2.0f * OptionArrowScaleHome;
        if (OptionArrowF[3] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

void OptionArrowScaleSet(f32 scale)
{
    s16 i;

    OptionArrowScaleHome = scale;
    for (i = 0; i < 4; i++) {
        OptionArrowScale[i] = scale;
    }
}

/* Eases the arrows back to their normal size. */
void OptionArrowMain(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        OptionArrowScale[i] = OptionAverage(OptionArrowScale[i], OptionArrowScaleHome, 5);
        HuSprScaleSet(OptionGrp[10], i, OptionArrowScale[i], OptionArrowScale[i]);
    }
}

void OptionArrowInit(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        OptionArrowF[i] = 0;
        OptionArrowScale[i] = 1.0f;
    }
    OptionArrowScaleHome = 1.0f;
}

/* Puts the four item frames behind the panels of the current settings and pulses their colour. */
void OptionFrameMain(void)
{
    OPTION_SPRXFORM xform;
    s16 grp[5] = { 0, 3, 5, 8, 11 };
    s16 prio;
    s16 i;
    s16 j;
    s16 row;
    s32 r;
    s32 g;
    s32 b;

    grp[0] += OptionSetting.mic;
    grp[1] += OptionSetting.rumble;
    grp[2] += OptionSetting.sound;
    for (i = 0; i < 4; i++) {
        OptionSprGrpInfoGet(OptionGrp[grp[i]], &xform, &prio);
        HuSprGrpPosSet(OptionGrp[grp[4] + i], xform.x, xform.y);
        HuSprGrpScaleSet(OptionGrp[grp[4] + i], xform.scale, xform.scale);
        for (j = 0; j < 2; j++) {
            HuSprPriSet(OptionGrp[grp[4] + i], j, prio + j - 5);
        }
        row = i + 6;
        r = OptionColorTbl[row][2].r;
        g = OptionColorTbl[row][2].g;
        b = OptionColorTbl[row][2].b;
        HuSprColorSet(OptionGrp[grp[4] + i], 0, r, g, b);
        row = i + 6;
        r = OptionEaseWave(OptionColorTbl[row][0].r, OptionColorTbl[row][1].r, OptionColorTimer, 30.0f);
        g = OptionEaseWave(OptionColorTbl[row][0].g, OptionColorTbl[row][1].g, OptionColorTimer, 30.0f);
        b = OptionEaseWave(OptionColorTbl[row][0].b, OptionColorTbl[row][1].b, OptionColorTimer, 30.0f);
        HuSprColorSet(OptionGrp[grp[4] + i], 1, r, g, b);
    }
}

/* Shows (dispF != 0) or hides the frame of item itemNo. */
void OptionFrameShow(s16 itemNo, s16 unused, s8 dispF)
{
    s16 grp = itemNo + 11;

    HuSprDispOff(OptionGrp[grp], 0);
    HuSprDispOff(OptionGrp[grp], 1);
    if (dispF != 0) {
        HuSprDispOn(OptionGrp[grp], 1);
    }
}

void OptionCursorMain(OMOBJ *obj)
{
    OptionArrowMain();
    if (++OptionColorTimer > 30) {
        OptionColorTimer = 0;
    }
}

void OptionCursorInit(OMOBJ *obj)
{
    OptionArrowInit();
    OptionColorTimer = 0;
    obj->objFunc = OptionCursorMain;
}

/* Places group grpNo when xform is set; dispF 0 hides it, -1 leaves it, any other value shows it. */
void OptionGrpSet(s16 grpNo, OPTION_SPRXFORM *xform, s16 dispF)
{
    if (xform) {
        HuSprGrpPosSet(OptionGrp[grpNo], xform->x, xform->y);
        HuSprGrpScaleSet(OptionGrp[grpNo], xform->scale, xform->scale);
    }
    if (dispF != -1) {
        if (dispF == 0) {
            HuSprGrpAttrSet(OptionGrp[grpNo], HUSPR_ATTR_DISPOFF);
        } else {
            HuSprGrpAttrReset(OptionGrp[grpNo], HUSPR_ATTR_DISPOFF);
        }
    }
}

/* Hides group grpNo but for two members (-1: none). */
void OptionGrpMemberShow(s16 grpNo, s16 member1, s16 member2)
{
    HuSprGrpAttrSet(OptionGrp[grpNo], HUSPR_ATTR_DISPOFF);
    if (member1 != -1) {
        HuSprDispOn(OptionGrp[grpNo], member1);
    }
    if (member2 != -1) {
        HuSprDispOn(OptionGrp[grpNo], member2);
    }
}

/* OptionSprOfsSet by group number, and sets the scale. */
void OptionGrpOfsSet(s16 grpNo, s16 member, f32 x, f32 y, f32 scale, s16 srcNo)
{
    OptionSprOfsSet(OptionGrp[grpNo], member, OptionGrp[srcNo], x, y);
    if (member == -1) {
        HuSprGrpScaleSet(OptionGrp[grpNo], scale, scale);
    } else {
        HuSprScaleSet(OptionGrp[grpNo], member, scale, scale);
    }
}

void OptionGrpOfsReset(s16 grpNo, s16 member)
{
    OptionSprOfsReset(OptionGrp[grpNo], member);
}

void OptionGrpOfsClear(void)
{
    OptionSprOfsClear();
}

/* Sets the priority of every member of group grpNo. */
void OptionGrpPriSet(s16 grpNo, s16 prio)
{
    s16 i;
    HUSPR_GROUP *grp = &HuSprGrpData[OptionGrp[grpNo]];

    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(OptionGrp[grpNo], i, prio);
    }
}

void OptionGrpBankSet(s16 grpNo, s16 member, s16 bank)
{
    HuSprBankSet(OptionGrp[grpNo], member, bank);
}

/* Moves and scales group grpNo (scale in z) from start to via, or on to end in the second half when end is set. */
void OptionGrpMove(s16 grpNo, s16 time, s16 dur, HuVecF *start, HuVecF *via, HuVecF *end)
{
    HuVecF v;

    if (!end) {
        if (time <= 0) {
            memcpy(&v, start, sizeof(HuVecF));
        } else if (time >= dur) {
            memcpy(&v, via, sizeof(HuVecF));
        } else {
            v.x = OptionEaseOut(start->x, via->x, time, dur);
            v.y = OptionEaseOut(start->y, via->y, time, dur);
            v.z = OptionEaseOut(start->z, via->z, time, dur);
        }
    } else {
        if (time <= 0) {
            memcpy(&v, start, sizeof(HuVecF));
        } else if (time >= dur) {
            memcpy(&v, end, sizeof(HuVecF));
        } else if (time <= dur / 2) {
            v.x = OptionEaseOut(start->x, via->x, time, dur / 2);
            v.y = OptionEaseOut(start->y, via->y, time, dur / 2);
            v.z = OptionEaseOut(start->z, via->z, time, dur / 2);
        } else {
            v.x = OptionEaseOut(via->x, end->x, time - dur / 2, dur / 2);
            v.y = OptionEaseOut(via->y, end->y, time - dur / 2, dur / 2);
            v.z = OptionEaseOut(via->z, end->z, time - dur / 2, dur / 2);
        }
    }
    HuSprGrpPosSet(OptionGrp[grpNo], v.x, v.y);
    HuSprGrpScaleSet(OptionGrp[grpNo], v.z, v.z);
}

/* Status of the page object: 1 when the function of OptionPageExec is done. */
void OptionPageStatSet(s16 stat)
{
    OMOBJ *obj = OptionPageObj;

    obj->mtnId[0] = stat;
}

/* Returns 1 when the page takes a button press (10 frames after the last move). */
s16 OptionPageReadyCheck(void)
{
    OMOBJ *obj = OptionPageObj;

    if (obj->work[0] >= 10) {
        return 1;
    }
    return 0;
}

/* Runs func on the page object and sleeps until it sets the status. */
void OptionPageExec(OMOBJFUNC func)
{
    OMOBJ *obj = OptionPageObj;

    OptionPageStatSet(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = func;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

void OptionObjInit(void)
{
    OptionPageObj = omAddObjEx(OptionObjMan, 0x1000, 2, 2, -1, NULL);
    OptionSlotObj = omAddObjEx(OptionObjMan, 0x1000, 2, 2, -1, NULL);
    OptionCursorObj = omAddObjEx(OptionObjMan, 0x1000, 2, 2, -1, OptionCursorInit);
}

/* Mode 0: camera of model 0, shows the three stage models and starts their motions. */
void OptionStageSet(s16 mode)
{
    OMOBJ *obj = OptionStageObj;
    s16 i;

    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            if (obj->mtnId[i] != -1) {
                Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
            }
        }
    }
}

void OptionStageInit(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB50000 + i, HU_MEMNUM_OVL, HEAP_DATA));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    OptionStageSet(0);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void OptionGuideShow(s16 dispF)
{
    OMOBJ *obj = OptionGuideObj;

    if (dispF == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

void OptionGuideWalkMain(OMOBJ *obj)
{
    HuVecF path[2] = { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, 800.0f } };

    OptionModelMoveLineTurn(obj->mdlId[0], &path[0], &path[1], obj->work[0], 60.0f, 30.0f);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->work[1] = 1;
        obj->objFunc = NULL;
    }
}

/* Walks the guide from the middle to its place at the left and waits for it. */
void OptionGuideWalk(void)
{
    OMOBJ *obj = OptionGuideObj;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = OptionGuideWalkMain;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
}

/* Waits for the end of a motion, then loops motion work[0]. */
void OptionGuideMotionMain(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

/* Starts a motion of the guide; next is the one that loops after it (-1: none). */
void OptionGuideMotionSet(s16 motion, f32 shift, u32 attr, s16 next)
{
    OMOBJ *obj = OptionGuideObj;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], 0.0f, shift, attr);
    if (next != -1) {
        obj->work[0] = next;
        obj->objFunc = OptionGuideMotionMain;
    }
}

/* Talk motion with voice 1 to 3. */
void OptionGuideTalk(s16 voice)
{
    if (voice == 1) {
        HuAudFXPlay(0x347);
    }
    if (voice == 2) {
        HuAudFXPlay(0x348);
    }
    if (voice == 3) {
        HuAudFXPlay(0x349);
    }
    OptionGuideMotionSet(2, 10.0f, 0, 0);
}

void OptionGuideInit(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB50003, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 0; i < 3; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB50004 + i, HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(obj->mdlId[0]);
    if (OptionEvtNo == 0) {
        Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 300.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    } else {
        Hu3DModelPosSet(obj->mdlId[0], -290.0f, 0.0f, 800.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 30.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void OptionWalkerShow(s16 dispF)
{
    OPTION_WALKER *walker = NULL;
    s16 i = 0;

    for (walker = OptionWalker; i < 8; i++, walker++) {
        if (dispF == 0) {
            Hu3DModelAttrSet(walker->model, 1);
        } else {
            Hu3DModelAttrReset(walker->model, 1);
        }
    }
}

/* Way of walker 3: start, control point, end. */
HuVecF OptionWalkerCrossPos[3] = {
    { -700.0f, 0.0f, -475.0f },
    { 100.0f, 0.0f, 25.0f },
    { -700.0f, 0.0f, 625.0f },
};
/* Place of walkers 0 and 1, their rotation, and the place of walker 2. */
HuVecF OptionWalkerPos[5] = {
    { 355.0f, 50.0f, 192.0f },
    { 137.0f, 50.0f, -207.0f },
    { 0.0f, 104.0f, 0.0f },
    { 0.0f, 134.0f, 0.0f },
    { -615.0f, 372.0f, 13.0f },
};

/* Walkers 0 and 1 stand and turn, walker 2 wanders around its place, walker 3 crosses along a curve in a random
 * direction every 60 seconds. */
void OptionWalkerMain(OMOBJ *obj)
{
    s16 i;
    OPTION_WALKER *walker;
    HuVecF v;
    f32 radius;
    f32 ang;

    for (i = 0; i < 2; i++) {
        walker = &OptionWalker[i];
        switch (walker->state) {
            case 0:
                walker->state = 1;
                walker->timer = 0;
                walker->dur = frandmod(180) + 180;
                ang = 1.0f + 2.0f * frandf();
                Hu3DMotionSpeedSet(walker->model, ang);
                Hu3DModelRotGet(walker->model, &v);
                if (v.y < 0.0f) {
                    v.y += 360.0f;
                }
                if (v.y >= 360.0f) {
                    v.y -= 360.0f;
                }
                walker->rotStart = v.y;
                walker->rotEnd = OptionWalkerPos[i + 2].y + (40.0f * frandf() - 20.0f);
                break;
            case 1:
                ang = OptionLerp(walker->rotStart, walker->rotEnd, walker->timer, walker->dur);
                Hu3DModelRotSet(walker->model, 0.0f, ang, 0.0f);
                if (++walker->timer > walker->dur) {
                    walker->state = 0;
                }
                break;
        }
    }
    i = 2;
    walker = &OptionWalker[i];
    switch (walker->state) {
        case 0:
            walker->state = frandmod(2) + 1;
            walker->timer = 0;
            walker->dur = frandmod(180) + 180;
            Hu3DModelPosGet(walker->model, &walker->start);
            ang = 360.0f * frandf();
            radius = 100.0f + 50.0f * frandf();
            walker->end.x = OptionWalkerPos[4].x + radius * sin(M_PI * ang / 180.0);
            walker->end.y = OptionWalkerPos[4].y;
            walker->end.z = OptionWalkerPos[4].z + radius * cos(M_PI * ang / 180.0);
            if (walker->state == 2) {
                Hu3DMotionShiftSet(walker->model, walker->mtn[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
                v.x = walker->start.x - walker->end.x;
                v.y = walker->start.y - walker->end.y;
                v.z = walker->start.z - walker->end.z;
                ang = 0.75f * sqrtf(v.x * v.x + v.z * v.z);
                walker->dur = ang;
            } else {
                Hu3DMotionShiftSet(walker->model, walker->mtn[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
            }
            break;
        case 1:
            if (++walker->timer > walker->dur) {
                walker->state = 0;
            }
            break;
        case 2:
            OptionModelMoveLineTurn(walker->model, &walker->start, &walker->end, walker->timer, walker->dur, 30.0f);
            if (++walker->timer > walker->dur) {
                walker->state = 0;
            }
            break;
    }
    i = 3;
    walker = &OptionWalker[i];
    switch (walker->state) {
        case 0:
            walker->state = 1;
            walker->timer = 0;
            walker->dur = 900;
            walker->side = frandmod(2);
            if (walker->side == 0) {
                Hu3DModelPosSetV(walker->model, &OptionWalkerCrossPos[0]);
            } else {
                Hu3DModelPosSetV(walker->model, &OptionWalkerCrossPos[2]);
            }
            Hu3DModelAttrReset(walker->model, 1);
            break;
        case 1:
            if (walker->side == 0) {
                OptionModelMoveCurveTurn(walker->model, &OptionWalkerCrossPos[0], &OptionWalkerCrossPos[1],
                    &OptionWalkerCrossPos[2], walker->timer, walker->dur, 30.0f);
            } else {
                OptionModelMoveCurveTurn(walker->model, &OptionWalkerCrossPos[2], &OptionWalkerCrossPos[1],
                    &OptionWalkerCrossPos[0], walker->timer, walker->dur, 30.0f);
            }
            if (++walker->timer > walker->dur) {
                walker->state = 2;
                walker->timer = 0;
                walker->dur = 3600;
            }
            break;
        case 2:
            if (++walker->timer > walker->dur) {
                walker->state = 0;
            }
            break;
    }
}

/* Creates eight walkers; only 0 to 3 are used. */
void OptionWalkerInit(OMOBJ *obj)
{
    s16 i;
    OPTION_WALKER *walker;
    f32 scale;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB50007, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB50008, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB50009, HU_MEMNUM_OVL, HEAP_DATA));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB5000A, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 0, walker = OptionWalker; i < 8; i++, walker++) {
        walker->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB50007, HU_MEMNUM_OVL, HEAP_DATA));
        walker->mtn[0] = obj->mtnId[0];
        walker->mtn[1] = obj->mtnId[1];
        walker->mtn[2] = obj->mtnId[2];
        scale = 1.0f + 0.2f * frandf();
        Hu3DModelPosSet(walker->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(walker->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(walker->model, scale, scale, scale);
        Hu3DModelAttrSet(walker->model, 1);
        Hu3DMotionShiftSet(walker->model, walker->mtn[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        Hu3DModelShadowSet(walker->model);
    }
    for (i = 0; i < 2; i++) {
        walker = &OptionWalker[i];
        Hu3DModelPosSetV(walker->model, &OptionWalkerPos[i]);
        Hu3DModelRotSetV(walker->model, &OptionWalkerPos[i + 2]);
        Hu3DModelAttrReset(walker->model, 1);
        Hu3DMotionShiftSet(walker->model, walker->mtn[2], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    i = 2;
    walker = &OptionWalker[i];
    Hu3DModelPosSetV(walker->model, &OptionWalkerPos[4]);
    Hu3DModelRotSet(walker->model, 0.0f, 360.0f * frandf(), 0.0f);
    Hu3DModelAttrReset(walker->model, 1);
    Hu3DMotionShiftSet(walker->model, walker->mtn[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    i = 3;
    walker = &OptionWalker[i];
    Hu3DModelAttrSet(walker->model, 1);
    Hu3DMotionShiftSet(walker->model, walker->mtn[1], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    obj->objFunc = OptionWalkerMain;
    omSetStatBit(obj, 0x100);
}

/* Microphone test: lights the bars (members 2 to 9 of group 15) by the smoothed volume and sends out waves
 * (group 16) while the microphone button is down. */
void OptionMeterMain(OMOBJ *obj)
{
    s16 i;
    s16 num;
    s32 r;
    s32 g;
    s32 b;
    f32 f;

    for (i = 0; i < 8; i++) {
        HuSprBankSet(OptionGrp[15], i + 2, 1);
    }
    f = OptionMeterDisp = OptionAverage(OptionMeterDisp, OptionMeterLevel, 5);
    num = f;
    if (num < 0) {
        num = 0;
    }
    if (num > 8) {
        num = 8;
    }
    for (i = 0; i < num; i++) {
        HuSprBankSet(OptionGrp[15], i + 2, 0);
    }
    OptionMeterLevel = 0.0f;
    r = OptionEaseWave(OptionColorTbl[10][0].r, OptionColorTbl[10][1].r, OptionColorTimer, 30.0f);
    g = OptionEaseWave(OptionColorTbl[10][0].g, OptionColorTbl[10][1].g, OptionColorTimer, 30.0f);
    b = OptionEaseWave(OptionColorTbl[10][0].b, OptionColorTbl[10][1].b, OptionColorTimer, 30.0f);
    HuSprGrpPosSet(OptionGrp[16], 237.0f, 204.0f);
    if (++obj->work[1] > 10) {
        obj->work[1] = 0;
        if (obj->work[2] != 0) {
            for (i = 0; i < 6; i++) {
                if (OptionWave[i].active == 0) {
                    break;
                }
            }
            if (i < 6) {
                OptionWave[i].active = 1;
                OptionWave[i].time = 0;
                OptionWave[i].dur = 45;
                HuSprColorSet(OptionGrp[16], i, r, g, b);
                HuSprDispOn(OptionGrp[16], i);
            }
        }
    }
    for (i = 0; i < 6; i++) {
        if (OptionWave[i].active != 0) {
            f = OptionLerp(0.0f, 1.25f, OptionWave[i].time, OptionWave[i].dur);
            HuSprScaleSet(OptionGrp[16], i, f, f);
            f = OptionLerp(1.0f, 0.0f, OptionWave[i].time, OptionWave[i].dur);
            HuSprTPLvlSet(OptionGrp[16], i, f);
            if (++OptionWave[i].time > OptionWave[i].dur) {
                OptionWave[i].active = 0;
                HuSprDispOff(OptionGrp[16], i);
            }
        }
    }
}

void OptionMeterInit(OMOBJ *obj)
{
    s16 i;

    HuSprGrpPosSet(OptionGrp[15], 349.0f, 200.0f);
    HuSprPosSet(OptionGrp[15], 1, -108.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 2, -28.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 3, -4.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 4, 20.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 5, 44.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 6, 68.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 7, 92.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 8, 116.0f, 0.0f);
    HuSprPosSet(OptionGrp[15], 9, 140.0f, 0.0f);
    for (i = 0; i < 8; i++) {
        HuSprBankSet(OptionGrp[15], i + 2, 1);
    }
    obj->objFunc = OptionMeterMain;
    omSetStatBit(obj, 0x100);
}

/* Mode 0 stops the waves; otherwise reads the volume of this frame while the microphone button is down. */
void OptionMeterSet(s16 mode)
{
    OMOBJ *obj = OptionMeterObj;
    s16 level;

    if (mode == 0) {
        obj->work[2] = 0;
        HuSprGrpAttrSet(OptionGrp[16], HUSPR_ATTR_DISPOFF);
        return;
    }
    obj->work[2] = 0;
    if (HuMCButtonGet() != 0) {
        OptionMeterLevel = HuMCVolGet(-50, 16);
        /* level is never read: the limit has no effect in the original either */
        if (OptionMeterLevel < 0.0f) {
            level = 0;
        }
        if (OptionMeterLevel > 16.0f) {
            level = 16;
        }
        obj->work[2] = 1;
    }
    obj->objFunc = OptionMeterMain;
}

s32 OptionStageSeNo = -1;

/* Sound of stage model 2: starts at frame 180 of its motion and pans over 180 frames. */
void OptionStageSeMain(OMOBJ *obj)
{
    f32 time = Hu3DMotionTimeGet(OptionStageObj->mdlId[2]);
    s16 pan;

    if (time >= 180.0f && obj->work[0] == 0) {
        obj->work[0] = 1;
        obj->work[2] = 0;
        OptionStageSeNo = HuAudFXPlay(0x390);
    }
    if (obj->work[0] == 1) {
        pan = OptionLerp(88.0f, 40.0f, obj->work[2]++, 180.0f);
        if (OptionStageSeNo != -1 && obj->work[2] <= 180) {
            HuAudFXPanning(OptionStageSeNo, pan);
        } else {
            obj->work[2] = 500;
        }
    }
    if (time <= 10.0f) {
        obj->work[0] = 0;
        obj->work[1] = 0;
    }
}

void OptionStageSeSet(s16 mode)
{
    OMOBJ *obj = OptionStageSeObj;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (mode == 0) {
        obj->objFunc = NULL;
    } else {
        obj->objFunc = OptionStageSeMain;
    }
}

/* Stops every object and hides sprites and windows. */
void OptionClose(void)
{
    s16 i;

    OptionSprOfsObj->objFunc = NULL;
    OptionStageObj->objFunc = NULL;
    OptionGuideObj->objFunc = NULL;
    OptionWalkerObj->objFunc = NULL;
    OptionMeterObj->objFunc = NULL;
    OptionPageObj->objFunc = NULL;
    OptionSlotObj->objFunc = NULL;
    OptionCursorObj->objFunc = NULL;
    OptionCameraObj->objFunc = NULL;
    OptionStageSeObj->objFunc = NULL;
    for (i = 0; i < 17; i++) {
        HuSprGrpAttrSet(OptionGrp[i], HUSPR_ATTR_DISPOFF);
    }
    OptionHelpWinClose();
    OptionMesWinClose();
    HuPrcSleep(5);
}

void fn_1_46BC(void)
{
}

/* Main process: runs the menu, fades out, saves (SLSaveMode) and returns to the overlay that called. */
void OptionMenuProc(void)
{
    s16 result;

    result = OptionMenuMain();
    HuAudSStreamAllFadeOut(1000);
    OptionStageSeSet(0);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    OptionClose();
    OSReport("\n# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    OSReport("# SAVE :: Mileage point (    0)\n");
    OSReport("# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n\n");
    SLSaveMode(0);
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void OptionInit(void)
{
    OptionObjMan = omInitObjMan(0x20, 0x2000);
    omGameSysInit(OptionObjMan);
    OptionWorkInit();
    OptionCameraInit();
    OptionLightInit();
    OptionShadowInit();
    OptionSprInit();
    OptionMesWinInit(10);
    OptionObjInit();
    OptionStageObj = omAddObjEx(OptionObjMan, 0x1000, 0x10, 0x10, -1, OptionStageInit);
    OptionGuideObj = omAddObjEx(OptionObjMan, 0x1000, 0x10, 0x10, -1, OptionGuideInit);
    OptionMeterObj = omAddObjEx(OptionObjMan, 0x1000, 0, 0, -1, OptionMeterInit);
    OptionWalkerObj = omAddObjEx(OptionObjMan, 0x1000, 0x10, 0x10, -1, OptionWalkerInit);
    OptionStageSeObj = omAddObjEx(OptionObjMan, 0x1000, 0, 0, -1, NULL);
    HuPrcChildCreate(OptionMenuProc, 0x3000, 0x3000, 0, OptionObjMan);
}

void ObjectSetup(void)
{
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-SYS-\?\?\? OPTION MODE\n");
    OSReport("# --------------------------------------------------\n");
    OptionEvtNo = omovlevtno;
    OptionEvtStat = omovlstat;
    OptionInit();
}

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

s32 _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

void _epilog(void)
{
    const VoidFunc *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* Places of the sprite groups: x, y and the scale in z. */
HuVecF OptionLayoutTbl[12] = {
    { 120.0f, 200.0f, 0.85f }, /* 0: the four items */
    { 232.0f, 200.0f, 0.85f }, /* 1 */
    { 344.0f, 200.0f, 0.85f }, /* 2 */
    { 456.0f, 200.0f, 0.85f }, /* 3 */
    { 708.0f, 200.0f, 0.85f }, /* 4: off the screen */
    { 288.0f, 200.0f, 0.85f }, /* 5: the middle, where all panels meet */
    { 176.0f, 200.0f, 0.85f }, /* 6: a page with three choices */
    { 288.0f, 200.0f, 0.85f }, /* 7 */
    { 400.0f, 200.0f, 0.85f }, /* 8 */
    { 232.0f, 200.0f, 0.85f }, /* 9: a page with two choices */
    { 344.0f, 200.0f, 0.85f }, /* 10 */
    { 72.0f, 200.0f, 0.85f }, /* 11: microphone test */
};

/* Moves group grpNo along the places start, via and end (-1: only to via) at frame work[0]. fastF: 20 frames and
 * a delay of 5 * work[2] instead of 30 frames. */
void OptionPanelMove(OMOBJ *obj, s16 grpNo, s16 fastF, s16 start, s16 via, s16 end)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 delay;

    if (fastF) {
        dur = 20;
    }
    delay = 0;
    if (fastF) {
        delay = obj->work[2];
    }
    if (end == -1) {
        OptionGrpMove(grpNo, time - delay * 5, dur, &OptionLayoutTbl[start], &OptionLayoutTbl[via], NULL);
    } else {
        OptionGrpMove(grpNo, time - delay * 5, dur, &OptionLayoutTbl[start], &OptionLayoutTbl[via],
            &OptionLayoutTbl[end]);
    }
}

/* One frame of the panel animation. Mode 0: the items come in; 1: the panels of the picked item spread to its
 * choices; 2: back to the items; 3: no move. Returns 1 when it is done. */
s16 OptionPanelAnim(OMOBJ *obj, s16 mode)
{
    s16 i;
    f32 f;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }

    if (obj->work[0] == 0) {
        for (i = 0; i < 9; i++) {
            OptionGrpPriSet(i, i * 10 + 200);
            HuSprPriSet(OptionGrp[i], 2, i * 10 + 191);
        }

        OptionGrpPriSet(OptionSetting.mic, 100);
        OptionGrpPriSet(OptionSetting.rumble + 3, 110);
        OptionGrpPriSet(OptionSetting.sound + 5, 120);
        OptionGrpPriSet(8, 130);

        HuSprPriSet(OptionGrp[OptionSetting.mic], 2, 91);
        HuSprPriSet(OptionGrp[OptionSetting.rumble + 3], 2, 101);
        HuSprPriSet(OptionGrp[OptionSetting.sound + 5], 2, 111);
        HuSprPriSet(OptionGrp[8], 2, 121);

        if (mode == 0) {
            for (i = 0; i < 9; i++) {
                OptionGrpSet(i, NULL, 1);
            }
        }

        if (mode == 1 || mode == 2) {
            switch (OptionSetting.item) {
                case 0:
                    for (i = 0; i < 3; i++) {
                        OptionGrpPriSet(i, 90);
                    }
                    break;
                case 1:
                    for (i = 0; i < 2; i++) {
                        OptionGrpPriSet(i + 3, 90);
                    }
                    break;
                case 2:
                    for (i = 0; i < 3; i++) {
                        OptionGrpPriSet(i + 5, 90);
                    }
                    break;
                case 3:
                    for (i = 0; i < 1; i++) {
                        OptionGrpPriSet(i + 8, 90);
                    }
                    break;
            }

            switch (OptionSetting.item) {
                case 0:
                    for (i = 0; i < 3; i++) {
                        HuSprPriSet(OptionGrp[i], 2, 81);
                    }
                    break;
                case 1:
                    for (i = 0; i < 2; i++) {
                        HuSprPriSet(OptionGrp[i + 3], 2, 81);
                    }
                    break;
                case 2:
                    for (i = 0; i < 3; i++) {
                        HuSprPriSet(OptionGrp[i + 5], 2, 81);
                    }
                    break;
                case 3:
                    for (i = 0; i < 1; i++) {
                        HuSprPriSet(OptionGrp[i + 8], 2, 81);
                    }
                    break;
            }
        }

        switch (OptionSetting.item) {
            case 0:
                OptionGrpPriSet(OptionSetting.mic, 80);
                break;
            case 1:
                OptionGrpPriSet(OptionSetting.rumble + 3, 80);
                break;
            case 2:
                OptionGrpPriSet(OptionSetting.sound + 5, 80);
                break;
            case 3:
                OptionGrpPriSet(8, 80);
                break;
        }

        switch (OptionSetting.item) {
            case 0:
                HuSprPriSet(OptionGrp[OptionSetting.mic], 2, 71);
                break;
            case 1:
                HuSprPriSet(OptionGrp[OptionSetting.rumble + 3], 2, 71);
                break;
            case 2:
                HuSprPriSet(OptionGrp[OptionSetting.sound + 5], 2, 71);
                break;
            case 3:
                HuSprPriSet(OptionGrp[8], 2, 71);
                break;
        }
    }

    if (mode == 0 || mode == 2) {
        for (i = 0; i < 3; i++) {
            OptionPanelMove(obj, i + 0, 0, 4, 5, 0);
        }
        for (i = 0; i < 2; i++) {
            OptionPanelMove(obj, i + 3, 0, 4, 5, 1);
        }
        for (i = 0; i < 3; i++) {
            OptionPanelMove(obj, i + 5, 0, 4, 5, 2);
        }
        for (i = 0; i < 1; i++) {
            OptionPanelMove(obj, i + 8, 0, 4, 5, 3);
        }

        if (mode == 2) {
            switch (OptionSetting.item) {
                case 0:
                    for (i = 0; i < 3; i++) {
                        OptionPanelMove(obj, i + 0, 0, i + 6, 5, 0);
                    }
                    break;
                case 1:
                    for (i = 0; i < 2; i++) {
                        OptionPanelMove(obj, i + 3, 0, i + 9, 5, 1);
                    }
                    break;
                case 2:
                    for (i = 0; i < 3; i++) {
                        OptionPanelMove(obj, i + 5, 0, i + 6, 5, 2);
                    }
                    break;
                case 3:
                    for (i = 0; i < 1; i++) {
                        OptionPanelMove(obj, i + 8, 0, i + 5, 5, 3);
                    }
                    break;
            }
        }
    }

    if (mode == 1) {
        for (i = 0; i < 3; i++) {
            OptionPanelMove(obj, i + 0, 0, 0, 5, 4);
        }
        for (i = 0; i < 2; i++) {
            OptionPanelMove(obj, i + 3, 0, 1, 5, 4);
        }
        for (i = 0; i < 3; i++) {
            OptionPanelMove(obj, i + 5, 0, 2, 5, 4);
        }
        for (i = 0; i < 1; i++) {
            OptionPanelMove(obj, i + 8, 0, 3, 5, 4);
        }

        switch (OptionSetting.item) {
            case 0:
                for (i = 0; i < 3; i++) {
                    OptionPanelMove(obj, i + 0, 0, 0, 5, i + 6);
                }
                break;
            case 1:
                for (i = 0; i < 2; i++) {
                    OptionPanelMove(obj, i + 3, 0, 1, 5, i + 9);
                }
                break;
            case 2:
                for (i = 0; i < 3; i++) {
                    OptionPanelMove(obj, i + 5, 0, 2, 5, i + 6);
                }
                break;
            case 3:
                for (i = 0; i < 1; i++) {
                    OptionPanelMove(obj, i + 8, 0, 3, 5, i + 5);
                }
                break;
        }
    }

    if (mode == 0) {
        for (i = 0; i < 3; i++) {
            HuSprTPLvlSet(OptionGrp[i], 2, 0.0f);
        }
        for (i = 0; i < 2; i++) {
            HuSprTPLvlSet(OptionGrp[i + 3], 2, 0.0f);
        }
        for (i = 0; i < 3; i++) {
            HuSprTPLvlSet(OptionGrp[i + 5], 2, 0.0f);
        }
        for (i = 0; i < 1; i++) {
            HuSprTPLvlSet(OptionGrp[i + 8], 2, 0.0f);
        }
        HuSprTPLvlSet(OptionGrp[OptionSetting.mic], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[OptionSetting.rumble + 3], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[OptionSetting.sound + 5], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[8], 2, 1.0f);
    }

    if (mode == 1) {
        for (i = 0; i < 3; i++) {
            HuSprTPLvlSet(OptionGrp[i], 2, 0.0f);
        }
        for (i = 0; i < 2; i++) {
            HuSprTPLvlSet(OptionGrp[i + 3], 2, 0.0f);
        }
        for (i = 0; i < 3; i++) {
            HuSprTPLvlSet(OptionGrp[i + 5], 2, 0.0f);
        }
        for (i = 0; i < 1; i++) {
            HuSprTPLvlSet(OptionGrp[i + 8], 2, 0.0f);
        }

        f = OptionEaseOut(0.0f, 1.0f, obj->work[0], 30.0f);

        switch (OptionSetting.item) {
            case 0:
                for (i = 0; i < 3; i++) {
                    HuSprTPLvlSet(OptionGrp[i], 2, f);
                }
                break;
            case 1:
                for (i = 0; i < 2; i++) {
                    HuSprTPLvlSet(OptionGrp[i + 3], 2, f);
                }
                break;
            case 2:
                for (i = 0; i < 3; i++) {
                    HuSprTPLvlSet(OptionGrp[i + 5], 2, f);
                }
                break;
            case 3:
                for (i = 0; i < 1; i++) {
                    HuSprTPLvlSet(OptionGrp[i + 8], 2, f);
                }
                break;
        }

        HuSprTPLvlSet(OptionGrp[OptionSetting.mic], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[OptionSetting.rumble + 3], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[OptionSetting.sound + 5], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[8], 2, 1.0f);
    }

    if (mode == 2) {
        for (i = 0; i < 3; i++) {
            HuSprTPLvlSet(OptionGrp[i], 2, 0.0f);
        }
        for (i = 0; i < 2; i++) {
            HuSprTPLvlSet(OptionGrp[i + 3], 2, 0.0f);
        }
        for (i = 0; i < 3; i++) {
            HuSprTPLvlSet(OptionGrp[i + 5], 2, 0.0f);
        }
        for (i = 0; i < 1; i++) {
            HuSprTPLvlSet(OptionGrp[i + 8], 2, 0.0f);
        }

        f = OptionEaseOut(1.0f, 0.0f, obj->work[0], 30.0f);

        switch (OptionSetting.item) {
            case 0:
                for (i = 0; i < 3; i++) {
                    HuSprTPLvlSet(OptionGrp[i], 2, f);
                }
                break;
            case 1:
                for (i = 0; i < 2; i++) {
                    HuSprTPLvlSet(OptionGrp[i + 3], 2, f);
                }
                break;
            case 2:
                for (i = 0; i < 3; i++) {
                    HuSprTPLvlSet(OptionGrp[i + 5], 2, f);
                }
                break;
            case 3:
                for (i = 0; i < 1; i++) {
                    HuSprTPLvlSet(OptionGrp[i + 8], 2, f);
                }
                break;
        }

        HuSprTPLvlSet(OptionGrp[OptionSetting.mic], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[OptionSetting.rumble + 3], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[OptionSetting.sound + 5], 2, 1.0f);
        HuSprTPLvlSet(OptionGrp[8], 2, 1.0f);
    }

    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

/* ---- item page ---- */
/* Left and right pick the item. */
void OptionItemMain(OMOBJ *obj)
{
    s16 i;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (!(HuPadDStkDown[0] & PAD_BUTTON_UP) && !(HuPadDStkDown[0] & PAD_BUTTON_DOWN)) {
            if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                if (--OptionSetting.item <= -1) {
                    OptionSetting.item += 4;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                if (++OptionSetting.item >= 4) {
                    OptionSetting.item -= 4;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }
    OptionArrowShow(0xC, -1, 288.0f, 200.0f, 254.0f, 0.0f);
    if (obj->work[1] == 1) {
        OptionArrowPush();
    }
    for (i = 0; i < 4; i++) {
        if (i == OptionSetting.item) {
            OptionFrameShow(i, 0, 1);
        } else {
            OptionFrameShow(i, 0, 0);
        }
    }
}

void OptionItemStart(OMOBJ *obj)
{
    OptionArrowScaleSet(1.5f);
    obj->objFunc = OptionItemMain;
    OptionPageStatSet(1);
}

void OptionItemEnd(OMOBJ *obj)
{
    s16 i;

    OptionArrowHide();
    for (i = 0; i < 4; i++) {
        OptionFrameShow(i, 0, 0);
    }
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionItemIn(OMOBJ *obj)
{
    if (OptionPanelAnim(obj, 0) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

void OptionItemOpen(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        OptionFrameShow(OptionSetting.item, 0, 0);
    }
    if (OptionPanelAnim(obj, 1) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

void OptionItemReturn(OMOBJ *obj)
{
    if (OptionPanelAnim(obj, 2) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

void OptionItemOut(OMOBJ *obj)
{
    if (OptionPanelAnim(obj, 3) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

/* ---- microphone page ---- */
s16 fn_1_88A0(void)
{
    return 1;
}

/* Left and right pick the choice. */
void OptionMicMain(OMOBJ *obj)
{
    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (!(HuPadDStkDown[0] & PAD_BUTTON_UP) && !(HuPadDStkDown[0] & PAD_BUTTON_DOWN)) {
            if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                if (--OptionSetting.mic <= -1) {
                    OptionSetting.mic += 3;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                if (++OptionSetting.mic >= 3) {
                    OptionSetting.mic -= 3;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }
    OptionArrowShow(0xC, -1, 288.0f, 200.0f, 198.0f, 0.0f);
    if (obj->work[1] == 1) {
        OptionArrowPush();
    }
    OptionFrameShow(0, 0, 1);
}

void OptionMicStart(OMOBJ *obj)
{
    OptionArrowScaleSet(1.5f);
    obj->objFunc = OptionMicMain;
    OptionPageStatSet(1);
}

void OptionMicEnd(OMOBJ *obj)
{
    OptionArrowHide();
    OptionFrameShow(0, 0, 0);
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionMicIn(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionMicNext(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionMicReturn(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionMicOut(OMOBJ *obj)
{
    OptionFrameShow(0, 0, 0);
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

/* ---- rumble page ---- */
s16 fn_1_9090(void)
{
    return 1;
}

/* Left and right pick the choice. */
void OptionRumbleMain(OMOBJ *obj)
{
    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (!(HuPadDStkDown[0] & PAD_BUTTON_UP) && !(HuPadDStkDown[0] & PAD_BUTTON_DOWN)) {
            if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                if (--OptionSetting.rumble <= -1) {
                    OptionSetting.rumble += 2;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                if (++OptionSetting.rumble >= 2) {
                    OptionSetting.rumble -= 2;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }
    OptionArrowShow(0xC, -1, 288.0f, 200.0f, 142.0f, 0.0f);
    if (obj->work[1] == 1) {
        OptionArrowPush();
    }
    OptionFrameShow(1, 0, 1);
}

void OptionRumbleStart(OMOBJ *obj)
{
    OptionArrowScaleSet(1.5f);
    obj->objFunc = OptionRumbleMain;
    OptionPageStatSet(1);
}

void OptionRumbleEnd(OMOBJ *obj)
{
    OptionArrowHide();
    OptionFrameShow(1, 0, 0);
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionRumbleIn(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionRumbleNext(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionRumbleReturn(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionRumbleOut(OMOBJ *obj)
{
    OptionFrameShow(1, 0, 0);
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

/* ---- sound page ---- */
s16 fn_1_9880(void)
{
    return 1;
}

/* Left and right pick the choice. */
void OptionSoundMain(OMOBJ *obj)
{
    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (!(HuPadDStkDown[0] & PAD_BUTTON_UP) && !(HuPadDStkDown[0] & PAD_BUTTON_DOWN)) {
            if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                if (--OptionSetting.sound <= -1) {
                    OptionSetting.sound += 3;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                if (++OptionSetting.sound >= 3) {
                    OptionSetting.sound -= 3;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }
    OptionArrowShow(0xC, -1, 288.0f, 200.0f, 198.0f, 0.0f);
    if (obj->work[1] == 1) {
        OptionArrowPush();
    }
    OptionFrameShow(2, 0, 1);
}

void OptionSoundStart(OMOBJ *obj)
{
    OptionArrowScaleSet(1.5f);
    obj->objFunc = OptionSoundMain;
    OptionPageStatSet(1);
}

void OptionSoundEnd(OMOBJ *obj)
{
    OptionArrowHide();
    OptionFrameShow(2, 0, 0);
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionSoundIn(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionSoundNext(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionSoundReturn(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionSoundOut(OMOBJ *obj)
{
    OptionFrameShow(2, 0, 0);
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

/* ---- microphone test page ---- */
/* Slides the volume meter in from the right (mode 0) or out (mode 3) and the item panel to the other side; modes 1
 * and 2 only play the sound. Returns 1 when it is done. */
s16 OptionMicTestAnim(OMOBJ *obj, s16 mode)
{
    f32 x;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0 && mode == 0) {
        HuSprGrpScaleSet(OptionGrp[15], 1.0f, 1.0f);
        HuSprGrpAttrReset(OptionGrp[15], HUSPR_ATTR_DISPOFF);
    }
    if (mode == 0) {
        x = OptionEaseOut(784.0f, 349.0f, obj->work[0], 20.0f);
        HuSprGrpPosSet(OptionGrp[15], x, 200.0f);
        OptionPanelMove(obj, 8, 1, 5, 11, -1);
    }
    if (mode == 3) {
        x = OptionEaseIn(349.0f, 784.0f, obj->work[0], 20.0f);
        HuSprGrpPosSet(OptionGrp[15], x, 200.0f);
        OptionPanelMove(obj, 8, 1, 11, 5, -1);
    }
    if (++obj->work[0] > 25) {
        if (mode == 3) {
            HuSprGrpScaleSet(OptionGrp[15], 1.0f, 1.0f);
            HuSprGrpAttrSet(OptionGrp[15], HUSPR_ATTR_DISPOFF);
        }
        return 1;
    }
    return 0;
}

void OptionMicTestMain(OMOBJ *obj)
{
    obj->work[0] = 100;
}

void OptionMicTestStart(OMOBJ *obj)
{
    obj->objFunc = OptionMicTestMain;
    OptionPageStatSet(1);
}

void OptionMicTestEnd(OMOBJ *obj)
{
    obj->objFunc = NULL;
    OptionPageStatSet(1);
}

void OptionMicTestIn(OMOBJ *obj)
{
    if (OptionMicTestAnim(obj, 0) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

void OptionMicTestNext(OMOBJ *obj)
{
    if (OptionMicTestAnim(obj, 1) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

void OptionMicTestReturn(OMOBJ *obj)
{
    if (OptionMicTestAnim(obj, 2) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

void OptionMicTestOut(OMOBJ *obj)
{
    if (OptionMicTestAnim(obj, 3) != 0) {
        obj->objFunc = NULL;
        OptionPageStatSet(1);
    }
}

/* ---- menu flow ---- */
/* Asks whether to leave the menu, without using the answer. Not called: every page has its own copy. */
void OptionQuitAsk(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    OptionGuideTalk(3);
    OptionMesShow(2, 0x8004D, 1, -1);
    OptionMesChoiceGet(1, 1);
}

s16 OptionOpen(void)
{
    HuPrcSleep(5);
    OptionTitleShow(1);
    HuAudBGMPlay(6);
    OptionStageSeSet(1);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return 1;
}

/* The guide greets, the title fades and the guide walks to its place. */
s16 OptionGreeting(void)
{
    OptionGuideTalk(1);
    OptionMesShow(1, 0x8004B, 1, -1);
    OptionMesKeyWait();
    OptionMesWinClose();
    OptionTitleShow(0);
    OptionGuideWalk();
    HuPrcSleep(60);
    return 1;
}

/* Results of the pages: 0 back to the item page (or done), 1 next step, 2 leave the menu. step 0: first time, 1: back
 * from a setting. The microphone test needs the setting "use the microphone". */
s16 OptionItemSelect(s16 step)
{
    s16 result;

    if (step == 0) {
        OptionPageExec(OptionItemIn);
    } else if (step == 1) {
        OptionPageExec(OptionItemReturn);
    }
    if (step == 0) {
        OptionGuideTalk(2);
        OptionMesShow(2, 0x8004C, 1, -1);
        OptionMesKeyWait();
    }
    while (1) {
        HuPrcVSleep();
        OptionPageExec(OptionItemStart);
        OptionHelpWinSet(0x20000, 1);
        OptionGuideTalk(2);
        switch (OptionSetting.item) {
            case 0:
                OptionMesShow(2, 0x8004E, 0, -1);
                break;
            case 1:
                OptionMesShow(2, 0x80055, 0, -1);
                break;
            case 2:
                OptionMesShow(2, 0x8005A, 0, -1);
                break;
            case 3:
                OptionMesShow(2, 0x80061, 0, -1);
                break;
        }
        while (1) {
            HuPrcVSleep();
            OptionMesShow(2, 0x80044, 0, -1);
            switch (OptionSetting.item) {
                case 0:
                    OptionMesShow(2, 0x8004E, 0, -1);
                    break;
                case 1:
                    OptionMesShow(2, 0x80055, 0, -1);
                    break;
                case 2:
                    OptionMesShow(2, 0x8005A, 0, -1);
                    break;
                case 3:
                    OptionMesShow(2, 0x80061, 0, -1);
                    break;
            }
            if (!OptionPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (OptionSetting.item == 3 && HuMCMicGet() != 1) {
                    OptionHelpWinClose();
                    OptionPageExec(OptionItemEnd);
                    HuAudFXPlay(0x29);
                    OptionGuideTalk(2);
                    OptionMesShow(2, 0x80065, 1, -1);
                    OptionMesKeyWait();
                    OptionPageExec(OptionItemStart);
                    OptionHelpWinSet(0x20000, 1);
                    continue;
                }
                HuAudFXPlay(0x26);
                result = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                result = 2;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        OptionHelpWinClose();
        OptionPageExec(OptionItemEnd);
        if (result == 2) {
            HuAudFXPlay(0x28);
            OptionGuideTalk(3);
            OptionMesShow(2, 0x8004D, 1, -1);
            if (OptionMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (result == 1) {
            OptionPageExec(OptionItemOpen);
        } else if (result == 0) {
            OptionPageExec(OptionItemOut);
        }
        break;
    }
    return result;
}

/* Microphone page: use it, do not use it, or the answer with the controller. "Use it" needs a microphone in slot B. */
s16 OptionMicSelect(s16 step)
{
    s16 result;

    OptionSetting.prev = OptionSetting.mic;
    if (step == 0) {
        OptionPageExec(OptionMicIn);
    } else if (step == 1) {
        OptionPageExec(OptionMicReturn);
    }
    while (1) {
        HuPrcVSleep();
        OptionPageExec(OptionMicStart);
        OptionHelpWinSet(0x20000, 1);
        OptionGuideTalk(2);
        OptionMesShow(2, 0x8004F + OptionSetting.mic, 0, -1);
        while (1) {
            HuPrcVSleep();
            OptionMesShow(2, 0x8004F + OptionSetting.mic, 0, -1);
            if (!OptionPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (OptionSetting.mic == 0) {
                    HuMCMicSet(1);
                    HuMCInit(0);
                    if (HuMCMount(1) != 0) {
                        HuMCClose();
                        switch (OptionSetting.prev) {
                            case 1:
                                HuMCMicSet(0);
                                break;
                            case 0:
                                HuMCMicSet(1);
                                break;
                            case 2:
                                HuMCMicSet(2);
                                break;
                        }
                        OptionHelpWinClose();
                        OptionPageExec(OptionMicEnd);
                        HuAudFXPlay(0x29);
                        OptionGuideTalk(2);
                        OptionMesShow(2, 0x80064, 1, -1);
                        OptionMesKeyWait();
                        OptionPageExec(OptionMicStart);
                        OptionHelpWinSet(0x20000, 1);
                        continue;
                    }
                    HuMCClose();
                }
                HuAudFXPlay(0x26);
                switch (OptionSetting.mic) {
                    case 1:
                        HuMCMicSet(0);
                        break;
                    case 0:
                        HuMCMicSet(1);
                        break;
                    case 2:
                        HuMCMicSet(2);
                        break;
                }
                OptionHelpWinClose();
                OptionPageExec(OptionMicEnd);
                OptionGuideTalk(2);
                OptionMesShow(2, 0x80052 + OptionSetting.mic, 1, -1);
                OptionMesKeyWait();
                result = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                OptionSetting.mic = OptionSetting.prev;
                result = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        OptionHelpWinClose();
        OptionPageExec(OptionMicEnd);
        if (result == 2) {
            HuAudFXPlay(0x28);
            OptionGuideTalk(3);
            OptionMesShow(2, 0x8004D, 1, -1);
            if (OptionMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (result == 1) {
            OptionPageExec(OptionMicNext);
        } else if (result == 0) {
            OptionPageExec(OptionMicOut);
        }
        break;
    }
    return result;
}

/* Rumble page: on (0, with a short rumble of pad 0) or off (1). */
s16 OptionRumbleSelect(s16 step)
{
    s16 result;

    OptionSetting.prev = OptionSetting.rumble;
    if (step == 0) {
        OptionPageExec(OptionRumbleIn);
    } else if (step == 1) {
        OptionPageExec(OptionRumbleReturn);
    }
    while (1) {
        HuPrcVSleep();
        OptionPageExec(OptionRumbleStart);
        OptionHelpWinSet(0x20000, 1);
        OptionGuideTalk(2);
        OptionMesShow(2, 0x80056 + OptionSetting.rumble, 0, -1);
        while (1) {
            HuPrcVSleep();
            OptionMesShow(2, 0x80056 + OptionSetting.rumble, 0, -1);
            if (!OptionPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                if (OptionSetting.rumble == 0) {
                    HuPadRumbleSet(0, 20, 20, 0);
                }
                switch (OptionSetting.rumble) {
                    case 0:
                        GWVibrateSet(TRUE);
                        break;
                    case 1:
                        GWVibrateSet(FALSE);
                        break;
                }
                OptionHelpWinClose();
                OptionPageExec(OptionRumbleEnd);
                OptionGuideTalk(2);
                OptionMesShow(2, 0x80058 + OptionSetting.rumble, 1, -1);
                OptionMesKeyWait();
                result = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                OptionSetting.rumble = OptionSetting.prev;
                result = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        OptionHelpWinClose();
        OptionPageExec(OptionRumbleEnd);
        if (result == 2) {
            HuAudFXPlay(0x28);
            OptionGuideTalk(3);
            OptionMesShow(2, 0x8004D, 1, -1);
            if (OptionMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (result == 1) {
            OptionPageExec(OptionRumbleNext);
        } else if (result == 0) {
            OptionPageExec(OptionRumbleOut);
        }
        break;
    }
    return result;
}

/* Sound page: mono (0), stereo (1) or surround (2). Also sets the sound mode of the console (mono or stereo). */
s16 OptionSoundSelect(s16 step)
{
    s16 result;

    OptionSetting.prev = OptionSetting.sound;
    if (step == 0) {
        OptionPageExec(OptionSoundIn);
    } else if (step == 1) {
        OptionPageExec(OptionSoundReturn);
    }
    while (1) {
        HuPrcVSleep();
        OptionPageExec(OptionSoundStart);
        OptionHelpWinSet(0x20000, 1);
        OptionGuideTalk(2);
        OptionMesShow(2, 0x8005B + OptionSetting.sound, 0, -1);
        while (1) {
            HuPrcVSleep();
            OptionMesShow(2, 0x8005B + OptionSetting.sound, 0, -1);
            if (!OptionPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (OptionSetting.sound == 0) {
                    OSSetSoundMode(OS_SOUND_MODE_MONO);
                } else {
                    OSSetSoundMode(OS_SOUND_MODE_STEREO);
                }
                GwCommon.outputMode = OptionSetting.sound;
                msmSysSetOutputMode(GwCommon.outputMode);
                HuPrcSleep(10);
                HuAudFXPlay(0x31);
                OptionHelpWinClose();
                OptionPageExec(OptionSoundEnd);
                OptionGuideTalk(2);
                OptionMesShow(2, 0x8005E + OptionSetting.sound, 1, -1);
                OptionMesKeyWait();
                result = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                OptionSetting.sound = OptionSetting.prev;
                result = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        OptionHelpWinClose();
        OptionPageExec(OptionSoundEnd);
        if (result == 2) {
            HuAudFXPlay(0x28);
            OptionGuideTalk(3);
            OptionMesShow(2, 0x8004D, 1, -1);
            if (OptionMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (result == 1) {
            OptionPageExec(OptionSoundNext);
        } else if (result == 0) {
            OptionPageExec(OptionSoundOut);
        }
        break;
    }
    return result;
}

/* Microphone test: shows the volume until B or X. The microphone setting is put back at the end. */
s16 OptionMicTest(s16 step)
{
    s16 unused = 0;
    s16 result;

    OptionSetting.prev = OptionSetting.mic;
    HuMCMicSet(1);
    HuMCInit(0);
    if (HuMCMount(1) != 0) {
        HuMCClose();
        switch (OptionSetting.prev) {
            case 1:
                HuMCMicSet(0);
                break;
            case 0:
                HuMCMicSet(1);
                break;
            case 2:
                HuMCMicSet(2);
                break;
        }
        OptionGuideTalk(2);
        OptionMesShow(2, 0x80063, 1, -1);
        OptionMesKeyWait();
        return 0;
    }
    if (step == 0) {
        OptionPageExec(OptionMicTestIn);
    } else if (step == 1) {
        OptionPageExec(OptionMicTestReturn);
    }
    HuMCVolSampleCreate();
    HuMCShiftsSet(0);
    while (1) {
        HuPrcVSleep();
        OptionPageExec(OptionMicTestStart);
        OptionHelpWinSet(0x20012, 1);
        OptionGuideTalk(2);
        OptionMesShow(2, 0x80062, 0, -1);
        while (1) {
            HuPrcVSleep();
            OptionMeterSet(1);
            if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                result = 0;
                break;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                result = 2;
                break;
            }
        }
        OptionMeterSet(0);
        OptionHelpWinClose();
        OptionPageExec(OptionMicTestEnd);
        if (result == 2) {
            HuAudFXPlay(0x28);
            OptionGuideTalk(3);
            OptionMesShow(2, 0x8004D, 1, -1);
            if (OptionMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (result == 1) {
            OptionPageExec(OptionMicTestNext);
        } else if (result == 0) {
            OptionPageExec(OptionMicTestOut);
        }
        break;
    }
    Hu3DModelScaleSet(OptionGuideObj->mdlId[0], 1.45f, 1.45f, 1.45f);
    HuMCClose();
    switch (OptionSetting.prev) {
        case 1:
            HuMCMicSet(0);
            break;
        case 0:
            HuMCMicSet(1);
            break;
        case 2:
            HuMCMicSet(2);
            break;
    }
    return result;
}

/* Step 20 is the item page, 30 the page of the picked item. Ends when a page returns 2. */
s16 OptionMenuMain(void)
{
    s16 ret = 0;
    s16 step = 20;
    s16 back = 0;

    OptionOpen();
    OptionGreeting();
    do {
        HuPrcVSleep();
        switch (step) {
            case 20:
                ret = OptionItemSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 30;
                }
                if (ret == 0) {
                    back = 1;
                    step = 10;
                }
                break;
            case 30:
                if (OptionSetting.item == 0) {
                    ret = OptionMicSelect(back);
                } else if (OptionSetting.item == 1) {
                    ret = OptionRumbleSelect(back);
                } else if (OptionSetting.item == 2) {
                    ret = OptionSoundSelect(back);
                } else if (OptionSetting.item == 3) {
                    ret = OptionMicTest(back);
                }
                if (ret == 1) {
                    back = 0;
                    step = 40;
                }
                if (ret == 0) {
                    back = 1;
                    step = 20;
                }
                break;
        }
    } while (ret != 2);
    return 0;
}
