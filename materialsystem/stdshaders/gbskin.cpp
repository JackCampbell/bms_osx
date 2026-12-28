//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the skin shader (GBSkin shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "skin_dx9_helper.h"
#include "gbskin_helper.h"

#include "GBSkin_vs30.inc"
#include "GBSkin_vs30_togl.inc"
#include "GBSkin_ps30.inc"
#include "GBSkin_ps30_togl.inc"
#include "GBProp_Gbuffer_vs30.inc"
#include "GBSkin_GBuffer_ps30.inc"
#include "GBSkin_GBuffer_ps30_togl.inc"
#include "gbskin_linux_ps30.inc"
#include "bms_shader_convars.h"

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
		bNewContext = true;
		*pContextDataPtr = pContextData;

		pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
		pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
		pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
	}

	if ( pContextData->m_bForceMinimal || pContextData->m_bTexturedPolys || pContextData->m_bOnePixelTextures )
	{
		DrawGBSkin_GBuffer_DX9_Debug( pShader, params, pShaderAPI, pShaderShadow, info, vertexCompression, pContextDataPtr, bNewContext );
		return;
	}

	bool bHasBaseTexture = (info.m_nBaseTexture != -1) && params[info.m_nBaseTexture]->IsTexture();
	bool bHasBump = IsTextureSet( info.m_nBumpmap, params );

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
#ifdef _MSC_VER
	float fBlendFactor = ( info.m_nDetailTextureBlendFactor == -1 ) ? 1.0f : params[info.m_nDetailTextureBlendFactor]->GetFloatValue();
	bool bHasDetailTexture = !bHasWebShader && ( info.m_nDetail != -1 ) && params[info.m_nDetail]->IsTexture();
	int nDetailBlendMode = ( bHasDetailTexture && info.m_nDetailTextureCombineMode != -1 ) ? params[info.m_nDetailTextureCombineMode]->GetIntValue() : 0;
#else
	float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
	bool bHasDetailTexture = !bHasWebShader && IsTextureSet( info.m_nDetail, params );
	int nDetailBlendMode = bHasDetailTexture ? GetIntParam( info.m_nDetailTextureCombineMode, params ) : 0;
#endif
	bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;
	bool bHasSelfIllum = IS_FLAG_SET( MATERIAL_VAR_SELFILLUM ) != 0;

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

		if ( IsTextureSet( info.m_nHeightMap, params ) )
		if ( !bHasBaseTextureWrinkle && !bHasBumpWrinkle )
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

		int nTexCoordCount = 1;
		int pTexCoordDim[16] = { 2, 2, 3 };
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

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_STATIC_PIXEL_SHADER( gbskin_gbuffer_ps30_togl );
#else
		DECLARE_STATIC_PIXEL_SHADER( gbskin_gbuffer_ps30 );
#endif
		SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested );
		SET_STATIC_PIXEL_SHADER_COMBO( WRINKLEMAP, bHasBaseTextureWrinkle || bHasBumpWrinkle );
		SET_STATIC_PIXEL_SHADER_COMBO( WEBBURN, bHasWebShader );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_STATIC_PIXEL_SHADER( gbskin_gbuffer_ps30_togl );
#else
		SET_STATIC_PIXEL_SHADER( gbskin_gbuffer_ps30 );
#endif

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
		else
		{
#ifdef _MSC_VER
			VMatrix transformation;
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, transformation.Base(), 2 );
#else
			Vector4D transformation[2];
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, transformation[0].Base(), 2 );
#endif
		}

		pContextData->m_SemiStaticCmdsOut.End();
	}

	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		int numBones = pShaderAPI->GetCurrentNumBones();
		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, ( int )bIsDecal );

		if ( bPom )
		{
			float vPomScale[4] = { params[info.m_nPOMScale]->GetFloatValue(), 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );
		}

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbprop_gbuffer_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_gbuffer_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_gbuffer_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_gbuffer_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_gbuffer_ps30 );
#endif

#ifdef _MSC_VER
		bool bUnusedTexCoords[3] = { false, false, !pShaderAPI->IsHWMorphingEnabled() || !bIsDecal };
		pShaderAPI->MarkUnusedVertexFields( 0, 3, bUnusedTexCoords );
#else
		{
			bool bUnusedTexCoords[3] = { false, false, !pShaderAPI->IsHWMorphingEnabled() || !bIsDecal };
			pShaderAPI->MarkUnusedVertexFields( 0, 3, bUnusedTexCoords );
		}
