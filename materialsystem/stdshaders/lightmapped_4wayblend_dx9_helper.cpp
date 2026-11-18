//========= Copyright (c) 1996-2014, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#include "lightmapped_4wayblend_dx9_helper.h"
#include "BaseVSShader.h"
#include "convar.h"

static ConVar mat_fullbright( "mat_fullbright", "0", FCVAR_CHEAT );

#include "lightmapped_4wayblend_vs30.inc"
#include "lightmapped_4wayblend_ps30.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"

extern ConVar mat_ambient_light_r;
extern ConVar mat_ambient_light_g;
extern ConVar mat_ambient_light_b;


static ConVar r_shader_srgbread( "r_shader_srgbread", "0", 0, "1 = use shader srgb texture reads, 0 = use HW" );

static ConVar mat_force_vertexfog( "mat_force_vertexfog", "0", FCVAR_DEVELOPMENTONLY );

// CS:GO's MATERIAL_VAR_VERTEXFOG; public/materialsystem/imaterial.h lacks it (requests/render-headers-vertexfog.patch)
static const MaterialVarFlags_t s_nMaterialVarVertexFog = ( MaterialVarFlags_t )( 1 << 31 );

void InitParamsLightmapped_4WayBlend_DX9( CBaseVSShader *pShader, IMaterialVar** params, const char *pMaterialName, Lightmapped_4WayBlend_DX9_Vars_t &info )
{
	// A little strange, but we do support "skinning" in that we can do
	// fast-path instance rendering with lightmapped generic, and this 
	// tells the system to insert the PI command buffer to set the per-instance matrix.
	SET_FLAGS2( MATERIAL_VAR2_SUPPORTS_HW_SKINNING );

	// Override vertex fog via the global setting if it isn't enabled/disabled in the material file.
	if ( !IS_FLAG_DEFINED( s_nMaterialVarVertexFog ) && mat_force_vertexfog.GetBool() )
	{
		SET_FLAGS( s_nMaterialVarVertexFog );
	}

	if( g_pHardwareConfig->SupportsBorderColor() )
	{
		params[FLASHLIGHTTEXTURE]->SetStringValue( "effects/flashlight_border" );
	}
	else
	{
		params[FLASHLIGHTTEXTURE]->SetStringValue( "effects/flashlight001" );
	}

	if( pShader->IsUsingGraphics() && params[info.m_nEnvmap]->IsDefined() && !pShader->CanUseEditorMaterials() )
	{
		if( stricmp( params[info.m_nEnvmap]->GetStringValue(), "env_cubemap" ) == 0 )
		{
			Warning( "env_cubemap used on world geometry without rebuilding map. . ignoring: %s\n", pMaterialName );
			params[info.m_nEnvmap]->SetUndefined();
		}
	}
	
	if( !params[info.m_nEnvmapTint]->IsDefined() )
		params[info.m_nEnvmapTint]->SetVecValue( 1.0f, 1.0f, 1.0f );

	if( !params[info.m_nNoDiffuseBumpLighting]->IsDefined() )
		params[info.m_nNoDiffuseBumpLighting]->SetIntValue( 0 );

	if( !params[info.m_nSelfIllumTint]->IsDefined() )
		params[info.m_nSelfIllumTint]->SetVecValue( 1.0f, 1.0f, 1.0f );

	if( !params[info.m_nDetailScale]->IsDefined() )
		params[info.m_nDetailScale]->SetFloatValue( 4.0f );

	if ( !params[info.m_nDetailTint]->IsDefined() )
		params[info.m_nDetailTint]->SetVecValue( 1.0f, 1.0f, 1.0f, 1.0f );

	InitFloatParam( info.m_nDetailTextureBlendFactor, params, 1.0 );
	InitFloatParam( info.m_nDetailTextureBlendFactor2, params, 1.0 );
	InitFloatParam( info.m_nDetailTextureBlendFactor3, params, 1.0 );
	InitFloatParam( info.m_nDetailTextureBlendFactor4, params, 1.0 );
	InitIntParam( info.m_nDetailTextureCombineMode, params, 0 );

	InitFloatParam( info.m_nTexture2uvScale, params, 1.0f );
	InitFloatParam( info.m_nTexture3uvScale, params, 1.0f );
	InitFloatParam( info.m_nTexture4uvScale, params, 1.0f );

	InitFloatParam( info.m_nTexture2BlendStart, params, 0.0f );
	InitFloatParam( info.m_nTexture3BlendStart, params, 0.0f );
	InitFloatParam( info.m_nTexture4BlendStart, params, 0.0f );

	InitFloatParam( info.m_nTexture2BlendEnd, params, 1.0f );
	InitFloatParam( info.m_nTexture3BlendEnd, params, 1.0f );
	InitFloatParam( info.m_nTexture4BlendEnd, params, 1.0f );

	InitFloatParam( info.m_nTexture1LumStart, params, 0.0f );
	InitFloatParam( info.m_nTexture2LumStart, params, 0.0f );
	InitFloatParam( info.m_nTexture3LumStart, params, 0.0f );
	InitFloatParam( info.m_nTexture4LumStart, params, 0.0f );

	InitFloatParam( info.m_nTexture1LumEnd, params, 1.0f );
	InitFloatParam( info.m_nTexture2LumEnd, params, 1.0f );
	InitFloatParam( info.m_nTexture3LumEnd, params, 1.0f );
	InitFloatParam( info.m_nTexture4LumEnd, params, 1.0f );

	InitFloatParam( info.m_nTexture2BumpBlendFactor, params, 1.0f );
	InitFloatParam( info.m_nTexture3BumpBlendFactor, params, 1.0f );
	InitFloatParam( info.m_nTexture4BumpBlendFactor, params, 1.0f );

	InitFloatParam( info.m_nLumBlendFactor2, params, 1.0f );
	InitFloatParam( info.m_nLumBlendFactor3, params, 1.0f );
	InitFloatParam( info.m_nLumBlendFactor4, params, 1.0f );

	if( !params[info.m_nFresnelReflection]->IsDefined() )
		params[info.m_nFresnelReflection]->SetFloatValue( 1.0f );

	if( !params[info.m_nEnvmapMaskFrame]->IsDefined() )
		params[info.m_nEnvmapMaskFrame]->SetIntValue( 0 );
	
	if( !params[info.m_nEnvmapFrame]->IsDefined() )
		params[info.m_nEnvmapFrame]->SetIntValue( 0 );

	if( !params[info.m_nBumpFrame]->IsDefined() )
		params[info.m_nBumpFrame]->SetIntValue( 0 );

	if( !params[info.m_nDetailFrame]->IsDefined() )
		params[info.m_nDetailFrame]->SetIntValue( 0 );

	if( !params[info.m_nEnvmapContrast]->IsDefined() )
		params[info.m_nEnvmapContrast]->SetFloatValue( 0.0f );
	
	if( !params[info.m_nEnvmapSaturation]->IsDefined() )
		params[info.m_nEnvmapSaturation]->SetFloatValue( 1.0f );

	if ( ( info.m_nEnvmapAnisotropyScale != -1 ) && !params[info.m_nEnvmapAnisotropyScale]->IsDefined() )
		params[info.m_nEnvmapAnisotropyScale]->SetFloatValue( 1.0f );

	if ( ( info.m_nEnvMapLightScaleMinMax != -1 ) && !params[info.m_nEnvMapLightScaleMinMax]->IsDefined() )
		params[info.m_nEnvMapLightScaleMinMax]->SetVecValue( 0.0, 1.0 );
	
	InitFloatParam( info.m_nAlphaTestReference, params, 0.0f );

	// No texture means no self-illum or env mask in base alpha
	if ( !params[info.m_nBaseTexture]->IsDefined() )
	{
		CLEAR_FLAGS( MATERIAL_VAR_SELFILLUM );
		CLEAR_FLAGS( MATERIAL_VAR_BASEALPHAENVMAPMASK );
	}

	if( params[info.m_nBumpmap]->IsDefined() )
	{
		params[info.m_nEnvmapMask]->SetUndefined();
	}
	
	// If in decal mode, no debug override...
	if (IS_FLAG_SET(MATERIAL_VAR_DECAL))
	{
		SET_FLAGS( MATERIAL_VAR_NO_DEBUG_OVERRIDE );
	}

	if ( !params[info.m_nForceBumpEnable]->IsDefined() )
	{
		params[info.m_nForceBumpEnable]->SetIntValue( 0 );
	}

	SET_FLAGS2( MATERIAL_VAR2_LIGHTING_LIGHTMAP );
	bool bShouldUseBump = g_pConfig->UseBumpmapping() || !!params[info.m_nForceBumpEnable]->GetIntValue();
	if( bShouldUseBump && params[info.m_nBumpmap]->IsDefined() && (params[info.m_nNoDiffuseBumpLighting]->GetIntValue() == 0) )
	{
		SET_FLAGS2( MATERIAL_VAR2_LIGHTING_BUMPED_LIGHTMAP );
	}

	// If mat_specular 0, then get rid of envmap
	if( !g_pConfig->UseSpecular() && params[info.m_nEnvmap]->IsDefined() && params[info.m_nBaseTexture]->IsDefined() )
	{
		params[info.m_nEnvmap]->SetUndefined();
	}

	if( ( info.m_nSelfShadowedBumpFlag != -1 ) &&
		( !params[info.m_nSelfShadowedBumpFlag]->IsDefined() )
		)
	{
		params[info.m_nSelfShadowedBumpFlag]->SetIntValue( 0 );
	}

	// srgb read 360
	InitIntParam( info.m_nShaderSrgbRead360, params, 0 );

	InitFloatParam( info.m_nEnvMapLightScale, params, 0.0f );

	if ( ( info.m_nSpecularcolor != -1 ) && !params[info.m_nSpecularcolor]->IsDefined() )
		params[info.m_nSpecularcolor]->SetVecValue( 0.0f, 0.0f, 0.0f );

	if ( ( info.m_nSpeculargloss != -1 ) && !params[info.m_nSpeculargloss]->IsDefined() )
		params[info.m_nSpeculargloss]->SetFloatValue( 0.0f );

	if ( ( info.m_nSpecmapMode != -1 ) && !params[info.m_nSpecmapMode]->IsDefined() )
		params[info.m_nSpecmapMode]->SetIntValue( 0 );

	if ( ( info.m_nMossEnable != -1 ) && !params[info.m_nMossEnable]->IsDefined() )
		params[info.m_nMossEnable]->SetIntValue( 0 );

	if ( ( info.m_nMossRefDirection != -1 ) && !params[info.m_nMossRefDirection]->IsDefined() )
		params[info.m_nMossRefDirection]->SetVecValue( 0.0f, 0.0f, 0.0f );

	if ( ( info.m_nMossAngleTheta != -1 ) && !params[info.m_nMossAngleTheta]->IsDefined() )
		params[info.m_nMossAngleTheta]->SetFloatValue( 0.0f );

	if ( ( info.m_nMossAnglePhi != -1 ) && !params[info.m_nMossAnglePhi]->IsDefined() )
		params[info.m_nMossAnglePhi]->SetFloatValue( 0.0f );

	if ( ( info.m_nMossAngleFalloff != -1 ) && !params[info.m_nMossAngleFalloff]->IsDefined() )
		params[info.m_nMossAngleFalloff]->SetFloatValue( 0.0f );

	if ( ( info.m_nMossBlendFactor != -1 ) && !params[info.m_nMossBlendFactor]->IsDefined() )
		params[info.m_nMossBlendFactor]->SetFloatValue( 0.0f );

	InitFloatParam( info.m_nMossScale, params, 1.0f );

	if ( ( info.m_nMossScaleTurnOnAbsolute != -1 ) && !params[info.m_nMossScaleTurnOnAbsolute]->IsDefined() )
		params[info.m_nMossScaleTurnOnAbsolute]->SetIntValue( 0 );

	if ( ( info.m_nEnvmapparallaxorigin != -1 ) && !params[info.m_nEnvmapparallaxorigin]->IsDefined() )
		params[info.m_nEnvmapparallaxorigin]->SetVecValue( 0.0f, 0.0f, 0.0f );

	if ( ( info.m_nEnvmapparallaxboxmin != -1 ) && !params[info.m_nEnvmapparallaxboxmin]->IsDefined() )
		params[info.m_nEnvmapparallaxboxmin]->SetVecValue( -16777216.0f, -16777216.0f, -16777216.0f );

	if ( ( info.m_nEnvmapparallaxboxmax != -1 ) && !params[info.m_nEnvmapparallaxboxmax]->IsDefined() )
		params[info.m_nEnvmapparallaxboxmax]->SetVecValue( 16777216.0f, 16777216.0f, 16777216.0f );
}

