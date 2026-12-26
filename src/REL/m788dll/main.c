#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/window.h"
#include "game/wipe.h"

/* m788: voice recognition minigame. A 3x3 grid of cards shows words; players say the word that is called out. */

extern void OSReport(const char *fmt, ...);
extern void *memset(void *dst, int val, u32 n);
extern double sin(double x);

#pragma dont_inline on

/* Camera keyframe (data table lbl_1_data_E8). The work copy lives at M788Work.cam. */
typedef struct M788Cam_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ f32 fov;
    /* 0x30 */ f32 frame; /* Frame counter of the running camera move (work copy only). */
} M788CAM; /* size 0x34 */

/* Card on the 3x3 grid. */
typedef struct M788Card_s {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ s16 mdl;
    /* 0x04 */ s32 slot; /* Word slot; negative once the word is picked. */
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec rot;
    /* 0x20 */ u8 unk20[0x20 - 0x20];
} M788CARD; /* size 0x20 */

struct M788Fx_s;
typedef void (*M788FXFUNC)(struct M788Fx_s *fx, s16 mode);

/* Effect (confetti/spark) object. */
typedef struct M788Fx_s {
    /* 0x00 */ s8 unk0_7 : 1;
    /* 0x00 */ s8 unk0_6 : 1;
    /* 0x00 */ s8 unk0_5 : 1;
    /* 0x00 */ s8 unk0_4 : 1;
    /* 0x00 */ s8 unk0_3 : 1;
    /* 0x00 */ s8 unk0_2 : 1;
    /* 0x00 */ s8 unk0_1 : 1;
    /* 0x00 */ s8 unk0_0 : 1;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 mdl;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ M788FXFUNC func;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec target;
    /* 0x3C */ Vec cur;
    /* 0x48 */ f32 ampX;
    /* 0x4C */ f32 ampY;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ Vec rot;
} M788FX; /* size 0x60 */


typedef struct M788Mic_s {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 ctxA; /* "mg_yes" context */
    /* 0x04 */ s16 ctxB; /* "m788_words" context */
    /* 0x06 */ u16 result; /* Latest recognition result: 0 none, 1..9 word, 100 low score. */
    /* 0x08 */ f32 unk8;
    /* 0x0C */ s32 (*poll)(struct M788Mic_s *mic);
} M788MIC; /* size 0x10 */

/* Motion table entry: motion data id, then the model attr set with it. */
typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ s32 attr;
} M788MOT; /* size 0x8 */

/* Player work (0x58 bytes). */
typedef struct M788Player_s {
    /* 0x00 */ s8 win;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s8 state;
    /* 0x03 */ s8 unk3;
    /* 0x04 */ s16 padNo;
    /* 0x06 */ s16 grp;
    /* 0x08 */ s16 iscom;
    /* 0x0A */ s16 dif;
    /* 0x0C */ s16 charNo;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 no;
    /* 0x12 */ s16 mdl;
    /* 0x14 */ s16 motion[4];
    /* 0x1C */ s16 scoreBox;
    /* 0x1E */ s16 score;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec rot;
    /* 0x3C */ Vec vel;
    /* 0x48 */ MGSCORE *scoreObj;
    /* 0x4C */ void (*func)(s16);
    /* 0x50 */ s32 unk50;
    /* 0x54 */ M788MOT *motTbl;
} M788PLAYER; /* size 0x58 */

/* Spawn slot (12 per round); bit flags pick the lane pattern, the group and the direction. */
typedef struct M788Spawn_s {
    /* 0x00 */ s8 pat7 : 1;
    /* 0x00 */ s8 pat6 : 1;
    /* 0x00 */ s8 pat5 : 1;
    /* 0x00 */ s8 dir : 1;
    /* 0x00 */ s8 grp3 : 1;
    /* 0x00 */ s8 grp2 : 1;
    /* 0x00 */ s8 grp1 : 1;
    /* 0x00 */ s8 live : 1;
    /* 0x04 */ s32 kind;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ u32 key;
} M788SPAWN; /* size 0x10 */

typedef struct M788Hook_s {
    /* 0x00 */ void *buf;
    /* 0x04 */ f32 level;
    /* 0x08 */ s32 w;
    /* 0x0C */ s32 h;
    /* 0x10 */ s32 unk10[2];
} M788HOOK;

/* Cheer effect model (0x24 bytes), six per game. */
struct M788Efx_s;
typedef void (*M788EFXFUNC)(struct M788Efx_s *efx);

typedef struct M788Efx_s {
    /* 0x00 */ s16 mdl;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec rot;
    /* 0x20 */ M788EFXFUNC func;
} M788EFX; /* size 0x24 */

/* Falling object work (bss slot table, 18 entries). */
typedef struct M788Obj_s {
    /* 0x00 */ s8 flags;
    /* 0x01 */ s8 unk1;
    /* 0x02 */ s8 active;
    /* 0x03 */ s8 unk3;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ s8 kind;
    /* 0x06 */ s8 unk6;
    /* 0x07 */ s8 unk7;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 mdl;
    /* 0x10 */ s16 motion[4];
    /* 0x18 */ M788HOOK *hook;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ f32 radius;
    /* 0x44 */ M788MOT *motTbl;
    /* 0x48 */ void (*func)(struct M788Obj_s *, s16);
} M788OBJ;

/* Game manager work (bss_F8). */
typedef struct M788Work_s {
    /* 0x000 */ s8 flag0_7 : 1;
    /* 0x000 */ s8 flag0_6 : 1;
    /* 0x000 */ s8 flag0_5 : 1;
    /* 0x000 */ s8 flag0_4 : 1;
    /* 0x000 */ s8 flag0_3 : 1;
    /* 0x000 */ s8 flag0_2 : 1;
    /* 0x000 */ s8 flag0_1 : 1;
    /* 0x000 */ s8 flag0_0 : 1;
    /* 0x001 */ s8 curPlayer;
    /* 0x002 */ s8 stage;
    /* 0x003 */ u8 unk3;
    /* 0x004 */ s16 mdl[10];
    /* 0x018 */ s16 winId;
    /* 0x01A */ s16 bgm;
    /* 0x01C */ s16 unk1C;
    /* 0x01E */ s16 unk1E;
    /* 0x020 */ f32 timer;
    /* 0x024 */ s32 unk24;
    /* 0x028 */ M788MIC *mic;
    /* 0x02C */ M788CAM cam;
    /* 0x060 */ M788CARD card[9];
    /* 0x180 */ M788FX *fx[5];
    /* 0x194 */ M788PLAYER *player[4];
    /* 0x1A4 */ M788OBJ *obj[18];
    /* 0x1EC */ M788EFX *efxA[2];
    /* 0x1F4 */ M788EFX *efxB[4];
    /* 0x204 */ MGTIMER *timerObj;
    /* 0x208 */ void (*stageFunc)(void);
    /* 0x20C */ OMOBJMAN *objman;
} M788WORK; /* size 0x210 */

/* Rodata-backed structure copies referenced by the lighting setup. */
void fn_1_268(s16 mode, s16 frame);
void fn_1_384(s16 mode, s16 frame);
void fn_1_4FC(s16 mode, s16 frame);
void fn_1_B1C(s16 mode, s16 frame);
void fn_1_11E8(s16 mode, s16 frame);
void fn_1_1244(s16 mode, s16 frame);
void fn_1_1780(s16 mode, s16 frame);
void fn_1_1860(s16 mode, s16 frame);
void fn_1_1864(s16 mode, s16 frame);
void fn_1_3084(M788FX *fx, s16 mode);
void fn_1_560(void);
void fn_1_B98(void);
void fn_1_C94(void);
void fn_1_8760(M788OBJ *obj, s16 mode);
void fn_1_B0EC(M788OBJ *obj);
void fn_1_B608(M788OBJ *obj, f32 level);
void fn_1_97A8(s32 seId, Vec *pos, s16 camera);
s32 fn_1_819C(M788OBJ *obj, s16 mode);
void fn_1_9260(s16 score);
s32 fn_1_9650(M788MIC *mic);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, 0, fn_1_268, fn_1_384, fn_1_4FC, fn_1_B1C, fn_1_11E8, fn_1_1244, fn_1_1780, fn_1_1860, fn_1_1864 };


void fn_1_144(void);
void fn_1_19B0(void);
void fn_1_2A7C(void);
void fn_1_2B30(void);
void fn_1_2BFC(void);
void fn_1_3C94(void);
void fn_1_2D0C(void);
void fn_1_474C(void);
void fn_1_66C4(void);
void fn_1_67BC(void);
void fn_1_6928(M788OBJ *obj);
void fn_1_6BC8(u8 idx, M788OBJ *obj);
void fn_1_6C68(void);
void fn_1_74B8(void);
void fn_1_770C(s32 idx, u32 *keys);
void fn_1_8A4C(void);
void fn_1_8A50(s32 dataNum, s32 idx);
void fn_1_8C70(M788EFX *efx);
void fn_1_8CE8(M788EFX *efx);
void fn_1_8D5C(M788EFX *efx);
void fn_1_8DD4(M788EFX *efx);
void fn_1_9068(M788EFX *efx);
void fn_1_90E0(M788EFX *efx);
void fn_1_8FD8(void);
void fn_1_8E48(s32 idx);
void fn_1_9154(void);
void fn_1_92C0(void);
void fn_1_9388(void);
void fn_1_4C14(s32 frame);
void fn_1_4EE8(s32 frame);
void fn_1_4EE8(s32 frame);
s32 fn_1_1DC0(f32 n, s32 from, u32 to);
void fn_1_5644(void);
void fn_1_522C(s32 frame);
s32 fn_1_9410(void);
void fn_1_2F1C(s16 mode);
void fn_1_42DC(void);
void fn_1_91E8(void);

s32 fn_1_3C0C(void);
void fn_1_9334(void);
void fn_1_3E30(f32 level);
void fn_1_3E90(void);
void fn_1_4000(void);
void fn_1_6AD4(void);
void fn_1_6D08(void);
void fn_1_785C(void);
void fn_1_7C78(void);
void fn_1_9758(void);
void fn_1_9474(MCResponse_s *res);
void fn_1_952C(MCResponse_s *res);


void fn_1_5D50(M788PLAYER *p);
s32 fn_1_56F4(M788PLAYER *p);
void fn_1_5FAC(M788PLAYER *p);
void fn_1_6208(M788PLAYER *p);
void fn_1_6468(M788PLAYER *p);
M788PLAYER *fn_1_47F8(s16 no);
void fn_1_66C4(void);
void fn_1_67BC(void);
void fn_1_6928(M788OBJ *obj);
void fn_1_6BC8(u8 idx, M788OBJ *obj);
void fn_1_6C68(void);
void fn_1_74B8(void);
void fn_1_770C(s32 idx, u32 *keys);
void fn_1_B660(s32 *arr, s32 lo, s32 hi);
void fn_1_BB04(s32 *arr, s32 a, s32 b);
void fn_1_1A48(M788CAM *cam);
void fn_1_4C14(s32 frame);
void fn_1_4EE8(s32 frame);
void fn_1_B584(M788OBJ *obj);
void fn_1_8108(s16 frame);
void fn_1_8BDC(void);
s32 fn_1_8578(void);
void fn_1_B200(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
void (*lbl_1_data_28[4])(M788PLAYER *) = { fn_1_5D50, fn_1_5FAC, fn_1_6208, fn_1_6468 };
s32 lbl_1_data_38[12] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009,
    0x1000A, 0x1000B };
s32 lbl_1_data_68[9] = { 0xA60003, 0xA60004, 0xA60005, 0xA60006, 0xA60007, 0xA60008, 0xA60009, 0xA6000A, 0xA6000B };
s32 lbl_1_data_8C[3] = { 0xA60014, 0xA60015, 0xA60016 };
M788MOT lbl_1_data_98[4] = { { 0xB00000, 0x40000001 }, { 0xB00001, 0x40000001 }, { 0xB00006, 0 }, { 0xB00007, 0 } };
M788MOT lbl_1_data_B8[3] = { { 0xA6000D, 0x40000001 }, { 0xA6000E, 0x40000001 }, { 0xA6000F, 0 } };
M788MOT lbl_1_data_D0[3] = { { 0xA60011, 0x40000001 }, { 0xA60012, 0x40000001 }, { 0xA60013, 0 } };
M788CAM lbl_1_data_E8[4] = {
    { { 0.0f, 970.0f, 400.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 681.0f, -250.0f }, -90.0f, -90.0f, 45.0f, 0.0f },
    { { 0.0f, 1500.0f, 2752.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1500.0f, -2180.0f }, -90.0f, -90.0f, 15.0f, 0.0f },
    { { 0.0f, 462.0f, -81.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 441.0f, -171.0f }, -90.0f, -90.0f, 45.0f, 0.0f },
    { { 0 } },
};
char lbl_1_data_1B8[] = "----------------M788_MINIGAMEDLLSTART--------------------\n";
char lbl_1_data_1F3[] = "----------------M788_MINIGAMEDLLEND--------------------\n";
char lbl_1_data_24C[] = "/mic/ctx/mg_yes";
char lbl_1_data_25C[] = "/mic/ctx/m788_words";
char lbl_1_data_270[] = "Result %d\n";

/* Free camera state (developer tool). */
typedef struct M788FreeCam_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
    /* 0x24 */ f32 yaw;
    /* 0x28 */ f32 pitch;
    /* 0x2C */ f32 unk2C[2];
} M788FREECAM; /* size 0x34 */

