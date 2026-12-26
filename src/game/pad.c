/**
 * Controller input sampling, directional input conversion, and rumble control.
 *
 * Authored by Claude Sonnet 5.5 - Effort: Medium
 */
#include "dolphin.h"
#include "game/pad.h"

typedef struct PadRumble_s {
    s16 maxTime;   /* Cutoff for time; zero disables the pattern. */
    s16 offTime;   /* Phase at which the motor stops in each cycle. */
    s16 onTime;    /* Stopped ticks remaining in each cycle after offTime. */
    s16 time;      /* Elapsed ticks of the current pattern. */
    s16 numRumble; /* Initial callbacks to hold the motor on before the cycle. */
} RUMBLEDATA;

extern int HuDvdErrWait;
extern u32 GlobalCounter;
/* No msmSysRegularProc prototype: the original called it undeclared (implicit int return). */
void HuMCPeriodicProc(void);

static void PadReadVSync(u32 retraceCount);
static void PadADConv(s16 pad, PADStatus *status);

static u32 chanTbl[4] = {PAD_CHAN0_BIT, PAD_CHAN1_BIT, PAD_CHAN2_BIT, PAD_CHAN3_BIT};

static u32 GlobalCounterOld = -1;

static int padStatErrOld[4];
static RUMBLEDATA rumbleData[4];
float HuPadStkXf[4];
float HuPadStkYf[4];
float HuPadSubStkXf[4];
float HuPadSubStkYf[4];
float HuPadTrigLf[4];
float HuPadTrigRf[4];

u16 HuPadBtn[4];
u16 HuPadBtnDown[4];
u16 HuPadBtnRep[4];
s8 HuPadStkX[4];
s8 HuPadStkY[4];
s8 HuPadSubStkX[4];
s8 HuPadSubStkY[4];
u8 HuPadTrigL[4];
u8 HuPadTrigR[4];
u8 HuPadDStk[4];
u8 HuPadDStkDown[4];
u8 HuPadDStkRep[4];
s8 HuPadErr[4];
u16 _PadBtn[4];
u16 _PadBtnDown[4];
static u16 _PadRepCnt[4];
static s8 _PadStkX[4];
static s8 _PadStkY[4];
static s8 _PadSubStkX[4];
static s8 _PadSubStkY[4];
static u8 _PadTrigL[4];
static u8 _PadTrigR[4];
static u8 _PadDStk[4];
static u8 _PadDStkRep[4];
static u8 _PadDStkDown[4];
static u8 _PadDStkRepCnt[4];
static u8 _PadDStkRepOld[4];
static s8 _PadErr[4];
static u32 RumbleBit;
static s16 RumbleCounter;
u32 VCounter;
u16 HuPadBtnFilter;

void HuPadInit(void)
{
    int padIndex;
    BOOL interruptsEnabled;
    PADSetSpec(PAD_SPEC_5);
    PADInit();
    SISetSamplingRate(0);
    interruptsEnabled = OSDisableInterrupts();
    VISetPostRetraceCallback(PadReadVSync);
    OSRestoreInterrupts(interruptsEnabled);
    for (padIndex = 0; padIndex < 4; padIndex++) {
        padStatErrOld[padIndex] = PAD_ERR_NOT_READY;
    }
    VIWaitForRetrace();
    VIWaitForRetrace();
    HuPadRead();
    for (padIndex = 0; padIndex < 4; padIndex++) {
        if (_PadErr[padIndex] == PAD_ERR_NONE) {
            PADControlMotor(padIndex, PAD_MOTOR_STOP_HARD);
        }
        rumbleData[padIndex].maxTime = 0;
        _PadRepCnt[padIndex] = 0;
    }
    /* D-pad button bits are hidden from the public button arrays by default. */
    HuPadBtnFilter = (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_UP | PAD_BUTTON_DOWN);
}

void HuPadRead(void)
{
    s16 padIndex;
    for (padIndex = 0; padIndex < 4; padIndex++) {
        HuPadBtn[padIndex] = _PadBtn[padIndex] & ~HuPadBtnFilter;
        HuPadBtnDown[padIndex] = _PadBtnDown[padIndex] & ~HuPadBtnFilter;
        HuPadStkX[padIndex] = _PadStkX[padIndex];
        HuPadStkY[padIndex] = _PadStkY[padIndex];
        HuPadSubStkX[padIndex] = _PadSubStkX[padIndex];
        HuPadSubStkY[padIndex] = _PadSubStkY[padIndex];
        HuPadTrigL[padIndex] = _PadTrigL[padIndex];
        HuPadTrigR[padIndex] = _PadTrigR[padIndex];
        HuPadDStk[padIndex] = _PadDStk[padIndex];
        /* Note the swap: public Down receives Rep and public Rep receives Down. */
        HuPadDStkDown[padIndex] = _PadDStkRep[padIndex];
        HuPadDStkRep[padIndex] = _PadDStkDown[padIndex];
        HuPadErr[padIndex] = _PadErr[padIndex];
        _PadBtnDown[padIndex] = 0;
    }
}

