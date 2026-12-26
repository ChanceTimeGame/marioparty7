#include "dolphin.h"
#include "game/hsfex.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* resultdll: the MP7 minigame result screen (overlay "MP7-P-103 MINIGAME RESULT"). Entered after
 * a party minigame (omOvlCallEx from the board/minigame call code, returns with omOvlReturnEx(1,
 * 1)). It shows the players' minigame coin award, the star/coin bonus rank and the coin totals
 * with camera, particles, sprites and a message window. Debug OSReport tables ("# GRP DATA", "#
 * PLAYER DATA", "# DISP DATA", "# GRAPH DATA") are kept as the original prints them. Players are
 * indexed 0..3 (or 0..7 in the 8 player team mode, bss_3A == 2). */

extern void *memset(void *dst, int val, u32 n);

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

#define RESULT_PLAYER_MAX 8
#define RESULT_GRP_MAX 4

/* bss_3A: how the players are laid out on the screen. */
#define RESULT_MODE_SOLO 0 /* four single players */
#define RESULT_MODE_TEAM 1 /* 2 player teams (GwSystem.tagF set, not the 8 player mode) */
#define RESULT_MODE_EIGHT 2 /* 8 players (GwSystem.team set, or minigame type MG_TYPE_678) */

typedef struct ResultCameraWork_s ResultCameraWork;
typedef void (*ResultCameraHook)(ResultCameraWork *work);

/* Camera state (bss_27F8, size 0x54). Each frame fn_1_5B8 runs hook, then copies pos/rot/zoom
 * to the Center, CRot and CZoom globals read by omOutView. fn_1_69C eases pos/rot/zoom toward the
 * target values by (target + cur * (n - 1)) / n. */
struct ResultCameraWork_s {
    /* 0x00 */ Vec pos; /* current camera center */
    /* 0x0C */ Vec posTarget;
    /* 0x18 */ Vec rot; /* current camera rotation */
    /* 0x24 */ Vec rotTarget;
    /* 0x30 */ float zoom;
    /* 0x34 */ float zoomTarget;
    /* 0x38 */ ResultCameraHook hook; /* fn_1_103C (reset to defaults), or NULL */
    /* 0x3C */ u8 unk3C[0x54 - 0x3C];
}; /* size 0x54 */

/* Per player score state (bss_2A1C, 8 entries). Built by fn_1_77F0 (cleared there, star and coin
 * read with GWPlayerStarGet/GWPlayerCoinGet), edited by fn_1_6860, fn_1_6904 and fn_1_7348. */
typedef struct ResultPlayer_s {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2; /* starts at -9 in the clear pass */
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8; /* starts at -9 in the clear pass */
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 star; /* GWPlayerStarGet */
    /* 0x0E */ s16 coin; /* GWPlayerCoinGet */
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14; /* starts at -9 in the clear pass */
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 coinAddA; /* added to coin total by fn_1_7348 together with coinAddB */
    /* 0x1A */ s16 coinAddB;
} ResultPlayer; /* size 0x1C */

/* Per display group state (bss_294C, one per player or team, 4 entries). Debug columns printed by
 * fn_1_77F0: GRP CHR COM CHR COM STA COI - ADD ADD FR FP TR TP. Only the printed offsets are named. */
typedef struct ResultDisp_s {
    /* 0x00 */ s16 grp;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 chr0; /* first character */
    /* 0x08 */ s16 com0; /* first character is COM */
    /* 0x0A */ s16 chr1; /* second character (team mode) */
    /* 0x0C */ s16 com1;
    /* 0x0E */ s16 star;
    /* 0x10 */ s16 coin;
    /* 0x12 */ s16 add0; /* coin/star award */
    /* 0x14 */ s16 add1;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 win; /* HuWin id of the group window, -1 when none */
    /* 0x1C */ s32 unk1C; /* data number of the group's character file (fn_1_1148), -1 when none */
    /* 0x20 */ s16 fr; /* FR */
    /* 0x22 */ s16 tr; /* TR */
    /* 0x24 */ s16 fp; /* FP */
    /* 0x26 */ s16 tp; /* TP */
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 unk32;
} ResultDisp; /* size 0x34 */

/* Per group model state (bss_284C, 4 entries); +0xE is a Hu3D model id, +0x10 and later are
 * animation state owned by fn_1_320C, fn_1_33D4 and fn_1_1738. */
typedef struct ResultModel_s {
    /* 0x00 */ s16 unk0; /* nonzero when the group is in use */
    /* 0x02 */ s16 spr; /* sprite group id of the group's rank sprites */
    /* 0x04 */ s16 win; /* HuWin id of the group window, -1 when none */
    /* 0x06 */ s16 unk6; /* Hu3D model, spun by fn_1_3890 (speed unk1C) */
    /* 0x08 */ s16 unk8; /* Hu3D model, spun by fn_1_3890 (speed unk20) */
    /* 0x0A */ s16 unkA; /* Hu3D model (first player) */
    /* 0x0C */ s16 unkC; /* Hu3D model (second player, team mode) */
    /* 0x0E */ s16 model;
    /* 0x10 */ s16 model2; /* second Hu3D model of the group */
    /* 0x12 */ s16 time; /* nonzero while the rank sprite bobs */
    /* 0x14 */ float unk14; /* scale of rank sprite member 6 */
    /* 0x18 */ float unk18; /* TPLvl of rank sprite member 6 */
    /* 0x1C */ float unk1C; /* spin speed of model unk6 */
    /* 0x20 */ float unk20; /* spin speed of model unk8 */
    /* 0x24 */ float unk24; /* height offset of model, model2 */
    /* 0x28 */ s16 slide; /* nonzero while the group's rank sprites slide to a new rank (fn_1_A984) */
    /* 0x2A */ s16 from; /* old rank slot */
    /* 0x2C */ s16 to; /* new rank slot */
    /* 0x2E */ s16 pad2E;
    /* 0x30 */ float outTime; /* slide out timer, runs to outEnd */
    /* 0x34 */ float outEnd;
    /* 0x38 */ float inTime; /* slide in timer, runs to inEnd */
    /* 0x3C */ float inEnd;
} ResultModel; /* size 0x40 */

/* One piece of falling confetti (fn_1_5A5C spawns it, fn_1_5E30 moves it). */
typedef struct ResultConfetti_s {
    /* 0x00 */ s16 state; /* 0 = free, otherwise the spawn kind passed to fn_1_5A5C (1 or 2) */
    /* 0x02 */ s16 grp; /* result model (display group) it was spawned from */
    /* 0x04 */ s16 model; /* Hu3D model id, linked from the model read by fn_1_676C */
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 time;
    /* 0x0A */ s16 life; /* 45..59 */
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec target; /* kind 2: the end of the fall; other kinds: the start point offset */
    /* 0x24 */ Vec spin;
} ResultConfetti; /* size 0x30 */

/* The globals below are declared just before their first user. */

ResultPlayer lbl_1_bss_2A1C[RESULT_PLAYER_MAX];
ResultDisp lbl_1_bss_294C[RESULT_GRP_MAX];
ResultModel lbl_1_bss_284C[RESULT_GRP_MAX];
ResultCameraWork lbl_1_bss_27F8;
s16 lbl_1_bss_25F8[0x100]; /* particle model ids per slot, used by fn_1_1738, fn_1_1F8C, fn_1_2070 */
ANIMDATA *lbl_1_bss_25F0[2]; /* particle sprite anims: 0 = fn_1_1154 particles, 1 = fn_1_1844 particles (fn_1_2070) */
s16 lbl_1_bss_25E8[4]; /* sprite group ids of the main sprite object, per display group (fn_1_354C, fn_1_4034) */
s16 lbl_1_bss_25E0[4]; /* sprite group ids of the bss_30 sprite object per display group (fn_1_55D4, fn_1_57B8) */
ResultConfetti lbl_1_bss_60[200]; /* big per object model slot table used by fn_1_5A5C, fn_1_5E30, fn_1_676C */
s16 lbl_1_bss_5C; /* 1 once the background directory read (fn_1_D24C) has finished */
s16 lbl_1_bss_5A;
s16 lbl_1_bss_58;
float lbl_1_bss_54; /* texture scroll offsets of fn_1_239C */
float lbl_1_bss_50;
ANIMDATA *lbl_1_bss_4C; /* reflection texture sprite anim */
ANIMDATA *lbl_1_bss_48; /* bump (indirect warp) texture sprite anim */
void *lbl_1_bss_44; /* 640x480 RGB565 framebuffer copy (fn_1_2A58, fn_1_239C) */
s16 lbl_1_bss_40; /* buttons pressed this frame, OR of all human pads (fn_1_9720, fn_1_BAC8) */
s16 lbl_1_bss_3E; /* buttons held, OR of all human pads */
s16 lbl_1_bss_3C; /* minigame number (GwSystem.mgNo, 0 if out of range) */
s16 lbl_1_bss_3A; /* RESULT_MODE_* */
s16 lbl_1_bss_38; /* 1 when the minigame is of type MG_TYPE_BATTLE */
OMOBJ *lbl_1_bss_34; /* particle object (fn_1_2070) */
OMOBJ *lbl_1_bss_30; /* sprite object (fn_1_57B8) */
OMOBJ *lbl_1_bss_2C; /* main sprite/window object (fn_1_4034) */
OMOBJ *lbl_1_bss_28; /* sprite object (fn_1_2EB0) */
OMOBJ *lbl_1_bss_24; /* sprite object (fn_1_2D5C) */
OMOBJ *lbl_1_bss_20; /* background model object (fn_1_2A58) */
OMOBJ *lbl_1_bss_1C; /* camera object (fn_1_5B8) */
OMOBJ *lbl_1_bss_18; /* script object with no function of its own: its objFunc is swapped per stage */
OMOBJ *lbl_1_bss_14; /* model object (fn_1_676C) */
OMOBJMAN *lbl_1_bss_10;
u32 *lbl_1_bss_C; /* instMes row of the minigame (row 2 when flag 0x30002 is set, else row 0) */
MGDATA *lbl_1_bss_8; /* MgDataTbl entry of the played minigame */
s32 lbl_1_bss_4; /* omovlstat on entry */
s32 lbl_1_bss_0; /* omovlevtno on entry */

/* ---- prototypes, address order ---- */
void fn_1_0(s16 index);
float fn_1_9C(s16 frames, float cur, float target);
float fn_1_124(float start, float end, float time, float duration);
float fn_1_168(float start, float end, float time, float duration);
float fn_1_250(float start, float end, float time, float duration);
float fn_1_32C(float start, float end, float time, float duration);
float fn_1_408(float start, float end, float time, float duration);
void fn_1_500(void);
void fn_1_524(void);
void fn_1_5B8(OMOBJ *obj);
void fn_1_67C(ResultCameraHook hook);
void fn_1_69C(s16 frames);
void fn_1_B98(float x, float y, float z, float tx, float ty, float tz);
void fn_1_F18(OMOBJMAN *objMan, ResultCameraHook hook);
void fn_1_103C(ResultCameraWork *work);
void fn_1_10D8(void);
void fn_1_1100(s16 grp, Vec *out);
s32 fn_1_1148(s8 index);
void fn_1_1154(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_1738(s16 index);
void fn_1_1844(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_1F8C(Vec *pos);
void fn_1_2070(OMOBJ *obj);
void fn_1_22AC(void);
void fn_1_2348(void);
void fn_1_239C(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
void fn_1_2738(OMOBJ *obj);
void fn_1_2A58(OMOBJ *obj);
void fn_1_2D5C(OMOBJ *obj);
void fn_1_2EB0(OMOBJ *obj);
void fn_1_320C(s16 grp, s16 arg1, s16 arg2);
void fn_1_33D4(s16 grp, s16 arg);
void fn_1_354C(OMOBJ *obj);
void fn_1_3890(OMOBJ *obj);
void fn_1_3FFC(OMOBJ *obj);
void fn_1_4034(OMOBJ *obj);
void fn_1_55D4(OMOBJ *obj);
void fn_1_57B8(OMOBJ *obj);
void fn_1_5A5C(s16 index, s16 arg);
void fn_1_5E30(OMOBJ *obj);
void fn_1_676C(OMOBJ *obj);
s16 fn_1_6860(s16 grp, s16 nth);
void fn_1_6904(void);
void fn_1_7348(void);
void fn_1_73E0(void);
void fn_1_77F0(void);
void fn_1_971C(void);
void fn_1_9720(void);
s16 fn_1_9934(void);
void fn_1_99F8(void);
void fn_1_9BA4(void);
void fn_1_9BA8(void);
void fn_1_A228(void);
void ObjectSetup(void);
int _prolog(void);
void _epilog(void);
void fn_1_A984(OMOBJ *obj);
void fn_1_AF94(void);
void fn_1_B00C(void);
void fn_1_B1A0(OMOBJ *obj);
void fn_1_BAC8(void);
void fn_1_BE5C(OMOBJ *obj);
void fn_1_CE84(void);
void fn_1_D218(void);
void fn_1_D24C(void);
void fn_1_D2E8(void);
void fn_1_D384(void);
void fn_1_D3BC(void);

/* Plays one of twelve system sound effects. */
void fn_1_0(s16 index)
{
    s32 se[12] = { 0x201, 0x1E9, 0x249, 0x2A9, 0x279, 0x1A1, 0x291, 0x1B9, 0x261, 0x1D1, 0x219, 0x231 };

    HuAudFXPlay(se[index]);
}

/* Moves cur toward target by 1/frames of the remaining distance. */
float fn_1_9C(s16 frames, float cur, float target)
{
    if (cur == target || frames <= 1) {
        return target;
    }
    return (target + cur * (frames - 1)) / frames;
}

/* Linear interpolation clamped to [start, end]. */
float fn_1_124(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Sine ease-out from start to end. Same as bootDll EaseSinOut. */
float fn_1_168(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* Half sine bump (180 degrees) from start to end and back to start over duration. */
float fn_1_250(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* One full sine period (360 degrees) from start, returning to start. */
float fn_1_32C(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Cosine ease from start to end. */
float fn_1_408(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* Opens the message window system (message data 0). */
void fn_1_500(void)
{
    HuWinInit(0);
}

/* Creates the infinity (static) light. */
void fn_1_524(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Camera object: runs the camera hook, copies the camera work to the engine camera. */
void fn_1_5B8(OMOBJ *obj)
{
    ResultCameraWork *camera = &lbl_1_bss_27F8;

    if (camera->hook) {
        camera->hook(camera);
    }
    Center.x = camera->pos.x;
    Center.y = camera->pos.y;
    Center.z = camera->pos.z;
    CRot.x = camera->rot.x;
    CRot.y = camera->rot.y;
    CRot.z = camera->rot.z;
    CZoom = camera->zoom;
    omOutView(obj);
}

/* Sets the camera hook run by the camera object every frame. */
void fn_1_67C(ResultCameraHook hook)
{
    ResultCameraWork *camera = &lbl_1_bss_27F8;

    camera->hook = hook;
}

/* Camera ease step: moves pos, rot and zoom 1/frames of the way toward their targets. */
void fn_1_69C(s16 frames)
{
    ResultCameraWork *camera = &lbl_1_bss_27F8;

    camera->pos.x = fn_1_9C(frames, camera->pos.x, camera->posTarget.x);
    camera->pos.y = fn_1_9C(frames, camera->pos.y, camera->posTarget.y);
    camera->pos.z = fn_1_9C(frames, camera->pos.z, camera->posTarget.z);
    camera->rot.x = fn_1_9C(frames, camera->rot.x, camera->rotTarget.x);
    camera->rot.y = fn_1_9C(frames, camera->rot.y, camera->rotTarget.y);
    camera->rot.z = fn_1_9C(frames, camera->rot.z, camera->rotTarget.z);
    camera->zoom = fn_1_9C(frames, camera->zoom, camera->zoomTarget);
}

/* Debug: computes pos/rot/zoom of a camera looking from (x, y, z) at (tx, ty, tz) and prints them. */
void fn_1_B98(float x, float y, float z, float tx, float ty, float tz)
{
    Vec eye;
    Vec diff;
    Vec center;
    Vec rot;
    float zoom;

    eye.x = x;
    eye.y = y;
    eye.z = z;
    center.x = tx;
    center.y = ty;
    center.z = tz;
    PSVECSubtract(&eye, &center, &diff);
    rot.x = 180.0 * (atan2(-diff.y, sqrtf(diff.x * diff.x + diff.z * diff.z)) / M_PI);
    rot.y = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    rot.z = 0.0f;
    zoom = sqrtf(diff.z * diff.z + (diff.x * diff.x + diff.y * diff.y));
    OSReport("# --------------------------------------------------\n");
    OSReport("# CENTER : %.2f, %.2f, %.2f\n", center.x, center.y, center.z);
    OSReport("# ROT    : %.2f, %.2f, %.2f\n", rot.x, rot.y, rot.z);
    OSReport("# ZOOM   : %.2f\n", zoom);
    OSReport("# --------------------------------------------------\n");
}

/* Camera setup plus the camera object. */
void fn_1_F18(OMOBJMAN *objMan, ResultCameraHook hook)
{
    ResultCameraWork *camera = &lbl_1_bss_27F8;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 10.0f, 5000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    memset(camera, 0, sizeof(ResultCameraWork));
    camera->hook = hook;
    if (camera->hook) {
        camera->hook(camera);
    }
    lbl_1_bss_1C = omAddObjEx(objMan, 0x7FDA, 0, 0, -1, fn_1_5B8);
}

/* Camera hook: resets the camera work to the origin with zoom 1000. */
void fn_1_103C(ResultCameraWork *camera)
{
    camera->posTarget.x = camera->pos.x = 0.0f;
    camera->posTarget.y = camera->pos.y = 0.0f;
    camera->posTarget.z = camera->pos.z = 0.0f;
    camera->rotTarget.x = camera->rot.x = 0.0f;
    camera->rotTarget.y = camera->rot.y = 0.0f;
    camera->rotTarget.z = camera->rot.z = 0.0f;
    camera->zoomTarget = 1000.0f;
    camera->zoom = 1000.0f;
}

/* Puts the sprite system on layer 4 for draw number 0x40. */
void fn_1_10D8(void)
{
    HuSprExecLayerSet(0x40, 4);
}

/* Reads the position of sprite group grp into out (z = 0). */
void fn_1_1100(s16 grp, Vec *out)
{
    HUSPR_GROUP *group = &HuSprGrpData[grp];

    out->x = group->pos.x;
    out->y = group->pos.y;
    out->z = 0.0f;
}

/* Data number of file index in data directory 4. */
s32 fn_1_1148(s8 index)
{
    return index + 0x40000;
}

/* Particle hook of the first confetti-like particle model (fn_1_2070). State 1 of the model resets the
 * slots, state 2 spawns each fresh slot with a random burst vector (vel), a random lifetime (accel.y)
 * and scale, then eases position and alpha with sine curves over the lifetime. When every slot is
 * done (time == 2) the model goes idle (dataCnt = 0). */
void fn_1_1154(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s16 i;

    if (particle->dataCnt == 1) {
        for (i = 0, data = particle->data; i < particle->maxCnt; i++, data++) {
            data->time = 0;
        }
        particle->dataCnt = 2;
    }
    if (particle->dataCnt == 2) {
        for (i = 0, data = particle->data; i < particle->maxCnt; i++, data++) {
            if (data->time == 0) {
                data->time = 1;
                data->vel.x = 30.0 * sin(M_PI * (i * 11) / 180.0);
                data->vel.y = 10.0 + 30.0 * cos(M_PI * (i * 11) / 180.0);
                data->vel.z = 0.0f;
                data->accel.x = 0.0f;
                data->accel.y = 15.0f + 15.0f * frandf();
                data->scale = 30.0f + 10.0f * frandf();
                data->pos.x = 0.0f;
                data->pos.y = 0.0f;
                data->pos.z = 0.0f;
                data->zRot = 360.0f * frandf();
                data->color.r = 0xFF;
                data->color.g = 0xFF;
                data->color.b = 0xFF;
                data->color.a = 0x44;
            } else {
                data->pos.x = fn_1_168(0.0f, data->vel.x, data->accel.x, data->accel.y);
                data->pos.y = fn_1_168(0.0f, data->vel.y, data->accel.x, data->accel.y);
                data->pos.z = 0.0f;
                data->color.a = fn_1_168(68.0f, 0.0f, data->accel.x, data->accel.y);
                if ((data->accel.x += 1.0f) > data->accel.y) {
                    data->time = 2;
                    data->scale = 0.0f;
                    data->color.a = 0;
                }
            }
        }
        for (i = 0, data = particle->data; i < particle->maxCnt; i++, data++) {
            if (data->time != 2) {
                break;
            }
        }
        if (i == particle->maxCnt) {
            particle->dataCnt = 0;
        }
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Shows the first free particle slot of the model of group index, positioned at the group model. */
void fn_1_1738(s16 index)
{
    HU3D_MODEL *hu;
    ResultModel *model = &lbl_1_bss_284C[index];
    HU3D_PARTICLE *particle;
    Vec pos;
    s16 i;

    for (i = 0; i < 4; i++) {
        hu = &Hu3DData[lbl_1_bss_25F8[i]];
        particle = hu->hookData;
        if (particle->dataCnt == 0) {
            particle->dataCnt = 1;
            break;
        }
    }
    if (i != 0x100) {
        Hu3DModelPosGet(model->model, &pos);
        Hu3DModelPosSetV(lbl_1_bss_25F8[i], &pos);
        Hu3DModelAttrReset(lbl_1_bss_25F8[i], 1);
    }
}

/* Particle hook of the second particle model (fn_1_2070): small sparkles. State 1 resets the slots,
 * state 2 spawns each fresh slot with a random burst vector (vel), lifetime (accel.y), fall (accel.z)
 * and scale, then eases position (sine plus cosine fall) and alpha (fade out) over the lifetime. When
 * every slot is done (time == 2) the model goes idle (dataCnt = 0). */
void fn_1_1844(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s16 i;
    float fall, speed;

    if (particle->dataCnt == 1) {
        for (i = 0, data = particle->data; i < particle->maxCnt; i++, data++) {
            data->time = 0;
        }
        particle->dataCnt = 2;
    }
    if (particle->dataCnt == 2) {
        for (i = 0, data = particle->data; i < particle->maxCnt; i++, data++) {
            if (data->time == 0) {
                data->time = 1;
                data->vel.x = sin(M_PI * (360.0f * frandf()) / 180.0) * (10.0f + 10.0f * frandf());
                data->vel.y = cos(M_PI * (360.0f * frandf()) / 180.0) * (10.0f + 10.0f * frandf());
                data->vel.z = 0.0f;
                data->accel.x = 0.0f;
                data->accel.y = 30.0f + 10.0f * frandf();
                data->accel.z = -(40.0f * frandf());
                data->scale = 5.0f;
                data->pos.x = 10.0f * frandf() - 5.0f;
                data->pos.y = 10.0f * frandf() - 5.0f;
                data->pos.z = 0.0f;
                data->zRot = 360.0f * frandf();
                data->color.r = 0xFF;
                data->color.g = 0xFF;
                data->color.b = frandmod(0x88);
                data->color.a = 0xFF;
            } else {
                fall = fn_1_408(0.0f, data->accel.z, data->accel.x, data->accel.y);
                data->pos.x = fn_1_168(0.0f, data->vel.x, data->accel.x, data->accel.y);
                data->pos.y = fall + fn_1_168(0.0f, data->vel.y, data->accel.x, data->accel.y);
                data->pos.z = 0.0f;
                data->scale = 1.0f + 6.0f * frandf();
                data->color.a = fn_1_168(255.0f, 0.0f, data->accel.x, data->accel.y);
                if ((data->accel.x += 1.0f) > data->accel.y) {
                    data->time = 2;
                    data->scale = 0.0f;
                    data->color.a = 0;
                }
            }
        }
        for (i = 0, data = particle->data; i < particle->maxCnt; i++, data++) {
            if (data->time != 2) {
                break;
            }
        }
        if (i == particle->maxCnt) {
            particle->dataCnt = 0;
        }
    }
    DCFlushRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Same as fn_1_1738 for the particle slots from 4 on, at the given position. */
void fn_1_1F8C(Vec *pos)
{
    HU3D_MODEL *hu;
    HU3D_PARTICLE *particle;
    s16 i;

    for (i = 4; i < 0x100; i++) {
        hu = &Hu3DData[lbl_1_bss_25F8[i]];
        particle = hu->hookData;
        if (particle->dataCnt == 0) {
            particle->dataCnt = 1;
            break;
        }
    }
    if (i != 0x100) {
        Hu3DModelPosSetV(lbl_1_bss_25F8[i], pos);
        Hu3DModelAttrReset(lbl_1_bss_25F8[i], 1);
    }
}

HUWINID lbl_1_data_82 = -1; /* message window id (fn_1_2348 creates it, fn_1_9BA8 and fn_1_99F8 kill it) */
float lbl_1_data_84[2][3] = { { 0.05f, 0.0f, 0.0f }, { 0.0f, 0.05f, 0.0f } }; /* indirect texture matrix (fn_1_239C) */
/* Particle object: reads the two particle anims and creates the particle models of the slot table
 * lbl_1_bss_25F8 (4 with 32 particles driven by fn_1_1154, then 252 with 8 particles driven by
 * fn_1_1844), all hidden on the 7th layer with additive blending, then ends its objFunc. */
void fn_1_2070(OMOBJ *obj)
{
    s16 i;
    s16 model;

    lbl_1_bss_25F0[0] = HuSprAnimRead(HuDataSelHeapReadNum(0xE20025, 0x10000000, 2));
    lbl_1_bss_25F0[1] = HuSprAnimRead(HuDataSelHeapReadNum(0xE20026, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        model = Hu3DParticleCreate(lbl_1_bss_25F0[0], 32);
        lbl_1_bss_25F8[i] = model;
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(model, 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(model, 7);
        Hu3DParticleHookSet(model, fn_1_1154);
        Hu3DParticleBlendModeSet(model, 1);
        Hu3DModelAttrSet(model, 1);
    }
    for (i = 4; i < 0x100; i++) {
        model = Hu3DParticleCreate(lbl_1_bss_25F0[1], 8);
        lbl_1_bss_25F8[i] = model;
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(model, 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(model, 7);
        Hu3DParticleHookSet(model, fn_1_1844);
        Hu3DParticleBlendModeSet(model, 1);
        Hu3DModelAttrSet(model, 1);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Opens the bottom message window with message 2 of data 2. */
void fn_1_22AC(void)
{
    HuWinPriSet(lbl_1_data_82, 5);
    HuWinBGTPLvlSet(lbl_1_data_82, 0.0f);
    HuWinDispOn(lbl_1_data_82);
    HuWinAttrSet(lbl_1_data_82, 0x800);
    HuWinMesSet(lbl_1_data_82, 0x20002);
    HuWinMesSpeedSet(lbl_1_data_82, 0);
}

/* Creates the bottom message window frame (id kept in data_82). */
void fn_1_2348(void)
{
    lbl_1_data_82 = HuWinExCreateFrame(16.0f, 408.0f, 0x220, 0x20, -1, 0);
}

/* Material hook of the backdrop: copies the framebuffer to a texture and sets up a projected, bump
 * warped reflection (scrolling indirect texture) as TEV stage 0. */
void fn_1_239C(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    Mtx modelMtx;
    Mtx texMtx;
    Mtx invCameraMtx;
    Mtx projMtx;
    HU3D_CAMERA *camera = &Hu3DCamera[Hu3DCameraNo];

    Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, 0, lbl_1_bss_44);
    GXPixModeSync();
    Hu3DTexLoad(lbl_1_bss_44, 640, 480, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, 1, GX_TEXMAP0);
    HuSprTexLoad(lbl_1_bss_48, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(lbl_1_bss_4C, 0, GX_TEXMAP2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    C_MTXLightPerspective(projMtx, camera->fov, camera->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXInverse(Hu3DCameraMtx, invCameraMtx);
    PSMTXConcat(invCameraMtx, drawObj->matrix, modelMtx);
    PSMTXConcat(projMtx, Hu3DCameraMtx, texMtx);
    PSMTXConcat(texMtx, modelMtx, texMtx);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX3x4);
    GXSetNumTexGens(2);
    GXSetNumTevStages(1);
    GXSetNumIndStages(1);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    PSMTXIdentity(texMtx);
    mtxTransCat(texMtx, lbl_1_bss_50, lbl_1_bss_54, 0.0f);
    lbl_1_bss_50 += 0.0005f;
    lbl_1_bss_54 += 0.0005f;
    mtxScaleCat(texMtx, 0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetIndTexMtx(GX_ITM_0, lbl_1_data_84, -1);
}

/* Floats the two backdrop models in sine loops (periods are random, 720 to 1439 frames). */
void fn_1_2738(OMOBJ *obj)
{
    float y = fn_1_32C(0.0f, 100.0f, obj->work[0], obj->work[2]);
    float x = fn_1_32C(0.0f, 100.0f, obj->work[1], obj->work[3]);

    Hu3DModelPosSet(obj->mdlId[0], x, y, -1000.0f);
    Hu3DModelPosSet(obj->mdlId[1], x, y, -1100.0f);
    if (++obj->work[0] > obj->work[2]) {
        obj->work[0] = 0;
        obj->work[2] = frandmod(720) + 720;
    }
    if (++obj->work[1] > obj->work[3]) {
        obj->work[1] = 0;
        obj->work[3] = frandmod(720) + 720;
    }
}

/* Object bss_20 setup (background): loads the three backdrop models of the data dir, the bump and
 * reflection sprite anim, the framebuffer copy buffer, and installs fn_1_239C / fn_1_2738. */
void fn_1_2A58(OMOBJ *obj)
{
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20000, 0x10000000, 2));
    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20001, 0x10000000, 2));
    obj->mdlId[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20002, 0x10000000, 2));
    obj->mtnId[1] = Hu3DMotionIDGet(obj->mdlId[1]);
    Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, -1000.0f);
    Hu3DModelPosSet(obj->mdlId[1], 0.0f, 0.0f, -1100.0f);
    Hu3DModelPosSet(obj->mdlId[2], 0.0f, 0.0f, -3000.0f);
    Hu3DMotionShiftSet(obj->mdlId[1], obj->mtnId[1], 0.0f, 0.0f, 0x40000001);
    lbl_1_bss_48 = HuSprAnimRead(HuDataSelHeapReadNum(0xE2000A, 0x10000000, 2));
    lbl_1_bss_4C = HuSprAnimRead(HuDataSelHeapReadNum(0xE2000A, 0x10000000, 2));
    lbl_1_bss_44 = HuMemDirectMallocNum(2, GXGetTexBufferSize(640, 480, GX_TF_RGB565, 0, 0), 0x10000000);
    Hu3DModelLayerSet(obj->mdlId[0], 3);
    Hu3DModelLayerSet(obj->mdlId[1], 2);
    Hu3DModelLayerSet(obj->mdlId[2], 2);
    Hu3DModelScaleSet(obj->mdlId[0], 2.0f, 2.0f, 2.0f);
    Hu3DModelScaleSet(obj->mdlId[1], 2.0f, 2.0f, 2.0f);
    Hu3DModelScaleSet(obj->mdlId[2], 3.0f, 3.0f, 3.0f);
    obj->work[0] = frandmod(720) + 720;
    obj->work[1] = frandmod(720) + 720;
    obj->work[2] = frandmod(720) + 720;
    obj->work[3] = frandmod(720) + 720;
    Hu3DModelMatHookSet(obj->mdlId[0], fn_1_239C);
    obj->objFunc = fn_1_2738;
    omSetStatBit(obj, 0x100);
}

/* Sprite object setup: two sprites in a group (one at the top, one at the bottom), drawn on layer 0x40. */
void fn_1_2D5C(OMOBJ *obj)
{
    HUSPR_GROUPID grp;
    HUSPRID sprId;
    ANIMDATA *anim;

    grp = HuSprGrpCreate(20);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE2000B, 0x10000000, 2));
    sprId = HuSprCreate(anim, 110, 0);
    HuSprGrpMemberSet(grp, 0, sprId);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE2000C, 0x10000000, 2));
    sprId = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grp, 1, sprId);
    HuSprPosSet(grp, 0, -123.0f, -1.0f);
    HuSprPosSet(grp, 1, 0.0f, 0.0f);
    HuSprGrpPosSet(grp, 157.0f, 60.0f);
    HuSprGrpDrawNoSet(grp, 0x40);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Main sprite object, TURN n/m counter: builds a sprite group with the turn number (members 0, 1) and the
 * turn maximum (members 2, 3) as digit banks plus a frame sprite (member 4), then ends its own objFunc. */
void fn_1_2EB0(OMOBJ *obj)
{
    s16 turn;
    s16 max;
    s16 grp;
    s16 spr;
    ANIMDATA *anim;
    s16 digit;
    s16 i;

    turn = GwSystem.turnNo - 1;
    max = GwSystem.turnMax;
    if (turn <= 1) {
        turn = 1;
    }
    if (turn >= 99) {
        turn = 99;
    }
    if (max <= 1) {
        max = 1;
    }
    if (max >= 99) {
        max = 99;
    }
    OSReport("# --------------------------------------------------\n");
    OSReport("# TURN (%2d/%2d)\n", turn, max);
    OSReport("# --------------------------------------------------\n");
    grp = HuSprGrpCreate(20);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE2001F, 0x10000000, 2));
    spr = HuSprCreate(anim, 110, 0);
    HuSprGrpMemberSet(grp, 4, spr);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE20020, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        spr = HuSprCreate(anim, 110, 0);
        HuSprGrpMemberSet(grp, i, spr);
        HuSprScaleSet(grp, i, 1.0f, 1.25f);
    }
    HuSprPosSet(grp, 0, 15.0f, 0.0f);
    HuSprPosSet(grp, 1, 41.0f, 0.0f);
    HuSprPosSet(grp, 2, 90.0f, 0.0f);
    HuSprPosSet(grp, 3, 116.0f, 0.0f);
    HuSprGrpPosSet(grp, 433.0f, 60.0f);
    digit = turn / 10;
    HuSprBankSet(grp, 0, digit);
    if (digit == 0) {
        HuSprAttrSet(grp, 0, 4);
    }
    digit = turn % 10;
    HuSprBankSet(grp, 1, digit);
    digit = max / 10;
    HuSprBankSet(grp, 2, digit);
    if (digit == 0) {
        HuSprAttrSet(grp, 2, 4);
    }
    digit = max % 10;
    HuSprBankSet(grp, 3, digit);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Shows one of the two models of group grp: arg1 shows the first (motion at 0, paused), arg2 the second. */
void fn_1_320C(s16 grp, s16 arg1, s16 arg2)
{
    if (lbl_1_bss_294C[grp].add0 == 0) {
        Hu3DModelAttrSet(lbl_1_bss_284C[grp].model, 1);
        Hu3DModelAttrSet(lbl_1_bss_284C[grp].model2, 1);
    } else if (arg1 == 1) {
        Hu3DModelAttrReset(lbl_1_bss_284C[grp].model, 1);
        Hu3DModelAttrSet(lbl_1_bss_284C[grp].model2, 1);
        Hu3DMotionTimeSet(lbl_1_bss_284C[grp].model, 0.0f);
        Hu3DModelAttrReset(lbl_1_bss_284C[grp].model, HU3D_MOTATTR_PAUSE);
    } else if (arg2 == 1) {
        Hu3DModelAttrSet(lbl_1_bss_284C[grp].model, 1);
        Hu3DModelAttrReset(lbl_1_bss_284C[grp].model2, 1);
        Hu3DMotionTimeSet(lbl_1_bss_284C[grp].model2, 0.0f);
        Hu3DModelAttrReset(lbl_1_bss_284C[grp].model2, HU3D_MOTATTR_PAUSE);
    }
}

/* Scales both models of group grp by (15 + arg) / 125, arg clamped to 10..50 and the scale to 0.2..0.5. */
void fn_1_33D4(s16 grp, s16 arg)
{
    float scale = 0.0f;

    if (arg >= 50) {
        arg = 50;
    }
    if (arg <= 10) {
        arg = 10;
    }
    scale = arg;
    scale = (15.0f + arg) / 125.0f;
    if (scale >= 0.5f) {
        scale = 0.5f;
    }
    if (scale <= 0.2f) {
        scale = 0.2f;
    }
    Hu3DModelScaleSet(lbl_1_bss_284C[grp].model, scale, scale, scale);
    Hu3DModelScaleSet(lbl_1_bss_284C[grp].model2, scale, scale, scale);
}

/* Per frame, first half of the main sprite object: shows the star count (members 8..10) and the coin
 * count (members 11..13) of every group as digit banks; leading zeros are hidden. */
void fn_1_354C(OMOBJ *obj)
{
    s16 count = 4;
    s16 i;
    HUSPR_GROUPID grp;
    s16 value;
    s16 hundreds;
    s16 tens;
    s16 ones;

    if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
        count = 2;
    } else {
        count = 4;
    }
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E8[i];
        HuSprAttrReset(grp, 8, 4);
        HuSprAttrReset(grp, 9, 4);
        HuSprAttrReset(grp, 10, 4);
        HuSprAttrReset(grp, 11, 4);
        HuSprAttrReset(grp, 12, 4);
        HuSprAttrReset(grp, 13, 4);
        value = lbl_1_bss_294C[i].star;
        hundreds = value / 100;
        if (hundreds == 0) {
            HuSprBankSet(grp, 8, 11);
        } else {
            HuSprBankSet(grp, 8, hundreds);
        }
        value = lbl_1_bss_294C[i].star - hundreds * 100;
        tens = value / 10;
        if (hundreds == 0 && tens == 0) {
            HuSprAttrSet(grp, 9, 4);
        } else {
            HuSprBankSet(grp, 9, tens);
        }
        value = lbl_1_bss_294C[i].star;
        ones = value % 10;
        HuSprBankSet(grp, 10, ones);
        value = lbl_1_bss_294C[i].coin;
        hundreds = value / 100;
        if (hundreds == 0) {
            HuSprBankSet(grp, 11, 11);
        } else {
            HuSprBankSet(grp, 11, hundreds);
        }
        value = lbl_1_bss_294C[i].coin - hundreds * 100;
        tens = value / 10;
        if (hundreds == 0 && tens == 0) {
            HuSprAttrSet(grp, 12, 4);
        } else {
            HuSprBankSet(grp, 12, tens);
        }
        value = lbl_1_bss_294C[i].coin;
        ones = value % 10;
        HuSprBankSet(grp, 13, ones);
    }
}

/* Half sine bob that starts and ends at start. */
static inline float ResultBobEase(float start, float end, float time, float duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* Per frame, second half of the main sprite object: for every group in use, moves its window and
 * 3D models (rank, character, coin and star models) to the sprite group's screen position via
 * Hu3D2Dto3D, spins two models, bobs the rank sprite with a sine and eases its scale and TPLvl. */
void fn_1_3890(OMOBJ *obj)
{
    Vec offs[6] = {
        { 368.0f, 0.0f, 0.0f },
        { 478.0f, 0.0f, 0.0f },
        { 204.0f, -40.0f, 0.0f },
        { 179.0f, -40.0f, 0.0f },
        { 229.0f, -40.0f, 0.0f },
        { 302.0f, 0.0f, 0.0f },
    };
    Vec base;
    Vec pos;
    Vec out;
    ResultModel *model = NULL;
    s16 i;
    HUSPR_GROUP *grp;
    s16 spr;
    float yScaled;

    for (i = 0, model = lbl_1_bss_284C; i < 4; i++, model++) {
        if (model->unk0 == 0) {
            continue;
        }
        spr = model->spr;
        grp = &HuSprGrpData[spr];
        base.x = grp->pos.x;
        base.y = grp->pos.y;
        base.z = 0.0f;
        if (model->win != -1) {
            pos.x = 576.0f + base.x - 16.0f - 210.0f;
            pos.y = 1.0f + (base.y - 38.0f - 12.0f);
            HuWinPosSet(lbl_1_bss_284C[i].win, pos.x, pos.y);
        }
        pos.x = base.x + offs[0].x;
        pos.y = base.y + offs[0].y;
        pos.z = 1000.0f;
        Hu3D2Dto3D(&pos, 1, &out);
        Hu3DModelPosSetV(model->unk6, &out);
        Hu3DModelScaleSet(model->unk6, 0.5f, 0.5f, 0.5f);
        pos.x = base.x + offs[1].x;
        pos.y = base.y + offs[1].y;
        pos.z = 1000.0f;
        Hu3D2Dto3D(&pos, 1, &out);
        Hu3DModelPosSetV(model->unk8, &out);
        Hu3DModelScaleSet(model->unk8, 0.4f, 0.4f, 0.4f);
        pos.x = base.x + offs[5].x;
        pos.y = 20.0f + (base.y + offs[5].y);
        pos.z = 1000.0f;
        Hu3D2Dto3D(&pos, 1, &out);
        out.y += model->unk24;
        Hu3DModelPosSetV(model->model, &out);
        Hu3DModelPosSetV(model->model2, &out);
        if (lbl_1_bss_3A == 0) {
            pos.x = base.x + offs[2].x;
            pos.y = base.y + offs[2].y;
            pos.z = 1000.0f;
            Hu3D2Dto3D(&pos, 1, &out);
            Hu3DModelPosSetV(model->unkA, &out);
            Hu3DModelScaleSet(model->unkA, 0.3f, 0.3f, 0.3f);
        } else {
            pos.x = base.x + offs[3].x;
            pos.y = base.y + offs[3].y;
            pos.z = 1000.0f;
            Hu3D2Dto3D(&pos, 1, &out);
            Hu3DModelPosSetV(model->unkA, &out);
            pos.x = base.x + offs[4].x;
            pos.y = base.y + offs[4].y;
            pos.z = 1000.0f;
            Hu3D2Dto3D(&pos, 1, &out);
            Hu3DModelPosSetV(model->unkC, &out);
        }
        Hu3DModelRotGet(model->unk6, &base);
        base.y += model->unk1C;
        if (base.y > 360.0f) {
            base.y -= 360.0f;
        }
        Hu3DModelRotSetV(model->unk6, &base);
        Hu3DModelRotGet(model->unk8, &base);
        base.y += model->unk20;
        if (base.y > 360.0f) {
            base.y -= 360.0f;
        }
        Hu3DModelRotSetV(model->unk8, &base);
        if (model->time != 0) {
            yScaled = ResultBobEase(0.0f, 10.0f, obj->work[0], 20.0f);
            yScaled *= model->time;
            if (model->time == 1) {
                HuSprPosSet(model->spr, 7, 64.0f, yScaled);
            } else {
                HuSprPosSet(model->spr, 7, 64.0f, yScaled);
            }
        }
        model->unk14 = fn_1_9C(5, model->unk14, 1.0f);
        model->unk18 = fn_1_9C(5, model->unk18, 1.0f);
        HuSprScaleSet(model->spr, 6, model->unk14, model->unk14);
        HuSprTPLvlSet(model->spr, 6, model->unk18);
    }
    if (++obj->work[0] > 20) {
        obj->work[0] -= 20;
    }
}

/* Per frame body of the main sprite object: runs the two update halves. */
void fn_1_3FFC(OMOBJ *obj)
{
    fn_1_354C(obj);
    fn_1_3890(obj);
}

/* One sprite of the per group sprite set: data number, member slot and priority. */
typedef struct ResultSprDef_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 member;
    /* 0x08 */ s32 prio;
} ResultSprDef; /* size 0xC */

/* Data numbers of the 12 sprite files read for the result sprites (dir 0xE2, files 0xE..0x19). */
u32 lbl_1_data_B0[12] = {
    0xE2000E, 0xE2000F, 0xE20010, 0xE20011, 0xE20012, 0xE20013,
    0xE20014, 0xE20015, 0xE20016, 0xE20017, 0xE20018, 0xE20019,
};
/* Player rank colors (RGBA). */
u8 lbl_1_data_E0[4][4] = {
    { 0xE5, 0x1E, 0x46, 0xFF }, { 0x0F, 0x25, 0xED, 0xFF }, { 0x03, 0x7F, 0x3C, 0xFF }, { 0xDF, 0xD5, 0x25, 0xFF },
};
/* Sprite group home positions for the four ranks. */
Vec lbl_1_data_F0[4] = {
    { 0.0f, 152.0f, 0.0f }, { 0.0f, 232.0f, 0.0f }, { 0.0f, 312.0f, 0.0f }, { 0.0f, 392.0f, 0.0f },
};
/* Init of the main sprite object: per display group builds the sprite group (rank frame, character
 * portraits, number digits, rank sprite), the group window in team modes, and the 24 Hu3D models
 * (per group: 6 models, see ResultModel), then installs fn_1_3FFC as the per frame function. */
void fn_1_4034(OMOBJ *obj)
{
    s16 count = 4;
    ResultSprDef sprTbl[8] = {
        { 0xE2000D, 0, 9 }, { 0xE2000D, 1, 9 }, { 0, 2, 6 }, { 0xE2001E, 3, 3 },
        { 0, 4, 6 },        { 0xE2001E, 5, 3 }, { 0xE20021, 6, 0 }, { 0xE20022, 7, 0 },
    };
    s16 i;
    s16 j;
    HUSPR_GROUPID grp;
    s16 add;
    HUSPRID spr;
    ANIMDATA *anim;
    HUWIN *win;
    float scale;

    if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
        count = 2;
    } else {
        count = 4;
    }
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E8[i] = HuSprGrpCreate(20);
        j = lbl_1_bss_294C[i].chr0;
        if (lbl_1_bss_294C[i].chr0 == -1) {
            j = 0;
        }
        sprTbl[2].dataNum = lbl_1_data_B0[j];
        j = lbl_1_bss_294C[i].chr1;
        if (lbl_1_bss_294C[i].chr1 == -1) {
            j = 0;
        }
        sprTbl[4].dataNum = lbl_1_data_B0[j];
        for (j = 0; j < 8; j++) {
            anim = HuSprAnimRead(HuDataSelHeapReadNum(sprTbl[j].dataNum, 0x10000000, 2));
            spr = HuSprCreate(anim, sprTbl[j].prio, 0);
            HuSprGrpMemberSet(grp, sprTbl[j].member, spr);
        }
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE20024, 0x10000000, 2));
        for (j = 8; j < 14; j++) {
            spr = HuSprCreate(anim, 0, 0);
            HuSprGrpMemberSet(grp, j, spr);
        }
        j = lbl_1_bss_294C[i].grp;
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE2001A + j, 0x10000000, 2));
        spr = HuSprCreate(anim, 0, 0);
        HuSprGrpMemberSet(grp, 14, spr);
    }
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E8[i];
        j = lbl_1_bss_294C[i].grp;
        HuSprColorSet(grp, 0, lbl_1_data_E0[i][0], lbl_1_data_E0[i][1], lbl_1_data_E0[i][2]);
        HuSprColorSet(grp, 1, lbl_1_data_E0[i][0], lbl_1_data_E0[i][1], lbl_1_data_E0[i][2]);
        HuSprPosSet(grp, 0, 384.0f, 0.0f);
        HuSprPosSet(grp, 1, 622.0f, -38.0f);
        HuSprPosSet(grp, 14, 328.0f, -38.0f);
        HuSprPosSet(grp, 2, 204.0f, -24.0f);
        HuSprPosSet(grp, 3, 204.0f, 12.0f);
        HuSprPosSet(grp, 4, 204.0f, -24.0f);
        HuSprPosSet(grp, 5, 204.0f, 12.0f);
        if (lbl_1_bss_3A == RESULT_MODE_SOLO) {
            HuSprAttrSet(grp, 1, 4);
            HuSprAttrSet(grp, 4, 4);
            HuSprAttrSet(grp, 5, 4);
            HuSprAttrSet(grp, 14, 4);
            if (lbl_1_bss_294C[i].com0 == 0) {
                HuSprAttrSet(grp, 3, 4);
            }
        } else {
            HuSprPosSet(grp, 2, 179.0f, -24.0f);
            HuSprPosSet(grp, 3, 179.0f, 12.0f);
            HuSprPosSet(grp, 4, 229.0f, -24.0f);
            HuSprPosSet(grp, 5, 229.0f, 12.0f);
            if (lbl_1_bss_294C[i].com0 == 0) {
                HuSprAttrSet(grp, 3, 4);
            }
            if (lbl_1_bss_294C[i].com1 == 0) {
                HuSprAttrSet(grp, 5, 4);
            }
        }
        HuSprPosSet(grp, 6, 112.0f, -12.0f);
        HuSprBankSet(grp, 6, lbl_1_bss_294C[i].fr);
        HuSprPosSet(grp, 7, 96.0f, -12.0f);
        HuSprScaleSet(grp, 7, 0.8f, 0.8f);
        HuSprAttrSet(grp, 7, 4);
        HuSprPosSet(grp, 8, 400.0f, 0.0f);
        HuSprPosSet(grp, 9, 420.0f, 0.0f);
        HuSprPosSet(grp, 10, 440.0f, 0.0f);
        HuSprPosSet(grp, 11, 510.0f, 0.0f);
        HuSprPosSet(grp, 12, 530.0f, 0.0f);
        HuSprPosSet(grp, 13, 550.0f, 0.0f);
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_294C[i].win = -1;
        lbl_1_bss_294C[i].unk1C = -1;
    }
    if (lbl_1_bss_3A != RESULT_MODE_SOLO) {
        for (i = 0; i < count; i++) {
            lbl_1_bss_294C[i].win = HuWinExCreateFrame(0.0f, 0.0f, 320, 32, -1, 0);
            HuWinPriSet(lbl_1_bss_294C[i].win, 5);
            HuWinBGTPLvlSet(lbl_1_bss_294C[i].win, 0.0f);
            lbl_1_bss_294C[i].unk1C = fn_1_1148(lbl_1_bss_294C[i].grp);
            HuWinDispOn(lbl_1_bss_294C[i].win);
            HuWinMesSet(lbl_1_bss_294C[i].win, lbl_1_bss_294C[i].unk1C);
            HuWinMesSpeedSet(lbl_1_bss_294C[i].win, 0);
            HuWinDrawNoSet(lbl_1_bss_294C[i].win, 0x40);
            win = &winData[lbl_1_bss_294C[i].win];
            win->mesRectX = 0;
            win->mesRectY = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20005, 0x10000000, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 6);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
    }
    for (i = 4; i < 8; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20004, 0x10000000, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 6);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
    }
    for (i = 8; i < 16; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20003, 0x10000000, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 6);
        Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
    }
    for (i = 16; i < 20; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20008, 0x10000000, 2));
        obj->mdlId[i + 4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20007, 0x10000000, 2));
        Hu3DModelLayerSet(obj->mdlId[i], 6);
        Hu3DModelLayerSet(obj->mdlId[i + 4], 6);
        Hu3DModelAttrSet(obj->mdlId[i], 0x40000002);
        Hu3DModelAttrSet(obj->mdlId[i + 4], 0x40000002);
        Hu3DMotionTimeSet(obj->mdlId[i], Hu3DMotionMaxTimeGet(obj->mdlId[i]));
    }
    for (i = 0; i < 24; i++) {
        Hu3DModelAttrSet(obj->mdlId[i], 1);
        if (i < 8) {
            Hu3DModelRotSet(obj->mdlId[i], 0.0f, 360.0f * frandf(), 0.0f);
        }
    }
    for (i = 0; i < 4; i++) {
        if (i >= count) {
            lbl_1_bss_284C[i].unk0 = 0;
            continue;
        }
        j = lbl_1_bss_294C[i].fp;
        if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
            j++;
        }
        lbl_1_bss_284C[i].unk0 = 1;
        lbl_1_bss_284C[i].spr = lbl_1_bss_25E8[i];
        lbl_1_bss_284C[i].unk6 = obj->mdlId[i];
        lbl_1_bss_284C[i].unk8 = obj->mdlId[i + 4];
        lbl_1_bss_284C[i].unkA = obj->mdlId[i + 8];
        lbl_1_bss_284C[i].unkC = obj->mdlId[i + 12];
        lbl_1_bss_284C[i].model = obj->mdlId[i + 16];
        lbl_1_bss_284C[i].model2 = obj->mdlId[i + 20];
        Hu3DModelRotSet(lbl_1_bss_284C[i].unkA, (3 - j) * 4 + 2, 0.0f, 0.0f);
        Hu3DModelRotSet(lbl_1_bss_284C[i].unkC, (3 - j) * 4 + 2, 0.0f, 0.0f);
        Hu3DModelRotSet(lbl_1_bss_284C[i].model, (3 - j) * 4 + 2, 0.0f, 0.0f);
        Hu3DModelRotSet(lbl_1_bss_284C[i].model2, (3 - j) * 4 + 2, 0.0f, 0.0f);
        lbl_1_bss_284C[i].win = lbl_1_bss_294C[i].win;
        lbl_1_bss_284C[i].unk14 = 1.0f;
        lbl_1_bss_284C[i].unk18 = 1.0f;
        lbl_1_bss_284C[i].unk1C = 1.0f;
        lbl_1_bss_284C[i].unk20 = 1.0f;
        lbl_1_bss_284C[i].time = 0;
        lbl_1_bss_284C[i].unk24 = 500.0f;
        Hu3DModelAttrReset(lbl_1_bss_284C[i].unk6, 1);
        Hu3DModelAttrReset(lbl_1_bss_284C[i].unk8, 1);
        if (lbl_1_bss_38 == 1) {
            add = lbl_1_bss_294C[i].add0;
            scale = 0.0f;
            if (add >= 50) {
                add = 50;
            }
            if (add <= 10) {
                add = 10;
            }
            scale = add;
            scale = (15.0f + add) / 125.0f;
            if (scale >= 0.5f) {
                scale = 0.5f;
            }
            if (scale <= 0.2f) {
                scale = 0.2f;
            }
            Hu3DModelScaleSet(lbl_1_bss_284C[i].model, scale, scale, scale);
            Hu3DModelScaleSet(lbl_1_bss_284C[i].model2, scale, scale, scale);
            Hu3DModelAttrReset(lbl_1_bss_284C[i].model, 1);
        }
        if (lbl_1_bss_294C[i].fr > lbl_1_bss_294C[i].tr) {
            lbl_1_bss_284C[i].time = -1;
            HuSprBankSet(lbl_1_bss_284C[i].spr, 7, 0);
        }
        if (lbl_1_bss_294C[i].fr < lbl_1_bss_294C[i].tr) {
            lbl_1_bss_284C[i].time = 1;
            HuSprBankSet(lbl_1_bss_284C[i].spr, 7, 1);
        }
    }
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E8[i];
        j = lbl_1_bss_294C[i].fp;
        if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
            j++;
        }
        HuSprGrpDrawNoSet(grp, 0x40);
        HuSprGrpPosSet(grp, lbl_1_data_F0[j].x, lbl_1_data_F0[j].y);
    }
    obj->objFunc = fn_1_3FFC;
    omSetStatBit(obj, 0x100);
}

