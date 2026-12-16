#include "common_ps_fxc.h"
#include "common_lightmappedgeneric_fxc.h"

#define DETAILTEXTURE ( DETAIL_BLEND_MODE != 12 )

static const float3 g_vBumpBasis[3] = {
	float3( 0.81649661064147949f, 0.0f, OO_SQRT_3 ),
	float3( -0.40824830532073975f, 0.70710676908493042f, OO_SQRT_3 ),
	float3( -0.40824830532073975f, -0.70710676908493042f, OO_SQRT_3 )
};

#if SEAMLESS
#define USE_FAST_PATH 1
#else
#define USE_FAST_PATH FASTPATH
#endif

const float4 g_EnvmapTint					: register( c0 );
const float4 g_CamParams					: register( c1 );

#if USE_FAST_PATH == 1
#	if FASTPATHENVMAPCONTRAST == 0
static const float3 g_EnvmapContrast = { 0.0f, 0.0f, 0.0f };
#	else
static const float3 g_EnvmapContrast = { 1.0f, 1.0f, 1.0f };
#	endif
static const float3 g_EnvmapSaturation = { 1.0f, 1.0f, 1.0f };
static const float g_FresnelReflection = 1.0f;
static const float g_OneMinusFresnelReflection = 0.0f;
static const float4 g_SelfIllumTint = { 1.0f, 1.0f, 1.0f, 1.0f };
#else
const float3 g_EnvmapContrast				: register( c2 );
const float3 g_EnvmapSaturation				: register( c3 );
const float4 g_FresnelReflectionReg			: register( c4 );
#define g_FresnelReflection g_FresnelReflectionReg.a
#define g_OneMinusFresnelReflection g_FresnelReflectionReg.b
const float4 g_SelfIllumTint				: register( c7 );
#endif

const float4 g_DetailTint_and_BlendFactor	: register( c8 );
#define g_DetailTint (g_DetailTint_and_BlendFactor.rgb)
#define g_DetailBlendFactor (g_DetailTint_and_BlendFactor.w)

const float3 g_EyePos						: register( c10 );
const float4 g_FogParams					: register( c11 );
const float4 g_TintValuesAndLightmapScale	: register( c12 );
#define g_flAlpha2 g_TintValuesAndLightmapScale.w

const float4 g_ParallaxParms				: register( c41 );
const int2 g_ParallaxSamples				: register( c42 );

const float4 g_EnvmapParallaxOrigin			: register( c48 );
const float4 g_EnvmapParallaxBoxMin			: register( c49 );
const float4 g_EnvmapParallaxBoxMax			: register( c50 );

const float4 g_vCSMLightColor				: register( c64 );
const float4 g_SpecularColorGloss			: register( c67 );
const float4 g_MossRefDirection				: register( c68 );
const float4 g_MossParams					: register( c69 );

sampler BaseTextureSampler		: register( s0 );
sampler LightmapSampler			: register( s1 );
sampler EnvmapSampler			: register( s2 );
#if FANCY_BLENDING
sampler BlendModulationSampler	: register( s3 );
#endif
sampler BumpmapSampler			: register( s4 );
#if BUMPMAP2 == 1
sampler BumpmapSampler2			: register( s5 );
#else
sampler EnvmapMaskSampler		: register( s5 );
#endif
#if WARPLIGHTING
sampler WarpLightingSampler		: register( s6 );
#endif
sampler BaseTextureSampler2		: register( s7 );
sampler HeightMapSampler		: register( s9 );
sampler LightBufferDiff			: register( s10 );
sampler LightBufferSpec			: register( s11 );
#if DETAILTEXTURE
sampler DetailSampler			: register( s12 );
#endif
#if MOSS
sampler mossSampler				: register( s13 );
#endif
#if NEW_SPECMAP == 2
sampler specMapSampler			: register( s14 );
#endif
sampler CSMDepthAtlasSampler	: register( s15 );

