#include "dolphin.h"
#include "math.h"
#include "REL/mdmic7dll.h"

/* mdmic7dll: the Deluxe Cruise menu (eight players in four teams of two). It asks for the number of controllers, the
 * characters and one of two modes, then calls the overlay of that mode. Most of it is shared with the Minigame Cruise
 * menu (mdmini7dll) and the party setup (mdparty7dll). main.c is the menu; sub.c has
 * easing and model movement, message windows and the particle model. Functions are in address
 * order. */

/* Sprite sheets of the menu, in the order of DlxAnim. */
s32 DlxSprFileTbl[39] = {
    0x00B30014, 0x00B30015, 0x00B30016, 0x00B30017, 0x00B30018, 0x00B30019,
    0x00B3001A, 0x00B3001B, 0x00B3001C, 0x00B3001D, 0x00B3001E, 0x00B3001F,
    0x00B30020, 0x00B30021, 0x00B30022, 0x00B30023, 0x00B30024, 0x00B30025,
    0x00B30026, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B30027,
    0x00B30028, 0x00B30029, 0x00B3002A, 0x00B3002B, 0x00B3002C, 0x00B3002D,
    0x00B30014, 0x00B30014, 0x00B30014, 0x00B30014, 0x00B3002F, 0x00B30030,
    0x00B30031, 0x00B30014, 0x00B3002E,
};
s8 DlxGrpMemberNumTbl[44] = {
    1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 4, 16, 2, 4, 4,
    4, 4, 4, 4, 4, 4, 1,
};
MDMIC_SPRENTRY DlxSprTbl[118] = {
    { 0, 0, 23, 90, 0 }, { 1, 0, 24, 90, 0 }, { 2, 0, 25, 90, 0 }, { 3, 0, 26, 90, 0 }, { 4, 0, 0, 80, 0 },
    { 4, 1, 1, 80, 0 }, { 4, 2, 2, 80, 0 }, { 5, 0, 0, 80, 0 }, { 5, 1, 1, 80, 0 }, { 5, 2, 2, 80, 0 },
    { 6, 0, 0, 80, 0 }, { 6, 1, 1, 80, 0 }, { 6, 2, 2, 80, 0 }, { 7, 0, 0, 80, 0 }, { 7, 1, 1, 80, 0 },
    { 7, 2, 2, 80, 0 }, { 8, 0, 0, 80, 0 }, { 8, 1, 1, 80, 0 }, { 8, 2, 2, 80, 0 }, { 9, 0, 0, 80, 0 },
    { 9, 1, 1, 80, 0 }, { 9, 2, 2, 80, 0 }, { 10, 0, 0, 80, 0 }, { 10, 1, 1, 80, 0 }, { 10, 2, 2, 80, 0 },
    { 11, 0, 0, 80, 0 }, { 11, 1, 1, 80, 0 }, { 11, 2, 2, 80, 0 }, { 12, 0, 0, 80, 0 }, { 12, 1, 17, 80, 0 },
    { 13, 0, 0, 80, 0 }, { 13, 1, 18, 80, 0 }, { 14, 0, 0, 0, 0 }, { 15, 0, 0, 0, 0 }, { 16, 0, 0, 0, 0 },
    { 17, 0, 0, 0, 0 }, { 18, 0, 0, 80, 0 }, { 18, 1, 3, 80, 0 }, { 19, 0, 0, 80, 0 }, { 19, 1, 4, 80, 0 },
    { 20, 0, 0, 80, 0 }, { 20, 1, 5, 80, 0 }, { 21, 0, 0, 80, 0 }, { 21, 1, 6, 80, 0 }, { 22, 0, 0, 80, 0 },
    { 22, 1, 7, 80, 0 }, { 23, 0, 0, 80, 0 }, { 23, 1, 8, 80, 0 }, { 24, 0, 0, 80, 0 }, { 24, 1, 9, 80, 0 },
    { 25, 0, 0, 80, 0 }, { 25, 1, 10, 80, 0 }, { 26, 0, 0, 80, 0 }, { 26, 1, 11, 80, 0 }, { 27, 0, 0, 80, 0 },
    { 27, 1, 12, 80, 0 }, { 28, 0, 0, 80, 0 }, { 28, 1, 13, 80, 0 }, { 29, 0, 0, 80, 0 }, { 29, 1, 14, 80, 0 },
    { 30, 0, 27, 70, 0 }, { 31, 0, 28, 70, 0 }, { 31, 1, 29, 70, 0 }, { 32, 0, 34, 0, 0 }, { 32, 1, 34, 0, 1 },
    { 32, 2, 34, 0, 2 }, { 32, 3, 34, 0, 3 }, { 33, 0, 35, 5, 0 }, { 33, 1, 35, 5, 0 }, { 33, 2, 35, 5, 0 },
    { 33, 3, 35, 5, 0 }, { 33, 4, 35, 5, 0 }, { 33, 5, 35, 5, 0 }, { 33, 6, 35, 5, 0 }, { 33, 7, 35, 5, 0 },
    { 33, 8, 35, 5, 0 }, { 33, 9, 35, 5, 0 }, { 33, 10, 35, 5, 0 }, { 33, 11, 35, 5, 0 }, { 33, 12, 35, 5, 0 },
    { 33, 13, 35, 5, 0 }, { 33, 14, 35, 5, 0 }, { 33, 15, 35, 5, 0 }, { 34, 0, 36, 20, 0 }, { 34, 1, 36, 20, 0 },
    { 35, 0, 36, 12, 0 }, { 35, 1, 36, 15, 0 }, { 35, 2, 34, 10, 2 }, { 35, 3, 34, 10, 3 }, { 36, 0, 36, 12, 0 },
    { 36, 1, 36, 15, 0 }, { 36, 2, 34, 10, 2 }, { 36, 3, 34, 10, 3 }, { 37, 0, 36, 12, 0 }, { 37, 1, 36, 15, 0 },
    { 37, 2, 34, 10, 2 }, { 37, 3, 34, 10, 3 }, { 38, 0, 36, 12, 0 }, { 38, 1, 36, 15, 0 }, { 38, 2, 34, 10, 2 },
    { 38, 3, 34, 10, 3 }, { 39, 0, 36, 12, 0 }, { 39, 1, 36, 15, 0 }, { 39, 2, 34, 10, 2 }, { 39, 3, 34, 10, 3 },
    { 40, 0, 36, 12, 0 }, { 40, 1, 36, 15, 0 }, { 40, 2, 34, 10, 2 }, { 40, 3, 34, 10, 3 }, { 41, 0, 36, 12, 0 },
    { 41, 1, 36, 15, 0 }, { 41, 2, 34, 10, 2 }, { 41, 3, 34, 10, 3 }, { 42, 0, 36, 12, 0 }, { 42, 1, 36, 15, 0 },
    { 42, 2, 34, 10, 2 }, { 42, 3, 34, 10, 3 }, { 43, 0, 38, 0, 0 },
};
s8 DlxPlayerBankTbl[2][8] = {
    { 0, 1, 2, 3, 4, 5, 6, 7 }, { 4, 6, 8, 10, 5, 7, 9, 11 },
};
/* Team and member colors. */
GXColor DlxColorTbl[11][3] = {
    { { 255, 255, 255, 0 }, { 255, 255, 255, 0 }, { 255, 255, 255, 0 } },
    { { 255, 255, 255, 0 }, { 255, 255, 255, 0 }, { 255, 255, 255, 0 } },
    { { 255, 178, 180, 0 }, { 255, 15, 20, 0 }, { 255, 15, 20, 0 } },
    { { 174, 220, 255, 0 }, { 16, 151, 255, 0 }, { 16, 151, 255, 0 } },
    { { 176, 246, 179, 0 }, { 0, 246, 12, 0 }, { 0, 246, 12, 0 } },
    { { 252, 244, 179, 0 }, { 252, 228, 25, 0 }, { 252, 228, 25, 0 } },
    { { 169, 38, 255, 0 }, { 228, 186, 255, 0 }, { 255, 255, 255, 0 } },
    { { 169, 38, 255, 0 }, { 228, 186, 255, 0 }, { 255, 255, 255, 0 } },
    { { 169, 38, 255, 0 }, { 228, 186, 255, 0 }, { 255, 255, 255, 0 } },
    { { 169, 38, 255, 0 }, { 228, 186, 255, 0 }, { 255, 255, 255, 0 } },
    { { 169, 38, 255, 0 }, { 228, 186, 255, 0 }, { 255, 255, 255, 0 } },
};
s32 DlxSeId[5] = { -1, -1, -1, -1, -1 }; /* looping sounds of the menu, -1 when off */
s32 DlxOvlTbl[2] = {
    107, 109,
};
u32 DlxDirTbl[2] = {
    0x00BC0000, 0x00BE0000,
};

MDMIC_SPROFS DlxSprOfs[32];
ANIMDATA *DlxAnim[39];
s16 DlxGrp[45];
s16 DlxSpr[118];
MDMIC_SETTING DlxSetting;
MDMIC_PLAYER DlxPlayer[8];
s16 DlxCharUsedF[12];
s16 DlxComNum;
s16 DlxComOrder[12];
s16 lbl_1_bss_3EC[4]; /* used by nothing, like 3DC */
s32 lbl_1_bss_3DC[4];
s16 DlxArrowF[4];
f32 DlxArrowScale[4];
f32 DlxArrowScaleHome;
f32 DlxDifScale[8][2];
MDMIC_WALKER DlxWalker[8];
void *DlxWarpBuf;
s16 DlxWarpCopyF;
s16 DlxWarpMdl[2]; /* particle model and screen copy model */
s8 DlxSlotMove[8][2];
u8 DlxSettingBackup[8];
u8 DlxPlayerBackup[80];
u8 DlxComDifMaxF;
u8 DlxChar11OpenF;
u8 DlxChar10OpenF;
s8 DlxOvlReadF;
s16 DlxColorTimer;
OMOBJ *DlxSprOfsObj;
OMOBJ *DlxCursorObj;
OMOBJ *DlxSlotObj;
OMOBJ *DlxPageObj;
OMOBJ *DlxWalkerObj;
OMOBJ *DlxGuideObj;
OMOBJ *DlxStageObj;
OMOBJMAN *DlxObjMan;
s32 DlxEvtStat;
s32 DlxEvtNo;

void DlxCharSePlay(s16 arg1)
{
    s32 se[12] = { 0x209, 0x1F1, 0x251, 0x2B1, 0x281, 0x1A9, 0x299, 0x1C1, 0x269, 0x1D9, 0x221, 0x239 };

    HuAudFXPlay(se[arg1]);
}

