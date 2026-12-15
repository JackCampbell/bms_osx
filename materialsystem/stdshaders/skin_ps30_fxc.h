#include "common_flashlight_fxc.h"
#include "shader_constant_register_map.h"

const float4 g_SelfIllumTint_and_DetailBlendFactor	: register( PSREG_SELFILLUMTINT );
#if ( SELFILLUMFRESNEL == 1 )
const float4 g_SelfIllumScaleBiasExpBrightness		: register( PSREG_SELFILLUM_SCALE_BIAS_EXP );
#endif
const float4 g_DiffuseModulation					: register( PSREG_DIFFUSE_MODULATION );
const float4 g_EnvmapTint_ShadowTweaks				: register( PSREG_ENVMAP_TINT__SHADOW_TWEAKS );		// w controls spec mask
const float3 cAmbientCube[6]						: register( PSREG_AMBIENT_CUBE );
const float4 g_EnvMapFresnel						: register( PSREG_ENVMAP_FRESNEL__SELFILLUMMASK );	// x is envmap fresnel ... w is selfillummask control
const float4 g_EyePos_SpecExponent					: register( PSREG_EYEPOS_SPEC_EXPONENT );
const float4 g_FogParams							: register( PSREG_FOG_PARAMS );
const float4 g_FlashlightAttenuationFactors_RimMask	: register( PSREG_FLASHLIGHT_ATTENUATION );			// On non-flashlight pass, x has rim mask control
const float4 g_FlashlightPos_RimBoost				: register( PSREG_FLASHLIGHT_POSITION_RIM_BOOST );
#if FLASHLIGHT
	const float4x4 g_FlashlightWorldToTexture		: register( PSREG_FLASHLIGHT_TO_WORLD_TEXTURE );
#endif
const float4 g_FresnelSpecParams					: register( PSREG_FRESNEL_SPEC_PARAMS );			// xyz are fresnel, w is specular boost
const float4 g_SpecularRimParams					: register( PSREG_SPEC_RIM_PARAMS );				// xyz are specular tint color, w is rim power
PixelShaderLightInfo cLightInfo[3]					: register( PSREG_LIGHT_INFO_ARRAY );				// 2 registers each - 6 registers total (4th light spread across w's)

// TODO: give this a better name.  For now, I don't want to touch shader_constant_register_map.h since I don't want to trigger a recompile of everything...
const float4 g_ShaderControls						: register( PSREG_CONSTANT_27 );					// x is basemap alpgha phong mask, y is 1 - blendtintbybasealpha, z is tint overlay amount, w controls "INVERTPHONGMASK"
#define g_FlashlightPos					g_FlashlightPos_RimBoost.xyz
#define	g_fRimBoost						g_FlashlightPos_RimBoost.w
#define g_FresnelRanges					g_FresnelSpecParams.xyz
#define g_SpecularBoost					g_FresnelSpecParams.w
#define g_SpecularTint					g_SpecularRimParams.xyz
#define g_RimExponent					g_SpecularRimParams.w
#define g_FlashlightAttenuationFactors	g_FlashlightAttenuationFactors_RimMask
const float4 g_EnvmapParallaxOrigin				: register( c48 );
const float4 g_EnvmapParallaxBoxMin				: register( c49 );
const float4 g_EnvmapParallaxBoxMax				: register( c50 );

#define g_RimMaskControl				g_FlashlightAttenuationFactors_RimMask.x
#define g_SelfIllumMaskControl			g_EnvMapFresnel.w
#define g_fBaseMapAlphaPhongMask		g_ShaderControls.x
#define g_fTintReplacementControl		g_ShaderControls.z
#define g_fInvertPhongMask				g_ShaderControls.w


sampler BaseTextureSampler		: register( s0 );	// Base map, selfillum in alpha
sampler SpecularWarpSampler		: register( s1 );	// Specular warp sampler (for iridescence etc)
sampler DiffuseWarpSampler		: register( s2 );	// Lighting warp sampler (1D texture for diffuse lighting modification)
sampler NormalMapSampler		: register( s3 );	// Normal map, specular mask in alpha
sampler ShadowDepthSampler		: register( s4 );	// Flashlight shadow depth map sampler
sampler NormalizeRandRotSampler	: register( s5 );	// Normalization / RandomRotation samplers
sampler FlashlightSampler		: register( s6 );	// Flashlight cookie
sampler SpecExponentSampler		: register( s7 );	// Specular exponent map
sampler EnvmapSampler			: register( s8 );	// Cubic environment map

