/* selmenuDll: debug menu that lists minigames, boards and modes (SELMENU2), with character,
 * player and 3D sound setup screens. MP7 evolved from the MP6 selmenuDll. */
#include "dolphin.h"
#include "math.h"
#include "game/object.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/audio.h"
#include "game/frand.h"
#include "game/pad.h"
#include "game/flag.h"
#include "game/wipe.h"
#include "game/printfunc.h"
#include "game/objdll.h"
#include "game/armem.h"
#include "game/memory.h"
#include "game/mgdata.h"
#include "game/misc.h"
#include "game/gamemes.h"
#include "msm.h"

/* game/charman.h is not included, as in the original: CharMotionAMemPGet, CharMotionInit and
 * CharDataClose are called without a prototype. */
#ifdef TARGET_PC
#include "game/charman.h"
#endif

/* One list row; the table is 14 pages of 10 rows. size 0xC. */
typedef struct {
    /* 0x0 */ u16 on; /* TRUE: row can be chosen; FALSE: shown dimmed */
    /* 0x4 */ char *name;
    /* 0x8 */ OMOVL ovl; /* overlay called when chosen (minigame ovl ids go through MgNoGet) */
} SMEntry;

/* Prefix of the msm SE record read by SMSound3DInit (opaque in msm.h). */
typedef struct {
    /* 0x0 */ u8 unk0[0xC];
    /* 0xC */ s8 emiComp; /* emiComp value of the SE */
} SMSeInfo;

#define FONT_COLOR_DARK_GREEN 4
#define FONT_COLOR_GREEN 12
#define FONT_COLOR_CYAN 13

#define SM_PAGE_MAX 14
#define SM_PAGE_ROWS 10
#define SM_CHAR_MAX 12
#define SM_PLAYER_MAX 8

/* Bits of smPadDStk, smPadDStkDown and the per-pad arrays. */
#define SM_KEY_UP (1 << 0)
#define SM_KEY_DOWN (1 << 1)
#define SM_KEY_LEFT (1 << 2)
#define SM_KEY_RIGHT (1 << 3)

/* .data 0x0..0x84 holds the twelve character name literals ("Mario" .. "Karon"), 0x84..0x914 the
 * page row names. */

/* .data 0x54: character names shown on the character select screen, by charNo */
static char *smCharNameTbl[SM_CHAR_MAX] = { "Mario", "Luigi", "Peach", "Yoshi", "Wario", "Daisy",
    "Waluigi", "Kinopio", "Teresa", "Kinopiko", "Catherine", "Karon" };

/* .data 0x914: the page table, 140 rows (SM_PAGE_MAX * SM_PAGE_ROWS). Row index is
 * page * 10 + cursor. Rows 0..~100 are minigames, then boards, modes and tools. */
