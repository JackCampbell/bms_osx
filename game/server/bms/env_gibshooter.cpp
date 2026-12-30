//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_gibshooter: throws out every gib piece of the model in "mimicgibname", one every "delay"
//			seconds. The number of gibs is the number of "break" pieces in that model: "m_iGibs", "m_flGibLife"
//			and "simulation" from Half-Life 2's env_shooter are not read here.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "vphysics_interface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_GIBSHOOTER_REPEATABLE	( 1 << 0 )			// without it the entity deletes itself after one full set

extern CBaseEntity *BreakModelCreateSingle( CBaseEntity *pOwner, breakmodel_t *pModel, const Vector &position,
	const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, int nSkin, const breakablepropparams_t &params, bool bIgnoreGibLimit );

class CEnv_GibShooter : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnv_GibShooter, CBaseEntity );
	DECLARE_DATADESC();

	CEnv_GibShooter()
	{
		m_iszMimicGibName = MAKE_STRING( "models/humans/scientist.mdl" );
	}

	virtual void Spawn();
	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void InputShoot( inputdata_t &inputdata );
	virtual void Precache();
	void SpawnGib();
	void AdjustGib( CBaseEntity *pOwner, CBaseEntity *pGib );
	virtual void Activate();

private:
	void BuildGibList()
	{
		int nModelIndex = PrecacheModel( STRING( m_iszMimicGibName ) );
		BreakModelList( m_GibModels, nModelIndex, 7.0f, COLLISION_GROUP_DEBRIS );
		m_iGibs = m_iGibMax = m_GibModels.Count();
	}

	CUtlVector< breakmodel_t > m_GibModels;
	QAngle m_angGibRotation;
	int m_iGibs;
	int m_iGibMax;
	float m_flGibAngVelocity;							// spin, on two axes, 10% to 100% of this
	float m_flGibVelocity;								// units per second along the entity's forward direction
	float m_flVariance;									// random part added on each axis, as a share of the forward direction; 0 = always straight
	float m_flDelay;
	string_t m_iszMimicGibName;
};

BEGIN_DATADESC( CEnv_GibShooter )
	DEFINE_KEYFIELD( m_angGibRotation, FIELD_VECTOR, "gibangles" ),
	DEFINE_KEYFIELD( m_flGibAngVelocity, FIELD_FLOAT, "gibanglevelocity" ),
	DEFINE_KEYFIELD( m_flGibVelocity, FIELD_FLOAT, "m_flVelocity" ),
	DEFINE_KEYFIELD( m_flVariance, FIELD_FLOAT, "m_flVariance" ),
	DEFINE_KEYFIELD( m_flDelay, FIELD_FLOAT, "delay" ),
	DEFINE_FIELD( m_iGibs, FIELD_INTEGER ),
	DEFINE_FIELD( m_iGibMax, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_iszMimicGibName, FIELD_STRING, "mimicgibname" ),
	DEFINE_FUNCTION( SpawnGib ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Shoot", InputShoot ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( gibshooter, CEnv_GibShooter );
LINK_ENTITY_TO_CLASS( env_gibshooter, CEnv_GibShooter );

void CEnv_GibShooter::Spawn()
{
	Precache();
	SetSolid( SOLID_NONE );
	AddEffects( EF_NODRAW );
}

void CEnv_GibShooter::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetThink( &CEnv_GibShooter::SpawnGib );
	SetNextThink( gpGlobals->curtime );
}

void CEnv_GibShooter::InputShoot( inputdata_t &inputdata )
{
	SetThink( &CEnv_GibShooter::SpawnGib );
	SetNextThink( gpGlobals->curtime );
}

void CEnv_GibShooter::Precache()
{
	if ( m_GibModels.Count() == 0 )
	{
		BuildGibList();
	}

	PrecacheModel( STRING( m_iszMimicGibName ) );
	PropBreakablePrecacheAll( m_iszMimicGibName );
}

// One piece per call, last one in the model's list first. With "delay" 0 that is one per server tick.
void CEnv_GibShooter::SpawnGib()
{
	if ( m_iGibMax == 0 )
	{
		SetThink( NULL );
		return;
	}

	SetNextThink( gpGlobals->curtime + m_flDelay );

	Vector vecVelocity( 0, 0, 0 );
	AngularImpulse angVelocity( 0, 0, 0 );
	breakablepropparams_t params( GetAbsOrigin(), GetAbsAngles(), vecVelocity, angVelocity );

	CBaseEntity *pGib = BreakModelCreateSingle( this, &m_GibModels[--m_iGibs], GetAbsOrigin(), GetAbsAngles(), vecVelocity, angVelocity, 0, params, true );
	if ( pGib )
	{
		AdjustGib( this, pGib );
	}

	if ( m_iGibs <= 0 )
	{
		if ( HasSpawnFlags( SF_GIBSHOOTER_REPEATABLE ) )
		{
			m_iGibs = m_iGibMax;
			SetThink( NULL );
			SetNextThink( gpGlobals->curtime );
		}
		else
		{
			SetThink( &CBaseEntity::SUB_Remove );
			SetNextThink( gpGlobals->curtime );
		}
	}
}

#ifndef _MSC_VER
inline
#endif
void CEnv_GibShooter::AdjustGib( CBaseEntity *pOwner, CBaseEntity *pGib )
{
	pGib->SetAbsOrigin( GetAbsOrigin() );
	pGib->SetAbsAngles( m_angGibRotation );

	IPhysicsObject *pPhysics = pGib->VPhysicsGetObject();
	if ( pPhysics )
	{
		pPhysics->SetPosition( GetAbsOrigin(), m_angGibRotation, true );

		Vector vecShootDir, vForward, vRight, vUp;
		AngleVectors( GetAbsAngles(), &vForward, &vRight, &vUp );

		vecShootDir = vForward;
		vecShootDir += vRight * random->RandomFloat( -1, 1 ) * m_flVariance;
		vecShootDir += vForward * random->RandomFloat( -1, 1 ) * m_flVariance;
		vecShootDir += vUp * random->RandomFloat( -1, 1 ) * m_flVariance;
		vecShootDir.NormalizeInPlace();

		vecShootDir *= m_flGibVelocity;
		pPhysics->AddVelocity( &vecShootDir, NULL );

		AngularImpulse torque;
		torque.x = m_flGibAngVelocity * random->RandomFloat( 0.1f, 1.0f );
		torque.y = m_flGibAngVelocity * random->RandomFloat( 0.1f, 1.0f );
		torque.z = 0.0f;

		pPhysics->ApplyTorqueCenter( torque * pPhysics->GetMass() );
	}
}

void CEnv_GibShooter::Activate()
{
	if ( m_GibModels.Count() == 0 )
	{
		BuildGibList();
	}

	BaseClass::Activate();
}
