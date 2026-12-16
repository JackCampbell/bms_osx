// Shader families (tometal/DESIGN.md): one program for every combo of a shader. devtools/bms_fxc/family.py defines
// each combo as an element of g_FamilyCombo, FB_<combo> (the combo is not 0) as g_FamilyBool<i> for the combos a
// FAMILY_BOOL line names, and FI_<combo> as g_FamilyInt<i> for a FAMILY_INT line's; tometal fills them from the combo
// a draw selects. The helpers below are common_ps_fxc.h's, common_vs_fxc.h's and tree_sway.h's with their combo
// arguments as uniform branches: a source includes this file before and after those headers.
#ifndef COMMON_FAMILY_FXC_H_
#define COMMON_FAMILY_FXC_H_

const float4 g_FamilyCombo[FAMILY_COMBO_REGS] : register( FAMILY_COMBO_REG );
const bool g_FamilyBool0 : register( b0 );
const bool g_FamilyBool1 : register( b1 );
const bool g_FamilyBool2 : register( b2 );
const bool g_FamilyBool3 : register( b3 );
const bool g_FamilyBool4 : register( b4 );
const bool g_FamilyBool5 : register( b5 );
const bool g_FamilyBool6 : register( b6 );
const bool g_FamilyBool7 : register( b7 );
const bool g_FamilyBool8 : register( b8 );
const bool g_FamilyBool9 : register( b9 );
const bool g_FamilyBool10 : register( b10 );
const bool g_FamilyBool11 : register( b11 );
const bool g_FamilyBool12 : register( b12 );
const bool g_FamilyBool13 : register( b13 );
const bool g_FamilyBool14 : register( b14 );
const bool g_FamilyBool15 : register( b15 );
const int g_FamilyInt0 : register( i0 );
const int g_FamilyInt1 : register( i1 );
const int g_FamilyInt2 : register( i2 );
const int g_FamilyInt3 : register( i3 );
const int g_FamilyInt4 : register( i4 );
const int g_FamilyInt5 : register( i5 );
const int g_FamilyInt6 : register( i6 );
const int g_FamilyInt7 : register( i7 );
const int g_FamilyInt8 : register( i8 );
const int g_FamilyInt9 : register( i9 );
const int g_FamilyInt10 : register( i10 );
const int g_FamilyInt11 : register( i11 );
const int g_FamilyInt12 : register( i12 );
const int g_FamilyInt13 : register( i13 );
const int g_FamilyInt14 : register( i14 );
const int g_FamilyInt15 : register( i15 );

#endif // COMMON_FAMILY_FXC_H_

// The helpers, once the headers they build on are in (this header may be included before and after them).
#if defined( PIXEL_FOG_TYPE_RANGE ) && !defined( COMMON_FAMILY_FXC_PS_HELPERS_ )
#define COMMON_FAMILY_FXC_PS_HELPERS_

float4 FamilyTextureCombine( float4 baseColor, float4 detailColor, float combine_mode, float fBlendFactor )
{
	[branch] if ( combine_mode == TCOMBINE_MOD2X_SELECT_TWO_PATTERNS )
	{
		float3 dc = lerp( detailColor.r, detailColor.a, baseColor.a );
		baseColor.rgb *= lerp( float3( 1, 1, 1 ), 2.0 * dc, fBlendFactor );
	}
	[branch] if ( combine_mode == TCOMBINE_RGB_EQUALS_BASE_x_DETAILx2 )
		baseColor.rgb *= lerp( float3( 1, 1, 1 ), 2.0 * detailColor.rgb, fBlendFactor );
	[branch] if ( combine_mode == TCOMBINE_RGB_ADDITIVE )
		baseColor.rgb += fBlendFactor * detailColor.rgb;
	[branch] if ( combine_mode == TCOMBINE_DETAIL_OVER_BASE )
	{
		float fblend = fBlendFactor * detailColor.a;
		baseColor.rgb = lerp( baseColor.rgb, detailColor.rgb, fblend );
	}
	[branch] if ( combine_mode == TCOMBINE_FADE )
	{
		baseColor = lerp( baseColor, detailColor, fBlendFactor );
	}
	[branch] if ( combine_mode == TCOMBINE_BASE_OVER_DETAIL )
	{
		float fblend = fBlendFactor * ( 1 - baseColor.a );
		baseColor.rgb = lerp( baseColor.rgb, detailColor.rgb, fblend );
		baseColor.a = detailColor.a;
	}
	[branch] if ( combine_mode == TCOMBINE_MULTIPLY )
	{
		baseColor = lerp( baseColor, baseColor * detailColor, fBlendFactor );
	}
	[branch] if ( combine_mode == TCOMBINE_MASK_BASE_BY_DETAIL_ALPHA )
	{
		baseColor.a = lerp( baseColor.a, baseColor.a * detailColor.a, fBlendFactor );
	}
	[branch] if ( combine_mode == TCOMBINE_SSBUMP_NOBUMP )
	{
		baseColor.rgb = baseColor.rgb * dot( detailColor.rgb, 2.0 / 3.0 );
	}
	return baseColor;
}

