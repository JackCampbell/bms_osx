//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for LightmappedGeneric (GBBrush shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "lightmappedgeneric_dx9_helper.h"
#include "gbbrush_helper.h"
#include "bms_shader_convars.h"

#include "GBBrush_vs30.inc"
#include "GBBrush_ps30.inc"
#include "GBBrush_ps30_togl.inc"
#include "GBBrush_GBuffer_vs30.inc"
#include "GBBrush_GBuffer_ps30.inc"
#include "GBBrush_GBuffer_ps30_togl.inc"
#include "gbbrush_linux_ps30.inc"

static ConVar r_nr_deferred_AA_fix_multiplier( "r_nr_deferred_AA_fix_multiplier", "1" );

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGBBrush_GBuffer_DX9( CBaseVSShader *pShader, IMaterialVar** params,
							  IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
							  LightmappedGeneric_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;
	CLightmappedGeneric_DX9_Context *pContextData = reinterpret_cast< CLightmappedGeneric_DX9_Context *> ( *pContextDataPtr );
	if ( pShaderShadow || ( ! pContextData ) || pContextData->m_bMaterialVarsChanged )
	{
		bool hasBaseTexture = params[info.m_nBaseTexture]->IsTexture();
		int nAlphaChannelTextureVar = hasBaseTexture ? (int)info.m_nBaseTexture : (int)info.m_nEnvmapMask;
		BlendType_t nBlendType = pShader->EvaluateBlendRequirements( nAlphaChannelTextureVar, hasBaseTexture );
		bool bFullyOpaqueWithoutAlphaTest = (nBlendType != BT_BLENDADD) && (nBlendType != BT_BLEND); //dest alpha is free for special use
		bool bFullyOpaque = bFullyOpaqueWithoutAlphaTest && !bIsAlphaTested;
		bool bNeedRegenStaticCmds = (! pContextData ) || pShaderShadow;

		if ( ! pContextData )								// make sure allocated
		{
			pContextData = new CLightmappedGeneric_DX9_Context;
			*pContextDataPtr = pContextData;

			pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
			pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
			pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		}

		bool hasBump = !pContextData->m_bForceMinimal && ( params[info.m_nBumpmap]->IsTexture() ) && ( !g_pHardwareConfig->PreferReducedFillrate() );
		bool hasSSBump = hasBump && (info.m_nSelfShadowedBumpFlag != -1) &&	( params[info.m_nSelfShadowedBumpFlag]->GetIntValue() );
		bool hasBaseTexture2 = hasBaseTexture && params[info.m_nBaseTexture2]->IsTexture();
		bool hasBump2 = hasBump && params[info.m_nBumpmap2]->IsTexture();
		bool hasDetailTexture = !pContextData->m_bForceMinimal && params[info.m_nDetail]->IsTexture();
		bool hasSelfIllum = IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
		bool bHasBlendModulateTexture = !pContextData->m_bForceMinimal &&
			(info.m_nBlendModulateTexture != -1) &&
			(params[info.m_nBlendModulateTexture]->IsTexture() );

		bool hasNormalMapAlphaEnvmapMask = !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );

		pContextData->m_bFullyOpaque = bFullyOpaque;
		pContextData->m_bFullyOpaqueWithoutAlphaTest = bFullyOpaqueWithoutAlphaTest;

		bool bHasHeightMap = !pContextData->m_bForceMinimal && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();

#ifdef _MSC_VER
		if ( pShaderShadow || bNeedRegenStaticCmds )
		{
			bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
									  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );
			int nSpecMode = ( !pContextData->m_bForceMinimal && info.m_nSpecMapMode != -1 ) ? params[info.m_nSpecMapMode]->GetIntValue() : 0;
#else
		if ( bNeedRegenStaticCmds || pShaderShadow )
		{
			bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
									  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );
			int nSpecMode = 0;
			if ( !pContextData->m_bForceMinimal )
			{
				nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
			}
#endif
			bool bHasSpecMap = !hasSelfIllum && nSpecMode && ( info.m_nSpecMapTexture != -1 ) && params[info.m_nSpecMapTexture]->IsTexture();

			if ( bNeedRegenStaticCmds )
			{
				pContextData->ResetStaticCmds();
				CCommandBufferBuilder< CFixedCommandStorageBuffer< 5000 > > staticCmdsBuf;

				if( !hasBaseTexture )
				{
					staticCmdsBuf.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
				}

				staticCmdsBuf.SetPixelShaderConstant4( 8, 1.0f, 1.0f, 1.0f, bSeamlessMapping ? 1.0f : 0.0f );
				staticCmdsBuf.SetPixelShaderConstant4( 9, ( int )hasBump2, 1.0f, 1.0f, 1.0f );

				int nDetailBlendMode = DETAIL_BLEND_MODE_NONE;
				if ( hasDetailTexture )
				{
					nDetailBlendMode = GetIntParam( info.m_nDetailTextureCombineMode, params );
					ITexture *pDetailTexture = params[info.m_nDetail]->GetTextureValue();
					if ( pDetailTexture->GetFlags() & TEXTUREFLAGS_SSBUMP )
					{
						if ( hasBump )
							nDetailBlendMode = 10;					// ssbump
						else
							nDetailBlendMode = 11;					// ssbump_nobump
					}
				}
				ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 12 );

				int nNoDetail = ( nDetailBlendMode == DETAIL_BLEND_MODE_NONE );
				int nBaseAlphaEnvmapMask = ( !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK ) ) ? 1 : 0;
				int nBumpMode = hasSSBump ? 2 : hasBump;
				staticCmdsBuf.SetPixelShaderConstant4( 11, nNoDetail, nBaseAlphaEnvmapMask, nBumpMode, ( int )( bHasBlendModulateTexture && hasBaseTexture2 ) );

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
					staticCmdsBuf.SetPixelShaderConstant( 67, vSpecularColor, 1 );
				}

				staticCmdsBuf.StoreEyePosInPixelShaderConstant( 10 );
				staticCmdsBuf.End();
				// now, copy buf
				pContextData->m_pStaticCmds = new uint8[staticCmdsBuf.Size()];
				memcpy( pContextData->m_pStaticCmds, staticCmdsBuf.Base(), staticCmdsBuf.Size() );
			}

			if ( pShaderShadow )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );

				if ( bHasBlendModulateTexture )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
				}

				pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );

				if ( bHasHeightMap )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER9, true );
				}

				pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );

				if ( bHasSpecMap )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER14, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER14, false );
				}

				int pTexCoordDim[16] = { 2 };
				pShaderShadow->VertexShaderVertexFormat( VERTEX_POSITION | VERTEX_NORMAL | VERTEX_COLOR | VERTEX_TANGENT_SPACE, 1, pTexCoordDim, 0 );

				DECLARE_STATIC_VERTEX_SHADER( gbbrush_gbuffer_vs30 );
				SET_STATIC_VERTEX_SHADER( gbbrush_gbuffer_vs30 );

#if defined( DX_TO_GL_ABSTRACTION )
				DECLARE_STATIC_PIXEL_SHADER( gbbrush_gbuffer_ps30_togl );
#else
				DECLARE_STATIC_PIXEL_SHADER( gbbrush_gbuffer_ps30 );
#endif
				SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
				SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested );
#if defined( DX_TO_GL_ABSTRACTION )
				SET_STATIC_PIXEL_SHADER( gbbrush_gbuffer_ps30_togl );
#else
				SET_STATIC_PIXEL_SHADER( gbbrush_gbuffer_ps30 );
#endif

				pShaderShadow->EnableAlphaWrites( false );
				pShaderShadow->EnableSRGBWrite( false );
				pShaderShadow->EnableColorWrites( true );
			}
		}

		if ( pShaderAPI && pContextData->m_bMaterialVarsChanged )
		{
			// need to regenerate the semistatic cmds
			pContextData->m_SemiStaticCmdsOut.Reset();
			pContextData->m_bMaterialVarsChanged = false;

			// If we don't have a texture transform, we don't have
			// to set vertex shader constants or run vertex shader instructions
			// for the texture transform.
			bool bHasTextureTransform = 
				!( params[info.m_nBaseTextureTransform]->MatrixIsIdentity() &&
				   params[info.m_nBumpTransform]->MatrixIsIdentity() &&
				   params[info.m_nBumpTransform2]->MatrixIsIdentity() &&
				   params[info.m_nEnvmapMaskTransform]->MatrixIsIdentity() );

			pContextData->m_bVertexShaderFastPath = !bHasTextureTransform;

			if( params[info.m_nDetail]->IsTexture() )
			{
				pContextData->m_bVertexShaderFastPath = false;
			}

			bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
									  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );
#ifdef _MSC_VER
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBumpTransform );

			int nVertexColor = 0;
			if ( IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR ) )
			{
				nVertexColor = 1;
				if ( hasBaseTexture2 || hasBump2 )
					nVertexColor = 2;
			}
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4,
				( int )bSeamlessMapping, params[info.m_nSeamlessMappingScale]->GetFloatValue(), ( int )pContextData->m_bVertexShaderFastPath, nVertexColor );
#else
			float flSeamlessMapping = ( float )( int )bSeamlessMapping;
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBumpTransform );

			float flVertexColor = 0.0f;
			if ( IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR ) )
			{
				flVertexColor = ( hasBump2 || hasBaseTexture2 ) ? 2.0f : 1.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4,
				flSeamlessMapping, params[info.m_nSeamlessMappingScale]->GetFloatValue(), ( int )pContextData->m_bVertexShaderFastPath, flVertexColor );
#endif

			// set up shader modulation color
			float color[4] = { 1.0, 1.0, 1.0, 1.0 };
			pShader->ComputeModulationColor( color );
			if ( r_brush_gbpass_disable_colomodulation.GetBool() )
			{
				color[3] = 1.0f;
			}
			float flLScale = pShaderAPI->GetLightMapScaleFactor();
			color[0] *= flLScale;
			color[1] *= flLScale;
			color[2] *= flLScale;

			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_MODULATION_COLOR, color );

			color[3] *= ( IS_PARAM_DEFINED( info.m_nAlpha2 ) && params[ info.m_nAlpha2 ]->GetFloatValue() > 0.0f ) ? params[ info.m_nAlpha2 ]->GetFloatValue() : 1.0f;
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 12, color );

			float selfIllumTintVal[4];
			params[info.m_nSelfIllumTint]->GetVecValue( selfIllumTintVal, 3 );
			float envmapContrast = params[info.m_nEnvmapContrast]->GetFloatValue();
			float envmapSaturation = params[info.m_nEnvmapSaturation]->GetFloatValue();
			float fresnelReflection = params[info.m_nFresnelReflection]->GetFloatValue();
			bool hasEnvmap = !pContextData->m_bForceMinimal && params[info.m_nEnvmap]->IsTexture();

			pContextData->m_bPixelShaderFastPath = true;
			bool bUsingContrast = hasEnvmap && ( (envmapContrast != 0.0f) && (envmapContrast != 1.0f) ) && (envmapSaturation != 1.0f);
			bool bUsingFresnel = hasEnvmap && (fresnelReflection != 1.0f);
			bool bUsingSelfIllumTint = IS_FLAG_SET(MATERIAL_VAR_SELFILLUM) && (selfIllumTintVal[0] != 1.0f || selfIllumTintVal[1] != 1.0f || selfIllumTintVal[2] != 1.0f); 
			if ( bUsingContrast || bUsingFresnel || bUsingSelfIllumTint || !g_pConfig->bShowSpecular )
			{
				pContextData->m_bPixelShaderFastPath = false;
			}

			if ( hasBaseTexture )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
			}

			if ( hasDetailTexture )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureScaledTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBaseTextureTransform, info.m_nDetailScale );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, 0.0f, 0.0f, 0.0f, 0.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, 0.0f, 0.0f, 0.0f, 0.0f );
			}

			if ( ( !hasBump && !hasNormalMapAlphaEnvmapMask ) || g_pConfig->m_bFastNoBump || pContextData->m_bOnePixelTextures )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_NORMALMAP_FLAT );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nBumpmap, info.m_nBumpFrame );
			}

			if ( !hasBump2 || g_pConfig->m_bFastNoBump || pContextData->m_bOnePixelTextures )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBumpmap2, info.m_nBumpFrame2 );
			}

			if ( bHasHeightMap )
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nHeightMap, info.m_nBumpFrame );
			}

			if ( !bHasBlendModulateTexture || pContextData->m_bOnePixelTextures )
			{
				pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER1, TEXTURE_BLACK );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER1, info.m_nBlendModulateTexture, -1 );
			}

#ifdef _MSC_VER
			int nSpecMap = GetIntParam( info.m_nSpecMapMode, params );
			if ( !hasSelfIllum && nSpecMap && IsTextureSet( info.m_nSpecMapTexture, params ) )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER14, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER14, info.m_nSpecMapTexture, -1 );
			}
#else
			int nSpecMap = 0;
			if ( info.m_nSpecMapMode != -1 && !hasSelfIllum )
				nSpecMap = params[info.m_nSpecMapMode]->GetIntValue();
			if ( nSpecMap && IsTextureSet( info.m_nSpecMapTexture, params ) )
			{
				if ( !pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER14, info.m_nSpecMapTexture, -1 );
				else
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER14, TEXTURE_BLACK );
			}