void InitLightmapped_4WayBlend_DX9( CBaseVSShader *pShader, IMaterialVar** params, Lightmapped_4WayBlend_DX9_Vars_t &info )
{
	bool bShouldUseBump = g_pConfig->UseBumpmapping() || !!params[info.m_nForceBumpEnable]->GetIntValue();
	bool bHasBump = false;

	if ( bShouldUseBump && params[info.m_nBumpmap]->IsDefined() )
	{
		pShader->LoadBumpMap( info.m_nBumpmap );
		bHasBump = true;
	}

	if ( bShouldUseBump && params[info.m_nBumpmap2]->IsDefined() )
	{
		pShader->LoadBumpMap( info.m_nBumpmap2 );
	}

	if (params[info.m_nBaseTexture]->IsDefined())
	{
		pShader->LoadTexture( info.m_nBaseTexture, TEXTUREFLAGS_SRGB );

		if (!params[info.m_nBaseTexture]->GetTextureValue()->IsTranslucent())
		{
			CLEAR_FLAGS( MATERIAL_VAR_SELFILLUM );
			CLEAR_FLAGS( MATERIAL_VAR_BASEALPHAENVMAPMASK );
		}
	}

	if ( params[info.m_nBaseTexture2]->IsDefined() )
	{
		pShader->LoadTexture( info.m_nBaseTexture2, TEXTUREFLAGS_SRGB );
	}

	if ( params[info.m_nBaseTexture3]->IsDefined() )
	{
		pShader->LoadTexture( info.m_nBaseTexture3, TEXTUREFLAGS_SRGB );
	}

	if ( params[info.m_nBaseTexture4]->IsDefined() )
	{
		pShader->LoadTexture( info.m_nBaseTexture4, TEXTUREFLAGS_SRGB );
	}

	if ( bHasBump && params[info.m_nBasenormalmap2]->IsDefined() )
	{
		pShader->LoadBumpMap( info.m_nBasenormalmap2 );
	}

	if ( bHasBump && params[info.m_nBasenormalmap3]->IsDefined() )
	{
		pShader->LoadBumpMap( info.m_nBasenormalmap3 );
	}

	if ( bHasBump && params[info.m_nBasenormalmap4]->IsDefined() )
	{
		pShader->LoadBumpMap( info.m_nBasenormalmap4 );
	}

	if (params[info.m_nDetail]->IsDefined())
	{
		int nDetailBlendMode = ( info.m_nDetailTextureCombineMode == -1 ) ? 0 : params[info.m_nDetailTextureCombineMode]->GetIntValue();

		if ( nDetailBlendMode != DETAIL_BLEND_MODE_RGB_EQUALS_BASE_x_DETAILx2 && nDetailBlendMode != DETAIL_BLEND_MODE_MOD2X_SELECT_TWO_PATTERNS && nDetailBlendMode != DETAIL_BLEND_MODE_NONE )
		{
			Msg( "Invalid DetailBlendMode in %s, %d not supported!", pShader->GetName(), nDetailBlendMode );
		}

		if ( nDetailBlendMode != DETAIL_BLEND_MODE_NONE )
		{
			pShader->LoadTexture( info.m_nDetail, IsSRGBDetailTexture( nDetailBlendMode ) ? TEXTUREFLAGS_SRGB : 0 );
		}
	}

	pShader->LoadTexture( info.m_nFlashlightTexture, TEXTUREFLAGS_SRGB );

	// Don't alpha test if the alpha channel is used for other purposes
	if (IS_FLAG_SET(MATERIAL_VAR_SELFILLUM) || IS_FLAG_SET(MATERIAL_VAR_BASEALPHAENVMAPMASK) )
	{
		CLEAR_FLAGS( MATERIAL_VAR_ALPHATEST );
	}

	if ( g_pConfig->UseSpecular() )
	{
		if ( params[info.m_nEnvmap]->IsDefined() )
		{
			pShader->LoadCubeMap( info.m_nEnvmap, g_pHardwareConfig->GetHDRType() == HDR_TYPE_NONE ? TEXTUREFLAGS_SRGB : 0 );

			if (params[info.m_nEnvmapMask]->IsDefined())
			{
				pShader->LoadTexture( info.m_nEnvmapMask );
			}
		}
		else
		{
			params[info.m_nEnvmapMask]->SetUndefined();
		}
	}
	else
	{
		params[info.m_nEnvmap]->SetUndefined();
		params[info.m_nEnvmapMask]->SetUndefined();
	}

	if ( info.m_nSpecmapTexture != -1 && params[info.m_nSpecmapTexture]->IsDefined() )
	{
		pShader->LoadTexture( info.m_nSpecmapTexture );
	}

	if ( info.m_nMossTexture != -1 && params[info.m_nMossTexture]->IsDefined() )
	{
		pShader->LoadTexture( info.m_nMossTexture );
	}

	// We always need this because of the flashlight.
	SET_FLAGS2( MATERIAL_VAR2_NEEDS_TANGENT_SPACES );
}

void DrawLightmapped_4WayBlend_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
									Lightmapped_4WayBlend_DX9_Vars_t &info, CBasePerMaterialContextData **pContextDataPtr )
{
}
