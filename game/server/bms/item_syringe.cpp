//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Health syringe pickup. Makes no pickup sound.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_syringe( "sk_syringe", "10" );				// health given; not in skill.cfg, so this default counts

class CItem_Syringe : public CBasePickup
{
public:
	DECLARE_CLASS( CItem_Syringe, CBasePickup );

	CItem_Syringe() : CBasePickup( "models/humans/props/scientist_syringe.mdl" ) {}

	virtual int GetItemID( void ) const;

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOther );
		if ( !pPlayer )
			return false;

		if ( pPlayer->TakeHealth( sk_syringe.GetInt(), DMG_GENERIC ) > 0 )
		{
			OnPlayerPickup( pPlayer );
			return true;
		}

		OnPlayerDenied( pPlayer );
		return false;
	}
};

LINK_ENTITY_TO_CLASS( item_syringe, CItem_Syringe );

int CItem_Syringe::GetItemID( void ) const
{
	return 26;
}
