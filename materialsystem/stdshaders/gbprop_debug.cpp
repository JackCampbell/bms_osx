//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for VertexLitGeneric, debug variant (GBProp_debug shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "vertexlitgeneric_dx9_helper.h"
#include "gbprop_helper.h"
#include "bms_shader_convars.h"

#include "GBProp_debug_vs30.inc"
#include "GBProp_debug_vs30_togl.inc"
#include "GBProp_debug_ps30.inc"
#include "GBProp_debug_ps30_togl.inc"
#include "GBProp_Gbuffer_vs30.inc"
#include "GBProp_Gbuffer_ps30.inc"
#include "GBProp_Gbuffer_ps30_togl.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBProp_GBuffer_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
								   bool bVertexLitGeneric, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
								   CBasePerMaterialContextData **pContextDataPtr, bool bNewContext )
{
	CVertexLitGeneric_DX9_Context *pContextData = reinterpret_cast< CVertexLitGeneric_DX9_Context *> ( *pContextDataPtr );

	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;

	if ( pShaderShadow || bNewContext || pContextData->m_bMaterialVarsChanged )
	{
		if ( !pContextData )
		{
			++g_nSnapShots;
			pContextData = new CVertexLitGeneric_DX9_Context;
			*pContextDataPtr = pContextData;

			pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
			pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
			pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		}
		pContextData->m_SemiStaticCmdsOut.Reset();

#ifdef _MSC_VER
		bool bHasSelfIllum = !pContextData->m_bTexturedPolys && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
		bool bHasAlpha2Map = bVertexLitGeneric && bHasSelfIllum && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 );
		pContextData->m_bHasAlpha2Map = !pContextData->m_bTexturedPolys && bHasAlpha2Map && IsTextureSet( info.m_nAlphaTest2Texture, params );
		pContextData->m_bHasBump = !pContextData->m_bForceMinimal && !pContextData->m_bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
		pContextData->m_bTreesSway = ( pContextData->m_bForceMinimal || !r_treesway_force_off.GetBool() ) ? ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 ) : false;
		pContextData->m_bMorphing = ( !pShaderAPI || pShaderAPI->IsHWMorphingEnabled() ) && !pContextData->m_bTreesSway && g_pHardwareConfig->HasFastVertexTextures();

		bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
		int nSpecMode = ( !pContextData->m_bForceMinimal && ( info.m_nSpecMapMode != -1 ) ) ? params[info.m_nSpecMapMode]->GetIntValue() : 0;
		bool bHasSpecMap = !pContextData->m_bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );
#else
		bool bHasSelfIllum = !pContextData->m_bTexturedPolys && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
		bool bHasAlpha2Map = false;
		if ( bHasSelfIllum && bVertexLitGeneric && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 ) &&
			 IsTextureSet( info.m_nAlphaTest2Texture, params ) )
		{
			bHasAlpha2Map = true;
		}
		pContextData->m_bHasAlpha2Map = bHasAlpha2Map;
		pContextData->m_bHasBump = !pContextData->m_bForceMinimal && !bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
		pContextData->m_bTreesSway = ( pContextData->m_bForceMinimal || !r_treesway_force_off.GetBool() ) && ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
		pContextData->m_bMorphing = ( !pShaderAPI || pShaderAPI->IsHWMorphingEnabled() ) && !pContextData->m_bTreesSway && g_pHardwareConfig->HasFastVertexTextures();

		bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
		int nSpecMode = 0;
		if ( !pContextData->m_bForceMinimal )
		{
			nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
		}
		bool bHasSpecMap = !pContextData->m_bHasAlpha2Map && !bHasSelfIllum && bVertexLitGeneric && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );
#endif

		float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
		bool bHasDetailTexture = !pContextData->m_bForceMinimal && IsTextureSet( info.m_nDetail, params );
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

		bool bBlendTintByBaseAlpha = !pContextData->m_bForceMinimal && IsBoolSet( info.m_nBlendTintByBaseAlpha, params );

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

		int nTreeSwayMode = pContextData->m_bTreesSway ? 0 : GetIntParam( info.m_nTreeSway, params, 0 );
		nTreeSwayMode = clamp( nTreeSwayMode, 0, 2 );

		if ( pShaderShadow )
		{
			if ( pContextData->m_bHasAlpha2Map )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER12, true );
			}

			if ( bHasSpecMap )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER5, false );
			}

			if ( info.m_nVertexAlphaTest != -1 )
			if ( params[info.m_nVertexAlphaTest]->GetIntValue() > 0 )
			{
				bHasVertexAlpha = true;
			}

			pShader->SetBlendingShadowState( nBlendType );

			unsigned int flags = VERTEX_POSITION;
			int userDataSize = 0;
			if ( pContextData->m_bHasBump )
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

			if ( pContextData->m_bHasBump )
			{
				userDataSize = 4;
			}

			if ( bHasVertexAlpha )
			{
				flags |= VERTEX_COLOR;
			}

			pShaderShadow->EnableSRGBWrite( false );

			// texcoord0 : base texcoord
			int nTexCoordCount = 1;
			int pTexCoordDim[3] = { 2, 2, 3 };

			if ( IsBoolSet( info.m_nSeparateDetailUVs, params ) )
			{
				++nTexCoordCount;
			}
			else
			{
				pTexCoordDim[1] = 0;
			}

			// Special morphed decal information
			if ( bIsDecal )
			if ( pContextData->m_bMorphing )
			{
				nTexCoordCount = 3;
			}

			// This shader supports compressed vertices, so OR in that flag:
			flags |= VERTEX_FORMAT_COMPRESSED | VERTEX_FORMAT_PAD_POS_NORM;

			pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, pTexCoordDim, userDataSize );

			// The vertex shader uses the vertex id stream
			SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

			DECLARE_STATIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
			SET_STATIC_VERTEX_SHADER_COMBO( TREESWAY, pContextData->m_bTreesSway ? nTreeSwayMode : 0 );
			SET_STATIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
#else
			DECLARE_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30 );
#endif
			SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested || pContextData->m_bHasAlpha2Map );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, pContextData->m_bHasAlpha2Map );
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

			if ( !bHasBaseTexture || pContextData->m_bOnePixelTextures )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
			}

			if ( !bHasDetailTexture || pContextData->m_bOnePixelTextures )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_BLACK );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nDetail, info.m_nDetailFrame );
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

			if ( pContextData->m_bTreesSway )
			{
				float flParams[4];
				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeedHighWindMultiplier, params, 2.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwayScrumbleFalloffExp, params, 1.0f );
				flParams[2] = GetFloatParam( info.m_nTreeSwayFalloffExp, params, 1.0f );
				flParams[3] = GetFloatParam( info.m_nTreeSwayScrumbleSpeed, params, 3.0f );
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

			if ( !g_pConfig->m_bFastNoBump && pContextData->m_bHasBump && !pContextData->m_bOnePixelTextures )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBumpmap, info.m_nBumpFrame );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
			}

			if ( bHasSpecMap )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER5, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nSpecMapTexture, -1 );
			}

			if ( pContextData->m_bHasAlpha2Map )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nAlphaTest2Texture, -1 );
			}

			bool hasBaseAlphaEnvmapMask = IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK );

			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, pContextData->m_bHasBump ? 6 : 9 );

#ifdef _MSC_VER
			bool bSpecularInBaseAlpha = !bBlendTintByBaseAlpha && ( pContextData->m_bHasBump || !hasBaseAlphaEnvmapMask ) && !bHasSelfIllum;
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
#else
			float flSpecularInBaseAlpha = ( !bBlendTintByBaseAlpha && ( pContextData->m_bHasBump || !hasBaseAlphaEnvmapMask ) && !bHasSelfIllum ) ? 1.0f : 0.0f;
			if ( !bHasDetailTexture )
			{
				fBlendFactor = 0.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, ( int )bHasDetailTexture, nDetailBlendMode, flSpecularInBaseAlpha, fBlendFactor );

			float vSpecularColor[3];
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
			else
			{
				vSpecularColor[0] = vSpecularColor[1] = vSpecularColor[2] = 0.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 67, vSpecularColor[0], vSpecularColor[1], vSpecularColor[2],
				GetFloatParam( info.m_nSpecularGloss, params, 0.0f ) );
