//========= Copyright Crowbar Collective, All rights reserved. ============//

#include "cbase.h"
#include "ai_baseflyer.h"
#include "ai_squad.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



// AI shared by flying and swimming NPCs: patrol random nodes, chase the enemy, attack when it can. How they fly is
// in ai_baseaviator.h.

Activity CAI_BaseFlyer::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( eNewActivity == ACT_WALK )
		return ACT_FLY;

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

int CAI_BaseFlyer::SelectSchedule( void )
{
	if ( !IsAlive() || m_NPCState == NPC_STATE_SCRIPT )
		return BaseClass::SelectSchedule();

	// Always flinches when calm, 4 times in 11 in combat
	if ( ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) ) &&
		 ( m_NPCState == NPC_STATE_IDLE || m_NPCState == NPC_STATE_ALERT || random->RandomInt( 0, 10 ) < 4 ) )
	{
		if ( HasCondition( COND_HEAVY_DAMAGE ) )
			return SCHED_BIG_FLINCH;

		return SCHED_SMALL_FLINCH;
	}

	if ( GetEnemy() && GetEnemy()->IsAlive() )
	{
		if ( HasCondition( COND_LOST_ENEMY ) )
			return SCHED_FLYER_PATROL;

		if ( !HasCondition( COND_ENEMY_UNREACHABLE ) || ( CapabilitiesGet() & bits_CAP_INNATE_RANGE_ATTACK1 ) || ( CapabilitiesGet() & bits_CAP_INNATE_RANGE_ATTACK2 ) )
		{
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
				return SCHED_MELEE_ATTACK1;

			if ( HasCondition( COND_CAN_RANGE_ATTACK2 ) )
				return SCHED_RANGE_ATTACK2;

			if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
				return SCHED_RANGE_ATTACK1;

			return SCHED_FLYER_CHASE_ENEMY;
		}
	}

	return SCHED_FLYER_PATROL;
}

int CAI_BaseFlyer::TranslateSchedule( int scheduleType )
{
	switch ( scheduleType )
	{
	case SCHED_CHASE_ENEMY_FAILED:
		return SCHED_FLYER_CHASE_ENEMY_FAILED;

	// Never stands still after a failure, it goes on patrol
	case SCHED_FAIL:
		return SCHED_FLYER_PATROL;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

void CAI_BaseFlyer::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_RANDOM_NODE:
		{
			if ( GetNavigator()->SetRandomGoal( pTask->flTaskData ) )
			{
				Vector vecGoal = GetNavigator()->GetCurWaypointPos();
				ValidateGoalPosition( vecGoal );

				if ( GetNavigator()->SetGoal( AI_NavGoal_t( GOALTYPE_LOCATION, vecGoal, ACT_FLY, AIN_HULL_TOLERANCE ) ) )
				{
					TaskComplete();
					return;
				}
			}

			TaskFail( FAIL_NO_REACHABLE_NODE );
		}
		break;

	case TASK_RUN_PATH:
		if ( GetFlags() & FL_SWIM )
		{
			BaseClass::StartTask( pTask );
			return;
		}

		Forget( bits_MEMORY_INCOVER );
		TaskComplete();
		break;

	case TASK_WAIT_FOR_MOVEMENT:
		if ( GetNavigator()->GetGoalType() == GOALTYPE_NONE )
		{
			TaskComplete();
			GetNavigator()->ClearGoal();		// Clear residual state
		}
		else if ( !GetNavigator()->IsGoalActive() && !GetEnemy() )
		{
			SetIdealActivity( GetStoppedActivity() );
		}
		else
		{
			// Check validity of goal type
			ValidateNavGoal();
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

bool CAI_BaseFlyer::IsActivityMovementPhased( Activity activity )
{
	if ( activity == ACT_FLY )
		return true;

	return BaseClass::IsActivityMovementPhased( activity );
}

bool CAI_BaseFlyer::MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, int iSrcNode, int iDestNode, float *pCost )
{
	if ( GetSquad() )
	{
		Vector vecDir = vecEnd - vecStart;
		float flDist = VectorNormalize( vecDir );

		AISquadIter_t iter;
		for ( CAI_BaseNPC *pMember = GetSquad()->GetFirstMember( &iter ); pMember != NULL; pMember = GetSquad()->GetNextMember( &iter ) )
		{
			if ( !pMember || !pMember->IsAlive() || pMember == this )
				continue;

			// Crossing a squad member's line of flight is expensive, flying along with it nearly free
			// Avoid crossing the paths of other flying squad members
			Vector vecVelocity = pMember->GetAbsVelocity();
			VectorNormalize( vecVelocity );

			*pCost *= CrossProduct( vecVelocity, vecDir ).Length() * 16.0f * 256.0f / flDist;
		}
	}

	return BaseClass::MovementCost( moveType, vecStart, vecEnd, iSrcNode, iDestNode, pCost );
}

Activity CAI_BaseFlyer::TranslateActivity( Activity baseAct )
{
	if ( baseAct == ACT_WALK )
		return ACT_FLY;

	return BaseClass::TranslateActivity( baseAct );
}

LINK_ENTITY_TO_CLASS( ai_baseflyergeneric, CAI_BaseFlyer );	// sizeof 3688

AI_BEGIN_CUSTOM_NPC( npc_cai_baseflyer, CAI_BaseFlyer )

	DEFINE_SCHEDULE
	(
		SCHED_FLYER_PATROL,

		"	Tasks"
		"		TASK_SET_TOLERANCE_DISTANCE			64"
		"		TASK_SET_ROUTE_SEARCH_TIME			5"
		"		TASK_GET_PATH_TO_RANDOM_NODE		2000"
		"		TASK_RUN_PATH						0"
		"		TASK_WAIT_FOR_MOVEMENT				0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_PROVOKED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_FLYER_CHASE_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE	"
		"		SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		"		TASK_SET_TOLERANCE_DISTANCE		64"
		"		TASK_GET_PATH_TO_ENEMY			0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_LOST_ENEMY"
		"		COND_TASK_FAILED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_FLYER_CHASE_ENEMY_FAILED,

		"	Tasks"
		"		 TASK_STOP_MOVING					0"
		"		 TASK_WAIT							0.2"
		"		 TASK_SET_FAIL_SCHEDULE		"
		"		SCHEDULE:SCHED_FLYER_PATROL"
		"		 TASK_FIND_COVER_FROM_ENEMY			0"
		"		 TASK_RUN_PATH						0"
		"		 TASK_WAIT_FOR_MOVEMENT				0"
		"		 TASK_REMEMBER				"
		"		MEMORY:INCOVER"
		"		 TASK_FACE_ENEMY					0"
		"		 TASK_WAIT							1"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_HEAR_DANGER"
		"		COND_BETTER_WEAPON_AVAILABLE"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
	)

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_BaseFlyer )	// base CAI_BaseNPC
	DEFINE_FIELD( m_flNearAttackDistance, FIELD_FLOAT ),	// +0xe48
	DEFINE_FIELD( m_flFarAttackDistance, FIELD_FLOAT ),	// +0xe4c
	DEFINE_FIELD( m_flSpeed, FIELD_FLOAT ),	// +0xe5c
	DEFINE_FIELD( m_hCurTarget, FIELD_EHANDLE ),	// +0xe60
END_DATADESC()
