/* Initializes and provides access to the game's memory heaps. */
#include "game/memory.h"
#include "game/init.h"
#include "dolphin/os.h"

/* Initial backing capacities in bytes for HEAP_SYSTEM through HEAP_DVD. */
#define HEAP_SYSTEM_CAPACITY_BYTES (2368 * 1024)
#define HEAP_SOUND_CAPACITY_BYTES (768 * 1024)
#define HEAP_DATA_CAPACITY_BYTES (11 * 1024 * 1024)
#define HEAP_DVD_CAPACITY_BYTES (5 * 1024 * 1024)
#define HEAP_SPACE_CAPACITY_BYTES 0
static u32 HeapSizeTbl[5] = { HEAP_SYSTEM_CAPACITY_BYTES, HEAP_SOUND_CAPACITY_BYTES,
                              HEAP_DATA_CAPACITY_BYTES, HEAP_DVD_CAPACITY_BYTES,
                              HEAP_SPACE_CAPACITY_BYTES };
/* Base addresses returned by HuMemInit for each heap. */
static void *HeapTbl[5];

/* At startup, initializes HEAP_SYSTEM through HEAP_DVD with fixed capacities, then reserves the
 * remaining OS heap space for HEAP_SPACE. */
void HuMemInitAll(void)
{
    s32 heapIndex;
    void *heapStorage;
    u32 freeSpaceBytes;
    for(heapIndex=0; heapIndex<4; heapIndex++) {
        heapStorage = OSAlloc(HeapSizeTbl[heapIndex]);
        if(heapStorage == NULL) {
            OSReport("HuMem> Failed OSAlloc Size:%d(left:%x)\n", HeapSizeTbl[heapIndex],
                     OSCheckHeap(currentHeapHandle));
            return;
        }
        HeapTbl[heapIndex] = HuMemInit(heapStorage, HeapSizeTbl[heapIndex]);
    }
    freeSpaceBytes = OSCheckHeap(currentHeapHandle);
    OSReport("HuMem> left memory space %dKB(%d)\n", freeSpaceBytes/1024, freeSpaceBytes);
    heapStorage = OSAlloc(freeSpaceBytes);
    if(heapStorage == NULL) {
        OSReport("HuMem> Failed OSAlloc left space\n");
        return;
    }
    HeapTbl[4] = HuMemInit(heapStorage, freeSpaceBytes);
    HeapSizeTbl[4] = freeSpaceBytes;
}

/* Creates the free-block list for one heap. */
void *HuMemInit(void *heapStorage, s32 heapSize)
{
    return HuMemHeapInit(heapStorage, heapSize);
}

/* Before an overlay prolog runs, writes the data and system heap ranges back to memory. */
void HuMemDCFlushAll(void)
{
    HuMemDCFlush(HEAP_DATA);
    HuMemDCFlush(HEAP_SYSTEM);
}

/* Writes the selected heap's full range back to memory. */
void HuMemDCFlush(HEAPID heap)
{
    DCFlushRangeNoSync(HeapTbl[heap], HeapSizeTbl[heap]);
}

/* Allocates an aligned block; heap reports retain the caller address. */
void *HuMemDirectMalloc(HEAPID heap, s32 allocationSize)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    allocationSize = OSRoundUp32B(allocationSize);
    return HuMemMemoryAlloc(HeapTbl[heap], allocationSize, retaddr);
}

/* Like HuMemDirectMalloc, but the block carries a group number for HuMemDirectFreeNum. */
void *HuMemDirectMallocNum(HEAPID heap, s32 allocationSize, u32 allocationNumber)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    allocationSize = OSRoundUp32B(allocationSize);
    return HuMemMemoryAllocNum(HeapTbl[heap], allocationSize, allocationNumber, retaddr);
}

/* Allocates from the end of a heap, preserving space for regular allocations. */
void *HuMemDirectTailMalloc(HEAPID heap, s32 allocationSize)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    allocationSize = OSRoundUp32B(allocationSize);
    return HuMemTailMemoryAlloc(HeapTbl[heap], allocationSize, retaddr);
}

/* Tail allocation with a group number. */
void *HuMemDirectTailMallocNum(HEAPID heap, s32 allocationSize, u32 allocationNumber)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    allocationSize = OSRoundUp32B(allocationSize);
    return HuMemTailMemoryAllocNum(HeapTbl[heap], allocationSize, allocationNumber, retaddr);
}

/* Resizes a block, keeping it in place when it fits; failure leaves the old block intact. */
void *HuMemDirectRealloc(HEAPID heap, void *allocation, s32 allocationSize)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    return HuMemMemoryRealloc(HeapTbl[heap], allocation, allocationSize, retaddr);
}

/* Releases a block. */
void HuMemDirectFree(void *allocation)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    HuMemMemoryFree(allocation, retaddr);
}

/* Releases every block tagged with the group number. */
void HuMemDirectFreeNum(HEAPID heap, u32 allocationNumber)
{
    register u32 retaddr;
    asm {
        mflr retaddr
    }
    HuMemMemoryFreeNum(HeapTbl[heap], allocationNumber, retaddr);
}

/* Returns the total allocated block span in bytes, including headers. */
s32 HuMemUsedMallocSizeGet(HEAPID heap)
{
    return HuMemUsedMemorySizeGet(HeapTbl[heap]);
}

/* Returns the number of allocated blocks in a heap. */
s32 HuMemUsedMallocBlockGet(HEAPID heap)
{
    return HuMemUsedMemoryBlockGet(HeapTbl[heap]);
}

/* Returns the backing capacity in bytes for a heap. */
u32 HuMemHeapSizeGet(HEAPID heap)
{
    return HeapSizeTbl[heap];
}

/* Returns the allocator header at the start of a heap. */
void *HuMemHeapPtrGet(HEAPID heap)
{
    return HeapTbl[heap];
}
