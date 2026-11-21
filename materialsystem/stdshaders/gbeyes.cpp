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

		{
			float vConst[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) )
				vConst[0] = 64.0f;
			pShaderAPI->SetPixelShaderConstant( 68, vConst, 1 );
		}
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
#ifdef _MSC_VER
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHT, lightState.m_bStaticLightVertex != false );
#else
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHT,  lightState.m_bStaticLightVertex  ? 1 : 0 );
#endif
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

		int nLightBufferQuality;
		if ( nGBufferMode == 2 )
			nLightBufferQuality = 0;
		else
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
#if defined( DX_TO_GL_ABSTRACTION )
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
#else
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			float vLightBufferParams[4];
			vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
			vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
			vLightBufferParams[2] = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vLightBufferParams[0];
			vLightBufferParams[3] = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vLightBufferParams[1];
			pShaderAPI->SetPixelShaderConstant( 22, vLightBufferParams, 1 );
			if ( nGBufferMode != 0 )
			{
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER3, TEXTURE_BLACK );
			}
			else
			{
				pShader->BindTexture( SHADER_SAMPLER3, pShaderAPI->GetGBufferTexLightDiffNeg() );
			}
		}
#endif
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

		{
			float vConst[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( info.m_nWarpIndexDiff != -1 )
				vConst[0] = params[ info.m_nWarpIndexDiff ]->GetIntValue() + 2;
			if ( IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) )
				vConst[0] += 64.0f;
			pShaderAPI->SetPixelShaderConstant( 68, vConst, 1 );
		}
	}
	pShader->Draw();
}

