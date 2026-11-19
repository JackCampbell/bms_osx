//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Screen-space chromatic aberration and film noise
//
//=============================================================================//

#include "BaseVSShader.h"

#include "screenspaceeffect_vs20.inc"
#include "bms_postprocess_ps20.inc"
#include "bms_postprocess_ps20b.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( BMS_PostProcess, "Help for BMS_PostProcess" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BASETEXTURE, SHADER_PARAM_TYPE_TEXTURE, "_rt_FullFrameFB", "" )
		SHADER_PARAM( CHROMATIC_ENABLE, SHADER_PARAM_TYPE_BOOL, "0", "" )
		SHADER_PARAM( CHROMATIC_LENS_DISTORTION, SHADER_PARAM_TYPE_FLOAT, "-0.15", "" )
		SHADER_PARAM( CHROMATIC_CUBIC_DISTORTION, SHADER_PARAM_TYPE_FLOAT, "0.15", "" )
		SHADER_PARAM( CHROMATIC_SCALE, SHADER_PARAM_TYPE_FLOAT, "1.0", "" )
		SHADER_PARAM( CHROMATIC_STRENGTH, SHADER_PARAM_TYPE_FLOAT, "0", "" )
		SHADER_PARAM( CHROMATIC_DISPERTIONRC, SHADER_PARAM_TYPE_FLOAT, "0.0", "" )
		SHADER_PARAM( CHROMATIC_DISPERTIONBY, SHADER_PARAM_TYPE_FLOAT, "0.0", "" )
		SHADER_PARAM( NOISE_ENABLE, SHADER_PARAM_TYPE_BOOL, "0", "" )
		SHADER_PARAM( NOISE_STRENGTH, SHADER_PARAM_TYPE_FLOAT, "0", "" )
		SHADER_PARAM( NOISE_RANGE, SHADER_PARAM_TYPE_FLOAT, "0.3", "" )
		SHADER_PARAM( NOISE_LUMINANCE_WEIGHT, SHADER_PARAM_TYPE_FLOAT, "0.3", "" )
		SHADER_PARAM( NOISE_TEXTURE, SHADER_PARAM_TYPE_TEXTURE, "", "" )
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
		if ( !params[CHROMATIC_ENABLE]->IsDefined() )
		{
			params[CHROMATIC_ENABLE]->SetIntValue( 0 );
		}
		if ( !params[CHROMATIC_LENS_DISTORTION]->IsDefined() )
		{
			params[CHROMATIC_LENS_DISTORTION]->SetFloatValue( -0.15f );
		}
		if ( !params[CHROMATIC_CUBIC_DISTORTION]->IsDefined() )
		{
			params[CHROMATIC_CUBIC_DISTORTION]->SetFloatValue( 0.15f );
		}
		if ( !params[CHROMATIC_STRENGTH]->IsDefined() )
		{
			params[CHROMATIC_STRENGTH]->SetFloatValue( 0.0f );
		}
		if ( !params[CHROMATIC_DISPERTIONRC]->IsDefined() )
		{
			params[CHROMATIC_DISPERTIONRC]->SetFloatValue( 0.0f );
		}
		if ( !params[CHROMATIC_DISPERTIONBY]->IsDefined() )
		{
			params[CHROMATIC_DISPERTIONBY]->SetFloatValue( 0.0f );
		}
		if ( !params[NOISE_ENABLE]->IsDefined() )
		{
			params[NOISE_ENABLE]->SetIntValue( 0 );
		}
		if ( !params[NOISE_STRENGTH]->IsDefined() )
		{
			params[NOISE_STRENGTH]->SetFloatValue( 0.0f );
		}
		if ( !params[NOISE_RANGE]->IsDefined() )
		{
			params[NOISE_RANGE]->SetFloatValue( 0.3f );
		}
		if ( !params[NOISE_LUMINANCE_WEIGHT]->IsDefined() )
		{
			params[NOISE_LUMINANCE_WEIGHT]->SetFloatValue( 0.2f );
		}
	}

	SHADER_FALLBACK
	{
		if ( g_pHardwareConfig->GetDXSupportLevel() < 90 )
		{
			return "Wireframe";
		}
		return 0;
	}

	SHADER_INIT
	{
		if ( params[BASETEXTURE]->IsDefined() )
		{
			LoadTexture( BASETEXTURE );
		}
		if ( params[NOISE_TEXTURE]->IsDefined() )
		{
			LoadTexture( NOISE_TEXTURE );
		}
	}

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->EnableAlphaTest( IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) );
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			int fmt = VERTEX_POSITION;
			pShaderShadow->VertexShaderVertexFormat( fmt, 1, 0, 0 );

			DECLARE_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );
			SET_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );

			if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
			{
				DECLARE_STATIC_PIXEL_SHADER( bms_postprocess_ps20b );
				SET_STATIC_PIXEL_SHADER( bms_postprocess_ps20b );
			}
			else
			{
				DECLARE_STATIC_PIXEL_SHADER( bms_postprocess_ps20 );
				SET_STATIC_PIXEL_SHADER( bms_postprocess_ps20 );
			}
		}

		DYNAMIC_STATE
		{
			BindTexture( SHADER_SAMPLER0, BASETEXTURE, -1 );
			BindTexture( SHADER_SAMPLER1, NOISE_TEXTURE, -1 );

			bool bChromaticEnabled = params[CHROMATIC_ENABLE]->GetIntValue() && params[CHROMATIC_STRENGTH]->GetFloatValue() > 0.0f;
			bool bChromaticDispertion = bChromaticEnabled && params[CHROMATIC_DISPERTIONRC]->GetFloatValue() != 0.0f && params[CHROMATIC_DISPERTIONBY]->GetFloatValue() != 0.0f;
			bool bChromaticCubicDistortion = bChromaticEnabled && params[CHROMATIC_CUBIC_DISTORTION]->GetFloatValue() != 0.0f;

			bool bNoiseEnabled = params[NOISE_ENABLE]->GetIntValue() && params[NOISE_TEXTURE]->IsTexture() && params[NOISE_STRENGTH]->GetFloatValue() > 0.0f;

			DECLARE_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );
			SET_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );

			if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( bms_postprocess_ps20b );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( CHROMATIC_ENABLED, bChromaticEnabled );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( CHROMATIC_DISPERTION, bChromaticDispertion );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( CHROMATIC_CUBIC_DISTORTION, bChromaticCubicDistortion );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( NOISE_ENABLE, bNoiseEnabled );
				SET_DYNAMIC_PIXEL_SHADER( bms_postprocess_ps20b );
			}
			else
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( bms_postprocess_ps20 );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( CHROMATIC_ENABLED, bChromaticEnabled );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( CHROMATIC_DISPERTION, bChromaticDispertion );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( CHROMATIC_CUBIC_DISTORTION, bChromaticCubicDistortion );
				SET_DYNAMIC_PIXEL_SHADER_COMBO( NOISE_ENABLE, bNoiseEnabled );
				SET_DYNAMIC_PIXEL_SHADER( bms_postprocess_ps20 );
			}

			float vChromaticParams[4];
			vChromaticParams[0] = params[CHROMATIC_LENS_DISTORTION]->GetFloatValue();
			vChromaticParams[1] = params[CHROMATIC_CUBIC_DISTORTION]->GetFloatValue();
			vChromaticParams[2] = params[CHROMATIC_DISPERTIONRC]->GetFloatValue();
			vChromaticParams[3] = params[CHROMATIC_DISPERTIONBY]->GetFloatValue();
			pShaderAPI->SetPixelShaderConstant( 0, vChromaticParams, 1 );

			float vChromaticScale[4];
			memset( vChromaticScale, 0, sizeof( vChromaticScale ) );
			vChromaticScale[0] = params[CHROMATIC_SCALE]->GetFloatValue();
			vChromaticScale[1] = params[CHROMATIC_STRENGTH]->GetFloatValue();
			pShaderAPI->SetPixelShaderConstant( 1, vChromaticScale, 1 );

			float vNoiseParams[4] = { 0.0f };
			vNoiseParams[0] = params[NOISE_STRENGTH]->GetFloatValue();
			vNoiseParams[1] = params[NOISE_RANGE]->GetFloatValue();
			vNoiseParams[2] = params[NOISE_LUMINANCE_WEIGHT]->GetFloatValue();
			float flTime = pShaderAPI->CurrentTime();
			vNoiseParams[3] = flTime - ( int )( flTime * 0.001f ) * 1000.0f;
			pShaderAPI->SetPixelShaderConstant( 2, vNoiseParams, 1 );
		}
		Draw();
	}
END_SHADER
