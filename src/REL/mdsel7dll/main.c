#include "dolphin.h"
#include "math.h"
#include "game/armem.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/*
 * mdsel7dll: the MP7 mode select menu (the six-choice screen).
 * Six model cards (3D models drawn into textures and shown as sprites), a guide character, a crowd
 * of walking characters and a dialog window set (HuWin) used for the mic and save prompts.
 * The choice picks one of six sibling overlays (data_80). The module preloads the directory of the
 * highlighted choice (data_98) in a background process while the player is still choosing.
 * The module also carries a model-motion math library (ease, bezier, move-and-face) shared in shape
 * with the other mdsel/mdsing menus.
 */

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

#define MDSEL_CHOICE_NUM 6
#define MDSEL_CARD_NUM 6
#define MDSEL_WALKER_NUM 8
#define MDSEL_SPROFS_NUM 32

/* Sprite group position, with the group's horizontal scale in the third slot. */
typedef struct MdselSprXform_s {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float scale;
} MDSEL_SPRXFORM; /* size 0xC */

/* One entry of the sprite offset registry (bss_4C0). fn_1_B9C adds x/y to the group's home position
 * every frame; member == -1 moves the whole group. */
typedef struct MdselSprOfs_s {
    /* 0x00 */ s16 active; /* nonzero when the slot is in use */
    /* 0x02 */ s16 src; /* group whose position is the home of this entry */
    /* 0x04 */ s16 grp; /* sprite group id */
    /* 0x06 */ s16 member; /* member index, -1 for the whole group */
    /* 0x08 */ float x; /* offset added to the group x */
    /* 0x0C */ float y; /* offset added to the group y */
} MDSEL_SPROFS; /* size 0x10 */

/* Per-card state (bss_34C), one per mode card. The card sprites are built by fn_1_2118. */
typedef struct MdselCard_s {
    /* 0x00 */ s16 grp; /* sprite group of the card */
    /* 0x02 */ s16 state; /* cleared when the card becomes the selected one */
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 dur; /* frames of the current state */
    /* 0x08 */ s16 cur; /* member shown (1..12) */
    /* 0x0A */ s16 prev; /* member fading out */
    /* 0x0C */ s16 next; /* member fading in */
    /* 0x0E */ s16 unkE;
    /* 0x10 */ float smooth; /* eases toward alpha, drives the member 0 transparency */
    /* 0x14 */ float alpha; /* 1.0 when idle, 0.0 for the selected card (see fn_1_1B60) */
} MDSEL_CARD; /* size 0x18 */

/* Walking character state (bss_2C). The first two entries are the foreground guides, the rest
 * wander the stage. Only the fields fn_1_45A0 initializes are mapped; fn_1_3250, fn_1_3884,
 * fn_1_3C88 and fn_1_4264 own the state machine. */
typedef struct MdselWalker_s {
    /* 0x00 */ s16 model; /* Hu3D model id */
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 model2; /* second model (a prop), set only for the last walker */
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 motWalk; /* motion id copied from mtnId[0] of the owner object */
    /* 0x0A */ s16 motIdle; /* motion id copied from mtnId[1] */
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 motProp; /* Hu3DMotionIDGet(model2) */
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 state;
    /* 0x16 */ s16 subState;
    /* 0x18 */ s16 timer;
    /* 0x1A */ s16 side; /* random 0/1: which way the guide crosses */
    /* 0x1C */ u8 unk1C[0x24 - 0x1C];
    /* 0x24 */ float motStart; /* motion time range played by state 1 */
    /* 0x28 */ float motEnd;
    /* 0x2C */ u8 unk2C[0x34 - 0x2C];
    /* 0x34 */ Vec pathA; /* guide path endpoints */
    /* 0x40 */ Vec pathB;
    /* 0x4C */ u8 unk4C[0x64 - 0x4C]; /* floats: angles, speeds (not yet mapped) */
} MDSEL_WALKER; /* size 0x64 */


/* Data directory numbers of the 24 sprite sheets read by fn_1_D18 (dir 0xB7, entries 0xF..0x26). */
u32 lbl_1_data_0[24] = {
    0xB7000F, 0xB70010, 0xB70011, 0xB70012, 0xB70013, 0xB70014, 0xB70015, 0xB70016,
    0xB70017, 0xB70018, 0xB70019, 0xB7001A, 0xB7001B, 0xB7001C, 0xB7001D, 0xB7001E,
    0xB7001F, 0xB70020, 0xB70021, 0xB70022, 0xB70023, 0xB70024, 0xB70025, 0xB70026,
};
s8 lbl_1_data_60[1] = { 1 }; /* sprite count of the single sprite group */
s8 lbl_1_data_61[7] = { 0, 0, 0, 0, 0, 0, 0 }; /* sprite rows: grp, member, anim, prio, bank */
/* Message ids (window message dir 7) for the six card descriptions. */
u32 lbl_1_data_68[MDSEL_CHOICE_NUM] = { 0x70002, 0x70003, 0x70005, 0x70004, 0x70006, 0x70007 };
/* Overlay ids entered for each choice. */
OMOVL lbl_1_data_80[MDSEL_CHOICE_NUM] = { 0x66, 0x68, 0x63, 0x64, 0x61, 0x65 };
/* Data directory preloaded for each choice (read while the player is deciding). */
u32 lbl_1_data_98[MDSEL_CHOICE_NUM] = { 0xB60000, 0xB80000, 0xB30000, 0xB40000, 0xB10000, 0xB50000 };

extern Vec lbl_1_data_29C[2];

MDSEL_SPROFS lbl_1_bss_4C0[MDSEL_SPROFS_NUM];
ANIMDATA *lbl_1_bss_460[24];
s16 lbl_1_bss_45E[1]; /* sprite group ids */
s16 lbl_1_bss_45C[1]; /* sprite id of the group's single member */
s8 lbl_1_bss_454[8]; /* [0] = highlighted/selected choice (0..5), rest cleared at setup */
Vec lbl_1_bss_448; /* camera vectors, see fn_1_778 */
Vec lbl_1_bss_43C;
Vec lbl_1_bss_430;
Vec lbl_1_bss_424;
Vec lbl_1_bss_418;
Vec lbl_1_bss_40C;
void *lbl_1_bss_3F4[6]; /* texture copy buffers for the model cards */
ANIMDATA *lbl_1_bss_3DC[6]; /* card sprite animations (killed by fn_1_24F0) */
MDSEL_CARD lbl_1_bss_34C[MDSEL_CARD_NUM];
MDSEL_WALKER lbl_1_bss_2C[MDSEL_WALKER_NUM];
/* unused: the 3 bytes of padding before bss_28's successor (walker array alignment) */
static s8 lbl_1_bss_29[3];
s8 lbl_1_bss_28; /* 1 once the preload process (fn_1_1B4) finished reading the chosen directory */
OMOBJ *lbl_1_bss_24; /* camera animation object */
OMOBJ *lbl_1_bss_20; /* six choice models object (fn_1_310C) */
OMOBJ *lbl_1_bss_1C; /* spare script object (created with bss_18) */
OMOBJ *lbl_1_bss_18; /* script object: mtnId[0] is the done flag, work[0] a frame counter */
OMOBJ *lbl_1_bss_14; /* crowd object (fn_1_45A0) */
OMOBJ *lbl_1_bss_10; /* guide character object (fn_1_2D28) */
OMOBJ *lbl_1_bss_C; /* card scene object (fn_1_26D0) */
OMOBJMAN *lbl_1_bss_8;
s32 lbl_1_bss_4; /* omovlstat on entry */
s32 lbl_1_bss_0; /* omovlevtno on entry */

