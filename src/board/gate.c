#include "dolphin.h"
#include "dolphin/math.h"
int sprintf();
#include "string.h"

#include "game/board/gate.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"
#include "humath.h"

/* Board engine functions used here; no shared board headers exist yet. */
extern OMOBJMAN *MBObjMan;
s16 MBModelCreate(int dataNum, int *motTbl, int hookF);
void MBModelKill(s16 modelId);
void MBMotionSet(s16 modelId, int motNo, u32 attr);
void MBMotionShiftSet(s16 modelId, int motNo, float time, float shiftTime, u32 attr);
float MBMotionTimeGet(s16 modelId);
void MBModelPosGet(s16 modelId, Vec *pos);
void MBModelPosSetV(s16 modelId, Vec *pos);
void MBModelRotSet(s16 modelId, float x, float y, float z);
int MBBoardDataNumGet(int dataNum);
int MBMasuRawNumGet(void);
void *MBMasuGet(s16 masuId);
u16 MBMasuMoveFlagGet(s16 masuId);
void MBMasuPosGet(s16 masuId, Vec *pos);
int MBMasuPathNoLoopCheck(s16 masuId, s16 *path);
void MBWalkNumDispSet(int playerNo, int dispF);
void MBPlayerPosGet(int playerNo, Vec *pos);
void MBPlayerRotateStart(int playerNo, int angle, int frames);
int MBPlayerRotateCheck(int playerNo);
void MBPlayerMotIdleSet(int playerNo);
int MBPlayerCoinGet(int playerNo);
void MBCameraViewSet(int playerNo, int view);
void MBCameraMotionWait(void);
void MBCameraFocusModelSet(s16 modelId);
int MBCoinAddProcExec(int mode, int playerNo, int coinMin, int coinMax, int a, int b, int c, int d);
int MBAudFXPlay(int seId);
int MBWinCreate(int type, int mesNo, int posNo);
int MBWinCreateChoice(int type, int mesNo, int posNo, int choice);
void MBWinWait(s16 winId);
int MBWinChoiceGet(s16 winId);
void MBWinInsertMesSet(s16 winId, char *mes, int no);
void MBComChoiceUpSet(void);
int MBKillCheck(void);
int MBAngleMoveTo(float *angle, float target, float speed);

/* Gate masu bit in the masu flag. */
#define MASU_FLAG_BATTAN 0x4000

#define GATE_MAX 8
#define MASU_LINK_MAX 2

typedef struct MasuData_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u16 flag;
} MASUDATA;

typedef struct GateBattanWork_s {
    /* 0x00 */ u8 doneF : 1;
    /* 0x04 */ int playerNo;
    /* 0x08 */ int mode;
    /* 0x0C */ s16 modelId;
    /* 0x0E */ s16 masuId;
    /* 0x10 */ float rotY;
    /* 0x14 */ float masuAngle;
    /* 0x18 */ float targetAngle;
    /* 0x1C */ int no;
    /* 0x20 */ s16 time;
    /* 0x22 */ s16 maxTime;
    /* 0x24 */ OMOBJ *obj;
} GATEBATTAN_WORK;

static GATEBATTAN_WORK *GateBattanDataP[GATE_MAX];
/* Unused; keeps the .sbss gap after GateBattanNum. */
static int GateBattanUnused;
static int GateBattanNum;

static void GateBattanObjUpdate(OMOBJ *obj);
static void GateBattanMoveStart(GATEBATTAN_WORK *work, int playerNo);
static int GateBattanMoveCheck(GATEBATTAN_WORK *work);

void MBGateInit(void)
{
    GateBattanNum = 0;
    memset(GateBattanDataP, 0, GATE_MAX * sizeof(GATEBATTAN_WORK *));
}

void MBGateClose(void)
{
    int i;
    for (i = 0; i < GateBattanNum; i++) {
        MBGateBattanKill(i);
    }
}

void MBGateCreate(void)
{
    int i;
    for (i = 0; i < MBMasuRawNumGet(); i++) {
        MASUDATA *masu = (MASUDATA *)MBMasuGet(i + 1);
        if (masu->flag & MASU_FLAG_BATTAN) {
            MBGateBattanCreate(i + 1);
        }
    }
}

