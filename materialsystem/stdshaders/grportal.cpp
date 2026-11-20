//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: God ray portal (core, inner and outer rings)
//
//=============================================================================//

#include "BaseVSShader.h"

#include "grportal_ps30.inc"
#include "grportal_vs30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER_FLAGS( grportal, "Help for grportal", SHADER_NOT_EDITABLE )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( PS_MODE, SHADER_PARAM_TYPE_INTEGER, "0", "PS_MODE" )
		SHADER_PARAM( TEX_CUBE, SHADER_PARAM_TYPE_TEXTURE, "dev/devskycube", "TEX_CUBE" )
		SHADER_PARAM( COLOR_RING_OUTER, SHADER_PARAM_TYPE_COLOR, "[0 0 1]", "COLOR_RING_OUTER" )
		SHADER_PARAM( COLOR_RING_OUTER_INTENSITY, SHADER_PARAM_TYPE_FLOAT, "1.0", "COLOR_RING_OUTER_INTENSITY" )
		SHADER_PARAM( COLOR_RING_INNER, SHADER_PARAM_TYPE_COLOR, "[0 1 0]", "COLOR_RING_INNER" )
		SHADER_PARAM( COLOR_RING_INNER_INTENSITY, SHADER_PARAM_TYPE_FLOAT, "1.0", "COLOR_RING_INNER_INTENSITY" )
		SHADER_PARAM( RADIUS_PORTAL_CORE, SHADER_PARAM_TYPE_FLOAT, "0.7", "RADIUS_PORTAL_CORE" )
		SHADER_PARAM( RADIUS_RING_INNER, SHADER_PARAM_TYPE_FLOAT, "0.85", "RADIUS_RING_INNER" )
		SHADER_PARAM( RADIUS_RING_OUTER, SHADER_PARAM_TYPE_FLOAT, "1.0", "RADIUS_RING_OUTER" )
		SHADER_PARAM( INNER_RING_MIN_LERP_DELTA, SHADER_PARAM_TYPE_FLOAT, "0.1", "INNER_RING_MIN_LERP_DELTA" )
		SHADER_PARAM( OUTER_RING_MIN_LERP_DELTA, SHADER_PARAM_TYPE_FLOAT, "0.5", "OUTER_RING_MIN_LERP_DELTA" )
		SHADER_PARAM( ENABLE_BLENDING, SHADER_PARAM_TYPE_INTEGER, "0", "ENABLE_BLENDING" )
		SHADER_PARAM( OUTER_RING_ALPHA_START, SHADER_PARAM_TYPE_FLOAT, "1.0", "OUTER_RING_ALPHA_START" )
		SHADER_PARAM( OUTER_RING_ALPHA_END, SHADER_PARAM_TYPE_FLOAT, "0.4", "OUTER_RING_ALPHA_END" )
		SHADER_PARAM( INNER_RING_ALPHA_START, SHADER_PARAM_TYPE_FLOAT, "1.0", "INNER_RING_ALPHA_START" )
		SHADER_PARAM( INNER_RING_ALPHA_END, SHADER_PARAM_TYPE_FLOAT, "1.0", "INNER_RING_ALPHA_END" )
		SHADER_PARAM( WAVES_ROT_SPEED, SHADER_PARAM_TYPE_FLOAT, "2.0", "ROT_SPEED" )
		SHADER_PARAM( WAVES_FREQ, SHADER_PARAM_TYPE_FLOAT, "10.0", "WAVES_FREQ" )
		SHADER_PARAM( WAVES_SIZE_INNER_CORE, SHADER_PARAM_TYPE_FLOAT, "0.025", "WAVES_SIZE_INNER_CORE" )
		SHADER_PARAM( WAVES_SIZE_RING_INNER, SHADER_PARAM_TYPE_FLOAT, "0.04", "WAVES_SIZE_RING_INNER" )
		SHADER_PARAM( WAVES_SIZE_RING_OUTER, SHADER_PARAM_TYPE_FLOAT, "0.02", "WAVES_SIZE_RING_OUTER" )
		SHADER_PARAM( WAVES_SIZE_INNER_CORE_CONST_A, SHADER_PARAM_TYPE_FLOAT, "0.975", "WAVES_SIZE_INNER_CORE_CONST_A" )
		SHADER_PARAM( WAVES_SIZE_RING_INNER_CONST_A, SHADER_PARAM_TYPE_FLOAT, "0.96", "WAVES_SIZE_RING_INNER_CONST_A" )
		SHADER_PARAM( WAVES_SIZE_RING_OUTER_CONST_A, SHADER_PARAM_TYPE_FLOAT, "0.98", "WAVES_SIZE_RING_OUTER_CONST_A" )
		SHADER_PARAM( WAVES_SIZE_OVERRIDE_CONST_A, SHADER_PARAM_TYPE_INTEGER, "0", "WAVES_SIZE_OVERRIDE_CONST_A" )
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
		InitIntParam( PS_MODE, params, 0 );
		if ( !params[TEX_CUBE]->IsDefined() )
			params[TEX_CUBE]->SetStringValue( "dev/devskycube" );
		if ( COLOR_RING_OUTER != -1 && !params[COLOR_RING_OUTER]->IsDefined() )
			params[COLOR_RING_OUTER]->SetVecValue( 0.0f, 0.0f, 1.0f );
		InitFloatParam( COLOR_RING_OUTER_INTENSITY, params, 1.0f );
		if ( COLOR_RING_INNER != -1 && !params[COLOR_RING_INNER]->IsDefined() )
			params[COLOR_RING_INNER]->SetVecValue( 0.0f, 1.0f, 0.0f );
		InitFloatParam( COLOR_RING_INNER_INTENSITY, params, 1.0f );
		InitFloatParam( RADIUS_PORTAL_CORE, params, 0.7f );
		InitFloatParam( RADIUS_RING_INNER, params, 0.85f );
		InitFloatParam( RADIUS_RING_OUTER, params, 1.0f );
		InitFloatParam( INNER_RING_MIN_LERP_DELTA, params, 0.1f );
		InitFloatParam( OUTER_RING_MIN_LERP_DELTA, params, 0.5f );
		InitIntParam( ENABLE_BLENDING, params, 0 );
		InitFloatParam( OUTER_RING_ALPHA_START, params, 1.0f );
		InitFloatParam( OUTER_RING_ALPHA_END, params, 0.5f );
		InitFloatParam( INNER_RING_ALPHA_START, params, 1.0f );
		InitFloatParam( INNER_RING_ALPHA_END, params, 1.0f );
		InitFloatParam( WAVES_ROT_SPEED, params, 2.0f );
		InitFloatParam( WAVES_FREQ, params, 10.0f );
		InitFloatParam( WAVES_SIZE_INNER_CORE, params, 0.025f );
		InitFloatParam( WAVES_SIZE_RING_INNER, params, 0.04f );
		InitFloatParam( WAVES_SIZE_RING_OUTER, params, 0.02f );
		InitFloatParam( WAVES_SIZE_INNER_CORE_CONST_A, params, 0.975f );
		InitFloatParam( WAVES_SIZE_RING_INNER_CONST_A, params, 0.96f );
		InitFloatParam( WAVES_SIZE_RING_OUTER_CONST_A, params, 0.98f );
		InitFloatParam( WAVES_SIZE_OVERRIDE_CONST_A, params, 0.0f );
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT
	{
		if ( params[BASETEXTURE]->IsDefined() )
			LoadTexture( BASETEXTURE );
		if ( params[TEX_CUBE]->IsDefined() )
			LoadTexture( TEX_CUBE );
	}

	SHADER_DRAW
	{
		if ( UsingGBuffer( params ) )
		{
			Draw( false );
			return;
		}

		bool bIsModel = true;

		SHADOW_STATE
		{
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED, 1, 0, 4 );

			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableBlending( false );
			pShaderShadow->BlendFunc( SHADER_BLEND_ONE, SHADER_BLEND_ONE );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->EnableDepthTest( true );
			pShaderShadow->EnableDepthWrites( false );
			pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			pShaderShadow->EnableSRGBWrite( false );

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );

			DECLARE_STATIC_VERTEX_SHADER( grportal_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( MODEL, bIsModel );
			SET_STATIC_VERTEX_SHADER( grportal_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( grportal_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( PS_MODE, GetIntParam( PS_MODE, params ) );
			SET_STATIC_PIXEL_SHADER( grportal_ps30 );
		}
		DYNAMIC_STATE
		{
			pShaderAPI->SetDefaultState();

			DECLARE_DYNAMIC_VERTEX_SHADER( grportal_vs30 );
			SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
			SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
			SET_DYNAMIC_VERTEX_SHADER( grportal_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( grportal_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( grportal_ps30 );

			if ( IsTextureSet( BASETEXTURE, params ) )
				BindTexture( SHADER_SAMPLER0, BASETEXTURE, 0 );
			else
				BindTexture( SHADER_SAMPLER0, TEXTURE_WHITE, 0 );

			if ( TEX_CUBE != -1 && params[TEX_CUBE]->IsTexture() )
				BindTexture( SHADER_SAMPLER1, TEX_CUBE, 0 );
			else
				BindTexture( SHADER_SAMPLER1, TEXTURE_BLACK, 0 );

			float vConsts[28];
			memset( vConsts, 0, sizeof( vConsts ) );

			vConsts[1] = GetFloatParam( WAVES_SIZE_INNER_CORE, params );
			vConsts[0] = 1.0f - vConsts[1];
			vConsts[3] = GetFloatParam( WAVES_SIZE_RING_INNER, params );
			vConsts[2] = 1.0f - vConsts[3];
			vConsts[5] = GetFloatParam( WAVES_SIZE_RING_OUTER, params );
			vConsts[4] = 1.0f - vConsts[5];
			if ( WAVES_SIZE_OVERRIDE_CONST_A != -1 )
			{
				if ( params[WAVES_SIZE_OVERRIDE_CONST_A]->GetIntValue() > 0 )
				{
					vConsts[0] = GetFloatParam( WAVES_SIZE_INNER_CORE_CONST_A, params );
					vConsts[2] = GetFloatParam( WAVES_SIZE_RING_INNER_CONST_A, params );
					vConsts[4] = GetFloatParam( WAVES_SIZE_RING_OUTER_CONST_A, params );
				}
			}
			vConsts[6] = GetFloatParam( WAVES_ROT_SPEED, params ) * 3.14f;
			vConsts[7] = GetFloatParam( WAVES_FREQ, params );

			params[COLOR_RING_INNER]->GetVecValue( &vConsts[8], 3 );
			vConsts[11] = GetFloatParam( COLOR_RING_INNER_INTENSITY, params );
			vConsts[8] *= vConsts[11];
			vConsts[9] *= vConsts[11];
			vConsts[10] *= vConsts[11];

			params[COLOR_RING_OUTER]->GetVecValue( &vConsts[12], 3 );
			vConsts[15] = GetFloatParam( COLOR_RING_OUTER_INTENSITY, params );
			vConsts[12] *= vConsts[15];
			vConsts[13] *= vConsts[15];
			vConsts[14] *= vConsts[15];

			vConsts[16] = GetFloatParam( RADIUS_RING_OUTER, params ) * 0.5f;
			vConsts[17] = GetFloatParam( RADIUS_RING_INNER, params ) * 0.5f;
			vConsts[18] = GetFloatParam( RADIUS_PORTAL_CORE, params ) * 0.5f;
			vConsts[19] = GetFloatParam( INNER_RING_MIN_LERP_DELTA, params );
			vConsts[20] = GetFloatParam( OUTER_RING_MIN_LERP_DELTA, params );
			vConsts[21] = GetFloatParam( OUTER_RING_ALPHA_START, params );
			vConsts[22] = GetFloatParam( OUTER_RING_ALPHA_END, params );
			vConsts[23] = GetFloatParam( INNER_RING_ALPHA_START, params );
			vConsts[24] = GetFloatParam( INNER_RING_ALPHA_END, params );
			pShaderAPI->SetPixelShaderConstant( 9, vConsts, 7 );

			float vEyePos_Time[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_Time );
			vEyePos_Time[3] = pShaderAPI->CurrentTime();
			pShaderAPI->SetPixelShaderConstant( 16, vEyePos_Time, 1 );
		}
		Draw();
	}
END_SHADER
