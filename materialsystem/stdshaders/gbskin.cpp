//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the skin shader (GBSkin shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "skin_dx9_helper.h"
#include "gbskin_helper.h"
#include "bms_shader_convars.h"

#include "GBSkin_vs30.inc"
#include "GBSkin_vs30_togl.inc"
#include "GBSkin_ps30.inc"
#include "GBSkin_ps30_togl.inc"
#include "GBProp_Gbuffer_vs30.inc"
#include "GBSkin_GBuffer_ps30.inc"
#include "GBSkin_GBuffer_ps30_togl.inc"
#include "gbskin_linux_ps30.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBSkin_GBuffer_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
							 IShaderShadow* pShaderShadow,
							 VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
							 CBasePerMaterialContextData **pContextDataPtr )
{
	CSkin_DX9_Context *pContextData = reinterpret_cast< CSkin_DX9_Context *> ( *pContextDataPtr );

	bool bNewContext = false;
	if ( !pContextData )
	{
		pContextData = new CSkin_DX9_Context;
		*pContextDataPtr = pContextData;

		pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
		pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
		pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		bNewContext = true;
	}

	if ( pContextData->m_bForceMinimal || pContextData->m_bTexturedPolys || pContextData->m_bOnePixelTextures )
	{
		DrawGBSkin_GBuffer_DX9_Debug( pShader, params, pShaderAPI, pShaderShadow, info, vertexCompression, pContextDataPtr, bNewContext );
		return;
	}

	bool bHasBaseTexture = (info.m_nBaseTexture != -1) && params[info.m_nBaseTexture]->IsTexture();
	bool bHasBump = (info.m_nBumpmap != -1) && params[info.m_nBumpmap]->IsTexture();

	bool bHasBaseTextureWrinkle = bHasBaseTexture &&
		(info.m_nWrinkle != -1) && params[info.m_nWrinkle]->IsTexture() &&
		(info.m_nStretch != -1) && params[info.m_nStretch]->IsTexture();

	bool bHasBumpWrinkle = bHasBump &&
		(info.m_nNormalWrinkle != -1) && params[info.m_nNormalWrinkle]->IsTexture() &&
		(info.m_nNormalStretch != -1) && params[info.m_nNormalStretch]->IsTexture();

	bool bPom = r_pom_enabled.GetBool() && !bHasBaseTextureWrinkle && !bHasBumpWrinkle && bHasBump && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();
	bool bHasWebShader = !bHasBaseTextureWrinkle && !bHasBumpWrinkle && ( info.m_nWebShader != -1 ) && ( params[info.m_nWebShader]->GetIntValue() > 0 );

	bool bHasPhong = (info.m_nPhong != -1) && ( params[info.m_nPhong]->GetIntValue() != 0 );
	bool bHasSpecularExponentTexture = (info.m_nPhongExponentTexture != -1) && params[info.m_nPhongExponentTexture]->IsTexture();
	float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
	bool bHasDetailTexture = !bHasWebShader && IsTextureSet( info.m_nDetail, params );
	int nDetailBlendMode = bHasDetailTexture ? GetIntParam( info.m_nDetailTextureCombineMode, params ) : 0;
	bool bHasSelfIllum = IS_FLAG_SET( MATERIAL_VAR_SELFILLUM ) != 0;
	bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;

	float flPhongExponentFactor =  ( info.m_nPhongExponentFactor != -1 ) ? GetFloatParam( info.m_nPhongExponentFactor, params ) : 0.0f;
	const bool bHasPhongExponentFactor = flPhongExponentFactor != 0.0f;

	bool bBlendTintByBaseAlpha = IsBoolSet( info.m_nBlendTintByBaseAlpha, params ) && !bHasSelfIllum;	// Pixel shader can't do both BLENDTINTBYBASEALPHA and SELFILLUM, so let selfillum win
	bool bHasRimLight = r_rimlight.GetBool() && bHasPhong && (info.m_nRimLight != -1) && ( params[info.m_nRimLight]->GetIntValue() != 0 );

	if ( pShader->IsSnapshotting() )
	{
		pContextData->m_bFastPath = false;

		pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );		// Base (albedo) map
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );

		pShaderShadow->EnableTexture( SHADER_SAMPLER7, true );		// Specular exponent map
		pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );		// Normal map

		if ( ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture() && !bHasBaseTextureWrinkle && !bHasBumpWrinkle )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER9, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER9, false );
		}

		if ( bHasBaseTextureWrinkle || bHasBumpWrinkle )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER11, true );	// Normal compression map
			pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );	// Normal expansion map
		}

		if ( bHasWebShader )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER11, true );
		}

		if ( bHasDetailTexture )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER13, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER13, IsSRGBDetailTexture( nDetailBlendMode ) );
		}

		pShaderShadow->EnableSRGBWrite( false );

		int pTexCoordDim[16] = { 2, 2, 3 };
		int nTexCoordCount = 1;
		if ( IsBoolSet( info.m_nSeparateDetailUVs, params ) )
		{
			++nTexCoordCount;
		}
		else
		{
			pTexCoordDim[1] = 0;
		}

		// Special morphed decal information
		if ( IS_FLAG_SET( MATERIAL_VAR_DECAL ) && pShaderAPI->IsHWMorphingEnabled() )
		{
			nTexCoordCount = 3;
		}

		pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION | VERTEX_NORMAL | VERTEX_FORMAT_COMPRESSED, nTexCoordCount, pTexCoordDim, 4 );

		// The vertex shader uses the vertex id stream
		SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

		DECLARE_STATIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_STATIC_VERTEX_SHADER_COMBO( TREESWAY, 0 );
		SET_STATIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );

		DECLARE_STATIC_PIXEL_SHADER( gbskin_gbuffer_ps30_togl );
		SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested );
		SET_STATIC_PIXEL_SHADER_COMBO( WRINKLEMAP, bHasBaseTextureWrinkle || bHasBumpWrinkle );
		SET_STATIC_PIXEL_SHADER_COMBO( WEBBURN, bHasWebShader );
		SET_STATIC_PIXEL_SHADER( gbskin_gbuffer_ps30_togl );

		pShaderShadow->EnableAlphaWrites( false );
	}

	if ( pShaderAPI && ( bNewContext || pContextData->m_bMaterialVarsChanged ) )
	{
		pContextData->m_SemiStaticCmdsOut.Reset();
		pContextData->m_bMaterialVarsChanged = false;

		if ( bHasBaseTexture )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
		}
		else
		{
			pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
		}

		if ( bHasSpecularExponentTexture && bHasPhong )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER7, info.m_nPhongExponentTexture, -1 );
		}
		else
		{
			pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER7, TEXTURE_WHITE );
		}

		if( !g_pConfig->m_bFastNoBump )
		{
			if( bHasBump )
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBumpmap, info.m_nBumpFrame );
			else
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );

			if ( bHasBumpWrinkle )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, info.m_nNormalWrinkle, info.m_nBumpFrame );
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nNormalStretch, info.m_nBumpFrame );
			}
			else if ( bHasBaseTextureWrinkle )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, info.m_nBumpmap, info.m_nBumpFrame );
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nBumpmap, info.m_nBumpFrame );
			}
		}
		else
		{
			pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
			if ( bHasBaseTextureWrinkle || bHasBumpWrinkle )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER11, TEXTURE_NORMALMAP_FLAT );
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_NORMALMAP_FLAT );
			}
		}

		if ( ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture() && !bHasBumpWrinkle && !bHasBaseTextureWrinkle )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nHeightMap, info.m_nBumpFrame );
		}

		if ( bHasDetailTexture )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER13, info.m_nDetail, info.m_nDetailFrame );
		}
		else
		{
			pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER13, TEXTURE_NORMALMAP_FLAT );
		}

		if ( bHasWebShader )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, info.m_nWebMaskTexture, -1 );
		}

		pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
		if ( bHasBump )
		{
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBumpTransform );
		}

		if ( bHasDetailTexture )
		{
			if ( IS_PARAM_DEFINED( info.m_nDetailTextureTransform ) )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureScaledTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, info.m_nDetailTextureTransform, info.m_nDetailScale );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureScaledTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, info.m_nBaseTextureTransform, info.m_nDetailScale );
			}
		}

		pContextData->m_SemiStaticCmdsOut.End();
	}

	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		int numBones = pShaderAPI->GetCurrentNumBones();
		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, bIsDecal );

		if ( bPom )
		{
			float vPomScale[4] = { params[info.m_nPOMScale]->GetFloatValue(), 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples );
		}

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbprop_gbuffer_vs30 );

		DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_gbuffer_ps30_togl );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_gbuffer_ps30_togl );

		bool bUnusedTexCoords[3] = { false, false, !pShaderAPI->IsHWMorphingEnabled() || !bIsDecal };
		pShaderAPI->MarkUnusedVertexFields( 0, 3, bUnusedTexCoords );

		{
			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			float flHalfLambert = 0.0f;
			if ( state.m_bData0 )
				flHalfLambert = 64.0f;
			float vGBufferParams[4];
			vGBufferParams[0] = 0.694f;
			vGBufferParams[1] = 0.0f;
			vGBufferParams[2] = 0.0f;
			vGBufferParams[3] = flHalfLambert;
			if ( !bIsAlphaTested )
			{
				vGBufferParams[0] = -9000.0f;
			}
			else if ( ( info.m_nAlphaTestReference != -1 ) && ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
			{
				vGBufferParams[0] = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 15, vGBufferParams, 1 );
		}

		{
			float flWarpIndex = 0.0f;
			if ( info.m_nWarpIndexDiff != -1 )
			{
				flWarpIndex = params[info.m_nWarpIndexDiff]->GetIntValue() + 2;
			}
			if ( info.m_nHalfLambertGBufferOff == -1 || params[info.m_nHalfLambertGBufferOff]->GetIntValue() < 1 )
			{
				flWarpIndex += 64.0f;
			}
			float flWarpIndexSpec = 0.0f;
			if ( info.m_nWarpIndexSpec != -1 )
			{
				flWarpIndexSpec = params[info.m_nWarpIndexSpec]->GetIntValue() + 1;
			}
			float vWarpIndices[4] = { flWarpIndex, flWarpIndexSpec, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 99, vWarpIndices, 1 );
		}

		{
			float vParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( numBones > 0 )
			{
				vParams[0] = 1.0f;
			}
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}

		ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 6 );
		{
			float vDetailParams[4] = { ( float )bHasDetailTexture, ( float )nDetailBlendMode, ( float )bHasPhongExponentFactor, ( float )bHasBump };
			DynamicCmdsOut.SetPixelShaderConstant( 4, vDetailParams, 1 );
		}

		{
			float vParams[4] = { ( float )( !bBlendTintByBaseAlpha && !bHasSelfIllum ), 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 5, vParams, 1 );
		}

		pShader->SetModulationPixelShaderDynamicState_LinearColorSpace( 1 );
		DynamicCmdsOut.SetPixelShaderConstant_W( 0, info.m_nSelfIllumTint, fBlendFactor );

		{
			float vParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( ( info.m_nBaseMapAlphaPhongMask != -1 ) && ( params[info.m_nBaseMapAlphaPhongMask]->GetIntValue() != 0 ) )
			{
				vParams[0] = 1.0f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 27, vParams, 1 );
		}

		// Pack Phong exponent in with the eye position
		float vEyePos_SpecExponent[4], vFresnelRanges_SpecBoost[4] = {1, 0.5, 1, 1};
		float vSpecularTint[4] = {1, 1, 1, 4};
		pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_SpecExponent );

		// If we have a phong exponent factor, then use that as a multiplier against the texture.
		if ( bHasPhongExponentFactor )
		{
			vEyePos_SpecExponent[3] = flPhongExponentFactor;
		}
		else
		{
			// Use the alpha channel of the normal map for the exponent by default
			vEyePos_SpecExponent[3] = -1.f;
			if ( (info.m_nPhongExponent != -1) && params[info.m_nPhongExponent]->IsDefined() )
			{
				float fValue = params[info.m_nPhongExponent]->GetFloatValue();
				if ( fValue > 0.f )
				{
					// Nonzero value in material overrides map channel
					vEyePos_SpecExponent[3] = fValue;
				}
			}
		}

		float flWebBurn = 0.0f;
		if ( bHasWebShader )
		{
			if ( dev_web_burn_test_factor.GetFloat() < 0.0f )
			{
				flWebBurn = GetFloatParam( info.m_nWebBurnFactor, params, 0.0f );
			}
			else
			{
				flWebBurn = dev_web_burn_test_factor.GetFloat();
			}
		}
		{
			float vWebParams[4] = { 0.0f, flWebBurn, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 13, vWebParams, 1 );
		}

		if ( bHasRimLight && (info.m_nRimLightPower != -1) && params[info.m_nRimLightPower]->IsDefined() )
		{
			vSpecularTint[3] = MAX( params[info.m_nRimLightPower]->GetFloatValue(), 1.0f );
		}

		if ( (info.m_nPhongFresnelRanges != -1) && params[info.m_nPhongFresnelRanges]->IsDefined() )
		{
			params[info.m_nPhongFresnelRanges]->GetVecValue( vFresnelRanges_SpecBoost, 3 );	// Grab optional Fresnel range parameters
			// Change fresnel range encoding from (min, mid, max) to ((mid-min)*2, mid, (max-mid)*2)
			vFresnelRanges_SpecBoost[0] = (vFresnelRanges_SpecBoost[1] - vFresnelRanges_SpecBoost[0]) * 2;
			vFresnelRanges_SpecBoost[2] = (vFresnelRanges_SpecBoost[2] - vFresnelRanges_SpecBoost[1]) * 2;
		}

		float flPhongBoost = 1.0f;
		if ( (info.m_nPhongBoost != -1 ) && params[info.m_nPhongBoost]->IsDefined())		// Grab optional Phong boost param
			flPhongBoost = params[info.m_nPhongBoost]->GetFloatValue();
		if ( !g_pConfig->UseSpecular() ) flPhongBoost = 0.0f;
		vFresnelRanges_SpecBoost[3] = flPhongBoost;
		DynamicCmdsOut.SetPixelShaderConstant( 11, vEyePos_SpecExponent, 1 );
		DynamicCmdsOut.SetPixelShaderConstant( 19, vFresnelRanges_SpecBoost, 1 );
		DynamicCmdsOut.SetPixelShaderConstant( 26, vSpecularTint, 1 );

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}

void DrawGBSkin_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI,
					 IShaderShadow* pShaderShadow, bool bHasFlashlight,
					 VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
					 int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}
