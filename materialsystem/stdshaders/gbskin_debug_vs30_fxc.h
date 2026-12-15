#include "common_vs_fxc.h"

static const bool g_bSkinning		= SKINNING ? true : false;

const float4 cBaseTexCoordTransform[2]	 :  register( SHADER_SPECIFIC_CONST_0 );	// 0 & 1
const float4 cDetailTexCoordTransform[2] :  register( SHADER_SPECIFIC_CONST_4 );	// 4 & 5

// NOTE: cMorphTargetTextureDim.xy = target dimensions,
//		 cMorphTargetTextureDim.z = 4tuples/morph
const float4 cMorphTargetTextureDim			: register( SHADER_SPECIFIC_CONST_6 );
const float4 cMorphSubrect					: register( SHADER_SPECIFIC_CONST_7 );

sampler2D morphSampler : register( s0 );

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
	float3 vTangentS		: TANGENT;
	float4 vUserData		: TANGENT;

	float4 vPosFlex			: POSITION1;
	float3 vNormalFlex		: NORMAL1;
	float vVertexID			: POSITION2;
};

struct VS_OUTPUT
{
	float4 projPos							: POSITION;
	float4 baseTexCoord_detailTexCoord		: TEXCOORD0;
	float4 lightAtten						: TEXCOORD1;
	float4 worldTangentS_wrinkle			: TEXCOORD2;
	float3 worldTangentT					: TEXCOORD3;
	float3 worldNormal						: TEXCOORD4;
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

	float flWrinkle;
#if !MORPHING
	ApplyMorph( v.vPosFlex, v.vNormalFlex, vPosition.xyz, vNormal, vTangent.xyz, flWrinkle );
#else
	ApplyMorph( morphSampler, cMorphTargetTextureDim.xyz, cMorphSubrect, v.vVertexID, float3( 0, 0, 0 ),
		vPosition.xyz, vNormal, vTangent.xyz, flWrinkle );
#endif

	float3 worldNormal, worldPos, worldTangentS, worldTangentT;
	SkinPositionNormalAndTangentSpace( g_bSkinning, vPosition, vNormal, vTangent,
		v.vBoneWeights, v.vBoneIndices, worldPos,
		worldNormal, worldTangentS, worldTangentT );

	worldNormal   = normalize( worldNormal );
	worldTangentS = normalize( worldTangentS );
	worldTangentT = normalize( worldTangentT );

#if SEAMLESS
	o.seamlessWeights.xyz = worldNormal * worldNormal * cMorphTargetTextureDim.w;
#endif

	float4 vProjPos = mul( float4( worldPos, 1 ), cViewProj );
	o.projPos = vProjPos;
	vProjPos.z = dot( float4( worldPos, 1 ), cViewProjZ );
	o.worldPos_projPosZ = float4( worldPos, vProjPos.z );

	o.lightAtten.x = GetVertexAttenForLight( worldPos, 0, true );
	o.lightAtten.y = GetVertexAttenForLight( worldPos, 1, true );
	o.lightAtten.z = GetVertexAttenForLight( worldPos, 2, true );
	o.lightAtten.w = GetVertexAttenForLight( worldPos, 3, true );

	o.baseTexCoord_detailTexCoord.x = dot( v.vTexCoord0, cBaseTexCoordTransform[0] );
	o.baseTexCoord_detailTexCoord.y = dot( v.vTexCoord0, cBaseTexCoordTransform[1] );
	o.baseTexCoord_detailTexCoord.z = dot( v.vTexCoord0, cDetailTexCoordTransform[0] );
	o.baseTexCoord_detailTexCoord.w = dot( v.vTexCoord0, cDetailTexCoordTransform[1] );

#if STATIC_LIGHTING
	o.staticLight0 = v.vStaticLight0;
	o.staticLight1 = v.vStaticLight1;
	o.staticLight2 = v.vStaticLight2;
#endif

	o.worldTangentS_wrinkle = float4( worldTangentS, flWrinkle );
	o.worldTangentT = worldTangentT;
	o.worldNormal = worldNormal;

	return o;
}
