//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Long jump module pickup. Stays in place for a player who already has the module.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "bms_player.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CItem_LongJump : public CBasePickup
{
public:
	DECLARE_CLASS( CItem_LongJump, CBasePickup );

	CItem_LongJump() : CBasePickup( "models/weapons/w_longjump.mdl" ) {}

	virtual void Precache( void );
	virtual int GetItemID( void ) const;

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBlackMesaPlayer *pPlayer = dynamic_cast< CBlackMesaPlayer* >( pOther );
		if ( pPlayer && pPlayer->EquipLongJump( HasSpawnFlags( SF_PICKUP_SILENT ) ) )
		{
			if ( !HasSpawnFlags( SF_PICKUP_SILENT ) )
			{
				CSingleUserRecipientFilter filter( pPlayer );
				filter.MakeReliable();
				EmitSound( "item.PickupJumpMod" );
			}

			OnPlayerPickup( pPlayer );
			return true;
		}

		// Also fires for things that aren't players, with no activator.
		OnPlayerDenied( pPlayer );
		return false;
	}
};

LINK_ENTITY_TO_CLASS( item_longjump, CItem_LongJump );

int CItem_LongJump::GetItemID( void ) const
{
	return 24;
}

void CItem_LongJump::Precache( void )
{
	PrecacheScriptSound( "item.PickupJumpMod" );
	PrecacheScriptSound( "Player.LongJump" );
	PrecacheScriptSound( "Player.DoubleJump" );
	PrecacheParticleSystem( "fall_shockwave" );

	BaseClass::Precache();
}