/* Loads data directory arg1: waits for the async read, copies it to ARAM and closes it (0x9C). */
void DlxDataDirLoad(s32 arg1)
{
    s16 statId;

    statId = HuDataDirReadAsync(arg1);
    while (HuDataGetAsyncStat(statId) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(arg1);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(arg1);
}

/* Overlay loader: inits character motions of the eight players, loads the data dir
   picked by DlxSetting.modeNo from DlxDirTbl, sets DlxOvlReadF, dumps the heaps and ends the process. */
void DlxOvlDataReadProc(void)
{
    s16 i;
    s16 statId;
    u32 dataNum;

    for (i = 0; i < 8; i++) {
        CharMotionInitAsync(GwPlayer[i].charNo);
    }
    dataNum = DlxDirTbl[DlxSetting.modeNo];
    statId = HuDataDirReadAsync(dataNum);
    while (HuDataGetAsyncStat(statId) == 0) {
        HuPrcVSleep();
    }
    HuAR_MRAMtoARAM(dataNum);
    while (HuARDMACheck() != 0) {
        HuPrcVSleep();
    }
    HuDataDirClose(dataNum);
    DlxOvlReadF = 1;
    OSReport("# --------------------------------------------------\n");
    HuAMemDump();
    OSReport("# --------------------------------------------------\n");
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Spawns the loader DlxOvlDataReadProc as a child process under the parent in DlxObjMan. */
void DlxOvlDataReadStart(void)
{
    DlxOvlReadF = 0;
    HuDataDirClose(0x00B30000);
    HuPrcChildCreate(DlxOvlDataReadProc, 0x100, 0x4000, 0, (HUPROCESS *) DlxObjMan);
    OSReport("# --------------------------------------------------\n");
    HuAMemDump();
    OSReport("# --------------------------------------------------\n");
}

/* Cleanup: closes all char data, frees the AR dirs in DlxDirTbl, clears DlxOvlReadF and dumps the heaps. */
void DlxDataFree(void)
{
    s16 i;

    CharDataClose(-1);
    for (i = 0; i < 6; i++) {
        if (DlxDirTbl[i] != 0) {
            HuARDirFree(DlxDirTbl[i]);
        }
    }
    DlxOvlReadF = 0;
    OSReport("# --------------------------------------------------\n");
    HuAMemDump();
    OSReport("# --------------------------------------------------\n");
}

/* Waits for the vsync until the byte at DlxOvlReadF is set. */
void DlxOvlDataReadWait(void)
{
    do {
        HuPrcVSleep();
    } while (DlxOvlReadF == 0);
}

u8 DlxModeOpen[2] = { 0, 0 };

/* Board unlock flags: boards 1..3 and 6 from the save flags, the first five always on. */
void DlxUnlockInit(void)
{
    DlxChar10OpenF = 0;
    DlxChar11OpenF = 0;
    DlxComDifMaxF = 0;
    DlxModeOpen[0] = 1;
    DlxModeOpen[1] = 1;
    if (GWSaveFlagGet(1)) {
        DlxChar10OpenF = 1;
    }
    if (GWSaveFlagGet(2)) {
        DlxChar11OpenF = 1;
    }
    if (GWSaveFlagGet(3)) {
        DlxComDifMaxF = 1;
    }
}

/* Empty stub; the caller only needs an address. */
void fn_1_448(void)
{
}

/* Player snapshot: copies the overlay status into DlxSetting.modeNo, then records team, comF, comDif, padNo and charNo
   of players 0-3 in DlxPlayer and counts in unk08 the entries whose comF is 0 (entry i+4 also feeds entry i). */
void DlxPlayerLoad(void)
{
    s16 i;

    DlxSetting.modeNo = (s8) DlxEvtStat;
    for (i = 0; i < 8; i++) {
        DlxPlayer[i].team = GwPlayer[i].team;
        DlxPlayer[i].comF = GwPlayer[i].comF;
        DlxPlayer[i].comDif = GwPlayer[i].comDif;
        DlxPlayer[i].padNo = GwPlayer[i].padNo;
        DlxPlayer[i].charNo = GwPlayer[i].charNo;
    }
    for (i = 0; i < 4; i++) {
        if (DlxPlayer[i].comF == 0) {
            DlxPlayer[i].unk8++;
        }
        if (DlxPlayer[i + 4].comF == 0) {
            DlxPlayer[i].unk8++;
        }
    }
}

/* Stage reset: redoes the save flag scan of DlxUnlockInit. */
void DlxWorkInit(void)
{
    MDMIC_SETTING *setting;
    s16 i;
    MDMIC_PLAYER *rec;

    setting = &DlxSetting;
    rec = DlxPlayer;
    DlxUnlockInit();
    memset(setting, 0, sizeof(DlxSetting));
    memset(rec, 0, sizeof(DlxPlayer));
    DlxSetting.mode = 2;
    for (i = 0; i < 8; i++, rec++) {
        rec->slot = i;
        rec->team = i % 4;
        rec->comF = 0;
        rec->comDif = 1;
        rec->padNo = i % 4;
        rec->charNo = i;
        rec->handicap = 0;
        rec->order = i;
    }
    if (DlxEvtNo == 1) {
        DlxPlayerLoad();
    }
}

/* Player write-back: copies the snapshot of DlxPlayer back into GwPlayer[0-3] and GwPlayerConf[0-3], then sets
   the bit of the cruise DlxSetting.modeNo in GwCommon.unk487[2]. */
void DlxPlayerStore(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        GwPlayer[i].team = DlxPlayer[i].team;
        GwPlayer[i].comF = DlxPlayer[i].comF;
        GwPlayer[i].comDif = DlxPlayer[i].comDif;
        GwPlayer[i].charNo = DlxPlayer[i].charNo;
        GwPlayer[i].padNo = DlxPlayer[i].padNo;
    }
    for (i = 0; i < 8; i++) {
        GwPlayerConf[i].grp = DlxPlayer[i].team;
        GwPlayerConf[i].iscom = DlxPlayer[i].comF;
        GwPlayerConf[i].dif = DlxPlayer[i].comDif;
        GwPlayerConf[i].charNo = DlxPlayer[i].charNo;
        GwPlayerConf[i].padNo = DlxPlayer[i].padNo;
    }
    GwCommon.unk487[1] |= 1 << DlxSetting.modeNo;
}

/* Creates the 3D camera with bit 1. */
void DlxCameraInit(void)
{
    Hu3DCameraCreate(1);
}

/* Creates the stage light: white point light at (0, 100, 100) aimed along (0, -1, -1), infinite and static. */
void DlxLightInit(void)
{
    HU3D_LIGHTID light;

    light = Hu3DGLightCreate(0.0f, 100.0f, 100.0f, 0.0f, -1.0f,
                             -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    Hu3DGLightStaticSet(light, 1);
}

/* Creates the shadow camera and sets its position, up and target from constants on the stack. */
void DlxShadowInit(void)
{
    MDMIC_SHADOW cam = { { 0.0f, 3000.0f, 3000.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Hu3DShadowCreate(30.0f, 10.0f, 10000.0f);
    Hu3DShadowPosSet(&cam.camPos, &cam.camUp, &cam.camTarget);
}

/* Copies the position (x, y) and scale x of group arg1 into arg2 and, when arg3 is set, its sprite priority. */
void DlxSprGrpInfoGet(s16 arg1, MDMIC_SPRXFORM *arg2, s16 *arg3)
{
    HUSPR_GROUP *grp = &HuSprGrpData[arg1];
    HUSPRITE *spr = &HuSprData[grp->sprId[0]];
    arg2->x = grp->pos.x;
    arg2->y = grp->pos.y;
    arg2->scale = grp->scale.x;
    if (arg3) {
        *arg3 = spr->prio;
    }
}

/* Slot update: updates the slot whose unk04 and unk06 match arg1 and arg2, else takes the first free slot
   (unk00 == 0); stores both floats, unk02 = arg3, and marks the slot in use (unk00 = 1). */
void DlxSprOfsSet(s16 arg1, s16 arg2, s16 arg3, f32 farg1, f32 farg2)
{
    MDMIC_SPROFS *slot;
    s16 i;

    i = 0;
    slot = DlxSprOfs;
    while (i < 0x20) {
        if (slot->active != 0) {
            if (slot->grp == arg1) {
                if (slot->member == arg2) {
                    break;
                }
            }
        }
        i++;
        slot++;
    }
    if (i == 0x20) {
        i = 0;
        slot = DlxSprOfs;
        while (i < 0x20) {
            if (slot->active == 0) {
                break;
            }
            i++;
            slot++;
        }
        if (i == 0x20) {
            return;
        }
    }
    slot->active = 1;
    slot->x = farg1;
    slot->y = farg2;
    slot->src = arg3;
    slot->grp = arg1;
    slot->member = arg2;
}

/* Clears the slots that match (arg1, arg2) in unk04 and unk06 when they are active. */
void DlxSprOfsReset(s16 arg1, s16 arg2)
{
    MDMIC_SPROFS *slot;
    s16 i;

    i = 0;
    slot = DlxSprOfs;
    for (; i < 0x20; i++, slot++) {
        if (slot->active != 0 && slot->grp == arg1 && slot->member == arg2) {
            slot->active = 0;
        }
    }
}

/* Clears the first halfword of each of the 32 slots. */
void DlxSprOfsClear(void)
{
    MDMIC_SPROFS *slot;
    s16 i;

    i = 0;
    slot = DlxSprOfs;
    for (; i < 0x20; i++, slot++) {
        slot->active = 0;
    }
}

/* Objfunc of the sprite offset object: moves every registered sprite to its source group's position
 * plus the entry offset, then runs the four player panel updates. */
void DlxSprOfsMain(OMOBJ *obj)
{
    MDMIC_SPROFS *ofs;
    MDMIC_SPRXFORM xform;
    float x;
    float y;
    s16 i;

    for (i = 0, ofs = DlxSprOfs; i < 32;) {
        if (ofs->active != 0) {
            DlxSprGrpInfoGet(ofs->src, &xform, NULL);
            x = xform.x + ofs->x;
            y = xform.y + ofs->y;
            if (ofs->member == -1) {
                HuSprGrpPosSet(ofs->grp, x, y);
            } else {
                HuSprPosSet(ofs->grp, ofs->member, x, y);
            }
        }
        i++;
        ofs++;
    }
    fn_1_1FAC();
    DlxModeCursorMain();
}

/* Clears every slot, then points the object's function at DlxSprOfsMain. */
void DlxSprOfsInit(OMOBJ *obj)
{
    DlxSprOfsClear();
    obj->objFunc = (OMOBJFUNC) DlxSprOfsMain;
}

/* Loads the 38 sprite sheets, creates the 43 sprite groups and fills them from the DlxSprTbl table
 * (5 bytes each: group, member, sheet, x, y), then creates the offset object. */
void DlxSprInit(void)
{
    MDMIC_SPRENTRY *ent = DlxSprTbl;
    s16 i;

    for (i = 0; i < 39; i++) {
        DlxAnim[i] = HuSprAnimRead(HuDataSelHeapReadNum(DlxSprFileTbl[i], HU_MEMNUM_OVL, 2));
    }
    for (i = 0; i < 44; i++) {
        DlxGrp[i] = HuSprGrpCreate(DlxGrpMemberNumTbl[i]);
    }
    for (i = 0; i < 118; i++, ent++) {
        if (ent->anim == 13 && DlxChar10OpenF == 0) {
            ent->anim = 15;
        }
        if (ent->anim == 14 && DlxChar11OpenF == 0) {
            ent->anim = 16;
        }
        DlxSpr[i] = HuSprCreate(DlxAnim[ent->anim], ent->prio, ent->bank);
        HuSprGrpMemberSet(DlxGrp[ent->grp], ent->member, DlxSpr[i]);
        HuSprPosSet(DlxGrp[ent->grp], ent->member, 0.0f, 0.0f);
        HuSprScaleSet(DlxGrp[ent->grp], ent->member, 1.0f, 1.0f);
        HuSprZRotSet(DlxGrp[ent->grp], ent->member, 0.0f);
        if (ent->anim == 0) {
            HuSprTPLvlSet(DlxGrp[ent->grp], ent->member, 0.9f);
        }
        if (ent->anim >= 23 && ent->anim <= 26) {
            HuSprPosSet(DlxGrp[ent->grp], ent->member, 0.0f, 0.0f);
            HuSprAttrReset(DlxGrp[ent->grp], ent->member, 8);
        }
    }
    for (i = 0; i < 44; i++) {
        HuSprGrpAttrSet(DlxGrp[i], 4);
    }
    DlxSprOfsObj = omAddObjEx(DlxObjMan, 0x4000, 2, 2, -1, DlxSprOfsInit);
}

/* Ramps the TP level of sprite group DlxGrp[30] over frames from work[0]; at 31 it zeroes the level, sets attr 4 and drops objFunc. */
void DlxTitleFade(OMOBJ *obj)
{
    float f = DlxEaseOut(1.0f, 0.0f, (float)obj->work[0], 30.0f);
    HuSprGrpTPLvlSet(DlxGrp[30], f);
    if (++obj->work[0] > 30) {
        HuSprGrpTPLvlSet(DlxGrp[30], 0.0f);
        HuSprGrpAttrSet(DlxGrp[30], 4);
        obj->objFunc = NULL;
    }
}

/* Sprite group setup: on DlxEvtNo == 0 it clears work[0-3] of the object in DlxStageObj, places group DlxGrp[30] at (288, 164), resets attr 4, sets bank 2, and when arg1 is 0 hooks objFunc to DlxTitleFade. */
void DlxTitleShow(s16 arg1)
{
    OMOBJ *obj;

    obj = DlxStageObj;
    if (DlxEvtNo == 0) {
        obj->work[0] = 0;
        obj->work[1] = 0;
        obj->work[2] = 0;
        obj->work[3] = 0;
        HuSprGrpPosSet(DlxGrp[30], 288.0f, 164.0f);
        HuSprGrpAttrReset(DlxGrp[30], 4);
        HuSprBankSet(DlxGrp[30], 0, 3);
        if (arg1 == 0) {
            obj->objFunc = DlxTitleFade;
        }
    }
}

/* Sprite group fade, shared helper: work[1] picks the blend from work[0] (0 or 1), then both members of DlxGrp[31] get that TP level; after 10 frames it drops objFunc and sets attr 4 when work[1] is 0. */
void DlxModeNameFade(OMOBJ *obj)
{
    float f;
    s16 i;
    switch (obj->work[1]) {
        case 1:
            f = DlxEaseOut(0.0f, 1.0f, (float)obj->work[0], 10.0f);
            break;
        case 0:
            f = DlxEaseOut(1.0f, 0.0f, (float)obj->work[0], 10.0f);
            break;
    }
    for (i = 0; i < 2; i++) {
        HuSprTPLvlSet(DlxGrp[31], i, f);
    }
    if (++obj->work[0] > 10) {
        obj->objFunc = NULL;
        if (obj->work[1] == 0) {
            HuSprGrpAttrSet(DlxGrp[31], 4);
        }
    }
}

/* Sprite group setup: clears work[0-3] of the object in DlxStageObj, places group DlxGrp[31] when arg1 is set, shows or hides members 0 and 1 against DlxSetting.modeNo, fades them with DlxModeNameFade and sets work[1] when arg1 is set. */
void DlxModeNameShow(s16 arg1)
{
    OMOBJ *obj;
    s16 i;

    obj = DlxStageObj;
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    if (arg1 != 0) {
        HuSprGrpPosSet(DlxGrp[31], 372.0f, 92.0f);
    }
    for (i = 0; i < 2; i++) {
        if (i != DlxSetting.modeNo) {
            HuSprAttrSet(DlxGrp[31], i, 4);
        } else {
            HuSprAttrReset(DlxGrp[31], i, 4);
        }
        HuSprTPLvlSet(DlxGrp[31], i, 0.0f);
    }
    if (arg1 != 0) {
        obj->work[1] = 1;
    }
    obj->objFunc = DlxModeNameFade;
}

/* Sprite setup for the four corner sprites of group DlxGrp[32]: arg2 picks the group whose pos and scale.x offset the sprites; each bit of arg1 (0-3) marks DlxArrowF[i] and places member i at its corner (farg1-farg4 are the offsets). */
void DlxArrowShow(u8 arg1, s16 arg2, f32 farg1, f32 farg2, f32 farg3, f32 farg4)
{
    HuVecF pos = { 0.0f, 0.0f, 0.0f };
    s16 i;

    if (arg2 != -1) {
        DlxSprGrpInfoGet(DlxGrp[arg2], (MDMIC_SPRXFORM *)&pos, NULL);
    }
    for (i = 0; i < 4; i++) {
        if (arg1 & (1 << i)) {
            DlxArrowF[i] = 1;
            HuSprAttrReset(DlxGrp[32], i, HUSPR_ATTR_DISPOFF);
            if (i == 0) {
                HuSprPosSet(DlxGrp[32], 0, pos.x + farg1, pos.y + farg2 - farg4);
            }
            if (i == 1) {
                HuSprPosSet(DlxGrp[32], 1, pos.x + farg1, farg4 + (pos.y + farg2));
            }
            if (i == 2) {
                HuSprPosSet(DlxGrp[32], 2, (pos.x + farg1) - farg3, pos.y + farg2);
            }
            if (i == 3) {
                HuSprPosSet(DlxGrp[32], 3, farg3 + (pos.x + farg1), pos.y + farg2);
            }
        }
    }
}

/* Clears the four halfwords of DlxArrowF and sets attribute 4 on each of them in group DlxGrp[32]. */
void DlxArrowHide(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        DlxArrowF[i] = 0;
        HuSprAttrSet(DlxGrp[32], i, 4);
    }
}

/* Stick-down hit check: the first of pad 0's down bits 0x8, 0x4, 0x1, 0x2 that is set stores 2 * DlxArrowScaleHome in DlxArrowScale[k] and plays sound 0x25 when DlxArrowF[k] is set. */
void DlxArrowPush(void)
{
    if ((HuPadDStkDown[0] & 0x8) != 0) {
        DlxArrowScale[0] = 2.0f * DlxArrowScaleHome;
        if (DlxArrowF[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if ((HuPadDStkDown[0] & 0x4) != 0) {
        DlxArrowScale[1] = 2.0f * DlxArrowScaleHome;
        if (DlxArrowF[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if ((HuPadDStkDown[0] & 0x1) != 0) {
        DlxArrowScale[2] = 2.0f * DlxArrowScaleHome;
        if (DlxArrowF[0] != 0) {
            HuAudFXPlay(0x25);
        }
    } else if ((HuPadDStkDown[0] & 0x2) != 0) {
        DlxArrowScale[3] = 2.0f * DlxArrowScaleHome;
        if (DlxArrowF[0] != 0) {
            HuAudFXPlay(0x25);
        }
    }
}

/* Sets the three-float state at DlxArrowScaleHome and DlxArrowScale[0..3] to arg1. */
void DlxArrowScaleSet(f32 farg1)
{
    s16 i;

    DlxArrowScaleHome = farg1;
    for (i = 0; i < 4; i++) {
        DlxArrowScale[i] = farg1;
    }
}

/* Sprite scale setter: for members 0-3 of DlxGrp[32], eases DlxArrowScale[i] toward DlxArrowScaleHome with DlxAverage (arg 5) and sets the member scale to that value on both axes. */
void DlxArrowMain(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        DlxArrowScale[i] = DlxAverage(DlxArrowScale[i], DlxArrowScaleHome, 5);
        HuSprScaleSet(DlxGrp[32], i, DlxArrowScale[i], DlxArrowScale[i]);
    }
}

/* Resets the stick state: clears DlxArrowF[0-3], sets DlxArrowScale[0-3] and DlxArrowScaleHome to 1. */
void DlxArrowInit(void)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        DlxArrowF[i] = 0;
        DlxArrowScale[i] = 1.0f;
    }
    DlxArrowScaleHome = 1.0f;
}

void fn_1_1FAC(void)
{
    MDMIC_SPRXFORM xf;
    s16 i;
    float x;
    float y;
    for (i = 0; i < 8; i++) {
        DlxSprGrpInfoGet(DlxGrp[4 + i], &xf, NULL);
        x = xf.x;
        y = xf.y - 26.0f;
        HuSprPosSet(DlxGrp[33], i, x, y);
    }
}

/* Sprite attribute and bank setter: arg1 0 shows members 0-7 of DlxGrp[33]; else resets members 0..n-1 (n is 8 when DlxSetting.mode is 2, else 4) and sets each bank from DlxPlayerBankTbl by the record's unk00 in DlxPlayer. */
void fn_1_20CC(s16 arg1)
{
    MDMIC_PLAYER *rec;
    s16 n;
    s16 i;

    n = 4;
    rec = DlxPlayer;
    if (DlxSetting.mode == 2) {
        n = 8;
    }
    if (arg1 == 0) {
        for (i = 0; i < 8; i++) {
            HuSprAttrSet(DlxGrp[33], i, 4);
        }
        return;
    }
    for (i = 0; i < n; i++, rec++) {
        HuSprAttrReset(DlxGrp[33], i, 4);
        if (DlxSetting.mode == 2) {
            HuSprBankSet(DlxGrp[33], i, DlxPlayerBankTbl[1][rec->slot]);
        } else {
            HuSprBankSet(DlxGrp[33], i, DlxPlayerBankTbl[0][rec->slot]);
        }
    }
}

/* Shows the slot's cursor/frame: two sprites of the slot group (0x22 + slot, members 0 and 1, shown by showA and showB), copies the position and scale of the character's group (0x12 + charNo) onto it and
 * places the badge sprite (group 0x21) 32 above; state 2 banks the badge by COM level, otherwise by slot type. */
void fn_1_2220(MDMIC_PLAYER *player, s8 showA, s8 showB, s8 state)
{
    s16 grp = 0x23 + player->slot;
    s16 src = 0x12 + player->charNo;
    s16 badge = 0x21;
    MDMIC_SPRXFORM xf;

    HuSprAttrSet(DlxGrp[grp], 0, 4);
    HuSprAttrSet(DlxGrp[grp], 1, 4);
    if (showA) {
        HuSprAttrReset(DlxGrp[grp], 0, 4);
    }
    if (showB) {
        HuSprAttrReset(DlxGrp[grp], 1, 4);
    }
    HuSprAttrSet(DlxGrp[badge], 8 + player->slot, 4);
    if (state) {
        HuSprAttrReset(DlxGrp[badge], 8 + player->slot, 4);
    }
    DlxSprGrpInfoGet(DlxGrp[src], &xf, NULL);
    HuSprGrpPosSet(DlxGrp[grp], xf.x, xf.y);
    HuSprGrpScaleSet(DlxGrp[grp], xf.scale, xf.scale);
    HuSprPosSet(DlxGrp[badge], 8 + player->slot, xf.x, xf.y - 32.0f);
    if (DlxSetting.mode == 2) {
        HuSprBankSet(DlxGrp[badge], 8 + player->slot, DlxPlayerBankTbl[1][player->slot]);
    } else {
        HuSprBankSet(DlxGrp[badge], 8 + player->slot, DlxPlayerBankTbl[0][player->slot]);
    }
    if (state == 2) {
        HuSprBankSet(DlxGrp[badge], 8 + player->slot, 13 + player->comDif);
    }
}

/* Sprite placement for one player record: group unk00 + 0x23 gets members 2 and 3 reset and placed, and member DlxGrp[33] gets bank unk00 + 8 with comDif + 0xD; the charNo + 0x12 local is computed but never read. */
void fn_1_2590(MDMIC_PLAYER *rec)
{
    s16 grpNo;
    s16 bankGrp;
    s16 unused;

    grpNo = rec->slot + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 0x21;
    HuSprAttrReset(DlxGrp[grpNo], 2, 4);
    HuSprAttrReset(DlxGrp[grpNo], 3, 4);
    HuSprPosSet(DlxGrp[grpNo], 2, -52.0f, -48.0f);
    HuSprPosSet(DlxGrp[grpNo], 3, 52.0f, -48.0f);
    HuSprBankSet(DlxGrp[bankGrp], rec->slot + 8, rec->comDif + 0xD);
}

/* Sprite attribute setter for one player record: group unk00 + 0x23 gets members 2 and 3 set to attr 4; the charNo + 0x12 and 0x21 locals are computed but never read. */
void fn_1_26E4(MDMIC_PLAYER *rec)
{
    s16 grpNo;
    s16 unused;
    s16 bankGrp;

    grpNo = rec->slot + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 0x21;
    HuSprAttrSet(DlxGrp[grpNo], 2, 4);
    HuSprAttrSet(DlxGrp[grpNo], 3, 4);
}

/* Sprite bank and sound for one player record: sets bank unk00 + 8 of DlxGrp[33] from comDif + 0xD, plays sound 0x25, and stores 2 in the arg2 float (0 or 1) of DlxDifScale[unk00]. */
void fn_1_2788(MDMIC_PLAYER *rec, s8 arg2)
{
    s16 grpIdx;
    s16 unused;
    s16 bankGrp;

    grpIdx = rec->slot + 0x23;
    unused = rec->charNo + 0x12;
    bankGrp = 0x21;
    HuSprBankSet(DlxGrp[bankGrp], rec->slot + 8, rec->comDif + 0xD);
    HuAudFXPlay(0x25);
    DlxDifScale[rec->slot][arg2] = 2.0f;
}

/* Per-player sprite scale and colour pass: for each of the 8 records, eases the x and y scale pair in DlxDifScale with DlxAverage, sets group DlxGrp[unk00 + 0x23] members 2 and 3 to those scales and member 1 of DlxGrp[33] to the larger one, then colours member 0 from the row DlxColorTbl[(i % 4) + 2] and member 1 from its fn_1_1BF40 blend. */
void fn_1_2864(void)
{
    s16 i;
    s16 row;
    s32 r;
    s32 g;
    s32 b;
    f32 sx;
    f32 sy;

    for (i = 0; i < 8; i++) {
        sx = DlxDifScale[i][0] = DlxAverage(DlxDifScale[i][0], 1.0f, 5);
        sy = DlxDifScale[i][1] = DlxAverage(DlxDifScale[i][1], 1.0f, 5);
        HuSprScaleSet(DlxGrp[0x23 + DlxPlayer[i].slot], 2, sx, sx);
        HuSprScaleSet(DlxGrp[0x23 + DlxPlayer[i].slot], 3, sy, sy);
        if (sx < sy) {
            HuSprScaleSet(DlxGrp[33], DlxPlayer[i].slot + 8, sy, sy);
        } else {
            HuSprScaleSet(DlxGrp[33], DlxPlayer[i].slot + 8, sx, sx);
        }
        row = (i % 4) + 2;
        r = DlxColorTbl[row][2].r;
        g = DlxColorTbl[row][2].g;
        b = DlxColorTbl[row][2].b;
        HuSprColorSet(DlxGrp[0x23 + DlxPlayer[i].slot], 0, r, g, b);
        row = (i % 4) + 2;
        r = fn_1_1BF40(DlxColorTbl[row][0].r, DlxColorTbl[row][1].r, DlxColorTimer, 30.0f);
        g = fn_1_1BF40(DlxColorTbl[row][0].g, DlxColorTbl[row][1].g, DlxColorTimer, 30.0f);
        b = fn_1_1BF40(DlxColorTbl[row][0].b, DlxColorTbl[row][1].b, DlxColorTimer, 30.0f);
        HuSprColorSet(DlxGrp[0x23 + DlxPlayer[i].slot], 1, r, g, b);
    }
}

/* Stores the constant 1.0 in both floats of the eight pairs in DlxDifScale. */
void fn_1_2DA8(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        DlxDifScale[i][0] = 1.0f;
        DlxDifScale[i][1] = 1.0f;
    }
}

/* Panel update: for each of the 5 panel groups copies the position, scale and priority of the base group
 * (DlxGrp ids picked by board and mode) onto the overlay group (id 42 + i) and pulses its color with the
 * sine hump fn_1_1BF40 between two rows of DlxColorTbl. */
void DlxModeCursorMain(void)
{
    MDMIC_SPRXFORM xf;
    s16 grps[6] = { 12, 12, 12, 12, 12, 34 };
    s16 prio;
    s16 i;
    s16 j;
    s16 row;
    s32 r;
    s32 g;
    s32 b;

    grps[0] += DlxSetting.modeNo;
    grps[1] += DlxSetting.mode;
    for (i = 0; i < 1; i++) {
        DlxSprGrpInfoGet(DlxGrp[grps[i]], &xf, &prio);
        HuSprGrpPosSet(DlxGrp[grps[5] + i], xf.x, xf.y);
        HuSprGrpScaleSet(DlxGrp[grps[5] + i], xf.scale, xf.scale);
        for (j = 0; j < 2; j++) {
            HuSprPriSet(DlxGrp[grps[5] + i], j, prio + j - 5);
        }
        row = i + 6;
        r = DlxColorTbl[row][2].r;
        g = DlxColorTbl[row][2].g;
        b = DlxColorTbl[row][2].b;
        HuSprColorSet(DlxGrp[grps[5] + i], 0, r, g, b);
        row = i + 6;
        r = fn_1_1BF40(DlxColorTbl[row][0].r, DlxColorTbl[row][1].r, DlxColorTimer, 30.0f);
        g = fn_1_1BF40(DlxColorTbl[row][0].g, DlxColorTbl[row][1].g, DlxColorTimer, 30.0f);
        b = fn_1_1BF40(DlxColorTbl[row][0].b, DlxColorTbl[row][1].b, DlxColorTimer, 30.0f);
        HuSprColorSet(DlxGrp[grps[5] + i], 1, r, g, b);
    }
}

/* Sprite attribute helper: group DlxGrp[0x22 + idx] gets members 0 and 1 set to attr 4; member 1 is reset to attr 4 when enable is set; unused is the (ignored) second argument. */
void fn_1_32D8(s16 idx, s16 unused, s8 enable)
{
    s16 grp;

    grp = 0x22 + idx;
    HuSprAttrSet(DlxGrp[grp], 0, 4);
    HuSprAttrSet(DlxGrp[grp], 1, 4);
    if (enable) {
        HuSprAttrReset(DlxGrp[grp], 1, 4);
    }
}

s16 DlxSubWin = -1;
s16 DlxSubWinGrp = -1;

/* Window and sprite group setup: creates window DlxSubWin (0xFC x 0x20, speaker -1, frame 0), sets its TP level, hides it and sets attr 0x4800. Then creates group DlxSubWinGrp with five slots, adds one sprite read from data 0xB30013, places the group at (372, 326) and sets attr 4. */
void DlxSubHelpWinInit(void)
{
    HUSPR_GROUPID grp;
    HUSPRID spr;
    ANIMDATA *anim;

    DlxSubWin = HuWinExCreateFrame(242.0f, 306.0f, 0xFC, 0x20, -1, 0);
    HuWinBGTPLvlSet(DlxSubWin, 0.0f);
    HuWinDispOff(DlxSubWin);
    HuWinAttrSet(DlxSubWin, 0x4800);
    grp = DlxSubWinGrp = HuSprGrpCreate(5);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB30013, 0x10000000, 2));
    spr = HuSprCreate(anim, 0x1770, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprGrpPosSet(grp, 372.0f, 326.0f);
    HuSprGrpAttrSet(grp, 4);
}

/* Window show/hide and message helper: arg1 0 hides window DlxSubWin and sets attr 4 on group DlxSubWinGrp; otherwise shows the window, resets attr 4 on the group, and sets message arg2 with speed 0. */
void DlxSubHelpWinShow(s16 arg1, u32 arg2)
{
    if (arg1 == 0) {
        HuWinDispOff(DlxSubWin);
        HuSprGrpAttrSet(DlxSubWinGrp, 4);
    } else {
        HuWinDispOn(DlxSubWin);
        HuSprGrpAttrReset(DlxSubWinGrp, 4);
        HuWinMesSet(DlxSubWin, arg2);
        HuWinMesSpeedSet(DlxSubWin, 0);
    }
}

/* Per frame: eases the 8 slot portrait scales (380) toward 1.0, mirrors the larger axis onto the badge sprite, and pulses the portrait color (DlxColorTbl rows of 12: from rgb at +0, to rgb at +4, flash rgb at +8). */
void fn_1_355C(void)
{
    DlxArrowMain();
    fn_1_2864();
    if (++DlxColorTimer > 30) {
        DlxColorTimer = 0;
    }
}

/* Module object init: clears the four DlxArrowF flags and sets the four DlxArrowScale values and DlxArrowScaleHome to 1; sets both members of the eight DlxDifScale pairs to it, clears DlxColorTimer and installs fn_1_355C as the object's objFunc. */
void fn_1_3B78(OMOBJ *obj)
{
    DlxArrowInit();
    fn_1_2DA8();
    DlxColorTimer = 0;
    obj->objFunc = (OMOBJFUNC) fn_1_355C;
}

/* Sprite group position, scale and attribute helper: when posScale is not null, group DlxGrp[idx] gets position (posScale[0], posScale[1]) and scale posScale[2] on both axes. attrMode -1 does nothing; 0 sets attr 4 on the group and any other value resets it. */
void fn_1_3C80(s16 idx, f32 *posScale, s16 attrMode)
{
    if ((u32) posScale != 0) {
        HuSprGrpPosSet(DlxGrp[idx], posScale[0], posScale[1]);
        HuSprGrpScaleSet(DlxGrp[idx], posScale[2], posScale[2]);
    }
    if (attrMode != -1) {
        if (attrMode == 0) {
            HuSprGrpAttrSet(DlxGrp[idx], 4);
        } else {
            HuSprGrpAttrReset(DlxGrp[idx], 4);
        }
    }
}

/* Sprite group attribute helper: group DlxGrp[idx] gets attr 4 (HuSprGrpAttrSet); members member1 and member2 each get attr 4 reset (HuSprAttrReset), skipped when the member is -1. */
void fn_1_3D6C(s16 idx, s16 member1, s16 member2)
{
    HuSprGrpAttrSet(DlxGrp[idx], 4);
    if (member1 != -1) {
        HuSprAttrReset(DlxGrp[idx], member1, 4);
    }
    if (member2 != -1) {
        HuSprAttrReset(DlxGrp[idx], member2, 4);
    }
}

/* Sprite slot record and scale helper: finds the DlxSprOfs slot for group DlxGrp[grpIdx] and sprite sprNo, or the first free slot. Stores altIdx's group, the group, sprNo, posX and posY there. Then scales: sprNo -1 scales the whole group, otherwise member sprNo, both axes by scale. */
void fn_1_3E2C(s16 grpIdx, s16 sprNo, f32 posX, f32 posY, f32 scale, s16 altIdx)
{
    DlxSprOfsSet(DlxGrp[grpIdx], sprNo, DlxGrp[altIdx], posX, posY);
    if (sprNo == -1) {
        HuSprGrpScaleSet(DlxGrp[grpIdx], scale, scale);
    } else {
        HuSprScaleSet(DlxGrp[grpIdx], sprNo, scale, scale);
    }
}

/* Slot release: clears unk00 of every DlxSprOfs slot that is in use for group DlxGrp[grpIdx] and sprite sprNo. */
void fn_1_3FD0(s16 grpIdx, s16 sprNo)
{
    DlxSprOfsReset(DlxGrp[grpIdx], sprNo);
}

/* Same as DlxSprOfsClear. */
void fn_1_406C(void)
{
    DlxSprOfsClear();
}

/* Sprite priority setter: sets prio on every member of group DlxGrp[grpIdx], up to the member count (sprNum) of its HuSprGrpData entry. */
void fn_1_40B4(s16 grpIdx, s16 prio)
{
    HUSPR_GROUP *grp;
    s16 i;

    grp = &HuSprGrpData[DlxGrp[grpIdx]];
    for (i = 0; i < grp->sprNum; i++) {
        HuSprPriSet(DlxGrp[grpIdx], i, prio);
    }
}

/* Sets the bank of group DlxGrp[arg1]. */
void fn_1_4158(s16 arg1, s16 arg2, s16 arg3)
{
    HuSprBankSet(DlxGrp[arg1], arg2, arg3);
}

/* Group path interpolation: cur runs from 0 to end. Without to, the position lerps from from to mid; with to, it lerps from to mid over the first half and mid to to over the second. cur at or below 0 copies from, at or past end copies the last point. The result x, y set the group position and z sets its scale on both axes. */
void fn_1_41A4(s16 grpIdx, s16 cur, s16 end, HuVecF *from, HuVecF *mid, HuVecF *to)
{
    HuVecF v;

    if (!to) {
        if (cur <= 0) {
            memcpy(&v, from, sizeof(HuVecF));
        } else if (cur >= end) {
            memcpy(&v, mid, sizeof(HuVecF));
        } else {
            v.x = DlxEaseOut(from->x, mid->x, cur, end);
            v.y = DlxEaseOut(from->y, mid->y, cur, end);
            v.z = DlxEaseOut(from->z, mid->z, cur, end);
        }
    } else {
        if (cur <= 0) {
            memcpy(&v, from, sizeof(HuVecF));
        } else if (cur >= end) {
            memcpy(&v, to, sizeof(HuVecF));
        } else if (cur <= end / 2) {
            v.x = DlxEaseOut(from->x, mid->x, cur, end / 2);
            v.y = DlxEaseOut(from->y, mid->y, cur, end / 2);
            v.z = DlxEaseOut(from->z, mid->z, cur, end / 2);
        } else {
            v.x = DlxEaseOut(mid->x, to->x, cur - end / 2, end / 2);
            v.y = DlxEaseOut(mid->y, to->y, cur - end / 2, end / 2);
            v.z = DlxEaseOut(mid->z, to->z, cur - end / 2, end / 2);
        }
    }
    HuSprGrpPosSet(DlxGrp[grpIdx], v.x, v.y);
    HuSprGrpScaleSet(DlxGrp[grpIdx], v.z, v.z);
}

/* Sets the 16-bit value through the module object's motion-id pointer. */
void DlxPageStatSet(s16 arg1)
{
    OMOBJ *work;

    work = DlxPageObj;
    *work->mtnId = arg1;
}

/* Returns 1 once the module object's work[0] has reached 10. */
s16 DlxPageReadyCheck(void)
{
    OMOBJ *work;

    work = DlxPageObj;
    if ((u32) work->work[0] >= 10) {
        return 1;
    }
    return 0;
}

/* Module hand-off wait: clears the module object's motion value, work[0-3] and objFunc, sets objFunc to func, then sleeps a frame at a time until the motion value is nonzero. */
void DlxPageExec(OMOBJFUNC func)
{
    OMOBJ *obj = DlxPageObj;

    DlxPageStatSet(0);
    obj->work[0] = 0;
    obj->work[1] = 0;
    obj->work[2] = 0;
    obj->work[3] = 0;
    obj->objFunc = func;
    while (obj->mtnId[0] == 0) {
        HuPrcVSleep();
    }
}

/* Module object spawn: adds the two plain objects DlxPageObj and DlxSlotObj in the object manager DlxObjMan (prio 0x1000, 2 models, 2 motions, no group, no callback), then adds DlxCursorObj the same way with fn_1_3B78 as its callback. */
void DlxObjInit(void)
{
    DlxPageObj = omAddObjEx(DlxObjMan, 0x1000, 2, 2, -1, NULL);
    DlxSlotObj = omAddObjEx(DlxObjMan, 0x1000, 2, 2, -1, NULL);
    DlxCursorObj = omAddObjEx(DlxObjMan, 0x1000, 2, 2, -1, fn_1_3B78);
}

/* Model camera and attribute setter: on mode 0 model 0 of DlxStageObj gets camera bit 1, models 0-3 attr reset and models 5-7 attr set; mode 1 swaps the set and reset. Each model gets a Hu3DMotionShiftSet with attr 0x40001 and its motion id. */
void DlxStageSet(s16 mode)
{
    OMOBJ *obj;
    s16 i;

    obj = DlxStageObj;
    if (mode == 0) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrReset(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        }
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrSet(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], 0.0f, 0.0f, 0x40000001);
        }
    }
    if (mode == 1) {
        Hu3DModelCameraInfoSet(obj->mdlId[0], 1);
        for (i = 0; i < 4; i++) {
            Hu3DModelAttrSet(obj->mdlId[i], 1);
            Hu3DMotionShiftSet(obj->mdlId[i], obj->mtnId[i], 0.0f, 0.0f, 0x40000001);
        }
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(obj->mdlId[i + 5], 1);
            Hu3DMotionShiftSet(obj->mdlId[i + 5], obj->mtnId[i + 5], 0.0f, 0.0f, 0x40000001);
        }
    }
}

