/*
 * Microphone (voice recognition) support: speech engine glue, answer windows and listener processes.
 * Ported from the MP6 decomp (iirg4x/marioparty6, CC0) and corrected against MP7 GP7E01 asm.
 *
 * Authored by Claude Sonnet 5.5 - Effort: not exposed to agent
 */
#include "dolphin/math.h"
#include <string.h>

#include "dolphin.h"
#include "dolphin/m2s.h"
#include "dolphin/mic.h"
#include "game/armem.h"
#include "game/data.h"
#include "game/dvd.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/main.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#include "game/window.h"

double log10(double x);

#define MIC_ALLOC_TAG 0x30000000
#define MIC_SESSION_ALLOC_TAG 0x30000001
#define MIC_STATUS_SPRITE_DATA_NUM 0x1060036
#define MIC_DEVICE_ALERT_SPRITE_DATA_NUM 0x1060032
#define MIC_RECOGNIZED_WORD_CONFIRM_MESSAGE 0x31001B
#define MIC_UNK_RESPONSE_MESSAGE 0x31001C
#define MIC_WRONG_DEVICE_MESSAGE 0x310015
#define MIC_DEVICE_UNAVAILABLE_MESSAGE 0x310014
#define MIC_THRESHOLD_MISSED_RESPONSE 4294967294
#define MIC_ENGINE_CONDITION_RESPONSE 4294967292
#define MIC_RESPONSE_NO_RESULT 4294967295
#define MIC_FPSCR_FLAGS_KEEP_MASK 0xffffffef
#define MIC_CACHE_LINE_LAST_BYTE 31
#define MIC_CACHE_LINE_ALIGN_MASK 0xffffffe0
#define MIC_VOLUME_SAMPLE_BUFFER_SIZE 88200
#define MIC_ID_NONE_VALUE 65535
#define MIC_SCORE_UNAVAILABLE 65535
#define MIC_CAPTURE_BUFFER_SIZE 12288
#define MIC_CHOICE_PROCESS_STACK_SIZE 8192
#define MIC_RESPONSE_CAPACITY 256
#define MIC_RESULT_WORD_CAPACITY 64
#define MIC_VOLUME_SAMPLE_COUNT 44100
#define MIC_VOLUME_ENERGY_SAMPLE_COUNT 1024
#define MIC_MES_HOME 11
#define MIC_MES_SPACE 32
#define MIC_MES_CHOICE 15
#define MIC_MES_INSERT 31

extern s32 currentHeapHandle;
extern s32 cancelWaitF;
extern u32 __OSFpscrEnableBits;

/* Speech engine (gsapi) and Dolphin MIC/M2S helper prototypes; no headers exist for these yet. */
int gsapi_SetUserData(int data);
int gsapi_Init(void *callback, int arg);
int gsapi_Close(void);
int gsapi_LanguageLoadBuffer(void *buffer, int arg);
int gsapi_LanguageUnLoad(void);
int gsapi_EngineOpen(int arg, void **engine);
int gsapi_EngineClose(void *engine);
int gsapi_EngineStart(void *engine);
int gsapi_EngineStop(void *engine);
int gsapi_EngineRestart(int arg);
int gsapi_EngineSetMode(void *engine, int mode);
int gsapi_EngineSetParam(void *engine, int param, int value);
int gsapi_EngineGetParam(void *engine, int param, char **value);
int gsapi_EngineSessionDataExport(void *engine, void **session);
int gsapi_EngineSessionDataImport(void *engine, void *session, int arg);
int gsapi_EngineSessionDataFree(void *session);
int gsapi_NotifySetCallback(void *callback);
int gsapi_ContextSetCtxData(void *data, void **context);
int gsapi_ContextSetGcdData(void *context, void *data);
int gsapi_ContextSetWrdData(void *context, void *data);
int gsapi_ContextSetParam(void *context, int param, int value);
int gsapi_ContextActivate(void *engine, void *context);
int gsapi_ContextDeActivate(void *context);
char *ContextGetErrorString(int err);

typedef struct MicResultNode_s MicResultNode_s;

s32 HuMCMicSaveGet(void);
static void InitMCSelWin(void);
static void MCExtHandler(s32 chan, s32 result);
static void MCSelWinFunc(void);
static void MCSelWinContextProc(void);
static void MicUpdateFunc(void);
static void MCDeviceMesExec(void);
static void MicUnkResponseWin(void);
static void MCListenerFunc(void);
static void *MicThreadFunc(void *);
static void MicThreadWakeup(OSAlarm *, OSContext *);
static void MicNotifyCallBack(u32 callbackContext, s32 event, u32 sample, u32 value);
static void MicResultCallBack(u32 callbackContext, u32 callbackData, MicResultNode_s *resultNode);
static void MicResultExec(u32 callbackContext, u32 callbackData, MicResultNode_s *root);
static s32 MicResultGet(s32);
static void *MicFileRead(char *);
static char *MakeMicFilename(char *, char *);
static s32 MicContextActivate(s16);
static int MicWriteResponse(s16, s32, void *, u16, s32);
static s32 MicWriteResponseBuf(s16 responseType, MCResponseEntry_s *entries);

typedef struct MCVolData_s {
    s16 *sample; /* Ring buffer of microphone PCM samples. */
    s32 sampleNo; /* Next write position in the 44,100-sample PCM history buffer. */
    u32 index; /* Microphone driver's next sample index. */
} MCVolData_s;

typedef struct MCContextData_s {
    char path[64]; /* Base path used to load this recognition context. */
    void *ctxData; /* Loaded .ctx recognition-context file. */
    void *gcdData; /* Loaded .gcd grammar data file. */
    void *wrdData; /* Loaded .wrd word data file. */
    void *binData; /* Loaded .bin word-index table. */
    void *context; /* Recognition-engine context created from the loaded files. */
} MCContextData_s;

struct MicResultNode_s {
    s32 status; /* Recognition-engine status copied to every candidate; not read here. */
    u16 count; /* Number of entries in result, including engine boundary entries. */
    u16 score; /* Recognition score for this candidate. */
    s32 *result; /* Engine word-offset sequence for the candidate. */
    struct MicResultNode_s *next; /* Next candidate in rank order. */
};

typedef struct MCSelWinWork_s {
    s16 winId; /* Active choice-window ID, or -1 when no window exists. */
    s16 choice; /* Selection-window state: idle, display, or hide. */
    HUPROCESS *proc; /* Process that updates the selection window. */
    f32 x; /* Requested window x position, including alignment sentinels. */
    f32 y; /* Requested window y position, including alignment sentinels. */
    u8 *item; /* Encoded message-choice list passed to the window system. */
    u8 *order; /* Shuffled message indices used by the displayed choices. */
} MCSelWinWork_s;

/* Definitions are in reverse address order. */
u8 MicUnkBuf[0x100];
static MCVolData_s MicVolBuf;
static char MicFileName[64];
static OSAlarm MicAlarm;
static MCResponse_s MicUnkResponseBuf;
static MCSelWinWork_s MicWinWork;
static MCResponse_s MicCurResponse;
static OSThread MicThread;
static OSMessageQueue MicMessageQueue;
static void *MicPlayerSession[4];

static void *MicThreadStack;
static void *MicLngData;
static void *M2SBuffer;
static void *MicBuffer;
static s16 *MicResultBuf;
static s16 MicResultNum;
static s32 MicResponseValidNum;
static s32 MicResponseNum;
static MCContextData_s *MicContextData;
static s16 MicContextCurr;
static MCContextData_s *MicContextDataCurr;
static s32 MicMode;
static HUPROCESS *MicUpdateProc;
static s32 MicListenF;
static MCResponseCallback MicAnswerCallback;
static s16 MicSprGrpId;
static OSMessage MicMessageArray[2];
static OSThreadQueue MicThreadQueue;
static s32 MicEngineError;
static s32 MicBusyF;
static void *MicSessionDataP;
static s8 PlayerSessionTimer[4];
static s32 MicThreadPrio;
static MCResponseCallback MicAnswerCallbackUser;
static s32 MicAnswerTime;
static s32 MicDoneF;
static s32 MicLanguage;
static s32 MicWrongDeviceF;
static HUPROCESS *MicProc;
static s32 MicInitF;
static u32 MicButtonDown;
static u32 MicButton;
static MCResponse_s *MicResponseBuf;
static void *MicEngine;

static s32 MicSprStat = 3;
static s16 MicSessionCur = -1;
static s16 MicSessionPrev = -1;
static s32 MicHeapNum = MIC_ALLOC_TAG;
static s16 MicYesNoCtxId = -1;
static s32 MCMicValue = -1;
static s32 MicConfThreshold = 4000;
static s32 MicShifts = -1;

static char *MicLngFileTbl[] = {
    "/mic/lng/asr16v220_jpj200_float_4b.lng", "/mic/lng/asr16v220_enu300_float_4b.lng",
    "/mic/lng/asr16v220_enu300_float_4b.lng", "/mic/lng/asr16v220_enu300_float_4b.lng",
    "/mic/lng/asr16v220_enu300_float_4b.lng", "/mic/lng/asr16v220_enu300_float_4b.lng"
};

/* Called during game startup to reset microphone state and detect the device. */

void HuMCSysInit(void)

{
  short playerIndex;

  MicResponseBuf = (void *)(MicContextData = 0);
  MicInitF = 0;
  MicBusyF = 1;
  MicUpdateProc = 0;
  MicThreadStack = 0;
  MicContextCurr = MIC_ID_NONE_VALUE;
  MicHeapNum = MIC_ALLOC_TAG;
  InitMCSelWin();
  /* Disable floating-point exception reporting before initializing speech support. */
  OSSetErrorHandler(OS_ERROR_FPE,0);
  __OSFpscrEnableBits = __OSFpscrEnableBits & MIC_FPSCR_FLAGS_KEEP_MASK;
  if (HuMCProbe(1) == 0) {
    HuMCMicSet(1);
  }
  else {
    HuMCMicSet(2);
  }
  MicSessionCur = MicSessionPrev = -1;
  for (playerIndex = 0; playerIndex < 4; playerIndex++) {
    MicPlayerSession[playerIndex] = 0;
    PlayerSessionTimer[playerIndex] = 0;
  }
  return;
}

/* Called by speech modes to load recognition data and open the recognition engine. */
/* The incoming value is ignored; the saved game language selects recognition data. Prerecord,
* stream-mode, capture-start, final threshold and thread-creation results are also ignored. */

