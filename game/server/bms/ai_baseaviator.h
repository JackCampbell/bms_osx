//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shared flight model for flying NPCs (CAI_BaseFlyer) and track-pathing
//			helicopters (CAI_BaseHelicopter).
//
//=============================================================================//

#ifndef AI_BASEAVIATOR_H
#define AI_BASEAVIATOR_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"
#include "ai_navigator.h"

#ifdef _MSC_VER
// clamp() for operands evaluated from right to left
FORCEINLINE float ClampRange( float const &val, float const &minVal, float const &maxVal )
{
	return clamp( val, minVal, maxVal );
}
#else
#define ClampRange clamp
#endif

//-----------------------------------------------------------------------------
// Retail layout: 0x2c bytes after BASE_NPC (0xe38-0xe64 on CAI_BaseNPC,
// 0xed8-0xf04 on CAI_TrackPather). New virtuals in retail vtable order.
//-----------------------------------------------------------------------------
// Each think: pick a goal point, steer the velocity towards it, turn the body, animate (OverrideMove).
// To make a flying NPC, derive from CAI_BaseFlyer and override GetMaxSpeed and GetLinearAccel. Both default to 0,
// so without them it never moves.
template < class BASE_NPC >
class CAI_BaseAviator : public BASE_NPC
{
	typedef BASE_NPC BaseClass;

public:
	CAI_BaseAviator()
	{
		m_flNearAttackDistance = 200.0f;
		m_flFarAttackDistance = 1200.0f;
	}

