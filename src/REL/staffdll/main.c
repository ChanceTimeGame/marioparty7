#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hsfformat.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/frand.h"
#include "game/wipe.h"
#include "game/memory.h"
#include "game/animdata.h"
#include "humath.h"

/* Staff roll (MP7 staffdll): object setup, staff-character and stage models, scrolling credit
 * text, particle hook, and the sequencer that runs them. MP6 twin: src/REL/staffdll/staff.c
 * (CC0). */

typedef struct StaffWork_s STAFF_WORK;

/* Stage models: one work block at StaffWork+0x1C, size 0x7C. Model IDs are s16 slots. */
typedef struct StaffStage_s {
    /* 0x00 */ STAFF_WORK *work;
    /* 0x04 */ s16 unk04; /* set to 10 by StaffTextUpdate step 51 when 0 */
    /* 0x06 */ u8 unk06[0x02];
    /* 0x08 */ s32 unk08; /* set to 0 by StaffTextUpdate step 51 */
    /* 0x0C */ s32 unk0C; /* cleared by fn_1_31E0 when the character is left of x = 0 */
    /* 0x10 */ s16 step; /* light step 0..6 advanced by StaffMain state 21 */
    /* 0x12 */ s16 unk12; /* -1 after StaffStageCreate */
    /* 0x14 */ s16 modelA[7][2]; /* 0x14 + 4*i + 2*j, created by StaffStageCreate */
    /* 0x30 */ s16 modelI[7][2]; /* StaffStageKill and StaffMain index it [i][j] with j left at 2 by the loop above */
    /* 0x4C */ s16 modelB;
    /* 0x4E */ s16 modelC;
    /* 0x50 */ s16 modelD[2];
    /* 0x54 */ s16 modelE[2];
    /* 0x58 */ s16 modelF;
    /* 0x5A */ s16 modelG;
    /* 0x5C */ HuVecF posF; /* cleared by StaffStageCreate */
    /* 0x68 */ s16 modelH;
    /* 0x6A */ u8 unk6A[0x02];
    /* 0x6C */ HuVecF posH; /* cleared by StaffStageCreate */
    /* 0x78 */ s16 flag78; /* cleared by StaffMain state 0x14 path */
    /* 0x7A */ u8 unk7A[0x02];
} STAFF_STAGE; /* size 0x7C */

/* Staff characters: one block at StaffWork+0x98, size 0x74. */
typedef struct StaffChar_s {
    /* 0x00 */ STAFF_WORK *work; /* parent work; its objMan deletes charObj */
    /* 0x04 */ s16 state; /* StaffCharUpdate step; set to 10 by StaffStageUpdate when the backdrop lands */
    /* 0x06 */ u8 unk06[0x02];
    /* 0x08 */ s32 timer; /* frames in the step */
    /* 0x0C */ u8 unk0C[0x08];
    /* 0x14 */ s16 slot; /* player slot passed to StaffCharCreate, indexes GwPlayerConf */
    /* 0x16 */ u8 unk16[0x02];
    /* 0x18 */ s32 charNo; /* CharModel slot; StaffCharCreate sets 0 (low halfword used) */
    /* 0x1C */ s32 group; /* GwPlayerConf[slot].grp */
    /* 0x20 */ OMOBJ *charObj; /* object created for the character, NULL when none */
    /* 0x24 */ s16 bodyModel; /* Hu3DModel ID from CharModelCreate */
    /* 0x26 */ u8 unk26[0x12];
    /* 0x38 */ f32 height; /* CharModelHeightGet result */
    /* 0x3C */ s16 unk3C; /* set to 0 by StaffCharCreate; 1 or 2 makes fn_1_31E0 spawn particles */
    /* 0x3E */ s16 unk3E; /* set to 0 by StaffCharCreate */
    /* 0x40 */ s32 unk40; /* set to 1 by StaffCharCreate */
    /* 0x44 */ Vec pos; /* object position, from lbl_1_rodata_118 */
    /* 0x50 */ Vec prevPos; /* pos at the end of the last StaffCharUpdate */
    /* 0x5C */ Vec unk5C; /* copied from lbl_1_rodata_124 (role unknown) */
    /* 0x68 */ f32 velY; /* jump speed; StaffStageUpdate waits for it to go below 0 */
    /* 0x6C */ f32 headRot; /* ske_head rotation z at the look-up start */
    /* 0x70 */ s16 modelId; /* Hu3DModel ID killed by StaffCharKill */
    /* 0x72 */ u8 unk72[0x02];
} STAFF_CHAR; /* size 0x74 */

/* Credit text: one block at StaffWork+0x10C, size 0xD0. */
/* Credit message entry, one per credit block in the text buffer, size 0x3C (msgIdx picks it). */
typedef struct StaffTextEntry_s {
    /* 0x00 */ s32 title; /* message for line 0 */
    /* 0x04 */ s32 lines[10]; /* messages for lines 1..10; -1 hides a line */
    /* 0x2C */ s16 count; /* lines in the block; sets the block's baseY */
    /* 0x2E */ u8 unk2E[0x02];
    /* 0x30 */ s32 flag30; /* nonzero: StaffTextUpdate step 31 starts work state 20 */
    /* 0x34 */ s32 flag34; /* nonzero: StaffTextUpdate step 10 jumps to step 40 */
    /* 0x38 */ s32 flag38; /* nonzero: StaffTextUpdate step 10 jumps to step 50 */
} STAFF_TEXT_ENTRY; /* size 0x3C */

typedef struct StaffText_s {
    /* 0x00 */ STAFF_WORK *work; /* parent work */
    /* 0x04 */ s16 unk04; /* StaffTextUpdate step: 0 to 51; fn_1_31E0 sets 10 when it is 0 */
    /* 0x06 */ u8 unk06[0x02];
    /* 0x08 */ s32 unk08; /* frames in the StaffTextUpdate step; cleared with unk04 */
    /* 0x0C */ s16 state; /* line 0 step state: 0 hide, 10 set, 20 rise, 30 hold, 40 fall (fn_1_52F0) */
    /* 0x0E */ u8 unk0E[0x02];
    /* 0x10 */ s32 timer; /* frames in state; cleared on each change, +1 per call */
    /* 0x14 */ s16 state2; /* lines 1..10 step state, same values as state (fn_1_5508) */
    /* 0x16 */ u8 unk16[0x02];
    /* 0x18 */ s32 timer2; /* frames in state2 */
    /* 0x1C */ s16 msgCount; /* number of entries in buffer (StaffTextUpdate) */
    /* 0x1E */ u8 unk1E[0x02];
    /* 0x20 */ STAFF_TEXT_ENTRY *buffer; /* HuMemDirectMallocNum block, freed by StaffTextKill */
    /* 0x24 */ s16 msgIdx; /* message entry in buffer; entries are 0x3C bytes of u32 message numbers */
    /* 0x26 */ u8 unk26[0x02];
    /* 0x28 */ f32 baseY; /* added to the line y positions */
    /* 0x2C */ HUWINID winId[11]; /* message windows, killed by StaffTextKill */
    /* 0x42 */ u8 unk42[0x02];
    /* 0x44 */ Vec line[11]; /* per line position: x is the line's x, y its window y; line 0 is fn_1_52F0 */
    /* 0xC8 */ ANIMDATA *anim; /* backdrop sprite animation */
    /* 0xCC */ HUSPR_GROUPID sprGrpId;
    /* 0xCE */ HUSPRID sprId;
} STAFF_TEXT; /* size 0xD0 */

/* Particle template and per-particle work block, size 0x38. The spawner copies a template into HU3D_PARTICLE.work
 * slot i; StaffParticleHook reads the step values from it. */
typedef struct StaffPtclWork_s {
    /* 0x00 */ u32 flags; /* bit 0 selects the scale path in StaffParticleHook */
    /* 0x04 */ GXColor startColor; /* colour at spawn, copied to the particle colour */
    /* 0x08 */ GXColor endColor; /* colour fade target: the hook steps each channel toward it */
    /* 0x0C */ Vec vel; /* initial velocity, copied to the particle at spawn */
    /* 0x18 */ f32 velScaleX; /* velocity multipliers, applied every frame */
    /* 0x1C */ f32 velScaleY;
    /* 0x20 */ f32 velScaleZ;
    /* 0x24 */ f32 velAddY; /* added to vel.y every frame */
    /* 0x28 */ u8 unk28[0x04];
    /* 0x2C */ f32 scaleStep; /* added to scaleBase every frame */
    /* 0x30 */ f32 alphaStep; /* added to color.a every frame */
    /* 0x34 */ f32 colorStep; /* rate applied to (end - start) for colour R, G and B */
} STAFF_PTCL_WORK; /* size 0x38 */

/* Module work block (lbl_1_bss_0), size 0x1E0. Passed as work to every state function. */
struct StaffWork_s {
    /* 0x00 */ OMOBJMAN *objMan;
    /* 0x04 */ OMOBJ *obj;
    /* 0x08 */ s16 state; /* StaffMain sequencer state (jump table in lbl data 0x78) */
    /* 0x0A */ u8 unk0A[0x02];
    /* 0x0C */ s32 stateFrames; /* frames spent in the current state */
    /* 0x10 */ u8 unk10[0x08];
    /* 0x18 */ HU3D_LIGHTID lightId;
    /* 0x1A */ u8 unk1A[0x02];
    /* 0x1C */ STAFF_STAGE stage;
    /* 0x98 */ STAFF_CHAR chr;
    /* 0x10C */ STAFF_TEXT text;
    /* 0x1DC */ s32 bgmStream; /* HuAudBGMPlay handle, -1 when not playing */
}; /* size 0x1E0 */

