#ifndef _BOARD_AUDIO_H
#define _BOARD_AUDIO_H

#include "game/audio.h"

#define MB_AUD_FX_OBJ_MAX 16
#define MB_AUD_FX_DELAY_MAX 32
#define MB_AUD_FXNO_DEFER 0x80000000

#define MB_MUS_CHAN_BG 0
#define MB_MUS_CHAN_FG 1
#define MB_MUS_CHAN_MAX 2

void MBAudInit(void);
void MBAudClose(void);

void MBMusBoardPlay(void);
void MBMusPlay(int chan, int id, s8 vol, u16 fadeSpeed);
void MBMusFadeOut(int chan);
void MBMusStop(int chan, BOOL unused);
void MBMusFadeOutSpeed(int chan, u16 speed);
void MBMusStub(void);
void MBMusParamSet(int chan, s8 vol, u16 fadeSpeed);
void MBMusPauseFadeOut(int chan, BOOL pauseF, int speed);
s32 MBMusStatGet(int chan);
int MBMusChanGet(int chan);
BOOL MBMusCheck(int chan);
BOOL MBMusStopCheck(int chan);
BOOL MBMusFadeCheck(int chan);
BOOL MBMusEndCheck(int chan);
int MBMusJinglePlay(s16 id);
void MBMusJingleWait(int streamNo);
s32 MBMusJingleStatGet(int streamNo);
BOOL MBMusBoardFadeOut(int chan, int nextChan, int speed, int fadeSpeed, int musId, BOOL pauseF);
BOOL MBMusBoardFadeCheck(void);
void MBMusPauseSet(BOOL pauseF);

void MBAudStub1(void);
void MBAudStub2(void);
BOOL MBAudFXObjPause(int seNo, BOOL pauseF);
int MBAudFXObjPlay(int seId);
int MBAudFXObjEmitterPlay(int seId, Vec *pos);
int MBAudFXObjCreate(int seId, BOOL multiF, BOOL posF);
void MBAudFXObjVolSet(int seNo, s16 vol);
void MBAudFXObjPanning(int seNo, s16 pan);
void MBAudFXObjKill(int seNo);
void MBAudFXObjClose(void);
int MBAudFXObjEmitterSet(int seId, Vec *pos);
int MBAudFXObjEmitterCreate(int seId, Vec *pos, BOOL multiF);
void MBAudFXObjEmitterUpdate(int seNo, Vec *pos);
void MBAudFXObjRefSet(int seNo, int *fxRef);
void MBAudFXObjRepeatSet(int seNo, BOOL repeatF);

int MBAudFXPlay(s16 seId);
void MBAudFXStop(int seNo);
void MBAudFXStopAll(int speed);
int MBAudFXPosPlay(s16 seId, Vec *pos);
u8 MBAudFXPosPanGet(Vec *pos);
void MBAudFXPosPanVolGet(Vec *pos, int *pan, int *vol);
int MBAudFXEmitterPlay(int seId, Vec *pos);
void MBAudFXVolSet(int seNo, s16 vol);
void MBAudFXPanning(int seNo, s16 pan);
void MBAudFXPosPanning(int seNo, Vec *pos);
void MBAudFXDelaySet(int delay);
int MBAudGuidePlay(s16 seId);

#endif
