//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Walks to a ragdoll or a smell of food, eats and walks back. Used by npc_bullsquid.
//			Only while calm: no enemy, and no damage or unknown enemy in the last 3 seconds. Rests 30 seconds after a meal.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_eat.h"
#include "ai_navigator.h"
#include "ai_moveprobe.h"
#include "ai_motor.h"
#include "ai_senses.h"
#include "ai_memory.h"
#include "soundent.h"
#include "npcevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_EAT;
int AE_EAT_GIB;

//-----------------------------------------------------------------------------
void CAI_EatBehavior::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == AE_EAT_GIB )
	{
		if ( GetOuter()->GetHealth() < GetOuter()->GetMaxHealth() )
		{
			// Trap: the amount is negative, so a hurt NPC loses up to 10 health per bite. Swap the sign to make eating heal.
			GetOuter()->TakeHealth( max( -10, GetOuter()->GetHealth() - GetOuter()->GetMaxHealth() ), DMG_GENERIC );
		}

		if ( m_hCorpse )
		{
			Vector vecMouth;
			if ( !GetOuter()->GetAttachment( "mouth", vecMouth ) )
			{
				vecMouth = GetOuter()->GetAbsOrigin();
			}

			bool bKillCorpse = ( m_hCorpse->GetHealth() - 10 ) <= 0;

			Vector vecDir = m_hCorpse->GetAbsOrigin() - GetOuter()->GetAbsOrigin();
			VectorNormalize( vecDir );
			Vector vecForce = vecDir * ImpulseScale( 10, 4 );

			// Each bite does 10 damage to the ragdoll. It is removed when its health runs out.
			CTakeDamageInfo info( GetOuter(), GetOuter(), 10.0f, DMG_ALWAYSGIB );
			info.SetDamagePosition( vecMouth );
			info.SetDamageForce( vecForce );
			m_hCorpse->TakeDamage( info );

			if ( bKillCorpse && m_hCorpse )
			{
				UTIL_Remove( m_hCorpse );
			}
		}
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CAI_EatBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_CORPSE:
		{
			if ( !m_hCorpse || GetOuter()->IsUnreachable( m_hCorpse ) )
			{
				TaskFail( FAIL_NO_ROUTE );
				return;
			}

			Vector vecGoal = m_hCorpse->GetAbsOrigin();

			Vector vecMouth;
			if ( GetOuter()->GetAttachment( "mouth", vecMouth ) )
			{
				Vector vecDir = GetAbsOrigin() - m_hCorpse->GetAbsOrigin();
				vecDir.z = 0;
				VectorNormalize( vecDir );

				Vector vecMouthDir = vecMouth - GetAbsOrigin();
				float flDist = VectorNormalize( vecMouthDir );
				vecGoal += vecDir * flDist;
			}

			AIMoveTrace_t moveTrace;
			GetOuter()->GetMoveProbe()->MoveLimit( NAV_GROUND, GetAbsOrigin(), vecGoal, MASK_SOLID_BRUSHONLY, NULL, 0.0f, &moveTrace );
			if ( GetOuter()->GetMoveProbe()->CheckStandPosition( moveTrace.vEndPosition, MASK_SOLID_BRUSHONLY ) )
			{
				if ( GetNavigator()->SetGoal( AI_NavGoal_t( moveTrace.vEndPosition ) ) )
				{
					GetNavigator()->SetArrivalDirection( m_hCorpse );
					TaskComplete();
					return;
				}
			}

			DevWarning( 2, "m_hCorpse origin failed!!\n" );
			GetOuter()->RememberUnreachable( m_hCorpse );
			TaskFail( FAIL_NO_ROUTE );
		}
		break;

	case TASK_EAT_CORPSE:
		{
			if ( !m_hCorpse || GetOuter()->IsUnreachable( m_hCorpse ) )
			{
				TaskFail( FAIL_NO_ROUTE );
				return;
			}

			GetOuter()->SetActivity( ACT_EAT );
		}
		break;

	case TASK_SET_NEXT_SNIFF:
		m_flNextCorpseSniff = gpGlobals->curtime + pTask->flTaskData;
		TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
int CAI_EatBehavior::SelectSchedule( void )
{
	if ( HasCondition( COND_FOUND_CORPSE ) )
		return SCHED_EAT_CORPSE;

	if ( HasCondition( COND_SMELL_FOOD ) )
		return SCHED_EAT_FOOD;

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
void CAI_EatBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_EAT_CORPSE:
		{
			if ( GetOuter()->IsActivityFinished() || !m_hCorpse )
			{
				CBaseEntity *pEntity = NULL;
				// Goes on with any other ragdoll within 64 units.
				while ( ( pEntity = gEntList.FindEntityInSphere( pEntity, GetOuter()->GetAbsOrigin(), 64 ) ) != NULL )
				{
					if ( !GetOuter()->FVisible( pEntity ) || GetOuter()->IsUnreachable( pEntity ) )
						continue;

					if ( pEntity->ClassMatches( "physics_prop_ragdoll" ) || pEntity->ClassMatches( "prop_ragdoll" ) )
					{
						m_hCorpse = pEntity;
						GetMotor()->SetIdealYawAndUpdate( GetOuter()->CalcIdealYaw( m_hCorpse->GetAbsOrigin() ) );
						GetOuter()->SetActivity( ACT_EAT );
						return;
					}
				}

				if ( GetOuter()->GetSquad() )
				{
					GetOuter()->VacateStrategySlot();
				}

				TaskComplete();
			}
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CAI_EatBehavior::CheckForCorpses( void )
{
	AISoundIter_t iter;

	if ( gpGlobals->curtime < m_flNextCorpseSniff )
		return;

	m_flNextCorpseSniff = gpGlobals->curtime + 2.0f;

	ClearCondition( COND_FOUND_CORPSE );
	ClearCondition( COND_SMELL_FOOD );

	if ( GetOuter()->GetState() == NPC_STATE_COMBAT )
		return;

	if ( GetEnemy() )
		return;

	if ( GetOuter()->GetState() == NPC_STATE_SCRIPT )
		return;

	if ( !GetOuter()->IsInterruptable() )
		return;

	if ( gpGlobals->curtime - GetOuter()->GetEnemies()->LastTimeSeen( AI_UNKNOWN_ENEMY ) < 3.0f )
		return;

	if ( gpGlobals->curtime - GetOuter()->GetLastDamageTime() < 3.0f )
		return;

	if ( !m_hCorpse.Get() || GetOuter()->IsUnreachable( m_hCorpse ) )
	{
		m_hCorpse = NULL;

		CBaseEntity *pEntity = NULL;
		// Takes the first ragdoll within 512 units, not the nearest. Client side ragdolls can't be found.
		while ( ( pEntity = gEntList.FindEntityInSphere( pEntity, GetAbsOrigin(), 512 ) ) != NULL )
		{
			if ( GetOuter()->IsUnreachable( pEntity ) )
				continue;

			if ( pEntity->ClassMatches( "physics_prop_ragdoll" ) || pEntity->ClassMatches( "prop_ragdoll" ) )
				break;
		}

		if ( !pEntity )
		{
			GetOuter()->GetSenses()->Listen();

			for ( CSound *pSound = GetOuter()->GetSenses()->GetFirstHeardSound( &iter ); pSound; pSound = GetOuter()->GetSenses()->GetNextHeardSound( &iter ) )
			{
				if ( !pSound->FIsSound() && pSound->IsSoundType( SOUND_CARCASS | SOUND_MEAT | SOUND_GARBAGE ) )
				{
					SetCondition( COND_SMELL_FOOD );
					return;
				}
			}
			return;
		}

		m_hCorpse = pEntity;
	}

	SetCondition( COND_FOUND_CORPSE );
}

//-----------------------------------------------------------------------------
bool CAI_EatBehavior::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	CheckForCorpses();
	if ( HasCondition( COND_FOUND_CORPSE ) || HasCondition( COND_SMELL_FOOD ) )
		return true;

	return false;
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_EatBehavior )

	DECLARE_CONDITION( COND_FOUND_CORPSE )
	DECLARE_CONDITION( COND_SMELL_FOOD )
	DECLARE_ANIMEVENT( AE_EAT_GIB )
	DECLARE_ACTIVITY( ACT_EAT )
	DECLARE_TASK( TASK_SET_NEXT_SNIFF )
	DECLARE_TASK( TASK_GET_PATH_TO_CORPSE )
	DECLARE_TASK( TASK_EAT_CORPSE )

	DEFINE_SCHEDULE
	(
		SCHED_EAT_CORPSE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_STORE_LASTPOSITION\t\t\t\t0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t24\t\tTASK_GET_PATH_TO_CORPSE\t\t\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_EAT_CORPSE\t\t\t\t\t\t0\t\tTASK_SET_NEXT_SNIFF\t\t\t\t\t30\t\tTASK_GET_PATH_TO_LASTPOSITION\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_CLEAR_LASTPOSITION\t\t\t\t0\t\tInterrupts\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_NEW_ENEMY\t\tCOND_HEAR_BULLET_IMPACT\t\tCOND_HEAR_COMBAT\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_PHYSICS_DANGER\t\tCOND_NEW_ENEMY\t\tCOND_PROVOKED\t\tCOND_SEE_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_EAT_FOOD,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_SET_NEXT_SNIFF\t\t\t\t\t10\t\tTASK_STORE_LASTPOSITION\t\t\t\t0\t\tTASK_GET_PATH_TO_BESTSCENT\t\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_SET_ACTIVITY\t\t\t\t\tACTIVITY:ACT_EAT\t\tTASK_WAIT\t\t\t\t\t\t\t12\t\tTASK_SET_NEXT_SNIFF\t\t\t\t\t30\t\tTASK_GET_PATH_TO_LASTPOSITION\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_CLEAR_LASTPOSITION\t\t\t\t0\t\tInterrupts\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_NEW_ENEMY\t\tCOND_HEAR_BULLET_IMPACT\t\tCOND_HEAR_COMBAT\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_PHYSICS_DANGER\t\tCOND_NEW_ENEMY\t\tCOND_PROVOKED\t\tCOND_SEE_ENEMY"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_EatBehavior )
	DEFINE_FIELD( m_hCorpse, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextCorpseSniff, FIELD_TIME ),
END_DATADESC()
