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

class CNewLightDir;
class CNewLightPoint;
class CNewLightSpot;
class CNewLightsSettings;
class CGodRaysSettings;

extern CBaseEntity *selectedNewLight;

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
// God-ray settings a godrays_settings entity transitions a light to, sizeof 0x2c
//-----------------------------------------------------------------------------
struct GodRaysSettings_t
{
	void SetUpFromLight( CNewLightDir *pLight );
	void SetUpFromLight( CNewLightPoint *pLight );
	void ChangeDir( CNewLightDir *pLight, GodRaysSettings_t *pTarget, float flFraction );
	void ChangePoint( CNewLightPoint *pLight, GodRaysSettings_t *pTarget, float flFraction );

	bool	m_bEnableGodRays;
	float	m_fDensity;
	float	m_fWeight;
	float	m_fDecay;
	float	m_fExposure;
	float	m_fDistFactor;
	float	m_fDiskRadius;
	float	m_fDiskInnerSizePercent;
	color32	m_tColorInner;
	color32	m_tColorOuter;
	color32	m_tColorRays;
};

//-----------------------------------------------------------------------------
// newlight_dir, sizeof 0x3f4
//-----------------------------------------------------------------------------
class CNewLightDir : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewLightDir, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewLightDir();
	virtual ~CNewLightDir();

	virtual int ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }
	virtual void Spawn();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	void TurnOnGodRays();
	void TurnOffGodRays();
	void UpdateLightEnv();
	void ChangeSettingsGodRays( CGodRaysSettings *pSettings );
	void ThinkGodRays();

	void InputTurnOnGodRays( inputdata_t &inputdata );
	void InputTurnOffGodRays( inputdata_t &inputdata );

	static void SetEnvLightCol( int r, int g, int b, int scale );
	static void SetEnvLightPitch( float flPitch );
	static void SetEnvLightAngles( QAngle angles );

	static CNewLightDir	*m_pLightEnvProxy;		// the light_environment's stand-in
	static bool			m_bEnvLightDataValid;
	static color32		m_EnvLightColor;
	static int			m_EnvLightColorScale;
	static float		m_flEnvLightShadowPitch;
	static QAngle		m_EnvLightShadowAngles;

	float				m_flTransitionStart;	// 0x368
	float				m_flTransitionFraction;	// 0x36c
	GodRaysSettings_t	m_StartSettings;		// 0x370
	CGodRaysSettings	*m_pTargetSettings;		// 0x39c

	CNetworkVar( bool, m_bLightEnv );	// 0x3a0
	CNetworkVar( float, m_fPushbackDist );	// 0x3a4
	CNetworkVar( bool, m_bEnableGodRays );	// 0x3a8
	CNetworkVar( float, m_fDensity );	// 0x3ac
	CNetworkVar( float, m_fWeight );	// 0x3b0
	CNetworkVar( float, m_fDecay );	// 0x3b4
	CNetworkVar( float, m_fExposure );	// 0x3b8
	CNetworkVar( float, m_fDistFactor );	// 0x3bc
	CNetworkVar( float, m_fDiskRadius );	// 0x3c0
	CNetworkVar( float, m_fDiskInnerSizePercent );	// 0x3c4
	CNetworkColor32( m_tColorInner );	// 0x3c8
	CNetworkColor32( m_tColorOuter );	// 0x3cc
	CNetworkColor32( m_tColorRays );	// 0x3d0
	CNetworkVar( bool, m_bUseToneMapRays );	// 0x3d4
	CNetworkVar( bool, m_bBoundsReady );	// 0x3d5
	CNetworkVector( m_vecBounds_Min );	// 0x3d8
	CNetworkVector( m_vecBounds_Max );	// 0x3e4
	CNetworkVar( string_t, lightName );	// 0x3f0
};

