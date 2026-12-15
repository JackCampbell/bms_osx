#include "common_ps_fxc.h"
#include "common_lightmappedgeneric_fxc.h"

#define DETAILTEXTURE ( DETAIL_BLEND_MODE != 12 )

static const float3 g_vBumpBasis[3] = {
	float3( 0.81649661064147949f, 0.0f, OO_SQRT_3 ),
	float3( -0.40824830532073975f, 0.70710676908493042f, OO_SQRT_3 ),
	float3( -0.40824830532073975f, -0.70710676908493042f, OO_SQRT_3 )
};

#if ( FASTPATH == 1 ) || SEAMLESS
#	if FASTPATHENVMAPCONTRAST == 0
static const float g_EnvmapContrast = 0.0f;
#	else
static const float g_EnvmapContrast = 1.0f;
#	endif
static const float g_EnvmapSaturation = 1.0f;
static const float g_FresnelReflection = 1.0f;
static const float g_OneMinusFresnelReflection = 0.0f;
#else
const float g_EnvmapContrast				: register( c9 );
const float g_EnvmapSaturation				: register( c10 );
const float4 g_FresnelReflectionReg			: register( c11 );
#define g_FresnelReflection g_FresnelReflectionReg.a
#define g_OneMinusFresnelReflection g_FresnelReflectionReg.b
#endif

const float4 g_uvScales23					: register( c0 );
const float4 g_BlendStartEnd4_uvScales4		: register( c1 );
const float4 g_LumStartEnd12				: register( c2 );
const float4 g_LumStartEnd34				: register( c3 );
const float4 g_LumBlends					: register( c4 );
const float4 g_BlendStartEnd23				: register( c5 );
const float4 g_EnvmapTint					: register( c6 );
const float4 g_DetailTint					: register( c7 );
const float4 g_DetailBlendFactors			: register( c8 );
const float4 g_MossRefDirection				: register( c12 );
const float4 g_MossParams					: register( c13 );
const float4 g_SpecularColorGloss			: register( c14 );
const float4 g_EyePos						: register( c15 );
const float4 g_FogParams					: register( c16 );
const float4 g_TintValuesTimesLightmapScale	: register( c17 );
const float4 g_CamParams					: register( c18 );
const float4 g_EnvmapParallaxOrigin			: register( c48 );
const float4 g_EnvmapParallaxBoxMin			: register( c49 );
const float4 g_EnvmapParallaxBoxMax			: register( c50 );
const float4 g_vCSMLightColor				: register( c64 );

sampler BaseTextureSampler		: register( s0 );
sampler BaseTextureSampler2		: register( s1 );
sampler BaseTextureSampler3		: register( s2 );
sampler BaseTextureSampler4		: register( s3 );
sampler LightmapSampler			: register( s4 );
#if USE_FAST_NORMALS
sampler GBufferNormal			: register( s5 );
#elif BUMPMAP
sampler BumpmapSampler			: register( s5 );
#endif
#if BUMPMAP_COUNT >= 2
sampler normalMap2				: register( s6 );
#endif
#if BUMPMAP_COUNT >= 3
sampler normalMap3				: register( s7 );
#endif
#if BUMPMAP_COUNT >= 4
sampler normalMap4				: register( s8 );
#endif
sampler EnvmapSampler			: register( s9 );
sampler LightBufferDiff			: register( s10 );
sampler LightBufferSpec			: register( s11 );
#if DETAILTEXTURE
sampler DetailSampler			: register( s12 );
#endif
#if NEW_SPECMAP == 2
sampler specMapSampler			: register( s13 );
#endif
#if MOSS
sampler mossSampler				: register( s14 );
#endif
sampler CSMDepthAtlasSampler	: register( s15 );

