#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgdata.h"
#include "game/object.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/thpmain.h"
#include "game/window.h"
#include "game/wipe.h"

/* It reads the minigame number from GwSystem, looks up its MgDataTbl entry, then shows the rule
 * pages (message windows plus sprite groups), the controller pad / team layout, a movie and a
 * character model that walks on from the side. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

typedef struct InstCam_s INSTCAM;
typedef void (*INSTCAMFUNC)(INSTCAM *cam);

/* The work is eased toward the target pose every frame by `callback` and copied to the engine
 * camera (Center, CRot, CZoom) by fn_1_D94. */
struct InstCam_s {
    /* 0x00 */ Vec center;
    /* 0x0C */ Vec targetCenter;
    /* 0x18 */ Vec rot;
    /* 0x24 */ Vec targetRot;
    /* 0x30 */ f32 zoom;
    /* 0x34 */ f32 targetZoom;
    /* 0x38 */ INSTCAMFUNC callback;
    /* 0x3C */ s16 frame; /* frames since the current move started */
    /* 0x3E */ u8 unk3E[0x16];
}; /* size 0x54 */

/* One pad icon / sprite placement of the controller layout (data_324 rows, 8 per layout). */
typedef struct InstLayout_s {
    /* 0x00 */ s16 show; /* 1 when the entry is used */
    /* 0x02 */ s16 type;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 x;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 y;
} INSTLAYOUT; /* size 0xC */

/* Per-slot group record (bss_EC, one per GwPlayerConf slot). */
typedef struct InstGrpRec_s {
    /* 0x00 */ s16 idx;
    /* 0x02 */ s16 grp; /* mirrors GwPlayerConf[slot].grp */
    /* 0x04 */ s16 iscom;
    /* 0x06 */ s16 dif;
    /* 0x08 */ s16 charNo;
    /* 0x0A */ s16 padNo;
} INSTGRPREC; /* size 0xC */

/* Message window slot (bss_5C). */
typedef struct InstWin_s {
    /* 0x0 */ u32 mes; /* message number */
    /* 0x4 */ u32 fileNum; /* picture data number shown with it */
} INSTWIN; /* size 0x8 */

/* Debug / overlay-start text. */

/* 0x0000 */ void fn_1_0(s16 idx);
/* 0x009C */ f32 fn_1_9C(s16 n, f32 cur, f32 target);
/* 0x0124 */ f32 fn_1_124(f32 start, f32 end, f32 time, f32 duration);
/* 0x0168 */ f32 fn_1_168(f32 start, f32 end, f32 time, f32 duration);
/* 0x0250 */ f32 fn_1_250(f32 start, f32 end, f32 time, f32 duration);
/* 0x032C */ f32 fn_1_32C(f32 start, f32 end, f32 time, f32 duration);
/* 0x0424 */ void fn_1_424(HU3D_MODELID modelId, f32 rotY);
/* 0x0568 */ void fn_1_568(HU3D_MODELID modelId, Vec *start, Vec *end, f32 time, f32 duration);
/* 0x085C */ void fn_1_85C(HU3D_MODELID modelId, Vec *start, Vec *end, f32 time, f32 duration, f32 rotY);
/* 0x0CDC */ void fn_1_CDC(void);
/* 0x0D00 */ void fn_1_D00(void);
/* 0x0D94 */ void fn_1_D94(OMOBJ *obj);
/* 0x0E58 */ void fn_1_E58(INSTCAMFUNC callback);
/* 0x0E78 */ void fn_1_E78(s16 n);
/* 0x1374 */ void fn_1_1374(f32 eyeX, f32 eyeY, f32 eyeZ, f32 tgtX, f32 tgtY, f32 tgtZ);
/* 0x16F4 */ void fn_1_16F4(OMOBJMAN *objMan, INSTCAMFUNC callback);
/* 0x180C */ void fn_1_180C(INSTCAM *cam);
/* 0x18A8 */ void fn_1_18A8(INSTCAM *cam);
/* 0x1A00 */ void fn_1_1A00(INSTCAM *cam);
/* 0x1B58 */ void fn_1_1B58(INSTCAM *cam);
/* 0x1B88 */ void fn_1_1B88(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material);
/* 0x1F24 */ void fn_1_1F24(OMOBJ *obj);
/* 0x2244 */ void fn_1_2244(OMOBJ *obj);
/* 0x2548 */ void fn_1_2548(OMOBJ *obj);
/* 0x26B4 */ void fn_1_26B4(void);
/* 0x2714 */ void fn_1_2714(void);
/* 0x2750 */ void fn_1_2750(s16 layerNo);
/* 0x27A8 */ void fn_1_27A8(OMOBJ *obj);
/* 0x28B4 */ void fn_1_28B4(OMOBJ *obj);
/* 0x2B60 */ void fn_1_2B60(void);
/* 0x2BA8 */ void fn_1_2BA8(OMOBJ *obj);
/* 0x3588 */ void fn_1_3588(void);
/* 0x3654 */ void fn_1_3654(void);
/* 0x3704 */ void fn_1_3704(OMOBJ *obj);
/* 0x37A4 */ void fn_1_37A4(s16 idx, f32 speed, u32 attr, s16 unk);
/* 0x3854 */ void fn_1_3854(OMOBJ *obj);
/* 0x3A08 */ void fn_1_3A08(s16 on);
/* 0x3A48 */ void fn_1_3A48(OMOBJ *obj);
/* 0x3E64 */ void fn_1_3E64(OMOBJ *obj);
/* 0x3FB8 */ void fn_1_3FB8(OMOBJ *obj);
/* 0x4284 */ void fn_1_4284(void);
/* 0x4338 */ void fn_1_4338(void);
/* 0x4374 */ void fn_1_4374(OMOBJ *obj);
/* 0x4480 */ void fn_1_4480(s16 flag);
/* 0x55C4 */ void fn_1_55C4(OMOBJ *obj);
/* 0x5B38 */ void fn_1_5B38(void);
/* 0x5C4C */ void fn_1_5C4C(void);
/* 0x5C88 */ void fn_1_5C88(OMOBJ *obj);
/* 0x5FF0 */ void fn_1_5FF0(s8 grp0, s8 grp1, s8 grp2, s8 grp3);
/* 0x60EC */ void fn_1_60EC(void);
/* 0x6604 */ void fn_1_6604(void);
/* 0x730C */ void fn_1_730C(OMOBJ *obj);
/* 0x7818 */ void fn_1_7818(void);
/* 0x793C */ void fn_1_793C(void);
/* 0x79EC */ void fn_1_79EC(OMOBJ *obj);
/* 0x82C0 */ void fn_1_82C0(void);
/* 0x82C4 */ void fn_1_82C4(void);
/* 0x8718 */ s16 fn_1_8718(void);
/* 0x890C */ void fn_1_890C(void);
/* 0x8954 */ void fn_1_8954(void);
/* 0x91D8 */ void fn_1_91D8(void);
/* 0x9BA8 */ void ObjectSetup(void);
/* 0x9C40 */ int _prolog(void);
/* 0x9D0C */ void _epilog(void);
/* 0x9D58 */ void fn_1_9D58(void);
/* 0x9D8C */ void fn_1_9D8C(void);
/* 0x9DF8 */ void fn_1_9DF8(void);
/* 0x9E70 */ void fn_1_9E70(void);
/* 0x9ECC */ void fn_1_9ECC(void);
/* 0x9F04 */ void fn_1_9F04(void);
/* 0x9F40 */ HUSPR_GROUPID fn_1_9F40(u32 messNum);

extern INSTLAYOUT lbl_1_data_324[8][8];
extern u32 lbl_1_data_624[12];
extern u32 lbl_1_data_654[6];
extern char lbl_1_data_66C[];
extern char lbl_1_data_687[];
extern s16 lbl_1_data_6B4;

s16 lbl_1_data_0 = 1;
s16 lbl_1_data_2[8] = { 0 };
s16 lbl_1_data_12[8] = { 0 };
s16 lbl_1_data_22[8] = { 0 };
char lbl_1_data_32[] = "# --------------------------------------------------\n";
char lbl_1_data_68[] = "# CENTER : %.2f, %.2f, %.2f\n";
char lbl_1_data_85[] = "# ROT    : %.2f, %.2f, %.2f\n";
char lbl_1_data_A2[18] = "# ZOOM   : %.2f\n";
f32 lbl_1_data_B4[2][3] = { { 0.05f, 0.0f, 0.0f }, { 0.0f, 0.05f, 0.0f } };
char lbl_1_data_CC[] = "m7gamen";
char lbl_1_data_D4[] = "# PAD CHECK!!\n";
char lbl_1_data_E3[] = "# GRP %d :: PAD %d\n";
char lbl_1_data_F7[] = "# PAD CHECK OK 1!!\n";
char lbl_1_data_10B[] = "# PAD CHECK OK 2!!\n";
char lbl_1_data_11F[] = "# PAD ERROR!!\n";
char lbl_1_data_12E[] = "# PAD CHECK OK 3!!\n";
char lbl_1_data_142[] = "# GRP DATA -----------------------------------------\n";
char lbl_1_data_178[] = "# ID :: PCHR GCHR :: PGRP MGRP BGRP\n";
char lbl_1_data_19D[] = "# %2d :: %4d %4d :: %4d %4d %4d\n";
char lbl_1_data_1BE[] = "# PLAYER DATA -------------------------------------- # 0\n";
char lbl_1_data_1F8[] = "#     IDX GRP COM DIF PAD CHR - GRP GRP\n";
char lbl_1_data_221[] = "# %2dP %3d %3d %3d %3d %3d %3d - %3d %3d\n";
char lbl_1_data_24B[] = "# GRP CHECK!!\n";
char lbl_1_data_25A[] = "# PLAYER DATA -------------------------------------- # 1\n";
char lbl_1_data_294[] = "#     IDX GRP COM DIF PAD CHR - GRP\n";
char lbl_1_data_2B9[] = "# %2dP %3d %3d %3d %3d %3d %3d - %3d\n";
char lbl_1_data_2DF[] = "# GRP CHR COM\n";
char lbl_1_data_2EE[18] = "# %3d %3d %3d\n";

