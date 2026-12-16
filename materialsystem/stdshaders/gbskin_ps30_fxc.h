#include "common_vertexlitgeneric_dx9.h"

const float4 g_SelfIllumTint_and_DetailBlendFactor	: register( c0 );
const float4 g_DiffuseModulation					: register( c1 );
const float4 g_EnvmapTint_ShadowTweaks				: register( c2 );
const float4 g_SelfIllumScaleBiasExpBrightness		: register( c3 );
const float3 cAmbientCube[6]						: register( c4 );
const float4 g_EnvMapFresnel						: register( c10 );
const float4 g_EyePos_SpecExponent					: register( c11 );
const float4 g_FogParams							: register( c12 );
const float4 g_FlashlightAttenuationFactors_RimMask	: register( c13 );
const float4 g_FlashlightPos_RimBoost				: register( c14 );
const float4 g_CamParams							: register( c15 );
const float4 g_FresnelSpecParams					: register( c19 );
PixelShaderLightInfo cLightInfo[3]					: register( c20 );
const float4 g_SpecularRimParams					: register( c26 );
const float4 g_ShaderControls						: register( c27 );
const float4 g_ParallaxParms						: register( c41 );
const int2 g_ParallaxSamples						: register( c42 );
const float4 g_EnvmapParallaxOrigin					: register( c48 );
const float4 g_EnvmapParallaxBoxMin					: register( c49 );
const float4 g_EnvmapParallaxBoxMax					: register( c50 );
const float4 g_vCSMLightColor					: register( c64 );
const float4 g_MaterialDirectionalLightMask			: register( c65 );
const float4 g_MossRefDirection						: register( c98 );
const float4 g_MossParams							: register( c99 );
const float4 g_VertexLightingData					: register( c128 );

#define	g_fRimBoost						g_FlashlightPos_RimBoost.w
#define g_FresnelRanges					g_FresnelSpecParams.xyz
#define g_SpecularBoost					g_FresnelSpecParams.w
#define g_SpecularTint					g_SpecularRimParams.xyz
#define g_RimExponent					g_SpecularRimParams.w
#define g_RimMaskControl				g_FlashlightAttenuationFactors_RimMask.x
#define g_WebBurnFactor					g_FlashlightAttenuationFactors_RimMask.y
#define g_WebGlowThreshold				g_FlashlightAttenuationFactors_RimMask.z
#define g_WebGlowColor					g_FlashlightPos_RimBoost.xyz
#define g_SelfIllumMaskControl			g_EnvMapFresnel.w
#define g_fBaseMapAlphaPhongMask		g_ShaderControls.x
#define g_fTintReplacementControl		g_ShaderControls.z
#define g_fInvertPhongMask				g_ShaderControls.w

sampler BaseTextureSampler		: register( s0 );
sampler SpecularWarpSampler		: register( s1 );
sampler DiffuseWarpSampler		: register( s2 );
sampler NormalMapSampler		: register( s3 );
sampler LightBufferDiff			: register( s4 );
sampler LightBufferSpec			: register( s5 );
sampler NormalizeRandRotSampler	: register( s6 );
#if ( LIGHTBUFFER_QUALITY != 0 ) && RIMLIGHT
sampler LightBufferBuff3			: register( s6 );
#endif
sampler SpecExponentSampler		: register( s7 );
sampler EnvmapSampler			: register( s8 );
#if WRINKLEMAP
sampler WrinkleSampler			: register( s9 );
sampler StretchSampler			: register( s10 );
sampler NormalWrinkleSampler	: register( s11 );
sampler NormalStretchSampler	: register( s12 );
#endif
#if POM
sampler HeightMapSampler		: register( s9 );
#endif
#if MOSS
sampler mossSampler				: register( s10 );
#endif
#if WEBBURN
sampler WebBurnMaskSampler		: register( s11 );
#endif
#if DETAILTEXTURE
sampler DetailSampler			: register( s13 );
#endif
sampler SelfIllumMaskSampler	: register( s14 );
sampler CSMDepthAtlasSampler	: register( s15 );

struct PS_INPUT
{
	float4 baseTexCoord_detailTexCoord	: TEXCOORD0;
	float4 lightAtten					: TEXCOORD1;
	float4 worldTangentS_wrinkle		: TEXCOORD2;
	float3 worldTangentT				: TEXCOORD3;
	float3 worldNormal					: TEXCOORD4;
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
	bool bWrinkleMap = WRINKLEMAP ? true : false;
	bool bDoDiffuseWarp = LIGHTWARPTEXTURE ? true : false;
	bool bDoSpecularWarp = PHONGWARPTEXTURE ? true : false;
	bool bSelfIllum = SELFILLUM ? true : false;
	bool bDoRimLighting = RIMLIGHT ? true : false;
	bool bCubemap = CUBEMAP ? true : false;
	bool bBlendTintByBaseAlpha = BLENDTINTBYBASEALPHA ? true : false;

