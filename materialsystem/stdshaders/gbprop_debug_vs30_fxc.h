#include "common_vs_fxc.h"

static const bool g_bSkinning		= SKINNING ? true : false;

const float4 cBaseTexCoordTransform[2]	 :  register( SHADER_SPECIFIC_CONST_0 );	// 0 & 1
const float4 cDetailTexCoordTransform[2] :  register( SHADER_SPECIFIC_CONST_4 );	// 4 & 5

#if TREESWAY
const float4 g_vMiscParams1						: register( SHADER_SPECIFIC_CONST_3 );
const float4 g_vMiscParams2						: register( SHADER_SPECIFIC_CONST_2 );
const float4 g_vMiscParams3						: register( SHADER_SPECIFIC_CONST_10 );
const float4 g_vMiscParams4						: register( SHADER_SPECIFIC_CONST_11 );

#define g_flTime					g_vMiscParams2.y
#define g_vWindDir					g_vMiscParams2.zw

#define g_flFastSwaySpeedScale		g_vMiscParams1.x
#define g_flScrumbleFalloffCurve	g_vMiscParams1.y
#define g_flSwayFalloffCurve		g_vMiscParams1.z
#define g_flScrumbleSpeed			g_vMiscParams1.w

#define g_flHeight					g_vMiscParams3.x
#define g_flStartHeight				g_vMiscParams3.y
#define g_flRadius					g_vMiscParams3.z
#define g_flStartRadius				g_vMiscParams3.w

#define g_flSwaySpeed				g_vMiscParams4.x
#define g_flSwayIntensity			g_vMiscParams4.y
#define g_flScrumbleWaveCount		g_vMiscParams4.z
#define g_flScrumbleIntensity		g_vMiscParams4.w

#define g_flWindSpeedLerpStart		cDetailTexCoordTransform[0].x
#define g_flWindSpeedLerpEnd		cDetailTexCoordTransform[0].y

#include "tree_sway.h"
#else
const float4 cMorphTargetTextureDim			: register( SHADER_SPECIFIC_CONST_10 );
const float4 cMorphSubrect					: register( SHADER_SPECIFIC_CONST_11 );

sampler2D morphSampler : register( s0 );
#endif

struct VS_INPUT
{
	float4 vPos				: POSITION;
	float4 vBoneWeights		: BLENDWEIGHT;
	float4 vBoneIndices		: BLENDINDICES;
	float4 vNormal			: NORMAL;
	float4 vStaticLight0	: COLOR1;
	float4 vStaticLight1	: COLOR2;
	float4 vStaticLight2	: COLOR3;
	float4 vTexCoord0		: TEXCOORD0;
	float4 vTexCoord2		: TEXCOORD2;
	float3 vTangentS		: TANGENT;
	float4 vUserData		: TANGENT;

	float3 vPosFlex			: POSITION1;
	float3 vNormalFlex		: NORMAL1;
	float vVertexID			: POSITION2;
};

struct VS_OUTPUT
{
	float4 projPos							: POSITION;
	float4 baseTexCoord_detailTexCoord		: TEXCOORD0;
	float4 lightAtten						: TEXCOORD1;
	float3 tangentSpaceTranspose0			: TEXCOORD2;
	float3 tangentSpaceTranspose1			: TEXCOORD3;
	float3 tangentSpaceTranspose2			: TEXCOORD4;
	float4 worldPos_projPosZ				: TEXCOORD5;
#if STATIC_LIGHTING
	float4 staticLight0						: COLOR0;
	float4 staticLight1						: COLOR1;
	float4 staticLight2						: COLOR2;
#endif
#if SEAMLESS
	float4 seamlessWeights					: COLOR3;
#endif
};

VS_OUTPUT main( const VS_INPUT v )
{
	VS_OUTPUT o = ( VS_OUTPUT )0;

	float4 vPosition = v.vPos;
	float3 vNormal;
	float4 vTangent;
	DecompressVertex_NormalTangent( v.vNormal, v.vUserData, vNormal, vTangent );

#if !MORPHING
	ApplyMorph( v.vPosFlex, v.vNormalFlex, vPosition.xyz, vNormal );
#else
	float4 vPosDelta, vNormalDelta;
	SampleMorphDelta2( morphSampler, cMorphTargetTextureDim.xyz, cMorphSubrect, v.vVertexID, vPosDelta, vNormalDelta );
	vPosition.xyz += vPosDelta.xyz;
	vNormal += vNormalDelta.xyz;
	vTangent.xyz = vNormalDelta.xyz;
#endif

#if TREESWAY
	vPosition.xyz = ComputeTreeSway( vPosition.xyz, g_flTime );
#endif

	float3 worldNormal, worldPos, worldTangentS, worldTangentT;
	SkinPositionNormalAndTangentSpace( g_bSkinning, vPosition, vNormal, vTangent,
		v.vBoneWeights, v.vBoneIndices, worldPos,
		worldNormal, worldTangentS, worldTangentT );

	worldNormal   = normalize( worldNormal );
	worldTangentS = normalize( worldTangentS );
	worldTangentT = normalize( worldTangentT );

#if MORPHING
	worldPos += worldNormal * 0.05f * v.vTexCoord2.z * cMorphTargetTextureDim.w;
#endif

	float4 vProjPos = mul( float4( worldPos, 1 ), cViewProj );
	o.projPos = vProjPos;
	vProjPos.z = dot( float4( worldPos, 1 ), cViewProjZ );
	o.worldPos_projPosZ = float4( worldPos, vProjPos.z );

#if SEAMLESS
	o.seamlessWeights.xyz = worldNormal * worldNormal;
#endif

#if STATIC_LIGHTING
	o.staticLight0 = v.vStaticLight0;
	o.staticLight1 = v.vStaticLight1;
	o.staticLight2 = v.vStaticLight2;
#endif

	o.lightAtten.x = GetVertexAttenForLight( worldPos, 0, true );
	o.lightAtten.y = GetVertexAttenForLight( worldPos, 1, true );
	o.lightAtten.z = GetVertexAttenForLight( worldPos, 2, true );
	o.lightAtten.w = GetVertexAttenForLight( worldPos, 3, true );

	o.baseTexCoord_detailTexCoord.x = dot( v.vTexCoord0, cBaseTexCoordTransform[0] );
	o.baseTexCoord_detailTexCoord.y = dot( v.vTexCoord0, cBaseTexCoordTransform[1] );
	o.baseTexCoord_detailTexCoord.z = dot( v.vTexCoord0, cDetailTexCoordTransform[0] );
	o.baseTexCoord_detailTexCoord.w = dot( v.vTexCoord0, cDetailTexCoordTransform[1] );

	o.tangentSpaceTranspose0 = float3( worldTangentS.x, worldTangentT.x, worldNormal.x );
	o.tangentSpaceTranspose1 = float3( worldTangentS.y, worldTangentT.y, worldNormal.y );
	o.tangentSpaceTranspose2 = float3( worldTangentS.z, worldTangentT.z, worldNormal.z );

	return o;
}
