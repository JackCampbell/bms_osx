//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Ammo pickups. The amounts are the last number of each IMPLEMENT_AMMO_PICKUP line below.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "bms_shareddefs.h"
#include "player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CAmmoPickup : public CBasePickup
{
public:
	DECLARE_CLASS( CAmmoPickup, CBasePickup );

	CAmmoPickup( const char *pszModel ) : CBasePickup( pszModel )
	{
		m_nAmmoGiven = 0;
	}

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOther );
		if ( pPlayer )
		{
			const char *pszAmmoName = AmmoIDToAmmoName( GetAmmoID() );
			if ( GetAmmoCount() > 0 )
			{
				m_nAmmoGiven = pPlayer->GiveAmmo( GetAmmoCount(), pszAmmoName, HasSpawnFlags( SF_PICKUP_SILENT ) );
				if ( m_nAmmoGiven > 0 )
				{
					OnPlayerPickup( pPlayer );
					return true;
				}
			}

			OnPlayerDenied( pPlayer );
		}

		m_nAmmoGiven = 0;
		return false;
	}

	virtual void SendItemEvent( CBaseEntity *pPlayer );

	virtual int GetAmmoCount( void ) const = 0;
	virtual int GetAmmoID( void ) const = 0;

protected:
	int		m_nAmmoGiven;
};

void CAmmoPickup::SendItemEvent( CBaseEntity *pPlayer )
{
	IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
	if ( event )
	{
		CBasePlayer *pBasePlayer = ToBasePlayer( pPlayer );
		event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
		event->SetInt( "itemid", GetItemID() );
		event->SetInt( "ammoid", GetAmmoID() );
		event->SetInt( "weaponid", -1 );
		event->SetInt( "count", m_nAmmoGiven );
		event->SetBool( "silent", HasSpawnFlags( SF_PICKUP_SILENT ) );
		gameeventmanager->FireEvent( event );
	}
}

// Trap: the cvar name made here has quote marks inside it: sk_item_"ammo_glock""_pickup". The console ends a word
// at a quote mark, so neither the console nor a .cfg can set it. Change the default count in the code instead.
#define IMPLEMENT_AMMO_PICKUP( className, entityName, model, itemID, ammoID, defaultCount ) \
	ConVar sk_item_##entityName##_pickup( "sk_item_\"" #entityName "\"\"_pickup\"", #defaultCount, 0 ); \
	class className : public CAmmoPickup \
	{ \
	public: \
		DECLARE_CLASS( className, CAmmoPickup ); \
		className() : CAmmoPickup( model ) {} \
		virtual int GetItemID( void ) const; \
		virtual int GetAmmoCount( void ) const; \
		virtual int GetAmmoID( void ) const; \
	}; \
	LINK_ENTITY_TO_CLASS( item_##entityName, className ); \
	int className::GetItemID( void ) const { return itemID; } \
	int className::GetAmmoCount( void ) const { return sk_item_##entityName##_pickup.GetInt(); } \
	int className::GetAmmoID( void ) const { return ammoID; }

// The numbers are: item ID (HUD icon), ammo index (bms_ammodef.cpp), rounds given.
// The item_weapon_* pickups give the same amounts.
IMPLEMENT_AMMO_PICKUP( CItem_ammo_glock, ammo_glock, "models/weapons/w_9mmclip.mdl", 0, 1, 17 )
IMPLEMENT_AMMO_PICKUP( CItem_ammo_mp5, ammo_mp5, "models/weapons/w_9mmARclip.mdl", 1, 1, 30 )
IMPLEMENT_AMMO_PICKUP( CItem_ammo_357, ammo_357, "models/weapons/w_357ammobox.mdl", 2, 2, 12 )
IMPLEMENT_AMMO_PICKUP( CItem_ammo_crossbow, ammo_crossbow, "models/weapons/w_crossbow_clip.mdl", 3, 3, 10 )
IMPLEMENT_AMMO_PICKUP( CItem_ammo_shotgun, ammo_shotgun, "models/weapons/w_shotbox.mdl", 4, 4, 8 )
IMPLEMENT_AMMO_PICKUP( CItem_ammo_energy, ammo_energy, "models/weapons/w_gaussammo.mdl", 5, 5, 20 )
IMPLEMENT_AMMO_PICKUP( CItem_grenade_mp5, grenade_mp5, "models/weapons/w_ARgrenade.mdl", 6, 6, 1 )
IMPLEMENT_AMMO_PICKUP( CItem_grenade_rpg, grenade_rpg, "models/weapons/w_rpgammo.mdl", 7, 7, 1 )

// These four have no ammo item; item_weapon.cpp uses them. Same quote mark trap.
ConVar sk_item_grenade_satchel_pickup( "sk_item_\"grenade_satchel\"\"_pickup\"", "1", 0 );
ConVar sk_item_grenade_tripmine_pickup( "sk_item_\"grenade_tripmine\"\"_pickup\"", "1", 0 );
ConVar sk_item_grenade_frag_pickup( "sk_item_\"grenade_frag\"\"_pickup\"", "1", 0 );
ConVar sk_item_ammo_snark_pickup( "sk_item_\"ammo_snark\"\"_pickup\"", "5", 0 );