static void PadReadVSync(u32 retraceCount)
{
    u32 channelsToReset;
    s16 padIndex;
    PADStatus padStatuses[4];
    if (!HuDvdErrWait) {
        RumbleBit = PADRead(padStatuses);
        PADClampCircle(padStatuses);
        channelsToReset = 0;
        if (GlobalCounterOld == GlobalCounter) {
            RumbleCounter++;
        } else {
            RumbleCounter = 0;
            GlobalCounterOld = GlobalCounter;
        }
        for (padIndex = 0; padIndex < 4; padIndex++) {
            PADStatus *padStatus = &padStatuses[padIndex];
            RUMBLEDATA *rumbleState = &rumbleData[padIndex];
            if (padStatErrOld[padIndex] && padStatus->err == PAD_ERR_NONE) {
                PADControlMotor(padIndex, PAD_MOTOR_STOP_HARD);
                rumbleState->maxTime = 0;
            }
            padStatErrOld[padIndex] = padStatus->err;
            if (padStatus->err != PAD_ERR_NONE) {
                _PadErr[padIndex] = padStatus->err;
                if (padStatus->err != PAD_ERR_TRANSFER && padStatus->err != PAD_ERR_NOT_READY) {
                    channelsToReset |= chanTbl[padIndex];
                }
                if (padStatus->err == PAD_ERR_TRANSFER) {
                    _PadErr[padIndex] = 0;
                    _PadBtnDown[padIndex] = _PadDStkDown[padIndex] = 0;
                    continue;
                }
                if (padStatus->err == PAD_ERR_NO_CONTROLLER && SIProbe(padIndex) == SI_GC_RECEIVER) {
                    _PadErr[padIndex] = 0;
                    channelsToReset |= chanTbl[padIndex];
                }
                // _PadBtn[padIndex] = _PadBtnDown[padIndex] = _PadStkX[padIndex] =
                //     _PadStkY[padIndex] = _PadSubStkX[padIndex] = _PadSubStkY[padIndex] =
                //         _PadTrigL[padIndex] = _PadTrigR[padIndex] = _PadDStkRep[padIndex] =
                //             _PadDStk[padIndex] = _PadDStkDown[padIndex] = HuPadBtnRep[padIndex] =
                //                 0;
                _PadBtnDown[padIndex] = _PadBtn[padIndex] = _PadStkX[padIndex] =
                    _PadStkY[padIndex] = _PadSubStkX[padIndex] = _PadSubStkY[padIndex] =
                        _PadTrigL[padIndex] = _PadTrigR[padIndex] = _PadDStkRep[padIndex] =
                            _PadDStk[padIndex] = _PadDStkDown[padIndex] = HuPadBtnRep[padIndex] =
                                0;
            } else {
                u16 buttons = padStatus->button & ~HuPadBtnFilter;
                if (padStatus->triggerL > 105.0) {
                    buttons |= 0x4000;
                }
                if (padStatus->triggerR > 105.0) {
                    buttons |= 0x2000;
                }
                if (buttons && _PadBtn[padIndex] == buttons) {
                    if (_PadRepCnt[padIndex] > 20) {
                        HuPadBtnRep[padIndex] = buttons;
                    } else {
                        if (RumbleCounter == 0) {
                            HuPadBtnRep[padIndex] = 0;
                        }
                        _PadRepCnt[padIndex]++;
                    }
                } else {
                    _PadRepCnt[padIndex] = 0;
                    HuPadBtnRep[padIndex] = buttons;
                }
                PadADConv(padIndex, padStatus);
                _PadBtnDown[padIndex] |= PADButtonDown(_PadBtn[padIndex], buttons);
                if (RumbleCounter == 0 || RumbleCounter > 3) {
                    _PadBtn[padIndex] = buttons;
                    _PadStkX[padIndex] = padStatus->stickX;
                    _PadStkY[padIndex] = padStatus->stickY;
                    _PadSubStkX[padIndex] = padStatus->substickX;
                    _PadSubStkY[padIndex] = padStatus->substickY;
                    _PadTrigL[padIndex] = padStatus->triggerL;
                    _PadTrigR[padIndex] = padStatus->triggerR;
                    RumbleCounter = 0;
                } else {
                    _PadBtn[padIndex] |= buttons;
                    _PadStkX[padIndex] |= padStatus->stickX;
                    _PadStkY[padIndex] |= padStatus->stickY;
                    _PadSubStkX[padIndex] |= padStatus->substickX;
                    _PadSubStkY[padIndex] |= padStatus->substickY;
                    _PadTrigL[padIndex] |= padStatus->triggerL;
                    _PadTrigR[padIndex] |= padStatus->triggerR;
                }
                HuPadStkXf[padIndex] = (float)_PadStkX[padIndex] * (1.0 / 56.0);
                HuPadStkYf[padIndex] = (float)_PadStkY[padIndex] * (1.0 / 56.0);
                HuPadSubStkXf[padIndex] = (float)_PadSubStkX[padIndex] * (1.0 / 44.0);
                HuPadSubStkYf[padIndex] = (float)_PadSubStkY[padIndex] * (1.0 / 44.0);
                HuPadSubStkXf[padIndex] = (float)_PadSubStkX[padIndex] * (1.0 / 44.0);
                HuPadTrigLf[padIndex] = (float)_PadTrigL[padIndex] * (1.0 / 150.0);
                HuPadTrigRf[padIndex] = (float)_PadTrigR[padIndex] * (1.0 / 150.0);
                _PadErr[padIndex] = padStatus->err;
                if (rumbleState->maxTime) {
                    if (rumbleState->time + 1 > rumbleState->maxTime) {
                        PADControlMotor(padIndex, PAD_MOTOR_STOP_HARD);
                        rumbleState->maxTime = 0;
                    } else {
                        if (rumbleState->numRumble) {
                            if (rumbleState->time == 0) {
                                PADControlMotor(padIndex, PAD_MOTOR_RUMBLE);
                            }
                            rumbleState->numRumble--;
                        } else {
                            s16 rumblePhase =
                                rumbleState->time % (rumbleState->offTime + rumbleState->onTime);
                            if (rumblePhase == 0) {
                                PADControlMotor(padIndex, PAD_MOTOR_RUMBLE);
                            } else if (rumblePhase == rumbleState->offTime) {
                                PADControlMotor(padIndex, PAD_MOTOR_STOP);
                            }
                        }
                        rumbleState->time++;
                    }
                }
            }
        }
        if (channelsToReset) {
            PADReset(channelsToReset);
        }
    }
    msmSysRegularProc();
    HuMCPeriodicProc();
    VCounter++;
}

