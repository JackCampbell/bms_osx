//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Zombified HEV scientist with a helmet flashlight. The rest of the behaviour is in ai_basezombie.cpp.
//			Shipped (skill.cfg): 120 health, all *_dmg_scale cvars 1 (no change).
//			- Armor: hits to the body, arms and legs do 5% damage, hits to the head 250%.
//			- The headcrab never comes off when the zombie is shot or blown up.
//			- Keyvalues: flashlight_status 0/1, FlashLight_Shadows 0/1. Input: SetFlashLightState 0/1.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basezombie.h"
#include "ammodef.h"
#include "props.h"
#include "Sprite.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ZOMBIE_HEV_MODEL		"models/zombies/zombie_hev.mdl"
#define ZOMBIE_HEV_FLASHLIGHT	"effects/lensflare/interdimensional_4_ray.vmt"

ConVar sk_zombie_hev_health( "sk_zombie_hev_health", "0" );
// Not used: this zombie has no GetClawAttackRange() of its own, so its claws reach 55 units (ZOMBIE_MELEE_REACH).
ConVar sk_zombie_hev_melee_range( "sk_zombie_hev_melee_range", "0" );
ConVar sk_zombie_hev_bullet_dmg_scale( "sk_zombie_hev_bullet_dmg_scale", "0" );
ConVar sk_zombie_hev_357_dmg_scale( "sk_zombie_hev_357_dmg_scale", "0" );
ConVar sk_zombie_hev_buckshot_dmg_scale( "sk_zombie_hev_buckshot_dmg_scale", "0" );
ConVar sk_zombie_hev_blunt_dmg_scale( "sk_zombie_hev_blunt_dmg_scale", "0" );

extern int g_interactionBarnacleVictimGrab;

//=============================================================================
class CNPC_Zombie_Hev : public CAI_BaseZombie
{
	DECLARE_CLASS( CNPC_Zombie_Hev, CAI_BaseZombie );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNPC_Zombie_Hev()
	{
		m_flashlightStatusNetwork.m_Value = 1;
		m_flashlightStatusNetwork.GetForModify();
	}

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	SetZombieModel( void );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo );
	virtual void	TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual bool	HandleInteraction( int interactionType, void *data, CBaseCombatCharacter *sourceEnt );
	virtual float	GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info );
	virtual void	IdleSound( void );
	virtual bool	ShouldPlayIdleSound( void );
	virtual HeadcrabRelease_t ShouldReleaseHeadcrab( const CTakeDamageInfo &info, float flDamageThreshold );

	virtual bool	CanBecomeLiveTorso( void );
	virtual const char *GetLegsModel( void );
	virtual const char *GetTorsoModel( void );

	void			InputSetFlashLightState( inputdata_t &inputdata );

	void CreateFlashlightSprite( void )
	{
		if ( !m_flashlightSprite && m_flashlightStatusNetwork )
		{
			m_flashlightSprite = CSprite::SpriteCreate( ZOMBIE_HEV_FLASHLIGHT, GetAbsOrigin(), false );
			if ( m_flashlightSprite )
			{
				m_flashlightSprite->SetAttachment( this, LookupAttachment( "flashlight" ) );
				m_flashlightSprite->SetSpriteScale( 0.02f );
				m_flashlightSprite->SetTransparency( kRenderWorldGlow, 255, 255, 255, 255, kRenderFxNoDissipation );
			}
		}
	}

private:
	CHandle<CSprite>	m_flashlightSprite;
	CNetworkVar( int, m_flashlightStatusNetwork );
	CNetworkVar( int, m_nEnableFlashLightShadows );
	Vector				m_vecLastHitDir;
};

