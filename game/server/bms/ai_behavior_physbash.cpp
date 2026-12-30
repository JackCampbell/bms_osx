//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hits a physics object that blocks the way so that it flies at the enemy. No NPC in this code uses it.
//			Looks for one at most once a second. Objects heavier than 185 kg are ignored.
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

				// The same force for every object, so light ones fly much faster.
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

	Vector vecTargetPos = GetEnemy()->GetAbsOrigin() - ( vecDir * GetOuter()->WorldAlignSize().x * 0.5f );

	AIMoveTrace_t moveTrace;
	GetOuter()->GetMoveProbe()->MoveLimit( NAV_GROUND, GetOuter()->GetAbsOrigin(), vecTargetPos, MASK_SOLID, GetEnemy(), &moveTrace );

	if ( !IsMoveBlocked( moveTrace ) )
		return false;

	if ( !moveTrace.pObstruction )
		return false;
	else
	{
		if ( moveTrace.pObstruction == GetContainingEntity( INDEXENT( 0 ) ) ||
			 moveTrace.pObstruction->IsNPC() ||
			 moveTrace.pObstruction->IsPlayer() )
			return false;

		if ( moveTrace.pObstruction->GetCollisionGroup() == COLLISION_GROUP_DEBRIS || moveTrace.pObstruction->GetCollisionGroup() == COLLISION_GROUP_DEBRIS_TRIGGER )
			return false;

		if ( moveTrace.pObstruction->m_takedamage == DAMAGE_NO )
			return false;

		if ( moveTrace.pObstruction->GetMoveType() == MOVETYPE_VPHYSICS )
		{
			if ( !moveTrace.pObstruction->VPhysicsGetObject() || !moveTrace.pObstruction->VPhysicsGetObject()->IsMoveable() )
				return false;

			if ( moveTrace.pObstruction->VPhysicsGetObject()->GetMass() > 185.0f )
				return false;
		}

		if ( moveTrace.pObstruction->ClassMatches( "physics_prop_ragdoll" ) || moveTrace.pObstruction->ClassMatches( "prop_ragdoll" ) )
			return false;

		Vector vecSwatPos;
		GetOuter()->CollisionProp()->NormalizedToWorldSpace( Vector( 0.5f, 0.5f, 0.25f ), &vecSwatPos );

		if ( ( moveTrace.pObstruction->WorldSpaceCenter().z + moveTrace.pObstruction->BoundingRadius() ) < vecSwatPos.z )
			return false;

		if ( moveTrace.pObstruction->WorldSpaceCenter().z > GetOuter()->EyePosition().z )
			return false;

		vcollide_t *pCollide = modelinfo->GetVCollide( moveTrace.pObstruction->GetModelIndex() );
		Vector vecMins, vecMaxs;
		physcollision->CollideGetAABB( &vecMins, &vecMaxs, pCollide->solids[0], moveTrace.pObstruction->GetAbsOrigin(), moveTrace.pObstruction->GetAbsAngles() );

		if ( vecMaxs.z < vecSwatPos.z )
			return false;

		m_hPhysicsObj = moveTrace.pObstruction;
		return m_hPhysicsObj != NULL;
	}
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
	VectorNormalize( vecDir );
	vecRight.z = 0;

	float flDot = DotProduct( vecDir, vecRight );
	float flHeight = GetOuter()->WorldSpaceCenter().z - m_hPhysicsObj->WorldSpaceCenter().z;

	if ( flDot >= 0.0f )
	{
		if ( flHeight < 0.0f )
			return ACT_SWATRIGHTMID;

		return ACT_SWATRIGHTLOW;
	}
	else
	{
		if ( flHeight < 0.0f )
			return ACT_SWATLEFTMID;

		return ACT_SWATLEFTLOW;
	}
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
