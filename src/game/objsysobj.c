/* Camera view control and system pause handling for the object manager. Ported from the MP6
 * decomp (iirg4x/marioparty6, CC0) and checked against MP7 GP7E01. Authored by Claude Sonnet 5.5 */
#include "dolphin.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/hu3d.h"
#include "game/sprite.h"
#include "game/process.h"
#include "game/audio.h"
#include "game/mgdata.h"
#include "game/gamemes.h"

#define M_PI 3.141592653589793
double sin(double x);
double cos(double x);

/* No prototype in scope for WipeCheckEnd and omPadDisableChk (implicit int), as in the original: wipe.h was not included (WipeCheckEnd is u8 there,
 * the target tests the result as int) and omPadDisableChk (s16 in objsub.c) is used as int. */

#define SYSKEY_PAD_NONE 0xFFFF
#define SYSKEY_ATTR_PAUSEON (1 << 0)
#define SYSKEY_ATTR_PAUSE (1 << 7)
#define SYSKEY_ATTR_UPAUSE (1 << 8)
#define SYSKEY_ATTR_PAUSEKEY (1 << 9)

#define CAMERA_ATTR_NONE 0
#define CAMERA_ATTR_SINGLE (1 << 0)
#define CAMERA_SINGLE_SELECT 0x10000

typedef struct CameraViewWork_s {
    s16 cameraNo; /* Camera index while a transition runs; -1 when idle. */
    s16 attributes; /* CAMERA_ATTR_SINGLE selects the single-camera globals. */
    s16 interpolationType; /* Easing mode used for the per-frame weight. */
    Vec centerTarget;
    Vec rotationTarget;
    float zoomTarget;
    u32 durationFrames;
    HUPROCESS *process;
} CAMERA_VIEW_WORK;

/* Definitions are in reverse address order. */
float CZoom;
s16 omDBGMenuButton;

static CAMERA_VIEW_WORK cameraViewWork[16];
float CZoomM[16];
Vec CenterM[16];
Vec CRotM[16];
Vec Center;
Vec CRot;

static void CameraMoveProc(void);

