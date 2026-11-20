//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: God ray mask blur
//
//=============================================================================//

#include "BaseVSShader.h"

#include "grblur_ps20.inc"
#include "grblur_ps30.inc"
#include "grblur_vs20.inc"
#include "grblur_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( grblur, "Help for grblur", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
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
			int nTexCoordDimensions[] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, nTexCoordDimensions, 0 );

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableDepthTest( false );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			pShaderShadow->EnableSRGBWrite( false );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );

			DECLARE_STATIC_VERTEX_SHADER( grblur_vs30 );
			SET_STATIC_VERTEX_SHADER( grblur_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( grblur_ps30 );
			SET_STATIC_PIXEL_SHADER( grblur_ps30 );
		}
		DYNAMIC_STATE
		{
			GPU_GodRayState_t state = pShaderAPI->GetGodRayState();

			DECLARE_DYNAMIC_VERTEX_SHADER( grblur_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( grblur_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( grblur_ps30 );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( NUM_SAMPLES_COUNT_COMBO, state._nBlurSampleCombo );
			SET_DYNAMIC_PIXEL_SHADER( grblur_ps30 );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGodRayMask(), 0 );

			pShaderAPI->SetPixelShaderConstant( 9, &state.m_flDensity, 8 );

			float vParams[4] = { state.m_flData1, 0.0f, 0.0f, 0.0f };
			pShaderAPI->SetVertexShaderConstant( 27, vParams, 1 );
		}
		Draw();
	}
END_SHADER
