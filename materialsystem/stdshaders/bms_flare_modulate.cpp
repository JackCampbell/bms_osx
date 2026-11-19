//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Lens flare modulation with an optional dirt texture
//
//=============================================================================//

#include "BaseVSShader.h"

#include "screenspaceeffect_vs20.inc"
#include "bms_flare_modulate_ps20.inc"
#include "bms_flare_modulate_ps20b.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( bms_flare_modulate, "Help for bms_flare_modulate" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BASETEXTURE, SHADER_PARAM_TYPE_TEXTURE, "_rt_FullFrameFB", "" )
		SHADER_PARAM( DIRTTEXTURE, SHADER_PARAM_TYPE_TEXTURE, "", "" )
		SHADER_PARAM( MODULATE_INTENSITY, SHADER_PARAM_TYPE_FLOAT, "1", "" )
	END_SHADER_PARAMS

	SHADER_FALLBACK
	{
		if ( g_pHardwareConfig->GetDXSupportLevel() < 90 )
		{
			return "Wireframe";
		}
		return 0;
	}

	SHADER_DRAW
	{
		bool hasDirtTexture = params[DIRTTEXTURE]->IsTexture();

		SHADOW_STATE
		{
			SetInitialShadowState();

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			if ( hasDirtTexture )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			}
			pShaderShadow->EnableSRGBWrite( true );

			int fmt = VERTEX_POSITION;
			pShaderShadow->VertexShaderVertexFormat( fmt, 1, 0, 0 );

			DECLARE_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );
			SET_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );

			if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
			{
				DECLARE_STATIC_PIXEL_SHADER( bms_flare_modulate_ps20b );
				SET_STATIC_PIXEL_SHADER_COMBO( DIRT, hasDirtTexture );
				SET_STATIC_PIXEL_SHADER( bms_flare_modulate_ps20b );
			}
			else
			{
				DECLARE_STATIC_PIXEL_SHADER( bms_flare_modulate_ps20 );
				SET_STATIC_PIXEL_SHADER_COMBO( DIRT, hasDirtTexture );
				SET_STATIC_PIXEL_SHADER( bms_flare_modulate_ps20 );
			}
		}

		DYNAMIC_STATE
		{
			BindTexture( SHADER_SAMPLER0, BASETEXTURE, -1 );
			if ( hasDirtTexture )
			{
				BindTexture( SHADER_SAMPLER1, DIRTTEXTURE, -1 );
			}

			DECLARE_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );
			SET_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );

			if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( bms_flare_modulate_ps20b );
				SET_DYNAMIC_PIXEL_SHADER( bms_flare_modulate_ps20b );
			}
			else
			{
				DECLARE_DYNAMIC_PIXEL_SHADER( bms_flare_modulate_ps20 );
				SET_DYNAMIC_PIXEL_SHADER( bms_flare_modulate_ps20 );
			}

			float vParams[4];
			memset( vParams, 0, sizeof( vParams ) );
			vParams[0] = params[MODULATE_INTENSITY]->GetFloatValue();
			pShaderAPI->SetPixelShaderConstant( 0, vParams, 1 );
		}
		Draw();
	}

	SHADER_INIT_PARAMS()
	{
		if ( !params[MODULATE_INTENSITY]->IsDefined() )
		{
			params[MODULATE_INTENSITY]->SetFloatValue( 1.0f );
		}
	}

	SHADER_INIT
	{
		if ( params[BASETEXTURE]->IsDefined() )
		{
			LoadTexture( BASETEXTURE );
		}
		if ( params[DIRTTEXTURE]->IsDefined() )
		{
			LoadTexture( DIRTTEXTURE );
		}
	}
END_SHADER
