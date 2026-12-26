/* endingdll: ending-scene REL. ObjectSetup starts child processes (indices 1..7) that run the
 * scene in order. */
#include "dolphin.h"
#include "math.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

typedef struct EndingChildInfo {
    /* 0x0 */ u16 priority;
    /* 0x2 */ u16 stackSize;
} EndingChildInfo; /* size 0x4; lbl_1_data_0[8] indexed by child index */

typedef struct EndingWindowEntry {
    /* 0x0 */ u32 word00; /* low half is speakerNo; the whole word is copied to windowMess */
    /* 0x4 */ u32 messNo;
    /* 0x8 */ s32 sleepFrames; /* HuPrcSleep takes twice this value */
} EndingWindowEntry; /* size 0xC; lbl_1_data_24C[12] */

/* Joint table entry: model slot (index into modelIds) and the data number of the joint motion. */
typedef struct EndingJointEntry {
    /* 0x0 */ u32 modelIdx;
    /* 0x4 */ u32 dataNum;
} EndingJointEntry; /* size 0x8 */

typedef struct EndingCharMotion {
    /* 0x0 */ u32 charNo;
    /* 0x4 */ u32 motionNo;
} EndingCharMotion; /* size 0x8; lbl_1_data_A4[6] */

/* Model record used for scene models (characters, props). Three copies live in EndingWork (0xC0, 0xEC, 0x118). */
typedef struct EndingModel {
    /* 0x00 */ s16 index; /* 0 for the 0xC0 record, 1 and 2 for the others */
    /* 0x02 */ s16 charNo; /* char number */
    /* 0x04 */ s16 modelId;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 *motions; /* motion table; entries read at +0x0, +0x2, ... +0xC */
    /* 0x0C */ HuVecF pos;
    /* 0x18 */ HuVecF rot;
    /* 0x24 */ s16 modelId2; /* second model, killed with the record */
    /* 0x26 */ s16 unk26;
    /* 0x28 */ u32 unk28;
} EndingModel; /* size 0x2C */

/* Texture copy block at work+0x144 (read by fn_1_264C). Only the fields at 0x1C..0x2C are named. */
typedef struct EndingCopyBlock {
    /* 0x00 */ HU3D_MODELID modelId; /* model id from work->modelIds[7] */
    /* 0x02 */ u8 unk02[0x2];
    /* 0x04 */ HuVecF pos;
    /* 0x10 */ HuVecF rot;
    /* 0x1C */ s32 copyX; /* copy source rect; fn_1_2810 centres it on the character */
    /* 0x20 */ s32 copyY;
    /* 0x24 */ s32 copyW;
    /* 0x28 */ s32 copyH;
    /* 0x2C */ void *copyDst; /* GXCopyTex destination */
    /* 0x30 */ GXTexObj texObj; /* texture object for GXLoadTexObj, used by fn_1_26CC */
} EndingCopyBlock; /* size 0x50 */

/* Module work area; lbl_1_bss_4. Children are processes created by fn_1_1AC. */
typedef struct EndingWork {
    /* 0x00 */ HUPROCESS *child[8]; /* child[k] is the handle of child index k; child[0] holds the omInitObjMan result (ObjectSetup), which fn_1_1AC also passes as the parent. */
    /* 0x20 */ s32 childFlag[8]; /* state word per child index; fn_1_234 sets, fn_1_244 waits */
    /* 0x40 */ HU3D_LIGHTID lightId; /* returned by Hu3DGLightCreateV in fn_1_1BB8 */
    /* 0x42 */ u8 unk42[0x2];
    /* 0x44 */ HuVecF lightPosA;
    /* 0x50 */ HuVecF lightPosB;
    /* 0x5C */ HuVecF lightDir;
    /* 0x68 */ GXColor lightColor;
    /* 0x6C */ OMCAMERAVIEW cameraView; /* passed to omCameraViewSetMulti */
    /* 0x88 */ ANIMDATA *unk88; /* anim passed to Hu3DParticleCreate in fn_1_2E50 */
    /* 0x8C */ ANIMDATA *unk8C; /* anim passed to Hu3DParticleCreate in fn_1_3430 */
    /* 0x90 */ s16 modelIds[0xC]; /* model ids for the scene models made in fn_1_1CF8 (index 0..11); 8 and 10 are read by fn_1_1FE8 */
    /* 0xA8 */ s16 motion[0xA]; /* motion ids: motion[0] for the 0xC0 record, motion[1..9] from the fn_1_1CF8 joint table */
    /* 0xBC */ s16 padNo; /* pad number of GwPlayerConf[0] */
    /* 0xBE */ u8 unkBE[0x2];
    /* 0xC0 */ EndingModel charRec;
    /* 0xEC */ EndingModel modelA;
    /* 0x118 */ EndingModel modelB;
    /* 0x144 */ EndingCopyBlock copyBlock;
    /* 0x194 */ s16 model194;
    /* 0x196 */ u8 unk196[0x3A];
    /* 0x1D0 */ HUWINID msgWinId; /* message window used by fn_1_2D20 */
    /* 0x1D2 */ s16 windowId;
    /* 0x1D4 */ s32 windowSleep;
    /* 0x1D8 */ u32 windowMess;
    /* 0x1DC */ s32 windowActive;
    /* 0x1E0 */ s32 ready; /* set to 1 by the child at index 6 when its setup is done */
    /* 0x1E4 */ s32 unk1E4;
} EndingWork; /* size 0x1E8 */

/* Child process entry points: ObjectSetup passes them to fn_1_1AC. */
void fn_1_298(void);
void fn_1_3DC(void);
void fn_1_5AC(void);
void fn_1_14F4(void);

extern s16 GwLanguage;

/* Priority and stack size per child index. */
/* 0x0 */ EndingChildInfo lbl_1_data_0[0x8] = { { 0x2000, 0x0000 }, { 0x0064, 0x1000 }, { 0x0065, 0x2000 }, { 0x0066, 0x2000 }, { 0x0067, 0x2000 }, { 0x0068, 0x4000 }, { 0x0069, 0x2000 }, { 0x006A, 0x2000 } };
/* 0x0 */ EndingWork lbl_1_bss_4;
s32 lbl_1_bss_0;


/* Module functions in address order. Signatures marked (guess) have unverified argument types. */
void ObjectSetup(void);
void fn_1_1AC(EndingWork *work, s32 index, void (*func)(void));
void fn_1_234(EndingWork *work, s32 index, s32 value);
void fn_1_244(EndingWork *work, s32 index, s32 value);
void fn_1_298(void);
void fn_1_3DC(void);
void fn_1_5AC(void);
void fn_1_1258(void);
void fn_1_13DC(void);
void fn_1_14F4(void);
void fn_1_177C(EndingWork *work);
void fn_1_1A20(EndingWork *work, s32 index, HuVecF *a, HuVecF *b);
void fn_1_1BB8(EndingWork *work);
void fn_1_1CF8(EndingWork *work);
void fn_1_1FE8(EndingWork *work);
void fn_1_2344(EndingModel *model);
void fn_1_2384(EndingWork *work);
void fn_1_2404(EndingWork *work);
void fn_1_2454(EndingWork *work);
void fn_1_264C(s16 layerNo);
void fn_1_26CC(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_2810(EndingCopyBlock *blk, s16 modelId, s16 index);
void fn_1_2A00(); /* the call passes the work, the definition has no parameter */
void fn_1_2A34(EndingWork *work, s32 index);
void fn_1_2B10(EndingWork *work);
void fn_1_2B5C(EndingWork *work, s32 index);
void fn_1_2C18(EndingWork *work);
void fn_1_2C54(EndingWork *work);
void fn_1_2D20(void);
void fn_1_2E50(EndingWork *work, EndingModel *model);
void fn_1_30AC(EndingModel *model);
void fn_1_3160(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx); /* particle hook */
void fn_1_3430(EndingWork *work, EndingModel *model);
void fn_1_35B8(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx); /* particle hook */
void fn_1_3810(f32 *t, Vec *pts, Vec *coef, s32 n);
Vec fn_1_3E3C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n);
f32 fn_1_4134(s32 a, s32 b);
f32 fn_1_418C(s32 a, s32 b);
f32 fn_1_423C(s32 a, s32 b);
f32 fn_1_42DC(s32 a, s32 b);
Vec fn_1_439C(f32 t, Vec *a, Vec *b);
void fn_1_4414(EndingWork *work);
s32 fn_1_4964(s32 seId, s16 modelId, s16 cam);