static SMEntry smPageData[SM_PAGE_MAX * SM_PAGE_ROWS] = {
    { TRUE, "701:HOSIKUZU ATSUME", 7 },
    { TRUE, "702:SUICHU BATTLE", 8 },
    { TRUE, "703:BELCON JUMP", 9 },
    { TRUE, "704:TOWER NOBORI KYOUSOU", 10 },
    { TRUE, "705:TATAITE COIN DICE", 11 },
    { TRUE, "706:SNOWBOU DOWNHILL", 12 },
    { TRUE, "707:PON PON FRUIT", 13 },
    { TRUE, "708:PARA2 STOP", 14 },
    { TRUE, "709:KIMODAMESHI", 15 },
    { TRUE, "710:ATSUMETE HACHIMITSU", 16 },
    { TRUE, "711:SORANOMATO RACE", 17 },
    { TRUE, "712:SANBO OTOSHI", 18 },
    { TRUE, "713:DOSSUN SWITCH", 19 },
    { TRUE, "714:BAGGY RACE", 20 },
    { TRUE, "715:M:MIC DE FU-FU-", 21 },
    { TRUE, "716:M:MIC DE STOP", 22 },
    { TRUE, "717:M:MIC DE MATOATE", 23 },
    { FALSE, "718:", 7 },
    { TRUE, "719:M:MIC DE GRIDRACE", 24 },
    { TRUE, "720:M:MIC DE DOSSN", 25 },
    { TRUE, "721:OTOSHITE TOGE BALL", 26 },
    { TRUE, "722:YUKIDAMA DE NERATTE", 27 },
    { TRUE, "723:KUUTYUU DE KAWASHITE", 28 },
    { TRUE, "724:DANGEROUS MACHINE", 29 },
    { TRUE, "725:1x3 WARS", 30 },
    { TRUE, "726:DOROBOU SAGASHI", 31 },
    { TRUE, "727:COIN CHALLENGE", 32 },
    { TRUE, "728:SAGASE HOUSEKI", 33 },
    { TRUE, "729:M:MIC DE HATTSYA", 34 },
    { TRUE, "730:M:MIC DE PUNCH", 35 },
    { TRUE, "731:M:MIC DE SUIZOKUKAN", 36 },
    { TRUE, "732:M:MIC DE MAMENOKI", 37 },
    { TRUE, "733:HOPPING DE SURVIVAL", 38 },
    { TRUE, "734:OHANABATAKE RACE", 39 },
    { TRUE, "735:CHANGE DA PANEL", 40 },
    { TRUE, "736:KIRIKAESHI RACE", 41 },
    { TRUE, "737:MITSUKETE PONG", 42 },
    { TRUE, "738:AIR HOCKEY", 43 },
    { TRUE, "739:YASAI SYUUKAKU", 44 },
    { TRUE, "740:HENTECO MACHINE", 45 },
    { TRUE, "741:PATA4", 46 },
    { TRUE, "742:2P DE TAMAKOROGASI", 47 },
    { TRUE, "743:MATOATE", 48 },
    { TRUE, "744:2P DE COINCATCH", 49 },
    { TRUE, "745:HIROTTE AWASETE", 50 },
    { TRUE, "746:DOKAN DE MEIRO", 51 },
    { TRUE, "747:HAMMER DE UTE", 52 },
    { TRUE, "748:HELI DE ATTACK", 53 },
    { TRUE, "749:MOGURA NO GYAKUSYUU", 54 },
    { TRUE, "750:3MAI ERANDE", 55 },
    { TRUE, "751:BOAT DE GO-GO-", 56 },
    { TRUE, "752:DANGEROUS BRIDGE", 57 },
    { TRUE, "753:KAWASHITE PUKU2", 58 },
    { TRUE, "754:KAITEN ROAD", 59 },
    { TRUE, "755:OSHITE GO", 60 },
    { TRUE, "756:HANGRIDER", 61 },
    { TRUE, "757:COUNTDOWN", 62 },
    { TRUE, "758:HIP DE TAOSE", 63 },
    { TRUE, "759:NURITSUBUSHI BATTLE", 64 },
    { TRUE, "760:IKARINO UKKIE", 65 },
    { TRUE, "761:OYOIDE SURVIVAL", 66 },
    { TRUE, "762:SUSUME ATHLETIC", 67 },
    { TRUE, "763:KOOPA A", 68 },
    { TRUE, "764:KOOPA B", 69 },
    { TRUE, "765:KOOPA C", 70 },
    { TRUE, "766:DATTSOU KOOPA 1", 71 },
    { TRUE, "767:DATTSOU KOOPA 2", 72 },
    { TRUE, "768:DATTSOU KOOPA 3", 73 },
    { TRUE, "769:DONKEY A", 74 },
    { TRUE, "770:DONKEY B", 75 },
    { TRUE, "771:DONKEY C", 76 },
    { TRUE, "772:DOKI2 DONKEY 1", 77 },
    { TRUE, "773:DOKI2 DONKEY 2", 78 },
    { TRUE, "774:DOKI2 DONKEY 3", 79 },
    { TRUE, "775:HANA-CHAN WO SUKUE!", 80 },
    { TRUE, "776:KAITEN PUZZLE", 81 },
    { TRUE, "777:8P BOAT RACE", 82 },
    { TRUE, "778:8P NAWATOBI", 83 },
    { TRUE, "779:KAWASHITE HAMMER", 84 },
    { TRUE, "780:CHICKEN RACE", 85 },
    { TRUE, "781:8P SURVIVAL", 86 },
    { TRUE, "782:AWASETE ILLUST", 87 },
    { TRUE, "783:2P HA MICHIDURE", 88 },
    { TRUE, "784:NAOSE SUIDOUKAN", 89 },
    { TRUE, "785:M:MIC NO YAKATA", 90 },
    { TRUE, "786:LAST MINIGAME", 91 },
    { FALSE, "787:", 7 },
    { TRUE, "788:M:NERAE! AKATERESA", 93 },
    { TRUE, "789:MAWASHITE BOMBHEI", 94 },
    { TRUE, "790:2P DE RELAY", 95 },
    { TRUE, "791:HAYAOSHI8", 96 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { TRUE, "***:PT BOARD 1", 122 },
    { TRUE, "***:PT BOARD 2", 123 },
    { TRUE, "***:PT BOARD 3", 124 },
    { TRUE, "***:PT BOARD 4", 125 },
    { TRUE, "***:PT BOARD 5", 126 },
    { TRUE, "***:PT BOARD 6", 127 },
    { TRUE, "***:BOARD TUTORIAL", 128 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { TRUE, "***:MGM FREEPLAY", 107 },
    { TRUE, "***:MGM KACHINUKI BATTLE", 110 },
    { TRUE, "***:MGM GACHINKO BATTLE", 108 },
    { TRUE, "***:MGM DECATHLON", 106 },
    { TRUE, "***:MGM MITUKETA KAI", 111 },
    { TRUE, "***:MGM RIVER", 112 },
    { TRUE, "***:MGM ICE BATTLE", 109 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { FALSE, "***:", 118 },
    { TRUE, "***:MD SELECT", 103 },
    { TRUE, "***:MD PARTY", 102 },
    { TRUE, "***:MD DUEL", 104 },
    { TRUE, "***:MD 8MODE", 99 },
    { TRUE, "***:MD MINIGAME", 100 },
    { TRUE, "***:MD COLLECTION", 97 },
    { TRUE, "***:MD OPTION", 101 },
    { TRUE, "***:MG INST", 6 },
    { TRUE, "***:MG RESULT-P", 115 },
    { TRUE, "***:MG RESULT-S", 116 },
    { TRUE, "***:ACTMAN CHECK", 0 },
    { TRUE, "***:MESSAGE CHECK", 105 },
    { TRUE, "***:MOTION CHECK2", 114 },
    { FALSE, "***:", 118 },
    { TRUE, "***:BOOT", 3 },
    { TRUE, "***:STAFF ROLL", 120 },
    { TRUE, "***:ENDING", 4 },
    { TRUE, "***:FILE SELECT", 5 },
    { FALSE, "***:", 118 },
    { TRUE, "***:E3 SELECT", 98 },
};

/* .data 0xFA4: cursor row recorded by SMExit (read nowhere else) */
static s16 smCursorNoSaved = -1;
/* .data 0xFA6: previous d-pad state per pad, for press edges */
static u16 smPadDStkAllPrev[4] = { 0, 0, 0, 0 };

/* .bss, listed from the highest address down (the build reverses declaration order). */
static s16 smPage;                               /* 0xD0 */
static s16 smCursorNoPrev[SM_PAGE_MAX];          /* 0xB4: remembered cursor row per page */
static OMOBJ *smMainObj;                         /* 0xB0 */
static GWPLAYERCONF smPlayerConf[SM_PLAYER_MAX]; /* 0x5E: working copy of GwPlayerConf */
static s16 smCursorNo;                           /* 0x5C: row within smPage */
static u16 smPadBtnDown;                         /* 0x5A: buttons pressed, all pads */
static u16 smPadDStk;                            /* 0x58: SM_KEY_* held */
static u16 smPadDStkDown;                        /* 0x56: SM_KEY_* pressed this frame */
static u16 smPadBtnDownAll[4];                   /* 0x4E */
static u16 smPadDStkAll[4];                      /* 0x46 */
static u16 smPadDStkDownAll[4];                  /* 0x3E */
static s16 smCharMdlId[SM_CHAR_MAX];             /* 0x26 */
static s16 smCharOnF[SM_CHAR_MAX];               /* 0xE: character already taken */
static s16 smPlayerConfEditF;                    /* 0xC */
static s16 smPlayerConfNo;                       /* 0xA */
static s16 smPlayerConfChoiceNo;                 /* 0x8 */
static s16 smEmiCompDataNo;                      /* 0x6: SE id edited on the 3D sound screen */
static s16 smEmiCompVal;                         /* 0x4 */
static s16 smSound3DNo;                          /* 0x2: selected line of the 3D sound screen */
static s16 smSound3DUnused;                      /* 0x0: never used; real name unknown */

/* Prototypes in address order. */
void ObjectSetup(void);                                          /* 0x0A0 */
void SMCopyConfig(GWPLAYERCONF *dst, GWPLAYERCONF *src); /* 0x220 */
void SMBtnRead(void);                                     /* 0x280 */
void SMPagePrint(void);                                   /* 0x5A4 */
void SMPageNoAdd(s16 num);                                /* 0x738 */
void SMCursorNoAdd(s16 num);                              /* 0x8B8 */
void SMInit(OMOBJ *obj);                                  /* 0x940 */
void SMMain(OMOBJ *obj);                                  /* 0xDB8 */
u8 SMMgTypeGet(int pos);                                  /* 0x1A74 */
void SMGroupSet(int pos);                                 /* 0x1B78 */
void SMCharMdlKill(void);                                 /* 0x1E04 */
void SMCharComSet(void);                                  /* 0x1E54 */
void SMCharSelInit(OMOBJ *obj);                           /* 0x2090 */
void SMCharSelMain(OMOBJ *obj);                           /* 0x20D0 */
void SMExit(OMOBJ *obj);                                  /* 0x299C */
void SMPlayerConfPrint(void);                             /* 0x2C98 */
void SMPlayerConfInit(OMOBJ *obj);                        /* 0x3B48 */
void SMPlayerConfMain(OMOBJ *obj);                        /* 0x3B88 */
void SMRandMain(OMOBJ *obj);                              /* 0x46B0 */
void SMSound3DInit(OMOBJ *obj);                           /* 0x46D0 */
void SMSound3DExec(OMOBJ *obj);                           /* 0x4734 */
void SMSound3DPrint(void);                                /* 0x4F88 */
s16 SMCharNoAdd(s16 playerNo, s16 num);                   /* 0x5358 */

/* Creates the object manager, the list object (SMInit) and the idle rand object, resets the
 * board turn state and fades in. */
void ObjectSetup(void)
{
    static char *funcId = "SMOBJECTSETUP\n";
    OMOBJMAN *objman;
    int i;

    OSReport("ObjectSetup:%08x\n", ObjectSetup);
    OSReport("\n\n\n******* SMObjectSetup *********\n");
    OSReport(funcId);
    objman = omInitObjMan(50, 8192);
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].charNo >= SM_CHAR_MAX) {
            break;
        }
    }
    if (i != 4) {
        for (i = 0; i < 4; i++) {
            GwPlayerConf[i].charNo = i;
        }
    }
    smMainObj = omAddObjEx(objman, 100, 0, 0, -1, SMInit);
    omAddObjEx(objman, 100, 0, 0, -1, SMRandMain);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 5);
    GwSystem.mgPlayers = -1;
    _ClearFlag(0x10000);
    GwSystem.turnNo = 1;
    GwSystem.turnMax = 20;
    HuMemHeapDump(HuMemHeapPtrGet(HEAP_DATA), -1);
}

