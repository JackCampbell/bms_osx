//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Weapon pickups (item_weapon_*): give the weapon, or its ammo if the player has it.
//			To add one: a line in the list below, plus an entity in the .fgd. The order of the numbers there is
//			item ID (sent in the item_pickup event), then ammo type (BMAmmoID, bms_shareddefs.h).
//
//=============================================================================//

#include "cbase.h"
#include "item_basepickup.h"
#include "bm_params_weapons.h"
#include "bms_shareddefs.h"
#include "player.h"
#include "gamerules.h"
#include "te_effect_dispatch.h"
#include "particle_parse.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// item_ammo.cpp
extern ConVar sk_item_ammo_357_pickup;
extern ConVar sk_item_ammo_crossbow_pickup;
extern ConVar sk_item_grenade_frag_pickup;
extern ConVar sk_item_ammo_glock_pickup;
extern ConVar sk_item_ammo_energy_pickup;
extern ConVar sk_item_ammo_mp5_pickup;
extern ConVar sk_item_grenade_rpg_pickup;
extern ConVar sk_item_grenade_satchel_pickup;
extern ConVar sk_item_ammo_shotgun_pickup;
extern ConVar sk_item_grenade_tripmine_pickup;
extern ConVar sk_item_ammo_snark_pickup;

// Multiplayer: Xen portal effect and sound when a weapon respawns
static ConVar sv_mp_spawneffect_item( "sv_mp_spawneffect_item", "1", 0 );

class CWeaponPickup : public CBasePickup
{
public:
	DECLARE_CLASS( CWeaponPickup, CBasePickup );

	CWeaponPickup( int iWeaponID ) : CBasePickup( weaponParams_t::GetWeaponInfo( iWeaponID )->m_szPlayerModel )
	{
		m_nAmmoGiven = 0;
		m_bGaveAmmo = false;
	}

	virtual void Precache( void )
	{
		const char *pszClassname = WeaponIDToClassname( GetWeaponID() );
		if ( pszClassname && pszClassname[0] )
		{
			UTIL_PrecacheOther( pszClassname );
		}

		PrecacheScriptSound( "item_spawnitem.pick" );
		PrecacheParticleSystem( "xen_portal" );
		PrecacheParticleSystem( "xen_portal_lines" );

		BaseClass::Precache();
	}

	virtual bool OnTryPickUp( CBaseEntity *pOther )
	{
		CBasePlayer *pPlayer = ToBasePlayer( pOther );
		if ( !pPlayer )
			return false;

		int iAmmoID = GetAmmoID();

		const char *pszClassname = WeaponIDToClassname( GetWeaponID() );
		if ( pszClassname && pszClassname[0] )
		{
			ParamsHandle_t hParams = GetParamsManager()->GetParamsInstanceHandle( pszClassname );
			weaponParams_t *pParams = ( hParams == GetParamsManager()->GetInvalidInstanceHandle() )
				? NULL : static_cast< weaponParams_t * >( GetParamsManager()->GetParamsInstance( hParams ) );

			int nPrimaryAmmo = ( iAmmoID > 0 && pParams && pParams->m_nPrimaryAmmoType == iAmmoID ) ? GetAmmoCount() : -1;
			int nSecondaryAmmo = ( iAmmoID > 0 && pParams && pParams->m_nSecondaryAmmoType == iAmmoID ) ? GetAmmoCount() : -1;

			CBaseCombatWeapon *pWeapon = dynamic_cast< CBaseCombatWeapon * >(
				pPlayer->GiveNamedItem( pszClassname, 0, nPrimaryAmmo, nSecondaryAmmo, HasSpawnFlags( SF_PICKUP_SILENT ) ) );
			if ( pWeapon && !( pWeapon->GetWeaponFlags() & ITEM_FLAG_NOITEMPICKUP ) )
			{
				m_bGaveAmmo = false;
				OnPlayerPickup( pPlayer );
				return true;
			}
		}

		if ( iAmmoID > 0 )
		{
			if ( GetAmmoCount() > 0 )
			{
				m_nAmmoGiven = pPlayer->GiveAmmo( GetAmmoCount(), iAmmoID, HasSpawnFlags( SF_PICKUP_SILENT ) );
				if ( m_nAmmoGiven > 0 )
				{
					m_bGaveAmmo = true;
					OnPlayerPickup( pPlayer );
					return true;
				}
			}
		}
#line 114

		OnPlayerDenied( pPlayer );
		return false;
	}

	virtual void SendItemEvent( CBaseEntity *pPlayer );