void DrawGBEyesRefract( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
						IShaderShadow* pShaderShadow, bool bHasFlashlight, Eye_Refract_Vars_t &info,
						VertexCompressionType_t vertexCompression, int nGBufferMode )
{
	bool bDiffuseWarp = IS_PARAM_DEFINED( info.m_nDiffuseWarpTexture );
	bool bIntro = IS_PARAM_DEFINED( info.m_nIntro ) ? ( params[info.m_nIntro]->GetIntValue() ? true : false ) : false;

	SHADOW_STATE
	{
		SET_FLAGS2( MATERIAL_VAR2_LIGHTING_VERTEX_LIT );

		pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );	// Cornea normal
		pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );	// Iris
		pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );	// Cube reflection
		pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );	// Ambient occlusion
		pShaderShadow->EnableTexture( SHADER_SAMPLER6, true );	// Light buffer
		pShaderShadow->EnableTexture( SHADER_SAMPLER15, true );	// CSM depth atlas
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER15, false );

		// Set stream format (note that this shader supports compression)
		unsigned int flags = VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED;
		int nTexCoordCount = 1;
		int userDataSize = 0;
		pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, NULL, userDataSize );

		if ( bDiffuseWarp )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );	// Light warp
		}

		// The vertex shader uses the vertex id stream
		SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

		DECLARE_STATIC_VERTEX_SHADER( gbeye_refract_vs30 );
		SET_STATIC_VERTEX_SHADER_COMBO( HALFLAMBERT, IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) );
		SET_STATIC_VERTEX_SHADER_COMBO( INTRO, bIntro ? 1 : 0 );
		SET_STATIC_VERTEX_SHADER_COMBO( LIGHTWARPTEXTURE, bDiffuseWarp ? 1 : 0 );
		SET_STATIC_VERTEX_SHADER( gbeye_refract_vs30 );

		bool bSphereTexKillCombo = IS_PARAM_DEFINED( info.m_nSphereTexKillCombo ) ? ( params[info.m_nSphereTexKillCombo]->GetIntValue() ? true : false ) : ( kDefaultSphereTexKillCombo ? true : false );
		bool bRayTraceSphere = IS_PARAM_DEFINED( info.m_nRaytraceSphere ) ? ( params[info.m_nRaytraceSphere]->GetIntValue() ? true : false ) : ( kDefaultRaytraceSphere ? true : false );

		DECLARE_STATIC_PIXEL_SHADER( gbeye_refract_ps30 );
		SET_STATIC_PIXEL_SHADER_COMBO( SPHERETEXKILLCOMBO, bSphereTexKillCombo ? 1 : 0 );
		SET_STATIC_PIXEL_SHADER_COMBO( RAYTRACESPHERE, bRayTraceSphere ? 1 : 0 );
		SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bDiffuseWarp ? 1 : 0 );
		SET_STATIC_PIXEL_SHADER( gbeye_refract_ps30 );

		// On DX9, get the gamma read and write correct
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );			// Iris
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, true );			// Cube map reflection
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER3, true );			// Ambient occlusion
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER6, false );		// Light buffer
		pShaderShadow->EnableSRGBWrite( true );

		pShader->FogToFogColor();
	}
	DYNAMIC_STATE
	{
		bHasFlashlight = false;
		VMatrix worldToTexture;
		ITexture *pFlashlightDepthTexture = NULL;
		FlashlightState_t flashlightState;
		bool bFlashlightShadows = false;
		if ( bHasFlashlight == true )
		{
			flashlightState = pShaderAPI->GetFlashlightStateEx( worldToTexture, &pFlashlightDepthTexture );
			bFlashlightShadows = flashlightState.m_bEnableShadows && ( pFlashlightDepthTexture != NULL );
		}

		pShader->BindTexture( SHADER_SAMPLER0, info.m_nCorneaTexture );				// Cornea normal
		pShader->BindTexture( SHADER_SAMPLER1, info.m_nIris, info.m_nIrisFrame );
		pShader->BindTexture( SHADER_SAMPLER2, info.m_nEnvmap );
		pShader->BindTexture( SHADER_SAMPLER3, info.m_nAmbientOcclTexture );

		if ( bDiffuseWarp )
		{
			if ( r_lightwarpidentity.GetBool() )
			{
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER4, TEXTURE_IDENTITY_LIGHTWARP );
			}
			else
			{
				pShader->BindTexture( SHADER_SAMPLER4, info.m_nDiffuseWarpTexture );
			}
		}

		if ( bHasFlashlight == true )
			pShader->BindTexture( SHADER_SAMPLER5, flashlightState.m_pSpotlightTexture, flashlightState.m_nSpotlightTextureFrame );

		pShader->SetAmbientCubeDynamicStateVertexShader();

		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nEyeOrigin );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nIrisU );
		pShader->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, info.m_nIrisV );

		if ( bHasFlashlight == true )
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, flashlightState.m_vecLightOrigin.Base(), 1 );

		LightState_t lightState = { 0, false, false };
		pShaderAPI->GetDX9LightState( &lightState );

		pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0 );

		DECLARE_DYNAMIC_VERTEX_SHADER( gbeye_refract_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( DOWATERFOG, pShaderAPI->GetSceneFogMode() == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( DYNAMIC_LIGHT, lightState.HasDynamicLight() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHT, lightState.m_bStaticLightVertex ? 1 : 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( NUM_LIGHTS, lightState.m_nNumLights );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER( gbeye_refract_vs30 );

		// Get luminance of ambient cube and saturate it
		float fAverageAmbient = max(0.0f, min( pShaderAPI->GetAmbientLightCubeLuminance(), 1.0f ) );

		// Special constant for DX9 eyes: { Dilation, Glossiness, x, x };
		float vPSConst[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		vPSConst[0] = IS_PARAM_DEFINED( info.m_nDilation ) ? params[info.m_nDilation]->GetFloatValue() : kDefaultDilation;
		vPSConst[1] = IS_PARAM_DEFINED( info.m_nGlossiness ) ? params[info.m_nGlossiness]->GetFloatValue() : kDefaultGlossiness;
		vPSConst[2] = fAverageAmbient;
		vPSConst[3] = IS_PARAM_DEFINED( info.m_nCorneaBumpStrength ) ? params[info.m_nCorneaBumpStrength]->GetFloatValue() : kDefaultCorneaBumpStrength;
		pShaderAPI->SetPixelShaderConstant( 0, vPSConst, 1 );

		pShaderAPI->SetPixelShaderConstant( 1, IS_PARAM_DEFINED( info.m_nEyeOrigin ) ? params[info.m_nEyeOrigin]->GetVecValue() : kDefaultEyeOrigin, 1 );
		pShaderAPI->SetPixelShaderConstant( 2, IS_PARAM_DEFINED( info.m_nIrisU ) ? params[info.m_nIrisU]->GetVecValue() : kDefaultIrisU, 1 );
		pShaderAPI->SetPixelShaderConstant( 3, IS_PARAM_DEFINED( info.m_nIrisV ) ? params[info.m_nIrisV]->GetVecValue() : kDefaultIrisV, 1 );

		float vEyePos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		pShaderAPI->GetWorldSpaceCameraPosition( vEyePos );
		pShaderAPI->SetPixelShaderConstant( 4, vEyePos, 1 );
		pShaderAPI->SetPixelShaderConstant( 5, IS_PARAM_DEFINED( info.m_nAmbientOcclColor ) ? params[info.m_nAmbientOcclColor]->GetVecValue() : kDefaultAmbientOcclColor, 1 );

		float vPackedConst6[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
		//vPackedConst6[0] Unused
		vPackedConst6[1] = IS_PARAM_DEFINED( info.m_nEyeballRadius ) ? params[info.m_nEyeballRadius]->GetFloatValue() : kDefaultEyeballRadius;
		vPackedConst6[3] = IS_PARAM_DEFINED( info.m_nParallaxStrength ) ? params[info.m_nParallaxStrength]->GetFloatValue() : kDefaultParallaxStrength;
		pShaderAPI->SetPixelShaderConstant( 6, vPackedConst6, 1 );

		float fPixelFogType = pShaderAPI->GetPixelFogCombo() == 1 ? 1 : 0;

		// Controls for lerp-style paths through shader code
		float vShaderControls[4] = { fPixelFogType, 0, 0, 0 };
		pShaderAPI->SetPixelShaderConstant( 10, vShaderControls, 1 );

		if ( bHasFlashlight == true )
		{
			SetFlashLightColorFromState( flashlightState, pShaderAPI );

			if ( pFlashlightDepthTexture && g_pConfig->ShadowDepthTexture() && flashlightState.m_bEnableShadows )
			{
				pShader->BindTexture( SHADER_SAMPLER6, pFlashlightDepthTexture, 0 );
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER7, TEXTURE_SHADOW_NOISE_2D );
			}
		}

#ifdef _MSC_VER
		int nLightBufferQuality;
		bool bCSMEnabled;
		if ( nGBufferMode == 2 )
		{
			nLightBufferQuality = 0;
			bCSMEnabled = false;
		}
		else
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
			if ( g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping() )
			{
				bCSMEnabled = true;
				ITexture *pDepthTextureAtlas = NULL;
				pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, false );
				if ( pDepthTextureAtlas )
				{
					pShader->BindTexture( SHADER_SAMPLER15, pDepthTextureAtlas, -1 );
				}
				else
				{
					bCSMEnabled = false;
				}
			}
			else
			{
				bCSMEnabled = false;
			}
		}
#else
		int nLightBufferQuality = 0;
		bool bCSMEnabled = false;
		if ( nGBufferMode != 2 )
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
		}
		if ( nGBufferMode != 2 && g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping() )
		{
			ITexture *pDepthTextureAtlas = NULL;
			pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, false );
			if ( pDepthTextureAtlas )
			{
				pShader->BindTexture( SHADER_SAMPLER15, pDepthTextureAtlas, -1 );
				bCSMEnabled = true;
			}
		}
