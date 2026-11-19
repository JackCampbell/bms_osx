//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_eat.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_EAT;
int AE_EAT_GIB;

//-----------------------------------------------------------------------------
void CAI_EatBehavior::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CAI_EatBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
int CAI_EatBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_EatBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_EatBehavior::CheckForCorpses( void )
{
}

//-----------------------------------------------------------------------------
bool CAI_EatBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_EatBehavior )

	DECLARE_CONDITION( COND_FOUND_CORPSE )
	DECLARE_CONDITION( COND_SMELL_FOOD )
	DECLARE_ANIMEVENT( AE_EAT_GIB )
	DECLARE_ACTIVITY( ACT_EAT )
	DECLARE_TASK( TASK_SET_NEXT_SNIFF )
	DECLARE_TASK( TASK_GET_PATH_TO_CORPSE )
	DECLARE_TASK( TASK_EAT_CORPSE )

	DEFINE_SCHEDULE
	(
		SCHED_EAT_CORPSE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_STORE_LASTPOSITION\t\t\t\t0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t24\t\tTASK_GET_PATH_TO_CORPSE\t\t\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_EAT_CORPSE\t\t\t\t\t\t0\t\tTASK_SET_NEXT_SNIFF\t\t\t\t\t30\t\tTASK_GET_PATH_TO_LASTPOSITION\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_CLEAR_LASTPOSITION\t\t\t\t0\t\tInterrupts\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_NEW_ENEMY\t\tCOND_HEAR_BULLET_IMPACT\t\tCOND_HEAR_COMBAT\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_PHYSICS_DANGER\t\tCOND_NEW_ENEMY\t\tCOND_PROVOKED\t\tCOND_SEE_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_EAT_FOOD,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_SET_NEXT_SNIFF\t\t\t\t\t10\t\tTASK_STORE_LASTPOSITION\t\t\t\t0\t\tTASK_GET_PATH_TO_BESTSCENT\t\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_SET_ACTIVITY\t\t\t\t\tACTIVITY:ACT_EAT\t\tTASK_WAIT\t\t\t\t\t\t\t12\t\tTASK_SET_NEXT_SNIFF\t\t\t\t\t30\t\tTASK_GET_PATH_TO_LASTPOSITION\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_CLEAR_LASTPOSITION\t\t\t\t0\t\tInterrupts\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_NEW_ENEMY\t\tCOND_HEAR_BULLET_IMPACT\t\tCOND_HEAR_COMBAT\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_PHYSICS_DANGER\t\tCOND_NEW_ENEMY\t\tCOND_PROVOKED\t\tCOND_SEE_ENEMY"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_EatBehavior )
	DEFINE_FIELD( m_hCorpse, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextCorpseSniff, FIELD_TIME ),
END_DATADESC()
