//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: When the enemy can't be reached, runs to the hint node of type HINT_MINI_BOSS_NODE (1200) closest to
//			the enemy and plays the activity named in the node. The node must be in the NPC's hint group.
//			Used by npc_gargantua.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_taunt.h"
#include "ai_hint.h"
#include "ai_navigator.h"
#include "ai_pathfinder.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef BMS_WIN32_SERVER
const char *CAI_TauntBehavior::GetName()
{
	return "Taunt";
}
#endif

//-----------------------------------------------------------------------------
bool CAI_TauntBehavior::FValidateHintType( CAI_Hint *pHint )
{
	if ( pHint->HintType() == HINT_MINI_BOSS_NODE )
		return true;

	return BaseClass::FValidateHintType( pHint );
}

//-----------------------------------------------------------------------------
bool CAI_TauntBehavior::IsInterruptable( void )
{
	if ( IsCurSchedule( SCHED_GARGA_TAUNT ) )
		return false;

	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_TAUNT:
		{
			CAI_Hint *pHint = GetHintNode();
			if ( pHint )
			{
				Vector vecPos;
				pHint->GetPosition( GetOuter(), &vecPos );
				GetNavigator()->SetGoal( AI_NavGoal_t( vecPos, ACT_RUN ) );
				GetNavigator()->SetArrivalActivity( ACT_IDLE );
				GetNavigator()->SetArrivalDirection( pHint->GetDirection() );
				return;
			}
		}
		break;

	case TASK_TAUNT_INDEFINITE:
		{
			CAI_Hint *pHint = GetHintNode();
			// The hint node needs an activity name, without one the task fails.
			if ( pHint && pHint->HintActivityName() != NULL_STRING )
			{
				GetOuter()->SetIdealActivity( (Activity)CAI_BaseNPC::GetOrCreateActivityID( STRING( pHint->HintActivityName() ) ) );
				pHint->NPCStartedUsing( GetOuter() );
				return;
			}
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		return;
	}

	TaskFail( FAIL_NO_HINT_NODE );
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_TAUNT_INDEFINITE:
		if ( !GetOuter()->SequenceLoops() && GetOuter()->IsSequenceFinished() )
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
int CAI_TauntBehavior::SelectSchedule( void )
{
	CAI_Hint *pHint = GetNearestHintNode();
	if ( pHint )
	{
		GetOuter()->SetHintNode( pHint );
		return SCHED_GARGA_TAUNT;
	}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
CAI_Hint *CAI_TauntBehavior::GetNearestHintNode( void )
{
	if ( GetEnemy() )
	{
		CHintCriteria hintCriteria;
		hintCriteria.SetGroup( GetOuter()->GetHintGroup() );
		hintCriteria.SetHintType( HINT_MINI_BOSS_NODE );
		hintCriteria.SetFlag( bits_HINT_NODE_NEAREST );

		return CAI_HintManager::FindHint( NULL, GetEnemy()->GetAbsOrigin(), hintCriteria );
	}

	return NULL;
}

//-----------------------------------------------------------------------------
bool CAI_TauntBehavior::CanSelectSchedule( void )
{
	if ( !GetNearestHintNode() )
		return false;

	if ( GetEnemy() && GetOuter()->IsUnreachable( GetEnemy() ) )
		return true;

	return HasCondition( COND_CHANGE_HINT );
}

//-----------------------------------------------------------------------------
void CAI_TauntBehavior::GatherConditions( void )
{
	if ( IsCurSchedule( SCHED_GARGA_TAUNT ) && GetOuter()->SequenceLoops() )
	{
		if ( GetEnemy() )
		{
			// Stops a looping taunt as soon as there is a way to the enemy.
			if ( GetOuter()->GetPathfinder()->BuildRoute( GetAbsOrigin(), GetEnemy()->GetAbsOrigin(), GetEnemy(), 0 ) )
				SetCondition( COND_CANCEL_TAUNT );
		}

		if ( GetNearestHintNode() != GetHintNode() )
			SetCondition( COND_CHANGE_HINT );
	}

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
