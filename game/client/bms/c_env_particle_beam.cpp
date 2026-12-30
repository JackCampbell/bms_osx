//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Particle system stretched from the entity to whatever it hits
//			in the direction of its target. Only brushes stop it here, while the damage on the server
//			also stops at props and characters.
//
//=============================================================================//

#include "cbase.h"
#include "particles_new.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_EnvParticleBeam : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_EnvParticleBeam, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	virtual ~C_EnvParticleBeam();

	virtual void NotifyShouldTransmit( ShouldTransmitState_t state );
	virtual void ClientThink();

private:
	void StopBeam()
	{
		if ( m_pBeam )
		{
			m_pBeam->StopEmission();
			m_pBeam->SetControlPointEntity( 0, NULL );
			m_pBeam->SetControlPointEntity( 1, NULL );
			m_pBeam = NULL;
		}
	}

	CNewParticleEffect *m_pBeam;
	Vector	m_vTarget;
	Vector	m_vCurTarget;
	bool	m_bState;									// not checked: the beam is drawn even while turned off
	char	m_strParticleBeamName[256];
};

IMPLEMENT_CLIENTCLASS_DT( C_EnvParticleBeam, DT_EnvParticleBeam, CEnvParticleBeam )
	RecvPropVector( RECVINFO( m_vTarget ) ),
	RecvPropBool( RECVINFO( m_bState ) ),
	RecvPropString( RECVINFO_STRING( m_strParticleBeamName ) ),
END_RECV_TABLE()

C_EnvParticleBeam::~C_EnvParticleBeam()
{
	StopBeam();
}

void C_EnvParticleBeam::NotifyShouldTransmit( ShouldTransmitState_t state )
{
	BaseClass::NotifyShouldTransmit( state );

	if ( state == SHOULDTRANSMIT_END )
	{
		StopBeam();
	}

	if ( state == SHOULDTRANSMIT_START )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void C_EnvParticleBeam::ClientThink()
{
	if ( !m_pBeam )
	{
		m_vCurTarget = m_vTarget;
		m_pBeam = ParticleProp()->Create( m_strParticleBeamName, PATTACH_ABSORIGIN_FOLLOW, 0 );
		if ( !m_pBeam )
		{
			SetNextClientThink( CLIENT_THINK_NEVER );
			return;
		}
	}

	// Closes 10 percent of the gap every frame, so the beam follows faster at a high frame rate.
	VectorLerp( m_vCurTarget, m_vTarget, 0.1f, m_vCurTarget );

	Vector vecDir = m_vCurTarget - GetAbsOrigin();
	vecDir.NormalizeInPlace();
	if ( vecDir.IsZero() )
	{
		AngleVectors( GetAbsAngles(), &vecDir, NULL, NULL );
	}

	trace_t tr;
	CTraceFilterSimple filter( this, COLLISION_GROUP_NONE );
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecDir * MAX_TRACE_LENGTH, MASK_SOLID_BRUSHONLY, &filter, &tr );

	Vector vecForward = tr.endpos - tr.startpos;
	vecForward.NormalizeInPlace();

	Vector vecRight, vecUp;
	VectorVectors( vecForward, vecRight, vecUp );
	m_pBeam->SetControlPoint( 0, tr.startpos );
	m_pBeam->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );

	vecForward *= -1.0f;
	VectorVectors( vecForward, vecRight, vecUp );
	m_pBeam->SetControlPoint( 1, tr.endpos );
	m_pBeam->SetControlPointOrientation( 1, vecForward, vecRight, vecUp );
}