/* Copies all eight player configs. */
void SMCopyConfig(GWPLAYERCONF *dst, GWPLAYERCONF *src)
{
    int i;
    for (i = 0; i < SM_PLAYER_MAX; i++) {
        *dst++ = *src++;
    }
}

/* Combines the four pads into smPadDStk (held), smPadDStkDown (d-pad press edges) and
 * smPadBtnDown (buttons pressed this frame). */
void SMBtnRead(void)
{
    int i;
    smPadDStk = smPadDStkDown = smPadBtnDown = 0;
    for (i = 0; i < 4; i++) {
        smPadDStkAll[i] = smPadDStkDownAll[i] = smPadBtnDownAll[i] = 0;
        if ((HuPadDStkDown[i] | HuPadBtn[i]) & PAD_BUTTON_LEFT) {
            smPadDStkAll[i] |= SM_KEY_LEFT;
        }
        if ((HuPadDStkDown[i] | HuPadBtn[i]) & PAD_BUTTON_RIGHT) {
            smPadDStkAll[i] |= SM_KEY_RIGHT;
        }
        if ((HuPadDStkDown[i] | HuPadBtn[i]) & PAD_BUTTON_UP) {
            smPadDStkAll[i] |= SM_KEY_UP;
        }
        if ((HuPadDStkDown[i] | HuPadBtn[i]) & PAD_BUTTON_DOWN) {
            smPadDStkAll[i] |= SM_KEY_DOWN;
        }
        smPadBtnDownAll[i] |= HuPadBtnDown[i];
        smPadDStkDownAll[i] = (smPadDStkAll[i] ^ smPadDStkAllPrev[i]) & smPadDStkAll[i];
        smPadDStkAllPrev[i] = smPadDStkAll[i];
        smPadDStk |= smPadDStkAll[i];
        smPadDStkDown |= smPadDStkDownAll[i];
        smPadBtnDown |= smPadBtnDownAll[i];
    }
}

/* Draws "SELMENU2", the page counter and the ten rows of the current page: dimmed when
 * disabled, cyan on the cursor row, green otherwise. */
