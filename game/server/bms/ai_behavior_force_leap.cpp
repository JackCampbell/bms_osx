//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_force_leap.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

int AE_BEGIN_LEAP;

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::GatherConditionsNotActive( void )
{
	BaseClass::GatherConditionsNotActive();
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::BuildScheduleTestBits( void )
{
	BaseClass::BuildScheduleTestBits();
}

//-----------------------------------------------------------------------------
bool CAI_ForceLeapBehavior::IsInterruptable( void )
{
	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
bool CAI_ForceLeapBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
int CAI_ForceLeapBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::Initiate( Vector const &, Activity )
{
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::ApplyLeapVelocity( void )
{
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_ForceLeapBehavior )

	DECLARE_ANIMEVENT( AE_BEGIN_LEAP )
	DECLARE_CONDITION( COND_FORCE_LEAP_TO_TARGET )
	DECLARE_TASK( TASK_BEGIN_JUMP )
	DECLARE_TASK( TASK_LEAP_PROCESS )
	DECLARE_TASK( TASK_END_JUMP )

	DEFINE_SCHEDULE
	(
		SCHED_FORCE_LEAP,

		"\tTasks\t\tTASK_STOP_MOVING\t\t0\t\tTASK_BEGIN_JUMP\t\t\t0\t\tTASK_LEAP_PROCESS\t\t0\t\tTASK_END_JUMP\t\t\t0\tInterrupts\t\tCOND_TASK_FAILED"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()