/* Init objfunc of DlxStageObj: creates the seven stage models (0xB30000 to 6) with their motions, the shadow map on
 * model 1 and the camera of model 0. Models 0 to 3 are shown, 5 to 7 hidden. */
void DlxStageInit(OMOBJ *obj)
{
    s16 i;

    for (i = 0; i < 4; i++) {
        obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(i + 0xB30000, HU_MEMNUM_OVL, 2));
        obj->mtnId[i] = Hu3DMotionIDGet(obj->mdlId[i]);
    }
    for (i = 0; i < 3; i++) {
        obj->mdlId[i + 5] = Hu3DModelCreate(HuDataSelHeapReadNum(i + 0xB30000 + 4, HU_MEMNUM_OVL, 2));
        obj->mtnId[i + 5] = Hu3DMotionIDGet(obj->mdlId[i + 5]);
    }
    Hu3DModelShadowMapSet(obj->mdlId[1]);
    DlxStageSet(0);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Sets (arg1 == 0) or resets the attribute 1 of the object's first model. */
void DlxGuideShow(s16 arg1)
{
    OMOBJ *obj;

    obj = DlxGuideObj;
    if (arg1 == 0) {
        Hu3DModelAttrSet(obj->mdlId[0], 1);
    } else {
        Hu3DModelAttrReset(obj->mdlId[0], 1);
    }
}

void fn_1_4D7C(OMOBJ *obj)
{
    HuVecF path[2] = { { 0.0f, 0.0f, 300.0f }, { -290.0f, 0.0f, 800.0f } };

    DlxModelMoveLineTurn(obj->mdlId[0], &path[0], &path[1], (f32) obj->work[0], 60.0f, 30.0f);
    if (++obj->work[0] > 90) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 10.0f, 0x40000001);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

/* Model motion shift and wait: on the object in DlxGuideObj, shifts model 0 to motion 1 over 0 to 10 (attr 0x40000001) at speed 2, zeroes work[0] and sets objFunc to fn_1_4D7C, then sleeps a frame at a time until objFunc is cleared. */
void DlxGuideWalk(void)
{
    OMOBJ *obj;

    obj = DlxGuideObj;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[1], 0.0f, 10.0f, 0x40000001);
    Hu3DMotionShiftSpeedSet(obj->mdlId[0], 2.0f);
    obj->work[0] = 0;
    obj->objFunc = fn_1_4D7C;
    while ((u32) obj->objFunc != 0) {
        HuPrcVSleep();
    }
}

void fn_1_4F28(OMOBJ *obj)
{
    if (Hu3DMotionEndCheck(obj->mdlId[0])) {
        Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[obj->work[0]], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
        obj->work[0] = 0;
        obj->objFunc = NULL;
    }
}

void fn_1_4FB0(s16 motion, f32 time, u32 attr, s16 next)
{
    OMOBJ *obj = DlxGuideObj;

    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[motion], 0.0f, time, attr);
    if (next != -1) {
        obj->work[0] = next;
        obj->objFunc = (OMOBJFUNC)fn_1_4F28;
    }
}

void DlxGuideTalk(s16 mode)
{
    OMOBJ *obj;

    if (mode == 1) {
        HuAudFXPlay(0x347);
    }
    if (mode == 2) {
        HuAudFXPlay(0x348);
    }
    if (mode == 3) {
        HuAudFXPlay(0x349);
    }
    obj = DlxGuideObj;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], 0.0f, 10.0f, 0);
    obj->work[0] = 0;
    obj->objFunc = (OMOBJFUNC)fn_1_4F28;
}

/* Init objfunc of the guide object (DlxGuideObj): creates the guide model and its three motions, puts
 * it on the shadow layer and places it (a different spot when the menu is entered fresh). */
void DlxGuideInit(OMOBJ *obj)
{
    s16 i;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB30007, HU_MEMNUM_OVL, 2));
    for (i = 0; i < 3; i++) {
        obj->mtnId[i] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB30008 + i, HU_MEMNUM_OVL, 2));
    }
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(obj->mdlId[0]);
    if (DlxEvtNo == 0) {
        Hu3DModelPosSet(obj->mdlId[0], 0.0f, 0.0f, 300.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    } else {
        Hu3DModelPosSet(obj->mdlId[0], -290.0f, 0.0f, 800.0f);
        Hu3DModelRotSet(obj->mdlId[0], 0.0f, 30.0f, 0.0f);
        Hu3DModelScaleSet(obj->mdlId[0], 1.45f, 1.45f, 1.45f);
    }
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

/* Shows (mode != 0) or hides all walkers; hiding also stops their object function. */
void DlxWalkerShow(s16 mode)
{
    MDMIC_WALKER *w = NULL;
    s16 i;

    if (mode == 0) {
        DlxWalkerObj->objFunc = NULL;
    }
    for (i = 0, w = DlxWalker; i < 8; i++, w++) {
        if (mode == 0) {
            Hu3DModelAttrSet(w->model, 1);
        } else {
            Hu3DModelAttrReset(w->model, 1);
        }
    }
}

/* Walker step: state 0 picks a random next state (1 wait, 2 walk to a random point around center, 3 turn),
   1 waits, 2 walks pathA -> pathB with DlxModelMoveLineTurn, 3 eases the yaw from motStart to motEnd. */
void fn_1_53D8(MDMIC_WALKER *walker, s16 stateNum, HuVecF *center, float radius)
{
    HuVecF v;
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
                    Hu3DMotionShiftSet(walker->model, walker->mtn[0], 0.0f, 10.0f, 0x40000001);
                    ang = 1.0f + frandf();
                    Hu3DMotionShiftSpeedSet(walker->model, ang);
                } else {
                    Hu3DMotionShiftSet(walker->model, walker->mtn[1], 0.0f, 10.0f, 0x40000001);
                }
            } else {
                Hu3DMotionShiftSet(walker->model, walker->mtn[0], 0.0f, 10.0f, 0x40000001);
                ang = 1.0f + frandf();
                Hu3DMotionShiftSpeedSet(walker->model, ang);
            }
            break;
        case 1:
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 2:
            DlxModelMoveLineTurn(walker->model, &walker->pathA, &walker->pathB, walker->subState, walker->timer, 30.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
        case 3:
            ang = DlxLerp(walker->motStart, walker->motEnd, walker->subState, walker->timer);
            Hu3DModelRotSet(walker->model, 0.0f, ang, 0.0f);
            if (++walker->subState > walker->timer) {
                walker->state = 0;
            }
            break;
    }
}