struct PS_INPUT
{
	float4 baseTexCoord_projPosW			: TEXCOORD0;
	centroid float4 lightmapTexCoord1And2	: TEXCOORD1;
	centroid float2 lightmapTexCoord3		: TEXCOORD2;
	float4 worldPos_projPosZ				: TEXCOORD3;
	float3x3 tangentSpaceTranspose			: TEXCOORD4;
	float4 vertexColor						: COLOR0;
	float4 vertexBlend						: COLOR1;
	float2 vPos								: VPOS;
};

#if SEAMLESS
float4 SeamlessSample( sampler s, float3 vCoords, float3 vWeights, float2 vScale )
{
	return vWeights.x * tex2D( s, vCoords.yz * float2( 1, -1 ) * vScale ) +
		   vWeights.y * tex2D( s, vCoords.xz * float2( 1, -1 ) * vScale ) +
		   vWeights.z * tex2D( s, vCoords.xy * float2( 1, -1 ) * vScale );
}
#endif

float4 main( PS_INPUT i ) : COLOR
{
#if CUBEMAP
	float3 worldVertToEyeVector = g_EyePos.xyz - i.worldPos_projPosZ.xyz;
#endif
	float2 vBaseTexCoord = i.baseTexCoord_projPosW.xy;
	float3 vLumCoefficients = float3( 0.2125f, 0.7154f, 0.0721f );
	float2 vScreenUV = i.vPos.xy * g_CamParams.xy + g_CamParams.wz;

#if SEAMLESS
	float3 vSeamlessCoord = i.baseTexCoord_projPosW.xyz;
	float2 vCoordYZ = vSeamlessCoord.yz * float2( 1, -1 );
	float4 vBase1 = i.vertexColor.x * tex2D( BaseTextureSampler, vCoordYZ );
	float4 vBase2 = i.vertexColor.x * tex2D( BaseTextureSampler2, vCoordYZ * g_uvScales23.xy );
	float4 vBase3 = i.vertexColor.x * tex2D( BaseTextureSampler3, vCoordYZ * g_uvScales23.zw );
	float4 vBase4 = i.vertexColor.x * tex2D( BaseTextureSampler4, vCoordYZ * g_BlendStartEnd4_uvScales4.zw );
#if BUMPMAP && !USE_FAST_NORMALS
	float4 vNormal = i.vertexColor.x * tex2D( BumpmapSampler, vCoordYZ );
#if BUMPMAP_COUNT >= 2
	float4 vNormal2 = i.vertexColor.x * tex2D( normalMap2, vCoordYZ * g_uvScales23.xy );
#endif
#if BUMPMAP_COUNT >= 3
	float4 vNormal3 = i.vertexColor.x * tex2D( normalMap3, vCoordYZ * g_uvScales23.zw );
#endif
#if BUMPMAP_COUNT >= 4
	float4 vNormal4 = i.vertexColor.x * tex2D( normalMap4, vCoordYZ * g_BlendStartEnd4_uvScales4.zw );
#endif
#endif
	float2 vCoordXZ = vSeamlessCoord.xz * float2( 1, -1 );
	vBase1 += i.vertexColor.y * tex2D( BaseTextureSampler, vCoordXZ );
	vBase2 += i.vertexColor.y * tex2D( BaseTextureSampler2, vCoordXZ * g_uvScales23.xy );
	vBase3 += i.vertexColor.y * tex2D( BaseTextureSampler3, vCoordXZ * g_uvScales23.zw );
	vBase4 += i.vertexColor.y * tex2D( BaseTextureSampler4, vCoordXZ * g_BlendStartEnd4_uvScales4.zw );
#if BUMPMAP && !USE_FAST_NORMALS
	vNormal += i.vertexColor.y * tex2D( BumpmapSampler, vCoordXZ );
#if BUMPMAP_COUNT >= 2
	vNormal2 += i.vertexColor.y * tex2D( normalMap2, vCoordXZ * g_uvScales23.xy );
#endif
#if BUMPMAP_COUNT >= 3
	vNormal3 += i.vertexColor.y * tex2D( normalMap3, vCoordXZ * g_uvScales23.zw );
#endif
#if BUMPMAP_COUNT >= 4
	vNormal4 += i.vertexColor.y * tex2D( normalMap4, vCoordXZ * g_BlendStartEnd4_uvScales4.zw );
#endif
#endif
	float2 vCoordXY = vSeamlessCoord.xy * float2( 1, -1 );
	vBase1 += i.vertexColor.z * tex2D( BaseTextureSampler, vCoordXY );
	vBase2 += i.vertexColor.z * tex2D( BaseTextureSampler2, vCoordXY * g_uvScales23.xy );
	vBase3 += i.vertexColor.z * tex2D( BaseTextureSampler3, vCoordXY * g_uvScales23.zw );
	vBase4 += i.vertexColor.z * tex2D( BaseTextureSampler4, vCoordXY * g_BlendStartEnd4_uvScales4.zw );
#if BUMPMAP && !USE_FAST_NORMALS
	vNormal += i.vertexColor.z * tex2D( BumpmapSampler, vCoordXY );
#if BUMPMAP_COUNT >= 2
	vNormal2 += i.vertexColor.z * tex2D( normalMap2, vCoordXY * g_uvScales23.xy );
#endif
#if BUMPMAP_COUNT >= 3
	vNormal3 += i.vertexColor.z * tex2D( normalMap3, vCoordXY * g_uvScales23.zw );
#endif
#if BUMPMAP_COUNT >= 4
	vNormal4 += i.vertexColor.z * tex2D( normalMap4, vCoordXY * g_BlendStartEnd4_uvScales4.zw );
#endif
#endif
#else
	float4 vBase1 = tex2D( BaseTextureSampler, vBaseTexCoord );
	float4 vBase2 = tex2D( BaseTextureSampler2, vBaseTexCoord * g_uvScales23.xy );
	float4 vBase3 = tex2D( BaseTextureSampler3, vBaseTexCoord * g_uvScales23.zw );
	float4 vBase4 = tex2D( BaseTextureSampler4, vBaseTexCoord * g_BlendStartEnd4_uvScales4.zw );
#endif
#if SHADER_SPECIAL_MODE
	return float4( vBase1.rgb * 0.625f + vBase2.rgb * 0.125f + vBase3.rgb * 0.125f + vBase4.rgb * 0.125f, 1.0f );
#endif
#if USE_FAST_NORMALS
#if LIGHTBUFFER_QUALITY == 2
	float3 vGBufferNormal = normalize( tex2D( GBufferNormal, vScreenUV ).xyz * 2.0f - 1.0f );
#else
	float3 vGBufferNormal;
	{
		float2 vEncoded = saturate( tex2D( GBufferNormal, vScreenUV ).xy ) * 2.0f - 1.0f;
		float3 vPole = float3( 0.0f, 0.0f, vEncoded.y >= 0.0f ? 1.0f : -1.0f );
		float flSinTheta = sqrt( 1.0f - vEncoded.y * vEncoded.y );
		float flSinPhi, flCosPhi;
		sincos( vEncoded.x * 3.1415927f, flSinPhi, flCosPhi );
		float3 vWorldNormal = float3( flCosPhi * flSinTheta, flSinPhi * flSinTheta, vEncoded.y );
		if ( vEncoded.y * vEncoded.y > 0.999938965f )
		{
			vWorldNormal = vPole;
		}
		vGBufferNormal = normalize( vWorldNormal );
	}
#endif
#endif
#if BUMPMAP && !USE_FAST_NORMALS
#if !SEAMLESS
	float4 vNormal = tex2D( BumpmapSampler, vBaseTexCoord );
#if BUMPMAP_COUNT >= 2
	float4 vNormal2 = tex2D( normalMap2, vBaseTexCoord * g_uvScales23.xy );
#endif
#if BUMPMAP_COUNT >= 3
	float4 vNormal3 = tex2D( normalMap3, vBaseTexCoord * g_uvScales23.zw );
#endif
#if BUMPMAP_COUNT >= 4
	float4 vNormal4 = tex2D( normalMap4, vBaseTexCoord * g_BlendStartEnd4_uvScales4.zw );
#endif
#endif
#if ( BUMPMAP == 1 )
	vNormal.xyz = vNormal.xyz * 2.0f - 1.0f;
#endif
#if ( BUMPMAP_COUNT >= 2 ) && ( BUMPMAP == 1 )
	vNormal2.xyz = vNormal2.xyz * 2.0f - 1.0f;
#endif
#if ( BUMPMAP_COUNT >= 3 ) && ( BUMPMAP == 1 )
	vNormal3.xyz = vNormal3.xyz * 2.0f - 1.0f;
#endif
#if ( BUMPMAP_COUNT >= 4 ) && ( BUMPMAP == 1 )
	vNormal4.xyz = vNormal4.xyz * 2.0f - 1.0f;
#endif
#endif
	float4 lightmapColor1 = tex2D( LightmapSampler, i.lightmapTexCoord1And2.xy );
#if BUMPMAP
	float2 bumpCoord1;
	float2 bumpCoord2;
	float2 bumpCoord3;
	ComputeBumpedLightmapCoordinates( i.lightmapTexCoord1And2, i.lightmapTexCoord3.xy, bumpCoord1, bumpCoord2, bumpCoord3 );
	float4 lightmapColor2 = tex2D( LightmapSampler, bumpCoord2 );
	float4 lightmapColor3 = tex2D( LightmapSampler, bumpCoord3 );
#endif

	float flLum1 = smoothstep( g_LumStartEnd12.x, g_LumStartEnd12.y, dot( vBase1.rgb, vLumCoefficients ) );
	float flLum2 = smoothstep( g_LumStartEnd12.z, g_LumStartEnd12.w, dot( vBase2.rgb, vLumCoefficients ) );
	float flLum3 = smoothstep( g_LumStartEnd34.x, g_LumStartEnd34.y, dot( vBase3.rgb, vLumCoefficients ) );
	float flLum4 = smoothstep( g_LumStartEnd34.z, g_LumStartEnd34.w, dot( vBase4.rgb, vLumCoefficients ) );

	float flBlend2 = i.vertexBlend.y + i.vertexBlend.y * lerp( 1.0f - flLum1, flLum2, g_LumBlends.x );
	flBlend2 = smoothstep( g_BlendStartEnd23.x, g_BlendStartEnd23.y, flBlend2 );
	float flLum = lerp( flLum1, flLum2, flBlend2 );

	float flBlend3 = i.vertexBlend.z + i.vertexBlend.z * lerp( 1.0f - flLum, flLum3, g_LumBlends.y );
	flBlend3 = smoothstep( g_BlendStartEnd23.z, g_BlendStartEnd23.w, flBlend3 );
	flLum = lerp( flLum, flLum3, flBlend3 );

	float flBlend4 = i.vertexBlend.w + i.vertexBlend.w * lerp( 1.0f - flLum, flLum4, g_LumBlends.z );
	flBlend4 = smoothstep( g_BlendStartEnd4_uvScales4.x, g_BlendStartEnd4_uvScales4.y, flBlend4 );

	float4 vResult = lerp( vBase1, vBase2, flBlend2 );
#if ( BUMPMAP == 1 ) && !USE_FAST_NORMALS
	vNormal.xyz = normalize( vNormal.xyz );
#endif
#if !USE_FAST_NORMALS
#if ( BUMPMAP_COUNT >= 2 ) && ( BUMPMAP == 2 )
	vNormal.xyz = lerp( vNormal.xyz, vNormal2.xyz, flBlend2 );
#elif BUMPMAP_COUNT >= 2
	vNormal = normalize( lerp( vNormal, vNormal2, flBlend2 ) );
#endif
#endif
#if TEXTURE3_BLENDMODE
	vResult *= 1.0f + flBlend3 * ( 2.0f * vBase3 - 1.0f );
#else
	vResult = lerp( vResult, vBase3, flBlend3 );
#endif
#if !USE_FAST_NORMALS
#if ( BUMPMAP_COUNT >= 3 ) && ( BUMPMAP == 2 )
	vNormal.xyz = lerp( vNormal.xyz, vNormal3.xyz, flBlend3 );
#elif BUMPMAP_COUNT >= 3
	vNormal = normalize( lerp( vNormal, vNormal3, flBlend3 ) );
#endif
#endif
#if TEXTURE4_BLENDMODE
	vResult *= 1.0f + flBlend4 * ( 2.0f * vBase4 - 1.0f );
#else
	vResult = lerp( vResult, vBase4, flBlend4 );
#endif
#if !USE_FAST_NORMALS
#if ( BUMPMAP_COUNT >= 4 ) && ( BUMPMAP == 2 )
	vNormal.xyz = lerp( vNormal.xyz, vNormal4.xyz, flBlend4 );
#elif BUMPMAP_COUNT >= 4
	vNormal = normalize( lerp( vNormal, vNormal4, flBlend4 ) );
#endif
#endif

	float3 specularFactor = 1.0f;
#if BASEALPHAENVMAPMASK
	specularFactor *= 1.0f - vResult.a;
#endif

#if DETAILTEXTURE
	float4 detailColor = tex2D( DetailSampler, vBaseTexCoord );
	detailColor *= float4( g_DetailTint.rgb, 1.0f );
	float flDetailBlendFactor = lerp( g_DetailBlendFactors.x, g_DetailBlendFactors.y, flBlend2 );
	flDetailBlendFactor = lerp( flDetailBlendFactor, g_DetailBlendFactors.z, flBlend3 );
	flDetailBlendFactor = lerp( flDetailBlendFactor, g_DetailBlendFactors.w, flBlend4 );
	vResult = TextureCombine( vResult, detailColor, DETAIL_BLEND_MODE, flDetailBlendFactor );
#if DETAIL_BLEND_MODE == 7
	specularFactor *= 2.0f * lerp( detailColor.g, detailColor.b, vResult.a );
#endif
#endif

#if SEAMLESS
	float3 albedo = vResult.rgb;
#else
	float3 albedo = vResult.rgb * i.vertexColor.rgb;
#endif
#if BASEALPHAENVMAPMASK
	float alpha = i.vertexColor.a;
#else
	float alpha = vResult.a * i.vertexColor.a;
#endif

#if USE_FAST_NORMALS
	float4 vNormal = float4( 0.0f, 0.0f, 1.0f, 1.0f );
	vNormal.xyz = mul( i.tangentSpaceTranspose, vGBufferNormal );
#elif BUMPMAP
#else
	float4 vNormal = float4( 0.0f, 0.0f, 1.0f, 1.0f );
#endif



#if CASCADED_SHADOW_MAPPING && ( BUMPMAP == 0 )
	if ( lightmapColor1.a > 0.0f )
	{
		float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( vScreenUV, 0.0f, 0.0f ) ).x;
		float3 vSunLight = lightmapColor1.a * g_vCSMLightColor.rgb;
		lightmapColor1.rgb = lightmapColor1.rgb - vSunLight + vSunLight * flShadow;
	}