void MBGateBattanCreate(int masuId)
{
    GATEBATTAN_WORK *work;
    GATEBATTAN_WORK *temp;
    int i;
    Vec startPos;
    Vec endPos;
    Vec pos;
    Vec dir;
    int motTbl[] = { 0x80009, 0x8000A, -1 };
    s16 path[6];

    temp = HuMemDirectMallocNum(HEAP_HEAP, sizeof(GATEBATTAN_WORK), 0x10000000);
    work = temp;
    GateBattanDataP[GateBattanNum] = work;
    memset(work, 0, sizeof(GATEBATTAN_WORK));
    for (i = 0; motTbl[i] >= 0; i++) {
        motTbl[i] = MBBoardDataNumGet(motTbl[i]);
    }
    work->modelId = MBModelCreate(MBBoardDataNumGet(0x80008), motTbl, 0);
    MBMotionSet(work->modelId, 1, 0x40000001);
    work->no = GateBattanNum;
    work->masuId = masuId;
    MBMasuPosGet(masuId, &startPos);
    MBMasuPathNoLoopCheck(masuId, path);
    MBMasuPosGet(path[0], &endPos);
    PSVECSubtract(&endPos, &startPos, &dir);
    work->rotY = work->masuAngle = 180.0 * (atan2(-dir.x, -dir.z) / M_PI);
    PSVECScale(&dir, &dir, 0.5f);
    PSVECAdd(&startPos, &dir, &pos);
    MBModelPosSetV(work->modelId, &pos);
    MBModelRotSet(work->modelId, 0, work->rotY, 0);
    work->obj = omAddObjEx(MBObjMan, 0x104, 0, 0, -1, GateBattanObjUpdate);
    work->obj->work[0] = (u32)work;
    GateBattanNum++;
}

void MBGateBattanKill(int no)
{
    GATEBATTAN_WORK *work = GateBattanDataP[no];
    MBModelKill(work->modelId);
    HuMemDirectFree(work);
    GateBattanDataP[no] = NULL;
}

s16 MBGateMasuEvent(int playerNo, s16 masuId, s16 masuNext)
{
    s16 path[MASU_LINK_MAX];
    int no;
    void *work;

    if (MBMasuMoveFlagGet(masuId) & MASU_FLAG_BATTAN) {
        MBMasuPathNoLoopCheck(masuId, path);
        no = MBGateBattanSearch(masuId);
        work = GateBattanDataP[no];
        if (masuNext == path[0] && !MBGateBattanEvent(playerNo, masuId)) {
            masuNext = path[1];
        }
    }
    return masuNext;
}

int MBGateBattanSearch(s16 masuId)
{
    int i;
    for (i = 0; i < GateBattanNum; i++) {
        GATEBATTAN_WORK *work = GateBattanDataP[i];
        if (work->masuId == masuId) {
            break;
        }
    }
    if (i < GateBattanNum) {
        return i;
    }
    return -1;
}

int MBGateBattanEvent(int playerNo, int masuId)
{
    int result = 1;
    int no;
    GATEBATTAN_WORK *work;
    Vec modelPos;
    Vec playerPos;
    Vec dir;
    float angle;
    int win;
    int choice;
    char buf[16];

    MBWalkNumDispSet(playerNo, 0);
    masuId = GwPlayer[playerNo].masuId;
    no = MBGateBattanSearch(masuId);
    work = GateBattanDataP[no];
    MBModelPosGet(work->modelId, &modelPos);
    MBPlayerPosGet(playerNo, &playerPos);
    PSVECSubtract(&modelPos, &playerPos, &dir);
    angle = 90 - (180.0 * (atan2(dir.z, dir.x) / M_PI));
    MBPlayerRotateStart(playerNo, angle, 15);
    while (!MBPlayerRotateCheck(playerNo)) {
        HuPrcVSleep();
    }
    MBPlayerMotIdleSet(playerNo);
    MBCameraViewSet(playerNo, 0);
    MBCameraMotionWait();
    MBCameraFocusModelSet(-1);
    if (MBPlayerCoinGet(playerNo) < 10) {
        MBAudFXPlay(0x322);
        win = MBWinCreate(1, 0xE0003, 0x18);
        MBWinWait(win);
        result = 0;
    } else {
        MBAudFXPlay(0x322);
        sprintf(buf, "%d", 10);
        win = MBWinCreateChoice(2, 0xE0000, 0x18, 0);
        MBWinInsertMesSet(win, buf, 0);
        if (GwPlayer[playerNo].comF) {
            MBComChoiceUpSet();
        }
        MBWinWait(win);
        choice = MBWinChoiceGet(win);
        if (choice == 1 || choice == -1) {
            MBAudFXPlay(0x322);
            win = MBWinCreate(1, 0xE0002, 0x18);
            MBWinWait(win);
            result = 0;
        } else {
            MBCoinAddProcExec(0, playerNo, -10, -10, 1, 1, 1, 1);
            MBAudFXPlay(0x322);
            win = MBWinCreate(1, 0xE0001, 0x18);
            MBWinWait(win);
            GateBattanMoveStart(work, playerNo);
            while (!GateBattanMoveCheck(work)) {
                HuPrcVSleep();
            }
        }
    }
    MBCameraViewSet(playerNo, 2);
    MBCameraMotionWait();
    MBWalkNumDispSet(playerNo, 1);
    return result;
}