#endif

			pContextData->m_SemiStaticCmdsOut.End();
		}
	}

	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_pStaticCmds );
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		LightState_t lightState = { 0, false, false, false, false };
		pShaderAPI->GetDX9LightState( &lightState );

		DECLARE_DYNAMIC_VERTEX_SHADER( gbbrush_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbbrush_gbuffer_vs30 );

		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		bool bPom = r_pom_enabled.GetBool() && !pContextData->m_bForceMinimal && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();
		if ( bPom )
		{
#ifdef _MSC_VER
			float vPom[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			float flPomScale = params[info.m_nPOMScale]->GetFloatValue();
			float flPomScaleY = params[info.m_nPOMScaleY]->GetFloatValue();
			vPom[0] = flPomScale;
			vPom[1] = ( flPomScaleY > FLT_EPSILON ) ? flPomScaleY : flPomScale;
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPom, 1 );

			vPom[0] = ( float )params[info.m_nPOMMaxSamples]->GetIntValue();
			vPom[1] = ( float )params[info.m_nPOMMinSamples]->GetIntValue();
			vPom[2] = 0.0f;
			vPom[3] = 0.0f;
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPom, 1 );
#else
			float vPomScale[4] = { 0.0f };
			float flPomScale = params[info.m_nPOMScale]->GetFloatValue();
			float flPomScaleY = params[info.m_nPOMScaleY]->GetFloatValue();
			vPomScale[0] = flPomScale;
			vPomScale[1] = ( flPomScaleY > FLT_EPSILON ) ? flPomScaleY : flPomScale;
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { 0.0f };
			vPomSamples[0] = ( float )params[info.m_nPOMMaxSamples]->GetIntValue();
			vPomSamples[1] = ( float )params[info.m_nPOMMinSamples]->GetIntValue();
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );
#endif
		}

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_gbuffer_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_gbuffer_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbbrush_gbuffer_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbbrush_gbuffer_ps30 );
#endif

		int nPixelFogCombo = pShaderAPI->GetPixelFogCombo(); NOTE_UNUSED( nPixelFogCombo );

		Vector4D vGBufferParams;
		vGBufferParams.x = 0.694f;
		vGBufferParams.y = 0.0f;
		vGBufferParams.z = 0.0f;
		vGBufferParams.w = ( float )( pShaderAPI->GetPixelFogCombo() == 1 );
		if ( bIsAlphaTested )
		{
			if ( ( info.m_nAlphaTestReference != -1 ) )
			if ( ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
			{
				vGBufferParams.x = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
			}
		}
		else
		{
			vGBufferParams.z = -9000.0f;
		}
		DynamicCmdsOut.SetPixelShaderConstant( 1, vGBufferParams.Base(), 1 );

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}

void DrawGBBrush_DX9( CBaseVSShader *pShader, IMaterialVar** params, bool hasFlashlight,
					  IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
					  LightmappedGeneric_DX9_Vars_t &info, int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;
	CLightmappedGeneric_DX9_Context *pContextData = reinterpret_cast< CLightmappedGeneric_DX9_Context *> ( *pContextDataPtr );
	if ( pShaderShadow || ( ! pContextData ) || pContextData->m_bMaterialVarsChanged || hasFlashlight )
	{
		bool hasBaseTexture = params[info.m_nBaseTexture]->IsTexture();
		int nAlphaChannelTextureVar = hasBaseTexture ? (int)info.m_nBaseTexture : (int)info.m_nEnvmapMask;
		BlendType_t nBlendType = pShader->EvaluateBlendRequirements( nAlphaChannelTextureVar, hasBaseTexture );
		bool bFullyOpaqueWithoutAlphaTest = (nBlendType != BT_BLENDADD) && (nBlendType != BT_BLEND) && !hasFlashlight; //dest alpha is free for special use
		bool bFullyOpaque = bFullyOpaqueWithoutAlphaTest && !bIsAlphaTested;
		bool bNeedRegenStaticCmds = (! pContextData ) || pShaderShadow;

		if ( ! pContextData )								// make sure allocated
		{
			pContextData = new CLightmappedGeneric_DX9_Context;
			*pContextDataPtr = pContextData;

			pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );
			pContextData->m_bForceMinimal = pContextData->m_bTexturedPolys || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3;
			pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		}

		bool hasBump = !pContextData->m_bForceMinimal && ( params[info.m_nBumpmap]->IsTexture() ) && ( !g_pHardwareConfig->PreferReducedFillrate() );
		bool hasSSBump = hasBump && (info.m_nSelfShadowedBumpFlag != -1) &&	( params[info.m_nSelfShadowedBumpFlag]->GetIntValue() );
		bool hasBaseTexture2 = hasBaseTexture && params[info.m_nBaseTexture2]->IsTexture();
		bool hasLightWarpTexture = !pContextData->m_bForceMinimal && params[info.m_nLightWarpTexture]->IsTexture();
		bool hasBump2 = hasBump && params[info.m_nBumpmap2]->IsTexture();
		bool hasDetailTexture = !pContextData->m_bForceMinimal && params[info.m_nDetail]->IsTexture();
		bool hasSelfIllum = !pContextData->m_bTexturedPolys && IS_FLAG_SET( MATERIAL_VAR_SELFILLUM );
		bool hasBumpMask = hasBump && hasBump2 && params[info.m_nBumpMask]->IsTexture() && !hasSelfIllum &&
			!hasDetailTexture && !hasBaseTexture2 && (params[info.m_nBaseTextureNoEnvmap]->GetIntValue() == 0);
		bool bHasBlendModulateTexture = !pContextData->m_bForceMinimal &&
			(info.m_nBlendModulateTexture != -1) &&
			(params[info.m_nBlendModulateTexture]->IsTexture() );
		bool hasNormalMapAlphaEnvmapMask = !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );

		pContextData->m_bFullyOpaque = bFullyOpaque;
		pContextData->m_bFullyOpaqueWithoutAlphaTest = bFullyOpaqueWithoutAlphaTest;
		pContextData->m_bPixelShaderForceFastPathBecauseOutline = false;

		bool hasEnvmapMask = !pContextData->m_bForceMinimal && params[info.m_nEnvmapMask]->IsTexture();
		bool bHasHeightMap = !pContextData->m_bForceMinimal && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();

		float fDetailBlendFactor = GetFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );

#ifdef _MSC_VER
		int nCanCSM = !pContextData->m_bTexturedPolys && nGBufferMode != 2 && g_pHardwareConfig->SupportsCascadedShadowMapping() &&
			!g_pConfig->bEditMode && !pShader->CanUseEditorMaterials();
		bool bCSMCheck = pShaderAPI && nCanCSM && pShaderAPI->IsCascadedShadowMapping(); NOTE_UNUSED( bCSMCheck );
#else
		bool bCSMEnabled = !pContextData->m_bTexturedPolys && nGBufferMode != 2 && g_pHardwareConfig->SupportsCascadedShadowMapping() &&
			!g_pConfig->bEditMode && !pShader->CanUseEditorMaterials() && pShaderAPI && pShaderAPI->IsCascadedShadowMapping(); NOTE_UNUSED( bCSMEnabled );
#endif

		if ( pShaderShadow || bNeedRegenStaticCmds )
		{
			bool hasVertexColor = IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR );
			bool hasDiffuseBumpmap = hasBump && (params[info.m_nNoDiffuseBumpLighting]->GetIntValue() == 0);

			bool hasEnvmap = !pContextData->m_bForceMinimal && params[info.m_nEnvmap]->IsTexture() && !g_pConfig->bEditMode && !pShader->CanUseEditorMaterials();

			bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
									  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );

#ifdef _MSC_VER
			int nSpecMode = ( !pContextData->m_bForceMinimal && info.m_nSpecMapMode != -1 ) ? params[info.m_nSpecMapMode]->GetIntValue() : 0;
			bool bHasSpecMap = !hasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );
			int nMossMode = ( !pContextData->m_bForceMinimal && info.m_nMossEnable != -1 ) ? params[info.m_nMossEnable]->GetIntValue() : 0;
			bool bHasMoss = !hasSelfIllum && nMossMode && IsTextureSet( info.m_nMossTexture, params );
