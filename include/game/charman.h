#ifndef _GAME_CHARMAN_H
#define _GAME_CHARMAN_H

#include "dolphin.h"
#include "game/hu3d.h"
#include "game/armem.h"


void CharInit(void);
AMEM_PTR CharMotionAMemPGet(s16 charNo);
void CharMotionInit(s16 charNo);
void CharMotionInitAsync(s16 charNo);
void CharMotionClose(s16 charNo);
void CharDataClose(s16 charNo);
void CharClose(s16 charNo);
HU3D_MODELID CharModelCreate(s16 charNo, s16 model);

HU3D_MOTIONID CharMotionCreate(s16 charNo, unsigned int dataNum);
void CharMotionNoSet(s16 charNo, HU3D_MOTIONID motId, unsigned int motNo);
void CharMotionKill(s16 charNo, unsigned int motId);
void CharMotionDataClose(s16 charNo);
void CharModelDataClose(s16 charNo);
void CharModelKill(s16 charNo);
void CharMotionSet(s16 charNo, HU3D_MOTIONID motId);

char **CharModelEyeBmpGet(s16 charNo, s16 model);
char *CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);

void CharMotionTimeSet(s16 charNo, float time);
float CharMotionTimeGet(s16 charNo);
float CharMotionMaxTimeGet(s16 charNo);
BOOL CharMotionEndCheck(s16 charNo);
HU3D_MOTIONID CharMotionShiftIDGet(s16 charNo);
void CharMotionShiftSet(s16 charNo, HU3D_MOTIONID motId, float start, float end, u32 attr);
float CharMotionShiftTimeGet(s16 charNo);
void CharMotionSpeedSet(s16 charNo, float speed);
void CharMotionStartEndSet(s16 charNo, float start, float end);
void CharModelAttrSet(s16 charNo, u32 attr);
void CharModelAttrReset(s16 charNo, u32 attr);
float CharModelHeightGet(s16 charNo);
HU3D_MODELID CharModelMotListCreate(s16 charNo, s16 model, u32 *motDataNum,
    HU3D_MOTIONID *motId);
s32 CharModelTimingHookNoGet(s16 charNo);
void CharModelHookDustCreate(s16 charNo, char *objName);
void CharEffectSmokeCreate(s16 cameraBit, HuVecF *pos);
void CharEffectCoinGlowCreate(s16 cameraBit, HuVecF *pos);
void CharModelHitCreate(s16 charNo);
void CharEffectHitCreate(s16 cameraBit, HuVecF *pos, HuVecF *rot);
void CharModelShoeHitCreate(s16 charNo);
void CharEffectShoeHitCreate(s16 cameraBit, HuVecF *pos, HuVecF *rot);
void CharEffectLayerSet(s16 layerNo);
void CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn);
void CharModelVoicePanAutoSet(s16 charNo, BOOL voicePanAuto);
void CharModelVoiceFlagSet(s16 charNo, BOOL fxFlag);
void CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF);
s32 CharNpcDustSet(HU3D_MODELID modelId, HU3D_MOTIONID motId, s16 type, s16 npcNo);
s32 CharNpcDustVoiceOffSet(HU3D_MODELID modelId, HU3D_MOTIONID motId, s16 type);
void CharModelStepSet(s16 charNo, s16 stepFx);

void CharModelLandDustCreate(s16 charNo, HuVecF *pos);
void CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos);
void CharEffectCryCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale);
void CharModelCryCreate(s16 charNo, float yOfs, float ofsY);