static void PadADConv(s16 padIndex, PADStatus *padStatus)
{
    float combinedStickX, combinedStickY;
    float mainStickX, mainStickY;
    float subStickX, subStickY;
    float absStickX, absStickY;
    u8 previousDpad;
    s16 unusedZero, secondUnusedZero;
    unusedZero = 0;
    secondUnusedZero = 0;
    mainStickX = padStatus->stickX / 56.0f;
    mainStickY = padStatus->stickY / 56.0f;
    subStickX = padStatus->substickX / 44.0f;
    subStickY = padStatus->substickY / 44.0f;
    /* Per axis: average both sticks if both exceed 0.2, else main if it does, else sub. */
    if ((mainStickX * mainStickX) > (0.2f * 0.2f) && (subStickX * subStickX) > (0.2f * 0.2f)) {
        combinedStickX = (mainStickX + subStickX) / 2;
    } else if ((mainStickX * mainStickX) > (0.2f * 0.2f)) {
        combinedStickX = mainStickX;
    } else {
        combinedStickX = subStickX;
    }
    if ((mainStickY * mainStickY) > (0.2f * 0.2f) && (subStickY * subStickY) > (0.2f * 0.2f)) {
        combinedStickY = (mainStickY + subStickY) / 2;
    } else if ((mainStickY * mainStickY) > (0.2f * 0.2f)) {
        combinedStickY = mainStickY;
    } else {
        combinedStickY = subStickY;
    }
    absStickX = ((combinedStickX < 0) ? -combinedStickX : combinedStickX);
    absStickY = ((combinedStickY < 0) ? -combinedStickY : combinedStickY);
    previousDpad = _PadDStk[padIndex];
    _PadDStk[padIndex] = 0;
    if (absStickY > 0.3f) {
        if (combinedStickY > 0) {
            _PadDStk[padIndex] |= PAD_BUTTON_UP;
        } else {
            _PadDStk[padIndex] |= PAD_BUTTON_DOWN;
        }
    }
    if (absStickX > 0.4f) {
        if (combinedStickX < 0) {
            _PadDStk[padIndex] |= PAD_BUTTON_LEFT;
        } else {
            _PadDStk[padIndex] |= PAD_BUTTON_RIGHT;
        }
    }
    if (absStickX + absStickY < 0.3f) {
        _PadDStkRepOld[padIndex] = 0;
    }
    if (_PadDStkRepCnt[padIndex]) {
        _PadDStkRepCnt[padIndex]--;
        if (absStickX + absStickY < 0.3f) {
            _PadDStkRepCnt[padIndex] = 0;
        }
        if (RumbleCounter == 0) {
            _PadDStkRep[padIndex] = 0;
        }
    } else {
        _PadDStkRep[padIndex] = _PadDStk[padIndex];
        if (_PadDStkRep[padIndex]) {
            if (_PadDStkRepOld[padIndex] == _PadDStkRep[padIndex]) {
                _PadDStkRepCnt[padIndex] = 2;
            } else {
                _PadDStkRepCnt[padIndex] = 20;
            }
            _PadDStkRepOld[padIndex] = _PadDStkRep[padIndex];
        }
    }
    _PadDStkDown[padIndex] = _PadDStk[padIndex] & (_PadDStk[padIndex] ^ previousDpad);
}

