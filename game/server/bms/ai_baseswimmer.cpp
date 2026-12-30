//========= Copyright Crowbar Collective, All rights reserved. ============//

#include "cbase.h"
#include "ai_baseswimmer.h"
#include "ai_navigator.h"
#include "ai_route.h"
#include "ai_memory.h"
#include "ai_moveprobe.h"
#include "te_effect_dispatch.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// CAI_BaseFlyer kept under water. Only npc_ichthyosaur uses it.

void CAI_BaseSwimmer::Spawn()
{
	BaseClass::Spawn();
	AddFlag( FL_SWIM );
	m_iLastWaterLevel = GetWaterLevel();
}

bool CAI_BaseSwimmer::IsValidEnemy( CBaseEntity *pEnemy )
{
	// Ignores flying things, and they ignore it (CanBeAnEnemyOf)
	if ( pEnemy && pEnemy->GetMoveType() == MOVETYPE_FLY )
		return false;

	return BaseClass::IsValidEnemy( pEnemy );
}

bool CAI_BaseSwimmer::CanBeAnEnemyOf( CBaseEntity *pEnemy )
{
	if ( pEnemy && pEnemy->GetMoveType() == MOVETYPE_FLY )
		return false;

	return BaseClass::CanBeAnEnemyOf( pEnemy );
}

void CAI_BaseSwimmer::GetAngleLimits( float &flPitch, float &flYaw, float &flRoll )
{
	Vector vecForward, vecRight, vecUp;
	GetVectors( &vecForward, &vecRight, &vecUp );

	bool bNoYaw = ( m_vecIdealDirection.x == 0.0f && m_vecIdealDirection.y == 0.0f );

	flPitch = RAD2DEG( -asin( GetAbsVelocity().z / GetSpeed() ) );
#ifdef _MSC_VER
	float flMaxPitch = GetThetaPitchLimit().y;
	float flMinPitch = GetThetaPitchLimit().x;
	flPitch = clamp( flPitch, flMinPitch, flMaxPitch );
#else
	flPitch = clamp( flPitch, GetThetaPitchLimit().x, GetThetaPitchLimit().y );
#endif

	flYaw = bNoYaw ? 0.0f : RAD2DEG( atan2( m_vecIdealDirection.y, m_vecIdealDirection.x ) );
#ifdef _MSC_VER
	float flMaxYaw = GetThetaYawLimit().y;
	float flMinYaw = GetThetaYawLimit().x;
	flYaw = clamp( flYaw, flMinYaw, flMaxYaw ) + GetYawOffset();
#else
	flYaw = clamp( flYaw, GetThetaYawLimit().x, GetThetaYawLimit().y ) + GetYawOffset();
#endif

	flRoll = RAD2DEG( asin( DotProduct( vecRight, m_vecIdealDirection ) ) );
#ifdef _MSC_VER
	float flMaxRoll = GetThetaRollLimit().y;
	float flMinRoll = GetThetaRollLimit().x;
	flRoll = clamp( flRoll, flMinRoll, flMaxRoll );
#else
	flRoll = clamp( flRoll, GetThetaRollLimit().x, GetThetaRollLimit().y );
#endif
}

bool CAI_BaseSwimmer::FVisible( CBaseEntity *pEntity, int traceMask, CBaseEntity **ppBlocker )
{
	if ( pEntity )
	{
		if ( pEntity->GetFlags() & FL_NOTARGET )
			return false;

		if ( GetEnemies()->HasEludedMe( pEntity ) )
			return false;

		if ( pEntity == GetEnemy() )
		{
			// Its own water level, not the enemy's: it keeps seeing its enemy as long as it is in the water itself
			if ( GetWaterLevel() <= WL_Feet )
				return false;
		}
		// Anyone else must be exactly as deep as it is, so a player who only wades is not noticed by a submerged swimmer
		else if ( GetWaterLevel() != pEntity->GetWaterLevel() )
		{
			return false;
		}
	}

	return BaseClass::FVisible( pEntity, traceMask, ppBlocker );
}

bool CAI_BaseSwimmer::IsUnreachable( CBaseEntity *pEntity )
{
	// Leaving the water completely is the way to escape
	if ( pEntity && pEntity->GetWaterLevel() == WL_NotInWater )
	{
		RememberUnreachable( pEntity );
	}

	return BaseClass::IsUnreachable( pEntity );
}

void CAI_BaseSwimmer::CheckWaterSplash()
{
	if ( m_iLastWaterLevel != GetWaterLevel() )
	{
		float flWaterZ = UTIL_FindWaterSurface( GetAbsOrigin(), GetAbsOrigin().z, GetAbsOrigin().z + NAI_Hull::Maxs( GetHullType() ).z );

		CEffectData	data;
		data.m_fFlags = 0;
		data.m_vOrigin = GetAbsOrigin();
		data.m_vOrigin.z = flWaterZ;
		data.m_vNormal = Vector( 0, 0, 1 );
		data.m_flScale = random->RandomFloat( 12.0f, 16.0f );
		DispatchEffect( "watersplash", data );

		m_iLastWaterLevel = GetWaterLevel();
	}
}