/* Bss, declared in reverse so it is emitted in address order. */
M788WORK *lbl_1_bss_F8;
M788SPAWN lbl_1_bss_38[12];
M788FREECAM lbl_1_bss_4;
s16 lbl_1_bss_0;

void fn_1_A0(void)
{
    s32 i = 0;

    fn_1_144();
    fn_1_19B0();
    fn_1_2A7C();
    fn_1_2B30();
    fn_1_2BFC();
    fn_1_3C94();
    fn_1_2D0C();
    fn_1_474C();
    fn_1_66C4();
    fn_1_8A4C();
    for (i = 0; i < 2; i++) {
        fn_1_8A50(lbl_1_data_8C[i], i);
    }
    for (i = 0; i < 4; i++) {
        fn_1_8E48(i);
    }
    fn_1_9154();
    fn_1_92C0();
}

void fn_1_144(void)
{
    if (_CheckFlag(0x30007)) {
        lbl_1_bss_F8->flag0_2 = 1;
    } else if (_CheckFlag(0x30006)) {
        lbl_1_bss_F8->flag0_3 = 1;
    }
}

void ObjectSetup(void)
{
    lbl_1_bss_F8 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788WORK), HU_MEMNUM_OVL);
    memset(lbl_1_bss_F8, 0, sizeof(M788WORK));
    lbl_1_bss_F8->stageFunc = fn_1_560;
    lbl_1_bss_F8->objman = omInitObjMan(256, 0x2000);
    omGameSysInit(lbl_1_bss_F8->objman);
    MgSeqCreate(&lbl_1_data_0);
}

void fn_1_268(s16 mode, s16 frame)
{
    s32 i;

    OSReport(lbl_1_data_1B8);
    fn_1_9388();
    i = 0;
    if (_CheckFlag(0x30007)) {
        lbl_1_bss_F8->flag0_2 = 1;
    } else if (_CheckFlag(0x30006)) {
        lbl_1_bss_F8->flag0_3 = 1;
    }
    fn_1_19B0();
    fn_1_2A7C();
    fn_1_2B30();
    fn_1_2BFC();
    fn_1_3C94();
    fn_1_2D0C();
    fn_1_474C();
    fn_1_66C4();
    fn_1_8A4C();
    for (i = 0; i < 2; i++) {
        fn_1_8A50(lbl_1_data_8C[i], i);
    }
    for (i = 0; i < 4; i++) {
        fn_1_8E48(i);
    }
    fn_1_9154();
    fn_1_92C0();
    MgSeqModeNext();
}

void fn_1_384(s16 mode, s16 frame)
{
    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    if (WipeCheckEnd() == 0) {
        if (lbl_1_bss_F8->timer <= 60.0f) {
            fn_1_4C14(lbl_1_bss_F8->timer);
            fn_1_4EE8(lbl_1_bss_F8->timer);
            lbl_1_bss_F8->cam.frame = 0.0f;
        } else if (lbl_1_bss_F8->timer > 60.0f && lbl_1_bss_F8->timer <= 120.0f) {
            fn_1_1DC0(60.0f, 0, 1);
        }
        if (lbl_1_bss_F8->timer > 120.0f) {
            MgSeqModeNext();
        }
        lbl_1_bss_F8->timer += 1.0f;
    }
}

void fn_1_4FC(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_bss_F8->timer = 0.0f;
        lbl_1_bss_F8->bgm = HuAudBGMPlay(0x39);
    }
}

/* Intro/ready stage. */
void fn_1_560(void)
{
    s32 i = 0;

    switch (lbl_1_bss_F8->stage) {
        case 0:
            if (lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->iscom == 0) {
                HuMCSessionSet(lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->padNo);
            }
            lbl_1_bss_F8->mic->poll = fn_1_9650;
            lbl_1_bss_F8->stage++;
            break;
        case 1:
            fn_1_3E30(lbl_1_bss_F8->timer / 60.0f);
            lbl_1_bss_F8->timer += 1.0f;
            if (lbl_1_bss_F8->timer == 1.0f) {
                HuAudFXPlay(0x7CD);
            }
            if (lbl_1_bss_F8->timer == 60.0f) {
                lbl_1_bss_F8->stage++;
                lbl_1_bss_F8->timer = 0.0f;
            }
            break;
        case 2:
            HuMCListenerKill();
            if (lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->iscom == 0) {
                HuMCListenerCreate(lbl_1_bss_F8->mic->ctxA, fn_1_9474, lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->padNo);
                HuMCSelWinCreate(-10001.0f, -10003.0f);
                HuMCSelWinItemSet(0x2D0029, 1, lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->padNo);
                HuWinDispOn(lbl_1_bss_F8->winId);
                HuWinMesSet(lbl_1_bss_F8->winId, 0x2B0000);
                HuWinInsertMesSet(lbl_1_bss_F8->winId, lbl_1_data_38[lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->charNo], 0);
            }
            fn_1_9334();
            for (i = 0; i < 4; i++) {
                MgScoreBoxDispSet(lbl_1_bss_F8->player[i]->scoreBox, 1);
                MgScoreDispOn(lbl_1_bss_F8->player[i]->scoreObj);
            }
            lbl_1_bss_F8->stage++;
            break;
        case 3:
            if (lbl_1_bss_F8->mic->result == 1) {
                lbl_1_bss_F8->mic->result = 0;
                HuWinDispOff(lbl_1_bss_F8->winId);
                HuMCListenerKill();
                if (lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->iscom == 0) {
                    HuMCListenerCreate(lbl_1_bss_F8->mic->ctxB, fn_1_952C, lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->padNo);
                    HuMCSelWinCreate(-10001.0f, -10003.0f);
                    HuMCSelWinItemSet(0x2D0020, 9, lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->padNo);
                }
                fn_1_9334();
                lbl_1_bss_F8->stageFunc = fn_1_B98;
                lbl_1_bss_F8->mic->unk0 = 0;
                lbl_1_bss_F8->mic->unk8 = 0.0f;
                lbl_1_bss_F8->stage = 0;
            }
            if (lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->iscom != 0) {
                fn_1_5644();
            }
            MgTimerParamSet(lbl_1_bss_F8->timerObj, 1200, 0, 0);
            break;
    }
}

void fn_1_B1C(s16 mode, s16 frame)
{
    void (*func)(void);
    s32 unused = 0;

    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    if (lbl_1_bss_F8->stageFunc) {
        func = lbl_1_bss_F8->stageFunc;
        func();
    } else {
        MgSeqModeNext();
    }
}

void fn_1_B98(void)
{
    lbl_1_bss_F8->timer += 1.0f;
    fn_1_5644();
    fn_1_9410();
    fn_1_2F1C(lbl_1_bss_F8->timer);
    fn_1_8108(lbl_1_bss_F8->timer);
    fn_1_42DC();
    fn_1_8BDC();
    fn_1_91E8();
    if (MgTimerDoneCheck(lbl_1_bss_F8->timerObj)) {
        lbl_1_bss_F8->mic->poll = NULL;
        HuMCListenerKill();
        if (fn_1_8578() == 0 && fn_1_3C0C() == 0) {
            lbl_1_bss_F8->stageFunc = fn_1_C94;
        }
    }
}

/* Turn-end stage: hand over to the next player, or finish (stageFunc = NULL makes the main mode end). */
void fn_1_C94(void)
{
    s32 i = 0;

    switch (lbl_1_bss_F8->stage) {
        case 0:
            MgTimerRecordDispOff(lbl_1_bss_F8->timerObj);
            lbl_1_bss_F8->stage++;
            lbl_1_bss_F8->timer = 0.0f;
            break;
        case 1:
            lbl_1_bss_F8->cam.frame = 0.0f;
            if (lbl_1_bss_F8->curPlayer + 1 < 4) {
                lbl_1_bss_F8->stage++;
                for (i = 0; i < 4; i++) {
                    if (lbl_1_bss_F8->player[i] != 0) {
                        lbl_1_bss_F8->player[i]->state = 0;
                        lbl_1_bss_F8->player[i]->unk3 = 0;
                        lbl_1_bss_F8->player[i]->unk20 = 0.0f;
                    }
                }
                for (i = lbl_1_bss_F8->curPlayer + 1; i < 4; i++) {
                    if (lbl_1_bss_F8->player[i] != NULL) {
                        lbl_1_bss_F8->curPlayer = i;
                        break;
                    }
                }
            } else {
                lbl_1_bss_F8->stage = 5;
            }
            break;
        case 2:
            fn_1_3E30(1.0f - lbl_1_bss_F8->timer / 60.0f);
            lbl_1_bss_F8->timer += 1.0f;
            if (lbl_1_bss_F8->timer == 1.0f) {
                HuAudFXPlay(0x7CE);
            }
            if (lbl_1_bss_F8->timer == 60.0f) {
                lbl_1_bss_F8->stage++;
                lbl_1_bss_F8->timer = 0.0f;
            }
            break;
        case 3:
            fn_1_1DC0(60.0f, 1, 0);
            fn_1_522C(lbl_1_bss_F8->timer);
            if (lbl_1_bss_F8->timer > 30.0f && lbl_1_bss_F8->timer <= 100.0f) {
                fn_1_4C14(lbl_1_bss_F8->timer);
                fn_1_4EE8(lbl_1_bss_F8->timer);
            } else if (lbl_1_bss_F8->timer > 100.0f) {
                fn_1_3E90();
                fn_1_4000();
                fn_1_6AD4();
                fn_1_6D08();
                fn_1_785C();
                fn_1_7C78();
                lbl_1_bss_F8->cam.frame = 0.0f;
                lbl_1_bss_F8->stage++;
            }
            lbl_1_bss_F8->timer += 1.0f;
            break;
        case 4:
            if (fn_1_1DC0(60.0f, 0, 1)) {
                lbl_1_bss_F8->stage = 0;
                lbl_1_bss_F8->cam.frame = 0.0f;
                lbl_1_bss_F8->timer = 0.0f;
                lbl_1_bss_F8->stageFunc = fn_1_560;
            }
            break;
        case 5:
            lbl_1_bss_F8->stageFunc = NULL;
            lbl_1_bss_F8->stage = 0;
            lbl_1_bss_F8->cam.frame = 0.0f;
            lbl_1_bss_F8->timer = 0.0f;
            break;
    }
}

void fn_1_11E8(s16 mode, s16 frame)
{
    if (frame == 0) {
        HuMCListenerKill();
        HuAudSStreamFadeOut(lbl_1_bss_F8->bgm, 1000);
        lbl_1_bss_F8->bgm = 0;
    }
}

#pragma dont_inline reset

void fn_1_1244(s16 mode, s16 frame)
{
    M788PLAYER *p;
    s32 i = 0;
    s32 j = 0;
    s32 n = 0;
    s16 win[4] = { -1, -1, -1, -1 };
    f32 score[4] = { -1.0f, -1.0f, -1.0f, -1.0f };
    s32 padNo;
    f32 best = -1.0f;
    f32 cur = 0.0f;

    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    switch (lbl_1_bss_F8->stage) {
        case 0:
            for (i = 0; i < 4; i++) {
                p = lbl_1_bss_F8->player[i];
                if (p != NULL) {
                    p->pos.x = 200.0f * p->no - 300.0f;
                    p->pos.y = 100.0f;
                    p->pos.z = -800.0f;
                    p->rot.x = 0.0f;
                    p->rot.y = 0.0f;
                    p->rot.z = 0.0f;
                    Hu3DModelPosSet(p->mdl, p->pos.x, p->pos.y, p->pos.z);
                    Hu3DModelRotSet(p->mdl, p->rot.x, p->rot.y, p->rot.z);
                }
            }
            lbl_1_bss_F8->stage++;
            break;
        case 1:
            if (fn_1_1DC0(60.0f, 1, 2)) {
                lbl_1_bss_F8->stage++;
            }
            break;
        case 2:
            for (i = 0; i < 4; i++) {
                p = lbl_1_bss_F8->player[i];
                if (p != 0) {
                    cur = p->score;
                    if (best < cur) {
                        best = p->score;
                    }
                }
            }
            for (i = 0; i < 4; i++) {
                p = lbl_1_bss_F8->player[i];
                if (p != 0) {
                    if (best == p->score) {
                        p->win = 1;
                        win[n] = p->charNo;
                        score[n] = p->score;
                        n++;
                    }
                }
            }
            if (score[0] == score[1] == score[2] == score[3]) {
                MgSeqDrawSet();
                for (i = 0; i < 4; i++) {
                    lbl_1_bss_F8->player[i]->win = 0;
                }
            } else {
                MgSeqWinSet(win[0], win[1], win[2], win[3]);
                for (i = 0; i < 4; i++) {
                    for (j = 0; j < 4; j++) {
                        p = lbl_1_bss_F8->player[j];
                        if (p->charNo == win[i]) {
                            padNo = p->no;
                            if (!_CheckFlag(0x10010)) {
                                GwPlayer[padNo].mgCoinBonus = 10;
                            }
                        }
                    }
                }
            }
            lbl_1_bss_F8->stage++;
            break;
        case 3:
            lbl_1_bss_F8->stage = 0;
            lbl_1_bss_0 = 0;
            MgSeqModeNext();
            break;
    }
}

#pragma dont_inline on

void fn_1_1780(s16 mode, s16 frame)
{
    s32 i;
    M788PLAYER *p;

    if (frame == 0) {
        for (i = 0; i < 4; i++) {
            p = lbl_1_bss_F8->player[i];
            if (p) {
                if (p->win) {
                    CharMotionShiftSet(p->charNo, p->motion[2], 0.0f, 0.0f, p->motTbl[2].attr);
                } else {
                    CharMotionShiftSet(p->charNo, p->motion[3], 0.0f, 0.0f, p->motTbl[3].attr);
                }
            }
        }
        return;
    }
}

