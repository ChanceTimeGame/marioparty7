#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"
#include "REL/m757dll.h"

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 0, fn_1_D8, fn_1_27C, fn_1_29C, fn_1_2BC, fn_1_2F8, fn_1_318, fn_1_34C, fn_1_36C, fn_1_38C };

extern HUPROCESS *lbl_1_bss_474;
extern MGTIMER *lbl_1_bss_470;
extern s32 lbl_1_bss_20;
extern s32 lbl_1_bss_1C;
extern s32 lbl_1_bss_18;
extern s32 lbl_1_bss_14;
extern s32 lbl_1_bss_10;
extern s32 lbl_1_bss_C;

HUPROCESS *lbl_1_bss_4;
s32 lbl_1_bss_0;

void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}

/* Mode 0: camera, shadow, build the scene. */
void fn_1_D8(s16 mode, s16 frame)
{
    Vec pos = { 0.0f, 5000.0f, 1.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec target = { 0.0f, 0.0f, 0.0f };

    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraPerspectiveSet(1, 40.0f, 20.0f, 30000.0f, 1.2f);
    omAddObjEx(lbl_1_bss_4, 0x7FDA, 0, 0, -1, omOutView);
    Hu3DShadowCreate(30.0f, 20.0f, 10000.0f);
    Hu3DShadowColSet(0, 0, 0);
    Hu3DShadowTPLvlSet(0.4f);
    Hu3DShadowPosSet(&pos, &up, &target);
    fn_1_3C0();
    lbl_1_bss_0 = 0;
    MgSeqModeNext();
}

void fn_1_27C(s16 mode, s16 frame)
{
    fn_1_5AC();
}

void fn_1_29C(s16 mode, s16 frame)
{
    fn_1_B78();
}

void fn_1_2BC(s16 mode, s16 frame)
{
    if (fn_1_488()) {
        lbl_1_bss_0 = 0;
        MgSeqModeNext();
    }
}

void fn_1_2F8(s16 mode, s16 frame)
{
    fn_1_DD4();
}

void fn_1_318(s16 mode, s16 frame)
{
    if (fn_1_EA4()) {
        MgSeqModeNext();
    } else {
        MgSeqModeChangeOff();
    }
}

void fn_1_34C(s16 mode, s16 frame)
{
    fn_1_218C();
}

void fn_1_36C(s16 mode, s16 frame)
{
    fn_1_2190();
}

void fn_1_38C(s16 mode, s16 frame)
{
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

void fn_1_3C0(void)
{
    fn_1_21C0();
    fn_1_2398();
    fn_1_3024();
    fn_1_2760();
    lbl_1_bss_20 = 0;
    lbl_1_bss_1C = 0;
    lbl_1_bss_14 = 4;
    lbl_1_bss_10 = 0;
    lbl_1_bss_18 = 0;
    lbl_1_bss_470 = NULL;
    lbl_1_bss_C = -1;
    lbl_1_bss_474 = HuPrcChildCreate(fn_1_5DF4, 100, 0x2000, 0, HuPrcCurrentGet());
}

/* Mode 3 frame: returns nonzero once the round is over (one player left or the 30 second timer ran out). */
s32 fn_1_488(void)
{
    s32 done = 0;

    if (lbl_1_bss_18 == 0) {
        lbl_1_bss_470 = MgTimerCreate(0);
        MgTimerParamSet(lbl_1_bss_470, 0x708, 0, 0);
        MgTimerModeOnSet(lbl_1_bss_470, 0);
    }
    fn_1_2FC8();
    fn_1_4C54();
    fn_1_5338();
    MgActorExec();
    lbl_1_bss_18 = lbl_1_bss_18 + 1;
    if (lbl_1_bss_14 < 2) {
        done = 1;
    }
    if (lbl_1_bss_470) {
        if (MgTimerDoneCheck(lbl_1_bss_470)) {
            HuPrcVSleep();
            done = 1;
        }
        if (done) {
            MgTimerModeOffSet(lbl_1_bss_470);
            MgTimerRecordDispOff(lbl_1_bss_470);
        }
    }
    return done;
}
