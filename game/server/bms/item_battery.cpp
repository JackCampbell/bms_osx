//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: HEV battery pickup. Needs the suit and less than 100 armor, otherwise OnPlayerDenied fires.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_item_battery_value( "sk_item_battery_value", "25" );	// armor points, 15 shipped (skill.cfg)

class CItem_Battery : public CBasePickup
{
public:
	DECLARE_CLASS( CItem_Battery, CBasePickup );
	DECLARE_SERVERCLASS();

	CItem_Battery() : CBasePickup( "models/weapons/w_battery.mdl" ) {}

	virtual void Precache( void );
	virtual int GetItemID( void ) const;

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBlackMesaPlayer *pPlayer = dynamic_cast< CBlackMesaPlayer* >( pOther );
		if ( pPlayer )
		{
			if ( pPlayer->ApplyBattery( MAX( sk_item_battery_value.GetFloat(), 0.0f ), HasSpawnFlags( SF_PICKUP_SILENT ) ) )
			{
				if ( !HasSpawnFlags( SF_PICKUP_SILENT ) )
				{
					EmitSound( "item.PickupBattery" );
				}

				OnPlayerPickup( pPlayer );
				return true;
			}
			else
			{
				OnPlayerDenied( pPlayer );
			}
		}

		return false;
	}
};

IMPLEMENT_SERVERCLASS_ST( CItem_Battery, DT_Item_Battery )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( item_battery, CItem_Battery );

int CItem_Battery::GetItemID( void ) const
{
	return 23;
}

void CItem_Battery::Precache( void )
{
	PrecacheScriptSound( "item.PickupBattery" );

	BaseClass::Precache();
}
