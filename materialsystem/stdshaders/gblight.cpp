//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar deferred light volume (accumulates into the light buffer)
//
//=============================================================================//

#include "BaseVSShader.h"

#include "GBLight_vs30.inc"
#include "GBLight_ps30.inc"
#include "GBLight_ps30_togl.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar r_nr_deffered_lights_hlslclip_range_on( "r_nr_deffered_lights_hlslclip_range_on", "1", 0 );
static ConVar r_nr_deffered_lights_hlslclip_dir_on( "r_nr_deffered_lights_hlslclip_dir_on", "0", 0 );
static ConVar r_nr_deffered_debug_normals( "r_nr_deffered_debug_normals", "0", 0 );
static ConVar r_nr_deffered_force_diffuse_only( "r_nr_deffered_force_diffuse_only", "0", 0 );

BEGIN_VS_SHADER( GBLight, "Help for GBLight" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( LightType, SHADER_PARAM_TYPE_INTEGER, "0", "LightType" )
		SHADER_PARAM( ShadowType, SHADER_PARAM_TYPE_INTEGER, "0", "ShadowType" )
		SHADER_PARAM( TexLight, SHADER_PARAM_TYPE_INTEGER, "0", "TexLight" )
		SHADER_PARAM( WarpAtlas, SHADER_PARAM_TYPE_TEXTURE, "0", "WarpAtlas" )
		SHADER_PARAM( Noise, SHADER_PARAM_TYPE_TEXTURE, "0", "Noise" )
		SHADER_PARAM( Inside_Type, SHADER_PARAM_TYPE_INTEGER, "0", "Inside_Type" )
	END_SHADER_PARAMS

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT
	{
		if ( params[WarpAtlas]->IsDefined() )
			LoadTexture( WarpAtlas );
		if ( params[Noise]->IsDefined() )
			LoadTexture( Noise );
	}

	SHADER_DRAW
	{
		int nInsideType = GetIntParam( Inside_Type, params );
		int nTexLight = GetIntParam( TexLight, params );
		int nShadowType = GetIntParam( ShadowType, params );

		SHADOW_STATE
		{
			int nLightType = GetIntParam( LightType, params );

			if ( nInsideType == 2 )
			{
				nLightType = 0;
				nTexLight = 0;
				nShadowType = 0;
			}

			int pTexCoordDim[1] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, pTexCoordDim, 0 );

			if ( nInsideType == 0 )
			{
				pShaderShadow->EnableDepthTest( true );
				pShaderShadow->EnableDepthWrites( false );
				pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			}
			else if ( nInsideType == 2 )
			{
				pShaderShadow->EnableDepthTest( true );
				pShaderShadow->EnableDepthWrites( false );
				pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			}
			else
			{
				pShaderShadow->EnableDepthTest( false );
				pShaderShadow->EnableDepthWrites( false );
				pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			}

			pShaderShadow->EnableAlphaTest( false );
			pShaderShadow->EnableAlphaWrites( true );
			pShaderShadow->EnableSRGBWrite( false );
			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableBlending( true );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->BlendFunc( SHADER_BLEND_ONE, SHADER_BLEND_ONE );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER6, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER3, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER5, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER6, false );
			pShaderShadow->SetShadowDepthFiltering( SHADER_SAMPLER3 );

			DECLARE_STATIC_VERTEX_SHADER( gblight_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( INSIDE_TYPE, nInsideType );
			SET_STATIC_VERTEX_SHADER( gblight_vs30 );

#ifdef OSX
			if ( MacMetalShaders() )
			{
				DECLARE_STATIC_PIXEL_SHADER( gblight_ps30 );
				SET_STATIC_PIXEL_SHADER_COMBO( LIGHT_TYPE, nLightType );
				SET_STATIC_PIXEL_SHADER_COMBO( SHADOW, nShadowType );
				SET_STATIC_PIXEL_SHADER_COMBO( TEXTLIGHT, nTexLight );
				SET_STATIC_PIXEL_SHADER_COMBO( INSIDE_TYPE, nInsideType );
				SET_STATIC_PIXEL_SHADER( gblight_ps30 );
			}
			else
			{
				DECLARE_STATIC_PIXEL_SHADER( gblight_ps30_togl );
				SET_STATIC_PIXEL_SHADER_COMBO( LIGHT_TYPE, nLightType );
				SET_STATIC_PIXEL_SHADER_COMBO( SHADOW, nShadowType );
				SET_STATIC_PIXEL_SHADER_COMBO( TEXTLIGHT, nTexLight );
				SET_STATIC_PIXEL_SHADER_COMBO( INSIDE_TYPE, nInsideType );
				int psh_forgot_to_set_static_DX_TO_GL_ABSTRACTION = 0;
				SET_STATIC_PIXEL_SHADER( gblight_ps30_togl );
			}
#else
#line 111
#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_PIXEL_SHADER( gblight_ps30_togl );
#else
			DECLARE_STATIC_PIXEL_SHADER( gblight_ps30 );
#endif
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHT_TYPE, nLightType );
			SET_STATIC_PIXEL_SHADER_COMBO( SHADOW, nShadowType );
			SET_STATIC_PIXEL_SHADER_COMBO( TEXTLIGHT, nTexLight );
			SET_STATIC_PIXEL_SHADER_COMBO( INSIDE_TYPE, nInsideType );
#if defined( DX_TO_GL_ABSTRACTION )
			int psh_forgot_to_set_static_DX_TO_GL_ABSTRACTION = 0;
#endif
#if defined( DX_TO_GL_ABSTRACTION )
			SET_STATIC_PIXEL_SHADER( gblight_ps30_togl );
#else
			SET_STATIC_PIXEL_SHADER( gblight_ps30 );
#endif
#endif
#line 128
		}
		DYNAMIC_STATE
		{
			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();
			int nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();

			int tempSHADOW_FILTER_QUALITY = 0;
			if ( nShadowType > 0 )
				tempSHADOW_FILTER_QUALITY = state.m_nShadowFilterQuality;
			int tempCLIP_RANGE_ENABLED = r_nr_deffered_lights_hlslclip_range_on.GetBool();
			int tempCLIP_DIR_ENABLED = r_nr_deffered_lights_hlslclip_dir_on.GetBool();
			int tempDEBUG_NORMALS = r_nr_deffered_debug_normals.GetBool();
			int tempFORCE_DIFFUSE_ONLY = r_nr_deffered_force_diffuse_only.GetBool();
			if ( tempDEBUG_NORMALS )
				tempSHADOW_FILTER_QUALITY = 0;

			if ( nInsideType == 2 )
			{
				nLightBufferQuality = 0;
				nGbufferQuality = 0;
				tempSHADOW_FILTER_QUALITY = 0;
				tempCLIP_RANGE_ENABLED = 0;
				tempCLIP_DIR_ENABLED = 0;
				tempDEBUG_NORMALS = 0;
				tempFORCE_DIFFUSE_ONLY = 0;
			}

			DECLARE_DYNAMIC_VERTEX_SHADER( gblight_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( gblight_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_DYNAMIC_PIXEL_SHADER( gblight_ps30_togl );
#else
			DECLARE_DYNAMIC_PIXEL_SHADER( gblight_ps30 );
#endif
			SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( SHADOW_FILTER_QUALITY, tempSHADOW_FILTER_QUALITY );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( CLIP_RANGE_ENABLED, tempCLIP_RANGE_ENABLED );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( CLIP_DIR_ENABLED, tempCLIP_DIR_ENABLED );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( DEBUG_NORMALS, tempDEBUG_NORMALS );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( FORCE_DIFFUSE_ONLY, tempFORCE_DIFFUSE_ONLY );
#if defined( DX_TO_GL_ABSTRACTION )
			SET_DYNAMIC_PIXEL_SHADER( gblight_ps30_togl );
#else
			SET_DYNAMIC_PIXEL_SHADER( gblight_ps30 );
#endif

			pShaderAPI->SetVertexShaderConstant( 14, state.m_matWorldToProjection.Base(), 6, true );
			pShaderAPI->GetWorldSpaceCameraPosition( state.m_vecCameraOrigin.Base() );
			pShaderAPI->SetPixelShaderConstant( 8, state.m_Light.m_vecLightOrigin.Base(), 52, true );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGBufferTexDepth(), 0 );
			BindTexture( SHADER_SAMPLER1, pShaderAPI->GetGBufferTexNormal(), 0 );

			if ( nShadowType != 0 )
			{
				BindTexture( SHADER_SAMPLER3, pShaderAPI->GetGBufferTexShadowMap(), 0 );
				if ( params[Noise]->IsDefined() )
					BindTexture( SHADER_SAMPLER6, params[Noise]->GetTextureValue(), 0 );
				else
					pShaderAPI->BindStandardTexture( SHADER_SAMPLER6, TEXTURE_WHITE );
			}

			if ( nTexLight != 0 )
				BindTexture( SHADER_SAMPLER4, pShaderAPI->GetGBufferTexLightSpec(), 0 );

			if ( nLightBufferQuality > 0 )
				BindTexture( SHADER_SAMPLER2, pShaderAPI->GetGBufferTexLightRim(), 0 );

			if ( params[WarpAtlas]->IsDefined() )
				BindTexture( SHADER_SAMPLER5, params[WarpAtlas]->GetTextureValue(), 0 );

			pShaderAPI->SetAutoConstantsEnabledDisabled( true );
		}
		Draw();
	}
END_SHADER
