//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Owns an info_particle_system that an entity can attach and toggle: muzzle flashes of the Apache
//			and ceiling sentry, the gargantua's eye. AttachTo must come first; TurnOn alone does nothing.
//
//=============================================================================//

#include "cbase.h"
#include "particleemitterhelper.h"
#include "baseanimating.h"
#include "eventqueue.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_SIMPLE_DATADESC( CParticleEmitterHelper )
	DEFINE_FIELD( m_hEmitter, FIELD_EHANDLE ),
	DEFINE_FIELD( m_strParticleName, FIELD_STRING ),
END_DATADESC()

CParticleEmitterHelper::CParticleEmitterHelper( const char *pszParticleName )
{
	m_strParticleName = AllocPooledString( pszParticleName );
}

void CParticleEmitterHelper::AttachTo( CBaseAnimating *pParent, const char *pszAttachment )
{
	CreateEmitter();

	if ( !m_hEmitter )
		return;

	m_hEmitter->SetParent( pParent, pszAttachment ? pParent->LookupAttachment( pszAttachment ) : -1 );
	m_hEmitter->SetLocalOrigin( vec3_origin );
	m_hEmitter->SetLocalAngles( vec3_angle );
}

void CParticleEmitterHelper::Precache()
{
	PrecacheParticleSystem( STRING( m_strParticleName ) );
}

void CParticleEmitterHelper::TurnOn()
{
	if ( m_hEmitter )
	{
		m_hEmitter->AcceptInput( "Start", m_hEmitter, m_hEmitter, variant_t(), 0 );
	}
}

void CParticleEmitterHelper::TurnOff( float flDelay )
{
	if ( !m_hEmitter )
		return;

	if ( flDelay == 0.0f )
	{
		m_hEmitter->AcceptInput( "Stop", m_hEmitter, m_hEmitter, variant_t(), 0 );
	}
	else
	{
		g_EventQueue.CancelEventOn( m_hEmitter, "Stop" );
		g_EventQueue.AddEvent( m_hEmitter, "Stop", variant_t(), flDelay, m_hEmitter, m_hEmitter );
	}
}

void CParticleEmitterHelper::CreateEmitter()
{
	if ( !m_hEmitter )
	{
		m_hEmitter = CBaseEntity::CreateNoSpawn( "info_particle_system", vec3_origin, vec3_angle );
		if ( m_hEmitter )
		{
			m_hEmitter->KeyValue( "start_active", "0" );
			m_hEmitter->KeyValue( "effect_name", STRING( m_strParticleName ) );
			m_hEmitter->Spawn();
			m_hEmitter->Activate();

			TurnOff( 0 );
		}
		else
		{
			Warning( "Unable to create info_particle_system\n" );
		}
	}
}
