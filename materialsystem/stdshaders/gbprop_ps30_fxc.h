#include "common_vertexlitgeneric_dx9.h"

const float4 g_EnvmapTint_TintReplaceFactor		: register( c0 );
const float4 g_DiffuseModulation				: register( c1 );
const float4 g_EnvmapContrast_ShadowTweaks		: register( c2 );
const float4 g_EnvmapSaturation_SelfIllumMask	: register( c3 );
const float4 g_SelfIllumTint_and_BlendFactor	: register( c4 );
const float3 cAmbientCube[6]					: register( c5 );
const float4 g_SelfIllumScaleBiasExpBrightness	: register( c11 );
const float4 g_ShaderControls					: register( c12 );
PixelShaderLightInfo cLightInfo[3]				: register( c13 );
const float4 g_EyePos							: register( c20 );
const float4 g_FogParams						: register( c21 );
const float4 g_CamParams						: register( c22 );
const float4 g_ParallaxParms					: register( c41 );
const int2 g_ParallaxSamples					: register( c42 );
const float4 g_EnvmapParallaxOrigin				: register( c48 );
const float4 g_EnvmapParallaxBoxMin				: register( c49 );
const float4 g_EnvmapParallaxBoxMax				: register( c50 );
const float4 g_vCSMLightColor					: register( c64 );
const float4 g_MaterialDirectionalLightMask		: register( c65 );
const float4 g_SpecularColorGloss				: register( c67 );
const float4 g_MossRefDirection					: register( c68 );
const float4 g_MossParams						: register( c69 );
const float4 g_VertexLightingData				: register( c128 );

#define g_SelfIllumTint					g_SelfIllumTint_and_BlendFactor.rgb
#define g_DetailBlendFactor				g_SelfIllumTint_and_BlendFactor.w
#define g_EnvmapSaturation				g_EnvmapSaturation_SelfIllumMask.rgb
#define g_SelfIllumMaskControl			g_EnvmapSaturation_SelfIllumMask.w
#define g_fPixelFogType					g_ShaderControls.x
#define g_fWriteDepthToAlpha			g_ShaderControls.y
#define g_fWriteWaterFogToDestAlpha		g_ShaderControls.z

sampler BaseTextureSampler		: register( s0 );
sampler EnvmapSampler			: register( s1 );
sampler DetailSampler			: register( s2 );
sampler BumpmapSampler			: register( s3 );
sampler EnvmapMaskSampler		: register( s4 );
#if ( NEW_SPECMAP == 2 )
sampler specMapSampler			: register( s5 );
#endif
sampler NormalizeSampler;
sampler LightBufferDiff			: register( s6 );
sampler LightBufferSpec			: register( s7 );
sampler DiffuseWarpSampler		: register( s9 );
sampler SelfIllumMaskSampler	: register( s11 );
#if MOSS
sampler mossSampler				: register( s12 );
#else
sampler alpha2Sampler			: register( s12 );
#endif
sampler HeightMapSampler		: register( s13 );
sampler CSMDepthAtlasSampler	: register( s15 );

struct PS_INPUT
{
	float4 baseTexCoord_detailTexCoord	: TEXCOORD0;
	float4 lightAtten					: TEXCOORD1;
	float3x3 tangentSpaceTranspose		: TEXCOORD2;
	float4 worldPos_projPosZ			: TEXCOORD5;
#if STATIC_LIGHTING
	float4 staticLight0					: COLOR0;
	float4 staticLight1					: COLOR1;
	float4 staticLight2					: COLOR2;
#endif
#if ( MOSS == 2 )
	float4 seamlessWeights				: COLOR3;
#endif
	float2 vPos							: VPOS;
};

float CalcPixelFogFactorConst( float fPixelFogType, const float4 fogParams, const float flEyePosZ, const float flWorldPosZ, const float flProjPosZ )
{
	float fRangeFog = CalcRangeFog( flProjPosZ, fogParams.x, fogParams.z, fogParams.w );
	float fHeightFog = CalcWaterFogAlpha( fogParams.y, flEyePosZ, flWorldPosZ, flProjPosZ, fogParams.w );
	return lerp( fRangeFog, fHeightFog, fPixelFogType );
}

