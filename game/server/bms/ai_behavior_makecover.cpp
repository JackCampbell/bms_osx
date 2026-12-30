//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Unfinished: runs to a prop_physics within 512 units to tip it over as cover, but only puts its physics to
//			sleep. No NPC in this code uses it.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_makecover.h"
#include "ai_moveprobe.h"
#include "ai_navigator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_FLIP_COVER_PROP;

//-----------------------------------------------------------------------------
CAI_MakeCover::~CAI_MakeCover()
{
}

//-----------------------------------------------------------------------------
int CAI_MakeCover::SelectSchedule( void )
{
	return SCHED_MAKE_COVER_PROP;
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_PROP:
		if ( m_pCoverProp && !GetOuter()->IsUnreachable( m_pCoverProp ) )
		{
			Vector vecGoal = m_pCoverProp->GetAbsOrigin();

			AIMoveTrace_t moveTrace;
			GetOuter()->GetMoveProbe()->MoveLimit( NAV_GROUND, GetAbsOrigin(), vecGoal, MASK_SOLID_BRUSHONLY, NULL, 100.0f, AIMLF_DEFAULT, &moveTrace );

			if ( GetOuter()->GetMoveProbe()->CheckStandPosition( moveTrace.vEndPosition, MASK_SOLID_BRUSHONLY ) )
			{
				if ( GetNavigator()->SetGoal( AI_NavGoal_t( moveTrace.vEndPosition ) ) )
				{
					GetNavigator()->SetArrivalDirection( m_pCoverProp );
					TaskComplete();
					return;
				}
			}

			DevWarning( 2, "m_active_cover_prop origin failed!\n" );
			GetOuter()->RememberUnreachable( m_pCoverProp );
			TaskFail( FAIL_NO_ROUTE );
			return;
		}
		break;

	case TASK_FLIP_PROP:
		if ( m_pCoverProp && !GetOuter()->IsUnreachable( m_pCoverProp ) )
			return;
		break;

	default:
		BaseClass::StartTask( pTask );
		return;
	}

	TaskFail( FAIL_NO_ROUTE );
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::SetCoverProp( CBaseEntity *pEntity )
{
	if ( !pEntity )
	{
		Warning( "CAI_MakeCover::SetCoverProp given invalid entity!!!\n" );
		return;
	}

	m_pCoverProp = pEntity;
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::CheckForCoverProps( void )
{
	if ( gpGlobals->curtime < m_flNextCoverPropCheck )
		return;

	m_flNextCoverPropCheck = gpGlobals->curtime + 2.0f;

	ClearCondition( COND_FOUND_PROP );

	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = gEntList.FindEntityInSphere( pEntity, GetAbsOrigin(), 512.0f ) ) != NULL )
	{
		if ( GetOuter()->IsUnreachable( pEntity ) )
			continue;

		if ( pEntity->ClassMatches( "prop_physics" ) )
		{
			m_pCoverProp = pEntity;
			SetCondition( COND_FOUND_PROP );
			Msg( "Found cover prop!\n" );
			return;
		}
	}
}

//-----------------------------------------------------------------------------
void CAI_MakeCover::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_FLIP_PROP:
		if ( GetOuter()->IsActivityFinished() || !m_pCoverProp )
		{
			CheckForCoverProps();
			if ( !m_pCoverProp )
			{
				DevWarning( 1, "CAI_MakeCover::RunTask(); Could not find prop!\n" );
				TaskFail( FAIL_NO_TARGET );
				return;
			}
		}

		m_pCoverProp->VPhysicsGetObject()->Sleep();
		Msg( "Rotating the prop!\n" );
		TaskComplete();
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
bool CAI_MakeCover::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	CheckForCoverProps();
	return HasCondition( COND_FOUND_PROP );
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

//-----------------------------------------------------------------------------
CAI_MakeCover::CAI_MakeCover()
{
	m_pCoverProp = NULL;
}