/* Creates the scene children and sets up the work area. Sets lbl_1_bss_0 (stream id) to -1. */
void ObjectSetup(void)
{
    EndingWork *work = &lbl_1_bss_4;
    s32 i;

    for (i = 0; i < 8; i++) {
        work->child[i] = NULL;
        work->childFlag[i] = 0;
    }
    work->child[0] = (HUPROCESS *)omInitObjMan(10, 0x6A);
    fn_1_177C(work);
    fn_1_1BB8(work);
    fn_1_1CF8(work);
    fn_1_2A00(work);
    fn_1_2454(work);
    work->ready = 0;
    work->unk1E4 = 0;
    lbl_1_bss_0 = -1;
    fn_1_1AC(work, 7, fn_1_298);
    fn_1_1AC(work, 6, fn_1_3DC);
    fn_1_1AC(work, 5, fn_1_5AC);
    fn_1_1AC(work, 4, fn_1_14F4);
}

/* Creates the child process for index and records its handle; the child starts with state -1. */
void fn_1_1AC(EndingWork *work, s32 index, void (*func)(void))
{
    work->child[index] = HuPrcChildCreate(func, lbl_1_data_0[index].priority, lbl_1_data_0[index].stackSize, 0,
                                          work->child[0]);
    work->childFlag[index] = -1;
}

/* Sets the state word for a child index. */
void fn_1_234(EndingWork *work, s32 index, s32 value)
{
    work->childFlag[index] = value;
}

/* Waits while the state word for a child index equals value. */
void fn_1_244(EndingWork *work, s32 index, s32 value)
{
    while (work->childFlag[index] == value) {
        HuPrcVSleep();
    }
}

/* Child 7 main sequence: wipe in, intro sound, wait for ready (set by child 6), start the message
 * window, fade out the stream, wipe out, kill children 1..6, stop audio and models, then return
 * from the overlay. */
void fn_1_298(void)
{
    EndingWork *work = &lbl_1_bss_4;
    s32 sfx = -1;
    s32 sfx2 = -1;
    s32 waited;
    s32 i;

    sfx = HuAudFXPlay(0x3A3);
    WipeCreate(1, 0, 0x3C);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    sfx2 = HuAudFXPlay(0x3A0);
    fn_1_2C54(work);
    waited = 0;
    while (work->ready != 1) {
        HuPrcVSleep();
        waited++;
    }
    if (lbl_1_bss_0 != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_0, 0x3E8);
        lbl_1_bss_0 = -1;
    }
    HuAudFXAllStop();
    WipeCreate(2, 0, 0x3C);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    for (i = 1; i < 7; i++) {
        if (work->child[i] != NULL) {
            HuPrcKill(work->child[i]);
        }
    }
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}

/* Child 6 scene timing: sets the state words for children 5 and 4 in turn, waiting on each
 * (fn_1_244) and sleeping between steps. Sets ready when the sequence is done, clears child[6]
 * and ends the process. */
void fn_1_3DC(void)
{
    EndingWork *work = &lbl_1_bss_4;

    fn_1_234(work, 5, 10);
    HuPrcSleep(0x78);
    fn_1_244(work, 5, 10);
    HuPrcSleep(0x1E);
    fn_1_234(work, 5, 0);
    fn_1_244(work, 5, 0);
    fn_1_234(work, 4, 0);
    fn_1_244(work, 4, 0);
    fn_1_234(work, 5, 1);
    fn_1_244(work, 5, 1);
    fn_1_234(work, 5, 2);
    fn_1_234(work, 4, 1);
    fn_1_244(work, 4, 1);
    fn_1_244(work, 5, 2);
    fn_1_234(work, 5, 3);
    fn_1_244(work, 5, 3);
    fn_1_234(work, 4, 2);
    fn_1_244(work, 4, 2);
    fn_1_234(work, 5, 4);
    fn_1_244(work, 5, 4);
    HuPrcSleep(0x3C);
    fn_1_234(work, 4, 3);
    fn_1_244(work, 4, 3);
    fn_1_234(work, 5, 5);
    HuPrcSleep(0x1E);
    fn_1_234(work, 4, 4);
    fn_1_244(work, 4, 4);
    fn_1_234(work, 4, 5);
    fn_1_244(work, 4, 5);
    fn_1_234(work, 4, 6);
    fn_1_234(work, 5, 6);
    fn_1_244(work, 4, 6);
    work->ready = 1;
    work->child[6] = NULL;
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}

/* Child process 5: main scene state machine. Dispatches on childFlag[5] (set by fn_1_3DC and by the
 * states themselves); state 10 is the opening camera pan, states 0..6 are the scene beats, -1 is idle
 * (7..9 have no case). Each beat sets the state back to -1 when it ends. State 4 creates child 2
 * (fn_1_13DC) and child 3 (fn_1_1258). */