	virtual void DoRespawn( void )
	{
		if ( g_pGameRules->IsMultiplayer() )
		{
			if ( sv_mp_spawneffect_item.GetBool() )
			{
				EmitSound( "item_spawnitem.pick" );

				CEffectData data;
				data.m_nEntIndex = entindex();
				data.m_vOrigin = GetAbsOrigin();
				data.m_flScale = 40.0f;
				DispatchEffect( "XenPortalFx", data );
			}
		}

		BaseClass::DoRespawn();
	}

	virtual int		GetWeaponID( void ) const = 0;
	virtual int		GetAmmoCount( void ) const = 0;
	virtual int		GetAmmoID( void ) const = 0;

protected:
	bool			m_bGaveAmmo;
	int				m_nAmmoGiven;
};

void CWeaponPickup::SendItemEvent( CBaseEntity *pPlayer )
{
	IGameEvent *event = gameeventmanager->CreateEvent( "item_pickup" );
	if ( event )
	{
		CBasePlayer *pBasePlayer = ToBasePlayer( pPlayer );
		event->SetInt( "userid", pBasePlayer ? pBasePlayer->GetUserID() : 0 );
		event->SetInt( "itemid", GetItemID() );
		event->SetInt( "ammoid", m_bGaveAmmo ? GetAmmoID() : -1 );
		event->SetInt( "weaponid", m_bGaveAmmo ? -1 : GetWeaponID() );
		event->SetInt( "count", m_bGaveAmmo ? m_nAmmoGiven : 0 );
		event->SetBool( "silent", HasSpawnFlags( SF_PICKUP_SILENT ) );
		gameeventmanager->FireEvent( event );
	}
}

#define DECLARE_WEAPON_PICKUP( className ) \
	class className : public CWeaponPickup \
	{ \
	public: \
		DECLARE_CLASS( className, CWeaponPickup ); \
		className(); \
		virtual int GetItemID( void ) const; \
		virtual int GetWeaponID( void ) const; \
		virtual int GetAmmoCount( void ) const; \
		virtual int GetAmmoID( void ) const; \
	};

#define IMPLEMENT_WEAPON_PICKUP( className, entityName, weaponID, itemID, ammoID, ammoCvar ) \
	DECLARE_WEAPON_PICKUP( className ) \
	LINK_ENTITY_TO_CLASS( entityName, className ); \
	inline className::className() : CWeaponPickup( weaponID ) {} \
	int className::GetItemID( void ) const { return itemID; } \
	int className::GetWeaponID( void ) const { return weaponID; } \
	int className::GetAmmoCount( void ) const { return ammoCvar.GetInt(); } \
	int className::GetAmmoID( void ) const { return ammoID; }

#define IMPLEMENT_WEAPON_PICKUP_NOAMMO( className, entityName, weaponID, itemID ) \
	DECLARE_WEAPON_PICKUP( className ) \
	LINK_ENTITY_TO_CLASS( entityName, className ); \
	inline className::className() : CWeaponPickup( weaponID ) {} \
	int className::GetItemID( void ) const { return itemID; } \
	int className::GetWeaponID( void ) const { return weaponID; } \
	int className::GetAmmoCount( void ) const { return 0; } \
	int className::GetAmmoID( void ) const { return -1; }

IMPLEMENT_WEAPON_PICKUP( CItem_weapon_357, item_weapon_357, WEAPON_357, 8, 2, sk_item_ammo_357_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_crossbow, item_weapon_crossbow, WEAPON_CROSSBOW, 9, 3, sk_item_ammo_crossbow_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_frag, item_weapon_frag, WEAPON_FRAG, 11, 8, sk_item_grenade_frag_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_glock, item_weapon_glock, WEAPON_GLOCK, 12, 1, sk_item_ammo_glock_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_gluon, item_weapon_gluon, WEAPON_GLUON, 13, 5, sk_item_ammo_energy_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_mp5, item_weapon_mp5, WEAPON_MP5, 15, 1, sk_item_ammo_mp5_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_rpg, item_weapon_rpg, WEAPON_RPG, 16, 7, sk_item_grenade_rpg_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_satchel, item_weapon_satchel, WEAPON_SATCHEL, 17, 9, sk_item_grenade_satchel_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_shotgun, item_weapon_shotgun, WEAPON_SHOTGUN, 18, 4, sk_item_ammo_shotgun_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_tau, item_weapon_tau, WEAPON_TAU, 20, 5, sk_item_ammo_energy_pickup )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_tripmine, item_weapon_tripmine, WEAPON_TRIPMINE, 21, 10, sk_item_grenade_tripmine_pickup )
IMPLEMENT_WEAPON_PICKUP_NOAMMO( CItem_weapon_crowbar, item_weapon_crowbar, WEAPON_CROWBAR, 10 )
IMPLEMENT_WEAPON_PICKUP_NOAMMO( CItem_weapon_hivehand, item_weapon_hivehand, WEAPON_HIVEHAND, 14 )
IMPLEMENT_WEAPON_PICKUP( CItem_weapon_assassin_glock, item_weapon_assassin_glock, WEAPON_ASSASSIN_GLOCK, 12, 1, sk_item_ammo_glock_pickup )

