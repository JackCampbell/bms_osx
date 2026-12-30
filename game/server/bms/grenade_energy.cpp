//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Homing energy balls of npc_alien_controller, npc_xontroller and the Nihilanth. There is a normal and
//			a large kind. The target comes from the input SetTarget; without one they fly straight.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// No effect, nothing reads it
ConVar sk_detenator_energy_track_max_distance( "sk_detenator_energy_track_max_distance", "1024", FCVAR_NOTIFY );
// Shipped: acceleration 650, 3 damage within 128 units, commit radius 400 (skill.cfg)
ConVar sk_detenator_energy_track_acceleration( "sk_detenator_energy_track_acceleration", "3500", FCVAR_NOTIFY );
ConVar sk_detenator_energy_track_drag( "sk_detenator_energy_track_drag", "0.2", FCVAR_NOTIFY );
ConVar sk_detenator_energy_max_speed( "sk_detenator_energy_max_speed", "3200", FCVAR_NOTIFY );
ConVar sk_detenator_energy_plr_dmg( "sk_detenator_energy_plr_dmg", "10", FCVAR_NOTIFY );
ConVar sk_detenator_energy_plr_dmg_radius( "sk_detenator_energy_plr_dmg_radius", "50", FCVAR_NOTIFY );
// Within this distance of the target it stops steering, which is what lets you sidestep it
ConVar sk_detenator_energy_plr_commit_radius( "sk_detenator_energy_plr_commit_radius", "0", FCVAR_NOTIFY );

#define ENERGY_BALL_MODEL	"models/effects/combineball.mdl"

class CGrenade_Energy : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_Energy, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual void	UpdateOnRemove( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );
	virtual CBaseEntity *FindPotentialTarget( void ) const;
	virtual bool	ShouldMakeDangerSoundThink( void ) const;
	virtual void	EnergyTouch( CBaseEntity *pOther );

	virtual CBaseEntity *GetTarget( void );
	void			DetonateTrackThinkNIHI( void );
	void			InputSetTarget( inputdata_t &inputdata );
	inline void		InitAssociatedEffects( void );

private:
	EHANDLE			m_hTarget;
	Vector			m_vecUnused;
	float			m_fTimeToActivateNihiBallz;
	Vector			m_vecVelocityWhenActive;
	Vector			m_angularVelocityWhenActive;
	CBaseCombatCharacter *m_pOwnerDelayed;
};

LINK_ENTITY_TO_CLASS( projectile_electric_ball, CGrenade_Energy );
LINK_ENTITY_TO_CLASS( projectile_electric_ball_large, CGrenade_Energy );

BEGIN_DATADESC( CGrenade_Energy )
	DEFINE_FIELD( m_fTimeToActivateNihiBallz, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecVelocityWhenActive, FIELD_VECTOR ),
	DEFINE_FIELD( m_angularVelocityWhenActive, FIELD_VECTOR ),
	DEFINE_FIELD( m_pOwnerDelayed, FIELD_CLASSPTR ),
	DEFINE_FUNCTION( DetonateTrackThinkNIHI ),
	DEFINE_FUNCTION( EnergyTouch ),
	DEFINE_INPUTFUNC( FIELD_EHANDLE, "SetTarget", InputSetTarget ),
END_DATADESC()

void CGrenade_Energy::SelectModel( void )
{
	SetModel( ENERGY_BALL_MODEL );
}

bool CGrenade_Energy::ShouldMakeDangerSoundThink( void ) const
{
	return false;
}

CBaseEntity *CGrenade_Energy::FindPotentialTarget( void ) const
{
	return m_hTarget.Get();
}

CBaseEntity *CGrenade_Energy::GetTarget( void )
{
	return m_hTarget.Get();
}

void CGrenade_Energy::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
}

inline void CGrenade_Energy::InputSetTarget( inputdata_t &inputdata )
{
	m_hTarget = inputdata.value.Entity();
}

inline void CGrenade_Energy::DispatchExplodeSound( void )
{
	EmitSound( "npc_sounds_alien_controller.Grenade.Detonate" );
}

inline void CGrenade_Energy::DispatchExplodeDecal( trace_t *pTrace )
{
	UTIL_DecalTrace( pTrace, "RedGlowFade" );
}

