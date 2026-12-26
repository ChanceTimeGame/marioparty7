// Board music and sound-effect playback helpers.

#include "game/audio.h"
#include "game/charman.h"
#include "game/board/audio.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/process.h"

#include <string.h>

extern HUPROCESS *MBMainProc;
extern int MBPlayerNum;
double __fabs(double x);

static inline double fabs(double x)
{
    return __fabs(x);
}

BOOL MBKillCheck(void);
void MBPlayerPosGet(int playerNo, Vec *pos);
void MBCameraPosTargetGet(Vec *pos);
float MBCameraZoomGet(void);

typedef struct MBAudFXObj_s {
    /* 0x00 */ int seId; // Sound-effect resource ID, or MSM_SE_NONE when the slot is free.
    /* 0x04 */ int seNo; // Playback handle; MB_AUD_FXNO_DEFER bit set while waiting to start.
    /* 0x08 */ float vol; // Requested volume (0 to 127).
    /* 0x0C */ float pan; // Requested pan (64 is center).
    /* 0x10 */ BOOL emitterF; // Playback uses a world-position emitter.
    /* 0x14 */ BOOL posF; // Pan and volume follow a world position (non-emitter).
    /* 0x18 */ BOOL pauseF; // The tracked sound is paused.
    /* 0x1C */ BOOL repeatF; // Restart the sound when it finishes.
    /* 0x20 */ BOOL deferF; // Playback has not started yet (held for star-reset audio).
    /* 0x24 */ Vec pos; // Position in world coordinates.
    /* 0x30 */ int *fxRef; // Optional caller-owned slot receiving the handle when playback starts.
} MBAUDFXOBJ;

typedef struct MBAudFXData_s {
    /* 0x00 */ int seId; // Sound-effect resource ID queued for delayed playback.
    /* 0x04 */ int delay; // Remaining process frames before playback.
    /* 0x08 */ int type; // MB_AUD_FX_TYPE_* playback mode.
    /* 0x0C */ s8 pan; // Stereo pan for MB_AUD_FX_TYPE_PAN playback.
    /* 0x10 */ Vec pos; // World position for MB_AUD_FX_TYPE_EMITTER playback.
} MBAUDFXDATA;

typedef struct MBMusData_s {
    /* 0x00 */ int streamNo; // Audio stream handle, or MSM_STREAMNO_NONE when unused.
    /* 0x04 */ s16 id; // Music resource ID associated with streamNo.
    /* 0x06 */ s16 vol; // Current requested stream volume.
    /* 0x08 */ s16 closeTime; // Frames to retain a stream after the engine reports completion.
    /* 0x0A */ s16 stopTime; // Frames remaining before a requested stop is finalized.
    /* 0x0C */ s16 fadeTime; // Frames remaining in a pause/fade operation.
    /* 0x0E */ s16 pauseF; // TRUE while this channel is marked as paused.
    /* 0x10 */ s16 stopF; // TRUE while a stop countdown is active.
    /* 0x14 */ HUPROCESS *proc; // Process that monitors this channel's stream.
} MBMUSDATA;

typedef struct BoardMusData_s {
    /* 0x00 */ u32 boardNo; // Board index; 0xFFFFFFFF terminates the table.
    /* 0x04 */ s32 musId; // Stream resource for the board.
} BOARDMUSDATA;

typedef struct MusBoardFadeData_s {
    /* 0x00 */ int chan; // Channel whose current stream is fading or pausing.
    /* 0x04 */ int nextChan; // Channel used for the replacement stream.
    /* 0x08 */ int speed; // Fade or pause-fade speed passed to the audio engine.
    /* 0x0C */ int fadeSpeed; // Fade-in speed for the replacement stream.
    /* 0x10 */ int musId; // Replacement music ID; MSM_STREAM_NONE selects board music.
    /* 0x14 */ BOOL pauseF; // TRUE requests pause-fade behavior for the outgoing stream.
} MUSBOARDFADEDATA;

enum {
    MB_AUD_FX_TYPE_NORMAL,
    MB_AUD_FX_TYPE_PAN,
    MB_AUD_FX_TYPE_EMITTER
};

static BOARDMUSDATA BoardMusData[] = {
    { 0, 11 },
    { 1, 12 },
    { 2, 13 },
    { 3, 14 },
    { 4, 15 },
    { 5, 16 },
    { 9, 31 },
    { -1, 0 }
};

static MBAUDFXOBJ AudFXObjData[MB_AUD_FX_OBJ_MAX];
static MBAUDFXDATA AudFXData[MB_AUD_FX_DELAY_MAX];
static MBMUSDATA MusData[MB_MUS_CHAN_MAX];

static int dummyId = -1;

static int MusChanId[MB_MUS_CHAN_MAX];
static int AudFXDelay;
static int AudFXStartDelay;
static int AudFXObjOnTimer;
static BOOL AudFXObjOnF;
static HUPROCESS *AudFXProc;
static HUPROCESS *MusBoardFadeProc;

static void MusPlay(void);
static void MusPlayDestroy(void);
static void MusBoardFade(void);
static void AudFXMain(void);
static void AudFXMainDestroy(void);

// Stores a delayed emitter position when a queued sound has one.
static inline void AudFXPosSet(MBAUDFXDATA *audFx, Vec *pos)
{
    if (pos != NULL) {
        audFx->pos = *pos;
    }
}

static inline int BoardNoGet(void)
{
    return GwSystem.boardNo;
}

