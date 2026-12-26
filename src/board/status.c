// Player status panels (coins, stars, rank, capsules, face icons) shown on the board.
#include "dolphin/math.h"
#include <string.h>

#include "game/board/status.h"
#include "game/gamework.h"
#include "game/process.h"
#include "game/sprite.h"

extern int MBPlayerTurnNum;
extern HUPROCESS *MBMainProc;

void *MBDataRead(int dataNum, int heap);
int MBBoardDataNumGet(int dataNum);
int MBPlayerGrpFindPlayer(int grp, int index);
int MBPlayerGrpFindOpp(int playerNo);
int MBPlayerCoinGet(int playerNo);
int MBPlayerStarGet(int playerNo);
int MBPlayerRankGet(int playerNo);
s8 MBPlayerCapsuleGet(int playerNo, int index);
int MBPlayerCapsuleMaxGet(void);
int MBCapsuleColorGet(int capsuleNo);
int MBPlayerStatusEffGet(int playerNo);
int MBPlayerStatusEffCountGet(int playerNo);
BOOL MBPlayerMoveFlagTeamCheck(int playerNo);
BOOL MBWipeSpecialStatGet(void);
u32 MBRandMod(u32 range);
float MBCosDeg(float deg);
float MBSinDeg(float deg);
void MBPauseHookPush(void (*hook)(BOOL dispF));
void HuPrcDestructorSet2(HUPROCESS *process, void (*func)(void));

#define RANDF() ((float)MBRandMod(0x10000000) * (1.0f / 268435456.0f))

#define STATUS_SPR_MAX 25 // sprite members that have a placement entry
#define STATUS_SPR_PARTICLE 25 // first of the 20 count-change effect sprites
#define STATUS_PARTICLE_NUM 20
#define STATUS_ANIM_NUM 13 // shared panel animations
#define STATUS_ANIM_FACE 13 // per-player face animations follow the shared ones

#define STATUS_SPRNO_BACK 0
#define STATUS_SPRNO_RANK 4
#define STATUS_SPRNO_GRP 5
#define STATUS_SPRNO_COIN_NUM 6
#define STATUS_SPRNO_STAR_NUM 10
#define STATUS_SPRNO_CAPSULE 14
#define STATUS_SPRNO_FACE 21
#define STATUS_SPRNO_COM 22
#define STATUS_SPRNO_FACE2 23
#define STATUS_SPRNO_COM2 24
#define STATUS_SPRNO_EFF 19
#define STATUS_SPRNO_EFFNUM 20

typedef struct statusWork_s {
    /* 0x00 */ unsigned offF : 1; // The panel sprites were created and must be released on close.
    unsigned dispF : 1; // Target visibility; a slide may still be bringing the panel on or off.
    unsigned moveF : 1; // The panel is still moving between positions.
    unsigned capsuleDispF : 1; // Capsule icons are allowed to be shown.
    unsigned layoutNo : 2; // Top or bottom capsule arrangement.
    unsigned layoutBackup : 2; // Saved layout slot; currently retained in the work record.
    /* 0x01 */ s8 capsuleFocus; // Capsule slot enlarged by a pulse animation, or -1 for none.
    /* 0x02 */ s16 capsuleTime; // Frame count used by the focused capsule pulse.
    /* 0x04 */ s8 no; // Panel slot used to choose its screen position.
    /* 0x05 */ s8 ownerIndex; // Panel index, retained from initialization.
    /* 0x06 */ HUSPR_GROUPID gid; // Sprite group containing the panel and its icons.
    /* 0x08 */ s16 coinPrev; // Coin total at the last update, used to spawn count effects.
    /* 0x0A */ s16 starPrev; // Star total at the last update.
    /* 0x0C */ HuVec2f posBegin; // Starting screen position for a slide.
    /* 0x14 */ HuVec2f posEnd; // Destination screen position for a slide.
    /* 0x1C */ int moveType; // Interpolation curve selected by STATUS_MOVE_*.
    /* 0x20 */ int time; // Current frame in the panel slide.
    /* 0x24 */ int timeMax; // Total frames in the panel slide.
} STATUSWORK;

typedef struct statusDisp_s {
    /* 0x00 */ unsigned dispF : 1; // Saved panel visibility for one player.
    /* 0x04 */ int no; // Saved panel slot for one player.
} STATUSDISP;

static void StatusMain(void);
static void StatusDestroy(void);
static BOOL StatusUpdate(void);
static void StatusPosUpdate(STATUSWORK *status);
static void StatusPauseHook(BOOL dispF);
static void StatusWorkInit(void);
static void StatusSprInit(int no, STATUSWORK *status);
static void StatusNumSprUpdate(STATUSWORK *status);
static void StatusNumUpdate(STATUSWORK *status, int prev, int num, int memberNo);
static STATUSWORK *StatusGet(int playerNo);

static const int RainbowColorTbl[6] = {
    STATUS_COLOR_GREEN, STATUS_COLOR_BLUE, STATUS_COLOR_GREEN,
    STATUS_COLOR_RED,   STATUS_COLOR_GREEN, STATUS_COLOR_GRAY,
};

static HuVec2f StatusPosOn[4] = {
    { 96, 84 },
    { 480, 84 },
    { 96, 396 },
    { 480, 396 },
};

static HuVec2f StatusPosOff[4] = {
    { -80, 84 },
    { 656, 84 },
    { -80, 396 },
    { 656, 396 },
};

static GXColor StatusColTbl[STATUS_COLOR_MAX] = {
    { 128, 128, 128, 0 }, { 26, 132, 255, 0 }, { 255, 26, 45, 0 },
    { 10, 180, 60, 0 },   { 255, 64, 255, 0 },
};

static GXColor StatusBorderColTbl[STATUS_COLOR_MAX] = {
    { 88, 88, 88, 0 }, { 0, 0, 255, 0 }, { 255, 0, 0, 0 },
    { 0, 255, 0, 0 },  { 255, 0, 255, 0 },
};

static GXColor StatusDefaultColTbl[4] = {
    { 192, 65, 76, 0 },
    { 244, 113, 123, 0 },
    { 95, 100, 16, 0 },
    { 105, 164, 234, 0 },
};

