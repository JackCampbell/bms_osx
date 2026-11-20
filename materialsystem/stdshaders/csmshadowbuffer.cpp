//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar cascaded shadow map screen-space shadow buffer
//
//=============================================================================//

#include "BaseVSShader.h"

#include "csmshadowbuffer_vs30.inc"
#include "csmshadowbuffer_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( csmShadowBuffer, "Help for csmShadowBuffer" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( STATIC, SHADER_PARAM_TYPE_INTEGER, "", "" )
		SHADER_PARAM( VIEWMODEL, SHADER_PARAM_TYPE_INTEGER, "", "" )
		SHADER_PARAM( ENABLE_BLEND, SHADER_PARAM_TYPE_INTEGER, "", "" )
		SHADER_PARAM( CSM_MODE, SHADER_PARAM_TYPE_INTEGER, "", "" )
	END_SHADER_PARAMS

	SHADER_INIT
	{
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, 0, 0 );

			int nViewModelPass = GetIntParam( VIEWMODEL, params );
			int nStaticCascade = GetIntParam( STATIC, params );
			int nCSMMode = GetIntParam( CSM_MODE, params );
			bool bEnableBlend = GetIntParam( ENABLE_BLEND, params ) != 0;

			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->EnableDepthTest( false );
			if ( bEnableBlend )
			{
				pShaderShadow->EnableBlending( true );
				pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
				pShaderShadow->BlendFunc( SHADER_BLEND_DST_COLOR, SHADER_BLEND_ZERO );
			}
			else
			{
				pShaderShadow->EnableBlending( false );
				pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
				pShaderShadow->BlendFunc( SHADER_BLEND_ONE, SHADER_BLEND_ZERO );
			}
			pShaderShadow->SetShadowDepthFiltering( SHADER_SAMPLER1 );

			DECLARE_STATIC_VERTEX_SHADER( csmshadowbuffer_vs30 );
			SET_STATIC_VERTEX_SHADER( csmshadowbuffer_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( csmshadowbuffer_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( STATIC_CASCADE, nStaticCascade );
			SET_STATIC_PIXEL_SHADER_COMBO( VIEWMODEL, nViewModelPass );
			SET_STATIC_PIXEL_SHADER_COMBO( CASCADE_SIZE, 3 );
			SET_STATIC_PIXEL_SHADER_COMBO( CSM_MODE, nCSMMode );
			SET_STATIC_PIXEL_SHADER( csmshadowbuffer_ps30 );
		}
		if ( !pShaderAPI || !g_pConfig->bEditMode )
		{
			DYNAMIC_STATE
			{
				ITexture *pDepthTextureAtlas = NULL;
				const CascadedShadowMappingState_t &cascadeState = pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, false );
				pShaderAPI->SetPixelShaderConstant( 65, cascadeState.m_vLightDir.Base(), 33 );

				if ( g_pHardwareConfig->GetDXSupportLevel() >= 95 )
				{
					DECLARE_DYNAMIC_VERTEX_SHADER( csmshadowbuffer_vs30 );
					SET_DYNAMIC_VERTEX_SHADER( csmshadowbuffer_vs30 );

					DECLARE_DYNAMIC_PIXEL_SHADER( csmshadowbuffer_ps30 );
					SET_DYNAMIC_PIXEL_SHADER( csmshadowbuffer_ps30 );
				}

				BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGBufferTexDepth(), -1 );
				BindTexture( SHADER_SAMPLER1, pDepthTextureAtlas, -1 );
			}
			Draw();
		}
	}
END_SHADER
