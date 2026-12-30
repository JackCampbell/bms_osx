//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Kills an NPC that stands in water deeper than its feet: it plays ACT_DROWN once and dies.
//			Used by the zombies, npc_bullsquid, npc_houndeye and npc_snark.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_drown.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_DROWN;

//-----------------------------------------------------------------------------
bool CAI_DrowningBehavior::CanSelectSchedule( void )
{
	return GetOuter()->IsAlive() && GetOuter()->GetWaterLevel() > WL_Feet;
}

//-----------------------------------------------------------------------------
int CAI_DrowningBehavior::SelectSchedule( void )
{
	return SCHED_DROWN;
}

//-----------------------------------------------------------------------------
void CAI_DrowningBehavior::GatherConditionsNotActive( void )
{
	if ( GetOuter()->IsAlive() && GetOuter()->GetWaterLevel() > WL_Feet )
	{
		NotifyChangeBehaviorStatus();
	}
}

//-----------------------------------------------------------------------------
void CAI_DrowningBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_DROWN:
		GetOuter()->SetIdealActivity( ACT_DROWN );
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CAI_DrowningBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_DROWN:
		{
			CAI_BaseNPC *pOuter = GetOuter();
			pOuter->AutoMovement();
			if ( pOuter->IsSequenceFinished() )
			{
				// Twice its health, so it dies whatever its health is.
				pOuter->OnTakeDamage( CTakeDamageInfo( pOuter, pOuter, pOuter->GetHealth() * 2, DMG_DROWN ) );
			}
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_DrowningBehavior )

	DECLARE_ACTIVITY( ACT_DROWN )
	DECLARE_TASK( TASK_DROWN )

	DEFINE_SCHEDULE
	(
		SCHED_DROWN,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\tSCHEDULE:SCHED_DROWN_FAIL\t\tTASK_SET_ACTIVITY\t\t\tACTIVITY:ACT_DROWN\t\tTASK_DROWN\t\t\t\t\t0"
	)

	DEFINE_SCHEDULE
	(
		SCHED_DROWN_FAIL,

		"\tTasks\t\tTASK_DROWN\t\t\t\t\t0"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()
