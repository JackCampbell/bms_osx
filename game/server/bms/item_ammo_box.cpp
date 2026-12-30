//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Box of ammo and weapons dropped by dead players in multiplayer (and placed by mappers)
//			Contents are keyvalues: an ammo name or index (bms_ammodef.cpp) with the count as value, or a weapon
//			classname with any value. Counts are cut to what a player can carry.
//
//=============================================================================//

#include "cbase.h"
#include <algorithm>
#include "item_basepickup.h"
#include "ammodef.h"
#include "saverestore_utlvector.h"
#include "bms_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Seconds a dead player's box stays; 0 or less means players drop none. Boxes placed in a map stay for good.
ConVar item_ammo_box_lifetime( "item_ammo_box_lifetime", "30", FCVAR_NOTIFY );

struct SAmmoData
{
	DECLARE_SIMPLE_DATADESC();

	SAmmoData() : count( 0 ), giveCount( 0 ) {}

	int		count;
	int		giveCount;
};

class CAmmoBox : public CBasePickup
{
public:
	DECLARE_CLASS( CAmmoBox, CBasePickup );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CAmmoBox() : CBasePickup( "models/weapons/w_weaponbox.mdl" )
	{
		m_ammoList.AddMultipleToTail( 17 );
	}

	virtual int		GetItemID( void ) const;
	virtual bool	OnTryPickUp( CBaseEntity *pOther );
	virtual void	SendItemEvent( CBaseEntity *pPlayer );
	virtual bool	KeyValue( const char *szKeyName, const char *szValue );

private:
	CUtlVector< SAmmoData >	m_ammoList;
	CUtlVector< int >		m_weaponList;
};

BEGIN_SIMPLE_DATADESC( SAmmoData )
	DEFINE_FIELD( count, FIELD_INTEGER ),
	DEFINE_FIELD( giveCount, FIELD_INTEGER ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CAmmoBox, DT_AmmoBox )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( item_ammo_box, CAmmoBox );

BEGIN_DATADESC( CAmmoBox )
	DEFINE_UTLVECTOR( m_ammoList, FIELD_EMBEDDED ),
	DEFINE_UTLVECTOR( m_weaponList, FIELD_INTEGER ),
END_DATADESC()

int CAmmoBox::GetItemID( void ) const
{
	return 27;
}

void CAmmoBox::SendItemEvent( CBaseEntity *pPlayer )
{
	for ( int i = 0; i < m_ammoList.Count(); i++ )
	{
		if ( m_ammoList[i].giveCount <= 0 )
			continue;

		IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
		if ( event )
		{
			CBasePlayer *pBasePlayer = ToBasePlayer( pPlayer );
			event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
			event->SetInt( "itemid", GetItemID() );
			event->SetInt( "ammoid", i );
			event->SetInt( "weaponid", -1 );
			event->SetInt( "count", m_ammoList[i].giveCount );
			event->SetBool( "silent", HasSpawnFlags( SF_PICKUP_SILENT ) );
			gameeventmanager->FireEvent( event );
		}
	}
}

// Ammo indices (bms_ammodef.cpp order)
enum
{
	BM_AMMO_9MM = 1,
	BM_AMMO_357,
	BM_AMMO_BOLT,
	BM_AMMO_BUCKSHOT,
	BM_AMMO_ENERGY,
	BM_AMMO_GRENADE_MP5,
	BM_AMMO_GRENADE_RPG,
	BM_AMMO_GRENADE_FRAG,
	BM_AMMO_GRENADE_SATCHEL,
	BM_AMMO_GRENADE_TRIPMINE,
	BM_AMMO_HORNET,
	BM_AMMO_SNARK,
};

static inline int GetWeaponIDForAmmo( int iAmmo )
{
	if ( iAmmo == BM_AMMO_GRENADE_FRAG )
		return WEAPON_FRAG;
	if ( iAmmo == BM_AMMO_GRENADE_SATCHEL )
		return WEAPON_SATCHEL;
	if ( iAmmo == BM_AMMO_GRENADE_TRIPMINE )
		return WEAPON_TRIPMINE;
	if ( iAmmo == BM_AMMO_SNARK )
		return WEAPON_SNARK;

	return -1;
}

static inline int GetThrownAmmoForWeapon( int iWeapon )
{
	if ( iWeapon == WEAPON_FRAG )
		return BM_AMMO_GRENADE_FRAG;
	if ( iWeapon == WEAPON_SATCHEL )
		return BM_AMMO_GRENADE_SATCHEL;
	if ( iWeapon == WEAPON_TRIPMINE )
		return BM_AMMO_GRENADE_TRIPMINE;
	if ( iWeapon == WEAPON_SNARK )
		return BM_AMMO_SNARK;

	return -1;
}

