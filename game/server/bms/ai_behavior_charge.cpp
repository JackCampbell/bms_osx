//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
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

	if ( GetOuter()->GetSquad() )
	{
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pSquadMember = GetOuter()->GetSquad()->GetFirstMember( &iter ); pSquadMember; pSquadMember = GetOuter()->GetSquad()->GetNextMember( &iter ) )
		{
			if ( pSquadMember->IsAlive() == false || pSquadMember == GetOuter() )
				continue;

			if ( ( pSquadMember->GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).LengthSqr() < flDist * flDist )
				return false;
		}
	}

	float flWidth = GetOuter()->WorldAlignSize().x * 0.5;
	Vector vecTargetPos = GetEnemy()->GetAbsOrigin() - ( vecDir * flWidth );

	AIMoveTrace_t moveTrace;
	GetOuter()->GetMoveProbe()->MoveLimit( NAV_GROUND, GetOuter()->GetAbsOrigin(), vecTargetPos, MASK_SOLID, GetEnemy(), &moveTrace );

	if ( !IsMoveBlocked( moveTrace ) )
		return true;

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

	IPhysicsObject *pPhysics = moveTrace.pObstruction->VPhysicsGetObject();
	if ( pPhysics )
	{
		if ( pPhysics->GetMass() >= 750.0f )
			return false;

		if ( moveTrace.pObstruction->GetMoveType() == MOVETYPE_VPHYSICS )
			return pPhysics->IsMoveable();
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
	Vector vecForward, vecRight;
	GetOuter()->GetVectors( &vecForward, &vecRight, NULL );

	Vector vecSteer = vecForward;
	float flYaw = UTIL_VecToYaw( vecForward );

	QAngle angles;
	VectorAngles( vecForward, angles );

	trace_t tr;

	angles.y += 45;
	AngleVectors( angles, &vecForward );
	UTIL_TraceHull( GetOuter()->GetAbsOrigin(), GetOuter()->GetAbsOrigin() + vecForward * GetOuter()->m_flGroundSpeed * 0.15f, GetOuter()->GetHullMins() + Vector( 0, 0, GetOuter()->StepHeight() * 2 ), GetOuter()->GetHullMaxs(), MASK_SOLID_BRUSHONLY, GetOuter(), COLLISION_GROUP_NONE, &tr );
	vecSteer += vecRight * 0.5f * ( 1.0f - tr.fraction );

	angles.y -= 90;
	AngleVectors( angles, &vecForward );
	UTIL_TraceHull( GetOuter()->GetAbsOrigin(), GetOuter()->GetAbsOrigin() + vecForward * GetOuter()->m_flGroundSpeed * 0.15f, GetOuter()->GetHullMins() + Vector( 0, 0, GetOuter()->StepHeight() * 2 ), GetOuter()->GetHullMaxs(), MASK_SOLID_BRUSHONLY, GetOuter(), COLLISION_GROUP_NONE, &tr );
	vecSteer -= vecRight * 0.5f * ( 1.0f - tr.fraction );

	GetMotor()->SetIdealYawAndUpdate( GetOuter()->CalcIdealYaw( GetEnemy()->GetAbsOrigin() ) + AngleDiff( UTIL_VecToYaw( vecSteer ), flYaw ), 5.0f );
}

//-----------------------------------------------------------------------------
void CAI_ChargeBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_CHARGE:
		{
			if ( GetEnemy() )
			{
				if ( GetOuter()->GetActivity() == ACT_CHARGE_CRASH )
				{
					ChainRunTask( TASK_CHARGE_CRASH );
					return;
				}

				Vector vecDir = GetEnemy()->WorldSpaceCenter() - GetOuter()->WorldSpaceCenter();
				VectorNormalize( vecDir );
				IdealYawChargeUpdate( vecDir );

				AIMoveTrace_t moveTrace;
				if ( GetOuter()->AutoMovement( GetEnemy(), &moveTrace ) )
				{
					if ( DotProduct( GetOuter()->BodyDirection2D(), vecDir ) >= 0.25f )
						return;
				}
				else if ( moveTrace.pObstruction && gpGlobals->maxClients < 2 && UTIL_GetLocalPlayer() )
				{
					if ( moveTrace.pObstruction->IsWorld() )
					{
						UTIL_ScreenShake( GetOuter()->GetAbsOrigin(), 5.0f, 4.0f, 1.0f, 600.0f, SHAKE_START );
						ChainStartTask( TASK_CHARGE_CRASH );
						return;
					}

					CBaseEntity *pTarget = moveTrace.pObstruction;
					if ( BreakOrDropPlayerHeldItem( GetOuter(), pTarget, NULL, pTarget->GetHealth() ) )
					{
						pTarget = NULL;
						if ( gpGlobals->maxClients < 2 )
							pTarget = UTIL_GetLocalPlayer();
					}

					Vector vecHitDir = pTarget->WorldSpaceCenter() - GetOuter()->WorldSpaceCenter();
					VectorNormalize( vecHitDir );

					if ( GetOuter()->IRelationType( pTarget ) == D_HT )
					{
						if ( !GetOuter()->IsPlayingGesture( ACT_GESTURE_CHARGE_ATTACK ) )
						{
							GetOuter()->RestartGesture( ACT_GESTURE_CHARGE_ATTACK, true, true );
						}

						if ( pTarget->IsPlayer() || pTarget->IsNPC() || pTarget->m_takedamage == DAMAGE_YES )
						{
							if ( pTarget->IsPlayer() )
							{
								static color32 red = { 128, 0, 0, 128 };
								UTIL_ScreenFade( pTarget, red, 1.0f, 0.1f, FFADE_IN );

								CBasePlayer *pPlayer = static_cast< CBasePlayer * >( pTarget );
								pPlayer->ViewPunch( QAngle( 20, 20, -30 ) );

								Vector vecForward = GetOuter()->BodyDirection2D();
								pTarget->ApplyAbsVelocityImpulse( ( vecForward + Vector( 0, 0, 0.75f ) ) * 400.0f );

								CBaseEntity *pHeld = GetPlayerHeldEntity( pPlayer );
								if ( pHeld )
								{
									BreakOrDropPlayerHeldItem( GetOuter(), pHeld, NULL, pHeld->GetHealth() );
								}
							}

							float flDamage = pTarget->IsPlayer() ? 30.0f : pTarget->GetHealth();

							const Vector &vecCenter = pTarget->WorldSpaceCenter();
							Vector vecDamagePos;
							vecDamagePos.Random( -32.0f, 32.0f );
							vecDamagePos += vecCenter;

							CTakeDamageInfo info( GetOuter(), GetOuter(), vecHitDir * ImpulseScale( 75, 700 ), vecDamagePos, flDamage, DMG_CLUB );
							pTarget->TakeDamage( info );
						}
					}
				}
			}
		}
		break;

	case TASK_CHARGE_CRASH:
		if ( !GetOuter()->IsActivityFinished() )
			return;
		break;

	default:
		BaseClass::RunTask( pTask );
		return;
	}

	TaskComplete();
}

//-----------------------------------------------------------------------------
bool CAI_ChargeBehavior::ShouldProbeCollideAgainstEntity( CBaseEntity *pEntity )
{
	if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS )
	{
		IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
		if ( pPhysics && pPhysics->GetMass() <= 750.0f )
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
