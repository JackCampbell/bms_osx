//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for VertexLitGeneric (GBProp shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "vertexlitgeneric_dx9_helper.h"
#include "gbprop_helper.h"
#include "bms_shader_convars.h"

#include "GBProp_vs30.inc"
#include "GBProp_vs30_togl.inc"
#include "GBProp_ps30.inc"
#include "GBProp_ps30_togl.inc"
#include "GBProp_Gbuffer_vs30.inc"
#include "GBProp_Gbuffer_ps30.inc"
#include "GBProp_Gbuffer_ps30_togl.inc"
#include "gbprop_linux_ps30.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBProp_GBuffer_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
							 bool bVertexLitGeneric, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
							 CBasePerMaterialContextData **pContextDataPtr )
{
	CVertexLitGeneric_DX9_Context *pContextData = reinterpret_cast< CVertexLitGeneric_DX9_Context *> ( *pContextDataPtr );

	bool bNewContext = false;
	if ( !pContextData )
	{
		bNewContext = true;
		++g_nSnapShots;
		pContextData = new CVertexLitGeneric_DX9_Context;
		*pContextDataPtr = pContextData;

		pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
		pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
		pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
	}

	if ( pContextData->m_bForceMinimal || pContextData->m_bTexturedPolys || pContextData->m_bOnePixelTextures )
	{
		DrawGBProp_GBuffer_DX9_Debug( pShader, params, pShaderAPI, pShaderShadow, bVertexLitGeneric, info, vertexCompression, pContextDataPtr, bNewContext );
		return;
	}

	bool bHasSelfIllum = IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
#ifdef _MSC_VER
	bool bAlphaTest2 = bVertexLitGeneric && bHasSelfIllum && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 );
	bool bHasAlpha2Map = bAlphaTest2 && IsTextureSet( info.m_nAlphaTest2Texture, params );
	bool bHasBump = !bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
	bool bTreeSway = r_treesway_force_off.GetBool() ? false : ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
#else
	bool bAlphaTest2 = bHasSelfIllum && bVertexLitGeneric && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 );
	bool bHasAlpha2Map = bAlphaTest2 && IsTextureSet( info.m_nAlphaTest2Texture, params );
	bool bHasBump = !bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
	bool bTreeSway = !r_treesway_force_off.GetBool() && ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
#endif
	bool bMorphing = ( !pShaderAPI || pShaderAPI->IsHWMorphingEnabled() ) && !bTreeSway && g_pHardwareConfig->HasFastVertexTextures();
	bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;

	if ( pShader->IsSnapshotting() || bNewContext || pContextData->m_bMaterialVarsChanged )
	{
		int nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
#ifdef _MSC_VER
		bool bHasSpecMap = !bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );
#else
		bool bHasSpecMap = false;
		if ( !bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nSpecMode )
			bHasSpecMap = IsTextureSet( info.m_nSpecMapTexture, params );
#endif

		float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
		bool bHasDetailTexture = IsTextureSet( info.m_nDetail, params );
		int nDetailBlendMode = bHasDetailTexture ? GetIntParam( info.m_nDetailTextureCombineMode, params ) : 0;
		int nDetailTranslucencyTexture = -1;
		if ( bHasDetailTexture )
		{
			if ( ( nDetailBlendMode == 6 ) && ( ! (g_pHardwareConfig->SupportsPixelShaders_2_b() ) ) )
			{
				nDetailBlendMode = 5;								// skip fancy threshold blending if ps2.0
			}
			if ( ( fBlendFactor > FLT_EPSILON ) && ( ( nDetailBlendMode == 3 ) || ( nDetailBlendMode == 8 ) || ( nDetailBlendMode == 9 ) ) )
				nDetailTranslucencyTexture = info.m_nDetail;
		}

		bool bBlendTintByBaseAlpha = IsBoolSet( info.m_nBlendTintByBaseAlpha, params );

		BlendType_t nBlendType;
		bool bHasBaseTexture = IsTextureSet( info.m_nBaseTexture, params );
		if ( bHasBaseTexture )
		{
			// if base alpha is used for tinting, ignore the base texture for computing translucency
			nBlendType = pShader->EvaluateBlendRequirements( bBlendTintByBaseAlpha ? -1 : info.m_nBaseTexture, true, nDetailTranslucencyTexture );
		}
		else
		{
			nBlendType = pShader->EvaluateBlendRequirements( info.m_nEnvmapMask, false );
		}

		bool bHasVertexAlpha = bVertexLitGeneric ? false : IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );

		int nTreeSwayMode = GetIntParam( info.m_nTreeSway, params, 0 );
		nTreeSwayMode = clamp( nTreeSwayMode, 0, 2 );

		if ( pShader->IsSnapshotting() )
		{
			if ( bHasAlpha2Map )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER12, true );
			}

			if ( bHasSpecMap )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER5, false );
			}

			if ( info.m_nVertexAlphaTest != -1 && params[info.m_nVertexAlphaTest]->GetIntValue() > 0 )
			{
				bHasVertexAlpha = true;
			}

			pShader->SetBlendingShadowState( nBlendType );

			unsigned int flags = VERTEX_POSITION;
#ifdef _MSC_VER
			int userDataSize = 0;
#endif
			if ( bHasBump )
			{
				flags |= VERTEX_NORMAL;
			}

			// basetexture
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
			if ( bHasBaseTexture )
			{
				if ( ( info.m_nGammaColorRead != -1 ) && ( params[info.m_nGammaColorRead]->GetIntValue() == 1 ) )
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
				else
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );
			}

			pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, IsSRGBDetailTexture( nDetailBlendMode ) );

			pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );

#ifndef _MSC_VER
			int userDataSize = 0;
#endif
			if ( bHasBump )
			{
				userDataSize = 4; // tangent S
				if ( IsTextureSet( info.m_nHeightMap, params ) )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER13, true );
				}
			}

			if ( bHasVertexAlpha )
			{
				flags |= VERTEX_COLOR;
			}

			pShaderShadow->EnableSRGBWrite( false );

			// texcoord0 : base texcoord
			int pTexCoordDim[3] = { 2, 2, 3 };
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
#ifdef _MSC_VER
			if ( bIsDecal && bMorphing )
#else
			if ( bMorphing && bIsDecal )
#endif
			{
				nTexCoordCount = 3;
			}

			// This shader supports compressed vertices, so OR in that flag:
			flags |= VERTEX_FORMAT_COMPRESSED | VERTEX_FORMAT_PAD_POS_NORM;

			pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, pTexCoordDim, userDataSize );

			// The vertex shader uses the vertex id stream
			SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

			DECLARE_STATIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( TREESWAY, bTreeSway ? nTreeSwayMode : 0 );
			SET_STATIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