static int StatusFileTbl[STATUS_ANIM_NUM] = {
    0x8002F, 0x80031, 0x80030, 0x8002E, 0x80039, 0x8004B, 0x80035,
    0x80034, 0x80036, 0x80038, 0x80047, 0x80037, 0x80046,
};

static int StatusCharFileTbl[15] = {
    0x8003A, 0x8003B, 0x8003C, 0x8003D, 0x8003E, 0x8003F, 0x80040, 0x80041,
    0x80042, 0x80043, 0x80044, 0x80045, 0x80045, 0x80045, 0x80045,
};

// Animation slot used by each sprite member, or -1 when the member is created per player.
static s8 StatusAnimNoTbl[] = {
    0, 1, 2, 3, 4, 5, 8, 8, 8, 6, 8, 8, 8, 7, 12, 12, 12, 12, 12, 10, 11, -1, 9, -1, 9, 0,
};

static s16 StatusSprPriTbl[STATUS_SPR_MAX] = {
    1520, 1520, 1520, 1510, 1480, 1480, 1480, 1480, 1480, 1480, 1480, 1480, 1480,
    1480, 1480, 1480, 1480, 1480, 1480, 1480, 1480, 1490, 1485, 1490, 1485,
};

static HuVec2f StatusSprPosTblDefault[STATUS_SPR_MAX] = {
    { 0, 0 },     { 0, 0 },    { 0, 0 },    { 0, 0 },    { -44, -20 }, { -64, 20 },
    { 0, 0 },     { 0, 0 },    { 0, 0 },    { -36, 29 }, { 0, 0 },     { 0, 0 },
    { 0, 0 },     { -36, 12 }, { 0, 0 },    { 0, 0 },    { 0, 0 },     { 0, 0 },
    { 0, 0 },     { 34, 19 },  { 0, 0 },    { 14, -20 }, { 14, -2 },   { 14, -20 },
    { 14, -2 },
};

static u8 StatusEffBankTbl[20] = {
    0, 0, 1, 2, 3, 0, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0, 0, 0, 0,
};

static STATUSWORK StatusWork[4];
static ANIMDATA *StatusAnim[21];
static HuVec2f StatusSprPosTbl[STATUS_SPR_MAX];
static STATUSDISP StatusDispBackup[4];

static HUPROCESS *StatusProc;

static inline int StatusLeaderGet(int playerNo)
{
    return MBPlayerGrpFindPlayer(playerNo, 0);
}

static inline void *StatusDataRead(int dataNum)
{
    return MBDataRead(dataNum, 2);
}

// Board setup calls this to load the panel animations, create the panels and start updates.
void MBStatusInit(void)
{
    int i;
    memset(&StatusWork[0], 0, sizeof(StatusWork));
    memset(&StatusAnim[0], 0, sizeof(StatusAnim));
    for (i = 0; i < STATUS_ANIM_NUM; i++) {
        if (i == 1) {
            int ofs = 0;
            if (GWTeamFGet()) {
                ofs++;
            } else if (GWPartyGet() == FALSE) {
                ofs += 2;
            }
            StatusAnim[i] = HuSprAnimRead(StatusDataRead(ofs + StatusFileTbl[i]));
        } else if (i == 7 && GWPartyGet() == FALSE && GWBoardNoGet() == 4) {
            StatusAnim[i] = HuSprAnimRead(StatusDataRead(0x8004C));
        } else {
            StatusAnim[i] = HuSprAnimRead(StatusDataRead(StatusFileTbl[i]));
        }
        HuSprAnimLock(StatusAnim[i]);
    }
    StatusWorkInit();
    for (i = 0; i < MBPlayerTurnNum; i++) {
        StatusSprInit(i, &StatusWork[i]);
        StatusWork[i].offF = TRUE;
        StatusWork[i].moveF = FALSE;
        StatusWork[i].dispF = FALSE;
        StatusWork[i].capsuleDispF = TRUE;
        StatusWork[i].no = i;
        StatusWork[i].capsuleFocus = -1;
        StatusWork[i].capsuleTime = 0;
        StatusWork[i].ownerIndex = i;
        StatusWork[i].coinPrev = StatusWork[i].starPrev = -1;
        if (i < 2) {
            StatusWork[i].layoutNo = STATUS_LAYOUT_TOP;
        } else {
            StatusWork[i].layoutNo = STATUS_LAYOUT_BOTTOM;
        }
        StatusWork[i].layoutBackup = StatusWork[i].layoutNo;
        if (GWPartyGet() == FALSE) {
            int color;
            if (i & 1) {
                color = STATUS_COLOR_BLUE;
            } else {
                color = STATUS_COLOR_RED;
            }
            MBStatusColorSet(i, color);
        } else {
            MBStatusColorSet(i, GwPlayer[StatusLeaderGet(i)].statusEff);
        }
        HuSprGrpDrawNoSet(StatusWork[i].gid, 32);
    }
    StatusProc = HuPrcChildCreate(StatusMain, 0x2001, 0x4000, 0, MBMainProc);
    HuPrcDestructorSet2(StatusProc, StatusDestroy);
    MBStatusDispForceSetAll(FALSE);
}