/* The two ends of the way of walker 3. */
HuVecF DlxWalkerCrossPos[2] = {
    { 1000.0f, 0.0f, 0.0f },
    { -1000.0f, 0.0f, 0.0f },
};
/* Home of walkers 0 to 2. */
HuVecF DlxWalkerPos[3] = {
    { 60.0f, 710.0f, -940.0f },
    { -125.0f, 0.0f, -715.0f },
    { -490.0f, 0.0f, -400.0f },
};

/* Walker objfunc: walkers 0 and 1 stay in place and play a random motion now and then; walker 2 wanders within
 * radius 100; walker 3 crosses between the two DlxWalkerCrossPos points and rests 3600 frames. */
void DlxWalkerMain(OMOBJ *obj)
{
    MDMIC_WALKER *w;
    s16 i;
    s16 no;
    float speed;

    for (i = 0; i < 2; i++) {
        w = &DlxWalker[i];
        switch (w->state) {
            case 0:
                w->subState = 0;
                w->timer = frandmod(300) + 300;
                w->state = 1;
                no = frandmod(4);
                speed = 1.0f + frandf();
                if (no == 0) {
                    w->state = 2;
                    Hu3DMotionShiftSet(w->model, w->mtn[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
                    Hu3DMotionSpeedSet(w->model, speed);
                } else {
                    Hu3DMotionShiftSet(w->model, w->mtn[no], 0.0f, 10.0f, 0);
                    Hu3DMotionSpeedSet(w->model, speed);
                }
                break;
            case 1:
                if (Hu3DMotionEndCheck(w->model)) {
                    w->state = 2;
                    w->subState = 0;
                    w->timer = 30;
                    Hu3DMotionShiftSet(w->model, w->mtn[0], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
                }
                break;
            case 2:
                if (++w->subState > w->timer) {
                    w->state = 0;
                }
                break;
        }
    }
    i = 2;
    w = &DlxWalker[i];
    fn_1_53D8(w, 3, &DlxWalkerPos[2], 100.0f);
    i = 3;
    w = &DlxWalker[i];
    switch (w->state) {
        case 0:
            w->state = 1;
            w->subState = 0;
            w->timer = 900;
            w->side = frandmod(2);
            if (w->side == 0) {
                Hu3DModelPosSetV(w->model, &DlxWalkerCrossPos[0]);
            } else {
                Hu3DModelPosSetV(w->model, &DlxWalkerCrossPos[1]);
            }
            Hu3DModelAttrReset(w->model, 1);
            break;
        case 1:
            if (w->side == 0) {
                DlxModelMoveLineTurn(w->model, &DlxWalkerCrossPos[0], &DlxWalkerCrossPos[1], w->subState, w->timer, 30.0f);
            } else {
                DlxModelMoveLineTurn(w->model, &DlxWalkerCrossPos[1], &DlxWalkerCrossPos[0], w->subState, w->timer, 30.0f);
            }
            if (++w->subState > w->timer) {
                w->state = 2;
                w->subState = 0;
                w->timer = 3600;
            }
            break;
        case 2:
            if (++w->subState > w->timer) {
                w->state = 0;
            }
            break;
    }
}

/* Init objfunc of DlxWalkerObj: two owner models with their motions, then eight walkers (0 and 1 of the first kind, the
 * others of the second) at a random scale. Walkers 0 to 2 stand at DlxWalkerPos, walker 3 waits far away. */
void DlxWalkerInit(OMOBJ *obj)
{
    MDMIC_WALKER *w;
    s16 i;
    float val;

    obj->mdlId[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB3000E, HU_MEMNUM_OVL, 2));
    obj->mdlId[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xB3000B, HU_MEMNUM_OVL, 2));
    obj->mtnId[0] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB3000F, HU_MEMNUM_OVL, 2));
    obj->mtnId[1] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB30010, HU_MEMNUM_OVL, 2));
    obj->mtnId[2] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB30011, HU_MEMNUM_OVL, 2));
    obj->mtnId[3] = Hu3DJointMotion(obj->mdlId[0], HuDataSelHeapReadNum(0xB30012, HU_MEMNUM_OVL, 2));
    obj->mtnId[4] = Hu3DJointMotion(obj->mdlId[1], HuDataSelHeapReadNum(0xB3000C, HU_MEMNUM_OVL, 2));
    obj->mtnId[5] = Hu3DJointMotion(obj->mdlId[1], HuDataSelHeapReadNum(0xB3000D, HU_MEMNUM_OVL, 2));
    for (i = 0, w = DlxWalker; i < 8; i++, w++) {
        if (i == 0 || i == 1) {
            w->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB3000E, HU_MEMNUM_OVL, 2));
            w->mtn[0] = obj->mtnId[0];
            w->mtn[1] = obj->mtnId[1];
            w->mtn[2] = obj->mtnId[2];
            w->mtn[3] = obj->mtnId[3];
        } else {
            w->model = Hu3DModelCreate(HuDataSelHeapReadNum(0xB3000B, HU_MEMNUM_OVL, 2));
            w->mtn[0] = obj->mtnId[4];
            w->mtn[1] = obj->mtnId[5];
        }
        val = 1.0f + 0.2f * frandf();
        Hu3DModelPosSet(w->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(w->model, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(w->model, val, val, val);
        Hu3DModelAttrSet(w->model, 1);
        Hu3DMotionShiftSet(w->model, w->mtn[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    }
    for (i = 0; i < 2; i++) {
        w = &DlxWalker[i];
        val = 40.0f * frandf() - 20.0f;
        Hu3DModelPosSetV(w->model, &DlxWalkerPos[i]);
        Hu3DModelRotSet(w->model, 0.0f, val, 0.0f);
        Hu3DModelAttrReset(w->model, 1);
        Hu3DMotionShiftSet(w->model, w->mtn[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
        if (i == 1) {
            Hu3DModelShadowSet(w->model);
        }
    }
    i = 2;
    w = &DlxWalker[i];
    val = 360.0f * frandf();
    Hu3DModelPosSetV(w->model, &DlxWalkerPos[i]);
    Hu3DModelRotSet(w->model, 0.0f, val, 0.0f);
    Hu3DModelAttrReset(w->model, 1);
    Hu3DMotionShiftSet(w->model, w->mtn[0], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(w->model);
    i = 3;
    w = &DlxWalker[i];
    val = 360.0f * frandf();
    Hu3DModelPosSet(w->model, 0.0f, 0.0f, 10000.0f);
    Hu3DModelRotSet(w->model, 0.0f, val, 0.0f);
    Hu3DModelAttrReset(w->model, 1);
    Hu3DMotionShiftSet(w->model, w->mtn[1], 0.0f, 0.0f, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(w->model);
    Hu3DModelAttrSet(obj->mdlId[0], 1);
    Hu3DModelAttrSet(obj->mdlId[1], 1);
    obj->objFunc = DlxWalkerMain;
    omSetStatBit(obj, 0x100);
}

/* Stage model switch: mode 0 hides the two DlxWarpMdl models and clears DlxWarpCopyF. Otherwise it plays 0x38C and
   0x38F, shows them, sets the halfword at +0x58 of the first model's hook work, sets DlxWarpCopyF, waits a frame, hides
   models 0-4 of DlxStageObj and shows 5-8 (each shifted to its motion), hides the DlxGuideObj model and the eight walkers,
   and sleeps 300 frames. */
void DlxWarpExec(s16 mode)
{
    HU3D_MODEL *model = NULL;
    MDMIC_FXP *fx = NULL;
    s32 unused = 0;

    if (mode == 0) {
        Hu3DModelAttrSet(DlxWarpMdl[0], 1);
        Hu3DModelAttrSet(DlxWarpMdl[1], 1);
        DlxWarpCopyF = 0;
    } else {
        HuAudFXPlay(0x38C);
        HuAudFXPlay(0x38F);
        Hu3DModelAttrReset(DlxWarpMdl[0], 1);
        Hu3DModelAttrReset(DlxWarpMdl[1], 1);
        model = &Hu3DData[DlxWarpMdl[0]];
        fx = model->hookData;
        fx->state = 1;
        DlxWarpCopyF = 1;
        HuPrcVSleep();
        DlxStageSet(1);
        DlxGuideShow(0);
        DlxWalkerShow(0);
        HuPrcSleep(300);
    }
}

void DlxWarpHook(HU3D_MODEL *model, MDMIC_FXP *p)
{
    MDMIC_FXENT *ent;
    s16 i;
    float v;

    if (p->state == 0) {
        return;
    }
    p->attr = 12;
    if (p->state == 1) {
        p->variant = frandmod(4);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->on = 1;
            ent->pos[0] = (float)((i % 9) * 200 - 0x32A);
            ent->pos[1] = (float)(0x43C - (i / 9) * 200);
            ent->pos[2] = -300.0f;
            ent->vel[0] = 0.0f;
            ent->vel[1] = 0.0f;
            ent->vel[2] = 0.0f;
            ent->scale[0] = 0.0f;
            ent->scale[1] = 0.0f;
            ent->scale[2] = 0.0f;
            ent->unk2C[0][0] = ent->unk2C[0][1] = 0.0f;
            ent->unk2C[1][0] = ent->unk2C[1][1] = 0.0f;
            ent->unk2C[2][0] = ent->unk2C[2][1] = 0.0f;
            ent->unk2C[3][0] = ent->unk2C[3][1] = 0.0f;
            ent->color[0] = 0xFF;
            ent->color[1] = 0xFF;
            ent->color[2] = 0xFF;
            ent->color[3] = 0xFF;
            ent->time = 0;
            switch (p->variant) {
            case 0:
                ent->time = i * -1;
                break;
            case 1:
                ent->time = (0x50 - i) * -1;
                break;
            case 2:
                ent->time = i * -1;
                break;
            case 3:
                ent->time = (0x50 - i) * -1;
                break;
            default:
                ent->time = i * -1;
                break;
            }
            ent->dur = 60;
        }
        p->state = 2;
        p->time = 0;
        p->dur = 180;
    }
    if (p->state == 2) {
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            v = DlxEaseOut(0.0f, 450.0f, ent->time, ent->dur);
            ent->scale[0] = v;
            ent->scale[1] = v;
            ent->scale[2] = v;
            if (++ent->time > ent->dur) {
                ent->time = ent->dur + 10;
            }
        }
        if (++p->time > p->dur) {
            p->state = 3;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet(DlxWarpMdl[1], 1);
        }
    }
    if (p->state == 3) {
        v = DlxLerp(255.0f, 0.0f, p->time, p->dur);
        for (i = 0, ent = p->ent; i < p->cnt; i++, ent++) {
            ent->color[3] = (u8)v;
        }
        if (++p->time > p->dur) {
            p->state = 4;
            p->time = 0;
            p->dur = 60;
            Hu3DModelAttrSet(DlxWarpMdl[0], 1);
        }
    }
}

/* Copies the frame to the FB buffer when DlxWarpBuf is set and DlxWarpCopyF is 0. */
void fn_1_6B10(void)
{
    if ((u32) DlxWarpBuf != 0 && DlxWarpCopyF == 0) {
        Hu3DFbCopyExec(0, 0, 0x280, 0x1E0, 4, 1, DlxWarpBuf);
    }
}

void fn_1_6B7C(HU3D_MODEL *model, Mtx *mtx)
{
    Mtx pos;
    Mtx44 proj;

    if (DlxWarpBuf) {
        C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
        GXSetProjection(proj, GX_ORTHOGRAPHIC);
        Hu3DTexLoad(DlxWarpBuf, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TEXMAP0);
        GXSetNumChans(0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        PSMTXIdentity(pos);
        GXLoadPosMtxImm(pos, GX_PNMTX0);
        GXSetZCompLoc(GX_FALSE);
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetCullMode(GX_CULL_NONE);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(640.0f, 0.0f, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(640.0f, 480.0f, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(0.0f, 480.0f, 0.0f);
        GXTexCoord2f32(0.0f, 1.0f);
    }
}

/* Setup-scene effect: particle grid model plus the framebuffer-copy hook layer. */
void DlxWarpInit(void)
{
    ANIMDATA *anim;
    s16 m;

    fn_1_1F7E0(4);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xB30032, HU_MEMNUM_OVL, 2));
    m = DlxParticleCreate(anim, 0x51, (HU3D_PARTICLE_HOOK)DlxWarpHook, 1);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 7);
    DlxWarpMdl[0] = m;
    DlxWarpBuf = HuMemDirectMallocNum(0, GXGetTexBufferSize(320, 240, 4, 0, 0), HU_MEMNUM_OVL);
    Hu3DLayerHookSet(5, (HU3D_LAYER_HOOK)fn_1_6B10);
    m = Hu3DHookFuncCreate(fn_1_6B7C);
    Hu3DModelAttrSet(m, 1);
    Hu3DModelLayerSet(m, 6);
    DlxWarpMdl[1] = m;
    DlxWarpCopyF = 0;
}

/* Shutdown: stops the objfuncs of the module objects, hides all 43 sprite groups, closes the window and the
   guide, then waits 5 frames. */
void DlxClose(void)
{
    s16 i;

    DlxStageObj->objFunc = NULL;
    DlxGuideObj->objFunc = NULL;
    DlxWalkerObj->objFunc = NULL;
    DlxPageObj->objFunc = NULL;
    DlxSlotObj->objFunc = NULL;
    DlxCursorObj->objFunc = NULL;
    DlxSprOfsObj->objFunc = NULL;
    for (i = 0; i < 44; i++) {
        HuSprGrpAttrSet(DlxGrp[i], 4);
    }
    DlxHelpWinClose();
    DlxMesWinClose();
    HuPrcSleep(5);
}

/* Empty stub. */
void fn_1_7140(void)
{
}

/* Main process: runs the setup (DlxMenuMain), fades out, clears the minigame exit flags, then by result
   returns to the caller after banking the play count (0) or starts the picked board's minigame overlay once the
   preload is done (1). */
void DlxMenuProc(void)
{
    s16 result;
    OMOVLHIS *his;

    result = DlxMenuMain();
    if (DlxSeId[0] != -1) {
        HuAudFXFadeOut(DlxSeId[0], 1000);
        DlxSeId[0] = -1;
    }
    HuAudSStreamAllFadeOut(1000);
    WipeCreate(WIPE_MODE_IN + 1, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    MgInstExitF = 0;
    MgPauseExitF = 0;
    MgExitReq = 0;
    _ClearFlag(0x30001);
    _ClearFlag(0x30002);
    _ClearFlag(0x30003);
    _ClearFlag(0x30004);
    _ClearFlag(0x30005);
    switch (result) {
        case 0:
            DlxClose();
            OSReport("\n# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
            OSReport("# SAVE :: Mileage point (%5d)\n", GWMgPlayNumGet() * 10);
            OSReport("# !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n\n");
            GWBankStarAdd(GWMgPlayNumGet() * 10);
            SLSaveMode(0);
            omOvlReturnEx(1, 1);
            break;
        case 1:
            his = omOvlHisGet(0);
            omOvlHisChg(0, his->ovl, 1, DlxSetting.modeNo);
            _SetFlag(0x30001);
            if (DlxSetting.modeNo == 0) {
                MgModeWork[0] = 1;
                _SetFlag(0x30004);
            }
            DlxOvlDataReadWait();
            omOvlCallEx(DlxOvlTbl[DlxSetting.modeNo], 1, 0, 0);
            break;
    }
    HuPrcEnd();
    while (1) {
        HuPrcVSleep();
    }
}

/* Main process setup: object manager, default setup values, camera, light, shadow, the script/page/guide objects,
 * the hook model of the scene effect, the dialog window frame and the 3 D background sprite, then the main
 * process DlxMenuProc. */
void DlxInit(void)
{
    DlxObjMan = omInitObjMan(0x20, 0x2000);
    omGameSysInit(DlxObjMan);
    DlxWorkInit();
    DlxCameraInit();
    DlxLightInit();
    DlxShadowInit();
    DlxSprInit();
    DlxMesWinInit(10);
    DlxObjInit();
    DlxWarpInit();
    DlxSubHelpWinInit();
    DlxStageObj = omAddObjEx(DlxObjMan, 0x1000, 0x10, 0x10, -1, DlxStageInit);
    DlxGuideObj = omAddObjEx(DlxObjMan, 0x1000, 0x10, 0x10, -1, DlxGuideInit);
    DlxWalkerObj = omAddObjEx(DlxObjMan, 0x1000, 0x10, 0x10, -1, DlxWalkerInit);
    HuPrcChildCreate(DlxMenuProc, 0x3000, 0x3000, 0, DlxObjMan);
}

/* Module setup: logs the overlay state, frees the AR directories and starts DlxInit. */
void ObjectSetup(void)
{
    OSReport("# --------------------------------------------------\n");
    OSReport("# MARIO PARTY 7 :: MP7-SYS-\?\?\? MIC MODE\n");
    OSReport("# --------------------------------------------------\n");
    DlxEvtNo = omovlevtno;
    DlxEvtStat = omovlstat;
    if (DlxEvtNo == 0) {
        GWMgPlayNumSet(0);
    }
    DlxDataFree();
    DlxInit();
}

typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

/* REL entry: runs the static constructors, then the module setup. Same shape as REL/executor.c. */
s32 _prolog(void)
{
    const VoidFunc *ctors = _ctors;

    while (*ctors != 0) {
        (**ctors)();
        ctors++;
    }
    ObjectSetup();
    return 0;
}

/* REL exit: runs the static destructors. */
void _epilog(void)
{
    const VoidFunc *dtors = _dtors;

    while (*dtors != 0) {
        (**dtors)();
        dtors++;
    }
}

/* Places of the panels, pictures and characters: x, y, scale. */
HuVecF DlxLayoutTbl[52] = {
    { 288.0f, 92.0f, 1.0f }, { 288.0f, 164.0f, 1.0f }, { 288.0f, 236.0f, 1.0f }, { 288.0f, 308.0f, 1.0f },
    { 100.0f, 92.0f, 1.0f }, { 100.0f, 164.0f, 1.0f }, { 100.0f, 236.0f, 1.0f }, { 100.0f, 308.0f, 1.0f },
    { 246.0f, 104.0f, 0.65f }, { 330.0f, 104.0f, 0.65f }, { 414.0f, 104.0f, 0.65f }, { 498.0f, 104.0f, 0.65f },
    { 246.0f, 182.0f, 0.65f }, { 330.0f, 182.0f, 0.65f }, { 414.0f, 182.0f, 0.65f }, { 498.0f, 182.0f, 0.65f },
    { 246.0f, 260.0f, 0.65f }, { 330.0f, 260.0f, 0.65f }, { 414.0f, 260.0f, 0.65f }, { 498.0f, 260.0f, 0.65f },
    { 70.0f, 92.0f, 0.45f }, { 70.0f, 164.0f, 0.45f }, { 70.0f, 236.0f, 0.45f }, { 70.0f, 308.0f, 0.45f },
    { 130.0f, 92.0f, 0.45f }, { 130.0f, 164.0f, 0.45f }, { 130.0f, 236.0f, 0.45f }, { 130.0f, 308.0f, 0.45f },
    { 316.0f, 236.0f, 0.85f }, { 428.0f, 236.0f, 0.85f }, { 316.0f, 236.0f, 0.85f }, { 428.0f, 236.0f, 0.85f },
    { 316.0f, 236.0f, 0.85f }, { 428.0f, 236.0f, 0.85f }, { 744.0f, 92.0f, 1.0f }, { 744.0f, 164.0f, 1.0f },
    { 744.0f, 236.0f, 1.0f }, { 744.0f, 308.0f, 1.0f }, { 708.0f, 182.0f, 0.65f }, { 372.0f, 182.0f, 0.65f },
    { 708.0f, 236.0f, 0.85f }, { 372.0f, 236.0f, 0.85f }, { 160.0f, 92.0f, 1.0f }, { 160.0f, 164.0f, 1.0f },
    { 160.0f, 236.0f, 1.0f }, { 160.0f, 308.0f, 1.0f }, { 372.0f, 236.0f, 1.25f }, { -168.0f, 92.0f, 1.0f },
    { -168.0f, 164.0f, 1.0f }, { -168.0f, 236.0f, 1.0f }, { -168.0f, 308.0f, 1.0f }, { 708.0f, 236.0f, 1.25f },
};

/* Shared page layout animator step. Moves and scales the page sprite group a2 along the DlxLayoutTbl rows a4 -> a5
 * (-> a6 when a6 != -1) at the frame obj->work[0]; a3 selects the staggered form (20 frames, delayed by five
 * frames times the slot index obj->work[2]) over the plain 30 frame form, and obj->work[1] overrides the length. */
void fn_1_7E48(OMOBJ *obj, s16 a2, s16 a3, s16 a4, s16 a5, s16 a6)
{
    s16 time = obj->work[0];
    s16 dur = 30;
    s16 delay;

    if (a3) {
        dur = 20;
    }
    delay = 0;
    if (a3) {
        delay = obj->work[2];
    }
    if (a6 == -1) {
        fn_1_41A4(a2, time - delay * 5, dur, &DlxLayoutTbl[a4],
            &DlxLayoutTbl[a5], NULL);
    } else {
        fn_1_41A4(a2, time - delay * 5, dur, &DlxLayoutTbl[a4],
            &DlxLayoutTbl[a5], &DlxLayoutTbl[a6]);
    }
}

/* Page 6 element animator (panels 0-3 with their controller icons in groups 4-7 and 8-11). Mode 0 sets the page up (priorities, icon placement beside the
 * panel through the sprite offset registry, icon members by the slot state unk8) and slides it in, 3 slides it out
 * and hides everything again (clearing the registry), 1 and 2 slide between layouts. Returns 1 after 36 frames. */
s16 fn_1_8C8C(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            fn_1_40B4(i, 0x5A);
        }
        for (i = 0; i < 8; i++) {
            fn_1_40B4(i + 4, 0x50);
        }
        if (mode == 0) {
            for (i = 0; i < 4; i++) {
                HuSprBankSet(DlxGrp[i], 0, 0);
                fn_1_3C80(i, NULL, 1);
            }
            for (i = 0; i < 4; i++) {
                fn_1_3E2C(i + 4, -1, -30.0f, 0.0f, 0.45f, i);
                fn_1_3E2C(i + 8, -1, 30.0f, 0.0f, 0.45f, i);
                if (DlxPlayer[i].unk8 == 0) {
                    fn_1_3D6C(i + 4, 0, 2);
                    fn_1_3D6C(i + 8, 0, 2);
                }
                if (DlxPlayer[i].unk8 == 1) {
                    fn_1_3D6C(i + 4, 0, 1);
                    fn_1_3D6C(i + 8, 0, 2);
                }
                if (DlxPlayer[i].unk8 == 2) {
                    fn_1_3D6C(i + 4, 0, 1);
                    fn_1_3D6C(i + 8, 0, 1);
                }
            }
            fn_1_20CC(1);
        }
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, i + 0x22, (s32)i, -1);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, (s32)i, i + 0x22, -1);
        }
    }
    if (mode == 1) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, (s32)i, i + 4, -1);
        }
    }
    if (mode == 2) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, i + 4, (s32)i, -1);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 4; i++) {
                fn_1_3C80(i, NULL, 0);
            }
            for (i = 0; i < 8; i++) {
                fn_1_3C80(i + 4, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 6 input: D-pad moves the cursor between the four pad slots (up/down) and changes the selected pad's unk8
 * (left/right); the slot markers and the row sprites follow. */
void fn_1_9804(OMOBJ *obj)
{
    s16 lo;
    s16 hi;
    s16 i;

    lo = 0;
    hi = 3;
    obj->work[1] = 0;
    if (DlxSetting.unk7 == 0) {
        lo = 1;
        hi = 2;
    }
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_UP) {
            if (--DlxSetting.unk7 <= -1) {
                DlxSetting.unk7 += 4;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_DOWN) {
            if (++DlxSetting.unk7 >= 4) {
                DlxSetting.unk7 -= 4;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
        } else if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (HuPadStatGet(DlxSetting.unk7) == 0) {
                if (--DlxPlayer[DlxSetting.unk7].unk8 < lo) {
                    DlxPlayer[DlxSetting.unk7].unk8 += hi;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (HuPadStatGet(DlxSetting.unk7) == 0) {
                if (++DlxPlayer[DlxSetting.unk7].unk8 > 2) {
                    DlxPlayer[DlxSetting.unk7].unk8 -= hi;
                }
                obj->work[0] = 0;
                obj->work[1] = 1;
            }
        }
    }
    for (i = 1; i < 4; i++) {
        if (HuPadStatGet(i) != 0) {
            DlxPlayer[i].unk8 = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (DlxPlayer[i].unk8 == 0) {
            HuSprGrpAttrSet(DlxGrp[(s16)(i + 4)], 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 4)], 0, 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 4)], 2, 4);
            HuSprGrpAttrSet(DlxGrp[(s16)(i + 8)], 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 8)], 0, 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 8)], 2, 4);
        }
        if (DlxPlayer[i].unk8 == 1) {
            HuSprGrpAttrSet(DlxGrp[(s16)(i + 4)], 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 4)], 0, 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 4)], 1, 4);
            HuSprGrpAttrSet(DlxGrp[(s16)(i + 8)], 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 8)], 0, 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 8)], 2, 4);
        }
        if (DlxPlayer[i].unk8 == 2) {
            HuSprGrpAttrSet(DlxGrp[(s16)(i + 4)], 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 4)], 0, 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 4)], 1, 4);
            HuSprGrpAttrSet(DlxGrp[(s16)(i + 8)], 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 8)], 0, 4);
            HuSprAttrReset(DlxGrp[(s16)(i + 8)], 1, 4);
        }
    }
    DlxArrowHide();
    if (DlxSetting.unk7 == 0 || HuPadStatGet(DlxSetting.unk7) == 0) {
        DlxArrowShow(0xF, DlxSetting.unk7, 0.0f, -4.0f, 84.0f, 36.0f);
    } else {
        DlxArrowShow(3, DlxSetting.unk7, 0.0f, -4.0f, 84.0f, 36.0f);
    }
    if (obj->work[1] == 1) {
        DlxArrowPush();
    }
}

