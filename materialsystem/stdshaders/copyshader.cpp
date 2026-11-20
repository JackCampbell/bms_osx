//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Full screen copy of the G-buffer depth texture
//
//=============================================================================//

#include "BaseVSShader.h"

#include "copyshader_vs30.inc"
#include "copyshader_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( copyshader, "Help for copyshader", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( COPY_PARTIAL, SHADER_PARAM_TYPE_INTEGER, "0", "" )
		SHADER_PARAM( COPY_ALPHA, SHADER_PARAM_TYPE_INTEGER, "0", "" )
		SHADER_PARAM( ALPHA_TEST, SHADER_PARAM_TYPE_INTEGER, "0", "" )
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT
	{
	}

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			int nCopyPartial = GetIntParam( COPY_PARTIAL, params, 0 );
			int nCopyAlpha = GetIntParam( COPY_ALPHA, params, 0 );
			int nAlphaTest = GetIntParam( ALPHA_TEST, params, 0 );
			int nFPSMode = 0;

			int nTexCoordDimensions[] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, nTexCoordDimensions, 0 );

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableSRGBWrite( false );
			if ( nCopyAlpha )
			{
				pShaderShadow->EnableAlphaWrites( true );
			}
			else
			{
				pShaderShadow->EnableAlphaWrites( false );
			}

			pShaderShadow->EnableBlending( false );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->BlendFunc( SHADER_BLEND_ONE, SHADER_BLEND_ZERO );
			pShaderShadow->EnableDepthTest( false );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );

			if ( nAlphaTest == 2 )
			{
				pShaderShadow->AlphaFunc( SHADER_ALPHAFUNC_GEQUAL, 0.01f );
				pShaderShadow->EnableBlending( true );
				pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
				pShaderShadow->BlendFunc( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );
				nAlphaTest = 0;
			}
			else
			{
				pShaderShadow->EnableAlphaTest( false );
			}

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );

			DECLARE_STATIC_VERTEX_SHADER( copyshader_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( COPY_PARTIAL, nCopyPartial );
			SET_STATIC_VERTEX_SHADER( copyshader_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( copyshader_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( COPY_ALPHA, nCopyAlpha );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHA_TEST, nAlphaTest );
			SET_STATIC_PIXEL_SHADER_COMBO( FPSMODE, nFPSMode );
			SET_STATIC_PIXEL_SHADER( copyshader_ps30 );
		}
		DYNAMIC_STATE
		{
			DECLARE_DYNAMIC_VERTEX_SHADER( copyshader_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( copyshader_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( copyshader_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( copyshader_ps30 );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGBufferTexDepth(), 0 );

			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			pShaderAPI->SetVertexShaderConstant( 10, state.m_Light.m_vecLightShadowRect[0].Base(), 1 );
		}
		Draw();
	}
END_SHADER
