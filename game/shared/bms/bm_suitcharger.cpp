//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Wall-mounted HEV suit charger
//
//=============================================================================//

#include "cbase.h"
#include "bm_basecharger.h"

#ifndef CLIENT_DLL
#include "player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

ConVar sk_charger_suit_rate( "sk_charger_suit_rate", "1", 0 );
ConVar sk_charger_suit_maxarmor( "sk_charger_suit_maxarmor", "100", 0 );

class CItem_SuitCharger : public CBaseCharger
{
public:
	DECLARE_CLASS( CItem_SuitCharger, CBaseCharger );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CItem_SuitCharger()
	{
		m_flPartialCharge = 0.0f;
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual bool	ChargeEntity( CBaseEntity *pEntity );
	virtual void	ChargeSound( void );
	virtual void	DenySound( void );
	virtual void	SelectModel( void );

private:
	float			m_flPartialCharge;
};

LINK_ENTITY_TO_CLASS( item_suitcharger, CItem_SuitCharger );

BEGIN_DATADESC( CItem_SuitCharger )
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CItem_SuitCharger, DT_Item_SuitCharger )
END_SEND_TABLE()

void CItem_SuitCharger::Precache( void )
{
	BaseClass::Precache();

	PrecacheScriptSound( "item_suitcharger.Deny" );
	PrecacheScriptSound( "item_suitcharger.Start" );
}

bool CItem_SuitCharger::ChargeEntity( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->IsPlayer() )
		return false;

	CBasePlayer *pPlayer = static_cast< CBasePlayer * >( pEntity );
	if ( !pPlayer->IsSuitEquipped() )
		return false;

	if ( pPlayer->ArmorValue() >= sk_charger_suit_maxarmor.GetInt() )
		return false;

	float flAmount = m_flChargeRate * 0.5f * sk_charger_suit_rate.GetFloat();
	ChargeDecrement( flAmount );

	flAmount += m_flPartialCharge;
	if ( flAmount > 0.9999f )
	{
		int nArmor = (int)flAmount;
		m_flPartialCharge = flAmount - nArmor;
		pPlayer->IncrementArmorValue( nArmor, sk_charger_suit_maxarmor.GetInt() );
		return true;
	}

	m_flPartialCharge = flAmount;
	return true;
}

void CItem_SuitCharger::ChargeSound( void )
{
	EmitSound( "item_suitcharger.Start" );
}

void CItem_SuitCharger::DenySound( void )
{
	StopSound( "item_suitcharger.Start" );
	EmitSound( "item_suitcharger.Deny" );
}

void CItem_SuitCharger::Spawn( void )
{
	BaseClass::Spawn();
}

void CItem_SuitCharger::SelectModel( void )
{
	if ( UseCleanSkin() )
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/hev_charger_clean.mdl" ) );
	}
	else
	{
		SetModelName( AllocPooledString( "models/props_blackmesa/hev_charger.mdl" ) );
	}
}

#else // !CLIENT_DLL

ConVar cl_suitcharg_light_on( "cl_suitcharg_light_on", "1", 0, "" );
ConVar cl_suitcharg_light_col_R( "cl_suitcharg_light_col_R", "0", 0, "" );
ConVar cl_suitcharg_light_col_G( "cl_suitcharg_light_col_G", "225", 0, "" );
ConVar cl_suitcharg_light_col_B( "cl_suitcharg_light_col_B", "225", 0, "" );
ConVar cl_suitcharg_light_intensity( "cl_suitcharg_light_intensity", "32", 0, "" );
ConVar cl_suitcharg_light_range( "cl_suitcharg_light_range", "64", 0, "" );
ConVar cl_suitcharg_light_debug( "cl_suitcharg_light_debug", "0", 0, "" );

// TODO: retail's Spawn, OnRestore, PostDataUpdate, OnDataChanged and destructor create, place and
// remove a deferred light at the "dlight" attachment through the light manager of client link 546,
// which isn't written yet.
class C_Item_SuitCharger : public C_BaseCharger
{
public:
	DECLARE_CLASS( C_Item_SuitCharger, C_BaseCharger );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_Item_SuitCharger()
	{
		m_pLight = NULL;
	}

	virtual float	GetFullChargeCycle( void ) { return 0.0f; }
	virtual float	GetEmptyChargeCycle( void ) { return 0.8333333f; }

private:
	void			*m_pLight;
};

BEGIN_DATADESC( C_Item_SuitCharger )
END_DATADESC()

IMPLEMENT_CLIENTCLASS( C_Item_SuitCharger, DT_Item_SuitCharger, CItem_SuitCharger )
BEGIN_RECV_TABLE( C_Item_SuitCharger, DT_Item_SuitCharger )
END_RECV_TABLE()

#endif // !CLIENT_DLL