/* Compile-time size checks for the layouts above (negative array size fails the build). */
typedef char staffAssertStage[(sizeof(STAFF_STAGE) == 0x7C) ? 1 : -1];
typedef char staffAssertChar[(sizeof(STAFF_CHAR) == 0x74) ? 1 : -1];
typedef char staffAssertText[(sizeof(STAFF_TEXT) == 0xD0) ? 1 : -1];
typedef char staffAssertTextEntry[(sizeof(STAFF_TEXT_ENTRY) == 0x3C) ? 1 : -1];
typedef char staffAssertWork[(sizeof(STAFF_WORK) == 0x1E0) ? 1 : -1];

/* Object callback and entry points. */
void ObjectSetup(void);
void StaffObjProc(OMOBJ *obj);
void StaffInit(STAFF_WORK *work, OMOBJMAN *objMan, OMOBJ *obj);
void StaffFree(STAFF_WORK *work);
s32 StaffMain(STAFF_WORK *work);
f32 StaffAngleLerp(f32 from, f32 to, f32 t);
void StaffStageCreate(STAFF_STAGE *stage, STAFF_WORK *work);
void StaffStageKill(STAFF_STAGE *stage);
f32 fn_1_17A8(f32 start, f32 end, f32 time, f32 duration);
f32 fn_1_187C(f32 start, f32 end, f32 time, f32 duration);
s32 StaffStageUpdate(STAFF_STAGE *stage);
void StaffCharCreate(STAFF_CHAR *chr, s16 slot, STAFF_WORK *work);
void StaffCharKill(STAFF_CHAR *chr);
s32 StaffCharUpdate(STAFF_CHAR *chr);
void fn_1_31E0(STAFF_CHAR *chr);
s32 fn_1_32E8(STAFF_CHAR *chr, Vec *dir, f32 t);
void StaffSlotsReset(void);
void StaffSlotsFree(void);
void fn_1_36A8(s16 cameraMask, Vec *target, s16 flag);
s16 fn_1_3960(s16 cameraMask, f32 x, f32 y, f32 z, f32 scale, STAFF_PTCL_WORK *tmpl);
void fn_1_3C08(void);
void fn_1_3E74(void);
void StaffParticleHook(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void StaffTextCreate(STAFF_TEXT *text, STAFF_WORK *work);
void StaffTextKill(STAFF_TEXT *text);
s32 StaffTextUpdate(STAFF_TEXT *text);
void fn_1_52F0(STAFF_TEXT *text);
void fn_1_5508(STAFF_TEXT *text);

/* Runtime helpers (libgcc style) at 0x585C-0x62A0. */
u32 __cvt_fp2unsigned(f64 value);

void *lbl_1_bss_218; /* 0x218 size 0x4: slot buffer */
s16 lbl_1_bss_1F8[16]; /* 0x1F8 size 0x20: slot table, -1 when free */
f32 lbl_1_bss_1F4;
f32 lbl_1_bss_1F0;
s32 lbl_1_bss_1E8[2];
s16 lbl_1_bss_1E4;
s32 lbl_1_bss_1E0;
STAFF_WORK lbl_1_bss_0; /* 0x0 size 0x1E0: module work */

/* .data, in offset order. The leading objects (up to 0x78) are defined here; the rest are declared
 * below until the functions that own their jump tables are written. */
void *lbl_1_data_0[2] = { &lbl_1_bss_0, NULL }; /* 0x0 size 0x8: work pointer, 0 */
Vec lbl_1_data_8 = { 365.0f, 75.0f, 1625.0f }; /* 0x8 size 0xC: camera eye */
Vec lbl_1_data_14 = { 355.0f, 330.0f, 0.0f }; /* 0x14 size 0xC: camera target */
Vec lbl_1_data_20[4] = { /* 0x20 size 0x30: camera up is the first Vec */
    { 0.0f, 1.0f, 0.0f }, { 365.0f, 10000.0f, 100.0f }, { 365.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
HuVecF lbl_1_data_50 = { 200.0f, 500.0f, 2000.0f }; /* 0x50 size 0xC: light position */
HuVecF lbl_1_data_5C = { 200.0f, -300.0f, 500.0f }; /* 0x5C size 0xC: light position, alternate */
HuVecF lbl_1_data_68 = { -1.0f, -1.0f, -1.0f }; /* 0x68 size 0xC: light direction (normalized) */
GXColor lbl_1_data_74 = { 0xE5, 0xE5, 0xE5, 0xFF }; /* 0x74 size 0x4: light color */

void ObjectSetup(void)
{
    STAFF_WORK *work = &lbl_1_bss_0;
    OMOBJMAN *objMan;
    OMOBJ *obj;

    objMan = omInitObjMan(0x200, 0x2000);
    omGameSysInit(objMan);
    obj = omAddObjEx(objMan, 0x64, 0, 0, -1, StaffObjProc);
    obj->data = work;
    StaffInit(work, objMan, obj);
}

/* Object callback: runs StaffMain each frame; on the final frame frees the work and returns to the
 * overlay that launched the staff roll. */
void StaffObjProc(OMOBJ *obj)
{
    STAFF_WORK *work = obj->data;

    if (StaffMain(work) != 0) {
        StaffFree(work);
        omDelObjEx(HuPrcCurrentGet(), obj);
        omOvlReturnEx(1, 1);
    }
}

/* Staff setup (called from ObjectSetup): clears the work, sets camera 1 (perspective, viewport, scissor, pos),
 * one light from lbl_1_data_50 (direction normalised into lbl_1_data_68), the stage, the character for slot 0,
 * the credit text, a black background, wipe-in, fog off, the slot table, and the particle set. */
void StaffInit(STAFF_WORK *work, OMOBJMAN *objMan, OMOBJ *obj)
{
    HuVecF dir;

    memset(work, 0, sizeof(STAFF_WORK));
    work->objMan = objMan;
    work->obj = obj;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f,
                          0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 0x280, 0x1E0);
    Hu3DCameraPosSetV(1, &lbl_1_data_8, lbl_1_data_20, &lbl_1_data_14);

    dir = (HuVecF) { -lbl_1_data_50.x, -lbl_1_data_50.y, -lbl_1_data_50.z };
    PSVECNormalize(&dir, &lbl_1_data_68);
    work->lightId = Hu3DGLightCreateV(&lbl_1_data_50, &lbl_1_data_68, &lbl_1_data_74);
    Hu3DGLightStaticSet(work->lightId, TRUE);
    Hu3DGLightInfinitytSet(work->lightId);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);

    StaffStageCreate(&work->stage, work);
    StaffCharCreate(&work->chr, 0, work);
    StaffTextCreate(&work->text, work);

    Hu3DBGColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(TRUE);
    Hu3DFogClear();
    StaffSlotsReset();
    fn_1_3E74();

    lbl_1_bss_1E0 = 0;
    lbl_1_bss_1E4 = 0;
    lbl_1_bss_1E8[0] = 0;
    work->bgmStream = -1;
}

/* Frees every module block (slots, credit text, character, stage, light) and clears the work. */
void StaffFree(STAFF_WORK *work)
{
    StaffSlotsFree();
    StaffTextKill(&work->text);
    StaffCharKill(&work->chr);
    StaffStageKill(&work->stage);
    Hu3DGLightKill(work->lightId);
    memset(work, 0, sizeof(STAFF_WORK));
}

/* Per-frame sequencer. States: 0 start BGM, 10 credits (START skips when the ending was seen before),
 * 20..22 wipe out, step the light, wipe in, 30..33 end card, 40..41 fade out and finish. Returns 1 when done. */
s32 StaffMain(STAFF_WORK *work)
{
    STAFF_STAGE *stage = &work->stage;
    s32 i;
    s32 j;
    STAFF_CHAR *chr = &work->chr;
    STAFF_TEXT *text = &work->text;
    HuVecF pos;
    HuVecF dir;

    switch (work->state) {
    case 0:
        if (WipeCheckEnd() == 0) {
            if (work->bgmStream < 0) {
                work->bgmStream = HuAudBGMPlay(8);
            }
            work->state = 10;
            work->stateFrames = 0;
        }
        break;
    case 10:
        if (GwCommon.viewEnding) {
            if ((HuPadBtnDown[0] & PAD_BUTTON_START) && lbl_1_bss_1E0 == 0) {
                WipeCreate(2, 0, 60);
                HuAudFadeOut(1000);
                lbl_1_bss_1E0 = 1;
                lbl_1_bss_1E4 = 0;
            }
            if (lbl_1_bss_1E0 != 0 && ++lbl_1_bss_1E4 >= 60 && WipeCheckEnd() == 0) {
                return 1;
            }
        }
        break;
    case 20:
        WipeColorSet(0, 0, 0);
        WipeCreate(2, 0x81, 30);
        work->state++;
        work->stateFrames = 0;
        break;
    case 21:
        if (WipeCheckEnd() == 0) {
            stage->step++;
            stage->step = (stage->step < 0) ? 6 : (stage->step > 6) ? 0 : stage->step;
            if (stage->step == 3 || stage->step == 5) {
                pos = (HuVecF) { -lbl_1_data_5C.x, -lbl_1_data_5C.y, -lbl_1_data_5C.z };
            } else {
                pos = (HuVecF) { -lbl_1_data_50.x, -lbl_1_data_50.y, -lbl_1_data_50.z };
            }
            PSVECNormalize(&pos, &dir);
            Hu3DGLightPosSetV(work->lightId, &pos, &dir);
            stage->flag78 = 0;
            WipeCreate(1, 0x81, 30);
            work->state++;
            work->stateFrames = 0;
        }
        break;
    case 22:
        if (WipeCheckEnd() == 0) {
            work->state = 10;
            work->stateFrames = 0;
        }
        break;
    case 30:
        if (work->stateFrames > 300) {
            if (work->bgmStream >= 0) {
                HuAudSStreamFadeOut(work->bgmStream, 1000);
                work->bgmStream = -1;
            }
            WipeCreate(2, 0, 60);
            HuAudFadeOut(1000);
            work->state++;
            work->stateFrames = 0;
        }
        break;
    case 31:
        if (WipeCheckEnd() == 0) {
            Hu3DModelAttrSet(stage->modelH, 1);
            Hu3DModelAttrSet(stage->modelG, 1);
            Hu3DModelAttrSet(stage->modelF, 1);
            Hu3DModelAttrSet(stage->modelC, 1);
            Hu3DModelAttrSet(stage->modelB, 1);
            for (i = 0; i < 7; i++) {
                for (j = 0; j < 2; j++) {
                    Hu3DModelAttrSet(stage->modelA[i][j], 1);
                    Hu3DModelAttrSet(stage->modelD[j], 1);
                    Hu3DModelAttrSet(stage->modelE[j], 1);
                }
            }
            for (i = 0; i < 6; i++) {
                Hu3DModelAttrSet(stage->modelI[i][j], 1); /* j is 2 here, as in StaffStageKill */
            }
            Hu3DModelAttrSet(chr->bodyModel, 1);
            HuSprScaleSet(text->sprGrpId, 0, 1.0f, 1.0f);
            WipeCreate(1, 5, 60);
            work->state++;
            work->stateFrames = 0;
        }
        break;
    case 32:
        if (WipeCheckEnd() == 0) {
            work->state++;
            work->stateFrames = 0;
        }
        break;
    case 33:
        if (GwCommon.viewEnding && (HuPadBtnDown[0] & PAD_BUTTON_START)) {
            work->state = 40;
            work->stateFrames = 0;
        } else if (work->stateFrames > 600) {
            work->state = 40;
            work->stateFrames = 0;
        }
        break;
    case 40:
        WipeCreate(2, 0, 60);
        if (work->bgmStream >= 0) {
            HuAudSStreamFadeOut(work->bgmStream, 1000);
            work->bgmStream = -1;
        }
        work->state++;
        work->stateFrames = 0;
        break;
    case 41:
        if (WipeCheckEnd() == 0) {
            GwCommon.viewEnding = TRUE;
            return 1;
        }
        break;
    }
    if (work->state < 31) {
        StaffStageUpdate(&work->stage);
        StaffCharUpdate(&work->chr);
        StaffTextUpdate(&work->text);
    }
    work->stateFrames++;
    lbl_1_bss_1E8[0]++;
    return 0;
}

/* Interpolates from `from` toward `to` by t along the shorter way round a 360-degree circle. */
f32 StaffAngleLerp(f32 from, f32 to, f32 t)
{
    f32 delta;
    f32 diff;
    f32 wrapped;

    delta = (f32)fmod(to - from, 360.0);
    diff = delta;
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    wrapped = (f32)fmod(from + t * diff, 360.0);
    diff = wrapped;
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    return diff;
}

s32 lbl_1_data_120[7] = { /* 0x120 size 0x1C: DATANUM table */
    0x00E70000, 0x00E70001, 0x00E70002, 0x00E70003, 0x00E70004, 0x00E70005, 0x00E70006,
};
s32 lbl_1_data_13C[6] = {
    0x00E70007, 0x00E70008, 0x00E70009, 0x00E7000A, 0x00E7000B, 0x00E7000C,
};

/* Creates the stage models: two copies (one created, one linked) of each lbl_1_data_120 and lbl_1_data_13C
 * model, the two backdrop models B and C (hidden, motion stopped), the D and E pairs, and F, G and H. */
void StaffStageCreate(STAFF_STAGE *stage, STAFF_WORK *work)
{
    STAFF_WORK *parent = work; /* unused, as in StaffTextCreate */
    HU3D_MODELID model;
    s32 i;
    s32 j;

    memset(stage, 0, sizeof(STAFF_STAGE));
    stage->work = work;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            if (j == 0) {
                model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_120[i], 0x10000000, 2));
                stage->modelA[i][j] = model;
            } else {
                model = Hu3DModelLink(stage->modelA[i][0]);
                stage->modelA[i][j] = model;
            }
            Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
            Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(model, 1.0f, 1.0f, 1.0f);
            if (i == 0) {
                Hu3DModelScaleSet(model, 1.00001f, 1.0f, 1.0f);
            }
            Hu3DModelCameraSet(model, 1);
            Hu3DModelLayerSet(model, 0);
            Hu3DMotionSpeedSet(model, 1.0f);
            if (i == 0) {
                Hu3DMotionSpeedSet(model, 0.5f);
            }
            Hu3DModelAttrSet(model, 0x40000001);
            Hu3DModelAttrReset(model, 0x40000002);
            Hu3DModelAttrSet(model, 1);
        }
    }
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 2; j++) {
            if (j == 0) {
                model = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_13C[i], 0x10000000, 2));
                stage->modelI[i][j] = model;
            } else {
                model = Hu3DModelLink(stage->modelI[i][0]);
                stage->modelI[i][j] = model;
            }
            Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
            Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
            Hu3DModelScaleSet(model, 1.0f, 1.0f, 1.0f);
            if (i == 0) {
                Hu3DModelScaleSet(model, 1.00001f, 1.0f, 1.0f);
            }
            Hu3DModelCameraSet(model, 1);
            Hu3DModelLayerSet(model, 0);
            Hu3DMotionSpeedSet(model, 1.0f);
            Hu3DModelAttrSet(model, 0x40000001);
            Hu3DModelAttrReset(model, 0x40000002);
            Hu3DModelAttrSet(model, 1);
        }
    }

    model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE70013, 0x10000000, 2));
    stage->modelB = model;
    Hu3DModelPosSet(model, 365.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelLayerSet(model, 0);
    Hu3DMotionSpeedSet(model, 1.0f);
    Hu3DModelAttrReset(model, 0x40000001);
    Hu3DModelAttrSet(model, 0x40000002);
    Hu3DMotionTimeSet(model, 0.0f);
    Hu3DModelAttrSet(model, 1);

    model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE7000D, 0x10000000, 2));
    stage->modelC = model;
    Hu3DModelPosSet(model, 365.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelLayerSet(model, 0);
    Hu3DMotionSpeedSet(model, 1.0f);
    Hu3DModelAttrReset(model, 0x40000001);
    Hu3DModelAttrSet(model, 0x40000002);
    Hu3DMotionTimeSet(model, 0.0f);
    Hu3DModelAttrSet(model, 1);

    for (i = 0; i < 2; i++) {
        if (i == 0) {
            model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE7000E, 0x10000000, 2));
            stage->modelD[i] = model;
        } else {
            model = Hu3DModelLink(stage->modelD[0]);
            stage->modelD[i] = model;
        }
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(model, 1);
        Hu3DModelLayerSet(model, 0);
        Hu3DMotionSpeedSet(model, 2.0f);
        Hu3DModelAttrSet(model, 0x40000001);
        Hu3DModelAttrReset(model, 0x40000002);
        Hu3DModelAttrSet(model, 1);
    }
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE7000F, 0x10000000, 2));
            stage->modelE[i] = model;
        } else {
            model = Hu3DModelLink(stage->modelE[0]);
            stage->modelE[i] = model;
        }
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(model, 1);
        Hu3DModelLayerSet(model, 0);
        Hu3DMotionSpeedSet(model, 1.0f);
        Hu3DModelAttrSet(model, 0x40000001);
        Hu3DModelAttrReset(model, 0x40000002);
        Hu3DModelAttrSet(model, 1);
    }

    model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE70010, 0x10000000, 2));
    stage->modelF = model;
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(model, 0.0f, 180.0f, 0.0f);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelLayerSet(model, 0);
    Hu3DMotionSpeedSet(model, 0.2f);
    Hu3DModelAttrSet(model, 0x40000001);
    Hu3DModelAttrReset(model, 0x40000002);
    Hu3DModelAttrSet(model, 1);
    stage->posF = (HuVecF) { 0.0f, 0.0f, 0.0f };

    model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE70015, 0x10000000, 2));
    stage->modelG = model;
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(model, 0.0f, 180.0f, 0.0f);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelLayerSet(model, 0);
    Hu3DMotionSpeedSet(model, 0.0f);
    Hu3DModelAttrReset(model, 0x40000001);
    Hu3DModelAttrReset(model, 0x40000002);
    Hu3DModelAttrSet(model, 1);

    model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE70011, 0x10000000, 2));
    stage->modelH = model;
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelLayerSet(model, 0);
    Hu3DMotionSpeedSet(model, 0.0f);
    Hu3DModelAttrReset(model, 0x40000001);
    Hu3DModelAttrReset(model, 0x40000002);
    Hu3DModelAttrSet(model, 1);
    stage->posH = (HuVecF) { 0.0f, 0.0f, 0.0f };

    stage->flag78 = 0;
    stage->step = 0;
    stage->unk12 = -1;
}

