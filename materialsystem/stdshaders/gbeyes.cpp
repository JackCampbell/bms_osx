//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the eyes and eyerefract shaders (GBEyes shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "skin_dx9_helper.h"
#include "eyes_dx8_dx9_helper.h"
#include "eye_refract_helper.h"
#include "cpp_shader_constant_register_map.h"

#include "GBEyes_Gbuffer_vs30.inc"
#include "GBEyes_Gbuffer_ps30.inc"
#include "GBEyes_vs30.inc"
#include "GBEyes_ps30.inc"
#include "GBEyes_refract_Gbuffer_vs30.inc"
#include "GBEyes_refract_Gbuffer_ps30.inc"
#include "GBEye_refract_vs30.inc"
#include "GBEye_refract_ps30.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBEyes_GBuffer( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
						 IShaderShadow* pShaderShadow, Eyes_DX8_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
						 int nGBufferMode )
{
	SHADOW_STATE
	{
		// Set stream format (note that this shader supports compression)
		int flags = VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED;
		int nTexCoordCount = 1;
		int userDataSize = 0;
		pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, NULL, userDataSize );

		pShaderShadow->EnableAlphaWrites( false );

		SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

		DECLARE_STATIC_VERTEX_SHADER( gbeyes_gbuffer_vs30 );
		SET_STATIC_VERTEX_SHADER_COMBO( INTRO, params[ info.m_nIntro ]->GetIntValue() ? 1 : 0 );
		SET_STATIC_VERTEX_SHADER( gbeyes_gbuffer_vs30 );

		DECLARE_STATIC_PIXEL_SHADER( gbeyes_gbuffer_ps30 );
		SET_STATIC_PIXEL_SHADER( gbeyes_gbuffer_ps30 );

		pShaderShadow->EnableSRGBWrite( false );
	}
	DYNAMIC_STATE
	{
		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_7, VERTEX_SHADER_SHADER_SPECIFIC_CONST_8, SHADER_VERTEXTEXTURE_SAMPLER0 );

		DECLARE_DYNAMIC_VERTEX_SHADER( gbeyes_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER( gbeyes_gbuffer_vs30 );

		DECLARE_DYNAMIC_PIXEL_SHADER( gbeyes_gbuffer_ps30 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER( gbeyes_gbuffer_ps30 );

		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nEyeOrigin );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_1, info.m_nEyeUp );

		if ( params[ info.m_nIntro ]->GetIntValue() )
		{
			float curTime = params[ info.m_nWarpParam ]->GetFloatValue();
			float timeVec[4] = { 0.0f, 0.0f, 0.0f, curTime };
			params[ info.m_nEntityOrigin ]->GetVecValue( timeVec, 3 );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, timeVec, 1 );
		}

		float vConst[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		if ( IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) )
			vConst[0] = 64.0f;
		pShaderAPI->SetPixelShaderConstant( 68, vConst, 1 );
	}
	pShader->Draw();
}

void DrawGBEyes( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
				 IShaderShadow* pShaderShadow, Eyes_DX8_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
				 int nGBufferMode )
{
}

void DrawGBEyesRefract_GBuffer( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
								IShaderShadow* pShaderShadow, bool bHasFlashlight, Eye_Refract_Vars_t &info,
								VertexCompressionType_t vertexCompression, int nGBufferMode )
{
	bool bIntro = IS_PARAM_DEFINED( info.m_nIntro ) ? ( params[info.m_nIntro]->GetIntValue() ? true : false ) : false;

	SHADOW_STATE
	{
		// Set stream format (note that this shader supports compression)
		int flags = VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED;
		int nTexCoordCount = 1;
		int userDataSize = 0;
		pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, NULL, userDataSize );

		SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

		DECLARE_STATIC_VERTEX_SHADER( gbeyes_refract_gbuffer_vs30 );
		SET_STATIC_VERTEX_SHADER_COMBO( INTRO, bIntro ? 1 : 0 );
		SET_STATIC_VERTEX_SHADER( gbeyes_refract_gbuffer_vs30 );

		DECLARE_STATIC_PIXEL_SHADER( gbeyes_refract_gbuffer_ps30 );
		SET_STATIC_PIXEL_SHADER( gbeyes_refract_gbuffer_ps30 );

		pShaderShadow->EnableSRGBWrite( false );
	}
	DYNAMIC_STATE
	{
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nEyeOrigin );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nIrisU );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, info.m_nIrisV );

		pShader->SetHWMorphVertexShaderState( 14, 15, SHADER_VERTEXTEXTURE_SAMPLER0 );

		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		DECLARE_DYNAMIC_VERTEX_SHADER( gbeyes_refract_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER( gbeyes_refract_gbuffer_vs30 );

		DECLARE_DYNAMIC_PIXEL_SHADER( gbeyes_refract_gbuffer_ps30 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER( gbeyes_refract_gbuffer_ps30 );

		if ( bIntro )
		{
			float curTime = params[ info.m_nWarpParam ]->GetFloatValue();
			float timeVec[4] = { 0.0f, 0.0f, 0.0f, curTime };
			if ( IS_PARAM_DEFINED( info.m_nEntityOrigin ) )
			{
				params[ info.m_nEntityOrigin ]->GetVecValue( timeVec, 3 );
			}
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, timeVec, 1 );
		}

		float vConst[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		if ( info.m_nWarpIndexDiff != -1 )
			vConst[0] = params[ info.m_nWarpIndexDiff ]->GetIntValue() + 2;
		if ( IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) )
			vConst[0] += 64.0f;
		pShaderAPI->SetPixelShaderConstant( 68, vConst, 1 );
	}
	pShader->Draw();
}

void DrawGBEyesRefract( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
						IShaderShadow* pShaderShadow, bool bHasFlashlight, Eye_Refract_Vars_t &info,
						VertexCompressionType_t vertexCompression, int nGBufferMode )
{
}
