//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa shared definitions and helpers.
//
//=============================================================================//

#include "cbase.h"
#include "bms_shareddefs.h"
#include "usermessages.h"
#include "shake.h"
#include "voice_gamemgr.h"
#include "haptics/haptic_msgs.h"
#include "tier1/tokenset.h"
#ifndef CLIENT_DLL
#include "bms_basegrenade.h"
#include "hl2_shareddefs.h"
#include "bone_setup.h"
#include "physics.h"
#include "player.h"
#endif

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

#ifndef CLIENT_DLL
bool CTraceFilterCollisionGrenades::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	if ( !PassServerEntityFilter( pHandleEntity, m_pPassEnt ) )
		return false;

	CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
	if ( pEntity )
	{
		if ( pEntity == m_pPassEnt2 )
			return false;
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_PROJECTILE )
			return false;
		if ( pEntity->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE )
			return false;
		if ( pEntity->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
			return false;
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_DEBRIS )
			return false;
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_NONE )
			return false;

		return true;
	}

	return true;
}
static bool IsInvalidBoneMergeOrigin( const Vector &vec )
{
	return vec.x == FLT_MAX && vec.y == FLT_MAX && vec.z == FLT_MAX;
}

bool GetBoneMergePosition( CBaseAnimating *pEntity, Vector *pOrigin, QAngle *pAngles, CBaseAnimating *pFollow )
{
	if ( !pEntity )
		return false;

	if ( !pFollow )
	{
		if ( !pEntity->IsFollowingEntity() )
			return false;

		pFollow = pEntity->GetFollowedEntity()->GetBaseAnimating();
		if ( !pFollow )
			return false;
	}

	CStudioHdr *pFollowHdr = pFollow->GetModelPtr();
	CStudioHdr *pHdr = pEntity->GetModelPtr();

	for ( int i = 0; i < pFollowHdr->numbones(); i++ )
	{
		int iBone = Studio_BoneIndexByName( pHdr, pFollowHdr->pBone( i )->pszName() );
		if ( iBone == -1 )
			continue;

		matrix3x4_t followBones[MAXSTUDIOBONES];
		pFollow->SetupBones( followBones, BONE_USED_BY_ANYTHING );

		matrix3x4_t boneLocal, boneLocalInv, boneWorld;
		SetupSingleBoneMatrix( pHdr, pEntity->GetSequence(), 0, iBone, boneLocal );
		MatrixInvert( boneLocal, boneLocalInv );
		ConcatTransforms( followBones[i], boneLocalInv, boneWorld );

		if ( pAngles )
			MatrixAngles( boneWorld, *pAngles );
		if ( pOrigin )
			MatrixGetColumn( boneWorld, 3, *pOrigin );

		return true;
	}

	return false;
}

bool GenerateBoneMergePosition( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( !pEntity || !pOwner )
		return false;

	vecOrigin.Invalidate();
	angAngles.Invalidate();

	if ( pOwner->IsPlayer() )
	{
		CBaseViewModel *pViewModel = ToBasePlayer( pOwner )->GetViewModel( 0, true );
		pViewModel->SetAbsOrigin( pOwner->EyePosition() );
		pViewModel->SetAbsAngles( pOwner->EyeAngles() );

		if ( GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pViewModel ) )
		{
			Vector vecForward, vecRight, vecUp;
			pOwner->GetVectors( &vecForward, &vecRight, &vecUp );

			Vector vecDelta = vecOrigin - pOwner->EyePosition();
			float flForward = DotProduct( vecDelta, vecForward ) * 2.0f;
			float flRight = DotProduct( vecDelta, vecRight ) * 2.0f;
			float flUp = DotProduct( vecDelta, vecUp ) * 2.0f;
			Vector vecEnd = pOwner->EyePosition() + vecForward * flForward + vecRight * flRight + vecUp * flUp;

			trace_t tr;
			UTIL_TraceEntity( pEntity, pOwner->EyePosition(), vecEnd, pEntity->PhysicsSolidMaskForEntity(), &tr );
			vecOrigin = tr.endpos;
			if ( tr.startsolid || tr.allsolid )
				vecOrigin.Invalidate();
		}
	}
	else if ( pOwner->IsNPC() )
	{
		CBaseCombatWeapon *pWeapon = pOwner->MyCombatCharacterPointer()->GetActiveWeapon();
		if ( GetBoneMergePosition( pWeapon, &vecOrigin, &angAngles, pOwner ) )
		{
			pWeapon->SetAbsOrigin( vecOrigin );
			pWeapon->SetAbsAngles( angAngles );
			if ( !GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pWeapon ) )
			{
				vecOrigin.Invalidate();
				return false;
			}
		}
	}
	else
	{
		if ( !GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pOwner ) )
		{
			vecOrigin.Invalidate();
			return false;
		}

		for ( CBaseEntity *pFollower = gEntList.FindEntityByClassname( NULL, "phys_bone_follower" ); pFollower;
			pFollower = gEntList.FindEntityByClassname( pFollower, "phys_bone_follower" ) )
		{
			if ( pFollower->GetOwnerEntity() == pOwner )
				PhysDisableEntityCollisions( pFollower, pEntity );
		}
	}

	if ( IsInvalidBoneMergeOrigin( vecOrigin ) )
		return false;

	return vecOrigin.IsValid();
}

bool GenerateWeaponTracedBoneMergePosition( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( !pOwner )
		return false;

	vecOrigin = pOwner->EyePosition();
	angAngles = pOwner->EyeAngles();

	Vector vecForward;
	AngleVectors( angAngles, &vecForward );

	vecOrigin = pOwner->EyePosition();
	vecOrigin.z -= 10.0f;
	angAngles = pOwner->EyeAngles();

	return true;
}