void SMPagePrint(void)
{
    int i;
    SMEntry *entry;
    fontcolor = FONT_COLOR_YELLOW;
    print8(200, 120, 2.5f, "SELMENU2");
    print8(200, 160, 2.5f, "PAGE:%d/%d", smPage + 1, SM_PAGE_MAX);
    for (i = 0; i < SM_PAGE_ROWS; i++) {
        entry = &smPageData[(smPage * SM_PAGE_ROWS) + i];
        if (entry->on == TRUE) {
            if (i == smCursorNo) {
                fontcolor = FONT_COLOR_CYAN;
            }
            else {
                fontcolor = FONT_COLOR_GREEN;
            }
        }
        else {
            fontcolor = FONT_COLOR_DARK_GREEN;
        }
        print8(100, 2.5f * ((i + 10) * 8), 2.5f, "%s", entry->name);
    }
}

/* Steps to the next page (by num, wrapping) that has an enabled row, saving the cursor row of
 * the page left and restoring the remembered row of the new one. */
void SMPageNoAdd(s16 num)
{
    s16 page;
    int i;
    u16 on;
    s16 pagePrev;
    on = FALSE;
    pagePrev = page = smPage;
    do {
        page += num;
        if (page >= SM_PAGE_MAX) {
            page = 0;
        }
        else if (page < 0) {
            page = SM_PAGE_MAX - 1;
        }
        for (i = 0; i < SM_PAGE_ROWS; i++) {
            if (smPageData[(page * SM_PAGE_ROWS) + i].on == TRUE) {
                on = TRUE;
                break;
            }
        }
    } while (!on);
    smPage = page;
    if (pagePrev == -1) {
        smCursorNo = -1;
        SMCursorNoAdd(1);
        smCursorNoPrev[smPage] = smCursorNo;
    }
    else {
        smCursorNoPrev[pagePrev] = smCursorNo;
        smCursorNo = smCursorNoPrev[smPage];
    }
}

/* Steps the cursor by num to the next enabled row of the page, wrapping. */
void SMCursorNoAdd(s16 num)
{
    s16 pos;
    pos = smCursorNo;
    do {
        pos += num;
        if (pos >= SM_PAGE_ROWS) {
            pos = 0;
        }
        else if (pos < 0) {
            pos = SM_PAGE_ROWS - 1;
        }
    } while (!smPageData[(smPage * SM_PAGE_ROWS) + pos].on);
    smCursorNo = pos;
}

/* Object func of the main object: copies GwPlayerConf into smPlayerConf, gives duplicate
 * characters a new one, seeds the per-page cursor rows, picks the first page and, when
 * coming back from a minigame (GMesOvlPrev), the row that was run last. Then runs SMMain. */
void SMInit(OMOBJ *obj)
{
    int i, j;
    int playerNum = SM_PLAYER_MAX;
    OSReport("SMinit:%08x\n", SMInit);
    omDLLDBGOut();
    Hu3DBGColorSet(0, 0, 0);
    SMCopyConfig(smPlayerConf, GwPlayerConf);
    for (i = 0; i < playerNum; i++) {
        for (j = i + 1; j < playerNum; j++) {
            if (smPlayerConf[i].charNo == smPlayerConf[j].charNo) {
                smPlayerConf[j].charNo = SMCharNoAdd(j, -1);
            }
        }
    }
    smPage = -1;
    for (i = 0; i < SM_PAGE_MAX; i++) {
        for (j = 0; j < SM_PAGE_ROWS; j++) {
            if (smPageData[(i * SM_PAGE_ROWS) + j].on == TRUE) {
                break;
            }
        }
        if (j == SM_PAGE_ROWS) {
            smCursorNoPrev[i] = -1;
        }
        else {
            smCursorNoPrev[i] = j;
        }
    }
    SMPageNoAdd(1);
    if (GMesOvlPrev != -1) {
        for (i = 0; i < SM_PAGE_MAX * SM_PAGE_ROWS; i++) {
            if (GMesOvlPrev == smPageData[i].ovl && smPageData[i].on == TRUE) {
                smPage = i / SM_PAGE_ROWS;
                smCursorNo = i % SM_PAGE_ROWS;
                smCursorNoPrev[smPage] = smCursorNo;
                break;
            }
        }
    }
    obj->objFunc = SMMain;
}

/* Per-frame list screen: up/down move the cursor, left/right the page (each calls SMGroupSet for
 * the new row). A/START copies the config to GwPlayerConf, loads the character motion data and
 * wipes out to SMExit; X, Y and Z open the character select, player config and 3D sound screens. */
void SMMain(OMOBJ *obj)
{
    int i;
    int playerNum;

    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == 8) {
        playerNum = 8;
    }
    else {
        playerNum = 4;
    }
    SMBtnRead();
    SMPagePrint();
    if (smPadDStkDown & SM_KEY_UP) {
        SMCursorNoAdd(-1);
        SMGroupSet((smPage * SM_PAGE_ROWS) + smCursorNo);
    }
    else if (smPadDStkDown & SM_KEY_DOWN) {
        SMCursorNoAdd(1);
        SMGroupSet((smPage * SM_PAGE_ROWS) + smCursorNo);
    }
    else if (smPadDStkDown & SM_KEY_LEFT) {
        SMPageNoAdd(-1);
        SMGroupSet((smPage * SM_PAGE_ROWS) + smCursorNo);
    }
    else if (smPadDStkDown & SM_KEY_RIGHT) {
        SMPageNoAdd(1);
        SMGroupSet((smPage * SM_PAGE_ROWS) + smCursorNo);
    }
    else if ((smPadBtnDown & PAD_BUTTON_A) || (smPadBtnDown & PAD_BUTTON_START)) {
        SMCharNoAdd(0, 0);
        SMCharComSet();
        SMCopyConfig(GwPlayerConf, smPlayerConf);
        OSReport("####Read to ARAM\n");
        CharDataClose(-1);
        for (i = 0; i < playerNum; i++) {
            OSReport("%d ", GwPlayerConf[i].charNo);
            GwPlayer[i].charNo = GwPlayerConf[i].charNo;
            GwPlayer[i].team = GwPlayerConf[i].grp;
            GwPlayer[i].comF = GwPlayerConf[i].iscom;
        }
        OSReport("\n");
        for (i = 0; i < playerNum; i++) {
            if (CharMotionAMemPGet(GwPlayerConf[i].charNo) == 0) {
                CharMotionInit(GwPlayerConf[i].charNo);
            }
        }
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
        obj->objFunc = SMExit;
    }
    else if (smPadBtnDown & PAD_BUTTON_X) {
        obj->objFunc = SMCharSelInit;
    }
    else if (smPadBtnDown & PAD_BUTTON_Y) {
        obj->objFunc = SMPlayerConfInit;
    }
    else if (smPadBtnDown & 0x10) {
        obj->objFunc = SMSound3DInit;
    }
}