#endif

		{
#ifdef _MSC_VER
			int nHalfLambert = pShaderAPI->GetGBufferState().m_bEnabled ? 64 : 0;
			Vector4D vGBufferParams;
			vGBufferParams.x = 0.694f;
			vGBufferParams.y = 0.0f;
			vGBufferParams.z = 0.0f;
			vGBufferParams.w = ( float )nHalfLambert;
#else
			GPU_GBufferState_t state = pShaderAPI->GetGBufferState();
			float flHalfLambert = 0.0f;
			if ( state.m_bEnabled )
				flHalfLambert = 64.0f;
			Vector4D vGBufferParams;
			vGBufferParams.x = 0.694f;
			vGBufferParams.y = 0.0f;
			vGBufferParams.z = 0.0f;
			vGBufferParams.w = flHalfLambert;
#endif
			if ( bIsAlphaTested )
			{
				if ( info.m_nAlphaTestReference != -1 )
				if ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f )
				{
					vGBufferParams.x = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
				}
			}
			else
			{
				vGBufferParams.x = -9000.0f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 15, vGBufferParams.Base(), 1 );
		}

		{
#ifdef _MSC_VER
			float vWarpIndices[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( info.m_nWarpIndexDiff != -1 )
			{
				vWarpIndices[0] = params[info.m_nWarpIndexDiff]->GetIntValue() + 2;
			}
			if ( GetIntParam( info.m_nHalfLambertGBufferOff, params, 0 ) <= 0 )
			{
				vWarpIndices[0] += 64.0f;
			}
			if ( info.m_nWarpIndexSpec != -1 )
			{
				vWarpIndices[1] = params[info.m_nWarpIndexSpec]->GetIntValue() + 1;
			}
#else
			float flWarpIndex = 0.0f;
			if ( info.m_nWarpIndexDiff != -1 )
			{
				flWarpIndex = params[info.m_nWarpIndexDiff]->GetIntValue() + 2;
			}
			if ( GetIntParam( info.m_nHalfLambertGBufferOff, params, 0 ) <= 0 )
			{
				flWarpIndex += 64.0f;
			}
			float flWarpIndexSpec = 0.0f;
			if ( info.m_nWarpIndexSpec != -1 )
			{
				flWarpIndexSpec = params[info.m_nWarpIndexSpec]->GetIntValue() + 1;
			}
			float vWarpIndices[4];
			vWarpIndices[0] = flWarpIndex;
			vWarpIndices[1] = flWarpIndexSpec;
			vWarpIndices[2] = 0.0f;
			vWarpIndices[3] = 0.0f;
#endif
			DynamicCmdsOut.SetPixelShaderConstant( 99, vWarpIndices, 1 );
		}

#ifdef _MSC_VER
		int nSkinning = ( numBones > 0 ) ? 1 : 0;
		{
			float vParams[4] = { ( float )nSkinning, 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}
#else
		{
			float vParams[4] = { 0.0f };
			vParams[0] = ( numBones > 0 ) ? 1.0f : 0.0f;
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}
#endif

		ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 6 );
		{
			float vDetailParams[4] = { ( float )( int )bHasDetailTexture, ( float )nDetailBlendMode, ( float )( int )bHasPhongExponentFactor, ( float )bHasBump };
			DynamicCmdsOut.SetPixelShaderConstant( 4, vDetailParams, 1 );
		}

		{
			float vParams[4] = { ( float )( int )( !bHasSelfIllum && !bBlendTintByBaseAlpha ), 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 5, vParams, 1 );
		}

		pShader->SetModulationPixelShaderDynamicState_LinearColorSpace( 1 );
		DynamicCmdsOut.SetPixelShaderConstant_W( 0, info.m_nSelfIllumTint, fBlendFactor );

#ifdef _MSC_VER
		bool bAlphaPhongMask = ( info.m_nBaseMapAlphaPhongMask != -1 ) && ( params[info.m_nBaseMapAlphaPhongMask]->GetIntValue() != 0 );
		float vParams27[4] = { ( float )( bAlphaPhongMask ? 1 : 0 ), 0.0f, 0.0f, 0.0f };
#else
		float flAlphaPhongMask = 0.0f;
		if ( ( info.m_nBaseMapAlphaPhongMask != -1 ) && ( params[info.m_nBaseMapAlphaPhongMask]->GetIntValue() != 0 ) )
			flAlphaPhongMask = 1.0f;
		float vParams27[4] = { flAlphaPhongMask, 0.0f, 0.0f, 0.0f };
#endif
		DynamicCmdsOut.SetPixelShaderConstant( 27, vParams27, 1 );

		// Pack Phong exponent in with the eye position
#ifdef _MSC_VER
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

		{
			float vWebParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( bHasWebShader )
			{
				vWebParams[1] = ( dev_web_burn_test_factor.GetFloat() < 0.0f ) ? GetFloatParam( info.m_nWebBurnFactor, params, 0.0f ) : dev_web_burn_test_factor.GetFloat();
			}
			DynamicCmdsOut.SetPixelShaderConstant( 13, vWebParams, 1 );
		}

		if ( bHasRimLight && (info.m_nRimLightPower != -1) )
		if ( params[info.m_nRimLightPower]->IsDefined() )
		{
			vSpecularTint[3] = params[info.m_nRimLightPower]->GetFloatValue();
			vSpecularTint[3] = max( vSpecularTint[3], 1.0f );
#else
		float vEyePos_SpecExponent[4];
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

		{
			float vWebParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( bHasWebShader )
			{
				vWebParams[1] = ( dev_web_burn_test_factor.GetFloat() < 0.0f ) ? GetFloatParam( info.m_nWebBurnFactor, params, 0.0f ) : dev_web_burn_test_factor.GetFloat();
			}
			DynamicCmdsOut.SetPixelShaderConstant( 13, vWebParams, 1 );
		}

		float vFresnelRanges_SpecBoost[4] = {1, 0.5, 1, 1};
		float vSpecularTint[4] = {1, 1, 1, 4};

		if ( bHasRimLight && (info.m_nRimLightPower != -1) )
		if ( params[info.m_nRimLightPower]->IsDefined() )
		{
			vSpecularTint[3] = MAX( params[info.m_nRimLightPower]->GetFloatValue(), 1.0f );
#endif
		}

		if ( info.m_nPhongFresnelRanges != -1 )
		if ( params[info.m_nPhongFresnelRanges]->IsDefined() )
		{
			params[info.m_nPhongFresnelRanges]->GetVecValue( vFresnelRanges_SpecBoost, 3 );	// Grab optional Fresnel range parameters
			// Change fresnel range encoding from (min, mid, max) to ((mid-min)*2, mid, (max-mid)*2)
			vFresnelRanges_SpecBoost[0] = (vFresnelRanges_SpecBoost[1] - vFresnelRanges_SpecBoost[0]) * 2;
			vFresnelRanges_SpecBoost[2] = (vFresnelRanges_SpecBoost[2] - vFresnelRanges_SpecBoost[1]) * 2;
		}

		if ( (info.m_nPhongBoost != -1 ) && params[info.m_nPhongBoost]->IsDefined() )
			vFresnelRanges_SpecBoost[3] = params[info.m_nPhongBoost]->GetFloatValue();
		else
			vFresnelRanges_SpecBoost[3] = 1.0f;
		vFresnelRanges_SpecBoost[3] *= ( g_pConfig->UseSpecular() ? 1.0f : 0.0f );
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
	CSkin_DX9_Context *pContextData = reinterpret_cast< CSkin_DX9_Context *> ( *pContextDataPtr );

	bool bNewContext = false;
	if ( !pContextData )
	{
		pContextData = new CSkin_DX9_Context;
		bNewContext = true;
		*pContextDataPtr = pContextData;

		pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
		pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
		pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
	}

	if ( pContextData->m_bForceMinimal || pContextData->m_bTexturedPolys || pContextData->m_bOnePixelTextures )
	{
		DrawGBSkin_DX9_Debug( pShader, params, pShaderAPI, pShaderShadow, false, info, vertexCompression, nGBufferMode, pContextDataPtr, bNewContext );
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

#ifdef _MSC_VER
	bool bPom = r_pom_enabled.GetBool() && !bHasBaseTextureWrinkle && !bHasBumpWrinkle && bHasBump && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();
	bool bHasWebShader = !bPom && !bHasBaseTextureWrinkle && !bHasBumpWrinkle && ( info.m_nWebShader != -1 ) && ( params[info.m_nWebShader]->GetIntValue() > 0 );
#else
	bool bPom = r_pom_enabled.GetBool() && !( bHasBaseTextureWrinkle || bHasBumpWrinkle ) && bHasBump && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();
	bool bHasWebShader = !bPom && !( bHasBaseTextureWrinkle || bHasBumpWrinkle ) && ( info.m_nWebShader != -1 ) && ( params[info.m_nWebShader]->GetIntValue() > 0 );
#endif

	bool bHasVertexColor = IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR );
	bool bHasVertexAlpha = IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;
	bool bHasSelfIllum = !bPom && ( IS_FLAG_SET( MATERIAL_VAR_SELFILLUM ) != 0 );
	bool bHasSelfIllumFresnel = ( bHasSelfIllum ) && ( info.m_nSelfIllumFresnel != -1 ) && ( params[info.m_nSelfIllumFresnel]->GetIntValue() != 0 );
	bool bHasSelfIllumMask = ( bHasSelfIllum ) && (info.m_nSelfIllumMask != -1) && params[info.m_nSelfIllumMask]->IsTexture();

	// Tie these to specular
	bool bHasPhong = (info.m_nPhong != -1) && ( params[info.m_nPhong]->GetIntValue() != 0 );
	bool bHasSpecularExponentTexture = (info.m_nPhongExponentTexture != -1) && params[info.m_nPhongExponentTexture]->IsTexture();
	bool bHasPhongTintMap = bHasSpecularExponentTexture && (info.m_nPhongAlbedoTint != -1) && ( params[info.m_nPhongAlbedoTint]->GetIntValue() != 0 );
	bool bHasDiffuseWarp = (info.m_nDiffuseWarpTexture != -1) && params[info.m_nDiffuseWarpTexture]->IsTexture();
	bool bHasPhongWarp = (info.m_nPhongWarpTexture != -1) && params[info.m_nPhongWarpTexture]->IsTexture();
	bool bHasNormalMapAlphaEnvmapMask = IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );
	bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL );

	// Rimlight must be set to non-zero to trigger rim light combo (also requires Phong)
	bool bHasRimLight = r_rimlight.GetBool() && bHasPhong && (info.m_nRimLight != -1) && ( params[info.m_nRimLight]->GetIntValue() != 0 );
	bool bHasRimMaskMap = bHasSpecularExponentTexture && bHasRimLight && (info.m_nRimMask != -1) && ( params[info.m_nRimMask]->GetIntValue() != 0 );

	float fBlendFactor=( info.m_nDetailTextureBlendFactor == -1 )? 1 : params[info.m_nDetailTextureBlendFactor]->GetFloatValue();
	bool hasDetailTexture = !bPom && !bHasWebShader && ( info.m_nDetail != -1 ) && params[info.m_nDetail]->IsTexture();
	int nDetailBlendMode = ( hasDetailTexture && info.m_nDetailTextureCombineMode != -1 ) ? params[info.m_nDetailTextureCombineMode]->GetIntValue() : 0;

	bool bBlendTintByBaseAlpha = IsBoolSet( info.m_nBlendTintByBaseAlpha, params ) && !bHasSelfIllum;	// Pixel shader can't do both BLENDTINTBYBASEALPHA and SELFILLUM, so let selfillum win

	float flTintReplacementAmount = GetFloatParam( info.m_nTintReplacesBaseColor, params );

	float flPhongExponentFactor =  ( info.m_nPhongExponentFactor != -1 ) ? GetFloatParam( info.m_nPhongExponentFactor, params ) : 0.0f;
	bool bHasPhongExponentFactor = flPhongExponentFactor != 0.0f;

	BlendType_t nBlendType= pShader->EvaluateBlendRequirements( bBlendTintByBaseAlpha ? -1 : info.m_nBaseTexture, true );

	bool bFullyOpaque = (nBlendType != BT_BLENDADD) && (nBlendType != BT_BLEND) && !bIsAlphaTested; //dest alpha is free for special use

	int nMossMode = GetIntParam( info.m_nMossEnable, params );
	bool bHasMoss = !bHasBaseTextureWrinkle && !bHasBumpWrinkle && !bHasWebShader && !bPom && !bHasSelfIllum && nMossMode && IsTextureSet( info.m_nMossTexture, params );
	bool bSeamless = bHasMoss && ( info.m_nSeamlessScale != -1 ) && ( params[info.m_nSeamlessScale]->GetFloatValue() > 0.0f );
