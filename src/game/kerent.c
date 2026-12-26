// Engine call jump table: each entry branches to the shared routine it is named after.
extern void OSDumpStopwatch(void);
extern void PSVECDotProduct(void);
extern void PSVECDistance(void);
extern void PSVECSquareDistance(void);
extern void VIGetDTVStatus(void);
extern void OSGetProgressiveMode(void);
extern void OSSetProgressiveMode(void);
extern void PSVECSubtract(void);
extern void PSMTXTranspose(void);
extern void C_VECReflect(void);
extern void PSMTXInvXpose(void);
extern void PSMTXRotRad(void);
extern void PSMTXRotAxisRad(void);
extern void PSVECMag(void);
extern void PSVECScale(void);
extern void PSMTXMultVecSR(void);
extern void C_QUATRotAxisRad(void);
extern void C_QUATMtx(void);
extern void C_QUATAdd(void);
extern void C_QUATSlerp(void);
extern void fn_800A7F90(void);
extern void fn_800A7ED0(void);
extern void PSMTXQuat(void);
extern void PSQUATMultiply(void);
extern void fn_800A8004(void);
extern void fn_800A7FB0(void);
extern void fn_800A7F74(void);
extern void fn_800A7EF4(void);
extern void OSTicksToCalendarTime(void);
extern void PSMTXTransApply(void);
extern void PSMTXScaleApply(void);
extern void OSGetLanguage(void);
extern void PSMTXMultVecArraySR(void);
extern void fn_800A7A8C(void);
extern void SIGetTypeString(void);
extern void OSCheckActiveThreads(void);
extern void OSGetThreadPriority(void);
extern void OSInitSemaphore(void);
extern void OSIsThreadTerminated(void);
extern void OSSignalSemaphore(void);
extern void OSWaitSemaphore(void);
extern void log(void);
extern void exp(void);
extern void GXWaitDrawDone(void);
extern void GXProject(void);
extern void GXGetProjectionv(void);
extern void GXGetViewportv(void);
extern void GXPixModeSync(void);
extern void GXSetIndTexOrder(void);
extern void GXSetIndTexMtx(void);
extern void GXSetTevIndWarp(void);
extern void GXSetTexCoordScaleManually(void);
extern void GXSetTevIndTile(void);
extern void GXNtsc480Prog(void);
extern void GXNtsc480Int(void);
extern void GXNtsc240Int(void);
extern void GXSetVtxDescv(void);
extern void GXDrawSphere(void);
extern void GXDrawCylinder(void);
extern void GXGetTexObjWidth(void);
extern void GXGetTexObjHeight(void);
extern void GXGetTexObjFmt(void);
extern void GXGetTexObjData(void);
extern void omSetStatBit(void);
extern void GMesKillCheck(void);
extern void WipeCheckEnd(void);
extern void WipeTypeGet(void);
extern void omMakeGroupEx(void);
extern void omGetGroupMemberListEx(void);
extern void GMesDispSet(void);
extern void GMesKill(void);
extern void ClusterAdjustObject(void);
extern void printWin(void);
extern void print8(void);
extern void HuSysVWaitSet(void);
extern void GMesGet(void);
extern void omObjManPause(void);
extern void GMesInit(void);
extern void GMesCreate(void);
extern void omDelObjEx(void);
extern void GMesPosSet(void);
extern void atan2(void);
extern void atan2f(void);
extern void cos(void);
extern void GMesStatGet(void);
extern void Center(void);
extern void CRotM(void);
extern void CenterM(void);
extern void CZoomM(void);
extern void omOutViewMulti(void);
extern void omOutView(void);
extern void omAddObjEx(void);
extern void omInitObjMan(void);
extern void rand8(void);
extern void frandmod(void);
extern void frandom(void);
extern void SetDefLight(void);
extern void HuSetVecF(void);
extern void HuSubVecF(void);
extern void frandf(void);
extern void GMesSprKill(void);
extern void mtxRotCat(void);
extern void MgScoreBoxInit(void);
extern void MgScoreBoxCreate(void);
extern void MgScoreBoxCreateRound(void);
extern void MgScoreBoxCreateChar(void);
extern void MgScoreBoxCreateCharMulti(void);
extern void MgScoreBoxColorSet(void);
extern void MgScoreBoxCharColorSet(void);
extern void MgScoreBoxTPLvlSet(void);
extern void MgScoreBoxPosSet(void);
extern void MgScoreBoxDispSet(void);
extern void GMesStrWinCreate(void);
extern void Hu3DCameraLayerHookSet(void);
extern void Hu3DCameraLayerHookReset(void);
extern void Hu3DLayerHookSet(void);
extern void Hu3DLayerHookReset(void);
extern void Hu3DNoSyncSet(void);
extern void Hu3DModelCreate(void);
extern void Hu3DModelLink(void);
extern void Hu3DHookFuncCreate(void);
extern void Hu3DModelPosSet(void);
extern void Hu3DModelPosSetV(void);
extern void Hu3DModelRotSet(void);
extern void Hu3DModelRotSetV(void);
extern void Hu3DModelScaleSet(void);
extern void Hu3DModelScaleSetV(void);
extern void Hu3DModelPosGet(void);
extern void Hu3DModelRotGet(void);
extern void Hu3DModelScaleGet(void);
extern void Hu3DModelKill(void);
extern void Hu3DModelAllKill(void);
extern void Hu3DModelAttrSet(void);
extern void Hu3DModelAttrReset(void);
extern void Hu3DModelAttrGet(void);
extern void Hu3DModelMotionAttrGet(void);
extern void Hu3DBGColorSet(void);
extern void Hu3DModelCameraSet(void);
extern void Hu3DModelLayerSet(void);
extern void Hu3DModelTPLvlSet(void);
extern void Hu3DModelHookSet(void);
extern void Hu3DModelHookReset(void);
extern void Hu3DModelHookObjReset(void);
extern void Hu3DModelAmbSet(void);
extern void Hu3DModelShadowDispOn(void);
extern void Hu3DModelShadowDispOff(void);
extern void Hu3DModelProjectionSet(void);
extern void Hu3DModelProjectionReset(void);
extern void Hu3DModelObjPosGet(void);
extern void Hu3DModelObjMtxGet(void);
extern void Hu3DModelHiliteTypeSet(void);
extern void Hu3DModelReflectTypeSet(void);
extern void Hu3DModelHiliteMapSet(void);
extern void Hu3DReflectModelSet(void);
extern void Hu3DModelMatHookSet(void);
extern void Hu3DModelDebug(void);
extern void Hu3DModelMtxSet(void);
extern void Hu3DModelMtxGet(void);
extern void Hu3DModelShadowMapColorSet(void);
extern void Hu3DModelShadowMapObjColorSet(void);
extern void Hu3DModelDieCreate(void);
extern void Hu3DModelLinkDieCreate(void);
extern void Hu3DBloomCreate(void);
extern void Hu3DBloomSet(void);
extern void Hu3DBloomFadeSet(void);
extern void tevStageNum(void);
extern void texGenNum(void);
extern void Hu3DModelImmDrawInit(void);
extern void Hu3DModelImmDrawEnd(void);
extern void Hu3DModelImmDraw(void);
extern void HuPadInit(void);
extern void HuPadRead(void);
extern void HuPadRumbleSet(void);
extern void HuPadRumbleStop(void);
extern void HuPadRumbleAllStop(void);
extern void HuPadStatGet(void);
extern void HuPadRumbleGet(void);
extern void HuPadStkDirGet(void);
extern void HuPadSubStkDirGet(void);
extern void Hu3DCameraCreate(void);
extern void Hu3DCameraPerspectiveSet(void);
extern void Hu3DCameraViewportSet(void);
extern void Hu3DCameraScissorSet(void);
extern void Hu3DCameraPosSet(void);
extern void Hu3DCameraKill(void);
extern void Hu3DCameraPosGet(void);
extern void Hu3DCameraPosSetV(void);
extern void Hu3DCameraAllKill(void);
extern void Hu3DCameraSet(void);
extern void Hu3DCameraMotionOn(void);
extern void Hu3DCameraMotionStart(void);
extern void Hu3DCameraMotionOff(void);
extern void Hu3DModelCameraCreate(void);
extern void Hu3DModelCameraInfoSet(void);
extern void Hu3DCameraPerspectiveGet(void);
extern void Hu3DCameraReflectCreate(void);
extern void Hu3DCameraReflectKill(void);
extern void Hu3DLighInit(void);
extern void Hu3DGLightCreate(void);
extern void Hu3DGLightCreateV(void);
extern void Hu3DGLightKill(void);
extern void Hu3DLightAllKill(void);
extern void Hu3DLightSet(void);
extern void Hu3DGLightSpotSet(void);
extern void Hu3DGLightInfinitytSet(void);
extern void Hu3DGLightPointSet(void);
extern void Hu3DGLightColorSet(void);
extern void Hu3DGLightPosSetV(void);
extern void Hu3DGLightPosSet(void);
extern void Hu3DGLightPosAimSetV(void);
extern void Hu3DGLightPosAimSet(void);
extern void Hu3DGLightStaticSet(void);
extern void Hu3DLLightParamGet(void);
extern void Hu3DGLightParamGet(void);
extern void Hu3DGLightPosAngleSet(void);
extern void Hu3DModelLightBitSet(void);
extern void Hu3DModelLightBitReset(void);
extern void Hu3DModelLightInfoSet(void);
extern void Hu3DModelLightIdGet(void);
extern void Hu3DReflectMapSet(void);
extern void Hu3DReflectNoSet(void);
extern void Hu3DFogSet(void);
extern void Hu3DFogClear(void);
extern void Hu3DModelObjPtrGet(void);
extern void Hu3DModelShadowSet(void);
extern void Hu3DModelShadowReset(void);
extern void Hu3DShadowCreate(void);
extern void Hu3DShadowPosSet(void);
extern void Hu3DShadowTPLvlSet(void);
extern void Hu3DShadowColSet(void);
extern void Hu3DShadowMultiCreate(void);
extern void Hu3DShadowMultiPosSet(void);
extern void Hu3DShadowMultiSizeSet(void);
extern void Hu3DShadowMultiColSet(void);
extern void Hu3DShadowMultiTPLvlSet(void);
extern void Hu3DModelShadowMapSet(void);
extern void Hu3DModelShadowMapObjSet(void);
extern void Hu3DModelShadowMapObjReset(void);
extern void Hu3DModelShadowMapReset(void);
extern void Hu3DShadowSizeSet(void);
extern void Hu3DMipMapSet(void);
extern void Hu3DModelClusterAttrSet(void);
extern void Hu3DModelClusterAttrReset(void);
extern void Hu3DLLightCreate(void);
extern void Hu3DLLightCreateV(void);
extern void Hu3DLLightSpotSet(void);
extern void Hu3DLLightInfinitytSet(void);
extern void Hu3DLLightPointSet(void);
extern void Hu3DLLightKill(void);
extern void Hu3DLLightColorSet(void);
extern void Hu3DLLightPosSetV(void);
extern void Hu3DLLightPosSet(void);
extern void Hu3DLLightPosAimSetV(void);
extern void Hu3DLLightPosAimSet(void);
extern void Hu3DLLightStaticSet(void);
extern void Hu3DLLightPosAngleSet(void);
extern void Hu3DShineSet(void);
extern void Hu3DObjHiliteMapSet(void);
extern void Hu3DAnimInit(void);
extern void Hu3DAnimCreate(void);
extern void Hu3DAnimAnimSet(void);
extern void Hu3DAnimLink(void);
extern void Hu3DAnimKill(void);
extern void Hu3DAnimAllKill(void);
extern void Hu3DAnimSet(void);
extern void Hu3DAnimExec(void);
extern void Hu3DAnimAttrSet(void);
extern void Hu3DAnimAttrReset(void);
extern void Hu3DAnimSpeedSet(void);
extern void Hu3DAnimBankSet(void);
extern void Hu3DAnmNoSet(void);
extern void Hu3DTexScrollCreate(void);
extern void Hu3DTexScrollPosSet(void);
extern void Hu3DTexScrollPosMoveSet(void);
extern void Hu3DTexScrollRotSet(void);
extern void Hu3DTexScrollRotMoveSet(void);
extern void Hu3DTexScrollKill(void);
extern void Hu3DTexScrollAllKill(void);
extern void Hu3DTexScrollPauseDisableSet(void);
extern void Hu3DParticleCreate(void);
extern void Hu3DParticleScaleSet(void);
extern void Hu3DParticleZRotSet(void);
extern void Hu3DParticleColSet(void);
extern void Hu3DParticleTPLvlSet(void);
extern void Hu3DParticleBlendModeSet(void);
extern void Hu3DParticleHookSet(void);
extern void Hu3DParticleCntSet(void);
extern void Hu3DParticleAttrSet(void);
extern void Hu3DParticleAttrReset(void);
extern void Hu3DParticleAnimModeSet(void);
extern void Hu3DParManInit(void);
extern void Hu3DParManCreate(void);
extern void Hu3DParManKill(void);
extern void Hu3DParManAllKill(void);
extern void Hu3DParManPtrGet(void);
extern void Hu3DParManAttrSet(void);
extern void Hu3DParManAttrReset(void);
extern void Hu3DParManPosSet(void);
extern void Hu3DParManVecSet(void);
extern void Hu3DParManRotSet(void);
extern void Hu3DParManModelIDGet(void);
extern void Hu3DParManLink(void);
extern void Hu3DParManTimeLimitSet(void);
extern void Hu3DParManColorSet(void);
extern void Hu3DParManLayerSet(void);
extern void Hu3DWaterCreate(void);
extern void Hu3DWaterTexPosSet(void);
extern void Hu3DWaterTexScaleSet(void);
extern void Hu3DWaterPadYSet(void);
extern void Hu3DWaterGlowSet(void);
extern void Hu3DWaterIndTexMtxSet(void);
extern void Hu3DWaterHiliteSet(void);
extern void Hu3DWaterHiliteTPLvlSet(void);
extern void Hu3DWaterCameraSet(void);
extern void Hu3DWaterWaveCreate(void);
extern void Hu3DMotionCreate(void);
extern void Hu3DMotionInit(void);
extern void Hu3DMotionModelCreate(void);
extern void Hu3DMotionKill(void);
extern void Hu3DMotionAllKill(void);
extern void Hu3DMotionSet(void);
extern void Hu3DMotionExec(void);
extern void Hu3DSubMotionExec(void);
extern void Hu3DMotionNext(void);
extern void Hu3DMotionTimeSet(void);
extern void Hu3DMotionTimeGet(void);
extern void Hu3DMotionMaxTimeGet(void);
extern void Hu3DMotionStartEndSet(void);
extern void Hu3DMotionMotionMaxTimeGet(void);
extern void Hu3DMotionEndCheck(void);
extern void Hu3DMotionShiftSet(void);
extern void Hu3DMotionIDGet(void);
extern void Hu3DMotionShiftIDGet(void);
extern void Hu3DMotionShiftTimeGet(void);
extern void Hu3DMotionShiftMaxTimeGet(void);
extern void Hu3DMotionShiftStartEndSet(void);
extern void Hu3DMotionShiftSpeedSet(void);
extern void Hu3DMotionSpeedSet(void);
extern void Hu3DMotionShapeSpeedSet(void);
extern void Hu3DMotionShapeTimeSet(void);
extern void Hu3DMotionShapeTimeGet(void);
extern void Hu3DMotionNoMotSet(void);
extern void Hu3DMotionNoMotReset(void);
extern void Hu3DMotionForceSet(void);
extern void Hu3DMotionShapeSet(void);
extern void Hu3DMotionShapeIDGet(void);
extern void Hu3DMotionShapeMaxTimeGet(void);
extern void Hu3DMotionClusterSet(void);
extern void Hu3DMotionClusterNoSet(void);
extern void Hu3DMotionShapeReset(void);
extern void Hu3DMotionClusterReset(void);
extern void Hu3DJointMotion(void);
extern void Hu3DMotionOverlaySet(void);
extern void Hu3DMotionOverlayReset(void);
extern void Hu3DMotionOverlayTimeGet(void);
extern void Hu3DMotionOverlayTimeSet(void);
extern void Hu3DMotionOverlaySpeedSet(void);
extern void Hu3DMotionOverlayMaxTimeGet(void);
extern void Hu3DMotionOverlayEndCheck(void);
extern void Hu3DModelObjDrawInit(void);
extern void Hu3DModelObjDraw(void);
extern void Hu3DModelObjPtrDraw(void);
extern void Hu3DMotionCalc(void);
extern void Hu3DMotionShapeStartEndSet(void);
extern void Hu3DSubMotionSet(void);
extern void Hu3DSubMotionReset(void);
extern void Hu3DSubMotionTimeSet(void);
extern void Hu3DMotionShiftTimeSet(void);
extern void Hu3DMotionClusterSpeedSet(void);
extern void Hu3DMotionClusterTimeSet(void);
extern void Hu3DMotionClusterMaxTimeGet(void);
extern void Hu3DMotionAttrSet(void);
extern void Hu3DMotionAttrReset(void);
extern void Hu3DMotionTimingHookSet(void);
extern void Hu3DMotionTimingHookReset(void);
extern void Hu3DMatLightSet(void);
extern void Hu3DFbCopyLayerSet(void);
extern void Hu3DFbCopyExec(void);
extern void Hu3DZClear(void);
extern void Hu3DZClearLayerSet(void);
extern void CamMotionEx(void);
extern void CamMotionEx2(void);
extern void CamMotionExPathGet(void);
extern void CamMotionExPath(void);
extern void Hu3D2Dto3D(void);
extern void Hu3D3Dto2D(void);
extern void Hu3DMtxRotGet(void);
extern void Hu3DMtxTransGet(void);
extern void Hu3DMtxScaleGet(void);
extern void Hu3DProjectionCreate(void);
extern void Hu3DProjectionPosSet(void);
extern void Hu3DProjectionTPLvlSet(void);
extern void Hu3DProjectionKill(void);
extern void HuAudInit(void);
extern void HuAudStreamPlay(void);
extern void HuAudAllStop(void);
extern void HuAudFadeOut(void);
extern void HuAudStreamPauseOn(void);
extern void HuAudStreamPauseOff(void);
extern void HuAudStreamFadeOut(void);
extern void HuAudStreamVolSet(void);
extern void HuAudFXPlay(void);
extern void HuAudFXPlayVol(void);
extern void HuAudFXPlayVolPan(void);
extern void HuAudFXPlayPan(void);
extern void HuAudFXPlayDelay(void);
extern void HuAudFXPlayDelayVol(void);
extern void HuAudFXPlayDelayPan(void);
extern void HuAudFXPlayDelayVolPan(void);
extern void HuAudFXStop(void);
extern void HuAudFXFadeOut(void);
extern void HuAudFXPanning(void);
extern void HuAudSeqPlay(void);
extern void HuAudSeqStop(void);
extern void HuAudSeqFadeOut(void);
extern void HuAudSeqMidiCtrlGet(void);
extern void HuAudFXListnerSet(void);
extern void HuAudFXListnerUpdate(void);
extern void HuAudFXEmiterPlay(void);
extern void HuAudFXEmiterUpDate(void);
extern void HuAudFXListnerKill(void);
extern void HuAudFXStatusGet(void);
extern void HuAudFXPitchSet(void);
extern void HuAudFXVolSet(void);
extern void HuAudDllSndGrpSet(void);
extern void HuAudSndGrpSetSet(void);
extern void HuAudSndGrpSet(void);
extern void HuAudSndCommonGrpSet(void);
extern void HuAudSStreamPlay(void);
extern void HuAudSStreamStop(void);
extern void HuAudSStreamFadeOut(void);
extern void HuAudSStreamAllFadeOut(void);
extern void HuAudSStreamAllStop(void);
extern void HuAudSStreamStatGet(void);
extern void HuAudSStreamPause(void);
extern void HuAudSStreamPauseFadeOut(void);
extern void HuAudSStreamParamSet(void);
extern void PlayerFXPlay(void);
extern void CharFXPlay(void);
extern void CharFXPlayVol(void);
extern void CharFXPlayPan(void);
extern void CharFXPlayVolPan(void);
extern void CharFXPlayVolPanDelay(void);
extern void CharFXPlayDelay(void);
extern void CharFXPlayVolDelay(void);
extern void CharFXPlayPanDelay(void);
extern void PlayerFXPlayPos(void);
extern void CharFXPlayPos(void);
extern void PlayerFXStop(void);
extern void CharFXStop(void);
extern void HuAudAUXSet(void);
extern void HuAudSStreamChanPlay(void);
extern void HuAudBGMPlay(void);
extern void HuAudJinglePlay(void);
extern void msmMusPlay(void);
extern void espInit(void);
extern void espEntry(void);
extern void espKill(void);
extern void espGrpIDGet(void);
extern void espDispOn(void);
extern void espDispOff(void);
extern void espAttrSet(void);
extern void espAttrReset(void);
extern void espPosSet(void);
extern void espPosGet(void);
extern void espScaleSet(void);
extern void espZRotSet(void);
extern void espTPLvlSet(void);
extern void espColorSet(void);
extern void espSpeedSet(void);
extern void espBankSet(void);
extern void espDrawNoSet(void);
extern void espPriSet(void);
extern void HuPrcInit(void);
extern void HuPrcCall(void);
extern void HuPrcCreate(void);
extern void HuPrcKill(void);
extern void HuPrcEnd(void);
extern void HuPrcWakeup(void);
extern void HuPrcSleep(void);
extern void HuPrcVSleep(void);
extern void HuPrcCurrentGet(void);
extern void HuPrcDestructorSet(void);
extern void HuPrcDestructorSet2(void);
extern void HuPrcChildCreate(void);
extern void HuPrcChildLink(void);
extern void HuPrcChildUnlink(void);
extern void HuPrcChildKill(void);
extern void HuPrcMemAlloc(void);
extern void HuPrcMemFree(void);
extern void Hu3DParManVacumeSet(void);
extern void HuDataInit(void);
extern void HuDataDirRead(void);
extern void HuDataRead(void);
extern void HuDataReadNum(void);
extern void HuDataReadMulti(void);
extern void HuDataDirReadAsync(void);
extern void HuDataDirReadNumAsync(void);
extern void HuDataSelHeapRead(void);
extern void HuDataSelHeapReadNum(void);
extern void HuDataGetSize(void);
extern void HuDataDirClose(void);
extern void HuDataDirCloseNum(void);
extern void HuDataDirCloseAll(void);
extern void HuDataClose(void);
extern void HuDataCloseMulti(void);
extern void HuDataReadNumHeapShortForce(void);
extern void HuDataDirCancel(void);
extern void HuDataDVDDirOpen(void);
extern void HuDataDVDDirClose(void);
extern void HuDataDVDDirFileRead(void);
extern void ARRegisterDMACallback(void);
extern void ARGetDMAStatus(void);
extern void ARStartDMA(void);
extern void ARInit(void);
extern void ARAlloc(void);
extern void ARFree(void);
extern void ARGetSize(void);
extern void ARSetSize(void);
extern void HuSprBegin(void);
extern void HuSprCall(void);
extern void HuSprFinish(void);
extern void HuSprAnimRead(void);
extern void HuSprCreate(void);
extern void HuSprGrpCreate(void);
extern void HuSprGrpMemberSet(void);
extern void HuSprGrpMemberKill(void);
extern void HuSprGrpKill(void);
extern void HuSprKill(void);
extern void HuSprAnimKill(void);
extern void HuSprAttrSet(void);
extern void HuSprAttrReset(void);
extern void HuSprAttrGet(void);
extern void HuSprPosSet(void);
extern void HuSprScaleSet(void);
extern void HuSprZRotSet(void);
extern void HuSprGrpPosSet(void);
extern void HuSprGrpZRotSet(void);
extern void HuSprGrpScaleSet(void);
extern void HuSprTPLvlSet(void);
extern void HuSprColorSet(void);
extern void HuSprSpeedSet(void);
extern void HuSprBankSet(void);
extern void HuSprGrpDrawNoSet(void);
extern void HuSprDrawNoSet(void);
extern void HuSprPriSet(void);
extern void HuSprFuncCreate(void);
extern void HuSprAnimMake(void);
extern void HuSprGrpCenterSet(void);
extern void HuSprAnimLock(void);
extern void AnimDebug(void);
extern void HuSprExecLayerSet(void);
extern void HuSprSprBGSet(void);
extern void HuSprBGSet(void);
extern void HuSprGrpScissorSet(void);
extern void HuSprScissorSet(void);
extern void HuSprGrpTPLvlSet(void);
extern void HuSprExecLayerCameraSet(void);
extern void HuSprAnimNoSet(void);
extern void HuSprAnimNoSetPause(void);
extern void HuSpr3DHookSet(void);
extern void HuSpr3DAlloc(void);
extern void HuSpr3DSet(void);
extern void HuSpr3DRotSet(void);
extern void HuSpr3DDepthSet(void);
extern void HuSpr3DColorSet(void);
extern void HuSpr3DColorReset(void);
extern void HuMemMemoryNumSet(void);
extern void HuARMalloc(void);
extern void HuARFree(void);
extern void HuAR_DVDtoARAM(void);
extern void HuAR_MRAMtoARAM(void);
extern void HuAR_MRAMtoARAM2(void);
extern void HuAR_ARAMtoMRAM(void);
extern void HuAR_ARAMtoMRAMNum(void);
extern void HuARDMACheck(void);
extern void HuARDirCheck(void);
extern void HuARDirFree(void);
extern void HuAR_ARAMtoMRAMFileRead(void);
extern void HuAudFXListnerSetEX(void);
extern void HuWindowInit(void);
extern void HuWinInit(void);
extern void HuWinCreate(void);
extern void HuWinKill(void);
extern void HuWinAllKill(void);
extern void HuWinMesSet(void);
extern void HuWinInsertMesSet(void);
extern void HuWinChoiceGet(void);
extern void HuWinChoiceSet(void);
extern void HuWinChoiceNumGet(void);
extern void HuWinMesWait(void);
extern void HuWinSprKill(void);
extern void HuWinMesRead(void);
extern void HuWinAnimSet(void);
extern void HuWinSprSet(void);
extern void HuWinSprPosSet(void);
extern void HuWinSprIDGet(void);
extern void HuWinMesMaxSizeGet(void);
extern void HuWinInsertMesSizeGet(void);
extern void HuWinMesMaxSizeBetGet(void);
extern void HuWinExCreate(void);
extern void HuWinDispOn(void);
extern void HuWinDispOff(void);
extern void HuWinExOpen(void);
extern void HuWinExClose(void);
extern void HuWinExKill(void);
extern void HuWinExSpeakerSet(void);
extern void HuWinComKeyWait(void);
extern void HuWinComKeySet(void);
extern void HuWinComKeyReset(void);
extern void HuWinDrawNoSet(void);
extern void HuWinAttrSet(void);
extern void HuWinAttrReset(void);
extern void HuWinBGTPLvlSet(void);
extern void HuWinMesSpeedSet(void);
extern void HuWinBGColSet(void);
extern void HuWinChoiceDisable(void);
extern void HuWinKeyWaitEntry(void);
extern void HuWinCenterPosSet(void);
extern void HuWinPosSet(void);
extern void HuWinZRotSet(void);
extern void HuWinScaleSet(void);
extern void HuWinChoiceNowGet(void);
extern void HuWinStatGet(void);
extern void HuWinMesColSet(void);
extern void HuWinScissorSet(void);
extern void HuWinExCreateFrame(void);
extern void HuWinPriSet(void);
extern void HuWinSprPriSet(void);
extern void HuWinKeyWaitNumGet(void);
extern void HuWinMesSizeCancelCRSet(void);
extern void HuWinMesPalSet(void);
extern void HuWinHomeClear(void);
extern void HuWinPushKeySet(void);
extern void HuWinDisablePlayerSet(void);
extern void HuWinDisablePlayerReset(void);
extern void HuWinMesPtrGet(void);
extern void HuWinMesMaxDirGet(void);
extern void HuWinMesMaxNumGet(void);
extern void HuWinMesLanguageSet(void);
extern void HuWinWarningCreate(void);
extern void HuWinWarningKill(void);
extern void HuWinWarningOpen(void);
extern void HuWinWarningClose(void);
extern void HuWinFrameSet(void);
extern void HuWinCallbackStub(void);
extern void HuWinCallbackSet(void);
extern void HuWinActivePadSet(void);
extern void HuWinPauseSet(void);
extern void CharInit(void);
extern void CharMotionInit(void);
extern void CharMotionInitAsync(void);
extern void CharDataClose(void);
extern void CharModelKill(void);
extern void CharClose(void);
extern void CharModelCreate(void);
extern void CharMotionCreate(void);
extern void CharMotionNoSet(void);
extern void CharMotionKill(void);
extern void CharMotionDataClose(void);
extern void CharModelDataClose(void);
extern void CharMotionAMemPGet(void);
extern void CharMotionSet(void);
extern void CharMotionTimeSet(void);
extern void CharMotionTimeGet(void);
extern void CharMotionMaxTimeGet(void);
extern void CharMotionEndCheck(void);
extern void CharMotionShiftIDGet(void);
extern void CharMotionShiftSet(void);
extern void CharMotionShiftTimeGet(void);
extern void CharMotionSpeedSet(void);
extern void CharModelHookDustCreate(void);
extern void CharEffectSmokeCreate(void);
extern void CharEffectSmokeCreateScale(void);
extern void CharEffectCoinGlowCreate(void);
extern void CharModelHitCreate(void);
extern void CharEffectHitCreate(void);
extern void CharEffectShoeHitCreate(void);
extern void CharModelShoeHitCreate(void);
extern void GWCharColorGet(void);
extern void CharEffectLayerSet(void);
extern void CharEyeBmpNameTbl(void);
extern void CharModelEyeBmpGet(void);
extern void CharMotionVoiceOnSet(void);
extern void CharNpcDustVoiceOffSet(void);
extern void CharModelStepSet(void);
extern void CharModelVoicePanAutoSet(void);
extern void CharModelVoiceFlagSet(void);
extern void CharModelLandDustCreate(void);
extern void CharModelAttrSet(void);
extern void CharModelAttrReset(void);
extern void CharMotionStartEndSet(void);
extern void CharModelHeightGet(void);
extern void CharModelMotListCreate(void);
extern void CharEffectDustCreate(void);
extern void CharEffectCryCreate(void);
extern void CharModelCryCreate(void);
extern void CharModelTimingHookNoGet(void);
extern void CharMotionUpdateSet(void);
extern void CharModelVoicePanSet(void);
extern void CharModelVoiceVolSet(void);
extern void CharWinLoseVoicePlay(void);
extern void CharLoseVoicePlay(void);
extern void CharMotionTotalTimeGet(void);
extern void CharMotionExtraTimeGet(void);
extern void CharLightCreate(void);
extern void CharLightCreateV(void);
extern void CharLightSpotSet(void);
extern void CharLightInfinitytSet(void);
extern void CharLightPointSet(void);
extern void CharLightColorSet(void);
extern void CharLightPosAimSetV(void);
extern void CharLightPosAimSet(void);
extern void CharLightStaticSet(void);
extern void CharEffectWarnCreate(void);
extern void CharMotionLoad(void);
extern void CharNpcDustSet(void);
extern void HuPrcSetStat(void);
extern void HuPrcResetStat(void);
extern void omGameSysInit(void);
extern void omResetStatBit(void);
extern void omCurrentOvlGet(void);
extern void omPauseChk(void);
extern void omOvlHisChg(void);
extern void omOvlHisGet(void);
extern void omovlevtno(void);
extern void omovlstat(void);
extern void AddX(void);
extern void AddZ(void);
extern void MapObject(void);
extern void CharObject(void);
extern void nMap(void);
extern void nChar(void);
extern void MapWall(void);
extern void MapPos(void);
extern void HitFaceVec(void);
extern void HitFace(void);
extern void HitFaceCount(void);
extern void GwPlayerNum(void);
extern void GwPlayer(void);
extern void GwSystem(void);
extern void GWSinglePrizeFlagSet(void);
extern void GWSinglePrizeFlagGet(void);
extern void GWSingleDataInit(void);
extern void GWSinglePrizeSaveFlagSet(void);
extern void GWSinglePrizeSaveFlagGet(void);
extern void GWBankStarAdd(void);
extern void GWBankStarSub(void);
extern void GWBankStarGet(void);
extern void GWBankStarAwardGet(void);
extern void GWBankStarAwardReset(void);
extern void GWSaveFlagSet(void);
extern void GWSaveFlagReset(void);
extern void GWSaveFlagGet(void);
extern void GWSingleMgFlagSet(void);
extern void GWSingleMgWinNumGet(void);
extern void GWSingleMgWinNumSet(void);
extern void GWSingleMgRecordNumGet(void);
extern void GWSingleMgRecordNumSet(void);
extern void HuTHPSprCreateVol(void);
extern void HuTHPSprCreate(void);
extern void HuTHP3DCreateVol(void);
extern void HuTHP3DCreate(void);
extern void HuTHPStop(void);
extern void HuTHPClose(void);
extern void HuTHPRestart(void);
extern void HuTHPEndCheck(void);
extern void HuTHPFrameGet(void);
extern void HuTHPTotalFrameGet(void);
extern void HuTHPSetVolume(void);
extern void THPSimpleGetFrameRate(void);
extern void HuTHPMatHook(void);
extern void HuTHPStartCheck(void);
extern void HuCardCheck(void);
extern void HuCardMount(void);
extern void HuCardFormat(void);
extern void HuCardOpen(void);
extern void HuCardRead(void);
extern void HuCardCreate(void);
extern void HuCardClose(void);
extern void HuCardWrite(void);
extern void HuCardDelete(void);
extern void HuCardSectorSizeGet(void);
extern void HuCardFreeSpaceGet(void);
extern void HuCardSlotCheck(void);
extern void HuCardWriteAsync(void);
extern void HuCardWriteCheck(void);
extern void HuCardWriteSleep(void);
extern void SLFileOpen(void);
extern void SLFileCreate(void);
extern void SLFileWrite(void);
extern void SLFileClose(void);
extern void SLFileRead(void);
extern void SLSaveEmptySet(void);
extern void SLCurSlotNoSet(void);
extern void SLCurSlotNoGet(void);
extern void SLSaveDataMake(void);
extern void SLSaveDataSlotMake(void);
extern void SLCommonSet(void);
extern void SLBoardSave(void);
extern void SLSave(void);
extern void SLCommonLoad(void);
extern void SLBoardLoad(void);
extern void SLLoad(void);
extern void SLCurBoxNoSet(void);
extern void SLCurBoxNoGet(void);
extern void SLSaveFlagSet(void);
extern void SLSaveFlagGet(void);
extern void SLCheckSumCheck(void);
extern void SLCheckSumBoxSlotCheck(void);
extern void SLCheckSumGet(void);
extern void SLCheckSumSlotGet(void);
extern void SLSerialNoGet(void);
extern void SLSerialNoCheck(void);
extern void saveExecF(void);
extern void SLWinIdSet(void);
extern void SLBoxBackupLoad(void);
extern void SLBoxBackupSlotLoad(void);
extern void SLCheckSumBoxSet(void);
extern void SLBoxDataOffsetGet(void);
extern void SLSaveBoardTurn(void);
extern void SLSaveBoardEnd(void);
extern void SLSaveMode(void);
extern void curSlotNo(void);
extern void UnMountCnt(void);
extern void SLCommonSaveCopy(void);
extern void SLCommonLoadCopy(void);
extern void SLSaveLanguageGet(void);
extern void _CheckFlag(void);
extern void _SetFlag(void);
extern void _ClearFlag(void);
extern void MgDataTbl(void);
extern void MgModeSubMode(void);
extern void MgModeScore(void);
extern void MgModePlayNum(void);
extern void MgModeWork(void);
extern void GwCommonBackup(void);
extern void lbl_802F3128(void);
extern void MgExitReq(void);
extern void MgPauseExitF(void);
extern void MgBoard2Force(void);
extern void MgNoGet(void);
extern void MiracleBookEvtNo(void);
extern void MgSubMode(void);
extern void MgSubModeGet(void);
extern void MgModeOrder(void);
extern void MgDecaScoreCalc(void);
extern void MgInstExitF(void);
extern void GWMgRecordSet(void);
extern void GWMgRecordGet(void);
extern void GWPlayNumAdd(void);
extern void GWPlayNumSet(void);
extern void GWPlayNumGet(void);
extern void GWCharPlayNumInc(void);
extern void GWCharPlayNumGet(void);
extern void GWCharPlayNumSet(void);
extern void GWBoardMaxStarSet(void);
extern void GWBoardMaxStarGet(void);
extern void GWBoardMaxCoinSet(void);
extern void GWBoardMaxCoinGet(void);
extern void GWPlayerStarAdd(void);
extern void GWPlayerStarGet(void);
extern void GWPlayerStarSet(void);
extern void GWPlayerCoinAdd(void);
extern void GWPlayerCoinSet(void);
extern void GWPlayerCoinGet(void);
extern void GWMgCustomReset(void);
extern void GWMgCustomSet(void);
extern void GWMgCustomGet(void);
extern void GWMgUnlockGet(void);
extern void GWMgPlayNumSet(void);
extern void GWMgPlayNumGet(void);
extern void GWMgPlayNumAdd(void);
extern void GWPageReadFlagSet(void);
extern void GWPageReadFlagGet(void);
extern void GWMikeActRecordSet(void);
extern void GWMikeActRecordGet(void);
extern void GWSaveDebugSet(void);
extern void MgModeInt(void);
extern void MgModeFloat(void);
extern void GwMgDecaScore(void);
extern void GwLanguage(void);
extern void fmod(void);
extern void _savegpr_15(void);
extern void _restgpr_15(void);
extern void _savegpr_16(void);
extern void _restgpr_16(void);
extern void __save_gpr(void);
extern void __restore_gpr(void);
extern void omDBGMenuButton(void);
extern void omDBGSystemKeyCheckSetup(void);
extern void msmSeStopAll(void);
extern void msmSeSetListener(void);
extern void msmSeUpdataListener(void);
extern void msmSeGetIndexPtr(void);
extern void msmMusSetMasterVolume(void);
extern void msmSysGetOutputMode(void);
extern void msmSysSetGroupLoadMode(void);
extern void msmSysDelGroup(void);
extern void WipeCreate(void);
extern void WipeColorSet(void);
extern void omOvlReturnEx(void);
extern void HuDataGetAsyncStat(void);
extern void omVibrate(void);
extern void GMesOvlPrev(void);
extern void MgTimerCreate(void);
extern void MgTimerKill(void);
extern void MgTimerModeGet(void);
extern void MgTimerModeOnSet(void);
extern void MgTimerModeOffSet(void);
extern void MgTimerParamSet(void);
extern void MgTimerValueGet(void);
extern void MgTimerDoneCheck(void);
extern void MgTimerPosSet(void);
extern void MgTimerPosGet(void);
extern void MgTimerBackColorSet(void);
extern void MgTimerColorSet(void);
extern void MgTimerRecordSet(void);
extern void MgTimerRecordDispOn(void);
extern void MgTimerRecordDispOff(void);
extern void MgScoreInit(void);
extern void MgScoreKill(void);
extern void MgScoreModeGet(void);
extern void MgScoreValueIntSet(void);
extern void MgScoreValueIntGet(void);
extern void MgScoreDigitNumSet(void);
extern void MgScoreDigitNumGet(void);
extern void MgScorePosSet(void);
extern void MgScorePosGet(void);
extern void MgScoreScaleSet(void);
extern void MgScoreScaleGet(void);
extern void MgScoreZRotSet(void);
extern void MgScoreZRotGet(void);
extern void MgScoreDigitWidthSet(void);
extern void MgScoreDigitWidthGet(void);
extern void MgScoreDispOn(void);
extern void MgScoreDispOff(void);
extern void MgScoreTPLvlSet(void);
extern void MgScoreTPLvlGet(void);
extern void MgScoreModeDefaultSet(void);
extern void MgScoreCreate(void);
extern void MgScoreColorSet(void);
extern void MgScoreDigitScaleSet(void);
extern void MgScorePriSet(void);
extern void MgScoreUnitSet(void);
extern void MgScoreValueSet(void);
extern void MgScoreValueNowSet(void);
extern void MgScoreValueGet(void);
extern void MgScoreSpeedSet(void);
extern void MgSeqCreate(void);
extern void MgSeqCreatePrio(void);
extern void MgSeqKill(void);
extern void MgSeqModeGet(void);
extern void MgSeqModeNext(void);
extern void MgSeqModeSet(void);
extern void MgSeqRecordSet(void);
extern void MgSeqModeChangeOff(void);
extern void MgSeqModeChangeOn(void);
extern void MgSeqStatGet(void);
extern void MgSeqWinSet(void);
extern void MgSeq8PWinSet(void);
extern void MgSeqDrawSet(void);
extern void fn_80076948(void);
extern void MgSeqModeDelaySet(void);
extern void MgSeqModeHookAdd(void);
extern void MgSeqModeHookReset(void);
extern void MgSeqTimerValueGet(void);
extern void MgSeqFrameNoGet(void);
extern void MgSeqFrameNoSet(void);
extern void MgSeqTimerGMesIDGet(void);
extern void MgSeqTimerKill(void);
extern void MgSeqStatSet(void);
extern void MgSeqStatReset(void);
extern void omCameraViewInit(void);
extern void omCameraViewSetMulti(void);
extern void omCameraViewSet(void);
extern void omCameraViewMoveSimpleMulti(void);
extern void omCameraViewMoveSimple(void);
extern void omCameraViewMoveMulti(void);
extern void omCameraViewMove(void);
extern void omCameraViewCheck(void);
extern void MgActorObjectSetup(void);
extern void MgActorColMapInit(void);
extern void MgPlayerPadSet(void);
extern void MgPlayerModeFuncSet(void);
extern void MgPlayerCreate(void);
extern void MgPlayerCreateJumpAlt(void);
extern void MgActorCreate(void);
extern void MgPlayerColDisable(void);
extern void MgActorExec(void);
extern void MgPlayerModeLandSet(void);
extern void MgPlayerModeSet(void);
extern void MgPlayerComStkOn(void);
extern void MgPlayerComStkOff(void);
extern void MgActorVecChase(void);
extern void MgActorVecChaseAlways(void);
extern void MgActorColAttrSet(void);
extern void MgActorColAttrReset(void);
extern void MgActorColAttrGet(void);
extern void MgActorColMapPolyGet(void);
extern void MgActorPosSet(void);
extern void MgActorPosSetRaw(void);
extern void MgActorPosGet(void);
extern void MgPlayerDespawn(void);
extern void MgPlayerSpawn(void);
extern void MgPlayerDespawnSet(void);
extern void MgPlayerSpawnSet(void);
extern void MgPlayerVibrateCreate(void);
extern void MgPlayerVibrateKill(void);
extern void MgActorColMapAttrParamSet(void);
extern void MgActorColMapAttrParamGet(void);
extern void MgActorColMapMaskSet(void);
extern void MgActorColMapMaskGet(void);
extern void MgActorColMaskSet(void);
extern void MgActorColMaskGet(void);
extern void MgPlayerAttrCheck(void);
extern void MgPlayerAttrSet(void);
extern void MgPlayerAttrReset(void);
extern void MgPlayerModeAttrCheck(void);
extern void MgPlayerModeAttrReset(void);
extern void MgPlayerModeAttrSet(void);
extern void MgPlayerColAttrCheck(void);
extern void MgPlayerColAttrSet(void);
extern void MgPlayerStunSet(void);
extern void MgActorAltColReset(void);
extern void MgActorAltColSet(void);
extern void MgActorColCodeSet(void);
extern void MgActorColNormalSet(void);
extern void MgActorRotYSet(void);
extern void MgActorRotYGet(void);
extern void MgActorPushSet(void);
extern void MgActorPosSetHit(void);
extern void MgActorGravitySet(void);
extern void MgActorVelYSet(void);
extern void MgActorModeSet(void);
extern void MgActorVelSet(void);
extern void fn_80085E24(void);
extern void CharModelFileNumGet(void);
extern void CharMotionFileNumGet(void);
extern void lbl_802F2500(void);
extern void lbl_802F2504(void);
extern void lbl_802F2508(void);
extern void _savefpr_22(void);
extern void _restfpr_22(void);
extern void _savefpr_24(void);
extern void _restfpr_24(void);
extern void _savefpr_27(void);
extern void _restfpr_27(void);
extern void _savefpr_28(void);
extern void _restfpr_28(void);
extern void __construct_array(void);
extern void __destroy_arr(void);
extern void __msl_assertion_failed(void);
extern void __nw__FUl(void);
extern void __nwa__FUl(void);
extern void __ptmf_test(void);
extern void __ptmf_scall(void);
extern void __dla__FPv(void);
extern void lbl_80240108(void);
extern void __ptmf_cmpr(void);
extern void HuDataDirCancelAsync(void);
extern void HuDataDirCloseAsync(void);
extern void HuTHPProcCheck(void);
extern void MBSaveInit(void);
extern void MBPartyConfigSet(void);
extern void MBStoryConfigSet(void);
extern void fn_8014D430(void);
extern void fn_8014D518(void);
extern void HuLoadProcStart(void);
extern void GwMgNightF(void);
extern void HuMCSysInit(void);
extern void HuMCInit(void);
extern void HuMCClose(void);
extern void HuMCContextSet(void);
extern void HuMCResponseGet2(void);
extern void HuMCStatGet(void);
extern void HuMCContextCallbackSet(void);
extern void HuMCResponseGet(void);
extern void HuMCContextCreate(void);
extern void HuMCContextKill(void);
extern void HuMCConfThresholdSet(void);
extern void HuMCCurResponseGet(void);
extern void HuMCButtonGet(void);
extern void HuMCButtonDownGet(void);
extern void HuMCProbe(void);
extern void HuMCMount(void);
extern void HuMicSprCreate(void);
extern void HuMicSprKill(void);
extern void HuMCMicGet(void);
extern void HuMCMicSet(void);
extern void HuMCSelWinCreate(void);
extern void HuMCSelWinKill(void);
extern void HuMCSelWinItemSet(void);
extern void HuMCSelWinItemRandSet(void);
extern void HuMCSelWinCheck(void);
extern void HuMCSelModeGet(void);
extern void HuMCSelWinContextSet(void);
extern void HuMCSelWinChoiceGet(void);
extern void HuMCSelWinContextKill(void);
extern void HuMCSelAnswerTimeSet(void);
extern void HuMCSelAnswerTimeGet(void);
extern void HuMCListenerCreate(void);
extern void HuMCListenerKill(void);
extern void HuMCSessionSet(void);
extern void HuMCSessionKill(void);
extern void HuMCSessionClose(void);
extern void HuMCUnkResponseCheck(void);
extern void HuMCNewResponseGet(void);
extern void HuMCVolSampleCreate(void);
extern void HuMCVolGet(void);
extern void HuMCShiftsSet(void);
extern void HuMCThreadPriSet(void);
extern void fn_801536E0(void);
extern void fn_801536E4(void);
extern void MBBranchInit(void);
extern void MBBranchEvent(void);
extern void MBBranchEventDebug(void);
extern void MBBranchMoveFlagSet(void);
extern void MBBranchMoveFlagReset(void);
extern void MBBranchMoveFlagGet(void);
extern void MBBranchFlagSet(void);
extern void MBBranchFlagReset(void);
extern void MBBranchFlagGet(void);
extern void MBBranchCheck(void);
extern void MBBranchComChoiceHookSet(void);
extern void MBBranchValidLinkNumGet(void);
extern void MBBranchValidLinkToNumGet(void);
extern void MBCameraCreate(void);
extern void MBCameraZoomSet(void);
extern void MBCameraZoomGet(void);
extern void MBCameraRotSetV(void);
extern void MBCameraRotSet(void);
extern void MBCameraRotGet(void);
extern void MBCameraPosTargetSetV(void);
extern void MBCameraPosTargetSet(void);
extern void MBCameraPosTargetGet(void);
extern void MBCameraPosSetV(void);
extern void MBCameraPosSet(void);
extern void MBCameraPosGet(void);
extern void MBCameraOffsetSetV(void);
extern void MBCameraOffsetSet(void);
extern void MBCameraOffsetGet(void);
extern void MBCameraDirGet(void);
extern void MBCameraPosDirGet(void);
extern void MBCameraPosHookSet(void);
extern void MBCameraBitSet(void);
extern void MBCameraFovSet(void);
extern void MBCameraScissorSet(void);
extern void MBCameraNearFarSet(void);
extern void MBCameraNearFarGet(void);
extern void MBCameraGet(void);
extern void MBCameraPush(void);
extern void MBCameraIdPop(void);
extern void MBCameraPop(void);
extern void MBCameraLookAtGet(void);
extern void MBCameraLookAtInvGet(void);
extern void MBCameraCurveTypeSet(void);
extern void MBCameraCurveTypeGet(void);
extern void MBCameraCullCheck(void);
extern void MBCameraViewSet(void);
extern void MBCameraViewWarp(void);
extern void MBCameraViewGet(void);
extern void MBCameraViewNoGet(void);
extern void MBCameraViewZoomGet(void);
extern void MBCameraViewRotXGet(void);
extern void MBCameraPlayerViewAngleGet(void);
extern void MBCameraPlayerViewOfsGet(void);
extern void MBCameraMasuViewNextSet(void);
extern void MBCameraMasuViewNextSnapSet(void);
extern void MBCameraPlayerViewNextSet(void);
extern void MBCameraPlayerViewNextSnapSet(void);
extern void MBCameraFocusReset(void);
extern void MBCameraFocusPosSet(void);
extern void MBCameraFocusPosAdd(void);
extern void MBCameraFocusPlayerSet(void);
extern void MBCameraFocusPlayerAdd(void);
extern void MBCameraFocusModelSet(void);
extern void MBCameraFocusModelAdd(void);
extern void MBCameraFocusMasuSet(void);
extern void MBCameraFocusMasuAdd(void);
extern void MBCameraSkipSet(void);
extern void MBCameraSpeedSet(void);
extern void MBCameraPosViewSet(void);
extern void MBCameraPlayerViewSet(void);
extern void MBCameraModelViewSet(void);
extern void MBCameraMasuViewSet(void);
extern void MBCameraQuakeSet(void);
extern void MBCameraQuakeReset(void);
extern void MBCameraMotionStop(void);
extern void MBCameraMotionCheck(void);
extern void MBCameraMotionWait(void);
extern void MBCapsuleSelect(void);
extern void MBCapsuleRemove(void);
extern void fn_8019E998(void);
extern void fn_8019E99C(void);
extern void fn_8019E9A0(void);
extern void fn_8019E9A4(void);
extern void fn_8019E9A8(void);
extern void fn_8019E9AC(void);
extern void MBCapsuleSelectSizeSet(void);
extern void MBCapsuleEscapeCheck(void);
extern void MBCapsuleSelResultSet(void);
extern void MBCapsuleSelResultGet(void);
extern void MBCapsuleSelResultReset(void);
extern void MBCapsuleSelFocusSet(void);
extern void MBMasuCapsuleEvent(void);
extern void MBCapsuleMasuObjInit(void);
extern void MBCapsuleMasuObjClose(void);
extern void MBCapsuleMasuObjCreateAll(void);
extern void MBCapsuleMasuObjCreate(void);
extern void MBCapsuleMasuDispSet(void);
extern void MBCapsulePlayerTake(void);
extern void MBCapsuleMotionSet(void);
extern void MBCapsuleMotionUpdate(void);
extern void MBCapsuleWipeEvent(void);
extern void MBCapsuleBezier(void);
extern void MBCapsuleBezierUpdate(void);
extern void MBCapsuleKinoko(void);
extern void MBCapsuleKinokoDestroy(void);
extern void MBCapsuleSKinoko(void);
extern void MBCapsuleSKinokoDestroy(void);
extern void MBCapsulePKinoko(void);
extern void MBCapsulePKinokoDestroy(void);
extern void MBCapsuleMKinoko(void);
extern void MBCapsuleMKinokoDestroy(void);
extern void MBCapsuleHanachan(void);
extern void MBCapsuleHanachanTeam(void);
extern void MBCapsuleHanachanDestroy(void);
extern void MBCapsuleTaihou(void);
extern void MBCapsuleTaihouTeam(void);
extern void MBCapsuleTaihouDestroy(void);
extern void MBCapsuleTaihouFlagSet(void);
extern void MBCapsuleHone(void);
extern void MBCapsuleHoneDestroy(void);
extern void MBKinokoObjCreate(void);
extern void MBKinokoObjShrinkSet(void);
extern void MBCapsuleHammerBro(void);
extern void MBCapsuleHammerBroDestroy(void);
extern void MBCapsulePakkun(void);
extern void MBCapsulePakkunDestroy(void);
extern void MBCapsuleYariho(void);
extern void MBCapsuleYarihoDestroy(void);
extern void MBCapsuleKamec(void);
extern void MBCapsuleKamecDestroy(void);
extern void MBCapsuleKokameck(void);
extern void MBCapsuleKokameckDestroy(void);
extern void MBCapsuleThrowman(void);
extern void MBCapsuleThrowmanDestroy(void);
extern void MBCapsuleTeresa(void);
extern void MBCapsuleTeresaDestroy(void);
extern void MBTeresaEndHookSet(void);
extern void MBCapsuleTogezo(void);
extern void MBCapsuleTogezoDestroy(void);
extern void MBCapsuleTogezoMetal(void);
extern void MBCapsuleTogezoMotReset(void);
extern void MBCapsuleBiriQ(void);
extern void MBCapsuleBiriQDestroy(void);
extern void MBCapsuleBiriQMetal(void);
extern void MBCapsuleBiriQMotReset(void);
extern void MBBiriQShock(void);
extern void MBCapsuleMasuEndGet(void);
extern void MBBiriQShockFGet(void);
extern void MBBiriQShockFSet(void);
extern void MBCapsuleTumuji(void);
extern void MBCapsuleTumujiTeam(void);
extern void MBCapsuleTumujiMetal(void);
extern void MBCapsuleTumujiDestroy(void);
extern void MBCapsuleTumujiMotReset(void);
extern void MBCapsuleDossun(void);
extern void MBCapsuleDossunTeam(void);
extern void MBCapsuleDossunMetal(void);
extern void MBCapsuleDossunDestroy(void);
extern void MBCapsuleDossunMotReset(void);
extern void MBCapsuleDokan(void);
extern void MBCapsuleDokanTeam(void);
extern void MBCapsuleDokanMetal(void);
extern void MBCapsuleDokanDestroy(void);
extern void MBCapsuleDokanMotReset(void);
extern void MBCapsuleBomhei(void);
extern void MBCapsuleBomheiTeam(void);
extern void MBCapsuleBomheiMetal(void);
extern void MBCapsuleBomheiDestroy(void);
extern void MBCapsuleBomheiMotReset(void);
extern void MBCapsuleSpFire(void);
extern void MBCapsuleSpFireDestroy(void);
extern void MBSpFireStart(void);
extern void MBSpFireMain(void);
extern void MBSpFireEnd(void);
extern void MBCapsuleFlower(void);
extern void MBCapsuleFlowerDestroy(void);
extern void MBFlowerBegin(void);
extern void MBFlowerMain(void);
extern void MBCapsuleTamago(void);
extern void MBCapsuleTamagoTeam(void);
extern void MBCapsuleTamagoDestroy(void);
extern void MBTamagoBegin(void);
extern void MBTamagoMain(void);
extern void MBTamagoDispSet(void);
extern void MBTamagoEnableSet(void);
extern void MBCapsuleVaccum(void);
extern void MBCapsuleVaccumDestroy(void);
extern void MBCapsuleBikkuri(void);
extern void MBCapsuleBikkuriDestroy(void);
extern void MBBikkuriMain(void);
extern void MBBikkuriEnd(void);
extern void MBBikkuriBegin(void);
extern void MBBikkuriMasuNextGet(void);
extern void MBBikkuriMasuHookSet(void);
extern void MBCapsuleTriKinoko(void);
extern void MBCapsuleTriKinokoDestroy(void);
extern void MBSaiRepeat(void);
extern void MBCapsuleSpecialInit(void);
extern void MBCapsuleMiniKoopa(void);
extern void MBCapsuleMiniKoopaDestroy(void);
extern void MBCapsuleDonkey(void);
extern void MBCapsuleDonkeyDestroy(void);
extern void MBCapsuleKoopa(void);
extern void MBCapsuleKoopaDestroy(void);
extern void MBCapsuleDuel(void);
extern void MBCapsuleDuelDestroy(void);
extern void MBDuelReturnHookSet(void);
extern void MBCapsuleMic(void);
extern void MBCapsuleMicDestroy(void);
extern void MBCapsuleSnapShot(void);
extern void MBCapsuleSnapShotDestroy(void);
extern void MBCapsuleCall(void);
extern void MBCapsuleLandCall(void);
extern void MBCapsuleTrapCall(void);
extern void MBCapsuleBegin(void);
extern void MBCapsuleEnd(void);
extern void fn_801F7CF0(void);
extern void MBCapsuleWorkFind(void);
extern void MBCapsuleWorkTypeFind(void);
extern void MBCapsuleWorkMasuFind(void);
extern void MBCapsuleWorkTrapFind(void);
extern void MBCapsuleReadyWait(void);
extern void MBMasuDuelEvent(void);
extern void MBMasuDonkeyEvent(void);
extern void MBMasuKoopaEvent(void);
extern void MBMasuMicEvent(void);
extern void fn_801F7104(void);
extern void MBMasuDuelReturnEvent(void);
extern void MBMasuDonkeyReturnEvent(void);
extern void MBMasuKoopaReturnEvent(void);
extern void MBMasuMicReturnEvent(void);
extern void MBMasuMetalEvent(void);
extern void MBCapsuleMetalOnEvent(void);
extern void MBCapsuleMetalTimeGet(void);
extern void MBCapsuleBiriQShockEvent(void);
extern void MBCapsuleSnapShotEvent(void);
extern void MBCapsuleSnapShotEnableGet(void);
extern void MBCapsuleSnapShotHookSet(void);
extern void MBCapsuleBonusCoinGive(void);
extern void MBCapsuleCoinGive(void);
extern void MBCapsuleCoinGiveEvent(void);
extern void MBCapsuleCoinGiveCheck(void);
extern void MBCapsuleEventSet(void);
extern void MBCapsulePrevEventSet(void);
extern void MBCapsuleKinokoSai(void);
extern void fn_801F7CD8(void);
extern void fn_801F7CDC(void);
extern void fn_801F7CE0(void);
extern void fn_801F7CE8(void);
extern void fn_801F7D18(void);
extern void MBCapsuleObjectSetup(void);
extern void fn_801F7CF8(void);
extern void fn_801F7D00(void);
extern void fn_801F7D08(void);
extern void fn_801F7D10(void);
extern void MBCapsuleFuncSet(void);
extern void MBCapsulePlayerMotionCreate(void);
extern void MBCapsuleCommonMotionCreate(void);
extern void MBCapsuleCommonMotionKill(void);
extern void MBCapsuleModelCreate(void);
extern void MBCapsuleModelPosSet(void);
extern void MBCapsulePlayerPosSet(void);
extern void MBCapsuleSprCreate(void);
extern void MBCapsuleMalloc(void);
extern void MBCapsuleModelClose(void);
extern void MBCapsuleSprClose(void);
extern void MBCapsuleMallocClose(void);
extern void MBCapsuleExplodeEffCreate(void);
extern void MBCapsuleExhaustEffCreate(void);
extern void MBCapsuleExplodeEffUpdate(void);
extern void MBCapsuleExplodeEffKill(void);
extern void MBCapsuleExplodeEffAnimGet(void);
extern void MBCapsuleExplodeEffAnimSet(void);
extern void MBCapsuleExplodeEffAdd(void);
extern void MBCapsuleExplodeEffAdd2(void);
extern void MBCapsuleExplodeEffScaleSet(void);
extern void MBCapsuleKillerDustEffAdd(void);
extern void MBCapsuleExplodeEffCircleAdd(void);
extern void MBCapsuleDustCloudAdd(void);
extern void MBCapsuleDustExplodeAdd(void);
extern void MBCapsuleDustHeavyAdd(void);
extern void MBCapsuleDustMultiAdd(void);
extern void MBCapsuleBoostEffCreate(void);
extern void MBCapsuleBoostEffUpdate(void);
extern void MBCapsuleBoostEffKill(void);
extern void MBCapsuleBoostEffTimeGet(void);
extern void MBCapsuleBoostEffBlendModeSet(void);
extern void MBCapsuleBoostEffAdd(void);
extern void MBCapsuleSnowEffCreate(void);
extern void MBCapsuleSnowEffUpdate(void);
extern void MBCapsuleSnowEffKill(void);
extern void MBCapsuleSnowEffDispGet(void);
extern void MBCapsuleSnowEffAdd(void);
extern void MBCapsuleGlowEffCreate(void);
extern void MBCapsuleGlowFireEffCreate(void);
extern void MBCapsuleGlowEffCreate2(void);
extern void MBCapsuleGlowEffUpdate(void);
extern void MBCapsuleGlowEffKill(void);
extern void MBCapsuleGlowEffDispGet(void);
extern void MBCapsuleGlowEffPatSet(void);
extern void MBCapsuleGlowEffBlendModeSet(void);
extern void MBCapsuleGlowEffAnimSet(void);
extern void MBCapsuleGlowEffAnimSet2(void);
extern void MBCapsuleGlowEffAdd(void);
extern void MBCapsuleGlowEffColorSet(void);
extern void MBCapsuleGlowEffSzeSet(void);
extern void MBCapsuleKinokoGlowEffAdd(void);
extern void MBCapsuleKinokoGlowEffAdd2(void);
extern void MBCapsuleKinokoGlowEffTimeSet(void);
extern void MBCapsuleCoinGlowEffAdd(void);
extern void MBCapsuleBomheiGlowEffAdd(void);
extern void MBCapsuleFireEffCreate(void);
extern void MBCapsuleFireEffUpdate(void);
extern void MBCapsuleFireEffKill(void);
extern void MBCapsuleFireEffDispGet(void);
extern void MBCapsuleFireEffAdd(void);
extern void MBCapsuleFireEffAddMulti(void);
extern void MBCapsuleRingEffCreate(void);
extern void MBCapsuleRingHitEffCreate(void);
extern void MBCapsuleRingEffUpdate(void);
extern void MBCapsuleRingEffKill(void);
extern void MBCapsuleRingEffDispGet(void);
extern void MBCapsuleRingEffAdd(void);
extern void MBCapsuleRingHitEffAdd(void);
extern void MBCapsuleRingEffAnimSet(void);
extern void MBCapsuleElectricEffCreate(void);
extern void MBCapsuleElectricEffUpdate(void);
extern void MBCapsuleElectricEffKill(void);
extern void MBCapsuleElectricEffDispGet(void);
extern void MBCapsuleElectricEffAdd(void);
extern void MBCapsuleElectricEffModelSet(void);
extern void MBCapsuleStarEffCreate(void);
extern void MBCapsuleStarEffUpdate(void);
extern void MBCapsuleStarEffKill(void);
extern void MBCapsuleStarEffDraw(void);
extern void MBCapsuleStarEffAdd(void);
extern void MBCapsuleStarEffAlphaSet(void);
extern void MBCapsuleStarEffTransformSet(void);
extern void MBCapsuleShootEffCreate(void);
extern void MBCapsuleShootEffCreate2(void);
extern void MBCapsuleShootEffUpdate(void);
extern void MBCapsuleShootEffKill(void);
extern void MBCapsuleShootEffAdd(void);
extern void MBCapsuleShootEffTransformSet(void);
extern void MBCapsuleCoinEffCreate(void);
extern void MBCapsuleCoinEffUpdate(void);
extern void MBCapsuleCoinEffKill(void);
extern void MBCapsuleCoinEffNumGet(void);
extern void MBCapsuleCoinEffAdd(void);
extern void MBCapsuleCoinEffMaxYSet(void);
extern void MBCapsuleCoinShardEffAdd(void);
extern void MBCapsuleCoinGlowSet(void);
extern void MBCapsuleCoinAddExec(void);
extern void MBCapsuleLoseEffCreate(void);
extern void MBCapsuleLoseEffUpdate(void);
extern void MBCapsuleLoseEffKill(void);
extern void MBCapsuleLoseEffNumGet(void);
extern void MBCapsuleLoseEffObjAdd(void);
extern void MBCapsuleLoseEffAdd(void);
extern void MBCapsuleCoinManCreate(void);
extern void MBCapsuleCoinManUpdate(void);
extern void MBCapsuleCoinManKill(void);
extern void MBCapsuleCoinManNumGet(void);
extern void MBCapsuleCoinManObjAdd(void);
extern void MBCapsuleCoinManAdd2(void);
extern void MBCapsuleCoinManAdd(void);
extern void MBCapsuleStarManCreate(void);
extern void MBCapsuleStarManUpdate(void);
extern void MBCapsuleStarManKill(void);
extern void MBCapsuleStarManNumGet(void);
extern void MBCapsuleStarManObjAdd(void);
extern void MBCapsuleStarManAdd2(void);
extern void MBCapsuleStarManAdd(void);
extern void MBCapsuleVacuumEffCreate(void);
extern void MBCapsuleVacuumEffUpdate(void);
extern void MBCapsuleVacuumEffKill(void);
extern void MBCapsuleVacuumEffAdd(void);
extern void MBCapsuleVacuumEffTPLvlSet(void);
extern void MBCapsuleVacuumCoinCreate(void);
extern void MBCapsuleVacuumCoinReset(void);
extern void MBCapsuleVacuumCoinUpdate(void);
extern void MBCapsuleVacuumCoinNumGet(void);
extern void MBCapsuleVacuumCoinKill(void);
extern void MBCapsuleVacuumCoinPosSet(void);
extern void MBPlayerMoveObjInit(void);
extern void MBPlayerMoveHitCreate(void);
extern void MBPlayerMoveEjectCreate(void);
extern void MBPlayerMoveIdleCreate(void);
extern void MBPlayerMoveMinYSet(void);
extern void MBPlayerMoveVelSet(void);
extern void MBPlayerMoveObjExec(void);
extern void MBPlayerMoveObjCheck(void);
extern void MBPlayerMoveObjClose(void);
extern void MBPlayerMoveObjKill(void);
extern void MBCapsulePlayerSquishSet(void);
extern void MBCapsulePlayerSquishVibrateSet(void);
extern void MBCapsulePlayerStunSet(void);
extern void MBCapsulePlayerShockSet(void);
extern void MBCapsuleCullPlayerCheck(void);
extern void MBCapsuleCullCheck(void);
extern void MBCapsulePointCullCheck(void);
extern void MBCapsulePlayerMasuNumGet(void);
extern void MBCapsulePlayerNoSearch(void);
extern void MBCapsulePlayerOrderGet(void);
extern void MBCapsuleMasuNextGet(void);
extern void MBCapsuleMasuFireNextGet(void);
extern void MBCapsuleMasuPrevFlagGet(void);
extern void MBCapsuleMasuPrevGet(void);
extern void MBCapsuleComBestGet(void);
extern void MBCapsuleComMasuBestGet(void);
extern void MBCapsulePlayerBestGet(void);
extern void MBCapsulePlayerRankGet(void);
extern void MBCapsuleEffColorSet(void);
extern void MBCapsulePlayerMotShiftCheck(void);
extern void MBCapsulePlayerMotShiftSet(void);
extern void MBCapsulePlayerMotShiftWait(void);
extern void MBCapsuleModelMotionSet(void);
extern void MBCapsuleModelMotionUpdate(void);
extern void MBCapsulePlayerMotionSet(void);
extern void MBCapsulePlayerMotionSet2(void);
extern void MBCapsulePlayerMotionUpdate(void);
extern void MBCapsulePlayerIdleWait(void);
extern void MBCapsulePlayerRotate(void);
extern void MBCapsulePlayerIdleSet(void);
extern void MBCapsulePlayerWinPlay(void);
extern void MBCapsulePlayerLosePlay(void);
extern void MBCapsulePlayerWinPlay2(void);
extern void MBCapsulePlayerLosePlay2(void);
extern void MBCapsuleCoinDispExec(void);
extern void MBCapsuleMasuMoveCheck(void);
extern void MBCapsuleVibrate(void);
extern void MBCapsuleStatusDispSet(void);
extern void MBCapsuleDuelStatusOffSet(void);
extern void MBCapsuleDuelStatusOnSet(void);
extern void MBCapsuleDuelStatusDispSet(void);
extern void MBCapsuleStatusDispSetAll(void);
extern void MBCapsuleStatusDispCheck(void);
extern void MBCapsulePlayerCoinSubGet(void);
extern void MBCapsuleAngleWrap(void);
extern void MBCapsuleAngleLerp(void);
extern void MBCapsuleAngleSumLerp(void);
extern void MBCapsuleVecChase(void);
extern void MBCapsuleMtxChase(void);
extern void MBCapsuleVecRotGet(void);
extern void MBCapsuleColorLerp(void);
extern void MBCapsuleHermiteConstGet(void);
extern void MBCapsuleHermiteConstGet2(void);
extern void MBCapsuleHermiteGetV(void);
extern void MBCapsuleBezierGet(void);
extern void MBCapsuleBezierGetV(void);
extern void MBCapsuleBezierSlopeGet(void);
extern void MBCapsuleBezierNormGetV(void);
extern void MBShopEventEnableSet(void);
extern void MBShopInit(void);
extern void MBShopCreate(void);
extern void MBShopModelHookInit(void);
extern void MBShopMasuHookInit(void);
extern void MBShopMasuEvent(void);
extern void MBShopModelHookSet(void);
extern void MBShopMasuHookSet(void);
extern void MBShopBackObjCreate(void);
extern void MBShopBackMotObjCreate(void);
extern void MBShopModelGet(void);
extern void MBShopMasuModelGet(void);
extern void MBShopKoopaTimeEvent(void);
extern void MBShopKoopaCheck(void);
extern void MBShopVoicePlay(void);
extern void MBShopVoicePlayPos(void);
extern void MBCapsuleUse(void);
extern void fn_801E128C(void);
extern void fn_801E1290(void);
extern void MBCapsuleUseEffCreate(void);
extern void MBCapsuleUseEffModeGet(void);
extern void MBCapsuleUseEffPosGet(void);
extern void MBCapsuleUseEffCreate2(void);
extern void MBCapsuleThrow(void);
extern void MBCapsuleThrowCheck(void);
extern void MBCapsuleColCreate(void);
extern void MBCapsuleColCheck(void);
extern void MBCapsuleThrowEffCreate(void);
extern void MBCapsuleThrowEffCheck(void);
extern void MBCapsuleLaunchCreate(void);
extern void MBCapsuleLandCreate(void);
extern void MBCapsuleLandCreate2(void);
extern void MBCapsuleLaunchMasuCreate(void);
extern void MBCapsuleLaunchEventSet(void);
extern void MBCapsuleLaunchFadeSet(void);
extern void MBCapsuleThrowHookSet(void);
extern void MBCapsulePosSet(void);
extern void MBCapsulePosSetInit(void);
extern void MBCapsuleListInit(void);
extern void MBCapsuleListRead(void);
extern void MBCapsuleListCopy(void);
extern void MBCapsuleListDebug(void);
extern void MBCapsuleNumInc(void);
extern void MBCapsuleNumDebug(void);
extern void MBCapsuleValueMasuIdGet(void);
extern void MBCapsuleMasuIdGet(void);
extern void MBCapsuleValuePlayerIdGet(void);
extern void MBCapsuleMasuPlayerGet2(void);
extern void MBCapsuleMasuPlayerSet(void);
extern void MBCapsuleMasuParamSet(void);
extern void MBCapsuleMasuPlayerGet(void);
extern void MBCapsuleMasuPlayerNoGet(void);
extern void MBCapsuleUseModeGet(void);
extern void MBCapsuleImageTypeGet(void);
extern void MBCapsuleTrapCheck(void);
extern void MBCapsuleShopPriceGet(void);
extern void MBCapsuleSellPriceGet(void);
extern void MBCapsuleShopPriceMinGet(void);
extern void MBCapsuleMasuNewCheck(void);
extern void MBCapsuleSelectComGetHookSet(void);
extern void MBCapsuleSelectComResultGet(void);
extern void MBCapsuleSelectComGet(void);
extern void MBCapsuleRemoveComGet(void);
extern void MBCapsuleShopComGet(void);
extern void MBCapsuleThrowAdd(void);
extern void MBCapsuleTrapAdd(void);
extern void MBCapsuleMasuSet(void);
extern void MBCapsuleMdlDataNumGet(void);
extern void MBCapsuleDescMesGet(void);
extern void MBCapsuleUseMesGet(void);
extern void MBCapsuleNameGet(void);
extern void MBCapsuleMasuImageGet(void);
extern void MBCapsuleColorGet(void);
extern void MBCapsuleUseCostGet(void);
extern void MBCapsuleUseOffCheck(void);
extern void MBCapsuleValidCheck(void);
extern void MBCapsuleValidMasuNumGet(void);
extern void MBCapsuleValidBackMasuNumGet(void);
extern void MBCapsuleValidFrontMasuNumGet(void);
extern void MBCapsuleValidListGet(void);
extern void MBCapsuleNextGet(void);
extern void MBCapsuleShopListGet(void);
extern void MBCapsuleShuffleListGet(void);
extern void MBCapsuleBonusCoinGet(void);
extern void MBCapsuleDescWinCreate(void);
extern void MBCapsuleSpecialCheck(void);
extern void MBCapsuleCharSpecialGet(void);
extern void MBCapsuleSpecialReplace(void);
extern void MBCapsulePlace(void);
extern void MBCapsulePlayerPlace(void);
extern void MBCapsuleComCheck(void);
extern void MBCapsuleInit(void);
extern void MBCapsuleMdlCreate(void);
extern void MBCapsuleBorderCreate(void);
extern void MBCapsuleMdlKill(void);
extern void MBCapsuleBorderKill(void);
extern void MBCapsuleObjCreate(void);
extern void MBCapsuleObjKill(void);
extern void MBCapsuleObjPosSet(void);
extern void MBCapsuleObjRotSet(void);
extern void MBCapsuleObjScaleSet(void);
extern void MBCapsuleObjPosSetV(void);
extern void MBCapsuleObjRotSetV(void);
extern void MBCapsuleObjScaleSetV(void);
extern void MBCapsuleObjPosGet(void);
extern void MBCapsuleObjRotGet(void);
extern void MBCapsuleObjScaleGet(void);
extern void MBCapsuleObjLayerSet(void);
extern void MBCapsuleObjLayerGet(void);
extern void MBCapsuleObjAttrSet(void);
extern void MBCapsuleObjAttrReset(void);
extern void MBCapsuleObjDispSet(void);
extern void MBCapsuleObjAlphaSet(void);
extern void MBCapsuleObjMtxSet(void);
extern void MBCapsuleObjMtxGet(void);
extern void MBCapsuleRoulette(void);
extern void MBCapsuleCameraSet(void);
extern void MBCapsuleCameraCalc(void);
extern void MBCoinInit(void);
extern void MBCoinClose(void);
extern void MBCoinCollectEffCreate(void);
extern void MBCoin3EffCreate(void);
extern void MBCoinEffCreate(void);
extern void MBCoinDispPlayerCreate(void);
extern void MBCoinDispCreate(void);
extern void MBCoinDispKill(void);
extern void MBCoinDispKillCheck(void);
extern void MBCoinDispKillAllCheck(void);
extern void MBCoinAddProcExec(void);
extern void MBCoinAddAllProcExec(void);
extern void MBCoinAddExec(void);
extern void MBCoinAddAllExec(void);
extern void MBCoinObjCreate(void);
extern void MBCoinObjCreate2(void);
extern void MBCoinMdlCreate(void);
extern void MBCoinMdlCreate2(void);
extern void MBStarMdlCreate(void);
extern void MBStarMdlCreate2(void);
extern void MBCoinMdlNumDec(void);
extern void MBCoinMdlKill(void);
extern void MBCoinMdlGet(void);
extern void MBCoinMdlPosSet(void);
extern void MBCoinMdlPosSetV(void);
extern void MBCoinMdlRotSet(void);
extern void MBCoinMdlRotSetV(void);
extern void MBCoinMdlScaleSet(void);
extern void MBCoinMdlScaleSetV(void);
extern void MBCoinMdlAlphaSet(void);
extern void MBCoinMdlDispSet(void);
extern void MBCoinMdlLayerSet(void);
extern void MBCoinMdlMotSet(void);
extern void MBCoinMdlPosGet(void);
extern void MBCoinMdlRotGet(void);
extern void MBCoinMdlScaleGet(void);
extern void MBCoinMdlAlphaGet(void);
extern void MBCoinMdlDispGet(void);
extern void MBComChoiceLeftSet(void);
extern void MBComChoiceUpSet(void);
extern void MBComChoiceRightSet(void);
extern void MBComChoiceDownSet(void);
extern void MBComChoiceListDownSet(void);
extern void MBComChoiceListRightSet(void);
extern void MBComChoiceListSet(void);
extern void MBPauseConfig(void);
extern void MBPauseDispCopyKill(void);
extern void MBPauseDispCopyCreate(void);
extern void MBPausePadConfigEnableSet(void);
extern void MBPauseMicEnableSet(void);
extern void MBPadDStkRepGetAll(void);
extern void MBPadBtnDownGetAll(void);
extern void MBLast5Event(void);
extern void MBRedKoopaTypeChange(void);
extern void MBKoopaTimeEvent(void);
extern void MBKoopaTimeCameraSet(void);
extern void MBSaiInit(void);
extern void MBSaiPlayerExec(void);
extern void MBSaiTutorialExec(void);
extern void MBSaiMultiExec(void);
extern void MBSaiSingleExec(void);
extern void MBSaiChanceTradeExec(void);
extern void MBSaiChanceCharExec(void);
extern void MBSaiExec(void);
extern void MBSaiFadeSet(void);
extern void MBSaiKill(void);
extern void MBSaiClose(void);
extern void MBSaiKillCheck(void);
extern void MBSaiOtherKillCheck(void);
extern void MBSaiKillCheckAll(void);
extern void MBSaiResultGet(void);
extern void MBSaiOtherResultGet(void);
extern void MBSaiHitHookSet(void);
extern void MBSaiTypeGet(void);
extern void MBSaiTutorialNumSet(void);
extern void MBSaiTutorialNumGet(void);
extern void MBSaiValueNoGet(void);
extern void MBSaiNumKill(void);
extern void MBSaiNumTeamKill(void);
extern void MBSaiNumShrinkSet(void);
extern void MBSaiNumStopCheck(void);
extern void fn_8018F018(void);
extern void MBSaiSNpcNumCreate(void);
extern void MBSaiNumObjCreate(void);
extern void MBSaiMaxGet(void);
extern void MBSaiValueMaxGet(void);
extern void MBSaiPadBtnHookSet(void);
extern void MBSaiMotHookSet(void);
extern void MBSaiObjHit(void);
extern void MBSaiSNpcNumObjCreate(void);
extern void MBSaiSNpcNumKill(void);
extern void MBSaiSNpcNumDispSet(void);
extern void MBSaiSNpcNumSet(void);
extern void MBSaiSNpcNumPosSet(void);
extern void MBSaiSNpcNumOfsSet(void);
extern void MBSaiSNpcNumOfsGet(void);
extern void MBEffectOldInit(void);
extern void MBEffectOldClose(void);
extern void MBEffConfettiCreate(void);
extern void MBEffConfettiKill(void);
extern void MBEffConfettiReset(void);
extern void MBEffFadeOutSet(void);
extern void MBEffFadeCreate(void);
extern void MBEffFadeDoneCheck(void);
extern void MBEffFadeCheck(void);
extern void MBEffFadeCameraSet(void);
extern void MBGateInit(void);
extern void MBGateClose(void);
extern void MBGateCreate(void);
extern void MBGateMasuEvent(void);
extern void MBGateBattanSearch(void);
extern void MBGateBattanEvent(void);
extern void MBGateBattanKill(void);
extern void MBGuideInit(void);
extern void MBGuideCreateIn(void);
extern void MBGuideCreateFlag(void);
extern void MBGuideCreate(void);
extern void MBGuideKill(void);
extern void MBGuideEnd(void);
extern void MBGuideFadeIn(void);
extern void MBGuideFadeOut(void);
extern void MBGuideModelGet(void);
extern void MBGuideIdleCheck(void);
extern void MBGuideScreenSet(void);
extern void MBGuideMotionNextSet(void);
extern void MBGuideMotionSet(void);
extern void MBGuideMotionShiftSet(void);
extern void MBGuideMotionStop(void);
extern void MBGuideMotionCheck(void);
extern void MBGuideNoGet(void);
extern void MBGuideSpeakerNoGet(void);
extern void MBPauseWatchCreate(void);
extern void MBPauseWatchStop(void);
extern void MBKillCheck(void);
extern void MBPauseWatchProcGet(void);
extern void MBDataRead(void);
extern void MBObjectSetup(void);
extern void MBPauseFlagSet(void);
extern void MBPauseFlagReset(void);
extern void MBPauseFlagCheck(void);
extern void MBLightSet(void);
extern void MBLightReset(void);
extern void MBLightHookSet(void);
extern void MBDataDirReadAsync(void);
extern void MBDataAsyncWait(void);
extern void MBEventMgCheck(void);
extern void MBOvlCall(void);
extern void MBDataClose(void);
extern void MBPreTurnHookSet(void);
extern void MBPostTurnHookSet(void);
extern void MBKoopaMgReturnHookSet(void);
extern void fn_80152E4C(void);
extern void fn_80152E54(void);
extern void fn_80152E5C(void);
extern void fn_80152E64(void);
extern void MBKoopaTimeEventHookSet(void);
extern void MBScrollInit(void);
extern void MBScrollClose(void);
extern void MBScrollExec(void);
extern void MBScrollBeginHookSet(void);
extern void MBScrollHookSet(void);
extern void MBMapViewCameraSet(void);
extern void MBScrollCapsuleHookSet(void);
extern void MBMapViewHookSet(void);
extern void MBMapViewSprAdd(void);
extern void MBStarScrollExec(void);
extern void MBScrollCapsuleFullExec(void);
extern void MBMapViewSprKill(void);
extern void MBMasuInit(void);
extern void MBMasuClose(void);
extern void MBMasuWalkEndEvent(void);
extern void MBMasuDataRead(void);
extern void MBMasuWalkPreEvent(void);
extern void MBMasuWalkPostEvent(void);
extern void MBMasuWalkEnd(void);
extern void MBMasuWalk(void);
extern void MBMasuNextSet(void);
extern void MBMasuNextDispSet(void);
extern void MBMasuNumGet(void);
extern void MBMasuRawNumGet(void);
extern void MBMasuGet(void);
extern void MBMasuLayerSet(void);
extern void MBMasuLayerGet(void);
extern void MBMasuMoveFlagGet(void);
extern void MBMasuMoveFlagSet(void);
extern void MBMasuMoveFlagReset(void);
extern void MBMasuFlagGet(void);
extern void MBMasuFlagSet(void);
extern void MBMasuFlagReset(void);
extern void MBMasuEventValueGet(void);
extern void MBMasuEventBitGet(void);
extern void MBMasuTypeGet(void);
extern void MBMasuTypeSet(void);
extern void MBMasuTypeChange(void);
extern void MBMasuDispCheck(void);
extern void MBMasuCapsuleReset(void);
extern void MBMasuCapsuleSet(void);
extern void MBMasuCapsuleGet(void);
extern void MBMasuPosGet(void);
extern void MBMasuPosSet(void);
extern void MBMasuPosSetV(void);
extern void MBMasuCornerRotPosGet(void);
extern void MBMasuCornerPosGet(void);
extern void MBMasuRotGet(void);
extern void MBMasuRotSet(void);
extern void MBMasuRotSetV(void);
extern void MBMasuMtxGet(void);
extern void MBMasuMtxSet(void);
extern void MBMasuDispGet(void);
extern void MBMasuDispSet(void);
extern void MBMasuDispMoveReset(void);
extern void MBMasuDispMoveSet(void);
extern void MBMasuDispMoveGet(void);
extern void MBMasuDispFlagReset(void);
extern void MBMasuDispFlagSet(void);
extern void MBMasuDispFlagGet(void);
extern void MBMasuModelDispSet(void);
extern void MBMasuFlowerSkipSet(void);
extern void MBMasuFlowerSkipGet(void);
extern void MBMasuLinkGet(void);
extern void MBMasuLinkNumGet(void);
extern void MBMasuPathNoLoopCheck(void);
extern void MBMasuPathCheck(void);
extern void MBMasuMoveFlagFindLink(void);
extern void MBMasuMoveFlagMatchFindLink(void);
extern void MBMasuFlagFindLink(void);
extern void MBMasuFlagMatchFindLink(void);
extern void MBMasuTypeFindLink(void);
extern void MBMasuLinkSrcGet(void);
extern void MBMasuTypeSearch(void);
extern void MBMasuTypeSearchEnd(void);
extern void MBMasuMoveFlagSearch(void);
extern void MBMasuMoveFlagMatchSearch(void);
extern void MBMasuMoveFlagSearchEnd(void);
extern void MBMasuFlagSearch(void);
extern void MBMasuFlagMatchSearch(void);
extern void MBMasuFlagSearchEnd(void);
extern void MBMasuIdSearch(void);
extern void MBMasuIdSearchEnd(void);
extern void MBMasuTypeFindPath(void);
extern void MBMasuTypeFindPathEnd(void);
extern void MBMasuMoveFlagFindPath(void);
extern void MBMasuMoveFlagMatchFindPath(void);
extern void MBMasuMoveFlagMatchFindPathEnd(void);
extern void MBMasuFlagFindPath(void);
extern void MBMasuFlagMatchFindPath(void);
extern void MBMasuFlagMatchFindPathEnd(void);
extern void MBMasuTypeTblGet(void);
extern void MBMasuMoveFlagTblGet(void);
extern void MBMasuMoveFlagMatchTblGet(void);
extern void MBMasuFlagTblGet(void);
extern void MBMasuFlagMatchTblGet(void);
extern void MBMasuTypePathTblGet(void);
extern void MBMasuTypePathTblGetEnd(void);
extern void MBMasuMoveFlagPathLenGet(void);
extern void MBMasuMoveFlagMatchPathLenGet(void);
extern void MBMasuMoveFlagMatchPathLenGetEnd(void);
extern void MBMasuMoveFlagFindPath2(void);
extern void MBMasuFlagPathTblGet(void);
extern void MBMasuFlagPathTblGetEnd(void);
extern void MBMasuIdPathTblGet(void);
extern void MBMasuIdPathTblGetEnd(void);
extern void MBMasuWalkPostHookSet(void);
extern void MBMasuHatenaHookSet(void);
extern void MBMasuWalkPreHookSet(void);
extern void MBMasuPathCheckHookSet(void);
extern void MBMasuCapsuleDispSet(void);
extern void MBMasuCapsuleFadeOnSet(void);
extern void MBMasuSelfCapsulePassCheck(void);
extern void MBMasuSelfCapsuleLandCheck(void);
extern void fn_8017E8CC(void);
extern void MBMasuCapsuleLandExec(void);
extern void MBMasuPrizeReset(void);
extern void MBMasuPKinokoValueGet(void);
extern void MBCosTabInit(void);
extern void MBCosTabClose(void);
extern void MBRandMod(void);
extern void MBVecMagCheck(void);
extern void MBAngleAdd(void);
extern void MBAngleMoveTo(void);
extern void MBAngleWrap2(void);
extern void MBVecDistXZ(void);
extern void MBMtxLookAtCalc(void);
extern void MBAngleWrapV(void);
extern void MBAngleWrap(void);
extern void MBVecDistXZCheck(void);
extern void MBBezierCalc(void);
extern void MBBezierCalcV(void);
extern void MBBezierCalcVList(void);
extern void MBBezierCalcSlope(void);
extern void MBBezierCalcSlopeV(void);
extern void MBHermiteCalc(void);
extern void MBHermiteCalcV(void);
extern void MBHermiteCalcSlope(void);
extern void MB3Dto2D(void);
extern void MB2Dto3D(void);
extern void MB3DtoPosNorm(void);
extern void MBPosNormto3D(void);
extern void MBPosNormto2D(void);
extern void MBAngleLerp(void);
extern void MBAngleEaseOut(void);
extern void MBAngleEaseIn(void);
extern void MBModelObjBBoxGet(void);
extern void MBCosDeg(void);
extern void MBSinDeg(void);
extern void MBCosRad(void);
extern void MBSinRad(void);
extern void MBMtxRot(void);
extern void MBMtxRotZYX(void);
extern void MBMtxRotAxisDeg(void);
extern void MBMtxRotAxisRad(void);
extern void MBMtxRotXDeg(void);
extern void MBMtxRotXRad(void);
extern void MBMtxRotYDeg(void);
extern void MBMtxRotYRad(void);
extern void MBMtxRotZDeg(void);
extern void MBMtxRotZRad(void);
extern void MBMtxScaleRotXDeg(void);
extern void MBMtxScaleRotYDeg(void);
extern void MBMtxScaleRotZDeg(void);
extern void MBMtxRotTrigX(void);
extern void MBMtxRotTrigY(void);
extern void MBMtxRotTrigZ(void);
extern void MBMtxRotTrigScaleX(void);
extern void MBMtxRotTrigScaleY(void);
extern void MBMtxRotTrigScaleZ(void);
extern void MBMtxTransCat(void);
extern void MBModelCullInit(void);
extern void fn_80156210(void);
extern void fn_80156274(void);
extern void fn_8015643C(void);
extern void fn_80156604(void);
extern void fn_801567E0(void);
extern void fn_801569BC(void);
extern void fn_80156A14(void);
extern void MBTelopPlayerSkipCreate(void);
extern void MBTelopPlayerProc(void);
extern void MBTelopPlayerCreate(void);
extern void MBTelopCreate(void);
extern void MBTelopPlayerMain(void);
extern void MBTelopCheck(void);
extern void MBTelopTurnCreate(void);
extern void MBPadStkXGet(void);
extern void MBPadStkYGet(void);
extern void MBTauntInit(void);
extern void MBTauntClose(void);
extern void MBLanguageGet(void);
extern void MBLanguageSet(void);
extern void MBBoardDataNumGet(void);
extern void MBBoardDataDirRead(void);
extern void MBBoardARDirClose(void);
extern void MBKoopaTimeTelopCreate(void);
extern void MBKoopaTimeTelopCheck(void);
extern void MBKoopaTimeTelopPosSet(void);
extern void MBKoopaTimeTelopTPLvlSet(void);
extern void MBKoopaTimeTelopRise(void);
extern void MBKoopaTimeTelopDustStart(void);
extern void MBKoopaTimeTelopFocus(void);
extern void MBKoopaTimeTelopSprStart(void);
extern void MBKoopaTimeTelopKill(void);
extern void MBPadInit(void);
extern void MBPadRead(void);
extern void MBPadStkTypeGet(void);
extern void MBPadStkX(void);
extern void MBPadStkY(void);
extern void MBPadStkX2(void);
extern void MBPadStkY2(void);
extern void MBPadBtn(void);
extern void MBPadBtnDown(void);
extern void MBPadBtnRep(void);
extern void MBPadBtnA(void);
extern void MBPadBtnADown(void);
extern void MBPadBtnARep(void);
extern void MBPadBtnAOther(void);
extern void MBPadBtnADownOther(void);
extern void MBPadBtnARepOther(void);
extern void MBPadTurnStkX(void);
extern void MBPadTurnStkY(void);
extern void MBPadTurnBtn(void);
extern void MBPadTurnBtnDown(void);
extern void MBPadTurnBtnRep(void);
extern void MBModelInit(void);
extern void MBModelClose(void);
extern void MBModelKill(void);
extern void MBModelStub1(void);
extern void MBModelDataRead(void);
extern void MBModelCreate(void);
extern void MBModelDvdFileCreate(void);
extern void MBModelCharCreate(void);
extern void MBModelGet(void);
extern void MBModelDispGet(void);
extern void MBModelDispSet(void);
extern void MBModelCameraSet(void);
extern void MBModelLayerSet(void);
extern void MBModelLayerGet(void);
extern void MBModelLayerSetAll(void);
extern void MBModelIDGet(void);
extern void MBModelPosGet(void);
extern void MBModelPosSetV(void);
extern void MBModelPosSet(void);
extern void MBModelOffsetGet(void);
extern void MBModelOffsetSetV(void);
extern void MBModelOffsetSet(void);
extern void MBModelRotGet(void);
extern void MBModelRotSetV(void);
extern void MBModelRotSet(void);
extern void MBModelRotYGet(void);
extern void MBModelRotYSet(void);
extern void MBModelScaleGet(void);
extern void MBModelScaleSetV(void);
extern void MBModelScaleSet(void);
extern void MBModelMtxGet(void);
extern void MBModelMtxSet(void);
extern void MBModelAttrGet(void);
extern void MBModelAttrSet(void);
extern void MBModelAttrReset(void);
extern void MBModelAmbSet(void);
extern void MBModelAmbSetAll(void);
extern void MBModelAlphaGet(void);
extern void MBModelAlphaSet(void);
extern void MBModelTPLvlGet(void);
extern void MBModelTPLvlSet(void);
extern void MBModelFadeSet(void);
extern void MBModelZWriteOffSet(void);
extern void MBModelSePlay(void);
extern void MBMotionVoiceOnSet(void);
extern void MBModelCullRadiusSet(void);
extern void MBModelHookSet(void);
extern void MBModelHookReset(void);
extern void MBModelHookObjReset(void);
extern void MBMotionGet(void);
extern void MBMotionSet(void);
extern void MBMotionIDCurGet(void);
extern void MBMotionIDGet(void);
extern void MBMotionShiftSet(void);
extern void MBMotionShiftIDGet(void);
extern void MBMotionPlay(void);
extern void MBMotionShiftPlay(void);
extern void MBMotionIdleSet(void);
extern void MBMotionNoCreate(void);
extern void MBMotionNoDvdFileCreate(void);
extern void MBMotionCreate(void);
extern void MBMotionDvdFileCreate(void);
extern void MBMotionKill(void);
extern void MBMotionTimeGet(void);
extern void MBMotionTimeSet(void);
extern void MBMotionMaxTimeGet(void);
extern void MBMotionSpeedGet(void);
extern void MBMotionSpeedSet(void);
extern void MBMotionEndCheck(void);
extern void MBMotionStartEndSet(void);
extern void MBMotionLoopSet(void);
extern void MBMotionShapeSet(void);
extern void MBMotionShapeTimeGet(void);
extern void MBMotionShapeTimeSet(void);
extern void MBMotionShapeMaxTimeGet(void);
extern void MBMotionShapeSpeedGet(void);
extern void MBMotionShapeSpeedSet(void);
extern void MBMotionShapeEndCheck(void);
extern void MBMotionShapeStartEndSet(void);
extern void MBMotionClusterSet(void);
extern void MBMotionClusterNoSet(void);
extern void MBMotionClusterAttrGet(void);
extern void MBMotionClusterAttrSet(void);
extern void MBMotionClusterAttrReset(void);
extern void MBMotionClusterReset(void);
extern void MBMotionClusterSpeedGet(void);
extern void MBMotionClusterSpeedSet(void);
extern void MBMotionClusterTimeGet(void);
extern void MBMotionClusterTimeSet(void);
extern void MBMotionClusterMaxTimeGet(void);
extern void MBModelShadowSet(void);
extern void MBModelShadowReset(void);
extern void MBModelShadowMapSet(void);
extern void MBModelShadowMapReset(void);
extern void MBModelMasuHookSet(void);
extern void MBModelMasuHookAttrSet(void);
extern void MBModelMasuHookAttrReset(void);
extern void MBModelStub0(void);
extern void MBOpeningInit(void);
extern void MBOpeningEventExec(void);
extern void MBOpeningEventSingle(void);
extern void MBOpeningEvent(void);
extern void MBOpeningViewSet(void);
extern void MBOpeningNearFarSet(void);
extern void MBOpeningZoomGet(void);
extern void MBOpeningRotGet(void);
extern void MBOpeningPosGet(void);
extern void MBOpeningHelpHookSet(void);
extern void MBOpeningStarHookSet(void);
extern void MBOpeningGuideMdlIdGet(void);
extern void MBOpeningGuidePosRestore(void);
extern void MBOpeningCameraPosRestore(void);
extern void MBEffectInit(void);
extern void MBEffectClose(void);
extern void MBEffectCreate(void);
extern void MBEffectColorCreate(void);
extern void MBEffectKill(void);
extern void MBEffectHookSet(void);
extern void MBEffectAttrSet(void);
extern void MBEffectAttrReset(void);
extern void MBEffectDispSet2(void);
extern void MBEffectUnkTotalGet(void);
extern void MBEffectLink(void);
extern void MBEffectDispSet(void);
extern void MBEffectManCreate(void);
extern void MBEffectManKill(void);
extern void MBEffectManPosSet(void);
extern void MBEffectManVecSet(void);
extern void MBEffectManRotSet(void);
extern void MBEffectManAttrSet(void);
extern void MBEffectManAttrReset(void);
extern void MBEffectExBlendModeSet(void);
extern void MBPauseInit(void);
extern void MBPauseCreate(void);
extern void MBPauseStartCheck(void);
extern void MBPauseProcCheck(void);
extern void MBPauseDisableSet(void);
extern void MBPauseDisableGet(void);
extern void MBPauseHookPush(void);
extern void MBPauseHookPop(void);
extern void MBPauseSet(void);
extern void MBPauseDispSet(void);
extern void MBPauseDataDirGet(void);
extern void MBPauseDataNumGet(void);
extern void MBPlayerPlayerCheck(void);
extern void MBPlayerStatusEffSet(void);
extern void MBPlayerStatusEffGet(void);
extern void MBPlayerStatusEffReset(void);
extern void MBPlayerStatusEffCountGet(void);
extern void MBPlayerStatusEffCountSet(void);
extern void MBPlayerMetalSet(void);
extern void MBPlayerEffectSet(void);
extern void MBPlayerMetalColorSet(void);
extern void MBPlayerBiriQSet(void);
extern void MBPlayerGhostSet(void);
extern void MBPlayerInit(void);
extern void MBPlayerClose(void);
extern void MBTurnExec(void);
extern void MBTutorialTurnExec(void);
extern void MBPlayerSwap(void);
extern void MBTeamSwap(void);
extern void MBPlayerNameMesGet(void);
extern void MBPlayerNameGet(void);
extern void MBPlayerTagNameMesGet(void);
extern void MBPlayerColorGet(void);
extern void MBPlayerAmbSet(void);
extern void MBPlayerWorkGet(void);
extern void MBPlayerAllComCheck(void);
extern void MBPlayerModelGet(void);
extern void MBPlayerModelIDGet(void);
extern void MBPlayerDispSet(void);
extern void MBPlayerDispGet(void);
extern void MBPlayerLayerSet(void);
extern void MBPlayerCameraSet(void);
extern void MBPlayerCullRadiusSet(void);
extern void MBPlayerStubValSet(void);
extern void MBPlayerMtxSet(void);
extern void MBPlayerMtxGet(void);
extern void MBPlayerPosSet(void);
extern void MBPlayerPosSetV(void);
extern void MBPlayerPosGet(void);
extern void MBPlayerRotSet(void);
extern void MBPlayerRotSetV(void);
extern void MBPlayerRotGet(void);
extern void MBPlayerRotYSet(void);
extern void MBPlayerRotYGet(void);
extern void MBPlayerScaleSet(void);
extern void MBPlayerScaleSetV(void);
extern void MBPlayerScaleGet(void);
extern void MBPlayerCommonMotionCreate(void);
extern void MBPlayerCommonMotionKill(void);
extern void MBPlayerCommonMotionClose(void);
extern void MBPlayerMotionBackupGet(void);
extern void MBPlayerMotionEndCheck(void);
extern void MBPlayerMotionEndCheckAll(void);
extern void MBPlayerMotionEndWait(void);
extern void MBPlayerMotionMaxTimeGet(void);
extern void MBPlayerMotionTimeGet(void);
extern void MBPlayerMotionSet(void);
extern void MBPlayerMotionBackupSet(void);
extern void MBPlayerMotionVoiceOnSet(void);
extern void MBPlayerMotionShiftSet(void);
extern void MBPlayerMotionCreate(void);
extern void MBPlayerMotionKill(void);
extern void MBPlayerMotionSpeedSet(void);
extern void MBPlayerMotionTimeSet(void);
extern void MBPlayerMotionStartEndSet(void);
extern void MBPlayerModelAttrSet(void);
extern void MBPlayerModelAttrReset(void);
extern void MBPlayerMotIdleSet(void);
extern void MBPlayerRotateStart(void);
extern void MBPlayerRotateCheck(void);
extern void MBPlayerRotateCheckAll(void);
extern void MBPlayerRankGet(void);
extern void MBPlayerCapsuleUseGet(void);
extern void MBPlayerCapsuleUseSet(void);
extern void MBPlayerCapsuleRemove(void);
extern void MBPlayerCapsuleFind(void);
extern void MBPlayerCapsuleAdd(void);
extern void MBPlayerCapsuleNumGet(void);
extern void MBPlayerCapsuleGet(void);
extern void MBPlayerCapsuleMaxGet(void);
extern void MBPlayerCapsuleRemoveAll(void);
extern void MBPlayerCoinAdd(void);
extern void MBPlayerCoinSet(void);
extern void MBPlayerCoinGet(void);
extern void MBPlayerMaxCoinGet(void);
extern void MBPlayerStarAdd(void);
extern void MBPlayerStarSet(void);
extern void MBPlayerStarGet(void);
extern void MBPlayerGrpFind(void);
extern void MBPlayerGrpFindOther(void);
extern void MBPlayerGrpCoinSet(void);
extern void MBPlayerGrpCoinGet(void);
extern void MBPlayerGrpStarSet(void);
extern void MBPlayerGrpStarGet(void);
extern void MBPlayerGrpRankGet(void);
extern void MBPlayerGrpFindPlayer(void);
extern void MBPlayerGrpCapsuleGet(void);
extern void MBPlayerGrpCapsuleNumGet(void);
extern void MBPlayerGrpFindOpp(void);
extern void MBPlayerGrpGetSafe(void);
extern void MBPlayerGrpCheckSame(void);
extern void MBPlayerWalkSpeedGet(void);
extern void MBPlayerWalkExec(void);
extern void MBPlayerWalkMain(void);
extern void MBWalkNumCreateColor(void);
extern void MBWalkNumCreate(void);
extern void MBWalkNumKill(void);
extern void MBWalkNumDispSet(void);
extern void MBPlayerMasuWalkTo(void);
extern void MBPlayerMasuWalk(void);
extern void MBPlayerMasuWalkPos(void);
extern void MBPlayerMasuWalkSpeed(void);
extern void MBPlayerPosFixSnapSetAll(void);
extern void MBPlayerPosFix(void);
extern void MBPlayerPosFix2(void);
extern void MBPlayerCornerSet(void);
extern void MBPlayerPosFixCorner(void);
extern void MBPlayerPosFixAll(void);
extern void MBPlayerPosFixSnapSet(void);
extern void MBPlayerPosFixSnapGet(void);
extern void MBPlayerPosFixUnkFlagSet(void);
extern void MBPlayerPosFixCheck(void);
extern void MBPlayerBestPathGet(void);
extern void MBPlayerPosReset(void);
extern void MBPlayerPosResetAll(void);
extern void MBPlayerMasuCornerSet(void);
extern void MBPlayerMasuCornerGet(void);
extern void MBPlayerSaiMotExec(void);
extern void MBPlayerKettouCheck(void);
extern void MBPlayerBlackoutSet(void);
extern void MBPlayerBlackoutGet(void);
extern void MBPlayerWinLoseVoicePlay(void);
extern void MBPlayerVoicePanPlay(void);
extern void MBPlayerSePlay(void);
extern void MBPlayerPreTurnHookSet(void);
extern void MBPlayerPostTurnHookSet(void);
extern void MBPlayerWalkHookSet(void);
extern void MBPlayerSaiTypeGet(void);
extern void MBPlayerEarlyTurnHookSet(void);
extern void MBPlayerLateTurnHookSet(void);
extern void MBMasuBlueEvent(void);
extern void MBMasuRedEvent(void);
extern void MBMasuCapsuleCoinEvent(void);
extern void MBPlayerMoveFlagCheck(void);
extern void MBPlayerTeamWalkStart(void);
extern void MBPlayerMoveCheck(void);
extern void MBPlayerTeamMoveWait(void);
extern void MBPlayerTeamWalkWait(void);
extern void MBPlayerStopWait(void);
extern void MBPlayerTeamWalkStepGet(void);
extern void MBPlayerFlagSet(void);
extern void MBPlayerFlagReset(void);
extern void MBPlayerFlagGet(void);
extern void MBPlayerNoWalkSet(void);
extern void MBPlayerNoWalkGet(void);
extern void MBPlayerPosFixPosGet(void);
extern void MBPlayerMoveFlagTeamCheck(void);
extern void MBPlayerMoveFlagCheck2(void);
extern void MBPlayerMoveFlagTeamCheck2(void);
extern void MBPlayerGrpPlayerGet(void);
extern void MBPlayerGrpPlayerGetOther(void);
extern void MBPlayerOrderReset(void);
extern void MBPlayerOrderReturnReset(void);
extern void MBPlayerOtherGet(void);
extern void MBPlayerCmdProcCreate(void);
extern void MBPlayerCmdEnd(void);
extern void MBPlayerCmdProcStart(void);
extern void MBPlayerCmdProcWait(void);
extern void MBPlayerCmdMasuGet(void);
extern void MBPlayerCmdWaitPush(void);
extern void MBPlayerCmdAngleSetPush(void);
extern void MBPlayerCmdMotSetPush(void);
extern void MBPlayerCmdMoveToPush(void);
extern void MBPlayerCmdMoveToVPush(void);
extern void MBPlayerCmdMoveOfsPush(void);
extern void MBPlayerCmdMoveOfsVPush(void);
extern void MBPlayerCmdMoveToObjPush(void);
extern void MBPlayerCmdMasuJumpPush(void);
extern void MBPlayerCmdMasuFlagJumpPush(void);
extern void MBPlayerCmdCallPush(void);
extern void MBPlayerCmdSkipPush(void);
extern void MBPlayerCmdLoopPush(void);
extern void MBSingleCreate(void);
extern void MBSingleKill(void);
extern void MBSingleConfigSet(void);
extern void MBSingleWin(void);
extern void MBSingleStop(void);
extern void MBSingleQuit(void);
extern void MBBonusBlockInit(void);
extern void MBBonusBlockEvent(void);
extern void MBBonusBlockFadeSet(void);
extern void MBBonusBlockDispSet(void);
extern void MBMusPlay(void);
extern void MBMusFadeOut(void);
extern void MBMusFadeOutSpeed(void);
extern void MBMusStub(void);
extern void MBMusParamSet(void);
extern void MBMusPauseFadeOut(void);
extern void MBMusStatGet(void);
extern void MBMusChanGet(void);
extern void MBAudClose(void);
extern void MBAudInit(void);
extern void MBAudStub1(void);
extern void MBAudStub2(void);
extern void MBAudFXObjPause(void);
extern void MBMusBoardPlay(void);
extern void MBMusCheck(void);
extern void MBMusEndCheck(void);
extern void MBMusStopCheck(void);
extern void MBMusFadeCheck(void);
extern void MBMusPauseSet(void);
extern void MBMusJinglePlay(void);
extern void MBMusJingleWait(void);
extern void MBMusJingleStatGet(void);
extern void MBAudFXObjPlay(void);
extern void MBAudFXObjEmitterPlay(void);
extern void MBAudFXObjCreate(void);
extern void MBAudFXObjVolSet(void);
extern void MBAudFXObjPanning(void);
extern void MBAudFXObjKill(void);
extern void MBAudFXObjClose(void);
extern void MBAudFXObjEmitterSet(void);
extern void MBAudFXObjEmitterCreate(void);
extern void MBAudFXObjEmitterUpdate(void);
extern void MBAudFXObjRefSet(void);
extern void MBAudFXObjRepeatSet(void);
extern void MBAudFXPlay(void);
extern void MBAudFXStop(void);
extern void MBAudFXStopAll(void);
extern void MBAudFXPosPlay(void);
extern void MBAudFXPosPanGet(void);
extern void MBAudFXPosPanVolGet(void);
extern void MBAudFXEmitterPlay(void);
extern void MBAudFXVolSet(void);
extern void MBAudFXPanning(void);
extern void MBAudFXPosPanning(void);
extern void MBAudFXDelaySet(void);
extern void MBAudGuidePlay(void);
extern void MBMusBoardFadeOut(void);
extern void MBMusBoardFadeCheck(void);
extern void MBMasuStarExec(void);
extern void MBStarGetEvent(void);
extern void MBStarGetPosEvent(void);
extern void MBStarMapViewForceEvent(void);
extern void MBStarMapViewNextEvent(void);
extern void MBStarInit(void);
extern void MBStarClose(void);
extern void MBStarStub(void);
extern void MBStarNumSet(void);
extern void MBStarNumGet(void);
extern void MBStarFlagInit(void);
extern void MBStarFlagSet(void);
extern void MBStarFlagReset(void);
extern void MBStarFlagGet(void);
extern void MBStarNextNoSet(void);
extern void MBStarNoSet(void);
extern void MBStarNoRandGet(void);
extern void fn_80185378(void);
extern void MBStarMasuDispSet(void);
extern void MBStarDispSetAll(void);
extern void MBStarObjModelDispSetAll(void);
extern void MBStarMasuNextSet(void);
extern void MBStarObjReset(void);
extern void MBStarGetExec(void);
extern void MBStarGetTeamExec(void);
extern void MBStarMoveHookSet(void);
extern void MBStarMasuFuncSet(void);
extern void MBStarAddNumSet(void);
extern void MBStarObjCreate(void);
extern void MBStarObjPosSet(void);
extern void MBStarObjRotSet(void);
extern void MBStarObjScaleSet(void);
extern void MBStarObjPosSetV(void);
extern void MBStarObjRotSetV(void);
extern void MBStarObjScaleSetV(void);
extern void MBStarObjPosGet(void);
extern void MBStarObjRotGet(void);
extern void MBStarObjScaleGet(void);
extern void MBStarObjDispSet(void);
extern void MBStarObjDispFlagSet(void);
extern void MBStarObjKill(void);
extern void MBStarIdDispSetAll(void);
extern void MBStarIdDispSet(void);
extern void MBStarIdFind(void);
extern void MBZtarObjInit(void);
extern void MBZtarObjClose(void);
extern void MBZtarMasuNextSet(void);
extern void MBZtarGetEvent(void);
extern void MBZtarGetMainEvent(void);
extern void MBZtarObjCreate(void);
extern void MBZtarObjPosSet(void);
extern void MBZtarObjRotSet(void);
extern void MBZtarObjScaleSet(void);
extern void MBZtarObjPosSetV(void);
extern void MBZtarObjRotSetV(void);
extern void MBZtarObjScaleSetV(void);
extern void MBZtarObjPosGet(void);
extern void MBZtarObjRotGet(void);
extern void MBZtarObjScaleGet(void);
extern void MBZtarObjDispSet(void);
extern void MBZtarObjDispFlagSet(void);
extern void MBZtarObjKill(void);
extern void MBStarMapViewEvent(void);
extern void MBStatusInit(void);
extern void MBStatusClose(void);
extern void MBStatusReset(void);
extern void MBStatusDispGet(void);
extern void MBStatusDispSet(void);
extern void MBStatusDispFocusSet(void);
extern void MBStatusDispSetAll(void);
extern void MBStatusDispForceSet(void);
extern void MBStatusDispForceSetAll(void);
extern void MBStatusMoveCheck(void);
extern void MBStatusOffCheckAll(void);
extern void MBSprCreate(void);
extern void MBStatusPosGet(void);
extern void MBStatusNoPosGet(void);
extern void MBStatusCapsuleDispSet(void);
extern void MBStatusIconSet(void);
extern void MBSprNumSet(void);
extern void MBStatusMoveTo(void);
extern void MBStatusMoveSet(void);
extern void MBStatusPosOnGet(void);
extern void MBStatusPosOffGet(void);
extern void MBStatusRainbowSet(void);
extern void MBStatusColorSet(void);
extern void MBStatusColorAllSet(void);
extern void MBStatusColorGet(void);
extern void MBStatusLayoutSet(void);
extern void MBStatusCapsuleFocusSet(void);
extern void MBStatusNoGet(void);
extern void MBStatusNoMoveSet(void);
extern void MBStatusDispBackup(void);
extern void MBStatusDispRestoreForce(void);
extern void MBStatusDispRestore(void);
extern void MBStatusCharSwap(void);
extern void MBStatusFileGet(void);
extern void MBStatusAnimGet(void);
extern void MBStatusBankGet(void);
extern void MBStatusSprPriGet(void);
extern void MBStatusSprPosGet(void);
extern void MBStarLightSet(void);
extern void MBModelFadeCreate(void);
extern void MBModelFadeKill(void);
extern void MBModelFadeTexRotSet(void);
extern void MBModelFadeTexColorSet(void);
extern void MBModelMetalCreate(void);
extern void MBModelMetalKill(void);
extern void MBModelMetalTPLvlSet(void);
extern void MBModelMetalColorSet(void);
extern void MBModelBiriQCreate(void);
extern void MBModelBiriQKill(void);
extern void MBModelBiriQColorSet(void);
extern void MBModelGhostFbCopySizeGet(void);
extern void MBModelGhostCreate(void);
extern void MBModelGhostKill(void);
extern void MBModelGhostTPLvlSet(void);
extern void MBModelGhostColorSet(void);
extern void MBTutorialInit(void);
extern void MBTutorialCreate(void);
extern void MBTutorialExitReqGet(void);
extern void MBTutorialExitSet(void);
extern void MBTutorialExitOnSet(void);
extern void MBTutorialCall(void);
extern void MBTutorialMainFuncSet(void);
extern void MBTutorialSprCreate(void);
extern void MBTutorialSprDispOn(void);
extern void MBTutorialSprDispOff(void);
extern void MBTutorialSprKill(void);
extern void MBTutorialSprGrpSet(void);
extern void MBTutorialSprGrpKill(void);
extern void MBTutorialModelCreate(void);
extern void MBTutorialModelKill(void);
extern void MBTutorialGuideCreate(void);
extern void MBTutorialGuideGet(void);
extern void MBTutorialGuideClose(void);
extern void MBTutorialWinWait(void);
extern void MBTutorialWinClose(void);
extern void MBTutorialWinMesExec(void);
extern void MBTutorialWinCreate(void);
extern void MBTutorialWinMesMasuExec(void);
extern void MBTutorialWinKeyWait(void);
extern void MBTutorialViewSet(void);
extern void MBTutorialViewMasuSet(void);
extern void MBTutorialVSleep(void);
extern void MBTutorialCallEnd(void);
extern void MBTutorialCallWait(void);
extern void MBTutorialMultiCall(void);
extern void MBTutorialCallResult(void);
extern void MBTutorialMesCall(void);
extern void MBTutorialMesMasuCall(void);
extern void MBTutorialModeSet(void);
extern void MBTutorialModeGet(void);
extern void MBTutorialResultSet(void);
extern void MBTutorialSceneGet(void);
extern void MBTutorialTurnCall(void);
extern void MBTutorialGuideCall(void);
extern void MBTutorialCapsuleUseCall(void);
extern void MBTutorialMgCallExec(void);
extern void MBTutorialMgCallClose(void);
extern void MBWinInit(void);
extern void MBWinClose(void);
extern void MBWinCreate(void);
extern void MBWinCreateChoice(void);
extern void MBWinCreateHelp(void);
extern void MBWinCreateFrame(void);
extern void MBWinCreateBlank(void);
extern void MBWinCreateBlankFrame(void);
extern void MBWinKillAll(void);
extern void MBWinKill(void);
extern void MBTopWinKill(void);
extern void MBWinPosSet(void);
extern void MBTopWinPosSet(void);
extern void MBWinPosGet(void);
extern void MBTopWinPosGet(void);
extern void MBWinSizeSet(void);
extern void MBTopWinSizeSet(void);
extern void MBWinMesMaxSizeGet(void);
extern void MBTopWinMesMaxSizeGet(void);
extern void MBWinScaleSet(void);
extern void MBTopWinScaleSet(void);
extern void MBWinScaleGet(void);
extern void MBTopWinScaleGet(void);
extern void MBWinChoiceGet(void);
extern void MBTopWinChoiceGet(void);
extern void MBWinPause(void);
extern void MBTopWinPause(void);
extern void MBWinInsertMesSet(void);
extern void MBTopWinInsertMesSet(void);
extern void MBWinDoneCheck(void);
extern void MBTopWinDoneCheck(void);
extern void MBWinWait(void);
extern void MBTopWinWait(void);
extern void MBWinAttrSet(void);
extern void MBTopWinAttrSet(void);
extern void MBWinAttrReset(void);
extern void MBTopWinAttrReset(void);
extern void MBWinChoiceDisable(void);
extern void MBTopWinChoiceDisable(void);
extern void MBWinMesSpeedSet(void);
extern void MBTopWinMesSpeedSet(void);
extern void MBWinMesColSet(void);
extern void MBTopWinMesColSet(void);
extern void MBWinChoiceNowGet(void);
extern void MBTopWinChoiceNowGet(void);
extern void MBWinPriSet(void);
extern void MBTopWinPriSet(void);
extern void MBWinChoiceNowGet2(void);
extern void MBTopWinChoiceNowGet2(void);
extern void MBWinPlayerDisable(void);
extern void MBTopWinPlayerDisable(void);
extern void MBWinIDGet(void);
extern void MBTopWinIDGet(void);
extern void MBWinDispSet(void);
extern void MBTopWinDispSet(void);
extern void MBWinPauseHook(void);
extern void MBWinGet(void);
extern void MBWinCenterGet(void);
extern void MBWinCenterInsertGet(void);
extern void MBTopWinCenterInsertGet(void);
extern void MBWinPadTrigInsertMesSet(void);
extern void MBWinPadStkInsertMesSet(void);
extern void fn_801716AC(void);
extern void MBWipeSpecialInit(void);
extern void MBWipeSpecialClose(void);
extern void MBWipeSpecialKill(void);
extern void MBWipeWait(void);
extern void MBWipeCreate(void);
extern void MBWipeFadeOut(void);
extern void MBWipeFadeIn(void);
extern void MBWipeWhiteFadeOut(void);
extern void MBWipeWhiteFadeIn(void);
extern void MBWipeDissolveFadeOut(void);
extern void MBWipeDissolveFadeIn(void);
extern void MBWipeFadeOutTime(void);
extern void MBWipeFadeInTime(void);
extern void MBWipeWhiteFadeOutTime(void);
extern void MBWipeWhiteFadeInTime(void);
extern void MBWipeDissolveFadeOutTime(void);
extern void MBWipeDissolveFadeInTime(void);
extern void MBWipeSpecialCreate(void);
extern void MBWipeSpecialWait(void);
extern void MBWipeSpecialFadeOutCreate(void);
extern void MBWipeSpecialFadeInCreate(void);
extern void MBWipeSpecialStatGet(void);
extern void MBWipeFadeInMain(void);
extern void MBMgCallInit(void);
extern void MBMgCall(void);
extern void MBMgCallDuel(void);
extern void MBMgCallDonkey(void);
extern void MBMgCallKoopa(void);
extern void MBMgCallMic(void);
extern void MBMgCallLast(void);

asm void _kerjmp_OSDumpStopwatch(void) {
    nofralloc
    b OSDumpStopwatch
}
asm void _kerjmp_PSVECDotProduct(void) {
    nofralloc
    b PSVECDotProduct
}
asm void _kerjmp_PSVECDistance(void) {
    nofralloc
    b PSVECDistance
}
asm void _kerjmp_PSVECSquareDistance(void) {
    nofralloc
    b PSVECSquareDistance
}
asm void _kerjmp_VIGetDTVStatus(void) {
    nofralloc
    b VIGetDTVStatus
}
asm void _kerjmp_OSGetProgressiveMode(void) {
    nofralloc
    b OSGetProgressiveMode
}
asm void _kerjmp_OSSetProgressiveMode(void) {
    nofralloc
    b OSSetProgressiveMode
}
asm void _kerjmp_PSVECSubtract(void) {
    nofralloc
    b PSVECSubtract
}
asm void _kerjmp_PSMTXTranspose(void) {
    nofralloc
    b PSMTXTranspose
}
asm void _kerjmp_C_VECReflect(void) {
    nofralloc
    b C_VECReflect
}
asm void _kerjmp_PSMTXInvXpose(void) {
    nofralloc
    b PSMTXInvXpose
}
asm void _kerjmp_PSMTXRotRad(void) {
    nofralloc
    b PSMTXRotRad
}
asm void _kerjmp_PSMTXRotAxisRad(void) {
    nofralloc
    b PSMTXRotAxisRad
}
asm void _kerjmp_PSVECMag(void) {
    nofralloc
    b PSVECMag
}
asm void _kerjmp_PSVECScale(void) {
    nofralloc
    b PSVECScale
}
asm void _kerjmp_PSMTXMultVecSR(void) {
    nofralloc
    b PSMTXMultVecSR
}
asm void _kerjmp_C_QUATRotAxisRad(void) {
    nofralloc
    b C_QUATRotAxisRad
}
asm void _kerjmp_C_QUATMtx(void) {
    nofralloc
    b C_QUATMtx
}
asm void _kerjmp_C_QUATAdd(void) {
    nofralloc
    b C_QUATAdd
}
asm void _kerjmp_C_QUATSlerp(void) {
    nofralloc
    b C_QUATSlerp
}
asm void _kerjmp_fn_800A7F90(void) {
    nofralloc
    b fn_800A7F90
}
asm void _kerjmp_fn_800A7ED0(void) {
    nofralloc
    b fn_800A7ED0
}
asm void _kerjmp_PSMTXQuat(void) {
    nofralloc
    b PSMTXQuat
}
asm void _kerjmp_PSQUATMultiply(void) {
    nofralloc
    b PSQUATMultiply
}
asm void _kerjmp_fn_800A8004(void) {
    nofralloc
    b fn_800A8004
}
asm void _kerjmp_fn_800A7FB0(void) {
    nofralloc
    b fn_800A7FB0
}
asm void _kerjmp_fn_800A7F74(void) {
    nofralloc
    b fn_800A7F74
}
asm void _kerjmp_fn_800A7EF4(void) {
    nofralloc
    b fn_800A7EF4
}
asm void _kerjmp_OSTicksToCalendarTime(void) {
    nofralloc
    b OSTicksToCalendarTime
}
asm void _kerjmp_PSMTXTransApply(void) {
    nofralloc
    b PSMTXTransApply
}
asm void _kerjmp_PSMTXScaleApply(void) {
    nofralloc
    b PSMTXScaleApply
}
asm void _kerjmp_OSGetLanguage(void) {
    nofralloc
    b OSGetLanguage
}
asm void _kerjmp_PSMTXMultVecArraySR(void) {
    nofralloc
    b PSMTXMultVecArraySR
}
asm void _kerjmp_fn_800A7A8C(void) {
    nofralloc
    b fn_800A7A8C
}
asm void _kerjmp_SIGetTypeString(void) {
    nofralloc
    b SIGetTypeString
}
asm void _kerjmp_OSCheckActiveThreads(void) {
    nofralloc
    b OSCheckActiveThreads
}
asm void _kerjmp_OSGetThreadPriority(void) {
    nofralloc
    b OSGetThreadPriority
}
asm void _kerjmp_OSInitSemaphore(void) {
    nofralloc
    b OSInitSemaphore
}
asm void _kerjmp_OSIsThreadTerminated(void) {
    nofralloc
    b OSIsThreadTerminated
}
asm void _kerjmp_OSSignalSemaphore(void) {
    nofralloc
    b OSSignalSemaphore
}
asm void _kerjmp_OSWaitSemaphore(void) {
    nofralloc
    b OSWaitSemaphore
}
asm void _kerjmp_log(void) {
    nofralloc
    b log
}
asm void _kerjmp_exp(void) {
    nofralloc
    b exp
}
asm void _kerjmp_GXWaitDrawDone(void) {
    nofralloc
    b GXWaitDrawDone
}
asm void _kerjmp_GXProject(void) {
    nofralloc
    b GXProject
}
asm void _kerjmp_GXGetProjectionv(void) {
    nofralloc
    b GXGetProjectionv
}
asm void _kerjmp_GXGetViewportv(void) {
    nofralloc
    b GXGetViewportv
}
asm void _kerjmp_GXPixModeSync(void) {
    nofralloc
    b GXPixModeSync
}
asm void _kerjmp_GXSetIndTexOrder(void) {
    nofralloc
    b GXSetIndTexOrder
}
asm void _kerjmp_GXSetIndTexMtx(void) {
    nofralloc
    b GXSetIndTexMtx
}
asm void _kerjmp_GXSetTevIndWarp(void) {
    nofralloc
    b GXSetTevIndWarp
}
asm void _kerjmp_GXSetTexCoordScaleManually(void) {
    nofralloc
    b GXSetTexCoordScaleManually
}
asm void _kerjmp_GXSetTevIndTile(void) {
    nofralloc
    b GXSetTevIndTile
}
asm void _kerjmp_GXNtsc480Prog(void) {
    nofralloc
    b GXNtsc480Prog
}
asm void _kerjmp_GXNtsc480Int(void) {
    nofralloc
    b GXNtsc480Int
}
asm void _kerjmp_GXNtsc240Int(void) {
    nofralloc
    b GXNtsc240Int
}
asm void _kerjmp_GXSetVtxDescv(void) {
    nofralloc
    b GXSetVtxDescv
}
asm void _kerjmp_GXDrawSphere(void) {
    nofralloc
    b GXDrawSphere
}
asm void _kerjmp_GXDrawCylinder(void) {
    nofralloc
    b GXDrawCylinder
}
asm void _kerjmp_GXGetTexObjWidth(void) {
    nofralloc
    b GXGetTexObjWidth
}
asm void _kerjmp_GXGetTexObjHeight(void) {
    nofralloc
    b GXGetTexObjHeight
}
asm void _kerjmp_GXGetTexObjFmt(void) {
    nofralloc
    b GXGetTexObjFmt
}
asm void _kerjmp_GXGetTexObjData(void) {
    nofralloc
    b GXGetTexObjData
}
asm void _kerjmp_omSetStatBit(void) {
    nofralloc
    b omSetStatBit
}
asm void _kerjmp_GMesKillCheck(void) {
    nofralloc
    b GMesKillCheck
}
asm void _kerjmp_WipeCheckEnd(void) {
    nofralloc
    b WipeCheckEnd
}
asm void _kerjmp_WipeTypeGet(void) {
    nofralloc
    b WipeTypeGet
}
asm void _kerjmp_omMakeGroupEx(void) {
    nofralloc
    b omMakeGroupEx
}
asm void _kerjmp_omGetGroupMemberListEx(void) {
    nofralloc
    b omGetGroupMemberListEx
}
asm void _kerjmp_GMesDispSet(void) {
    nofralloc
    b GMesDispSet
}
asm void _kerjmp_GMesKill(void) {
    nofralloc
    b GMesKill
}
asm void _kerjmp_ClusterAdjustObject(void) {
    nofralloc
    b ClusterAdjustObject
}
asm void _kerjmp_printWin(void) {
    nofralloc
    b printWin
}
asm void _kerjmp_print8(void) {
    nofralloc
    b print8
}
asm void _kerjmp_HuSysVWaitSet(void) {
    nofralloc
    b HuSysVWaitSet
}
asm void _kerjmp_GMesGet(void) {
    nofralloc
    b GMesGet
}
asm void _kerjmp_omObjManPause(void) {
    nofralloc
    b omObjManPause
}
asm void _kerjmp_GMesInit(void) {
    nofralloc
    b GMesInit
}
asm void _kerjmp_GMesCreate(void) {
    nofralloc
    b GMesCreate
}
asm void _kerjmp_omDelObjEx(void) {
    nofralloc
    b omDelObjEx
}
asm void _kerjmp_GMesPosSet(void) {
    nofralloc
    b GMesPosSet
}
asm void _kerjmp_atan2(void) {
    nofralloc
    b atan2
}
asm void _kerjmp_atan2f(void) {
    nofralloc
    b atan2f
}
asm void _kerjmp_cos(void) {
    nofralloc
    b cos
}
asm void _kerjmp_GMesStatGet(void) {
    nofralloc
    b GMesStatGet
}
asm void _kerjmp_Center(void) {
    nofralloc
    b Center
}
asm void _kerjmp_CRotM(void) {
    nofralloc
    b CRotM
}
asm void _kerjmp_CenterM(void) {
    nofralloc
    b CenterM
}
asm void _kerjmp_CZoomM(void) {
    nofralloc
    b CZoomM
}
asm void _kerjmp_omOutViewMulti(void) {
    nofralloc
    b omOutViewMulti
}
asm void _kerjmp_omOutView(void) {
    nofralloc
    b omOutView
}
asm void _kerjmp_omAddObjEx(void) {
    nofralloc
    b omAddObjEx
}
asm void _kerjmp_omInitObjMan(void) {
    nofralloc
    b omInitObjMan
}
asm void _kerjmp_rand8(void) {
    nofralloc
    b rand8
}
asm void _kerjmp_frandmod(void) {
    nofralloc
    b frandmod
}
asm void _kerjmp_frandom(void) {
    nofralloc
    b frandom
}
asm void _kerjmp_SetDefLight(void) {
    nofralloc
    b SetDefLight
}
asm void _kerjmp_HuSetVecF(void) {
    nofralloc
    b HuSetVecF
}
asm void _kerjmp_HuSubVecF(void) {
    nofralloc
    b HuSubVecF
}
asm void _kerjmp_frandf(void) {
    nofralloc
    b frandf
}
asm void _kerjmp_GMesSprKill(void) {
    nofralloc
    b GMesSprKill
}
asm void _kerjmp_mtxRotCat(void) {
    nofralloc
    b mtxRotCat
}
asm void _kerjmp_MgScoreBoxInit(void) {
    nofralloc
    b MgScoreBoxInit
}
asm void _kerjmp_MgScoreBoxCreate(void) {
    nofralloc
    b MgScoreBoxCreate
}
asm void _kerjmp_MgScoreBoxCreateRound(void) {
    nofralloc
    b MgScoreBoxCreateRound
}
asm void _kerjmp_MgScoreBoxCreateChar(void) {
    nofralloc
    b MgScoreBoxCreateChar
}
asm void _kerjmp_MgScoreBoxCreateCharMulti(void) {
    nofralloc
    b MgScoreBoxCreateCharMulti
}
asm void _kerjmp_MgScoreBoxColorSet(void) {
    nofralloc
    b MgScoreBoxColorSet
}
asm void _kerjmp_MgScoreBoxCharColorSet(void) {
    nofralloc
    b MgScoreBoxCharColorSet
}
asm void _kerjmp_MgScoreBoxTPLvlSet(void) {
    nofralloc
    b MgScoreBoxTPLvlSet
}
asm void _kerjmp_MgScoreBoxPosSet(void) {
    nofralloc
    b MgScoreBoxPosSet
}
asm void _kerjmp_MgScoreBoxDispSet(void) {
    nofralloc
    b MgScoreBoxDispSet
}
asm void _kerjmp_GMesStrWinCreate(void) {
    nofralloc
    b GMesStrWinCreate
}
asm void _kerjmp_Hu3DCameraLayerHookSet(void) {
    nofralloc
    b Hu3DCameraLayerHookSet
}
asm void _kerjmp_Hu3DCameraLayerHookReset(void) {
    nofralloc
    b Hu3DCameraLayerHookReset
}
asm void _kerjmp_Hu3DLayerHookSet(void) {
    nofralloc
    b Hu3DLayerHookSet
}
asm void _kerjmp_Hu3DLayerHookReset(void) {
    nofralloc
    b Hu3DLayerHookReset
}
asm void _kerjmp_Hu3DNoSyncSet(void) {
    nofralloc
    b Hu3DNoSyncSet
}
asm void _kerjmp_Hu3DModelCreate(void) {
    nofralloc
    b Hu3DModelCreate
}
asm void _kerjmp_Hu3DModelLink(void) {
    nofralloc
    b Hu3DModelLink
}
asm void _kerjmp_Hu3DHookFuncCreate(void) {
    nofralloc
    b Hu3DHookFuncCreate
}
asm void _kerjmp_Hu3DModelPosSet(void) {
    nofralloc
    b Hu3DModelPosSet
}
asm void _kerjmp_Hu3DModelPosSetV(void) {
    nofralloc
    b Hu3DModelPosSetV
}
asm void _kerjmp_Hu3DModelRotSet(void) {
    nofralloc
    b Hu3DModelRotSet
}
asm void _kerjmp_Hu3DModelRotSetV(void) {
    nofralloc
    b Hu3DModelRotSetV
}
asm void _kerjmp_Hu3DModelScaleSet(void) {
    nofralloc
    b Hu3DModelScaleSet
}
asm void _kerjmp_Hu3DModelScaleSetV(void) {
    nofralloc
    b Hu3DModelScaleSetV
}
asm void _kerjmp_Hu3DModelPosGet(void) {
    nofralloc
    b Hu3DModelPosGet
}
asm void _kerjmp_Hu3DModelRotGet(void) {
    nofralloc
    b Hu3DModelRotGet
}
asm void _kerjmp_Hu3DModelScaleGet(void) {
    nofralloc
    b Hu3DModelScaleGet
}
asm void _kerjmp_Hu3DModelKill(void) {
    nofralloc
    b Hu3DModelKill
}
asm void _kerjmp_Hu3DModelAllKill(void) {
    nofralloc
    b Hu3DModelAllKill
}
asm void _kerjmp_Hu3DModelAttrSet(void) {
    nofralloc
    b Hu3DModelAttrSet
}
asm void _kerjmp_Hu3DModelAttrReset(void) {
    nofralloc
    b Hu3DModelAttrReset
}
asm void _kerjmp_Hu3DModelAttrGet(void) {
    nofralloc
    b Hu3DModelAttrGet
}
asm void _kerjmp_Hu3DModelMotionAttrGet(void) {
    nofralloc
    b Hu3DModelMotionAttrGet
}
asm void _kerjmp_Hu3DBGColorSet(void) {
    nofralloc
    b Hu3DBGColorSet
}
asm void _kerjmp_Hu3DModelCameraSet(void) {
    nofralloc
    b Hu3DModelCameraSet
}
asm void _kerjmp_Hu3DModelLayerSet(void) {
    nofralloc
    b Hu3DModelLayerSet
}
asm void _kerjmp_Hu3DModelTPLvlSet(void) {
    nofralloc
    b Hu3DModelTPLvlSet
}
asm void _kerjmp_Hu3DModelHookSet(void) {
    nofralloc
    b Hu3DModelHookSet
}
asm void _kerjmp_Hu3DModelHookReset(void) {
    nofralloc
    b Hu3DModelHookReset
}
asm void _kerjmp_Hu3DModelHookObjReset(void) {
    nofralloc
    b Hu3DModelHookObjReset
}
asm void _kerjmp_Hu3DModelAmbSet(void) {
    nofralloc
    b Hu3DModelAmbSet
}
asm void _kerjmp_Hu3DModelShadowDispOn(void) {
    nofralloc
    b Hu3DModelShadowDispOn
}
asm void _kerjmp_Hu3DModelShadowDispOff(void) {
    nofralloc
    b Hu3DModelShadowDispOff
}
asm void _kerjmp_Hu3DModelProjectionSet(void) {
    nofralloc
    b Hu3DModelProjectionSet
}
asm void _kerjmp_Hu3DModelProjectionReset(void) {
    nofralloc
    b Hu3DModelProjectionReset
}
asm void _kerjmp_Hu3DModelObjPosGet(void) {
    nofralloc
    b Hu3DModelObjPosGet
}
asm void _kerjmp_Hu3DModelObjMtxGet(void) {
    nofralloc
    b Hu3DModelObjMtxGet
}
asm void _kerjmp_Hu3DModelHiliteTypeSet(void) {
    nofralloc
    b Hu3DModelHiliteTypeSet
}
asm void _kerjmp_Hu3DModelReflectTypeSet(void) {
    nofralloc
    b Hu3DModelReflectTypeSet
}
asm void _kerjmp_Hu3DModelHiliteMapSet(void) {
    nofralloc
    b Hu3DModelHiliteMapSet
}
asm void _kerjmp_Hu3DReflectModelSet(void) {
    nofralloc
    b Hu3DReflectModelSet
}
asm void _kerjmp_Hu3DModelMatHookSet(void) {
    nofralloc
    b Hu3DModelMatHookSet
}
asm void _kerjmp_Hu3DModelDebug(void) {
    nofralloc
    b Hu3DModelDebug
}
asm void _kerjmp_Hu3DModelMtxSet(void) {
    nofralloc
    b Hu3DModelMtxSet
}
asm void _kerjmp_Hu3DModelMtxGet(void) {
    nofralloc
    b Hu3DModelMtxGet
}
asm void _kerjmp_Hu3DModelShadowMapColorSet(void) {
    nofralloc
    b Hu3DModelShadowMapColorSet
}
asm void _kerjmp_Hu3DModelShadowMapObjColorSet(void) {
    nofralloc
    b Hu3DModelShadowMapObjColorSet
}
asm void _kerjmp_Hu3DModelDieCreate(void) {
    nofralloc
    b Hu3DModelDieCreate
}
asm void _kerjmp_Hu3DModelLinkDieCreate(void) {
    nofralloc
    b Hu3DModelLinkDieCreate
}
asm void _kerjmp_Hu3DBloomCreate(void) {
    nofralloc
    b Hu3DBloomCreate
}
asm void _kerjmp_Hu3DBloomSet(void) {
    nofralloc
    b Hu3DBloomSet
}
asm void _kerjmp_Hu3DBloomFadeSet(void) {
    nofralloc
    b Hu3DBloomFadeSet
}
asm void _kerjmp_tevStageNum(void) {
    nofralloc
    b tevStageNum
}
asm void _kerjmp_texGenNum(void) {
    nofralloc
    b texGenNum
}
asm void _kerjmp_Hu3DModelImmDrawInit(void) {
    nofralloc
    b Hu3DModelImmDrawInit
}
asm void _kerjmp_Hu3DModelImmDrawEnd(void) {
    nofralloc
    b Hu3DModelImmDrawEnd
}
asm void _kerjmp_Hu3DModelImmDraw(void) {
    nofralloc
    b Hu3DModelImmDraw
}
asm void _kerjmp_HuPadInit(void) {
    nofralloc
    b HuPadInit
}
asm void _kerjmp_HuPadRead(void) {
    nofralloc
    b HuPadRead
}
asm void _kerjmp_HuPadRumbleSet(void) {
    nofralloc
    b HuPadRumbleSet
}
asm void _kerjmp_HuPadRumbleStop(void) {
    nofralloc
    b HuPadRumbleStop
}
asm void _kerjmp_HuPadRumbleAllStop(void) {
    nofralloc
    b HuPadRumbleAllStop
}
asm void _kerjmp_HuPadStatGet(void) {
    nofralloc
    b HuPadStatGet
}
asm void _kerjmp_HuPadRumbleGet(void) {
    nofralloc
    b HuPadRumbleGet
}
asm void _kerjmp_HuPadStkDirGet(void) {
    nofralloc
    b HuPadStkDirGet
}
asm void _kerjmp_HuPadSubStkDirGet(void) {
    nofralloc
    b HuPadSubStkDirGet
}
asm void _kerjmp_Hu3DCameraCreate(void) {
    nofralloc
    b Hu3DCameraCreate
}
asm void _kerjmp_Hu3DCameraPerspectiveSet(void) {
    nofralloc
    b Hu3DCameraPerspectiveSet
}
asm void _kerjmp_Hu3DCameraViewportSet(void) {
    nofralloc
    b Hu3DCameraViewportSet
}
asm void _kerjmp_Hu3DCameraScissorSet(void) {
    nofralloc
    b Hu3DCameraScissorSet
}
asm void _kerjmp_Hu3DCameraPosSet(void) {
    nofralloc
    b Hu3DCameraPosSet
}
asm void _kerjmp_Hu3DCameraKill(void) {
    nofralloc
    b Hu3DCameraKill
}
asm void _kerjmp_Hu3DCameraPosGet(void) {
    nofralloc
    b Hu3DCameraPosGet
}
asm void _kerjmp_Hu3DCameraPosSetV(void) {
    nofralloc
    b Hu3DCameraPosSetV
}
asm void _kerjmp_Hu3DCameraAllKill(void) {
    nofralloc
    b Hu3DCameraAllKill
}
asm void _kerjmp_Hu3DCameraSet(void) {
    nofralloc
    b Hu3DCameraSet
}
asm void _kerjmp_Hu3DCameraMotionOn(void) {
    nofralloc
    b Hu3DCameraMotionOn
}
asm void _kerjmp_Hu3DCameraMotionStart(void) {
    nofralloc
    b Hu3DCameraMotionStart
}
asm void _kerjmp_Hu3DCameraMotionOff(void) {
    nofralloc
    b Hu3DCameraMotionOff
}
asm void _kerjmp_Hu3DModelCameraCreate(void) {
    nofralloc
    b Hu3DModelCameraCreate
}
asm void _kerjmp_Hu3DModelCameraInfoSet(void) {
    nofralloc
    b Hu3DModelCameraInfoSet
}
asm void _kerjmp_Hu3DCameraPerspectiveGet(void) {
    nofralloc
    b Hu3DCameraPerspectiveGet
}
asm void _kerjmp_Hu3DCameraReflectCreate(void) {
    nofralloc
    b Hu3DCameraReflectCreate
}
asm void _kerjmp_Hu3DCameraReflectKill(void) {
    nofralloc
    b Hu3DCameraReflectKill
}
asm void _kerjmp_Hu3DLighInit(void) {
    nofralloc
    b Hu3DLighInit
}
asm void _kerjmp_Hu3DGLightCreate(void) {
    nofralloc
    b Hu3DGLightCreate
}
asm void _kerjmp_Hu3DGLightCreateV(void) {
    nofralloc
    b Hu3DGLightCreateV
}
asm void _kerjmp_Hu3DGLightKill(void) {
    nofralloc
    b Hu3DGLightKill
}
asm void _kerjmp_Hu3DLightAllKill(void) {
    nofralloc
    b Hu3DLightAllKill
}
asm void _kerjmp_Hu3DLightSet(void) {
    nofralloc
    b Hu3DLightSet
}
asm void _kerjmp_Hu3DGLightSpotSet(void) {
    nofralloc
    b Hu3DGLightSpotSet
}
asm void _kerjmp_Hu3DGLightInfinitytSet(void) {
    nofralloc
    b Hu3DGLightInfinitytSet
}
asm void _kerjmp_Hu3DGLightPointSet(void) {
    nofralloc
    b Hu3DGLightPointSet
}
asm void _kerjmp_Hu3DGLightColorSet(void) {
    nofralloc
    b Hu3DGLightColorSet
}
asm void _kerjmp_Hu3DGLightPosSetV(void) {
    nofralloc
    b Hu3DGLightPosSetV
}
asm void _kerjmp_Hu3DGLightPosSet(void) {
    nofralloc
    b Hu3DGLightPosSet
}
asm void _kerjmp_Hu3DGLightPosAimSetV(void) {
    nofralloc
    b Hu3DGLightPosAimSetV
}
asm void _kerjmp_Hu3DGLightPosAimSet(void) {
    nofralloc
    b Hu3DGLightPosAimSet
}
asm void _kerjmp_Hu3DGLightStaticSet(void) {
    nofralloc
    b Hu3DGLightStaticSet
}
asm void _kerjmp_Hu3DLLightParamGet(void) {
    nofralloc
    b Hu3DLLightParamGet
}
asm void _kerjmp_Hu3DGLightParamGet(void) {
    nofralloc
    b Hu3DGLightParamGet
}
asm void _kerjmp_Hu3DGLightPosAngleSet(void) {
    nofralloc
    b Hu3DGLightPosAngleSet
}
asm void _kerjmp_Hu3DModelLightBitSet(void) {
    nofralloc
    b Hu3DModelLightBitSet
}
asm void _kerjmp_Hu3DModelLightBitReset(void) {
    nofralloc
    b Hu3DModelLightBitReset
}
asm void _kerjmp_Hu3DModelLightInfoSet(void) {
    nofralloc
    b Hu3DModelLightInfoSet
}
asm void _kerjmp_Hu3DModelLightIdGet(void) {
    nofralloc
    b Hu3DModelLightIdGet
}
asm void _kerjmp_Hu3DReflectMapSet(void) {
    nofralloc
    b Hu3DReflectMapSet
}
asm void _kerjmp_Hu3DReflectNoSet(void) {
    nofralloc
    b Hu3DReflectNoSet
}
asm void _kerjmp_Hu3DFogSet(void) {
    nofralloc
    b Hu3DFogSet
}
asm void _kerjmp_Hu3DFogClear(void) {
    nofralloc
    b Hu3DFogClear
}
asm void _kerjmp_Hu3DModelObjPtrGet(void) {
    nofralloc
    b Hu3DModelObjPtrGet
}
asm void _kerjmp_Hu3DModelShadowSet(void) {
    nofralloc
    b Hu3DModelShadowSet
}
asm void _kerjmp_Hu3DModelShadowReset(void) {
    nofralloc
    b Hu3DModelShadowReset
}
asm void _kerjmp_Hu3DShadowCreate(void) {
    nofralloc
    b Hu3DShadowCreate
}
asm void _kerjmp_Hu3DShadowPosSet(void) {
    nofralloc
    b Hu3DShadowPosSet
}
asm void _kerjmp_Hu3DShadowTPLvlSet(void) {
    nofralloc
    b Hu3DShadowTPLvlSet
}
asm void _kerjmp_Hu3DShadowColSet(void) {
    nofralloc
    b Hu3DShadowColSet
}
asm void _kerjmp_Hu3DShadowMultiCreate(void) {
    nofralloc
    b Hu3DShadowMultiCreate
}
asm void _kerjmp_Hu3DShadowMultiPosSet(void) {
    nofralloc
    b Hu3DShadowMultiPosSet
}
asm void _kerjmp_Hu3DShadowMultiSizeSet(void) {
    nofralloc
    b Hu3DShadowMultiSizeSet
}
asm void _kerjmp_Hu3DShadowMultiColSet(void) {
    nofralloc
    b Hu3DShadowMultiColSet
}
asm void _kerjmp_Hu3DShadowMultiTPLvlSet(void) {
    nofralloc
    b Hu3DShadowMultiTPLvlSet
}
asm void _kerjmp_Hu3DModelShadowMapSet(void) {
    nofralloc
    b Hu3DModelShadowMapSet
}
asm void _kerjmp_Hu3DModelShadowMapObjSet(void) {
    nofralloc
    b Hu3DModelShadowMapObjSet
}
asm void _kerjmp_Hu3DModelShadowMapObjReset(void) {
    nofralloc
    b Hu3DModelShadowMapObjReset
}
asm void _kerjmp_Hu3DModelShadowMapReset(void) {
    nofralloc
    b Hu3DModelShadowMapReset
}
asm void _kerjmp_Hu3DShadowSizeSet(void) {
    nofralloc
    b Hu3DShadowSizeSet
}
asm void _kerjmp_Hu3DMipMapSet(void) {
    nofralloc
    b Hu3DMipMapSet
}
asm void _kerjmp_Hu3DModelClusterAttrSet(void) {
    nofralloc
    b Hu3DModelClusterAttrSet
}
asm void _kerjmp_Hu3DModelClusterAttrReset(void) {
    nofralloc
    b Hu3DModelClusterAttrReset
}
asm void _kerjmp_Hu3DLLightCreate(void) {
    nofralloc
    b Hu3DLLightCreate
}
asm void _kerjmp_Hu3DLLightCreateV(void) {
    nofralloc
    b Hu3DLLightCreateV
}
asm void _kerjmp_Hu3DLLightSpotSet(void) {
    nofralloc
    b Hu3DLLightSpotSet
}
asm void _kerjmp_Hu3DLLightInfinitytSet(void) {
    nofralloc
    b Hu3DLLightInfinitytSet
}
asm void _kerjmp_Hu3DLLightPointSet(void) {
    nofralloc
    b Hu3DLLightPointSet
}
asm void _kerjmp_Hu3DLLightKill(void) {
    nofralloc
    b Hu3DLLightKill
}
asm void _kerjmp_Hu3DLLightColorSet(void) {
    nofralloc
    b Hu3DLLightColorSet
}
asm void _kerjmp_Hu3DLLightPosSetV(void) {
    nofralloc
    b Hu3DLLightPosSetV
}
asm void _kerjmp_Hu3DLLightPosSet(void) {
    nofralloc
    b Hu3DLLightPosSet
}
asm void _kerjmp_Hu3DLLightPosAimSetV(void) {
    nofralloc
    b Hu3DLLightPosAimSetV
}
asm void _kerjmp_Hu3DLLightPosAimSet(void) {
    nofralloc
    b Hu3DLLightPosAimSet
}
asm void _kerjmp_Hu3DLLightStaticSet(void) {
    nofralloc
    b Hu3DLLightStaticSet
}
asm void _kerjmp_Hu3DLLightPosAngleSet(void) {
    nofralloc
    b Hu3DLLightPosAngleSet
}
asm void _kerjmp_Hu3DShineSet(void) {
    nofralloc
    b Hu3DShineSet
}
asm void _kerjmp_Hu3DObjHiliteMapSet(void) {
    nofralloc
    b Hu3DObjHiliteMapSet
}
asm void _kerjmp_Hu3DAnimInit(void) {
    nofralloc
    b Hu3DAnimInit
}
asm void _kerjmp_Hu3DAnimCreate(void) {
    nofralloc
    b Hu3DAnimCreate
}
asm void _kerjmp_Hu3DAnimAnimSet(void) {
    nofralloc
    b Hu3DAnimAnimSet
}
asm void _kerjmp_Hu3DAnimLink(void) {
    nofralloc
    b Hu3DAnimLink
}
asm void _kerjmp_Hu3DAnimKill(void) {
    nofralloc
    b Hu3DAnimKill
}
asm void _kerjmp_Hu3DAnimAllKill(void) {
    nofralloc
    b Hu3DAnimAllKill
}
asm void _kerjmp_Hu3DAnimSet(void) {
    nofralloc
    b Hu3DAnimSet
}
asm void _kerjmp_Hu3DAnimExec(void) {
    nofralloc
    b Hu3DAnimExec
}
asm void _kerjmp_Hu3DAnimAttrSet(void) {
    nofralloc
    b Hu3DAnimAttrSet
}
asm void _kerjmp_Hu3DAnimAttrReset(void) {
    nofralloc
    b Hu3DAnimAttrReset
}
asm void _kerjmp_Hu3DAnimSpeedSet(void) {
    nofralloc
    b Hu3DAnimSpeedSet
}
asm void _kerjmp_Hu3DAnimBankSet(void) {
    nofralloc
    b Hu3DAnimBankSet
}
asm void _kerjmp_Hu3DAnmNoSet(void) {
    nofralloc
    b Hu3DAnmNoSet
}
asm void _kerjmp_Hu3DTexScrollCreate(void) {
    nofralloc
    b Hu3DTexScrollCreate
}
asm void _kerjmp_Hu3DTexScrollPosSet(void) {
    nofralloc
    b Hu3DTexScrollPosSet
}
asm void _kerjmp_Hu3DTexScrollPosMoveSet(void) {
    nofralloc
    b Hu3DTexScrollPosMoveSet
}
asm void _kerjmp_Hu3DTexScrollRotSet(void) {
    nofralloc
    b Hu3DTexScrollRotSet
}
asm void _kerjmp_Hu3DTexScrollRotMoveSet(void) {
    nofralloc
    b Hu3DTexScrollRotMoveSet
}
asm void _kerjmp_Hu3DTexScrollKill(void) {
    nofralloc
    b Hu3DTexScrollKill
}
asm void _kerjmp_Hu3DTexScrollAllKill(void) {
    nofralloc
    b Hu3DTexScrollAllKill
}
asm void _kerjmp_Hu3DTexScrollPauseDisableSet(void) {
    nofralloc
    b Hu3DTexScrollPauseDisableSet
}
asm void _kerjmp_Hu3DParticleCreate(void) {
    nofralloc
    b Hu3DParticleCreate
}
asm void _kerjmp_Hu3DParticleScaleSet(void) {
    nofralloc
    b Hu3DParticleScaleSet
}
asm void _kerjmp_Hu3DParticleZRotSet(void) {
    nofralloc
    b Hu3DParticleZRotSet
}
asm void _kerjmp_Hu3DParticleColSet(void) {
    nofralloc
    b Hu3DParticleColSet
}
asm void _kerjmp_Hu3DParticleTPLvlSet(void) {
    nofralloc
    b Hu3DParticleTPLvlSet
}
asm void _kerjmp_Hu3DParticleBlendModeSet(void) {
    nofralloc
    b Hu3DParticleBlendModeSet
}
asm void _kerjmp_Hu3DParticleHookSet(void) {
    nofralloc
    b Hu3DParticleHookSet
}
asm void _kerjmp_Hu3DParticleCntSet(void) {
    nofralloc
    b Hu3DParticleCntSet
}
asm void _kerjmp_Hu3DParticleAttrSet(void) {
    nofralloc
    b Hu3DParticleAttrSet
}
asm void _kerjmp_Hu3DParticleAttrReset(void) {
    nofralloc
    b Hu3DParticleAttrReset
}
asm void _kerjmp_Hu3DParticleAnimModeSet(void) {
    nofralloc
    b Hu3DParticleAnimModeSet
}
asm void _kerjmp_Hu3DParManInit(void) {
    nofralloc
    b Hu3DParManInit
}
asm void _kerjmp_Hu3DParManCreate(void) {
    nofralloc
    b Hu3DParManCreate
}
asm void _kerjmp_Hu3DParManKill(void) {
    nofralloc
    b Hu3DParManKill
}
asm void _kerjmp_Hu3DParManAllKill(void) {
    nofralloc
    b Hu3DParManAllKill
}
asm void _kerjmp_Hu3DParManPtrGet(void) {
    nofralloc
    b Hu3DParManPtrGet
}
asm void _kerjmp_Hu3DParManAttrSet(void) {
    nofralloc
    b Hu3DParManAttrSet
}
asm void _kerjmp_Hu3DParManAttrReset(void) {
    nofralloc
    b Hu3DParManAttrReset
}
asm void _kerjmp_Hu3DParManPosSet(void) {
    nofralloc
    b Hu3DParManPosSet
}
asm void _kerjmp_Hu3DParManVecSet(void) {
    nofralloc
    b Hu3DParManVecSet
}
asm void _kerjmp_Hu3DParManRotSet(void) {
    nofralloc
    b Hu3DParManRotSet
}
asm void _kerjmp_Hu3DParManModelIDGet(void) {
    nofralloc
    b Hu3DParManModelIDGet
}
asm void _kerjmp_Hu3DParManLink(void) {
    nofralloc
    b Hu3DParManLink
}
asm void _kerjmp_Hu3DParManTimeLimitSet(void) {
    nofralloc
    b Hu3DParManTimeLimitSet
}
asm void _kerjmp_Hu3DParManColorSet(void) {
    nofralloc
    b Hu3DParManColorSet
}
asm void _kerjmp_Hu3DParManLayerSet(void) {
    nofralloc
    b Hu3DParManLayerSet
}
asm void _kerjmp_Hu3DWaterCreate(void) {
    nofralloc
    b Hu3DWaterCreate
}
asm void _kerjmp_Hu3DWaterTexPosSet(void) {
    nofralloc
    b Hu3DWaterTexPosSet
}
asm void _kerjmp_Hu3DWaterTexScaleSet(void) {
    nofralloc
    b Hu3DWaterTexScaleSet
}
asm void _kerjmp_Hu3DWaterPadYSet(void) {
    nofralloc
    b Hu3DWaterPadYSet
}
asm void _kerjmp_Hu3DWaterGlowSet(void) {
    nofralloc
    b Hu3DWaterGlowSet
}
asm void _kerjmp_Hu3DWaterIndTexMtxSet(void) {
    nofralloc
    b Hu3DWaterIndTexMtxSet
}
asm void _kerjmp_Hu3DWaterHiliteSet(void) {
    nofralloc
    b Hu3DWaterHiliteSet
}
asm void _kerjmp_Hu3DWaterHiliteTPLvlSet(void) {
    nofralloc
    b Hu3DWaterHiliteTPLvlSet
}
asm void _kerjmp_Hu3DWaterCameraSet(void) {
    nofralloc
    b Hu3DWaterCameraSet
}
asm void _kerjmp_Hu3DWaterWaveCreate(void) {
    nofralloc
    b Hu3DWaterWaveCreate
}
asm void _kerjmp_Hu3DMotionCreate(void) {
    nofralloc
    b Hu3DMotionCreate
}
asm void _kerjmp_Hu3DMotionInit(void) {
    nofralloc
    b Hu3DMotionInit
}
asm void _kerjmp_Hu3DMotionModelCreate(void) {
    nofralloc
    b Hu3DMotionModelCreate
}
asm void _kerjmp_Hu3DMotionKill(void) {
    nofralloc
    b Hu3DMotionKill
}
asm void _kerjmp_Hu3DMotionAllKill(void) {
    nofralloc
    b Hu3DMotionAllKill
}
asm void _kerjmp_Hu3DMotionSet(void) {
    nofralloc
    b Hu3DMotionSet
}
asm void _kerjmp_Hu3DMotionExec(void) {
    nofralloc
    b Hu3DMotionExec
}
asm void _kerjmp_Hu3DSubMotionExec(void) {
    nofralloc
    b Hu3DSubMotionExec
}
asm void _kerjmp_Hu3DMotionNext(void) {
    nofralloc
    b Hu3DMotionNext
}
asm void _kerjmp_Hu3DMotionTimeSet(void) {
    nofralloc
    b Hu3DMotionTimeSet
}
asm void _kerjmp_Hu3DMotionTimeGet(void) {
    nofralloc
    b Hu3DMotionTimeGet
}
asm void _kerjmp_Hu3DMotionMaxTimeGet(void) {
    nofralloc
    b Hu3DMotionMaxTimeGet
}
asm void _kerjmp_Hu3DMotionStartEndSet(void) {
    nofralloc
    b Hu3DMotionStartEndSet
}
asm void _kerjmp_Hu3DMotionMotionMaxTimeGet(void) {
    nofralloc
    b Hu3DMotionMotionMaxTimeGet
}
asm void _kerjmp_Hu3DMotionEndCheck(void) {
    nofralloc
    b Hu3DMotionEndCheck
}
asm void _kerjmp_Hu3DMotionShiftSet(void) {
    nofralloc
    b Hu3DMotionShiftSet
}
asm void _kerjmp_Hu3DMotionIDGet(void) {
    nofralloc
    b Hu3DMotionIDGet
}
asm void _kerjmp_Hu3DMotionShiftIDGet(void) {
    nofralloc
    b Hu3DMotionShiftIDGet
}
asm void _kerjmp_Hu3DMotionShiftTimeGet(void) {
    nofralloc
    b Hu3DMotionShiftTimeGet
}
asm void _kerjmp_Hu3DMotionShiftMaxTimeGet(void) {
    nofralloc
    b Hu3DMotionShiftMaxTimeGet
}
asm void _kerjmp_Hu3DMotionShiftStartEndSet(void) {
    nofralloc
    b Hu3DMotionShiftStartEndSet
}
asm void _kerjmp_Hu3DMotionShiftSpeedSet(void) {
    nofralloc
    b Hu3DMotionShiftSpeedSet
}
asm void _kerjmp_Hu3DMotionSpeedSet(void) {
    nofralloc
    b Hu3DMotionSpeedSet
}
asm void _kerjmp_Hu3DMotionShapeSpeedSet(void) {
    nofralloc
    b Hu3DMotionShapeSpeedSet
}
asm void _kerjmp_Hu3DMotionShapeTimeSet(void) {
    nofralloc
    b Hu3DMotionShapeTimeSet
}
asm void _kerjmp_Hu3DMotionShapeTimeGet(void) {
    nofralloc
    b Hu3DMotionShapeTimeGet
}
asm void _kerjmp_Hu3DMotionNoMotSet(void) {
    nofralloc
    b Hu3DMotionNoMotSet
}
asm void _kerjmp_Hu3DMotionNoMotReset(void) {
    nofralloc
    b Hu3DMotionNoMotReset
}
asm void _kerjmp_Hu3DMotionForceSet(void) {
    nofralloc
    b Hu3DMotionForceSet
}
asm void _kerjmp_Hu3DMotionShapeSet(void) {
    nofralloc
    b Hu3DMotionShapeSet
}
asm void _kerjmp_Hu3DMotionShapeIDGet(void) {
    nofralloc
    b Hu3DMotionShapeIDGet
}
asm void _kerjmp_Hu3DMotionShapeMaxTimeGet(void) {
    nofralloc
    b Hu3DMotionShapeMaxTimeGet
}
asm void _kerjmp_Hu3DMotionClusterSet(void) {
    nofralloc
    b Hu3DMotionClusterSet
}
asm void _kerjmp_Hu3DMotionClusterNoSet(void) {
    nofralloc
    b Hu3DMotionClusterNoSet
}
asm void _kerjmp_Hu3DMotionShapeReset(void) {
    nofralloc
    b Hu3DMotionShapeReset
}
asm void _kerjmp_Hu3DMotionClusterReset(void) {
    nofralloc
    b Hu3DMotionClusterReset
}
asm void _kerjmp_Hu3DJointMotion(void) {
    nofralloc
    b Hu3DJointMotion
}
asm void _kerjmp_Hu3DMotionOverlaySet(void) {
    nofralloc
    b Hu3DMotionOverlaySet
}
asm void _kerjmp_Hu3DMotionOverlayReset(void) {
    nofralloc
    b Hu3DMotionOverlayReset
}
asm void _kerjmp_Hu3DMotionOverlayTimeGet(void) {
    nofralloc
    b Hu3DMotionOverlayTimeGet
}
asm void _kerjmp_Hu3DMotionOverlayTimeSet(void) {
    nofralloc
    b Hu3DMotionOverlayTimeSet
}
asm void _kerjmp_Hu3DMotionOverlaySpeedSet(void) {
    nofralloc
    b Hu3DMotionOverlaySpeedSet
}
asm void _kerjmp_Hu3DMotionOverlayMaxTimeGet(void) {
    nofralloc
    b Hu3DMotionOverlayMaxTimeGet
}
asm void _kerjmp_Hu3DMotionOverlayEndCheck(void) {
    nofralloc
    b Hu3DMotionOverlayEndCheck
}
asm void _kerjmp_Hu3DModelObjDrawInit(void) {
    nofralloc
    b Hu3DModelObjDrawInit
}
asm void _kerjmp_Hu3DModelObjDraw(void) {
    nofralloc
    b Hu3DModelObjDraw
}
asm void _kerjmp_Hu3DModelObjPtrDraw(void) {
    nofralloc
    b Hu3DModelObjPtrDraw
}
asm void _kerjmp_Hu3DMotionCalc(void) {
    nofralloc
    b Hu3DMotionCalc
}
asm void _kerjmp_Hu3DMotionShapeStartEndSet(void) {
    nofralloc
    b Hu3DMotionShapeStartEndSet
}
asm void _kerjmp_Hu3DSubMotionSet(void) {
    nofralloc
    b Hu3DSubMotionSet
}
asm void _kerjmp_Hu3DSubMotionReset(void) {
    nofralloc
    b Hu3DSubMotionReset
}
asm void _kerjmp_Hu3DSubMotionTimeSet(void) {
    nofralloc
    b Hu3DSubMotionTimeSet
}
asm void _kerjmp_Hu3DMotionShiftTimeSet(void) {
    nofralloc
    b Hu3DMotionShiftTimeSet
}
asm void _kerjmp_Hu3DMotionClusterSpeedSet(void) {
    nofralloc
    b Hu3DMotionClusterSpeedSet
}
asm void _kerjmp_Hu3DMotionClusterTimeSet(void) {
    nofralloc
    b Hu3DMotionClusterTimeSet
}
asm void _kerjmp_Hu3DMotionClusterMaxTimeGet(void) {
    nofralloc
    b Hu3DMotionClusterMaxTimeGet
}
asm void _kerjmp_Hu3DMotionAttrSet(void) {
    nofralloc
    b Hu3DMotionAttrSet
}
asm void _kerjmp_Hu3DMotionAttrReset(void) {
    nofralloc
    b Hu3DMotionAttrReset
}
asm void _kerjmp_Hu3DMotionTimingHookSet(void) {
    nofralloc
    b Hu3DMotionTimingHookSet
}
asm void _kerjmp_Hu3DMotionTimingHookReset(void) {
    nofralloc
    b Hu3DMotionTimingHookReset
}
asm void _kerjmp_Hu3DMatLightSet(void) {
    nofralloc
    b Hu3DMatLightSet
}
asm void _kerjmp_Hu3DFbCopyLayerSet(void) {
    nofralloc
    b Hu3DFbCopyLayerSet
}
asm void _kerjmp_Hu3DFbCopyExec(void) {
    nofralloc
    b Hu3DFbCopyExec
}
asm void _kerjmp_Hu3DZClear(void) {
    nofralloc
    b Hu3DZClear
}
asm void _kerjmp_Hu3DZClearLayerSet(void) {
    nofralloc
    b Hu3DZClearLayerSet
}
asm void _kerjmp_CamMotionEx(void) {
    nofralloc
    b CamMotionEx
}
asm void _kerjmp_CamMotionEx2(void) {
    nofralloc
    b CamMotionEx2
}
asm void _kerjmp_CamMotionExPathGet(void) {
    nofralloc
    b CamMotionExPathGet
}
asm void _kerjmp_CamMotionExPath(void) {
    nofralloc
    b CamMotionExPath
}
asm void _kerjmp_Hu3D2Dto3D(void) {
    nofralloc
    b Hu3D2Dto3D
}
asm void _kerjmp_Hu3D3Dto2D(void) {
    nofralloc
    b Hu3D3Dto2D
}
asm void _kerjmp_Hu3DMtxRotGet(void) {
    nofralloc
    b Hu3DMtxRotGet
}
asm void _kerjmp_Hu3DMtxTransGet(void) {
    nofralloc
    b Hu3DMtxTransGet
}
asm void _kerjmp_Hu3DMtxScaleGet(void) {
    nofralloc
    b Hu3DMtxScaleGet
}
asm void _kerjmp_Hu3DProjectionCreate(void) {
    nofralloc
    b Hu3DProjectionCreate
}
asm void _kerjmp_Hu3DProjectionPosSet(void) {
    nofralloc
    b Hu3DProjectionPosSet
}
asm void _kerjmp_Hu3DProjectionTPLvlSet(void) {
    nofralloc
    b Hu3DProjectionTPLvlSet
}
asm void _kerjmp_Hu3DProjectionKill(void) {
    nofralloc
    b Hu3DProjectionKill
}
asm void _kerjmp_HuAudInit(void) {
    nofralloc
    b HuAudInit
}
asm void _kerjmp_HuAudStreamPlay(void) {
    nofralloc
    b HuAudStreamPlay
}
asm void _kerjmp_HuAudAllStop(void) {
    nofralloc
    b HuAudAllStop
}
asm void _kerjmp_HuAudFadeOut(void) {
    nofralloc
    b HuAudFadeOut
}
asm void _kerjmp_HuAudStreamPauseOn(void) {
    nofralloc
    b HuAudStreamPauseOn
}
asm void _kerjmp_HuAudStreamPauseOff(void) {
    nofralloc
    b HuAudStreamPauseOff
}
asm void _kerjmp_HuAudStreamFadeOut(void) {
    nofralloc
    b HuAudStreamFadeOut
}
asm void _kerjmp_HuAudStreamVolSet(void) {
    nofralloc
    b HuAudStreamVolSet
}
asm void _kerjmp_HuAudFXPlay(void) {
    nofralloc
    b HuAudFXPlay
}
asm void _kerjmp_HuAudFXPlayVol(void) {
    nofralloc
    b HuAudFXPlayVol
}
asm void _kerjmp_HuAudFXPlayVolPan(void) {
    nofralloc
    b HuAudFXPlayVolPan
}
asm void _kerjmp_HuAudFXPlayPan(void) {
    nofralloc
    b HuAudFXPlayPan
}
asm void _kerjmp_HuAudFXPlayDelay(void) {
    nofralloc
    b HuAudFXPlayDelay
}
asm void _kerjmp_HuAudFXPlayDelayVol(void) {
    nofralloc
    b HuAudFXPlayDelayVol
}
asm void _kerjmp_HuAudFXPlayDelayPan(void) {
    nofralloc
    b HuAudFXPlayDelayPan
}
asm void _kerjmp_HuAudFXPlayDelayVolPan(void) {
    nofralloc
    b HuAudFXPlayDelayVolPan
}
asm void _kerjmp_HuAudFXStop(void) {
    nofralloc
    b HuAudFXStop
}
asm void _kerjmp_HuAudFXFadeOut(void) {
    nofralloc
    b HuAudFXFadeOut
}
asm void _kerjmp_HuAudFXPanning(void) {
    nofralloc
    b HuAudFXPanning
}
asm void _kerjmp_HuAudSeqPlay(void) {
    nofralloc
    b HuAudSeqPlay
}
asm void _kerjmp_HuAudSeqStop(void) {
    nofralloc
    b HuAudSeqStop
}
asm void _kerjmp_HuAudSeqFadeOut(void) {
    nofralloc
    b HuAudSeqFadeOut
}
asm void _kerjmp_HuAudSeqMidiCtrlGet(void) {
    nofralloc
    b HuAudSeqMidiCtrlGet
}
asm void _kerjmp_HuAudFXListnerSet(void) {
    nofralloc
    b HuAudFXListnerSet
}
asm void _kerjmp_HuAudFXListnerUpdate(void) {
    nofralloc
    b HuAudFXListnerUpdate
}
asm void _kerjmp_HuAudFXEmiterPlay(void) {
    nofralloc
    b HuAudFXEmiterPlay
}
asm void _kerjmp_HuAudFXEmiterUpDate(void) {
    nofralloc
    b HuAudFXEmiterUpDate
}
asm void _kerjmp_HuAudFXListnerKill(void) {
    nofralloc
    b HuAudFXListnerKill
}
asm void _kerjmp_HuAudFXStatusGet(void) {
    nofralloc
    b HuAudFXStatusGet
}
asm void _kerjmp_HuAudFXPitchSet(void) {
    nofralloc
    b HuAudFXPitchSet
}
asm void _kerjmp_HuAudFXVolSet(void) {
    nofralloc
    b HuAudFXVolSet
}
asm void _kerjmp_HuAudDllSndGrpSet(void) {
    nofralloc
    b HuAudDllSndGrpSet
}
asm void _kerjmp_HuAudSndGrpSetSet(void) {
    nofralloc
    b HuAudSndGrpSetSet
}
asm void _kerjmp_HuAudSndGrpSet(void) {
    nofralloc
    b HuAudSndGrpSet
}
asm void _kerjmp_HuAudSndCommonGrpSet(void) {
    nofralloc
    b HuAudSndCommonGrpSet
}
asm void _kerjmp_HuAudSStreamPlay(void) {
    nofralloc
    b HuAudSStreamPlay
}
asm void _kerjmp_HuAudSStreamStop(void) {
    nofralloc
    b HuAudSStreamStop
}
asm void _kerjmp_HuAudSStreamFadeOut(void) {
    nofralloc
    b HuAudSStreamFadeOut
}
asm void _kerjmp_HuAudSStreamAllFadeOut(void) {
    nofralloc
    b HuAudSStreamAllFadeOut
}
asm void _kerjmp_HuAudSStreamAllStop(void) {
    nofralloc
    b HuAudSStreamAllStop
}
asm void _kerjmp_HuAudSStreamStatGet(void) {
    nofralloc
    b HuAudSStreamStatGet
}
asm void _kerjmp_HuAudSStreamPause(void) {
    nofralloc
    b HuAudSStreamPause
}
asm void _kerjmp_HuAudSStreamPauseFadeOut(void) {
    nofralloc
    b HuAudSStreamPauseFadeOut
}
asm void _kerjmp_HuAudSStreamParamSet(void) {
    nofralloc
    b HuAudSStreamParamSet
}
asm void _kerjmp_PlayerFXPlay(void) {
    nofralloc
    b PlayerFXPlay
}
asm void _kerjmp_CharFXPlay(void) {
    nofralloc
    b CharFXPlay
}
asm void _kerjmp_CharFXPlayVol(void) {
    nofralloc
    b CharFXPlayVol
}
asm void _kerjmp_CharFXPlayPan(void) {
    nofralloc
    b CharFXPlayPan
}
asm void _kerjmp_CharFXPlayVolPan(void) {
    nofralloc
    b CharFXPlayVolPan
}
asm void _kerjmp_CharFXPlayVolPanDelay(void) {
    nofralloc
    b CharFXPlayVolPanDelay
}
asm void _kerjmp_CharFXPlayDelay(void) {
    nofralloc
    b CharFXPlayDelay
}
asm void _kerjmp_CharFXPlayVolDelay(void) {
    nofralloc
    b CharFXPlayVolDelay
}
asm void _kerjmp_CharFXPlayPanDelay(void) {
    nofralloc
    b CharFXPlayPanDelay
}
asm void _kerjmp_PlayerFXPlayPos(void) {
    nofralloc
    b PlayerFXPlayPos
}
asm void _kerjmp_CharFXPlayPos(void) {
    nofralloc
    b CharFXPlayPos
}
asm void _kerjmp_PlayerFXStop(void) {
    nofralloc
    b PlayerFXStop
}
asm void _kerjmp_CharFXStop(void) {
    nofralloc
    b CharFXStop
}
asm void _kerjmp_HuAudAUXSet(void) {
    nofralloc
    b HuAudAUXSet
}
asm void _kerjmp_HuAudSStreamChanPlay(void) {
    nofralloc
    b HuAudSStreamChanPlay
}
asm void _kerjmp_HuAudBGMPlay(void) {
    nofralloc
    b HuAudBGMPlay
}
asm void _kerjmp_HuAudJinglePlay(void) {
    nofralloc
    b HuAudJinglePlay
}
asm void _kerjmp_msmMusPlay(void) {
    nofralloc
    b msmMusPlay
}
asm void _kerjmp_espInit(void) {
    nofralloc
    b espInit
}
asm void _kerjmp_espEntry(void) {
    nofralloc
    b espEntry
}
asm void _kerjmp_espKill(void) {
    nofralloc
    b espKill
}
asm void _kerjmp_espGrpIDGet(void) {
    nofralloc
    b espGrpIDGet
}
asm void _kerjmp_espDispOn(void) {
    nofralloc
    b espDispOn
}
asm void _kerjmp_espDispOff(void) {
    nofralloc
    b espDispOff
}
asm void _kerjmp_espAttrSet(void) {
    nofralloc
    b espAttrSet
}
asm void _kerjmp_espAttrReset(void) {
    nofralloc
    b espAttrReset
}
asm void _kerjmp_espPosSet(void) {
    nofralloc
    b espPosSet
}
asm void _kerjmp_espPosGet(void) {
    nofralloc
    b espPosGet
}
asm void _kerjmp_espScaleSet(void) {
    nofralloc
    b espScaleSet
}
asm void _kerjmp_espZRotSet(void) {
    nofralloc
    b espZRotSet
}
asm void _kerjmp_espTPLvlSet(void) {
    nofralloc
    b espTPLvlSet
}
asm void _kerjmp_espColorSet(void) {
    nofralloc
    b espColorSet
}
asm void _kerjmp_espSpeedSet(void) {
    nofralloc
    b espSpeedSet
}
asm void _kerjmp_espBankSet(void) {
    nofralloc
    b espBankSet
}
asm void _kerjmp_espDrawNoSet(void) {
    nofralloc
    b espDrawNoSet
}
asm void _kerjmp_espPriSet(void) {
    nofralloc
    b espPriSet
}
asm void _kerjmp_HuPrcInit(void) {
    nofralloc
    b HuPrcInit
}
asm void _kerjmp_HuPrcCall(void) {
    nofralloc
    b HuPrcCall
}
asm void _kerjmp_HuPrcCreate(void) {
    nofralloc
    b HuPrcCreate
}
asm void _kerjmp_HuPrcKill(void) {
    nofralloc
    b HuPrcKill
}
asm void _kerjmp_HuPrcEnd(void) {
    nofralloc
    b HuPrcEnd
}
asm void _kerjmp_HuPrcWakeup(void) {
    nofralloc
    b HuPrcWakeup
}
asm void _kerjmp_HuPrcSleep(void) {
    nofralloc
    b HuPrcSleep
}
asm void _kerjmp_HuPrcVSleep(void) {
    nofralloc
    b HuPrcVSleep
}
asm void _kerjmp_HuPrcCurrentGet(void) {
    nofralloc
    b HuPrcCurrentGet
}
asm void _kerjmp_HuPrcDestructorSet(void) {
    nofralloc
    b HuPrcDestructorSet
}
asm void _kerjmp_HuPrcDestructorSet2(void) {
    nofralloc
    b HuPrcDestructorSet2
}
asm void _kerjmp_HuPrcChildCreate(void) {
    nofralloc
    b HuPrcChildCreate
}
asm void _kerjmp_HuPrcChildLink(void) {
    nofralloc
    b HuPrcChildLink
}
asm void _kerjmp_HuPrcChildUnlink(void) {
    nofralloc
    b HuPrcChildUnlink
}
asm void _kerjmp_HuPrcChildKill(void) {
    nofralloc
    b HuPrcChildKill
}
asm void _kerjmp_HuPrcMemAlloc(void) {
    nofralloc
    b HuPrcMemAlloc
}
asm void _kerjmp_HuPrcMemFree(void) {
    nofralloc
    b HuPrcMemFree
}
asm void _kerjmp_Hu3DParManVacumeSet(void) {
    nofralloc
    b Hu3DParManVacumeSet
}
asm void _kerjmp_HuDataInit(void) {
    nofralloc
    b HuDataInit
}
asm void _kerjmp_HuDataDirRead(void) {
    nofralloc
    b HuDataDirRead
}
asm void _kerjmp_HuDataRead(void) {
    nofralloc
    b HuDataRead
}
asm void _kerjmp_HuDataReadNum(void) {
    nofralloc
    b HuDataReadNum
}
asm void _kerjmp_HuDataReadMulti(void) {
    nofralloc
    b HuDataReadMulti
}
asm void _kerjmp_HuDataDirReadAsync(void) {
    nofralloc
    b HuDataDirReadAsync
}
asm void _kerjmp_HuDataDirReadNumAsync(void) {
    nofralloc
    b HuDataDirReadNumAsync
}
asm void _kerjmp_HuDataSelHeapRead(void) {
    nofralloc
    b HuDataSelHeapRead
}
asm void _kerjmp_HuDataSelHeapReadNum(void) {
    nofralloc
    b HuDataSelHeapReadNum
}
asm void _kerjmp_HuDataGetSize(void) {
    nofralloc
    b HuDataGetSize
}
asm void _kerjmp_HuDataDirClose(void) {
    nofralloc
    b HuDataDirClose
}
asm void _kerjmp_HuDataDirCloseNum(void) {
    nofralloc
    b HuDataDirCloseNum
}
asm void _kerjmp_HuDataDirCloseAll(void) {
    nofralloc
    b HuDataDirCloseAll
}
asm void _kerjmp_HuDataClose(void) {
    nofralloc
    b HuDataClose
}
asm void _kerjmp_HuDataCloseMulti(void) {
    nofralloc
    b HuDataCloseMulti
}
asm void _kerjmp_HuDataReadNumHeapShortForce(void) {
    nofralloc
    b HuDataReadNumHeapShortForce
}
asm void _kerjmp_HuDataDirCancel(void) {
    nofralloc
    b HuDataDirCancel
}
asm void _kerjmp_HuDataDVDDirOpen(void) {
    nofralloc
    b HuDataDVDDirOpen
}
asm void _kerjmp_HuDataDVDDirClose(void) {
    nofralloc
    b HuDataDVDDirClose
}
asm void _kerjmp_HuDataDVDDirFileRead(void) {
    nofralloc
    b HuDataDVDDirFileRead
}
asm void _kerjmp_ARRegisterDMACallback(void) {
    nofralloc
    b ARRegisterDMACallback
}
asm void _kerjmp_ARGetDMAStatus(void) {
    nofralloc
    b ARGetDMAStatus
}
asm void _kerjmp_ARStartDMA(void) {
    nofralloc
    b ARStartDMA
}
asm void _kerjmp_ARInit(void) {
    nofralloc
    b ARInit
}
asm void _kerjmp_ARAlloc(void) {
    nofralloc
    b ARAlloc
}
asm void _kerjmp_ARFree(void) {
    nofralloc
    b ARFree
}
asm void _kerjmp_ARGetSize(void) {
    nofralloc
    b ARGetSize
}
asm void _kerjmp_ARSetSize(void) {
    nofralloc
    b ARSetSize
}
asm void _kerjmp_HuSprBegin(void) {
    nofralloc
    b HuSprBegin
}
asm void _kerjmp_HuSprCall(void) {
    nofralloc
    b HuSprCall
}
asm void _kerjmp_HuSprFinish(void) {
    nofralloc
    b HuSprFinish
}
asm void _kerjmp_HuSprAnimRead(void) {
    nofralloc
    b HuSprAnimRead
}
asm void _kerjmp_HuSprCreate(void) {
    nofralloc
    b HuSprCreate
}
asm void _kerjmp_HuSprGrpCreate(void) {
    nofralloc
    b HuSprGrpCreate
}
asm void _kerjmp_HuSprGrpMemberSet(void) {
    nofralloc
    b HuSprGrpMemberSet
}
asm void _kerjmp_HuSprGrpMemberKill(void) {
    nofralloc
    b HuSprGrpMemberKill
}
asm void _kerjmp_HuSprGrpKill(void) {
    nofralloc
    b HuSprGrpKill
}
asm void _kerjmp_HuSprKill(void) {
    nofralloc
    b HuSprKill
}
asm void _kerjmp_HuSprAnimKill(void) {
    nofralloc
    b HuSprAnimKill
}
asm void _kerjmp_HuSprAttrSet(void) {
    nofralloc
    b HuSprAttrSet
}
asm void _kerjmp_HuSprAttrReset(void) {
    nofralloc
    b HuSprAttrReset
}
asm void _kerjmp_HuSprAttrGet(void) {
    nofralloc
    b HuSprAttrGet
}
asm void _kerjmp_HuSprPosSet(void) {
    nofralloc
    b HuSprPosSet
}
asm void _kerjmp_HuSprScaleSet(void) {
    nofralloc
    b HuSprScaleSet
}
asm void _kerjmp_HuSprZRotSet(void) {
    nofralloc
    b HuSprZRotSet
}
asm void _kerjmp_HuSprGrpPosSet(void) {
    nofralloc
    b HuSprGrpPosSet
}
asm void _kerjmp_HuSprGrpZRotSet(void) {
    nofralloc
    b HuSprGrpZRotSet
}
asm void _kerjmp_HuSprGrpScaleSet(void) {
    nofralloc
    b HuSprGrpScaleSet
}
asm void _kerjmp_HuSprTPLvlSet(void) {
    nofralloc
    b HuSprTPLvlSet
}
asm void _kerjmp_HuSprColorSet(void) {
    nofralloc
    b HuSprColorSet
}
asm void _kerjmp_HuSprSpeedSet(void) {
    nofralloc
    b HuSprSpeedSet
}
asm void _kerjmp_HuSprBankSet(void) {
    nofralloc
    b HuSprBankSet
}
asm void _kerjmp_HuSprGrpDrawNoSet(void) {
    nofralloc
    b HuSprGrpDrawNoSet
}
asm void _kerjmp_HuSprDrawNoSet(void) {
    nofralloc
    b HuSprDrawNoSet
}
asm void _kerjmp_HuSprPriSet(void) {
    nofralloc
    b HuSprPriSet
}
asm void _kerjmp_HuSprFuncCreate(void) {
    nofralloc
    b HuSprFuncCreate
}
asm void _kerjmp_HuSprAnimMake(void) {
    nofralloc
    b HuSprAnimMake
}
asm void _kerjmp_HuSprGrpCenterSet(void) {
    nofralloc
    b HuSprGrpCenterSet
}
asm void _kerjmp_HuSprAnimLock(void) {
    nofralloc
    b HuSprAnimLock
}
asm void _kerjmp_AnimDebug(void) {
    nofralloc
    b AnimDebug
}
asm void _kerjmp_HuSprExecLayerSet(void) {
    nofralloc
    b HuSprExecLayerSet
}
asm void _kerjmp_HuSprSprBGSet(void) {
    nofralloc
    b HuSprSprBGSet
}
asm void _kerjmp_HuSprBGSet(void) {
    nofralloc
    b HuSprBGSet
}
asm void _kerjmp_HuSprGrpScissorSet(void) {
    nofralloc
    b HuSprGrpScissorSet
}
asm void _kerjmp_HuSprScissorSet(void) {
    nofralloc
    b HuSprScissorSet
}
asm void _kerjmp_HuSprGrpTPLvlSet(void) {
    nofralloc
    b HuSprGrpTPLvlSet
}
asm void _kerjmp_HuSprExecLayerCameraSet(void) {
    nofralloc
    b HuSprExecLayerCameraSet
}
asm void _kerjmp_HuSprAnimNoSet(void) {
    nofralloc
    b HuSprAnimNoSet
}
asm void _kerjmp_HuSprAnimNoSetPause(void) {
    nofralloc
    b HuSprAnimNoSetPause
}
asm void _kerjmp_HuSpr3DHookSet(void) {
    nofralloc
    b HuSpr3DHookSet
}
asm void _kerjmp_HuSpr3DAlloc(void) {
    nofralloc
    b HuSpr3DAlloc
}
asm void _kerjmp_HuSpr3DSet(void) {
    nofralloc
    b HuSpr3DSet
}
asm void _kerjmp_HuSpr3DRotSet(void) {
    nofralloc
    b HuSpr3DRotSet
}
asm void _kerjmp_HuSpr3DDepthSet(void) {
    nofralloc
    b HuSpr3DDepthSet
}
asm void _kerjmp_HuSpr3DColorSet(void) {
    nofralloc
    b HuSpr3DColorSet
}
asm void _kerjmp_HuSpr3DColorReset(void) {
    nofralloc
    b HuSpr3DColorReset
}
asm void _kerjmp_HuMemMemoryNumSet(void) {
    nofralloc
    b HuMemMemoryNumSet
}
asm void _kerjmp_HuARMalloc(void) {
    nofralloc
    b HuARMalloc
}
asm void _kerjmp_HuARFree(void) {
    nofralloc
    b HuARFree
}
asm void _kerjmp_HuAR_DVDtoARAM(void) {
    nofralloc
    b HuAR_DVDtoARAM
}
asm void _kerjmp_HuAR_MRAMtoARAM(void) {
    nofralloc
    b HuAR_MRAMtoARAM
}
asm void _kerjmp_HuAR_MRAMtoARAM2(void) {
    nofralloc
    b HuAR_MRAMtoARAM2
}
asm void _kerjmp_HuAR_ARAMtoMRAM(void) {
    nofralloc
    b HuAR_ARAMtoMRAM
}
asm void _kerjmp_HuAR_ARAMtoMRAMNum(void) {
    nofralloc
    b HuAR_ARAMtoMRAMNum
}
asm void _kerjmp_HuARDMACheck(void) {
    nofralloc
    b HuARDMACheck
}
asm void _kerjmp_HuARDirCheck(void) {
    nofralloc
    b HuARDirCheck
}
asm void _kerjmp_HuARDirFree(void) {
    nofralloc
    b HuARDirFree
}
asm void _kerjmp_HuAR_ARAMtoMRAMFileRead(void) {
    nofralloc
    b HuAR_ARAMtoMRAMFileRead
}
asm void _kerjmp_HuAudFXListnerSetEX(void) {
    nofralloc
    b HuAudFXListnerSetEX
}
asm void _kerjmp_HuWindowInit(void) {
    nofralloc
    b HuWindowInit
}
asm void _kerjmp_HuWinInit(void) {
    nofralloc
    b HuWinInit
}
asm void _kerjmp_HuWinCreate(void) {
    nofralloc
    b HuWinCreate
}
asm void _kerjmp_HuWinKill(void) {
    nofralloc
    b HuWinKill
}
asm void _kerjmp_HuWinAllKill(void) {
    nofralloc
    b HuWinAllKill
}
asm void _kerjmp_HuWinMesSet(void) {
    nofralloc
    b HuWinMesSet
}
asm void _kerjmp_HuWinInsertMesSet(void) {
    nofralloc
    b HuWinInsertMesSet
}
asm void _kerjmp_HuWinChoiceGet(void) {
    nofralloc
    b HuWinChoiceGet
}
asm void _kerjmp_HuWinChoiceSet(void) {
    nofralloc
    b HuWinChoiceSet
}
asm void _kerjmp_HuWinChoiceNumGet(void) {
    nofralloc
    b HuWinChoiceNumGet
}
asm void _kerjmp_HuWinMesWait(void) {
    nofralloc
    b HuWinMesWait
}
asm void _kerjmp_HuWinSprKill(void) {
    nofralloc
    b HuWinSprKill
}
asm void _kerjmp_HuWinMesRead(void) {
    nofralloc
    b HuWinMesRead
}
asm void _kerjmp_HuWinAnimSet(void) {
    nofralloc
    b HuWinAnimSet
}
asm void _kerjmp_HuWinSprSet(void) {
    nofralloc
    b HuWinSprSet
}
asm void _kerjmp_HuWinSprPosSet(void) {
    nofralloc
    b HuWinSprPosSet
}
asm void _kerjmp_HuWinSprIDGet(void) {
    nofralloc
    b HuWinSprIDGet
}
asm void _kerjmp_HuWinMesMaxSizeGet(void) {
    nofralloc
    b HuWinMesMaxSizeGet
}
asm void _kerjmp_HuWinInsertMesSizeGet(void) {
    nofralloc
    b HuWinInsertMesSizeGet
}
asm void _kerjmp_HuWinMesMaxSizeBetGet(void) {
    nofralloc
    b HuWinMesMaxSizeBetGet
}
asm void _kerjmp_HuWinExCreate(void) {
    nofralloc
    b HuWinExCreate
}
asm void _kerjmp_HuWinDispOn(void) {
    nofralloc
    b HuWinDispOn
}
asm void _kerjmp_HuWinDispOff(void) {
    nofralloc
    b HuWinDispOff
}
asm void _kerjmp_HuWinExOpen(void) {
    nofralloc
    b HuWinExOpen
}
asm void _kerjmp_HuWinExClose(void) {
    nofralloc
    b HuWinExClose
}
asm void _kerjmp_HuWinExKill(void) {
    nofralloc
    b HuWinExKill
}
asm void _kerjmp_HuWinExSpeakerSet(void) {
    nofralloc
    b HuWinExSpeakerSet
}
asm void _kerjmp_HuWinComKeyWait(void) {
    nofralloc
    b HuWinComKeyWait
}
asm void _kerjmp_HuWinComKeySet(void) {
    nofralloc
    b HuWinComKeySet
}
asm void _kerjmp_HuWinComKeyReset(void) {
    nofralloc
    b HuWinComKeyReset
}
asm void _kerjmp_HuWinDrawNoSet(void) {
    nofralloc
    b HuWinDrawNoSet
}
asm void _kerjmp_HuWinAttrSet(void) {
    nofralloc
    b HuWinAttrSet
}
asm void _kerjmp_HuWinAttrReset(void) {
    nofralloc
    b HuWinAttrReset
}
asm void _kerjmp_HuWinBGTPLvlSet(void) {
    nofralloc
    b HuWinBGTPLvlSet
}
asm void _kerjmp_HuWinMesSpeedSet(void) {
    nofralloc
    b HuWinMesSpeedSet
}
asm void _kerjmp_HuWinBGColSet(void) {
    nofralloc
    b HuWinBGColSet
}
asm void _kerjmp_HuWinChoiceDisable(void) {
    nofralloc
    b HuWinChoiceDisable
}
asm void _kerjmp_HuWinKeyWaitEntry(void) {
    nofralloc
    b HuWinKeyWaitEntry
}
asm void _kerjmp_HuWinCenterPosSet(void) {
    nofralloc
    b HuWinCenterPosSet
}
asm void _kerjmp_HuWinPosSet(void) {
    nofralloc
    b HuWinPosSet
}
asm void _kerjmp_HuWinZRotSet(void) {
    nofralloc
    b HuWinZRotSet
}
asm void _kerjmp_HuWinScaleSet(void) {
    nofralloc
    b HuWinScaleSet
}
asm void _kerjmp_HuWinChoiceNowGet(void) {
    nofralloc
    b HuWinChoiceNowGet
}
asm void _kerjmp_HuWinStatGet(void) {
    nofralloc
    b HuWinStatGet
}
asm void _kerjmp_HuWinMesColSet(void) {
    nofralloc
    b HuWinMesColSet
}
asm void _kerjmp_HuWinScissorSet(void) {
    nofralloc
    b HuWinScissorSet
}
asm void _kerjmp_HuWinExCreateFrame(void) {
    nofralloc
    b HuWinExCreateFrame
}
asm void _kerjmp_HuWinPriSet(void) {
    nofralloc
    b HuWinPriSet
}
asm void _kerjmp_HuWinSprPriSet(void) {
    nofralloc
    b HuWinSprPriSet
}
asm void _kerjmp_HuWinKeyWaitNumGet(void) {
    nofralloc
    b HuWinKeyWaitNumGet
}
asm void _kerjmp_HuWinMesSizeCancelCRSet(void) {
    nofralloc
    b HuWinMesSizeCancelCRSet
}
asm void _kerjmp_HuWinMesPalSet(void) {
    nofralloc
    b HuWinMesPalSet
}
asm void _kerjmp_HuWinHomeClear(void) {
    nofralloc
    b HuWinHomeClear
}
asm void _kerjmp_HuWinPushKeySet(void) {
    nofralloc
    b HuWinPushKeySet
}
asm void _kerjmp_HuWinDisablePlayerSet(void) {
    nofralloc
    b HuWinDisablePlayerSet
}
asm void _kerjmp_HuWinDisablePlayerReset(void) {
    nofralloc
    b HuWinDisablePlayerReset
}
asm void _kerjmp_HuWinMesPtrGet(void) {
    nofralloc
    b HuWinMesPtrGet
}
asm void _kerjmp_HuWinMesMaxDirGet(void) {
    nofralloc
    b HuWinMesMaxDirGet
}
asm void _kerjmp_HuWinMesMaxNumGet(void) {
    nofralloc
    b HuWinMesMaxNumGet
}
asm void _kerjmp_HuWinMesLanguageSet(void) {
    nofralloc
    b HuWinMesLanguageSet
}
asm void _kerjmp_HuWinWarningCreate(void) {
    nofralloc
    b HuWinWarningCreate
}
asm void _kerjmp_HuWinWarningKill(void) {
    nofralloc
    b HuWinWarningKill
}
asm void _kerjmp_HuWinWarningOpen(void) {
    nofralloc
    b HuWinWarningOpen
}
asm void _kerjmp_HuWinWarningClose(void) {
    nofralloc
    b HuWinWarningClose
}
asm void _kerjmp_HuWinFrameSet(void) {
    nofralloc
    b HuWinFrameSet
}
asm void _kerjmp_HuWinCallbackStub(void) {
    nofralloc
    b HuWinCallbackStub
}
asm void _kerjmp_HuWinCallbackSet(void) {
    nofralloc
    b HuWinCallbackSet
}
asm void _kerjmp_HuWinActivePadSet(void) {
    nofralloc
    b HuWinActivePadSet
}
asm void _kerjmp_HuWinPauseSet(void) {
    nofralloc
    b HuWinPauseSet
}
asm void _kerjmp_CharInit(void) {
    nofralloc
    b CharInit
}
asm void _kerjmp_CharMotionInit(void) {
    nofralloc
    b CharMotionInit
}
asm void _kerjmp_CharMotionInitAsync(void) {
    nofralloc
    b CharMotionInitAsync
}
asm void _kerjmp_CharDataClose(void) {
    nofralloc
    b CharDataClose
}
asm void _kerjmp_CharModelKill(void) {
    nofralloc
    b CharModelKill
}
asm void _kerjmp_CharClose(void) {
    nofralloc
    b CharClose
}
asm void _kerjmp_CharModelCreate(void) {
    nofralloc
    b CharModelCreate
}
asm void _kerjmp_CharMotionCreate(void) {
    nofralloc
    b CharMotionCreate
}
asm void _kerjmp_CharMotionNoSet(void) {
    nofralloc
    b CharMotionNoSet
}
asm void _kerjmp_CharMotionKill(void) {
    nofralloc
    b CharMotionKill
}
asm void _kerjmp_CharMotionDataClose(void) {
    nofralloc
    b CharMotionDataClose
}
asm void _kerjmp_CharModelDataClose(void) {
    nofralloc
    b CharModelDataClose
}
asm void _kerjmp_CharMotionAMemPGet(void) {
    nofralloc
    b CharMotionAMemPGet
}
asm void _kerjmp_CharMotionSet(void) {
    nofralloc
    b CharMotionSet
}
asm void _kerjmp_CharMotionTimeSet(void) {
    nofralloc
    b CharMotionTimeSet
}
asm void _kerjmp_CharMotionTimeGet(void) {
    nofralloc
    b CharMotionTimeGet
}
asm void _kerjmp_CharMotionMaxTimeGet(void) {
    nofralloc
    b CharMotionMaxTimeGet
}
asm void _kerjmp_CharMotionEndCheck(void) {
    nofralloc
    b CharMotionEndCheck
}
asm void _kerjmp_CharMotionShiftIDGet(void) {
    nofralloc
    b CharMotionShiftIDGet
}
asm void _kerjmp_CharMotionShiftSet(void) {
    nofralloc
    b CharMotionShiftSet
}
asm void _kerjmp_CharMotionShiftTimeGet(void) {
    nofralloc
    b CharMotionShiftTimeGet
}
asm void _kerjmp_CharMotionSpeedSet(void) {
    nofralloc
    b CharMotionSpeedSet
}
asm void _kerjmp_CharModelHookDustCreate(void) {
    nofralloc
    b CharModelHookDustCreate
}
asm void _kerjmp_CharEffectSmokeCreate(void) {
    nofralloc
    b CharEffectSmokeCreate
}
asm void _kerjmp_CharEffectSmokeCreateScale(void) {
    nofralloc
    b CharEffectSmokeCreateScale
}
asm void _kerjmp_CharEffectCoinGlowCreate(void) {
    nofralloc
    b CharEffectCoinGlowCreate
}
asm void _kerjmp_CharModelHitCreate(void) {
    nofralloc
    b CharModelHitCreate
}
asm void _kerjmp_CharEffectHitCreate(void) {
    nofralloc
    b CharEffectHitCreate
}
asm void _kerjmp_CharEffectShoeHitCreate(void) {
    nofralloc
    b CharEffectShoeHitCreate
}
asm void _kerjmp_CharModelShoeHitCreate(void) {
    nofralloc
    b CharModelShoeHitCreate
}
asm void _kerjmp_GWCharColorGet(void) {
    nofralloc
    b GWCharColorGet
}
asm void _kerjmp_CharEffectLayerSet(void) {
    nofralloc
    b CharEffectLayerSet
}
asm void _kerjmp_CharEyeBmpNameTbl(void) {
    nofralloc
    b CharEyeBmpNameTbl
}
asm void _kerjmp_CharModelEyeBmpGet(void) {
    nofralloc
    b CharModelEyeBmpGet
}
asm void _kerjmp_CharMotionVoiceOnSet(void) {
    nofralloc
    b CharMotionVoiceOnSet
}
asm void _kerjmp_CharNpcDustVoiceOffSet(void) {
    nofralloc
    b CharNpcDustVoiceOffSet
}
asm void _kerjmp_CharModelStepSet(void) {
    nofralloc
    b CharModelStepSet
}
asm void _kerjmp_CharModelVoicePanAutoSet(void) {
    nofralloc
    b CharModelVoicePanAutoSet
}
asm void _kerjmp_CharModelVoiceFlagSet(void) {
    nofralloc
    b CharModelVoiceFlagSet
}
asm void _kerjmp_CharModelLandDustCreate(void) {
    nofralloc
    b CharModelLandDustCreate
}
asm void _kerjmp_CharModelAttrSet(void) {
    nofralloc
    b CharModelAttrSet
}
asm void _kerjmp_CharModelAttrReset(void) {
    nofralloc
    b CharModelAttrReset
}
asm void _kerjmp_CharMotionStartEndSet(void) {
    nofralloc
    b CharMotionStartEndSet
}
asm void _kerjmp_CharModelHeightGet(void) {
    nofralloc
    b CharModelHeightGet
}
asm void _kerjmp_CharModelMotListCreate(void) {
    nofralloc
    b CharModelMotListCreate
}
asm void _kerjmp_CharEffectDustCreate(void) {
    nofralloc
    b CharEffectDustCreate
}
asm void _kerjmp_CharEffectCryCreate(void) {
    nofralloc
    b CharEffectCryCreate
}
asm void _kerjmp_CharModelCryCreate(void) {
    nofralloc
    b CharModelCryCreate
}
asm void _kerjmp_CharModelTimingHookNoGet(void) {
    nofralloc
    b CharModelTimingHookNoGet
}
asm void _kerjmp_CharMotionUpdateSet(void) {
    nofralloc
    b CharMotionUpdateSet
}
asm void _kerjmp_CharModelVoicePanSet(void) {
    nofralloc
    b CharModelVoicePanSet
}
asm void _kerjmp_CharModelVoiceVolSet(void) {
    nofralloc
    b CharModelVoiceVolSet
}
asm void _kerjmp_CharWinLoseVoicePlay(void) {
    nofralloc
    b CharWinLoseVoicePlay
}
asm void _kerjmp_CharLoseVoicePlay(void) {
    nofralloc
    b CharLoseVoicePlay
}
asm void _kerjmp_CharMotionTotalTimeGet(void) {
    nofralloc
    b CharMotionTotalTimeGet
}
asm void _kerjmp_CharMotionExtraTimeGet(void) {
    nofralloc
    b CharMotionExtraTimeGet
}
asm void _kerjmp_CharLightCreate(void) {
    nofralloc
    b CharLightCreate
}
asm void _kerjmp_CharLightCreateV(void) {
    nofralloc
    b CharLightCreateV
}
asm void _kerjmp_CharLightSpotSet(void) {
    nofralloc
    b CharLightSpotSet
}
asm void _kerjmp_CharLightInfinitytSet(void) {
    nofralloc
    b CharLightInfinitytSet
}
asm void _kerjmp_CharLightPointSet(void) {
    nofralloc
    b CharLightPointSet
}
asm void _kerjmp_CharLightColorSet(void) {
    nofralloc
    b CharLightColorSet
}
asm void _kerjmp_CharLightPosAimSetV(void) {
    nofralloc
    b CharLightPosAimSetV
}
asm void _kerjmp_CharLightPosAimSet(void) {
    nofralloc
    b CharLightPosAimSet
}
asm void _kerjmp_CharLightStaticSet(void) {
    nofralloc
    b CharLightStaticSet
}
asm void _kerjmp_CharEffectWarnCreate(void) {
    nofralloc
    b CharEffectWarnCreate
}
asm void _kerjmp_CharMotionLoad(void) {
    nofralloc
    b CharMotionLoad
}
asm void _kerjmp_CharNpcDustSet(void) {
    nofralloc
    b CharNpcDustSet
}
asm void _kerjmp_HuPrcSetStat(void) {
    nofralloc
    b HuPrcSetStat
}
asm void _kerjmp_HuPrcResetStat(void) {
    nofralloc
    b HuPrcResetStat
}
asm void _kerjmp_omGameSysInit(void) {
    nofralloc
    b omGameSysInit
}
asm void _kerjmp_omResetStatBit(void) {
    nofralloc
    b omResetStatBit
}
asm void _kerjmp_omCurrentOvlGet(void) {
    nofralloc
    b omCurrentOvlGet
}
asm void _kerjmp_omPauseChk(void) {
    nofralloc
    b omPauseChk
}
asm void _kerjmp_omOvlHisChg(void) {
    nofralloc
    b omOvlHisChg
}
asm void _kerjmp_omOvlHisGet(void) {
    nofralloc
    b omOvlHisGet
}
asm void _kerjmp_omovlevtno(void) {
    nofralloc
    b omovlevtno
}
asm void _kerjmp_omovlstat(void) {
    nofralloc
    b omovlstat
}
asm void _kerjmp_AddX(void) {
    nofralloc
    b AddX
}
asm void _kerjmp_AddZ(void) {
    nofralloc
    b AddZ
}
asm void _kerjmp_MapObject(void) {
    nofralloc
    b MapObject
}
asm void _kerjmp_CharObject(void) {
    nofralloc
    b CharObject
}
asm void _kerjmp_nMap(void) {
    nofralloc
    b nMap
}
asm void _kerjmp_nChar(void) {
    nofralloc
    b nChar
}
asm void _kerjmp_MapWall(void) {
    nofralloc
    b MapWall
}
asm void _kerjmp_MapPos(void) {
    nofralloc
    b MapPos
}
asm void _kerjmp_HitFaceVec(void) {
    nofralloc
    b HitFaceVec
}
asm void _kerjmp_HitFace(void) {
    nofralloc
    b HitFace
}
asm void _kerjmp_HitFaceCount(void) {
    nofralloc
    b HitFaceCount
}
asm void _kerjmp_GwPlayerNum(void) {
    nofralloc
    b GwPlayerNum
}
asm void _kerjmp_GwPlayer(void) {
    nofralloc
    b GwPlayer
}
asm void _kerjmp_GwSystem(void) {
    nofralloc
    b GwSystem
}
asm void _kerjmp_GWSinglePrizeFlagSet(void) {
    nofralloc
    b GWSinglePrizeFlagSet
}
asm void _kerjmp_GWSinglePrizeFlagGet(void) {
    nofralloc
    b GWSinglePrizeFlagGet
}
asm void _kerjmp_GWSingleDataInit(void) {
    nofralloc
    b GWSingleDataInit
}
asm void _kerjmp_GWSinglePrizeSaveFlagSet(void) {
    nofralloc
    b GWSinglePrizeSaveFlagSet
}
asm void _kerjmp_GWSinglePrizeSaveFlagGet(void) {
    nofralloc
    b GWSinglePrizeSaveFlagGet
}
asm void _kerjmp_GWBankStarAdd(void) {
    nofralloc
    b GWBankStarAdd
}
asm void _kerjmp_GWBankStarSub(void) {
    nofralloc
    b GWBankStarSub
}
asm void _kerjmp_GWBankStarGet(void) {
    nofralloc
    b GWBankStarGet
}
asm void _kerjmp_GWBankStarAwardGet(void) {
    nofralloc
    b GWBankStarAwardGet
}
asm void _kerjmp_GWBankStarAwardReset(void) {
    nofralloc
    b GWBankStarAwardReset
}
asm void _kerjmp_GWSaveFlagSet(void) {
    nofralloc
    b GWSaveFlagSet
}
asm void _kerjmp_GWSaveFlagReset(void) {
    nofralloc
    b GWSaveFlagReset
}
asm void _kerjmp_GWSaveFlagGet(void) {
    nofralloc
    b GWSaveFlagGet
}
asm void _kerjmp_GWSingleMgFlagSet(void) {
    nofralloc
    b GWSingleMgFlagSet
}
asm void _kerjmp_GWSingleMgWinNumGet(void) {
    nofralloc
    b GWSingleMgWinNumGet
}
asm void _kerjmp_GWSingleMgWinNumSet(void) {
    nofralloc
    b GWSingleMgWinNumSet
}
asm void _kerjmp_GWSingleMgRecordNumGet(void) {
    nofralloc
    b GWSingleMgRecordNumGet
}
asm void _kerjmp_GWSingleMgRecordNumSet(void) {
    nofralloc
    b GWSingleMgRecordNumSet
}
asm void _kerjmp_HuTHPSprCreateVol(void) {
    nofralloc
    b HuTHPSprCreateVol
}
asm void _kerjmp_HuTHPSprCreate(void) {
    nofralloc
    b HuTHPSprCreate
}
asm void _kerjmp_HuTHP3DCreateVol(void) {
    nofralloc
    b HuTHP3DCreateVol
}
asm void _kerjmp_HuTHP3DCreate(void) {
    nofralloc
    b HuTHP3DCreate
}
asm void _kerjmp_HuTHPStop(void) {
    nofralloc
    b HuTHPStop
}
asm void _kerjmp_HuTHPClose(void) {
    nofralloc
    b HuTHPClose
}
asm void _kerjmp_HuTHPRestart(void) {
    nofralloc
    b HuTHPRestart
}
asm void _kerjmp_HuTHPEndCheck(void) {
    nofralloc
    b HuTHPEndCheck
}
asm void _kerjmp_HuTHPFrameGet(void) {
    nofralloc
    b HuTHPFrameGet
}
asm void _kerjmp_HuTHPTotalFrameGet(void) {
    nofralloc
    b HuTHPTotalFrameGet
}
asm void _kerjmp_HuTHPSetVolume(void) {
    nofralloc
    b HuTHPSetVolume
}
asm void _kerjmp_THPSimpleGetFrameRate(void) {
    nofralloc
    b THPSimpleGetFrameRate
}
asm void _kerjmp_HuTHPMatHook(void) {
    nofralloc
    b HuTHPMatHook
}
asm void _kerjmp_HuTHPStartCheck(void) {
    nofralloc
    b HuTHPStartCheck
}
asm void _kerjmp_HuCardCheck(void) {
    nofralloc
    b HuCardCheck
}
asm void _kerjmp_HuCardMount(void) {
    nofralloc
    b HuCardMount
}
asm void _kerjmp_HuCardFormat(void) {
    nofralloc
    b HuCardFormat
}
asm void _kerjmp_HuCardOpen(void) {
    nofralloc
    b HuCardOpen
}
asm void _kerjmp_HuCardRead(void) {
    nofralloc
    b HuCardRead
}
asm void _kerjmp_HuCardCreate(void) {
    nofralloc
    b HuCardCreate
}
asm void _kerjmp_HuCardClose(void) {
    nofralloc
    b HuCardClose
}
asm void _kerjmp_HuCardWrite(void) {
    nofralloc
    b HuCardWrite
}
asm void _kerjmp_HuCardDelete(void) {
    nofralloc
    b HuCardDelete
}
asm void _kerjmp_HuCardSectorSizeGet(void) {
    nofralloc
    b HuCardSectorSizeGet
}
asm void _kerjmp_HuCardFreeSpaceGet(void) {
    nofralloc
    b HuCardFreeSpaceGet
}
asm void _kerjmp_HuCardSlotCheck(void) {
    nofralloc
    b HuCardSlotCheck
}
asm void _kerjmp_HuCardWriteAsync(void) {
    nofralloc
    b HuCardWriteAsync
}
asm void _kerjmp_HuCardWriteCheck(void) {
    nofralloc
    b HuCardWriteCheck
}
asm void _kerjmp_HuCardWriteSleep(void) {
    nofralloc
    b HuCardWriteSleep
}
asm void _kerjmp_SLFileOpen(void) {
    nofralloc
    b SLFileOpen
}
asm void _kerjmp_SLFileCreate(void) {
    nofralloc
    b SLFileCreate
}
asm void _kerjmp_SLFileWrite(void) {
    nofralloc
    b SLFileWrite
}
asm void _kerjmp_SLFileClose(void) {
    nofralloc
    b SLFileClose
}
asm void _kerjmp_SLFileRead(void) {
    nofralloc
    b SLFileRead
}
asm void _kerjmp_SLSaveEmptySet(void) {
    nofralloc
    b SLSaveEmptySet
}
asm void _kerjmp_SLCurSlotNoSet(void) {
    nofralloc
    b SLCurSlotNoSet
}
asm void _kerjmp_SLCurSlotNoGet(void) {
    nofralloc
    b SLCurSlotNoGet
}
asm void _kerjmp_SLSaveDataMake(void) {
    nofralloc
    b SLSaveDataMake
}
asm void _kerjmp_SLSaveDataSlotMake(void) {
    nofralloc
    b SLSaveDataSlotMake
}
asm void _kerjmp_SLCommonSet(void) {
    nofralloc
    b SLCommonSet
}
asm void _kerjmp_SLBoardSave(void) {
    nofralloc
    b SLBoardSave
}
asm void _kerjmp_SLSave(void) {
    nofralloc
    b SLSave
}
asm void _kerjmp_SLCommonLoad(void) {
    nofralloc
    b SLCommonLoad
}
asm void _kerjmp_SLBoardLoad(void) {
    nofralloc
    b SLBoardLoad
}
asm void _kerjmp_SLLoad(void) {
    nofralloc
    b SLLoad
}
asm void _kerjmp_SLCurBoxNoSet(void) {
    nofralloc
    b SLCurBoxNoSet
}
asm void _kerjmp_SLCurBoxNoGet(void) {
    nofralloc
    b SLCurBoxNoGet
}
asm void _kerjmp_SLSaveFlagSet(void) {
    nofralloc
    b SLSaveFlagSet
}
asm void _kerjmp_SLSaveFlagGet(void) {
    nofralloc
    b SLSaveFlagGet
}
asm void _kerjmp_SLCheckSumCheck(void) {
    nofralloc
    b SLCheckSumCheck
}
asm void _kerjmp_SLCheckSumBoxSlotCheck(void) {
    nofralloc
    b SLCheckSumBoxSlotCheck
}
asm void _kerjmp_SLCheckSumGet(void) {
    nofralloc
    b SLCheckSumGet
}
asm void _kerjmp_SLCheckSumSlotGet(void) {
    nofralloc
    b SLCheckSumSlotGet
}
asm void _kerjmp_SLSerialNoGet(void) {
    nofralloc
    b SLSerialNoGet
}
asm void _kerjmp_SLSerialNoCheck(void) {
    nofralloc
    b SLSerialNoCheck
}
asm void _kerjmp_saveExecF(void) {
    nofralloc
    b saveExecF
}
asm void _kerjmp_SLWinIdSet(void) {
    nofralloc
    b SLWinIdSet
}
asm void _kerjmp_SLBoxBackupLoad(void) {
    nofralloc
    b SLBoxBackupLoad
}
asm void _kerjmp_SLBoxBackupSlotLoad(void) {
    nofralloc
    b SLBoxBackupSlotLoad
}
asm void _kerjmp_SLCheckSumBoxSet(void) {
    nofralloc
    b SLCheckSumBoxSet
}
asm void _kerjmp_SLBoxDataOffsetGet(void) {
    nofralloc
    b SLBoxDataOffsetGet
}
asm void _kerjmp_SLSaveBoardTurn(void) {
    nofralloc
    b SLSaveBoardTurn
}
asm void _kerjmp_SLSaveBoardEnd(void) {
    nofralloc
    b SLSaveBoardEnd
}
asm void _kerjmp_SLSaveMode(void) {
    nofralloc
    b SLSaveMode
}
asm void _kerjmp_curSlotNo(void) {
    nofralloc
    b curSlotNo
}
asm void _kerjmp_UnMountCnt(void) {
    nofralloc
    b UnMountCnt
}
asm void _kerjmp_SLCommonSaveCopy(void) {
    nofralloc
    b SLCommonSaveCopy
}
asm void _kerjmp_SLCommonLoadCopy(void) {
    nofralloc
    b SLCommonLoadCopy
}
asm void _kerjmp_SLSaveLanguageGet(void) {
    nofralloc
    b SLSaveLanguageGet
}
asm void _kerjmp__CheckFlag(void) {
    nofralloc
    b _CheckFlag
}
asm void _kerjmp__SetFlag(void) {
    nofralloc
    b _SetFlag
}
asm void _kerjmp__ClearFlag(void) {
    nofralloc
    b _ClearFlag
}
asm void _kerjmp_MgDataTbl(void) {
    nofralloc
    b MgDataTbl
}
asm void _kerjmp_MgModeSubMode(void) {
    nofralloc
    b MgModeSubMode
}
asm void _kerjmp_MgModeScore(void) {
    nofralloc
    b MgModeScore
}
asm void _kerjmp_MgModePlayNum(void) {
    nofralloc
    b MgModePlayNum
}
asm void _kerjmp_MgModeWork(void) {
    nofralloc
    b MgModeWork
}
asm void _kerjmp_MgModePlayNum_2(void) {
    nofralloc
    b MgModePlayNum
}
asm void _kerjmp_GwCommonBackup(void) {
    nofralloc
    b GwCommonBackup
}
asm void _kerjmp_lbl_802F3128(void) {
    nofralloc
    b lbl_802F3128
}
asm void _kerjmp_MgExitReq(void) {
    nofralloc
    b MgExitReq
}
asm void _kerjmp_MgPauseExitF(void) {
    nofralloc
    b MgPauseExitF
}
asm void _kerjmp_MgBoard2Force(void) {
    nofralloc
    b MgBoard2Force
}
asm void _kerjmp_MgNoGet(void) {
    nofralloc
    b MgNoGet
}
asm void _kerjmp_MiracleBookEvtNo(void) {
    nofralloc
    b MiracleBookEvtNo
}
asm void _kerjmp_MgSubMode(void) {
    nofralloc
    b MgSubMode
}
asm void _kerjmp_MgSubModeGet(void) {
    nofralloc
    b MgSubModeGet
}
asm void _kerjmp_MgModeOrder(void) {
    nofralloc
    b MgModeOrder
}
asm void _kerjmp_MgDecaScoreCalc(void) {
    nofralloc
    b MgDecaScoreCalc
}
asm void _kerjmp_MgInstExitF(void) {
    nofralloc
    b MgInstExitF
}
asm void _kerjmp_GWMgRecordSet(void) {
    nofralloc
    b GWMgRecordSet
}
asm void _kerjmp_GWMgRecordGet(void) {
    nofralloc
    b GWMgRecordGet
}
asm void _kerjmp_GWPlayNumAdd(void) {
    nofralloc
    b GWPlayNumAdd
}
asm void _kerjmp_GWPlayNumSet(void) {
    nofralloc
    b GWPlayNumSet
}
asm void _kerjmp_GWPlayNumGet(void) {
    nofralloc
    b GWPlayNumGet
}
asm void _kerjmp_GWCharPlayNumInc(void) {
    nofralloc
    b GWCharPlayNumInc
}
asm void _kerjmp_GWCharPlayNumGet(void) {
    nofralloc
    b GWCharPlayNumGet
}
asm void _kerjmp_GWCharPlayNumSet(void) {
    nofralloc
    b GWCharPlayNumSet
}
asm void _kerjmp_GWBoardMaxStarSet(void) {
    nofralloc
    b GWBoardMaxStarSet
}
asm void _kerjmp_GWBoardMaxStarGet(void) {
    nofralloc
    b GWBoardMaxStarGet
}
asm void _kerjmp_GWBoardMaxCoinSet(void) {
    nofralloc
    b GWBoardMaxCoinSet
}
asm void _kerjmp_GWBoardMaxCoinGet(void) {
    nofralloc
    b GWBoardMaxCoinGet
}
asm void _kerjmp_GWPlayerStarAdd(void) {
    nofralloc
    b GWPlayerStarAdd
}
asm void _kerjmp_GWPlayerStarGet(void) {
    nofralloc
    b GWPlayerStarGet
}
asm void _kerjmp_GWPlayerStarSet(void) {
    nofralloc
    b GWPlayerStarSet
}
asm void _kerjmp_GWPlayerCoinAdd(void) {
    nofralloc
    b GWPlayerCoinAdd
}
asm void _kerjmp_GWPlayerCoinSet(void) {
    nofralloc
    b GWPlayerCoinSet
}
asm void _kerjmp_GWPlayerCoinGet(void) {
    nofralloc
    b GWPlayerCoinGet
}
asm void _kerjmp_GWMgCustomReset(void) {
    nofralloc
    b GWMgCustomReset
}
asm void _kerjmp_GWMgCustomSet(void) {
    nofralloc
    b GWMgCustomSet
}
asm void _kerjmp_GWMgCustomGet(void) {
    nofralloc
    b GWMgCustomGet
}
asm void _kerjmp_GWMgUnlockGet(void) {
    nofralloc
    b GWMgUnlockGet
}
asm void _kerjmp_GWMgPlayNumSet(void) {
    nofralloc
    b GWMgPlayNumSet
}
asm void _kerjmp_GWMgPlayNumGet(void) {
    nofralloc
    b GWMgPlayNumGet
}
asm void _kerjmp_GWMgPlayNumAdd(void) {
    nofralloc
    b GWMgPlayNumAdd
}
asm void _kerjmp_GWPageReadFlagSet(void) {
    nofralloc
    b GWPageReadFlagSet
}
asm void _kerjmp_GWPageReadFlagGet(void) {
    nofralloc
    b GWPageReadFlagGet
}
asm void _kerjmp_GWMikeActRecordSet(void) {
    nofralloc
    b GWMikeActRecordSet
}
asm void _kerjmp_GWMikeActRecordGet(void) {
    nofralloc
    b GWMikeActRecordGet
}
asm void _kerjmp_GWSaveDebugSet(void) {
    nofralloc
    b GWSaveDebugSet
}
asm void _kerjmp_MgModeInt(void) {
    nofralloc
    b MgModeInt
}
asm void _kerjmp_MgModeFloat(void) {
    nofralloc
    b MgModeFloat
}
asm void _kerjmp_GwMgDecaScore(void) {
    nofralloc
    b GwMgDecaScore
}
asm void _kerjmp_GwLanguage(void) {
    nofralloc
    b GwLanguage
}
asm void _kerjmp_fmod(void) {
    nofralloc
    b fmod
}
asm void _kerjmp__savegpr_15(void) {
    nofralloc
    b _savegpr_15
}
asm void _kerjmp__restgpr_15(void) {
    nofralloc
    b _restgpr_15
}
asm void _kerjmp__savegpr_16(void) {
    nofralloc
    b _savegpr_16
}
asm void _kerjmp__restgpr_16(void) {
    nofralloc
    b _restgpr_16
}
asm void _kerjmp___save_gpr(void) {
    nofralloc
    b __save_gpr
}
asm void _kerjmp___restore_gpr(void) {
    nofralloc
    b __restore_gpr
}
asm void _kerjmp_omDBGMenuButton(void) {
    nofralloc
    b omDBGMenuButton
}
asm void _kerjmp_omDBGSystemKeyCheckSetup(void) {
    nofralloc
    b omDBGSystemKeyCheckSetup
}
asm void _kerjmp_msmSeStopAll(void) {
    nofralloc
    b msmSeStopAll
}
asm void _kerjmp_msmSeSetListener(void) {
    nofralloc
    b msmSeSetListener
}
asm void _kerjmp_msmSeUpdataListener(void) {
    nofralloc
    b msmSeUpdataListener
}
asm void _kerjmp_msmSeGetIndexPtr(void) {
    nofralloc
    b msmSeGetIndexPtr
}
asm void _kerjmp_msmMusSetMasterVolume(void) {
    nofralloc
    b msmMusSetMasterVolume
}
asm void _kerjmp_msmSysGetOutputMode(void) {
    nofralloc
    b msmSysGetOutputMode
}
asm void _kerjmp_msmSysSetGroupLoadMode(void) {
    nofralloc
    b msmSysSetGroupLoadMode
}
asm void _kerjmp_msmSysDelGroup(void) {
    nofralloc
    b msmSysDelGroup
}
asm void _kerjmp_WipeCreate(void) {
    nofralloc
    b WipeCreate
}
asm void _kerjmp_WipeColorSet(void) {
    nofralloc
    b WipeColorSet
}
asm void _kerjmp_omOvlReturnEx(void) {
    nofralloc
    b omOvlReturnEx
}
asm void _kerjmp_HuDataGetAsyncStat(void) {
    nofralloc
    b HuDataGetAsyncStat
}
asm void _kerjmp_omVibrate(void) {
    nofralloc
    b omVibrate
}
asm void _kerjmp_GMesOvlPrev(void) {
    nofralloc
    b GMesOvlPrev
}
asm void _kerjmp_MgTimerCreate(void) {
    nofralloc
    b MgTimerCreate
}
asm void _kerjmp_MgTimerKill(void) {
    nofralloc
    b MgTimerKill
}
asm void _kerjmp_MgTimerModeGet(void) {
    nofralloc
    b MgTimerModeGet
}
asm void _kerjmp_MgTimerModeOnSet(void) {
    nofralloc
    b MgTimerModeOnSet
}
asm void _kerjmp_MgTimerModeOffSet(void) {
    nofralloc
    b MgTimerModeOffSet
}
asm void _kerjmp_MgTimerParamSet(void) {
    nofralloc
    b MgTimerParamSet
}
asm void _kerjmp_MgTimerValueGet(void) {
    nofralloc
    b MgTimerValueGet
}
asm void _kerjmp_MgTimerDoneCheck(void) {
    nofralloc
    b MgTimerDoneCheck
}
asm void _kerjmp_MgTimerPosSet(void) {
    nofralloc
    b MgTimerPosSet
}
asm void _kerjmp_MgTimerPosGet(void) {
    nofralloc
    b MgTimerPosGet
}
asm void _kerjmp_MgTimerBackColorSet(void) {
    nofralloc
    b MgTimerBackColorSet
}
asm void _kerjmp_MgTimerColorSet(void) {
    nofralloc
    b MgTimerColorSet
}
asm void _kerjmp_MgTimerRecordSet(void) {
    nofralloc
    b MgTimerRecordSet
}
asm void _kerjmp_MgTimerRecordDispOn(void) {
    nofralloc
    b MgTimerRecordDispOn
}
asm void _kerjmp_MgTimerRecordDispOff(void) {
    nofralloc
    b MgTimerRecordDispOff
}
asm void _kerjmp_MgScoreInit(void) {
    nofralloc
    b MgScoreInit
}
asm void _kerjmp_MgScoreKill(void) {
    nofralloc
    b MgScoreKill
}
asm void _kerjmp_MgScoreModeGet(void) {
    nofralloc
    b MgScoreModeGet
}
asm void _kerjmp_MgScoreValueIntSet(void) {
    nofralloc
    b MgScoreValueIntSet
}
asm void _kerjmp_MgScoreValueIntGet(void) {
    nofralloc
    b MgScoreValueIntGet
}
asm void _kerjmp_MgScoreDigitNumSet(void) {
    nofralloc
    b MgScoreDigitNumSet
}
asm void _kerjmp_MgScoreDigitNumGet(void) {
    nofralloc
    b MgScoreDigitNumGet
}
asm void _kerjmp_MgScorePosSet(void) {
    nofralloc
    b MgScorePosSet
}
asm void _kerjmp_MgScorePosGet(void) {
    nofralloc
    b MgScorePosGet
}
asm void _kerjmp_MgScoreScaleSet(void) {
    nofralloc
    b MgScoreScaleSet
}
asm void _kerjmp_MgScoreScaleGet(void) {
    nofralloc
    b MgScoreScaleGet
}
asm void _kerjmp_MgScoreZRotSet(void) {
    nofralloc
    b MgScoreZRotSet
}
asm void _kerjmp_MgScoreZRotGet(void) {
    nofralloc
    b MgScoreZRotGet
}
asm void _kerjmp_MgScoreDigitWidthSet(void) {
    nofralloc
    b MgScoreDigitWidthSet
}
asm void _kerjmp_MgScoreDigitWidthGet(void) {
    nofralloc
    b MgScoreDigitWidthGet
}
asm void _kerjmp_MgScoreDispOn(void) {
    nofralloc
    b MgScoreDispOn
}
asm void _kerjmp_MgScoreDispOff(void) {
    nofralloc
    b MgScoreDispOff
}
asm void _kerjmp_MgScoreTPLvlSet(void) {
    nofralloc
    b MgScoreTPLvlSet
}
asm void _kerjmp_MgScoreTPLvlGet(void) {
    nofralloc
    b MgScoreTPLvlGet
}
asm void _kerjmp_MgScoreModeDefaultSet(void) {
    nofralloc
    b MgScoreModeDefaultSet
}
asm void _kerjmp_MgScoreCreate(void) {
    nofralloc
    b MgScoreCreate
}
asm void _kerjmp_MgScoreColorSet(void) {
    nofralloc
    b MgScoreColorSet
}
asm void _kerjmp_MgScoreDigitScaleSet(void) {
    nofralloc
    b MgScoreDigitScaleSet
}
asm void _kerjmp_MgScorePriSet(void) {
    nofralloc
    b MgScorePriSet
}
asm void _kerjmp_MgScoreUnitSet(void) {
    nofralloc
    b MgScoreUnitSet
}
asm void _kerjmp_MgScoreValueSet(void) {
    nofralloc
    b MgScoreValueSet
}
asm void _kerjmp_MgScoreValueNowSet(void) {
    nofralloc
    b MgScoreValueNowSet
}
asm void _kerjmp_MgScoreValueGet(void) {
    nofralloc
    b MgScoreValueGet
}
asm void _kerjmp_MgScoreSpeedSet(void) {
    nofralloc
    b MgScoreSpeedSet
}
asm void _kerjmp_MgSeqCreate(void) {
    nofralloc
    b MgSeqCreate
}
asm void _kerjmp_MgSeqCreatePrio(void) {
    nofralloc
    b MgSeqCreatePrio
}
asm void _kerjmp_MgSeqKill(void) {
    nofralloc
    b MgSeqKill
}
asm void _kerjmp_MgSeqModeGet(void) {
    nofralloc
    b MgSeqModeGet
}
asm void _kerjmp_MgSeqModeNext(void) {
    nofralloc
    b MgSeqModeNext
}
asm void _kerjmp_MgSeqModeSet(void) {
    nofralloc
    b MgSeqModeSet
}
asm void _kerjmp_MgSeqRecordSet(void) {
    nofralloc
    b MgSeqRecordSet
}
asm void _kerjmp_MgSeqModeChangeOff(void) {
    nofralloc
    b MgSeqModeChangeOff
}
asm void _kerjmp_MgSeqModeChangeOn(void) {
    nofralloc
    b MgSeqModeChangeOn
}
asm void _kerjmp_MgSeqStatGet(void) {
    nofralloc
    b MgSeqStatGet
}
asm void _kerjmp_MgSeqWinSet(void) {
    nofralloc
    b MgSeqWinSet
}
asm void _kerjmp_MgSeq8PWinSet(void) {
    nofralloc
    b MgSeq8PWinSet
}
asm void _kerjmp_MgSeqDrawSet(void) {
    nofralloc
    b MgSeqDrawSet
}
asm void _kerjmp_fn_80076948(void) {
    nofralloc
    b fn_80076948
}
asm void _kerjmp_MgSeqModeDelaySet(void) {
    nofralloc
    b MgSeqModeDelaySet
}
asm void _kerjmp_MgSeqModeHookAdd(void) {
    nofralloc
    b MgSeqModeHookAdd
}
asm void _kerjmp_MgSeqModeHookReset(void) {
    nofralloc
    b MgSeqModeHookReset
}
asm void _kerjmp_MgSeqTimerValueGet(void) {
    nofralloc
    b MgSeqTimerValueGet
}
asm void _kerjmp_MgSeqFrameNoGet(void) {
    nofralloc
    b MgSeqFrameNoGet
}
asm void _kerjmp_MgSeqFrameNoSet(void) {
    nofralloc
    b MgSeqFrameNoSet
}
asm void _kerjmp_MgSeqTimerGMesIDGet(void) {
    nofralloc
    b MgSeqTimerGMesIDGet
}
asm void _kerjmp_MgSeqTimerKill(void) {
    nofralloc
    b MgSeqTimerKill
}
asm void _kerjmp_MgSeqStatSet(void) {
    nofralloc
    b MgSeqStatSet
}
asm void _kerjmp_MgSeqStatReset(void) {
    nofralloc
    b MgSeqStatReset
}
asm void _kerjmp_omCameraViewInit(void) {
    nofralloc
    b omCameraViewInit
}
asm void _kerjmp_omCameraViewSetMulti(void) {
    nofralloc
    b omCameraViewSetMulti
}
asm void _kerjmp_omCameraViewSet(void) {
    nofralloc
    b omCameraViewSet
}
asm void _kerjmp_omCameraViewMoveSimpleMulti(void) {
    nofralloc
    b omCameraViewMoveSimpleMulti
}
asm void _kerjmp_omCameraViewMoveSimple(void) {
    nofralloc
    b omCameraViewMoveSimple
}
asm void _kerjmp_omCameraViewMoveMulti(void) {
    nofralloc
    b omCameraViewMoveMulti
}
asm void _kerjmp_omCameraViewMove(void) {
    nofralloc
    b omCameraViewMove
}
asm void _kerjmp_omCameraViewCheck(void) {
    nofralloc
    b omCameraViewCheck
}
asm void _kerjmp_MgActorObjectSetup(void) {
    nofralloc
    b MgActorObjectSetup
}
asm void _kerjmp_MgActorColMapInit(void) {
    nofralloc
    b MgActorColMapInit
}
asm void _kerjmp_MgPlayerPadSet(void) {
    nofralloc
    b MgPlayerPadSet
}
asm void _kerjmp_MgPlayerModeFuncSet(void) {
    nofralloc
    b MgPlayerModeFuncSet
}
asm void _kerjmp_MgPlayerCreate(void) {
    nofralloc
    b MgPlayerCreate
}
asm void _kerjmp_MgPlayerCreateJumpAlt(void) {
    nofralloc
    b MgPlayerCreateJumpAlt
}
asm void _kerjmp_MgActorCreate(void) {
    nofralloc
    b MgActorCreate
}
asm void _kerjmp_MgPlayerColDisable(void) {
    nofralloc
    b MgPlayerColDisable
}
asm void _kerjmp_MgActorExec(void) {
    nofralloc
    b MgActorExec
}
asm void _kerjmp_MgPlayerModeLandSet(void) {
    nofralloc
    b MgPlayerModeLandSet
}
asm void _kerjmp_MgPlayerModeSet(void) {
    nofralloc
    b MgPlayerModeSet
}
asm void _kerjmp_MgPlayerComStkOn(void) {
    nofralloc
    b MgPlayerComStkOn
}
asm void _kerjmp_MgPlayerComStkOff(void) {
    nofralloc
    b MgPlayerComStkOff
}
asm void _kerjmp_MgActorVecChase(void) {
    nofralloc
    b MgActorVecChase
}
asm void _kerjmp_MgActorVecChaseAlways(void) {
    nofralloc
    b MgActorVecChaseAlways
}
asm void _kerjmp_MgActorColAttrSet(void) {
    nofralloc
    b MgActorColAttrSet
}
asm void _kerjmp_MgActorColAttrReset(void) {
    nofralloc
    b MgActorColAttrReset
}
asm void _kerjmp_MgActorColAttrGet(void) {
    nofralloc
    b MgActorColAttrGet
}
asm void _kerjmp_MgActorColMapPolyGet(void) {
    nofralloc
    b MgActorColMapPolyGet
}
asm void _kerjmp_MgActorPosSet(void) {
    nofralloc
    b MgActorPosSet
}
asm void _kerjmp_MgActorPosSetRaw(void) {
    nofralloc
    b MgActorPosSetRaw
}
asm void _kerjmp_MgActorPosGet(void) {
    nofralloc
    b MgActorPosGet
}
asm void _kerjmp_MgPlayerDespawn(void) {
    nofralloc
    b MgPlayerDespawn
}
asm void _kerjmp_MgPlayerSpawn(void) {
    nofralloc
    b MgPlayerSpawn
}
asm void _kerjmp_MgPlayerDespawnSet(void) {
    nofralloc
    b MgPlayerDespawnSet
}
asm void _kerjmp_MgPlayerSpawnSet(void) {
    nofralloc
    b MgPlayerSpawnSet
}
asm void _kerjmp_MgPlayerVibrateCreate(void) {
    nofralloc
    b MgPlayerVibrateCreate
}
asm void _kerjmp_MgPlayerVibrateKill(void) {
    nofralloc
    b MgPlayerVibrateKill
}
asm void _kerjmp_MgActorColMapAttrParamSet(void) {
    nofralloc
    b MgActorColMapAttrParamSet
}
asm void _kerjmp_MgActorColMapAttrParamGet(void) {
    nofralloc
    b MgActorColMapAttrParamGet
}
asm void _kerjmp_MgActorColMapMaskSet(void) {
    nofralloc
    b MgActorColMapMaskSet
}
asm void _kerjmp_MgActorColMapMaskGet(void) {
    nofralloc
    b MgActorColMapMaskGet
}
asm void _kerjmp_MgActorColMaskSet(void) {
    nofralloc
    b MgActorColMaskSet
}
asm void _kerjmp_MgActorColMaskGet(void) {
    nofralloc
    b MgActorColMaskGet
}
asm void _kerjmp_MgPlayerAttrCheck(void) {
    nofralloc
    b MgPlayerAttrCheck
}
asm void _kerjmp_MgPlayerAttrSet(void) {
    nofralloc
    b MgPlayerAttrSet
}
asm void _kerjmp_MgPlayerAttrReset(void) {
    nofralloc
    b MgPlayerAttrReset
}
asm void _kerjmp_MgPlayerModeAttrCheck(void) {
    nofralloc
    b MgPlayerModeAttrCheck
}
asm void _kerjmp_MgPlayerModeAttrReset(void) {
    nofralloc
    b MgPlayerModeAttrReset
}
asm void _kerjmp_MgPlayerModeAttrSet(void) {
    nofralloc
    b MgPlayerModeAttrSet
}
asm void _kerjmp_MgPlayerColAttrCheck(void) {
    nofralloc
    b MgPlayerColAttrCheck
}
asm void _kerjmp_MgPlayerColAttrSet(void) {
    nofralloc
    b MgPlayerColAttrSet
}
asm void _kerjmp_MgPlayerStunSet(void) {
    nofralloc
    b MgPlayerStunSet
}
asm void _kerjmp_MgActorAltColReset(void) {
    nofralloc
    b MgActorAltColReset
}
asm void _kerjmp_MgActorAltColSet(void) {
    nofralloc
    b MgActorAltColSet
}
asm void _kerjmp_MgActorColCodeSet(void) {
    nofralloc
    b MgActorColCodeSet
}
asm void _kerjmp_MgActorColNormalSet(void) {
    nofralloc
    b MgActorColNormalSet
}
asm void _kerjmp_MgActorRotYSet(void) {
    nofralloc
    b MgActorRotYSet
}
asm void _kerjmp_MgActorRotYGet(void) {
    nofralloc
    b MgActorRotYGet
}
asm void _kerjmp_MgActorPushSet(void) {
    nofralloc
    b MgActorPushSet
}
asm void _kerjmp_MgActorPosSetHit(void) {
    nofralloc
    b MgActorPosSetHit
}
asm void _kerjmp_MgActorGravitySet(void) {
    nofralloc
    b MgActorGravitySet
}
asm void _kerjmp_MgActorVelYSet(void) {
    nofralloc
    b MgActorVelYSet
}
asm void _kerjmp_MgActorModeSet(void) {
    nofralloc
    b MgActorModeSet
}
asm void _kerjmp_MgActorVelSet(void) {
    nofralloc
    b MgActorVelSet
}
asm void _kerjmp_fn_80085E24(void) {
    nofralloc
    b fn_80085E24
}
asm void _kerjmp_CharModelFileNumGet(void) {
    nofralloc
    b CharModelFileNumGet
}
asm void _kerjmp_CharMotionFileNumGet(void) {
    nofralloc
    b CharMotionFileNumGet
}
asm void _kerjmp_lbl_802F2500(void) {
    nofralloc
    b lbl_802F2500
}
asm void _kerjmp_lbl_802F2504(void) {
    nofralloc
    b lbl_802F2504
}
asm void _kerjmp_lbl_802F2508(void) {
    nofralloc
    b lbl_802F2508
}
asm void _kerjmp__savefpr_22(void) {
    nofralloc
    b _savefpr_22
}
asm void _kerjmp__restfpr_22(void) {
    nofralloc
    b _restfpr_22
}
asm void _kerjmp__savefpr_24(void) {
    nofralloc
    b _savefpr_24
}
asm void _kerjmp__restfpr_24(void) {
    nofralloc
    b _restfpr_24
}
asm void _kerjmp__savefpr_27(void) {
    nofralloc
    b _savefpr_27
}
asm void _kerjmp__restfpr_27(void) {
    nofralloc
    b _restfpr_27
}
asm void _kerjmp__savefpr_28(void) {
    nofralloc
    b _savefpr_28
}
asm void _kerjmp__restfpr_28(void) {
    nofralloc
    b _restfpr_28
}
asm void _kerjmp___construct_array(void) {
    nofralloc
    b __construct_array
}
asm void _kerjmp___destroy_arr(void) {
    nofralloc
    b __destroy_arr
}
asm void _kerjmp___msl_assertion_failed(void) {
    nofralloc
    b __msl_assertion_failed
}
asm void _kerjmp___nw__FUl(void) {
    nofralloc
    b __nw__FUl
}
asm void _kerjmp___nwa__FUl(void) {
    nofralloc
    b __nwa__FUl
}
asm void _kerjmp___ptmf_test(void) {
    nofralloc
    b __ptmf_test
}
asm void _kerjmp___ptmf_scall(void) {
    nofralloc
    b __ptmf_scall
}
asm void _kerjmp___dla__FPv(void) {
    nofralloc
    b __dla__FPv
}
asm void _kerjmp_lbl_80240108(void) {
    nofralloc
    b lbl_80240108
}
asm void _kerjmp___ptmf_cmpr(void) {
    nofralloc
    b __ptmf_cmpr
}
asm void _kerjmp_HuDataDirCancelAsync(void) {
    nofralloc
    b HuDataDirCancelAsync
}
asm void _kerjmp_HuDataDirCloseAsync(void) {
    nofralloc
    b HuDataDirCloseAsync
}
asm void _kerjmp_HuTHPProcCheck(void) {
    nofralloc
    b HuTHPProcCheck
}
asm void _kerjmp_MBSaveInit(void) {
    nofralloc
    b MBSaveInit
}
asm void _kerjmp_MBPartyConfigSet(void) {
    nofralloc
    b MBPartyConfigSet
}
asm void _kerjmp_MBStoryConfigSet(void) {
    nofralloc
    b MBStoryConfigSet
}
asm void _kerjmp_fn_8014D430(void) {
    nofralloc
    b fn_8014D430
}
asm void _kerjmp_fn_8014D518(void) {
    nofralloc
    b fn_8014D518
}
asm void _kerjmp_HuLoadProcStart(void) {
    nofralloc
    b HuLoadProcStart
}
asm void _kerjmp_GwMgNightF(void) {
    nofralloc
    b GwMgNightF
}
asm void _kerjmp_HuMCSysInit(void) {
    nofralloc
    b HuMCSysInit
}
asm void _kerjmp_HuMCInit(void) {
    nofralloc
    b HuMCInit
}
asm void _kerjmp_HuMCClose(void) {
    nofralloc
    b HuMCClose
}
asm void _kerjmp_HuMCContextSet(void) {
    nofralloc
    b HuMCContextSet
}
asm void _kerjmp_HuMCResponseGet2(void) {
    nofralloc
    b HuMCResponseGet2
}
asm void _kerjmp_HuMCStatGet(void) {
    nofralloc
    b HuMCStatGet
}
asm void _kerjmp_HuMCContextCallbackSet(void) {
    nofralloc
    b HuMCContextCallbackSet
}
asm void _kerjmp_HuMCResponseGet(void) {
    nofralloc
    b HuMCResponseGet
}
asm void _kerjmp_HuMCContextCreate(void) {
    nofralloc
    b HuMCContextCreate
}
asm void _kerjmp_HuMCContextKill(void) {
    nofralloc
    b HuMCContextKill
}
asm void _kerjmp_HuMCConfThresholdSet(void) {
    nofralloc
    b HuMCConfThresholdSet
}
asm void _kerjmp_HuMCCurResponseGet(void) {
    nofralloc
    b HuMCCurResponseGet
}
asm void _kerjmp_HuMCButtonGet(void) {
    nofralloc
    b HuMCButtonGet
}
asm void _kerjmp_HuMCButtonDownGet(void) {
    nofralloc
    b HuMCButtonDownGet
}
asm void _kerjmp_HuMCProbe(void) {
    nofralloc
    b HuMCProbe
}
asm void _kerjmp_HuMCMount(void) {
    nofralloc
    b HuMCMount
}
asm void _kerjmp_HuMicSprCreate(void) {
    nofralloc
    b HuMicSprCreate
}
asm void _kerjmp_HuMicSprKill(void) {
    nofralloc
    b HuMicSprKill
}
asm void _kerjmp_HuMCMicGet(void) {
    nofralloc
    b HuMCMicGet
}
asm void _kerjmp_HuMCMicSet(void) {
    nofralloc
    b HuMCMicSet
}
asm void _kerjmp_HuMCSelWinCreate(void) {
    nofralloc
    b HuMCSelWinCreate
}
asm void _kerjmp_HuMCSelWinKill(void) {
    nofralloc
    b HuMCSelWinKill
}
asm void _kerjmp_HuMCSelWinItemSet(void) {
    nofralloc
    b HuMCSelWinItemSet
}
asm void _kerjmp_HuMCSelWinItemRandSet(void) {
    nofralloc
    b HuMCSelWinItemRandSet
}
asm void _kerjmp_HuMCSelWinCheck(void) {
    nofralloc
    b HuMCSelWinCheck
}
asm void _kerjmp_HuMCSelModeGet(void) {
    nofralloc
    b HuMCSelModeGet
}
asm void _kerjmp_HuMCSelWinContextSet(void) {
    nofralloc
    b HuMCSelWinContextSet
}
asm void _kerjmp_HuMCSelWinChoiceGet(void) {
    nofralloc
    b HuMCSelWinChoiceGet
}
asm void _kerjmp_HuMCSelWinContextKill(void) {
    nofralloc
    b HuMCSelWinContextKill
}
asm void _kerjmp_HuMCSelAnswerTimeSet(void) {
    nofralloc
    b HuMCSelAnswerTimeSet
}
asm void _kerjmp_HuMCSelAnswerTimeGet(void) {
    nofralloc
    b HuMCSelAnswerTimeGet
}
asm void _kerjmp_HuMCListenerCreate(void) {
    nofralloc
    b HuMCListenerCreate
}
asm void _kerjmp_HuMCListenerKill(void) {
    nofralloc
    b HuMCListenerKill
}
asm void _kerjmp_HuMCSessionSet(void) {
    nofralloc
    b HuMCSessionSet
}
asm void _kerjmp_HuMCSessionKill(void) {
    nofralloc
    b HuMCSessionKill
}
asm void _kerjmp_HuMCSessionClose(void) {
    nofralloc
    b HuMCSessionClose
}
asm void _kerjmp_HuMCUnkResponseCheck(void) {
    nofralloc
    b HuMCUnkResponseCheck
}
asm void _kerjmp_HuMCNewResponseGet(void) {
    nofralloc
    b HuMCNewResponseGet
}
asm void _kerjmp_HuMCVolSampleCreate(void) {
    nofralloc
    b HuMCVolSampleCreate
}
asm void _kerjmp_HuMCVolGet(void) {
    nofralloc
    b HuMCVolGet
}
asm void _kerjmp_HuMCShiftsSet(void) {
    nofralloc
    b HuMCShiftsSet
}
asm void _kerjmp_HuMCThreadPriSet(void) {
    nofralloc
    b HuMCThreadPriSet
}
asm void _kerjmp_fn_801536E0(void) {
    nofralloc
    b fn_801536E0
}
asm void _kerjmp_fn_801536E4(void) {
    nofralloc
    b fn_801536E4
}
asm void _kerjmp_MBBranchInit(void) {
    nofralloc
    b MBBranchInit
}
asm void _kerjmp_MBBranchEvent(void) {
    nofralloc
    b MBBranchEvent
}
asm void _kerjmp_MBBranchEventDebug(void) {
    nofralloc
    b MBBranchEventDebug
}
asm void _kerjmp_MBBranchMoveFlagSet(void) {
    nofralloc
    b MBBranchMoveFlagSet
}
asm void _kerjmp_MBBranchMoveFlagReset(void) {
    nofralloc
    b MBBranchMoveFlagReset
}
asm void _kerjmp_MBBranchMoveFlagGet(void) {
    nofralloc
    b MBBranchMoveFlagGet
}
asm void _kerjmp_MBBranchFlagSet(void) {
    nofralloc
    b MBBranchFlagSet
}
asm void _kerjmp_MBBranchFlagReset(void) {
    nofralloc
    b MBBranchFlagReset
}
asm void _kerjmp_MBBranchFlagGet(void) {
    nofralloc
    b MBBranchFlagGet
}
asm void _kerjmp_MBBranchCheck(void) {
    nofralloc
    b MBBranchCheck
}
asm void _kerjmp_MBBranchComChoiceHookSet(void) {
    nofralloc
    b MBBranchComChoiceHookSet
}
asm void _kerjmp_MBBranchValidLinkNumGet(void) {
    nofralloc
    b MBBranchValidLinkNumGet
}
asm void _kerjmp_MBBranchValidLinkToNumGet(void) {
    nofralloc
    b MBBranchValidLinkToNumGet
}
asm void _kerjmp_MBCameraCreate(void) {
    nofralloc
    b MBCameraCreate
}
asm void _kerjmp_MBCameraZoomSet(void) {
    nofralloc
    b MBCameraZoomSet
}
asm void _kerjmp_MBCameraZoomGet(void) {
    nofralloc
    b MBCameraZoomGet
}
asm void _kerjmp_MBCameraRotSetV(void) {
    nofralloc
    b MBCameraRotSetV
}
asm void _kerjmp_MBCameraRotSet(void) {
    nofralloc
    b MBCameraRotSet
}
asm void _kerjmp_MBCameraRotGet(void) {
    nofralloc
    b MBCameraRotGet
}
asm void _kerjmp_MBCameraPosTargetSetV(void) {
    nofralloc
    b MBCameraPosTargetSetV
}
asm void _kerjmp_MBCameraPosTargetSet(void) {
    nofralloc
    b MBCameraPosTargetSet
}
asm void _kerjmp_MBCameraPosTargetGet(void) {
    nofralloc
    b MBCameraPosTargetGet
}
asm void _kerjmp_MBCameraPosSetV(void) {
    nofralloc
    b MBCameraPosSetV
}
asm void _kerjmp_MBCameraPosSet(void) {
    nofralloc
    b MBCameraPosSet
}
asm void _kerjmp_MBCameraPosGet(void) {
    nofralloc
    b MBCameraPosGet
}
asm void _kerjmp_MBCameraOffsetSetV(void) {
    nofralloc
    b MBCameraOffsetSetV
}
asm void _kerjmp_MBCameraOffsetSet(void) {
    nofralloc
    b MBCameraOffsetSet
}
asm void _kerjmp_MBCameraOffsetGet(void) {
    nofralloc
    b MBCameraOffsetGet
}
asm void _kerjmp_MBCameraDirGet(void) {
    nofralloc
    b MBCameraDirGet
}
asm void _kerjmp_MBCameraPosDirGet(void) {
    nofralloc
    b MBCameraPosDirGet
}
asm void _kerjmp_MBCameraPosHookSet(void) {
    nofralloc
    b MBCameraPosHookSet
}
asm void _kerjmp_MBCameraBitSet(void) {
    nofralloc
    b MBCameraBitSet
}
asm void _kerjmp_MBCameraFovSet(void) {
    nofralloc
    b MBCameraFovSet
}
asm void _kerjmp_MBCameraScissorSet(void) {
    nofralloc
    b MBCameraScissorSet
}
asm void _kerjmp_MBCameraNearFarSet(void) {
    nofralloc
    b MBCameraNearFarSet
}
asm void _kerjmp_MBCameraNearFarGet(void) {
    nofralloc
    b MBCameraNearFarGet
}
asm void _kerjmp_MBCameraGet(void) {
    nofralloc
    b MBCameraGet
}
asm void _kerjmp_MBCameraPush(void) {
    nofralloc
    b MBCameraPush
}
asm void _kerjmp_MBCameraIdPop(void) {
    nofralloc
    b MBCameraIdPop
}
asm void _kerjmp_MBCameraPop(void) {
    nofralloc
    b MBCameraPop
}
asm void _kerjmp_MBCameraLookAtGet(void) {
    nofralloc
    b MBCameraLookAtGet
}
asm void _kerjmp_MBCameraLookAtInvGet(void) {
    nofralloc
    b MBCameraLookAtInvGet
}
asm void _kerjmp_MBCameraCurveTypeSet(void) {
    nofralloc
    b MBCameraCurveTypeSet
}
asm void _kerjmp_MBCameraCurveTypeGet(void) {
    nofralloc
    b MBCameraCurveTypeGet
}
asm void _kerjmp_MBCameraCullCheck(void) {
    nofralloc
    b MBCameraCullCheck
}
asm void _kerjmp_MBCameraViewSet(void) {
    nofralloc
    b MBCameraViewSet
}
asm void _kerjmp_MBCameraViewWarp(void) {
    nofralloc
    b MBCameraViewWarp
}
asm void _kerjmp_MBCameraViewGet(void) {
    nofralloc
    b MBCameraViewGet
}
asm void _kerjmp_MBCameraViewNoGet(void) {
    nofralloc
    b MBCameraViewNoGet
}
asm void _kerjmp_MBCameraViewZoomGet(void) {
    nofralloc
    b MBCameraViewZoomGet
}
asm void _kerjmp_MBCameraViewRotXGet(void) {
    nofralloc
    b MBCameraViewRotXGet
}
asm void _kerjmp_MBCameraPlayerViewAngleGet(void) {
    nofralloc
    b MBCameraPlayerViewAngleGet
}
asm void _kerjmp_MBCameraPlayerViewOfsGet(void) {
    nofralloc
    b MBCameraPlayerViewOfsGet
}
asm void _kerjmp_MBCameraMasuViewNextSet(void) {
    nofralloc
    b MBCameraMasuViewNextSet
}
asm void _kerjmp_MBCameraMasuViewNextSnapSet(void) {
    nofralloc
    b MBCameraMasuViewNextSnapSet
}
asm void _kerjmp_MBCameraPlayerViewNextSet(void) {
    nofralloc
    b MBCameraPlayerViewNextSet
}
asm void _kerjmp_MBCameraPlayerViewNextSnapSet(void) {
    nofralloc
    b MBCameraPlayerViewNextSnapSet
}
asm void _kerjmp_MBCameraFocusReset(void) {
    nofralloc
    b MBCameraFocusReset
}
asm void _kerjmp_MBCameraFocusPosSet(void) {
    nofralloc
    b MBCameraFocusPosSet
}
asm void _kerjmp_MBCameraFocusPosAdd(void) {
    nofralloc
    b MBCameraFocusPosAdd
}
asm void _kerjmp_MBCameraFocusPlayerSet(void) {
    nofralloc
    b MBCameraFocusPlayerSet
}
asm void _kerjmp_MBCameraFocusPlayerAdd(void) {
    nofralloc
    b MBCameraFocusPlayerAdd
}
asm void _kerjmp_MBCameraFocusModelSet(void) {
    nofralloc
    b MBCameraFocusModelSet
}
asm void _kerjmp_MBCameraFocusModelAdd(void) {
    nofralloc
    b MBCameraFocusModelAdd
}
asm void _kerjmp_MBCameraFocusMasuSet(void) {
    nofralloc
    b MBCameraFocusMasuSet
}
asm void _kerjmp_MBCameraFocusMasuAdd(void) {
    nofralloc
    b MBCameraFocusMasuAdd
}
asm void _kerjmp_MBCameraSkipSet(void) {
    nofralloc
    b MBCameraSkipSet
}
asm void _kerjmp_MBCameraSpeedSet(void) {
    nofralloc
    b MBCameraSpeedSet
}
asm void _kerjmp_MBCameraPosViewSet(void) {
    nofralloc
    b MBCameraPosViewSet
}
asm void _kerjmp_MBCameraPlayerViewSet(void) {
    nofralloc
    b MBCameraPlayerViewSet
}
asm void _kerjmp_MBCameraModelViewSet(void) {
    nofralloc
    b MBCameraModelViewSet
}
asm void _kerjmp_MBCameraMasuViewSet(void) {
    nofralloc
    b MBCameraMasuViewSet
}
asm void _kerjmp_MBCameraQuakeSet(void) {
    nofralloc
    b MBCameraQuakeSet
}
asm void _kerjmp_MBCameraQuakeReset(void) {
    nofralloc
    b MBCameraQuakeReset
}
asm void _kerjmp_MBCameraMotionStop(void) {
    nofralloc
    b MBCameraMotionStop
}
asm void _kerjmp_MBCameraMotionCheck(void) {
    nofralloc
    b MBCameraMotionCheck
}
asm void _kerjmp_MBCameraMotionWait(void) {
    nofralloc
    b MBCameraMotionWait
}
asm void _kerjmp_MBCapsuleSelect(void) {
    nofralloc
    b MBCapsuleSelect
}
asm void _kerjmp_MBCapsuleRemove(void) {
    nofralloc
    b MBCapsuleRemove
}
asm void _kerjmp_fn_8019E998(void) {
    nofralloc
    b fn_8019E998
}
asm void _kerjmp_fn_8019E99C(void) {
    nofralloc
    b fn_8019E99C
}
asm void _kerjmp_fn_8019E9A0(void) {
    nofralloc
    b fn_8019E9A0
}
asm void _kerjmp_fn_8019E9A4(void) {
    nofralloc
    b fn_8019E9A4
}
asm void _kerjmp_fn_8019E9A8(void) {
    nofralloc
    b fn_8019E9A8
}
asm void _kerjmp_fn_8019E9AC(void) {
    nofralloc
    b fn_8019E9AC
}
asm void _kerjmp_MBCapsuleSelectSizeSet(void) {
    nofralloc
    b MBCapsuleSelectSizeSet
}
asm void _kerjmp_MBCapsuleEscapeCheck(void) {
    nofralloc
    b MBCapsuleEscapeCheck
}
asm void _kerjmp_MBCapsuleSelResultSet(void) {
    nofralloc
    b MBCapsuleSelResultSet
}
asm void _kerjmp_MBCapsuleSelResultGet(void) {
    nofralloc
    b MBCapsuleSelResultGet
}
asm void _kerjmp_MBCapsuleSelResultReset(void) {
    nofralloc
    b MBCapsuleSelResultReset
}
asm void _kerjmp_MBCapsuleSelFocusSet(void) {
    nofralloc
    b MBCapsuleSelFocusSet
}
asm void _kerjmp_MBMasuCapsuleEvent(void) {
    nofralloc
    b MBMasuCapsuleEvent
}
asm void _kerjmp_MBCapsuleMasuObjInit(void) {
    nofralloc
    b MBCapsuleMasuObjInit
}
asm void _kerjmp_MBCapsuleMasuObjClose(void) {
    nofralloc
    b MBCapsuleMasuObjClose
}
asm void _kerjmp_MBCapsuleMasuObjCreateAll(void) {
    nofralloc
    b MBCapsuleMasuObjCreateAll
}
asm void _kerjmp_MBCapsuleMasuObjCreate(void) {
    nofralloc
    b MBCapsuleMasuObjCreate
}
asm void _kerjmp_MBCapsuleMasuDispSet(void) {
    nofralloc
    b MBCapsuleMasuDispSet
}
asm void _kerjmp_MBCapsulePlayerTake(void) {
    nofralloc
    b MBCapsulePlayerTake
}
asm void _kerjmp_MBCapsuleMotionSet(void) {
    nofralloc
    b MBCapsuleMotionSet
}
asm void _kerjmp_MBCapsuleMotionUpdate(void) {
    nofralloc
    b MBCapsuleMotionUpdate
}
asm void _kerjmp_MBCapsuleWipeEvent(void) {
    nofralloc
    b MBCapsuleWipeEvent
}
asm void _kerjmp_MBCapsuleBezier(void) {
    nofralloc
    b MBCapsuleBezier
}
asm void _kerjmp_MBCapsuleBezierUpdate(void) {
    nofralloc
    b MBCapsuleBezierUpdate
}
asm void _kerjmp_MBCapsuleKinoko(void) {
    nofralloc
    b MBCapsuleKinoko
}
asm void _kerjmp_MBCapsuleKinokoDestroy(void) {
    nofralloc
    b MBCapsuleKinokoDestroy
}
asm void _kerjmp_MBCapsuleSKinoko(void) {
    nofralloc
    b MBCapsuleSKinoko
}
asm void _kerjmp_MBCapsuleSKinokoDestroy(void) {
    nofralloc
    b MBCapsuleSKinokoDestroy
}
asm void _kerjmp_MBCapsulePKinoko(void) {
    nofralloc
    b MBCapsulePKinoko
}
asm void _kerjmp_MBCapsulePKinokoDestroy(void) {
    nofralloc
    b MBCapsulePKinokoDestroy
}
asm void _kerjmp_MBCapsuleMKinoko(void) {
    nofralloc
    b MBCapsuleMKinoko
}
asm void _kerjmp_MBCapsuleMKinokoDestroy(void) {
    nofralloc
    b MBCapsuleMKinokoDestroy
}
asm void _kerjmp_MBCapsuleHanachan(void) {
    nofralloc
    b MBCapsuleHanachan
}
asm void _kerjmp_MBCapsuleHanachanTeam(void) {
    nofralloc
    b MBCapsuleHanachanTeam
}
asm void _kerjmp_MBCapsuleHanachanDestroy(void) {
    nofralloc
    b MBCapsuleHanachanDestroy
}
asm void _kerjmp_MBCapsuleTaihou(void) {
    nofralloc
    b MBCapsuleTaihou
}
asm void _kerjmp_MBCapsuleTaihouTeam(void) {
    nofralloc
    b MBCapsuleTaihouTeam
}
asm void _kerjmp_MBCapsuleTaihouDestroy(void) {
    nofralloc
    b MBCapsuleTaihouDestroy
}
asm void _kerjmp_MBCapsuleTaihouFlagSet(void) {
    nofralloc
    b MBCapsuleTaihouFlagSet
}
asm void _kerjmp_MBCapsuleHone(void) {
    nofralloc
    b MBCapsuleHone
}
asm void _kerjmp_MBCapsuleHoneDestroy(void) {
    nofralloc
    b MBCapsuleHoneDestroy
}
asm void _kerjmp_MBKinokoObjCreate(void) {
    nofralloc
    b MBKinokoObjCreate
}
asm void _kerjmp_MBKinokoObjShrinkSet(void) {
    nofralloc
    b MBKinokoObjShrinkSet
}
asm void _kerjmp_MBCapsuleHammerBro(void) {
    nofralloc
    b MBCapsuleHammerBro
}
asm void _kerjmp_MBCapsuleHammerBroDestroy(void) {
    nofralloc
    b MBCapsuleHammerBroDestroy
}
asm void _kerjmp_MBCapsulePakkun(void) {
    nofralloc
    b MBCapsulePakkun
}
asm void _kerjmp_MBCapsulePakkunDestroy(void) {
    nofralloc
    b MBCapsulePakkunDestroy
}
asm void _kerjmp_MBCapsuleYariho(void) {
    nofralloc
    b MBCapsuleYariho
}
asm void _kerjmp_MBCapsuleYarihoDestroy(void) {
    nofralloc
    b MBCapsuleYarihoDestroy
}
asm void _kerjmp_MBCapsuleKamec(void) {
    nofralloc
    b MBCapsuleKamec
}
asm void _kerjmp_MBCapsuleKamecDestroy(void) {
    nofralloc
    b MBCapsuleKamecDestroy
}
asm void _kerjmp_MBCapsuleKokameck(void) {
    nofralloc
    b MBCapsuleKokameck
}
asm void _kerjmp_MBCapsuleKokameckDestroy(void) {
    nofralloc
    b MBCapsuleKokameckDestroy
}
asm void _kerjmp_MBCapsuleThrowman(void) {
    nofralloc
    b MBCapsuleThrowman
}
asm void _kerjmp_MBCapsuleThrowmanDestroy(void) {
    nofralloc
    b MBCapsuleThrowmanDestroy
}
asm void _kerjmp_MBCapsuleTeresa(void) {
    nofralloc
    b MBCapsuleTeresa
}
asm void _kerjmp_MBCapsuleTeresaDestroy(void) {
    nofralloc
    b MBCapsuleTeresaDestroy
}
asm void _kerjmp_MBTeresaEndHookSet(void) {
    nofralloc
    b MBTeresaEndHookSet
}
asm void _kerjmp_MBCapsuleTogezo(void) {
    nofralloc
    b MBCapsuleTogezo
}
asm void _kerjmp_MBCapsuleTogezoDestroy(void) {
    nofralloc
    b MBCapsuleTogezoDestroy
}
asm void _kerjmp_MBCapsuleTogezoMetal(void) {
    nofralloc
    b MBCapsuleTogezoMetal
}
asm void _kerjmp_MBCapsuleTogezoMotReset(void) {
    nofralloc
    b MBCapsuleTogezoMotReset
}
asm void _kerjmp_MBCapsuleBiriQ(void) {
    nofralloc
    b MBCapsuleBiriQ
}
asm void _kerjmp_MBCapsuleBiriQDestroy(void) {
    nofralloc
    b MBCapsuleBiriQDestroy
}
asm void _kerjmp_MBCapsuleBiriQMetal(void) {
    nofralloc
    b MBCapsuleBiriQMetal
}
asm void _kerjmp_MBCapsuleBiriQMotReset(void) {
    nofralloc
    b MBCapsuleBiriQMotReset
}
asm void _kerjmp_MBBiriQShock(void) {
    nofralloc
    b MBBiriQShock
}
asm void _kerjmp_MBCapsuleMasuEndGet(void) {
    nofralloc
    b MBCapsuleMasuEndGet
}
asm void _kerjmp_MBBiriQShockFGet(void) {
    nofralloc
    b MBBiriQShockFGet
}
asm void _kerjmp_MBBiriQShockFSet(void) {
    nofralloc
    b MBBiriQShockFSet
}
asm void _kerjmp_MBCapsuleTumuji(void) {
    nofralloc
    b MBCapsuleTumuji
}
asm void _kerjmp_MBCapsuleTumujiTeam(void) {
    nofralloc
    b MBCapsuleTumujiTeam
}
asm void _kerjmp_MBCapsuleTumujiMetal(void) {
    nofralloc
    b MBCapsuleTumujiMetal
}
asm void _kerjmp_MBCapsuleTumujiDestroy(void) {
    nofralloc
    b MBCapsuleTumujiDestroy
}
asm void _kerjmp_MBCapsuleTumujiMotReset(void) {
    nofralloc
    b MBCapsuleTumujiMotReset
}
asm void _kerjmp_MBCapsuleDossun(void) {
    nofralloc
    b MBCapsuleDossun
}
asm void _kerjmp_MBCapsuleDossunTeam(void) {
    nofralloc
    b MBCapsuleDossunTeam
}
asm void _kerjmp_MBCapsuleDossunMetal(void) {
    nofralloc
    b MBCapsuleDossunMetal
}
asm void _kerjmp_MBCapsuleDossunDestroy(void) {
    nofralloc
    b MBCapsuleDossunDestroy
}
asm void _kerjmp_MBCapsuleDossunMotReset(void) {
    nofralloc
    b MBCapsuleDossunMotReset
}
asm void _kerjmp_MBCapsuleDokan(void) {
    nofralloc
    b MBCapsuleDokan
}
asm void _kerjmp_MBCapsuleDokanTeam(void) {
    nofralloc
    b MBCapsuleDokanTeam
}
asm void _kerjmp_MBCapsuleDokanMetal(void) {
    nofralloc
    b MBCapsuleDokanMetal
}
asm void _kerjmp_MBCapsuleDokanDestroy(void) {
    nofralloc
    b MBCapsuleDokanDestroy
}
asm void _kerjmp_MBCapsuleDokanMotReset(void) {
    nofralloc
    b MBCapsuleDokanMotReset
}
asm void _kerjmp_MBCapsuleBomhei(void) {
    nofralloc
    b MBCapsuleBomhei
}
asm void _kerjmp_MBCapsuleBomheiTeam(void) {
    nofralloc
    b MBCapsuleBomheiTeam
}
asm void _kerjmp_MBCapsuleBomheiMetal(void) {
    nofralloc
    b MBCapsuleBomheiMetal
}
asm void _kerjmp_MBCapsuleBomheiDestroy(void) {
    nofralloc
    b MBCapsuleBomheiDestroy
}
asm void _kerjmp_MBCapsuleBomheiMotReset(void) {
    nofralloc
    b MBCapsuleBomheiMotReset
}
asm void _kerjmp_MBCapsuleSpFire(void) {
    nofralloc
    b MBCapsuleSpFire
}
asm void _kerjmp_MBCapsuleSpFireDestroy(void) {
    nofralloc
    b MBCapsuleSpFireDestroy
}
asm void _kerjmp_MBSpFireStart(void) {
    nofralloc
    b MBSpFireStart
}
asm void _kerjmp_MBSpFireMain(void) {
    nofralloc
    b MBSpFireMain
}
asm void _kerjmp_MBSpFireEnd(void) {
    nofralloc
    b MBSpFireEnd
}
asm void _kerjmp_MBCapsuleFlower(void) {
    nofralloc
    b MBCapsuleFlower
}
asm void _kerjmp_MBCapsuleFlowerDestroy(void) {
    nofralloc
    b MBCapsuleFlowerDestroy
}
asm void _kerjmp_MBFlowerBegin(void) {
    nofralloc
    b MBFlowerBegin
}
asm void _kerjmp_MBFlowerMain(void) {
    nofralloc
    b MBFlowerMain
}
asm void _kerjmp_MBCapsuleTamago(void) {
    nofralloc
    b MBCapsuleTamago
}
asm void _kerjmp_MBCapsuleTamagoTeam(void) {
    nofralloc
    b MBCapsuleTamagoTeam
}
asm void _kerjmp_MBCapsuleTamagoDestroy(void) {
    nofralloc
    b MBCapsuleTamagoDestroy
}
asm void _kerjmp_MBTamagoBegin(void) {
    nofralloc
    b MBTamagoBegin
}
asm void _kerjmp_MBTamagoMain(void) {
    nofralloc
    b MBTamagoMain
}
asm void _kerjmp_MBTamagoDispSet(void) {
    nofralloc
    b MBTamagoDispSet
}
asm void _kerjmp_MBTamagoEnableSet(void) {
    nofralloc
    b MBTamagoEnableSet
}
asm void _kerjmp_MBCapsuleVaccum(void) {
    nofralloc
    b MBCapsuleVaccum
}
asm void _kerjmp_MBCapsuleVaccumDestroy(void) {
    nofralloc
    b MBCapsuleVaccumDestroy
}
asm void _kerjmp_MBCapsuleBikkuri(void) {
    nofralloc
    b MBCapsuleBikkuri
}
asm void _kerjmp_MBCapsuleBikkuriDestroy(void) {
    nofralloc
    b MBCapsuleBikkuriDestroy
}
asm void _kerjmp_MBBikkuriMain(void) {
    nofralloc
    b MBBikkuriMain
}
asm void _kerjmp_MBBikkuriEnd(void) {
    nofralloc
    b MBBikkuriEnd
}
asm void _kerjmp_MBBikkuriBegin(void) {
    nofralloc
    b MBBikkuriBegin
}
asm void _kerjmp_MBBikkuriMasuNextGet(void) {
    nofralloc
    b MBBikkuriMasuNextGet
}
asm void _kerjmp_MBBikkuriMasuHookSet(void) {
    nofralloc
    b MBBikkuriMasuHookSet
}
asm void _kerjmp_MBCapsuleTriKinoko(void) {
    nofralloc
    b MBCapsuleTriKinoko
}
asm void _kerjmp_MBCapsuleTriKinokoDestroy(void) {
    nofralloc
    b MBCapsuleTriKinokoDestroy
}
asm void _kerjmp_MBSaiRepeat(void) {
    nofralloc
    b MBSaiRepeat
}
asm void _kerjmp_MBCapsuleSpecialInit(void) {
    nofralloc
    b MBCapsuleSpecialInit
}
asm void _kerjmp_MBCapsuleMiniKoopa(void) {
    nofralloc
    b MBCapsuleMiniKoopa
}
asm void _kerjmp_MBCapsuleMiniKoopaDestroy(void) {
    nofralloc
    b MBCapsuleMiniKoopaDestroy
}
asm void _kerjmp_MBCapsuleDonkey(void) {
    nofralloc
    b MBCapsuleDonkey
}
asm void _kerjmp_MBCapsuleDonkeyDestroy(void) {
    nofralloc
    b MBCapsuleDonkeyDestroy
}
asm void _kerjmp_MBCapsuleKoopa(void) {
    nofralloc
    b MBCapsuleKoopa
}
asm void _kerjmp_MBCapsuleKoopaDestroy(void) {
    nofralloc
    b MBCapsuleKoopaDestroy
}
asm void _kerjmp_MBCapsuleDuel(void) {
    nofralloc
    b MBCapsuleDuel
}
asm void _kerjmp_MBCapsuleDuelDestroy(void) {
    nofralloc
    b MBCapsuleDuelDestroy
}
asm void _kerjmp_MBDuelReturnHookSet(void) {
    nofralloc
    b MBDuelReturnHookSet
}
asm void _kerjmp_MBCapsuleMic(void) {
    nofralloc
    b MBCapsuleMic
}
asm void _kerjmp_MBCapsuleMicDestroy(void) {
    nofralloc
    b MBCapsuleMicDestroy
}
asm void _kerjmp_MBCapsuleSnapShot(void) {
    nofralloc
    b MBCapsuleSnapShot
}
asm void _kerjmp_MBCapsuleSnapShotDestroy(void) {
    nofralloc
    b MBCapsuleSnapShotDestroy
}
asm void _kerjmp_MBCapsuleCall(void) {
    nofralloc
    b MBCapsuleCall
}
asm void _kerjmp_MBCapsuleLandCall(void) {
    nofralloc
    b MBCapsuleLandCall
}
asm void _kerjmp_MBCapsuleTrapCall(void) {
    nofralloc
    b MBCapsuleTrapCall
}
asm void _kerjmp_MBCapsuleBegin(void) {
    nofralloc
    b MBCapsuleBegin
}
asm void _kerjmp_MBCapsuleEnd(void) {
    nofralloc
    b MBCapsuleEnd
}
asm void _kerjmp_fn_801F7CF0(void) {
    nofralloc
    b fn_801F7CF0
}
asm void _kerjmp_MBCapsuleWorkFind(void) {
    nofralloc
    b MBCapsuleWorkFind
}
asm void _kerjmp_MBCapsuleWorkTypeFind(void) {
    nofralloc
    b MBCapsuleWorkTypeFind
}
asm void _kerjmp_MBCapsuleWorkMasuFind(void) {
    nofralloc
    b MBCapsuleWorkMasuFind
}
asm void _kerjmp_MBCapsuleWorkTrapFind(void) {
    nofralloc
    b MBCapsuleWorkTrapFind
}
asm void _kerjmp_MBCapsuleReadyWait(void) {
    nofralloc
    b MBCapsuleReadyWait
}
asm void _kerjmp_MBMasuDuelEvent(void) {
    nofralloc
    b MBMasuDuelEvent
}
asm void _kerjmp_MBMasuDonkeyEvent(void) {
    nofralloc
    b MBMasuDonkeyEvent
}
asm void _kerjmp_MBMasuKoopaEvent(void) {
    nofralloc
    b MBMasuKoopaEvent
}
asm void _kerjmp_MBMasuMicEvent(void) {
    nofralloc
    b MBMasuMicEvent
}
asm void _kerjmp_fn_801F7104(void) {
    nofralloc
    b fn_801F7104
}
asm void _kerjmp_MBMasuDuelReturnEvent(void) {
    nofralloc
    b MBMasuDuelReturnEvent
}
asm void _kerjmp_MBMasuDonkeyReturnEvent(void) {
    nofralloc
    b MBMasuDonkeyReturnEvent
}
asm void _kerjmp_MBMasuKoopaReturnEvent(void) {
    nofralloc
    b MBMasuKoopaReturnEvent
}
asm void _kerjmp_MBMasuMicReturnEvent(void) {
    nofralloc
    b MBMasuMicReturnEvent
}
asm void _kerjmp_MBMasuMetalEvent(void) {
    nofralloc
    b MBMasuMetalEvent
}
asm void _kerjmp_MBCapsuleMetalOnEvent(void) {
    nofralloc
    b MBCapsuleMetalOnEvent
}
asm void _kerjmp_MBCapsuleMetalTimeGet(void) {
    nofralloc
    b MBCapsuleMetalTimeGet
}
asm void _kerjmp_MBCapsuleBiriQShockEvent(void) {
    nofralloc
    b MBCapsuleBiriQShockEvent
}
asm void _kerjmp_MBCapsuleSnapShotEvent(void) {
    nofralloc
    b MBCapsuleSnapShotEvent
}
asm void _kerjmp_MBCapsuleSnapShotEnableGet(void) {
    nofralloc
    b MBCapsuleSnapShotEnableGet
}
asm void _kerjmp_MBCapsuleSnapShotHookSet(void) {
    nofralloc
    b MBCapsuleSnapShotHookSet
}
asm void _kerjmp_MBCapsuleBonusCoinGive(void) {
    nofralloc
    b MBCapsuleBonusCoinGive
}
asm void _kerjmp_MBCapsuleCoinGive(void) {
    nofralloc
    b MBCapsuleCoinGive
}
asm void _kerjmp_MBCapsuleCoinGiveEvent(void) {
    nofralloc
    b MBCapsuleCoinGiveEvent
}
asm void _kerjmp_MBCapsuleCoinGiveCheck(void) {
    nofralloc
    b MBCapsuleCoinGiveCheck
}
asm void _kerjmp_MBCapsuleEventSet(void) {
    nofralloc
    b MBCapsuleEventSet
}
asm void _kerjmp_MBCapsulePrevEventSet(void) {
    nofralloc
    b MBCapsulePrevEventSet
}
asm void _kerjmp_MBCapsuleKinokoSai(void) {
    nofralloc
    b MBCapsuleKinokoSai
}
asm void _kerjmp_fn_801F7CD8(void) {
    nofralloc
    b fn_801F7CD8
}
asm void _kerjmp_fn_801F7CDC(void) {
    nofralloc
    b fn_801F7CDC
}
asm void _kerjmp_fn_801F7CE0(void) {
    nofralloc
    b fn_801F7CE0
}
asm void _kerjmp_fn_801F7CE8(void) {
    nofralloc
    b fn_801F7CE8
}
asm void _kerjmp_fn_801F7D18(void) {
    nofralloc
    b fn_801F7D18
}
asm void _kerjmp_MBCapsuleObjectSetup(void) {
    nofralloc
    b MBCapsuleObjectSetup
}
asm void _kerjmp_fn_801F7CF8(void) {
    nofralloc
    b fn_801F7CF8
}
asm void _kerjmp_fn_801F7D00(void) {
    nofralloc
    b fn_801F7D00
}
asm void _kerjmp_fn_801F7D08(void) {
    nofralloc
    b fn_801F7D08
}
asm void _kerjmp_fn_801F7D10(void) {
    nofralloc
    b fn_801F7D10
}
asm void _kerjmp_MBCapsuleFuncSet(void) {
    nofralloc
    b MBCapsuleFuncSet
}
asm void _kerjmp_MBCapsulePlayerMotionCreate(void) {
    nofralloc
    b MBCapsulePlayerMotionCreate
}
asm void _kerjmp_MBCapsuleCommonMotionCreate(void) {
    nofralloc
    b MBCapsuleCommonMotionCreate
}
asm void _kerjmp_MBCapsuleCommonMotionKill(void) {
    nofralloc
    b MBCapsuleCommonMotionKill
}
asm void _kerjmp_MBCapsuleModelCreate(void) {
    nofralloc
    b MBCapsuleModelCreate
}
asm void _kerjmp_MBCapsuleModelPosSet(void) {
    nofralloc
    b MBCapsuleModelPosSet
}
asm void _kerjmp_MBCapsulePlayerPosSet(void) {
    nofralloc
    b MBCapsulePlayerPosSet
}
asm void _kerjmp_MBCapsuleSprCreate(void) {
    nofralloc
    b MBCapsuleSprCreate
}
asm void _kerjmp_MBCapsuleMalloc(void) {
    nofralloc
    b MBCapsuleMalloc
}
asm void _kerjmp_MBCapsuleModelClose(void) {
    nofralloc
    b MBCapsuleModelClose
}
asm void _kerjmp_MBCapsuleSprClose(void) {
    nofralloc
    b MBCapsuleSprClose
}
asm void _kerjmp_MBCapsuleMallocClose(void) {
    nofralloc
    b MBCapsuleMallocClose
}
asm void _kerjmp_MBCapsuleExplodeEffCreate(void) {
    nofralloc
    b MBCapsuleExplodeEffCreate
}
asm void _kerjmp_MBCapsuleExhaustEffCreate(void) {
    nofralloc
    b MBCapsuleExhaustEffCreate
}
asm void _kerjmp_MBCapsuleExplodeEffUpdate(void) {
    nofralloc
    b MBCapsuleExplodeEffUpdate
}
asm void _kerjmp_MBCapsuleExplodeEffKill(void) {
    nofralloc
    b MBCapsuleExplodeEffKill
}
asm void _kerjmp_MBCapsuleExplodeEffAnimGet(void) {
    nofralloc
    b MBCapsuleExplodeEffAnimGet
}
asm void _kerjmp_MBCapsuleExplodeEffAnimSet(void) {
    nofralloc
    b MBCapsuleExplodeEffAnimSet
}
asm void _kerjmp_MBCapsuleExplodeEffAdd(void) {
    nofralloc
    b MBCapsuleExplodeEffAdd
}
asm void _kerjmp_MBCapsuleExplodeEffAdd2(void) {
    nofralloc
    b MBCapsuleExplodeEffAdd2
}
asm void _kerjmp_MBCapsuleExplodeEffScaleSet(void) {
    nofralloc
    b MBCapsuleExplodeEffScaleSet
}
asm void _kerjmp_MBCapsuleKillerDustEffAdd(void) {
    nofralloc
    b MBCapsuleKillerDustEffAdd
}
asm void _kerjmp_MBCapsuleExplodeEffCircleAdd(void) {
    nofralloc
    b MBCapsuleExplodeEffCircleAdd
}
asm void _kerjmp_MBCapsuleDustCloudAdd(void) {
    nofralloc
    b MBCapsuleDustCloudAdd
}
asm void _kerjmp_MBCapsuleDustExplodeAdd(void) {
    nofralloc
    b MBCapsuleDustExplodeAdd
}
asm void _kerjmp_MBCapsuleDustHeavyAdd(void) {
    nofralloc
    b MBCapsuleDustHeavyAdd
}
asm void _kerjmp_MBCapsuleDustMultiAdd(void) {
    nofralloc
    b MBCapsuleDustMultiAdd
}
asm void _kerjmp_MBCapsuleBoostEffCreate(void) {
    nofralloc
    b MBCapsuleBoostEffCreate
}
asm void _kerjmp_MBCapsuleBoostEffUpdate(void) {
    nofralloc
    b MBCapsuleBoostEffUpdate
}
asm void _kerjmp_MBCapsuleBoostEffKill(void) {
    nofralloc
    b MBCapsuleBoostEffKill
}
asm void _kerjmp_MBCapsuleBoostEffTimeGet(void) {
    nofralloc
    b MBCapsuleBoostEffTimeGet
}
asm void _kerjmp_MBCapsuleBoostEffBlendModeSet(void) {
    nofralloc
    b MBCapsuleBoostEffBlendModeSet
}
asm void _kerjmp_MBCapsuleBoostEffAdd(void) {
    nofralloc
    b MBCapsuleBoostEffAdd
}
asm void _kerjmp_MBCapsuleSnowEffCreate(void) {
    nofralloc
    b MBCapsuleSnowEffCreate
}
asm void _kerjmp_MBCapsuleSnowEffUpdate(void) {
    nofralloc
    b MBCapsuleSnowEffUpdate
}
asm void _kerjmp_MBCapsuleSnowEffKill(void) {
    nofralloc
    b MBCapsuleSnowEffKill
}
asm void _kerjmp_MBCapsuleSnowEffDispGet(void) {
    nofralloc
    b MBCapsuleSnowEffDispGet
}
asm void _kerjmp_MBCapsuleSnowEffAdd(void) {
    nofralloc
    b MBCapsuleSnowEffAdd
}
asm void _kerjmp_MBCapsuleGlowEffCreate(void) {
    nofralloc
    b MBCapsuleGlowEffCreate
}
asm void _kerjmp_MBCapsuleGlowFireEffCreate(void) {
    nofralloc
    b MBCapsuleGlowFireEffCreate
}
asm void _kerjmp_MBCapsuleGlowEffCreate2(void) {
    nofralloc
    b MBCapsuleGlowEffCreate2
}
asm void _kerjmp_MBCapsuleGlowEffUpdate(void) {
    nofralloc
    b MBCapsuleGlowEffUpdate
}
asm void _kerjmp_MBCapsuleGlowEffKill(void) {
    nofralloc
    b MBCapsuleGlowEffKill
}
asm void _kerjmp_MBCapsuleGlowEffDispGet(void) {
    nofralloc
    b MBCapsuleGlowEffDispGet
}
asm void _kerjmp_MBCapsuleGlowEffPatSet(void) {
    nofralloc
    b MBCapsuleGlowEffPatSet
}
asm void _kerjmp_MBCapsuleGlowEffBlendModeSet(void) {
    nofralloc
    b MBCapsuleGlowEffBlendModeSet
}
asm void _kerjmp_MBCapsuleGlowEffAnimSet(void) {
    nofralloc
    b MBCapsuleGlowEffAnimSet
}
asm void _kerjmp_MBCapsuleGlowEffAnimSet2(void) {
    nofralloc
    b MBCapsuleGlowEffAnimSet2
}
asm void _kerjmp_MBCapsuleGlowEffAdd(void) {
    nofralloc
    b MBCapsuleGlowEffAdd
}
asm void _kerjmp_MBCapsuleGlowEffColorSet(void) {
    nofralloc
    b MBCapsuleGlowEffColorSet
}
asm void _kerjmp_MBCapsuleGlowEffSzeSet(void) {
    nofralloc
    b MBCapsuleGlowEffSzeSet
}
asm void _kerjmp_MBCapsuleKinokoGlowEffAdd(void) {
    nofralloc
    b MBCapsuleKinokoGlowEffAdd
}
asm void _kerjmp_MBCapsuleKinokoGlowEffAdd2(void) {
    nofralloc
    b MBCapsuleKinokoGlowEffAdd2
}
asm void _kerjmp_MBCapsuleKinokoGlowEffTimeSet(void) {
    nofralloc
    b MBCapsuleKinokoGlowEffTimeSet
}
asm void _kerjmp_MBCapsuleCoinGlowEffAdd(void) {
    nofralloc
    b MBCapsuleCoinGlowEffAdd
}
asm void _kerjmp_MBCapsuleBomheiGlowEffAdd(void) {
    nofralloc
    b MBCapsuleBomheiGlowEffAdd
}
asm void _kerjmp_MBCapsuleFireEffCreate(void) {
    nofralloc
    b MBCapsuleFireEffCreate
}
asm void _kerjmp_MBCapsuleFireEffUpdate(void) {
    nofralloc
    b MBCapsuleFireEffUpdate
}
asm void _kerjmp_MBCapsuleFireEffKill(void) {
    nofralloc
    b MBCapsuleFireEffKill
}
asm void _kerjmp_MBCapsuleFireEffDispGet(void) {
    nofralloc
    b MBCapsuleFireEffDispGet
}
asm void _kerjmp_MBCapsuleFireEffAdd(void) {
    nofralloc
    b MBCapsuleFireEffAdd
}
asm void _kerjmp_MBCapsuleFireEffAddMulti(void) {
    nofralloc
    b MBCapsuleFireEffAddMulti
}
asm void _kerjmp_MBCapsuleRingEffCreate(void) {
    nofralloc
    b MBCapsuleRingEffCreate
}
asm void _kerjmp_MBCapsuleRingHitEffCreate(void) {
    nofralloc
    b MBCapsuleRingHitEffCreate
}
asm void _kerjmp_MBCapsuleRingEffUpdate(void) {
    nofralloc
    b MBCapsuleRingEffUpdate
}
asm void _kerjmp_MBCapsuleRingEffKill(void) {
    nofralloc
    b MBCapsuleRingEffKill
}
asm void _kerjmp_MBCapsuleRingEffDispGet(void) {
    nofralloc
    b MBCapsuleRingEffDispGet
}
asm void _kerjmp_MBCapsuleRingEffAdd(void) {
    nofralloc
    b MBCapsuleRingEffAdd
}
asm void _kerjmp_MBCapsuleRingHitEffAdd(void) {
    nofralloc
    b MBCapsuleRingHitEffAdd
}
asm void _kerjmp_MBCapsuleRingEffAnimSet(void) {
    nofralloc
    b MBCapsuleRingEffAnimSet
}
asm void _kerjmp_MBCapsuleElectricEffCreate(void) {
    nofralloc
    b MBCapsuleElectricEffCreate
}
asm void _kerjmp_MBCapsuleElectricEffUpdate(void) {
    nofralloc
    b MBCapsuleElectricEffUpdate
}
asm void _kerjmp_MBCapsuleElectricEffKill(void) {
    nofralloc
    b MBCapsuleElectricEffKill
}
asm void _kerjmp_MBCapsuleElectricEffDispGet(void) {
    nofralloc
    b MBCapsuleElectricEffDispGet
}
asm void _kerjmp_MBCapsuleElectricEffAdd(void) {
    nofralloc
    b MBCapsuleElectricEffAdd
}
asm void _kerjmp_MBCapsuleElectricEffModelSet(void) {
    nofralloc
    b MBCapsuleElectricEffModelSet
}
asm void _kerjmp_MBCapsuleStarEffCreate(void) {
    nofralloc
    b MBCapsuleStarEffCreate
}
asm void _kerjmp_MBCapsuleStarEffUpdate(void) {
    nofralloc
    b MBCapsuleStarEffUpdate
}
asm void _kerjmp_MBCapsuleStarEffKill(void) {
    nofralloc
    b MBCapsuleStarEffKill
}
asm void _kerjmp_MBCapsuleStarEffDraw(void) {
    nofralloc
    b MBCapsuleStarEffDraw
}
asm void _kerjmp_MBCapsuleStarEffAdd(void) {
    nofralloc
    b MBCapsuleStarEffAdd
}
asm void _kerjmp_MBCapsuleStarEffAlphaSet(void) {
    nofralloc
    b MBCapsuleStarEffAlphaSet
}
asm void _kerjmp_MBCapsuleStarEffTransformSet(void) {
    nofralloc
    b MBCapsuleStarEffTransformSet
}
asm void _kerjmp_MBCapsuleShootEffCreate(void) {
    nofralloc
    b MBCapsuleShootEffCreate
}
asm void _kerjmp_MBCapsuleShootEffCreate2(void) {
    nofralloc
    b MBCapsuleShootEffCreate2
}
asm void _kerjmp_MBCapsuleShootEffUpdate(void) {
    nofralloc
    b MBCapsuleShootEffUpdate
}
asm void _kerjmp_MBCapsuleShootEffKill(void) {
    nofralloc
    b MBCapsuleShootEffKill
}
asm void _kerjmp_MBCapsuleShootEffAdd(void) {
    nofralloc
    b MBCapsuleShootEffAdd
}
asm void _kerjmp_MBCapsuleShootEffTransformSet(void) {
    nofralloc
    b MBCapsuleShootEffTransformSet
}
asm void _kerjmp_MBCapsuleCoinEffCreate(void) {
    nofralloc
    b MBCapsuleCoinEffCreate
}
asm void _kerjmp_MBCapsuleCoinEffUpdate(void) {
    nofralloc
    b MBCapsuleCoinEffUpdate
}
asm void _kerjmp_MBCapsuleCoinEffKill(void) {
    nofralloc
    b MBCapsuleCoinEffKill
}
asm void _kerjmp_MBCapsuleCoinEffNumGet(void) {
    nofralloc
    b MBCapsuleCoinEffNumGet
}
asm void _kerjmp_MBCapsuleCoinEffAdd(void) {
    nofralloc
    b MBCapsuleCoinEffAdd
}
asm void _kerjmp_MBCapsuleCoinEffMaxYSet(void) {
    nofralloc
    b MBCapsuleCoinEffMaxYSet
}
asm void _kerjmp_MBCapsuleCoinShardEffAdd(void) {
    nofralloc
    b MBCapsuleCoinShardEffAdd
}
asm void _kerjmp_MBCapsuleCoinGlowSet(void) {
    nofralloc
    b MBCapsuleCoinGlowSet
}
asm void _kerjmp_MBCapsuleCoinAddExec(void) {
    nofralloc
    b MBCapsuleCoinAddExec
}
asm void _kerjmp_MBCapsuleLoseEffCreate(void) {
    nofralloc
    b MBCapsuleLoseEffCreate
}
asm void _kerjmp_MBCapsuleLoseEffUpdate(void) {
    nofralloc
    b MBCapsuleLoseEffUpdate
}
asm void _kerjmp_MBCapsuleLoseEffKill(void) {
    nofralloc
    b MBCapsuleLoseEffKill
}
asm void _kerjmp_MBCapsuleLoseEffNumGet(void) {
    nofralloc
    b MBCapsuleLoseEffNumGet
}
asm void _kerjmp_MBCapsuleLoseEffObjAdd(void) {
    nofralloc
    b MBCapsuleLoseEffObjAdd
}
asm void _kerjmp_MBCapsuleLoseEffAdd(void) {
    nofralloc
    b MBCapsuleLoseEffAdd
}
asm void _kerjmp_MBCapsuleCoinManCreate(void) {
    nofralloc
    b MBCapsuleCoinManCreate
}
asm void _kerjmp_MBCapsuleCoinManUpdate(void) {
    nofralloc
    b MBCapsuleCoinManUpdate
}
asm void _kerjmp_MBCapsuleCoinManKill(void) {
    nofralloc
    b MBCapsuleCoinManKill
}
asm void _kerjmp_MBCapsuleCoinManNumGet(void) {
    nofralloc
    b MBCapsuleCoinManNumGet
}
asm void _kerjmp_MBCapsuleCoinManObjAdd(void) {
    nofralloc
    b MBCapsuleCoinManObjAdd
}
asm void _kerjmp_MBCapsuleCoinManAdd2(void) {
    nofralloc
    b MBCapsuleCoinManAdd2
}
asm void _kerjmp_MBCapsuleCoinManAdd(void) {
    nofralloc
    b MBCapsuleCoinManAdd
}
asm void _kerjmp_MBCapsuleStarManCreate(void) {
    nofralloc
    b MBCapsuleStarManCreate
}
asm void _kerjmp_MBCapsuleStarManUpdate(void) {
    nofralloc
    b MBCapsuleStarManUpdate
}
asm void _kerjmp_MBCapsuleStarManKill(void) {
    nofralloc
    b MBCapsuleStarManKill
}
asm void _kerjmp_MBCapsuleStarManNumGet(void) {
    nofralloc
    b MBCapsuleStarManNumGet
}
asm void _kerjmp_MBCapsuleStarManObjAdd(void) {
    nofralloc
    b MBCapsuleStarManObjAdd
}
asm void _kerjmp_MBCapsuleStarManAdd2(void) {
    nofralloc
    b MBCapsuleStarManAdd2
}
asm void _kerjmp_MBCapsuleStarManAdd(void) {
    nofralloc
    b MBCapsuleStarManAdd
}
asm void _kerjmp_MBCapsuleVacuumEffCreate(void) {
    nofralloc
    b MBCapsuleVacuumEffCreate
}
asm void _kerjmp_MBCapsuleVacuumEffUpdate(void) {
    nofralloc
    b MBCapsuleVacuumEffUpdate
}
asm void _kerjmp_MBCapsuleVacuumEffKill(void) {
    nofralloc
    b MBCapsuleVacuumEffKill
}
asm void _kerjmp_MBCapsuleVacuumEffAdd(void) {
    nofralloc
    b MBCapsuleVacuumEffAdd
}
asm void _kerjmp_MBCapsuleVacuumEffTPLvlSet(void) {
    nofralloc
    b MBCapsuleVacuumEffTPLvlSet
}
asm void _kerjmp_MBCapsuleVacuumCoinCreate(void) {
    nofralloc
    b MBCapsuleVacuumCoinCreate
}
asm void _kerjmp_MBCapsuleVacuumCoinReset(void) {
    nofralloc
    b MBCapsuleVacuumCoinReset
}
asm void _kerjmp_MBCapsuleVacuumCoinUpdate(void) {
    nofralloc
    b MBCapsuleVacuumCoinUpdate
}
asm void _kerjmp_MBCapsuleVacuumCoinNumGet(void) {
    nofralloc
    b MBCapsuleVacuumCoinNumGet
}
asm void _kerjmp_MBCapsuleVacuumCoinKill(void) {
    nofralloc
    b MBCapsuleVacuumCoinKill
}
asm void _kerjmp_MBCapsuleVacuumCoinPosSet(void) {
    nofralloc
    b MBCapsuleVacuumCoinPosSet
}
asm void _kerjmp_MBPlayerMoveObjInit(void) {
    nofralloc
    b MBPlayerMoveObjInit
}
asm void _kerjmp_MBPlayerMoveHitCreate(void) {
    nofralloc
    b MBPlayerMoveHitCreate
}
asm void _kerjmp_MBPlayerMoveEjectCreate(void) {
    nofralloc
    b MBPlayerMoveEjectCreate
}
asm void _kerjmp_MBPlayerMoveIdleCreate(void) {
    nofralloc
    b MBPlayerMoveIdleCreate
}
asm void _kerjmp_MBPlayerMoveMinYSet(void) {
    nofralloc
    b MBPlayerMoveMinYSet
}
asm void _kerjmp_MBPlayerMoveVelSet(void) {
    nofralloc
    b MBPlayerMoveVelSet
}
asm void _kerjmp_MBPlayerMoveObjExec(void) {
    nofralloc
    b MBPlayerMoveObjExec
}
asm void _kerjmp_MBPlayerMoveObjCheck(void) {
    nofralloc
    b MBPlayerMoveObjCheck
}
asm void _kerjmp_MBPlayerMoveObjClose(void) {
    nofralloc
    b MBPlayerMoveObjClose
}
asm void _kerjmp_MBPlayerMoveObjKill(void) {
    nofralloc
    b MBPlayerMoveObjKill
}
asm void _kerjmp_MBCapsulePlayerSquishSet(void) {
    nofralloc
    b MBCapsulePlayerSquishSet
}
asm void _kerjmp_MBCapsulePlayerSquishVibrateSet(void) {
    nofralloc
    b MBCapsulePlayerSquishVibrateSet
}
asm void _kerjmp_MBCapsulePlayerStunSet(void) {
    nofralloc
    b MBCapsulePlayerStunSet
}
asm void _kerjmp_MBCapsulePlayerShockSet(void) {
    nofralloc
    b MBCapsulePlayerShockSet
}
asm void _kerjmp_MBCapsuleCullPlayerCheck(void) {
    nofralloc
    b MBCapsuleCullPlayerCheck
}
asm void _kerjmp_MBCapsuleCullCheck(void) {
    nofralloc
    b MBCapsuleCullCheck
}
asm void _kerjmp_MBCapsulePointCullCheck(void) {
    nofralloc
    b MBCapsulePointCullCheck
}
asm void _kerjmp_MBCapsulePlayerMasuNumGet(void) {
    nofralloc
    b MBCapsulePlayerMasuNumGet
}
asm void _kerjmp_MBCapsulePlayerNoSearch(void) {
    nofralloc
    b MBCapsulePlayerNoSearch
}
asm void _kerjmp_MBCapsulePlayerOrderGet(void) {
    nofralloc
    b MBCapsulePlayerOrderGet
}
asm void _kerjmp_MBCapsuleMasuNextGet(void) {
    nofralloc
    b MBCapsuleMasuNextGet
}
asm void _kerjmp_MBCapsuleMasuFireNextGet(void) {
    nofralloc
    b MBCapsuleMasuFireNextGet
}
asm void _kerjmp_MBCapsuleMasuPrevFlagGet(void) {
    nofralloc
    b MBCapsuleMasuPrevFlagGet
}
asm void _kerjmp_MBCapsuleMasuPrevGet(void) {
    nofralloc
    b MBCapsuleMasuPrevGet
}
asm void _kerjmp_MBCapsuleComBestGet(void) {
    nofralloc
    b MBCapsuleComBestGet
}
asm void _kerjmp_MBCapsuleComMasuBestGet(void) {
    nofralloc
    b MBCapsuleComMasuBestGet
}
asm void _kerjmp_MBCapsulePlayerBestGet(void) {
    nofralloc
    b MBCapsulePlayerBestGet
}
asm void _kerjmp_MBCapsulePlayerRankGet(void) {
    nofralloc
    b MBCapsulePlayerRankGet
}
asm void _kerjmp_MBCapsuleEffColorSet(void) {
    nofralloc
    b MBCapsuleEffColorSet
}
asm void _kerjmp_MBCapsulePlayerMotShiftCheck(void) {
    nofralloc
    b MBCapsulePlayerMotShiftCheck
}
asm void _kerjmp_MBCapsulePlayerMotShiftSet(void) {
    nofralloc
    b MBCapsulePlayerMotShiftSet
}
asm void _kerjmp_MBCapsulePlayerMotShiftWait(void) {
    nofralloc
    b MBCapsulePlayerMotShiftWait
}
asm void _kerjmp_MBCapsuleModelMotionSet(void) {
    nofralloc
    b MBCapsuleModelMotionSet
}
asm void _kerjmp_MBCapsuleModelMotionUpdate(void) {
    nofralloc
    b MBCapsuleModelMotionUpdate
}
asm void _kerjmp_MBCapsulePlayerMotionSet(void) {
    nofralloc
    b MBCapsulePlayerMotionSet
}
asm void _kerjmp_MBCapsulePlayerMotionSet2(void) {
    nofralloc
    b MBCapsulePlayerMotionSet2
}
asm void _kerjmp_MBCapsulePlayerMotionUpdate(void) {
    nofralloc
    b MBCapsulePlayerMotionUpdate
}
asm void _kerjmp_MBCapsulePlayerIdleWait(void) {
    nofralloc
    b MBCapsulePlayerIdleWait
}
asm void _kerjmp_MBCapsulePlayerRotate(void) {
    nofralloc
    b MBCapsulePlayerRotate
}
asm void _kerjmp_MBCapsulePlayerIdleSet(void) {
    nofralloc
    b MBCapsulePlayerIdleSet
}
asm void _kerjmp_MBCapsulePlayerWinPlay(void) {
    nofralloc
    b MBCapsulePlayerWinPlay
}
asm void _kerjmp_MBCapsulePlayerLosePlay(void) {
    nofralloc
    b MBCapsulePlayerLosePlay
}
asm void _kerjmp_MBCapsulePlayerWinPlay2(void) {
    nofralloc
    b MBCapsulePlayerWinPlay2
}
asm void _kerjmp_MBCapsulePlayerLosePlay2(void) {
    nofralloc
    b MBCapsulePlayerLosePlay2
}
asm void _kerjmp_MBCapsuleCoinDispExec(void) {
    nofralloc
    b MBCapsuleCoinDispExec
}
asm void _kerjmp_MBCapsuleMasuMoveCheck(void) {
    nofralloc
    b MBCapsuleMasuMoveCheck
}
asm void _kerjmp_MBCapsuleVibrate(void) {
    nofralloc
    b MBCapsuleVibrate
}
asm void _kerjmp_MBCapsuleStatusDispSet(void) {
    nofralloc
    b MBCapsuleStatusDispSet
}
asm void _kerjmp_MBCapsuleDuelStatusOffSet(void) {
    nofralloc
    b MBCapsuleDuelStatusOffSet
}
asm void _kerjmp_MBCapsuleDuelStatusOnSet(void) {
    nofralloc
    b MBCapsuleDuelStatusOnSet
}
asm void _kerjmp_MBCapsuleDuelStatusDispSet(void) {
    nofralloc
    b MBCapsuleDuelStatusDispSet
}
asm void _kerjmp_MBCapsuleStatusDispSetAll(void) {
    nofralloc
    b MBCapsuleStatusDispSetAll
}
asm void _kerjmp_MBCapsuleStatusDispCheck(void) {
    nofralloc
    b MBCapsuleStatusDispCheck
}
asm void _kerjmp_MBCapsulePlayerCoinSubGet(void) {
    nofralloc
    b MBCapsulePlayerCoinSubGet
}
asm void _kerjmp_MBCapsuleAngleWrap(void) {
    nofralloc
    b MBCapsuleAngleWrap
}
asm void _kerjmp_MBCapsuleAngleLerp(void) {
    nofralloc
    b MBCapsuleAngleLerp
}
asm void _kerjmp_MBCapsuleAngleSumLerp(void) {
    nofralloc
    b MBCapsuleAngleSumLerp
}
asm void _kerjmp_MBCapsuleVecChase(void) {
    nofralloc
    b MBCapsuleVecChase
}
asm void _kerjmp_MBCapsuleMtxChase(void) {
    nofralloc
    b MBCapsuleMtxChase
}
asm void _kerjmp_MBCapsuleVecRotGet(void) {
    nofralloc
    b MBCapsuleVecRotGet
}
asm void _kerjmp_MBCapsuleColorLerp(void) {
    nofralloc
    b MBCapsuleColorLerp
}
asm void _kerjmp_MBCapsuleHermiteConstGet(void) {
    nofralloc
    b MBCapsuleHermiteConstGet
}
asm void _kerjmp_MBCapsuleHermiteConstGet2(void) {
    nofralloc
    b MBCapsuleHermiteConstGet2
}
asm void _kerjmp_MBCapsuleHermiteGetV(void) {
    nofralloc
    b MBCapsuleHermiteGetV
}
asm void _kerjmp_MBCapsuleBezierGet(void) {
    nofralloc
    b MBCapsuleBezierGet
}
asm void _kerjmp_MBCapsuleBezierGetV(void) {
    nofralloc
    b MBCapsuleBezierGetV
}
asm void _kerjmp_MBCapsuleBezierSlopeGet(void) {
    nofralloc
    b MBCapsuleBezierSlopeGet
}
asm void _kerjmp_MBCapsuleBezierNormGetV(void) {
    nofralloc
    b MBCapsuleBezierNormGetV
}
asm void _kerjmp_MBShopEventEnableSet(void) {
    nofralloc
    b MBShopEventEnableSet
}
asm void _kerjmp_MBShopInit(void) {
    nofralloc
    b MBShopInit
}
asm void _kerjmp_MBShopCreate(void) {
    nofralloc
    b MBShopCreate
}
asm void _kerjmp_MBShopModelHookInit(void) {
    nofralloc
    b MBShopModelHookInit
}
asm void _kerjmp_MBShopMasuHookInit(void) {
    nofralloc
    b MBShopMasuHookInit
}
asm void _kerjmp_MBShopMasuEvent(void) {
    nofralloc
    b MBShopMasuEvent
}
asm void _kerjmp_MBShopModelHookSet(void) {
    nofralloc
    b MBShopModelHookSet
}
asm void _kerjmp_MBShopMasuHookSet(void) {
    nofralloc
    b MBShopMasuHookSet
}
asm void _kerjmp_MBShopBackObjCreate(void) {
    nofralloc
    b MBShopBackObjCreate
}
asm void _kerjmp_MBShopBackMotObjCreate(void) {
    nofralloc
    b MBShopBackMotObjCreate
}
asm void _kerjmp_MBShopModelGet(void) {
    nofralloc
    b MBShopModelGet
}
asm void _kerjmp_MBShopMasuModelGet(void) {
    nofralloc
    b MBShopMasuModelGet
}
asm void _kerjmp_MBShopKoopaTimeEvent(void) {
    nofralloc
    b MBShopKoopaTimeEvent
}
asm void _kerjmp_MBShopKoopaCheck(void) {
    nofralloc
    b MBShopKoopaCheck
}
asm void _kerjmp_MBShopVoicePlay(void) {
    nofralloc
    b MBShopVoicePlay
}
asm void _kerjmp_MBShopVoicePlayPos(void) {
    nofralloc
    b MBShopVoicePlayPos
}
asm void _kerjmp_MBCapsuleUse(void) {
    nofralloc
    b MBCapsuleUse
}
asm void _kerjmp_fn_801E128C(void) {
    nofralloc
    b fn_801E128C
}
asm void _kerjmp_fn_801E1290(void) {
    nofralloc
    b fn_801E1290
}
asm void _kerjmp_MBCapsuleUseEffCreate(void) {
    nofralloc
    b MBCapsuleUseEffCreate
}
asm void _kerjmp_MBCapsuleUseEffModeGet(void) {
    nofralloc
    b MBCapsuleUseEffModeGet
}
asm void _kerjmp_MBCapsuleUseEffPosGet(void) {
    nofralloc
    b MBCapsuleUseEffPosGet
}
asm void _kerjmp_MBCapsuleUseEffCreate2(void) {
    nofralloc
    b MBCapsuleUseEffCreate2
}
asm void _kerjmp_MBCapsuleThrow(void) {
    nofralloc
    b MBCapsuleThrow
}
asm void _kerjmp_MBCapsuleThrowCheck(void) {
    nofralloc
    b MBCapsuleThrowCheck
}
asm void _kerjmp_MBCapsuleColCreate(void) {
    nofralloc
    b MBCapsuleColCreate
}
asm void _kerjmp_MBCapsuleColCheck(void) {
    nofralloc
    b MBCapsuleColCheck
}
asm void _kerjmp_MBCapsuleThrowEffCreate(void) {
    nofralloc
    b MBCapsuleThrowEffCreate
}
asm void _kerjmp_MBCapsuleThrowEffCheck(void) {
    nofralloc
    b MBCapsuleThrowEffCheck
}
asm void _kerjmp_MBCapsuleLaunchCreate(void) {
    nofralloc
    b MBCapsuleLaunchCreate
}
asm void _kerjmp_MBCapsuleLandCreate(void) {
    nofralloc
    b MBCapsuleLandCreate
}
asm void _kerjmp_MBCapsuleLandCreate2(void) {
    nofralloc
    b MBCapsuleLandCreate2
}
asm void _kerjmp_MBCapsuleLaunchMasuCreate(void) {
    nofralloc
    b MBCapsuleLaunchMasuCreate
}
asm void _kerjmp_MBCapsuleLaunchEventSet(void) {
    nofralloc
    b MBCapsuleLaunchEventSet
}
asm void _kerjmp_MBCapsuleLaunchFadeSet(void) {
    nofralloc
    b MBCapsuleLaunchFadeSet
}
asm void _kerjmp_MBCapsuleThrowHookSet(void) {
    nofralloc
    b MBCapsuleThrowHookSet
}
asm void _kerjmp_MBCapsulePosSet(void) {
    nofralloc
    b MBCapsulePosSet
}
asm void _kerjmp_MBCapsulePosSetInit(void) {
    nofralloc
    b MBCapsulePosSetInit
}
asm void _kerjmp_MBCapsuleListInit(void) {
    nofralloc
    b MBCapsuleListInit
}
asm void _kerjmp_MBCapsuleListRead(void) {
    nofralloc
    b MBCapsuleListRead
}
asm void _kerjmp_MBCapsuleListCopy(void) {
    nofralloc
    b MBCapsuleListCopy
}
asm void _kerjmp_MBCapsuleListDebug(void) {
    nofralloc
    b MBCapsuleListDebug
}
asm void _kerjmp_MBCapsuleNumInc(void) {
    nofralloc
    b MBCapsuleNumInc
}
asm void _kerjmp_MBCapsuleNumDebug(void) {
    nofralloc
    b MBCapsuleNumDebug
}
asm void _kerjmp_MBCapsuleValueMasuIdGet(void) {
    nofralloc
    b MBCapsuleValueMasuIdGet
}
asm void _kerjmp_MBCapsuleMasuIdGet(void) {
    nofralloc
    b MBCapsuleMasuIdGet
}
asm void _kerjmp_MBCapsuleValuePlayerIdGet(void) {
    nofralloc
    b MBCapsuleValuePlayerIdGet
}
asm void _kerjmp_MBCapsuleMasuPlayerGet2(void) {
    nofralloc
    b MBCapsuleMasuPlayerGet2
}
asm void _kerjmp_MBCapsuleMasuPlayerSet(void) {
    nofralloc
    b MBCapsuleMasuPlayerSet
}
asm void _kerjmp_MBCapsuleMasuParamSet(void) {
    nofralloc
    b MBCapsuleMasuParamSet
}
asm void _kerjmp_MBCapsuleMasuPlayerGet(void) {
    nofralloc
    b MBCapsuleMasuPlayerGet
}
asm void _kerjmp_MBCapsuleMasuPlayerNoGet(void) {
    nofralloc
    b MBCapsuleMasuPlayerNoGet
}
asm void _kerjmp_MBCapsuleUseModeGet(void) {
    nofralloc
    b MBCapsuleUseModeGet
}
asm void _kerjmp_MBCapsuleImageTypeGet(void) {
    nofralloc
    b MBCapsuleImageTypeGet
}
asm void _kerjmp_MBCapsuleTrapCheck(void) {
    nofralloc
    b MBCapsuleTrapCheck
}
asm void _kerjmp_MBCapsuleShopPriceGet(void) {
    nofralloc
    b MBCapsuleShopPriceGet
}
asm void _kerjmp_MBCapsuleSellPriceGet(void) {
    nofralloc
    b MBCapsuleSellPriceGet
}
asm void _kerjmp_MBCapsuleShopPriceMinGet(void) {
    nofralloc
    b MBCapsuleShopPriceMinGet
}
asm void _kerjmp_MBCapsuleMasuNewCheck(void) {
    nofralloc
    b MBCapsuleMasuNewCheck
}
asm void _kerjmp_MBCapsuleSelectComGetHookSet(void) {
    nofralloc
    b MBCapsuleSelectComGetHookSet
}
asm void _kerjmp_MBCapsuleSelectComResultGet(void) {
    nofralloc
    b MBCapsuleSelectComResultGet
}
asm void _kerjmp_MBCapsuleSelectComGet(void) {
    nofralloc
    b MBCapsuleSelectComGet
}
asm void _kerjmp_MBCapsuleRemoveComGet(void) {
    nofralloc
    b MBCapsuleRemoveComGet
}
asm void _kerjmp_MBCapsuleShopComGet(void) {
    nofralloc
    b MBCapsuleShopComGet
}
asm void _kerjmp_MBCapsuleThrowAdd(void) {
    nofralloc
    b MBCapsuleThrowAdd
}
asm void _kerjmp_MBCapsuleTrapAdd(void) {
    nofralloc
    b MBCapsuleTrapAdd
}
asm void _kerjmp_MBCapsuleMasuSet(void) {
    nofralloc
    b MBCapsuleMasuSet
}
asm void _kerjmp_MBCapsuleMdlDataNumGet(void) {
    nofralloc
    b MBCapsuleMdlDataNumGet
}
asm void _kerjmp_MBCapsuleDescMesGet(void) {
    nofralloc
    b MBCapsuleDescMesGet
}
asm void _kerjmp_MBCapsuleUseMesGet(void) {
    nofralloc
    b MBCapsuleUseMesGet
}
asm void _kerjmp_MBCapsuleNameGet(void) {
    nofralloc
    b MBCapsuleNameGet
}
asm void _kerjmp_MBCapsuleMasuImageGet(void) {
    nofralloc
    b MBCapsuleMasuImageGet
}
asm void _kerjmp_MBCapsuleColorGet(void) {
    nofralloc
    b MBCapsuleColorGet
}
asm void _kerjmp_MBCapsuleUseCostGet(void) {
    nofralloc
    b MBCapsuleUseCostGet
}
asm void _kerjmp_MBCapsuleUseOffCheck(void) {
    nofralloc
    b MBCapsuleUseOffCheck
}
asm void _kerjmp_MBCapsuleValidCheck(void) {
    nofralloc
    b MBCapsuleValidCheck
}
asm void _kerjmp_MBCapsuleValidMasuNumGet(void) {
    nofralloc
    b MBCapsuleValidMasuNumGet
}
asm void _kerjmp_MBCapsuleValidBackMasuNumGet(void) {
    nofralloc
    b MBCapsuleValidBackMasuNumGet
}
asm void _kerjmp_MBCapsuleValidFrontMasuNumGet(void) {
    nofralloc
    b MBCapsuleValidFrontMasuNumGet
}
asm void _kerjmp_MBCapsuleValidListGet(void) {
    nofralloc
    b MBCapsuleValidListGet
}
asm void _kerjmp_MBCapsuleNextGet(void) {
    nofralloc
    b MBCapsuleNextGet
}
asm void _kerjmp_MBCapsuleShopListGet(void) {
    nofralloc
    b MBCapsuleShopListGet
}
asm void _kerjmp_MBCapsuleShuffleListGet(void) {
    nofralloc
    b MBCapsuleShuffleListGet
}
asm void _kerjmp_MBCapsuleBonusCoinGet(void) {
    nofralloc
    b MBCapsuleBonusCoinGet
}
asm void _kerjmp_MBCapsuleDescWinCreate(void) {
    nofralloc
    b MBCapsuleDescWinCreate
}
asm void _kerjmp_MBCapsuleSpecialCheck(void) {
    nofralloc
    b MBCapsuleSpecialCheck
}
asm void _kerjmp_MBCapsuleCharSpecialGet(void) {
    nofralloc
    b MBCapsuleCharSpecialGet
}
asm void _kerjmp_MBCapsuleSpecialReplace(void) {
    nofralloc
    b MBCapsuleSpecialReplace
}
asm void _kerjmp_MBCapsulePlace(void) {
    nofralloc
    b MBCapsulePlace
}
asm void _kerjmp_MBCapsulePlayerPlace(void) {
    nofralloc
    b MBCapsulePlayerPlace
}
asm void _kerjmp_MBCapsuleComCheck(void) {
    nofralloc
    b MBCapsuleComCheck
}
asm void _kerjmp_MBCapsuleInit(void) {
    nofralloc
    b MBCapsuleInit
}
asm void _kerjmp_MBCapsuleMdlCreate(void) {
    nofralloc
    b MBCapsuleMdlCreate
}
asm void _kerjmp_MBCapsuleBorderCreate(void) {
    nofralloc
    b MBCapsuleBorderCreate
}
asm void _kerjmp_MBCapsuleMdlKill(void) {
    nofralloc
    b MBCapsuleMdlKill
}
asm void _kerjmp_MBCapsuleBorderKill(void) {
    nofralloc
    b MBCapsuleBorderKill
}
asm void _kerjmp_MBCapsuleObjCreate(void) {
    nofralloc
    b MBCapsuleObjCreate
}
asm void _kerjmp_MBCapsuleObjKill(void) {
    nofralloc
    b MBCapsuleObjKill
}
asm void _kerjmp_MBCapsuleObjPosSet(void) {
    nofralloc
    b MBCapsuleObjPosSet
}
asm void _kerjmp_MBCapsuleObjRotSet(void) {
    nofralloc
    b MBCapsuleObjRotSet
}
asm void _kerjmp_MBCapsuleObjScaleSet(void) {
    nofralloc
    b MBCapsuleObjScaleSet
}
asm void _kerjmp_MBCapsuleObjPosSetV(void) {
    nofralloc
    b MBCapsuleObjPosSetV
}
asm void _kerjmp_MBCapsuleObjRotSetV(void) {
    nofralloc
    b MBCapsuleObjRotSetV
}
asm void _kerjmp_MBCapsuleObjScaleSetV(void) {
    nofralloc
    b MBCapsuleObjScaleSetV
}
asm void _kerjmp_MBCapsuleObjPosGet(void) {
    nofralloc
    b MBCapsuleObjPosGet
}
asm void _kerjmp_MBCapsuleObjRotGet(void) {
    nofralloc
    b MBCapsuleObjRotGet
}
asm void _kerjmp_MBCapsuleObjScaleGet(void) {
    nofralloc
    b MBCapsuleObjScaleGet
}
asm void _kerjmp_MBCapsuleObjLayerSet(void) {
    nofralloc
    b MBCapsuleObjLayerSet
}
asm void _kerjmp_MBCapsuleObjLayerGet(void) {
    nofralloc
    b MBCapsuleObjLayerGet
}
asm void _kerjmp_MBCapsuleObjAttrSet(void) {
    nofralloc
    b MBCapsuleObjAttrSet
}
asm void _kerjmp_MBCapsuleObjAttrReset(void) {
    nofralloc
    b MBCapsuleObjAttrReset
}
asm void _kerjmp_MBCapsuleObjDispSet(void) {
    nofralloc
    b MBCapsuleObjDispSet
}
asm void _kerjmp_MBCapsuleObjAlphaSet(void) {
    nofralloc
    b MBCapsuleObjAlphaSet
}
asm void _kerjmp_MBCapsuleObjMtxSet(void) {
    nofralloc
    b MBCapsuleObjMtxSet
}
asm void _kerjmp_MBCapsuleObjMtxGet(void) {
    nofralloc
    b MBCapsuleObjMtxGet
}
asm void _kerjmp_MBCapsuleRoulette(void) {
    nofralloc
    b MBCapsuleRoulette
}
asm void _kerjmp_MBCapsuleCameraSet(void) {
    nofralloc
    b MBCapsuleCameraSet
}
asm void _kerjmp_MBCapsuleCameraCalc(void) {
    nofralloc
    b MBCapsuleCameraCalc
}
asm void _kerjmp_MBCoinInit(void) {
    nofralloc
    b MBCoinInit
}
asm void _kerjmp_MBCoinClose(void) {
    nofralloc
    b MBCoinClose
}
asm void _kerjmp_MBCoinCollectEffCreate(void) {
    nofralloc
    b MBCoinCollectEffCreate
}
asm void _kerjmp_MBCoin3EffCreate(void) {
    nofralloc
    b MBCoin3EffCreate
}
asm void _kerjmp_MBCoinEffCreate(void) {
    nofralloc
    b MBCoinEffCreate
}
asm void _kerjmp_MBCoinDispPlayerCreate(void) {
    nofralloc
    b MBCoinDispPlayerCreate
}
asm void _kerjmp_MBCoinDispCreate(void) {
    nofralloc
    b MBCoinDispCreate
}
asm void _kerjmp_MBCoinDispKill(void) {
    nofralloc
    b MBCoinDispKill
}
asm void _kerjmp_MBCoinDispKillCheck(void) {
    nofralloc
    b MBCoinDispKillCheck
}
asm void _kerjmp_MBCoinDispKillAllCheck(void) {
    nofralloc
    b MBCoinDispKillAllCheck
}
asm void _kerjmp_MBCoinAddProcExec(void) {
    nofralloc
    b MBCoinAddProcExec
}
asm void _kerjmp_MBCoinAddAllProcExec(void) {
    nofralloc
    b MBCoinAddAllProcExec
}
asm void _kerjmp_MBCoinAddExec(void) {
    nofralloc
    b MBCoinAddExec
}
asm void _kerjmp_MBCoinAddAllExec(void) {
    nofralloc
    b MBCoinAddAllExec
}
asm void _kerjmp_MBCoinObjCreate(void) {
    nofralloc
    b MBCoinObjCreate
}
asm void _kerjmp_MBCoinObjCreate2(void) {
    nofralloc
    b MBCoinObjCreate2
}
asm void _kerjmp_MBCoinMdlCreate(void) {
    nofralloc
    b MBCoinMdlCreate
}
asm void _kerjmp_MBCoinMdlCreate2(void) {
    nofralloc
    b MBCoinMdlCreate2
}
asm void _kerjmp_MBStarMdlCreate(void) {
    nofralloc
    b MBStarMdlCreate
}
asm void _kerjmp_MBStarMdlCreate2(void) {
    nofralloc
    b MBStarMdlCreate2
}
asm void _kerjmp_MBCoinMdlNumDec(void) {
    nofralloc
    b MBCoinMdlNumDec
}
asm void _kerjmp_MBCoinMdlKill(void) {
    nofralloc
    b MBCoinMdlKill
}
asm void _kerjmp_MBCoinMdlGet(void) {
    nofralloc
    b MBCoinMdlGet
}
asm void _kerjmp_MBCoinMdlPosSet(void) {
    nofralloc
    b MBCoinMdlPosSet
}
asm void _kerjmp_MBCoinMdlPosSetV(void) {
    nofralloc
    b MBCoinMdlPosSetV
}
asm void _kerjmp_MBCoinMdlRotSet(void) {
    nofralloc
    b MBCoinMdlRotSet
}
asm void _kerjmp_MBCoinMdlRotSetV(void) {
    nofralloc
    b MBCoinMdlRotSetV
}
asm void _kerjmp_MBCoinMdlScaleSet(void) {
    nofralloc
    b MBCoinMdlScaleSet
}
asm void _kerjmp_MBCoinMdlScaleSetV(void) {
    nofralloc
    b MBCoinMdlScaleSetV
}
asm void _kerjmp_MBCoinMdlAlphaSet(void) {
    nofralloc
    b MBCoinMdlAlphaSet
}
asm void _kerjmp_MBCoinMdlDispSet(void) {
    nofralloc
    b MBCoinMdlDispSet
}
asm void _kerjmp_MBCoinMdlLayerSet(void) {
    nofralloc
    b MBCoinMdlLayerSet
}
asm void _kerjmp_MBCoinMdlMotSet(void) {
    nofralloc
    b MBCoinMdlMotSet
}
asm void _kerjmp_MBCoinMdlPosGet(void) {
    nofralloc
    b MBCoinMdlPosGet
}
asm void _kerjmp_MBCoinMdlRotGet(void) {
    nofralloc
    b MBCoinMdlRotGet
}
asm void _kerjmp_MBCoinMdlScaleGet(void) {
    nofralloc
    b MBCoinMdlScaleGet
}
asm void _kerjmp_MBCoinMdlAlphaGet(void) {
    nofralloc
    b MBCoinMdlAlphaGet
}
asm void _kerjmp_MBCoinMdlDispGet(void) {
    nofralloc
    b MBCoinMdlDispGet
}
asm void _kerjmp_MBComChoiceLeftSet(void) {
    nofralloc
    b MBComChoiceLeftSet
}
asm void _kerjmp_MBComChoiceUpSet(void) {
    nofralloc
    b MBComChoiceUpSet
}
asm void _kerjmp_MBComChoiceRightSet(void) {
    nofralloc
    b MBComChoiceRightSet
}
asm void _kerjmp_MBComChoiceDownSet(void) {
    nofralloc
    b MBComChoiceDownSet
}
asm void _kerjmp_MBComChoiceListDownSet(void) {
    nofralloc
    b MBComChoiceListDownSet
}
asm void _kerjmp_MBComChoiceListRightSet(void) {
    nofralloc
    b MBComChoiceListRightSet
}
asm void _kerjmp_MBComChoiceListSet(void) {
    nofralloc
    b MBComChoiceListSet
}
asm void _kerjmp_MBPauseConfig(void) {
    nofralloc
    b MBPauseConfig
}
asm void _kerjmp_MBPauseDispCopyKill(void) {
    nofralloc
    b MBPauseDispCopyKill
}
asm void _kerjmp_MBPauseDispCopyCreate(void) {
    nofralloc
    b MBPauseDispCopyCreate
}
asm void _kerjmp_MBPausePadConfigEnableSet(void) {
    nofralloc
    b MBPausePadConfigEnableSet
}
asm void _kerjmp_MBPauseMicEnableSet(void) {
    nofralloc
    b MBPauseMicEnableSet
}
asm void _kerjmp_MBPadDStkRepGetAll(void) {
    nofralloc
    b MBPadDStkRepGetAll
}
asm void _kerjmp_MBPadBtnDownGetAll(void) {
    nofralloc
    b MBPadBtnDownGetAll
}
asm void _kerjmp_MBLast5Event(void) {
    nofralloc
    b MBLast5Event
}
asm void _kerjmp_MBRedKoopaTypeChange(void) {
    nofralloc
    b MBRedKoopaTypeChange
}
asm void _kerjmp_MBKoopaTimeEvent(void) {
    nofralloc
    b MBKoopaTimeEvent
}
asm void _kerjmp_MBKoopaTimeCameraSet(void) {
    nofralloc
    b MBKoopaTimeCameraSet
}
asm void _kerjmp_MBSaiInit(void) {
    nofralloc
    b MBSaiInit
}
asm void _kerjmp_MBSaiPlayerExec(void) {
    nofralloc
    b MBSaiPlayerExec
}
asm void _kerjmp_MBSaiTutorialExec(void) {
    nofralloc
    b MBSaiTutorialExec
}
asm void _kerjmp_MBSaiMultiExec(void) {
    nofralloc
    b MBSaiMultiExec
}
asm void _kerjmp_MBSaiSingleExec(void) {
    nofralloc
    b MBSaiSingleExec
}
asm void _kerjmp_MBSaiChanceTradeExec(void) {
    nofralloc
    b MBSaiChanceTradeExec
}
asm void _kerjmp_MBSaiChanceCharExec(void) {
    nofralloc
    b MBSaiChanceCharExec
}
asm void _kerjmp_MBSaiExec(void) {
    nofralloc
    b MBSaiExec
}
asm void _kerjmp_MBSaiFadeSet(void) {
    nofralloc
    b MBSaiFadeSet
}
asm void _kerjmp_MBSaiKill(void) {
    nofralloc
    b MBSaiKill
}
asm void _kerjmp_MBSaiClose(void) {
    nofralloc
    b MBSaiClose
}
asm void _kerjmp_MBSaiKillCheck(void) {
    nofralloc
    b MBSaiKillCheck
}
asm void _kerjmp_MBSaiOtherKillCheck(void) {
    nofralloc
    b MBSaiOtherKillCheck
}
asm void _kerjmp_MBSaiKillCheckAll(void) {
    nofralloc
    b MBSaiKillCheckAll
}
asm void _kerjmp_MBSaiResultGet(void) {
    nofralloc
    b MBSaiResultGet
}
asm void _kerjmp_MBSaiOtherResultGet(void) {
    nofralloc
    b MBSaiOtherResultGet
}
asm void _kerjmp_MBSaiHitHookSet(void) {
    nofralloc
    b MBSaiHitHookSet
}
asm void _kerjmp_MBSaiTypeGet(void) {
    nofralloc
    b MBSaiTypeGet
}
asm void _kerjmp_MBSaiTutorialNumSet(void) {
    nofralloc
    b MBSaiTutorialNumSet
}
asm void _kerjmp_MBSaiTutorialNumGet(void) {
    nofralloc
    b MBSaiTutorialNumGet
}
asm void _kerjmp_MBSaiValueNoGet(void) {
    nofralloc
    b MBSaiValueNoGet
}
asm void _kerjmp_MBSaiNumKill(void) {
    nofralloc
    b MBSaiNumKill
}
asm void _kerjmp_MBSaiNumTeamKill(void) {
    nofralloc
    b MBSaiNumTeamKill
}
asm void _kerjmp_MBSaiNumShrinkSet(void) {
    nofralloc
    b MBSaiNumShrinkSet
}
asm void _kerjmp_MBSaiNumStopCheck(void) {
    nofralloc
    b MBSaiNumStopCheck
}
asm void _kerjmp_fn_8018F018(void) {
    nofralloc
    b fn_8018F018
}
asm void _kerjmp_MBSaiSNpcNumCreate(void) {
    nofralloc
    b MBSaiSNpcNumCreate
}
asm void _kerjmp_MBSaiNumObjCreate(void) {
    nofralloc
    b MBSaiNumObjCreate
}
asm void _kerjmp_MBSaiMaxGet(void) {
    nofralloc
    b MBSaiMaxGet
}
asm void _kerjmp_MBSaiValueMaxGet(void) {
    nofralloc
    b MBSaiValueMaxGet
}
asm void _kerjmp_MBSaiPadBtnHookSet(void) {
    nofralloc
    b MBSaiPadBtnHookSet
}
asm void _kerjmp_MBSaiMotHookSet(void) {
    nofralloc
    b MBSaiMotHookSet
}
asm void _kerjmp_MBSaiObjHit(void) {
    nofralloc
    b MBSaiObjHit
}
asm void _kerjmp_MBSaiSNpcNumObjCreate(void) {
    nofralloc
    b MBSaiSNpcNumObjCreate
}
asm void _kerjmp_MBSaiSNpcNumKill(void) {
    nofralloc
    b MBSaiSNpcNumKill
}
asm void _kerjmp_MBSaiSNpcNumDispSet(void) {
    nofralloc
    b MBSaiSNpcNumDispSet
}
asm void _kerjmp_MBSaiSNpcNumSet(void) {
    nofralloc
    b MBSaiSNpcNumSet
}
asm void _kerjmp_MBSaiSNpcNumPosSet(void) {
    nofralloc
    b MBSaiSNpcNumPosSet
}
asm void _kerjmp_MBSaiSNpcNumOfsSet(void) {
    nofralloc
    b MBSaiSNpcNumOfsSet
}
asm void _kerjmp_MBSaiSNpcNumOfsGet(void) {
    nofralloc
    b MBSaiSNpcNumOfsGet
}
asm void _kerjmp_MBEffectOldInit(void) {
    nofralloc
    b MBEffectOldInit
}
asm void _kerjmp_MBEffectOldClose(void) {
    nofralloc
    b MBEffectOldClose
}
asm void _kerjmp_MBEffConfettiCreate(void) {
    nofralloc
    b MBEffConfettiCreate
}
asm void _kerjmp_MBEffConfettiKill(void) {
    nofralloc
    b MBEffConfettiKill
}
asm void _kerjmp_MBEffConfettiReset(void) {
    nofralloc
    b MBEffConfettiReset
}
asm void _kerjmp_MBEffFadeOutSet(void) {
    nofralloc
    b MBEffFadeOutSet
}
asm void _kerjmp_MBEffFadeCreate(void) {
    nofralloc
    b MBEffFadeCreate
}
asm void _kerjmp_MBEffFadeDoneCheck(void) {
    nofralloc
    b MBEffFadeDoneCheck
}
asm void _kerjmp_MBEffFadeCheck(void) {
    nofralloc
    b MBEffFadeCheck
}
asm void _kerjmp_MBEffFadeCameraSet(void) {
    nofralloc
    b MBEffFadeCameraSet
}
asm void _kerjmp_MBGateInit(void) {
    nofralloc
    b MBGateInit
}
asm void _kerjmp_MBGateClose(void) {
    nofralloc
    b MBGateClose
}
asm void _kerjmp_MBGateCreate(void) {
    nofralloc
    b MBGateCreate
}
asm void _kerjmp_MBGateMasuEvent(void) {
    nofralloc
    b MBGateMasuEvent
}
asm void _kerjmp_MBGateBattanSearch(void) {
    nofralloc
    b MBGateBattanSearch
}
asm void _kerjmp_MBGateBattanEvent(void) {
    nofralloc
    b MBGateBattanEvent
}
asm void _kerjmp_MBGateBattanKill(void) {
    nofralloc
    b MBGateBattanKill
}
asm void _kerjmp_MBGuideInit(void) {
    nofralloc
    b MBGuideInit
}
asm void _kerjmp_MBGuideCreateIn(void) {
    nofralloc
    b MBGuideCreateIn
}
asm void _kerjmp_MBGuideCreateFlag(void) {
    nofralloc
    b MBGuideCreateFlag
}
asm void _kerjmp_MBGuideCreate(void) {
    nofralloc
    b MBGuideCreate
}
asm void _kerjmp_MBGuideKill(void) {
    nofralloc
    b MBGuideKill
}
asm void _kerjmp_MBGuideEnd(void) {
    nofralloc
    b MBGuideEnd
}
asm void _kerjmp_MBGuideFadeIn(void) {
    nofralloc
    b MBGuideFadeIn
}
asm void _kerjmp_MBGuideFadeOut(void) {
    nofralloc
    b MBGuideFadeOut
}
asm void _kerjmp_MBGuideModelGet(void) {
    nofralloc
    b MBGuideModelGet
}
asm void _kerjmp_MBGuideIdleCheck(void) {
    nofralloc
    b MBGuideIdleCheck
}
asm void _kerjmp_MBGuideScreenSet(void) {
    nofralloc
    b MBGuideScreenSet
}
asm void _kerjmp_MBGuideMotionNextSet(void) {
    nofralloc
    b MBGuideMotionNextSet
}
asm void _kerjmp_MBGuideMotionSet(void) {
    nofralloc
    b MBGuideMotionSet
}
asm void _kerjmp_MBGuideMotionShiftSet(void) {
    nofralloc
    b MBGuideMotionShiftSet
}
asm void _kerjmp_MBGuideMotionStop(void) {
    nofralloc
    b MBGuideMotionStop
}
asm void _kerjmp_MBGuideMotionCheck(void) {
    nofralloc
    b MBGuideMotionCheck
}
asm void _kerjmp_MBGuideNoGet(void) {
    nofralloc
    b MBGuideNoGet
}
asm void _kerjmp_MBGuideSpeakerNoGet(void) {
    nofralloc
    b MBGuideSpeakerNoGet
}
asm void _kerjmp_MBPauseWatchCreate(void) {
    nofralloc
    b MBPauseWatchCreate
}
asm void _kerjmp_MBPauseWatchStop(void) {
    nofralloc
    b MBPauseWatchStop
}
asm void _kerjmp_MBKillCheck(void) {
    nofralloc
    b MBKillCheck
}
asm void _kerjmp_MBPauseWatchProcGet(void) {
    nofralloc
    b MBPauseWatchProcGet
}
asm void _kerjmp_MBDataRead(void) {
    nofralloc
    b MBDataRead
}
asm void _kerjmp_MBObjectSetup(void) {
    nofralloc
    b MBObjectSetup
}
asm void _kerjmp_MBPauseFlagSet(void) {
    nofralloc
    b MBPauseFlagSet
}
asm void _kerjmp_MBPauseFlagReset(void) {
    nofralloc
    b MBPauseFlagReset
}
asm void _kerjmp_MBPauseFlagCheck(void) {
    nofralloc
    b MBPauseFlagCheck
}
asm void _kerjmp_MBLightSet(void) {
    nofralloc
    b MBLightSet
}
asm void _kerjmp_MBLightReset(void) {
    nofralloc
    b MBLightReset
}
asm void _kerjmp_MBLightHookSet(void) {
    nofralloc
    b MBLightHookSet
}
asm void _kerjmp_MBDataDirReadAsync(void) {
    nofralloc
    b MBDataDirReadAsync
}
asm void _kerjmp_MBDataAsyncWait(void) {
    nofralloc
    b MBDataAsyncWait
}
asm void _kerjmp_MBEventMgCheck(void) {
    nofralloc
    b MBEventMgCheck
}
asm void _kerjmp_MBOvlCall(void) {
    nofralloc
    b MBOvlCall
}
asm void _kerjmp_MBDataClose(void) {
    nofralloc
    b MBDataClose
}
asm void _kerjmp_MBPreTurnHookSet(void) {
    nofralloc
    b MBPreTurnHookSet
}
asm void _kerjmp_MBPostTurnHookSet(void) {
    nofralloc
    b MBPostTurnHookSet
}
asm void _kerjmp_MBKoopaMgReturnHookSet(void) {
    nofralloc
    b MBKoopaMgReturnHookSet
}
asm void _kerjmp_fn_80152E4C(void) {
    nofralloc
    b fn_80152E4C
}
asm void _kerjmp_fn_80152E54(void) {
    nofralloc
    b fn_80152E54
}
asm void _kerjmp_fn_80152E5C(void) {
    nofralloc
    b fn_80152E5C
}
asm void _kerjmp_fn_80152E64(void) {
    nofralloc
    b fn_80152E64
}
asm void _kerjmp_MBKoopaTimeEventHookSet(void) {
    nofralloc
    b MBKoopaTimeEventHookSet
}
asm void _kerjmp_MBScrollInit(void) {
    nofralloc
    b MBScrollInit
}
asm void _kerjmp_MBScrollClose(void) {
    nofralloc
    b MBScrollClose
}
asm void _kerjmp_MBScrollExec(void) {
    nofralloc
    b MBScrollExec
}
asm void _kerjmp_MBScrollBeginHookSet(void) {
    nofralloc
    b MBScrollBeginHookSet
}
asm void _kerjmp_MBScrollHookSet(void) {
    nofralloc
    b MBScrollHookSet
}
asm void _kerjmp_MBMapViewCameraSet(void) {
    nofralloc
    b MBMapViewCameraSet
}
asm void _kerjmp_MBScrollCapsuleHookSet(void) {
    nofralloc
    b MBScrollCapsuleHookSet
}
asm void _kerjmp_MBMapViewHookSet(void) {
    nofralloc
    b MBMapViewHookSet
}
asm void _kerjmp_MBMapViewSprAdd(void) {
    nofralloc
    b MBMapViewSprAdd
}
asm void _kerjmp_MBStarScrollExec(void) {
    nofralloc
    b MBStarScrollExec
}
asm void _kerjmp_MBScrollCapsuleFullExec(void) {
    nofralloc
    b MBScrollCapsuleFullExec
}
asm void _kerjmp_MBMapViewSprKill(void) {
    nofralloc
    b MBMapViewSprKill
}
asm void _kerjmp_MBMasuInit(void) {
    nofralloc
    b MBMasuInit
}
asm void _kerjmp_MBMasuClose(void) {
    nofralloc
    b MBMasuClose
}
asm void _kerjmp_MBMasuWalkEndEvent(void) {
    nofralloc
    b MBMasuWalkEndEvent
}
asm void _kerjmp_MBMasuDataRead(void) {
    nofralloc
    b MBMasuDataRead
}
asm void _kerjmp_MBMasuWalkPreEvent(void) {
    nofralloc
    b MBMasuWalkPreEvent
}
asm void _kerjmp_MBMasuWalkPostEvent(void) {
    nofralloc
    b MBMasuWalkPostEvent
}
asm void _kerjmp_MBMasuWalkEnd(void) {
    nofralloc
    b MBMasuWalkEnd
}
asm void _kerjmp_MBMasuWalk(void) {
    nofralloc
    b MBMasuWalk
}
asm void _kerjmp_MBMasuNextSet(void) {
    nofralloc
    b MBMasuNextSet
}
asm void _kerjmp_MBMasuNextDispSet(void) {
    nofralloc
    b MBMasuNextDispSet
}
asm void _kerjmp_MBMasuNumGet(void) {
    nofralloc
    b MBMasuNumGet
}
asm void _kerjmp_MBMasuRawNumGet(void) {
    nofralloc
    b MBMasuRawNumGet
}
asm void _kerjmp_MBMasuGet(void) {
    nofralloc
    b MBMasuGet
}
asm void _kerjmp_MBMasuLayerSet(void) {
    nofralloc
    b MBMasuLayerSet
}
asm void _kerjmp_MBMasuLayerGet(void) {
    nofralloc
    b MBMasuLayerGet
}
asm void _kerjmp_MBMasuMoveFlagGet(void) {
    nofralloc
    b MBMasuMoveFlagGet
}
asm void _kerjmp_MBMasuMoveFlagSet(void) {
    nofralloc
    b MBMasuMoveFlagSet
}
asm void _kerjmp_MBMasuMoveFlagReset(void) {
    nofralloc
    b MBMasuMoveFlagReset
}
asm void _kerjmp_MBMasuFlagGet(void) {
    nofralloc
    b MBMasuFlagGet
}
asm void _kerjmp_MBMasuFlagSet(void) {
    nofralloc
    b MBMasuFlagSet
}
asm void _kerjmp_MBMasuFlagReset(void) {
    nofralloc
    b MBMasuFlagReset
}
asm void _kerjmp_MBMasuEventValueGet(void) {
    nofralloc
    b MBMasuEventValueGet
}
asm void _kerjmp_MBMasuEventBitGet(void) {
    nofralloc
    b MBMasuEventBitGet
}
asm void _kerjmp_MBMasuTypeGet(void) {
    nofralloc
    b MBMasuTypeGet
}
asm void _kerjmp_MBMasuTypeSet(void) {
    nofralloc
    b MBMasuTypeSet
}
asm void _kerjmp_MBMasuTypeChange(void) {
    nofralloc
    b MBMasuTypeChange
}
asm void _kerjmp_MBMasuDispCheck(void) {
    nofralloc
    b MBMasuDispCheck
}
asm void _kerjmp_MBMasuCapsuleReset(void) {
    nofralloc
    b MBMasuCapsuleReset
}
asm void _kerjmp_MBMasuCapsuleSet(void) {
    nofralloc
    b MBMasuCapsuleSet
}
asm void _kerjmp_MBMasuCapsuleGet(void) {
    nofralloc
    b MBMasuCapsuleGet
}
asm void _kerjmp_MBMasuPosGet(void) {
    nofralloc
    b MBMasuPosGet
}
asm void _kerjmp_MBMasuPosSet(void) {
    nofralloc
    b MBMasuPosSet
}
asm void _kerjmp_MBMasuPosSetV(void) {
    nofralloc
    b MBMasuPosSetV
}
asm void _kerjmp_MBMasuCornerRotPosGet(void) {
    nofralloc
    b MBMasuCornerRotPosGet
}
asm void _kerjmp_MBMasuCornerPosGet(void) {
    nofralloc
    b MBMasuCornerPosGet
}
asm void _kerjmp_MBMasuRotGet(void) {
    nofralloc
    b MBMasuRotGet
}
asm void _kerjmp_MBMasuRotSet(void) {
    nofralloc
    b MBMasuRotSet
}
asm void _kerjmp_MBMasuRotSetV(void) {
    nofralloc
    b MBMasuRotSetV
}
asm void _kerjmp_MBMasuMtxGet(void) {
    nofralloc
    b MBMasuMtxGet
}
asm void _kerjmp_MBMasuMtxSet(void) {
    nofralloc
    b MBMasuMtxSet
}
asm void _kerjmp_MBMasuDispGet(void) {
    nofralloc
    b MBMasuDispGet
}
asm void _kerjmp_MBMasuDispSet(void) {
    nofralloc
    b MBMasuDispSet
}
asm void _kerjmp_MBMasuDispMoveReset(void) {
    nofralloc
    b MBMasuDispMoveReset
}
asm void _kerjmp_MBMasuDispMoveSet(void) {
    nofralloc
    b MBMasuDispMoveSet
}
asm void _kerjmp_MBMasuDispMoveGet(void) {
    nofralloc
    b MBMasuDispMoveGet
}
asm void _kerjmp_MBMasuDispFlagReset(void) {
    nofralloc
    b MBMasuDispFlagReset
}
asm void _kerjmp_MBMasuDispFlagSet(void) {
    nofralloc
    b MBMasuDispFlagSet
}
asm void _kerjmp_MBMasuDispFlagGet(void) {
    nofralloc
    b MBMasuDispFlagGet
}
asm void _kerjmp_MBMasuModelDispSet(void) {
    nofralloc
    b MBMasuModelDispSet
}
asm void _kerjmp_MBMasuFlowerSkipSet(void) {
    nofralloc
    b MBMasuFlowerSkipSet
}
asm void _kerjmp_MBMasuFlowerSkipGet(void) {
    nofralloc
    b MBMasuFlowerSkipGet
}
asm void _kerjmp_MBMasuLinkGet(void) {
    nofralloc
    b MBMasuLinkGet
}
asm void _kerjmp_MBMasuLinkNumGet(void) {
    nofralloc
    b MBMasuLinkNumGet
}
asm void _kerjmp_MBMasuPathNoLoopCheck(void) {
    nofralloc
    b MBMasuPathNoLoopCheck
}
asm void _kerjmp_MBMasuPathCheck(void) {
    nofralloc
    b MBMasuPathCheck
}
asm void _kerjmp_MBMasuMoveFlagFindLink(void) {
    nofralloc
    b MBMasuMoveFlagFindLink
}
asm void _kerjmp_MBMasuMoveFlagMatchFindLink(void) {
    nofralloc
    b MBMasuMoveFlagMatchFindLink
}
asm void _kerjmp_MBMasuFlagFindLink(void) {
    nofralloc
    b MBMasuFlagFindLink
}
asm void _kerjmp_MBMasuFlagMatchFindLink(void) {
    nofralloc
    b MBMasuFlagMatchFindLink
}
asm void _kerjmp_MBMasuTypeFindLink(void) {
    nofralloc
    b MBMasuTypeFindLink
}
asm void _kerjmp_MBMasuLinkSrcGet(void) {
    nofralloc
    b MBMasuLinkSrcGet
}
asm void _kerjmp_MBMasuTypeSearch(void) {
    nofralloc
    b MBMasuTypeSearch
}
asm void _kerjmp_MBMasuTypeSearchEnd(void) {
    nofralloc
    b MBMasuTypeSearchEnd
}
asm void _kerjmp_MBMasuMoveFlagSearch(void) {
    nofralloc
    b MBMasuMoveFlagSearch
}
asm void _kerjmp_MBMasuMoveFlagMatchSearch(void) {
    nofralloc
    b MBMasuMoveFlagMatchSearch
}
asm void _kerjmp_MBMasuMoveFlagSearchEnd(void) {
    nofralloc
    b MBMasuMoveFlagSearchEnd
}
asm void _kerjmp_MBMasuFlagSearch(void) {
    nofralloc
    b MBMasuFlagSearch
}
asm void _kerjmp_MBMasuFlagMatchSearch(void) {
    nofralloc
    b MBMasuFlagMatchSearch
}
asm void _kerjmp_MBMasuFlagSearchEnd(void) {
    nofralloc
    b MBMasuFlagSearchEnd
}
asm void _kerjmp_MBMasuIdSearch(void) {
    nofralloc
    b MBMasuIdSearch
}
asm void _kerjmp_MBMasuIdSearchEnd(void) {
    nofralloc
    b MBMasuIdSearchEnd
}
asm void _kerjmp_MBMasuTypeFindPath(void) {
    nofralloc
    b MBMasuTypeFindPath
}
asm void _kerjmp_MBMasuTypeFindPathEnd(void) {
    nofralloc
    b MBMasuTypeFindPathEnd
}
asm void _kerjmp_MBMasuMoveFlagFindPath(void) {
    nofralloc
    b MBMasuMoveFlagFindPath
}
asm void _kerjmp_MBMasuMoveFlagMatchFindPath(void) {
    nofralloc
    b MBMasuMoveFlagMatchFindPath
}
asm void _kerjmp_MBMasuMoveFlagMatchFindPathEnd(void) {
    nofralloc
    b MBMasuMoveFlagMatchFindPathEnd
}
asm void _kerjmp_MBMasuFlagFindPath(void) {
    nofralloc
    b MBMasuFlagFindPath
}
asm void _kerjmp_MBMasuFlagMatchFindPath(void) {
    nofralloc
    b MBMasuFlagMatchFindPath
}
asm void _kerjmp_MBMasuFlagMatchFindPathEnd(void) {
    nofralloc
    b MBMasuFlagMatchFindPathEnd
}
asm void _kerjmp_MBMasuTypeTblGet(void) {
    nofralloc
    b MBMasuTypeTblGet
}
asm void _kerjmp_MBMasuMoveFlagTblGet(void) {
    nofralloc
    b MBMasuMoveFlagTblGet
}
asm void _kerjmp_MBMasuMoveFlagMatchTblGet(void) {
    nofralloc
    b MBMasuMoveFlagMatchTblGet
}
asm void _kerjmp_MBMasuFlagTblGet(void) {
    nofralloc
    b MBMasuFlagTblGet
}
asm void _kerjmp_MBMasuFlagMatchTblGet(void) {
    nofralloc
    b MBMasuFlagMatchTblGet
}
asm void _kerjmp_MBMasuTypePathTblGet(void) {
    nofralloc
    b MBMasuTypePathTblGet
}
asm void _kerjmp_MBMasuTypePathTblGetEnd(void) {
    nofralloc
    b MBMasuTypePathTblGetEnd
}
asm void _kerjmp_MBMasuMoveFlagPathLenGet(void) {
    nofralloc
    b MBMasuMoveFlagPathLenGet
}
asm void _kerjmp_MBMasuMoveFlagMatchPathLenGet(void) {
    nofralloc
    b MBMasuMoveFlagMatchPathLenGet
}
asm void _kerjmp_MBMasuMoveFlagMatchPathLenGetEnd(void) {
    nofralloc
    b MBMasuMoveFlagMatchPathLenGetEnd
}
asm void _kerjmp_MBMasuMoveFlagFindPath2(void) {
    nofralloc
    b MBMasuMoveFlagFindPath2
}
asm void _kerjmp_MBMasuFlagPathTblGet(void) {
    nofralloc
    b MBMasuFlagPathTblGet
}
asm void _kerjmp_MBMasuFlagPathTblGetEnd(void) {
    nofralloc
    b MBMasuFlagPathTblGetEnd
}
asm void _kerjmp_MBMasuIdPathTblGet(void) {
    nofralloc
    b MBMasuIdPathTblGet
}
asm void _kerjmp_MBMasuIdPathTblGetEnd(void) {
    nofralloc
    b MBMasuIdPathTblGetEnd
}
asm void _kerjmp_MBMasuWalkPostHookSet(void) {
    nofralloc
    b MBMasuWalkPostHookSet
}
asm void _kerjmp_MBMasuHatenaHookSet(void) {
    nofralloc
    b MBMasuHatenaHookSet
}
asm void _kerjmp_MBMasuWalkPreHookSet(void) {
    nofralloc
    b MBMasuWalkPreHookSet
}
asm void _kerjmp_MBMasuPathCheckHookSet(void) {
    nofralloc
    b MBMasuPathCheckHookSet
}
asm void _kerjmp_MBMasuCapsuleDispSet(void) {
    nofralloc
    b MBMasuCapsuleDispSet
}
asm void _kerjmp_MBMasuCapsuleFadeOnSet(void) {
    nofralloc
    b MBMasuCapsuleFadeOnSet
}
asm void _kerjmp_MBMasuSelfCapsulePassCheck(void) {
    nofralloc
    b MBMasuSelfCapsulePassCheck
}
asm void _kerjmp_MBMasuSelfCapsuleLandCheck(void) {
    nofralloc
    b MBMasuSelfCapsuleLandCheck
}
asm void _kerjmp_fn_8017E8CC(void) {
    nofralloc
    b fn_8017E8CC
}
asm void _kerjmp_MBMasuCapsuleLandExec(void) {
    nofralloc
    b MBMasuCapsuleLandExec
}
asm void _kerjmp_MBMasuPrizeReset(void) {
    nofralloc
    b MBMasuPrizeReset
}
asm void _kerjmp_MBMasuPKinokoValueGet(void) {
    nofralloc
    b MBMasuPKinokoValueGet
}
asm void _kerjmp_MBCosTabInit(void) {
    nofralloc
    b MBCosTabInit
}
asm void _kerjmp_MBCosTabClose(void) {
    nofralloc
    b MBCosTabClose
}
asm void _kerjmp_MBRandMod(void) {
    nofralloc
    b MBRandMod
}
asm void _kerjmp_MBVecMagCheck(void) {
    nofralloc
    b MBVecMagCheck
}
asm void _kerjmp_MBAngleAdd(void) {
    nofralloc
    b MBAngleAdd
}
asm void _kerjmp_MBAngleMoveTo(void) {
    nofralloc
    b MBAngleMoveTo
}
asm void _kerjmp_MBAngleWrap2(void) {
    nofralloc
    b MBAngleWrap2
}
asm void _kerjmp_MBVecDistXZ(void) {
    nofralloc
    b MBVecDistXZ
}
asm void _kerjmp_MBMtxLookAtCalc(void) {
    nofralloc
    b MBMtxLookAtCalc
}
asm void _kerjmp_MBAngleWrapV(void) {
    nofralloc
    b MBAngleWrapV
}
asm void _kerjmp_MBAngleWrap(void) {
    nofralloc
    b MBAngleWrap
}
asm void _kerjmp_MBVecDistXZCheck(void) {
    nofralloc
    b MBVecDistXZCheck
}
asm void _kerjmp_MBBezierCalc(void) {
    nofralloc
    b MBBezierCalc
}
asm void _kerjmp_MBBezierCalcV(void) {
    nofralloc
    b MBBezierCalcV
}
asm void _kerjmp_MBBezierCalcVList(void) {
    nofralloc
    b MBBezierCalcVList
}
asm void _kerjmp_MBBezierCalcSlope(void) {
    nofralloc
    b MBBezierCalcSlope
}
asm void _kerjmp_MBBezierCalcSlopeV(void) {
    nofralloc
    b MBBezierCalcSlopeV
}
asm void _kerjmp_MBHermiteCalc(void) {
    nofralloc
    b MBHermiteCalc
}
asm void _kerjmp_MBHermiteCalcV(void) {
    nofralloc
    b MBHermiteCalcV
}
asm void _kerjmp_MBHermiteCalcSlope(void) {
    nofralloc
    b MBHermiteCalcSlope
}
asm void _kerjmp_MB3Dto2D(void) {
    nofralloc
    b MB3Dto2D
}
asm void _kerjmp_MB2Dto3D(void) {
    nofralloc
    b MB2Dto3D
}
asm void _kerjmp_MB3DtoPosNorm(void) {
    nofralloc
    b MB3DtoPosNorm
}
asm void _kerjmp_MBPosNormto3D(void) {
    nofralloc
    b MBPosNormto3D
}
asm void _kerjmp_MBPosNormto2D(void) {
    nofralloc
    b MBPosNormto2D
}
asm void _kerjmp_MBAngleLerp(void) {
    nofralloc
    b MBAngleLerp
}
asm void _kerjmp_MBAngleEaseOut(void) {
    nofralloc
    b MBAngleEaseOut
}
asm void _kerjmp_MBAngleEaseIn(void) {
    nofralloc
    b MBAngleEaseIn
}
asm void _kerjmp_MBModelObjBBoxGet(void) {
    nofralloc
    b MBModelObjBBoxGet
}
asm void _kerjmp_MBCosDeg(void) {
    nofralloc
    b MBCosDeg
}
asm void _kerjmp_MBSinDeg(void) {
    nofralloc
    b MBSinDeg
}
asm void _kerjmp_MBCosRad(void) {
    nofralloc
    b MBCosRad
}
asm void _kerjmp_MBSinRad(void) {
    nofralloc
    b MBSinRad
}
asm void _kerjmp_MBMtxRot(void) {
    nofralloc
    b MBMtxRot
}
asm void _kerjmp_MBMtxRotZYX(void) {
    nofralloc
    b MBMtxRotZYX
}
asm void _kerjmp_MBMtxRotAxisDeg(void) {
    nofralloc
    b MBMtxRotAxisDeg
}
asm void _kerjmp_MBMtxRotAxisRad(void) {
    nofralloc
    b MBMtxRotAxisRad
}
asm void _kerjmp_MBMtxRotXDeg(void) {
    nofralloc
    b MBMtxRotXDeg
}
asm void _kerjmp_MBMtxRotXRad(void) {
    nofralloc
    b MBMtxRotXRad
}
asm void _kerjmp_MBMtxRotYDeg(void) {
    nofralloc
    b MBMtxRotYDeg
}
asm void _kerjmp_MBMtxRotYRad(void) {
    nofralloc
    b MBMtxRotYRad
}
asm void _kerjmp_MBMtxRotZDeg(void) {
    nofralloc
    b MBMtxRotZDeg
}
asm void _kerjmp_MBMtxRotZRad(void) {
    nofralloc
    b MBMtxRotZRad
}
asm void _kerjmp_MBMtxScaleRotXDeg(void) {
    nofralloc
    b MBMtxScaleRotXDeg
}
asm void _kerjmp_MBMtxScaleRotYDeg(void) {
    nofralloc
    b MBMtxScaleRotYDeg
}
asm void _kerjmp_MBMtxScaleRotZDeg(void) {
    nofralloc
    b MBMtxScaleRotZDeg
}
asm void _kerjmp_MBMtxRotTrigX(void) {
    nofralloc
    b MBMtxRotTrigX
}
asm void _kerjmp_MBMtxRotTrigY(void) {
    nofralloc
    b MBMtxRotTrigY
}
asm void _kerjmp_MBMtxRotTrigZ(void) {
    nofralloc
    b MBMtxRotTrigZ
}
asm void _kerjmp_MBMtxRotTrigScaleX(void) {
    nofralloc
    b MBMtxRotTrigScaleX
}
asm void _kerjmp_MBMtxRotTrigScaleY(void) {
    nofralloc
    b MBMtxRotTrigScaleY
}
asm void _kerjmp_MBMtxRotTrigScaleZ(void) {
    nofralloc
    b MBMtxRotTrigScaleZ
}
asm void _kerjmp_MBMtxTransCat(void) {
    nofralloc
    b MBMtxTransCat
}
asm void _kerjmp_MBModelCullInit(void) {
    nofralloc
    b MBModelCullInit
}
asm void _kerjmp_fn_80156210(void) {
    nofralloc
    b fn_80156210
}
asm void _kerjmp_fn_80156274(void) {
    nofralloc
    b fn_80156274
}
asm void _kerjmp_fn_8015643C(void) {
    nofralloc
    b fn_8015643C
}
asm void _kerjmp_fn_80156604(void) {
    nofralloc
    b fn_80156604
}
asm void _kerjmp_fn_801567E0(void) {
    nofralloc
    b fn_801567E0
}
asm void _kerjmp_fn_801569BC(void) {
    nofralloc
    b fn_801569BC
}
asm void _kerjmp_fn_80156A14(void) {
    nofralloc
    b fn_80156A14
}
asm void _kerjmp_MBTelopPlayerSkipCreate(void) {
    nofralloc
    b MBTelopPlayerSkipCreate
}
asm void _kerjmp_MBTelopPlayerProc(void) {
    nofralloc
    b MBTelopPlayerProc
}
asm void _kerjmp_MBTelopPlayerCreate(void) {
    nofralloc
    b MBTelopPlayerCreate
}
asm void _kerjmp_MBTelopCreate(void) {
    nofralloc
    b MBTelopCreate
}
asm void _kerjmp_MBTelopPlayerMain(void) {
    nofralloc
    b MBTelopPlayerMain
}
asm void _kerjmp_MBTelopCheck(void) {
    nofralloc
    b MBTelopCheck
}
asm void _kerjmp_MBTelopTurnCreate(void) {
    nofralloc
    b MBTelopTurnCreate
}
asm void _kerjmp_MBPadStkXGet(void) {
    nofralloc
    b MBPadStkXGet
}
asm void _kerjmp_MBPadStkYGet(void) {
    nofralloc
    b MBPadStkYGet
}
asm void _kerjmp_MBTauntInit(void) {
    nofralloc
    b MBTauntInit
}
asm void _kerjmp_MBTauntClose(void) {
    nofralloc
    b MBTauntClose
}
asm void _kerjmp_MBLanguageGet(void) {
    nofralloc
    b MBLanguageGet
}
asm void _kerjmp_MBLanguageSet(void) {
    nofralloc
    b MBLanguageSet
}
asm void _kerjmp_MBBoardDataNumGet(void) {
    nofralloc
    b MBBoardDataNumGet
}
asm void _kerjmp_MBBoardDataDirRead(void) {
    nofralloc
    b MBBoardDataDirRead
}
asm void _kerjmp_MBBoardARDirClose(void) {
    nofralloc
    b MBBoardARDirClose
}
asm void _kerjmp_MBKoopaTimeTelopCreate(void) {
    nofralloc
    b MBKoopaTimeTelopCreate
}
asm void _kerjmp_MBKoopaTimeTelopCheck(void) {
    nofralloc
    b MBKoopaTimeTelopCheck
}
asm void _kerjmp_MBKoopaTimeTelopPosSet(void) {
    nofralloc
    b MBKoopaTimeTelopPosSet
}
asm void _kerjmp_MBKoopaTimeTelopTPLvlSet(void) {
    nofralloc
    b MBKoopaTimeTelopTPLvlSet
}
asm void _kerjmp_MBKoopaTimeTelopRise(void) {
    nofralloc
    b MBKoopaTimeTelopRise
}
asm void _kerjmp_MBKoopaTimeTelopDustStart(void) {
    nofralloc
    b MBKoopaTimeTelopDustStart
}
asm void _kerjmp_MBKoopaTimeTelopFocus(void) {
    nofralloc
    b MBKoopaTimeTelopFocus
}
asm void _kerjmp_MBKoopaTimeTelopSprStart(void) {
    nofralloc
    b MBKoopaTimeTelopSprStart
}
asm void _kerjmp_MBKoopaTimeTelopKill(void) {
    nofralloc
    b MBKoopaTimeTelopKill
}
asm void _kerjmp_MBPadInit(void) {
    nofralloc
    b MBPadInit
}
asm void _kerjmp_MBPadRead(void) {
    nofralloc
    b MBPadRead
}
asm void _kerjmp_MBPadStkTypeGet(void) {
    nofralloc
    b MBPadStkTypeGet
}
asm void _kerjmp_MBPadStkX(void) {
    nofralloc
    b MBPadStkX
}
asm void _kerjmp_MBPadStkY(void) {
    nofralloc
    b MBPadStkY
}
asm void _kerjmp_MBPadStkX2(void) {
    nofralloc
    b MBPadStkX2
}
asm void _kerjmp_MBPadStkY2(void) {
    nofralloc
    b MBPadStkY2
}
asm void _kerjmp_MBPadBtn(void) {
    nofralloc
    b MBPadBtn
}
asm void _kerjmp_MBPadBtnDown(void) {
    nofralloc
    b MBPadBtnDown
}
asm void _kerjmp_MBPadBtnRep(void) {
    nofralloc
    b MBPadBtnRep
}
asm void _kerjmp_MBPadBtnA(void) {
    nofralloc
    b MBPadBtnA
}
asm void _kerjmp_MBPadBtnADown(void) {
    nofralloc
    b MBPadBtnADown
}
asm void _kerjmp_MBPadBtnARep(void) {
    nofralloc
    b MBPadBtnARep
}
asm void _kerjmp_MBPadBtnAOther(void) {
    nofralloc
    b MBPadBtnAOther
}
asm void _kerjmp_MBPadBtnADownOther(void) {
    nofralloc
    b MBPadBtnADownOther
}
asm void _kerjmp_MBPadBtnARepOther(void) {
    nofralloc
    b MBPadBtnARepOther
}
asm void _kerjmp_MBPadTurnStkX(void) {
    nofralloc
    b MBPadTurnStkX
}
asm void _kerjmp_MBPadTurnStkY(void) {
    nofralloc
    b MBPadTurnStkY
}
asm void _kerjmp_MBPadTurnBtn(void) {
    nofralloc
    b MBPadTurnBtn
}
asm void _kerjmp_MBPadTurnBtnDown(void) {
    nofralloc
    b MBPadTurnBtnDown
}
asm void _kerjmp_MBPadTurnBtnRep(void) {
    nofralloc
    b MBPadTurnBtnRep
}
asm void _kerjmp_MBModelInit(void) {
    nofralloc
    b MBModelInit
}
asm void _kerjmp_MBModelClose(void) {
    nofralloc
    b MBModelClose
}
asm void _kerjmp_MBModelKill(void) {
    nofralloc
    b MBModelKill
}
asm void _kerjmp_MBModelStub1(void) {
    nofralloc
    b MBModelStub1
}
asm void _kerjmp_MBModelDataRead(void) {
    nofralloc
    b MBModelDataRead
}
asm void _kerjmp_MBModelCreate(void) {
    nofralloc
    b MBModelCreate
}
asm void _kerjmp_MBModelDvdFileCreate(void) {
    nofralloc
    b MBModelDvdFileCreate
}
asm void _kerjmp_MBModelCharCreate(void) {
    nofralloc
    b MBModelCharCreate
}
asm void _kerjmp_MBModelGet(void) {
    nofralloc
    b MBModelGet
}
asm void _kerjmp_MBModelDispGet(void) {
    nofralloc
    b MBModelDispGet
}
asm void _kerjmp_MBModelDispSet(void) {
    nofralloc
    b MBModelDispSet
}
asm void _kerjmp_MBModelCameraSet(void) {
    nofralloc
    b MBModelCameraSet
}
asm void _kerjmp_MBModelLayerSet(void) {
    nofralloc
    b MBModelLayerSet
}
asm void _kerjmp_MBModelLayerGet(void) {
    nofralloc
    b MBModelLayerGet
}
asm void _kerjmp_MBModelLayerSetAll(void) {
    nofralloc
    b MBModelLayerSetAll
}
asm void _kerjmp_MBModelIDGet(void) {
    nofralloc
    b MBModelIDGet
}
asm void _kerjmp_MBModelPosGet(void) {
    nofralloc
    b MBModelPosGet
}
asm void _kerjmp_MBModelPosSetV(void) {
    nofralloc
    b MBModelPosSetV
}
asm void _kerjmp_MBModelPosSet(void) {
    nofralloc
    b MBModelPosSet
}
asm void _kerjmp_MBModelOffsetGet(void) {
    nofralloc
    b MBModelOffsetGet
}
asm void _kerjmp_MBModelOffsetSetV(void) {
    nofralloc
    b MBModelOffsetSetV
}
asm void _kerjmp_MBModelOffsetSet(void) {
    nofralloc
    b MBModelOffsetSet
}
asm void _kerjmp_MBModelRotGet(void) {
    nofralloc
    b MBModelRotGet
}
asm void _kerjmp_MBModelRotSetV(void) {
    nofralloc
    b MBModelRotSetV
}
asm void _kerjmp_MBModelRotSet(void) {
    nofralloc
    b MBModelRotSet
}
asm void _kerjmp_MBModelRotYGet(void) {
    nofralloc
    b MBModelRotYGet
}
asm void _kerjmp_MBModelRotYSet(void) {
    nofralloc
    b MBModelRotYSet
}
asm void _kerjmp_MBModelScaleGet(void) {
    nofralloc
    b MBModelScaleGet
}
asm void _kerjmp_MBModelScaleSetV(void) {
    nofralloc
    b MBModelScaleSetV
}
asm void _kerjmp_MBModelScaleSet(void) {
    nofralloc
    b MBModelScaleSet
}
asm void _kerjmp_MBModelMtxGet(void) {
    nofralloc
    b MBModelMtxGet
}
asm void _kerjmp_MBModelMtxSet(void) {
    nofralloc
    b MBModelMtxSet
}
asm void _kerjmp_MBModelAttrGet(void) {
    nofralloc
    b MBModelAttrGet
}
asm void _kerjmp_MBModelAttrSet(void) {
    nofralloc
    b MBModelAttrSet
}
asm void _kerjmp_MBModelAttrReset(void) {
    nofralloc
    b MBModelAttrReset
}
asm void _kerjmp_MBModelAmbSet(void) {
    nofralloc
    b MBModelAmbSet
}
asm void _kerjmp_MBModelAmbSetAll(void) {
    nofralloc
    b MBModelAmbSetAll
}
asm void _kerjmp_MBModelAlphaGet(void) {
    nofralloc
    b MBModelAlphaGet
}
asm void _kerjmp_MBModelAlphaSet(void) {
    nofralloc
    b MBModelAlphaSet
}
asm void _kerjmp_MBModelTPLvlGet(void) {
    nofralloc
    b MBModelTPLvlGet
}
asm void _kerjmp_MBModelTPLvlSet(void) {
    nofralloc
    b MBModelTPLvlSet
}
asm void _kerjmp_MBModelFadeSet(void) {
    nofralloc
    b MBModelFadeSet
}
asm void _kerjmp_MBModelZWriteOffSet(void) {
    nofralloc
    b MBModelZWriteOffSet
}
asm void _kerjmp_MBModelSePlay(void) {
    nofralloc
    b MBModelSePlay
}
asm void _kerjmp_MBMotionVoiceOnSet(void) {
    nofralloc
    b MBMotionVoiceOnSet
}
asm void _kerjmp_MBModelCullRadiusSet(void) {
    nofralloc
    b MBModelCullRadiusSet
}
asm void _kerjmp_MBModelHookSet(void) {
    nofralloc
    b MBModelHookSet
}
asm void _kerjmp_MBModelHookReset(void) {
    nofralloc
    b MBModelHookReset
}
asm void _kerjmp_MBModelHookObjReset(void) {
    nofralloc
    b MBModelHookObjReset
}
asm void _kerjmp_MBMotionGet(void) {
    nofralloc
    b MBMotionGet
}
asm void _kerjmp_MBMotionSet(void) {
    nofralloc
    b MBMotionSet
}
asm void _kerjmp_MBMotionIDCurGet(void) {
    nofralloc
    b MBMotionIDCurGet
}
asm void _kerjmp_MBMotionIDGet(void) {
    nofralloc
    b MBMotionIDGet
}
asm void _kerjmp_MBMotionShiftSet(void) {
    nofralloc
    b MBMotionShiftSet
}
asm void _kerjmp_MBMotionShiftIDGet(void) {
    nofralloc
    b MBMotionShiftIDGet
}
asm void _kerjmp_MBMotionPlay(void) {
    nofralloc
    b MBMotionPlay
}
asm void _kerjmp_MBMotionShiftPlay(void) {
    nofralloc
    b MBMotionShiftPlay
}
asm void _kerjmp_MBMotionIdleSet(void) {
    nofralloc
    b MBMotionIdleSet
}
asm void _kerjmp_MBMotionNoCreate(void) {
    nofralloc
    b MBMotionNoCreate
}
asm void _kerjmp_MBMotionNoDvdFileCreate(void) {
    nofralloc
    b MBMotionNoDvdFileCreate
}
asm void _kerjmp_MBMotionCreate(void) {
    nofralloc
    b MBMotionCreate
}
asm void _kerjmp_MBMotionDvdFileCreate(void) {
    nofralloc
    b MBMotionDvdFileCreate
}
asm void _kerjmp_MBMotionKill(void) {
    nofralloc
    b MBMotionKill
}
asm void _kerjmp_MBMotionTimeGet(void) {
    nofralloc
    b MBMotionTimeGet
}
asm void _kerjmp_MBMotionTimeSet(void) {
    nofralloc
    b MBMotionTimeSet
}
asm void _kerjmp_MBMotionMaxTimeGet(void) {
    nofralloc
    b MBMotionMaxTimeGet
}
asm void _kerjmp_MBMotionSpeedGet(void) {
    nofralloc
    b MBMotionSpeedGet
}
asm void _kerjmp_MBMotionSpeedSet(void) {
    nofralloc
    b MBMotionSpeedSet
}
asm void _kerjmp_MBMotionEndCheck(void) {
    nofralloc
    b MBMotionEndCheck
}
asm void _kerjmp_MBMotionStartEndSet(void) {
    nofralloc
    b MBMotionStartEndSet
}
asm void _kerjmp_MBMotionLoopSet(void) {
    nofralloc
    b MBMotionLoopSet
}
asm void _kerjmp_MBMotionShapeSet(void) {
    nofralloc
    b MBMotionShapeSet
}
asm void _kerjmp_MBMotionShapeTimeGet(void) {
    nofralloc
    b MBMotionShapeTimeGet
}
asm void _kerjmp_MBMotionShapeTimeSet(void) {
    nofralloc
    b MBMotionShapeTimeSet
}
asm void _kerjmp_MBMotionShapeMaxTimeGet(void) {
    nofralloc
    b MBMotionShapeMaxTimeGet
}
asm void _kerjmp_MBMotionShapeSpeedGet(void) {
    nofralloc
    b MBMotionShapeSpeedGet
}
asm void _kerjmp_MBMotionShapeSpeedSet(void) {
    nofralloc
    b MBMotionShapeSpeedSet
}
asm void _kerjmp_MBMotionShapeEndCheck(void) {
    nofralloc
    b MBMotionShapeEndCheck
}
asm void _kerjmp_MBMotionShapeStartEndSet(void) {
    nofralloc
    b MBMotionShapeStartEndSet
}
asm void _kerjmp_MBMotionClusterSet(void) {
    nofralloc
    b MBMotionClusterSet
}
asm void _kerjmp_MBMotionClusterNoSet(void) {
    nofralloc
    b MBMotionClusterNoSet
}
asm void _kerjmp_MBMotionClusterAttrGet(void) {
    nofralloc
    b MBMotionClusterAttrGet
}
asm void _kerjmp_MBMotionClusterAttrSet(void) {
    nofralloc
    b MBMotionClusterAttrSet
}
asm void _kerjmp_MBMotionClusterAttrReset(void) {
    nofralloc
    b MBMotionClusterAttrReset
}
asm void _kerjmp_MBMotionClusterReset(void) {
    nofralloc
    b MBMotionClusterReset
}
asm void _kerjmp_MBMotionClusterSpeedGet(void) {
    nofralloc
    b MBMotionClusterSpeedGet
}
asm void _kerjmp_MBMotionClusterSpeedSet(void) {
    nofralloc
    b MBMotionClusterSpeedSet
}
asm void _kerjmp_MBMotionClusterTimeGet(void) {
    nofralloc
    b MBMotionClusterTimeGet
}
asm void _kerjmp_MBMotionClusterTimeSet(void) {
    nofralloc
    b MBMotionClusterTimeSet
}
asm void _kerjmp_MBMotionClusterMaxTimeGet(void) {
    nofralloc
    b MBMotionClusterMaxTimeGet
}
asm void _kerjmp_MBModelShadowSet(void) {
    nofralloc
    b MBModelShadowSet
}
asm void _kerjmp_MBModelShadowReset(void) {
    nofralloc
    b MBModelShadowReset
}
asm void _kerjmp_MBModelShadowMapSet(void) {
    nofralloc
    b MBModelShadowMapSet
}
asm void _kerjmp_MBModelShadowMapReset(void) {
    nofralloc
    b MBModelShadowMapReset
}
asm void _kerjmp_MBModelMasuHookSet(void) {
    nofralloc
    b MBModelMasuHookSet
}
asm void _kerjmp_MBModelMasuHookAttrSet(void) {
    nofralloc
    b MBModelMasuHookAttrSet
}
asm void _kerjmp_MBModelMasuHookAttrReset(void) {
    nofralloc
    b MBModelMasuHookAttrReset
}
asm void _kerjmp_MBModelStub0(void) {
    nofralloc
    b MBModelStub0
}
asm void _kerjmp_MBOpeningInit(void) {
    nofralloc
    b MBOpeningInit
}
asm void _kerjmp_MBOpeningEventExec(void) {
    nofralloc
    b MBOpeningEventExec
}
asm void _kerjmp_MBOpeningEventSingle(void) {
    nofralloc
    b MBOpeningEventSingle
}
asm void _kerjmp_MBOpeningEvent(void) {
    nofralloc
    b MBOpeningEvent
}
asm void _kerjmp_MBOpeningViewSet(void) {
    nofralloc
    b MBOpeningViewSet
}
asm void _kerjmp_MBOpeningNearFarSet(void) {
    nofralloc
    b MBOpeningNearFarSet
}
asm void _kerjmp_MBOpeningZoomGet(void) {
    nofralloc
    b MBOpeningZoomGet
}
asm void _kerjmp_MBOpeningRotGet(void) {
    nofralloc
    b MBOpeningRotGet
}
asm void _kerjmp_MBOpeningPosGet(void) {
    nofralloc
    b MBOpeningPosGet
}
asm void _kerjmp_MBOpeningHelpHookSet(void) {
    nofralloc
    b MBOpeningHelpHookSet
}
asm void _kerjmp_MBOpeningStarHookSet(void) {
    nofralloc
    b MBOpeningStarHookSet
}
asm void _kerjmp_MBOpeningGuideMdlIdGet(void) {
    nofralloc
    b MBOpeningGuideMdlIdGet
}
asm void _kerjmp_MBOpeningGuidePosRestore(void) {
    nofralloc
    b MBOpeningGuidePosRestore
}
asm void _kerjmp_MBOpeningCameraPosRestore(void) {
    nofralloc
    b MBOpeningCameraPosRestore
}
asm void _kerjmp_MBEffectInit(void) {
    nofralloc
    b MBEffectInit
}
asm void _kerjmp_MBEffectClose(void) {
    nofralloc
    b MBEffectClose
}
asm void _kerjmp_MBEffectCreate(void) {
    nofralloc
    b MBEffectCreate
}
asm void _kerjmp_MBEffectColorCreate(void) {
    nofralloc
    b MBEffectColorCreate
}
asm void _kerjmp_MBEffectKill(void) {
    nofralloc
    b MBEffectKill
}
asm void _kerjmp_MBEffectHookSet(void) {
    nofralloc
    b MBEffectHookSet
}
asm void _kerjmp_MBEffectAttrSet(void) {
    nofralloc
    b MBEffectAttrSet
}
asm void _kerjmp_MBEffectAttrReset(void) {
    nofralloc
    b MBEffectAttrReset
}
asm void _kerjmp_MBEffectDispSet2(void) {
    nofralloc
    b MBEffectDispSet2
}
asm void _kerjmp_MBEffectUnkTotalGet(void) {
    nofralloc
    b MBEffectUnkTotalGet
}
asm void _kerjmp_MBEffectLink(void) {
    nofralloc
    b MBEffectLink
}
asm void _kerjmp_MBEffectDispSet(void) {
    nofralloc
    b MBEffectDispSet
}
asm void _kerjmp_MBEffectManCreate(void) {
    nofralloc
    b MBEffectManCreate
}
asm void _kerjmp_MBEffectManKill(void) {
    nofralloc
    b MBEffectManKill
}
asm void _kerjmp_MBEffectManPosSet(void) {
    nofralloc
    b MBEffectManPosSet
}
asm void _kerjmp_MBEffectManVecSet(void) {
    nofralloc
    b MBEffectManVecSet
}
asm void _kerjmp_MBEffectManRotSet(void) {
    nofralloc
    b MBEffectManRotSet
}
asm void _kerjmp_MBEffectManAttrSet(void) {
    nofralloc
    b MBEffectManAttrSet
}
asm void _kerjmp_MBEffectManAttrReset(void) {
    nofralloc
    b MBEffectManAttrReset
}
asm void _kerjmp_MBEffectExBlendModeSet(void) {
    nofralloc
    b MBEffectExBlendModeSet
}
asm void _kerjmp_MBPauseInit(void) {
    nofralloc
    b MBPauseInit
}
asm void _kerjmp_MBPauseCreate(void) {
    nofralloc
    b MBPauseCreate
}
asm void _kerjmp_MBPauseStartCheck(void) {
    nofralloc
    b MBPauseStartCheck
}
asm void _kerjmp_MBPauseProcCheck(void) {
    nofralloc
    b MBPauseProcCheck
}
asm void _kerjmp_MBPauseDisableSet(void) {
    nofralloc
    b MBPauseDisableSet
}
asm void _kerjmp_MBPauseDisableGet(void) {
    nofralloc
    b MBPauseDisableGet
}
asm void _kerjmp_MBPauseHookPush(void) {
    nofralloc
    b MBPauseHookPush
}
asm void _kerjmp_MBPauseHookPop(void) {
    nofralloc
    b MBPauseHookPop
}
asm void _kerjmp_MBPauseSet(void) {
    nofralloc
    b MBPauseSet
}
asm void _kerjmp_MBPauseDispSet(void) {
    nofralloc
    b MBPauseDispSet
}
asm void _kerjmp_MBPauseDataDirGet(void) {
    nofralloc
    b MBPauseDataDirGet
}
asm void _kerjmp_MBPauseDataNumGet(void) {
    nofralloc
    b MBPauseDataNumGet
}
asm void _kerjmp_MBPlayerPlayerCheck(void) {
    nofralloc
    b MBPlayerPlayerCheck
}
asm void _kerjmp_MBPlayerStatusEffSet(void) {
    nofralloc
    b MBPlayerStatusEffSet
}
asm void _kerjmp_MBPlayerStatusEffGet(void) {
    nofralloc
    b MBPlayerStatusEffGet
}
asm void _kerjmp_MBPlayerStatusEffReset(void) {
    nofralloc
    b MBPlayerStatusEffReset
}
asm void _kerjmp_MBPlayerStatusEffCountGet(void) {
    nofralloc
    b MBPlayerStatusEffCountGet
}
asm void _kerjmp_MBPlayerStatusEffCountSet(void) {
    nofralloc
    b MBPlayerStatusEffCountSet
}
asm void _kerjmp_MBPlayerMetalSet(void) {
    nofralloc
    b MBPlayerMetalSet
}
asm void _kerjmp_MBPlayerEffectSet(void) {
    nofralloc
    b MBPlayerEffectSet
}
asm void _kerjmp_MBPlayerMetalColorSet(void) {
    nofralloc
    b MBPlayerMetalColorSet
}
asm void _kerjmp_MBPlayerBiriQSet(void) {
    nofralloc
    b MBPlayerBiriQSet
}
asm void _kerjmp_MBPlayerGhostSet(void) {
    nofralloc
    b MBPlayerGhostSet
}
asm void _kerjmp_MBPlayerInit(void) {
    nofralloc
    b MBPlayerInit
}
asm void _kerjmp_MBPlayerClose(void) {
    nofralloc
    b MBPlayerClose
}
asm void _kerjmp_MBTurnExec(void) {
    nofralloc
    b MBTurnExec
}
asm void _kerjmp_MBTutorialTurnExec(void) {
    nofralloc
    b MBTutorialTurnExec
}
asm void _kerjmp_MBPlayerSwap(void) {
    nofralloc
    b MBPlayerSwap
}
asm void _kerjmp_MBTeamSwap(void) {
    nofralloc
    b MBTeamSwap
}
asm void _kerjmp_MBPlayerNameMesGet(void) {
    nofralloc
    b MBPlayerNameMesGet
}
asm void _kerjmp_MBPlayerNameGet(void) {
    nofralloc
    b MBPlayerNameGet
}
asm void _kerjmp_MBPlayerTagNameMesGet(void) {
    nofralloc
    b MBPlayerTagNameMesGet
}
asm void _kerjmp_MBPlayerColorGet(void) {
    nofralloc
    b MBPlayerColorGet
}
asm void _kerjmp_MBPlayerAmbSet(void) {
    nofralloc
    b MBPlayerAmbSet
}
asm void _kerjmp_MBPlayerWorkGet(void) {
    nofralloc
    b MBPlayerWorkGet
}
asm void _kerjmp_MBPlayerAllComCheck(void) {
    nofralloc
    b MBPlayerAllComCheck
}
asm void _kerjmp_MBPlayerModelGet(void) {
    nofralloc
    b MBPlayerModelGet
}
asm void _kerjmp_MBPlayerModelIDGet(void) {
    nofralloc
    b MBPlayerModelIDGet
}
asm void _kerjmp_MBPlayerDispSet(void) {
    nofralloc
    b MBPlayerDispSet
}
asm void _kerjmp_MBPlayerDispGet(void) {
    nofralloc
    b MBPlayerDispGet
}
asm void _kerjmp_MBPlayerLayerSet(void) {
    nofralloc
    b MBPlayerLayerSet
}
asm void _kerjmp_MBPlayerCameraSet(void) {
    nofralloc
    b MBPlayerCameraSet
}
asm void _kerjmp_MBPlayerCullRadiusSet(void) {
    nofralloc
    b MBPlayerCullRadiusSet
}
asm void _kerjmp_MBPlayerStubValSet(void) {
    nofralloc
    b MBPlayerStubValSet
}
asm void _kerjmp_MBPlayerMtxSet(void) {
    nofralloc
    b MBPlayerMtxSet
}
asm void _kerjmp_MBPlayerMtxGet(void) {
    nofralloc
    b MBPlayerMtxGet
}
asm void _kerjmp_MBPlayerPosSet(void) {
    nofralloc
    b MBPlayerPosSet
}
asm void _kerjmp_MBPlayerPosSetV(void) {
    nofralloc
    b MBPlayerPosSetV
}
asm void _kerjmp_MBPlayerPosGet(void) {
    nofralloc
    b MBPlayerPosGet
}
asm void _kerjmp_MBPlayerRotSet(void) {
    nofralloc
    b MBPlayerRotSet
}
asm void _kerjmp_MBPlayerRotSetV(void) {
    nofralloc
    b MBPlayerRotSetV
}
asm void _kerjmp_MBPlayerRotGet(void) {
    nofralloc
    b MBPlayerRotGet
}
asm void _kerjmp_MBPlayerRotYSet(void) {
    nofralloc
    b MBPlayerRotYSet
}
asm void _kerjmp_MBPlayerRotYGet(void) {
    nofralloc
    b MBPlayerRotYGet
}
asm void _kerjmp_MBPlayerScaleSet(void) {
    nofralloc
    b MBPlayerScaleSet
}
asm void _kerjmp_MBPlayerScaleSetV(void) {
    nofralloc
    b MBPlayerScaleSetV
}
asm void _kerjmp_MBPlayerScaleGet(void) {
    nofralloc
    b MBPlayerScaleGet
}
asm void _kerjmp_MBPlayerCommonMotionCreate(void) {
    nofralloc
    b MBPlayerCommonMotionCreate
}
asm void _kerjmp_MBPlayerCommonMotionKill(void) {
    nofralloc
    b MBPlayerCommonMotionKill
}
asm void _kerjmp_MBPlayerCommonMotionClose(void) {
    nofralloc
    b MBPlayerCommonMotionClose
}
asm void _kerjmp_MBPlayerMotionBackupGet(void) {
    nofralloc
    b MBPlayerMotionBackupGet
}
asm void _kerjmp_MBPlayerMotionEndCheck(void) {
    nofralloc
    b MBPlayerMotionEndCheck
}
asm void _kerjmp_MBPlayerMotionEndCheckAll(void) {
    nofralloc
    b MBPlayerMotionEndCheckAll
}
asm void _kerjmp_MBPlayerMotionEndWait(void) {
    nofralloc
    b MBPlayerMotionEndWait
}
asm void _kerjmp_MBPlayerMotionMaxTimeGet(void) {
    nofralloc
    b MBPlayerMotionMaxTimeGet
}
asm void _kerjmp_MBPlayerMotionTimeGet(void) {
    nofralloc
    b MBPlayerMotionTimeGet
}
asm void _kerjmp_MBPlayerMotionSet(void) {
    nofralloc
    b MBPlayerMotionSet
}
asm void _kerjmp_MBPlayerMotionBackupSet(void) {
    nofralloc
    b MBPlayerMotionBackupSet
}
asm void _kerjmp_MBPlayerMotionVoiceOnSet(void) {
    nofralloc
    b MBPlayerMotionVoiceOnSet
}
asm void _kerjmp_MBPlayerMotionShiftSet(void) {
    nofralloc
    b MBPlayerMotionShiftSet
}
asm void _kerjmp_MBPlayerMotionCreate(void) {
    nofralloc
    b MBPlayerMotionCreate
}
asm void _kerjmp_MBPlayerMotionKill(void) {
    nofralloc
    b MBPlayerMotionKill
}
asm void _kerjmp_MBPlayerMotionSpeedSet(void) {
    nofralloc
    b MBPlayerMotionSpeedSet
}
asm void _kerjmp_MBPlayerMotionTimeSet(void) {
    nofralloc
    b MBPlayerMotionTimeSet
}
asm void _kerjmp_MBPlayerMotionStartEndSet(void) {
    nofralloc
    b MBPlayerMotionStartEndSet
}
asm void _kerjmp_MBPlayerModelAttrSet(void) {
    nofralloc
    b MBPlayerModelAttrSet
}
asm void _kerjmp_MBPlayerModelAttrReset(void) {
    nofralloc
    b MBPlayerModelAttrReset
}
asm void _kerjmp_MBPlayerMotIdleSet(void) {
    nofralloc
    b MBPlayerMotIdleSet
}
asm void _kerjmp_MBPlayerRotateStart(void) {
    nofralloc
    b MBPlayerRotateStart
}
asm void _kerjmp_MBPlayerRotateCheck(void) {
    nofralloc
    b MBPlayerRotateCheck
}
asm void _kerjmp_MBPlayerRotateCheckAll(void) {
    nofralloc
    b MBPlayerRotateCheckAll
}
asm void _kerjmp_MBPlayerRankGet(void) {
    nofralloc
    b MBPlayerRankGet
}
asm void _kerjmp_MBPlayerCapsuleUseGet(void) {
    nofralloc
    b MBPlayerCapsuleUseGet
}
asm void _kerjmp_MBPlayerCapsuleUseSet(void) {
    nofralloc
    b MBPlayerCapsuleUseSet
}
asm void _kerjmp_MBPlayerCapsuleRemove(void) {
    nofralloc
    b MBPlayerCapsuleRemove
}
asm void _kerjmp_MBPlayerCapsuleFind(void) {
    nofralloc
    b MBPlayerCapsuleFind
}
asm void _kerjmp_MBPlayerCapsuleAdd(void) {
    nofralloc
    b MBPlayerCapsuleAdd
}
asm void _kerjmp_MBPlayerCapsuleNumGet(void) {
    nofralloc
    b MBPlayerCapsuleNumGet
}
asm void _kerjmp_MBPlayerCapsuleGet(void) {
    nofralloc
    b MBPlayerCapsuleGet
}
asm void _kerjmp_MBPlayerCapsuleMaxGet(void) {
    nofralloc
    b MBPlayerCapsuleMaxGet
}
asm void _kerjmp_MBPlayerCapsuleRemoveAll(void) {
    nofralloc
    b MBPlayerCapsuleRemoveAll
}
asm void _kerjmp_MBPlayerCoinAdd(void) {
    nofralloc
    b MBPlayerCoinAdd
}
asm void _kerjmp_MBPlayerCoinSet(void) {
    nofralloc
    b MBPlayerCoinSet
}
asm void _kerjmp_MBPlayerCoinGet(void) {
    nofralloc
    b MBPlayerCoinGet
}
asm void _kerjmp_MBPlayerMaxCoinGet(void) {
    nofralloc
    b MBPlayerMaxCoinGet
}
asm void _kerjmp_MBPlayerStarAdd(void) {
    nofralloc
    b MBPlayerStarAdd
}
asm void _kerjmp_MBPlayerStarSet(void) {
    nofralloc
    b MBPlayerStarSet
}
asm void _kerjmp_MBPlayerStarGet(void) {
    nofralloc
    b MBPlayerStarGet
}
asm void _kerjmp_MBPlayerGrpFind(void) {
    nofralloc
    b MBPlayerGrpFind
}
asm void _kerjmp_MBPlayerGrpFindOther(void) {
    nofralloc
    b MBPlayerGrpFindOther
}
asm void _kerjmp_MBPlayerGrpCoinSet(void) {
    nofralloc
    b MBPlayerGrpCoinSet
}
asm void _kerjmp_MBPlayerGrpCoinGet(void) {
    nofralloc
    b MBPlayerGrpCoinGet
}
asm void _kerjmp_MBPlayerGrpStarSet(void) {
    nofralloc
    b MBPlayerGrpStarSet
}
asm void _kerjmp_MBPlayerGrpStarGet(void) {
    nofralloc
    b MBPlayerGrpStarGet
}
asm void _kerjmp_MBPlayerGrpRankGet(void) {
    nofralloc
    b MBPlayerGrpRankGet
}
asm void _kerjmp_MBPlayerGrpFindPlayer(void) {
    nofralloc
    b MBPlayerGrpFindPlayer
}
asm void _kerjmp_MBPlayerGrpCapsuleGet(void) {
    nofralloc
    b MBPlayerGrpCapsuleGet
}
asm void _kerjmp_MBPlayerGrpCapsuleNumGet(void) {
    nofralloc
    b MBPlayerGrpCapsuleNumGet
}
asm void _kerjmp_MBPlayerGrpFindOpp(void) {
    nofralloc
    b MBPlayerGrpFindOpp
}
asm void _kerjmp_MBPlayerGrpGetSafe(void) {
    nofralloc
    b MBPlayerGrpGetSafe
}
asm void _kerjmp_MBPlayerGrpCheckSame(void) {
    nofralloc
    b MBPlayerGrpCheckSame
}
asm void _kerjmp_MBPlayerWalkSpeedGet(void) {
    nofralloc
    b MBPlayerWalkSpeedGet
}
asm void _kerjmp_MBPlayerWalkExec(void) {
    nofralloc
    b MBPlayerWalkExec
}
asm void _kerjmp_MBPlayerWalkMain(void) {
    nofralloc
    b MBPlayerWalkMain
}
asm void _kerjmp_MBWalkNumCreateColor(void) {
    nofralloc
    b MBWalkNumCreateColor
}
asm void _kerjmp_MBWalkNumCreate(void) {
    nofralloc
    b MBWalkNumCreate
}
asm void _kerjmp_MBWalkNumKill(void) {
    nofralloc
    b MBWalkNumKill
}
asm void _kerjmp_MBWalkNumDispSet(void) {
    nofralloc
    b MBWalkNumDispSet
}
asm void _kerjmp_MBPlayerMasuWalkTo(void) {
    nofralloc
    b MBPlayerMasuWalkTo
}
asm void _kerjmp_MBPlayerMasuWalk(void) {
    nofralloc
    b MBPlayerMasuWalk
}
asm void _kerjmp_MBPlayerMasuWalkPos(void) {
    nofralloc
    b MBPlayerMasuWalkPos
}
asm void _kerjmp_MBPlayerMasuWalkSpeed(void) {
    nofralloc
    b MBPlayerMasuWalkSpeed
}
asm void _kerjmp_MBPlayerPosFixSnapSetAll(void) {
    nofralloc
    b MBPlayerPosFixSnapSetAll
}
asm void _kerjmp_MBPlayerPosFix(void) {
    nofralloc
    b MBPlayerPosFix
}
asm void _kerjmp_MBPlayerPosFix2(void) {
    nofralloc
    b MBPlayerPosFix2
}
asm void _kerjmp_MBPlayerCornerSet(void) {
    nofralloc
    b MBPlayerCornerSet
}
asm void _kerjmp_MBPlayerPosFixCorner(void) {
    nofralloc
    b MBPlayerPosFixCorner
}
asm void _kerjmp_MBPlayerPosFixAll(void) {
    nofralloc
    b MBPlayerPosFixAll
}
asm void _kerjmp_MBPlayerPosFixSnapSet(void) {
    nofralloc
    b MBPlayerPosFixSnapSet
}
asm void _kerjmp_MBPlayerPosFixSnapGet(void) {
    nofralloc
    b MBPlayerPosFixSnapGet
}
asm void _kerjmp_MBPlayerPosFixUnkFlagSet(void) {
    nofralloc
    b MBPlayerPosFixUnkFlagSet
}
asm void _kerjmp_MBPlayerPosFixCheck(void) {
    nofralloc
    b MBPlayerPosFixCheck
}
asm void _kerjmp_MBPlayerBestPathGet(void) {
    nofralloc
    b MBPlayerBestPathGet
}
asm void _kerjmp_MBPlayerPosReset(void) {
    nofralloc
    b MBPlayerPosReset
}
asm void _kerjmp_MBPlayerPosResetAll(void) {
    nofralloc
    b MBPlayerPosResetAll
}
asm void _kerjmp_MBPlayerMasuCornerSet(void) {
    nofralloc
    b MBPlayerMasuCornerSet
}
asm void _kerjmp_MBPlayerMasuCornerGet(void) {
    nofralloc
    b MBPlayerMasuCornerGet
}
asm void _kerjmp_MBPlayerSaiMotExec(void) {
    nofralloc
    b MBPlayerSaiMotExec
}
asm void _kerjmp_MBPlayerKettouCheck(void) {
    nofralloc
    b MBPlayerKettouCheck
}
asm void _kerjmp_MBPlayerBlackoutSet(void) {
    nofralloc
    b MBPlayerBlackoutSet
}
asm void _kerjmp_MBPlayerBlackoutGet(void) {
    nofralloc
    b MBPlayerBlackoutGet
}
asm void _kerjmp_MBPlayerWinLoseVoicePlay(void) {
    nofralloc
    b MBPlayerWinLoseVoicePlay
}
asm void _kerjmp_MBPlayerVoicePanPlay(void) {
    nofralloc
    b MBPlayerVoicePanPlay
}
asm void _kerjmp_MBPlayerSePlay(void) {
    nofralloc
    b MBPlayerSePlay
}
asm void _kerjmp_MBPlayerPreTurnHookSet(void) {
    nofralloc
    b MBPlayerPreTurnHookSet
}
asm void _kerjmp_MBPlayerPostTurnHookSet(void) {
    nofralloc
    b MBPlayerPostTurnHookSet
}
asm void _kerjmp_MBPlayerWalkHookSet(void) {
    nofralloc
    b MBPlayerWalkHookSet
}
asm void _kerjmp_MBPlayerSaiTypeGet(void) {
    nofralloc
    b MBPlayerSaiTypeGet
}
asm void _kerjmp_MBPlayerEarlyTurnHookSet(void) {
    nofralloc
    b MBPlayerEarlyTurnHookSet
}
asm void _kerjmp_MBPlayerLateTurnHookSet(void) {
    nofralloc
    b MBPlayerLateTurnHookSet
}
asm void _kerjmp_MBMasuBlueEvent(void) {
    nofralloc
    b MBMasuBlueEvent
}
asm void _kerjmp_MBMasuRedEvent(void) {
    nofralloc
    b MBMasuRedEvent
}
asm void _kerjmp_MBMasuCapsuleCoinEvent(void) {
    nofralloc
    b MBMasuCapsuleCoinEvent
}
asm void _kerjmp_MBPlayerMoveFlagCheck(void) {
    nofralloc
    b MBPlayerMoveFlagCheck
}
asm void _kerjmp_MBPlayerTeamWalkStart(void) {
    nofralloc
    b MBPlayerTeamWalkStart
}
asm void _kerjmp_MBPlayerMoveCheck(void) {
    nofralloc
    b MBPlayerMoveCheck
}
asm void _kerjmp_MBPlayerTeamMoveWait(void) {
    nofralloc
    b MBPlayerTeamMoveWait
}
asm void _kerjmp_MBPlayerTeamWalkWait(void) {
    nofralloc
    b MBPlayerTeamWalkWait
}
asm void _kerjmp_MBPlayerStopWait(void) {
    nofralloc
    b MBPlayerStopWait
}
asm void _kerjmp_MBPlayerTeamWalkStepGet(void) {
    nofralloc
    b MBPlayerTeamWalkStepGet
}
asm void _kerjmp_MBPlayerFlagSet(void) {
    nofralloc
    b MBPlayerFlagSet
}
asm void _kerjmp_MBPlayerFlagReset(void) {
    nofralloc
    b MBPlayerFlagReset
}
asm void _kerjmp_MBPlayerFlagGet(void) {
    nofralloc
    b MBPlayerFlagGet
}
asm void _kerjmp_MBPlayerNoWalkSet(void) {
    nofralloc
    b MBPlayerNoWalkSet
}
asm void _kerjmp_MBPlayerNoWalkGet(void) {
    nofralloc
    b MBPlayerNoWalkGet
}
asm void _kerjmp_MBPlayerPosFixPosGet(void) {
    nofralloc
    b MBPlayerPosFixPosGet
}
asm void _kerjmp_MBPlayerMoveFlagTeamCheck(void) {
    nofralloc
    b MBPlayerMoveFlagTeamCheck
}
asm void _kerjmp_MBPlayerMoveFlagCheck2(void) {
    nofralloc
    b MBPlayerMoveFlagCheck2
}
asm void _kerjmp_MBPlayerMoveFlagTeamCheck2(void) {
    nofralloc
    b MBPlayerMoveFlagTeamCheck2
}
asm void _kerjmp_MBPlayerGrpPlayerGet(void) {
    nofralloc
    b MBPlayerGrpPlayerGet
}
asm void _kerjmp_MBPlayerGrpPlayerGetOther(void) {
    nofralloc
    b MBPlayerGrpPlayerGetOther
}
asm void _kerjmp_MBPlayerOrderReset(void) {
    nofralloc
    b MBPlayerOrderReset
}
asm void _kerjmp_MBPlayerOrderReturnReset(void) {
    nofralloc
    b MBPlayerOrderReturnReset
}
asm void _kerjmp_MBPlayerOtherGet(void) {
    nofralloc
    b MBPlayerOtherGet
}
asm void _kerjmp_MBPlayerCmdProcCreate(void) {
    nofralloc
    b MBPlayerCmdProcCreate
}
asm void _kerjmp_MBPlayerCmdEnd(void) {
    nofralloc
    b MBPlayerCmdEnd
}
asm void _kerjmp_MBPlayerCmdProcStart(void) {
    nofralloc
    b MBPlayerCmdProcStart
}
asm void _kerjmp_MBPlayerCmdProcWait(void) {
    nofralloc
    b MBPlayerCmdProcWait
}
asm void _kerjmp_MBPlayerCmdMasuGet(void) {
    nofralloc
    b MBPlayerCmdMasuGet
}
asm void _kerjmp_MBPlayerCmdWaitPush(void) {
    nofralloc
    b MBPlayerCmdWaitPush
}
asm void _kerjmp_MBPlayerCmdAngleSetPush(void) {
    nofralloc
    b MBPlayerCmdAngleSetPush
}
asm void _kerjmp_MBPlayerCmdMotSetPush(void) {
    nofralloc
    b MBPlayerCmdMotSetPush
}
asm void _kerjmp_MBPlayerCmdMoveToPush(void) {
    nofralloc
    b MBPlayerCmdMoveToPush
}
asm void _kerjmp_MBPlayerCmdMoveToVPush(void) {
    nofralloc
    b MBPlayerCmdMoveToVPush
}
asm void _kerjmp_MBPlayerCmdMoveOfsPush(void) {
    nofralloc
    b MBPlayerCmdMoveOfsPush
}
asm void _kerjmp_MBPlayerCmdMoveOfsVPush(void) {
    nofralloc
    b MBPlayerCmdMoveOfsVPush
}
asm void _kerjmp_MBPlayerCmdMoveToObjPush(void) {
    nofralloc
    b MBPlayerCmdMoveToObjPush
}
asm void _kerjmp_MBPlayerCmdMasuJumpPush(void) {
    nofralloc
    b MBPlayerCmdMasuJumpPush
}
asm void _kerjmp_MBPlayerCmdMasuFlagJumpPush(void) {
    nofralloc
    b MBPlayerCmdMasuFlagJumpPush
}
asm void _kerjmp_MBPlayerCmdCallPush(void) {
    nofralloc
    b MBPlayerCmdCallPush
}
asm void _kerjmp_MBPlayerCmdSkipPush(void) {
    nofralloc
    b MBPlayerCmdSkipPush
}
asm void _kerjmp_MBPlayerCmdLoopPush(void) {
    nofralloc
    b MBPlayerCmdLoopPush
}
asm void _kerjmp_MBSingleCreate(void) {
    nofralloc
    b MBSingleCreate
}
asm void _kerjmp_MBSingleKill(void) {
    nofralloc
    b MBSingleKill
}
asm void _kerjmp_MBSingleConfigSet(void) {
    nofralloc
    b MBSingleConfigSet
}
asm void _kerjmp_MBSingleWin(void) {
    nofralloc
    b MBSingleWin
}
asm void _kerjmp_MBSingleStop(void) {
    nofralloc
    b MBSingleStop
}
asm void _kerjmp_MBSingleQuit(void) {
    nofralloc
    b MBSingleQuit
}
asm void _kerjmp_MBBonusBlockInit(void) {
    nofralloc
    b MBBonusBlockInit
}
asm void _kerjmp_MBBonusBlockEvent(void) {
    nofralloc
    b MBBonusBlockEvent
}
asm void _kerjmp_MBBonusBlockFadeSet(void) {
    nofralloc
    b MBBonusBlockFadeSet
}
asm void _kerjmp_MBBonusBlockDispSet(void) {
    nofralloc
    b MBBonusBlockDispSet
}
asm void _kerjmp_MBMusPlay(void) {
    nofralloc
    b MBMusPlay
}
asm void _kerjmp_MBMusFadeOut(void) {
    nofralloc
    b MBMusFadeOut
}
asm void _kerjmp_MBMusFadeOutSpeed(void) {
    nofralloc
    b MBMusFadeOutSpeed
}
asm void _kerjmp_MBMusStub(void) {
    nofralloc
    b MBMusStub
}
asm void _kerjmp_MBMusParamSet(void) {
    nofralloc
    b MBMusParamSet
}
asm void _kerjmp_MBMusPauseFadeOut(void) {
    nofralloc
    b MBMusPauseFadeOut
}
asm void _kerjmp_MBMusStatGet(void) {
    nofralloc
    b MBMusStatGet
}
asm void _kerjmp_MBMusChanGet(void) {
    nofralloc
    b MBMusChanGet
}
asm void _kerjmp_MBAudClose(void) {
    nofralloc
    b MBAudClose
}
asm void _kerjmp_MBAudInit(void) {
    nofralloc
    b MBAudInit
}
asm void _kerjmp_MBAudStub1(void) {
    nofralloc
    b MBAudStub1
}
asm void _kerjmp_MBAudStub2(void) {
    nofralloc
    b MBAudStub2
}
asm void _kerjmp_MBAudFXObjPause(void) {
    nofralloc
    b MBAudFXObjPause
}
asm void _kerjmp_MBMusBoardPlay(void) {
    nofralloc
    b MBMusBoardPlay
}
asm void _kerjmp_MBMusCheck(void) {
    nofralloc
    b MBMusCheck
}
asm void _kerjmp_MBMusEndCheck(void) {
    nofralloc
    b MBMusEndCheck
}
asm void _kerjmp_MBMusStopCheck(void) {
    nofralloc
    b MBMusStopCheck
}
asm void _kerjmp_MBMusFadeCheck(void) {
    nofralloc
    b MBMusFadeCheck
}
asm void _kerjmp_MBMusPauseSet(void) {
    nofralloc
    b MBMusPauseSet
}
asm void _kerjmp_MBMusJinglePlay(void) {
    nofralloc
    b MBMusJinglePlay
}
asm void _kerjmp_MBMusJingleWait(void) {
    nofralloc
    b MBMusJingleWait
}
asm void _kerjmp_MBMusJingleStatGet(void) {
    nofralloc
    b MBMusJingleStatGet
}
asm void _kerjmp_MBAudFXObjPlay(void) {
    nofralloc
    b MBAudFXObjPlay
}
asm void _kerjmp_MBAudFXObjEmitterPlay(void) {
    nofralloc
    b MBAudFXObjEmitterPlay
}
asm void _kerjmp_MBAudFXObjCreate(void) {
    nofralloc
    b MBAudFXObjCreate
}
asm void _kerjmp_MBAudFXObjVolSet(void) {
    nofralloc
    b MBAudFXObjVolSet
}
asm void _kerjmp_MBAudFXObjPanning(void) {
    nofralloc
    b MBAudFXObjPanning
}
asm void _kerjmp_MBAudFXObjKill(void) {
    nofralloc
    b MBAudFXObjKill
}
asm void _kerjmp_MBAudFXObjClose(void) {
    nofralloc
    b MBAudFXObjClose
}
asm void _kerjmp_MBAudFXObjEmitterSet(void) {
    nofralloc
    b MBAudFXObjEmitterSet
}
asm void _kerjmp_MBAudFXObjEmitterCreate(void) {
    nofralloc
    b MBAudFXObjEmitterCreate
}
asm void _kerjmp_MBAudFXObjEmitterUpdate(void) {
    nofralloc
    b MBAudFXObjEmitterUpdate
}
asm void _kerjmp_MBAudFXObjRefSet(void) {
    nofralloc
    b MBAudFXObjRefSet
}
asm void _kerjmp_MBAudFXObjRepeatSet(void) {
    nofralloc
    b MBAudFXObjRepeatSet
}
asm void _kerjmp_MBAudFXPlay(void) {
    nofralloc
    b MBAudFXPlay
}
asm void _kerjmp_MBAudFXStop(void) {
    nofralloc
    b MBAudFXStop
}
asm void _kerjmp_MBAudFXStopAll(void) {
    nofralloc
    b MBAudFXStopAll
}
asm void _kerjmp_MBAudFXPosPlay(void) {
    nofralloc
    b MBAudFXPosPlay
}
asm void _kerjmp_MBAudFXPosPanGet(void) {
    nofralloc
    b MBAudFXPosPanGet
}
asm void _kerjmp_MBAudFXPosPanVolGet(void) {
    nofralloc
    b MBAudFXPosPanVolGet
}
asm void _kerjmp_MBAudFXEmitterPlay(void) {
    nofralloc
    b MBAudFXEmitterPlay
}
asm void _kerjmp_MBAudFXVolSet(void) {
    nofralloc
    b MBAudFXVolSet
}
asm void _kerjmp_MBAudFXPanning(void) {
    nofralloc
    b MBAudFXPanning
}
asm void _kerjmp_MBAudFXPosPanning(void) {
    nofralloc
    b MBAudFXPosPanning
}
asm void _kerjmp_MBAudFXDelaySet(void) {
    nofralloc
    b MBAudFXDelaySet
}
asm void _kerjmp_MBAudGuidePlay(void) {
    nofralloc
    b MBAudGuidePlay
}
asm void _kerjmp_MBMusBoardFadeOut(void) {
    nofralloc
    b MBMusBoardFadeOut
}
asm void _kerjmp_MBMusBoardFadeCheck(void) {
    nofralloc
    b MBMusBoardFadeCheck
}
asm void _kerjmp_MBMasuStarExec(void) {
    nofralloc
    b MBMasuStarExec
}
asm void _kerjmp_MBStarGetEvent(void) {
    nofralloc
    b MBStarGetEvent
}
asm void _kerjmp_MBStarGetPosEvent(void) {
    nofralloc
    b MBStarGetPosEvent
}
asm void _kerjmp_MBStarMapViewForceEvent(void) {
    nofralloc
    b MBStarMapViewForceEvent
}
asm void _kerjmp_MBStarMapViewNextEvent(void) {
    nofralloc
    b MBStarMapViewNextEvent
}
asm void _kerjmp_MBStarInit(void) {
    nofralloc
    b MBStarInit
}
asm void _kerjmp_MBStarClose(void) {
    nofralloc
    b MBStarClose
}
asm void _kerjmp_MBStarStub(void) {
    nofralloc
    b MBStarStub
}
asm void _kerjmp_MBStarNumSet(void) {
    nofralloc
    b MBStarNumSet
}
asm void _kerjmp_MBStarNumGet(void) {
    nofralloc
    b MBStarNumGet
}
asm void _kerjmp_MBStarFlagInit(void) {
    nofralloc
    b MBStarFlagInit
}
asm void _kerjmp_MBStarFlagSet(void) {
    nofralloc
    b MBStarFlagSet
}
asm void _kerjmp_MBStarFlagReset(void) {
    nofralloc
    b MBStarFlagReset
}
asm void _kerjmp_MBStarFlagGet(void) {
    nofralloc
    b MBStarFlagGet
}
asm void _kerjmp_MBStarNextNoSet(void) {
    nofralloc
    b MBStarNextNoSet
}
asm void _kerjmp_MBStarNoSet(void) {
    nofralloc
    b MBStarNoSet
}
asm void _kerjmp_MBStarNoRandGet(void) {
    nofralloc
    b MBStarNoRandGet
}
asm void _kerjmp_fn_80185378(void) {
    nofralloc
    b fn_80185378
}
asm void _kerjmp_MBStarMasuDispSet(void) {
    nofralloc
    b MBStarMasuDispSet
}
asm void _kerjmp_MBStarDispSetAll(void) {
    nofralloc
    b MBStarDispSetAll
}
asm void _kerjmp_MBStarObjModelDispSetAll(void) {
    nofralloc
    b MBStarObjModelDispSetAll
}
asm void _kerjmp_MBStarMasuNextSet(void) {
    nofralloc
    b MBStarMasuNextSet
}
asm void _kerjmp_MBStarObjReset(void) {
    nofralloc
    b MBStarObjReset
}
asm void _kerjmp_MBStarGetExec(void) {
    nofralloc
    b MBStarGetExec
}
asm void _kerjmp_MBStarGetTeamExec(void) {
    nofralloc
    b MBStarGetTeamExec
}
asm void _kerjmp_MBStarMoveHookSet(void) {
    nofralloc
    b MBStarMoveHookSet
}
asm void _kerjmp_MBStarMasuFuncSet(void) {
    nofralloc
    b MBStarMasuFuncSet
}
asm void _kerjmp_MBStarAddNumSet(void) {
    nofralloc
    b MBStarAddNumSet
}
asm void _kerjmp_MBStarObjCreate(void) {
    nofralloc
    b MBStarObjCreate
}
asm void _kerjmp_MBStarObjPosSet(void) {
    nofralloc
    b MBStarObjPosSet
}
asm void _kerjmp_MBStarObjRotSet(void) {
    nofralloc
    b MBStarObjRotSet
}
asm void _kerjmp_MBStarObjScaleSet(void) {
    nofralloc
    b MBStarObjScaleSet
}
asm void _kerjmp_MBStarObjPosSetV(void) {
    nofralloc
    b MBStarObjPosSetV
}
asm void _kerjmp_MBStarObjRotSetV(void) {
    nofralloc
    b MBStarObjRotSetV
}
asm void _kerjmp_MBStarObjScaleSetV(void) {
    nofralloc
    b MBStarObjScaleSetV
}
asm void _kerjmp_MBStarObjPosGet(void) {
    nofralloc
    b MBStarObjPosGet
}
asm void _kerjmp_MBStarObjRotGet(void) {
    nofralloc
    b MBStarObjRotGet
}
asm void _kerjmp_MBStarObjScaleGet(void) {
    nofralloc
    b MBStarObjScaleGet
}
asm void _kerjmp_MBStarObjDispSet(void) {
    nofralloc
    b MBStarObjDispSet
}
asm void _kerjmp_MBStarObjDispFlagSet(void) {
    nofralloc
    b MBStarObjDispFlagSet
}
asm void _kerjmp_MBStarObjKill(void) {
    nofralloc
    b MBStarObjKill
}
asm void _kerjmp_MBStarIdDispSetAll(void) {
    nofralloc
    b MBStarIdDispSetAll
}
asm void _kerjmp_MBStarIdDispSet(void) {
    nofralloc
    b MBStarIdDispSet
}
asm void _kerjmp_MBStarIdFind(void) {
    nofralloc
    b MBStarIdFind
}
asm void _kerjmp_MBZtarObjInit(void) {
    nofralloc
    b MBZtarObjInit
}
asm void _kerjmp_MBZtarObjClose(void) {
    nofralloc
    b MBZtarObjClose
}
asm void _kerjmp_MBZtarMasuNextSet(void) {
    nofralloc
    b MBZtarMasuNextSet
}
asm void _kerjmp_MBZtarGetEvent(void) {
    nofralloc
    b MBZtarGetEvent
}
asm void _kerjmp_MBZtarGetMainEvent(void) {
    nofralloc
    b MBZtarGetMainEvent
}
asm void _kerjmp_MBZtarObjCreate(void) {
    nofralloc
    b MBZtarObjCreate
}
asm void _kerjmp_MBZtarObjPosSet(void) {
    nofralloc
    b MBZtarObjPosSet
}
asm void _kerjmp_MBZtarObjRotSet(void) {
    nofralloc
    b MBZtarObjRotSet
}
asm void _kerjmp_MBZtarObjScaleSet(void) {
    nofralloc
    b MBZtarObjScaleSet
}
asm void _kerjmp_MBZtarObjPosSetV(void) {
    nofralloc
    b MBZtarObjPosSetV
}
asm void _kerjmp_MBZtarObjRotSetV(void) {
    nofralloc
    b MBZtarObjRotSetV
}
asm void _kerjmp_MBZtarObjScaleSetV(void) {
    nofralloc
    b MBZtarObjScaleSetV
}
asm void _kerjmp_MBZtarObjPosGet(void) {
    nofralloc
    b MBZtarObjPosGet
}
asm void _kerjmp_MBZtarObjRotGet(void) {
    nofralloc
    b MBZtarObjRotGet
}
asm void _kerjmp_MBZtarObjScaleGet(void) {
    nofralloc
    b MBZtarObjScaleGet
}
asm void _kerjmp_MBZtarObjDispSet(void) {
    nofralloc
    b MBZtarObjDispSet
}
asm void _kerjmp_MBZtarObjDispFlagSet(void) {
    nofralloc
    b MBZtarObjDispFlagSet
}
asm void _kerjmp_MBZtarObjKill(void) {
    nofralloc
    b MBZtarObjKill
}
asm void _kerjmp_MBStarMapViewEvent(void) {
    nofralloc
    b MBStarMapViewEvent
}
asm void _kerjmp_MBStatusInit(void) {
    nofralloc
    b MBStatusInit
}
asm void _kerjmp_MBStatusClose(void) {
    nofralloc
    b MBStatusClose
}
asm void _kerjmp_MBStatusReset(void) {
    nofralloc
    b MBStatusReset
}
asm void _kerjmp_MBStatusDispGet(void) {
    nofralloc
    b MBStatusDispGet
}
asm void _kerjmp_MBStatusDispSet(void) {
    nofralloc
    b MBStatusDispSet
}
asm void _kerjmp_MBStatusDispFocusSet(void) {
    nofralloc
    b MBStatusDispFocusSet
}
asm void _kerjmp_MBStatusDispSetAll(void) {
    nofralloc
    b MBStatusDispSetAll
}
asm void _kerjmp_MBStatusDispForceSet(void) {
    nofralloc
    b MBStatusDispForceSet
}
asm void _kerjmp_MBStatusDispForceSetAll(void) {
    nofralloc
    b MBStatusDispForceSetAll
}
asm void _kerjmp_MBStatusMoveCheck(void) {
    nofralloc
    b MBStatusMoveCheck
}
asm void _kerjmp_MBStatusOffCheckAll(void) {
    nofralloc
    b MBStatusOffCheckAll
}
asm void _kerjmp_MBSprCreate(void) {
    nofralloc
    b MBSprCreate
}
asm void _kerjmp_MBStatusPosGet(void) {
    nofralloc
    b MBStatusPosGet
}
asm void _kerjmp_MBStatusNoPosGet(void) {
    nofralloc
    b MBStatusNoPosGet
}
asm void _kerjmp_MBStatusCapsuleDispSet(void) {
    nofralloc
    b MBStatusCapsuleDispSet
}
asm void _kerjmp_MBStatusIconSet(void) {
    nofralloc
    b MBStatusIconSet
}
asm void _kerjmp_MBSprNumSet(void) {
    nofralloc
    b MBSprNumSet
}
asm void _kerjmp_MBStatusMoveTo(void) {
    nofralloc
    b MBStatusMoveTo
}
asm void _kerjmp_MBStatusMoveSet(void) {
    nofralloc
    b MBStatusMoveSet
}
asm void _kerjmp_MBStatusPosOnGet(void) {
    nofralloc
    b MBStatusPosOnGet
}
asm void _kerjmp_MBStatusPosOffGet(void) {
    nofralloc
    b MBStatusPosOffGet
}
asm void _kerjmp_MBStatusRainbowSet(void) {
    nofralloc
    b MBStatusRainbowSet
}
asm void _kerjmp_MBStatusColorSet(void) {
    nofralloc
    b MBStatusColorSet
}
asm void _kerjmp_MBStatusColorAllSet(void) {
    nofralloc
    b MBStatusColorAllSet
}
asm void _kerjmp_MBStatusColorGet(void) {
    nofralloc
    b MBStatusColorGet
}
asm void _kerjmp_MBStatusLayoutSet(void) {
    nofralloc
    b MBStatusLayoutSet
}
asm void _kerjmp_MBStatusCapsuleFocusSet(void) {
    nofralloc
    b MBStatusCapsuleFocusSet
}
asm void _kerjmp_MBStatusNoGet(void) {
    nofralloc
    b MBStatusNoGet
}
asm void _kerjmp_MBStatusNoMoveSet(void) {
    nofralloc
    b MBStatusNoMoveSet
}
asm void _kerjmp_MBStatusDispBackup(void) {
    nofralloc
    b MBStatusDispBackup
}
asm void _kerjmp_MBStatusDispRestoreForce(void) {
    nofralloc
    b MBStatusDispRestoreForce
}
asm void _kerjmp_MBStatusDispRestore(void) {
    nofralloc
    b MBStatusDispRestore
}
asm void _kerjmp_MBStatusCharSwap(void) {
    nofralloc
    b MBStatusCharSwap
}
asm void _kerjmp_MBStatusFileGet(void) {
    nofralloc
    b MBStatusFileGet
}
asm void _kerjmp_MBStatusAnimGet(void) {
    nofralloc
    b MBStatusAnimGet
}
asm void _kerjmp_MBStatusBankGet(void) {
    nofralloc
    b MBStatusBankGet
}
asm void _kerjmp_MBStatusSprPriGet(void) {
    nofralloc
    b MBStatusSprPriGet
}
asm void _kerjmp_MBStatusSprPosGet(void) {
    nofralloc
    b MBStatusSprPosGet
}
asm void _kerjmp_MBStarLightSet(void) {
    nofralloc
    b MBStarLightSet
}
asm void _kerjmp_MBModelFadeCreate(void) {
    nofralloc
    b MBModelFadeCreate
}
asm void _kerjmp_MBModelFadeKill(void) {
    nofralloc
    b MBModelFadeKill
}
asm void _kerjmp_MBModelFadeTexRotSet(void) {
    nofralloc
    b MBModelFadeTexRotSet
}
asm void _kerjmp_MBModelFadeTexColorSet(void) {
    nofralloc
    b MBModelFadeTexColorSet
}
asm void _kerjmp_MBModelMetalCreate(void) {
    nofralloc
    b MBModelMetalCreate
}
asm void _kerjmp_MBModelMetalKill(void) {
    nofralloc
    b MBModelMetalKill
}
asm void _kerjmp_MBModelMetalTPLvlSet(void) {
    nofralloc
    b MBModelMetalTPLvlSet
}
asm void _kerjmp_MBModelMetalColorSet(void) {
    nofralloc
    b MBModelMetalColorSet
}
asm void _kerjmp_MBModelBiriQCreate(void) {
    nofralloc
    b MBModelBiriQCreate
}
asm void _kerjmp_MBModelBiriQKill(void) {
    nofralloc
    b MBModelBiriQKill
}
asm void _kerjmp_MBModelBiriQColorSet(void) {
    nofralloc
    b MBModelBiriQColorSet
}
asm void _kerjmp_MBModelGhostFbCopySizeGet(void) {
    nofralloc
    b MBModelGhostFbCopySizeGet
}
asm void _kerjmp_MBModelGhostCreate(void) {
    nofralloc
    b MBModelGhostCreate
}
asm void _kerjmp_MBModelGhostKill(void) {
    nofralloc
    b MBModelGhostKill
}
asm void _kerjmp_MBModelGhostTPLvlSet(void) {
    nofralloc
    b MBModelGhostTPLvlSet
}
asm void _kerjmp_MBModelGhostColorSet(void) {
    nofralloc
    b MBModelGhostColorSet
}
asm void _kerjmp_MBTutorialInit(void) {
    nofralloc
    b MBTutorialInit
}
asm void _kerjmp_MBTutorialCreate(void) {
    nofralloc
    b MBTutorialCreate
}
asm void _kerjmp_MBTutorialExitReqGet(void) {
    nofralloc
    b MBTutorialExitReqGet
}
asm void _kerjmp_MBTutorialExitSet(void) {
    nofralloc
    b MBTutorialExitSet
}
asm void _kerjmp_MBTutorialExitOnSet(void) {
    nofralloc
    b MBTutorialExitOnSet
}
asm void _kerjmp_MBTutorialCall(void) {
    nofralloc
    b MBTutorialCall
}
asm void _kerjmp_MBTutorialMainFuncSet(void) {
    nofralloc
    b MBTutorialMainFuncSet
}
asm void _kerjmp_MBTutorialSprCreate(void) {
    nofralloc
    b MBTutorialSprCreate
}
asm void _kerjmp_MBTutorialSprDispOn(void) {
    nofralloc
    b MBTutorialSprDispOn
}
asm void _kerjmp_MBTutorialSprDispOff(void) {
    nofralloc
    b MBTutorialSprDispOff
}
asm void _kerjmp_MBTutorialSprKill(void) {
    nofralloc
    b MBTutorialSprKill
}
asm void _kerjmp_MBTutorialSprGrpSet(void) {
    nofralloc
    b MBTutorialSprGrpSet
}
asm void _kerjmp_MBTutorialSprGrpKill(void) {
    nofralloc
    b MBTutorialSprGrpKill
}
asm void _kerjmp_MBTutorialModelCreate(void) {
    nofralloc
    b MBTutorialModelCreate
}
asm void _kerjmp_MBTutorialModelKill(void) {
    nofralloc
    b MBTutorialModelKill
}
asm void _kerjmp_MBTutorialGuideCreate(void) {
    nofralloc
    b MBTutorialGuideCreate
}
asm void _kerjmp_MBTutorialGuideGet(void) {
    nofralloc
    b MBTutorialGuideGet
}
asm void _kerjmp_MBTutorialGuideClose(void) {
    nofralloc
    b MBTutorialGuideClose
}
asm void _kerjmp_MBTutorialWinWait(void) {
    nofralloc
    b MBTutorialWinWait
}
asm void _kerjmp_MBTutorialWinClose(void) {
    nofralloc
    b MBTutorialWinClose
}
asm void _kerjmp_MBTutorialWinMesExec(void) {
    nofralloc
    b MBTutorialWinMesExec
}
asm void _kerjmp_MBTutorialWinCreate(void) {
    nofralloc
    b MBTutorialWinCreate
}
asm void _kerjmp_MBTutorialWinMesMasuExec(void) {
    nofralloc
    b MBTutorialWinMesMasuExec
}
asm void _kerjmp_MBTutorialWinKeyWait(void) {
    nofralloc
    b MBTutorialWinKeyWait
}
asm void _kerjmp_MBTutorialViewSet(void) {
    nofralloc
    b MBTutorialViewSet
}
asm void _kerjmp_MBTutorialViewMasuSet(void) {
    nofralloc
    b MBTutorialViewMasuSet
}
asm void _kerjmp_MBTutorialVSleep(void) {
    nofralloc
    b MBTutorialVSleep
}
asm void _kerjmp_MBTutorialCallEnd(void) {
    nofralloc
    b MBTutorialCallEnd
}
asm void _kerjmp_MBTutorialCallWait(void) {
    nofralloc
    b MBTutorialCallWait
}
asm void _kerjmp_MBTutorialMultiCall(void) {
    nofralloc
    b MBTutorialMultiCall
}
asm void _kerjmp_MBTutorialCallResult(void) {
    nofralloc
    b MBTutorialCallResult
}
asm void _kerjmp_MBTutorialMesCall(void) {
    nofralloc
    b MBTutorialMesCall
}
asm void _kerjmp_MBTutorialMesMasuCall(void) {
    nofralloc
    b MBTutorialMesMasuCall
}
asm void _kerjmp_MBTutorialModeSet(void) {
    nofralloc
    b MBTutorialModeSet
}
asm void _kerjmp_MBTutorialModeGet(void) {
    nofralloc
    b MBTutorialModeGet
}
asm void _kerjmp_MBTutorialResultSet(void) {
    nofralloc
    b MBTutorialResultSet
}
asm void _kerjmp_MBTutorialSceneGet(void) {
    nofralloc
    b MBTutorialSceneGet
}
asm void _kerjmp_MBTutorialTurnCall(void) {
    nofralloc
    b MBTutorialTurnCall
}
asm void _kerjmp_MBTutorialGuideCall(void) {
    nofralloc
    b MBTutorialGuideCall
}
asm void _kerjmp_MBTutorialCapsuleUseCall(void) {
    nofralloc
    b MBTutorialCapsuleUseCall
}
asm void _kerjmp_MBTutorialMgCallExec(void) {
    nofralloc
    b MBTutorialMgCallExec
}
asm void _kerjmp_MBTutorialMgCallClose(void) {
    nofralloc
    b MBTutorialMgCallClose
}
asm void _kerjmp_MBWinInit(void) {
    nofralloc
    b MBWinInit
}
asm void _kerjmp_MBWinClose(void) {
    nofralloc
    b MBWinClose
}
asm void _kerjmp_MBWinCreate(void) {
    nofralloc
    b MBWinCreate
}
asm void _kerjmp_MBWinCreateChoice(void) {
    nofralloc
    b MBWinCreateChoice
}
asm void _kerjmp_MBWinCreateHelp(void) {
    nofralloc
    b MBWinCreateHelp
}
asm void _kerjmp_MBWinCreateFrame(void) {
    nofralloc
    b MBWinCreateFrame
}
asm void _kerjmp_MBWinCreateBlank(void) {
    nofralloc
    b MBWinCreateBlank
}
asm void _kerjmp_MBWinCreateBlankFrame(void) {
    nofralloc
    b MBWinCreateBlankFrame
}
asm void _kerjmp_MBWinKillAll(void) {
    nofralloc
    b MBWinKillAll
}
asm void _kerjmp_MBWinKill(void) {
    nofralloc
    b MBWinKill
}
asm void _kerjmp_MBTopWinKill(void) {
    nofralloc
    b MBTopWinKill
}
asm void _kerjmp_MBWinPosSet(void) {
    nofralloc
    b MBWinPosSet
}
asm void _kerjmp_MBTopWinPosSet(void) {
    nofralloc
    b MBTopWinPosSet
}
asm void _kerjmp_MBWinPosGet(void) {
    nofralloc
    b MBWinPosGet
}
asm void _kerjmp_MBTopWinPosGet(void) {
    nofralloc
    b MBTopWinPosGet
}
asm void _kerjmp_MBWinSizeSet(void) {
    nofralloc
    b MBWinSizeSet
}
asm void _kerjmp_MBTopWinSizeSet(void) {
    nofralloc
    b MBTopWinSizeSet
}
asm void _kerjmp_MBWinMesMaxSizeGet(void) {
    nofralloc
    b MBWinMesMaxSizeGet
}
asm void _kerjmp_MBTopWinMesMaxSizeGet(void) {
    nofralloc
    b MBTopWinMesMaxSizeGet
}
asm void _kerjmp_MBWinScaleSet(void) {
    nofralloc
    b MBWinScaleSet
}
asm void _kerjmp_MBTopWinScaleSet(void) {
    nofralloc
    b MBTopWinScaleSet
}
asm void _kerjmp_MBWinScaleGet(void) {
    nofralloc
    b MBWinScaleGet
}
asm void _kerjmp_MBTopWinScaleGet(void) {
    nofralloc
    b MBTopWinScaleGet
}
asm void _kerjmp_MBWinChoiceGet(void) {
    nofralloc
    b MBWinChoiceGet
}
asm void _kerjmp_MBTopWinChoiceGet(void) {
    nofralloc
    b MBTopWinChoiceGet
}
asm void _kerjmp_MBWinPause(void) {
    nofralloc
    b MBWinPause
}
asm void _kerjmp_MBTopWinPause(void) {
    nofralloc
    b MBTopWinPause
}
asm void _kerjmp_MBWinInsertMesSet(void) {
    nofralloc
    b MBWinInsertMesSet
}
asm void _kerjmp_MBTopWinInsertMesSet(void) {
    nofralloc
    b MBTopWinInsertMesSet
}
asm void _kerjmp_MBWinDoneCheck(void) {
    nofralloc
    b MBWinDoneCheck
}
asm void _kerjmp_MBTopWinDoneCheck(void) {
    nofralloc
    b MBTopWinDoneCheck
}
asm void _kerjmp_MBWinWait(void) {
    nofralloc
    b MBWinWait
}
asm void _kerjmp_MBTopWinWait(void) {
    nofralloc
    b MBTopWinWait
}
asm void _kerjmp_MBWinAttrSet(void) {
    nofralloc
    b MBWinAttrSet
}
asm void _kerjmp_MBTopWinAttrSet(void) {
    nofralloc
    b MBTopWinAttrSet
}
asm void _kerjmp_MBWinAttrReset(void) {
    nofralloc
    b MBWinAttrReset
}
asm void _kerjmp_MBTopWinAttrReset(void) {
    nofralloc
    b MBTopWinAttrReset
}
asm void _kerjmp_MBWinChoiceDisable(void) {
    nofralloc
    b MBWinChoiceDisable
}
asm void _kerjmp_MBTopWinChoiceDisable(void) {
    nofralloc
    b MBTopWinChoiceDisable
}
asm void _kerjmp_MBWinMesSpeedSet(void) {
    nofralloc
    b MBWinMesSpeedSet
}
asm void _kerjmp_MBTopWinMesSpeedSet(void) {
    nofralloc
    b MBTopWinMesSpeedSet
}
asm void _kerjmp_MBWinMesColSet(void) {
    nofralloc
    b MBWinMesColSet
}
asm void _kerjmp_MBTopWinMesColSet(void) {
    nofralloc
    b MBTopWinMesColSet
}
asm void _kerjmp_MBWinChoiceNowGet(void) {
    nofralloc
    b MBWinChoiceNowGet
}
asm void _kerjmp_MBTopWinChoiceNowGet(void) {
    nofralloc
    b MBTopWinChoiceNowGet
}
asm void _kerjmp_MBWinPriSet(void) {
    nofralloc
    b MBWinPriSet
}
asm void _kerjmp_MBTopWinPriSet(void) {
    nofralloc
    b MBTopWinPriSet
}
asm void _kerjmp_MBWinChoiceNowGet2(void) {
    nofralloc
    b MBWinChoiceNowGet2
}
asm void _kerjmp_MBTopWinChoiceNowGet2(void) {
    nofralloc
    b MBTopWinChoiceNowGet2
}
asm void _kerjmp_MBWinPlayerDisable(void) {
    nofralloc
    b MBWinPlayerDisable
}
asm void _kerjmp_MBTopWinPlayerDisable(void) {
    nofralloc
    b MBTopWinPlayerDisable
}
asm void _kerjmp_MBWinIDGet(void) {
    nofralloc
    b MBWinIDGet
}
asm void _kerjmp_MBTopWinIDGet(void) {
    nofralloc
    b MBTopWinIDGet
}
asm void _kerjmp_MBWinDispSet(void) {
    nofralloc
    b MBWinDispSet
}
asm void _kerjmp_MBTopWinDispSet(void) {
    nofralloc
    b MBTopWinDispSet
}
asm void _kerjmp_MBWinPauseHook(void) {
    nofralloc
    b MBWinPauseHook
}
asm void _kerjmp_MBWinGet(void) {
    nofralloc
    b MBWinGet
}
asm void _kerjmp_MBWinCenterGet(void) {
    nofralloc
    b MBWinCenterGet
}
asm void _kerjmp_MBWinCenterInsertGet(void) {
    nofralloc
    b MBWinCenterInsertGet
}
asm void _kerjmp_MBTopWinCenterInsertGet(void) {
    nofralloc
    b MBTopWinCenterInsertGet
}
asm void _kerjmp_MBWinPadTrigInsertMesSet(void) {
    nofralloc
    b MBWinPadTrigInsertMesSet
}
asm void _kerjmp_MBWinPadStkInsertMesSet(void) {
    nofralloc
    b MBWinPadStkInsertMesSet
}
asm void _kerjmp_fn_801716AC(void) {
    nofralloc
    b fn_801716AC
}
asm void _kerjmp_MBWipeSpecialInit(void) {
    nofralloc
    b MBWipeSpecialInit
}
asm void _kerjmp_MBWipeSpecialClose(void) {
    nofralloc
    b MBWipeSpecialClose
}
asm void _kerjmp_MBWipeSpecialKill(void) {
    nofralloc
    b MBWipeSpecialKill
}
asm void _kerjmp_MBWipeWait(void) {
    nofralloc
    b MBWipeWait
}
asm void _kerjmp_MBWipeCreate(void) {
    nofralloc
    b MBWipeCreate
}
asm void _kerjmp_MBWipeFadeOut(void) {
    nofralloc
    b MBWipeFadeOut
}
asm void _kerjmp_MBWipeFadeIn(void) {
    nofralloc
    b MBWipeFadeIn
}
asm void _kerjmp_MBWipeWhiteFadeOut(void) {
    nofralloc
    b MBWipeWhiteFadeOut
}
asm void _kerjmp_MBWipeWhiteFadeIn(void) {
    nofralloc
    b MBWipeWhiteFadeIn
}
asm void _kerjmp_MBWipeDissolveFadeOut(void) {
    nofralloc
    b MBWipeDissolveFadeOut
}
asm void _kerjmp_MBWipeDissolveFadeIn(void) {
    nofralloc
    b MBWipeDissolveFadeIn
}
asm void _kerjmp_MBWipeFadeOutTime(void) {
    nofralloc
    b MBWipeFadeOutTime
}
asm void _kerjmp_MBWipeFadeInTime(void) {
    nofralloc
    b MBWipeFadeInTime
}
asm void _kerjmp_MBWipeWhiteFadeOutTime(void) {
    nofralloc
    b MBWipeWhiteFadeOutTime
}
asm void _kerjmp_MBWipeWhiteFadeInTime(void) {
    nofralloc
    b MBWipeWhiteFadeInTime
}
asm void _kerjmp_MBWipeDissolveFadeOutTime(void) {
    nofralloc
    b MBWipeDissolveFadeOutTime
}
asm void _kerjmp_MBWipeDissolveFadeInTime(void) {
    nofralloc
    b MBWipeDissolveFadeInTime
}
asm void _kerjmp_MBWipeSpecialCreate(void) {
    nofralloc
    b MBWipeSpecialCreate
}
asm void _kerjmp_MBWipeSpecialWait(void) {
    nofralloc
    b MBWipeSpecialWait
}
asm void _kerjmp_MBWipeSpecialFadeOutCreate(void) {
    nofralloc
    b MBWipeSpecialFadeOutCreate
}
asm void _kerjmp_MBWipeSpecialFadeInCreate(void) {
    nofralloc
    b MBWipeSpecialFadeInCreate
}
asm void _kerjmp_MBWipeSpecialStatGet(void) {
    nofralloc
    b MBWipeSpecialStatGet
}
asm void _kerjmp_MBWipeFadeInMain(void) {
    nofralloc
    b MBWipeFadeInMain
}
asm void _kerjmp_MBMgCallInit(void) {
    nofralloc
    b MBMgCallInit
}
asm void _kerjmp_MBMgCall(void) {
    nofralloc
    b MBMgCall
}
asm void _kerjmp_MBMgCallDuel(void) {
    nofralloc
    b MBMgCallDuel
}
asm void _kerjmp_MBMgCallDonkey(void) {
    nofralloc
    b MBMgCallDonkey
}
asm void _kerjmp_MBMgCallKoopa(void) {
    nofralloc
    b MBMgCallKoopa
}
asm void _kerjmp_MBMgCallMic(void) {
    nofralloc
    b MBMgCallMic
}
asm void _kerjmp_MBMgCallLast(void) {
    nofralloc
    b MBMgCallLast
}
