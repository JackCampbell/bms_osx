//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Zombified scientist. Behaviour, claw damage and headcrab rules are in ai_basezombie.cpp.
//			Shipped (skill.cfg): 50 health, claws reach 65 units, all *_dmg_scale cvars 1 (no change).
//			npc_zombie_scientist_torso starts as a crawling torso with the same full health.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basezombie.h"
#include "ammodef.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ZOMBIE_SCIENTIST_MODEL	"models/zombies/zombie_sci.mdl"

ConVar sk_zombie_scientist_health( "sk_zombie_scientist_health", "0" );
ConVar sk_zombie_scientist_melee_range( "sk_zombie_scientist_melee_range", "0" );
ConVar sk_zombie_scientist_bullet_dmg_scale( "sk_zombie_scientist_bullet_dmg_scale", "0" );
ConVar sk_zombie_scientist_357_dmg_scale( "sk_zombie_scientist_357_dmg_scale", "0" );
ConVar sk_zombie_scientist_buckshot_dmg_scale( "sk_zombie_scientist_buckshot_dmg_scale", "0" );
ConVar sk_zombie_scientist_blunt_dmg_scale( "sk_zombie_scientist_blunt_dmg_scale", "0" );

//=============================================================================
class CNPC_Zombie_Scientist : public CAI_BaseZombie
{
	DECLARE_CLASS( CNPC_Zombie_Scientist, CAI_BaseZombie );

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

LINK_ENTITY_TO_CLASS( npc_zombie_scientist, CNPC_Zombie_Scientist );

//-----------------------------------------------------------------------------
void CNPC_Zombie_Scientist::Precache( void )
{
	PropBreakablePrecacheAll( MAKE_STRING( ZOMBIE_SCIENTIST_MODEL ) );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_Zombie_Scientist::Spawn( void )
{
	SetBloodColor( BLOOD_COLOR_RED );

	SetHealth( sk_zombie_scientist_health.GetInt() );
	SetMaxHealth( sk_zombie_scientist_health.GetInt() );

	// Sees 78 degrees to each side.
	m_flFieldOfView = 0.2f;

	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
void CNPC_Zombie_Scientist::SetZombieModel( void )
{
	Hull_t lastHull = GetHullType();

	if ( m_fIsTorso && !FStrEq( STRING( GetModelName() ), GetTorsoModel() ) )
	{
		SetModel( GetTorsoModel() );
		SetHullType( HULL_TINY );
	}
	else if ( !GetModelIndex() )
	{
		SetModel( ZOMBIE_SCIENTIST_MODEL );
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
int CNPC_Zombie_Scientist::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if ( inputInfo.GetDamageType() & DMG_BULLET )
	{
		// The base class then halves non-head bullets, but not buckshot.
		if ( inputInfo.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( inputInfo.GetDamageType() & DMG_BUCKSHOT )
				info.ScaleDamage( sk_zombie_scientist_buckshot_dmg_scale.GetFloat() );
			else
				info.ScaleDamage( sk_zombie_scientist_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			info.ScaleDamage( sk_zombie_scientist_357_dmg_scale.GetFloat() );
		}
	}

	if ( inputInfo.GetDamageType() & DMG_CLUB )
	{
		info.ScaleDamage( sk_zombie_scientist_blunt_dmg_scale.GetFloat() );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
bool CNPC_Zombie_Scientist::CanBecomeLiveTorso( void )
{
	return true;
}

//-----------------------------------------------------------------------------
float CNPC_Zombie_Scientist::GetClawAttackRange( void ) const
{
	return sk_zombie_scientist_melee_range.GetFloat();
}

//-----------------------------------------------------------------------------
const char *CNPC_Zombie_Scientist::GetLegsModel( void )
{
	return "models/gibs/zombies/zombie_sci/legs.mdl";
}

//-----------------------------------------------------------------------------
const char *CNPC_Zombie_Scientist::GetTorsoModel( void )
{
	return "models/zombies/zombie_sci_torso.mdl";
}

//=============================================================================
class CNPC_Zombie_Scientist_Torso : public CNPC_Zombie_Scientist
{
	DECLARE_CLASS( CNPC_Zombie_Scientist_Torso, CNPC_Zombie_Scientist );

public:
	virtual void	Spawn( void );
};

LINK_ENTITY_TO_CLASS( npc_zombie_scientist_torso, CNPC_Zombie_Scientist_Torso );

//-----------------------------------------------------------------------------
void CNPC_Zombie_Scientist_Torso::Spawn( void )
{
	m_fIsTorso = true;

	BaseClass::Spawn();
}
