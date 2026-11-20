//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: A wet version of base * lightmap
//
// $Header: $
// $NoKeywords: $
//===========================================================================//

#include "BaseVSShader.h"

#include "cable_vs20.inc"
#include "cable_ps20.inc"
#include "cable_ps20b.inc"
#include "GBcable_GBuffer_vs30.inc"
#include "GBCable_GBuffer_ps30.inc"
#include "GBcable_vs30.inc"
#include "GBcable_ps30.inc"
#include "cpp_shader_constant_register_map.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar mat_fullbright;

DEFINE_FALLBACK_SHADER( Cable, Cable_DX9 )

BEGIN_VS_SHADER( Cable_DX9, 
			  "Help for Cable shader" )
	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BUMPMAP, SHADER_PARAM_TYPE_TEXTURE, "cable/cablenormalmap", "bumpmap texture" )
		SHADER_PARAM( MINLIGHT, SHADER_PARAM_TYPE_FLOAT, "0.1", "Minimum amount of light (0-1 value)" )
		SHADER_PARAM( MAXLIGHT, SHADER_PARAM_TYPE_FLOAT, "0.3", "Maximum amount of light" )
	END_SHADER_PARAMS

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT
	{
		LoadBumpMap( BUMPMAP );
		LoadTexture( BASETEXTURE, TEXTUREFLAGS_SRGB );
	}

	SHADER_DRAW
	{
		BlendType_t nBlendType = EvaluateBlendRequirements( BASETEXTURE, true );
		bool bFullyOpaque = (nBlendType != BT_BLENDADD) && (nBlendType != BT_BLEND) && !IS_FLAG_SET(MATERIAL_VAR_ALPHATEST); //dest alpha is free for special use

		bool bIsTranslucent = IsTranslucent( params );
		bool bUsingGBuffer = UsingGBuffer( params );
		int nGBufferMode = 2;
		bool bForward = g_pConfig->bEditMode || CanUseEditorMaterials() || g_pHardwareConfig->GetDXSupportLevel() < 95;

		if ( IsSnapshotting() )
		{
			if ( bIsTranslucent && bUsingGBuffer )
				return;
		}
		else
		{
			int nFixedLighting = pShaderAPI->GetIntRenderingParameter( INT_RENDERPARM_ENABLE_FIXED_LIGHTING );
			ClampFixedLightingAndWarn( nFixedLighting, 0, 1 );
			bForward = bForward || nFixedLighting;
			nGBufferMode = pShaderAPI->GetGBufferMode();
			switch ( nGBufferMode )
			{
			case GPU_GBUFFER_MODE_ON:
				if ( bIsTranslucent )
					return;
				break;
			}
		}

		bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST );

		SHADOW_STATE
		{
			if ( bForward )
			{
				// Enable blending?
				if ( IS_FLAG_SET( MATERIAL_VAR_TRANSLUCENT ) )
				{
					pShaderShadow->EnableDepthWrites( false );
					pShaderShadow->EnableBlending( true );
					pShaderShadow->BlendFunc( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );
				}

				pShaderShadow->EnableAlphaTest( IS_FLAG_SET(MATERIAL_VAR_ALPHATEST) );

				pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
				pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
				if ( g_pHardwareConfig->GetDXSupportLevel() >= 90)
				{
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
				}
				
				int tCoordDimensions[] = {2,2};
				pShaderShadow->VertexShaderVertexFormat( 
					VERTEX_POSITION | VERTEX_COLOR | VERTEX_TANGENT_S | VERTEX_TANGENT_T, 
					2, tCoordDimensions, 0 );

				DECLARE_STATIC_VERTEX_SHADER( cable_vs20 );
				SET_STATIC_VERTEX_SHADER( cable_vs20 );

				if( g_pHardwareConfig->SupportsPixelShaders_2_b() )
				{
					DECLARE_STATIC_PIXEL_SHADER( cable_ps20b );
					SET_STATIC_PIXEL_SHADER( cable_ps20b );
				}
				else
				{
					DECLARE_STATIC_PIXEL_SHADER( cable_ps20 );
					SET_STATIC_PIXEL_SHADER( cable_ps20 );
				}

				// we are writing linear values from this shader.
				// This is kinda wrong.  We are writing linear or gamma depending on "IsHDREnabled" below.
				// The COLOR really decides if we are gamma or linear.  
				pShaderShadow->EnableSRGBWrite( true );

				FogToFogColor();

				pShaderShadow->EnableAlphaWrites( bFullyOpaque );
			
			}
			else
			{
				if ( bUsingGBuffer )
				{
					pShaderShadow->EnableAlphaTest( bIsAlphaTested );

					pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );

					int tCoordDimensions[] = {2,2};
					pShaderShadow->VertexShaderVertexFormat( 
						VERTEX_POSITION | VERTEX_COLOR | VERTEX_TANGENT_S | VERTEX_TANGENT_T, 
						2, tCoordDimensions, 0 );

					DECLARE_STATIC_VERTEX_SHADER( gbcable_gbuffer_vs30 );
					SET_STATIC_VERTEX_SHADER( gbcable_gbuffer_vs30 );

					DECLARE_STATIC_PIXEL_SHADER( gbcable_gbuffer_ps30 );
					SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested );
					SET_STATIC_PIXEL_SHADER( gbcable_gbuffer_ps30 );

					FogToFogColor();

					pShaderShadow->EnableAlphaWrites( bFullyOpaque );
				
				}
				else
				{
					pShaderShadow->EnableAlphaTest( bIsAlphaTested );

					pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );	// Light buffer
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER4, false );

					int tCoordDimensions[] = {2,2};
					pShaderShadow->VertexShaderVertexFormat( 
						VERTEX_POSITION | VERTEX_COLOR | VERTEX_TANGENT_S | VERTEX_TANGENT_T, 
						2, tCoordDimensions, 0 );

					DECLARE_STATIC_VERTEX_SHADER( gbcable_vs30 );
					SET_STATIC_VERTEX_SHADER( gbcable_vs30 );

					DECLARE_STATIC_PIXEL_SHADER( gbcable_ps30 );
					SET_STATIC_PIXEL_SHADER( gbcable_ps30 );

					pShaderShadow->EnableSRGBWrite( true );

					FogToFogColor();

					pShaderShadow->EnableAlphaWrites( bFullyOpaque );
				
				}
			}
		}
		DYNAMIC_STATE
		{
			if ( bForward )
			{
				bool bLightingOnly = mat_fullbright.GetInt() == 2 && !IS_FLAG_SET( MATERIAL_VAR_NO_DEBUG_OVERRIDE );

				BindTexture( SHADER_SAMPLER0, BUMPMAP );
				if ( bLightingOnly )
				{
					pShaderAPI->BindStandardTexture( SHADER_SAMPLER1, TEXTURE_GREY );

				}
				else
				{
					BindTexture( SHADER_SAMPLER1, BASETEXTURE );			
				}

				pShaderAPI->SetPixelShaderFogParams( PSREG_FOG_PARAMS );		

				float vEyePos_SpecExponent[4];
				pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_SpecExponent );
				vEyePos_SpecExponent[3] = 0.0f;
				pShaderAPI->SetPixelShaderConstant( PSREG_EYEPOS_SPEC_EXPONENT, vEyePos_SpecExponent, 1, true );

				DECLARE_DYNAMIC_VERTEX_SHADER( cable_vs20 );
				SET_DYNAMIC_VERTEX_SHADER_COMBO( DOWATERFOG, 0 );
				SET_DYNAMIC_VERTEX_SHADER( cable_vs20 );

				if( g_pHardwareConfig->SupportsPixelShaders_2_b() )
				{
					DECLARE_DYNAMIC_PIXEL_SHADER( cable_ps20b );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, bFullyOpaque && pShaderAPI->ShouldWriteDepthToDestAlpha() );
					SET_DYNAMIC_PIXEL_SHADER( cable_ps20b );
				}
				else
				{
					DECLARE_DYNAMIC_PIXEL_SHADER( cable_ps20 );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
					SET_DYNAMIC_PIXEL_SHADER( cable_ps20 );
				}
			
			}
			else
			{
				if ( bUsingGBuffer )
				{
					int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

					BindTexture( SHADER_SAMPLER0, BUMPMAP );
					BindTexture( SHADER_SAMPLER1, BASETEXTURE );

					DECLARE_DYNAMIC_VERTEX_SHADER( gbcable_gbuffer_vs30 );
					SET_DYNAMIC_VERTEX_SHADER( gbcable_gbuffer_vs30 );

					DECLARE_DYNAMIC_PIXEL_SHADER( gbcable_gbuffer_ps30 );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
					SET_DYNAMIC_PIXEL_SHADER( gbcable_gbuffer_ps30 );

#ifdef _MSC_VER
					int nHalfLambert = pShaderAPI->GetGBufferState().m_bEnabled ? 64 : 0;
#else
					const GPU_GBufferState_t &state = pShaderAPI->GetGBufferState();
					int nHalfLambert = state.m_bEnabled ? 64 : 0;
#endif
					float vGBufferParams[4];
					vGBufferParams[0] = 0.694f;
					vGBufferParams[1] = 0.0f;
					vGBufferParams[2] = 0.0f;
					vGBufferParams[3] = ( float )nHalfLambert;
					pShaderAPI->SetPixelShaderConstant( 15, vGBufferParams, 1 );
				
				}
				else
				{
					BindTexture( SHADER_SAMPLER0, BUMPMAP );
					BindTexture( SHADER_SAMPLER1, BASETEXTURE );

					pShaderAPI->SetPixelShaderFogParams( PSREG_FOG_PARAMS );

					float vEyePos_SpecExponent[4];
					pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_SpecExponent );
					vEyePos_SpecExponent[3] = 0.0f;
					pShaderAPI->SetPixelShaderConstant( PSREG_EYEPOS_SPEC_EXPONENT, vEyePos_SpecExponent, 1 );

					DECLARE_DYNAMIC_VERTEX_SHADER( gbcable_vs30 );
					SET_DYNAMIC_VERTEX_SHADER( gbcable_vs30 );

					DECLARE_DYNAMIC_PIXEL_SHADER( gbcable_ps30 );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
					SET_DYNAMIC_PIXEL_SHADER( gbcable_ps30 );

					static ConVarRef r_nr_deferred_AA_fix_multiplier( "r_nr_deferred_AA_fix_multiplier" );
					float vLightBufferParams[4];
#ifdef _MSC_VER
					if ( nGBufferMode != 0 )
					{
						ShaderViewport_t viewport;
						pShaderAPI->GetViewports( &viewport, 1 );
						vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
						vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
						vLightBufferParams[2] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[0];
						vLightBufferParams[3] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[1];
						pShaderAPI->SetPixelShaderConstant( 15, vLightBufferParams, 1 );
						pShaderAPI->BindStandardTexture( SHADER_SAMPLER4, TEXTURE_BLACK );
					}
					else
					{
						ShaderViewport_t viewport;
						pShaderAPI->GetViewports( &viewport, 1 );
						vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
						vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
						vLightBufferParams[2] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[0];
						vLightBufferParams[3] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[1];
						pShaderAPI->SetPixelShaderConstant( 15, vLightBufferParams, 1 );
						BindTexture( SHADER_SAMPLER4, pShaderAPI->GetGBufferTexLightDiff() );
					}
#else
					if ( nGBufferMode == 0 )
					{
						ShaderViewport_t viewport;
						pShaderAPI->GetViewports( &viewport, 1 );
						vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
						vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
						vLightBufferParams[2] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[0];
						vLightBufferParams[3] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[1];
						pShaderAPI->SetPixelShaderConstant( 15, vLightBufferParams, 1 );
						BindTexture( SHADER_SAMPLER4, pShaderAPI->GetGBufferTexLightDiff() );
					}
					else
					{
						ShaderViewport_t viewport;
						pShaderAPI->GetViewports( &viewport, 1 );
						vLightBufferParams[0] = 1.0f / viewport.m_nWidth;
						vLightBufferParams[1] = 1.0f / viewport.m_nHeight;
						vLightBufferParams[2] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[0];
						vLightBufferParams[3] = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vLightBufferParams[1];
						pShaderAPI->SetPixelShaderConstant( 15, vLightBufferParams, 1 );
						pShaderAPI->BindStandardTexture( SHADER_SAMPLER4, TEXTURE_BLACK );
					}
#endif
				
				}
			}
		}
		Draw();
	}
END_SHADER
