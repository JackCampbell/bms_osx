//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_burn.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_BURN;
extern Activity ACT_COMBINE_BUGBAIT;

//-----------------------------------------------------------------------------
bool CAI_BurningBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
int CAI_BurningBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_BurningBehavior::GatherConditionsNotActive( void )
{
	BaseClass::GatherConditionsNotActive();
}

//-----------------------------------------------------------------------------
void CAI_BurningBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
Activity CAI_BurningBehavior::NPC_TranslateActivity( Activity activity )
{
	return BaseClass::NPC_TranslateActivity( activity );
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_BurningBehavior )

	DECLARE_TASK( TASK_DROP_WEAPON )
	DECLARE_ACTIVITY( ACT_BURN )
	DECLARE_ACTIVITY( ACT_COMBINE_BUGBAIT )

	DEFINE_SCHEDULE
	(
		SCHED_BURN,

		"\tTasks\t\tTASK_DROP_WEAPON\t\t\t\t0\t\tTASK_RESET_ACTIVITY\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_BURN\tInterrupts"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()