// Builds the sprite placement table; panels in tag or single-player mode shift some icons.
static void StatusWorkInit(void)
{
    int i;
    HuVec2f pos;
    memcpy(StatusSprPosTbl, StatusSprPosTblDefault, sizeof(StatusSprPosTbl));
    for (i = 0; i < STATUS_SPR_MAX; i++) {
        StatusSprPosTbl[i].x;
        StatusSprPosTbl[i].y;
    }
    pos.x = StatusSprPosTbl[STATUS_SPRNO_FACE].x;
    pos.y = StatusSprPosTbl[STATUS_SPRNO_FACE].y;
    if (GWTeamFGet()) {
        StatusSprPosTbl[STATUS_SPRNO_FACE].x = pos.x - 14.0f;
        StatusSprPosTbl[STATUS_SPRNO_COM].x = pos.x - 16.0f;
        StatusSprPosTbl[STATUS_SPRNO_FACE2].x = 14.0f + pos.x;
        StatusSprPosTbl[STATUS_SPRNO_COM2].x = 16.0f + pos.x;
    } else if (GWPartyGet() == FALSE) {
        StatusSprPosTbl[STATUS_SPRNO_FACE].x = pos.x - 14.0f;
        StatusSprPosTbl[STATUS_SPRNO_COM].x = pos.x - 14.0f;
    }
    pos.x = 16.0f + StatusSprPosTbl[13].x;
    pos.y = StatusSprPosTbl[13].y;
    for (i = 12; i >= 10; i--) {
        StatusSprPosTbl[i].x = pos.x;
        StatusSprPosTbl[i].y = pos.y;
        pos.x += 16.0f;
    }
    pos.x = 16.0f + StatusSprPosTbl[9].x;
    pos.y = StatusSprPosTbl[9].y;
    if (GWPartyGet() == FALSE && GWBoardNoGet() == 1) {
        pos.x -= 4.0f;
        pos.y -= 10.0f;
        StatusSprPosTbl[9].x = pos.x - 16.0f;
        StatusSprPosTbl[9].y = pos.y;
    }
    for (i = 8; i >= 6; i--) {
        StatusSprPosTbl[i].x = pos.x;
        StatusSprPosTbl[i].y = pos.y;
        pos.x += 16.0f;
    }
    for (i = 0; i < 5; i++) {
        pos.x = 60.0f * MBCosDeg(36.0f - (18.0f * i));
        pos.y = 58.0f * -MBSinDeg(36.0f - (18.0f * i));
        StatusSprPosTbl[STATUS_SPRNO_CAPSULE + i].x += 12.0f + pos.x;
        StatusSprPosTbl[STATUS_SPRNO_CAPSULE + i].y += pos.y;
    }
    pos.x = StatusSprPosTbl[STATUS_SPRNO_EFF].x;
    pos.y = StatusSprPosTbl[STATUS_SPRNO_EFF].y;
    StatusSprPosTbl[STATUS_SPRNO_EFFNUM].x = 10.0f + pos.x;
    StatusSprPosTbl[STATUS_SPRNO_EFFNUM].y = 10.0f + pos.y;
}

// Creates one panel: static art, the face of the group's leader, and the count effect sprites.
static void StatusSprInit(int no, STATUSWORK *status)
{
    int i;
    HUSPRID sprId;
    int playerNo;
    int member;
    int charNo;
    float posX, posY;
    status->gid = HuSprGrpCreate(45);
    for (i = 0; i < STATUS_SPR_MAX; i++) {
        if (StatusAnimNoTbl[i] >= 0) {
            sprId = HuSprCreate(StatusAnim[StatusAnimNoTbl[i]], StatusSprPriTbl[i], 0);
            HuSprGrpMemberSet(status->gid, i, sprId);
            HuSprAttrSet(status->gid, i, HUSPR_ATTR_NOANIM);
            HuSprAttrSet(status->gid, i, HUSPR_ATTR_LINEAR);
            HuSprPosSet(status->gid, i, StatusSprPosTbl[i].x, StatusSprPosTbl[i].y);
        }
    }
    HuSprBankSet(status->gid, STATUS_SPRNO_GRP, no);
    if (!GWTeamFGet()) {
        HuSprAttrSet(status->gid, STATUS_SPRNO_GRP, HUSPR_ATTR_DISPOFF);
    }
    if (GWPartyGet() == FALSE) {
        HuSprAttrSet(status->gid, STATUS_SPRNO_RANK, HUSPR_ATTR_DISPOFF);
    }
    playerNo = MBPlayerGrpFindPlayer(no, 0);
    charNo = GwPlayerConf[playerNo].charNo;
    MBSprCreate(MBBoardDataNumGet(StatusCharFileTbl[charNo]), StatusSprPriTbl[STATUS_SPRNO_FACE],
                &StatusAnim[playerNo + STATUS_ANIM_FACE], &sprId);
    HuSprGrpMemberSet(status->gid, STATUS_SPRNO_FACE, sprId);
    HuSprAttrSet(status->gid, STATUS_SPRNO_FACE, HUSPR_ATTR_LINEAR);
    posX = StatusSprPosTbl[STATUS_SPRNO_FACE].x;
    posY = StatusSprPosTbl[STATUS_SPRNO_FACE].y;
    HuSprPosSet(status->gid, STATUS_SPRNO_FACE, posX, posY);
    if (GWTeamFGet()) {
        playerNo = MBPlayerGrpFindPlayer(no, 1);
        charNo = GwPlayerConf[playerNo].charNo;
        MBSprCreate(MBBoardDataNumGet(StatusCharFileTbl[charNo]),
                    StatusSprPriTbl[STATUS_SPRNO_FACE2], &StatusAnim[playerNo + STATUS_ANIM_FACE],
                    &sprId);
        HuSprGrpMemberSet(status->gid, STATUS_SPRNO_FACE2, sprId);
        HuSprAttrSet(status->gid, STATUS_SPRNO_FACE, HUSPR_ATTR_LINEAR);
        posX = StatusSprPosTbl[STATUS_SPRNO_FACE2].x;
        posY = StatusSprPosTbl[STATUS_SPRNO_FACE2].y;
        HuSprPosSet(status->gid, STATUS_SPRNO_FACE2, posX, posY);
    }
    HuSprTPLvlSet(status->gid, STATUS_SPRNO_BACK, 0.7f);
    HuSprColorSet(status->gid, 1, 0, 0, 0);
    HuSprTPLvlSet(status->gid, 1, 0.75f);
    HuSprColorSet(status->gid, 2, 0, 0, 0);
    HuSprTPLvlSet(status->gid, 2, 0.75f);
    for (i = 0; i < STATUS_PARTICLE_NUM; i++) {
        sprId = HuSprCreate(StatusAnim[StatusAnimNoTbl[6]], StatusSprPriTbl[6] - 1, 0);
        member = i + STATUS_SPR_PARTICLE;
        HuSprGrpMemberSet(status->gid, member, sprId);
        HuSprAttrSet(status->gid, member, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF | HUSPR_ATTR_LINEAR);
        HuSprPosSet(status->gid, member, StatusSprPosTbl[6].x, StatusSprPosTbl[6].y);
    }
    HuSprColorSet(status->gid, STATUS_SPRNO_BACK, 128, 128, 128);
    if (GWPartyGet() == FALSE && GWBoardNoGet() == 1) {
        for (i = 10; i <= 13; i++) {
            HuSprAttrSet(status->gid, i, HUSPR_ATTR_DISPOFF);
        }
    }
}