#else
			bool bHasSpecMap = !pContextData->m_bForceMinimal && !hasSelfIllum && GetIntParam( info.m_nSpecMapMode, params ) && IsTextureSet( info.m_nSpecMapTexture, params );
			bool bHasMoss = !pContextData->m_bForceMinimal && !hasSelfIllum && GetIntParam( info.m_nMossEnable, params ) && IsTextureSet( info.m_nMossTexture, params );
#endif

			if ( bNeedRegenStaticCmds )
			{
				pContextData->ResetStaticCmds();
				CCommandBufferBuilder< CFixedCommandStorageBuffer< 5000 > > staticCmdsBuf;

				if( !hasBaseTexture )
				{
					if( hasEnvmap )
					{
						// if we only have an envmap (no basetexture), then we want the albedo to be black.
						staticCmdsBuf.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_BLACK );
					}
					else
					{
						staticCmdsBuf.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
					}
				}
				staticCmdsBuf.BindStandardTexture( SHADER_SAMPLER1, TEXTURE_LIGHTMAP );

				if ( bSeamlessMapping )
				{
					staticCmdsBuf.SetVertexShaderConstant4(
						VERTEX_SHADER_SHADER_SPECIFIC_CONST_0,
						params[info.m_nSeamlessMappingScale]->GetFloatValue(),0,0,0 );
				}
				staticCmdsBuf.StoreEyePosInPixelShaderConstant( 10 );
				staticCmdsBuf.SetPixelShaderFogParams( 11 );
				staticCmdsBuf.End();
				// now, copy buf
				pContextData->m_pStaticCmds = new uint8[staticCmdsBuf.Size()];
				memcpy( pContextData->m_pStaticCmds, staticCmdsBuf.Base(), staticCmdsBuf.Size() );
			}
			if ( pShaderShadow )
			{
				// Alpha test: FIXME: shouldn't this be handled in Shader_t::SetInitialShadowState
				pShaderShadow->EnableAlphaTest( bIsAlphaTested );
				if ( info.m_nAlphaTestReference != -1 )
				if ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f )
				{
					pShaderShadow->AlphaFunc( SHADER_ALPHAFUNC_GEQUAL, params[info.m_nAlphaTestReference]->GetFloatValue() );
				}

				pShader->SetDefaultBlendingShadowState( nAlphaChannelTextureVar, hasBaseTexture );

				unsigned int flags = VERTEX_POSITION | VERTEX_NORMAL;
				if ( hasBump )
				{
					flags |= VERTEX_TANGENT_S | VERTEX_TANGENT_T;
				}

				// base texture
				pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER0, true );

				// light buffer
				pShaderShadow->EnableTexture( SHADER_SAMPLER10, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER10, false );
				pShaderShadow->EnableTexture( SHADER_SAMPLER11, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER11, false );

				if ( hasLightWarpTexture )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER6, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER6, false );
				}
				if ( bHasBlendModulateTexture )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER3, false );
				}

				if ( hasBaseTexture2 )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER7, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER7, true );
				}

				pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
#ifdef _MSC_VER
				if( g_pHardwareConfig->GetHDRType() == HDR_TYPE_NONE )
				{
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
				}
				else
				{
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
#else
				if( g_pHardwareConfig->GetHDRType() != HDR_TYPE_NONE )
				{
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, false );
				}
				else
				{
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER1, true );
#endif
				}

				if( hasEnvmap )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
					if( g_pHardwareConfig->GetHDRType() == HDR_TYPE_NONE )
					{
						pShaderShadow->EnableSRGBRead( SHADER_SAMPLER2, true );
					}
				}

				int nDetailBlendMode = DETAIL_BLEND_MODE_NONE;
				if ( hasDetailTexture )
				{
					nDetailBlendMode = GetIntParam( info.m_nDetailTextureCombineMode, params );
					ITexture *pDetailTexture = params[info.m_nDetail]->GetTextureValue();
					if ( pDetailTexture->GetFlags() & TEXTUREFLAGS_SSBUMP )
					{
						if ( hasBump )
							nDetailBlendMode = 10;					// ssbump
						else
							nDetailBlendMode = 11;					// ssbump_nobump
					}
					pShaderShadow->EnableTexture( SHADER_SAMPLER12, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER12, IsSRGBDetailTexture( nDetailBlendMode ) );
				}

				if( hasBump || hasNormalMapAlphaEnvmapMask )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );
				}
				if ( bHasHeightMap )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER9, true );
				}
				if( hasBump2 )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
				}
				if( hasBumpMask )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER8, true );
				}
				if( hasEnvmapMask )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
				}
				if ( bHasMoss )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER13, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER13, true );
				}
				if ( bHasSpecMap )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER14, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER14, false );
				}

				pShaderShadow->EnableTexture( SHADER_SAMPLER15, true );
				pShaderShadow->EnableSRGBRead( SHADER_SAMPLER15, false );

				if( hasVertexColor || hasBaseTexture2 || hasBump2 )
				{
					flags |= VERTEX_COLOR;
				}

				// texcoord0 : base texcoord
				// texcoord1 : lightmap texcoord
				// texcoord2 : lightmap texcoord offset
				int numTexCoords = 2;
				if( hasBump )
				{
					numTexCoords = 3;
				}

				pShaderShadow->VertexShaderVertexFormat( flags, numTexCoords, 0, 0 );

				// Pre-cache pixel shaders
				bool hasBaseAlphaEnvmapMask = !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK );

				int bumpmap_variant=(hasSSBump) ? 2 : hasBump;

				DECLARE_STATIC_VERTEX_SHADER( gbbrush_vs30 );
				SET_STATIC_VERTEX_SHADER_COMBO( ENVMAP_MASK, hasEnvmapMask );
				SET_STATIC_VERTEX_SHADER_COMBO( BUMPMAP, hasBump );
				SET_STATIC_VERTEX_SHADER_COMBO( DIFFUSEBUMPMAP, hasDiffuseBumpmap );
				SET_STATIC_VERTEX_SHADER_COMBO( VERTEXCOLOR, IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR ) );
				SET_STATIC_VERTEX_SHADER_COMBO( VERTEXALPHATEXBLENDFACTOR, hasBaseTexture2 || hasBump2 );
				SET_STATIC_VERTEX_SHADER_COMBO( SEAMLESS, bSeamlessMapping );
				SET_STATIC_VERTEX_SHADER( gbbrush_vs30 );