struct PS_INPUT
{
#if SEAMLESS
	float3 SeamlessTexCoord					: TEXCOORD0;
#else
	float2 baseTexCoord						: TEXCOORD0;
#endif
	float4 detailOrBumpAndEnvmapMaskTexCoord	: TEXCOORD1;
	float4 lightmapTexCoord1And2			: TEXCOORD2;
	float4 lightmapTexCoord3				: TEXCOORD3;
	float4 worldPos_projPosZ				: TEXCOORD4;
	float3x3 tangentSpaceTranspose			: TEXCOORD5;
	float4 vertexColor						: COLOR;
	float4 vertexBlendX_fogFactorW			: COLOR1;
	float2 vPos								: VPOS;
};

void GetBaseTextureAndNormalBMS( sampler base, sampler base2, sampler bump, bool bBase2, bool bBump, bool bBumpAlpha, float3 coords, float3 vWeights,
							 out float4 vResultBase, out float4 vResultBase2, out float4 vResultBump )
{
	vResultBase = 0;
	vResultBase2 = 0;
	vResultBump = 0;
	if ( !bBump )
	{
		vResultBump = float4( 0, 0, 1, 1 );
	}
#if SEAMLESS
	float flBumpAlpha = 0.0f;
	vResultBase += vWeights.x * tex2D( base, coords.yz * float2( 1, -1 ) );
	if ( bBase2 )
	{
		vResultBase2 += vWeights.x * tex2D( base2, coords.yz * float2( 1, -1 ) );
	}
	if ( bBump )
	{
		vResultBump += vWeights.x * tex2D( bump, coords.yz * float2( 1, -1 ) );
	}
	else if ( bBumpAlpha )
	{
		flBumpAlpha += vWeights.x * tex2D( bump, coords.yz * float2( 1, -1 ) ).a;
	}
	vResultBase += vWeights.y * tex2D( base, coords.xz * float2( 1, -1 ) );
	if ( bBase2 )
	{
		vResultBase2 += vWeights.y * tex2D( base2, coords.xz * float2( 1, -1 ) );
	}
	if ( bBump )
	{
		vResultBump += vWeights.y * tex2D( bump, coords.xz * float2( 1, -1 ) );
	}
	else if ( bBumpAlpha )
	{
		flBumpAlpha += vWeights.y * tex2D( bump, coords.xz * float2( 1, -1 ) ).a;
	}
	vResultBase += vWeights.z * tex2D( base, coords.xy * float2( 1, -1 ) );
	if ( bBase2 )
	{
		vResultBase2 += vWeights.z * tex2D( base2, coords.xy * float2( 1, -1 ) );
	}
	if ( bBump )
	{
		vResultBump += vWeights.z * tex2D( bump, coords.xy * float2( 1, -1 ) );
	}
	else if ( bBumpAlpha )
	{
		flBumpAlpha += vWeights.z * tex2D( bump, coords.xy * float2( 1, -1 ) ).a;
	}
	if ( !bBump && bBumpAlpha )
	{
		vResultBump.a = flBumpAlpha;
	}
#else
	vResultBase = tex2D( base, coords.xy );
	if ( bBase2 )
	{
		vResultBase2 = tex2D( base2, coords.xy );
	}
	if ( bBump )
	{
		vResultBump = tex2D( bump, coords.xy );
	}
#endif
}