void fn_1_1860(s16 mode, s16 frame)
{
}

void fn_1_1864(s16 mode, s16 frame)
{
    s32 i = 0;

    OSReport(lbl_1_data_1F3);
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    for (i = 0; i < 18; i++) {
        fn_1_B584(lbl_1_bss_F8->obj[i]);
        if (lbl_1_bss_F8->obj[i]) {
            HuMemDirectFree(lbl_1_bss_F8->obj[i]);
            lbl_1_bss_F8->obj[i] = NULL;
        }
    }
    fn_1_9758();
    if (lbl_1_bss_F8->mic) {
        HuMemDirectFree(lbl_1_bss_F8->mic);
        lbl_1_bss_F8->mic = NULL;
    }
    if (lbl_1_bss_F8) {
        HuMemDirectFree(lbl_1_bss_F8);
        lbl_1_bss_F8 = NULL;
    }
    omOvlReturnEx(1, 1);
}

void fn_1_1A48(M788CAM *cam);

void fn_1_19B0(void)
{
    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    fn_1_1A48(&lbl_1_data_E8[0]);
}

#pragma dont_inline reset
void fn_1_1A48(M788CAM *cam)
{
    lbl_1_bss_F8->cam = *cam;
    Hu3DCameraPerspectiveSet(1, cam->fov, 60.0f, 25000.0f, 1.2f);
    Hu3DCameraPosSet(1, cam->pos.x, cam->pos.y, cam->pos.z, cam->up.x, cam->up.y, cam->up.z, cam->target.x,
        cam->target.y, cam->target.z);
}

void fn_1_1B44(M788CAM *out, s32 from, s32 to, f32 n)
{
    M788CAM d;

    d.pos.x = (lbl_1_data_E8[to].pos.x - lbl_1_data_E8[from].pos.x) / n;
    d.pos.y = (lbl_1_data_E8[to].pos.y - lbl_1_data_E8[from].pos.y) / n;
    d.pos.z = (lbl_1_data_E8[to].pos.z - lbl_1_data_E8[from].pos.z) / n;
    d.up.x = (lbl_1_data_E8[to].up.x - lbl_1_data_E8[from].up.x) / n;
    d.up.y = (lbl_1_data_E8[to].up.y - lbl_1_data_E8[from].up.y) / n;
    d.up.z = (lbl_1_data_E8[to].up.z - lbl_1_data_E8[from].up.z) / n;
    d.target.x = (lbl_1_data_E8[to].target.x - lbl_1_data_E8[from].target.x) / n;
    d.target.y = (lbl_1_data_E8[to].target.y - lbl_1_data_E8[from].target.y) / n;
    d.target.z = (lbl_1_data_E8[to].target.z - lbl_1_data_E8[from].target.z) / n;
    d.fov = (lbl_1_data_E8[to].fov - lbl_1_data_E8[from].fov) / n;
    *out = d;
}

#define M788_EASE(field, f, t) \
    (lbl_1_data_E8[f].field + (lbl_1_data_E8[t].field - lbl_1_data_E8[f].field) * sin(3.141592653589793 * ang / 180.0))

/* Blend the camera from keyframe `from` to keyframe `to` over `n` frames. Returns 1 when finished. */
s32 fn_1_1DC0(f32 n, s32 from, u32 to)
{
    M788CAM step;
    M788CAM d;
    f32 ang;

    if (lbl_1_bss_F8->cam.frame < n) {
        d.pos.x = (lbl_1_data_E8[to].pos.x - lbl_1_data_E8[from].pos.x) / n;
        d.pos.y = (lbl_1_data_E8[to].pos.y - lbl_1_data_E8[from].pos.y) / n;
        d.pos.z = (lbl_1_data_E8[to].pos.z - lbl_1_data_E8[from].pos.z) / n;
        d.up.x = (lbl_1_data_E8[to].up.x - lbl_1_data_E8[from].up.x) / n;
        d.up.y = (lbl_1_data_E8[to].up.y - lbl_1_data_E8[from].up.y) / n;
        d.up.z = (lbl_1_data_E8[to].up.z - lbl_1_data_E8[from].up.z) / n;
        d.target.x = (lbl_1_data_E8[to].target.x - lbl_1_data_E8[from].target.x) / n;
        d.target.y = (lbl_1_data_E8[to].target.y - lbl_1_data_E8[from].target.y) / n;
        d.target.z = (lbl_1_data_E8[to].target.z - lbl_1_data_E8[from].target.z) / n;
        d.fov = (lbl_1_data_E8[to].fov - lbl_1_data_E8[from].fov) / n;
        step = d;
        if (to == 1) {
            lbl_1_bss_F8->cam.pos.x += step.pos.x;
            lbl_1_bss_F8->cam.pos.y += step.pos.y;
            lbl_1_bss_F8->cam.pos.z += step.pos.z;
            lbl_1_bss_F8->cam.target.x += step.target.x;
            lbl_1_bss_F8->cam.target.y += step.target.y;
            lbl_1_bss_F8->cam.target.z += step.target.z;
            lbl_1_bss_F8->cam.up.x += step.up.x;
            lbl_1_bss_F8->cam.up.y += step.up.y;
            lbl_1_bss_F8->cam.up.z += step.up.z;
            lbl_1_bss_F8->cam.fov += step.fov;
        } else {
            ang = 90.0f / n * lbl_1_bss_F8->cam.frame;
            if (ang >= 90.0f) {
                ang = 90.0f;
            }
            lbl_1_bss_F8->cam.pos.x = M788_EASE(pos.x, from, to);
            lbl_1_bss_F8->cam.pos.y = M788_EASE(pos.y, from, to);
            lbl_1_bss_F8->cam.pos.z = M788_EASE(pos.z, from, to);
            lbl_1_bss_F8->cam.target.x = M788_EASE(target.x, from, to);
            lbl_1_bss_F8->cam.target.y = M788_EASE(target.y, from, to);
            lbl_1_bss_F8->cam.target.z = M788_EASE(target.z, from, to);
            lbl_1_bss_F8->cam.up.x = M788_EASE(up.x, from, to);
            lbl_1_bss_F8->cam.up.y = M788_EASE(up.y, from, to);
            lbl_1_bss_F8->cam.up.z = M788_EASE(up.z, from, to);
            lbl_1_bss_F8->cam.fov = M788_EASE(fov, from, to);
        }
        fn_1_1A48(&lbl_1_bss_F8->cam);
        lbl_1_bss_F8->cam.frame += 1.0f;
        return 0;
    }
    lbl_1_bss_F8->cam.pos.x = lbl_1_data_E8[to].pos.x;
    lbl_1_bss_F8->cam.pos.y = lbl_1_data_E8[to].pos.y;
    lbl_1_bss_F8->cam.pos.z = lbl_1_data_E8[to].pos.z;
    lbl_1_bss_F8->cam.target.x = lbl_1_data_E8[to].target.x;
    lbl_1_bss_F8->cam.target.y = lbl_1_data_E8[to].target.y;
    lbl_1_bss_F8->cam.target.z = lbl_1_data_E8[to].target.z;
    lbl_1_bss_F8->cam.up.x = lbl_1_data_E8[to].up.x;
    lbl_1_bss_F8->cam.up.y = lbl_1_data_E8[to].up.y;
    lbl_1_bss_F8->cam.up.z = lbl_1_data_E8[to].up.z;
    lbl_1_bss_F8->cam.fov = lbl_1_data_E8[to].fov;
    fn_1_1A48(&lbl_1_bss_F8->cam);
    return 1;
}
#pragma dont_inline on

void fn_1_2A7C(void)
{
    HU3D_LIGHTID light;
    Vec pos = { -2000.0f, 10000.0f, -400.0f };
    Vec dir = { -0.4f, -0.8f, -0.8f };
    GXColor color = { 0xC0, 0xC0, 0xC0, 0 };

    light = Hu3DGLightCreateV(&pos, &dir, &color);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
}

void fn_1_2B30(void)
{
    volatile s32 pad = 0;
    Vec target = { -500.0f, 5000.0f, 500.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec pos = { -500.0f, 0.0f, -100.0f };

    Hu3DShadowCreate(30.0f, 20.0f, 10000.0f);
    Hu3DShadowTPLvlSet(1.0f);
    Hu3DShadowPosSet(&target, &up, &pos);
}

void fn_1_2BFC(void)
{
    s32 i = 0;

    lbl_1_bss_F8->mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA60000, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(lbl_1_bss_F8->mdl[0], 0x40000001);
    Hu3DModelShadowMapSet(lbl_1_bss_F8->mdl[0]);
    for (i = 0; i < 10; i++) {
        if (lbl_1_bss_F8->mdl[i] != 0) {
            Hu3DModelCameraSet(lbl_1_bss_F8->mdl[i], 1);
            Hu3DModelLayerSet(lbl_1_bss_F8->mdl[i], 0);
            Hu3DModelAttrSet(lbl_1_bss_F8->mdl[i], 0x4000);
        }
    }
}

void fn_1_2D0C(void)
{
    M788FX *fx;
    s32 i = 0;

    for (i = 0; i < 5; i++) {
        fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788FX), HU_MEMNUM_OVL);
        lbl_1_bss_F8->fx[i] = fx;
        memset(fx, 0, sizeof(M788FX));
        fx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA60002, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DModelCameraSet(fx->mdl, 1);
        Hu3DModelLayerSet(fx->mdl, 0);
        Hu3DModelAttrSet(fx->mdl, 0x4000);
        fx->unk0_6 = 1;
        fx->unk0_5 = 0;
        fx->func = fn_1_3084;
        fx->unk10 = 25.0f;
        fx->unk4 = 0.0f;
        fx->unk8 = 0.0f;
        fx->unk18 = 0.0f;
        fx->unk1C = 0.0f;
        fx->unk20 = 0.0f;
        fx->pos.x = 0.0f;
        fx->pos.y = 1000.0f;
        fx->pos.z = -1000.0f;
        fx->target.x = 0.0f;
        fx->target.y = 0.0f;
        fx->target.z = 0.0f;
        fx->rot.x = 0.0f;
        fx->rot.y = 0.0f;
        fx->rot.z = 0.0f;
        Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
        Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
        Hu3DModelAttrSet(fx->mdl, 1);
    }
}

void fn_1_2F1C(s16 mode)
{
    s32 i = 0;
    M788FX *fx;
    M788FXFUNC func;

    for (i = 0; i < 5; i++) {
        fx = lbl_1_bss_F8->fx[i];
        if (fx->func) {
            func = fx->func;
            func(fx, mode);
        }
    }
}

void fn_1_2FA8(u16 slot)
{
    M788FX *fx;
    M788CARD *card;
    s32 i = 0;

    card = &lbl_1_bss_F8->card[slot - 1];
    for (i = 0; i < 5; i++) {
        fx = lbl_1_bss_F8->fx[i];
        if (!fx->unk0_5 && !lbl_1_bss_F8->flag0_4) {
            fx->unk0_7 = 1;
            fx->target.x = card->pos.x;
            fx->target.y = card->pos.y;
            fx->target.z = card->pos.z;
            break;
        }
    }
}

#pragma dont_inline reset
/* Effect sphere update: launch toward the target card, arc over 12 frames, then land and reset. */
void fn_1_3084(M788FX *fx, s16 frame)
{
    Vec v;

    if (fx->unk0_7) {
        lbl_1_bss_F8->flag0_4 = 1;
        fx->unk0_7 = 0;
        fx->unk0_4 = 1;
        fx->unk0_6 = 0;
        fx->unk0_5 = 1;
        fx->unk4 = frame;
        fx->unk8 = frame;
        fx->unk18 = sqrt((fx->target.x - fx->pos.x) * (fx->target.x - fx->pos.x)) / 10.0;
        fx->unk1C = sqrt((fx->target.y - fx->pos.y) * (fx->target.y - fx->pos.y)) / 10.0;
        fx->unk20 = sqrt((fx->target.z - fx->pos.z) * (fx->target.z - fx->pos.z)) / 10.0;
        fx->rot.x = (fx->target.x > 0.0f) ? 1.0f : -1.0f;
        fx->rot.y = 1.0f;
        fx->rot.z = -1.0f;
        if (fx->target.x > 100.0f) {
            fx->ampX = 200.0f;
        } else if (fx->target.x < 100.0f && fx->target.x > -100.0f) {
            fx->ampX = 0.0f;
        } else if (fx->target.x < -100.0f) {
            fx->ampX = -200.0f;
        }
        if (fx->target.y > 1700.0f) {
            fx->ampY = 400.0f;
        } else if (fx->target.y > 1450.0f && fx->target.y < 1700.0f) {
            fx->ampY = 300.0f;
        } else if (fx->target.y < 1400.0f) {
            fx->ampY = 200.0f;
        }
        Hu3DModelAttrReset(fx->mdl, 1);
        HuAudFXPlay(0x7CF);
    }
    if (fx->unk0_5) {
        if ((f32)frame - fx->unk4 < 12.0f) {
            fx->unkC += 18.0f;
            fx->pos.x += fx->unk18 * fx->rot.x;
            fx->pos.y += fx->unk1C * fx->rot.y;
            fx->pos.z += fx->unk20 * fx->rot.z;
            fx->cur.x = v.x = fx->pos.x + fx->ampX * sin(3.141592653589793 * fx->unkC / 180.0);
            fx->cur.y = v.y = fx->pos.y + fx->ampY * sin(3.141592653589793 * fx->unkC / 180.0);
            fx->cur.z = v.z = fx->pos.z;
        }
        if (fx->unk0_6 || (f32)frame - fx->unk4 >= 10.0f) {
            lbl_1_bss_F8->efxA[0]->pos.x = fx->target.x;
            lbl_1_bss_F8->efxA[0]->pos.y = fx->target.y;
            lbl_1_bss_F8->efxA[0]->pos.z = 150.0f + fx->target.z;
            if (!fx->unk0_6) {
                lbl_1_bss_F8->efxA[0]->func = fn_1_8C70;
            }
            Hu3DModelAttrSet(fx->mdl, 1);
            fx->unk0_5 = 0;
            fx->unk0_6 = 0;
            fx->pos.x = 0.0f;
            fx->pos.y = 1000.0f;
            fx->pos.z = -1000.0f;
            fx->ampX = fx->ampY = fx->unk50 = 0.0f;
            fx->target.x = fx->target.y = fx->target.z = 0.0f;
            fx->unk18 = fx->unk1C = fx->unk20 = 0.0f;
            fx->rot.x = fx->rot.y = fx->rot.z = 0.0f;
            fx->unkC = 0.0f;
            fx->unk4 = 0.0f;
        }
    }
    if ((f32)frame - fx->unk8 >= 20.0f || (f32)frame - fx->unk8 < 0.0f) {
        if (lbl_1_bss_F8->flag0_4 && fx->unk0_4) {
            lbl_1_bss_F8->flag0_4 = 0;
            fx->unk0_4 = 0;
            fx->unk8 = 0.0f;
        }
    }
    Hu3DModelPosSet(fx->mdl, v.x, v.y, v.z);
    Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
}