IMPLEMENT_SERVERCLASS_ST( CNPC_Zombie_Hev, DT_NPC_Zombie_Hev )
	SendPropInt( SENDINFO( m_flashlightStatusNetwork ), 12, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nEnableFlashLightShadows ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CNPC_Zombie_Hev )
	DEFINE_FIELD( m_flashlightSprite, FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_flashlightStatusNetwork, FIELD_INTEGER, "flashlight_status" ),
	DEFINE_KEYFIELD( m_nEnableFlashLightShadows, FIELD_INTEGER, "FlashLight_Shadows" ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetFlashLightState", InputSetFlashLightState ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_zombie_hev, CNPC_Zombie_Hev );

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::Precache( void )
{
	PropBreakablePrecacheAll( MAKE_STRING( ZOMBIE_HEV_MODEL ) );

	PrecacheScriptSound( "npc_zombie_hev.Idle" );
	PrecacheScriptSound( "npc_zombie_hev.Flatline" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::Spawn( void )
{
	SetBloodColor( BLOOD_COLOR_RED );

	SetHealth( sk_zombie_hev_health.GetInt() );
	SetMaxHealth( sk_zombie_hev_health.GetInt() );

	// Sees 78 degrees to each side.
	m_flFieldOfView = 0.2f;

	BaseClass::Spawn();

	CreateFlashlightSprite();
}

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::InputSetFlashLightState( inputdata_t &inputdata )
{
	if ( inputdata.value.Int() > 0 )
	{
		m_flashlightStatusNetwork = 1;

		CreateFlashlightSprite();

		if ( m_flashlightSprite )
		{
			m_flashlightSprite->TurnOn();
		}
	}
	else
	{
		m_flashlightStatusNetwork = 0;

		if ( m_flashlightSprite )
		{
			m_flashlightSprite->TurnOff();
		}
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::SetZombieModel( void )
{
	Hull_t lastHull = GetHullType();

	if ( m_fIsTorso && !FStrEq( STRING( GetModelName() ), GetTorsoModel() ) )
	{
		SetModel( GetTorsoModel() );
		SetHullType( HULL_TINY );
	}
	else if ( !GetModelIndex() )
	{
		SetModel( ZOMBIE_HEV_MODEL );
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
inline int CNPC_Zombie_Hev::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if ( inputInfo.GetDamageType() & DMG_BULLET )
	{
		if ( inputInfo.GetAmmoType() != GetAmmoDef()->Index( "357" ) )
		{
			if ( inputInfo.GetDamageType() & DMG_BUCKSHOT )
				info.ScaleDamage( sk_zombie_hev_buckshot_dmg_scale.GetFloat() );
			else
				info.ScaleDamage( sk_zombie_hev_bullet_dmg_scale.GetFloat() );
		}
		else
		{
			info.ScaleDamage( sk_zombie_hev_357_dmg_scale.GetFloat() );
		}
	}

	if ( inputInfo.GetDamageType() & DMG_CLUB )
	{
		info.ScaleDamage( sk_zombie_hev_blunt_dmg_scale.GetFloat() );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	m_vecLastHitDir = vecDir;

	BaseClass::TraceAttack( info, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
inline float CNPC_Zombie_Hev::GetHitgroupDamageMultiplier( int iHitGroup, const CTakeDamageInfo &info )
{
	if ( iHitGroup == HITGROUP_HEAD )
	{
		// The HEV suit effect (blood_HEV_01), only on head hits.
		UTIL_BloodImpact( info.GetDamagePosition(), m_vecLastHitDir, BLOOD_COLOR_MECH, 50 );
		return 2.5f;
	}

	// Body shots do 5%, and bullets are then halved again in ai_basezombie.cpp.
	return 0.05f;
}

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::Event_Killed( const CTakeDamageInfo &info )
{
	UTIL_Remove( m_flashlightSprite );

	EmitSound( "npc_zombie_hev.Flatline" );

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
inline bool CNPC_Zombie_Hev::HandleInteraction( int interactionType, void *data, CBaseCombatCharacter *sourceEnt )
{
	// Being grabbed by a barnacle turns the flashlight off for good (until the input turns it on).
	if ( interactionType == g_interactionBarnacleVictimGrab )
	{
		m_flashlightStatusNetwork = 0;

		if ( m_flashlightSprite )
		{
			m_flashlightSprite->TurnOff();
		}
	}

	return BaseClass::HandleInteraction( interactionType, data, sourceEnt );
}

//-----------------------------------------------------------------------------
inline void CNPC_Zombie_Hev::IdleSound( void )
{
	EmitSound( "npc_zombie_hev.Idle" );
}

//-----------------------------------------------------------------------------
inline bool CNPC_Zombie_Hev::ShouldPlayIdleSound( void )
{
	return !HasSpawnFlags( SF_NPC_GAG ) && RandomInt( 0, 99 ) == 0;	// 1% chance per AI think
}

//-----------------------------------------------------------------------------
HeadcrabRelease_t CNPC_Zombie_Hev::ShouldReleaseHeadcrab( const CTakeDamageInfo &info, float flDamageThreshold )
{
	return RELEASE_NO;
}

//-----------------------------------------------------------------------------
bool CNPC_Zombie_Hev::CanBecomeLiveTorso( void )
{
	return true;
}

//-----------------------------------------------------------------------------
const char *CNPC_Zombie_Hev::GetLegsModel( void )
{
	return "models/gibs/zombies/zombie_hev/legs.mdl";
}

//-----------------------------------------------------------------------------
const char *CNPC_Zombie_Hev::GetTorsoModel( void )
{
	return "models/zombies/zombie_hev_torso.mdl";
}