/* ---- prototypes, address order ---- */
void fn_1_0(s16 index);
void fn_1_9C(s32 dataNum);
void fn_1_114(s32 dataNum);
void fn_1_160(void);
void fn_1_1B4(void);
void fn_1_22C(void);
void fn_1_2B4(void);
void fn_1_390(void);
void fn_1_3FC(void);
void fn_1_460(void);
void fn_1_464(void);
void fn_1_484(void);
void fn_1_598(void);
void fn_1_59C(void);
void fn_1_5F0(OMOBJ *obj);
void fn_1_778(void);
void fn_1_854(void);
void fn_1_8E8(void);
void fn_1_98C(s16 grpNo, MDSEL_SPRXFORM *out, s16 *prio);
void fn_1_A00(s16 grpNo, s16 member, s16 src, float x, float y);
void fn_1_AD8(s16 grpNo, s16 member);
void fn_1_B54(void);
void fn_1_B9C(OMOBJ *obj);
void fn_1_CC4(OMOBJ *obj);
void fn_1_D18(void);
void fn_1_FA8(s16 index, MDSEL_SPRXFORM *xform, s16 show);
void fn_1_1094(s16 index, s16 memberA, s16 memberB);
void fn_1_1154(s16 index, s16 memberNo, float x, float y, float scale, s16 group);
void fn_1_12F8(s16 index, s16 member);
void fn_1_1394(void);
void fn_1_13DC(s16 index, s16 prio);
void fn_1_1480(s16 index, s16 memberNo, s16 bank);
void fn_1_14CC(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end);
void fn_1_19F0(s16 value);
s16 fn_1_1A18(void);
void fn_1_1A50(OMOBJFUNC callback);
void fn_1_1AE4(void);
void fn_1_1B60(s16 mode);
void fn_1_1C54(s16 layerNo);
void fn_1_1D64(OMOBJ *obj);
void fn_1_2118(OMOBJ *obj);
void fn_1_24F0(void);
void fn_1_2548(s16 mode);
void fn_1_26A8(OMOBJ *obj);
void fn_1_26D0(OMOBJ *obj);
void fn_1_28DC(void);
void fn_1_2934(s16 show);
void fn_1_2998(OMOBJ *obj);
void fn_1_2AA8(void);
void fn_1_2B4C(OMOBJ *obj);
void fn_1_2BD4(s16 motion, float shift, u32 attr, s16 wait);
void fn_1_2C6C(s16 type);
void fn_1_2D28(OMOBJ *obj);
void fn_1_2F64(OMOBJ *obj);
void fn_1_3014(s16 show);
void fn_1_310C(OMOBJ *obj);
void fn_1_31D0(s16 show);
void fn_1_3250(MDSEL_WALKER *walker, s16 stateNum, Vec *center, float radius);
void fn_1_3884(MDSEL_WALKER *walker, char *name);
void fn_1_3C88(MDSEL_WALKER *walker, char *name, s16 dur);
void fn_1_4264(OMOBJ *obj);
void fn_1_45A0(OMOBJ *obj);
void fn_1_49CC(void);
void fn_1_4A24(void);
void fn_1_4BC8(void);
void ObjectSetup(void);
int _prolog(void);
void _epilog(void);
void fn_1_54C0(OMOBJ *obj, s32 index, s16 b, s32 c, s32 d, void *e);
s32 fn_1_6304(void);
void fn_1_630C(OMOBJ *obj);
void fn_1_65F4(OMOBJ *obj);
void fn_1_679C(OMOBJ *obj);
void fn_1_68E8(OMOBJ *obj);
void fn_1_691C(OMOBJ *obj);
void fn_1_6950(OMOBJ *obj);
void fn_1_6984(OMOBJ *obj);
s16 fn_1_69B8(void);
s16 fn_1_6C14(s16 type);
s16 fn_1_6CCC(void);
s16 fn_1_6D24(void);
s16 fn_1_6F2C(s16 mode);
s16 fn_1_7714(void);
float fn_1_798C(float a, float b, float c, float t);
float fn_1_79E8(float cur, float target, s16 frames);
float fn_1_7A70(float start, float end, float time, float duration);
float fn_1_7AB4(float start, float end, float time, float duration);
float fn_1_7B9C(float start, float end, float time, float duration);
float fn_1_7C78(float start, float end, float time, float duration);
float fn_1_7D54(float start, float end, float time, float duration);
void fn_1_7E4C(s16 *list, s16 num);
void fn_1_7F48(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration);
void fn_1_823C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration);
void fn_1_8608(HU3D_MODELID model, float rotY);
void fn_1_874C(HU3D_MODELID model, HuVecF *start, HuVecF *end, float time, float duration, float rotY);
void fn_1_8B6C(HU3D_MODELID model, HuVecF *start, HuVecF *control, HuVecF *end, float time, float duration, float rotY);
void fn_1_9074(s16 win);
void fn_1_90DC(s16 win);
void fn_1_9144(s16 win);
s16 fn_1_91CC(s16 win, s16 attr, s16 choices);
void fn_1_927C(s16 win, u32 mess, s16 speed, s16 flag);
void fn_1_9348(s16 win, u32 mess, s16 insert);
void fn_1_93B0(s16 mode, s16 pad);
void fn_1_9540(s16 prio);
void fn_1_95A4(s16 win, s16 x, s16 y, s16 w, s16 h);
void fn_1_9620(s16 prio);
void fn_1_97D8(u32 mess, s16 align);
void fn_1_98B0(void);
void fn_1_9944(s16 win);
void fn_1_9A84(void);
void fn_1_9B4C(void);
s16 fn_1_9BF8(s16 noCancel, s16 dflt);
void fn_1_9CC0(s16 win, u32 mess, s16 speed, s16 flag);
void fn_1_9EC4(s16 win, u32 mess, s16 insert);

/* Plays one of twelve system sound effects. */
void fn_1_0(s16 index)
{
    s32 se[12] = { 0x201, 0x1E9, 0x249, 0x2A9, 0x279, 0x1A1, 0x291, 0x1B9, 0x261, 0x1D1, 0x219, 0x231 };

    HuAudFXPlay(se[index]);
}

/* Loads a data directory into main RAM, copies it to ARAM, then frees the main RAM copy. */
void fn_1_9C(s32 dataNum)
{
    s16 stat = HuDataDirReadAsync(dataNum);

    while (!HuDataGetAsyncStat(stat)) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNum);
    while (HuARDMACheck()) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNum);
}

/* Starts reading a data directory and waits for the read to finish. */
void fn_1_114(s32 dataNum)
{
    s16 stat = HuDataDirReadAsync(dataNum);

    while (!HuDataGetAsyncStat(stat)) {
        HuPrcVSleep();
    }
}