#pragma dont_inline on

s32 fn_1_3C0C(void)
{
    s32 i = 0;
    M788FX *fx;

    for (i = 0; i < 5; i++) {
        fx = lbl_1_bss_F8->fx[i];
        if (fx->unk0_7 || fx->unk0_5) {
            return 1;
        }
    }
    return 0;
}

void fn_1_3C94(void)
{
    s32 i = 0;

    for (i = 0; i < 9; i++) {
        lbl_1_bss_F8->card[i].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_68[i], HU_MEMNUM_OVL, HEAP_DATA));
        lbl_1_bss_F8->card[i].slot = i;
        Hu3DModelCameraSet(lbl_1_bss_F8->card[i].mdl, 1);
        Hu3DModelLayerSet(lbl_1_bss_F8->card[i].mdl, 0);
        Hu3DModelPosSet(lbl_1_bss_F8->card[i].mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(lbl_1_bss_F8->card[i].mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrSet(lbl_1_bss_F8->card[i].mdl, 0x4000);
        Hu3DModelTPLvlSet(lbl_1_bss_F8->card[i].mdl, 0.0f);
    }
    fn_1_3E90();
}

void fn_1_3E30(f32 level)
{
    s32 i = 0;

    for (i = 0; i < 9; i++) {
        Hu3DModelTPLvlSet(lbl_1_bss_F8->card[i].mdl, level);
    }
}

/* Shuffle the cards over the 3x3 grid. */
void fn_1_3E90(void)
{
    s32 i = 0;
    s32 j = 0;
    s32 unused = 0;
    s32 sorted[9];
    s32 order[9];

    for (i = 0; i < 9; i++) {
        sorted[i] = (u8)frand();
        order[i] = lbl_1_bss_F8->card[i].slot = sorted[i];
        for (j = 0; j < i; j++) {
            if (lbl_1_bss_F8->card[i].slot == lbl_1_bss_F8->card[j].slot) {
                i--;
                break;
            }
        }
    }
    fn_1_B660(sorted, 0, 8);
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 9; j++) {
            if (lbl_1_bss_F8->card[i].slot == sorted[j]) {
                lbl_1_bss_F8->card[i].slot = -j;
                break;
            }
        }
    }
    fn_1_4000();
}

void fn_1_4000(void)
{
    s32 i = 0;
    s32 n;

    for (i = 0; i < 9; i++) {
        if (lbl_1_bss_F8->card[i].slot < 0) {
            lbl_1_bss_F8->card[i].slot *= -1;
        }
        n = lbl_1_bss_F8->card[i].slot;
        lbl_1_bss_F8->card[i].pos.x = -300.0f + 300.0f * (n % 3);
        lbl_1_bss_F8->card[i].pos.y = 1740.0f + -270.0f * (n / 3);
        lbl_1_bss_F8->card[i].pos.z = -2200.0f;
        lbl_1_bss_F8->card[i].rot.x = 0.0f;
        lbl_1_bss_F8->card[i].rot.y = 0.0f;
        lbl_1_bss_F8->card[i].rot.z = 0.0f;
        Hu3DModelPosSet(lbl_1_bss_F8->card[i].mdl, lbl_1_bss_F8->card[i].pos.x, lbl_1_bss_F8->card[i].pos.y,
            lbl_1_bss_F8->card[i].pos.z);
        Hu3DModelRotSet(lbl_1_bss_F8->card[i].mdl, lbl_1_bss_F8->card[i].rot.x, lbl_1_bss_F8->card[i].rot.y,
            lbl_1_bss_F8->card[i].rot.z);
    }
}

#pragma dont_inline reset
/* Collide the falling objects against the effect spheres. */
void fn_1_42DC(void)
{
    M788OBJ *obj;
    M788FX *fx;
    f32 dxz;
    f32 dxy;
    f32 d[3];
    s32 i;
    s32 j;

    for (i = 0; i < 18; i++) {
        obj = lbl_1_bss_F8->obj[i];
        if (obj->active != 0) {
            for (j = 0; j < 5; j++) {
                fx = lbl_1_bss_F8->fx[j];
                d[0] = (obj->pos.x - fx->pos.x) * (obj->pos.x - fx->pos.x);
                d[1] = (obj->pos.y - fx->pos.y) * (obj->pos.y - fx->pos.y);
                d[2] = (obj->pos.z - fx->pos.z) * (obj->pos.z - fx->pos.z);
                dxz = sqrt(d[2] + (d[0] + d[1]));
                dxy = sqrt(d[0] + d[1]);
                if (dxz <= fx->unk10 + obj->radius) {
                    obj->func = fn_1_8760;
                    fx->unk0_6 = 1;
                } else if (dxy <= fx->unk10 + obj->radius) {
                    if (fx->pos.z - obj->radius < obj->pos.z + obj->radius) {
                        obj->func = fn_1_8760;
                        fx->unk0_6 = 1;
                    }
                }
            }
        }
    }
}

void fn_1_474C(void)
{
    s32 i = 0;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_F8->player[i] = fn_1_47F8(i);
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_F8->player[i] != NULL) {
            lbl_1_bss_F8->curPlayer = i;
            break;
        }
    }
}

M788PLAYER *fn_1_47F8(s16 no)
{
    M788PLAYER *p;
    s32 i = 0;

    p = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788PLAYER), HU_MEMNUM_OVL);
    memset(p, 0, sizeof(M788PLAYER));
    p->no = no;
    p->charNo = GwPlayerConf[no].charNo;
    p->mdl = CharModelCreate(p->charNo, 4);
    p->vel.x = 0.0f;
    p->vel.y = 0.0f;
    p->vel.z = 0.0f;
    p->pos.x = 150.0f + 150.0f * p->no;
    p->pos.y = 100.0f;
    p->pos.z = -850.0f;
    p->grp = GwPlayerConf[no].grp;
    p->iscom = GwPlayerConf[no].iscom;
    p->dif = GwPlayerConf[no].dif;
    p->padNo = GwPlayerConf[no].padNo;
    Hu3DModelLayerSet(p->mdl, 0);
    Hu3DModelShadowSet(p->mdl);
    Hu3DModelAttrSet(p->mdl, 0x4000);
    p->motTbl = lbl_1_data_98;
    for (i = 0; i < 4; i++) {
        p->motion[i] = CharMotionCreate(p->charNo, p->motTbl[i].id);
    }
    CharMotionShiftSet(p->charNo, p->motion[0], 0.0f, 0.0f, p->motTbl[0].attr);
    Hu3DModelPosSet(p->mdl, p->pos.x, p->pos.y, p->pos.z);
    p->scoreBox = MgScoreBoxCreateChar(90, 48, p->charNo);
    MgScoreBoxCharColorSet(p->scoreBox, no);
    MgScoreBoxDispSet(p->scoreBox, 0);
    MgScoreBoxTPLvlSet(p->scoreBox, 1.0f);
    p->scoreObj = MgScoreCreate(0xBA001A, -1, 1);
    MgScoreDigitNumSet(p->scoreObj, 2);
    MgScoreValueIntSet(p->scoreObj, 0);
    MgScoreTPLvlSet(p->scoreObj, 1.0f);
    MgScoreDispOff(p->scoreObj);
    MgScorePriSet(p->scoreObj, 10);
    p->func = fn_1_9260;
    switch (no) {
        case 0:
            MgScoreBoxPosSet(p->scoreBox, 65.0f, 61.0f);
            MgScorePosSet(p->scoreObj, 70.0f, 61.0f);
            break;
        case 1:
            MgScoreBoxPosSet(p->scoreBox, 190.0f, 61.0f);
            MgScorePosSet(p->scoreObj, 197.0f, 61.0f);
            break;
        case 2:
            MgScoreBoxPosSet(p->scoreBox, 390.0f, 61.0f);
            MgScorePosSet(p->scoreObj, 395.0f, 61.0f);
            break;
        case 3:
            MgScoreBoxPosSet(p->scoreBox, 512.0f, 61.0f);
            MgScorePosSet(p->scoreObj, 518.0f, 61.0f);
            break;
    }
    return p;
}

void fn_1_5644(void)
{
    s32 cur = lbl_1_bss_F8->curPlayer;
    M788PLAYER *p = lbl_1_bss_F8->player[cur];
    void (*hook)(M788PLAYER *);

    if (p->iscom != 0) {
        lbl_1_data_28[p->dif](p);
        if ((u32)p->unk50 != 0) {
            hook = (void (*)(M788PLAYER *))p->unk50;
            hook(p);
        }
    }
}

#pragma dont_inline on

/* Player walk-out animation, part 1 (turn start). */
void fn_1_4C14(s32 frame)
{
    M788PLAYER *p = lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer];

    switch (p->state) {
        case 0:
            CharMotionShiftSet(p->charNo, p->motion[1], 0.0f, 0.0f, p->motTbl[1].attr);
            p->state++;
            break;
        case 1:
            p->vel.x = -5.0f;
            if (p->rot.y > -90.0f) {
                p->rot.y -= 18.0f;
            } else if (p->rot.y < -90.0f) {
                p->rot.y += 18.0f;
            }
            if (p->pos.x > 0.0f) {
                p->pos.x += p->vel.x;
            }
            if (p->rot.y <= -90.0f && p->pos.x <= 0.0f) {
                p->state++;
            }
            break;
        case 2:
            p->vel.z = 10.0f;
            p->vel.y = 8.333333f;
            if (p->rot.y > -180.0f) {
                p->rot.y -= 18.0f;
            }
            if (p->pos.z > -1100.0f) {
                p->pos.z -= p->vel.z;
            }
            if (p->pos.y < 250.0f) {
                p->pos.y += p->vel.y;
            }
            if (p->rot.y <= -180.0f && p->pos.z <= -1100.0f) {
                CharMotionShiftSet(p->charNo, p->motion[0], 0.0f, 0.0f, p->motTbl[0].attr);
                p->state++;
            }
            break;
    }
    Hu3DModelPosSet(p->mdl, p->pos.x, p->pos.y, p->pos.z);
    Hu3DModelRotSet(p->mdl, p->rot.x, p->rot.y, p->rot.z);
}

/* Waiting players shuffle one slot toward the front when the turn changes. */
void fn_1_4EE8(s32 frame)
{
    M788PLAYER *p;
    s32 i = 0;

    for (i = lbl_1_bss_F8->curPlayer + 1; i < 4; i++) {
        if ((u32)lbl_1_bss_F8->player[i] != 0) {
            p = lbl_1_bss_F8->player[i];
            switch (p->state) {
                case 0:
                    CharMotionShiftSet(p->charNo, p->motion[1], 0.0f, 0.0f, p->motTbl[1].attr);
                    p->state++;
                    break;
                case 1:
                    p->vel.x = -5.0f;
                    if (p->rot.y < -90.0f) {
                        p->rot.y += 18.0f;
                    } else if (p->rot.y > -90.0f) {
                        p->rot.y -= 18.0f;
                    }
                    if (p->pos.x > 150.0f * (p->no + 1 - (lbl_1_bss_F8->curPlayer + 1))) {
                        p->pos.x += p->vel.x;
                    }
                    if (p->rot.y <= -90.0f && p->pos.x <= 150.0f * (p->no + 1 - (lbl_1_bss_F8->curPlayer + 1))) {
                        p->state++;
                    }
                    break;
                case 2:
                    if (p->rot.y > -180.0f) {
                        p->rot.y -= 18.0f;
                    }
                    if (p->rot.y <= -180.0f) {
                        p->rot.y = -180.0f;
                        p->state++;
                    }
                    break;
                case 3:
                    CharMotionShiftSet(p->charNo, p->motion[0], 0.0f, 0.0f, p->motTbl[0].attr);
                    p->state++;
                    break;
            }
            Hu3DModelPosSet(p->mdl, p->pos.x, p->pos.y, p->pos.z);
            Hu3DModelRotSet(p->mdl, p->rot.x, p->rot.y, p->rot.z);
        }
    }
}