float3 BlendPixelFogConst( const float3 vShaderColor, float pixelFogFactor, const float3 vFogColor, float fPixelFogType )
{
	pixelFogFactor = saturate( pixelFogFactor );
	float3 fRangeResult = lerp( vShaderColor.rgb, vFogColor.rgb, pixelFogFactor * pixelFogFactor );
	float3 fHeightResult = lerp( vShaderColor.rgb, vFogColor.rgb, saturate( pixelFogFactor ) );
	return lerp( fRangeResult, fHeightResult, fPixelFogType );
}

float4 FinalOutputConst( const float4 vShaderColor, float pixelFogFactor, float fPixelFogType, float fWriteDepthToDestAlpha, const float flProjZ )
{
	float4 result = vShaderColor;
	result.rgb *= LINEAR_LIGHT_SCALE;
	result.a = lerp( result.a, DepthToDestAlpha( flProjZ ), fWriteDepthToDestAlpha );
	result.rgb = BlendPixelFogConst( result.rgb, pixelFogFactor, g_LinearFogColor.rgb, fPixelFogType );
	return result;
}

#if POM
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

float4 main( PS_INPUT i ) : COLOR
{
	bool bCubemap = CUBEMAP ? true : false;
	bool bDoDiffuseWarp = LIGHTWARPTEXTURE ? true : false;
	bool bSelfIllum = SELFILLUM ? true : false;
	bool bNormalMapAlphaEnvmapMask = NORMALMAPALPHAENVMAPMASK ? true : false;
	bool bHalfLambert = HALFLAMBERT ? true : false;
	bool bEnvmapMask = ENVMAPMASK ? true : false;
	bool bBaseAlphaEnvmapMask = BASEALPHAENVMAPMASK ? true : false;
	bool bBlendTintByBaseAlpha = BLENDTINTBYBASEALPHA ? true : false;

	float3 vWorldPos = i.worldPos_projPosZ.xyz;
	float flProjZ = i.worldPos_projPosZ.w;
	float2 vBaseTexCoord = i.baseTexCoord_detailTexCoord.xy;
	float3 vEyeDir = normalize( vWorldPos - g_EyePos.xyz );

#if POM
	{
		float3 vViewWS = normalize( vWorldPos - g_EyePos.xyz );
		float3 vNormalWS = normalize( i.tangentSpaceTranspose[2] );
		float3 vTangentWS = i.tangentSpaceTranspose[0];
		float3 vBinormalWS = i.tangentSpaceTranspose[1];
		vTangentWS = vTangentWS - dot( vNormalWS, vTangentWS ) * vNormalWS;
		vBinormalWS = vBinormalWS - dot( vNormalWS, vBinormalWS ) * vNormalWS - dot( vTangentWS, vBinormalWS ) * vTangentWS;
		vTangentWS = normalize( vTangentWS );
		vBinormalWS = normalize( vBinormalWS );
		float3 vViewTS = float3( dot( vViewWS, vTangentWS ), dot( vViewWS, vBinormalWS ), dot( vViewWS, vNormalWS ) );
		vBaseTexCoord = ParallaxOcclusionMap( vBaseTexCoord, vViewTS, vViewWS, vNormalWS );
	}
#endif

	float4 baseColor = tex2D( BaseTextureSampler, vBaseTexCoord );

	float3 specularFactor = 1.0f;
#if BUMPMAP
	float4 normalTexel = tex2D( BumpmapSampler, vBaseTexCoord );
	float3 tangentSpaceNormal = normalTexel.xyz * 2.0f - 1.0f;
	if ( bNormalMapAlphaEnvmapMask )
	{
		specularFactor = normalTexel.a;
	}
#else
	float3 tangentSpaceNormal = float3( 0.0f, 0.0f, 1.0f );
#endif
	float3 worldSpaceNormal = normalize( mul( tangentSpaceNormal, i.tangentSpaceTranspose ) );
	float4 envmapMaskTexel = 0.0f;
	if ( bEnvmapMask )
	{
		envmapMaskTexel = tex2D( EnvmapMaskSampler, vBaseTexCoord );
		specularFactor *= envmapMaskTexel.xyz;
	}
	if ( bBaseAlphaEnvmapMask )
	{
		specularFactor *= 1.0f - baseColor.a;
	}
#if DETAILTEXTURE
	float4 detailColor = tex2D( DetailSampler, i.baseTexCoord_detailTexCoord.zw );
	baseColor = TextureCombine( baseColor, detailColor, DETAIL_BLEND_MODE, g_DetailBlendFactor );
#endif

	float3 albedo = baseColor.rgb;
	if ( bBlendTintByBaseAlpha )
	{
		float3 tintedColor = albedo * g_DiffuseModulation.rgb;
		tintedColor = lerp( tintedColor, g_DiffuseModulation.rgb, g_EnvmapTint_TintReplaceFactor.w );
		albedo = lerp( albedo, tintedColor, baseColor.a );
	}
	else
	{
		albedo = albedo * g_DiffuseModulation.rgb;
	}

	float alpha = g_DiffuseModulation.a;
	if ( !bBaseAlphaEnvmapMask && !bSelfIllum && !bBlendTintByBaseAlpha )
	{
		alpha *= baseColor.a;
	}
#if ALPHATEST2
	alpha *= tex2D( alpha2Sampler, vBaseTexCoord ).r;
#endif


	float2 vScreenUV = i.vPos.xy * g_CamParams.xy + g_CamParams.wz;
#if ( LIGHTBUFFER_QUALITY != 0 ) && ( NEW_SPECMAP == 2 )
	float3 vSpecMap = tex2D( specMapSampler, vBaseTexCoord ).rgb;
#endif
	float4 vLightBufferDiff = tex2D( LightBufferDiff, vScreenUV );
#if LIGHTBUFFER_QUALITY == 1
	float3 vLightBufferSpec = float3( vLightBufferDiff.a, tex2D( LightBufferSpec, vScreenUV ).xy );
#elif LIGHTBUFFER_QUALITY == 2
	float3 vLightBufferSpec = tex2D( LightBufferSpec, vScreenUV ).rgb;
#endif
#if LIGHTBUFFER_QUALITY != 0
	float3 vSpecularColor = g_SpecularColorGloss.rgb;
#if ( NEW_SPECMAP == 2 )
	vSpecularColor = vSpecMap * vSpecularColor;
#endif
	vLightBufferSpec *= vSpecularColor;
	float flSpecularNormalization = ( g_SpecularColorGloss.w + 8.0f ) / ( 8.0f * 3.14159265f );
#endif
#if LIGHTBUFFER_QUALITY != 0
	vLightBufferSpec *= flSpecularNormalization * specularFactor;
#endif
	float4 vLightAtten = i.lightAtten;
#if CASCADED_SHADOW_MAPPING
	float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( vScreenUV, 0.0f, 0.0f ) ).x;