#ifdef OSX
				if ( MacMetalShaders() )
				{
					DECLARE_STATIC_PIXEL_SHADER( gbbrush_ps30 );
					int nMossMode = GetIntParam( info.m_nMossEnable, params );
					int nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
					SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
					SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
					SET_STATIC_PIXEL_SHADER_COMBO( BASETEXTURE2, hasBaseTexture2 );
					SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, bumpmap_variant );
					SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP2, hasBump2 );
					SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, hasEnvmap );
					SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, hasEnvmapMask );
					SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, hasBaseAlphaEnvmapMask );
					SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, hasSelfIllum );
					SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, hasNormalMapAlphaEnvmapMask );
					SET_STATIC_PIXEL_SHADER_COMBO( WARPLIGHTING, hasLightWarpTexture );
					SET_STATIC_PIXEL_SHADER_COMBO( FANCY_BLENDING, bHasBlendModulateTexture );
					SET_STATIC_PIXEL_SHADER_COMBO( SEAMLESS, bSeamlessMapping );
					ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 12 );
					SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
					SET_STATIC_PIXEL_SHADER_COMBO( SHADER_SPECIAL_MODE, pContextData->m_bTexturedPolys );
					SET_STATIC_PIXEL_SHADER( gbbrush_ps30 );
				}
				else
				{
					DECLARE_STATIC_PIXEL_SHADER( gbbrush_ps30_togl );
					SET_STATIC_PIXEL_SHADER_COMBO( BASETEXTURE2, hasBaseTexture2 );
					SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, bumpmap_variant );
					SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP2, hasBump2 );
					SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, hasEnvmap );
					SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, hasEnvmapMask );
					SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, hasBaseAlphaEnvmapMask );
					SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, hasSelfIllum );
					SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, hasNormalMapAlphaEnvmapMask );
					SET_STATIC_PIXEL_SHADER_COMBO( WARPLIGHTING, hasLightWarpTexture );
					SET_STATIC_PIXEL_SHADER_COMBO( FANCY_BLENDING, bHasBlendModulateTexture );
					SET_STATIC_PIXEL_SHADER_COMBO( SEAMLESS, bSeamlessMapping );
					ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 12 );
					SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
					SET_STATIC_PIXEL_SHADER_COMBO( SHADER_SPECIAL_MODE, pContextData->m_bTexturedPolys );
					int psh_forgot_to_set_static_MOSS = 0;
					int psh_forgot_to_set_static_NEW_SPECMAP = 0;
					SET_STATIC_PIXEL_SHADER( gbbrush_ps30_togl );
				}
#else
#line 702
#if defined( DX_TO_GL_ABSTRACTION )
				DECLARE_STATIC_PIXEL_SHADER( gbbrush_ps30_togl );
#ifdef _MSC_VER
				NOTE_UNUSED( nMossMode );
				NOTE_UNUSED( nSpecMode );
#endif
#else
				DECLARE_STATIC_PIXEL_SHADER( gbbrush_ps30 );
#ifndef _MSC_VER
				int nMossMode = GetIntParam( info.m_nMossEnable, params );
				int nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
#endif
				SET_STATIC_PIXEL_SHADER_COMBO( MOSS, bHasMoss ? nMossMode : 0 );
				SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
#endif
				SET_STATIC_PIXEL_SHADER_COMBO( BASETEXTURE2, hasBaseTexture2 );
				SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP, bumpmap_variant );
				SET_STATIC_PIXEL_SHADER_COMBO( BUMPMAP2, hasBump2 );
				SET_STATIC_PIXEL_SHADER_COMBO( CUBEMAP, hasEnvmap );
				SET_STATIC_PIXEL_SHADER_COMBO( ENVMAPMASK, hasEnvmapMask );
				SET_STATIC_PIXEL_SHADER_COMBO( BASEALPHAENVMAPMASK, hasBaseAlphaEnvmapMask );
				SET_STATIC_PIXEL_SHADER_COMBO( SELFILLUM, hasSelfIllum );
				SET_STATIC_PIXEL_SHADER_COMBO( NORMALMAPALPHAENVMAPMASK, hasNormalMapAlphaEnvmapMask );
				SET_STATIC_PIXEL_SHADER_COMBO( WARPLIGHTING, hasLightWarpTexture );
				SET_STATIC_PIXEL_SHADER_COMBO( FANCY_BLENDING, bHasBlendModulateTexture );
				SET_STATIC_PIXEL_SHADER_COMBO( SEAMLESS, bSeamlessMapping );
				ClampDetailBlendModeAndWarn( nDetailBlendMode, 0, 12 );
				SET_STATIC_PIXEL_SHADER_COMBO( DETAIL_BLEND_MODE, nDetailBlendMode );
				SET_STATIC_PIXEL_SHADER_COMBO( SHADER_SPECIAL_MODE, pContextData->m_bTexturedPolys );
#if defined( DX_TO_GL_ABSTRACTION )
				int psh_forgot_to_set_static_MOSS = 0;
				int psh_forgot_to_set_static_NEW_SPECMAP = 0;
				SET_STATIC_PIXEL_SHADER( gbbrush_ps30_togl );
#else
				SET_STATIC_PIXEL_SHADER( gbbrush_ps30 );
#endif
#endif
#line 738

				pShaderShadow->EnableAlphaWrites( true );
				pShaderShadow->EnableSRGBWrite( true );
				pShaderShadow->EnableColorWrites( true );

				pShader->DefaultFog();
			} // end shadow state
		} // end shadow || regen display list

		if ( pShaderAPI && pContextData->m_bMaterialVarsChanged )
		{
			// need to regenerate the semistatic cmds
			pContextData->m_SemiStaticCmdsOut.Reset();
			pContextData->m_bMaterialVarsChanged = false;

			bool bHasBlendMaskTransform= (
				(info.m_nBlendMaskTransform != -1) &&
				(info.m_nMaskedBlending != -1) &&
				(params[info.m_nMaskedBlending]->GetIntValue() ) &&
				( ! (params[info.m_nBumpTransform]->MatrixIsIdentity() ) ) );
			
			// If we don't have a texture transform, we don't have
			// to set vertex shader constants or run vertex shader instructions
			// for the texture transform.
			bool bHasTextureTransform = 
				!( params[info.m_nBaseTextureTransform]->MatrixIsIdentity() &&
				   params[info.m_nBumpTransform]->MatrixIsIdentity() &&
				   params[info.m_nBumpTransform2]->MatrixIsIdentity() &&
				   params[info.m_nEnvmapMaskTransform]->MatrixIsIdentity() );
			
			bHasTextureTransform |= bHasBlendMaskTransform;
			
			pContextData->m_bVertexShaderFastPath = !bHasTextureTransform;

			if( hasDetailTexture )
			{
				pContextData->m_bVertexShaderFastPath = false;
			}
			if (bHasBlendMaskTransform)
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( 
					VERTEX_SHADER_SHADER_SPECIFIC_CONST_10, info.m_nBlendMaskTransform );
			}

			if ( ! pContextData->m_bVertexShaderFastPath )
			{
				bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
										  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );
				bool hasEnvmapMask = !pContextData->m_bForceMinimal && params[info.m_nEnvmapMask]->IsTexture();
				if (!bSeamlessMapping )
					pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
				// If we have a detail texture, then the bump texcoords are the same as the base texcoords.
				if( hasBump && !hasDetailTexture )
				{
					pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBumpTransform );
				}
				if( hasEnvmapMask )
				{
					pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, info.m_nEnvmapMaskTransform );
				}
				else if ( hasBump2 )
				{
					pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4, info.m_nBumpTransform2 );
				}
			}
			pContextData->m_SemiStaticCmdsOut.SetEnvMapTintPixelShaderDynamicState( 0, info.m_nEnvmapTint );
			// set up shader modulation color
			float color[4] = { 1.0, 1.0, 1.0, 1.0 };
			pShader->ComputeModulationColor( color );
			float flLScale = pShaderAPI->GetLightMapScaleFactor();
			color[0] *= flLScale;
			color[1] *= flLScale;
			color[2] *= flLScale;

			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant( VERTEX_SHADER_MODULATION_COLOR, color );

			color[3] *= ( IS_PARAM_DEFINED( info.m_nAlpha2 ) && params[ info.m_nAlpha2 ]->GetFloatValue() > 0.0f ) ? params[ info.m_nAlpha2 ]->GetFloatValue() : 1.0f;
			pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 12, color );
			
			if ( hasDetailTexture )
			{
				float detailTintAndBlend[4] = {1, 1, 1, 1};
				
				if ( info.m_nDetailTint != -1 )
				{
					params[info.m_nDetailTint]->GetVecValue( detailTintAndBlend, 3 );
				}
				
				detailTintAndBlend[3] = fDetailBlendFactor;
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 8, detailTintAndBlend );
			}
			
			float selfIllumTintVal[4];
			params[info.m_nSelfIllumTint]->GetVecValue( selfIllumTintVal, 3 );
			float envmapContrast = params[info.m_nEnvmapContrast]->GetFloatValue();
			float envmapSaturation = params[info.m_nEnvmapSaturation]->GetFloatValue();
			float fresnelReflection = params[info.m_nFresnelReflection]->GetFloatValue();
			bool hasEnvmap = !pContextData->m_bForceMinimal && params[info.m_nEnvmap]->IsTexture();

			pContextData->m_bPixelShaderFastPath = true;
			bool bUsingContrast = hasEnvmap && ( (envmapContrast != 0.0f) && (envmapContrast != 1.0f) ) && (envmapSaturation != 1.0f);
			bool bUsingFresnel = hasEnvmap && (fresnelReflection != 1.0f);
			bool bUsingSelfIllumTint = IS_FLAG_SET(MATERIAL_VAR_SELFILLUM) && (selfIllumTintVal[0] != 1.0f || selfIllumTintVal[1] != 1.0f || selfIllumTintVal[2] != 1.0f); 