// Releases active panel sprite groups and the shared animations.
void MBStatusClose(void)
{
    int i;
    STATUSWORK *status;
    for (status = &StatusWork[0], i = 0; i < MBPlayerTurnNum; i++, status++) {
        if (status->offF && status->gid != -1) {
            HuSprGrpKill(status->gid);
            status->gid = -1;
        }
    }
    for (i = 0; i < STATUS_ANIM_NUM; i++) {
        HuSprAnimKill(StatusAnim[i]);
        StatusAnim[i] = NULL;
    }
}

// Tears the panels down and rebuilds them.
void MBStatusReset(void)
{
    MBStatusClose();
    HuPrcKill(StatusProc);
    MBStatusInit();
}

// Process started by MBStatusInit; registers the pause hook and refreshes panels every frame.
static void StatusMain(void)
{
    STATUSWORK *status = &StatusWork[0];
    MBPauseHookPush(StatusPauseHook);
    while (1) {
        if (StatusUpdate()) {
            break;
        }
        HuPrcVSleep();
    }
    HuPrcEnd();
}

static void StatusDestroy(void)
{
    StatusProc = NULL;
}

static inline int StatusOwnerGet(int playerNo)
{
    return GwPlayer[StatusLeaderGet(playerNo)].ownerNo;
}

// Refreshes every panel: totals, rank, capsules, COM icons, status effect and slide position.
static BOOL StatusUpdate(void)
{
    int i, j;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        STATUSWORK *status = &StatusWork[i];
        int grpPlayer = MBPlayerGrpFindPlayer(i, 0);
        int playerNo = grpPlayer;
        StatusNumUpdate(status, status->coinPrev, MBPlayerCoinGet(playerNo), 6);
        if (GWPartyGet() != FALSE || GWBoardNoGet() != 1) {
            StatusNumUpdate(status, status->starPrev, MBPlayerStarGet(playerNo), 10);
        }
        StatusNumSprUpdate(status);
        status->coinPrev = MBPlayerCoinGet(playerNo);
        status->starPrev = MBPlayerStarGet(playerNo);
        GwPlayer[playerNo].level = MBPlayerRankGet(playerNo);
        HuSprBankSet(status->gid, STATUS_SPRNO_RANK, GwPlayer[playerNo].level & 3); // MATCH HACK
        HuSprBankSet(status->gid, STATUS_SPRNO_GRP, StatusOwnerGet(i));
        MBSprNumSet(status->gid, STATUS_SPRNO_COIN_NUM, MBPlayerCoinGet(playerNo));
        if (GWPartyGet() != FALSE || GWBoardNoGet() != 1) {
            MBSprNumSet(status->gid, STATUS_SPRNO_STAR_NUM, MBPlayerStarGet(playerNo));
        }
        for (j = 0; j < MBPlayerCapsuleMaxGet(); j++) {
            int capsuleNo = MBPlayerCapsuleGet(playerNo, j);
            if (capsuleNo != -1 && status->capsuleDispF) {
                HuSprBankSet(status->gid, STATUS_SPRNO_CAPSULE + j, MBCapsuleColorGet(capsuleNo));
                HuSprDispOn(status->gid, STATUS_SPRNO_CAPSULE + j);
            } else {
                HuSprDispOff(status->gid, STATUS_SPRNO_CAPSULE + j);
            }
        }
        if (GwPlayer[playerNo].comF) {
            HuSprDispOn(status->gid, STATUS_SPRNO_COM);
        } else {
            HuSprDispOff(status->gid, STATUS_SPRNO_COM);
        }
        if (GWTeamFGet()) {
            j = MBPlayerGrpFindOpp(playerNo);
            if (GwPlayer[j].comF) {
                HuSprDispOn(status->gid, STATUS_SPRNO_COM2);
            } else {
                HuSprDispOff(status->gid, STATUS_SPRNO_COM2);
            }
        }
        if (MBPlayerStatusEffGet(playerNo) != 0) {
            HuSprDispOn(status->gid, STATUS_SPRNO_EFF);
            HuSprBankSet(status->gid, STATUS_SPRNO_EFF, StatusEffBankTbl[MBPlayerStatusEffGet(playerNo)]);
            if (MBPlayerStatusEffCountGet(playerNo) > 1 && MBPlayerStatusEffGet(playerNo) != 6) {
                HuSprDispOn(status->gid, STATUS_SPRNO_EFFNUM);
                j = MBPlayerStatusEffCountGet(playerNo);
                if (j > 9) {
                    j = 9;
                }
                HuSprBankSet(status->gid, STATUS_SPRNO_EFFNUM, j);
            } else {
                HuSprDispOff(status->gid, STATUS_SPRNO_EFFNUM);
            }
        } else {
            HuSprDispOff(status->gid, STATUS_SPRNO_EFF);
            HuSprDispOff(status->gid, STATUS_SPRNO_EFFNUM);
        }
        if (GWTeamFGet()) {
            float posX, posY, scale;
            j = MBPlayerMoveFlagTeamCheck(playerNo) ? 1 : 0;
            HuSprPriSet(status->gid, STATUS_SPRNO_FACE, 1490 - j);
            posX = StatusSprPosTbl[STATUS_SPRNO_FACE].x;
            posY = StatusSprPosTbl[STATUS_SPRNO_FACE].y;
            scale = 1.0f;
            if (j == 0) {
                scale = 0.75f;
                posY += 4.0f;
            }
            HuSprPosSet(status->gid, STATUS_SPRNO_FACE, posX, posY);
            HuSprScaleSet(status->gid, STATUS_SPRNO_FACE, scale, scale);
            j = 1 - j;
            HuSprPriSet(status->gid, STATUS_SPRNO_FACE2, 1490 - j);
            posX = StatusSprPosTbl[STATUS_SPRNO_FACE2].x;
            posY = StatusSprPosTbl[STATUS_SPRNO_FACE2].y;
            scale = 1.0f;
            if (j == 0) {
                scale = 0.75f;
                posY += 4.0f;
            }
            HuSprPosSet(status->gid, STATUS_SPRNO_FACE2, posX, posY);
            HuSprScaleSet(status->gid, STATUS_SPRNO_FACE2, scale, scale);
        }
        if (!GWTeamFGet()) {
            HuSprDispOff(status->gid, STATUS_SPRNO_COM2);
            HuSprDispOff(status->gid, 17);
            HuSprDispOff(status->gid, 18);
        }
        StatusPosUpdate(status);
    }
    return FALSE;
}