/* Closes every data directory and prints the "KILL" memory report. */
void fn_1_160(void)
{
    HuDataDirCloseAll();
    OSReport("\n# KILL ---------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
    OSReport("# --------------------------------------------------\n\n");
}

/* Preload process: reads the data directory of the highlighted choice, then raises bss_28 and ends. */
void fn_1_1B4(void)
{
    s16 stat;
    u32 dir = lbl_1_data_98[lbl_1_bss_454[0]];

    stat = HuDataDirReadAsync(dir);
    while (!HuDataGetAsyncStat(stat)) {
        HuPrcVSleep();
    }
    lbl_1_bss_28 = 1;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Starts the preload process of the highlighted choice's directory. */
void fn_1_22C(void)
{
    lbl_1_bss_28 = 0;
    fn_1_160();
    HuPrcChildCreate(fn_1_1B4, 0x100, 0x4000, 0, lbl_1_bss_8);
}

/* Resets the preload state: frees the character data and the choice directories. */
void fn_1_2B4(void)
{
    s16 i;

    CharDataClose(-1);
    HuARDirFree(0x80000);
    HuARDirFree(0x90000);
    HuARDirFree(0xF0000);
    for (i = 0; i < MDSEL_CHOICE_NUM; i++) {
        if (lbl_1_data_98[i] != 0) {
            HuDataDirClose(lbl_1_data_98[i]);
        }
    }
    lbl_1_bss_28 = 0;
    OSReport("\n# INIT ---------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
    OSReport("# --------------------------------------------------\n\n");
}

/* Waits for the preload process (fn_1_1B4) and prints the "READ" memory report. */
void fn_1_390(void)
{
    do {
        HuPrcVSleep();
    } while (lbl_1_bss_28 == 0);
    OSReport("\n# READ ---------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
    OSReport("# --------------------------------------------------\n\n");
}

/* Per-choice enable flags (all set at setup; reserved for locked choices). */
u8 lbl_1_data_18C[MDSEL_CHOICE_NUM] = { 0, 0, 0, 0, 0, 0 };

/* Marks every choice as enabled. */
void fn_1_3FC(void)
{
    lbl_1_data_18C[0] = 1;
    lbl_1_data_18C[1] = 1;
    lbl_1_data_18C[2] = 1;
    lbl_1_data_18C[3] = 1;
    lbl_1_data_18C[4] = 1;
    lbl_1_data_18C[5] = 1;
}

void fn_1_460(void)
{
}

/* Selects the choice the caller entered with (bss_4 is the overlay stat). */
void fn_1_464(void)
{
    lbl_1_bss_454[0] = lbl_1_bss_4;
}

/* Enables every choice and selects the one the caller entered with (when entered with event 1). */
void fn_1_484(void)
{
    lbl_1_data_18C[0] = 1;
    lbl_1_data_18C[1] = 1;
    lbl_1_data_18C[2] = 1;
    lbl_1_data_18C[3] = 1;
    lbl_1_data_18C[4] = 1;
    lbl_1_data_18C[5] = 1;
    lbl_1_bss_454[0] = 0;
    lbl_1_bss_454[1] = 0;
    lbl_1_bss_454[2] = 0;
    lbl_1_bss_454[3] = 0;
    lbl_1_bss_454[4] = 0;
    lbl_1_bss_454[5] = 0;
    lbl_1_bss_454[6] = 0;
    lbl_1_bss_454[7] = 0;
    if (lbl_1_bss_0 == 1) {
        lbl_1_bss_454[0] = lbl_1_bss_4;
    }
}

void fn_1_598(void)
{
}

/* Creates the camera and its animation object. */
void fn_1_59C(void)
{
    Hu3DCameraCreate(1);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_8, 0x1000, 0, 0, -1, NULL);
}

/* Camera dolly objfunc: eases the camera Z from the pulled back position to the saved one. */
void fn_1_5F0(OMOBJ *obj)
{
    Vec pos;
    Vec up;
    Vec target;

    pos.x = lbl_1_bss_43C.x;
    pos.y = lbl_1_bss_43C.y;
    pos.z = fn_1_7AB4(lbl_1_bss_448.z, lbl_1_bss_43C.z, obj->work[0], 120.0f);
    up.x = lbl_1_bss_424.x;
    up.y = lbl_1_bss_424.y;
    up.z = lbl_1_bss_424.z;
    target.x = lbl_1_bss_40C.x;
    target.y = lbl_1_bss_40C.y;
    target.z = fn_1_7AB4(lbl_1_bss_418.z, lbl_1_bss_40C.z, obj->work[0], 120.0f);
    Hu3DCameraPosSetV(1, &pos, &up, &target);
    if (++obj->work[0] > 120) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        obj->objFunc = NULL;
    }
}

/* Starts the camera dolly: saves the camera, pulls it back 1000 and installs fn_1_5F0. */
void fn_1_778(void)
{
    OMOBJ *obj = lbl_1_bss_24;

    Hu3DCameraPosGet(1, &lbl_1_bss_448, &lbl_1_bss_430, &lbl_1_bss_418);
    Hu3DCameraPosGet(1, &lbl_1_bss_43C, &lbl_1_bss_424, &lbl_1_bss_40C);
    lbl_1_bss_43C.z -= 1000.0f;
    lbl_1_bss_40C.z -= 1000.0f;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = fn_1_5F0;
}

/* Creates the infinity light. */
void fn_1_854(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Creates the shadow camera. */
void fn_1_8E8(void)
{
    Vec v[3] = { { 0.0f, 3000.0f, 3000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&v[0], &v[1], &v[2]);
}

/* Reads the sprite group position and scale and, when requested, the first member's priority. */
void fn_1_98C(s16 grpNo, MDSEL_SPRXFORM *out, s16 *prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[grpNo];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];

    out->x = grp->pos.x;
    out->y = grp->pos.y;
    out->scale = grp->scale.x;
    if (prio) {
        *prio = spr->prio;
    }
}

/* Adds (or replaces) the registry entry of a group/member. */
void fn_1_A00(s16 grpNo, s16 member, s16 src, float x, float y)
{
    MDSEL_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpNo && ofs->member == member) {
            break;
        }
    }
    if (i == MDSEL_SPROFS_NUM) {
        for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
            if (ofs->active == 0) {
                break;
            }
        }
        if (i == MDSEL_SPROFS_NUM) {
            return;
        }
    }
    ofs->active = 1;
    ofs->x = x;
    ofs->y = y;
    ofs->src = src;
    ofs->grp = grpNo;
    ofs->member = member;
}

/* Removes the registry entry of a group/member. */
void fn_1_AD8(s16 grpNo, s16 member)
{
    MDSEL_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpNo && ofs->member == member) {
            ofs->active = 0;
        }
    }
}

/* Clears the sprite offset registry. */
void fn_1_B54(void)
{
    MDSEL_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        ofs->active = 0;
    }
}

/* Offset object function: moves every registered sprite to its source group's position plus offset. */
void fn_1_B9C(OMOBJ *obj)
{
    MDSEL_SPROFS *ofs;
    MDSEL_SPRXFORM xform;
    float x;
    float y;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        if (ofs->active != 0) {
            fn_1_98C(ofs->src, &xform, NULL);
            x = xform.x + ofs->x;
            y = xform.y + ofs->y;
            if (ofs->member == -1) {
                HuSprGrpPosSet(ofs->grp, x, y);
            } else {
                HuSprPosSet(ofs->grp, ofs->member, x, y);
            }
        }
    }
}

/* Init function of the sprite offset object: clears the registry and installs fn_1_B9C. */
void fn_1_CC4(OMOBJ *obj)
{
    MDSEL_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        ofs->active = 0;
    }
    obj->objFunc = fn_1_B9C;
}

/* Loads the 24 sprite sheets, builds the sprite group and creates the offset object. */
void fn_1_D18(void)
{
    s8 *row = lbl_1_data_61;
    s16 i;

    for (i = 0; i < 24; i++) {
        lbl_1_bss_460[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_data_0[i], 0x10000000, HEAP_DATA));
    }
    for (i = 0; i < 1; i++) {
        lbl_1_bss_45E[i] = HuSprGrpCreate(lbl_1_data_60[i]);
    }
    for (i = 0; i < 1; i++, row += 5) {
        lbl_1_bss_45C[i] = HuSprCreate(lbl_1_bss_460[row[2]], row[3], row[4]);
        HuSprGrpMemberSet(lbl_1_bss_45E[row[0]], row[1], lbl_1_bss_45C[i]);
        HuSprPosSet(lbl_1_bss_45E[row[0]], row[1], 0.0f, 0.0f);
        HuSprScaleSet(lbl_1_bss_45E[row[0]], row[1], 1.0f, 1.0f);
        HuSprZRotSet(lbl_1_bss_45E[row[0]], row[1], 0.0f);
    }
    for (i = 0; i < 1; i++) {
        HuSprGrpAttrSet(lbl_1_bss_45E[i], 4);
    }
    omAddObjEx(lbl_1_bss_8, 0x4000, 2, 2, -1, fn_1_CC4);
}

/* Sets the position and scale of a sprite group from an xform, then shows or hides it (-1 keeps it). */
void fn_1_FA8(s16 index, MDSEL_SPRXFORM *xform, s16 show)
{
    if (xform) {
        HuSprGrpPosSet(lbl_1_bss_45E[index], xform->x, xform->y);
        HuSprGrpScaleSet(lbl_1_bss_45E[index], xform->scale, xform->scale);
    }
    if (show != -1) {
        if (show == 0) {
            HuSprGrpAttrSet(lbl_1_bss_45E[index], HUSPR_ATTR_DISPOFF);
        } else {
            HuSprGrpAttrReset(lbl_1_bss_45E[index], HUSPR_ATTR_DISPOFF);
        }
    }
}

/* Hides the group and shows up to two of its members. */
void fn_1_1094(s16 index, s16 memberA, s16 memberB)
{
    HuSprGrpAttrSet(lbl_1_bss_45E[index], HUSPR_ATTR_DISPOFF);
    if (memberA != -1) {
        HuSprAttrReset(lbl_1_bss_45E[index], memberA, HUSPR_ATTR_DISPOFF);
    }
    if (memberB != -1) {
        HuSprAttrReset(lbl_1_bss_45E[index], memberB, HUSPR_ATTR_DISPOFF);
    }
}

/* Registers an offset (x, y) of a group/member relative to another group's position and scales it. */
void fn_1_1154(s16 index, s16 member, float x, float y, float scale, s16 group)
{
    fn_1_A00(lbl_1_bss_45E[index], member, lbl_1_bss_45E[group], x, y);
    if (member == -1) {
        HuSprGrpScaleSet(lbl_1_bss_45E[index], scale, scale);
    } else {
        HuSprScaleSet(lbl_1_bss_45E[index], member, scale, scale);
    }
}

/* Removes the registry entries of a group's member. */
void fn_1_12F8(s16 index, s16 member)
{
    s16 grpNo = lbl_1_bss_45E[index];
    MDSEL_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        if (ofs->active != 0 && ofs->grp == grpNo && ofs->member == member) {
            ofs->active = 0;
        }
    }
}