#else
			DECLARE_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30 );
#endif
			SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested || bHasAlpha2Map );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, bHasAlpha2Map );
#if defined( DX_TO_GL_ABSTRACTION )
			SET_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
#else
			SET_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30 );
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

			if ( bHasDetailTexture )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nDetail, info.m_nDetailFrame );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_BLACK );
			}

			VMatrix mat;
			MatrixSetIdentity( mat );

			if ( info.m_nBaseTextureTransform != -1 )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, mat.Base(), 2 );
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
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, mat.Base(), 2 );
			}

			if ( bTreeSway )
			{
#ifdef _MSC_VER
				float flParams[4] = {
					GetFloatParam( info.m_nTreeSwaySpeedHighWindMultiplier, params, 2.0f ),
					GetFloatParam( info.m_nTreeSwayScrumbleFalloffExp, params, 1.0f ),
					GetFloatParam( info.m_nTreeSwayFalloffExp, params, 1.0f ),
					GetFloatParam( info.m_nTreeSwayScrumbleSpeed, params, 3.0f )
				};
#else
				float flParams[4];
				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeedHighWindMultiplier, params, 2.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayScrumbleFalloffExp, params, 1.0f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayFalloffExp, params, 1.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayScrumbleSpeed, params, 3.0f );
#endif
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, flParams );

				flParams[0] = GetFloatParam( info.m_nTreeSwayHeight, params, 1000.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayStartHeight, params, 0.1f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayRadius, params, 300.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayStartRadius, params, 0.2f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, flParams );

				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeed, params, 1.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayStrength, params, 10.0f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayScrumbleFrequency, params, 12.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayScrumbleStrength, params, 10.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, flParams );
			}

			if ( !g_pConfig->m_bFastNoBump && bHasBump )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBumpmap, info.m_nBumpFrame );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
			}

			if ( IsTextureSet( info.m_nHeightMap, params ) )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER13, info.m_nHeightMap, info.m_nBumpFrame );
			}

			if ( bHasSpecMap )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nSpecMapTexture, -1 );
			}

			if ( bHasAlpha2Map )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nAlphaTest2Texture, -1 );
			}

			bool hasNormalMapAlphaEnvmapMask = bHasBump && IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );
			bool hasBaseAlphaEnvmapMask = !hasNormalMapAlphaEnvmapMask && IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK );

			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, bHasBump ? 6 : 9 );

#ifdef _MSC_VER
			bool bSpecularInBaseAlpha = !bBlendTintByBaseAlpha && !hasBaseAlphaEnvmapMask && !bHasSelfIllum;
			if ( !bHasDetailTexture )
			{
				fBlendFactor = 0.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, ( int )bHasDetailTexture, nDetailBlendMode, ( int )bSpecularInBaseAlpha, fBlendFactor );

			float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
			if ( info.m_nSpecularGloss != -1 )
			{
				vSpecularColor[3] = params[info.m_nSpecularGloss]->GetFloatValue();
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 67, vSpecularColor[0], vSpecularColor[1], vSpecularColor[2], vSpecularColor[3] );

			float flWarpIndex = 0.0f;
			if ( info.m_nWarpIndexDiff != -1 )
			{
				flWarpIndex = params[info.m_nWarpIndexDiff]->GetIntValue() + 2;
			}
			bool bHalfLambert = !bHasAlpha2Map && IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT );
			int nHLOff = GetIntParam( info.m_nHalfLambertGBufferOff, params, 0 );
			if ( bHalfLambert && nHLOff <= 0 )
			{
				flWarpIndex += 64.0f;
			}
#else
			float flSpecularInBaseAlpha = 0.0f;
			if ( !hasBaseAlphaEnvmapMask && !bBlendTintByBaseAlpha )
			{
				flSpecularInBaseAlpha = ( int )!bHasSelfIllum;
			}
			if ( !bHasDetailTexture )
			{
				fBlendFactor = 0.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, ( int )bHasDetailTexture, nDetailBlendMode, flSpecularInBaseAlpha, fBlendFactor );

			float vSpecularColor[3] = { 0.0f, 0.0f, 0.0f };
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 67, vSpecularColor[0], vSpecularColor[1], vSpecularColor[2],
				GetFloatParam( info.m_nSpecularGloss, params, 0.0f ) );

			float flWarpIndex = 0.0f;
			if ( info.m_nWarpIndexDiff != -1 )
			{
				flWarpIndex = params[info.m_nWarpIndexDiff]->GetIntValue() + 2;
			}
			bool bHalfLambert = false;
			if ( !bHasAlpha2Map )
				bHalfLambert = IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT );
			int nHLOff = GetIntParam( info.m_nHalfLambertGBufferOff, params, 0 );
			if ( nHLOff <= 0 && bHalfLambert )
			{
				flWarpIndex += 64.0f;
			}
#endif
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 68, flWarpIndex, 0.0f, 0.0f, 0.0f );

			pContextData->m_SemiStaticCmdsOut.End();
		}
	}
	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		int numBones = pShaderAPI->GetCurrentNumBones();
		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		if ( bMorphing )
		{
			pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, ( int )bIsDecal );
		}