#ifdef _MSC_VER
	if ( bSeamless )
	{
		nMossMode = 2;
	}
#endif

	if( pShader->IsSnapshotting() )
	{
		if ( bHasMoss )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER10, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER10, true );
		}

		pShaderShadow->EnableTexture( SHADER_SAMPLER15, true );
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER15, false );

		// look at color and alphamod stuff.
		// Unlit generic never uses the flashlight
		bool bHasEnvmap = params[info.m_nEnvmap]->IsTexture();
		bool bHasNormal = params[info.m_nBumpmap]->IsTexture();
		bool bCanUseBaseAlphaPhongMaskFastPath = (info.m_nBaseMapAlphaPhongMask != -1) && ( params[info.m_nBaseMapAlphaPhongMask]->GetIntValue() != 0 );

		if ( ! ( params[info.m_nBaseTexture]->GetTextureValue()->IsTranslucent() ) )
			bCanUseBaseAlphaPhongMaskFastPath = true;

		pContextData->m_bFastPath =
			(! bHasBump ) &&
			(! bHasSpecularExponentTexture ) &&
			(! bHasPhongTintMap ) &&
			(! bHasPhongWarp ) &&
			(! bHasRimLight ) &&
			(! hasDetailTexture ) &&
			bCanUseBaseAlphaPhongMaskFastPath &&
			(! bHasSelfIllum ) &&
			(! bBlendTintByBaseAlpha );

		// Alpha test: FIXME: shouldn't this be handled in CBaseVSShader::SetInitialShadowState
		pShaderShadow->EnableAlphaTest( bIsAlphaTested );

		if ( info.m_nAlphaTestReference != -1 && params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f )
		{
			pShaderShadow->AlphaFunc( SHADER_ALPHAFUNC_GEQUAL, params[info.m_nAlphaTestReference]->GetFloatValue() );
		}

		if (params[info.m_nBaseTexture]->IsTexture())
		{
			pShader->SetDefaultBlendingShadowState( info.m_nBaseTexture, true );
		}

		if ( bHasEnvmap )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER8, true );	// Cubic environment map
			if( g_pHardwareConfig->GetHDRType() == HDR_TYPE_NONE )
			{
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER8, true );
			}
		}

		unsigned int flags = VERTEX_POSITION;
		if( bHasNormal )
		{
			flags |= VERTEX_NORMAL;
		}

		// Always enable...will bind white if nothing specified...
		pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );		// Base (albedo) map
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );

		// light buffer
		pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER4, false );
		pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER5, false );
		pShaderShadow->EnableTexture( SHADER_SAMPLER6, true );
		pShaderShadow->EnableSRGBRead( SHADER_SAMPLER6, false );

		if ( bHasBaseTextureWrinkle || bHasBumpWrinkle )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER9, true );	// Base wrinkle
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER9, true );
			pShaderShadow->EnableTexture( SHADER_SAMPLER10, true );	// Base stretch
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER10, true );
		}

		if( bHasDiffuseWarp )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );	// Diffuse warp texture
		}

		if( bHasPhongWarp )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );	// Specular warp texture
		}

		// Specular exponent map or dummy
		pShaderShadow->EnableTexture( SHADER_SAMPLER7, true );	// Specular exponent map

		// Normal map
		pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );		// Normal map

		if ( ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture() && !( bHasBaseTextureWrinkle || bHasBumpWrinkle ) )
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

		if ( hasDetailTexture )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER13, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER13, IsSRGBDetailTexture( nDetailBlendMode ) );
		}

		if ( bHasSelfIllum )
		{
			pShaderShadow->EnableTexture( SHADER_SAMPLER14, true );
		}

		if( bHasVertexColor || bHasVertexAlpha )
		{
			flags |= VERTEX_COLOR;
		}

		pShaderShadow->EnableSRGBWrite( true );

		// texcoord0 : base texcoord, texcoord2 : decal hw morph delta
		int nTexCoordCount = 1;
		int pTexCoordDim[3] = { 2, 0, 3 };

		// Special morphed decal information 
		if ( bIsDecal && g_pHardwareConfig->HasFastVertexTextures() )
		{
			nTexCoordCount = 3;
		}

		// This shader supports compressed vertices, so OR in that flag:
		flags |= VERTEX_FORMAT_COMPRESSED | VERTEX_FORMAT_PAD_POS_NORM;

		pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, pTexCoordDim, 4 );

		// The vertex shader uses the vertex id stream
		SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_STATIC_VERTEX_SHADER( gbskin_vs30_togl );
