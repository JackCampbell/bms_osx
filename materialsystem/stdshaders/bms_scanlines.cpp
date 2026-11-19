//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: HUD scanline effect (dark and light passes)
//
//=============================================================================//

#include "BaseVSShader.h"

#include "screenspaceeffect_vs20.inc"
#include "bms_scanlines_ps20.inc"
#include "bms_scanlines_ps20b.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( BMS_Scanlines, "Help for BMS_Scanlines", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BLURTEXTURE, SHADER_PARAM_TYPE_TEXTURE, "_rt_SmallFB0", "" )
		SHADER_PARAM( SOLIDTEXTURE, SHADER_PARAM_TYPE_TEXTURE, "_rt_Hud", "" )
		SHADER_PARAM( SCANLINETEXTURE, SHADER_PARAM_TYPE_TEXTURE, "_rt_Hud", "" )
		SHADER_PARAM( SCANLINESIZERATIO, SHADER_PARAM_TYPE_INTEGER, "128", "" )
		SHADER_PARAM( SCANLINEVERTICALSCROLL, SHADER_PARAM_TYPE_FLOAT, "0", "" )
		SHADER_PARAM( SCANLINEVERTICALSCALE, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( SCANLINECOLORBOOST, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( DARKPASSDIMSCALE, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( DARKPASSLUMINANCEPOW, SHADER_PARAM_TYPE_FLOAT, "0.8", "" )
		SHADER_PARAM( LIGHTPASS, SHADER_PARAM_TYPE_BOOL, "1", "" )
		SHADER_PARAM( DARKPASS, SHADER_PARAM_TYPE_BOOL, "1", "" )
	END_SHADER_PARAMS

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
		if ( params[BLURTEXTURE]->IsDefined() )
		{
			LoadTexture( BLURTEXTURE );
		}
		if ( params[SOLIDTEXTURE]->IsDefined() )
		{
			LoadTexture( SOLIDTEXTURE );
		}
		if ( params[SCANLINETEXTURE]->IsDefined() )
		{
			LoadTexture( SCANLINETEXTURE );
		}
		if ( !params[DARKPASSDIMSCALE]->IsDefined() )
		{
			params[DARKPASSDIMSCALE]->SetFloatValue( 1.0f );
		}
		if ( !params[SCANLINECOLORBOOST]->IsDefined() )
		{
			params[SCANLINECOLORBOOST]->SetFloatValue( 1.0f );
		}
		if ( !params[DARKPASSLUMINANCEPOW]->IsDefined() )
		{
			params[DARKPASSLUMINANCEPOW]->SetFloatValue( 0.8f );
		}
		if ( !params[LIGHTPASS]->IsDefined() )
		{
			params[LIGHTPASS]->SetIntValue( 1 );
		}
		if ( !params[DARKPASS]->IsDefined() )
		{
			params[DARKPASS]->SetIntValue( 1 );
		}
		if ( !params[SCANLINESIZERATIO]->IsDefined() )
		{
			params[SCANLINESIZERATIO]->SetIntValue( 128 );
		}
		if ( !params[SCANLINEVERTICALSCROLL]->IsDefined() )
		{
			params[SCANLINEVERTICALSCROLL]->SetFloatValue( 0.0f );
		}
		if ( !params[SCANLINEVERTICALSCALE]->IsDefined() )
		{
			params[SCANLINEVERTICALSCALE]->SetFloatValue( 1.0f );
		}
	}

	SHADER_DRAW
	{
		if ( params[DARKPASS]->GetIntValue() )
		{
			SHADOW_STATE
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );
				pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
				pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, true );
				int fmt = VERTEX_POSITION;
				pShaderShadow->VertexShaderVertexFormat( fmt, 1, 0, 0 );
				pShaderShadow->EnableAlphaTest( true );
				pShaderShadow->AlphaFunc( SHADER_ALPHAFUNC_GEQUAL, 0.0f );
				EnableAlphaBlending( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );

				DECLARE_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );
				SET_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );

				if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
				{
					DECLARE_STATIC_PIXEL_SHADER( bms_scanlines_ps20b );
					SET_STATIC_PIXEL_SHADER( bms_scanlines_ps20b );
				}
				else
				{
					DECLARE_STATIC_PIXEL_SHADER( bms_scanlines_ps20 );
					SET_STATIC_PIXEL_SHADER( bms_scanlines_ps20 );
				}

				pShaderShadow->EnableSRGBWrite( false );
			}
			DYNAMIC_STATE
			{
				BindTexture( SHADER_SAMPLER0, BLURTEXTURE, -1 );
				BindTexture( SHADER_SAMPLER1, SOLIDTEXTURE, -1 );
				BindTexture( SHADER_SAMPLER2, SCANLINETEXTURE, -1 );

				DECLARE_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );
				SET_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );

				float flVerticalScroll = params[SCANLINEVERTICALSCROLL]->GetFloatValue();
				bool bIsDarkPass = true;

				if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
				{
					DECLARE_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20b );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( DARKPASS, bIsDarkPass );
					SET_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20b );
				}
				else
				{
					DECLARE_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20 );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( DARKPASS, bIsDarkPass );
					SET_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20 );
				}

				int nWidth, nHeight;
				pShaderAPI->GetBackBufferDimensions( nWidth, nHeight );
				float flVerticalScale = params[SCANLINEVERTICALSCALE]->GetFloatValue();

				float vScanlineParams[4];
				vScanlineParams[0] = nWidth * flVerticalScale;
				vScanlineParams[1] = ( nHeight / params[SCANLINESIZERATIO]->GetIntValue() ) * flVerticalScale;
				vScanlineParams[2] = pShaderAPI->CurrentTime() * flVerticalScroll;
				vScanlineParams[3] = params[SCANLINECOLORBOOST]->GetFloatValue();
				pShaderAPI->SetPixelShaderConstant( 0, vScanlineParams, 1 );

				float vDarkPassParams[4];
				memset( vDarkPassParams, 0, sizeof( vDarkPassParams ) );
				vDarkPassParams[0] = params[DARKPASSDIMSCALE]->GetFloatValue();
				vDarkPassParams[1] = params[DARKPASSLUMINANCEPOW]->GetFloatValue();
				pShaderAPI->SetPixelShaderConstant( 1, vDarkPassParams, 1 );
			}
			Draw();
		}

		if ( !params[LIGHTPASS]->GetIntValue() )
			return;

		{
			SHADOW_STATE
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );
				pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
				pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, true );
				int fmt = VERTEX_POSITION;
				pShaderShadow->VertexShaderVertexFormat( fmt, 1, 0, 0 );
				EnableAlphaBlending( SHADER_BLEND_ONE, SHADER_BLEND_ONE );

				DECLARE_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );
				SET_STATIC_VERTEX_SHADER( screenspaceeffect_vs20 );

				if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
				{
					DECLARE_STATIC_PIXEL_SHADER( bms_scanlines_ps20b );
					SET_STATIC_PIXEL_SHADER( bms_scanlines_ps20b );
				}
				else
				{
					DECLARE_STATIC_PIXEL_SHADER( bms_scanlines_ps20 );
					SET_STATIC_PIXEL_SHADER( bms_scanlines_ps20 );
				}

				pShaderShadow->EnableSRGBWrite( true );
			}
			DYNAMIC_STATE
			{
				BindTexture( SHADER_SAMPLER0, BLURTEXTURE, -1 );
				BindTexture( SHADER_SAMPLER1, SOLIDTEXTURE, -1 );
				BindTexture( SHADER_SAMPLER2, SCANLINETEXTURE, -1 );

				DECLARE_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );
				SET_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs20 );

				float flVerticalScroll = params[SCANLINEVERTICALSCROLL]->GetFloatValue();
				bool bIsDarkPass = false;

				if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
				{
					DECLARE_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20b );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( DARKPASS, bIsDarkPass );
					SET_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20b );
				}
				else
				{
					DECLARE_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20 );
					SET_DYNAMIC_PIXEL_SHADER_COMBO( DARKPASS, bIsDarkPass );
					SET_DYNAMIC_PIXEL_SHADER( bms_scanlines_ps20 );
				}

				int nWidth, nHeight;
				pShaderAPI->GetBackBufferDimensions( nWidth, nHeight );
				float flVerticalScale = params[SCANLINEVERTICALSCALE]->GetFloatValue();

				float vScanlineParams[4];
				vScanlineParams[0] = nWidth * flVerticalScale;
				vScanlineParams[1] = ( nHeight / params[SCANLINESIZERATIO]->GetIntValue() ) * flVerticalScale;
				vScanlineParams[2] = pShaderAPI->CurrentTime() * flVerticalScroll;
				vScanlineParams[3] = params[SCANLINECOLORBOOST]->GetFloatValue();
				pShaderAPI->SetPixelShaderConstant( 0, vScanlineParams, 1 );
			}
			Draw();
		}
	}
END_SHADER