#ifdef _MSC_VER
		int nSkinning = ( numBones > 0 ) ? 1 : 0;
		{
			float vParams[4];
			vParams[0] = ( float )nSkinning;
			vParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
			vParams[2] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
			vParams[3] = 0.0f;
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}

		bool bPom = r_pom_enabled.GetBool() && !bHasSelfIllum && !bHasAlpha2Map && bHasBump && IsTextureSet( info.m_nHeightMap, params );
		if ( bPom )
		{
			float vPom[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			vPom[0] = params[info.m_nPOMScale]->GetFloatValue();
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPom, 1 );

			vPom[0] = ( float )params[info.m_nPOMMaxSamples]->GetIntValue();
			vPom[1] = ( float )params[info.m_nPOMMinSamples]->GetIntValue();
			vPom[2] = 0.0f;
			vPom[3] = 0.0f;
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPom, 1 );

			if ( IsBoolSet( info.m_nPOMSilhouettes, params ) )
			{
				float vPomSilhouettes[4] = { params[info.m_nPOMMinU]->GetFloatValue(), params[info.m_nPOMMaxU]->GetFloatValue(),
					params[info.m_nPOMMinV]->GetFloatValue(), params[info.m_nPOMMaxV]->GetFloatValue() };
				DynamicCmdsOut.SetPixelShaderConstant( 43, vPomSilhouettes, 1 );
			}
		}

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
#else
		{
			float vParams[4] = { 0.0f };
			vParams[0] = ( numBones > 0 ) ? 1.0f : 0.0f;
			vParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
			vParams[2] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}

		bool bPom = false;
		if ( r_pom_enabled.GetBool() && !bHasSelfIllum && !bHasAlpha2Map && bHasBump && IsTextureSet( info.m_nHeightMap, params ) )
		{
			float vPomScale[4] = { 0.0f };
			vPomScale[0] = params[info.m_nPOMScale]->GetFloatValue();
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { 0.0f };
			vPomSamples[0] = ( float )params[info.m_nPOMMaxSamples]->GetIntValue();
			vPomSamples[1] = ( float )params[info.m_nPOMMinSamples]->GetIntValue();
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );

			if ( IsBoolSet( info.m_nPOMSilhouettes, params ) )
			{
				float vPomSilhouettes[4] = { params[info.m_nPOMMinU]->GetFloatValue(), params[info.m_nPOMMaxU]->GetFloatValue(),
					params[info.m_nPOMMinV]->GetFloatValue(), params[info.m_nPOMMaxV]->GetFloatValue() };
				DynamicCmdsOut.SetPixelShaderConstant( 43, vPomSilhouettes, 1 );
			}
			bPom = true;
		}

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
#endif
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, bMorphing );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbprop_gbuffer_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_gbuffer_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_gbuffer_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_gbuffer_ps30 );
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
			if ( bIsAlphaTested || bHasAlpha2Map )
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
			if ( bHasAlpha2Map || bIsAlphaTested )
#endif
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
			DynamicCmdsOut.SetPixelShaderConstant( 6, vGBufferParams.Base(), 1 );
		}

		if ( bTreeSway )
		{
			float fTempConst[4];
			fTempConst[0] = 0.0f;
			fTempConst[1] = pShaderAPI->CurrentTime();
			Vector windDir = pShaderAPI->GetVectorRenderingParameter( VECTOR_RENDERPARM_WIND_DIRECTION );
			fTempConst[2] = windDir.x;
			fTempConst[3] = windDir.y;
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, fTempConst );
		}

		if ( ( info.m_nHDRColorScale != -1 ) && pShader->IsHDREnabled() )
		{
			pShader->SetModulationPixelShaderDynamicState_LinearColorSpace_LinearScale( 1, params[info.m_nHDRColorScale]->GetFloatValue() );
		}
		else
		{
			pShader->SetModulationPixelShaderDynamicState_LinearColorSpace( 1 );
		}

#ifndef _MSC_VER
		{
#endif
			float vEyePos[4];
			pShaderAPI->GetWorldSpaceCameraPosition( vEyePos );
			vEyePos[3] = ( int )bHasBump;
			DynamicCmdsOut.SetPixelShaderConstant( 20, vEyePos );
#ifndef _MSC_VER
		}
#endif

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}

void DrawGBProp_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
					 bool bVertexLitGeneric, bool bHasFlashlight, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
					 int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
	CVertexLitGeneric_DX9_Context *pContextData = reinterpret_cast< CVertexLitGeneric_DX9_Context *> ( *pContextDataPtr );

	bool bNewContext = false;
	if ( !pContextData )
	{
		bNewContext = true;
		++g_nSnapShots;
		pContextData = new CVertexLitGeneric_DX9_Context;
		*pContextDataPtr = pContextData;

		pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
		pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
		pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
	}

	if ( pContextData->m_bForceMinimal || pContextData->m_bTexturedPolys || pContextData->m_bOnePixelTextures )
	{
		DrawGBProp_DX9_Debug( pShader, params, pShaderAPI, pShaderShadow, bVertexLitGeneric, bHasFlashlight, info, vertexCompression, nGBufferMode, pContextDataPtr, bNewContext );
		return;
	}

#ifdef _MSC_VER
	bool bDisableCSMLookup = false;
	if ( ( info.m_nDisableCSMLookup != -1 ) && params[info.m_nDisableCSMLookup]->GetIntValue() )
	{
		bDisableCSMLookup = true;
	}
	bool bHasSelfIllum = !bHasFlashlight && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
	bool bAlphaTest2 = bVertexLitGeneric && bHasSelfIllum && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 );
#else
	bool bDisableCSMLookup = ( info.m_nDisableCSMLookup != -1 ) && ( params[info.m_nDisableCSMLookup]->GetIntValue() != 0 );
	bool bHasSelfIllum = !bHasFlashlight && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
	bool bAlphaTest2 = bHasSelfIllum && bVertexLitGeneric && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 );
#endif
	bool bHasAlpha2Map = bAlphaTest2 && IsTextureSet( info.m_nAlphaTest2Texture, params );
	bool bHasBump = !bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
#ifdef _MSC_VER
	bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;

	bool bPom = r_pom_enabled.GetBool() && !bHasSelfIllum && !bHasAlpha2Map && bHasBump && IsTextureSet( info.m_nHeightMap, params );

	int nMossMode = GetIntParam( info.m_nMossEnable, params );
	bool bHasMoss = !bPom && !bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nMossMode && IsTextureSet( info.m_nMossTexture, params );

	int nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
	bool bHasSpecMap = !bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );

	bool bSeamless = bHasMoss && ( info.m_nSeamlessScale != -1 ) && ( params[info.m_nSeamlessScale]->GetFloatValue() > 0.0f );
	if ( bSeamless )
		nMossMode = 2;

	bool bHasDiffuseWarp = !bHasAlpha2Map && !bHasFlashlight && IsTextureSet( info.m_nDiffuseWarpTexture, params );
#else
	bool hasDiffuseLighting = bVertexLitGeneric && !bHasAlpha2Map;
	bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;

	bool bPom = r_pom_enabled.GetBool() && !bHasSelfIllum && !bHasAlpha2Map && bHasBump && IsTextureSet( info.m_nHeightMap, params );

	int nMossMode = GetIntParam( info.m_nMossEnable, params );
	bool bHasMoss = !bPom && !bHasAlpha2Map && !bHasSelfIllum && bVertexLitGeneric && nMossMode && IsTextureSet( info.m_nMossTexture, params );

	int nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
	bool bHasSpecMap = false;
	if ( hasDiffuseLighting && !bHasSelfIllum && nSpecMode )
		bHasSpecMap = IsTextureSet( info.m_nSpecMapTexture, params );

	bool bSeamless = bHasMoss && ( info.m_nSeamlessScale != -1 ) && ( params[info.m_nSeamlessScale]->GetFloatValue() > 0.0f );

	bool bHasDiffuseWarp = !bHasFlashlight && !bHasAlpha2Map && IsTextureSet( info.m_nDiffuseWarpTexture, params );