#endif

#if ( BUMPMAP == 2 )
	float3 diffuseLighting = vNormal.x * lightmapColor1.rgb +
							 vNormal.y * lightmapColor2.rgb +
							 vNormal.z * lightmapColor3.rgb;
#if CASCADED_SHADOW_MAPPING
	if ( lightmapColor1.a + lightmapColor2.a + lightmapColor3.a > 0.0f )
	{
		float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( vScreenUV, 0.0f, 0.0f ) ).x;
		float3 vSunLight = ( vNormal.x * lightmapColor1.a + vNormal.y * lightmapColor2.a + vNormal.z * lightmapColor3.a ) * g_vCSMLightColor.rgb;
		diffuseLighting -= vSunLight * ( 1.0f - flShadow );
	}
#endif
	diffuseLighting *= g_TintValuesTimesLightmapScale.rgb;
	diffuseLighting *= OO_SQRT_3;
#elif ( BUMPMAP == 1 )
	float3 dp;
	dp.x = saturate( dot( vNormal.xyz, g_vBumpBasis[0] ) );
	dp.y = saturate( dot( vNormal.xyz, g_vBumpBasis[1] ) );
	dp.z = saturate( dot( vNormal.xyz, g_vBumpBasis[2] ) );
	dp *= dp;
	float3 diffuseLighting = dp.x * lightmapColor1.rgb +
							 dp.y * lightmapColor2.rgb +
							 dp.z * lightmapColor3.rgb;
	float sum = dot( dp, float3( 1.0f, 1.0f, 1.0f ) );
