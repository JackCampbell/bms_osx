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
