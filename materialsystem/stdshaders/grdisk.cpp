//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: God ray light disk
//
//=============================================================================//

#include "BaseVSShader.h"

#include "grdisk_ps30.inc"
#include "grdisk_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( grdisk, "Help for grdisk", SHADER_NOT_EDITABLE )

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
			int nTexCoordDimensions[] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, nTexCoordDimensions, 0 );
			pShaderShadow->SetDefaultState();

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableBlending( true );
			pShaderShadow->BlendFunc( SHADER_BLEND_ONE, SHADER_BLEND_ONE );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->EnableDepthTest( true );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			pShaderShadow->EnableSRGBWrite( false );

			DECLARE_STATIC_VERTEX_SHADER( grdisk_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( WORLDSPACE, 1 );
			SET_STATIC_VERTEX_SHADER( grdisk_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( grdisk_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHT_TYPE, 0 );
			SET_STATIC_PIXEL_SHADER( grdisk_ps30 );
		}
		DYNAMIC_STATE
		{
			DECLARE_DYNAMIC_VERTEX_SHADER( grdisk_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( grdisk_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( grdisk_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( grdisk_ps30 );

			GPU_GodRayState_t state = pShaderAPI->GetGodRayState();
			pShaderAPI->SetVertexShaderConstant( 14, ( float * )state.m_matWorldSpace.Base(), 8 );
			pShaderAPI->SetPixelShaderConstant( 9, &state.m_flDensity, 8 );

			float vTime[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			vTime[0] = pShaderAPI->CurrentTime();
			pShaderAPI->SetPixelShaderConstant( 17, vTime, 1 );
		}
		Draw();
	}
END_SHADER
