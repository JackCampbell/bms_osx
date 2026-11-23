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
static const char *s_szWeaponClassNames[WEAPON_MAX] =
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

static const char *s_szItemClassNames[ITEM_MAX] =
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

static const char *s_szAmmoNames[AMMO_MAX] =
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

static const char *s_szDetenatorClassNames[DETENATOR_MAX] =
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
ConVar dev_bebcrab_block_player_movement_client( "dev_bebcrab_block_player_movement_client", "0", 0 );
#define dev_bebcrab_block_player_movement dev_bebcrab_block_player_movement_client
#else
ConVar dev_bebcrab_block_player_movement_server( "dev_bebcrab_block_player_movement_server", "0", 0 );
#define dev_bebcrab_block_player_movement dev_bebcrab_block_player_movement_server
#endif

bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 )
{
	if ( collisionGroup0 > collisionGroup1 )
	{
		// swap so that lowest is always first
		::V_swap( collisionGroup0, collisionGroup1 );
	}

	if ( ( collisionGroup0 == BMSCOLLISION_GROUP_GONARCH || collisionGroup0 == BMSCOLLISION_GROUP_21 ) &&
		 ( collisionGroup1 == BMSCOLLISION_GROUP_GONARCH || collisionGroup1 == BMSCOLLISION_GROUP_21 ) )
		return false;

	if ( collisionGroup0 == BMSCOLLISION_GROUP_GONARCH && collisionGroup1 == BMSCOLLISION_GROUP_BABYCRAB )
		return false;

	if ( collisionGroup0 == BMSCOLLISION_GROUP_NIHILANTH && collisionGroup1 == BMSCOLLISION_GROUP_NIHILANTH )
		return false;

	if ( !dev_bebcrab_block_player_movement.GetBool() && collisionGroup0 == COLLISION_GROUP_PLAYER_MOVEMENT && collisionGroup1 == BMSCOLLISION_GROUP_BABYCRAB )
		return false;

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
#line 390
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

#line 418
void ConvertFloatToCString( float flValue, char *pszBuffer, int iBufferSize, int iUnused )
{
	V_snprintf( pszBuffer, iBufferSize, "%f", flValue );
	pszBuffer[iBufferSize - 1] = '\0';

	char *pszDot = strchr( pszBuffer, '.' );
	if ( !pszDot )
		return;

	char *pszEnd = pszBuffer + strlen( pszBuffer ) - 1;
	while ( pszEnd > pszDot && *pszEnd == '0' )
	{
		*pszEnd = '\0';
		pszEnd--;
	}

	if ( pszEnd == pszDot )
		*pszEnd = '\0';
}

#line 439
Vector VecCheckHullThrowTolerance( CBaseEntity *pEdict, const Vector &vecSpot1, const Vector &vecSpot2, const Vector &vecMins, const Vector &vecMaxs, float flSpeed, float flGravityScale, float flTolerance, trace_t *ptr )
{
	Vector vecGrenadeVel = ( vecSpot2 - vecSpot1 );
	float flGravity = sv_gravity.GetFloat() * flGravityScale;

	trace_t tr;
	if ( !ptr )
		ptr = &tr;

	float time = vecGrenadeVel.Length() / flSpeed;

	Vector vecApex = vecSpot1 + ( vecSpot2 - vecSpot1 ) * 0.5f;
	vecApex.z += 0.5f * flGravity * ( time * time ) * 0.25f;

	UTIL_TraceHull( vecSpot1, vecApex, vecMins, vecMaxs, MASK_SOLID, pEdict, COLLISION_GROUP_NONE, ptr );
	if ( ptr->fraction != 1.0f )
	{
		return vec3_origin;
	}
	UTIL_TraceHull( vecApex, vecSpot2, vecMins, vecMaxs, MASK_SOLID_BRUSHONLY, pEdict, COLLISION_GROUP_NONE, ptr );
	if ( ptr->fraction != 1.0f )
	{
		if ( flTolerance <= 0.0f || DotProduct( ptr->endpos - vecSpot2, ptr->endpos - vecSpot2 ) < flTolerance * flTolerance )
			return vec3_origin;
	}

	vecGrenadeVel = vecGrenadeVel * ( 1.0f / time );
	vecGrenadeVel.z += flGravity * time * 0.5f;
	return vecGrenadeVel;
#line 468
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
	}

	if ( pFollow )
	{
		CStudioHdr *pFollowHdr = pFollow->GetModelPtr();
		CStudioHdr *pHdr = pEntity->GetModelPtr();

		for ( int i = 0; i < pFollowHdr->numbones(); i++ )
		{
			int iBone = Studio_BoneIndexByName( pHdr, pFollowHdr->pBone( i )->pszName() );
			if ( iBone == -1 )
				continue;

			matrix3x4_t followBones[MAXSTUDIOBONES];
#ifdef CLIENT_DLL
			pFollow->SetupBones( followBones, MAXSTUDIOBONES, BONE_USED_BY_ANYTHING, gpGlobals->curtime );
#else
#line 493
			pFollow->SetupBones( followBones, BONE_USED_BY_ANYTHING );
#endif
#line 494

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
	}

	return false;
}

#ifndef CLIENT_DLL
#line 511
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
			vecDelta = vecForward * ( DotProduct( vecDelta, vecForward ) * 2.0f )
				+ vecUp * ( DotProduct( vecDelta, vecUp ) * 2.0f )
				+ vecRight * ( DotProduct( vecDelta, vecRight ) * 2.0f )
				+ pOwner->EyePosition();

			trace_t tr;
			UTIL_TraceEntity( pEntity, pOwner->EyePosition(), vecDelta, pEntity->PhysicsSolidMaskForEntity(), &tr );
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
			}
		}
	}
	else
	{
		if ( GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pOwner ) )
		{
			for ( CBaseEntity *pFollower = gEntList.FindEntityByClassname( NULL, "phys_bone_follower" ); pFollower;
				pFollower = gEntList.FindEntityByClassname( pFollower, "phys_bone_follower" ) )
			{
				if ( pFollower->GetOwnerEntity() == pOwner )
					PhysDisableEntityCollisions( pFollower, pEntity );
			}
		}
		else
		{
			vecOrigin.Invalidate();
		}
	}

	return vecOrigin.IsValid();
