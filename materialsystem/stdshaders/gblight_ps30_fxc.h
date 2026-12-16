#include "common_ps_fxc.h"

const float4 lightWorldPosRange				: register( c8 );
const float4 lightColSpec					: register( c9 );
const float4 ambientColTheta				: register( c10 );
const float4 spotDirPhi						: register( c11 );
const float4 gOldFalloffParams				: register( c12 );
const float4 gTexCookieParams				: register( c13 );
const float4x4 matLightSpace				: register( c14 );
const float4x4 matShadow[6]					: register( c18 );
const float4 uvOffsets[6]					: register( c42 );
const float4 gShadowRad1234				: register( c48 );
const float4 gShadowRad56_AngoFF_NOff		: register( c49 );
const float4 viewSize						: register( c50 );
const float4 g_eyePos						: register( c51 );
const float4x4 matCamProjToWorld			: register( c52 );
const float4x4 matCamProjToWorld_viewmodel	: register( c56 );

sampler texDepth				: register( s0 );
sampler texNormal				: register( s1 );
sampler texWarp					: register( s2 );
sampler texShadowMap			: register( s3 );
#if LIGHT_TYPE == 0
samplerCUBE texLight			: register( s4 );
#else
sampler2D texLight				: register( s4 );
#endif
sampler texWarpAtlas			: register( s5 );
sampler texNoise				: register( s6 );

#if ( SHADOW_FILTER_QUALITY == 2 ) && ( LIGHT_TYPE == 0 )
#define SHADOW_TAPS 8
#elif ( SHADOW_FILTER_QUALITY == 3 ) && ( LIGHT_TYPE != 0 )
#define SHADOW_TAPS 32
#elif SHADOW_FILTER_QUALITY >= 2
#define SHADOW_TAPS 16
#endif

#if SHADOW_TAPS == 8
static const float2 g_vPoissonDisk8[8] =
{
	float2( -0.803437829f, 0.288911372f ),
	float2( 0.882345557f, -0.423551828f ),
	float2( 0.479889899f, 0.840659618f ),
	float2( -0.308189154f, -0.916656077f ),
	float2( 0.114091843f, 0.00366157969f ),
	float2( -0.288986415f, 0.905921698f ),
	float2( -0.845790803f, -0.434861779f ),
	float2( 0.950358629f, 0.274214864f )
};
#elif SHADOW_TAPS == 16
static const float2 g_vPoissonDisk16[16] =
{
	float2( -0.276580513f, -0.895099044f ),
	float2( 0.333147943f, 0.914120197f ),
	float2( -0.899915755f, 0.214649588f ),
	float2( 0.836315811f, -0.279601663f ),
	float2( -0.0644135401f, 0.0580455773f ),
	float2( -0.502193332f, 0.799345851f ),
	float2( 0.346907556f, -0.931519508f ),
	float2( -0.677854478f, -0.405552685f ),
	float2( 0.766015887f, 0.399123669f ),
	float2( 0.160231858f, -0.389214694f ),
	float2( 0.262996703f, 0.437560022f ),
	float2( -0.446154892f, 0.351479262f ),
	float2( -0.0590224117f, 0.725566626f ),
	float2( 0.458604544f, -0.100726888f ),
	float2( 0.526964843f, -0.54029727f ),
	float2( -0.234685481f, -0.362843007f )
};
#elif SHADOW_TAPS == 32
static const float2 g_vPoissonDisk32[32] =
{
	float2( -0.975401998f, -0.071138598f ),
	float2( -0.920346975f, -0.411419988f ),
	float2( -0.883907974f, 0.217871994f ),
	float2( -0.884518027f, 0.568041027f ),
	float2( -0.811945021f, 0.905210018f ),
	float2( -0.792473972f, -0.779962003f ),
	float2( -0.614856005f, 0.386577994f ),
	float2( -0.580859005f, -0.208776996f ),
	float2( -0.537949979f, 0.716665983f ),
	float2( -0.515426993f, 0.0899991021f ),
	float2( -0.454634011f, -0.707938015f ),
	float2( -0.420942008f, 0.991271973f ),
	float2( -0.261146992f, 0.588487983f ),
	float2( -0.211218998f, 0.114840999f ),
	float2( -0.146336004f, -0.259193987f ),
	float2( -0.139439002f, -0.888668001f ),
	float2( 0.0116886003f, 0.326395005f ),
	float2( 0.0380566008f, 0.625477016f ),
	float2( 0.0625934973f, -0.508530021f ),
	float2( 0.125584006f, 0.0469068997f ),
	float2( 0.169468999f, -0.997253001f ),
	float2( 0.320596993f, 0.291054994f ),
	float2( 0.359171987f, -0.633717f ),
	float2( 0.435712993f, -0.250831991f ),
	float2( 0.507797003f, -0.916562021f ),
	float2( 0.545763016f, 0.730216026f ),
	float2( 0.568589985f, 0.116549999f ),
	float2( 0.743156016f, -0.505173028f ),
	float2( 0.736442029f, -0.189733997f ),
	float2( 0.843562007f, 0.357035995f ),
	float2( 0.86541301f, 0.763725996f ),
	float2( 0.872004986f, -0.926999986f )
};
#endif

