//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_drown.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_DROWN;

//-----------------------------------------------------------------------------
bool CAI_DrowningBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
int CAI_DrowningBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_DrowningBehavior::GatherConditionsNotActive( void )
{
	BaseClass::GatherConditionsNotActive();
}

//-----------------------------------------------------------------------------
void CAI_DrowningBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_DrowningBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_DrowningBehavior )

	DECLARE_ACTIVITY( ACT_DROWN )
	DECLARE_TASK( TASK_DROWN )

	DEFINE_SCHEDULE
	(
		SCHED_DROWN,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\tSCHEDULE:SCHED_DROWN_FAIL\t\tTASK_SET_ACTIVITY\t\t\tACTIVITY:ACT_DROWN\t\tTASK_DROWN\t\t\t\t\t0"
	)

	DEFINE_SCHEDULE
	(
		SCHED_DROWN_FAIL,

		"\tTasks\t\tTASK_DROWN\t\t\t\t\t0"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()
