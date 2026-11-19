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
			pContextData = new CVertexLitGeneric_DX9_Context;
			*pContextDataPtr = pContextData;

			pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
			pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
			pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		}
		pContextData->m_SemiStaticCmdsOut.Reset();

		bool bHasSelfIllum = !pContextData->m_bTexturedPolys && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
		pContextData->m_bHasAlpha2Map = bHasSelfIllum && bVertexLitGeneric && ( info.m_nAlphaTest2 != -1 ) && ( params[info.m_nAlphaTest2]->GetIntValue() > 0 ) &&
										IsTextureSet( info.m_nAlphaTest2Texture, params );
		pContextData->m_bHasBump = !pContextData->m_bForceMinimal && !pContextData->m_bHasAlpha2Map && IsTextureSet( info.m_nBumpmap, params );
		pContextData->m_bTreesSway = ( pContextData->m_bForceMinimal || !r_treesway_force_off.GetBool() ) && ( GetIntParam( info.m_nTreeSway, params, 0 ) != 0 );
		pContextData->m_bMorphing = ( !pShaderAPI || pShaderAPI->IsHWMorphingEnabled() ) && !pContextData->m_bTreesSway && g_pHardwareConfig->HasFastVertexTextures();

		bool bIsDecal = IS_FLAG_SET( MATERIAL_VAR_DECAL ) != 0;
		int nSpecMode = 0;
		if ( !pContextData->m_bForceMinimal )
		{
			nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
		}
		bool bHasSpecMap = !pContextData->m_bHasAlpha2Map && !bHasSelfIllum && bVertexLitGeneric && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );

		float fBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
		bool bHasDetailTexture = !pContextData->m_bForceMinimal && IsTextureSet( info.m_nDetail, params );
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

		int nTreeSwayMode = 0;
		if ( !pContextData->m_bTreesSway )
		{
			nTreeSwayMode = GetIntParam( info.m_nTreeSway, params, 0 );
			nTreeSwayMode = clamp( nTreeSwayMode, 0, 2 );
		}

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

			if ( info.m_nVertexAlphaTest != -1 && params[info.m_nVertexAlphaTest]->GetIntValue() > 0 )
			{
				bHasVertexAlpha = true;
			}

			pShader->SetBlendingShadowState( nBlendType );

			unsigned int flags = VERTEX_POSITION;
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

			int userDataSize = pContextData->m_bHasBump ? 4 : 0;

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
			if ( bIsDecal && pContextData->m_bMorphing )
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

			DECLARE_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
			SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested || pContextData->m_bHasAlpha2Map );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHATEST2, pContextData->m_bHasAlpha2Map );
			SET_STATIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );

			pShaderShadow->EnableAlphaWrites( false );
		}

		if ( pShaderAPI && ( bNewContext || pContextData->m_bMaterialVarsChanged ) )
		{
			pContextData->m_bMaterialVarsChanged = false;
			pContextData->m_SemiStaticCmdsOut.Reset();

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

			if ( info.m_nBaseTextureTransform == -1 )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, mat.Base(), 2 );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
			}

			if ( !bHasDetailTexture )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, mat.Base(), 2 );
			}
			else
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
				if ( !pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nSpecMapTexture, -1 );
				else
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER5, TEXTURE_BLACK );
			}

			if ( pContextData->m_bHasAlpha2Map )
			{
				if ( !pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nAlphaTest2Texture, -1 );
				else
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_BLACK );
			}

			ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, pContextData->m_bHasBump ? 6 : 9 );

			float flSpecularInBaseAlpha = ( !bBlendTintByBaseAlpha && ( pContextData->m_bHasBump || !IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK ) ) && !bHasSelfIllum ) ? 1.0f : 0.0f;
			if ( !bHasDetailTexture )
			{
				fBlendFactor = 0.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, bHasDetailTexture, nDetailBlendMode, flSpecularInBaseAlpha, fBlendFactor );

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
			if ( !pContextData->m_bHasAlpha2Map && IS_FLAG_SET( MATERIAL_VAR_HALFLAMBERT ) )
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
			pShader->SetHWMorphVertexShaderState( VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, VERTEX_SHADER_SHADER_SPECIFIC_CONST_11, SHADER_VERTEXTEXTURE_SAMPLER0, bIsDecal );
		}

		float vParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		if ( numBones > 0 )
		{
			vParams[0] = 1.0f;
		}
		vParams[1] = GetFloatParam( info.m_nTreeSwaySpeedLerpStart, params, 3.0f );
		vParams[2] = GetFloatParam( info.m_nTreeSwaySpeedLerpEnd, params, 6.0f );
		pShaderAPI->SetVertexShaderConstant( VERTEX_SHADER_SHADER_SPECIFIC_CONST_6, vParams, 1 );

		DECLARE_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( SKINNING, numBones > 0 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( COMPRESSED_VERTS, ( int ) vertexCompression );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( MORPHING, pContextData->m_bMorphing );
		SET_DYNAMIC_VERTEX_SHADER( gbprop_gbuffer_vs30 );

		DECLARE_DYNAMIC_PIXEL_SHADER( gbprop_gbuffer_ps30_togl );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, 0 );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbprop_gbuffer_ps30_togl );

		bool bUnusedTexCoords[3] = { false, false, !pShaderAPI->IsHWMorphingEnabled() || !bIsDecal };
		pShaderAPI->MarkUnusedVertexFields( 0, 3, bUnusedTexCoords );

		float vGBufferParams[4] = { 0.694f, 0.0f, 0.0f, 0.0f };
		if ( !bIsAlphaTested && !pContextData->m_bHasAlpha2Map )
		{
			vGBufferParams[0] = -9000.0f;
		}
		else if ( ( info.m_nAlphaTestReference != -1 ) && ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
		{
			vGBufferParams[0] = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
		}
		DynamicCmdsOut.SetPixelShaderConstant( 6, vGBufferParams );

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
		vEyePos[3] = pContextData->m_bHasBump;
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
}