// StatusUpdate calls this to advance a panel slide and place its sprite group.
static void StatusPosUpdate(STATUSWORK *status)
{
    float weight;
    float time;
    HuVec2f pos;
    if (status->time >= status->timeMax) {
        status->moveF = FALSE;
        return;
    }
    time = (float)(++status->time) / status->timeMax;
    switch (status->moveType) {
        case STATUS_MOVE_LINEAR:
            weight = time;
            break;

        case STATUS_MOVE_SIN:
            weight = sin(M_PI * (time * 90.0f) / 180.0);
            break;

        case STATUS_MOVE_REVCOS:
            weight = 1 - cos(M_PI * (time * 90.0f) / 180.0);
            break;
    }
    pos.x = status->posBegin.x + (weight * (status->posEnd.x - status->posBegin.x));
    pos.y = status->posBegin.y + (weight * (status->posEnd.y - status->posBegin.y));
    HuSprGrpPosSet(status->gid, pos.x, pos.y);
}

// Starts a 16-frame reverse-cosine slide between the supplied positions.
void MBStatusMoveTo(int playerNo, HuVecF *posBegin, HuVecF *posEnd)
{
    MBStatusMoveSet(playerNo, posBegin, posEnd, STATUS_MOVE_REVCOS, 16);
}

// Stores slide endpoints and timing for the per-frame update.
static inline void StatusMoveSet(STATUSWORK *status, HuVecF *posBegin, HuVecF *posEnd, int type,
                                 int time)
{
    status->posBegin.x = posBegin->x;
    status->posBegin.y = posBegin->y;
    status->posEnd.x = posEnd->x;
    status->posEnd.y = posEnd->y;
    status->moveType = type;
    status->time = 0;
    status->timeMax = time;
    status->moveF = TRUE;
}

// Starts a player panel slide; a null start position means its current position.
void MBStatusMoveSet(int playerNo, HuVecF *posBegin, HuVecF *posEnd, int type, int time)
{
    STATUSWORK *status = StatusGet(playerNo);
    if (posBegin == NULL) {
        HuVecF pos;
        MBStatusPosGet(playerNo, &pos);
        StatusMoveSet(status, &pos, posEnd, type, time);
    } else {
        StatusMoveSet(status, posBegin, posEnd, type, time);
    }
}

// Starts a slide by panel slot rather than by player identity.
void MBStatusNoMoveSet(int statusNo, HuVecF *posBegin, HuVecF *posEnd, int type, int time)
{
    STATUSWORK *status = &StatusWork[statusNo];
    if (posBegin == NULL) {
        HuVecF pos;
        MBStatusNoPosGet(statusNo, &pos);
        StatusMoveSet(status, &pos, posEnd, type, time);
    } else {
        StatusMoveSet(status, posBegin, posEnd, type, time);
    }
}

// Returns the shown position for a panel slot.
void MBStatusPosOnGet(int statusNo, HuVec2f *pos)
{
    if (!GWTeamFGet()) {
        pos->x = StatusPosOn[statusNo].x;
        pos->y = StatusPosOn[statusNo].y;
    } else {
        pos->x = StatusPosOn[statusNo].x;
        pos->y = StatusPosOn[statusNo].y;
    }
}

// Returns the hidden off-screen position for a panel slot.
void MBStatusPosOffGet(int statusNo, HuVec2f *pos)
{
    if (!GWTeamFGet()) {
        pos->x = StatusPosOff[statusNo].x;
        pos->y = StatusPosOff[statusNo].y;
    } else {
        pos->x = StatusPosOff[statusNo].x;
        pos->y = StatusPosOff[statusNo].y;
    }
}

// Reports whether the player's status panel has finished moving.
BOOL MBStatusMoveCheck(int playerNo)
{
    STATUSWORK *status = StatusGet(playerNo);
    return status->moveF == FALSE;
}

// Reports whether every active status panel has finished moving.
BOOL MBStatusOffCheckAll(void)
{
    int i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (StatusWork[i].offF && StatusWork[i].moveF) {
            return FALSE;
        }
    }
    return TRUE;
}

// Changes target visibility and slides the panel. Showing selects its slot.
static void StatusDispSet(int playerNo, int statusNo, BOOL dispF)
{
    STATUSWORK *status = StatusGet(playerNo);
    HuVec2f posBegin;
    HuVec2f posEnd;

    if (!dispF) {
        if (!status->dispF) {
            return;
        }
        posBegin = status->posEnd;
        posEnd = status->posBegin;
        MBStatusMoveSet(playerNo, (HuVecF *)&posBegin, (HuVecF *)&posEnd, STATUS_MOVE_REVCOS, 16);
        status->dispF = FALSE;
        status->moveF = TRUE;
    } else {
        if (status->dispF) {
            return;
        }
        MBStatusPosOffGet(statusNo, &posBegin);
        MBStatusPosOnGet(statusNo, &posEnd);
        MBStatusMoveSet(playerNo, (HuVecF *)&posBegin, (HuVecF *)&posEnd, STATUS_MOVE_SIN, 16);
        status->dispF = TRUE;
        status->moveF = TRUE;
    }
    if (dispF) {
        status->no = statusNo;
        if (status->no < 2) {
            MBStatusLayoutSet(playerNo, STATUS_LAYOUT_TOP);
        } else {
            MBStatusLayoutSet(playerNo, STATUS_LAYOUT_BOTTOM);
        }
    }
}

// Requests a player's panel visibility.
void MBStatusDispSet(int playerNo, BOOL dispF)
{
    if (!GWTeamFGet()) {
        StatusDispSet(playerNo, playerNo, dispF);
    } else {
        StatusDispSet(playerNo, playerNo, dispF);
    }
}

// Requests slot-zero display for focused board events.
void MBStatusDispFocusSet(int playerNo, BOOL dispF)
{
    StatusDispSet(playerNo, 0, dispF);
}

// Saves each player's panel visibility and slot before a temporary UI sequence.
void MBStatusDispBackup(void)
{
    int i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        StatusDispBackup[i].dispF = MBStatusDispGet(i);
        StatusDispBackup[i].no = MBStatusNoGet(i);
    }
}