#endif

#if STATIC_LIGHTING
	int nStaticLightMode = (int)g_VertexLightingData.x;
	float4 vStaticLight;
	float flStaticWeight;
	[branch] if ( nStaticLightMode == 0 )
	{
#if BUMPMAP
		float3 vN = normalize( tangentSpaceNormal );
		vStaticLight = ( saturate( dot( float3( 0.801783741f, 0.534522474f, 0.267261237f ), vN ) ) + 0.732738733f + saturate( vN.z ) ) * 0.5f * i.staticLight0;
#else
		vStaticLight = i.staticLight0;
#endif
		flStaticWeight = 1.0f;
	}
	else
	{
		float3 vWeights;
		[branch] if ( nStaticLightMode == 1 )
		{
			vWeights = saturate( float3( dot( tangentSpaceNormal, float3( 0.0f, 0.816496611f, 0.577350259f ) ),
										 dot( tangentSpaceNormal, float3( -0.707106769f, -0.408248305f, 0.577350259f ) ),
										 dot( tangentSpaceNormal, float3( 0.707106769f, -0.408248305f, 0.577350259f ) ) ) );
		}
		else
		{
			float3 vN = i.tangentSpaceTranspose[2];
			vN.x += ( vN.x >= 0.0f ) ? 0.0009765625f : -0.0009765625f;
			float3 vT = normalize( cross( vN, float3( -vN.y, vN.x, 0.0f ) ) );
			float3 vB = cross( vN, vT );
			float3x3 mBasis = float3x3( vT, vB, vN );
			float3 vBasis0 = mul( float3( 0.816496611f, 0.0f, 0.577350259f ), mBasis );
			float3 vBasis1 = mul( float3( -0.408248305f, 0.707106769f, 0.577350259f ), mBasis );
			float3 vBasis2 = mul( float3( -0.408248305f, -0.707106769f, 0.577350259f ), mBasis );
			vWeights = saturate( float3( dot( worldSpaceNormal, vBasis0 ), dot( worldSpaceNormal, vBasis1 ), dot( worldSpaceNormal, vBasis2 ) ) );
		}
		vWeights *= vWeights;
		flStaticWeight = dot( vWeights, 1.0f );
		vStaticLight = vWeights.x * i.staticLight0 + vWeights.y * i.staticLight1 + vWeights.z * i.staticLight2;
	}
	vStaticLight.rgb *= g_VertexLightingData.y;