/* Player layout code of the row's minigame: 8 for the fixed 8-player overlays, else its
 * MgDataTbl type (0xB when the overlay is not in the table). */
u8 SMMgTypeGet(int pos)
{
    int i;
    OMOVL ovl = smPageData[pos].ovl;
    if (ovl == 0x7A) {
        return 8;
    }
    if (ovl == 0x7B) {
        return 8;
    }
    if (ovl == 0x7C) {
        return 8;
    }
    if (ovl == 0x7D) {
        return 8;
    }
    if (ovl == 0x7E) {
        return 8;
    }
    if (ovl == 0x7F) {
        return 8;
    }
    if (ovl == 0x6D) {
        return 8;
    }
    for (i = 0;; i++) {
        if (ovl == MgDataTbl[i].ovl) {
            return MgDataTbl[i].type;
        }
        if (MgDataTbl[i].ovl == 0xFFFF) {
            return 0xB;
        }
    }
}

/* Sets the teams (grp) of smPlayerConf for the minigame of row pos from its player layout. */
void SMGroupSet(int pos)
{
    int i;
    int j;
    OMOVL ovl = smPageData[pos].ovl;
    for (i = 0;; i++) {
        if (ovl == MgDataTbl[i].ovl) {
            break;
        }
        if (MgDataTbl[i].ovl == 0xFFFF) {
            for (i = 0; i < 4; i++) {
                smPlayerConf[i].grp = i;
            }
            return;
        }
    }
    switch (MgDataTbl[i].type) {
        case MG_TYPE_4P:
        case MG_TYPE_BATTLE:
        case MG_TYPE_KUPA:
        case MG_TYPE_LAST:
        case MG_TYPE_KETTOU:
            for (i = 0; i < 4; i++) {
                smPlayerConf[i].grp = i;
            }
            break;

        case MG_TYPE_1VS3:
            smPlayerConf[0].grp = 0;
            for (i = 1; i < 4; i++) {
                smPlayerConf[i].grp = 1;
            }
            break;

        case MG_TYPE_2VS2:
            for (j = 0; j < 2; j++) {
                smPlayerConf[j].grp = 0;
            }
            for (j = 2; j < 4; j++) {
                smPlayerConf[j].grp = 1;
            }
            if (MgDataTbl[i].flag & 0x20) {
                for (i = 0; i < 4; i++) {
                    smPlayerConf[i].grp = i;
                }
            }
            break;

        case MG_TYPE_678:
            smPlayerConf[0].grp = 0;
            smPlayerConf[1].grp = 1;
            smPlayerConf[2].grp = 2;
            smPlayerConf[3].grp = 3;
            smPlayerConf[4].grp = 0;
            smPlayerConf[5].grp = 1;
            smPlayerConf[6].grp = 2;
            smPlayerConf[7].grp = 3;
            break;
    }
}

/* Character model and motion files by charNo, for the MP6 3D preview; not used any more. */
static int smCharFileTbl[15] = {
    0xE60000, 0xE60002, 0xE60004, 0xE60006, 0xE60008,
    0xE6000A, 0xE6000C, 0xE6000E, 0xE60010, 0xE60012,
    0xE60014, 0xE60016, 0xE60018, 0xE6001A, 0xE6001C,
};

static int smCharMotFileTbl[15] = {
    0xE60001, 0xE60003, 0xE60005, 0xE60007, 0xE60009,
    0xE6000B, 0xE6000D, 0xE6000F, 0xE60011, 0xE60013,
    0xE60015, 0xE60017, 0xE60019, 0xE6001B, 0xE6001D,
};

/* Releases the character preview models. */
void SMCharMdlKill(void)
{
    int i;
    for (i = 0; i < SM_CHAR_MAX; i++) {
        Hu3DModelKill(smCharMdlId[i]);
    }
}

/* Gives every COM slot a random character that SMCharNoAdd left free. */
void SMCharComSet(void)
{
    int i;
    int j;
    int num;
    int playerNum;
    int charNo[SM_CHAR_MAX];
    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == MG_TYPE_678) {
        playerNum = 8;
    }
    else {
        playerNum = 4;
    }
    smCharOnF[playerNum] = TRUE;
    for (i = 0; i < playerNum; i++) {
        num = 0;
        for (j = 0; j < SM_CHAR_MAX; j++) {
            if (smCharOnF[j]) {
                continue;
            }
            charNo[num++] = j;
        }
        if (smPlayerConf[i].iscom == 1) {
            smPlayerConf[i].charNo = charNo[rand8() % num];
            smCharOnF[smPlayerConf[i].charNo] = TRUE;
        }
    }
}

/* Opens the character select screen: picks the first free character for player 0 and switches
 * to SMCharSelMain. */
void SMCharSelInit(OMOBJ *obj)
{
    SMCharNoAdd(0, 0);
    obj->objFunc = SMCharSelMain;
}

/* Per-frame character select: each active slot changes character with left/right (slots 4..7
 * use the repeat bits of their pad), B returns to SMMain. Slot lines are drawn under the title. */