// Restores saved visibility and positions immediately.
void MBStatusDispRestoreForce(void)
{
    int i;
    STATUSWORK *status;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        status = StatusGet(i);
        status->dispF = StatusDispBackup[i].dispF;
        status->no = StatusDispBackup[i].no;
        if (status->dispF) {
            MBStatusPosOffGet(status->no, &status->posBegin);
            MBStatusPosOnGet(status->no, &status->posEnd);
        } else {
            MBStatusPosOnGet(status->no, &status->posBegin);
            MBStatusPosOffGet(status->no, &status->posEnd);
        }
        HuSprGrpPosSet(status->gid, status->posEnd.x, status->posEnd.y);
    }
}

// Restores saved visibility through the normal slide behavior.
void MBStatusDispRestore(void)
{
    int i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        StatusDispSet(i, StatusDispBackup[i].no, StatusDispBackup[i].dispF);
    }
}

// Returns the requested visibility of a player's panel.
BOOL MBStatusDispGet(int playerNo)
{
    STATUSWORK *status = StatusGet(playerNo);
    return status->dispF;
}

// Returns the panel slot assigned to the player.
int MBStatusNoGet(int playerNo)
{
    STATUSWORK *status = StatusGet(playerNo);
    return status->no;
}

// Applies a visibility request to every player.
void MBStatusDispSetAll(BOOL dispF)
{
    int i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusDispSet(i, dispF);
    }
}

// Places a panel at a visibility endpoint and stops its slide.
void MBStatusDispForceSet(int playerNo, BOOL dispF)
{
    STATUSWORK *status = StatusGet(playerNo);
    status->dispF = dispF;
    if (dispF) {
        MBStatusPosOffGet(status->no, &status->posBegin);
        MBStatusPosOnGet(status->no, &status->posEnd);
    } else {
        MBStatusPosOnGet(status->no, &status->posBegin);
        MBStatusPosOffGet(status->no, &status->posEnd);
    }
    HuSprGrpPosSet(status->gid, status->posEnd.x, status->posEnd.y);
    status->time = status->timeMax = 0;
    status->no = playerNo;
    if (status->no < 2) {
        MBStatusLayoutSet(playerNo, STATUS_LAYOUT_TOP);
    } else {
        MBStatusLayoutSet(playerNo, STATUS_LAYOUT_BOTTOM);
    }
    status->moveF = FALSE;
}

// Places every player's panel at its requested endpoint.
void MBStatusDispForceSetAll(BOOL dispF)
{
    int i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusDispForceSet(i, dispF);
    }
}

// Enables or suppresses capsule icons for one status panel.
void MBStatusCapsuleDispSet(int statusNo, BOOL dispF)
{
    STATUSWORK *status = &StatusWork[statusNo];
    if (dispF) {
        status->capsuleDispF = TRUE;
    } else {
        status->capsuleDispF = FALSE;
    }
}

// Stores the panel-slot layout index.
void MBStatusLayoutSet(int statusNo, int layoutNo)
{
    STATUSWORK *status = &StatusWork[statusNo];
    status->layoutNo = layoutNo;
}

// Selects the capsule slot that receives the pulse animation.
void MBStatusCapsuleFocusSet(int statusNo, int index)
{
    STATUSWORK *status = &StatusWork[statusNo];
    status->capsuleFocus = index;
}

static STATUSWORK *StatusGet(int playerNo)
{
    return &StatusWork[playerNo];
}

// Copies the current sprite-group position for a player's panel.
void MBStatusPosGet(int playerNo, HuVecF *pos)
{
    STATUSWORK *status = StatusGet(playerNo);
    HUSPR_GROUP *spriteGroup = &HuSprGrpData[status->gid];
    pos->x = spriteGroup->pos.x;
    pos->y = spriteGroup->pos.y;
    pos->z = 0;
}

// Copies the current sprite-group position for a panel slot.
void MBStatusNoPosGet(int statusNo, HuVecF *pos)
{
    STATUSWORK *status = &StatusWork[statusNo];
    HUSPR_GROUP *spriteGroup = &HuSprGrpData[status->gid];
    pos->x = spriteGroup->pos.x;
    pos->y = spriteGroup->pos.y;
    pos->z = 0;
}

// Empty in the shipped build.
void MBStatusIconSet(void)
{
}

// Loads an animation into the model heap, creates its sprite in bank zero and returns both.
void MBSprCreate(int dataNum, int prio, ANIMDATA **animP, HUSPRID *sprIdP)
{
    HUSPRID sprId;
    void *dataCopy;
    void *data;
    ANIMDATA *anim;
    data = MBDataRead(dataNum, 2);
    dataCopy = data;
    anim = HuSprAnimRead(dataCopy);
    sprId = HuSprCreate(anim, prio, 0);
    if (animP) {
        *animP = anim;
    }
    if (sprIdP) {
        *sprIdP = sprId;
    }
}

// Status totals use three digit sprites; single digits move into the middle slot and bank ten
// replaces leading hundreds. Values should be 0 to 999; this does not clamp them.
void MBSprNumSet(HUSPR_GROUPID gid, s16 memberNo, int num)
{
    int hundredsDigit = num / 100;
    int tensDigit = (num - (hundredsDigit * 100)) / 10;
    int onesDigit = (num - ((hundredsDigit * 100) + (tensDigit * 10))) % 10;
    if (hundredsDigit == 0) {
        HuSprBankSet(gid, memberNo + 2, 10);
    } else {
        HuSprBankSet(gid, memberNo + 2, hundredsDigit);
    }
    if (tensDigit == 0 && hundredsDigit == 0) {
        HuSprBankSet(gid, memberNo + 1, onesDigit);
        HuSprDispOff(gid, memberNo);
    } else {
        HuSprBankSet(gid, memberNo + 1, tensDigit);
        HuSprBankSet(gid, memberNo, onesDigit);
        HuSprDispOn(gid, memberNo);
    }
}

// Registered with the pause process; does nothing in MP7.
static void StatusPauseHook(BOOL dispF)
{
}

