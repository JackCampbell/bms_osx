//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Particle tesla: random particle arcs from the entity to nearby
//			world geometry, with a decal where they hit.
//
//=============================================================================//

#include "cbase.h"
#include "particles_new.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_Env_ParticleTesla : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_Env_ParticleTesla, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_Env_ParticleTesla()
	{
		SetNextClientThink( CLIENT_THINK_NEVER );
	}

	virtual void ReceiveMessage( int classID, bf_read &msg );
	virtual void ClientThink();

private:
	Vector	m_vMins;
	Vector	m_vMaxs;
	int		m_iMinCount;
	int		m_iMaxCount;
	int		m_iRange;
	float	m_flFrequency;								// seconds between bursts, not bursts per second
	char	m_strParticleTeslaName[256];
	char	m_strDecalName[256];
};

IMPLEMENT_CLIENTCLASS_DT( C_Env_ParticleTesla, DT_Env_ParticleTesla, CEnv_ParticleTesla )
	RecvPropVector( RECVINFO( m_vMins ) ),
	RecvPropVector( RECVINFO( m_vMaxs ) ),
	RecvPropString( RECVINFO_STRING( m_strDecalName ) ),
	RecvPropString( RECVINFO_STRING( m_strParticleTeslaName ) ),
	RecvPropFloat( RECVINFO( m_flFrequency ) ),
	RecvPropInt( RECVINFO( m_iMinCount ) ),
	RecvPropInt( RECVINFO( m_iMaxCount ) ),
	RecvPropInt( RECVINFO( m_iRange ) ),
END_RECV_TABLE()

void C_Env_ParticleTesla::ClientThink()
{
#ifdef _MSC_VER
	Vector vecRight, vecUp;
#else
	Vector vecForward, vecRight, vecUp;
#endif

	// Rolls a new limit on every pass: at least mincount + 1 arcs and at most maxcount + 1, mostly near the low end.
	for ( int i = 0; i <= random->RandomInt( m_iMinCount, m_iMaxCount ); i++ )
	{
		CNewParticleEffect *pEffect = ParticleProp()->Create( m_strParticleTeslaName, PATTACH_CUSTOMORIGIN, 0 );
		if ( !pEffect )
		{
			SetNextClientThink( CLIENT_THINK_NEVER );
			break;
		}

		Vector vecOffset;
		vecOffset.x = RandomFloat( m_vMins.x, m_vMaxs.x ) * m_iRange;
		vecOffset.y = RandomFloat( m_vMins.y, m_vMaxs.y ) * m_iRange;
		vecOffset.z = RandomFloat( m_vMins.z, m_vMaxs.z ) * m_iRange;

		trace_t tr;
#ifdef _MSC_VER
		Vector vecEnd = GetAbsOrigin() + vecOffset;
		UTIL_TraceLine( GetAbsOrigin(), vecEnd, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

		Vector vecForward = tr.endpos - tr.startpos;
#else
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecOffset, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr );

		vecForward = tr.endpos - tr.startpos;
#endif
		vecForward.NormalizeInPlace();

		VectorVectors( vecForward, vecRight, vecUp );
		pEffect->SetControlPoint( 0, tr.startpos );
		pEffect->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
		pEffect->SetControlPoint( 1, tr.endpos );

		UTIL_DecalTrace( &tr, m_strDecalName );
	}

	SetNextClientThink( gpGlobals->curtime + m_flFrequency );
}

void C_Env_ParticleTesla::ReceiveMessage( int classID, bf_read &msg )
{
	if ( classID != GetClientClass()->m_ClassID )
	{
		BaseClass::ReceiveMessage( classID, msg );
		return;
	}

	if ( msg.ReadByte() == 1 )
	{
		SetNextClientThink( gpGlobals->curtime + m_flFrequency );
	}
	else
	{
		SetNextClientThink( CLIENT_THINK_NEVER );
	}
}