static inline int GetPrimaryAmmoForWeapon( int iWeapon )
{
	switch ( iWeapon )
	{
	case WEAPON_357:		return BM_AMMO_357;
	case WEAPON_CROSSBOW:	return BM_AMMO_BOLT;
	case WEAPON_GLOCK:		return BM_AMMO_9MM;
	case WEAPON_GLUON:		return BM_AMMO_ENERGY;
	case WEAPON_HIVEHAND:	return BM_AMMO_HORNET;
	case WEAPON_MP5:		return BM_AMMO_9MM;
	case WEAPON_RPG:		return BM_AMMO_GRENADE_RPG;
	case WEAPON_SHOTGUN:	return BM_AMMO_BUCKSHOT;
	case WEAPON_TAU:		return BM_AMMO_ENERGY;
	default:				return GetThrownAmmoForWeapon( iWeapon );
	}
}

static inline int GetSecondaryAmmoForWeapon( int iWeapon )
{
	switch ( iWeapon )
	{
	case WEAPON_MP5:		return BM_AMMO_GRENADE_MP5;
	default:				return -1;
	}
}

bool CAmmoBox::OnTryPickUp( CBaseEntity *pOther )
{
	CBasePlayer *pPlayer = ToBasePlayer( pOther );
	if ( !pPlayer )
		return false;

	// Always false: the constructor makes 17 entries.
	bool bPickedUp = ( m_ammoList.Count() == 0 );

	for ( int i = 0; i < m_weaponList.Count(); i++ )
	{
		int iPrimaryAmmo = GetPrimaryAmmoForWeapon( m_weaponList[i] );
		int iSecondaryAmmo = GetSecondaryAmmoForWeapon( m_weaponList[i] );

		int nPrimaryBefore = pPlayer->GetAmmoCount( iPrimaryAmmo );
		int nSecondaryBefore = pPlayer->GetAmmoCount( iSecondaryAmmo );

		if ( pPlayer->GiveNamedItem( WeaponIDToClassname( m_weaponList[i] ), 0, -1, -1, HasSpawnFlags( SF_PICKUP_SILENT ) ) )
		{
			bPickedUp = true;
			// Only the weapon is given here, the box's ammo is handed out below
			pPlayer->RemoveAmmo( pPlayer->GetAmmoCount( iPrimaryAmmo ) - nPrimaryBefore, iPrimaryAmmo );
			// Bug: looks up ammo number nSecondaryBefore instead of iSecondaryAmmo, so the wrong number of MP5 grenades
			// is taken back.
			pPlayer->RemoveAmmo( pPlayer->GetAmmoCount( nSecondaryBefore ) - nSecondaryBefore, iSecondaryAmmo );
		}
	}

	for ( int i = 0; i < m_ammoList.Count(); i++ )
	{
		int nCount = m_ammoList[i].count;
		if ( nCount <= 0 )
			continue;

		int nToGive = nCount;
		int nMaxCarry = GetAmmoDef()->MaxCarry( i );

		int iWeaponID = GetWeaponIDForAmmo( i );
		if ( iWeaponID != -1 )
		{
			int nBefore = pPlayer->GetAmmoCount( i );
			if ( pPlayer->GiveNamedItem( WeaponIDToClassname( iWeaponID ), 0, -1, -1, HasSpawnFlags( SF_PICKUP_SILENT ) ) )
			{
				bPickedUp = true;
				nCount += nBefore;
				nToGive = nCount;
				pPlayer->RemoveAmmo( nMaxCarry, i );
			}
		}

		m_ammoList[i].giveCount = pPlayer->GiveAmmo( (std::min)( nMaxCarry, nToGive ), i, HasSpawnFlags( SF_PICKUP_SILENT ) );
		if ( m_ammoList[i].giveCount > 0 )
		{
			bPickedUp = true;
		}
	}

	if ( bPickedUp )
	{
		OnPlayerPickup( pPlayer );
	}
	else
	{
		OnPlayerDenied( pPlayer );
	}

	return bPickedUp;
}

bool CAmmoBox::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( GetAmmoDef() )
	{
		int iAmmo = atoi( szKeyName );
#ifdef _MSC_VER
		if ( (unsigned int)( iAmmo - BM_AMMO_9MM ) > (unsigned int)( BM_AMMO_SNARK - BM_AMMO_9MM ) )
#else
		if ( iAmmo < BM_AMMO_9MM || iAmmo > BM_AMMO_SNARK )
#endif
		{
			iAmmo = GetAmmoDef()->Index( szKeyName );
		}

		if ( iAmmo >= BM_AMMO_9MM && iAmmo <= BM_AMMO_SNARK )
		{
			if ( atoi( szValue ) > 0 )
			{
				int nMaxCarry = GetAmmoDef()->MaxCarry( iAmmo );
				m_ammoList[iAmmo].count += atoi( szValue );
				if ( m_ammoList[iAmmo].count > nMaxCarry )
				{
					m_ammoList[iAmmo].count = nMaxCarry;
				}
			}
			return true;
		}
	}

	int iWeaponID = ClassnameToWeaponID( szKeyName );
	if ( iWeaponID != -1 )
	{
		m_weaponList.AddToTail( iWeaponID );
		return true;
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}