/* The previous player walks back to the end of the line. */
void fn_1_522C(s32 frame)
{
    M788PLAYER *p;

    if ((u32)lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer - 1] != 0) {
        p = lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer - 1];
        switch (p->state) {
            case 0:
                CharMotionShiftSet(p->charNo, p->motion[1], 0.0f, 0.0f, p->motTbl[1].attr);
                p->state++;
                break;
            case 1:
                if (p->rot.y < 0.0f) {
                    p->rot.y += 18.0f;
                }
                if (p->rot.y >= 0.0f) {
                    p->state++;
                }
                break;
            case 2:
                p->vel.z = 15.0f;
                p->vel.y = -12.5f;
                if (p->pos.y > 100.0f) {
                    p->pos.y += p->vel.y;
                }
                if (p->pos.z < -850.0f) {
                    p->pos.z += p->vel.z;
                }
                if (p->pos.y <= 100.0f && p->pos.z >= -850.0f) {
                    p->state++;
                }
                break;
            case 3:
                p->vel.x = -1.0f * (150.0f * (4 - p->no)) / 30.0f;
                if (p->pos.x > -150.0f * (4 - p->no)) {
                    p->pos.x += p->vel.x;
                }
                if (p->rot.y > -90.0f) {
                    p->rot.y -= 18.0f;
                }
                if (p->pos.x <= -150.0f * (4 - p->no)) {
                    p->state++;
                }
                break;
            case 4:
                if (p->rot.y > -180.0f) {
                    p->rot.y -= 18.0f;
                }
                if (p->rot.y <= -180.0f) {
                    p->state++;
                }
                break;
            case 5:
                CharMotionShiftSet(p->charNo, p->motion[0], 0.0f, 0.0f, p->motTbl[0].attr);
                p->state++;
                break;
        }
        Hu3DModelPosSet(p->mdl, p->pos.x, p->pos.y, p->pos.z);
        Hu3DModelRotSet(p->mdl, p->rot.x, p->rot.y, p->rot.z);
    }
}

#define M788_COLS(o, base)                          \
    if (o->pos.x > -400.0f && o->pos.x < -200.0f) { \
        return base;                                \
    }                                               \
    if (o->pos.x > -100.0f && o->pos.x < 100.0f) {  \
        return base + 1;                            \
    }                                               \
    if (o->pos.x > 200.0f && o->pos.x < 300.0f) {   \
        return base + 2;                            \
    }

/* CPU player: choose which grid card (0..8) to say, from the falling objects in view. */
s32 fn_1_56F4(M788PLAYER *p)
{
    M788OBJ *obj;
    s32 i = 0;

    switch (p->dif) {
        case 0:
            if (p->score >= 5) {
                return frandmod(10);
            }
            break;
        case 1:
            if (p->score >= 10) {
                return frandmod(10);
            }
            break;
        case 2:
            if (p->score >= 14) {
                return frandmod(10);
            }
            break;
        case 3:
            if (p->score >= 18) {
                return frandmod(10);
            }
            break;
    }
    if (p->dif >= 2) {
        for (i = 0; i < 18; i++) {
            obj = lbl_1_bss_F8->obj[i];
            if (obj->unk8 != 0 && obj->kind != 0) {
                if (obj->pos.y >= 1700.0f) {
                    M788_COLS(obj, 0)
                }
                if (obj->pos.y >= 1400.0f && obj->pos.y <= 1500.0f) {
                    M788_COLS(obj, 3)
                }
                if (obj->pos.y >= 1100.0f && obj->pos.y <= 1280.0f) {
                    M788_COLS(obj, 6)
                }
            }
        }
    }
    for (i = 0; i < 18; i++) {
        obj = lbl_1_bss_F8->obj[i];
        if (obj->unk8 != 0) {
            if (obj->pos.y >= 1700.0f) {
                M788_COLS(obj, 0)
            }
            if (obj->pos.y >= 1400.0f && obj->pos.y <= 1500.0f) {
                M788_COLS(obj, 3)
            }
            if (obj->pos.y >= 1100.0f && obj->pos.y <= 1280.0f) {
                M788_COLS(obj, 6)
            }
        }
    }
}

/* CPU mic driver. mod/chance/reach differ per difficulty (fn_1_5D50, 5FAC, 6208, 6468). */
#define M788_AI(name, MOD, CHANCE, REACH)                                                                 \
    void name(M788PLAYER *p)                                                                              \
    {                                                                                                     \
        s32 i = 0;                                                                                        \
        s32 target;                                                                                       \
        M788MIC *mic = lbl_1_bss_F8->mic;                                                                 \
                                                                                                          \
        switch (p->unk3) {                                                                                \
            case 0:                                                                                       \
                if (p->unk20 >= 0.0f) {                                                                   \
                    mic->result = 1;                                                                      \
                    p->unk20 = 0.0f;                                                                      \
                    p->unk3++;                                                                            \
                }                                                                                         \
                break;                                                                                    \
            case 1:                                                                                       \
                target = fn_1_56F4(p);                                                                    \
                if ((s32)p->unk20 % MOD == 0 && frandmod(400) >= CHANCE && mic->unk0 == 0) {              \
                    mic->result = frandmod(8);                                                            \
                    mic->unk0 = 1;                                                                        \
                    return;                                                                               \
                } else {                                                                                  \
                    for (i = 0; i < 9; i++) {                                                             \
                        if (lbl_1_bss_F8->card[i].slot == target && p->unk20 >= REACH) {                  \
                            if (mic->unk0 == 0) {                                                         \
                                mic->result = i + 1;                                                      \
                            }                                                                             \
                            p->unk20 = 0.0f;                                                              \
                        }                                                                                 \
                    }                                                                                     \
                    if (MgTimerValueGet(lbl_1_bss_F8->timerObj) == 0) {                                   \
                        mic->result = 0;                                                                  \
                        p->unk20 = 0.0f;                                                                  \
                        p->unk3++;                                                                        \
                    }                                                                                     \
                }                                                                                         \
                break;                                                                                    \
        }                                                                                                 \
        p->unk20 += 1.0f;                                                                                 \
        if (mic->unk0 != 0) {                                                                             \
            mic->unk8 += 1.0f;                                                                            \
        }                                                                                                 \
        if (mic->unk8 >= 60.0f) {                                                                         \
            mic->unk8 = 0.0f;                                                                             \
            mic->unk0 = 0;                                                                                \
        }                                                                                                 \
    }

M788_AI(fn_1_5D50, 40, 200, 170.0f)
M788_AI(fn_1_5FAC, 80, 300, 90.0f)
M788_AI(fn_1_6208, 70, 325, 100.0f)
M788_AI(fn_1_6468, 65, 350, 70.0f)

void fn_1_66C4(void)
{
    s32 i = 0;
    s32 pad = 0; // MATCH HACK

    for (i = 0; i < 18; i++) {
        lbl_1_bss_F8->obj[i] = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788OBJ), HU_MEMNUM_OVL);
        memset(lbl_1_bss_F8->obj[i], 0, sizeof(M788OBJ));
    }
    fn_1_67BC();
    for (i = 0; i < 18; i++) {
        fn_1_6928(lbl_1_bss_F8->obj[i]);
        fn_1_6BC8(1, lbl_1_bss_F8->obj[i]);
    }
    fn_1_6AD4();
    fn_1_6C68();
    fn_1_6D08();
    fn_1_785C();
    fn_1_7C78();
}

/* Pick which 3 of the 18 objects are the special kind. */
void fn_1_67BC(void)
{
    s32 sorted[18];
    s32 key[18];
    s32 i = 0;
    s32 j = 0;

    for (i = 0; i < 18; i++) {
        sorted[i] = key[i] = (u8)frand();
        for (j = 0; j < i; j++) {
            if (key[i] == key[j]) {
                i--;
                break;
            }
        }
    }
    fn_1_B660(sorted, 0, 17);
    for (i = 0; i < 18; i++) {
        for (j = 0; j < 18; j++) {
            if (key[i] == sorted[j]) {
                key[i] = -j;
                break;
            }
        }
    }
    for (i = 0; i < 18; i++) {
        s32 special;

        if (key[i] > -3) {
            special = 1;
        } else {
            special = 0;
        }
        lbl_1_bss_F8->obj[i]->kind = special;
    }
}

void fn_1_6928(M788OBJ *obj)
{
    s32 a = 0;
    s32 b = 0;
    s16 mdlB;
    s16 mdlA;
    s32 i;

    if (a == 0 && obj->kind != 0) {
        mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0xA60010, HU_MEMNUM_OVL, HEAP_DATA));
        obj->mdl = mdlA;
    } else if (b == 0 && obj->kind == 0) {
        mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0xA6000C, HU_MEMNUM_OVL, HEAP_DATA));
        obj->mdl = mdlB;
    }
    if (a < 3 && obj->kind != 0) {
        if (obj->mdl == 0) {
            obj->mdl = Hu3DModelLink(mdlA);
        }
        obj->kind = 1;
        obj->unkC = 3;
        obj->motTbl = lbl_1_data_D0;
        a++;
    } else if (b < 15 && obj->kind == 0) {
        if (obj->mdl == 0) {
            obj->mdl = Hu3DModelLink(mdlB);
        }
        obj->kind = 0;
        obj->unkC = 1;
        obj->motTbl = lbl_1_data_B8;
        b++;
    }
    Hu3DModelLayerSet(obj->mdl, 0);
    Hu3DModelAttrSet(obj->mdl, 0x4000);
    for (i = 0; i < 3; i++) {
        obj->motion[i] = Hu3DJointMotion(obj->mdl, HuDataSelHeapReadNum(obj->motTbl[i].id, HU_MEMNUM_OVL, HEAP_DATA));
    }
}

void fn_1_6AD4(void)
{
    M788OBJ *obj;
    s32 i = 0;

    for (i = 0; i < 18; i++) {
        obj = lbl_1_bss_F8->obj[i];
        if (obj != 0) {
            obj->flags = 0;
            obj->active = 1;
            obj->unk8 = 0;
            obj->unk4 = 0;
            obj->unk6 = 0;
            obj->unk7 = 0;
            obj->unk34 = 0.0f;
            obj->unk3C = 4.0f;
            obj->radius = 50.0f;
            obj->func = (void (*)(M788OBJ *, s16))fn_1_819C;
            obj->unk38 = 1.0f;
            Hu3DModelTPLvlSet(obj->mdl, 1.0f);
        }
    }
}

void fn_1_6BC8(u8 idx, M788OBJ *obj)
{
    Hu3DModelAttrReset(obj->mdl, 0x40000001);
    Hu3DMotionSet(obj->mdl, obj->motion[idx]);
    Hu3DModelAttrSet(obj->mdl, obj->motTbl[idx].attr);
    Hu3DMotionTimeSet(obj->mdl, 0.0f);
    Hu3DMotionSpeedSet(obj->mdl, 1.0f);
}

void fn_1_6C68(void)
{
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;

    lbl_1_bss_F8->flag0_7 = frand() & 1;
    lbl_1_bss_F8->flag0_6 = frand() & 1;
    lbl_1_bss_F8->flag0_5 = frand() & 1;
}

/* Build the 12 spawn slots for the round: lane patterns, groups and a unique spawn order. */
void fn_1_6D08(void)
{
    s32 order[12];
    s32 i = 0;
    s32 j = 0;
    s32 dup = 1;
    s32 n0 = 0;
    s32 n1 = 0;
    s32 n2 = 0;
    s32 n3 = 0;
    s32 g0 = 0;
    s32 g1 = 0;
    s32 g2 = 0;
    s32 roll;

    memset(lbl_1_bss_38, 0, sizeof(lbl_1_bss_38));
    for (i = 0; i < 12; i++) {
        lbl_1_bss_38[i].live = 1;
    reroll_pat:
        roll = frandmod(8);
        switch (roll) {
            case 0:
                if (n0 >= 2) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 1;
                lbl_1_bss_38[i].pat6 = 1;
                lbl_1_bss_38[i].pat5 = 1;
                lbl_1_bss_38[i].kind = 3;
                n0++;
                break;
            case 1:
                if (n1 >= 4) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 1;
                lbl_1_bss_38[i].pat6 = 1;
                lbl_1_bss_38[i].pat5 = 0;
                lbl_1_bss_38[i].kind = 2;
                n1++;
                break;
            case 2:
                if (n1 >= 4) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 1;
                lbl_1_bss_38[i].pat6 = 0;
                lbl_1_bss_38[i].pat5 = 1;
                lbl_1_bss_38[i].kind = 2;
                n1++;
                break;
            case 3:
                if (n1 >= 4) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 0;
                lbl_1_bss_38[i].pat6 = 1;
                lbl_1_bss_38[i].pat5 = 1;
                lbl_1_bss_38[i].kind = 2;
                n1++;
                break;
            case 4:
                if (n2 >= 4) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 1;
                lbl_1_bss_38[i].pat6 = 0;
                lbl_1_bss_38[i].pat5 = 0;
                lbl_1_bss_38[i].kind = 1;
                n2++;
                break;
            case 5:
                if (n2 >= 4) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 0;
                lbl_1_bss_38[i].pat6 = 1;
                lbl_1_bss_38[i].pat5 = 0;
                lbl_1_bss_38[i].kind = 1;
                n2++;
                break;
            case 6:
                if (n2 >= 4) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 0;
                lbl_1_bss_38[i].pat6 = 0;
                lbl_1_bss_38[i].pat5 = 1;
                lbl_1_bss_38[i].kind = 1;
                n2++;
                break;
            case 7:
                if (n3 >= 2) {
                    goto reroll_pat;
                }
                lbl_1_bss_38[i].pat7 = 0;
                lbl_1_bss_38[i].pat6 = 0;
                lbl_1_bss_38[i].pat5 = 0;
                lbl_1_bss_38[i].kind = 0;
                lbl_1_bss_38[i].live = 0;
                n3++;
                break;
            default:
                goto reroll_pat;
        }
    reroll_grp:
        roll = frandmod(3);
        switch (roll) {
            case 0:
                if (g0 >= 4) {
                    goto reroll_grp;
                }
                lbl_1_bss_38[i].grp3 = 1;
                lbl_1_bss_38[i].dir = lbl_1_bss_F8->flag0_7;
                g0++;
                break;
            case 1:
                if (g1 >= 4) {
                    goto reroll_grp;
                }
                lbl_1_bss_38[i].grp2 = 1;
                lbl_1_bss_38[i].dir = lbl_1_bss_F8->flag0_6;
                g1++;
                break;
            case 2:
                if (g2 >= 4) {
                    goto reroll_grp;
                }
                lbl_1_bss_38[i].grp1 = 1;
                lbl_1_bss_38[i].dir = lbl_1_bss_F8->flag0_5;
                g2++;
                break;
            default:
                goto reroll_grp;
        }
        dup = 1;
        while (dup != 0) {
            dup = 0;
            lbl_1_bss_38[i].key = order[i] = (u8)frand();
            for (j = 0; j < i; j++) {
                if (lbl_1_bss_38[i].key == lbl_1_bss_38[j].key) {
                    dup = 1;
                    break;
                }
            }
        }
    }
    fn_1_B660(order, 0, 11);
    for (i = 0; i < 12; i++) {
        for (j = 0; j < 12; j++) {
            if (lbl_1_bss_38[i].key == order[j]) {
                lbl_1_bss_38[i].key = -j;
            }
        }
    }
    for (i = 0; i < 12; i++) {
        lbl_1_bss_38[i].key *= -1;
    }
    fn_1_74B8();
}

