//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Particle beam from this entity towards a target. It damages the first thing it hits,
//			which may be behind the target: the damage does not stop there.
//
//=============================================================================//

#include "cbase.h"
#include "eventqueue.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_PARTICLEBEAM_START_ON	( 1 << 0 )

#define PARTICLEBEAM_THINK_INTERVAL	0.1f

class CEnvParticleBeam : public CPointEntity
{
public:
	DECLARE_CLASS( CEnvParticleBeam, CPointEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	virtual void Precache();
	virtual int UpdateTransmitState();
	virtual void Spawn();
	virtual void Activate();

	void InputTurnOff( inputdata_t &inputdata );
	void InputTurnOn( inputdata_t &inputdata );
	void BeamThink();

private:
	float m_flNextDamageTime;
	float m_flDamage;
	float m_flDamageTick;
	string_t m_strTargetName;
	EHANDLE m_hTargetEntity;
	CNetworkVar( string_t, m_strParticleBeamName );
	CNetworkVar( bool, m_bState );
	CNetworkVector( m_vTarget );
};

BEGIN_DATADESC( CEnvParticleBeam )
	DEFINE_FIELD( m_hTargetEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bState, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_strParticleBeamName, FIELD_STRING, "particlebeam" ),
	DEFINE_KEYFIELD( m_strTargetName, FIELD_STRING, "target" ),
	// "damage" is dealt every "damagetick" seconds, checked only every 0.1 s.
	DEFINE_KEYFIELD( m_flDamage, FIELD_FLOAT, "damage" ),
	DEFINE_KEYFIELD( m_flDamageTick, FIELD_FLOAT, "damagetick" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_FUNCTION( BeamThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CEnvParticleBeam, DT_EnvParticleBeam )
	SendPropVector( SENDINFO( m_vTarget ) ),
	SendPropBool( SENDINFO( m_bState ) ),
	SendPropStringT( SENDINFO( m_strParticleBeamName ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( env_particle_beam, CEnvParticleBeam );

void CEnvParticleBeam::Precache()
{
	PrecacheParticleSystem( STRING( m_strParticleBeamName.Get() ) );
}

int CEnvParticleBeam::UpdateTransmitState()
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CEnvParticleBeam::Spawn()
{
	Precache();
	BaseClass::Spawn();
}

void CEnvParticleBeam::Activate()
{
	if ( HasSpawnFlags( SF_PARTICLEBEAM_START_ON ) )
	{
		g_EventQueue.AddEvent( this, "TurnOn", 0.1f, this, this );
	}

	BaseClass::Activate();
}

void CEnvParticleBeam::InputTurnOff( inputdata_t &inputdata )
{
	if ( !m_bState )
		return;

	m_bState = false;
	SetThink( NULL );
}

void CEnvParticleBeam::InputTurnOn( inputdata_t &inputdata )
{
	if ( m_bState )
		return;

	const char *pszTargetName = STRING( m_strTargetName );
	m_hTargetEntity = gEntList.FindEntityByName( NULL, pszTargetName );
	if ( !gEntList.FindEntityByName( NULL, pszTargetName ) )
	{
		Msg( "Entity %s has no target or target %s does not exist\n", pszTargetName, pszTargetName );
		return;
	}

	m_flNextDamageTime = gpGlobals->curtime + m_flDamageTick;
	m_bState = true;

	SetThink( &CEnvParticleBeam::BeamThink );
	SetNextThink( gpGlobals->curtime );
}

void CEnvParticleBeam::BeamThink()
{
	// Trap: after its target is gone the beam still counts as on, so it needs TurnOff before TurnOn works again.
	if ( !m_hTargetEntity )
	{
		SetThink( NULL );
		return;
	}

	m_vTarget = m_hTargetEntity->GetAbsOrigin();

	if ( gpGlobals->curtime > m_flNextDamageTime && m_flDamage > 0.0f )
	{
		Vector vecDir = m_vTarget.Get() - GetAbsOrigin();
		vecDir.NormalizeInPlace();
		if ( vecDir.IsZero() )
		{
			AngleVectors( GetAbsAngles(), &vecDir, NULL, NULL );
		}

		trace_t tr;
		CTraceFilterSimple filter( this, COLLISION_GROUP_NONE );
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecDir * MAX_TRACE_LENGTH, MASK_SHOT & ~CONTENTS_GRATE, &filter, &tr );

		if ( tr.DidHit() )
		{
			ClearMultiDamage();
			CTakeDamageInfo info( this, this, m_flDamage, DMG_ENERGYBEAM );
			CalculateMeleeDamageForce( &info, vecDir, tr.endpos );
			tr.m_pEnt->DispatchTraceAttack( info, vecDir, &tr );
			ApplyMultiDamage();
		}

		m_flNextDamageTime = gpGlobals->curtime + m_flDamageTick;
	}

	SetNextThink( gpGlobals->curtime + PARTICLEBEAM_THINK_INTERVAL );
}