#if WRINKLEMAP
sampler WrinkleSampler			: register( s9 );	// Compression base
sampler StretchSampler			: register( s10 );	// Expansion base
sampler NormalWrinkleSampler	: register( s11 );	// Compression base
sampler NormalStretchSampler	: register( s12 );	// Expansion base
#endif

#if DETAILTEXTURE
sampler DetailSampler			: register( s13 );	// detail texture
#endif

sampler SelfIllumMaskSampler	: register( s14 );	// selfillummask

#if POM
const float4 g_ParallaxParms					: register( c41 );
const int2 g_ParallaxSamples					: register( c42 );

sampler HeightMapSampler		: register( s9 );

float2 ParallaxOcclusionMap( float2 texCoord, float3 vViewTS, float3 vViewWS, float3 vNormalWS )
{
	float fLength = length( vViewTS );
	float fParallaxLength = sqrt( fLength * fLength - vViewTS.z * vViewTS.z ) / vViewTS.z * g_ParallaxParms.x;
	float2 vMaxOffset = -vViewTS.xy * fParallaxLength;

	int nNumSteps = (int)lerp( g_ParallaxSamples.x, g_ParallaxSamples.y, dot( -vViewWS, vNormalWS ) );
	float fStepSize = 1.0f / (float)nNumSteps;
	float fCurrRayHeight = 1.0f - fStepSize;
	float2 vTexOffsetPerStep = fStepSize * vMaxOffset;

	float dx = ddx( texCoord.x );
	float dy = ddy( texCoord.y );

	float2 vCurrOffset = 0;
	float2 vLastOffset = 0;
	float2 vFinalOffset = 0;
	float fLastRayHeight = 1.0f;
	float fLastSampledHeight = 0.0f;

	int nCurrSample = 0;
	while ( nCurrSample < nNumSteps + 1 )
	{
		float fCurrSampledHeight = tex2Dgrad( HeightMapSampler, texCoord + vCurrOffset, dx, dy ).r;
		if ( fCurrSampledHeight > fCurrRayHeight )
		{
			float fNumerator = fLastSampledHeight - fLastRayHeight;
			float fDenominator = fLastSampledHeight - fCurrSampledHeight + fCurrRayHeight - fLastRayHeight;
			float fRatio = 0.0f;
			if ( fDenominator != 0.0f )
			{
				fRatio = fNumerator / fDenominator;
			}
			vFinalOffset = vLastOffset + fRatio * vTexOffsetPerStep;
			nCurrSample = nNumSteps + 1;
		}
		else
		{
			nCurrSample++;
			vLastOffset = vCurrOffset;
			vCurrOffset += fStepSize * vMaxOffset;
			fLastRayHeight = fCurrRayHeight;
			fCurrRayHeight -= fStepSize;
			fLastSampledHeight = fCurrSampledHeight;
		}
	}
	return texCoord + vFinalOffset;
}
#endif

#if CASCADED_SHADOW_MAPPING
const bool g_bCSMEnabled						: register( b0 );
const float4 g_vCSMTexParams					: register( c66 );
const float4 g_vCSMTexParams2					: register( c67 );
const float4 g_vCSMTexParams3					: register( c68 );
const float4x4 g_matWorldToShadowTexMatrices[4]	: register( c69 );
const float4 g_vCascadeAtlasUVOffsets[4]		: register( c85 );
const float4 g_vCamPosition						: register( c89 );
sampler CSMDepthAtlasSampler					: register( s15 );

float CSMSampleShadowBuffer9Tap( float4 vPos )
{
	float flEpsilon = g_vCSMTexParams.x;

	float4 vOneTaps;
	vOneTaps.x = tex2Dlod( CSMDepthAtlasSampler, vPos + float4(  flEpsilon,  flEpsilon, 0.0f, 0.0f ) ).x;
	vOneTaps.y = tex2Dlod( CSMDepthAtlasSampler, vPos + float4( -flEpsilon,  flEpsilon, 0.0f, 0.0f ) ).x;
	vOneTaps.z = tex2Dlod( CSMDepthAtlasSampler, vPos + float4(  flEpsilon, -flEpsilon, 0.0f, 0.0f ) ).x;
	vOneTaps.w = tex2Dlod( CSMDepthAtlasSampler, vPos + float4( -flEpsilon, -flEpsilon, 0.0f, 0.0f ) ).x;
	float flOneTaps = dot( vOneTaps, float4( 1.0f / 16.0f, 1.0f / 16.0f, 1.0f / 16.0f, 1.0f / 16.0f ) );

	float4 vTwoTaps;
	vTwoTaps.x = tex2Dlod( CSMDepthAtlasSampler, vPos + float4(  flEpsilon, 0.0f, 0.0f, 0.0f ) ).x;
	vTwoTaps.y = tex2Dlod( CSMDepthAtlasSampler, vPos + float4( -flEpsilon, 0.0f, 0.0f, 0.0f ) ).x;
	vTwoTaps.z = tex2Dlod( CSMDepthAtlasSampler, vPos + float4( 0.0f, -flEpsilon, 0.0f, 0.0f ) ).x;
	vTwoTaps.w = tex2Dlod( CSMDepthAtlasSampler, vPos + float4( 0.0f,  flEpsilon, 0.0f, 0.0f ) ).x;
	float flTwoTaps = dot( vTwoTaps, float4( 2.0f / 16.0f, 2.0f / 16.0f, 2.0f / 16.0f, 2.0f / 16.0f ) );

	float flCenterTap = tex2Dlod( CSMDepthAtlasSampler, vPos ).x * ( 4.0f / 16.0f );

	return flOneTaps + flTwoTaps + flCenterTap;
}