struct PS_INPUT
{
	float2 vPos							: VPOS;
};

struct PS_OUTPUT
{
	float4 vColor0						: COLOR0;
#if LIGHTBUFFER_QUALITY > 0
	float4 vColor1						: COLOR1;
	float4 vColor2						: COLOR2;
#endif
};

float3 DecodeNormal( float4 vNormalTexel )
{
#if GBUFFER_QUALITY == 2
	return normalize( vNormalTexel.xyz * 2.0f - 1.0f );
#else
	float2 vEncoded = saturate( vNormalTexel.xy ) * 2.0f - 1.0f;
	float3 vPole = float3( 0.0f, 0.0f, vEncoded.y >= 0.0f ? 1.0f : -1.0f );
	float flSinTheta = sqrt( 1.0f - vEncoded.y * vEncoded.y );
	float flSinPhi, flCosPhi;
	sincos( vEncoded.x * 3.1415927f, flSinPhi, flCosPhi );
	float3 vNormal = float3( flCosPhi * flSinTheta, flSinPhi * flSinTheta, vEncoded.y );
	if ( vEncoded.y * vEncoded.y > 0.999938965f )
	{
		vNormal = vPole;
	}
	return normalize( vNormal );
#endif
}

float ShadowTap( float4 vCoord, float4 vOffset, float flTexel )
{
	return tex2Dlod( texShadowMap, vCoord + vOffset * flTexel ).x;
}

float2 WarpAtlasCoord( float flRow, float flCol, float2 vLerp )
{
	return float2( lerp( flCol * 0.125f, ( flCol + 1.0f ) * 0.125f, vLerp.x ),
				   lerp( flRow * 0.125f, ( flRow + 1.0f ) * 0.125f, vLerp.y ) );
}