// Minigame selection calls this each animation frame with progress from zero to one; the panel
// cycles through five blends and settles on colorEnd.
void MBStatusRainbowSet(int statusNo, float progress, int colorEnd)
{
    STATUSWORK *status = StatusGet(statusNo);
    int colorTime;
    float weight;
    float weightRev;
    int colorNo;
    int colorNext;
    GXColor colorBorder;
    GXColor color;

    colorTime = 5.0f * progress;
    if (colorTime < 5) {
        colorNo = RainbowColorTbl[colorTime];
        if (colorTime < 4) {
            colorNext = RainbowColorTbl[colorTime + 1];
        } else {
            colorNext = colorEnd;
        }
        weight = fmod(5.0f * progress, 1.0f);
        weightRev = 1.0f - weight;
        color.r = (weightRev * StatusColTbl[colorNo].r) + (weight * StatusColTbl[colorNext].r);
        color.g = (weightRev * StatusColTbl[colorNo].g) + (weight * StatusColTbl[colorNext].g);
        color.b = (weightRev * StatusColTbl[colorNo].b) + (weight * StatusColTbl[colorNext].b);
        colorBorder.r = (weightRev * StatusBorderColTbl[colorNo].r) +
                        (weight * StatusBorderColTbl[colorNext].r);
        colorBorder.g = (weightRev * StatusBorderColTbl[colorNo].g) +
                        (weight * StatusBorderColTbl[colorNext].g);
        colorBorder.b = (weightRev * StatusBorderColTbl[colorNo].b) +
                        (weight * StatusBorderColTbl[colorNext].b);
    } else {
        color = StatusColTbl[colorEnd];
        colorBorder = StatusBorderColTbl[colorEnd];
    }
    HuSprColorSet(status->gid, 0, color.r, color.g, color.b);
    HuSprColorSet(status->gid, 3, colorBorder.r, colorBorder.g, colorBorder.b);
}

// Stores a player's status color and tints the panel. Outside party mode the color is forced by
// slot.
void MBStatusColorSet(int playerNo, int color)
{
    STATUSWORK *status = StatusGet(playerNo);
    if (GWPartyGet() == FALSE) {
        int colorNo;
        if (playerNo > 0) {
            colorNo = STATUS_COLOR_BLUE;
        } else {
            colorNo = STATUS_COLOR_RED;
        }
        color = colorNo;
    }
    HuSprColorSet(status->gid, 0, StatusColTbl[color].r, StatusColTbl[color].g,
                  StatusColTbl[color].b);
    HuSprColorSet(status->gid, 3, StatusBorderColTbl[color].r, StatusBorderColTbl[color].g,
                  StatusBorderColTbl[color].b);
    GwPlayer[StatusLeaderGet(playerNo)].statusEff = color;
}

// Returns the status color stored for a player.
int MBStatusColorGet(int playerNo)
{
    int leader = MBPlayerGrpFindPlayer(playerNo, 0);
    return GwPlayer[leader].statusEff;
}

// Applies the same status color to every player.
void MBStatusColorAllSet(int color)
{
    int i;
    for (i = 0; i < MBPlayerTurnNum; i++) {
        MBStatusColorSet(i, color);
    }
}

// Advances the fade timer of each active count-change sprite and sets its blend.
static void StatusNumSprFade(STATUSWORK *status)
{
    int j;
    for (j = 0; j < STATUS_PARTICLE_NUM; j++) {
        int member = j + STATUS_SPR_PARTICLE;
        HUSPRITE *sp = &HuSprData[HuSprGrpData[status->gid].sprId[member]];
        if (!(sp->attr & HUSPR_ATTR_DISPOFF)) {
            sp->work[0]++;
            if (sp->work[0] >= 16) {
                HuSprAttrSet(status->gid, member, HUSPR_ATTR_DISPOFF);
            } else {
                float alpha = 1.0f;
                if (sp->work[0] >= 8) {
                    alpha = MBCosDeg(11.25f * (s16)(sp->work[0] - 8));
                }
                HuSprTPLvlSet(status->gid, member, 0.9f * alpha);
            }
        }
    }
}

// Moves and fades the active count-change effect sprites of a panel.
static void StatusNumSprUpdate(STATUSWORK *status)
{
    float *velY;
    int i, j;
    for (i = 0; i < STATUS_PARTICLE_NUM; i++) {
        int member = i + STATUS_SPR_PARTICLE;
        HUSPRITE *sp = &HuSprData[HuSprGrpData[status->gid].sprId[member]];
        if (!(sp->attr & HUSPR_ATTR_DISPOFF)) {
            float posX, ofs, posY;
            ofs = 0.0234375f * (((sp->work[1] >> 8) & 0xFF) - 128);
            velY = (float *)&sp->work[2];
            posX = sp->pos.x + ofs;
            posY = sp->pos.y + *velY;
            HuSprPosSet(status->gid, member, posX, posY);
            *velY += 0.5f;
            ofs = 0.0390625f * ((sp->work[1] & 0xFF) - 128);
            posX = sp->zRot + ofs;
            HuSprZRotSet(status->gid, member, posX);
        }
    }
    StatusNumSprFade(status);
}

