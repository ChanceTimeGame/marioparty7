#ifndef _GAME_DATA_H
#define _GAME_DATA_H

#include "dolphin/types.h"
#include "dolphin/dvd.h"
#include "game/memory.h"

typedef struct HuDataStat_s {
    s32 dirId;
    void *dirP;
    void *fileDataP;
    u32 rawLen;
    u32 readLen;
    u32 readOfs;
    u32 decodeType;
    BOOL used;
    s32 num;
    u32 status;
    DVDFileInfo dvdFile;
} HUDATASTAT;

void HuDataInit(void);
s32 HuDataReadChk(int dataNum);
HUDATASTAT *HuDataGetStatus(void *dirP);
void *HuDataGetDirPtr(int dataNum);
HUDATASTAT *HuDataDirRead(int dataNum);
HUDATASTAT *HuDataDirSet(void *dirP, int dataNum);
void HuDataDirReadAsyncCallBack(s32 result, DVDFileInfo *fileInfo);
void HuDataDirCancel(s16 statId);
void HuDataDirCancelAsync(s16 statId);
BOOL HuDataDirCloseAsync(s16 statId);
s32 HuDataDirReadAsync(int dataNum);
s32 HuDataDirReadNumAsync(int dataNum, s32 num);
BOOL HuDataGetAsyncStat(s32 statId);
void *HuDataRead(int dataNum);
void *HuDataReadNum(int dataNum, s32 num);
void *HuDataSelHeapRead(int dataNum, HEAPID heap);
void *HuDataSelHeapReadNum(int dataNum, s32 num, HEAPID heap);
void **HuDataReadMulti(int *dataNum);
s32 HuDataGetSize(int dataNum);
void HuDataClose(void *ptr);
void HuDataCloseMulti(void **ptrTbl);
void HuDataDirClose(int dataNum);
void HuDataDirCloseNum(s32 num);
void HuDataDirCloseAll(void);
void *HuDataReadNumHeapShortForce(u32 dataNum, s32 num, HEAPID heap);
void *HuDataDVDDirOpen(u32 dataNum, s32 num);
void HuDataDVDDirClose(void *archiveHeader);
void *HuDataDVDDirFileRead(u32 dataNum, void *dirHeader, s32 num, HEAPID heap);

void HuDecodeData(void *src, void *dst, u32 size, s32 decodeType);

extern u32 DirDataSize;

#endif