#endif
	bool bAmbientOnly = IsBoolSet( info.m_nAmbientOnly, params );

	float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
	bool bHasDetailTexture = IsTextureSet( info.m_nDetail, params );
	int nDetailBlendMode = bHasDetailTexture ? GetIntParam( info.m_nDetailTextureCombineMode, params ) : 0;
	int nDetailTranslucencyTexture = -1;
	if ( bHasDetailTexture )
	{
		if ( ( nDetailBlendMode == 6 ) )
		if ( ( ! (g_pHardwareConfig->SupportsPixelShaders_2_b() ) ) )
		{
			nDetailBlendMode = 5;								// skip fancy threshold blending if ps2.0
		}
		if ( ( fBlendFactor > FLT_EPSILON ) && ( ( nDetailBlendMode == 3 ) || ( nDetailBlendMode == 8 ) || ( nDetailBlendMode == 9 ) ) )
			nDetailTranslucencyTexture = info.m_nDetail;
	}

	bool bBlendTintByBaseAlpha = IsBoolSet( info.m_nBlendTintByBaseAlpha, params );
	float fTintReplaceFactor = GetFloatParam( info.m_nTintReplacesBaseColor, params, 0.0 );

	BlendType_t nBlendType;
	bool bHasBaseTexture = IsTextureSet( info.m_nBaseTexture, params );
	if ( bHasBaseTexture )
	{
		// if base alpha is used for tinting, ignore the base texture for computing translucency
		nBlendType = pShader->EvaluateBlendRequirements( bBlendTintByBaseAlpha ? -1 : info.m_nBaseTexture, true, nDetailTranslucencyTexture );
	}
	else
	{
		nBlendType = pShader->EvaluateBlendRequirements( info.m_nEnvmapMask, false );
	}
	bool bFullyOpaque = ( nBlendType != BT_BLENDADD ) && ( nBlendType != BT_BLEND ) && !bIsAlphaTested && !bHasAlpha2Map && !bHasFlashlight; //dest alpha is free for special use

#ifdef _MSC_VER
	bool bHasEnvmap = !bHasFlashlight && IsTextureSet( info.m_nEnvmap, params );
	bool bHasVertexAlpha = bVertexLitGeneric ? false : IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );

	bool bTreeSway = r_treesway_force_off.GetBool() ? false : ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
#else
	bool bHasEnvmap = false;
	if ( !bHasFlashlight && IsTextureSet( info.m_nEnvmap, params ) )
		bHasEnvmap = true;
	bool bHasVertexAlpha = bVertexLitGeneric ? false : IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );

	bool bTreeSway = !r_treesway_force_off.GetBool() && ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
#endif
	int nTreeSwayMode = r_treesway_force_off.GetBool() ? 0 : GetIntParam( info.m_nTreeSway, params, 0 );
	nTreeSwayMode = clamp( nTreeSwayMode, 0, 2 );
	bool bMorphing = ( !pShaderAPI || pShaderAPI->IsHWMorphingEnabled() ) && !bTreeSway && g_pHardwareConfig->HasFastVertexTextures();

	if ( pShader->IsSnapshotting() || bNewContext || pContextData->m_bMaterialVarsChanged )
	{
		bool bHasEnvmapMask = !bHasBump && !bHasFlashlight && IsTextureSet( info.m_nEnvmapMask, params );
#ifdef _MSC_VER
		bool bHasSelfIllumFresnel = !bHasEnvmapMask && bHasBump && bHasSelfIllum && !IsTextureSet( info.m_nDetail, params ) && ( info.m_nSelfIllumFresnel != -1 ) && ( params[info.m_nSelfIllumFresnel]->GetIntValue() != 0 );
#else
		bool bHasSelfIllumFresnel = bHasSelfIllum && bHasBump && !IsTextureSet( info.m_nDetail, params ) && ( info.m_nSelfIllumFresnel != -1 ) && ( params[info.m_nSelfIllumFresnel]->GetIntValue() != 0 );
#endif
		bool bHasSelfIllumMask = !bHasBump && bHasSelfIllum && IsTextureSet( info.m_nSelfIllumMask, params );
		bool hasSelfIllumInEnvMapMask = !bHasBump &&
			( info.m_nSelfIllumEnvMapMask_Alpha != -1 ) &&
			( params[info.m_nSelfIllumEnvMapMask_Alpha]->GetFloatValue() != 0.0 ) ;

		if ( pShader->IsSnapshotting() )
		{
			if ( bHasMoss )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER12, true );
			}

			if ( bHasAlpha2Map )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER12, true );
			}

			if ( bHasSpecMap )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER5, false );
			}

			pShaderShadow->EnableTexture( SHADER_SAMPLER15, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER15, false );

			bool hasNormalMapAlphaEnvmapMask = bHasBump && IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );
			bool hasBaseAlphaEnvmapMask = !hasNormalMapAlphaEnvmapMask && IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK );

			if ( info.m_nVertexAlphaTest != -1 )
			if ( params[info.m_nVertexAlphaTest]->GetIntValue() > 0 )
			{
				bHasVertexAlpha = true;
			}

			// look at color and alphamod stuff.
			// Unlit generic never uses the flashlight
			if ( bHasSelfIllumFresnel )
			{
				CLEAR_FLAGS( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );
				hasNormalMapAlphaEnvmapMask = false;
			}

			bool bHasEnvmap = !bHasAlpha2Map && !bHasFlashlight && IsTextureSet( info.m_nEnvmap, params );
			bool bHalfLambert = !bHasAlpha2Map && IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT );

			// Alpha test: FIXME: shouldn't this be handled in CBaseVSShader::SetInitialShadowState
			pShaderShadow->EnableAlphaTest( bIsAlphaTested || bHasAlpha2Map );

			if ( info.m_nAlphaTestReference != -1 && params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f )
			{
				pShaderShadow->AlphaFunc( SHADER_ALPHAFUNC_GEQUAL, params[info.m_nAlphaTestReference]->GetFloatValue() );
			}

			pShader->SetBlendingShadowState( nBlendType );

			unsigned int flags = VERTEX_POSITION;
			if ( bHasBump )
			{
				flags |= VERTEX_NORMAL;
			}

			int userDataSize = 0;

			// basetexture
			pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );

			// light buffer
			pShaderShadow->EnableTexture( SHADER_SAMPLER6, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER6, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER7, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER7, false );
			pShaderShadow->EnableTexture( SHADER_SAMPLER8, true );
			pShaderShadow->EnableSRGBRead( SHADER_SAMPLER8, false );

			if ( bHasBaseTexture )
			{
				if ( ( info.m_nGammaColorRead != -1 ) && ( params[info.m_nGammaColorRead]->GetIntValue() == 1 ) )
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, false );
				else
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );
			}

			if ( bHasEnvmap )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
				if( g_pHardwareConfig->GetHDRType() == HDR_TYPE_NONE )
				{
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
				}
			}

			if ( bHasDetailTexture )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, IsSRGBDetailTexture( nDetailBlendMode ) );
			}

			if ( bHasBump || bHasDiffuseWarp )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );
				userDataSize = 4; // tangent S
				if ( IsTextureSet( info.m_nHeightMap, params ) )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER13, true );
				}
			}
			if ( bHasEnvmapMask )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );
			}

			if ( bHasVertexAlpha )
			{
				flags |= VERTEX_COLOR;
			}

			if ( bHasDiffuseWarp && !bHasFlashlight && !bHasSelfIllumFresnel )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER9, true );	// Diffuse warp texture
			}

			if ( (info.m_nDepthBlend != -1) && (params[info.m_nDepthBlend]->GetIntValue()) )
			{
				if( bHasBump )
					Warning( "DEPTHBLEND not supported by bump mapped variations of vertexlitgeneric to avoid shader bloat. Either remove the bump map or convince a graphics programmer that it's worth it.\n"  );

				pShaderShadow->EnableTexture( SHADER_SAMPLER10, true );
			}

			if( bHasSelfIllum )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER11, true );	// self illum mask
			}

			bool bSRGBWrite = true;
			if ( (info.m_nLinearWrite != -1) )
			if ( (params[info.m_nLinearWrite]->GetIntValue() == 1) )
			{
				bSRGBWrite = false;
			}

			pShaderShadow->EnableSRGBWrite( bSRGBWrite );

			// texcoord0 : base texcoord
			int pTexCoordDim[3] = { 2, 2, 3 };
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
#ifdef _MSC_VER
			if ( bIsDecal && bMorphing )
