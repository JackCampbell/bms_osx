//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: God ray occluder mask
//
//=============================================================================//

#include "BaseVSShader.h"

#include "grmask_ps20.inc"
#include "grmask_ps30.inc"
#include "grmask_vs20.inc"
#include "grmask_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( grmask, "Help for grmask", SHADER_NOT_EDITABLE )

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
			pShaderShadow->EnableDepthTest( true );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			pShaderShadow->EnableSRGBWrite( false );

			DECLARE_STATIC_VERTEX_SHADER( grmask_vs30 );
			SET_STATIC_VERTEX_SHADER( grmask_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( grmask_ps30 );
			SET_STATIC_PIXEL_SHADER( grmask_ps30 );
		}
		DYNAMIC_STATE
		{
			DECLARE_DYNAMIC_VERTEX_SHADER( grmask_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( grmask_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( grmask_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( grmask_ps30 );

			GPU_GodRayState_t state = pShaderAPI->GetGodRayState();
			float vParams[4] = { 0.0f, 0.0f, state.m_flData0, 0.0f };
			pShaderAPI->SetVertexShaderConstant( 27, vParams, 1 );
		}
		Draw();
	}
END_SHADER
