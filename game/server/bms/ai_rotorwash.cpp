//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Rotor wash component for helicopters.
//
//=============================================================================//

#include "cbase.h"
#include "ai_rotorwash.h"
#include "ai_basenpc.h"
#include "saverestore_utlvector.h"
#include "effects.h"
#include "rotorwash.h"
#include "rope.h"
#include "physics.h"
#include "physicscachesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_NOROTORWASH			( 1 << 17 )

#define ROTORWASH_ALTITUDE		1024.0f
#define ROTORWASH_MAX_MASS		300
#define ROTORWASH_MAX_OBJECTS	6

BEGIN_SIMPLE_DATADESC( CAI_RotorWash )
	DEFINE_UTLVECTOR( m_hEntitiesPushedByWash, FIELD_EMBEDDED ),
	DEFINE_FIELD( m_flEntSearchTime, FIELD_TIME ),
	DEFINE_FIELD( m_hRotorWash, FIELD_EHANDLE ),
END_DATADESC()

BEGIN_DATADESC_NO_BASE( washentity_t )
	DEFINE_FIELD( hEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( flWashStartTime, FIELD_TIME ),
END_DATADESC()

CAI_RotorWash::CAI_RotorWash()
{
	m_hRotorWash = NULL;
}

CAI_RotorWash::~CAI_RotorWash()
{
}

void CAI_RotorWash::Init( CAI_BaseNPC *pOuter )
{
	SetOuter( pOuter );
	m_flRadius = 256;
	m_flPushForce = 30;
	m_flPushForceMax = 40;
	m_flEntSearchTime = gpGlobals->curtime + 0.5f;
}

void CAI_RotorWash::SetRadius( float flRadius )
{
	m_flRadius = flRadius;
}

void CAI_RotorWash::SetPushForce( float flPushForce, float flPushForceMax )
{
	m_flPushForce = flPushForce;
	m_flPushForceMax = flPushForceMax;
}

void CAI_RotorWash::StartRotorWash( void )
{
	StopRotorWash();

	if ( GetOuter() && !GetOuter()->HasSpawnFlags( SF_NOROTORWASH ) )
	{
		m_hRotorWash = CreateRotorWashEmitter( GetOuter()->GetAbsOrigin(), GetOuter()->GetAbsAngles(), GetOuter(), ROTORWASH_ALTITUDE );
	}

	m_flEntSearchTime = gpGlobals->curtime;
}

void CAI_RotorWash::StopRotorWash( void )
{
	if ( m_hRotorWash )
	{
		UTIL_Remove( m_hRotorWash );
		m_hRotorWash = NULL;
	}
}

void CAI_RotorWash::Transmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
	if ( m_hRotorWash )
	{
		m_hRotorWash->SetTransmit( pInfo, bAlways );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Push a physics object in our wash. Return false if it's now out of our wash
//-----------------------------------------------------------------------------
bool CAI_RotorWash::DidPush( washentity_t *pWash, const Vector &vecWashOrigin )
{
	if ( !pWash || !pWash->hEntity.Get() )
		return false;

	// Make sure the entity is still within our wash's radius
	CBaseEntity *pEntity = pWash->hEntity;

	// This can happen because we can dynamically turn this flag on and off
	if ( pEntity->IsEFlagSet( EFL_NO_ROTORWASH_PUSH ))
		return false;

	Vector vecToSpot = ( pEntity->BodyTarget( vecWashOrigin ) - vecWashOrigin );
	vecToSpot.z = 0;
	float flDist = vecToSpot.NormalizeInPlace();
	if ( flDist > m_flRadius )
		return false;

	IRotorWashShooter *pShooter = GetRotorWashShooter( pEntity );
	IPhysicsObject *pPhysObject = pEntity->VPhysicsGetObject();

	float flPushTime = (gpGlobals->curtime - pWash->flWashStartTime);
	flPushTime = clamp( flPushTime, 0, 1.0f );
	float flWashAmount = RemapVal( flPushTime, 0, 1.0f, m_flPushForce, m_flPushForceMax );

	if ( pShooter )
	{
		Vector vecForce = (0.015f / 0.1f) * flWashAmount * vecToSpot * phys_pushscale.GetFloat();
		pEntity = pShooter->DoWashPush( pWash->flWashStartTime, vecForce );
		if ( !pEntity )
			return true;

		washentity_t Wash;
		Wash.hEntity = pEntity;
		Wash.flWashStartTime = pWash->flWashStartTime;
		m_hEntitiesPushedByWash.AddToTail( Wash );
	}

	if ( !pPhysObject )
		return ( pShooter != NULL );

	if ( pPhysObject->GetGameFlags() & FVPHYSICS_PLAYER_HELD )
		return false;

	// Push it away from the center of the wash
	float flMass = pPhysObject->GetMass();
	flMass = Min( flMass, 30.0f );

	Vector vecForce = (0.015f / 0.1f) * flWashAmount * flMass * vecToSpot * phys_pushscale.GetFloat();
	pEntity->VPhysicsTakeDamage( CTakeDamageInfo( GetOuter(), GetOuter(), vecForce, vecWashOrigin, flWashAmount, DMG_BLAST ) );

	// If we've pushed this thing for some time, remove it to give us a chance to find lighter things nearby
	if ( flPushTime > 2.0 )
		return false;

	return true;
}

void CAI_RotorWash::PhysicsPush( void )
{
	CBaseEntity *pEntity = NULL;
	trace_t tr;

	// First, trace down and find out where the was is hitting the ground
	UTIL_TraceLine( GetOuter()->GetAbsOrigin(), GetOuter()->GetAbsOrigin() + Vector( 0, 0, -ROTORWASH_ALTITUDE ), (MASK_SOLID_BRUSHONLY|CONTENTS_WATER), NULL, COLLISION_GROUP_NONE, &tr );
	// Always raise the physics origin a bit
	Vector vecPhysicsOrigin = tr.endpos + Vector( 0, 0, 64 );

	// Push entities that we've pushed before, and are still within range
	// Walk backwards because they may be removed if they're now out of range
	int iCount = m_hEntitiesPushedByWash.Count();
	for ( int i = (iCount-1); i >= 0; i-- )
	{
		if ( !DidPush( &(m_hEntitiesPushedByWash[i]), vecPhysicsOrigin ) )
		{
			// Out of range now, so remove
			m_hEntitiesPushedByWash.Remove(i);
		}
	}

	if ( m_flEntSearchTime > gpGlobals->curtime )
		return;

	// Any spare slots?
	if ( m_hEntitiesPushedByWash.Count() >= ROTORWASH_MAX_OBJECTS )
		return;

	// Find the lightest physics entity below us and add it to our list to push around
	CBaseEntity *pLightestEntity = NULL;
	float flLightestMass = 9999;
	while ( ( pEntity = g_PhysicsCacheSystem.FindTargetsInRadius( pEntity, vecPhysicsOrigin, m_flRadius ) ) != NULL )
	{
		if ( pEntity->IsEFlagSet( EFL_NO_ROTORWASH_PUSH ))
			continue;

		IRotorWashShooter *pShooter = GetRotorWashShooter( pEntity );

		// Make sure it's not already in our wash
		bool bAlreadyPushing = false;
		for ( int i = 0; i < m_hEntitiesPushedByWash.Count(); i++ )
		{
			if ( m_hEntitiesPushedByWash[i].hEntity == pEntity )
			{
				bAlreadyPushing = true;
				break;
			}
		}
		if ( bAlreadyPushing )
			continue;

		float flMass = pShooter ? 1.0f : FLT_MAX;
		if ( !pShooter )
		{
			// Don't try to push anything too big
			IPhysicsObject *pPhysObject = pEntity->VPhysicsGetObject();
			if ( pPhysObject )
			{
				flMass = pPhysObject->GetMass();
				if ( flMass > ROTORWASH_MAX_MASS )
					continue;

				if ( pPhysObject->GetGameFlags() & FVPHYSICS_PLAYER_HELD )
					continue;
			}
		}

		// Ignore anything bigger than the one we've already found
		if ( flMass > flLightestMass )
			continue;

		Vector vecSpot;
		vecSpot = pEntity->BodyTarget( vecPhysicsOrigin );

		// Don't push things too far below our starting point (helps reduce through-roof cases w/o doing a trace)
		if ( fabs( vecSpot.z - vecPhysicsOrigin.z ) > 96 )
			continue;

		Vector vecToSpot = ( vecSpot - vecPhysicsOrigin );
		vecToSpot.z = 0;
		float flDist = VectorNormalize( vecToSpot );
		if ( flDist > m_flRadius )
			continue;

		flLightestMass = flMass;
		pLightestEntity = pEntity;

		washentity_t Wash;
		Wash.hEntity = pLightestEntity;
		Wash.flWashStartTime = gpGlobals->curtime;
		m_hEntitiesPushedByWash.AddToTail( Wash );

		// Can we fit more after adding this one? No? Then we are done.
		if ( m_hEntitiesPushedByWash.Count() >= ROTORWASH_MAX_OBJECTS )
			break;
	}
}

void CAI_RotorWash::Update( void )
{
	// Shake any ropes nearby
	if ( random->RandomInt( 0, 2 ) == 0 )
	{
		CRopeKeyframe::ShakeRopes( GetOuter()->GetAbsOrigin(), ROTORWASH_ALTITUDE, 128 );
	}

	if ( GetOuter() && !GetOuter()->HasSpawnFlags( SF_NOROTORWASH ) )
	{
		PhysicsPush();

		if ( m_flEntSearchTime < gpGlobals->curtime )
		{
			// Only push every half second
			m_flEntSearchTime = gpGlobals->curtime + 0.5f;
		}
	}
}

//-----------------------------------------------------------------------------
// CAI_MotorTracks (retail compiles them in this TU)
//-----------------------------------------------------------------------------
int ACT_GESTURE_RIGHT_FORWARD;
int ACT_GESTURE_LEFT_FORWARD;
int ACT_GESTURE_RIGHT_BACKWARD;
int ACT_GESTURE_LEFT_BACKWARD;

void CAI_MotorTracks::ResetMoveCalculations()
{
	m_flLeftTrackRate = 0;
	m_flRightTrackRate = 0;
	m_flLeftTurnRate = 0;
	m_flRightTurnRate = 0;
	UpdateMovementGestures();
}

CAI_MotorTracks::CAI_MotorTracks( CAI_BaseNPC *pOuter ) : CAI_Motor( pOuter )
{
}

void CAI_MotorTracks::UpdateMovementGestures()
{
	float flRight = clamp( m_flRightTurnRate + m_flRightTrackRate, -1.0f, 1.0f );
	if ( flRight >= 0 )
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_RIGHT_BACKWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_RIGHT_FORWARD ), flRight );
	}
	else
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_RIGHT_FORWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_RIGHT_BACKWARD ), -flRight );
	}

	float flLeft = clamp( m_flLeftTurnRate + m_flLeftTrackRate, -1.0f, 1.0f );
	if ( flLeft >= 0 )
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_LEFT_BACKWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_LEFT_FORWARD ), flLeft );
	}
	else
	{
		GetOuter()->RemoveGesture( (Activity)ACT_GESTURE_LEFT_FORWARD );
		GetOuter()->SetLayerPlaybackRate( GetOrCreateLayer( (Activity)ACT_GESTURE_LEFT_BACKWARD ), -flLeft );
	}

	if ( flLeft == 0 && flRight == 0 )
		StopMovingSounds();
	else
		PlayMovingSounds();
}