/* Per frame body of the bss_30 sprite object: shows the coin award (add0) of every group as three
 * digit banks (members 1..3); leading zeros are hidden. */
void fn_1_55D4(OMOBJ *obj)
{
    s16 count = 4;
    s16 i;
    HUSPR_GROUPID grp;
    s16 value;
    s16 hundreds;
    s16 tens;
    s16 ones;

    if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
        count = 2;
    } else {
        count = 4;
    }
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E0[i];
        HuSprAttrReset(grp, 1, 4);
        HuSprAttrReset(grp, 2, 4);
        HuSprAttrReset(grp, 3, 4);
        value = lbl_1_bss_294C[i].add0;
        hundreds = value / 100;
        if (hundreds == 0) {
            HuSprBankSet(grp, 1, 10);
        } else {
            HuSprBankSet(grp, 1, hundreds);
        }
        value = lbl_1_bss_294C[i].add0 - hundreds * 100;
        tens = value / 10;
        if (hundreds == 0 && tens == 0) {
            HuSprAttrSet(grp, 2, 4);
        } else {
            HuSprBankSet(grp, 2, tens);
        }
        value = lbl_1_bss_294C[i].add0;
        ones = value % 10;
        HuSprBankSet(grp, 3, ones);
    }
}
/* Sprite object setup (bss_30): one sprite group per display group, a frame sprite (anim 0x23) and
 * three digit sprites (anim 0x24) for the coin award, placed beside the group's rank row. */