// Initializes board music and sound-effect tracking when board mode starts.
void MBAudInit(void)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    MBAUDFXDATA *delayFx = &AudFXData[0];
    int i;

    for (i = 0; i < MB_MUS_CHAN_MAX; i++) {
        MusData[i].streamNo = MSM_STREAMNO_NONE;
        MusData[i].id = MSM_STREAM_NONE;
        MusData[i].vol = 0;
        MusData[i].closeTime = 0;
        MusData[i].stopTime = 0;
        MusData[i].stopF = FALSE;
        MusData[i].fadeTime = 0;
        MusData[i].pauseF = FALSE;
        MusData[i].proc = NULL;
    }
    MusBoardFadeProc = NULL;
    dummyId = -1;

    memset(&AudFXObjData[0], 0, sizeof(AudFXObjData));
    for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
        audFx->seId = MSM_SE_NONE;
        audFx->seNo = MSM_SENO_NONE;
    }

    AudFXProc = HuPrcChildCreate(AudFXMain, 0x2001, 0x6000, 0, MBMainProc);
    HuPrcDestructorSet2(AudFXProc, AudFXMainDestroy);
    if (_CheckFlag(65570)) {
        AudFXObjOnF = TRUE;
        AudFXObjOnTimer = 1;
    } else {
        AudFXObjOnF = FALSE;
        AudFXObjOnTimer = 0;
    }

    AudFXStartDelay = 10;
    AudFXDelay = 0;
    memset(&AudFXData[0], 0, sizeof(AudFXData));
    for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, delayFx++) {
        delayFx->seId = MSM_SE_NONE;
    }
}

// Selects the current board's day/night stream and starts it on the background channel.
void MBMusBoardPlay(void)
{
    int i;
    int musId = BoardMusData[0].musId;

    for (i = 0; BoardMusData[i].boardNo != 0xFFFFFFFF; i++) {
        if (BoardMusData[i].boardNo == BoardNoGet()) {
            musId = BoardMusData[i].musId;
            break;
        }
    }
    MBMusPlay(MB_MUS_CHAN_BG, musId, MSM_VOL_MAX, 0);
}

// Starts a stream on a board music channel; called by board events and fade transitions.
// The parameter block is filled, but the start call takes only ID and channel, so volume/fade are
// not applied here.
void MBMusPlay(int chan, int musicId, s8 volume, u16 fadeSpeed)
{
    MBMUSDATA *musP = &MusData[chan];
    int streamHandle;
    int chanOther;
    MSM_STREAMPARAM streamParam;

    if (musicOffF || omSysExitReq) {
        return;
    }

    streamParam.flag = MSM_STREAMPARAM_CHAN | MSM_STREAMPARAM_VOL;
    // This opposite-channel value is computed but not used by the remaining code.
    chanOther = chan ^ 1;
    if (MusData[chan].streamNo != MSM_STREAMNO_NONE && musicId == MusData[chan].id) {
        if (MBMusStatGet(chan) == MSM_STREAM_PLAY || MBMusStatGet(chan) == MSM_STREAM_PAUSEOUT) {
            return;
        }
    }
    if (MusData[chan].streamNo != MSM_STREAMNO_NONE && musicId == MusData[chan].id &&
        MBMusStopCheck(chan)) {
        MBMusPauseFadeOut(chan, FALSE, 0);
        return;
    }
    if (MBMusCheck(chan)) {
        if (MBMusEndCheck(chan) == FALSE) {
            MBMusFadeOut(chan);
        }
        while (MBMusCheck(chan)) {
            HuPrcVSleep();
        }
    }
    MBMusStop(chan, FALSE);

    if (fadeSpeed) {
        streamParam.flag |= MSM_STREAMPARAM_FADESPEED;
        streamParam.fadeSpeed = fadeSpeed;
    }
    streamParam.chan = chan * 2;
    streamParam.vol = volume;
    streamHandle = HuAudSStreamChanPlay(musicId, chan * 2);
    if (streamHandle >= 0) {
        int *chanP;

        musP->streamNo = streamHandle;
        musP->id = musicId;
        musP->vol = volume;
        musP->closeTime = 3;
        musP->stopTime = 60;
        musP->stopF = FALSE;
        musP->proc = HuPrcChildCreate(MusPlay, 0x2001, 0x6000, 0, MBMainProc);
        HuPrcSetStat(musP->proc, 0x4 | 0x8);
        musP->proc->property = chanP = &MusChanId[chan];
        *chanP = chan;
        HuPrcDestructorSet2(musP->proc, MusPlayDestroy);
    }
}

// Fades the selected channel using the default one-second fade.
void MBMusFadeOut(int chan)
{
    MBMUSDATA *musP = &MusData[chan];

    MBMusFadeOutSpeed(chan, 1000);
}

// Stops the selected channel immediately and clears its tracked stream state.
void MBMusStop(int chan, BOOL unused)
{
    MBMUSDATA *musP = &MusData[chan];

    if (musP->proc) {
        HuPrcKill(musP->proc);
        musP->proc = NULL;
    }
    HuAudSStreamStop(musP->streamNo);
    musP->streamNo = MSM_STREAMNO_NONE;
    musP->id = MSM_STREAM_NONE;
    musP->closeTime = 0;
    musP->stopTime = 0;
    musP->stopF = FALSE;
    musP->fadeTime = 0;
    musP->pauseF = FALSE;
}

// Fades a live stream and records a timeout for the channel monitor process.
void MBMusFadeOutSpeed(int chan, u16 speed)
{
    MBMUSDATA *musP = &MusData[chan];

    if (musP->streamNo == MSM_STREAMNO_NONE) {
        return;
    }
    if (MBMusEndCheck(chan)) {
        return;
    }
    HuAudSStreamFadeOut(musP->streamNo, speed);
    musP->stopTime = (s16)((speed * 60) / 1000) + 5;
    musP->stopF = TRUE;
}