	float3 vWorldPos = i.worldPos_projPosZ.xyz;
	float flProjZ = i.worldPos_projPosZ.w;
	float2 vBaseTexCoord = i.baseTexCoord_detailTexCoord.xy;

#if POM
	{
		float3 vViewWS = normalize( vWorldPos - g_EyePos_SpecExponent.xyz );
		float3 vNormalWS = normalize( i.worldNormal );
		float3 vViewTS = float3( dot( vViewWS, i.worldTangentS_wrinkle.xyz ), dot( vViewWS, i.worldTangentT ), dot( vViewWS, i.worldNormal ) );
		vBaseTexCoord = ParallaxOcclusionMap( vBaseTexCoord, vViewTS, vViewWS, vNormalWS );
	}
#endif

#if WRINKLEMAP
	float flWrinkleAmount = saturate( -i.worldTangentS_wrinkle.w );
	float flStretchAmount = saturate(  i.worldTangentS_wrinkle.w );
	float flTextureAmount = 1.0f - flWrinkleAmount - flStretchAmount;
#endif

	float4 baseColor = tex2D( BaseTextureSampler, vBaseTexCoord );
#if WRINKLEMAP
	float4 wrinkleColor = tex2D( WrinkleSampler, vBaseTexCoord );
	float4 stretchColor = tex2D( StretchSampler, vBaseTexCoord );
	baseColor.rgb = flTextureAmount * baseColor + flWrinkleAmount * wrinkleColor + flStretchAmount * stretchColor;
#endif

#if DETAILTEXTURE
	float4 detailColor = tex2D( DetailSampler, i.baseTexCoord_detailTexCoord.zw );
	baseColor = TextureCombine( baseColor, detailColor, DETAIL_BLEND_MODE, g_SelfIllumTint_and_DetailBlendFactor.w );
#endif

	float fogFactor = CalcPixelFogFactor( PIXELFOGTYPE, g_FogParams, g_EyePos_SpecExponent.z, vWorldPos.z, flProjZ );

	float3 worldSpaceNormal, tangentSpaceNormal;
	float fSpecMask = 1.0f;
	float4 normalTexel = tex2D( NormalMapSampler, vBaseTexCoord );
#if WRINKLEMAP
	float4 wrinkleNormal = tex2D( NormalWrinkleSampler, vBaseTexCoord );
	float4 stretchNormal = tex2D( NormalStretchSampler, vBaseTexCoord );
	normalTexel = flTextureAmount * normalTexel + flWrinkleAmount * wrinkleNormal + flStretchAmount * stretchNormal;
#endif

#if ( FASTPATH_NOBUMP == 0 )
	tangentSpaceNormal = lerp( 2.0f * normalTexel.xyz - 1.0f, float3( 0, 0, 1 ), g_fBaseMapAlphaPhongMask );
	fSpecMask = lerp( normalTexel.a, baseColor.a, g_fBaseMapAlphaPhongMask );
#else
	tangentSpaceNormal = float3( 0, 0, 1 );
	fSpecMask = baseColor.a;
#endif

	worldSpaceNormal = normalize( mul( tangentSpaceNormal, float3x3( i.worldTangentS_wrinkle.xyz, i.worldTangentT, i.worldNormal ) ) );

	float3 vSpecularTint = 1;
	float fRimMask = 0;
	float fSpecExp = 1;

#if ( FASTPATH_NOBUMP == 0 )
	float4 vSpecExpMap = tex2D( SpecExponentSampler, vBaseTexCoord );

	fRimMask = lerp( 1.0f, vSpecExpMap.a, g_RimMaskControl );

#if ( PHONG_USE_EXPONENT_FACTOR )
	fSpecExp = ( 1.0f + g_EyePos_SpecExponent.w * vSpecExpMap.r );
#else
	fSpecExp = ( g_EyePos_SpecExponent.w >= 0.0 ) ? g_EyePos_SpecExponent.w : ( 1.0f + 149.0f * vSpecExpMap.r );
#endif