void SMCharSelMain(OMOBJ *obj)
{
    int i;
    int num;
    s16 port;
    s16 x;
    s16 y;

    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == 8) {
        num = 8;
    }
    else {
        num = 4;
    }
    SMBtnRead();
    for (i = 0; i < num; i++) {
        port = smPlayerConf[i].padNo;
        if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == 8) {
            if (i < 4) {
                if (smPadDStkDownAll[port] & SM_KEY_LEFT) {
                    smPlayerConf[i].charNo = SMCharNoAdd(i, -1);
                }
                if (smPadDStkDownAll[port] & SM_KEY_RIGHT) {
                    smPlayerConf[i].charNo = SMCharNoAdd(i, 1);
                }
            }
            else {
                if (HuPadBtnRep[port] & 0x800) {
                    smPlayerConf[i].charNo = SMCharNoAdd(i, -1);
                }
                if (HuPadBtnRep[port] & 0x400) {
                    smPlayerConf[i].charNo = SMCharNoAdd(i, 1);
                }
            }
            if (HuPadBtnDown[port] & 0x200) {
                obj->objFunc = SMMain;
                return;
            }
        }
        else {
            if (smPadDStkDownAll[port] & SM_KEY_LEFT) {
                smPlayerConf[port].charNo = SMCharNoAdd(i, -1);
            }
            if (smPadDStkDownAll[port] & SM_KEY_RIGHT) {
                smPlayerConf[port].charNo = SMCharNoAdd(i, 1);
            }
            if (HuPadBtnDown[port] & 0x200) {
                obj->objFunc = SMMain;
                return;
            }
        }
        fontcolor = FONT_COLOR_CYAN;
        print8(16, 40, 3.0f, "CHARACTER SELECT");
        if (smPlayerConf[i].iscom == 0) {
            x = 16;
            y = 64 + ((i * 8) * 3);
            fontcolor = FONT_COLOR_WHITE;
            print8(x, y, 3.0f, "%d:\xFD\x08%s", i, smCharNameTbl[smPlayerConf[i].charNo]);
        }
        else {
            x = 16;
            y = 64 + ((i * 8) * 3);
            fontcolor = FONT_COLOR_YELLOW;
            print8(x, y, 3.0f, "%d:\xFD\x07" "COM", i);
        }
    }
}

/* Object func after the wipe-out. */
void SMExit(OMOBJ *obj)
{
    int mg;
    if (WipeCheckEnd()) {
        return;
    }
    while (HuARDMACheck())
        ;
    mg = MgNoGet(smPageData[(smPage * SM_PAGE_ROWS) + smCursorNo].ovl);
    GwSystem.mgNo = mg;
    OSReport("mgNo=%d\n", mg);
    _ClearFlag(0x1000F);
    _ClearFlag(0x30002);
    _SetFlag(5);
    if (HuPadBtn[0] & PAD_BUTTON_A) {
        GwMgNightF = 1;
    }
    else {
        GwMgNightF = 0;
    }
    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == MG_TYPE_678) {
        GwPlayerNum = 8;
    }
    else {
        GwPlayerNum = 4;
    }
    if (mg == -1) {
        omOvlCallEx(smPageData[(smPage * SM_PAGE_ROWS) + smCursorNo].ovl, TRUE, 0, 0);
    }
    else {
        omOvlCallEx(6, TRUE, 0, 0);
    }
    GMesOvlPrev = smPageData[(smPage * SM_PAGE_ROWS) + smCursorNo].ovl;
    smCursorNoSaved = smCursorNo;
}

static char *smPlayerConfStrTbl[] = { "PLAYER:%d", " PAD%d:%s", "PADNO:%d", "  GRP:%d",
                                      "  DIF:%s" };

#define DO_HILITE(option)                                                                          \
    do {                                                                                           \
        s32 color;                                                                                 \
        if (smPlayerConfChoiceNo == option) {                                                      \
            color = fontcolor = FONT_COLOR_CYAN;                                                   \
        } else {                                                                                   \
            color = fontcolor = FONT_COLOR_GREEN;                                                  \
        }                                                                                          \
        (void) color;                                                                              \
    } while (0)

#define ROW_X (64.0f + ((i % 2) * 320))
#define ROW_PAD()                                                                                  \
    print8(ROW_X, 64.0f + yTbl[i], 2.0f, smPlayerConfStrTbl[1], smPlayerConf[i].padNo,             \
           typeStr[smPlayerConf[i].iscom])
#define ROW_PADNO() print8(ROW_X, 80.0f + yTbl[i], 2.0f, smPlayerConfStrTbl[2], smPlayerConf[i].padNo)
#define ROW_GRP() print8(ROW_X, 96.0f + yTbl[i], 2.0f, smPlayerConfStrTbl[3], smPlayerConf[i].grp)
#define ROW_DIF()                                                                                  \
    print8(ROW_X, 112.0f + yTbl[i], 2.0f, smPlayerConfStrTbl[4], diffStr[smPlayerConf[i].dif])

/* Draws the player rows (4 or 8 depending on the row's minigame layout) and highlights the
 * selected player or setting. */
void SMPlayerConfPrint(void)
{
    int i;
    int num;
    s16 x;
    s16 y;
    s16 w;
    char *typeStr[] = { "HUMAN", "COM" };
    char *diffStr[] = { "EASY", "NORMAL", "HARD", "VERYHARD" };
    s16 yTbl[8] = { 0, 0, 100, 100, 200, 200, 300, 300 };

    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == 8) {
        num = 8;
    }
    else {
        num = 4;
    }
    for (i = 0; i < num; i++) {
        w = 128;
        x = ((320 - w) / 2) + ((i % 2) * 320);
        y = 48.0f + yTbl[i];
        if (smPlayerConfEditF == 0 && smPlayerConfNo == i) {
            fontcolor = FONT_COLOR_CYAN;
        }
        else {
            fontcolor = FONT_COLOR_GREEN;
        }
        print8(x, y, 2.0f, smPlayerConfStrTbl[0], i);
        if (smPlayerConfEditF == 0) {
            fontcolor = FONT_COLOR_DARK_GREEN;
            ROW_PAD();
            ROW_PADNO();
            ROW_GRP();
            ROW_DIF();
        }
        else if (smPlayerConfEditF == 1 && smPlayerConfNo == i) {
            DO_HILITE(0);
            ROW_PAD();
            DO_HILITE(1);
            ROW_PADNO();
            DO_HILITE(2);
            ROW_GRP();
            DO_HILITE(3);
            ROW_DIF();
        }
        else {
            fontcolor = FONT_COLOR_DARK_GREEN;
            ROW_PAD();
            ROW_PADNO();
            ROW_GRP();
            ROW_DIF();
        }
    }
}

