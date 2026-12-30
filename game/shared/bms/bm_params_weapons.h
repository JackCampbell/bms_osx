//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Weapon gameplay params (scripts/gameplay/*.dmx, paramDef "WeaponParamDef").
//
//=============================================================================//

#ifndef BM_PARAMS_WEAPONS_H
#define BM_PARAMS_WEAPONS_H
#ifdef _WIN32
#pragma once
#endif

#include "bm_params_manager.h"
#include "weapon_parse.h"

// How the values below get here
//   Each weapon reads scripts/gameplay/weapons/<weapon classname>.dmx; bm_params_weapons.cpp maps the file's
//   names to these fields. Both the server and the client read the files, so both need the same copy.
//   Any setting can have a second copy with "_multiplayer" on the end of its name (damage_multiplayer), which
//   wins in multiplayer. params_reload (cheat) re-reads the files without a map change.

// Sound script entry names, one per WeaponSound_t
struct soundParams_t
{
	char			aShootSounds[NUM_SHOOT_SOUND_TYPES][64];
};

// Every shot picks a random value between min and max for each axis (CBlackMesaBaseWeapon::AddViewKick).
// Angles are pitch yaw roll in degrees, and negative pitch kicks up. Offsets are forward right up in units.
struct recoilParams_t
{
	Vector			m_vecMinSnapAngles;					// moves the player's aim for good, spread over the 0.1 s after the shot
	Vector			m_vecMaxSnapAngles;
	Vector			m_vecMinPunchAngles;				// kick; adds up over shots, moves the bullets too, recovers 0.1 s after the last shot
	Vector			m_vecMaxPunchAngles;
	Vector			m_vecMinPunchOffset;				// pushes the camera, recovers like the punch angles
	Vector			m_vecMaxPunchOffset;
};

// Only read by CBlackMesaBaseWeaponMelee, so in practice the crowbar
struct meleeParams_t
{
	float			m_flCycleMiss;						// seconds until the next swing after missing
	float			m_flCycleHit;						// seconds until the next swing after hitting anything, walls included
	float			m_flForce;							// physics push, separate from damage
	float			m_flDamage;
	float			m_flRange;							// units from the eyes; the swing's box reaches about 16 further
};

// One trigger pull. Used by CBaseCombatCharacter::FireWeaponBullets in te_bullet.cpp.
struct bulletParams_t
{
	int				m_nShotCount;						// pellets per shot; at least 1
	float			m_flDamage;							// per pellet, before falloff
	float			m_flRangeMin;						// where the fade to zero damage starts; 0 = no fade
	float			m_flRangeMax;						// bullets stop here; also where the fade reaches zero
	float			m_flRangeModifier;					// damage is multiplied by this for every 500 units travelled
	float			m_flPenetrationNumLayers;			// things a bullet can hit before it stops; 1 = stops at the first
	float			m_flPenetrationPower;				// thickest wall it goes through in units, scaled by material
	float			m_flPenetrationMaxDistance;			// no penetration beyond this many units from the shooter; 0 = no limit
	float			m_flCharacterPenetrationMaxDistance;	// within this many units, passing through players and NPCs is free; 0 = never
	Vector			m_vecSpread;						// the file has the full cone width in degrees; ValidateParams stores sin( half the angle )
	float			m_flNPCMovementInaccuracyPenaltyMultiplier;	// spread multiplier for an NPC moving at 120 units/s or faster; less below that
	float			m_flSkillInaccuracyPenaltyDelta;	// fraction taken OFF the spread on hard, despite the name; does nothing on easy and normal
};

// What a player's attack does. NPCs holding the same weapon use npcAttackParams_t instead.
struct playerAttackParams_t
{
	float			m_flCycle;							// seconds between shots
	recoilParams_t	m_Recoil;
	meleeParams_t	m_Melee;
	bulletParams_t	m_Bullet;
};

// What NPCs do with the weapon: fire a random number of shots, m_flCycle seconds apart, then rest
struct npcAttackParams_t
{
	float			m_flCycle;
	int				m_nBurstCountMin;
	int				m_nBurstCountMax;
	float			m_flRestTimeMin;
	float			m_flRestTimeMax;
	bulletParams_t	m_Bullet;
};

class weaponParams_t : public IParamsInstance
{
public:
	virtual void	InitParams( const char *pszName );
	virtual bool	ValidateParams( void );

	static weaponParams_t *GetWeaponInfo( int iWeaponID );

	char			m_szViewModel[64];
	char			m_szClassName[64];
	char			m_szPlayerModel[64];				// world model: on the ground, and carried unless m_szPlayerModelCarried is set
	char			m_szPlayerModelCarried[64];			// world model while someone holds it (the gluon's backpack version)
	char			m_szAnimPrefix[64];					// returned by GetAnimPrefix()
	char			m_szPrimaryAmmo[32];				// ammo names come from bms_ammodef.cpp
	char			m_szSecondaryAmmo[32];
	char			m_szUnknown188[32];					// returned by GetPrintName(), but nothing fills it: the files' "printname" is not read
	char			m_szMuzzleFlashFirstPerson[64];
	char			m_szMuzzleFlashThirdPerson[64];
	char			m_szBrassEjectionModel[128];		// for EjectShell(); EjectBrass() takes its model from scripts/animevents
	char			m_szTracer[32];
	int				m_nBucket;							// weapon selection slot, counted from 0
	int				m_nBucketPosition;					// place inside that slot
	int				m_nItemFlags;						// ITEM_FLAG_* bits
	int				m_nWeight;							// how much auto-switch prefers it; higher wins
	int				m_nClipSize;						// -1 = no clip, fires straight from the ammo reserve
	int				m_nClip2Size;
	int				m_nDefaultClip;						// ammo that comes with the weapon; -1 = a full clip
	int				m_nDefaultClip2;
	int				m_nPrimaryAmmoType;
	int				m_nSecondaryAmmoType;
	bool			m_bEjectBrassOnMuzzleflash;			// drop a shell with every muzzle flash instead of waiting for an animation event
	bool			m_bAutoSwitchTo;
	bool			m_bAutoSwitchFrom;
	float			m_flFovViewmodel;					// smaller makes the first-person model look bigger; v_viewmodel_fov overrides it
	float			m_flFovScope;						// read from the file, not used by any code
	float			m_flFovZoomIronsight;				// player FOV while aiming with iron sights
	float			m_flFovZoomClassic;					// player FOV while aiming with cl_ironsight_classic 1, and always in multiplayer
	float			m_flFovZoomSpeed;					// seconds to zoom in or out; multiplayer uses mp_weapon_zoom_time instead
	soundParams_t	m_Sounds;
	playerAttackParams_t m_Attacks[2];					// indexed by WEAPON_ATTACK_PRIMARY / WEAPON_ATTACK_SECONDARY
	npcAttackParams_t m_NPCAttack;
	int				m_nBucketController;				// the same two for the controller weapon menu
	int				m_nBucketPositionController;
};

#endif // BM_PARAMS_WEAPONS_H
