//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Acid spit of bullsquids and the gonarch. Explodes on touch, also on water.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basegrenade.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Shipped: gravity 400 units/s2, 4 damage within 96 units (skill.cfg)
ConVar sk_detenator_spit_gravity( "sk_detenator_spit_gravity", "400", FCVAR_NOTIFY );
// No effect. Bullsquids use sk_bullsquid_spit_speed.
ConVar sk_detenator_spit_airspeed( "sk_detenator_spit_airspeed", "1000", FCVAR_NOTIFY );
ConVar sk_detenator_spit_plr_dmg( "sk_detenator_spit_plr_dmg", "4", FCVAR_NOTIFY );
ConVar sk_detenator_spit_plr_dmg_radius( "sk_detenator_spit_plr_dmg_radius", "96", FCVAR_NOTIFY );

const char *s_szSpitModels[] =
{
	"models/spitball_small.mdl",
	"models/spitball_large.mdl",
};

class CGrenade_Spit : public CBlackMesaBaseContactGrenade
{
public:
	DECLARE_CLASS( CGrenade_Spit, CBlackMesaBaseContactGrenade );

	CGrenade_Spit()
	{
		m_bGonarch = false;
	}

	virtual void	Precache( void );
	virtual unsigned int PhysicsSolidMaskForEntity( void ) const;
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );

private:
	bool	m_bGonarch;
};

LINK_ENTITY_TO_CLASS( grenade_spit, CGrenade_Spit );

void CGrenade_Spit::SelectModel( void )
{
	int iModel = RandomInt( 0, 1 );
	SetModel( s_szSpitModels[iModel] );
}

unsigned int CGrenade_Spit::PhysicsSolidMaskForEntity( void ) const
{
	return BaseClass::PhysicsSolidMaskForEntity() | CONTENTS_WATER;
}

void CGrenade_Spit::Precache( void )
{
	PrecacheScriptSound( "grenade_spit.Hit" );

	PrecacheParticleSystem( "grenade_spit" );
	PrecacheParticleSystem( "grenade_spit_player" );
	PrecacheParticleSystem( "grenade_spit_trail" );
	PrecacheParticleSystem( "gonarch_spread" );
	PrecacheParticleSystem( "gonarch_spread_trail" );

	for ( int i = 0; i < ARRAYSIZE( s_szSpitModels ); i++ )
	{
		PrecacheModel( s_szSpitModels[i] );
	}

	BaseClass::Precache();
}

void CGrenade_Spit::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetGravity( UTIL_ScaleForGravity( sk_detenator_spit_gravity.GetFloat() ) );
	SetDamage( sk_detenator_spit_plr_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_spit_plr_dmg_radius.GetFloat();
	m_nDamageType = DMG_ACID;

	// Only the effects differ. Trap: crashes without a thrower.
	if ( FStrEq( pThrower->GetClassname(), "npc_gonarch" ) )
	{
		m_bGonarch = true;
	}

	DispatchParticleEffect( m_bGonarch ? "gonarch_spread_trail" : "grenade_spit_trail", PATTACH_ABSORIGIN_FOLLOW, this );
}

void CGrenade_Spit::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	QAngle angAngles;
	VectorAngles( vecNormal, angAngles );

	DispatchParticleEffect( m_bGonarch ? "gonarch_spread" : "grenade_spit", GetAbsOrigin(), angAngles );
}

void CGrenade_Spit::DispatchExplodeDecal( trace_t *pTrace )
{
	if ( !m_bGonarch )
	{
		UTIL_DecalTrace( pTrace, "Spit" );
	}
}

void CGrenade_Spit::DispatchExplodeSound( void )
{
	EmitSound( "grenade_spit.Hit" );
}