#undef DO_HILITE

/* Enters the player config screen. */
void SMPlayerConfInit(OMOBJ *obj)
{
    smPlayerConfEditF = 0;
    smPlayerConfNo = 0;
    smPlayerConfChoiceNo = 0;
    obj->objFunc = SMPlayerConfMain;
}

/* Per-frame player config screen. Non-edit: left/right switch column, up/down move the row, A
 * enters edit mode, START shuffles the teams (grp) 100 times, B or Y returns to SMMain. Edit: up/down
 * pick the field (type, pad, team, difficulty), left/right change it, A or B leaves edit mode. */
void SMPlayerConfMain(OMOBJ *obj)
{
    int playerNum;
    int offset;

    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == 8) {
        playerNum = 8;
    }
    else {
        playerNum = 4;
    }
    SMPlayerConfPrint();
    SMBtnRead();
    if (smPlayerConfEditF == 0) {
        if (smPadDStkDown & SM_KEY_LEFT) {
            offset = ((smPlayerConfNo & 1) - 1) & 1;
            smPlayerConfNo = (smPlayerConfNo & 0xFFFE) + offset;
        }
        else if (smPadDStkDown & SM_KEY_RIGHT) {
            offset = ((smPlayerConfNo & 1) + 1) & 1;
            smPlayerConfNo = (smPlayerConfNo & 0xFFFE) + offset;
        }
        else if (smPadDStkDown & SM_KEY_DOWN) {
            if ((smPlayerConfNo += 2) >= playerNum) {
                smPlayerConfNo -= playerNum;
            }
        }
        else if (smPadDStkDown & SM_KEY_UP) {
            if ((smPlayerConfNo -= 2) < 0) {
                smPlayerConfNo += playerNum;
            }
        }
        if (smPadBtnDown & PAD_BUTTON_A) {
            smPlayerConfEditF = 1;
        }
        else if ((smPadBtnDown & PAD_BUTTON_B) || (smPadBtnDown & PAD_BUTTON_Y)) {
            obj->objFunc = SMMain;
        }
        else if (smPadBtnDown & PAD_BUTTON_START) {
            int i;
            for (i = 0; i < 100; i++) {
                int order1 = frandmod(playerNum);
                int order2 = frandmod(playerNum);
                int temp = smPlayerConf[order1].grp;
                smPlayerConf[order1].grp = smPlayerConf[order2].grp;
                smPlayerConf[order2].grp = temp;
            }
        }
    }
    else {
        if (smPadDStkDown & SM_KEY_UP) {
            if (--smPlayerConfChoiceNo < 0) {
                smPlayerConfChoiceNo = 3;
            }
        }
        else if (smPadDStkDown & SM_KEY_DOWN) {
            if (++smPlayerConfChoiceNo > 3) {
                smPlayerConfChoiceNo = 0;
            }
        }
        else if (smPadDStkDown & SM_KEY_LEFT) {
            switch (smPlayerConfChoiceNo) {
                case 0:
                    smPlayerConf[smPlayerConfNo].iscom ^= 1;
                    break;
                case 1:
                    if (--smPlayerConf[smPlayerConfNo].padNo < 0) {
                        smPlayerConf[smPlayerConfNo].padNo = 3;
                    }
                    break;
                case 2:
                    if (--smPlayerConf[smPlayerConfNo].grp < 0) {
                        smPlayerConf[smPlayerConfNo].grp = 3;
                    }
                    break;
                case 3:
                    if (--smPlayerConf[smPlayerConfNo].dif < 0) {
                        smPlayerConf[smPlayerConfNo].dif = 3;
                    }
                    break;
            }
        }
        else if (smPadDStkDown & SM_KEY_RIGHT) {
            switch (smPlayerConfChoiceNo) {
                case 0:
                    smPlayerConf[smPlayerConfNo].iscom ^= 1;
                    break;
                case 1:
                    if (++smPlayerConf[smPlayerConfNo].padNo > 3) {
                        smPlayerConf[smPlayerConfNo].padNo = 0;
                    }
                    break;
                case 2:
                    if (++smPlayerConf[smPlayerConfNo].grp > 3) {
                        smPlayerConf[smPlayerConfNo].grp = 0;
                    }
                    break;
                case 3:
                    if (++smPlayerConf[smPlayerConfNo].dif > 3) {
                        smPlayerConf[smPlayerConfNo].dif = 0;
                    }
                    break;
            }
        }
        else if ((smPadBtnDown & PAD_BUTTON_A) || (smPadBtnDown & PAD_BUTTON_B)) {
            smPlayerConfEditF = 0;
        }
        else if (smPadBtnDown & PAD_BUTTON_Y) {
            obj->objFunc = SMMain;
        }
    }
}

/* Runs every frame to keep the random number generator stirring. */
void SMRandMain(OMOBJ *obj)
{
    rand8();
}

/* Enters the 3D sound config screen, reading the emiComp value of the current SE. */
void SMSound3DInit(OMOBJ *obj)
{
    SMSeInfo *se = (SMSeInfo *)msmSeGetIndexPtr(smEmiCompDataNo);
    smEmiCompVal = se->emiComp;
    obj->objFunc = SMSound3DExec;
}