	virtual void	Spawn( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual bool	OverrideMove( float flInterval );

	virtual float	GetCeilingDistance( void )							{ return 64.0f; }	// Units it stays below ceilings
	virtual float	GetGroundDistance( void )							{ return 128.0f; }	// Units it stays above floors
	virtual void	ValidateGoalPosition( Vector &vecGoal );
#ifdef _MSC_VER
	void			OffsetGoal( Vector &vecGoal, const Vector &vecDir, float flDistance );
#endif
	virtual void	ComputeIdealPosition( Vector &vecIdeal );
	virtual void	ComputeDirection( Vector &vecIdeal );
	virtual void	ComputeIdealAcceleration( Vector &vecAccel );
	virtual void	ComputeLinearAcceleration( Vector &vecAccel );
	virtual void	ComputeLinearVelocity( const Vector &vecAccel, const float &flInterval, Vector &vecVelocity );
	virtual void	ComputeLinearVelocity( const float &flInterval );
	virtual void	ApplyVelocity( Vector &vecVelocity );
	virtual void	GetFaceDirection( Vector &vecPitchDir, Vector &vecYawDir, Vector &vecRollDir );
	virtual void	GetAngleLimits( float &flPitch, float &flYaw, float &flRoll );
	virtual void	ComputeAngularVelocity( const float &flInterval );
	virtual void	UpdateAnimations( void );
	virtual void	SetPoses( const float &flInterval )					{ }
	virtual float	GetSpeed( void )									{ return m_flSpeed; }
	virtual void	SetSpeed( float flSpeed )							{ m_flSpeed = flSpeed; }
	virtual float	GetSpeedRatio( void );
	virtual float	GetMaxSpeedRatio( void );
	virtual CBaseEntity *GetCurrentTarget( void );
	virtual float	GetYawOffset( void )								{ return 0.0f; }
	virtual float	GetMaxSpeed( void )									{ return 0.0f; }	// Units/s
	virtual Vector	GetLinearAccel( void )								{ return vec3_origin; }	// Units/s^2: forward, right, up
	// Min and max. Theta = angle in degrees, Vel = turning speed in deg/s.
	virtual Vector2D GetThetaPitchLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetThetaYawLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetThetaRollLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelPitchLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelYawLimit( void )								{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelRollLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector	GetMaxAngularAccel( void )							{ return Vector( 100, 200, 100 ); }	// Deg/s^2: pitch, yaw, roll

protected:
	Vector			m_vecIdealDirection;	// +0x00 Unit vector to the goal
	float			m_flIdealDistance;		// +0x0c Units left to the goal
	float			m_flNearAttackDistance;	// +0x10 Slows down inside this distance
	float			m_flFarAttackDistance;	// +0x14
	Vector			m_vecUnknown18;			// +0x18 Deg/s^2, see ComputeAngularVelocity
	float			m_flSpeed;				// +0x24 Speed limit, not the current speed
	EHANDLE			m_hCurTarget;			// +0x28 What it faces, see GetCurrentTarget
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::Spawn( void )
{
	BaseClass::Spawn();

	this->SetMoveType( MOVETYPE_FLY );
	this->AddFlag( FL_FLY | FL_STEPMOVEMENT );

	this->CapabilitiesClear();
	this->CapabilitiesAdd( bits_CAP_MOVE_FLY | bits_CAP_MOVE_SHOOT );

	this->SetNavType( NAV_FLY );
	this->SetState( NPC_STATE_IDLE );

	SetSpeed( GetMaxSpeed() );
	m_vecUnknown18.x = m_vecUnknown18.y = m_vecUnknown18.z = 0.0f;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::Event_Killed( const CTakeDamageInfo &info )
{
	if ( this->GetFlags() & FL_SWIM )
	{
		IPhysicsObject *pPhysObj = this->VPhysicsGetObject();
		if ( pPhysObj )
		{
			// Leftover debug text, prints when a swimmer with a physics object dies
			Msg( "Float!\n" );
			pPhysObj->SetBuoyancyRatio( 1.0f );
		}
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
inline bool CAI_BaseAviator<BASE_NPC>::OverrideMove( float flInterval )
{
	this->SetGroundEntity( NULL );
	this->Forget( bits_MEMORY_TURNING );

	Vector vecIdeal;
	ComputeIdealPosition( vecIdeal );
	ComputeDirection( vecIdeal );
	ComputeLinearVelocity( flInterval );
	ComputeAngularVelocity( flInterval );
	UpdateAnimations();
	SetPoses( flInterval );

	return true;
}

#ifdef _MSC_VER
template < class BASE_NPC >
inline void CAI_BaseAviator<BASE_NPC>::OffsetGoal( Vector &vecGoal, const Vector &vecDir, float flDistance )
{
	trace_t tr;
	UTIL_TraceHull( vecGoal, vecGoal + vecDir * flDistance, this->GetHullMins(), this->GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
	if ( tr.DidHit() )
	{
		vecGoal = tr.endpos + vecDir * flDistance * ( 1.0f - tr.fraction );
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Keep the goal away from ceilings, floors and the walls between us
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::ValidateGoalPosition( Vector &vecGoal )
{
#ifdef _MSC_VER
	float flDistance = GetCeilingDistance() + this->GetHullMaxs().z;
	OffsetGoal( vecGoal, Vector( 0, 0, 1 ), flDistance );

	flDistance = GetGroundDistance() + fabs( this->GetHullMins().z );
	OffsetGoal( vecGoal, Vector( 0, 0, -1 ), flDistance );

	trace_t tr;
#else
	trace_t tr;
	auto checkOffset = [&]( const Vector &vecDir, float flDistance )
	{
		UTIL_TraceHull( vecGoal, vecGoal + vecDir * flDistance, this->GetHullMins(), this->GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
		if ( tr.DidHit() )
		{
			vecGoal = tr.endpos + vecDir * flDistance * ( 1.0f - tr.fraction );
		}
	};

	float flCeiling = GetCeilingDistance() + NAI_Hull::Maxs( this->GetHullType() ).z;
	checkOffset( Vector( 0, 0, 1 ), flCeiling );

	float flGround = GetGroundDistance() + fabs( NAI_Hull::Mins( this->GetHullType() ).z );
	checkOffset( Vector( 0, 0, -1 ), flGround );
#endif

	UTIL_TraceHull( this->GetAbsOrigin(), vecGoal, this->GetHullMins(), this->GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
	if ( tr.DidHit() )
	{
		vecGoal = tr.endpos + tr.plane.normal * ( this->GetHullMaxs() - this->GetHullMins() ).Length();
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
inline void CAI_BaseAviator<BASE_NPC>::ComputeIdealPosition( Vector &vecIdeal )
{
	if ( this->GetNavigator() && this->GetNavigator()->IsGoalActive() )
	{
		float flTolerance = ( this->GetNavigator()->GetGoalTolerance() != 0.0f ) ? this->GetNavigator()->GetGoalTolerance() : NAI_Hull::Width( this->GetHullType() );

		AI_ProgressFlyPathParams_t params( ( this->GetFlags() & FL_SWIM ) ? MASK_NPCSOLID : ( MASK_NPCSOLID | CONTENTS_WATER ), flTolerance );
		params.SetCurrent( GetCurrentTarget(), false );

		int result = this->GetNavigator()->ProgressFlyPath( params );
		if ( result == AINPP_NO_CHANGE || result == AINPP_ADVANCED )
		{
			vecIdeal = this->GetNavigator()->GetCurWaypointPos();
			if ( this->GetNavigator()->GetGoalType() != GOALTYPE_LOCATION && this->GetNavigator()->GetGoalType() != GOALTYPE_LOCATION_NEAREST_NODE )
				ValidateGoalPosition( vecIdeal );
			return;
		}
		else if ( result == AINPP_COMPLETE )
		{
			this->TaskMovementComplete();
			return;
		}
	}

	if ( this->GetEnemy() && this->GetEnemy()->IsAlive() )
	{
		vecIdeal = this->GetEnemy()->GetAbsOrigin();
	}
	else
	{
		vecIdeal = this->GetAbsOrigin();
	}

	ValidateGoalPosition( vecIdeal );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::ComputeDirection( Vector &vecIdeal )
{
	VectorSubtract( vecIdeal, this->GetAbsOrigin(), m_vecIdealDirection );
	m_flIdealDistance = VectorNormalize( m_vecIdealDirection );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::ComputeIdealAcceleration( Vector &vecAccel )
{
	// Brakes when closer than m_flNearAttackDistance
	float flSpeed = GetSpeed() * std::min( 1.0f, m_flIdealDistance / m_flNearAttackDistance );
	VectorScale( m_vecIdealDirection, flSpeed, vecAccel );
	vecAccel -= this->GetAbsVelocity();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
inline void CAI_BaseAviator<BASE_NPC>::ComputeLinearAcceleration( Vector &vecAccel )
{
	Vector vecIdealAccel;
	ComputeIdealAcceleration( vecIdealAccel );

	Vector vecForward, vecRight, vecUp;
	this->GetVectors( &vecForward, &vecRight, &vecUp );

	vecAccel.x = ClampRange( DotProduct( vecIdealAccel, vecForward ), -GetLinearAccel().x, GetLinearAccel().x );
	vecAccel.y = ClampRange( DotProduct( vecIdealAccel, vecRight ), -GetLinearAccel().y, GetLinearAccel().y );
	vecAccel.z = ClampRange( DotProduct( vecIdealAccel, vecUp ), -GetLinearAccel().z, GetLinearAccel().z );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
inline void CAI_BaseAviator<BASE_NPC>::ComputeLinearVelocity( const Vector &vecAccel, const float &flInterval, Vector &vecVelocity )
{
	Vector vecForward, vecRight, vecUp;
	this->GetVectors( &vecForward, &vecRight, &vecUp );

	vecVelocity = this->GetAbsVelocity();
	vecVelocity += vecForward * vecAccel.x * flInterval;
	vecVelocity += vecRight * vecAccel.y * flInterval;
	vecVelocity += vecUp * vecAccel.z * flInterval;

	if ( vecVelocity.Length() > GetSpeed() )
	{
		VectorNormalize( vecVelocity );
		vecVelocity *= GetSpeed();
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::ComputeLinearVelocity( const float &flInterval )
{
	Vector vecVelocity;
	Vector vecAccel;
	ComputeLinearAcceleration( vecAccel );
	ComputeLinearVelocity( vecAccel, flInterval, vecVelocity );

	ApplyVelocity( vecVelocity );
}

//-----------------------------------------------------------------------------
// Purpose: Slide along whatever we're about to fly into
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::ApplyVelocity( Vector &vecVelocity )
{
	trace_t tr;
	// Looks one second ahead
	UTIL_TraceHull( this->GetAbsOrigin(), this->GetAbsOrigin() + vecVelocity, this->GetHullMins(), this->GetHullMaxs(), MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );

	if ( tr.fraction < 1.0f )
	{
		if ( tr.DidHitWorld() || ( tr.m_pEnt && !( tr.m_pEnt == this->GetEnemy() && gpGlobals->curtime > this->m_flNextAttack ) ) )
		{
			Vector vecNormal;
			if ( !tr.DidHitWorld() )
			{
				vecNormal = CrossProduct( vecVelocity, CrossProduct( vecVelocity, tr.endpos - this->GetAbsOrigin() ) );
				VectorNormalize( vecNormal );
			}
			else
			{
				vecNormal = tr.plane.normal;
			}

			float flFraction = clamp( tr.fraction, 0.1f, 1.0f );
			VectorAdd( vecVelocity, vecNormal * GetLinearAccel() * ( 1.0f - flFraction ), vecVelocity );
		}
	}

	this->SetAbsVelocity( vecVelocity );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::GetFaceDirection( Vector &vecPitchDir, Vector &vecYawDir, Vector &vecRollDir )
{
	if ( GetCurrentTarget() )
	{
		VectorSubtract( GetCurrentTarget()->GetAbsOrigin(), this->GetAbsOrigin(), vecYawDir );
	}
	else
	{
		VectorCopy( m_vecIdealDirection, vecYawDir );
	}
	VectorNormalize( vecYawDir );

	VectorCopy( this->GetAbsVelocity(), vecPitchDir );
	VectorNormalize( vecPitchDir );
	VectorCopy( vecPitchDir, vecRollDir );

	if ( GetCurrentTarget() )
	{
		if ( this->GetAbsOrigin().z > GetCurrentTarget()->GetAbsOrigin().z )
		{
			vecPitchDir *= -1.0f;
		}
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
inline void CAI_BaseAviator<BASE_NPC>::GetAngleLimits( float &flPitch, float &flYaw, float &flRoll )
{
	Vector vecForward, vecRight, vecUp;
	this->GetVectors( &vecForward, &vecRight, &vecUp );

	Vector vecPitchDir, vecYawDir, vecRollDir;
	GetFaceDirection( vecPitchDir, vecYawDir, vecRollDir );

	flPitch = RAD2DEG( asin( DotProduct( vecForward, vecPitchDir ) ) );
#ifdef _MSC_VER
	float flMaxPitch = GetThetaPitchLimit().y;
	float flMinPitch = GetThetaPitchLimit().x;
	flPitch = clamp( flPitch, flMinPitch, flMaxPitch );
#else
	flPitch = clamp( flPitch, GetThetaPitchLimit().x, GetThetaPitchLimit().y );
#endif

	flYaw = ( vecYawDir.x == 0.0f && vecYawDir.y == 0.0f ) ? 0.0f : RAD2DEG( atan2( vecYawDir.y, vecYawDir.x ) );
#ifdef _MSC_VER
	float flMaxYaw = GetThetaYawLimit().y;
	float flMinYaw = GetThetaYawLimit().x;
	flYaw = clamp( flYaw, flMinYaw, flMaxYaw ) + GetYawOffset();
#else
	flYaw = clamp( flYaw, GetThetaYawLimit().x, GetThetaYawLimit().y ) + GetYawOffset();
#endif

	flRoll = RAD2DEG( asin( DotProduct( vecRight, vecRollDir ) ) );
#ifdef _MSC_VER
	float flMaxRoll = GetThetaRollLimit().y;
	float flMinRoll = GetThetaRollLimit().x;
	flRoll = clamp( flRoll, flMinRoll, flMaxRoll );
#else
	flRoll = clamp( flRoll, GetThetaRollLimit().x, GetThetaRollLimit().y );
#endif
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::ComputeAngularVelocity( const float &flInterval )
{
	float flPitch, flYaw, flRoll;
	GetAngleLimits( flPitch, flYaw, flRoll );

	Vector vecJerk;
#ifdef _MSC_VER
	Vector vecAccel;
	vecAccel.x = ( AngleDiff( flPitch, AngleNormalize( this->GetLocalAngles().x ) ) - this->GetLocalAngularVelocity().x * ( flInterval + 0.5f ) )
		* 2.0f / ( ( flInterval + 0.5f ) * ( flInterval + 0.5f ) );
	vecJerk.x = clamp( ( ClampRange( vecAccel.x, -GetMaxAngularAccel().x, GetMaxAngularAccel().x ) - m_vecUnknown18.x ) / flInterval, -1000.0f, 1000.0f );

	vecAccel.y = ( AngleDiff( flYaw, AngleNormalize( this->GetLocalAngles().y ) ) - this->GetLocalAngularVelocity().y * ( flInterval + 0.5f ) )
		* 2.0f / ( ( flInterval + 0.5f ) * ( flInterval + 0.5f ) );
	vecJerk.y = clamp( ( ClampRange( vecAccel.y, -GetMaxAngularAccel().y, GetMaxAngularAccel().y ) - m_vecUnknown18.y ) / flInterval, -1000.0f, 1000.0f );

	vecAccel.z = ( AngleDiff( flRoll, AngleNormalize( this->GetLocalAngles().z ) ) - this->GetLocalAngularVelocity().z * ( flInterval + 0.5f ) )
		* 2.0f / ( ( flInterval + 0.5f ) * ( flInterval + 0.5f ) );
	vecJerk.z = clamp( ( ClampRange( vecAccel.z, -GetMaxAngularAccel().z, GetMaxAngularAccel().z ) - m_vecUnknown18.z ) / flInterval, -1000.0f, 1000.0f );
#else
	float flDelta = AngleDiff( flPitch, AngleNormalize( this->GetLocalAngles().x ) );
	float flTime = flInterval + 0.5f;
	float flAccel = ( 2.0f / ( flTime * flTime ) ) * ( flDelta - flTime * this->GetLocalAngularVelocity().x );
	flAccel = clamp( flAccel, -GetMaxAngularAccel().x, GetMaxAngularAccel().x );
	vecJerk.x = clamp( ( flAccel - m_vecUnknown18.x ) / flInterval, -1000.0f, 1000.0f );

	flDelta = AngleDiff( flYaw, AngleNormalize( this->GetLocalAngles().y ) );
	flTime = flInterval + 0.5f;
	flAccel = ( 2.0f / ( flTime * flTime ) ) * ( flDelta - flTime * this->GetLocalAngularVelocity().y );
	flAccel = clamp( flAccel, -GetMaxAngularAccel().y, GetMaxAngularAccel().y );
	vecJerk.y = clamp( ( flAccel - m_vecUnknown18.y ) / flInterval, -1000.0f, 1000.0f );

	flDelta = AngleDiff( flRoll, AngleNormalize( this->GetLocalAngles().z ) );
	flTime = flInterval + 0.5f;
	flAccel = ( 2.0f / ( flTime * flTime ) ) * ( flDelta - flTime * this->GetLocalAngularVelocity().z );
	flAccel = clamp( flAccel, -GetMaxAngularAccel().z, GetMaxAngularAccel().z );
	vecJerk.z = clamp( ( flAccel - m_vecUnknown18.z ) / flInterval, -1000.0f, 1000.0f );
#endif

	// Aims to face the right way in about half a second. The turning force itself changes by at most 1000 deg/s^3, which
	// is what makes turns look smooth.
	m_vecUnknown18 += vecJerk * flInterval;

	QAngle angVelocity;
	angVelocity.x = m_vecUnknown18.x * flInterval + this->GetLocalAngularVelocity().x;
	angVelocity.y = m_vecUnknown18.y * flInterval + this->GetLocalAngularVelocity().y;
	angVelocity.z = m_vecUnknown18.z * flInterval + this->GetLocalAngularVelocity().z;
	angVelocity.x = ClampRange( angVelocity.x, GetVelPitchLimit().x, GetVelPitchLimit().y );
	angVelocity.y = ClampRange( angVelocity.y, GetVelYawLimit().x, GetVelYawLimit().y );
	angVelocity.z = ClampRange( angVelocity.z, GetVelRollLimit().x, GetVelRollLimit().y );

	this->SetLocalAngularVelocity( angVelocity );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
void CAI_BaseAviator<BASE_NPC>::UpdateAnimations( void )
{
	if ( this->GetActivity() == ACT_IDLE && this->GetNavigator() && this->GetNavigator()->IsGoalActive() && this->GetNavigator()->GetMovementActivity() != ACT_INVALID )
	{
		this->SetIdealActivity( this->GetNavigator()->GetMovementActivity() );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
float CAI_BaseAviator<BASE_NPC>::GetSpeedRatio( void )
{
	return this->GetAbsVelocity().Length() / GetSpeed();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
float CAI_BaseAviator<BASE_NPC>::GetMaxSpeedRatio( void )
{
	return this->GetAbsVelocity().Length() / GetMaxSpeed();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class BASE_NPC >
CBaseEntity *CAI_BaseAviator<BASE_NPC>::GetCurrentTarget( void )
{
	// IsValid stays true after the entity is removed. This then returns NULL, not the enemy.
	if ( m_hCurTarget.IsValid() )
		return m_hCurTarget.Get();

	return this->GetEnemy();
}

#endif // AI_BASEAVIATOR_H