void fn_1_5AC(void)
{
    EndingWork *work = &lbl_1_bss_4;
    EndingModel *modelA = &work->modelA;
    EndingModel *modelB = &work->modelB;
    EndingModel *charRec = &work->charRec;
    s32 sfxHandle;
    s32 i;
    HuVecF pathA[2]; /* start points: camera eye and centre, or model A's way */
    HuVecF pathB[2]; /* end points, or model B's way */
    HuVecF pos;
    HuVecF eye;
    HuVecF center;
    f32 t;

    for (;;) {
        switch (work->childFlag[5]) {
        case 10: {
            pathA[0] = (HuVecF){ 0.0f, 270.0f, 1800.0f };
            pathA[1] = (HuVecF){ 0.0f, 0.0f, 0.0f };
            pathB[0] = (HuVecF){ 0.0f, 250.0f, 1600.0f };
            pathB[1] = (HuVecF){ 0.0f, 0.0f, 0.0f };

            for (i = 0; i <= 0xF0;) {
                t = fn_1_42DC(i, 0xF0);
                eye = fn_1_439C(t, &pathA[0], &pathB[0]);
                center = fn_1_439C(t, &pathA[1], &pathB[1]);
                fn_1_1A20(work, 2, &eye, &center);
                i++;
                HuPrcVSleep();
            }
            work->childFlag[5] = -1;
            break;
        }
        case 0: {
            Hu3DModelAttrReset(modelA->modelId, 1);
            Hu3DModelAttrReset(modelB->modelId, 1);
            Hu3DMotionSet(modelA->modelId, modelA->motions[0]);
            Hu3DMotionSet(modelB->modelId, modelA->motions[4]);
            Hu3DModelAttrReset(modelA->modelId, 0x40000002);
            Hu3DModelAttrReset(modelB->modelId, 0x40000002);
            modelA->rot = (HuVecF){ 0.0f, 0.0f, 135.0f };
            modelB->rot = (HuVecF){ 0.0f, 0.0f, 135.0f };
            pathA[0] = (HuVecF){ 400.0f, 700.0f, 500.0f };
            pathA[1] = (HuVecF){ -50.0f, 100.0f, 100.0f };
            pathB[0] = (HuVecF){ 600.0f, 700.0f, 500.0f };
            pathB[1] = (HuVecF){ 100.0f, 50.0f, 100.0f };

            i = 0;
            for (i = 0; i <= 0xF;) {
                t = fn_1_423C(i, 0xF);
                pos = fn_1_439C(t, &pathA[0], &pathA[1]);
                modelA->pos = pos;
                modelA->rot.y += 30.0f;
                pos = fn_1_439C(t, &pathB[0], &pathB[1]);
                modelB->pos = pos;
                modelB->rot.y += 30.0f;
                if (i == 0xD) {
                    Hu3DModelPosSet(work->modelIds[6], 0.0f, 300.0f, 500.0f);
                    Hu3DModelAttrReset(work->modelIds[6], 1);
                    Hu3DModelAttrReset(work->modelIds[6], 0x40000002);
                    Hu3DModelAttrReset(work->modelIds[6], 0x40000001);
                    Hu3DMotionTimeSet(work->modelIds[1], 0.0f);
                    HuAudFXPlay(0x3A1);
                }
                if (i == 0xF) {
                    modelA->pos = (HuVecF){ -130.0f, -50.0f, 150.0f };
                    modelB->pos = (HuVecF){ 150.0f, 0.0f, 200.0f };
                    modelA->rot = (HuVecF){ -5.0f, -30.0f, 0.0f };
                    modelB->rot = (HuVecF){ 0.0f, 0.0f, 0.0f };
                    fn_1_2E50(work, modelA);
                    fn_1_2E50(work, modelB);
                    Hu3DModelShadowSet(modelA->modelId);
                    Hu3DModelShadowSet(modelB->modelId);
                }
                fn_1_2344(modelA);
                fn_1_2344(modelB);
                i++;
                HuPrcVSleep();
            }

            for (i = 0; i < 0x3C;) {
                t = 40.0f - 40.0f * fn_1_4134(i, 0x3C);
                work->cameraView.center.y =
                    (f32)(t * sin(M_PI * (2880.0f * fn_1_4134(i, 0x3C)) / 180.0));
                omCameraViewSetMulti(2, &work->cameraView);
                i++;
                HuPrcVSleep();
            }
            work->cameraView.center.x = 0.0f;
            work->cameraView.center.y = 0.0f;
            omCameraViewSetMulti(2, &work->cameraView);
            sfxHandle = HuAudFXPlay(0x3A2);
            while (Hu3DMotionEndCheck(work->modelIds[6]) == 0) {
                HuPrcVSleep();
            }
            Hu3DModelAttrSet(work->modelIds[6], 1);
            Hu3DMotionStartEndSet(work->modelIds[1], 199.0f, 599.0f);
            Hu3DModelAttrSet(work->modelIds[1], 0x40000001);
            work->childFlag[5] = -1;
            break;
        }
        case 1:
            Hu3DMotionShiftSet(modelB->modelId, modelB->motions[5], 0.0f, 8.0f, 0);
            fn_1_30AC(modelB);
            for (;;) {
                if (Hu3DMotionIDGet(modelB->modelId) == modelB->motions[5] &&
                    Hu3DMotionEndCheck(modelB->modelId) == 1) {
                    break;
                }
                HuPrcVSleep();
            }
            work->childFlag[5] = -1;
            break;
        case 2:
            Hu3DMotionShiftSet(modelB->modelId, modelB->motions[6], 0.0f, 8.0f,
                               0x40000001);
            Hu3DMotionAttrSet(modelB->motions[6], 1);
            fn_1_3430(work, modelB);
            work->childFlag[5] = -1;
            break;
        case 3:
            Hu3DMotionShiftSet(modelA->modelId, modelA->motions[1], 0.0f, 8.0f, 0);
            fn_1_30AC(modelA);
            HuAudFXStop(sfxHandle);
            HuPrcSleep(60);
            fn_1_3430(work, modelA);
            work->childFlag[5] = -1;
            break;
        case 4: {
            eye = (HuVecF){ 0.0f, 100.0f, 300.0f };
            center = (HuVecF){ 0.0f, 100.0f, 0.0f };

            fn_1_1A20(work, 1, &eye, &center);
            fn_1_2810(&work->copyBlock, charRec->modelId, charRec->charNo);
            eye = (HuVecF){ -370.0f, 300.0f, -1900.0f };
            center = (HuVecF){ -370.0f, 110.0f, 0.0f };
            fn_1_1A20(work, 2, &eye, &center);
            Hu3DModelKill(modelA->modelId2);
            Hu3DModelKill(modelB->modelId2);
            fn_1_1AC(work, 2, fn_1_13DC);
            Hu3DMotionTimeSet(work->modelIds[4], 0.0f);
            Hu3DMotionTimeSet(work->modelIds[3], 0.0f);
            if (lbl_1_bss_0 == -1) {
                lbl_1_bss_0 = HuAudBGMPlay(7);
            }
            HuPrcVSleep();
            Hu3DModelAttrReset(work->modelIds[2], 1);
            Hu3DModelAttrReset(work->modelIds[2], 0x40000002);
            Hu3DModelAttrSet(work->modelIds[2], 0x40000001);
            CharModelAttrReset(charRec->charNo, 1);
            fn_1_2344(charRec);
            Hu3DModelAttrSet(modelA->modelId, 1);
            modelA->modelId = work->modelIds[9];
            Hu3DModelShadowSet(modelA->modelId);
            Hu3DMotionSet(modelA->modelId, modelA->motions[3]);
            Hu3DModelAttrReset(modelA->modelId, 1);
            Hu3DModelAttrReset(modelA->modelId, 0x40000002);
            Hu3DModelAttrReset(modelA->modelId, 0x40000001);
            modelA->pos = (HuVecF){ -130.0f, 0.0f, 150.0f };
            fn_1_2344(modelA);
            Hu3DMotionSet(modelB->modelId, modelB->motions[7]);
            Hu3DModelAttrSet(modelB->modelId, 0x40000001);
            modelB->pos = (HuVecF){ 200.0f, 0.0f, 200.0f };
            fn_1_2344(modelB);
            Hu3DModelAttrReset(work->copyBlock.modelId, 1);
            Hu3DModelAttrReset(work->copyBlock.modelId, 0x40000002);
            Hu3DModelAttrReset(work->copyBlock.modelId, 0x40000001);
            fn_1_1AC(work, 3, fn_1_1258);
            work->childFlag[5] = -1;
            break;
        }
        case 5:
            /* wait for modelB's motion to come back to its start */
            do {
                HuPrcVSleep();
            } while (!(Hu3DMotionTimeGet(modelB->modelId) <= 1.0f));
            Hu3DMotionShiftSet(modelB->modelId, modelB->motions[8], 0.0f, 8.0f,
                               0x40000001);
            Hu3DMotionAttrSet(modelB->motions[8], 1);
            work->childFlag[5] = -1;
            break;
        case 6:
            Hu3DMotionShiftSet(modelB->modelId, modelB->motions[7], 0.0f, 8.0f,
                               0x40000001);
            work->childFlag[5] = -1;
            break;
        case -1:
            break;
        }
        HuPrcVSleep();
    }
}

/* Child process: drives the motion of model A (modelA). Stage 1 waits for motions[3] to end a random
 * 2..5 times, then shifts to motions[2]. Stage 2 waits for motions[2] to end once or twice, then
 * shifts back to motions[3] and the cycle restarts. */
void fn_1_1258(void)
{
    EndingWork *work = &lbl_1_bss_4;
    EndingModel *model = &work->modelA;
    s32 count;

    (void)work; /* emits nothing, but the use count puts work above the ?: temporary */
    for (;;) {
        count = frandmod(4) + 2;
        for (;;) {
            if (Hu3DMotionIDGet(model->modelId) == model->motions[3] &&
                Hu3DMotionEndCheck(model->modelId) == 1) {
                count--;
                if (count == 0) {
                    Hu3DMotionShiftSet(model->modelId, model->motions[2], 0.0f, 8.0f, 0);
                    break;
                }
                Hu3DMotionTimeSet(model->modelId, 0.0f);
            }
            HuPrcVSleep();
        }
        count = (frandmod(10) < 5) ? 1 : 2;
        for (;;) {
            if (Hu3DMotionIDGet(model->modelId) == model->motions[2] &&
                Hu3DMotionEndCheck(model->modelId) == 1) {
                HuPrcSleep(30);
                count--;
                if (count == 0) {
                    Hu3DMotionShiftSet(model->modelId, model->motions[3], 0.0f, 20.0f, 0);
                    break;
                }
                Hu3DMotionShiftSet(model->modelId, model->motions[2], 0.0f, 20.0f, 0);
                HuPrcSleep(20);
            }
            HuPrcVSleep();
        }
    }
}