#else
		DECLARE_STATIC_VERTEX_SHADER( gbskin_vs30 );
#endif
		SET_STATIC_VERTEX_SHADER_COMBO( SEAMLESS, bSeamless );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_STATIC_VERTEX_SHADER( gbskin_vs30_togl );
#else
		SET_STATIC_VERTEX_SHADER( gbskin_vs30 );
#endif

#ifdef OSX
		if ( MacMetalShaders() )
		{
			DECLARE_STATIC_PIXEL_SHADER( gbskin_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( RIMLIGHT, bHasRimLight );
			SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( POM, bPom );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && bHasPhong );
			SET_STATIC_PIXEL_SHADER_COMBO( PHONGWARPTEXTURE, bHasPhongWarp && bHasPhong );
			SET_STATIC_PIXEL_SHADER_COMBO( WRINKLEMAP, bHasBaseTextureWrinkle || bHasBumpWrinkle );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, hasDetailTexture );
			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 6 );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
			SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( FASTPATH_NOBUMP, pContextData->m_bFastPath );
			SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
			SET_STATIC_PIXEL_SHADER_COMBO( WEBBURN, bHasWebShader );
			SET_STATIC_PIXEL_SHADER( gbskin_ps30 );
		}
		else
		{
			DECLARE_STATIC_PIXEL_SHADER( gbskin_ps30_togl );
			SET_STATIC_PIXEL_SHADER_COMBO( POM, bPom );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && bHasPhong );
			SET_STATIC_PIXEL_SHADER_COMBO( PHONGWARPTEXTURE, bHasPhongWarp && bHasPhong );
			SET_STATIC_PIXEL_SHADER_COMBO( WRINKLEMAP, bHasBaseTextureWrinkle || bHasBumpWrinkle );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, hasDetailTexture );
			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 6 );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
			SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( FASTPATH_NOBUMP, pContextData->m_bFastPath );
			SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
			SET_STATIC_PIXEL_SHADER_COMBO( WEBBURN, bHasWebShader );
			int psh_forgot_to_set_static_RIMLIGHT = 0;
			int psh_forgot_to_set_static_MOSS = 0;
			SET_STATIC_PIXEL_SHADER( gbskin_ps30_togl );
		}
#else
#line 780
#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_STATIC_PIXEL_SHADER( gbskin_ps30_togl );
#else
		DECLARE_STATIC_PIXEL_SHADER( gbskin_ps30 );
		SET_STATIC_PIXEL_SHADER_COMBO( RIMLIGHT, bHasRimLight );
		SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
#endif
		SET_STATIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
		SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
		SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && bHasPhong );
		SET_STATIC_PIXEL_SHADER_COMBO( PHONGWARPTEXTURE, bHasPhongWarp && bHasPhong );
		SET_STATIC_PIXEL_SHADER_COMBO( WRINKLEMAP, bHasBaseTextureWrinkle || bHasBumpWrinkle );
		SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, hasDetailTexture );
		ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 6 );
		SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
		SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, bHasEnvmap );
		SET_STATIC_PIXEL_SHADER_COMBO( FASTPATH_NOBUMP, pContextData->m_bFastPath );
		SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
		SET_STATIC_PIXEL_SHADER_COMBO( WEBBURN, bHasWebShader );