void MBMusStub(void)
{
}

// Updates a live stream's volume (negative values select MSM_VOL_MAX) and optional fade speed.
void MBMusParamSet(int chan, s8 vol, u16 fadeSpeed)
{
    MBMUSDATA *musP = &MusData[chan];
    MSM_STREAMPARAM streamParam;

    if (musP->streamNo == MSM_STREAMNO_NONE) {
        return;
    }
    streamParam.flag = MSM_STREAMPARAM_CHAN | MSM_STREAMPARAM_VOL;
    if (fadeSpeed) {
        streamParam.flag |= MSM_STREAMPARAM_FADESPEED;
        streamParam.fadeSpeed = fadeSpeed;
    }
    if (vol < 0) {
        vol = MSM_VOL_MAX;
    }
    streamParam.vol = vol;
    musP->vol = vol;
    // The parameter block is not passed; the helper receives volume and fade speed directly.
    HuAudSStreamParamSet(musP->streamNo, vol, fadeSpeed);
}

// Starts or reverses the channel's pause fade when its current state allows it; nonpositive speeds
// use a 1000 ms engine fade and a 62-frame tracked countdown.
void MBMusPauseFadeOut(int chan, BOOL pauseF, int speed)
{
    MBMUSDATA *musP = &MusData[chan];

    if (musP->streamNo == MSM_STREAMNO_NONE) {
        return;
    }
    if (pauseF) {
        if (MBMusStopCheck(chan)) {
            return;
        }
    } else if (MBMusStopCheck(chan) == FALSE) {
        return;
    }

    MusData[chan].pauseF = pauseF;
    if (speed > 0) {
        HuAudSStreamPauseFadeOut(musP->streamNo, pauseF, speed);
        MusData[chan].fadeTime = 2.0f + ((speed * 60) / 1000.0f);
    } else {
        HuAudSStreamPauseFadeOut(musP->streamNo, pauseF, 1000);
        MusData[chan].fadeTime = 62;
    }
}

// Reports the tracked channel state, prioritizing stopped and paused flags.
s32 MBMusStatGet(int chan)
{
    MBMUSDATA *musP = &MusData[chan];

    if (musP->streamNo == MSM_STREAMNO_NONE) {
        return MSM_STREAM_DONE;
    }
    if (musP->stopF) {
        return MSM_STREAM_STOP;
    }
    if (musP->pauseF) {
        return MSM_STREAM_PAUSEIN;
    }
    return MSM_STREAM_PLAY;
}

// Returns the music ID playing on the channel, or -1 when none.
int MBMusChanGet(int chan)
{
    MBMUSDATA *musP = &MusData[chan];

    if (musP->streamNo == MSM_STREAMNO_NONE) {
        return -1;
    }
    return musP->id;
}

// Fades all tracked music channels and closes tracked board sound effects.
void MBAudClose(void)
{
    int i;

    for (i = 0; i < MB_MUS_CHAN_MAX; i++) {
        MBMUSDATA *musP = &MusData[i];

        MBMusFadeOutSpeed(i, 1000);
    }
    MBAudFXObjClose();
}

// Returns whether a stream handle is assigned to this channel.
BOOL MBMusCheck(int chan)
{
    if (MusData[chan].streamNo != MSM_STREAMNO_NONE) {
        return TRUE;
    }
    return FALSE;
}

// Returns whether the tracked channel is in the pause-in state.
BOOL MBMusStopCheck(int chan)
{
    if (MBMusCheck(chan) == FALSE) {
        return FALSE;
    }
    if (MBMusStatGet(chan) == MSM_STREAM_PAUSEIN) {
        return TRUE;
    }
    return FALSE;
}

// Returns whether a pause/fade countdown remains for this channel.
BOOL MBMusFadeCheck(int chan)
{
    if (MBMusCheck(chan) == FALSE) {
        return FALSE;
    }
    if (MusData[chan].fadeTime > 0) {
        return TRUE;
    }
    return FALSE;
}

// Returns whether this channel has no stream or is stopped/done.
BOOL MBMusEndCheck(int chan)
{
    if (MBMusCheck(chan) == FALSE) {
        return TRUE;
    }
    if (MBMusStatGet(chan) == MSM_STREAM_STOP || MBMusStatGet(chan) == MSM_STREAM_DONE) {
        return TRUE;
    }
    return FALSE;
}

// Starts a foreground jingle stream and returns its audio handle.
int MBMusJinglePlay(s16 id)
{
    int streamNo = HuAudSStreamChanPlay(id, MB_MUS_CHAN_FG * 2);

    return streamNo;
}

// Waits up to 600 process frames for a jingle, then fades it out if still active.
void MBMusJingleWait(int streamNo)
{
    int time;

    if (streamNo < 0) {
        return;
    }
    for (time = 0; time < 600; time++) {
        if (MBMusJingleStatGet(streamNo) == MSM_STREAM_DONE) {
            break;
        }
        HuPrcVSleep();
    }
    if (time >= 600) {
        HuAudSStreamFadeOut(streamNo, 10);
        HuPrcSleep(11);
    }
}

// Returns the audio engine state for a jingle handle; negative handles are done.
s32 MBMusJingleStatGet(int streamNo)
{
    if (streamNo < 0) {
        return MSM_STREAM_DONE;
    }
    return HuAudSStreamStatGet(streamNo);
}

