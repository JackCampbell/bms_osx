//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Lightmap only shader
//
// $Header: $
// $NoKeywords: $
//=============================================================================//

#include "BaseVSShader.h"
#include "convar.h"
#include "lightmappedgeneric_dx9_helper.h"

static LightmappedGeneric_DX9_Vars_t s_info;


BEGIN_VS_SHADER( LightmappedGeneric,
				 "Help for LightmappedGeneric" )

	BEGIN_SHADER_PARAMS
		SHADER_PARAM( ALBEDO, SHADER_PARAM_TYPE_TEXTURE, "shadertest/BaseTexture", "albedo (Base texture with no baked lighting)" )
		SHADER_PARAM( SELFILLUMTINT, SHADER_PARAM_TYPE_COLOR, "[1 1 1]", "Self-illumination tint" )
		SHADER_PARAM( DETAIL, SHADER_PARAM_TYPE_TEXTURE, "shadertest/detail", "detail texture" )
		SHADER_PARAM( DETAILFRAME, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $detail" )
		SHADER_PARAM( DETAILSCALE, SHADER_PARAM_TYPE_FLOAT, "4", "scale of the detail texture" )

		SHADER_PARAM( ALPHA2, SHADER_PARAM_TYPE_FLOAT, "1", "" )

		// detail (multi-) texturing
		SHADER_PARAM( DETAILBLENDMODE, SHADER_PARAM_TYPE_INTEGER, "0", "mode for combining detail texture with base. 0=normal, 1= additive, 2=alpha blend detail over base, 3=crossfade" )
		SHADER_PARAM( DETAILBLENDFACTOR, SHADER_PARAM_TYPE_FLOAT, "1", "blend amount for detail texture." )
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
		SHADER_PARAM( BUMPMAP2, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader3_normal", "bump map" )
		SHADER_PARAM( BUMPFRAME2, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $bumpmap" )
		SHADER_PARAM( BUMPTRANSFORM2, SHADER_PARAM_TYPE_MATRIX, "center .5 .5 scale 1 1 rotate 0 translate 0 0", "$bumpmap texcoord transform" )
		SHADER_PARAM( BUMPMASK, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader3_normal", "bump map" )
		SHADER_PARAM( BASETEXTURE2, SHADER_PARAM_TYPE_TEXTURE, "shadertest/lightmappedtexture", "Blended texture" )
		SHADER_PARAM( FRAME2, SHADER_PARAM_TYPE_INTEGER, "0", "frame number for $basetexture2" )
		SHADER_PARAM( BASETEXTURENOENVMAP, SHADER_PARAM_TYPE_BOOL, "0", "" )
		SHADER_PARAM( BASETEXTURE2NOENVMAP, SHADER_PARAM_TYPE_BOOL, "0", "" )
		SHADER_PARAM( DETAIL_ALPHA_MASK_BASE_TEXTURE, SHADER_PARAM_TYPE_BOOL, "0", 
			"If this is 1, then when detail alpha=0, no base texture is blended and when "
			"detail alpha=1, you get detail*base*lightmap" )
		SHADER_PARAM( LIGHTWARPTEXTURE, SHADER_PARAM_TYPE_TEXTURE, "", "light munging lookup texture" )
		SHADER_PARAM( BLENDMODULATETEXTURE, SHADER_PARAM_TYPE_TEXTURE, "", "texture to use r/g channels for blend range for" )
		SHADER_PARAM( MASKEDBLENDING, SHADER_PARAM_TYPE_INTEGER, "0", "blend using texture with no vertex alpha. For using texture blending on non-displacements" )
		SHADER_PARAM( BLENDMASKTRANSFORM, SHADER_PARAM_TYPE_MATRIX, "center .5 .5 scale 1 1 rotate 0 translate 0 0", "$blendmodulatetexture texcoord transform" )
		SHADER_PARAM( SSBUMP, SHADER_PARAM_TYPE_INTEGER, "0", "whether or not to use alternate bumpmap format with height" )
		SHADER_PARAM( SEAMLESS_SCALE, SHADER_PARAM_TYPE_FLOAT, "0", "Scale factor for 'seamless' texture mapping. 0 means to use ordinary mapping" )
		SHADER_PARAM( ALPHATESTREFERENCE, SHADER_PARAM_TYPE_FLOAT, "0.0", "" )	

		SHADER_PARAM( SOFTEDGES, SHADER_PARAM_TYPE_BOOL, "0", "Enable soft edges to distance coded textures.")
		SHADER_PARAM( EDGESOFTNESSSTART, SHADER_PARAM_TYPE_FLOAT, "0.6", "Start value for soft edges for distancealpha." )
		SHADER_PARAM( EDGESOFTNESSEND, SHADER_PARAM_TYPE_FLOAT, "0.5", "End value for soft edges for distancealpha." )

		SHADER_PARAM( OUTLINE, SHADER_PARAM_TYPE_BOOL, "0", "Enable outline for distance coded textures.")
		SHADER_PARAM( OUTLINECOLOR, SHADER_PARAM_TYPE_COLOR, "[1 1 1]", "color of outline for distance coded images." )
		SHADER_PARAM( OUTLINEALPHA, SHADER_PARAM_TYPE_FLOAT, "0.0", "alpha value for outline")
		SHADER_PARAM( OUTLINESTART0, SHADER_PARAM_TYPE_FLOAT, "0.0", "outer start value for outline")
		SHADER_PARAM( OUTLINESTART1, SHADER_PARAM_TYPE_FLOAT, "0.0", "inner start value for outline")
		SHADER_PARAM( OUTLINEEND0, SHADER_PARAM_TYPE_FLOAT, "0.0", "inner end value for outline")
		SHADER_PARAM( OUTLINEEND1, SHADER_PARAM_TYPE_FLOAT, "0.0", "outer end value for outline")
		SHADER_PARAM( HEIGHTMAP, SHADER_PARAM_TYPE_TEXTURE, "models/shadertest/shader1_normal", "height map" )
		SHADER_PARAM( POMSCALE, SHADER_PARAM_TYPE_FLOAT, "0.1", "height scale of the pom Default 10" )
		SHADER_PARAM( POMMINSAMPLES, SHADER_PARAM_TYPE_FLOAT, "10", "min samples for pom Default 10" )
		SHADER_PARAM( POMMAXSAMPLES, SHADER_PARAM_TYPE_FLOAT, "100", "max samples for pom Default 100" )
		SHADER_PARAM( POMSCALEY, SHADER_PARAM_TYPE_FLOAT, "0", "height scale of the pom Default 10" )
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
		SHADER_PARAM( GBUFFER_FORCE, SHADER_PARAM_TYPE_BOOL, "0", "GBUFFER_FORCE" )
		SHADER_PARAM( DECALS_GBUFFER_FORCE_DISABLE, SHADER_PARAM_TYPE_BOOL, "0", "DECALS_GBUFFER_FORCE_DISABLE" )
		SHADER_PARAM( ENVMAPPARALLAXORIGIN, SHADER_PARAM_TYPE_VEC3, "[0 0 0]", "Center of the parallax box (the cubemap capture origin)" )
		SHADER_PARAM( ENVMAPPARALLAXBOXMIN, SHADER_PARAM_TYPE_VEC3, "[-16777216 -16777216 -16777216]", "World-space AABB minimum of the correction box" )
		SHADER_PARAM( ENVMAPPARALLAXBOXMAX, SHADER_PARAM_TYPE_VEC3, "[16777216 16777216 16777216]", "World-space AABB maximum of the correction box" )
END_SHADER_PARAMS

	void SetupVars( LightmappedGeneric_DX9_Vars_t& info )
	{
		info.m_nBaseTexture = BASETEXTURE;
		info.m_nBaseTextureFrame = FRAME;
		info.m_nBaseTextureTransform = BASETEXTURETRANSFORM;
		info.m_nAlbedo = ALBEDO;
		info.m_nSelfIllumTint = SELFILLUMTINT;

		info.m_nAlpha2 = ALPHA2;

		info.m_nDetail = DETAIL;
		info.m_nDetailFrame = DETAILFRAME;
		info.m_nDetailScale = DETAILSCALE;
		info.m_nDetailTextureCombineMode = DETAILBLENDMODE;
		info.m_nDetailTextureBlendFactor = DETAILBLENDFACTOR;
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
		info.m_nBumpmap2 = BUMPMAP2;
		info.m_nBumpFrame2 = BUMPFRAME2;
		info.m_nBumpTransform2 = BUMPTRANSFORM2;
		info.m_nBumpMask = BUMPMASK;
		info.m_nBaseTexture2 = BASETEXTURE2;
		info.m_nBaseTexture2Frame = FRAME2;
		info.m_nBaseTextureNoEnvmap = BASETEXTURENOENVMAP;
		info.m_nBaseTexture2NoEnvmap = BASETEXTURE2NOENVMAP;
		info.m_nDetailAlphaMaskBaseTexture = DETAIL_ALPHA_MASK_BASE_TEXTURE;
		info.m_nFlashlightTexture = FLASHLIGHTTEXTURE;
		info.m_nFlashlightTextureFrame = FLASHLIGHTTEXTUREFRAME;
		info.m_nLightWarpTexture = LIGHTWARPTEXTURE;
		info.m_nBlendModulateTexture = BLENDMODULATETEXTURE;
		info.m_nMaskedBlending = MASKEDBLENDING;
		info.m_nBlendMaskTransform = BLENDMASKTRANSFORM;
		info.m_nSelfShadowedBumpFlag = SSBUMP;
		info.m_nSeamlessMappingScale = SEAMLESS_SCALE;
		info.m_nAlphaTestReference = ALPHATESTREFERENCE;

		info.m_nSoftEdges = SOFTEDGES;
		info.m_nEdgeSoftnessStart = EDGESOFTNESSSTART;
		info.m_nEdgeSoftnessEnd = EDGESOFTNESSEND;
		info.m_nOutline = OUTLINE;
		info.m_nOutlineColor = OUTLINECOLOR;
		info.m_nOutlineAlpha = OUTLINEALPHA;
		info.m_nOutlineStart0 = OUTLINESTART0;
		info.m_nOutlineStart1 = OUTLINESTART1;
		info.m_nOutlineEnd0 = OUTLINEEND0;
		info.m_nOutlineEnd1 = OUTLINEEND1;
		info.m_nHeightMap = HEIGHTMAP;
		info.m_nPOMMaxSamples = POMMAXSAMPLES;
		info.m_nPOMMinSamples = POMMINSAMPLES;
		info.m_nPOMScale = POMSCALE;
		info.m_nPOMScaleY = POMSCALEY;
		info.m_nSpecularColor = SPECULARCOLOR;
		info.m_nSpecularGloss = SPECULARGLOSS;
		info.m_nSpecMapMode = SPECMAP_MODE;
		info.m_nSpecMapTexture = SPECMAP_TEXTURE;
		info.m_nMossEnable = MOSS_ENABLE;
		info.m_nMossTexture = MOSS_TEXTURE;
		info.m_nMossRefDirection = MOSS_REF_DIRECTION;
		info.m_nMossAngleTheta = MOSS_ANGLE_THETA;
		info.m_nMossAnglePhi = MOSS_ANGLE_PHI;
		info.m_nMossAngleFalloff = MOSS_ANGLE_FALLOFF;
		info.m_nMossBlendFactor = MOSS_BLEND_FACTOR;
		info.m_nMossScale = MOSS_SCALE;
		info.m_nMossScaleTurnOnAbsolute = MOSS_SCALE_TURN_ON_ABSOLUTE;
		info.m_nGBufferForce = GBUFFER_FORCE;
		info.m_nDecalsGBufferForceDisable = DECALS_GBUFFER_FORCE_DISABLE;
		info.m_nEnvmapParallaxOrigin = ENVMAPPARALLAXORIGIN;
		info.m_nEnvmapParallaxBoxMin = ENVMAPPARALLAXBOXMIN;
		info.m_nEnvmapParallaxBoxMax = ENVMAPPARALLAXBOXMAX;
	}

	SHADER_FALLBACK
	{
		return 0;
	}

	// Set up anything that is necessary to make decisions in SHADER_FALLBACK.
	SHADER_INIT_PARAMS()
	{
		SetupVars( s_info );
		InitParamsLightmappedGeneric_DX9( this, params, pMaterialName, s_info );
	}

	SHADER_INIT
	{
		SetupVars( s_info );
		InitLightmappedGeneric_DX9( this, params, s_info );
	}

	SHADER_DRAW
	{
		DrawLightmappedGeneric_DX9( this, params, pShaderAPI, pShaderShadow, s_info, pContextDataPtr );
	}
END_SHADER