/* Child process: places model work->modelIds[5] at (-3000, -110, 5500), then every frame moves it
 * along z, scales it and moves the copy-block model along x. Never returns. */
void fn_1_13DC(void)
{
    EndingWork *work = &lbl_1_bss_4;
    EndingCopyBlock *blk = &work->copyBlock;
    HuVecF pos;
    HU3D_MODELID modelId;
    f32 scale;

    modelId = work->modelIds[5];
    pos = (HuVecF){ -3000.0f, -110.0f, 5500.0f };
    scale = 0.75f;
    Hu3DModelAttrReset(modelId, 1);
    Hu3DModelAttrReset(modelId, 0x40000002);
    Hu3DModelAttrSet(modelId, 0x40000001);
    Hu3DModelPosSetV(modelId, &pos);
    for (;;) {
        pos.z += 2.0f;
        Hu3DModelPosSetV(modelId, &pos);
        Hu3DModelScaleSet(modelId, scale, scale, scale);
        blk->pos.x += 0.043f;
        Hu3DModelPosSetV(blk->modelId, &blk->pos);
        HuPrcVSleep();
    }
}

/* Child process 4: speaker and window driver. Dispatches on childFlag[4] (the state word set by
 * fn_1_5AC); each state plays speech sound effects through fn_1_4964, opens message windows and
 * sets the state back to -1 when done. States 0..6; the jump table is in the REL's .data. */
void fn_1_14F4(void)
{
    EndingWork *work = &lbl_1_bss_4;
    EndingModel *modelA = &work->modelA;
    EndingModel *modelB = &work->modelB;

    for (;;) {
        switch (work->childFlag[4]) {
        case 0:
            fn_1_4964(0x354, modelA->modelId, 2);
            fn_1_2A34(work, 0);
            fn_1_2B10(work);
            HuPrcSleep(30);
            fn_1_4964(0x35E, modelB->modelId, 2);
            fn_1_2A34(work, 1);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case 1:
            fn_1_4964(0x35D, modelB->modelId, 2);
            fn_1_2A34(work, 2);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case 2:
            fn_1_4964(0x353, modelA->modelId, 2);
            fn_1_2A34(work, 3);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case 3:
            fn_1_2404(work);
            fn_1_4964(0x34F, modelA->modelId, 2);
            fn_1_2A34(work, 4);
            fn_1_2B10(work);
            HuPrcSleep(30);
            fn_1_4964(0x35D, modelB->modelId, 2);
            fn_1_2A34(work, 5);
            fn_1_2B10(work);
            HuPrcSleep(30);
            fn_1_4964(0x34F, modelA->modelId, 2);
            fn_1_2A34(work, 6);
            fn_1_2B10(work);
            HuPrcSleep(30);
            fn_1_4964(0x35D, modelB->modelId, 2);
            fn_1_2A34(work, 7);
            fn_1_2B10(work);
            HuPrcSleep(30);
            fn_1_4964(0x351, modelA->modelId, 2);
            fn_1_2A34(work, 8);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case 4:
            fn_1_4964(0x35E, modelB->modelId, 2);
            fn_1_2A34(work, 9);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case 5:
            fn_1_4964(0x34F, modelA->modelId, 2);
            fn_1_2A34(work, 10);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case 6:
            fn_1_4964(0x35D, modelB->modelId, 2);
            fn_1_2A34(work, 11);
            fn_1_2B10(work);
            work->childFlag[4] = -1;
            break;
        case -1:
            break;
        }
        HuPrcVSleep();
    }
}

