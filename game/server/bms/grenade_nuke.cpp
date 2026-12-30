//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Unused nuke rocket. weapon_rpg precaches it but nothing launches it. It flies straight, and its
//			explosion deals damage again every 0.1 s for 4 seconds.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "Sprite.h"
#include "particle_parse.h"
#include "ipredictionsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_detenator_nuke_health( "sk_detenator_nuke_health", "1", FCVAR_NOTIFY );
ConVar sk_detenator_nuke_track_acceleration( "sk_detenator_nuke_track_acceleration", "100", FCVAR_NOTIFY );
// How hard it turns: 0 = never
ConVar sk_detenator_nuke_track_drag( "sk_detenator_nuke_track_drag", "0", FCVAR_NOTIFY );
ConVar sk_detenator_nuke_max_speed( "sk_detenator_nuke_max_speed", "800", FCVAR_NOTIFY );
ConVar sk_detenator_nuke_intial_speed( "sk_detenator_nuke_intial_speed", "100", FCVAR_NOTIFY );
ConVar sk_detenator_nuke_lifetime( "sk_detenator_nuke_lifetime", "4", FCVAR_NOTIFY );
// Per pulse, not in total
ConVar sk_detenator_nuke_dmg( "sk_detenator_nuke_dmg", "10", FCVAR_NOTIFY );
ConVar sk_detenator_nuke_dmg_radius( "sk_detenator_nuke_dmg_radius", "1024", FCVAR_NOTIFY );
ConVar sk_detenator_nuke_sprite_radius( "sk_detenator_nuke_sprite_radius", "60", FCVAR_NOTIFY );

#define NUKE_MODEL		"models/weapons/w_rpg_projectile.mdl"
#define NUKE_GLOW		"sprites/light_glow02_add_noz.vmt"

class CGrenade_Nuke : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_Nuke, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	CGrenade_Nuke()
	{
		m_flNukeStart = 0.0f;
		m_bIsNukingGrowing = false;
	}

	virtual void	Precache( void );
	virtual void	UpdateOnRemove( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	Explode( trace_t *pTrace );

	void			NukeDetonateThink( void );

private:
	float			m_flNukeStart;
	bool			m_bIsNukingGrowing;
	CHandle< CSprite > m_pNukeGlow;
};

LINK_ENTITY_TO_CLASS( grenade_nuke, CGrenade_Nuke );

BEGIN_DATADESC( CGrenade_Nuke )
	DEFINE_FIELD( m_flNukeStart, FIELD_TIME ),
	DEFINE_FIELD( m_bIsNukingGrowing, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_pNukeGlow, FIELD_EHANDLE ),
	DEFINE_FUNCTION( NukeDetonateThink ),
END_DATADESC()

void CGrenade_Nuke::SelectModel( void )
{
	SetModel( NUKE_MODEL );
}

void CGrenade_Nuke::NukeDetonateThink( void )
{
	float flProgress = clamp( ( gpGlobals->curtime - m_flNukeStart ) / sk_detenator_nuke_lifetime.GetFloat(), 0.0f, 1.0f );
	if ( flProgress >= 1.0f )
	{
		SetThink( &CBaseEntity::SUB_Remove );
		SetNextThink( gpGlobals->curtime + 0.1f );
		return;
	}

	if ( flProgress >= 0.5f )
	{
		if ( m_bIsNukingGrowing )
		{
			if ( m_pNukeGlow )
			{
				m_pNukeGlow->SetScale( 0.0f, sk_detenator_nuke_lifetime.GetFloat() * 0.5f );
			}
			m_bIsNukingGrowing = false;
		}
	}
	else if ( !m_bIsNukingGrowing )
	{
		if ( m_pNukeGlow )
		{
			m_pNukeGlow->SetScale( sk_detenator_nuke_sprite_radius.GetFloat(), sk_detenator_nuke_lifetime.GetFloat() * 0.5f );
		}
		m_bIsNukingGrowing = true;
	}

	// The radius grows from 0 to full at half time, then shrinks back to 0
	float flFactor = ( 1.0f - cos( flProgress * M_PI * 2.0 ) ) * 0.5f;
	float flRadius = flFactor * m_flDamageRadius;

	Vector vecReported = GetThrower() ? GetThrower()->GetAbsOrigin() : GetAbsOrigin();

	CTakeDamageInfo info( this, GetThrower(), vec3_origin, GetAbsOrigin(), GetDamage(), GetDamageType(), 0, &vecReported );
	RadiusDamage( info, GetAbsOrigin(), flRadius, CLASS_NONE, NULL );

	SetNextThink( gpGlobals->curtime + 0.1f );

	UTIL_ScreenShake( GetAbsOrigin(), 45.0f, 60.0f, 0.1f, flRadius * 1.5f, SHAKE_START );
}

