//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Rocket of the Apache. It does not follow its target: it curves onto the direction the target had at
//			launch and keeps to it. It can be shot down.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "ai_basenpc.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// None of these are in skill.cfg, so the defaults are what the game uses: 1 health, 30 damage within 75 units.
// track_max_distance and intial_speed do nothing. The launch speed is sk_apache_rpg_speed (shipped: 500).
ConVar sk_detenator_apache_rpg_health( "sk_detenator_apache_rpg_health", "1", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_track_max_distance( "sk_detenator_apache_rpg_track_max_distance", "4048", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_track_acceleration( "sk_detenator_apache_rpg_track_acceleration", "400", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_track_drag( "sk_detenator_apache_rpg_track_drag", "0.8", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_max_speed( "sk_detenator_apache_rpg_max_speed", "2000", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_intial_speed( "sk_detenator_apache_rpg_intial_speed", "250", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_npc_dmg( "sk_detenator_apache_rpg_npc_dmg", "30", FCVAR_NOTIFY );
ConVar sk_detenator_apache_rpg_npc_dmg_radius( "sk_detenator_apache_rpg_npc_dmg_radius", "75", FCVAR_NOTIFY );

#define APACHE_RPG_MODEL	"models/weapons/w_rpg_projectile.mdl"

class CGrenade_ApacheRPG : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_ApacheRPG, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual void	UpdateOnRemove( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual CBaseEntity *FindPotentialTarget( void ) const;
	virtual void	CalculateTrackTargetPosition( Vector &vecTarget );

private:
	Vector			m_vecLastKnownTargetPosition;
};

LINK_ENTITY_TO_CLASS( grenade_apache_rpg, CGrenade_ApacheRPG );

BEGIN_DATADESC( CGrenade_ApacheRPG )
	DEFINE_FIELD( m_vecLastKnownTargetPosition, FIELD_VECTOR ),
END_DATADESC()

void CGrenade_ApacheRPG::SelectModel( void )
{
	SetModel( APACHE_RPG_MODEL );
}

void CGrenade_ApacheRPG::CalculateTrackTargetPosition( Vector &vecTarget )
{
	vecTarget = m_vecLastKnownTargetPosition;
}

CBaseEntity *CGrenade_ApacheRPG::FindPotentialTarget( void ) const
{
	if ( !GetOwnerEntity() )
		return UTIL_GetLocalPlayer();

	CAI_BaseNPC *pOwner = dynamic_cast< CAI_BaseNPC * >( GetOwnerEntity() );
	if ( pOwner )
	{
		CBaseEntity *pTarget = pOwner->GetTarget();
		if ( !pTarget )
			pTarget = pOwner->GetEnemy();
		if ( pTarget )
			return pTarget;
	}

	return UTIL_GetLocalPlayer();
}

void CGrenade_ApacheRPG::Precache( void )
{
	PrecacheScriptSound( "grenade_rpg.TrailLoop" );
	PrecacheParticleSystem( "grenade_apache_rpg_trail" );
	PrecacheModel( APACHE_RPG_MODEL );

	BaseClass::Precache();
}

void CGrenade_ApacheRPG::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetDamage( sk_detenator_apache_rpg_npc_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_apache_rpg_npc_dmg_radius.GetFloat();
	m_flTrackAcceleration = sk_detenator_apache_rpg_track_acceleration.GetFloat();
	m_flTrackDrag = sk_detenator_apache_rpg_track_drag.GetFloat();
	m_flTrackMaxSpeed = sk_detenator_apache_rpg_max_speed.GetFloat();
	m_nDamageType = DMG_BLAST;

	SetThink( &CBlackMesaBaseDetonator::DetonateTrackThink );
	SetTouch( &CBlackMesaBaseDetonator::ExplodeTouch );

	// Health 0 makes it impossible to shoot down
	int iHealth = clamp( sk_detenator_apache_rpg_health.GetInt(), 0, 100 );
	if ( iHealth > 0 )
	{
		m_takedamage = DAMAGE_YES;
		m_iHealth = iHealth;
	}

	DispatchParticleEffect( "grenade_apache_rpg_trail", PATTACH_ABSORIGIN_FOLLOW, this );
	EmitSound( "grenade_rpg.TrailLoop" );

	Vector vecDir;
	if ( FindPotentialTarget() )
	{
		vecDir = FindPotentialTarget()->GetAbsOrigin() - GetAbsOrigin();
		VectorNormalize( vecDir );
	}
	else
	{
#ifdef _MSC_VER
		Vector vecForward;
		CBaseEntity *pAimer = pThrower ? static_cast< CBaseEntity * >( pThrower ) : this;
		AngleVectors( pAimer->GetAbsAngles(), &vecForward );
		vecDir.z = vecForward.z;
		vecDir.y = vecForward.y;
		vecDir.x = vecForward.x;
#else
		Vector vecDir;
		CBaseEntity *pAimer = pThrower ? static_cast< CBaseEntity * >( pThrower ) : this;
		AngleVectors( pAimer->GetAbsAngles(), &vecDir );
#endif
	}

	// Not the target's position but a point far behind it, set once
	m_vecLastKnownTargetPosition = GetAbsOrigin() + vecDir * 65536.0f;
}

void CGrenade_ApacheRPG::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_pfnThink != static_cast< BASEPTR >( &CBlackMesaBaseDetonator::DetonateTrackThink ) )
		return;

	if ( !m_vecLastKnownTargetPosition.IsValid() || m_vecLastKnownTargetPosition.IsZero() )
	{
		Vector vecForward;
		AngleVectors( GetAbsAngles(), &vecForward );
		m_vecLastKnownTargetPosition = GetAbsOrigin() + 65536.0f * vecForward;
	}

	DispatchParticleEffect( "grenade_apache_rpg_trail", PATTACH_ABSORIGIN_FOLLOW, this );
	EmitSound( "grenade_rpg.TrailLoop" );
}

void CGrenade_ApacheRPG::UpdateOnRemove( void )
{
	StopSound( "grenade_rpg.TrailLoop" );

	BaseClass::UpdateOnRemove();
}