#else
			if ( bMorphing )
			if ( bIsDecal )
#endif
			{
				nTexCoordCount = 3;
			}

			// This shader supports compressed vertices, so OR in that flag:
			flags |= VERTEX_FORMAT_COMPRESSED | VERTEX_FORMAT_PAD_POS_NORM;

			pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, pTexCoordDim, userDataSize );

			// The vertex shader uses the vertex id stream
			SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_VERTEX_SHADER( gbprop_vs30_togl );
#else
			DECLARE_STATIC_VERTEX_SHADER( gbprop_vs30 );
#endif
			SET_STATIC_VERTEX_SHADER_COMBO( TREESWAY, bTreeSway ? nTreeSwayMode : 0 );
			SET_STATIC_VERTEX_SHADER_COMBO( SEAMLESS, bSeamless );
#if defined( DX_TO_GL_ABSTRACTION )
			SET_STATIC_VERTEX_SHADER( gbprop_vs30_togl );
#else
			SET_STATIC_VERTEX_SHADER( gbprop_vs30 );
#endif

#ifdef OSX
			if ( MacMetalShaders() )
			{
				DECLARE_STATIC_PIXEL_SHADER( gbprop_ps30 );
				SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
				SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
				SET_STATIC_PIXEL_SHADER_COMBO( POM, bPom );
				SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, bHasBump );
				SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, bHasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && !bHasSelfIllumFresnel );
				SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, bHasBump && hasNormalMapAlphaEnvmapMask && bHasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( HALFLAMBERT, bHalfLambert );
				SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, bHasDetailTexture );
				ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, bHasBump ? 6 : 9 );
				SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
				SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
				SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, !bHasBump && bHasEnvmapMask );
				SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, hasBaseAlphaEnvmapMask && bHasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM_ENVMAPMASK_ALPHA, ( hasSelfIllumInEnvMapMask && ( bHasEnvmapMask ) ) );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
				SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, bHasAlpha2Map );
				SET_STATIC_PIXEL_SHADER( gbprop_ps30 );
			}
			else
			{
				DECLARE_STATIC_PIXEL_SHADER( gbprop_ps30_togl );
				SET_STATIC_PIXEL_SHADER_COMBO( POM, bPom );
				SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, bHasBump );
				SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, bHasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && !bHasSelfIllumFresnel );
				SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, bHasBump && hasNormalMapAlphaEnvmapMask && bHasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( HALFLAMBERT, bHalfLambert );
				SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, bHasDetailTexture );
				ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, bHasBump ? 6 : 9 );
				SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
				SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
				SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, !bHasBump && bHasEnvmapMask );
				SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, hasBaseAlphaEnvmapMask && bHasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM_ENVMAPMASK_ALPHA, ( hasSelfIllumInEnvMapMask && ( bHasEnvmapMask ) ) );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
				SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, bHasAlpha2Map );
				int psh_forgot_to_set_static_MOSS = 0;
				int psh_forgot_to_set_static_NEW_SPECMAP = 0;
				SET_STATIC_PIXEL_SHADER( gbprop_ps30_togl );
			}
#else
#line 909
#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_PIXEL_SHADER( gbprop_ps30_togl );
#else
			DECLARE_STATIC_PIXEL_SHADER( gbprop_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
#endif
			SET_STATIC_PIXEL_SHADER_COMBO( POM, bPom );
			SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, bHasBump );
			SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && !bHasSelfIllumFresnel );
			SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, bHasBump && hasNormalMapAlphaEnvmapMask && bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( HALFLAMBERT, bHalfLambert );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, bHasDetailTexture );
			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, bHasBump ? 6 : 9 );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
			SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
			SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, !bHasBump && bHasEnvmapMask );
			SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, hasBaseAlphaEnvmapMask && bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM_ENVMAPMASK_ALPHA, ( hasSelfIllumInEnvMapMask && ( bHasEnvmapMask ) ) );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, bHasAlpha2Map );
#if defined( DX_TO_GL_ABSTRACTION )
			int psh_forgot_to_set_static_MOSS = 0;
			int psh_forgot_to_set_static_NEW_SPECMAP = 0;
			SET_STATIC_PIXEL_SHADER( gbprop_ps30_togl );
#else
			SET_STATIC_PIXEL_SHADER( gbprop_ps30 );