#line 588
}

bool GenerateWeaponTracedBoneMergePosition( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( !pOwner )
		return false;

	vecOrigin = pOwner->EyePosition();
	angAngles = pOwner->EyeAngles();

	Vector vecForward;
	AngleVectors( angAngles, &vecForward );

	vecOrigin = pOwner->EyePosition() - Vector( 0, 0, 10.0f );
	angAngles = pOwner->EyeAngles();

	return true;
}

bool GenerateWeaponTracedBoneMergePositionDentenatorVersion( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( pOwner )
	{
		vecOrigin = pOwner->EyePosition();
		angAngles = pOwner->EyeAngles();

		Vector vecForward;
		AngleVectors( angAngles, &vecForward );

		if ( GenerateBoneMergePosition( pEntity, vecOrigin, angAngles, pOwner ) )
		{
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

			vecForward = tr.endpos - tr.startpos;
			if ( !vecForward.IsZero() )
			{
				vecForward.NormalizeInPlace();
				VectorAngles( vecForward, angAngles );
			}
		}
		else
		{
			vecOrigin = pOwner->EyePosition();
			angAngles = pOwner->EyeAngles();
		}

		return true;
	}

	return false;
}

CBaseAnimating *CreateWeaponTracedBoneMergeEntity( const char *pszClassname, CBaseAnimating *pOwner )
{
	if ( pOwner )
	{
		CBaseEntity *pEntity = CreateEntityByName( pszClassname );
		if ( pEntity )
		{
			CBaseAnimating *pAnimating = pEntity->GetBaseAnimating();
			if ( pAnimating )
			{
				pAnimating->SetOwnerEntity( pOwner );
				pAnimating->SetAbsOrigin( pOwner->GetAbsOrigin() );
				pAnimating->SetAbsAngles( pOwner->GetAbsAngles() );
				DispatchSpawn( pAnimating );

				QAngle angAngles;
				Vector vecOrigin;
				if ( GenerateWeaponTracedBoneMergePosition( pAnimating, vecOrigin, angAngles, pOwner ) )
				{
					if ( pAnimating->VPhysicsGetObject() )
					{
						pAnimating->VPhysicsGetObject()->SetPosition( vecOrigin, angAngles, true );
					}
					else
					{
						pAnimating->SetAbsOrigin( vecOrigin );
						pAnimating->SetAbsAngles( angAngles );
					}
				}
				else
				{
					UTIL_RemoveImmediate( pAnimating );
					pAnimating = NULL;
				}
				return pAnimating;
			}
			UTIL_RemoveImmediate( pEntity );
		}
	}
	return NULL;
#line 690
}
#endif // !CLIENT_DLL

void ParseVector( KeyValues *pKV, const char *pszKey, Vector &vec )
{
	vec.z = 0.0f; vec.y = 0.0f; vec.x = 0.0f;

	if ( !pKV || !pszKey )
		return;

	const char *pszValue = pKV->GetString( pszKey, "0 0 0" );
	if ( !pszValue || !*pszValue )
		return;

	float x = 0, y = 0, z = 0;
	if ( sscanf( pszValue, "%f %f %f", &x, &y, &z ) == 3 )
	{
		vec.x = x;
		vec.y = y;
		vec.z = z;
	}
}

#line 702
CTraceFilterCollisionGrenades::CTraceFilterCollisionGrenades( const IHandleEntity *passentity, const IHandleEntity *passentity2 )
	: m_pPassEnt( passentity ), m_pPassEnt2( passentity2 )
{
}
#line 707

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
	return s_damageClassNames->GetTokenI( pszClassname );
}
