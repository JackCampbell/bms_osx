//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Final bloom combine with sharpening and vignette
//
//=============================================================================//

#include "BaseVSShader.h"

#include "screenspaceeffect_vs30.inc"
#include "blurcombine_final_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( blurcombine_final, "Help for blurcombine_final", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( BLOOMTEXTURE, SHADER_PARAM_TYPE_TEXTURE, "", "" )
		SHADER_PARAM( SHARPNESS, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( VIGNETTE_MIN_BRIGHT, SHADER_PARAM_TYPE_FLOAT, "1", "" )
		SHADER_PARAM( VIGNETTE_POWER, SHADER_PARAM_TYPE_FLOAT, "4", "" )
		SHADER_PARAM( EDGE_SOFTNESS, SHADER_PARAM_TYPE_FLOAT, "0", "" )
		SHADER_PARAM( BLOOMAMOUNT, SHADER_PARAM_TYPE_FLOAT, "1.0", "" )
		SHADER_PARAM( BLOOMEXPONENT, SHADER_PARAM_TYPE_FLOAT, "2.0", "" )
		SHADER_PARAM( ALPHASHARPENFACTOR, SHADER_PARAM_TYPE_FLOAT, "0.0", "" )
	END_SHADER_PARAMS

	SHADER_INIT
	{
		if ( params[BASETEXTURE]->IsDefined() )
		{
			LoadTexture( BASETEXTURE );
		}
		if ( params[BLOOMTEXTURE]->IsDefined() )
		{
			LoadTexture( BLOOMTEXTURE );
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

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			int fmt = VERTEX_POSITION;
			pShaderShadow->VertexShaderVertexFormat( fmt, 1, 0, 0 );
			pShaderShadow->EnableSRGBWrite( true );

			DECLARE_STATIC_VERTEX_SHADER( screenspaceeffect_vs30 );
			SET_STATIC_VERTEX_SHADER( screenspaceeffect_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( blurcombine_final_ps30 );
			SET_STATIC_PIXEL_SHADER( blurcombine_final_ps30 );
		}

		DYNAMIC_STATE
		{
			float c0[4];
			float c1[4];
			memset( c0, 0, sizeof( c0 ) );
			c0[0] = params[SHARPNESS]->GetFloatValue();
			c0[2] = params[BLOOMAMOUNT]->GetFloatValue();
			c0[3] = params[ALPHASHARPENFACTOR]->GetFloatValue();
			c1[0] = params[BLOOMEXPONENT]->GetFloatValue();
			c1[1] = params[VIGNETTE_MIN_BRIGHT]->GetFloatValue();
			c1[2] = params[VIGNETTE_POWER]->GetFloatValue();
			c1[3] = params[EDGE_SOFTNESS]->GetFloatValue();
			pShaderAPI->SetPixelShaderConstant( 0, c0, 1 );
			pShaderAPI->SetPixelShaderConstant( 1, c1, 1 );

			BindTexture( SHADER_SAMPLER0, BASETEXTURE, -1 );
			BindTexture( SHADER_SAMPLER1, BLOOMTEXTURE, -1 );

			ITexture *pSrcTexture = params[BASETEXTURE]->GetTextureValue();
			ITexture *pBloomTexture = params[BLOOMTEXTURE]->GetTextureValue();
			float vTexelSizes[4];
			vTexelSizes[0] = 1.0 / pSrcTexture->GetActualWidth();
			vTexelSizes[1] = 1.0 / pSrcTexture->GetActualHeight();
			vTexelSizes[2] = 1.0 / pBloomTexture->GetActualWidth();
			vTexelSizes[3] = 1.0 / pBloomTexture->GetActualHeight();
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, vTexelSizes, 1 );

			DECLARE_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( screenspaceeffect_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( blurcombine_final_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( blurcombine_final_ps30 );
		}
		Draw();
	}
END_SHADER
