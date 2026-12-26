#include "dolphin.h"

typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;
typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s *obj, s32 arg);
} THREADVTBL;
typedef struct ThreadObj_s {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

#define STACK_PATTERN 0xDEADBABE

CTHREAD *fn_1_320B0(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_32138(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_321B4(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack,
                s32 stackWords, s32 prio, u16 attr);
CTHREAD *fn_1_32278(CTHREAD *t, s16 del);
s32 fn_1_32390(CTHREAD *t);
s32 fn_1_32430(u32 *p, s32 mode);
void fn_1_324A4(u32 *stack, s32 words);
/* unknown prototype: OSCancelThread <- m783DLL:OSCancelThread */
/* unknown prototype: OSCreateThread <- m783DLL:OSCreateThread */
/* unknown prototype: OSIsThreadTerminated <- m783DLL:OSIsThreadTerminated */
void OSPanic(const char *file, int line, const char *msg, ...);
void *fn_1_1B990(u32 size);
void fn_1_1BA10(void *ptr);
void fn_1_1BA74(void *ptr);
int printf(const char *fmt, ...);
/* .bss: set in debug builds to fill thread stacks and print stack usage */
u8 lbl_1_bss_C30;


/* fn_1_320B0 <- m781DLL:fn_1_25E8C (100%) */
/* OS thread with a heap-allocated stack. */
CTHREAD *fn_1_320B0(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_1B990(words * 4);

    t->stack = stack;
    fn_1_321B4(t, func, arg, stack, words, prio, attr);
    return t;
}

/* fn_1_32138 <- m781DLL:fn_1_25F14 (100%) */
/* OS thread on a caller-owned stack (never called with a size). Unreferenced, kept by the linker. */
#pragma force_active on
CTHREAD *fn_1_32138(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    t->stack = 0;
    words = stackSize / 4;
    fn_1_321B4(t, func, arg, stack, words, prio, attr);
    return t;
}
#pragma force_active reset

/* fn_1_321B4 <- m783DLL:fn_1_26CC0 (96%) */
/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_321B4(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack,
                s32 stackWords, s32 prio, u16 attr)
{
    u8 ok;

    fn_1_324A4(stack, stackWords);
    fn_1_32430(stack, 0);
    ok = OSCreateThread(&t->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0;
    if (!(ok & 0xFFu)) { /* MATCH HACK */
        OSPanic("thread.cpp", 0x66, "OSCreateThread() failed.");
    }
}

#pragma dont_inline on
/* fn_1_32278 <- m783DLL:fn_1_26D84 (100%) */
/* Thread destructor: cancel, report stack usage when the debug flag is set, free the stack. */
CTHREAD *fn_1_32278(CTHREAD *t, s16 del)
{
    if (t != 0) {
        if (!OSIsThreadTerminated(&t->thread)) {
            OSCancelThread(&t->thread);
        }
        if (lbl_1_bss_C30 != 0) {
            u32 total = t->thread.stackBase - (u8 *)t->thread.stackEnd;
            u32 remain = fn_1_32390(t);

            printf("delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n", t, remain, total, 100.0 * remain / total);
        }
        fn_1_1BA74(t->stack);
        if (del > 0) {
            fn_1_1BA10(t);
        }
    }
    return t;
}

/* fn_1_32390 <- m783DLL:fn_1_26E9C (100%) */
/* Bytes of the stack that were never touched (still hold the fill pattern). Panics if the guard words are gone. */
s32 fn_1_32390(CTHREAD *t)
{
    u32 *end = t->thread.stackEnd;
    u32 *p;
    u32 *top;

    if (fn_1_32430(end, 1)) {
        OSPanic("thread.cpp", 0x85, "stack overflow\n");
    }
    p = end;
    top = (u32 *)t->thread.stackBase;
    while (p < top) {
        if (*p != STACK_PATTERN) {
            break;
        }
        p++;
    }
    return (u8 *)p - (u8 *)end;
}

/* fn_1_32430 <- m783DLL:fn_1_26F3C (100%) */
s32 fn_1_32430(u32 *p, s32 mode)
{
    u32 *end = p + 8;

    switch (mode) {
        case 0:
            while (p != end) {
                *p++ = STACK_PATTERN;
            }
            break;
        case 1:
            while (p != end) {
                if (*p++ != STACK_PATTERN) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* fn_1_324A4 <- m783DLL:fn_1_26FB0 (100%) */
/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_324A4(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_C30 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_PATTERN;
        }
    }
}

/* .rodata: the RCS id that opens timer.cpp (the split puts it at the end of this unit) */
#pragma force_active on
const char lbl_1_rodata_EB0[] = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
#pragma force_active reset
