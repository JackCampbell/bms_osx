//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs after the NPC's target (SetTarget) until it can attack. Does nothing until SetActive( true ).
//			Used by npc_gargantua for its inputs ChasePlayer and EndChase.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_chase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
int CAI_ChaseBehavior::SelectSchedule( void )
{
	return SCHED_CHASE;
}

//-----------------------------------------------------------------------------
void CAI_ChaseBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_CHASE_PATH:
		{
			if ( !GetTarget() )
			{
				TaskFail( FAIL_NO_TARGET );
				break;
			}

			if ( GetNavigator()->SetGoal( AI_NavGoal_t( GOALTYPE_TARGETENT, AIN_DEF_ACTIVITY, AIN_DEF_TOLERANCE, AIN_UPDATE_TARGET_POS ) ) )
			{
				TaskComplete();
			}
			else
			{
				TaskFail( FAIL_NO_ROUTE );
			}
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CAI_ChaseBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
bool CAI_ChaseBehavior::CanSelectSchedule( void )
{
	if ( !m_bIsActive )
		return false;

	if ( !GetTarget() )
		return false;

	return !GetOuter()->HasConditionsToInterruptSchedule( GetClassScheduleIdSpace()->ScheduleLocalToGlobal( SCHED_CHASE ) );
}

//-----------------------------------------------------------------------------
void CAI_ChaseBehavior::SetActive( bool bActive )
{
	m_bIsActive = bActive;
	NotifyChangeBehaviorStatus();
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_ChaseBehavior )

	DECLARE_TASK( TASK_GET_CHASE_PATH )

	DEFINE_SCHEDULE
	(
		SCHED_CHASE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_SET_FAIL_SCHEDULE\tSCHEDULE:SCHED_CHASE\t\tTASK_GET_CHASE_PATH\t\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t0\t\tInterrupts\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_TASK_FAILED"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_ChaseBehavior )
	DEFINE_FIELD( m_bIsActive, FIELD_BOOLEAN ),
END_DATADESC()
