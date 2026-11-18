//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_taunt.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
bool CAI_TauntBehavior::FValidateHintType( CAI_Hint *pHint )
{
	return BaseClass::FValidateHintType( pHint );
}

//-----------------------------------------------------------------------------
bool CAI_TauntBehavior::IsInterruptable( void )
{
	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
int CAI_TauntBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::GetNearestHintNode( void )
{
}

//-----------------------------------------------------------------------------
bool CAI_TauntBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::GatherConditions( void )
{
	BaseClass::GatherConditions();
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_TauntBehavior )

	DECLARE_TASK( TASK_GET_PATH_TO_TAUNT )
	DECLARE_TASK( TASK_TAUNT_INDEFINITE )
	DECLARE_CONDITION( COND_CANCEL_TAUNT )
	DECLARE_CONDITION( COND_CHANGE_HINT )

	DEFINE_SCHEDULE
	(
		SCHED_GARGA_TAUNT,

		"\tTasks\t\tTASK_SET_TOLERANCE_DISTANCE\t\t0\t\tTASK_GET_PATH_TO_TAUNT\t\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_FACE_HINTNODE\t\t\t\t0\t\tTASK_TAUNT_INDEFINITE\t\t\t0\tInterrupts\t\tCOND_CANCEL_TAUNT\t\tCOND_CHANGE_HINT\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_ENEMY_DEAD\t\tCOND_LOST_ENEMY\t\tCOND_HEAVY_DAMAGE"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()