u16 HuPadStkDirGet(s16 padIndex)
{
    float stickX = HuPadStkX[padIndex] / 56.0f;
    float stickY = HuPadStkY[padIndex] / 56.0f;
    float absStickX = ((stickX < 0) ? -stickX : stickX);
    float absStickY = ((stickY < 0) ? -stickY : stickY);
    u16 directionButtons;

    if (absStickY > 0.3f) {
        if (stickY > 0) {
            directionButtons = PAD_BUTTON_UP;
        } else {
            directionButtons = PAD_BUTTON_DOWN;
        }
    } else {
        directionButtons = 0;
    }
    if (absStickX > 0.4f) {
        if (stickX < 0) {
            directionButtons |= PAD_BUTTON_LEFT;
        } else {
            directionButtons |= PAD_BUTTON_RIGHT;
        }
    }
    return directionButtons;
}

u16 HuPadSubStkDirGet(s16 padIndex)
{
    float stickX = HuPadSubStkX[padIndex] / 44.0f;
    float stickY = HuPadSubStkY[padIndex] / 44.0f;
    float absStickX = ((stickX < 0) ? -stickX : stickX);
    float absStickY = ((stickY < 0) ? -stickY : stickY);
    u16 directionButtons;

    if (absStickY > 0.3f) {
        if (stickY > 0) {
            directionButtons = PAD_BUTTON_UP;
        } else {
            directionButtons = PAD_BUTTON_DOWN;
        }
    } else {
        directionButtons = 0;
    }
    if (absStickX > 0.4f) {
        if (stickX < 0) {
            directionButtons |= PAD_BUTTON_LEFT;
        } else {
            directionButtons |= PAD_BUTTON_RIGHT;
        }
    }
    return directionButtons;
}

void HuPadRumbleSet(
    s16 padIndex,
    s16 maxTime,
    s16 offTime,
    s16 onTime
)
{
    RUMBLEDATA *rumbleState = &rumbleData[padIndex];
    if (_PadErr[padIndex] == PAD_ERR_NONE) {
        rumbleState->maxTime = maxTime;
        rumbleState->offTime = offTime;
        rumbleState->onTime = onTime;
        rumbleState->time = 0;
        rumbleState->numRumble = 3;
    }
}

void HuPadRumbleStop(s16 padIndex)
{
    RUMBLEDATA *rumbleState = &rumbleData[padIndex];
    if (_PadErr[padIndex] == PAD_ERR_NONE) {
        rumbleState->maxTime = 0;
        PADControlMotor(padIndex, PAD_MOTOR_STOP_HARD);
    }
}

void HuPadRumbleAllStop(void)
{
    int padIndex;
    for (padIndex = 0; padIndex < 4; padIndex++) {
        rumbleData[padIndex].maxTime = 0;
        if (_PadErr[padIndex] == PAD_ERR_NONE) {
            PADControlMotor(padIndex, PAD_MOTOR_STOP_HARD);
        }
    }
}

s16 HuPadStatGet(s16 padIndex)
{
    return _PadErr[padIndex];
}

u32 HuPadRumbleGet(void)
{
    return RumbleBit;
}