/* Scene data. It stands here and not at the top because the original .data has it after the two jump tables. */
u32 lbl_1_data_70[0xC] = { 0x002C0000, 0x002C0001, 0x002C0005, 0x002C0006, 0x002C0007, 0x002C0004, 0x002C0002, 0x002C0003, 0x002C0009, 0x002C000C, 0x002C000F, 0x002C0008 };
u32 lbl_1_data_A0 = 0x00AA005C;
/* 0xA4 */ EndingCharMotion lbl_1_data_A4[0x6] = { { 0x00000000, 0x002C0015 }, { 0x00000001, 0x002C0016 }, { 0x00000002, 0x002C0017 }, { 0x00000006, 0x002C0018 }, { 0x00000007, 0x002C0019 }, { 0x00000009, 0x002C001A } };
/* 0xD4 */ EndingJointEntry lbl_1_data_D4[0x9] = { { 0x00000008, 0x002C000A }, { 0x00000008, 0x002C000B }, { 0x00000009, 0x002C000D }, { 0x00000009, 0x002C000E }, { 0x0000000A, 0x002C0010 }, { 0x0000000A, 0x002C0011 }, { 0x0000000A, 0x002C0012 }, { 0x0000000A, 0x002C0013 }, { 0x0000000A, 0x002C0014 } };
HuVecF lbl_1_data_11C[0xC] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -50.0f }, { 0.0f, 0.0f, -50.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -120.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -100.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -80.0f }, { 0.0f, 0.0f, -50.0f } };
HuVecF lbl_1_data_1AC[0xC] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 20.0f, 0.0f }, { 0.0f, 140.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, -20.0f, 0.0f }, { 20.0f, 140.0f, 0.0f }, { 50.0f, 120.0f, 0.0f }, { 0.0f, -160.0f, 0.0f }, { 0.0f, -150.0f, 0.0f }, { 0.0f, -150.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; /* per-index offset vectors for fn_1_2810 */
char lbl_1_data_23C[0x10] = "a-itemhook-body";
/* 0x24C */ EndingWindowEntry lbl_1_data_24C[0xC] = { { 0x00000007, 0x0006000F, 0x000000C8 }, { 0x00000015, 0x00060010, 0x00000064 }, { 0x00000015, 0x00060011, 0x00000064 }, { 0x00000007, 0x00060012, 0x00000032 }, { 0x00000007, 0x00060013, 0x00000064 }, { 0x00000015, 0x00060014, 0x00000064 }, { 0x00000007, 0x00060015, 0x00000064 }, { 0x00000015, 0x00060016, 0x00000064 }, { 0x00000007, 0x00060017, 0x00000064 }, { 0x00000015, 0x00060018, 0x00000064 }, { 0x00000007, 0x00060019, 0x00000064 }, { 0x00000015, 0x0006001A, 0x00000064 } };
u8 lbl_1_data_2DC[0x4][0x4] = { { 0x9E, 0xF9, 0x9E, 0x00 }, { 0xFD, 0xF9, 0xC9, 0x00 }, { 0xFB, 0xC9, 0xDF, 0x00 }, { 0xC7, 0xA8, 0xE4, 0x00 } }; /* per index: r, g, b (fourth byte unused) */

/* Sets up the scene camera (bit 3) and the shadow (bit 2), and adds the view object that calls
 * omOutViewMulti. Camera and shadow constants come from the rodata tables. */
void fn_1_177C(EndingWork *work)
{
    HuVecF camPos;
    HuVecF camTarget;
    HuVecF camUp;
    HuVecF eye;
    HuVecF center;
    OMOBJ *obj;

    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(3, 0.0f, 0.0f, 640.0f, 480.0f,
                          0.0f, 1.0f);
    Hu3DCameraScissorSet(3, 0, 0, 640, 480);
    obj = omAddObjEx((OMOBJMAN *)work->child[0], 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 2;
    eye = (HuVecF){ 0.0f, 300.0f, 2000.0f };
    center = (HuVecF){ 0.0f, 0.0f, 0.0f };
    fn_1_1A20(work, 3, &eye, &center);
    Hu3DShadowMultiCreate(15.0f, 1000.0f, 6000.0f, 2);
    Hu3DShadowMultiTPLvlSet(0.4f, 2);
    camPos = (HuVecF){ 0.0f, 2000.0f, 2000.0f };
    camUp = (HuVecF){ 0.0f, 1.0f, 0.0f };
    camTarget = (HuVecF){ 0.0f, 0.0f, 0.0f };
    Hu3DShadowMultiPosSet(&camPos, &camUp, &camTarget, 2);
    Hu3DShadowMultiSizeSet(0x1E0, 2);
}

/* Aims the camera from b toward a: the view centre is b, the rotation is the angle from the up
 * vector (x), the yaw of the direction (y) and zero (z), and zoom is the distance a to b. Calls
 * omCameraViewSetMulti with index as the camera bits. */
void fn_1_1A20(EndingWork *work, s32 index, HuVecF *a, HuVecF *b)
{
    Vec dir;
    Vec unused = { 1.0f, 0.0f, 0.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    f32 dot;
    f32 angle;
    f32 angle2;

    PSVECSubtract(a, b, &dir);
    work->cameraView.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    work->cameraView.center = *b;
    dot = PSVECDotProduct(&up, &dir);
    angle = (f32)acos(dot);
    angle2 = angle;
    work->cameraView.rot.x = (180.0f * angle2) / M_PI - 90.0;
    work->cameraView.rot.y = atan2(dir.x, dir.z) / M_PI * 180.0;
    work->cameraView.rot.z = 0.0f;
    omCameraViewSetMulti((s16)index, &work->cameraView);
}

/* Creates the scene light from two rodata positions and a colour. The light direction is the
 * normalized difference of the positions; the light is then made static. */
void fn_1_1BB8(EndingWork *work)
{

    work->lightPosA = (HuVecF){ 0.0f, 0.0f, 0.0f };
    work->lightPosB = (HuVecF){ 0.0f, 4000.0f, 8000.0f };
    work->lightColor = (GXColor){ 0xFF, 0x99, 0x7F, 0x00 };
    PSVECSubtract(&work->lightPosA, &work->lightPosB, &work->lightDir);
    PSVECNormalize(&work->lightDir, &work->lightDir);
    work->lightId = Hu3DGLightCreateV(&work->lightPosB, &work->lightDir, &work->lightColor);
    Hu3DGLightStaticSet(work->lightId, 1);
}

/* Creates the twelve scene models (data numbers from lbl_1_data_70, ids into modelIds), joins the
 * nine joint motions from lbl_1_data_D4, makes the character and the two extra records, then sets
 * the animation and attribute state of the scene models and the shadow. */
void fn_1_1CF8(EndingWork *work)
{
    s32 i;
    HU3D_MODELID modelId;

    for (i = 0; i < 12; i++) {
        modelId = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_70[i], HU_MEMNUM_OVL, HEAP_DATA));
        work->modelIds[i] = modelId;
        Hu3DModelPosSet(modelId, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(modelId, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(modelId, 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(modelId, 2);
        Hu3DModelLayerSet(modelId, 1);
        Hu3DModelAttrSet(modelId, 1);
        Hu3DModelAttrSet(modelId, 0x40000002);
        Hu3DModelAttrSet(modelId, 0x40000001);
    }
    modelId = work->modelIds[2];
    Hu3DModelCameraSet(modelId, 1);
    Hu3DModelLayerSet(modelId, 0);
    Hu3DModelLightBitReset(modelId, work->lightId);
    for (i = 0; i < 9; i++) {
        (&work->motion[1])[i] = Hu3DJointMotion(work->modelIds[lbl_1_data_D4[i].modelIdx],
                                              HuDataSelHeapReadNum(lbl_1_data_D4[i].dataNum, HU_MEMNUM_OVL, HEAP_DATA));
    }
    fn_1_1FE8(work);
    work->unk88 = HuSprAnimRead(HuDataSelHeapReadNum(0x2B0008, HU_MEMNUM_OVL, HEAP_DATA));
    work->unk8C = HuSprAnimRead(HuDataSelHeapReadNum(0x2B0007, HU_MEMNUM_OVL, HEAP_DATA));
    modelId = work->modelIds[0];
    Hu3DModelAttrReset(modelId, 1);
    Hu3DModelAttrReset(modelId, 0x40000002);
    Hu3DModelShadowMapSet(modelId);
    modelId = work->modelIds[1];
    Hu3DModelAttrReset(modelId, 1);
    Hu3DModelAttrReset(modelId, 0x40000002);
    Hu3DMotionTimeSet(modelId, 199.0f);
    modelId = work->modelIds[3];
    Hu3DModelAttrReset(modelId, 1);
    Hu3DModelAttrReset(modelId, 0x40000002);
    Hu3DModelAttrSet(modelId, 0x40000001);
    Hu3DMotionSpeedSet(modelId, 0.5f);
    modelId = work->modelIds[4];
    Hu3DModelAttrReset(modelId, 1);
    Hu3DModelAttrReset(modelId, 0x40000002);
    Hu3DModelAttrSet(modelId, 0x40000001);
    fn_1_2384(work);
}

/* Creates the character-0 model (record 0xC0) from GwPlayerConf[0] and the per-character position
 * table, then the two extra records (0xEC, 0x118) with their fixed rotation and model ids. The
 * motion id is taken from the motion table lbl_1_data_A4, falling back to lbl_1_data_A0. */
void fn_1_1FE8(EndingWork *work)
{
    EndingModel *model;
    s32 i;
    s16 player;

    player = 0;
    model = &work->charRec;
    model->index = 0;
    model->charNo = GwPlayerConf[player].charNo;
    model->pos = lbl_1_data_11C[model->charNo];
    model->pos.z -= 10.0f;
    model->rot = (HuVecF){ 0.0f, 0.0f, 0.0f };
    model->rot.x = 15.0f;
    if (model->charNo == 7) {
        model->rot.x -= 15.0f;
    }
    work->padNo = GwPlayerConf[player].padNo;
    model->modelId = CharModelCreate(model->charNo, 2);
    work->motion[0] = -1;
    for (i = 0; i < 6; i++) {
        if ((u32)model->charNo == lbl_1_data_A4[i].charNo) {
            work->motion[0] = CharMotionCreate(model->charNo, lbl_1_data_A4[i].motionNo);
            break;
        }
    }
    if (work->motion[0] == -1) {
        work->motion[0] = CharMotionCreate(model->charNo, lbl_1_data_A0);
    }
    model->motions = work->motion;
    CharMotionDataClose(model->charNo);
    CharMotionSet(model->charNo, *model->motions);
    CharModelAttrReset(model->charNo, 1);
    CharModelAttrReset(model->charNo, 0x40000002);
    CharModelAttrSet(model->charNo, 0x40000001);
    Hu3DMotionAttrSet(*model->motions, 1);
    CharModelVoiceVolSet(model->charNo, 0);
    Hu3DModelPosSetV(model->modelId, &model->pos);
    Hu3DModelRotSetV(model->modelId, &model->rot);
    Hu3DModelCameraSet(model->modelId, 1);
    Hu3DModelLayerSet(model->modelId, 0);

    for (i = 1; i < 3; i++) {
        model = &work->charRec + i;
        model->index = i;
        model->rot = (HuVecF){ 0.0f, 0.0f, 0.0f };
        model->pos = model->rot;
        model->modelId = work->modelIds[(i == 1) ? 8 : 10];
        model->motions = &work->motion[1];
        Hu3DModelAttrSet(model->modelId, 1);
        Hu3DModelAttrSet(model->modelId, 0x40000002);
        Hu3DModelAttrSet(model->modelId, 0x40000001);
        Hu3DModelPosSetV(model->modelId, &model->pos);
        Hu3DModelRotSetV(model->modelId, &model->rot);
        Hu3DModelCameraSet(model->modelId, 2);
        Hu3DModelLayerSet(model->modelId, 1);
    }
}

/* Applies a model's position and rotation to the 3D model. */
void fn_1_2344(EndingModel *model)
{
    Hu3DModelPosSetV(model->modelId, &model->pos);
    Hu3DModelRotSetV(model->modelId, &model->rot);
}

/* Stores the record 0xA6 model id at work->model194, moves it to the origin and resets its attribute 0x40000001. */
void fn_1_2384(EndingWork *work)
{
    HU3D_MODELID modelId;
    s16 *slot;

    slot = &work->model194;
    modelId = work->modelIds[11];
    *slot = modelId;
    Hu3DModelPosSet(modelId, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(modelId, 0x40000001);
}

/* Resets the attribute bits on the model stored at 0x194. */
void fn_1_2404(EndingWork *work)
{
    s16 model = work->model194;

    Hu3DModelAttrReset(model, 1);
    Hu3DModelAttrReset(model, 0x40000002);
}

/* Material and texture setup: places the copy-block model, allocates the 256x256 RGB565 copy
 * buffer and its texture object, and installs the layer hook (fn_1_264C) and material hook
 * (fn_1_26CC). Halts if the buffer allocation fails. */
void fn_1_2454(EndingWork *work)
{
    EndingCopyBlock *blk = &work->copyBlock;

    blk->modelId = work->modelIds[7];
    blk->pos = (HuVecF){ -530.0f, 390.0f, -1100.0f };
    blk->rot = (HuVecF){ 0.0f, -180.0f, 0.0f };
    Hu3DModelPosSetV(blk->modelId, &blk->pos);
    Hu3DModelRotSetV(blk->modelId, &blk->rot);
    Hu3DModelScaleSet(blk->modelId, 1.0f, 1.0f, 1.0f);
    blk->copyX = blk->copyY = 0;
    blk->copyW = blk->copyH = 0x100;
    blk->copyDst = HuMemDirectMallocNum(HEAP_DATA, GXGetTexBufferSize(blk->copyW, blk->copyH, GX_TF_RGB565, 0, 0), HU_MEMNUM_OVL);
    if (blk->copyDst == NULL) {
        for (;;) {
        }
    }
    GXInitTexObj(&blk->texObj, blk->copyDst, blk->copyW, blk->copyH, GX_TF_RGB565, 0, 0, 0);
    GXInitTexObjLOD(&blk->texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Hu3DCameraLayerHookSet(1, 8, fn_1_264C);
    Hu3DModelMatHookSet(blk->modelId, fn_1_26CC);
}

/* Copies the frame buffer region in the copy block (lbl_1_bss_4 + 0x160) into the copy destination,
 * then clears the Z buffer. */
void fn_1_264C(s16 layerNo)
{
    EndingCopyBlock *blk = &lbl_1_bss_4.copyBlock;

    GXSetTexCopySrc(blk->copyX, blk->copyY, blk->copyW, blk->copyH);
    GXSetTexCopyDst(blk->copyW, blk->copyH, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(blk->copyDst, GX_FALSE);
    Hu3DZClear();
}

/* Sets up the material TEV: one texture map (copy block texObj) on texcoord 0, one stage that
 * outputs the constant colour 0x101010 on TEVREG0. */
void fn_1_26CC(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    EndingCopyBlock *blk = &lbl_1_bss_4.copyBlock;
    GXColor color ={ 0x10, 0x10, 0x10, 0x00 };
    GXLoadTexObj(&blk->texObj, GX_TEXMAP0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevColor(GX_TEVREG0, color);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, (GXTevAlphaArg)0xC);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

/* Projects model objPos (plus the offset lbl_1_data_1AC[index]) to screen space and sets the
 * scissor rectangle to a box of size w x h centred on that point. Rounds the screen position to
 * an even pixel. */
void fn_1_2810(EndingCopyBlock *blk, s16 modelId, s16 index)
{
    HuVecF pos;
    HuVecF screen;
    HuVecF offset;
    f32 sx;
    f32 sy;

    offset = lbl_1_data_1AC[index];
    Hu3DModelObjPosGet(modelId, lbl_1_data_23C, &pos);
    PSVECAdd(&pos, &offset, &pos);
    Hu3D3Dto2D(&pos, 1, &screen);
    sx = ((s16)(s32)(640.0f * (screen.x / 576.0f))) & 0xFFFE;
    sy = ((s16)(s32)screen.y) & 0xFFFE;
    blk->copyX = sx - (blk->copyW / 2);
    blk->copyY = sy - (blk->copyH / 2);
    Hu3DCameraScissorSet(1, blk->copyX, blk->copyY, blk->copyW, blk->copyH);
}

/* Sets the window language from GwLanguage and initializes the window system. */
void fn_1_2A00()
{
    HuWinInit(0);
    HuWinMesLanguageSet(GwLanguage);
}

/* Opens the message window for lbl_1_data_24C[index]: speaker, message and sleep time. The first
 * word of the entry is copied to windowMess (not used by the window itself). */
void fn_1_2A34(EndingWork *work, s32 index)
{
    HUWINID winId;

    work->windowId = HuWinExCreate(16.0f, 354.0f, 0x21D, 0x5E, (s16)lbl_1_data_24C[index].word00);
    work->windowSleep = lbl_1_data_24C[index].sleepFrames;
    work->windowMess = lbl_1_data_24C[index].word00;
    winId = work->windowId;
    work->windowActive = 1;
    HuWinExOpen(winId);
    HuWinMesSet(winId, lbl_1_data_24C[index].messNo);
}

/* Window entry sleep: waits the window's sleep time, then closes and kills it. */
void fn_1_2B10(EndingWork *work)
{
    HuPrcSleep(work->windowSleep * 2);
    HuWinExClose(work->windowId);
    HuWinExKill(work->windowId);
    work->windowActive = 0;
}

/* Updates the open window for lbl_1_data_24C[index]: homes it, switches the speaker when the
 * entry word differs from windowMess, then sets the message. */
void fn_1_2B5C(EndingWork *work, s32 index)
{
    HUWINID winId = work->windowId;

    HuWinHomeClear(winId);
    if (lbl_1_data_24C[index].word00 != work->windowMess) {
        HuWinExSpeakerSet(winId, (s16)lbl_1_data_24C[index].word00);
        work->windowMess = lbl_1_data_24C[index].word00;
    }
    HuWinMesSet(winId, lbl_1_data_24C[index].messNo);
}

/* Waits the window's sleep time (no close). */
void fn_1_2C18(EndingWork *work)
{
    s16 winId = work->windowId; /* never used */

    HuPrcSleep(work->windowSleep * 2);
}

/* Creates the message window at the rodata position, sets its attributes, background level and
 * text speed, then starts its tick process (fn_1_2D20) as child 1. */
void fn_1_2C54(EndingWork *work)
{
    HUWINID winId;

    winId = HuWinCreate(16.0f, 380.0f, 0x21D, 0x2A, 0);
    work->msgWinId = winId;
    HuWinAttrSet(winId, 0x810);
    HuWinBGTPLvlSet(winId, 0.0f);
    HuWinMesSpeedSet(winId, 0);
    work->windowActive = 0;
    work->child[1] = HuPrcChildCreate(fn_1_2D20, lbl_1_data_0[1].priority, lbl_1_data_0[1].stackSize, 0,
                                      work->child[0]);
    work->childFlag[1] = -1;
}

/* Message window tick, run until ready is set. While the window is active it nudges its position
 * (the window moves once after a short delay, then after 200 frames back). Holding START breaks the
 * loop; the window is killed, ready is set, child[1] is cleared and the process ends. */
void fn_1_2D20(void)
{
    EndingWork *work = &lbl_1_bss_4;
    s32 phase = 0;
    s32 count = 0;

    while (work->ready == 0) {
        HuPrcVSleep();
        if (work->unk1E4 != 1 && work->ready != 1) {
            if (HuPadBtnDown[0] & PAD_BUTTON_START) {
                break;
            }
        }
        if (work->windowActive == 1) {
            if (phase == 0) {
                if (count == 1) {
                    HuWinPosSet(work->msgWinId, 16.0f, 320.0f);
                    phase = 1;
                    count = 0;
                } else {
                    count++;
                }
            } else {
                count = 0;
            }
        } else if (phase == 1) {
            if (count == 200) {
                HuWinPosSet(work->msgWinId, 16.0f, 380.0f);
                phase = 0;
                count = 0;
            } else {
                count++;
            }
        } else {
            count = 0;
        }
    }
    HuWinKill(work->msgWinId);
    work->ready = 1;
    work->child[1] = NULL;
    HuPrcEnd();
    for (;;) {
        HuPrcVSleep();
    }
}

/* Sets up the particle emitter of a model record: creates the particle model in model->modelId2,
 * stores the record in its hookData, and seeds every particle (offsets, height, life and colour index). */
void fn_1_2E50(EndingWork *work, EndingModel *model)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 riseIdx;
    f32 height;
    s32 i;

    model->unk28 = 1;
    model->modelId2 = Hu3DParticleCreate(work->unk88, 5);
    Hu3DModelAttrReset(model->modelId2, 1);
    Hu3DModelAttrSet(model->modelId2, 2);
    Hu3DModelLayerSet(model->modelId2, 1);
    Hu3DModelCameraSet(model->modelId2, 2);
    Hu3DParticleScaleSet(model->modelId2, 1.0f);
    Hu3DParticleBlendModeSet(model->modelId2, 0);
    Hu3DParticleTPLvlSet(model->modelId2, 1.0f);
    Hu3DParticleHookSet(model->modelId2, fn_1_3160);

    particle = Hu3DData[model->modelId2].hookData;
    particle->work = model;
    particle->pos = model->pos;
    if (model->index == 1) {
        riseIdx = 300;
    } else {
        riseIdx = 150;
    }
    height = riseIdx;
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++, data++) {
        data->time = 0;
        data->vel.x = frandmod(120) - 60;
        data->vel.y = frandmod(60);
        data->vel.z = frandmod(120) - 60;
        data->accel.x = height;
        data->accel.y = i * 5;
        data->accel.z = i;
    }
}

/* Stops a model record's particle emitter: clears its flag, waits until every particle's scale has
 * reached zero, then kills the particle model. */
void fn_1_30AC(EndingModel *model)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;

    model->unk28 = 0;
    particle = Hu3DData[model->modelId2].hookData;
    do {
        HuPrcVSleep();
        data = particle->data;
        i = 0;
        while (i < particle->maxCnt) {
            if (0.0f != data->scale) {
                break;
            }
            i++;
            data++;
        }
    } while (i != particle->maxCnt);
    Hu3DModelKill(model->modelId2);
}

/* Particle hook (Hu3DParticleHookSet in fn_1_2E50): advances every particle of the emitter by one
 * frame. Field use (engine HU3D_PARTICLE_DATA names where the offset matches): time = frame counter,
 * vel = spawn offsets (re-rolled on reset), accel.x = constant height added to pos.y (set in fn_1_2E50),
 * accel.y = life (counts down from 5 * index), accel.z = colour index, scale = size ramp,
 * pos = origin + offsets, color from lbl_1_data_2DC. The flag is EndingModel.unk28 of the record
 * stored in particle->work. modelP and mtx are unused. */
void fn_1_3160(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s32 colorIdx;
    s32 i;
    s32 flag;
    EndingModel *model;

    model = particleP->work;
    flag = model->unk28;
    data = particleP->data;
    for (i = 0; i < particleP->maxCnt; i++, data++) {
        data->accel.y -= 1.0f;
        if (data->accel.y < 0.0f) {
            data->accel.y = 0.0f;
        }
        if (data->time < 0x14 && data->scale < 60.0f) {
            data->scale += 7.0f;
        }
        colorIdx = (s32)data->accel.z;
        data->color.r = lbl_1_data_2DC[(s16)colorIdx][0];
        data->color.g = lbl_1_data_2DC[(s16)colorIdx][1];
        data->color.b = lbl_1_data_2DC[(s16)colorIdx][2];
        data->color.a = 0xFF;
        data->pos = particleP->pos;
        data->pos.x += data->vel.x;
        data->pos.y += data->accel.x + data->vel.y;
        data->pos.z += data->vel.z;
        if (0.0f == data->accel.y) {
            data->time++;
        }
        if (data->time >= 0xF && flag != 0) {
            data->time = 0;
            data->scale = 0.1f;
            data->vel.x = frandmod(120) - 60;
            data->vel.y = frandmod(60);
            data->vel.z = frandmod(120) - 60;
        }
        if (flag == 0) {
            data->scale -= 10.0f;
            if (data->scale < 0.0f) {
                data->scale = 0.0f;
            }
        }
    }
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Sets up the single-particle effect of a model record (the second emitter type): creates the particle
 * model in model->modelId2 with fn_1_35B8 as its hook, and seeds data[0]: white colour, a fall
 * length of 200 (index 1) or 100 (others) in vel.y, and the life constant. */
void fn_1_3430(EndingWork *work, EndingModel *model)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 count;
    f32 fall;

    model->unk28 = 1;
    model->modelId2 = Hu3DParticleCreate(work->unk8C, 1);
    Hu3DModelAttrReset(model->modelId2, 1);
    Hu3DModelAttrSet(model->modelId2, 2);
    Hu3DModelLayerSet(model->modelId2, 1);
    Hu3DModelCameraSet(model->modelId2, 2);
    Hu3DParticleScaleSet(model->modelId2, 1.0f);
    Hu3DParticleBlendModeSet(model->modelId2, 0);
    Hu3DParticleTPLvlSet(model->modelId2, 1.0f);
    Hu3DParticleHookSet(model->modelId2, fn_1_35B8);

    particle = Hu3DData[model->modelId2].hookData;
    particle->work = model;
    particle->pos = model->pos;
    if (model->index == 1) {
        count = 200;
    } else {
        count = 100;
    }
    fall = count;
    data = particle->data;
    data->time = 0;
    data->color.r = data->color.g = data->color.b = 0xFF;
    data->vel.y = fall;
    data->accel.x = data->accel.z = 0.0f;
    data->accel.y = 100.0f;
}

/* Particle hook for one emitter type: moves the first particle by a sine wave over its time
 * (time < 8 ramps the wave in; later it stays at a fixed phase), fades it after time 20 and
 * clears the record's flag once the scale reaches zero. Only data[0] is updated; the modelP and
 * mtx arguments are unused. */
void fn_1_35B8(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    EndingModel *model;
    f32 wave;

    model = particleP->work;
    data = particleP->data;
    if (data->time < 8) {
        wave = 0.3 + sin(M_PI * (40.0f + 10.0f * (data->time + 1)) / 180.0);
        data->scale = 50.0f * wave;
        data->color.a = 0xFF;
        wave = 0.3 + sin(M_PI * (15.0f * (data->time + 1)) / 180.0);
    } else {
        wave = 0.3 + sin(3.0 * M_PI / 4.0);
    }
    data->pos.x = particleP->pos.x + data->accel.x * wave;
    data->pos.y = particleP->pos.y + data->vel.y + data->accel.y * wave;
    data->pos.z = particleP->pos.z + data->accel.z * wave;
    if (data->time > 0x14) {
        data->color.a -= 0x20;
        data->scale -= 8.0f;
        if (data->scale < 0.0f) {
            data->scale = 0.0f;
            model->unk28 = 0;
        }
    }
    data->time++;
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Natural cubic spline setup over n knots t[] with 3D points pts[]. Writes the second derivatives to coef[].
 * No module caller found. */
void fn_1_3810(f32 *t, Vec *pts, Vec *coef, s32 n)
{
    f32 *h = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(f32), HU_MEMNUM_OVL);
    Vec *b = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(Vec), HU_MEMNUM_OVL);
    s32 i;
    f32 q[3];

    coef[0].x = 0.0f;
    coef[0].y = 0.0f;
    coef[0].z = 0.0f;
    coef[n - 1].x = 0.0f;
    coef[n - 1].y = 0.0f;
    coef[n - 1].z = 0.0f;
    for (i = 0; i < n - 1; i++) {
        h[i] = t[i + 1] - t[i];
        b[i + 1].x = (pts[i + 1].x - pts[i].x) / h[i];
        b[i + 1].y = (pts[i + 1].y - pts[i].y) / h[i];
        b[i + 1].z = (pts[i + 1].z - pts[i].z) / h[i];
    }
    coef[1].x = (b[2].x - b[1].x) - h[0] * coef[0].x;
    coef[1].y = (b[2].y - b[1].y) - h[0] * coef[0].y;
    coef[1].z = (b[2].z - b[1].z) - h[0] * coef[0].z;
    b[1].x = 2.0f * (t[2] - t[0]);
    b[1].y = 2.0f * (t[2] - t[0]);
    b[1].z = 2.0f * (t[2] - t[0]);
    for (i = 1; i < n - 2; i++) {
        q[0] = h[i] / b[i].x;
        q[1] = h[i] / b[i].y;
        q[2] = h[i] / b[i].z;
        coef[i + 1].x = (b[i + 2].x - b[i + 1].x) - q[0] * coef[i].x;
        coef[i + 1].y = (b[i + 2].y - b[i + 1].y) - q[1] * coef[i].y;
        coef[i + 1].z = (b[i + 2].z - b[i + 1].z) - q[2] * coef[i].z;
        b[i + 1].x = 2.0f * (t[i + 2] - t[i]) - q[0] * h[i];
        b[i + 1].y = 2.0f * (t[i + 2] - t[i]) - q[1] * h[i];
        b[i + 1].z = 2.0f * (t[i + 2] - t[i]) - q[2] * h[i];
    }
    coef[n - 2].x -= h[n - 2] * coef[n - 1].x;
    coef[n - 2].y -= h[n - 2] * coef[n - 1].y;
    coef[n - 2].z -= h[n - 2] * coef[n - 1].z;
    for (i = n - 2; i > 0; i--) {
        coef[i].x = (coef[i].x - h[i] * coef[i + 1].x) / b[i].x;
        coef[i].y = (coef[i].y - h[i] * coef[i + 1].y) / b[i].y;
        coef[i].z = (coef[i].z - h[i] * coef[i + 1].z) / b[i].z;
    }
    HuMemDirectFree(b);
    HuMemDirectFree(h);
}

/* Evaluates the cubic spline built by fn_1_3810 at x: binary search for the knot interval in t,
 * then the cubic segment through pts with second derivatives in coef. */
Vec fn_1_3E3C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n)
{
    s32 lo = 0;
    s32 hi = n - 1;
    s32 mid;
    f32 h;
    f32 dx;
    Vec out;

    while (lo < hi) {
        mid = (lo + hi) / 2;
        if (t[mid] < x) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo > 0) {
        lo--;
    }
    h = t[lo + 1] - t[lo];
    dx = x - t[lo];
    out.x = pts[lo].x
        + dx
            * (dx * (3.0f * coef[lo].x + dx * (coef[lo + 1].x - coef[lo].x) / h)
                + ((pts[lo + 1].x - pts[lo].x) / h - h * (2.0f * coef[lo].x + coef[lo + 1].x)));
    out.y = pts[lo].y
        + dx
            * (dx * (3.0f * coef[lo].y + dx * (coef[lo + 1].y - coef[lo].y) / h)
                + ((pts[lo + 1].y - pts[lo].y) / h - h * (2.0f * coef[lo].y + coef[lo + 1].y)));
    out.z = pts[lo].z
        + dx
            * (dx * (3.0f * coef[lo].z + dx * (coef[lo + 1].z - coef[lo].z) / h)
                + ((pts[lo + 1].z - pts[lo].z) / h - h * (2.0f * coef[lo].z + coef[lo + 1].z)));
    return out;
}

/* Returns a / b as float (lerp-parameter helper). */
f32 fn_1_4134(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a / b). */
f32 fn_1_418C(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a / b): sine ease over a/b. */
f32 fn_1_423C(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Cosine ease from 0 to 1 over a/b: 1 - 0.5 * (1 + cos(pi * a / b)). */
f32 fn_1_42DC(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp of two vectors by t; returns the result by value. */
Vec fn_1_439C(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* Debug camera driven by pad 0: prints its values on screen and sets the camera view of work with
 * omCameraViewSetMulti. Trigger L (or R with L) picks the mode: rotate, move the centre, or zoom. */
void fn_1_4414(EndingWork *work)
{
    Vec v;

    fontcolor = 3;
    if (HuPadTrigL[0] == 0 && HuPadTrigR[0] == 0) {
        work->cameraView.rot.x -= HuPadSubStkY[0] / 44.0f;
        work->cameraView.rot.y += HuPadSubStkX[0] / 44.0f;
        print8(16, 60, 1.5f, "RotX (L-stk) : %.1f", work->cameraView.rot.x);
        print8(16, 75, 1.5f, "RotY (L-stk) : %.1f", work->cameraView.rot.y);
    } else if (HuPadTrigL[0] != 0) {
        work->cameraView.center.x += HuPadSubStkX[0] / 44.0f;
        work->cameraView.center.z -= HuPadSubStkY[0] / 44.0f;
        if (HuPadBtn[0] & 0x800) {
            work->cameraView.center.y += 1.0f;
        }
        if (HuPadBtn[0] & 0x400) {
            work->cameraView.center.y -= 1.0f;
        }
        print8(16, 60, 1.5f, "PosX (L-trg+L-stkLR) : %.1f", work->cameraView.center.x);
        print8(16, 75, 1.5f, "PosZ (L-trg+L-stkUD) : %.1f", work->cameraView.center.z);
        print8(16, 90, 1.5f, "PosY (L-trg+Y/X-btn) : %.1f", work->cameraView.center.y);
    } else {
        work->cameraView.zoom = work->cameraView.zoom - 10.0 * (HuPadSubStkY[0] / 44.0f);
    }
    omCameraViewSetMulti(2, &work->cameraView);
    print8(16, 105, 1.5f, "Zoom (C-stk) : %.1f", work->cameraView.zoom);
    v.x = work->cameraView.center.x + work->cameraView.zoom * (sin(M_PI * work->cameraView.rot.y / 180.0) * cos(M_PI * work->cameraView.rot.x / 180.0));
    v.y = work->cameraView.center.y + work->cameraView.zoom * -sin(M_PI * work->cameraView.rot.x / 180.0);
    v.z = work->cameraView.center.z + work->cameraView.zoom * (cos(M_PI * work->cameraView.rot.y / 180.0) * cos(M_PI * work->cameraView.rot.x / 180.0));
    fontcolor = 15;
    print8(16, 140, 1.5f, "CamPosX : %.1f", v.x);
    print8(16, 155, 1.5f, "CamPosY : %.1f", v.y);
    print8(16, 170, 1.5f, "CamPosZ : %.1f", v.z);
    v.z -= 100.0f;
}

/* Plays sound effect seId positioned at model modelId: projects the model to screen space, returns
 * -1 when it is off screen, otherwise pans by x (48..80) and sets the volume by y (104..127).
 * Returns the sound handle. */
s32 fn_1_4964(s32 seId, s16 modelId, s16 cam)
{
    HuVecF pos;
    HuVecF screen;
    f32 scale;
    f32 x;
    f32 y;
    s32 sndId;
    s32 panMin;
    s32 volMin;
    s32 pan;
    s32 vol;
    s32 panMax;
    s32 volMax;

    panMin = 0x30;
    panMax = 0x50;
    scale = 576.0f / (panMax - panMin);
    pos = Hu3DData[modelId].pos;
    Hu3D3Dto2D(&pos, cam, &screen);
    if (screen.x < 0.0f || screen.x > 576.0f) {
        return -1;
    }
    if (screen.y < 0.0f || screen.y > 480.0f) {
        return -1;
    }
    x = screen.x;
    pan = panMin + (s32)(x / scale);
    sndId = HuAudFXPlay(seId);
    HuAudFXPanning(sndId, pan);
    volMin = 0x68;
    volMax = 0x7F;
    scale = 480.0f / (volMax - volMin);
    y = screen.y;
    vol = volMin + (s32)(y / scale);
    HuAudFXVolSet(sndId, vol);
    return sndId;
}