/* Per-frame 3D sound config screen. Up/down pick a line (smSound3DNo); left/right change its value
 * by 10 (by 100 while Z is held on pad 0); START resets the line; B returns to SMMain. Lines:
 * 0..4 the Snd3D offsets, 5 the SE id, 6 its emiComp, 7 music on/off. */
void SMSound3DExec(OMOBJ *obj)
{
    float step;
    SMSeInfo *se;

    SMBtnRead();
    if (smPadDStkDown & SM_KEY_UP) {
        smSound3DNo--;
        if (smSound3DNo < 0) {
            smSound3DNo = 7;
        }
    }
    if (smPadDStkDown & SM_KEY_DOWN) {
        smSound3DNo++;
        if (smSound3DNo >= 8) {
            smSound3DNo = 0;
        }
    }
    if (smPadDStkDown & (SM_KEY_LEFT | SM_KEY_RIGHT)) {
        if (smPadDStkDown & SM_KEY_RIGHT) {
            step = 10.0f;
        }
        else {
            step = -10.0f;
        }
        if (HuPadBtn[0] & PAD_TRIGGER_Z) {
            step *= 10.0f;
        }
        switch (smSound3DNo) {
            case 0:
                Snd3DDistOffset += step;
                break;
            case 1:
                Snd3DSpeedOffset += step;
                break;
            case 2:
                Snd3DStartDisOffset += step;
                break;
            case 3:
                Snd3DFrontSurDisOffset += step;
                break;
            case 4:
                Snd3DBackSurDisOffset += step;
                break;
            case 5:
                smEmiCompDataNo = (s16)(smEmiCompDataNo + step / 10.0f);
                if (smEmiCompDataNo < 0) {
                    smEmiCompDataNo = 0;
                }
                se = (SMSeInfo *)msmSeGetIndexPtr(smEmiCompDataNo);
                smEmiCompVal = se->emiComp;
                break;
            case 6:
                smEmiCompVal = (s16)(smEmiCompVal + step / 10.0f);
                if (smEmiCompVal > 0x7F) {
                    smEmiCompVal = 0x7F;
                }
                if (smEmiCompVal < -0x7F) {
                    smEmiCompVal = -0x7F;
                }
                se = (SMSeInfo *)msmSeGetIndexPtr(smEmiCompDataNo);
                se->emiComp = smEmiCompVal;
                break;
            case 7:
                musicOffF = musicOffF ? 0 : 1;
                if (musicOffF) {
                    msmMusSetMasterVolume(0);
                }
                else {
                    msmMusSetMasterVolume(0x7F);
                }
                break;
        }
    }
    if (smPadBtnDown & PAD_BUTTON_START) {
        switch (smSound3DNo) {
            case 0:
                Snd3DDistOffset = 0.0f;
                break;
            case 1:
                Snd3DSpeedOffset = 0.0f;
                break;
            case 2:
                Snd3DStartDisOffset = 0.0f;
                break;
            case 3:
                Snd3DFrontSurDisOffset = 0.0f;
                break;
            case 4:
                Snd3DBackSurDisOffset = 0.0f;
                break;
            case 5:
                smEmiCompDataNo = 0;
                break;
            case 6:
                smEmiCompVal = 0;
                break;
            case 7:
                musicOffF = FALSE;
                break;
        }
    }
    if (smPadBtnDown & PAD_BUTTON_B) {
        obj->objFunc = SMMain;
    }
    SMSound3DPrint();
}

/* Prints the 3DSound Config lines; the selected line is green, the others dark green. */
void SMSound3DPrint(void)
{
    char *onOffStr[] = { " ON", "OFF" };
    fontcolor = FONT_COLOR_YELLOW;
    print8(200, 64, 2.0f, "3DSound Config.");

    if (smSound3DNo == 0) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 96, 2.0f, "Max Distance   %5.1f", Snd3DDistOffset);

    if (smSound3DNo == 1) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 112, 2.0f, "Sound Speed    %5.1f", Snd3DSpeedOffset);

    if (smSound3DNo == 2) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 128, 2.0f, "Start Distance %5.1f", Snd3DStartDisOffset);

    if (smSound3DNo == 3) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 144, 2.0f, "Front Distance %5.1f", Snd3DFrontSurDisOffset);

    if (smSound3DNo == 4) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 160, 2.0f, "Back Distance  %5.1f", Snd3DBackSurDisOffset);

    if (smSound3DNo == 5) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 176, 2.0f, "emiComp DataNo  %04d", smEmiCompDataNo);

    if (smSound3DNo == 6) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 192, 2.0f, "emiComp VAL      %3d", smEmiCompVal);

    if (smSound3DNo == 7) {
        fontcolor = FONT_COLOR_GREEN;
    }
    else {
        fontcolor = FONT_COLOR_DARK_GREEN;
    }
    print8(140, 208, 2.0f, "Music            %s", onOffStr[musicOffF ? 1 : 0]);
}

/* Marks the characters taken by human players among the active slots in smCharOnF and, when
 * num is nonzero, steps playerNo's character by num (wrapping over the 12) to the next free
 * one, which is returned. */
s16 SMCharNoAdd(s16 playerNo, s16 num)
{
    int i;
    s16 charNo;
    int playerNum;
    if (SMMgTypeGet((smPage * SM_PAGE_ROWS) + smCursorNo) == MG_TYPE_678) {
        playerNum = 8;
    }
    else {
        playerNum = 4;
    }
    for (i = 0; i < SM_CHAR_MAX; i++) {
        smCharOnF[i] = FALSE;
    }
    for (i = 0; i < playerNum; i++) {
        if (smPlayerConf[i].iscom) {
            continue;
        }
        smCharOnF[smPlayerConf[i].charNo] = TRUE;
    }
    if (!num) {
        return;
    }
    charNo = smPlayerConf[playerNo].charNo;
    do {
        charNo += num;
        if (charNo < 0) {
            charNo = SM_CHAR_MAX - 1;
        }
        if (charNo >= SM_CHAR_MAX) {
            charNo = 0;
        }
    } while (smCharOnF[charNo] != 0);
    return charNo;
}