#endif

			float flWarpIndex = 0.0f;
			if ( info.m_nWarpIndexDiff != -1 )
			{
				flWarpIndex = params[info.m_nWarpIndexDiff]->GetIntValue() + 2;
			}
			if ( !pContextData->m_bHasAlpha2Map )
			if ( IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) )
			{
				flWarpIndex += 64.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 68, flWarpIndex, 0.0f, 0.0f, 0.0f );

			pContextData->m_SemiStaticCmdsOut.End();
		}
	}
	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
		int numBones = pShaderAPI->GetCurrentNumBones();
		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		if ( pContextData->m_bMorphing )
		{
			pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, ( int )bIsDecal );
		}

#ifdef _MSC_VER
		int nSkinning = ( numBones > 0 ) ? 1 : 0;
		{
			float vParams[4] = { ( float )nSkinning, 0.0f, 0.0f, 0.0f };
			vParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
			vParams[2] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
#else
		{
			float vParams[4] = { 0.0f };
			vParams[0] = ( numBones > 0 ) ? 1.0f : 0.0f;
			vParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
			vParams[2] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
			pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );
		}

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
#endif
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pContextData->m_bMorphing );
		SET_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_gbuffer_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, 0 );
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
			Vector4D vGBufferParams;
			vGBufferParams.x = 0.694f;
			vGBufferParams.y = 0.0f;
			vGBufferParams.z = 0.0f;
			vGBufferParams.w = 0.0f;
			if ( bIsAlphaTested || pContextData->m_bHasAlpha2Map )
			{
				if ( ( info.m_nAlphaTestReference != -1 ) )
				if ( ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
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

		if ( pContextData->m_bTreesSway )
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

		float vEyePos[4];
		pShaderAPI->GetWorldSpaceCameraPosition( vEyePos );
		vEyePos[3] = ( int )pContextData->m_bHasBump;
		DynamicCmdsOut.SetPixelShaderConstant( 20, vEyePos );

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}

void DrawGBProp_DX9_Debug( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
						   bool bVertexLitGeneric, bool bHasFlashlight, VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression,
						   int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr, bool bNewContext )
{
	CVertexLitGeneric_DX9_Context *pContextData = reinterpret_cast< CVertexLitGeneric_DX9_Context *> ( *pContextDataPtr );

	if ( pShaderShadow || bNewContext || pContextData->m_bMaterialVarsChanged )
	{
		if ( !pContextData )
		{
			++g_nSnapShots;
			pContextData = new CVertexLitGeneric_DX9_Context;
			*pContextDataPtr = pContextData;

			pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
			pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
			pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		}

		bool bHasSelfIllum = !pContextData->m_bTexturedPolys && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
#ifdef _MSC_VER
		bool bHasAlpha2Map = bVertexLitGeneric && bHasSelfIllum && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 );
		pContextData->m_bHasAlpha2Map = !pContextData->m_bTexturedPolys && bHasAlpha2Map && IsTextureSet( info.m_nAlphaTest2Texture, params );
#else
		pContextData->m_bHasAlpha2Map = bHasSelfIllum && bVertexLitGeneric && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 ) &&
										IsTextureSet( info.m_nAlphaTest2Texture, params );
#endif
		pContextData->m_bHasBump = !pContextData->m_bForceMinimal && !pContextData->m_bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
		bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;

		pContextData->m_bPom = !bHasSelfIllum && !pContextData->m_bHasAlpha2Map && pContextData->m_bHasBump && IsTextureSet( info.m_nHeightMap, params );

		int nMossMode = ( !pContextData->m_bForceMinimal && ( info.m_nMossEnable != -1 ) ) ? params[info.m_nMossEnable]->GetIntValue() : 0;
		bool bHasMoss = !pContextData->m_bPom && !pContextData->m_bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nMossMode && IsTextureSet( info.m_nMossTexture, params );

		int nSpecMode = ( !pContextData->m_bForceMinimal && ( info.m_nSpecMapMode != -1 ) ) ? params[info.m_nSpecMapMode]->GetIntValue() : 0;
		bool bHasSpecMap = !pContextData->m_bHasAlpha2Map && bVertexLitGeneric && !bHasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );

		bool bSeamless = !pContextData->m_bForceMinimal && bHasMoss && ( info.m_nSeamlessScale != -1 ) && ( params[info.m_nSeamlessScale]->GetFloatValue() > 0.0f );
		if ( bSeamless )
			nMossMode = 2;

		bool bHasDiffuseWarp = !pContextData->m_bForceMinimal && !pContextData->m_bHasAlpha2Map && IsTextureSet( info.m_nDiffuseWarpTexture, params );

		float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
		bool bHasDetailTexture = !pContextData->m_bForceMinimal && IsTextureSet( info.m_nDetail, params );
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

		bool bBlendTintByBaseAlpha = !pContextData->m_bForceMinimal && IsBoolSet( info.m_nBlendTintByBaseAlpha, params );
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
		pContextData->m_bFullyOpaque = ( nBlendType != BT_BLENDADD ) && ( nBlendType != BT_BLEND ) && !bIsAlphaTested && !pContextData->m_bHasAlpha2Map; //dest alpha is free for special use

