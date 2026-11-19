//========= Copyright (c) 1996-2014, Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiblend shader
//
// $Header: $
// $NoKeywords: $
//=============================================================================//

#include "BaseVSShader.h"
#include "convar.h"
#include "lightmapped_4wayblend_dx9_helper.h"

static ConVar r_4way_use_fast_normals( "r_4way_use_fast_normals", "1", FCVAR_ARCHIVE, "this might fuck up ssbumps for lightmaps" );
static ConVar r_4way_minimal_mode( "r_4way_minimal_mode", "0", FCVAR_ARCHIVE, "0:OFF 1:MinimalGbuffer 2:Minimal Gbuffer and MainPass 4way minimal mode" );
static ConVar r_4way_force_single_bump( "r_4way_force_single_bump", "0", FCVAR_MATERIAL_THREAD_MASK, "r_4way_force_single_bump" );
static ConVar r_4way_use_fast_normals_override( "r_4way_use_fast_normals_override", "-1", 0, "-1: Auto (Respects Video Options) 0: Disable 1: Enable. Any changes will force a mat_reload. This might fuck up ssbumps for lightmaps" );
static ConVar r_4way_minimal_mode_override( "r_4way_minimal_mode_override", "-1", 0, "-1: Auto (Respects Video Options) 0:OFF 1:MinimalGbuffer 2:Minimal Gbuffer and MainPass 4way minimal mode. Any changes will force a mat_reload." );
static ConVar r_brush_gbpass_disable_colomodulation( "r_brush_gbpass_disable_colomodulation", "0", 0, "Disabling Color modulation during gbuffer pass fixes the alpha tested materials in interloperA" );
static ConVar r_pom_enabled( "r_pom_enabled", "1", FCVAR_ARCHIVE | FCVAR_MATERIAL_THREAD_MASK, "Toggles Parallax Occlusion Mapping (0: Off, 1: On). Adds simulated 3D depth and self-shadowing to textures via heightmaps." );
static ConVar mat_perf_test_shader( "mat_perf_test_shader", "0", FCVAR_MATERIAL_THREAD_MASK, "0:OFF 1:MinimalMode 2:1px-Textures 3:1px-Texture on minimal 4:TexuredPolys" );
static ConVar mat_fullbright( "mat_fullbright", "0", FCVAR_CHEAT );

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


static Lightmapped_4WayBlend_DX9_Vars_t s_info;


