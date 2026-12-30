//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: HEV suit pickup. Touch only, Use does nothing.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CItem_Suit : public CBasePickup
{
public:
	DECLARE_CLASS( CItem_Suit, CBasePickup );

	CItem_Suit() : CBasePickup( "models/props_am/hev_suit.mdl" ) {}

	virtual int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_IMPULSE_USE; }

	virtual int GetItemID( void ) const;

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOther );
		if ( !pPlayer )
			return false;

		if ( !pPlayer->IsSuitEquipped() )
		{
			// The silent flag also skips the animation of Gordon looking at the gloves.
			pPlayer->EquipSuit( !HasSpawnFlags( SF_PICKUP_SILENT ) );
			OnPlayerPickup( pPlayer );
			return true;
		}

		OnPlayerDenied( pPlayer );
		return false;
	}
};

LINK_ENTITY_TO_CLASS( item_suit, CItem_Suit );

int CItem_Suit::GetItemID( void ) const
{
	return 25;
}
