# Material proxies

Each of these is an `IMaterialProxy` that a `.vmt` can name in its `Proxies` block. The version name is the proxy name followed by `_IMaterialProxy003`. [Back to the index](README.md).

`IMaterialProxy` is declared in [public/materialsystem/imaterialproxy.h](../../public/materialsystem/imaterialproxy.h#L19):

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Init( IMaterial* pMaterial, KeyValues *pKeyValues )` |  |
| 1 | `void OnBind( void * )` |  |
| 2 | `void Release()` |  |
| 3 | `IMaterial * GetMaterial()` |  |
| 4 | `~IMaterialProxy()` |  |

| Proxy | Class | Source |
|---|---|---|
| `Abs` | `CAbsProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L838) |
| `Add` | `CAddProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L77) |
| `Alpha` | `CAlphaMaterialProxy` | [game/client/alphamaterialproxy.cpp](../../game/client/alphamaterialproxy.cpp#L62) |
| `AnimatedEntityTexture` | `CAnimatedEntityTextureProxy` | [game/client/animatedentitytextureproxy.cpp](../../game/client/animatedentitytextureproxy.cpp#L24) |
| `AnimatedOffsetTexture` | `CAnimatedOffsetTextureProxy` | [game/client/animatedoffsettextureproxy.cpp](../../game/client/animatedoffsettextureproxy.cpp#L28) |
| `AnimatedTexture` | `CAnimatedTextureProxy` | [game/client/animatedtextureproxy.cpp](../../game/client/animatedtextureproxy.cpp#L21) |
| `AnimatedWeaponSheen` | `CProxyAnimatedWeaponSheen` | [game/client/bms/init_0264_bm_sheen_framerate.cpp](../../game/client/bms/init_0264_bm_sheen_framerate.cpp#L62) |
| `AnimateSpecificTexture` | `CAnimateSpecificTexture` | [game/client/AnimateSpecificTextureProxy.cpp](../../game/client/AnimateSpecificTextureProxy.cpp#L53) |
| `AnimCycle` | `CProxyAnimationCycle` | [game/client/bms/init_0254_AnimCycle_IMaterialProxy003.cpp](../../game/client/bms/init_0254_AnimCycle_IMaterialProxy003.cpp#L43) |
| `AnimCycleBias` | `CProxyAnimationCycleBias` | [game/client/bms/init_0254_AnimCycle_IMaterialProxy003.cpp](../../game/client/bms/init_0254_AnimCycle_IMaterialProxy003.cpp#L44) |
| `AssassinCloak` | `CProxyAssassinCloak` | [game/client/bms/init_0259_AssassinCloak_IMaterialProxy003.cpp](../../game/client/bms/init_0259_AssassinCloak_IMaterialProxy003.cpp#L62) |
| `BeneathticleCharge` | `CMaterialProxyBeneathticleCharge` | [game/client/bms/c_npc_beneathticle.cpp](../../game/client/bms/c_npc_beneathticle.cpp#L137) |
| `BMSPostProcessProxy` | `CBMSPostProcessProxy` | [game/client/bms/init_0261_BMSPostProcessProxy_IMaterialProxy003.cpp](../../game/client/bms/init_0261_BMSPostProcessProxy_IMaterialProxy003.cpp#L144) |
| `BreakableSurface` | `CBreakableSurfaceProxy` | [game/client/c_func_breakablesurf.cpp](../../game/client/c_func_breakablesurf.cpp#L1336) |
| `Camo` | `CCamoMaterialProxy` | [game/client/camomaterialproxy.cpp](../../game/client/camomaterialproxy.cpp#L582) |
| `Clamp` | `CClampProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L362) |
| `ControllerCharge` | `CMaterialProxyControllerCharge` | [game/client/bms/c_npc_xontroller.cpp](../../game/client/bms/c_npc_xontroller.cpp#L190) |
| `ConveyorScroll` | `CConveyorMaterialProxy` | [game/client/c_func_conveyor.cpp](../../game/client/c_func_conveyor.cpp#L158) |
| `CrossbowCameraProxy` | `CCrossbowCameraMaterialProxy` | [game/client/bms/init_0257_CrossbowCameraProxy_IMaterialProxy003.cpp](../../game/client/bms/init_0257_CrossbowCameraProxy_IMaterialProxy003.cpp#L90) |
| `CurrentTime` | `CTimeMaterialProxy` | [game/client/timematerialproxy.cpp](../../game/client/timematerialproxy.cpp#L24) |
| `Divide` | `CDivideProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L266) |
| `Dummy` | `CDummyMaterialProxy` | [game/client/dummyproxy.cpp](../../game/client/dummyproxy.cpp#L47) |
| `Empty` | `CEmptyProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L856) |
| `engine_post` | `CEnginePostMaterialProxy` | [game/client/viewpostprocess.cpp](../../game/client/viewpostprocess.cpp#L1468) |
| `EntityOrigin` | `CEntityOriginMaterialProxy` | [game/client/entityoriginmaterialproxy.cpp](../../game/client/entityoriginmaterialproxy.cpp#L54) |
| `EntityOriginAlyx` | `CEntityOriginAlyxMaterialProxy` | [game/client/entityoriginmaterialproxy.cpp](../../game/client/entityoriginmaterialproxy.cpp#L98) |
| `EntityRandom` | `CEntityRandomProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L324) |
| `EntitySpeed` | `CEntitySpeedProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L279) |
| `Ep1IntroVortRefract` | `CEp1IntroVortRefractMaterialProxy` | [game/client/entityoriginmaterialproxy.cpp](../../game/client/entityoriginmaterialproxy.cpp#L148) |
| `Equals` | `CEqualsProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L474) |
| `Exponential` | `CExponentialProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L814) |
| `FlashyWeapon` | `CFlashyWeapon` | [game/client/bms/init_0263_FlashyWeapon_IMaterialProxy003.cpp](../../game/client/bms/init_0263_FlashyWeapon_IMaterialProxy003.cpp#L41) |
| `Frac` | `CFracProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L530) |
| `GaussianNoise` | `CGaussianNoiseProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L745) |
| `HeadCrabBlur` | `CHeadCrabBlurMaterialProxy` | [game/shared/bms/weapon_headcrab.cpp](../../game/shared/bms/weapon_headcrab.cpp#L285) |
| `Health` | `CProxyHealth` | [game/client/ProxyHealth.cpp](../../game/client/ProxyHealth.cpp#L57) |
| `HoundeyeCharge` | `CProxyHoundeyeCharge` | [game/client/bms/init_0260_HoundeyeCharge_IMaterialProxy003.cpp](../../game/client/bms/init_0260_HoundeyeCharge_IMaterialProxy003.cpp#L33) |
| `Int` | `CIntProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L583) |
| `IsNPC` | `CProxyIsNPC` | [game/client/IsNPCProxy.cpp](../../game/client/IsNPCProxy.cpp#L61) |
| `lampbeam` | `CLampBeamProxy` | [game/client/lampbeamproxy.cpp](../../game/client/lampbeamproxy.cpp#L91) |
| `lamphalo` | `CLampHaloProxy` | [game/client/lamphaloproxy.cpp](../../game/client/lamphaloproxy.cpp#L103) |
| `LessOrEqual` | `CLessOrEqualProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L955) |
| `LinearRamp` | `CLinearRampProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L632) |
| `MaterialCountdown` | `CProxyMaterialCountdown` | [game/client/bms/init_0256_MaterialCountdown_IMaterialProxy003.cpp](../../game/client/bms/init_0256_MaterialCountdown_IMaterialProxy003.cpp#L101) |
| `MaterialModify` | `CMaterialModifyProxy` | [game/client/C_MaterialModifyControl.cpp](../../game/client/C_MaterialModifyControl.cpp#L797) |
| `MaterialModifyAnimated` | `CMaterialModifyAnimatedProxy` | [game/client/C_MaterialModifyControl.cpp](../../game/client/C_MaterialModifyControl.cpp#L798) |
| `MatrixRotate` | `CMatrixRotateProxy` | [game/client/matrixproxy.cpp](../../game/client/matrixproxy.cpp#L181) |
| `ModelDetailFx` | `ModelDetailFx` | [game/client/bms/init_0258_cl_mdldetailfx_blood_time.cpp](../../game/client/bms/init_0258_cl_mdldetailfx_blood_time.cpp#L148) |
| `MotionBlur` | `CMotionBlurMaterialProxy` | [game/client/viewpostprocess.cpp](../../game/client/viewpostprocess.cpp#L2815) |
| `Multiply` | `CMultiplyProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L195) |
| `ParticleSphereProxy` | `ParticleSphereProxy` | [game/client/particle_proxies.cpp](../../game/client/particle_proxies.cpp#L76) |
| `PlayerLogo` | `CPlayerLogoProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L488) |
| `PlayerPosition` | `CPlayerPositionProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L249) |
| `PlayerProximity` | `CPlayerProximityProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L68) |
| `PlayerSpeed` | `CPlayerSpeedProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L205) |
| `PlayerTeamMatch` | `CPlayerTeamMatchProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L112) |
| `PlayerView` | `CPlayerViewProxy` | [game/client/proxyplayer.cpp](../../game/client/proxyplayer.cpp#L164) |
| `PsychokinesisCharge` | `CMaterialProxyPsychokinesisCharge` | [game/client/bms/c_prop_physics_psychokinesis.cpp](../../game/client/bms/c_prop_physics_psychokinesis.cpp#L75) |
| `Pupil` | `CPupilProxy` | [game/client/proxypupil.cpp](../../game/client/proxypupil.cpp#L127) |
| `RenderColor` | `CMaterialProxyRenderColor` | [game/client/bms/init_0255_RenderColor_IMaterialProxy003.cpp](../../game/client/bms/init_0255_RenderColor_IMaterialProxy003.cpp#L59) |
| `replace_proxy` | `CReplacementProxy` | [materialsystem/cmaterialsystem.cpp](../../materialsystem/cmaterialsystem.cpp#L5523) |
| `SelectFirstIfNonZero` | `CSelectFirstIfNonZeroProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L1096) |
| `Shadow` | `CShadowProxy` | [game/client/clientshadowmgr.cpp](../../game/client/clientshadowmgr.cpp#L4279) |
| `ShadowModel` | `CShadowModelProxy` | [game/client/clientshadowmgr.cpp](../../game/client/clientshadowmgr.cpp#L4372) |
| `ShieldBurnFactorProxy` | `CMaterialProxyWebBurnFactor` | [game/client/bms/c_npc_nihi_Shield.cpp](../../game/client/bms/c_npc_nihi_Shield.cpp#L51) |
| `Sine` | `CSineProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L427) |
| `Subtract` | `CSubtractProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L134) |
| `TauCharge` | `CTauCharge` | [game/client/bms/init_0262_TauCharge_IMaterialProxy003.cpp](../../game/client/bms/init_0262_TauCharge_IMaterialProxy003.cpp#L42) |
| `TextureScroll` | `CTextureScrollMaterialProxy` | [game/client/texturescrollmaterialproxy.cpp](../../game/client/texturescrollmaterialproxy.cpp#L127) |
| `TextureTransform` | `CTextureTransformProxy` | [game/client/matrixproxy.cpp](../../game/client/matrixproxy.cpp#L122) |
| `ToggleTexture` | `CBaseToggleTextureProxy` | [game/client/toggletextureproxy.cpp](../../game/client/toggletextureproxy.cpp#L22) |
| `UniformNoise` | `CUniformNoiseProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L675) |
| `WaterLOD` | `CWaterLODMaterialProxy` | [game/client/WaterLODMaterialProxy.cpp](../../game/client/WaterLODMaterialProxy.cpp#L83) |
| `WebBurnFactorProxy` | `CMaterialProxyWebBurnFactor` | [game/client/bms/c_prop_xen_web_burning.cpp](../../game/client/bms/c_prop_xen_web_burning.cpp#L20) |
| `WorldDims` | `CWorldDimsProxy` | [game/client/WorldDimsProxy.cpp](../../game/client/WorldDimsProxy.cpp#L76) |
| `WrapMinMax` | `CWrapMinMaxProxy` | [game/client/mathproxy.cpp](../../game/client/mathproxy.cpp#L1018) |
| `XortLoveBands` | `CMaterialProxyXortLoveBands` | [game/client/bms/c_npc_xort.cpp](../../game/client/bms/c_npc_xort.cpp#L479) |