// Monitors a music channel and clears it on board exit, stop-timeout expiry, or stream completion;
// completed streams are retained for up to three frames, while DVD errors clear immediately.
// MBMusPlay starts this child process per channel.
static void MusPlay(void)
{
    MBMUSDATA *musP;

    do {
        HUPROCESS *proc;
        int *chanP;

        HuPrcVSleep();
        proc = HuPrcCurrentGet();
        chanP = proc->property;
        musP = &MusData[*chanP];
        if (musP->fadeTime > 0) {
            musP->fadeTime--;
        }
        if (MBKillCheck()) {
            if (MBMusEndCheck(*chanP) == FALSE) {
                MBMusStop(*chanP, FALSE);
            }
            musP->streamNo = MSM_STREAMNO_NONE;
            musP->id = MSM_STREAM_NONE;
            musP->closeTime = 0;
            musP->stopTime = 0;
            musP->stopF = FALSE;
            musP->fadeTime = 0;
            musP->pauseF = FALSE;
            musP->proc = NULL;
            break;
        }
        if (musP->stopF) {
            if (--musP->stopTime < 0) {
                MBMusStop(*chanP, FALSE);
                musP->streamNo = MSM_STREAMNO_NONE;
                musP->id = MSM_STREAM_NONE;
                musP->closeTime = 0;
                musP->stopTime = 0;
                musP->stopF = FALSE;
                musP->fadeTime = 0;
                musP->pauseF = FALSE;
                musP->proc = NULL;
                break;
            }
        }
        if (musP->streamNo != MSM_STREAMNO_NONE) {
            switch (HuAudSStreamStatGet(musP->streamNo)) {
                case MSM_STREAM_DVDERROR:
                    MBMusStop(*chanP, FALSE);
                    musP->closeTime = 0;
                case MSM_STREAM_DONE:
                    if (--musP->closeTime <= 0) {
                        musP->streamNo = MSM_STREAMNO_NONE;
                        musP->id = MSM_STREAM_NONE;
                        musP->closeTime = 0;
                        musP->stopTime = 0;
                        musP->stopF = FALSE;
                        musP->fadeTime = 0;
                        musP->pauseF = FALSE;
                        musP->proc = NULL;
                    }
                    break;
            }
        }
        if (musP == NULL) {
            break;
        }
    } while (musP->streamNo != MSM_STREAMNO_NONE);

    if (musP) {
        musP->proc = NULL;
    }
    HuPrcEnd();
}

// Clears the music monitor process property when its destructor runs.
static void MusPlayDestroy(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();

    if (proc->property) {
        proc->property = NULL;
    }
}

static inline void *MusBoardFadeWorkAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_HEAP, sizeof(MUSBOARDFADEDATA), 0x10000000);
}

// Starts a board music transition requested by board events; only one fade process can run at a
// time.
BOOL MBMusBoardFadeOut(int chan, int nextChan, int speed, int fadeSpeed, int musId, BOOL pauseF)
{
    MUSBOARDFADEDATA *work;

    if (MusBoardFadeProc) {
        return FALSE;
    }
    MusBoardFadeProc = HuPrcChildCreate(MusBoardFade, 0x2001, 0x6000, 0, MBMainProc);
    work = MusBoardFadeWorkAlloc();
    MusBoardFadeProc->property = work;
    memset(work, 0, sizeof(MUSBOARDFADEDATA));
    work->chan = chan;
    work->nextChan = nextChan;
    work->speed = speed;
    work->fadeSpeed = fadeSpeed;
    work->musId = musId;
    work->pauseF = pauseF;

    if (work->pauseF) {
        MBMusPauseFadeOut(chan, TRUE, work->speed);
    } else {
        MBMusFadeOutSpeed(chan, (u16)work->speed);
    }
    return TRUE;
}

// Lets board events check whether the asynchronous board music transition is still active.
BOOL MBMusBoardFadeCheck(void)
{
    if (MusBoardFadeProc == NULL) {
        return FALSE;
    }
    return TRUE;
}

// Waits for the outgoing stream fade, starts replacement or board music, then frees transition
// state.
static void MusBoardFade(void)
{
    MUSBOARDFADEDATA *work = HuPrcCurrentGet()->property;
    int waitTime;
    int time;

    waitTime = ((work->speed * 60) / 1000) + 10;
    for (time = 0; time < waitTime; time++) {
        HuPrcVSleep();
    }
    HuPrcSleep(5);

    if (work->musId == MSM_STREAM_NONE) {
        int i;
        int musId = BoardMusData[0].musId;

        for (i = 0; BoardMusData[i].boardNo != 0xFFFFFFFF; i++) {
            if (BoardMusData[i].boardNo == BoardNoGet()) {
                musId = BoardMusData[i].musId;
                break;
            }
        }
        MBMusPlay(MB_MUS_CHAN_BG, musId, MSM_VOL_MAX, 0);
    } else {
        MBMusPlay(work->nextChan, work->musId, MSM_VOL_MAX, (u16)work->fadeSpeed);
    }
    HuMemDirectFree(work);
    MusBoardFadeProc = NULL;
    HuPrcEnd();
}

