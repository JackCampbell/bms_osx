//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_physbash.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_SWATRIGHTMID;
Activity ACT_SWATRIGHTLOW;
Activity ACT_SWATLEFTMID;
Activity ACT_SWATLEFTLOW;
int AE_SWAT_OBJECT;

//-----------------------------------------------------------------------------
int CAI_PhysicsBashBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CAI_PhysicsBashBehavior::IsInterruptable( void )
{
	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::FoundBlockingOject( void )
{
}

//-----------------------------------------------------------------------------
bool CAI_PhysicsBashBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::GetSwatActivity( void )
{
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_PhysicsBashBehavior )

	DECLARE_ANIMEVENT( AE_SWAT_OBJECT )
	DECLARE_ACTIVITY( ACT_SWATRIGHTMID )
	DECLARE_ACTIVITY( ACT_SWATRIGHTLOW )
	DECLARE_ACTIVITY( ACT_SWATLEFTMID )
	DECLARE_ACTIVITY( ACT_SWATLEFTLOW )
	DECLARE_TASK( TASK_SWAT_OBJECT )

	DEFINE_SCHEDULE
	(
		SCHED_SWAT_OBJECT,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\tSCHEDULE:SCHED_CHASE_ENEMY\t\tTASK_GET_PATH_TO_TARGET\t\t0\t\tTASK_RUN_PATH\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_SWAT_OBJECT\t\t\t0\t\tInterrupts\t\tCOND_ENEMY_DEAD"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_PhysicsBashBehavior )
	DEFINE_FIELD( m_hPhysicsObj, FIELD_EHANDLE ),
	DEFINE_EMBEDDED( m_flPhysAttackTimer ),
END_DATADESC()
