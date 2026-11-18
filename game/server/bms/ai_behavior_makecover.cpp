//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_makecover.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_FLIP_COVER_PROP;

//-----------------------------------------------------------------------------
int CAI_MakeCover::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::SetCoverProp( CBaseEntity *pEntity )
{
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::CheckForCoverProps( void )
{
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
bool CAI_MakeCover::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_MakeCover )

	DECLARE_CONDITION( COND_FOUND_PROP )
	DECLARE_ACTIVITY( ACT_FLIP_COVER_PROP )
	DECLARE_TASK( TASK_GET_PATH_TO_PROP )
	DECLARE_TASK( TASK_FLIP_PROP )

	DEFINE_SCHEDULE
	(
		SCHED_MAKE_COVER_PROP,

		"\tTasks\t\t\t\t\t\t\t\t\t\t\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\t\tTASK_STORE_LASTPOSITION\t\t\t\t0\t\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t24\t\t\tTASK_GET_PATH_TO_PROP\t\t\t\t0\t\t\tTASK_RUN_PATH\t\t\t\t\t\t0\t\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\t\tTASK_FLIP_PROP\t\t\t\t\t\t0\t\t\tTASK_CLEAR_LASTPOSITION\t\t\t\t0\t\t\t\t\t\t\t\t\t\t\t\t\t\tInterrupts\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_MakeCover )
END_DATADESC()