#ifdef _MSC_VER
			if ( bUsingContrast || bUsingFresnel || bUsingSelfIllumTint || !g_pConfig->bShowSpecular )
#else
			if ( bUsingSelfIllumTint || bUsingContrast || bUsingFresnel || !g_pConfig->bShowSpecular )
#endif
			{
				pContextData->m_bPixelShaderFastPath = false;
			}
			if( !pContextData->m_bPixelShaderFastPath )
			{
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstants( 2, 3 );
				pContextData->m_SemiStaticCmdsOut.OutputConstantData( params[info.m_nEnvmapContrast]->GetVecValue() );
				pContextData->m_SemiStaticCmdsOut.OutputConstantData( params[info.m_nEnvmapSaturation]->GetVecValue() );
				float flFresnel = params[info.m_nFresnelReflection]->GetFloatValue();
				// [ 0, 0, 1-R(0), R(0) ]
				pContextData->m_SemiStaticCmdsOut.OutputConstantData4( 0., 0., 1.0 - flFresnel, flFresnel );
				
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 7, params[info.m_nSelfIllumTint]->GetVecValue() );
			}

			// texture binds
			if( hasBaseTexture )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
			}

			// always set the transform for detail textures since I'm assuming that you'll
			// always have a detailscale.
			if( hasDetailTexture )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureScaledTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBaseTextureTransform, info.m_nDetailScale );
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER12, TEXTURE_WHITE );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER12, info.m_nDetail, info.m_nDetailFrame );
			}

			if( hasBaseTexture2 )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER7, TEXTURE_WHITE );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER7, info.m_nBaseTexture2, info.m_nBaseTexture2Frame );
			}

			if( hasBump || hasNormalMapAlphaEnvmapMask )
			{
				if( !g_pConfig->m_bFastNoBump && !pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER4, info.m_nBumpmap, info.m_nBumpFrame );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER4, TEXTURE_NORMALMAP_FLAT );
				}
			}
			if( hasBump2 )
			{
				if( !g_pConfig->m_bFastNoBump && !pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nBumpmap2, info.m_nBumpFrame2 );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER5, TEXTURE_NORMALMAP_FLAT );
				}
			}
			if ( bHasHeightMap )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER9, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER9, info.m_nHeightMap, info.m_nBumpFrame );
			}
			if( hasBumpMask )
			{
				if( !g_pConfig->m_bFastNoBump && !pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER8, info.m_nBumpMask, -1 );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER8, TEXTURE_NORMALMAP_FLAT );
				}
			}
			
			if( hasEnvmapMask )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER5, TEXTURE_WHITE );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nEnvmapMask, info.m_nEnvmapMaskFrame );
			}
			
			if ( hasLightWarpTexture )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER6, TEXTURE_WHITE );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER6, info.m_nLightWarpTexture, -1 );
			}
			
			if ( bHasBlendModulateTexture )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBlendModulateTexture, -1 );
			}

#ifdef _MSC_VER
			int nSpecMode = ( !pContextData->m_bForceMinimal && info.m_nSpecMapMode != -1 ) ? params[info.m_nSpecMapMode]->GetIntValue() : 0;
			bool bHasSpecMap = !hasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );
			int nMossMode = ( !pContextData->m_bForceMinimal && info.m_nMossEnable != -1 ) ? params[info.m_nMossEnable]->GetIntValue() : 0;
			bool bHasMoss = !hasSelfIllum && nMossMode && IsTextureSet( info.m_nMossTexture, params );
#else
			bool bHasSpecMap = !pContextData->m_bForceMinimal && !hasSelfIllum && GetIntParam( info.m_nSpecMapMode, params ) && IsTextureSet( info.m_nSpecMapTexture, params );
			bool bHasMoss = !pContextData->m_bForceMinimal && !hasSelfIllum && GetIntParam( info.m_nMossEnable, params ) && IsTextureSet( info.m_nMossTexture, params );
#endif
			if ( bHasSpecMap )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER14, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER14, info.m_nSpecMapTexture, -1 );
			}

			if ( bHasMoss )
			{
				if ( pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER13, TEXTURE_BLACK );
				else
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER13, info.m_nMossTexture, -1 );

#ifdef _MSC_VER
				float vMossParams[4];
				params[info.m_nMossRefDirection]->GetVecValue( vMossParams, 3 );
				float flSeamlessScale = params[info.m_nSeamlessMappingScale]->GetFloatValue();
				if ( flSeamlessScale > 0.0f )
				{
					vMossParams[3] = GetFloatParam( info.m_nMossScale, params, 1.0f ) / ( params[info.m_nMossScaleTurnOnAbsolute]->GetIntValue() ? 1.0f : flSeamlessScale );
				}
				else
				{
					vMossParams[3] = GetFloatParam( info.m_nMossScale, params, 1.0f );
				}
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 68, vMossParams, 1 );

				float vMossAngles[4];
				vMossAngles[0] = cosf( DEG2RAD( GetFloatParam( info.m_nMossAngleTheta, params, 0.0f ) ) * 0.5f );
				vMossAngles[1] = cosf( DEG2RAD( GetFloatParam( info.m_nMossAnglePhi, params, 0.0f ) ) * 0.5f );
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
				float flMossScale;
				if ( params[info.m_nSeamlessMappingScale]->GetFloatValue() > 0.0f )
				{
					flMossScale = GetFloatParam( info.m_nMossScale, params, 1.0f ) / ( params[info.m_nMossScaleTurnOnAbsolute]->GetIntValue() ? 1.0f : params[info.m_nSeamlessMappingScale]->GetFloatValue() );
				}
				else
				{
					flMossScale = GetFloatParam( info.m_nMossScale, params, 1.0f );
				}
				float vMossParams[4] = { vMossRefDirection[0], vMossRefDirection[1], vMossRefDirection[2], flMossScale };
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 68, vMossParams, 1 );

				float flCosTheta = ( info.m_nMossAngleTheta != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAngleTheta]->GetFloatValue() ) * 0.5f ) : 1.0f;
				float flCosPhi = ( info.m_nMossAnglePhi != -1 ) ? cosf( DEG2RAD( params[info.m_nMossAnglePhi]->GetFloatValue() ) * 0.5f ) : 1.0f;
				float vMossAngles[4] = { flCosTheta, flCosPhi, GetFloatParam( info.m_nMossAngleFalloff, params, 0.0f ), GetFloatParam( info.m_nMossBlendFactor, params, 0.0f ) };
