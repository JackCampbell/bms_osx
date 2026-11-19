//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: New renderer lights (server side).
//
//=============================================================================//

#ifndef NEWLIGHTS_H
#define NEWLIGHTS_H
#ifdef _WIN32
#pragma once
#endif

class CNewLightPoint;
class CNewLightSpot;
class CNewLightsSettings;

//-----------------------------------------------------------------------------
// Light settings a newLights_settings entity transitions a light to, sizeof 0x34
//-----------------------------------------------------------------------------
struct chLightsSettings_t
{
	void SetUpFromLight( CNewLightPoint *pLight );
	void SetUpFromLight( CNewLightSpot *pLight );
	void Change( CNewLightPoint *pLight, chLightsSettings_t *pTarget, float flFraction );
	void Change( CNewLightSpot *pLight, chLightsSettings_t *pTarget, float flFraction );

	bool	m_bEnabled;
	color32	m_tColorAmbient;
	color32	m_tColor;
	int		m_iStyle;
	float	m_fIntensity;
	float	m_fSpecMultiplier;
	float	m_fRange;
	float	falloffQuadratic;
	float	falloffLinear;
	float	falloffConstant;
	float	phi;
	float	theta;
	float	angularFallOff;
};

//-----------------------------------------------------------------------------
// newlight_spot, sizeof 0x424
//-----------------------------------------------------------------------------
class CNewLightSpot : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewLightSpot, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewLightSpot();

	virtual void OnNewLightSelectedFromPicker();
	virtual int UpdateTransmitState();
	virtual void Spawn();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void OnRestore();

	void TurnOn();
	void TurnOff();
	void Toggle();
	void SetUpBBoxCone();
	void ChangeSettingsLight( CNewLightsSettings *pSettings );

	void InputToggle( inputdata_t &inputdata );
	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );
	void InputSetIntensityForLight( inputdata_t &inputdata );
	void InputSetColor( inputdata_t &inputdata );
	void InputFixRotationBugDueToTram( inputdata_t &inputdata );
	void ThinkLight();

	bool				m_bThinking;			// 0x368, ThinkLight is scheduled
	float				m_flTransitionStart;	// 0x36c
	float				m_flTransitionFraction;	// 0x370
	chLightsSettings_t	m_StartSettings;		// 0x374, the light's settings when the transition began
	CNewLightsSettings	*m_pTargetSettings;		// 0x3a8

	CNetworkVar( bool, m_bLEditorSelected );	// 0x3ac
	CNetworkVar( bool, m_bReverseDir );	// 0x3ad
	CNetworkVar( bool, m_bEnabled );	// 0x3ae
	CNetworkVar( int, m_iStyle );	// 0x3b0
	CNetworkColor32( m_tColorAmbient );	// 0x3b4
	CNetworkColor32( m_tColor );	// 0x3b8
	CNetworkVar( float, m_fIntensity );	// 0x3bc
	CNetworkVar( float, m_fSpecMultiplier );	// 0x3c0
	CNetworkVar( float, m_fRange );	// 0x3c4
	CNetworkVar( float, phi );	// 0x3c8, outer cone angle (radians)
	CNetworkVar( float, theta );	// 0x3cc, inner cone angle (radians)
	CNetworkVar( float, angularFallOff );	// 0x3d0
	CNetworkVar( int, m_tLightType );	// 0x3d4
	CNetworkVar( bool, m_bHasShadow );	// 0x3d8
	CNetworkVar( int, m_tShadowLod );	// 0x3dc
	CNetworkVar( float, m_fShadowRadius );	// 0x3e0
	CNetworkVar( float, m_fNearZ );	// 0x3e4
	CNetworkVar( float, m_fDepthBias );	// 0x3e8
	CNetworkVar( float, m_fSlopeDepthBias );	// 0x3ec
	CNetworkVar( float, m_fNormalBias );	// 0x3f0
	CNetworkVar( float, m_fShadowFOV );	// 0x3f4
	CNetworkVar( bool, bTexLight );	// 0x3f8
	CNetworkVar( string_t, texName );	// 0x3fc
	CNetworkVar( int, m_nTexCookieFramesX );	// 0x400
	CNetworkVar( int, m_nTexCookieFramesY );	// 0x404
	CNetworkVar( float, m_fTexCookieFps );	// 0x408
	CNetworkVar( bool, bTexCookieScrollMode );	// 0x40c
	CNetworkVar( float, m_fTexCookieScrollSpeedU );	// 0x410
	CNetworkVar( float, m_fTexCookieScrollSpeedV );	// 0x414
	CNetworkVar( bool, m_bNegLight );	// 0x418
	CNetworkVar( string_t, lightName );	// 0x41c
	CNetworkVar( bool, m_bSRO_Brush );	// 0x420
	CNetworkVar( bool, m_bSRO_StaticProp );	// 0x421
	CNetworkVar( bool, m_bSRO_DynProps );	// 0x422
	CNetworkVar( bool, m_bSRO_Trans );	// 0x423
};

#endif // NEWLIGHTS_H