/* .bss (declared in reverse address order) */
s16 lbl_1_bss_14C[5][6]; /* 0x14C: per-sprite-slot work, 12 bytes each (fn_1_730C) */
INSTGRPREC lbl_1_bss_EC[8]; /* 0xEC */
s16 lbl_1_bss_EA; /* 0xEA */
s16 lbl_1_bss_E0[5]; /* 0xE0 */
INSTCAM lbl_1_bss_8C; /* 0x8C */
s16 lbl_1_bss_84[2][2]; /* 0x84: [bss_58] window ids of the two message windows */
INSTWIN lbl_1_bss_5C[5];
s16 lbl_1_bss_5A; /* 0x5A: set to 1 by the async data-dir read process (fn_1_9D8C) */
s16 lbl_1_bss_58; /* 0x58 */
ANIMDATA *lbl_1_bss_54; /* 0x54: movie sprite anim */
void *lbl_1_bss_50; /* 0x50: texture copy buffer */
f32 lbl_1_bss_4C; /* 0x4C */
f32 lbl_1_bss_48; /* 0x48 */
ANIMDATA *lbl_1_bss_44; /* 0x44: reflection texture sprite anim */
ANIMDATA *lbl_1_bss_40; /* 0x40: bump (indirect warp) texture sprite anim */
void *lbl_1_bss_3C; /* 0x3C: 640x480 RGB565 framebuffer copy */
s16 gap_05_0000003A_bss;
s16 lbl_1_bss_38; /* 0x38 */
s16 lbl_1_bss_36; /* 0x36 */
s16 lbl_1_bss_34; /* 0x34 */
s16 lbl_1_bss_32; /* 0x32 */
s16 lbl_1_bss_30; /* 0x30: minigame number (GwSystem+0x40) */
OMOBJ *lbl_1_bss_2C; /* 0x2C: fn_1_79EC object (pad / team sprites) */
OMOBJ *lbl_1_bss_28; /* 0x28: fn_1_5C88 object (message windows) */
OMOBJ *lbl_1_bss_24; /* 0x24: fn_1_4374 object (text sprite group) */
OMOBJ *lbl_1_bss_20; /* 0x20: fn_1_3E64 object (sprite group) */
OMOBJ *lbl_1_bss_1C; /* 0x1C: fn_1_3854 object (guide character model) */
OMOBJ *lbl_1_bss_18; /* 0x18: fn_1_28B4 object (movie and model) */
OMOBJ *lbl_1_bss_14; /* 0x14: fn_1_2244 object (backdrop) */
OMOBJMAN *lbl_1_bss_10; /* 0x10 */
u32 *lbl_1_bss_C;
MGDATA *lbl_1_bss_8; /* 0x8: MgDataTbl entry of the minigame */
s32 lbl_1_bss_4; /* 0x4: omovlstat at entry */
s32 lbl_1_bss_0; /* 0x0: omovlevtno at entry */

void fn_1_0(s16 idx)
{
    s32 seTbl[12] = { 0x201, 0x1E9, 0x249, 0x2A9, 0x279, 0x1A1, 0x291, 0x1B9, 0x261, 0x1D1, 0x219, 0x231 };

    HuAudFXPlay(seTbl[idx]);
}

/* Moves cur toward target by 1/n of the remaining distance (n frames to converge). */
f32 fn_1_9C(s16 n, f32 cur, f32 target)
{
    if (cur == target || n <= 1) {
        return target;
    }
    return (target + cur * (n - 1)) / n;
}

/* Linear interpolation from start to end over duration frames. */
f32 fn_1_124(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

const u32 gap_4C = 0;

/* Sine ease-out from start to end. Same as bootDll EaseSinOut. */
f32 fn_1_168(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* One full sine period from start, returning to start. Same as bootDll EaseSin360. */
f32 fn_1_250(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return start;
    }
    return start + (end - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

const u32 gap_03_0000006C_rodata = 0;

/* Cosine ease from start to end. */
f32 fn_1_32C(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* Smooths the model's Y rotation toward rotY (wrapping the shorter way). */
void fn_1_424(HU3D_MODELID modelId, f32 rotY)
{
    Vec rot;
    Vec target;

    Hu3DModelRotGet(modelId, &rot);
    target.y = rotY;
    if (rot.y - target.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - target.y < -180.0f) {
        rot.y += 360.0f;
    }
    rot.x = rot.x;
    rot.y = fn_1_9C(10, rot.y, target.y);
    rot.z = rot.z;
    Hu3DModelRotSetV(modelId, &rot);
}

/* Moves the model from start to end by time/duration and turns it toward its travel direction. */
void fn_1_568(HU3D_MODELID modelId, Vec *start, Vec *end, f32 time, f32 duration)
{
    Vec prevPos;
    Vec nextPos;
    Vec rot;
    Vec target;

    Hu3DModelPosGet(modelId, &prevPos);
    Hu3DModelRotGet(modelId, &rot);
    nextPos.x = fn_1_124(start->x, end->x, time, duration);
    nextPos.y = prevPos.y;
    nextPos.z = fn_1_124(start->z, end->z, time, duration);
    prevPos.x -= nextPos.x;
    prevPos.z -= nextPos.z;
    target.y = -(180.0 * (atan2(prevPos.x, -prevPos.z) / M_PI));
    if (rot.y - target.y > 180.0f) {
        rot.y -= 360.0f;
    } else if (rot.y - target.y < -180.0f) {
        rot.y += 360.0f;
    }
    rot.x = rot.x;
    rot.y = fn_1_9C(10, rot.y, target.y);
    rot.z = rot.z;
    Hu3DModelPosSetV(modelId, &nextPos);
    Hu3DModelRotSetV(modelId, &rot);
}

/* Follows the path while time <= duration, then settles the facing at rotY. */
void fn_1_85C(HU3D_MODELID modelId, Vec *start, Vec *end, f32 time, f32 duration, f32 rotY)
{
    if (time <= duration) {
        fn_1_568(modelId, start, end, time + 1.0f, duration);
    } else {
        fn_1_424(modelId, rotY);
    }
}

void fn_1_CDC(void)
{
    HuWinInit(0);
}

/* Creates the infinite light (static). */
void fn_1_D00(void)
{
    HU3D_LIGHTID light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);

    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

const u32 gap_03_00000094_rodata = 0;

/* Camera object: runs the camera callback, copies the pose to the engine camera. */
void fn_1_D94(OMOBJ *obj)
{
    INSTCAM *cam = &lbl_1_bss_8C;

    if (cam->callback) {
        cam->callback(cam);
    }
    Center.x = cam->center.x;
    Center.y = cam->center.y;
    Center.z = cam->center.z;
    CRot.x = cam->rot.x;
    CRot.y = cam->rot.y;
    CRot.z = cam->rot.z;
    CZoom = cam->zoom;
    omOutView(obj);
}

void fn_1_E58(INSTCAMFUNC callback)
{
    INSTCAM *cam = &lbl_1_bss_8C;

    cam->callback = callback;
}

/* Camera ease step: moves center, rot and zoom 1/n of the way toward their targets. */
void fn_1_E78(s16 n)
{
    INSTCAM *cam = &lbl_1_bss_8C;

    cam->center.x = fn_1_9C(n, cam->center.x, cam->targetCenter.x);
    cam->center.y = fn_1_9C(n, cam->center.y, cam->targetCenter.y);
    cam->center.z = fn_1_9C(n, cam->center.z, cam->targetCenter.z);
    cam->rot.x = fn_1_9C(n, cam->rot.x, cam->targetRot.x);
    cam->rot.y = fn_1_9C(n, cam->rot.y, cam->targetRot.y);
    cam->rot.z = fn_1_9C(n, cam->rot.z, cam->targetRot.z);
    cam->zoom = fn_1_9C(n, cam->zoom, cam->targetZoom);
}

/* Computes center/rot/zoom of a camera looking from eye at target and prints them (debug only). */
void fn_1_1374(f32 eyeX, f32 eyeY, f32 eyeZ, f32 tgtX, f32 tgtY, f32 tgtZ)
{
    Vec eye;
    Vec diff;
    Vec center;
    Vec rot;
    f32 zoom;

    eye.x = eyeX;
    eye.y = eyeY;
    eye.z = eyeZ;
    center.x = tgtX;
    center.y = tgtY;
    center.z = tgtZ;
    PSVECSubtract(&eye, &center, &diff);
    rot.x = 180.0 * (atan2(-diff.y, sqrtf(diff.x * diff.x + diff.z * diff.z)) / M_PI);
    rot.y = 180.0 * (atan2(diff.x, diff.z) / M_PI);
    rot.z = 0.0f;
    zoom = sqrtf(diff.z * diff.z + (diff.x * diff.x + diff.y * diff.y));
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_68, center.x, center.y, center.z);
    OSReport(lbl_1_data_85, rot.x, rot.y, rot.z);
    OSReport(lbl_1_data_A2, zoom);
    OSReport(lbl_1_data_32);
}

/* Camera setup plus the camera object. */
void fn_1_16F4(OMOBJMAN *objMan, INSTCAMFUNC callback)
{
    INSTCAM *cam = &lbl_1_bss_8C;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 10.0f, 5000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    memset(cam, 0, sizeof(INSTCAM));
    cam->callback = callback;
    if (cam->callback) {
        cam->callback(cam);
    }
    omAddObjEx(objMan, 0x7FDA, 0, 0, -1, fn_1_D94);
}

/* Resets the camera pose to the origin with zoom 1000. */
void fn_1_180C(INSTCAM *cam)
{
    cam->targetCenter.x = cam->center.x = 0.0f;
    cam->targetCenter.y = cam->center.y = 0.0f;
    cam->targetCenter.z = cam->center.z = 0.0f;
    cam->targetRot.x = cam->rot.x = 0.0f;
    cam->targetRot.y = cam->rot.y = 0.0f;
    cam->targetRot.z = cam->rot.z = 0.0f;
    cam->targetZoom = 1000.0f;
    cam->zoom = 1000.0f;
}

/* Camera callback: zoom eases from 1500 to 10 over 60 frames. */
void fn_1_18A8(INSTCAM *cam)
{
    cam->zoom = fn_1_32C(1500.0f, 10.0f, cam->frame, 60.0f);
    if (++cam->frame > (s16)60) {
    }
}

const u32 gap_03_000000DC_rodata = 0;

/* Camera callback: zoom eases from 1000 to 1500 over 30 frames, then hands over to fn_1_18A8. */
void fn_1_1A00(INSTCAM *cam)
{
    cam->zoom = fn_1_168(1000.0f, 1500.0f, cam->frame, 30.0f);
    if (++cam->frame > 30) {
        INSTCAM *main;

        cam->frame = 0;
        main = &lbl_1_bss_8C;
        main->callback = fn_1_18A8;
    }
}

/* Starts the camera ease: restarts the frame counter and installs fn_1_1A00. */
void fn_1_1B58(INSTCAM *arg)
{
    INSTCAM *cam;

    arg->frame = 0;
    cam = &lbl_1_bss_8C;
    cam->callback = fn_1_1A00;
}

/* Material hook of the backdrop: copies the framebuffer to a texture and sets up a projected, bump
 * warped reflection (scrolling indirect texture) as TEV stage 0. */
void fn_1_1B88(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *material)
{
    Mtx modelMtx;
    Mtx texMtx;
    Mtx invCameraMtx;
    Mtx projMtx;
    HU3D_CAMERA *camera = &Hu3DCamera[Hu3DCameraNo];

    Hu3DFbCopyExec(0, 0, 640, 480, GX_TF_RGB565, 0, lbl_1_bss_3C);
    GXPixModeSync();
    Hu3DTexLoad(lbl_1_bss_3C, 640, 480, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, 1, GX_TEXMAP0);
    HuSprTexLoad(lbl_1_bss_40, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(lbl_1_bss_44, 0, GX_TEXMAP2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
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
    mtxTransCat(texMtx, lbl_1_bss_48, lbl_1_bss_4C, 0.0f);
    lbl_1_bss_48 += 0.0005f;
    lbl_1_bss_4C += 0.0005f;
    mtxScaleCat(texMtx, 0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    GXSetIndTexMtx(GX_ITM_0, lbl_1_data_B4, -1);
}

/* Floats the two backdrop models in sine loops (periods are random, 720 to 1439 frames). */
void fn_1_1F24(OMOBJ *obj)
{
    f32 y = fn_1_250(0.0f, 100.0f, obj->work[0], obj->work[2]);
    f32 x = fn_1_250(0.0f, 100.0f, obj->work[1], obj->work[3]);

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

/* Object bss_14 setup (backdrop): loads the three backdrop models of the data dir, the bump and
 * reflection sprite anim, the framebuffer copy buffer, and installs fn_1_1B88 / fn_1_1F24. */
void fn_1_2244(OMOBJ *obj)
{
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x300000, 0x10000000, 2));
    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0x300001, 0x10000000, 2));
    obj->mdlId[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0x300002, 0x10000000, 2));
    obj->mtnId[1] = Hu3DMotionIDGet(obj->mdlId[1]);
    Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, -1000.0f);
    Hu3DModelPosSet(obj->mdlId[1], 0.0f, 0.0f, -1100.0f);
    Hu3DModelPosSet(obj->mdlId[2], 0.0f, 0.0f, -3000.0f);
    Hu3DMotionShiftSet(obj->mdlId[1], obj->mtnId[1], 0.0f, 0.0f, 0x40000001);
    lbl_1_bss_40 = HuSprAnimRead(HuDataSelHeapReadNum(0x300008, 0x10000000, 2));
    lbl_1_bss_44 = HuSprAnimRead(HuDataSelHeapReadNum(0x300008, 0x10000000, 2));
    lbl_1_bss_3C = HuMemDirectMallocNum(2, GXGetTexBufferSize(640, 480, GX_TF_RGB565, 0, 0), 0x10000000);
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
    Hu3DModelMatHookSet(obj->mdlId[0], fn_1_1B88);
    obj->objFunc = fn_1_1F24;
    omSetStatBit(obj, 0x100);
}

/* Slides the guide model down from height 65 to 0 over 30 frames, then stops its process. */
void fn_1_2548(OMOBJ *obj)
{
    f32 y = fn_1_168(65.0f, 0.0f, obj->work[0], 30.0f);

    Hu3DModelPosSet(obj->mdlId[0], 0.0f, y, 0.0f);
    if (++obj->work[0] > 30) {
        obj->objFunc = NULL;
    }
}

/* Gives the guide model its first motion (index 0 of the motion list). */
void fn_1_26B4(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, 0);
}