// Pauses or resumes tracked board streams and engine stream 2 directly; these calls do not update
// the per-channel pause flags.
void MBMusPauseSet(BOOL pauseF)
{
    s32 pauseStatus;
    s32 unpauseStatus;

    if (pauseF) {
        if (MusData[MB_MUS_CHAN_BG].streamNo != MSM_STREAMNO_NONE) {
            HuAudSStreamPauseFadeOut(MusData[MB_MUS_CHAN_BG].streamNo, TRUE, 5);
        }
        if (MusData[MB_MUS_CHAN_FG].streamNo != MSM_STREAMNO_NONE) {
            HuAudSStreamPauseFadeOut(MusData[MB_MUS_CHAN_FG].streamNo, TRUE, 5);
        }
        pauseStatus = HuAudSStreamStatGet(2);
        if (pauseStatus == MSM_STREAM_PLAY) {
            HuAudSStreamPauseFadeOut(2, TRUE, 5);
        }
    } else {
        if (MusData[MB_MUS_CHAN_BG].streamNo != MSM_STREAMNO_NONE &&
            MusData[MB_MUS_CHAN_BG].pauseF == FALSE) {
            HuAudSStreamPauseFadeOut(MusData[MB_MUS_CHAN_BG].streamNo, FALSE, 5);
        }
        // The foreground resume is gated by the background channel's pause flag as well.
        if (MusData[MB_MUS_CHAN_FG].streamNo != MSM_STREAMNO_NONE &&
            MusData[MB_MUS_CHAN_BG].pauseF == FALSE) {
            HuAudSStreamPauseFadeOut(MusData[MB_MUS_CHAN_FG].streamNo, FALSE, 5);
        }
        unpauseStatus = HuAudSStreamStatGet(2);
        if (unpauseStatus == MSM_STREAM_PAUSEIN) {
            HuAudSStreamPauseFadeOut(2, FALSE, 5);
        }
    }
}

void MBAudStub1(void)
{
}

void MBAudStub2(void)
{
}

// Scans the tracked effect table; leaves i == MB_AUD_FX_OBJ_MAX when nothing matches.
#define AUD_FX_FIND(audFx, i, cond) \
    for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) { \
        if (cond) { \
            break; \
        } \
    }

// Pauses or resumes a tracked sound effect; repeated requests in the current state are ignored.
BOOL MBAudFXObjPause(int seNo, BOOL pauseF)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo)
    if (i >= MB_AUD_FX_OBJ_MAX) {
        return FALSE;
    }
    if (audFx->pauseF) {
        if (pauseF) {
            return FALSE;
        }
    } else if (pauseF == FALSE) {
        return FALSE;
    }
    audFx->pauseF = pauseF;
    if ((audFx->seNo & MB_AUD_FXNO_DEFER) == 0) {
        msmSePause(audFx->seNo, pauseF, 1000);
    }
    return TRUE;
}

int MBAudFXObjPlay(int seId)
{
    return MBAudFXObjCreate(seId, TRUE, FALSE);
}

int MBAudFXObjEmitterPlay(int seId, Vec *pos)
{
    int seNo = MBAudFXObjCreate(seId, TRUE, TRUE);

    MBAudFXObjEmitterUpdate(seNo, pos);
    return seNo;
}

// Tracks a board sound effect for later volume, pause, position, or cleanup requests. While
// star-reset audio is holding effects the start is deferred and a placeholder handle returned.
int MBAudFXObjCreate(int seId, BOOL multiF, BOOL posF)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    if (multiF == FALSE) {
        for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
            if (audFx->seId == seId) {
                return MSM_SENO_NONE;
            }
        }
    }
    AUD_FX_FIND(audFx, i, audFx->seId == MSM_SE_NONE)
    if (i >= MB_AUD_FX_OBJ_MAX) {
        return MSM_SENO_NONE;
    }
    if (AudFXObjOnF) {
        int seNo = i | MB_AUD_FXNO_DEFER;

        audFx->seNo = seNo;
        audFx->seId = seId;
        audFx->vol = 0.0f;
        audFx->pan = 64.0f;
        audFx->pauseF = FALSE;
        audFx->repeatF = FALSE;
        audFx->emitterF = FALSE;
        audFx->posF = posF;
        audFx->deferF = TRUE;
        audFx->fxRef = NULL;
        return seNo;
    }

    if (audFx->posF == FALSE) {
        audFx->seNo = HuAudFXPlay(seId);
    } else {
        audFx->seNo = HuAudFXPlayVol(seId, 1);
    }
    if (audFx->seNo < 0) {
        audFx->seNo = audFx->seId = MSM_SE_NONE;
        return MSM_SENO_NONE;
    }
    audFx->seId = seId;
    audFx->vol = 0.0f;
    audFx->pan = 64.0f;
    audFx->pauseF = FALSE;
    audFx->repeatF = FALSE;
    audFx->emitterF = FALSE;
    audFx->posF = posF;
    audFx->deferF = FALSE;
    audFx->fxRef = NULL;
    return audFx->seNo;
}

// Changes the requested volume of a tracked board sound effect.
void MBAudFXObjVolSet(int seNo, s16 vol)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo)
    if (i < MB_AUD_FX_OBJ_MAX) {
        audFx->vol = vol;
        if ((audFx->seNo & MB_AUD_FXNO_DEFER) == 0 && audFx->pauseF == FALSE) {
            HuAudFXVolSet(audFx->seNo, audFx->vol);
        }
    }
}

// Changes the requested pan of a tracked board sound effect.
void MBAudFXObjPanning(int seNo, s16 pan)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo)
    if (i < MB_AUD_FX_OBJ_MAX) {
        audFx->pan = pan;
        if ((audFx->seNo & MB_AUD_FXNO_DEFER) == 0 && audFx->pauseF == FALSE) {
            HuAudFXPanning(audFx->seNo, audFx->pan);
        }
    }
}

// Releases a tracked sound-effect slot.
void MBAudFXObjKill(int seNo)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo)
    if (i < MB_AUD_FX_OBJ_MAX) {
        audFx->seId = MSM_SE_NONE;
        audFx->seNo = MSM_SENO_NONE;
        audFx->repeatF = FALSE;
        if ((audFx->seNo & MB_AUD_FXNO_DEFER) == 0) {
            HuAudFXFadeOut(seNo, 1000);
        }
    }
}

