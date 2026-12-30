//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lets an NPC walk to a hurt squad member and heal it. Used by npc_human_medic and npc_human_scientist, which
//			set the amount, health limit, pause and distance with the Set functions below. The scientist's version only
//			heals the player who pressed use.
//			The health is given by the animation event AE_HEAL or AE_CITIZEN_HEAL: a model without one never heals.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_heal.h"
#include "ai_squad.h"
#include "ai_navigator.h"
#include "ai_motor.h"
#include "npcevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_HEAL;
int AE_HEAL;
int AE_CITIZEN_HEAL;

//-----------------------------------------------------------------------------
CAI_BehaviorHeal::CAI_BehaviorHeal()
{
	m_flNextHealTime = 0;
	m_flHealRearmTime = 0;
	m_flAmount = 0;
	m_flHealthThreshold = 0;
	m_flMaxHealDistance = 0;
}

//-----------------------------------------------------------------------------
int CAI_BehaviorHeal::SelectSchedule( void )
{
	return SCHED_HEAL;
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::OnScheduleChange( void )
{
	BaseClass::OnScheduleChange();
}

//-----------------------------------------------------------------------------
int CAI_BehaviorHeal::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	if ( failedTask == TASK_HEAL )
	{
		// Get rid of the medkit we were holding
		for ( CBaseEntity *pChild = GetOuter()->FirstMoveChild(); pChild; pChild = pChild->NextMovePeer() )
		{
			if ( !Q_strncmp( pChild->GetClassname(), "item_", 5 ) )
			{
				UTIL_Remove( pChild );
			}
		}
	}

	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::StartTask( const Task_t *pTask )
{
	if ( !pTask )
		return;

	switch ( pTask->iTask )
	{
	case TASK_HEAL_GET_PATH_TO_TARGET:
		{
			CBaseEntity *pTarget = FindHealTarget();
#ifdef _MSC_VER
			if ( !pTarget )
			{
				TaskFail( FAIL_NO_TARGET );
				return;
			}

			GetOuter()->SetTarget( pTarget );

			AI_NavGoal_t goal;
			goal.type = GOALTYPE_LOCATION;
			goal.dest = GetTarget()->WorldSpaceCenter();
			goal.pTarget = GetTarget();

			if ( !GetNavigator()->SetGoal( goal ) )
			{
				TaskFail( FAIL_NO_ROUTE );
			}
			else
			{
				TaskComplete();
			}
#else
			if ( pTarget )
			{
				GetOuter()->SetTarget( pTarget );

				AI_NavGoal_t goal;
				goal.type = GOALTYPE_LOCATION;
				goal.dest = GetOuter()->GetTarget()->WorldSpaceCenter();
				goal.pTarget = GetOuter()->GetTarget();

				if ( !GetNavigator()->SetGoal( goal ) )
				{
					TaskFail( FAIL_NO_ROUTE );
				}
				else
				{
					TaskComplete();
				}
				return;
			}

			TaskFail( FAIL_NO_TARGET );
#endif
		}
		break;

	case TASK_HEAL:
		{
#ifdef _MSC_VER
			CBaseEntity *pTarget = GetTarget();
			if ( !pTarget )
			{
				TaskFail( FAIL_NO_TARGET );
				return;
			}
			if ( pTarget->GetAbsOrigin().DistTo( GetAbsOrigin() ) <= m_flMaxHealDistance && ShouldHealTarget( pTarget ) )
			{
				GetOuter()->SpeakSentence( 2 );
				GetOuter()->SetIdealActivity( GetOuter()->NPC_TranslateActivity( ACT_HEAL ) );
			}
			else
			{
				TaskFail( FAIL_NO_TARGET );
			}
#else
			CBaseEntity *pTarget = GetOuter()->GetTarget();
			if ( !pTarget )
			{
				TaskFail( FAIL_NO_TARGET );
				return;
			}
			if ( pTarget->GetAbsOrigin().DistTo( GetAbsOrigin() ) > m_flMaxHealDistance || !ShouldHealTarget( pTarget ) )
			{
				TaskFail( FAIL_NO_TARGET );
				return;
			}
			GetOuter()->SpeakSentence( 2 );
			GetOuter()->SetIdealActivity( GetOuter()->NPC_TranslateActivity( ACT_HEAL ) );
#endif
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::OnHealTarget( CBaseEntity *pTarget )
{
	if ( !pTarget )
		return;

	int iMaxHealth = pTarget->GetMaxHealth();
	// Never above the target's maximum.
	float flNewHealth = floor( pTarget->GetHealth() + m_flAmount + 0.5f );
	pTarget->SetHealth( std::min<int>( (int)flNewHealth, iMaxHealth ) );
	pTarget->RemoveFlag( FL_ATCONTROLS );
	GetOuter()->SetTarget( NULL );
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::Precache( void )
{
	CBaseEntity::PrecacheScriptSound( "item.PickupMedkit" );
}

//-----------------------------------------------------------------------------
// Takes the first squad member that qualifies, not the nearest or the most hurt. No squad, no healing.
CBaseEntity *CAI_BehaviorHeal::FindHealTarget( void )
{
	if ( GetOuter()->GetSquad() )
	{
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pMember = GetOuter()->GetSquad()->GetFirstMember( &iter ); pMember; pMember = GetOuter()->GetSquad()->GetNextMember( &iter ) )
		{
			if ( pMember->IsNPC() && ShouldHealTarget( pMember ) )
				return pMember;
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::HandleAnimEvent( animevent_t *pEvent )
{
	if ( !pEvent )
		return;

	int nEvent = pEvent->Event();
	if ( nEvent == AE_HEAL || nEvent == AE_CITIZEN_HEAL )
	{
		if ( GetOuter()->GetTarget() )
		{
			GetOuter()->GetTarget()->EmitSound( "item.PickupMedkit" );
			OnHealTarget( GetOuter()->GetTarget() );
		}

		// The pause starts here, so an interrupted heal can be tried again at once.
		m_flNextHealTime = gpGlobals->curtime + m_flHealRearmTime;
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
// Doesn't check for a target: npc_human_medic does that in ShouldBehaviorSelectSchedule.
bool CAI_BehaviorHeal::CanSelectSchedule( void )
{
	if ( !( gpGlobals->curtime >= m_flNextHealTime ) )
		return false;

	if ( !GetOuter()->IsInterruptable() )
		return false;

	if ( IsCurSchedule( SCHED_HEAL ) )
		return false;

	return ( GetOuter()->GetFlags() & FL_FLY ) ? false : true;
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::RunTask( const Task_t *pTask )
{
	if ( !pTask )
		return;

	switch ( pTask->iTask )
	{
	case TASK_HEAL:
		{
			if ( GetOuter()->IsSequenceFinished() )
			{
				TaskComplete();
				return;
			}

			if ( !GetTarget() )
			{
				TaskFail( FAIL_NO_TARGET );
				return;
			}

			// Stops a player from moving, NPCs ignore this flag. Only removed by OnHealTarget and OnKilled, not when the heal is
			// interrupted.
			GetTarget()->AddFlag( FL_ATCONTROLS );
			GetMotor()->SetIdealYawToTargetAndUpdate( GetTarget()->GetAbsOrigin() );
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
bool CAI_BehaviorHeal::ShouldHealTarget( CBaseEntity *pTarget )
{
	if ( !pTarget || !pTarget->IsAlive() || pTarget == GetOuter() )
		return false;

	if ( pTarget->GetHealth() == pTarget->GetMaxHealth() )
		return false;

	if ( pTarget->GetHealth() <= 0 )
		return false;

	if ( pTarget->GetHealth() > m_flHealthThreshold )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
bool CAI_BehaviorHeal::IsHealing( void )
{
	return IsCurSchedule( SCHED_HEAL );
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetHealRearmTime( float flValue )
{
	m_flHealRearmTime = flValue;
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetHealAmount( float flValue )
{
	m_flAmount = flValue;
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::OnKilled( void )
{
	CBaseEntity *pTarget = GetOuter()->GetTarget();
	if ( pTarget )
	{
		pTarget->RemoveFlag( FL_ATCONTROLS );
	}
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetHealthThreshold( float flValue )
{
	m_flHealthThreshold = flValue;
}

//-----------------------------------------------------------------------------
bool CAI_BehaviorHeal::IsAvailableToHeal( void )
{
	return gpGlobals->curtime >= m_flNextHealTime;
}

//-----------------------------------------------------------------------------
void CAI_BehaviorHeal::SetMaxHealDistance( float flValue )
{
	m_flMaxHealDistance = flValue;
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_BehaviorHeal )

	DECLARE_ACTIVITY( ACT_HEAL )
	DECLARE_ANIMEVENT( AE_HEAL )
	DECLARE_ANIMEVENT( AE_CITIZEN_HEAL )
	DECLARE_CONDITION( COND_HEAL )
	DECLARE_TASK( TASK_HEAL_GET_PATH_TO_TARGET )
	DECLARE_TASK( TASK_HEAL )

	DEFINE_SCHEDULE
	(
		SCHED_HEAL,

		"\tTasks\t\tTASK_HEAL_GET_PATH_TO_TARGET\t\t0\t\tTASK_SPEAK_SENTENCE\t\t\t\t\t1\t\tTASK_MOVE_TO_TARGET_RANGE\t\t\t50\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_FACE_IDEAL\t\t\t\t\t\t0\t\tTASK_HEAL\t\t\t\t\t\t\t0\tInterrupts\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAR_DANGER"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_BehaviorHeal )
	DEFINE_FIELD( m_flNextHealTime, FIELD_TIME ),
	DEFINE_FIELD( m_flHealRearmTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAmount, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHealthThreshold, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxHealDistance, FIELD_FLOAT ),
END_DATADESC()