/* Restarts the object's update state machine at fn_1_2548. */
void fn_1_2714(void)
{
    OMOBJ *obj = lbl_1_bss_18;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->objFunc = fn_1_2548;
}

/* Copies the 3D scene to the 256x256 RGBA8 buffer bss_50. */
void fn_1_2750(s16 layerNo)
{
    GXSetTexCopySrc(16, 0, 256, 256);
    GXSetTexCopyDst(256, 256, GX_TF_RGBA8, GX_FALSE);
    GXCopyTex(lbl_1_bss_50, GX_FALSE);
}

/* Movie state machine: 0 closes any old movie and starts the new one, 1 waits for playback, 2 ends. */
void fn_1_27A8(OMOBJ *obj)
{
    HUSPRID sprId;

    switch (obj->work[2]) {
        case 0:
            HuTHPClose();
            if (HuTHPProcCheck() == 0) {
                obj->work[2] = 1;
                sprId = HuTHPSprCreateVol(lbl_1_bss_8->movie[lbl_1_bss_38][0], 1, 10, 0.0f);
                HuSprGrpMemberSet(obj->work[3], 1, sprId);
                HuSprGrpDrawNoSet(obj->work[3], 127);
            }
            break;
        case 1:
            if (HuTHPStartCheck() != 0) {
                obj->work[2] = 2;
                HuSprAttrSet(obj->work[3], 0, 4);
            }
            break;
        case 2:
            obj->objFunc = NULL;
            break;
    }
}

/* Object bss_18 setup (movie and model): loads the picture, builds the 256x256 scene copy sprite
 * and the guide model textured with it ("m7gamen"), then runs fn_1_27A8. */
void fn_1_28B4(OMOBJ *obj)
{
    HUSPR_GROUPID grp;
    HUSPRID sprId;
    ANIMDATA *anim;
    void *dir;

    dir = HuDataDVDDirOpen(0x320001, 0x10000000);
    anim = HuSprAnimRead(HuDataDVDDirFileRead(lbl_1_bss_8->instPic[lbl_1_bss_38][0], dir, 0x10000000, 2));
    HuDataDVDDirClose(dir);
    grp = obj->work[3] = HuSprGrpCreate(4);
    sprId = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(grp, 0, sprId);
    HuSprGrpDrawNoSet(grp, 127);
    HuSprGrpPosSet(grp, 128.0f, 128.0f);
    lbl_1_bss_50 = HuMemDirectMallocNum(0, GXGetTexBufferSize(256, 256, GX_TF_RGBA8, 0, 0), 0x10000000);
    lbl_1_bss_54 = HuSprAnimMake(256, 256, 0);
    lbl_1_bss_54->bmp->data = lbl_1_bss_50;
    Hu3DLayerHookSet(1, fn_1_2750);
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x300003, 0x10000000, 2));
    obj->mtnId[0] = Hu3DMotionIDGet(obj->mdlId[0]);
    Hu3DModelLayerSet(obj->mdlId[0], 7);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000002);
    Hu3DModelPosSet(obj->mdlId[0], 0.0f, 65.0f, 0.0f);
    Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(obj->mdlId[0], 0.4f, 0.4f, 0.4f);
    Hu3DAnimCreate(lbl_1_bss_54, obj->mdlId[0], lbl_1_data_CC);
    obj->objFunc = fn_1_27A8;
    omSetStatBit(obj, 0x100);
}

void fn_1_2B60(void)
{
    HuTHPClose();
    while (HuTHPProcCheck() != 0) {
        HuPrcVSleep();
        HuTHPClose();
    }
    HuSprAnimKill(lbl_1_bss_54);
}

/* Guide walk state. work[0] counts frames, work[1] picks the leg (0: path[0] to path[1], else path[1] to
 * path[2]), each leg runs 20 frames and then settles the facing at 30 degrees. After 40 frames the idle
 * motion (mtnId[0]) is shifted in, work is cleared and the object function is dropped. */
void fn_1_2BA8(OMOBJ *obj)
{
    Vec path[3] = { { -385.0f, 0.0f, 0.0f }, { -235.0f, 0.0f, 0.0f }, { -535.0f, 0.0f, 0.0f } };

    if (obj->work[1] == 0) {
        fn_1_85C(obj->mdlId[0], &path[0], &path[1], obj->work[0], 20.0f, 30.0f);
    } else {
        fn_1_85C(obj->mdlId[0], &path[1], &path[2], obj->work[0], 20.0f, 30.0f);
    }
    if (++obj->work[0] > 40) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, 0x40000001);
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        obj->objFunc = NULL;
    }
}

/* Starts the guide's second motion, plays the sound and runs the fn_1_2BA8 state until it finishes. */
void fn_1_3588(void)
{
    OMOBJ *obj = lbl_1_bss_1C;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, 0x40000001);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    HuAudFXPlay(0x347);
    obj->objFunc = fn_1_2BA8;
    while (obj->objFunc) {
        HuPrcVSleep();
    }
    fn_1_3A08(1);
}

/* Same as fn_1_3588 without the sound or the wait; hides the sprite group. */
void fn_1_3654(void)
{
    OMOBJ *obj = lbl_1_bss_1C;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, 0x40000001);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->work[1] = 1;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = fn_1_2BA8;
    fn_1_3A08(0);
}

/* Waits for the guide's motion to end, then plays the motion list entry work[0] and goes idle. */
void fn_1_3704(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0]) != 0) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, 0x40000001);
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        obj->objFunc = NULL;
    }
}

/* Plays the guide's motion idx at speed; if idx is valid, state unk goes to fn_1_3704. */
void fn_1_37A4(s16 idx, f32 speed, u32 attr, s16 unk)
{
    OMOBJ *obj = lbl_1_bss_1C;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[idx], 0.0f, speed, attr);
    if (idx != -1) {
        obj->work[0] = unk;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        obj->objFunc = fn_1_3704;
    }
}

/* Object bss_1C setup (guide character): creates the model with three joint motions and parks
 * it off screen at (-535, -235). */
void fn_1_3854(OMOBJ *obj)
{
    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0x300004, 0x10000000, 2));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0x300005, 0x10000000, 2));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0x300006, 0x10000000, 2));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0x300007, 0x10000000, 2));
    Hu3DModelLayerSet(obj->mdlId[0], 7);
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, 0x40000001);
    Hu3DModelPosSet(obj->mdlId[0], -535.0f, -235.0f, 0.0f);
    Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(obj->mdlId[0], 1.25f, 1.25f, 1.25f);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Enables (nonzero) or disables the sprite group object's update flag. */
void fn_1_3A08(s16 on)
{
    OMOBJ *obj = lbl_1_bss_20;

    if (on == 0) {
        obj->work[0] = 0;
    } else {
        obj->work[0] = 1;
    }
}

/* Sprite group bobbing: trans.x is the grow/shrink value (work[0] == 1 grows in, otherwise it
 * fades), work[1] and work[2] are looping frame counters for the x and y sine wobble. */