float CSMComputeShadowStatic( float3 vPos )
{
	float4 vPosCSM = mul( float4( vPos, 1.0f ), g_matWorldToShadowTexMatrices[1] );
	float flZ = mul( float4( vPos, 1.0f ), g_matWorldToShadowTexMatrices[0] ).z;

	float2 vUV = vPosCSM.xy * 1.04166663f - 0.020833334f;
	if ( dot( saturate( vUV ) - vUV, float2( 1.0f, 1.0f ) ) != 0.0f )
		return 1.0f;

	float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( saturate( vPosCSM.xy ), flZ, 0.0f ) ).x;

	float3 vDelta = vPos - g_vCamPosition.xyz;
	float flFade = saturate( dot( vDelta, vDelta ) * g_vCSMTexParams3.y + g_vCSMTexParams3.x );
	return lerp( flShadow, 1.0f, flFade );
}

float CSMComputeShadowCascaded( float3 vPos )
{
	float4 vPosWorld = float4( vPos, 1.0f );

	float3 vCascade = float3( mul( vPosWorld, g_matWorldToShadowTexMatrices[0] ).xy, 0.0f );
	if ( dot( saturate( vCascade.xy ) - vCascade.xy, float2( 1.0f, 1.0f ) ) != 0.0f )
	{
		vCascade = float3( mul( vPosWorld, g_matWorldToShadowTexMatrices[1] ).xy, 1.0f );
		if ( dot( saturate( vCascade.xy ) - vCascade.xy, float2( 1.0f, 1.0f ) ) != 0.0f )
			vCascade = float3( mul( vPosWorld, g_matWorldToShadowTexMatrices[2] ).xy, 2.0f );
	}

	int nCascade = vCascade.z;
	float flZ = mul( vPosWorld, g_matWorldToShadowTexMatrices[0] ).z;

	float2 vEdge = saturate( ( abs( vCascade.xy - 0.5f ) - g_vCSMTexParams2.z ) * g_vCSMTexParams2.w );
	float flBlend = ( 1.0f - vEdge.x ) * ( 1.0f - vEdge.y );

	float4 vSamplePos = float4( saturate( vCascade.xy ) * g_vCascadeAtlasUVOffsets[nCascade].zw + g_vCascadeAtlasUVOffsets[nCascade].xy, flZ, 0.0f );
	float flShadow = CSMSampleShadowBuffer9Tap( vSamplePos );

	if ( flBlend < 1.0f )
	{
		int nNext = nCascade + 1;
		float2 vUVNext = saturate( mul( vPosWorld, g_matWorldToShadowTexMatrices[nNext] ).xy );
		vSamplePos.xy = vUVNext * g_vCascadeAtlasUVOffsets[nNext].zw + g_vCascadeAtlasUVOffsets[nNext].xy;
		float flShadowNext = CSMSampleShadowBuffer9Tap( vSamplePos );
		if ( nCascade >= 2 )
			flShadowNext = 1.0f;
		flShadow = lerp( flShadowNext, flShadow, flBlend );
	}

	float3 vDelta = vPos - g_vCamPosition.xyz;
	float flFade = saturate( dot( vDelta, vDelta ) * g_vCSMTexParams3.y + g_vCSMTexParams3.x );
	return lerp( flShadow, 1.0f, flFade );
}

