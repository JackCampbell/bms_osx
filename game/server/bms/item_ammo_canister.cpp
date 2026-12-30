//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ammo canister: gives a fixed amount of each ammo type, set by the mapper with the keys AmmoMp5,
//			Ammo357, AmmoRPG and so on. Gives ammo only, no weapons. Left in place if the player has no room for any.
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "Sprite.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CAmmoCanister : public CBasePickup
{
public:
	DECLARE_CLASS( CAmmoCanister, CBasePickup );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CAmmoCanister() : CBasePickup( "models/weapons/w_weaponbox.mdl" )
	{
	}

	virtual void	Activate( void )
	{
		BaseClass::Activate();

		CSprite *pSprite = CSprite::SpriteCreate( "sprites/glow.vmt", vec3_origin, false );
		if ( pSprite )
		{
			pSprite->SetParent( this, LookupAttachment( "w_weaponbox_dlight" ) );
			pSprite->SetLocalOrigin( vec3_origin );
			pSprite->SetLocalAngles( vec3_angle );
			pSprite->SetTransparency( kRenderTransAddFrameBlend, 255, 150, 0, 128, kRenderFxNone );
			pSprite->SetScale( 0.15f );
		}
	}

	virtual int		GetItemID( void ) const;

	virtual bool	OnTryPickUp( CBaseEntity *pOther )
	{
		int iAmmoGiven = 0;
		CBasePlayer *pPlayer = ToBasePlayer( pOther );
		if ( !pPlayer )
			return false;

		// Trap: ammo index 0 is not an ammo type, so the key AmmoGlock gives nothing. Use AmmoMp5: both guns share 9mm.
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoGlock, 0, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoMp5, 1, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmo357, 2, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoBolt, 3, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoBuckshot, 4, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoEnergy, 5, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoMp5Grenade, 6, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoRPG, 7, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoSatchel, 9, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoSnark, 12, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoTripmine, 10, HasSpawnFlags( SF_PICKUP_SILENT ) );
		iAmmoGiven += pPlayer->GiveAmmo( m_iAmmoFrag, 8, HasSpawnFlags( SF_PICKUP_SILENT ) );
		DevLog( "Ammogiven: %i\n", iAmmoGiven );

		if ( iAmmoGiven > 0 )
		{
			OnPlayerPickup( pPlayer );
			return true;
		}

		OnPlayerDenied( pPlayer );
		return false;
	}

	virtual void	SendItemEvent( CBaseEntity *pPlayer )
	{
		// The HUD gets the amounts set in the map, not what the player had room for.
		SendAmmoEvent( m_iAmmoGlock, 0, pPlayer );
		SendAmmoEvent( m_iAmmoMp5, 1, pPlayer );
		SendAmmoEvent( m_iAmmo357, 2, pPlayer );
		SendAmmoEvent( m_iAmmoBolt, 3, pPlayer );
		SendAmmoEvent( m_iAmmoBuckshot, 4, pPlayer );
		SendAmmoEvent( m_iAmmoEnergy, 5, pPlayer );
		SendAmmoEvent( m_iAmmoMp5Grenade, 6, pPlayer );
		SendAmmoEvent( m_iAmmoRPG, 7, pPlayer );
		SendAmmoEvent( m_iAmmoSatchel, 9, pPlayer );
		SendAmmoEvent( m_iAmmoSnark, 12, pPlayer );
		SendAmmoEvent( m_iAmmoTripmine, 10, pPlayer );
		SendAmmoEvent( m_iAmmoFrag, 8, pPlayer );
	}

private:
	void			SendAmmoEvent( int iCount, int iAmmoID, CBaseEntity *pPlayer )
	{
		if ( !iCount )
			return;

		IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
		if ( event )
		{
			CBasePlayer *pBasePlayer = ToBasePlayer( pPlayer );
			event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
			event->SetInt( "itemid", GetItemID() );
			event->SetInt( "ammoid", iAmmoID );
			event->SetInt( "weaponid", -1 );
			event->SetInt( "count", iCount );
			event->SetBool( "silent", HasSpawnFlags( SF_PICKUP_SILENT ) );
			gameeventmanager->FireEvent( event );
		}
	}

	int		m_iAmmoGlock;
	int		m_iAmmoMp5;
	int		m_iAmmo357;
	int		m_iAmmoBolt;
	int		m_iAmmoBuckshot;
	int		m_iAmmoEnergy;
	int		m_iAmmoMp5Grenade;
	int		m_iAmmoRPG;
	int		m_iAmmoFrag;
	int		m_iAmmoSnark;
	int		m_iAmmoTripmine;
	int		m_iAmmoSatchel;
};

BEGIN_DATADESC( CAmmoCanister )
	DEFINE_KEYFIELD( m_iAmmoGlock, FIELD_INTEGER, "AmmoGlock" ),
	DEFINE_KEYFIELD( m_iAmmoMp5, FIELD_INTEGER, "AmmoMp5" ),
	DEFINE_KEYFIELD( m_iAmmo357, FIELD_INTEGER, "Ammo357" ),
	DEFINE_KEYFIELD( m_iAmmoBolt, FIELD_INTEGER, "AmmoBolt" ),
	DEFINE_KEYFIELD( m_iAmmoBuckshot, FIELD_INTEGER, "AmmoBuckshot" ),
	DEFINE_KEYFIELD( m_iAmmoEnergy, FIELD_INTEGER, "AmmoEnergy" ),
	DEFINE_KEYFIELD( m_iAmmoMp5Grenade, FIELD_INTEGER, "AmmoMp5Grenade" ),
	DEFINE_KEYFIELD( m_iAmmoRPG, FIELD_INTEGER, "AmmoRPG" ),
	DEFINE_KEYFIELD( m_iAmmoSatchel, FIELD_INTEGER, "AmmoSatchel" ),
	DEFINE_KEYFIELD( m_iAmmoSnark, FIELD_INTEGER, "AmmoSnark" ),
	DEFINE_KEYFIELD( m_iAmmoTripmine, FIELD_INTEGER, "AmmoTripmine" ),
	DEFINE_KEYFIELD( m_iAmmoFrag, FIELD_INTEGER, "AmmoFrag" ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CAmmoCanister, DT_Item_Ammo_Canister )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( item_ammo_canister, CAmmoCanister );

int CAmmoCanister::GetItemID( void ) const
{
	return 29;
}