void fn_1_74B8(void)
{
    u32 c[4];
    u32 b[4];
    u32 a[4];
    s32 i = 0;
    s32 j = 0;
    s32 na = 0;
    s32 nb = 0;
    s32 nc = 0;

    for (i = 0; i < 12; i++) {
        for (j = 0; j < 12; j++) {
            if (i == lbl_1_bss_38[j].key) {
                if (lbl_1_bss_38[j].grp3) {
                    c[na] = lbl_1_bss_38[j].key;
                    na++;
                }
                if (lbl_1_bss_38[j].grp2) {
                    b[nb] = lbl_1_bss_38[j].key;
                    nb++;
                }
                if (lbl_1_bss_38[j].grp1) {
                    a[nc] = lbl_1_bss_38[j].key;
                    nc++;
                }
            }
        }
    }
    for (i = 0; i < 12; i++) {
        if (c[0] == lbl_1_bss_38[i].key && lbl_1_bss_38[i].kind == 0) {
            fn_1_770C(i, c);
        }
        if (b[0] == lbl_1_bss_38[i].key && lbl_1_bss_38[i].kind == 0) {
            fn_1_770C(i, b);
        }
        if (a[0] == lbl_1_bss_38[i].key && lbl_1_bss_38[i].kind == 0) {
            fn_1_770C(i, a);
        }
    }
}

void fn_1_770C(s32 idx, u32 *keys)
{
    s32 i;
    s32 j;
    s32 tmp;

    for (i = 0; i < 12; i++) {
        if (keys[1] == lbl_1_bss_38[i].key) {
            if (lbl_1_bss_38[i].kind != 0) {
                tmp = lbl_1_bss_38[idx].key;
                lbl_1_bss_38[idx].key = lbl_1_bss_38[i].key;
                lbl_1_bss_38[i].key = tmp;
                return;
            }
            for (j = 0; j < 12; j++) {
                if (keys[2] == lbl_1_bss_38[j].key) {
                    tmp = lbl_1_bss_38[idx].key;
                    lbl_1_bss_38[idx].key = lbl_1_bss_38[j].key;
                    lbl_1_bss_38[j].key = tmp;
                    return;
                }
            }
        }
    }
}

/* Lay out the falling objects for each spawn slot, in spawn order. */
void fn_1_785C(void)
{
    M788OBJ *obj;
    s32 j = 0;
    s32 k = 0;
    s32 i = 0;
    s32 n = 0;
    f32 dir;

    for (i = 0; i < 12; i++) {
        for (j = 0; j < 12; j++) {
            if (i == lbl_1_bss_38[j].key) {
                for (k = 0; k < 3; k++) {
                    obj = lbl_1_bss_F8->obj[n];
                    if (lbl_1_bss_38[j].kind == 0) {
                        break;
                    }
                    if (!lbl_1_bss_38[j].pat7 && !lbl_1_bss_38[j].pat6 && !lbl_1_bss_38[j].pat5) {
                        break;
                    }
                    if (lbl_1_bss_38[j].dir) {
                        dir = 1.0f;
                    } else {
                        dir = -1.0f;
                    }
                    obj->rot.y = dir;
                    obj->pos.x = -500.0f * obj->rot.y;
                    obj->pos.z = -2150.0f;
                    if (lbl_1_bss_38[j].grp3) {
                        obj->pos.y = 1740.0f;
                        obj->unk1 = 0;
                    } else if (lbl_1_bss_38[j].grp2) {
                        obj->pos.y = 1470.0f;
                        obj->unk1 = 1;
                    } else if (lbl_1_bss_38[j].grp1) {
                        obj->pos.y = 1200.0f;
                        obj->unk1 = 2;
                    }
                    obj->unk6 = lbl_1_bss_38[j].kind;
                    if (lbl_1_bss_38[j].pat7) {
                        lbl_1_bss_38[j].pat7 = 0;
                        obj->unk7 = 1;
                    } else if (lbl_1_bss_38[j].pat6) {
                        lbl_1_bss_38[j].pat6 = 0;
                        obj->unk7 = 2;
                    } else if (lbl_1_bss_38[j].pat5) {
                        lbl_1_bss_38[j].pat5 = 0;
                        obj->unk7 = 3;
                    }
                    obj->unk34 = 75.0f * (obj->unk7 - 1);
                    Hu3DModelPosSet(obj->mdl, obj->pos.x, obj->pos.y, obj->pos.z);
                    Hu3DModelRotSet(obj->mdl, obj->rot.x, 45.0f * obj->rot.y, obj->rot.z);
                    n++;
                }
            }
        }
    }
}

/* Stagger the spawn time of every object by its spawn order. */
#pragma dont_inline reset

void fn_1_7C78(void)
{
    s32 i;
    s32 j;
    M788OBJ *obj;
    s32 k;
    s32 c3 = 0;
    s32 c2 = 0;
    s32 c1 = 0;
    s32 placed = 0;
    s32 n = 0;
    s32 g3;
    s32 g2;
    s32 g1;
    s32 sorted[3];
    s32 order[3];
    f32 base[3] = { 61.0f, 151.0f, 301.0f };
    f32 extra[3] = { 180.0f, 70.0f, 0.0f };

    for (j = 0; j < 3; j++) {
        order[j] = sorted[j] = (u8)frand();
        for (k = 0; k < j; k++) {
            if (order[j] == order[k]) {
                j--;
                break;
            }
        }
    }
    fn_1_B660(sorted, 0, 2);
    for (j = 0; j < 3; j++) {
        for (k = 0; k < 3; k++) {
            if (order[j] == sorted[k]) {
                order[j] = -k;
                break;
            }
        }
    }
    g3 = -order[0];
    g2 = -order[1];
    g1 = -order[2];
    for (i = 0; i < 12; i++) {
        for (j = 0; j < 12; j++) {
            if (i == lbl_1_bss_38[j].key) {
                if (lbl_1_bss_38[j].grp3) {
                    c3++;
                } else if (lbl_1_bss_38[j].grp2) {
                    c2++;
                } else if (lbl_1_bss_38[j].grp1) {
                    c1++;
                }
                placed = 0;
                for (k = 0; k < 3; k++) {
                    obj = lbl_1_bss_F8->obj[n];
                    if (lbl_1_bss_38[j].kind == 0) {
                        break;
                    }
                    if (lbl_1_bss_38[j].kind > placed) {
                        if (lbl_1_bss_38[j].grp3) {
                            obj->unk34 += (225.0f * (c3 - 1) + base[g3]);
                            if (c3 > 1) {
                                obj->unk34 += extra[g3];
                            }
                        } else if (lbl_1_bss_38[j].grp2) {
                            obj->unk34 += (225.0f * (c2 - 1) + base[g2]);
                            if (c2 > 1) {
                                obj->unk34 += extra[g2];
                            }
                        } else if (lbl_1_bss_38[j].grp1) {
                            obj->unk34 += (225.0f * (c1 - 1) + base[g1]);
                            if (c1 > 1) {
                                obj->unk34 += extra[g1];
                            }
                        }
                        placed++;
                        n++;
                    }
                }
            }
        }
    }
}

#pragma dont_inline on

void fn_1_8108(s16 frame)
{
    s32 i = 0;
    M788OBJ *obj;
    void (*func)(M788OBJ *, s16);
    s32 unused = 0;

    for (i = 0; i < 18; i++) {
        obj = lbl_1_bss_F8->obj[i];
        if (obj->func) {
            func = obj->func;
            func(obj, frame);
        }
    }
}

/* Falling object movement; x sweeps across the screen, frame is the game timer. */
s32 fn_1_819C(M788OBJ *obj, s16 frame)
{
    f32 t;
    s32 r;
    s32 i;
    f32 x;

    if (obj->pos.x > -1500.0f && obj->pos.x < 1500.0f && (f32)frame > obj->unk34) {
        obj->unk8 = 1;
        obj->pos.x = obj->pos.x + obj->unk3C * obj->rot.y;
        Hu3DModelAttrReset(obj->mdl, 1);
        Hu3DModelPosSet(obj->mdl, obj->pos.x, obj->pos.y, obj->pos.z);
        Hu3DModelRotSet(obj->mdl, obj->rot.x, 45.0f * obj->rot.y, obj->rot.z);
    } else {
        obj->unk8 = 0;
        r = frand() & 0xA;
        t = (f32)r / 10.0f;
        Hu3DModelAttrSet(obj->mdl, 1);
        Hu3DMotionTimeSet(obj->mdl, t);
        Hu3DMotionSpeedSet(obj->mdl, 1.0f);
    }
    if ((f32)frame == obj->unk34 - 60.0f) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_F8->efxB[i]->func == 0) {
                switch (obj->unk1) {
                    case 0:
                        lbl_1_bss_F8->efxB[i]->pos.y = 1690.0f;
                        break;
                    case 1:
                        lbl_1_bss_F8->efxB[i]->pos.y = 1420.0f;
                        break;
                    case 2:
                        lbl_1_bss_F8->efxB[i]->pos.y = 1150.0f;
                        break;
                }
                if (obj->rot.y < 0.0f) {
                    x = 500.0f;
                } else {
                    x = -500.0f;
                }
                lbl_1_bss_F8->efxB[i]->pos.x = x;
                lbl_1_bss_F8->efxB[i]->pos.z = -2010.0f;
                lbl_1_bss_F8->efxB[i]->func = fn_1_9068;
                i = 4;
            }
        }
    }
    if ((f32)frame > obj->unk34 + 1000.0f / obj->unk3C) {
        obj->active = 0;
        obj->unk8 = 0;
        obj->func = NULL;
        Hu3DModelAttrSet(obj->mdl, 1);
    }
    return 0;
}

/* Fade out and recycle the falling objects. Returns nonzero while any are still busy. */
s32 fn_1_8578(void)
{
    M788OBJ *obj;
    s32 i = 0;
    s32 busy = 0;
    s32 count = 0;

    for (i = 0; i < 18; i++) {
        obj = lbl_1_bss_F8->obj[i];
        if (obj->active != 0) {
            fn_1_B0EC(obj);
            obj->unk38 = 1.0f;
            obj->active = 0;
            obj->unk3 = 1;
            count++;
        } else if (obj->unk3 != 0) {
            obj->unk38 -= 0.05f;
            fn_1_B608(obj, 255.0f * obj->unk38);
            count++;
            if (obj->unk38 <= 0.0f) {
                fn_1_B584(obj);
                Hu3DModelTPLvlSet(obj->mdl, 0.0f);
                Hu3DModelAttrReset(obj->mdl, 0x40000001);
                Hu3DMotionSet(obj->mdl, obj->motion[1]);
                Hu3DModelAttrSet(obj->mdl, obj->motTbl[1].attr);
                Hu3DMotionTimeSet(obj->mdl, 0.0f);
                Hu3DMotionSpeedSet(obj->mdl, 1.0f);
                Hu3DModelAttrSet(obj->mdl, 1);
                obj->unk3 = 0;
                obj->unk8 = 0;
                obj->func = NULL;
                count--;
            }
        }
        if (count >= 3) {
            return 1;
        }
        if (obj->func != NULL) {
            busy = 1;
        }
    }
    if (busy) {
        return 1;
    }
    return 0;
}