/* Kills the stage's models and clears the stage block. */
void StaffStageKill(STAFF_STAGE *stage)
{
    s32 i;
    s32 j;

    Hu3DModelKill(stage->modelH);
    Hu3DModelKill(stage->modelG);
    Hu3DModelKill(stage->modelF);
    Hu3DModelKill(stage->modelC);
    Hu3DModelKill(stage->modelB);
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            Hu3DModelKill(stage->modelA[i][j]);
            Hu3DModelKill(stage->modelD[j]);
            Hu3DModelKill(stage->modelE[j]);
        }
    }
    for (i = 0; i < 6; i++) {
        Hu3DModelKill(stage->modelI[i][j]); /* j is 2 here: the original reads one row on */
    }
    memset(stage, 0, sizeof(STAFF_STAGE));
}

/* Sine bump from start to end and back over duration (sin(pi * time / duration)); start outside (0, duration). */
f32 fn_1_17A8(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f || time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* Quarter sine ease from start to end over duration; start at or before 0, end from duration on. */
f32 fn_1_187C(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* Per-frame stage step. On a step change it hides every stage model and sets the scroll frame for the new
 * step. Scrolls the step's model pairs, then runs the backdrop sequence (stage->unk04: drop-in of model F,
 * bounce, fade) and the model H slide (flag78). */
s32 StaffStageUpdate(STAFF_STAGE *stage)
{
    STAFF_WORK *work = stage->work;
    s32 i;
    HU3D_MODELID model;
    STAFF_CHAR *chr = &work->chr;
    s32 j;
    f32 x;
    f32 t;
    HuVecF scale;

    if (stage->step != stage->unk12) {
        for (i = 0; i < 7; i++) {
            for (j = 0; j < 2; j++) {
                Hu3DModelAttrSet(stage->modelA[i][j], 1);
                Hu3DModelAttrSet(stage->modelD[j], 1);
                Hu3DModelAttrSet(stage->modelE[j], 1);
                Hu3DModelAttrSet(stage->modelC, 1);
                Hu3DModelAttrSet(stage->modelB, 1);
                Hu3DModelAttrSet(stage->modelF, 1);
                Hu3DModelAttrSet(stage->modelG, 1);
                Hu3DModelAttrSet(stage->modelH, 1);
                if (i < 6) {
                    Hu3DModelAttrSet(stage->modelI[i][j], 1);
                }
            }
        }
        switch (stage->step) {
        case 0:
            stage->unk0C = 0;
            break;
        case 1:
            stage->unk0C = 120;
            break;
        case 2:
            stage->unk0C = 0;
            break;
        case 3:
            stage->unk0C = 180;
            break;
        case 4:
            stage->unk0C = 0;
            break;
        case 5:
            stage->unk0C = 0;
            break;
        case 6:
            stage->unk0C = 750;
            break;
        }
        stage->flag78 = 0;
    }
    t = (f32)(stage->unk0C % 1200) / 1200.0f;
    for (i = 0; i < 2; i++) {
        model = stage->modelA[stage->step][i];
        x = 5000.0f * i - 2500.0f;
        x += 2500.0f + -5000.0f * t;
        Hu3DModelPosSet(model, x, 0.0f, 0.0f);
        Hu3DModelAttrReset(model, 1);
        if (stage->step < 6) {
            model = stage->modelI[stage->step][i];
            Hu3DModelPosSet(model, x, 0.0f, 0.0f);
            Hu3DModelAttrReset(model, 1);
        }
        if (stage->step == 1) {
            if (i == 1) {
                model = stage->modelB;
                if (stage->unk0C < 1200) {
                    Hu3DModelPosSet(model, x, 0.0f, 0.0f);
                    Hu3DModelAttrReset(model, 1);
                } else {
                    Hu3DModelAttrSet(model, 1);
                }
            }
        } else if (stage->step == 4) {
            model = stage->modelD[i];
            Hu3DModelPosSet(model, x, 0.0f, 0.0f);
            Hu3DModelAttrReset(model, 1);
        } else if (stage->step == 5) {
            model = stage->modelE[i];
            Hu3DModelPosSet(model, x, 0.0f, 0.0f);
            Hu3DModelAttrReset(model, 1);
        }
    }
    switch (stage->unk04) {
    case 0:
        stage->unk0C++;
        break;
    case 1:
        stage->posF = (HuVecF) { 1615.0f, 325.0f, 0.0f };
        Hu3DModelTPLvlSet(stage->modelF, 1.0f);
        Hu3DModelAttrReset(stage->modelF, 1);
        stage->unk04++;
        stage->unk08 = 0;
    case 2:
        if (stage->posF.x > 365.0f) {
            stage->unk0C++;
            stage->posF.x -= 4.167f;
            break;
        }
        if (chr->state == 0) {
            chr->state = 10;
        }
        stage->posF.x = 365.0f;
        stage->unk04++;
        stage->unk08 = 0;
        break;
    case 3:
        if (chr->state >= 10 && chr->velY < 0.0f) {
            lbl_1_bss_1F4 = 0.0f;
            lbl_1_bss_1F0 = 15.0f;
            HuAudFXPlay(27);
            Hu3DMotionSpeedSet(stage->modelF, 0.0f);
            Hu3DModelAttrReset(stage->modelG, 1);
            Hu3DMotionSpeedSet(stage->modelG, 1.0f);
            stage->unk04++;
            stage->unk08 = 0;
        }
        break;
    case 4:
        t = fn_1_17A8(0.0f, 1.0f, lbl_1_bss_1F4, lbl_1_bss_1F0);
        stage->posF.y = 325.0f + 50.0f * t;
        scale.x = 1.0f + t;
        scale.y = 1.0f - 0.5f * t;
        scale.z = 1.0f + t;
        Hu3DModelScaleSetV(stage->modelF, &scale);
        if ((lbl_1_bss_1F4 += 1.0f) > lbl_1_bss_1F0) {
            lbl_1_bss_1F4 = 0.0f;
            lbl_1_bss_1F0 = 10.0f;
            stage->unk04++;
            stage->unk08 = 0;
        }
        break;
    case 5:
        Hu3DModelTPLvlSet(stage->modelF, fn_1_187C(1.0f, 0.0f, lbl_1_bss_1F4, lbl_1_bss_1F0));
        if ((lbl_1_bss_1F4 += 1.0f) > lbl_1_bss_1F0) {
            Hu3DModelAttrSet(stage->modelF, 1);
        }
        break;
    case 14:
        break;
    }
    switch (stage->flag78) {
    case 0:
        Hu3DModelAttrSet(stage->modelH, 1);
        break;
    case 10:
        stage->posH = (HuVecF) { 365.0f, 0.0f, 0.0f };
        Hu3DMotionSpeedSet(stage->modelH, 1.0f);
        Hu3DModelAttrReset(stage->modelH, 1);
        stage->flag78++;
        break;
    case 11:
        stage->posH.x -= 2.0f;
        break;
    }
    Hu3DModelPosSetV(stage->modelH, &stage->posH);
    Hu3DModelPosSet(stage->modelF, stage->posF.x, stage->posF.y, stage->posF.z);
    Hu3DModelPosSet(stage->modelG, stage->posF.x, stage->posF.y, stage->posF.z);
    stage->unk12 = stage->step;
    stage->unk08++;
    return 0;
}

s32 lbl_1_data_1B0[8] = { /* 0x1B0 size 0x20: character motion ids */
    0x00B00000, 0x00B00001, 0x00B00002, 0x00B00003, 0x00B00004, 0x00B00006, 0x00AA0031, 0x00E70016,
};
char lbl_1_data_1D0[12] = "ske_head";

/* Creates the slot's staff character: clears the block, makes its object (motions in mtnId, body model in
 * mdlId[0]), sets up the body model, then creates the scene model at chr->modelId. */
void StaffCharCreate(STAFF_CHAR *chr, s16 slot, STAFF_WORK *work)
{
    STAFF_WORK *parent = work;
    OMOBJ *obj = NULL;
    HU3D_MODELID model;
    u16 i;

    memset(chr, 0, sizeof(STAFF_CHAR));
    chr->work = work;
    chr->slot = slot;
    chr->group = GwPlayerConf[chr->slot].grp;
    chr->charNo = 0;
    obj = omAddObjEx(parent->objMan, 100, 1, 8, -1, NULL);
    chr->charObj = obj;
    chr->height = CharModelHeightGet(chr->charNo);
    model = CharModelCreate(chr->charNo, 2);
    chr->bodyModel = model;
    obj->mdlId[0] = model;
    CharModelStepSet(chr->charNo, 0);
    CharEffectLayerSet(5);
    for (i = 0; i < 8; i++) {
        obj->mtnId[i] = CharMotionCreate(chr->charNo, lbl_1_data_1B0[i]);
        CharMotionSet(chr->charNo, obj->mtnId[i]);
    }
    CharMotionVoiceOnSet(chr->charNo, lbl_1_data_1B0[1], FALSE);
    CharMotionVoiceOnSet(chr->charNo, lbl_1_data_1B0[2], FALSE);
    Hu3DModelAttrSet(model, 1);
    Hu3DModelAttrSet(model, 0x40000001);
    Hu3DModelLayerSet(model, 3);
    Hu3DMotionSet(model, obj->mtnId[0]);
    Hu3DModelCameraSet(model, 1);
    Hu3DMotionShiftSet(model, chr->charObj->mtnId[0], 0.0f, 4.0f, 0);
    chr->unk3E = chr->unk3C = 0;
    chr->unk40 = 1;
    chr->pos = (Vec) { -300.0f, 0.0f, 0.0f };
    chr->unk5C = (Vec) { 0.0f, 90.0f, 0.0f };
    omSetTra(obj, chr->pos.x, chr->pos.y, chr->pos.z);
    omSetRot(obj, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(model, 1);
    model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE70012, 0x10000000, 2));
    chr->modelId = model;
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(model, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(model, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelLayerSet(model, 0);
    Hu3DMotionSpeedSet(model, 0.0f);
    Hu3DModelAttrReset(model, 0x40000001);
    Hu3DModelAttrReset(model, 0x40000002);
    Hu3DModelAttrReset(model, 1);
    Hu3DModelTPLvlSet(model, 0.4f);
}

/* Kills the character's model and its object (when present), then clears the block. */
void StaffCharKill(STAFF_CHAR *chr)
{
    STAFF_WORK *work = chr->work;

    Hu3DModelKill(chr->modelId);
    if (chr->charObj) {
        CharModelKill(chr->charNo);
        omDelObjEx(work->objMan, chr->charObj);
        chr->charObj = NULL;
    }
    memset(chr, 0, sizeof(STAFF_CHAR));
}

/* Per-frame character step (chr->state): walk in, look up, jump, walk on, turn to the camera, final pose,
 * then ask StaffMain for the end card (state 40). Applies motion changes, the object transform and the
 * shadow model position. Returns 0. */
s32 StaffCharUpdate(STAFF_CHAR *chr)
{
    STAFF_WORK *work = chr->work;
    STAFF_STAGE *stage = &work->stage;
    s32 ret = 0;
    HSF_OBJECT *obj;
    f32 t;
    f32 shift;
    HuVecF dir;

    switch (chr->state) {
    case 0:
        fn_1_31E0(chr);
        break;
    case 10:
        chr->velY = 0.0f;
        chr->unk3E = 1;
        chr->unk40 = 1;
        if (chr->pos.x < 115.0f) {
            chr->pos.x += 5.0f;
        } else {
            chr->pos.x = 115.0f;
            chr->unk3E = 0;
            chr->unk40 = 0;
            chr->state++;
            chr->timer = 0;
        }
        {
            s32 motTime = (s32)Hu3DMotionTimeGet(chr->bodyModel);

            if (((s16)motTime & 0xF) == 0) {
                fn_1_36A8(1, &chr->pos, 1);
            }
        }
        break;
    case 11:
        if (chr->timer > 15) {
            void *constData;

            obj = Hu3DModelObjPtrGet(chr->bodyModel, lbl_1_data_1D0);
            if (!obj->constData) {
                constData = ObjConstantMake(obj, Hu3DData[chr->bodyModel].mallocNo);
            } else {
                constData = obj->constData;
            }
            chr->headRot = obj->mesh.curr.rot.z;
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 12:
        t = (f32)chr->timer / 20.0f;
        t = (t > 1.0f) ? 1.0f : (t < 0.0f) ? 0.0f : t;
        t = sin(M_PI * (90.0f * t) / 180.0);
        Hu3DMotionForceSet(chr->bodyModel, lbl_1_data_1D0, 0x200, chr->headRot - 30.0f * t);
        if (chr->timer >= 20) {
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 13:
        if (chr->timer >= 90) {
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 14:
        t = (f32)chr->timer / 20.0f;
        t = (t > 1.0f) ? 1.0f : (t < 0.0f) ? 0.0f : t;
        t = sin(M_PI * (90.0f * t) / 180.0);
        Hu3DMotionForceSet(chr->bodyModel, lbl_1_data_1D0, 0x200, chr->headRot - 30.0f * (1.0f - t));
        if (chr->timer > 5) {
            chr->velY = 0.0f;
            chr->unk3E = 2;
            chr->unk40 = 1;
            if (chr->pos.x < 315.0f) {
                chr->pos.x += 8.0f;
            } else {
                chr->pos.x = 315.0f;
                Hu3DMotionNoMotReset(chr->bodyModel, lbl_1_data_1D0, 0x200);
                chr->state++;
                chr->timer = 0;
            }
            {
                s32 motTime = (s32)Hu3DMotionTimeGet(chr->bodyModel);

                if (((s16)motTime & 0xF) == 0) {
                    fn_1_36A8(1, &chr->pos, 1);
                }
            }
        }
        break;
    case 15:
        chr->velY = sqrtf(375.0f);
        chr->unk3E = 3;
        chr->unk40 = 0;
        chr->state++;
        chr->timer = 0;
        break;
    case 16:
        chr->velY -= 1.5f;
        chr->pos.y += chr->velY;
        chr->pos.x += 5.0f;
        if (chr->velY < 0.0f && chr->pos.y <= 0.0f) {
            chr->pos.y = 0.0f;
            chr->velY = 0.0f;
            chr->unk3E = 4;
            chr->unk40 = 0;
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 17:
        if (chr->timer > 10) {
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 18:
        chr->unk3E = 1;
        chr->unk40 = 1;
        if (chr->pos.x < 665.0f) {
            chr->pos.x += 5.0f;
        } else {
            chr->pos.x = 665.0f;
            chr->state++;
            chr->timer = 0;
        }
        {
            s32 motTime = (s32)Hu3DMotionTimeGet(chr->bodyModel);

            if (((s16)motTime & 0xF) == 0) {
                fn_1_36A8(1, &chr->pos, 1);
            }
        }
        break;
    case 19:
        dir = (HuVecF) { 0.0f, 0.0f, 1.0f };
        if (fn_1_32E8(chr, &dir, 0.9f) != 0) {
            chr->unk3E = 5;
            chr->unk40 = 0;
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 20:
        if (chr->timer >= 150) {
            chr->unk3E = chr->unk3C = 7;
            chr->unk40 = 1;
            Hu3DModelAttrSet(chr->bodyModel, 0x40000001);
            Hu3DMotionSet(chr->bodyModel, chr->charObj->mtnId[chr->unk3C]);
            chr->state++;
            chr->timer = 0;
        }
        break;
    case 21:
        chr->state = 40;
        chr->timer = 0;
        break;
    case 40:
        if (work->state < 30) {
            work->state = 30;
            work->stateFrames = 0;
        }
        break;
    }
    if (chr->unk3C != chr->unk3E && Hu3DMotionShiftIDGet(chr->bodyModel) < 0) {
        shift = 4.0f;
        chr->unk3C = chr->unk3E;
        Hu3DModelAttrReset(chr->bodyModel, 0x40000001);
        Hu3DMotionShiftSet(chr->bodyModel, chr->charObj->mtnId[chr->unk3C], 0.0f, shift,
                           chr->unk40 ? 0x40000001 : 0);
        if (chr->unk3C == 1 || chr->unk3C == 2) {
            CharModelVoiceFlagSet(chr->charNo, FALSE);
        } else {
            CharModelVoiceFlagSet(chr->charNo, TRUE);
        }
    }
    omSetTra(chr->charObj, chr->pos.x, chr->pos.y, chr->pos.z);
    omSetRot(chr->charObj, chr->unk5C.x, chr->unk5C.y, chr->unk5C.z);
    Hu3DModelPosSet(chr->modelId, chr->pos.x, 0.1f, chr->pos.z);
    chr->prevPos = chr->pos;
    chr->timer++;
    return ret;
}

STAFF_PTCL_WORK lbl_1_data_280 = /* 0x280 size 0x38: unreferenced spawn template */
    { 0x00000000, 0xE0, 0xE0, 0xE0, 0x7F, 0x00, 0x00, 0x00, 0x7F, { 0.0f, 2.0f, 1.0f }, 0.95f, 0.99f, 0.95f, 0.0f, { 0, 0, 0, 0 }, 1.0f, -4.0f, 0.0f };
STAFF_PTCL_WORK lbl_1_data_2B8 = /* 0x2B8 size 0x38: spawn template, vel set by fn_1_36A8 */
    { 0x00000000, 0x80, 0x80, 0x80, 0x7F, 0x40, 0x20, 0x00, 0x7F, { 0.0f, 2.0f, 1.0f }, 0.95f, 0.95f, 0.95f, 0.0f, { 0, 0, 0, 0 }, 1.0f, -5.0f, 0.02f };
typedef struct StaffCredit_s {
    /* 0x0 */ s16 type; /* 0 title, 1 line, 2 blank line, 3 title again, 4 flag30, 5 flag34, 6 flag38, -1 end */
    /* 0x4 */ s32 mes;
} STAFF_CREDIT; /* size 0x8 */

STAFF_CREDIT lbl_1_data_2F0[186] = { /* 0x2F0 size 0x5D0: credit script */
    { 0, 0x5008C }, { 1, 0x50000 }, { 0, 0x5008D }, { 1, 0x50001 }, { 0, 0x5008E }, { 1, 0x50002 },
    { 1, 0x50003 }, { 1, 0x50004 }, { 1, 0x50005 }, { 1, 0x50006 }, { 1, 0x50007 }, { 3, -1 },
    { 1, 0x50008 }, { 1, 0x50009 }, { 1, 0x5000A }, { 1, 0x5000B }, { 1, 0x5000C }, { 1, 0x5000D },
    { 0, 0x5008F }, { 4, -1 }, { 1, 0x5000E }, { 0, 0x50090 }, { 1, 0x5000F }, { 1, 0x50010 },
    { 1, 0x50011 }, { 1, 0x50012 }, { 1, 0x50013 }, { 1, 0x50014 }, { 1, 0x50015 }, { 1, 0x50016 },
    { 1, 0x50017 }, { 3, -1 }, { 1, 0x50018 }, { 1, 0x50019 }, { 1, 0x5001A }, { 1, 0x5001B },
    { 1, 0x5001C }, { 1, 0x5001D }, { 1, 0x5001E }, { 1, 0x5001F }, { 1, 0x50020 }, { 3, -1 },
    { 1, 0x50021 }, { 1, 0x50022 }, { 1, 0x50023 }, { 1, 0x50024 }, { 1, 0x50025 }, { 1, 0x50026 },
    { 1, 0x50027 }, { 1, 0x50028 }, { 0, 0x50091 }, { 4, -1 }, { 1, 0x50029 }, { 0, 0x50092 },
    { 1, 0x5002A }, { 1, 0x5002B }, { 1, 0x5002C }, { 1, 0x5002D }, { 1, 0x5002E }, { 1, 0x5002F },
    { 1, 0x50030 }, { 1, 0x50031 }, { 3, -1 }, { 1, 0x50032 }, { 1, 0x50033 }, { 1, 0x50034 },
    { 1, 0x50035 }, { 1, 0x50036 }, { 1, 0x50037 }, { 1, 0x50038 }, { 3, -1 }, { 1, 0x50039 },
    { 1, 0x5003A }, { 1, 0x5003B }, { 1, 0x5003C }, { 1, 0x5003D }, { 1, 0x5003E }, { 1, 0x5003F },
    { 3, -1 }, { 1, 0x50040 }, { 1, 0x50041 }, { 1, 0x50042 }, { 1, 0x50043 }, { 1, 0x50044 },
    { 1, 0x50045 }, { 1, 0x50046 }, { 3, -1 }, { 1, 0x50047 }, { 1, 0x50048 }, { 1, 0x50049 },
    { 1, 0x5004A }, { 1, 0x5004B }, { 1, 0x5004C }, { 1, 0x5004D }, { 1, 0x5004E }, { 0, 0x50093 },
    { 4, -1 }, { 1, 0x5004F }, { 1, 0x50050 }, { 0, 0x50094 }, { 1, 0x50051 }, { 0, 0x50095 },
    { 1, 0x50052 }, { 0, 0x50096 }, { 1, 0x50053 }, { 0, 0x50097 }, { 1, 0x50054 }, { 1, 0x50055 },
    { 0, 0x50098 }, { 1, 0x50056 }, { 0, 0x50099 }, { 4, -1 }, { 1, 0x50057 }, { 1, 0x50058 },
    { 1, 0x50059 }, { 1, 0x5005A }, { 1, 0x5005B }, { 0, 0x5009A }, { 1, 0x5005C }, { 1, 0x5005D },
    { 0, 0x5009B }, { 1, 0x5005E }, { 1, 0x5005F }, { 1, 0x50060 }, { 1, 0x50061 }, { 1, 0x50062 },
    { 1, 0x50063 }, { 1, 0x50064 }, { 0, 0x5009C }, { 1, 0x50065 }, { 0, 0x5009D }, { 1, 0x50066 },
    { 0, 0x500A5 }, { 4, -1 }, { 1, 0x50078 }, { 1, 0x50079 }, { 0, 0x500A6 }, { 1, 0x5007A },
    { 1, 0x5007B }, { 1, 0x5007C }, { 1, 0x5007D }, { 0, 0x500A7 }, { 1, 0x5007E }, { 1, 0x5007F },
    { 1, 0x50080 }, { 1, 0x50081 }, { 1, 0x50082 }, { 1, 0x50083 }, { 3, -1 }, { 1, 0x50084 },
    { 1, 0x50085 }, { 1, 0x50086 }, { 1, 0x50087 }, { 1, 0x50088 }, { 1, 0x50089 }, { 0, 0x500A8 },
    { 1, 0x5008A }, { 1, 0x5008B }, { 1, 0x50067 }, { 1, 0x50068 }, { 1, 0x50069 }, { 3, -1 },
    { 1, 0x5006A }, { 1, 0x5006B }, { 1, 0x5006C }, { 1, 0x5006D }, { 1, 0x5006E }, { 0, 0x5009F },
    { 4, -1 }, { 1, 0x5006F }, { 0, 0x500A0 }, { 1, 0x50070 }, { 1, 0x50071 }, { 0, 0x500A1 },
    { 1, 0x50072 }, { 0, 0x500A2 }, { 1, 0x50073 }, { 1, 0x50074 }, { 0, 0x500A3 }, { 1, 0x50075 },
    { 0, 0x500A4 }, { 1, 0x50076 }, { 1, 0x50077 }, { 5, -1 }, { 6, -1 }, { -1, -1 },
};

/* Per-frame character step: keeps unk3E and unk40 set. A character left of x = 0 has its stage flag cleared
 * and moves toward 0; otherwise the text timer is reset and x is held at 0. Modes 1 and 2 spawn a particle
 * from the body model every 16 motion frames. */
void fn_1_31E0(STAFF_CHAR *chr)
{
    STAFF_WORK *work;
    STAFF_STAGE *stage;
    STAFF_TEXT *text;
    s16 flag;
    s32 motTime;

    work = chr->work;
    stage = &work->stage;
    text = &work->text;
    chr->unk3E = 1;
    chr->unk40 = 1;
    flag = 0;
    if (chr->pos.x < 0.0f) {
        flag = 1;
        chr->pos.x += 5.0f;
        stage->unk0C = 0;
    } else {
        if (text->unk04 == 0) {
            text->unk04 = 10;
            text->unk08 = 0;
        }
        chr->pos.x = 0.0f;
    }
    if (chr->unk3C == 1 || chr->unk3C == 2) {
        motTime = (s32)Hu3DMotionTimeGet(chr->bodyModel);
        if (((s16)motTime & 0xF) == 0) {
            fn_1_36A8(1, &chr->pos, flag);
        }
    }
}

#pragma dont_inline on
/* Turns the character's facing (unk5C.y) toward dir in the XZ plane, by t per frame when it is more
 * than 3 degrees off. Sets unk3E/unk40 as the turn flags. Returns 1 once it faces dir. */
s32 fn_1_32E8(STAFF_CHAR *chr, Vec *dir, f32 t)
{
    s32 done = 0;
    Vec facing;
    Vec d;
    f32 dot;
    f32 ang;
    f32 angDeg;
    f32 heading;

    facing.x = sin(M_PI * chr->unk5C.y / 180.0);
    facing.y = 0.0f;
    facing.z = cos(M_PI * chr->unk5C.y / 180.0);
    d.x = dir->x;
    d.y = 0.0f;
    d.z = dir->z;
    if (d.x || d.z) {
        PSVECNormalize(&d, &d);
    } else {
        d.z = 1.0f;
    }
    dot = PSVECDotProduct(&facing, &d);
    ang = acos(dot);
    angDeg = 180.0 * (ang / M_PI);
    heading = 180.0 * (atan2(d.x, d.z) / M_PI);
    heading = (heading > 180.0f) ? (heading - 360.0f) : ((heading <= -180.0f) ? (360.0f + heading) : heading);
    if (((angDeg >= 0.0f) ? angDeg : -angDeg) > 3.0f) {
        chr->unk3E = 1;
        chr->unk40 = 1;
        chr->unk5C.y = StaffAngleLerp(heading, chr->unk5C.y, t);
    } else {
        chr->unk3E = 0;
        chr->unk40 = 1;
        done = 1;
    }
    return done;
}
#pragma dont_inline reset

/* Resets the 16 slot entries to -1 and drops the slot buffer pointer. */
void StaffSlotsReset(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_1F8[i] = -1;
    }
    lbl_1_bss_218 = NULL;
}

/* Frees the slot buffer (if any), then sets all 16 slots to -1 and clears the buffer pointer. */
void StaffSlotsFree(void)
{
    s32 i;

    if (lbl_1_bss_218) {
        HuMemDirectFree(lbl_1_bss_218);
        lbl_1_bss_218 = NULL;
    }
    for (i = 0; i < 16; i++) {
        lbl_1_bss_1F8[i] = -1;
    }
    lbl_1_bss_218 = NULL;
}

/* Spawns one particle at target (x and z jittered, y exact) with a random scale, from the template
 * lbl_1_data_2B8. flag picks the x velocity; the random values come from frand. */
void fn_1_36A8(s16 cameraMask, Vec *target, s16 flag)
{
    Vec pos;

    lbl_1_data_2B8.vel.x = (flag != 0) ? -1.0f : -6.0f;
    lbl_1_data_2B8.vel.y = 1.0 + 0.1 * (10.0f * ((frand() % 0xFFFF) / 65535.0f));
    lbl_1_data_2B8.vel.z = 0.0f;
    pos.x = target->x + 50.0f * ((frand() % 0xFFFF) / 65535.0f) - 25.0f;
    pos.y = target->y;
    pos.z = target->z + 50.0f * ((frand() % 0xFFFF) / 65535.0f) - 25.0f;
    fn_1_3960(cameraMask, pos.x, pos.y, pos.z, 20.0f + 10.0f * ((frand() % 0xFFFF) / 65535.0f), &lbl_1_data_2B8);
}

/* Spawns one particle from tmpl into each camera in cameraMask that has a particle model (created first by
 * fn_1_3C08): takes the first free slot from emitCnt, or from 0. Returns the slot of the last spawn, or -1 when
 * a camera has no model slot yet. */
s16 fn_1_3960(s16 cameraMask, f32 x, f32 y, f32 z, f32 scale, STAFF_PTCL_WORK *tmpl)
{
    s16 cam, bit;
    s16 id;

    fn_1_3C08();
    id = -1;
    for (cam = 0, bit = (1 << 0); cam < 16; cam++, bit <<= 1) {
        HU3D_PARTICLE_DATA *p;
        HU3D_PARTICLE *particle;
        s16 i;
        HU3D_MODEL *modelP;
        STAFF_PTCL_WORK *work;
        s16 model;

        if (!(bit & cameraMask)) {
            continue;
        }
        if (-1.0f == Hu3DCamera[cam].fov) {
            continue;
        }
        model = lbl_1_bss_1F8[cam];
        if (model == -1) {
            return -1;
        }
        modelP = &Hu3DData[model];
        particle = modelP->hookData;
        work = particle->work;
        for (p = &particle->data[particle->emitCnt], i = particle->emitCnt; i < particle->maxCnt; i++, p++) {
            if (!p->scale) {
                break;
            }
        }
        if (i >= particle->maxCnt) {
            for (p = &particle->data[0], i = 0; i < particle->maxCnt; i++, p++) {
                if (!p->scale) {
                    break;
                }
            }
        }
        if (i != particle->maxCnt) {
            work[i] = *tmpl;
            p->cameraBit = cameraMask;
            p->pos.x = x;
            p->pos.y = y;
            p->pos.z = z;
            p->vel = tmpl->vel;
            p->color = tmpl->startColor;
            p->scaleBase = scale;
            p->scale = scale;
            p->time = 0;
            p->parManId = -1;
            particle->emitCnt = i;
            id = i;
        }
    }
    return id;
}

/* Particle set over the camera table, same as fn_1_3E74 but the animation is taken from an existing particle
 * model when one is present, so a new model reuses it. Creates models for cameras with a set fov and no slot. */
void fn_1_3C08(void)
{
    ANIMDATA *anim = NULL;
    s16 cam;
    HU3D_PARTICLE *particle;

    for (cam = 0; cam < 16; cam++) {
        if (-1.0f == Hu3DCamera[cam].fov) {
            continue;
        }
        if (lbl_1_bss_1F8[cam] != -1) {
            particle = Hu3DData[lbl_1_bss_1F8[cam]].hookData;
            if (particle->anim) {
                anim = particle->anim;
            }
        } else {
            if (!anim) {
                void *data = HuDataSelHeapReadNum(0xE70017, 0x10000000, 2);
                anim = HuSprAnimRead(data);
            }
            lbl_1_bss_1F8[cam] = Hu3DParticleCreate(anim, 150);
            Hu3DModelLayerSet(lbl_1_bss_1F8[cam], 4);
            Hu3DParticleHookSet(lbl_1_bss_1F8[cam], StaffParticleHook);
            Hu3DModelCameraSet(lbl_1_bss_1F8[cam], (1 << cam));
            if (!lbl_1_bss_218) {
                lbl_1_bss_218 = HuMemDirectMallocNum(0, 150 * sizeof(STAFF_PTCL_WORK), 0x10000000);
            }
            Hu3DParticleBlendModeSet(lbl_1_bss_1F8[cam], 1);
            {
                HU3D_PARTICLE_DATA *data;
                s16 j;

                particle = Hu3DData[lbl_1_bss_1F8[cam]].hookData;
                particle->emitCnt = 0;
                particle->work = lbl_1_bss_218;
                particle->count = 1;
                for (data = particle->data, j = 0; j < particle->maxCnt; j++, data++) {
                    data->scale = 0;
                }
            }
        }
    }
}

/* Second particle set: for each camera with a set fov and no particle model yet, creates a particle model
 * (150 particles, layer 4, hooked to StaffParticleHook, bound to that camera) and resets its state. */
void fn_1_3E74(void)
{
    ANIMDATA *anim = NULL;
    s16 cam;

    for (cam = 0; cam < 16; cam++) {
        if (-1.0f == Hu3DCamera[cam].fov) {
            continue;
        }
        if (lbl_1_bss_1F8[cam] != -1) {
            continue;
        }
        if (!anim) {
            void *data = HuDataSelHeapReadNum(0xE70017, 0x10000000, 2);
            anim = HuSprAnimRead(data);
        }
        lbl_1_bss_1F8[cam] = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(lbl_1_bss_1F8[cam], 4);
        Hu3DParticleHookSet(lbl_1_bss_1F8[cam], StaffParticleHook);
        Hu3DModelCameraSet(lbl_1_bss_1F8[cam], (1 << cam));
        if (!lbl_1_bss_218) {
            lbl_1_bss_218 = HuMemDirectMallocNum(0, 150 * sizeof(STAFF_PTCL_WORK), 0x10000000);
        }
        Hu3DParticleBlendModeSet(lbl_1_bss_1F8[cam], 1);
        {
            HU3D_PARTICLE *particle = Hu3DData[lbl_1_bss_1F8[cam]].hookData;
            HU3D_PARTICLE_DATA *data;
            s16 j;

            particle->emitCnt = 0;
            particle->work = lbl_1_bss_218;
            particle->count = 1;
            for (data = particle->data, j = 0; j < particle->maxCnt; j++, data++) {
                data->scale = 0;
            }
        }
    }
}

/* Hu3DParticleHookSet callback. Steps each live particle: velocity, colour fade per channel, alpha, scale.
 * A dead particle has scale == 0. A particle whose count is 0 is reset to dead first. */
typedef struct M767EffParam_s {
    /* 0x00 */ u32 attr; /* bit 0 = flicker */
    /* 0x04 */ GXColor colorBegin;
    /* 0x08 */ GXColor colorEnd;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Vec velDecay;
    /* 0x24 */ f32 gravity;
    /* 0x28 */ u32 zero;
    /* 0x2C */ f32 scaleVel;
    /* 0x30 */ f32 alphaBase;
    /* 0x34 */ f32 colorWeight;
} MEFFPARAM;

void StaffParticleHook(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    MEFFPARAM *param = particle->work;
    HU3D_PARTICLE_DATA *particleDataP;
    s16 color;
    s16 i;

    if (particle->count == 0) {
        for (particleDataP = &particle->data[0], i = 0; i < particle->maxCnt; i++, particleDataP++) {
            particleDataP->scale = 0;
        }
    }
    for (particleDataP = &particle->data[0], i = 0; i < particle->maxCnt; i++, particleDataP++) {
        if (!particleDataP->scale) {
            continue;
        }
        particleDataP->vel.x *= param[i].velDecay.x;
        particleDataP->vel.y *= param[i].velDecay.y;
        particleDataP->vel.z *= param[i].velDecay.z;
        VECAdd(&particleDataP->vel, &particleDataP->pos, &particleDataP->pos);
        particleDataP->vel.y += param[i].gravity;
        color = particleDataP->color.r + (param[i].colorWeight * (param[i].colorEnd.r - param[i].colorBegin.r));
        if (color < 0) {
            color = 0;
        } else if (color > 255) {
            color = 255;
        }
        particleDataP->color.r = color;
        color = particleDataP->color.g + (param[i].colorWeight * (param[i].colorEnd.g - param[i].colorBegin.g));
        if (color < 0) {
            color = 0;
        } else if (color > 255) {
            color = 255;
        }
        particleDataP->color.g = color;
        color = particleDataP->color.b + (param[i].colorWeight * (param[i].colorEnd.b - param[i].colorBegin.b));
        if (color < 0) {
            color = 0;
        } else if (color > 255) {
            color = 255;
        }
        particleDataP->color.b = color;
        color = particleDataP->color.a + param[i].alphaBase;
        if (color < 1) {
            particleDataP->scale = 0;
        }
        particleDataP->color.a = color;
        if (particleDataP->scale) {
            if (param[i].attr & 1) {
                particleDataP->scale = particleDataP->scaleBase * (((particleDataP->time + i) & 1) ? 1.0 : 0.5);
            } else {
                particleDataP->scale = particleDataP->scaleBase;
            }
            particleDataP->scaleBase += param[i].scaleVel;
            if (particleDataP->scaleBase <= 0.01f) {
                particleDataP->scale = 0;
            }
        }
        particleDataP->time++;
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Builds the credit text: counts the blocks in the credit script lbl_1_data_2F0, fills one STAFF_TEXT_ENTRY
 * per block (title, up to 10 lines, line count, flags), creates the 11 message windows and the backdrop
 * sprite, and resets the text steps. */
void StaffTextCreate(STAFF_TEXT *text, STAFF_WORK *work)
{
    STAFF_WORK *parent = work; /* unused */
    s32 n;
    s32 i;
    s32 j;
    s32 line;
    s32 mes;
    HUSPR_GROUPID grp;
    HUSPRID spr;

    memset(text, 0, sizeof(STAFF_TEXT));
    text->work = work;
    n = 0;
    i = 0;
    line = 0;
    for (; lbl_1_data_2F0[i].type != -1; i++) {
        if (lbl_1_data_2F0[i].type == 0) {
            n++;
            line = 0;
        } else if (lbl_1_data_2F0[i].type == 1) {
            if (++line >= 10) {
                n++;
                line = 0;
            }
        } else if (lbl_1_data_2F0[i].type == 3) {
            n++;
            line = 0;
        } else if (lbl_1_data_2F0[i].type == 5) {
            n++;
            line = 0;
        } else if (lbl_1_data_2F0[i].type == 6) {
            n++;
            line = 0;
        }
    }
    text->buffer = HuMemDirectMallocNum(0, n * sizeof(STAFF_TEXT_ENTRY), 0x10000000);
    memset(text->buffer, 0, n * sizeof(STAFF_TEXT_ENTRY));
    n = 0;
    i = 0;
    line = 0;
    for (; lbl_1_data_2F0[i].type != -1; i++) {
        if (lbl_1_data_2F0[i].type == 0) {
            mes = lbl_1_data_2F0[i].mes;
            n++;
            text->buffer[n - 1].title = mes;
            for (j = 0; j < 10; j++) {
                text->buffer[n - 1].lines[j] = -1;
            }
            text->buffer[n - 1].count = 0;
            line = 0;
        } else if (lbl_1_data_2F0[i].type == 1) {
            if (++line >= 10) {
                n++;
                text->buffer[n - 1].title = mes;
                for (j = 0; j < 10; j++) {
                    text->buffer[n - 1].lines[j] = -1;
                }
                text->buffer[n - 1].count = 0;
                line = 0;
            } else {
                text->buffer[n - 1].lines[line - 1] = lbl_1_data_2F0[i].mes;
                text->buffer[n - 1].count = line;
            }
        } else if (lbl_1_data_2F0[i].type == 2) {
            if (++line >= 10) {
                n++;
                text->buffer[n - 1].title = mes;
                for (j = 0; j < 10; j++) {
                    text->buffer[n - 1].lines[j] = -1;
                }
                text->buffer[n - 1].count = 0;
                line = 0;
            } else {
                text->buffer[n - 1].lines[line - 1] = -1;
                text->buffer[n - 1].count = line;
            }
        } else if (lbl_1_data_2F0[i].type == 3) {
            n++;
            text->buffer[n - 1].title = mes;
            for (j = 0; j < 10; j++) {
                text->buffer[n - 1].lines[j] = -1;
            }
            text->buffer[n - 1].count = 0;
            line = 0;
        } else if (lbl_1_data_2F0[i].type == 4) {
            text->buffer[n - 1].flag30 = 1;
        } else if (lbl_1_data_2F0[i].type == 5) {
            n++;
            text->buffer[n - 1].flag34 = 1;
            for (j = 0; j < 10; j++) {
                text->buffer[n - 1].lines[j] = -1;
            }
            text->buffer[n - 1].count = 0;
            line = 0;
        } else if (lbl_1_data_2F0[i].type == 6) {
            n++;
            text->buffer[n - 1].flag38 = 1;
            for (j = 0; j < 10; j++) {
                text->buffer[n - 1].lines[j] = -1;
            }
            text->buffer[n - 1].count = 0;
            line = 0;
        }
    }
    text->msgCount = n;
    HuWinInit(1);
    for (i = 0; i < 11; i++) {
        text->line[i] = (Vec) { 0.0f, 0.0f, 0.0f };
        text->winId[i] = HuWinCreate(text->line[i].x, text->line[i].y, 0x220, 0x28, 0);
        HuWinBGTPLvlSet(text->winId[i], 0.0f);
        HuWinAttrSet(text->winId[i], 0x801);
        HuWinMesSpeedSet(text->winId[i], 0);
        HuWinDispOff(text->winId[i]);
    }
    text->anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE70018, 0x10000000, 2));
    grp = HuSprGrpCreate(1);
    text->sprGrpId = grp;
    text->sprId = spr = HuSprCreate(text->anim, 10, 0);
    HuSprGrpPosSet(grp, 288.0f, 240.0f);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprBankSet(grp, 0, 0);
    HuSprPosSet(grp, 0, 0.0f, 0.0f);
    HuSprScaleSet(grp, 0, 0.0f, 0.0f);
    text->unk04 = 0;
    text->unk08 = 0;
    text->state = 0;
    text->timer = 0;
    text->state2 = 0;
    text->timer2 = 0;
    text->msgIdx = 0;
}

/* Kills the sprites and windows of the credit text, frees its buffer, and clears the block. */
void StaffTextKill(STAFF_TEXT *text)
{
    s32 i;

    HuSprKill(text->sprId);
    HuSprGrpKill(text->sprGrpId);
    for (i = 0; i < 11; i++) {
        HuWinKill(text->winId[i]);
    }
    HuMemDirectFree(text->buffer);
    memset(text, 0, sizeof(STAFF_TEXT));
}

/* Per-frame credit update: runs the text step (unk04, frames in unk08), drives the two line steps and
 * places every line's window. Returns 0. */
s32 StaffTextUpdate(STAFF_TEXT *text)
{
    STAFF_WORK *work = *(STAFF_WORK **)lbl_1_data_0;
    STAFF_STAGE *stage = &work->stage;
    STAFF_CHAR *chr = &work->chr;
    s32 i;

    switch (text->unk04) {
    case 0:
        text->state = 0;
        text->timer = 0;
        text->state2 = 0;
        text->timer2 = 0;
        break;
    case 10:
        if (((STAFF_TEXT_ENTRY *)text->buffer + text->msgIdx)->flag34 != 0) {
            text->unk04 = 40;
            text->unk08 = 0;
            break;
        }
        if (((STAFF_TEXT_ENTRY *)text->buffer + text->msgIdx)->flag38 != 0) {
            text->unk04 = 50;
            text->unk08 = 0;
            break;
        }
        text->state2 = 10;
        text->timer2 = 0;
        if (text->msgIdx == 0) {
            text->baseY = 0.5f * (32.0f * (f32)(10 - text->buffer->count));
            text->state = 10;
            text->timer = 0;
        } else if (text->buffer[text->msgIdx - 1].title != text->buffer[text->msgIdx].title) {
            text->baseY = 0.5f * (32.0f * (f32)(10 - text->buffer[text->msgIdx].count));
            text->state = 10;
            text->timer = 0;
            if ((u32)text->buffer[text->msgIdx].title - 0x50000 == 0x96) {
                Hu3DModelAttrReset(stage->modelC, 0x40000002);
                Hu3DModelAttrReset(stage->modelC, 1);
            } else if ((u32)text->buffer[text->msgIdx].title - 0x50000 == 0x9E) {
                if (stage->flag78 == 0) {
                    stage->flag78 = 10;
                }
            }
        }
        text->unk04 = 20;
        text->unk08 = 0;
        break;
    case 20:
        if (text->unk08 >= 246) {
            text->unk04 = 30;
            text->unk08 = 0;
        }
        break;
    case 30:
        text->msgIdx++;
        text->state2 = 40;
        text->timer2 = 0;
        if (text->msgIdx >= text->msgCount) {
            text->state = 40;
            text->timer = 0;
            text->msgIdx = 0;
        } else if (((STAFF_TEXT_ENTRY *)text->buffer + (text->msgIdx - 1))->title != ((STAFF_TEXT_ENTRY *)text->buffer + text->msgIdx)->title) {
            text->state = 40;
            text->timer = 0;
        } else if (((STAFF_TEXT_ENTRY *)text->buffer + text->msgIdx)->flag34 != 0 || ((STAFF_TEXT_ENTRY *)text->buffer + text->msgIdx)->flag38 != 0) {
            text->state = 40;
            text->timer = 0;
        }
        text->unk04++;
        text->unk08 = 0;
        break;
    case 31:
        if (text->state2 == 0) {
            if (((STAFF_TEXT_ENTRY *)text->buffer + text->msgIdx)->flag30 != 0) {
                work->state = 20;
                work->stateFrames = 0;
                text->unk04++;
                text->unk08 = 0;
            } else if (work->state >= 22 || work->state == 10) {
                text->unk04 = 10;
                text->unk08 = 0;
            }
        }
        break;
    case 32:
        if (work->state == 10) {
            text->unk04 = 10;
            text->unk08 = 0;
        }
        break;
    case 40:
        text->state = 0;
        text->state2 = 0;
        text->unk04++;
        text->unk08 = 0;
        break;
    case 41:
        if (text->unk08 >= 296) {
            text->msgIdx++;
            if (text->msgIdx >= text->msgCount) {
                text->state = 40;
                text->timer = 0;
                text->msgIdx = 0;
            }
            text->unk04 = 31;
            text->unk08 = 0;
        }
        break;
    case 50:
        text->state = 0;
        text->state2 = 0;
        text->unk04++;
        text->unk08 = 0;
        break;
    case 51:
        if (stage->unk04 == 0) {
            stage->unk04 = 10;
            stage->unk08 = 0;
        }
        break;
    }
    fn_1_52F0(text);
    fn_1_5508(text);
    for (i = 0; i < 11; i++) {
        HuWinPosSet(text->winId[i], text->line[i].x, text->line[i].y);
    }
    text->unk08++;
    return 0;
}

/* Credit line step: the state picks the window action (hide, set the message and show, rise, hold,
 * or fall), then the frame timer goes up. */
void fn_1_52F0(STAFF_TEXT *text)
{
    f32 frac;

    switch (text->state) {
    case 0:
        HuWinDispOff(text->winId[0]);
        break;
    case 10:
        HuWinMesSet(text->winId[0], *(u32 *)((u8 *)text->buffer + text->msgIdx * 0x3C));
        text->line[0].x = 576.0f;
        text->line[0].y = 40.0f + text->baseY;
        HuWinDispOn(text->winId[0]);
        HuWinMesColSet(text->winId[0], 4);
        text->state = 20;
        text->timer = 0;
        break;
    case 20:
        frac = (f32)text->timer / 25.0f;
        text->line[0].x = 576.0f + -576.0f * frac;
        if (text->timer >= 25) {
            text->line[0].x = 0.0f;
            text->state = 30;
            text->timer = 0;
        }
        break;
    case 30:
        text->line[0].x = 0.0f;
        text->timer = 0;
        break;
    case 40:
        frac = (f32)text->timer / 25.0f;
        text->line[0].x = -576.0f * frac;
        if (text->timer >= 25) {
            text->line[0].x = -576.0f;
            text->state = 0;
            text->timer = 0;
        }
        break;
    }
    text->timer++;
}

/* Credit line step for lines 1..10: the state2 picks the window action for every line, then the
 * frame timer goes up. Each line's message is the word at index line in its message entry. */
void fn_1_5508(STAFF_TEXT *text)
{
    s32 i;
    f32 frac;

    switch (text->state2) {
    case 0:
        for (i = 0; i < 10; i++) {
            HuWinDispOff(text->winId[i + 1]);
        }
        break;
    case 10:
        for (i = 0; i < 10; i++) {
            if (text->buffer[text->msgIdx].lines[i] != -1) {
                HuWinMesSet(text->winId[i + 1], text->buffer[text->msgIdx].lines[i]);
                text->line[i + 1].x = 576.0f;
                text->line[i + 1].y = 40.0f + 32.0f * (i + 1) + text->baseY;
                HuWinDispOn(text->winId[i + 1]);
                HuWinMesColSet(text->winId[i + 1], 7);
            } else {
                HuWinDispOff(text->winId[i + 1]);
            }
        }
        text->state2 = 20;
        text->timer2 = 0;
        break;
    case 20:
        frac = (f32)text->timer2 / 25.0f;
        for (i = 0; i < 10; i++) {
            text->line[i + 1].x = 576.0f + -576.0f * frac;
        }
        if (text->timer2 >= 25) {
            for (i = 0; i < 10; i++) {
                text->line[i + 1].x = 0.0f;
            }
            text->state2 = 30;
            text->timer2 = 0;
        }
        break;
    case 30:
        text->timer2 = 0;
        break;
    case 40:
        frac = (f32)text->timer2 / 25.0f;
        for (i = 0; i < 10; i++) {
            text->line[i + 1].x = -576.0f * frac;
        }
        if (text->timer2 >= 25) {
            text->state2 = 0;
            text->timer2 = 0;
        }
        break;
    }
    text->timer2++;
}

