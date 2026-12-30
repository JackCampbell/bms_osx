//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: An NPC on fire drops its weapon and plays ACT_BURN over and over. Used by the scientists and guards
//			(ai_basecolleague). The fire does the damage, not this behavior.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_burn.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_BURN;
extern Activity ACT_COMBINE_BUGBAIT;

//-----------------------------------------------------------------------------
bool CAI_BurningBehavior::CanSelectSchedule( void )
{
	return GetOuter()->IsOnFire();
}

//-----------------------------------------------------------------------------
int CAI_BurningBehavior::SelectSchedule( void )
{
	return SCHED_BURN;
}

//-----------------------------------------------------------------------------
void CAI_BurningBehavior::GatherConditionsNotActive( void )
{
	if ( GetOuter()->IsOnFire() )
	{
		NotifyChangeBehaviorStatus();
	}
}

//-----------------------------------------------------------------------------
void CAI_BurningBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_DROP_WEAPON:
		GetOuter()->Weapon_Drop( GetOuter()->GetActiveWeapon() );
		TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
Activity CAI_BurningBehavior::NPC_TranslateActivity( Activity activity )
{
	if ( activity == ACT_BURN )
	{
		// Models without a burn animation use the bugbait one, then cowering.
		if ( GetOuter()->SelectWeightedSequence( ACT_BURN ) != ACTIVITY_NOT_AVAILABLE )
			return ACT_BURN;

		if ( GetOuter()->SelectWeightedSequence( ACT_COMBINE_BUGBAIT ) != ACTIVITY_NOT_AVAILABLE )
			return ACT_COMBINE_BUGBAIT;

		return ACT_COWER;
	}

	return BaseClass::NPC_TranslateActivity( activity );
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_BurningBehavior )

	DECLARE_TASK( TASK_DROP_WEAPON )
	DECLARE_ACTIVITY( ACT_BURN )
	DECLARE_ACTIVITY( ACT_COMBINE_BUGBAIT )

	DEFINE_SCHEDULE
	(
		SCHED_BURN,

		"\tTasks\t\tTASK_DROP_WEAPON\t\t\t\t0\t\tTASK_RESET_ACTIVITY\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\t\tACTIVITY:ACT_BURN\tInterrupts"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()
