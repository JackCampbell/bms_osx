//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Retinal scanner that plays locked/unlocked sounds and vox lines
//			when the player uses it
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CProp_RetinalScanner : public CDynamicProp
{
public:
	DECLARE_CLASS( CProp_RetinalScanner, CDynamicProp );
	DECLARE_DATADESC();

	CProp_RetinalScanner()
	{
		m_bLocked = false;
		m_flNextLockedUse = m_flNextUnlockedUse = gpGlobals->interval_per_tick;
		m_flNextPlayerUseSound = 0.0f;
		m_strLockedSound = m_strUnlockedSound = NULL_STRING;
		m_strLockedUseSound = m_strUnlockedUseSound = NULL_STRING;
		m_strLockedUseVox = m_strUnlockedUseVox = NULL_STRING;
	}

	virtual int ObjectCaps( void )
	{
		return BaseClass::ObjectCaps() | FCAP_IMPULSE_USE | FCAP_USE_IN_RADIUS;
	}

	virtual void Precache( void )
	{
		if ( GetModelName() == NULL_STRING )
		{
			SetModelName( AllocPooledString( "models/props_lab/retinalscanner.mdl" ) );
		}

		if ( m_strLockedSound != NULL_STRING )
			PrecacheScriptSound( STRING( m_strLockedSound ) );
		if ( m_strUnlockedSound != NULL_STRING )
			PrecacheScriptSound( STRING( m_strUnlockedSound ) );
		if ( m_strLockedUseSound != NULL_STRING )
			PrecacheScriptSound( STRING( m_strLockedUseSound ) );
		if ( m_strUnlockedUseSound != NULL_STRING )
			PrecacheScriptSound( STRING( m_strUnlockedUseSound ) );
		if ( m_strLockedUseVox != NULL_STRING )
			PrecacheScriptSound( STRING( m_strLockedUseVox ) );
		if ( m_strUnlockedUseVox != NULL_STRING )
			PrecacheScriptSound( STRING( m_strUnlockedUseVox ) );

		BaseClass::Precache();
	}

	virtual void Spawn( void )
	{
		SetClassname( "prop_dynamic_override" );
		BaseClass::Spawn();
	}

	void InputPlayVoxSound( inputdata_t &inputdata )
	{
		string_t iszSound = inputdata.value.StringID();
		if ( inputdata.value.FieldType() == FIELD_STRING && iszSound != NULL_STRING )
		{
			EmitSound( STRING( iszSound ) );
		}
	}

	void InputUnlockSilent( inputdata_t &inputdata )
	{
		m_bLocked = false;
		m_OnUnlocked.FireOutput( this, this );
	}

	void InputLockSilent( inputdata_t &inputdata )
	{
		m_bLocked = true;
		m_OnLocked.FireOutput( this, this );
	}

	void InputPress( inputdata_t &inputdata )
	{
		float flVoxDelay;
		string_t strVox;

		if ( m_bLocked )
		{
			if ( m_strLockedUseSound != NULL_STRING )
				EmitSound( STRING( m_strLockedUseSound ) );

			flVoxDelay = m_flDelayVoxLockedSound;
			strVox = m_strLockedUseVox;
			m_flNextPlayerUseSound = gpGlobals->curtime + m_flNextLockedUse;
			m_OnUseLocked.FireOutput( this, this );
		}
		else
		{
			if ( m_strUnlockedUseSound != NULL_STRING )
				EmitSound( STRING( m_strUnlockedUseSound ) );

			flVoxDelay = m_flDelayVoxUnlockedSound;
			strVox = m_strUnlockedUseVox;
			m_flNextPlayerUseSound = gpGlobals->curtime + m_flNextUnlockedUse;
			m_OnUseUnlocked.FireOutput( this, this );
		}

		g_EventQueue.CancelEventOn( this, "PlayVoxSound" );

		if ( strVox != NULL_STRING )
		{
			variant_t value;
			value.SetString( strVox );
			g_EventQueue.AddEvent( this, "PlayVoxSound", value, flVoxDelay, NULL, NULL );
		}
	}

	void InputUnlock( inputdata_t &inputdata )
	{
		if ( m_strLockedSound != NULL_STRING )
			StopSound( STRING( m_strLockedSound ) );
		if ( m_strLockedUseSound != NULL_STRING )
			StopSound( STRING( m_strLockedUseSound ) );
		if ( m_strLockedUseVox != NULL_STRING )
			StopSound( STRING( m_strLockedUseVox ) );

		g_EventQueue.CancelEventOn( this, "PlayVoxSound" );

		m_bLocked = false;
		m_OnUnlocked.FireOutput( this, this );

		if ( m_strUnlockedSound != NULL_STRING )
			EmitSound( STRING( m_strUnlockedSound ) );
	}

	void InputLock( inputdata_t &inputdata )
	{
		if ( m_strUnlockedUseVox != NULL_STRING )
			StopSound( STRING( m_strUnlockedUseVox ) );
		if ( m_strUnlockedSound != NULL_STRING )
			StopSound( STRING( m_strUnlockedSound ) );
		if ( m_strUnlockedUseSound != NULL_STRING )
			StopSound( STRING( m_strUnlockedUseSound ) );

		g_EventQueue.CancelEventOn( this, "PlayVoxSound" );

		m_bLocked = true;
		m_OnLocked.FireOutput( this, this );

		if ( m_strLockedSound != NULL_STRING )
			EmitSound( STRING( m_strLockedSound ) );
	}

	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if ( pActivator && pActivator->IsPlayer() && gpGlobals->curtime > m_flNextPlayerUseSound )
		{
			float flVoxDelay;
			string_t strVox;

			if ( !m_bLocked )
			{
				if ( m_strUnlockedUseSound != NULL_STRING )
					EmitSound( STRING( m_strUnlockedUseSound ) );

				flVoxDelay = m_flDelayVoxUnlockedSound;
				strVox = m_strUnlockedUseVox;
				m_flNextPlayerUseSound = gpGlobals->curtime + m_flNextUnlockedUse;
				m_OnUseUnlocked.FireOutput( this, this );
			}
			else
			{
				if ( m_strLockedUseSound != NULL_STRING )
					EmitSound( STRING( m_strLockedUseSound ) );

				flVoxDelay = m_flDelayVoxLockedSound;
				strVox = m_strLockedUseVox;
				m_flNextPlayerUseSound = gpGlobals->curtime + m_flNextLockedUse;
				m_OnUseLocked.FireOutput( this, this );
			}

			g_EventQueue.CancelEventOn( this, "PlayVoxSound" );

			if ( strVox != NULL_STRING )
			{
				variant_t value;
				value.SetString( strVox );
				g_EventQueue.AddEvent( this, "PlayVoxSound", value, flVoxDelay, NULL, NULL );
			}
		}

		BaseClass::Use( pActivator, pCaller, useType, value );
	}