#endif

		{
			Vector4D vDirLights( 0.0f, 0.0f, 0.0f, 0.0f );
			int nDirLights = 0;
			for ( int i = 0; i < pShaderAPI->GetMaxLights(); i++ )
			{
				switch ( pShaderAPI->GetLight( i ).m_Type )
				{
				case MATERIAL_LIGHT_DIRECTIONAL:
					nDirLights++;
					break;
				}
			}
			for ( int i = 0; i < nDirLights; i++ )
			{
				vDirLights[i] = 1.0f;
			}
			pShaderAPI->SetPixelShaderConstant( 65, vDirLights.Base(), 1 );
		}

		DECLARE_DYNAMIC_PIXEL_SHADER( gbeye_refract_ps30 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( NUM_LIGHTS, lightState.m_nNumLights );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
		SET_DYNAMIC_PIXEL_SHADER( gbeye_refract_ps30 );

		static ConVarRef r_nr_deferred_AA_fix_multiplier( "r_nr_deferred_AA_fix_multiplier" );
#if defined( DX_TO_GL_ABSTRACTION )
		float vLightBufferParams[4];
		if ( nGBufferMode == 0 )
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
			vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
			vLightBufferParams[2] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[0] );
			vLightBufferParams[3] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[1] );
			pShaderAPI->SetPixelShaderConstant( 67, vLightBufferParams, 1 );
			pShader->BindTexture( SHADER_SAMPLER6, pShaderAPI->GetGBufferTexLightDiffNeg() );
		}
		else
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
			vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
			vLightBufferParams[2] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[0] );
			vLightBufferParams[3] = r_nr_deferred_AA_fix_multiplier.GetFloat() * ( 0.5f * vLightBufferParams[1] );
			pShaderAPI->SetPixelShaderConstant( 67, vLightBufferParams, 1 );
			pShaderAPI->BindStandardTexture( SHADER_SAMPLER6, TEXTURE_BLACK );
		}
