//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Trigger that sets the gravity of players inside it, and only players. The key "gravity" multiplies
//			sv_gravity: 0.5 is half. 0 counts as normal gravity, use a tiny number such as 0.01 for almost none.
//
//=============================================================================//

#include "cbase.h"

#ifndef CLIENT_DLL
#include "triggers.h"
#else
#include "c_triggers.h"
#endif
#line 12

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

#ifdef CLIENT_DLL

extern ConVar cl_predicttriggers;

class C_TriggerGravity : public C_BaseTrigger
{
public:
	DECLARE_CLASS( C_TriggerGravity, C_BaseTrigger );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	C_TriggerGravity();

	virtual bool	PredictionErrorShouldResetLatchedForAllPredictables( void );
	virtual bool	ShouldPredict( void );
	virtual C_BasePlayer *GetPredictionOwner( void );
	virtual void	UpdatePartitionListEntry( void );
	virtual void	Touch( C_BaseEntity *pOther );
	virtual void	EndTouch( C_BaseEntity *pOther );

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flGravity );
};

IMPLEMENT_CLIENTCLASS( C_TriggerGravity, DT_TriggerGravity, CTriggerGravity )

BEGIN_RECV_TABLE( C_TriggerGravity, DT_TriggerGravity )
	RecvPropFloat( RECVINFO( m_flGravity ) ),
END_RECV_TABLE()

#define CTriggerGravity C_TriggerGravity

BEGIN_DATADESC( CTriggerGravity )
END_DATADESC()

BEGIN_PREDICTION_DATA( CTriggerGravity )
END_PREDICTION_DATA()
#undef CTriggerGravity

LINK_ENTITY_TO_CLASS( trigger_gravity, C_TriggerGravity );

bool C_TriggerGravity::PredictionErrorShouldResetLatchedForAllPredictables( void )
{
	return false;
}

bool C_TriggerGravity::ShouldPredict( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		C_BasePlayer *pOwner = GetPredictionOwner();
		if ( pOwner && pOwner->IsLocalPlayer() )
			return true;
	}

	return BaseClass::ShouldPredict();
}

C_BasePlayer *C_TriggerGravity::GetPredictionOwner( void )
{
	if ( g_pGameRules->IsMultiplayer() )
		return C_BasePlayer::GetLocalPlayer();

	return NULL;
}

void C_TriggerGravity::UpdatePartitionListEntry( void )
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		partition->RemoveAndInsert( PARTITION_CLIENT_SOLID_EDICTS | PARTITION_CLIENT_RESPONSIVE_EDICTS | PARTITION_CLIENT_NON_STATIC_EDICTS, PARTITION_CLIENT_TRIGGER_ENTITIES, CollisionProp()->GetPartitionHandle() );
		return;
	}

	BaseClass::UpdatePartitionListEntry();
}

void C_TriggerGravity::Touch( C_BaseEntity *pOther )
{
	if ( pOther->IsPlayer() )
	{
		if ( GetPredictable() && pOther->GetPredictable() && cl_predicttriggers.GetBool() )
		{
			pOther->SetGravity( GetGravity() );
		}
	}
}

void C_TriggerGravity::EndTouch( C_BaseEntity *pOther )
{
	if ( GetPredictable() && pOther->GetPredictable() && cl_predicttriggers.GetBool() )
	{
		BaseClass::EndTouch( pOther );

		if ( pOther->IsPlayer() )
		{
			pOther->SetGravity( 1.0f );
		}
	}
}

C_TriggerGravity::C_TriggerGravity()
{
	if ( g_pGameRules->IsMultiplayer() )
	{
		SetPredictionEligible( true );
	}
}

#endif // CLIENT_DLL