#endif
#endif
#line 939

			pShader->DefaultFog();

			// HACK HACK HACK - enable alpha writes all the time so that we have them for
			// underwater stuff and writing depth to dest alpha
			// But only do it if we're not using the alpha already for translucency
			pShaderShadow->EnableAlphaWrites( bFullyOpaque );
		}

		if ( pShaderAPI && ( bNewContext || pContextData->m_bMaterialVarsChanged ) )
		{
#ifdef _MSC_VER
			pContextData->m_SemiStaticCmdsOut.Reset();
			pContextData->m_bMaterialVarsChanged = false;
#else
			pContextData->m_bMaterialVarsChanged = false;
			pContextData->m_SemiStaticCmdsOut.Reset();
#endif
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderFogParams( 21 );

			if ( bHasBaseTexture )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
			}
			else
			{
				if( bHasEnvmap )
				{
					// if we only have an envmap (no basetexture), then we want the albedo to be black.
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_BLACK );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
				}
			}
			if ( bHasDetailTexture )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nDetail, info.m_nDetailFrame );
			}
			if ( bHasSelfIllum )
			{
				if ( bHasSelfIllumMask )												// Separate texture for self illum?
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, info.m_nSelfIllumMask, -1 );	// Bind it
				}
				else																	// else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER11, TEXTURE_BLACK );	// Bind dummy
				}
			}
			if ( (info.m_nDepthBlend != -1) )
			if ( (params[info.m_nDepthBlend]->GetIntValue()) )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER10, TEXTURE_FRAME_BUFFER_FULL_DEPTH );
			}

			if ( bTreeSway )
			{
				float flParams[4];
				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeedHighWindMultiplier, params, 2.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayScrumbleFalloffExp, params, 1.0f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayFalloffExp, params, 1.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayScrumbleSpeed, params, 3.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, flParams );
			}

			if ( info.m_nBaseTextureTransform != -1 )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
			}

			if ( bHasDetailTexture )
			{
				if ( !bTreeSway )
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
			}

			if ( bTreeSway )
			{
				float flParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, flParams );
			}

			if ( !g_pConfig->m_bFastNoBump )
			{
				if ( bHasBump )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBumpmap, info.m_nBumpFrame );
				}
				else if ( bHasDiffuseWarp )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
				}
			}
			else
			{
				if ( bHasBump )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
				}
			}

			if ( IsTextureSet( info.m_nHeightMap, params ) )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER13, info.m_nHeightMap, info.m_nBumpFrame );
			}

			// Setting w to 1 means use separate selfillummask
			float vEnvMapSaturation_SelfIllumMask[4] = {1.0f, 1.0f, 1.0f, 0.0f};
			if ( info.m_nEnvmapSaturation != -1 )
				params[info.m_nEnvmapSaturation]->GetVecValue( vEnvMapSaturation_SelfIllumMask, 3 );

			vEnvMapSaturation_SelfIllumMask[3] = bHasSelfIllumMask ? 1.0f : 0.0f;
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 3, vEnvMapSaturation_SelfIllumMask, 1 );
			if ( bHasEnvmap )
			{
				pContextData->m_SemiStaticCmdsOut.SetEnvMapTintPixelShaderDynamicStateGammaToLinear( 0, info.m_nEnvmapTint, fTintReplaceFactor );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, 0.0f, 0.0f, 0.0f, fTintReplaceFactor );
			}

			if ( bHasEnvmapMask )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER4, info.m_nEnvmapMask, info.m_nEnvmapMaskFrame );
			}

			if ( bHasSelfIllumFresnel && !bHasFlashlight )
			{
				float vConstScaleBiasExp[4] = { 1.0f, 0.0f, 1.0f, 0.0f };
				float flMin = IS_PARAM_DEFINED( info.m_nSelfIllumFresnelMinMaxExp ) ? params[info.m_nSelfIllumFresnelMinMaxExp]->GetVecValue()[0] : 0.0f;
				float flMax = IS_PARAM_DEFINED( info.m_nSelfIllumFresnelMinMaxExp ) ? params[info.m_nSelfIllumFresnelMinMaxExp]->GetVecValue()[1] : 1.0f;
				float flExp = IS_PARAM_DEFINED( info.m_nSelfIllumFresnelMinMaxExp ) ? params[info.m_nSelfIllumFresnelMinMaxExp]->GetVecValue()[2] : 1.0f;

				vConstScaleBiasExp[1] = ( flMax != 0.0f ) ? ( flMin / flMax ) : 0.0f; // Bias
				vConstScaleBiasExp[0] = 1.0f - vConstScaleBiasExp[1]; // Scale
				vConstScaleBiasExp[2] = flExp; // Exp
				vConstScaleBiasExp[3] = flMax; // Brightness

				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 11, vConstScaleBiasExp );
			}

			if( bHasDiffuseWarp )
			if( !bHasFlashlight )
			if( !bHasSelfIllumFresnel )
			{
				if ( r_lightwarpidentity.GetBool() )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER9, TEXTURE_IDENTITY_LIGHTWARP );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nDiffuseWarpTexture, -1 );
				}
			}

			if ( !bHasFlashlight )
			{
				if ( info.m_nEnvmapContrast != -1 )
					pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 2, info.m_nEnvmapContrast );
			}

			if ( bVertexLitGeneric && ( mat_fullbright.GetInt() == 2 ) && !IS_FLAG_SET( MATERIAL_VAR_NO_DEBUG_OVERRIDE ) )
			{
				if ( bHasBaseTexture )
				{
					if ( bHasSelfIllum && !hasSelfIllumInEnvMapMask )
					{
						pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_GREY_ALPHA_ZERO );
					}
					else
					{
						pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_GREY );
					}
				}
				if ( bHasDetailTexture )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_GREY );
				}
			}

			pContextData->m_SemiStaticCmdsOut.SetPixelShaderStateAmbientLightCube( 5 );
			pContextData->m_SemiStaticCmdsOut.CommitPixelShaderLighting( 13 );

			if ( bTreeSway )
			{
				float flParams[4];
				flParams[0] = GetFloatParam( info.m_nTreeSwayHeight, params, 1000.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayStartHeight, params, 0.1f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayRadius, params, 300.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayStartRadius, params, 0.2f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, flParams );

				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeed, params, 1.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayStrength, params, 10.0f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayScrumbleFrequency, params, 12.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayScrumbleStrength, params, 10.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, flParams );
			}

			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant_W( 4, bHasDetailTexture ? info.m_nDetailTextureBlendFactor : info.m_nSelfIllumTint, fBlendFactor );

			pContextData->m_SemiStaticCmdsOut.SetAmbientCubeDynamicStateVertexShader();

			if ( bHasSpecMap )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nSpecMapTexture, -1 );
			}

			if ( bHasMoss )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nMossTexture, -1 );

