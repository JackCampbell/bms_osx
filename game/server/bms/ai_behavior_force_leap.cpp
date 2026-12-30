//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Throws the NPC through the air with a given velocity until it lands. Started by code with Initiate().
//			env_xen_portal uses it to throw NPCs out of a portal: an NPC without this behavior just appears there.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_force_leap.h"
#include "npcevent.h"
#include "eventlist.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

int AE_BEGIN_LEAP;

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::GatherConditionsNotActive( void )
{
	if ( GetOuter()->GetFlags() & FL_ONGROUND )
	{
		ClearCondition( COND_FORCE_LEAP_TO_TARGET );
	}
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::BuildScheduleTestBits( void )
{
	int iCondition = GetClassScheduleIdSpace()->ConditionLocalToGlobal( COND_FORCE_LEAP_TO_TARGET );
	if ( !IsCurSchedule( SCHED_FORCE_LEAP ) )
	{
		GetOuter()->SetCustomInterruptCondition( iCondition );
	}
}

//-----------------------------------------------------------------------------
bool CAI_ForceLeapBehavior::IsInterruptable( void )
{
#ifdef _MSC_VER
	if ( GetOuter()->GetRunningBehavior() == this )
#else
	if ( this == GetOuter()->GetRunningBehavior() )
#endif
		return false;

	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_LEAP_PROCESS:
		if ( GetOuter()->GetFlags() & FL_ONGROUND )
		{
			// Loses two thirds of its speed on landing.
			GetOuter()->SetAbsVelocity( GetOuter()->GetAbsVelocity() * 0.33333f );
			TaskComplete();
		}
		break;

	case TASK_END_JUMP:
		GetOuter()->AutoMovement();
		if ( GetOuter()->IsActivityFinished() )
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
bool CAI_ForceLeapBehavior::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	return HasCondition( COND_FORCE_LEAP_TO_TARGET );
}

//-----------------------------------------------------------------------------
int CAI_ForceLeapBehavior::SelectSchedule( void )
{
	ClearCondition( COND_FORCE_LEAP_TO_TARGET );
	return SCHED_FORCE_LEAP;
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == AE_BEGIN_LEAP )
	{
		ApplyLeapVelocity();
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_BEGIN_JUMP:
		ApplyLeapVelocity();
		if ( m_LeapActivity != ACT_INVALID && GetOuter()->HaveSequenceForActivity( m_LeapActivity ) )
		{
			GetOuter()->SetIdealActivity( m_LeapActivity );
		}
		else if ( GetOuter()->HaveSequenceForActivity( ACT_GLIDE ) )
		{
			GetOuter()->SetIdealActivity( ACT_GLIDE );
		}
		else
		{
			GetOuter()->SetIdealActivity( ACT_IDLE );
		}
		TaskComplete();
		break;

	case TASK_LEAP_PROCESS:
		break;

	case TASK_END_JUMP:
		if ( GetOuter()->HaveSequenceForActivity( ACT_LAND ) )
		{
			GetOuter()->SetIdealActivity( ACT_LAND );
		}
		else
		{
			TaskComplete();
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::Initiate( const Vector &vecLeapVelocity, Activity leapActivity )
{
	m_vecLeapVelocity = vecLeapVelocity;
	m_LeapActivity = leapActivity;
	SetCondition( COND_FORCE_LEAP_TO_TARGET );
}

//-----------------------------------------------------------------------------
void CAI_ForceLeapBehavior::ApplyLeapVelocity( void )
{
	GetOuter()->SetGroundEntity( NULL );
	GetOuter()->SetAbsVelocity( m_vecLeapVelocity );
	// Cleared after use: an AE_BEGIN_LEAP event during the jump stops the NPC in the air.
	m_vecLeapVelocity.Init();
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
