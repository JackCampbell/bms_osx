//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "ai_behavior_physbash.h"
#include "ai_navigator.h"
#include "ai_moveprobe.h"
#include "ai_motor.h"
#include "npcevent.h"
#include "physics_impact_damage.h"
#include "vphysics/constraints.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_SWATRIGHTMID;
Activity ACT_SWATRIGHTLOW;
Activity ACT_SWATLEFTMID;
Activity ACT_SWATLEFTLOW;
int AE_SWAT_OBJECT;

//-----------------------------------------------------------------------------
int CAI_PhysicsBashBehavior::SelectSchedule( void )
{
	if ( m_hPhysicsObj )
		return SCHED_SWAT_OBJECT;

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
bool CAI_PhysicsBashBehavior::IsInterruptable( void )
{
	if ( IsCurSchedule( SCHED_SWAT_OBJECT ) )
		return false;

	return BaseClass::IsInterruptable();
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == AE_SWAT_OBJECT )
	{
		CBaseEntity *pEnemy = GetEnemy();
		if ( pEnemy && m_hPhysicsObj )
		{
			IPhysicsObject *pPhysObj = m_hPhysicsObj->VPhysicsGetObject();
			if ( pPhysObj )
			{
				PhysicsImpactSound( pEnemy, pPhysObj, CHAN_BODY, pPhysObj->GetMaterialIndex(), physprops->GetSurfaceIndex( "flesh" ), 0.5, 800 );

				Vector vecObjPos = m_hPhysicsObj->WorldSpaceCenter();
				Vector vecDir = pEnemy->WorldSpaceCenter() - vecObjPos;
				VectorNormalize( vecDir );

				Vector vecForce = vecDir * 250000.0f + Vector( 0, 0, 20000 );
				AngularImpulse angImpulse( random->RandomFloat( -180, 180 ), 20, random->RandomFloat( -360, 360 ) );

				pPhysObj->ApplyForceCenter( vecForce );
				pPhysObj->ApplyTorqueCenter( angImpulse );
			}
		}
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SWAT_OBJECT:
		if ( GetOuter()->IsActivityFinished() )
		{
			TaskComplete();
			m_flPhysAttackTimer.Start( 1.0f );
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
bool CAI_PhysicsBashBehavior::FoundBlockingOject( void )
{
	m_hPhysicsObj = NULL;

	Vector vecDir = GetEnemy()->GetAbsOrigin() - GetOuter()->GetAbsOrigin();
	VectorNormalize( vecDir );

	float flWidth = GetOuter()->WorldAlignSize().x * 0.5;
	Vector vecTargetPos = GetEnemy()->GetAbsOrigin() - ( vecDir * flWidth );

	AIMoveTrace_t moveTrace;
	GetOuter()->GetMoveProbe()->MoveLimit( NAV_GROUND, GetOuter()->GetAbsOrigin(), vecTargetPos, MASK_SOLID, GetEnemy(), &moveTrace );

	if ( IsMoveBlocked( moveTrace ) && moveTrace.pObstruction )
	{
		CBaseEntity *pObstruction = moveTrace.pObstruction;

		if ( pObstruction == GetContainingEntity( INDEXENT( 0 ) ) )
			return false;

		if ( pObstruction->IsNPC() || pObstruction->IsPlayer() )
			return false;

		if ( pObstruction->GetCollisionGroup() == COLLISION_GROUP_DEBRIS || pObstruction->GetCollisionGroup() == COLLISION_GROUP_DEBRIS_TRIGGER )
			return false;

		if ( pObstruction->m_takedamage == DAMAGE_NO )
			return false;

		if ( pObstruction->GetMoveType() == MOVETYPE_VPHYSICS )
		{
			IPhysicsObject *pPhysObj = pObstruction->VPhysicsGetObject();
			if ( !pPhysObj || !pPhysObj->IsMoveable() )
				return false;

			if ( pObstruction->VPhysicsGetObject()->GetMass() > 185.0f )
				return false;
		}

		if ( pObstruction->ClassMatches( "physics_prop_ragdoll" ) || pObstruction->ClassMatches( "prop_ragdoll" ) )
			return false;

		Vector vecSwatPos;
		GetOuter()->CollisionProp()->NormalizedToWorldSpace( Vector( 0.5f, 0.5f, 0.25f ), &vecSwatPos );
		if ( vecSwatPos.z <= pObstruction->WorldSpaceCenter().z + pObstruction->CollisionProp()->BoundingRadius() )
		{
			float flObjectZ = pObstruction->WorldSpaceCenter().z;
			if ( flObjectZ <= GetOuter()->EyePosition().z )
			{
				Vector vecMins, vecMaxs;
				physcollision->CollideGetAABB( &vecMins, &vecMaxs, modelinfo->GetVCollide( pObstruction->GetModelIndex() )->solids[0], pObstruction->GetAbsOrigin(), pObstruction->GetAbsAngles() );
				if ( vecSwatPos.z <= vecMaxs.z )
				{
					m_hPhysicsObj = pObstruction;
					return m_hPhysicsObj != NULL;
				}
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
bool CAI_PhysicsBashBehavior::CanSelectSchedule( void )
{
	if ( !GetOuter()->IsInterruptable() )
		return false;

	if ( !GetEnemy() )
		return false;

	if ( HasCondition( COND_NEW_ENEMY ) )
		return false;

	if ( !m_flPhysAttackTimer.Expired() )
		return false;

	m_flPhysAttackTimer.Start( 1.0f );

	return FoundBlockingOject();
}

//-----------------------------------------------------------------------------
Activity CAI_PhysicsBashBehavior::GetSwatActivity( void )
{
	Vector vecRight;
	AngleVectors( GetOuter()->GetLocalAngles(), NULL, &vecRight, NULL );

	Vector vecDir = m_hPhysicsObj->GetLocalOrigin() - GetOuter()->GetLocalOrigin();
	vecRight.z = 0;
	VectorNormalize( vecDir );

	float flDot = DotProduct( vecDir, vecRight );
	float flHeight = GetOuter()->WorldSpaceCenter().z - m_hPhysicsObj->WorldSpaceCenter().z;

	if ( flDot < 0 )
	{
		if ( flHeight >= 0 )
			return ACT_SWATLEFTLOW;

		return ACT_SWATLEFTMID;
	}

	if ( flHeight >= 0 )
		return ACT_SWATRIGHTLOW;

	return ACT_SWATRIGHTMID;
}

//-----------------------------------------------------------------------------
void CAI_PhysicsBashBehavior::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_TARGET:
		{
			if ( m_hPhysicsObj && GetEnemy() )
			{
				GetMotor()->SetIdealYawToTargetAndUpdate( m_hPhysicsObj->WorldSpaceCenter(), AI_KEEP_YAW_SPEED );

				AI_NavGoal_t goal( GOALTYPE_LOCATION, m_hPhysicsObj->WorldSpaceCenter() );
				goal.pTarget = m_hPhysicsObj;
				goal.tolerance = 70;
				GetNavigator()->SetGoal( goal );
				TaskComplete();
				return;
			}

			GetOuter()->TaskFail( "Tried to find a path to NULL physics target!\n" );
		}
		break;

	case TASK_SWAT_OBJECT:
		{
			if ( m_hPhysicsObj && GetEnemy() )
			{
				GetMotor()->SetIdealYawToTargetAndUpdate( m_hPhysicsObj->WorldSpaceCenter(), AI_KEEP_YAW_SPEED );
				GetOuter()->SetIdealActivity( GetOuter()->NPC_TranslateActivity( GetSwatActivity() ) );
				return;
			}

			GetOuter()->TaskFail( "Physics object invalid\n" );
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( CAI_PhysicsBashBehavior )

	DECLARE_ANIMEVENT( AE_SWAT_OBJECT )
	DECLARE_ACTIVITY( ACT_SWATRIGHTMID )
	DECLARE_ACTIVITY( ACT_SWATRIGHTLOW )
	DECLARE_ACTIVITY( ACT_SWATLEFTMID )
	DECLARE_ACTIVITY( ACT_SWATLEFTLOW )
	DECLARE_TASK( TASK_SWAT_OBJECT )

	DEFINE_SCHEDULE
	(
		SCHED_SWAT_OBJECT,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\tSCHEDULE:SCHED_CHASE_ENEMY\t\tTASK_GET_PATH_TO_TARGET\t\t0\t\tTASK_RUN_PATH\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_SWAT_OBJECT\t\t\t0\t\tInterrupts\t\tCOND_ENEMY_DEAD"
	)

AI_END_CUSTOM_SCHEDULE_PROVIDER()

BEGIN_DATADESC( CAI_PhysicsBashBehavior )
	DEFINE_FIELD( m_hPhysicsObj, FIELD_EHANDLE ),
	DEFINE_EMBEDDED( m_flPhysAttackTimer ),
END_DATADESC()

//-----------------------------------------------------------------------------
CAI_PhysicsBashBehavior::CAI_PhysicsBashBehavior()
{
	m_flPhysAttackTimer.Start( 1.0f );
}
