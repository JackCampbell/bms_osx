//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Trigger that pushes touching entities upwards
//
//=============================================================================//

#include "cbase.h"
#include "triggers.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CTriggerLift : public CBaseTrigger
{
public:
	DECLARE_CLASS( CTriggerLift, CBaseTrigger );
	DECLARE_DATADESC();

	virtual void Spawn()
	{
		BaseClass::Spawn();
		InitTrigger();

		SetContextThink( m_bDisabled ? NULL : &CTriggerLift::LiftThink, gpGlobals->curtime + gpGlobals->interval_per_tick, "LiftThink" );
	}

	virtual void InputEnable( inputdata_t &inputdata )
	{
		Enable();
		SetContextThink( &CTriggerLift::LiftThink, gpGlobals->curtime + gpGlobals->interval_per_tick, "LiftThink" );
	}

	virtual void InputDisable( inputdata_t &inputdata )
	{
		Disable();
		SetContextThink( NULL, gpGlobals->curtime + gpGlobals->interval_per_tick, "LiftThink" );
	}

	void LiftThink()
	{
		Vector vecImpulse( 0, 0, m_flLiftAcceleration );

		for ( int i = 0; i < m_hTouchingEntities.Count(); i++ )
		{
			CBaseEntity *pEntity = m_hTouchingEntities[i];
			if ( !pEntity )
				continue;

			if ( pEntity->GetAbsVelocity().z > m_flClampSpeed )
				continue;

			if ( !m_hTouchingEntities[i]->IsPlayer() && m_hTouchingEntities[i]->VPhysicsGetObject() )
			{
				m_hTouchingEntities[i]->VPhysicsGetObject()->AddVelocity( &vecImpulse, NULL );
			}
			else
			{
				m_hTouchingEntities[i]->ApplyAbsVelocityImpulse( vecImpulse );
			}
		}

		SetContextThink( &CTriggerLift::LiftThink, gpGlobals->curtime + gpGlobals->interval_per_tick, "LiftThink" );
	}

private:
	float m_flLiftAcceleration;
	float m_flClampSpeed;
};

BEGIN_DATADESC( CTriggerLift )
	DEFINE_FUNCTION( LiftThink ),
	DEFINE_KEYFIELD( m_flLiftAcceleration, FIELD_FLOAT, "liftaccel" ),
	DEFINE_KEYFIELD( m_flClampSpeed, FIELD_FLOAT, "clampspeed" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_lift, CTriggerLift );