//-----------------------------------------------------------------------------
// Snark hive: can be shot, releasing live snarks
//-----------------------------------------------------------------------------
ConVar sk_item_weapon_snark_hive_health( "sk_item_weapon_snark_hive_health", "10", FCVAR_NOTIFY );
// Trap: not the ammo you pick up (that is sk_item_ammo_snark_pickup) but the live snarks released when shot
ConVar sk_item_weapon_snark_hive_pickup( "sk_item_weapon_snark_hive_pickup", "4", FCVAR_NOTIFY );

class CItem_WeaponSnark : public CWeaponPickup
{
public:
	DECLARE_CLASS( CItem_WeaponSnark, CWeaponPickup );

	CItem_WeaponSnark() : CWeaponPickup( WEAPON_SNARK ) {}

	virtual void Spawn( void )
	{
		BaseClass::Spawn();

		m_takedamage = DAMAGE_YES;
		m_iMaxHealth = sk_item_weapon_snark_hive_health.GetInt();
		m_iHealth = m_iMaxHealth;
	}

	virtual void Precache( void )
	{
		PrecacheParticleSystem( "snark_hive_explode" );
		PrecacheParticleSystem( "snark_hive_explode_trail" );
		UTIL_PrecacheOther( "npc_snark" );

		BaseClass::Precache();
	}

	void SpawnSnarks( void )
	{
		for ( int i = 0; i < sk_item_weapon_snark_hive_pickup.GetInt(); i++ )
		{
			Vector vecOffset;
			vecOffset.x = RandomFloat( -10.0f, 10.0f );
			vecOffset.y = RandomFloat( -10.0f, 10.0f );
			vecOffset.z = 10.0f;
			CBaseEntity *pSnark = CBaseEntity::Create( "npc_snark", GetAbsOrigin() + vecOffset, GetAbsAngles(), this );
			if ( !pSnark )
				continue;

			Vector vecVelocity;
			vecVelocity.Random( -1.0f, 1.0f );
			vecVelocity.z = 1.0f;
			VectorNormalize( vecVelocity );
			pSnark->ApplyLocalVelocityImpulse( vecVelocity * 250.0f );
			pSnark->ApplyLocalAngularVelocityImpulse( AngularImpulse( 250.0f, 0.0f, 200.0f ) );
			pSnark->SetGravity( UTIL_ScaleForGravity( 600.0f ) );

			DispatchParticleEffect( "snark_hive_explode_trail", PATTACH_ABSORIGIN_FOLLOW, pSnark );
		}
	}

	virtual void Event_Killed( const CTakeDamageInfo &info )
	{
		m_takedamage = DAMAGE_NO;

		DispatchParticleEffect( "snark_hive_explode", GetAbsOrigin(), GetAbsAngles(), NULL );

		SpawnSnarks();

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() && !HasSpawnFlags( SF_NORESPAWN ) )
		{
			SetTouch( NULL );
			AddEffects( EF_NODRAW );
			g_EventQueue.AddEvent( this, "Respawn", m_fRespawnTime, this, this );
			return;
		}

		m_takedamage = DAMAGE_NO;
		BaseClass::Event_Killed( info );
	}

	virtual int BloodColor( void );

	virtual void DoRespawn( void )
	{
		m_takedamage = DAMAGE_YES;
		m_iMaxHealth = sk_item_weapon_snark_hive_health.GetInt();
		m_iHealth = m_iMaxHealth;

		BaseClass::DoRespawn();
	}

	virtual int		GetItemID( void ) const;
	virtual int		GetWeaponID( void ) const;
	virtual int		GetAmmoCount( void ) const;
	virtual int		GetAmmoID( void ) const;
};

LINK_ENTITY_TO_CLASS( item_weapon_snark, CItem_WeaponSnark );

int CItem_WeaponSnark::BloodColor( void )
{
	return BLOOD_COLOR_YELLOW;
}

int CItem_WeaponSnark::GetItemID( void ) const
{
	return 19;
}

int CItem_WeaponSnark::GetWeaponID( void ) const
{
	return WEAPON_SNARK;
}

int CItem_WeaponSnark::GetAmmoCount( void ) const
{
	return sk_item_ammo_snark_pickup.GetInt();
}

int CItem_WeaponSnark::GetAmmoID( void ) const
{
	return 12;
}
