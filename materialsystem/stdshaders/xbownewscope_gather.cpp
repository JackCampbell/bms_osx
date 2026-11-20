//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crossbow scope gather pass
//
//=============================================================================//

#include "BaseVSShader.h"

#include "xbownewscope_gather_vs30.inc"
#include "xbownewscope_gather_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( xbownewscope_gather, "Help for xbownewscope_gather", SHADER_NOT_EDITABLE )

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
			pShaderShadow->EnableSRGBWrite( true );
			pShaderShadow->EnableDepthTest( false );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			pShaderShadow->EnableAlphaTest( true );
			pShaderShadow->EnableAlphaWrites( false );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, false );

			DECLARE_STATIC_VERTEX_SHADER( xbownewscope_gather_vs30 );
			SET_STATIC_VERTEX_SHADER( xbownewscope_gather_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( xbownewscope_gather_ps30 );
			SET_STATIC_PIXEL_SHADER( xbownewscope_gather_ps30 );
		}
		DYNAMIC_STATE
		{
			DECLARE_DYNAMIC_VERTEX_SHADER( xbownewscope_gather_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( xbownewscope_gather_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( xbownewscope_gather_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( xbownewscope_gather_ps30 );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGodRayBackBuffer(), 0 );
			BindTexture( SHADER_SAMPLER1, pShaderAPI->GetGodRayMask(), 0 );
			BindTexture( SHADER_SAMPLER2, pShaderAPI->GetGodRayBlur(), 0 );

			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			pShaderAPI->SetPixelShaderConstant( 10, state.m_Light.m_vecLightShadowRect[0].Base(), 1 );
		}
		Draw();
	}
END_SHADER