// Spawns effect sprites over the digits that changed between prev and num.
static void StatusNumUpdate(STATUSWORK *status, int prev, int num, int memberNo)
{
    int list[3];
    int count;
    int idx;
    float *velY;
    int i, j;
    int member;
    HUSPRITE *sp;
    int numHundreds, prevHundreds, numTens, prevTens;
    if (prev != num && prev >= 0 && !MBWipeSpecialStatGet()) {
        prevHundreds = prev / 100;
        prevTens = (prev - (prevHundreds * 100)) / 10;
        numHundreds = num / 100;
        numTens = (num - (numHundreds * 100)) / 10;
        count = 3;
        if (prevHundreds == numHundreds) {
            count--;
            if (prevTens == numTens) {
                count--;
            }
        }
        idx = 0;
        while (idx < count) {
            for (i = 0; i < STATUS_PARTICLE_NUM; i++) {
                member = i + STATUS_SPR_PARTICLE;
                sp = &HuSprData[HuSprGrpData[status->gid].sprId[member]];
                if (sp->attr & HUSPR_ATTR_DISPOFF) {
                    list[idx++] = member;
                    if (idx >= count) {
                        break;
                    }
                }
            }
            if (idx < count) {
                for (j = 0; j < STATUS_PARTICLE_NUM; j++) {
                    int member = j + STATUS_SPR_PARTICLE;
                    HUSPRITE *sp = &HuSprData[HuSprGrpData[status->gid].sprId[member]];
                    if (!(sp->attr & HUSPR_ATTR_DISPOFF)) {
                        sp->work[0]++;
                        if (sp->work[0] >= 16) {
                            HuSprAttrSet(status->gid, member, HUSPR_ATTR_DISPOFF);
                        } else {
                            float alpha = 1.0f;
                            if (sp->work[0] >= 8) {
                                alpha = MBCosDeg(11.25f * (s16)(sp->work[0] - 8));
                            }
                            HuSprTPLvlSet(status->gid, member, 0.9f * alpha);
                        }
                    }
                }
                idx = 0;
            }
        }
        if (prev < 10) {
            memberNo++;
        }
        for (idx = 0; idx < count; idx++) {
            sp = &HuSprData[HuSprGrpData[status->gid].sprId[memberNo + idx]];
            i = list[idx];
            HuSprAttrReset(status->gid, i, HUSPR_ATTR_DISPOFF);
            HuSprPosSet(status->gid, i, sp->pos.x, sp->pos.y);
            HuSprScaleSet(status->gid, i, 1.5f * sp->scale.x, 1.5f * sp->scale.y);
            HuSprZRotSet(status->gid, i, 0.0f);
            HuSprBankSet(status->gid, i, sp->bank);
            sp = &HuSprData[HuSprGrpData[status->gid].sprId[i]];
            sp->work[0] = 0;
            sp->work[1] = MBRandMod(0x10000);
            velY = (float *)&sp->work[2];
            if (num >= prev) {
                *velY = -6.0f * (0.5f + (0.5f * RANDF()));
            } else {
                *velY = 0.1f * (0.1f + (0.9f * RANDF()));
            }
        }
    }
}

// Returns the data number of the animation behind sprite member no for a player.
int MBStatusFileGet(int playerNo, int no)
{
    int dataNum = 0;
    if (StatusAnimNoTbl[no] < 0) {
        int index = 0;
        int charNo;
        if (no != STATUS_SPRNO_FACE) {
            index = 1;
        }
        charNo = GwPlayerConf[MBPlayerGrpFindPlayer(playerNo, index)].charNo;
        dataNum = StatusCharFileTbl[charNo];
    } else if (no == 13 && GWPartyGet() == FALSE && GWBoardNoGet() == 4) {
        dataNum = 0x8004C;
    } else {
        dataNum = StatusFileTbl[StatusAnimNoTbl[no]];
        if (no == 1 && GWTeamFGet()) {
            dataNum++;
        }
    }
    return MBBoardDataNumGet(dataNum);
}

// Returns the loaded animation behind sprite member no for a player.
ANIMDATA *MBStatusAnimGet(int playerNo, int no)
{
    ANIMDATA *anim = NULL;
    if (StatusAnimNoTbl[no] < 0) {
        int index = 0;
        if (no != STATUS_SPRNO_FACE) {
            index = 1;
        }
        anim = StatusAnim[MBPlayerGrpFindPlayer(playerNo, index) + STATUS_ANIM_FACE];
    } else {
        anim = StatusAnim[StatusAnimNoTbl[no]];
    }
    return anim;
}

// Returns the current bank of a panel sprite member, or 0 if it does not exist.
s16 MBStatusBankGet(int playerNo, int no)
{
    int bank = 0;
    STATUSWORK *status = &StatusWork[playerNo];
    if (HuSprGrpData[status->gid].sprId[no] > 0) {
        HUSPRITE *sp = &HuSprData[HuSprGrpData[status->gid].sprId[no]];
        bank = sp->bank;
    }
    return bank;
}

// Returns the draw priority configured for a sprite member.
s16 MBStatusSprPriGet(int playerNo, int no)
{
    return StatusSprPriTbl[no];
}

// Returns the screen position of a panel sprite member, or zero if it does not exist.
void MBStatusSprPosGet(int playerNo, int no, HuVec2f *pos)
{
    STATUSWORK *status;
    HUSPR_GROUP *group;
    pos->x = pos->y = 0.0f;
    status = &StatusWork[playerNo];
    group = &HuSprGrpData[status->gid];
    if (group->sprId[no] > 0) {
        HUSPRITE *sp = &HuSprData[group->sprId[no]];
        pos->x = group->pos.x + sp->pos.x;
        pos->y = group->pos.y + sp->pos.y;
    }
}

// Swaps the face sprites and animations between two panels.
void MBStatusCharSwap(int playerNoA, int playerNoB)
{
    HUSPR_GROUP *groupA = &HuSprGrpData[StatusWork[playerNoA].gid];
    HUSPR_GROUP *groupB = &HuSprGrpData[StatusWork[playerNoB].gid];
    ANIMDATA *animTmp;
    int a, b;
    int tmp;
    tmp = groupA->sprId[STATUS_SPRNO_FACE];
    groupA->sprId[STATUS_SPRNO_FACE] = groupB->sprId[STATUS_SPRNO_FACE];
    groupB->sprId[STATUS_SPRNO_FACE] = tmp;
    tmp = groupA->sprId[STATUS_SPRNO_FACE2];
    groupA->sprId[STATUS_SPRNO_FACE2] = groupB->sprId[STATUS_SPRNO_FACE2];
    groupB->sprId[STATUS_SPRNO_FACE2] = tmp;
    a = MBPlayerGrpFindPlayer(playerNoA, 0);
    b = MBPlayerGrpFindPlayer(playerNoB, 0);
    animTmp = StatusAnim[a + STATUS_ANIM_FACE];
    StatusAnim[a + STATUS_ANIM_FACE] = StatusAnim[b + STATUS_ANIM_FACE];
    StatusAnim[b + STATUS_ANIM_FACE] = animTmp;
    if (GWTeamFGet()) {
        a = MBPlayerGrpFindPlayer(playerNoA, 1);
        b = MBPlayerGrpFindPlayer(playerNoB, 1);
        animTmp = StatusAnim[a + STATUS_ANIM_FACE];
        StatusAnim[a + STATUS_ANIM_FACE] = StatusAnim[b + STATUS_ANIM_FACE];
        StatusAnim[b + STATUS_ANIM_FACE] = animTmp;
    }
}
