//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_jump.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
int CAI_JumpBehavior::SelectSchedule( void )
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
bool CAI_JumpBehavior::CanSelectSchedule( void )
{
	return BaseClass::CanSelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::GatherConditionsNotActive( void )
{
	BaseClass::GatherConditionsNotActive();
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::Jump( Vector  const * )
{
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_JumpBehavior )

	DECLARE_CONDITION( COND_CAN_JUMP )
	DECLARE_TASK( TASK_JUMP_TO_ENEMY )
	DECLARE_TASK( TASK_JUMP_TO_TARGET )
	DECLARE_TASK( TASK_JUMP_FORWARD )

	DEFINE_SCHEDULE
	(
		SCHED_JUMP_TO_ENEMY,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\tSCHEDULE:SCHED_JUMP_FORWARD\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\tACTIVITY:ACT_JUMP\t\tTASK_ANNOUNCE_ATTACK\t\t1\t\tTASK_JUMP_TO_ENEMY\t\t\t0"
	)

	DEFINE_SCHEDULE
	(
		SCHED_JUMP_TO_TARGET,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\tSCHEDULE:SCHED_JUMP_FORWARD\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\tACTIVITY:ACT_JUMP\t\tTASK_ANNOUNCE_ATTACK\t\t1\t\tTASK_JUMP_TO_TARGET\t\t\t0"
	)

	DEFINE_SCHEDULE
	(
		SCHED_JUMP_FORWARD,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_JUMP_FORWARD\t\t\t0"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_JumpBehavior )
	DEFINE_FIELD( m_flJumpRange, FIELD_FLOAT ),
	DEFINE_FIELD( m_flJumpSpeed, FIELD_FLOAT ),
END_DATADESC()
