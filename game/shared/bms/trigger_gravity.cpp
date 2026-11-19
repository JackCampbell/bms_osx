//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Trigger that sets the gravity of players inside it
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "triggers.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

class CTriggerGravity : public CBaseTrigger
{
public:
	DECLARE_CLASS( CTriggerGravity, CBaseTrigger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CTriggerGravity();

	virtual void	Spawn( void );
	virtual int		UpdateTransmitState( void );
	virtual void	Touch( CBaseEntity *pOther );
	virtual void	EndTouch( CBaseEntity *pOther );

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flGravity );
};

IMPLEMENT_SERVERCLASS_ST( CTriggerGravity, DT_TriggerGravity )
	SendPropFloat( SENDINFO( m_flGravity ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CTriggerGravity )
END_DATADESC()

LINK_ENTITY_TO_CLASS( trigger_gravity, CTriggerGravity );

void CTriggerGravity::Spawn( void )
{
	BaseClass::Spawn();
	InitTrigger();
}

int CTriggerGravity::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_PVSCHECK );
}

void CTriggerGravity::EndTouch( CBaseEntity *pOther )
{
	BaseClass::EndTouch( pOther );

	if ( pOther->IsPlayer() )
	{
		pOther->SetGravity( 1.0f );
	}
}

void CTriggerGravity::Touch( CBaseEntity *pOther )
{
	if ( pOther->IsPlayer() )
	{
		pOther->SetGravity( GetGravity() );
	}
}

CTriggerGravity::CTriggerGravity()
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetPredictionEligible( true );
	}
}

#endif // !CLIENT_DLL