#ifdef _MSC_VER
		pContextData->m_bHasEnvmap = !pContextData->m_bForceMinimal && !pContextData->m_bHasAlpha2Map && IsTextureSet( info.m_nEnvmap, params );
		bool bHasVertexAlpha = bVertexLitGeneric ? false : IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );

		pContextData->m_bTreesSway = ( pContextData->m_bForceMinimal || !r_treesway_force_off.GetBool() ) ? ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 ) : false;
		int nTreeSwayMode = pContextData->m_bTreesSway ? 0 : GetIntParam( info.m_nTreeSway, params, 0 );
		nTreeSwayMode = clamp( nTreeSwayMode, 0, 2 );
#else
		pContextData->m_bHasEnvmap = !pContextData->m_bHasAlpha2Map && !pContextData->m_bForceMinimal && IsTextureSet( info.m_nEnvmap, params );
		bool bHasVertexAlpha = bVertexLitGeneric ? false : IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );

		pContextData->m_bTreesSway = ( pContextData->m_bForceMinimal || !r_treesway_force_off.GetBool() ) && ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
		int nTreeSwayMode = 0;
		if ( !pContextData->m_bTreesSway )
		{
			nTreeSwayMode = GetIntParam( info.m_nTreeSway, params, 0 );
			nTreeSwayMode = clamp( nTreeSwayMode, 0, 2 );
		}
#endif
		pContextData->m_bMorphing = ( !pShaderAPI || pShaderAPI->IsHWMorphingEnabled() ) && !pContextData->m_bTreesSway && g_pHardwareConfig->HasFastVertexTextures();
		bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;

		bool bHasEnvmapMask = !pContextData->m_bForceMinimal && !pContextData->m_bHasBump && IsTextureSet( info.m_nEnvmapMask, params );
		bool bHasSelfIllumFresnel = !pContextData->m_bForceMinimal && pContextData->m_bHasBump && bHasSelfIllum && !IsTextureSet( info.m_nDetail, params ) &&
									( info.m_nSelfIllumFresnel != -1 ) && ( params[info.m_nSelfIllumFresnel]->GetIntValue() != 0 );
		bool bHasSelfIllumMask = !pContextData->m_bHasBump && bHasSelfIllum && IsTextureSet( info.m_nSelfIllumMask, params );
		bool hasSelfIllumInEnvMapMask = !pContextData->m_bForceMinimal && !pContextData->m_bHasBump &&
			( info.m_nSelfIllumEnvMapMask_Alpha != -1 ) &&
			( params[info.m_nSelfIllumEnvMapMask_Alpha]->GetFloatValue() != 0.0 ) ;

		if ( pShaderShadow )
		{
			if ( bHasMoss )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER12, true );
			}

			if ( pContextData->m_bHasAlpha2Map )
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

			bool hasBaseAlphaEnvmapMask = !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK );
			bool hasNormalMapAlphaEnvmapMask = !pContextData->m_bForceMinimal && pContextData->m_bHasBump && IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );

			if ( info.m_nVertexAlphaTest != -1 && params[info.m_nVertexAlphaTest]->GetIntValue() > 0 )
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

			bool bHalfLambert = !pContextData->m_bForceMinimal && !pContextData->m_bHasAlpha2Map && IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT );

			// Alpha test: FIXME: shouldn't this be handled in CBaseVSShader::SetInitialShadowState
			pShaderShadow->EnableAlphaTest( bIsAlphaTested || pContextData->m_bHasAlpha2Map );

			if ( info.m_nAlphaTestReference != -1 && params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f )
			{
				pShaderShadow->AlphaFunc( SHADER_ALPHAFUNC_GEQUAL, params[info.m_nAlphaTestReference]->GetFloatValue() );
			}

			pShader->SetBlendingShadowState( nBlendType );

			unsigned int flags = VERTEX_POSITION;
			if ( pContextData->m_bHasBump )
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

			if ( pContextData->m_bHasEnvmap )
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

			if ( pContextData->m_bHasBump || bHasDiffuseWarp )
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

			if ( bHasDiffuseWarp )
			if ( !bHasSelfIllumFresnel )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER9, true );	// Diffuse warp texture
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
			int nTexCoordCount = 1;
			int pTexCoordDim[3] = { 2, 2, 3 };

			if ( IsBoolSet( info.m_nSeparateDetailUVs, params ) )
			{
				++nTexCoordCount;
			}
			else
			{
				pTexCoordDim[1] = 0;
			}

			// Special morphed decal information
			if ( bIsDecal && pContextData->m_bMorphing )
			{
				nTexCoordCount = 3;
			}

			// This shader supports compressed vertices, so OR in that flag:
			flags |= VERTEX_FORMAT_COMPRESSED | VERTEX_FORMAT_PAD_POS_NORM;

			pShaderShadow->VertexShaderVertexFormat( flags, nTexCoordCount, pTexCoordDim, userDataSize );

			// The vertex shader uses the vertex id stream
			SET_FLAGS2( MATERIAL_VAR2_USES_VERTEXID );

