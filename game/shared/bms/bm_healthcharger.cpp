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

#else // !CLIENT_DLL

ConVar cl_hpcharg_light_on( "cl_hpcharg_light_on", "1", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_col_R( "cl_hpcharg_light_col_R", "225", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_col_G( "cl_hpcharg_light_col_G", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_col_B( "cl_hpcharg_light_col_B", "0", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_intensity( "cl_hpcharg_light_intensity", "32", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_range( "cl_hpcharg_light_range", "64", FCVAR_CLIENTDLL, "" );
ConVar cl_hpcharg_light_debug( "cl_hpcharg_light_debug", "0", 0, "" );

// TODO: retail's Spawn, OnRestore, PostDataUpdate, OnDataChanged and destructor create, place and
// remove a deferred light at the "dlight" attachment through the light manager of client link 546,
// which isn't written yet.
class C_Item_HealthCharger : public C_BaseCharger
{
public:
	DECLARE_CLASS( C_Item_HealthCharger, C_BaseCharger );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_Item_HealthCharger()
	{
		m_pLight = NULL;
	}

	virtual float	GetFullChargeCycle( void ) { return 0.0f; }
	virtual float	GetEmptyChargeCycle( void ) { return 0.71428573f; }

private:
	void			*m_pLight;
};

BEGIN_DATADESC( C_Item_HealthCharger )
END_DATADESC()

IMPLEMENT_CLIENTCLASS( C_Item_HealthCharger, DT_Item_HealthCharger, CItem_HealthCharger )
BEGIN_RECV_TABLE( C_Item_HealthCharger, DT_Item_HealthCharger )
END_RECV_TABLE()

#endif // !CLIENT_DLL