// Kills every tracked board sound effect during audio shutdown.
void MBAudFXObjClose(void)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
        if (audFx->seNo != MSM_SENO_NONE) {
            MBAudFXObjKill(audFx->seNo);
        }
    }
}

int MBAudFXObjEmitterSet(int seId, Vec *pos)
{
    return MBAudFXObjEmitterCreate(seId, pos, TRUE);
}

// Tracks a sound effect attached to a world position for later position updates or cleanup.
int MBAudFXObjEmitterCreate(int seId, Vec *pos, BOOL multiF)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    if (multiF == FALSE) {
        for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
            if (audFx->seId == seId) {
                return MSM_SENO_NONE;
            }
        }
    }
    AUD_FX_FIND(audFx, i, audFx->seId == MSM_SE_NONE)
    if (i >= MB_AUD_FX_OBJ_MAX) {
        return MSM_SENO_NONE;
    }
    if (AudFXObjOnF) {
        int seNo = i | MB_AUD_FXNO_DEFER;

        audFx->seNo = seNo;
        audFx->seId = seId;
        audFx->vol = 0.0f;
        audFx->pan = 64.0f;
        audFx->pauseF = FALSE;
        audFx->repeatF = FALSE;
        audFx->emitterF = TRUE;
        audFx->posF = FALSE;
        audFx->pos = *pos;
        audFx->deferF = TRUE;
        audFx->fxRef = NULL;
        return seNo;
    }

    audFx->seNo = HuAudFXEmiterPlay(seId, pos);
    if (audFx->seNo < 0) {
        audFx->seNo = MSM_SENO_NONE;
        return MSM_SENO_NONE;
    }
    audFx->seId = seId;
    audFx->vol = 0.0f;
    audFx->pan = 64.0f;
    audFx->pauseF = FALSE;
    audFx->repeatF = FALSE;
    audFx->emitterF = TRUE;
    audFx->posF = FALSE;
    audFx->pos = *pos;
    audFx->deferF = FALSE;
    audFx->fxRef = NULL;
    return audFx->seNo;
}

// Stores a new position and updates live playback; position-driven sounds ease their pan and
// volume toward the values for that position.
void MBAudFXObjEmitterUpdate(int seNo, Vec *pos)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo)
    if (i >= MB_AUD_FX_OBJ_MAX) {
        return;
    }
    if (pos != NULL) {
        audFx->pos = *pos;
    }
    if (audFx->emitterF) {
        if (AudFXObjOnF == FALSE && audFx->pauseF == FALSE && (audFx->seNo & MB_AUD_FXNO_DEFER) == 0) {
            HuAudFXEmiterUpDate(audFx->seNo, &audFx->pos);
        }
    } else if (audFx->posF) {
        int pan;
        int vol;

        MBAudFXPosPanVolGet(&audFx->pos, &pan, &vol);
        audFx->vol = audFx->vol + 0.08f * (vol - audFx->vol);
        audFx->pan = audFx->pan + 0.08f * (pan - audFx->pan);
    }
}

// Registers a caller-owned handle slot to fill when a deferred sound effect begins playback.
void MBAudFXObjRefSet(int seNo, int *fxRef)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo && audFx->deferF)
    if (i < MB_AUD_FX_OBJ_MAX) {
        audFx->fxRef = fxRef;
    }
}

// Sets whether a tracked sound restarts after it finishes.
void MBAudFXObjRepeatSet(int seNo, BOOL repeatF)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    int i;

    AUD_FX_FIND(audFx, i, audFx->seNo == seNo)
    if (i < MB_AUD_FX_OBJ_MAX) {
        audFx->repeatF = repeatF;
    }
}