float3 PixelShaderDoLightingCSM( const float3 worldPos, const float3 worldNormal,
				   const float3 staticLightingColor, const bool bStaticLight,
				   const bool bAmbientLight, const float4 lightAtten, const float3 cAmbientCube[6],
				   in sampler NormalizeSampler, const int nNumLights, PixelShaderLightInfo cLightInfo[3],
				   const bool bHalfLambert, const bool bDoAmbientOcclusion, const float fAmbientOcclusion,
				   const bool bDoLightingWarp, in sampler lightWarpSampler, const float flShadow )
{
	float3 linearColor = 0.0f;

	if ( bStaticLight )
	{
		// The static lighting comes in in gamma space and has also been premultiplied by $cOOOverbright
		// need to get it into
		// linear space so that we can do adds.
		linearColor += GammaToLinear( staticLightingColor * cOverbright );
	}

	if ( bAmbientLight )
	{
		float3 ambient = AmbientLight( worldNormal, cAmbientCube );

		if ( bDoAmbientOcclusion )
			ambient *= fAmbientOcclusion * fAmbientOcclusion;	// Note squaring...

		linearColor += ambient;
	}

	if ( nNumLights > 0 )
	{
		linearColor += PixelShaderDoGeneralDiffuseLight( lightAtten.x, worldPos, worldNormal, NormalizeSampler,
														 cLightInfo[0].pos, cLightInfo[0].color, bHalfLambert,
														 bDoAmbientOcclusion, fAmbientOcclusion,
														 bDoLightingWarp, lightWarpSampler ) * flShadow;
		if ( nNumLights > 1 )
		{
			linearColor += PixelShaderDoGeneralDiffuseLight( lightAtten.y, worldPos, worldNormal, NormalizeSampler,
															 cLightInfo[1].pos, cLightInfo[1].color, bHalfLambert,
															 bDoAmbientOcclusion, fAmbientOcclusion,
															 bDoLightingWarp, lightWarpSampler );
			if ( nNumLights > 2 )
			{
				linearColor += PixelShaderDoGeneralDiffuseLight( lightAtten.z, worldPos, worldNormal, NormalizeSampler,
																 cLightInfo[2].pos, cLightInfo[2].color, bHalfLambert,
																 bDoAmbientOcclusion, fAmbientOcclusion,
																 bDoLightingWarp, lightWarpSampler );
				if ( nNumLights > 3 )
				{
					// Unpack the 4th light's data from tight constant packing
					float3 vLight3Color = float3( cLightInfo[0].color.w, cLightInfo[0].pos.w, cLightInfo[1].color.w );
					float3 vLight3Pos = float3( cLightInfo[1].pos.w, cLightInfo[2].color.w, cLightInfo[2].pos.w );
					linearColor += PixelShaderDoGeneralDiffuseLight( lightAtten.w, worldPos, worldNormal, NormalizeSampler,
																	 vLight3Pos, vLight3Color, bHalfLambert,
																	 bDoAmbientOcclusion, fAmbientOcclusion,
																	 bDoLightingWarp, lightWarpSampler );
				}
			}
		}
	}

	return linearColor;
}
void PixelShaderDoSpecularLightingCSM( const float3 worldPos, const float3 worldNormal, const float fSpecularExponent, const float3 vEyeDir,
									const float4 lightAtten, const int nNumLights, PixelShaderLightInfo cLightInfo[3],
									const bool bDoAmbientOcclusion, const float fAmbientOcclusion,
									const bool bDoSpecularWarp, in sampler specularWarpSampler, float fFresnel,
									const bool bDoRimLighting, const float fRimExponent, const float flShadow,
									out float3 specularLighting, out float3 rimLighting )
{
	specularLighting = rimLighting = float3( 0.0f, 0.0f, 0.0f );
	float3 localSpecularTerm, localRimTerm;

	if ( nNumLights > 0 )
	{
		PixelShaderDoSpecularLight( worldPos, worldNormal, fSpecularExponent, vEyeDir,
									lightAtten.x, PixelShaderGetLightColor( cLightInfo, 0 ),
									PixelShaderGetLightVector( worldPos, cLightInfo, 0 ),
									bDoAmbientOcclusion, fAmbientOcclusion,
									bDoSpecularWarp, specularWarpSampler, fFresnel,
									bDoRimLighting, fRimExponent,
									localSpecularTerm, localRimTerm );
		specularLighting += localSpecularTerm * flShadow;
		rimLighting += localRimTerm * flShadow;
	}

	if ( nNumLights > 1 )
	{
		PixelShaderDoSpecularLight( worldPos, worldNormal, fSpecularExponent, vEyeDir,
									lightAtten.y, PixelShaderGetLightColor( cLightInfo, 1 ),
									PixelShaderGetLightVector( worldPos, cLightInfo, 1 ),
									bDoAmbientOcclusion, fAmbientOcclusion,
									bDoSpecularWarp, specularWarpSampler, fFresnel,
									bDoRimLighting, fRimExponent,
									localSpecularTerm, localRimTerm );
		specularLighting += localSpecularTerm;
		rimLighting += localRimTerm;
	}

	if ( nNumLights > 2 )
	{
		PixelShaderDoSpecularLight( worldPos, worldNormal, fSpecularExponent, vEyeDir,
									lightAtten.z, PixelShaderGetLightColor( cLightInfo, 2 ),
									PixelShaderGetLightVector( worldPos, cLightInfo, 2 ),
									bDoAmbientOcclusion, fAmbientOcclusion,
									bDoSpecularWarp, specularWarpSampler, fFresnel,
									bDoRimLighting, fRimExponent,
									localSpecularTerm, localRimTerm );
		specularLighting += localSpecularTerm;
		rimLighting += localRimTerm;
	}

	if ( nNumLights > 3 )
	{
		PixelShaderDoSpecularLight( worldPos, worldNormal, fSpecularExponent, vEyeDir,
									lightAtten.w, PixelShaderGetLightColor( cLightInfo, 3 ),
									PixelShaderGetLightVector( worldPos, cLightInfo, 3 ),
									bDoAmbientOcclusion, fAmbientOcclusion,
									bDoSpecularWarp, specularWarpSampler, fFresnel,
									bDoRimLighting, fRimExponent,
									localSpecularTerm, localRimTerm );
		specularLighting += localSpecularTerm;
		rimLighting += localRimTerm;
	}
}