float3 FamilyTextureCombinePostLighting( float3 lit_baseColor, float4 detailColor, float combine_mode, float fBlendFactor )
{
	if ( combine_mode == TCOMBINE_RGB_ADDITIVE_SELFILLUM )
		lit_baseColor += fBlendFactor * detailColor.rgb;
	if ( combine_mode == TCOMBINE_RGB_ADDITIVE_SELFILLUM_THRESHOLD_FADE )
	{
		float f = fBlendFactor - 0.5;
		float fMult = ( f >= 0 ) ? 1.0 / fBlendFactor : 4 * fBlendFactor;
		float fAdd = ( f >= 0 ) ? 1.0 - fMult : -0.5 * fMult;
		lit_baseColor += saturate( fMult * detailColor.rgb + fAdd );
	}
	return lit_baseColor;
}

float FamilyCalcPixelFogFactor( float iPIXELFOGTYPE, const float4 fogParams, const float flEyePosZ, const float flWorldPosZ, const float flProjPosZ )
{
	float retVal = 0.0f;
	[branch] if ( iPIXELFOGTYPE == PIXEL_FOG_TYPE_RANGE )
	{
		retVal = CalcRangeFog( flProjPosZ, fogParams.x, fogParams.z, fogParams.w );
	}
	else [branch] if ( iPIXELFOGTYPE == PIXEL_FOG_TYPE_HEIGHT )
	{
		retVal = CalcWaterFogAlpha( fogParams.y, flEyePosZ, flWorldPosZ, flProjPosZ, fogParams.w );
	}
	return retVal;
}

// FinalOutput with TONEMAP_SCALE_LINEAR.
float4 FamilyFinalOutput( const float4 vShaderColor, float pixelFogFactor, const float iPIXELFOGTYPE, const bool bWriteDepthToDestAlpha, const float flProjZ )
{
	float4 result;
	result.rgb = vShaderColor.rgb * LINEAR_LIGHT_SCALE;
	result.a = bWriteDepthToDestAlpha ? DepthToDestAlpha( flProjZ ) : vShaderColor.a;
	[branch] if ( iPIXELFOGTYPE == PIXEL_FOG_TYPE_RANGE )
	{
		pixelFogFactor = saturate( pixelFogFactor );
		result.rgb = lerp( result.rgb, g_LinearFogColor.rgb, pixelFogFactor * pixelFogFactor );
	}
	else [branch] if ( iPIXELFOGTYPE == PIXEL_FOG_TYPE_HEIGHT )
	{
		result.rgb = lerp( result.rgb, g_LinearFogColor.rgb, saturate( pixelFogFactor ) );
	}
	result.rgb = SRGBOutput( result.rgb );
	return result;
}

#endif // PIXEL_FOG_TYPE_RANGE

#if defined( COMMON_VS_FXC_H_ ) && defined( SHADER_MODEL_VS_3_0 ) && !defined( COMMON_FAMILY_FXC_VS_HELPERS_ )
#define COMMON_FAMILY_FXC_VS_HELPERS_

#ifdef SKINNING
// common_vs_fxc.h's skinning, SKINNING a uniform branch (the bone matrices are read only when it is set).
void FamilySkinPosition( const float4 modelPos, const float4 boneWeights, float4 fBoneIndices, out float3 worldPos )
{
	[branch] if ( SKINNING )
		SkinPosition( true, modelPos, boneWeights, fBoneIndices, worldPos );
	else
		SkinPosition( false, modelPos, boneWeights, fBoneIndices, worldPos );
}

void FamilySkinPositionAndNormal( const float4 modelPos, const float3 modelNormal, const float4 boneWeights,
	float4 fBoneIndices, out float3 worldPos, out float3 worldNormal )
{
	[branch] if ( SKINNING )
		SkinPositionAndNormal( true, modelPos, modelNormal, boneWeights, fBoneIndices, worldPos, worldNormal );
	else
		SkinPositionAndNormal( false, modelPos, modelNormal, boneWeights, fBoneIndices, worldPos, worldNormal );
}

void FamilySkinPositionNormalAndTangentSpace( const float4 modelPos, const float3 modelNormal, const float4 modelTangentS,
	const float4 boneWeights, float4 fBoneIndices, out float3 worldPos, out float3 worldNormal, out float3 worldTangentS,
	out float3 worldTangentT )
{
	[branch] if ( SKINNING )
		SkinPositionNormalAndTangentSpace( true, modelPos, modelNormal, modelTangentS, boneWeights, fBoneIndices, worldPos,
			worldNormal, worldTangentS, worldTangentT );
	else
		SkinPositionNormalAndTangentSpace( false, modelPos, modelNormal, modelTangentS, boneWeights, fBoneIndices, worldPos,
			worldNormal, worldTangentS, worldTangentT );
}