#if defined( DX_TO_GL_ABSTRACTION )
		int psh_forgot_to_set_static_RIMLIGHT = 0;
		int psh_forgot_to_set_static_MOSS = 0;
		SET_STATIC_PIXEL_SHADER( gbskin_ps30_togl );
#else
		SET_STATIC_PIXEL_SHADER( gbskin_ps30 );
#endif
#endif
#line 807

		pShader->DefaultFog();

		// HACK HACK HACK - enable alpha writes all the time so that we have them for
		// underwater stuff and writing depth to dest alpha
		// But only do it if we're not using the alpha already for translucency
		pShaderShadow->EnableAlphaWrites( bFullyOpaque );
	}

	if ( pShaderAPI && ( bNewContext || pContextData->m_bMaterialVarsChanged ) )
	{
		pContextData->m_SemiStaticCmdsOut.Reset();
		pContextData->m_bMaterialVarsChanged = false;

		if ( bHasMoss )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER10, info.m_nMossTexture, -1 );

#ifdef _MSC_VER
			float vMossParams[8];
			vMossParams[4] = cosf( DEG2RAD( GetFloatParam( info.m_nMossAngleTheta, params, 0.0f ) * 0.5f ) );
			vMossParams[5] = cosf( DEG2RAD( GetFloatParam( info.m_nMossAnglePhi, params, 0.0f ) * 0.5f ) );
			if ( info.m_nMossAngleFalloff != -1 )
				vMossParams[6] = params[info.m_nMossAngleFalloff]->GetFloatValue();
			else
				vMossParams[6] = 0.0f;
			if ( info.m_nMossBlendFactor != -1 )
				vMossParams[7] = params[info.m_nMossBlendFactor]->GetFloatValue();
			else
				vMossParams[7] = 0.0f;
			const float *vMossRefDirection = params[info.m_nMossRefDirection]->GetVecValue();
			vMossParams[0] = vMossRefDirection[0];
			vMossParams[1] = vMossRefDirection[1];
			vMossParams[2] = vMossRefDirection[2];
			vMossParams[3] = GetFloatParam( info.m_nSeamlessScale, params, 0.0f ) * GetFloatParam( info.m_nMossScale, params, 1.0f );
#else
			float flCosTheta = ( info.m_nMossAngleTheta != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAngleTheta]->GetFloatValue() * 0.5f ) ) : 1.0f;
			float flCosPhi = ( info.m_nMossAnglePhi != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAnglePhi]->GetFloatValue() * 0.5f ) ) : 1.0f;
			float flFalloff = GetFloatParam( info.m_nMossAngleFalloff, params, 0.0f );
			float flBlendFactor = GetFloatParam( info.m_nMossBlendFactor, params, 0.0f );
			const float *vMossRefDirection = params[info.m_nMossRefDirection]->GetVecValue();
			float vMossParams[8] = { vMossRefDirection[0], vMossRefDirection[1], vMossRefDirection[2],
				GetFloatParam( info.m_nSeamlessScale, params, 0.0f ) * GetFloatParam( info.m_nMossScale, params, 1.0f ),
				flCosTheta, flCosPhi, flFalloff, flBlendFactor };
#endif
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 98, vMossParams, 2 );
		}

		if ( bHasBaseTexture )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
		}
		else
		{
			pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
		}

		if ( bHasBaseTextureWrinkle )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nWrinkle, info.m_nBaseTextureFrame );
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER10, info.m_nStretch, info.m_nBaseTextureFrame );
		}
		else if ( bHasBumpWrinkle )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nBaseTexture, info.m_nBaseTextureFrame );
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER10, info.m_nBaseTexture, info.m_nBaseTextureFrame );
		}

		if( bHasDiffuseWarp && bHasPhong )
		{
			if ( r_lightwarpidentity.GetBool() )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_IDENTITY_LIGHTWARP );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nDiffuseWarpTexture, -1 );
			}
		}

		if( bHasPhongWarp )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER1, info.m_nPhongWarpTexture, -1 );
		}

		if( bHasSpecularExponentTexture && bHasPhong )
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
			if( bHasBump )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
			}
			if ( bHasBaseTextureWrinkle || bHasBumpWrinkle )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER11, TEXTURE_NORMALMAP_FLAT );
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_NORMALMAP_FLAT );
			}
		}

		if ( ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture() )
		if ( !bHasBumpWrinkle && !bHasBaseTextureWrinkle )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nHeightMap, info.m_nBumpFrame );
		}

		if ( hasDetailTexture )
		{
			pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER13, info.m_nDetail, info.m_nDetailFrame );
		}

		if ( bHasSelfIllum )
		{
			if ( bHasSelfIllumMask )												// Separate texture for self illum?
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER14, info.m_nSelfIllumMask, -1 );	// Bind it
			}
			else																	// else
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER14, TEXTURE_BLACK );	// Bind dummy
			}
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

		if ( hasDetailTexture )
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

		pContextData->m_SemiStaticCmdsOut.SetPixelShaderStateAmbientLightCube( 4 );
		pContextData->m_SemiStaticCmdsOut.CommitPixelShaderLighting( 20 );
		pContextData->m_SemiStaticCmdsOut.SetAmbientCubeDynamicStateVertexShader();
		pContextData->m_SemiStaticCmdsOut.SetPixelShaderFogParams( 12 );
		pContextData->m_SemiStaticCmdsOut.End();
	}

	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		if ( IsTextureSet( info.m_nEnvmap, params ) )
		{
			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER8, info.m_nEnvmap, info.m_nEnvmapFrame );
		}

		LightState_t lightState = { 0, false, false };
		pShaderAPI->GetDX9LightState( &lightState );

		bool bHasEnvmap = params[info.m_nEnvmap]->IsTexture();
		MaterialFogMode_t fogType = pShaderAPI->GetSceneFogMode();
		int numBones = pShaderAPI->GetCurrentNumBones();

		bool bWriteDepthToAlpha = false;
		bool bWriteWaterFogToAlpha = false;
		if ( bFullyOpaque )
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = ( fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		}

#ifdef _MSC_VER
		bool bIsRenderingViewModels = false;
		int nLightBufferQuality = ( nGBufferMode == 2 ) ? 0 : pShaderAPI->GetGLightBuffer_qualityLevel();
		bool bCSMEnabled = ( nGBufferMode != 2 ) && g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping();