void fn_1_57B8(OMOBJ *obj)
{
    s16 count = 4;
    HUSPR_GROUPID grp;
    HUSPRID sprId;
    ANIMDATA *anim;
    s16 i;
    s16 j;

    if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
        count = 2;
    } else {
        count = 4;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE20023, 0x10000000, 2));
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E0[i] = HuSprGrpCreate(20);
        sprId = HuSprCreate(anim, 1, 0);
        HuSprGrpMemberSet(grp, 0, sprId);
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xE20024, 0x10000000, 2));
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E0[i];
        for (j = 1; j < 4; j++) {
            sprId = HuSprCreate(anim, 0, 0);
            HuSprGrpMemberSet(grp, j, sprId);
        }
    }
    for (i = 0; i < count; i++) {
        grp = lbl_1_bss_25E0[i];
        j = lbl_1_bss_294C[i].fp;
        if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
            j++;
        }
        HuSprPosSet(grp, 1, 10.0f, -26.0f);
        HuSprPosSet(grp, 2, 26.0f, -26.0f);
        HuSprPosSet(grp, 3, 42.0f, -26.0f);
        HuSprGrpPosSet(grp, 270.0f, lbl_1_data_F0[j].y - 4.0f);
        HuSprGrpScaleSet(grp, 0.0f, 0.0f);
    }
    obj->objFunc = fn_1_55D4;
    omSetStatBit(obj, 0x100);
}

