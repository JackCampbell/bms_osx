//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Owns an env_doppler_emitter that an entity can attach and toggle: helicopter rotors, the alien
//			controller's hover, the gargantua's breath and the ichthyosaur's swimming.
//
//=============================================================================//

#include "cbase.h"
#include "dopplereffecthelper.h"
#include "baseanimating.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_SIMPLE_DATADESC( CDopplerEffectHelper )
	DEFINE_FIELD( m_hEntity, FIELD_EHANDLE ),
END_DATADESC()

CDopplerEffectHelper::CDopplerEffectHelper( const char *pszSoundName, float flVolume, float flPitch, float flDistance ) :
	m_flVolume( flVolume ),
	m_flPitch( flPitch ),
	m_flDistance( flDistance ),
	m_pszSoundName( pszSoundName )
{
}

void CDopplerEffectHelper::Precache()
{
	CBaseEntity::PrecacheScriptSound( m_pszSoundName );
}

void CDopplerEffectHelper::TurnOn()
{
	if ( m_hEntity )
	{
		m_hEntity->AcceptInput( "TurnOn", m_hEntity, m_hEntity, variant_t(), 0 );
	}
}

void CDopplerEffectHelper::TurnOff( float flDelay )
{
	if ( !m_hEntity )
		return;

	if ( flDelay == 0.0f )
	{
		m_hEntity->AcceptInput( "TurnOff", m_hEntity, m_hEntity, variant_t(), 0 );
	}
	else
	{
		g_EventQueue.CancelEventOn( m_hEntity, "TurnOff" );
		g_EventQueue.AddEvent( m_hEntity, "TurnOff", variant_t(), flDelay, m_hEntity, m_hEntity );
	}
}

void CDopplerEffectHelper::AttachTo( CBaseEntity *pParent )
{
	CreateEntityIfRequired();

	if ( m_hEntity )
	{
		m_hEntity->SetParent( pParent );
		m_hEntity->SetLocalOrigin( vec3_origin );
	}
}

void CDopplerEffectHelper::AttachTo( CBaseAnimating *pParent, const char *pszAttachment )
{
	CreateEntityIfRequired();

	if ( m_hEntity )
	{
		m_hEntity->SetParent( pParent, pParent->LookupAttachment( pszAttachment ) );
		m_hEntity->SetLocalOrigin( vec3_origin );
	}
}

void CDopplerEffectHelper::CreateEntityIfRequired()
{
	if ( !m_hEntity )
	{
		m_hEntity = CBaseEntity::CreateNoSpawn( "env_doppler_emitter", vec3_origin, vec3_angle );
		if ( m_hEntity )
		{
			m_hEntity->KeyValue( "volume", UTIL_VarArgs( "%f", m_flVolume ) );
			m_hEntity->KeyValue( "pitch", UTIL_VarArgs( "%f", m_flPitch ) );
			m_hEntity->KeyValue( "distance", UTIL_VarArgs( "%f", m_flDistance ) );
			m_hEntity->KeyValue( "soundname", m_pszSoundName );
			m_hEntity->Spawn();

			TurnOff( 0 );
		}
		else
		{
			Warning( "Unable to create env_doppler_emitter\n" );
		}
	}
}