s32 HuMCInit(s16 languageIndex)
{
  s32 apiResult;
  s16 contextIndex;
  s32 result;

  result = 0;
  if (MicResponseBuf != 0) {
    /* Existing response storage causes an immediate return without a defined status value. */
    return;
  }
  MicWrongDeviceF = 0;
  if (MCMicValue != -1) {
    HuMCMicSet(MCMicValue);
  }
  MicResponseBuf = HuMemDirectMallocNum(0,0x6000,MIC_ALLOC_TAG);
  MicResponseNum = MicResponseValidNum = 0;
  MicResultBuf = HuMemDirectMallocNum(0,128,MIC_ALLOC_TAG);
  MicResultNum = 0;
  MicContextData = HuMemDirectMallocNum(0,sizeof(MCContextData_s) * 8,MIC_ALLOC_TAG);
  for (contextIndex = 0; contextIndex < 8; contextIndex++) {
    MicContextData[contextIndex].context = 0;
  }
  MicSprGrpId = -1;
  MicContextCurr = -1;
  MicYesNoCtxId = -1;
  if (HuMCMicSaveGet() != 1) {
    return 0;
  }

  MicShifts = -1;
  gsapi_SetUserData(1000);
  if (MicEngine != 0) {
    gsapi_EngineClose(MicEngine);
  }
  MicConfThreshold = 4000;
  MICInit();
  M2SInit();
  if ((M2SBuffer = HuMemDirectMallocNum(0,256,MIC_ALLOC_TAG)) == 0) {
    OSReport("Mic Error: Not enough Memory\n");
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  if (M2SSetBuffer(M2SBuffer) == 0) {
    OSReport("Mic Error: M2SSetBuffer()\n");
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  if ((MicBuffer = HuMemDirectMallocNum(0,MIC_CAPTURE_BUFFER_SIZE,MIC_ALLOC_TAG)) == 0) {
    OSReport("Mic Error: Not enough Memory\n");
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }

  /* Keep the mount status for the caller, but continue engine setup even when mounting fails. */
  result = HuMCMount(1);
  M2SSetPrerecordSamples(100);
  M2SSetMode(3);
  MICStart(1);
  if ((apiResult = gsapi_Init(MicResultCallBack,0)) != 0) {
    OSReport("Mic Error: gsapi_Init() %x\n",apiResult);
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  languageIndex = GWLanguageGet();
  MicLanguage = languageIndex;
  if ((MicLngData = MicFileRead(MicLngFileTbl[MicLanguage])) == 0) {
    OSReport("Mic Error: Read Language Failue\n");
    gsapi_Close();
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  if ((apiResult = gsapi_LanguageLoadBuffer(MicLngData,0)) != 0) {
    OSReport("Mic Error: gsapi_LanguageLoadBuffer().%x\n",apiResult);
    gsapi_Close();
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  if ((apiResult = gsapi_EngineOpen(0,&MicEngine)) != 0) {
    OSReport("Mic Error: gsapi_EngineOpen().%x\n",apiResult);
    gsapi_Close();
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  MicSessionDataP = 0;
  if ((apiResult = gsapi_NotifySetCallback(MicNotifyCallBack)) != 0) {
    OSReport("Mic Error: gsapi_NotifySetCallback().%x\n",apiResult);
    gsapi_Close();
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }
  if ((apiResult = gsapi_EngineSetMode(MicEngine,1)) != 0) {
    OSReport("Mic Error: gsapi_EngineSetMode().%x\n",apiResult);
    gsapi_Close();
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    return -128;
  }

  gsapi_EngineSetParam(MicEngine,9,MicConfThreshold);
  MicMode = 0;
  MicListenF = 0;
  MicAnswerCallback = 0;
  OSInitMessageQueue(&MicMessageQueue,MicMessageArray,2);
  MicThreadStack = HuMemDirectMallocNum(0,0x4000,MIC_ALLOC_TAG);
  OSCreateThread(&MicThread,MicThreadFunc,0,(u8 *)MicThreadStack + 0x4000,
                 0x4000,OS_PRIORITY_MAX,1);
  OSResumeThread(&MicThread);
  OSInitThreadQueue(&MicThreadQueue);
  MicInitF = 1;
  MicThreadPrio = 0;
  OSReport("HEAP HEAP Malloc Size %x\n",HuMemUsedMallocSizeGet(0));
  OSReport("OSAlloc Size Left %dkb(%x)\n",OSCheckHeap(currentHeapHandle) / 1024,
           OSCheckHeap(currentHeapHandle));
  MicUpdateProc = HuPrcCreate(MicUpdateFunc,65000,0x4000,0);
  HuPrcSetStat(MicUpdateProc,0x4 | 0x8);
  MCMicValue = -1;
  return result;
}

/* Called when a speech-enabled mode exits to stop capture and release its resources. */

void HuMCClose(void)

{
  if (MicResponseBuf != 0) {
    MicInitF = 0;
    if ((MicThreadStack != 0) && (HuMCMicSaveGet() == 1)) {
      OSSendMessage(&MicMessageQueue,(OSMessage)2,1);
      OSSleepThread(&MicThreadQueue);
    }
    HuMicSprKill();
    if (HuMCMicSaveGet() == 1) {
      MICStop(0);
      MICStop(1);
    }
    HuMCSessionExportReset();
    if (MicUpdateProc != 0) {
      HuPrcKill(MicUpdateProc);
    }
    MicUpdateProc = 0;
    if (MicProc != 0) {
      HuPrcKill(MicProc);
    }
    MicProc = 0;
    if (MicThreadStack != 0) {
      OSCancelThread(&MicThread);
    }
    MicThreadStack = 0;
    HuMCSelWinKill();
    if (MicEngine != 0) {
      gsapi_EngineClose(MicEngine);
      gsapi_LanguageUnLoad();
      /* Call EngineClose again after unloading the language; both close results are ignored. */
      gsapi_EngineClose(MicEngine);
      gsapi_Close();
      MicEngine = 0;
    }
    HuMemDirectFreeNum(0,MIC_ALLOC_TAG);
    HuMemDirectFreeNum(2,MIC_ALLOC_TAG);
    MicResponseBuf = (void *)(MicContextData = 0);
    MICUnmount(0);
    MICUnmount(1);
    if (MCMicValue != -1) {
      HuMCMicSet(MCMicValue);
    }
    MCMicValue = -1;
  }
  return;
}

/* Called by a speech mode to load its word files and create a recognition context. */

s16 HuMCContextCreate(char *path)

{
  char *localizedPath;
  char *extensionScan;
  char *contextFilename;
  MCContextData_s *contextSlot;
  s16 contextIndex;
  s32 contextError;

  if (HuMCMicSaveGet() != 1) {
    return -1;
  }
  localizedPath = HuMemDirectMalloc(0,256);
  strcpy(localizedPath,path);
  /* All non-Japanese languages append US to the full path; the dot extensionScan does not alter
   * it. */
  if (MicLanguage != 0) {
    extensionScan = localizedPath;
    while ((*extensionScan != '\0') && (*extensionScan != '.')) {
      extensionScan++;
    }
    switch (MicLanguage) {
      case 1:
        strcat(localizedPath,"US");
        break;
      default:
        strcat(localizedPath,"US");
        break;
    }
  }
  /* Compare the original path in occupied slots before the first free slot; stored paths may end in
   * US. */
  for (contextIndex = 0; contextIndex < 8; contextIndex++) {
    if (MicContextData[contextIndex].context == 0) {
      break;
    }
    if (strcmp(path,MicContextData[contextIndex].path) == 0) {
      HuMemDirectFree(localizedPath);
      return contextIndex;
    }
  }
  if (contextIndex == 8) {
    HuMemDirectFree(localizedPath);
    return -1;
  }
  contextSlot = &MicContextData[contextIndex];
  strcpy(contextSlot->path,localizedPath);
  contextFilename = MakeMicFilename(localizedPath,".ctx");
  contextSlot->ctxData = MicFileRead(contextFilename);
  contextFilename = MakeMicFilename(localizedPath,".gcd");
  contextSlot->gcdData = MicFileRead(contextFilename);
  contextFilename = MakeMicFilename(localizedPath,".wrd");
  contextSlot->wrdData = MicFileRead(contextFilename);
  contextFilename = MakeMicFilename(localizedPath,".bin");
  contextSlot->binData = MicFileRead(contextFilename);
  /* Context-data errors are reported without aborting; parameter results are ignored, and the
   * slot contextIndex is still returned. */
  contextError = gsapi_ContextSetCtxData(contextSlot->ctxData,&contextSlot->context);
  if (contextError != 0) {
    OSReport("Error CTX %x\n",contextError);
  }
  contextError = gsapi_ContextSetGcdData(contextSlot->context,contextSlot->gcdData);
  if (contextError != 0) {
    OSReport("Error GCD %x\n",contextError);
  }
  contextError = gsapi_ContextSetWrdData(contextSlot->context,contextSlot->wrdData);
  if (contextError != 0) {
    OSReport("Error WRD %x\n",contextError);
  }
  gsapi_ContextSetParam(contextSlot->context,9,MicConfThreshold);
  gsapi_ContextSetParam(contextSlot->context,10,100);
  HuMemDirectFree(localizedPath);
  return contextIndex;
}

/* When a speech mode releases a context, request deactivation, ignore its result, and free its
 * .ctx, .gcd and .wrd files. The .bin buffer remains until microphone shutdown. */

void HuMCContextKill(short contextId)

{
  MCContextData_s *context;

  if (contextId >= 0) {
    context = &MicContextData[contextId];
    if (context->context) {
      gsapi_ContextDeActivate(context->context);
      HuMemDirectFree(context->ctxData);
      HuMemDirectFree(context->gcdData);
      HuMemDirectFree(context->wrdData);
      context->context = NULL;
    }
  }
}

/* Sets the recognition threshold used when later contexts are configured. */

void HuMCConfThresholdSet(u32 threshold)

{
  MicConfThreshold = threshold;
  return;
}

/* Activates one-shot recognition, queues its start command and returns one. Mode and parameter
* results are ignored after activation. Pad fallback requests choices and returns zero. */


s32 HuMCContextSet(s16 contextId)

{
  s32 result;
  if (HuMCSelWinCheck()) {
    MicResponseNum = MicResponseValidNum = 0;
    HuMCSelModeSet(1);
    return 0;
  }
  if (HuMCMicSaveGet() != 1) {
    return 0;
  }
  if ((MicMode != 0) || (MicBusyF != 0) || (contextId < 0) || (MicEngine == 0)) {
    return 0;
  }
  if ((result = MicContextActivate(contextId)) != 0) {
    OSReport("MIC Error: gsapi_ContextActivate() %x %s %d\n",result,ContextGetErrorString(result),contextId);
    return 0;
  }
  MicContextDataCurr = &MicContextData[contextId];
  MicResponseNum = MicResponseValidNum = 0;
  gsapi_EngineSetMode(MicEngine,1);
  gsapi_EngineSetParam(MicEngine,1,0);
  gsapi_EngineSetParam(MicEngine,0,0);
  OSSendMessage(&MicMessageQueue,0,1);
  MicMode = 1;
  MicListenF = 0;
  MicAnswerCallback = 0;
  return 1;
}

/* Called while waiting for a one-shot speech result; waits for a queued response. */


s32 HuMCStatGet(void)

{
  if (HuMCSelWinCheck()) {
    while (MicResponseNum == 0) {
      HuPrcVSleep();
    }
    return HuMCResponseGet2();
  }
  if (HuMCMicSaveGet() != 1) {
    return -1;
  }
  if ((MicMode != 1) || (MicBusyF != 0)) {
    return -2;
  }
  while (MicResponseNum == 0) {
    if (MicListenF != 0) {
      /* If listening stopped without a response, stop and restart the engine before waiting
       * again. */
      OSReport("Error!!!!!!!!!!!!!!!!!!\n");
      OSSendMessage(&MicMessageQueue,(OSMessage)2,1);
      OSSleepThread(&MicThreadQueue);
      OSSendMessage(&MicMessageQueue,0,1);
      MicListenF = 0;
    }
    HuPrcVSleep();
  }
  return HuMCResponseGet2();
}

/* Called after a one-shot wait to stop listening and fetch its queued response. */

int HuMCResponseGet2(void)

{
  s16 response;

  if (HuMCSelWinCheck()) {
    HuMCSelModeSet(2);
    if (MicResponseBuf[MicResponseValidNum].count) {
      goto sel_response_valid;
    }
    return -1;
sel_response_valid:
    return MicResponseBuf[MicResponseValidNum].word;
  }
  if (HuMCMicSaveGet() != 1) {
    return -1;
  }
  if ((MicMode != 1) || (MicBusyF != 0)) {
    return -2;
  }
  OSSendMessage(&MicMessageQueue,(OSMessage)2,1);
  OSSleepThread(&MicThreadQueue);
  MicMode = 0;
  if (MicResponseNum == 0) {
    return -1;
  }
  response = MicResponseBuf[MicResponseValidNum].status;
  if (response != 0) {
    return response;
  }
  if (MicResponseNum == MicResponseValidNum) {
    return -1;
  }
  if (MicResponseBuf[MicResponseValidNum].count) {
    goto response_valid;
  }
  return -1;
response_valid:
  return MicResponseBuf[MicResponseValidNum].word;
}

/* Called by a speech mode to activate continuous recognition with an optional callback. Mode
* and parameter results are ignored; successful activation still queues a start and returns one. */

s32 HuMCContextCallbackSet(s16 contextId,MCResponseCallback responseCallback)

{
  s32 result;

  if (HuMCSelWinCheck()) {
    /* Pad fallback retains the existing callback when the supplied callback is NULL. */
    if (responseCallback != 0) {
      MicAnswerCallback = responseCallback;
    }
    MicResponseNum = MicResponseValidNum = 0;
    HuMCSelModeSet(1);
    return 0;
  }
  if (HuMCMicSaveGet() != 1) {
    return 0;
  }
  if ((MicMode != 0) || (MicBusyF != 0) || (contextId < 0) || (MicEngine == 0)) {
    return 0;
  }
  if ((result = MicContextActivate(contextId)) != 0) {
    OSReport("MIC Error: gsapi_ContextActivate() %x\n",result);
    return 0;
  }
  MicContextCurr = contextId;
  MicContextDataCurr = &MicContextData[contextId];
  MicResponseValidNum = MicResponseNum = 0;
  gsapi_EngineSetMode(MicEngine,2);
  gsapi_EngineSetParam(MicEngine,1,1);
  gsapi_EngineSetParam(MicEngine,0,1);
  OSSendMessage(&MicMessageQueue,0,1);
  if (responseCallback != 0) {
    MicAnswerCallback = responseCallback;
  }
  else {
    MicAnswerCallback = 0;
  }
  MicMode = 2;
  return 1;
}

/* Called by a continuous-recognition mode to stop listening and fetch a response. */

int HuMCResponseGet(void)

{
  s16 response;

  if (HuMCSelWinCheck()) {
    HuMCSelModeSet(2);
    if (MicResponseBuf[MicResponseValidNum].count) {
      goto response_valid;
    }
    return -1;
response_valid:
    return MicResponseBuf[MicResponseValidNum].word;
  }
  if (HuMCMicSaveGet() != 1) {
    return -1;
  }
  if ((MicMode != 2) || (MicBusyF != 0)) {
    return -1;
  }
  MicAnswerCallback = 0;
  OSSendMessage(&MicMessageQueue,(OSMessage)2,1);
  OSSleepThread(&MicThreadQueue);
  response = MicResponseBuf[MicResponseValidNum].status;
  MicMode = 0;
  if (response != 0) {
    return response;
  }
  if (MicResponseNum == MicResponseValidNum) {
    return -1;
  }
  /* Unlike one-shot retrieval, return the stored word without checking its recognized-word
   * count. */
  return MicResponseBuf[MicResponseValidNum].word;
}

/* Returns the next queued record; when none is ready, resets its summary fields
   but leaves previous candidate entries intact. */

MCResponse_s *HuMCCurResponseGet(void)
{
    if (MicResponseNum > MicResponseValidNum) {
        MicCurResponse = MicResponseBuf[MicResponseValidNum];
        MicResponseValidNum++;
        if (MicResponseNum <= MicResponseValidNum) {
            MicResponseValidNum = MicResponseNum;
        }
    } else {
        MicCurResponse.status = -1;
        MicCurResponse.score = MIC_SCORE_UNAVAILABLE;
        MicCurResponse.count = 0;
        MicCurResponse.result = 0;
        MicCurResponse.word = -1;
        MicResponseValidNum = MicResponseNum;
    }
    return &MicCurResponse;
}

/* Returns the cached talk-button mask when microphone mode is selected and response storage
 * exists. */

s32 HuMCButtonGet(void)

{
  if ((HuMCMicSaveGet() != 1) || (MicResponseBuf == 0)) {
    return 0;
  }
  return MicButton;
}

/* Returns cached new talk-button presses when microphone mode is selected and response storage
 * exists. */

s32 HuMCButtonDownGet(void)

{
  if ((HuMCMicSaveGet() != 1) || (MicResponseBuf == 0)) {
    return 0;
  }
  return MicButtonDown;
}

/* Polls the microphone driver for up to half a second during device setup. */

s32 HuMCProbe(s32 channel)
{
  int result;
  OSTick start;

  start = OSGetTick();
  while (OSTicksToMilliseconds(OSGetTick() - start) < 500) {
    if ((result = MICProbeEx(channel)) != -1) {
      break;
    }
  }
  return result;
}


/* Mounts chan for speech setup, accepting an already-mounted result. After device and channel
* checks, logs shift rejection but continues. Gain and channel-1 start results are ignored,
* so their failures do not change the returned success status. */
inline s32 HuMCMount(s32 channel)
{
  s32 result;
  s32 deviceIdResult;
  s32 deviceId;
  s32 channelResult;

  M2SClose();
  MicBusyF = 1;
  MicWrongDeviceF = 0;
  if ((result = HuMCProbe(channel)) != 0) {
    return result;
  }
  if ((result = MICMount(channel, MicBuffer, MIC_CAPTURE_BUFFER_SIZE, MCExtHandler)) != 0) {
    if (result != -4) {
      return result;
    }
    result = 0;
  }
  deviceIdResult = MICGetDeviceID(channel, (u32 *)&deviceId);
  if (deviceIdResult != 0) {
    return deviceIdResult;
  }
  if (deviceId != 0) {
    MicWrongDeviceF = 1;
    return -2;
  }
  if ((channelResult = M2SSetActiveChannel(channel)) == 0) {
    OSReport("MIC Error: M2SSetActiveChannel() %d\n", channelResult);
    return -128;
  }
  MICSetGain(channel, 0);
  if (M2SSetShifts(MicShifts) == 0) {
    OSReport("M2SSetShifts Error\n");
  }
  MicBusyF = 0;
  MICStart(1);
  M2SOpen();
  return result;
}

/* The microphone driver's detach callback marks capture unavailable and stops the speech stream. */
static void MCExtHandler(s32 chan, s32 result)

{
  MicBusyF = 1;
  M2SStop();
  OSReport("Ouch!\n");
  return;
}

/* Saves the requested PCM bit shift and attempts to apply it immediately;
   rejection is ignored and the saved value is retried during mounting. */
void HuMCShiftsSet(u32 shifts)

{
  MicShifts = shifts;
  M2SSetShifts(shifts);
  return;
}

/* Creates an initially hidden microphone-status sprite at x and y;
   the answer process shows it while recognition is running. */
void HuMicSprCreate(f32 x,f32 y)

{
  void *spriteFile;
  ANIMDATA *spriteAnimation;
  HUSPRID statusSprite;

  if (HuMCMicSaveGet() == 1) {
    spriteFile = HuAR_ARAMtoMRAMFileRead(MIC_STATUS_SPRITE_DATA_NUM,MIC_ALLOC_TAG,2);
    spriteAnimation = HuSprAnimRead(spriteFile);
    MicSprGrpId = HuSprGrpCreate(1);
    statusSprite = HuSprCreate(spriteAnimation,1,0);
    HuSprGrpMemberSet(MicSprGrpId,0,statusSprite);
    HuSprGrpPosSet(MicSprGrpId,0.0f,0.0f);
    HuSprPosSet(MicSprGrpId,0,x,y);
    HuSprAttrSet(MicSprGrpId,0,HUSPR_ATTR_DISPOFF);
  }
  return;
}

/* Microphone shutdown removes the status sprite group and clears its stored group ID. */
void HuMicSprKill(void)

{
  if (MicSprGrpId != -1) {
    HuSprGrpKill(MicSprGrpId);
    MicSprGrpId = -1;
  }
  return;
}

/* Returns a pending microphone choice when one exists, otherwise the saved game microphone mode. */
s32 HuMCMicGet(void)

{
  if (MCMicValue != -1) {
    return MCMicValue;
  }
  return GwCommon.mic;
}

/* Returns the saved microphone mode used by capture and pad-answer processes. */
inline s32 HuMCMicSaveGet(void)

{
  return GwCommon.mic;
}

/* Updates the saved microphone mode when speech storage is absent;
   otherwise defers the choice until microphone shutdown. */
void HuMCMicSet(s32 micChoice)

{
  if (MicResponseBuf != 0) {
    MCMicValue = micChoice;
  }
  else {
    GwCommon.mic = (u8)micChoice;
  }
}

/* Game startup clears the pad-answer window ID and its update-process pointer. */
void InitMCSelWin(void)

{
  MicWinWork.winId = MIC_ID_NONE_VALUE;
  MicWinWork.proc = 0;
  return;
}

/* In pad-answer mode, creates choice-window storage and its update process,
   saving x and y for later option layout. */
void HuMCSelWinCreate(f32 x,f32 y)

{
  s32 micMode;
  MicWinWork.winId = MIC_ID_NONE_VALUE;
  micMode = GwCommon.mic;
  if (micMode == 2) {
    MicWinWork.winId = HuWinCreate((double)-100.0f,(double)-100.0f,32,32,0);
    MicWinWork.x = x;
    MicWinWork.y = y;
    MicWinWork.item = HuMemDirectMallocNum(0,256,MIC_ALLOC_TAG);
    *MicWinWork.item = 0;
    MicWinWork.order = HuMemDirectMallocNum(0,64,MIC_ALLOC_TAG);
    MicWinWork.choice = 0;
    MicWinWork.proc = HuPrcCreate(MCSelWinFunc,65000,MIC_CHOICE_PROCESS_STACK_SIZE,0);
    HuPrcSetStat(MicWinWork.proc,0x4 | 0x8);
  }
  return;
}

/* Shutdown removes the pad-answer window and its process,
   then frees the encoded choices and option-order buffers. */
void HuMCSelWinKill(void)

{
  if (MicWinWork.winId != -1) {
    HuWinKill(MicWinWork.winId);
  }
  MicWinWork.winId = MIC_ID_NONE_VALUE;
  if (MicWinWork.proc != 0) {
    HuPrcKill(MicWinWork.proc);
  }
  MicWinWork.proc = 0;
  if (MicWinWork.item != 0) {
    HuMemDirectFree(MicWinWork.item);
  }
  MicWinWork.item = 0;
  if (MicWinWork.order != 0) {
    HuMemDirectFree(MicWinWork.order);
  }
  MicWinWork.order = 0;
  return;
}


/* In pad-answer mode, prepares a hidden window for padNo from shuffled message choices, sorted
* by message index. It swaps fixedItem to the first slot before shuffling the remaining slots, so
* fixedItem remains in the shown subset whenever shownCount is positive. */
s32 HuMCSelWinItemRandSet(s32 messageBase,s16 itemCount,s16 fixedItem,
                          s16 shownCount,s16 padNo)
{
  s32 swappedItem;
  s16 randomItemIndex;
  s16 orderingPass;
  u8 *choiceCursor;
  s16 itemIndex;
  HuVec2f windowSize;
  f32 windowX;
  f32 windowY;

  choiceCursor = MicWinWork.item;
  if (HuMCMicSaveGet() != 2) {
    return -1;
  }
  if (MicWinWork.winId != -1) {
    HuWinKill(MicWinWork.winId);
  }
  if (itemCount < shownCount) {
    OSReport("Error: HuMCSelWinItemRandSet() %d<%d\n",itemCount,shownCount);
    return -1;
  }

  for (itemIndex = 0; itemIndex < itemCount; itemIndex++) {
    MicWinWork.order[itemIndex] = (u8)itemIndex;
  }
  swappedItem = MicWinWork.order[0];
  MicWinWork.order[0] = MicWinWork.order[fixedItem];
  MicWinWork.order[fixedItem] = swappedItem;
  for (orderingPass = 0; orderingPass < 10; orderingPass++) {
    for (itemIndex = 1; itemIndex < itemCount; itemIndex++) {
      randomItemIndex = frandmod(itemCount - 1) + 1;
      swappedItem = MicWinWork.order[itemIndex];
      MicWinWork.order[itemIndex] = MicWinWork.order[randomItemIndex];
      MicWinWork.order[randomItemIndex] = swappedItem;
    }
  }
  for (orderingPass = 0; orderingPass < shownCount - 1; orderingPass++) {
    for (itemIndex = 0; itemIndex < shownCount - orderingPass - 1; itemIndex++) {
      if (MicWinWork.order[itemIndex] > MicWinWork.order[itemIndex + 1]) {
        swappedItem = MicWinWork.order[itemIndex];
        MicWinWork.order[itemIndex] = MicWinWork.order[itemIndex + 1];
        MicWinWork.order[itemIndex + 1] = swappedItem;
      }
    }
  }

  /* Start a new page and encode a space, choice marker and message insertion for each option. */
  *choiceCursor++ = MIC_MES_HOME;
  for (itemIndex = 0; itemIndex < shownCount; itemIndex++) {
    *choiceCursor++ = MIC_MES_SPACE;
    *choiceCursor++ = MIC_MES_CHOICE;
    *choiceCursor++ = MIC_MES_INSERT;
    *choiceCursor++ = (u8)(itemIndex + 1);
    if (itemIndex + 1 < shownCount) {
      *choiceCursor++ = 10;
    }
    HuWinInsertMesSizeGet(messageBase + MicWinWork.order[itemIndex],(s16)itemIndex);
  }
  *choiceCursor++ = 0;
  HuWinMesMaxSizeGet(1,&windowSize,MicWinWork.item);

  if (-10000.0 == MicWinWork.x) {
    windowX = 16.0f;
  }
  else if (-10001.0 == MicWinWork.x) {
    windowX = 560.0f - 0.8f * windowSize.x;
  }
  else {
    windowX = MicWinWork.x;
  }
  if (-10002.0 == MicWinWork.y) {
    windowY = 40.0f;
  }
  else if (-10003.0 == MicWinWork.y) {
    windowY = 440.0f - 0.8f * windowSize.y;
  }
  else {
    windowY = MicWinWork.y;
  }

  MicWinWork.winId = HuWinCreate(windowX,windowY,(s16)windowSize.x,(s16)windowSize.y,0);
  HuWinScaleSet(MicWinWork.winId,0.8f,0.8f);
  for (itemIndex = 0; itemIndex < itemCount; itemIndex++) {
      HuWinInsertMesSet(MicWinWork.winId, messageBase + MicWinWork.order[itemIndex],
                        (s16) itemIndex);
  }
  HuWinAttrSet(MicWinWork.winId,HUWIN_ATTR_NOCANCEL);
  HuWinAttrSet(MicWinWork.winId,HUWIN_ATTR_UPAUSE);
  winData[MicWinWork.winId].padMask = 1 << padNo;
  HuWinDispOff(MicWinWork.winId);
  if (MicWinWork.proc != 0) {
    HuPrcKill(MicWinWork.proc);
  }
  MicWinWork.proc = HuPrcCreate(MCSelWinFunc,65000,MIC_CHOICE_PROCESS_STACK_SIZE,0);
  HuPrcSetStat(MicWinWork.proc,0x4 | 0x8);
  return MicWinWork.winId;
}

/* Prepares all message choices for the given pad; the window stays hidden until recognition is
 * requested. */
s32 HuMCSelWinItemSet(s32 messageBase,s16 itemCount,s16 padNo)

{
  return HuMCSelWinItemRandSet(messageBase,itemCount,0,itemCount,padNo);
}

/* Tests whether a pad-answer window ID exists; it does not test whether the window is visible. */
inline BOOL HuMCSelWinCheck(void)

{
  if (MicWinWork.winId == -1) {
    return FALSE;
  }
  return TRUE;
}

/* Returns the pad-answer window's requested state, or -1 when no window exists. */
int HuMCSelModeGet(void)

{
  if (HuMCSelWinCheck() == FALSE) {
    return -1;
  }
  return MicWinWork.choice;
}

/* Requests a pad-answer window state; hiding an active choice also cancels its selection. */
void HuMCSelModeSet(short requestedState)

{
  HUWIN *choiceWindow;

  if (MicWinWork.winId != -1) {
    if (requestedState == 2) {
      choiceWindow = &winData[MicWinWork.winId];
      if (choiceWindow->stat == 3) {
        choiceWindow->stat = 0;
        choiceWindow->choice = -1;
      }
    }
    MicWinWork.choice = requestedState;
  }
}

/* Runs for a pad-answer window: shows requested choices, queues the selected answer or
 * cancellation,
 * invokes the response callback, and hides the window. Pauses temporarily hide its
 * sprites. */
static void MCSelWinFunc(void)
{
  HUWIN *choiceWindow;
  MCResponseCallback responseCallback;
  s16 selectedChoice;
  s16 selectionDelay;
  s16 responseWord;

  for (;;) {
    switch (MicWinWork.choice) {
      case 1:
        if (*MicWinWork.item == 0) {
          MicWinWork.choice = 0;
          break;
        }
        HuWinDispOn(MicWinWork.winId);
        HuWinMesSet(MicWinWork.winId,(u32)MicWinWork.item);
        choiceWindow = &winData[MicWinWork.winId];
        while (choiceWindow->stat != 0) {
          if (omUPauseFlag + omPauseChk() != 0) {
            HuWinDispOff(MicWinWork.winId);
          } else {
            HuWinDispOn(MicWinWork.winId);
          }
          HuPrcVSleep();
        }
        HuWinChoiceSet(MicWinWork.winId,0);
        while (choiceWindow->stat != 0) {
          if (omUPauseFlag + omPauseChk() != 0) {
            HuWinDispOff(MicWinWork.winId);
          } else {
            HuWinDispOn(MicWinWork.winId);
          }
          HuPrcVSleep();
        }
        selectedChoice = choiceWindow->choice;
        if (selectedChoice >= 0) {
          responseWord = MicWinWork.order[selectedChoice];
          for (selectionDelay = 0; selectionDelay < 10; selectionDelay++) {
            if (omUPauseFlag + omPauseChk() != 0) {
              HuWinDispOff(MicWinWork.winId);
            } else {
              HuWinDispOn(MicWinWork.winId);
            }
            HuPrcVSleep();
          }
          /* The queued result points to this process's local responseWord; the summary word is
           * one-based. */
          MicWriteResponse(0,1,&responseWord,10000,responseWord + 1);
        } else if (selectedChoice == -1) {
          MicWriteResponse(-2,0,NULL,0,-1);
        }
        if (MicAnswerCallback) {
          responseCallback = MicAnswerCallback;
          responseCallback(HuMCCurResponseGet());
        }
        MicWinWork.choice = 2;
        break;

      case 2:
        HuWinDispOff(MicWinWork.winId);
        MicWinWork.choice = 0;
        break;
    }
    HuPrcVSleep();
  }
}

/* Starts a one-shot button-driven answer process when microphone support is enabled, replacing any
 * existing listener. Starting it clears the previously configured timeout. */
void HuMCSelWinContextSet(s16 contextId, MCResponseCallback responseCallback,
                          u8 padNo)

{
  if (HuMCMicSaveGet() == 0) {
    return;
  }
  if (MicProc != 0) {
    HuMCSelWinContextKill();
  }
  MicAnswerCallbackUser = responseCallback;
  MicProc = HuPrcCreate(MCSelWinContextProc,65000,MIC_CHOICE_PROCESS_STACK_SIZE,0);
  MicProc->property = (void *)(((u32)padNo << 16) | (u16)contextId);
  MicAnswerTime = 0;
  return;
}

/* Cancels the one-shot answer process by queuing a no-result response, hiding pad choices or
 * stopping active one-shot speech recognition, then removing its listener process. */
void HuMCSelWinContextKill(void)
{
  MicWriteResponse(-1,0,NULL,0,-1);
  HuMCResponseGet2();
  if (MicProc) {
    HuPrcKill(MicProc);
  }
  MicProc = 0;
}


/* Configures the one-shot answer timeout in seconds, converted to an integer count at 60 frames
 * per second. Starting a new answer process clears this timeout. */
void HuMCSelAnswerTimeSet(f32 seconds)

{
  MicAnswerTime = 60.0f * seconds;
  return;
}

/* Returns the remaining answer timeout in frames, represented as a float. */
f32 HuMCSelAnswerTimeGet(void)

{
  return (f32)MicAnswerTime;
}

/* Discards the previous queue positions, waits for a response, then returns the latest successful
 * response's first word or -1 if the newly queued records contain no success. */
int HuMCSelWinChoiceGet(void)

{
  MCResponse_s *response;
  s16 zero;
  s16 index;

  MicResponseNum = MicResponseValidNum = zero = 0;
  for (;;) {
    if (zero != MicResponseNum) {
      break;
    }
    HuPrcVSleep();
  }
  index = MicResponseNum - 1;
  while (index >= 0) {
    response = &MicResponseBuf[index];
    if (response->status == 0) {
      break;
    }
    index--;
  }
  if (index == -1) {
    return -1;
  }
  return *response->result;
}

/* Waits for the microphone talk button or the selected pad's R button, runs one-shot recognition
 *
 * or pad choices, and ends after a response or timeout. Speech retries recover stopped listening.
 */
static void MCSelWinContextProc(void)
{
  HUPROCESS *listenerProcess;
  u32 packedContext;
  u8 padNo;
  s32 contextId;
  s32 initialButton;
  s16 queuedResponseCount;
  s16 releaseWaitFrames;
  MCResponse_s *latestResponse;

  listenerProcess = HuPrcCurrentGet();
  packedContext = (u32)listenerProcess->property;
  padNo = packedContext >> 16;
  contextId = (u16)packedContext;
  initialButton = HuMCButtonGet();
  for (;;) {
    if (((HuMCMicSaveGet() == 1) && (HuMCButtonDownGet() || initialButton)) ||
        (HuMCSelWinCheck() && (HuPadBtnDown[padNo] & PAD_TRIGGER_R))) {
      initialButton = 0;
      HuMCContextSet(contextId);
      MicAnswerCallback = MicAnswerCallbackUser;
      if (HuMCMicSaveGet() == 1) {
        queuedResponseCount = MicResponseNum;
        while (HuMCButtonGet()) {
          if (queuedResponseCount != MicResponseNum) {
            latestResponse = &MicResponseBuf[MicResponseNum - 1];
            if ((latestResponse->status == 0) || (latestResponse->status == -2) ||
                (latestResponse->status == -4)) {
              break;
            }
            queuedResponseCount = MicResponseNum;
            HuMCResponseGet2();
            HuMCContextSet(contextId);
            MicAnswerCallback = MicAnswerCallbackUser;
          }
          if (MicAnswerTime != 0) {
            MicAnswerTime--;
            if (MicAnswerTime == 0) {
              MicWriteResponse(-3,0,NULL,0,-1);
              break;
            }
          }
          if (MicListenF != 0) {
            OSReport("Silence Error!!!!!!!!!!\n");
            OSSendMessage(&MicMessageQueue,(OSMessage)2,1);
            OSSleepThread(&MicThreadQueue);
            OSSendMessage(&MicMessageQueue,0,1);
            MicListenF = 0;
          }
          HuPrcVSleep();
        }
        if (queuedResponseCount == MicResponseNum) {
          releaseWaitFrames = 0;
          while (releaseWaitFrames < 60) {
            if (queuedResponseCount != MicResponseNum) {
              break;
            }
            HuPrcVSleep();
            releaseWaitFrames++;
          }
          if (releaseWaitFrames == 60) {
            MicWriteResponse(-1,0,NULL,0,-1);
          }
        }
        HuMCResponseGet2();
        break;
      }
      else {
        while (MicResponseNum == 0) {
          if (MicAnswerTime != 0) {
            MicAnswerTime--;
            if (MicAnswerTime == 0) {
              MicWriteResponse(-3,0,NULL,0,-1);
              break;
            }
          }
          HuPrcVSleep();
        }
        HuMCResponseGet2();
        break;
      }
    }
    if (MicAnswerTime != 0) {
      MicAnswerTime--;
      if (MicAnswerTime == 0) {
        MicWriteResponse(-3,0,NULL,0,-1);
        break;
      }
    }
    HuPrcVSleep();
  }
  MicProc = NULL;
  HuPrcEnd();
  for (;;) {
    HuPrcVSleep();
  }
}

/* When microphone support is enabled, replaces the current listener process and stores its context,
 * response callback, and pad number for continuous button-driven recognition. */
void HuMCListenerCreate(s16 contextId, MCResponseCallback responseCallback,
                        u8 padNo)

{
  s32 micMode;

  micMode = GwCommon.mic;
  if (micMode != 0) {
    MicAnswerCallbackUser = responseCallback;
    if (MicProc != 0) {
      HuPrcKill(MicProc);
    }
    MicProc = HuPrcCreate(MCListenerFunc,65000,MIC_CHOICE_PROCESS_STACK_SIZE,0);
    MicProc->property = (void *)(((u32)padNo << 16) | (u16)contextId);
  }
  return;
}

/* Queues a cancellation response, hides or removes pad choices, stops active continuous speech
 * recognition, and removes the listener process. */
void HuMCListenerKill(void)

{
  MicWriteResponse(-1,0,0,0,-1);
  HuMCResponseGet();
  if (HuMCSelWinCheck()) {
    HuMCSelWinKill();
  }
  if (MicProc != 0) {
    HuPrcKill(MicProc);
  }
  MicProc = 0;
  return;
}

/* Repeatedly listens while the microphone talk button is held. If no response is queued on
* release, waits up to 60 frames for one and then sleeps one additional frame before stopping.
* A pad R press starts choices but requests hiding on the following frame. Pending valid
* responses are forwarded to the callback. */
static void MCListenerFunc(void)
{
  HUPROCESS *listenerProcess;
  u32 packedContext;
  u8 padNo;
  u16 contextId;
  s16 queuedResponseCount;
  s16 releaseWaitFrames;

  listenerProcess = HuPrcCurrentGet();
  packedContext = (u32)listenerProcess->property;
  padNo = packedContext >> 16;
  contextId = packedContext;
  queuedResponseCount = 100;
  for (;;) {
    if (((HuMCMicSaveGet() == 1) && HuMCButtonGet()) ||
        (HuMCSelWinCheck() && (HuPadBtnDown[padNo] & PAD_TRIGGER_R))) {
      MCResponseCallback contextCallback;

      contextCallback = MicAnswerCallbackUser;
      HuMCContextCallbackSet(contextId,contextCallback);
      queuedResponseCount = MicResponseNum;
      if (HuMCMicSaveGet() == 1) {
        while (HuMCButtonGet()) {
          HuPrcVSleep();
        }
        if (queuedResponseCount == MicResponseNum) {
          for (releaseWaitFrames = 0; releaseWaitFrames < 60; releaseWaitFrames++) {
            if (queuedResponseCount != MicResponseNum) {
              break;
            }
            HuPrcVSleep();
          }
          HuPrcVSleep();
        }
      } else {
        HuPrcVSleep();
      }
      HuMCResponseGet();
    }
    if ((MicDoneF != 0) && MicAnswerCallbackUser) {
      MCResponseCallback resultCallback;

      resultCallback = MicAnswerCallbackUser;
      (*resultCallback)(HuMCCurResponseGet());
      MicDoneF = 0;
    }
    HuPrcVSleep();
  }
}

/* Runs while speech support is open: retries a lost microphone, reads talk-button transitions,
 * dispatches queued responses, and shows the status sprite only while recognition is running. */
static void MicUpdateFunc(void)
{
  /* previousButton and previousResponseCount have no initial values before their first
   * comparisons. */
  u32 previousButton;
  s16 previousResponseCount;
  MCResponseCallback responseCallback;

  MicDoneF = 0;
  for (;;) {
    do {
      HuPrcVSleep();
    } while (HuMCSelWinCheck() || (HuMCMicSaveGet() != 1));

    if ((MicBusyF != 0) && (HuMCMicSaveGet() == 1)) {
      {
        s32 mountResult;

        mountResult = -3;
        while ((WipeStatGet() != 0) || (Hu3DPauseF != 0)) {
          if ((mountResult = HuMCMount(1)) == 0) {
            break;
          }
          HuPrcVSleep();
        }
        if (mountResult != 0) {
          MCDeviceMesExec();
        }
        OSReport("Mount OK!\n");
      }
    }

    /* MATCH HACK */
    if (FALSE) {
      if (HuMCMount(1) != 0) {
        MCDeviceMesExec();
      }
    }

    /* Ignore the button-read result; a failed read leaves the previous cached mask in use. */
    MICGetButton(1,&MicButton);
    MicButton &= 0x10;
    MicButtonDown = MicButton & (previousButton ^ MicButton);
    previousButton = MicButton;
    if (MicAnswerCallback && (previousResponseCount != MicResponseNum)) {
      if (previousResponseCount < MicResponseNum) {
        responseCallback = MicAnswerCallback;
        (*responseCallback)(HuMCCurResponseGet());
        if (MicDoneF != 0) {
          MicDoneF = 0;
        }
      }
      previousResponseCount = MicResponseNum;
    }
    if (MicSprStat == 4) {
      OSReport("MIC Error: Engine(%x).\n",MicEngineError);
    }
    if (MicSprGrpId != -1) {
      if (MicSprStat == 1) {
        HuSprAttrReset(MicSprGrpId,0,HUSPR_ATTR_DISPOFF);
      } else {
        HuSprAttrSet(MicSprGrpId,0,HUSPR_ATTR_DISPOFF);
      }
    }
  }
}

/* Selects the session ID used by later context activation in microphone mode; IDs below four,
 * including -1 to skip session switching and -2 to restore the baseline session, are accepted. */
void HuMCSessionSet(short playerIndex)

{
  s32 micMode;

  micMode = GwCommon.mic;
  if ((micMode == 1) && (playerIndex < 4)) {
    MicSessionCur = playerIndex;
  }
  return;
}

/* Releases every saved player session, clears current and previous session IDs, and frees the
 * allocations tagged for player-session storage. */
void HuMCSessionClose(void)

{
    short playerIndex;

    for (playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (MicPlayerSession[playerIndex] != 0) {
            gsapi_EngineSessionDataFree(MicPlayerSession[playerIndex]);
    }
  }
  MicSessionCur = MicSessionPrev = -1;
    for (playerIndex = 0; playerIndex < 4; playerIndex++) {
        MicPlayerSession[playerIndex] = 0;
  }
  HuMemDirectFreeNum(0,MIC_SESSION_ALLOC_TAG);
  return;
}

/* In microphone mode, restores the baseline engine session before freeing this player's saved
 * session; both engine results are ignored. */
void HuMCSessionKill(short playerIndex)

{
  s32 micMode;

  micMode = GwCommon.mic;
  if ((micMode != 1) || (MicEngine == 0)) {
    return;
  }
  if (MicPlayerSession[playerIndex] != 0) {
    gsapi_EngineSessionDataImport(MicEngine,MicSessionDataP,0);
    gsapi_EngineSessionDataFree(MicPlayerSession[playerIndex]);
    MicPlayerSession[playerIndex] = 0;
  }
  return;
}

/* Searches backward for the latest successful response. Saves it for confirmation when
* at least two distinct first words occur among its first three candidate slots with nonzero
* scores and the first distinct word's signed score minus the second's is at most 1000.
* The score comparison does not use an absolute difference. */
s32 HuMCUnkResponseCheck(void)
{
  MCResponse_s *latestResponse;
  s32 scanIndex;
  s16 candidateWords[3];
  s16 candidateScores[3];
  s16 distinctWordCount;
  s32 knownWordIndex;

  MicUnkResponseBuf.entry[0].score =
      MicUnkResponseBuf.entry[1].score =
      MicUnkResponseBuf.entry[2].score = 0;
  for (scanIndex = MicResponseNum - 1; scanIndex >= 0; scanIndex--) {
    latestResponse = &MicResponseBuf[scanIndex];
    if (latestResponse->status == 0) {
      break;
    }
  }
  if (scanIndex == -1) {
    return 0;
  }
  if (latestResponse->entry[0].score == 0) {
    return 0;
  }

  scanIndex = distinctWordCount = 0;
  for (; scanIndex < 3; scanIndex++) {
    if (latestResponse->entry[scanIndex].score != 0) {
      for (knownWordIndex = 0; knownWordIndex < distinctWordCount; knownWordIndex++) {
        if (*latestResponse->entry[scanIndex].result == candidateWords[knownWordIndex]) {
          break;
        }
      }
      if (knownWordIndex == distinctWordCount) {
        candidateWords[distinctWordCount] = *latestResponse->entry[scanIndex].result;
        candidateScores[distinctWordCount] = latestResponse->entry[scanIndex].score;
        distinctWordCount++;
      }
    }
  }
  if (distinctWordCount <= 1) {
    return 0;
  }
  if ((candidateScores[0] - candidateScores[1]) <= 1000) {
    MicUnkResponseBuf = *latestResponse;
    return 1;
  }
  return 0;
}


/* Confirms up to three distinct words from the saved ambiguous response with successive yes/no
 *
 * prompts. If the yes/no context cannot be created, returns the first candidate without
 * confirmation. */
s32 HuMCNewResponseGet(s32 messageBase)
{
  MCResponse_s *savedResponse;
  HuVec2f windowSize;
  s16 candidateWords[3];
  s16 candidateScores[3];
  s16 distinctWordCount;
  s32 candidateIndex;
  s32 knownWordIndex;
  s32 confirmationChoice;
  s32 confirmationWindow;

  savedResponse = &MicUnkResponseBuf;
  if (savedResponse->entry[0].score == 0) {
    return -1;
  }
  if (MicYesNoCtxId == -1) {
    MicYesNoCtxId = HuMCContextCreate("/mic/ctx/mic_yesno");
    if (MicYesNoCtxId == -1) {
      return *savedResponse->entry[0].result;
    }
  }

  candidateIndex = distinctWordCount = 0;
  for (; candidateIndex < 3; candidateIndex++) {
    if (savedResponse->entry[candidateIndex].score != 0) {
      for (knownWordIndex = 0; knownWordIndex < distinctWordCount; knownWordIndex++) {
        if (*savedResponse->entry[candidateIndex].result == candidateWords[knownWordIndex]) {
          break;
        }
      }
      if (knownWordIndex == distinctWordCount) {
        candidateWords[distinctWordCount] = *savedResponse->entry[candidateIndex].result;
        candidateScores[distinctWordCount] = savedResponse->entry[candidateIndex].score;
        distinctWordCount++;
      }
    }
  }
  if (distinctWordCount <= 1) {
    MicUnkResponseWin();
    return -1;
  }

  for (candidateIndex = 0; candidateIndex < distinctWordCount; candidateIndex++) {
    HuWinInsertMesSizeGet(messageBase + candidateWords[candidateIndex],0);
    HuWinMesMaxSizeGet(1,&windowSize,MIC_RECOGNIZED_WORD_CONFIRM_MESSAGE);
    confirmationWindow = HuWinExCreateFrame(-10000.0f,200.0f,
                               (s16)windowSize.x,(s16)windowSize.y,-1,0);
    HuWinExOpen(confirmationWindow);
    HuWinMesSpeedSet(confirmationWindow,0);
    HuWinAttrSet(confirmationWindow,HUWIN_ATTR_ALIGN_CENTER);
    HuWinInsertMesSet(confirmationWindow,messageBase + candidateWords[candidateIndex],0);
    HuWinMesSet(confirmationWindow,MIC_RECOGNIZED_WORD_CONFIRM_MESSAGE);
    do {
      s32 yesNoContext = MicYesNoCtxId;
      HuMCSelWinContextSet(yesNoContext,NULL,0);
    } while (((confirmationChoice = HuMCSelWinChoiceGet()) != 0) && (confirmationChoice != 1));
    HuWinExClose(confirmationWindow);
    HuWinKill(confirmationWindow);
    if (confirmationChoice == 0) {
      break;
    }
  }
  if (candidateIndex == distinctWordCount) {
    MicUnkResponseWin();
    return -1;
  }
  return candidateWords[candidateIndex];
}

/* MP7 only: shows a short notice for three seconds when the recognized words could not be confirmed. */
static void MicUnkResponseWin(void)
{
  HuVec2f windowSize;
  s32 winId;

  HuWinMesMaxSizeGet(1, &windowSize, MIC_UNK_RESPONSE_MESSAGE);
  winId = HuWinExCreateFrame(-10000.0f, 200.0f, (s16)windowSize.x, (s16)windowSize.y, -1, 0);
  HuWinExOpen(winId);
  HuWinMesSpeedSet(winId, 0);
  HuWinAttrSet(winId, HUWIN_ATTR_ALIGN_CENTER);
  HuWinMesSet(winId, MIC_UNK_RESPONSE_MESSAGE);
  HuPrcSleep(180);
  HuWinExClose(winId);
  HuWinKill(winId);
}

/* During microphone context switching or shutdown, creates a baseline session if needed and
 * saves the previous player's engine session. Imports a saved selected-player session or, for
 * ID -2, the baseline; an unsaved player leaves the engine session unchanged. */
void HuMCSessionExportReset(void)

{
  int apiResult;
  s32 micMode;

  micMode = GwCommon.mic;
  if ((micMode != 1) || (MicSessionCur == -1)) {
    return;
  }
  {
    if ((MicSessionDataP == 0) &&
       (apiResult = gsapi_EngineSessionDataExport(MicEngine,&MicSessionDataP), apiResult != 0)) {
      OSReport("Reset Session Export >>>%x\n",apiResult);
    }
    if (MicSessionPrev >= 0) {
      gsapi_EngineSessionDataFree(MicPlayerSession[MicSessionPrev]);
      MicHeapNum = MIC_SESSION_ALLOC_TAG;
      apiResult = gsapi_EngineSessionDataExport(MicEngine,MicPlayerSession + MicSessionPrev);
      if (apiResult != 0) {
        OSReport("Session Export >>>%x:%x\n",apiResult,MicPlayerSession[MicSessionPrev]);
      }
      MicHeapNum = MIC_ALLOC_TAG;
    }
    MicSessionPrev = MicSessionCur;
    if (MicSessionCur == -2) {
      apiResult = gsapi_EngineSessionDataImport(MicEngine,MicSessionDataP,0);
      if (apiResult != 0) {
        OSReport("Session Import >>>%x:%x\n",apiResult,MicSessionDataP);
      }
    } else if ((MicPlayerSession[MicSessionCur] != 0) &&
               (apiResult =
                    gsapi_EngineSessionDataImport(MicEngine, MicPlayerSession[MicSessionCur], 0),
                apiResult != 0)) {
        OSReport("Session Import >>>%x\n", apiResult);
    }
    if (MicSessionCur >= 0) {
      PlayerSessionTimer[MicSessionCur] = 0;
    }
  }
  return;
}

/* Pauses gameplay and shows the device warning until an A-button retry mounts the microphone
 * (a running screen wipe ends the retry loop without mounting), then resumes continuous
 * recognition if needed. User and object pause are always cleared on exit; process, model-motion, and sprite pause stay set if the game was already paused. */
static void MCDeviceMesExec(void)
{
  char wasPaused;
  u8 pauseWasEnabled;
  ANIMDATA *alertAnimation;
  s32 padIndex;
  void *alertFile;
  HUSPR_GROUPID alertGroup;
  HUSPRID alertSprite;
  HUWINID warningWindow;
  s32 mountStatus;

  pauseWasEnabled = omSysPauseEnableFlag;
  wasPaused = omPauseChk();

  omUPauseFlag = 1;
  omSysPauseEnable(0);
  cancelWaitF = 1;
  omObjManPause(1);
  HuPrcAllPause(1);
  Hu3DPauseSet(1);
  HuSprPauseSet(1);
  HuPadRumbleAllStop();

  alertFile = HuAR_ARAMtoMRAMFileRead(MIC_DEVICE_ALERT_SPRITE_DATA_NUM,MIC_ALLOC_TAG,2);
  alertAnimation = HuSprAnimRead(alertFile);
  alertGroup = HuSprGrpCreate(1);
  alertSprite = HuSprCreate(alertAnimation,0,0);
  HuSprGrpMemberSet(alertGroup,0,alertSprite);
  HuSprTPLvlSet(alertGroup,0,0.9f);
  HuSprGrpPosSet(alertGroup,288.0f,240.0f);
  HuSprScaleSet(alertGroup,0,20.0f,20.0f);
  warningWindow = HuWinWarningCreate(-10000.0f,-10000.0f,412,120);
  HuWinPriSet(warningWindow,0);
  HuWinMesSpeedSet(warningWindow,0);
  HuWinWarningOpen(warningWindow);
  MicButton = MicButtonDown = 0;
  if (MicWrongDeviceF != 0) {
    mountStatus = -2;
  }
  else {
    mountStatus = -3;
  }

  while (mountStatus != 0) {
    if (mountStatus == -2) {
      HuWinMesSet(warningWindow,MIC_WRONG_DEVICE_MESSAGE);
    }
    else {
      HuWinMesSet(warningWindow,MIC_DEVICE_UNAVAILABLE_MESSAGE);
    }
    HuWinMesWait(warningWindow);
    for (;;) {
      for (padIndex = 0; padIndex < 4; padIndex++) {
        if (HuPadBtnDown[padIndex] & PAD_BUTTON_A) {
          break;
        }
      }
      if (padIndex != 4) {
        HuPrcVSleep();
        break;
      }
      if (WipeStatGet() != 0) {
        break;
      }
      HuPrcVSleep();
    }
    if (WipeStatGet() != 0) {
      break;
    }
    mountStatus = HuMCMount(1);
  }

  HuWinWarningClose(warningWindow);
  HuWinWarningKill(warningWindow);
  HuSprGrpKill(alertGroup);
  MICStart(1);
  if ((MicMode == 2) && (MicContextCurr >= 0)) {
    MicMode = 0;
    HuMCContextCallbackSet(MicContextCurr,MicAnswerCallback);
  }
  cancelWaitF = 0;
  omUPauseFlag = 0;
  omSysPauseEnable(pauseWasEnabled);
  omObjManPause(0);
  if (!wasPaused) {
    HuPrcAllPause(0);
    Hu3DPauseSet(0);
    HuSprPauseSet(0);
  }
}

/* Runs the speech engine's start, audio-processing, and stop states from queued commands.
 * Suspends for pad-answer mode, disabled microphone mode, or engine errors. A stop error suspends
 * before waking stop waiters, leaving them asleep until this thread resumes. */
static void *MicThreadFunc(void *threadArgument)

{
  OSMessage threadCommand;
  s32 micMode;

  for (;;) {
    if (OSReceiveMessage(&MicMessageQueue,&threadCommand,0)) {
      MicSprStat = (s32)threadCommand;
    }
    if (HuMCSelWinCheck() || (micMode = GwCommon.mic, micMode != 1)) {
      OSSuspendThread(&MicThread);
      continue;
    }
    if ((MicBusyF != 0) && (MicSprStat != 2)) {
      if (MicSprStat == 1) {
        MicSprStat = 2;
      }
      else {
        MicSprStat = 3;
      }
    }
    switch (MicSprStat) {
      case 0:
        MicEngineError = gsapi_EngineStart(MicEngine);
        if (MicEngineError < 0) {
          MicSprStat = 4;
          OSSuspendThread(&MicThread);
        }
        else {
          MicSprStat = 1;
        }
        continue;
      case 1:
        /* EngineRestart processes engine audio and pending restarts; its supplied argument is
         * unused. */
        gsapi_EngineRestart(0);
        OSSetThreadPriority(&MicThread,OS_PRIORITY_MAX);
        continue;
      case 2:
        MicEngineError = gsapi_EngineStop(MicEngine);
        if (MicEngineError < 0) {
          MicSprStat = 4;
          OSSuspendThread(&MicThread);
        }
        else {
          MicSprStat = 3;
        }
        OSWakeupThread(&MicThreadQueue);
        continue;
      case 3:
        OSSetThreadPriority(&MicThread,OS_PRIORITY_MAX);
        continue;
    }
  }
}

/* The five-millisecond pad-update alarm restores the speech thread's low priority; its arguments
 * are unused. */
static void MicThreadWakeup(OSAlarm *alarm, OSContext *context)

{
  OSSetThreadPriority(&MicThread,OS_PRIORITY_MAX);
  return;
}

/* Pad updates briefly raise the initialized microphone speech thread's priority and schedule a
 * five-millisecond alarm to lower it again. */
void HuMCPeriodicProc(void)

{
  s32 micMode;

  if ((MicInitF == 0) || (MicResponseBuf == 0) ||
      (micMode = GwCommon.mic, micMode != 1)) {
    return;
  }
  OSCreateAlarm(&MicAlarm);
  OSSetAlarm(&MicAlarm,(OSTime)OSMillisecondsToTicks(5),MicThreadWakeup);
  OSSetThreadPriority(&MicThread,MicThreadPrio);
  return;
}

/* Handles engine threshold, abnormal-signal and listening notifications, queuing failure responses
 * and tracking listening state. Repeated failures may discard the current player's saved session;
 * baseline-import and session-free results are ignored. */

static char *const MicNotifyError[] = {"BAD SNR", "OVERLOAD", "TOO QUIET", "NO SIGNAL", "GARBLED SOUND", "POOR MIC"};

static void MicNotifyCallBack(u32 callbackContext, s32 event,
                              u32 sample, u32 value)

{
  short thresholdSession;
  short abnormalSession;
  s32 thresholdMicMode;
  s32 abnormalMicMode;

  switch(event) {
  case 0:
    if (((value < 4000) && (MicSessionCur >= 0)) &&
       (PlayerSessionTimer[MicSessionCur]++ > 2)) {
      thresholdSession = MicSessionCur;
      thresholdMicMode = GwCommon.mic;
      if (((thresholdMicMode == 1) && (MicEngine != 0)) &&
         (MicPlayerSession[thresholdSession] != 0)) {
        gsapi_EngineSessionDataImport(MicEngine,MicSessionDataP,0);
        gsapi_EngineSessionDataFree(MicPlayerSession[thresholdSession]);
        MicPlayerSession[thresholdSession] = 0;
      }
      PlayerSessionTimer[MicSessionCur] = 0;
    }
  case 4:
    if (event == 0) {
      OSReport("threshold %d not reached\n",value);
      MicWriteResponse(MIC_THRESHOLD_MISSED_RESPONSE,0,0,0,MIC_RESPONSE_NO_RESULT);
    }
    else {
      if ((MicSessionCur >= 0) && (PlayerSessionTimer[MicSessionCur]++ > 2)) {
        abnormalSession = MicSessionCur;
        abnormalMicMode = GwCommon.mic;
        if ((abnormalMicMode == 1) &&
           ((MicEngine != 0 && (MicPlayerSession[abnormalSession] != 0)))) {
          gsapi_EngineSessionDataImport(MicEngine,MicSessionDataP,0);
          gsapi_EngineSessionDataFree(MicPlayerSession[abnormalSession]);
          MicPlayerSession[abnormalSession] = 0;
        }
        PlayerSessionTimer[MicSessionCur] = 0;
      }
      if (value == 1) {
        MicWriteResponse(MIC_ENGINE_CONDITION_RESPONSE,0,0,0,MIC_RESPONSE_NO_RESULT);
      }
      OSReport("Abnormal condition #%d %s at sample %d\n",value,
               MicNotifyError[value],sample);
    }
    break;
  case 7:
    OSReport("SPEECH DETECTED\n");
    break;
  case 2:
    OSReport("LISTENING\n");
    MicListenF = 0;
    break;
  case 3:
    OSReport("STOP LISTEN\n");
    MicListenF = 1;
    break;
  case 8:
    OSReport("SILENCE DETECTED\n");
  }
}

/* Called by the speech engine when a recognition result is ready. */

void MicResultCallBack(u32 callbackContext, u32 callbackData, MicResultNode_s *resultNode)

{
  MicResultExec(callbackContext,callbackData,resultNode);
  return;
}

/* Converts the engine's candidate list into the response queue for game modes. */

static void MicResultExec(u32 callbackContext, u32 callbackData,
                          MicResultNode_s *firstCandidate)

{
  MicResultNode_s *candidate;
  s16 *candidateWords;
  s16 candidateIndex;
  s16 wordIndex;
  char *wordName;
  MCResponseEntry_s candidates[10];

  candidate = firstCandidate;
  if (firstCandidate->count != 0) {
    for (candidate = firstCandidate, candidateIndex = 0; candidateIndex < 10; candidateIndex++) {
      if (!candidate || (candidate->count == 0)) {
        /* Missing candidates clear score and count only; their result pointer remains unset. */
        candidates[candidateIndex].score = 0;
        candidates[candidateIndex].count = 0;
        }
        else {
        if (((candidate->count + (-2)) + MicResultNum) >= MIC_RESULT_WORD_CAPACITY) {
          MicResultNum = 0;
        }
        candidateWords = &MicResultBuf[MicResultNum];
        /* Copy each candidate using the first candidate's word count, even when this candidate's
         * count differs; its reported count still comes from candidate. */
        for (wordIndex = 1; wordIndex < (firstCandidate->count - 1); wordIndex++) {
          MicResultBuf[MicResultNum++] = MicResultGet(candidate->result[wordIndex]);
          /* Ignore word-wordName lookup errors and log wordName even when the lookup leaves it
           * unassigned. */
          gsapi_EngineGetParam(MicEngine,candidate->result[wordIndex],&wordName);
          OSReport("%d:%d(%d),%s\n", candidateIndex, MicResultGet(candidate->result[wordIndex]),
                   candidate->score, wordName);
        }
        candidates[candidateIndex].score = candidate->score;
        candidates[candidateIndex].count = candidate->count - 2;
        candidates[candidateIndex].result = candidateWords;
        candidate = candidate->next;
      }
    }
MicWriteResponseBuf(0,candidates);
    if (MicSessionCur >= 0) {
      PlayerSessionTimer[MicSessionCur] = 0;
    }
    MicDoneF = 1;
  }
  else {
    MicWriteResponse(-2,0,NULL,0,-1);
  }
}

/* While converting speech candidates, maps an engine word offset through the current context's
 * cumulative word-index table; returns -1 when no range contains it. */
static s32 MicResultGet(s32 wordOffset)

{
  s32 wordCount;
  s32 wordLimit;
  s32 wordIndex;
  u16 *wordSizes;

  wordSizes = MicContextDataCurr->binData;
  wordCount = *wordSizes++;
  wordIndex = wordLimit = 0;
  for (; wordIndex < wordCount; wordSizes++, wordIndex++) {
    wordLimit += *wordSizes;
    if (wordLimit > wordOffset) {
      return wordIndex;
    }
  }
  return -1;
}

/* Queues a single speech, pad or cancellation response using the supplied result pointer.
 * Clears the other candidate scores but preserves their counts and pointers. The queue position
 * caps at 255; subsequent writes overwrite slot 255 without advancing it. */
static int MicWriteResponse(s16 responseType, s32 validResult, void *responseData,
                            u16 resultScore, s32 resultWord)

{
  short entryIndex;
  MCResponse_s *response;

  response = &MicResponseBuf[MicResponseNum];
  response->status = responseType;
  response->score = resultScore;
  response->count = validResult;
  response->result = responseData;
  response->word = resultWord;
  response->entry[0].score = resultScore;
  response->entry[0].count = validResult;
  response->entry[0].result = responseData;
  for (entryIndex = 1; entryIndex < 10; entryIndex++) {
    response->entry[entryIndex].score = 0;
  }
  MicResponseNum = MicResponseNum + 1;
  if (MicResponseNum >= MIC_RESPONSE_CAPACITY) {
    MicResponseNum = MIC_RESPONSE_CAPACITY - 1;
  }
  return MicResponseNum;
}

/* Queues ten speech candidates and derives the summary from the first, retaining their result
 * pointers. The queue position caps at 255; subsequent writes overwrite slot 255 without
 * advancing it. */
static s32 MicWriteResponseBuf(s16 responseType, MCResponseEntry_s *entries)


{
  short entryIndex;
  MCResponse_s *response;

  response = &MicResponseBuf[MicResponseNum];
  response->status = responseType;
  response->score = entries->score;
  response->count = entries->count;
  response->result = entries->result;
  response->word = (int)*entries->result;
  for (entryIndex = 0; entryIndex < 10; entryIndex++) {
    response->entry[entryIndex] =
        entries[entryIndex];
  }
  MicResponseNum = MicResponseNum + 1;
  if (MicResponseNum >= MIC_RESPONSE_CAPACITY) {
    MicResponseNum = MIC_RESPONSE_CAPACITY - 1;
  }
  return MicResponseNum;
}

/* Loads a recognition asset into storage tagged for microphone shutdown, then frees the DVD
 * read buffer. Flushes the newly allocated destination before copying the file into it. */
static void *MicFileRead(char *path)

{
  void *discBuffer;
  void *assetBuffer;

  discBuffer = HuDvdDataRead(path);
  assetBuffer = HuMemDirectMallocNum(0,DirDataSize,MIC_ALLOC_TAG);
  DCFlushRange(assetBuffer,DirDataSize + MIC_CACHE_LINE_LAST_BYTE & MIC_CACHE_LINE_ALIGN_MASK);
  memcpy(assetBuffer,discBuffer,DirDataSize);
  HuMemDirectFree(discBuffer);
  return assetBuffer;
}

/* While loading context files, copies the path up to its first dot and appends the requested
 * extension in a shared filename buffer; the next call overwrites that buffer. */
static char *MakeMicFilename(char *path, char *extension)

{
  char *sourceCursor;
  char *filenameCursor;

  sourceCursor = path;
  filenameCursor = MicFileName;
  while ((*sourceCursor != '\0') && (*sourceCursor != '.')) {
    *filenameCursor++ = *sourceCursor++;
  }
  sourceCursor = extension;
  while (*sourceCursor != '\0') {
    *filenameCursor++ = *sourceCursor++;
  }
  *filenameCursor = '\0';
  return MicFileName;
}

/* Prepares and activates a context for one-shot or continuous recognition, then saves and imports
 * player sessions. Parameter errors are logged without aborting; session processing also runs
 * when activation fails. Returns the activation result. */
static s32 MicContextActivate(s16 contextId)

{
  int apiResult;
  s32 activationResult;
  s32 micMode;

  activationResult = gsapi_ContextSetParam(MicContextData[contextId].context,5,10);
  if (activationResult != 0) {
    OSReport("NBEST Error %x\n",activationResult);
  }
  activationResult = gsapi_ContextActivate(MicEngine,MicContextData[contextId].context);
  micMode = GwCommon.mic;
  if ((micMode == 1) && (MicSessionCur != -1)) {
    if ((MicSessionDataP == 0) &&
       (apiResult = gsapi_EngineSessionDataExport(MicEngine,&MicSessionDataP), apiResult != 0)) {
      OSReport("Reset Session Export >>>%x\n",apiResult);
    }
    if (MicSessionPrev >= 0) {
      gsapi_EngineSessionDataFree(MicPlayerSession[MicSessionPrev]);
      MicHeapNum = MIC_SESSION_ALLOC_TAG;
      apiResult = gsapi_EngineSessionDataExport(MicEngine,MicPlayerSession + MicSessionPrev);
      if (apiResult != 0) {
        OSReport("Session Export >>>%x:%x\n",apiResult,MicPlayerSession[MicSessionPrev]);
      }
      MicHeapNum = MIC_ALLOC_TAG;
    }
    MicSessionPrev = MicSessionCur;
    if (MicSessionCur == -2) {
      apiResult = gsapi_EngineSessionDataImport(MicEngine,MicSessionDataP,0);
      if (apiResult != 0) {
        OSReport("Session Import >>>%x:%x\n",apiResult,MicSessionDataP);
      }
    } else if ((MicPlayerSession[MicSessionCur] != 0) &&
               (apiResult =
                    gsapi_EngineSessionDataImport(MicEngine, MicPlayerSession[MicSessionCur], 0),
                apiResult != 0)) {
        OSReport("Session Import >>>%x\n", apiResult);
    }
    if (MicSessionCur >= 0) {
        PlayerSessionTimer[MicSessionCur] = 0;
    }
  }
  return activationResult;
}

/* Speech-engine initialization receives a zero heap handle and success; no separate heap is
 * created. */
u32 heap_Open(u32 *heapHandle)

{
  *heapHandle = 0;
  return 0;
}

/* Speech-engine shutdown releases every heap-0 block in the current speech memory group and
 * reports success. */
u32 heap_Close(void)

{
  HuMemDirectFreeNum(0,MicHeapNum);
  return 0;
}

/* Speech-engine memory requests use the tail of heap 0 with the current speech group number;
 * the supplied heap handle is ignored. */
void *heap_Alloc(void *heapHandle, u32 byteCount)

{
  void *allocatedBlock;
  allocatedBlock = HuMemDirectTailMallocNum(0,byteCount,MicHeapNum);
  return allocatedBlock;
}

/* The speech engine requests zeroed storage here: count times size bytes, or NULL if no block
 * fits. Uses the current speech group in heap 0's tail and ignores the supplied heap handle. */
void *heap_Calloc(void *heapHandle, u32 elementCount, u32 elementSize)

{
  void *allocatedBlock;
  void *heapBlock;
  void *requestedBlock;
  void *block;

  allocatedBlock = HuMemDirectTailMallocNum(0,elementCount * elementSize,MicHeapNum);
  heapBlock = allocatedBlock;
  requestedBlock = heapBlock;
  block = requestedBlock;
  if (!block) {
    return 0;
  }
  memset(block,0,elementCount * elementSize);
  return block;
}

/* The speech engine resizes storage here in heap 0, ignoring the supplied heap handle. A NULL
 * pointer gets tail storage in the current group; an existing block keeps its group when moved. */
void *heap_Realloc(void *heapHandle, void *existingBlock, u32 byteCount)

{
  void *allocatedBlock;
  void *heapBlock;
  void *requestedBlock;
  void *block;

  if (existingBlock == 0) {
    allocatedBlock = HuMemDirectTailMallocNum(0,byteCount,MicHeapNum);
    heapBlock = allocatedBlock;
    requestedBlock = heapBlock;
    block = requestedBlock;
  }
  else {
    block = HuMemDirectRealloc(0,existingBlock,byteCount);
  }
  return block;
}

/* The speech engine releases the supplied memory block; the heap argument is ignored. */
void heap_Free(void *heapHandle, void *block)

{
  HuMemDirectFree(block);
  return;
}

/* Before volume queries, allocates and clears a 44,100-sample PCM history buffer and resets its
 * write position and microphone-driver sample index. */
void HuMCVolSampleCreate(void)

{
  MicVolBuf.sample = HuMemDirectMallocNum(0,MIC_VOLUME_SAMPLE_BUFFER_SIZE,MIC_ALLOC_TAG);
  memset(MicVolBuf.sample,0,MIC_VOLUME_SAMPLE_BUFFER_SIZE);
  MicVolBuf.sampleNo = 0;
  MicVolBuf.index = 0;
  return;
}

/* Updates PCM history from microphone channel 1 and scales the energy of the latest 1,024 samples
 * into a volume value. Inactive capture clears the history and returns -1. The result is clamped
 * only below zero, so it can exceed scale. */
s32 HuMCVolGet(s32 minDb,u32 scale)

{
  BOOL interruptsWereEnabled;
  s16 *sampleBuffer;
  s32 sampleIndex;
  s32 previousSampleIndex;
  s32 samplesToEnd;
  s32 samplesRead;
  s32 volume;
  u32 driverSampleIndex;
  s32 energySampleIndex;
  s32 sampleValue;
  f32 sampleEnergy;
  f32 levelDb;

  interruptsWereEnabled = OSDisableInterrupts();
  if (!MICIsActive(1)) {
    memset(MicVolBuf.sample,0,MIC_VOLUME_SAMPLE_BUFFER_SIZE);
    MicVolBuf.sampleNo = 0;
    MicVolBuf.index = 0;
    OSRestoreInterrupts(interruptsWereEnabled);
    return -1;
  }
  sampleBuffer = MicVolBuf.sample;
  sampleIndex = MicVolBuf.sampleNo;
  driverSampleIndex = MicVolBuf.index;
  previousSampleIndex = sampleIndex;
  samplesToEnd = MIC_VOLUME_SAMPLE_COUNT - sampleIndex;
  samplesRead = MICGetSamples(1,sampleBuffer + sampleIndex,driverSampleIndex,samplesToEnd);
  sampleIndex += samplesRead;
  driverSampleIndex = MICUpdateIndex(1,driverSampleIndex,samplesRead);
  if (sampleIndex >= MIC_VOLUME_SAMPLE_COUNT) {
    samplesRead = MICGetSamples(1,sampleBuffer,driverSampleIndex,previousSampleIndex);
    sampleIndex = samplesRead;
    driverSampleIndex = MICUpdateIndex(1,driverSampleIndex,samplesRead);
  }
  MicVolBuf.sampleNo = sampleIndex;
  MicVolBuf.index = driverSampleIndex;
  OSRestoreInterrupts(interruptsWereEnabled);

  sampleIndex--;
  if (sampleIndex < 0) {
    sampleIndex += MIC_VOLUME_SAMPLE_COUNT;
  }
  sampleEnergy = 0.0f;
  for (energySampleIndex = 0; energySampleIndex < MIC_VOLUME_ENERGY_SAMPLE_COUNT;
       energySampleIndex++) {
      sampleValue = sampleBuffer[sampleIndex];
      sampleEnergy += (f32) (sampleValue * sampleValue);
      sampleIndex--;
      if (sampleIndex < 0) {
          sampleIndex += MIC_VOLUME_SAMPLE_COUNT;
      }
  }
  if (sampleEnergy > 0.0f) {
    levelDb = (f32)(10.0 * log10((double)(sampleEnergy / 1.0995116e+12f)));
  }
  else {
    levelDb = -100.0f;
  }
  levelDb = (levelDb * (f32)scale) / (f32)-minDb;
  volume = (s32)levelDb;
  volume += scale;
  if (volume < 0) {
    volume = 0;
  }
  return volume;
}

/* MP7 only: sets the priority used when the pad update briefly boosts the speech thread. */
int HuMCThreadPriSet(s32 priority)
{
  if (priority >= 0 && priority <= 31) {
    MicThreadPrio = priority;
    return 1;
  }
  return 0;
}