void fn_1_3A48(OMOBJ *obj)
{
    f32 scale;
    f32 offX;
    f32 offY;

    if (obj->work[0] == 1) {
        scale = obj->trans.x = fn_1_9C(5, obj->trans.x, 1.0f);
        HuSprGrpScaleSet(obj->work[3], scale, scale);
        HuSprGrpTPLvlSet(obj->work[3], 1.0f);
    } else {
        scale = obj->trans.x = fn_1_9C(5, obj->trans.x, 0.0f);
        HuSprGrpScaleSet(obj->work[3], 1.0f, 1.0f);
        HuSprGrpTPLvlSet(obj->work[3], scale);
    }
    offX = fn_1_250(0.0f, 2.0f, obj->work[1], 240.0f);
    offY = fn_1_250(0.0f, 2.0f, obj->work[2], 360.0f);
    if (++obj->work[1] > 240) {
        obj->work[1] -= 240;
    }
    if (++obj->work[2] > 360) {
        obj->work[2] -= 360;
    }
    HuSprGrpPosSet(obj->work[3], 130.0f + offX, 352.0f + offY);
}

/* Object bss_20 setup. */
void fn_1_3E64(OMOBJ *obj)
{
    HUSPR_GROUPID grp;
    ANIMDATA *anim;
    HUSPRID sprId;

    grp = obj->work[3] = HuSprGrpCreate(2);
    if (lbl_1_data_0 == 0) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300028, 0x10000000, 2));
    } else if (MgInstExitF != 0) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300026, 0x10000000, 2));
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300027, 0x10000000, 2));
    }
    sprId = HuSprCreate(anim, 0, 0);
    HuSprGrpMemberSet(grp, 0, sprId);
    HuSprGrpPosSet(grp, 130.0f, 352.0f);
    HuSprGrpScaleSet(grp, 0.0f, 0.0f);
    obj->objFunc = fn_1_3A48;
    omSetStatBit(obj, 0x100);
}

/* Slides the two text sprite groups in (phase 0) or out (phase 1) over 30 frames, then stops. */
void fn_1_3FB8(OMOBJ *obj)
{
    f32 pos[2][3] = { { -288.0f, 288.0f, 0.0f }, { 288.0f, -288.0f, 0.0f } };
    f32 x;

    if (obj->work[0] == 0) {
        x = fn_1_168(pos[0][0], pos[0][1], obj->work[1], 30.0f);
    } else {
        x = fn_1_32C(pos[1][0], pos[1][1], obj->work[1], 30.0f);
    }
    HuSprGrpPosSet(obj->work[2], x, 60.0f);
    HuSprGrpPosSet(obj->work[3], x, 60.0f);
    if (++obj->work[1] > 30) {
        obj->objFunc = NULL;
    }
}

/* Moves both text sprite groups off screen, unhides them and starts fn_1_3FB8. */
void fn_1_4284(void)
{
    OMOBJ *obj = lbl_1_bss_24;

    obj->work[0] = 0;
    obj->work[1] = 0;
    HuSprGrpPosSet(obj->work[2], 1000.0f, 1000.0f);
    HuSprGrpPosSet(obj->work[3], 1000.0f, 1000.0f);
    HuSprGrpAttrReset(obj->work[2], 4);
    HuSprGrpAttrReset(obj->work[3], 4);
    obj->objFunc = fn_1_3FB8;
}

/* Switches the text sprite object to fn_1_3FB8 (exit animation). */
void fn_1_4338(void)
{
    OMOBJ *obj = lbl_1_bss_24;

    obj->work[0] = 1;
    obj->work[1] = 0;
    obj->objFunc = fn_1_3FB8;
}

/* Object bss_24 setup (text sprites): a backdrop group at (-8, -1) and the minigame name text
 * group, both hidden with attribute 4 until the slide starts. */
void fn_1_4374(OMOBJ *obj)
{
    HUSPR_GROUPID grp;
    HUSPRID sprId;
    ANIMDATA *anim;

    grp = obj->work[2] = HuSprGrpCreate(2);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300009, 0x10000000, 2));
    sprId = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grp, 0, sprId);
    HuSprPosSet(grp, 0, -8.0f, -1.0f);
    grp = obj->work[3] = fn_1_9F40(lbl_1_bss_8->nameMes);
    HuSprGrpAttrSet(obj->work[2], 4);
    HuSprGrpAttrSet(obj->work[3], 4);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Page transition of the rule message windows. flag 0 shows the current page, -1 / +1 moves to the
 * previous / next page: the other window pair (bss_58 toggles) is filled with the new page and
 * slides in while the old pair falls away (-1) or slides out (+1). work[2] is the page, work[3]
 * the page count. */
void fn_1_4480(s16 flag)
{
    OMOBJ *obj = lbl_1_bss_28;
    s16 old = lbl_1_bss_58;
    s16 cur;
    s16 page;
    s16 count;
    s16 t;
    s16 dur;
    f32 x;

    if (flag != 0) {
        lbl_1_bss_58++;
        lbl_1_bss_58 = lbl_1_bss_58 % 2;
    }
    cur = lbl_1_bss_58;
    page = obj->work[2];
    count = obj->work[3];
    page += flag;
    if (page <= -1) {
        page += count;
    }
    if (page >= count) {
        page -= count;
    }
    HuWinMesSpeedSet(lbl_1_bss_84[cur][0], 0);
    HuWinMesSpeedSet(lbl_1_bss_84[cur][1], 0);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[0] + 0x10000, 0);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[1] + 0x10000, 1);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[2] + 0x10000, 2);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[3] + 0x10000, 3);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[4] + 0x10000, 4);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[5] + 0x10000, 5);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[6] + 0x10000, 6);
    HuWinInsertMesSet(lbl_1_bss_84[0][0], lbl_1_data_2[7] + 0x10000, 7);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[0] + 0x10000, 0);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[1] + 0x10000, 1);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[2] + 0x10000, 2);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[3] + 0x10000, 3);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[4] + 0x10000, 4);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[5] + 0x10000, 5);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[6] + 0x10000, 6);
    HuWinInsertMesSet(lbl_1_bss_84[1][0], lbl_1_data_2[7] + 0x10000, 7);
    HuWinMesSet(lbl_1_bss_84[cur][0], lbl_1_bss_5C[page].mes);
    HuWinMesSet(lbl_1_bss_84[cur][1], lbl_1_bss_5C[page].fileNum);
    if (flag == -1) {
        HuWinPriSet(lbl_1_bss_84[old][0], 10);
        HuWinPriSet(lbl_1_bss_84[old][1], 10);
        HuWinPriSet(lbl_1_bss_84[cur][0], 20);
        HuWinPriSet(lbl_1_bss_84[cur][1], 20);
        HuWinDispOn(lbl_1_bss_84[old][0]);
        HuWinDispOn(lbl_1_bss_84[old][1]);
        HuWinDispOn(lbl_1_bss_84[cur][0]);
        HuWinDispOn(lbl_1_bss_84[cur][1]);
        for (t = 0, dur = 20; t <= dur; t++) {
            x = fn_1_168(570.0f, 170.0f, t, dur);
            HuWinPosSet(lbl_1_bss_84[cur][0], x, 324.0f);
            x = fn_1_168(654.0f, 254.0f, t, dur);
            HuWinPosSet(lbl_1_bss_84[cur][1], x, 276.0f);
            x = fn_1_32C(0.0f, 400.0f, t, dur);
            HuWinPosSet(lbl_1_bss_84[old][0], 170.0f, 324.0f + x);
            HuWinPosSet(lbl_1_bss_84[old][1], 254.0f, 276.0f + x);
            HuPrcVSleep();
        }
        HuWinDispOff(lbl_1_bss_84[old][0]);
        HuWinDispOff(lbl_1_bss_84[old][1]);
    } else if (flag == 1) {
        HuWinPriSet(lbl_1_bss_84[old][0], 20);
        HuWinPriSet(lbl_1_bss_84[old][1], 20);
        HuWinPriSet(lbl_1_bss_84[cur][0], 10);
        HuWinPriSet(lbl_1_bss_84[cur][1], 10);
        HuWinDispOn(lbl_1_bss_84[old][0]);
        HuWinDispOn(lbl_1_bss_84[old][1]);
        HuWinDispOn(lbl_1_bss_84[cur][0]);
        HuWinDispOn(lbl_1_bss_84[cur][1]);
        for (t = 0, dur = 20; t <= dur; t++) {
            x = fn_1_32C(170.0f, 570.0f, t, dur);
            HuWinPosSet(lbl_1_bss_84[old][0], x, 324.0f);
            x = fn_1_32C(254.0f, 654.0f, t, dur);
            HuWinPosSet(lbl_1_bss_84[old][1], x, 276.0f);
            x = fn_1_168(400.0f, 0.0f, t, dur);
            HuWinPosSet(lbl_1_bss_84[cur][0], 170.0f, 324.0f + x);
            HuWinPosSet(lbl_1_bss_84[cur][1], 254.0f, 276.0f + x);
            HuPrcVSleep();
        }
        HuWinDispOff(lbl_1_bss_84[old][0]);
        HuWinDispOff(lbl_1_bss_84[old][1]);
    }
    obj->work[2] = page;
    obj->work[3] = count;
}

/* Slides the two message windows in (phase 0) or out (phase 1) over 30 frames, then stops. */
void fn_1_55C4(OMOBJ *obj)
{
    f32 pos[2][2][3] = {
        { { 620.0f, 170.0f, 0.0f }, { 170.0f, 620.0f, 0.0f } },
        { { 704.0f, 254.0f, 0.0f }, { 254.0f, 704.0f, 0.0f } },
    };
    f32 x;

    if (obj->work[0] == 0) {
        x = fn_1_168(pos[0][0][0], pos[0][0][1], obj->work[1], 30.0f);
        HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][0], x, 324.0f);
        x = fn_1_168(pos[1][0][0], pos[1][0][1], obj->work[1], 30.0f);
        HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][1], x, 276.0f);
    } else {
        x = fn_1_32C(pos[0][1][0], pos[0][1][1], obj->work[1], 30.0f);
        HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][0], x, 324.0f);
        x = fn_1_32C(pos[1][1][0], pos[1][1][1], obj->work[1], 30.0f);
        HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][1], x, 276.0f);
    }
    if (++obj->work[1] > 30) {
        obj->objFunc = NULL;
    }
}