BEGIN_VS_SHADER( Lightmapped_4WayBlend,
				 "Help for Lightmapped_4WayBlend" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( SELFILLUMTINT, SHADER_PARAM_TYPE_COLOR, "[1 1 1]", "Self-illumination tint" )
		SHADER_PARAM( DETAIL, SHADER_PARAM_TYPE_TEXTURE, "shadertest/detail", "detail texture" )
		SHADER_PARAM( DETAILFRAME, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $detail" )
		SHADER_PARAM( DETAILSCALE, SHADER_PARAM_TYPE_FLOAT, "4", "scale of the detail texture" )
		SHADER_PARAM( DETAILBLENDMODE, SHADER_PARAM_TYPE_INTEGER, "0", "mode for combining detail texture with base. 0=normal, 1= additive, 2=alpha blend detail over base, 3=crossfade" )
		SHADER_PARAM( DETAILBLENDFACTOR, SHADER_PARAM_TYPE_FLOAT, "1", "blend amount for detail texture." )
		SHADER_PARAM( DETAILBLENDFACTOR2, SHADER_PARAM_TYPE_FLOAT, "1", "blend amount for detail texture on texture 2." )
		SHADER_PARAM( DETAILBLENDFACTOR3, SHADER_PARAM_TYPE_FLOAT, "1", "blend amount for detail texture on texture 3." )
		SHADER_PARAM( DETAILBLENDFACTOR4, SHADER_PARAM_TYPE_FLOAT, "1", "blend amount for detail texture on texture 4." )
		SHADER_PARAM( DETAILTINT, SHADER_PARAM_TYPE_COLOR, "[1 1 1]", "detail texture tint" )
		SHADER_PARAM( ENVMAP, SHADER_PARAM_TYPE_TEXTURE, "shadertest/shadertest_env", "envmap" )
		SHADER_PARAM( ENVMAPFRAME, SHADER_PARAM_TYPE_INTEGER, "", "" )
		SHADER_PARAM( ENVMAPMASK, SHADER_PARAM_TYPE_TEXTURE, "shadertest/shadertest_envmask", "envmap mask" )
		SHADER_PARAM( ENVMAPMASKFRAME, SHADER_PARAM_TYPE_INTEGER, "", "" )
		SHADER_PARAM( ENVMAPMASKTRANSFORM, SHADER_PARAM_TYPE_MATRIX, "center .5 .5 scale 1 1 rotate 0 translate 0 0", "$envmapmask texcoord transform" )
		SHADER_PARAM( ENVMAPTINT, SHADER_PARAM_TYPE_COLOR, "[1 1 1]", "envmap tint" )
		SHADER_PARAM( BUMPMAP, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader1_normal", "bump map" )
		SHADER_PARAM( BUMPFRAME, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $bumpmap" )
		SHADER_PARAM( BUMPTRANSFORM, SHADER_PARAM_TYPE_MATRIX, "center .5 .5 scale 1 1 rotate 0 translate 0 0", "$bumpmap texcoord transform" )
		SHADER_PARAM( ENVMAPCONTRAST, SHADER_PARAM_TYPE_FLOAT, "0.0", "contrast 0 == normal 1 == color*color" )
		SHADER_PARAM( ENVMAPSATURATION, SHADER_PARAM_TYPE_FLOAT, "1.0", "saturation 0 == greyscale 1 == normal" )
		SHADER_PARAM( FRESNELREFLECTION, SHADER_PARAM_TYPE_FLOAT, "1.0", "1.0 == mirror, 0.0 == water" )
		SHADER_PARAM( NODIFFUSEBUMPLIGHTING, SHADER_PARAM_TYPE_INTEGER, "0", "0 == Use diffuse bump lighting, 1 = No diffuse bump lighting" )
		SHADER_PARAM( TEXTURE1_LUMSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 1 start component for lum smoothstep" )
		SHADER_PARAM( TEXTURE1_LUMEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 1 end component for lum smoothstep" )
		SHADER_PARAM( BUMPMAP2, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader3_normal", "bump map" )
		SHADER_PARAM( BUMPFRAME2, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $bumpmap" )
		SHADER_PARAM( BUMPTRANSFORM2, SHADER_PARAM_TYPE_MATRIX, "center .5 .5 scale 1 1 rotate 0 translate 0 0", "$bumpmap texcoord transform" )
		SHADER_PARAM( BASETEXTURE2, SHADER_PARAM_TYPE_TEXTURE, "shadertest/lightmappedtexture", "Blended texture" )
		SHADER_PARAM( FRAME2, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $basetexture2" )
		SHADER_PARAM( TEXTURE2_UVSCALE, SHADER_PARAM_TYPE_FLOAT, "1.0", "uniform scale texture 2 uv coords" )
		SHADER_PARAM( TEXTURE2_BLENDSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 2 start component for blend smoothstep" )
		SHADER_PARAM( TEXTURE2_BLENDEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 2 end component for blend smoothstep" )
		SHADER_PARAM( TEXTURE2_LUMSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 2 start component for lum smoothstep" )
		SHADER_PARAM( TEXTURE2_LUMEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 2 end component for lum smoothstep" )
		SHADER_PARAM( TEXTURE2_BUMPBLENDFACTOR, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 2 how much the bump blends in (ignored if bumpmap2 exists)" )
		SHADER_PARAM( BASETEXTURE3, SHADER_PARAM_TYPE_TEXTURE, "shadertest/lightmappedtexture", "Blended texture 3" )
		SHADER_PARAM( TEXTURE3_BLENDMODE, SHADER_PARAM_TYPE_INTEGER, "0", "blendmode for texture 3. 0 = blend, 1 = multiply 2x" )
		SHADER_PARAM( FRAME3, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $basetexture3" )
		SHADER_PARAM( TEXTURE3_UVSCALE, SHADER_PARAM_TYPE_FLOAT, "1.0", "uniform scale texture 3 uv coords" )
		SHADER_PARAM( TEXTURE3_BLENDSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 3 start component for blend smoothstep" )
		SHADER_PARAM( TEXTURE3_BLENDEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 3 end component for blend smoothstep" )
		SHADER_PARAM( TEXTURE3_LUMSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 3 start component for lum smoothstep" )
		SHADER_PARAM( TEXTURE3_LUMEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 3 end component for lum smoothstep" )
		SHADER_PARAM( TEXTURE3_BUMPBLENDFACTOR, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 3 how much the bump blends in" )
		SHADER_PARAM( BASETEXTURE4, SHADER_PARAM_TYPE_TEXTURE, "shadertest/lightmappedtexture", "Blended texture 4" )
		SHADER_PARAM( TEXTURE4_BLENDMODE, SHADER_PARAM_TYPE_INTEGER, "0", "blendmode for texture 4. 0 = blend, 1 = multiply 2x" )
		SHADER_PARAM( FRAME4, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $basetexture4" )
		SHADER_PARAM( TEXTURE4_UVSCALE, SHADER_PARAM_TYPE_FLOAT, "1.0", "uniform scale texture 4 uv coords" )
		SHADER_PARAM( TEXTURE4_BLENDSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 4 start component for blend smoothstep" )
		SHADER_PARAM( TEXTURE4_BLENDEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 4 end component for blend smoothstep" )
		SHADER_PARAM( TEXTURE4_LUMSTART, SHADER_PARAM_TYPE_FLOAT, "0.0", "texture 4 start component for lum smoothstep" )
		SHADER_PARAM( TEXTURE4_LUMEND, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 4 end component for lum smoothstep" )
		SHADER_PARAM( TEXTURE4_BUMPBLENDFACTOR, SHADER_PARAM_TYPE_FLOAT, "1.0", "texture 4 how much the bump blends in" )
		SHADER_PARAM( SSBUMP, SHADER_PARAM_TYPE_INTEGER, "0", "whether or not to use alternate bumpmap format with height" )
		SHADER_PARAM( BUMP_FORCE_ON, SHADER_PARAM_TYPE_BOOL, "0", "force bump-mapping on, even for low-end machines" )
		SHADER_PARAM( SEAMLESS_SCALE, SHADER_PARAM_TYPE_FLOAT, "0", "Scale factor for 'seamless' texture mapping. 0 means to use ordinary mapping" )
		SHADER_PARAM( ALPHATESTREFERENCE, SHADER_PARAM_TYPE_FLOAT, "0.0", "" )
		SHADER_PARAM( LUMBLENDFACTOR2, SHADER_PARAM_TYPE_FLOAT, "1.0", "blend factor between the luminance of layer 2 and layer one" )
		SHADER_PARAM( LUMBLENDFACTOR3, SHADER_PARAM_TYPE_FLOAT, "1.0", "blend factor between the luminance of layer 3 and layers below it" )
		SHADER_PARAM( LUMBLENDFACTOR4, SHADER_PARAM_TYPE_FLOAT, "1.0", "blend factor between the luminance of layer 4 and layers below it" )
		SHADER_PARAM( ENVMAPANISOTROPY, SHADER_PARAM_TYPE_BOOL, "0", "Enable anisotropic cubemap lookups for macroscopically rough/microscopically smooth surfaces, like wet asphalt" )
		SHADER_PARAM( ENVMAPANISOTROPYSCALE, SHADER_PARAM_TYPE_FLOAT, "1.0", "Scale anisotropy amount for cubemap lookups" )
		SHADER_PARAM( SHADERSRGBREAD360, SHADER_PARAM_TYPE_BOOL, "0", "Simulate srgb read in shader code" )
		SHADER_PARAM( ENVMAPLIGHTSCALE, SHADER_PARAM_TYPE_FLOAT, "0.0", "" )
		SHADER_PARAM( ENVMAPLIGHTSCALEMINMAX, SHADER_PARAM_TYPE_VEC2, "[0.0 1.0]", "" )
		SHADER_PARAM( BASENORMALMAP2, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader1_normal", "normal map 2" )
		SHADER_PARAM( BASENORMALMAP2FRAME, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for BASENORMALMAP2" )
		SHADER_PARAM( BASENORMALMAP3, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader1_normal", "normal map 3" )
		SHADER_PARAM( BASENORMALMAP3FRAME, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for BASENORMALMAP3" )
		SHADER_PARAM( BASENORMALMAP4, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader1_normal", "normal map 4" )
		SHADER_PARAM( BASENORMALMAP4FRAME, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for BASENORMALMAP4" )
		SHADER_PARAM( SPECULARCOLOR, SHADER_PARAM_TYPE_COLOR, "[ 0 0 0 ]", "specular color" )
		SHADER_PARAM( SPECULARGLOSS, SHADER_PARAM_TYPE_FLOAT, "0", "gloss" )
		SHADER_PARAM( SPECMAP_MODE, SHADER_PARAM_TYPE_INTEGER, "0", "specmap mode" )
		SHADER_PARAM( SPECMAP_TEXTURE, SHADER_PARAM_TYPE_TEXTURE, "0", "specmap texture" )
		SHADER_PARAM( MOSS_ENABLE, SHADER_PARAM_TYPE_INTEGER, "0", "MOSS_ENABLE" )
		SHADER_PARAM( MOSS_TEXTURE, SHADER_PARAM_TYPE_TEXTURE, "0", "MOSS_TEXTURE" )
		SHADER_PARAM( MOSS_REF_DIRECTION, SHADER_PARAM_TYPE_VEC3, "[ 0 0 0 ]", "MOSS_REF_DIRECTION" )
		SHADER_PARAM( MOSS_ANGLE_THETA, SHADER_PARAM_TYPE_FLOAT, "0", "MOSS_ANGLE_THETA" )
		SHADER_PARAM( MOSS_ANGLE_PHI, SHADER_PARAM_TYPE_FLOAT, "0", "MOSS_ANGLE_PHI" )
		SHADER_PARAM( MOSS_ANGLE_FALLOFF, SHADER_PARAM_TYPE_FLOAT, "0", "MOSS_ANGLE_FALLOFF" )
		SHADER_PARAM( MOSS_BLEND_FACTOR, SHADER_PARAM_TYPE_FLOAT, "0", "MOSS_BLEND_FACTOR" )
		SHADER_PARAM( MOSS_SCALE, SHADER_PARAM_TYPE_FLOAT, "1.0f", "MOSS_SCALE" )
		SHADER_PARAM( MOSS_SCALE_TURN_ON_ABSOLUTE, SHADER_PARAM_TYPE_BOOL, "0", "MOSS_SCALE_TURN_ON_ABSOLUTE" )
		SHADER_PARAM( ENVMAPPARALLAXORIGIN, SHADER_PARAM_TYPE_VEC3, "[0 0 0]", "Center of the parallax box (the cubemap capture origin)" )
		SHADER_PARAM( ENVMAPPARALLAXBOXMIN, SHADER_PARAM_TYPE_VEC3, "[-16777216 -16777216 -16777216]", "World-space AABB minimum of the correction box" )
		SHADER_PARAM( ENVMAPPARALLAXBOXMAX, SHADER_PARAM_TYPE_VEC3, "[16777216 16777216 16777216]", "World-space AABB maximum of the correction box" )
END_SHADER_PARAMS

	void SetupVars( Lightmapped_4WayBlend_DX9_Vars_t& info )
	{
		info.m_nBaseTexture = BASETEXTURE;
		info.m_nBaseTextureFrame = FRAME;
		info.m_nBaseTextureTransform = BASETEXTURETRANSFORM;
		info.m_nSelfIllumTint = SELFILLUMTINT;

		info.m_nDetail = DETAIL;
		info.m_nDetailFrame = DETAILFRAME;
		info.m_nDetailScale = DETAILSCALE;
		info.m_nDetailTextureCombineMode = DETAILBLENDMODE;
		info.m_nDetailTextureBlendFactor = DETAILBLENDFACTOR;
		info.m_nDetailTextureBlendFactor2 = DETAILBLENDFACTOR2;
		info.m_nDetailTextureBlendFactor3 = DETAILBLENDFACTOR3;
		info.m_nDetailTextureBlendFactor4 = DETAILBLENDFACTOR4;
		info.m_nDetailTint = DETAILTINT;

		info.m_nEnvmap = ENVMAP;
		info.m_nEnvmapFrame = ENVMAPFRAME;
		info.m_nEnvmapMask = ENVMAPMASK;
		info.m_nEnvmapMaskFrame = ENVMAPMASKFRAME;
		info.m_nEnvmapMaskTransform = ENVMAPMASKTRANSFORM;
		info.m_nEnvmapTint = ENVMAPTINT;
		info.m_nBumpmap = BUMPMAP;
		info.m_nBumpFrame = BUMPFRAME;
		info.m_nBumpTransform = BUMPTRANSFORM;
		info.m_nEnvmapContrast = ENVMAPCONTRAST;
		info.m_nEnvmapSaturation = ENVMAPSATURATION;
		info.m_nFresnelReflection = FRESNELREFLECTION;
		info.m_nNoDiffuseBumpLighting = NODIFFUSEBUMPLIGHTING;
		info.m_nTexture1LumStart = TEXTURE1_LUMSTART;
		info.m_nTexture1LumEnd = TEXTURE1_LUMEND;
		info.m_nBumpmap2 = BUMPMAP2;
		info.m_nBumpFrame2 = BUMPFRAME2;
		info.m_nBumpTransform2 = BUMPTRANSFORM2;
		info.m_nBaseTexture2 = BASETEXTURE2;
		info.m_nBaseTexture2Frame = FRAME2;
		info.m_nTexture2uvScale = TEXTURE2_UVSCALE;
		info.m_nTexture2BlendStart = TEXTURE2_BLENDSTART;
		info.m_nTexture2BlendEnd = TEXTURE2_BLENDEND;
		info.m_nTexture2LumStart = TEXTURE2_LUMSTART;
		info.m_nTexture2LumEnd = TEXTURE2_LUMEND;
		info.m_nTexture2BumpBlendFactor = TEXTURE2_BUMPBLENDFACTOR;
		info.m_nBaseTexture3 = BASETEXTURE3;
		info.m_nTexture3BlendMode = TEXTURE3_BLENDMODE;
		info.m_nBaseTexture3Frame = FRAME3;
		info.m_nTexture3uvScale = TEXTURE3_UVSCALE;
		info.m_nTexture3BlendStart = TEXTURE3_BLENDSTART;
		info.m_nTexture3BlendEnd = TEXTURE3_BLENDEND;
		info.m_nTexture3LumStart = TEXTURE3_LUMSTART;
		info.m_nTexture3LumEnd = TEXTURE3_LUMEND;
		info.m_nTexture3BumpBlendFactor = TEXTURE3_BUMPBLENDFACTOR;
		info.m_nBaseTexture4 = BASETEXTURE4;
		info.m_nTexture4BlendMode = TEXTURE4_BLENDMODE;
		info.m_nBaseTexture4Frame = FRAME4;
		info.m_nTexture4uvScale = TEXTURE4_UVSCALE;
		info.m_nTexture4BlendStart = TEXTURE4_BLENDSTART;
		info.m_nTexture4BlendEnd = TEXTURE4_BLENDEND;
		info.m_nTexture4LumStart = TEXTURE4_LUMSTART;
		info.m_nTexture4LumEnd = TEXTURE4_LUMEND;
		info.m_nTexture4BumpBlendFactor = TEXTURE4_BUMPBLENDFACTOR;
		info.m_nLumBlendFactor2 = LUMBLENDFACTOR2;
		info.m_nLumBlendFactor3 = LUMBLENDFACTOR3;
		info.m_nLumBlendFactor4 = LUMBLENDFACTOR4;
		info.m_nFlashlightTexture = FLASHLIGHTTEXTURE;
		info.m_nFlashlightTextureFrame = FLASHLIGHTTEXTUREFRAME;
		info.m_nSelfShadowedBumpFlag = SSBUMP;
		info.m_nForceBumpEnable = BUMP_FORCE_ON;
		info.m_nSeamlessMappingScale = SEAMLESS_SCALE;
		info.m_nAlphaTestReference = ALPHATESTREFERENCE;
		info.m_nEnvmapAnisotropy = ENVMAPANISOTROPY;
		info.m_nEnvmapAnisotropyScale = ENVMAPANISOTROPYSCALE;

		info.m_nShaderSrgbRead360 = SHADERSRGBREAD360;

		info.m_nEnvMapLightScale = ENVMAPLIGHTSCALE;
		info.m_nEnvMapLightScaleMinMax = ENVMAPLIGHTSCALEMINMAX;

		info.m_nBasenormalmap2 = BASENORMALMAP2;
		info.m_nBasenormalmap2frame = BASENORMALMAP2FRAME;
		info.m_nBasenormalmap3 = BASENORMALMAP3;
		info.m_nBasenormalmap3frame = BASENORMALMAP3FRAME;
		info.m_nBasenormalmap4 = BASENORMALMAP4;
		info.m_nBasenormalmap4frame = BASENORMALMAP4FRAME;
		info.m_nSpecularcolor = SPECULARCOLOR;
		info.m_nSpeculargloss = SPECULARGLOSS;
		info.m_nSpecmapMode = SPECMAP_MODE;
		info.m_nSpecmapTexture = SPECMAP_TEXTURE;
		info.m_nMossEnable = MOSS_ENABLE;
		info.m_nMossTexture = MOSS_TEXTURE;
		info.m_nMossRefDirection = MOSS_REF_DIRECTION;
		info.m_nMossAngleTheta = MOSS_ANGLE_THETA;
		info.m_nMossAnglePhi = MOSS_ANGLE_PHI;
		info.m_nMossAngleFalloff = MOSS_ANGLE_FALLOFF;
		info.m_nMossBlendFactor = MOSS_BLEND_FACTOR;
		info.m_nMossScale = MOSS_SCALE;
		info.m_nMossScaleTurnOnAbsolute = MOSS_SCALE_TURN_ON_ABSOLUTE;
		info.m_nEnvmapparallaxorigin = ENVMAPPARALLAXORIGIN;
		info.m_nEnvmapparallaxboxmin = ENVMAPPARALLAXBOXMIN;
		info.m_nEnvmapparallaxboxmax = ENVMAPPARALLAXBOXMAX;
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	// Set up anything that is necessary to make decisions in SHADER_FALLBACK.
	SHADER_INIT_PARAMS()
	{
		SetupVars( s_info );
		InitParamsLightmapped_4WayBlend_DX9( this, params, pMaterialName, s_info );
	}

	SHADER_INIT
	{
		SetupVars( s_info );
		InitLightmapped_4WayBlend_DX9( this, params, s_info );
	}

	SHADER_DRAW
	{
		bool bIsTranslucent = IsTranslucent( params );
		bool bUsingGBuffer = UsingGBuffer( params );
		bool bForward = g_pConfig->bEditMode || CanUseEditorMaterials();

		int nGBufferMode;
		if ( IsSnapshotting() )
		{
			if ( bUsingGBuffer && bIsTranslucent )
				return;
			nGBufferMode = 2;
		}
		else
		{
			int nFixedLighting = pShaderAPI->GetIntRenderingParameter( INT_RENDERPARM_ENABLE_FIXED_LIGHTING );
			ClampFixedLightingAndWarn( nFixedLighting, 0, 1 );
			bForward = bForward || nFixedLighting;
			nGBufferMode = pShaderAPI->GetGBufferMode();
			if ( nGBufferMode == GPU_GBUFFER_MODE_ON && bIsTranslucent )
				return;
		}

		if ( !bForward )
		{
			if ( bUsingGBuffer )
			{
				DrawGB4Way_GBuffer( this, params, pShaderAPI, pShaderShadow, s_info, pContextDataPtr );
			}
			else
			{
				DrawGB4Way( this, params, pShaderAPI, pShaderShadow, s_info, nGBufferMode, pContextDataPtr );
			}
		}
		else
		{
			DrawLightmapped_4WayBlend_DX9( this, params, pShaderAPI, pShaderShadow, s_info, pContextDataPtr );
		}
	}
END_SHADER
