//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen fog ("xog") entities (server side).
//
//=============================================================================//

#ifndef NEWXOG_H
#define NEWXOG_H
#ifdef _WIN32
#pragma once
#endif

#include "triggers.h"

class CNewXogGlobal;
class CNewXogVolume;
class CNewXogSettings;

extern CBaseEntity *selectedNewXogEntity;

//-----------------------------------------------------------------------------
// Fog settings a newxog_settings entity transitions a xog entity to, sizeof 0x70
//-----------------------------------------------------------------------------
struct chXOGSettings_t
{
	void SetUpFromXogEntity( CNewXogGlobal *pXog );
	void SetUpFromXogEntity( CNewXogVolume *pXog );
	void Change( CNewXogGlobal *pXog, chXOGSettings_t *pTarget, float flFraction );
	void Change( CNewXogVolume *pXog, chXOGSettings_t *pTarget, float flFraction );

	bool	m_bEnabled;
	color32	m_skyColorTop;
	float	m_skyBlendFactor;
	color32	m_colorTop;
	color32	m_colorBottom;
	float	m_distStart;
	float	m_distEnd;
	float	m_distDensity;
	float	m_opacityOffsetTop;
	float	m_opacityOffsetBottom;
	float	m_htZStart;
	float	m_htZEnd;
	float	m_htZColStart;
	float	m_htZColEnd;
	Vector	m_noise1ScrollSpeed;
	Vector	m_noise1Tiling;
	Vector	m_noise2ScrollSpeed;
	Vector	m_noise2Tiling;
	float	m_noiseContrast;
	float	m_noiseMultiplier;
};

//-----------------------------------------------------------------------------
// newxog_global, sizeof 0x484
//-----------------------------------------------------------------------------
class CNewXogGlobal : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewXogGlobal, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewXogGlobal();
	virtual ~CNewXogGlobal();

	virtual void OnNewXogSelectedFromPicker();
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }
#ifdef OSX
	virtual int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
#endif
	virtual void Spawn();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void OnRestore();

	void TurnOn();
	void TurnOff();
	void Toggle();
	void ChangeSettings( CNewXogSettings *pSettings );

	void InputToggle( inputdata_t &inputdata );
	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );
	void ThinkLight();

	bool				m_bThinking;			// 0x368, ThinkLight is scheduled
	float				m_flTransitionStart;	// 0x36c
	float				m_flTransitionFraction;	// 0x370
	chXOGSettings_t		m_StartSettings;		// 0x374
	CNewXogSettings		*m_pTargetSettings;		// 0x3e4
	CNetworkVar( bool, m_bLEditorSelected );	// 0x3e8, not sent

	CNetworkVar( bool, m_bEnabled );	// 0x3e9
	CNetworkVar( int, m_iXogType );	// 0x3ec
	CNetworkColor32( m_skyColorTop );	// 0x3f0
	CNetworkVar( float, m_skyBlendFactor );	// 0x3f4
	CNetworkVar( int, m_iColorMode );	// 0x3f8
	CNetworkColor32( m_colorTop );	// 0x3fc
	CNetworkColor32( m_colorBottom );	// 0x400
	CNetworkVar( string_t, texName );	// 0x404
	CNetworkVar( float, m_distStart );	// 0x408
	CNetworkVar( float, m_distEnd );	// 0x40c
	CNetworkVar( float, m_distDensity );	// 0x410
	CNetworkVar( float, m_opacityOffsetTop );	// 0x414
	CNetworkVar( float, m_opacityOffsetBottom );	// 0x418
	CNetworkVar( float, m_htZStart );	// 0x41c
	CNetworkVar( float, m_htZEnd );	// 0x420
	CNetworkVar( float, m_htZColStart );	// 0x424
	CNetworkVar( float, m_htZColEnd );	// 0x428
	CNetworkVar( Vector, m_noise1ScrollSpeed );	// 0x42c
	CNetworkVar( Vector, m_noise1Tiling );	// 0x438
	CNetworkVar( Vector, m_noise2ScrollSpeed );	// 0x444
	CNetworkVar( Vector, m_noise2Tiling );	// 0x450
	CNetworkVar( float, m_noiseContrast );	// 0x45c
	CNetworkVar( float, m_noiseMultiplier );	// 0x460
	CNetworkVar( bool, m_bSceneBoundsReady );	// 0x464
	CNetworkVector( m_vecSceneBounds_Min );	// 0x468
	CNetworkVector( m_vecSceneBounds_Max );	// 0x474
	CNetworkVar( string_t, xogName );	// 0x480
};