#endif

struct PS_INPUT
{
	float4 baseTexCoordDetailTexCoord							: TEXCOORD0; // xy=base zw=detail
	float3 lightAtten											: TEXCOORD1; // Scalar light attenuation factors for FOUR lights
	float3 worldVertToEyeVectorXYZ_tangentSpaceVertToEyeVectorZ	: TEXCOORD2;
	float3x3 tangentSpaceTranspose								: TEXCOORD3;
	//	     second row											: TEXCOORD4;
	//	     third row											: TEXCOORD5;
	float4 worldPos_atten3										: TEXCOORD6;
	float4 projPos_fWrinkleWeight								: TEXCOORD7;
#if CSM_DEFERRED
	float2 vPos													: VPOS;
#endif
};



float4 main( PS_INPUT i ) : COLOR
{
	bool bWrinkleMap = WRINKLEMAP ? true : false;
	bool bDoDiffuseWarp = LIGHTWARPTEXTURE ? true : false;
	bool bDoSpecularWarp = PHONGWARPTEXTURE ? true : false;
	bool bDoAmbientOcclusion = false;
	bool bFlashlight = (FLASHLIGHT!=0) ? true : false;
	bool bSelfIllum = SELFILLUM ? true : false;
	bool bDoRimLighting = RIMLIGHT ? true : false;
	bool bCubemap = CUBEMAP ? true : false;
	bool bBlendTintByBaseAlpha = BLENDTINTBYBASEALPHA ? true : false;
	int nNumLights = NUM_LIGHTS;

	// Unpacking for convenience
	float fWrinkleWeight = i.projPos_fWrinkleWeight.w;
	float3 vProjPos = i.projPos_fWrinkleWeight.xyz;
	float3 vWorldPos = i.worldPos_atten3.xyz;
	float  atten3 = i.worldPos_atten3.w;

	float4 vLightAtten = float4( i.lightAtten, atten3 );

	float2 vBaseUV = i.baseTexCoordDetailTexCoord.xy;
#if POM
	{
		float3 vViewWS = normalize( vWorldPos - g_EyePos_SpecExponent.xyz );
		float3 vNormalWS = normalize( i.tangentSpaceTranspose[2] );
		float3 vViewTS = mul( i.tangentSpaceTranspose, vViewWS );
		vBaseUV = ParallaxOcclusionMap( vBaseUV, vViewTS, vViewWS, vNormalWS );
	}
#endif

#if WRINKLEMAP
	float flWrinkleAmount = saturate( -fWrinkleWeight );					// One of these two is zero
	float flStretchAmount = saturate(  fWrinkleWeight );					// while the other is in the 0..1 range

	float flTextureAmount = 1.0f - flWrinkleAmount - flStretchAmount;		// These should sum to one
#endif

	float4 baseColor = tex2D( BaseTextureSampler, vBaseUV );
#if WRINKLEMAP
	float4 wrinkleColor = tex2D( WrinkleSampler, vBaseUV );
	float4 stretchColor = tex2D( StretchSampler, vBaseUV );

	// Apply wrinkle blend to only RGB.  Alpha comes from the base texture
	baseColor.rgb = flTextureAmount * baseColor + flWrinkleAmount * wrinkleColor +  flStretchAmount * stretchColor;
#endif

#if DETAILTEXTURE
	float4 detailColor = tex2D( DetailSampler, i.baseTexCoordDetailTexCoord.zw );
	baseColor = TextureCombine( baseColor, detailColor, DETAIL_BLEND_MODE, g_SelfIllumTint_and_DetailBlendFactor.w );
#endif

	float fogFactor = CalcPixelFogFactor( PIXELFOGTYPE, g_FogParams, g_EyePos_SpecExponent.z, vWorldPos.z, vProjPos.z );

	float3 vEyeDir = normalize(i.worldVertToEyeVectorXYZ_tangentSpaceVertToEyeVectorZ.xyz);
	float3 vRimAmbientCubeColor = PixelShaderAmbientLight(vEyeDir, cAmbientCube);

	float3 worldSpaceNormal, tangentSpaceNormal;
	float fSpecMask = 1.0f;
	float4 normalTexel = tex2D( NormalMapSampler, vBaseUV );

#if WRINKLEMAP
	float4 wrinkleNormal = tex2D( NormalWrinkleSampler,	vBaseUV );
	float4 stretchNormal = tex2D( NormalStretchSampler,	vBaseUV );
	normalTexel = flTextureAmount * normalTexel + flWrinkleAmount * wrinkleNormal + flStretchAmount * stretchNormal;
#endif

#if (FASTPATH_NOBUMP == 0 )
	tangentSpaceNormal = lerp( 2.0f * normalTexel.xyz - 1.0f, float3(0, 0, 1), g_fBaseMapAlphaPhongMask );
	fSpecMask = lerp( normalTexel.a, baseColor.a, g_fBaseMapAlphaPhongMask );
#else
	tangentSpaceNormal = float3(0, 0, 1);
	fSpecMask = baseColor.a;
#endif

	// We need a normal if we're doing any lighting
	worldSpaceNormal = normalize( mul( tangentSpaceNormal, i.tangentSpaceTranspose ) );

	float fFresnelRanges = Fresnel( worldSpaceNormal, vEyeDir, g_FresnelRanges );
	float fRimFresnel = Fresnel4( worldSpaceNormal, vEyeDir );

	// Break down reflect so that we can share dot(worldSpaceNormal,vEyeDir) with fresnel terms
	float3 vReflect = 2 * worldSpaceNormal * dot(worldSpaceNormal, vEyeDir) - vEyeDir;

#if CASCADED_SHADOW_MAPPING
	float flCSMShadow = 1.0f;
	if ( g_bCSMEnabled )
	{
#if CSM_DEFERRED
		flCSMShadow = tex2Dlod( CSMDepthAtlasSampler, float4( i.vPos.xy, 0.0f, 0.0f ) ).x;
#elif CSM_MODE == 0
		flCSMShadow = CSMComputeShadowStatic( vWorldPos );
#else
		flCSMShadow = CSMComputeShadowCascaded( vWorldPos );
#endif
	}
#endif

	float3 diffuseLighting = float3( 1.0f, 1.0f, 1.0f );
	float3 envMapColor = float3( 0.0f, 0.0f, 0.0f );
	if( !bFlashlight )
	{
#if CASCADED_SHADOW_MAPPING
		diffuseLighting = PixelShaderDoLightingCSM( vWorldPos, worldSpaceNormal,
			float3( 0.0f, 0.0f, 0.0f ), false, true, vLightAtten,
			cAmbientCube, NormalizeRandRotSampler, nNumLights, cLightInfo, true,
			false, 1.0f,
			bDoDiffuseWarp, DiffuseWarpSampler, flCSMShadow );
#else
		// Summation of diffuse illumination from all local lights
		diffuseLighting = PixelShaderDoLighting( vWorldPos, worldSpaceNormal,
			float3( 0.0f, 0.0f, 0.0f ), false, true, vLightAtten,
			cAmbientCube, NormalizeRandRotSampler, nNumLights, cLightInfo, true,

			// These parameters aren't passed by generic shaders:
			false, 1.0f,
			bDoDiffuseWarp, DiffuseWarpSampler );
#endif

		if( bCubemap )
		{
			// Mask is either normal map alpha or base map alpha
#if ( SELFILLUMFRESNEL == 1 ) // This is to match the 2.0 version of vertexlitgeneric
			float fEnvMapMask = lerp( baseColor.a, g_fInvertPhongMask, g_EnvmapTint_ShadowTweaks.w );
#else
			float fEnvMapMask = lerp( baseColor.a, fSpecMask, g_EnvmapTint_ShadowTweaks.w );
#endif

			float3 vPositionWS = clamp( vWorldPos, g_EnvmapParallaxBoxMin.xyz, g_EnvmapParallaxBoxMax.xyz );
			float3 vFirstPlane = ( g_EnvmapParallaxBoxMin.xyz - vPositionWS ) / vReflect;
			float3 vSecondPlane = ( g_EnvmapParallaxBoxMax.xyz - vPositionWS ) / vReflect;
			float3 vFurthestPlane = max( vFirstPlane, vSecondPlane );
			float flDistance = min( vFurthestPlane.x, min( vFurthestPlane.y, vFurthestPlane.z ) );
			vReflect = vPositionWS + vReflect * flDistance - g_EnvmapParallaxOrigin.xyz;

			envMapColor = (ENV_MAP_SCALE *
							lerp(1, fFresnelRanges, g_EnvMapFresnel.x) *
							lerp(fEnvMapMask, 1-fEnvMapMask, g_fInvertPhongMask)) *
							texCUBE( EnvmapSampler, vReflect ) *
							g_EnvmapTint_ShadowTweaks.xyz;
		}
	}
	
	float3 specularLighting = float3( 0.0f, 0.0f, 0.0f );
	float3 rimLighting = float3( 0.0f, 0.0f, 0.0f );

	float3 vSpecularTint = 1;
	float fRimMask = 0;
	float fSpecExp = 1;

#if ( FASTPATH_NOBUMP == 0 )
	float4 vSpecExpMap = tex2D( SpecExponentSampler, vBaseUV );
	
	if ( !bFlashlight )
	{
		fRimMask = lerp( 1.0f, vSpecExpMap.a, g_RimMaskControl );						// Select rim mask
	}

	// If the exponent passed in as a constant is zero, use the value from the map as the exponent
#if defined( _X360 )
	[flatten]
#endif
	
#if ( PHONG_USE_EXPONENT_FACTOR )
	fSpecExp = ( 1.0f + g_EyePos_SpecExponent.w * vSpecExpMap.r );
#else
	fSpecExp = (g_EyePos_SpecExponent.w >= 0.0) ? g_EyePos_SpecExponent.w : (1.0f + 149.0f * vSpecExpMap.r);
#endif

	// If constant tint is negative, tint with albedo, based upon scalar tint map
#if defined( _X360 )
	[flatten]
#endif
	vSpecularTint = lerp( float3(1.0f, 1.0f, 1.0f), baseColor.rgb, vSpecExpMap.g );
	vSpecularTint = (g_SpecularTint.r >= 0.0) ? g_SpecularTint.rgb : vSpecularTint;
		
#else
	fSpecExp = max(g_EyePos_SpecExponent.w, 0);
#endif

	float3 albedo = baseColor.rgb;

	if ( !bFlashlight )
	{
#if CASCADED_SHADOW_MAPPING
		PixelShaderDoSpecularLightingCSM( vWorldPos, worldSpaceNormal,
			fSpecExp, vEyeDir, vLightAtten,
			nNumLights, cLightInfo, false, 1.0f, bDoSpecularWarp,
			SpecularWarpSampler, fFresnelRanges, bDoRimLighting, g_RimExponent, flCSMShadow,
			specularLighting, rimLighting );
#else
		// Summation of specular from all local lights besides the flashlight
		PixelShaderDoSpecularLighting( vWorldPos, worldSpaceNormal,
			fSpecExp, vEyeDir, vLightAtten,
			nNumLights, cLightInfo, false, 1.0f, bDoSpecularWarp,
			SpecularWarpSampler, fFresnelRanges, bDoRimLighting, g_RimExponent,

			// Outputs
			specularLighting, rimLighting );
#endif
	}
	else
	{
		#if FLASHLIGHT
			float4 flashlightSpacePosition = mul( float4( vWorldPos, 1.0f ), g_FlashlightWorldToTexture );

			DoSpecularFlashlight( g_FlashlightPos, vWorldPos, flashlightSpacePosition, worldSpaceNormal, 
				g_FlashlightAttenuationFactors.xyz, g_FlashlightAttenuationFactors.w,
				FlashlightSampler, ShadowDepthSampler, NormalizeRandRotSampler, FLASHLIGHTDEPTHFILTERMODE, FLASHLIGHTSHADOWS, true, vProjPos.xy / vProjPos.z,
				fSpecExp, vEyeDir, bDoSpecularWarp, SpecularWarpSampler, fFresnelRanges, g_EnvmapTint_ShadowTweaks,

				// These two values are output
				diffuseLighting, specularLighting );
		#endif
	}

	// If we didn't already apply Fresnel to specular warp, modulate the specular
	if ( !bDoSpecularWarp )
		fSpecMask *= fFresnelRanges;

	// Modulate with spec mask, boost and tint
	specularLighting *= fSpecMask * g_SpecularBoost;

	if (bBlendTintByBaseAlpha)
	{
		float3 tintedColor = albedo * g_DiffuseModulation.rgb;
		tintedColor = lerp(tintedColor, g_DiffuseModulation.rgb, g_fTintReplacementControl);
		albedo = lerp(albedo, tintedColor, baseColor.a);
	}
	else
	{
		albedo = albedo * g_DiffuseModulation.rgb;
	}


	float3 diffuseComponent = albedo * diffuseLighting;
	if ( bSelfIllum && !bFlashlight )
	{
#if ( SELFILLUMFRESNEL == 1 ) // To free up the constant register...see top of file
		// This will apply a Fresnel term based on the vertex normal (not the per-pixel normal!) to help fake and internal glow look
		float3 vVertexNormal = normalize( float3( i.tangentSpaceTranspose[0].z, i.tangentSpaceTranspose[1].z, i.tangentSpaceTranspose[2].z ) );
		float flSelfIllumFresnel = ( pow( saturate( dot( vVertexNormal.xyz, vEyeDir.xyz ) ), g_SelfIllumScaleBiasExpBrightness.z ) * g_SelfIllumScaleBiasExpBrightness.x ) + g_SelfIllumScaleBiasExpBrightness.y;
		diffuseComponent = lerp( diffuseComponent, g_SelfIllumTint_and_DetailBlendFactor.rgb * albedo * g_SelfIllumScaleBiasExpBrightness.w, baseColor.a * saturate( flSelfIllumFresnel ) );
#else
		float3 vSelfIllumMask = tex2D( SelfIllumMaskSampler, vBaseUV );
		vSelfIllumMask = lerp( baseColor.aaa, vSelfIllumMask, g_SelfIllumMaskControl );
		diffuseComponent = lerp( diffuseComponent, g_SelfIllumTint_and_DetailBlendFactor.rgb * albedo, vSelfIllumMask );
#endif

		diffuseComponent = max( 0.0f, diffuseComponent );
	}

#if DETAILTEXTURE
	diffuseComponent = TextureCombinePostLighting( diffuseComponent, detailColor, 
		DETAIL_BLEND_MODE, g_SelfIllumTint_and_DetailBlendFactor.w );
#endif

	if ( bDoRimLighting && !bFlashlight )
	{
		float fRimMultiply = fRimMask * fRimFresnel; // both unit range: [0, 1]
		
		// Add in rim light modulated with tint, mask and traditional Fresnel (not using Fresnel ranges)
		rimLighting *= fRimMultiply;

		// Fold rim lighting into specular term by using the max so that we don't really add light twice...
		specularLighting = max( specularLighting, rimLighting );

		// Add in view-ray lookup from ambient cube
		specularLighting += (vRimAmbientCubeColor * g_fRimBoost) * saturate(fRimMultiply * worldSpaceNormal.z);
	}

	float3 result = specularLighting*vSpecularTint + envMapColor + diffuseComponent;

#if WRITEWATERFOGTODESTALPHA && ( PIXELFOGTYPE == PIXEL_FOG_TYPE_HEIGHT )
	float alpha = fogFactor;
#else
	float alpha = g_DiffuseModulation.a;
	if ( !bSelfIllum && !bBlendTintByBaseAlpha )
	{
		alpha = lerp( baseColor.a * alpha, alpha, g_fBaseMapAlphaPhongMask );
	}
#endif

	bool bWriteDepthToAlpha = ( WRITE_DEPTH_TO_DESTALPHA != 0 ) && ( WRITEWATERFOGTODESTALPHA == 0 );

	//FIXME: need to take dowaterfog into consideration
	return FinalOutput( float4( result, alpha ), fogFactor, PIXELFOGTYPE, TONEMAP_SCALE_LINEAR, bWriteDepthToAlpha, vProjPos.z );
}
