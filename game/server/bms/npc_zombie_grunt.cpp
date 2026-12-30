//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Zombified HECU marine. Behaviour, claw damage and headcrab rules are in ai_basezombie.cpp.
//			Shipped (skill.cfg): 60 health, claws reach 65 units, all *_dmg_scale cvars 1 (no change).
//			npc_zombie_grunt_torso starts as a crawling torso with the same full health.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basezombie.h"
#include "ammodef.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ZOMBIE_GRUNT_MODEL	"models/zombies/zombie_grunt.mdl"

ConVar sk_zombie_grunt_health( "sk_zombie_grunt_health", "0" );
ConVar sk_zombie_grunt_melee_range( "sk_zombie_grunt_melee_range", "0" );
ConVar sk_zombie_grunt_bullet_dmg_scale( "sk_zombie_grunt_bullet_dmg_scale", "0" );
ConVar sk_zombie_grunt_357_dmg_scale( "sk_zombie_grunt_357_dmg_scale", "0" );
ConVar sk_zombie_grunt_buckshot_dmg_scale( "sk_zombie_grunt_buckshot_dmg_scale", "0" );
ConVar sk_zombie_grunt_blunt_dmg_scale( "sk_zombie_grunt_blunt_dmg_scale", "0" );

//=============================================================================
class CNPC_Zombie_Grunt : public CAI_BaseZombie
{
	DECLARE_CLASS( CNPC_Zombie_Grunt, CAI_BaseZombie );

public:
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	SetZombieModel( void );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo );

	virtual bool	CanBecomeLiveTorso( void );
	virtual float	GetClawAttackRange( void ) const;
	virtual const char *GetLegsModel( void );
	virtual const char *GetTorsoModel( void );
};

LINK_ENTITY_TO_CLASS( npc_zombie_grunt, CNPC_Zombie_Grunt );

//-----------------------------------------------------------------------------
void CNPC_Zombie_Grunt::Precache( void )
{
	PropBreakablePrecacheAll( MAKE_STRING( ZOMBIE_GRUNT_MODEL ) );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_Zombie_Grunt::Spawn( void )
{
	SetBloodColor( BLOOD_COLOR_RED );

	SetHealth( sk_zombie_grunt_health.GetInt() );
	SetMaxHealth( sk_zombie_grunt_health.GetInt() );

	// Sees 78 degrees to each side.
	m_flFieldOfView = 0.2f;

	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
void CNPC_Zombie_Grunt::SetZombieModel( void )
{
	Hull_t lastHull = GetHullType();

	if ( m_fIsTorso && !FStrEq( STRING( GetModelName() ), GetTorsoModel() ) )
	{
		SetModel( GetTorsoModel() );
		SetHullType( HULL_TINY );
	}
	else if ( !GetModelIndex() )
	{
		SetModel( ZOMBIE_GRUNT_MODEL );
		SetHullType( HULL_HUMAN );
	}

	SetBodygroup( ZOMBIE_BODYGROUP_HEADCRAB, m_fIsHeadless );

	SetHullSizeNormal( true );
	SetDefaultEyeOffset();
	SetActivity( ACT_IDLE );

	if ( lastHull != GetHullType() && VPhysicsGetObject() )
	{
		SetupVPhysicsHull();
	}
}

//-----------------------------------------------------------------------------
int CNPC_Zombie_Grunt::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if ( inputInfo.GetDamageType() & DMG_BULLET )
	{
		// The base class then halves non-head bullets, but not buckshot.
		if ( inputInfo.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( inputInfo.GetDamageType() & DMG_BUCKSHOT )
				info.ScaleDamage( sk_zombie_grunt_buckshot_dmg_scale.GetFloat() );
			else
				info.ScaleDamage( sk_zombie_grunt_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			info.ScaleDamage( sk_zombie_grunt_357_dmg_scale.GetFloat() );
		}
	}

	if ( inputInfo.GetDamageType() & DMG_CLUB )
	{
		info.ScaleDamage( sk_zombie_grunt_blunt_dmg_scale.GetFloat() );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
bool CNPC_Zombie_Grunt::CanBecomeLiveTorso( void )
{
	return true;
}

//-----------------------------------------------------------------------------
float CNPC_Zombie_Grunt::GetClawAttackRange( void ) const
{
	return sk_zombie_grunt_melee_range.GetFloat();
}

//-----------------------------------------------------------------------------
const char *CNPC_Zombie_Grunt::GetLegsModel( void )
{
	return "models/gibs/zombies/zombie_grunt/legs.mdl";
}

//-----------------------------------------------------------------------------
const char *CNPC_Zombie_Grunt::GetTorsoModel( void )
{
	return "models/zombies/zombie_grunt_torso.mdl";
}

//=============================================================================
class CNPC_Zombie_Grunt_Torso : public CNPC_Zombie_Grunt
{
	DECLARE_CLASS( CNPC_Zombie_Grunt_Torso, CNPC_Zombie_Grunt );

public:
	virtual void	Spawn( void );
};

LINK_ENTITY_TO_CLASS( npc_zombie_grunt_torso, CNPC_Zombie_Grunt_Torso );

//-----------------------------------------------------------------------------
void CNPC_Zombie_Grunt_Torso::Spawn( void )
{
	m_fIsTorso = true;

	BaseClass::Spawn();
}
