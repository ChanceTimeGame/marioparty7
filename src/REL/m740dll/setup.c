/* m740 object setup TU: the original links this ahead of main.c (its .rodata pool, 0x0..0x50,
 * is not shared with main.c: 0.0f, 100.0f and 1000.0f appear again in main.c's pool). */
#include "dolphin.h"
#include "math.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgactor.h"
#include "game/object.h"
#include "game/process.h"

extern void *memset(void *dst, int val, u32 n);

extern HUPROCESS *lbl_1_bss_4;
void fn_1_2CC(void);

void *fn_1_A0(s32 prio, u32 size, OMOBJFUNC func)
{
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_4, prio, 0, 0, 0, func);
    if (size != 0) {
        obj->data = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
        memset(obj->data, 0, size);
    } else {
        obj->data = NULL;
    }
    return obj->data;
}

void fn_1_140(OMOBJ *obj, OMOBJFUNC func)
{
    obj->objFunc = func;
}

void ObjectSetup(void)
{
    HU3D_LIGHTID light;

    lbl_1_bss_4 = MgActorObjectSetup();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, -1.0f, -1.0f, -1.0f, 0xFF, 0xFF, 0xFF);
    Hu3DGLightInfinitytSet(light);
    {
        Vec pos = { -100.0f, 8000.0f, 0.0f };
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec target = { 0.0f, 0.0f, 0.0f };

        Hu3DShadowMultiCreate(24.0f, 100.0f, 10000.0f, 3);
        Hu3DShadowMultiColSet(50, 70, 90, 3);
        Hu3DShadowMultiPosSet(&pos, &up, &target, 3);
        Hu3DShadowMultiTPLvlSet(0.6f, 3);
        HuPrcChildCreate(fn_1_2CC, 100, 0x3000, 0, lbl_1_bss_4);
    }
}