#if CASCADED_SHADOW_MAPPING
	if ( lightmapColor1.a + lightmapColor2.a + lightmapColor3.a > 0.0f )
	{
		float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( vScreenUV, 0.0f, 0.0f ) ).x;
		float3 vSunLight = ( dp.x * lightmapColor1.a + dp.y * lightmapColor2.a + dp.z * lightmapColor3.a ) * g_vCSMLightColor.rgb;
		diffuseLighting -= vSunLight * ( 1.0f - flShadow );
	}
#endif
	diffuseLighting *= g_TintValuesTimesLightmapScale.rgb / sum;
#else
	float3 diffuseLighting = lightmapColor1.rgb * g_TintValuesTimesLightmapScale.rgb;
#endif

#if CUBEMAP || MOSS
#if USE_FAST_NORMALS
	float3 worldSpaceNormal = vGBufferNormal;
#elif ( BUMPMAP == 2 )
	float3 worldSpaceNormal = normalize( g_vBumpBasis[0] * vNormal.x + g_vBumpBasis[1] * vNormal.y + g_vBumpBasis[2] * vNormal.z );
	worldSpaceNormal = mul( worldSpaceNormal, i.tangentSpaceTranspose );
#else
	float3 worldSpaceNormal = mul( vNormal.xyz, i.tangentSpaceTranspose );