/* Parks both message windows off screen, shows them and starts the slide state fn_1_55C4. */
void fn_1_5B38(void)
{
    OMOBJ *obj = lbl_1_bss_28;

    obj->work[0] = 0;
    obj->work[1] = 0;
    HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][0], 1000.0f, 1000.0f);
    HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][1], 1000.0f, 1000.0f);
    HuWinDispOn(lbl_1_bss_84[lbl_1_bss_58][0]);
    HuWinDispOn(lbl_1_bss_84[lbl_1_bss_58][1]);
    obj->objFunc = fn_1_55C4;
    fn_1_4480(0);
}

/* Switches the window object to fn_1_55C4 (exit animation). */
void fn_1_5C4C(void)
{
    OMOBJ *obj = lbl_1_bss_28;

    obj->work[0] = 1;
    obj->work[1] = 0;
    obj->objFunc = fn_1_55C4;
}

/* Object bss_28 setup (message windows). */
void fn_1_5C88(OMOBJ *obj)
{
    s16 i;
    s16 count;
    s16 w;
    s16 h;
    s16 x;
    s16 y;
    HUWIN *win0;
    HUWIN *win1;

    for (i = 0; i < 2; i++) {
        w = 400;
        h = 128;
        x = 560 - w;
        y = 452 - h;
        lbl_1_bss_84[i][0] = HuWinCreate(x, y, w + 32, h, 0);
        w = 320;
        h = 48;
        x = 560 - w;
        y = 324 - h;
        lbl_1_bss_84[i][1] = HuWinCreate(x, y, w + 32, h, 0);
        win0 = &winData[lbl_1_bss_84[i][0]];
        win0->mesRectX = 12;
        win0->mesRectY = 12;
        win1 = &winData[lbl_1_bss_84[i][1]];
        win1->mesRectX = 12;
        win1->mesRectY = 11;
        HuWinDispOff(lbl_1_bss_84[i][0]);
        HuWinDispOff(lbl_1_bss_84[i][1]);
    }
    i = 0;
    count = 0;
    for (; i < 5; i++) {
        if (lbl_1_bss_C[i] != 0) {
            lbl_1_bss_5C[count].mes = lbl_1_bss_C[i];
            lbl_1_bss_5C[count].fileNum = 0x260000 + i + 2;
            if (i == 1 && lbl_1_bss_C[2] == 0) {
                lbl_1_bss_5C[count].fileNum = 0x260007;
            }
            if (i == 3 && lbl_1_bss_C[4] == 0) {
                lbl_1_bss_5C[count].fileNum = 0x260008;
            }
            count++;
        }
    }
    obj->work[2] = 0;
    obj->work[3] = count;
    lbl_1_bss_58 = 0;
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Sets the group of the four players of slots 0-3 (and 4-7 for the 8-player type). */
void fn_1_5FF0(s8 grp0, s8 grp1, s8 grp2, s8 grp3)
{
    GwPlayerConf[0].grp = lbl_1_bss_EC[0].grp = grp0;
    GwPlayerConf[1].grp = lbl_1_bss_EC[1].grp = grp1;
    GwPlayerConf[2].grp = lbl_1_bss_EC[2].grp = grp2;
    GwPlayerConf[3].grp = lbl_1_bss_EC[3].grp = grp3;
    if (lbl_1_bss_8->type == MG_TYPE_678) {
        GwPlayerConf[4].grp = lbl_1_bss_EC[4].grp = grp0;
        GwPlayerConf[5].grp = lbl_1_bss_EC[5].grp = grp1;
        GwPlayerConf[6].grp = lbl_1_bss_EC[6].grp = grp2;
        GwPlayerConf[7].grp = lbl_1_bss_EC[7].grp = grp3;
    }
}

/* Debug pad assignment: reports which pad each group uses, and for layouts that need it reassigns
 * players with no pad (padNo -1) to free pads, then reports the result again. */
void fn_1_60EC(void)
{
    s16 mode;
    s16 i;
    s16 j;
    s16 padUse[4];

    mode = 0;
    if (lbl_1_bss_8->type == MG_TYPE_KETTOU) {
        mode = 1;
    }
    if (lbl_1_bss_8->type == MG_TYPE_NONE) {
        mode = 2;
    }
    if (lbl_1_bss_8->flag & 0x1000) {
        mode = 2;
    }
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_D4);
    for (i = 0; i < 4; i++) {
        OSReport(lbl_1_data_E3, GwPlayerConf[i].grp, GwPlayerConf[i].padNo);
    }
    OSReport(lbl_1_data_32);
    if (mode == 0) {
        OSReport(lbl_1_data_F7);
        return;
    }
    padUse[0] = padUse[1] = padUse[2] = padUse[3] = 0;
    for (i = 0; i < 4; i++) {
        padUse[GwPlayerConf[i].padNo]++;
    }
    if (padUse[0] == 1 && padUse[1] == 1 && padUse[2] == 1 && padUse[3] == 1) {
        OSReport(lbl_1_data_10B);
        return;
    }
    OSReport(lbl_1_data_11F);
    padUse[0] = 0;
    padUse[1] = 0;
    padUse[2] = 0;
    padUse[3] = 0;
    if (mode == 1) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].grp == 0 || GwPlayerConf[i].grp == 1) {
                padUse[GwPlayerConf[i].padNo] = 1;
            } else {
                GwPlayerConf[i].padNo = -1;
            }
        }
    }
    if (mode == 2) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].grp == 0) {
                padUse[GwPlayerConf[i].padNo] = 1;
            } else {
                GwPlayerConf[i].padNo = -1;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].padNo == -1) {
            for (j = 0; j < 4; j++) {
                if (padUse[j] == 0) {
                    GwPlayerConf[i].padNo = j;
                    padUse[j] = 1;
                    break;
                }
            }
        }
    }
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_D4);
    for (i = 0; i < 4; i++) {
        OSReport(lbl_1_data_E3, GwPlayerConf[i].grp, GwPlayerConf[i].padNo);
    }
    OSReport(lbl_1_data_32);
    if (mode == 0) {
        OSReport(lbl_1_data_F7);
        return;
    }
    padUse[0] = padUse[1] = padUse[2] = padUse[3] = 0;
    for (i = 0; i < 4; i++) {
        padUse[GwPlayerConf[i].padNo]++;
    }
    if (padUse[0] == 1 && padUse[1] == 1 && padUse[2] == 1 && padUse[3] == 1) {
        OSReport(lbl_1_data_12E);
        return;
    }
}

/* Builds the team/group layout for the pad screen from GwPlayerConf: copies each slot into bss_EC,
 * counts players per group, picks the layout id bss_EA per minigame type (checking that the groups
 * fit it), randomly assigns teams for 2v2 when the minigame flag asks for it, and fills the
 * player tables data_2 (char), data_12 (group) and data_22 (com) ordered by group. Prints the tables. */
void fn_1_6604(void)
{
    s16 i;
    s16 j;
    s16 k;
    s16 n;
    s16 grpList[4];
    s16 grpNum[4];
    INSTGRPREC *rec;

    if (lbl_1_bss_8->type == MG_TYPE_678) {
        n = 8;
    } else {
        n = 4;
    }
    grpNum[0] = grpNum[1] = grpNum[2] = grpNum[3] = 0;
    fn_1_60EC();
    for (i = 0; i < 8; i++) {
        lbl_1_bss_EC[i].idx = i;
        if (GwPlayerConf[i].grp == -1) {
            GwPlayerConf[i].grp = 3;
        }
        lbl_1_bss_EC[i].grp = GwPlayerConf[i].grp;
        lbl_1_bss_EC[i].iscom = GwPlayerConf[i].iscom;
        lbl_1_bss_EC[i].dif = GwPlayerConf[i].dif;
        lbl_1_bss_EC[i].charNo = GwPlayerConf[i].charNo;
        lbl_1_bss_EC[i].padNo = GwPlayerConf[i].padNo;
    }
    if (_CheckFlag(0x10011)) {
        for (i = 2; i < 8; i++) {
            lbl_1_bss_EC[i].idx = i;
            lbl_1_bss_EC[i].grp = 3;
            lbl_1_bss_EC[i].charNo = 0;
        }
    }
    for (i = 0; i < n; i++) {
        if (lbl_1_bss_EC[i].grp >= 0 && lbl_1_bss_EC[i].grp <= 3) {
            grpNum[lbl_1_bss_EC[i].grp]++;
        }
    }
    OSReport(lbl_1_data_142);
    OSReport(lbl_1_data_178);
    for (i = 0; i < 8; i++) {
        OSReport(lbl_1_data_19D, i, GwPlayerConf[i].charNo, GwPlayer[i].charNo, GwPlayerConf[i].grp,
                 GwPlayer[i].team, GwPlayer[i].grp);
    }
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_1BE);
    OSReport(lbl_1_data_1F8);
    for (i = 0, rec = lbl_1_bss_EC; i < 8; i++, rec++) {
        OSReport(lbl_1_data_221, i + 1, rec->idx, rec->grp, rec->iscom, rec->dif, rec->padNo, rec->charNo,
                 GwPlayerConf[i].grp, GwPlayer[i].grp);
    }
    OSReport(lbl_1_data_32);
    if (lbl_1_bss_36 == 0) {
        switch (lbl_1_bss_8->type) {
            case MG_TYPE_4P:
            case MG_TYPE_BATTLE:
                lbl_1_bss_EA = 0;
                lbl_1_bss_EC[0].grp = 0;
                lbl_1_bss_EC[1].grp = 1;
                lbl_1_bss_EC[2].grp = 2;
                lbl_1_bss_EC[3].grp = 3;
                if (grpNum[0] != 1 || grpNum[1] != 1 || grpNum[2] != 1 || grpNum[3] != 1) {
                    OSReport(lbl_1_data_24B);
                }
                break;
            case MG_TYPE_KUPA:
            case MG_TYPE_DONKEY:
                if (lbl_1_bss_8->flag & 0x1000) {
                    lbl_1_bss_EA = 1;
                    if (grpNum[0] != 1) {
                        OSReport(lbl_1_data_24B);
                    }
                } else {
                    lbl_1_bss_EA = 2;
                    lbl_1_bss_EC[0].grp = 0;
                    lbl_1_bss_EC[1].grp = 1;
                    lbl_1_bss_EC[2].grp = 2;
                    lbl_1_bss_EC[3].grp = 3;
                    if (grpNum[0] != 1 || grpNum[1] != 1 || grpNum[2] != 1 || grpNum[3] != 1) {
                        OSReport(lbl_1_data_24B);
                    }
                }
                break;
            case MG_TYPE_1VS3:
                lbl_1_bss_EA = 3;
                if (grpNum[0] != 1 || grpNum[1] != 3) {
                    OSReport(lbl_1_data_24B);
                }
                break;
            case MG_TYPE_2VS2:
                lbl_1_bss_EA = 4;
                if (grpNum[0] != 2 || grpNum[1] != 2) {
                    OSReport(lbl_1_data_24B);
                }
                if (lbl_1_bss_8->flag & 0x20) {
                    for (i = 0, j = 0; i < 4; i++) {
                        if (lbl_1_bss_EC[i].grp == 0) {
                            grpList[j++] = i;
                        }
                    }
                    for (i = 0, j = 0; i < 4; i++) {
                        if (lbl_1_bss_EC[i].grp == 1) {
                            grpList[2 + j++] = i;
                        }
                    }
                    if ((u32)frandmod(2) == 0) {
                        GwPlayerConf[grpList[0]].grp = 0;
                        GwPlayerConf[grpList[1]].grp = 1;
                    } else {
                        GwPlayerConf[grpList[0]].grp = 1;
                        GwPlayerConf[grpList[1]].grp = 0;
                    }
                    if ((u32)frandmod(2) == 0) {
                        GwPlayerConf[grpList[2]].grp = 2;
                        GwPlayerConf[grpList[3]].grp = 3;
                    } else {
                        GwPlayerConf[grpList[2]].grp = 3;
                        GwPlayerConf[grpList[3]].grp = 2;
                    }
                }
                break;
            case MG_TYPE_KETTOU:
                lbl_1_bss_EA = 5;
                if (grpNum[0] != 1 || grpNum[1] != 1) {
                    OSReport(lbl_1_data_24B);
                }
                break;
            case MG_TYPE_678:
                lbl_1_bss_EA = 6;
                if (grpNum[0] != 2 || grpNum[1] != 2 || grpNum[2] != 2 || grpNum[3] != 2) {
                    OSReport(lbl_1_data_24B);
                }
                break;
        }
    }
    if (lbl_1_bss_36 == 1) {
        lbl_1_bss_EA = 4;
    }
    if (lbl_1_bss_36 == 2) {
        lbl_1_bss_EA = 5;
    }
    if (lbl_1_bss_36 == 3) {
        lbl_1_bss_EA = 7;
    }
    OSReport(lbl_1_data_25A);
    OSReport(lbl_1_data_294);
    for (i = 0, rec = lbl_1_bss_EC; i < n; i++, rec++) {
        OSReport(lbl_1_data_2B9, i + 1, rec->idx, rec->grp, rec->iscom, rec->dif, rec->padNo, rec->charNo,
                 GwPlayerConf[i].grp);
    }
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_2DF);
    for (i = 0, k = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i == lbl_1_bss_EC[j].grp) {
                OSReport(lbl_1_data_2EE, lbl_1_bss_EC[j].grp, lbl_1_bss_EC[j].charNo, lbl_1_bss_EC[j].iscom);
                lbl_1_data_2[k] = lbl_1_bss_EC[j].charNo;
                lbl_1_data_12[k] = lbl_1_bss_EC[j].grp;
                lbl_1_data_22[k] = lbl_1_bss_EC[j].iscom;
                k++;
            }
        }
    }
    if (lbl_1_bss_8->type == MG_TYPE_678) {
        for (i = 0, k = 0; i < 4; i++) {
            for (j = 4; j < 8; j++) {
                if (i == lbl_1_bss_EC[j].grp) {
                    OSReport(lbl_1_data_2EE, lbl_1_bss_EC[j].grp, lbl_1_bss_EC[j].charNo, lbl_1_bss_EC[j].iscom);
                    lbl_1_data_2[k + 4] = lbl_1_bss_EC[j].charNo;
                    lbl_1_data_12[k + 4] = lbl_1_bss_EC[j].grp;
                    lbl_1_data_22[k + 4] = lbl_1_bss_EC[j].iscom;
                    k++;
                }
            }
        }
    }
    OSReport(lbl_1_data_32);
}

