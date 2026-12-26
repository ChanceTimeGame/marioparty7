#ifndef _GAME_AUDIO_H
#define _GAME_AUDIO_H

#include "msm.h"
#include "msm_grp.h"
#include "msm_aux.h"

typedef struct sndGrpTbl_s {
    s16 ovl;
    s16 grpSet;
    s16 loadGrp;
    s32 auxANo;
    s32 auxBNo;
    s8 auxAVol;
    s8 auxBVol;
} SNDGRPTBL;

s32 HuAudStreamPlay(char *name, BOOL flag);
void HuAudStreamVolSet(s16 vol);
void HuAudStreamPauseOn(void);
void HuAudStreamPauseOff(void);
void HuAudStreamFadeOut(s32 streamNo);
void HuAudInit(void);
void HuAudAllStop(void);
void HuAudFadeOut(s32 speed);

int HuAudFXPlay(int seId);
int HuAudFXPlayVol(int seId, s16 vol);
int HuAudFXPlayPan(int seId, s16 pan);
#if defined(M725DLL_IMPL) || defined(M751DLL_IMPL) || defined(M708DLL_IMPL) || defined(M745DLL_IMPL) || defined(M748DLL_IMPL) || defined(M761DLL_IMPL) || defined(M741DLL_IMPL) || defined(M737DLL_IMPL)
int HuAudFXPlayVolPan(int seId, int vol, int pan);
#else
int HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
#endif


void HuAudFXPlayDelay(int seId, u16 delay);
void HuAudFXPlayDelayVol(int seId, u8 vol, u16 delay);
/* m725DLL and m751DLL pass the pan unmasked: their TUs saw a wider pan. */
/* m725DLL passes the pan unmasked: its TU saw a wider pan. */
/* m725DLL, m751DLL and m761DLL pass the pan unmasked: their TUs saw a wider pan. */
#if defined(M725DLL_IMPL) || defined(M751DLL_IMPL) || defined(M756DLL_IMPL) || defined(M708DLL_IMPL) || defined(M745DLL_IMPL) || defined(M748DLL_IMPL) || defined(M779DLL_IMPL) || defined(M761DLL_IMPL) || defined(M782DLL_IMPL) || defined(M735DLL_IMPL) || defined(M753DLL_IMPL) || defined(M752DLL_IMPL) || defined(M737DLL_IMPL) || defined(M709DLL_IMPL) || defined(M784DLL_IMPL) || defined(M783DLL_IMPL) || defined(M741DLL_IMPL) || defined(M749DLL_IMPL) || defined(M711DLL_IMPL) || defined(M777DLL_IMPL) || defined(M727DLL_IMPL) || defined(M726DLL_IMPL) || defined(M722DLL_IMPL) || defined(M702DLL_IMPL) || defined(M701DLL_IMPL) || defined(M739DLL_IMPL)
void HuAudFXPlayDelayPan(int seId, s16 pan, u16 delay);
#else
void HuAudFXPlayDelayPan(int seId, u8 pan, u16 delay);
#endif
#if defined(M725DLL_IMPL) || defined(M751DLL_IMPL) || defined(M708DLL_IMPL) || defined(M745DLL_IMPL) || defined(M748DLL_IMPL) || defined(M761DLL_IMPL) || defined(M741DLL_IMPL) || defined(M737DLL_IMPL)
void HuAudFXPlayDelayVolPan(int seId, int vol, int pan, u16 delay);
#else
void HuAudFXPlayDelayVolPan(int seId, u8 vol, u8 pan, u16 delay);
#endif

