//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_particle_tesla: bursts of electric arcs to nearby walls. The client picks where they go and
//			draws them (c_env_particle_tesla.cpp); the server only says on or off. They do no damage.
//
//=============================================================================//

#include "cbase.h"
#include "eventqueue.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_PARTICLETESLA_START_ON		1
#define SF_PARTICLETESLA_NORMALIZE		2

class CEnv_ParticleTesla : public CPointEntity
{
public:
	DECLARE_CLASS( CEnv_ParticleTesla, CPointEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CEnv_ParticleTesla()
	{
		m_strParticleTeslaName = NULL_STRING;
	}

	virtual void Spawn()
	{
		Precache();
		BaseClass::Spawn();

		if ( m_spawnflags & SF_PARTICLETESLA_NORMALIZE )
		{
			m_vMins.NormalizeInPlace();
			m_vMaxs.NormalizeInPlace();
		}
	}

	virtual void Precache()
	{
		PrecacheParticleSystem( STRING( m_strParticleTeslaName.Get() ) );
	}

	virtual int UpdateTransmitState()
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}

	virtual void Activate()
	{
		if ( HasSpawnFlags( SF_PARTICLETESLA_START_ON ) )
		{
			g_EventQueue.AddEvent( this, "TurnOn", 0.1f, this, this );
		}

		BaseClass::Activate();
	}

	void InputTurnOn( inputdata_t &inputdata )
	{
		// "life" is seconds until it turns itself off. Only exactly -1 stays on; 0 or no value turns off at once.
		if ( m_flLife != -1.0f )
		{
			g_EventQueue.AddEvent( this, "TurnOff", m_flLife, this, this );
		}

		EntityMessageBegin( this, true );
			WRITE_BYTE( 1 );
		MessageEnd();

		m_OnTurnOn.FireOutput( this, this );
	}

	void InputTurnOff( inputdata_t &inputdata )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 0 );
		MessageEnd();

		m_OnTurnOff.FireOutput( this, this );
	}

private:
	float m_flLife;
	CNetworkVar( int, m_iMinCount );
	CNetworkVar( int, m_iMaxCount );
	CNetworkVar( int, m_iRange );
	CNetworkVar( float, m_flFrequency );
	COutputEvent m_OnTurnOn;
	COutputEvent m_OnTurnOff;
	CNetworkVar( string_t, m_strDecalName );
	CNetworkVar( string_t, m_strParticleTeslaName );
	Vector m_vMins;
	Vector m_vMaxs;
};

BEGIN_DATADESC( CEnv_ParticleTesla )
	DEFINE_KEYFIELD( m_vMins, FIELD_POSITION_VECTOR, "min" ),
	DEFINE_KEYFIELD( m_vMaxs, FIELD_POSITION_VECTOR, "max" ),
	DEFINE_KEYFIELD( m_iRange, FIELD_INTEGER, "range" ),	// units; "min" and "max" are multiplied by this
	DEFINE_KEYFIELD( m_iMinCount, FIELD_INTEGER, "mincount" ),
	DEFINE_KEYFIELD( m_iMaxCount, FIELD_INTEGER, "maxcount" ),
	DEFINE_KEYFIELD( m_flLife, FIELD_FLOAT, "life" ),
	DEFINE_KEYFIELD( m_flFrequency, FIELD_FLOAT, "frequency" ),	// seconds between bursts, not bursts per second
	DEFINE_KEYFIELD( m_strParticleTeslaName, FIELD_STRING, "particletesla" ),
	DEFINE_KEYFIELD( m_strDecalName, FIELD_STRING, "decalname" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_OUTPUT( m_OnTurnOn, "OnTurnOn" ),
	DEFINE_OUTPUT( m_OnTurnOff, "OnTurnOff" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CEnv_ParticleTesla, DT_Env_ParticleTesla )
	SendPropVector( SENDINFO_NOCHECK( m_vMins ), 0, SPROP_COORD_MP ),
	SendPropVector( SENDINFO_NOCHECK( m_vMaxs ), 0, SPROP_COORD_MP ),
	SendPropStringT( SENDINFO( m_strDecalName ) ),
	SendPropStringT( SENDINFO( m_strParticleTeslaName ) ),
	SendPropFloat( SENDINFO( m_flFrequency ), 0, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_iMinCount ) ),
	SendPropInt( SENDINFO( m_iMaxCount ) ),
	SendPropInt( SENDINFO( m_iRange ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( env_particle_tesla, CEnv_ParticleTesla );