#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_VERTEX_SHADER( gbprop_debug_vs30_togl );
#else
			DECLARE_STATIC_VERTEX_SHADER( gbprop_debug_vs30 );
#endif
			SET_STATIC_VERTEX_SHADER_COMBO( TREESWAY, pContextData->m_bTreesSway ? nTreeSwayMode : 0 );
			SET_STATIC_VERTEX_SHADER_COMBO( SEAMLESS, bSeamless );
#if defined( DX_TO_GL_ABSTRACTION )
			SET_STATIC_VERTEX_SHADER( gbprop_debug_vs30_togl );
#else
			SET_STATIC_VERTEX_SHADER( gbprop_debug_vs30 );
#endif

#if defined( DX_TO_GL_ABSTRACTION )
			DECLARE_STATIC_PIXEL_SHADER( gbprop_debug_ps30_togl );
#else
			DECLARE_STATIC_PIXEL_SHADER( gbprop_debug_ps30 );
			SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
#endif
			SET_STATIC_PIXEL_SHADER_COMBO( POM, pContextData->m_bPom );
			SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, pContextData->m_bHasBump );
			SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, pContextData->m_bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( LIGHTWARPTEXTURE, bHasDiffuseWarp && !bHasSelfIllumFresnel );
			SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, pContextData->m_bHasBump && hasNormalMapAlphaEnvmapMask && pContextData->m_bHasEnvmap );
			SET_STATIC_PIXEL_SHADER_COMBO( HALFLAMBERT, bHalfLambert );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAILTEXTURE, bHasDetailTexture );
			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, pContextData->m_bHasBump ? 6 : 9 );
			SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
			SET_STATIC_PIXEL_SHADER_COMBO( BLENDTINTBYBASEALPHA, bBlendTintByBaseAlpha );
			SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, !pContextData->m_bHasBump && bHasEnvmapMask );
			SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, !pContextData->m_bHasBump && hasBaseAlphaEnvmapMask );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, bHasSelfIllum );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM_ENVMAPMASK_ALPHA, ( hasSelfIllumInEnvMapMask && ( bHasEnvmapMask ) ) );
			SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUMFRESNEL, bHasSelfIllumFresnel );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, pContextData->m_bHasAlpha2Map );
			SET_STATIC_PIXEL_SHADER_COMBO( SHADER_SPECIAL_MODE, pContextData->m_bTexturedPolys );