/* Spawns one piece of confetti of kind arg (1 or 2) at the first free slot of the confetti table,
 * around the model of display group index; does nothing if bss_38 is 0 or the table is full. */
void fn_1_5A5C(s16 index, s16 arg)
{
    ResultModel *model = &lbl_1_bss_284C[index];
    ResultConfetti *conf;
    Vec pos;
    s16 i;

    if (lbl_1_bss_38 == 0) {
        return;
    }
    for (i = 0, conf = lbl_1_bss_60; i < 200; i++, conf++) {
        if (conf->state == 0) {
            break;
        }
    }
    if (i == 200) {
        return;
    }
    conf->state = arg;
    conf->grp = index;
    conf->time = 0;
    conf->life = 45 + frandmod(15);
    pos.x = 360.0f * frandf();
    pos.y = 360.0f * frandf();
    pos.z = 360.0f * frandf();
    Hu3DModelRotSetV(conf->model, &pos);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    Hu3DModelScaleSetV(conf->model, &pos);
    if (arg == 2) {
        Hu3DModelPosGet(model->model, &pos);
        pos.y += 500.0f;
        Hu3DModelPosSetV(conf->model, &pos);
        conf->pos.x = pos.x;
        conf->pos.y = pos.y;
        conf->pos.z = pos.z;
        conf->pos.x = conf->target.x = pos.x + (i % 3 * 25 - 25);
        conf->pos.z = conf->target.z = pos.z + (50.0f * frandf() - 25.0f);
        Hu3DModelPosGet(model->model, &pos);
        conf->target.y = pos.y;
        conf->spin.x = 0.0f;
        conf->spin.y = 0.0f;
        conf->spin.z = 0.0f;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        Hu3DModelRotSetV(conf->model, &pos);
    } else {
        Hu3DModelPosGet(model->model, &pos);
        Hu3DModelPosSetV(conf->model, &pos);
        conf->pos.x = pos.x;
        conf->pos.y = pos.y;
        conf->pos.z = pos.z;
        conf->target.x = pos.x + (200.0f * frandf() - 100.0f);
        conf->target.y = 75.0f + pos.y;
        conf->target.z = pos.z + (200.0f * frandf() - 100.0f);
        conf->spin.x = 6.0f * frandf() - 3.0f;
        conf->spin.y = 6.0f * frandf() - 3.0f;
        conf->spin.z = 6.0f * frandf() - 3.0f;
    }
}