#ifdef _MSC_VER
				float vMossParams[4];
				const float *vMossRefDirection = params[info.m_nMossRefDirection]->GetVecValue();
				vMossParams[0] = vMossRefDirection[0];
				vMossParams[1] = vMossRefDirection[1];
				vMossParams[2] = vMossRefDirection[2];
				float flSeamlessScale = GetFloatParam( info.m_nSeamlessScale, params, 0.0f );
				vMossParams[3] = ( flSeamlessScale > 0.0f ) ? ( GetFloatParam( info.m_nMossScale, params, 1.0f ) * flSeamlessScale ) : GetFloatParam( info.m_nMossScale, params, 1.0f );
#else
				float vMossParams[4];
				params[info.m_nMossRefDirection]->GetVecValue( vMossParams, 3 );
				vMossParams[3] = GetFloatParam( info.m_nMossScale, params, 1.0f );
				if ( ( info.m_nSeamlessScale != -1 ) && ( params[info.m_nSeamlessScale]->GetFloatValue() > 0.0f ) )
				{
					vMossParams[3] *= params[info.m_nSeamlessScale]->GetFloatValue();
				}
#endif
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 68, vMossParams, 1 );

#ifdef _MSC_VER
				float vMossAngles[4];
				vMossAngles[0] = cosf( DEG2RAD( GetFloatParam( info.m_nMossAngleTheta, params, 0.0f ) * 0.5f ) );
				vMossAngles[1] = cosf( DEG2RAD( GetFloatParam( info.m_nMossAnglePhi, params, 0.0f ) * 0.5f ) );
				if ( info.m_nMossAngleFalloff != -1 )
					vMossAngles[2] = params[info.m_nMossAngleFalloff]->GetFloatValue();
				else
					vMossAngles[2] = 0.0f;
				if ( info.m_nMossBlendFactor != -1 )
					vMossAngles[3] = params[info.m_nMossBlendFactor]->GetFloatValue();
				else
					vMossAngles[3] = 0.0f;
#else
				float flCosTheta = ( info.m_nMossAngleTheta != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAngleTheta]->GetFloatValue() * 0.5f ) ) : 1.0f;
				float flCosPhi = ( info.m_nMossAnglePhi != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAnglePhi]->GetFloatValue() * 0.5f ) ) : 1.0f;
				float vMossAngles[4] = { flCosTheta, flCosPhi,
					GetFloatParam( info.m_nMossAngleFalloff, params, 0.0f ), GetFloatParam( info.m_nMossBlendFactor, params, 0.0f ) };
#endif
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 69, vMossAngles, 1 );
			}

			if ( bHasAlpha2Map )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nAlphaTest2Texture, -1 );
			}

			{
				float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				if ( info.m_nSpecularColor != -1 )
				{
					params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
				}
#ifdef _MSC_VER
				if ( info.m_nSpecularGloss != -1 )
				{
					vSpecularColor[3] = params[info.m_nSpecularGloss]->GetFloatValue();
				}
#else
				vSpecularColor[3] = GetFloatParam( info.m_nSpecularGloss, params, 0.0f );
#endif
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 67, vSpecularColor, 1 );
			}

			pContextData->m_SemiStaticCmdsOut.End();
		}
	}
	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		if ( bHasEnvmap )
		{
			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER1, info.m_nEnvmap, info.m_nEnvmapFrame );
		}

		LightState_t lightState = { 0, false, false, false, false };
#ifdef _MSC_VER
		if ( bVertexLitGeneric && !bHasFlashlight )
#else
		if ( !bHasFlashlight )
		if ( bVertexLitGeneric )
#endif
		{
			pShaderAPI->GetDX9LightState( &lightState );
		}

		MaterialFogMode_t fogType = pShaderAPI->GetSceneFogMode();
		int numBones = pShaderAPI->GetCurrentNumBones();

#ifdef _MSC_VER
		bool bWriteDepthToAlpha;
		bool bWriteWaterFogToAlpha;
		if ( bFullyOpaque )
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = ( fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		}
		else
		{
			bWriteDepthToAlpha = false;
			bWriteWaterFogToAlpha = false;
		}

		bool bIsRenderingViewModels = false;
		int nLightBufferQuality;
		bool bCSMEnabled;
		if ( nGBufferMode == 2 )
		{
			nLightBufferQuality = 0;
			bCSMEnabled = false;
		}
		else
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
			bCSMEnabled = g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping() && !bDisableCSMLookup;
		}

		if ( bMorphing )
		{
			pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, ( unsigned int )bIsDecal );
		}

		if ( bAmbientOnly )	// Override optimal light state
		{
			lightState.m_bAmbientLight = true;
			bCSMEnabled = false;
			lightState.m_bStaticLightVertex = false;
			lightState.m_bStaticLight = false;
			lightState.m_nNumLights = 0;
		}

		static ConVarRef r_bakedvertexlit_streams( "r_bakedvertexlit_streams", false );
		static ConVarRef r_bakedvertexlit_version( "r_bakedvertexlit_version", false );

		int nVertexShaderStaticLightingVariant = lightState.m_bStaticLightVertex ? ( ( r_bakedvertexlit_streams.GetInt() == 4 ) ? 2 : 1 ) : 0;

#else
		bool bWriteDepthToAlpha = false;
		bool bWriteWaterFogToAlpha = false;
		if ( bFullyOpaque )
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = ( fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		}

		int nLightBufferQuality = 0;
		bool bCSMEnabled = false;
		if ( nGBufferMode != 2 )
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
			if ( g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping() )
				bCSMEnabled = !bDisableCSMLookup;
		}

		if ( bMorphing )
		{
			pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, ( unsigned int )bIsDecal );
		}

		if ( bAmbientOnly )	// Override optimal light state
		{
			lightState.m_bAmbientLight = true;
			bCSMEnabled = false;
			lightState.m_bStaticLightVertex = false;
			lightState.m_bStaticLight = false;
			lightState.m_nNumLights = 0;
		}

		static ConVarRef r_bakedvertexlit_streams( "r_bakedvertexlit_streams", false );
		static ConVarRef r_bakedvertexlit_version( "r_bakedvertexlit_version", false );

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
#ifdef _MSC_VER
				float flLightScale = ( r_bakedvertexlit_version.GetInt() == 1 ) ? 0.33333334f : 0.5f;
				vLightColor.AsVector3D() *= flLightScale;
				float flMax = Max( vLightColor.x, Max( vLightColor.y, vLightColor.z ) );
#else
				float flLightScale = 0.5f;
				if ( r_bakedvertexlit_version.GetInt() == 1 )
					flLightScale = 0.33333334f;
				vLightColor.AsVector3D() *= flLightScale;
				float flMax = Max( Max( vLightColor.x, vLightColor.y ), vLightColor.z );
