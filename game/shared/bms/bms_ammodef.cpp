//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa ammo types and how much of each a player can carry.
//			To add one: add it to BMAmmoID (bms_shareddefs.h) and here, at the same place in the order. The game
//			only checks that the counts match.
//
//=============================================================================//

#include "cbase.h"
#include "ammodef.h"
#include "bms_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// skill.cfg sets all of these. It differs from the defaults for .357 (18) and RPG (6).
ConVar sk_ammo_9mm_max( "sk_ammo_9mm_max", "150", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_357_max( "sk_ammo_357_max", "12", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_buckshot_max( "sk_ammo_buckshot_max", "64", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_bolt_max( "sk_ammo_bolt_max", "10", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_energy_max( "sk_ammo_energy_max", "100", FCVAR_REPLICATED | FCVAR_NOTIFY );	// one pool for tau and gluon
ConVar sk_ammo_snark_max( "sk_ammo_snark_max", "15", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_hornet_max( "sk_ammo_hornet_max", "8", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_grenade_mp5_max( "sk_ammo_grenade_mp5_max", "3", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_grenade_rpg_max( "sk_ammo_grenade_rpg_max", "3", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_grenade_frag_max( "sk_ammo_grenade_frag_max", "10", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_grenade_satchel_max( "sk_ammo_grenade_satchel_max", "5", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_ammo_grenade_tripmine_max( "sk_ammo_grenade_tripmine_max", "6", FCVAR_REPLICATED | FCVAR_NOTIFY );

ConVar sk_plr_dmg_sniper_round( "sk_plr_dmg_sniper_round", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );	// shipped: 20 (skill.cfg)
ConVar sk_npc_dmg_sniper_round( "sk_npc_dmg_sniper_round", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_max_sniper_round( "sk_max_sniper_round", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_plr_dmg_50cal( "sk_plr_dmg_50cal", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );	// shipped: 6 (skill.cfg)
ConVar sk_npc_dmg_50cal( "sk_npc_dmg_50cal", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_max_50cal( "sk_max_50cal", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_dmg_sniper_penetrate_plr( "sk_dmg_sniper_penetrate_plr", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_dmg_sniper_penetrate_npc( "sk_dmg_sniper_penetrate_npc", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );
ConVar sk_dmg_sentry( "sk_dmg_sentry", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );	// shipped: 4 (skill.cfg)
ConVar sk_max_sentry( "sk_max_sentry", "0", FCVAR_REPLICATED | FCVAR_NOTIFY );

// shared ammo definition
// JAY: Trying to make a more physical bullet response
#define BULLET_MASS_GRAINS_TO_LB(grains)	(0.002285*(grains)/16.0f)
#define BULLET_MASS_GRAINS_TO_KG(grains)	lbs2kg(BULLET_MASS_GRAINS_TO_LB(grains))

// exaggerate all of the forces, but use real numbers to keep them consistent
#define BULLET_IMPULSE_EXAGGERATION			3.5
// convert a velocity in ft/sec and a mass in grains to an impulse in kg in/s
#define BULLET_IMPULSE(grains, ftpersec)	((ftpersec)*12*BULLET_MASS_GRAINS_TO_KG(grains)*BULLET_IMPULSE_EXAGGERATION)

CAmmoDef *GetAmmoDef()
{
	static CAmmoDef def;
	static bool bInitted = false;

	if ( !bInitted )
	{
		// The first twelve have no damage here (NULL): it comes from the weapon's .dmx or the projectile's own cvars.
		// BULLET_IMPULSE is how hard a hit pushes, from bullet weight in grains and speed in feet per second.
		def.AddAmmoType( "9mm",					DMG_BULLET,					TRACER_LINE_AND_WHIZ,	NULL, NULL, "sk_ammo_9mm_max",				BULLET_IMPULSE( 200, 1225 ), 0 );
		def.AddAmmoType( "357",					DMG_BULLET,					TRACER_LINE_AND_WHIZ,	NULL, NULL, "sk_ammo_357_max",				BULLET_IMPULSE( 800, 5000 ), 0 );
		def.AddAmmoType( "bolt",				DMG_NEVERGIB,				TRACER_LINE,			NULL, NULL, "sk_ammo_bolt_max",				BULLET_IMPULSE( 800, 8000 ), 0 );
		def.AddAmmoType( "buckshot",			DMG_BULLET | DMG_BUCKSHOT,	TRACER_LINE,			NULL, NULL, "sk_ammo_buckshot_max",			BULLET_IMPULSE( 400, 1200 ), 0 );
		def.AddAmmoType( "energy",				DMG_SHOCK,						TRACER_NONE,			NULL, NULL, "sk_ammo_energy_max",			BULLET_IMPULSE( 800, 5000 ), 0 );
		def.AddAmmoType( "grenade_mp5",			0,							TRACER_NONE,			NULL, NULL, "sk_ammo_grenade_mp5_max",		0, 0 );
		def.AddAmmoType( "grenade_rpg",			0,							TRACER_NONE,			NULL, NULL, "sk_ammo_grenade_rpg_max",		0, 0 );
		def.AddAmmoType( "grenade_frag",		0,							TRACER_NONE,			NULL, NULL, "sk_ammo_grenade_frag_max",		0, 0 );
		def.AddAmmoType( "grenade_satchel",		0,							TRACER_NONE,			NULL, NULL, "sk_ammo_grenade_satchel_max",	0, 0 );
		def.AddAmmoType( "grenade_tripmine",	0,							TRACER_NONE,			NULL, NULL, "sk_ammo_grenade_tripmine_max",	0, 0 );
		def.AddAmmoType( "grenade_hornet",		0,							TRACER_NONE,			NULL, NULL, "sk_ammo_hornet_max",			0, 0 );
		def.AddAmmoType( "snark",				0,							TRACER_NONE,			NULL, NULL, "sk_ammo_snark_max",			0, 0 );
		def.AddAmmoType( "50cal",				DMG_BULLET | DMG_ALWAYSGIB,	TRACER_LINE_AND_WHIZ,	"sk_plr_dmg_50cal", "sk_npc_dmg_50cal", "sk_max_50cal", BULLET_IMPULSE( 650, 6000 ), 0 );
		def.AddAmmoType( "sentry",				DMG_BULLET,					TRACER_LINE_AND_WHIZ,	"sk_dmg_sentry", "sk_dmg_sentry", "sk_max_sentry", BULLET_IMPULSE( 200, 1225 ), 0 );
		def.AddAmmoType( "SniperRound",			DMG_BULLET,					TRACER_NONE,			"sk_plr_dmg_sniper_round", "sk_npc_dmg_sniper_round", "sk_max_sniper_round", BULLET_IMPULSE( 650, 6000 ), 0 );
		def.AddAmmoType( "SniperPenetratedRound", DMG_BULLET,				TRACER_NONE,			"sk_dmg_sniper_penetrate_plr", "sk_dmg_sniper_penetrate_npc", "sk_max_sniper_round", BULLET_IMPULSE( 150, 6000 ), 0 );

		if ( def.m_nAmmoIndex != AMMO_MAX )
		{
			Error( "CRITICAL ERROR: AmmoDef ammo count %i does not match up with BMAmmoID::AMMO_MAX %i", def.m_nAmmoIndex, AMMO_MAX );
		}

		bInitted = true;
	}

	return &def;
}