bool CAI_BaseSwimmer::OverrideMove( float flInterval )
{
	CheckWaterSplash();
	return BaseClass::OverrideMove( flInterval );
}

float CAI_BaseSwimmer::GetWaterLevelFraction()
{
	return ( UTIL_WaterLevel( GetAbsOrigin(), GetAbsOrigin().z, GetAbsOrigin().z + GetCeilingDistance() ) - GetAbsOrigin().z ) / GetCeilingDistance();
}

void CAI_BaseSwimmer::ValidateGoalPosition( Vector &vecGoal )
{
	if ( UTIL_PointContents( vecGoal, CONTENTS_WATER ) & CONTENTS_WATER )
	{
		float flFraction = GetWaterLevelFraction();
		if ( flFraction < 1.0f )
		{
			vecGoal.z -= GetCeilingDistance() * ( 1.0f - flFraction );
		}
		return;
	}

	// Above the water: drop the goal back down into it
	trace_t tr;
	UTIL_TraceLine( vecGoal, vecGoal - Vector( 0, 0, 512 ), MASK_WATER, NULL, COLLISION_GROUP_NONE, &tr );

	vecGoal = tr.endpos - Vector( 0, 0, GetHullMaxs().z - GetHullMins().z );

	if ( UTIL_PointContents( vecGoal, CONTENTS_WATER ) & CONTENTS_WATER )
	{
		ValidateGoalPosition( vecGoal );
	}
	else
	{
		// No water within 512 units below: give up the enemy
		if ( !HasCondition( COND_ENEMY_UNREACHABLE ) )
		{
			if ( GetEnemy() )
			{
				SetEnemy( NULL );
				SetCondition( COND_ENEMY_UNREACHABLE );
			}
		}

		vecGoal = GetAbsOrigin();
	}
}

void CAI_BaseSwimmer::ApplyVelocity( Vector &vecVelocity )
{
	float flFraction = GetWaterLevelFraction();
	if ( flFraction < 1.0f )
	{
		vecVelocity.z -= ( 1.0f - flFraction ) * GetLinearAccel().z;
	}

	trace_t tr;
	// Looks 0.1 s ahead
	Vector vecEnd = GetAbsOrigin() + vecVelocity * 0.1f;
	UTIL_TraceHull( GetAbsOrigin(), vecEnd, GetHullMins(), GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );

	if ( ( tr.fraction != 1.0f || tr.startsolid ) && tr.m_pEnt )
	{
		if ( tr.m_pEnt == GetEnemy() && m_flNextAttack > gpGlobals->curtime )
		{
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
			{
				SetSchedule( SCHED_MELEE_ATTACK1 );
			}
		}
		else
		{
			// Bounce off whatever we're about to swim into
			Vector vecRemaining = vecVelocity * 0.1f * ( 1.0f - tr.fraction );
			Vector vecPush = tr.plane.normal * vecRemaining.Length() * 10.0f;

			Vector vecUp;
			GetVectors( NULL, NULL, &vecUp );

			VectorNormalize( vecPush );
			Vector vecDir = -vecPush;
			Vector vecReflect = tr.plane.normal * -2.0f * DotProduct( vecDir, tr.plane.normal );
			vecReflect += vecDir;
			float flSpeed = clamp( vecVelocity.Length(), 100.0f, 400.0f );
			vecVelocity += vecReflect * flSpeed;
		}

		if ( GetEnemy() )
		{
			if ( m_flNextAttack > gpGlobals->curtime )
			{
				if ( GetNavigator()->IsGoalActive() && !( GetNavigator()->GetPath()->CurWaypointFlags() & bits_WP_TO_PATHCORNER ) )
				{
					AIMoveTrace_t moveTrace;
					GetMoveProbe()->MoveLimit( NAV_GROUND, GetAbsOrigin(), GetNavigator()->GetCurWaypointPos(), MASK_NPCSOLID, GetEnemy(), &moveTrace );
					if ( IsMoveBlocked( moveTrace.fStatus ) && moveTrace.pObstruction != GetEnemy() )
					{
						// Something is in the way: no attacks for 1 s and a new path
						m_flNextAttack = gpGlobals->curtime + 1.0f;
						TaskFail( FAIL_NO_ROUTE );
						GetNavigator()->ClearGoal();
					}
				}
			}
		}
	}

	if ( vecVelocity.Length() > GetMaxSpeed() )
	{
		vecVelocity.NormalizeInPlace();
		vecVelocity *= GetMaxSpeed();
	}

	SetAbsVelocity( vecVelocity );
}

bool CAI_BaseSwimmer::CanMeleeAttack()
{
	if ( GetEnemy() && gpGlobals->curtime > m_flNextAttack )
		return true;

	return false;
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_BaseSwimmer )	// base CAI_BaseFlyer
	DEFINE_FIELD( m_iLastWaterLevel, FIELD_INTEGER ),	// +0xe68
END_DATADESC()