bool GenerateWeaponTracedBoneMergePositionDentenatorVersion( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( !pOwner )
		return false;

	vecOrigin = pOwner->EyePosition();
	angAngles = pOwner->EyeAngles();

	Vector vecForward;
	AngleVectors( angAngles, &vecForward );

	if ( !GenerateBoneMergePosition( pEntity, vecOrigin, angAngles, pOwner ) )
	{
		vecOrigin = pOwner->EyePosition();
		angAngles = pOwner->EyeAngles();
		return true;
	}

	trace_t tr;
	if ( pOwner->MyCombatCharacterPointer() )
	{
		CTraceFilterSkipTwoEntities filter( pOwner, pOwner->MyCombatCharacterPointer()->GetActiveWeapon(), COLLISION_GROUP_NONE );
		UTIL_TraceLine( pOwner->EyePosition(), vecOrigin, MASK_SHOT, &filter, &tr );
	}
	else
	{
		CTraceFilterSimple filter( pOwner, COLLISION_GROUP_NONE );
		UTIL_TraceLine( pOwner->EyePosition(), vecOrigin, MASK_SHOT, &filter, &tr );
	}

	vecOrigin = tr.endpos;

	Vector vecDir = tr.endpos - tr.startpos;
	if ( vecDir.IsZero() )
		return true;

	VectorNormalize( vecDir );
	VectorAngles( vecDir, angAngles );
	return true;
}

CBaseAnimating *CreateWeaponTracedBoneMergeEntity( const char *pszClassname, CBaseAnimating *pOwner )
{
	if ( !pOwner )
		return NULL;

	CBaseEntity *pEntity = CreateEntityByName( pszClassname );
	if ( !pEntity )
		return NULL;

	CBaseAnimating *pAnimating = pEntity->GetBaseAnimating();
	if ( !pAnimating )
	{
		UTIL_RemoveImmediate( pEntity );
		return NULL;
	}

	pAnimating->SetOwnerEntity( pOwner );
	pAnimating->SetAbsOrigin( pOwner->GetAbsOrigin() );
	pAnimating->SetAbsAngles( pOwner->GetAbsAngles() );
	DispatchSpawn( pAnimating );

	Vector vecOrigin;
	QAngle angAngles;
	if ( !GenerateWeaponTracedBoneMergePosition( pAnimating, vecOrigin, angAngles, pOwner ) )
	{
		UTIL_RemoveImmediate( pAnimating );
		return NULL;
	}

	if ( pAnimating->VPhysicsGetObject() )
	{
		pAnimating->VPhysicsGetObject()->SetPosition( vecOrigin, angAngles, true );
	}
	else
	{
		pAnimating->SetAbsOrigin( vecOrigin );
		pAnimating->SetAbsAngles( angAngles );
	}

	return pAnimating;
}

CTraceFilterCollisionGrenades::CTraceFilterCollisionGrenades( const IHandleEntity *passentity, const IHandleEntity *passentity2 )
	: m_pPassEnt( passentity ), m_pPassEnt2( passentity2 )
{
}

#endif // !CLIENT_DLL

void RegisterUserMessages( void )
{
	usermessages->Register( "Geiger", 1 );
	usermessages->Register( "Train", 1 );
	usermessages->Register( "HudText", -1 );
	usermessages->Register( "SayText", -1 );
	usermessages->Register( "SayText2", -1 );
	usermessages->Register( "TextMsg", -1 );
	usermessages->Register( "HudMsg", -1 );
	usermessages->Register( "ResetHUD", 1);		// called every respawn
	usermessages->Register( "GameTitle", 0 );
	usermessages->Register( "ItemPickup", -1 );
	usermessages->Register( "ShowMenu", -1 );
	usermessages->Register( "Shake", 13 );
	usermessages->Register( "Fade", 10 );
	usermessages->Register( "VGUIMenu", -1 );	// Show VGUI menu
	usermessages->Register( "Rumble", 3 );	// Send a rumble to a controller
	usermessages->Register( "Battery", 2 );
	usermessages->Register( "Damage", 18 );		// BUG: floats are sent for coords, no variable bitfields in hud & fixed size Msg
	usermessages->Register( "VoiceMask", VOICE_MAX_PLAYERS_DW*4 * 2 + 1 );
	usermessages->Register( "RequestState", 0 );
	usermessages->Register( "CloseCaption", -1 ); // Show a caption (by string id number)(duration in 10th of a second)
	usermessages->Register( "HintText", -1 );	// Displays hint text display
	usermessages->Register( "KeyHintText", -1 );	// Displays hint text display
	usermessages->Register( "SquadMemberDied", 0 );
	usermessages->Register( "AmmoDenied", 2 );
	usermessages->Register( "CreditsMsg", 1 );
	usermessages->Register( "LogoTimeMsg", 4 );
	usermessages->Register( "AchievementEvent", -1 );
	usermessages->Register( "AmmoPickup", -1 );
	usermessages->Register( "TakeDamage", -1 );
	usermessages->Register( "TakeNoFallDamage", -1 );
	usermessages->Register( "TakeHealth", -1 );
	usermessages->Register( "TakeArmor", -1 );
	usermessages->Register( "TakeRadiationAmmo", -1 );
	usermessages->Register( "StartTouchPool", -1 );
	usermessages->Register( "EndTouchPool", -1 );
	usermessages->Register( "IntroCredits", -1 );

#ifndef _X360
	// NVNT register haptic user messages
	RegisterHapticMessages();
#endif
}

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
};

const char *DamageIDToClassname( unsigned int iDamageID )
{
	return s_damageClassNames->GetNameByToken( 1 << iDamageID );
}

unsigned int ClassnameToDamageID( const char *pszClassname )
{
	return s_damageClassNames->GetToken( pszClassname );
}