inline void CGrenade_Energy::EnergyTouch( CBaseEntity *pOther )
{
	if ( pOther == GetThrower() )
		return;

	if ( !pOther->IsSolid() || pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE ||
		pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_NIHILANTH )
		return;

	const trace_t *pTrace = &CBaseEntity::GetTouchTrace();
	if ( pTrace->surface.flags & SURF_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	trace_t tr;
	memcpy( &tr, pTrace, sizeof( trace_t ) );
	Explode( &tr );
}

inline void CGrenade_Energy::Precache( void )
{
	PrecacheParticleSystem( "grenade_energy_trail" );
	PrecacheParticleSystem( "grenade_energy_trail_large" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Grenade.Detonate" );
	PrecacheScriptSound( "npc_sounds_alien_controller.Grenade.Loop" );
	PrecacheModel( ENERGY_BALL_MODEL );

	BaseClass::Precache();
}

inline void CGrenade_Energy::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	ConVarRef sk_nihi_ballz2_activation_delay( "sk_nihi_ballz2_activation_delay" );

	// Waits before it starts to move. No NPC launches this kind.
	if ( GetDetenatorID() == DETENATOR_ELECTRIC_BALL_2 )
	{
		DevMsg( "CGrenade_Energy::Init  NIHI BALL Init >> Holding \n" );
		m_fTimeToActivateNihiBallz = gpGlobals->curtime + sk_nihi_ballz2_activation_delay.GetFloat();
		m_vecVelocityWhenActive = vecVelocity;
		m_angularVelocityWhenActive = vecAngVelocity;
		m_pOwnerDelayed = pThrower;
		SetThink( &CGrenade_Energy::DetonateTrackThinkNIHI );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
	else
	{
		BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );
		SetThink( &CBlackMesaBaseDetonator::DetonateTrackThink );
	}

	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );

	if ( GetDetenatorID() == DETENATOR_ELECTRIC_BALL_LARGE || GetDetenatorID() == DETENATOR_ELECTRIC_BALL_LARGE_2 )
	{
		// Large ball, shipped: 12 damage within 256 units, a quarter of the top speed but turns much harder.
		// CNPC_Nihilanth lowers the turning to 0.4 after launch.
		SetDamage( sk_detenator_energy_plr_dmg.GetFloat() * 4.0f );
		m_flDamageRadius = sk_detenator_energy_plr_dmg_radius.GetFloat() * 2.0f;
		m_flTrackAcceleration = sk_detenator_energy_track_acceleration.GetFloat() * 0.5f;
		m_flTrackDrag = 0.9375f;
		m_flTrackMaxSpeed = sk_detenator_energy_max_speed.GetFloat() * 0.25f;
		m_flTrackMinDistance = sk_detenator_energy_plr_commit_radius.GetFloat();
	}
	else
	{
		SetDamage( sk_detenator_energy_plr_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_energy_plr_dmg_radius.GetFloat();
		m_flTrackAcceleration = sk_detenator_energy_track_acceleration.GetFloat();
		m_flTrackDrag = sk_detenator_energy_track_drag.GetFloat();
		m_flTrackMaxSpeed = sk_detenator_energy_max_speed.GetFloat();
		m_flTrackMinDistance = sk_detenator_energy_plr_commit_radius.GetFloat();
	}

	m_flAIWarnRadius = 0.0f;
	m_flAIWarnTime = 0.0f;
	SetTouch( &CGrenade_Energy::EnergyTouch );
	m_nDamageType = DMG_SHOCK;
	SetRenderMode( kRenderEnvironmental );

	InitAssociatedEffects();
}

inline void CGrenade_Energy::DetonateTrackThinkNIHI( void )
{
	if ( gpGlobals->curtime > m_fTimeToActivateNihiBallz )
	{
		CBaseCombatCharacter *pOwner = m_pOwnerDelayed;
		DevMsg( "CGrenade_Energy::Init  NIHI BALL DELAYED INIT_Movement \n" );
		BaseClass::Init( m_vecVelocityWhenActive, m_angularVelocityWhenActive, pOwner );
#line 207
		AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
		SetThink( &CBlackMesaBaseDetonator::DetonateTrackThink );
	}

	SetNextThink( gpGlobals->curtime + 0.1f );
}

inline void CGrenade_Energy::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_pfnThink == static_cast< BASEPTR >( &CBlackMesaBaseDetonator::DetonateTrackThink ) )
	{
		InitAssociatedEffects();
	}
}

inline void CGrenade_Energy::InitAssociatedEffects( void )
{
#ifdef _MSC_VER
	if ( GetDetenatorID() == DETENATOR_ELECTRIC_BALL_LARGE || GetDetenatorID() == DETENATOR_ELECTRIC_BALL_LARGE_2 )
	{
		DispatchParticleEffect( "grenade_energy_trail_large", PATTACH_ABSORIGIN_FOLLOW, this );
	}
	else
	{
		DispatchParticleEffect( "grenade_energy_trail", PATTACH_ABSORIGIN_FOLLOW, this );
	}
#else
	switch ( GetDetenatorID() )
	{
	case DETENATOR_ELECTRIC_BALL_LARGE:
		DispatchParticleEffect( "grenade_energy_trail_large", PATTACH_ABSORIGIN_FOLLOW, this );
		break;
	case DETENATOR_ELECTRIC_BALL_LARGE_2:
		DispatchParticleEffect( "grenade_energy_trail_large", PATTACH_ABSORIGIN_FOLLOW, this );
		break;
	default:
		DispatchParticleEffect( "grenade_energy_trail", PATTACH_ABSORIGIN_FOLLOW, this );
		break;
	}
#endif

	EmitSound( "npc_sounds_alien_controller.Grenade.Loop" );
}

inline void CGrenade_Energy::UpdateOnRemove( void )
{
	StopSound( "npc_sounds_alien_controller.Grenade.Loop" );

	BaseClass::UpdateOnRemove();
}