#if CASCADED_SHADOW_MAPPING
	vStaticLight.rgb -= vStaticLight.a * g_vCSMLightColor.rgb * ( 1.0f - flShadow );
#endif
	float flStaticNorm = 1.0f / flStaticWeight;
#endif

#if CASCADED_SHADOW_MAPPING
	vLightAtten *= lerp( 1.0f, flShadow, g_MaterialDirectionalLightMask );
#endif

	float3 diffuseLighting = PixelShaderDoLighting( vWorldPos, worldSpaceNormal,
		float3( 0.0f, 0.0f, 0.0f ), false, true, vLightAtten,
		cAmbientCube, NormalizeSampler, 4, cLightInfo, bHalfLambert,
		false, 1.0f, bDoDiffuseWarp, DiffuseWarpSampler );
#if STATIC_LIGHTING
	diffuseLighting += vStaticLight.rgb * flStaticNorm;
#endif
	diffuseLighting += vLightBufferDiff.rgb;

#if MOSS
	float flMossDot = max( dot( worldSpaceNormal, normalize( g_MossRefDirection.xyz ) ), 0.0f );
	float flMoss = 0.0f;
	if ( flMossDot > g_MossParams.x )
		flMoss = 1.0f;
	else if ( flMossDot > g_MossParams.y )
		flMoss = pow( abs( ( flMossDot - g_MossParams.y ) / ( g_MossParams.x - g_MossParams.y ) ), g_MossParams.z );
	flMoss *= g_MossParams.w;
#if ( MOSS == 2 )
	float3 vMossCoord = g_MossRefDirection.w * vWorldPos;
	float3 vMossColor = i.seamlessWeights.x * tex2D( mossSampler, vMossCoord.yz * float2( 1, -1 ) ).rgb +
						i.seamlessWeights.y * tex2D( mossSampler, vMossCoord.xz * float2( 1, -1 ) ).rgb +
						i.seamlessWeights.z * tex2D( mossSampler, vMossCoord.xy * float2( 1, -1 ) ).rgb;
#else
	float3 vMossColor = tex2D( mossSampler, g_MossRefDirection.w * vBaseTexCoord ).rgb;
#endif
	albedo = lerp( albedo, vMossColor, flMoss );
#endif

	float3 diffuseComponent = albedo * diffuseLighting;
#if DETAILTEXTURE && !BUMPMAP
	diffuseComponent = TextureCombinePostLighting( diffuseComponent, detailColor, DETAIL_BLEND_MODE, g_DetailBlendFactor );