/* Page 4 init: resets the pop scales and installs the page 4 input objfunc. */
void fn_1_A524(OMOBJ *obj)
{
    DlxArrowScaleSet(1.0f);
    obj->objFunc = fn_1_9804;
    DlxPageStatSet(1);
}

void fn_1_A5B8(OMOBJ *obj)
{

    DlxArrowHide();
    obj->objFunc = NULL;
    DlxPageStatSet(1);
}

/* Page 6 step 0: counts the connected controllers into slot unk8 flags of the four human slots (slot 0 is always 1), then runs the animator in mode 0. */
void fn_1_A65C(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        DlxSetting.unk7 = 0;
        for (i = 0; i < 4; i++) {
            if (HuPadStatGet(i) == 0) {
                DlxPlayer[i].unk8 = 1;
            } else {
                DlxPlayer[i].unk8 = 0;
            }
        }
        DlxPlayer[0].unk8 = 1;
    }
    if (fn_1_8C8C(obj, 0)) {
        obj->objFunc = NULL;
        script = DlxPageObj;
        script->mtnId[0] = 1;
    }
}

/* Page 6 step 1: fills the eight slots (slot i and i + 4 share team i % 4, all COM) and sets comF from the slot unk8 mode, then runs the animator in mode 1. */
void fn_1_A760(OMOBJ *obj)
{
    OMOBJ *script;
    s16 i;

    if (obj->work[0] == 0) {
        for (i = 0; i < 4; i++) {
            DlxPlayer[i].team = i % 4;
            DlxPlayer[i].comF = 1;
            DlxPlayer[i].comDif = 1;
            DlxPlayer[i].order = (s16)i; // MATCH HACK
            DlxPlayer[i + 4].team = i % 4;
            DlxPlayer[i + 4].comF = 1;
            DlxPlayer[i + 4].comDif = 1;
            DlxPlayer[i + 4].order = i + 4;
            if (DlxPlayer[i].unk8 == 0) {
                DlxPlayer[i].comF = 1;
                DlxPlayer[i + 4].comF = 1;
            }
            if (DlxPlayer[i].unk8 == 1) {
                DlxPlayer[i].comF = 0;
                DlxPlayer[i + 4].comF = 1;
            }
            if (DlxPlayer[i].unk8 == 2) {
                DlxPlayer[i].comF = 0;
                DlxPlayer[i + 4].comF = 0;
            }
        }
    }
    if (fn_1_8C8C(obj, 1)) {
        obj->objFunc = NULL;
        script = DlxPageObj;
        script->mtnId[0] = 1;
    }
}

/* Page 6 step 2: clears unk7 on the first frame, then runs the animator in mode 2. */
void fn_1_AA3C(OMOBJ *obj)
{
    OMOBJ *script;

    if (obj->work[0] == 0) {
        DlxSetting.unk7 = 0;
    }
    if (fn_1_8C8C(obj, 2)) {
        obj->objFunc = NULL;
        script = DlxPageObj;
        script->mtnId[0] = 1;
    }
}

/* Clears the function and sets the motion id when fn_1_8C8C (kind 0) is nonzero. */
void fn_1_AAC0(OMOBJ *obj)
{
    if (fn_1_8C8C(obj, 3) != 0) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page 2 element animator (board panels 0xC-0x11 and the player slot panels): when work[0] is 0 it sets the board
 * panel priorities (the picked cruise on top), greys out cruises not unlocked (DlxModeOpen != 2) and in mode 0 shows the
 * panels. Mode 0 slides the board panels in, 3 slides them out together with the player panels, hiding each
 * player's character and slot sprites as its panel passes; at the end mode 3 hides the board, character and slot
 * groups and frees their offset slots. 1 and 2 finish at once. Returns 1 when done. */
s16 fn_1_AB28(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 2; i++) {
            fn_1_40B4(i + 0xC, i * 10 + 0x50);
        }
        fn_1_40B4(DlxSetting.modeNo + 0xC, 0x46);
        if (mode == 0) {
            for (i = 0; i < 2; i++) {
                fn_1_3C80(i + 0xC, NULL, 1);
            }
        }
    }
    if (mode == 0) {
        for (i = 0; i < 2; i++) {
            fn_1_7E48(obj, i + 0xC, 0, 0x28, 0x29, i + 0x1C);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 2; i++) {
            fn_1_7E48(obj, i + 0xC, 0, i + 0x1C, 0x29, 0x28);
        }
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, 0 + i, 1, i + 4, i + 0x2F, i + 4); // MATCH HACK
            if (obj->work[0] - i * 5 == 10) {
                if (DlxSetting.mode == 0) {
                    fn_1_3C80(DlxPlayer[i].charNo + 0x12, NULL, 0);
                    fn_1_2220(&DlxPlayer[i], 0, 0, 0);
                } else {
                    fn_1_3C80(DlxPlayer[i].charNo + 0x12, NULL, 0);
                    fn_1_2220(&DlxPlayer[i], 0, 0, 0);
                    fn_1_3C80(DlxPlayer[i + 4].charNo + 0x12, NULL, 0);
                    fn_1_2220(&DlxPlayer[i + 4], 0, 0, 0);
                }
            }
        }
    }
    if (mode == 1) {
        obj->work[0] = 40;
    }
    if (mode == 2) {
        obj->work[0] = 40;
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 2; i++) {
                fn_1_3C80(i + 0xC, NULL, 0);
            }
            for (i = 0; i < 12; i++) {
                fn_1_3C80(i + 0x12, NULL, 0);
                fn_1_3FD0(i + 0x12, -1);
            }
            for (i = 0; i < 8; i++) {
                fn_1_2220(&DlxPlayer[i], 0, 0, 0);
                fn_1_3FD0(i + 0x23, -1);
                fn_1_3FD0(33, i + 8);
            }
        }
        return 1;
    }
    return 0;
}

/* Page 2 input objfunc: the D-pad moves the board selection on a 2x3 grid (up/down by 3, left/right by 1, wrapping),
 * then refreshes the board sheet highlight and keeps group 42 hidden. */
void fn_1_BFB8(OMOBJ *obj)
{
    obj->work[1] = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
            if (--DlxSetting.modeNo <= -1) {
                DlxSetting.modeNo += 2;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
            if (++DlxSetting.modeNo >= 2) {
                DlxSetting.modeNo -= 2;
            }
            obj->work[0] = 0;
            obj->work[1] = 1;
            HuAudFXPlay(0x25);
        }
    }
    if (obj->work[1] == 1) {
        DlxModeNameShow(1);
    }
    fn_1_32D8(0, 0, 1);
}

/* Sets the object's function to fn_1_BFB8 and the motion id to 1. */
void fn_1_C274(OMOBJ *obj)
{
    obj->objFunc = (OMOBJFUNC) fn_1_BFB8;
    DlxPageStatSet(1);
}

/* Cursor hide objfunc (page 2): hides members 0 and 1 of panel group 42 and tells the script object to go on. */
void fn_1_C2AC(OMOBJ *obj)
{
    s16 grp = 34;

    HuSprAttrSet(DlxGrp[grp], 0, 4);
    HuSprAttrSet(DlxGrp[grp], 1, 4);
    obj->objFunc = NULL;
    DlxPageStatSet(1);
}

/* Page 2 step 0: resets the selection, parks the element sheet and slides the elements in. */
void fn_1_C350(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        DlxSetting.modeNo = 0;
        DlxModeNameShow(1);
    }
    if (fn_1_AB28(obj, 0)) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page 3 step 1: hides the member sheet group 33 and runs the animator in mode 1. */
void fn_1_C4D4(OMOBJ *obj)
{
    s16 grp;

    if (obj->work[0] == 0) {
        grp = 34;
        HuSprAttrSet(DlxGrp[grp], 0, 4);
        HuSprAttrSet(DlxGrp[grp], 1, 4);
    }
    if (fn_1_AB28(obj, 1)) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Same as fn_1_AAC0 with fn_1_AB28 kind 2. */
void fn_1_C59C(OMOBJ *obj)
{
    if (fn_1_AB28(obj, 2) != 0) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page 2 step 3: slides the elements out. */
void fn_1_C604(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        DlxModeNameShow(0);
    }
    if (fn_1_AB28(obj, 3)) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page element animator: mode 0 slides the four player panels and the two mode pictures in, 3 slides them
   out, 1 moves them to the side; past 35 frames mode 1 hides every sprite group and clears the offset slots.
   Returns 1 when done. */
s16 fn_1_C748(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, i + 4, i + 0x2A, -1); // MATCH HACK
        }
        for (i = 0; i < 6; i++) {
            fn_1_7E48(obj, i + 0xC, 0, i + 0x1C, 0x29, 0x2E);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, i + 0x2A, i + 4, -1); // MATCH HACK
        }
        for (i = 0; i < 6; i++) {
            fn_1_7E48(obj, i + 0xC, 0, 0x2E, 0x29, i + 0x1C);
        }
    }
    if (mode == 1) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, (s32)i, 1, i + 0x2A, i + 0x2F, -1); // MATCH HACK
        }
        for (i = 0; i < 6; i++) {
            fn_1_7E48(obj, i + 0xC, 0, 0x2E, 0x33, -1);
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 1) {
            for (i = 0; i < 44; i++) {
                HuSprGrpAttrSet(DlxGrp[i], 4);
            }
            DlxSprOfsClear();
        }
        return 1;
    }
    return 0;
}