#endif
#endif
#if MOSS
	float3 vMossNormal = worldSpaceNormal;
#endif


#if ( LIGHTBUFFER_QUALITY != 0 ) && ( NEW_SPECMAP == 2 )
#if SEAMLESS
	float3 vSpecMap = SeamlessSample( specMapSampler, vSeamlessCoord, i.vertexColor.xyz, float2( 1.0f, 1.0f ) ).rgb;
#else
	float3 vSpecMap = tex2D( specMapSampler, vBaseTexCoord ).rgb;
#endif
#endif
	float4 vLightBufferDiff = tex2D( LightBufferDiff, vScreenUV );
#if LIGHTBUFFER_QUALITY == 1
	float3 vLightBufferSpec = float3( vLightBufferDiff.a, tex2D( LightBufferSpec, vScreenUV ).xy );
#elif LIGHTBUFFER_QUALITY == 2
	float3 vLightBufferSpec = tex2D( LightBufferSpec, vScreenUV ).rgb;
#endif
#if LIGHTBUFFER_QUALITY != 0
	float3 vSpecularColor = g_SpecularColorGloss.rgb;
#if NEW_SPECMAP == 2
	vSpecularColor = vSpecMap * vSpecularColor;
#endif
	vLightBufferSpec *= vSpecularColor;
	float flSpecularNormalization = ( g_SpecularColorGloss.w + 8.0f ) / ( 8.0f * 3.14159265f );
	vLightBufferSpec *= flSpecularNormalization * specularFactor;
