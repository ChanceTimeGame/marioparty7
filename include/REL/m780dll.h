#ifndef _REL_M780DLL_H
#define _REL_M780DLL_H

/* Types shared between m780Dll main.c and effect.c (rain effect). */
#include "dolphin.h"
#include "game/hu3d.h"

/* One falling raindrop: position and per-frame velocity. */
typedef struct M780Particle_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
} M780PARTICLE; /* size 0x18 */

/* Rain effect parameters; the live copies live in effect.c bss and get a particle buffer. */
typedef struct M780Rain_s {
    /* 0x00 */ Vec min;
    /* 0x0C */ Vec max;
    /* 0x18 */ f32 fallSpeed;
    /* 0x1C */ f32 driftX;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 driftZ;
    /* 0x28 */ s16 num;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ M780PARTICLE *particles;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ u8 lineWidth;
    /* 0x35 */ u8 unk35[3];
    /* 0x38 */ s32 splash;
} M780RAIN; /* size 0x3C */

void fn_1_60D4(M780RAIN *rain);
void fn_1_6328(s16 id, M780PARTICLE *particle);
s32 fn_1_6674(s16 id, Vec *pos);
s16 fn_1_67DC(M780RAIN param);
void fn_1_6CF4(s16 id);
void fn_1_7274(HU3D_MODEL *model, Mtx *mtx);
s16 fn_1_7910(s32 type);
void fn_1_7B18(s16 id, f32 x, f32 y, f32 z);
void fn_1_7B6C(s16 id);

extern HU3D_PARMAN_PARAM lbl_1_data_7D0[3];

#endif
