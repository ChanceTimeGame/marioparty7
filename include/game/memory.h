#ifndef _GAME_MEMORY_H
#define _GAME_MEMORY_H

#include "dolphin.h"

typedef struct MemoryBlock_s MEMORY_BLOCK;

struct MemoryBlock_s {
    /* 0x00 */ s32 spanBytes;
    /* 0x04 */ u8 validityMarker;
    /* 0x05 */ u8 isAllocated;
    /* 0x08 */ MEMORY_BLOCK *previous;
    /* 0x0C */ MEMORY_BLOCK *next;
    /* 0x10 */ u32 allocationTag;
    /* 0x14 */ u32 callerAddress;
    /* 0x18 */ u32 dataFileId;
};

/* Heap indices; backing sizes are HeapSizeTbl in game/malloc.c. */
enum {
    HEAP_SYSTEM, /* 2368 KB */
    HEAP_SOUND,  /* 768 KB */
    HEAP_DATA,   /* 11 MB, models and DVD data */
    HEAP_DVD,    /* 5 MB */
    HEAP_SPACE   /* all remaining OS heap space */
};
typedef int HEAPID;

#define HU_MEMNUM_OVL 0x10000000
#define HEAP_HEAP 0

void HuMemInitAll(void);
void *HuMemInit(void *heapStorage, s32 heapSize);
void HuMemDCFlushAll(void);
void HuMemDCFlush(HEAPID heap);
void *HuMemDirectMalloc(HEAPID heap, s32 size);
void *HuMemDirectMallocNum(HEAPID heap, s32 size, u32 num);
void *HuMemDirectTailMalloc(HEAPID heap, s32 size);
void *HuMemDirectTailMallocNum(HEAPID heap, s32 size, u32 num);
void *HuMemDirectRealloc(HEAPID heap, void *allocation, s32 size);
void HuMemDirectFree(void *ptr);
void HuMemDirectFreeNum(HEAPID heap, u32 num);
s32 HuMemUsedMallocSizeGet(HEAPID heap);
s32 HuMemUsedMallocBlockGet(HEAPID heap);
u32 HuMemHeapSizeGet(HEAPID heap);
void *HuMemHeapPtrGet(HEAPID heap);

/* game/memory.c */
void *HuMemHeapInit(void *heap, s32 size);
void *HuMemMemoryAlloc(void *heap, s32 size, u32 retAddr);
void *HuMemMemoryAllocNum(void *heap, s32 size, u32 num, u32 retAddr);
void *HuMemTailMemoryAlloc(void *heap, s32 size, u32 retAddr);
void *HuMemTailMemoryAllocNum(void *heap, s32 size, u32 num, u32 retAddr);
void *HuMemMemoryRealloc(void *heap, void *ptr, s32 size, u32 retAddr);
void HuMemMemoryFree(void *ptr, u32 retAddr);
void HuMemMemoryFreeNum(void *heap, u32 num, u32 retAddr);
s32 HuMemUsedMemorySizeGet(void *heap);
s32 HuMemUsedMemoryBlockGet(void *heap);


BOOL HuMemMemoryKeySet(void *ptr, u32 key);
s32 HuMemMemoryAllocSizeGet(s32 size);
s32 HuMemMaxMemorySizeGet(void *heapPtr);
void HuMemHeapDump(void *heap, s16 status);
s32 HuMemMemorySizeGet(void *ptr);
u32 HuMemMemoryKeyGet(void *ptr);
BOOL HuMemMemoryNumSet(void *ptr, u32 num);

#endif