/* Same as fn_1_B54 (duplicate in the original). */
void fn_1_1394(void)
{
    MDSEL_SPROFS *ofs;
    s16 i;

    for (i = 0, ofs = lbl_1_bss_4C0; i < MDSEL_SPROFS_NUM; i++, ofs++) {
        ofs->active = 0;
    }
}

/* Sets the priority of every member of a group. */
void fn_1_13DC(s16 index, s16 prio)
{
    HUSPR_GROUP *grp = &HuSprGrpData[lbl_1_bss_45E[index]];
    s16 i;

    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(lbl_1_bss_45E[index], i, prio);
    }
}

/* Sets the bank of one member of the choice sprite group. */
void fn_1_1480(s16 index, s16 memberNo, s16 bank)
{
    HuSprBankSet(lbl_1_bss_45E[index], memberNo, bank);
}

/* Moves and scales a sprite group along start -> via (-> end when given) at frame `time` of `dur`. */
void fn_1_14CC(s16 index, s16 time, s16 dur, Vec *start, Vec *via, Vec *end)
{
    Vec v;

    if (!end) {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, via, sizeof(Vec));
        } else {
            v.x = fn_1_7AB4(start->x, via->x, time, dur);
            v.y = fn_1_7AB4(start->y, via->y, time, dur);
            v.z = fn_1_7AB4(start->z, via->z, time, dur);
        }
    } else {
        if (time <= 0) {
            memcpy(&v, start, sizeof(Vec));
        } else if (time >= dur) {
            memcpy(&v, end, sizeof(Vec));
        } else if (time <= dur / 2) {
            v.x = fn_1_7AB4(start->x, via->x, time, dur / 2);
            v.y = fn_1_7AB4(start->y, via->y, time, dur / 2);
            v.z = fn_1_7AB4(start->z, via->z, time, dur / 2);
        } else {
            v.x = fn_1_7AB4(via->x, end->x, time - dur / 2, dur / 2);
            v.y = fn_1_7AB4(via->y, end->y, time - dur / 2, dur / 2);
            v.z = fn_1_7AB4(via->z, end->z, time - dur / 2, dur / 2);
        }
    }
    HuSprGrpPosSet(lbl_1_bss_45E[index], v.x, v.y);
    HuSprGrpScaleSet(lbl_1_bss_45E[index], v.z, v.z);
}

/* Stores the script object's done flag. */
void fn_1_19F0(s16 value)
{
    OMOBJ *obj = lbl_1_bss_18;

    obj->mtnId[0] = value;
}

/* True once the script object's frame counter has reached ten. */
s16 fn_1_1A18(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    if (obj->work[0] >= 10) {
        return TRUE;
    }
    return FALSE;
}

/* Runs a callback on the script object and waits for it to raise the done flag. */
void fn_1_1A50(OMOBJFUNC callback)
{
    OMOBJ *obj = lbl_1_bss_18;

    fn_1_19F0(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = callback;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

/* Creates the two script objects. */
void fn_1_1AE4(void)
{
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_8, 0x1000, 2, 2, -1, NULL);
}

/* Resets the card alpha; mode != 0 also hides the selected card and clears its state. */
void fn_1_1B60(s16 mode)
{
    s16 i;

    if (mode == 0) {
        for (i = 0; i < MDSEL_CARD_NUM; i++) {
            lbl_1_bss_34C[i].alpha = 1.0f;
        }
    } else {
        for (i = 0; i < MDSEL_CARD_NUM; i++) {
            lbl_1_bss_34C[i].alpha = 1.0f;
        }
        lbl_1_bss_34C[lbl_1_bss_454[0]].alpha = 0.0f;
        lbl_1_bss_34C[lbl_1_bss_454[0]].state = 0;
    }
}

/* Layer hook: copies six 128x128 framebuffer regions into the card texture buffers. */
void fn_1_1C54(s16 layerNo)
{
    s16 rect[6][2] = { { 8, 0 }, { 8, 128 }, { 8, 256 }, { 150, 0 }, { 150, 128 }, { 150, 256 } };
    s16 i;

    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        GXSetTexCopySrc(rect[i][0], rect[i][1], 128, 128);
        GXSetTexCopyDst(128, 128, GX_TF_RGBA8, GX_FALSE);
        GXCopyTex(lbl_1_bss_3F4[i], GX_FALSE);
    }
}

/* Per-frame update of the six card sprites: cycles the shown member (state 1 fades the old member
 * out, state 2 holds) and eases the card's own transparency toward its alpha. */
void fn_1_1D64(OMOBJ *obj)
{
    s16 i;
    s16 j;
    MDSEL_CARD *card;
    float tp;

    i = 0;
    card = &lbl_1_bss_34C[i];
    for (; i < MDSEL_CARD_NUM; i++, card++) {
        switch (card->state) {
            case 0:
                card->cur = 2;
                card->state = 2;
                card->timer = 0;
                card->dur = 60;
                card->prev = (s16)card->cur;
                card->next = card->cur + 1;
                if (card->next > 12) {
                    card->next = 1;
                }
                for (j = 1; j < 13; j++) {
                    HuSprAttrSet(card->grp, j, HUSPR_ATTR_DISPOFF);
                    HuSprTPLvlSet(card->grp, j, 0.0f);
                }
                HuSprPriSet(card->grp, card->prev, 5);
                HuSprPriSet(card->grp, card->next, 9);
                HuSprAttrReset(card->grp, card->prev, HUSPR_ATTR_DISPOFF);
                HuSprAttrReset(card->grp, card->next, HUSPR_ATTR_DISPOFF);
                HuSprTPLvlSet(card->grp, card->prev, 1.0f);
                HuSprTPLvlSet(card->grp, card->next, 1.0f);
                break;
            case 1:
                tp = fn_1_7A70(1.0f, 0.0f, card->timer, card->dur);

                HuSprTPLvlSet(card->grp, card->prev, tp);
                if (++card->timer > card->dur) {
                    card->state = 2;
                    card->timer = 0;
                    card->dur = 180;
                }
                break;
            case 2:
                if (++card->timer > card->dur) {
                    card->state = 1;
                    card->timer = 0;
                    card->dur = 10;
                    card->prev = (s16)card->cur;
                    card->next = card->cur + 1;
                    if (card->next > 12) {
                        card->next = 1;
                    }
                    card->cur++;
                    if (card->cur > 12) {
                        card->cur = 1;
                    }
                    for (j = 1; j < 13; j++) {
                        HuSprAttrSet(card->grp, j, HUSPR_ATTR_DISPOFF);
                        HuSprTPLvlSet(card->grp, j, 0.0f);
                    }
                    HuSprPriSet(card->grp, card->prev, 5);
                    HuSprPriSet(card->grp, card->next, 9);
                    HuSprAttrReset(card->grp, card->prev, HUSPR_ATTR_DISPOFF);
                    HuSprAttrReset(card->grp, card->next, HUSPR_ATTR_DISPOFF);
                    HuSprTPLvlSet(card->grp, card->prev, 1.0f);
                    HuSprTPLvlSet(card->grp, card->next, 1.0f);
                }
                break;
        }
        tp = card->smooth = fn_1_79E8(card->smooth, card->alpha, 5);
        HuSprTPLvlSet(card->grp, 0, tp);
    }
}

/* Builds the six card sprites: texture buffers filled by the layer hook, animations bound to the
 * card model as ci8t01..ci8t06, and one 13-member sprite group per card. */
