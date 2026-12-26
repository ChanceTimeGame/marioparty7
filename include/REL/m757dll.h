#ifndef M757_H
#define M757_H

/*
 * m757: 4 player last-one-standing battle on a 3x3 grid of floor tiles that periodically shake and drop away.
 * Players bump each other (MgActor collision flags) and the first to fall below the floor is eliminated.
 * Work structs are guesses from field use.
 */

extern double sin(double x);
extern double cos(double x);
extern double atan2(double y, double x);

/* One floor tile (bss_24[9]). */
typedef struct M757Tile_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 motIdle;
    /* 0x04 */ s16 motShake;
    /* 0x06 */ s16 anim;
    /* 0x08 */ s16 mdlB; /* second model, parked 10000 units below while the tile is up */
    /* 0x0A */ s16 pad;
    /* 0x0C */ s32 flip;
    /* 0x10 */ s32 timer;
    /* 0x14 */ s32 shaking;
    /* 0x18 */ s32 period;
    /* 0x1C */ s32 gone;
} M757TILE; /* size 0x20 */

/* COM state, one per player (bss_144[4]). */
typedef struct M757Com_s {
    /* 0x00 */ s32 dif;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 wait;
    /* 0x10 */ s32 target;
    /* 0x14 */ s32 detour;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 stickX;
    /* 0x20 */ s32 stickY;
    /* 0x24 */ s32 btn;
    /* 0x28 */ s32 btnDown;
    /* 0x2C */ s32 unk2C;
} M757COM; /* size 0x30 */

/* Per-player work (bss_204[4]). */
typedef struct M757Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 charNo;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ s16 mot[6];
    /* 0x14 */ s16 state;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 rank; /* 0/1 = still standing, 2..4 = place when eliminated */
    /* 0x1C */ s32 gone; /* 0 playing, 1 fell off, -1 fully out of view */
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 timer;
    /* 0x28 */ Vec fallPos;
    /* 0x34 */ Vec detourPos;
    /* 0x40 */ u8 unk40[0x50 - 0x40];
    /* 0x50 */ s32 padNo;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 fellNow;
    /* 0x60 */ s16 mdlRank; /* big rank podium model */
    /* 0x62 */ s16 motRankA;
    /* 0x64 */ s16 motRankB;
    /* 0x66 */ s16 motRankC;
    /* 0x68 */ Vec rankPos;
    /* 0x74 */ s16 mdlTail; /* trailing effect model */
    /* 0x76 */ s16 pad76;
    /* 0x78 */ Vec tailPos;
} M757PLAYER; /* size 0x84 */

typedef struct M757CamPreset_s {
    /* 0x00 */ Vec eye;
    /* 0x0C */ Vec target;
} M757CAMPRESET;

void fn_1_D8(s16 mode, s16 frame);
void fn_1_27C(s16 mode, s16 frame);
void fn_1_29C(s16 mode, s16 frame);
void fn_1_2BC(s16 mode, s16 frame);
void fn_1_2F8(s16 mode, s16 frame);
void fn_1_318(s16 mode, s16 frame);
void fn_1_34C(s16 mode, s16 frame);
void fn_1_36C(s16 mode, s16 frame);
void fn_1_38C(s16 mode, s16 frame);
void fn_1_3C0(void);
s32 fn_1_488(void);
void fn_1_5AC(void);
void fn_1_B78(void);
void fn_1_DD4(void);
s32 fn_1_EA4(void);
void fn_1_218C(void);
void fn_1_2190(void);
void fn_1_21C0(void);
void fn_1_2394(void);
void fn_1_2398(void);
void fn_1_23C8(void);
void fn_1_23CC(s32 idx);
void fn_1_2760(void);
void fn_1_2FC8(void);
void fn_1_3024(void);
void fn_1_3070(void);
s32 fn_1_3090(s16 *list);
void fn_1_3A58(void);
void fn_1_3A5C(void);
void fn_1_3A60(s32 no);
void fn_1_4904(M757COM *com, s32 x, s32 y, s32 btn, s32 btnDown);
s32 fn_1_4918(s32 excl);
s32 fn_1_49CC(s32 se, s16 model, s16 cam, s32 seNo);
s32 fn_1_4B10(s32 se, s16 model, s16 cam, s32 seNo);
void fn_1_4C54(void);
void fn_1_5338(void);
void fn_1_5BFC(void);
void fn_1_5DF4(void);

#endif
