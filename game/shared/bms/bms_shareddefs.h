//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa shared definitions and helpers.
//
//=============================================================================//

#ifndef BMS_SHAREDDEFS_H
#define BMS_SHAREDDEFS_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
class C_BaseAnimating;
#define CBaseAnimating C_BaseAnimating
#else
class CBaseAnimating;
#endif

bool GetBoneMergePosition( CBaseAnimating *pEntity, Vector *pOrigin, QAngle *pAngles, CBaseAnimating *pFollow );

// Returned by CBaseCombatWeapon::GetWeaponID() and the weapon pickups' GetItemID()
enum BlackMesaWeaponID_t
{
	WEAPON_357 = 0,
	WEAPON_CROSSBOW,
	WEAPON_CROWBAR,
	WEAPON_FRAG,
	WEAPON_GLOCK,
	WEAPON_GLUON,
	WEAPON_HIVEHAND,
	WEAPON_MP5,
	WEAPON_RPG,
	WEAPON_SATCHEL,
	WEAPON_SHOTGUN,
	WEAPON_SNARK,
	WEAPON_TAU,
	WEAPON_TRIPMINE,
	WEAPON_HEADCRAB,
	WEAPON_ASSASSIN_GLOCK,

	WEAPON_MAX
};

#define ITEM_MAX		30
#define AMMO_MAX		17
#define DETENATOR_MAX	22

const char *WeaponIDToClassname( int iWeaponID );
int ClassnameToWeaponID( const char *pszClassname );
const char *ItemIDToClassname( int iItemID );
int ClassnameToItemID( const char *pszClassname );
const char *AmmoIDToAmmoName( int iAmmoID );
int AmmoNameToAmmoID( const char *pszAmmoName );
const char *DetenatorIDToClassname( int iDetenatorID );
int ClassnameToDetenatorID( const char *pszClassname );

#endif // BMS_SHAREDDEFS_H
