//-----------------------------------------------------------------------------
// Cascaded shadow maps, deferred renderer and effect state
//-----------------------------------------------------------------------------
bool CShaderAPIDx8::IsCascadedShadowMapping() const
{
	return ShaderUtil()->IsCascadedShadowMapping();
}

bool CShaderAPIDx8::IsCSMDeferred() const
{
	return ShaderUtil()->IsCSMDeferred();
}

CSMQualityMode_t CShaderAPIDx8::GetCSMQualityMode() const
{
	return ShaderUtil()->GetCSMQualityMode();
}

void CShaderAPIDx8::SetCascadedShadowMappingState( const CascadedShadowMappingState_t &state, ITexture *pDepthTextureAtlas )
{
	m_CascadedShadowMappingState = state;
	m_CascadedShadowMappingStateStatic = state;

	// save some PS instructions by pre-multiplying by (1/lightmapScale)
	m_CascadedShadowMappingStateStatic.m_vLightColor.x *= m_CascadedShadowMappingStateStatic.m_vLightColor.w;
	m_CascadedShadowMappingStateStatic.m_vLightColor.y *= m_CascadedShadowMappingStateStatic.m_vLightColor.w;
	m_CascadedShadowMappingStateStatic.m_vLightColor.z *= m_CascadedShadowMappingStateStatic.m_vLightColor.w;

	m_pCascadedShadowMappingDepthTexture = pDepthTextureAtlas;
}

const CascadedShadowMappingState_t & CShaderAPIDx8::GetCascadedShadowMappingState( ITexture **pDepthTextureAtlas, bool bStatic ) const
{
	if ( pDepthTextureAtlas )
	{
		*pDepthTextureAtlas = m_pCascadedShadowMappingDepthTexture;
	}
	return bStatic ? m_CascadedShadowMappingStateStatic : m_CascadedShadowMappingState;
}

void CShaderAPIDx8::SetGBufferViewModelMode( int nMode )
{
	m_nGBufferViewModelMode = nMode;
}

void CShaderAPIDx8::SetGBufferEnableNoise( int nEnable )
{
	m_nGBufferEnableNoise = nEnable;
}

void CShaderAPIDx8::SetGBufferMode( GPU_GBUFFER_MODES_TYPE_T mode )
{
	m_nGBufferMode = mode;
}

void CShaderAPIDx8::SetGBufferQualityLevel( int nLevel )
{
	m_nGBufferQualityLevel = nLevel;
}

void CShaderAPIDx8::SetGBLightBufferQualityLevel( int nLevel )
{
	m_nGLightBufferQualityLevel = nLevel;
}

void CShaderAPIDx8::SetGBNormalCompressMode( int nMode )
{
	m_nGBNormalCompressMode = nMode;
}

void CShaderAPIDx8::SetGBufferState( const GPU_GBufferState_t &state )
{
	m_GBufferState = state;
}

#ifdef BMS_SCOUT_SHADERAPI
#include "shaderapidx8_effect_setters.inl"
#endif

void CShaderAPIDx8::SetGBufferTexDepth( ITexture *pTexture )
{
	m_pGBufferTexDepth = pTexture;
}

void CShaderAPIDx8::SetGBufferTexNormal( ITexture *pTexture )
{
	m_pGBufferTexNormal = pTexture;
}

void CShaderAPIDx8::SetGBufferTexData( ITexture *pTexture )
{
	m_pGBufferTexData = pTexture;
}

void CShaderAPIDx8::SetGBufferTexLightDiff( ITexture *pTexture )
{
	m_pGBufferTexLightDiff = pTexture;
}

void CShaderAPIDx8::SetGBufferTexLightDiffNeg( ITexture *pTexture )
{
	m_pGBufferTexLightDiffNeg = pTexture;
}

void CShaderAPIDx8::SetGBufferTexLightSpec( ITexture *pTexture )
{
	m_pGBufferTexLightSpec = pTexture;
}

void CShaderAPIDx8::SetGBufferTexLightRim( ITexture *pTexture )
{
	m_pGBufferTexLightRim = pTexture;
}

void CShaderAPIDx8::SetGBufferShadowMap( ITexture *pTexture )
{
	m_pGBufferShadowMap = pTexture;
}

void CShaderAPIDx8::SetGBufferShadowMapStatic( ITexture *pTexture )
{
	m_pGBufferShadowMapStatic = pTexture;
}

void CShaderAPIDx8::SetGBufferNoise( ITexture *pTexture )
{
	m_pGBufferNoise = pTexture;
}

void CShaderAPIDx8::SetGpuCsmData( GPU_GBCsmData_t *pData )
{
	m_GpuCsmData = *pData;
}

void CShaderAPIDx8::SetGBufferTexCSM( ITexture *pTexture )
{
	m_pGBufferTexCSM = pTexture;
}

void CShaderAPIDx8::SetCSM_StaticMap( ITexture *pTexture )
{
	m_pCSMStaticMap = pTexture;
}