/* Per frame update of the confetti table: each live piece eases along its path, spins, scales
 * in and fades out, then drops a particle burst and is released. */
void fn_1_5E30(OMOBJ *obj)
{
    ResultConfetti *conf;
    Vec pos;
    float scale;
    s16 i;

    if (lbl_1_bss_38 == 0) {
        obj->objFunc = NULL;
        return;
    }
    for (i = 0, conf = lbl_1_bss_60; i < 200; i++, conf++) {
        if (conf->state == 0) {
            continue;
        }
        Hu3DModelAttrReset(conf->model, 1);
        pos.x = fn_1_408(conf->pos.x, conf->target.x, conf->time, 1.15f * conf->life);
        if (conf->state == 1) {
            pos.y = fn_1_250(conf->pos.y, conf->target.y, conf->time, conf->life);
        } else {
            pos.y = fn_1_408(conf->pos.y, conf->target.y, conf->time, conf->life);
        }
        pos.z = fn_1_408(conf->pos.z, conf->target.z, conf->time, 1.15f * conf->life);
        Hu3DModelPosSetV(conf->model, &pos);
        Hu3DModelRotGet(conf->model, &pos);
        pos.x += conf->spin.x;
        pos.y += conf->spin.y;
        pos.z += conf->spin.z;
        Hu3DModelRotSetV(conf->model, &pos);
        scale = fn_1_408(0.0f, 0.25f, conf->time, 20.0f);
        Hu3DModelScaleSet(conf->model, scale, scale, scale);
        scale = fn_1_408(1.0f, 0.0f, conf->time - (conf->life - 10), 10.0f);
        Hu3DModelTPLvlSet(conf->model, scale);
        if (++conf->time > conf->life) {
            Hu3DModelPosGet(conf->model, &pos);
            fn_1_1F8C(&pos);
            lbl_1_bss_294C[conf->grp].coin++;
            if (lbl_1_bss_294C[conf->grp].coin > 999) {
                lbl_1_bss_294C[conf->grp].coin = 999;
            }
            HuAudFXPlay(2);
            Hu3DModelAttrSet(conf->model, 1);
            conf->state = 0;
        }
    }
}

/* Model object: reads the confetti model and links 199 more copies into the confetti table, all hidden
 * on layer 6, then lets fn_1_5E30 move them. Ends at once when bss_38 is 0. */
void fn_1_676C(OMOBJ *obj)
{
    ResultConfetti *conf;
    s16 i;

    if (lbl_1_bss_38 == 0) {
        obj->objFunc = NULL;
        return;
    }
    for (i = 0, conf = lbl_1_bss_60; i < 200; i++, conf++) {
        if (i == 0) {
            conf->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xE20004, 0x10000000, 2));
        } else {
            conf->model = Hu3DModelLink(lbl_1_bss_60[0].model);
        }
        Hu3DModelLayerSet(conf->model, 6);
        Hu3DModelAttrSet(conf->model, 1);
        conf->state = 0;
    }
    obj->objFunc = fn_1_5E30;
    omSetStatBit(obj, 0x100);
}

/* Returns the player slot that is the nth (count) entry of group grp, or the slot count when none. */
s16 fn_1_6860(s16 grp, s16 nth)
{
    s16 count;
    s16 max = 4;
    s16 i;

    if (lbl_1_bss_3A == RESULT_MODE_EIGHT) {
        max = 8;
    } else {
        max = 4;
    }

    for (i = 0, count = 0; i < max; i++) {
        if (lbl_1_bss_2A1C[i].unk2 == grp) {
            if (count == nth) {
                break;
            }
            count++;
        }
    }
    return i;
}

/* Splits the minigame coin pool (sum of every player's coinBattle, capped at 999) among the players that
 * hold a rank (ResultPlayer.unk14 >= 0). The players are sorted by that rank, ties share a place, and
 * the pool is divided by a rate table picked from the place pattern. The shares go to unk10, the
 * rounding remainder is handed out one coin at a time to random slots (unk12). */
void fn_1_6904(void)
{
    s16 tie3 = 0;
    s16 total = 0;
    s16 j;
    s16 i;
    s16 tmp;
    float rate[4];
    s16 slot[4];
    s16 key[4];
    s16 place[4];
    s16 share[4];

    if (lbl_1_bss_3A == RESULT_MODE_EIGHT) {
        for (i = 0; i < 8; i++) {
            s16 coin = GwPlayer[i].coinBattle;
            total += coin;
        }
    } else {
        for (i = 0; i < 4; i++) {
            s16 coin = GwPlayer[i].coinBattle;
            total += coin;
        }
    }
    if (total >= 999) {
        total = 999;
    }
    OSReport("# --------------------------------------------------\n");
    OSReport("# COIN %3d\n", total);
    if (total <= 0) {
        OSReport("# --------------------------------------------------\n");
        for (i = 0; i < 4; i++) {
            lbl_1_bss_2A1C[i].unk10 = 0;
            lbl_1_bss_2A1C[i].unk12 = 0;
        }
        return;
    }
    for (i = 0, j = 0; i < 8; i++) {
        if (lbl_1_bss_2A1C[i].unk14 >= 0) {
            slot[j] = i;
            key[j] = lbl_1_bss_2A1C[i].unk14;
            place[j] = 0;
            j++;
        }
    }
    OSReport("# RANK CHECK\n");
    for (i = 0; i < 4; i++) {
        OSReport("# %3d -> %3d %3d\n", slot[i], key[i], place[i]);
    }
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if (key[i] > key[j]) {
                tmp = key[i];
                key[i] = key[j];
                key[j] = tmp;
                tmp = slot[i];
                slot[i] = slot[j];
                slot[j] = tmp;
            }
        }
    }
    OSReport("# RANK CHECK\n");
    for (i = 0; i < 4; i++) {
        OSReport("# %3d -> %3d %3d\n", slot[i], key[i], place[i]);
    }
    for (i = 1, j = 0; i < 4; i++) {
        if (key[i] != key[i - 1]) {
            j++;
        }
        place[i] = j;
    }
    OSReport("# RANK CHECK\n");
    for (i = 0; i < 4; i++) {
        OSReport("# %3d -> %3d %3d\n", slot[i], key[i], place[i]);
    }
    tie3 = 0;
    if (place[0] == 0 && place[1] == 0 && place[2] == 0 && place[3] == 0) {
        rate[0] = 0.25f;
        rate[1] = 0.25f;
        rate[2] = 0.25f;
        rate[3] = 0.25f;
    } else if (place[0] == 0 && place[1] == 0 && place[2] == 0 && place[3] == 1) {
        tie3 = 1;
        rate[0] = 0.33f;
        rate[1] = 0.33f;
        rate[2] = 0.33f;
        rate[3] = 0.0f;
    } else if (place[0] == 0 && place[1] == 0 && place[2] == 1 && place[3] == 1) {
        rate[0] = 0.5f;
        rate[1] = 0.5f;
        rate[2] = 0.0f;
        rate[3] = 0.0f;
    } else if (place[0] == 0 && place[1] == 0 && place[2] == 1 && place[3] == 2) {
        rate[0] = 0.5f;
        rate[1] = 0.5f;
        rate[2] = 0.0f;
        rate[3] = 0.0f;
    } else if (place[0] == 0 && place[1] == 1 && place[2] == 1 && place[3] == 1) {
        rate[0] = 0.7f;
        rate[1] = 0.1f;
        rate[2] = 0.1f;
        rate[3] = 0.1f;
    } else if (place[0] == 0 && place[1] == 1 && place[2] == 1 && place[3] == 2) {
        rate[0] = 0.6f;
        rate[1] = 0.2f;
        rate[2] = 0.2f;
        rate[3] = 0.0f;
    } else if (place[0] == 0 && place[1] == 1 && place[2] == 2 && place[3] == 2) {
        rate[0] = 0.7f;
        rate[1] = 0.3f;
        rate[2] = 0.0f;
        rate[3] = 0.0f;
    } else if (place[0] == 0 && place[1] == 1 && place[2] == 2 && place[3] == 3) {
        rate[0] = 0.7f;
        rate[1] = 0.25f;
        rate[2] = 0.05f;
        rate[3] = 0.0f;
    }
    OSReport("# RATE %3d:%3d:%3d:%3d = %3.0f:%3.0f:%3.0f:%3.0f\n", place[0], place[1], place[2], place[3],
             100.0f * rate[0], 100.0f * rate[1], 100.0f * rate[2], 100.0f * rate[3]);
    if (tie3 != 0) {
        for (i = 0; i < 4; i++) {
            share[i] = total / 3;
        }
        share[3] = 0;
    } else {
        for (i = 0; i < 4; i++) {
            share[i] = total * rate[i];
        }
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_2A1C[slot[i]].unk10 = share[i];
    }
    tmp = 0;
    for (i = 0; i < 4; i++) {
        tmp += share[i];
    }
    total = total - tmp;
    OSReport("# COIN %3d:%3d:%3d:%3d = %3d...%d\n", share[0], share[1], share[2], share[3], tmp, total);
    if (total != 0) {
        for (i = 0; i < total; i++) {
            lbl_1_bss_2A1C[frandmod(4)].unk12++;
        }
    }
    OSReport("# --------------------------------------------------\n");
}

/* Sums the two coin awards of every player slot (and clears the next slot). */
void fn_1_7348(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_2A1C[i].unk10 = lbl_1_bss_2A1C[i].coinAddB + lbl_1_bss_2A1C[i].coinAddA;
        lbl_1_bss_2A1C[i].unk12 = 0;
    }
}

/* Ranks the display groups. Pass 0 ranks by coins, pass 1 by coins plus the award; the key is
 * min(coins, 999) | stars << 10, sorted descending. Ties share a rank (fr/tr), and fp/tp then number
 * the groups by rank order. */
void fn_1_73E0(void)
{
    s16 count;
    s16 mode;
    s16 i;
    s16 j;
    s16 place;
    u32 tmp;
    s32 order[4];
    u32 key[4];
    s32 rank[4];

    count = 4;
    if (lbl_1_bss_3A == 1) {
        count = 2;
    } else {
        count = 4;
    }
    for (mode = 0; mode < 2; mode++) {
        for (i = 0; i < count; i++) {
            order[i] = i;
            key[i] = lbl_1_bss_294C[i].coin;
            rank[i] = 0;
        }
        if (mode == 1) {
            for (i = 0; i < count; i++) {
                key[i] = key[i] + lbl_1_bss_294C[i].add0 + lbl_1_bss_294C[i].add1;
            }
        }
        for (i = 0; i < count; i++) {
            if (key[i] > 999) {
                key[i] = 999;
            }
            key[i] |= lbl_1_bss_294C[i].star << 10;
        }
        for (i = 0; i < count; i++) {
            for (j = i + 1; j < count; j++) {
                if (key[i] < key[j]) {
                    tmp = key[i];
                    key[i] = key[j];
                    key[j] = tmp;
                    tmp = order[i];
                    order[i] = order[j];
                    order[j] = tmp;
                }
            }
        }
        i = 1;
        j = 0;
        for (; i < count; i++) {
            if (key[i] != key[i - 1]) {
                j = i;
            }
            rank[i] = j;
        }
        for (i = 0; i < count; i++) {
            (&lbl_1_bss_294C[order[i]].fr)[mode] = rank[i];
        }
        i = 0;
        place = 0;
        for (; i < count; i++) {
            for (j = 0; j < count; j++) {
                if (i == (&lbl_1_bss_294C[j].fr)[mode]) {
                    (&lbl_1_bss_294C[j].fp)[mode] = place++;
                }
            }
        }
    }
}

/* GwPlayer field accessors. */
static inline s16 GWPlayerMgCoinBonusGet(s16 playerNo)
{
    return GwPlayer[playerNo].mgCoinBonus;
}

static inline s16 GWPlayerCoinBattleGet(s16 playerNo)
{
    return GwPlayer[playerNo].coinBattle;
}