#else
		int nLightBufferQuality = 0;
		bool bCSMEnabled = false;
		if ( nGBufferMode != 2 )
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
			bCSMEnabled = g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping();
		}
#endif

		pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, VERTEX_SHADER_SHADER_SPECIFIC_CONST_7, SHADER_VERTEXTEXTURE_SAMPLER0, bIsDecal );

		static ConVarRef r_bakedvertexlit_streams( "r_bakedvertexlit_streams", true );
		static ConVarRef r_bakedvertexlit_version( "r_bakedvertexlit_version", true );

#ifdef _MSC_VER
		int nVertexShaderStaticLightingVariant = lightState.m_bStaticLightVertex ? ( ( r_bakedvertexlit_streams.GetInt() == 4 ) ? 2 : 1 ) : 0;
#else
		int nVertexShaderStaticLightingVariant = 0;
		if ( lightState.m_bStaticLightVertex )
		{
			nVertexShaderStaticLightingVariant = ( r_bakedvertexlit_streams.GetInt() == 4 ) ? 2 : 1;
		}

		bool bIsRenderingViewModels = false;
#endif

		if ( bCSMEnabled )
		{
			ITexture *pDepthTextureAtlas = NULL;
			const CascadedShadowMappingState_t &cascadeState = pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, false );
			bIsRenderingViewModels = cascadeState.m_bIsRenderingViewModels;
			if ( pDepthTextureAtlas )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER15, pDepthTextureAtlas, 0 );

				Vector4D vLightColor = cascadeState.m_vLightColor;
				float flLightScale = 0.5f;
				if ( r_bakedvertexlit_version.GetInt() == 1 )
					flLightScale = 0.33333334f;
				vLightColor.AsVector3D() *= flLightScale;
				float flMax = Max( vLightColor.x, Max( vLightColor.y, vLightColor.z ) );
				if ( flMax > 4.0f )
				if ( nVertexShaderStaticLightingVariant != 2 )
				{
					vLightColor.AsVector3D() /= ( flMax / 4.0f );
				}
				DynamicCmdsOut.SetPixelShaderConstant( 64, vLightColor.Base(), 1 );
			}
			else
			{
				bCSMEnabled = false;
			}
		}

#ifdef _MSC_VER
		Vector4D vDirLights( 0.0f, 0.0f, 0.0f, 0.0f );
		int nDirLights = 0;
		for ( int i = 0; i < pShaderAPI->GetMaxLights(); i++ )
		{
			switch ( pShaderAPI->GetLight( i ).m_Type )
			{
			case MATERIAL_LIGHT_DIRECTIONAL:
				nDirLights++;
				break;
			}
		}
		for ( int i = 0; i < nDirLights; i++ )
		{
			vDirLights[i] = 1.0f;
		}
		DynamicCmdsOut.SetPixelShaderConstant( 65, vDirLights.Base(), 1 );
#else
		{
			Vector4D vDirLights( 0.0f, 0.0f, 0.0f, 0.0f );
			int nDirLights = 0;
			for ( int i = 0; i < pShaderAPI->GetMaxLights(); i++ )
			{
				if ( pShaderAPI->GetLight( i ).m_Type == MATERIAL_LIGHT_DIRECTIONAL )
					nDirLights++;
			}
			for ( int i = 0; i < nDirLights; i++ )
			{
				vDirLights[i] = 1.0f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 65, vDirLights.Base(), 1 );
		}
#endif

		if ( bPom )
		{
			float vPomScale[4] = { params[info.m_nPOMScale]->GetFloatValue(), 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );
		}

		if ( lightState.m_bStaticLightVertex )
		{
			Vector4D vStaticLightParams;
#ifdef _MSC_VER
			if ( r_bakedvertexlit_streams.GetInt() > 1 )
			{
				if ( r_bakedvertexlit_version.GetInt() == 1 )
					vStaticLightParams.x = 2.0f;
				else
					vStaticLightParams.x = 1.0f;
			}
			else
			{
				vStaticLightParams.x = 0.0f;
			}
			if ( r_bakedvertexlit_version.GetInt() == 1 )
				vStaticLightParams.y = 1.0f;
			else
				vStaticLightParams.y = sqrtf( 3.0f );
#else
			float flMode = 0.0f;
			if ( r_bakedvertexlit_streams.GetInt() > 1 )
			{
				flMode = ( r_bakedvertexlit_version.GetInt() == 1 ) ? 2.0f : 1.0f;
			}
			vStaticLightParams.x = flMode;
			vStaticLightParams.y = ( r_bakedvertexlit_version.GetInt() == 1 ) ? 1.0f : sqrtf( 3.0f );
#endif
			DynamicCmdsOut.SetPixelShaderConstant( 128, vStaticLightParams.Base(), 1 );
		}

		if ( !pContextData->m_bFastPath )
		{
			bHasPhongExponentFactor = false;
		}

		if ( IsTextureSet( info.m_nEnvmap, params ) )
		{
			Vector4D vOrigin, vBoxMin, vBoxMax;
			if ( !params[info.m_nEnvmap]->GetLocalParallaxCubemapVolume( vOrigin.AsVector3D(), vBoxMin.AsVector3D(), vBoxMax.AsVector3D() ) )
			{
				if ( IS_PARAM_DEFINED( info.m_nEnvmapParallaxOrigin ) )
					params[info.m_nEnvmapParallaxOrigin]->GetVecValue( vOrigin.Base(), 3 );
				if ( IS_PARAM_DEFINED( info.m_nEnvmapParallaxBoxMin ) )
					params[info.m_nEnvmapParallaxBoxMin]->GetVecValue( vBoxMin.Base(), 3 );
				if ( IS_PARAM_DEFINED( info.m_nEnvmapParallaxBoxMax ) )
					params[info.m_nEnvmapParallaxBoxMax]->GetVecValue( vBoxMax.Base(), 3 );
			}
			DynamicCmdsOut.SetPixelShaderConstant( 48, vOrigin.Base(), 1 );
			DynamicCmdsOut.SetPixelShaderConstant( 49, vBoxMin.Base(), 1 );
			DynamicCmdsOut.SetPixelShaderConstant( 50, vBoxMax.Base(), 1 );
		}

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_VERTEX_SHADER( gbskin_vs30_togl );
#else
		DECLARE_DYNAMIC_VERTEX_SHADER( gbskin_vs30 );
