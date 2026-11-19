//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: God ray portal stencil mask
//
//=============================================================================//

#include "BaseVSShader.h"

#include "grPortalMask_ps30.inc"
#include "grPortalMask_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( grportalmask, "Help for grportalmask" )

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
		bool bIsModel = true;

		SHADOW_STATE
		{
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->EnableColorWrites( false );
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED, 1, 0, 4 );

			DECLARE_STATIC_VERTEX_SHADER( grportalmask_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( MODEL, bIsModel );
			SET_STATIC_VERTEX_SHADER( grportalmask_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( grportalmask_ps30 );
			SET_STATIC_PIXEL_SHADER( grportalmask_ps30 );
		}
		DYNAMIC_STATE
		{
			pShaderAPI->SetDefaultState();

			pShaderAPI->SetStencilEnable( true );
			pShaderAPI->SetStencilReferenceValue( 0xff );
			pShaderAPI->SetStencilCompareFunction( STENCILCOMPARISONFUNCTION_ALWAYS );
			pShaderAPI->SetStencilPassOperation( STENCILOPERATION_REPLACE );
			pShaderAPI->SetStencilZFailOperation( STENCILOPERATION_KEEP );
			pShaderAPI->SetStencilFailOperation( STENCILOPERATION_KEEP );
			pShaderAPI->SetStencilTestMask( 0xffffffff );
			pShaderAPI->SetStencilWriteMask( 0xffffffff );

			DECLARE_DYNAMIC_VERTEX_SHADER( grportalmask_vs30 );
			SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
			SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
			SET_DYNAMIC_VERTEX_SHADER( grportalmask_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( grportalmask_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( grportalmask_ps30 );

			Draw();

			pShaderAPI->SetStencilEnable( false );
			return;
		}
		Draw();
	}
END_SHADER
