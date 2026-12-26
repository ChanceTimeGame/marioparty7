/* actmanDLL: MG sequence scene that creates a ground map, four players and the scene camera, then
 * drives the camera from player zero through the sequence mode hooks. MP7 twin of MP6 actman.c. */
#include "dolphin.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "math.h"

/* Four player objects created in fn_1_2BC (bss 0x4, MGPLAYER *[4]). */
static MGPLAYER *lbl_1_bss_4[4];
/* Actor manager returned by MgActorObjectSetup (bss 0x0). */
static OMOBJMAN *lbl_1_bss_0;

void ObjectSetup(void);
static void fn_1_2BC(OMOBJ *obj);
static void fn_1_5BC(s16 mode, s16 frameNo);
static void fn_1_5E0(s16 mode, s16 frameNo);
static void fn_1_610(s16 mode, s16 frameNo);
static void fn_1_630(s16 mode, s16 frameNo);
static void fn_1_78C(s16 mode, s16 frameNo);
static void fn_1_7AC(s16 mode, s16 frameNo);
static void fn_1_7CC(s16 mode, s16 frameNo);
static void fn_1_91C(s16 mode, s16 frameNo);
static void fn_1_94C(s16 mode, s16 frameNo);

/* MG sequence table (.data 0x0). Word 0x00 holds maxTime and timerPos (both 0); the hooks follow
 * in MGSEQPARAM order: init, fadeIn, start, main, finish, preWin, winner, fadeOut, close. */
MGSEQPARAM lbl_1_data_0 = {
    0, 0, fn_1_5BC, fn_1_5E0,
    fn_1_610, fn_1_630, fn_1_78C, fn_1_7AC,
    fn_1_7CC, fn_1_91C, fn_1_94C,
};

/* Called by the REL prolog (via _prolog in executor.c) to create the actor manager, camera, light,
 * scene object and sequence. */
void ObjectSetup(void)
{
    HU3D_LIGHTID lightId;

    lbl_1_bss_0 = MgActorObjectSetup();
    CRot.x = -20;
    CRot.y = 0;
    CRot.z = 0;
    Center.x = 0;
    Center.y = 150;
    Center.z = 0;
    CZoom = 1000;
    Hu3DCameraCreate(1 << 0);
    Hu3DCameraPerspectiveSet(1 << 0, 45, 20, 15000, 1.2f);
    Hu3DCameraViewportSet(1 << 0, 0, 0, 640, 480, 0, 1);
    omAddObjEx(lbl_1_bss_0, 32730, 0, 0, -1, omOutView);

    lightId = Hu3DGLightCreate(0, 1000, 1000, 0, -1, -1, 255, 255, 255);
    omAddObjEx(lbl_1_bss_0, 10, 3, 0, -1, fn_1_2BC);
    MgSeqCreate(&lbl_1_data_0);
}

/* One-shot object callback added by ObjectSetup (prio 10): builds the ground collision map and
 * the four players, then clears its own objFunc so it runs once. */
static void fn_1_2BC(OMOBJ *obj)
{
    MGACTOR_PARAM param;
    HU3D_MODELID mdlId[4];

    obj->mdlId[0] = mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0, 0x10000000, 2));
    param.height = 150;
    param.radius = 40;
    param.param = 0;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    MgActorColMapInit(mdlId, 1, 40);
    lbl_1_bss_4[0] = MgPlayerCreate(0, &param, 1, 1, ~(1 << 3), NULL);
    param.param++;
    lbl_1_bss_4[1] = MgPlayerCreate(1, &param, 1, 1, ~(1 << 3), NULL);
    param.param++;
    lbl_1_bss_4[2] = MgPlayerCreate(2, &param, 1, 1, ~(1 << 3), NULL);
    param.param++;
    lbl_1_bss_4[3] = MgPlayerCreate(3, &param, 1, 1, ~(1 << 3), NULL);
    param.param++;
    lbl_1_bss_4[0]->actor->pos.x = -300.211f;
    lbl_1_bss_4[0]->actor->pos.y = 300;
    lbl_1_bss_4[0]->actor->pos.z = -85.369f;
    lbl_1_bss_4[1]->actor->pos.x = 200;
    lbl_1_bss_4[1]->actor->pos.y = 300;
    lbl_1_bss_4[1]->actor->pos.z = 0;
    lbl_1_bss_4[2]->actor->pos.x = 4300;
    lbl_1_bss_4[2]->actor->pos.y = 1000;
    lbl_1_bss_4[2]->actor->pos.z = 0;
    lbl_1_bss_4[3]->actor->pos.x = 400;
    lbl_1_bss_4[3]->actor->pos.y = 300;
    lbl_1_bss_4[3]->actor->pos.z = 110;
    obj->objFunc = NULL;
}

/* MG sequence init hook: request the next mode and run one actor update. */
static void fn_1_5BC(s16 mode, s16 frameNo)
{
    MgSeqModeNext();
    MgActorExec();
}

/* MG sequence fade-in hook: request the next mode after frame 90. */
static void fn_1_5E0(s16 mode, s16 frameNo)
{
    if (frameNo > 90) {
        MgSeqModeNext();
    }
}

/* MG sequence start-message hook: request the next mode immediately. */
static void fn_1_610(s16 mode, s16 frameNo)
{
    MgSeqModeNext();
}

/* MG sequence main hook: runs the actors, zooms the camera with the pad 0 triggers, aims the
 * camera centre at player zero and advances the sequence on pad 0 X. */
static void fn_1_630(s16 mode, s16 frameNo)
{
    MgActorExec();
    CZoom += HuPadTrigL[0] / 2;
    CZoom -= HuPadTrigR[0] / 2;
    Center.x = lbl_1_bss_4[0]->actor->pos.x;
    Center.y = lbl_1_bss_4[0]->actor->pos.y + 100;
    Center.z = lbl_1_bss_4[0]->actor->pos.z;
    if (HuPadBtnDown[0] & PAD_BUTTON_X) {
        MgSeqModeNext();
    }
}

/* MG sequence finish-message hook: request the following sequence mode immediately. */
static void fn_1_78C(s16 mode, s16 frameNo)
{
    MgSeqModeNext();
}

/* MG sequence pre-winner hook: request the winner mode immediately. */
static void fn_1_7AC(s16 mode, s16 frameNo)
{
    MgSeqModeNext();
}

/* MG sequence winner hook: on frame 1 starts player zero's win motion (0xB00006) and places the
 * model at the camera centre; on later frames it raises the model Y by 2 per frame. */
static void fn_1_7CC(s16 mode, s16 frameNo)
{
    int motId;

    if (frameNo == 1) {
        motId = CharMotionCreate(lbl_1_bss_4[0]->charNo, 0xB00006);
        Hu3DModelPosSet(lbl_1_bss_4[0]->actor->mdlId, Center.x, Center.y, Center.z);
        CharMotionShiftSet(lbl_1_bss_4[0]->actor->mdlId, motId, 0.0f, 5.0f, (1 << 30) | (1 << 0));
        return;
    }
    Hu3DModelPosSet(lbl_1_bss_4[0]->actor->mdlId, Center.x, Center.y + frameNo * 2, Center.z);
}

/* MG sequence fade-out hook: request the next mode from frame 60 on. */
static void fn_1_91C(s16 mode, s16 frameNo)
{
    if (frameNo >= 60) {
        MgSeqModeNext();
    }
}

/* Close hook: request the next mode immediately. */
static void fn_1_94C(s16 mode, s16 frameNo)
{
    MgSeqModeNext();
}