void CGrenade_Nuke::Explode( trace_t *pTrace )
{
	// Pull out of the wall a bit
	if ( pTrace->fraction != 1.0 )
	{
		SetAbsOrigin( pTrace->endpos + ( pTrace->plane.normal * 0.6 ) );
	}

	SetModelName( NULL_STRING );//invisible
	AddSolidFlags( FSOLID_NOT_SOLID );

	m_takedamage = DAMAGE_NO;
	m_iHealth = 0;

	SetTouch( NULL );
	SetSolid( SOLID_NONE );
	AddEffects( EF_NODRAW );
	SetAbsVelocity( vec3_origin );

	m_flNukeStart = gpGlobals->curtime;

	SetTouch( NULL );
	SetThink( &CGrenade_Nuke::NukeDetonateThink );
	SetNextThink( gpGlobals->curtime + 0.1f );

	m_pNukeGlow = CSprite::SpriteCreate( NUKE_GLOW, GetLocalOrigin(), false );
	if ( m_pNukeGlow )
	{
		m_pNukeGlow->FollowEntity( this );
		m_pNukeGlow->SetTransparency( kRenderWorldGlow, 255, 255, 255, 255, kRenderFxNoDissipation );
		m_pNukeGlow->SetScale( 0.1f );
		m_pNukeGlow->SetGlowProxySize( 4.0f );
	}
}

void CGrenade_Nuke::Precache( void )
{
	PrecacheScriptSound( "grenade_rpg.TrailLoop" );
	PrecacheParticleSystem( "grenade_rpg_trail" );
	PrecacheModel( NUKE_MODEL );
	PrecacheModel( NUKE_GLOW );

	BaseClass::Precache();
}

void CGrenade_Nuke::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetDamage( sk_detenator_nuke_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_nuke_dmg_radius.GetFloat();
	m_flTrackAcceleration = sk_detenator_nuke_track_acceleration.GetFloat();
	m_flTrackDrag = sk_detenator_nuke_track_drag.GetFloat();
	m_flTrackMaxSpeed = sk_detenator_nuke_max_speed.GetFloat();
	m_nDamageType = DMG_BLAST;

	EmitSound( "grenade_rpg.TrailLoop" );

	SetThink( &CBlackMesaBaseDetonator::DetonateTrackThink );
	SetTouch( &CBlackMesaBaseDetonator::ExplodeTouch );

	CDisablePredictionFiltering disabler;
	DispatchParticleEffect( "grenade_rpg_trail", PATTACH_POINT_FOLLOW, this, LookupAttachment( "rocket" ) );

	int iHealth = clamp( sk_detenator_nuke_health.GetInt(), 0, 100 );
	if ( iHealth > 0 )
	{
		m_takedamage = DAMAGE_YES;
		m_iHealth = iHealth;
	}
}

void CGrenade_Nuke::UpdateOnRemove( void )
{
	if ( m_pNukeGlow )
	{
		UTIL_Remove( m_pNukeGlow );
		m_pNukeGlow = NULL;
	}

	StopSound( "grenade_rpg.TrailLoop" );

	BaseClass::UpdateOnRemove();
}
