// Shader families (tometal/DESIGN.md): one program for every combo of a shader. devtools/bms_fxc/family.py defines
// each combo as an element of g_FamilyCombo, and FB_<combo> (the combo is not 0) as g_FamilyBool<i> for
// the combos a FAMILY_BOOL line names; tometal fills both from the combo a draw selects. The helpers below are the
// common_ps_fxc.h ones with their combo arguments as uniform branches.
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

#ifdef PIXEL_FOG_TYPE_RANGE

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

#endif // COMMON_FAMILY_FXC_H_
