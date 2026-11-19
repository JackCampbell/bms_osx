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
	CLightmappedGeneric_DX9_Context *pContextData = reinterpret_cast< CLightmappedGeneric_DX9_Context *> ( *pContextDataPtr );
	bool bIsAlphaTested = IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) != 0;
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

		pContextData->m_bFullyOpaque = bFullyOpaque;
		pContextData->m_bFullyOpaqueWithoutAlphaTest = bFullyOpaqueWithoutAlphaTest;

		bool hasNormalMapAlphaEnvmapMask = !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_NORMALMAPALPHAENVMAPMASK );
		bool bHasHeightMap = !pContextData->m_bForceMinimal && ( info.m_nHeightMap != -1 ) && params[info.m_nHeightMap]->IsTexture();

		bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
								  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );
		int nSpecMode = 0;
		if ( !pContextData->m_bForceMinimal )
		{
			nSpecMode = GetIntParam( info.m_nSpecMapMode, params );
		}
		bool bHasSpecMap = !hasSelfIllum && nSpecMode && IsTextureSet( info.m_nSpecMapTexture, params );

		if ( bNeedRegenStaticCmds )
		{
			pContextData->ResetStaticCmds();
			CCommandBufferBuilder< CFixedCommandStorageBuffer< 5000 > > staticCmdsBuf;

			if( !hasBaseTexture )
			{
				staticCmdsBuf.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
			}

			staticCmdsBuf.SetPixelShaderConstant4( 8, 1.0f, 1.0f, 1.0f, bSeamlessMapping ? 1.0f : 0.0f );
			staticCmdsBuf.SetPixelShaderConstant4( 9, hasBump2, 1.0f, 1.0f, 1.0f );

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

			float flNoDetail = ( nDetailBlendMode == DETAIL_BLEND_MODE_NONE );
			float flBaseAlphaEnvmapMask = ( !pContextData->m_bForceMinimal && IS_FLAG_SET( MATERIAL_VAR_BASEALPHAENVMAPMASK ) ) ? 1.0f : 0.0f;
			float flBumpMode = hasSSBump ? 2.0f : hasBump;
			staticCmdsBuf.SetPixelShaderConstant4( 11, flNoDetail, flBaseAlphaEnvmapMask, flBumpMode, bHasBlendModulateTexture && hasBaseTexture2 );

			float vSpecularColor[3] = { 0.0f, 0.0f, 0.0f };
			if ( info.m_nSpecularColor != -1 )
			{
				params[info.m_nSpecularColor]->GetVecValue( vSpecularColor, 3 );
			}
			staticCmdsBuf.SetPixelShaderConstant4( 67, vSpecularColor[0], vSpecularColor[1], vSpecularColor[2],
				GetFloatParam( info.m_nSpecularGloss, params, 0.0f ) );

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

			DECLARE_STATIC_PIXEL_SHADER( gbbrush_gbuffer_ps30_togl );
			SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
			SET_STATIC_PIXEL_SHADER_COMBO( ALPHACLIP, bIsAlphaTested );
			SET_STATIC_PIXEL_SHADER( gbbrush_gbuffer_ps30_togl );

			pShaderShadow->EnableAlphaWrites( false );
			pShaderShadow->EnableSRGBWrite( false );
			pShaderShadow->EnableColorWrites( true );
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
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0, info.m_nBaseTextureTransform );
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBumpTransform );

			float flVertexColor = 0.0f;
			if ( IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR ) )
			{
				flVertexColor = ( hasBump2 || hasBaseTexture2 ) ? 2.0f : 1.0f;
			}
			pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_4,
				bSeamlessMapping ? 1.0f : 0.0f, params[info.m_nSeamlessMappingScale]->GetFloatValue(), pContextData->m_bVertexShaderFastPath, flVertexColor );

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
			bool bUsingContrast = hasEnvmap && ( (envmapContrast != 1.0f) && (envmapContrast != 0.0f) ) && (envmapSaturation != 1.0f);
			bool bUsingFresnel = hasEnvmap && (fresnelReflection != 1.0f);
			bool bUsingSelfIllumTint = IS_FLAG_SET(MATERIAL_VAR_SELFILLUM) && (selfIllumTintVal[0] != 1.0f || selfIllumTintVal[1] != 1.0f || selfIllumTintVal[2] != 1.0f); 
			if ( bUsingSelfIllumTint || bUsingContrast || bUsingFresnel || !g_pConfig->bShowSpecular )
			{
				pContextData->m_bPixelShaderFastPath = false;
			}

			if ( hasBaseTexture )
			{
				if ( !pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBaseTexture, info.m_nBaseTextureFrame );
				else
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_WHITE );
			}

			if ( !hasDetailTexture )
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, 0.0f, 0.0f, 0.0f, 0.0f );
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_3, 0.0f, 0.0f, 0.0f, 0.0f );
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetVertexShaderTextureScaledTransform( VERTEX_SHADER_SHADER_SPECIFIC_CONST_2, info.m_nBaseTextureTransform, info.m_nDetailScale );
			}

			if ( ( !hasNormalMapAlphaEnvmapMask && !hasBump ) || g_pConfig->m_bFastNoBump || pContextData->m_bOnePixelTextures )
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

			if ( ( info.m_nSpecMapMode != -1 ) && !hasSelfIllum && ( params[info.m_nSpecMapMode]->GetIntValue() != 0 ) && IsTextureSet( info.m_nSpecMapTexture, params ) )
			{
				if ( !pContextData->m_bOnePixelTextures )
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER14, info.m_nSpecMapTexture, -1 );
				else
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER14, TEXTURE_BLACK );
			}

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
			float flPomScale = params[info.m_nPOMScale]->GetFloatValue();
			float flPomScaleY = params[info.m_nPOMScaleY]->GetFloatValue();
			float vPomScale[4] = { flPomScale, ( flPomScaleY > FLT_EPSILON ) ? flPomScaleY : flPomScale, 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 41, vPomScale, 1 );

			float vPomSamples[4] = { ( float )params[info.m_nPOMMaxSamples]->GetIntValue(), ( float )params[info.m_nPOMMinSamples]->GetIntValue(), 0.0f, 0.0f };
			DynamicCmdsOut.SetPixelShaderConstant( 42, vPomSamples, 1 );
		}

		DECLARE_DYNAMIC_PIXEL_SHADER( gbbrush_gbuffer_ps30_togl );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( POM, bPom );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gbbrush_gbuffer_ps30_togl );

		int nPixelFogCombo = pShaderAPI->GetPixelFogCombo();

		float vGBufferParams[4] = { 0.694f, 0.0f, 0.0f, ( pShaderAPI->GetPixelFogCombo() == 1 ) ? 1.0f : 0.0f };
		if ( !bIsAlphaTested )
		{
			vGBufferParams[2] = -9000.0f;
		}
		else if ( ( info.m_nAlphaTestReference != -1 ) && ( params[info.m_nAlphaTestReference]->GetFloatValue() > 0.0f ) )
		{
			vGBufferParams[0] = params[info.m_nAlphaTestReference]->GetFloatValue() - 0.006f;
		}
		DynamicCmdsOut.SetPixelShaderConstant( 1, vGBufferParams, 1 );

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}

void DrawGBBrush_DX9( CBaseVSShader *pShader, IMaterialVar** params, bool hasFlashlight,
					  IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
					  LightmappedGeneric_DX9_Vars_t &info, int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}

// Retail has this in lightmappedgeneric_dx9_helper.cpp (0xbe6d0); kept out of line here until it is written.
void DrawLightmappedGeneric_DX9_New( CBaseVSShader *pShader, IMaterialVar** params, bool hasFlashlight,
									 IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
									 LightmappedGeneric_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
}