void HuAudFXStop(int seNo);
void HuAudFXAllStop(void);
void HuAudFXFadeOut(int seNo, s32 speed);
void HuAudFXPanning(int seNo, s16 pan);
void HuAudFXListnerSet(Vec *pos, Vec *heading, float sndDist, float sndSpeed);
void HuAudFXListnerSetEX(Vec *pos, Vec *heading, float sndDist, float sndSpeed, float startDis, float frontSurDis, float backSurDis);
void HuAudFXListnerUpdate(Vec *pos, Vec *heading);
int HuAudFXEmiterPlay(int seId, Vec *pos);
void HuAudFXEmiterUpDate(int seNo, Vec *pos);
void HuAudFXListnerKill(void);
void HuAudFXPauseAll(BOOL pauseF);
s32 HuAudFXStatusGet(int seNo);
s32 HuAudFXPitchSet(int seNo, s16 pitch);
s32 HuAudFXVolSet(int seNo, s16 vol);

int HuAudSeqPlay(s16 musId);
void HuAudSeqStop(int musNo);
void HuAudSeqFadeOut(int musNo, s32 speed);
void HuAudSeqAllFadeOut(s32 speed);
void HuAudSeqAllStop(void);
void HuAudSeqPauseAll(BOOL pause);
s32 HuAudSeqMidiCtrlGet(int musNo, s8 channel, s8 ctrl);


int HuAudSStreamChanPlay(s16 streamId, s16 chanNo);
int HuAudSStreamPlay(s16 streamId);
int HuAudBGMPlay(s16 streamId);
int HuAudJinglePlay(s16 streamId);
void HuAudSStreamStop(int streamNo);
void HuAudSStreamFadeOut(int streamNo, s32 speed);
void HuAudSStreamAllFadeOut(s32 speed);
void HuAudSStreamPause(s16 streamNo, BOOL pause);
void HuAudSStreamPauseFadeOut(s16 streamNo, BOOL pause, s32 speed);
void HuAudSStreamPauseAll(BOOL pause);
void HuAudSStreamAllStop(void);
s32 HuAudSStreamStatGet(int streamNo);
void HuAudSStreamParamSet(int streamNo, u8 vol, u32 speed);


void HuAudDllSndGrpSet(u16 ovl);
void HuAudSndGrpSetSet(s16 grpSet);
void HuAudSndGrpSet(s16 grp);
void HuAudSndCommonGrpSet(s16 grp, BOOL delGrpF);
/* mgkachidll and mgriverDll keep a dead copy of the result: their TUs saw a non-void prototype. */
#if defined(MGKACHIDLL_IMPL) || defined(MGRIVERDLL_IMPL)
s32 HuAudAUXSet(s32 auxA, s32 auxB);
#else
void HuAudAUXSet(s32 auxA, s32 auxB);
#endif
void HuAudAUXVolSet(s8 volA, s8 volB);

s32 PlayerFXPlay(s16 playerNo, s16 seId);
s32 PlayerFXPlayPos(s16 playerNo, s16 seId, Vec *pos);
void PlayerFXStop(s16 playerNo, s16 seId);

s32 CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan);
/* m767dll matches only with no prototype in scope: its call passes an s32 charNo with no extsh. */
#ifndef M767DLL_IMPL
s32 CharFXPlay(s16 charNo, s16 seId);
#endif
s32 CharFXPlayVol(s16 charNo, s16 seId, s16 vol);
s32 CharFXPlayPan(s16 charNo, s16 seId, s16 pan);
s32 CharFXPlayPos(s16 charNo, s16 seId, Vec *pos);

void CharFXPlayVolPanDelay(s16 charNo, s16 seId, u8 vol, u8 pan, u16 delay);
void CharFXPlayDelay(s16 charNo, s16 seId, u16 delay);
void CharFXPlayVolDelay(s16 charNo, s16 seId, u8 vol, u16 delay);
void CharFXPlayPanDelay(s16 charNo, s16 seId, u8 pan, u16 delay);

void CharFXStop(s16 charNo, s16 seId);

extern SNDGRPTBL sndGrpTable[];

extern float Snd3DBackSurDisOffset;
extern float Snd3DFrontSurDisOffset;
extern float Snd3DStartDisOffset;
extern float Snd3DSpeedOffset;
extern float Snd3DDistOffset;
extern BOOL musicOffF;
extern u8 fadeStat;

#endif
