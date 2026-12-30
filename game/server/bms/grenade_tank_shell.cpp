//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shell of the Abrams tank. Flies straight without falling and explodes on touch, also on water.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "particle_parse.h"
#include "te.h"
#include "ipredictionsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern const char *g_pModelNameLaser;

// Shipped: 40 damage within 256 units (skill.cfg)
ConVar sk_detenator_tank_shell_dmg( "sk_detenator_tank_shell_dmg", "20", 0 );
ConVar sk_detenator_tank_shell_radius( "sk_detenator_tank_shell_radius", "256", 0 );

#define TANK_SHELL_MODEL	"models/weapons/w_mp5grenade.mdl"

class CGrenade_TankShell : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_TankShell, CBlackMesaBaseProjectile );

	virtual void	Precache( void );
	virtual unsigned int PhysicsSolidMaskForEntity( void ) const;
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );
};

LINK_ENTITY_TO_CLASS( grenade_tank_shell, CGrenade_TankShell );

void CGrenade_TankShell::SelectModel( void )
{
	SetModel( TANK_SHELL_MODEL );
}

void CGrenade_TankShell::DispatchExplodeSound( void )
{
	EmitSound( "grenade_mortar.Detonate" );
}

void CGrenade_TankShell::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	QAngle angAngles;
	VectorAngles( vecNormal, angAngles );

	DispatchParticleEffect( "grenade_abrams_shell_explode", WorldSpaceCenter(), angAngles );
	// Plays a second time from DispatchExplodeSound()
	EmitSound( "grenade_mortar.Detonate" );
}

void CGrenade_TankShell::DispatchExplodeDecal( trace_t *pTrace )
{
	if ( pTrace->DidHitWorld() )
	{
		UTIL_DecalTrace( pTrace, "Scorch" );
	}
	else
	{
		UTIL_DecalTrace( pTrace, "SmallScorch" );
	}
}

unsigned int CGrenade_TankShell::PhysicsSolidMaskForEntity( void ) const
{
	return BaseClass::PhysicsSolidMaskForEntity() | CONTENTS_WATER;
}

void CGrenade_TankShell::Precache( void )
{
	PrecacheScriptSound( "grenade_mortar.Detonate" );

	PrecacheParticleSystem( "grenade_abrams_shell_explode" );
	PrecacheParticleSystem( "grenade_rpg_trail" );

	PrecacheModel( TANK_SHELL_MODEL );

	BaseClass::Precache();
}

void CGrenade_TankShell::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	m_bShouldAttempNearMiss = true;
	SetGravity( 0.0f );
	SetDamage( sk_detenator_tank_shell_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_tank_shell_radius.GetFloat();
	m_nDamageType = DMG_BLAST;

	CDisablePredictionFiltering disabler;
	DispatchParticleEffect( "grenade_rpg_trail", PATTACH_ABSORIGIN_FOLLOW, this );

	CBroadcastRecipientFilter filter;
	te->BeamFollow( filter, 0.0f, entindex(), modelinfo->GetModelIndex( g_pModelNameLaser ), 0, 0.5f, 1.75f, 0.0f, 0.5f, 200, 200, 200, 64 );

	SetTouch( &CBlackMesaBaseDetonator::ExplodeTouch );
}