/* Applies the single camera each frame. */
void omOutView(OMOBJ *object)
{
    Vec cameraPos;
    Vec cameraTarget;
    Vec cameraUp;
    Vec rotatedUp;
    Vec viewDir;
    float rotX = CRot.x;
    float rotY = CRot.y;
    float rotZ = CRot.z;
    cameraPos.x = Center.x + (CZoom * (sin(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0)));
    cameraPos.y = Center.y + (CZoom * -sin(M_PI * rotX / 180.0));
    cameraPos.z = Center.z + (CZoom * (cos(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0)));
    cameraTarget.x = Center.x;
    cameraTarget.y = Center.y;
    cameraTarget.z = Center.z;
    rotatedUp.x = sin(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
    rotatedUp.y = cos(M_PI * rotX / 180.0);
    rotatedUp.z = cos(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
    VECSubtract(&cameraPos, &cameraTarget, &viewDir);
    if (viewDir.x == 0.0 && viewDir.y == 0.0 && viewDir.z == 0.0) {
        viewDir.z = 1;
    }
    VECNormalize(&viewDir, &viewDir);
    /* Rodrigues' rotation of the elevation-derived up vector around the view direction by rotZ. */
    cameraUp.x = (rotatedUp.x * ((viewDir.x * viewDir.x)
                     + ((1.0f - (viewDir.x * viewDir.x)) * cos(M_PI * rotZ / 180.0))))
        + (rotatedUp.y * (((viewDir.x * viewDir.y) * (1.0 - cos(M_PI * rotZ / 180.0)))
              - (viewDir.z * sin(M_PI * rotZ / 180.0))))
        + (rotatedUp.z * (((viewDir.x * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
              + (viewDir.y * sin(M_PI * rotZ / 180.0))));
    cameraUp.y = (rotatedUp.y * ((viewDir.y * viewDir.y)
                     + ((1.0f - (viewDir.y * viewDir.y)) * cos(M_PI * rotZ / 180.0))))
        + (rotatedUp.x * (((viewDir.x * viewDir.y) * (1.0 - cos(M_PI * rotZ / 180.0)))
              + (viewDir.z * sin(M_PI * rotZ / 180.0))))
        + (rotatedUp.z * (((viewDir.y * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
              - (viewDir.x * sin(M_PI * rotZ / 180.0))));
    cameraUp.z = (rotatedUp.z * ((viewDir.z * viewDir.z)
                     + ((1.0f - (viewDir.z * viewDir.z)) * cos(M_PI * rotZ / 180.0))))
        + ((rotatedUp.x * (((viewDir.x * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
               - (viewDir.y * sin(M_PI * rotZ / 180.0))))
            + (rotatedUp.y * (((viewDir.y * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
                  + (viewDir.x * sin(M_PI * rotZ / 180.0)))));
    VECNormalize(&cameraUp, &cameraUp);
    Hu3DCameraPosSet(1, cameraPos.x, cameraPos.y, cameraPos.z, cameraUp.x, cameraUp.y,
        cameraUp.z, cameraTarget.x, cameraTarget.y, cameraTarget.z);
}

/* Applies each configured camera every frame (object work[0] holds the camera count). */
void omOutViewMulti(OMOBJ *object)
{
    u8 cameraIndex;
    for (cameraIndex = 0; cameraIndex < object->work[0]; cameraIndex++) {
        Vec cameraPos;
        Vec cameraTarget;
        Vec cameraUp;
        Vec rotatedUp;
        Vec viewDir;
        float rotX = CRotM[cameraIndex].x;
        float rotY = CRotM[cameraIndex].y;
        float rotZ = CRotM[cameraIndex].z;
        cameraPos.x = CenterM[cameraIndex].x
            + (CZoomM[cameraIndex] * (sin(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0)));
        cameraPos.y = CenterM[cameraIndex].y + (CZoomM[cameraIndex] * -sin(M_PI * rotX / 180.0));
        cameraPos.z = CenterM[cameraIndex].z
            + (CZoomM[cameraIndex] * (cos(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0)));
        cameraTarget.x = CenterM[cameraIndex].x;
        cameraTarget.y = CenterM[cameraIndex].y;
        cameraTarget.z = CenterM[cameraIndex].z;
        cameraUp.x = sin(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
        cameraUp.y = cos(M_PI * rotX / 180.0);
        cameraUp.z = cos(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
        rotatedUp.x = sin(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
        rotatedUp.y = cos(M_PI * rotX / 180.0);
        rotatedUp.z = cos(M_PI * rotY / 180.0) * sin(M_PI * rotX / 180.0);
        VECSubtract(&cameraPos, &cameraTarget, &viewDir);
        VECNormalize(&viewDir, &viewDir);
        cameraUp.x = (rotatedUp.x * ((viewDir.x * viewDir.x)
                         + ((1.0f - (viewDir.x * viewDir.x)) * cos(M_PI * rotZ / 180.0))))
            + (rotatedUp.y * (((viewDir.x * viewDir.y) * (1.0 - cos(M_PI * rotZ / 180.0)))
                  - (viewDir.z * sin(M_PI * rotZ / 180.0))))
            + (rotatedUp.z * (((viewDir.x * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
                  + (viewDir.y * sin(M_PI * rotZ / 180.0))));
        cameraUp.y = (rotatedUp.y * ((viewDir.y * viewDir.y)
                         + ((1.0f - (viewDir.y * viewDir.y)) * cos(M_PI * rotZ / 180.0))))
            + (rotatedUp.x * (((viewDir.x * viewDir.y) * (1.0 - cos(M_PI * rotZ / 180.0)))
                  + (viewDir.z * sin(M_PI * rotZ / 180.0))))
            + (rotatedUp.z * (((viewDir.y * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
                  - (viewDir.x * sin(M_PI * rotZ / 180.0))));
        cameraUp.z = (rotatedUp.z * ((viewDir.z * viewDir.z)
                         + ((1.0f - (viewDir.z * viewDir.z)) * cos(M_PI * rotZ / 180.0))))
            + ((rotatedUp.x * (((viewDir.x * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
                   - (viewDir.y * sin(M_PI * rotZ / 180.0))))
                + (rotatedUp.y * (((viewDir.y * viewDir.z) * (1.0 - cos(M_PI * rotZ / 180.0)))
                      + (viewDir.x * sin(M_PI * rotZ / 180.0)))));
        VECNormalize(&cameraUp, &cameraUp);
        Hu3DCameraPosSetV(1 << cameraIndex, &cameraPos, &cameraUp, &cameraTarget);
    }
}

void omDBGSystemKeyCheckSetup(OMOBJMAN *objman)
{
}

/* Installs the per-frame system pause check object. */
void omSystemKeyCheckSetup(OMOBJMAN *objman)
{
    OMOBJ *systemKeyObj = omAddObjEx(objman, 32731, 0, 0, -1, omSystemKeyCheck);
    omDBGSysKeyObj = systemKeyObj;
    omSetStatBit(systemKeyObj, (1 << 5) | (1 << 7));
    systemKeyObj->work[0] = 0;
    systemKeyObj->work[1] = 0;
    systemKeyObj->work[2] = 0;
}

/* Runs each frame to pause or resume game, process, 3D, sprite, and audio updates. */
void omSystemKeyCheck(OMOBJ *systemKeyObj)
{
    if (!omSysPauseEnableFlag) {
        return;
    }
    if (systemKeyObj->work[0] & SYSKEY_ATTR_PAUSEON) {
        u32 padNo = systemKeyObj->work[1];
        if (padNo != SYSKEY_PAD_NONE) {
            if (omPadDisableChk(padNo) == 0 && (HuPadBtnDown[padNo] & PAD_BUTTON_START)) {
                systemKeyObj->work[0] |= SYSKEY_ATTR_PAUSEKEY;
            }
        }
        if (systemKeyObj->work[0] & SYSKEY_ATTR_PAUSEKEY) {
            if (MgNoGet(omcurovl) != -1) {
                GMesPauseCancel();
            } else {
                systemKeyObj->work[0] |= SYSKEY_ATTR_UPAUSE;
            }
        }
        if (systemKeyObj->work[0] & SYSKEY_ATTR_UPAUSE) {
            systemKeyObj->work[0] &= ~(SYSKEY_ATTR_UPAUSE | SYSKEY_ATTR_PAUSEKEY | SYSKEY_ATTR_PAUSEON);
            omAllPause(FALSE);
            HuPrcAllPause(FALSE);
            Hu3DPauseSet(FALSE);
            HuSprPauseSet(FALSE);
            HuAudFXPauseAll(FALSE);
            HuAudSeqPauseAll(FALSE);
            HuAudSStreamPauseAll(FALSE);
        }
    } else {
        s16 pauseRequested = FALSE;
        s32 padNo;
        /* No pause input during wipes, with no overlay, or while exit is pending. */
        if (WipeCheckEnd() || omCurrentOvlGet() == -1 || omSysExitReq) {
            return;
        }
        if (!WipeStatGet()) {
            for (padNo = 0; padNo < 4; padNo++) {
                if (!omPadDisableChk(padNo) && (HuPadBtnDown[padNo] & PAD_BUTTON_START)) {
                    pauseRequested = TRUE;
                    break;
                }
            }
        }
        if (systemKeyObj->work[0] & SYSKEY_ATTR_PAUSE) {
            systemKeyObj->work[0] &= ~SYSKEY_ATTR_PAUSE;
            pauseRequested = TRUE;
            /* Scripted pauses have no controller whose Start press can resume them. */
            padNo = SYSKEY_PAD_NONE;
        }
        if (pauseRequested) {
            systemKeyObj->work[0] |= SYSKEY_ATTR_PAUSEON;
            systemKeyObj->work[1] = padNo;
            omAllPause(TRUE);
            HuPrcAllPause(TRUE);
            Hu3DPauseSet(TRUE);
            HuSprPauseSet(TRUE);
            HuAudFXPauseAll(TRUE);
            HuAudSeqPauseAll(TRUE);
            HuAudSStreamPauseAll(TRUE);
            if (MgNoGet(omcurovl) != -1) {
                GMesPauseCreate();
            }
            HuPadRumbleAllStop();
        }
    }
}

/* Enables or disables Start-button and scripted pause handling. */
void omSysPauseEnable(u8 enableFlag)
{
    omSysPauseEnableFlag = enableFlag;
}

/* Queues a pause (TRUE) or resume (FALSE) request for the system key object. */
void omSysPauseCtrl(s16 pauseFlag)
{
    if (!omDBGSysKeyObj) {
        return;
    }
    omDBGSysKeyObj->work[0] &= ~(SYSKEY_ATTR_PAUSE | SYSKEY_ATTR_UPAUSE);
    if (pauseFlag) {
        omDBGSysKeyObj->work[0] |= SYSKEY_ATTR_PAUSE;
    } else {
        omDBGSysKeyObj->work[0] |= SYSKEY_ATTR_UPAUSE;
    }
}

/* Marks every camera transition slot idle. */
void omCameraViewInit(void)
{
    s16 cameraIndex;
    for (cameraIndex = 0; cameraIndex < 16; cameraIndex++) {
        cameraViewWork[cameraIndex].cameraNo = -1;
    }
}

/* Sets values immediately for each selected camera and cancels its running transition. */
void omCameraViewSetMulti(s16 cameraBits, OMCAMERAVIEW *view)
{
    s16 cameraIndex;
    s16 cameraBit;
    for (cameraIndex = 0, cameraBit = 1; cameraIndex < 16; cameraIndex++, cameraBit <<= 1) {
        if (cameraBits & cameraBit) {
            CRotM[cameraIndex] = view->rot;
            CenterM[cameraIndex] = view->center;
            CZoomM[cameraIndex] = view->zoom;
            if (cameraViewWork[cameraIndex].cameraNo != -1) {
                HuPrcKill(cameraViewWork[cameraIndex].process);
            }
        }
    }
}

/* Sets the single camera immediately and cancels its running transition. */
void omCameraViewSet(OMCAMERAVIEW *view)
{
    CRot = view->rot;
    Center = view->center;
    CZoom = view->zoom;
    if (cameraViewWork[0].cameraNo != -1) {
        HuPrcKill(cameraViewWork[0].process);
    }
}

/* Starts or replaces a child-process transition for each selected camera; returns the count. */
s16 omCameraViewMoveMulti(u32 cameraSelection, OMCAMERAVIEW *view, s32 durationFrames,
    s16 interpolationType)
{
    s16 cameraMask;
    s16 cameraBit;
    s16 cameraCount;
    s16 cameraIndex;
    if (cameraSelection == CAMERA_SINGLE_SELECT) {
        cameraMask = 1;
    } else {
        cameraMask = cameraSelection;
    }
    for (cameraIndex = cameraCount = 0, cameraBit = 1; cameraIndex < 16;
         cameraIndex++, cameraBit <<= 1) {
        if (cameraMask & cameraBit) {
            CAMERA_VIEW_WORK *viewWork = &cameraViewWork[cameraIndex];
            HUPROCESS *cameraProcess;
            if (cameraViewWork[cameraIndex].cameraNo != -1) {
                HuPrcKill(viewWork->process);
            }
            cameraProcess = HuPrcChildCreate(CameraMoveProc, 100, 4096, 0, HuPrcCurrentGet());
            cameraProcess->property = (void *)cameraIndex;
            viewWork->process = cameraProcess;
            viewWork->cameraNo = cameraIndex;
            if (cameraSelection == CAMERA_SINGLE_SELECT) {
                viewWork->attributes = CAMERA_ATTR_SINGLE;
            } else {
                viewWork->attributes = CAMERA_ATTR_NONE;
            }
            viewWork->centerTarget = view->center;
            viewWork->rotationTarget = view->rot;
            viewWork->zoomTarget = view->zoom;
            viewWork->durationFrames = durationFrames;
            viewWork->interpolationType = interpolationType;
            cameraCount++;
        }
    }
    return cameraCount;
}

/* Starts a transition on the single camera. */
s16 omCameraViewMove(OMCAMERAVIEW *view, s32 durationFrames, s16 interpolationType)
{
    return omCameraViewMoveMulti(CAMERA_SINGLE_SELECT, view, durationFrames, interpolationType);
}

/* Starts the default smooth transition on each selected camera. */
s16 omCameraViewMoveSimpleMulti(u32 cameraSelection, OMCAMERAVIEW *view, s32 durationFrames)
{
    return omCameraViewMoveMulti(cameraSelection, view, durationFrames, 0);
}

/* Starts the default smooth transition on the single camera. */
s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 durationFrames)
{
    return omCameraViewMove(view, durationFrames, 0);
}

/* Returns FALSE if any selected camera slot is marked as transitioning. */
BOOL omCameraViewCheck(u32 cameraBits)
{
    s16 cameraIndex;
    s16 cameraBit;
    s16 movingCameraCount;
    for (cameraIndex = movingCameraCount = 0, cameraBit = 1; cameraIndex < 16;
         cameraIndex++, cameraBit <<= 1) {
        if (cameraBits & cameraBit) {
            if (cameraViewWork[cameraIndex].cameraNo != -1) {
                movingCameraCount++;
            }
        }
    }
    if (movingCameraCount != 0) {
        return FALSE;
    } else {
        return TRUE;
    }
}

/* Child process of omCameraViewMoveMulti; interpolates one camera once per video frame. */
static void CameraMoveProc(void)
{
    HUPROCESS *cameraProcess = HuPrcCurrentGet();
    s16 cameraIndex = (s16)cameraProcess->property;
    CAMERA_VIEW_WORK *viewWork = &cameraViewWork[cameraIndex];
    u32 frame;
    float angle;
    float weight;
    float zoomStart;
    float zoomFrame;
    Vec centerStart;
    Vec rotationStart;
    Vec centerFrame;
    Vec rotationFrame;
    Vec rotationDelta;

    if (viewWork->attributes & CAMERA_ATTR_SINGLE) {
        rotationStart = CRot;
        centerStart = Center;
        zoomStart = CZoom;
    } else {
        rotationStart = CRotM[cameraIndex];
        centerStart = CenterM[cameraIndex];
        zoomStart = CZoomM[cameraIndex];
    }
    /* Wrap each rotation delta so the camera takes the shorter path around the circle. */
    angle = viewWork->rotationTarget.x - rotationStart.x;
    if (((angle < 0) ? -angle : angle) > 180.0f) {
        if (viewWork->rotationTarget.x < rotationStart.x) {
            rotationDelta.x = 360 + angle;
        } else {
            rotationDelta.x = angle - 360;
        }
    } else {
        rotationDelta.x = angle;
    }
    angle = viewWork->rotationTarget.y - rotationStart.y;
    if (((angle < 0) ? -angle : angle) > 180.0f) {
        if (viewWork->rotationTarget.y < rotationStart.y) {
            rotationDelta.y = 360 + angle;
        } else {
            rotationDelta.y = angle - 360;
        }
    } else {
        rotationDelta.y = angle;
    }
    angle = viewWork->rotationTarget.z - rotationStart.z;
    if (((angle < 0) ? -angle : angle) > 180.0f) {
        if (viewWork->rotationTarget.z < rotationStart.z) {
            rotationDelta.z = 360 + angle;
        } else {
            rotationDelta.z = angle - 360;
        }
    } else {
        rotationDelta.z = angle;
    }
    for (frame = 1; frame <= viewWork->durationFrames; frame++) {
        /* Type 0: sine-of-sine; 1: cosine; 2: linear; other: cosine ease-in then sine-of-sine. */
        if (viewWork->interpolationType == 0) {
            angle = sin(M_PI * (90.0f * ((float)frame / (float)viewWork->durationFrames)) / 180.0);
            weight = sin(M_PI * (90.0f * angle) / 180.0);
        } else if (viewWork->interpolationType == 1) {
            weight = 1 - cos(M_PI * (90.0f * ((float)frame / (float)viewWork->durationFrames)) / 180.0);
        } else if (viewWork->interpolationType == 2) {
            weight = (float)frame / (float)viewWork->durationFrames;
        } else if (viewWork->durationFrames / 2 > frame) {
            angle = (float)frame / (float)(viewWork->durationFrames / 2.0);
            weight = 0.5 * (1 - cos(M_PI * (90.0f * angle) / 180.0));
        } else {
            angle = (float)(frame - (viewWork->durationFrames / 2))
                / (float)(viewWork->durationFrames / 2.0);
            weight = 0.5 + (0.5 * sin(M_PI * (90.0 * sin(M_PI * (90.0f * angle) / 180.0)) / 180.0));
        }
        zoomFrame = zoomStart + (weight * (viewWork->zoomTarget - zoomStart));
        rotationFrame.x = rotationStart.x + (weight * rotationDelta.x);
        rotationFrame.y = rotationStart.y + (weight * rotationDelta.y);
        rotationFrame.z = rotationStart.z + (weight * rotationDelta.z);
        centerFrame.x = centerStart.x + (weight * (viewWork->centerTarget.x - centerStart.x));
        centerFrame.y = centerStart.y + (weight * (viewWork->centerTarget.y - centerStart.y));
        centerFrame.z = centerStart.z + (weight * (viewWork->centerTarget.z - centerStart.z));
        if (viewWork->attributes & CAMERA_ATTR_SINGLE) {
            CZoom = zoomFrame;
            CRot = rotationFrame;
            Center = centerFrame;
        } else {
            CZoomM[cameraIndex] = zoomFrame;
            CRotM[cameraIndex] = rotationFrame;
            CenterM[cameraIndex] = centerFrame;
        }
        HuPrcVSleep();
    }
    viewWork->cameraNo = -1;
    HuPrcEnd();
}
