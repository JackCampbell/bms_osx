//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa shared definitions and helpers.
//
//=============================================================================//

#include "cbase.h"
#include "bms_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const char *s_pszWeaponClassnames[WEAPON_MAX] =
{
	"weapon_357",
	"weapon_crossbow",
	"weapon_crowbar",
	"weapon_frag",
	"weapon_glock",
	"weapon_gluon",
	"weapon_hivehand",
	"weapon_mp5",
	"weapon_rpg",
	"weapon_satchel",
	"weapon_shotgun",
	"weapon_snark",
	"weapon_tau",
	"weapon_tripmine",
	"weapon_headcrab",
	"weapon_assassin_glock",
};

static const char *s_pszItemClassnames[ITEM_MAX] =
{
	"item_ammo_glock",
	"item_ammo_mp5",
	"item_ammo_357",
	"item_ammo_crossbow",
	"item_ammo_shotgun",
	"item_ammo_energy",
	"item_grenade_mp5",
	"item_grenade_rpg",
	"item_weapon_357",
	"item_weapon_crossbow",
	"item_weapon_crowbar",
	"item_weapon_frag",
	"item_weapon_glock",
	"item_weapon_gluon",
	"item_weapon_hivehand",
	"item_weapon_mp5",
	"item_weapon_rpg",
	"item_weapon_satchel",
	"item_weapon_shotgun",
	"item_weapon_snark",
	"item_weapon_tau",
	"item_weapon_tripmine",
	"item_healthkit",
	"item_battery",
	"item_longjump",
	"item_suit",
	"item_syringe",
	"item_ammo_box",
	"prop_soda",
	NULL,
};

static const char *s_pszAmmoNames[AMMO_MAX] =
{
	"default",
	"9mm",
	"357",
	"bolt",
	"buckshot",
	"energy",
	"grenade_mp5",
	"grenade_rpg",
	"grenade_frag",
	"grenade_satchel",
	"grenade_tripmine",
	"grenade_hornet",
	"snark",
	"50cal",
	"sentry",
	"SniperRound",
	"SniperPenetratedRound",
};

static const char *s_pszDetenatorClassnames[DETENATOR_MAX] =
{
	"grenade_mp5_contact",
	"grenade_frag",
	"grenade_tripmine",
	"grenade_satchel",
	"grenade_rpg",
	"grenade_apache_rpg",
	"grenade_bolt",
	"grenade_spit",
	"projectile_electric_ball",
	"grenade_tank_shell",
	"grenade_mortar_small",
	"grenade_mortar_large",
	"grenade_hornet",
	"grenade_nuke",
	"grenade_tow",
	"projectile_electric_ball_large",
	"projectile_thunderball",
	"projectile_electrocluster_parent",
	"projectile_electrocluster_intermediate",
	"projectile_electrocluster_chunk",
	"projectile_electric_ball",
	"projectile_electric_ball_large",
};

const char *WeaponIDToClassname( int iWeaponID )
{
	if ( iWeaponID < 0 || iWeaponID >= WEAPON_MAX )
		return "";

	return s_pszWeaponClassnames[iWeaponID];
}

int ClassnameToWeaponID( const char *pszClassname )
{
	for ( int i = 0; i < WEAPON_MAX; i++ )
	{
		if ( !strcmp( s_pszWeaponClassnames[i], pszClassname ) )
			return i;
	}

	return -1;
}

const char *ItemIDToClassname( int iItemID )
{
	if ( iItemID < 0 || iItemID >= ITEM_MAX )
		return "";

	return s_pszItemClassnames[iItemID];
}

int ClassnameToItemID( const char *pszClassname )
{
	for ( int i = 0; i < ITEM_MAX; i++ )
	{
		if ( !strcmp( s_pszItemClassnames[i], pszClassname ) )
			return i;
	}

	return -1;
}

const char *AmmoIDToAmmoName( int iAmmoID )
{
	if ( iAmmoID < 1 || iAmmoID >= AMMO_MAX )
		return "";

	return s_pszAmmoNames[iAmmoID];
}

int AmmoNameToAmmoID( const char *pszAmmoName )
{
	for ( int i = 0; i < AMMO_MAX; i++ )
	{
		if ( !strcmp( s_pszAmmoNames[i], pszAmmoName ) )
			return i;
	}

	return -1;
}

const char *DetenatorIDToClassname( int iDetenatorID )
{
	if ( iDetenatorID < 0 || iDetenatorID >= DETENATOR_MAX )
		return "";

	return s_pszDetenatorClassnames[iDetenatorID];
}

int ClassnameToDetenatorID( const char *pszClassname )
{
	for ( int i = 0; i < DETENATOR_MAX; i++ )
	{
		if ( !strcmp( s_pszDetenatorClassnames[i], pszClassname ) )
			return i;
	}

	return -1;
}
