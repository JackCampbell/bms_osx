//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Jumps at an enemy that is visible and within the jump range. Used by npc_snark, which sets the range and speed.
//			A range of 0 (the default) means it never jumps.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_jump.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
CAI_JumpBehavior::CAI_JumpBehavior()
{
	m_flJumpRange = 0.0f;
	m_flJumpSpeed = 0.0f;
}

//-----------------------------------------------------------------------------
int CAI_JumpBehavior::SelectSchedule( void )
{
	if ( GetEnemy() )
		return SCHED_JUMP_TO_ENEMY;

	if ( GetTarget() )
		return SCHED_JUMP_TO_TARGET;

	return SCHED_JUMP_FORWARD;
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_JUMP_TO_ENEMY:
	case TASK_JUMP_TO_TARGET:
	case TASK_JUMP_FORWARD:
		GetOuter()->AutoMovement();
		if ( GetOuter()->GetFlags() & FL_ONGROUND )
		{
			TaskComplete();
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
bool CAI_JumpBehavior::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	if ( HasCondition( COND_CAN_JUMP ) )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::GatherConditionsNotActive( void )
{
#ifdef _MSC_VER
	if ( m_flJumpRange <= 0.0f )
		return;

	if ( GetEnemy() && ( GetOuter()->GetFlags() & FL_ONGROUND ) && GetOuter()->FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) && ( GetEnemy()->GetAbsOrigin() - GetOuter()->GetAbsOrigin() ).LengthSqr() <= Square( m_flJumpRange ) )
	{
		trace_t tr;
		UTIL_TraceEntity( GetOuter(), GetOuter()->GetAbsOrigin(), GetOuter()->GetAbsOrigin() + Vector( 0, 0, 1 ), GetOuter()->PhysicsSolidMaskForEntity(), &tr );

		if ( !tr.DidHit() )
		{
			SetCondition( COND_BETTER_WEAPON_AVAILABLE );
			SetCondition( COND_CAN_JUMP );
		}
	}
#else
	if ( m_flJumpRange > 0.0f )
	if ( GetEnemy() && ( GetOuter()->GetFlags() & FL_ONGROUND ) && GetOuter()->FVisible( GetEnemy(), MASK_BLOCKLOS, NULL ) && ( GetEnemy()->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr() <= m_flJumpRange * m_flJumpRange )
	{
		trace_t tr;
		UTIL_TraceEntity( GetOuter(), GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, 1 ), GetOuter()->PhysicsSolidMaskForEntity(), &tr );

		if ( tr.fraction >= 1.0f && !tr.allsolid && !tr.startsolid )
		{
			SetCondition( COND_BETTER_WEAPON_AVAILABLE );
			SetCondition( COND_CAN_JUMP );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
bool CAI_JumpBehavior::Jump( const Vector *pvecTarget )
{
	GetOuter()->SetIdealActivity( ACT_GLIDE );

	Vector vecJump;
	if ( pvecTarget )
	{
		Vector vecMins = GetOuter()->CollisionProp()->OBBMins();
		Vector vecMaxs = GetOuter()->CollisionProp()->OBBMaxs();
		vecJump = VecCheckThrow( GetOuter(), GetOuter()->WorldSpaceCenter(), *pvecTarget, m_flJumpSpeed, 1.0f, &vecMins, &vecMaxs );
	}
	else
	{
		Vector vecForward, vecUp;
		GetOuter()->GetVectors( &vecForward, NULL, &vecUp );
		vecJump = vecForward + vecUp * 0.5f;
		VectorNormalize( vecJump );
		vecJump *= m_flJumpSpeed;
	}

	if ( vecJump.IsZero() )
		return false;

	SetCondition( COND_FLOATING_OFF_GROUND );
	GetOuter()->SetGroundEntity( NULL );
	GetOuter()->ApplyAbsVelocityImpulse( vecJump );
	return true;
}

//-----------------------------------------------------------------------------
void CAI_JumpBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_JUMP_TO_ENEMY:
		if ( GetEnemy() )
		{
			Vector vecEnemy = GetEnemy()->BodyTarget( GetAbsOrigin() );
			if ( Jump( &vecEnemy ) )
			{
				GetOuter()->AlertSound();
				break;
			}
		}
		TaskFail( FAIL_NO_ENEMY );
		break;

	case TASK_JUMP_TO_TARGET:
		if ( GetTarget() )
		{
			Vector vecTarget = GetTarget()->WorldSpaceCenter();
			if ( Jump( &vecTarget ) )
			{
				GetOuter()->AlertSound();
				break;
			}
		}
		TaskFail( FAIL_NO_TARGET );
		break;

	case TASK_JUMP_FORWARD:
		Jump( NULL );
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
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
