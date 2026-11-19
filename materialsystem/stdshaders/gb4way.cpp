//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for Lightmapped_4WayBlend (GB4way shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "lightmapped_4wayblend_dx9_helper.h"

static ConVar mat_fullbright( "mat_fullbright", "0", FCVAR_CHEAT );
#include "bms_shader_convars.h"

#include "GB4way_vs30.inc"
#include "GB4way_ps30.inc"
#include "GB4way_ps30_togl.inc"
#include "GB4way_GBuffer_vs30.inc"
#include "GB4way_GBuffer_ps30.inc"
#include "GB4way_GBuffer_ps30_togl.inc"
#include "gb4way_linux_ps30.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

void DrawGB4Way_GBuffer( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
						 Lightmapped_4WayBlend_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
	CLightmapped_4WayBlend_DX9_Context *pContextData = reinterpret_cast< CLightmapped_4WayBlend_DX9_Context *> ( *pContextDataPtr );

	if ( pShaderShadow || ( ! pContextData ) || pContextData->m_bMaterialVarsChanged )
	{
		bool bNeedRegenStaticCmds = (! pContextData ) || pShaderShadow;

		if ( ! pContextData )								// make sure allocated
		{
			pContextData = new CLightmapped_4WayBlend_DX9_Context;
			*pContextDataPtr = pContextData;

			pContextData->m_bTexturedPolys = ( mat_perf_test_shader.GetInt() == 4 );

			int nMinimalMode = ( r_4way_minimal_mode_override.GetInt() == -1 ) ? r_4way_minimal_mode.GetBool() : r_4way_minimal_mode_override.GetInt();
			if ( pContextData->m_bTexturedPolys || nMinimalMode > 0 || mat_perf_test_shader.GetInt() == 1 || mat_perf_test_shader.GetInt() == 3 )
			{
				pContextData->m_bForceMinimal = true;
				pContextData->m_bForceSingleBump = false;
			}
			else
			{
				pContextData->m_bForceMinimal = false;
				pContextData->m_bForceSingleBump = r_4way_force_single_bump.GetBool();
			}

			pContextData->m_bOnePixelTextures = ( mat_perf_test_shader.GetInt() == 2 || mat_perf_test_shader.GetInt() == 3 );
		}

		int nSpecMode = 0;
		bool bHasSpecMap = false;
		if ( !pContextData->m_bForceMinimal )
		{
			nSpecMode = GetIntParam( info.m_nSpecmapMode, params );
			bHasSpecMap = nSpecMode && ( info.m_nSpecmapTexture != -1 ) && params[info.m_nSpecmapTexture]->IsTexture();
		}

		bool bShouldUseBump = ( !pContextData->m_bForceMinimal && g_pConfig->UseBumpmapping() ) || !!params[info.m_nForceBumpEnable]->GetIntValue();
		bool hasBump = bShouldUseBump && params[info.m_nBumpmap]->IsTexture();
		bool hasSSBump = hasBump && ( info.m_nSelfShadowedBumpFlag != -1 ) && ( params[info.m_nSelfShadowedBumpFlag]->GetIntValue() );
		bool hasBump2 = params[info.m_nBasenormalmap2]->IsDefined() && hasBump && !pContextData->m_bForceSingleBump;
		bool hasBump3 = params[info.m_nBasenormalmap3]->IsDefined() && hasBump && hasBump2;
		bool hasBump4 = params[info.m_nBasenormalmap4]->IsDefined() && hasBump && hasBump3;

		if ( !hasBump )
		{
			pContextData->m_bForceMinimal = true;
			pContextData->m_bForceSingleBump = false;
		}
		else if ( !hasBump2 )
		{
			pContextData->m_bForceSingleBump = true;
		}

		bool bFullBlend = !pContextData->m_bForceMinimal && !pContextData->m_bForceSingleBump && params[info.m_nBaseTexture]->IsTexture();

		pContextData->m_bFullyOpaque = true;
		pContextData->m_bFullyOpaqueWithoutAlphaTest = true;

		if ( pShaderShadow || bNeedRegenStaticCmds )
		{
			bool hasVertexColor = IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR );
			bool bSeamlessMapping = ( ( info.m_nSeamlessMappingScale != -1 ) && 
									  ( params[info.m_nSeamlessMappingScale]->GetFloatValue() != 0.0 ) );

			if ( pShaderShadow && !pContextData->m_bForceMinimal )
			{
				pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
				if ( !pContextData->m_bForceSingleBump )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER2, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER3, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER4, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER4, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER5, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER5, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER6, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER6, true );
					pShaderShadow->EnableTexture( SHADER_SAMPLER7, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER7, true );
				}
				if ( bHasSpecMap )
				{
					pShaderShadow->EnableTexture( SHADER_SAMPLER8, true );
					pShaderShadow->EnableSRGBRead( SHADER_SAMPLER8, false );
				}
			}

			if ( bNeedRegenStaticCmds )
			{
				pContextData->ResetStaticCmds();
				CCommandBufferBuilder< CFixedCommandStorageBuffer< 5000 > > staticCmdsBuf;

				staticCmdsBuf.SetVertexShaderConstant4( VERTEX_SHADER_SHADER_SPECIFIC_CONST_0,
					bSeamlessMapping ? params[info.m_nSeamlessMappingScale]->GetFloatValue() : 0.0f, hasVertexColor, 0.0f, 0.0f );
				staticCmdsBuf.End();
				// now, copy buf
				pContextData->m_pStaticCmds = new uint8[staticCmdsBuf.Size()];
				memcpy( pContextData->m_pStaticCmds, staticCmdsBuf.Base(), staticCmdsBuf.Size() );
			}

			if ( pShaderShadow )
			{
				unsigned int flags = VERTEX_POSITION | VERTEX_NORMAL | VERTEX_SPECULAR | VERTEX_TANGENT_S | VERTEX_TANGENT_T;
				if ( hasVertexColor )
				{
					flags |= VERTEX_COLOR;
				}
				pShaderShadow->VertexShaderVertexFormat( flags, 1, 0, 0 );

				DECLARE_STATIC_VERTEX_SHADER( gb4way_gbuffer_vs30 );
				SET_STATIC_VERTEX_SHADER_COMBO( MINIMAL_MODE, ( ( int ) pContextData->m_bForceMinimal ) );
				SET_STATIC_VERTEX_SHADER_COMBO( FORCE_SINLGE_BUMP, ( ( int ) pContextData->m_bForceSingleBump ) );
				SET_STATIC_VERTEX_SHADER_COMBO( SEAMLESS, ( ( int ) bSeamlessMapping ) );
				SET_STATIC_VERTEX_SHADER( gb4way_gbuffer_vs30 );

				DECLARE_STATIC_PIXEL_SHADER( gb4way_gbuffer_ps30_togl );
				SET_STATIC_PIXEL_SHADER_COMBO( NEW_SPECMAP, bHasSpecMap ? nSpecMode : 0 );
				SET_STATIC_PIXEL_SHADER_COMBO( MINIMAL_MODE, ( ( int ) pContextData->m_bForceMinimal ) );
				SET_STATIC_PIXEL_SHADER_COMBO( FORCE_SINLGE_BUMP, ( ( int ) pContextData->m_bForceSingleBump ) );
				SET_STATIC_PIXEL_SHADER_COMBO( SEAMLESS, ( ( int ) bSeamlessMapping ) );
				SET_STATIC_PIXEL_SHADER( gb4way_gbuffer_ps30_togl );

				pShaderShadow->EnableAlphaWrites( false );
				pShaderShadow->EnableSRGBWrite( false );
			}
		}

		if ( pShaderAPI && ( pContextData->m_bMaterialVarsChanged ) )
		{
			// need to regenerate the semistatic cmds
			pContextData->m_SemiStaticCmdsOut.Reset();
			pContextData->m_bMaterialVarsChanged = false;

			if ( bFullBlend )
			{
				float vBlendParams[32] = { 0 };
				if ( info.m_nTexture2uvScale != -1 )
				{
					params[ info.m_nTexture2uvScale ]->GetVecValue( &vBlendParams[ 0 ], 2 );
				}
				if ( info.m_nTexture3uvScale != -1 )
				{
					params[ info.m_nTexture3uvScale ]->GetVecValue( &vBlendParams[ 2 ], 2 );
				}
				vBlendParams[ 4 ] = clamp( GetFloatParam( info.m_nTexture4BlendStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 5 ] = clamp( GetFloatParam( info.m_nTexture4BlendEnd, params, 1.0f ), 0.0f, 1.0f );
				if ( info.m_nTexture4uvScale != -1 )
				{
					params[ info.m_nTexture4uvScale ]->GetVecValue( &vBlendParams[ 6 ], 2 );
				}
				else
				{
					vBlendParams[ 6 ] = 1.0f;
					vBlendParams[ 7 ] = 1.0f;
				}

				vBlendParams[ 8 ] = clamp( GetFloatParam( info.m_nTexture1LumStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 9 ] = clamp( GetFloatParam( info.m_nTexture1LumEnd, params, 1.0f ), 0.0f, 1.0f );
				vBlendParams[ 10 ] = clamp( GetFloatParam( info.m_nTexture2LumStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 11 ] = clamp( GetFloatParam( info.m_nTexture2LumEnd, params, 1.0f ), 0.0f, 1.0f );
				vBlendParams[ 12 ] = clamp( GetFloatParam( info.m_nTexture3LumStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 13 ] = clamp( GetFloatParam( info.m_nTexture3LumEnd, params, 1.0f ), 0.0f, 1.0f );
				vBlendParams[ 14 ] = clamp( GetFloatParam( info.m_nTexture4LumStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 15 ] = clamp( GetFloatParam( info.m_nTexture4LumEnd, params, 1.0f ), 0.0f, 1.0f );

				vBlendParams[ 16 ] = clamp( GetFloatParam( info.m_nLumBlendFactor2, params, 1.0f ), 0.0f, 1.0f );
				vBlendParams[ 17 ] = clamp( GetFloatParam( info.m_nLumBlendFactor3, params, 1.0f ), 0.0f, 1.0f );
				vBlendParams[ 18 ] = clamp( GetFloatParam( info.m_nLumBlendFactor4, params, 1.0f ), 0.0f, 1.0f );

				vBlendParams[ 20 ] = clamp( GetFloatParam( info.m_nTexture2BlendStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 21 ] = clamp( GetFloatParam( info.m_nTexture2BlendEnd, params, 1.0f ), 0.0f, 1.0f );
				vBlendParams[ 22 ] = clamp( GetFloatParam( info.m_nTexture3BlendStart, params, 0.0f ), 0.0f, 1.0f );
				vBlendParams[ 23 ] = clamp( GetFloatParam( info.m_nTexture3BlendEnd, params, 1.0f ), 0.0f, 1.0f );

				vBlendParams[ 24 ] = hasSSBump ? 2.0f : hasBump;
				vBlendParams[ 25 ] = GetIntParam( info.m_nTexture3BlendMode, params );
				vBlendParams[ 26 ] = GetIntParam( info.m_nTexture4BlendMode, params );

				if ( info.m_nSpecularcolor != -1 )
				{
					params[ info.m_nSpecularcolor ]->GetVecValue( &vBlendParams[ 28 ], 3 );
				}
				if ( info.m_nSpeculargloss != -1 )
				{
					vBlendParams[ 31 ] = params[ info.m_nSpeculargloss ]->GetFloatValue();
				}
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant( 0, vBlendParams, 8 );

				if ( !pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER4, info.m_nBaseTexture, info.m_nBaseTextureFrame );
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER5, info.m_nBaseTexture2, info.m_nBaseTexture2Frame );
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER6, info.m_nBaseTexture3, info.m_nBaseTexture3Frame );
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER7, info.m_nBaseTexture4, info.m_nBaseTexture4Frame );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER4, TEXTURE_GREY );
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER5, TEXTURE_GREY );
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER6, TEXTURE_GREY );
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER7, TEXTURE_GREY );
				}
			}
			else
			{
				pContextData->m_SemiStaticCmdsOut.SetPixelShaderConstant4( 0, hasSSBump ? 2.0f : hasBump, 0.0f, 0.0f, 0.0f );
			}

			if ( hasBump )
			{
				if ( !pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER0, info.m_nBumpmap, info.m_nBumpFrame );
					if ( !pContextData->m_bForceSingleBump )
					{
						if ( hasBump2 )
							pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER1, info.m_nBasenormalmap2, info.m_nBasenormalmap2frame );
						if ( hasBump3 )
							pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER2, info.m_nBasenormalmap3, info.m_nBasenormalmap3frame );
						if ( hasBump4 )
							pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER3, info.m_nBasenormalmap4, info.m_nBasenormalmap4frame );
					}
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER0, TEXTURE_NORMALMAP_FLAT );
					if ( !pContextData->m_bForceSingleBump )
					{
						if ( hasBump2 )
							pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER1, TEXTURE_NORMALMAP_FLAT );
						if ( hasBump3 )
							pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER2, TEXTURE_NORMALMAP_FLAT );
						if ( hasBump4 )
							pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER3, TEXTURE_NORMALMAP_FLAT );
					}
				}
			}

			if ( bHasSpecMap )
			{
				if ( !pContextData->m_bOnePixelTextures )
				{
					pContextData->m_SemiStaticCmdsOut.BindTexture( pShader, SHADER_SAMPLER8, info.m_nSpecmapTexture, -1 );
				}
				else
				{
					pContextData->m_SemiStaticCmdsOut.BindStandardTexture( SHADER_SAMPLER8, TEXTURE_GREY );
				}
			}

			pContextData->m_SemiStaticCmdsOut.End();
		}
	}
	DYNAMIC_STATE
	{
		CCommandBufferBuilder< CFixedCommandStorageBuffer< 1000 > > DynamicCmdsOut;
		DynamicCmdsOut.Call( pContextData->m_pStaticCmds );
		DynamicCmdsOut.Call( pContextData->m_SemiStaticCmdsOut.Base() );

		DECLARE_DYNAMIC_VERTEX_SHADER( gb4way_gbuffer_vs30 );
		SET_DYNAMIC_VERTEX_SHADER_CMD( DynamicCmdsOut, gb4way_gbuffer_vs30 );

		int nGbufferQuality = pShaderAPI->GetGBuffer_QualityLevel();

		DECLARE_DYNAMIC_PIXEL_SHADER( gb4way_gbuffer_ps30_togl );
		SET_DYNAMIC_PIXEL_SHADER_COMBO( GBUFFER_QUALITY, nGbufferQuality );
		SET_DYNAMIC_PIXEL_SHADER_CMD( DynamicCmdsOut, gb4way_gbuffer_ps30_togl );

		DynamicCmdsOut.End();
		pShaderAPI->ExecuteCommandBuffer( DynamicCmdsOut.Base() );
	}
	pShader->Draw();
}

void DrawGB4Way( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
				 Lightmapped_4WayBlend_DX9_Vars_t &info, int nGBufferMode, CBasePerMaterialContextData **pContextDataPtr )
{
}