/* Falling object hit by an effect sphere: score it, fade it out, then recycle it. */
void fn_1_8760(M788OBJ *obj, s16 mode)
{
    s32 se;

    switch (obj->flags) {
        case 0:
            lbl_1_bss_F8->efxA[1]->pos.x = obj->pos.x;
            lbl_1_bss_F8->efxA[1]->pos.y = obj->pos.y;
            lbl_1_bss_F8->efxA[1]->pos.z = 100.0f + obj->pos.z;
            lbl_1_bss_F8->efxA[1]->func = fn_1_8D5C;
            lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer]->score += obj->unkC;
            Hu3DModelAttrReset(obj->mdl, 0x40000001);
            Hu3DMotionSet(obj->mdl, obj->motion[2]);
            Hu3DModelAttrSet(obj->mdl, obj->motTbl[2].attr);
            Hu3DMotionTimeSet(obj->mdl, 0.0f);
            Hu3DMotionSpeedSet(obj->mdl, 1.0f);
            Hu3DModelRotSet(obj->mdl, 0.0f, 0.0f, 0.0f);
            fn_1_B0EC(obj);
            obj->unk38 = 1.0f;
            if (obj->unk6 != 0) {
                se = HuAudFXPlay(0x7D1);
            } else {
                se = HuAudFXPlay(0x7D0);
            }
            fn_1_97A8(se, &obj->pos, 1);
            obj->flags++;
            break;
        case 1:
            obj->unk38 -= 0.05f;
            fn_1_B608(obj, 255.0f * obj->unk38);
            if (obj->unk38 <= 0.0f) {
                Hu3DModelTPLvlSet(obj->mdl, 0.0f);
                obj->flags++;
            }
            break;
        case 2:
            fn_1_B584(obj);
            Hu3DModelAttrReset(obj->mdl, 0x40000001);
            Hu3DMotionSet(obj->mdl, obj->motion[1]);
            Hu3DModelAttrSet(obj->mdl, obj->motTbl[1].attr);
            Hu3DMotionTimeSet(obj->mdl, 0.0f);
            Hu3DMotionSpeedSet(obj->mdl, 1.0f);
            Hu3DModelAttrSet(obj->mdl, 1);
            obj->func = NULL;
            obj->flags = -1;
            obj->active = 0;
            obj->unk8 = 0;
            break;
    }
}

void fn_1_8A4C(void)
{
}

void fn_1_8A50(s32 dataNum, s32 idx)
{
    M788EFX *efx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788EFX), HU_MEMNUM_OVL);

    lbl_1_bss_F8->efxA[idx] = efx;
    memset(efx, 0, sizeof(M788EFX));
    efx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(efx->mdl, 1);
    Hu3DModelLayerSet(efx->mdl, 2);
    efx->pos.x = 0.0f;
    efx->pos.y = 0.0f;
    efx->pos.z = 0.0f;
    efx->rot.x = 0.0f;
    efx->rot.y = 0.0f;
    efx->rot.z = 0.0f;
    efx->unk4 = 0.0f;
    efx->func = NULL;
    Hu3DModelAttrSet(efx->mdl, 1);
    Hu3DModelAttrSet(efx->mdl, 0x40000002);
    Hu3DModelAttrSet(efx->mdl, 0x4000);
    Hu3DMotionTimeSet(efx->mdl, 0.0f);
    Hu3DMotionSpeedSet(efx->mdl, 1.0f);
    Hu3DModelPosSet(efx->mdl, efx->pos.x, efx->pos.y, efx->pos.z);
    Hu3DModelRotSet(efx->mdl, efx->rot.x, efx->rot.y, efx->rot.z);
}

void fn_1_8BDC(void)
{
    M788EFX *efx;
    M788EFXFUNC func;
    s32 i = 0;

    for (i = 0; i < 2; i++) {
        efx = lbl_1_bss_F8->efxA[i];
        if (efx != NULL && (u32)efx->func != 0) {
            func = efx->func;
            func(efx);
        }
    }
    fn_1_8FD8();
}

void fn_1_8C70(M788EFX *efx)
{
    Hu3DModelAttrReset(efx->mdl, 1);
    Hu3DModelAttrReset(efx->mdl, 0x40000002);
    Hu3DMotionTimeSet(efx->mdl, 0.0f);
    Hu3DMotionSpeedSet(efx->mdl, 1.0f);
    efx->func = fn_1_8CE8;
}

void fn_1_8CE8(M788EFX *efx)
{
    if (Hu3DMotionEndCheck(efx->mdl)) {
        Hu3DModelAttrSet(efx->mdl, 1);
        efx->func = NULL;
    }
    Hu3DModelPosSet(efx->mdl, efx->pos.x, efx->pos.y, efx->pos.z);
    Hu3DModelRotSet(efx->mdl, efx->rot.x, efx->rot.y, efx->rot.z);
}

void fn_1_8D5C(M788EFX *efx)
{
    Hu3DModelAttrReset(efx->mdl, 1);
    Hu3DModelAttrReset(efx->mdl, 0x40000002);
    Hu3DMotionTimeSet(efx->mdl, 0.0f);
    Hu3DMotionSpeedSet(efx->mdl, 1.0f);
    efx->func = fn_1_8DD4;
}

void fn_1_8DD4(M788EFX *efx)
{
    if (Hu3DMotionEndCheck(efx->mdl)) {
        Hu3DModelAttrSet(efx->mdl, 1);
        efx->func = NULL;
    }
    Hu3DModelPosSet(efx->mdl, efx->pos.x, efx->pos.y, efx->pos.z);
    Hu3DModelRotSet(efx->mdl, efx->rot.x, efx->rot.y, efx->rot.z);
}

void fn_1_8E48(s32 idx)
{
    M788EFX *efx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788EFX), HU_MEMNUM_OVL);

    lbl_1_bss_F8->efxB[idx] = efx;
    memset(efx, 0, sizeof(M788EFX));
    efx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_8C[2], HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(efx->mdl, 1);
    Hu3DModelLayerSet(efx->mdl, 2);
    efx->pos.x = 0.0f;
    efx->pos.y = 0.0f;
    efx->pos.z = 0.0f;
    efx->rot.x = 0.0f;
    efx->rot.y = 0.0f;
    efx->rot.z = 0.0f;
    efx->unk4 = 0.0f;
    efx->func = NULL;
    Hu3DModelAttrSet(efx->mdl, 1);
    Hu3DModelAttrSet(efx->mdl, 0x40000002);
    Hu3DModelAttrSet(efx->mdl, 0x4000);
    Hu3DMotionTimeSet(efx->mdl, 0.0f);
    Hu3DMotionSpeedSet(efx->mdl, 1.0f);
    Hu3DModelPosSet(efx->mdl, efx->pos.x, efx->pos.y, efx->pos.z);
    Hu3DModelRotSet(efx->mdl, efx->rot.x, efx->rot.y, efx->rot.z);
}

void fn_1_8FD8(void)
{
    M788EFX *efx;
    M788EFXFUNC func;
    s32 i = 0;

    for (i = 0; i < 4; i++) {
        efx = lbl_1_bss_F8->efxB[i];
        if (efx != NULL && (u32)efx->func != 0) {
            func = efx->func;
            func(efx);
        }
    }
}

void fn_1_9068(M788EFX *efx)
{
    Hu3DModelAttrReset(efx->mdl, 1);
    Hu3DModelAttrReset(efx->mdl, 0x40000002);
    Hu3DMotionTimeSet(efx->mdl, 0.0f);
    Hu3DMotionSpeedSet(efx->mdl, 1.0f);
    efx->func = fn_1_90E0;
}

void fn_1_90E0(M788EFX *efx)
{
    if (Hu3DMotionEndCheck(efx->mdl)) {
        Hu3DModelAttrSet(efx->mdl, 1);
        efx->func = NULL;
    }
    Hu3DModelPosSet(efx->mdl, efx->pos.x, efx->pos.y, efx->pos.z);
    Hu3DModelRotSet(efx->mdl, efx->rot.x, efx->rot.y, efx->rot.z);
}

void fn_1_9154(void)
{
    HuVec2f size;

    HuWinMesMaxSizeGet(HuWinMesMaxNumGet(0x2B0000), &size, 0x2B0000);
    lbl_1_bss_F8->winId = HuWinExCreateFrame(-10000.0f, 346.0f, 544, size.y, -1, 1);
    HuWinDispOff(lbl_1_bss_F8->winId);
}

void fn_1_91E8(void)
{
    M788PLAYER *p = lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer];

    void (*func)(s16);

    if (p->func) {
        func = p->func;
        func(p->score);
    }
}

void fn_1_9260(s16 score)
{
    M788PLAYER *p = lbl_1_bss_F8->player[lbl_1_bss_F8->curPlayer];

    MgScoreValueIntSet(p->scoreObj, score);
}

void fn_1_92C0(void)
{
    MGTIMER *timer = MgTimerCreate(0);

    MgTimerParamSet(timer, 1200, 0, 0);
    MgTimerPosSet(timer, 288.0f, 61.0f);
    lbl_1_bss_F8->timerObj = timer;
}

void fn_1_9334(void)
{
    MgTimerModeOnSet(lbl_1_bss_F8->timerObj, 0);
    MgTimerParamSet(lbl_1_bss_F8->timerObj, 1200, 0, 0);
}

void fn_1_9388(void)
{
    M788MIC *mic = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788MIC), HU_MEMNUM_OVL);

    memset(mic, 0, sizeof(M788MIC));
    HuMCInit(0);
    HuMCConfThresholdSet(100);
    mic->ctxA = HuMCContextCreate(lbl_1_data_24C);
    mic->ctxB = HuMCContextCreate(lbl_1_data_25C);
    lbl_1_bss_F8->mic = mic;
}

s32 fn_1_9410(void)
{
    M788MIC *mic = lbl_1_bss_F8->mic;

    s32 (*poll)(M788MIC *);

    if (mic->poll) {
        poll = mic->poll;
        return poll(mic);
    }
    return 0;
}

/* Recognition callback for the "ready" prompt: answering "yes" sets result to 1. */
void fn_1_9474(MCResponse_s *res)
{
    M788MIC *mic = lbl_1_bss_F8->mic;

    if (res->status != 0 || res->count == 0) {
        return;
    }
    if (res->score < 2000) {
        mic->result = 100;
        return;
    }
    mic->result = 0;
    switch (res->result[0]) {
        case 0:
            mic->result = 1;
            break;
        default:
            mic->result = 0;
            break;
    }
    OSReport(lbl_1_data_270, res->word);
}

/* Recognition callback for the word grid: result[0] is the grid word, 0..8, stored as 1..9. */
void fn_1_952C(MCResponse_s *res)
{
    M788MIC *mic = lbl_1_bss_F8->mic;

    if (res->status != 0 || res->count == 0) {
        return;
    }
    if (res->score < 3000) {
        mic->result = 100;
        return;
    }
    switch (res->result[0]) {
        case 0:
            mic->result = 1;
            break;
        case 1:
            mic->result = 2;
            break;
        case 2:
            mic->result = 3;
            break;
        case 3:
            mic->result = 4;
            break;
        case 4:
            mic->result = 5;
            break;
        case 5:
            mic->result = 6;
            break;
        case 6:
            mic->result = 7;
            break;
        case 7:
            mic->result = 8;
            break;
        case 8:
            mic->result = 9;
            break;
        default:
            mic->result = 0;
            break;
    }
    OSReport(lbl_1_data_270, res->word);
}

/* Mic poll: when a word was recognized, launch an effect at its card. */
s32 fn_1_9650(M788MIC *mic)
{
    u16 word;
    M788FX *fx;
    M788CARD *card;
    s32 i;

    if (mic->result != 0 && mic->result < 10) {
        word = mic->result;
        i = 0;
        card = &lbl_1_bss_F8->card[word - 1];
        for (i = 0; i < 5; i++) {
            fx = lbl_1_bss_F8->fx[i];
            if (!fx->unk0_5 && !lbl_1_bss_F8->flag0_4) {
                fx->unk0_7 = 1;
                fx->target.x = card->pos.x;
                fx->target.y = card->pos.y;
                fx->target.z = card->pos.z;
                break;
            }
        }
    }
    mic->result = 0;
}

void fn_1_9758(void)
{
    M788MIC *mic = lbl_1_bss_F8->mic;

    HuMCSessionClose();
    HuMCResponseGet();
    HuMCContextKill(mic->ctxA);
    HuMCContextKill(mic->ctxB);
    HuMCClose();
}

void fn_1_97A8(s32 seId, Vec *pos, s16 camera)
{
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 unused = 640.0f / (f32)(panMax - panMin);
    Vec screen;
    s32 pan;

    Hu3D3Dto2D(pos, camera, &screen);
    if (!(screen.x <= 0.0f) || !(screen.x >= 640.0f)) {
        return;
    }
    if (!(screen.y <= 0.0f) || !(screen.y >= 480.0f)) {
        return;
    }
    pan = panMin + (s32)(screen.x / (f32)panMax);
    HuAudFXPanning(seId, pan);
}


/* Developer free camera. Not called from anywhere in the REL; kept for parity. */
#pragma dont_inline reset
#define M788_RAD(deg) (3.141592653589793 * ((deg) - 90.0f) / 180.0)