#endif
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHTING, nVertexShaderStaticLightingVariant );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pShaderAPI->IsHWMorphingEnabled() );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbskin_vs30_togl );
#else
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbskin_vs30 );
#endif

#ifdef OSX
		if ( MacMetalShaders() )
		{
			DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_ps30 );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( PHONG_USE_EXPONENT_FACTOR, bHasPhongExponentFactor );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( STATIC_LIGHTING, lightState.m_bStaticLightVertex );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITEWATERFOGTODESTALPHA, bWriteWaterFogToAlpha );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, bWriteDepthToAlpha );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
			SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_ps30 );
		}
		else
		{
			DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_ps30_togl );
			int psh_forgot_to_set_dynamic_PHONG_USE_EXPONENT_FACTOR = 0;
			SET_DYNAMIC_PIXEL_SHADER_COMBO( STATIC_LIGHTING, lightState.m_bStaticLightVertex );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITEWATERFOGTODESTALPHA, bWriteWaterFogToAlpha );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, bWriteDepthToAlpha );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
			SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
			SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_ps30_togl );
		}
#else
#line 1190
#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_ps30_togl );
		int psh_forgot_to_set_dynamic_PHONG_USE_EXPONENT_FACTOR = 0;
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbskin_ps30 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( PHONG_USE_EXPONENT_FACTOR, bHasPhongExponentFactor );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( STATIC_LIGHTING, lightState.m_bStaticLightVertex );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITEWATERFOGTODESTALPHA, bWriteWaterFogToAlpha );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, bWriteDepthToAlpha );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, pShaderAPI->GetPixelFogCombo() );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbskin_ps30 );
#endif
#endif
#line 1208

#ifdef _MSC_VER
		bool bUnusedTexCoords[3] = { false, false, !pShaderAPI->IsHWMorphingEnabled() || !bIsDecal };
		pShaderAPI->MarkUnusedVertexFields( 0, 3, bUnusedTexCoords );
#else
		{
			bool bUnusedTexCoords[3] = { false, false, !pShaderAPI->IsHWMorphingEnabled() || !bIsDecal };
			pShaderAPI->MarkUnusedVertexFields( 0, 3, bUnusedTexCoords );
		}