static inline s16 GWPlayerMgCoinGet(s16 playerNo)
{
    return GwPlayer[playerNo].mgCoin;
}

/* Builds the result data: prints the GRP/PLAYER/DISP debug tables, copies the team numbers into
 * GwPlayerConf, picks the layout mode (bss_3A) and fills ResultPlayer and ResultDisp. The coin awards
 * (fn_1_6904 for battle minigames, else the plain sum) are written to the groups and given to the first
 * player of each group with GWPlayerCoinAdd. */
void fn_1_77F0(void)
{
    s16 count = 4;
    s16 chr[8];
    s16 mgCoinBonus[8];
    s16 coinBattle[8];
    s16 mgCoinBonus2[8];
    s16 mgCoin[8];
    s16 cnt[4];
    s16 i;
    s16 j;
    s16 idx1;
    ResultPlayer *p = NULL;
    ResultDisp *d = NULL;

    OSReport("# GRP DATA -----------------------------------------\n");
    OSReport("# ID :: PCHR GCHR :: PGRP MGRP BGRP\n");
    for (i = 0; i < 8; i++) {
        OSReport("# %2d :: %4d %4d :: %4d %4d %4d\n", i, GwPlayerConf[i].charNo, GwPlayer[i].charNo,
                 GwPlayerConf[i].grp, GwPlayer[i].team, GwPlayer[i].grp);
    }
    OSReport("# --------------------------------------------------\n");
    if (lbl_1_bss_8->type == MG_TYPE_BATTLE) {
        lbl_1_bss_38 = 1;
    } else {
        lbl_1_bss_38 = 0;
    }
    if (GWTeamFGet()) {
        if (GwSystem.team == 0) {
            lbl_1_bss_3A = RESULT_MODE_TEAM;
        } else {
            lbl_1_bss_3A = RESULT_MODE_EIGHT;
        }
    } else {
        lbl_1_bss_3A = RESULT_MODE_SOLO;
    }
    if (lbl_1_bss_8->type == MG_TYPE_678) {
        lbl_1_bss_3A = RESULT_MODE_EIGHT;
    }
    if (lbl_1_bss_3A == RESULT_MODE_EIGHT) {
        count = 8;
    } else {
        count = 4;
    }
    for (i = 0; i < count; i++) {
        GwPlayerConf[i].grp = GwPlayer[i].team;
    }
    for (i = 0; i < 8; i++) {
        chr[i] = -1;
        mgCoinBonus[i] = -1;
        coinBattle[i] = -1;
        mgCoinBonus2[i] = -1;
        mgCoin[i] = -1;
    }
    if (lbl_1_bss_8->type == MG_TYPE_678) {
        for (i = 0; i < 8; i++) {
            chr[i] = GwPlayerConf[i].charNo;
            mgCoinBonus[i] = GWPlayerMgCoinBonusGet(i);
            coinBattle[i] = GWPlayerCoinBattleGet(i);
            mgCoinBonus2[i] = GWPlayerMgCoinBonusGet(i);
            mgCoin[i] = GWPlayerMgCoinGet(i);
        }
    } else {
        for (i = 0; i < 4; i++) {
            chr[i] = GwPlayerConf[i].charNo;
            mgCoinBonus[i] = GWPlayerMgCoinBonusGet(i);
            coinBattle[i] = GWPlayerCoinBattleGet(i);
            mgCoinBonus2[i] = GWPlayerMgCoinBonusGet(i);
            mgCoin[i] = GWPlayerMgCoinGet(i);
        }
    }
    for (i = 0; i < 8; i++) {
        lbl_1_bss_2A1C[i].unk0 = 0;
        lbl_1_bss_2A1C[i].unk8 = -9;
        lbl_1_bss_2A1C[i].unk2 = -9;
        lbl_1_bss_2A1C[i].unk4 = 0;
        lbl_1_bss_2A1C[i].unk6 = 0;
        lbl_1_bss_2A1C[i].unkA = 0;
        lbl_1_bss_2A1C[i].unk10 = 0;
        lbl_1_bss_2A1C[i].unk12 = 0;
        lbl_1_bss_2A1C[i].star = 0;
        lbl_1_bss_2A1C[i].coin = 0;
        lbl_1_bss_2A1C[i].unk14 = -9;
        lbl_1_bss_2A1C[i].unk16 = 0;
        lbl_1_bss_2A1C[i].coinAddA = 0;
        lbl_1_bss_2A1C[i].coinAddB = 0;
    }
    for (i = 0; i < count; i++) {
        lbl_1_bss_2A1C[i].unk0 = i;
        lbl_1_bss_2A1C[i].unk8 = GwPlayer[i].charNo;
        lbl_1_bss_2A1C[i].unk2 = GwPlayer[i].team;
        lbl_1_bss_2A1C[i].unk4 = GwPlayer[i].comF;
        lbl_1_bss_2A1C[i].unk6 = 0;
        lbl_1_bss_2A1C[i].unkA = 0;
        lbl_1_bss_2A1C[i].star = (s16)GWPlayerStarGet(i);
        lbl_1_bss_2A1C[i].coin = GWPlayerCoinGet(i);
        for (j = 0; j < 8; j++) {
            if (lbl_1_bss_2A1C[i].unk8 == chr[j]) {
                break;
            }
        }
        if (j == 8) {
            lbl_1_bss_2A1C[i].unk14 = -9;
            lbl_1_bss_2A1C[i].unk16 = 0;
            lbl_1_bss_2A1C[i].coinAddA = 0;
            lbl_1_bss_2A1C[i].coinAddB = 0;
        } else {
            lbl_1_bss_2A1C[i].unk14 = mgCoinBonus[j];
            lbl_1_bss_2A1C[i].unk16 = coinBattle[j];
            lbl_1_bss_2A1C[i].coinAddA = mgCoinBonus2[j];
            lbl_1_bss_2A1C[i].coinAddB = mgCoin[j];
        }
        lbl_1_bss_2A1C[i].unk10 = 0;
        lbl_1_bss_2A1C[i].unk12 = 0;
        if (lbl_1_bss_2A1C[i].star < 0) {
            lbl_1_bss_2A1C[i].star = 0;
        }
        if (lbl_1_bss_2A1C[i].star > 999) {
            lbl_1_bss_2A1C[i].star = 999;
        }
        if (lbl_1_bss_2A1C[i].coin < 0) {
            lbl_1_bss_2A1C[i].coin = 0;
        }
        if (lbl_1_bss_2A1C[i].coin > 999) {
            lbl_1_bss_2A1C[i].coin = 999;
        }
        if (lbl_1_bss_2A1C[i].unk16 < 0) {
            lbl_1_bss_2A1C[i].unk16 = 0;
        }
        if (lbl_1_bss_2A1C[i].unk16 > 999) {
            lbl_1_bss_2A1C[i].unk16 = 999;
        }
        if (lbl_1_bss_2A1C[i].coinAddA < 0) {
            lbl_1_bss_2A1C[i].coinAddA = 0;
        }
        if (lbl_1_bss_2A1C[i].coinAddA > 999) {
            lbl_1_bss_2A1C[i].coinAddA = 999;
        }
        if (lbl_1_bss_2A1C[i].coinAddB < 0) {
            lbl_1_bss_2A1C[i].coinAddB = 0;
        }
        if (lbl_1_bss_2A1C[i].coinAddB > 999) {
            lbl_1_bss_2A1C[i].coinAddB = 999;
        }
    }
    OSReport("# PLAYER DATA --------------------------------------\n");
    OSReport("# IDX GRP COM DIF PAD CHR - STA COI BRA BCO MCO GCO\n");
    {
        for (i = 0, p = lbl_1_bss_2A1C; i < 8; i++, p++) {
            OSReport("# %3d %3d %3d %3d %3d %3d - %3d %3d %3d %3d %3d %3d\n", p->unk0, p->unk2, p->unk4, p->unk6,
                     p->unkA, p->unk8, p->star, p->coin, p->unk14, p->unk16, p->coinAddA, p->coinAddB);
        }
    }
    OSReport("# --------------------------------------------------\n");
    cnt[0] = cnt[1] = cnt[2] = cnt[3] = 0;
    for (i = 0; i < count; i++) {
        cnt[lbl_1_bss_2A1C[i].unk2]++;
    }
    if (lbl_1_bss_3A == RESULT_MODE_SOLO) {
        if (cnt[0] != 1 && cnt[1] != 1 && cnt[2] != 1 && cnt[3] != 1) {
            OSReport("# --------------------------------------------------\n");
            OSReport("# BATTLE-ROYAL GRP ERROR :: %d,%d,%d,%d\n", cnt[0], cnt[1], cnt[2], cnt[3]);
            OSReport("# --------------------------------------------------\n");
            for (i = 0; i < 8; i++) {
                lbl_1_bss_2A1C[i].unk2 = i % 4;
            }
        }
    } else if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
        if (cnt[0] != 2 && cnt[1] != 2) {
            OSReport("# --------------------------------------------------\n");
            OSReport("# 2TEAM-BATTLE GRP ERROR :: %d,%d,%d,%d\n", cnt[0], cnt[1], cnt[2], cnt[3]);
            OSReport("# --------------------------------------------------\n");
            for (i = 0; i < 8; i++) {
                lbl_1_bss_2A1C[i].unk2 = i % 2;
            }
        }
    } else if (lbl_1_bss_3A == RESULT_MODE_EIGHT) {
        if (cnt[0] != 2 && cnt[1] != 2 && cnt[2] != 2 && cnt[3] != 2) {
            OSReport("# --------------------------------------------------\n");
            OSReport("# 4TEAM-BATTLE GRP ERROR :: %d,%d,%d,%d\n", cnt[0], cnt[1], cnt[2], cnt[3]);
            OSReport("# --------------------------------------------------\n");
            for (i = 0; i < 8; i++) {
                lbl_1_bss_2A1C[i].unk2 = i % 4;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        lbl_1_bss_294C[i].grp = -1;
    }
    if (lbl_1_bss_3A == RESULT_MODE_SOLO) {
        for (i = 0; i < 4; i++) {
            j = fn_1_6860(i, 0);
            lbl_1_bss_294C[i].grp = i;
            lbl_1_bss_294C[i].unk2 = lbl_1_bss_2A1C[j].unk0;
            lbl_1_bss_294C[i].chr0 = lbl_1_bss_2A1C[j].unk8;
            lbl_1_bss_294C[i].com0 = lbl_1_bss_2A1C[j].unk4;
            lbl_1_bss_294C[i].unk4 = -1;
            lbl_1_bss_294C[i].chr1 = -1;
            lbl_1_bss_294C[i].com1 = -1;
            lbl_1_bss_294C[i].star = lbl_1_bss_2A1C[j].star;
            lbl_1_bss_294C[i].coin = lbl_1_bss_2A1C[j].coin;
            lbl_1_bss_294C[i].win = -1;
            lbl_1_bss_294C[i].unk1C = -1;
            lbl_1_bss_294C[i].unk28 = -1;
            lbl_1_bss_294C[i].unk2A = -1;
            if (lbl_1_bss_2A1C[j].coinAddA != 0 || lbl_1_bss_2A1C[j].coinAddB != 0) {
                lbl_1_bss_294C[i].unk28 = 1;
            }
        }
    } else {
        if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
            count = 2;
        } else {
            count = 4;
        }
        for (i = 0; i < count; i++) {
            j = fn_1_6860(i, 0);
            idx1 = fn_1_6860(i, 1);
            lbl_1_bss_294C[i].grp = GwPlayer[j].ownerNo;
            lbl_1_bss_294C[i].unk2 = lbl_1_bss_2A1C[j].unk0;
            lbl_1_bss_294C[i].chr0 = lbl_1_bss_2A1C[j].unk8;
            lbl_1_bss_294C[i].com0 = lbl_1_bss_2A1C[j].unk4;
            lbl_1_bss_294C[i].unk4 = lbl_1_bss_2A1C[idx1].unk0;
            lbl_1_bss_294C[i].chr1 = lbl_1_bss_2A1C[idx1].unk8;
            lbl_1_bss_294C[i].com1 = lbl_1_bss_2A1C[idx1].unk4;
            lbl_1_bss_294C[i].star = lbl_1_bss_2A1C[j].star;
            lbl_1_bss_294C[i].coin = lbl_1_bss_2A1C[j].coin;
            lbl_1_bss_294C[i].win = -1;
            lbl_1_bss_294C[i].unk1C = fn_1_1148(lbl_1_bss_294C[i].grp);
            lbl_1_bss_294C[i].unk28 = -1;
            lbl_1_bss_294C[i].unk2A = -1;
            if (lbl_1_bss_2A1C[j].coinAddA != 0 || lbl_1_bss_2A1C[j].coinAddB != 0) {
                lbl_1_bss_294C[i].unk28 = 1;
            }
            if (lbl_1_bss_2A1C[idx1].coinAddA != 0 || lbl_1_bss_2A1C[idx1].coinAddB != 0) {
                lbl_1_bss_294C[i].unk2A = 1;
            }
        }
    }
    if (lbl_1_bss_38 != 0) {
        fn_1_6904();
    } else {
        fn_1_7348();
    }
    if (lbl_1_bss_3A == RESULT_MODE_SOLO) {
        for (i = 0; i < 4; i++) {
            j = fn_1_6860(i, 0);
            lbl_1_bss_294C[i].add0 = lbl_1_bss_2A1C[j].unk10;
            lbl_1_bss_294C[i].add1 = lbl_1_bss_2A1C[j].unk12;
            if (lbl_1_bss_294C[i].add0 < 0) {
                lbl_1_bss_294C[i].add0 = 0;
            }
            if (lbl_1_bss_294C[i].add0 > 999) {
                lbl_1_bss_294C[i].add0 = 999;
            }
            if (lbl_1_bss_294C[i].add1 < 0) {
                lbl_1_bss_294C[i].add1 = 0;
            }
            if (lbl_1_bss_294C[i].add1 > 999) {
                lbl_1_bss_294C[i].add1 = 999;
            }
            GWPlayerCoinAdd(j, lbl_1_bss_294C[i].add0 + lbl_1_bss_294C[i].add1);
            GwPlayer[j].coinTotalMg += lbl_1_bss_294C[i].add0 + lbl_1_bss_294C[i].add1;
            if (GwPlayer[j].coinTotalMg >= 9999) {
                GwPlayer[j].coinTotalMg = 9999;
            }
        }
    } else {
        if (lbl_1_bss_3A == RESULT_MODE_TEAM) {
            count = 2;
        } else {
            count = 4;
        }
        for (i = 0; i < count; i++) {
            j = fn_1_6860(i, 0);
            idx1 = fn_1_6860(i, 1);
            lbl_1_bss_294C[i].add0 = lbl_1_bss_2A1C[j].unk10 + lbl_1_bss_2A1C[idx1].unk10;
            lbl_1_bss_294C[i].add1 = lbl_1_bss_2A1C[j].unk12 + lbl_1_bss_2A1C[idx1].unk12;
            if (lbl_1_bss_294C[i].add0 < 0) {
                lbl_1_bss_294C[i].add0 = 0;
            }
            if (lbl_1_bss_294C[i].add0 > 999) {
                lbl_1_bss_294C[i].add0 = 999;
            }
            if (lbl_1_bss_294C[i].add1 < 0) {
                lbl_1_bss_294C[i].add1 = 0;
            }
            if (lbl_1_bss_294C[i].add1 > 999) {
                lbl_1_bss_294C[i].add1 = 999;
            }
            GWPlayerCoinAdd(j, lbl_1_bss_294C[i].add0 + lbl_1_bss_294C[i].add1);
            GwPlayer[j].coinTotalMg += lbl_1_bss_294C[i].add0 + lbl_1_bss_294C[i].add1;
            if (GwPlayer[j].coinTotalMg >= 9999) {
                GwPlayer[j].coinTotalMg = 9999;
            }
        }
    }
    fn_1_73E0();
    OSReport("# DISP DATA ----------------------------------------\n");
    OSReport("# GRP CHR COM CHR COM STA COI - ADD ADD FR FP TR TP\n");
    {
        for (i = 0, d = lbl_1_bss_294C; i < count; i++, d++) {
            if (d->grp != -1) {
                OSReport("# %3d %3d %3d %3d %3d %3d %3d - %3d %3d %2d %2d %2d %2d\n", d->grp, d->chr0, d->com0, d->chr1,
                         d->com1, d->star, d->coin, d->add0, d->add1, d->fr, d->fp, d->tr, d->tp);
            }
        }
    }
    OSReport("# --------------------------------------------------\n");
}

