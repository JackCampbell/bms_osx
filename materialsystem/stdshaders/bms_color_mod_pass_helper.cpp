//========= Copyright Valve Corporation, All rights reserved. ============//

#include "BaseVSShader.h"
#include "mathlib/vmatrix.h"
#include "bms_color_mod_pass_helper.h"
#include "convar.h"

// Auto generated inc files
#include "bms_color_mod_pass_vs20.inc"
#include "bms_color_mod_pass_ps20.inc"
#include "bms_color_mod_pass_ps20b.inc"

void InitParamsColorModPass( CBaseVSShader *pShader, IMaterialVar** params, const char *pMaterialName, ColorModPassVars_t &info )
{
	SET_FLAGS2( MATERIAL_VAR2_SUPPORTS_HW_SKINNING );
	SET_FLAGS( MATERIAL_VAR_MODEL );
}

void InitColorModPass( CBaseVSShader *pShader, IMaterialVar** params, ColorModPassVars_t &info )
{
	if ( ( info.m_nColorMaskTexture != -1 ) && params[info.m_nColorMaskTexture]->IsDefined() )
	{
		pShader->LoadTexture( info.m_nColorMaskTexture );
	}
}

void DrawColorModPass( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
					   IShaderShadow* pShaderShadow, ColorModPassVars_t &info, VertexCompressionType_t vertexCompression )
{
	bool bHasColorMaskTexture = ( info.m_nColorMaskTexture != -1 ) && params[info.m_nColorMaskTexture]->IsTexture();

	SHADOW_STATE
	{
		// Reset shadow state manually since we're drawing from two materials
		pShader->SetInitialShadowState();

		unsigned int flags = VERTEX_POSITION | VERTEX_FORMAT_COMPRESSED;
		int nTexCoordCount = 1;
		int userDataSize = 0;
		pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, NULL, userDataSize );

		DECLARE_STATIC_VERTEX_SHADER( bms_color_mod_pass_vs20 );
		SET_STATIC_VERTEX_SHADER( bms_color_mod_pass_vs20 );

		if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
		{
			DECLARE_STATIC_PIXEL_SHADER( bms_color_mod_pass_ps20b );
			SET_STATIC_PIXEL_SHADER_COMBO( COLORMASKTEXTURE, bHasColorMaskTexture );
			SET_STATIC_PIXEL_SHADER( bms_color_mod_pass_ps20b );
		}
		else
		{
			DECLARE_STATIC_PIXEL_SHADER( bms_color_mod_pass_ps20 );
			SET_STATIC_PIXEL_SHADER_COMBO( COLORMASKTEXTURE, bHasColorMaskTexture );
			SET_STATIC_PIXEL_SHADER( bms_color_mod_pass_ps20 );
		}

		if ( bHasColorMaskTexture )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
		}

		pShader->EnableAlphaBlending( SHADER_BLEND_DST_COLOR, SHADER_BLEND_ZERO );
		pShaderShadow->EnableAlphaWrites( false );
		pShaderShadow->EnableDepthWrites( true );
	}
	DYNAMIC_STATE
	{
		pShaderAPI->SetDefaultState();

		DECLARE_DYNAMIC_VERTEX_SHADER( bms_color_mod_pass_vs20 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, pShaderAPI->GetCurrentNumBones() > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, (int)vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER( bms_color_mod_pass_vs20 );

		if ( g_pHardwareConfig->SupportsPixelShaders_2_b() )
		{
			DECLARE_DYNAMIC_PIXEL_SHADER( bms_color_mod_pass_ps20b );
			SET_DYNAMIC_PIXEL_SHADER( bms_color_mod_pass_ps20b );
		}
		else
		{
			DECLARE_DYNAMIC_PIXEL_SHADER( bms_color_mod_pass_ps20 );
			SET_DYNAMIC_PIXEL_SHADER( bms_color_mod_pass_ps20 );
		}

		if ( info.m_nBaseTextureTransform != -1 )
		{
			pShader->SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
		}

		if ( bHasColorMaskTexture )
		{
			float vColors[3][4];
			vColors[0][0] = vColors[0][1] = vColors[0][2] = vColors[0][3] = 1.0f;
			vColors[1][0] = vColors[1][1] = vColors[1][2] = vColors[1][3] = 1.0f;
			vColors[2][0] = vColors[2][1] = vColors[2][2] = vColors[2][3] = 1.0f;
			if ( info.m_nPrimaryColor != -1 )
				params[info.m_nPrimaryColor]->GetVecValue( vColors[0], 3 );
			if ( info.m_nSecondaryColor != -1 )
				params[info.m_nSecondaryColor]->GetVecValue( vColors[1], 3 );
			if ( info.m_nTertiaryColor != -1 )
				params[info.m_nTertiaryColor]->GetVecValue( vColors[2], 3 );
			pShaderAPI->SetPixelShaderConstant( 0, vColors[0], 3 );

			pShader->BindTexture( SHADER_SAMPLER0, info.m_nColorMaskTexture, -1 );
		}
	}
	pShader->Draw();
}