#endif // SKINNING

#endif // COMMON_VS_FXC_H_

// tree_sway.h's ComputeTreeSway with TREESWAY (1 or 2) a uniform branch, for a source that defines its parameters.
#if defined( g_flSwayIntensity ) && !defined( COMMON_FAMILY_FXC_TREESWAY_ )
#define COMMON_FAMILY_FXC_TREESWAY_
float3 FamilyComputeTreeSway( float3 vPositionOS, float flTime )
{
	static const float g_flWindOffsetScale = 19;

	float flWindIntensity = length( g_vWindDir );

	// Model root position is the translation component of the model to world matrix
	float3 vModelRoot = float3( cModel[0][3].x, cModel[0][3].y, cModel[0][3].z );

	// Transform the wind direction into model space
	float3 vWindDirAndIntensityOS = mul( ( float3x3 )cModel[0], float3( g_vWindDir, 0 ) );

	float flSwayScaleHeight = saturate( ( vPositionOS.z - g_flHeight * g_flStartHeight ) /
										( ( 1.0 - g_flStartHeight ) * g_flHeight ) );

	float flSwayScaleRadius = saturate( length( ( vPositionOS.xy ) - g_flRadius * g_flStartRadius ) /
										( ( 1.0 - g_flStartRadius ) * g_flRadius ) );

	// Used to turn off branch sway and scrumble below the minimum sway height
	float flHeightThreshold = step( 0, vPositionOS.z - g_flHeight * g_flStartHeight );

	if ( TREESWAY == 2 )
	{
		// Works better for hanging vines
		flHeightThreshold = step( vPositionOS.z - g_flHeight * g_flStartHeight, 0 );
	}

	// Scale branch motion based on how orthogonal they are
	// This is what I want to compute:
	// float flOrthoBranchScale = 1.0 - abs( dot( normalize( vWindDirAndIntensityOS.xyz ), float3( normalize( vPositionOS.xy ), 0 ) ) );
	// Some NV hardware (7800) will do bad things when normalizing a 0 length vector. Instead, I'm doing the dot product unnormalized
	// and divide by the length of the vectors, making sure to avoid divide by 0.
	float flOrthoBranchScale = abs( dot( vWindDirAndIntensityOS.xyz, float3( vPositionOS.xy, 0 ) ) );
	flOrthoBranchScale = 1.0 - saturate( flOrthoBranchScale / ( max( length( vWindDirAndIntensityOS.xyz ), 0.0001 ) * max( length( vPositionOS.xy ), 0.0001 ) ) );

	float flSwayScaleTrunk = g_flSwayIntensity * pow( flSwayScaleHeight, g_flSwayFalloffCurve );
	float flSwayScaleBranches = g_flSwayIntensity * flOrthoBranchScale * flSwayScaleRadius * flHeightThreshold;
	if ( TREESWAY == 2 )
	{
		// Looks stupid on vines
		flSwayScaleBranches = 0.0;
	}
	float flWindTimeOffset = dot( vModelRoot.xyz, float3( 1, 1, 1 ) ) * g_flWindOffsetScale;
	float flSlowSwayTime = ( flTime + flWindTimeOffset ) * g_flSwaySpeed;

	float3 vSwayPosOS = normalize( vPositionOS.xyz );
	float3 vScrumblePosOS = vSwayPosOS * g_flScrumbleWaveCount;
	float flScrumbleScale = pow( flSwayScaleRadius, g_flScrumbleFalloffCurve ) * g_flScrumbleIntensity * flHeightThreshold;

	float3 vPositionOffset = float3( 0, 0, 0 );

	// lerp between slow and fast sines based on wind speed
	float flSpeedLerp = smoothstep( g_flWindSpeedLerpStart, g_flWindSpeedLerpEnd, flWindIntensity );
	float4 vABunchOfSines = sin( float4( 1.0, 2.31, g_flFastSwaySpeedScale, 2.14 * g_flFastSwaySpeedScale ) * flSlowSwayTime.xxxx );
	vABunchOfSines.xy = lerp( vABunchOfSines.xy, vABunchOfSines.zw, flSpeedLerp );

	vPositionOffset.xyz = vWindDirAndIntensityOS *  flSwayScaleTrunk * ( vABunchOfSines.x + 0.1 );
	vPositionOffset.xyz += vWindDirAndIntensityOS *  flSwayScaleBranches * ( vABunchOfSines.y + 0.4 );

	float3 vScrumbleScale = flScrumbleScale.xxx;
	if ( TREESWAY == 2 )
	{
		vScrumbleScale *= float3( 0.5, 0.5, 1.0 );
	}

	vPositionOffset.xyz += flWindIntensity * ( vScrumbleScale.xyz * sin( g_flScrumbleSpeed * flTime.xxx + vScrumblePosOS.yzx + flWindTimeOffset.xxx ) );

	return vPositionOS.xyz + vPositionOffset.xyz;
}
#endif