//-----------------------------------------------------------------------------
// newlight_point, sizeof 0x4a0
//-----------------------------------------------------------------------------
class CNewLightPoint : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewLightPoint, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewLightPoint();
	virtual ~CNewLightPoint();

	virtual void OnNewLightSelectedFromPicker();
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }
	virtual void Spawn();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void OnRestore();

	void TurnOn();
	void TurnOff();
	void Toggle();
	void TurnOnGodRays();
	void TurnOffGodRays();
	void ChangeSettingsGodRays( CGodRaysSettings *pSettings );
	void ChangeSettingsLight( CNewLightsSettings *pSettings );
	void SetLightColor( unsigned char r, unsigned char g, unsigned char b, unsigned char a );

	void InputToggle( inputdata_t &inputdata );
	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );
	void InputTurnOnGodRays( inputdata_t &inputdata );
	void InputTurnOffGodRays( inputdata_t &inputdata );
	void InputSetIntensityForLight( inputdata_t &inputdata );
	void InputSetColor( inputdata_t &inputdata );
	void ThinkLight();

	bool				m_bThinking;				// 0x368, ThinkLight is scheduled
	float				m_flGodRaysTransitionStart;	// 0x36c
	float				m_flGodRaysTransitionFraction;	// 0x370
	GodRaysSettings_t	m_GodRaysStartSettings;		// 0x374
	CGodRaysSettings	*m_pGodRaysTargetSettings;	// 0x3a0
	float				m_flTransitionStart;		// 0x3a4
	float				m_flTransitionFraction;		// 0x3a8
	chLightsSettings_t	m_StartSettings;			// 0x3ac
	CNewLightsSettings	*m_pTargetSettings;			// 0x3e0

	CNetworkVar( bool, m_bLEditorSelected );	// 0x3e4
	CNetworkVar( bool, m_bEnabled );	// 0x3e5
	CNetworkVar( int, m_iStyle );	// 0x3e8
	CNetworkColor32( m_tColorAmbient );	// 0x3ec
	CNetworkColor32( m_tColor );	// 0x3f0
	CNetworkVar( float, m_fIntensity );	// 0x3f4
	CNetworkVar( float, m_fSpecMultiplier );	// 0x3f8
	CNetworkVar( float, m_fRange );	// 0x3fc
	CNetworkVar( int, m_tLightType );	// 0x400
	CNetworkVar( bool, m_bHasShadow );	// 0x404
	CNetworkVar( int, m_tShadowLod );	// 0x408
	CNetworkVar( float, m_fShadowRadius );	// 0x40c
	CNetworkVar( bool, m_bShadowFaceX );	// 0x410
	CNetworkVar( bool, m_bShadowFaceX_Minus );	// 0x411
	CNetworkVar( bool, m_bShadowFaceY );	// 0x412
	CNetworkVar( bool, m_bShadowFaceY_Minus );	// 0x413
	CNetworkVar( bool, m_bShadowFaceZ );	// 0x414
	CNetworkVar( bool, m_bShadowFaceZ_Minus );	// 0x415
	CNetworkVar( float, m_fNearZ );	// 0x418
	CNetworkVar( float, m_fDepthBias );	// 0x41c
	CNetworkVar( float, m_fSlopeDepthBias );	// 0x420
	CNetworkVar( float, m_fNormalBias );	// 0x424
	CNetworkVar( bool, bTexLight );	// 0x428
	CNetworkVar( string_t, texName );	// 0x42c
	CNetworkVar( bool, m_bNegLight );	// 0x430
	CNetworkVar( int, m_bLightnGodRayMode );	// 0x434
	CNetworkVar( bool, m_bEnableGodRays );	// 0x438
	CNetworkVar( float, m_fDensity );	// 0x43c
	CNetworkVar( float, m_fWeight );	// 0x440
	CNetworkVar( float, m_fDecay );	// 0x444
	CNetworkVar( float, m_fExposure );	// 0x448
	CNetworkVar( float, m_fDistFactor );	// 0x44c
	CNetworkColor32( m_tColorInner );	// 0x450
	CNetworkVar( float, m_fDiskRadius );	// 0x454
	CNetworkColor32( m_tColorRays );	// 0x458
	CNetworkVar( int, m_nGodRaysType );	// 0x45c
	CNetworkVar( float, m_fDiskInnerSizePercent );	// 0x460
	CNetworkColor32( m_tColorOuter );	// 0x464
	CNetworkVar( float, m_fEll_FR_ConstA );	// 0x468
	CNetworkVar( float, m_fEll_FR_ConstB );	// 0x46c
	CNetworkVar( float, m_fEll_SR_ConstA );	// 0x470
	CNetworkVar( float, m_fEll_SR_ConstB );	// 0x474
	CNetworkVar( float, m_fEll_RRF_ConstA );	// 0x478
	CNetworkVar( float, m_fEll_RRF_ConstB );	// 0x47c
	CNetworkVar( float, m_fRotSpeed );	// 0x480
	CNetworkVar( float, m_fRotPatternFreq );	// 0x484
	CNetworkVar( bool, m_bEnableWorldSpace );	// 0x488
	CNetworkVar( float, m_fAlphaDiskInner );	// 0x48c
	CNetworkVar( float, m_fAlphaDiskOuter );	// 0x490
	CNetworkVar( bool, m_bUseToneMapRays );	// 0x494
	CNetworkVar( bool, m_bUseToneMapDisk );	// 0x495
	CNetworkVar( string_t, lightName );	// 0x498
	CNetworkVar( bool, m_bSRO_Brush );	// 0x49c
	CNetworkVar( bool, m_bSRO_StaticProp );	// 0x49d
	CNetworkVar( bool, m_bSRO_DynProps );	// 0x49e
	CNetworkVar( bool, m_bSRO_Trans );	// 0x49f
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
	virtual ~CNewLightSpot();

	virtual void OnNewLightSelectedFromPicker();
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }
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
	CNetworkVar( float, phi );	// 0x3c8, outer cone angle (degrees)
	CNetworkVar( float, theta );	// 0x3cc, inner cone angle (degrees)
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

