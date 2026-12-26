#ifndef _GAME_OBJDLL_H
#define _GAME_OBJDLL_H

/* Overlay (REL) loader. */
#include "dolphin.h"
#include "game/object.h"

#define OMDLLINFO_MAX 20

typedef struct omDllinfo_s {
	/* 0x00 */ char *name;
	/* 0x04 */ OSModuleHeader *module;
	/* 0x08 */ void *bss;
	/* 0x0C */ s32 ret;
} OMDLLINFO;

void omDLLDBGOut(void);
void omDLLInit(OVLTBL *ovlTbl);
s32 omDLLStart(s16 ovl, s16 reloadF);
void omDLLNumEnd(s16 ovl, s16 reloadF);
void omDLLEnd(s16 dll, s16 reloadF);

OMDLLINFO *omDLLLink(OMDLLINFO **dllInfoP, s16 dllno, s16 prologF);
void omDLLUnlink(OMDLLINFO *dllInfo, s16 epilogF);
void omDLLInfoDump(OSModuleInfo *module);
void omDLLHeaderDump(OSModuleHeader *module);

extern OMDLLINFO *omDLLinfoTbl[OMDLLINFO_MAX];

#endif