#endif

#if MOSS
	{
#if SEAMLESS
		float3 vMossColor = SeamlessSample( mossSampler, g_MossRefDirection.w * vSeamlessCoord, i.vertexColor.xyz, float2( 1.0f, 1.0f ) ).rgb;
#else
		float3 vMossColor = tex2D( mossSampler, g_MossRefDirection.w * vBaseTexCoord ).rgb;
#endif
		float flMossDot = max( dot( vMossNormal, normalize( g_MossRefDirection.xyz ) ), 0.0f );
		float flMoss = 0.0f;
		if ( flMossDot > g_MossParams.x )
			flMoss = 1.0f;
		else if ( flMossDot > g_MossParams.y )
			flMoss = pow( abs( ( flMossDot - g_MossParams.y ) / ( g_MossParams.x - g_MossParams.y ) ), g_MossParams.z );
		flMoss *= g_MossParams.w;
		albedo = lerp( albedo, vMossColor, flMoss );
	}
#endif

	diffuseLighting += vLightBufferDiff.rgb;

	float3 specularLighting = float3( 0.0f, 0.0f, 0.0f );
	float fresnel = 1.0f;
#if CUBEMAP
	{
		float3 reflectVect = CalcReflectionVectorUnnormalized( worldSpaceNormal, worldVertToEyeVector );

		float3 eyeVect = normalize( worldVertToEyeVector );
		fresnel = 1.0f - dot( worldSpaceNormal, eyeVect );
		fresnel = pow( max( fresnel, 0.0f ), 4.0f );
		fresnel = fresnel * g_OneMinusFresnelReflection + g_FresnelReflection;

		float3 vPositionWS = clamp( i.worldPos_projPosZ.xyz, g_EnvmapParallaxBoxMin.xyz, g_EnvmapParallaxBoxMax.xyz );
		float3 vFirstPlane = ( g_EnvmapParallaxBoxMin.xyz - vPositionWS ) / reflectVect;
		float3 vSecondPlane = ( g_EnvmapParallaxBoxMax.xyz - vPositionWS ) / reflectVect;
		float3 vFurthestPlane = max( vFirstPlane, vSecondPlane );
		float flDistance = min( vFurthestPlane.x, min( vFurthestPlane.y, vFurthestPlane.z ) );
		reflectVect = vPositionWS + reflectVect * flDistance - g_EnvmapParallaxOrigin.xyz;

		specularLighting = ENV_MAP_SCALE * texCUBE( EnvmapSampler, reflectVect ).rgb;
		specularLighting *= specularFactor;
		specularLighting *= g_EnvmapTint.rgb;
		float3 specularLightingSquared = specularLighting * specularLighting;
		specularLighting = lerp( specularLighting, specularLightingSquared, g_EnvmapContrast );
		float3 greyScale = dot( specularLighting, float3( 0.299f, 0.587f, 0.114f ) );
		specularLighting = lerp( greyScale, specularLighting, g_EnvmapSaturation );
		specularLighting *= fresnel;
	}
#endif
#if LIGHTBUFFER_QUALITY != 0
	specularLighting += vLightBufferSpec * fresnel;
#endif

	float3 result = albedo * diffuseLighting + specularLighting;

	bool bWriteDepthToAlpha = ( WRITE_DEPTH_TO_DESTALPHA != 0 ) && ( WRITEWATERFOGTODESTALPHA == 0 );
	float fogFactor = CalcPixelFogFactor( PIXELFOGTYPE, g_FogParams, g_EyePos.z, i.worldPos_projPosZ.z, i.worldPos_projPosZ.w );
#if WRITEWATERFOGTODESTALPHA && ( PIXELFOGTYPE == PIXEL_FOG_TYPE_HEIGHT )
	alpha = fogFactor;
#endif
	return FinalOutput( float4( result, alpha ), fogFactor, PIXELFOGTYPE, TONEMAP_SCALE_LINEAR, bWriteDepthToAlpha, i.worldPos_projPosZ.w );
}