INSTLAYOUT lbl_1_data_324[8][8] = {
    {
        { 1, 1, 10, -135, 65, -40 },
        { 1, 0, -10, 711, 511, -40 },
        { 1, 1, 10, -135, 65, 40 },
        { 1, 0, -10, 711, 511, 40 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
    },
    {
        { 1, 0, -10, 711, 511, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 2, 0, 0, -135, 65, 0 },
    },
    {
        { 1, 0, -30, 711, 511, -60 },
        { 1, 0, -10, 741, 541, -20 },
        { 1, 0, -30, 711, 511, 20 },
        { 1, 0, -10, 741, 541, 60 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 2, 0, 0, -135, 65, 0 },
    },
    {
        { 1, 1, 10, -135, 65, 0 },
        { 1, 0, -30, 711, 511, -40 },
        { 1, 0, -10, 741, 541, 0 },
        { 1, 0, -30, 711, 511, 40 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
    },
    {
        { 1, 1, 30, -135, 65, -20 },
        { 1, 1, 10, -165, 35, 20 },
        { 1, 0, -30, 711, 511, -20 },
        { 1, 0, -10, 741, 541, 20 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
    },
    {
        { 1, 1, 10, -135, 65, 0 },
        { 1, 0, -10, 711, 511, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
    },
    {
        { 1, 1, -20, -135, 65, -40 },
        { 1, 0, -30, 711, 511, -40 },
        { 1, 1, -20, -135, 65, 40 },
        { 1, 0, -30, 711, 511, 40 },
        { 1, 1, 30, 0, 0, 0 },
        { 1, 0, 20, 0, 0, 0 },
        { 1, 1, 30, 0, 0, 0 },
        { 1, 0, 20, 0, 0, 0 },
    },
    {
        { 1, 0, -10, 711, 511, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
    },
};
u32 lbl_1_data_624[12] = {
    0x0030000B, 0x0030000D, 0x0030000F, 0x00300011,
    0x00300013, 0x00300015, 0x00300017, 0x00300019,
    0x0030001B, 0x0030001D, 0x0030001F, 0x00300021,
};
u32 lbl_1_data_654[6] = {
    0xE51E46FF, 0x0F25EDFF, 0x037F3CFF,
    0xDFD525FF, 0x7A0DC0FF, 0xDA6C28FF,
};
char lbl_1_data_66C[] = "# MINIGAME NO ERROR (%2d)\n";
char lbl_1_data_687[] = "# MARIO PARTY 7 :: MP7-MG-700 MINIGAME INST\n";
s16 lbl_1_data_6B4 = -1;

/* Slides the five pad sprite groups: each active slot eases from x[1] to x[2] (phase 0, sine) or back
 * (phase 1, cosine) over its own duration; the whole state ends after 45 frames. */
void fn_1_730C(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 5; i++) {
        f32 x;

        if (lbl_1_bss_14C[i][0] != 0) {
            if (obj->work[0] == 0) {
                x = fn_1_168(lbl_1_bss_14C[i][1], lbl_1_bss_14C[i][2], lbl_1_bss_14C[i][4], lbl_1_bss_14C[i][5]);
            } else {
                x = fn_1_32C(lbl_1_bss_14C[i][2], lbl_1_bss_14C[i][1], lbl_1_bss_14C[i][4], lbl_1_bss_14C[i][5]);
            }
            HuSprGrpPosSet(lbl_1_bss_E0[i], x, lbl_1_bss_14C[i][3]);
            if (++lbl_1_bss_14C[i][4] > lbl_1_bss_14C[i][5]) {
                lbl_1_bss_14C[i][4] = lbl_1_bss_14C[i][5] + 5;
            }
        }
    }
    if (++obj->work[1] > 45) {
        obj->objFunc = NULL;
    }
}

/* Starts the pad sprite slide-in (phase 0, fn_1_730C) with random durations; parks and unhides the
 * sprite groups of the active slots. */
void fn_1_7818(void)
{
    OMOBJ *obj = lbl_1_bss_2C;
    s16 i;

    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->objFunc = fn_1_730C;
    for (i = 0; i < 5; i++) {
        lbl_1_bss_14C[i][4] = 0;
        lbl_1_bss_14C[i][5] = frandmod(20) + 20;
        if (lbl_1_bss_14C[i][0] != 0) {
            HuSprGrpPosSet(lbl_1_bss_E0[i], 1000.0f, 1000.0f);
            HuSprGrpAttrReset(lbl_1_bss_E0[i], 4);
        }
    }
}

/* Starts the pad sprite slide-out (phase 1, fn_1_730C) with random durations. */
void fn_1_793C(void)
{
    OMOBJ *obj = lbl_1_bss_2C;
    s16 i;

    obj->work[0] = 1;
    obj->work[1] = 0;
    obj->objFunc = fn_1_730C;
    for (i = 0; i < 5; i++) {
        lbl_1_bss_14C[i][4] = 0;
        lbl_1_bss_14C[i][5] = frandmod(20) + 20;
    }
}

/* Object setup for the pad / team screen: creates five sprite groups (bss_E0). Groups 0-3 hold a pad
 * icon (member 0, colored by the slot's group) plus, per layout entry, a character icon and a COM
 * badge; group 4 holds the shared team icon of layouts that use it (data_324 row 7, show 2). Each
 * group's slide animation data goes to bss_14C. */
void fn_1_79EC(OMOBJ *obj)
{
    s16 n;
    s16 i;
    s16 colorNo;
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *anim;

    if (lbl_1_bss_8->type == MG_TYPE_678) {
        n = 8;
    } else {
        n = 4;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x30000A, 0x10000000, 2));
    for (i = 0; i < 5; i++) {
        grp = lbl_1_bss_E0[i] = HuSprGrpCreate(10);
        spr = HuSprCreate(anim, 10, 1);
        HuSprGrpMemberSet(grp, 0, spr);
        if (i == 4 || (i != 4 && lbl_1_data_324[lbl_1_bss_EA][i].type == 1)) {
            HuSprScaleSet(grp, 0, -1.0f, 1.0f);
        }
        if (i == 4) {
            if (lbl_1_bss_8->type == MG_TYPE_KUPA) {
                colorNo = 4;
            } else {
                colorNo = 5;
            }
            HuSprColorSet(grp, 0, ((u8 *)&lbl_1_data_654[colorNo])[0], ((u8 *)&lbl_1_data_654[colorNo])[1],
                          ((u8 *)&lbl_1_data_654[colorNo])[2]);
            if (lbl_1_data_324[lbl_1_bss_EA][7].show == 2) {
                lbl_1_bss_14C[i][0] = 1;
                lbl_1_bss_14C[i][1] = lbl_1_data_324[lbl_1_bss_EA][7].x;
                lbl_1_bss_14C[i][2] = lbl_1_data_324[lbl_1_bss_EA][7].unk8;
                lbl_1_bss_14C[i][3] = lbl_1_data_324[lbl_1_bss_EA][7].y + 162;
            } else {
                lbl_1_bss_14C[i][0] = 0;
            }
            HuSprPosSet(grp, 0, 0.0f, 32.0f);
        } else {
            colorNo = lbl_1_data_12[i];
            HuSprColorSet(grp, 0, ((u8 *)&lbl_1_data_654[colorNo])[0], ((u8 *)&lbl_1_data_654[colorNo])[1],
                          ((u8 *)&lbl_1_data_654[colorNo])[2]);
            if (lbl_1_data_324[lbl_1_bss_EA][i].show == 1) {
                lbl_1_bss_14C[i][0] = 1;
                lbl_1_bss_14C[i][1] = lbl_1_data_324[lbl_1_bss_EA][i].x;
                lbl_1_bss_14C[i][2] = lbl_1_data_324[lbl_1_bss_EA][i].unk8;
                lbl_1_bss_14C[i][3] = lbl_1_data_324[lbl_1_bss_EA][i].y + 170;
            } else {
                lbl_1_bss_14C[i][0] = 0;
            }
            HuSprPosSet(grp, 0, 0.0f, 24.0f);
        }
    }
    for (i = 0; i < n; i++) {
        if (lbl_1_data_324[lbl_1_bss_EA][i].show != 0) {
            grp = lbl_1_bss_E0[i % 4];
            anim = HuSprAnimRead(HuDataSelHeapReadNum(
                lbl_1_data_624[lbl_1_data_2[i]] + lbl_1_data_324[lbl_1_bss_EA][i].type, 0x10000000, 2));
            spr = HuSprCreate(anim, 5 - i / 4, 0);
            HuSprGrpMemberSet(grp, i / 4 + 1, spr);
            HuSprPosSet(grp, i / 4 + 1, lbl_1_data_324[lbl_1_bss_EA][i].unk4, 0.0f);
            if (lbl_1_data_22[i] != 0) {
                anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300025, 0x10000000, 2));
                spr = HuSprCreate(anim, i / 4, 0);
                HuSprGrpMemberSet(grp, i / 4 + 3, spr);
                HuSprPosSet(grp, i / 4 + 3, lbl_1_data_324[lbl_1_bss_EA][i].unk4, 36.0f);
            }
        }
    }
    if (lbl_1_data_324[lbl_1_bss_EA][7].show == 2) {
        grp = lbl_1_bss_E0[4];
        if (lbl_1_bss_8->type == MG_TYPE_KUPA) {
            anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300024, 0x10000000, 2));
        } else {
            anim = HuSprAnimRead(HuDataSelHeapReadNum(0x300023, 0x10000000, 2));
        }
        spr = HuSprCreate(anim, 5, 0);
        HuSprGrpMemberSet(grp, 1, spr);
        HuSprPosSet(grp, 1, lbl_1_data_324[lbl_1_bss_EA][7].unk4, 0.0f);
    }
    for (i = 0; i < 5; i++) {
        HuSprGrpAttrSet(lbl_1_bss_E0[i], 4);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}


