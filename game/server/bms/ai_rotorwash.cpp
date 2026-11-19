//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Rotor wash component for helicopters.
//
//=============================================================================//

#include "cbase.h"
#include "ai_rotorwash.h"
#include "saverestore_utlvector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC_NO_BASE( washentity_t )
	DEFINE_FIELD( hEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( flWashStartTime, FIELD_TIME ),
END_DATADESC()

BEGIN_SIMPLE_DATADESC( CAI_RotorWash )
	DEFINE_UTLVECTOR( m_hEntitiesPushedByWash, FIELD_EMBEDDED ),
	DEFINE_FIELD( m_flEntSearchTime, FIELD_TIME ),
	DEFINE_FIELD( m_hRotorWash, FIELD_EHANDLE ),
END_DATADESC()

CAI_RotorWash::CAI_RotorWash()
{
	m_flEntSearchTime = 0;
	m_flRadius = 0;
	m_flPushForce = 0;
	m_flPushForceMax = 0;
}

CAI_RotorWash::~CAI_RotorWash()
{
}

void CAI_RotorWash::Init( CAI_BaseNPC *pOuter )
{
	SetOuter( pOuter );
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
}

void CAI_RotorWash::StopRotorWash( void )
{
}

void CAI_RotorWash::Transmit( CCheckTransmitInfo *pInfo, bool bAlways )
{
}

bool CAI_RotorWash::DidPush( washentity_t *pWash, const Vector &vecForce )
{
	return false;
}

void CAI_RotorWash::PhysicsPush( void )
{
}

void CAI_RotorWash::Update( void )
{
}

//-----------------------------------------------------------------------------
// CAI_MotorTracks (stub bodies; retail compiles them in this TU)
//-----------------------------------------------------------------------------
int ACT_GESTURE_RIGHT_FORWARD;
int ACT_GESTURE_LEFT_FORWARD;
int ACT_GESTURE_RIGHT_BACKWARD;
int ACT_GESTURE_LEFT_BACKWARD;

CAI_MotorTracks::CAI_MotorTracks( CAI_BaseNPC *pOuter ) : CAI_Motor( pOuter )
{
	m_flLeftTrackRate = 0;
	m_flRightTrackRate = 0;
	m_flUnknown68 = 0;
	m_flUnknown6C = 0;
}

void CAI_MotorTracks::ResetMoveCalculations()
{
	BaseClass::ResetMoveCalculations();
}

void CAI_MotorTracks::UpdateYaw( int speed )
{
	BaseClass::UpdateYaw( speed );
}

AIMotorMoveResult_t CAI_MotorTracks::MoveGroundExecute( const AILocalMoveGoal_t &move, AIMoveTrace_t *pTraceResult )
{
	AIMotorMoveResult_t result = BaseClass::MoveGroundExecute( move, pTraceResult );
	if ( result == AIMR_CHANGE_TYPE )
	{
		m_flLeftTrackRate = 0.8f;
		m_flRightTrackRate = 0.8f;
	}
	UpdateMovementGestures();
	return result;
}

void CAI_MotorTracks::UpdateMovementGestures()
{
}

int CAI_MotorTracks::GetOrCreateLayer( Activity activity )
{
	return -1;
}
