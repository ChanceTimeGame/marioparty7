#define M783DLL_IMPL
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

#define GAME_FLAG_BATTLE_MG 0x10010

/* m783DLL is a C++ minigame on the same small engine as m784DLL: a game shell object (derived
 * from a thread class) runs the round on its own OS thread, an om object (GameShell_ObjFunc)
 * watches for exit. */

struct GameShell_s;

/* Shell vtable (same as m784DLL). Slots 0x00/0x04 are RTTI. */
typedef struct GameShellVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s *(*dtor)(struct GameShell_s *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s *shell);
} GAMESHELLVTBL;

/* Base shell (0x30 bytes). The derived game object is 0x370 bytes: shell, thread at +0x30, game data ptr at +0x36C. */
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode; /* frame countdown used by the result display */
} GAMESHELL;

#pragma cplusplus on
/* C++ view of GAMESHELL for virtual calls (vtable at +0, slots as GAMESHELLVTBL). */
class GameShellV {
public:
    virtual GameShellV *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objMan);
    virtual void update();
    virtual void onExit();
};
#pragma cplusplus reset

#pragma cplusplus on
/* Objects destroyed through the virtual destructor in vtable slot 2: vtable pointer at +0. */
class M783CtrlV {
public:
    virtual ~M783CtrlV();
};

/* Same with one word before the vtable pointer (vtable at +4). */
class M783VT4V {
public:
    s32 pad;
    virtual ~M783VT4V();
};
#pragma cplusplus reset

/* Derived game object (size 0x370). */
typedef struct M783Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* OS thread wrapper, see thread.c */
    /* 0x368 */ void *eventVtbl; /* secondary base, vtable data_F8 + 0x28 */
    /* 0x36C */ void *data; /* M783GAMEDATA (size 0x48), built in the ctor fn_1_2804 */
} M783GAME;

/* Game data (size 0x48) at M783Game.data. */
typedef struct M783GameData_s {
    /* 0x00 */ u8 unk0[0x4]; /* built by fn_1_19030 */
    /* 0x04 */ u8 sub[0x30]; /* fn_1_1E160 sub-object, destroyed by fn_1_1E270 */
    /* 0x34 */ s32 timerTime;
    /* 0x38 */ u8 timer[4]; /* MgTimer wrapper (timer.c) */
    /* 0x3C */ u8 view[4]; /* fn_1_2648 object (destroyed by fn_1_2694) */
    /* 0x40 */ s32 unk40;
    /* 0x44 */ u8 won; /* nonzero picks jingle 0x68, else 0x6A */
    /* 0x45 */ u8 pad45[3];
} M783GAMEDATA;

/* Object with a 30 bit field at +0x10 and two flag bits at +0x14 (fn_1_172E4..fn_1_17330). */
typedef struct M783BitA_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
} M783BITA;

/* Free-list heap behind operator new / delete (same as m784DLL). Blocks have a 0x20 byte header; size < 0 = in use. */
typedef struct HeapBlk_s HEAPBLK;
struct HeapBlk_s {
    /* 0x00 */ HEAPBLK *prev;
    /* 0x04 */ HEAPBLK *next;
    /* 0x08 */ HEAPBLK *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};

typedef struct OpHeap_s {
    /* 0x00 */ HEAPBLK *freeHead;
    /* 0x04 */ HEAPBLK *last;
    /* 0x08 */ s32 count;
} OPHEAP;

extern s32 lbl_1_rodata_1B0; /* heap size */
extern s32 lbl_1_rodata_710; /* heap kind */
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

void *OpNew(u32 size); /* 0x14A8C */
void OpDelete(void *ptr); /* 0x14B8C */
struct M783SplitCtl_s;
struct M783Msg_s;
void fn_1_4A4(struct M783SplitCtl_s *thisP);
void fn_1_71C(struct M783SplitCtl_s *thisP, struct M783Msg_s *msg);
void *fn_1_1F0(void *thisP, s16 del); /* 0x1F0 size 0x98: destructor */
void *fn_1_384(void *thisP, s16 del); /* 0x384 size 0x94: destructor */
void *fn_1_418(void *thisP, s16 del); /* 0x418 size 0x8C: destructor */
extern s32 ThreadYield(void *thread, s32 arg);


/* ===== Data and bss ===== */

extern u32 lbl_1_bss_0;
extern u32 lbl_1_bss_4;
extern f32 lbl_1_bss_8;
extern f32 lbl_1_bss_C;
extern f32 lbl_1_bss_10;
extern u8 lbl_1_bss_14[12];
extern struct M783CamVec_s lbl_1_bss_20;
extern u32 lbl_1_bss_2C;
extern u32 lbl_1_bss_30;
extern u32 lbl_1_bss_34;

extern u32 lbl_1_bss_40[2];
extern u32 lbl_1_bss_48;
extern u32 lbl_1_bss_4C;
extern u32 lbl_1_bss_50;
extern u32 lbl_1_bss_54;
extern u32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern f32 lbl_1_bss_60;
extern GAMESHELL *ShellInst;
extern u32 lbl_1_bss_68;
extern u32 lbl_1_bss_6C;
extern u32 lbl_1_bss_70[2];
extern u32 lbl_1_bss_78;
extern u32 lbl_1_bss_7C;
extern f32 lbl_1_bss_80;
extern f32 lbl_1_bss_84[3];
extern u32 lbl_1_bss_90;
extern u32 lbl_1_bss_94;
extern f32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern struct M783IntVec_s *lbl_1_bss_A0;
extern u32 lbl_1_bss_A8;
extern u32 lbl_1_bss_AC;
extern f32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern u32 lbl_1_bss_B8;
extern u32 lbl_1_bss_BC;
extern u32 lbl_1_bss_C0;
extern f32 lbl_1_bss_C4;
extern f32 lbl_1_bss_C8;
extern f32 lbl_1_bss_CC;
extern f32 lbl_1_bss_D0;
extern f32 lbl_1_bss_D4;
extern f32 lbl_1_bss_D8;
extern f32 lbl_1_bss_DC;
extern f32 lbl_1_bss_E0;
extern f32 lbl_1_bss_E4;
extern u8 lbl_1_bss_E8[12];
extern u32 lbl_1_bss_F4[3];
extern s32 lbl_1_bss_100;
extern u8 lbl_1_bss_104;
extern u32 lbl_1_bss_108;
extern u32 lbl_1_bss_10C;
extern f32 lbl_1_bss_110;
extern f32 lbl_1_bss_114;
extern u32 lbl_1_bss_118[4];
extern u32 lbl_1_bss_128;
extern u32 lbl_1_bss_12C;
extern f32 lbl_1_bss_130;
extern f32 lbl_1_bss_134;
extern u32 lbl_1_bss_138;
extern u32 lbl_1_bss_13C;
extern f32 lbl_1_bss_140;
extern f32 lbl_1_bss_144;
extern u8 lbl_1_bss_148[8];
extern s32 lbl_1_bss_150;
extern s8 lbl_1_bss_154;
extern u16 lbl_1_bss_158[4];
extern struct M783Tree_s *lbl_1_bss_160;
extern OPHEAP *lbl_1_bss_168;
extern void *lbl_1_bss_170;
extern struct M783BitNode_s *lbl_1_bss_178;
extern struct M783EvHub_s *lbl_1_bss_180;
extern u32 lbl_1_bss_188;
extern u32 lbl_1_bss_18C;
extern u32 lbl_1_bss_190;
extern u8 ShellExitNormal;
extern u8 ShellNoFade;
extern u8 lbl_1_bss_198;
extern u8 lbl_1_bss_199[7];
extern u8 lbl_1_bss_1A0[2504];
extern u32 lbl_1_data_0[3];
extern u32 lbl_1_data_C[3];
extern u32 lbl_1_data_18[3];
extern u32 lbl_1_data_24[3];
extern u32 lbl_1_data_30[3];
extern u32 lbl_1_data_3C[3];
extern u8 lbl_1_data_48[16];
extern u8 lbl_1_data_58[36];
extern char lbl_1_data_7C[29];
extern u8 lbl_1_data_99[31];
extern u8 lbl_1_data_B8[20];
extern u8 lbl_1_data_CC[20];
extern u8 lbl_1_data_E0[24];
extern u8 lbl_1_data_F8[64];
extern u8 lbl_1_data_138[2];
extern char lbl_1_data_13A[5];
extern char lbl_1_data_13F[5];
extern u8 lbl_1_data_144[8];
extern char lbl_1_data_14C[5];
extern char lbl_1_data_151[5];
extern char lbl_1_data_156[6];
extern u8 lbl_1_data_15C[16];
extern char lbl_1_data_16C[30];
extern char lbl_1_data_18A[29];
extern char lbl_1_data_1A7[];
extern char lbl_1_data_1C1[30];
extern char lbl_1_data_1DF[25];
extern u32 lbl_1_data_1F8[3];
extern u32 lbl_1_data_204[17];
extern f32 lbl_1_data_248[3];
extern u32 lbl_1_data_254[3];
extern u32 lbl_1_data_260[3];
extern u32 lbl_1_data_26C[3];
extern u32 lbl_1_data_278[3];
extern u32 lbl_1_data_284[3];
extern u32 lbl_1_data_290[3];
extern u32 lbl_1_data_29C[3];
extern u32 lbl_1_data_2A8[3];
extern u32 lbl_1_data_2B4[3];
extern u32 lbl_1_data_2C0[3];
extern u32 lbl_1_data_2CC[3];
extern u32 lbl_1_data_2D8[3];
extern u32 lbl_1_data_2E4[3];
extern u32 lbl_1_data_2F0[3];
extern u32 lbl_1_data_2FC[3];
extern u8 lbl_1_data_308[4];
extern u32 lbl_1_data_30C[3];
extern u32 lbl_1_data_318[3];
extern u8 lbl_1_data_324[16];
extern u8 lbl_1_data_334[32];
extern u8 lbl_1_data_354[36];
extern char lbl_1_data_378[21];
extern u8 lbl_1_data_38D[59];
extern u8 lbl_1_data_3C8[16];
extern char lbl_1_data_3D8[29];
extern char lbl_1_data_3F5[26];
extern u8 lbl_1_data_40F[25];
extern char lbl_1_data_428[9];
extern char lbl_1_data_431[9];
extern char lbl_1_data_43A[9];
extern char lbl_1_data_443[9];
extern char lbl_1_data_44C[9];
extern char lbl_1_data_455[9];
extern char lbl_1_data_45E[9];
extern char lbl_1_data_467[9];
extern char lbl_1_data_470[9];
extern char lbl_1_data_479[9];
extern char lbl_1_data_482[9];
extern u8 lbl_1_data_48B[13];
extern u8 lbl_1_data_498[48];
extern u32 lbl_1_data_4C8[3];
extern char lbl_1_data_4D4[5];
extern char lbl_1_data_4D9[6];
extern char lbl_1_data_4DF[8];
extern char lbl_1_data_4E7[8];
extern char lbl_1_data_4EF[8];
extern u8 lbl_1_data_4F7[9];
extern u32 lbl_1_data_500[28];
extern char lbl_1_data_570[5];
extern char lbl_1_data_575[6];
extern char lbl_1_data_57B[6];
extern u8 lbl_1_data_581[7];
extern u32 lbl_1_data_588[3];
extern u32 lbl_1_data_594[3];
extern u32 lbl_1_data_5A0[3];
extern u8 lbl_1_data_5AC[20];
extern u32 lbl_1_data_5C0[48];
extern f32 lbl_1_data_680[4];
extern u16 lbl_1_data_690;
extern s32 lbl_1_data_694;
extern f32 lbl_1_data_698;
extern f32 lbl_1_data_69C[16];
extern char lbl_1_data_6E0[27];
extern u8 lbl_1_data_6FB[29];
extern char lbl_1_data_718[12];
extern char lbl_1_data_724[8];
extern char lbl_1_data_72C[41];
extern u8 lbl_1_data_755[55];
extern u8 lbl_1_data_78C[92];
extern u8 lbl_1_data_7E8[32];
extern char lbl_1_data_808[11];
extern char lbl_1_data_813[11];
extern char lbl_1_data_81E[11];
extern char lbl_1_data_829[11];
extern char lbl_1_data_834[11];
extern char lbl_1_data_83F[11];
extern char lbl_1_data_84A[11];
extern char lbl_1_data_855[11];
extern char lbl_1_data_860[11];
extern char lbl_1_data_86B[11];
extern char lbl_1_data_876[11];
extern char lbl_1_data_881[11];
extern char lbl_1_data_88C[11];
extern char lbl_1_data_897[11];
extern char lbl_1_data_8A2[11];
extern char lbl_1_data_8AD[11];
extern char lbl_1_data_8B8[11];
extern char lbl_1_data_8C3[11];
extern char lbl_1_data_8CE[11];
extern char lbl_1_data_8D9[11];
extern char lbl_1_data_8E4[11];
extern char lbl_1_data_8EF[11];
extern char lbl_1_data_8FA[11];
extern char lbl_1_data_905[11];
extern char lbl_1_data_910[11];
extern char lbl_1_data_91B[11];
extern char lbl_1_data_926[11];
extern char lbl_1_data_931[11];
extern char lbl_1_data_93C[11];
extern char lbl_1_data_947[11];
extern char lbl_1_data_952[11];
extern char lbl_1_data_95D[11];
extern char lbl_1_data_968[11];
extern char lbl_1_data_973[11];
extern char lbl_1_data_97E[11];
extern char lbl_1_data_989[11];
extern char lbl_1_data_994[11];
extern char lbl_1_data_99F[11];
extern char lbl_1_data_9AA[11];
extern char lbl_1_data_9B5[11];
extern char lbl_1_data_9C0[11];
extern char lbl_1_data_9CB[11];
extern char lbl_1_data_9D6[11];
extern char lbl_1_data_9E1[11];
extern char lbl_1_data_9EC[11];
extern char lbl_1_data_9F7[11];
extern char lbl_1_data_A02[11];
extern char lbl_1_data_A0D[11];
extern char lbl_1_data_A18[11];
extern char lbl_1_data_A23[11];
extern char lbl_1_data_A2E[11];
extern char lbl_1_data_A39[11];
extern char lbl_1_data_A44[11];
extern char lbl_1_data_A4F[11];
extern char lbl_1_data_A5A[11];
extern char lbl_1_data_A65[11];
extern char lbl_1_data_A70[11];
extern char lbl_1_data_A7B[11];
extern char lbl_1_data_A86[11];
extern char lbl_1_data_A91[11];
extern char lbl_1_data_A9C[11];
extern char lbl_1_data_AA7[11];
extern char lbl_1_data_AB2[11];
extern char lbl_1_data_ABD[11];
extern char lbl_1_data_AC8[11];
extern char lbl_1_data_AD3[11];
extern char lbl_1_data_ADE[11];
extern char lbl_1_data_AE9[11];
extern char lbl_1_data_AF4[11];
extern char lbl_1_data_AFF[11];
extern char lbl_1_data_B0A[11];
extern char lbl_1_data_B15[11];
extern char lbl_1_data_B20[11];
extern char lbl_1_data_B2B[11];
extern char lbl_1_data_B36[11];
extern char lbl_1_data_B41[11];
extern char lbl_1_data_B4C[11];
extern char lbl_1_data_B57[11];
extern char lbl_1_data_B62[11];
extern char lbl_1_data_B6D[11];
extern char lbl_1_data_B78[11];
extern char lbl_1_data_B83[11];
extern char lbl_1_data_B8E[11];
extern char lbl_1_data_B99[11];
extern char lbl_1_data_BA4[11];
extern char lbl_1_data_BAF[11];
extern char lbl_1_data_BBA[11];
extern char lbl_1_data_BC5[11];
extern char lbl_1_data_BD0[11];
extern char lbl_1_data_BDB[11];
extern char lbl_1_data_BE6[11];
extern char lbl_1_data_BF1[11];
extern char lbl_1_data_BFC[11];
extern char lbl_1_data_C07[11];
extern char lbl_1_data_C12[11];
extern char lbl_1_data_C1D[11];
extern char lbl_1_data_C28[11];
extern char lbl_1_data_C33[11];
extern char lbl_1_data_C3E[11];
extern char lbl_1_data_C49[11];
extern char lbl_1_data_C54[11];
extern char lbl_1_data_C5F[11];
extern char lbl_1_data_C6A[11];
extern char lbl_1_data_C75[11];
extern char lbl_1_data_C80[11];
extern char lbl_1_data_C8B[11];
extern char lbl_1_data_C96[11];
extern char lbl_1_data_CA1[11];
extern char lbl_1_data_CAC[11];
extern char lbl_1_data_CB7[11];
extern char lbl_1_data_CC2[11];
extern char lbl_1_data_CCD[11];
extern char lbl_1_data_CD8[11];
extern char lbl_1_data_CE3[11];
extern char lbl_1_data_CEE[11];
extern char lbl_1_data_CF9[11];
extern char lbl_1_data_D04[11];
extern char lbl_1_data_D0F[11];
extern char lbl_1_data_D1A[11];
extern char lbl_1_data_D25[11];
extern char lbl_1_data_D30[11];
extern char lbl_1_data_D3B[11];
extern char lbl_1_data_D46[11];
extern char lbl_1_data_D51[11];
extern char lbl_1_data_D5C[11];
extern char lbl_1_data_D67[11];
extern char lbl_1_data_D72[11];
extern char lbl_1_data_D7D[11];
extern char lbl_1_data_D88[11];
extern char lbl_1_data_D93[11];
extern char lbl_1_data_D9E[11];
extern char lbl_1_data_DA9[11];
extern char lbl_1_data_DB4[11];
extern char lbl_1_data_DBF[11];
extern char lbl_1_data_DCA[11];
extern char lbl_1_data_DD5[11];
extern char lbl_1_data_DE0[11];
extern char lbl_1_data_DEB[11];
extern char lbl_1_data_DF6[11];
extern char lbl_1_data_E01[11];
extern char lbl_1_data_E0C[11];
extern char lbl_1_data_E17[11];
extern char lbl_1_data_E22[11];
extern char lbl_1_data_E2D[11];
extern char lbl_1_data_E38[11];
extern char lbl_1_data_E43[11];
extern char lbl_1_data_E4E[11];
extern char lbl_1_data_E59[11];
extern char lbl_1_data_E64[11];
extern char lbl_1_data_E6F[11];
extern char lbl_1_data_E7A[11];
extern char lbl_1_data_E85[11];
extern char lbl_1_data_E90[11];
extern char lbl_1_data_E9B[11];
extern char lbl_1_data_EA6[11];
extern char lbl_1_data_EB1[11];
extern char lbl_1_data_EBC[11];
extern char lbl_1_data_EC7[11];
extern char lbl_1_data_ED2[11];
extern char lbl_1_data_EDD[11];
extern char lbl_1_data_EE8[11];
extern char lbl_1_data_EF3[11];
extern char lbl_1_data_EFE[11];
extern char lbl_1_data_F09[11];
extern char lbl_1_data_F14[11];
extern char lbl_1_data_F1F[11];
extern char lbl_1_data_F2A[11];
extern char lbl_1_data_F35[11];
extern char lbl_1_data_F40[11];
extern char lbl_1_data_F4B[11];
extern char lbl_1_data_F56[11];
extern char lbl_1_data_F61[11];
extern char lbl_1_data_F6C[11];
extern char lbl_1_data_F77[11];
extern char lbl_1_data_F82[11];
extern char lbl_1_data_F8D[11];
extern char lbl_1_data_F98[11];
extern char lbl_1_data_FA3[11];
extern char lbl_1_data_FAE[11];
extern char lbl_1_data_FB9[11];
extern char lbl_1_data_FC4[11];
extern char lbl_1_data_FCF[11];
extern char lbl_1_data_FDA[11];
extern char lbl_1_data_FE5[11];
extern char lbl_1_data_FF0[11];
extern char lbl_1_data_FFB[11];
extern char lbl_1_data_1006[11];
extern char lbl_1_data_1011[11];
extern char lbl_1_data_101C[11];
extern char lbl_1_data_1027[11];
extern char lbl_1_data_1032[11];
extern char lbl_1_data_103D[11];
extern char lbl_1_data_1048[11];
extern char lbl_1_data_1053[11];
extern char lbl_1_data_105E[11];
extern char lbl_1_data_1069[11];
extern u8 lbl_1_data_1074[784];
extern char lbl_1_data_1384[40];
extern char lbl_1_data_13AC[29];
extern u8 lbl_1_data_13C9[31];
extern char lbl_1_data_13E8[56];
extern u8 lbl_1_data_1420[16];
extern u8 lbl_1_data_1430[16];
extern u8 lbl_1_data_1440;
extern u8 lbl_1_data_1441;
extern u8 lbl_1_data_1442;
extern u8 lbl_1_data_1443;
extern char lbl_1_data_1444[21];
extern char lbl_1_data_1459[26];
extern char lbl_1_data_1473[27];
extern u8 lbl_1_data_148E[34];
extern u8 lbl_1_data_14B0[16];
extern u32 lbl_1_data_14C0[3];
extern u8 lbl_1_data_14CC;
extern u8 lbl_1_data_14CD;
extern u8 lbl_1_data_14CE;
extern u8 lbl_1_data_14CF[30];
extern char lbl_1_data_14ED[26];
extern char lbl_1_data_1507[33];
extern u8 lbl_1_data_1528[16];
extern u8 lbl_1_data_1538[104];
extern u8 lbl_1_data_15A0;
extern u8 lbl_1_data_15A2[78];

/* ===== Prototypes, address order ===== */

void *fn_1_BB8(void *thisP, s16 del); /* 0xBB8 size 0x64: destructor */
void fn_1_DB8(void); /* 0xDB8 */
void *fn_1_10BC(void *thisP, s16 del); /* 0x10BC size 0x94: destructor */
void *fn_1_1150(void *thisP, s16 del); /* 0x1150 size 0x8C: destructor */
void *fn_1_1458(void *thisP, s16 del); /* 0x1458 size 0x5C: destructor */
void *fn_1_14B4(void *thisP, s16 del); /* 0x14B4 size 0x84: destructor */
f32 SecToFramesF32(f32 sec); /* 0x1B30 */
s32 SecToFrames(s32 sec); /* 0x1B44 */
s32 MinToFrames(s32 min); /* 0x1B4C */
void *fn_1_1B58(void *thisP, s16 del); /* 0x1B58 size 0x94: destructor */
void *fn_1_1BEC(void *thisP, s16 del); /* 0x1BEC size 0x8C: destructor */
void fn_1_1C78(void); /* 0x1C78 */
void fn_1_1C80(void); /* 0x1C80 */
void *fn_1_1C88(void *thisP, s16 del); /* 0x1C88 size 0x6C: destructor */
struct M783Ai_s *fn_1_1E08(struct M783Ai_s *thisP, struct M783Actor_s *actor);
void *fn_1_1EB0(void *thisP, s16 del); /* 0x1EB0 size 0x6C: destructor */
void *fn_1_25EC(void *thisP, s16 del); /* 0x25EC size 0x58: destructor */
void fn_1_2644(void); /* 0x2644 */
void *fn_1_2648(void *thisP);
M783GAME *fn_1_2934(M783GAME *thisP, s16 del);
void *fn_1_2694(void *thisP, s16 del); /* 0x2694 size 0x68: destructor */
void *fn_1_27A8(void *thisP, s16 del); /* 0x27A8 size 0x5C: destructor */
M783GAME *fn_1_2804(M783GAME *game); /* 0x2804 */
void fn_1_2AC0(void); /* 0x2AC0 */
void fn_1_2B54(M783GAME *g);
struct M783Msg_s;
void fn_1_2AC4(M783GAME *g, struct M783Msg_s *ev);
f64 SecToFramesF(f64 sec); /* 0x2F70 */
void fn_1_2F84(void); /* 0x2F84 */
void fn_1_2F8C(void); /* 0x2F8C */
void fn_1_2F94(void); /* 0x2F94 */
void fn_1_2F9C(void); /* 0x2F9C */
void ObjectSetup(void); /* 0x2FA4 */
u8 fn_1_3A7C(struct M783World_s *w, s32 idx, Vec *a, Vec *b);
void *fn_1_3C7C(void *thisP, s16 del); /* 0x3C7C size 0x60: destructor */
void *fn_1_4A20(void *thisP, s16 del); /* 0x4A20 size 0x8C: destructor */
struct M783Point_s *fn_1_4DEC(struct M783Point_s *p);
struct M783Point_s *fn_1_4E90(struct M783Point_s *p, struct M783Point_s *src);
struct M783Point_s *fn_1_4F28(struct M783Point_s *p, Vec *pos);
void *fn_1_4F7C(void *thisP, s16 del); /* 0x4F7C size 0x54: destructor */
void fn_1_4FD0(void *obj);
void fn_1_51C4(void *a0);

struct M783Point_s *fn_1_53BC(struct M783Point_s *p, Vec *d);

void fn_1_546C(u8 *obj); /* 0x546C */
f32 fn_1_5478(struct M783Point_s *pt);
s32 fn_1_5588(s32 *obj); /* 0x5588 */
void fn_1_5820(struct M783Point_s *p);
void fn_1_5908(struct M783Point_s *p);
s32 *fn_1_5EDC(struct M783IntVec_s *v, s32 *first, s32 *last);
void fn_1_5F84(void);
void *fn_1_5FF8(void *thisP, s16 del); /* 0x5FF8 size 0x5C: destructor */
s32 *fn_1_6054(s32 *first, s32 *last, s32 *out, u32 *val);
void *fn_1_64C8(void *thisP, s16 del); /* 0x64C8 size 0x64: destructor */
struct M783Player_s *fn_1_652C(struct M783Player_s *p, s32 slot, Vec *pos);
void *fn_1_67C4(struct M783Player_s *p, s16 del);
void fn_1_6910(struct M783Player_s *p);
void fn_1_6950(struct M783Ptmf_s *f);
void fn_1_6A60(void); /* 0x6A60 */
void fn_1_6A64(struct M783Player_s *p);
void fn_1_6ADC(struct M783Player_s *p);
void fn_1_6C84(struct M783Player_s *p);
void fn_1_6D04(struct M783Player_s *p);
u8 fn_1_6F1C(s32 *obj); /* 0x6F1C */
s32 fn_1_6F30(struct M783Player_s *p);
void fn_1_6F88(struct M783Player_s *p);
void fn_1_7014(struct M783Player_s *p);
void fn_1_707C(struct M783Player_s *p);
void fn_1_7374(struct M783Player_s *p);
void fn_1_75D0(struct M783Player_s *p);
void fn_1_76D8(struct M783Player_s *p);
void fn_1_7AD0(struct M783Player_s *p);
void fn_1_7CE8(struct M783Player_s *p);
void fn_1_7D44(struct M783Player_s *p);
void fn_1_7EC8(struct M783Player_s *p);
void fn_1_7F7C(struct M783Player_s *p);
void fn_1_8038(struct M783Player_s *p, Vec *pos);
void *fn_1_8684(void *thisP, s16 del); /* 0x8684 size 0x94: destructor */
void *fn_1_8718(void *thisP, s16 del); /* 0x8718 size 0x8C: destructor */
void fn_1_87A4(struct M783Player_s *p);
void fn_1_881C(struct M783Player_s *p);
void fn_1_8910(struct M783Shadow_s *thisP, Mtx cam);
void *fn_1_8CA0(void *thisP, s16 del); /* 0x8CA0 size 0x80: destructor */
void fn_1_8D20(void *thisP, struct M783Msg_s *volatile ev);
void fn_1_91F8(void); /* 0x91F8 */
void fn_1_9468(struct M783Wrap_s *w, f32 t);
f32 fn_1_94A4(struct M783Wrap_s *w, f32 d);
void fn_1_94E0(struct M783Wrap_s *w, f32 target, f64 rate);
f32 fn_1_9554(struct M783Wrap_s *w, f32 t);
f32 fn_1_95F0(f32 *obj); /* 0x95F0 */
struct M783Wrap_s *fn_1_95F8(struct M783Wrap_s *r, f32 a, f32 b, f32 v);
f32 fn_1_975C(struct M783Wrap_s *w, f32 a, f32 b);
void fn_1_9974(void);
f64 fn_1_9BA8(f64 x);
void *fn_1_9BDC(void *thisP, s16 del); /* 0x9BDC size 0x94: destructor */
void *fn_1_9C70(void *thisP, s16 del); /* 0x9C70 size 0x8C: destructor */
void fn_1_9CFC(void); /* 0x9CFC */
void fn_1_9D04(void); /* 0x9D04 */
void fn_1_9D0C(void); /* 0x9D0C */
void fn_1_9D14(void); /* 0x9D14 */
struct M783Chain_s *fn_1_9FA4(struct M783Chain_s *thisP, s16 del);
void fn_1_A5FC(struct M783Chain_s *c);
void fn_1_A814(struct M783Chain_s *c);
void fn_1_A9C8(struct M783Chain_s *c);
void fn_1_B398(struct M783Chain_s *thisP, Mtx cam);
void fn_1_B6E4(struct M783Chain_s *thisP, Mtx cam);
void fn_1_BB80(Vec *p, Vec *out, Vec *ref, f32 radius, s32 n);
void fn_1_BDC0(struct M783Chain_s *thisP, Vec *eye, struct M783Vec_s *pts);
struct M783Seg_s *fn_1_C468(struct M783Seg_s *s, Vec *a, Vec *b, f32 len);
void *fn_1_C924(struct M783Vec_s *v, s16 del);
void *fn_1_CA1C(void *thisP, s16 del); /* 0xCA1C size 0x94: destructor */
void *fn_1_CAB0(void *thisP, s16 del); /* 0xCAB0 size 0x8C: destructor */
void *fn_1_CB3C(void *thisP, s16 del); /* 0xCB3C size 0x94: destructor */
void *fn_1_CBD0(void *thisP, s16 del); /* 0xCBD0 size 0x8C: destructor */
void **fn_1_CD14(struct M783Vec_s *v, void **it);
void fn_1_D380(struct M783Vec_s *v, u32 n, Vec *val);
void fn_1_D5B8(void);
f32 fn_1_D62C(f32 x);
void *fn_1_DB20(void *thisP, s16 del); /* 0xDB20 size 0x68: destructor */
void fn_1_E7F4(s32 *out);
void fn_1_F834(void); /* 0xF834 */
void fn_1_1150C(u16 mask, s32 charNo, Vec *pos);
void fn_1_11B04(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_11F50(s32 id, s16 pitch);
void fn_1_11F88(u16 mask);
void fn_1_120AC(u16 mask, f32 aspect);
f32 fn_1_12178(f32 y0, f32 y1, f32 *a, f32 *b);
void fn_1_1228C(f32 *a, f32 *b, f32 total, f32 m);
void fn_1_12D68(f32 val); /* 0x12D68 */
void fn_1_12DA0(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_12E7C(u32 val); /* 0x12E7C */
s32 fn_1_12E8C(void); /* 0x12E8C */
void fn_1_12E9C(s32 x);
void fn_1_12EE0(s32 y);
void fn_1_12F5C(s32 *xs, s32 nx);
void fn_1_12FA4(s32 *ys, s32 ny);
void fn_1_131B8(void);
struct M783Tree_s *fn_1_13238(struct M783Tree_s *m, s16 del); /* 0x13238 size 0x84: destructor */
void fn_1_132BC(void);
ANIMDATA *fn_1_13358(s32 id);
void fn_1_13418(void);
void fn_1_13498(void);
void fn_1_13534(s32 *ids, s32 volatile count);
ANIMDATA *fn_1_13624(s32 id);
void fn_1_13700(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
struct M783Tree_s *fn_1_13848(struct M783Tree_s *m, s16 del); /* 0x13848 size 0x7C: destructor */
struct M783TPair_s *fn_1_138C4(struct M783Tree_s *m, s32 *key);
struct M783TNode_s *fn_1_139EC(struct M783TNode_s **out, struct M783Tree_s *m, s32 *key);
void *fn_1_13F58(void *obj); /* 0x13F58 */
void *fn_1_13F60(void *m); /* 0x13F60 */
void fn_1_13F64(struct M783Tree_s *m, u8 *cmp, u8 *cmp2);
struct M783TNode_s *fn_1_13FA4(struct M783Tree_s *m, struct M783TNode_s *parent, u8 left, u8 upd, struct M783TPair_s *pair);
void *fn_1_146DC(void *thisP, s16 del); /* 0x146DC size 0x5C: destructor */
void fn_1_14738(void *m); /* 0x14738 */
void fn_1_1473C(void *m); /* 0x1473C */
void fn_1_14768(void *alloc, void *pair); /* 0x14768 */
void *fn_1_1476C(s32 size);
void fn_1_148E4(void);
s32 fn_1_14944(struct M783Ptmf3_s *p);
s32 fn_1_14974(struct M783Ptmf3_s *a, struct M783Ptmf3_s *b);
void fn_1_149B0(void);
void fn_1_149E4(void);
void fn_1_14A40(void);
struct M783Ptmf_s *fn_1_14A68(s32 off, struct M783Ptmf_s *in, struct M783Ptmf_s *out);
void *fn_1_14B0C(u32 size);
void fn_1_14F98(struct M783Look_s *look, f32 pitch, f32 yaw);
void fn_1_1505C(struct M783Look_s *look, f32 pitch);
void fn_1_152B4(struct M783Look_s *look, f32 roll);
void fn_1_15320(struct M783Look_s *look);
void fn_1_1537C(struct M783Look_s *look, Vec *x, Vec *y, Vec *z);
void fn_1_15478(struct M783Look_s *look, Vec *v);
void fn_1_154E0(struct M783Look_s *look, Vec *d);
void fn_1_155C8(struct M783Look_s *look, Vec *pos);
void fn_1_15634(struct M783Look_s *look, Vec *a, Vec *b, f32 t);
void fn_1_1572C(struct M783Look_s *e, u16 bit);
void fn_1_1576C(struct M783Look_s *look);
struct M783Solve_s *fn_1_15870(struct M783Solve_s *s, s16 del);
void *fn_1_1593C(void *thisP, s16 del); /* 0x1593C size 0x94: destructor */
void *fn_1_159D0(void *thisP, s16 del); /* 0x159D0 size 0x8C: destructor */
f32 fn_1_15A5C(struct M783Look_s *look, void *b, void *target);
void fn_1_167A8(struct M783FovBox_s *box, u16 bit);
void fn_1_16CB0(struct M783Look_s *out, struct M783Look_s *a, struct M783Look_s *b, f32 t);
struct M783BitNode_s *fn_1_16E20(struct M783BitNode_s *n, s32 v);
struct M783BitNode_s *fn_1_16E98(struct M783BitNode_s *n, struct M783BitNode_s *o);
struct M783BitNode_s *fn_1_16EDC(struct M783BitNode_s *n, Vec *p, s32 v);
struct M783BitNode_s *fn_1_16F70(struct M783BitNode_s *n, Vec *p, s32 v);
void fn_1_1700C(struct M783BitNode_s *n, struct M783BitNode_s *o);
void fn_1_17074(struct M783BitNode_s *n, struct M783BitNode_s *o);

void *fn_1_170B4(void *thisP, s16 del); /* 0x170B4 size 0x54: destructor */
void fn_1_171C8(struct M783IntVec_s *vec, s32 value);
void fn_1_17288(struct M783BitNode_s *n);
void fn_1_172A8(struct M783BitNode_s *p);
void fn_1_172E4(M783BITA *obj, u32 val); /* 0x172E4 */
void fn_1_172F4(M783BITA *obj); /* 0x172F4 */
void fn_1_17308(M783BITA *obj); /* 0x17308 */
void fn_1_1731C(M783BITA *obj); /* 0x1731C */
void fn_1_17330(M783BITA *obj); /* 0x17330 */
struct M783CamMotion_s *fn_1_17344(struct M783CamMotion_s *thisP, s32 dataNum, u16 bit);
struct M783CamMotion_s *fn_1_173DC(struct M783CamMotion_s *thisP, s16 del); /* 0x173DC size 0x90: destructor */
void fn_1_1746C(struct M783CamMotion_s *thisP, u16 bit);
void fn_1_174F8(struct M783CamMotion_s *thisP, u16 bit);
void fn_1_17554(struct M783CamMotion_s *thisP);
s32 fn_1_175A8(struct M783CamMotion_s *thisP);
f32 fn_1_175DC(struct M783CamMotion_s *thisP);
void fn_1_17654(struct M783CamMotion_s *thisP);
void fn_1_176B4(void); /* 0x176B4 */
void fn_1_176BC(void); /* 0x176BC */
struct M783ModelRec_s *fn_1_176C4(struct M783ModelRec_s *thisP, s16 del); /* 0x176C4 size 0x58: destructor */
struct M783CharModel_s *fn_1_1771C(struct M783CharModel_s *c, s32 id, s32 arg);
void *fn_1_177A8(struct M783CharMotVec_s *v, s16 del); /* 0x177A8 size 0x60: destructor */
void *fn_1_17808(struct M783CharMotVec_s *v, s16 del); /* 0x17808 size 0x58: destructor */
struct M783CharModel_s *fn_1_17860(struct M783CharModel_s *c);
struct M783CharModel_s *fn_1_178B8(struct M783CharModel_s *c, s16 del); /* 0x178B8 size 0x114: destructor */
void fn_1_179CC(struct M783CharModel_s *c, s16 del, s32 id);
void fn_1_17A10(struct M783CharModel_s *c, u32 key);


void fn_1_17C28(struct M783CharModel_s *c, u32 key, f32 a, f32 b, s32 flags);
void fn_1_17D18(struct M783CharModel_s *c, u32 key, u16 attr);
void fn_1_17D54(struct M783CharModel_s *c, f32 time);
f32 fn_1_17D90(struct M783CharModel_s *c);
f32 fn_1_17DFC(struct M783CharModel_s *c);
u8 fn_1_17E30(struct M783CharModel_s *c);
s32 fn_1_17E74(struct M783CharModel_s *c);
void fn_1_17EB0(struct M783CharModel_s *c, u32 key);
void fn_1_17F04(struct M783CharModel_s *c);
void fn_1_17F4C(struct M783CharModel_s *c);
u32 fn_1_17F94(s32 *obj, s32 val); /* 0x17F94 */

void fn_1_1813C(struct M783MotEnt_s *it, struct M783MotEnt_s *last, struct M783KillFn_s *f);

void *fn_1_187EC(void *thisP, s16 del); /* 0x187EC size 0x8C: destructor */
void fn_1_18878(struct M783CharMotVec_s *v);
void fn_1_188D4(void); /* 0x188D4 */
void fn_1_188D8(void); /* 0x188D8 */
void fn_1_18944(struct M783Look_s *d, struct M783Look_s *s);
struct M783EvHub_s *fn_1_189A4(struct M783EvHub_s *a0);
void *fn_1_18A5C(void *thisP, s16 del); /* 0x18A5C size 0x68: destructor */
void *fn_1_18AC4(void *thisP, s16 del); /* 0x18AC4 size 0x60: destructor */
void *fn_1_18B24(void *thisP, s16 del); /* 0x18B24 size 0x58: destructor */
struct M783EvMap_s *fn_1_18B7C(struct M783EvMap_s *m, s16 del); /* 0x18B7C size 0x84: destructor */
struct M783EvHub_s *fn_1_18C00(struct M783EvHub_s *h, s16 del);
struct M783EvPair_s *fn_1_18F0C(struct M783EvPair_s *p, s16 del); /* 0x18F0C size 0x94: destructor */
void fn_1_18FA0(struct M783EvMap_s *m, struct M783Functor_s *f);
void *fn_1_19030(void *self);
void fn_1_194E0(struct M783EvMsg_s *msg, f32 delay);
void fn_1_19864(void *f, s32 key);
struct M783EvMap_s *fn_1_19E34(struct M783EvMap_s *m, s16 del); /* 0x19E34 size 0x7C: destructor */
struct M783Tree_s *fn_1_19EB0(struct M783Tree_s *m, s16 del); /* 0x19EB0 size 0x7C: destructor */
void fn_1_1A18C(struct M783EvMap_s *m, struct M783EvNode_s *n);
void *fn_1_1A954(void *obj); /* 0x1A954 */
void *fn_1_1A95C(void *m); /* 0x1A95C */
void *fn_1_1A960(void *obj); /* 0x1A960 */
void *fn_1_1A968(void *p); /* 0x1A968 */
void fn_1_1AAC0(struct M783Tree_s *m, u8 *cmp, u8 *cmp2);
void fn_1_1BCCC(u32 *obj, u32 val); /* 0x1BCCC */
void *fn_1_1CCD8(void *thisP, s16 del); /* 0x1CCD8 size 0x5C: destructor */
struct M783Functor_s *fn_1_1CD34(struct M783Functor_s *f, s16 del); /* 0x1CD34 size 0x58: destructor */
void fn_1_1CDA4(void *m); /* 0x1CDA4 */
void fn_1_1CDA8(void *m); /* 0x1CDA8 */
void *fn_1_1CDAC(void *p); /* 0x1CDAC */
void *fn_1_1CDB0(void *p); /* 0x1CDB0 */
void *fn_1_1CDB4(void *p); /* 0x1CDB4 */
void fn_1_1CDE0(void *m, void *p); /* 0x1CDE0 */
void fn_1_1D094(struct M783PQ_s *q, struct M783QEnt_s *first, struct M783QEnt_s *last, u8 *a);
void *fn_1_1DA30(struct M783PQ_s *v, u8 *volatile cmp, struct M783PQ_s *src);
void fn_1_1DD60(struct M783QEnt_s *first, struct M783QEnt_s *last, u8 *cmp);
s32 fn_1_1DFD4(s32 a, s32 b); /* 0x1DFD4 */
void *fn_1_1E09C(struct M783LNode_s *n, s16 del); /* 0x1E09C size 0x58: destructor */
void *fn_1_1E160(struct M783Reg_s *thisP);
struct M783Tree_s *fn_1_1E1EC(struct M783Tree_s *m, s16 del); /* 0x1E1EC size 0x84: destructor */
void fn_1_1E584(void *volatile obj);
void fn_1_1E5B8(struct M783Reg_s *reg, struct M783TPair_s *pair);
void *fn_1_1EAE4(s32 volatile key);
s32 fn_1_1EB70(s32 volatile key);
void fn_1_1EC64(s32 key, struct M783IntVec_s *out);
struct M783Tree_s *fn_1_1ED94(struct M783Tree_s *m, s16 del); /* 0x1ED94 size 0x7C: destructor */
struct M783Tree_s *fn_1_1EE10(struct M783Tree_s *m, s16 del); /* 0x1EE10 size 0x84: destructor */
struct M783Tree_s *fn_1_1EE94(struct M783Tree_s *m, s16 del); /* 0x1EE94 size 0x7C: destructor */
void *fn_1_1F7F4(void *obj); /* 0x1F7F4 */
void *fn_1_1F7FC(void *m); /* 0x1F7FC */
void fn_1_1F954(struct M783Tree_s *m, u8 *cmp, u8 *cmp2);
void *fn_1_1FDF4(void *obj); /* 0x1FDF4 */
void *fn_1_1FDFC(void *m); /* 0x1FDFC */
void fn_1_1FF54(struct M783Tree_s *m, u8 *cmp, u8 *cmp2);
void *fn_1_203A0(void *thisP, s16 del); /* 0x203A0 size 0x5C: destructor */
void fn_1_203FC(struct M783LNode_s *list, void (*fn)(void *obj));
void *fn_1_204EC(struct M783LNode_s *n, s16 del); /* 0x204EC size 0x58: destructor */
void fn_1_20544(void *m); /* 0x20544 */
void fn_1_20548(void *m); /* 0x20548 */
void fn_1_2054C(void *m); /* 0x2054C */
void fn_1_20550(void *m); /* 0x20550 */
void fn_1_2057C(void *m, void *p); /* 0x2057C */
void fn_1_205A8(void *m, void *p); /* 0x205A8 */
void *fn_1_20600(void *thisP, s16 del); /* 0x20600 size 0x74: destructor */
void fn_1_206B8(void **obj); /* 0x206B8 */
void fn_1_20728(struct M783LNode_s *n);
void fn_1_2074C(struct M783LNode_s *thisP, struct M783LNode_s *pos);
void fn_1_207AC(struct M783LNode_s *list, struct M783LNode_s *other);
void fn_1_20834(struct M783LNode_s *thisP, u8 (*cmp)(struct M783Lsn_s *, struct M783Lsn_s *));
struct M783Lsn_s *fn_1_208EC(u8 (*cmp)(struct M783Lsn_s *, struct M783Lsn_s *), struct M783Lsn_s *head);
struct M783Lsn_s *fn_1_20F94(struct M783Lsn_s *a);
struct M783Lsn_s *fn_1_20FE8(u8 (*volatile cmp)(struct M783Lsn_s *, struct M783Lsn_s *), struct M783Lsn_s *a, struct M783Lsn_s *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio); /* 0x21220 */
void fn_1_212A4(struct GameShell_s *volatile shell);
void GameShell_SetNoFade(void); /* 0x2130C */
void GameShell_ObjFunc(OMOBJ *obj); /* 0x21320 */
void GameShell_IsFinal(GAMESHELL *shell); /* 0x213C4 */
void GameShell_ExitObjFunc(OMOBJ *obj); /* 0x21430 */
s32 fn_1_215A0(s32 player);
void fn_1_21930(s32 volatile record);
void WipeFadeIn(void); /* 0x219B0 */
void WipeFadeOut(void); /* 0x219DC */
void GameShell_Finish(void); /* 0x21A08 */
void fn_1_21A2C(void); /* 0x21A2C */
void GameShell_FadeOutWait(void *thread); /* 0x21A30 */
void GameShell_FadeInWait(void *thread); /* 0x21A90 */
void *fn_1_21AF0(void *thisP, s16 del); /* 0x21AF0 size 0x5C: destructor */
void fn_1_21B4C(void);
void fn_1_21BCC(void); /* 0x21BCC */
void fn_1_21BD0(struct M783ModelRec_s *thisP);
struct M783ModelRec_s *fn_1_21C4C(struct M783ModelRec_s *thisP, void *volatile data);
s32 fn_1_21E68(s32 kind);
struct M783ModelRec_s *fn_1_21ED4(struct M783ModelRec_s *thisP, s32 charNo, s32 kind);
struct M783ModelRec_s *fn_1_21FE8(struct M783ModelRec_s *thisP, struct M783ModelRec_s *volatile src);
struct M783ModelRec_s *fn_1_22098(struct M783ModelRec_s *thisP, struct M783ModelRec_s *src);

u32 fn_1_22204(struct M783ModelRec_s *thisP);
void fn_1_22238(struct M783ModelRec_s *thisP, f32 *src);
Vec *fn_1_222FC(struct M783ModelRec_s *thisP, Vec *v);
void fn_1_22344(struct M783ModelRec_s *thisP, Vec *v);
Vec *fn_1_2238C(struct M783ModelRec_s *thisP, Vec *v);
f32 fn_1_22424(struct M783ModelRec_s *thisP);
void fn_1_22460(struct M783ModelRec_s *thisP, Vec *v);
void fn_1_224A8(struct M783ModelRec_s *thisP, f32 s);
void fn_1_224F0(struct M783ModelRec_s *thisP, f32 lvl);
u8 fn_1_22598(struct M783ModelRec_s *thisP, u16 bit);
void fn_1_225E4(struct M783ModelRec_s *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_22690(struct M783ModelRec_s *thisP, Vec *v);
Mtx *fn_1_226F4(struct M783ModelRec_s *thisP);
void fn_1_22714(struct M783ModelRec_s *thisP, Mtx src);
void fn_1_2277C(struct M783ModelRec_s *thisP, char *objName, Mtx mtx);
void *fn_1_227C0(struct M783ModelRec_s *thisP, const char *name);
void fn_1_2280C(struct M783ModelRec_s *thisP, struct M783Vec_s *out);
void fn_1_228B8(struct M783ModelRec_s *thisP, struct M783Vec_s *out, char *name);
void *fn_1_22950(struct M783Vec_s *thisP, s16 del); /* 0x22950 size 0x94: destructor */
void *fn_1_229E4(struct M783Vec_s *thisP, s16 del); /* 0x229E4 size 0x8C: destructor */
void fn_1_22A70(struct M783ModelRec_s *thisP, struct M783Vec_s *out, struct M783Vec_s *names);
void fn_1_22BEC(struct M783ModelRec_s *thisP);
void fn_1_22C1C(struct M783ModelRec_s *thisP, char *objName);
void fn_1_22C80(struct M783ModelRec_s *thisP, char *objName);
void fn_1_22CE4(struct M783ModelRec_s *thisP);
void fn_1_22D14(struct M783ModelRec_s *thisP);
void fn_1_22D44(struct M783ModelRec_s *thisP, char *objName);
void fn_1_22D7C(struct M783ModelRec_s *thisP);
void fn_1_22DAC(struct M783ModelRec_s *thisP, char *objName);
void fn_1_22E70(struct M783ModelRec_s *thisP, char *objName);
void fn_1_22ED0(struct M783ModelRec_s *thisP, char *objName);
void fn_1_22F64(struct M783ModelRec_s *thisP, char *objName);
void fn_1_23080(struct M783ModelRec_s *thisP, f32 t);
void fn_1_230B8(struct M783ModelRec_s *thisP, f32 t);
void fn_1_230F0(struct M783ModelRec_s *thisP, f32 start, f32 end);
f32 fn_1_23168(struct M783ModelRec_s *thisP);
f32 fn_1_231EC(struct M783ModelRec_s *thisP);
f32 fn_1_23220(struct M783ModelRec_s *thisP);
f32 fn_1_23254(struct M783ModelRec_s *thisP);
f32 fn_1_23288(struct M783ModelRec_s *thisP);
f32 fn_1_232BC(struct M783ModelRec_s *thisP);
void fn_1_232F0(struct M783ModelRec_s *thisP, f32 speed, u8 inFrames);
void fn_1_233F8(struct M783ModelRec_s *thisP, f32 speed, u8 inFrames);
s32 fn_1_23500(struct M783ModelRec_s *thisP);
u8 fn_1_23628(struct M783ModelRec_s *thisP);
void fn_1_2369C(struct M783ModelRec_s *thisP);
void fn_1_236CC(struct M783ModelRec_s *thisP, char *objName, u32 forceAttr);
void fn_1_2370C(struct M783ModelRec_s *thisP, char *objName, s16 hookModel);
void fn_1_2374C(struct M783ModelRec_s *thisP);
void fn_1_2377C(struct M783ModelRec_s *thisP, char *objName, s16 dst);
void fn_1_237D0(void); /* 0x237D0 */
void fn_1_237E4(void); /* 0x237E4 */
void fn_1_2386C(struct M783MT_s *r, u32 *key, u32 len);
u32 fn_1_23A30(struct M783MT_s *r);
f32 fn_1_23F18(struct M783MT_s *r);
f32 fn_1_240DC(struct M783MT_s *r);
f32 fn_1_24628(struct M783MT_s *r);
void fn_1_247F8(struct M783Plane_s *pl, Vec *a, Vec *b, Vec *volatile c);
struct M783PlayerChr_s *fn_1_248D8(struct M783PlayerChr_s *p, s32 slot, s32 arg);
void *fn_1_24940(void *thisP, s16 del); /* 0x24940 size 0x58: destructor */
void fn_1_24998(s32 *obj, s32 val); /* 0x24998 */
s32 fn_1_249A0(struct M783Chr_s *p);
s32 fn_1_24A08(struct M783Chr_s *chr);
s32 fn_1_24A24(struct M783Chr_s *p);
s32 fn_1_24A6C(struct M783Chr_s *chr);
void fn_1_24A88(s32 *self, s32 type, s32 time);
s32 fn_1_24B58(void);
s32 fn_1_24D10(struct M783Chr_s *p);
s32 fn_1_24DC0(struct M783Chr_s *p);
s32 fn_1_24E70(struct M783Chr_s *p);
f32 fn_1_24F20(struct M783Chr_s *p);
f32 fn_1_24FE8(struct M783Chr_s *p);
f32 fn_1_250B0(struct M783Chr_s *p);
f32 fn_1_25178(struct M783Chr_s *p);
f32 fn_1_25240(struct M783Chr_s *p);
f32 fn_1_25308(struct M783Chr_s *p);
s32 fn_1_253D0(struct M783Chr_s *p);
s32 fn_1_2547C(struct M783Chr_s *p);
s32 fn_1_25528(struct M783Chr_s *p);
s32 fn_1_255D4(struct M783Chr_s *p);
s32 fn_1_25680(struct M783Chr_s *p);
f32 fn_1_2572C(s32 *o);
void fn_1_2577C(u8 val); /* 0x2577C */
s32 fn_1_257BC(void);
f32 fn_1_25840(void);
void fn_1_258F0(void);

/* ===== Definitions ===== */

void fn_1_DB8(void)
{
}

f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}

#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

s32 MinToFrames(s32 min)
{
    return min * 60 * 60;
}

asm void fn_1_1C78(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_71C
}

asm void fn_1_1C80(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1F0
}

void fn_1_2644(void)
{
}

void fn_1_2AC0(void)
{
}

f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

asm void fn_1_2F84(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_2B54
}

asm void fn_1_2F8C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_2934
}

asm void fn_1_2F94(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_2AC4
}

asm void fn_1_2F9C(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_2934
}

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    M783GAME *game = OpNew(0x370);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_2804(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

void fn_1_546C(u8 *obj)
{
    obj[0xC] = 0;
}

s32 fn_1_5588(s32 *obj)
{
    return obj[4];
}

void fn_1_6A60(void)
{
}

u8 fn_1_6F1C(s32 *obj)
{
    return obj[0xF] == 0;
}

void fn_1_91F8(void)
{
}

f32 fn_1_95F0(f32 *obj)
{
    return obj[3];
}

asm void fn_1_9CFC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_91F8
}

asm void fn_1_9D04(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_8CA0
}

asm void fn_1_9D0C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_6910
}

asm void fn_1_9D14(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_67C4
}

void fn_1_F834(void)
{
}

void fn_1_12D68(f32 val)
{
    lbl_1_data_698 = val;
}

void fn_1_12E7C(u32 val)
{
    lbl_1_data_694 = val;
}

s32 fn_1_12E8C(void)
{
    return lbl_1_data_694;
}

void *fn_1_13F58(void *obj)
{
    return (u8 *)obj + 4;
}

void *fn_1_13F60(void *m)
{
    return m;
}

void fn_1_14738(void *m)
{
}

void fn_1_1473C(void *m)
{
}

void fn_1_14768(void *alloc, void *pair)
{
}

void fn_1_172E4(M783BITA *obj, u32 val)
{
    obj->value = val;
}

void fn_1_172F4(M783BITA *obj)
{
    obj->flagA = 0;
}

void fn_1_17308(M783BITA *obj)
{
    obj->flagA = 1;
}

void fn_1_1731C(M783BITA *obj)
{
    obj->flagB = 0;
}

void fn_1_17330(M783BITA *obj)
{
    obj->flagB = 1;
}

asm void fn_1_176B4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_17654
}

asm void fn_1_176BC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_173DC
}

u32 fn_1_17F94(s32 *obj, s32 val)
{
    return *obj == val;
}

void fn_1_188D4(void)
{
}

void fn_1_188D8(void)
{
}

void fn_1_18940(void *a, void *b, s32 c)
{
}

void *fn_1_1A960(void *obj)
{
    return (u8 *)obj + 4;
}

void *fn_1_1A968(void *p)
{
    return p;
}

void fn_1_1CDA4(void *m)
{
}

void fn_1_1CDA8(void *m)
{
}

void *fn_1_1CDAC(void *p)
{
    return p;
}

void *fn_1_1CDB0(void *p)
{
    return p;
}

void *fn_1_1CDB4(void *p)
{
    return p;
}

void fn_1_1CDE0(void *m, void *p)
{
}

void *fn_1_1F7F4(void *obj)
{
    return (u8 *)obj + 4;
}

void *fn_1_1F7FC(void *m)
{
    return m;
}

void *fn_1_1FDF4(void *obj)
{
    return (u8 *)obj + 4;
}

void *fn_1_1FDFC(void *m)
{
    return m;
}

void fn_1_20544(void *m)
{
}

void fn_1_20548(void *m)
{
}

void fn_1_2054C(void *m)
{
}

void fn_1_20550(void *m)
{
}

void fn_1_2057C(void *m, void *p)
{
}

void fn_1_205A8(void *m, void *p)
{
}

void fn_1_206B8(void **obj)
{
    obj[0] = obj;
    obj[1] = obj;
}

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __GameShell_Start {
struct OMOBJ;
struct OMOBJMAN;
extern "C" u8 lbl_1_bss_FC;
class MinigameCore {
public:
    virtual ~MinigameCore();
    virtual void setupObjects(OMOBJMAN *manager) = 0;
    virtual void updateGame();
    virtual void finishGame() = 0;
    s32 winners[4];
    u32 pad14[4];
    s32 returnHistory;
    s32 messageId;
    s32 messageFrames;
    s32 decrementMessageFrames()
    {
        s32 expired = 0;
        if (messageFrames > 0) {
            if ((messageFrames -= 1) == 0) {
                expired = 1;
            }
        }
        return expired;
    }
    s32 returnLevel() { if (lbl_1_bss_FC == 0) { return 1; } return returnHistory; }
};
extern "C" OMOBJMAN *omInitObjMan(s16 objMax, int prio);
extern "C" void omGameSysInit(OMOBJMAN *manager);
extern "C" OMOBJ *omAddObjEx(OMOBJMAN *manager, s16 prio, u16 modelCount, u16 motionCount, s16 group, void (*callback)(OMOBJ *));
extern "C" void GameShell_ObjFunc(OMOBJ *object);
extern "C" void GameShell_Start(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, GameShell_ObjFunc);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
}

static GAMESHELL *H_ShellGet(void)
{
    return ShellInst;
}
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (ShellNoFade == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = H_ShellGet();

        GameShell_IsFinal(shell);
    }
}

#pragma cplusplus on
extern "C" void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell;
    GAMESHELL *del;
    s32 done;
    s32 ret;
    GAMESHELL *s = ShellInst;

    shell = s;
    if (WipeCheckEnd()) {
        ((GameShellV *)shell)->update();
        done = 0;
        if (shell->mode > 0 && --shell->mode == 0) {
            done = 1;
        }
        (void)done; // MATCH HACK
        return;
    }
    ((GameShellV *)shell)->onExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellV *)del)->vdtor(1);
    }
    CharModelKill(-1);
    if (ShellExitNormal == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset

#pragma dont_inline on
void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}

void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}

void GameShell_Finish(void)
{
    ShellExitNormal = 1;
    omSysExitReq = 1;
}
#pragma dont_inline reset

void fn_1_21A2C(void)
{
}

void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

void fn_1_21BCC(void)
{
}

void fn_1_237D0(void)
{
    lbl_1_bss_198 = 1;
}

void fn_1_237E4(void)
{
    lbl_1_bss_199[0] = 1;
}

void fn_1_24998(s32 *obj, s32 val)
{
    *obj = val;
}

void fn_1_2577C(u8 val)
{
    lbl_1_data_15A0 = val;
}


/* ===== Heap (operator new / delete), job r1p1 ===== */

#pragma dont_inline on
extern void *fn_1_14ED8(OPHEAP *h, u32 n);
extern void fn_1_14D38(OPHEAP *h, void *p);
extern OPHEAP *fn_1_14CE8(void *mem, s32 size);
extern void fn_1_147F0(void);
extern void fn_1_14E1C(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_14E60(OPHEAP *h, void *base, s32 size);
extern void *fn_1_14C54(OPHEAP *h, HEAPBLK *blk, s32 size);
extern HEAPBLK *fn_1_14F40(OPHEAP *h, s32 size);

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_168 == 0) {
        fn_1_147F0();
    }
    p = fn_1_14ED8(lbl_1_bss_168, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_718, lbl_1_data_724, 0x20);
    return p;
}

/* operator new[]: same body as OpNew. */
void *fn_1_14B0C(u32 size)
{
    void *p;

    if (lbl_1_bss_168 == 0) {
        fn_1_147F0();
    }
    p = fn_1_14ED8(lbl_1_bss_168, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_718, lbl_1_data_724, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_168 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_72C, lbl_1_data_724, 0x26);
    fn_1_14D38(lbl_1_bss_168, ptr);
}

/* operator delete[]: same body as OpDelete. */
void fn_1_14BF0(void *ptr)
{
    lbl_1_bss_168 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_72C, lbl_1_data_724, 0x26);
    fn_1_14D38(lbl_1_bss_168, ptr);
}

void fn_1_147F0(void)
{
    if (lbl_1_bss_168 == 0) {
        s32 size = lbl_1_rodata_1B0;
        void *mem;

        switch (lbl_1_rodata_710) {
            case 0:
                mem = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
                break;
            case 1:
            default:
                mem = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
                break;
        }
        {
            void *m2;
            void *m1;

            m1 = mem;
            m2 = m1;
            lbl_1_bss_168 = fn_1_14CE8(m2, size);
        }
    }
}

OPHEAP *fn_1_14CE8(void *volatile mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_14E60(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_14D38(OPHEAP *h, void *p)
{
    HEAPBLK *b0;
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;

    if (p == 0) {
        return;
    }
    b0 = (HEAPBLK *)((u8 *)p - 0x20);
    blk = b0;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_14E1C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_14E1C(h, blk);
    }
}

void fn_1_14E1C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_14E60(OPHEAP *h, void *base0, s32 size)
{
    void *volatile base = base0;
    HEAPBLK *volatile blk = (HEAPBLK *)(((u32)base + 0x1F) & ~0x1F);

    size -= (u32)blk - (u32)base;
    size &= ~0x1F;
    h->freeHead = blk;
    h->count = 1;
    h->last = blk;
    blk->prev = blk;
    blk->next = blk;
    blk->size = size;
    blk->nextFree = NULL;
}

void *fn_1_14ED8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_14C54(h, fn_1_14F40(h, n), n);
}

void *fn_1_14C54(OPHEAP *h, HEAPBLK *blk, s32 size)
{
    s32 rem;
    HEAPBLK *nb;

    if (blk == 0) {
        return NULL;
    }
    rem = blk->size - size;
    if (rem < 0x20) {
        blk->size = -blk->size;
        return (u8 *)blk + 0x20;
    }
    nb = (HEAPBLK *)((u8 *)blk + size);
    nb->prev = blk->prev;
    nb->next = blk;
    blk->prev->next = nb;
    blk->prev = nb;
    blk->size = -size;
    nb->size = rem;
    nb->nextFree = h->freeHead;
    h->freeHead = nb;
    h->count++;
    return (u8 *)blk + 0x20;
}

HEAPBLK *fn_1_14F40(OPHEAP *h, s32 size)
{
    HEAPBLK **link = &h->freeHead;

    while (*link != 0) {
        HEAPBLK *b = *link;

        if ((u32)b->size >= (u32)size) {
            *link = b->nextFree;
            return b;
        }
        link = &b->nextFree;
    }
    return NULL;
}
#pragma dont_inline reset

/* ===== Event hub listener set, functor and small class destructors (job r1p1) ===== */

/* Circular list node at +0 of every registered object. */
typedef struct M783LNode_s {
    /* 0x0 */ struct M783LNode_s *next;
    /* 0x4 */ struct M783LNode_s *prev;
} LNODE;

/* Functor (listener); only the vtable pointer is used here. */
typedef struct M783Functor_s {
    /* 0x0 */ void *vtbl;
} M783FUNCTOR;

/* std::set<M783FUNCTOR *> node (0x10 bytes); bit 0 of parent is the colour. */
typedef struct M783FnNode_s {
    /* 0x0 */ struct M783FnNode_s *left;
    /* 0x4 */ struct M783FnNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M783FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. */
typedef struct M783FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M783EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

typedef struct M783EvNode_s {
    /* 0x0 */ struct M783EvNode_s *left;
    /* 0x4 */ struct M783EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M783EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* The event hub (0x28 bytes, singleton lbl_1_bss_180). */
typedef struct M783EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ u8 queue[0xC];
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M783EVHUB;

/* Base of every engine object: list node, vtable (+8 dtor) and type key. */
typedef struct M783Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M783OBJ;

/* View object with a listener functor as secondary base at +0x10. */
typedef struct M783ViewObj_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783FUNCTOR fn;
} M783VIEWOBJ;

/* Small vector of ints. */
typedef struct M783IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M783INTVEC;

#pragma dont_inline on
extern void fn_1_1A0D4(void *itp);
extern u8 fn_1_19F2C(FNSET *s, M783FUNCTOR **key);
extern void fn_1_1BCE0(FNSET *s, FNNODE **it);
extern void fn_1_1BE1C(FNNODE *z, FNNODE *root);
extern FNNODE **fn_1_1B1E0(FNNODE **out, FNSET *s, M783FUNCTOR **key);
extern void *fn_1_206C4(LNODE *n, s16 del);
extern void *fn_1_1E0F4(void *obj, s16 del);
extern void *fn_1_19778(void *p, s16 del);

#pragma dont_inline off
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

static u8 FnLessR(u8 *self, M783FUNCTOR **a, M783FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B1E0 {
extern "C" __iterator fn_1_1B1E0(__ptr_set *self, const u32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__ptr_set::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__ptr_set::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BCE0 {
extern "C" void fn_1_1BE1C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1BCE0(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1BE1C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#define RB_PAR(n) ((FNNODE *)((n)->parent & ~1u))
#define RB_RED(n) (((n)->parent & 1) != 0)
#define RB_SETPAR(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))
#define RB_SETRED(n) ((n)->parent |= 1)
#define RB_SETBLK(n) ((n)->parent &= ~1u)

/* Left rotation around xp (w = xp->right). */
#define RB_ROTL(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPAR((w)->left, xp); \
    } \
    RB_SETPAR(w, RB_PAR(xp)); \
    if ((xp) == RB_PAR(xp)->left) { \
        RB_PAR(xp)->left = (w); \
    } else { \
        RB_PAR(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPAR(xp, w);

/* Right rotation around xp (w = xp->left). */
#define RB_ROTR(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPAR((w)->right, xp); \
    } \
    RB_SETPAR(w, RB_PAR(xp)); \
    if ((xp) == RB_PAR(xp)->right) { \
        RB_PAR(xp)->right = (w); \
    } else { \
        RB_PAR(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPAR(xp, w);

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BE1C {
extern "C" void fn_1_1BE1C(__node_base *removed, __node_base *root)
{
    __node_base *moved = removed;
    if (removed->left && removed->right) __increment(const_cast<const __node_base *&>(moved));
    __node_base *child = moved->left ? moved->left : moved->right;
    __node_base *parent = moved->parent;
    if (child) child->parent = parent;
    bool left;
    if (moved == moved->parent->left) {
        moved->parent->left = child;
        left = true;
    }
    else {
        moved->parent->right = child;
        left = false;
    }
    bool repair = moved->color() == black;
    if (moved != removed) {
        moved->parent = removed->parent;
        if (removed == moved->parent->left) moved->parent->left = moved;
        else moved->parent->right = moved;
        moved->left = removed->left;
        if (moved->left) moved->left->parent = moved;
        else parent = moved;
        moved->right = removed->right;
        if (moved->right) moved->right->parent = moved;
        else parent = moved;
        moved->set_color(removed->color());
        if (root == removed) root = moved;
    } else if (!child && removed == root) repair = false;
    if (repair) {
        while (child != root && (!child || child->color() == black)) {
            if (left) {
                __node_base *sibling = parent->right;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_left(parent, root);
                    sibling = parent->right;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->right || sibling->right->color() == black) {
                        sibling->left->set_color(black);
                        sibling->set_color(red);
                        __rotate_right(sibling, root);
                        sibling = parent->right;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->right->set_color(black);
                    __rotate_left(parent, root);
                    child = root;
                }
            } else {
                __node_base *sibling = parent->left;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_right(parent, root);
                    sibling = parent->left;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->left || sibling->left->color() == black) {
                        sibling->right->set_color(black);
                        sibling->set_color(red);
                        __rotate_left(sibling, root);
                        sibling = parent->left;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->left->set_color(black);
                    __rotate_right(parent, root);
                    child = root;
                }
            }
        }
        if (child) child->set_color(black);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

u8 fn_1_19F2C(FNSET *s, M783FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1B1E0(&tmp, s, key);
    it = tmp;
    rp = &s->root;
    rp2 = rp;
    end = (FNNODE *)rp2;
    if (it == end) {
        return 0;
    }
    {
        FNNODE *x = it;
        FNNODE **px = &x;

        fn_1_1BCE0(s, px);
    }
    return 1;
}

#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
void fn_1_1A0D4(void *itp)
{
    if ((*IT)->right != 0) {
        FNNODE *x = (*IT)->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *IT = y;
    } else {
        u32 *pp;
        u32 *pq;
        u32 *pp2;
        FNNODE *h;
        FNNODE *a;
        FNNODE *b;
        FNNODE *g;
        FNNODE *e;
        FNNODE *f;

        goto test;
    body:
        pp = &(*IT)->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *IT = b;
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        pp2 = &(*IT)->parent;
        e = (FNNODE *)(*pp2 & ~1);
        f = e;
        *IT = f;
    }
}
#undef IT

/* Functor destructor: unregisters itself from every listener set of the hub. */
void *fn_1_19778(void *p, s16 del)
{
    FNSET *s;
#define self ((M783FUNCTOR *)p)
    if (self != 0) {
        EVNODE *b0;
        EVNODE *e2;
        M783EVHUB *hub;
        M783EVHUB *tmp;

        self->vtbl = lbl_1_data_1420;
        tmp = lbl_1_bss_180;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M783FUNCTOR *fp;
            EVNODE **bp;
            EVNODE *e0;

            fp = self;
            bp = &hub->map.begin;
            b0 = *bp;
            b = b0;
            it = b;
            e0 = (EVNODE *)&hub->map.root;
            e2 = e0;
            e1 = e2;
            end = e1;
            while (it != end) {
                EVPAIR *pr = &it->pair;
                s = &pr->set;

                fn_1_19F2C(s, &fp);
                fn_1_1A0D4(&it);
            }
        }
        if (self != 0) {
            self->vtbl = lbl_1_data_1430;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

void *fn_1_206C4(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}

void *fn_1_1E0F4(void *obj, s16 del)
{
#define thisP ((M783OBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_14B0;
        if (thisP != 0) {
            fn_1_206C4((LNODE *)thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP

void *fn_1_1F0(void *obj, s16 del)
{
#define thisP ((M783VIEWOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_58;
        thisP->fn.vtbl = lbl_1_data_58 + 0x10;
        fn_1_19778(&thisP->fn, 0);
        fn_1_1E0F4(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_30 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP

void *fn_1_384(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP

void *fn_1_418(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP
#pragma dont_inline reset

/* ===== Ramp, split-view helpers (job r1p1) ===== */

/* Linear interpolation over `total + 1` steps: value moves from `from` to `to`. */
typedef struct M783Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M783RAMP;

f32 fn_1_19D8(M783RAMP *r)
{
    f32 v = r->value;

    if (r->cur <= r->total) {
        f64 num;
        f64 t;

        num = (f64)(r->cur = r->cur + 1);
        t = num / (f64)(r->total + 1);
        v = r->from * (1.0 - t) + r->to * t;
        r->value = v;
    }
    return v;
}

#pragma dont_inline on
f32 fn_1_12D78(f32 w, f32 h)
{
    return (276480.0f * w) / (307200.0f * h);
}
#pragma dont_inline off

/* Sound/listener view table (16 entries of lo, hi, aspect). */
typedef struct M783SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M783SNDVIEW;

void fn_1_F838(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M783SNDVIEW *v;
    s32 i;

    v = (M783SNDVIEW *)lbl_1_data_5C0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

extern void fn_1_12428(u16 bit, s32 x0, s32 x1, s32 y0, s32 y1);

/* Splits the 640x480 screen into a grid around the given x and y cut centers. */
void fn_1_12FEC(s32 *xs, s32 *ys, s32 volatile nx, s32 volatile ny)
{
    s32 xe[32];
    s32 ye[32];
    s32 i;
    s32 *px;
    s32 *py;
    s32 j;
    s32 k;
    s32 half;
    u16 bit;
    s32 rest;
    s32 cnt;

    half = lbl_1_data_694 / 2;
    rest = lbl_1_data_694 - half;
    px = xe;
    py = ye;
    *px++ = 0;
    for (i = 0; i < nx; i++) {
        *px++ = xs[i] - half;
        *px++ = rest + xs[i];
    }
    *px = 640;
    *py++ = 0;
    for (i = 0; i < ny; i++) {
        *py++ = ys[i] - half;
        *py++ = rest + ys[i];
    }
    *py = 480;
    bit = 1;
    cnt = 0;
    for (j = 0; j < ny + 1; j++) {
        for (k = 0; k < nx + 1; k++) {
            s32 y1;
            s32 y0;
            s32 x1;
            s32 x0;

            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];
            fn_1_12428(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}

void fn_1_12F24(s32 w, s32 h)
{
    fn_1_12FEC(&w, &h, 1, 1);
}

/* ===== Event hub: lookup, post, delayed queue (job r1p1) ===== */

/* An event: key plus two payload words. */
typedef struct M783EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M783EVMSG;

/* A queued event: due time follows the message. */
typedef struct M783QEnt_s {
    /* 0x0 */ M783EVMSG msg;
    /* 0xC */ f32 time;
} M783QENT;

/* Delayed event queue: vector<M783QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M783PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M783QENT *data;
    /* 0xC */ u8 cmp;
} M783PQ;

/* for_each functor: calls fn(element, arg). */
typedef struct M783Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M783CALLER;

extern void fn_1_1D214(M783PQ *q, M783QENT *pos, u32 n, M783QENT *val);
extern void fn_1_1DB14(M783QENT *first, M783QENT *last, u8 *cmp);
extern void fn_1_1D99C(M783PQ *q, M783QENT *ent);
extern EVNODE **fn_1_19FC8(EVNODE **out, EVMAP *m, s32 *key);
struct M783VObj_s;
extern s32 fn_1_194A0(struct M783VObj_s *f, void *arg);
extern char lbl_1_data_13E8[];

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static u8 EvLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M783QENT *a, M783QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;

/* push_heap: sifts the last element up. */
void fn_1_1DB14(M783QENT *first, M783QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M783QENT *pp;
    M783QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M783QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}

#pragma dont_inline on
void fn_1_1D99C(M783PQ *qv, M783QENT *volatile ent)
{
    M783QENT **pd = &qv->data;
    M783QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    M783QENT **pd2;
    M783QENT *last;
    M783QENT **pd3;
    M783QENT *first;

    fn_1_1D214(qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_1DB14(first, last, pc);
}

/* map<s32, set>::lower_bound-style lookup; returns end() when the key is absent. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19FC8 {
extern "C" __iterator fn_1_19FC8(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* for_each callback: calls listener->vtbl[3](listener, msg). */
typedef struct M783VObjVtbl_s {
    void *pad[3];
    void (*slot3)(void *self, void *arg);
} M783VOBJVTBL;

typedef struct M783VObj_s {
    M783VOBJVTBL *vtbl;
} M783VOBJ;

#pragma cplusplus on
class M783FunctorV {
public:
    virtual ~M783FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" s32 fn_1_194A0(M783VOBJ *volatile f, void *volatile arg)
{
    ((M783FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on

void fn_1_19B7C(s32 channel, u32 value, f32 delay);
void fn_1_198B8(s32 channel, u32 value, void *context, f32 delay);

/* ===== Camera view controller helpers (job r1p1) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M783Ptmf_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M783PTMF;

#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M783PtmfObj {};
typedef void (M783PtmfObj::*M783PTMFN)(void *);
typedef void (M783PtmfObj::*M783PTMFN0)();
#pragma cplusplus reset

/* Assigning a member function pointer copies it through a temporary. */
#define M783_SET_CB(dst, src) \
    do { \
        M783PTMF cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

/* Camera look: position, up vector, target. */
typedef struct M783Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M783LOOK;

/* Camera pose: position and orientation quaternion. */
typedef struct M783Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M783POSE;

/* Camera view controller (vtable data_48): moves one view's camera to a target pose over a ramp. */
typedef struct M783CamCtl_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783LOOK look;
    /* 0x34 */ M783PTMF state; /* per-frame state handler, called through __ptmf_scall */
    /* 0x40 */ void *extra;
    /* 0x44 */ u16 cam; /* Hu3D camera bit */
    /* 0x46 */ u8 pad46[2];
    /* 0x48 */ M783POSE pose; /* current pose */
    /* 0x64 */ M783POSE target; /* pose to move to */
    /* 0x80 */ M783RAMP ramp;
    /* 0x94 */ Mtx view;
    /* 0xC4 */ u8 trail[4];
} M783CAMCTL;

/* Projection settings of a view (fn_1_16714 defaults, fn_1_16820 reads the field of view). */
typedef struct M783Persp_s {
    /* 0x00 */ f32 f0;
    /* 0x04 */ f32 f1;
    /* 0x08 */ f32 f2;
    /* 0x0C */ f32 f3;
    /* 0x10 */ f32 f4;
    /* 0x14 */ f32 f5;
    /* 0x18 */ f32 fov; /* radians */
    /* 0x1C */ f32 f7;
    /* 0x20 */ f32 f8;
} M783PERSP;

extern M783POSE lbl_1_rodata_10[3];
extern void __ptmf_scall(void);
extern void fn_1_16B3C(M783LOOK *look, M783POSE *pose);
extern void fn_1_15424(M783LOOK *look, Mtx m);
extern void fn_1_12D0(M783CAMCTL *thisP, M783POSE *key, f32 time);
extern void fn_1_156EC(M783LOOK *look, u16 cam);

#pragma dont_inline on
/* Ramp init: `total` steps from a to b (total 0 means b right away). */
void fn_1_1AFC(M783RAMP *r, f32 a, f32 b, s32 total)
{
    r->total = total;
    r->cur = 0;
    if (total == 0) {
        r->value = b;
        r->from = b;
        r->to = b;
    } else {
        r->value = a;
        r->from = a;
        r->to = b;
    }
}

/* Member call thunk. */
asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_end
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_end:
    mtctr r12
    bctr
}

/* Enables (nonzero) or disables all 16 split views. */
void fn_1_12CE8(s32 on)
{
    u32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_158[0] = (u16)v;
}

void fn_1_12D24(u16 mask)
{
    lbl_1_bss_158[0] |= mask;
}

void fn_1_15424(M783LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Pose of a look. */
void fn_1_16B3C(M783LOOK *look, M783POSE *pose)
{
    Mtx m;

    fn_1_15424(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_16A9C(M783LOOK *look, M783POSE *pose)
{
    Mtx m;

    PSMTXQuat(m, &pose->q);
    look->up.x = m[0][1];
    look->up.y = m[1][1];
    look->up.z = m[2][1];
    look->pos.x = pose->pos.x;
    look->pos.y = pose->pos.y;
    look->pos.z = pose->pos.z;
    look->target.x = pose->pos.x - m[0][2];
    look->target.y = pose->pos.y - m[1][2];
    look->target.z = pose->pos.z - m[2][2];
}

void fn_1_16714(M783PERSP *p)
{
    p->f0 = 576.0f;
    p->f1 = 480.0f;
    p->f2 = 16.0f;
    p->f3 = 16.0f;
    p->f4 = 40.0f;
    p->f5 = 40.0f;
    p->fov = 0.7853982f;
    p->f7 = 0.5f;
    p->f8 = 0.5f;
}

/* Reads the camera's field of view (degrees) into fov as radians. */
void fn_1_16820(M783PERSP *p, u16 cam)
{
    f32 a;

    Hu3DCameraPerspectiveGet(cam, &p->fov, &a, &a);
    p->fov = 0.017453292f * p->fov;
}

/* Starts a move of the view to `key` over `time` seconds. */
void fn_1_12D0(M783CAMCTL *thisP, M783POSE *key, f32 time)
{
    fn_1_16B3C(&thisP->look, &thisP->pose);
    thisP->target.pos = key->pos;
    thisP->target.q = key->q;
    fn_1_1AFC(&thisP->ramp, 0.0f, 1.0f, (s32)SecToFramesF32(time));
}

void fn_1_11DC(M783CAMCTL *thisP)
{
    fn_1_12D0(thisP, &lbl_1_rodata_10[2], 3.0f);
    M783_SET_CB(thisP->state, *(M783PTMF *)lbl_1_data_30);
}

void fn_1_DBC(M783CAMCTL *thisP)
{
    fn_1_12D0(thisP, &thisP->target, 3.0f);
    M783_SET_CB(thisP->state, *(M783PTMF *)lbl_1_data_18);
}

void fn_1_156EC(M783LOOK *look, u16 cam)
{
    Hu3DCameraPosSetV(cam, &look->pos, &look->up, &look->target);
}

#define thisP ((M783CAMCTL *)obj)
void *fn_1_BB8(void *obj, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_48;
        fn_1_1E0F4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP

/* Per-frame update: runs the state handler, then applies the look to the camera. */
void fn_1_C1C(register M783CAMCTL *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x34
        bl __ptmf_scall
        nop
    }
    fn_1_156EC(&thisP->look, (u32)(thisP->cam & 0xFFFF));
    C_MTXLookAt(thisP->view, &thisP->look.pos, &thisP->look.up, &thisP->look.target);
    fn_1_18940(thisP->trail, thisP->extra, (u32)(thisP->cam & 0xFFFF));
}

/* Empty-element vector clear for 12 byte elements. */
#pragma dont_inline off
static Vec *M783_VecDtor(Vec *x)
{
    return x;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_4AAC {
extern "C" void fn_1_4AAC(__vector<__vec3> *self)
{
    __vec3 *first = self->storage_ref();
    __vec3 *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* ===== Split view controller (vtable data_58) (job r1p1) ===== */

/* Vector of camera view controllers (bss_20): capacity, count, data. */
typedef struct M783CamVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M783CAMCTL **data;
} M783CAMVEC;

/* Message to the per-class handlers; the type is at +4. */
typedef struct M783Msg_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 type;
    /* 0x8 */ s32 *arg;
} M783MSG;

/* Split-view controller: ramps the split cut of the screen and the listener views. */
typedef struct M783SplitCtl_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783FUNCTOR fn;
    /* 0x14 */ M783RAMP ramp;
    /* 0x28 */ f32 thr; /* ramp value where the cut starts to move */
    /* 0x2C */ f32 xFrom;
    /* 0x30 */ f32 xTo;
    /* 0x34 */ f32 yFrom;
    /* 0x38 */ f32 yTo;
} M783SPLITCTL;


#pragma dont_inline on
/* Per-frame update: moves the split cut and the sound views along the ramp. */
void fn_1_4A4(M783SPLITCTL *thisP)
{
    if (thisP->ramp.cur <= thisP->ramp.total) {
        f32 v = fn_1_19D8(&thisP->ramp);

        if (v > thisP->thr) {
            f32 t = (v - thisP->thr) / (1.0 - thisP->thr);
            f64 xa;
            f64 xb;
            f64 ya;
            f64 yb;
            f32 fx;
            f32 fx2;
            s32 x;
            f32 fy;
            f32 fy2;
            s32 y;
            s32 d;

            xb = thisP->xTo;
            xa = thisP->xFrom;
            fx = (1.0 - t) * xa + t * xb;
            fx2 = fx;
            x = (s32)fx2;
            yb = thisP->yTo;
            ya = thisP->yFrom;
            fy = (1.0 - t) * ya + t * yb;
            fy2 = fy;
            y = (s32)fy2;
            fn_1_12F24(x, y);
            d = (s32)(48.0 + 32.0 * ((f64)x / 640.0));
            fn_1_F838(5, 0x30, d, 1.2f);
            fn_1_F838(0xA, d, 0x50, 1.2f);
        }
        if (thisP->ramp.cur > thisP->ramp.total) {
            thisP->xFrom = thisP->xTo;
            thisP->yFrom = thisP->yTo;
            fn_1_19B7C(1, 7, 0.0f);
        }
    }
}

/* Message handler: 0 = start (all views back to the default pose), 3 = a player's view takes over. */
#pragma cplusplus on
extern "C" void fn_1_71C(M783SPLITCTL *self, M783MSG *msg)
{
    /* stack objects, highest slot first */
    M783PTMF ret;
    M783PTMF cb;
    M783PTMF c3;
    M783PTMF c1;
    M783PTMF c2;
    M783CAMCTL *volatile obj; // MATCH HACK
    M783PTMF *volatile pc;
    M783CAMCTL **volatile e0;
    M783CAMCTL **volatile e1;
    M783CAMCTL **volatile b0;
    M783CAMCTL **volatile b1;
    M783CAMCTL **volatile q;
    M783CAMCTL **volatile q2;
    s32 *p;
    struct M783CamVec_s *vec;
    M783CAMCTL **it;
    s32 half;
    M783PTMF *p2;
    M783CAMCTL ***pd;
    M783CAMCTL ***pd2;
    s32 vx;
    s32 vy;
    M783CAMCTL ***pd3;
    M783CAMCTL **q3;
    M783CAMCTL **end;
    s32 idx;

    vec = &lbl_1_bss_20;
    switch (msg->type) {
    case 0:
        fn_1_1AFC(&self->ramp, 0.0f, 1.0f, SecToFrames(3));
        self->thr = 0.5f;
        self->xTo = 320.0f;
        self->yTo = 240.0f;
        c1 = *(M783PTMF *)lbl_1_data_0;
        c2 = c1;
        c3 = c2;
        pc = &c3;
        p2 = &c3;
        cb = *p2;
        pd = &vec->data;
        e0 = *pd + vec->count;
        e1 = e0;
        end = e1;
        pd2 = &vec->data;
        b0 = *pd2;
        b1 = b0;
        it = b1;
        for (; it != end; it++) {
            obj = *it;
            (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&cb))();
        }
        ret = cb;
        fn_1_19B7C(1, 6, 0.0f);
        break;
    case 3:
        p = (s32 *)msg->arg;
        half = fn_1_12E8C() / 2;
        if ((p[0] & 1) == 0) {
            vx = half + 640;
        } else {
            vx = -half;
        }
        self->xTo = (f32)vx;
        if ((p[0] & 2) == 0) {
            vy = half + 480;
        } else {
            vy = -half;
        }
        self->yTo = (f32)vy;
        fn_1_1AFC(&self->ramp, 0.0f, 1.0f, SecToFrames(3));
        self->thr = 0.0f;
        fn_1_12CE8(0);
        fn_1_12D24((u16)(1 << p[0]));
        idx = p[0];
        pd3 = &vec->data;
        q = *pd3 + idx;
        q2 = q;
        q3 = q2;
        fn_1_11DC(*q3);
        fn_1_19B7C(1, 6, 0.0f);
        break;
    }
}
#pragma cplusplus reset

/* ===== std::vector instantiations (job r1p1) ===== */

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
extern char lbl_1_data_18A[];
extern char lbl_1_data_1C1[];

/* vector of 12 byte elements (Vec): capacity, size, buffer. */
typedef struct M783Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783VEC;

/* Node of the bit-flag object list (bss_178): 30 bit value at +0x10, flag at +0x14, next at +0x18. */
typedef struct M783BitNode_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ struct M783BitNode_s *next;
} M783BITNODE;

#define M783_VEC_MAX 0x3FFFFFFF

#pragma dont_inline off
static u32 VecAllocMax(void)
{
    u32 r = M783_VEC_MAX;

    return r;
}

static u32 VecMaxSize3(void)
{
    u32 r = VecAllocMax();

    return r;
}

static u32 VecMaxSizeNP(void)
{
    u32 r = VecMaxSize3();

    return r;
}

static u32 VecMaxSize2(M783INTVEC *vec)
{
    u32 r = VecAllocMax();

    return r;
}

static u32 VecMaxSize(M783INTVEC *vec)
{
    u32 r = VecMaxSize2(vec);

    return r;
}

static u32 VecCapacity(M783INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M783INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_1538(M783INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
{
    u32 cap;
    s32 *vl;
    s32 *old;
    s32 *end;
    s32 *src;
    s32 *src2;
    u32 max;
    s32 idx;
    s32 *dst;
    s32 *fill;
    s32 *d;
    s32 *d2;
    u32 k;
    volatile u32 elemsAfter;
    volatile u32 newCount;
    s32 **volatile apd;
    M783INTVEC *volatile av;
    s32 *volatile ap2;
    s32 *volatile ap;
    volatile u32 kk;
    s32 *volatile nd;
    s32 *volatile oldEnd;
    s32 *volatile nd2;
    s32 *volatile bs;
    s32 *volatile bd;

    if (n == 0) {
        return;
    }
    {
        M783INTVEC *volatile vt = vec;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M783INTVEC *volatile cv = vec;
        volatile u32 vcap = cv->unk0;

        if (vec->count + n <= vcap) {
            {
                s32 **volatile epd = &vec->data;
                s32 *volatile ev = *epd + vec->count;

                end = ev;
            }
            elemsAfter = end - pos;
            vl = val;
            if (end - (elemsAfter - n) <= vl && vl < end) {
                vl += n;
            }
            if (elemsAfter != 0) {
                bd = end + n;
                bs = end;
                while (bs > pos) {
                    *--bd = *--bs;
                }
            }
            k = n;
            dst = pos;
            while (k != 0) {
                *dst = *vl;
                dst++;
                k--;
            }
            vec->count += n;
            return;
        }
    }
    {
        s32 **volatile bpd = &vec->data;
        s32 *volatile bv = *bpd;

        idx = pos - bv;
    }
    {
        s32 **volatile opd = &vec->data;

        old = *opd;
    }
    newCount = vec->count + n;
    {
        M783INTVEC *volatile ca = vec;
        M783INTVEC *volatile cb;
        volatile u32 ct;

        if ((u32)ca->unk0 != 0) {
            cb = vec;
            ct = cb->unk0;
        } else {
            ct = 1;
        }
        cap = ct;
    }
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    apd = &vec->data;
    {
        M783INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    ap2 = ap;
    *apd = ap2;
    kk = n;
    {
        s32 **volatile fpd = &vec->data;

        fill = *fpd + idx;
    }
    while (kk != 0) {
        *fill = *val;
        fill++;
        kk--;
    }
    if (old != 0) {
        {
            s32 **volatile pd = &vec->data;

            nd = *pd;
        }
        d = nd;
        for (src = old; src < old + idx;) {
            *d = *src;
            src++;
            d++;
        }
        {
            s32 **volatile pd2 = &vec->data;

            nd2 = *pd2 + idx + n;
        }
        oldEnd = old + vec->count;
        d2 = nd2;
        for (src2 = old + idx; src2 < oldEnd;) {
            *d2 = *src2;
            src2++;
            d2++;
        }
        OpDelete(old);
    }
    vec->count = newCount;
    {
        M783INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma dont_inline on

/* Collects every flagged node whose value equals id into the vector. */
void fn_1_17108(M783INTVEC *vec, s32 id)
{
    M783BITNODE *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_178;
    while (n != 0) {
        if (n->flagA && n->value == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            fn_1_1538(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

#pragma dont_inline off
/* vector<Vec>::reserve. */
#pragma cplusplus on
namespace std {
namespace __fn_1_16878 {
extern "C" char lbl_1_data_755[];
extern "C" char lbl_1_data_78C[];
extern "C" void fn_1_16878(__vector<__vec3, lbl_1_data_755> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_78C);
        }
        __vector<__vec3, lbl_1_data_755> temporary(self->allocator_ref());
        temporary.data_ = temporary.allocator_ref().allocate(count);
        temporary.capacity_ref() = count;
        __vec3 *out = temporary.storage_ref();
        __vec3 *first = self->begin();
        __vec3 *last = self->end();
        while (first < last) {
            temporary.allocator_ref().construct(out, *first);
            ++first;
            ++out;
            ++temporary.size_;
        }
        temporary.swap(*self);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<int>::reserve. */
#pragma cplusplus on
namespace std {
namespace __fn_1_3E90 {
extern "C" char lbl_1_data_1A7[];
extern "C" char lbl_1_data_1C1[];
extern "C" void fn_1_3E90(__vector<u32, lbl_1_data_1A7> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_1C1);
    }
    u32 *old = self->storage_ref();
    self->storage_ref() = self->allocator_ref().allocate(count);
    if (old) {
        copy(old, old + self->size_, self->storage_ref());
        self->allocator_ref().deallocate(old, self->capacity_ref());
    }
    self->capacity_ref() = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec>::insert(pos, n, value). */
void fn_1_4470(M783VEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
{
    struct {
        s32 unk0;
        s32 count;
        void *data;
    } tmp;
    s32 volatile after;
    Vec *volatile pp;
    u32 volatile newCount;
    Vec *volatile eb8;
    Vec *volatile b1;
    Vec *volatile b2;
    Vec *volatile b3;
    u32 volatile k;
    M783VEC *volatile owner;
    void *volatile thisp;
    void *volatile n9c;
    void *volatile n98;
    Vec *volatile b4;
    Vec *volatile b5;
    Vec *volatile b6;
    Vec *volatile it88;
    Vec *volatile it84;
    Vec *volatile it80;
    Vec *volatile b7c;
    void *volatile d78;
    void *volatile s74;
    s32 volatile s70;
    Vec *volatile dd6c;
    s32 volatile s68;
    M783VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M783VEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M783VEC *volatile o38;
    M783VEC *volatile v34;
    M783VEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile p28;
    Vec **volatile pd24;
    Vec *volatile t20;
    Vec **volatile pd1c;
    Vec *volatile t18;
    Vec *volatile a14;
    Vec *volatile a10;
    Vec *volatile a0c;
    Vec *vl;
    Vec *src;
    Vec *end;
    Vec *dst;
    Vec *pf;
    u32 cap;
    Vec *p;
    Vec *d;
    Vec *s;
    Vec *q;
    Vec *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    v64 = v;
    m60 = 0x15555555;
    m5c = m60;
    m58 = m5c;
    maxn = m58;
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_18A);
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->unk0;
    if ((u32)v->count + n <= cap50) {
        p4c = (Vec **)&v->data;
        p48 = *p4c + v->count;
        end = p48;
        after = end - pos;
        vl = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                a44 = p;
                (b1 = a44) != 0 ? (void)(*b1 = *val) : (void)0;
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                a40 = p;
                (b2 = a40) != 0 ? (void)(*b2 = *q) : (void)0;
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pp = end;
            while (q2 < end) {
                a3c = pp;
                (b3 = a3c) != 0 ? (void)(*b3 = *q2) : (void)0;
                q2++;
                pp++;
                v->count++;
            }
            if (end - (after - n) <= vl && vl < end) {
                vl += n;
            }
            it84 = end;
            it88 = pos + (after - n);
            while (it88 > pos) {
                it88 = s = it88 - 1;
                it84 = d = it84 - 1;
                d->x = s->x;
                d->y = s->y;
                d->z = s->z;
            }
        }
        k = n;
        pf = pos;
        while (k != 0) {
            pf->x = vl->x;
            pf->y = vl->y;
            pf->z = vl->z;
            pf++;
            k--;
        }
    } else {
        o38 = v;
        owner = o38;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        v34 = v;
        if ((u32)v34->unk0 != 0) {
            v30 = v;
            c2c = v30->unk0;
        } else {
            c2c = 1;
        }
        cap = c2c;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        thisp = &tmp;
        n98 = OpNew(cap * 12);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_1A7);
            fn_800F6464();
        }
        n9c = n98;
        tmp.data = n9c;
        p28 = &tmp.unk0;
        *p28 = cap;
        dst = tmp.data;
        pd24 = (Vec **)&v->data;
        t20 = *pd24;
        src = t20;
        pd1c = (Vec **)&v->data;
        t18 = *pd1c + v->count;
        eb8 = t18;
        while (src < pos) {
            a14 = dst;
            (b4 = a14) != 0 ? (void)(*b4 = *src) : (void)0;
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            a10 = dst;
            (b5 = a10) != 0 ? (void)(*b5 = *val) : (void)0;
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            a0c = dst;
            (b6 = a0c) != 0 ? (void)(*b6 = *src) : (void)0;
            src++;
            dst++;
            tmp.count++;
        }
        if ((M783VEC *)&tmp != v) {
            s68 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = s68;
            s74 = tmp.data;
            tmp.data = v->data;
            v->data = s74;
            s70 = tmp.count;
            tmp.count = v->count;
            v->count = s70;
        }
        fn_1_4AAC((M783VEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}
#pragma dont_inline reset

/* ===== Camera solver (job r1p2): fits a list of spheres into a view (same code as m784DLL) ===== */

/* Camera solver object (0x78): result, view matrix, sphere centers and radii. */
typedef struct M783Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M783VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M783VEC b; /* f32[] sphere radii */
    /* 0x4C */ f32 zmin;
    /* 0x50 */ f32 aspect;
    /* 0x54 */ f32 tanHalf;
    /* 0x58 */ f32 halfW;
    /* 0x5C */ f32 halfH;
    /* 0x60 */ f32 xmin;
    /* 0x64 */ f32 xmax;
    /* 0x68 */ f32 ymax;
    /* 0x6C */ f32 ymin;
    /* 0x70 */ f32 sx;
    /* 0x74 */ f32 sy;
} M783SOLVE;

/* A sphere the camera solver has to keep in view. */
typedef struct M783Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M783SPHERE;

/* Screen layout the solver fits into: size, margins, fov and two bias values (same fields as M783PERSP). */
typedef struct M783Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M783VPORT;

extern f32 lbl_1_rodata_7F4;

#pragma dont_inline off
static Vec *M783_VecAt(M783VEC *v, s32 i)
{
    Vec **pp = (Vec **)&v->data;
    return *pp + i;
}

static f32 *M783_FAt(M783VEC *v, s32 i)
{
    f32 **pp = (f32 **)&v->data;
    return *pp + i;
}

#pragma dont_inline on
/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_15C28(M783SOLVE *s, M783LOOK *look, M783VEC *arr)
{
    f32 r;
    M783SPHERE **volatile ptmp;
    Vec *volatile dstA;
    f32 *volatile dstB;
    s32 volatile ccount;
    void *volatile dstv;
    void *volatile srcv;
    void *volatile dstw;
    void *volatile srcw;
    s32 n;
    s32 cnt;
    s32 i;
    M783SPHERE *sp;
    M783SPHERE ***pd;
    M783SPHERE **pp;
    Vec **pa;
    f32 **pb;
    Vec **pa1;
    Vec **pa2;
    Vec **pa3;
    Vec **pa4;
    f32 rr;

    n = arr->count;
    cnt = n;
    if (cnt <= 0) {
        return 0;
    }
    C_MTXLookAt(s->mtx, &look->pos, &look->up, &look->target);
    fn_1_4AAC((M783INTVEC *)(&s->a));
    s->b.count = 0;
    fn_1_16878(&s->a, cnt);
    fn_1_3E90(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M783SPHERE ***)&arr->data;
        ptmp = (M783SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_7F4) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_4470(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_1538((M783INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
    }
    ccount = s->a.count;
    cnt = ccount;
    if (cnt <= 0) {
        return 0;
    }
    if (cnt > 1) {
        pa1 = (Vec **)&s->a.data;
        dstv = *pa1;
        pa2 = (Vec **)&s->a.data;
        srcv = *pa2;
        PSMTXMultVecArraySR(s->mtx, srcv, dstv, cnt);
    } else {
        pa3 = (Vec **)&s->a.data;
        dstw = *pa3;
        pa4 = (Vec **)&s->a.data;
        srcw = *pa4;
        PSMTXMultVecSR(s->mtx, srcw, dstw);
    }
    return cnt;
}

#pragma dont_inline off
static f32 M783_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M783_Min2(f32 a, f32 b)
{
    return M783_Min1(a, b);
}

static f32 M783_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M783_Max2(f32 a, f32 b)
{
    return M783_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_15DF0 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_7F8; /* one half */
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
};
template <class T> struct CameraList {
    u32 capacity;
    u32 count;
    T *data;
    u32 size() const { return count; }
    T *&storage_ref() { return data; }
    T &operator[](u32 index) { return storage_ref()[index]; }
};
/* The library keeps vectors of words in one shared class. */
struct FloatList {
    CameraList<u32> words;
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(words[index]); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    CameraList<__vec3> centers;
    FloatList radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
};
extern "C" void fn_1_15DF0(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_7F8);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
static void **M751_VecBegin(M783VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_15F90(M783SOLVE *s)
{
    volatile s32 cnt;
    volatile s32 cnt0;
    Vec *volatile pv;
    f32 *volatile qv;
    f32 *volatile qv2;
    Vec *p;
    s32 i;
    void **pd0;
    Vec *d0;
    void **pd1;
    Vec *d1;
    void **pd2;
    Vec *d2;
    void **pd3;
    Vec *d3;
    void **pd;
    void **pr;
    f32 dz;
    f32 ex;
    f32 ey;

    cnt0 = s->a.count;
    cnt = cnt0;
    pd0 = &s->a.data;
    d0 = *pd0;
    s->xmin = d0->x;
    pd1 = &s->a.data;
    d1 = *pd1;
    s->xmax = d1->x;
    pd2 = &s->a.data;
    d2 = *pd2;
    s->ymax = d2->y;
    pd3 = &s->a.data;
    d3 = *pd3;
    s->ymin = d3->y;
    for (i = 0; i < cnt; i++) {
        pd = &s->a.data;
        pv = (Vec *)*pd + i;
        p = pv;
        dz = p->z - s->zmin;
        if (dz < lbl_1_rodata_7F4) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M783_Min2(s->xmin, p->x - ex);
        s->xmax = M783_Max2(s->xmax, p->x + ex);
        s->ymax = M783_Max2(s->ymax, p->y + ey);
        s->ymin = M783_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_16268(M783SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M783_Max2(s->sx, s->sy);
}
#pragma dont_inline on

#pragma dont_inline off
static f32 M783_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1633C(M783SOLVE *s, void *b)
{
#define vp ((M783VPORT *)b)
    f32 *ml = &vp->mLeft;
    f32 *mr = &vp->mRight;
    f32 *mt = &vp->mTop;
    f32 *mb = &vp->mBottom;
    f32 mx = vp->w - (*ml + *mr);
    f32 my = vp->h - (*mt + *mb);

    if (s->sx > s->sy) {
        f32 extra;
        f32 k;

        s->sx = s->xmax - s->xmin;
        s->sy = s->sx * (my / mx);
        extra = s->sy - (s->ymax - s->ymin);
        k = M783_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M783_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}
#pragma dont_inline on

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_1664C(M783SOLVE *s, M783LOOK *look)
{
    look->target.x = (s->xmin + s->xmax) / 2;
    look->target.y = (s->ymax + s->ymin) / 2;
    look->target.z = s->zmin;
    look->pos.x = look->target.x;
    look->pos.y = look->target.y;
    look->pos.z = look->target.z + s->result;
    PSMTXTranspose(s->mtx, s->mtx);
    PSMTXMultVecSR(s->mtx, &look->target, &look->target);
    PSMTXMultVecSR(s->mtx, &look->pos, &look->pos);
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_15B98(M783SOLVE *s, M783LOOK *look, void *b, M783VEC *arr)
{
    if (fn_1_15C28(s, look, arr) > 0) {
        fn_1_15DF0(s, b);
        fn_1_15F90(s);
        fn_1_16268(s);
        fn_1_1633C(s, b);
        fn_1_1664C(s, look);
    }
}

/* ===== Small destructors, vector dtors, tree erase (job r1p2) ===== */

/* Vector<Vec> dtor shape: clear, free the buffer, free the object (same as m784 fn_1_15630). */
void *fn_1_4A20(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        s32 *const *p;

        fn_1_4AAC(thisP);
        p = &thisP->data;
        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* Runs the camera solver over a list of targets; returns its result (the camera distance). */
f32 fn_1_157A4(M783LOOK *look, void *b, M783VEC *list)
{
    M783SOLVE s;
    M783SOLVE *sp = &s;
    M783VEC *va = &sp->a;
    M783VEC *va2 = va;
    M783VEC *vb;
    M783VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_15B98(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_4A20(&s.a, 0);
    return res;
}

#pragma dont_inline off
void *fn_1_10BC(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_1150(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_14B4(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_1B58(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_1BEC(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* Destructor of a singleton that clears its instance pointer (bss_30). */
void *fn_1_1458(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Destructor of a singleton that clears its instance pointer (bss_40). */
void *fn_1_27A8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_40[0] = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Base object destructor: only resets the vtable (data_CC). */
void *fn_1_25EC(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_CC;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Derived object destructors: set the own vtable, then the base one (data_CC). */
void *fn_1_1C88(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_E0;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_CC;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_1EB0(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_B8;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_CC;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Allocator deallocate (the size argument is ignored). */
void fn_1_14740(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_20580(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* Registers an object and its destructor in the cleanup list (bss_170), newest first. */
void fn_1_148BC(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_170;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_170 = regmem;
}
#pragma dont_inline on

/* Red-black tree used as a cache (map<s32, T*>); bit 0 of parent is the colour. bss_160 holds the map. */
typedef struct M783TNode_s M783TNODE;
typedef struct M783TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M783TPAIR;

struct M783TNode_s {
    /* 0x00 */ M783TNODE *left;
    /* 0x04 */ M783TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M783TPAIR pair;
};

typedef struct M783Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M783TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M783TNODE *begin;
} M783TREE;

#pragma dont_inline off
static M783TNODE **M783_TreeRoot(M783TREE *m)
{
    return &m->root;
}
#pragma dont_inline on

void fn_1_13AF8(M783TREE *m, M783TNODE *volatile n);

#pragma dont_inline off
/* Destroys the tree cache object (bss_160) and clears the pointer. */
void fn_1_13498(void)
{
    M783TREE *t = lbl_1_bss_160;
    M783TREE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                M783TNODE **p = M783_TreeRoot(m);

                if (*p != 0) {
                    M783TNODE **q = M783_TreeRoot(m);

                    fn_1_13AF8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_160 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on

/* Child deleters of the tree erase. */
#define TREE_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_13AF8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_13AF8(m, (c)->right); \
    } \
    fn_1_14768(fn_1_13F60(m), &(c)->pair); \
    fn_1_14740(fn_1_13F58(m), (c), 1);

#define TREE_ERASE2(b) \
    (b); \
    (b); \
    if ((b)->left != 0) { \
        M783TNODE *c = (b)->left; \
        TREE_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        M783TNODE *c = (b)->right; \
        TREE_ERASE3(c) \
    } \
    fn_1_13F60(m); \
    fn_1_13F58(m); \
    OpDelete(b);

#define TREE_ERASE1(a) \
    (a); \
    (a); \
    (a); \
    if ((a)->left != 0) { \
        M783TNODE *b = (a)->left; \
        TREE_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        M783TNODE *b = (a)->right; \
        TREE_ERASE2(b) \
    } \
    fn_1_1473C(m); \
    fn_1_14738(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_13AF8(M783TREE *m, M783TNODE *volatile n) // MATCH HACK
{
    if (n->left != 0) {
        M783TNODE *a = n->left;
        TREE_ERASE1(a)
    }
    if (n->right != 0) {
        M783TNODE *a = n->right;
        TREE_ERASE1(a)
    }
    (void)n;
    OpDelete(n);
}

/* Destructor of the object built by fn_1_2648: drops the tree cache, clears bss_40. */
void *fn_1_2694(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_13498();
        if (thisP != 0) {
            lbl_1_bss_40[0] = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Random numbers (Mersenne twister, bss_1A0), COM steering, camera poses (job r1p2) ===== */

/* Mersenne twister state: 624 words and the index. */
typedef struct M783MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M783MT;

extern u32 lbl_1_rodata_AC0[2];
extern f32 lbl_1_rodata_AC8;
extern f32 lbl_1_rodata_AD8;
extern f32 lbl_1_rodata_AF0;

#pragma dont_inline off
u32 fn_1_23A30(M783MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_AC0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_AC0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_AC0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* genrand_int31. */
s32 fn_1_23BBC(void *a0)
{
    return fn_1_23A30(a0) >> 1;
}

/* genrand_real: [0, 1). */
f32 fn_1_23D54(void *a0)
{
    return fn_1_23A30(a0) * lbl_1_rodata_AC8;
}

/* Same as fn_1_23D54: random float in [0, 1). */
f32 fn_1_23F18(M783MT *r)
{
    return fn_1_23A30(r) * lbl_1_rodata_AC8;
}

/* Random float in (0, 1): half a step is added before scaling. */
f32 fn_1_240DC(M783MT *r)
{
    return (lbl_1_rodata_AD8 + fn_1_23A30(r)) * lbl_1_rodata_AC8;
}

/* Random float with 23 bits of resolution. */
f32 fn_1_24628(M783MT *r)
{
    u32 v = fn_1_23A30(r) >> 9;

    return lbl_1_rodata_AF0 * v;
}
#pragma dont_inline on

/* Random value in [0, n). */
s32 fn_1_257E4(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = fn_1_23BBC(lbl_1_bss_1A0) % n;
    }
    return r;
}

/* Random value between a and b. */
f32 fn_1_258A0(f32 a, f32 b)
{
    return a + (b - a) * fn_1_23D54(lbl_1_bss_1A0);
}

/* Character object (chr): slot at +0, set at +0x3C, state flags at +0x48, depth at +0x58, AI at +0xD4. */
typedef struct M783Chr_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ u8 pad4[0x38];
    /* 0x3C */ s32 set;
    /* 0x40 */ u8 pad40[8];
    /* 0x48 */ u32 flags;
    /* 0x4C */ u8 pad4C[0xC];
    /* 0x58 */ f32 z;
    /* 0x5C */ u8 pad5C[0xD4 - 0x5C];
    /* 0xD4 */ struct M783Ai_s *ai;
} M783CHR;

/* Controlled actor: chr at +0x38, set at +0x3C, pad index at +0x40, position at +0x50, stick at +0x7C/+0x84. */
typedef struct M783Actor_s {
    /* 0x00 */ u8 pad0[0x38];
    /* 0x38 */ M783CHR *chr;
    /* 0x3C */ s32 set;
    /* 0x40 */ s32 pad;
    /* 0x44 */ u8 pad44[0xC];
    /* 0x50 */ Vec pos;
    /* 0x5C */ u8 pad5C[0x7C - 0x5C];
    /* 0x7C */ f32 stickX;
    /* 0x80 */ f32 pad80;
    /* 0x84 */ f32 stickZ;
} M783ACTOR;

/* COM steering vtable: slot 3 resets, slot 4 ticks. */
typedef struct M783AiVt_s {
    void *s[3];
    void (*slot3)(void *);
    void (*slot4)(void *);
} M783AIVT;

typedef struct M783AiObj_s {
    M783AIVT *vtbl;
} M783AIOBJ;

#pragma cplusplus on
/* C++ view of M783AIOBJ for virtual calls. */
class M783AiV {
public:
    virtual void s2();
    virtual void reset();
    virtual void tick();
};
#pragma cplusplus reset

/* COM steering object (vtable data_B8, base data_CC): follows a waypoint path of the actor's set. */
typedef struct M783Ai_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ M783ACTOR *actor;
    /* 0x08 */ s32 level; /* index into rodata_E8 */
    /* 0x0C */ s32 step; /* current waypoint */
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s32 timer;
    /* 0x18 */ s32 wait;
} M783AI;

/* Waypoint paths: two vectors of Vec at +0x48 and +0x54 (bss_38). */
typedef struct M783PathTbl_s {
    /* 0x00 */ u8 pad0[0x48];
    /* 0x48 */ M783VEC sets[2];
} M783PATHTBL;

/* Steering tuning per level: two coefficients, a time and a count. */
typedef struct M783AiLvl_s {
    /* 0x0 */ f32 a;
    /* 0x4 */ f32 b;
    /* 0x8 */ f32 sec;
    /* 0xC */ s32 n;
} M783AILVL;

extern M783AILVL lbl_1_rodata_E8[];
extern s32 lbl_1_rodata_158[2];
extern f32 lbl_1_rodata_128;
extern f64 lbl_1_rodata_130;
extern f64 lbl_1_rodata_138;
extern f64 lbl_1_rodata_140;
extern f32 lbl_1_rodata_148;
extern f32 lbl_1_rodata_160;
extern f64 lbl_1_rodata_168;
extern f64 lbl_1_rodata_170;
extern M783PATHTBL *lbl_1_bss_38;
extern f32 lbl_1_rodata_2A0;
extern f32 lbl_1_rodata_2C4;

/* True when the character's slot is a COM player. */
#pragma cplusplus on
extern "C" bool fn_1_24A40(M783CHR *chr)
{
    return GwPlayerConf[chr->slot].iscom != 0;
}
#pragma cplusplus reset

/* True when the character is in the state with flag 2 set and none of the flags 0xBF80. */
#pragma cplusplus on
extern "C" bool fn_1_6F48(M783CHR *chr)
{
    bool r = 0;

    if ((chr->flags & 2) != 0 && (chr->flags & 0xBF80) == 0) {
        r = 1;
    }
    return r;
}
#pragma cplusplus reset

/* vector<Vec>::at */
Vec *fn_1_3E18(M783VEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], lbl_1_data_16C);
        fn_800F6464();
    }
    {
        Vec **dp = (Vec **)&thisP->data;

        return *dp + idx;
    }
}

/* Reads waypoint idx (clamped) of a path set into out. */
void fn_1_3B6C(M783PATHTBL *volatile tbl, volatile u32 set, s32 idx, Vec *out) // MATCH HACK
{
    Vec *v;
    M783VEC *p;
    s32 i;
    s32 n;
    s32 i2;
    Vec *r;
    s32 cnt;

    p = &tbl->sets[set & 1];
    cnt = p->count;
    n = cnt;
    if (idx < 0) {
        i = 0;
    } else if (idx > n - 1) {
        i = n - 1;
    } else {
        i = idx;
    }
    i2 = i;
    r = fn_1_3E18(p, i2);
    v = r;
    out->x = v->x;
    out->y = v->y;
    out->z = v->z;
}

/* Stores the stick input (x, z) clamped to length 1 and scaled by bss_C4 into the actor. */
void fn_1_6DE8(M783ACTOR *thisP, f32 x, f32 z)
{
    Vec v;
    f32 mag;
    f32 scale;
    f32 m;
    Vec *pp;
    Vec *a2;
    Vec *a;
    Vec *b;
    Vec *b2;

    v.x = (f64)x; /* the setter takes doubles (frsp at each store) */
    v.y = lbl_1_rodata_2A0;
    v.z = (f64)z;
    m = PSVECMag(&v);
    mag = m;
    scale = mag > lbl_1_rodata_2C4 ? lbl_1_rodata_2C4 / mag : lbl_1_rodata_2C4;
    PSVECScale(&v, &v, scale);
    a = &v;
    a2 = a;
    (void)a2; // MATCH HACK
    b = &v;
    b2 = b;
    pp = b2;
    PSVECScale(pp, pp, lbl_1_bss_C4);
    thisP->stickX = v.x;
    thisP->stickZ = v.z;
}

/* Speed factor of the steering: 1 minus how far the chr is behind, boosted when two COM players are close in the path. */
#pragma cplusplus on
#pragma dont_inline off
/* Controller of a character, as its untyped base pointer (cast by the user). */
static inline void *M783ChrCtl(M783CHR *chr) { return chr->ai; }

extern "C" {
f32 fn_1_23CC(M783AI *self)
{
    extern bool fn_1_24A40(M783CHR *chr); /* block-local: another source file */
    M783CHR *chr = self->actor->chr;
    f32 k = lbl_1_rodata_160;
    f32 myZ = self->actor->pos.z;
    f32 theirZ = chr->z;
    f32 d = theirZ - myZ;
    f32 t;
    f32 res;

    t = (k - d) / k > lbl_1_rodata_128 ? (k - d) / k : lbl_1_rodata_128;
    res = t;
    if (!fn_1_24A40(chr)) {
        return res;
    }
    {
        s32 a = lbl_1_rodata_158[self->actor->set];
        s32 step = self->step;
        s32 b = lbl_1_rodata_158[chr->set];
        s32 c;

        c = ((M783AI *)M783ChrCtl(chr))->step;
        if (d > lbl_1_rodata_128) {
            bool close = c == b && step <= a + 2;

            return close ? lbl_1_rodata_168 : res;
        } else {
            return (bool)(step == a && c <= b + 2) ? lbl_1_rodata_170 : lbl_1_rodata_168;
        }
    }
}
}
#pragma dont_inline on
#pragma cplusplus reset

/* Restarts the path at the first waypoint ahead of the actor and counts the timer down. */
void fn_1_1F1C(M783AI *thisP)
{
    s32 set;
    Vec pos;
    Vec wp;
    M783PATHTBL *t1;
    M783PATHTBL *t2;
    M783PATHTBL *t1b;
    M783PATHTBL *t2b;

    thisP->step = 0;
    set = thisP->actor->set;
    pos = thisP->actor->pos;
    t1 = lbl_1_bss_38;
    t2 = t1;
    fn_1_3B6C(t2, set, 0, &wp);
    while (wp.z > pos.z) {
        t1b = lbl_1_bss_38;
        t2b = t1b;
        fn_1_3B6C(t2b, set, ++thisP->step, &wp);
    }
    if (--thisP->timer < 0) {
        thisP->timer = 0;
    }
}

/* Reads the pad stick of the actor (main stick for a human, sub stick otherwise) and steers. */
void fn_1_1CF4(M783AI *thisP)
{
    s32 idx = thisP->actor->pad;
    u8 main = fn_1_6F1C((s32 *)thisP->actor);
    f32 x;
    f32 y;

    x = main ? HuPadStkXf[idx] : HuPadSubStkXf[idx];
    y = main ? HuPadStkYf[idx] : HuPadSubStkYf[idx];
    fn_1_6DE8(thisP->actor, x, -y);
}

/* COM controller update: walks towards the next waypoint, picks the next one when close, waits between steps. */
#pragma cplusplus on
#pragma dont_inline off
/* World singleton, seen as the waypoint table. */
static inline void *M783WorldInst(void) { return lbl_1_bss_38; }
static inline M783PATHTBL *M783Paths(void) { return (M783PATHTBL *)M783WorldInst(); }

/* Normalizes in place and returns the vector. */
static inline Vec *M783VecNormalize(Vec *v)
{
    PSVECNormalize(v, v);
    return v;
}

/* Counts the wait timer down; reports the frame it runs out. */
static inline s32 M783AiTickWait(M783AI *self)
{
    s32 expired = 0;

    if (self->wait > 0) {
        if (--self->wait == 0) {
            expired = 1;
        }
    }
    return expired;
}

/* 1 while the controller is not waiting. */
static inline s32 M783AiMoving(M783AI *self)
{
    bool idleb = self->wait <= 0;

    if (idleb) {
        return 1;
    } else {
        return 0;
    }
}

/* Wait divisor: full wait for the leader, a third otherwise. */
static inline s32 M783AiWaitDiv(M783CHR *chr)
{
    if (fn_1_24A40(chr)) {
        return 1;
    } else {
        return 3;
    }
}

extern "C" {
void fn_1_1FF8(M783AI *self)
{
    extern bool fn_1_24A40(M783CHR *chr);
    extern bool fn_1_6F48(M783CHR *chr);
    extern f32 fn_1_23CC(M783AI *self);
    extern s32 fn_1_257E4(s32 n);
    extern f32 fn_1_258A0(f32 a, f32 b);
    extern f32 SecToFramesF32(f32 sec);
    extern void fn_1_3B6C(M783PATHTBL *volatile tbl, volatile u32 set, s32 idx, Vec *out);
    extern void fn_1_6DE8(M783ACTOR *self, f32 x, f32 z);
    M783CHR *chr;
    Vec *pv2;
    s32 set;
    s32 w;
    f32 speed;
    f32 mag;
    f32 tx;
    f32 tz;
    f64 dx;
    f64 dz;
    f32 r;
    f32 magtmp;
    f32 thrtmp;
    f32 thr;
    Vec pos;
    Vec v;

    chr = self->actor->chr;
    if (fn_1_6F48(chr)) {
        self->wait = 0;
    }
    if (M783AiTickWait(self)) {
    }
    speed = fn_1_23CC(self) * (f32)M783AiMoving(self);
    if (speed <= lbl_1_rodata_130) {
        return;
    }
    set = self->actor->set;
    pos = self->actor->pos;
    fn_1_3B6C(M783Paths(), set, self->step, &v);
    dz = v.z - pos.z;
    dx = v.x - pos.x;
    v.x = dx;
    v.y = lbl_1_rodata_128;
    v.z = dz;
    magtmp = PSVECMag(&v);
    mag = magtmp;
    if (mag > lbl_1_rodata_128) {
        pv2 = M783VecNormalize(&v);
        PSVECScale(pv2, pv2, speed);
    }
    fn_1_6DE8(self->actor, v.x, v.z);
    tx = lbl_1_rodata_138 * self->timer + lbl_1_rodata_E8[self->level].a;
    tz = lbl_1_rodata_140 * self->timer + lbl_1_rodata_E8[self->level].b;
    r = fn_1_258A0(tx, tz);
    thrtmp = lbl_1_rodata_148 * r;
    thr = thrtmp;
    if (mag < thr) {
        if (fn_1_257E4(self->level + 3) == 0) {
            w = SecToFramesF32(lbl_1_rodata_E8[self->level].sec) / M783AiWaitDiv(chr);
            self->wait = w;
        }
        self->step++;
    }
}
}
#pragma dont_inline on
#pragma cplusplus reset

/* ===== Camera pose blends (job r1p2) ===== */

extern f64 lbl_1_rodata_80;
extern f32 lbl_1_rodata_864;
extern f64 lbl_1_rodata_C0;
extern f64 lbl_1_rodata_C8;
extern f32 lbl_1_rodata_B0;
extern f32 lbl_1_rodata_B4;
extern f32 lbl_1_rodata_B8;
extern f32 lbl_1_rodata_BC;
extern f32 lbl_1_rodata_A8;
extern f32 lbl_1_rodata_64;
extern u32 lbl_1_data_24[3];
extern u32 lbl_1_data_3C[3];
extern f32 lbl_1_rodata_D4;
extern f32 lbl_1_rodata_D8;
extern f64 lbl_1_rodata_E0;

/* Blends two poses by t into a look (position lerp, quaternion slerp, up and target from the matrix). */
void fn_1_16BA0(M783LOOK *out, M783POSE *a, M783POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_864 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}

/* Frames the view's targets (bit nodes with the controller's id): pose for the camera controller. */
void fn_1_F10(M783CAMCTL *c, M783POSE *out)
{
    M783INTVEC vec;
    M783INTVEC *v = &vec;
    M783INTVEC *v2 = v;
    M783PERSP persp;
    M783LOOK look;
    s32 half;

    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    vec.count = 0;
    fn_1_17108(&vec, (s32)c->extra);
    if ((u32)vec.count == 0) {
        fn_1_16B3C(&c->look, out);
        if (vec.data != 0) {
            s32 *d = vec.data;

            OpDelete(d);
        }
        return;
    }
    fn_1_16714(&persp);
    half = fn_1_12E8C() / 2;
    persp.f0 = lbl_1_rodata_B4 + (lbl_1_rodata_B8 - (f32)half);
    persp.f1 = lbl_1_rodata_BC + (lbl_1_rodata_A8 - (f32)half);
    persp.f8 = lbl_1_rodata_64;
    fn_1_16820(&persp, c->cam & 0xFFFF);
    fn_1_16A9C(&look, &lbl_1_rodata_10[1]);
    fn_1_157A4(&look, &persp, (M783VEC *)&vec);
    fn_1_16B3C(&look, out);
    if (vec.data != 0) {
        s32 *d = vec.data;

        OpDelete(d);
    }
}

/* Camera controller ramp step: eases the look between the current and target pose; true when the ramp is over. */
#pragma cplusplus on
extern "C" bool fn_1_1380(M783CAMCTL *c)
{
    f64 q;
    f64 sq;
    f64 cp;
    volatile f64 e; // MATCH HACK

    e = lbl_1_rodata_80 - cos(lbl_1_rodata_C0 * fn_1_19D8(&c->ramp));
    sq = e * e;
    cp = sq;
    q = cp * lbl_1_rodata_C8;
    fn_1_16BA0(&c->look, &c->pose, &c->target, (f32)q);
    return c->ramp.cur > c->ramp.total;
}
#pragma cplusplus reset

/* Camera controller state: follow the framed target pose, switch state when the ramp ends. */
void fn_1_E34(M783CAMCTL *c)
{
    fn_1_F10(c, &c->target);
    if (fn_1_1380(c)) {
        M783_SET_CB(c->state, *(M783PTMF *)lbl_1_data_24);
    }
}

/* Camera controller state: blends from the current look to the framed pose a tenth of the way. */
void fn_1_EB4(M783CAMCTL *c)
{
    M783POSE cur;
    M783POSE tgt;

    fn_1_16B3C(&c->look, &cur);
    fn_1_F10(c, &tgt);
    fn_1_16BA0(&c->look, &cur, &tgt, lbl_1_rodata_B0);
}

/* Camera controller state: runs the ramp, switch state when it ends. */
void fn_1_125C(M783CAMCTL *c)
{
    if (fn_1_1380(c)) {
        M783_SET_CB(c->state, *(M783PTMF *)lbl_1_data_3C);
    }
}

/* Initialises the globals of the split-view module (bss_0..bss_20) and registers the vector's destructor. */
void fn_1_18F0(void)
{
    lbl_1_bss_0 = MinToFrames(5);
    lbl_1_bss_4 = 1800;
    lbl_1_bss_8 = lbl_1_rodata_D4;
    lbl_1_bss_C = lbl_1_rodata_D8;
    lbl_1_bss_10 = (f32)tan(lbl_1_rodata_E0);
    {
        M783CAMVEC *v = &lbl_1_bss_20;
        M783CAMVEC *v2 = v;
        M783CAMVEC *v3;

        v2->cap = 0;
        v2->count = 0;
        v2->data = NULL;
        v3 = v;
        fn_1_148BC(v3, (void *)fn_1_1B58, (void **)lbl_1_bss_14);
    }
}

/* Tree erase family. Three std::map/set instantiations share one shape. The tail helpers are
 * empty (allocator/header accessors); only OpDelete does work. */

void fn_1_1AB00(M783TREE *m, M783TNODE *n);
void fn_1_1F394(M783TREE *m, M783TNODE *n);
void fn_1_1F994(M783TREE *m, M783TNODE *n);

void fn_1_1CDB8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1CDE4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_20554(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

#pragma dont_inline off
/* Destructor of a map object whose tree starts at +0 (header size at +0, root at +4). */
M783TREE *fn_1_1CC54(M783TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            M783TNODE **p = M783_TreeRoot(m);

            if (*p != 0) {
                M783TNODE **q = M783_TreeRoot(m);

                fn_1_1AB00(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

typedef struct M783TreeHolder_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ M783TREE tree;
} M783TREEHOLDER;

/* Same, with the map at +4 (a base class at +0). */
M783TREEHOLDER *fn_1_18E78(M783TREEHOLDER *p, s16 del)
{
    if (p != 0) {
        if ((u8 *)p + 4 != 0) {
            if ((u8 *)p + 4 != 0) {
                M783TNODE **r = &((M783TREE *)((u8 *)p + 4))->root;
                M783TNODE **r1 = r;

                if (*r1 != 0) {
                    M783TNODE **q = &((M783TREE *)((u8 *)p + 4))->root;
                    M783TNODE **q1 = q;

                    fn_1_1AB00((M783TREE *)((u8 *)p + 4), *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline on

void fn_1_1CE0C(s32 unused, M783TREEHOLDER *volatile thisP)
{
    fn_1_18E78(thisP, -1);
}

#pragma dont_inline on
#define ERASE3(NAME, A, B, C, D, T1, T2, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     B(A(m), &(c)->pair);     D(C(m), (c), 1);

#define ERASE2(NAME, A, B, C, D, T1, T2, b)     (b);     (b);     if ((b)->left != 0) {         M783TNODE *c = (b)->left;         ERASE3(NAME, A, B, C, D, T1, T2, c)     }     if ((b)->right != 0) {         M783TNODE *c = (b)->right;         ERASE3(NAME, A, B, C, D, T1, T2, c)     }     A(m);     C(m);     OpDelete(b);

#define ERASE1(NAME, A, B, C, D, T1, T2, a)     (a);     (a);     (a);     if ((a)->left != 0) {         M783TNODE *b = (a)->left;         ERASE2(NAME, A, B, C, D, T1, T2, b)     }     if ((a)->right != 0) {         M783TNODE *b = (a)->right;         ERASE2(NAME, A, B, C, D, T1, T2, b)     }     T1(m);     T2(&m->root);     OpDelete(a);

#define ERASE_FN(NAME, A, B, C, D, T1, T2)     void NAME(M783TREE *m, M783TNODE *volatile n)     {         if (n->left != 0) {             M783TNODE *a = n->left;             ERASE1(NAME, A, B, C, D, T1, T2, a)         }         if (n->right != 0) {             M783TNODE *a = n->right;             ERASE1(NAME, A, B, C, D, T1, T2, a)         }         (void)n;         OpDelete(n);     }

ERASE_FN(fn_1_1F994, fn_1_1FDFC, fn_1_205A8, fn_1_1FDF4, fn_1_20580, fn_1_20550, fn_1_2054C)
ERASE_FN(fn_1_1F394, fn_1_1F7FC, fn_1_2057C, fn_1_1F7F4, fn_1_20554, fn_1_20548, fn_1_20544)
ERASE_FN(fn_1_1AB00, fn_1_1A95C, fn_1_1CDE0, fn_1_1A954, fn_1_1CDB8, fn_1_1CDA8, fn_1_1CDA4)

/* Event map (map<s32, set<functor*>>) erase. */
#define EV_ERASE3(c)     if ((c)->left != 0) {         fn_1_1A18C(m, (c)->left);     }     if ((c)->right != 0) {         fn_1_1A18C(m, (c)->right);     }     fn_1_1CE0C((s32)fn_1_1A968(m), (M783TREEHOLDER *)&(c)->pair);     fn_1_1CDE4(fn_1_1A960(m), (c), 1);

#define EV_ERASE2(b)     if ((b)->left != 0) {         EVNODE *c = (b)->left;         EV_ERASE3(c)     }     if ((b)->right != 0) {         EVNODE *c = (b)->right;         EV_ERASE3(c)     }     fn_1_1A968(m);     fn_1_18E78((M783TREEHOLDER *)&(b)->pair, -1);     fn_1_1A960(m);     OpDelete(b);

#define EV_ERASE1(a)     if ((a)->left != 0) {         EVNODE *b = (a)->left;         EV_ERASE2(b)     }     if ((a)->right != 0) {         EVNODE *b = (a)->right;         EV_ERASE2(b)     }     fn_1_1CDB4(m);     if (&(a)->pair != 0) {         fn_1_1CC54((M783TREE *)&(a)->pair.set, -1);     }     fn_1_1CDB0(&m->root);     OpDelete(a);

#define XFN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1AB00((M783TREE *)s, (M783TNODE *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1AB00((M783TREE *)s, (M783TNODE *)(c)->right); \
    } \
    fn_1_1CDE0(fn_1_1A95C(s), &(c)->key); \
    fn_1_1CDB8(fn_1_1A954(s), (c), 1);

/* MATCH HACK */
#define XFN_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        XFN_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        XFN_ERASE3(C1) \
    } \
    fn_1_1A95C(s); \
    (void)(b); \
    fn_1_1A954(s); \
    OpDelete(b);

#define XFN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        XFN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        XFN_ERASE2(B1, C2, C3) \
    } \
    fn_1_1CDA8(s); \
    (void)(a); \
    fn_1_1CDA4(&s->root); \
    OpDelete(a);

#define XEV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1A18C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1A18C(m, (c)->right); \
    } \
    fn_1_1CE0C((s32)fn_1_1A968(m), (M783TREEHOLDER *)&(c)->pair); \
    fn_1_1CDE4(fn_1_1A960(m), (c), 1);

#define XEV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        XEV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        XEV_ERASE3(C1) \
    } \
    fn_1_1A968(m); \
    fn_1_18E78((M783TREEHOLDER *)&(b)->pair, -1); \
    fn_1_1A960(m); \
    OpDelete(b);

#define XEV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        XEV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        XEV_ERASE2(B1, C2, C3) \
    } \
    fn_1_1CDB4(m); \
    if (&(a)->pair != 0) { \
        fn_1_1CC54((M783TREE *)&(a)->pair.set, -1); \
    } \
    fn_1_1CDB0(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_1A18C(EVMAP *m, EVNODE *n)
{
    EVNODE *volatile rc0;
    EVNODE *volatile rc1;
    EVNODE *volatile rc2;
    EVNODE *volatile rc3;
    FNNODE *volatile fc0;
    FNNODE *volatile fc1;
    FNNODE *volatile fc2;
    FNNODE *volatile fc3;
    EVMAP *volatile t18;
    FNNODE **volatile t14;
    FNNODE **volatile t10;
    void *volatile tc;
    FNNODE **volatile t8;
    FNNODE *root;
    FNNODE *fb0;
    FNNODE *fb1;
    EVNODE *lb0;
    EVNODE *lb1;
    EVNODE *rb0;
    EVNODE *rb1;
    EVNODE *lc0;
    EVNODE *lc1;
    EVNODE *lc2;
    EVNODE *lc3;

    if (n->left != 0) {
        EVNODE *a = n->left;
        XEV_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        XEV_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1CDAC(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    XFN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    OpDelete(n);
}
#undef s
#undef XFN_ERASE1
#undef XFN_ERASE2
#undef XFN_ERASE3
#undef XEV_ERASE1
#undef XEV_ERASE2
#undef XEV_ERASE3

/* Object registry singleton (bss_2C): type -> list head of objects, type -> pre hook, type -> post hook. */
typedef struct M783Reg_s {
    /* 0x00 */ M783TREE types;
    /* 0x10 */ M783TREE pre;
    /* 0x20 */ M783TREE post;
} M783REG;

typedef struct M783TIter_s {
    M783TNODE *n;
} M783TIT;

#pragma dont_inline off
static u8 M783_ListEmpty(LNODE *h)
{
    if (h->next == h && h->next == h->prev) {
        return 1;
    }
    return 0;
}
#pragma dont_inline on

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E270 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_1A0D4(const __node_base *&position);
extern "C" void fn_1_206C4(Node *self, s16 mode);
extern "C" void fn_1_1F994(__hook_map *self, void *node);
extern "C" void fn_1_1F394(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1E270(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_1A0D4(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_206C4(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1F994(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1F994(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1F394(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_2C = 0;
        }
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
static M783QENT *M783_QEntDtor(M783QENT *x)
{
    return x;
}

/* Queue clear: destroys the entries back to front and sets the count to 0. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D038 {
extern "C" void fn_1_1D038(__vector<__words<4> > *self)
{
    __words<4> *first = self->storage_ref();
    __words<4> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Event queue dtor. */
M783PQ *fn_1_1CFAC(M783PQ *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1D038(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Event hub owner dtor: drops the hub (bss_180), its queue and map, clears bss_34. */
void *fn_1_19104(void *self, s16 del)
{
    if (self != 0) {
        M783EVHUB *tmp = lbl_1_bss_180;
        M783EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_180 = 0;
            if ((M783PQ *)&hub->queue != 0) {
                if ((M783PQ *)&hub->queue != 0) {
                    if ((M783PQ *)&hub->queue != 0) {
                        fn_1_1CFAC((M783PQ *)&hub->queue, 0);
                    }
                }
            }
            if (hub != 0) {
                if (hub != 0) {
                    EVNODE **r = &hub->map.root;
                    EVNODE **r1 = r;

                    if (*r1 != 0) {
                        EVNODE **q = &hub->map.root;
                        EVNODE **q1 = q;

                        fn_1_1A18C(&hub->map, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_34 = 0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Base shell destructor: winners of a non-battle minigame get the 10 coin bonus, clears ShellInst. */
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_1538;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *tmp = ShellInst;
            GAMESHELL *t2 = tmp;
            GAMESHELL *shell = t2;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(GAME_FLAG_BATTLE_MG)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            ShellInst = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern void *fn_1_27094(void *thisP, s16 del);
extern void *fn_1_269D0(void *thisP, s16 del);

/* Game object destructor (vtable data_F8 slot 2): destroys the game data, the event base, the thread base, then the shell. */
M783GAME *fn_1_2934(M783GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_F8;
        *(void **)thisP->thread = lbl_1_data_F8 + 0x18;
        thisP->eventVtbl = lbl_1_data_F8 + 0x28;
        if ((u8 *)&thisP->data != 0) {
            M783GAMEDATA *d = thisP->data;

            if (d != 0) {
                fn_1_2694(d->view, -1);
                fn_1_27094(d->timer, -1);
                fn_1_1E270((M783REG *)d->sub, -1);
                fn_1_19104(d, -1);
                OpDelete(d);
            }
        }
        fn_1_19778(&thisP->eventVtbl, 0);
        fn_1_269D0(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* init_genrand: seeds the twister state. */
void fn_1_237F8(M783MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* RandSeed: seeds the game RNG (bss_1A0). */
void fn_1_2578C(u32 volatile seed)
{
    fn_1_237F8((M783MT *)lbl_1_bss_1A0, seed);
}

/* Red-black tree rotations and insert fixup (shared by every map/set instantiation, node = M783TNODE). */
#pragma dont_inline off
static M783TNODE *M783_ParentOf(M783TNODE *n)
{
    return (M783TNODE *)(n->parent & ~1);
}

static u8 M783_IsRed(M783TNODE *n)
{
    return (n->parent & 1) != 0;
}

#define TNODE_PARR(n) ((M783TNODE *)((n)->parent & ~1))

void fn_1_14614(M783TNODE *x, M783TNODE **root);
void fn_1_1454C(M783TNODE *x, M783TNODE **root);

/* Red-black insert fixup. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1410C {
extern "C" void fn_1_14614(__node_base *p, __node_base *&root);
extern "C" void fn_1_1454C(__node_base *p, __node_base *&root);
extern "C" void fn_1_1410C(__node_base *p, __node_base *root)
{
    p->set_color(red);
    while (p != root && p->parent->color() == red) {
        if (p->parent == p->parent->parent->left) {
            __node_base *uncle = p->parent->parent->right;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->right) {
                    p = p->parent;
                    fn_1_14614(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1454C(p->parent->parent, root);
            }
        } else {
            __node_base *uncle = p->parent->parent->left;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->left) {
                    p = p->parent;
                    fn_1_1454C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_14614(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Left rotation: the right child moves up. */
void fn_1_14614(M783TNODE *x, M783TNODE **root)
{
    M783TNODE *y = x->right;

    if (*root == x) {
        *root = y;
    }
    x->right = y->left;
    if (y->left != 0) {
        u32 *pf = &y->left->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        M783TNODE *p1 = TNODE_PARR(x);

        if (x == p1->left) {
            M783TNODE *p2 = TNODE_PARR(x);

            p2->left = y;
        } else {
            M783TNODE *p3 = TNODE_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Right rotation: the left child moves up. */
void fn_1_1454C(M783TNODE *x, M783TNODE **root)
{
    M783TNODE *y = x->left;

    if (*root == x) {
        *root = y;
    }
    x->left = y->right;
    if (y->right != 0) {
        u32 *pf = &y->right->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        M783TNODE *p1 = TNODE_PARR(x);

        if (x == p1->left) {
            M783TNODE *p2 = TNODE_PARR(x);

            p2->left = y;
        } else {
            M783TNODE *p3 = TNODE_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}
#pragma dont_inline on

typedef struct M783TIns_s {
    M783TNODE *it;
    u8 ok;
} M783TINS;

M783TNODE *fn_1_1FF94(M783TREE *m, M783TNODE *parent, u8 left, u8 upd, M783TPAIR *pair);

#pragma dont_inline off
static u8 M783_KeyLess(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static M783TNODE **M783_TreeRoot2(M783TREE *m)
{
    M783TNODE **p = &m->root;

    return p;
}

/* map::insert(pair): finds the slot by key and inserts unless the key exists. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F800 {
extern "C" const bool lbl_1_data_14CE;
extern "C" const bool lbl_1_data_14CF;
extern "C" __int_map::node *fn_1_1FF94(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1F800(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1FF94(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_14CE);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_14CF);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FF94 {
extern "C" char lbl_1_data_14ED[];
extern "C" void fn_1_1410C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1507[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_14ED> __map_lbl_1_data_14ED;
extern "C" __map_lbl_1_data_14ED::node *fn_1_1FF94(__map_lbl_1_data_14ED *self, __map_lbl_1_data_14ED::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1507);
    }
    __map_lbl_1_data_14ED::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1410C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* List insert: links `this` in front of `pos` in a circular list. */
void fn_1_2077C(LNODE *thisP, LNODE *pos)
{
    LNODE *p = pos;

    thisP->next = p;
    thisP->prev = p->prev;
    p->prev->next = thisP;
    p->prev = thisP;
}

#pragma dont_inline off
static u8 M783_KeyLessV(u8 *volatile self, s32 a, s32 b)
{
    return a < b;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EF10 {
extern "C" __iterator fn_1_1EF10(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Adds an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_1E49C(M783REG *reg, M783OBJ *obj)
{
    M783TINS ins;
    M783TPAIR pair;
    M783TIT it;
    M783TIT found;
    s32 key;
    M783TNODE *volatile end; // MATCH HACK
    volatile s32 tmpk;
    LNODE *volatile hv;
    M783TINS *pi;
    LNODE *head;
    LNODE *h2;
    M783TPAIR *pp;
    LNODE *lst;
    s32 kt2;
    LNODE *h3;
    M783TNODE *e2;
    s32 kt;
    M783TNODE **e1;

    kt = obj->type;
    key = kt;
    fn_1_1EF10(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (M783TNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_206B8((void **)h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1F800(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_2077C((LNODE *)obj, lst);
}

/* Base object ctor: list node, vtable data_14B0, type key, registers in the registry (bss_2C). */
M783OBJ *fn_1_1E018(M783OBJ *thisP, s32 volatile type)
{
    M783OBJ *base = thisP;
    M783REG *tmp;
    M783REG *reg;

    fn_1_206B8((void **)base);
    thisP->vtbl = (void **)lbl_1_data_14B0;
    thisP->type = type;
    tmp = (M783REG *)lbl_1_bss_2C;
    reg = tmp;
    fn_1_1E49C(reg, thisP);
    return thisP;
}

/* Functor ctor: base vtable then derived. */
void fn_1_1975C(M783FUNCTOR *f)
{
    f->vtbl = lbl_1_data_1430;
    f->vtbl = lbl_1_data_1420;
}

/* Ramp: restart from the current value to `to` over `total` frames. */
void fn_1_1AB8(M783RAMP *r, f32 to, s32 total)
{
    fn_1_1AFC(r, r->value, to, total);
}

/* ===== Job r1p3: small helpers (view mask, look defaults, tree/list leaves) ===== */

extern f32 lbl_1_rodata_7A8;
extern f32 lbl_1_rodata_7AC;
extern f32 lbl_1_rodata_7B0;

/* Enable (all bits) or disable the second sound/view table switch (data_690). */
void fn_1_12CAC(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_690 = v;
}

/* Clear bits in the split view mask (bss_158). */
void fn_1_12D44(u16 mask)
{
    lbl_1_bss_158[0] &= ~mask;
}

/* Split-view layout presets. */
void fn_1_12BAC(s32 mode)
{
    fn_1_12E7C(2);
    switch (mode) {
        case 0:
            fn_1_12CAC(1);
            fn_1_12D68(2.057143f);
            fn_1_12D24(1);
            fn_1_12D44(2);
            break;
        case 1:
            fn_1_12CAC(1);
            fn_1_12D68(0.6333333f);
            fn_1_12D24(1);
            fn_1_12D44(2);
            break;
        case 2:
            fn_1_12CAC(1);
            fn_1_12D68(1.0857143f);
            fn_1_12D24(1);
            fn_1_12D44(14);
            break;
        case 3:
            fn_1_12CAC(0);
            fn_1_12D68(0.3f);
            fn_1_12D24(1);
            fn_1_12D44(14);
            break;
    }
}

/* Default look: up = (0, 1, 0), pos = (0, 0, z), target = origin. */
void fn_1_15534(M783LOOK *look)
{
    look->up.x = lbl_1_rodata_7A8;
    look->up.y = lbl_1_rodata_7AC;
    look->up.z = lbl_1_rodata_7A8;
    look->pos.x = lbl_1_rodata_7A8;
    look->pos.y = lbl_1_rodata_7A8;
    look->pos.z = lbl_1_rodata_7B0;
    look->target.x = lbl_1_rodata_7A8;
    look->target.y = lbl_1_rodata_7A8;
    look->target.z = lbl_1_rodata_7A8;
}

/* Look holder: a look plus three flag bits. */
typedef struct M783LookEx_s {
    /* 0x00 */ M783LOOK look;
    /* 0x24 */ u8 f0 : 1;
    /* 0x24 */ u8 f1 : 1;
    /* 0x24 */ u8 f2 : 1;
} M783LOOKEX;

/* Look holder ctor: flags 0/0/1 and the default look. */
M783LOOKEX *fn_1_188DC(M783LOOKEX *p)
{
    p->f0 = 0;
    p->f1 = 0;
    p->f2 = 1;
    fn_1_15534(&p->look);
    return p;
}

/* Empty map header: size 0, no root, comparator byte copied, begin = end(). */
void fn_1_1B1A0(M783TREE *m, u8 *cmp)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = (M783TNODE **)&m->cmp;

        *bp = r;
    }
}

/* Error path: prints a message and aborts. */
void fn_1_1DFDC(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* Allocator for 16 byte elements. */
void *fn_1_1CF48(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1459);
        fn_800F6464();
    }
    return p;
}

/* Construct a copy of *src at dst (placement new). */
void fn_1_1CF14(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* Node colour: is it red? */
u8 fn_1_1BC9C(M783TNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* Set or clear the colour bit of a node. */
void fn_1_1BC70(M783TNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* Same on a bare parent word. */
void fn_1_1BC44(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

#pragma dont_inline off
/* Sound view table presets for the split layouts. */
void fn_1_F898(s32 layout)
{
    switch (layout) {
        case 0:
            fn_1_F838(1, 0x30, 0x50, 1.2f);
            break;
        case 1:
            fn_1_F838(3, 0x30, 0x50, 2.3999999f);
            break;
        case 2:
            fn_1_F838(1, 0x30, 0x40, 0.59999996f);
            fn_1_F838(2, 0x40, 0x50, 0.59999996f);
            break;
        case 3:
            fn_1_F838(5, 0x30, 0x40, 1.2f);
            fn_1_F838(0xA, 0x40, 0x50, 1.2f);
            break;
        case 4:
            fn_1_F838(1, 0x30, 0x38, 0.29999998f);
            fn_1_F838(2, 0x38, 0x40, 0.29999998f);
            fn_1_F838(4, 0x40, 0x48, 0.29999998f);
            fn_1_F838(8, 0x48, 0x50, 0.29999998f);
            break;
    }
}

#pragma dont_inline on

/* Camera view controller ctor: view index `idx` (Hu3D camera bit 1 << idx), registered in the controller list (bss_20). */
M783CAMCTL *fn_1_A14(M783CAMCTL *thisP, s32 idx)
{
    M783CAMCTL **end;

    fn_1_1E018(&thisP->base, 4);
    thisP->base.vtbl = (void **)lbl_1_data_48;
    thisP->state = *(M783PTMF *)lbl_1_data_C;
    thisP->extra = (void *)idx;
    thisP->cam = 1 << idx;
    thisP->pose = lbl_1_rodata_10[0];
    thisP->target = thisP->pose;
    fn_1_1AB8(&thisP->ramp, lbl_1_rodata_64, 0);
    fn_1_188DC((M783LOOKEX *)thisP->trail);
    end = lbl_1_bss_20.data + lbl_1_bss_20.count;
    fn_1_1538((M783INTVEC *)&lbl_1_bss_20, (s32 *)end, 1, (s32 *)&thisP);
    fn_1_16A9C(&thisP->look, &thisP->pose);
    fn_1_16A9C((M783LOOK *)thisP->trail, &lbl_1_rodata_10[1]);
    return thisP;
}
/* ===== Types shared by the job r1p4 functions (job r1p4) ===== */
/* Model record: just the Hu3D model id (same as m784DLL M784MODELREC). */
typedef struct M783ModelRec_s {
    /* 0x00 */ s16 model;
} M783MODELREC;

/* std::vector<s16> layout. */
typedef struct M783S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M783S16VEC;


struct M783ModelObj_s;
u16 fn_1_C8C(M783CAMCTL *thisP, Vec *pos, f32 radius);
u16 fn_1_288(Vec *pos, f32 radius);
/* ===== Prototypes for the model wrapper (job r1p4); defined at the end of the file so the callers keep a bl ===== */
extern M783MODELREC *fn_1_21CE8(M783MODELREC *thisP, s32 dataNum);
extern void fn_1_21D2C(M783MODELREC *thisP, s32 dataNum);
extern s16 fn_1_2214C(M783MODELREC *thisP, s16 id);
extern void fn_1_22194(M783MODELREC *thisP, s32 attr);
extern void fn_1_22560(M783MODELREC *thisP, u16 bit);
extern void fn_1_22528(M783MODELREC *thisP, s16 layer);
extern void fn_1_2366C(M783MODELREC *thisP);
extern void *fn_1_DB20(void *thisP, s16 del);
extern Vec *fn_1_22FF8(M783MODELREC *thisP, char *objName, Vec *out);
extern void fn_1_222B4(M783MODELREC *thisP, Vec *v);
extern void fn_1_223D4(M783MODELREC *thisP, f32 y);
extern void fn_1_22E10(M783MODELREC *thisP, char *objName);
extern s32 fn_1_2264C(M783MODELREC *thisP, u8 dynamicF);
extern void fn_1_23048(M783MODELREC *thisP, f32 t);
extern f32 fn_1_25868(f32 scale);
extern void *fn_1_3C7C(void *thisP, s16 del);
extern void fn_1_3FC4(M783S16VEC *v, u32 n, u16 *valp);
extern void fn_1_40C0(M783S16VEC *v, u16 *pos, u32 n, u16 *val);

/* ===== Event hub containers: copy, insert, add listener (job r1p4) ===== */

typedef struct M783FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M783EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

#pragma dont_inline on
extern FNNODE *fn_1_1B554(FNSET *dst, FNNODE *src);
extern void fn_1_1AB00(M783TREE *m, M783TNODE *n);
extern EVPAIR *fn_1_1CBFC(EVPAIR *out, s32 key, FNSET *set);
extern void fn_1_1CE38(void *alloc, void *dst, void *src);
extern EVPAIR *fn_1_1CE8C(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_1CED8(FNSET *dst, FNSET *src);
extern FNSET *fn_1_1B09C(FNSET *dst, FNSET *src);
extern EVNODE *fn_1_1B2C8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_1B408(FNSET *s, FNNODE *parent, u8 left, u8 upd, M783FUNCTOR **key);
extern EVINS *fn_1_1A96C(EVINS *out, EVMAP *m, EVPAIR *pair);
extern FNINS *fn_1_1AF60(FNINS *out, FNSET *s, M783FUNCTOR **key);
extern void fn_1_1B1A0(M783TREE *m, u8 *cmp);

#pragma dont_inline off
static FNNODE **FnBegin(FNSET *s)
{
    return &s->begin;
}

static void SetParent(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* Set copy constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B09C {
extern "C" __ptr_set::node *fn_1_1B554(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_1B09C(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_1B554(self, other.root());
        self->root()->parent = reinterpret_cast<__node_base *>(&self->tail());
        self->front() = static_cast<__ptr_set::node *>(__leftmost(self->root()));
    } else {
        self->front() = reinterpret_cast<__ptr_set::node *>(&self->tail());
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on


#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1CF48(fn_1_1A954(dst), 1, 0); \
    c->left = c->right = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1B554(dst, (s)->left); \
        fn_1_1BCCC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1B554(dst, (s)->right); \
        fn_1_1BCCC(&c->right->parent, (u32)c); \
    } \
    fn_1_1CF14(fn_1_1A95C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1BC70((M783TNODE *)c, fn_1_1BC9C((M783TNODE *)(s))); \
    { FNNODE *volatile ct = c; par->fld = ct; } \
    SetParentI(&par->fld->parent, (u32)par);

#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE **volatile pr1 = &dst->root; \
        FNNODE **volatile pr = pr1; \
        FNNODE *volatile t; \
        FNNODE *volatile tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_1DFDC(lbl_1_data_1459); \
        } \
        t = tmp; \
        p = t; \
    } \
    p->left = p->right = 0; \
    if ((s)->left != 0) { \
        FNNODE *ls = (s)->left; \
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        M783FUNCTOR **kp = &p->key; \
        fn_1_1A95C(dst); \
        kp = (M783FUNCTOR **)fn_1_1DFD4(4, (s32)kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1BC9C((M783TNODE *)(s)); \
        fn_1_1BC44(&p->parent, red != 0); \
    } \
    { FNNODE *volatile ct = p; par->fld = ct; } \
    SetParentI(&par->fld->parent, (u32)par);

#pragma dont_inline off
static void SetParentI(u32 *volatile p, u32 volatile v)
{
    u32 *volatile q = p;

    *p = v | (*p & 1);
}

static u8 NodeRedI(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* Copies a listener set subtree. */
#pragma dont_inline on
FNNODE *fn_1_1B554(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M783FUNCTOR **volatile vb0;
    FNNODE *volatile vac;
    FNNODE *volatile va8;
    FNNODE **volatile va4;
    FNNODE *volatile va0;
    FNNODE *volatile v9c;
    FNNODE *volatile v98;
    u32 *volatile v94;
    u32 volatile v90;
    FNNODE *volatile v8c;
    u32 *volatile v88;
    u32 volatile v84;
    M783FUNCTOR **volatile v80;
    M783FUNCTOR **volatile v7c;
    FNNODE *volatile v78;
    FNNODE **volatile v74;
    FNNODE *volatile v70;
    FNNODE *volatile v6c;
    FNNODE *volatile v68;
    u32 *volatile v64;
    u32 volatile v60;
    FNNODE *volatile v5c;
    u32 *volatile v58;
    u32 volatile v54;
    M783FUNCTOR **volatile v50;
    M783FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M783FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M783FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M783FUNCTOR **volatile v10;
    u8 volatile v0c;
    u8 volatile v0b;
    u8 volatile v0a;
    u8 volatile v09;
    u8 volatile v08;
    FNNODE *top;
    FNNODE *s2a;
    FNNODE *s2b;
    FNNODE *p2a;
    FNNODE *p2b;
    FNNODE *c3a;
    FNNODE *c3b;
    FNNODE *c3c;
    FNNODE *c3d;
    FNNODE *ls1;
    FNNODE *ls2;
    FNNODE *ls3;
    FNNODE *ls4;

    v44 = &dst->root;
    vc4 = v44;
    vbc = OpNew(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_1459);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = OpNew(0x10);
        if (v9c == 0) {
            fn_1_1DFDC(lbl_1_data_1459);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1CF48(fn_1_1A954((FNSET *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1B554(dst, ls1->left);
                fn_1_1BCCC(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1B554(dst, ls1->right);
                fn_1_1BCCC(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1CF14(fn_1_1A95C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1BC70((M783TNODE *)c3a, fn_1_1BC9C((M783TNODE *)ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1CF48(fn_1_1A954((FNSET *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1B554(dst, ls2->left);
                fn_1_1BCCC(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1B554(dst, ls2->right);
                fn_1_1BCCC(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1CF14(fn_1_1A95C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1BC70((M783TNODE *)c3b, fn_1_1BC9C((M783TNODE *)ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1A95C(dst);
        if ((v80 = (M783FUNCTOR **)fn_1_1DFD4(4, (s32)v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M783FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1BC9C((M783TNODE *)s2a);
        v2c = v78 = p2a;
        fn_1_1BC44(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = OpNew(0x10);
        if (v6c == 0) {
            fn_1_1DFDC(lbl_1_data_1459);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1CF48(fn_1_1A954((FNSET *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1B554(dst, ls3->left);
                fn_1_1BCCC(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1B554(dst, ls3->right);
                fn_1_1BCCC(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1CF14(fn_1_1A95C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1BC70((M783TNODE *)c3c, fn_1_1BC9C((M783TNODE *)ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1CF48(fn_1_1A954((FNSET *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1B554(dst, ls4->left);
                fn_1_1BCCC(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1B554(dst, ls4->right);
                fn_1_1BCCC(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1CF14(fn_1_1A95C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1BC70((M783TNODE *)c3d, fn_1_1BC9C((M783TNODE *)ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1A95C(dst);
        if ((v50 = (M783FUNCTOR **)fn_1_1DFD4(4, (s32)v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M783FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1BC9C((M783TNODE *)s2b);
        v14 = v48 = p2b;
        fn_1_1BC44(&v48->parent, v0a != 0);
        va8 = p2b;
        top->right = va8;
        vb4 = &top->right->parent;
        *vb4 = (u32)top | (*vb4 & 1);
    }
    v10 = &top->key;
    if ((vb0 = v10) != 0) {
        *vb0 = src->key;
    } else {
        (void)top;
    }
    v09 = (u8)((src->parent & 1) != 0);
    v08 = (u8)(v09 & 0xFF);
    v0c = v08;
    if (v0c != 0) {
        top->parent |= 1;
    } else {
        top->parent &= ~1;
    }
    return top;
}
#pragma dont_inline off
#pragma dont_inline on

void *fn_1_1A954(void *obj)
{
    return (u8 *)obj + 4;
}

void *fn_1_1A95C(void *m)
{
    return m;
}

void fn_1_1BCCC(u32 *obj, u32 val)
{
    *obj = val | (*obj & 1);
}

s32 fn_1_1DFD4(s32 a, s32 b)
{
    return b;
}


#pragma dont_inline on

/* map value_type(key, set). */
EVPAIR *fn_1_1CBFC(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1B09C(dst, set);
    return self;
}

FNSET *fn_1_1CED8(FNSET *dst, FNSET *src)
{
    fn_1_1B09C(dst, src);
    return dst;
}

EVPAIR *fn_1_1CE8C(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1CED8(&dst->set, &src->set);
    return dst;
}

/* Placement copy of a map value_type. */
void fn_1_1CE38(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1CE8C(p, srcv);
    }
}

/* Allocates an event map node (0x1C bytes), links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B2C8 {
extern "C" char lbl_1_data_1459[];
extern "C" void fn_1_1410C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1473[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1CE38(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1459> __map_lbl_1_data_1459;
extern "C" __map_lbl_1_data_1459::node *fn_1_1B2C8(__map_lbl_1_data_1459 *self, __map_lbl_1_data_1459::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1473);
    }
    __map_lbl_1_data_1459::node *added = self->node_alloc().allocate(1);
    fn_1_1CE38(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1410C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A96C {
extern "C" const bool lbl_1_data_1442;
extern "C" const bool lbl_1_data_1443;
extern "C" __int_map::node *fn_1_1B2C8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1A96C(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1B2C8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1442);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1443);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Allocates a set node (0x10 bytes), links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B408 {
extern "C" char lbl_1_data_1459[];
extern "C" void fn_1_1410C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1473[];
typedef __tree<u32, less<u32>, lbl_1_data_1459> __set_lbl_1_data_1459;
extern "C" __set_lbl_1_data_1459::node *fn_1_1B408(__set_lbl_1_data_1459 *self, __set_lbl_1_data_1459::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1473);
    }
    __set_lbl_1_data_1459::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1410C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1AF60 {
extern "C" const bool lbl_1_data_1440;
extern "C" const bool lbl_1_data_1441;
extern "C" __ptr_set::node *fn_1_1B408(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_1AF60(__ptr_set *self, const u32 &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__ptr_set::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__ptr_set::node *>(before)->value, value)) {
        p = fn_1_1B408(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1440);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1441);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18CCC {
extern "C" void fn_1_1AB00(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1B1A0(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_1B09C(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_1AF60(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1B1A0(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_1B09C(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1AB00(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_1AF60(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1CBFC(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_19FC8(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1A96C(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_19FC8(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1A96C(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_18CCC(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1CBFC(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline on

/* Registers listener `f` with the event hub for `key`. */
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_19864(void *f, s32 key)
{
    M783EVHUB *hub;
    M783EVHUB *tmp = lbl_1_bss_180;

    hub = tmp;
    fn_1_18CCC(&hub->map, key, (M783FUNCTOR *)f);
}

/* ===== Split-view controller ctor, ring of bit models, world build (job r1p4) ===== */

/* Vector ctor: three words cleared. */
#pragma dont_inline off
void fn_1_3C4C(M783VEC *thisP)
{
    M783VEC *s = thisP;

    s->unk0 = 0;
    s->count = 0;
    s->data = 0;
}
#pragma dont_inline on

#pragma dont_inline off
static s32 *IVecBegin(M783INTVEC *v)
{
    s32 **p = &v->data;

    return *p;
}

static s32 *IVecEnd(M783INTVEC *v)
{
    s32 **p = &v->data;

    return *p + v->count;
}

/* Frees the buffer of an int vector. */
static void IVecFreeBuf(M783INTVEC *v)
{
    s32 **qq;
    s32 *const *pp = &v->data;

    if (*pp != 0) {
        s32 *dd;

        qq = &v->data;
        dd = *qq;
        OpDelete(dd);
    }
}
#pragma dont_inline on

/* Model holder (size 0x10): model record plus a vector of child model objects at +4. */
typedef struct M783Hold_s {
    /* 0x00 */ M783MODELREC model;
    /* 0x04 */ M783INTVEC vec;
} M783HOLD;

/* World object (type 5, size 0x60). */
typedef struct M783World_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783MODELREC model;
    /* 0x14 */ M783HOLD hold;
    /* 0x24 */ M783VEC v24;
    /* 0x30 */ M783VEC v30;
    /* 0x3C */ M783VEC v3C;
    /* 0x48 */ M783VEC arr[2];
} M783WORLD;

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern f32 lbl_1_rodata_5E8;
extern f32 lbl_1_rodata_68;
extern f32 lbl_1_rodata_6C;
extern f32 lbl_1_rodata_70;
extern f32 lbl_1_rodata_74;
extern M783SPLITCTL *fn_1_0(M783SPLITCTL *thisP);
extern void fn_1_DE5C(void);
struct M783Hold_s;
extern struct M783Hold_s *fn_1_D66C(struct M783Hold_s *thisP);
extern void fn_1_D840(struct M783Hold_s *thisP);
extern M783MODELREC *fn_1_DA54(M783MODELREC *thisP, Vec *pos);
extern void fn_1_345C(M783WORLD *thisP);
extern void fn_1_38DC(M783WORLD *thisP);
extern void fn_1_39A4(M783WORLD *thisP);

#pragma dont_inline off
/* Inner vector ctor level. */
static void M783_VecCtorW(M783VEC *q)
{
    fn_1_3C4C(q);
}

/* World object: the main model, the holder, five vectors, then the setup that follows. */
M783WORLD *fn_1_3084(M783WORLD *thisP)
{
    s32 lit;
    M783VEC *ap;
    M783VEC *bp;
    M783VEC *cp;
    M783VEC *aq;
    M783VEC *bq;

    lbl_1_bss_38 = (M783PATHTBL *)thisP;
    fn_1_1E018(&thisP->base, 5);
    thisP->base.vtbl = (void **)lbl_1_data_15C;
    fn_1_21CE8(&thisP->model, 0xA10000);
    fn_1_D66C(&thisP->hold);
    ap = &thisP->v24;
    aq = ap;
    M783_VecCtorW(aq);
    bp = &thisP->v30;
    bq = bp;
    M783_VecCtorW(bq);
    {
        cp = &thisP->v3C;

        fn_1_3C4C(cp);
    }
    __construct_array(thisP->arr, fn_1_3C4C, fn_1_3C7C, 0xC, 2);
    fn_1_22560(&thisP->model, 0xF);
    fn_1_22528(&thisP->model, 0);
    fn_1_22194(&thisP->model, 0x4000);
    lit = fn_1_2264C(&thisP->model, 0);
    if (lit <= 0) {
        return thisP;
    }
    fn_1_345C(thisP);
    fn_1_38DC(thisP);
    fn_1_39A4(thisP);
    return thisP;
}


M783HOLD *fn_1_D66C(M783HOLD *thisP)
{
    fn_1_21CE8(&thisP->model, 0xA10007);
    {
        M783VEC *vp = (M783VEC *)&thisP->vec;
        M783VEC *vq = vp;

        fn_1_3C4C(vq);
    }
    fn_1_22560(&thisP->model, 0xF);
    fn_1_22528(&thisP->model, 1);
    fn_1_22194(&thisP->model, 0x4000);
    fn_1_22194(&thisP->model, 0x400000);
    fn_1_22194(&thisP->model, 0x40000001);
    fn_1_2366C(&thisP->model);
    fn_1_D840(thisP);
    return thisP;
}


/* Storage reference through two accessor levels (its address becomes a value temp), then a one-line end(). */
static s32 **IVecDataRef0(M783INTVEC *v) { return &v->data; }
static s32 **IVecDataRef(M783INTVEC *v) { return IVecDataRef0(v); }
static s32 *IVecEnd1(M783INTVEC *v) { return *IVecDataRef(v) + v->count; }
/* Storage release of the pointer-vector instance: the buffer goes through the allocator's
 * deallocate. */
static void IVecDeallocate(s32 *buf) { OpDelete(buf); }
static void IVecFreeBufVia(M783INTVEC *v)
{
    s32 **qq;
    s32 *const *pp = &v->data;

    if (*pp != 0) {
        qq = &v->data;
        IVecDeallocate(*qq);
    }
}
static void M783_IVecPush(M783INTVEC *v, s32 *val)
{
    fn_1_1538(v, IVecEnd1(v), 1, val);
}

/* Rebuilds the child list: kills the old ones, then one child per named hook (12). */
void fn_1_D840(M783HOLD *thisP)
{
    s32 i;
    s32 **it;

    fn_1_3E90((M783VEC *)&thisP->vec, 0xC);
    it = (s32 **)IVecBegin(&thisP->vec);
    for (; it != (s32 **)IVecEnd(&thisP->vec);) {
        fn_1_DB20(*it++, 1);
    }
    thisP->vec.count = 0;
    for (i = 0; i < 0xC; i++) {
        Vec v;
        M783MODELREC *o;
        M783MODELREC *slot;

        fn_1_22FF8(&thisP->model, ((char **)lbl_1_data_498)[i], &v);
        o = OpNew(2);
        if (o != 0) {
            o = fn_1_DA54(o, &v);
        }
        slot = o;
        M783_IVecPush(&thisP->vec, (s32 *)&slot);
    }
}


/* Child model of the holder: a model at pos with a few hidden objects. */
M783MODELREC *fn_1_DA54(M783MODELREC *thisP, Vec *pos)
{
    char **it;
    char **end;

    fn_1_21CE8(thisP, 0xA10008);
    fn_1_22560(thisP, 0);
    fn_1_22528(thisP, 1);
    fn_1_22194(thisP, 0x40000001);
    fn_1_222B4(thisP, pos);
    fn_1_223D4(thisP, fn_1_25868(lbl_1_rodata_5E8));
    it = (char **)lbl_1_data_500;
    end = (char **)lbl_1_data_500 + 6;
    for (; it != end; it++) {
        fn_1_22E10(thisP, *it);
    }
    return thisP;
}


#pragma dont_inline on
/* Split-view controller (type 3): ramp, camera 0xF, split layout 2, four camera controllers. */
M783SPLITCTL *fn_1_0(M783SPLITCTL *thisP)
{
    s32 half;
    s32 i;

    lbl_1_bss_30 = (u32)thisP;
    fn_1_1E018(&thisP->base, 3);
    fn_1_1975C(&thisP->fn);
    thisP->base.vtbl = (void **)lbl_1_data_58;
    thisP->fn.vtbl = (u8 *)lbl_1_data_58 + 0x10;
    fn_1_1AB8(&thisP->ramp, lbl_1_rodata_64, 0);
    thisP->thr = lbl_1_rodata_64;
    Hu3DCameraCreate(0xF);
    Hu3DCameraPerspectiveSet(0xF, lbl_1_rodata_68, lbl_1_rodata_6C, lbl_1_rodata_70, lbl_1_rodata_74);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_12BAC(2);
    half = fn_1_12E8C() / 2;
    thisP->xFrom = thisP->xTo = (f32)(half + 640);
    thisP->yFrom = thisP->yTo = (f32)(half + 480);
    fn_1_12F24((s32)thisP->xFrom, (s32)thisP->yFrom);
    fn_1_F898(0);
    lbl_1_bss_20.count = 0;
    for (i = 0; i < 4; i++) {
        M783CAMCTL *c = OpNew(0xEC);

        if (c != 0) {
            c = fn_1_A14(c, i);
        }
    }
    fn_1_19864(&thisP->fn, 0);
    return thisP;
}

#pragma dont_inline on
void fn_1_26FC()
{
    M783SPLITCTL *o = OpNew(0x3C);

    if (o != 0) {
        o = fn_1_0(o);
    }
}

void fn_1_2740()
{
    M783WORLD *o = OpNew(0x60);

    if (o != 0) {
        o = fn_1_3084(o);
    }
    fn_1_DE5C();
}

/* ===== Falling objects (type 6, model + counter): DE5C creates four of them (job r1p4) ===== */

/* Object type 6 (size 0x28): base, model record, position, name, counter. */
typedef struct M783ModelObj_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783MODELREC model;
    /* 0x14 */ M783PTMF state; /* per-frame state handler, called through __ptmf_scall */
    /* 0x20 */ char *name;
    /* 0x24 */ s32 count;
} M783MODELOBJ;

typedef struct M783ObjDef_s {
    /* 0x0 */ s32 dataNum;
    /* 0x4 */ char *name;
} M783OBJDEF;

extern M783OBJDEF lbl_1_rodata_5F8[4];


void fn_1_E028(M783MODELOBJ *thisP)
{
    s32 n;

    n = fn_1_257E4((s32)SecToFramesF(0.5)) + 1;
    thisP->count = n;
    fn_1_23048(&thisP->model, 0.0f);
    fn_1_2366C(&thisP->model);
    fn_1_22194(&thisP->model, 0x40000002);
    fn_1_22194(&thisP->model, 1);
    M783_SET_CB(thisP->state, *(M783PTMF *)lbl_1_data_588);
}

M783MODELOBJ *fn_1_DEEC(M783MODELOBJ *thisP, s32 dataNum, char *name)
{
    fn_1_1E018(&thisP->base, 6);
    fn_1_21CE8(&thisP->model, dataNum);
    thisP->base.vtbl = (void **)lbl_1_data_5AC;
    thisP->name = name;
    thisP->count = 0;
    fn_1_22528(&thisP->model, 1);
    fn_1_E028(thisP);
    return thisP;
}

void fn_1_DE5C(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        M783OBJDEF *d = &lbl_1_rodata_5F8[i];
        M783MODELOBJ *o = OpNew(0x28);

        if (o != 0) {
            o = fn_1_DEEC(o, d->dataNum, d->name);
        }
    }
    lbl_1_bss_148[0] = 0;
}


/* ===== World object setup: child models and hook point tables (job r1p4) ===== */

extern int sprintf(char *s, const char *fmt, ...);
extern M783MODELREC *fn_1_21CE8(M783MODELREC *thisP, s32 dataNum);
extern s32 lbl_1_rodata_1C8[2];
extern s32 lbl_1_rodata_1D0[4];
extern u32 lbl_1_rodata_1E0[4];

/* Hook name prefix and count. */
typedef struct M783HookDef_s {
    /* 0x0 */ char *name;
    /* 0x4 */ s32 count;
} M783HOOKDEF;

extern M783HOOKDEF lbl_1_rodata_1F0[2];

#pragma dont_inline off
static Vec *VecEndV(M783VEC *v)
{
    void **p = &v->data;

    return (Vec *)*p + v->count;
}

/* Builds the two ring models (v24), the four pickup models (v30) and the collision map for them. */
/* vector<s16>, model id and pointer-vector begin / end accessors. */
static inline u16 *M783S16End(M783S16VEC *v) { return v->data + v->count; }
static inline u16 *M783S16Begin0(M783S16VEC *v) { return v->data; }
static inline s16 *M783S16Begin(M783S16VEC *v) { return (s16 *)M783S16Begin0(v); }
static inline s16 M783ModelId(M783MODELREC *m) { return (s16)(s32)m->model; }
static inline s32 *M783PVecBegin0(M783INTVEC *v) { return *IVecDataRef(v); }
static inline void **M783PVecBegin(M783INTVEC *v) { return (void **)M783PVecBegin0(v); }
static inline void **M783PVecEnd(M783INTVEC *v) { return (void **)IVecEnd1(v); }

#pragma cplusplus on
extern "C" {
/* vector<s16>::push_back(const T &): the value is bound to a reference. */
static inline void M783S16Push(M783S16VEC *v, const s16 &val) { fn_1_40C0(v, M783S16End(v), 1, (u16 *)&val); }

void fn_1_345C(M783WORLD *self)
{
    extern void fn_1_1538(M783INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
    M783S16VEC models;
    M783MODELREC *slot1;
    M783MODELREC *slot2;
    M783S16VEC *volatile spv; // MATCH HACK
    u16 *buf;
    M783S16VEC *sp;
    s32 i3;
    M783MODELREC *p1;
    M783MODELREC *p2;
    s32 i1;
    s32 i2;
    M783MODELREC *o1;
    M783MODELREC *o2;
    s32 **it1;
    s32 **it2;

    fn_1_3E90((M783VEC *)&self->v24, 2);
    it1 = (s32 **)M783PVecBegin((M783INTVEC *)&self->v24);
    while (it1 != (s32 **)M783PVecEnd((M783INTVEC *)&self->v24)) {
        p1 = (M783MODELREC *)*it1++;
        if (p1 != 0) {
            if (p1 != 0) {
                fn_1_2214C(p1, -1);
            }
            OpDelete(p1);
        }
    }
    self->v24.count = 0;
    for (i1 = 0; i1 < 2; i1++) {
        o1 = (M783MODELREC *)OpNew(2);
        if (o1 != 0) {
            o1 = fn_1_21CE8(o1, lbl_1_rodata_1C8[i1]);
        }
        slot1 = o1;
        fn_1_22560(slot1, 0xF);
        fn_1_22528(slot1, 0);
        M783_IVecPush((M783INTVEC *)&self->v24, (s32 *)&slot1);
    }
    spv = &models;
    sp = spv;
    sp->unk0 = 0;
    sp->count = 0;
    sp->data = 0;
    fn_1_3FC4(sp, 4, (u16 *)lbl_1_data_138);
    models.count = 0;
    fn_1_3E90((M783VEC *)&self->v30, 4);
    it2 = (s32 **)M783PVecBegin((M783INTVEC *)&self->v30);
    while (it2 != (s32 **)M783PVecEnd((M783INTVEC *)&self->v30)) {
        p2 = (M783MODELREC *)*it2++;
        if (p2 != 0) {
            if (p2 != 0) {
                fn_1_2214C(p2, -1);
            }
            OpDelete(p2);
        }
    }
    self->v30.count = 0;
    for (i2 = 0; i2 < 4; i2++) {
        o2 = (M783MODELREC *)OpNew(2);
        if (o2 != 0) {
            o2 = fn_1_21CE8(o2, lbl_1_rodata_1D0[i2]);
        }
        slot2 = o2;
        fn_1_22194(slot2, 1);
        M783_IVecPush((M783INTVEC *)&self->v30, (s32 *)&slot2);
        M783S16Push(&models, M783ModelId(slot2));
    }
    MgActorColMapInit(M783S16Begin(&models), 4, 0);
    for (i3 = 0; i3 < 4; i3++) {
        MgActorColMapMaskSet(i3, lbl_1_rodata_1E0[i3]);
    }
    if (models.data != 0) {
        buf = models.data;
        OpDelete(buf);
    }
}
}
#pragma cplusplus reset

/* Collects the hook positions "<name><n>" (n = 1..8, two name prefixes) into v3C. */
void fn_1_38DC(M783WORLD *thisP)
{
    s32 n;
    s32 i;
    char buf[0x14];
    Vec tmp;

    fn_1_2366C(&thisP->model);
    for (n = 1; n <= 8; n++) {
        for (i = 0; i < 2; i++) {
            Vec *v;
            Vec *e;
            Vec **pd;

            sprintf(buf, lbl_1_data_14C, ((char **)lbl_1_data_144)[i], n);
            v = fn_1_22FF8(&thisP->model, buf, &tmp);
            pd = (Vec **)&thisP->v3C.data;
            e = *pd + thisP->v3C.count;
            fn_1_4470(&thisP->v3C, e, 1, v);
        }
    }
}

/* Collects the named hook positions of the two path tables (arr[0], arr[1]). */
void fn_1_39A4(M783WORLD *thisP)
{
    s32 i;
    M783HOOKDEF *d;
    M783VEC *vec;
    s32 n;
    char buf[0x14];
    Vec tmp;

    fn_1_2366C(&thisP->model);
    for (i = 0; i < 2; i++) {
        d = &lbl_1_rodata_1F0[i];
        vec = &thisP->arr[i];

        for (n = 1; n <= d->count; n++) {
            Vec *v;
            Vec *e;
            Vec **pd;

            sprintf(buf, lbl_1_data_14C, d->name, n);
            v = fn_1_22FF8(&thisP->model, buf, &tmp);
            pd = (Vec **)&vec->data;
            e = *pd + vec->count;
            fn_1_4470(vec, e, 1, v);
        }
    }
}
#pragma dont_inline on

/* ===== Model record wrapper, RNG f64, s16 vector (job r1p4) ===== */

extern f32 lbl_1_rodata_A70;
extern f64 lbl_1_rodata_AD0;
extern f64 lbl_1_rodata_AE0;
extern f64 lbl_1_rodata_AE8;
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

#pragma dont_inline on
/* Replaces the model (kills the old one). */
s16 fn_1_2214C(M783MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_22194(M783MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrSet(thisP->model, attr);
}

/* Creates the model from data number `dataNum`, applies the default attributes (flags bss_198 / bss_199). */
void fn_1_21D2C(M783MODELREC *thisP, s32 dataNum)
{
    fn_1_2214C(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    if (lbl_1_bss_198 != 0) {
        fn_1_22194(thisP, 0x4000);
    }
    if (lbl_1_bss_199[0] != 0) {
        fn_1_22194(thisP, 0x40000040);
        fn_1_22194(thisP, 0x40000001);
    }
}

M783MODELREC *fn_1_21CE8(M783MODELREC *thisP, s32 dataNum)
{
    thisP->model = -1;
    fn_1_21D2C(thisP, dataNum);
    return thisP;
}

void fn_1_22560(M783MODELREC *thisP, u16 bit)
{
    Hu3DModelCameraSet(thisP->model, bit);
}

void fn_1_22528(M783MODELREC *thisP, s16 layer)
{
    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_2366C(M783MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void *fn_1_DB20(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_2214C(thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

Vec *fn_1_22FF8(M783MODELREC *thisP, char *objName, Vec *out)
{
    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_222B4(M783MODELREC *thisP, Vec *v)
{
    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_223D4(M783MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, lbl_1_rodata_A70, y, lbl_1_rodata_A70);
}

void fn_1_22E10(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

s32 fn_1_2264C(M783MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_23048(M783MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

#pragma dont_inline off
f64 fn_1_242B0(M783MT *r)
{
    u32 a = fn_1_23A30(r) >> 5;
    u32 b = fn_1_23A30(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
#pragma dont_inline on

f32 fn_1_25868(f32 scale)
{
    return scale * fn_1_242B0((M783MT *)lbl_1_bss_1A0);
}

/* vector<s16>(n, value). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_3FC4 {
extern "C" char lbl_1_data_1A7[];
extern "C" char lbl_1_data_1DF[];
extern "C" void fn_1_3FC4(__vector<u16, lbl_1_data_1A7> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1DF);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u16 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* MSL vector<s16>::insert helpers. */
#pragma dont_inline off
static u32 S16V_AllocMax(void)
{
    return 0x7FFFFFFF;
}

static u32 S16V_MaxSize2(M783S16VEC *v)
{
    return S16V_AllocMax();
}

static u32 S16V_MaxSize(M783S16VEC *v)
{
    return S16V_MaxSize2(v);
}

static u32 S16V_Capacity(M783S16VEC *v)
{
    return v->unk0;
}

static u16 *S16V_End(M783S16VEC *v)
{
    u16 **p = &v->data;

    return *p + v->count;
}

static u16 *S16V_Begin(M783S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_40C0 {
extern "C" char lbl_1_data_1A7[];
extern "C" char lbl_1_data_18A[];
extern "C" void fn_1_40C0(__vector<u16, lbl_1_data_1A7> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_18A);
        }
        if (self->size_ + count <= self->capacity()) {
            u16 *last = self->end();
            u32 tail = last - position;
            const u16 *source = &value;
            if (last - (tail - count) <= source && source < last) {
                source += count;
            }
            if (tail != 0) {
                copy_backward(position, last, last + count);
            }
            fill_n(position, count, *source);
            self->size_ += count;
        } else {
            u32 index = position - self->begin();
            u16 *old = self->storage_ref();
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            self->storage_ref() = self->allocator_ref().allocate(newCapacity);
            fill_n(self->storage_ref() + index, count, value);
            if (old) {
                copy(old, old + index, self->storage_ref());
                copy(old + index, old + self->size_, self->storage_ref() + index + count);
                self->allocator_ref().deallocate(old, self->capacity_ref());
            }
            self->size_ = newSize;
            self->capacity_ref() = newCapacity;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on


void *fn_1_3C7C(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_4A20(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Sort of s32 arrays (introsort-like quicksort, selection sort below 21): job r1p4 ===== */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M783Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M783CMP;

void fn_1_E8B0(s32 *first, s32 *last);
void fn_1_EB14(s32 *a, s32 *b, s32 *c);
s32 *fn_1_EC04(s32 *first, s32 *last, M783CMP *cmp);
s32 *fn_1_EF30(s32 *first, s32 *last, M783CMP *cmp);
void fn_1_F318(s32 *first, s32 *last);

#define M783_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_150. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_E8B0 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
inline void iter_swap(s32 *a, s32 *b)
{
    s32 saved = *a;
    *a = *b;
    *b = saved;
}
extern "C" void fn_1_F318(s32 *first, s32 *last);
extern "C" void fn_1_EB14(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_EC04(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_EF30(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_150;
extern "C" s8 lbl_1_bss_154;
extern "C" void fn_1_E8B0(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_F318(first, last);
            return;
        }
        if (!lbl_1_bss_154) { /* the static sample offset is set on the first use */
            lbl_1_bss_150 = -4;
            lbl_1_bss_154 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_150 % 5);
        if (++lbl_1_bss_150 >= 5) {
            lbl_1_bss_150 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_150 % cycle);
        if (++lbl_1_bss_150 >= 5) {
            lbl_1_bss_150 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_EB14(left, right, pivot);
        sort_less before;
        left = fn_1_EC04(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_EF30(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_E8B0(first, left);
            first = left;
        } else {
            fn_1_E8B0(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_EB14(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M783_SWAP(a, b);
        } else {
            if (*b < *a) {
                M783_SWAP(a, b);
            }
            if ((u8)ac) {
                M783_SWAP(b, c);
            } else {
                M783_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
static u8 M783_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M783_Lt1(M783CMP *c, s32 *a)
{
    return M783_Lt0(a, c->piv);
}

static u8 M783_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M783_Gt1(M783CMP *c, s32 *a)
{
    return M783_Gt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_EC04 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_EC04(s32 *first, s32 *last, const before_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_EF30 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_EF30(s32 *first, s32 *last, const not_after_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Selection sort. */
void fn_1_F318(s32 *first, s32 *last)
{
    s32 *end;
    s32 *i;
    s32 *min;
    s32 *m2;
    s32 *m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (*i < *min) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M783_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* ===== Job r1p5 ===== */
/* Character model wrapper: ModelRec +0, character slot id +4, motion vector (unk0, count, data) at +8. */
typedef struct M783CharMotVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783CHARMOTVEC;

typedef struct M783CharModel_s {
    /* 0x00 */ M783MODELREC model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M783CHARMOTVEC motions;
} M783CHARMODEL;

/* Player slot object: char model at +4 (fn_1_24998 stores the slot at +0). */
typedef struct M783PlayerChr_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ M783CHARMODEL ch;
} M783PLAYERCHR;

/* Sorts the 8 board slots by group (slot | grp << 16), then keeps only the slot numbers. */
void fn_1_E7F4(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E8B0(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* Creates the character model for a CharModelCreate kind (0..4 -> bit 1 << kind). */
M783MODELREC *fn_1_21ED4(M783MODELREC *thisP, s32 charNo, s32 kind)
{
    s32 flag = 0;
    s16 id;

    switch (kind) {
    case 0:
        flag = 1;
        break;
    case 1:
        flag = 2;
        break;
    case 2:
        flag = 4;
        break;
    case 3:
        flag = 8;
        break;
    case 4:
        flag = 0x10;
        break;
    }
    {
        s32 f2 = flag;

        id = CharModelCreate(charNo, f2);
    }
    thisP->model = id;
    if (lbl_1_bss_198 != 0) {
        fn_1_22194(thisP, 0x4000);
    }
    if (lbl_1_bss_199[0] != 0) {
        fn_1_22194(thisP, 0x40000040);
        fn_1_22194(thisP, 0x40000001);
    }
    return thisP;
}

/* Character model ctor: model, character id, empty motion vector. */
M783CHARMODEL *fn_1_1771C(M783CHARMODEL *c, s32 id, s32 arg)
{
    fn_1_21ED4(&c->model, id, arg);
    c->id = id;
    {
        M783CHARMOTVEC *m1 = &c->motions;
        M783CHARMOTVEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

/* Player slot object ctor: slot, then the character model of the slot's character. */
M783PLAYERCHR *fn_1_248D8(M783PLAYERCHR *p, s32 slot, s32 arg)
{
    fn_1_24998((s32 *)p, slot);
    fn_1_1771C(&p->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

/* Tracked point: position, flag/state, previous position and velocity (zeroed on reset). */
typedef struct M783Point_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 active;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ Vec prev;
    /* 0x20 */ Vec vel;
} M783POINT;

extern f32 lbl_1_rodata_208;
void fn_1_5420(M783POINT *p);
M783POINT *fn_1_5364(M783POINT *p, Vec *pos);

/* Adds an object to the global registry vector (bss_A0, created on first use). */
#pragma dont_inline off
void fn_1_4FD0(void *obj)
{
    M783INTVEC *a;
    M783INTVEC *b;
    M783INTVEC *d;
    M783INTVEC *c;
    M783INTVEC *reg = lbl_1_bss_A0;
    M783INTVEC *self;
    M783INTVEC *self2;
    M783INTVEC *self3;
    s32 **pd;
    s32 *end;

    if (reg == 0) {
        a = OpNew(0xC);

        if (a != 0) {
            b = a;
            lbl_1_bss_A0 = b;
            c = b;
            fn_1_3C4C((M783VEC *)c);
            b->count = 0;
            d = b;
            a = d;
        }
    }
    self = lbl_1_bss_A0;
    self2 = self;
    self3 = self2;
    pd = &self3->data;
    end = *pd + self3->count;
    fn_1_1538(self3, end, 1, (s32 *)&obj);
}
#pragma dont_inline on

/* Point ctor: active, then start at `pos`. */
M783POINT *fn_1_4F28(M783POINT *p, Vec *pos)
{
    p->active = 1;
    p->unk10 = 0;
    fn_1_4FD0(p);
    fn_1_5364(p, pos);
    return p;
}

/* Moves the point to `pos` and resets the previous position and velocity. */
M783POINT *fn_1_5364(M783POINT *p, Vec *pos)
{
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_5420(p);
    return p;
}

/* Previous position = position, velocity = 0. */
void fn_1_5420(M783POINT *p)
{
    p->prev.x = p->pos.x;
    p->prev.y = p->pos.y;
    p->prev.z = p->pos.z;
    p->vel.x = lbl_1_rodata_208;
    p->vel.y = lbl_1_rodata_208;
    p->vel.z = lbl_1_rodata_208;
}

/* Wrapped range: [min, max) with length len; val is the input wrapped into it. */
typedef struct M783Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M783WRAP;

M783WRAP *fn_1_95F8(M783WRAP *r, f32 a, f32 b, f32 v)
{
    f32 lo = a < b ? a : b;
    f32 hi;
    f32 val;

    r->min = lo;
    hi = a > b ? a : b;
    r->max = hi;
    r->len = r->max - r->min;
    if (v < r->min) {
        val = r->max - (f32)fmod(r->min - v, r->len);
    } else if (v >= r->max) {
        val = r->min + (f32)fmod(v - r->max, r->len);
    } else {
        val = v;
    }
    r->val = val;
    return r;
}

/* Links a bit node at the head of the list (bss_178). */
void fn_1_17288(M783BITNODE *n)
{
    n->next = lbl_1_bss_178;
    lbl_1_bss_178 = n;
}

extern f32 lbl_1_rodata_868;

/* Bit node ctor: value, both flags set, linked into the list, weight from rodata. */
M783BITNODE *fn_1_16E20(M783BITNODE *n, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    fn_1_17288(n);
    n->radius = lbl_1_rodata_868;
    return n;
}

/* Difficulty of the slot of a character. */
s32 fn_1_24A6C(M783CHR *chr)
{
    return GwPlayerConf[chr->slot].dif;
}

/* COM steering ctor: actor, level = slot difficulty, first waypoint, random initial delay. */
M783AI *fn_1_1E08(M783AI *thisP, M783ACTOR *actor)
{
    thisP->vtbl = lbl_1_data_CC;
    thisP->actor = actor;
    thisP->vtbl = lbl_1_data_B8;
    thisP->level = fn_1_24A6C((M783CHR *)actor);
    thisP->step = 0;
    thisP->unk10 = lbl_1_rodata_128;
    thisP->timer = lbl_1_rodata_E8[thisP->level].n + fn_1_257E4(2);
    thisP->wait = 0;
    return thisP;
}

/* 8 byte vector element without destructor work. */
typedef struct M783Elem8_s {
    s32 a;
    s32 b;
} M783ELEM8;

#pragma dont_inline off
static M783ELEM8 *Elem8Dtor(M783ELEM8 *e)
{
    return e;
}

/* Clears a vector of 8 byte elements. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18878 {
extern "C" void fn_1_18878(__vector<__words<2> > *self)
{
    __words<2> *first = self->storage_ref();
    __words<2> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M783MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M783MOTENT;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M783Bind_s {
    /* 0x0 */ u8 (*fn)(M783MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M783BIND;

void fn_1_181B4(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val);
s16 fn_1_17FA8(M783CHARMODEL *c, u32 key);

void fn_1_221CC(M783MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrReset(thisP->model, attr);
}

/* Plays the motion for a key unless it is already playing; the model attributes follow `attr`. */
void fn_1_17B58(M783CHARMODEL *c, u32 key, u32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    u32 setBits;
    u32 resetBits;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->model.model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_17FA8(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_221CC(&c->model, resetBits);
        fn_1_22194(&c->model, setBits);
    }
}

/* Motion id for a key; creates and caches the char motion on first use. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17FA8 {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }

extern "C" void fn_1_181B4(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_17F94(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1384[];
extern "C" const char *lbl_1_data_1074[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_181B4(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_17FA8(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_17F94), dataNum));
    if (record == last) {
        printf(lbl_1_data_1384, lbl_1_data_1074[u16(dataNum)]);
        createCharacterMotion(character, dataNum);
        return character->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Creates the motions for n keys (cached in the char's motion vector). */
void fn_1_17AA0(M783CHARMODEL *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;
    u32 key;
    s16 mot;
    u32 k2;
    s16 m2;
    M783MOTENT *pos;
    M783MOTENT ent;

    for (p = keys; p != end; p++) {
        void **pd;
        key = *p;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M783MOTENT *)*pd + c->motions.count;
        fn_1_181B4(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

void fn_1_17098(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Hook model object: Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M783Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M783HOOK;

/* Hook model (draw callback). */
M783MODELREC *fn_1_21DCC(M783MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    if (lbl_1_bss_198 != 0) {
        fn_1_22194(thisP, 0x4000);
    }
    if (lbl_1_bss_199[0] != 0) {
        fn_1_22194(thisP, 0x40000040);
        fn_1_22194(thisP, 0x40000001);
    }
    return thisP;
}

void fn_1_226D4(M783MODELREC *thisP, void *p)
{
    Hu3DData[thisP->model].hookData = p;
}

/* Hook draw callback: calls vtbl[3](hook, mtx). */
#pragma cplusplus on
struct M783VHook {
    /* 0x00 */ s32 unk0;
    virtual void Dtor(void);
    virtual void Draw(Mtx *mtx);
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_20674(HU3D_MODEL *model, Mtx *mtx)
{
    ((M783VHook *)model->hookData)->Draw(mtx);
}
#pragma cplusplus reset
#pragma dont_inline reset

M783HOOK *fn_1_205AC(M783HOOK *thisP)
{
    fn_1_21DCC((M783MODELREC *)thisP, fn_1_20674);
    thisP->vtbl = (void **)lbl_1_data_1528;
    fn_1_226D4((M783MODELREC *)thisP, thisP);
    return thisP;
}

/* Human stick controller (vtable data_E0, base data_CC). */
typedef struct M783HumanCtl_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *actor;
} M783HUMANCTL;

/* Player entity (0xD8 bytes): slot, character model, object base, state, tracked point, camera sphere, controller. */
typedef struct M783Player_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ M783CHARMODEL ch;
    /* 0x18 */ M783OBJ base;
    /* 0x28 */ void *vtbl2;
    /* 0x2C */ M783PTMF state;
    /* 0x38 */ struct M783Player_s *partner;
    /* 0x3C */ s32 set;
    /* 0x40 */ s32 pad;
    /* 0x44 */ u16 unk44;
    /* 0x46 */ u8 flag46 : 1;
    /* 0x48 */ s32 flags;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ M783POINT pt;
    /* 0x7C */ f32 motion[6];
    /* 0x94 */ M783WRAP wrap;
    /* 0xA4 */ M783HOOK *chain; /* hanging chain between the pair (M783CHAIN) */
    /* 0xA8 */ M783HOOK *tie; /* model hook drawn at home */
    /* 0xAC */ M783BITNODE focus;
    /* 0xC8 */ Vec home;
    /* 0xD4 */ void *ctl;
} M783PLAYER;

extern f32 lbl_1_rodata_2A4;
extern f32 lbl_1_rodata_2A8;
extern f32 lbl_1_rodata_2AC;
extern u32 lbl_1_rodata_280[7];

/* Player ctor: slot, model, base object, pad of the slot, tracked point at pos, framing sphere, COM or human controller. */
#pragma dont_inline off
/* Human controller ctor (base vtable data_CC, then data_E0). */
static void HumanCtl_ctor(M783HUMANCTL *thisP, M783PLAYER *actor)
{
    thisP->vtbl = lbl_1_data_CC;
    thisP->actor = actor;
    thisP->vtbl = lbl_1_data_E0;
}

/* The constructed object as the value of the new-expression (one value temp in the caller). */
static M783HUMANCTL *HumanCtl_made(M783HUMANCTL *thisP) { return thisP; }

static void FocusSetRadius(M783BITNODE *f, f32 r)
{
    f->radius = r;
}

M783PLAYER *fn_1_652C(M783PLAYER *p, s32 slot, Vec *pos)
{
    void *sel;
    void *ctl;

    fn_1_248D8((M783PLAYERCHR *)p, slot, 4);
    fn_1_1E018(&p->base, 0);
    p->vtbl2 = lbl_1_data_334;
    p->base.vtbl = (void **)(lbl_1_data_334 + 8);
    p->state = *(M783PTMF *)lbl_1_data_284;
    p->partner = 0;
    p->set = -1;
    p->pad = GwPlayerConf[slot].padNo;
    p->unk44 = 0;
    p->flag46 = 0;
    p->flags = 1;
    p->unk4C = 0;
    fn_1_4F28(&p->pt, pos);
    fn_1_95F8(&p->wrap, lbl_1_rodata_2A0, lbl_1_rodata_2A4, lbl_1_rodata_2A8);
    p->chain = 0;
    p->tie = 0;
    fn_1_16E20(&p->focus, 0);
    p->home = *pos;
    if ((u8)fn_1_24A40((M783CHR *)p)) {
        M783AI *ai = OpNew(0x1C);

        if (ai != 0) {
            ai = fn_1_1E08(ai, (M783ACTOR *)p);
        }
        sel = ai;
    } else {
        M783HUMANCTL *h = OpNew(8);

        if (h != 0) {
            M783HUMANCTL *h2 = h;

            HumanCtl_ctor(h2, p);
            h = HumanCtl_made(h2);
        }
        sel = h;
    }
    ctl = sel;
    p->ctl = ctl;
    fn_1_22528(&p->ch.model, 3);
    fn_1_17AA0(&p->ch, lbl_1_rodata_280, 7);
    fn_1_17B58(&p->ch, 0xB00000, 0x40000001);
    p->motion[0] = lbl_1_rodata_2A0;
    p->motion[1] = lbl_1_rodata_2A0;
    p->motion[2] = lbl_1_rodata_2A0;
    p->motion[3] = lbl_1_rodata_2A0;
    p->motion[4] = lbl_1_rodata_2A0;
    p->motion[5] = lbl_1_rodata_2A0;
    fn_1_17098(&p->focus.pos, &p->pt.pos);
    FocusSetRadius(&p->focus, lbl_1_rodata_2AC);
    return p;
}
#pragma dont_inline on

/* Point ctor, at rest: active, registered, previous position and velocity zero. */
M783POINT *fn_1_4DEC(M783POINT *p)
{
    p->active = 1;
    p->unk10 = 0;
    fn_1_4FD0(p);
    p->prev.x = lbl_1_rodata_208;
    p->prev.y = lbl_1_rodata_208;
    p->prev.z = lbl_1_rodata_208;
    p->vel.x = lbl_1_rodata_208;
    p->vel.y = lbl_1_rodata_208;
    p->vel.z = lbl_1_rodata_208;
    return p;
}

/* Point copy ctor (registers the new point). */
M783POINT *fn_1_4E90(M783POINT *p, M783POINT *src)
{
    fn_1_4FD0(p);
    p->pos.x = src->pos.x;
    p->pos.y = src->pos.y;
    p->pos.z = src->pos.z;
    p->active = src->active;
    p->unk10 = src->unk10;
    p->prev = src->prev;
    p->vel = src->vel;
    return p;
}

/* remove_copy: copies the elements that differ from *val. */
s32 *fn_1_6054(s32 *first, s32 *last, s32 *out, u32 *val)
{
    for (; first != last; first++) {
        if ((u32)*first != *val) {
            *out = *first;
            out++;
        }
    }
    return out;
}

/* vector<int>::erase(first, last). */
s32 *fn_1_5EDC(M783INTVEC *v, s32 *first, s32 *last)
{
    s32 *end;
    s32 *dst;
    s32 *src;
    s32 **pd;
    u32 n;
    s32 *e0;

    if (first == last) {
        return first;
    }
    pd = &v->data;
    e0 = *pd + v->count;
    end = e0;
    n = end - last;
    if (n != 0) {
        dst = first;
        for (src = last; src < end;) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count = v->count - (last - first);
    return first;
}

/* Removes an object from the registry vector (bss_A0); frees the vector when it becomes empty. */
/* Live-object registry (bss_A0): derives from a vector of object pointers. The vector part is
 * reached by a base cast at each use, which counts one reference of the registry pointer instead
 * of two. */
typedef struct M783ObjReg_s {
    /* 0x0 */ M783INTVEC vec;
} M783OBJREG;
#define REG_VEC(r) ((M783INTVEC *)(r))

void fn_1_51C4(void *obj)
{
    s32 *volatile t7;
    s32 *volatile t9;
    s32 *volatile t8;
    s32 *volatile t11;
    M783INTVEC *volatile t1;
    M783INTVEC *volatile t2;
    s32 *volatile t3;
    s32 *volatile t4;
    s32 *volatile t5;
    s32 *volatile t6;
    M783INTVEC *volatile t10;
    M783INTVEC *v;
    s32 *rm;
    s32 *found;
    s32 *end;
    s32 *it;
    s32 *res;
    s32 **pd1;
    s32 **pd2;
    s32 **pd3;
    s32 **pd4;
    s32 **pd5;
    s32 *pos;
    s32 *last;
    s32 *e2;
    M783OBJREG *reg;

    t1 = lbl_1_bss_A0;
    t2 = t1;
    reg = (M783OBJREG *)t2;
    pd1 = &REG_VEC(reg)->data;
    t3 = *pd1 + REG_VEC(reg)->count;
    t4 = t3;
    last = t4;
    pd2 = &REG_VEC(reg)->data;
    t5 = *pd2 + REG_VEC(reg)->count;
    e2 = t5;
    end = e2;
    pd3 = &REG_VEC(reg)->data;
    t6 = *pd3;
    t7 = t6;
    found = t7;
    for (rm = found; rm != end && (u32)*rm != (u32)obj; rm++) {
    }
    t8 = rm;
    found = t8;
    it = found;
    if (found == end) {
        res = found;
    } else {
        it++;
        res = fn_1_6054(it, end, found, (u32 *)&obj);
    }
    t9 = res;
    pos = t9;
    fn_1_5EDC(REG_VEC(reg), pos, last);
    if ((u32)REG_VEC(reg)->count == 0) {
        t10 = lbl_1_bss_A0;
        v = t10;
        if (v != 0) {
            if (v != 0) {
                if (v != 0) {
                    if (v != 0) {
                        pd4 = &v->data;
                        if (*pd4 != 0) {
                            pd5 = &v->data;
                            t11 = *pd5;
                            OpDelete(t11);
                        }
                    }
                }
            }
            if (v != 0) {
                lbl_1_bss_A0 = 0;
            }
            OpDelete(v);
        }
    }
}

/* Point dtor: unregisters from the registry. */
void *fn_1_4F7C(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_51C4(thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Registry maps (pre/post at M783REG +0x10/+0x20): key -> function pointer ===== */
void fn_1_20264(M783TREE *m, M783TNODE **it);
M783TNODE *fn_1_200FC(M783TREE *m, M783TNODE *parent, u8 left, u8 upd, M783TPAIR *pair);
M783TINS *fn_1_1FE00(M783TINS *out, M783TREE *m, M783TPAIR *pair);
M783TPAIR *fn_1_1F01C(M783TREE *m, s32 *key);
M783TNODE *fn_1_1F288(M783TNODE **out, M783TREE *m, s32 *key);
u8 fn_1_1F144(M783TREE *m, s32 *key);

#pragma dont_inline off

/* Registers (fn != 0) or removes (fn == 0) a function for a key in the pre map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E8D4 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1F288(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1F01C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1F144(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1FE00(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1FE00(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1F288(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1F01C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1E8D4(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1F144(&manager->preUpdate, category);
        return;
    }
    if (manager->preUpdate.count(category) == 0) {
        manager->preUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->preUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Same for the post map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E9DC {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1F288(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1F01C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1F144(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1FE00(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1FE00(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1F288(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1F01C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1E9DC(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1F144(&manager->postUpdate, category);
        return;
    }
    if (manager->postUpdate.count(category) == 0) {
        manager->postUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->postUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Insert (key, fn) unless the key exists. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1FE00 {
extern "C" const bool lbl_1_data_14CC;
extern "C" const bool lbl_1_data_14CD;
extern "C" __int_map::node *fn_1_200FC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1FE00(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_200FC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_14CC);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_14CD);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* operator[]: finds the key or inserts (key, 0); returns the pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F01C {
extern "C" __int_map::node *fn_1_200FC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1F01C(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_200FC(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Erase by key; returns whether something was erased. */
typedef struct M751RegIter_s {
    /* 0x0 */ M783TNODE *n;
} REGITER;

u8 fn_1_1F144(M783TREE *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    M783TNODE *cur;
    M783TNODE *best;
    s32 *ka;
    s32 *kb;
    M783TNODE **rp;
    M783TNODE *best2;
    M783TNODE *e4;
    M783TNODE *e2;
    M783TNODE **ra;
    M783TNODE **ba;
    u8 *cp;
    M783TNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    M783TNODE *volatile e;
    M783TNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (M783TNODE *)ba;
    while (cur != 0) {
        ka = &cur->pair.key;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*ka < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (M783TNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (M783TNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (M783TNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_20264(m, &pit->n);
    return 1;
}

/* lower_bound-style find: *out = the node with key, or end(). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F288 {
extern "C" __iterator fn_1_1F288(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Node alloc + link + rebalance (same body as fn_1_1FF94, other map instance). */
#pragma cplusplus on
namespace std {
namespace __fn_1_200FC {
extern "C" char lbl_1_data_14ED[];
extern "C" void fn_1_1410C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1507[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_14ED> __map_lbl_1_data_14ED;
extern "C" __map_lbl_1_data_14ED::node *fn_1_200FC(__map_lbl_1_data_14ED *self, __map_lbl_1_data_14ED::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1507);
    }
    __map_lbl_1_data_14ED::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1410C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Erase one node (iterator); frees it. */
#pragma cplusplus on
namespace std {
namespace __fn_1_20264 {
extern "C" void fn_1_1BE1C(__node_base *removed, __node_base *root);
extern "C" void fn_1_20264(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1BE1C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Calls a member function pointer (ptmf data_1F8) on every object of the point registry (bss_A0). */
#pragma cplusplus on
extern "C" void fn_1_5590(void)
{
    /* stack objects, highest slot first */
    M783PTMF ret;
    M783PTMF fn;
    M783PTMF c;
    M783PTMF a;
    M783PTMF b;
    s32 *it;
    M783INTVEC *reg;
    M783PTMF *p2;
    s32 **pd;
    s32 **pd2;
    s32 *end;
    void *obj;
    M783INTVEC *inst;
    M783INTVEC *q1;
    M783INTVEC *q2;
    M783PTMF *p1;
    s32 *e0;
    s32 *e1;
    s32 *b0;
    s32 *b1;

    if ((inst = lbl_1_bss_A0) != 0) {
        q1 = lbl_1_bss_A0;
        q2 = q1;
        reg = q2;
        a = *(M783PTMF *)lbl_1_data_1F8;
        b = a;
        c = b;
        p1 = &c;
        p2 = &c;
        fn = *p2;
        pd = &reg->data;
        e0 = *pd + reg->count;
        e1 = e0;
        end = e1;
        pd2 = &reg->data;
        b0 = *pd2;
        b1 = b0;
        (void)inst; // MATCH HACK
        (void)p1; // MATCH HACK
        for (it = b1; it != end; it++) {
            obj = (void *)*it;
            (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&fn))();
        }
        ret = fn;
    }
}
#pragma cplusplus reset

/* Same with ptmf data_204. */
#pragma cplusplus on
extern "C" void fn_1_56BC(void)
{
    /* stack objects, highest slot first */
    M783PTMF ret;
    M783PTMF fn;
    M783PTMF c;
    M783PTMF a;
    M783PTMF b;
    s32 *it;
    M783INTVEC *reg;
    M783PTMF *p2;
    s32 **pd;
    s32 **pd2;
    s32 *end;
    void *obj;
    M783INTVEC *inst;
    M783INTVEC *q1;
    M783INTVEC *q2;
    M783PTMF *p1;
    s32 *e0;
    s32 *e1;
    s32 *b0;
    s32 *b1;

    if ((inst = lbl_1_bss_A0) != 0) {
        q1 = lbl_1_bss_A0;
        q2 = q1;
        reg = q2;
        a = *(M783PTMF *)lbl_1_data_204;
        b = a;
        c = b;
        p1 = &c;
        p2 = &c;
        fn = *p2;
        pd = &reg->data;
        e0 = *pd + reg->count;
        e1 = e0;
        end = e1;
        pd2 = &reg->data;
        b0 = *pd2;
        b1 = b0;
        (void)inst; // MATCH HACK
        (void)p1; // MATCH HACK
        for (it = b1; it != end; it++) {
            obj = (void *)*it;
            (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&fn))();
        }
        ret = fn;
    }
}
#pragma cplusplus reset

void fn_1_75B0(void)
{
    fn_1_5590();
}

/* vector<M783POINT> layout (elements are 0x2c bytes). */
typedef struct M783PointVec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ M783POINT *data;
} M783POINTVEC;

#define M783_PT_ASSIGN(d, s)    \
    {                           \
        (d)->pos.x = (s)->pos.x; \
        (d)->pos.y = (s)->pos.y; \
        (d)->pos.z = (s)->pos.z; \
        (d)->active = (s)->active; \
        (d)->unk10 = (s)->unk10; \
        (d)->prev = (s)->prev;  \
        (d)->vel = (s)->vel;    \
    }

/* vector<M783POINT>::clear: destroys the points back to front. */
void fn_1_D54C(M783POINTVEC *v)
{
    M783POINT *it;
    M783POINT *begin;
    M783POINT **pd;
    M783POINT *dd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        fn_1_4F7C(dd, -1);
    }
    v->count = 0;
}

/* placement construct of one point: the slot pointer passes through two stack temps. */
#define M783_PT_CONSTRUCT(a, b, d, s) \
    a = (d);                          \
    b = a;                            \
    if (b != 0) {                     \
        b = fn_1_4E90(b, (s));        \
    }

/* vector<M783POINT>::insert(pos, n, val). */
void fn_1_CDA4(M783POINTVEC *v, M783POINT *pos, u32 n, M783POINT *volatile val) // MATCH HACK
{
    M783POINTVEC tmp;
    M783POINT *volatile q2;
    M783POINT *volatile pp;
    u32 volatile newCount;
    M783POINT *volatile eb8;
    u32 volatile k;
    M783POINTVEC *volatile owner;
    void *volatile thisp;
    M783POINT *volatile n9c;
    M783POINT *volatile n98;
    M783POINT *volatile it88;
    M783POINT *volatile it84;
    M783POINT *volatile d78;
    M783POINT *volatile s74;
    s32 volatile s70;
    s32 volatile s68;
    M783POINTVEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M783POINTVEC *volatile v54;
    u32 volatile cap50;
    M783POINT **volatile p4c;
    M783POINT *volatile p48;
    M783POINT *volatile a44;
    M783POINT *volatile b1;
    M783POINT *volatile a40;
    M783POINT *volatile b2;
    M783POINT *volatile a3c;
    M783POINT *volatile b3;
    M783POINTVEC *volatile o38;
    M783POINTVEC *volatile v34;
    M783POINTVEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile p28;
    M783POINT **volatile pd24;
    M783POINT *volatile t20;
    M783POINT **volatile pd1c;
    M783POINT *volatile t18;
    M783POINT *volatile a14;
    M783POINT *volatile b4;
    M783POINT *volatile a10;
    M783POINT *volatile b5;
    M783POINT *volatile a0c;
    M783POINT *volatile b6;
    M783POINT *vl;
    M783POINT *src;
    M783POINT *end;
    M783POINT *dst;
    M783POINT *pf;
    u32 cap;
    M783POINT *p;
    M783POINT *d;
    M783POINT *s;
    u32 maxn;
    s32 after;
    M783POINT *q;

    if (n == 0) {
        return;
    }
    v64 = v;
    m60 = 0x5D1745D;
    m5c = m60;
    m58 = m5c;
    maxn = m58;
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_3D8);
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->unk0;
    if ((u32)v->count + n <= cap50) {
        p4c = &v->data;
        p48 = *p4c + v->count;
        end = p48;
        after = end - pos;
        vl = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                M783_PT_CONSTRUCT(a44, b1, p, val)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                M783_PT_CONSTRUCT(a40, b2, p, q)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pp = end;
            while (q2 < end) {
                M783_PT_CONSTRUCT(a3c, b3, pp, q2)
                q2++;
                pp++;
                v->count++;
            }
            if (end - (after - n) <= vl && vl < end) {
                vl += n;
            }
            it84 = end;
            it88 = pos + (after - n);
            while (it88 > pos) {
                it88 = s = it88 - 1;
                it84 = d = it84 - 1;
                M783_PT_ASSIGN(d, s);
            }
        }
        k = n;
        pf = pos;
        while (k != 0) {
            M783_PT_ASSIGN(pf, vl);
            pf++;
            k--;
        }
    } else {
        o38 = v;
        owner = o38;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        v34 = v;
        if ((u32)v34->unk0 != 0) {
            v30 = v;
            c2c = v30->unk0;
        } else {
            c2c = 1;
        }
        cap = c2c;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        thisp = &tmp;
        n98 = OpNew(cap * sizeof(M783POINT));
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_3F5);
            fn_800F6464();
        }
        n9c = n98;
        tmp.data = n9c;
        p28 = &tmp.unk0;
        *p28 = cap;
        dst = tmp.data;
        pd24 = &v->data;
        t20 = *pd24;
        src = t20;
        pd1c = &v->data;
        t18 = *pd1c + v->count;
        eb8 = t18;
        while (src < pos) {
            M783_PT_CONSTRUCT(a14, b4, dst, src)
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            M783_PT_CONSTRUCT(a10, b5, dst, val)
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            M783_PT_CONSTRUCT(a0c, b6, dst, src)
            src++;
            dst++;
            tmp.count++;
        }
        if (&tmp != v) {
            s68 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = s68;
            s74 = tmp.data;
            tmp.data = v->data;
            v->data = s74;
            s70 = tmp.count;
            tmp.count = v->count;
            v->count = s70;
        }
        fn_1_D54C(&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}

/* Hanging chain (hook model drawn between two anchors): points along a line, with a random sag in the middle. */
typedef struct M783Chain_s {
    /* 0x00 */ M783HOOK hook;
    /* 0x08 */ s32 view;
    /* 0x0C */ f32 length;
    /* 0x10 */ u8 flag10 : 1;
    /* 0x14 */ M783POINTVEC points;
    /* 0x20 */ M783INTVEC ptrs; /* anchor a, the points, anchor b */
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ M783VEC unk38;
} M783CHAIN;

extern f32 lbl_1_rodata_4C0;
extern f64 lbl_1_rodata_4C8;
extern f64 lbl_1_rodata_4D0;
extern f32 lbl_1_rodata_4D8;
extern f32 lbl_1_rodata_4DC;
extern f32 lbl_1_rodata_4E0;
extern f32 lbl_1_rodata_4E4;

void fn_1_A134(M783CHAIN *thisP);

#pragma dont_inline off
/* Chain ctor: view, two numbers, the two anchors (Vec *) and the length. */
/* Member vector construction: the member is reached through accessor levels (one value temp per level), then zeroed. */
static inline M783VEC *M783VecMem0(void *v) { return (M783VEC *)v; }
static inline M783VEC *M783VecMem(void *v) { return M783VecMem0(v); }
static inline M783VEC *M783VecMemP(void *v) { return (M783VEC *)M783VecMem(v); }
static inline void M783VecZero(M783VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
/* vector<M783POINT> accessors (two-level storage reference, one-line begin / end). */
static inline M783POINT **M783PointDataRef0(M783POINTVEC *v) { return &v->data; }
static inline M783POINT **M783PointDataRef(M783POINTVEC *v) { return M783PointDataRef0(v); }
static inline M783POINT *M783PointBegin(M783POINTVEC *v) { return *M783PointDataRef(v); }
static inline M783POINT *M783PointEnd(M783POINTVEC *v) { return *M783PointDataRef(v) + v->count; }
static inline M783POINT *M783PointAt(M783POINTVEC *v, u32 i) { return *M783PointDataRef(v) + i; }
static inline u32 M783PointSize(M783POINTVEC *v) { return v->count; }
/* vector<T *> front / back / erase and vector<M783POINT> element access (one-line accessors over the two-level storage reference). */
static inline u32 M783PVecSize(M783INTVEC *v) { return v->count; }
static inline s32 *M783PVecAt0(M783INTVEC *v, u32 i) { return *IVecDataRef(v) + i; }
static inline void **M783PVecAt(M783INTVEC *v, u32 i) { return (void **)M783PVecAt0(v, i); }
static inline s32 *M783PVecFront0(M783INTVEC *v) { return *IVecDataRef(v); }
static inline void **M783PVecFront(M783INTVEC *v) { return (void **)M783PVecFront0(v); }
static inline s32 *M783PVecBack0(M783INTVEC *v) { return *IVecDataRef(v) + v->count - 1; }
/* Typed element reference (one more casting level than M783PVecAt). */
static inline Vec **M783PVecAtVec(M783INTVEC *v, u32 i) { return (Vec **)M783PVecAt(v, i); }
static inline void **M783PVecBack(M783INTVEC *v) { return (void **)M783PVecBack0(v); }
/* Vec setter taking doubles (frsp at each store). */
static inline void M783_VecSetD(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
/* Linear blend with a double weight (float result). */
static inline f32 M783_Lerp(f32 a, f32 b, f64 t) { return (1.0 - t) * a + t * b; }

M783CHAIN *fn_1_9D1C(M783CHAIN *thisP, s32 view, s32 a2, s32 a3, Vec *a4, Vec *a5, f32 len)
{
    /* block-local: other source files of the original */
    extern void fn_1_CDA4(M783POINTVEC *v, M783POINT *pos, u32 n, M783POINT *volatile val);
    extern void fn_1_1538(M783INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
    extern void fn_1_A134(M783CHAIN *thisP);
    M783POINT tmp;
    M783POINT *it;
    s32 i;
    s32 n;
    M783POINT *end;

    fn_1_205AC(&thisP->hook);
    thisP->hook.vtbl = (void **)lbl_1_data_3C8;
    thisP->view = view;
    thisP->length = len / lbl_1_rodata_4C0;
    thisP->flag10 = 0;
    M783VecZero(M783VecMem(&thisP->points));
    M783VecZero(M783VecMem(&thisP->ptrs));
    thisP->unk2C = 0;
    thisP->unk30 = a2;
    thisP->unk34 = a3;
    M783VecZero(M783VecMemP(&thisP->unk38));
    fn_1_22560((M783MODELREC *)thisP, 1 << view);
    fn_1_22528((M783MODELREC *)thisP, 4);
    n = (s32)(thisP->length / lbl_1_rodata_4C8) | 1;
    for (i = 1; i < n; i++) {
        fn_1_4DEC(&tmp);
        fn_1_CDA4(&thisP->points, M783PointEnd(&thisP->points), 1, &tmp);
        fn_1_4F7C(&tmp, -1);
    }
    M783_IVecPush(&thisP->ptrs, (s32 *)&a4);
    it = M783PointBegin(&thisP->points);
    end = M783PointEnd(&thisP->points);
    while (it != end) {
        M783_IVecPush(&thisP->ptrs, (s32 *)&it);
        it++;
    }
    M783_IVecPush(&thisP->ptrs, (s32 *)&a5);
    fn_1_A134(thisP);
    return thisP;
}
#pragma dont_inline on

/* Lays the points on the line between the anchors, then adds a random sag to the middle point. */
#pragma dont_inline off
void fn_1_A134(M783CHAIN *thisP)
{
    extern f32 fn_1_258A0(f32 a, f32 b); /* block-local: another source file */
    extern M783POINT *fn_1_5364(M783POINT *p, Vec *pos);
    Vec *a = (Vec *)*M783PVecFront(&thisP->ptrs);
    Vec *b = (Vec *)*M783PVecBack(&thisP->ptrs);
    s32 n = M783PointSize(&thisP->points);
    s32 i;
    Vec v;
    Vec sag;
    M783POINT *mid;
    f64 sx;
    f64 sy;
    f64 sz;

    for (i = 0; i < n; i++) {
        v.x = M783_Lerp(a->x, b->x, (f64)(i + 1) / (f64)(n + 1));
        v.y = M783_Lerp(a->y, b->y, (f64)(i + 1) / (f64)(n + 1));
        v.z = M783_Lerp(a->z, b->z, (f64)(i + 1) / (f64)(n + 1));
        fn_1_5364(M783PointAt(&thisP->points, i), &v);
    }
    sz = thisP->length * fn_1_258A0(lbl_1_rodata_4D8, lbl_1_rodata_4DC);
    sy = thisP->length * fn_1_258A0(lbl_1_rodata_4D8, lbl_1_rodata_4E0);
    sx = thisP->length * fn_1_258A0(lbl_1_rodata_4E4, lbl_1_rodata_4E0);
    M783_VecSetD(&sag, sx, sy, sz);
    mid = M783PointAt(&thisP->points, n / 2);
    PSVECAdd(&sag, &mid->pos, &mid->pos);
    thisP->unk2C = 0;
}

#pragma dont_inline on
/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_9370 {
extern "C" char lbl_1_data_38D[];
extern "C" char lbl_1_data_378[];
extern "C" void fn_1_9370(__vector<u32, lbl_1_data_38D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_378);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u32 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
#pragma dont_inline off

GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

/* Adds a player to the first free winner slot. */
void fn_1_2152C(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = player;
            break;
        }
    }
}

#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_19FC8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M783CALLER f; \
            M783CALLER g; \
            M783CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_194A0; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1A0D4(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_13E8, (mp)->key); \
        } \
    }

/* Posts an event with a payload pointer: delayed when delay > 0, else delivered now. */

/* ===== Event hub tick (job r1p6) ===== */

extern f64 lbl_1_rodata_958;
extern void fn_1_1DEE8(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp);
extern void fn_1_1DC3C(M783QENT *first, M783QENT *last, u8 *cmp);
extern void fn_1_1D918(M783PQ *q);
extern void fn_1_192D8(M783EVHUB *hub, M783EVMSG *msg);
#pragma dont_inline off

/* pop_heap. */
void fn_1_1DC3C(M783QENT *first, M783QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M783QENT t2;
    M783QENT t1;
    u8 *pc;

    if (n >= 2) {
        last--;
        if (n == 2) {
            QENT_TMP(t1, first)
            QENT_COPY(first, last)
            QENT_COPY(last, &t1)
        } else {
            n--;
            QENT_TMP(t2, last)
            QENT_COPY(last, first)
            c = *cmp;
            pc = &c;
            fn_1_1DEE8(first, n, 0, &t2, pc);
        }
    }
}
#pragma dont_inline on

/* pop: pop_heap then drop the last element. */
void fn_1_1D918(M783PQ *q)
{
    M783QENT *e;
    M783QENT **pd;
    M783QENT **pd2;
    M783QENT **pd3;
    u8 *pc;
    M783QENT *last;
    M783QENT *first;
    u8 c;

    c = q->cmp;
    pc = &c;
    pd = &q->data;
    last = *pd + q->count;
    pd2 = &q->data;
    first = *pd2;
    fn_1_1DC3C(first, last, pc);
    pd3 = &q->data;
    e = *pd3 + --q->count;
    e = e; // MATCH HACK
}
#pragma dont_inline off

/* make_heap. */
/* __adjust_heap call with the comparator passed by value (the STL copies the functor). */
static inline void QEntAdjustHeap(M783QENT *first, s32 n, s32 hole, M783QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1DEE8(first, n, hole, val, pc);
}

void fn_1_1DD60(M783QENT *first, M783QENT *volatile last, u8 *cmp)
{
    s32 n;
    s32 parent;
    s32 ci;
    s32 child;
    M783QENT *cl;
    M783QENT *cr;
    M783QENT *cp;
    M783QENT *pp;

    n = last - first;
    if (n >= 2) {
        pp = first + (parent = (n - 2) / 2);
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGt(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGt(pp, cp)) {
                M783QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                QEntAdjustHeap(first, n, child, &tmp, *cmp);
            }
            if (parent-- == 0) {
                break;
            }
            pp--;
            ci -= 2;
            cr -= 2;
            cl -= 2;
            child = ci;
            cp = cr;
            if (QEntGt(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}

/* adjust_heap (sift down), the comparator is unused. */
void fn_1_1DEE8(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp)
{
    M783QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M783QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}
#pragma dont_inline on

f32 fn_1_1CD8C(f32 x)
{
    return lbl_1_rodata_958 * x;
}

/* Fires an event now: calls every functor registered for its key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_192D8 {
extern "C" void fn_1_1A0D4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_194A0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_13E8[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1A0D4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    __vector<EventEntry> queue;
    s32 compare;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_19FC8(__channel_map *self, const s32 &key);
extern "C" void fn_1_192D8(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_19FC8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_194A0), packet));
            return;
        }
    }
    printf(lbl_1_data_13E8, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Per-frame hub tick: advances the frame and time, then fires every queued event that is due. */
void fn_1_19208(void)
{
    M783EVHUB *tmp = lbl_1_bss_180;
    M783EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M783PQ *q;

        t = fn_1_1CD8C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = (M783PQ *)&hub->queue;
        while ((u32)q->count != 0) {
            void **dp = (void **)&q->data;
            M783QENT *e1 = (M783QENT *)*dp;
            M783QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_192D8(hub, &e->msg);
            fn_1_1D918(q);
        }
    }
}

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M783Bound_s {
    /* 0x0 */ M783PTMF mfn;
    /* 0xC */ void *obj;
} M783BOUND;

/* Per-frame engine tick: calls the bound member function for every registered type. */
#pragma cplusplus on
extern "C" void fn_1_1E724(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M783BOUND ret;
    M783BOUND bc;
    M783BOUND b;
    M783PTMF m3;
    M783PTMF m1;
    M783PTMF m2;
    M783TNODE *i;
    M783TNODE *bvar;
    M783TNODE *volatile last2;
    M783TNODE *last;
    M783REG *volatile t1;
    M783REG *volatile t2;
    M783PTMF *volatile pm3;
    M783BOUND *volatile pb1;
    M783BOUND *volatile pb2;
    M783TNODE *volatile e1;
    M783TNODE **volatile pl;
    M783TNODE **volatile pbv;
    M783TPAIR *volatile kp;
    M783REG *reg;
    M783BOUND *rb1;
    M783BOUND *rb3;
    M783TNODE **rl1;
    M783TNODE **rl2;
    M783TNODE **pd;
    M783TNODE **rv1;
    M783TNODE **rv2;
    M783REG *rg2;
    M783REG *rg3;
    M783TPAIR *kr;
    M783REG *rg1;
    void *o;
    M783TNODE *e;
    M783TNODE *b0;

    t1 = (M783REG *)lbl_1_bss_2C;
    t2 = t1;
    reg = t2;
    m1 = *(M783PTMF *)&lbl_1_data_14C0;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rg1 = reg;
    b.mfn = m3;
    pb1 = &b;
    rb1 = pb1;
    b.obj = rg1;
    pb2 = &b;
    rb3 = &b;
    bc = *rb3;
    rg2 = reg;
    e1 = (M783TNODE *)&rg2->types.root;
    e = e1;
    last = e;
    rl1 = &last;
    pl = &last;
    rl2 = &last;
    last2 = *rl2;
    rg3 = reg;
    pd = &rg3->types.begin;
    b0 = *pd;
    bvar = b0;
    rv1 = &bvar;
    pbv = &bvar;
    rv2 = &bvar;
    i = *rv2;
    /* MATCH HACK */
    (void)rb1, (void)rb1;
    (void)rl1, (void)rl1;
    (void)rv1, (void)rv1;
    while (i != last2) {
        kp = &i->pair;
        kr = kp;
        o = bc.obj;
        (((M783PtmfObj *)o)->*(*(M783PTMFN *)&bc.mfn))(kr);
        fn_1_1A0D4(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset

/* ===== Game shell: round thread, messages, results (job r1p6) ===== */

#pragma dont_inline off
extern s16 GMesCreate(s16 mesNo, ...);
extern u8 GMesStatGet(s16 id);
extern void fn_1_F7B8(s32 id);
extern void fn_1_21614(void);
extern void fn_1_21674(void);
extern u8 fn_1_216D4(void);
extern void fn_1_21750(void);
extern void fn_1_2D90(M783GAME *g);
extern u8 fn_1_2D04(M783GAME *g);
extern u8 fn_1_273DC(void *timer);
extern void fn_1_27290(void *timer, s32 offType);
extern void fn_1_27344(void *timer);
extern s32 ThreadResume(void *thread, s32 arg);

/* Game thread body: intro, countdown, round loop, result display, exit request. */
void fn_1_2B54(M783GAME *g)
{
    s32 *pre;
    void *timer;
    u8 start;
    M783GAMEDATA *st3;
    s32 jingle;
    int bgm;
    M783GAMEDATA *st1;
    M783GAMEDATA *st2;

    st1 = g->data;
    pre = &st1->timerTime;
    st2 = g->data;
    timer = st2->timer;
    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield(g->thread, 0);
    }
    fn_1_F7B8(0x7A3);
    fn_1_19B7C(0, 0, 0.0f);
    fn_1_2D90(g);
    fn_1_19B7C(0, 1, 0.0f);
    fn_1_2D90(g);
    bgm = HuAudBGMPlay(0x39);
    fn_1_21614();
    fn_1_2D90(g);
    fn_1_19B7C(0, 2, 0.0f);
    while (!fn_1_2D04(g)) {
        start = 0;
        if (*pre > 0) {
            if ((*pre -= 1) == 0) {
                start = 1;
            }
        }
        if (start) {
            fn_1_27290(timer, 1);
        }
        ThreadYield(g->thread, 0);
    }
    if (*pre <= 0) {
        fn_1_27344(timer);
    }
    fn_1_21674();
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_2D90(g);
    fn_1_19B7C(0, 5, 0.0f);
    fn_1_21750();
    st3 = g->data;
    if (st3->won) {
        jingle = 0x68;
    } else {
        jingle = 0x6A;
    }
    HuAudJinglePlay(jingle);
    fn_1_2D90(g);
    GameShell_Finish();
    for (;;) {
        ThreadYield(g->thread, -1);
    }
}

/* Round-over check: the countdown timer expired (logs event 4) or the won flag is set. */
u8 fn_1_2D04(M783GAME *g)
{
    u8 done;
    u8 ret;
    M783GAMEDATA *st2;
    M783GAMEDATA *st;

    st = g->data;
    done = fn_1_273DC(st->timer);
    if (done) {
        fn_1_19B7C(0, 4, 0.0f);
    }
    ret = 1;
    if (!done) {
        st2 = g->data;
        if (!st2->won) {
            ret = 0;
        }
    }
    return ret;
}

/* Waits until the message window is done, then until the busy counter (data+0x40) drops to 0. */
void fn_1_2D90(M783GAME *g)
{
    M783GAMEDATA *d;

    while (!fn_1_216D4()) {
        ThreadYield(g->thread, 0);
    }
    while ((d = g->data, d->unk40 > 0)) {
        ThreadYield(g->thread, 0);
    }
}

void fn_1_F7B8(s32 id)
{
    HuAudFXPlay(id);
}

void fn_1_21614(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

void fn_1_21674(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

u8 fn_1_216D4(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = (shell->mode <= 0);

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}

/* Sorts the winners by group, then shows the winner box (or the draw box when nobody won). */
void fn_1_21750(void)
{
    s32 tmp;
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    s = ShellInst;
    s2 = s;
    shell = s2;
    shell->mode = lbl_1_bss_18C;
    winner = shell->winner;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] |= GwPlayerConf[winner[n]].grp << 16;
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1 && winner[j - 1] > winner[j]; j--) {
            tmp = winner[j - 1];
            winner[j - 1] = winner[j];
            winner[j] = tmp;
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] &= 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        chr[m] = winner[m] < 0 ? -1 : GwPlayerConf[winner[m]].charNo;
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}

/* Time constants: 2 s, then two 3.5 s values (lbl_1_bss_68..70). */
#pragma dont_inline on
void fn_1_3004(void)
{
    lbl_1_bss_68 = SecToFrames(2);
    lbl_1_bss_6C = (s32)SecToFramesF(3.5);
    lbl_1_bss_70[0] = (s32)SecToFramesF(3.5);
}
#pragma dont_inline off

/* Shell vtable slot 3 (setup): seeds the RNG, builds the camera, world and objects. */
void fn_1_2788();
void fn_1_6088(void);
void fn_1_2A28(M783GAME *g)
{
    M783GAMEDATA *d;
    void *view;

    fn_1_2578C(OSGetTick());
    d = g->data;
    view = d->view;
    fn_1_26FC(view);
    fn_1_2740(view);
    fn_1_2788(view);
}

/* Shell vtable slot 4 (update): resume the game thread, then run the hub and registry ticks. */
void fn_1_2A88(M783GAME *g)
{
    ThreadResume(g->thread, 0);
    fn_1_19208();
    fn_1_1E724();
}

/* Event handler: 3 = round won, 6 = busy counter up, 7 = busy counter down (min 0). */
void fn_1_2AC4(M783GAME *g, struct M783Msg_s *ev)
{
    M783GAMEDATA *st;
    s32 *busy;

    st = g->data;
    busy = &st->unk40;
    switch (ev->type) {
        case 3: {
            M783GAMEDATA *st2 = g->data;

            st2->won = 1;
            break;
        }
        case 6:
            *busy = *busy + 1;
            break;
        case 7:
            if ((*busy -= 1) < 0) {
                *busy = 0;
            }
            break;
    }
}

void fn_1_2788()
{
    fn_1_6088();
}

/* ===== Game data teardown and tuning constants (job r1p6) ===== */
#pragma dont_inline on

typedef struct M783DataHolder_s {
    /* 0x0 */ M783GAMEDATA *data;
} M783DATAHOLDER;

/* Game data holder destructor: destroys the view, the timer wrapper, the registry and the event hub, then frees the data. */
void *fn_1_2E00(M783DATAHOLDER *h, s16 del)
{
    M783GAMEDATA *st;

    if (h != 0) {
        st = h->data;
        if (st != 0) {
            fn_1_2694(st->view, -1);
            fn_1_27094(st->timer, -1);
            fn_1_1E270((M783REG *)st->sub, -1);
            fn_1_19104(st, -1);
            OpDelete(st);
        }
        if (del > 0) {
            OpDelete(h);
        }
    }
    return h;
}

/* Time constants for the round: 2 s, 3.5 s, 3.5 s, 5 min, 30 s, plus two float tunables. */
void fn_1_2E98(void)
{
    lbl_1_bss_48 = SecToFrames(2);
    lbl_1_bss_4C = (s32)SecToFramesF(3.5);
    lbl_1_bss_50 = (s32)SecToFramesF(3.5);
    lbl_1_bss_54 = MinToFrames(5);
    lbl_1_bss_58 = SecToFrames(30);
    lbl_1_bss_5C = 40.0f;
    lbl_1_bss_60 = 0.27240694f;
}

/* Second constant set: 5 min, 30 s, and the same two float tunables. */
void fn_1_4B08(void)
{
    lbl_1_bss_78 = MinToFrames(5);
    lbl_1_bss_7C = SecToFrames(30);
    lbl_1_bss_80 = 40.0f;
    lbl_1_bss_84[0] = 0.27240694f;
}

/* ===== Container and holder destructors, small slots (job r1p6) ===== */
#pragma dont_inline off

/* Vector buffer owners: free the buffer, then the object itself. */
void *fn_1_37BC(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_4C70(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_50A4(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_3850(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_4D04(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_5138(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

void *fn_1_3D94(void *obj, s16 del)
{
#define thisP ((M783INTVEC *)obj)
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* vector<Vec> holder: destroys the vector, then frees itself. */
void *fn_1_3CDC(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_4A20(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Model record owner: releases the model, then frees itself. */
void *fn_1_3D34(M783MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_2214C(r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

/* Singleton release (path table pointer bss_38). */
void *fn_1_4D90(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Vector of owned model records: destroys and frees each, then releases the buffer and the object. */
void *fn_1_4B7C(M783INTVEC *v, s16 del)
{
    if (v != 0) {
        s32 **p;

        for (p = (s32 **)IVecBegin(v); p != (s32 **)IVecEnd(v);) {
            M783MODELREC *o = (M783MODELREC *)*p++;

            if (o != 0) {
                if (o != 0) {
                    fn_1_2214C(o, -1);
                }
                OpDelete(o);
            }
        }
        v->count = 0;
        if (v != 0) {
            if (v != 0) {
                if (v != 0) {
                    IVecFreeBuf(v);
                }
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Model holder dtor: deletes the child objects, frees the vector, releases the model. */
M783HOLD *fn_1_D734(M783HOLD *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->vec != 0) {
            s32 **p;

            for (p = (s32 **)IVecBegin(&thisP->vec); p != (s32 **)IVecEnd(&thisP->vec);) {
                fn_1_DB20(*p++, 1);
            }
            thisP->vec.count = 0;
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    if (&thisP->vec != 0) {
                        IVecFreeBuf(&thisP->vec);
                    }
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_2214C(&thisP->model, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Slot of data_15C. */
void fn_1_D94C(M783HOLD *thisP);
void fn_1_3C20(void *thisP)
{
    fn_1_D94C((M783HOLD *)((u8 *)thisP + 0x14));
}

/* Calls a bound member function (data_4C8) on every child object of the holder. */
#pragma cplusplus on
extern "C" void fn_1_D94C(M783HOLD *self)
{
    /* stack objects, highest slot first */
    M783PTMF ret;
    M783PTMF fn;
    M783PTMF c;
    M783PTMF a;
    M783PTMF b;
    s32 **it;
    M783PTMF *p2;
    s32 **pd;
    s32 **pd2;
    s32 **end;
    void *obj;
    M783PTMF *p1;
    s32 **e0;
    s32 **e1;
    s32 **b0;
    s32 **b1;

    a = *(M783PTMF *)lbl_1_data_4C8;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    pd = (s32 **)&self->vec.data;
    e0 = (s32 **)*pd + self->vec.count;
    e1 = e0;
    end = e1;
    pd2 = (s32 **)&self->vec.data;
    b0 = (s32 **)*pd2;
    b1 = b0;
    (void)p1; // MATCH HACK
    for (it = b1; it != end; it++) {
        obj = *it;
        (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset

/* Point integrate: pos += vel (slot of data_1F8). */
void fn_1_57E8(M783POINT *p)
{
    PSVECAdd(&p->vel, &p->pos, &p->pos);
}

/* Plane from a normal and a point: n = normalize(dir), d = -dot(n, point). */
typedef struct M783Plane_s {
    /* 0x0 */ Vec n;
    /* 0xC */ f32 d;
} M783PLANE;

void fn_1_2487C(M783PLANE *pl, Vec *dir, Vec *pt)
{
    f32 dot;

    PSVECNormalize(dir, &pl->n);
    dot = PSVECDotProduct(&pl->n, pt);
    pl->d = -dot;
}

/* World object destructor: releases the arrays, the model holder and the model, clears the singleton bss_38. */
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

#pragma dont_inline off
M783WORLD *fn_1_31D4(M783WORLD *thisP, s16 del)
{
    extern void *fn_1_D734(void *thisP, s16 del); /* block-local: another source file */

    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_15C;
        __destroy_arr(thisP->arr, fn_1_3C7C, 0xC, 2);
        if (&thisP->v3C != 0) {
            if (&thisP->v3C != 0) {
                fn_1_4A20(&thisP->v3C, 0);
            }
        }
        if (&thisP->v30 != 0) {
            s32 **p;

            for (p = (s32 **)IVecBegin((M783INTVEC *)&thisP->v30); p != (s32 **)IVecEnd((M783INTVEC *)&thisP->v30);) {
                M783MODELREC *o = (M783MODELREC *)*p++;

                if (o != 0) {
                    if (o != 0) {
                        fn_1_2214C(o, -1);
                    }
                    OpDelete(o);
                }
            }
            thisP->v30.count = 0;
            if (&thisP->v30 != 0) {
                if (&thisP->v30 != 0) {
                    if (&thisP->v30 != 0) {
                        IVecFreeBuf((M783INTVEC *)&thisP->v30);
                    }
                }
            }
        }
        if (&thisP->v24 != 0) {
            s32 **p;

            for (p = (s32 **)IVecBegin((M783INTVEC *)&thisP->v24); p != (s32 **)IVecEnd((M783INTVEC *)&thisP->v24);) {
                M783MODELREC *o = (M783MODELREC *)*p++;

                if (o != 0) {
                    if (o != 0) {
                        fn_1_2214C(o, -1);
                    }
                    OpDelete(o);
                }
            }
            thisP->v24.count = 0;
            if (&thisP->v24 != 0) {
                if (&thisP->v24 != 0) {
                    if (&thisP->v24 != 0) {
                        IVecFreeBuf((M783INTVEC *)&thisP->v24);
                    }
                }
            }
        }
        fn_1_D734(&thisP->hold, -1);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_2214C(&thisP->model, -1);
            }
        }
        fn_1_1E0F4(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_38 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Round update (job r1p6) ===== */

typedef struct M783Sph_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M783SPH;

extern s32 fn_1_26408(M783SPH *a, M783SPH *b, f32 w, f32 k);
extern f32 lbl_1_rodata_320;
extern void fn_1_80DC(void);
#pragma dont_inline on

/* Per-frame player update: pushes the player pairs apart, runs the point hooks, calls the per-player step, then the camera step. */
#pragma cplusplus on
extern "C" void fn_1_786C(void)
{
    /* stack objects, highest slot first */
    M783SPH sa;
    M783SPH sb;
    M783PTMF t;
    M783PTMF a;
    M783PTMF c;
    M783PTMF fn;
    M783PTMF ret;
    M783PTMF b;
    s32 **volatile b1; // MATCH HACK
    M783POINT *pa;
    M783POINT *pb;
    s32 i;
    s32 **it;
    M783PLAYER **qa1;
    M783PLAYER **qb1;
    M783PTMF *p2;
    s32 **end;
    void *obj;
    M783PLAYER **qa0;
    M783PLAYER **qb0;
    M783PTMF *p1;
    s32 **e0;
    s32 **e1;
    s32 **b0;

    for (i = 0; i < 4; i++) {
        qa0 = (M783PLAYER **)lbl_1_bss_F4[2] + i * 2;
        qa1 = qa0;
        pa = &(*qa1)->pt;
        qb0 = (M783PLAYER **)lbl_1_bss_F4[2] + (i * 2 + 1);
        qb1 = qb0;
        pb = &(*qb1)->pt;
        sa.pos = pa->pos;
        sa.radius = lbl_1_bss_B0;
        sb.pos = pb->pos;
        sb.radius = lbl_1_bss_B0;
        if ((u8)fn_1_26408(&sa, &sb, lbl_1_rodata_320, lbl_1_rodata_2C4)) {
            pa->pos.x = sa.pos.x;
            pa->pos.y = sa.pos.y;
            pa->pos.z = sa.pos.z;
            pb->pos.x = sb.pos.x;
            pb->pos.y = sb.pos.y;
            pb->pos.z = sb.pos.z;
        }
    }
    fn_1_56BC();
    t = *(M783PTMF *)lbl_1_data_2D8;
    a = t;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    e0 = (s32 **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1];
    e1 = e0;
    end = e1;
    b0 = (s32 **)lbl_1_bss_F4[2];
    b1 = b0;
    (void)p1; // MATCH HACK
    for (it = b1; it != end; it++) {
        obj = *it;
        (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&fn))();
    }
    ret = fn;
    fn_1_80DC();
    *(bool *)&lbl_1_bss_104 = !lbl_1_bss_104; // MATCH HACK
}
#pragma cplusplus reset

/* ===== Round resolution: picks the winning pair (job r1p6) ===== */

#pragma dont_inline off
extern void fn_1_9370(M783VEC *v, u32 n, s32 *valp);

#pragma cplusplus on
extern "C" {
/* Player registry accessors (vector<Player *> bss_F4). */
static inline M783PLAYER **M783PlayerAt0(s32 idx) { return (M783PLAYER **)lbl_1_bss_F4[2] + idx; }
static inline M783PLAYER **M783PlayerAt1(s32 idx) { return (M783PLAYER **)M783PlayerAt0(idx); }
static inline s32 **M783PlayersBegin0(void) { return (s32 **)lbl_1_bss_F4[2]; }
static inline s32 **M783PlayersBegin(void) { return (s32 **)M783PlayersBegin0(); }
static inline s32 **M783PlayersEnd0(void) { return (s32 **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1]; }
static inline s32 **M783PlayersEnd(void) { return (s32 **)M783PlayersEnd0(); }

/* vector<int> accessors on a local vector (no storage reference hop). */
static inline s32 *M783CandEnd(M783VEC *v) { return (s32 *)v->data + v->count; }
static inline u32 M783CandSize(M783VEC *v) { return v->count; }
static inline s32 *M783CandAt0(M783VEC *v, s32 i) { return (s32 *)v->data + i; }
static inline s32 *M783CandAt1(M783VEC *v, s32 i) { return (s32 *)M783CandAt0(v, i); }
static inline void M783CandFree(void *buf) { OpDelete(buf); }
static inline void M783CandDtor(M783VEC *v)
{
    if (v->data != 0) {
        M783CandFree(v->data);
    }
}
static inline s32 M783PlayerSlotNo(M783PLAYER *p) { return p->slot; }
static inline M783PTMF *M783PtmfRef0(M783PTMF *p) { return p; }
static inline M783PTMF *M783PtmfRef(M783PTMF *p) { return M783PtmfRef0(p); }

/* A player is still in the round when it is flagged active (bit 1) and has none of the out flags (0xBF80). */
static inline bool M783PlayerAlive(M783PLAYER *pl) { return ((u32)pl->flags & 2) != 0 && ((u32)pl->flags & 0xBF80) == 0; }

/* Makes a player of the winning pair a winner: win state, shell list, event 6. */
static inline void M783PlayerWin(M783PLAYER *w)
{
    extern void fn_1_2152C(s32 player); /* block-local: another source file */

    M783_SET_CB(w->state, *(M783PTMF *)lbl_1_data_2B4);
    fn_1_2152C(M783PlayerSlotNo(w));
    fn_1_19B7C(1, 6, 0.0f);
}

/* for_each(players.begin(), players.end(), mem_fun(f)). */
static inline void M783PlayersEach(M783PTMF *f)
{
    M783PTMF tb;
    M783PTMF ret;
    M783PTMF fn;
    M783PTMF tc;
    M783PTMF ta;
    void *obj;
    s32 **end;
    s32 **it;

    ta = *f;
    tb = ta;
    tc = tb;
    (void)M783PtmfRef(&tc);
    fn = *M783PtmfRef(&tc);
    end = M783PlayersEnd();
    for (it = M783PlayersBegin(); it != end; it++) {
        obj = *it;
        (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&fn))();
    }
    ret = fn;
}

/* Once the round is decided (bss_100 >= 0 means done): checks which of the four pairs still have both players alive,
   sets every pair to the lose states, then picks one of the alive pairs at random as the winner. Winners go to the shell
   list and event 6 is posted for each. Finally calls the win ptmf on all players and posts event 3 with the pair index. */
void fn_1_80DC(void)
{
    extern s32 fn_1_257E4(s32 n); /* block-local: another source file */
    M783VEC cand;
    s32 i;
    M783VEC *cp;
    M783VEC *cv;
    s32 j;
    M783PLAYER *a;
    M783PLAYER *b;
    M783PLAYER *w0;
    M783PLAYER *w1;
    M783PLAYER *a2;
    M783PLAYER *b2;

    if (lbl_1_bss_100 < 0) {
        cp = &cand;
        cv = cp;
        cv->unk0 = 0;
        cv->count = 0;
        cv->data = NULL;
        fn_1_9370(cv, 4, (s32 *)lbl_1_data_308);
        cand.count = 0;
        for (i = 0; i < 4; i++) {
            a = *M783PlayerAt1(i * 2);
            b = *M783PlayerAt1(i * 2 + 1);
            if (M783PlayerAlive(a)) {
                if (M783PlayerAlive(b)) {
                    fn_1_1538((M783INTVEC *)&cand, M783CandEnd(&cand), 1, &i);
                }
            }
        }
        if ((u32)cand.count == 0) {
            M783CandDtor(&cand);
            return;
        }
        for (j = 0; j < 4; j++) {
            a2 = *M783PlayerAt1(j * 2);
            b2 = *M783PlayerAt1(j * 2 + 1);
            M783_SET_CB(a2->state, *(M783PTMF *)lbl_1_data_2E4);
            M783_SET_CB(b2->state, *(M783PTMF *)lbl_1_data_2F0);
        }
        lbl_1_bss_100 = *M783CandAt1(&cand, fn_1_257E4(M783CandSize(&cand)));
        w0 = *M783PlayerAt1(lbl_1_bss_100 * 2);
        w1 = *M783PlayerAt1(lbl_1_bss_100 * 2 + 1);
        M783PlayerWin(w0);
        M783PlayerWin(w1);
        {
            M783PTMF t;

            t = *(M783PTMF *)lbl_1_data_2FC;
            M783PlayersEach(&t);
        }
        fn_1_198B8(0, 3, (s32 *)&lbl_1_bss_100, 0.0f);
        M783CandDtor(&cand);
    }
}
}
#pragma cplusplus reset

/* ===== Round setup (job r1p6) ===== */

extern f32 lbl_1_rodata_29C;

/* Event listener object (0x14): functor at +0, engine object (type 1) at +4. */
typedef struct M783Listener_s {
    /* 0x00 */ M783FUNCTOR fn;
    /* 0x04 */ M783OBJ base;
} M783LISTENER;


#pragma dont_inline off
#pragma cplusplus on
extern "C" {
static inline s32 *M783PlayersPushPos(void) { return (s32 *)lbl_1_bss_F4[2] + lbl_1_bss_F4[1]; }

/* Tie model ctor body (hook model base, vtable data_324, the anchor at +8). */
#define M783_TIE_CTOR(self, home, mask)            \
    fn_1_205AC(self);                               \
    (self)->vtbl = (void **)lbl_1_data_324;         \
    ((Vec **)(self))[2] = (home);                   \
    fn_1_22560((M783MODELREC *)(self), (mask));     \
    fn_1_22528((M783MODELREC *)(self), 2);

/* Owning pointer reset: deletes the old object (virtual dtor) when the pointer changes. */
#define M783_HOOK_RESET(slot, p)       \
    if ((slot) != (p)) {               \
        delete (M783VT4V *)(slot);     \
        (slot) = (p);                  \
    }

/* Spawns the eight players (sorted by group) into the registry vector bss_F4, pairs them up (two
 * per team, camera layer bit per pair), attaches a tie model and a chain model to each pair,
 * registers the per-frame hooks and the event listener, then resets the round state (bss_100 = -1
 * means undecided). The new-expressions and pointer resets are written out. */
void fn_1_6088(void)
{
    extern void fn_1_172E4(M783BITA *obj, u32 val); /* block-local: another source file */
    extern void fn_1_1E8D4(s32 category, void (*hook)(void));
    extern void fn_1_1E9DC(s32 category, void (*hook)(void));
    s32 order[8];
    /* stack locals, highest slot first */
    M783PLAYER *tmp;
    M783HOOK *nh1;
    M783HOOK *nh2;
    M783HOOK *nh3;
    M783LISTENER *lz;
    M783LISTENER *lret;
    M783HOOK *rt1;
    M783HOOK *rt2;
    M783PLAYER *a;
    M783PLAYER *b;
    s32 j;
    M783LISTENER *lis;
    M783HOOK *self1;
    M783HOOK *self2;
    u16 mask;
    s32 i;
    M783PLAYER *pl;
    M783HOOK *ch;
    M783HOOK *p1;
    M783HOOK *p2;

    fn_1_E7F4(order);
    lbl_1_bss_F4[1] = 0;
    for (i = 0; i < 8; i++) {
        pl = (M783PLAYER *)OpNew(0xD8);
        if (pl != 0) {
            pl = fn_1_652C(pl, order[i], (Vec *)lbl_1_data_248);
        }
        tmp = pl;
        fn_1_1538((M783INTVEC *)lbl_1_bss_F4, M783PlayersPushPos(), 1, (s32 *)&tmp);
    }
    for (j = 0; j < 4; j++) {
        a = *M783PlayerAt1(j * 2);
        b = *M783PlayerAt1(j * 2 + 1);
        a->partner = b;
        b->partner = a;
        a->set = 0;
        b->set = 1;
        b->pad = a->pad;
        mask = 1 << j;
        a->unk44 = mask;
        /* MATCH HACK */
        b->unk44 = (s32)mask;
        a->pt.pos.x = a->pt.pos.x - lbl_1_bss_CC;
        b->pt.pos.x = b->pt.pos.x + lbl_1_bss_CC;
        fn_1_5420(&a->pt);
        fn_1_5420(&b->pt);
        fn_1_22560(&a->ch.model, (s32)mask);
        fn_1_22560(&b->ch.model, (s32)mask);
        p1 = (M783HOOK *)OpNew(0xC);
        if (p1 != 0) {
            self1 = p1;
            M783_TIE_CTOR(self1, &a->home, (s32)mask)
            rt1 = self1;
            p1 = rt1;
        }
        nh1 = p1;
        M783_HOOK_RESET(a->tie, nh1)
        p2 = (M783HOOK *)OpNew(0xC);
        if (p2 != 0) {
            self2 = p2;
            M783_TIE_CTOR(self2, &b->home, (s32)mask)
            rt2 = self2;
            p2 = rt2;
        }
        nh2 = p2;
        M783_HOOK_RESET(b->tie, nh2)
        fn_1_172E4((M783BITA *)&a->focus, j);
        fn_1_172E4((M783BITA *)&b->focus, j);
        ch = (M783HOOK *)OpNew(0x44);
        if (ch != 0) {
            ch = (M783HOOK *)fn_1_9D1C((M783CHAIN *)ch, j, (s32)&a->pt, (s32)&b->pt, &a->home, &b->home, lbl_1_rodata_29C);
        }
        nh3 = ch;
        M783_HOOK_RESET(a->chain, nh3)
    }
    CharEffectLayerSet(3);
    fn_1_1E8D4(0, fn_1_75B0);
    fn_1_1E9DC(0, fn_1_786C);
    /* new Listener(): functor base, engine object (type 1), vtable data_354, then registers itself */
    if ((lz = (M783LISTENER *)OpNew(0x14)) != 0) {
        lis = lz;
        fn_1_1975C(&lis->fn);
        fn_1_1E018(&lis->base, 1);
        lis->fn.vtbl = lbl_1_data_354;
        lis->base.vtbl = (void **)((u8 *)lbl_1_data_354 + 0x10);
        fn_1_19864(lis, 0);
        lret = lis;
        lz = lret;
    }
    lbl_1_bss_100 = -1;
    lbl_1_bss_104 = 0;
}
}
#pragma cplusplus reset

#undef v
/* ===== Job r1p7 ===== */
#pragma dont_inline on

/* CharMotionKill functor (function pointer + character id) as copied by for_each. */
typedef struct M783KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M783KILLFN;

/* for_each(first, last, f): calls f(id, motion) for every cached motion. */
void fn_1_1813C(M783MOTENT *it, M783MOTENT *last, M783KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* Motion vector dtor: clears the elements, frees the buffer, then self. */
void *fn_1_187EC(void *thisP, s16 del)
{
    if (thisP != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_18878((M783CHARMOTVEC *)thisP);
        p2 = &((M783CHARMOTVEC *)thisP)->data;
        if (*p2 != 0) {
            p3 = &((M783CHARMOTVEC *)thisP)->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Character model dtor: kills every cached motion, closes the motion data, frees the vector and the model. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_178B8 {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
template <class First, class Second, class Result> class binder1st {
public:
    pointer_to_binary_function<First, Second, Result> op;
    First value;
    binder1st(const pointer_to_binary_function<First, Second, Result> &operation, const First first)
        : op(operation), value(first) {}
};
template <class First, class Second, class Result, class T>
inline binder1st<First, Second, Result> bind1st(
    const pointer_to_binary_function<First, Second, Result> &operation, const T &first)
{
    return binder1st<First, Second, Result>(operation, first);
}
typedef binder1st<s16, u32, void> MotionCleanup;
extern "C" void fn_1_1813C(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_187EC(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_2214C(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_178B8(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_1813C(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_187EC(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_2214C(self, -1);
            }
        }
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Player slot object dtor: the char model sits at +4. */
void *fn_1_24940(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_178B8(&((M783PLAYERCHR *)thisP)->ch, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Changes the character motion to the cached one for `key` unless it is already playing (shift over `a` frames). */
void fn_1_17C28(M783CHARMODEL *c, u32 key, f32 a, f32 b, s32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->model.model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    shift = CharMotionShiftIDGet((s16)c->id);
    if (shift < 0) {
        sel = cur;
    } else {
        sel = shift;
    }
    target = sel;
    mot = fn_1_17FA8(c, key);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
}

/* Time and tuning constants (a fourth copy of the set at bss_48 / 68 / 78). */
void fn_1_5F84(void)
{
    lbl_1_bss_90 = MinToFrames(5);
    lbl_1_bss_94 = SecToFrames(30);
    lbl_1_bss_98 = 40.0f;
    lbl_1_bss_9C = 0.27240694f;
}

/* Point registry dtor: clears the registry pointer (bss_A0). */
void *fn_1_5FF8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_A0 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Hook object dtor: the model record base sits at +0. */
void *fn_1_20600(void *thisP, s16 del)
{
    if (thisP != 0) {
        ((M783HOOK *)thisP)->vtbl = (void **)lbl_1_data_1528;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_2214C((M783MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Tie model dtor (vtable data_324), base dtor 20600. */
void *fn_1_64C8(void *thisP, s16 del)
{
    if (thisP != 0) {
        ((M783HOOK *)thisP)->vtbl = (void **)lbl_1_data_324;
        fn_1_20600(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Unlinks a bit node from the list at bss_178. */
void fn_1_172A8(M783BITNODE *p)
{
    M783BITNODE **link = &lbl_1_bss_178;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

/* Bit node dtor. */
void *fn_1_170B4(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_172A8(thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Moves a tracked point and its previous position by d. */
M783POINT *fn_1_53BC(M783POINT *p, Vec *d)
{
    M783POINT *r = p;

    PSVECAdd(d, &r->pos, &r->pos);
    PSVECAdd(d, &p->prev, &p->prev);
    return r;
}

/* Player state slot: runs the state ptmf (+0x2C) once, then the follow-up fn_1_75D0. */
void fn_1_6910(register M783PLAYER *p)
{
    asm {
        mr r3, p
        addi r12, p, 0x2c
        bl __ptmf_scall
        nop
    }
    fn_1_75D0(p);
}

/* Frames from hundredths: 100 * x / 60. */
f32 fn_1_D62C(f32 x)
{
    f32 t = 100.0f * x;

    return (1.0 / 60.0) * t;
}

void fn_1_224A8(M783MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

/* Vector<void*>::erase(it): shifts the tail down by one. */
void **fn_1_CD14(M783VEC *v, void **it)
{
    void **end;
    void **dst;
    void **src;
    void ***pd;
    u32 n;
    void **e0;

    pd = (void ***)&v->data;
    e0 = *pd + v->count;
    end = e0;
    n = (end - it) - 1;
    if (n != 0) {
        dst = it;
        for (src = it + 1; src < end;) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count = v->count - 1;
    return it;
}

f64 fn_1_9BA8(f64 x)
{
    f64 t = 100.0 * x;

    return (1.0 / 60.0) * t;
}

/* Wraps t into [min, max). */
f32 fn_1_9554(M783WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

f32 fn_1_975C(M783WRAP *w, f32 a, f32 b);

f32 fn_1_94A4(M783WRAP *w, f32 d)
{
    return fn_1_975C(w, w->val, d);
}

void fn_1_9468(M783WRAP *w, f32 t)
{
    w->val = fn_1_9554(w, t);
}

#define M783_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)

extern f32 lbl_1_rodata_320;

/* Shortest signed distance from a to b on the wrapped range (|d| < len / 2 stays, else goes the other way round). */
f32 fn_1_975C(M783WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;

    M783_WRAP(x, w, b);
    M783_WRAP(y, w, a);
    d = x - y;
    if (d < lbl_1_rodata_2A0) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_320) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_2A0) ? 1 : -1);
    }
    return r;
}


/* Runs the member function pointer f on every player of the registry vector (bss_F4). */
#pragma cplusplus on
extern "C" void fn_1_6950(M783PTMF *f)
{
    /* stack objects, highest slot first */
    M783PTMF ret;
    M783PTMF fn;
    M783PTMF c;
    M783PTMF a;
    M783PTMF b;
    void **it;
    M783PTMF *p2;
    void **end;
    void *obj;
    M783PTMF *p1;
    void **e0;
    void **e1;
    void **b0;
    void **b1;

    a = *f;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    e0 = (void **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1];
    e1 = e0;
    end = e1;
    b0 = (void **)lbl_1_bss_F4[2];
    b1 = b0;
    it = b1;
    (void)p1; // MATCH HACK
    for (; it != end; it++) {
        obj = *it;
        (((M783PtmfObj *)obj)->*(*(M783PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset

/* Player state: reset the controller (vtable slot 3), then switch to state data_2A8. */
#pragma cplusplus on
extern "C" void fn_1_6C84(M783PLAYER *p)
{
    M783AI *ai;
    M783PTMF st;

    ai = (M783AI *)p->ctl;
    ((M783AiV *)ai)->reset();
    st = *(M783PTMF *)lbl_1_data_2A8;
    p->state = st;
}
#pragma cplusplus reset

/* Player state: post event 6 busy+1 style notice (type 6, no delay), then state data_290. */
void fn_1_6A64(M783PLAYER *p)
{
    M783PTMF st;

    fn_1_19B7C(1, 6, lbl_1_rodata_2A0);
    st = *(M783PTMF *)lbl_1_data_290;
    p->state = st;
}

/* Winner state: state data_2B4, add the player to the winner list, post busy+1. */
void fn_1_6F88(M783PLAYER *p)
{
    M783PTMF st;
    s32 slot;

    st = *(M783PTMF *)lbl_1_data_2B4;
    p->state = st;
    slot = p->slot;
    fn_1_2152C(slot);
    fn_1_19B7C(1, 6, lbl_1_rodata_2A0);
}

extern f32 lbl_1_rodata_2BC;
extern Vec lbl_1_rodata_2B0;
extern f32 lbl_1_rodata_2C0;
extern f32 lbl_1_rodata_2C8;

/* A player is out of play when any of 0x407F is set in its flags (returns 1 when one is set). */
s32 fn_1_6F30(M783PLAYER *p)
{
    return (p->flags & 0x407F) != 0;
}

/* Player state: if both of the pair are flagged, tick the controller (slot 4); then clamp z into [bss_DC, bss_D8]. */
#pragma cplusplus on
extern "C" void fn_1_6D04(M783PLAYER *p)
{
    M783AI *ai;
    f32 c;
    f32 z;

    if ((u8)fn_1_6F30(p)) {
        if ((u8)fn_1_6F30(p->partner)) {
            ai = (M783AI *)p->ctl;
            ((M783AiV *)ai)->tick();
        }
    }
    z = p->pt.pos.z;
    if (z < lbl_1_bss_DC) {
        c = lbl_1_bss_DC;
    } else if (z > lbl_1_bss_D8) {
        c = lbl_1_bss_D8;
    } else {
        c = z;
    }
    p->pt.pos.z = c;
}
#pragma cplusplus reset

/* Player state: walk to the home spot (x = +-bss_CC by team side, z = bss_D0). While z is past bss_D0 steer with a
   normalized direction scaled by 0.45; once there, stop, post event 7 and switch to state data_29C. */
void fn_1_6ADC(M783PLAYER *p)
{
    f32 x;
    f32 dx;
    f32 dz;
    Vec v;
    Vec *pv;
    Vec *pv2;
    M783PTMF st;

    if (fn_1_6F1C((s32 *)p)) {
        x = -lbl_1_bss_CC;
    } else {
        x = lbl_1_bss_CC;
    }
    dx = x - p->pt.pos.x;
    dz = lbl_1_bss_D0 - p->pt.pos.z;
    v = lbl_1_rodata_2B0;
    v.x = dx;
    v.z = dz;
    if (p->pt.pos.z > lbl_1_bss_D0) {
        PSVECNormalize(&v, &v);
        pv = &v;
        pv2 = pv;
        PSVECScale(pv2, pv2, lbl_1_rodata_2BC);
        fn_1_6DE8((M783ACTOR *)p, v.x, v.z);
    } else {
        fn_1_6DE8((M783ACTOR *)p, lbl_1_rodata_2A0, lbl_1_rodata_2C0);
        fn_1_19B7C(1, 7, lbl_1_rodata_2A0);
        st = *(M783PTMF *)lbl_1_data_29C;
        p->state = st;
    }
}

/* Slot of data_2FC: while the chain exists and the player has dropped below z = -7300, update the chain. */
void fn_1_7014(M783PLAYER *p)
{
    M783HOOK *c;
    M783HOOK *c2;

    c = p->chain;
    if (c != 0) {
        if (p->pt.pos.z < lbl_1_rodata_2C8) {
            c2 = p->chain;
            fn_1_A814((M783CHAIN *)c2);
        }
    }
}

/* Moves the wrapped angle toward `target` by rate * shortest distance. */
void fn_1_94E0(M783WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_975C(w, w->val, target);

    w->val = fn_1_9554(w, w->val + rate * d);
}

/* Player movement pose: with the stick pushed, play the walk or run motion, move the point and turn toward the
   stick direction; with the stick idle, play the idle motion. Clears the stick afterwards. */
void fn_1_76D8(M783PLAYER *p)
{
    f32 m;
    f32 mag;
    u32 key;

    if ((u32)(p->flags & 0x407F) != 0) {
        m = PSVECMag((Vec *)&p->motion[0]);
        mag = m;
        if (mag <= lbl_1_rodata_2A0) {
            fn_1_17C28(&p->ch, 0xB00000, SecToFramesF(0.1), lbl_1_rodata_2A0, 0x40000001);
            return;
        }
        if (mag > lbl_1_bss_C8) {
            key = 0xB00002;
        } else {
            key = 0xB00001;
        }
        fn_1_17C28(&p->ch, key, 2.0f, lbl_1_rodata_2A0, 0x40000001);
        fn_1_53BC(&p->pt, (Vec *)&p->motion[0]);
        fn_1_94E0(&p->wrap, 180.0 * (atan2(p->motion[0], p->motion[2]) / 3.141592653589793), 0.2);
    }
    p->motion[0] = lbl_1_rodata_2A0;
    p->motion[1] = lbl_1_rodata_2A0;
    p->motion[2] = lbl_1_rodata_2A0;
}

/* Player per-frame: gravity-like fall of y, move/turn (76D8) unless the flag bit is set; a flagged player with an
   unflagged partner is pulled toward the partner's side; then the chain follows. */
void fn_1_75D0(M783PLAYER *p)
{
    M783PLAYER *partner;
    Vec v;
    Vec *pv;
    Vec *pv2;
    M783HOOK *c;
    M783HOOK *c2;

    p->pt.pos.y = p->pt.pos.y - 4.0f * lbl_1_bss_B4;
    if (!p->flag46) {
        fn_1_76D8(p);
    }
    if ((u32)(p->flags & 0x407F) != 0) {
        partner = p->partner;
        if ((u32)(partner->flags & 0x407F) == 0) {
            PSVECSubtract((Vec *)&p->motion[3], &p->pt.pos, &v);
            v.y = lbl_1_rodata_2A0;
            PSVECNormalize(&v, &v);
            pv = &v;
            pv2 = pv;
            PSVECScale(pv2, pv2, lbl_1_bss_C4);
            fn_1_53BC(&p->pt, &v);
        }
    }
    c = p->chain;
    if (c != 0) {
        c2 = p->chain;
        fn_1_A5FC((M783CHAIN *)c2);
    }
}

extern f32 lbl_1_rodata_218;
extern Vec lbl_1_rodata_334;
extern f32 lbl_1_rodata_340;

/* Path lookup: fetches the pair of hook points (2 * i, 2 * i + 1) of segment i (index clamped into range). Returns
   whether the requested index was in range. */
u8 fn_1_3A7C(M783WORLD *w, s32 idx, Vec *a, Vec *b)
{
    Vec *pa;
    Vec *pb;
    s32 half;
    s32 i;
    s32 j;
    Vec **pd0;
    Vec **pd1;
    u8 ok;
    u32 n;
    Vec *e0;
    Vec *e1;

    n = w->v3C.count;
    half = n >> 1;
    if (idx < 0) {
        i = 0;
    } else if (idx > half - 1) {
        i = half - 1;
    } else {
        i = idx;
    }
    j = i;
    pd0 = (Vec **)&w->v3C.data;
    e0 = *pd0 + j * 2;
    pa = e0;
    a->x = pa->x;
    a->y = pa->y;
    a->z = pa->z;
    pd1 = (Vec **)&w->v3C.data;
    e1 = *pd1 + (j * 2 + 1);
    pb = e1;
    b->x = pb->x;
    b->y = pb->y;
    b->z = pb->z;
    ok = 0;
    if (idx >= 0 && idx < half) {
        ok = 1;
    }
    return ok != 0;
}

/* Segment advance: when the player (set 0) and its partner are both below the next segment's z, both advance to it. */
void fn_1_7EC8(M783PLAYER *p)
{
    s32 next;
    M783WORLD *tmp;
    M783WORLD *w;
    Vec a;
    Vec b;

    if (p->set == 0) {
        next = p->unk4C + 1;
        tmp = (M783WORLD *)lbl_1_bss_38;
        w = tmp;
        if (fn_1_3A7C(w, next, &a, &b)) {
            if (p->pt.pos.z < a.z) {
                if (p->partner->pt.pos.z < b.z) {
                    p->unk4C = next;
                    p->partner->unk4C = next;
                }
            }
        }
    }
}

/* Moves the player to a segment hook point: point reset, home = the point, wrap angle 180, controller reset, motion 0xB00003. */
#pragma cplusplus on
extern "C" void fn_1_8038(M783PLAYER *p, Vec *pos)
{
    M783POINT *v;
    M783AI *ai;

    v = fn_1_5364(&p->pt, pos);
    p->home.x = v->pos.x;
    p->home.y = v->pos.y;
    p->home.z = v->pos.z;
    fn_1_9468(&p->wrap, lbl_1_rodata_2A8);
    ai = (M783AI *)p->ctl;
    ((M783AiV *)ai)->reset();
    fn_1_17B58(&p->ch, 0xB00003, 0);
}
#pragma cplusplus reset

/* Respawn: when neither player of the pair is above bss_D4, put both at the hook points of their segment and refresh the chain. */
void fn_1_7F7C(M783PLAYER *p)
{
    M783WORLD *tmp;
    M783WORLD *w;
    Vec a;
    Vec b;
    M783HOOK *c;
    M783HOOK *c2;

    if (p->pt.pos.y > lbl_1_bss_D4 || p->partner->pt.pos.y > lbl_1_bss_D4) {
        return;
    }
    tmp = (M783WORLD *)lbl_1_bss_38;
    w = tmp;
    fn_1_3A7C(w, p->unk4C, &a, &b);
    fn_1_8038(p, &a);
    fn_1_8038(p->partner, &b);
    c = p->chain;
    if (c != 0) {
        c2 = p->chain;
        fn_1_A134((M783CHAIN *)c2);
    }
}

/* Player step (data_2D8 slot): a flagged player advances its segment and leaves its position as the partner's target;
   otherwise it turns toward its velocity and respawns when it falls below -200. */
void fn_1_7D44(M783PLAYER *p)
{
    f32 ang;
    f32 lim;
    Vec v;
    M783PLAYER *partner;
    Vec *dst;

    if ((u32)(p->flags & 0x407F) != 0) {
        fn_1_7EC8(p);
        partner = p->partner;
        if ((u32)(partner->flags & 0x407F) != 0) {
            dst = (Vec *)&p->partner->motion[3];
            dst->x = p->pt.pos.x;
            dst->y = p->pt.pos.y;
            dst->z = p->pt.pos.z;
        }
        return;
    } else {
        ang = fn_1_5478(&p->pt);
        if (ang >= lbl_1_rodata_2A0) {
            fn_1_94E0(&p->wrap, ang, 0.1);
        }
        v = lbl_1_rodata_334;
        v.x = p->pt.pos.x;
        v.y = p->pt.pos.y - lbl_1_bss_B0;
        v.z = p->pt.pos.z;
        lim = lbl_1_rodata_340;
        if (v.y < lim) {
            fn_1_17C28(&p->ch, 0xB0001B, SecToFramesF(0.1), lbl_1_rodata_2A0, 0x40000001);
        }
        fn_1_7F7C(p);
    }
}


#pragma dont_inline off
/* Heading of the point's velocity in degrees (atan2(x, z)), or -1 when it is not moving. */
f32 fn_1_5478(M783POINT *pt)
{
    f32 x;
    f32 z;
    f64 ax;
    f64 ax2;
    f64 az;
    f64 az2;

    x = pt->vel.x;
    ax = __fabs(x);
    ax2 = ax;
    if (ax2 <= 0.0) {
        z = pt->vel.z;
        az = __fabs(z);
        az2 = az;
        if (az2 <= 0.0) {
            return lbl_1_rodata_218;
        }
    }
    return 180.0 * (atan2(pt->vel.x, pt->vel.z) / 3.141592653589793);
}
#pragma dont_inline on

/* Chain segment (0x5C): length, then two tracked points (ends of the segment). */
typedef struct M783Seg_s {
    /* 0x00 */ f32 len;
    /* 0x04 */ M783POINT pt[2];
} M783SEG;

extern f32 lbl_1_rodata_580;
extern f32 lbl_1_rodata_5A8;
extern f32 lbl_1_rodata_5AC;
extern f32 lbl_1_rodata_5B0;
extern f32 lbl_1_rodata_5B4;
extern f32 lbl_1_rodata_5B8;
extern f32 lbl_1_rodata_5BC;

/* Chain segment ctor: the two end points at a and b, then a random wobble (scaled by the segment length) is added to the
   first point. */
#pragma dont_inline off
/* Written as a function in the original: as an operand it weighs like a call, which keeps the caller's source operand order. */
static inline f32 M783_K200(void) { return 200.0f; }
M783SEG *fn_1_C468(M783SEG *s, Vec *a, Vec *b, f32 len)
{
    extern void fn_1_546C(u8 *obj); /* block-local: the point class is another source file */
    Vec w;

    s->len = len;
    __construct_array(s->pt, fn_1_4DEC, fn_1_4F7C, 0x2C, 2);
    fn_1_5364(&s->pt[0], a);
    fn_1_5364(&s->pt[1], b);
    w.x = fn_1_D62C(fn_1_258A0(lbl_1_rodata_5A8, lbl_1_rodata_5AC) * (s->pt[0].pos.x / M783_K200()));
    w.y = fn_1_D62C(fn_1_258A0(lbl_1_rodata_5B0, lbl_1_rodata_5B4));
    w.z = fn_1_D62C(fn_1_258A0(lbl_1_rodata_5B8, lbl_1_rodata_5BC));
    PSVECAdd(&w, &s->pt[0].pos, &s->pt[0].pos);
    fn_1_546C((u8 *)&s->pt[0]);
    fn_1_546C((u8 *)&s->pt[1]);
    return s;
}
#pragma dont_inline on

/* Rebuilds the segment list of a chain (once): frees the old segment objects, then makes one segment per consecutive pair
   of anchor pointers, each with length / (count - 1). */
#pragma dont_inline off
void fn_1_A814(M783CHAIN *c)
{
    /* block-local: other source files of the original */
    extern M783SEG *fn_1_C468(M783SEG *s, Vec *a, Vec *b, f32 len);
    extern void fn_1_1538(M783INTVEC *v, s32 *pos, s32 n, s32 *val);
    M783SEG *segtmp;
    volatile u32 n; // MATCH HACK
    Vec **it;
    M783SEG *seg;
    M783SEG **di;
    M783SEG *obj;
    Vec **last;
    f32 step;

    if (!c->flag10) {
        it = (Vec **)IVecBegin(&c->ptrs);
        last = (Vec **)IVecEnd(&c->ptrs) - 1;
        n = c->ptrs.count;
        step = c->length / (f32)(n - 1);
        di = (M783SEG **)IVecBegin((M783INTVEC *)&c->unk38);
        while (di != (M783SEG **)IVecEnd((M783INTVEC *)&c->unk38)) {
            obj = *di++;
            if (obj != 0) {
                __destroy_arr(obj->pt, fn_1_4F7C, 0x2C, 2);
                OpDelete(obj);
            }
        }
        c->unk38.count = 0;
        for (; it != last; it++) {

            seg = OpNew(0x5C);
            if (seg != 0) {
                seg = fn_1_C468(seg, it[0], it[1], step);
            }
            segtmp = seg;
            M783_IVecPush((M783INTVEC *)&c->unk38, (s32 *)&segtmp);
        }
        c->flag10 = 1;
    }
}
#pragma dont_inline on

extern f32 lbl_1_rodata_208;
extern f32 lbl_1_rodata_240;
extern f32 lbl_1_rodata_244;
extern f32 lbl_1_rodata_248;
extern f32 lbl_1_rodata_24C;
extern f32 lbl_1_rodata_250;
extern f32 lbl_1_rodata_254;
extern f32 lbl_1_rodata_258;

/* Collision face normal: the face table of the hit object is at obj+0x104 (+8 = faces of 0x30 bytes, normal at +0x24). */
#define M783_POLY_NORMAL(poly) ((Vec *)(*(u8 **)(*(u8 **)((u8 *)(poly).obj + 0x104) + 8) + (poly).triNo * 0x30 + 0x24))

/* Ground collision of one tracked point (verlet style): d is the previous position extended (or a point just above when
   there is no motion); probes the collision map for the walls/floor bits that apply to the point's position and pushes it
   out; finally clamps x to +-510. unk10 collects the polygon codes that were hit. */
#pragma dont_inline off
static inline f32 M783_VecSqMag(Vec *v) { return PSVECSquareMag(v); }
static inline f32 M783_VecDot(Vec *a, Vec *b) { return PSVECDotProduct(a, b); }
/* Signed distance of a point to a plane. */
static inline f32 M783PlaneDist(M783PLANE *pl, Vec *pt) { return pl->d + M783_VecDot(&pl->n, pt); }
static inline void M783_VecAdd(Vec *a, Vec *b, Vec *out) { PSVECAdd(a, b, out); }
/* Moves a point onto a plane along its normal. */
static inline void M783PlaneSnap(M783PLANE *pl, Vec *pt)
{
    Vec tmp;
    f32 off;

    off = M783PlaneDist(pl, pt);
    PSVECScale(&pl->n, &tmp, -off);
    PSVECAdd(pt, &tmp, pt);
}
static inline u32 M783PointProbe(Vec *pos, Vec *d, u32 mask)
{
    extern void fn_1_2487C(M783PLANE *pl, Vec *n, Vec *pt);
    MGACTOR_COLMAP_POLY poly;
    Vec nrm;
    M783PLANE plane;
    u32 hit;
    Vec *hp;

    hit = 0;
    if (MgActorColMapPolyGet(d, pos, mask, &poly)) {
        nrm = *M783_POLY_NORMAL(poly);
        hit = poly.code;
        hp = (Vec *)&poly;
        fn_1_2487C(&plane, &nrm, hp);
        M783PlaneSnap(&plane, pos);
        PSVECScale(&nrm, &nrm, lbl_1_rodata_254);
        PSVECAdd(&nrm, pos, pos);
        M783_VecAdd(hp, &nrm, d);
    }
    return hit;
}

void fn_1_5908(M783POINT *p)
{
    Vec d;
    Vec *pos;
    f64 sq2;
    u32 flags;
    u32 m;
    f32 lim;
    f32 cx;
    f32 x;

    if (p->active == 0) {
        p->unk10 = 0;
        return;
    }
    pos = &p->pos;
    PSVECSubtract(&p->prev, pos, &d);
    sq2 = M783_VecSqMag(&d);
    if (sq2 <= 0.0) {
        M783_VecSetD(&d, p->prev.x, p->prev.y + lbl_1_bss_98, p->prev.z);
    } else {
        PSVECScale(&d, &d, lbl_1_rodata_240);
        PSVECAdd(pos, &d, &d);
    }
    flags = 0;
    if (pos->z < lbl_1_rodata_244 && pos->y < lbl_1_rodata_248 && pos->y > lbl_1_rodata_24C) {
        flags |= pos->x < lbl_1_rodata_208 ? 1 : 2;
    }
    if (pos->z > lbl_1_rodata_250) {
        flags |= 4;
    }
    if (flags == 0) {
        flags |= 8;
    }
    p->unk10 = 0;
    m = flags & 3;
    if (m != 0) {
        p->unk10 |= M783PointProbe(pos, &d, m);
    }
    if ((flags & 4) != 0) {
        p->unk10 |= M783PointProbe(pos, &d, 4);
    }
    if ((flags & 8) != 0) {
        p->unk10 |= M783PointProbe(pos, &d, 8);
    }
    lim = lbl_1_rodata_258;
    if (pos->x <= -lim || pos->x >= lim) {
        x = pos->x;
        if (x < -lim) {
            cx = -lim;
        } else if (x > lim) {
            cx = lim;
        } else {
            cx = x;
        }
        pos->x = cx;
    }
}
#pragma dont_inline on

/* Point step (slot of data_204): ground collision, then velocity = pos - prev with damping (0.8 while hit flags are
   set, else 0.99; y always 0.99), then prev = pos. */
void fn_1_5820(M783POINT *p)
{
    Vec *pp;
    f32 fr32;
    f64 fr;

    fn_1_5908(p);
    pp = &p->pos;
    PSVECSubtract(pp, &p->prev, &p->vel);
    if ((u32)(p->unk10 & 0x407F) != 0) {
        fr = 0.8;
    } else {
        fr = 0.99;
    }
    fr32 = fr;
    p->vel.x = p->vel.x * fr32;
    p->vel.y *= 0.99;
    p->vel.z = p->vel.z * fr32;
    p->prev.x = pp->x;
    p->prev.y = pp->y;
    p->prev.z = pp->z;
}

extern f32 lbl_1_rodata_2D8;
extern f32 lbl_1_rodata_2DC;
extern Vec lbl_1_rodata_2CC;
extern u32 lbl_1_data_2C0[3];

#pragma dont_inline off
/* COM state: walk to the waiting spot (x = +-limit by side, z = bss_E4). The limit is bss_E0 while the player is nearer
   than bss_E4 + 300, else 200. Steers with a stick of at most 0.45 while farther than 10 away; once there, switches to
   state data_2C0. */
#pragma cplusplus on
extern "C" void fn_1_707C(M783PLAYER *p)
{
    Vec t;
    Vec d;
    M783PTMF st;
    Vec v;
    f32 lim;
    f32 vm2;
    f32 a;
    f32 sx;
    f32 sc;
    f32 m2;
    f64 ix;
    f64 iz;
    f32 sc2;
    f32 mag;
    f32 m1;
    f32 vm;
    Vec *pv2;
    Vec *pe;
    Vec *pb;
    bool left;
    Vec *pv;
    Vec *pa;
    Vec *pc;
    Vec *pd;

    if (p->pt.pos.z < lbl_1_bss_E4 + lbl_1_rodata_2D8) {
        a = lbl_1_bss_E0;
    } else {
        a = lbl_1_rodata_2DC;
    }
    lim = a;
    t = lbl_1_rodata_2CC;
    left = (u8)(p->set == 0);
    if (left) {
        sx = -lim;
    } else {
        sx = lim;
    }
    t.x = sx;
    t.y = p->pt.pos.y;
    t.z = lbl_1_bss_E4;
    PSVECSubtract(&t, &p->pt.pos, &d);
    mag = PSVECMag(&d);
    m1 = mag;
    m2 = m1;
    if (m2 > 10.0) {
        PSVECNormalize(&d, &d);
        pv = &d;
        pv2 = pv;
        PSVECScale(pv2, pv2, lbl_1_rodata_2BC);
        iz = d.z;
        ix = d.x;
        v.x = ix;
        v.y = lbl_1_rodata_2A0;
        v.z = iz;
        vm = PSVECMag(&v);
        vm2 = vm;
        if (vm2 > lbl_1_rodata_2C4) {
            sc = lbl_1_rodata_2C4 / vm2;
        } else {
            sc = lbl_1_rodata_2C4;
        }
        sc2 = sc;
        PSVECScale(&v, &v, sc2);
        pa = &v;
        pb = pa;
        (void)pb; // MATCH HACK
        pc = &v;
        pd = pc;
        pe = pd;
        PSVECScale(pe, pe, lbl_1_bss_C4);
        p->motion[0] = v.x;
        p->motion[2] = v.z;
    } else {
        st = *(M783PTMF *)lbl_1_data_2C0;
        p->state = st;
    }
}
#pragma cplusplus reset
#pragma dont_inline on

extern f32 lbl_1_rodata_2E8;
extern u32 lbl_1_data_2CC[3];

/* COM state: stand still (stick to (0, 0.01) scaled), and once the heading is within 1 degree of the wanted one, mark the
   player as set (flag46), post event 7, play idle motion 0xB00000 and switch to state data_2CC. */
void fn_1_7374(M783PLAYER *p)
{
    M783PTMF st;
    Vec v;
    f32 vm2;
    f32 sc;
    f32 d;
    f32 sc2;
    f32 vm;
    f64 ad;
    f64 ad2;
    Vec *pe;
    Vec *pb;
    Vec *pa;
    Vec *pc;
    Vec *pd;

    v.x = lbl_1_rodata_2A0;
    v.y = lbl_1_rodata_2A0;
    v.z = lbl_1_rodata_2E8;
    vm = PSVECMag(&v);
    vm2 = vm;
    if (vm2 > lbl_1_rodata_2C4) {
        sc = lbl_1_rodata_2C4 / vm2;
    } else {
        sc = lbl_1_rodata_2C4;
    }
    sc2 = sc;
    PSVECScale(&v, &v, sc2);
    pa = &v;
    pb = pa;
    (void)pb; // MATCH HACK
    pc = &v;
    pd = pc;
    pe = pd;
    PSVECScale(pe, pe, lbl_1_bss_C4);
    p->motion[0] = v.x;
    p->motion[2] = v.z;
    if ((u32)(p->flags & 0x407F) != 0) {
        d = fn_1_94A4(&p->wrap, lbl_1_rodata_2A0);
        ad = __fabs(d);
        ad2 = ad;
        if (ad2 < 1.0) {
            p->flag46 = 1;
            fn_1_19B7C(1, 7, lbl_1_rodata_2A0);
            fn_1_17C28(&p->ch, 0xB00000, SecToFramesF(0.1), lbl_1_rodata_2A0, 0x40000001);
            st = *(M783PTMF *)lbl_1_data_2CC;
            p->state = st;
        }
    }
}
#pragma dont_inline on

extern f32 lbl_1_rodata_4DC;
extern f32 lbl_1_rodata_4F0;
extern f32 lbl_1_rodata_570;

#pragma dont_inline off
/* Chain segment relaxation: the end points sag (y -= 2 * bss_114, and the lower one by a little more), then the
   segment is pulled back to its length (each end by half the error). Returns whether the lowest end is below y = -2000. */
#pragma cplusplus on
extern "C" bool fn_1_C584(M783SEG *s)
{
    Vec d;
    M783POINT *lo;
    M783POINT *lo2;
    f32 len;
    f32 sqf;
    f32 sq2;
    f32 ya;
    f32 yb;
    f32 k;
    f32 sq;
    f32 l2;
    f32 dbg;
    f32 ym;
    f32 ym2;

    if (s->pt[0].pos.z > s->pt[1].pos.z) {
        lo = &s->pt[0];
    } else {
        lo = &s->pt[1];
    }
    lo2 = lo;
    lo2->pos.z = lo2->pos.z + fn_1_9BA8(0.1);
    s->pt[0].pos.y = s->pt[0].pos.y - lbl_1_rodata_5B8 * lbl_1_bss_114;
    s->pt[1].pos.y = s->pt[1].pos.y - lbl_1_rodata_5B8 * lbl_1_bss_114;
    len = s->len;
    (void)len; // MATCH HACK
    (void)dbg; // MATCH HACK
    (void)dbg; // MATCH HACK
    PSVECSubtract(&s->pt[1].pos, &s->pt[0].pos, &d);
    sq = PSVECSquareMag(&d);
    sq2 = sq;
    if (!(sq2 <= lbl_1_rodata_4F0)) {
        l2 = len * len;
        if (sq2 != l2) {
            sqf = sq2;
            sq2 = sqrt(sqf);
            k = (sq2 - len) / sq2 / 2.0f;
            PSVECScale(&d, &d, k);
            PSVECAdd(&s->pt[0].pos, &d, &s->pt[0].pos);
            PSVECSubtract(&s->pt[1].pos, &d, &s->pt[1].pos);
        }
    }
    yb = s->pt[1].pos.y;
    ya = s->pt[0].pos.y;
    ym = ya < yb ? ya : yb;
    ym2 = ym;
    return ym2 < lbl_1_rodata_570;
}
#pragma cplusplus reset
#pragma dont_inline on

extern f32 lbl_1_rodata_4F4;
void fn_1_A9C8(M783CHAIN *c);

/* Chain update. Once the segments exist (flag10): drop every segment that has fallen out of the world (C584), freeing it.
   Before that: remember the middle anchor (unk2C) once both ends are below y = 0, let the points sink, and relax them (A9C8). */
#pragma dont_inline off
/* vector<T *> erase (one-line wrapper of the real call). */
static inline void **M783PVecErase(M783VEC *v, void **it) { return fn_1_CD14(v, it); }

#pragma cplusplus on
extern "C" {
void fn_1_A5FC(M783CHAIN *c)
{
    /* block-local: other source files of the original */
    extern bool fn_1_C584(M783SEG *s);
    extern void **fn_1_CD14(M783VEC *v, void **it);
    extern void fn_1_A9C8(M783CHAIN *c);
    s32 half;
    void **res;
    M783SEG *gone;
    M783SEG **it;
    u32 i;
    M783SEG *seg;
    Vec *first;
    Vec *last;

    if (c->flag10) {
        it = (M783SEG **)IVecBegin((M783INTVEC *)&c->unk38);
        while (it != (M783SEG **)IVecEnd((M783INTVEC *)&c->unk38)) {
            if (fn_1_C584(*it)) {
                seg = *it;
                if (seg != 0) {
                    __destroy_arr(seg->pt, fn_1_4F7C, 0x2C, 2);
                    OpDelete(seg);
                }
                gone = seg;
                res = M783PVecErase(&c->unk38, (void **)it);
                it = (M783SEG **)res - 1;
            }
            it++;
        }
    } else {
        if ((Vec *)c->unk2C == 0) {
            first = (Vec *)*M783PVecFront(&c->ptrs);
            last = (Vec *)*M783PVecBack(&c->ptrs);
            if (first->y < lbl_1_rodata_4F0 && last->y < lbl_1_rodata_4F0) {
                half = (M783PVecSize(&c->ptrs) >> 1) - 1;
                c->unk2C = (s32)*M783PVecAtVec(&c->ptrs, half);
            }
        }
        for (i = 0; i < M783PointSize(&c->points); i++) {
            M783PointAt(&c->points, i)->pos.y -= lbl_1_rodata_4F4 * lbl_1_bss_114;
        }
        fn_1_A9C8(c);
    }
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Pulls two chain points back together when they are farther apart than maxd (each moves by half the error). */
#pragma dont_inline off
static inline f32 M783_Sq(f32 x) { return x * x; }
static inline void M783_VecAssign(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

static inline void ChainPull(Vec *a, Vec *b, f32 maxd)
{
    Vec d;
    f32 k;
    f32 sq;

    PSVECSubtract(b, a, &d);
    sq = M783_VecSqMag(&d);
    if (sq < M783_Sq(maxd)) {
        return;
    }
    (void)maxd; // MATCH HACK
    sq = sqrt(sq);
    k = (sq - maxd) / sq / 2.0f;
    PSVECScale(&d, &d, k);
    PSVECAdd(a, &d, a);
    PSVECSubtract(b, &d, b);
}

#pragma cplusplus on
extern "C" {
/* Distance between neighbouring chain points (written through the pointer: step stays in memory). */
static inline void M783ChainStep(M783CHAIN *c, s32 n, f32 *out) { *out = c->length / (n - 1); }

/* reverse_iterator<Vec **> */
struct M783RIT {
    Vec **cur;
    M783RIT() {}
    explicit M783RIT(Vec **p) : cur(p) {}
    Vec **base() const { return cur; }
    Vec *&operator[](s32 n) const { return cur[-n - 1]; }
    M783RIT operator-(s32 n) const { return M783RIT(cur + n); }
    M783RIT &operator++() { --cur; return *this; }
};
inline bool operator!=(const M783RIT &a, const M783RIT &b) { return a.base() != b.base(); }
static inline M783RIT M783PVecRBegin(M783INTVEC *v) { return M783RIT((Vec **)M783PVecEnd(v)); }
static inline M783RIT M783PVecREnd(M783INTVEC *v) { return M783RIT((Vec **)M783PVecBegin(v)); }

/* Chain relaxation: the anchors are pulled to at most 3/... of the length apart while no middle anchor is set, then three
   passes over the points (forward, then backward) pull each neighbouring pair to the step length, restoring the two end
   points after each sweep. The point marked by unk2C is not moved by the sweep that starts at it. */
void fn_1_A9C8(M783CHAIN *c)
{
    Vec first;
    Vec last;
    f32 maxd;
    s32 n;
    f32 step;
    Vec **end;
    M783RIT rit;
    M783RIT rend;
    Vec **it;
    s32 pass;

    if ((u32)c->unk2C == 0) {
        maxd = lbl_1_rodata_4C0 * c->length;
        ChainPull((Vec *)c->unk30, (Vec *)c->unk34, maxd);
    }
    first = *(Vec *)*M783PVecFront(&c->ptrs);
    last = *(Vec *)*M783PVecBack(&c->ptrs);
    n = M783PVecSize(&c->ptrs);
    M783ChainStep(c, n, &step);
    for (pass = 0; pass < 3; pass++) {
        it = (Vec **)M783PVecBegin(&c->ptrs);
        end = (Vec **)M783PVecEnd(&c->ptrs) - 1;
        for (; it != end; it++) {
            if ((u32)c->unk2C != (u32)*it) {
                ChainPull(it[0], it[1], step);
            }
        }
        M783_VecAssign((Vec *)*M783PVecFront(&c->ptrs), &first);
        M783_VecAssign((Vec *)*M783PVecBack(&c->ptrs), &last);
        rit = M783PVecRBegin(&c->ptrs);
        rend = M783PVecREnd(&c->ptrs) - 1;
        for (; rit != rend; ++rit) {
            if ((u32)c->unk2C != (u32)rit[1]) {
                ChainPull(rit[0], rit[1], step);
            }
        }
        M783_VecAssign((Vec *)*M783PVecFront(&c->ptrs), &first);
        M783_VecAssign((Vec *)*M783PVecBack(&c->ptrs), &last);
    }
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Object with the vtable pointer at +0. */
typedef struct M783V0_s {
    void **vtbl;
} M783V0;

/* Player dtor (vtable data_334): destroys the controller, focus node, tie model, chain, tracked point, base object and
   char model, in that order. */
#pragma cplusplus on
extern "C" void *fn_1_67C4(M783PLAYER *p, s16 del)
{
    if (p != 0) {
        p->vtbl2 = lbl_1_data_334;
        p->base.vtbl = (void **)(lbl_1_data_334 + 8);
        if (&p->ctl != 0) {
            delete (M783CtrlV *)p->ctl;
        }
        fn_1_170B4(&p->focus, -1);
        if (&p->tie != 0) {
            delete (M783VT4V *)p->tie;
        }
        if (&p->chain != 0) {
            delete (M783VT4V *)p->chain;
        }
        fn_1_4F7C(&p->pt, -1);
        fn_1_1E0F4(&p->base, 0);
        fn_1_24940(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma cplusplus reset
/* ===== end r1p7 ===== */
/* ===== Job r1p8 ===== */

#define thisP ((M783INTVEC *)obj)
#define thisP ((M783INTVEC *)obj)
/* int vector buffer owners. */
#define M783_IVEC_DTOR3(name)                       \
    void *name(void *obj, s16 del)                  \
    {                                               \
        if (thisP != 0) {                            \
            if (thisP != 0) {                        \
                if (thisP != 0) {                    \
                    s32 *const *p = &thisP->data;    \
                                                    \
                    if (*p != 0) {                  \
                        s32 **q = &thisP->data;      \
                        s32 *d = *q;                \
                                                    \
                        OpDelete(d);                \
                    }                               \
                }                                   \
            }                                       \
            if (del > 0) {                          \
                OpDelete(thisP);                     \
            }                                       \
        }                                           \
        return thisP;                                \
    }

#define M783_IVEC_DTOR2(name)                       \
    void *name(void *obj, s16 del)                  \
    {                                               \
        if (thisP != 0) {                            \
            if (thisP != 0) {                        \
                s32 *const *p = &thisP->data;        \
                                                    \
                if (*p != 0) {                      \
                    s32 **q = &thisP->data;          \
                    s32 *d = *q;                    \
                                                    \
                    OpDelete(d);                    \
                }                                   \
            }                                       \
            if (del > 0) {                          \
                OpDelete(thisP);                     \
            }                                       \
        }                                           \
        return thisP;                                \
    }

M783_IVEC_DTOR3(fn_1_8684)
M783_IVEC_DTOR2(fn_1_8718)
M783_IVEC_DTOR3(fn_1_9BDC)
M783_IVEC_DTOR2(fn_1_9C70)
void *fn_1_CA1C(void *obj, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void *fn_1_CAB0(void *obj, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void *fn_1_CB3C(void *obj, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
void *fn_1_CBD0(void *obj, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP
#undef thisP

/* Object with a virtual destructor in slot 2 (vtable pointer at +0 or +4). */
typedef struct M783VT0_s {
    /* 0x0 */ struct M783VT0Vtbl_s {
        void *rtti[2];
        struct M783VT0_s *(*dtor)(struct M783VT0_s *, s16);
    } *vtbl;
} M783VT0;

typedef struct M783VT4_s {
    /* 0x0 */ s32 pad;
    /* 0x4 */ struct M783VT4Vtbl_s {
        void *rtti[2];
        struct M783VT4_s *(*dtor)(struct M783VT4_s *, s16);
    } *vtbl;
} M783VT4;


typedef struct M783HolderA_s {
    /* 0x0 */ M783VT0 *obj;
} M783HOLDERA;

typedef struct M783Holder4_s {
    /* 0x0 */ M783VT4 *obj;
} M783HOLDER4;

typedef struct M701CtrlHolder_s {
    struct M701Ctrl_s *ctrl;
} M783CTRLHOLDER;


#pragma dont_inline off
#pragma auto_inline off
#pragma cplusplus on
extern "C" M783CTRLHOLDER * fn_1_91FC(M783CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M783CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma auto_inline reset
#pragma dont_inline on

#pragma cplusplus on
extern "C" M783HOLDER4 *fn_1_9278(M783HOLDER4 *self, s16 del)
{
    if (self != 0) {
        delete (M783VT4V *)self->obj;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma cplusplus on
extern "C" M783HOLDER4 *fn_1_92F4(M783HOLDER4 *self, s16 del)
{
    if (self != 0) {
        delete (M783VT4V *)self->obj;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

/* Listener dtor: restores the vtables, destroys the object at +4 and the functor. */
void *fn_1_8CA0(void *obj, s16 del)
{
#define thisP ((M783LISTENER *)obj)
    if (thisP != 0) {
        thisP->fn.vtbl = lbl_1_data_354;
        thisP->base.vtbl = (void **)(lbl_1_data_354 + 0x10);
        fn_1_1E0F4(&thisP->base, 0);
        fn_1_19778(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* vector<M783POINT> dtor: clear, free the buffer, free self. */
M783POINTVEC *fn_1_D4C0(M783POINTVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_D54C(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M783POINTVEC *fn_1_CC5C(M783POINTVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_D4C0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M783POINTVEC *fn_1_CCBC(M783POINTVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_D4C0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


/* ===== Job r1p8 part 2: small functions ===== */
#pragma dont_inline on

/* Character number of the slot of a character. */
s32 fn_1_24A08(M783CHR *chr)
{
    return GwPlayerConf[chr->slot].charNo;
}

/* Model position of a model record into v. */
Vec *fn_1_222FC(M783MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

/* Third constant set: 5 min, 30 s, and the same two float tunables. */
void fn_1_D5B8(void)
{
    lbl_1_bss_108 = MinToFrames(5);
    lbl_1_bss_10C = SecToFrames(30);
    lbl_1_bss_110 = 40.0f;
    lbl_1_bss_114 = 0.27240694f;
}

/* Player state slot (data_26C): posts "busy +1" (event 1, 6), then switches to the state ptmf data_30C. */
void fn_1_87A4(M783PLAYER *p)
{
    fn_1_19B7C(1, 6, 0.0f);
    M783_SET_CB(p->state, *(M783PTMF *)lbl_1_data_30C);
}

/* ===== Job r1p8 part 3: positional voice pan ===== */
#pragma dont_inline off

/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_F3B8(u16 mask)
{
    s32 i;
    HU3D_CAMERA *c;

    c = Hu3DCamera;
    for (i = 0; i < 16; i++, c++) {
        if (mask & (1u << i)) {
            return c;
        }
    }
    return Hu3DCamera;
}

/* First sound view whose bit is set in mask. */
M783SNDVIEW *fn_1_F41C(u16 mask)
{
    s32 i;
    M783SNDVIEW *v;

    v = (M783SNDVIEW *)lbl_1_data_5C0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return (M783SNDVIEW *)lbl_1_data_5C0;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
static f32 M783_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M783SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_F6C8(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* Sets the voice pan of a character for a position seen by the cameras in mask. */

/* Sound range table (data_680): value range lo..hi over the distance range near..far. */
typedef struct M783Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M783RANGE;


/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_F480(Vec *pos, Vec *out, HU3D_CAMERA *cam, M783SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_F5D4(f32 dist)
{
    M783RANGE *r = (M783RANGE *)lbl_1_data_680;
    f32 t;
    s32 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = 1.0 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s32)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

void fn_1_F7E0(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_680). */
void fn_1_F808(s32 lo, s32 hi, f32 far, f32 near)
{
    M783RANGE *r = (M783RANGE *)lbl_1_data_680;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_FCC0(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F3B8(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_F5D4(PSVECMag(&d));
}

s16 fn_1_FE44(u16 mask, Vec *pos)
{
    M783SNDVIEW *view = fn_1_F41C(mask);
    Vec out;

    M783_Proj(pos, &out, fn_1_F3B8(mask), view);
    return fn_1_F6C8(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_100DC(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M783SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_F41C(mask);
    dist = M783_Proj(pos, &out, fn_1_F3B8(mask), view);
    *vol = (s16)fn_1_F5D4(dist);
    *pan = fn_1_F6C8(&out.x, (s32 *)view);
}

void fn_1_104BC(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_FE44(mask, pos));
}

void fn_1_1077C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_FE44(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_10A44 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_5C0[16];
extern "C" SoundVolumeCurve lbl_1_data_680;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_5C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_5C0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_680;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayVolPan(s32 id, s16 volume, s32 pan);
extern "C" void fn_1_10A44(u16 mask, s32 id, const Vec *source)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayVolPan(id, volume, pan);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_10E3C {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_5C0[16];
extern "C" SoundVolumeCurve lbl_1_data_680;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_5C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_5C0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_680;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayDelayVolPan(s32 id, s16 volume, s32 pan, u16 delay);
extern "C" void fn_1_10E3C(u16 mask, s32 id, const Vec *source, u16 delay)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayDelayVolPan(id, volume, pan, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s16 fn_1_1123C(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_FE44(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_1150C(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_FE44(mask, pos));
}

s32 fn_1_117CC(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F3B8(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_F5D4(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_1196C(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F3B8(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_F5D4(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}
#pragma dont_inline on

/* ===== Job r1p8 part 4 ===== */
#pragma dont_inline on

/* Finds the hook model object name of the player's character and stores its position into the home vector. */
void fn_1_7CE8(M783PLAYER *p)
{
    char *hook;

    hook = CharModelItemHookGet((s16)fn_1_24A08((M783CHR *)p), 0x10, 4);
    fn_1_22FF8(&p->ch.model, hook, &p->home);
}

extern Vec lbl_1_rodata_324;
extern f32 lbl_1_rodata_330;

/* Player state slot (data_2D8), run every frame: places the model at the tracked point (lowered by the
   sphere radius), scales it by the height above the ground, pans the voice, refreshes the hook position
   on alternate frames and the camera framing sphere while the point is above the ground. */
void fn_1_7AD0(M783PLAYER *p)
{
    Vec v;
    f32 s;
    f32 t;
    f64 x;
    f64 z;

    p->flags = fn_1_5588((s32 *)&p->pt);
    fn_1_7D44(p);
    v = lbl_1_rodata_324;
    v.x = p->pt.pos.x;
    v.y = p->pt.pos.y - lbl_1_bss_B0;
    v.z = p->pt.pos.z;
    fn_1_222B4(&p->ch.model, &v);
    fn_1_223D4(&p->ch.model, fn_1_95F0((f32 *)&p->wrap));
    t = (v.y - lbl_1_bss_D4) / -lbl_1_bss_D4;
    if (t < lbl_1_rodata_2A0) {
        s = lbl_1_rodata_2A0;
    } else if (t > lbl_1_rodata_2C4) {
        s = lbl_1_rodata_2C4;
    } else {
        s = t;
    }
    fn_1_224A8(&p->ch.model, lbl_1_rodata_330 * s);
    fn_1_1150C(p->unk44 & 0xFFFF, fn_1_24A08((M783CHR *)p), &p->pt.pos);
    if ((p->set == 0 && lbl_1_bss_104 == 0) || (p->set != 0 && lbl_1_bss_104 != 0)) {
        fn_1_7CE8(p);
    }
    if (p->pt.pos.y >= lbl_1_bss_B0) {
        z = p->pt.pos.z;
        x = p->pt.pos.x;
        p->focus.pos.x = x;
        p->focus.pos.y = (f64)lbl_1_bss_B0;
        p->focus.pos.z = z;
    }
}

/* Player state slot (data_278): while no pair is decided plays motion 0xAA0031, afterwards motion 0xB00006
   for flagged players; then switches to the state ptmf data_318. */
void fn_1_881C(M783PLAYER *p)
{
    if (lbl_1_bss_100 < 0) {
        fn_1_17C28(&p->ch, 0xAA0031, SecToFramesF(0.1), lbl_1_rodata_2A0, 0);
    } else if (p->flag46 != 0) {
        fn_1_17C28(&p->ch, 0xB00006, SecToFramesF(0.1), lbl_1_rodata_2A0, 0);
    }
    M783_SET_CB(p->state, *(M783PTMF *)lbl_1_data_318);
}

/* ===== Job r1p8 part 5: round event listener ===== */
#pragma dont_inline off

/* Players vector begin()/end(). */
static void **M783Players_EndRaw(void)
{
    void ***pd = (void ***)&lbl_1_bss_F4[2];

    return *pd + lbl_1_bss_F4[1];
}

static void **M783Players_End(void)
{
    void **r = M783Players_EndRaw();

    return r;
}

static void **M783Players_BeginRaw(void)
{
    void ***pd = (void ***)&lbl_1_bss_F4[2];

    return *pd;
}

static void **M783Players_Begin(void)
{
    void **r = M783Players_BeginRaw();

    return r;
}

/* Round event listener (data_354 slot): forwards the event type to every player's state function:
 * 1 -> data_254, 2 -> data_260, 4 -> data_26C while no pair is decided, 5 -> data_278. */
#pragma cplusplus on
extern "C" void fn_1_8D20(void *self, M783MSG *volatile ev)
{
    /* stack objects, highest slot first, then registers */
    M783PTMF a1;
    M783PTMF a2;
    M783PTMF a4;
    M783PTMF a5;
    M783PTMF b1;
    M783PTMF d1;
    M783PTMF fn1;
    M783PTMF ret1;
    M783PTMF b2;
    M783PTMF d2;
    M783PTMF fn2;
    M783PTMF ret2;
    M783PTMF b4;
    M783PTMF d4;
    M783PTMF fn4;
    M783PTMF ret4;
    M783PTMF b5;
    M783PTMF d5;
    M783PTMF fn5;
    M783PTMF ret5;
    M783PTMF c1;
    M783PTMF c2;
    M783PTMF c4;
    M783PTMF c5;
    void *volatile obj5; // MATCH HACK
    M783PTMF *volatile pc1;
    void **volatile e0_1;
    void **volatile e1_1;
    void **volatile b0_1;
    void **volatile b1_1;
    M783PTMF *volatile pc2;
    void **volatile e0_2;
    void **volatile e1_2;
    void **volatile b0_2;
    void **volatile b1_2;
    M783PTMF *volatile pc4;
    void **volatile e0_4;
    void **volatile e1_4;
    void **volatile b0_4;
    void **volatile b1_4;
    M783PTMF *volatile pc5;
    void **volatile e0_5;
    void **volatile e1_5;
    void **volatile b0_5;
    void **volatile b1_5;
    void **it1;
    void **it2;
    void **it4;
    void **it5;
    M783PTMF *p2_1;
    M783PTMF *p2_2;
    M783PTMF *p2_4;
    M783PTMF *p2_5;
    void **end1;
    void **end2;
    void **end4;
    void **end5;
    void *obj1;
    void *obj2;
    void *obj4;

    switch (ev->type) {
    case 1:
        a1 = *(M783PTMF *)lbl_1_data_254;
        b1 = a1;
        c1 = b1;
        d1 = c1;
        pc1 = &d1;
        p2_1 = &d1;
        fn1 = *p2_1;
        e0_1 = (void **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1];
        e1_1 = e0_1;
        end1 = e1_1;
        b0_1 = (void **)lbl_1_bss_F4[2];
        b1_1 = b0_1;
        it1 = b1_1;
        for (; it1 != end1; it1++) {
            obj1 = *it1;
            (((M783PtmfObj *)obj1)->*(*(M783PTMFN0 *)&fn1))();
        }
        ret1 = fn1;
        break;
    case 2:
        a2 = *(M783PTMF *)lbl_1_data_260;
        b2 = a2;
        c2 = b2;
        d2 = c2;
        pc2 = &d2;
        p2_2 = &d2;
        fn2 = *p2_2;
        e0_2 = (void **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1];
        e1_2 = e0_2;
        end2 = e1_2;
        b0_2 = (void **)lbl_1_bss_F4[2];
        b1_2 = b0_2;
        it2 = b1_2;
        for (; it2 != end2; it2++) {
            obj2 = *it2;
            (((M783PtmfObj *)obj2)->*(*(M783PTMFN0 *)&fn2))();
        }
        ret2 = fn2;
        break;
    case 4:
        if (lbl_1_bss_100 < 0) {
            a4 = *(M783PTMF *)lbl_1_data_26C;
            b4 = a4;
            c4 = b4;
            d4 = c4;
            pc4 = &d4;
            p2_4 = &d4;
            fn4 = *p2_4;
            e0_4 = (void **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1];
            e1_4 = e0_4;
            end4 = e1_4;
            b0_4 = (void **)lbl_1_bss_F4[2];
            b1_4 = b0_4;
            it4 = b1_4;
            for (; it4 != end4; it4++) {
                obj4 = *it4;
                (((M783PtmfObj *)obj4)->*(*(M783PTMFN0 *)&fn4))();
            }
            ret4 = fn4;
        }
        break;
    case 5:
        a5 = *(M783PTMF *)lbl_1_data_278;
        b5 = a5;
        c5 = b5;
        d5 = c5;
        pc5 = &d5;
        p2_5 = &d5;
        fn5 = *p2_5;
        e0_5 = (void **)lbl_1_bss_F4[2] + lbl_1_bss_F4[1];
        e1_5 = e0_5;
        end5 = e1_5;
        b0_5 = (void **)lbl_1_bss_F4[2];
        b1_5 = b0_5;
        it5 = b1_5;
        for (; it5 != end5; it5++) {
            obj5 = *it5;
            (((M783PtmfObj *)obj5)->*(*(M783PTMFN0 *)&fn5))();
        }
        ret5 = fn5;
        break;
    }
}
#pragma cplusplus reset
#pragma dont_inline on

/* ===== Job r1p8 part 6: ground shadow draw hook ===== */
#pragma dont_inline on

/* Shadow hook model: hook (model id, vtbl data_324) plus the position it follows. */
typedef struct M783Shadow_s {
    /* 0x0 */ M783HOOK hook;
    /* 0x8 */ Vec *pos;
} M783SHADOW;

extern GXColor lbl_1_rodata_344;
extern GXVtxDescList lbl_1_rodata_348[];
extern GXVtxAttrFmtList lbl_1_rodata_360[];
extern f32 lbl_1_rodata_3A0[];
extern u8 lbl_1_rodata_3E0[];
extern u8 lbl_1_rodata_400[];

/* Draw slot (vtbl[3] of data_324): a flat dark quad on the ground under the position, scaled from 100 down to 55
   and faded out as the height goes from -10 up to 1000. Nothing is drawn below -10. */
extern f64 lbl_1_rodata_438; /* 100.0 */
extern f64 lbl_1_rodata_440; /* 55.0 */

void fn_1_8910(M783SHADOW *thisP, Mtx cam)
{
    Mtx m;
    GXColor c;
    f32 sf;
    f64 s;
    f32 tf;
    f64 cl;
    f64 t;

    if (!(thisP->pos->y < -10.0)) {
        t = (1000.0 - thisP->pos->y) / 1000.0;
        if (t < 0.0) {
            cl = 0.0;
        } else if (t > 1.0) {
            cl = 1.0;
        } else {
            cl = t;
        }
        tf = cl;
        s = (1.0 - tf) * lbl_1_rodata_438 + tf * lbl_1_rodata_440;
        sf = s;
        PSMTXScale(m, sf, 1.0f, sf);
        PSMTXTransApply(m, m, thisP->pos->x, -15.2f, thisP->pos->z);
        PSMTXConcat(cam, m, m);
        GXLoadPosMtxImm(m, 0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTexGens(0);
        c = lbl_1_rodata_344;
        c.a = (u8)(255.0f * tf);
        GXSetTevColor(GX_TEVREG0, c);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetCullMode(GX_CULL_NONE);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetZMode(GX_TRUE, GX_GREATER, GX_FALSE);
        GXSetZCompLoc(GX_TRUE);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXClearVtxDesc();
        GXSetVtxDescv(lbl_1_rodata_348);
        GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_360);
        GXSetArray(GX_VA_POS, lbl_1_rodata_3A0, 3);
        GXSetArray(GX_VA_CLR0, lbl_1_rodata_3E0, 2);
        GXCallDisplayList(lbl_1_rodata_400, 0x20);
    }
}

/* ===== Job r1p8 part 7: static initializer of the tuning globals ===== */

/* Static constructor: round timing (5 min, 30 s, 2 s), sphere radius 40, spawn position y / z, the camera and
   world bounds used by the falling objects, and the player vector bss_F4 with its static dtor. */
void fn_1_9974(void)
{
    M783VEC *v0;
    M783VEC *v1;
    M783VEC *v2;

    lbl_1_bss_A8 = MinToFrames(5);
    lbl_1_bss_AC = SecToFrames(30);
    lbl_1_bss_B0 = 40.0f;
    lbl_1_bss_B4 = 0.27240694f;
    lbl_1_bss_B8 = SecToFrames(2);
    lbl_1_bss_BC = 0xD2;
    lbl_1_bss_C0 = 0xD2;
    lbl_1_data_248[1] = 40.0f;
    lbl_1_data_248[2] = -2500.0f;
    lbl_1_bss_C4 = 0.6f * fn_1_9BA8(6.0);
    lbl_1_bss_C8 = 0.5 * lbl_1_bss_C4;
    lbl_1_bss_CC = 213.0f;
    lbl_1_bss_D0 = -2950.0f;
    lbl_1_bss_D4 = -2000.0f;
    lbl_1_bss_D8 = -2900.0f;
    lbl_1_bss_DC = -7400.0f;
    lbl_1_bss_E0 = 120.0f;
    lbl_1_bss_E4 = -7900.0f;
    v0 = (M783VEC *)lbl_1_bss_F4;
    v1 = v0;
    v1->unk0 = 0;
    v1->count = 0;
    v1->data = 0;
    v2 = v0;
    fn_1_148BC(v2, (void *)fn_1_9BDC, (void **)lbl_1_bss_E8);
}

/* ===== Job r1p8 part 8: chain dtor ===== */
#pragma dont_inline on

/* Chain dtor (data_3C8): frees the segment objects and the three vectors, then the hook model base. */
#pragma dont_inline off
M783CHAIN *fn_1_9FA4(M783CHAIN *thisP, s16 del)
{
    M783SEG **it;
    M783SEG *obj;

    if (thisP != 0) {
        thisP->hook.vtbl = (void **)lbl_1_data_3C8;
        if (&thisP->unk38 != 0) {
            it = (M783SEG **)IVecBegin((M783INTVEC *)&thisP->unk38);
            while (it != (M783SEG **)IVecEnd((M783INTVEC *)&thisP->unk38)) {
                obj = *it;
                it++;
                if (obj != 0) {
                    __destroy_arr(obj->pt, fn_1_4F7C, 0x2C, 2);
                    OpDelete(obj);
                }
            }
            thisP->unk38.count = 0;
            if (&thisP->unk38 != 0) {
                if (&thisP->unk38 != 0) {
                    if (&thisP->unk38 != 0) {
                        IVecFreeBufVia((M783INTVEC *)&thisP->unk38);
                    }
                }
            }
        }
        if (&thisP->ptrs != 0) {
            if (&thisP->ptrs != 0) {
                if (&thisP->ptrs != 0) {
                    IVecFreeBuf(&thisP->ptrs);
                }
            }
        }
        if (&thisP->points != 0) {
            if (&thisP->points != 0) {
                fn_1_D4C0(&thisP->points, 0);
            }
        }
        fn_1_20600(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on

/* ===== Job r1p8 part 9: vector<Vec>(n, val) ===== */


/* vector<Vec>(n, val) fill ctor: capacity and size n, each element copy-constructed from val. */
#pragma cplusplus on
/* The first element of a vector<Vec>, read through its data pointer member. */
inline Vec *M783Vec3First(Vec **data)
{
    return *data;
}
#pragma dont_inline off
extern "C" void fn_1_D380(M783VEC *v, u32 n, Vec *val)
{
    Vec **pd;
    Vec *p;
    M783VEC *v2;
    Vec **pd2;
    Vec **pd3;
    Vec *end;
    Vec *pc;
    M783VEC *v3;
    u32 a;
    u32 b;
    u32 c;
    M783VEC *v4;
    M783VEC *vv;
    Vec *it;

    if (n != 0) {
        v3 = v;
        (void)v3; // MATCH HACK
        a = 0x15555555;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], (char *)lbl_1_data_40F);
            fn_800F6464();
        }
        pd = (Vec **)&v->data;
        v4 = v;
        vv = v4;
        p = (Vec *)OpNew(n * sizeof(Vec));
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_3F5);
            fn_800F6464();
        }
        pc = p;
        *pd = pc;
        v2 = v;
        v2->unk0 = n;
        pd2 = (Vec **)&v->data;
        end = *pd2 + n;
        pd3 = (Vec **)&v->data;
        it = M783Vec3First(pd3);
        while (it < end) {
            new (it) Vec(*val);
            it++;
            v->count++;
        }
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

/* ===== Job r1p8 part 10: sprite cache (map<s32, ANIMDATA *>) ===== */
#pragma dont_inline off

/* Returns the cached sprite for a data number (loading and locking it on first use), then loads one of its bitmaps
   into a texture map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_13700 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_139EC(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_138C4(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_139EC(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_138C4(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_160;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_160;
}
inline __anim_entry &__anim_of(const __iterator &p)
{
    return static_cast<__anim_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline ANIMDATA *readAnim(s32 id)
{
    AnimCache *cache = animCache();
    __iterator position = cache->find(id);
    if (!(position == cache->end())) {
        return __anim_of(position).second;
    }
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, 2));
    (*cache)[id] = anim;
    HuSprAnimLock(anim);
    return anim;
}
extern "C" void fn_1_13700(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* ===== Sprite cache (bss_160) wrappers ===== */
#pragma dont_inline on
void fn_1_13F64(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Creates the sprite cache object when it does not exist yet. */
void fn_1_131B8(void)
{
    M783TREE *self;
    M783TREE *res;
    M783TREE *base;
    M783TREE *n;
    M783TREE *m = lbl_1_bss_160;
    u8 cmp[2];

    if (m == 0) {
        n = OpNew(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_160 = self;
            base = self;
            fn_1_13F64(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
M783TREE *fn_1_13238(M783TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            M783TNODE **p = M783_TreeRoot(m);

            if (*p != 0) {
                M783TNODE **q = M783_TreeRoot(m);

                fn_1_13AF8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_132BC(void)
{
    M783TREE *t = lbl_1_bss_160;
    M783TREE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                M783TNODE **p = M783_TreeRoot(m);

                if (*p != 0) {
                    M783TNODE **q = M783_TreeRoot(m);

                    fn_1_13AF8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_160 = NULL;
        }
        OpDelete(m);
    }
}

static M783TPAIR *M783_TitDeref(M783TIT *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_13358(s32 id)
{
    M783TNODE *e;
    M783TREE *a = lbl_1_bss_160;
    M783TREE *b = a;
    M783TREE *m = b;
    M783TIT cur;
    M783TIT it;
    M783TIT end;
    ANIMDATA *anim;
    M783TPAIR *pp;

    fn_1_139EC(&it.n, m, &id);
    cur = it;
    e = (M783TNODE *)M783_TreeRoot(m);
    end.n = e;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        return (ANIMDATA *)pp->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = (ANIMDATA **)&fn_1_138C4(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

ANIMDATA *fn_1_13624(s32 id)
{
    M783TIT end;
    M783TIT it;
    M783TIT cur;
    s32 k = id;
    ANIMDATA *anim;
    M783TREE *m;
    ANIMDATA *ret;
    M783TPAIR *pp;
    ANIMDATA **vp2;
    M783TREE *m3;
    M783TREE *m2;
    M783TREE *e;
    M783TNODE *en;

    {
        M783TREE *a = lbl_1_bss_160;
        M783TREE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_139EC(&it.n, m2, &k);
    cur = it;
    e = m;
    {
        M783TNODE **er = &e->root;

        en = (M783TNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&fn_1_138C4(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

M783TREE *fn_1_13848(M783TREE *m, s16 del)
{
    if (m != 0) {
        M783TNODE **p = M783_TreeRoot(m);

        if (*p != 0) {
            M783TNODE **q = M783_TreeRoot(m);

            fn_1_13AF8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline off

/* map::operator[]: finds the slot for key and inserts an empty entry (value NULL) when it is missing. */
#pragma cplusplus on
namespace std {
namespace __fn_1_138C4 {
extern "C" __int_map::node *fn_1_13FA4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_138C4(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_13FA4(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_139EC {
extern "C" __iterator fn_1_139EC(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Allocates a node under `parent`, links it and rebalances (strings differ from fn_1_1FF94). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_13FA4 {
extern "C" char lbl_1_data_6FB[];
extern "C" void fn_1_1410C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_6E0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_6FB> __map_lbl_1_data_6FB;
extern "C" __map_lbl_1_data_6FB::node *fn_1_13FA4(__map_lbl_1_data_6FB *self, __map_lbl_1_data_6FB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_6E0);
    }
    __map_lbl_1_data_6FB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1410C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* ===== Job r1p8 part 11 ===== */
#pragma dont_inline on

/* Vector of chain segments dtor: destroys and frees each segment, then the buffer and self. */
#pragma dont_inline off
void *fn_1_C924(M783VEC *v, s16 del)
{
    if (v != 0) {
        M783SEG **it;
        M783SEG *obj;

        it = (M783SEG **)IVecBegin((M783INTVEC *)v);
        for (; it != (M783SEG **)IVecEnd((M783INTVEC *)v);) {
            obj = *it;
            it++;
            if (obj != 0) {
                __destroy_arr(obj->pt, fn_1_4F7C, 0x2C, 2);
                OpDelete(obj);
            }
        }
        v->count = 0;
        if (v != 0) {
            if (v != 0) {
                if (v != 0) {
                    IVecFreeBuf((M783INTVEC *)v);
                }
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on

/* Collects the objects of a type (key) from the registry (bss_2C) into the int vector `out`. */
void fn_1_1EC64(s32 key, M783INTVEC *out)
{
    struct { LNODE *n; } cur;
    M783TNODE *volatile end; // MATCH HACK
    M783TNODE *found;
    M783TNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    s32 *volatile pos;
    LNODE *volatile t1b;
    LNODE *volatile t2b;
    LNODE *q;
    LNODE *lst;
    LNODE *head;
    M783REG *tmp3;
    LNODE *q2;
    M783TPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M783REG *reg;
    M783REG *r23;
    M783TNODE *e2;
    M783REG *tmp;
    M783REG *tmp2;
    M783TNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = (M783REG *)lbl_1_bss_2C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1EF10(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (M783TNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (LNODE *)pp->val;
    }
    lst = head;
    if (lst != 0) {
        q = lst;
        t1 = q->next;
        t2 = t1;
        cur.n = t2;
        hd = q;
        hd2 = hd;
        while (cur.n != hd2) {
            pd = &out->data;
            pos = *pd + out->count;
            fn_1_1538(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

/* ===== Job r1p8 part 12: chain draw ===== */
extern Vec lbl_1_rodata_518;

/* Draw slot (vtbl[3] of data_3C8) of the hanging chain: draws the links (B6E4), then collects the
 * points of the chain (the end points of each segment, or the anchor / point pointers in groups
 * split at the marked one) into a temporary vector<Vec> and hands them with the eye position (the
 * camera origin pulled through the inverse of cam) to BDC0. */
#pragma dont_inline off
static inline Vec *M783VecEnd(M783VEC *v) { return (Vec *)v->data + v->count; }
void fn_1_B398(M783CHAIN *thisP, Mtx cam)
{
    extern void fn_1_D380(M783VEC *v, u32 n, Vec *val);
    extern void fn_1_4470(M783VEC *v, Vec *pos, u32 n, Vec *volatile val);
    extern void fn_1_B6E4(M783CHAIN *thisP, Mtx cam);
    extern void fn_1_BDC0(M783CHAIN *thisP, Vec *eye, M783VEC *pts);
    /* MATCH HACK */
    M783VEC tmp;
    M783VEC *tp;
    Vec eye;
    Vec fill;
    M783VEC *volatile tpv;
    volatile u32 n;
    Vec *volatile val1;
    Vec *volatile val2;
    Vec *volatile val3;
    Vec *volatile val4;
    Vec *volatile fpv;
    volatile u32 t0;
    Vec *volatile fpv2;
    Mtx inv;
    u32 i;
    u32 j;
    u32 k;

    t0 = thisP->ptrs.count;
    n = t0;
    tpv = &tmp;
    tp = tpv;
    tp->unk0 = 0;
    tp->count = 0;
    tp->data = 0;
    *(fpv = &fill) = *(Vec *)lbl_1_bss_118;
    fpv2 = fpv;
    fn_1_D380(tp, n, fpv2);
    fn_1_B6E4(thisP, cam);
    eye = lbl_1_rodata_518;
    PSMTXInverse(cam, inv);
    PSMTXMultVec(inv, &eye, &eye);
    if (thisP->flag10) {
        for (i = 0; i < M783PVecSize((M783INTVEC *)&thisP->unk38); i++) {
            fn_1_4AAC((M783INTVEC *)&tmp);
            val1 = &((M783SEG *)*M783PVecAt((M783INTVEC *)&thisP->unk38, i))->pt[0].pos;
            fn_1_4470(&tmp, M783VecEnd(&tmp), 1, val1);
            val2 = &((M783SEG *)*M783PVecAt((M783INTVEC *)&thisP->unk38, i))->pt[1].pos;
            fn_1_4470(&tmp, M783VecEnd(&tmp), 1, val2);
            fn_1_BDC0(thisP, &eye, &tmp);
        }
        fn_1_4A20(&tmp, 0);
        return;
    }
    if ((Vec *)thisP->unk2C == 0) {
        fn_1_4AAC((M783INTVEC *)&tmp);
        for (j = 0; j < M783PVecSize(&thisP->ptrs); j++) {
            val3 = (Vec *)*M783PVecAt(&thisP->ptrs, j);
            fn_1_4470(&tmp, M783VecEnd(&tmp), 1, val3);
        }
        fn_1_BDC0(thisP, &eye, &tmp);
        fn_1_4A20(&tmp, 0);
        return;
    }
    fn_1_4AAC((M783INTVEC *)&tmp);
    for (k = 0; k < M783PVecSize(&thisP->ptrs); k++) {
        val4 = (Vec *)*M783PVecAt(&thisP->ptrs, k);
        fn_1_4470(&tmp, M783VecEnd(&tmp), 1, val4);
        if ((Vec *)*M783PVecAt(&thisP->ptrs, k) == (Vec *)thisP->unk2C) {
            fn_1_BDC0(thisP, &eye, &tmp);
            fn_1_4AAC((M783INTVEC *)&tmp);
        }
    }
    fn_1_BDC0(thisP, &eye, &tmp);
    fn_1_4A20(&tmp, 0);
}
#pragma dont_inline on

/* ===== Job r1p8 part 13: chain link GX setup ===== */
#pragma dont_inline off

extern s32 lbl_1_rodata_4B0[3];
extern GXColor lbl_1_rodata_524;
extern GXVtxDescList lbl_1_rodata_528[];
extern GXVtxAttrFmtList lbl_1_rodata_540[];
extern f32 lbl_1_rodata_574;
extern f32 lbl_1_rodata_578;
extern f32 lbl_1_rodata_57C;
extern f32 lbl_1_rodata_580;

static f32 M783_FMax(f32 a, f32 b)
{
    return a > b ? a : b;
}

/* x clamped to 0..1; the argument expression is evaluated at each use. */
#define M783_CLAMP01(x, out) \
    if ((x) < lbl_1_rodata_4F0) { \
        (out) = lbl_1_rodata_4F0; \
    } else if ((x) > lbl_1_rodata_578) { \
        (out) = lbl_1_rodata_578; \
    } else { \
        (out) = (x); \
    }

/* Sets the GX state for the chain links: sprite texture picked by the view, a tint whose colour and alpha follow the
   highest chain point (colour 255 at -2000..., alpha 255 up to 400 below 600), then blended unlit textured geometry. */
void fn_1_B6E4(M783CHAIN *thisP, Mtx cam)
{
    Vec **it;
    Vec **end;
    s32 c1;
    s32 c2;
    Vec ***p0;
    Vec ***p1;
    s32 ref;
    Vec **b0;
    Vec **b1;
    Vec **e0;
    Vec **e1;
    f32 lo;
    f32 hi;
    f32 maxY;
    f32 t1;
    f32 t2;
    GXColor col;

    GXLoadPosMtxImm(cam, 0);
    GXSetNumChans(0);
    fn_1_13700(lbl_1_rodata_4B0[thisP->view], 0, 0, 0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, 0x7D);
    p0 = (Vec ***)&thisP->ptrs.data;
    b0 = *p0;
    b1 = b0;
    it = b1;
    p1 = (Vec ***)&thisP->ptrs.data;
    e0 = *p1 + thisP->ptrs.count;
    e1 = e0;
    end = e1;
    lo = lbl_1_rodata_570;
    hi = lbl_1_rodata_574;
    maxY = lo;
    for (; it != end; it++) {
        maxY = M783_FMax(maxY, (*it)->y);
    }
    M783_CLAMP01((maxY - lo) / -lo, t1);
    c1 = (s32)(lbl_1_rodata_57C * t1);
    M783_CLAMP01(((hi - maxY) + M783_K200()) / (hi - M783_K200()), t2);
    c2 = (s32)(lbl_1_rodata_57C * t2);
    col = lbl_1_rodata_524;
    col.r = c1;
    col.g = c1;
    col.b = c1;
    col.a = c2;
    GXSetTevColor(GX_TEVREG0, col);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_BACK);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    if ((u8)c2 < 0xFF) {
        ref = 0;
    } else {
        ref = 0xC0;
    }
    GXSetAlphaCompare(GX_GEQUAL, ref, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_528);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_540);
}
#pragma dont_inline on

#pragma dont_inline off

/* In-place vector operations that return their result vector, as the original's vector class does: a chained call
   (`VNorm(VAdd(..))`) gets one value temp for the inner result and a parameter temp for the outer call. */
static inline Vec *VNorm(Vec *v) { PSVECNormalize(v, v); return v; }
static inline Vec *VAdd(Vec *a, Vec *b, Vec *out) { PSVECAdd(a, b, out); return out; }
static inline Vec *VSub(Vec *a, Vec *b, Vec *out) { PSVECSubtract(a, b, out); return out; }
static inline Vec *VCross(Vec *a, Vec *b, Vec *out) { PSVECCrossProduct(a, b, out); return out; }
static inline Vec *VScale(Vec *v, f32 s) { PSVECScale(v, v, s); return v; }

void fn_1_BB80(Vec *p, Vec *out, Vec *ref, f32 radius, s32 n)
{
    Mtx m;
    Vec bis;
    Vec toRef;
    Vec side;
    Vec d1;
    Vec d2;
    f32 sq1;
    f32 sq2;
    s32 i;

    PSVECSubtract(&p[1], &p[0], &d1);
    PSVECSubtract(&p[2], &p[1], &d2);
    if (M783_VecSqMag(&d1) <= lbl_1_rodata_4F0) {
        d1.x = d2.x;
        d1.y = d2.y;
        d1.z = d2.z;
    } else {
        if (M783_VecSqMag(&d2) <= lbl_1_rodata_4F0) {
            d2.x = d1.x;
            d2.y = d1.y;
            d2.z = d1.z;
        }
    }
    VNorm(&d2);
    (void)VNorm(&d1); /* the cast keeps the discarded result's value temp */
    VNorm(VAdd(&d1, &d2, &bis));
    VNorm(VSub(&p[1], ref, &toRef));
    VCross(&bis, &toRef, &side);
    VScale(VNorm(&side), radius);
    PSMTXRotAxisRad(m, &bis, 0.34906584f);
    PSMTXMultVecSR(m, &side, &side);
    PSMTXRotAxisRad(m, &bis, 2.443460952792061 / (f32)(n - 1));
    for (i = 0; i < n; i++) {
        VAdd(&p[1], &side, &out[i]);
        PSMTXMultVecSR(m, &side, &side);
    }
}

/* ===== Job r1s6x1: chain link strips ===== */
extern f32 lbl_1_rodata_590;
extern f64 lbl_1_rodata_598;
extern f64 lbl_1_rodata_5A0;
extern f64 lbl_1_rodata_500;

/* vector<Vec>::operator[]. */
inline Vec *M783VecAt(Vec **data, s32 i)
{
    return *data + i;
}

/* Vec copy assignment. */
inline void M783VecAssign(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Draws the chain links through the points pts: a polyline padded with a copy of each end, a 4
 * point ring around every polyline point, then one 8 vertex triangle strip per segment joining
 * ring k to ring k + 1 (u = j / 3, v = 0, 1/3, 2/3 by segment from the first to the last). */
/* vector<Vec>::size() and the storage reference. */
inline s32 M783VecSize(M783VEC *v) { return v->count; }
inline Vec **M783VecData(M783VEC *v) { return (Vec **)&v->data; }
inline Vec *M783VecElem(M783VEC *v, s32 i) { return *M783VecData(v) + i; }
inline Vec *M783FillRef(Vec **p) { return *p; }

/* vector<Vec>(n, Vec()) on a zeroed vector: the fill value is a temporary copy of the zero vector. */
inline void M783VecCtorFill2(M783VEC *v, u32 n)
{
    extern void fn_1_D380(M783VEC *v, u32 n, Vec *val); /* block-local: another source file */
    Vec fill;
    Vec *fpv;

    *(fpv = &fill) = *(Vec *)lbl_1_bss_118;
    fn_1_D380(v, n, M783FillRef(&fpv));
}
inline void M783VecCtorFill(M783VEC *v, u32 n) { M783VecCtorFill2(v, n); }

void fn_1_BDC0(M783CHAIN *thisP, Vec *eye, M783VEC *pts)
{
    M783VEC a;
    M783VEC b;
    volatile s32 j; // MATCH HACK
    s32 idx;
    M783VEC *apv;
    M783VEC *bpv;
    M783VEC *ap;
    M783VEC *bp;
    s32 n;
    f32 radius;
    s32 i;
    s32 i2;
    s32 k;
    f32 v0;
    f32 u;
    f64 vv;
    f32 v1;
    Vec *p0;
    Vec *p1;
    Vec *dst1;
    Vec *src1;
    Vec *dst2;
    Vec *src2;
    Vec *dst3;
    Vec *src3;

    n = M783VecSize(pts);
    radius = lbl_1_rodata_590;
    apv = &a;
    ap = apv;
    ap->unk0 = 0;
    ap->count = 0;
    ap->data = 0;
    M783VecCtorFill(ap, n + 2);
    for (i = 0; i < n; i++) {
        src1 = M783VecElem(pts, i);
        dst1 = M783VecAt((Vec **)&a.data, i + 1);
        dst1->x = src1->x;
        dst1->y = src1->y;
        dst1->z = src1->z;
    }
    src2 = M783VecAt((Vec **)&a.data, 1);
    dst2 = M783VecAt((Vec **)&a.data, 0);
    dst2->x = src2->x;
    dst2->y = src2->y;
    dst2->z = src2->z;
    src3 = M783VecAt((Vec **)&a.data, n);
    dst3 = M783VecAt((Vec **)&a.data, n + 1);
    dst3->x = src3->x;
    dst3->y = src3->y;
    dst3->z = src3->z;
    bpv = &b;
    bp = bpv;
    bp->unk0 = 0;
    bp->count = 0;
    bp->data = 0;
    M783VecCtorFill(bp, n * 4);
    for (i2 = 0; i2 < n; i2++) {
        fn_1_BB80(M783VecAt((Vec **)&a.data, i2), M783VecAt((Vec **)&b.data, i2 * 4), eye, radius, 4);
    }
    for (k = 0; k < n - 1; k++) {
        if (k == 0) {
            vv = lbl_1_rodata_500;
        } else vv = (k == n - 2) ? lbl_1_rodata_598 : lbl_1_rodata_5A0;
        v0 = vv;
        v1 = lbl_1_rodata_5A0 + v0;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 8);
        for (j = 0; j < 4; j++) {
            idx = j + k * 4;
            p0 = M783VecAt((Vec **)&b.data, idx);
            p1 = M783VecAt((Vec **)&b.data, idx + 4);
            u = (f32)j / lbl_1_rodata_4F4;
            GXPosition3f32(p0->x, p0->y, p0->z);
            GXTexCoord2f32(v0, u);
            GXPosition3f32(p1->x, p1->y, p1->z);
            GXTexCoord2f32(v1, u);
        }
    }
    fn_1_4A20(&b, 0);
    fn_1_4A20(&a, 0);
}

/* ===== Job r1p9: view culling, model objects, sort helpers ===== */
#pragma dont_inline on

/* Is a sphere (pos, radius) inside the view frustum of a camera controller? Returns the camera bit, else 0. */
u16 fn_1_C8C(M783CAMCTL *thisP, Vec *pos, f32 radius)
{
    Vec v;
    f32 lim;
    f32 limX;

    PSMTXMultVec(thisP->view, pos, &v);
    if (v.z >= lbl_1_rodata_64) {
        return 0;
    }
    lim = -v.z * lbl_1_bss_10;
    if (v.y + radius < -lim) {
        return 0;
    }
    if (v.y - radius > lim) {
        return 0;
    }
    limX = lbl_1_rodata_74 * lim;
    if (v.x + radius < -limX) {
        return 0;
    }
    if (v.x - radius > limX) {
        return 0;
    }
    return thisP->cam & 0xFFFF;
}

/* Mask of the camera bits (all camera controllers, registry key 4) that see the sphere. */
#pragma dont_inline off
u16 fn_1_288(Vec *pos, f32 radius)
{
    M783INTVEC vec;
    M783INTVEC *p;
    M783CAMCTL **it;
    u16 mask;
    M783CAMCTL **end;
    u16 ret;
    u16 ret2;
    M783INTVEC *v = &vec;
    s32 *d1;
    s32 *d2;

    p = v;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_1EC64(4, &vec);
    if ((u32)vec.count == 0) {
        ret = 0;
        if (vec.data != 0) {
            d1 = vec.data;
            OpDelete(d1);
        }
        return ret;
    }
    {
        s32 *b0 = vec.data;
        s32 *b1 = b0;
        s32 *e0;
        s32 *e1;

        it = (M783CAMCTL **)b1;
        e0 = vec.data + vec.count;
        e1 = e0;
        end = (M783CAMCTL **)e1;
    }
    mask = 0;
    for (; it != end; it++) {
        mask |= fn_1_C8C(*it, pos, radius);
    }
    ret2 = mask;
    if (vec.data != 0) {
        d2 = vec.data;
        OpDelete(d2);
    }
    return ret2;
}
#pragma dont_inline on

/* Model slot: shows the model only to the cameras that see its position. */
void fn_1_DB88(M783MODELREC *thisP)
{
    Vec pos;
    f32 radius = 50.0f;

    fn_1_222FC(thisP, &pos);
    fn_1_22560(thisP, fn_1_288(&pos, radius));
}

/* Vector of model objects: deletes every element, then the buffer and the vector itself. */
#pragma dont_inline off
#define thisP ((M783INTVEC *)obj)
void *fn_1_DBF0(void *obj, s16 del)
{
    if (thisP != 0) {
        s32 **p;

        for (p = (s32 **)IVecBegin(thisP); p != (s32 **)IVecEnd(thisP);) {
            fn_1_DB20(*p++, 1);
        }
        thisP->count = 0;
        if (thisP != 0) {
            if (thisP != 0) {
                if (thisP != 0) {
                    IVecFreeBuf(thisP);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M783_IVEC_DTOR3(fn_1_DCC8)
M783_IVEC_DTOR2(fn_1_DD5C)
#undef thisP
#pragma dont_inline on

/* Third time constant set: 5 min, 30 s, and the two float tunables. */
void fn_1_DDE8(void)
{
    lbl_1_bss_128 = MinToFrames(5);
    lbl_1_bss_12C = SecToFrames(30);
    lbl_1_bss_130 = 40.0f;
    lbl_1_bss_134 = 0.27240694f;
}

/* Fourth time constant set. */
void fn_1_E438(void)
{
    lbl_1_bss_138 = MinToFrames(5);
    lbl_1_bss_13C = SecToFrames(30);
    lbl_1_bss_140 = 40.0f;
    lbl_1_bss_144 = 0.27240694f;
}

/* Falling object dtor: releases its model, then the base object. */
void *fn_1_DF68(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_5AC;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_2214C(&thisP->model, -1);
            }
        }
        fn_1_1E0F4(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* Falling object update: runs the state handler. */
asm void fn_1_DFF0(M783MODELOBJ *thisP)
{
    nofralloc
    stwu r1, -0x10(r1)
    mflr r0
    stw r0, 0x14(r1)
    stw r31, 0xc(r1)
    mr r31, r3
    mr r3, r31
    addi r12, r31, 0x14
    bl __ptmf_scall
    nop
    lwz r31, 0xc(r1)
    lwz r0, 0x14(r1)
    mtlr r0
    addi r1, r1, 0x10
    blr
}

/* State 1 (table data_588): arms the wait state. */
void fn_1_E0F0(M783MODELOBJ *thisP)
{
    if (lbl_1_bss_148[0] == 0) {
        lbl_1_bss_148[0] = 1;
        M783_SET_CB(thisP->state, *(M783PTMF *)lbl_1_data_594);
    }
}

/* Wait state (table data_594): counts down, then respawns or hides the object. */
void fn_1_E1C4(M783MODELOBJ *thisP)
{
    Vec v;
    u16 seen;
    u16 bit;
    u16 vis;
    s32 n;
    M783PTMF cb2;

    fn_1_22FF8(&thisP->model, thisP->name, &v);
    seen = fn_1_288(&v, 150.0f);
    bit = 1 << fn_1_257E4(4);
    vis = seen & bit;
    if (vis == 0) {
        lbl_1_bss_148[0] = 0;
        n = fn_1_257E4((s32)SecToFramesF(0.5)) + 1;
        thisP->count = n;
        fn_1_23048(&thisP->model, 0.0f);
        fn_1_2366C(&thisP->model);
        fn_1_22194(&thisP->model, 0x40000002);
        fn_1_22194(&thisP->model, 1);
        M783_SET_CB(thisP->state, *(M783PTMF *)lbl_1_data_588);
    } else {
        fn_1_22560(&thisP->model, vis & 0xFFFF);
        fn_1_221CC(&thisP->model, 0x40000002);
        fn_1_221CC(&thisP->model, 1);
        cb2 = *(M783PTMF *)lbl_1_data_5A0;
        thisP->state = cb2;
    }
}

void fn_1_E158(M783MODELOBJ *thisP)
{
    u8 done = 0;

    if (thisP->count > 0 && --thisP->count == 0) {
        done = 1;
    }
    if (done) {
        fn_1_E1C4(thisP);
    }
}

/* Shape motion finished with no shift pending? */
u8 fn_1_23498(M783MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Motion state (table data_5A0): when the motion ends, hides the model and goes back to waiting. */
void fn_1_E34C(M783MODELOBJ *thisP)
{
    s32 n;

    if (fn_1_23498(&thisP->model)) {
        lbl_1_bss_148[0] = 0;
        n = fn_1_257E4((s32)SecToFramesF(0.5)) + 1;
        thisP->count = n;
        fn_1_23048(&thisP->model, 0.0f);
        fn_1_2366C(&thisP->model);
        fn_1_22194(&thisP->model, 0x40000002);
        fn_1_22194(&thisP->model, 1);
        M783_SET_CB(thisP->state, *(M783PTMF *)lbl_1_data_588);
    }
}

/* Player order by group: ids sorted by (group << 16 | id), keeps the low 3 bits (the ids). */
void fn_1_E4AC(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E8B0(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */
void fn_1_E560(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E8B0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_E63C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E8B0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

void fn_1_E718(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_E8B0(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* ===== Job r1p10 ===== */
#pragma dont_inline off

extern f32 lbl_1_rodata_670;
extern f32 lbl_1_rodata_674;

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_11B04 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_5C0[16];
extern "C" SoundVolumeCurve lbl_1_data_680;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_5C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_5C0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_680;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" void CharModelVoicePanSet(s32 character, s16 pan);
extern "C" void CharModelVoiceVolSet(s32 character, s16 volume);
inline s16 soundPanAt(u16 mask, const Vec *source)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    soundProject(source, &projected, soundCamera(mask), param);
    return soundPan(&projected.x, param);
}
inline s16 soundVolumeAt(u16 mask, const Vec *source)
{
    HU3D_CAMERA *camera = soundCamera(mask);
    Vec difference;
    PSVECSubtract(&camera->pos, source, &difference);
    return soundVolume(PSVECMag(&difference));
}
extern "C" void fn_1_11B04(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
s32 fn_1_11F50(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline off
/* Remembers each camera's fov, then blanks and kills the cameras of mask. */
void fn_1_11F88(u16 mask)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov > lbl_1_rodata_670) {
                lbl_1_data_69C[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, lbl_1_rodata_670, lbl_1_rodata_670, lbl_1_rodata_670, lbl_1_rodata_670, lbl_1_rodata_670, lbl_1_rodata_674);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */
void fn_1_120AC(u16 mask, f32 aspect)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov <= lbl_1_rodata_670) {
                fov = lbl_1_data_69C[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

#pragma dont_inline off
/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_12178(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_698;
    }
    return fn_1_12D78(h, w);
}

static f32 Span_Under(f32 a, f32 m)
{
    f32 r;

    if (a < m) {
        r = m - a;
    } else {
        r = 0.0f;
    }
    return r;
}

static f32 Span_Over(f32 b, f32 limit)
{
    f32 r;

    if (b > limit) {
        r = b - limit;
    } else {
        r = 0.0f;
    }
    return r;
}

static f32 Span_Max(f32 a, f32 b)
{
    f32 r;

    if (a > b) {
        r = a;
    } else {
        r = b;
    }
    return r;
}

static f32 Span_Clamp(f32 v, f32 lo, f32 hi)
{
    f32 r;
    f32 t;

    if (v < lo) {
        r = lo;
    } else {
        if (v > hi) {
            t = hi;
        } else {
            t = v;
        }
        r = t;
    }
    return r;
}

/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
void fn_1_1228C(f32 *a, f32 *b, f32 total, f32 m)
{
    f32 lo = *a;
    f32 hi = *b;
    f32 margin = m;
    f32 limit = total - m;
    f32 under = (lo < margin) ? (margin - lo) : 0.0f;
    f32 over = (hi > limit) ? (hi - limit) : 0.0f;
    f32 shift = (under > over) ? under : over;

    lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift;
    hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi));
    *a = lo;
    *b = hi;
}

#define Span_FIT(A, B, LO, HI)                                               \
    {                                                                        \
        f32 hi;                                                              \
        f32 lo;                                                              \
        f32 limit;                                                           \
        f32 margin;                                                          \
        lo = (A);                                                            \
        hi = (B);                                                            \
        margin = (LO);                                                       \
        limit = (HI);                                                        \
        {                                                                    \
        f32 under = (lo < margin) ? (margin - lo) : 0.0f;                    \
        f32 over = (hi > limit) ? (hi - limit) : 0.0f;                       \
        f32 shift = (under > over) ? under : over;                           \
        lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift; \
        hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi)); \
        (A) = lo;                                                            \
        (B) = hi;                                                            \
        }                                                                    \
    }

/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_690 / bss_158 select the margin fit
 * and the 4:3 aspect fit. */
void fn_1_12428(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_11F88(mask);
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > 640) {
        x1 = 640;
    }
    if (y1 > 480) {
        y1 = 480;
    }
    wf = x1 - x0;
    hf = y1 - y0;
    x0f = x0;
    x1f = x1;
    y0f = y0;
    y1f = y1;
    aspect = lbl_1_data_698;
    if ((lbl_1_data_690 & mask) != 0) {
        fn_1_1228C(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_1228C(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_158[0] & mask) != 0) {
        aspect = fn_1_12178(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_120AC(mask, aspect);
}

/* Calls fn_1_12428 for every cell of the nx x ny grid given by the xs / ys cut pairs. */
void fn_1_12DA0(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    u16 mask = 1;
    s32 n = 0;
    s32 i;
    s32 j;

    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            s32 x0 = xs[i * 2];
            s32 x1 = xs[i * 2 + 1];
            s32 y0 = ys[j * 2];
            s32 y1 = ys[j * 2 + 1];

            fn_1_12428(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}

typedef struct M783ZeroV_s {
    s32 v;
} M783ZEROV;

void fn_1_12E9C(s32 x)
{
    M783ZEROV zero = { 0 };

    fn_1_12FEC(&x, &zero.v, 1, 0);
}

void fn_1_12EE0(s32 y)
{
    M783ZEROV zero = { 0 };

    fn_1_12FEC(&zero.v, &y, 0, 1);
}

void fn_1_12F5C(s32 *xs, s32 nx)
{
    M783ZEROV zero = { 0 };

    fn_1_12FEC(xs, &zero.v, nx, 0);
}

void fn_1_12FA4(s32 *ys, s32 ny)
{
    M783ZEROV zero = { 0 };

    fn_1_12FEC(&zero.v, ys, 0, ny);
}

/* ===== Singleton dtor, operator new, cleanup list, ptmf helpers ===== */
typedef struct M783CleanNode_s {
    /* 0x0 */ struct M783CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M783CLEANNODE;

/* Sprite cache holder dtor: clears bss_160. */
void *fn_1_146DC(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_160 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_1476C(s32 size)
{
    void *p;

    switch (lbl_1_rodata_710) {
        case 0:
            p = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
            break;
        case 1:
        default:
            p = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
            break;
    }
    return p;
}

/* Runs and unlinks every registered cleanup (newest first). */
void fn_1_148E4(void)
{
    M783CLEANNODE *n;

    while ((n = (M783CLEANNODE *)lbl_1_bss_170) != 0) {
        lbl_1_bss_170 = n->next;
        n->dtor(n->obj, -1);
    }
}

/* Pointer-to-member as three words (compared as signed ints). */
typedef struct M783Ptmf3_s {
    s32 a;
    s32 b;
    s32 c;
} M783PTMF3;

#pragma optimization_level 4
/* True when the pointer-to-member is not all zero. */
asm s32 fn_1_14944(M783PTMF3 *p)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 4(r3)
    lwz r7, 8(r3)
    li r3, 1
    cmpwi r5, 0
    cmpwi cr6, r6, 0
    cmpwi cr7, r7, 0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

/* True when two pointers-to-member differ. C equivalent: x->a != y->a || x->b != y->b || x->c != y->c. */
asm s32 fn_1_14974(M783PTMF3 *x, M783PTMF3 *y)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 0(r4)
    lwz r7, 4(r3)
    lwz r8, 4(r4)
    lwz r9, 8(r3)
    lwz r10, 8(r4)
    li r3, 1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}
#pragma optimization_level reset

/* Member call thunks. */
asm void fn_1_149B0(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_end
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_end:
    mtctr r12
    bctr
}

asm void fn_1_149E4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_end
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_end:
    mtctr r12
    bctr
}

asm void fn_1_14A40(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_end
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_end:
    mtctr r12
    bctr
}

/* out = in with the this adjustment increased by off. */
M783PTMF *fn_1_14A68(s32 off, M783PTMF *in, M783PTMF *out)
{
    out->adj = in->adj + off;
    out->vidx = in->vidx;
    out->fn = in->fn;
    return out;
}

/* ===== Camera look helpers (M783LOOK: pos, up, target) ===== */

#pragma dont_inline on
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1537C(M783LOOK *look, Vec *x, Vec *y, Vec *z)
{
    Mtx m;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    x->x = m[0][0];
    x->y = m[0][1];
    x->z = m[0][2];
    y->x = m[1][0];
    y->y = m[1][1];
    y->z = m[1][2];
    z->x = m[2][0];
    z->y = m[2][1];
    z->z = m[2][2];
}

#pragma dont_inline off
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_14F98(M783LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1537C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Sets the camera pitch to an absolute angle (degrees). */
void fn_1_1505C(M783LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1537C(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Rolls the up vector around the view direction. */
void fn_1_152B4(M783LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_15320(M783LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1537C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

#pragma dont_inline on
/* Translates position and target by d. */
void fn_1_154E0(M783LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

#pragma dont_inline off
/* Moves the camera by v given in view space. */
void fn_1_15478(M783LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_154E0(look, &d);
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_155C8(M783LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_15634(M783LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, 1.0f - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_1572C(M783LOOK *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->pos, &e->up, &e->target);
}

void fn_1_1576C(M783LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* ===== Camera solver, look blend, bit node list, camera motion ===== */

#pragma dont_inline off
/* Solver object destructor: frees the radii buffer and the centers vector. */
M783SOLVE *fn_1_15870(M783SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_4A20(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

#define thisP ((M783INTVEC *)obj)
M783_IVEC_DTOR3(fn_1_1593C)
M783_IVEC_DTOR2(fn_1_159D0)
#undef thisP

/* Runs the camera solver for a single target; returns its result. */
f32 fn_1_15A5C(M783LOOK *look, void *b, void *target)
{
    M783SOLVE s;
    M783VEC list;
    M783VEC *lp = &list;
    M783VEC *lp2;
    M783SOLVE *sp;
    M783VEC *va;
    M783VEC *va2;
    M783VEC *vb;
    M783VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_9370(lp2, 1, (s32 *)&target);
    sp = &s;
    va = &sp->a;
    va2 = va;
    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_15B98(&s, (M783LOOK *)look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_4A20((void *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

/* Perspective of a camera: fov scaled by the box, aspect = w / h. */
typedef struct M783FovBox_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ u8 pad8[0x10];
    /* 0x18 */ f32 fovScale;
} M783FOVBOX;

extern f32 lbl_1_rodata_81C;

void fn_1_167A8(M783FOVBOX *box, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_81C * box->fovScale, near, far, box->w / box->h);
}

/* Blends two looks. */
void fn_1_13E44(M783LOOK *look, M783POSE *pose)
{
    Mtx m;

    fn_1_15424(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
static void M784_BlendLook(M783LOOK *out, M783POSE *a, M783POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_864 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}
void fn_1_16CB0(M783LOOK *out, M783LOOK *a, M783LOOK *b, f32 t)
{
    M783POSE pa;
    M783POSE pb;

    fn_1_13E44(a, &pa);
    fn_1_13E44(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
/* Bit node copy: position, radius, value and flags of another node. */
void fn_1_1700C(M783BITNODE *n, M783BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
    n->value = o->value;
    n->flagA = (u8)o->flagA;
    n->flagB = (u8)o->flagB;
}
#pragma dont_inline off

M783BITNODE *fn_1_16E98(M783BITNODE *n, M783BITNODE *o)
{
    fn_1_1700C(n, o);
    fn_1_17288(n);
    return n;
}

/* Bit node ctor from a position and radius (4 floats). */
M783BITNODE *fn_1_16EDC(M783BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    n->radius = ((f32 *)p)[3];
    fn_1_17288(n);
    return n;
}

/* Bit node ctor from a position (default radius). */
M783BITNODE *fn_1_16F70(M783BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    fn_1_17288(n);
    n->radius = lbl_1_rodata_868;
    return n;
}

/* Copies position and radius. */
void fn_1_17074(M783BITNODE *n, M783BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
}

/* Appends every flagged node of the list (bss_178) with the given value to a vector of node pointers. */
void fn_1_171C8(M783INTVEC *vec, s32 value)
{
    M783BITNODE *cur = lbl_1_bss_178;

    while (cur != 0) {
        if (cur->flagB && cur->value == value) {
            s32 **pd = &vec->data;
            s32 *end = *pd + vec->count;

            fn_1_1538(vec, end, 1, (s32 *)&cur);
        }
        cur = cur->next;
    }
}

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M783CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M783CAMMOTION;

extern f32 lbl_1_rodata_870;
extern void fn_1_232F0(M783MODELREC *obj, f32 v, u8 n);
extern void fn_1_1746C(M783CAMMOTION *thisP, u16 bit);

/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M783CAMMOTION *fn_1_17344(M783CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1E018((M783OBJ *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_7E8;
    thisP->vtbl = lbl_1_data_7E8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1746C(thisP, bit);
    fn_1_22194((M783MODELREC *)thisP, 0x40000002);
    return thisP;
}

M783CAMMOTION *fn_1_173DC(M783CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_7E8;
        thisP->vtbl = lbl_1_data_7E8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1E0F4(thisP->base, 0);
        if (thisP != 0) {
            fn_1_2214C((M783MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1746C(M783CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_2214C((M783MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_22528((M783MODELREC *)thisP, 0);
    fn_1_232F0((M783MODELREC *)thisP, lbl_1_rodata_870, 1);
}

void fn_1_232F0(M783MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;
    f32 sf;
    s32 i;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    sf = s;
    Hu3DMotionSpeedSet(thisP->model, sf);
    Hu3DMotionShiftSpeedSet(thisP->model, sf);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[thisP->model].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(thisP->model, i, sf);
        }
    }
}

/* ===== Camera motion queries, char model wrapper ===== */
extern f32 lbl_1_rodata_874;
extern f32 lbl_1_rodata_8B8;

#pragma dont_inline on
s32 fn_1_175A8(M783CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_174F8(M783CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_175A8((struct M783CamMotion_s *)thisP)) {
        s16 m = (s16)(s32)((M783MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_17554(M783CAMMOTION *thisP)
{
    if ((u8)fn_1_175A8((struct M783CamMotion_s *)thisP)) {
        s16 m = (s16)(s32)((M783MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_23254(M783MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_23168(M783MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}
#pragma dont_inline off

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_175DC(M783CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_874;
    }
    return fn_1_23168((M783MODELREC *)thisP) / fn_1_23254((M783MODELREC *)thisP);
}

/* Releases the model once the motion is done. */
void fn_1_17654(M783CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_23498((M783MODELREC *)thisP)) {
        fn_1_2214C((M783MODELREC *)thisP, -1);
    }
}

M783MODELREC *fn_1_176C4(M783MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_2214C(thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_177A8(M783CHARMOTVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_187EC(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_17808(M783CHARMOTVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_187EC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Default char wrapper: no model, no char id, empty motion cache. */
M783CHARMODEL *fn_1_17860(M783CHARMODEL *c)
{
    M783CHARMODEL *s = c;

    s->model.model = -1;
    c->id = -1;
    {
        M783CHARMOTVEC *m1 = &c->motions;
        M783CHARMOTVEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

void fn_1_179CC(M783CHARMODEL *c, s16 del, s32 id)
{
    fn_1_2214C((M783MODELREC *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_17A10(M783CHARMODEL *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M783MOTENT *pos;
    M783MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M783MOTENT *)*pd + c->motions.count;
    fn_1_181B4(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

void fn_1_17D18(M783CHARMODEL *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_17FA8(c, key), attr);
}

void fn_1_17D54(M783CHARMODEL *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_17D90(M783CHARMODEL *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_8B8;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_17DFC(M783CHARMODEL *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_17E30(M783CHARMODEL *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_17E74(M783CHARMODEL *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M783MODEL;

#pragma dont_inline on
void fn_1_17EB0(M783CHARMODEL *c, u32 key)
{
    s16 model = (s16)(s32)((M783MODEL *)c)->id;

    Hu3DMotionOverlaySet(model, fn_1_17FA8(c, key));
}
#pragma dont_inline off

void fn_1_17F04(M783CHARMODEL *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_17F4C(M783CHARMODEL *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* ===== Look copy, tree ctor, delayed event queue ===== */

void fn_1_18944(M783LOOK *d, M783LOOK *s)
{
    M783LOOK *self = d;

    self->pos = s->pos;
    self->up = s->up;
    self->target = s->target;
}

#pragma dont_inline on
void fn_1_1AAC0(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline off

/* vector<M783QENT> range construction: allocate and copy [first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D094 {
extern "C" char lbl_1_data_1444[];
extern "C" char lbl_1_data_1459[];
extern "C" void fn_1_1D094(__vector<EventEntry, lbl_1_data_1459> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_1444);
    }
    if (count != 0) {
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
        EventEntry *out;
        out = self->begin();
        for (; first != last; ++first) {
            self->allocator_ref().construct(out, *first);
            ++out;
            ++self->size_;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Placement-construct a copy of *S at D (the MSL construct() chain leaves stack temporaries; cp in a register). */
#define QCONS(D, S) \
    { \
        M783QENT *volatile ta = (D); \
        M783QENT *volatile pa = ta; \
        if (pa != 0) { \
            M783QENT *cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M783QENT *volatile tb = cp; \
                M783QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }

#define QCONSV(D, S) \
    { \
        M783QENT *volatile ta = (D); \
        M783QENT *volatile pa = ta; \
        if (pa != 0) { \
            M783QENT *volatile cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M783QENT *volatile tb = cp; \
                M783QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }

/* vector<M783QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D214 {
extern "C" char lbl_1_data_1459[];
extern "C" char lbl_1_data_148E[];
extern "C" void fn_1_1D214(__vector<EventEntry, lbl_1_data_1459> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_148E);
        }
        if (self->size_ + count <= self->capacity()) {
            EventEntry *last = self->end();
            u32 tail = last - position;
            const EventEntry *source = &value;
            if (count > tail) {
                EventEntry *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                EventEntry *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                EventEntry *in = last - count;
                EventEntry *out = last;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
                if (last - (tail - count) <= source && source < last) {
                    source += count;
                }
                copy_backward(position, position + (tail - count), last);
            }
            fill_n(position, count, *source);
        } else {
            __vector<EventEntry, lbl_1_data_1459> temporary(self->allocator_ref());
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            temporary.storage_ref() = temporary.allocator_ref().allocate(newCapacity);
            temporary.capacity_ref() = newCapacity;
            EventEntry *out = temporary.storage_ref();
            EventEntry *in = self->begin();
            EventEntry *last = self->end();
            while (in < position) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            while (count != 0) {
                temporary.allocator_ref().construct(out, value);
                ++out;
                --count;
                ++temporary.size_;
            }
            while (in < last) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            temporary.swap(*self);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* ===== Job r1p11: event hub, container dtors, shell helpers ===== */
#pragma dont_inline on
extern f32 lbl_1_rodata_930;

/* Event queue construction from another queue: copy the range, then make_heap. */
void *fn_1_1DA30(M783PQ *v, u8 *volatile cmp, M783PQ *src)
{
    M783QENT **pd1;
    M783QENT **pd2;
    M783QENT **pd3;
    M783QENT **pd4;
    M783PQ *self = v;
    M783PQ *self2 = self;
    M783PQ *srcv = src;
    M783PQ *volatile src2 = srcv;
    u8 *pc1;
    M783QENT *last;
    M783QENT *first;
    u8 *pc2;
    M783QENT *mlast;
    M783QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1D094(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1DD60(mfirst, mlast, pc2);
    return v;
}

/* Event hub ctor (singleton bss_180): empty listener map, delayed queue built from an empty vector. */
M783EVHUB *fn_1_189A4(M783EVHUB *h)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M783PQ vec;
    M783EVHUB *self = h;
    M783PQ *v1;
    M783PQ *v2;

    fn_1_1AAC0((M783TREE *)self, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->cap = 0;
    v2->count = 0;
    v2->data = 0;
    fn_1_1DA30((M783PQ *)h->queue, &t2, &vec);
    fn_1_1CFAC(&vec, 0);
    lbl_1_bss_180 = h;
    h->frame = 0;
    h->time = lbl_1_rodata_930;
    return h;
}

/* Queue holders: the queue sits at +0 and is destroyed through nested null checks. */
void *fn_1_18A5C(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_1CFAC(thisP, 0);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_18AC4(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_1CFAC(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_18B24(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1CFAC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Listener map dtor (tree erase of the hub map). */
EVMAP *fn_1_18B7C(EVMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            EVNODE **r = &m->root;
            EVNODE **r1 = r;

            if (*r1 != 0) {
                EVNODE **q = &m->root;
                EVNODE **q1 = q;

                fn_1_1A18C(m, *q1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Event hub dtor: clears the singleton, drops the delayed queue and the listener map. */
M783EVHUB *fn_1_18C00(M783EVHUB *h, s16 del)
{
    if (h != 0) {
        lbl_1_bss_180 = 0;
        if ((M783PQ *)h->queue != 0) {
            if ((M783PQ *)h->queue != 0) {
                if ((M783PQ *)h->queue != 0) {
                    fn_1_1CFAC((M783PQ *)h->queue, 0);
                }
            }
        }
        if (h != 0) {
            if (h != 0) {
                EVNODE **r = &h->map.root;
                EVNODE **r1 = r;

                if (*r1 != 0) {
                    EVNODE **q = &h->map.root;
                    EVNODE **q1 = q;

                    fn_1_1A18C((EVMAP *)h, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(h);
        }
    }
    return h;
}

/* Listener set holder (set at +4) dtor. */
EVPAIR *fn_1_18F0C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1AB00((M783TREE *)&p->set, (M783TNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Calls every listener set of a map with the same functor argument. */
void fn_1_18FA0(EVMAP *m, M783FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;

    bp = &m->begin;
    b0 = *bp;
    b = b0;
    it = b;
    e0 = (EVNODE *)&m->root;
    e2 = e0;
    e1 = e2;
    end = e1;
    while (it != end) {
        EVPAIR *pr = &it->pair;
        s = &pr->set;

        fn_1_19F2C(s, &f);
        fn_1_1A0D4(&it);
    }
}

/* Posts an event given as a message block: delayed when delay > 0, else delivered now. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_194E0 {
extern "C" void fn_1_1A0D4(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_194A0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_13E8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1D99C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_180;
extern "C" const f32 lbl_1_rodata_930;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1A0D4(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_19FC8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_19FC8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_194A0), packet));
            return;
        }
    }
    printf(lbl_1_data_13E8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_180; }
extern "C" void fn_1_194E0(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_930) {
            fn_1_1D99C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_930) {
            fn_1_1D99C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
/* Posts an event: delayed when delay > 0, else delivered to every listener now. */
extern "C" void fn_1_19B7C(s32 channel, u32 value, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    sendEvent(packet, delay);
}
/* Posts an event with a payload pointer: delayed when delay > 0, else delivered now. */
extern "C" void fn_1_198B8(s32 channel, u32 value, void *context, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    packet.context = context;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

EVMAP *fn_1_19E34(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **r = &m->root;
        EVNODE **r1 = r;

        if (*r1 != 0) {
            EVNODE **q = &m->root;
            EVNODE **q1 = q;

            fn_1_1A18C(m, *q1);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

M783TREE *fn_1_19EB0(M783TREE *m, s16 del)
{
    if (m != 0) {
        M783TNODE **r = &m->root;
        M783TNODE **r1 = r;

        if (*r1 != 0) {
            M783TNODE **q = &m->root;
            M783TNODE **q1 = q;

            fn_1_1AB00(m, *q1);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void *fn_1_1CCD8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M783FUNCTOR *fn_1_1CD34(M783FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_1430;
        if (del > 0) {
            OpDelete(f);
        }
    }
    return f;
}

/* ===== Registry dispatch (type lists), tree and list holder dtors ===== */

/* Runs the pre hook of an object type, then the per-object callback over its list, then the post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E5B8 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1F288(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1F01C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1F288(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1F01C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" s32 fn_1_1EB70(s32 category);
extern "C" void fn_1_1E584(GameObject *object);
extern "C" void fn_1_203FC(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1E5B8(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1EB70(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_203FC(entry.second, fn_1_1E584);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Registry list callback: calls slot 3 of the object's vtable. */
#pragma cplusplus on
class M783ObjV {
public:
    void *link[2];
    virtual ~M783ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1E584(void *volatile obj)
{
    ((M783ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on

/* Number of objects registered under a type key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1EB70 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1EF10(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1EF10(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_2C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_2C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline GameObjectGroup *findGameObjectGroup(s32 category)
{
    GameObjectManager *manager = GameObjectManager::instance();
    __iterator position = manager->groups.find(category);
    if (position == manager->groups.end()) {
        return 0;
    }
    return __group_of(position).second;
}
extern "C" s32 fn_1_1EB70(s32 category)
{
    GameObjectGroup *group = findGameObjectGroup(category);
    if (group == 0) {
        return 0;
    }
    return group->size();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Registry lookup: the list head registered under a type key, or NULL. */
void *fn_1_1EAE4(s32 volatile key)
{
    M783REG *reg;
    M783TPAIR *pr;
    M783TNODE *e1;
    M783REG *a;
    M783REG *b;
    M783TNODE *e0;
    M783TNODE *volatile it;
    M783TNODE *tmp;
    M783TNODE *volatile end;

    a = (M783REG *)lbl_1_bss_2C;
    b = a;
    reg = b;
    fn_1_1EF10(&tmp, &reg->types, (s32 *)&key);
    it = tmp;
    e0 = (M783TNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pr = &it->pair;
    return pr->val;
}

M783TREE *fn_1_1E1EC(M783TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            M783TNODE **r = &m->root;
            M783TNODE **r1 = r;

            if (*r1 != 0) {
                M783TNODE **q = &m->root;
                M783TNODE **q1 = q;

                fn_1_1F994(m, *q1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

M783TREE *fn_1_1ED94(M783TREE *m, s16 del)
{
    if (m != 0) {
        M783TNODE **r = &m->root;
        M783TNODE **r1 = r;

        if (*r1 != 0) {
            M783TNODE **q = &m->root;
            M783TNODE **q1 = q;

            fn_1_1F994(m, *q1);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

M783TREE *fn_1_1EE10(M783TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            M783TNODE **r = &m->root;
            M783TNODE **r1 = r;

            if (*r1 != 0) {
                M783TNODE **q = &m->root;
                M783TNODE **q1 = q;

                fn_1_1F394(m, *q1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

M783TREE *fn_1_1EE94(M783TREE *m, s16 del)
{
    if (m != 0) {
        M783TNODE **r = &m->root;
        M783TNODE **r1 = r;

        if (*r1 != 0) {
            M783TNODE **q = &m->root;
            M783TNODE **q1 = q;

            fn_1_1F394(m, *q1);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void *fn_1_1E09C(LNODE *n, s16 del)
{
    if (n != 0) {
        fn_1_206C4(n, 0);
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}

void *fn_1_204EC(LNODE *n, s16 del)
{
    if (n != 0) {
        fn_1_206C4(n, 0);
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}

void *fn_1_203A0(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Moves every node of a list onto a temporary list, then re-inserts each node and calls fn on it. */
#pragma dont_inline off
#pragma dont_inline on
void fn_1_203FC(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_206B8((void **)t);
        fn_1_207AC(list, &tmp);
        goto check;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_20728(n);
        fn_1_2077C(n, list);
        fn(n);
    }
    check:
        e2 = 0;
        if (tmp.next == &tmp && tmp.next == tmp.prev) {
            e2 = 1;
        }
        if (e2 == 0) {
            goto body;
        }
        fn_1_206C4(&tmp, 0);
    }
}
#pragma dont_inline off

/* Moves all nodes of `list` in front of `other`; list becomes empty. */
void fn_1_207AC(LNODE *list, LNODE *other)
{
    u8 e = 0;

    if (list->next == list && list->next == list->prev) {
        e = 1;
    }
    if (e == 0) {
        LNODE *o = other;
        LNODE *first = list->next;
        LNODE *last = list->prev;

        list->next = list;
        list->prev = list;
        first->prev = o->prev;
        last->next = o;
        o->prev->next = first;
        o->prev = last;
    }
}

/* Unlinks a node from its list and makes it a single-node list. */
void fn_1_20728(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}
#pragma dont_inline on

/* List insert after `pos`. */
void fn_1_2074C(LNODE *thisP, LNODE *pos)
{
    LNODE *p = pos;

    thisP->prev = p;
    thisP->next = p->next;
    p->next->prev = thisP;
    p->next = thisP;
}

/* ===== Job r1p11: model record wrapper (rest) ===== */
#pragma dont_inline on
extern f64 lbl_1_rodata_A60;

/* Round time constants. */
void fn_1_21B4C(void)
{
    lbl_1_bss_188 = SecToFrames(2);
    lbl_1_bss_18C = (s32)SecToFramesF(lbl_1_rodata_A60);
    lbl_1_bss_190 = (s32)SecToFramesF(lbl_1_rodata_A60);
}

#pragma dont_inline off
/* Applies the default attributes (bss_198 / bss_199 flags) to a new model. */
void fn_1_21BD0(M783MODELREC *thisP)
{
    if (lbl_1_bss_198 != 0) {
        fn_1_22194(thisP, 0x4000);
    }
    if (lbl_1_bss_199[0] != 0) {
        fn_1_22194(thisP, 0x40000040);
        fn_1_22194(thisP, 0x40000001);
    }
}

M783MODELREC *fn_1_21C4C(M783MODELREC *thisP, void *volatile data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_21BD0(thisP);
    return thisP;
}

/* Layer index to attribute bit. */
s32 fn_1_21E68(s32 kind)
{
    s32 flag = 0;

    switch (kind) {
        case 0:
            flag = 1;
            break;
        case 1:
            flag = 2;
            break;
        case 2:
            flag = 4;
            break;
        case 3:
            flag = 8;
            break;
        case 4:
            flag = 0x10;
            break;
    }
    return flag;
}

/* Copy constructor: link to the source model. */
M783MODELREC *fn_1_21FE8(M783MODELREC *thisP, M783MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_21BD0(thisP);
    return thisP;
}

M783MODELREC *fn_1_22098(M783MODELREC *thisP, M783MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_21BD0(thisP);
    return thisP;
}

#pragma dont_inline on
u32 fn_1_22204(M783MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_22238(M783MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_22344(M783MODELREC *thisP, Vec *v)
{
    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_2238C(M783MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

f32 fn_1_22424(M783MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_22460(M783MODELREC *thisP, Vec *v)
{
    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_224F0(M783MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

u8 fn_1_22598(M783MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_225E4(M783MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_22690(M783MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

Mtx *fn_1_226F4(M783MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_22714(M783MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);
}

void fn_1_2277C(M783MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

void *fn_1_227C0(M783MODELREC *thisP, const char *name)
{
    void *obj = Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_2280C(M783MODELREC *thisP, M783VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&out->data;
            void **endp = (void **)*pd + out->count;

            fn_1_1538((M783INTVEC *)out, (s32 *)endp, 1, (s32 *)((void **)obj));
            i++;
            obj += 1;
        }
    }
}

/* Same list minus every name in `names`. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22A70 {
struct HSF_OBJECT {
    char *name;
    u8 pad4[0x140];
};
struct HSF_DATA {
    u8 pad0[0x4C];
    HSF_OBJECT *object;
    u8 pad50[0x1C];
    s16 objectNum;
};
struct HU3D_MODEL {
    u8 pad0[0xC4];
    HSF_DATA *hsf;
    u8 padC8[0x6C];
};
extern "C" HU3D_MODEL *Hu3DData;
extern "C" int strcmp(const char *a, const char *b);
template <class T> struct PointerList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    u32 size() const { return count; }
    bool empty() const { return count == 0; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &operator[](u32 index) { return storage_ref()[index]; }
    void clear() { count = 0; }
    void push_back(const T &value);
};
typedef PointerList<u32> WordList;
extern "C" void fn_1_1538(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_CD14(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_1538(this, end(), 1, value); }
struct NameList {
    WordList words;
    typedef char **iterator;
    iterator begin() { return reinterpret_cast<iterator>(words.begin()); }
    iterator end() { return reinterpret_cast<iterator>(words.end()); }
    u32 size() const { return words.size(); }
    bool empty() const { return words.empty(); }
    char *&operator[](u32 index) { return reinterpret_cast<char *&>(words[index]); }
    void clear() { words.clear(); }
    void push_back(char *const &name)
    {
        const u32 &word = reinterpret_cast<const u32 &>(name);
        fn_1_1538(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_CD14(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_22A70(s16 *model, NameList *found, NameList *names)
{
    u32 n;
    found->clear();
    if (*model >= 0) {
        HSF_DATA *hsf = Hu3DData[*model].hsf;
        s32 i;
        HSF_OBJECT *object = hsf->object;
        for (i = 0; i < hsf->objectNum; i++, object++) {
            found->push_back(object->name);
        }
    }
    if (!found->empty() && !names->empty()) {
        for (n = 0; n < names->size(); n++) {
            for (NameList::iterator it = found->begin(); it != found->end(); ++it) {
                if (strcmp((*names)[n], *it) == 0) {
                    it = found->erase(it) - 1;
                }
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_228B8(M783MODELREC *thisP, M783VEC *out, char *name)
{
    M783VEC tmp;
    M783VEC *a = &tmp;
    M783VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_9370(b, 1, (s32 *)&name);
    fn_1_22A70(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

void *fn_1_22950(M783VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = (s32 **)&thisP->data;

                if (*p != 0) {
                    s32 **q = (s32 **)&thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_229E4(M783VEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = (s32 **)&thisP->data;

            if (*p != 0) {
                s32 **q = (s32 **)&thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p11: model record wrapper (shadow, object flags, motion), RNG seeding ===== */
extern f32 lbl_1_rodata_A74;
extern f64 lbl_1_rodata_A78;
extern f32 lbl_1_rodata_A80;

void fn_1_22BEC(M783MODELREC *thisP)
{
    Hu3DModelShadowSet(thisP->model);
}

/* Object flags live in the const data (+8) of the HSF object. */
void fn_1_22C1C(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_22C80(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_22CE4(M783MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_22D14(M783MODELREC *thisP)
{
    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_22D44(M783MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_22D7C(M783MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_22DAC(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_22E70(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* Hide an object: flag 0x400 and zero scale. */
void fn_1_22ED0(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags |= 0x400;
    t = &obj->mesh.base;
    t->scale.x = lbl_1_rodata_A70;
    t->scale.y = lbl_1_rodata_A70;
    t->scale.z = lbl_1_rodata_A70;
}

/* Show an object: clear flag 0x400 and unit scale. */
void fn_1_22F64(M783MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags &= ~0x400;
    t = &obj->mesh.base;
    t->scale.x = lbl_1_rodata_A74;
    t->scale.y = lbl_1_rodata_A74;
    t->scale.z = lbl_1_rodata_A74;
}

void fn_1_23080(M783MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_230B8(M783MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_230F0(M783MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_231EC(M783MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_23220(M783MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_23288(M783MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_232BC(M783MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

void fn_1_233F8(M783MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = lbl_1_rodata_A78 * (lbl_1_rodata_A80 * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->model;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}

/* True when the shape motion is done (or none is set). */
s32 fn_1_23500(M783MODELREC *thisP)
{
    u32 attr;
    f32 mx;
    f32 t0;
    f32 t;
    f32 mx0;

    if (Hu3DMotionShapeIDGet((s16)thisP->model) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)thisP->model) & ~0x40000000;
    if (attr & 0x40000040) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)thisP->model);
    t = t0;
    if (attr & 0x40000100) {
        return t <= lbl_1_rodata_A70;
    }
    mx0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
    mx = mx0;
    return t >= mx;
}

u8 fn_1_23628(M783MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_2369C(M783MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_236CC(M783MODELREC *thisP, char *objName, u32 forceAttr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, forceAttr);
}

void fn_1_2370C(M783MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_2374C(M783MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* Moves another model onto the position of an object of this model. */
void fn_1_2377C(M783MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

/* init_by_array. */
void fn_1_2386C(M783MT *r, u32 *key, u32 len)
{
    u32 i;
    u32 j;
    u32 k;

    r->mt[0] = 19650218;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
    i = 1;
    j = 0;
    k = 624 > len ? 624 : len;
    for (; k != 0; k--) {
        r->mt[i] = ((r->mt[i] ^ (1664525U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) + key[j]) + j;
        i++;
        j++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
        if (j >= len) {
            j = 0;
        }
    }
    for (k = 623; k != 0; k--) {
        r->mt[i] = (r->mt[i] ^ (1566083941U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) - i;
        i++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
    }
    r->mt[0] = 0x80000000;
}

/* ===== Job r1p11: list sort glue, shell helpers ===== */

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M783Lsn_s {
    struct M783Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_20834(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_208EC(cmp, (LSN *)thisP->next);
        thisP->next = (LNODE *)n;
        p = thisP;
        while (n != 0) {
            ((LNODE *)n)->prev = p;
            p = (LNODE *)n;
            n = n->next;
        }
        thisP->prev = p;
        p->next = thisP;
    }
}

/* Splits the chain in half: returns the second half and terminates the first. */
LSN *fn_1_20F94(LSN *a)
{
    LSN *fast = a->next;

    if (fast != 0) {
        fast = fast->next;
    }
    while (fast != 0) {
        a = a->next;
        fast = fast->next;
        if (fast != 0) {
            fast = fast->next;
        }
    }
    fast = a->next;
    a->next = NULL;
    return fast;
}

#pragma dont_inline reset
/* Merge sort of a next chain. */
LSN * fn_1_208EC(LSNCMP cmp, LSN *head)
{
    LSN *first;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) { // the original downcasts the link base here
        return head;
    }
    first = head;
    second = (LSN *)fn_1_20F94((struct M783Lsn_s *)first);
    first = fn_1_208EC(cmp, first);
    second = fn_1_208EC(cmp, second);
    return fn_1_20FE8(cmp, first, second);
}
#pragma dont_inline on

/* Merges two sorted chains. */
LSN *fn_1_20FE8(LSNCMP volatile cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head;
    LSN **tail = &head.next;

    while (a != 0 && b != 0) {
        if (cmp(a, b) != 0) {
            *tail = a;
            tail = &a->next;
            a = a->next;
        } else {
            *tail = b;
            tail = &b->next;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head.next;
}

/* Shell start for actor minigames: the object manager comes from MgActorObjectSetup. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_212A4(GAMESHELL *volatile shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off
#pragma dont_inline on

#pragma dont_inline off
/* True when the player is in the shell winner list. */
s32 fn_1_215A0(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}

/* Shows the record message (not in battle minigames). */
void fn_1_21930(s32 volatile record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = ShellInst;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

#pragma dont_inline on
/* Shell dtor: clears the singleton. */
void *fn_1_21AF0(void *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p12: plane from a triangle, pad readers, rumble, RNG wrappers ===== */
#pragma dont_inline on

extern u32 lbl_1_rodata_B30[4];
extern f32 lbl_1_rodata_B40;

/* Plane through three points: normal = (a - b) x (b - c). */
void fn_1_247F8(M783PLANE *pl, Vec *a, Vec *b, Vec *volatile c)
{
    Vec ab;
    Vec bc;

    PSVECSubtract(a, b, &ab);
    PSVECSubtract(b, c, &bc);
    PSVECCrossProduct(&ab, &bc, &pl->n);
    fn_1_2487C(pl, &pl->n, a);
}

/* Pad index of a character's slot (-1 for COM). */
s32 fn_1_249A0(M783CHR *p)
{
    s32 pad;

    if ((u8)fn_1_24A40(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[p->slot].padNo;
    }
    return pad;
}

/* Group of a character's slot. */
s32 fn_1_24A24(M783CHR *p)
{
    return GwPlayerConf[p->slot].grp;
}

/* Rumble request (type 0..2) for player *self, only when rumble is enabled. */
void fn_1_24A88(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_15A0 != 0) {
        player = *self;
        if (player >= 0) {
            switch (type) {
            case 0:
                omVibrate(player, time, 4, 4);
                break;
            case 1:
                omVibrate(player, time, 7, 3);
                break;
            case 2:
                omVibrate(player, time, 20, 0);
                return;
            }
        }
    }
}

/* True when every human player's pad is unplugged or rumbling. */
s32 fn_1_24B58(void)
{
    M783S16VEC v;
    M783S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    s32 ok2;
    M783S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s16 pad;
    s32 t;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_3FC4(pv2, 4, (u16 *)lbl_1_data_15A2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_40C0(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            OpDelete(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = (s16)*pp2; // MATCH HACK
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_B30[(s16)pad]) != 0) {
            cnt++;
        }
    }
    ok2 = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return ok2;
}

/* Pad readers for a character's pad (COM / no pad reads as 0). */
#pragma dont_inline off
static s32 M783_ChrIsCom(M783CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}

static s32 M783_ChrPad(M783CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}

s32 fn_1_24D10(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtn[pad];
}

s32 fn_1_24DC0(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnDown[pad];
}

s32 fn_1_24E70(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

f32 fn_1_24F20(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = lbl_1_rodata_B40;
    } else {
        v = HuPadStkXf[pad];
    }
    return v;
}

f32 fn_1_24FE8(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = lbl_1_rodata_B40;
    } else {
        v = HuPadStkYf[pad];
    }
    return v;
}

f32 fn_1_250B0(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = lbl_1_rodata_B40;
    } else {
        v = HuPadSubStkXf[pad];
    }
    return v;
}

f32 fn_1_25178(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = lbl_1_rodata_B40;
    } else {
        v = HuPadSubStkYf[pad];
    }
    return v;
}

f32 fn_1_25240(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = lbl_1_rodata_B40;
    } else {
        v = HuPadTrigLf[pad];
    }
    return v;
}

f32 fn_1_25308(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = lbl_1_rodata_B40;
    } else {
        v = HuPadTrigRf[pad];
    }
    return v;
}

s32 fn_1_253D0(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStk[pad];
}

s32 fn_1_2547C(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

s32 fn_1_25528(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

s32 fn_1_255D4(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_25680(M783CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}
#pragma dont_inline on

/* Character number's height of a character's slot. */
f32 fn_1_2572C(s32 *o)
{
    s32 ch = GwPlayerConf[*o].charNo;

    return CharModelHeightGet(ch);
}

/* Random 31-bit value from the game RNG. */
s32 fn_1_257BC(void)
{
    return fn_1_23BBC(lbl_1_bss_1A0);
}

/* Random float with 23 bits from the game RNG. */
f32 fn_1_25840(void)
{
    return fn_1_24628((M783MT *)lbl_1_bss_1A0);
}

/* Reseeds the game RNG with a fixed seed. */
void fn_1_258F0(void)
{
    fn_1_237F8((M783MT *)lbl_1_bss_1A0, 5489);
}

/* ===== Job r1p12: sprite cache preload, registry ctor, view object ctor ===== */
#pragma dont_inline on
extern s32 lbl_1_rodata_180[4];

/* Same as fn_1_131B8: creates the sprite cache when it does not exist yet. */
void fn_1_13418(void)
{
    M783TREE *self;
    M783TREE *n;
    M783TREE *res;
    M783TREE *base;
    M783TREE *m;
    u8 cmp[2];

    m = lbl_1_bss_160;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_160 = self;
            base = self;
            fn_1_13F64(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

/* Loads and locks the sprites of a list of data numbers into the cache (skips the ones already cached). */
void fn_1_13534(s32 *ids, s32 volatile count)
{
    s32 *end = ids + count;

    while (ids != end) {
        M783TIT e;
        M783TIT it;
        M783TIT cur;
        s32 k;
        M783TREE *m;
        M783TREE *m3;
        M783TREE *m2;
        M783TREE *em;
        M783TNODE **er2;
        M783TREE *a;
        M783TREE *b;
        M783TNODE **er;
        M783TPAIR *pp;

        k = *ids++;
        a = lbl_1_bss_160;
        b = a;
        m = b;
        m2 = m;
        fn_1_139EC(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (M783TNODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;

            (void)pp;
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = (ANIMDATA **)&fn_1_138C4(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

/* Tree constructors (map with an empty root; the begin pointer points at the header). */
void fn_1_1F954(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}

void fn_1_1FF54(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Registry ctor (singleton bss_2C): three empty maps, object type -> list head, pre hooks, post hooks. */
void *fn_1_1E160(M783REG *thisP)
{
    M783REG *self;
    M783TREE *pre;
    M783TREE *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_2C = (u32)thisP;
    self = thisP;
    fn_1_1F954(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1FF54(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1FF54(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

/* View object ctor (singleton bss_40): makes sure the sprite cache exists and preloads the 4 sprites in rodata_180. */
void *fn_1_2648(void *thisP)
{
    lbl_1_bss_40[0] = (u32)thisP;
    fn_1_13418();
    fn_1_13534(lbl_1_rodata_180, 4);
    return thisP;
}

/* ===== Job r1p12: shell base ctor, hub owner ctor, game object ctor ===== */
#pragma dont_inline on
extern void ThreadBaseNop(void);
extern void *fn_1_26954(void *thread, u32 stackSize);
extern void *fn_1_26FFC(void *timer, s32 kind);
extern void fn_1_270E8(void *timer, s32 maxTime, s32 endTime, s32 recordTime);

/* Base shell ctor: registers the singleton, base vtable, empty winner list. */
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    ShellInst = thisP;
    thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_1538;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

/* Hub owner ctor (singleton bss_34): builds the event hub (bss_180) with its listener map and delayed queue. */
void *fn_1_19030(void *self)
{
    M783EVHUB *hub;

    lbl_1_bss_34 = (u32)self;
    hub = OpNew(sizeof(M783EVHUB));
    if (hub != 0) {
        M783EVHUB *h = hub;
        M783PQ vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M783EVHUB *h3;
        M783EVHUB *h2;
        M783PQ *v;
        M783PQ *v2;

        h2 = h;
        fn_1_1AAC0((M783TREE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->cap = 0;
        v2->count = 0;
        v2->data = 0;
        fn_1_1DA30((M783PQ *)h->queue, &t2, &vec);
        fn_1_1CFAC(&vec, 0);
        lbl_1_bss_180 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_930;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Game object ctor: shell, thread (0x8000 byte stack), event sub-object and the data holder. */
M783GAME *fn_1_2804(M783GAME *thisP)
{
    u8 *holder;
    M783GAMEDATA *holder2;
    u8 *holder4;
    u8 *holder3;

    GameShell_ctor(&thisP->shell);
    fn_1_26954(thisP->thread, 0x8000);
    fn_1_1975C((M783FUNCTOR *)&thisP->eventVtbl);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_F8;
    *(void **)thisP->thread = lbl_1_data_F8 + 0x18;
    thisP->eventVtbl = lbl_1_data_F8 + 0x28;
    holder = OpNew(0x48);
    if (holder != 0) {
        fn_1_19030(holder2 = (M783GAMEDATA *)holder);
        fn_1_1E160((M783REG *)holder2->sub);
        holder2->timerTime = lbl_1_bss_54 - lbl_1_bss_58;
        fn_1_26FFC(holder2->timer, 0);
        fn_1_2648(holder2->view);
        holder2->unk40 = 0;
        holder2->won = 0;
        fn_1_270E8(holder2->timer, lbl_1_bss_58, 0, 0);
        holder3 = (u8 *)holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->data = holder4;
    fn_1_19864(&thisP->eventVtbl, 0);
    fn_1_19864(&thisP->eventVtbl, 1);
    return thisP;
}

/* ===== Job r1s6: char motion cache vector insert ===== */
#define M783_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
    do {                                               \
        ta = (P);                                      \
        tb = ta;                                       \
        if (tb != 0) {                                 \
            R = tb;                                    \
            R->key = (S)->key;                         \
            R->mot = (S)->mot;                         \
            tc = R;                                    \
            td = tc;                                   \
            tb = td;                                   \
        }                                              \
    } while (0)

/* vector<M783MOTENT>::insert(pos, n, value) from the MSL headers. */
/* vector<M783MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_181B4(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val)
{
    M783MOTENT *val2;
    M783MOTENT *end;
    M783MOTENT *p;
    M783MOTENT *p1;
    M783MOTENT *q1;
    M783MOTENT *q2;
    M783MOTENT *pf;
    M783MOTENT *r19;
    M783MOTENT *r18;
    M783MOTENT *r17;
    M783MOTENT *q;
    M783CHARMOTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M783MOTENT *volatile pe;
    volatile u32 newCount;
    M783MOTENT *volatile oldEnd;
    volatile u32 kk;
    M783CHARMOTVEC *volatile vp;
    M783CHARMOTVEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M783MOTENT *volatile bs;
    M783MOTENT *volatile bd;


    M783MOTENT *volatile rl1;
    M783MOTENT *volatile rl2;
    M783MOTENT *volatile rl3;
    void *volatile dl;
    M783MOTENT *volatile t_c0;
    M783MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M783CHARMOTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M783CHARMOTVEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M783MOTENT *volatile t_90;
    M783MOTENT *volatile t_8c;
    M783MOTENT *volatile t_88;
    M783MOTENT *volatile t_84;
    M783MOTENT *volatile t_80;
    M783MOTENT *volatile t_7c;
    M783MOTENT *volatile t_78;
    M783MOTENT *volatile t_74;
    M783MOTENT *volatile t_70;
    M783MOTENT *volatile t_6c;
    M783MOTENT *volatile t_68;
    M783MOTENT *volatile t_64;
    M783MOTENT *volatile t_60;
    M783CHARMOTVEC *volatile t_5c;
    M783CHARMOTVEC *volatile t_58;
    M783CHARMOTVEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M783MOTENT *volatile t_44;
    void **volatile t_40;
    M783MOTENT *volatile t_3c;
    M783MOTENT *volatile t_38;
    M783MOTENT *volatile t_34;
    M783MOTENT *volatile t_30;
    M783MOTENT *volatile t_2c;
    M783MOTENT *volatile t_28;
    M783MOTENT *volatile t_24;
    M783MOTENT *volatile t_20;
    M783MOTENT *volatile t_1c;
    M783MOTENT *volatile t_18;
    M783MOTENT *volatile t_14;
    M783MOTENT *volatile t_10;
    M783MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_13AC);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M783MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M783_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M783_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M783_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
                q2++;
                pe++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            bd = end;
            bs = pos + (after - n);
            while (bs > pos) {
                t_bc = bs = bs - 1;
                t_c0 = bd = bd - 1;
                t_c0->key = t_bc->key;
                t_c0->mot = t_bc->mot;
            }
        }
        kk = n;
        pf = pos;
        while (kk != 0) {
            pf->key = val2->key;
            pf->mot = val2->mot;
            pf++;
            kk--;
        }
    } else {
        t_5c = v;
        vp = t_5c;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        t_58 = v;
        if ((u32)t_58->unk0 != 0) {
            t_54 = v;
            t_50 = t_54->unk0;
        } else {
            t_50 = 1;
        }
        cap = t_50;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tp = &tmp;
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_13C9);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = tmp.data;
        t_48 = &v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M783MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M783_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M783_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M783_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
            q++;
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw_b0 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw_b0;
            sw_b8 = tmp.data;
            tmp.data = v->data;
            v->data = sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_18878(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline on