//-----------------------------------------------------------------------------
// godrays_settings, sizeof 0x3a0
//-----------------------------------------------------------------------------
class CGodRaysSettings : public CBaseEntity
{
public:
	DECLARE_CLASS( CGodRaysSettings, CBaseEntity );
	DECLARE_DATADESC();

	CGodRaysSettings();
	virtual ~CGodRaysSettings();

	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_DONTSEND ); }
	virtual void Spawn()
	{
		BaseClass::Spawn();
		SetSolid( SOLID_NONE );
	}
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	void InputApplySettings( inputdata_t &inputdata );

	int					m_nLightType;			// 0x368
	string_t			m_szNameTarget;			// 0x36c
	float				m_fTimeToChangeInSec;	// 0x370
	GodRaysSettings_t	mySettings;				// 0x374
};

//-----------------------------------------------------------------------------
// newLights_settings, sizeof 0x3ac
//-----------------------------------------------------------------------------
class CNewLightsSettings : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewLightsSettings, CBaseEntity );
	DECLARE_DATADESC();

	CNewLightsSettings();
	virtual ~CNewLightsSettings();

	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_DONTSEND ); }
	virtual void Spawn()
	{
		BaseClass::Spawn();
		SetSolid( SOLID_NONE );
	}
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	void InputApplySettings( inputdata_t &inputdata );

	int					m_iUnknown368;			// 0x368, zeroed by the constructor	// not used
	int					m_nLightType;			// 0x36c
	string_t			m_szNameTarget;			// 0x370
	float				m_fTimeToChangeInSec;	// 0x374
	chLightsSettings_t	mySettings;				// 0x378
};

//-----------------------------------------------------------------------------
// newLights_Spawner, sizeof 0x3a4
//-----------------------------------------------------------------------------
class CNewLightsSpawner : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewLightsSpawner, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewLightsSpawner();
	virtual ~CNewLightsSpawner();

	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_CHANGED ); }
	virtual void Spawn()
	{
		BaseClass::Spawn();
		SetSolid( SOLID_NONE );
	}

	CNetworkVar( int, m_nLightType );	// 0x368
	CNetworkVar( int, m_nNumLights );	// 0x36c
	CNetworkVar( int, m_nNumLightsInRow );	// 0x370
	CNetworkVar( float, m_fLightRange );	// 0x374
	CNetworkVar( float, m_fLightIntensity );	// 0x378
	CNetworkVar( float, m_fRowSpacing );	// 0x37c
	CNetworkVar( float, m_fColSpacing );	// 0x380
	CNetworkVar( bool, m_bRandomColor );	// 0x384
	CNetworkColor32( m_tColor );	// 0x385
	CNetworkVector( m_vecSpawnDir_Forward );	// 0x38c
	CNetworkVector( m_vecSpawnDir_Right );	// 0x398
};

//-----------------------------------------------------------------------------
// newlights_gbuffersettings, sizeof 0x378
//-----------------------------------------------------------------------------
class CNewRendererSettings : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewRendererSettings, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewRendererSettings();
	virtual ~CNewRendererSettings();

	CNetworkVar( int, m_nNerf4Ways );	// 0x368
	CNetworkVar( int, m_nDisableGbufferOnSecondaryCams );	// 0x36c
	CNetworkVar( int, m_nDisableGbufferOnRefractions );	// 0x370
	CNetworkVar( int, m_nDisableGbufferOnReflections );	// 0x374
};

#endif // NEWLIGHTS_H