/* Clears the object's function and sets the motion id to 1 when fn_1_C748 returns nonzero. */
void fn_1_C9F8(OMOBJ *obj)
{
    if (fn_1_C748(obj, 0) != 0) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page 2 step 3: slides the elements out. */
void fn_1_CA60(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        DlxModeNameShow(0);
    }
    if (fn_1_C748(obj, 1)) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Same as fn_1_AAC0 with fn_1_C748 kind 3. */
void fn_1_CBA4(OMOBJ *obj)
{
    if (fn_1_C748(obj, 3) != 0) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page animator that brings back the cruise choice after a minigame. The first frame rebuilds the whole layout: the
 * two cruise pictures, the four team panels with their controllers, characters, slot plates and tags. Mode 0 slides
 * panels and pictures in. Returns 1 after 36 frames. */
s32 fn_1_CC0C(OMOBJ *obj, s16 mode)
{
    s16 i;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 2; i++) {
            fn_1_40B4(i + 0xC, 0x50);
            fn_1_3C80(i + 0xC, NULL, 1);
        }
        for (i = 0; i < 4; i++) {
            fn_1_40B4(i, 0x5A);
            fn_1_3C80(i, NULL, 1);
        }
        for (i = 0; i < 4; i++) {
            fn_1_40B4(i + 4, 0x50);
            fn_1_40B4(i + 8, 0x50);
            fn_1_3E2C(i + 4, -1, -30.0f, 0.0f, 0.45f, i);
            fn_1_3E2C(i + 8, -1, 30.0f, 0.0f, 0.45f, i);
            if (DlxPlayer[i].unk8 == 0) {
                fn_1_3D6C(i + 4, 0, 2);
                fn_1_3D6C(i + 8, 0, 2);
            }
            if (DlxPlayer[i].unk8 == 1) {
                fn_1_3D6C(i + 4, 0, 1);
                fn_1_3D6C(i + 8, 0, 2);
            }
            if (DlxPlayer[i].unk8 == 2) {
                fn_1_3D6C(i + 4, 0, 1);
                fn_1_3D6C(i + 8, 0, 1);
            }
        }
        fn_1_20CC(1);
        for (i = 0; i < 4; i++) {
            fn_1_40B4(DlxPlayer[i].charNo + 0x12, 0x46);
            fn_1_40B4(DlxPlayer[i + 4].charNo + 0x12, 0x46);
            fn_1_3C80(DlxPlayer[i].charNo + 0x12, NULL, 1);
            fn_1_3C80(DlxPlayer[i + 4].charNo + 0x12, NULL, 1);
            fn_1_3E2C(DlxPlayer[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
            fn_1_3E2C(DlxPlayer[i + 4].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, DlxPlayer[i + 4].team);
            fn_1_3E2C(DlxPlayer[i].slot + 0x23, -1, -30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
            fn_1_3E2C(DlxPlayer[i + 4].slot + 0x23, -1, 30.0f, 0.0f, 0.45f, DlxPlayer[i + 4].team);
            fn_1_3E2C(33, DlxPlayer[i].slot + 8, -30.0f, 24.0f, 1.0f, DlxPlayer[i].team);
            fn_1_3E2C(33, DlxPlayer[i + 4].slot + 8, 30.0f, 24.0f, 1.0f, DlxPlayer[i + 4].team);
            if (DlxPlayer[i].comF == 0) {
                fn_1_2220(&DlxPlayer[i], 1, 0, 0);
            } else {
                fn_1_2220(&DlxPlayer[i], 1, 0, 2);
            }
            if (DlxPlayer[i + 4].comF == 0) {
                fn_1_2220(&DlxPlayer[i + 4], 1, 0, 0);
            } else {
                fn_1_2220(&DlxPlayer[i + 4], 1, 0, 2);
            }
        }
    }
    if (mode == 0) {
        for (i = 0; i < 4; i++) {
            obj->work[2] = i;
            fn_1_7E48(obj, i, 1, i + 0x2F, i + 4, -1);
        }
        for (i = 0; i < 2; i++) {
            fn_1_7E48(obj, i + 0xC, 0, 0x28, 0x29, i + 0x1C);
        }
    }
    if (++obj->work[0] > 35) {
        return 1;
    }
    return 0;
}

/* Page 2 step 2: slides the elements in without moving the group. */
void fn_1_F2F0(OMOBJ *obj)
{
    if (obj->work[0] == 0) {
        DlxModeNameShow(1);
    }
    if ((s16)fn_1_CC0C(obj, 0)) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page 8 slot list objfunc (script object DlxSlotObj): every slot whose DlxSlotMove state is 1 (sliding in) or -1 (sliding
 * out) moves its character group, its slot group and its slot marker along the DlxLayoutTbl rows (charNo + 0x1F ->
 * order + the first row of the party mode) over 10 frames, easing in or out and sinking the marker by a scale
 * term; when the ten frames are done the state becomes 2 (in) or -2 (out, which also resets the character
 * priority). */
void fn_1_F464(OMOBJ *obj)
{
    Vec out;
    s16 t;
    s16 pri;
    HUSPR_GROUP *grpData;
    s16 i;
    s16 k;
    s16 grp;
    MDMIC_PLAYER *p;
    Vec from;
    HUSPR_GROUP *grpData2;
    Vec to;
    s16 homeRow = 8;
    s16 k2;
    s16 dur;
    s16 grp2;
    s16 slotRow = 0x14;

    switch (DlxSetting.mode) {
        case 0:
            slotRow = 0x14;
            break;
        case 1:
            slotRow = 0x14;
            break;
        case 2:
            slotRow = 0x14;
            break;
    }
    for (i = 0; i < 8; i++) {
        p = &DlxPlayer[i];
        if (DlxSlotMove[i][0] == 1 || DlxSlotMove[i][0] == -1) {
            from.x = DlxLayoutTbl[homeRow + p->charNo].x;
            from.y = DlxLayoutTbl[homeRow + p->charNo].y;
            from.z = DlxLayoutTbl[homeRow + p->charNo].z;
            to.x = DlxLayoutTbl[slotRow + p->order].x;
            to.y = DlxLayoutTbl[slotRow + p->order].y;
            to.z = DlxLayoutTbl[slotRow + p->order].z;
            t = DlxSlotMove[p->slot][1];
            dur = 10;
            if (DlxSlotMove[i][0] == 1) {
                out.x = DlxEaseOut(from.x, to.x, t, dur);
                out.y = DlxEaseOut(from.y, to.y, t, dur);
                out.z = DlxEaseOut(from.z, to.z, t, dur);
            } else {
                out.x = DlxEaseIn(to.x, from.x, t, dur);
                out.y = DlxEaseIn(to.y, from.y, t, dur);
                out.z = DlxEaseIn(to.z, from.z, t, dur);
            }
            HuSprGrpPosSet(DlxGrp[p->charNo + 0x12], out.x, out.y);
            HuSprGrpScaleSet(DlxGrp[p->charNo + 0x12], out.z, out.z);
            HuSprGrpPosSet(DlxGrp[p->slot + 0x23], out.x, out.y);
            HuSprGrpScaleSet(DlxGrp[p->slot + 0x23], out.z, out.z);
            if (p->comF == 1) {
                if (DlxSlotMove[i][0] == 1) {
                    out.z = DlxEaseOut(-32.0f, 24.0f, t, dur);
                } else {
                    out.z = DlxEaseIn(24.0f, -32.0f, t, dur);
                }
            } else {
                if (DlxSlotMove[i][0] == 1) {
                    out.z = DlxEaseOut(-26.0f, 24.0f, t, dur);
                } else {
                    out.z = DlxEaseIn(-26.0f, -32.0f, t, dur);
                }
            }
            HuSprPosSet(DlxGrp[33], p->slot + 8, out.x, out.y + out.z);
            grp = p->charNo + 0x12;
            grpData = &HuSprGrpData[DlxGrp[grp]];
            for (k = 0; k < grpData->sprNum; k++) {
                HuSprPriSet(DlxGrp[grp], k, 0x32);
            }
            if (++DlxSlotMove[i][1] > 10) {
                if (DlxSlotMove[i][0] == 1) {
                    DlxSlotMove[i][0] = 2;
                } else {
                    DlxSlotMove[i][0] = -2;
                    pri = p->charNo + 0x3C;
                    grp2 = p->charNo + 0x12;
                    grpData2 = &HuSprGrpData[DlxGrp[grp2]];
                    for (k2 = 0; k2 < grpData2->sprNum; k2++) {
                        HuSprPriSet(DlxGrp[grp2], k2, pri);
                    }
                }
            }
        }
    }
}

/* Clears the eight byte pairs of DlxSlotMove to (-2, 0) and points DlxSlotObj's function at fn_1_F464. */
void fn_1_FD58(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        DlxSlotMove[i][0] = -2;
        DlxSlotMove[i][1] = 0;
    }
    DlxSlotObj->objFunc = (OMOBJFUNC) fn_1_F464;
}

/* Page 8 slot table check: returns 1 when the page object has finished, otherwise stops it once every slot is
 * unused or empty and returns 0. */
s16 fn_1_FDD4(void)
{
    s16 count = 4;
    s16 i;

    if (DlxSetting.mode == 2) {
        count = 8;
    }
    if (DlxSlotObj->objFunc == NULL) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (DlxSlotMove[i][0] != 2 && DlxSlotMove[i][0] != -2) {
            break;
        }
    }
    if (i == count) {
        DlxSlotObj->objFunc = NULL;
    }
    return 0;
}

/* Page 8 slot table check: returns 1 when the page object has finished or every slot is unused or empty. */
s16 fn_1_FEC0(void)
{
    s16 count = 4;
    s16 i;

    if (DlxSetting.mode == 2) {
        count = 8;
    }
    if (DlxSlotObj->objFunc == NULL) {
        return 1;
    }
    for (i = 0; i < count; i++) {
        if (DlxSlotMove[i][0] != 2 && DlxSlotMove[i][0] != -2) {
            break;
        }
    }
    if (i == count) {
        return 1;
    }
    return 0;
}

/* Page 8 slot table setter: stores val for slot *slot unless it already points that way (negative with -1,
 * positive with 1), and clears the second byte. */
void fn_1_FFA0(s8 *slot, s8 val)
{
    if (DlxSlotMove[*slot][0] >= 0 || val != -1) {
        if (DlxSlotMove[*slot][0] <= 0 || val != 1) {
            DlxSlotMove[*slot][0] = val;
            DlxSlotMove[*slot][1] = 0;
        }
    }
}

/* Page 8 element animator. Per mode: 0 and 2 slide the twelve character sprite groups (0x12..0x1D) in from the
 * DlxLayoutTbl rows 0x2B/0x2C, 3 slides them out again, 1 slides in the characters nobody picked and first places
 * the picked ones (character group, slot marker group and the slot's bank sprite of group 33) next to the team
 * group of their slot through the sprite offset registry. Mode 3 first undoes those registry entries and moves
 * the slot marker groups onto the characters. Returns 1 after 36 frames. */
s16 fn_1_10048(OMOBJ *obj, s16 mode)
{
    s16 k;
    s16 lo = 0;
    s16 hi = 4;
    s16 count = 4;
    HUSPR_GROUP *grp;
    s16 i;
    s16 j;

    if (obj->work[0] == 0) {
        if (mode == 0 || mode == 2) {
            HuAudFXPlay(0x2D);
        }
        if (mode == 1 || mode == 3) {
            HuAudFXPlay(0x2E);
        }
    }
    if (DlxSetting.mode == 2) {
        count = 8;
    }
    if (DlxSetting.mode == 1) {
        lo = 1;
        hi = 2;
    }
    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            grp = &HuSprGrpData[DlxGrp[(s16)(0x12 + i)]];
            for (j = 0; j < grp->sprNum; j++) {
                HuSprPriSet(DlxGrp[(s16)(0x12 + i)], j, 0x3C + i);
            }
        }
        if (mode == 0 || mode == 2) {
            for (i = 0; i < 12; i++) {
                fn_1_3C80(0x12 + i, NULL, 1);
            }
        }
        if (mode == 3) {
            for (i = 0; i < 8; i++) {
                fn_1_2220(&DlxPlayer[i], 0, 0, 0);
                fn_1_3FD0(i + 0x23, -1);
                fn_1_3FD0(33, i + 8);
            }
        }
        if (mode == 1) {
            switch (DlxSetting.mode) {
                case 0:
                    for (i = 0; i < 4; i++) {
                        fn_1_3E2C(DlxPlayer[i].charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                        fn_1_3E2C(DlxPlayer[i].slot + 0x23, -1, 0.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                        fn_1_3E2C(33, DlxPlayer[i].slot + 8, 0.0f, 24.0f, 1.0f, DlxPlayer[i].team);
                    }
                    break;
                case 1:
                    for (i = 0; i < 4; i++) {
                        if (DlxPlayer[i].order % 2 == 0) {
                            fn_1_3E2C(DlxPlayer[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                            fn_1_3E2C(DlxPlayer[i].slot + 0x23, -1, -30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                            fn_1_3E2C(33, DlxPlayer[i].slot + 8, -30.0f, 24.0f, 1.0f, DlxPlayer[i].team);
                        } else {
                            fn_1_3E2C(DlxPlayer[i].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                            fn_1_3E2C(DlxPlayer[i].slot + 0x23, -1, 30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                            fn_1_3E2C(33, DlxPlayer[i].slot + 8, 30.0f, 24.0f, 1.0f, DlxPlayer[i].team);
                        }
                    }
                    break;
                case 2:
                    for (i = 0; i < 4; i++) {
                        fn_1_3E2C(DlxPlayer[i].charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                        fn_1_3E2C(DlxPlayer[i].slot + 0x23, -1, -30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                        fn_1_3E2C(33, DlxPlayer[i].slot + 8, -30.0f, 24.0f, 1.0f, DlxPlayer[i].team);
                        fn_1_3E2C(DlxPlayer[i + 4].charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                        fn_1_3E2C(DlxPlayer[i + 4].slot + 0x23, -1, 30.0f, 0.0f, 0.45f, DlxPlayer[i].team);
                        fn_1_3E2C(33, DlxPlayer[i + 4].slot + 8, 30.0f, 24.0f, 1.0f, DlxPlayer[i].team);
                    }
                    break;
            }
        }
    }
    if (mode == 0 || mode == 2) {
        for (i = 0; i < 12; i++) {
            fn_1_7E48(obj, 0x12 + i, 0, 0x26, 0x27, 8 + i);
        }
    }
    if (mode == 3) {
        for (i = 0; i < 12; i++) {
            fn_1_7E48(obj, 0x12 + i, 0, 8 + i, 0x27, 0x26);
        }
    }
    if (mode == 1) {
        for (i = 0; i < 12; i++) {
            for (k = 0; k < count; k++) {
                if (i == DlxPlayer[k].charNo) {
                    break;
                }
            }
            if (k == count) {
                fn_1_7E48(obj, 0x12 + i, 0, 8 + i, 0x27, 0x26);
            }
        }
    }
    if (++obj->work[0] > 35) {
        if (mode == 3) {
            for (i = 0; i < 12; i++) {
                fn_1_3C80(0x12 + i, NULL, 0);
            }
        }
        return 1;
    }
    return 0;
}

/* Per slot sprite state of the player pages (fn_1_2220 with fixed flags): mode 0 hides the slot marker, 1 shows
 * the second marker member and the badge, 2 and 4 show the first member and the badge banked by COM level, 3 shows
 * the first member only. The slot table entry DlxSlotMove (see fn_1_FFA0) is set to -1 for modes 0 to 2 and to 1 for
 * 3 and 4. */
void fn_1_123B4(MDMIC_PLAYER *player, s8 mode)
{
    switch (mode) {
        case 0:
            fn_1_2220(player, 0, 0, 0);
            fn_1_FFA0(&player->slot, -1);
            break;
        case 1:
            fn_1_2220(player, 0, 1, 1);
            fn_1_FFA0(&player->slot, -1);
            break;
        case 2:
            fn_1_2220(player, 1, 0, 2);
            fn_1_FFA0(&player->slot, -1);
            break;
        case 3:
            fn_1_2220(player, 1, 0, 0);
            fn_1_FFA0(&player->slot, 1);
            break;
        case 4:
            fn_1_2220(player, 1, 0, 2);
            fn_1_FFA0(&player->slot, 1);
            break;
    }
}

/* Moves the cell cursor (12 cells, 4 per row) with the d-stick of pad, skipping to the next candidate. Returns 0 if the
 * cursor did not move, 1 if it did. */
s16 fn_1_13464(s8 pad, MDMIC_SETTING *rules)
{
    s16 ret = 1;
    s16 j;
    s16 dx = 0;
    s16 dy = 0;
    s16 idx = rules->unk5;

    if (HuPadDStkDown[pad] & PAD_BUTTON_UP) {
        dy = -1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_DOWN) {
        dy = 1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_LEFT) {
        dx = -1;
    } else if (HuPadDStkDown[pad] & PAD_BUTTON_RIGHT) {
        dx = 1;
    }
    if (dx == 0 && dy == 0) {
        return 0;
    }
    DlxCharUsedF[rules->unk5] = 0;
    while (TRUE) {
        idx += dx;
        idx = idx + dy * 4;
        if (idx <= -1) {
            idx += 12;
        }
        if (idx >= 12) {
            idx -= 12;
        }
        if (idx == rules->unk5) {
            break;
        }
        for (j = 0; j < 12; j++) {
            if (DlxCharUsedF[idx] == 0) {
                break;
            }
        }
        if (j != 12) {
            break;
        }
    }
    if (idx == rules->unk5) {
        ret = 0;
    }
    rules->unk5 = idx;
    DlxCharUsedF[rules->unk5] = 1;
    return ret;
}

/* Page 8 step 0: on the first frame frees every cell, resets the 8 slots to human setup (comDif 1, charNo = slot,
 * unk9 = 0) and installs the page animator, then runs the page 8 animator in mode 0. */
void fn_1_13648(OMOBJ *obj)
{
    OMOBJ *guide;
    MDMIC_PLAYER *p;
    s16 i;
    s16 j;
    s16 k;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            DlxCharUsedF[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            p = &DlxPlayer[i];
            p->comDif = 1;
            p->charNo = i;
            p->unk9 = 0;
        }
        fn_1_FD58();
    }
    if (fn_1_10048(obj, 0)) {
        obj->objFunc = NULL;
        guide = DlxPageObj;
        guide->mtnId[0] = 1;
    }
}

/* Page 8 step 1: once every used slot (4, or 8 in mode 2) is placed (DlxSlotMove[i][0] is 2 or -2) it releases the page
 * animator; otherwise it keeps running the page 8 animator in mode 1. */
void fn_1_1379C(OMOBJ *obj)
{
    s16 run;
    s16 unused = 4;
    s16 count = 4;
    s16 i;

    if (DlxSetting.mode == 2) {
        count = 8;
    }
    if (DlxSlotObj->objFunc == NULL) {
        run = 1;
    } else {
        for (i = 0; i < count; i++) {
            if (DlxSlotMove[i][0] != 2 && DlxSlotMove[i][0] != -2) {
                break;
            }
        }
        if (i == count) {
            DlxSlotObj->objFunc = NULL;
        }
        run = 0;
    }
    if (run) {
        if (fn_1_10048(obj, 1)) {
            obj->objFunc = NULL;
            DlxPageStatSet(1);
        }
    }
}

/* Page 8 step 2: like step 0 but only clears the cells and the slot placement (unk9), then runs the page 8 animator
 * in mode 2. */
void fn_1_138E8(OMOBJ *obj)
{
    MDMIC_PLAYER *p;
    s16 i;
    s16 j;
    s16 k;

    if (obj->work[0] == 0) {
        for (i = 0; i < 12; i++) {
            DlxCharUsedF[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            p = &DlxPlayer[i];
            p->unk9 = 0;
        }
        fn_1_FD58();
    }
    if (fn_1_10048(obj, 2)) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Same as fn_1_AAC0 with fn_1_10048 kind 3. */
void fn_1_13A2C(OMOBJ *obj)
{
    if (fn_1_10048(obj, 3) != 0) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

void fn_1_13A94(MDMIC_PLAYER *player)
{
    s16 i;

    for (i = 0; i < 12; i++) {
        if (DlxCharUsedF[i] == 0) {
            DlxCharUsedF[i] = 1;
            break;
        }
    }
    player->charNo = i;
    fn_1_123B4(player, 1);
}

/* Page 8b main objfunc A (character pick for the human slots, one cooldown counter work[slot] per pad). unk9 is the
 * slot state: 0 browsing the character cells (d-stick via fn_1_13464, A takes the cell unless it is a locked
 * character, then goes to the COM level state, or straight to "ready" for a COM slot), 1 choosing the COM level
 * (left/right, A confirms, B goes back), 2 ready (B releases the pick; in mode 2 the second slot of the pair is
 * handled through the flag). Afterwards DlxSetting.unk5 is set to 1 when every human slot is ready, which also makes
 * the next input pass run at once. */
void fn_1_13B30(OMOBJ *obj)
{
    MDMIC_PLAYER *p;
    s16 n;
    s16 flag;
    s16 i;
    s16 ch;

    n = 3;
    if (DlxComDifMaxF == 1) {
        n = 4;
    }
    for (i = 0; i < 4; i++) {
        p = &DlxPlayer[i];
        if (p->comF == 1) {
            continue;
        }
        flag = 0;
        if (p->unk9 == 2 && DlxSetting.mode == 2) {
            flag = 1;
            p = &DlxPlayer[i + 4];
        }
        if (++obj->work[i] <= 10) {
            continue;
        }
        obj->work[i] = 100;
        switch (p->unk9) {
            case 0:
                if (fn_1_13464(p->padNo, (MDMIC_SETTING *)p)) {
                    fn_1_123B4(p, 1);
                    obj->work[i] = 0;
                    HuAudFXPlay(0x25);
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_A) {
                    if (p->charNo == 10 && DlxChar10OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    if (p->charNo == 11 && DlxChar11OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    ch = p->charNo;
                    DlxCharSePlay(ch);
                    DlxCharUsedF[p->charNo] = 1;
                    p->unk9 = 2;
                    if (p->comF == 1) {
                        p->unk9 = 1;
                    }
                    if (p->unk9 == 2) {
                        if (flag == 0 && DlxSetting.mode == 2) {
                            fn_1_13A94(&DlxPlayer[i + 4]);
                        }
                        fn_1_123B4(p, 3);
                    } else {
                        fn_1_123B4(p, 2);
                        fn_1_2590(p);
                    }
                    obj->work[i] = 0;
                } else if (flag == 1) {
                    if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                        HuAudFXPlay(0x28);
                        DlxCharUsedF[p->charNo] = 0;
                        p->unk9 = 0;
                        fn_1_123B4(p, 0);
                        obj->work[i] = 0;
                        p = &DlxPlayer[i];
                        DlxCharUsedF[p->charNo] = 1;
                        p->unk9 = 0;
                        fn_1_123B4(p, 1);
                    }
                }
                break;
            case 1:
                if (HuPadDStkDown[p->padNo] & PAD_BUTTON_LEFT) {
                    if (--p->comDif <= -1) {
                        p->comDif += n;
                    }
                    fn_1_123B4(p, 2);
                    fn_1_2788(p, 0);
                    obj->work[i] = 0;
                } else if (HuPadDStkDown[p->padNo] & PAD_BUTTON_RIGHT) {
                    if (++p->comDif >= n) {
                        p->comDif -= n;
                    }
                    fn_1_123B4(p, 2);
                    fn_1_2788(p, 1);
                    obj->work[i] = 0;
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_A) {
                    HuAudFXPlay(0x26);
                    p->unk9 = 2;
                    fn_1_123B4(p, 4);
                    fn_1_26E4(p);
                    obj->work[i] = 0;
                } else if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    p->unk9 = 0;
                    fn_1_123B4(p, 1);
                    fn_1_26E4(p);
                    obj->work[i] = 0;
                }
                break;
            case 2:
                if (HuPadBtnDown[p->padNo] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    if (p->comF == 0) {
                        p->unk9 = 0;
                        fn_1_123B4(p, 1);
                        obj->work[i] = 0;
                    } else if (p->comF == 1) {
                        p->unk9 = 1;
                        fn_1_123B4(p, 2);
                        fn_1_2590(p);
                        obj->work[i] = 0;
                    }
                }
                break;
        }
    }
    n = 4;
    if (DlxSetting.mode == 2) {
        n = 8;
    }
    DlxSetting.unk5 = 0;
    if (DlxPlayer[0].unk9 == 0) {
        DlxSetting.unk5 = -1;
    }
    for (i = 0; i < n; i++) {
        if (DlxPlayer[i % 4].comF == 0 && DlxPlayer[i].unk9 != 2) {
            break;
        }
    }
    if (i == n) {
        DlxSetting.unk5 = 1;
    }
    if (DlxSetting.unk5 == 1) {
        obj->work[0] = 100;
    }
}

/* Page 8b init objfunc B: for each of the 4 human setup slots, assigns the first free cell if the slot is unplaced
 * (unk9 == 0), or, if it is placed (unk9 == 1), refreshes its sprite group from the cell group and sets the face/ready
 * banks. Then switches to the page 8b main objfunc (fn_1_13B30) and sets the guide motion. */
void fn_1_146E8(OMOBJ *obj)
{
    MDMIC_PLAYER *p;
    OMOBJ *guide;
    s16 j;
    s16 i;

    for (i = 0; i < 4; i++) {
        p = &DlxPlayer[i];
        if (p->comF == 1) {
            continue;
        }
        if (p->unk9 == 2 && DlxSetting.mode == 2) {
            p = &DlxPlayer[i + 4];
        }
        if (p->unk9 == 0) {
            for (j = 0; j < 12; j++) {
                if (DlxCharUsedF[j] == 0) {
                    DlxCharUsedF[j] = 1;
                    break;
                }
            }
            p->charNo = j;
            fn_1_123B4(p, 1);
        } else if (p->unk9 == 1) {
            fn_1_2220(p, 1, 0, 2);
            fn_1_2590(p);
        }
    }
    obj->objFunc = fn_1_13B30;
    guide = DlxPageObj;
    guide->mtnId[0] = 1;
}

/* Page 8b exit objfunc: frees the cell of each unplaced slot (unk9 == 0), hides the ready markers of placed slots
 * (unk9 == 1), then ends itself and sets the guide motion. */
void fn_1_14C3C(OMOBJ *obj)
{
    MDMIC_PLAYER *p;
    s16 i;
    for (i = 0; i < 4; i++) {
        p = &DlxPlayer[i];
        if (p->comF == 1) {
            continue;
        }
        if (p->unk9 == 2 && DlxSetting.mode == 2) {
            p = &DlxPlayer[i + 4];
        }
        if (p->unk9 == 0) {
            DlxCharUsedF[p->charNo] = 0;
            fn_1_123B4(p, 0);
        } else if (p->unk9 == 1) {
            fn_1_26E4(p);
        }
    }
    obj->objFunc = NULL;
    DlxPageStatSet(1);
}

/* Clears the two flags of DlxSetting, zeroes the object's function and sets the motion id to 1. */
void fn_1_14DCC(OMOBJ *obj)
{
    DlxSetting.unk7 = 0;
    DlxSetting.unk5 = 0;
    obj->objFunc = NULL;
    DlxPageStatSet(1);
}

/* Page 8b init objfunc: clears the cursor state and every slot's marker, then ends itself 16 frames later. */
void fn_1_14E20(OMOBJ *obj)
{
    MDMIC_PLAYER *player;
    s16 i;

    if (obj->work[0] == 0) {
        DlxSetting.unk7 = 0;
        DlxSetting.unk5 = 0;
        for (i = 0; i < 12; i++) {
            DlxCharUsedF[i] = 0;
        }
        for (i = 0; i < 8; i++) {
            player = &DlxPlayer[i];
            player->unk9 = 0;
            fn_1_123B4(player, 0);
        }
    }
    if (++obj->work[0] > 15) {
        obj->objFunc = NULL;
        DlxPageStatSet(1);
    }
}

/* Page 8c main objfunc (character pick for the extra slots of mode 2, one slot at a time: DlxSetting.unk7 indexes the
 * pick order DlxComOrder, DlxComNum is the number of picks). Same slot states as fn_1_13B30 but on pad 0 only: 0 browsing the
 * cells (A takes the cell, B steps back to the previous slot or, from the first, leaves with unk5 = -1), 1 choosing
 * the COM level (A confirms and advances to the next slot, or finishes with unk5 = 1; B goes back). Hands control to
 * fn_1_1578C for each new slot and removes itself when done. */
void fn_1_14F34(OMOBJ *obj)
{
    s16 n;
    MDMIC_PLAYER *p;
    s16 ch;

    n = 3;
    p = &DlxPlayer[DlxComOrder[DlxSetting.unk7]];
    if (DlxComDifMaxF == 1) {
        n = 4;
    }
    DlxSetting.unk5 = 0;
    if (++obj->work[0] > 10) {
        obj->work[0] = 100;
        switch (p->unk9) {
            case 0:
                if (fn_1_13464(0, (MDMIC_SETTING *)p)) {
                    fn_1_123B4(p, 1);
                    obj->work[0] = 0;
                    HuAudFXPlay(0x25);
                } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    if (p->charNo == 10 && DlxChar10OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    if (p->charNo == 11 && DlxChar11OpenF == 0) {
                        HuAudFXPlay(0x29);
                        break;
                    }
                    ch = p->charNo;
                    DlxCharSePlay(ch);
                    DlxCharUsedF[p->charNo] = 1;
                    p->unk9 = 1;
                    fn_1_123B4(p, 2);
                    fn_1_2590(p);
                    obj->work[0] = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    DlxCharUsedF[p->charNo] = 0;
                    p->unk9 = 0;
                    fn_1_123B4(p, 0);
                    obj->work[0] = 0;
                    if (--DlxSetting.unk7 >= 0) {
                        p = &DlxPlayer[DlxComOrder[DlxSetting.unk7]];
                        DlxCharUsedF[p->charNo] = 1;
                        p->unk9 = 1;
                        obj->objFunc = fn_1_1578C;
                    } else {
                        DlxSetting.unk7 = -1;
                        DlxSetting.unk5 = -1;
                        obj->objFunc = NULL;
                    }
                }
                break;
            case 1:
                if (HuPadDStkDown[0] & PAD_BUTTON_LEFT) {
                    if (--p->comDif <= -1) {
                        p->comDif += n;
                    }
                    fn_1_123B4(p, 2);
                    fn_1_2788(p, 0);
                    obj->work[0] = 0;
                } else if (HuPadDStkDown[0] & PAD_BUTTON_RIGHT) {
                    if (++p->comDif >= n) {
                        p->comDif -= n;
                    }
                    fn_1_123B4(p, 2);
                    fn_1_2788(p, 1);
                    obj->work[0] = 0;
                } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                    HuAudFXPlay(0x26);
                    p->unk9 = 2;
                    fn_1_123B4(p, 4);
                    fn_1_26E4(p);
                    obj->work[0] = 0;
                    if (++DlxSetting.unk7 < DlxComNum) {
                        obj->objFunc = fn_1_1578C;
                    } else {
                        DlxSetting.unk7 = -1;
                        DlxSetting.unk5 = 1;
                        obj->objFunc = NULL;
                    }
                } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                    HuAudFXPlay(0x28);
                    p->unk9 = 0;
                    fn_1_123B4(p, 1);
                    fn_1_26E4(p);
                    obj->work[0] = 0;
                }
                break;
        }
        if (DlxSetting.unk5 == 1 || DlxSetting.unk5 == -1) {
            obj->work[0] = 100;
        }
    }
}

/* Page 8c init objfunc B: for the slot under the cursor assigns the first free cell if unplaced (unk9 == 0), or, if
 * placed (unk9 == 1), refreshes its sprite group from the cell group and sets the face/ready banks. Then switches to
 * the page 8c main objfunc (fn_1_14F34) and sets the guide motion. */
void fn_1_1578C(OMOBJ *obj)
{
    MDMIC_PLAYER *p;
    OMOBJ *guide;
    s16 j;

    p = &DlxPlayer[DlxComOrder[DlxSetting.unk7]];
    if (p->unk9 == 0) {
        for (j = 0; j < 12; j++) {
            if (DlxCharUsedF[j] == 0) {
                DlxCharUsedF[j] = 1;
                break;
            }
        }
        p->charNo = j;
        fn_1_123B4(p, 1);
    } else if (p->unk9 == 1) {
        fn_1_123B4(p, 2);
        fn_1_2220(p, 1, 0, 2);
        fn_1_2590(p);
    }
    obj->objFunc = fn_1_14F34;
    guide = DlxPageObj;
    guide->mtnId[0] = 1;
}

/* Page 8c exit objfunc: for the slot under the cursor frees its cell if unplaced (unk9 == 0) or hides its ready
 * markers if placed (unk9 == 1), then ends itself and sets the guide motion. */
void fn_1_15CA4(OMOBJ *obj)
{
    MDMIC_PLAYER *p;

    p = &DlxPlayer[DlxComOrder[DlxSetting.unk7]];
    if (p->unk9 == 0) {
        DlxCharUsedF[p->charNo] = 0;
        fn_1_123B4(p, 0);
    } else if (p->unk9 == 1) {
        fn_1_26E4(p);
    }
    obj->objFunc = NULL;
    DlxPageStatSet(1);
}

/* Page 8c init objfunc: builds the list of slots (DlxComOrder, count in DlxComNum, -1 terminated) that are not already set
 * to unk9 == 2, in the display order for the current mode (4 slots, or 8 in mode 2). Ends itself and sets the guide
 * motion. */
void fn_1_15DFC(OMOBJ *obj)
{
    s16 count = 4;
    s16 num;
    s16 i;
    s16 order[3][8] = {
        { 0, 1, 2, 3, 4, 5, 6, 7 },
        { 0, 1, 2, 3, 4, 5, 6, 7 },
        { 0, 4, 1, 5, 2, 6, 3, 7 },
    };

    DlxSetting.unk7 = 0;
    DlxSetting.unk5 = 0;
    if (DlxSetting.mode == 2) {
        count = 8;
    }
    for (i = 0, num = 0; i < count; i++) {
        if (DlxPlayer[order[DlxSetting.mode][i]].unk9 != 2) {
            DlxComOrder[num++] = order[DlxSetting.mode][i];
        }
    }
    DlxComNum = num;
    DlxComOrder[num] = -1;
    obj->objFunc = NULL;
    DlxPageStatSet(1);
}

/* Guide reaction (type 0 also plays SE 0x28) and the window prompt 0x80048 with a yes/no choice. */
void fn_1_16028(s16 type)
{
    if (type == 0) {
        HuAudFXPlay(0x28);
    }
    DlxGuideTalk(3);
    DlxMesShow(2, 0x80048, 1, -1);
    DlxMesChoiceGet(1, 1);
}

/* Page 0 intro: waits five frames, on a first entry (evtno 0) clears the setup object and shows sprite group 30 at (288, 164),
 * starts BGM 4, runs the camera script (DlxWarpExec) and fades in. Returns 1. */
s16 DlxOpen(void)
{
    HuPrcSleep(5);
    DlxTitleShow(1);
    HuAudBGMPlay(4);
    if (DlxSeId[0] == -1) {
        DlxSeId[0] = HuAudFXPlay(0x391);
    }
    WipeCreate(WIPE_MODE_IN, 0, 60);
    while (WipeCheckEnd()) {
        HuPrcVSleep();
    }
    return 1;
}

/* Outro line: slides sprite group 58 in from the right over 31 frames, the guide says message 0x8003A, then the group
 * slides back out to the left and is hidden off screen. */
void fn_1_161FC(void)
{
    OMOBJ *obj;
    s16 i;
    float x;

    HuSprGrpPosSet(DlxGrp[43], 999.0f, 999.0f);
    HuSprGrpAttrReset(DlxGrp[43], 4);
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        x = DlxEaseOut(864.0f, 288.0f, i, 30.0f);
        HuSprGrpPosSet(DlxGrp[43], x, 200.0f);
    }
    HuAudFXPlay(0x348);
    obj = DlxGuideObj;
    Hu3DMotionShiftSet(obj->mdlId[0], obj->mtnId[2], 0.0f, 10.0f, 0);
    obj->work[0] = 0;
    obj->objFunc = fn_1_4F28;
    DlxMesShow(2, 0x8003A, 1, -1);
    DlxMesKeyWait();
    for (i = 0; i <= 30; i++) {
        HuPrcVSleep();
        x = DlxEaseIn(288.0f, -288.0f, i, 30.0f);
        HuSprGrpPosSet(DlxGrp[43], x, 200.0f);
    }
    HuSprGrpPosSet(DlxGrp[43], 999.0f, 999.0f);
    HuSprGrpAttrSet(DlxGrp[43], 4);
}

/* Start of the mode, not after a minigame: the guide greets, the title fades, the guide walks in and explains. */
s16 DlxGreeting(void)
{
    if (DlxEvtNo == 1) {
        return 1;
    }
    DlxGuideTalk(1);
    DlxMesShow(1, 0x80046, 1, -1);
    DlxMesKeyWait();
    DlxMesWinClose();
    DlxTitleShow(0);
    DlxGuideWalk();
    HuPrcSleep(60);
    fn_1_161FC();
    return 1;
}

/* Page 5b flow: animates the page in (step 0 or 1), then asks about the slot type of the current slot (unk7)
 * with A (confirm), B (back) or X (help). Returns 1 for confirm, 0 for back. */
s16 DlxPadNumSelect(s16 step)
{
    s16 choice;

    if (step == 0) {
        DlxPageExec(fn_1_A65C);
    } else if (step == 1) {
        DlxPageExec(fn_1_AA3C);
    }
    while (1) {
        HuPrcVSleep();
        DlxPageExec(fn_1_A524);
        DlxHelpWinSet(0x20000, 1);
        DlxGuideTalk(2);
        DlxMesShow(2, 0x80025 - DlxPlayer[DlxSetting.unk7].unk8, 0, -1);
        while (1) {
            HuPrcVSleep();
            DlxMesShow(2, 0x80025 - DlxPlayer[DlxSetting.unk7].unk8, 0, -1);
            if (!DlxPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                choice = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        DlxHelpWinClose();
        DlxPageExec(fn_1_A5B8);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            DlxGuideTalk(3);
            DlxMesShow(2, 0x80048, 1, -1);
            if (DlxMesChoiceGet(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            DlxPageExec(fn_1_A760);
        } else if (choice == 0) {
            DlxPageExec(fn_1_AAC0);
        }
        break;
    }
    return choice;
}

/* Shows the setup window with message 0x20008 and the guide prompt 0x80039. */
static inline void DlxRandomMesOpen(void)
{
    DlxHelpWinSet(0x20000, 1);
    HuWinDispOn(DlxSubWin);
    HuSprGrpAttrReset(DlxSubWinGrp, 4);
    HuWinMesSet(DlxSubWin, 0x20008);
    HuWinMesSpeedSet(DlxSubWin, 0);
    DlxGuideTalk(2);
    DlxMesShow(2, 0x80039, 0, -1);
}

/* Guide reaction 3 and the yes/no prompt 0x80048. */
static inline void DlxRandomRetryAsk(void)
{
    DlxGuideTalk(3);
    DlxMesShow(2, 0x80048, 1, -1);
}

/* Closes the setup window and asks the 0x80048 question. */
static inline void DlxRandomRetry(void)
{
    DlxHelpWinClose();
    HuWinDispOff(DlxSubWin);
    HuSprGrpAttrSet(DlxSubWinGrp, 4);
    HuAudFXPlay(0x28);
    DlxRandomRetryAsk();
}

/* Page 8 character picker (shared by page flows 7a/7b). Gives every slot a character (kept ones, unk9 2 or 3, stay;
 * the rest get a random free one), shows the slot sprites for the mode (mode 1 splits slots by order parity, mode 2 puts
 * slots 4..7 on the right), then waits for a button: R resets the unlocked slots and restarts, A confirms (returns 1),
 * B restores the saved settings and returns 0, X asks a help question and returns 3 when answered no.
 * unk9: 0 free, 1 placed, 2 random pick, 3 kept. */
s16 DlxCharRandomSelect(void)
{
    MDMIC_PLAYER *p;
    s16 ret;
    s16 count;
    s16 used[12];
    s16 i;

    ret = 0;
    memcpy(DlxSettingBackup, &DlxSetting, 8);
    for (i = 0; i < 8; i++) {
        memcpy(&DlxPlayerBackup[i * 10], &DlxPlayer[i], 10);
    }
    DlxRandomMesOpen();
    do {
        for (i = 0; i < 12; i++) {
            used[i] = 0;
        }
        if (DlxChar10OpenF == 0) {
            used[10] = 1;
        }
        if (DlxChar11OpenF == 0) {
            used[11] = 1;
        }
        if (DlxSetting.mode == 2) {
            count = 8;
        } else {
            count = 4;
        }
        for (i = 0; i < count; i++) {
            p = &DlxPlayer[i];
            if (p->unk9 == 2 || p->unk9 == 3) {
                used[p->charNo] = 1;
                p->unk9 = 3;
            }
        }
        for (i = 0; i < count; i++) {
            p = &DlxPlayer[i];
            if (p->unk9 != 3) {
                p->comDif = 1;
                p->unk9 = 2;
                do {
                    p->charNo = frandmod(12);
                } while (used[p->charNo] != 0);
                used[p->charNo] = 1;
            }
        }
        switch (DlxSetting.mode) {
            case 0:
                for (i = 0; i < 4; i++) {
                    p = &DlxPlayer[i];
                    if (p->comF == 1) {
                        fn_1_2220(p, 1, 0, 2);
                    } else {
                        fn_1_2220(p, 1, 0, 0);
                    }
                    fn_1_3E2C(p->charNo + 0x12, -1, 0.0f, 0.0f, 0.45f, p->team);
                    fn_1_3E2C(p->slot + 0x23, -1, 0.0f, 0.0f, 0.45f, p->team);
                    fn_1_3E2C(33, p->slot + 8, 0.0f, 24.0f, 1.0f, p->team);
                }
                break;
            case 1:
                for (i = 0; i < 4; i++) {
                    p = &DlxPlayer[i];
                    if (p->comF == 1) {
                        fn_1_2220(p, 1, 0, 2);
                    } else {
                        fn_1_2220(p, 1, 0, 0);
                    }
                    if (DlxPlayer[i].order % 2 == 0) {
                        fn_1_3E2C(p->charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, p->team);
                        fn_1_3E2C(p->slot + 0x23, -1, -30.0f, 0.0f, 0.45f, p->team);
                        fn_1_3E2C(33, p->slot + 8, -30.0f, 24.0f, 1.0f, p->team);
                    } else {
                        fn_1_3E2C(p->charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, p->team);
                        fn_1_3E2C(p->slot + 0x23, -1, 30.0f, 0.0f, 0.45f, p->team);
                        fn_1_3E2C(33, p->slot + 8, 30.0f, 24.0f, 1.0f, p->team);
                    }
                }
                break;
            case 2:
                for (i = 0; i < 4; i++) {
                    p = &DlxPlayer[i];
                    if (p->comF == 1) {
                        fn_1_2220(p, 1, 0, 2);
                    } else {
                        fn_1_2220(p, 1, 0, 0);
                    }
                    fn_1_3E2C(p->charNo + 0x12, -1, -30.0f, 0.0f, 0.45f, p->team);
                    fn_1_3E2C(p->slot + 0x23, -1, -30.0f, 0.0f, 0.45f, p->team);
                    fn_1_3E2C(33, p->slot + 8, -30.0f, 24.0f, 1.0f, p->team);
                    p = &DlxPlayer[i + 4];
                    if (p->comF == 1) {
                        fn_1_2220(p, 1, 0, 2);
                    } else {
                        fn_1_2220(p, 1, 0, 0);
                    }
                    fn_1_3E2C(p->charNo + 0x12, -1, 30.0f, 0.0f, 0.45f, p->team);
                    fn_1_3E2C(p->slot + 0x23, -1, 30.0f, 0.0f, 0.45f, p->team);
                    fn_1_3E2C(33, p->slot + 8, 30.0f, 24.0f, 1.0f, p->team);
                }
                break;
        }
        while (1) {
            HuPrcVSleep();
            if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                HuAudFXPlay(0x2C);
                for (i = 0; i < count; i++) {
                    p = &DlxPlayer[i];
                    if (p->unk9 != 3) {
                        fn_1_2220(p, 0, 0, 0);
                        fn_1_3FD0(p->charNo + 0x12, -1);
                        fn_1_3FD0(p->slot + 0x23, -1);
                        fn_1_3FD0(33, p->slot + 8);
                        HuSprGrpPosSet(DlxGrp[p->charNo + 0x12],
                            DlxLayoutTbl[p->charNo + 8].x,
                            DlxLayoutTbl[p->charNo + 8].y);
                        HuSprGrpScaleSet(DlxGrp[p->charNo + 0x12],
                            DlxLayoutTbl[p->charNo + 8].z,
                            DlxLayoutTbl[p->charNo + 8].z);
                        p->unk9 = 0;
                    }
                }
                ret = 5;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                HuAudFXPlay(0x26);
                ret = 1;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                for (i = 0; i < count; i++) {
                    p = &DlxPlayer[i];
                    if (p->unk9 != 3) {
                        fn_1_2220(p, 0, 0, 0);
                        fn_1_3FD0(p->charNo + 0x12, -1);
                        fn_1_3FD0(p->slot + 0x23, -1);
                        fn_1_3FD0(33, p->slot + 8);
                        HuSprGrpPosSet(DlxGrp[p->charNo + 0x12],
                            DlxLayoutTbl[p->charNo + 8].x,
                            DlxLayoutTbl[p->charNo + 8].y);
                        HuSprGrpScaleSet(DlxGrp[p->charNo + 0x12],
                            DlxLayoutTbl[p->charNo + 8].z,
                            DlxLayoutTbl[p->charNo + 8].z);
                        p->unk9 = 0;
                    } else {
                        fn_1_3FD0(p->charNo + 0x12, -1);
                        fn_1_3FD0(p->slot + 0x23, -1);
                        fn_1_3FD0(33, p->slot + 8);
                        p->unk9 = 2;
                    }
                }
                memcpy(&DlxSetting, DlxSettingBackup, 8);
                for (i = 0; i < 8; i++) {
                    memcpy(&DlxPlayer[i], &DlxPlayerBackup[i * 10], 10);
                }
                ret = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                DlxRandomRetry();
                if (DlxMesChoiceGet(1, 1) != 0) {
                    DlxRandomMesOpen();
                } else {
                    ret = 3;
                    break;
                }
            }
        }
    } while (ret == 5);
    if (ret != 0) {
        DlxHelpWinClose();
        HuWinDispOff(DlxSubWin);
        HuSprGrpAttrSet(DlxSubWinGrp, 4);
    }
    return ret;
}

/* Page 7a flow: slides the page in (step 0 or 1), shows the player slot help window and lets the player confirm
 * (unk5 == 1), go back (B, only with unk5 == -1), ask for help (X) or open the slot setup with R (when every slot
 * is placed). The slot setup DlxCharRandomSelect returns 1 (done, flow result 7) or 3 (help). Returns 0 back, 1 or 7 done,
 * 3 help. */
s16 DlxCharSelectHuman(s16 step)
{
    s16 choice;

    if (step == 0) {
        DlxPageExec(fn_1_14DCC);
    } else if (step == 1) {
        DlxPageExec(fn_1_14E20);
    }
    while (1) {
        HuPrcVSleep();
        DlxPageExec(fn_1_146E8);
        DlxHelpWinSet(0x20000, 1);
        DlxSubHelpWinShow(1, 0x20008);
        DlxGuideTalk(2);
        if (DlxSetting.mode != 2) {
            DlxMesShow(2, 0x80026, 0, -1);
        } else {
            DlxMesShow(2, 0x80027, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (DlxSetting.mode != 2) {
                DlxMesShow(2, 0x80026, 0, -1);
            } else {
                DlxMesShow(2, 0x80027, 0, -1);
            }
            if (!DlxPageReadyCheck()) {
                continue;
            }
            if (DlxSetting.unk5 == 1) {
                choice = 1;
                break;
            } else if (DlxSetting.unk5 == -1 && (HuPadBtnDown[0] & PAD_BUTTON_B)) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_FEC0()) {
                    HuAudFXPlay(0x2C);
                    choice = 5;
                    break;
                }
            }
        }
        if (choice != 5 && choice != 1) {
            DlxHelpWinClose();
            DlxSubHelpWinShow(0, 0);
        }
        DlxPageExec(fn_1_14C3C);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            DlxGuideTalk(3);
            DlxMesShow(2, 0x80048, 1, -1);
            if (DlxMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (choice == 5) {
            choice = DlxCharRandomSelect();
            if (choice == 1) {
                choice = 5;
            } else if (choice != 3) {
                continue;
            }
        }
        break;
    }
    return choice;
}

/* Page 7b flow: like page 7a for a single slot (rules.unk7 indexes the slot order list DlxComOrder). A free slot
 * (unk9 == 0) shows its numbered help, otherwise the text 0x80031. Returns 0 back, 1 or 7 done, 3 help. */
s16 DlxCharSelectCom(s16 step)
{
    s16 choice;

    if (step == 0) {
        DlxPageExec(fn_1_15DFC);
    }
    while (1) {
        HuPrcVSleep();
        DlxPageExec(fn_1_1578C);
        DlxHelpWinSet(0x20000, 1);
        DlxSubHelpWinShow(1, 0x20008);
        DlxGuideTalk(2);
        if (DlxPlayer[DlxComOrder[DlxSetting.unk7]].unk9 == 0) {
            DlxMesInsert(2, 0x80028 + DlxComNum - DlxSetting.unk7, 0);
            DlxMesShow(2, 0x80028, 0, -1);
        } else {
            DlxMesShow(2, 0x80031, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (DlxSetting.unk5 != -1) {
                if (DlxPlayer[DlxComOrder[DlxSetting.unk7]].unk9 == 0) {
                    DlxMesInsert(2, 0x80028 + DlxComNum - DlxSetting.unk7, 0);
                    DlxMesShow(2, 0x80028, 0, -1);
                } else {
                    DlxMesShow(2, 0x80031, 0, -1);
                }
            }
            if (!DlxPageReadyCheck()) {
                continue;
            }
            if (DlxSetting.unk5 == 1) {
                choice = 1;
                break;
            } else if (DlxSetting.unk5 == -1) {
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            } else if (HuPadBtnDown[0] & PAD_TRIGGER_R) {
                if (fn_1_FEC0()) {
                    HuAudFXPlay(0x2C);
                    choice = 5;
                    break;
                }
            }
        }
        if (choice != 5) {
            DlxHelpWinClose();
            DlxSubHelpWinShow(0, 0);
        }
        DlxPageExec(fn_1_15CA4);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            DlxGuideTalk(3);
            DlxMesShow(2, 0x80048, 1, -1);
            if (DlxMesChoiceGet(1, 1) != 0) {
                continue;
            }
        }
        if (choice == 5) {
            choice = DlxCharRandomSelect();
            if (choice == 1) {
                choice = 5;
            } else if (choice != 3) {
                continue;
            }
        }
        break;
    }
    return choice;
}

/* Page 8 flow: animates the page in (step 0 or 1) and, when no slot is a COM player, runs the slot picker once;
 * otherwise runs it (and the follow up picker) until the user confirms. Returns 1 to confirm, 0 to go back. */
s16 DlxCharSelect(s16 step)
{
    s16 count = 0;
    s16 ret;
    s16 i;

    if (step == 0) {
        DlxPageExec(fn_1_13648);
    } else if (step == 1) {
        DlxPageExec(fn_1_138E8);
    }
    for (i = 0; i < 4; i++) {
        if (DlxPlayer[i].comF == 1) {
            count++;
        }
    }
    if (count == 0) {
        ret = DlxCharSelectHuman(0);
        if (ret == 5) {
            ret = 1;
        }
        DlxHelpWinClose();
        DlxSubHelpWinShow(0, 0);
    } else {
        while (1) {
            HuPrcVSleep();
            ret = DlxCharSelectHuman(step);
            step = 0;
            if (ret == 5) {
                ret = 1;
            } else if (ret == 1) {
                ret = DlxCharSelectCom(0);
                if (ret == 0) {
                    step = 1;
                    continue;
                } else if (ret == 5) {
                    ret = 1;
                }
            }
            break;
        }
        DlxHelpWinClose();
        DlxSubHelpWinShow(0, 0);
    }
    if (ret == 1) {
        DlxPageExec(fn_1_1379C);
    } else if (ret == 0) {
        DlxPageExec(fn_1_13A2C);
    }
    return ret;
}

/* Page 2 flow: slides the element page in (step 0 or 1), lets the player pick a mode with the D-pad objfunc and
 * A (a locked mode refuses), B (back) or X (help). Returns 1 for a pick, 0 for back, 3 when help was shown. */
s16 DlxModeSelect(s16 step)
{
    s16 choice;

    if (step == 0) {
        DlxPageExec(fn_1_C350);
    } else if (step == 1) {
        DlxPageExec(fn_1_C59C);
    } else if (step == 2) {
        DlxPageExec(fn_1_F2F0);
    }
    while (1) {
        HuPrcVSleep();
        DlxPageExec(fn_1_C274);
        DlxHelpWinSet(0x20000, 1);
        DlxGuideTalk(2);
        if (DlxModeOpen[DlxSetting.modeNo] == 1) {
            DlxMesShow(2, 0x80049 + DlxSetting.modeNo, 0, -1);
        } else {
            DlxMesShow(2, 0x80044, 0, -1);
        }
        while (1) {
            HuPrcVSleep();
            if (DlxModeOpen[DlxSetting.modeNo] == 1) {
                DlxMesShow(2, 0x80049 + DlxSetting.modeNo, 0, -1);
            } else {
                DlxMesShow(2, 0x80044, 0, -1);
            }
            if (!DlxPageReadyCheck()) {
                continue;
            }
            if (HuPadBtnDown[0] & PAD_BUTTON_A) {
                if (DlxModeOpen[DlxSetting.modeNo] == 1) {
                    HuAudFXPlay(0x26);
                    choice = 1;
                    break;
                }
                HuAudFXPlay(0x29);
                continue;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
                HuAudFXPlay(0x28);
                choice = 0;
                break;
            } else if (HuPadBtnDown[0] & PAD_BUTTON_X) {
                choice = 3;
                break;
            }
        }
        DlxHelpWinClose();
        DlxPageExec(fn_1_C2AC);
        if (choice == 3) {
            HuAudFXPlay(0x28);
            DlxGuideTalk(3);
            DlxMesShow(2, 0x80048, 1, -1);
            if (DlxMesChoiceGet(1, 1)) {
                continue;
            }
        }
        if (choice == 1) {
            DlxPageExec(fn_1_C4D4);
        } else if (choice == 0) {
            DlxPageExec(fn_1_C604);
        }
        break;
    }
    return choice;
}

/* Page 2 confirm flow: waits for the board page intro, then asks whether to start on the picked board. Yes (0)
 * writes the players back, starts the board loader and returns 4 after the guide's line; 1 returns 0 (back);
 * 2 resets the settings and players and returns 2. Results 2 and 4 close the window and run the page exit. */
s16 DlxStartAsk(s16 back)
{
    s16 result;
    s16 i;
    MDMIC_SETTING *setting;
    MDMIC_PLAYER *rec;

    DlxPageExec(fn_1_C9F8);
    while (1) {
        HuPrcVSleep();
        DlxGuideTalk(2);
        DlxMesShow(2, 0x80034, 1, -1);
        result = DlxMesChoiceGet(1, 1);
        if (result == 0) {
            HuAudFXPlay(0x27);
            DlxPlayerStore();
            DlxOvlDataReadStart();
            DlxGuideTalk(1);
            DlxMesShow(2, 0x80047, 1, -1);
            HuPrcSleep(180);
            result = 4;
            break;
        }
        if (result == 1) {
            result = 0;
            break;
        }
        if (result == 2) {
            result = 2;
            break;
        }
    }
    if (result == 2 || result == 4) {
        DlxMesWinClose();
        DlxPageExec(fn_1_CA60);
    }
    if (result == 0) {
        DlxPageExec(fn_1_CBA4);
    }
    if (result == 2) {
        setting = &DlxSetting;
        rec = DlxPlayer;
        DlxUnlockInit();
        memset(setting, 0, sizeof(DlxSetting));
        memset(rec, 0, sizeof(DlxPlayer));
        DlxSetting.mode = 2;
        for (i = 0; i < 8; i++, rec++) {
            rec->slot = i;
            rec->team = i % 4;
            rec->comF = 0;
            rec->comDif = 1;
            rec->padNo = i % 4;
            rec->charNo = i;
            rec->handicap = 0;
            rec->order = i;
        }
        if (DlxEvtNo == 1) {
            DlxPlayerLoad();
        }
    }
    return result;
}

/* Stage switch to the play view: DlxWarpExec mode 1; returns 1. */
s16 DlxGameWarp(s16 step)
{
    if (DlxSeId[0] != -1) {
        HuAudFXFadeOut(DlxSeId[0], 1000);
        DlxSeId[0] = -1;
    }
    DlxWarpExec(1);
    return 1;
}

/* Setup dispatcher: plays the intro (DlxOpen, DlxGreeting), then walks the pages by step number
 * (20 controllers, 30 page 3, 40 mode pick, 50 confirm) with a "came back" flag until a page returns an exit
 * code: 3 leaves (returns 0), 4 switches to the play view (DlxGameWarp) and returns 1. */
s16 DlxMenuMain(void)
{
    s16 ret = 0;
    s16 step = 20;
    s16 back = 0;

    DlxOpen();
    DlxGreeting();
    if (DlxEvtNo == 0) {
        step = 20;
        back = 0;
    } else {
        step = 40;
        back = 2;
    }
    while (1) {
        HuPrcVSleep();
        switch (step) {
            case 20:
                ret = DlxPadNumSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 30;
                }
                break;
            case 30:
                ret = DlxCharSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 40;
                }
                if (ret == 0) {
                    back = 1;
                    step = 20;
                }
                break;
            case 40:
                ret = DlxModeSelect(back);
                if (ret == 1) {
                    back = 0;
                    step = 50;
                }
                if (ret == 0) {
                    back = 1;
                    step = 30;
                }
                break;
            case 50:
                ret = DlxStartAsk(back);
                if (ret == 2) {
                    back = 0;
                    step = 20;
                }
                if (ret == 0) {
                    back = 1;
                    step = 40;
                }
                break;
        }
        if (ret == 3) {
            return 0;
        }
        if (ret == 4) {
            DlxGameWarp(0);
            return 1;
        }
    }
}