void fn_1_82C0(void)
{
}

/* Collects the pad buttons of every human player that takes part in this minigame type into
 * bss_32 (held) and bss_34 (pressed this frame). Type 8 walks eight slots (pad from slot % 4),
 * type 6 only team 0 or 1 humans, the 0x1000 flag only team 0 humans, otherwise all four. */
void fn_1_82C4(void)
{
    s16 i;

    lbl_1_bss_32 = 0;
    lbl_1_bss_34 = 0;
    if (lbl_1_bss_8->type == 8) {
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                lbl_1_bss_32 |= HuPadBtn[GwPlayerConf[i % 4].padNo];
                lbl_1_bss_34 |= HuPadBtnDown[GwPlayerConf[i % 4].padNo];
            }
        }
    } else if (lbl_1_bss_8->type == 6) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0 && (GwPlayerConf[i].grp == 0 || GwPlayerConf[i].grp == 1)) {
                lbl_1_bss_32 |= HuPadBtn[GwPlayerConf[i].padNo];
                lbl_1_bss_34 |= HuPadBtnDown[GwPlayerConf[i].padNo];
            }
        }
    } else if (lbl_1_bss_8->flag & 0x1000) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0 && GwPlayerConf[i].grp == 0) {
                lbl_1_bss_32 |= HuPadBtn[GwPlayerConf[i].padNo];
                lbl_1_bss_34 |= HuPadBtnDown[GwPlayerConf[i].padNo];
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                lbl_1_bss_32 |= HuPadBtn[GwPlayerConf[i].padNo];
                lbl_1_bss_34 |= HuPadBtnDown[GwPlayerConf[i].padNo];
            }
        }
    }
}

/* Returns 1 when no human player takes part in this minigame type (every checked slot is COM),
 * using the same slot selection as fn_1_82C4. */