#endif

		static ConVarRef r_nr_deferred_AA_fix_multiplier( "r_nr_deferred_AA_fix_multiplier" );
		switch ( nGBufferMode )
		{
		case 0:
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			Vector4D vScreenParams;
			vScreenParams.x = 1.0f / viewport.m_nWidth;
			vScreenParams.y = 1.0f / viewport.m_nHeight;
			vScreenParams.z = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vScreenParams.x;
			vScreenParams.w = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vScreenParams.y;
			DynamicCmdsOut.SetPixelShaderConstant( 15, vScreenParams.Base(), 1 );

			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER4, pShaderAPI->GetGBufferTexLightDiffNeg(), 0 );
			if ( nLightBufferQuality )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, pShaderAPI->GetGBufferTexLightSpec(), 0 );
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER6, pShaderAPI->GetGBufferTexLightRim(), 0 );
			}
			break;
		}
		case 1:
		{
			Vector4D vGBufferParams( 0.694f, 0.0f, 0.0f, bIsRenderingViewModels ? 64 : 0 );
			if ( bIsAlphaTested && ( info.m_nAlphaTestReference != -1 ) )
			if ( ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
			{
				vGBufferParams.x = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 15, vGBufferParams.Base(), 1 );
			break;
		}
		default:
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			Vector4D vScreenParams;
			vScreenParams.x = 1.0f / viewport.m_nWidth;
			vScreenParams.y = 1.0f / viewport.m_nHeight;
			vScreenParams.z = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vScreenParams.x;
			vScreenParams.w = ( r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f ) * vScreenParams.y;
			DynamicCmdsOut.SetPixelShaderConstant( 15, vScreenParams.Base(), 1 );
			DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER4, TEXTURE_BLACK );
			break;
		}
		}

		pShader->SetModulationPixelShaderDynamicState_LinearColorSpace( 1 );
		DynamicCmdsOut.SetPixelShaderConstant_W( 0, info.m_nSelfIllumTint, fBlendFactor );
		bool bInvertPhongMask = ( info.m_nInvertPhongMask != -1 ) && ( params[info.m_nInvertPhongMask]->GetIntValue() != 0 );
		float fInvertPhongMask = bInvertPhongMask ? 1 : 0;

		bool bHasBaseAlphaPhongMask = (info.m_nBaseMapAlphaPhongMask != -1) && ( params[info.m_nBaseMapAlphaPhongMask]->GetIntValue() != 0 );
		float fHasBaseAlphaPhongMask = bHasBaseAlphaPhongMask ? 1 : 0;
		// Controls for lerp-style paths through shader code
		float vShaderControls[4];
		vShaderControls[0] = fHasBaseAlphaPhongMask;
		vShaderControls[1] = 0.0f;
		vShaderControls[2] = flTintReplacementAmount;
		vShaderControls[3] = fInvertPhongMask;
		DynamicCmdsOut.SetPixelShaderConstant( 27, vShaderControls, 1 );

		if ( bHasSelfIllumFresnel )
		{
			float vConstScaleBiasExp[4] = { 1.0f, 0.0f, 1.0f, 0.0f };
			float flMin = IS_PARAM_DEFINED( info.m_nSelfIllumFresnelMinMaxExp ) ? params[info.m_nSelfIllumFresnelMinMaxExp]->GetVecValue()[0] : 0.0f;
			float flMax = IS_PARAM_DEFINED( info.m_nSelfIllumFresnelMinMaxExp ) ? params[info.m_nSelfIllumFresnelMinMaxExp]->GetVecValue()[1] : 1.0f;
			float flExp = IS_PARAM_DEFINED( info.m_nSelfIllumFresnelMinMaxExp ) ? params[info.m_nSelfIllumFresnelMinMaxExp]->GetVecValue()[2] : 1.0f;

			vConstScaleBiasExp[1] = ( flMax != 0.0f ) ? ( flMin / flMax ) : 0.0f; // Bias
			vConstScaleBiasExp[0] = 1.0f - vConstScaleBiasExp[1]; // Scale
			vConstScaleBiasExp[2] = flExp; // Exp
			vConstScaleBiasExp[3] = flMax; // Brightness

			DynamicCmdsOut.SetPixelShaderConstant( 3, vConstScaleBiasExp, 1 );
		}

		// Setting .x to 1 means to apply Fresnel to env map.  Setting w to 1 means use separate selfillummask
		float vEnvMapFresnel_SelfIllumMask[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		vEnvMapFresnel_SelfIllumMask[3] = bHasSelfIllumMask ? 1.0f : 0.0f;

		if( bHasEnvmap )
		{
			float vEnvMapTint_MaskControl[4] = {1.0f, 1.0f, 1.0f, 0.0f};

			// If we have a tint, grab it
			if ( (info.m_nEnvmapTint != -1) && params[info.m_nEnvmapTint]->IsDefined() )
				params[info.m_nEnvmapTint]->GetVecValue(vEnvMapTint_MaskControl, 3);

			// Set control for source of env map mask (normal alpha or base alpha)
			vEnvMapTint_MaskControl[3] = bHasNormalMapAlphaEnvmapMask ? 1.0f : 0.0f;

			if ( (info.m_nEnvmapFresnel != -1) && params[info.m_nEnvmapFresnel]->IsDefined() )
				vEnvMapFresnel_SelfIllumMask[0] = params[info.m_nEnvmapFresnel]->GetFloatValue();

			DynamicCmdsOut.SetPixelShaderConstant( 2, vEnvMapTint_MaskControl, 1 );
		}

		DynamicCmdsOut.SetPixelShaderConstant( 10, vEnvMapFresnel_SelfIllumMask, 1 );

		// Pack Phong exponent in with the eye position
		float vEyePos_SpecExponent[4], vFresnelRanges_SpecBoost[4] = {1, 0.5, 1, 1}, vRimBoost[4] = {1, 1, 1, 1};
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

		// Get the tint parameter
		if ( (info.m_nPhongTint != -1) && params[info.m_nPhongTint]->IsDefined() )
		{
			params[info.m_nPhongTint]->GetVecValue(vSpecularTint, 3);
		}

		// Get the rim light power (goes in w of Phong tint)
		if ( bHasRimLight && (info.m_nRimLightPower != -1) && params[info.m_nRimLightPower]->IsDefined() )
		{
			vSpecularTint[3] = params[info.m_nRimLightPower]->GetFloatValue();
			vSpecularTint[3] = max(vSpecularTint[3], 1.0f);	// Make sure this is at least 1
		}

		// Get the rim boost (goes in w of flashlight position)
		if ( bHasRimLight && (info.m_nRimLightBoost != -1) && params[info.m_nRimLightBoost]->IsDefined() )
		{
			vRimBoost[3] = params[info.m_nRimLightBoost]->GetFloatValue();
		}

		Vector4D vRimMaskControl( 0, 0, 0, 0 );
		vRimMaskControl[0] = bHasRimMaskMap ? params[info.m_nRimMask]->GetFloatValue() : 0.0f;

		if ( bHasWebShader )
		{
			vRimMaskControl[1] = ( dev_web_burn_test_factor.GetFloat() < 0.0f ) ? GetFloatParam( info.m_nWebBurnFactor, params, 0.0f ) : dev_web_burn_test_factor.GetFloat();
			vRimMaskControl[2] = ( dev_web_glow_threshold.GetFloat() < 0.0f ) ? GetFloatParam( info.m_nWebGlowThreshold, params, 0.0f ) : dev_web_glow_threshold.GetFloat();
			const float *pWebGlowColor = params[info.m_nWebGlowColor]->GetVecValue();
			Vector vWebGlowColor( pWebGlowColor[0], pWebGlowColor[1], pWebGlowColor[2] );
			vRimBoost[0] = vWebGlowColor.x;
			vRimBoost[1] = vWebGlowColor.y;
			vRimBoost[2] = vWebGlowColor.z;
		}

		// Rim mask...if this is true, use alpha channel of spec exponent texture to mask the rim term
		DynamicCmdsOut.SetPixelShaderConstant( 13, vRimMaskControl.Base(), 1 );

		// If it's all zeros, there was no constant tint in the vmt
		if ( (vSpecularTint[0] == 0.0f) && (vSpecularTint[1] == 0.0f) && (vSpecularTint[2] == 0.0f) )
		{
			if ( bHasPhongTintMap )				// If we have a map to use, tell the shader
			{
				vSpecularTint[0] = -1;
			}
			else								// Otherwise, just tint with white
			{
				vSpecularTint[0] = 1.0f;
				vSpecularTint[1] = 1.0f;
				vSpecularTint[2] = 1.0f;
			}
		}

		if ( (info.m_nPhongFresnelRanges != -1) && params[info.m_nPhongFresnelRanges]->IsDefined() )
		{
			params[info.m_nPhongFresnelRanges]->GetVecValue( vFresnelRanges_SpecBoost, 3 );	// Grab optional Fresnel range parameters
			// Change fresnel range encoding from (min, mid, max) to ((mid-min)*2, mid, (max-mid)*2)
			vFresnelRanges_SpecBoost[0] = (vFresnelRanges_SpecBoost[1] - vFresnelRanges_SpecBoost[0]) * 2;
			vFresnelRanges_SpecBoost[2] = (vFresnelRanges_SpecBoost[2] - vFresnelRanges_SpecBoost[1]) * 2;
		}

		if ( (info.m_nPhongBoost != -1 ) && params[info.m_nPhongBoost]->IsDefined() )
			vFresnelRanges_SpecBoost[3] = params[info.m_nPhongBoost]->GetFloatValue();
		else
			vFresnelRanges_SpecBoost[3] = 1.0f;
		vFresnelRanges_SpecBoost[3] *= ( g_pConfig->UseSpecular() ? 1.0f : 0.0f );
		DynamicCmdsOut.SetPixelShaderConstant( 11, vEyePos_SpecExponent, 1 );
		DynamicCmdsOut.SetPixelShaderConstant( 19, vFresnelRanges_SpecBoost, 1 );
		DynamicCmdsOut.SetPixelShaderConstant( 14, vRimBoost, 1 );	// Rim boost in w on non-flashlight pass
		DynamicCmdsOut.SetPixelShaderConstant( 26, vSpecularTint, 1 );

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}