static void GateBattanObjUpdate(OMOBJ *obj)
{
    GATEBATTAN_WORK *work = (GATEBATTAN_WORK *)obj->work[0];
    float weight;
    float motTime;

    if (MBKillCheck()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    switch (work->mode) {
        case 0:
            break;

        case 1:
            if (work->time > work->maxTime) {
                work->doneF = 1;
                work->mode = 2;
                MBMotionShiftSet(work->modelId, 1, 0, 10, 0x40000001);
                return;
            } else {
                weight = ((float)work->time++) / work->maxTime;
                obj->trans.x = obj->rot.x + (weight * (obj->scale.x - obj->rot.x));
                obj->trans.y = obj->rot.y + (weight * (obj->scale.y - obj->rot.y));
                obj->trans.z = obj->rot.z + (weight * (obj->scale.z - obj->rot.z));
                MBModelPosSetV(work->modelId, &obj->trans);
                MBAngleMoveTo(&work->rotY, work->targetAngle, 0.1f);
                MBModelRotSet(work->modelId, 0, work->rotY, 0);
            }
            break;

        case 2:
            if (work->masuId != GwPlayer[work->playerNo].masuId) {
                work->mode = 3;
                work->time = 0;
                work->maxTime = 150;
                work->targetAngle = 180 + work->targetAngle;
                MBMotionShiftSet(work->modelId, 2, 0, 5, 0x40000001);
            }
            break;

        case 3:
            if (work->time > work->maxTime) {
                if (MBAngleMoveTo(&work->rotY, work->masuAngle, 0.2f)) {
                    work->mode = 0;
                    MBMotionShiftSet(work->modelId, 1, 0, 5, 0x40000001);
                    MBAudFXPlay(0x321);
                }
                MBModelRotSet(work->modelId, 0, work->rotY, 0);
                return;
            } else {
                weight = ((float)work->time++) / work->maxTime;
                obj->trans.x = obj->scale.x + (weight * (obj->rot.x - obj->scale.x));
                obj->trans.y = obj->scale.y + (weight * (obj->rot.y - obj->scale.y));
                obj->trans.z = obj->scale.z + (weight * (obj->rot.z - obj->scale.z));
                MBModelPosSetV(work->modelId, &obj->trans);
                MBAngleMoveTo(&work->rotY, work->targetAngle, 0.1f);
                MBModelRotSet(work->modelId, 0, work->rotY, 0);
            }
            break;
    }
    if (work->mode == 1 || work->mode == 3) {
        motTime = MBMotionTimeGet(work->modelId);
        if (motTime == 1.0f || motTime == 25.0f) {
            MBAudFXPlay(0x321);
        }
    }
}

static void GateBattanMoveStart(GATEBATTAN_WORK *work, int playerNo)
{
    s16 path[6];
    Vec masuPos;
    Vec dir;
    Vec startPos;
    Vec endPos;
    s16 masuId;

    work->doneF = 0;
    work->mode = 1;
    work->time = 0;
    work->maxTime = 120;
    work->playerNo = playerNo;
    MBMotionShiftSet(work->modelId, 2, 0, 5, 0x40000001);
    MBModelPosGet(work->modelId, &work->obj->rot);
    MBMasuPosGet(work->masuId, &masuPos);
    masuId = work->masuId;
    MBMasuPathNoLoopCheck(masuId, path);
    MBMasuPosGet(path[0], &startPos);
    MBMasuPosGet(path[1], &endPos);
    PSVECSubtract(&startPos, &masuPos, &startPos);
    PSVECSubtract(&endPos, &masuPos, &endPos);
    PSVECScale(&startPos, &startPos, 0.5f);
    PSVECScale(&endPos, &endPos, 0.5f);
    work->obj->scale.x = masuPos.x + startPos.x + endPos.x;
    work->obj->scale.y = masuPos.y + startPos.y + endPos.y;
    work->obj->scale.z = masuPos.z + startPos.z + endPos.z;
    PSVECSubtract(&work->obj->scale, &work->obj->rot, &dir);
    work->targetAngle = 180.0 * (atan2(dir.x, dir.z) / M_PI);
    MBAudFXPlay(0x321);
}

static int GateBattanMoveCheck(GATEBATTAN_WORK *work)
{
    return work->doneF;
}