unsigned int CharModelFileNumGet(s16 charNo, s16 model);
unsigned int CharMotionFileNumGet(s16 charNo, u16 motId);
/* m725DLL passes charNo as a full word (no extsh): its TU saw an int charNo. */
/* m725DLL and m761DLL pass charNo as a full word (no extsh): their TUs saw an int charNo. */
#if defined(M725DLL_IMPL) || defined(M727DLL_IMPL) || defined(M708DLL_IMPL) || defined(M745DLL_IMPL) || defined(M761DLL_IMPL) || defined(M741DLL_IMPL) || defined(M735DLL_IMPL) || defined(M737DLL_IMPL) || defined(M702DLL_IMPL) || defined(M732DLL_IMPL)
void CharModelVoicePanSet(int charNo, s16 pan);
#elif defined(M701DLL_IMPL) || defined(M779DLL_IMPL) || defined(M751DLL_IMPL) || defined(M756DLL_IMPL) || defined(M709DLL_IMPL) || defined(M748DLL_IMPL) || defined(M782DLL_IMPL) || defined(M752DLL_IMPL) || defined(M784DLL_IMPL) || defined(M753DLL_IMPL) || defined(M783DLL_IMPL) || defined(M749DLL_IMPL) || defined(M711DLL_IMPL) || defined(M777DLL_IMPL) || defined(M726DLL_IMPL) || defined(M722DLL_IMPL) || defined(M739DLL_IMPL) /* m779DLL, m751DLL, m709DLL, m748DLL, m782DLL, m753DLL (C++) pass charNo as int: no extsh at the call */
void CharModelVoicePanSet(s32 charNo, s16 pan);
#else
void CharModelVoicePanSet(s16 charNo, s16 pan);
#endif
s16 _CharFXPlay(s16 charNo, s16 seNo, u8 voiceFlag);
/* m737dll, m753DLL, m751DLL, m709DLL, m782DLL and m725dll pass charNo unextended (an int view of the same function). */
/* m737dll, m751DLL, m709DLL, m782DLL, m753DLL and m725dll pass charNo unextended (an int view of the same function). */
/* m737dll, m751DLL, m709DLL, m782DLL and m725dll pass charNo unextended (an int view of the same function). */
#if defined(M701DLL_IMPL) || defined(M737DLL_IMPL) || defined(M751DLL_IMPL) || defined(M709DLL_IMPL) || defined(M782DLL_IMPL) || defined(M748DLL_IMPL) || defined(M752DLL_IMPL) || defined(M784DLL_IMPL) || defined(M753DLL_IMPL) || defined(M783DLL_IMPL) || defined(M745DLL_IMPL) || defined(M749DLL_IMPL) || defined(M756DLL_IMPL) || defined(M711DLL_IMPL) || defined(M777DLL_IMPL) || defined(M726DLL_IMPL) || defined(M722DLL_IMPL) || defined(M739DLL_IMPL)
void CharModelVoiceVolSet(s32 charNo, s16 vol);
#elif defined(M725DLL_IMPL) || defined(M727DLL_IMPL) || defined(M708DLL_IMPL) || defined(M761DLL_IMPL) || defined(M741DLL_IMPL) || defined(M735DLL_IMPL) || defined(M702DLL_IMPL)
void CharModelVoiceVolSet(int charNo, s16 vol);
#elif defined(M779DLL_IMPL) /* m779DLL (C++) passes charNo as int: no extsh at the call */
void CharModelVoiceVolSet(s32 charNo, s16 vol);
#else
void CharModelVoiceVolSet(s16 charNo, s16 vol);
#endif

void CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId);
void CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);

s16 CharMotionTotalTimeGet(s16 charNo, int motNo);
s16 CharMotionExtraTimeGet(s16 charNo, int motNo);

void CharMotionLoad(s16 *statList);
void CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale);
void CharModelLandDustCreateStep(s16 charNo, HuVecF *pos);
void CharEffectWarnCreate(s16 charNo, float scale);
u32 CharAttrGet(s16 charNo);
HU3D_LIGHTID CharLightCreateV(HuVecF *pos, HuVecF *dir, GXColor *color);
HU3D_LIGHTID CharLightCreate(float posX, float posY, float posZ, float dirX, float dirY,
    float dirZ, u8 r, u8 g, u8 b);
void CharLightSpotSet(s32 func, float cutoff);
void CharLightInfinitytSet(void);
void CharLightPointSet(s32 func, float cutoff, float brightness);
void CharLightColorSet(u8 r, u8 g, u8 b, u8 a);
void CharLightPosAimSetV(HuVecF *pos, HuVecF *aim);
void CharLightPosAimSet(float posX, float posY, float posZ, float aimX, float aimY, float aimZ);
void CharLightStaticSet(BOOL staticF);

extern unsigned int CharDataDirTbl[15][7];

#endif
