//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Names behind the ID numbers in bms_shareddefs.h, and Black Mesa's collision group rules
//
//=============================================================================//

#include "cbase.h"
#include "bms_shareddefs.h"
#include "usermessages.h"
#include "shake.h"
#include "voice_gamemgr.h"
#include "haptics/haptic_msgs.h"
#include "tier1/tokenset.h"
#include "hl2_shareddefs.h"
#include "KeyValues.h"
#include "movevars_shared.h"
#include "bms_basegrenade.h"
#include "bone_setup.h"
#ifndef CLIENT_DLL
#include "physics.h"
#include "player.h"
#include "props.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL
// How long each lingering damage type stays active on the player, in steps of 2 seconds. No damage is dealt
// during that time: poison and drowning give health back, the others only keep their HUD icon on.
// See CBlackMesaPlayer::CheckTimeBasedDamage.
TimeBasedDamage_t g_timedBasedDamage[CDMG_TIMEBASED] =
{
	{ DMG_PARALYZE,		2 },
	{ DMG_NERVEGAS,		2 },
	{ DMG_POISON,		9 },
	{ DMG_RADIATION,	2 },
	{ DMG_DROWNRECOVER,	4 },
	{ DMG_ACID,			2 },
	{ DMG_SLOWBURN,		2 },
	{ DMG_SLOWFREEZE,	2 },
};
#endif
#line 28
const char *s_szWeaponClassNames[WEAPON_MAX] =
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

const char *s_szItemClassNames[ITEM_MAX] =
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

const char *s_szAmmoNames[AMMO_MAX] =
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

const char *s_szDetenatorClassNames[DETENATOR_MAX] =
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

	return s_szWeaponClassNames[iWeaponID];
}

int ClassnameToWeaponID( const char *pszClassname )
{
	for ( int i = 0; i < WEAPON_MAX; i++ )
	{
		if ( !strcmp( s_szWeaponClassNames[i], pszClassname ) )
			return i;
	}

	return -1;
}

const char *ItemIDToClassname( int iItemID )
{
	if ( iItemID < 0 || iItemID >= ITEM_MAX )
		return "";

	return s_szItemClassNames[iItemID];
}

// Only pass names that are in the list: the last entry is NULL, so an unknown name crashes in strcmp
int ClassnameToItemID( const char *pszClassname )
{
	for ( int i = 0; i < ITEM_MAX; i++ )
	{
		if ( !strcmp( s_szItemClassNames[i], pszClassname ) )
			return i;
	}

	return -1;
}

const char *AmmoIDToAmmoName( int iAmmoID )
{
	if ( iAmmoID < 1 || iAmmoID >= AMMO_MAX )
		return "";

	return s_szAmmoNames[iAmmoID];
}

int AmmoNameToAmmoID( const char *pszAmmoName )
{
	for ( int i = 0; i < AMMO_MAX; i++ )
	{
		if ( !strcmp( s_szAmmoNames[i], pszAmmoName ) )
			return i;
	}

	return -1;
}

const char *DetenatorIDToClassname( int iDetenatorID )
{
	if ( iDetenatorID < 0 || iDetenatorID >= DETENATOR_MAX )
		return "";

	return s_szDetenatorClassNames[iDetenatorID];
}

int ClassnameToDetenatorID( const char *pszClassname )
{
	for ( int i = 0; i < DETENATOR_MAX; i++ )
	{
		if ( !strcmp( s_szDetenatorClassNames[i], pszClassname ) )
			return i;
	}

	return -1;
}

#ifdef CLIENT_DLL
// 1 = baby headcrabs block the player's walking. Set the client and server cvar to the same value.
ConVar dev_bebcrab_block_player_movement_client( "dev_bebcrab_block_player_movement_client", "0", 0 );
#define dev_bebcrab_block_player_movement dev_bebcrab_block_player_movement_client
#else
ConVar dev_bebcrab_block_player_movement_server( "dev_bebcrab_block_player_movement_server", "0", 0 );
#define dev_bebcrab_block_player_movement dev_bebcrab_block_player_movement_server
#endif

