	bool									IsCascadedShadowMapping() const { return true; }
	void									SetCascadedShadowMapping( bool bEnable ) { m_bCascadedShadowMapping = bEnable; m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetCascadedShadowMapping, bEnable ); }
	bool									IsCSMDeferred() const { return true; }
	void									SetCSMDeferred( bool bEnable ) { m_bCascadedShadowMapping = bEnable; m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetCSMDeferred, bEnable ); }
	void									SetCascadedShadowMappingState( const CascadedShadowMappingState_t &state, ITexture *pDepthTextureAtlas ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetCascadedShadowMappingState, RefToVal( state ), pDepthTextureAtlas ); }
	void									SetCSMQualityMode( CSMQualityMode_t mode ) { m_CSMQualityMode = mode; m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetCSMQualityMode, mode ); }
	CSMQualityMode_t						GetCSMQualityMode() const { return CSMQUALITY_VERY_LOW; }

	DEFINE_QUEUED_CALL_1(					SetGBufferViewModelMode, int, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferEnableNoise, int, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferMode, GPU_GBUFFER_MODES_TYPE_T, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferQualityLevel, int, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBLightBufferQualityLevel, int, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBNormalCompressMode, int, IMatRenderContext, m_pHardwareContext );
	void									SetGBufferState( const GPU_GBufferState_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetGBufferState, state ); }
#ifdef BMS_SCOUT_QUEUED_EFFECTS
	void									SetXogState( const GPU_XogState_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetXogState, state ); }
	DEFINE_QUEUED_CALL_1(					SetXogGradientTex, ITexture *, IMatRenderContext, m_pHardwareContext );
	void									SetNextGenBloomState( const GPU_NEXTGEN_BLOOM_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetNextGenBloomState, state ); }
	void									SetNihiShieldState( const GPU_NIHI_SHIELD_DATA_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetNihiShieldState, state ); }
#endif
	DEFINE_QUEUED_CALL_1(					SetGBufferTexDepth, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexNormal, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexData, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexLightDiff, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexLightDiffNeg, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexLightSpec, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexLightRim, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferShadowMap, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferShadowMapStatic, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferNoise, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGpuCsmData, GPU_GBCsmData_t *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGBufferTexCSM, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetCSM_StaticMap, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetCSM_StaticMapRT, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetCSM_AtlasMap, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetCSM_AtlasMapRT, ITexture *, IMatRenderContext, m_pHardwareContext );
	void									SetGodRayState( const GPU_GodRayState_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetGodRayState, state ); }
	DEFINE_QUEUED_CALL_1(					SetGodRayBackBuffer, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGodRayBlur, ITexture *, IMatRenderContext, m_pHardwareContext );
	DEFINE_QUEUED_CALL_1(					SetGodRayMask, ITexture *, IMatRenderContext, m_pHardwareContext );
#ifndef BMS_SCOUT_QUEUED_EFFECTS
	void									SetXogState( const GPU_XogState_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetXogState, state ); }
	DEFINE_QUEUED_CALL_1(					SetXogGradientTex, ITexture *, IMatRenderContext, m_pHardwareContext );
	void									SetNihiShieldState( const GPU_NIHI_SHIELD_DATA_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetNihiShieldState, state ); }
	void									SetNextGenBloomState( const GPU_NEXTGEN_BLOOM_t &state ) { m_queue.QueueCall( m_pHardwareContext, &IMatRenderContext::SetNextGenBloomState, state ); }
#endif