void fn_1_2118(OMOBJ *obj)
{
    s16 spr[MDSEL_CARD_NUM][13] = {
        { 0, 1, 0, 2, 0, 3, 0, 1, 0, 2, 0, 3, 0 },
        { 4, 5, 4, 6, 4, 7, 4, 5, 4, 6, 4, 7, 4 },
        { 8, 9, 8, 10, 8, 11, 8, 9, 8, 10, 8, 11, 8 },
        { 12, 13, 12, 14, 12, 15, 12, 13, 12, 14, 12, 15, 12 },
        { 16, 17, 16, 18, 16, 17, 16, 18, 16, 17, 16, 18, 16 },
        { 20, 21, 20, 21, 20, 21, 20, 21, 20, 21, 20, 21, 20 },
    };
    s16 i;
    s16 j;
    MDSEL_CARD *card;
    HUSPR_GROUPID grp;

    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        lbl_1_bss_3F4[i] = HuMemDirectMallocNum(HEAP_SYSTEM, GXGetTexBufferSize(128, 128, GX_TF_RGBA8, GX_FALSE, 0), 0x10000000);
        lbl_1_bss_3DC[i] = HuSprAnimMake(128, 128, 0);
        lbl_1_bss_3DC[i]->bmp->data = lbl_1_bss_3F4[i];
    }
    Hu3DAnimCreate(lbl_1_bss_3DC[0], obj->mdlId[0], "ci8t01");
    Hu3DAnimCreate(lbl_1_bss_3DC[1], obj->mdlId[0], "ci8t02");
    Hu3DAnimCreate(lbl_1_bss_3DC[2], obj->mdlId[0], "ci8t03");
    Hu3DAnimCreate(lbl_1_bss_3DC[3], obj->mdlId[0], "ci8t04");
    Hu3DAnimCreate(lbl_1_bss_3DC[4], obj->mdlId[0], "ci8t05");
    Hu3DAnimCreate(lbl_1_bss_3DC[5], obj->mdlId[0], "ci8t06");
    Hu3DLayerHookSet(1, fn_1_1C54);
    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        card = &lbl_1_bss_34C[i];
        grp = card->grp = HuSprGrpCreate(20);
        for (j = 0; j < 13; j++) {
            HUSPRID spr_id = HuSprCreate(lbl_1_bss_460[spr[i][j]], j, 0);

            HuSprGrpMemberSet(grp, j, spr_id);
            HuSprDrawNoSet(grp, j, 127);
        }
        for (j = 0; j < 13; j++) {
            HuSprAttrSet(grp, j, HUSPR_ATTR_DISPOFF);
            HuSprTPLvlSet(grp, j, 0.0f);
        }
        HuSprAttrReset(grp, 0, HUSPR_ATTR_DISPOFF);
        HuSprTPLvlSet(grp, 0, 1.0f);
        HuSprGrpPosSet(grp, (i / 3) * 128 + 64, (i % 3) * 128 + 64);
        HuSprGrpScaleSet(grp, 0.9f, 0.9f);
        card->smooth = 1.0f;
        card->alpha = 1.0f;
    }
}

/* Home positions of the six model cards. */
Vec lbl_1_data_1BC[MDSEL_CHOICE_NUM] = {
    { -250.0f, 460.0f, -412.5f }, { 0.0f, 460.0f, -412.5f }, { 250.0f, 460.0f, -412.5f },
    { -250.0f, 233.0f, -412.5f }, { 0.0f, 233.0f, -412.5f }, { 250.0f, 233.0f, -412.5f },
};
/* Spawn corners of the wandering crowd. */
Vec lbl_1_data_204[4] = {
    { -1400.0f, 0.0f, -1000.0f }, { 1400.0f, 0.0f, -1000.0f },
    { -1400.0f, 700.0f, -1000.0f }, { 1400.0f, 700.0f, -1000.0f },
};

/* Frees the six card sprite animations. */
void fn_1_24F0(void)
{
    s16 i;

    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        HuSprAnimKill(lbl_1_bss_3DC[i]);
    }
}

/* Card scene model view setup; mode 0 (first entry) also resets the camera to the pulled back spot. */
void fn_1_2548(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_C;
    s16 i;

    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        }
        if (lbl_1_bss_0 == 1) {
            Hu3DCameraPosGet(1, &lbl_1_bss_43C, &lbl_1_bss_424, &lbl_1_bss_40C);
            lbl_1_bss_43C.z -= 1000.0f;
            lbl_1_bss_40C.z -= 1000.0f;
            Hu3DCameraPosSetV(1, &lbl_1_bss_43C, &lbl_1_bss_424, &lbl_1_bss_40C);
        }
    }
}

/* Object function wrapper for the card update. */
void fn_1_26A8(OMOBJ *obj)
{
    fn_1_1D64(obj);
}
/* Init objfunc of the card object (bss_C): loads the three card models (data dir 0xB7), sets up
 * the camera pull-back when the menu is re-entered, builds the card sprites and installs fn_1_26A8. */
void fn_1_26D0(OMOBJ *obj)
{
    s16 i;
    OMOBJ *cardObj;
    s16 j;

    for (i = 0; i < 3; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB70000 + i, 0x10000000, HEAP_DATA));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
        Hu3DModelLayerSet(obj->mdlId[i], 5);
    }
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    cardObj = lbl_1_bss_C;
    Hu3DModelCameraInfoSet(cardObj->mdlId[0], 1);
    for (j = 0; j < 3; j++) {
        Hu3DModelAttrReset(cardObj->mdlId[j], 1);
        Hu3DMotionShiftSet(cardObj->mdlId[j], cardObj->mtnId[j], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    if (lbl_1_bss_0 == 1) {
        Hu3DCameraPosGet(1, &lbl_1_bss_43C, &lbl_1_bss_424, &lbl_1_bss_40C);
        lbl_1_bss_43C.z -= 1000.0f;
        lbl_1_bss_40C.z -= 1000.0f;
        Hu3DCameraPosSetV(1, &lbl_1_bss_43C, &lbl_1_bss_424, &lbl_1_bss_40C);
    }
    fn_1_2118(obj);
    obj->objFunc = fn_1_26A8;
    omSetStatBit(obj, 0x100);
}


/* Duplicate of fn_1_24F0. */
void fn_1_28DC(void)
{
    s16 i;

    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        HuSprAnimKill(lbl_1_bss_3DC[i]);
    }
}

/* Shows (show != 0) or hides (show == 0) the guide character's first model. */
void fn_1_2934(s16 show)
{
    OMOBJ *obj = lbl_1_bss_10;

    if (show == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

void fn_1_2998(OMOBJ *obj)
{
    Vec v[2] = { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, -200.0f } };

    fn_1_874C(obj->mdlId[0], &v[0], &v[1], obj->work[0], 60.0f, 30.0f);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->work[1] = 1;
        obj->objFunc = NULL;
    }
}

void fn_1_2AA8(void)
{
    OMOBJ *obj = lbl_1_bss_10;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = fn_1_2998;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
}

void fn_1_2B4C(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

void fn_1_2BD4(s16 motion, float shift, u32 attr, s16 wait)
{
    OMOBJ *obj = lbl_1_bss_10;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], 0.0f, shift, attr);
    if (wait != -1) {
        obj->work[0] = wait;
        obj->objFunc = fn_1_2B4C;
    }
}

void fn_1_2C6C(s16 type)
{
    OMOBJ *obj;

    if (type == 1) {
        HuAudFXPlay(0x347);
    }
    if (type == 2) {
        HuAudFXPlay(0x348);
    }
    if (type == 3) {
        HuAudFXPlay(0x349);
    }
    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], 0.0f, 10.0f, 0);
    obj->work[0] = 0;
    obj->objFunc = fn_1_2B4C;
}

/* Init objfunc of the guide object (bss_10): creates the guide model and its three motions, puts
 * it on the layer/shadow and places it (a different spot when the menu is entered fresh). */