// Board child process: starts queued sounds, retires finished handles, holds or releases tracked
// sounds around star-reset audio, and updates each player's voice pan every frame.
static void AudFXMain(void)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    MBAUDFXDATA *delayFx = &AudFXData[0];
    int i;

    do {
        delayFx = &AudFXData[0];
        for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, delayFx++) {
            if (delayFx->seId >= 0 && --delayFx->delay <= 0) {
                switch (delayFx->type) {
                    case MB_AUD_FX_TYPE_NORMAL:
                        HuAudFXPlay(delayFx->seId);
                        break;
                    case MB_AUD_FX_TYPE_PAN:
                        HuAudFXPlayPan(delayFx->seId, delayFx->pan);
                        break;
                    case MB_AUD_FX_TYPE_EMITTER:
                        HuAudFXEmiterPlay(delayFx->seId, &delayFx->pos);
                        break;
                }
                delayFx->seId = MSM_SE_NONE;
                delayFx->delay = -1;
                delayFx->type = MB_AUD_FX_TYPE_NORMAL;
            }
        }

        for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
            if (audFx->seId != MSM_SE_NONE && audFx->seNo != MSM_SENO_NONE && audFx->deferF == FALSE
                && audFx->pauseF == FALSE && HuAudFXStatusGet(audFx->seNo) == MSM_SE_DONE) {
                if (audFx->repeatF == FALSE || audFx->seId < 0) {
                    audFx->seId = MSM_SE_NONE;
                    audFx->seNo = MSM_SENO_NONE;
                    audFx->repeatF = FALSE;
                } else {
                    audFx->seNo = i | MB_AUD_FXNO_DEFER;
                    audFx->deferF = TRUE;
                }
            }
        }

        if (_CheckFlag(65570) == FALSE && AudFXStartDelay > 0) {
            AudFXStartDelay--;
        }

        for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
            if (audFx->seNo != MSM_SENO_NONE && audFx->posF) {
                MBAudFXObjEmitterUpdate(audFx->seNo, NULL);
                if (AudFXObjOnF == FALSE && audFx->pauseF == FALSE
                    && (audFx->seNo & MB_AUD_FXNO_DEFER) == 0) {
                    MBAudFXObjVolSet(audFx->seNo, audFx->vol);
                    MBAudFXObjPanning(audFx->seNo, audFx->pan);
                    if (audFx->vol <= 0.0f) {
                        HuAudFXFadeOut(audFx->seNo, 10);
                        audFx->seNo = i | MB_AUD_FXNO_DEFER;
                        audFx->deferF = TRUE;
                    }
                } else if (_CheckFlag(65570) == FALSE && AudFXObjOnF == FALSE && audFx->deferF
                    && (audFx->seNo & MB_AUD_FXNO_DEFER) != 0 && audFx->vol > 10.0f
                    && audFx->pauseF == FALSE && AudFXStartDelay <= 0) {
                    audFx->seNo = HuAudFXPlayVol(audFx->seId, 1);
                    if (audFx->seNo > 0) {
                        MBAudFXObjVolSet(audFx->seNo, audFx->vol);
                        MBAudFXObjPanning(audFx->seNo, audFx->pan);
                        audFx->deferF = FALSE;
                    } else {
                        audFx->seNo = i | MB_AUD_FXNO_DEFER;
                        audFx->deferF = TRUE;
                    }
                }
            }
        }

        if (_CheckFlag(65570) == FALSE) {
            if (AudFXObjOnF) {
                if (--AudFXObjOnTimer <= 0) {
                    for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
                        if (audFx->deferF && (audFx->seNo & MB_AUD_FXNO_DEFER) != 0) {
                            if (audFx->emitterF) {
                                audFx->seNo = HuAudFXEmiterPlay(audFx->seId, &audFx->pos);
                                if (audFx->seNo < 0) {
                                    audFx->seNo = MSM_SENO_NONE;
                                    audFx->seId = MSM_SE_NONE;
                                }
                                if (audFx->fxRef != NULL) {
                                    *audFx->fxRef = audFx->seNo;
                                }
                                audFx->deferF = FALSE;
                            } else if (audFx->posF == FALSE) {
                                audFx->seNo = HuAudFXPlay(audFx->seId);
                                if (audFx->seNo < 0) {
                                    audFx->seNo = MSM_SENO_NONE;
                                    audFx->seId = MSM_SE_NONE;
                                }
                                if (audFx->fxRef != NULL) {
                                    *audFx->fxRef = audFx->seNo;
                                }
                                audFx->deferF = FALSE;
                            }
                        }
                        if (audFx->seId != MSM_SE_NONE && audFx->seNo != MSM_SENO_NONE) {
                            MBAudFXObjPause(audFx->seNo, FALSE);
                        }
                    }
                }
            }
            if (AudFXObjOnTimer <= 0) {
                AudFXObjOnF = FALSE;
            }
        } else {
            if (AudFXObjOnF == FALSE) {
                for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
                    if (audFx->seId != MSM_SE_NONE && audFx->seNo != MSM_SENO_NONE
                        && audFx->deferF == FALSE) {
                        MBAudFXObjPause(audFx->seNo, TRUE);
                    }
                }
            }
            AudFXObjOnF = TRUE;
            AudFXObjOnTimer = 1;
        }

        for (i = 0; i < MBPlayerNum; i++) {
            Vec pos;
            int pan;

            MBPlayerPosGet(i, &pos);
            pan = MBAudFXPosPanGet(&pos);
            CharModelVoicePanSet(GwPlayer[i].charNo, pan);
        }
        HuPrcVSleep();
    } while (MBKillCheck() == FALSE);

    HuPrcEnd();
}

// Kills tracked board sound effects and clears the audio worker process pointer.
static void AudFXMainDestroy(void)
{
    MBAudFXObjClose();
    AudFXProc = NULL;
}

// Plays a board sound effect now or queues it for the configured delay; a full delayed queue drops
// the request, and the delay setting is consumed either way. Returns the immediate handle (or
// MSM_SENO_NONE).
int MBAudFXPlay(s16 seId)
{
    int seNo = MSM_SENO_NONE;

    if (AudFXDelay > 0) {
        int delay = AudFXDelay;
        MBAUDFXDATA *audFx = &AudFXData[0];
        int i;

        for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, audFx++) {
            if (audFx->seId < 0) {
                break;
            }
        }
        if (i < MB_AUD_FX_DELAY_MAX) {
            audFx->seId = seId;
            audFx->delay = delay;
            audFx->type = MB_AUD_FX_TYPE_NORMAL;
            audFx->pan = 0;
            AudFXPosSet(audFx, NULL);
        }
    } else {
        seNo = HuAudFXPlay(seId);
    }
    AudFXDelay = 0;
    return seNo;
}

void MBAudFXStop(int seNo)
{
    HuAudFXStop(seNo);
}

// Stops all engine sound effects, using a 1000 ms fade when speed <= 0, and clears the board's
// tracked and delayed sound-effect entries.
void MBAudFXStopAll(int speed)
{
    MBAUDFXOBJ *audFx = &AudFXObjData[0];
    MBAUDFXDATA *delayFx = &AudFXData[0];
    int i;

    if (speed <= 0) {
        speed = 1000;
    }
    msmSeStopAll(FALSE, speed);

    memset(&AudFXObjData[0], 0, sizeof(AudFXObjData));
    for (i = 0, audFx = &AudFXObjData[0]; i < MB_AUD_FX_OBJ_MAX; i++, audFx++) {
        audFx->seId = MSM_SE_NONE;
        audFx->seNo = MSM_SENO_NONE;
    }

    memset(&AudFXData[0], 0, sizeof(AudFXData));
    for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, delayFx++) {
        delayFx->seId = MSM_SE_NONE;
    }
}