void fn_1_98FC(void)
{
    s32 unused = 0;
    Vec dir;
    f32 lenZ;
    f32 lenYZ;
    f32 dist;

    Hu3DCameraPosGet(1, &lbl_1_bss_4.pos, &lbl_1_bss_4.up, &lbl_1_bss_4.target);
    if (HuPadBtn[0] & PAD_BUTTON_UP) {
        lbl_1_bss_4.pos.y += 20.0f;
        lbl_1_bss_4.target.y += 20.0f;
    }
    if (HuPadBtn[0] & PAD_BUTTON_DOWN) {
        lbl_1_bss_4.pos.y -= 20.0f;
        lbl_1_bss_4.target.y -= 20.0f;
    }
    if (HuPadBtn[0] & PAD_BUTTON_RIGHT) {
        lbl_1_bss_4.pos.x += 20.0f;
        lbl_1_bss_4.target.x += 20.0f;
    }
    if (HuPadBtn[0] & PAD_BUTTON_LEFT) {
        lbl_1_bss_4.pos.x -= 20.0f;
        lbl_1_bss_4.target.x -= 20.0f;
    }
    if (HuPadStkY[0] < -5 || HuPadStkY[0] > 5) {
        lbl_1_bss_4.pos.x += HuPadStkY[0] * cos(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.target.x += HuPadStkY[0] * cos(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.pos.y += HuPadStkY[0] * cos(M788_RAD(lbl_1_bss_4.pitch));
        lbl_1_bss_4.target.y += HuPadStkY[0] * cos(M788_RAD(lbl_1_bss_4.pitch));
        lbl_1_bss_4.pos.z += HuPadStkY[0] * sin(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.target.z += HuPadStkY[0] * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    lenZ = sqrt((lbl_1_bss_F8->cam.target.z - lbl_1_bss_F8->cam.pos.z)
        * (lbl_1_bss_F8->cam.target.z - lbl_1_bss_F8->cam.pos.z));
    lenYZ = sqrt((lbl_1_bss_4.target.z - lbl_1_bss_4.pos.z) * (lbl_1_bss_4.target.z - lbl_1_bss_4.pos.z)
        + (lbl_1_bss_4.target.y - lbl_1_bss_4.pos.y) * (lbl_1_bss_4.target.y - lbl_1_bss_4.pos.y));
    dir.x = lbl_1_bss_4.target.x - lbl_1_bss_4.pos.x;
    dir.y = lbl_1_bss_4.target.y - lbl_1_bss_4.pos.y;
    dir.z = lbl_1_bss_4.target.z - lbl_1_bss_4.pos.z;
    if (HuPadStkX[0] > 5) {
        lbl_1_bss_4.yaw += 1.0f;
        if (lbl_1_bss_4.yaw > 360.0f) {
            lbl_1_bss_4.yaw = 0.0f;
        }
        lbl_1_bss_4.target.x = lbl_1_bss_4.pos.x + lenZ * cos(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.target.z = lbl_1_bss_4.pos.z + lenZ * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    if (HuPadStkX[0] < -5) {
        lbl_1_bss_4.yaw -= 1.0f;
        if (lbl_1_bss_4.yaw > 360.0f) {
            lbl_1_bss_4.yaw = 0.0f;
        }
        lbl_1_bss_4.target.x = lbl_1_bss_4.pos.x + lenZ * cos(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.target.z = lbl_1_bss_4.pos.z + lenZ * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    if (HuPadSubStkX[0] < -0x20) {
        lbl_1_bss_4.yaw -= 1.0f;
        if (lbl_1_bss_4.yaw > 360.0f) {
            lbl_1_bss_4.yaw = 0.0f;
        }
        lbl_1_bss_4.target.x = lbl_1_bss_4.pos.x + lenZ * cos(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.target.z = lbl_1_bss_4.pos.z + lenZ * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    if (HuPadSubStkX[0] > 0x20) {
        lbl_1_bss_4.yaw += 1.0f;
        if (lbl_1_bss_4.yaw > 360.0f) {
            lbl_1_bss_4.yaw = 0.0f;
        }
        lbl_1_bss_4.target.x = lbl_1_bss_4.pos.x + lenZ * cos(M788_RAD(lbl_1_bss_4.yaw));
        lbl_1_bss_4.target.z = lbl_1_bss_4.pos.z + lenZ * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    if (HuPadSubStkY[0] > 0x20) {
        lbl_1_bss_4.pitch += 1.0f;
        if (lbl_1_bss_4.pitch > 360.0f) {
            lbl_1_bss_4.pitch = 0.0f;
        }
        lbl_1_bss_4.target.y = lbl_1_bss_4.pos.y + lenZ * cos(M788_RAD(lbl_1_bss_4.pitch));
        lbl_1_bss_4.target.z = lbl_1_bss_4.pos.z + lenZ * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    if (HuPadSubStkY[0] < -0x20) {
        lbl_1_bss_4.pitch -= 1.0f;
        if (lbl_1_bss_4.pitch < -360.0f) {
            lbl_1_bss_4.pitch = 0.0f;
        }
        lbl_1_bss_4.target.y = lbl_1_bss_4.pos.y + lenZ * cos(M788_RAD(lbl_1_bss_4.pitch));
        lbl_1_bss_4.target.z = lbl_1_bss_4.pos.z + lenZ * sin(M788_RAD(lbl_1_bss_4.yaw));
    }
    Hu3DCameraPosSet(1, lbl_1_bss_4.pos.x, lbl_1_bss_4.pos.y, lbl_1_bss_4.pos.z, lbl_1_bss_4.up.x, lbl_1_bss_4.up.y,
        lbl_1_bss_4.up.z, lbl_1_bss_4.target.x, lbl_1_bss_4.target.y, lbl_1_bss_4.target.z);
    if (HuPadBtn[0] & PAD_BUTTON_Y) {
        lbl_1_bss_4.yaw = 0.0f;
        lbl_1_bss_4.pitch = 0.0f;
        lbl_1_bss_F8->cam = lbl_1_data_E8[0];
        Hu3DCameraPerspectiveSet(1, lbl_1_data_E8[0].fov, 60.0f, 25000.0f, 1.2f);
        Hu3DCameraPosSet(1, lbl_1_data_E8[0].pos.x, lbl_1_data_E8[0].pos.y, lbl_1_data_E8[0].pos.z,
            lbl_1_data_E8[0].up.x, lbl_1_data_E8[0].up.y, lbl_1_data_E8[0].up.z, lbl_1_data_E8[0].target.x,
            lbl_1_data_E8[0].target.y, lbl_1_data_E8[0].target.z);
    }
    if (HuPadBtn[0] & PAD_BUTTON_B) {
        lbl_1_bss_4.yaw = 0.0f;
        lbl_1_bss_4.pitch = 0.0f;
        lbl_1_bss_F8->cam = lbl_1_data_E8[1];
        Hu3DCameraPerspectiveSet(1, lbl_1_data_E8[1].fov, 60.0f, 25000.0f, 1.2f);
        Hu3DCameraPosSet(1, lbl_1_data_E8[1].pos.x, lbl_1_data_E8[1].pos.y, lbl_1_data_E8[1].pos.z,
            lbl_1_data_E8[1].up.x, lbl_1_data_E8[1].up.y, lbl_1_data_E8[1].up.z, lbl_1_data_E8[1].target.x,
            lbl_1_data_E8[1].target.y, lbl_1_data_E8[1].target.z);
    }
    if (HuPadBtn[0] & PAD_BUTTON_X) {
        lbl_1_bss_4.yaw = 0.0f;
        lbl_1_bss_4.pitch = 0.0f;
        lbl_1_bss_F8->cam = lbl_1_data_E8[2];
        Hu3DCameraPerspectiveSet(1, lbl_1_data_E8[2].fov, 60.0f, 25000.0f, 1.2f);
        Hu3DCameraPosSet(1, lbl_1_data_E8[2].pos.x, lbl_1_data_E8[2].pos.y, lbl_1_data_E8[2].pos.z,
            lbl_1_data_E8[2].up.x, lbl_1_data_E8[2].up.y, lbl_1_data_E8[2].up.z, lbl_1_data_E8[2].target.x,
            lbl_1_data_E8[2].target.y, lbl_1_data_E8[2].target.z);
    }
    print8(200, 100, 1.8f, "VECX:%f", lbl_1_bss_4.up.x);
    print8(200, 116, 1.8f, "VECY:%f", lbl_1_bss_4.up.y);
    print8(200, 132, 1.8f, "VECZ:%f", lbl_1_bss_4.up.z);
    print8(100, 300, 1.8f, "POSX:%f", lbl_1_bss_4.pos.x);
    print8(100, 316, 1.8f, "POSY:%f", lbl_1_bss_4.pos.y);
    print8(100, 332, 1.8f, "POSZ:%f", lbl_1_bss_4.pos.z);
    print8(100, 348, 1.8f, "LOOKX:%f", lbl_1_bss_4.target.x);
    print8(100, 364, 1.8f, "LOOKY:%f", lbl_1_bss_4.target.y);
    print8(100, 380, 1.8f, "LOOKZ:%f", lbl_1_bss_4.target.z);
    print8(100, 396, 1.8f, "XROT:%f", lbl_1_bss_4.yaw);
    print8(100, 412, 1.8f, "YROT:%f", lbl_1_bss_4.pitch);
    print8(100, 428, 1.8f, "ATAN:%f", 180.0 * (acos(dir.z / lenYZ) / 3.141592653589793));
}
#pragma dont_inline on

/* Give the model a framebuffer-copy material hook (used for the fade-out). */
void fn_1_B0EC(M788OBJ *obj)
{
    s32 i = 0;
    HU3D_MODEL *model;
    HSF_DATA *hsf;
    HSF_MATERIAL *mat;
    M788HOOK *hook;

    model = &Hu3DData[obj->mdl];
    hsf = model->hsf;
    mat = hsf->material;
    Hu3DModelMatHookSet(obj->mdl, fn_1_B200);
    for (i = 0; i < hsf->materialNum; mat++) {
        mat->flags |= 0x2000;
        i++;
    }
    if ((u32)obj->hook == 0) {
        hook = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M788HOOK), HU_MEMNUM_OVL);
        memset(hook, 0, sizeof(M788HOOK));
        hook->level = 255.0f;
        hook->w = 640;
        hook->h = 480;
        hook->buf = HuMemDirectMallocNum(HEAP_DATA, GXGetTexBufferSize(hook->w, hook->h, 4, 0, 0), HU_MEMNUM_OVL);
        obj->hook = hook;
    }
}

/* Material hook: copy the framebuffer and blend it over the object by hook->level (the fade-out). */
void fn_1_B200(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    s32 j = 0;
    s32 i = 0;
    HU3D_CAMERA *cam = &Hu3DCamera[Hu3DCameraNo];
    M788HOOK *hook;
    Mtx m4;
    Mtx m3;
    Mtx m2;
    Mtx m1;
    GXColor c;
    s16 unusedA = 0;
    s16 unusedB = 0;

    for (; drawObj->model != &Hu3DData[i]; i++) {
    }
    for (; i != lbl_1_bss_F8->obj[j]->mdl; j++) {
    }
    hook = lbl_1_bss_F8->obj[j]->hook;
    GXDrawDone();
    Hu3DFbCopyExec(0, 0, (s16)hook->w, (s16)hook->h, 4, 0, hook->buf);
    GXPixModeSync();
    GXSetNumTexGens(2);
    GXSetNumTevStages(2);
    GXSetTevKAlphaSel(0, 0);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTevOrder(0, 0, 0, 0);
    GXSetTevColorIn(0, 0xF, 8, 0xA, 0xF);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 7, 6);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    Hu3DMatLightSet(drawObj->model, 0, mat->hiliteScale);
    C_MTXLightPerspective(m4, cam->fov, cam->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXInverse(Hu3DCameraMtx, m3);
    PSMTXConcat(m3, drawObj->matrix, m2);
    PSMTXConcat(m4, Hu3DCameraMtx, m1);
    PSMTXConcat(m1, m2, m1);
    GXLoadTexMtxImm(m1, 0x21, 0);
    GXSetTexCoordGen2(1, 0, 0, 0x21, 0, 0x7D);
    c.r = c.g = c.b = 0xFF;
    c.a = hook->level;
    GXSetTevColor(3, c);
    GXSetTevOrder(1, 1, 1, 4);
    GXSetTevKAlphaSel(1, 0);
    GXSetTevColorIn(1, 8, 0, 7, 0xF);
    GXSetTevColorOp(1, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(1, 7, 7, 7, 6);
    GXSetTevAlphaOp(1, 0, 0, 0, 1, 0);
    Hu3DTexLoad(hook->buf, (s16)hook->w, (s16)hook->h, 4, 0, 0, 1, 1);
}

void fn_1_B584(M788OBJ *obj)
{
    Hu3DModelMatHookSet(obj->mdl, NULL);
    if ((u32)obj->hook != 0) {
        if ((u32)obj->hook->buf != 0) {
            HuMemDirectFree(obj->hook->buf);
            obj->hook->buf = NULL;
        }
        if ((u32)obj->hook != 0) {
            HuMemDirectFree(obj->hook);
            obj->hook = NULL;
        }
    }
}

void fn_1_B608(M788OBJ *obj, f32 level)
{
    if ((u32)obj->hook != 0) {
        if (level < 0.0f) {
            level = 0.0f;
        }
        if (level > 255.0f) {
            level = 255.0f;
        }
        obj->hook->level = level;
    }
}
/* Sorting helpers. */
void fn_1_BB04(s32 *arr, s32 a, s32 b)
{
    s32 tmp = arr[a];
    arr[a] = arr[b];
    arr[b] = tmp;
}

#pragma dont_inline reset
void fn_1_B660(s32 *arr, s32 lo, s32 hi)
{
    s32 i;
    s32 k;

    if (lo < hi) {
        fn_1_BB04(arr, lo, (lo + hi) / 2);
        k = lo;
        for (i = lo + 1; i <= hi; i++) {
            if (arr[i] < arr[lo]) {
                fn_1_BB04(arr, ++k, i);
            }
        }
        fn_1_BB04(arr, lo, k);
        fn_1_B660(arr, lo, k - 1);
        fn_1_B660(arr, k + 1, hi);
    }
}
#pragma dont_inline on

f32 fn_1_BB38(f32 a, f32 b, f32 c)
{
    f32 t = (b - a) / (c - a);

    t = 1.0f - t;
    return t * t;
}

