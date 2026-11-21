//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ground movement of the BotAI bots (derived from NextBotGroundLocomotion)
//
//=============================================================================//

#ifndef GROUNDBOTAILOCOMOTION_H
#define GROUNDBOTAILOCOMOTION_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAILocoMotion.h"
#include "nav_mesh.h"

class CBotAI;

struct SBotAIGroundLocomotionParams : public SBotAILocomotionParams
{
	float m_flRunSpeed;
	float m_flWalkSpeed;
};

class CGroundLocomotionCollisionTraceFilter : public CTraceFilterSimple
{
public:
	CGroundLocomotionCollisionTraceFilter( INextBot *me, const IHandleEntity *passentity, int collisionGroup ) : CTraceFilterSimple( passentity, collisionGroup )
	{
		m_me = me;
	}

	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		if ( CTraceFilterSimple::ShouldHitEntity( pServerEntity, contentsMask ) )
		{
			CBaseEntity *entity = EntityFromEntityHandle( pServerEntity );

			// don't collide with ourself or with the actors we can block movement of
			if ( entity && m_me->IsSelf( entity ) )
				return false;

			return m_me->GetLocomotionInterface()->ShouldCollideWith( entity );
		}

		return false;
	}

	INextBot *m_me;
};

class CGroundBotAILocomotion : public CBotAILocomotion
{
public:
	DECLARE_CLASS( CGroundBotAILocomotion, CBotAILocomotion );

	CGroundBotAILocomotion( const SBotAIGroundLocomotionParams &params );
	virtual ~CGroundBotAILocomotion();

	virtual void OnLeaveGround( CBaseEntity *ground );
	virtual void OnLandOnGround( CBaseEntity *ground );
	virtual void OnContact( CBaseEntity *other, CGameTrace *result = NULL );
	virtual void OnMoveToSuccess( const Path *path );
	virtual void OnMoveToFailure( const Path *path, MoveToFailureType reason );
	virtual void OnAnimationActivityComplete( int activity );
	virtual void OnNavAreaChanged( CNavArea *newArea, CNavArea *oldArea );

	virtual void Reset( void );
	virtual void Update( void );

	virtual void Approach( const Vector &pos, float goalWeight = 1.0f );
	virtual void DriveTo( const Vector &pos );

	virtual bool ClimbUpToLedge( const Vector &landingGoal, const Vector &landingForward, const CBaseEntity *obstacle );
	virtual void JumpAcrossGap( const Vector &landingGoal, const Vector &landingForward );
	virtual void Jump( void );
	virtual bool IsClimbingOrJumping( void ) const;
	virtual bool IsClimbingUpToLedge( void ) const;
	virtual bool IsJumpingAcrossGap( void ) const;

	virtual void Run( void );
	virtual void Walk( void );
	virtual void Stop( void );
	virtual bool IsRunning( void ) const;
	virtual void SetDesiredSpeed( float speed );
	virtual float GetDesiredSpeed( void ) const;

	virtual float GetSpeedLimit( void ) const;

	virtual bool IsOnGround( void ) const;
	virtual CBaseEntity *GetGround( void ) const;
	virtual const Vector &GetGroundNormal( void ) const;

	virtual void ClimbLadder( const CNavLadder *ladder, const CNavArea *dismountGoal );
	virtual void DescendLadder( const CNavLadder *ladder, const CNavArea *dismountGoal );
	virtual bool IsUsingLadder( void ) const;
	virtual bool IsAscendingOrDescendingLadder( void ) const;

	virtual void FaceTowards( const Vector &target );

	virtual void SetDesiredLean( const QAngle &lean );
	virtual const QAngle &GetDesiredLean( void ) const;

	virtual const Vector &GetFeet( void ) const;

	virtual float GetStepHeight( void ) const;
	virtual float GetMaxJumpHeight( void ) const;
	virtual float GetDeathDropHeight( void ) const;

	virtual float GetRunSpeed( void ) const;
	virtual float GetWalkSpeed( void ) const;

	virtual const Vector &GetVelocity( void ) const;

	virtual bool IsAreaTraversable( const CNavArea *baseArea ) const;
	virtual bool IsEntityTraversable( CBaseEntity *obstacle, TraverseWhenType when = EVENTUALLY ) const;

	virtual void SetAcceleration( const Vector &accel );
	virtual void SetVelocity( const Vector &vel );

	virtual float GetGroundAcceleration( void ) const;
	virtual float GetYawRate( void ) const;
	virtual const Vector &GetMoveVector( void ) const;

private:
	void UpdatePosition( const Vector &newPos );
	void UpdateGroundConstraint( void );
	Vector ResolveBotAICollisions( const Vector &pos );
	Vector ResolveCollision( const Vector &from, const Vector &to, int recursionLimit );
	bool DetectCollision( trace_t *pTrace, int &nDestructionAllowed, const Vector &from, const Vector &to, const Vector &vecMins, const Vector &vecMaxs );
	void ApplyAccumulatedApproach( void );
	bool DidJustJump( void ) const;
	bool TraverseLadder( void );

	Vector m_velocity;

	CBotAI *m_nextBot;

	Vector m_priorPos;
	Vector m_lastValidPos;

	Vector m_acceleration;

	float m_desiredSpeed;
	float m_actualSpeed;

	float m_flRunSpeed;
	float m_flWalkSpeed;

	float m_forwardLean;
	float m_sideLean;
	QAngle m_desiredLean;

	bool m_isJumping;
	bool m_isJumpingAcrossGap;
	EHANDLE m_ground;
	Vector m_groundNormal;
	bool m_isClimbingUpToLedge;
	Vector m_ledgeJumpGoalPos;
	bool m_isUsingFullFeetTrace;

	const CNavLadder *m_ladder;
	const CNavArea *m_ladderDismountGoal;
	bool m_isGoingUpLadder;

	CountdownTimer m_inhibitObstacleAvoidanceTimer;

	CountdownTimer m_wiggleTimer;
	NavRelativeDirType m_wiggleDirection;

	mutable Vector m_eyePos;

	Vector m_moveVector;
	float m_moveYaw;

	Vector m_accumApproachVectors;
	float m_accumApproachWeights;
	bool m_bRecomputePostureOnCollision;

	CountdownTimer m_ignorePhysicsPropTimer;
	EHANDLE m_ignorePhysicsProp;
};

#endif // GROUNDBOTAILOCOMOTION_H