// Plays a sound with pan derived from its world position, or queues that request for delayed
// playback; a full delayed queue drops it and still consumes the delay setting.
int MBAudFXPosPlay(s16 seId, Vec *pos)
{
    int pan;
    int seNo = MSM_SENO_NONE;

    pan = MBAudFXPosPanGet(pos);

    if (AudFXDelay > 0) {
        int delay = AudFXDelay;
        MBAUDFXDATA *audFx = &AudFXData[0];
        int i;

        for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, audFx++) {
            if (audFx->seId < 0) {
                break;
            }
        }
        if (i < MB_AUD_FX_DELAY_MAX) {
            audFx->seId = seId;
            audFx->delay = delay;
            audFx->type = MB_AUD_FX_TYPE_PAN;
            audFx->pan = pan;
            AudFXPosSet(audFx, NULL);
        }
    } else {
        seNo = HuAudFXPlayPan(seId, pan);
    }
    AudFXDelay = 0;
    return seNo;
}

// Projects a world position to the screen and returns its clamped left-to-right sound pan.
u8 MBAudFXPosPanGet(Vec *pos)
{
    Vec pos2D;
    int pan;

    Hu3D3Dto2D(pos, (1 << 0), &pos2D);
    pan = (int)((pos2D.x * (1.0f / 576.0f)) * 44.0f) + 40;
    if (pan < 40) {
        pan = 40;
    } else if (pan > 88) {
        pan = 88;
    }
    return pan;
}

// Computes the pan (see MBAudFXPosPanGet) and a volume for a world position; volume falls off with
// distance from the camera target and with camera zoom.
void MBAudFXPosPanVolGet(Vec *pos, int *pan, int *vol)
{
    Vec target;
    Vec diff;
    Vec pos2D;
    int panVal;
    u8 panU;
    float dist;
    float distVol;
    float zoomVol;
    float zoomAbs;

    Hu3D3Dto2D(pos, (1 << 0), &pos2D);
    panVal = (int)((pos2D.x * (1.0f / 576.0f)) * 44.0f) + 40;
    if (panVal < 40) {
        panVal = 40;
    } else if (panVal > 88) {
        panVal = 88;
    }
    panU = panVal;
    *pan = panU;

    MBCameraPosTargetGet(&target);
    zoomAbs = fabs(MBCameraZoomGet());
    PSVECSubtract(pos, &target, &diff);
    dist = PSVECMag(&diff);
    distVol = 0.0002f * (5000.0f - dist);
    if (distVol < 0.0f) {
        distVol = 0.0f;
    }
    zoomVol = 0.0001f * (10000.0f - zoomAbs);
    if (zoomVol < 0.0f) {
        zoomVol = 0.0f;
    }
    distVol *= zoomVol;
    if (distVol < 0.0f) {
        distVol = 0.0f;
    }
    *vol = (int)(127.0f * distVol);
}

// Plays a sound from a world-position emitter, or stores the request for delayed playback; a full
// delayed queue drops it and still consumes the delay setting.
int MBAudFXEmitterPlay(int seId, Vec *pos)
{
    int seNo = MSM_SENO_NONE;

    if (AudFXDelay > 0) {
        int delay = AudFXDelay;
        MBAUDFXDATA *audFx = &AudFXData[0];
        int i;

        for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, audFx++) {
            if (audFx->seId < 0) {
                break;
            }
        }
        if (i < MB_AUD_FX_DELAY_MAX) {
            audFx->seId = (s16)seId;
            audFx->delay = delay;
            audFx->type = MB_AUD_FX_TYPE_EMITTER;
            audFx->pan = 0;
            AudFXPosSet(audFx, pos);
        }
    } else {
        seNo = HuAudFXEmiterPlay(seId, pos);
    }
    AudFXDelay = 0;
    return seNo;
}

void MBAudFXVolSet(int seNo, s16 vol)
{
    HuAudFXVolSet(seNo, vol);
}

void MBAudFXPanning(int seNo, s16 pan)
{
    HuAudFXPanning(seNo, pan);
}

// Recalculates a playing sound's pan from its current world position.
void MBAudFXPosPanning(int seNo, Vec *pos)
{
    s16 pan = MBAudFXPosPanGet(pos);

    MBAudFXPanning(seNo, pan);
}

void MBAudFXDelaySet(int delay)
{
    AudFXDelay = delay;
}

// Plays a guide cue, or queues it for the configured delay.
int MBAudGuidePlay(s16 seId)
{
    int seNo = MSM_SENO_NONE;

    if (AudFXDelay > 0) {
        int delay = AudFXDelay;
        MBAUDFXDATA *audFx = &AudFXData[0];
        int i;

        for (i = 0; i < MB_AUD_FX_DELAY_MAX; i++, audFx++) {
            if (audFx->seId < 0) {
                break;
            }
        }
        if (i < MB_AUD_FX_DELAY_MAX) {
            audFx->seId = seId;
            audFx->delay = delay;
            audFx->type = MB_AUD_FX_TYPE_NORMAL;
            audFx->pan = 0;
            AudFXPosSet(audFx, NULL);
        }
    } else {
        seNo = HuAudFXPlay(seId);
    }
    AudFXDelay = 0;
    return seNo;
}