// Called by every game rules class. true = these two collision groups block each other. The groups are sorted
// first, so collisionGroup0 is always the lower number. The numbers are in hl2_shareddefs.h.
bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 )
{
	if ( collisionGroup0 > collisionGroup1 )
	{
		// swap so that lowest is always first
		int tmp = collisionGroup0;
		collisionGroup0 = collisionGroup1;
		collisionGroup1 = tmp;
	}

	// No code puts anything in group 21 or 27. 21 acts like the Gonarch's group here. 27 is an NPC that
	// passes through players, scripted NPCs, NPC_ACTORs, grenades and others in group 27.
	if ( ( collisionGroup0 == BMSCOLLISION_GROUP_GONARCH || collisionGroup0 == BMSCOLLISION_GROUP_21 ) &&
		 ( collisionGroup1 == BMSCOLLISION_GROUP_GONARCH || collisionGroup1 == BMSCOLLISION_GROUP_21 ) )
		return false;

	if ( collisionGroup0 == BMSCOLLISION_GROUP_GONARCH && collisionGroup1 == BMSCOLLISION_GROUP_BABYCRAB )
		return false;

	if ( collisionGroup0 == BMSCOLLISION_GROUP_NIHILANTH && collisionGroup1 == BMSCOLLISION_GROUP_NIHILANTH )
		return false;

	if ( !dev_bebcrab_block_player_movement.GetBool() && collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT && collisionGroup1 == BMSCOLLISION_GROUP_BABYCRAB )
		return false;

	// NPC_ACTOR = an NPC the player can walk through
	if ( collisionGroup1 == COLLISION_GROUP_NPC_ACTOR )
	{
		if ( collisionGroup0 == COLLISION_GROUP_PLAYER || collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT )
			return false;

		collisionGroup1 = COLLISION_GROUP_NPC;
	}

	if ( collisionGroup0 == COLLISION_GROUP_NPC_ACTOR )
	{
		collisionGroup0 = COLLISION_GROUP_NPC_ACTOR;
	}
	else if ( collisionGroup0 == COLLISION_GROUP_NPC_SCRIPTED && collisionGroup1 == COLLISION_GROUP_NPC_SCRIPTED )
	{
		return false;
	}

	// Grenades pass through players, NPC_ACTORs and scripted NPCs, but hit normal NPCs
	if ( collisionGroup1 == BMSCOLLISION_GROUP_GRENADE )
	{
		if ( collisionGroup0 == COLLISION_GROUP_PLAYER ||
			 collisionGroup0 == COLLISION_GROUP_NPC_ACTOR ||
			 collisionGroup0 == COLLISION_GROUP_NPC_SCRIPTED ||
			 collisionGroup0 == BMSCOLLISION_GROUP_27 ||
			 collisionGroup0 == BMSCOLLISION_GROUP_GRENADE )
			return false;
	}

	if ( collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT )
	{
		if ( collisionGroup1 == BMSCOLLISION_GROUP_GRENADE ||
			 collisionGroup1 == BMSCOLLISION_GROUP_PROJECTILE ||
			 collisionGroup1 == BMSCOLLISION_GROUP_27 )
			return false;
	}

	// From here on grenades and projectiles follow the normal projectile rules: no debris, dropped weapons or
	// other projectiles
	if ( collisionGroup0 == BMSCOLLISION_GROUP_GRENADE || collisionGroup0 == BMSCOLLISION_GROUP_PROJECTILE )
		collisionGroup0 = COLLISION_GROUP_PROJECTILE;

	if ( collisionGroup1 == BMSCOLLISION_GROUP_GRENADE || collisionGroup1 == BMSCOLLISION_GROUP_PROJECTILE )
		collisionGroup1 = COLLISION_GROUP_PROJECTILE;

	if ( collisionGroup1 == BMSCOLLISION_GROUP_27 )
	{
		if ( collisionGroup0 == BMSCOLLISION_GROUP_27 ||
			 collisionGroup0 == COLLISION_GROUP_PLAYER ||
			 collisionGroup0 == COLLISION_GROUP_NPC_ACTOR ||
			 collisionGroup0 == COLLISION_GROUP_NPC_SCRIPTED )
			return false;
	}

	if ( collisionGroup0 == BMSCOLLISION_GROUP_27 )
		collisionGroup0 = COLLISION_GROUP_NPC;

	if ( collisionGroup1 == BMSCOLLISION_GROUP_27 )
		collisionGroup1 = COLLISION_GROUP_NPC;

	if ( ( collisionGroup0 == COLLISION_GROUP_PLAYER || collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT ) &&
		 collisionGroup1 == COLLISION_GROUP_PUSHAWAY )
		return false;

	if ( collisionGroup0 == COLLISION_GROUP_DEBRIS && collisionGroup1 == COLLISION_GROUP_PUSHAWAY )
		return true;

	if ( ( collisionGroup0 == COLLISION_GROUP_IN_VEHICLE ) || ( collisionGroup1 == COLLISION_GROUP_IN_VEHICLE ) )
		return false;

	if ( ( collisionGroup1 == COLLISION_GROUP_DOOR_BLOCKER ) && ( collisionGroup0 != COLLISION_GROUP_NPC ) )
		return false;

	if ( ( collisionGroup0 == COLLISION_GROUP_PLAYER ) && ( collisionGroup1 == COLLISION_GROUP_PASSABLE_DOOR ) )
		return false;

	if ( collisionGroup0 == COLLISION_GROUP_DEBRIS || collisionGroup0 == COLLISION_GROUP_DEBRIS_TRIGGER )
		return false;

	if ( ( collisionGroup0 == COLLISION_GROUP_DISSOLVING ) || ( collisionGroup1 == COLLISION_GROUP_DISSOLVING ) )
	{
		if ( collisionGroup0 != COLLISION_GROUP_NONE )
			return false;
	}

	if ( collisionGroup0 == COLLISION_GROUP_INTERACTIVE_DEBRIS && collisionGroup1 == COLLISION_GROUP_INTERACTIVE_DEBRIS )
		return false;

	if ( collisionGroup0 == COLLISION_GROUP_INTERACTIVE_DEBRIS && ( collisionGroup1 == COLLISION_GROUP_PLAYER_MOVEMENT || collisionGroup1 == COLLISION_GROUP_PLAYER ) )
		return false;

	if ( collisionGroup0 == COLLISION_GROUP_BREAKABLE_GLASS && collisionGroup1 == COLLISION_GROUP_BREAKABLE_GLASS )
		return false;

	if ( collisionGroup1 == COLLISION_GROUP_INTERACTIVE && collisionGroup0 != COLLISION_GROUP_NONE )
		return false;

	if ( collisionGroup1 == COLLISION_GROUP_PROJECTILE )
	{
		if ( collisionGroup0 == COLLISION_GROUP_DEBRIS ||
			 collisionGroup0 == COLLISION_GROUP_WEAPON ||
			 collisionGroup0 == COLLISION_GROUP_PROJECTILE )
			return false;
	}

	if ( collisionGroup1 == COLLISION_GROUP_WEAPON )
	{
		if ( collisionGroup0 == COLLISION_GROUP_VEHICLE ||
			 collisionGroup0 == COLLISION_GROUP_PLAYER ||
			 collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT ||
			 collisionGroup0 == COLLISION_GROUP_NPC )
			return false;
	}

	if ( collisionGroup0 == COLLISION_GROUP_VEHICLE_CLIP || collisionGroup1 == COLLISION_GROUP_VEHICLE_CLIP )
	{
		if ( collisionGroup0 == COLLISION_GROUP_VEHICLE )
			return true;
		return false;
	}

	// prop_dynamic with its "ignore NPC collisions" setting on: only NPCs pass through it
	if ( collisionGroup1 == BMSCOLLISION_GROUP_DYNAMIC_PROP )
	{
		if ( collisionGroup0 == COLLISION_GROUP_NPC ||
			 collisionGroup0 == BMSCOLLISION_GROUP_GONARCH ||
			 collisionGroup0 == HL2COLLISION_GROUP_HEADCRAB ||
			 collisionGroup0 == BMSCOLLISION_GROUP_BABYCRAB ||
			 collisionGroup0 == BMSCOLLISION_GROUP_27 )
			return false;
	}

	return true;
}