void fn_1_971C(void)
{
}

/* Reads the pads of all human players into bss_3E (held) and bss_40 (pressed). No static caller. */
void fn_1_9720(void)
{
    s16 i;

    lbl_1_bss_3E = 0;
    lbl_1_bss_40 = 0;
    if (lbl_1_bss_3A == RESULT_MODE_EIGHT) {
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                lbl_1_bss_3E |= HuPadBtn[GwPlayerConf[i % 4].padNo];
                lbl_1_bss_40 |= HuPadBtnDown[GwPlayerConf[i % 4].padNo];
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                lbl_1_bss_3E |= HuPadBtn[GwPlayerConf[i].padNo];
                lbl_1_bss_40 |= HuPadBtnDown[GwPlayerConf[i].padNo];
            }
        }
    }
}

/* Returns 1 when no player slot (4, or 8 in RESULT_MODE_EIGHT) is a human (iscom == 0 breaks the scan). */
s16 fn_1_9934(void)
{
    s16 i;

    if (lbl_1_bss_3A == RESULT_MODE_EIGHT) {
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                break;
            }
        }
        if (i == 8) {
            return 1;
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                break;
            }
        }
        if (i == 4) {
            return 1;
        }
    }
    return 0;
}

/* Teardown: ends the stage objects, waits, kills the message window and the four group windows. */
void fn_1_99F8(void)
{
    s16 i;

    lbl_1_bss_14->objFunc = NULL;
    lbl_1_bss_18->objFunc = NULL;
    lbl_1_bss_1C->objFunc = NULL;
    lbl_1_bss_20->objFunc = NULL;
    lbl_1_bss_24->objFunc = NULL;
    lbl_1_bss_28->objFunc = NULL;
    lbl_1_bss_2C->objFunc = NULL;
    lbl_1_bss_30->objFunc = NULL;
    lbl_1_bss_34->objFunc = NULL;
    HuPrcSleep(5);
    if (lbl_1_data_82 != -1) {
        HuWinKill(lbl_1_data_82);
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_294C[i].win != -1) {
            HuWinKill(lbl_1_bss_294C[i].win);
        }
    }
    lbl_1_data_82 = -1;
    lbl_1_bss_294C[0].win = -1;
    lbl_1_bss_294C[1].win = -1;
    lbl_1_bss_294C[2].win = -1;
    lbl_1_bss_294C[3].win = -1;
}

void fn_1_9BA4(void)
{
}

/* Main process of the module: runs the stage objects (rank slide, score reveal, final transition),
 * waits for a human A press (or 60 frames when every player is COM), then fades out, kills the
 * objects and windows and returns to the board overlay. */
void fn_1_9BA8(void)
{
    s16 i;

    HuPrcSleep(10);
    fn_1_D2E8();
    HuAudBGMPlay(0x18);
    WipeCreate(1, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    if (lbl_1_bss_38 == 0) {
        fn_1_BAC8();
    } else {
        fn_1_CE84();
    }
    fn_1_AF94();
    fn_1_B00C();
    if (!fn_1_9934()) {
        fn_1_22AC();
    }
    while (1) {
        HuPrcVSleep();
        if (fn_1_9934()) {
            HuPrcSleep(60);
            break;
        }
        fn_1_9720();
        if (lbl_1_bss_40 & 0x100) {
            HuAudFXPlay(0x27);
            break;
        }
    }
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(2, 0, 30);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    fn_1_D384();
    lbl_1_bss_14->objFunc = NULL;
    lbl_1_bss_18->objFunc = NULL;
    lbl_1_bss_1C->objFunc = NULL;
    lbl_1_bss_20->objFunc = NULL;
    lbl_1_bss_24->objFunc = NULL;
    lbl_1_bss_28->objFunc = NULL;
    lbl_1_bss_2C->objFunc = NULL;
    lbl_1_bss_30->objFunc = NULL;
    lbl_1_bss_34->objFunc = NULL;
    HuPrcSleep(5);
    if (lbl_1_data_82 != -1) {
        HuWinKill(lbl_1_data_82);
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_294C[i].win != -1) {
            HuWinKill(lbl_1_bss_294C[i].win);
        }
    }
    lbl_1_data_82 = -1;
    lbl_1_bss_294C[0].win = -1;
    lbl_1_bss_294C[1].win = -1;
    lbl_1_bss_294C[2].win = -1;
    lbl_1_bss_294C[3].win = -1;
    fn_1_D3BC();
    omSysPauseEnable(1);
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Builds the result scene. Preloads nothing itself: checks the minigame (number, type, party mode) and
 * leaves through omOvlReturnEx(1, 1) when it has no result screen; otherwise runs the data builder
 * fn_1_77F0, creates the light, camera, message window frame and the eight scene objects, and starts
 * the process fn_1_9BA8 that drives the stages. */
void fn_1_A228(void)
{
    OMOBJMAN *objMan;
    HU3D_LIGHTID light;
    ResultCameraWork *camera;
    int party;

    lbl_1_bss_10 = omInitObjMan(0x20, 0x2000);
    omSysPauseEnable(0);
    lbl_1_bss_3C = GwSystem.mgNo;
    if (lbl_1_bss_3C < 0 || lbl_1_bss_3C > 90) {
        OSReport("# --------------------------------------------------\n");
        OSReport("# MINIGAME NO ERROR (%2d)\n", lbl_1_bss_3C);
        OSReport("# --------------------------------------------------\n");
        lbl_1_bss_3C = 0;
    }
    lbl_1_bss_8 = &MgDataTbl[lbl_1_bss_3C];
    if (_CheckFlag(0x30002)) {
        lbl_1_bss_C = lbl_1_bss_8->instMes[2];
    } else {
        lbl_1_bss_C = lbl_1_bss_8->instMes[0];
    }
    HuDataDirClose(lbl_1_bss_8->dataDir);
    if (_CheckFlag(0x30001)
        || (lbl_1_bss_8->type != MG_TYPE_4P && lbl_1_bss_8->type != MG_TYPE_1VS3 && lbl_1_bss_8->type != MG_TYPE_2VS2
            && lbl_1_bss_8->type != MG_TYPE_BATTLE && lbl_1_bss_8->type != MG_TYPE_678)) {
        fn_1_D218();
        omSysPauseEnable(1);
        omOvlReturnEx(1, 1);
        return;
    }
    party = GwSystem.partyF;
    if (party == 0) {
        fn_1_D218();
        omSysPauseEnable(1);
        omOvlReturnEx(1, 1);
        return;
    }
    fn_1_77F0();
    light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
    objMan = lbl_1_bss_10;
    fn_1_F18(objMan, fn_1_103C);
    HuWinInit(0);
    HuSprExecLayerSet(0x40, 4);
    lbl_1_data_82 = HuWinExCreateFrame(16.0f, 408.0f, 0x220, 0x20, -1, 0);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_2A58);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_2D5C);
    lbl_1_bss_28 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_2EB0);
    lbl_1_bss_2C = omAddObjEx(lbl_1_bss_10, 0x1000, 0x18, 0x18, -1, fn_1_4034);
    lbl_1_bss_30 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_57B8);
    lbl_1_bss_34 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_2070);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_676C);
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, NULL);
    HuPrcChildCreate(fn_1_9BA8, 0x3000, 0x3000, 0, lbl_1_bss_10);
}

/* Entry body (called from _prolog): records the entry args and builds the result scene. */
void ObjectSetup(void)
{
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-P-103 MINIGAME RESULT\n");
    OSReport("# --------------------------------------------------\n");
    lbl_1_bss_0 = omovlevtno;
    lbl_1_bss_4 = omovlstat;
    fn_1_A228();
}

int _prolog(void)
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

/* Stage object func for rank changes (4 states in work[0]): sprites of groups whose rank changed
 * slide out to the old slot, then in at the new slot. Ends the stage (objFunc NULL) when nothing moves. */
void fn_1_A984(OMOBJ *obj)
{
    s16 done = 1;
    s16 i;
    ResultModel *model = NULL;
    s16 slot;
    float x;

    switch (obj->work[0]) {
        case 0:
            obj->work[0] = 1;
            obj->work[1] = 0;
            for (i = 0, model = lbl_1_bss_284C; i < 4; i++, model++) {
                if (model->unk0 == 0) {
                    continue;
                }
                if (lbl_1_bss_294C[i].fp != lbl_1_bss_294C[i].tp) {
                    model->slide = 1;
                    model->from = lbl_1_bss_294C[i].fp;
                    model->to = lbl_1_bss_294C[i].tp;
                    model->outTime = (3 - lbl_1_bss_294C[i].fp) * 5 * -1;
                    model->outEnd = 15.0f;
                    model->inTime = (3 - lbl_1_bss_294C[i].tp) * 5 * -1;
                    model->inEnd = 15.0f;
                    done = 0;
                } else {
                    model->slide = 0;
                }
            }
            if (done) {
                obj->objFunc = NULL;
            }
            break;
        case 1:
            for (i = 0, model = lbl_1_bss_284C; i < 4; i++, model++) {
                if (model->unk0 == 0 || model->slide == 0) {
                    continue;
                }
                if (model->outTime == 0.0f) {
                    HuAudFXPlay(0x2E);
                }
                x = fn_1_408(0.0f, 576.0f, model->outTime, model->outEnd);
                slot = model->from;
                if (lbl_1_bss_3A == 1) {
                    slot++;
                }
                HuSprGrpPosSet(model->spr, x + lbl_1_data_F0[slot].x, lbl_1_data_F0[slot].y);
                if ((model->outTime += 1.0f) > model->outEnd) {
                    model->outTime = 5.0f + model->outEnd;
                }
            }
            if (++obj->work[1] > 30) {
                obj->work[0] = 2;
                obj->work[1] = 0;
            }
            break;
        case 2:
            for (i = 0, model = lbl_1_bss_284C; i < 4; i++, model++) {
                if (model->unk0 == 0 || model->slide == 0) {
                    continue;
                }
                if (model->inTime == 0.0f) {
                    HuAudFXPlay(0x2D);
                }
                x = fn_1_168(576.0f, 0.0f, model->inTime, model->inEnd);
                slot = model->to;
                if (lbl_1_bss_3A == 1) {
                    slot++;
                }
                HuSprGrpPosSet(model->spr, x + lbl_1_data_F0[slot].x, lbl_1_data_F0[slot].y);
                if ((model->inTime += 1.0f) > model->inEnd) {
                    model->inTime = 5.0f + model->inEnd;
                }
            }
            if (++obj->work[1] > 30) {
                obj->work[0] = 3;
                obj->work[1] = 0;
            }
            break;
        case 3:
            obj->objFunc = NULL;
            break;
    }
}

/* Runs stage fn_1_A984 on the stage object: clears its work and waits until the stage clears objFunc. */
void fn_1_AF94(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = fn_1_A984;
    do {
        HuPrcVSleep();
    } while (obj->objFunc != NULL);
    HuPrcSleep(5);
}

/* Final sprite transition run by fn_1_9BA8: each group whose final rank (tr) differs from its current
 * rank (fr) snaps its rank sprite to the final bank at full scale. When any group changed, plays a
 * sound, waits and shows the marker sprites of the groups that have one. */
void fn_1_B00C(void)
{
    s16 same = 1;
    ResultModel *model = NULL;
    s16 i = 0;

    for (model = lbl_1_bss_284C; i < 4; i++, model++) {
        if (model->unk0 != 0 && lbl_1_bss_294C[i].fr != lbl_1_bss_294C[i].tr) {
            model->unk14 = 4.0f;
            model->unk18 = 0.0f;
            HuSprScaleSet(model->spr, 6, 4.0f, 4.0f);
            HuSprTPLvlSet(model->spr, 6, 0.0f);
            HuSprBankSet(model->spr, 6, lbl_1_bss_294C[i].tr);
            same = 0;
        }
    }
    if (same == 0) {
        HuAudFXPlay(1);
        HuPrcSleep(30);
        for (i = 0, model = lbl_1_bss_284C; i < 4; i++, model++) {
            if (model->unk0 != 0 && model->time != 0) {
                HuSprAttrReset(model->spr, 7, 4);
            }
        }
    }
}

/* Stage object func for non battle minigames (7 states in work[0]; work[1] counts frames and work[2]
 * is the state's length): rank sprites grow in with their models, the coin awards are paid out to
 * the group totals one by one, then everything shrinks away. */