#if defined( DX_TO_GL_ABSTRACTION )
			int psh_forgot_to_set_static_MOSS = 0;
			int psh_forgot_to_set_static_NEW_SPECMAP = 0;
			SET_STATIC_PIXEL_SHADER( gbprop_debug_ps30_togl );
#else
			SET_STATIC_PIXEL_SHADER( gbprop_debug_ps30 );
#endif

			pShader->DefaultFog();

			// HACK HACK HACK - enable alpha writes all the time so that we have them for
			// underwater stuff and writing depth to dest alpha
			// But only do it if we're not using the alpha already for translucency
			pShaderShadow->EnableAlphaWrites( pContextData->m_bFullyOpaque );
		}

		if ( pShaderAPI && ( bNewContext || pContextData->m_bMaterialVarsChanged ) )
		{
			pContextData->m_SemiStaticCmdsOut.Reset();
			pContextData->m_bMaterialVarsChanged = false;
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderFogParams( 21 );

			if ( !bHasBaseTexture || pContextData->m_bOnePixelTextures )
			{
				if( pContextData->m_bHasEnvmap )
				{
					// if we only have an envmap (no basetexture), then we want the albedo to be black.
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_BLACK );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
				}
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
			}
			if ( bHasDetailTexture )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nDetail, info.m_nDetailFrame );
			}
			if ( bHasSelfIllum )
			{
				if ( !bHasSelfIllumMask || pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER11, TEXTURE_BLACK );	// Bind dummy
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, info.m_nSelfIllumMask, -1 );	// Bind it
				}
			}

			if ( pContextData->m_bTreesSway )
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
				if ( !pContextData->m_bTreesSway )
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

			if ( pContextData->m_bTreesSway )
			{
				float flParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				flParams[0] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
				flParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, flParams );
			}

			if ( !g_pConfig->m_bFastNoBump && !pContextData->m_bOnePixelTextures )
			{
				if ( pContextData->m_bHasBump )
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
				if ( pContextData->m_bHasBump )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
				}
			}

			if ( IsTextureSet( info.m_nHeightMap, params ) )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER13, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER13, info.m_nHeightMap, info.m_nBumpFrame );
			}

			// Setting w to 1 means use separate selfillummask
			float vEnvMapSaturation_SelfIllumMask[4] = {1.0f, 1.0f, 1.0f, 0.0f};
			if ( info.m_nEnvmapSaturation != -1 )
				params[info.m_nEnvmapSaturation]->GetVecValue( vEnvMapSaturation_SelfIllumMask, 3 );

			vEnvMapSaturation_SelfIllumMask[3] = bHasSelfIllumMask ? 1.0f : 0.0f;
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 3, vEnvMapSaturation_SelfIllumMask, 1 );
			if ( pContextData->m_bHasEnvmap )
			{
				pContextData->m_SemiStaticCmdsOut.SetEnvMapTintPixelShaderDynamicStateGammaToLinear( 0, info.m_nEnvmapTint, fTintReplaceFactor );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, 0.0f, 0.0f, 0.0f, fTintReplaceFactor );
			}

			if ( bHasEnvmapMask )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER4, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER4, info.m_nEnvmapMask, info.m_nEnvmapMaskFrame );
			}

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

				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 11, vConstScaleBiasExp );
			}

			if( bHasDiffuseWarp && !bHasSelfIllumFresnel )
			{
				if ( pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER9, TEXTURE_WHITE );
				}
				else if ( r_lightwarpidentity.GetBool() )
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER9, TEXTURE_IDENTITY_LIGHTWARP );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nDiffuseWarpTexture, -1 );
				}
			}

			if ( info.m_nEnvmapContrast != -1 )
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 2, info.m_nEnvmapContrast );

			pContextData->m_SemiStaticCmdsOut.SetPixelShaderStateAmbientLightCube( 5 );
			pContextData->m_SemiStaticCmdsOut.CommitPixelShaderLighting( 13 );

			if ( pContextData->m_bTreesSway )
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
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER5, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nSpecMapTexture, -1 );
			}

			if ( bHasMoss )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nMossTexture, -1 );