	vSpecularTint = lerp( float3( 1.0f, 1.0f, 1.0f ), baseColor.rgb, vSpecExpMap.g );
	vSpecularTint = ( g_SpecularTint.r >= 0.0 ) ? g_SpecularTint.rgb : vSpecularTint;
#else
	fSpecExp = max( g_EyePos_SpecExponent.w, 0 );
#endif

	float3 vEyeDir = normalize( g_EyePos_SpecExponent.xyz - vWorldPos );
	float fFresnelRanges = Fresnel( worldSpaceNormal, vEyeDir, g_FresnelRanges );
	float fRimFresnel = Fresnel4( worldSpaceNormal, vEyeDir );

	float2 vScreenUV = i.vPos.xy * g_CamParams.xy + g_CamParams.wz;
	float4 vLightBufferDiff = tex2D( LightBufferDiff, vScreenUV );
#if ( LIGHTBUFFER_QUALITY != 0 )
	float3 vLightBufferSpec;
#if ( LIGHTBUFFER_QUALITY == 1 )
	vLightBufferSpec = float3( vLightBufferDiff.a, tex2D( LightBufferSpec, vScreenUV ).xy );
#else
	vLightBufferSpec = tex2D( LightBufferSpec, vScreenUV ).rgb;
#endif
#endif
	float3 vReflect = 2 * worldSpaceNormal * dot( worldSpaceNormal, vEyeDir ) - vEyeDir;
	float4 vLightAtten = i.lightAtten;
#if CASCADED_SHADOW_MAPPING
	float flShadow = tex2Dlod( CSMDepthAtlasSampler, float4( vScreenUV, 0.0f, 0.0f ) ).x;
#endif

#if STATIC_LIGHTING
	int nStaticLightMode = (int)g_VertexLightingData.x;
	float3 vBasis0, vBasis1, vBasis2;
	[branch] if ( nStaticLightMode == 1 )
	{
		vBasis0 = float3( 0.0f, 0.816496611f, 0.577350259f );
		vBasis1 = float3( -0.707106769f, -0.408248305f, 0.577350259f );
		vBasis2 = float3( 0.707106769f, -0.408248305f, 0.577350259f );
	}
	else
	[branch] if ( nStaticLightMode == 2 )
	{
		float3 vN = i.worldNormal;
		vN.x += ( vN.x >= 0.0f ) ? 0.0009765625f : -0.0009765625f;
		float3 vT = normalize( cross( vN, float3( -vN.y, vN.x, 0.0f ) ) );
		float3 vB = cross( vN, vT );
		float3x3 mBasis = float3x3( vT, vB, vN );
		vBasis0 = mul( float3( 0.816496611f, 0.0f, 0.577350259f ), mBasis );
		vBasis1 = mul( float3( -0.408248305f, 0.707106769f, 0.577350259f ), mBasis );
		vBasis2 = mul( float3( -0.408248305f, -0.707106769f, 0.577350259f ), mBasis );
	}
	else
	{
		vBasis0 = 0.0f;
		vBasis1 = 0.0f;
		vBasis2 = 0.0f;
	}

	float4 vStaticLight;
	float flStaticWeight;
	[branch] if ( nStaticLightMode == 0 )
	{
		float3 vN = normalize( tangentSpaceNormal );
		vStaticLight = ( saturate( dot( float3( 0.801783741f, 0.534522474f, 0.267261237f ), vN ) ) + 0.732738733f + saturate( vN.z ) ) * 0.5f * i.staticLight0;
		flStaticWeight = 1.0f;
	}
	else
	{
		float3 vN = ( nStaticLightMode == 1 ) ? tangentSpaceNormal : worldSpaceNormal;
		float3 vWeights = saturate( float3( dot( vN, vBasis0 ), dot( vN, vBasis1 ), dot( vN, vBasis2 ) ) );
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
		cAmbientCube, NormalizeRandRotSampler, 4, cLightInfo, true,
		false, 1.0f,
		bDoDiffuseWarp, DiffuseWarpSampler );
#if STATIC_LIGHTING
	diffuseLighting += vStaticLight.rgb * flStaticNorm;
#endif

