//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Lens flare source threshold
//
//=============================================================================//

#include "BaseVSShader.h"

#include "screenspaceeffect_vs20.inc"
#include "bms_flare_threshold_ps20.inc"
#include "bms_flare_threshold_ps20b.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( bms_flare_Threshold, "Help for bms_flare_Threshold" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BASETEXTURE, SHADER_PARAM_TYPE_TEXTURE, "_rt_FullFrameFB", "" )
		SHADER_PARAM( RGB_THRESHOLDR, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( RGB_THRESHOLDG, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( RGB_THRESHOLDB, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( RGB_THRESHOLDA, SHADER_PARAM_TYPE_FLOAT, "1", "" )
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
		if ( !params[RGB_THRESHOLDR]->IsDefined() )
		{
			params[RGB_THRESHOLDR]->SetFloatValue( 1.0f );
		}
		if ( !params[RGB_THRESHOLDG]->IsDefined() )
		{
			params[RGB_THRESHOLDG]->SetFloatValue( 1.0f );
		}
		if ( !params[RGB_THRESHOLDB]->IsDefined() )
		{
			params[RGB_THRESHOLDB]->SetFloatValue( 1.0f );
		}
		if ( !params[RGB_THRESHOLDA]->IsDefined() )
		{
			params[RGB_THRESHOLDA]->SetFloatValue( 1.0f );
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
	}

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			int fmt = VERTEX_POSITION;
			pShaderShadow->VertexShaderVertexFormat( fmt, 1, 0, 0 );
			pShaderShadow->EnableSRGBWrite( true );

			DECLARE_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );
			SET_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );

			if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
			{
				DECLARE_STATIC_PIXEL_SHADER( bms_flare_threshold_ps20b );
				SET_STATIC_PIXEL_SHADER( bms_flare_threshold_ps20b );
			}
			else
			{
				DECLARE_STATIC_PIXEL_SHADER( bms_flare_threshold_ps20 );
				SET_STATIC_PIXEL_SHADER( bms_flare_threshold_ps20 );
			}
		}

		DYNAMIC_STATE
		{
			pShaderAPI->SetDefaultState();

			BindTexture( SHADER_SAMPLER0, BASETEXTURE, -1 );

			DECLARE_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );
			SET_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );

			if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( bms_flare_threshold_ps20b );
				SET_DYNAMIC_PIXEL_SHADER( bms_flare_threshold_ps20b );
			}
			else
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( bms_flare_threshold_ps20 );
				SET_DYNAMIC_PIXEL_SHADER( bms_flare_threshold_ps20 );
			}

			float vThreshold[4];
			vThreshold[0] = params[RGB_THRESHOLDR]->GetFloatValue();
			vThreshold[1] = params[RGB_THRESHOLDG]->GetFloatValue();
			vThreshold[2] = params[RGB_THRESHOLDB]->GetFloatValue();
			vThreshold[3] = params[RGB_THRESHOLDA]->GetFloatValue();
			pShaderAPI->SetPixelShaderConstant( 0, vThreshold, 1 );
		}
		Draw();
	}
END_SHADER