#ifndef CLIENT_DLL
// Breakables with 10 health or less. Ground bots walk straight into these and break them.
bool IsFlimsy( CBaseEntity *pEntity )
{
	if ( pEntity->GetCollisionGroup() != COLLISION_GROUP_BREAKABLE_GLASS && pEntity->GetCollisionGroup() != COLLISION_GROUP_NONE )
		return false;

	if ( pEntity->m_takedamage == DAMAGE_YES && pEntity->GetHealth() <= 10.0f )
	{
		if ( pEntity->ClassMatches( "func_breakable_surf" ) )
			return true;
		else if ( pEntity->ClassMatches( "func_breakable" ) )
			return true;
		else if ( dynamic_cast< CBreakableProp * >( pEntity ) != NULL )
			return true;
	}

	return false;
}

#endif // !CLIENT_DLL
#ifndef BMS_WIN32_SERVER
#include "bms_shared_utils.inc"
#include "bms_usermessages.inc"
#endif

// Names of the DMG_ bits, used for the HUD's damage icons (vgui/hud/damage_<name>). Lookups stop at the
// AIRBOAT entry because its name is NULL, so DISSOLVE, BUCKSHOT and the others after it are never found.
static const tokenset_t< unsigned int > s_damageClassNames[] =
{
	{ "GENERIC",				DMG_GENERIC },
	{ "CRUSH",					DMG_CRUSH },
	{ "BULLET",					DMG_BULLET },
	{ "SLASH",					DMG_SLASH },
	{ "BURN",					DMG_BURN },
	{ "FREEZE",					(1 << 4) },
	{ "FALL",					DMG_FALL },
	{ "BLAST",					DMG_BLAST },
	{ "CLUB",					DMG_CLUB },
	{ "SHOCK",					DMG_SHOCK },
	{ "SONIC",					DMG_SONIC },
	{ "ENERGYBEAM",				DMG_ENERGYBEAM },
	{ "PREVENT_PHYSICS_FORCE",	DMG_PREVENT_PHYSICS_FORCE },
	{ "NEVERGIB",				DMG_NEVERGIB },
	{ "ALWAYSGIB",				DMG_ALWAYSGIB },
	{ "DROWN",					DMG_DROWN },
	{ "PARALYZE",				DMG_PARALYZE },
	{ "NERVEGAS",				DMG_NERVEGAS },
	{ "POISON",					DMG_POISON },
	{ "RADIATION",				DMG_RADIATION },
	{ "DROWNRECOVER",			DMG_DROWNRECOVER },
	{ "ACID",					DMG_ACID },
	{ "SLOWBURN",				DMG_SLOWBURN },
	{ "SLOWFREEZE",				(1 << 22) },
	{ "REMOVENORAGDOLL",		(1 << 23) },
	{ "PLASMA",					DMG_PLASMA },
	{ NULL,						DMG_AIRBOAT },
#if defined( BMS_SCOUT_GAME_SERVER ) || defined( OSX ) || ( defined( LINUX ) && defined( PLATFORM_64BITS ) ) || ( defined( CLIENT_DLL ) && ( defined( _MSC_VER ) || defined( LINUX ) ) )
	// The high damage bits follow the unnamed AIRBOAT entry.
	{ "DISSOLVE",				DMG_DISSOLVE },
	{ "BLAST_SURFACE",			DMG_BLAST_SURFACE },
	{ "DIRECT",					DMG_DIRECT },
	{ "BUCKSHOT",				DMG_BUCKSHOT },
	{ "SNIPER",					DMG_SNIPER },
#endif
};

const char *DamageIDToClassname( unsigned int iDamageID )
{
	return s_damageClassNames->GetNameByToken( 1 << iDamageID );
}

unsigned int ClassnameToDamageID( const char *pszClassname )
{
	return s_damageClassNames->GetTokenI( pszClassname );
}
