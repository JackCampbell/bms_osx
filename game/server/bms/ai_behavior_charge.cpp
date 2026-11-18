//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_charge.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_CHARGE;
Activity ACT_CHARGE_CRASH;
Activity ACT_GESTURE_CHARGE_ATTACK;

//-----------------------------------------------------------------------------
int CAI_ChargeBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::IsInterruptable( void )
{
	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::IsValidPath( void )
{
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::IdealYawChargeUpdate( const Vector &vec )
{
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::ShouldProbeCollideAgainstEntity( CBaseEntity *pEntity )
{
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_ChargeBehavior )

	DECLARE_ACTIVITY( ACT_CHARGE )
	DECLARE_ACTIVITY( ACT_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_GESTURE_CHARGE_ATTACK )
	DECLARE_TASK( TASK_CHARGE )
	DECLARE_TASK( TASK_CHARGE_CRASH )

	DEFINE_SCHEDULE
	(
		SCHED_CHARGE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_CHARGE\t\t\t\t\t0\tInterrupts\t\tCOND_TASK_FAILED\t\tCOND_ENEMY_DEAD\t\tCOND_WEAPON_BLOCKED_BY_FRIEND"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_ChargeBehavior )
	DEFINE_EMBEDDED( m_flChargeTimer ),
END_DATADESC()