#endif
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 69, vMossAngles, 1 );
			}

			pContextData->m_SemiStaticCmdsOut.End();
		}
	}
	if ( pShaderAPI )
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_pStaticCmds );
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		bool hasEnvmap = !pContextData->m_bForceMinimal && params[info.m_nEnvmap]->IsTexture();
		LightState_t lightState = { 0, false, false, false, false };
		pShaderAPI->GetDX9LightState( &lightState );

#ifdef _MSC_VER
		int bCSMEnabled = ( !pContextData->m_bTexturedPolys && nGBufferMode != 2 &&
			g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping() ) ? 1 : 0;

		if( hasEnvmap )
		{
			if ( pContextData->m_bOnePixelTextures )
				DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_BLACK );
			else
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nEnvmap, info.m_nEnvmapFrame );
		}

		bool bVertexShaderFastPath = pContextData->m_bVertexShaderFastPath;

		MaterialFogMode_t fogType = pShaderAPI->GetSceneFogMode();
		DECLARE_DYNAMIC_VERTEX_SHADER( gbbrush_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( FASTPATH,  bVertexShaderFastPath );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbbrush_vs30 );

		bool bPixelShaderFastPath = pContextData->m_bPixelShaderFastPath;
		bool bWriteDepthToAlpha;
		bool bWriteWaterFogToAlpha;
		if(  pContextData->m_bFullyOpaque ) 
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = (fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z);
		}
		else
		{
			bWriteDepthToAlpha = false;
			bWriteWaterFogToAlpha = false;
		}

		float envmapContrast = params[info.m_nEnvmapContrast]->GetFloatValue();

		int nLightBufferQuality = ( !pContextData->m_bForceMinimal && nGBufferMode != 2 ) ? pShaderAPI->GetGLightBuffer_qualityLevel() : 0;

		if ( bCSMEnabled )
		{
			ITexture *pDepthTextureAtlas = NULL;
			const CascadedShadowMappingState_t &cascadeState = pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, true );
			if ( pDepthTextureAtlas )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER15, pDepthTextureAtlas, 0 );
				DynamicCmdsOut.SetPixelShaderConstant( 64, cascadeState.m_vLightColor.Base(), 1 );
			}
			else
			{
				bCSMEnabled = 0;
			}
		}

		bool bPom = r_pom_enabled.GetBool() && !pContextData->m_bForceMinimal && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();
		if ( bPom )
		{
			float vPomScale[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			float flPomScale = params[info.m_nPOMScale]->GetFloatValue();
			float flPomScaleY = params[info.m_nPOMScaleY]->GetFloatValue();
			vPomScale[0] = flPomScale;
			vPomScale[1] = ( flPomScaleY > FLT_EPSILON ) ? flPomScaleY : flPomScale;
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );
		}

		if ( IsTextureSet( info.m_nEnvmap, params ) )
		{
			Vector4D vOrigin, vBoxMin, vBoxMax;
			if ( !params[info.m_nEnvmap]->GetLocalParallaxCubemapVolume( vOrigin.AsVector3D(), vBoxMin.AsVector3D(), vBoxMax.AsVector3D() ) )
			{
				if ( ( info.m_nEnvmapParallaxOrigin >= 0 ) )
				if ( params[info.m_nEnvmapParallaxOrigin]->IsDefined() )
					params[info.m_nEnvmapParallaxOrigin]->GetVecValue( vOrigin.Base(), 3 );
				if ( ( info.m_nEnvmapParallaxBoxMin >= 0 ) && params[info.m_nEnvmapParallaxBoxMin]->IsDefined() )
					params[info.m_nEnvmapParallaxBoxMin]->GetVecValue( vBoxMin.Base(), 3 );
				if ( ( info.m_nEnvmapParallaxBoxMax >= 0 ) && params[info.m_nEnvmapParallaxBoxMax]->IsDefined() )
					params[info.m_nEnvmapParallaxBoxMax]->GetVecValue( vBoxMax.Base(), 3 );
			}
			DynamicCmdsOut.SetPixelShaderConstant( 48, vOrigin.Base(), 1 );
			DynamicCmdsOut.SetPixelShaderConstant( 49, vBoxMin.Base(), 1 );
			DynamicCmdsOut.SetPixelShaderConstant( 50, vBoxMax.Base(), 1 );
		}

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( FASTPATH, ( !pContextData->m_bTexturedPolys && ( bPixelShaderFastPath || pContextData->m_bPixelShaderForceFastPathBecauseOutline ) ) );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( FASTPATHENVMAPCONTRAST, ( !pContextData->m_bTexturedPolys && bPixelShaderFastPath && envmapContrast == 1.0f ) );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, !pContextData->m_bTexturedPolys && pShaderAPI->GetPixelFogCombo() );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, !pContextData->m_bTexturedPolys && bWriteDepthToAlpha );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITEWATERFOGTODESTALPHA, !pContextData->m_bTexturedPolys && bWriteWaterFogToAlpha );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
#else
		bool bCSMEnabled = false;
		if ( !pContextData->m_bTexturedPolys && nGBufferMode != 2 )
			bCSMEnabled = g_pHardwareConfig->SupportsCascadedShadowMapping() && pShaderAPI->IsCascadedShadowMapping();

		if( hasEnvmap )
		{
			if ( pContextData->m_bOnePixelTextures )
				DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_BLACK );
			else
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nEnvmap, info.m_nEnvmapFrame );
		}

		bool bVertexShaderFastPath = pContextData->m_bVertexShaderFastPath;

		MaterialFogMode_t fogType = pShaderAPI->GetSceneFogMode();
		DECLARE_DYNAMIC_VERTEX_SHADER( gbbrush_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_COMBO( FASTPATH,  bVertexShaderFastPath );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gbbrush_vs30 );

		bool bPixelShaderFastPath = pContextData->m_bPixelShaderFastPath;
		bool bWriteDepthToAlpha = false;
		bool bWriteWaterFogToAlpha = false;
		if(  pContextData->m_bFullyOpaque ) 
		{
			bWriteDepthToAlpha = pShaderAPI->ShouldWriteDepthToDestAlpha();
			bWriteWaterFogToAlpha = (fogType == MATERIAL_FOG_LINEAR_BELOW_FOG_Z);
		}

		float envmapContrast = params[info.m_nEnvmapContrast]->GetFloatValue();

		int nLightBufferQuality = 0;
		if ( !pContextData->m_bForceMinimal && nGBufferMode != 2 )
		{
			nLightBufferQuality = pShaderAPI->GetGLightBuffer_qualityLevel();
		}

		if ( bCSMEnabled )
		{
			ITexture *pDepthTextureAtlas = NULL;
			const CascadedShadowMappingState_t &cascadeState = pShaderAPI->GetCascadedShadowMappingState( &pDepthTextureAtlas, true );
			if ( pDepthTextureAtlas )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER15, pDepthTextureAtlas, 0 );
				DynamicCmdsOut.SetPixelShaderConstant( 64, cascadeState.m_vLightColor.Base(), 1 );
			}
			else
			{
				bCSMEnabled = false;
			}
		}

		bool bPom = r_pom_enabled.GetBool() && !pContextData->m_bForceMinimal && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();
		if ( bPom )
		{
			float flPomScale = params[info.m_nPOMScale]->GetFloatValue();
			float flPomScaleY = params[info.m_nPOMScaleY]->GetFloatValue();
			DynamicCmdsOut.SetPixelShaderConstant4( 41, flPomScale, ( flPomScaleY > FLT_EPSILON ) ? flPomScaleY : flPomScale, 0.0f, 0.0f );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );
		}

		if ( ( info.m_nEnvmap != -1 ) && params[info.m_nEnvmap]->IsTexture() )
		{
			Vector4D vOrigin, vBoxMin, vBoxMax;
			if ( !params[info.m_nEnvmap]->GetLocalParallaxCubemapVolume( vOrigin.AsVector3D(), vBoxMin.AsVector3D(), vBoxMax.AsVector3D() ) )
			{
				if ( ( info.m_nEnvmapParallaxOrigin >= 0 ) )
				if ( params[info.m_nEnvmapParallaxOrigin]->IsDefined() )
					params[info.m_nEnvmapParallaxOrigin]->GetVecValue( vOrigin.Base(), 3 );
				if ( ( info.m_nEnvmapParallaxBoxMin >= 0 ) && params[info.m_nEnvmapParallaxBoxMin]->IsDefined() )
					params[info.m_nEnvmapParallaxBoxMin]->GetVecValue( vBoxMin.Base(), 3 );
				if ( ( info.m_nEnvmapParallaxBoxMax >= 0 ) && params[info.m_nEnvmapParallaxBoxMax]->IsDefined() )
					params[info.m_nEnvmapParallaxBoxMax]->GetVecValue( vBoxMax.Base(), 3 );
			}
			DynamicCmdsOut.SetPixelShaderConstant( 48, vOrigin.Base(), 1 );
			DynamicCmdsOut.SetPixelShaderConstant( 49, vBoxMin.Base(), 1 );
			DynamicCmdsOut.SetPixelShaderConstant( 50, vBoxMax.Base(), 1 );
		}

