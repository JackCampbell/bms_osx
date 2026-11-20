//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Copies the G-buffer depth into the depth buffer
//
//=============================================================================//

#include "BaseVSShader.h"

#include "depthCopy_ps30.inc"
#include "depthCopy_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( depthcopy, "Help for depthcopy", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( WRITE_COLOR_MODE, SHADER_PARAM_TYPE_INTEGER, "0", "0: NO 1:Yes" )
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
			int nWriteColorMode = GetIntParam( WRITE_COLOR_MODE, params, 0 );

			int nTexCoordDimensions[] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, nTexCoordDimensions, 0 );

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableDepthTest( true );
			pShaderShadow->EnableDepthWrites( true );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			pShaderShadow->EnableSRGBWrite( false );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );

			DECLARE_STATIC_VERTEX_SHADER( depthcopy_vs30 );
			SET_STATIC_VERTEX_SHADER( depthcopy_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( depthcopy_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( WRITE_HARDCODED_COLOR, nWriteColorMode );
			SET_STATIC_PIXEL_SHADER( depthcopy_ps30 );
		}
		DYNAMIC_STATE
		{
			DECLARE_DYNAMIC_VERTEX_SHADER( depthcopy_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( depthcopy_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( depthcopy_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( depthcopy_ps30 );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGBufferTexDepth(), 0 );

			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			pShaderAPI->SetVertexShaderConstant( 10, state.m_Light.m_vecLightShadowRect[0].Base(), 1 );

			pShaderAPI->SetAutoConstantsEnabledDisabled( true );
		}
		Draw();
	}
END_SHADER