float2 ParallaxOcclusionMap( float2 texCoord, float3 vViewTS, float3 vViewWS, float3 vNormalWS )
{
	float fLength = length( vViewTS );
	float fParallaxLength = sqrt( fLength * fLength - vViewTS.z * vViewTS.z ) / vViewTS.z;
	float2 vMaxOffset = -vViewTS.xy * g_ParallaxParms.xy * fParallaxLength;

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

float4 main( PS_INPUT i ) : COLOR
{
	bool bBaseTexture2 = BASETEXTURE2 ? true : false;
	bool bDetailTexture = DETAILTEXTURE ? true : false;
	bool bBumpmap = BUMPMAP ? true : false;
	bool bCubemap = CUBEMAP ? true : false;
	bool bEnvmapMask = ENVMAPMASK ? true : false;
	bool bBaseAlphaEnvmapMask = BASEALPHAENVMAPMASK ? true : false;
	bool bNormalMapAlphaEnvmapMask = NORMALMAPALPHAENVMAPMASK ? true : false;

	float4 baseColor = 0.0f;
	float4 baseColor2 = 0.0f;
	float4 vNormal = float4( 0, 0, 1, 1 );
	float3 baseTexCoords = float3( 0, 0, 0 );

#if SEAMLESS
	baseTexCoords = i.SeamlessTexCoord.xyz;
#else
	baseTexCoords.xy = i.baseTexCoord.xy;
#endif

#if POM
	{
		float3 vViewWS = i.worldPos_projPosZ.xyz - g_EyePos;
		float3 vNormalWS = normalize( i.tangentSpaceTranspose[2] );
		float3 vTangentWS = i.tangentSpaceTranspose[0];
		float3 vBinormalWS = i.tangentSpaceTranspose[1];
		vTangentWS = vTangentWS - dot( vNormalWS, vTangentWS ) * vNormalWS;
		vBinormalWS = vBinormalWS - dot( vNormalWS, vBinormalWS ) * vNormalWS - dot( vTangentWS, vBinormalWS ) * vTangentWS;
		vTangentWS = normalize( vTangentWS );
		vBinormalWS = normalize( vBinormalWS );
		vViewWS = normalize( vViewWS );
		float3 vViewTS = float3( dot( vViewWS, vTangentWS ), dot( vViewWS, vBinormalWS ), dot( vViewWS, vNormalWS ) );
		baseTexCoords.xy = ParallaxOcclusionMap( baseTexCoords.xy, vViewTS, vViewWS, vNormalWS );
	}
#endif

	float2 vScreenUV = i.vPos.xy * g_CamParams.xy + g_CamParams.wz;

	GetBaseTextureAndNormalBMS( BaseTextureSampler, BaseTextureSampler2, BumpmapSampler, bBaseTexture2, bBumpmap, bNormalMapAlphaEnvmapMask,
		baseTexCoords, i.vertexColor.rgb, baseColor, baseColor2, vNormal );
#if SHADER_SPECIAL_MODE
	return float4( baseColor.rgb * 0.75f + baseColor2.rgb * 0.25f, 1.0f );
#endif
#if ( SEAMLESS == 0 )
	if ( !bBumpmap && bNormalMapAlphaEnvmapMask )
	{
		vNormal.a = tex2D( BumpmapSampler, baseTexCoords.xy ).a;
	}
#endif

#if BUMPMAP == 1
	vNormal.xyz = vNormal.xyz * 2.0f - 1.0f;
#endif

	float4 lightmapColor1 = float4( 1.0f, 1.0f, 1.0f, 1.0f );
	float4 lightmapColor2 = float4( 1.0f, 1.0f, 1.0f, 1.0f );
	float4 lightmapColor3 = float4( 1.0f, 1.0f, 1.0f, 1.0f );
	if ( bBumpmap )
	{
		float2 bumpCoord1;
		float2 bumpCoord2;
		float2 bumpCoord3;
		ComputeBumpedLightmapCoordinates( i.lightmapTexCoord1And2, i.lightmapTexCoord3.xy,
			bumpCoord1, bumpCoord2, bumpCoord3 );

		lightmapColor1 = tex2D( LightmapSampler, bumpCoord1 );
		lightmapColor2 = tex2D( LightmapSampler, bumpCoord2 );
		lightmapColor3 = tex2D( LightmapSampler, bumpCoord3 );
	}
	else
	{
		float2 bumpCoord1 = ComputeLightmapCoordinates( i.lightmapTexCoord1And2, i.lightmapTexCoord3.xy );
		lightmapColor1 = tex2D( LightmapSampler, bumpCoord1 );
	}

	float2 detailTexCoord = i.detailOrBumpAndEnvmapMaskTexCoord.xy;
#if DETAILTEXTURE
	float2 bumpmap2TexCoord = baseTexCoords.xy;
#else
	float2 bumpmap2TexCoord = i.detailOrBumpAndEnvmapMaskTexCoord.xy;
#endif
	float2 envmapMaskTexCoord = i.detailOrBumpAndEnvmapMaskTexCoord.wz;

	float4 detailColor = float4( 1.0f, 1.0f, 1.0f, 1.0f );
#if DETAILTEXTURE
	detailColor = float4( g_DetailTint, 1.0f ) * tex2D( DetailSampler, detailTexCoord );
#endif

	float blendedAlpha = baseColor.a;
	float blendfactor = i.vertexBlendX_fogFactorW.r;

	if ( bBaseTexture2 )
	{
#if ( PIXELFOGTYPE != PIXEL_FOG_TYPE_HEIGHT ) && ( FANCY_BLENDING )
		float4 modt = tex2D( BlendModulationSampler, i.lightmapTexCoord3.zw );
		float minb = saturate( modt.g - modt.r );
		float maxb = saturate( modt.g + modt.r );
		blendfactor = smoothstep( minb, maxb, blendfactor );
#endif
		baseColor.rgb = lerp( baseColor, baseColor2.rgb, blendfactor );
		blendedAlpha = lerp( baseColor.a, baseColor2.a, blendfactor );
	}

	float3 specularFactor = 1.0f;
	if ( bBumpmap )
	{
#if ( BUMPMAP2 == 1 )
		{
			float4 vNormal2;
			if ( BUMPMAP == 2 )
				vNormal2 = tex2D( BumpmapSampler2, bumpmap2TexCoord );
			else
				vNormal2 = DecompressNormal( BumpmapSampler2, bumpmap2TexCoord, NORM_DECODE_NONE, BumpmapSampler2 );

			if ( FANCY_BLENDING && bNormalMapAlphaEnvmapMask )
			{
				vNormal = lerp( vNormal, vNormal2, blendfactor );
			}
			else
			{
				vNormal.xyz = lerp( vNormal.xyz, vNormal2.xyz, blendfactor );
			}
		}
#endif
		if ( bNormalMapAlphaEnvmapMask )
		{
			specularFactor *= vNormal.a;
		}
	}
	else if ( bNormalMapAlphaEnvmapMask )
	{
		specularFactor *= vNormal.a;
	}

#if ( BUMPMAP2 == 0 )
	if ( bEnvmapMask )
	{
		specularFactor *= tex2D( EnvmapMaskSampler, envmapMaskTexCoord ).xyz;
	}
#endif

	if ( bBaseAlphaEnvmapMask )
	{
		specularFactor *= 1.0 - blendedAlpha;
	}
	float4 albedo = float4( 1.0f, 1.0f, 1.0f, 1.0f );
	float alpha = 1.0f;
	albedo *= baseColor;
	if ( !bBaseAlphaEnvmapMask )
	{
		alpha *= baseColor.a;
	}

	if ( bDetailTexture )
	{
		albedo = TextureCombine( albedo, detailColor, DETAIL_BLEND_MODE, g_DetailBlendFactor );
	}

#if ( SEAMLESS == 0 )
	albedo.xyz *= i.vertexColor;
#endif
	alpha *= i.vertexColor.a * g_flAlpha2;

#if MOSS
	{
#if BUMPMAP == 2
		float3 vMossNormal = mul( normalize( g_vBumpBasis[0]*vNormal.x + g_vBumpBasis[1]*vNormal.y + g_vBumpBasis[2]*vNormal.z ), i.tangentSpaceTranspose );
#elif BUMPMAP
		float3 vMossNormal = mul( vNormal.xyz, i.tangentSpaceTranspose );
#else
		float3 vMossNormal = normalize( i.tangentSpaceTranspose[2] );
#endif
		float flMossDot = max( dot( vMossNormal, normalize( g_MossRefDirection.xyz ) ), 0.0f );
		float flMoss = 0.0f;
		if ( flMossDot > g_MossParams.x )
		{
			flMoss = 1.0f;
		}
		else if ( flMossDot > g_MossParams.y )
		{
			flMoss = pow( abs( ( flMossDot - g_MossParams.y ) / ( g_MossParams.x - g_MossParams.y ) ), g_MossParams.z );
		}
		flMoss *= g_MossParams.w;
#if SEAMLESS
		float3 vMossCoords = baseTexCoords * g_MossRefDirection.w;
		float3 vMossColor = 0.0f;
		vMossColor += i.vertexColor.x * tex2D( mossSampler, vMossCoords.yz * float2( 1, -1 ) ).rgb;
		vMossColor += i.vertexColor.y * tex2D( mossSampler, vMossCoords.xz * float2( 1, -1 ) ).rgb;
		vMossColor += i.vertexColor.z * tex2D( mossSampler, vMossCoords.xy * float2( 1, -1 ) ).rgb;
#else
		float3 vMossColor = tex2D( mossSampler, baseTexCoords.xy * g_MossRefDirection.w ).rgb;
#endif
		albedo.rgb = lerp( albedo.rgb, vMossColor, flMoss );
	}
#endif

#if CASCADED_SHADOW_MAPPING && ( BUMPMAP == 0 )
	if ( lightmapColor1.a > 0.0f )
	{
		float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( vScreenUV, 0.0f, 0.0f ) ).x;
		float3 vSunLight = lightmapColor1.a * g_vCSMLightColor.rgb;
		lightmapColor1.rgb = lightmapColor1.rgb - vSunLight + vSunLight * flShadow;
	}
#endif

	float3 diffuseLighting;
	if ( bBumpmap )
	{
#if ( BUMPMAP == 2 )
		diffuseLighting = vNormal.x * lightmapColor1.rgb +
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
		diffuseLighting *= g_TintValuesAndLightmapScale.rgb;
		vNormal.xyz = normalize( g_vBumpBasis[0]*vNormal.x + g_vBumpBasis[1]*vNormal.y + g_vBumpBasis[2]*vNormal.z );
#else
		float3 dp;
		dp.x = saturate( dot( vNormal, g_vBumpBasis[0] ) );
		dp.y = saturate( dot( vNormal, g_vBumpBasis[1] ) );
		dp.z = saturate( dot( vNormal, g_vBumpBasis[2] ) );
		dp *= dp;
#if ( DETAIL_BLEND_MODE == TCOMBINE_SSBUMP_BUMP )
		dp *= 2*detailColor;
#endif
		diffuseLighting = dp.x * lightmapColor1.rgb +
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
		diffuseLighting *= g_TintValuesAndLightmapScale.rgb / sum;
#endif
	}
	else
	{
		diffuseLighting = lightmapColor1.rgb * g_TintValuesAndLightmapScale.rgb;
	}

#if CUBEMAP && BUMPMAP
	float3 worldSpaceNormal = mul( vNormal, i.tangentSpaceTranspose );
#elif CUBEMAP
	float3 worldSpaceNormal = normalize( mul( vNormal, i.tangentSpaceTranspose ) );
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
#if SEAMLESS
	float3 vSpecMap = 0.0f;
	vSpecMap += i.vertexColor.x * tex2D( specMapSampler, baseTexCoords.yz * float2( 1, -1 ) ).rgb;
	vSpecMap += i.vertexColor.y * tex2D( specMapSampler, baseTexCoords.xz * float2( 1, -1 ) ).rgb;
	vSpecMap += i.vertexColor.z * tex2D( specMapSampler, baseTexCoords.xy * float2( 1, -1 ) ).rgb;
	vSpecularColor = vSpecMap * vSpecularColor;
#else
	vSpecularColor = tex2D( specMapSampler, baseTexCoords.xy ).rgb * vSpecularColor;
#endif
#endif
	vLightBufferSpec *= vSpecularColor;
	float flSpecularNormalization = ( g_SpecularColorGloss.w + 8.0f ) / ( 8.0f * 3.14159265f );
	vLightBufferSpec *= flSpecularNormalization * specularFactor;
#endif
#if WARPLIGHTING && ( SEAMLESS == 0 )
	float len = 0.5 * length( diffuseLighting );
	diffuseLighting *= 2.0 * tex2D( WarpLightingSampler, float2( len, 0 ) );
#endif

	diffuseLighting += vLightBufferDiff.rgb;

	float3 diffuseComponent = albedo.xyz * diffuseLighting;

	if ( SELFILLUM )
	{
		float3 selfIllumComponent = g_SelfIllumTint.rgb * albedo.xyz;
		diffuseComponent = lerp( diffuseComponent, selfIllumComponent, baseColor.a );
	}


	float3 specularLighting = float3( 0.0f, 0.0f, 0.0f );
	float fresnel = 1.0f;
#if CUBEMAP
	if ( bCubemap )
	{
		float3 worldVertToEyeVector = g_EyePos - i.worldPos_projPosZ.xyz;
		float3 reflectVect = CalcReflectionVectorUnnormalized( worldSpaceNormal, worldVertToEyeVector );

		float3 eyeVect = normalize( worldVertToEyeVector );
		fresnel = 1.0 - dot( worldSpaceNormal, eyeVect );
		fresnel = pow( fresnel, 5.0 );
		fresnel = fresnel * g_OneMinusFresnelReflection + g_FresnelReflection;

		float3 vPositionWS = clamp( i.worldPos_projPosZ.xyz, g_EnvmapParallaxBoxMin.xyz, g_EnvmapParallaxBoxMax.xyz );
		float3 vFirstPlane = ( g_EnvmapParallaxBoxMin.xyz - vPositionWS ) / reflectVect;
		float3 vSecondPlane = ( g_EnvmapParallaxBoxMax.xyz - vPositionWS ) / reflectVect;
		float3 vFurthestPlane = max( vFirstPlane, vSecondPlane );
		float flDistance = min( vFurthestPlane.x, min( vFurthestPlane.y, vFurthestPlane.z ) );
		reflectVect = vPositionWS + reflectVect * flDistance - g_EnvmapParallaxOrigin.xyz;

		specularLighting = ENV_MAP_SCALE * texCUBE( EnvmapSampler, reflectVect );
		specularLighting *= specularFactor;
		specularLighting *= g_EnvmapTint;
#if FANCY_BLENDING == 0
		float3 specularLightingSquared = specularLighting * specularLighting;
		specularLighting = lerp( specularLighting, specularLightingSquared, g_EnvmapContrast );
		float3 greyScale = dot( specularLighting, float3( 0.299f, 0.587f, 0.114f ) );
		specularLighting = lerp( greyScale, specularLighting, g_EnvmapSaturation );
#endif
		specularLighting *= fresnel;
	}
#endif

#if LIGHTBUFFER_QUALITY != 0
	specularLighting += vLightBufferSpec * fresnel;
#endif


	float3 result = diffuseComponent + specularLighting;


	bool bWriteDepthToAlpha = ( WRITE_DEPTH_TO_DESTALPHA != 0 ) && ( WRITEWATERFOGTODESTALPHA == 0 );

	float fogFactor = CalcPixelFogFactor( PIXELFOGTYPE, g_FogParams, g_EyePos.z, i.worldPos_projPosZ.z, i.worldPos_projPosZ.w );

#if WRITEWATERFOGTODESTALPHA && ( PIXELFOGTYPE == PIXEL_FOG_TYPE_HEIGHT )
	alpha = fogFactor;
#endif

	return FinalOutput( float4( result.rgb, alpha ), fogFactor, PIXELFOGTYPE, TONEMAP_SCALE_LINEAR, bWriteDepthToAlpha, i.worldPos_projPosZ.w );
}
