#include "game/memory.h"
#include "dolphin/os.h"
#include "string.h"

void *MBMalloc(s32 size)
{
    void *ptr;

    ptr = HuMemDirectMallocNum(HEAP_HEAP, size, 0x10000000);
    memset(ptr, 0, size);
    return ptr;
}

void *MBMallocNum(s32 size, u32 num)
{
    void *ptr;

    ptr = HuMemDirectMallocNum(2, size, num);
    memset(ptr, 0, size);
    return ptr;
}

void *MBMallocFlush(s32 size)
{
    void *ptr;

    ptr = HuMemDirectMallocNum(HEAP_HEAP, size, 0x10000000);
    DCFlushRange(ptr, size);
    return ptr;
}

void *MBMallocFlushNum(s32 size, u32 num)
{
    void *ptr;

    ptr = HuMemDirectMallocNum(2, size, num);
    DCFlushRange(ptr, size);
    return ptr;
}