void CShaderAPIDx8::SetCSM_StaticMapRT( ITexture *pTexture )
{
	m_pCSMStaticMapRT = pTexture;
}

void CShaderAPIDx8::SetCSM_AtlasMap( ITexture *pTexture )
{
	m_pCSMAtlasMap = pTexture;
}

void CShaderAPIDx8::SetCSM_AtlasMapRT( ITexture *pTexture )
{
	m_pCSMAtlasMapRT = pTexture;
}

void CShaderAPIDx8::SetGodRayState( const GPU_GodRayState_t &state )
{
	m_GodRayState = state;
}

void CShaderAPIDx8::SetGodRayBackBuffer( ITexture *pTexture )
{
	m_pGodRayBackBuffer = pTexture;
}

void CShaderAPIDx8::SetGodRayBlur( ITexture *pTexture )
{
	m_pGodRayBlur = pTexture;
}

void CShaderAPIDx8::SetGodRayMask( ITexture *pTexture )
{
	m_pGodRayMask = pTexture;
}

#ifndef BMS_SCOUT_SHADERAPI
#include "shaderapidx8_effect_setters.inl"
#endif

#ifndef BMS_SCOUT_SHADERAPI
#include "shaderapidx8_gbuffer_mode.inl"
#endif

GPU_GBUFFER_MODES_TYPE_T CShaderAPIDx8::GetGBufferMode() const
{
	return m_nGBufferMode;
}

int CShaderAPIDx8::GetGBuffer_QualityLevel() const
{
	return m_nGBufferQualityLevel;
}

int CShaderAPIDx8::GetGLightBuffer_qualityLevel() const
{
	return m_nGLightBufferQualityLevel;
}

int CShaderAPIDx8::GetGBNormalCompressedMode() const
{
	return m_nGBNormalCompressMode;
}

#ifdef BMS_SCOUT_SHADERAPI
#include "shaderapidx8_gbuffer_mode.inl"
#endif

GPU_GBufferState_t CShaderAPIDx8::GetGBufferState() const
{
	return m_GBufferState;
}

#ifdef BMS_SCOUT_SHADERAPI
#include "shaderapidx8_effect_getters.inl"
#endif

ITexture * CShaderAPIDx8::GetGBufferTexDepth() const
{
	return m_pGBufferTexDepth;
}

ITexture * CShaderAPIDx8::GetGBufferTexNormal() const
{
	return m_pGBufferTexNormal;
}

ITexture * CShaderAPIDx8::GetGBufferTexLightSpec() const
{
	return m_pGBufferTexLightSpec;
}

ITexture * CShaderAPIDx8::GetGBufferTexLightDiff() const
{
	return m_pGBufferTexLightDiff;
}

ITexture * CShaderAPIDx8::GetGBufferTexLightDiffNeg() const
{
	return m_pGBufferTexLightDiffNeg;
}

ITexture * CShaderAPIDx8::GetGBufferTexLightRim() const
{
	return m_pGBufferTexLightRim;
}

ITexture * CShaderAPIDx8::GetGBufferTexShadowMap() const
{
	return m_pGBufferShadowMap;
}

ITexture * CShaderAPIDx8::GetGBufferTexShadowMapStatic() const
{
	return m_pGBufferShadowMapStatic;
}

ITexture * CShaderAPIDx8::GetGBufferTNoise() const
{
	return m_pGBufferNoise;
}

GPU_GBCsmData_t * CShaderAPIDx8::GetGpuCsmData() const
{
	return const_cast< GPU_GBCsmData_t * >( &m_GpuCsmData );
}

ITexture * CShaderAPIDx8::GetGBufferTexCSM() const
{
	return m_pGBufferTexCSM;
}

ITexture * CShaderAPIDx8::GetCSM_StaticMap() const
{
	return m_pCSMStaticMap;
}

ITexture * CShaderAPIDx8::GetCSM_StaticMapRT() const
{
	return m_pCSMStaticMapRT;
}

ITexture * CShaderAPIDx8::GetCSM_AtlasMap() const
{
	return m_pCSMAtlasMap;
}

ITexture * CShaderAPIDx8::GetCSM_AtlasMapRT() const
{
	return m_pCSMAtlasMapRT;
}

GPU_GodRayState_t CShaderAPIDx8::GetGodRayState() const
{
	return m_GodRayState;
}

ITexture * CShaderAPIDx8::GetGodRayBackBuffer() const
{
	return m_pGodRayBackBuffer;
}

ITexture * CShaderAPIDx8::GetGodRayBlur() const
{
	return m_pGodRayBlur;
}

ITexture * CShaderAPIDx8::GetGodRayMask() const
{
	return m_pGodRayMask;
}

#ifndef BMS_SCOUT_SHADERAPI
#include "shaderapidx8_effect_getters.inl"
#endif

void CShaderAPIDx8::SetAutoConstantsEnabledDisabled( bool bEnabled )
{
	m_bAutoConstantsEnabled = bEnabled;
}