void fn_1_2D28(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB70005, 0x10000000, HEAP_DATA));
    for (i = 0; i < 3; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB70006 + i, 0x10000000, HEAP_DATA));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelLayerSet(obj->mdlId[0], 5);
    Hu3DModelShadowSet(obj->mdlId[0]);
    if (lbl_1_bss_0 == 0) {
        Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 300.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    } else {
        Hu3DModelPosSet(obj->mdlId[0], -290.0f, 0.0f, -200.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 30.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void fn_1_2F64(OMOBJ *obj)
{
    Vec pos;

    pos.x = lbl_1_data_1BC[lbl_1_bss_454[0]].x;
    pos.y = lbl_1_data_1BC[lbl_1_bss_454[0]].y;
    pos.z = lbl_1_data_1BC[lbl_1_bss_454[0]].z;
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
}

void fn_1_3014(s16 show)
{
    OMOBJ *obj = lbl_1_bss_20;
    Vec pos;

    if (show == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
    pos.x = lbl_1_data_1BC[lbl_1_bss_454[0]].x;
    pos.y = lbl_1_data_1BC[lbl_1_bss_454[0]].y;
    pos.z = lbl_1_data_1BC[lbl_1_bss_454[0]].z;
    Hu3DModelPosSetV(obj->mdlId[0], &pos);
    obj->objFunc = fn_1_2F64;
}

/* Init objfunc of the cursor object (bss_20): creates the cursor model (hidden until shown). */
void fn_1_310C(OMOBJ *obj)
{
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB70004, 0x10000000, HEAP_DATA));
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    Hu3DModelLayerSet(obj->mdlId[0], 5);
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void fn_1_31D0(s16 show)
{
    MDSEL_WALKER *w = NULL;
    s16 i = 0;

    for (w = lbl_1_bss_2C; i < 8; i++, w++) {
        if (show == 0) {
            Hu3DModelAttrSet(w->model, 1);
        } else {
            Hu3DModelAttrReset(w->model, 1);
        }
    }
}

/* Wandering walker: state 0 picks a random state (1 idle, 2 walk, 3 turn), a duration and a point on a
 * ring around center; 1 waits, 2 walks pathA to pathB (pathB is the target), 3 turns in place. */
void fn_1_3250(MDSEL_WALKER *walker, s16 stateNum, Vec *center, float radius)
{
    Vec v;
    float ang;
    float r;
    switch (walker->state) {
        case 0:
            walker->state = frandmod(stateNum) + 1;
            walker->subState = 0;
            walker->timer = frandmod(180) + 180;
            Hu3DModelPosGet(walker->model, &walker->pathA);
            ang = 360.0f * frandf();
            r = radius + 50.0f * frandf();
            walker->pathB.x = center->x + r * sin(M_PI * ang / 180.0);
            walker->pathB.y = center->y;
            walker->pathB.z = center->z + r * cos(M_PI * ang / 180.0);
            Hu3DModelRotGet(walker->model, &v);
            if (v.y < 0.0f) {
                v.y += 360.0f;
            }
            if (v.y >= 360.0f) {
                v.y -= 360.0f;
            }
            Hu3DModelRotSetV(walker->model, &v);
            walker->motStart = v.y;
            walker->motEnd = v.y + (180.0f * frandf() - 90.0f);
            if (radius == 0.0f && walker->state == 2) {
                walker->state = 3;
            }
            if (walker->state == 2) {
                v.x = walker->pathA.x - walker->pathB.x;
                v.y = walker->pathA.y - walker->pathB.y;
                v.z = walker->pathA.z - walker->pathB.z;
                walker->timer = 0.75f * sqrtf(v.x * v.x + v.z * v.z);
                if (walker->timer <= 30) {
                    walker->state = 1;
                    walker->subState = 0;
                    walker->timer = frandmod(180) + 180;
                    Hu3DMotionShiftSet(walker->model, walker->motWalk, 0.0f, 10.0f, 0x40000001);
                    ang = 1.0f + 2.0f * frandf();
                    Hu3DMotionShiftSpeedSet(walker->model, ang);
                } else {
                    Hu3DMotionShiftSet(walker->model, walker->motIdle, 0.0f, 10.0f, 0x40000001);
                }
            } else {
                Hu3DMotionShiftSet(walker->model, walker->motWalk, 0.0f, 10.0f, 0x40000001);
                ang = 1.0f + 2.0f * frandf();
                    Hu3DMotionShiftSpeedSet(walker->model, ang);
            }
            break;
        case 1:
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 2:
            fn_1_874C(walker->model, &walker->pathA, &walker->pathB, walker->subState, walker->timer, 30.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 3:
            ang = fn_1_7A70(walker->motStart, walker->motEnd, walker->subState, walker->timer);
            Hu3DModelRotSet(walker->model, 0.0f, ang, 0.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
    }
}

void fn_1_3884(MDSEL_WALKER *walker, char *name)
{
    Vec pos;
    Vec objPos;
    Vec rot;
    Vec outRot;
    float speed;

    Hu3DModelPosGet(walker->model, &pos);
    Hu3DModelRotGet(walker->model, &rot);
    Hu3DModelObjPosGet(walker->model2, name, &objPos);
    pos.x -= objPos.x;
    pos.y -= objPos.y;
    pos.z -= objPos.z;
    speed = sqrtf(pos.z * pos.z + (pos.x * pos.x + pos.y * pos.y));
    speed *= 0.5f;
    if (speed < 1.0f) {
        speed = 1.0f;
    }
    if (speed > 36.0f) {
        speed = 36.0f;
    }
    if (sqrtf(pos.y * pos.y) >= 0.5f) {
        speed = 2.25f;
    }
    Hu3DMotionSpeedSet(walker->model, speed);
    outRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - outRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - outRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    outRot.x = rot.x;
    outRot.y = fn_1_79E8(rot.y, outRot.y, 5);
    outRot.z = rot.z;
    Hu3DModelPosSetV(walker->model, &objPos);
    Hu3DModelRotSetV(walker->model, &outRot);
}

/* Walker state: 0 starts a random flip and motion sweep, 1 plays the sweep, 2 idles. Then the
 * walker is glued to the named object of its prop model, facing the way it moved. */
void fn_1_3C88(MDSEL_WALKER *walker, char *name, s16 dur)
{
    Vec outRot;
    Vec rot;
    Vec objPos;
    Vec pos;
    float speed;
    float t;

    switch (walker->state) {
        case 0:
            walker->state = 1;
            walker->subState = 0;
            walker->timer = dur;
            if ((u32) frandmod(2) == 0) {
                Hu3DModelScaleSet(walker->model2, -1.0f, 1.0f, 1.0f);
            } else {
                Hu3DModelScaleSet(walker->model2, 1.0f, 1.0f, 1.0f);
            }
            if ((u32) frandmod(2) == 0) {
                walker->motStart = 0.0f;
                walker->motEnd = Hu3DMotionMaxTimeGet(walker->model2);
            } else {
                walker->motEnd = 0.0f;
                walker->motStart = Hu3DMotionMaxTimeGet(walker->model2);
            }
            break;
        case 1:
            t = fn_1_7A70(walker->motStart, walker->motEnd, walker->subState, walker->timer);
            Hu3DMotionTimeSet(walker->model2, t);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
                walker->subState = 0;
                walker->timer = 3600;
            }
            break;
        case 2:
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
    }
    Hu3DModelPosGet(walker->model, &pos);
    Hu3DModelRotGet(walker->model, &rot);
    Hu3DModelObjPosGet(walker->model2, name, &objPos);
    pos.x -= objPos.x;
    pos.y -= objPos.y;
    pos.z -= objPos.z;
    speed = sqrtf(pos.z * pos.z + (pos.x * pos.x + pos.y * pos.y));
    speed *= 0.5f;
    if (speed < 1.0f) {
        speed = 1.0f;
    }
    if (speed > 36.0f) {
        speed = 36.0f;
    }
    if (sqrtf(pos.y * pos.y) >= 0.5f) {
        speed = 2.25f;
    }
    Hu3DMotionSpeedSet(walker->model, speed);
    outRot.y = -(180.0 * (atan2(pos.x, -pos.z) / M_PI));
    if (rot.y - outRot.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - outRot.y < -180.0f) {
        rot.y += 360.0f;
    }
    outRot.x = rot.x;
    outRot.y = fn_1_79E8(rot.y, outRot.y, 5);
    outRot.z = rot.z;
    Hu3DModelPosSetV(walker->model, &objPos);
    Hu3DModelRotSetV(walker->model, &outRot);
}

/* Drives the two foreground guides across the stage, then the prop walker. */
void fn_1_4264(OMOBJ *obj)
{
    MDSEL_WALKER *walker;
    s16 i;

    for (i = 0; i < 2; i++) {
        walker = &lbl_1_bss_2C[i];
        switch (walker->state) {
            case 0:
                walker->state = 1;
                walker->subState = 0;
                walker->timer = 1800;
                walker->side = frandmod(2);
                if (i == 0) {
                    walker->timer = 2700;
                    walker->pathA.x = lbl_1_data_204[0].x;
                    walker->pathA.y = lbl_1_data_204[0].y;
                    walker->pathA.z = lbl_1_data_204[0].z;
                    walker->pathB.x = lbl_1_data_204[1].x;
                    walker->pathB.y = lbl_1_data_204[1].y;
                    walker->pathB.z = lbl_1_data_204[1].z;
                } else {
                    walker->timer = 1800;
                    walker->pathA.x = lbl_1_data_204[2].x;
                    walker->pathA.y = lbl_1_data_204[2].y;
                    walker->pathA.z = lbl_1_data_204[2].z;
                    walker->pathB.x = lbl_1_data_204[3].x;
                    walker->pathB.y = lbl_1_data_204[3].y;
                    walker->pathB.z = lbl_1_data_204[3].z;
                }
                if (walker->side == 0) {
                    Hu3DModelPosSetV(walker->model, &walker->pathA);
                } else {
                    Hu3DModelPosSetV(walker->model, &walker->pathB);
                }
                Hu3DModelAttrReset(walker->model, 1);
                break;
            case 1:
                if (walker->side == 0) {
                    fn_1_874C(walker->model, &walker->pathA, &walker->pathB, walker->subState, walker->timer, 30.0f);
                } else {
                    fn_1_874C(walker->model, &walker->pathB, &walker->pathA, walker->subState, walker->timer, 30.0f);
                }
                if (++walker->subState > walker->timer) {
                    walker->state = 2;
                    walker->subState = 0;
                    walker->timer = 1800;
                }
                break;
            case 2:
                if (++walker->subState > walker->timer) {
                    walker->state = 0;
                }
                break;
        }
    }
    i = 2;
    walker = &lbl_1_bss_2C[i];
    fn_1_3C88(walker, "N01", frandmod(400) + 1600);
}

/* Builds the crowd: two guide models with their motions, eight wanderers, and the prop walker. */
void fn_1_45A0(OMOBJ *obj)
{
    MDSEL_WALKER *walker;
    float scale;
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB70009, 0x10000000, HEAP_DATA));
    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB70009, 0x10000000, HEAP_DATA));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB7000A, 0x10000000, HEAP_DATA));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB7000B, 0x10000000, HEAP_DATA));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[1], HuDataSelHeapReadNum(0xB7000C, 0x10000000, HEAP_DATA));
    obj->mtnId[3] = Hu3DJointMotion(obj->mdlId[1], HuDataSelHeapReadNum(0xB7000D, 0x10000000, HEAP_DATA));
    i = 0;
    walker = lbl_1_bss_2C;
    for (; i < MDSEL_WALKER_NUM; i++, walker++) {
        walker->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB70009, 0x10000000, HEAP_DATA));
        walker->motWalk = obj->mtnId[0];
        walker->motIdle = obj->mtnId[1];
        scale = 1.0f + 0.2f * frandf();
        Hu3DModelPosSet(walker->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(walker->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(walker->model, scale, scale, scale);
        Hu3DModelAttrSet(walker->model, 1);
        Hu3DMotionShiftSet(walker->model, walker->motWalk, 0.0f, 0.0f, 0);
        Hu3DModelShadowSet(walker->model);
        Hu3DModelLayerSet(walker->model, 5);
    }
    for (i = 0; i < 2; i++) {
        walker = &lbl_1_bss_2C[i];
        scale = 360.0f * frandf();
        Hu3DModelPosSet(walker->model, 50000.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(walker->model, 0.0f, scale, 0.0f);
        Hu3DModelAttrReset(walker->model, 1);
        Hu3DMotionShiftSet(walker->model, walker->motIdle, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    Hu3DModelShadowReset(lbl_1_bss_2C[0].model);
    Hu3DModelShadowReset(lbl_1_bss_2C[1].model);
    i = 2;
    walker = &lbl_1_bss_2C[i];
    walker->model2 = Hu3DModelCreate(HuDataSelHeapReadNum(0xB7000E, 0x10000000, HEAP_DATA));
    walker->motProp = Hu3DMotionIDGet(walker->model2);
    Hu3DMotionShiftSet(walker->model2, walker->motProp, 0.0f, 0.0f, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(walker->model, 1);
    Hu3DMotionShiftSet(walker->model, walker->motIdle, 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    Hu3DModelAttrSet(obj->mdlId[1], 1);
    obj->objFunc = fn_1_4264;
    omSetStatBit(obj, 0x100);
}

/* Duplicate of fn_1_24F0. */
void fn_1_49CC(void)
{
    s16 i;

    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        HuSprAnimKill(lbl_1_bss_3DC[i]);
    }
}

/* Leave process: wipe out, free the card sprites, then either quit to the previous overlay (-1
 * sentinel case 0) or read the chosen directory and call the chosen mode overlay. */
void fn_1_4A24(void)
{
    s16 mode;
    s16 i;
    OMOVLHIS *his;

    mode = fn_1_7714();
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_OUT, 0, 60);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    for (i = 0; i < MDSEL_CARD_NUM; i++) {
        HuSprAnimKill(lbl_1_bss_3DC[i]);
    }
    switch (mode) {
        case 0:
            HuDataDirCloseAll();
            OSReport("\n# KILL ---------------------------------------------\n");
            HuAMemDump();
            HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
            OSReport("# --------------------------------------------------\n\n");
            omOvlReturnEx(1, 1);
            break;
        case 1:
            his = omOvlHisGet(0);
            omOvlHisChg(0, his->ovl, 1, lbl_1_bss_454[0]);
            do {
                HuPrcVSleep();
            } while (lbl_1_bss_28 == 0);
            OSReport("\n# READ ---------------------------------------------\n");
            HuAMemDump();
            HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
            OSReport("# --------------------------------------------------\n\n");
            omOvlCallEx(lbl_1_data_80[lbl_1_bss_454[0]], 1, 0, 0);
            break;
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Builds the scene: object manager, enabled choices, camera, light, shadow, sprites, windows and
 * the objects for the cards, guide, crowd and cursor, then starts the main process. */
void fn_1_4BC8(void)
{
    lbl_1_bss_8 = omInitObjMan(32, 0x2000);
    omGameSysInit(lbl_1_bss_8);
    fn_1_484();
    fn_1_59C();
    fn_1_854();
    fn_1_8E8();
    fn_1_D18();
    fn_1_9620(10);
    fn_1_1AE4();
    lbl_1_bss_C = omAddObjEx(lbl_1_bss_8, 0x1000, 16, 16, -1, fn_1_26D0);
    lbl_1_bss_10 = omAddObjEx(lbl_1_bss_8, 0x1000, 16, 16, -1, fn_1_2D28);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_8, 0x1000, 16, 16, -1, fn_1_45A0);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_8, 0x1000, 16, 16, -1, fn_1_310C);
    HuPrcChildCreate(fn_1_4A24, 0x3000, 0x3000, 0, lbl_1_bss_8);
}

/* Entry body of the module: prints banners, saves the entry event/status, frees the character and
 * ARAM directories, closes the choice directories, clears the mode flags and builds the scene. */
void ObjectSetup(void)
{
    s16 i;

    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-SYS-??? MODE SELECT\n");
    OSReport("# --------------------------------------------------\n");
    lbl_1_bss_0 = omovlevtno;
    lbl_1_bss_4 = omovlstat;
    CharDataClose(-1);
    HuARDirFree(0x80000);
    HuARDirFree(0x90000);
    HuARDirFree(0xF0000);
    for (i = 0; i < MDSEL_CHOICE_NUM; i++) {
        if (lbl_1_data_98[i] != 0) {
            HuDataDirClose(lbl_1_data_98[i]);
        }
    }
    lbl_1_bss_28 = 0;
    OSReport("\n# INIT ---------------------------------------------\n");
    HuAMemDump();
    HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
    OSReport("# --------------------------------------------------\n\n");
    _SetFlag(5);
    _ClearFlag(0x1000F);
    _ClearFlag(0x10010);
    _ClearFlag(0x10011);
    _ClearFlag(0x10012);
    _ClearFlag(0x10014);
    _ClearFlag(0x30001);
    _ClearFlag(0x30002);
    _ClearFlag(0x30003);
    _ClearFlag(0x30004);
    _ClearFlag(0x30006);
    _ClearFlag(0x30007);
    MgInstExitF = 0;
    MgPauseExitF = 0;
    MgExitReq = 0;
    fn_1_4BC8();
}

Vec lbl_1_data_29C[2] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; /* group animator key points */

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

/* Group animator: plays the fn_1_14CC path (data_29C[c] -> data_29C[d] -> data_29C[e], e == -1 for
   a single segment) on sprite group `index`, timed from obj->work[0] (offset by work[2] * 5 when `b`). */
void fn_1_54C0(OMOBJ *obj, s32 index, s16 b, s32 c, s32 d, void *e)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 base;

    if (b) {
        dur = 20;
    }
    base = 0;
    if (b) {
        base = obj->work[2];
    }
    if ((s16)(s32)e == -1) {
        fn_1_14CC(index, time - base * 5, dur, &lbl_1_data_29C[(s16)c], &lbl_1_data_29C[(s16)d], NULL);
    } else {
        fn_1_14CC(index, time - base * 5, dur, &lbl_1_data_29C[(s16)c], &lbl_1_data_29C[(s16)d],
                  &lbl_1_data_29C[(s16)(s32)e]);
    }
}

s32 fn_1_6304(void)
{
    return TRUE;
}

/* Choice cursor: moves the selection over the 3x2 card grid (wrapping) and, on a move, restarts
 * the highlight (selected card alpha 0, the others 1). work[0] throttles the repeat. */
void fn_1_630C(OMOBJ *obj)
{
    s16 i;

    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            lbl_1_bss_454[0] -= 3;
            if (lbl_1_bss_454[0] <= -1) {
                lbl_1_bss_454[0] += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            lbl_1_bss_454[0] += 3;
            if (lbl_1_bss_454[0] >= 6) {
                lbl_1_bss_454[0] -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--lbl_1_bss_454[0] <= -1) {
                lbl_1_bss_454[0] += 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++lbl_1_bss_454[0] >= 6) {
                lbl_1_bss_454[0] -= 6;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    if (obj->work[1] == 1) {
        for (i = 0; i < MDSEL_CARD_NUM; i++) {
            lbl_1_bss_34C[i].alpha = 1.0f;
        }
        lbl_1_bss_34C[lbl_1_bss_454[0]].alpha = 0.0f;
        lbl_1_bss_34C[lbl_1_bss_454[0]].state = 0;
    }
}

/* Script callback: shows the choice models, parks the highlight on the selected card and hands
 * the script object over to the cursor handler fn_1_630C. */
void fn_1_65F4(OMOBJ *obj)
{
    Vec pos;
    OMOBJ *models = lbl_1_bss_20;

    Hu3DModelAttrReset(models->mdlId[0], 1);
    pos.x = lbl_1_data_1BC[lbl_1_bss_454[0]].x;
    pos.y = lbl_1_data_1BC[lbl_1_bss_454[0]].y;
    pos.z = lbl_1_data_1BC[lbl_1_bss_454[0]].z;
    Hu3DModelPosSetV(models->mdlId[0], &pos);
    models->objFunc = fn_1_2F64;
    fn_1_1B60(1);
    obj->objFunc = fn_1_630C;
    fn_1_19F0(1);
}

/* Script callback: hides the choice models again and ends itself, raising the done flag. */
void fn_1_679C(OMOBJ *obj)
{
    Vec pos;
    OMOBJ *models = lbl_1_bss_20;

    Hu3DModelAttrSet(models->mdlId[0], 1);
    pos.x = lbl_1_data_1BC[lbl_1_bss_454[0]].x;
    pos.y = lbl_1_data_1BC[lbl_1_bss_454[0]].y;
    pos.z = lbl_1_data_1BC[lbl_1_bss_454[0]].z;
    Hu3DModelPosSetV(models->mdlId[0], &pos);
    models->objFunc = fn_1_2F64;
    fn_1_1B60(0);
    obj->objFunc = NULL;
    fn_1_19F0(1);
}

/* Script callback: ends itself and raises the done flag on the script object. */
void fn_1_68E8(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Same as fn_1_68E8. */
void fn_1_691C(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Same as fn_1_68E8. */
void fn_1_6950(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Same as fn_1_68E8. */
void fn_1_6984(OMOBJ *obj)
{
    OMOBJ *script;

    obj->objFunc = NULL;
    script = lbl_1_bss_18;
    script->mtnId[0] = 1;
}

/* Mic/save prompt: when the mic setting is 1 and the memory card mounts, asks whether to keep the
 * mic. Returns 1 when it was kept. Skipped (0) for choices 2 and 5. */
s16 fn_1_69B8(void)
{
    s16 result = 0;

    if (lbl_1_bss_454[0] == 2) {
        return 0;
    }
    if (lbl_1_bss_454[0] == 5) {
        return 0;
    }
    if (GwCommon.mic != 1) {
        return result;
    }
    HuMCInit(0);
    if (HuMCMount(1) == 0) {
        HuMCClose();
    } else {
        HuMCClose();
        fn_1_2C6C(2);
        fn_1_9CC0(2, 0x70008, 1, -1);
        result = fn_1_9BF8(1, 1);
        if (result == 0) {
            fn_1_2C6C(2);
            fn_1_9CC0(2, 0x70009, 1, -1);
            fn_1_9B4C();
            HuMCMicSet(0);
            SLSaveMode(-1);
            result = 0;
        } else {
            fn_1_2C6C(2);
            fn_1_9CC0(2, 0x7000A, 1, -1);
            fn_1_9B4C();
            result = 1;
        }
    }
    return result;
}

/* Guide reaction (type 0 also plays SE 0x28) and the window prompt 0x70001. */
s16 fn_1_6C14(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    fn_1_2C6C(3);
    fn_1_9CC0(2, 0x70001, 1, -1);
    return fn_1_9BF8(1, 1);
}

/* Waits five frames, starts the menu BGM and fades in. */
s16 fn_1_6CCC(void)
{
    HuPrcSleep(5);
    HuAudBGMPlay(3);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return TRUE;
}

/* Intro sequence: skipped when re-entering from a mode, else guide greeting, camera dolly and
 * guide walk-in. Returns 1. */
s16 fn_1_6D24(void)
{
    OMOBJ *obj;

    if (lbl_1_bss_0 == 1) {
        return 1;
    }
    fn_1_2C6C(1);
    fn_1_9CC0(1, 0x70000, 1, -1);
    fn_1_9B4C();
    fn_1_9A84();
    fn_1_778();
    obj = lbl_1_bss_10;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = fn_1_2998;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
    HuPrcSleep(60);
    return 1;
}

/* Main selection loop. mode 0 / 1 run a different no-op script callback first. Each pass shows the
 * cursor, lets the guide announce the choices, then waits on the per-card message window until A
 * (choose, after the mic prompt) or B (back, after a confirm prompt) is pressed.
 * Returns 1 when a choice was made, 0 for back. */
s16 fn_1_6F2C(s16 mode)
{
    s16 choice;

    if (mode == 0) {
        fn_1_1A50(fn_1_68E8);
    } else if (mode == 1) {
        fn_1_1A50(fn_1_6950);
    }
    while (1) {
        HuPrcVSleep();
        fn_1_1A50(fn_1_65F4);
        fn_1_97D8(0x20003, 1);
        fn_1_2C6C(2);
        fn_1_9CC0(2, lbl_1_data_68[lbl_1_bss_454[0]], 0, -1);
        do {
            do {
                HuPrcVSleep();
                fn_1_9CC0(2, lbl_1_data_68[lbl_1_bss_454[0]], 0, -1);
            } while (!fn_1_1A18());
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (lbl_1_data_18C[lbl_1_bss_454[0]] == 1) {
                    HuAudFXPlay(0x27);
                    choice = 1;
                    break;
                }
                HuAudFXPlay(0x29);
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                choice = 0;
                break;
            }
        } while (1);
        fn_1_98B0();
        fn_1_1A50(fn_1_679C);
        if (choice == 1) {
            if (fn_1_69B8() != 0) {
                continue;
            }
            fn_1_22C();
        }
        if (choice == 0) {
            if (fn_1_6C14(0)) {
                continue;
            }
        }
        if (choice == 1) {
            fn_1_9A84();
        }
        if (choice == 1) {
            fn_1_1A50(fn_1_691C);
        } else if (choice == 0) {
            fn_1_1A50(fn_1_6984);
        }
        return choice;
    }
}

/* Menu entry process body: fades in, starts the guide and camera scripts unless re-entering from
 * a mode (evtno 1), then runs the choice loop. Returns 1 when a mode was chosen, 0 for back. */
s16 fn_1_7714(void)
{
    OMOBJ *guide;
    OMOBJ *obj;
    s16 result = 0;

    HuPrcSleep(5);
    HuAudBGMPlay(3);
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    if (lbl_1_bss_0 != 1) {
        HuAudFXPlay(0x347);
        guide = lbl_1_bss_10;
        Hu3DMotionShiftSet(guide->mdlId[0], guide->mtnId[2], 0.0f, 10.0f, 0);
        guide->work[0] = 0;
        guide->objFunc = fn_1_2B4C;
        fn_1_9CC0(1, 0x70000, 1, -1);
        fn_1_9B4C();
        fn_1_9A84();
        fn_1_778();
        obj = lbl_1_bss_10;
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
        obj->work[0] = 0;
        obj->objFunc = fn_1_2998;
        while (obj->objFunc) {
            HuPrcVSleep();
        }
        HuPrcSleep(60);
    }
    result = fn_1_6F2C(0);
    if (result == 1) {
        return 1;
    }
    if (result == 0) {
        return 0;
    }
    return 0;
}