#endif

#if SELFILLUM_ENVMAPMASK_ALPHA
	{
		float3 selfIllumComponent = g_SelfIllumTint * albedo;
		float Adj_Alpha = 8 * envmapMaskTexel.a;
		diffuseComponent = ( max( 0, 1 - Adj_Alpha ) * diffuseComponent ) + Adj_Alpha * selfIllumComponent;
	}
#else
	if ( bSelfIllum )
	{
#if SELFILLUMFRESNEL
		float3 vVertexNormal = normalize( i.tangentSpaceTranspose[2] );
		float flSelfIllumFresnel = ( pow( saturate( dot( vVertexNormal, -vEyeDir ) ), g_SelfIllumScaleBiasExpBrightness.z ) * g_SelfIllumScaleBiasExpBrightness.x ) + g_SelfIllumScaleBiasExpBrightness.y;
		float3 selfIllumComponent = g_SelfIllumTint * albedo * g_SelfIllumScaleBiasExpBrightness.w;
		diffuseComponent = lerp( diffuseComponent, selfIllumComponent, baseColor.a * saturate( flSelfIllumFresnel ) );
#else
#if BUMPMAP
		diffuseComponent = lerp( diffuseComponent, g_SelfIllumTint * albedo, baseColor.a );
#else
		float3 vSelfIllumMask = tex2D( SelfIllumMaskSampler, vBaseTexCoord ).rgb;
		vSelfIllumMask = lerp( baseColor.aaa, vSelfIllumMask, g_SelfIllumMaskControl );
		diffuseComponent = lerp( diffuseComponent, g_SelfIllumTint * albedo, vSelfIllumMask );
#endif
#endif
	}
#endif

	float3 specularLighting = float3( 0.0f, 0.0f, 0.0f );
	if ( bCubemap )
	{
		float3 reflectVect = 2.0f * worldSpaceNormal * dot( worldSpaceNormal, -vEyeDir ) + vEyeDir;

		float3 vPositionWS = clamp( vWorldPos, g_EnvmapParallaxBoxMin.xyz, g_EnvmapParallaxBoxMax.xyz );
		float3 vFirstPlane = ( g_EnvmapParallaxBoxMin.xyz - vPositionWS ) / reflectVect;
		float3 vSecondPlane = ( g_EnvmapParallaxBoxMax.xyz - vPositionWS ) / reflectVect;
		float3 vFurthestPlane = max( vFirstPlane, vSecondPlane );
		float flDistance = min( vFurthestPlane.x, min( vFurthestPlane.y, vFurthestPlane.z ) );
		reflectVect = vPositionWS + reflectVect * flDistance - g_EnvmapParallaxOrigin.xyz;

		specularLighting = ENV_MAP_SCALE * texCUBE( EnvmapSampler, reflectVect ).rgb;
		specularLighting *= specularFactor;
		specularLighting *= g_EnvmapTint_TintReplaceFactor.rgb;
		float3 specularLightingSquared = specularLighting * specularLighting;
		specularLighting = lerp( specularLighting, specularLightingSquared, g_EnvmapContrast_ShadowTweaks.rgb );
		float3 greyScale = dot( specularLighting, float3( 0.299f, 0.587f, 0.114f ) );
		specularLighting = lerp( greyScale, specularLighting, g_EnvmapSaturation );
	}

#if LIGHTBUFFER_QUALITY != 0
	specularLighting += vLightBufferSpec;
#endif

	float3 result = diffuseComponent + specularLighting;

	float fogFactor = CalcPixelFogFactorConst( g_fPixelFogType, g_FogParams, g_EyePos.z, vWorldPos.z, flProjZ );

	alpha = lerp( alpha, fogFactor, g_fWriteWaterFogToDestAlpha );

	return FinalOutputConst( float4( result, alpha ), fogFactor, g_fPixelFogType, g_fWriteDepthToAlpha, flProjZ );
}