void CAI_MotorTracks::UpdateYaw( int speed )
{
	if ( IsYawLocked() )
		return;

	GetOuter()->SetUpdatedYaw();

	float yawSpeed = ( speed < 0 ) ? GetYawSpeed() : speed;

	float flMaxYawSpeed = GetOuter()->MaxYawSpeed();
#ifdef _MSC_VER
	float flLastThink = GetOuter()->GetLastThink();
	float dt = gpGlobals->curtime - flLastThink;
	float newYaw = AI_ClampYaw( yawSpeed, GetLocalAngles().y, GetIdealYaw(), dt );
	QAngle angles( 0, newYaw, 0 );
	SetLocalAngles( angles );
#else
	float newYaw = AI_ClampYaw( yawSpeed, GetLocalAngles().y, GetIdealYaw(), gpGlobals->curtime - GetOuter()->GetLastThink() );
	SetLocalAngles( QAngle( 0, newYaw, 0 ) );
#endif

	if ( GetOuter()->FacingIdeal() )
	{
		m_flLeftTurnRate = 0;
		m_flRightTurnRate = 0;
	}
	else
	{
		float flRate = ( yawSpeed / flMaxYawSpeed ) * 0.45f;
		if ( DeltaIdealYaw() <= 0 )
		{
			m_flRightTurnRate = -flRate;
			m_flLeftTurnRate = flRate;
		}
		else
		{
			m_flRightTurnRate = flRate;
			m_flLeftTurnRate = -flRate;
		}
	}

	UpdateMovementGestures();
}

int CAI_MotorTracks::GetOrCreateLayer( Activity activity )
{
	int iLayer = GetOuter()->FindGestureLayer( activity );
	if ( iLayer == -1 )
	{
		iLayer = GetOuter()->AddGesture( activity );
		GetOuter()->SetLayerDuration( iLayer, FLT_MAX );
		GetOuter()->SetLayerLooping( iLayer, true );
	}
	return iLayer;
}

AIMotorMoveResult_t CAI_MotorTracks::MoveGroundExecute( const AILocalMoveGoal_t &move, AIMoveTrace_t *pTraceResult )
{
	AIMotorMoveResult_t result = BaseClass::MoveGroundExecute( move, pTraceResult );
	float flRate = ( result == AIMR_CHANGE_TYPE ) ? 0.8f : 0.0f;
	m_flLeftTrackRate = flRate;
	m_flRightTrackRate = flRate;
	UpdateMovementGestures();
	return result;
}