private:
	COutputEvent	m_OnLocked;
	COutputEvent	m_OnUnlocked;
	COutputEvent	m_OnUseLocked;
	COutputEvent	m_OnUseUnlocked;

	bool			m_bLocked;
	float			m_flNextLockedUse;
	float			m_flNextUnlockedUse;
	float			m_flDelayVoxLockedSound;
	float			m_flDelayVoxUnlockedSound;
	float			m_flNextPlayerUseSound;

	string_t		m_strLockedSound;
	string_t		m_strUnlockedSound;
	string_t		m_strLockedUseSound;
	string_t		m_strUnlockedUseSound;
	string_t		m_strLockedUseVox;
	string_t		m_strUnlockedUseVox;
};

BEGIN_DATADESC( CProp_RetinalScanner )
	DEFINE_INPUTFUNC( FIELD_VOID, "Lock", InputLock ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Unlock", InputUnlock ),
	DEFINE_INPUTFUNC( FIELD_VOID, "LockSilent", InputLockSilent ),
	DEFINE_INPUTFUNC( FIELD_VOID, "UnlockSilent", InputUnlockSilent ),
	DEFINE_INPUTFUNC( FIELD_STRING, "PlayVoxSound", InputPlayVoxSound ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Press", InputPress ),

	DEFINE_OUTPUT( m_OnLocked, "OnLocked" ),
	DEFINE_OUTPUT( m_OnUnlocked, "OnUnlocked" ),
	DEFINE_OUTPUT( m_OnUseLocked, "OnUseLocked" ),
	DEFINE_OUTPUT( m_OnUseUnlocked, "OnUseUnlocked" ),

	DEFINE_KEYFIELD( m_bLocked, FIELD_BOOLEAN, "locked" ),
	DEFINE_KEYFIELD( m_flNextLockedUse, FIELD_FLOAT, "nextlockeduse" ),
	DEFINE_KEYFIELD( m_flNextUnlockedUse, FIELD_FLOAT, "nextunlockeduse" ),
	DEFINE_KEYFIELD( m_flDelayVoxLockedSound, FIELD_FLOAT, "delaylockedvox" ),
	DEFINE_KEYFIELD( m_flDelayVoxUnlockedSound, FIELD_FLOAT, "delayunlockedvox" ),
	DEFINE_FIELD( m_flNextPlayerUseSound, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_strLockedSound, FIELD_STRING, "lockedsound" ),
	DEFINE_KEYFIELD( m_strUnlockedSound, FIELD_STRING, "unlockedsound" ),
	DEFINE_KEYFIELD( m_strLockedUseSound, FIELD_STRING, "lockedusesound" ),
	DEFINE_KEYFIELD( m_strUnlockedUseSound, FIELD_STRING, "unlockedusesound" ),
	DEFINE_KEYFIELD( m_strLockedUseVox, FIELD_STRING, "lockedusevox" ),
	DEFINE_KEYFIELD( m_strUnlockedUseVox, FIELD_STRING, "unlockedusevox" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_retinalscanner, CProp_RetinalScanner );
