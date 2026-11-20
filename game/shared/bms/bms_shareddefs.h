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
class C_BaseEntity;
#define CBaseEntity C_BaseEntity
class C_BaseAnimating;
#define CBaseAnimating C_BaseAnimating
#else
class CBaseEntity;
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

// Returned by DetenatorIDToClassname() for grenades and projectiles
enum BMDetenatorID
{
	DETENATOR_MP5_CONTACT = 0,
	DETENATOR_FRAG,
	DETENATOR_TRIPMINE,
	DETENATOR_SATCHEL,
	DETENATOR_RPG,
	DETENATOR_APACHE_RPG,
	DETENATOR_BOLT,
	DETENATOR_SPIT,
	DETENATOR_ELECTRIC_BALL,
	DETENATOR_TANK_SHELL,
	DETENATOR_MORTAR_SMALL,
	DETENATOR_MORTAR_LARGE,
	DETENATOR_HORNET,
	DETENATOR_NUKE,
	DETENATOR_TOW,
	DETENATOR_ELECTRIC_BALL_LARGE,
	DETENATOR_THUNDERBALL,
	DETENATOR_ELECTROCLUSTER_PARENT,
	DETENATOR_ELECTROCLUSTER_INTERMEDIATE,
	DETENATOR_ELECTROCLUSTER_CHUNK,
	DETENATOR_ELECTRIC_BALL_2,
	DETENATOR_ELECTRIC_BALL_LARGE_2,

	DETENATOR_MAX
};

#define ITEM_MAX		30
#define AMMO_MAX		17

struct SBodygroupOverride
{
	string_t	m_iszBodygroup;
	int			m_nValue;
};

const char *WeaponIDToClassname( int iWeaponID );
int ClassnameToWeaponID( const char *pszClassname );
#ifndef CLIENT_DLL
class CBaseAnimating;
CBaseAnimating *CreateWeaponTracedBoneMergeEntity( const char *pszClassname, CBaseAnimating *pOwner );
bool GenerateWeaponTracedBoneMergePosition( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner );
bool GenerateWeaponTracedBoneMergePositionDentenatorVersion( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner );
#endif
const char *DamageIDToClassname( unsigned int iDamageID );
unsigned int ClassnameToDamageID( const char *pszClassname );
const char *ItemIDToClassname( int iItemID );
int ClassnameToItemID( const char *pszClassname );
const char *AmmoIDToAmmoName( int iAmmoID );
int AmmoNameToAmmoID( const char *pszAmmoName );
const char *DetenatorIDToClassname( int iDetenatorID );
int ClassnameToDetenatorID( const char *pszClassname );

class KeyValues;
bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 );
void ConvertFloatToCString( float flValue, char *pszBuffer, int iBufferSize, int iUnused );
void ParseVector( KeyValues *pKV, const char *pszKey, Vector &vec );
Vector VecCheckHullThrowTolerance( CBaseEntity *pEdict, const Vector &vecSpot1, const Vector &vecSpot2, const Vector &vecMins, const Vector &vecMaxs, float flSpeed, float flGravityScale, float flTolerance, trace_t *ptr );
#ifndef CLIENT_DLL
bool IsFlimsy( CBaseEntity *pEntity );

struct TimeBasedDamage_t
{
	int		bitsDamage;
	byte	nDuration;
};
extern TimeBasedDamage_t g_timedBasedDamage[CDMG_TIMEBASED];
#endif

#endif // BMS_SHAREDDEFS_H
