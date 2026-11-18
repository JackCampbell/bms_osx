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

//-----------------------------------------------------------------------------
// Retail layout: 0x2c bytes after BASE_NPC (0xe38-0xe64 on CAI_BaseNPC,
// 0xed8-0xf04 on CAI_TrackPather). New virtuals in retail vtable order.
//-----------------------------------------------------------------------------
template < class BASE_NPC >
class CAI_BaseAviator : public BASE_NPC
{
	typedef BASE_NPC BaseClass;

public:
	virtual void	Spawn( void )										{ BaseClass::Spawn(); }
	virtual void	Event_Killed( const CTakeDamageInfo &info )			{ BaseClass::Event_Killed( info ); }
	virtual bool	OverrideMove( float flInterval )					{ return BaseClass::OverrideMove( flInterval ); }

	virtual float	GetCeilingDistance( void )							{ return 0.0f; }
	virtual float	GetGroundDistance( void )							{ return 0.0f; }
	virtual void	ValidateGoalPosition( Vector &vecGoal )				{ }
	virtual void	ComputeIdealPosition( Vector &vecIdeal )			{ }
	virtual void	ComputeDirection( Vector &vecDir )					{ }
	virtual void	ComputeIdealAcceleration( Vector &vecAccel )		{ }
	virtual void	ComputeLinearAcceleration( Vector &vecAccel )		{ }
	virtual void	ComputeLinearVelocity( const Vector &vecAccel, const float &flInterval, Vector &vecVelocity ) { }
	virtual void	ComputeLinearVelocity( const float &flInterval )	{ }
	virtual void	ApplyVelocity( Vector &vecVelocity )				{ }
	virtual void	GetFaceDirection( Vector &vecForward, Vector &vecRight, Vector &vecUp ) { }
	virtual void	GetAngleLimits( float &flPitch, float &flYaw, float &flRoll ) { }
	virtual void	ComputeAngularVelocity( const float &flInterval )	{ }
	virtual void	UpdateAnimations( void )							{ }
	virtual void	SetPoses( const float &flInterval )					{ }
	virtual float	GetSpeed( void )									{ return m_flSpeed; }
	virtual void	SetSpeed( float flSpeed )							{ m_flSpeed = flSpeed; }
	virtual float	GetSpeedRatio( void )								{ return 0.0f; }
	virtual float	GetMaxSpeedRatio( void )							{ return 0.0f; }
	virtual CBaseEntity *GetCurrentTarget( void )
	{
		if ( m_hCurTarget.ToInt() == INVALID_EHANDLE_INDEX )
			return this->GetEnemy();
		return m_hCurTarget.Get();
	}
	virtual float	GetYawOffset( void )								{ return 0.0f; }
	virtual float	GetMaxSpeed( void )									{ return 0.0f; }
	virtual Vector	GetLinearAccel( void )								{ return vec3_origin; }
	virtual Vector2D GetThetaPitchLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetThetaYawLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetThetaRollLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelPitchLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelYawLimit( void )								{ return Vector2D( -360, 360 ); }
	virtual Vector2D GetVelRollLimit( void )							{ return Vector2D( -360, 360 ); }
	virtual Vector	GetMaxAngularAccel( void )							{ return vec3_origin; }

protected:
	Vector			m_vecUnknown00;			// +0x00 (names unknown)
	float			m_flUnknown0C;			// +0x0c
	float			m_flNearAttackDistance;	// +0x10
	float			m_flFarAttackDistance;	// +0x14
	Vector			m_vecUnknown18;			// +0x18
	float			m_flSpeed;				// +0x24
	EHANDLE			m_hCurTarget;			// +0x28
};

#endif // AI_BASEAVIATOR_H
