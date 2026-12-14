#ifndef TREE_SWAY_H
#define TREE_SWAY_H

// The including shader defines g_vWindDir and the g_fl* sway parameters before including this file.

float3 ComputeTreeSway( float3 vPositionOS, float flTime )
{
	static const float g_flWindOffsetScale = 19;
	float flWindIntensity = length( g_vWindDir );

	float3 vModelRoot = cModel[0][3];
	float3 vWindDirAndIntensityOS = mul( ( float3x3 )cModel[0], float3( g_vWindDir, 0 ) );

	float flAlignment = abs( dot( vWindDirAndIntensityOS, float3( vPositionOS.xy, 0 ) ) ) /
		( max( length( vWindDirAndIntensityOS ), 0.0001f ) * max( length( vPositionOS.xy ), 0.0001f ) );

	float flWindOffset = dot( vModelRoot, float3( 1, 1, 1 ) ) * g_flWindOffsetScale;

	float3 vNewPosOS = vPositionOS;

	float flSlowSwayTime = ( flTime + flWindOffset ) * g_flSwaySpeed;
	float flFastSwayTime = flSlowSwayTime * g_flFastSwaySpeedScale;

	float flSpeedLerp = smoothstep( g_flWindSpeedLerpStart, g_flWindSpeedLerpEnd, flWindIntensity );
	float flHeightDelta = vPositionOS.z - g_flHeight * g_flStartHeight;
	float flHeightScale = saturate( flHeightDelta / ( g_flHeight * ( 1 - g_flStartHeight ) ) );
	float flRadiusScale = saturate( length( vPositionOS.xy - g_flRadius * g_flStartRadius ) / ( g_flRadius * ( 1 - g_flStartRadius ) ) );
	float4 vSwayTimes = sin( float4( flSlowSwayTime, flSlowSwayTime * 2.31f, flFastSwayTime, flFastSwayTime * 2.14f ) );
	float2 vSway = lerp( vSwayTimes.xy, vSwayTimes.zw, flSpeedLerp ) + float2( 0.1f, 0.4f );


#if ( TREESWAY == 1 )
	float flPerpendicular = ( 1.0f - min( flAlignment, 1.0f ) ) * g_flSwayIntensity * flRadiusScale;

	float flSwayScale = pow( flHeightScale, g_flSwayFalloffCurve ) * g_flSwayIntensity;
	float flScrumbleScale = pow( flRadiusScale, g_flScrumbleFalloffCurve ) * g_flScrumbleIntensity;
	float flAboveStart = flHeightDelta >= 0;
	flPerpendicular *= flAboveStart;
	flScrumbleScale *= flAboveStart;

	float3 vOffset = vWindDirAndIntensityOS * flSwayScale * vSway.x + vWindDirAndIntensityOS * flPerpendicular * vSway.y;

	float3 vScrumble = flScrumbleScale * sin( g_flScrumbleSpeed * flTime + normalize( vPositionOS ).yzx * g_flScrumbleWaveCount + flWindOffset );
	vOffset += flWindIntensity * vScrumble;
	vNewPosOS += vOffset;
#elif ( TREESWAY == 2 )
	float flSwayScale = pow( flHeightScale, g_flSwayFalloffCurve ) * g_flSwayIntensity;
	float flScrumbleScale = pow( flRadiusScale, g_flScrumbleFalloffCurve ) * g_flScrumbleIntensity;
	flScrumbleScale *= 0 >= flHeightDelta;

	float3 vOffset = vWindDirAndIntensityOS * flSwayScale * vSway.x;

	float3 vScrumble = flScrumbleScale * float3( 0.5f, 0.5f, 1.0f ) * sin( g_flScrumbleSpeed * flTime + normalize( vPositionOS ).yzx * g_flScrumbleWaveCount + flWindOffset );
	vOffset += flWindIntensity * vScrumble;
	vNewPosOS += vOffset;
#endif

	return vNewPosOS;
}

#endif // TREE_SWAY_H