#else
		ShaderViewport_t viewport;
		pShaderAPI->GetViewports( &viewport, 1 );
		{
			float vLightBufferParams[4];
			vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
			vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
			vLightBufferParams[2] = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vLightBufferParams[0];
			vLightBufferParams[3] = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vLightBufferParams[1];
			pShaderAPI->SetPixelShaderConstant( 67, vLightBufferParams, 1 );
			if ( nGBufferMode != 0 )
			{
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER6, TEXTURE_BLACK );
			}
			else
			{
				pShader->BindTexture( SHADER_SAMPLER6, pShaderAPI->GetGBufferTexLightDiffNeg() );
			}
		}
#endif

		pShaderAPI->SetPixelShaderFogParams( 12 );
		if ( bHasFlashlight == true )
		{
			float atten[4], pos[4], tweaks[4];
			atten[0] = flashlightState.m_fConstantAtten;
			atten[1] = flashlightState.m_fLinearAtten;
			atten[2] = flashlightState.m_fQuadraticAtten;
			atten[3] = flashlightState.m_FarZ;
			pShaderAPI->SetPixelShaderConstant( 7, atten, 1 );
			pos[0] = flashlightState.m_vecLightOrigin[0];
			pos[1] = flashlightState.m_vecLightOrigin[1];
			pos[2] = flashlightState.m_vecLightOrigin[2];
			pShaderAPI->SetPixelShaderConstant( 8, pos, 1 );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, worldToTexture[0], 1 );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_7, worldToTexture[1], 1 );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_8, worldToTexture[2], 1 );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_9, worldToTexture[3], 1 );
			tweaks[0] = flashlightState.m_flShadowFilterSize / flashlightState.m_flShadowMapResolution;
			tweaks[1] = ShadowAttenFromState( flashlightState );
			pShader->HashShadow2DJitter( flashlightState.m_flShadowJitterSeed, &tweaks[2], &tweaks[3] );
			pShaderAPI->SetPixelShaderConstant( 9, tweaks, 1 );
		}
		else
		{
			pShaderAPI->CommitPixelShaderLighting( 20 );
		}

		if ( bIntro )
		{
			float curTime = params[info.m_nWarpParam]->GetFloatValue();
			float timeVec[4] = { 0.0f, 0.0f, 0.0f, curTime };
			if ( IS_PARAM_DEFINED( info.m_nEntityOrigin ) )
			{
				params[info.m_nEntityOrigin]->GetVecValue( timeVec, 3 );
			}
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, timeVec, 1 );
		}
	}
	pShader->Draw();
}
