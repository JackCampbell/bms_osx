//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs into the enemy and knocks it over. No NPC in this code uses it.
//			To use it, add a CAI_ChargeBehavior member and AddBehavior() it in the NPC's CreateBehaviors(). The model needs
//			ACT_CHARGE, ACT_CHARGE_CRASH and ACT_GESTURE_CHARGE_ATTACK.
//			A charge is tried at most every 4 seconds, at 128-512 units on level ground, and only by the squad member that is
//			closest to the enemy.
//			It does 30 damage to the player and as much as their full health to others.
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_charge.h"
#include "ai_moveprobe.h"
#include "ai_squad.h"
#include "ai_motor.h"
#include "props.h"
#include "shake.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern bool BreakOrDropPlayerHeldItem( CBaseEntity *pBreaker, CBaseEntity *pHeld, CTakeDamageInfo *pInfo, float flDamage );
extern CBaseEntity *GetPlayerHeldEntity( CBasePlayer *pPlayer );

Activity ACT_CHARGE;
Activity ACT_CHARGE_CRASH;
Activity ACT_GESTURE_CHARGE_ATTACK;

const char *CAI_ChargeBehavior::GetName()
{
	return "Charge";
}

//-----------------------------------------------------------------------------
int CAI_ChargeBehavior::SelectSchedule( void )
{
	return SCHED_CHARGE;
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::IsInterruptable( void )
{
	if ( IsCurSchedule( SCHED_CHARGE ) )
		return false;

	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_CHARGE:
		GetOuter()->SetIdealActivity( ACT_CHARGE );
		break;

	case TASK_CHARGE_CRASH:
		GetOuter()->SetIdealActivity( ACT_CHARGE_CRASH );
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::IsValidPath( void )
{
	Vector vecDir = GetEnemy()->GetAbsOrigin() - GetOuter()->GetAbsOrigin();
	float flDist = VectorNormalize( vecDir );
	float flDistSqr = flDist * flDist;

	if ( GetOuter()->GetSquad() )
	{
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pSquadMember = GetOuter()->GetSquad()->GetFirstMember( &iter ); pSquadMember; pSquadMember = GetOuter()->GetSquad()->GetNextMember( &iter ) )
		{
			if ( pSquadMember->IsAlive() == false || pSquadMember == GetOuter() )
				continue;

			if ( pSquadMember->GetAbsOrigin().DistToSqr( GetEnemy()->GetAbsOrigin() ) < flDistSqr )
				return false;
		}
	}

	Vector vecTargetPos = GetEnemy()->GetAbsOrigin() - ( vecDir * GetOuter()->WorldAlignSize().x * 0.5f );

	AIMoveTrace_t moveTrace;
	GetOuter()->GetMoveProbe()->MoveLimit( NAV_GROUND, GetOuter()->GetAbsOrigin(), vecTargetPos, MASK_SOLID, GetEnemy(), &moveTrace );

	if ( !IsMoveBlocked( moveTrace ) )
		return true;

	// Breakable or movable things in the way are fine, unless they are within 128 units.
	if ( UTIL_DistApprox( GetOuter()->WorldSpaceCenter(), moveTrace.vEndPosition ) < 128 )
		return false;

	if ( moveTrace.pObstruction == NULL )
		return false;

	if ( moveTrace.pObstruction == GetContainingEntity( INDEXENT( 0 ) ) )
	{
		if ( fabs( moveTrace.vEndPosition.z - vecTargetPos.z ) > GetOuter()->StepHeight() )
			return false;
	}

	if ( moveTrace.pObstruction->m_takedamage != DAMAGE_NO )
		return true;

	if ( moveTrace.pObstruction->VPhysicsGetObject() )
	{
		if ( moveTrace.pObstruction->VPhysicsGetObject()->GetMass() >= 750.0f )
			return false;

		if ( moveTrace.pObstruction->GetMoveType() == MOVETYPE_VPHYSICS )
			return moveTrace.pObstruction->VPhysicsGetObject()->IsMoveable();
	}

	if ( GetOuter()->IRelationType( moveTrace.pObstruction ) == D_HT )
		return false;

	return false;
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::CanSelectSchedule( void )
{
	if ( GetOuter()->IsInterruptable() )
	{
		if ( !GetEnemy() || GetOuter()->IsUnreachable( GetEnemy() ) )
			return false;

		if ( HasCondition( COND_ENEMY_OCCLUDED ) || HasCondition( COND_WEAPON_BLOCKED_BY_FRIEND ) || HasCondition( COND_NEW_ENEMY ) )
			return false;

		if ( m_flChargeTimer.Expired() )
		{
			m_flChargeTimer.Start( 4.0f );

			if ( GetOuter()->GetSquad() )
			{
				float flOurDistToEnemySqr = ( GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).LengthSqr();
				AISquadIter_t iter;
				for ( CAI_BaseNPC *pSquadMember = GetOuter()->GetSquad()->GetFirstMember( &iter ); pSquadMember; pSquadMember = GetOuter()->GetSquad()->GetNextMember( &iter ) )
				{
					if ( pSquadMember->IsAlive() == false || pSquadMember == GetOuter() )
						continue;

					if ( pSquadMember->GetAbsOrigin().DistToSqr( GetEnemy()->GetAbsOrigin() ) < flOurDistToEnemySqr )
						return false;
				}
			}

			if ( fabs( GetEnemy()->GetAbsOrigin().z - GetAbsOrigin().z ) > GetOuter()->StepHeight() )
				return false;

			Vector vecOrigin = GetOuter()->WorldSpaceCenter();
			Vector vecDir = GetEnemy()->WorldSpaceCenter();
			vecDir -= vecOrigin;
			float flDist = VectorNormalize( vecDir );
			if ( flDist > 128.0f && flDist < 512.0f )
			{
				// The enemy has to be within about 75 degrees of straight ahead.
				if ( DotProduct( GetOuter()->BodyDirection2D(), vecDir ) < 0.25f )
					return false;

				if ( !GetOuter()->OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
					return false;

				return IsValidPath();
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::IdealYawChargeUpdate( const Vector &vecDir )
{
	QAngle angles;
	Vector vecForward, vecRight, vecSteer;
	GetOuter()->GetVectors( &vecForward, &vecRight, NULL );

	VectorCopy( vecForward, vecSteer );
	float flYaw = UTIL_VecToYaw( vecForward );

	VectorAngles( vecForward, angles );

	trace_t tr;

	angles.y += 45;
	AngleVectors( angles, &vecForward );
	UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecForward * GetOuter()->m_flGroundSpeed * 0.15f, GetOuter()->GetHullMins() + Vector( 0, 0, GetOuter()->StepHeight() * 2 ), GetOuter()->GetHullMaxs(), MASK_SOLID_BRUSHONLY, GetOuter(), COLLISION_GROUP_NONE, &tr );
	vecSteer += vecRight * 0.5f * ( 1.0f - tr.fraction );

	angles.y -= 90;
	AngleVectors( angles, &vecForward );
	UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecForward * GetOuter()->m_flGroundSpeed * 0.15f, GetOuter()->GetHullMins() + Vector( 0, 0, GetOuter()->StepHeight() * 2 ), GetOuter()->GetHullMaxs(), MASK_SOLID_BRUSHONLY, GetOuter(), COLLISION_GROUP_NONE, &tr );
	vecSteer -= vecRight * 0.5f * ( 1.0f - tr.fraction );

	GetMotor()->SetIdealYawAndUpdate( GetOuter()->CalcIdealYaw( GetEnemy()->GetAbsOrigin() ) + AngleDiff( UTIL_VecToYaw( vecSteer ), flYaw ), 5.0f );
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::RunTask( const Task_t *pTask )
{
	if ( pTask->iTask == TASK_CHARGE )
	{
		if ( GetEnemy() )
		{
			if ( GetOuter()->GetActivity() != ACT_CHARGE_CRASH )
			{
				Vector vecOrigin;
				vecOrigin = GetOuter()->WorldSpaceCenter();
				Vector vecDir = GetEnemy()->WorldSpaceCenter() - vecOrigin;
				VectorNormalize( vecDir );
				IdealYawChargeUpdate( vecDir );

				AIMoveTrace_t moveTrace;
				if ( GetOuter()->AutoMovement( GetEnemy(), &moveTrace ) )
				{
					if ( DotProduct( GetOuter()->BodyDirection2D(), vecDir ) < 0.25f )
						TaskComplete();
					return;
				}
				else
				{
					if ( moveTrace.pObstruction && AI_GetSinglePlayer() )
					{
						CBaseEntity *pTarget = moveTrace.pObstruction;
						if ( pTarget->IsWorld() )
						{
							// Ran into the world: stunned until ACT_CHARGE_CRASH ends.
							UTIL_ScreenShake( GetAbsOrigin(), 5.0f, 4.0f, 1.0f, 600.0f, SHAKE_START );
							ChainStartTask( TASK_CHARGE_CRASH );
							return;
						}

						if ( BreakOrDropPlayerHeldItem( GetOuter(), pTarget, NULL, pTarget->GetHealth() ) )
						{
							pTarget = AI_GetSinglePlayer();
						}

						Vector vecMyOrigin = GetOuter()->WorldSpaceCenter();
						Vector vecHitDir = pTarget->WorldSpaceCenter() - vecMyOrigin;
						VectorNormalize( vecHitDir );

						if ( GetOuter()->IRelationType( pTarget ) == D_HT )
						{
							if ( !GetOuter()->IsPlayingGesture( ACT_GESTURE_CHARGE_ATTACK ) )
							{
								GetOuter()->RestartGesture( ACT_GESTURE_CHARGE_ATTACK, true, true );
							}

							if ( pTarget->IsPlayer() || pTarget->IsNPC() || pTarget->m_takedamage == DAMAGE_YES )
							{
								CBasePlayer *pPlayer = ToBasePlayer( pTarget );
								if ( pPlayer )
								{
									static color32 red = { 128, 0, 0, 128 };
									UTIL_ScreenFade( pPlayer, red, 1.0f, 0.1f, FFADE_IN );

									pPlayer->ViewPunch( QAngle( 20, 20, -30 ) );

									pPlayer->ApplyAbsVelocityImpulse( ( GetOuter()->BodyDirection2D() + Vector( 0, 0, 0.75f ) ) * 400.0f );

									CBaseEntity *pHeld = GetPlayerHeldEntity( pPlayer );
									if ( pHeld )
									{
										BreakOrDropPlayerHeldItem( GetOuter(), pHeld, NULL, pHeld->GetHealth() );
									}
								}

								// Hard-coded, there is no skill cvar for it.
								float flDamage = pTarget->IsPlayer() ? 30.0f : pTarget->GetHealth();

								const Vector &vecCenter = pTarget->WorldSpaceCenter();
								Vector vecRand;
								vecRand.Random( -32.0f, 32.0f );

								CTakeDamageInfo info( GetOuter(), GetOuter(), vecHitDir * ImpulseScale( 75, 700 ), vecCenter + vecRand, flDamage, DMG_CLUB );
								pTarget->TakeDamage( info );
							}
						}
					}
				}
			}
			else
			{
				ChainRunTask( TASK_CHARGE_CRASH );
				return;
			}
		}
	}
	else if ( pTask->iTask == TASK_CHARGE_CRASH )
	{
		if ( !GetOuter()->IsActivityFinished() )
			return;
	}
	else
	{
		BaseClass::RunTask( pTask );
		return;
	}

	TaskComplete();
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::ShouldProbeCollideAgainstEntity( CBaseEntity *pEntity )
{
	if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && pEntity->VPhysicsGetObject() && pEntity->VPhysicsGetObject()->GetMass() <= 750.0f )
	{
		if ( pEntity->m_takedamage == DAMAGE_YES )
		{
			CBreakableProp *pProp = dynamic_cast< CBreakableProp * >( pEntity );
			if ( pProp )
			{
				CTakeDamageInfo info( GetOuter(), GetOuter(), pEntity->GetHealth(), DMG_CLUB );
				pProp->Break( GetOuter(), info );
			}
		}
		return false;
	}

	return true;
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_ChargeBehavior )

	DECLARE_ACTIVITY( ACT_CHARGE )
	DECLARE_ACTIVITY( ACT_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_GESTURE_CHARGE_ATTACK )
	DECLARE_TASK( TASK_CHARGE )
	DECLARE_TASK( TASK_CHARGE_CRASH )

	DEFINE_SCHEDULE
	(
		SCHED_CHARGE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_CHARGE\t\t\t\t\t0\tInterrupts\t\tCOND_TASK_FAILED\t\tCOND_ENEMY_DEAD\t\tCOND_WEAPON_BLOCKED_BY_FRIEND"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_ChargeBehavior )
	DEFINE_EMBEDDED( m_flChargeTimer ),
END_DATADESC()

//-----------------------------------------------------------------------------
CAI_ChargeBehavior::CAI_ChargeBehavior()
{
	m_flChargeTimer.Start( 4.0f );
}