void fn_1_B1A0(OMOBJ *obj)
{
    float scale;
    s16 count = 4;
    s16 i;
    s16 done;

    if (lbl_1_bss_3A == 1) {
        count = 2;
    } else {
        count = 4;
    }
    switch (obj->work[0]) {
        case 0:
            obj->work[0] = 1;
            obj->work[1] = 0;
            obj->work[2] = 10;
            break;
        case 1:
            scale = fn_1_168(0.0f, 1.0f, obj->work[1], obj->work[2]);
            for (i = 0; i < count; i++) {
                HuSprGrpScaleSet(lbl_1_bss_25E0[i], scale, scale);
                if (lbl_1_bss_294C[i].unk28 == 1) {
                    Hu3DModelScaleSet(lbl_1_bss_284C[i].unkA, 0.3f * scale, 0.3f * scale, 0.3f * scale);
                    Hu3DModelAttrReset(lbl_1_bss_284C[i].unkA, 1);
                }
                if (lbl_1_bss_294C[i].unk2A == 1) {
                    Hu3DModelScaleSet(lbl_1_bss_284C[i].unkC, 0.3f * scale, 0.3f * scale, 0.3f * scale);
                    Hu3DModelAttrReset(lbl_1_bss_284C[i].unkC, 1);
                }
            }
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 2;
                obj->work[1] = 0;
                obj->work[2] = 30;
            }
            break;
        case 2:
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 3;
                obj->work[1] = 0;
                obj->work[2] = 10;
            }
            break;
        case 3:
            if (lbl_1_bss_58 == 0) {
                lbl_1_bss_5A++;
                lbl_1_bss_5A = lbl_1_bss_5A % 3;
            } else {
                lbl_1_bss_5A = 0;
            }
            if (lbl_1_bss_5A != 0) {
                break;
            }
            for (i = 0, done = 1; i < count; i++) {
                if (lbl_1_bss_294C[i].add0 > 0) {
                    lbl_1_bss_294C[i].add0--;
                    if (lbl_1_bss_294C[i].add0 < 0) {
                        lbl_1_bss_294C[i].add0 = 0;
                    }
                    lbl_1_bss_294C[i].coin++;
                    if (lbl_1_bss_294C[i].coin > 999) {
                        lbl_1_bss_294C[i].coin = 999;
                    }
                    HuAudFXPlay(2);
                    done = 0;
                    lbl_1_bss_284C[i].unk20 = 30.0f;
                } else {
                    lbl_1_bss_284C[i].unk20 = 1.0f;
                }
            }
            if (done) {
                obj->work[0] = 4;
                obj->work[1] = 0;
                obj->work[2] = 20;
                for (i = 0; i < count; i++) {
                    lbl_1_bss_284C[i].unk20 = 1.0f;
                }
            }
            break;
        case 4:
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 5;
                obj->work[1] = 0;
                obj->work[2] = 10;
            }
            break;
        case 5:
            scale = fn_1_408(1.0f, 0.0f, obj->work[1], obj->work[2]);
            for (i = 0; i < count; i++) {
                HuSprGrpScaleSet(lbl_1_bss_25E0[i], scale, scale);
                if (lbl_1_bss_294C[i].unk28 == 1) {
                    Hu3DModelScaleSet(lbl_1_bss_284C[i].unkA, 0.3f * scale, 0.3f * scale, 0.3f * scale);
                    Hu3DModelAttrReset(lbl_1_bss_284C[i].unkA, 1);
                }
                if (lbl_1_bss_294C[i].unk2A == 1) {
                    Hu3DModelScaleSet(lbl_1_bss_284C[i].unkC, 0.3f * scale, 0.3f * scale, 0.3f * scale);
                    Hu3DModelAttrReset(lbl_1_bss_284C[i].unkC, 1);
                }
            }
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 6;
                obj->work[1] = 0;
                obj->work[2] = 10;
                for (i = 0; i < count; i++) {
                    Hu3DModelAttrSet(lbl_1_bss_284C[i].unkA, 1);
                    Hu3DModelAttrSet(lbl_1_bss_284C[i].unkC, 1);
                }
            }
            break;
        case 6:
            obj->objFunc = NULL;
            break;
    }
}

/* Runs stage fn_1_B1A0 (non battle) on the stage object while polling the human pads; A or an all COM
 * party sets bss_58. Identical code to fn_1_CE84. */
void fn_1_BAC8(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = fn_1_B1A0;
    lbl_1_bss_58 = 0;
    lbl_1_bss_5A = 0;
    do {
        HuPrcVSleep();
        fn_1_9720();
        if (fn_1_9934() || (lbl_1_bss_40 & 0x100)) {
            lbl_1_bss_58 = 1;
        }
    } while (obj->objFunc != NULL);
    HuPrcSleep(5);
}

/* Stage object func for battle minigames (9 states in work[0]; work[1] counts frames and work[2] is
 * the state's length): the winners' models drop in, coin pieces are thrown as confetti, awards are
 * added to the totals, then the rank sprites scale in and out. */
void fn_1_BE5C(OMOBJ *obj)
{
    float scale;
    Vec pos;
    s16 count = 4;
    s16 i;
    s16 j;
    s16 k;
    s16 done;

    if (lbl_1_bss_3A == 1) {
        count = 2;
    } else {
        count = 4;
    }
    switch (obj->work[0]) {
        case 0:
            obj->work[0] = 1;
            obj->work[1] = 0;
            obj->work[2] = 90;
            for (i = 0; i < count; i++) {
                lbl_1_bss_294C[i].unk2C = lbl_1_bss_294C[i].add0;
                lbl_1_bss_294C[i].unk2E = lbl_1_bss_294C[i].add1;
                lbl_1_bss_294C[i].unk30 = 0;
                lbl_1_bss_294C[i].unk32 = (3 - lbl_1_bss_294C[i].fp) * -10;
                if (lbl_1_bss_294C[i].add0 == 0) {
                    Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                    Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                }
            }
            break;
        case 1:
            for (i = 0; i < count; i++) {
                lbl_1_bss_284C[i].unk24 = fn_1_408(500.0f, 0.0f, lbl_1_bss_294C[i].unk32, 45.0f);
                if (++lbl_1_bss_294C[i].unk32 > 45 && lbl_1_bss_294C[i].unk30 == 0) {
                    if (lbl_1_bss_294C[i].add0 == 0) {
                        Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                        Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                    } else {
                        Hu3DModelAttrReset(lbl_1_bss_284C[i].model, 1);
                        Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                        Hu3DMotionTimeSet(lbl_1_bss_284C[i].model, 0.0f);
                        Hu3DModelAttrReset(lbl_1_bss_284C[i].model, 0x40000002);
                    }
                    lbl_1_bss_294C[i].unk30 = 1;
                    if (lbl_1_bss_294C[i].add0 != 0) {
                        HuAudFXPlay(7);
                    }
                }
            }
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 2;
                obj->work[1] = 0;
                obj->work[2] = 10;
                for (i = 0; i < count; i++) {
                    if (lbl_1_bss_294C[i].unk30 == 0) {
                        if (lbl_1_bss_294C[i].add0 == 0) {
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                        } else {
                            Hu3DModelAttrReset(lbl_1_bss_284C[i].model, 1);
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                            Hu3DMotionTimeSet(lbl_1_bss_284C[i].model, 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_284C[i].model, 0x40000002);
                        }
                    }
                    lbl_1_bss_294C[i].unk30 = 0;
                }
            }
            break;
        case 2:
            if (lbl_1_bss_58 == 0) {
                lbl_1_bss_5A++;
                lbl_1_bss_5A = lbl_1_bss_5A % 3;
            } else {
                lbl_1_bss_5A = 0;
            }
            if (lbl_1_bss_5A != 0) {
                break;
            }
            for (i = 0, done = 1; i < count; i++) {
                if (lbl_1_bss_294C[i].unk2C > 0) {
                    lbl_1_bss_294C[i].unk2C--;
                    if (lbl_1_bss_294C[i].unk2C < 0) {
                        lbl_1_bss_294C[i].unk2C = 0;
                    }
                    fn_1_5A5C(i, 1);
                    done = 0;
                } else {
                    lbl_1_bss_284C[i].unk20 = 1.0f;
                    if (lbl_1_bss_294C[i].unk30 == 0) {
                        if (lbl_1_bss_294C[i].add0 == 0) {
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                        } else {
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                            Hu3DModelAttrReset(lbl_1_bss_284C[i].model2, 1);
                            Hu3DMotionTimeSet(lbl_1_bss_284C[i].model2, 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_284C[i].model2, 0x40000002);
                        }
                        lbl_1_bss_294C[i].unk30 = 1;
                    }
                }
            }
            if (done) {
                obj->work[0] = 3;
                obj->work[1] = 0;
                obj->work[2] = 60;
                for (i = 0; i < count; i++) {
                    lbl_1_bss_284C[i].unk20 = 1.0f;
                    if (lbl_1_bss_294C[i].unk30 == 0) {
                        if (lbl_1_bss_294C[i].add0 == 0) {
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                        } else {
                            Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                            Hu3DModelAttrReset(lbl_1_bss_284C[i].model2, 1);
                            Hu3DMotionTimeSet(lbl_1_bss_284C[i].model2, 0.0f);
                            Hu3DModelAttrReset(lbl_1_bss_284C[i].model2, 0x40000002);
                        }
                    }
                    lbl_1_bss_294C[i].unk30 = 0;
                }
            }
            break;
        case 3:
            if (++obj->work[1] > obj->work[2]) {
                for (i = 0; i < count; i++) {
                    Hu3DModelAttrSet(lbl_1_bss_284C[i].model, 1);
                    Hu3DModelAttrSet(lbl_1_bss_284C[i].model2, 1);
                    if (lbl_1_bss_294C[i].add0 != 0) {
                        fn_1_1738(i);
                    }
                    for (k = 0; k < lbl_1_bss_294C[i].unk2E; k++) {
                        fn_1_5A5C(i, 2);
                    }
                    lbl_1_bss_294C[i].add0 += lbl_1_bss_294C[i].add1;
                }
                obj->work[0] = 4;
                obj->work[1] = 0;
                obj->work[2] = 90;
                for (i = 0; i < count; i++) {
                    if (lbl_1_bss_294C[i].unk2E != 0) {
                        break;
                    }
                }
                if (i == count) {
                    obj->work[2] = 10;
                }
            }
            break;
        case 4:
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 5;
                obj->work[1] = 0;
                obj->work[2] = 10;
            }
            break;
        case 5:
            scale = fn_1_168(0.0f, 1.0f, obj->work[1], obj->work[2]);
            for (i = 0; i < count; i++) {
                HuSprGrpScaleSet(lbl_1_bss_25E0[i], scale, scale);
            }
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 6;
                obj->work[1] = 0;
                obj->work[2] = 60;
            }
            break;
        case 6:
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 7;
                obj->work[1] = 0;
                obj->work[2] = 10;
            }
            break;
        case 7:
            scale = fn_1_408(1.0f, 0.0f, obj->work[1], obj->work[2]);
            for (i = 0; i < count; i++) {
                HuSprGrpScaleSet(lbl_1_bss_25E0[i], scale, scale);
            }
            if (++obj->work[1] > obj->work[2]) {
                obj->work[0] = 8;
                obj->work[1] = 0;
                obj->work[2] = 10;
            }
            break;
        case 8:
            obj->objFunc = NULL;
            break;
    }
}

/* Runs stage fn_1_BE5C (battle) on the stage object while polling the human pads. Identical code to fn_1_BAC8. */
void fn_1_CE84(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = fn_1_BE5C;
    lbl_1_bss_58 = 0;
    lbl_1_bss_5A = 0;
    do {
        HuPrcVSleep();
        fn_1_9720();
        if (fn_1_9934() || (lbl_1_bss_40 & 0x100)) {
            lbl_1_bss_58 = 1;
        }
    } while (obj->objFunc != NULL);
    HuPrcSleep(5);
}

/* Closes the three result data directories (0x30, 0xE2, 0xE3). */
void fn_1_D218(void)
{
    HuDataDirClose(0x300000);
    HuDataDirClose(0xE20000);
    HuDataDirClose(0xE30000);
}

s16 lbl_1_data_468 = -1; /* async read id of the background directory read (fn_1_D24C) */
/* Board data directories (0xF1..0xF6) preloaded by fn_1_D24C, indexed by GwSystem.boardNo (0..5). */
u32 lbl_1_data_46C[6] = { 0xF10000, 0xF20000, 0xF30000, 0xF40000, 0xF50000, 0xF60000 };

/* Background process: reads the board data directory of the current board, then raises bss_5C. */
void fn_1_D24C(void)
{
    if (GwSystem.boardNo <= 5) {
        lbl_1_data_468 = HuDataDirReadAsync(lbl_1_data_46C[GwSystem.boardNo]);
        while (HuDataGetAsyncStat(lbl_1_data_468) == 0) {
            HuPrcVSleep();
        }
    }
    lbl_1_bss_5C = 1;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Closes the result dirs, resets the preload state and starts the board dir read unless flag 0x10000 is set. */
void fn_1_D2E8(void)
{
    HuDataDirClose(0x300000);
    HuDataDirClose(0xE20000);
    HuDataDirClose(0xE30000);
    lbl_1_bss_5C = 0;
    lbl_1_data_468 = -1;
    if (!_CheckFlag(0x10000)) {
        lbl_1_bss_5C = 1;
    } else {
        HuPrcChildCreate(fn_1_D24C, 0x3000, 0x3000, 0, lbl_1_bss_10);
    }
}

/* Waits until the background board directory read (fn_1_D24C) is done. */
void fn_1_D384(void)
{
    while (lbl_1_bss_5C == 0) {
        HuPrcVSleep();
    }
}

/* Debug dump of the star/coin history of every player; records the turn's counts first. Marks the
 * save mode and saves the board turn data. */
void fn_1_D3BC(void)
{
    s16 turn;
    s16 i;

    if (GwSystem.turnNo < 0x34) {
        turn = GwSystem.turnNo;
        OSReport("# GRAPH DATA (%2d/%2d) -----------------------------\n", GwSystem.turnNo, GwSystem.turnMax);
        OSReport("# IDX STAR COIN\n");
        for (i = 0; i < 8; i++) {
            GwPlayer[i].starHist[turn - 1] = GwPlayer[i].star;
            GwPlayer[i].coinHist[turn - 1] = GwPlayer[i].coin;
            OSReport("# %3d %4d %4d\n", i, GwPlayer[i].star, GwPlayer[i].coin);
        }
        OSReport("# --------------------------------------------------\n");
        if (!SLSaveFlagGet()) {
            GwSystem.saveMode = 1;
        }
    }
    SLSaveBoardTurn();
}