#ifdef _MSC_VER
				float vMossParams[4];
				params[info.m_nMossRefDirection]->GetVecValue( vMossParams, 3 );
				vMossParams[3] = GetFloatParam( info.m_nSeamlessScale, params, 0.0f ) * GetFloatParam( info.m_nMossScale, params, 1.0f );
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 68, vMossParams, 1 );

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
				const float *vMossRefDirection = params[info.m_nMossRefDirection]->GetVecValue();
				float flMossScale = GetFloatParam( info.m_nSeamlessScale, params, 0.0f ) * GetFloatParam( info.m_nMossScale, params, 1.0f );
				float vMossParams[4] = { vMossRefDirection[0], vMossRefDirection[1], vMossRefDirection[2], flMossScale };
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 68, vMossParams, 1 );

				float flCosTheta = ( info.m_nMossAngleTheta != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAngleTheta]->GetFloatValue() * 0.5f ) ) : 1.0f;
				float flCosPhi = ( info.m_nMossAnglePhi != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAnglePhi]->GetFloatValue() * 0.5f ) ) : 1.0f;
				float vMossAngles[4] = { flCosTheta, flCosPhi,
					GetFloatParam( info.m_nMossAngleFalloff, params, 0.0f ), GetFloatParam( info.m_nMossBlendFactor, params, 0.0f ) };
#endif
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 69, vMossAngles, 1 );
			}

			if ( pContextData->m_bHasAlpha2Map )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_BLACK );
				else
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

		bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
		bool bAmbientOnly = IsBoolSet( info.m_nAmbientOnly, params );
		bool bHasVertexAlpha = bVertexLitGeneric ? false : IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA );

		if ( pContextData->m_bHasEnvmap )
		{
			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER1, info.m_nEnvmap, info.m_nEnvmapFrame );
		}

		LightState_t lightState = { 0, false, false, false, false };
		if ( bVertexLitGeneric )
		{
			pShaderAPI->GetDX9LightState( &lightState );
		}

		MaterialFogMode_t fogType = pShaderAPI->GetSceneFogMode();
		int numBones = pShaderAPI->GetCurrentNumBones();

#ifdef _MSC_VER
		bool bWriteDepthToAlpha;
		bool bWriteWaterFogToAlpha;
		if ( pContextData->m_bFullyOpaque )
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = ( fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		}
		else
		{
			bWriteDepthToAlpha = false;
			bWriteWaterFogToAlpha = false;
		}

		int nLightBufferQuality = ( !pContextData->m_bTexturedPolys && nGBufferMode != 2 ) ? pShaderAPI->GetGLightBuffer_qualityLevel() : 0;
		bool bDisableCSMLookup = false;
		if ( ( info.m_nDisableCSMLookup != -1 ) && params[info.m_nDisableCSMLookup]->GetIntValue() )
		{
			bDisableCSMLookup = true;
		}
#else
		bool bWriteDepthToAlpha = false;
		bool bWriteWaterFogToAlpha = false;
		if ( pContextData->m_bFullyOpaque )
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = ( fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z );
		}

		int nLightBufferQuality = 0;
		if ( !pContextData->m_bTexturedPolys && nGBufferMode != 2 )
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
		}
		bool bDisableCSMLookup = ( info.m_nDisableCSMLookup != -1 ) && ( params[info.m_nDisableCSMLookup]->GetIntValue() != 0 );
#endif
		bool bCSMEnabled = !pContextData->m_bTexturedPolys && nGBufferMode != 2 &&
			g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping() && !bDisableCSMLookup;

		if ( pContextData->m_bMorphing )
		{
			pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, bIsDecal );
		}

		if ( bAmbientOnly )	// Override optimal light state
		{
			lightState.m_bAmbientLight = true;
			bCSMEnabled = false;
			lightState.m_bStaticLightVertex = false;
			lightState.m_bStaticLight = false;
			lightState.m_nNumLights = 0;
		}

		if ( bCSMEnabled )
		{
			ITexture *pDepthTextureAtlas = NULL;
			const CascadedShadowMappingState_t &cascadeState = pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, false );
			if ( pDepthTextureAtlas )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER15, pDepthTextureAtlas, 0 );
				DynamicCmdsOut.SetPixelShaderConstant( 64, cascadeState.m_vLightColor.Base(), 2 );
			}
			else
			{
				bCSMEnabled = false;
			}
		}

		if ( pContextData->m_bPom )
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
			static ConVarRef r_bakedvertexlit_streams( "r_bakedvertexlit_streams", true );
			float vStaticLightParams[4];
			vStaticLightParams[0] = ( r_bakedvertexlit_streams.GetInt() > 1 ) ? 1.0f : 0.0f;
			DynamicCmdsOut.SetPixelShaderConstant( 128, vStaticLightParams );
		}

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_debug_vs30_togl );
#else
		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_debug_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( STATIC_LIGHTING, lightState.m_bStaticLightVertex );