PS_OUTPUT main( PS_INPUT i )
{
	PS_OUTPUT o;

#if INSIDE_TYPE == 2
	o.vColor0 = float4( normalize( lightColSpec.rgb ), 1.0f );
	return o;
#endif

	float3 vScreen = ( i.vPos.xyx + 0.5f ) * viewSize.xyx;
	float2 vTexCoord = vScreen.xy;

	float flDepth = tex2D( texDepth, vTexCoord ).x;
	float4 vNormalTexel = tex2D( texNormal, vTexCoord );
#if GBUFFER_QUALITY > 0
	float4 vWarpTexel = tex2D( texWarp, vTexCoord );
#if GBUFFER_QUALITY == 2
	float flSpecExp = vNormalTexel.w * 255.0f;
	float flRimExp = vWarpTexel.w * 255.0f;
	int nWarp = (int)( vWarpTexel.x * 255.0f );
	float flWarp2 = floor( vWarpTexel.y * 255.0f );
#else
	float flSpecExp = vNormalTexel.z * 255.0f;
	float flRimExp = vNormalTexel.w * 255.0f;
	int nWarp = (int)( vWarpTexel.x * 255.0f );
	float flWarp2 = (int)( vWarpTexel.y * 255.0f );
#endif
	bool bViewModel = saturate( flWarp2 - 63 ) != 0;
	if ( bViewModel )
		flWarp2 -= 64;
#endif

	float4 vProjPos;
	vProjPos.xyw = vScreen * float3( 2.0f, -2.0f, 0.0f ) + float3( -1.0f, 1.0f, 1.0f );
	vProjPos.z = 1.0f - flDepth;
	float3 vNormal = DecodeNormal( vNormalTexel );

#if GBUFFER_QUALITY > 0
	float4 vWorldPos = bViewModel ? mul( vProjPos, matCamProjToWorld_viewmodel ) : mul( vProjPos, matCamProjToWorld );
#else
	float4 vWorldPos = mul( vProjPos, matCamProjToWorld );
#endif
	vWorldPos.xyz /= vWorldPos.w;

	float3 vLightDir = lightWorldPosRange.xyz - vWorldPos.xyz;
	float flDist = length( vLightDir );
	vLightDir /= flDist;

#if CLIP_RANGE_ENABLED
	clip( lightWorldPosRange.w - flDist );
#endif

	float flNdotL = dot( vLightDir, vNormal );
#if CLIP_DIR_ENABLED && ( LIGHTBUFFER_QUALITY == 0 )
	clip( flNdotL - 0.000001f );
#endif

#if LIGHTBUFFER_QUALITY > 0
	float flRawNdotL = flNdotL;
#endif
	flNdotL = saturate( flNdotL );

	float3 vColor = lightColSpec.rgb;
#if TEXTLIGHT
	float4 vLightSpacePos = mul( float4( vWorldPos.xyz, 1.0f ), matLightSpace );
#if LIGHT_TYPE == 0
	vColor = texCUBE( texLight, normalize( vLightSpacePos.xyz ) ).rgb * vColor;
#else
	float2 vCookieUV = vLightSpacePos.xy / vLightSpacePos.w * float2( 0.5f, -0.5f ) + 0.5f;
	float3 vCookie = tex2D( texLight, vCookieUV * gTexCookieParams.zw + gTexCookieParams.xy ).rgb;
#if LIGHT_TYPE == 2
	float flSpecCookie = vCookie.x * 0.9f;
	vCookie = vCookie * 0.9f + 0.1f;
#endif
	vColor = vCookie * vColor;
#endif
#endif

#if LIGHT_TYPE == 2
	float flAtten = saturate( ( dot( gOldFalloffParams.yz, float2( 10000.0f, 100.0f ) ) + gOldFalloffParams.w ) / ( flDist * flDist * gOldFalloffParams.y + flDist * gOldFalloffParams.z + gOldFalloffParams.w ) );
	flAtten *= saturate( ( flDist + 100.0f - lightWorldPosRange.w ) / ( lightWorldPosRange.w * -0.4f ) );
	float3 vLightColor = flAtten * vColor;
#else
	float flRatio = flDist / lightWorldPosRange.w;
	float flFalloff = max( 1.0f - flRatio * flRatio * flRatio * flRatio, 0.0f );
	float3 vLightColor = ( flFalloff * flFalloff / ( flDist * flDist + 1.0f ) ) * vColor;
#endif

#if SHADOW
	float3 vShadowWorld = vWorldPos.xyz + vNormal * gShadowRad56_AngoFF_NOff.w;
#if LIGHT_TYPE == 0
	float3 vShadowDir = normalize( vShadowWorld - lightWorldPosRange.xyz );
	float3 vAbs = abs( vShadowDir );
	float flFace = ( vAbs.x > vAbs.y && vAbs.x > vAbs.z ) ? ( vShadowDir.x >= 0.0f ? 0.0f : 1.0f ) :
				   ( ( vAbs.y > vAbs.x && vAbs.y > vAbs.z ) ? ( vShadowDir.y >= 0.0f ? 2.0f : 3.0f ) : ( vShadowDir.z >= 0.0f ? 4.0f : 5.0f ) );
	int nFace = flFace;
#else
	int nFace = 0;
#endif
	float4 vShadowPos = mul( float4( vShadowWorld, 1.0f ), matShadow[nFace] );
	vShadowPos.xyz /= vShadowPos.w;
	float2 vShadowUV = vShadowPos.xy * float2( 0.5f, -0.5f ) + 0.5f;
	vShadowUV = lerp( uvOffsets[nFace].xy, uvOffsets[nFace].zw, vShadowUV );
	float4 vShadowCoord = float4( vShadowUV, vShadowPos.z * float2( 1.0f, 0.0f ) );
#if SHADOW_FILTER_QUALITY == 0
	float flShadow = tex2Dlod( texShadowMap, vShadowCoord ).x;
#elif SHADOW_FILTER_QUALITY == 1
	float flTexel = g_eyePos.w;
	float4 vCorners = float4( ShadowTap( vShadowCoord, float4( 1.0f, 1.0f, 0.0f, 0.0f ), flTexel ),
							  ShadowTap( vShadowCoord, float4( -1.0f, 1.0f, 0.0f, 0.0f ), flTexel ),
							  ShadowTap( vShadowCoord, float4( 1.0f, -1.0f, 0.0f, 0.0f ), flTexel ),
							  ShadowTap( vShadowCoord, float4( -1.0f, -1.0f, 0.0f, 0.0f ), flTexel ) );
	float4 vEdges = float4( ShadowTap( vShadowCoord, float4( 1.0f, 0.0f, 0.0f, 0.0f ), flTexel ),
							ShadowTap( vShadowCoord, float4( -1.0f, 0.0f, 0.0f, 0.0f ), flTexel ),
							ShadowTap( vShadowCoord, float4( 0.0f, -1.0f, 0.0f, 0.0f ), flTexel ),
							ShadowTap( vShadowCoord, float4( 0.0f, 1.0f, 0.0f, 0.0f ), flTexel ) );
	float flShadow = dot( vCorners, 0.0625f ) + dot( vEdges, 0.125f ) + tex2Dlod( texShadowMap, vShadowCoord ).x * 0.25f;
#else
	int2 nNoise = (int2)i.vPos % 64;
	float2 vNoise = tex2Dlod( texNoise, float4( nNoise * 0.015625f, 0.0f, 0.0f ) ).xy * 2.0f - 1.0f;
	float flRadius[6] = { gShadowRad1234.x, gShadowRad1234.y, gShadowRad1234.z, gShadowRad1234.w, gShadowRad56_AngoFF_NOff.x, gShadowRad56_AngoFF_NOff.y };
	float flShadow = 0.0f;
#if SHADOW_TAPS == 8
	[unroll] for ( int k = 0; k < 8; k++ )
	{
		float2 vOffset = g_vPoissonDisk8[k];
#elif SHADOW_TAPS == 16
	[unroll] for ( int k = 0; k < 16; k++ )
	{
		float2 vOffset = g_vPoissonDisk16[k];
#else
	for ( int k = 0; k < 32; k++ )
	{
		float2 vOffset = g_vPoissonDisk32[k];
#endif
		float2 vRotated = float2( dot( vOffset, vNoise ), dot( vOffset, float2( -vNoise.y, vNoise.x ) ) );
		float2 vTapUV = clamp( vShadowUV + vRotated * flRadius[nFace], uvOffsets[nFace].xy, uvOffsets[nFace].zw );
		flShadow += tex2Dlod( texShadowMap, float4( vTapUV, vShadowCoord.zw ) ).x;
	}
	flShadow *= 1.0f / SHADOW_TAPS;
#endif
	vLightColor = lerp( ambientColTheta.rgb, vLightColor, flShadow );
#endif

#if LIGHT_TYPE != 0
	float flCosAngle = max( dot( spotDirPhi.xyz, -vLightDir ), 0.0f );
	float flSpot;
	if ( flCosAngle > ambientColTheta.w )
		flSpot = 1.0f;
	else if ( flCosAngle > spotDirPhi.w )
		flSpot = pow( abs( ( flCosAngle - spotDirPhi.w ) / ( ambientColTheta.w - spotDirPhi.w ) ), gShadowRad56_AngoFF_NOff.z );
	else
		flSpot = 0.0f;
	vLightColor *= flSpot;
#endif

#if LIGHTBUFFER_QUALITY > 0
	float flWarpU, flDiffuse;
	int nWarpIndex;
	[branch] if ( nWarp > 63 )
	{
		flWarpU = saturate( flRawNdotL * 0.5f + 0.5f );
		flDiffuse = flWarpU * flWarpU;
		nWarpIndex = nWarp - 66;
	}
	else
	{
		flWarpU = flNdotL;
		flDiffuse = flNdotL;
		nWarpIndex = nWarp - 2;
	}
	int nRow = (int)( nWarpIndex * 0.125f );
	int nCol = (int)( nWarpIndex % 8.0f );
	float3 vDiffuse = 2.0f * tex2D( texWarpAtlas, WarpAtlasCoord( nRow, nCol, float2( flWarpU, 0.5f ) ) ).rgb;
	if ( saturate( nWarpIndex + 1 ) <= 0 )
		vDiffuse = flDiffuse;
#if CLIP_DIR_ENABLED
	clip( vDiffuse - 0.000001f );
#endif

#if FORCE_DIFFUSE_ONLY
	o.vColor0 = float4( vDiffuse * vLightColor, LIGHTBUFFER_QUALITY == 2 ? 1.0f : 0.0f );
	o.vColor1 = 0.0f;
	o.vColor2 = 0.0f;
#if DEBUG_NORMALS
	o.vColor0.rgb = vNormal * 0.5f + 0.5f;
#endif
#ifdef GBLIGHT_TOGL
	o.vColor0 = max( o.vColor0, 0.0f );
#if LIGHTBUFFER_QUALITY > 0
	o.vColor1 = max( o.vColor1, 0.0f );
	o.vColor2 = max( o.vColor2, 0.0f );
#endif
#endif
	return o;
#endif

	float3 vEyeDir = g_eyePos.xyz - vWorldPos.xyz;
	float3 vView = normalize( vEyeDir );
	float3 vHalf = normalize( vEyeDir * rsqrt( dot( vEyeDir, vEyeDir ) ) + vLightDir );
	float3 vReflect = normalize( 2.0f * vNormal * dot( vNormal, vView ) - vView );
	float flRdotL = saturate( dot( vReflect, vLightDir ) );
	float flNdotH = saturate( dot( vNormal, vHalf ) );
	float3 vSpec = pow( flNdotH, flSpecExp );
	float flSpecIndex = max( flWarp2 - 1, 0.0f );
	float flSpecV = ( flSpecIndex >= 63 ) ? 7.875f : flSpecIndex * 0.125f;
	float flSpecRow = floor( flSpecV );
	float flSpecCol = floor( frac( flSpecV ) * 8.0f );
	float3 vSpecWarp = tex2D( texWarpAtlas, WarpAtlasCoord( flSpecRow, flSpecCol, float2( pow( flRdotL, flSpecExp ), vWarpTexel.z ) ) ).rgb;
	if ( saturate( flWarp2 ) > 0 )
		vSpec = vSpecWarp;
#if LIGHT_TYPE == 2
#if TEXTLIGHT
	vSpec *= flSpecCookie;
#endif
	float flRim = 0.0f;
#else
	float flRim = pow( flRdotL, flRimExp );
#endif

	float3 vSpecColor = vLightColor * lightColSpec.w * flNdotL;
	vSpec *= vSpecColor;
	o.vColor0.rgb = vDiffuse * vLightColor;
#if LIGHTBUFFER_QUALITY == 2
	o.vColor0.a = 1.0f;
	o.vColor1 = float4( vSpec, 1.0f );
#else
	o.vColor0.a = vSpec.r;
	o.vColor1 = float4( vSpec.gb, 0.0f, 0.0f );
#endif
	o.vColor2 = float4( flRim * vSpecColor, 1.0f );
#else
	o.vColor0 = float4( flNdotL * vLightColor, 1.0f );
#endif
#if DEBUG_NORMALS
	o.vColor0.rgb = vNormal * 0.5f + 0.5f;
#endif
#ifdef GBLIGHT_TOGL
	o.vColor0 = max( o.vColor0, 0.0f );
#if LIGHTBUFFER_QUALITY > 0
	o.vColor1 = max( o.vColor1, 0.0f );
	o.vColor2 = max( o.vColor2, 0.0f );
#endif
#endif
	return o;
}
