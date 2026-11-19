//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Wall-mounted health charger
//
//=============================================================================//

#include "cbase.h"
#include "bm_basecharger.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

ConVar sk_charger_health_rate( "sk_charger_health_rate", "1", 0 );

class CItem_HealthCharger : public CBaseCharger
{
public:
	DECLARE_CLASS( CItem_HealthCharger, CBaseCharger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CItem_HealthCharger()
	{
		m_flPartialCharge = 0.0f;
	}

	virtual void	Precache( void );
	virtual bool	ChargeEntity( CBaseEntity *pEntity );
	virtual void	ChargeSound( void );
	virtual void	DenySound( void );
	virtual void	SelectModel( void );

private:
	float			m_flPartialCharge;
};

LINK_ENTITY_TO_CLASS( item_healthcharger, CItem_HealthCharger );

BEGIN_DATADESC( CItem_HealthCharger )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CItem_HealthCharger, DT_Item_HealthCharger )
END_SEND_TABLE()

void CItem_HealthCharger::Precache( void )
{
	BaseClass::Precache();

	PrecacheScriptSound( "item_healthcharger.Deny" );
	PrecacheScriptSound( "item_healthcharger.Start" );
}

bool CItem_HealthCharger::ChargeEntity( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->IsPlayer() )
		return false;

	if ( pEntity->GetHealth() >= pEntity->GetMaxHealth() )
		return false;

	float flAmount = m_flChargeRate * 0.5f * sk_charger_health_rate.GetFloat();
	ChargeDecrement( flAmount );

	flAmount += m_flPartialCharge;
	if ( flAmount > 0.9999f )
	{
		int nHealth = (int)flAmount;
		m_flPartialCharge = flAmount - nHealth;
		pEntity->TakeHealth( nHealth, DMG_GENERIC );
		return true;
	}

	m_flPartialCharge = flAmount;
	return true;
}

void CItem_HealthCharger::ChargeSound( void )
{
	EmitSound( "item_healthcharger.Start" );
}

void CItem_HealthCharger::DenySound( void )
{
	StopSound( "item_healthcharger.Start" );
	EmitSound( "item_healthcharger.Deny" );
}

void CItem_HealthCharger::SelectModel( void )
{
	if ( UseCleanSkin() )
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/health_charger_clean.mdl" ) );
	}
	else
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/health_charger.mdl" ) );
	}
}

#endif // !CLIENT_DLL
