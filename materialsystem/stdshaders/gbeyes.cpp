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
	SHADOW_STATE
	{
		pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );	// Base
		pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );	// Iris
		pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );	// Glint
		pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );	// Light buffer
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER3, false );

		// Set stream format (note that this shader supports compression)
		int flags = VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED;
		int nTexCoordCount = 1;
		int userDataSize = 0;
		pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, NULL, userDataSize );

		pShaderShadow->EnableAlphaWrites( true ); //we end up hijacking destination alpha for opaques most of the time.

		// The vertex shader uses the vertex id stream
		SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

		DECLARE_STATIC_VERTEX_SHADER( gbeyes_vs30 );
		SET_STATIC_VERTEX_SHADER_COMBO( HALFLAMBERT, IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) );
		SET_STATIC_VERTEX_SHADER_COMBO( INTRO, params[ info.m_nIntro ]->GetIntValue() ? 1 : 0 );
		SET_STATIC_VERTEX_SHADER( gbeyes_vs30 );

		DECLARE_STATIC_PIXEL_SHADER( gbeyes_ps30 );
		SET_STATIC_PIXEL_SHADER( gbeyes_ps30 );

		// On DX9, get the gamma read and write correct
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );			// Base
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );			// White
		pShaderShadow->EnableSRGBWrite( true );

		pShader->FogToFogColor();
	}
	DYNAMIC_STATE
	{
		pShader->BindTexture( SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nFrame );
		pShader->BindTexture( SHADER_SAMPLER1, info.m_nIris, info.m_nIrisFrame );
		pShader->BindTexture( SHADER_SAMPLER2, info.m_nGlint );
		pShader->SetAmbientCubeDynamicStateVertexShader();
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nEyeOrigin );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_1, info.m_nEyeUp );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nIrisU );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, info.m_nIrisV );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, info.m_nGlintU );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_5, info.m_nGlintV );

		LightState_t lightState;
		pShaderAPI->GetDX9LightState( &lightState );

		pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_7, VERTEX_SHADER_SHADER_SPECIFIC_CONST_8, SHADER_VERTEXTEXTURE_SAMPLER0 );

		DECLARE_DYNAMIC_VERTEX_SHADER( gbeyes_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( DOWATERFOG, pShaderAPI->GetSceneFogMode() == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( DYNAMIC_LIGHT, lightState.HasDynamicLight() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHT,  lightState.m_bStaticLightVertex  ? 1 : 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER( gbeyes_vs30 );

		// Get luminance of ambient cube and saturate it
		float fGlintDamping = max(0.0f, min( pShaderAPI->GetAmbientLightCubeLuminance(), 1.0f ) );
		const float fDimGlint = 0.01f;

		// Remap so that glint damping smooth steps to zero for low luminances
		if ( fGlintDamping > fDimGlint )
			fGlintDamping = 1.0f;
		else
			fGlintDamping *= SimpleSplineRemapVal( fGlintDamping, 0.0f, fDimGlint, 0.0f, 1.0f );

		// Special constant for DX9 eyes: { Dilation, ambient, x, x };
		float vPSConst[4] = {params[info.m_nDilation]->GetFloatValue(), fGlintDamping, 0.0f, 0.0f};
		pShaderAPI->SetPixelShaderConstant( 0, vPSConst, 1 );

		pShaderAPI->SetPixelShaderFogParams( PSREG_FOG_PARAMS );

		float vEyePos_SpecExponent[4];
		pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_SpecExponent );
		vEyePos_SpecExponent[3] = 0.0f;
		pShaderAPI->SetPixelShaderConstant( PSREG_EYEPOS_SPEC_EXPONENT, vEyePos_SpecExponent, 1 );

		int nLightBufferQuality = 0;
		if ( nGBufferMode != 2 )
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();

		DECLARE_DYNAMIC_PIXEL_SHADER( gbeyes_ps30 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, pShaderAPI->ShouldWriteDepthToDestAlpha() );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
		SET_DYNAMIC_PIXEL_SHADER( gbeyes_ps30 );

		if ( params[ info.m_nIntro ]->GetIntValue() )
		{
			float curTime = params[ info.m_nWarpParam ]->GetFloatValue();
			float timeVec[4] = { 0.0f, 0.0f, 0.0f, curTime };
			params[ info.m_nEntityOrigin ]->GetVecValue( timeVec, 3 );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, timeVec, 1 );
		}

		static ConVarRef r_nr_deferred_AA_fix_multiplier( "r_nr_deferred_AA_fix_multiplier" );
		float vLightBufferParams[4];
		if ( nGBufferMode == 0 )
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
			vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
			vLightBufferParams[2] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[0] );
			vLightBufferParams[3] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[1] );
			pShaderAPI->SetPixelShaderConstant( 22, vLightBufferParams, 1 );
			pShader->BindTexture( SHADER_SAMPLER3, pShaderAPI->GetGBufferTexLightDiffNeg() );
		}
		else
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
			vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
			vLightBufferParams[2] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[0] );
			vLightBufferParams[3] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[1] );
			pShaderAPI->SetPixelShaderConstant( 22, vLightBufferParams, 1 );
			pShaderAPI->BindStandardTexture( SHADER_SAMPLER3, TEXTURE_BLACK );
		}
	}
	pShader->Draw();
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