	float3 envMapColor = float3( 0.0f, 0.0f, 0.0f );
	if ( bCubemap )
	{
#if ( SELFILLUMFRESNEL == 1 )
		float fEnvMapMask = lerp( baseColor.a, g_fInvertPhongMask, g_EnvmapTint_ShadowTweaks.w );
#else
		float fEnvMapMask = lerp( baseColor.a, fSpecMask, g_EnvmapTint_ShadowTweaks.w );
#endif

		float3 vPositionWS = clamp( vWorldPos, g_EnvmapParallaxBoxMin.xyz, g_EnvmapParallaxBoxMax.xyz );
		float3 vFirstPlane = ( g_EnvmapParallaxBoxMin.xyz - vPositionWS ) / vReflect;
		float3 vSecondPlane = ( g_EnvmapParallaxBoxMax.xyz - vPositionWS ) / vReflect;
		float3 vFurthestPlane = max( vFirstPlane, vSecondPlane );
		float flDistance = min( vFurthestPlane.x, min( vFurthestPlane.y, vFurthestPlane.z ) );
		float3 vParallaxReflect = vPositionWS + vReflect * flDistance - g_EnvmapParallaxOrigin.xyz;

		envMapColor = ( ENV_MAP_SCALE *
						lerp( 1, fFresnelRanges, g_EnvMapFresnel.x ) *
						lerp( fEnvMapMask, 1 - fEnvMapMask, g_fInvertPhongMask ) ) *
						texCUBE( EnvmapSampler, vParallaxReflect ) *
						g_EnvmapTint_ShadowTweaks.xyz;
	}

	float3 specularLighting = float3( 0.0f, 0.0f, 0.0f );
	float3 rimLighting = float3( 0.0f, 0.0f, 0.0f );

	float3 albedo = baseColor.rgb;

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
	float3 vMossColor = tex2D( mossSampler, vBaseTexCoord ).rgb;
#endif
	albedo = lerp( albedo, vMossColor, flMoss );
#endif

#if STATIC_LIGHTING
	if ( nStaticLightMode == 0 )
	{
		specularLighting = 0.0f;
	}
	else
	{
		float3 vN = worldSpaceNormal;
		float3 vE = vEyeDir;
		[branch] if ( nStaticLightMode == 1 )
		{
			vE = float3( dot( vEyeDir, i.worldTangentS_wrinkle.xyz ), dot( vEyeDir, i.worldTangentT ), dot( vEyeDir, i.worldNormal ) );
			vN = tangentSpaceNormal;
		}
		float3 vLuminance = float3( dot( i.staticLight0.rgb, float3( 0.2125f, 0.7154f, 0.0721f ) ) + 6.10351563e-005f,
									dot( i.staticLight1.rgb, float3( 0.2125f, 0.7154f, 0.0721f ) ) + 6.10351563e-005f,
									dot( i.staticLight2.rgb, float3( 0.2125f, 0.7154f, 0.0721f ) ) + 6.10351563e-005f );
		float3 vDominantDir = normalize( vLuminance.x * vBasis0 + vLuminance.y * vBasis1 + vLuminance.z * vBasis2 );
		float3 vL = normalize( lerp( vN, vDominantDir, 1.36602545f ) );
		float3 vWeights = saturate( float3( dot( vL, vBasis0 ), dot( vL, vBasis1 ), dot( vL, vBasis2 ) ) );
		vWeights *= vWeights;
		float flWeightSum = dot( vWeights, 1.0f );
		float4 vStaticColor = vWeights.x * i.staticLight0 + vWeights.y * i.staticLight1 + vWeights.z * i.staticLight2;
		float3 vColor = vStaticColor.rgb * g_VertexLightingData.y;
#if CASCADED_SHADOW_MAPPING
		vColor -= vStaticColor.a * g_vCSMLightColor.rgb * ( 1.0f - flShadow );
#endif
		vColor /= flWeightSum;
		float flNdotL = saturate( dot( vL, vN ) );
		vColor *= 1.0f - 0.422649741f * flNdotL;
		float3 vStaticReflect = 2 * vN * dot( vN, vE ) - vE;
		float flSpec = pow( saturate( dot( vStaticReflect, vL ) ), fSpecExp );
		float3 vSpec = flSpec;
		if ( bDoSpecularWarp )
			vSpec *= tex2D( SpecularWarpSampler, float2( flSpec, fFresnelRanges ) ).rgb;
		specularLighting = vColor * ( flNdotL * vSpec );
		if ( bDoRimLighting )
			rimLighting = vColor * ( flNdotL * pow( saturate( dot( vStaticReflect, vL ) ), g_RimExponent ) );
	}
#else
	PixelShaderDoSpecularLighting( vWorldPos, worldSpaceNormal,
		fSpecExp, vEyeDir, vLightAtten,
		4, cLightInfo, false, 1.0f, bDoSpecularWarp,
		SpecularWarpSampler, fFresnelRanges, bDoRimLighting, g_RimExponent,
		specularLighting, rimLighting );
#endif
#if ( LIGHTBUFFER_QUALITY != 0 ) && RIMLIGHT
	rimLighting += tex2D( LightBufferBuff3, vScreenUV ).rgb;
#endif


#if ( LIGHTBUFFER_QUALITY != 0 )
	float flSpecularNormalization = ( fSpecExp + 8.0f ) / ( 8.0f * 3.14159265f );
	specularLighting += vLightBufferSpec * flSpecularNormalization;
#endif

