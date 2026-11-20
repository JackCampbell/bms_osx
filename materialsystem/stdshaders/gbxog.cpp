//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar Xen fog (deferred, reads the G-buffer)
//
//=============================================================================//

#include "BaseVSShader.h"

#include "GBXog_vs30.inc"
#include "GBXog_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar r_xog_blendmode_3_enabled( "r_xog_blendmode_3_enabled", "0", 0, "Mode 3 uses SrcAlpha and One for dest" );

BEGIN_VS_SHADER( GBXog, "Help for GBXog" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( XOG_TYPE, SHADER_PARAM_TYPE_INTEGER, "0", "XOG_TYPE 0: Global 1:GlobalSky	2:SkyOnly 3:Local" )
		SHADER_PARAM( XOG_NOISE3D, SHADER_PARAM_TYPE_TEXTURE, "dev/xognoisecube", "3d noise" )
		SHADER_PARAM( XOG_NOISE2D, SHADER_PARAM_TYPE_TEXTURE, "dev/xognoise", "3d noise" )
		SHADER_PARAM( XOG_BLEND_TYPE, SHADER_PARAM_TYPE_INTEGER, "0", "0: Additive 1: Multiply" )
	END_SHADER_PARAMS

	SHADER_INIT_PARAMS()
	{
		if ( XOG_NOISE3D == -1 )
			params[XOG_NOISE3D]->SetStringValue( "dev/xognoisecube" );
		else if ( !params[XOG_NOISE3D]->IsDefined() )
			params[XOG_NOISE3D]->SetStringValue( "dev/xognoisecube" );
		if ( XOG_NOISE2D == -1 )
			params[XOG_NOISE2D]->SetStringValue( "dev/xognoise" );
		else if ( !params[XOG_NOISE2D]->IsDefined() )
			params[XOG_NOISE2D]->SetStringValue( "dev/xognoise" );
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	SHADER_INIT
	{
		if ( XOG_NOISE3D != -1 && params[XOG_NOISE3D]->IsDefined() )
			LoadTexture( XOG_NOISE3D );
		if ( XOG_NOISE2D != -1 && params[XOG_NOISE2D]->IsDefined() )
			LoadTexture( XOG_NOISE2D );
	}

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			int pTexCoordDim[1] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION, 1, pTexCoordDim, 0 );

			int nXogType = GetIntParam( XOG_TYPE, params );
			if ( nXogType >= 3 )
			{
				pShaderShadow->EnableDepthTest( false );
				pShaderShadow->EnableDepthWrites( false );
				pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			}
			else if ( nXogType == 1 || nXogType == 2 )
			{
				pShaderShadow->EnableDepthTest( true );
				pShaderShadow->EnableDepthWrites( false );
				pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEAREROREQUAL );
			}
			else
			{
				pShaderShadow->EnableDepthTest( false );
				pShaderShadow->EnableDepthWrites( false );
				pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_ALWAYS );
			}

			int nBlendType = GetIntParam( XOG_BLEND_TYPE, params );

			pShaderShadow->EnableAlphaTest( false );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableSRGBWrite( true );
			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableBlending( true );
			pShaderShadow->EnableBlendingSeparateAlpha( false );

			if ( r_xog_blendmode_3_enabled.GetBool() )
			{
				pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
				pShaderShadow->BlendFunc( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE );
			}
			else if ( nBlendType == 0 )
			{
				pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
				pShaderShadow->BlendFunc( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );
			}
			else
			{
				pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
				pShaderShadow->BlendFunc( SHADER_BLEND_SRC_COLOR, SHADER_BLEND_ZERO );
			}

			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, false );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER3, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER4, true );

			int nMeshType;
			switch ( nXogType )
			{
			case 2:
				nMeshType = 1;
				break;
			case 3:
				nMeshType = 2;
				break;
			case 4:
				nMeshType = 3;
				break;
			default:
				nMeshType = 0;
				break;
			}

			DECLARE_STATIC_VERTEX_SHADER( gbxog_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( MESH_TYPE, nMeshType );
			SET_STATIC_VERTEX_SHADER( gbxog_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( gbxog_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( XOG_TYPE, nXogType );
			int psh_forgot_to_set_static_NO_PCF = 0;
			SET_STATIC_PIXEL_SHADER( gbxog_ps30 );
		}
		DYNAMIC_STATE
		{
			GPU_XogState_t xogState = pShaderAPI->GetXogState();
			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

			DECLARE_DYNAMIC_VERTEX_SHADER( gbxog_vs30 );
			SET_DYNAMIC_VERTEX_SHADER( gbxog_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( gbxog_ps30 );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( GRAD_TEX, xogState._nColorMode );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( VOL_HEIGHT, xogState._nVolHeightEnabled );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
			SET_DYNAMIC_PIXEL_SHADER( gbxog_ps30 );

			pShaderAPI->SetVertexShaderConstant( 14, state.m_matWorldToProjection.Base(), 4 );
			pShaderAPI->SetVertexShaderConstant( 18, xogState._vCenter, 10 );
			pShaderAPI->SetPixelShaderConstant( 8, xogState._vColorTop, 13, true );

			float vTime[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			vTime[0] = pShaderAPI->CurrentTime();
			pShaderAPI->SetPixelShaderConstant( 49, vTime, 1, true );

			pShaderAPI->GetWorldSpaceCameraPosition( state.m_vecCameraOrigin.Base() );
			pShaderAPI->SetPixelShaderConstant( 50, &state.m_flInvViewWidth, 11, true );

			BindTexture( SHADER_SAMPLER0, pShaderAPI->GetGBufferTexDepth(), 0 );
			BindTexture( SHADER_SAMPLER1, pShaderAPI->GetGBufferTexNormal(), 0 );

			if ( params[XOG_NOISE3D]->IsDefined() )
				BindTexture( SHADER_SAMPLER2, params[XOG_NOISE3D]->GetTextureValue(), 0 );
			else
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER2, TEXTURE_WHITE );

			if ( params[XOG_NOISE2D]->IsDefined() )
				BindTexture( SHADER_SAMPLER3, params[XOG_NOISE2D]->GetTextureValue(), 0 );
			else
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER3, TEXTURE_WHITE );

			if ( xogState._nColorMode > 0 )
				BindTexture( SHADER_SAMPLER4, pShaderAPI->GetXogGradientTex(), 0 );

			pShaderAPI->SetAutoConstantsEnabledDisabled( true );
		}
		Draw( !UsingFlashlight( params ) );
	}
END_SHADER