//-----------------------------------------------------------------------------
// newxog_settings, sizeof 0x3e8
//-----------------------------------------------------------------------------
class CNewXogSettings : public CBaseEntity
{
public:
	DECLARE_CLASS( CNewXogSettings, CBaseEntity );
	DECLARE_DATADESC();

	CNewXogSettings();

	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_DONTSEND ); }
#ifdef OSX
	virtual int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
#endif
	virtual void Spawn()
	{
		BaseClass::Spawn();
		SetSolid( SOLID_NONE );
	}
	virtual bool KeyValue( const char *szKeyName, const char *szValue );

	void InputApplySettings( inputdata_t &inputdata );

	CBaseEntity			*m_pTargetEntity;		// 0x368, found by name on first use
	int					m_iUnknown36c;			// 0x36c, set to 1 by the constructor
	string_t			m_szNameTarget;			// 0x370
	float				m_fTimeToChangeInSec;	// 0x374
	chXOGSettings_t		mySettings;				// 0x378
};

//-----------------------------------------------------------------------------
// newxog_volume, sizeof 0x5a8
//-----------------------------------------------------------------------------
class CNewXogVolume : public CBaseTrigger
{
public:
	DECLARE_CLASS( CNewXogVolume, CBaseTrigger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CNewXogVolume();
	virtual ~CNewXogVolume();

	virtual void OnNewXogSelectedFromPicker();
	virtual int UpdateTransmitState() { return SetTransmitState( FL_EDICT_ALWAYS ); }
	virtual void Spawn();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void OnRestore();
	virtual void InputToggle( inputdata_t &inputdata );

	void TurnOn();
	void TurnOff();
	void Toggle();
	void ChangeSettings( CNewXogSettings *pSettings );

	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );
	void ThinkLight();

	bool				m_bThinking;			// 0x491 (tail padding of CBaseTrigger), ThinkLight is scheduled
	float				m_flTransitionStart;	// 0x494
	float				m_flTransitionFraction;	// 0x498
	chXOGSettings_t		m_StartSettings;		// 0x49c
	CNewXogSettings		*m_pTargetSettings;		// 0x50c
	CNetworkVar( bool, m_bLEditorSelected );	// 0x510, not sent

	CNetworkVar( bool, m_bEnabled );	// 0x511
	CNetworkVar( int, m_iXogType );	// 0x514
	CNetworkVar( int, m_iColorMode );	// 0x518
	CNetworkColor32( m_colorTop );	// 0x51c
	CNetworkColor32( m_colorBottom );	// 0x520
	CNetworkVar( string_t, texName );	// 0x524
	CNetworkVar( float, m_distStart );	// 0x528
	CNetworkVar( float, m_distEnd );	// 0x52c
	CNetworkVar( float, m_distDensity );	// 0x530
	CNetworkVar( float, m_opacityOffsetTop );	// 0x534
	CNetworkVar( float, m_opacityOffsetBottom );	// 0x538
	CNetworkVar( float, m_htZStart );	// 0x53c
	CNetworkVar( float, m_htZEnd );	// 0x540
	CNetworkVar( float, m_htZColStart );	// 0x544
	CNetworkVar( float, m_htZColEnd );	// 0x548
	CNetworkVar( Vector, m_noise1ScrollSpeed );	// 0x54c
	CNetworkVar( Vector, m_noise1Tiling );	// 0x558
	CNetworkVar( Vector, m_noise2ScrollSpeed );	// 0x564
	CNetworkVar( Vector, m_noise2Tiling );	// 0x570
	CNetworkVar( float, m_noiseContrast );	// 0x57c
	CNetworkVar( float, m_noiseMultiplier );	// 0x580
	CNetworkVar( bool, m_bSceneBoundsReady );	// 0x584
	CNetworkVector( m_vecSceneBounds_Min );	// 0x588
	CNetworkVector( m_vecSceneBounds_Max );	// 0x594
	CNetworkVar( string_t, xogName );	// 0x5a0
	CNetworkVar( bool, m_bEnableVol_Height );	// 0x5a4
};

#endif // NEWXOG_H