#if defined( DX_TO_GL_ABSTRACTION )
		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_ps30_togl );
#else
		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_ps30 );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( FASTPATH, ( !pContextData->m_bTexturedPolys && ( bPixelShaderFastPath || pContextData->m_bPixelShaderForceFastPathBecauseOutline ) ) );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( FASTPATHENVMAPCONTRAST, ( !pContextData->m_bTexturedPolys && bPixelShaderFastPath && envmapContrast == 1.0f ) );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( PIXELFOGTYPE, !pContextData->m_bTexturedPolys && pShaderAPI->GetPixelFogCombo() );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITE_DEPTH_TO_DESTALPHA, !pContextData->m_bTexturedPolys && bWriteDepthToAlpha );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( WRITEWATERFOGTODESTALPHA, !pContextData->m_bTexturedPolys && bWriteWaterFogToAlpha );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( CASCADED_SHADOW_MAPPING, bCSMEnabled );
#endif
		SET_DYNAMIC_PIXEL_SHADER_COMBO( LIGHTBUFFER_QUALITY, nLightBufferQuality );
#if defined( DX_TO_GL_ABSTRACTION )
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbbrush_ps30_togl );
#else
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbbrush_ps30 );
#endif

#if defined( DX_TO_GL_ABSTRACTION )
		if ( nGBufferMode == 0 )
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			Vector4D vScreenParams;
			vScreenParams.x = 1.0f / viewport.m_nWidth;
			vScreenParams.y = 1.0f / viewport.m_nHeight;
			vScreenParams.z = vScreenParams.x * 0.5f * r_nr_deferred_AA_fix_multiplier.GetFloat();
			vScreenParams.w = vScreenParams.y * 0.5f * r_nr_deferred_AA_fix_multiplier.GetFloat();
			DynamicCmdsOut.SetPixelShaderConstant( 1, vScreenParams.Base(), 1 );

			float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
			vSpecularColor[3] = GetFloatParam( info.m_nSpecularGloss, params, 0.0f );
			DynamicCmdsOut.SetPixelShaderConstant( 67, vSpecularColor, 1 );

			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER10, pShaderAPI->GetGBufferTexLightDiff(), 0 );
			if ( nLightBufferQuality )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, pShaderAPI->GetGBufferTexLightSpec(), 0 );
			}
		}
		else if ( nGBufferMode != 1 )
		{
			ShaderViewport_t viewport;
			pShaderAPI->GetViewports( &viewport, 1 );
			Vector4D vScreenParams;
			vScreenParams.x = 1.0f / viewport.m_nWidth;
			vScreenParams.y = 1.0f / viewport.m_nHeight;
			vScreenParams.z = vScreenParams.x * 0.5f * r_nr_deferred_AA_fix_multiplier.GetFloat();
			vScreenParams.w = vScreenParams.y * 0.5f * r_nr_deferred_AA_fix_multiplier.GetFloat();
			DynamicCmdsOut.SetPixelShaderConstant( 1, vScreenParams.Base(), 1 );

			float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 67, vSpecularColor, 1 );
			DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER10, TEXTURE_BLACK );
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
			DynamicCmdsOut.SetPixelShaderConstant( 1, vScreenParams.Base(), 1 );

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

			DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER10, pShaderAPI->GetGBufferTexLightDiff(), 0 );
			if ( nLightBufferQuality )
			{
				DynamicCmdsOut.BindTexture( pShader, SHADER_SAMPLER11, pShaderAPI->GetGBufferTexLightSpec(), 0 );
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
			DynamicCmdsOut.SetPixelShaderConstant( 1, vScreenParams.Base(), 1 );

			float vSpecularColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 67, vSpecularColor, 1 );
			DynamicCmdsOut.BindStandardTexture( SHADER_SAMPLER10, TEXTURE_BLACK );
			break;
		}
		}
#endif

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();

	if( IsPC() && (IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0) && pContextData->m_bFullyOpaqueWithoutAlphaTest )
	{
		//Alpha testing makes it so we can't write to dest alpha
		//Writing to depth makes it so later polygons can't write to dest alpha either
		//This leads to situations with garbage in dest alpha.

		//Fix it now by converting depth to dest alpha for any pixels that just wrote.
		pShader->DrawEqualDepthToDestAlpha();
	}
}
