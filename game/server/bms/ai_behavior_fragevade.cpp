//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_fragevade.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar bm_debug_fragevade( "bm_debug_fragevade", "0", 0 );

//-----------------------------------------------------------------------------
bool CAI_FragEvadeBehavior::IsInterruptable( void )
{
	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
int CAI_FragEvadeBehavior::TranslateSchedule( int scheduleType )
{
	return BaseClass::TranslateSchedule( scheduleType );
}

//-----------------------------------------------------------------------------
void CAI_FragEvadeBehavior::BuildScheduleTestBitsNotActive( void )
{
}

//-----------------------------------------------------------------------------
int CAI_FragEvadeBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CAI_FragEvadeBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_FragEvadeBehavior::FindGrenadeCover( CSound*, Vector & )
{
}

//-----------------------------------------------------------------------------
void CAI_FragEvadeBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_FragEvadeBehavior )

	DECLARE_TASK( TASK_RUN_FIND_GRENADE_COVER )

	DEFINE_SCHEDULE
	(
		SCHED_TAKE_COVER_FROM_GRENADE,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\tSCHEDULE:SCHED_TAKE_COVER_FROM_BEST_SOUND\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_RUN_FIND_GRENADE_COVER\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_FACE_REASONABLE\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\tMEMORY:INCOVER\t\tTASK_FACE_SAVEPOSITION\t\t\t0\tInterrupts"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_FragEvadeBehavior )
END_DATADESC()