	if ( !bDoSpecularWarp )
		fSpecMask *= fFresnelRanges;

	specularLighting *= fSpecMask * g_SpecularBoost;

	if ( bBlendTintByBaseAlpha )
	{
		float3 tintedColor = albedo * g_DiffuseModulation.rgb;
		tintedColor = lerp( tintedColor, g_DiffuseModulation.rgb, g_fTintReplacementControl );
		albedo = lerp( albedo, tintedColor, baseColor.a );
	}
	else
	{
		albedo = albedo * g_DiffuseModulation.rgb;
	}

	diffuseLighting += vLightBufferDiff.rgb;

	float3 diffuseComponent = albedo * diffuseLighting;
	if ( bSelfIllum )
	{
#if ( SELFILLUMFRESNEL == 1 )
		float3 vVertexNormal = normalize( float3( i.worldTangentS_wrinkle.z, i.worldTangentT.z, i.worldNormal.z ) );
		float flSelfIllumFresnel = ( pow( saturate( dot( vVertexNormal.xyz, vEyeDir.xyz ) ), g_SelfIllumScaleBiasExpBrightness.z ) * g_SelfIllumScaleBiasExpBrightness.x ) + g_SelfIllumScaleBiasExpBrightness.y;
		diffuseComponent = lerp( diffuseComponent, g_SelfIllumTint_and_DetailBlendFactor.rgb * albedo * g_SelfIllumScaleBiasExpBrightness.w, baseColor.a * saturate( flSelfIllumFresnel ) );
#else
		float3 vSelfIllumMask = tex2D( SelfIllumMaskSampler, vBaseTexCoord );
		vSelfIllumMask = lerp( baseColor.aaa, vSelfIllumMask, g_SelfIllumMaskControl );
		diffuseComponent = lerp( diffuseComponent, g_SelfIllumTint_and_DetailBlendFactor.rgb * albedo, vSelfIllumMask );
#endif

		diffuseComponent = max( 0.0f, diffuseComponent );
	}

#if DETAILTEXTURE
	diffuseComponent = TextureCombinePostLighting( diffuseComponent, detailColor, DETAIL_BLEND_MODE, g_SelfIllumTint_and_DetailBlendFactor.w );
#endif

	if ( bDoRimLighting )
	{
		float fRimMultiply = fRimMask * fRimFresnel;
		rimLighting *= fRimMultiply;
		specularLighting = max( specularLighting, rimLighting );
		specularLighting += ( PixelShaderAmbientLight( vEyeDir, cAmbientCube ) * g_fRimBoost ) * saturate( fRimMultiply * worldSpaceNormal.z );
	}

	float3 result = specularLighting * vSpecularTint + envMapColor + diffuseComponent;

#if WRITEWATERFOGTODESTALPHA && ( PIXELFOGTYPE == PIXEL_FOG_TYPE_HEIGHT )
	float alpha = fogFactor;
#else
	float alpha = g_DiffuseModulation.a;
	if ( !bSelfIllum && !bBlendTintByBaseAlpha )
	{
		alpha = lerp( baseColor.a * alpha, alpha, g_fBaseMapAlphaPhongMask );
	}
#endif

#if WEBBURN
	float flWebMask = tex2D( WebBurnMaskSampler, vBaseTexCoord ).x;
	alpha *= flWebMask + 1.0f - g_WebBurnFactor;
	float flGlow = saturate( 1.0f - alpha / g_WebGlowThreshold ) * g_WebBurnFactor;
	result = result * 0.2f + lerp( result, g_WebGlowColor, flGlow ) * 0.8f;
#endif

	bool bWriteDepthToAlpha = ( WRITE_DEPTH_TO_DESTALPHA != 0 ) && ( WRITEWATERFOGTODESTALPHA == 0 );

	return FinalOutput( float4( result, alpha ), fogFactor, PIXELFOGTYPE, TONEMAP_SCALE_LINEAR, bWriteDepthToAlpha, flProjZ );
}