#endif
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pContextData->m_bMorphing );
#if defined( DX_TO_GL_ABSTRACTION )
		int vsh_forgot_to_set_dynamic_STATIC_LIGHTING = 0;
		SET_DYNAMIC_VERTEX_SHADER( gbprop_debug_vs30_togl );
#else
		SET_DYNAMIC_VERTEX_SHADER( gbprop_debug_vs30 );
#endif

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_debug_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_debug_ps30 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( STATIC_LIGHTING, !pContextData->m_bTexturedPolys && lightState.m_bStaticLightVertex );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
#if defined( DX_TO_GL_ABSTRACTION )
		int psh_forgot_to_set_dynamic_STATIC_LIGHTING = 0;
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_debug_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_debug_ps30 );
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
#if defined( DX_TO_GL_ABSTRACTION )
		if ( nGBufferMode == 0 )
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
			vSpecularColor[3] = GetFloatParam( info.m_nSpecularGloss, params, 0.0f );
			DynamicCmdsOut.SetPixelShaderConstant( 67, vSpecularColor, 1 );

			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER6, pShaderAPI->GetGBufferTexLightDiffNeg(), 0 );
			if ( nLightBufferQuality )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER7, pShaderAPI->GetGBufferTexLightSpec(), 0 );
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER8, pShaderAPI->GetGBufferTexLightRim(), 0 );
			}
		}
		else if ( nGBufferMode != 1 )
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
		}
#else
		switch ( nGBufferMode )
		{
		case 0:
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			Vector4D vScreenParams;
			vScreenParams.x = 1.0f / viewport.m_nWidth;
			vScreenParams.y = 1.0f / viewport.m_nHeight;
			vScreenParams.z = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vScreenParams.x;
			vScreenParams.w = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vScreenParams.y;
			DynamicCmdsOut.SetPixelShaderConstant( 22, vScreenParams.Base(), 1 );

			float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
			if ( info.m_nSpecularGloss != -1 )
			{
				vSpecularColor[3] = params[info.m_nSpecularGloss]->GetFloatValue();
			}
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
			break;
		default:
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			Vector4D vScreenParams;
			vScreenParams.x = 1.0f / viewport.m_nWidth;
			vScreenParams.y = 1.0f / viewport.m_nHeight;
			vScreenParams.z = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vScreenParams.x;
			vScreenParams.w = r_nr_deferred_AA_fix_multiplier.GetFloat() * 0.5f * vScreenParams.y;
			DynamicCmdsOut.SetPixelShaderConstant( 22, vScreenParams.Base(), 1 );
			DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER6, TEXTURE_BLACK );
			break;
		}
		}
#endif

		if ( pContextData->m_bTreesSway )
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
			// Retail DrawGBProp_DX9_Debug (stdshader_dx9.so) stores c12 as { pixel fog type, depth to dest alpha, water fog to dest
			// alpha, vertex alpha }, the order the MSVC branch has. Rotated, height (water) fog would set "depth to dest alpha" and
			// alpha-tested props under water would be tested on depth: solid cards (cattails at bm_c2a5a).
			float vFogParams[4] = { fPixelFogType, fWriteDepthToAlpha, fWriteWaterFogToDestAlpha, fVertexAlpha };
#else
#line 1361
			float vFogParams[4] = { fVertexAlpha, fPixelFogType, fWriteDepthToAlpha, fWriteWaterFogToDestAlpha };
#endif
#line 1362
			DynamicCmdsOut.SetPixelShaderConstant( 12, vFogParams, 1 );
		}
#endif

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}
