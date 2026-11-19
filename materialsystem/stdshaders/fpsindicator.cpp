//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Frame rate indicator overlay (copyshader in FPS mode)
//
//=============================================================================//

#include "BaseVSShader.h"

#include "copyshader_vs30.inc"
#include "copyshader_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( fpsindicator, "Help for fpsindicator", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( COPY_PARTIAL, SHADER_PARAM_TYPE_INTEGER, "0", "COPY_PARTIAL" )
		SHADER_PARAM( COPY_ALPHA, SHADER_PARAM_TYPE_INTEGER, "0", "COPY_ALPHA" )
		SHADER_PARAM( ALPHA_TEST, SHADER_PARAM_TYPE_INTEGER, "0", "ALPHA_TEST" )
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
			int nCopyPartial = 0;
			int nCopyAlpha = 0;
			int nAlphaTest = GetIntParam( ALPHA_TEST, params, 0 );
			int nFPSMode = 1;

			int nTexCoordDimensions[] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, nTexCoordDimensions, 0 );

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableSRGBWrite( false );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableBlending( true );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->BlendFunc( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );
			pShaderShadow->EnableDepthTest( false );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			pShaderShadow->EnableAlphaTest( false );
			pShaderShadow->EnableAlphaWrites( false );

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

			GPU_GodRayState_t state = pShaderAPI->GetGodRayState();
			const float *pColor = ( const float * )state.m_nData4;
			float vColor[4] = { pColor[0], pColor[1], pColor[2], pColor[3] };
			pShaderAPI->SetPixelShaderConstant( 10, vColor, 1 );
		}
		Draw();
	}
END_SHADER