s16 fn_1_8718(void)
{
    s16 i;

    if (lbl_1_bss_8->type == 8) {
        for (i = 0; i < 8; i++) {
            if (GwPlayerConf[i].iscom == 0) {
                break;
            }
        }
        if (i == 8) {
            return 1;
        }
    } else if (lbl_1_bss_8->type == 6) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0 && (GwPlayerConf[i].grp == 0 || GwPlayerConf[i].grp == 1)) {
                break;
            }
        }
        if (i == 4) {
            return 1;
        }
    } else if (lbl_1_bss_8->flag & 0x1000) {
        for (i = 0; i < 4; i++) {
            if (GwPlayerConf[i].iscom == 0 && GwPlayerConf[i].grp == 0) {
                break;
            }
        }
        if (i == 4) {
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

/* Same as fn_1_2B60: closes the movie and frees its sprite. */
void fn_1_890C(void)
{
    HuTHPClose();
    while (HuTHPProcCheck() != 0) {
        HuPrcVSleep();
        HuTHPClose();
    }
    HuSprAnimKill(lbl_1_bss_54);
}

/* All COM groups skip the wait. On confirm everything slides out and the minigame overlay is
 * called; on cancel the overlay returns instead. */
void fn_1_8954(void)
{
    volatile u8 cancel; // MATCH HACK
    OMOBJ *o0;
    OMOBJ *o1;
    OMOBJ *o2;
    OMOBJ *o3;
    OMOBJ *o4;
    OMOBJ *o5;
    OMOBJ *o6;
    OMOBJ *o7;
    OMOBJ *o8;
    OMOBJ *o9;
    OMOBJ *o10;
    OMOBJ *o11;
    OMOBJ *o12;
    OMOVLHIS *his;
    INSTCAM *cam;
    OMOBJ *o13;
    s16 i;
    s16 j;

    cancel = 0;
    HuPrcVSleep(10);
    fn_1_9DF8();
    HuAudBGMPlay(0x32);
    WipeCreate(1, 0, 30);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    o0 = lbl_1_bss_18;
    Hu3DMotionShiftSet(o0->mdlId[0], o0->mtnId[0], 0.0f, 0.0f, 0);
    o1 = lbl_1_bss_24;
    o1->work[0] = 0;
    o1->work[1] = 0;
    HuSprGrpPosSet(o1->work[2], 1000.0f, 1000.0f);
    HuSprGrpPosSet(o1->work[3], 1000.0f, 1000.0f);
    HuSprGrpAttrReset(o1->work[2], 4);
    HuSprGrpAttrReset(o1->work[3], 4);
    o1->objFunc = fn_1_3FB8;
    o2 = lbl_1_bss_28;
    o2->work[0] = 0;
    o2->work[1] = 0;
    HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][0], 1000.0f, 1000.0f);
    HuWinPosSet(lbl_1_bss_84[lbl_1_bss_58][1], 1000.0f, 1000.0f);
    HuWinDispOn(lbl_1_bss_84[lbl_1_bss_58][0]);
    HuWinDispOn(lbl_1_bss_84[lbl_1_bss_58][1]);
    o2->objFunc = fn_1_55C4;
    fn_1_4480(0);
    o3 = lbl_1_bss_2C;
    o3->work[0] = 0;
    o3->work[1] = 0;
    o3->objFunc = fn_1_730C;
    for (i = 0; i < 5; i++) {
        lbl_1_bss_14C[i][4] = 0;
        lbl_1_bss_14C[i][5] = frandmod(20) + 20;
        if (lbl_1_bss_14C[i][0] != 0) {
            HuSprGrpPosSet(lbl_1_bss_E0[i], 1000.0f, 1000.0f);
            HuSprGrpAttrReset(lbl_1_bss_E0[i], 4);
        }
    }
    o4 = lbl_1_bss_1C;
    Hu3DMotionShiftSet(o4->mdlId[0], o4->mtnId[1], 0.0f, 10.0f, 0x40000001);
    Hu3DMotionShiftSpeedSet(o4->mdlId[0], 2.0f);
    o4->work[0] = 0;
    o4->work[1] = 0;
    o4->work[2] = 0;
    o4->work[3] = 0;
    HuAudFXPlay(0x347);
    o4->objFunc = fn_1_2BA8;
    while (o4->objFunc != 0) {
        HuPrcVSleep();
    }
    o5 = lbl_1_bss_20;
    o5->work[0] = 1;
    while (1) {
        HuPrcVSleep();
        if (fn_1_8718() != 0) {
            HuPrcSleep(60);
            HuAudFXPlay(0x19);
            break;
        }
        fn_1_82C4();
        if (MgInstExitF != 0 && (lbl_1_bss_34 & 0x200)) {
            HuAudFXPlay(0x28);
            cancel = 1;
            break;
        }
        if (lbl_1_bss_34 & 0x4000) {
            HuAudFXPlay(0x2C);
            HuAudFXPlay(0x18);
            o6 = lbl_1_bss_1C;
            Hu3DMotionShiftSet(o6->mdlId[0], o6->mtnId[2], 0.0f, 10.0f, 0);
            o6->work[0] = 0;
            o6->work[1] = 0;
            o6->work[2] = 0;
            o6->work[3] = 0;
            o6->objFunc = fn_1_3704;
            fn_1_4480(-1);
        } else if (lbl_1_bss_34 & 0x2000) {
            HuAudFXPlay(0x2C);
            HuAudFXPlay(0x18);
            o7 = lbl_1_bss_1C;
            Hu3DMotionShiftSet(o7->mdlId[0], o7->mtnId[2], 0.0f, 10.0f, 0);
            o7->work[0] = 0;
            o7->work[1] = 0;
            o7->work[2] = 0;
            o7->work[3] = 0;
            o7->objFunc = fn_1_3704;
            fn_1_4480(1);
        } else if (lbl_1_bss_34 & 0x1000) {
            HuAudFXPlay(0x19);
            GWMgPlayNumAdd(1);
            break;
        } else if (lbl_1_data_0 != 0 && (lbl_1_bss_34 & 0x10)) {
            HuAudFXPlay(0x19);
            his = omOvlHisGet(0);
            omOvlHisChg(0, 6, 1, his->stat);
            _SetFlag(0x10010);
            break;
        }
    }
    if (cancel == 0) {
        cam = &lbl_1_bss_8C;
        cam->callback = fn_1_1B58;
        o8 = lbl_1_bss_18;
        o8->work[0] = 0;
        o8->work[1] = 0;
        o8->objFunc = fn_1_2548;
        o9 = lbl_1_bss_24;
        o9->work[0] = 1;
        o9->work[1] = 0;
        o9->objFunc = fn_1_3FB8;
        o10 = lbl_1_bss_28;
        o10->work[0] = 1;
        o10->work[1] = 0;
        o10->objFunc = fn_1_55C4;
        o11 = lbl_1_bss_2C;
        o11->work[0] = 1;
        o11->work[1] = 0;
        o11->objFunc = fn_1_730C;
        for (j = 0; j < 5; j++) {
            lbl_1_bss_14C[j][4] = 0;
            lbl_1_bss_14C[j][5] = frandmod(20) + 20;
        }
        o12 = lbl_1_bss_1C;
        Hu3DMotionShiftSet(o12->mdlId[0], o12->mtnId[1], 0.0f, 10.0f, 0x40000001);
        Hu3DMotionShiftSpeedSet(o12->mdlId[0], 2.0f);
        o12->work[0] = 0;
        o12->work[1] = 1;
        o12->work[2] = 0;
        o12->work[3] = 0;
        o12->objFunc = fn_1_2BA8;
        o13 = lbl_1_bss_20;
        o13->work[0] = 0;
        HuPrcSleep(60);
    }
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(2, 0, 30);
    while (WipeCheckEnd() != 0) {
        HuPrcVSleep();
    }
    HuTHPClose();
    while (HuTHPProcCheck() != 0) {
        HuPrcVSleep();
        HuTHPClose();
    }
    HuSprAnimKill(lbl_1_bss_54);
    if (cancel == 0) {
        fn_1_9ECC();
        omSysPauseEnable(1);
        omOvlCallEx(lbl_1_bss_8->ovl, 1, 0, 0);
    } else {
        fn_1_9E70();
        omSysPauseEnable(1);
        omOvlReturnEx(1, 1);
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Setup (the body of ObjectSetup). */
void fn_1_91D8(void)
{
    s16 i;
    s16 grpCount[4];
    HU3D_LIGHTID light;
    OMOBJMAN *objMan;
    INSTCAM *cam;
    OMOVLHIS *his;
    OMOVLHIS *his2;

    lbl_1_bss_10 = omInitObjMan(32, 0x2000);
    omSysPauseEnable(0);
    lbl_1_bss_30 = GwSystem.mgNo;
    if (lbl_1_bss_30 < 0 || lbl_1_bss_30 > 0x5A) {
        OSReport(lbl_1_data_32);
        OSReport(lbl_1_data_66C, lbl_1_bss_30);
        OSReport(lbl_1_data_32);
        lbl_1_bss_30 = 0;
    }
    lbl_1_bss_8 = &MgDataTbl[lbl_1_bss_30];
    if (_CheckFlag(0x30002)) {
        lbl_1_bss_C = lbl_1_bss_8->instMes[MG_INST_TYPE_DECATHLON];
    } else {
        lbl_1_bss_C = lbl_1_bss_8->instMes[MG_INST_TYPE_DAY];
    }
    GWMgUnlockSet(lbl_1_bss_30 + 0x2BD);
    HuDataDirClose(lbl_1_bss_8->dataDir);
    lbl_1_data_0 = 1;
    if (lbl_1_bss_0 == 2) {
        if (lbl_1_bss_8->flag & 0x20) {
            for (i = 0; i < 4; i++) {
                GwPlayerConf[i].grp = GwPlayerConf[i].grp / 2;
            }
        }
        if (_CheckFlag(0x30001) && !_CheckFlag(0x30002)) {
            HuPrcChildCreate(fn_1_9F04, 0x3000, 0x3000, 0, lbl_1_bss_10);
            return;
        } else {
            fn_1_9D58();
            omSysPauseEnable(1);
            omOvlReturnEx(1, 1);
        }
        return;
    }
    for (i = 0; sndGrpTable[i].ovl != -1; i++) {
        if (lbl_1_bss_8->ovl == sndGrpTable[i].ovl) {
            break;
        }
    }
    if (sndGrpTable[i].ovl != -1) {
        HuAudSndGrpSetSet(sndGrpTable[i].grpSet);
    }
    lbl_1_bss_36 = 0;
    lbl_1_bss_38 = 0;
    GwSystem.mgPlayers = -1;
    if (lbl_1_bss_8->ovl == 0x2B) {
        grpCount[0] = grpCount[1] = grpCount[2] = grpCount[3] = 0;
        for (i = 0; i < 4; i++) {
            grpCount[GwPlayerConf[i].grp]++;
        }
        if (grpCount[0] == 2 && grpCount[1] == 2) {
            GwSystem.mgPlayers = 0;
            lbl_1_bss_36 = 1;
            lbl_1_bss_38 = 0;
        } else {
            GwSystem.mgPlayers = 1;
            lbl_1_bss_36 = 2;
            lbl_1_bss_38 = 1;
        }
    }
    if (lbl_1_bss_8->ovl == 0x51) {
        grpCount[0] = grpCount[1] = grpCount[2] = grpCount[3] = 0;
        for (i = 0; i < 4; i++) {
            grpCount[GwPlayerConf[i].grp]++;
        }
        if (grpCount[0] == 1 && grpCount[1] == 1) {
            GwSystem.mgPlayers = 1;
            lbl_1_bss_36 = 2;
            lbl_1_bss_38 = 1;
            lbl_1_bss_C = lbl_1_bss_8->instMes[MG_INST_TYPE_NIGHT];
        } else {
            GwSystem.mgPlayers = 0;
            lbl_1_bss_36 = 3;
            lbl_1_bss_38 = 0;
        }
    }
    fn_1_6604();
    if (_CheckFlag(0x10011) && lbl_1_bss_8->ovl == 0x5B) {
        lbl_1_data_0 = 0;
    }
    if (!(!_CheckFlag(0x30001)
        && (lbl_1_bss_8->type == 0 || lbl_1_bss_8->type == 1 || lbl_1_bss_8->type == 2 || lbl_1_bss_8->type == 3
            || lbl_1_bss_8->type == 8))) {
        his2 = omOvlHisGet(0);
        omOvlHisChg(0, 6, 2, his2->stat);
    } else {
        his = omOvlHisGet(0);
        omOvlHisChg(0, 0x73, his->evtno, his->stat);
    }
    if (!_CheckFlag(5) || !GWMgInstDispGet() || lbl_1_bss_8->type == 9) {
        GWMgPlayNumAdd(1);
        fn_1_9D58();
        omSysPauseEnable(1);
        omOvlCallEx(lbl_1_bss_8->ovl, 1, 0, 0);
        return;
    }
    Hu3DGLightInfinitytSet(light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f, -1.0f, 255, 255, 255));
    Hu3DGLightStaticSet(light, 1);
    objMan = lbl_1_bss_10;
    cam = &lbl_1_bss_8C;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 30.0f, 10.0f, 5000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    memset(cam, 0, sizeof(INSTCAM));
    cam->callback = fn_1_180C;
    if (cam->callback) {
        cam->callback(cam);
    }
    omAddObjEx(objMan, 0x7FDA, 0, 0, -1, fn_1_D94);
    HuWinInit(0);
    lbl_1_bss_14 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_2244);
    lbl_1_bss_18 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_28B4);
    lbl_1_bss_1C = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_3854);
    lbl_1_bss_20 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_3E64);
    lbl_1_bss_24 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_4374);
    lbl_1_bss_28 = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_5C88);
    lbl_1_bss_2C = omAddObjEx(lbl_1_bss_10, 0x1000, 4, 4, -1, fn_1_79EC);
    HuPrcChildCreate(fn_1_8954, 0x3000, 0x3000, 0, lbl_1_bss_10);
}

/* Entry point called by the overlay loader. */
void ObjectSetup(void)
{
    OSReport(lbl_1_data_32);
    OSReport(lbl_1_data_687);
    OSReport(lbl_1_data_32);
    lbl_1_bss_0 = omovlevtno;
    lbl_1_bss_4 = omovlstat;
    _ClearFlag(0x10010);
    _ClearFlag(0x1000C);
    fn_1_91D8();
}

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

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

void fn_1_9D58(void)
{
    HuDataDirClose(0x300000);
    HuDataDirClose(0xE20000);
    HuDataDirClose(0xE30000);
}

/* Process: reads the minigame's data directory in the background, then flags bss_5A. */
void fn_1_9D8C(void)
{
    lbl_1_data_6B4 = HuDataDirReadAsync(lbl_1_bss_8->dataDir);
    while (HuDataGetAsyncStat(lbl_1_data_6B4) == 0) {
        HuPrcVSleep();
    }
    lbl_1_bss_5A = 1;
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

void fn_1_9DF8(void)
{
    HuDataDirClose(0x300000);
    HuDataDirClose(0xE20000);
    HuDataDirClose(0xE30000);
    lbl_1_bss_5A = 0;
    lbl_1_data_6B4 = -1;
    HuPrcChildCreate(fn_1_9D8C, 0x3000, 0x3000, 0, lbl_1_bss_10);
}

/* Cancels the background read if still running, otherwise closes the minigame directory. */
void fn_1_9E70(void)
{
    if (HuDataGetAsyncStat(lbl_1_data_6B4) == 0) {
        HuDataDirCancel(lbl_1_data_6B4);
    } else {
        HuDataDirClose(lbl_1_bss_8->dataDir);
    }
}

/* Waits until the background read process has finished. */
void fn_1_9ECC(void)
{
    while (lbl_1_bss_5A == 0) {
        HuPrcVSleep();
    }
}

void fn_1_9F04(void)
{
    HuWinInit(0);
    SLSaveMode(0);
    omSysPauseEnable(1);
    omOvlReturnEx(1, 1);
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}
