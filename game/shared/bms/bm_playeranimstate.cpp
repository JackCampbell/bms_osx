//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa player animation state
//
//=============================================================================//
#include "cbase.h"
#include "tier0/vprof.h"
#include "animation.h"
#include "studio.h"
#include "utldict.h"
#include "bm_playeranimstate.h"
#include "activitylist.h"
#include "datacache/imdlcache.h"
#include "gamerules.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "engine/ivdebugoverlay.h"
#include "eventlist.h"
#else
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define MOVING_MINIMUM_SPEED	0.5f

#ifdef CLIENT_DLL
ConVar anim_showmainactivity( "anim_showmainactivity", "0", FCVAR_CHEAT, "Show the idle, walk, run, and/or sprint activities." );
#endif
ConVar anim_showstate( "anim_showstate", "-1", FCVAR_CHEAT | FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Show the (client) animation state for the specified entity (-1 for none)." );
ConVar anim_showstatelog( "anim_showstatelog", "0", FCVAR_CHEAT | FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "1 to output anim_showstate to Msg(). 2 to store in AnimState.log. 3 for both." );
ConVar mp_showgestureslots( "mp_showgestureslots", "-1", FCVAR_CHEAT | FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Show multiplayer client/server gesture slot information for the specified player index (-1 for no one)." );
ConVar mp_slammoveyaw( "mp_slammoveyaw", "0", FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY, "Force movement yaw along an animation path." );
ConVar movement_anim_playback_minrate( "movement_anim_playback_minrate", "0.25", FCVAR_CHEAT | FCVAR_REPLICATED | FCVAR_DEVELOPMENTONLY );

extern ConVar sv_speed_mp;
extern ConVar sv_speed_crouch_crop;
#ifndef CLIENT_DLL
void BlackMesa_Relationship_Init( void )
{
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_PLAYER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_HUMAN_PASSIVE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_PLAYER_ALLY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_HUMAN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NONE, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_NONE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_MACHINE, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_HUMAN_PASSIVE, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_HUMAN_MILITARY, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ALIEN_MILITARY, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ALIEN_MONSTER, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_HOUNDEYE, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ALIEN_PREY, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ALIEN_PREDATOR, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_PLAYER_ALLY, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_SNARK, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_BARNACLE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_SNARK, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_PLAYER, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_HUMAN_PASSIVE, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_PLAYER_ALLY, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ALIEN_PREY, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ALIEN_MILITARY, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ALIEN_MONSTER, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_HOUNDEYE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ALIEN_PREDATOR, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_HUMAN_MILITARY, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_MACHINE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_UNKNOWN_16, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_UNKNOWN_15, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_INSECT, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_SNARK, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ZOMBIE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_BARNACLE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_BABYCRAB, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ALIEN_CONTROLLER, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_ICHTHYOSAUR, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_PASSIVE, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_PLAYER, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_HUMAN_PASSIVE, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_PLAYER_ALLY, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ALIEN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ALIEN_MONSTER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_HOUNDEYE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_UNKNOWN_16, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_UNKNOWN_15, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_BARNACLE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_PLAYER, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_HUMAN_PASSIVE, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_PLAYER_ALLY, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ALIEN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ALIEN_MONSTER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_HOUNDEYE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_SNARK, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_BARNACLE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_PLAYER, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_HUMAN_PASSIVE, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_PLAYER_ALLY, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ALIEN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ALIEN_MONSTER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_HOUNDEYE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_SNARK, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_BARNACLE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_PLAYER_ALLY_VITAL, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREY, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ALIEN_MILITARY, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_UNKNOWN_16, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MILITARY, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_UNKNOWN_22, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_MONSTER, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ZOMBIE, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_HOUNDEYE, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HOUNDEYE, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_PREDATOR, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ALIEN_PREY, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ALIEN_MILITARY, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ALIEN_MONSTER, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_HOUNDEYE, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ALIEN_PREDATOR, D_HT, 1 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_HUMAN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_HUMAN_MILITARY, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_HUMAN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ALIEN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ALIEN_MONSTER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_HOUNDEYE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_UNKNOWN_16, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_UNKNOWN_15, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_MACHINE, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_PLAYER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ALIEN_MILITARY, D_LI, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ALIEN_MONSTER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_HOUNDEYE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_UNKNOWN_15, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_16, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_PLAYER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ALIEN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ALIEN_MONSTER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_HOUNDEYE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_UNKNOWN_16, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_BARNACLE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ALIEN_CONTROLLER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_ICHTHYOSAUR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_UNKNOWN_15, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_NONE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_MACHINE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_PLAYER, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_HUMAN_PASSIVE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_HUMAN_MILITARY, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ALIEN_MONSTER, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_HOUNDEYE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ALIEN_PREY, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ALIEN_PREDATOR, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_PLAYER_ALLY, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ZOMBIE, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_BABYCRAB, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ALIEN_CONTROLLER, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_ICHTHYOSAUR, D_FR, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_INSECT, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ALIEN_PREY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_UNKNOWN_16, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_UNKNOWN_15, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_INSECT, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ZOMBIE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BARNACLE, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ALIEN_PREDATOR, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_SNARK, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_BABYCRAB, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ALIEN_CONTROLLER, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_PLAYER, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_PLAYER_ALLY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_HUMAN_PASSIVE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_HUMAN_MILITARY, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_MACHINE, D_HT, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_ICHTHYOSAUR, CLASS_NIHILANTH, D_NU, 0 );

	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_NONE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_PLAYER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_HUMAN_PASSIVE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_PLAYER_ALLY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ALIEN_PREY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ALIEN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ALIEN_MONSTER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_HOUNDEYE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ALIEN_PREDATOR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_HUMAN_MILITARY, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_MACHINE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_UNKNOWN_16, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_UNKNOWN_15, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_INSECT, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_SNARK, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ZOMBIE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_BARNACLE, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_BABYCRAB, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ALIEN_CONTROLLER, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_ICHTHYOSAUR, D_NU, 0 );
	CBaseCombatCharacter::SetDefaultRelationship( CLASS_NIHILANTH, CLASS_NIHILANTH, D_NU, 0 );
}
#endif
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CBlackMesaPlayerAnimState::SelectWeightedSequence( Activity activity )
{
	return GetBasePlayer()->SelectWeightedSequence( activity );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : actDesired - 
// Output : Activity
//-----------------------------------------------------------------------------
Activity CBlackMesaPlayerAnimState::TranslateActivity( Activity actDesired )
{
	CBaseCombatWeapon *pWeapon = GetBasePlayer() ? GetBasePlayer()->GetActiveWeapon() : NULL;
	if ( pWeapon )
	{
		actDesired = pWeapon->ActivityOverride( actDesired, NULL );
	}
	else
	{
		switch ( actDesired )
		{
		case ACT_MP_STAND_IDLE:	actDesired = ACT_BMMP_IDLE; break;
		case ACT_MP_CROUCH_IDLE: actDesired = ACT_BMMP_CROUCH_IDLE; break;
		case ACT_MP_RUN:		actDesired = ACT_BMMP_RUN; break;
		case ACT_MP_CROUCHWALK:	actDesired = ACT_BMMP_WALK_CROUCH; break;
		case ACT_MP_JUMP_START:	actDesired = ACT_BMMP_JUMP_START; break;
		case ACT_MP_JUMP_FLOAT:	actDesired = ACT_BMMP_JUMP_FLOAT; break;
		case ACT_MP_JUMP_LAND:	actDesired = ACT_BMMP_JUMP_LAND_NOWEAPON; break;
		case ACT_MP_SWIM:		actDesired = ACT_BMMP_SWIM; break;
		}
	}

	return actDesired;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
CBlackMesaPlayerAnimState::~CBlackMesaPlayerAnimState()
{
	ShutdownGestureSlots();
}

//-----------------------------------------------------------------------------
// Purpose: Cancel the current gesture and restart the main sequence.
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::RestartMainSequence( void )
{
	CBaseAnimatingOverlay *pPlayer = GetBasePlayer();
	if ( pPlayer )
	{
		pPlayer->m_flAnimTime = gpGlobals->curtime;
		pPlayer->SetCycle( 0 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
FORCEINLINE void CBlackMesaPlayerAnimState::ClearAnimationStateInline()
{
	// Reset state.
	m_bJumping = false;
	m_bDying = false;
	m_bCurrentFeetYawInitialized = false;
	m_flLastAnimationStateClearTime = gpGlobals->curtime;

	ResetGestureSlots();

	CBlackMesaPlayer *pPlayer = GetBasePlayer();
	if ( pPlayer && pPlayer->GetSequence() == -1 )
	{
		int iSequence = SelectWeightedSequence( TranslateActivity( g_pGameRules->IsMultiplayer() ? ACT_MP_STAND_IDLE : ACT_IDLE ) );
		if ( iSequence == -1 )
		{
			iSequence = 0;
		}
		pPlayer->SetSequence( iSequence );
	}
}

void CBlackMesaPlayerAnimState::ClearAnimationState()
{
	ClearAnimationStateInline();
}

//=============================================================================
//
// Multiplayer gesture code.
//

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ShutdownGestureSlots( void )
{
	// Clean up the gesture slots.
	m_aGestureSlots.Purge();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ResetGestureSlots( void )
{
	// Clear out all the gesture slots.
	for ( int iGesture = 0; iGesture < BM_GESTURE_SLOT_COUNT; ++iGesture )
	{
		ResetGestureSlot( iGesture );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ResetGestureSlot( int iGestureSlot )
{
	// Sanity Check
	Assert( iGestureSlot >= 0 && iGestureSlot < BM_GESTURE_SLOT_COUNT );

	GestureSlot_t *pGestureSlot = &m_aGestureSlots[iGestureSlot];
	if ( pGestureSlot )
	{
#ifdef CLIENT_DLL
		// briefly set to 1.0 so we catch the events, before we reset the slot
		pGestureSlot->m_pAnimLayer->SetCycle( 1.0 );
		RunGestureSlotAnimEventsToCompletion( pGestureSlot );
#endif
		pGestureSlot->m_iGestureSlot = GESTURE_SLOT_INVALID;
		pGestureSlot->m_iActivity = ACT_INVALID;
		pGestureSlot->m_bAutoKill = false;
		pGestureSlot->m_bActive = false;
		if ( pGestureSlot->m_pAnimLayer )
		{
			pGestureSlot->m_pAnimLayer->SetOrder( CBaseAnimatingOverlay::MAX_OVERLAYS );
#ifdef CLIENT_DLL
			pGestureSlot->m_pAnimLayer->Reset();
#endif
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::IsGestureSlotActive( int iGestureSlot )
{
	// Sanity Check
	Assert( iGestureSlot >= 0 && iGestureSlot < BM_GESTURE_SLOT_COUNT );
	return m_aGestureSlots[iGestureSlot].m_bActive;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::IsGestureSlotPlaying( int iGestureSlot, Activity iGestureActivity )
{
	// Sanity Check
	Assert( iGestureSlot >= 0 && iGestureSlot < BM_GESTURE_SLOT_COUNT );

	// Check to see if the slot is active.
	if ( !IsGestureSlotActive( iGestureSlot ) )
		return false;

	return ( m_aGestureSlots[iGestureSlot].m_iActivity == iGestureActivity );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::AddToGestureSlot( int iGestureSlot, Activity iGestureActivity, bool bAutoKill )
{
	// Sanity Check
	Assert( iGestureSlot >= 0 && iGestureSlot < BM_GESTURE_SLOT_COUNT );

	CBlackMesaPlayer *pPlayer = GetBasePlayer();
	if ( !pPlayer )
		return;

	// Make sure we have a valid animation layer to fill out.
	if ( !m_aGestureSlots[iGestureSlot].m_pAnimLayer )
		return;

	// Get the sequence.
	int iGestureSequence = pPlayer->SelectWeightedSequence( iGestureActivity );
	if ( iGestureSequence <= 0 )
		return;

#ifdef CLIENT_DLL
	// Setup the gesture.
	m_aGestureSlots[iGestureSlot].m_iGestureSlot = iGestureSlot;
	m_aGestureSlots[iGestureSlot].m_iActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_bAutoKill = bAutoKill;
	m_aGestureSlots[iGestureSlot].m_bActive = true;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetSequence( iGestureSequence );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetOrder( iGestureSlot );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetWeight( 1.0f );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPlaybackRate = 1.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetCycle( 0.0f );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPrevCycle = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLayerAnimtime = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLayerFadeOuttime = 0.0f;
#endif
#ifndef CLIENT_DLL
	// Setup the gesture.
	m_aGestureSlots[iGestureSlot].m_iGestureSlot = iGestureSlot;
	m_aGestureSlots[iGestureSlot].m_iActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_bAutoKill = bAutoKill;
	m_aGestureSlots[iGestureSlot].m_bActive = true;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nOrder = iGestureSlot;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nPriority = 0;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flCycle = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPrevCycle = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPlaybackRate = 1.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nSequence = iGestureSequence;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flWeight = 1.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flBlendIn = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flBlendOut = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_bSequenceFinished = false;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLastEventCheck = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLastEventCheck = gpGlobals->curtime;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_bLooping = false;//( ( GetSequenceFlags( GetModelPtr(), iGestureSequence ) & STUDIO_LOOPING ) != 0);
	if ( bAutoKill )
	{
		m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_fFlags |= ANIM_LAYER_AUTOKILL;
	}
	else
	{
		m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_fFlags &= ~ANIM_LAYER_AUTOKILL;
	}
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_fFlags |= ANIM_LAYER_ACTIVE;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::RestartGesture( int iGestureSlot, Activity iGestureActivity, bool bAutoKill )
{
	// Sanity Check
	Assert( iGestureSlot >= 0 && iGestureSlot < BM_GESTURE_SLOT_COUNT );

	if ( !IsGestureSlotPlaying( iGestureSlot, iGestureActivity ) )
	{
#ifdef CLIENT_DLL
		if ( IsGestureSlotActive( iGestureSlot ) )
		{
			GestureSlot_t *pGesture = &m_aGestureSlots[iGestureSlot];
			if ( pGesture && pGesture->m_pAnimLayer )
			{
				pGesture->m_pAnimLayer->SetCycle( 1.0 ); // run until the end
				RunGestureSlotAnimEventsToCompletion( &m_aGestureSlots[iGestureSlot] );
			}
		}
#endif
		Activity iIdealGestureActivity = TranslateActivity( iGestureActivity );
		AddToGestureSlot( iGestureSlot, iIdealGestureActivity, bAutoKill );
		return;
	}

	// Reset the cycle = restart the gesture.
#ifdef CLIENT_DLL
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetCycle( 0.0f );
#else
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flCycle = 0.0f;
#endif
#line 795
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPrevCycle = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : event - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::DoAnimationEvent( PlayerAnimEvent_t event, int nData )
{
	switch( event )
	{
	case BM_PLAYERANIMEVENT_ATTACK_PRIMARY:
		{
			// Weapon primary fire.
			RestartGesture( BM_GESTURE_SLOT_ATTACK_AND_RELOAD, ACT_MP_GESTURE_RANGE_ATTACK );
			break;
		}
	case BM_PLAYERANIMEVENT_ATTACK_SECONDARY:
		{
			RestartGesture( BM_GESTURE_SLOT_ATTACK_AND_RELOAD, ACT_MP_GESTURE_RELOAD );
			break;
		}
	case BM_PLAYERANIMEVENT_JUMP:
		{
			// Jump.
			m_bJumping = true;
			m_bFirstJumpFrame = true;
			m_flJumpStartTime = gpGlobals->curtime;

			RestartMainSequence();

			break;
		}

	case BM_PLAYERANIMEVENT_SNAP_YAW:
		m_PoseParameterData.m_flLastAimTurnTime = 0.0f;
		break;

	case BM_PLAYERANIMEVENT_CUSTOM:
		{
			Activity iIdealActivity = TranslateActivity( (Activity)nData );
			m_nSpecificMainSequence = GetBasePlayer()->SelectWeightedSequence( iIdealActivity );
			RestartMainSequence();
		}
		break;

	case BM_PLAYERANIMEVENT_CUSTOM_GESTURE:
		RestartGesture( BM_GESTURE_SLOT_CUSTOM, (Activity)nData );
		break;

	case BM_PLAYERANIMEVENT_CUSTOM_SEQUENCE:
		m_nSpecificMainSequence = nData;
		RestartMainSequence();
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::AddVCDSequenceToGestureSlot( int iGestureSlot, int iGestureSequence, bool bAutoKill )
{
	// Sanity Check
	Assert( iGestureSlot >= 0 && iGestureSlot < BM_GESTURE_SLOT_COUNT );

	CBlackMesaPlayer *pPlayer = GetBasePlayer();
	if ( !pPlayer )
		return;

	// Make sure we have a valid animation layer to fill out.
	if ( !m_aGestureSlots[iGestureSlot].m_pAnimLayer )
		return;

	// Set the activity.
	Activity iGestureActivity = ACT_MP_VCD;

#ifdef CLIENT_DLL
	// Setup the gesture.
	m_aGestureSlots[iGestureSlot].m_iGestureSlot = iGestureSlot;
	m_aGestureSlots[iGestureSlot].m_iActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_bAutoKill = bAutoKill;
	m_aGestureSlots[iGestureSlot].m_bActive = true;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetSequence( iGestureSequence );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetOrder( iGestureSlot );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetWeight( 1.0f );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPlaybackRate = 1.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->SetCycle( 0.0f );
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPrevCycle = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLayerAnimtime = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLayerFadeOuttime = 0.0f;
#endif
#ifndef CLIENT_DLL
	// Setup the gesture.
	m_aGestureSlots[iGestureSlot].m_iGestureSlot = iGestureSlot;
	m_aGestureSlots[iGestureSlot].m_iActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_bAutoKill = bAutoKill;
	m_aGestureSlots[iGestureSlot].m_bActive = true;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nOrder = iGestureSlot;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nPriority = 0;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flCycle = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPrevCycle = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flPlaybackRate = 1.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nActivity = iGestureActivity;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_nSequence = iGestureSequence;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flWeight = 1.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flBlendIn = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flBlendOut = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_bSequenceFinished = false;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLastEventCheck = 0.0f;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_flLastEventCheck = gpGlobals->curtime;
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_bLooping = false;//( ( GetSequenceFlags( GetModelPtr(), iGestureSequence ) & STUDIO_LOOPING ) != 0);
	if ( bAutoKill )
	{
		m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_fFlags |= ANIM_LAYER_AUTOKILL;
	}
	else
	{
		m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_fFlags &= ~ANIM_LAYER_AUTOKILL;
	}
	m_aGestureSlots[iGestureSlot].m_pAnimLayer->m_fFlags |= ANIM_LAYER_ACTIVE;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *idealActivity - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::HandleJumping( Activity &idealActivity )
{
	if ( !( GetBasePlayer()->GetFlags() & FL_ONGROUND ) )
	{
		if ( !m_bJumping )
		{
			m_bJumping = true;
			m_flJumpStartTime = gpGlobals->curtime;
		}
	}

	if ( m_bJumping )
	{
		if ( m_bFirstJumpFrame )
		{
			m_bFirstJumpFrame = false;
			RestartMainSequence();	// Reset the animation.
		}

		// Check to see if we hit water and stop jumping animation.
		if ( GetBasePlayer()->GetWaterLevel() >= WL_Waist )
		{
			m_bJumping = false;
			RestartMainSequence();
		}
		// Don't check if he's on the ground for a sec.. sometimes the client still has the
		// on-ground flag set right when the message comes in.
		else if ( gpGlobals->curtime - m_flJumpStartTime > 0.2f )
		{
			if ( GetBasePlayer()->GetFlags() & FL_ONGROUND )
			{
				m_bJumping = false;
				RestartMainSequence();

				if ( m_PoseParameterData.m_bHasJumpGestures )
				{
					RestartGesture( BM_GESTURE_SLOT_JUMP, ACT_MP_JUMP_LAND );
				}
			}
		}
	}
	if ( m_bJumping )
	{
		if ( m_PoseParameterData.m_bHasJumpGestures )
		{
			if ( gpGlobals->curtime - m_flJumpStartTime > 0.5f )
				idealActivity = ACT_MP_JUMP_FLOAT;
			else
				idealActivity = ACT_MP_JUMP_START;
		}
		else
		{
			idealActivity = ACT_MP_JUMP;
		}
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *idealActivity - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::HandleDucking( Activity &idealActivity )
{
	if ( GetBasePlayer()->GetFlags() & FL_DUCKING )
	{
		if ( GetOuterXYSpeed() > MOVING_MINIMUM_SPEED )
		{
			idealActivity = ACT_MP_CROUCHWALK;
		}
		else
		{
			idealActivity = ACT_MP_CROUCH_IDLE;
		}
		
		return true;
	}
	
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &idealActivity - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::HandleSwimming( Activity &idealActivity )
{
	if ( m_PoseParameterData.m_iAnimType != BM_ANIMTYPE_9WAY )
		return false;

	if ( GetBasePlayer()->GetWaterLevel() >= WL_Waist )
	{
		if ( m_bFirstSwimFrame )
		{
			// Reset the animation.
			RestartMainSequence();	
			m_bFirstSwimFrame = false;
		}

		idealActivity = ACT_MP_SWIM;		
		m_bInSwim = true;
		return true;
	}
	else
	{
		m_bInSwim = false;

		if ( !m_bFirstSwimFrame )
		{
			m_bFirstSwimFrame = true;
		}
	}
	
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *idealActivity - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::HandleDying( Activity &idealActivity )
{
	if ( m_bDying )
	{
		if ( m_bFirstDyingFrame )
		{
			// Reset the animation.
			RestartMainSequence();	
			m_bFirstDyingFrame = false;
		}

		idealActivity = ACT_DIESIMPLE;
		return true;
	}
	else
	{
		if ( !m_bFirstDyingFrame )
		{
			m_bFirstDyingFrame = true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *idealActivity - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::HandleMoving( Activity &idealActivity )
{
	float flSpeed = GetOuterXYSpeed();

	if ( flSpeed > MOVING_MINIMUM_SPEED )
	{
		// Always assume a run.
		idealActivity = ACT_MP_RUN;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : float
//-----------------------------------------------------------------------------
float CBlackMesaPlayerAnimState::GetCurrentMaxGroundSpeed()
{
	CStudioHdr *pStudioHdr = GetBasePlayer()->GetModelPtr();

	if ( pStudioHdr == NULL )
		return 1.0f;

	if ( m_PoseParameterData.m_iAnimType == BM_ANIMTYPE_9WAY )
	{
		float prevX = GetBasePlayer()->GetPoseParameter( m_PoseParameterData.m_iMoveX );
		float prevY = GetBasePlayer()->GetPoseParameter( m_PoseParameterData.m_iMoveY );

		float d = MAX( fabs( prevX ), fabs( prevY ) );
		float newX, newY;
		if ( d <= FLT_EPSILON )
		{ 
			newX = 1.0;
			newY = 0.0;
		}
		else
		{
			newX = prevX / d;
			newY = prevY / d;
		}

		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveX, newX );
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveY, newY );

		float speed = GetBasePlayer()->GetSequenceGroundSpeed( GetBasePlayer()->GetSequence() );

		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveX, prevX );
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveY, prevY );

		return speed;
	}

	float flSpeed = sv_speed_mp.GetFloat();
	if ( GetBasePlayer()->m_Local.m_bDucking || GetBasePlayer()->m_Local.m_bDucked )
		return flSpeed * sv_speed_crouch_crop.GetFloat();

	return flSpeed;
#line 1147
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *bIsMoving - 
// Output : float
//-----------------------------------------------------------------------------
float CBlackMesaPlayerAnimState::CalcMovementSpeed( bool *bIsMoving )
{
	// Get the player's current velocity and speed.
	Vector vecVelocity;
	GetOuterAbsVelocity( vecVelocity );
	float flSpeed = vecVelocity.Length2D();

	if ( flSpeed > MOVING_MINIMUM_SPEED )
	{
		*bIsMoving = true;
		return flSpeed;
	}

	*bIsMoving = false;
	return 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *bIsMoving - 
// Output : float
//-----------------------------------------------------------------------------
float CBlackMesaPlayerAnimState::CalcMovementPlaybackRate( bool *bIsMoving )
{
	float flSpeed = CalcMovementSpeed( bIsMoving );
	float flReturn = 1.0f;
	// If we are moving.
	if ( *bIsMoving )
	{
		float flGroundSpeed = GetCurrentMaxGroundSpeed();
		if ( flGroundSpeed < 0.001f )
		{
			flReturn = 0.01f;
		}
		else
		{
			// Note this gets set back to 1.0 if sequence changes due to ResetSequenceInfo below
			flReturn = flSpeed / flGroundSpeed;
			flReturn = clamp( flReturn, movement_anim_playback_minrate.GetFloat(), 10.0f );
		}

		*bIsMoving = true;
	}

	return flReturn;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Output : float
//-----------------------------------------------------------------------------
float CBlackMesaPlayerAnimState::GetInterpolatedGroundSpeed( void )
{
	return m_flMaxGroundSpeed;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ResetGroundSpeed( void )
{
#ifdef CLIENT_DLL
		m_flMaxGroundSpeed = GetCurrentMaxGroundSpeed();
		m_iv_flMaxGroundSpeed.Reset();
		m_iv_flMaxGroundSpeed.NoteChanged( gpGlobals->curtime, 0, false );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::UpdateInterpolators()
{
	VPROF( "CBlackMesaPlayerAnimState::UpdateInterpolators" );

	// First, figure out their current max speed based on their current activity.
	float flCurMaxSpeed = GetCurrentMaxGroundSpeed();
#ifdef CLIENT_DLL
	float flGroundSpeedInterval = 0.1;

	// Only update this 10x/sec so it has an interval to interpolate over.
	if ( gpGlobals->curtime - m_flLastGroundSpeedUpdateTime >= flGroundSpeedInterval )
	{
		m_flLastGroundSpeedUpdateTime = gpGlobals->curtime;

		m_flMaxGroundSpeed = flCurMaxSpeed;
		m_iv_flMaxGroundSpeed.NoteChanged( gpGlobals->curtime, flGroundSpeedInterval, false );
	}

	m_iv_flMaxGroundSpeed.Interpolate( gpGlobals->curtime, flGroundSpeedInterval );
#endif
#ifndef CLIENT_DLL
	m_flMaxGroundSpeed = flCurMaxSpeed;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputeFireSequence( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pStudioHdr - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputeGestureSequence( CStudioHdr *pStudioHdr )
{
	// Update all active gesture layers.
	for ( int iGesture = 0; iGesture < BM_GESTURE_SLOT_COUNT; ++iGesture )
	{
		if ( !m_aGestureSlots[iGesture].m_bActive )
			continue;

		UpdateGestureLayer( pStudioHdr, &m_aGestureSlots[iGesture] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::UpdateGestureLayer( CStudioHdr *pStudioHdr, GestureSlot_t *pGesture )
{
	// Sanity check.
	if ( !pStudioHdr || !pGesture )
		return;

	CBlackMesaPlayer *pPlayer = GetBasePlayer();
	if( !pPlayer )
		return;

	// Get the current cycle.
	float flCycle = pGesture->m_pAnimLayer->m_flCycle;
	flCycle += pPlayer->GetSequenceCycleRate( pStudioHdr, pGesture->m_pAnimLayer->m_nSequence ) * gpGlobals->frametime;

	pGesture->m_pAnimLayer->m_flPrevCycle =	pGesture->m_pAnimLayer->m_flCycle;
#ifdef CLIENT_DLL
	pGesture->m_pAnimLayer->SetCycle( flCycle );
#else
	pGesture->m_pAnimLayer->m_flCycle = flCycle;
#endif
#line 1297

	if( flCycle > 1.0f )
	{
#ifdef CLIENT_DLL
		RunGestureSlotAnimEventsToCompletion( pGesture );
#endif
		if ( pGesture->m_bAutoKill )
		{
			ResetGestureSlot( pGesture->m_iGestureSlot );
			return;
		}
		else
		{
#ifdef CLIENT_DLL
			pGesture->m_pAnimLayer->SetCycle( 1.0f );
#else
			pGesture->m_pAnimLayer->m_flCycle = 1.0f;
#endif
#line 1311
		}
	}

#ifndef CLIENT_DLL
	if ( pGesture->m_iActivity != ACT_INVALID && pGesture->m_pAnimLayer->m_nActivity == ACT_INVALID )
	{
		ResetGestureSlot( pGesture->m_iGestureSlot );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::ShouldUpdateAnimState()
{
	// Don't update anim state if we're not visible
	if ( GetBasePlayer()->IsEffectActive( EF_NODRAW ) )
		return false;

#ifdef CLIENT_DLL
	if ( GetBasePlayer()->IsDormant() )
		return false;
#endif
#line 1333
	// By default, don't update their animation state when they're dead because they're
	// either a ragdoll or they're not drawn.
	return (GetBasePlayer()->IsAlive() || m_bDying);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::SetupPoseParameters( CStudioHdr *pStudioHdr )
{
	// Check to see if this has already been done.
	if ( m_bPoseParameterInit )
		return true;

	// Save off the pose parameter indices.
	if ( !pStudioHdr )
		return false;

	m_bPoseParameterInit = true;

	m_PoseParameterData.m_iMoveYaw = GetBasePlayer()->LookupPoseParameter( pStudioHdr, "move_yaw" );
	m_PoseParameterData.m_iAimPitch = GetBasePlayer()->LookupPoseParameter( pStudioHdr, "aim_pitch" );
	m_PoseParameterData.m_iAimYaw = GetBasePlayer()->LookupPoseParameter( pStudioHdr, "aim_yaw" );
	m_PoseParameterData.m_iBodyYaw = GetBasePlayer()->LookupPoseParameter( pStudioHdr, "body_yaw" );
	m_PoseParameterData.m_iMoveX = GetBasePlayer()->LookupPoseParameter( pStudioHdr, "move_x" );
	m_PoseParameterData.m_iMoveY = GetBasePlayer()->LookupPoseParameter( pStudioHdr, "move_y" );

#if defined( _MSC_VER ) && defined( CLIENT_DLL )
	if ( m_PoseParameterData.m_iAimPitch != -1 && m_PoseParameterData.m_iAimYaw != -1 && m_PoseParameterData.m_iMoveX != -1 && m_PoseParameterData.m_iMoveY != -1 )
	{
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_9WAY;
		m_PoseParameterData.m_bHasJumpGestures = true;
	}
	else if ( m_PoseParameterData.m_iMoveYaw != -1 && m_PoseParameterData.m_iAimPitch != -1 && m_PoseParameterData.m_iBodyYaw != -1 )
	{
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_LEGACY;
		m_PoseParameterData.m_bHasJumpGestures = false;
	}
	else
	{
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_NONE;
		m_PoseParameterData.m_bHasJumpGestures = false;
	}

	return ( m_PoseParameterData.m_iAnimType != BM_ANIMTYPE_NONE );
#elif defined( _MSC_VER )
	if ( m_PoseParameterData.m_iAimPitch != -1 && m_PoseParameterData.m_iAimYaw != -1 && m_PoseParameterData.m_iMoveX != -1 && m_PoseParameterData.m_iMoveY != -1 )
	{
		m_PoseParameterData.m_bHasJumpGestures = true;
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_9WAY;
		return true;
	}

	if ( m_PoseParameterData.m_iAimPitch == -1 || m_PoseParameterData.m_iMoveYaw == -1 || m_PoseParameterData.m_iBodyYaw == -1 )
	{
		m_PoseParameterData.m_bHasJumpGestures = false;
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_NONE;
		return false;
	}

	m_PoseParameterData.m_bHasJumpGestures = false;
	m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_LEGACY;
	return true;
#else
	if ( m_PoseParameterData.m_iAimPitch != -1 && m_PoseParameterData.m_iAimYaw != -1 && m_PoseParameterData.m_iMoveX != -1 && m_PoseParameterData.m_iMoveY != -1 )
	{
		m_PoseParameterData.m_bHasJumpGestures = true;
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_9WAY;
	}
	else if ( m_PoseParameterData.m_iMoveYaw != -1 && m_PoseParameterData.m_iAimPitch != -1 && m_PoseParameterData.m_iBodyYaw != -1 )
	{
		m_PoseParameterData.m_bHasJumpGestures = false;
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_LEGACY;
	}
	else
	{
		m_PoseParameterData.m_bHasJumpGestures = false;
		m_PoseParameterData.m_iAnimType = BM_ANIMTYPE_NONE;
	}

	return ( m_PoseParameterData.m_iAnimType != BM_ANIMTYPE_NONE );
#endif
}

float SnapYawTo( float flValue )
{
	float flSign = 1.0f;
	if ( flValue < 0.0f )
	{
		flSign = -1.0f;
		flValue = -flValue;
	}

	if ( flValue < 23.0f )
	{
		flValue = 0.0f;
	}
	else if ( flValue < 67.0f )
	{
		flValue = 45.0f;
	}
	else if ( flValue < 113.0f )
	{
		flValue = 90.0f;
	}
	else if ( flValue < 157 )
	{
		flValue = 135.0f;
	}
	else
	{
		flValue = 180.0f;
	}

	return ( flValue * flSign );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pStudioHdr - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputePoseParam_MoveYaw( CStudioHdr *pStudioHdr )
{
	// Get the estimated movement yaw.
	EstimateYaw();

	// Get the view yaw.
	float flAngle = AngleNormalize( m_flEyeYaw );

	// Calc side to side turning - the view vs. movement yaw.
	float flYaw = flAngle - m_PoseParameterData.m_flEstimateYaw;
	flYaw = AngleNormalize( -flYaw );

	Vector2D vecCurrentMoveYaw( 0.0f, 0.0f );
	if ( m_PoseParameterData.m_iAnimType == BM_ANIMTYPE_9WAY )
	{
		// Get the current speed the character is running.
		bool bIsMoving = false;
		float flSpeed = CalcMovementSpeed( &bIsMoving );

		// Setup the 9-way blend parameters based on our speed and direction.
		if ( bIsMoving )
		{
			// convert YAW back into vector
			vecCurrentMoveYaw.x = cos( DEG2RAD( flYaw ) );
			vecCurrentMoveYaw.y = -sin( DEG2RAD( flYaw ) );
			// push edges out to -1 to 1 box
			float flInvScale = MAX( fabs( vecCurrentMoveYaw.x ), fabs( vecCurrentMoveYaw.y ) );
			if ( flInvScale != 0.0f )
			{
				vecCurrentMoveYaw.x /= flInvScale;
				vecCurrentMoveYaw.y /= flInvScale;
			}

			// find what speed was actually authored
			GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveX, vecCurrentMoveYaw.x );
			GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveY, vecCurrentMoveYaw.y );
			float flMaxSpeed = GetBasePlayer()->GetSequenceGroundSpeed( GetBasePlayer()->GetSequence() );

			// scale playback
			if ( flMaxSpeed > flSpeed )
			{
				vecCurrentMoveYaw.x *= flSpeed / flMaxSpeed;
				vecCurrentMoveYaw.y *= flSpeed / flMaxSpeed;
			}
		}

		// Set the 9-way blend movement pose parameters.
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveX, vecCurrentMoveYaw.x );
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveY, vecCurrentMoveYaw.y );
	}
#ifdef CLIENT_DLL
	else
	{
		vecCurrentMoveYaw.y = flYaw;
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveYaw, flYaw );
	}
#else
	else
	{
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iMoveYaw, flYaw );
		vecCurrentMoveYaw.y = flYaw;
	}
#endif

	m_DebugAnimData.m_vecMoveYaw = vecCurrentMoveYaw;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::EstimateYaw( void )
{
	// Get the frame time.
	float flDeltaTime = gpGlobals->frametime;
	if ( flDeltaTime <= FLT_EPSILON )
		return;

	// Get the player's velocity and angles.
	Vector vecEstVelocity;
	GetOuterAbsVelocity( vecEstVelocity );
	QAngle angles = GetBasePlayer()->GetLocalAngles();

	// If we are not moving, sync up the feet and eyes slowly.
	if ( vecEstVelocity.x == 0.0f && vecEstVelocity.y == 0.0f )
	{
		float flYawDelta = angles[YAW] - m_PoseParameterData.m_flEstimateYaw;
		flYawDelta = AngleNormalize( flYawDelta );

		if ( flDeltaTime < 0.25f )
		{
			flYawDelta *= ( flDeltaTime * 4.0f );
		}
		else
		{
			flYawDelta *= flDeltaTime;
		}

		m_PoseParameterData.m_flEstimateYaw += flYawDelta;
		AngleNormalize( m_PoseParameterData.m_flEstimateYaw );
	}
	else
	{
		m_PoseParameterData.m_flEstimateYaw = ( atan2( vecEstVelocity.y, vecEstVelocity.x ) * 180.0f / M_PI );
		m_PoseParameterData.m_flEstimateYaw = clamp( m_PoseParameterData.m_flEstimateYaw, -180.0f, 180.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputePoseParam_AimPitch( CStudioHdr *pStudioHdr )
{
	// Get the view pitch.
	float flAimPitch = m_flEyePitch;

	// Set the aim pitch pose parameter and save.
	if ( m_PoseParameterData.m_iAnimType == BM_ANIMTYPE_9WAY )
	{
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iAimPitch, -flAimPitch );
	}
	else
	{
		GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iAimPitch, flAimPitch );
	}
	m_DebugAnimData.m_flAimPitch = flAimPitch;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputePoseParam_AimYaw( CStudioHdr *pStudioHdr )
{
	// Get the movement velocity.
	Vector vecVelocity;
	GetOuterAbsVelocity( vecVelocity );

	// Check to see if we are moving.
	bool bMoving = ( vecVelocity.Length() > 1.0f ) ? true : false;

	// If we are moving or are prone and undeployed.
	if ( bMoving || m_bForceAimYaw )
	{
		// The feet match the eye direction when moving - the move yaw takes care of the rest.
		m_flGoalFeetYaw = m_flEyeYaw;
	}
	// Else if we are not moving.
	else
	{
		// Initialize the feet.
		if ( m_PoseParameterData.m_flLastAimTurnTime <= 0.0f )
		{
			m_flGoalFeetYaw	= m_flEyeYaw;
			m_flCurrentFeetYaw = m_flEyeYaw;
			m_PoseParameterData.m_flLastAimTurnTime = gpGlobals->curtime;
		}
		// Make sure the feet yaw isn't too far out of sync with the eye yaw.
		// TODO: Do something better here!
		else
		{
			float flYawDelta = AngleNormalize(  m_flGoalFeetYaw - m_flEyeYaw );

			if ( fabs( flYawDelta ) > 45.0f/*m_AnimConfig.m_flMaxBodyYawDegrees*/ )
			{
				float flSide = ( flYawDelta > 0.0f ) ? -1.0f : 1.0f;
				m_flGoalFeetYaw += ( 45.0f/*m_AnimConfig.m_flMaxBodyYawDegrees*/ * flSide );
			}
		}
	}

	// Fix up the feet yaw.
	m_flGoalFeetYaw = AngleNormalize( m_flGoalFeetYaw );
	if ( m_flGoalFeetYaw != m_flCurrentFeetYaw )
	{
		if ( m_bForceAimYaw )
		{
			m_flCurrentFeetYaw = m_flGoalFeetYaw;
		}
		else
		{
			ConvergeYawAngles( m_flGoalFeetYaw, /*DOD_BODYYAW_RATE*/720.0f, gpGlobals->frametime, m_flCurrentFeetYaw );
			m_flLastAimTurnTime = gpGlobals->curtime;
		}
	}

	// Rotate the body into position.
	m_angRender[YAW] = m_flCurrentFeetYaw;

	// Find the aim(torso) yaw base on the eye and feet yaws.
	float flAimYaw = m_flEyeYaw - m_flCurrentFeetYaw;
	flAimYaw = AngleNormalize( flAimYaw );

	// Set the aim yaw and save.
	if ( m_PoseParameterData.m_iAnimType == BM_ANIMTYPE_9WAY ) GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iAimYaw, flAimYaw );
	else GetBasePlayer()->SetPoseParameter( pStudioHdr, m_PoseParameterData.m_iBodyYaw, flAimYaw );
	m_DebugAnimData.m_flAimYaw	= flAimYaw;

	// Turn off a force aim yaw - either we have already updated or we don't need to.
	m_bForceAimYaw = false;
#ifndef CLIENT_DLL
	QAngle angle = GetBasePlayer()->GetAbsAngles();
	angle[YAW] = m_flCurrentFeetYaw;

	GetBasePlayer()->SetAbsAngles( angle );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : flGoalYaw - 
//			flYawRate - 
//			flDeltaTime - 
//			&flCurrentYaw - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ConvergeYawAngles( float flGoalYaw, float flYawRate, float flDeltaTime, float &flCurrentYaw )
{
#define FADE_TURN_DEGREES 60.0f

	// Find the yaw delta.
	float flDeltaYaw = flGoalYaw - flCurrentYaw;
	float flDeltaYawAbs = fabs( flDeltaYaw );
	flDeltaYaw = AngleNormalize( flDeltaYaw );

	// Always do at least a bit of the turn (1%).
	float flScale = 1.0f;
	flScale = flDeltaYawAbs / FADE_TURN_DEGREES;
	flScale = clamp( flScale, 0.01f, 1.0f );

	float flYaw = flYawRate * flDeltaTime * flScale;
	if ( flDeltaYawAbs < flYaw )
	{
		flCurrentYaw = flGoalYaw;
	}
	else
	{
		float flSide = ( flDeltaYaw < 0.0f ) ? -1.0f : 1.0f;
		flCurrentYaw += ( flYaw * flSide );
	}

	flCurrentYaw = AngleNormalize( flCurrentYaw );

#undef FADE_TURN_DEGREES
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : const QAngle&
//-----------------------------------------------------------------------------
const QAngle& CBlackMesaPlayerAnimState::GetRenderAngles()
{
	return m_angRender;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : vel - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::GetOuterAbsVelocity( Vector& vel )
{
#if defined( CLIENT_DLL )
	GetBasePlayer()->EstimateAbsVelocity( vel );
#else
	vel = GetBasePlayer()->GetAbsVelocity();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::Release( void )
{
	delete this;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : float
//-----------------------------------------------------------------------------
float CBlackMesaPlayerAnimState::GetOuterXYSpeed()
{
	Vector vel;
	GetOuterAbsVelocity( vel );
	return vel.Length2D();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void Anim_StateLog( const char *pMsg, ... )
{
	// Format the string.
	char str[4096];
	va_list marker;
	va_start( marker, pMsg );
	Q_vsnprintf( str, sizeof( str ), pMsg, marker );
	va_end( marker );

	// Log it?	
	if ( anim_showstatelog.GetInt() == 1 || anim_showstatelog.GetInt() == 3 )
	{
		Msg( "%s", str );
	}

	if ( anim_showstatelog.GetInt() > 1 )
	{
//		static FileHandle_t hFile = filesystem->Open( "AnimState.log", "wt" );
//		filesystem->FPrintf( hFile, "%s", str );
//		filesystem->Flush( hFile );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void Anim_StatePrintf( int iLine, const char *pMsg, ... )
{
	// Format the string.
	char str[4096];
	va_list marker;
	va_start( marker, pMsg );
	Q_vsnprintf( str, sizeof( str ), pMsg, marker );
	va_end( marker );

	// Show it with Con_NPrintf.
	engine->Con_NPrintf( iLine, "%s", str );

	// Log it.
	Anim_StateLog( "%s\n", str );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::DebugShowAnimStateForPlayer( bool bIsServer )
{
	// Get the player's velocity.
	Vector vecVelocity;
	GetOuterAbsVelocity( vecVelocity );

	// Start animation state logging.
	int iLine = 5;
	if ( bIsServer )
	{
		iLine = 12;
	}
//	Anim_StateLog( "-------------%s: frame %d -----------------\n", bIsServer ? "Server" : "Client", gpGlobals->framecount );
	Anim_StatePrintf( iLine++, "-------------%s: frame %d -----------------\n", bIsServer ? "Server" : "Client", gpGlobals->framecount );

	// Write out the main sequence and its data.
	Anim_StatePrintf( iLine++, "Main: %s, Cycle: %.2f\n", GetSequenceName( GetBasePlayer()->GetModelPtr(), GetBasePlayer()->GetSequence() ), GetBasePlayer()->GetCycle() );

	// Write out the layers and their data.
	for ( int iAnim = 0; iAnim < GetBasePlayer()->GetNumAnimOverlays(); ++iAnim )
	{
#ifdef CLIENT_DLL
		C_AnimationLayer *pLayer = GetBasePlayer()->GetAnimOverlay( iAnim );
		if ( pLayer && ( pLayer->m_nOrder != CBaseAnimatingOverlay::MAX_OVERLAYS ) )
		{
			Anim_StatePrintf( iLine++, "Layer %s: Weight: %.2f, Cycle: %.2f", GetSequenceName( GetBasePlayer()->GetModelPtr(), pLayer->m_nSequence ), (float)pLayer->m_flWeight, (float)pLayer->m_flCycle );
		}
#else
		CAnimationLayer *pLayer = GetBasePlayer()->GetAnimOverlay( iAnim );
		if ( pLayer && ( pLayer->m_nOrder != CBaseAnimatingOverlay::MAX_OVERLAYS ) )
		{
			Anim_StatePrintf( iLine++, "Layer %s: Weight: %.2f, Cycle: %.2f", GetSequenceName( GetBasePlayer()->GetModelPtr(), pLayer->m_nSequence ), (float)pLayer->m_flWeight, (float)pLayer->m_flCycle );
		}
#endif
	}

	// Write out the speed data.
	Anim_StatePrintf( iLine++, "Time: %.2f, Speed: %.2f, MaxSpeed: %.2f", gpGlobals->curtime, vecVelocity.Length2D(), GetCurrentMaxGroundSpeed() );

	// Write out the 9-way blend data.
	Anim_StatePrintf( iLine++, "EntityYaw: %.2f, AimYaw: %.2f, AimPitch: %.2f, MoveX: %.2f, MoveY: %.2f", m_angRender[YAW], m_DebugAnimData.m_flAimYaw, m_DebugAnimData.m_flAimPitch, m_DebugAnimData.m_vecMoveYaw.x, m_DebugAnimData.m_vecMoveYaw.y );

//	Anim_StateLog( "--------------------------------------------\n\n" );
	Anim_StatePrintf( iLine++, "--------------------------------------------\n\n" );

	DebugShowEyeYaw();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ShowDebugInfo( void )
{
	if ( anim_showstate.GetInt() == GetBasePlayer()->entindex() )
	{
		DebugShowAnimStateForPlayer( GetBasePlayer()->IsServer() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
// Output : Activity
//-----------------------------------------------------------------------------
Activity CBlackMesaPlayerAnimState::CalcMainActivity()
{
	Activity idealActivity = ACT_MP_STAND_IDLE;

	if ( HandleJumping( idealActivity ) || 
		HandleDucking( idealActivity ) || 
		HandleSwimming( idealActivity ) || 
		HandleDying( idealActivity ) )
	{
		// intentionally blank
	}
	else
	{
		HandleMoving( idealActivity );
	}

	ShowDebugInfo();

#ifdef CLIENT_DLL
	if ( anim_showmainactivity.GetBool() )
	{
		DebugShowActivity( idealActivity );
	}
#endif
#line 1824
	return idealActivity;
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
// Input  : activity - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::DebugShowActivity( Activity activity )
{
#ifdef _DEBUG

	const char *pszActivity = "other";

	switch( activity )
	{
	case ACT_MP_STAND_IDLE:
		{
			pszActivity = "idle";
			break;
		}
	case ACT_MP_SPRINT:
		{
			pszActivity = "sprint";
			break;
		}
	case ACT_MP_WALK:
		{
			pszActivity = "walk";
			break;
		}
	case ACT_MP_RUN:
		{
			pszActivity = "run";
			break;
		}
	}

	Msg( "Activity: %s\n", pszActivity );

#endif
}
#endif
#line 1826

//-----------------------------------------------------------------------------
// Purpose: 
// Input  :  - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputeMainSequence()
{
	VPROF( "CBlackMesaPlayerAnimState::ComputeMainSequence" );

	CBaseAnimatingOverlay *pPlayer = GetBasePlayer();

	// Have our class or the mod-specific class determine what the current activity is.
	Activity idealActivity = CalcMainActivity();

#ifdef CLIENT_DLL
	Activity oldActivity = m_eCurrentMainSequenceActivity;
#endif
#line 1840
	// Store our current activity so the aim and fire layers know what to do.
	m_eCurrentMainSequenceActivity = idealActivity;

	// Hook to force playback of a specific requested full-body sequence
	if ( m_nSpecificMainSequence >= 0 )
	{
		if ( pPlayer->GetSequence() != m_nSpecificMainSequence )
		{
			pPlayer->ResetSequence( m_nSpecificMainSequence );
			ResetGroundSpeed();
			return;
		}
		 
		if ( !pPlayer->IsSequenceFinished() )
			return;

		m_nSpecificMainSequence = -1;
		RestartMainSequence();
		ResetGroundSpeed();
	}

	// Export to our outer class..
	int animDesired = SelectWeightedSequence( TranslateActivity( idealActivity ) );
	if ( pPlayer->GetSequenceActivity( pPlayer->GetSequence() ) == pPlayer->GetSequenceActivity( animDesired ) )
		return;

	if ( animDesired < 0 )
	{
		 animDesired = 0;
	}

	pPlayer->ResetSequence( animDesired );

#ifdef CLIENT_DLL
	// If we went from idle to walk, reset the interpolation history.
	if ( ( oldActivity == ACT_MP_CROUCH_IDLE || oldActivity == ACT_MP_STAND_IDLE || oldActivity == ACT_MP_STAND_SECONDARY ||
		   oldActivity == ACT_MP_DEPLOYED_IDLE || oldActivity == ACT_MP_CROUCH_DEPLOYED_IDLE ) &&
		 ( idealActivity == ACT_MP_WALK || idealActivity == ACT_MP_CROUCHWALK ) )
	{
		ResetGroundSpeed();
	}
#endif
#line 1872
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pStudioHdr - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::ComputeSequences( CStudioHdr *pStudioHdr )
{
	VPROF( "CBlackMesaPlayerAnimState::ComputeSequences" );

	// Lower body (walk/run/idle).
	ComputeMainSequence();

	// The groundspeed interpolator uses the main sequence info.
	UpdateInterpolators();		
	ComputeGestureSequence( pStudioHdr );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::DebugShowEyeYaw( void )
{
#ifdef _NDEBUG

	float flBaseSize = 10;
	float flHeight = 80;

	Vector vecPos = GetOuter()->GetAbsOrigin() + Vector( 0.0f, 0.0f, 3.0f );
	QAngle angles( 0.0f, 0.0f, 0.0f );

	angles[YAW] = m_flEyeYaw;

	Vector vecForward, vecRight, vecUp;
	AngleVectors( angles, &vecForward, &vecRight, &vecUp );

	// Draw a red triangle on the ground for the eye yaw.
	debugoverlay->AddTriangleOverlay( ( vecPos + vecRight * flBaseSize / 2.0f ), 
		( vecPos - vecRight * flBaseSize / 2.0f ), 
		( vecPos + vecForward * flHeight, 255, 0, 0, 255, false, 0.01f );

#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : iStartLine - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::DebugShowAnimState( int iStartLine )
{
	Vector vOuterVel;
	GetOuterAbsVelocity( vOuterVel );

	Anim_StateLog( "----------------- frame %d -----------------\n", gpGlobals->framecount );

	int iLine = iStartLine;
	Anim_StatePrintf( iLine++, "main: %s, cycle: %.2f\n", GetSequenceName( GetBasePlayer()->GetModelPtr(), GetBasePlayer()->GetSequence() ), GetBasePlayer()->GetCycle() );

#if defined( CLIENT_DLL )
	for ( int i=0; i < GetBasePlayer()->GetNumAnimOverlays()-1; i++ )
	{
		C_AnimationLayer *pLayer = GetBasePlayer()->GetAnimOverlay( i );
		Anim_StatePrintf( iLine++, "%s, weight: %.2f, cycle: %.2f, aim (%d)", 
			pLayer->m_nOrder == CBaseAnimatingOverlay::MAX_OVERLAYS ? "--" : GetSequenceName( GetBasePlayer()->GetModelPtr(), pLayer->m_nSequence ), 
			pLayer->m_nOrder == CBaseAnimatingOverlay::MAX_OVERLAYS ? -1 :(float)pLayer->m_flWeight, 
			pLayer->m_nOrder == CBaseAnimatingOverlay::MAX_OVERLAYS ? -1 :(float)pLayer->m_flCycle, 
			i
			);
	}
#endif
#line 1930
	Anim_StatePrintf( iLine++, "vel: %.2f, time: %.2f, max: %.2f", 
		vOuterVel.Length2D(), gpGlobals->curtime, GetInterpolatedGroundSpeed() );
		
	Anim_StateLog( "--------------------------------------------\n\n" );

	// Draw a red triangle on the ground for the eye yaw.
	float flBaseSize = 10;
	float flHeight = 80;
	Vector vBasePos = GetBasePlayer()->GetAbsOrigin() + Vector( 0, 0, 3 );
	QAngle angles( 0, 0, 0 );
	angles[YAW] = m_flEyeYaw;
	Vector vForward, vRight, vUp;
	AngleVectors( angles, &vForward, &vRight, &vUp );
	debugoverlay->AddTriangleOverlay( vBasePos+vRight*flBaseSize/2, vBasePos-vRight*flBaseSize/2, vBasePos+vForward*flHeight, 255, 0, 0, 255, false, 0.01 );

	// Draw a blue triangle on the ground for the body yaw.
	angles[YAW] = m_angRender[YAW];
	AngleVectors( angles, &vForward, &vRight, &vUp );
	debugoverlay->AddTriangleOverlay( vBasePos+vRight*flBaseSize/2, vBasePos-vRight*flBaseSize/2, vBasePos+vForward*flHeight, 0, 0, 255, 255, false, 0.01 );	
}

// Debug!
static const char *s_aGestureSlotNames[BM_GESTURE_SLOT_COUNT] =
{
	"Attack and Reload",
	"Jump",
	"VCD",
	"Custom"
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::DebugGestureInfo( void )
{
	CBlackMesaPlayer *pPlayer = GetBasePlayer();
	if ( !pPlayer )
		return;

	int iLine = ( pPlayer->IsServer() ? 12 : ( 14 + BM_GESTURE_SLOT_COUNT ) );

	Anim_StatePrintf( iLine++, "%s\n", ( pPlayer->IsServer() ? "Server" : "Client" ) );

	for ( int iGesture = 0; iGesture < BM_GESTURE_SLOT_COUNT; ++iGesture )
	{
		GestureSlot_t *pGesture = &m_aGestureSlots[iGesture];
		if ( pGesture )
		{
			if( pGesture->m_bActive )
			{
#ifdef _MSC_VER
				float flPlaybackRate = pGesture->m_pAnimLayer->m_flPlaybackRate;
				float flCycle = pGesture->m_pAnimLayer->m_flCycle;
				int nSequence = pGesture->m_pAnimLayer->m_nSequence;

				Anim_StatePrintf( iLine++, "Gesture Slot %d(%s): %s %s(A:%s, C:%f P:%f)\n", 
					iGesture, 
					s_aGestureSlotNames[iGesture],
					ActivityList_NameForIndex( pGesture->m_iActivity ),
					GetSequenceName( pPlayer->GetModelPtr(), nSequence ),
					( pGesture->m_bAutoKill ? "true" : "false" ),
					flCycle, flPlaybackRate );
#else
				Anim_StatePrintf( iLine++, "Gesture Slot %d(%s): %s %s(A:%s, C:%f P:%f)\n", 
					iGesture, 
					s_aGestureSlotNames[iGesture],
					ActivityList_NameForIndex( pGesture->m_iActivity ),
					GetSequenceName( pPlayer->GetModelPtr(), pGesture->m_pAnimLayer->m_nSequence ),
					( pGesture->m_bAutoKill ? "true" : "false" ),
					(float)pGesture->m_pAnimLayer->m_flCycle, (float)pGesture->m_pAnimLayer->m_flPlaybackRate );
#endif
			}
			else
			{
				Anim_StatePrintf( iLine++, "Gesture Slot %d(%s): NOT ACTIVE!\n", iGesture, s_aGestureSlotNames[iGesture] );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : eyeYaw - 
//			eyePitch - 
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::Update( float eyeYaw, float eyePitch )
{
	// Profile the animation update.
	VPROF( "CBlackMesaPlayerAnimState::Update" );

	// Get the studio header for the player.
	CStudioHdr *pStudioHdr = GetBasePlayer()->GetModelPtr();
	if ( !pStudioHdr )
		return;

	// Check to see if we should be updating the animation state - dead, ragdolled?
	if ( !ShouldUpdateAnimState() )
	{
		ClearAnimationState();
		return;
	}

	// Store the eye angles.
	m_flEyeYaw = AngleNormalize( eyeYaw );
	m_flEyePitch = AngleNormalize( eyePitch );

	// Compute the player sequences.
	ComputeSequences( pStudioHdr );

	if ( SetupPoseParameters( pStudioHdr ) )
	{
		// Pose parameter - what direction are the player's legs running in.
		ComputePoseParam_MoveYaw( pStudioHdr );

		// Pose parameter - Torso aiming (up/down).
		ComputePoseParam_AimPitch( pStudioHdr );

		// Pose parameter - Torso aiming (rotation).
		ComputePoseParam_AimYaw( pStudioHdr );

		if ( m_PoseParameterData.m_iAnimType == BM_ANIMTYPE_LEGACY )
		{
			bool bIsMoving = false;
			float flRate = CalcMovementPlaybackRate( &bIsMoving );
			GetBasePlayer()->SetPlaybackRate( bIsMoving ? flRate : 1.0f );
		}

		GetBasePlayer()->SetLocalAngles( QAngle( 0, m_flCurrentFeetYaw, 0 ) );
	}

#ifdef CLIENT_DLL
	if ( C_BasePlayer::ShouldDrawLocalPlayer() && m_PoseParameterData.m_iAnimType == BM_ANIMTYPE_9WAY )
	{
		GetBasePlayer()->SetPlaybackRate( 1.0f );
	}
#endif
#line 2050
	if( mp_showgestureslots.GetInt() == GetBasePlayer()->entindex() )
	{
		DebugGestureInfo();
	}
}

//-----------------------------------------------------------------------------
// Purpose: New Model, init the pose parameters
//-----------------------------------------------------------------------------
void CBlackMesaPlayerAnimState::OnNewModel( void )
{
	m_bPoseParameterInit = false;
	m_PoseParameterData.Init();
#ifdef CLIENT_DLL
	ClearAnimationState();
#else
	ClearAnimationStateInline();
#endif
#line 2064
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CBlackMesaPlayerAnimState::InitGestureSlots( void )
{
	// Get the base player.
	CBlackMesaPlayer *pPlayer = GetBasePlayer();

	// Set the number of animation overlays we will use.
	if ( pPlayer )
	{
		pPlayer->SetNumAnimOverlays( BM_GESTURE_SLOT_COUNT );
	}

	// Setup the number of gesture slots.
	m_aGestureSlots.AddMultipleToTail( BM_GESTURE_SLOT_COUNT );

	MDLCACHE_CRITICAL_SECTION();
	for ( int iGesture = 0; iGesture < BM_GESTURE_SLOT_COUNT; ++iGesture )
	{
		m_aGestureSlots[iGesture].m_pAnimLayer = pPlayer->GetAnimOverlay( iGesture );
		if ( !m_aGestureSlots[iGesture].m_pAnimLayer )
			return false;

		ResetGestureSlot( iGesture );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *pPlayer - 
//-----------------------------------------------------------------------------
CBlackMesaPlayerAnimState::CBlackMesaPlayerAnimState( CBlackMesaPlayer *pPlayer )
#ifdef CLIENT_DLL
	: m_iv_flMaxGroundSpeed( "CBlackMesaPlayerAnimState::m_iv_flMaxGroundSpeed" )
#endif
{
	// Pose parameters.
	m_bPoseParameterInit = false;
	m_PoseParameterData.Init();
	m_DebugAnimData.Init();

	m_pPlayer = NULL;
	m_angRender.Init();

	m_bCurrentFeetYawInitialized = false;
	m_flLastAnimationStateClearTime = 0.0f;

	m_flEyeYaw = 0.0f;
	m_flEyePitch = 0.0f;
	m_flGoalFeetYaw = 0.0f;
	m_flCurrentFeetYaw = 0.0f;
	m_flLastAimTurnTime = 0.0f;

	// Jumping.
	m_bJumping = false;
	m_flJumpStartTime = 0.0f;	
	m_bFirstJumpFrame = false;

	// Swimming
	m_bInSwim = false;
	m_bFirstSwimFrame = true;

	// Dying
	m_bDying = false;
	m_bFirstDyingFrame = true;

	m_eCurrentMainSequenceActivity = ACT_INVALID;	
	m_nSpecificMainSequence = -1;

	// Weapon data.
	m_hActiveWeapon = NULL;

#ifdef CLIENT_DLL
	m_iv_flMaxGroundSpeed.Setup( &m_flMaxGroundSpeed, LATCH_ANIMATION_VAR | INTERPOLATE_LINEAR_ONLY );
	m_flLastGroundSpeedUpdateTime = 0.0f;
#endif

	m_flMaxGroundSpeed = 0.0f;

	m_bForceAimYaw = false;

	// Get the player this animation data works on.
	m_pPlayer = pPlayer;

	InitGestureSlots();
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
extern mstudioevent_t *GetEventIndexForSequence( mstudioseqdesc_t &seqdesc );

void CBlackMesaPlayerAnimState::RunGestureSlotAnimEventsToCompletion( GestureSlot_t *pGesture )
{
	CBlackMesaPlayer *pPlayer = GetBasePlayer();
	if( !pPlayer )
		return;

	// Get the studio header for the player.
	CStudioHdr *pStudioHdr = pPlayer->GetModelPtr();
	if ( !pStudioHdr )
		return;

	// Do all the anim events between previous cycle and 1.0, inclusive
	mstudioseqdesc_t &seqdesc = pStudioHdr->pSeqdesc( pGesture->m_pAnimLayer->m_nSequence );
	if ( seqdesc.numevents > 0 )
	{
		mstudioevent_t *pevent = GetEventIndexForSequence( seqdesc );

		for (int i = 0; i < (int)seqdesc.numevents; i++)
		{
			if ( pevent[i].type & AE_TYPE_NEWEVENTSYSTEM )
			{
				if ( !( pevent[i].type & AE_TYPE_SERVER ) )
					continue;
			}
			else if ( pevent[i].event >= 5000 )
				continue;

			if ( pevent[i].cycle > pGesture->m_pAnimLayer->m_flPrevCycle &&
				pevent[i].cycle <= pGesture->m_pAnimLayer->m_flCycle )
			{
				pPlayer->FireEvent( pPlayer->GetAbsOrigin(), pPlayer->GetAbsAngles(),
					( pevent[i].type & AE_TYPE_NEWEVENTSYSTEM ) ? (unsigned short)pevent[i].event : pevent[i].event, pevent[ i ].pszOptions() );
			}
		}
	}
}
#endif