#endif
				if ( flMax > 4.0f && nVertexShaderStaticLightingVariant != 2 )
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

		{
			Vector4D vDirLights( 0.0f, 0.0f, 0.0f, 0.0f );
			int nDirLights = 0;
			for ( int i = 0; i < pShaderAPI->GetMaxLights(); i++ )
			{
				switch ( pShaderAPI->GetLight( i ).m_Type )
				{
				case MATERIAL_LIGHT_DIRECTIONAL:
					nDirLights++;
					break;
				default:
					break;
				}
			}
			for ( int i = 0; i < nDirLights; i++ )
			{
				vDirLights[i] = 1.0f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 65, vDirLights.Base(), 1 );
		}

		if ( bPom )
		{
			float vPomScale[4] = { params[info.m_nPOMScale]->GetFloatValue(), 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );

			if ( IsBoolSet( info.m_nPOMSilhouettes, params ) )
			{
				float vPomSilhouettes[4] = { params[info.m_nPOMMinU]->GetFloatValue(), params[info.m_nPOMMaxU]->GetFloatValue(),
					params[info.m_nPOMMinV]->GetFloatValue(), params[info.m_nPOMMaxV]->GetFloatValue() };
				DynamicCmdsOut.SetPixelShaderConstant( 43, vPomSilhouettes, 1 );
			}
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
		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_vs30_togl );
#else
		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_vs30 );
#endif
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHTING, nVertexShaderStaticLightingVariant );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, bMorphing );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbprop_vs30_togl );
#else
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbprop_vs30 );
#endif

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( STATIC_LIGHTING, lightState.m_bStaticLightVertex );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_ps30 );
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
			DynamicCmdsOut.SetPixelShaderConstant( 22, vScreenParams.Base(), 1 );

			float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
#ifdef _MSC_VER
			if ( info.m_nSpecularGloss != -1 )
			{
				vSpecularColor[3] = params[info.m_nSpecularGloss]->GetFloatValue();
			}
#else
			vSpecularColor[3] = GetFloatParam( info.m_nSpecularGloss, params, 0.0f );
#endif
			DynamicCmdsOut.SetPixelShaderConstant( 67, vSpecularColor, 1 );

			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER6, pShaderAPI->GetGBufferTexLightDiffNeg(), 0 );
			if ( nLightBufferQuality )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER7, pShaderAPI->GetGBufferTexLightSpec(), 0 );
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER8, pShaderAPI->GetGBufferTexLightRim(), 0 );
			}
			break;
		}
		case 1:
		{
			Vector4D vGBufferParams( 0.694f, 0.0f, 0.0f, bIsRenderingViewModels ? 64 : 0 );
			if ( ( bIsAlphaTested || bHasAlpha2Map ) && ( info.m_nAlphaTestReference != -1 ) && ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
			{
				vGBufferParams.x = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
			}
			DynamicCmdsOut.SetPixelShaderConstant( 6, vGBufferParams.Base(), 1 );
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
			DynamicCmdsOut.SetPixelShaderConstant( 22, vScreenParams.Base(), 1 );
			DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER6, TEXTURE_BLACK );
			break;
		}
		}

		if ( bTreeSway )
		{
			float fTempConst[4];
			fTempConst[0] = 0.0f;
			fTempConst[1] = pShaderAPI->CurrentTime();
			Vector windDir = pShaderAPI->GetVectorRenderingParameter( VECTOR_RENDERPARM_WIND_DIRECTION );
			fTempConst[2] = windDir.x;
			fTempConst[3] = windDir.y;
			DynamicCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, fTempConst );
		}

		if ( ( info.m_nHDRColorScale != -1 ) && pShader->IsHDREnabled() )
		{
			pShader->SetModulationPixelShaderDynamicState_LinearColorSpace_LinearScale( 1, params[info.m_nHDRColorScale]->GetFloatValue() );
		}
		else
		{
			pShader->SetModulationPixelShaderDynamicState_LinearColorSpace( 1 );
		}

#ifdef _MSC_VER
		float vEyePos_SpecExponent[4];
		pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_SpecExponent );
		DynamicCmdsOut.SetPixelShaderConstant( 20, vEyePos_SpecExponent );

		int nPixelFogType = pShaderAPI->GetPixelFogCombo() == 1 ? 1 : 0;
		int nWriteDepthToAlpha = bWriteDepthToAlpha ? 1 : 0;
		int nWriteWaterFogToDestAlpha = ( pShaderAPI->GetPixelFogCombo() == 1 && bWriteWaterFogToAlpha ) ? 1 : 0;
		int nVertexAlpha = bHasVertexAlpha ? 1 : 0;
		float vFogParams[4];
		vFogParams[0] = ( float )nPixelFogType;
		vFogParams[1] = ( float )nWriteDepthToAlpha;
		vFogParams[2] = ( float )nWriteWaterFogToDestAlpha;
		vFogParams[3] = ( float )nVertexAlpha;
		DynamicCmdsOut.SetPixelShaderConstant( 12, vFogParams, 1 );
#else
		{
			float vEyePos_SpecExponent[4];
			pShaderAPI->GetWorldSpaceCameraPosition( vEyePos_SpecExponent );
			DynamicCmdsOut.SetPixelShaderConstant( 20, vEyePos_SpecExponent );
		}

		{
			float fPixelFogType = pShaderAPI->GetPixelFogCombo() == 1 ? 1 : 0;
			float fWriteDepthToAlpha = bWriteDepthToAlpha ? 1 : 0;
			float fWriteWaterFogToDestAlpha = ( pShaderAPI->GetPixelFogCombo() == 1 && bWriteWaterFogToAlpha ) ? 1 : 0;
			float fVertexAlpha = bHasVertexAlpha ? 1 : 0;
#ifdef OSX
			// Retail DrawGBProp_DX9 (stdshader_dx9.so) stores c12 as { pixel fog type, depth to dest alpha, water fog to dest
			// alpha, vertex alpha }, the order the MSVC branch has. Rotated, height (water) fog set "depth to dest alpha" and
			// alpha-tested props under water were tested on depth: solid cards (cattails at bm_c2a5a, lane bms-r13-blackgrass).
			float vFogParams[4] = { fPixelFogType, fWriteDepthToAlpha, fWriteWaterFogToDestAlpha, fVertexAlpha };
#else
#line 1610
			float vFogParams[4] = { fVertexAlpha, fPixelFogType, fWriteDepthToAlpha, fWriteWaterFogToDestAlpha };
#endif
#line 1611
			DynamicCmdsOut.SetPixelShaderConstant( 12, vFogParams, 1 );
		}
#endif

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}
