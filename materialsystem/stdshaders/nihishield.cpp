//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar Nihilanth shield
//
//=============================================================================//

#include "BaseVSShader.h"

#include "nihishield_vs30.inc"
#include "nihishield_ps30.inc"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_VS_SHADER( nihishield, "Help for nihishield" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( ALBEDO, SHADER_PARAM_TYPE_TEXTURE, "shadertest/BaseTexture", "albedo (Base texture with no baked lighting)" )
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
		if ( ALBEDO != -1 && params[ALBEDO]->IsDefined() )
			LoadTexture( ALBEDO );
		if ( params[BASETEXTURE]->IsDefined() )
			LoadTexture( BASETEXTURE );
	}

	SHADER_DRAW
	{
		SHADOW_STATE
		{
			int pTexCoordDim[1] = { 2 };
			pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED, 1, pTexCoordDim, 0 );

			pShaderShadow->EnableDepthTest( true );
			pShaderShadow->EnableAlphaTest( false );
			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableSRGBWrite( true );
			pShaderShadow->EnableColorWrites( true );
			pShaderShadow->EnableBlending( true );
			pShaderShadow->BlendOp( SHADER_BLEND_OP_ADD );
			pShaderShadow->BlendFunc( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE );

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

			DECLARE_STATIC_VERTEX_SHADER( nihishield_vs30 );
			int vsh_forgot_to_set_static_VERTEXCOLOR = 0;
			SET_STATIC_VERTEX_SHADER( nihishield_vs30 );

			DECLARE_STATIC_PIXEL_SHADER( nihishield_ps30 );
			SET_STATIC_PIXEL_SHADER( nihishield_ps30 );
		}
		DYNAMIC_STATE
		{
			DECLARE_DYNAMIC_VERTEX_SHADER( nihishield_vs30 );
			SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
			int vsh_forgot_to_set_dynamic_DOWATERFOG = 0;
			int vsh_forgot_to_set_dynamic_SKINNING = 0;
			SET_DYNAMIC_VERTEX_SHADER( nihishield_vs30 );

			DECLARE_DYNAMIC_PIXEL_SHADER( nihishield_ps30 );
			SET_DYNAMIC_PIXEL_SHADER( nihishield_ps30 );

			GPU_NIHI_SHIELD_DATA_t shieldState = pShaderAPI->GetNihiShieldState();
			pShaderAPI->SetPixelShaderConstant( 0, shieldState.m_vecData0.Base(), 23, true );

			if ( params[BASETEXTURE]->IsDefined() )
				BindTexture( SHADER_SAMPLER0, params[BASETEXTURE]->GetTextureValue(), 0 );
			else
				pShaderAPI->BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
		}
		Draw( !UsingFlashlight( params ) );
	}
END_SHADER
