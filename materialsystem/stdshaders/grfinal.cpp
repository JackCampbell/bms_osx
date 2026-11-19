//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: God ray composite
//
//=============================================================================//

#include "BaseVSShader.h"

#include "grfinal_ps30.inc"
#include "grfinal_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( grfinal, "Help for grfinal", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( LightType, SHADER_PARAM_TYPE_INTEGER, "0", "LightType" )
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
			int nLightType = GetIntParam( LightType, params, 0 );

			int nTexCoordDimensions[] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, nTexCoordDimensions, 0 );

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableBlending( true );
			pShaderShadow->BlendFunc( SHADER_BLEND_ONE, SHADER_BLEND_ONE );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->EnableDepthTest( false );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			pShaderShadow->EnableSRGBWrite( false );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, false );

			DECLARE_STATIC_VERTEX_SHADER( grfinal_vs30 );
			SET_STATIC_VERTEX_SHADER( grfinal_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( grfinal_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHT_TYPE, nLightType );
			SET_STATIC_PIXEL_SHADER( grfinal_ps30 );
		}
		DYNAMIC_STATE
		{
			GPU_GodRayState_t state = pShaderAPI->GetGodRayState();

			DECLARE_DYNAMIC_VERTEX_SHADER( grfinal_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( grfinal_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( grfinal_ps30 );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( WORLDSPACE, state.m_bWorldSpace ? 1 : 0 );
			SET_DYNAMIC_PIXEL_SHADER( grfinal_ps30 );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGodRayBackBuffer(), 0 );
			BindTexture( SHADER_SAMPLER1, pShaderAPI->GetGodRayBlur(), 0 );
			BindTexture( SHADER_SAMPLER2, pShaderAPI->GetGodRayMask(), 0 );

			pShaderAPI->SetPixelShaderConstant( 9, &state.m_flDensity, 8 );

			float vTime[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			vTime[0] = pShaderAPI->CurrentTime();
			pShaderAPI->SetPixelShaderConstant( 17, vTime, 1 );
		}
		Draw();
	}
END_SHADER
