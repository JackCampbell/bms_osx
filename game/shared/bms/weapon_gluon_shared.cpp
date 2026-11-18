//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gluon gun (shared)
//
//=============================================================================//

#include "cbase.h"
#include "weapon_gluon_shared.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"
#include "particle_parse.h"
#include "utlstring.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_weapon_gluon_plr_dmg_per_tick( "sk_weapon_gluon_plr_dmg_per_tick", "15", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_gluon_plr_dmg_tick( "sk_weapon_gluon_plr_dmg_tick", "0.2", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_gluon_plr_spread( "sk_weapon_gluon_plr_spread", "1.5 1.5", FCVAR_NOTIFY | FCVAR_REPLICATED | FCVAR_VECTOR_ANGLES );

int CWeapon_Gluon::GetWeaponID( void ) const
{
	return WEAPON_GLUON;
}

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Gluon, DT_Weapon_Gluon )

acttable_t	CWeapon_Gluon::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_GLUON,                 false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_GLUON,                  false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_GLUON,          false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_GLUON,          false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_GLUON, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_GLUON,                 false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_GLUON,           false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_GLUON,           false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_GLUON,                 false },
};

IMPLEMENT_ACTTABLE( CWeapon_Gluon );

BEGIN_DATADESC( CWeapon_Gluon )
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Gluon, DT_Weapon_Gluon )
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iFiringState ) ),
	SendPropFloat( SENDINFO( m_flStartFireTime ) ),
	SendPropBool( SENDINFO( m_bHitSomething ) ),
	SendPropBool( SENDINFO( m_bIsChargedByRadiation ) ),
#endif
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( weapon_gluon, CWeapon_Gluon );

const Vector &CWeapon_Gluon::GetBulletSpread( WeaponAttackMode_t mode ) const
{
	static Vector vecBulletSpread = sk_weapon_gluon_plr_spread.GetVector();
	return vecBulletSpread;
}

void CWeapon_Gluon::ItemPostFrame( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
	{
		CancelPrimaryAttack();
		return;
	}

	if ( pPlayer->m_afButtonReleased & IN_ATTACK )
	{
		CancelPrimaryAttack();
	}

#ifndef CLIENT_DLL
	SetRadiationChargeState( pPlayer->GetRadiationChargeState() );
#endif

	BaseClass::ItemPostFrame();
}

void CWeapon_Gluon::PrimaryAttack( void )
{
	// TODO: beam startup, charge and damage ticks (retail 2133 bytes)
	BaseClass::PrimaryAttack();
}

void CWeapon_Gluon::Drop( const Vector &vecVelocity )
{
	// TODO: stops the beam effects (retail 883 bytes)
	BaseClass::Drop( vecVelocity );
}

bool CWeapon_Gluon::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	// TODO: stops the beam effects (retail 883 bytes)
	return BaseClass::Holster( pSwitchingTo );
}

void CWeapon_Gluon::PrecacheGluonParticle( const char *pszName )
{
	PrecacheParticleSystem( pszName );
	PrecacheParticleSystem( ( CUtlString( "" ) + pszName + "_thirdperson" ).Get() );
}

void CWeapon_Gluon::PrecacheGluonParticleWithCharge( const char *pszName )
{
	PrecacheParticleSystem( pszName );
	PrecacheParticleSystem( ( CUtlString( "" ) + pszName + "_thirdperson" ).Get() );
	PrecacheParticleSystem( ( CUtlString( "" ) + pszName + "_supercharge" ).Get() );
}

void CWeapon_Gluon::Precache( void )
{
	PrecacheGluonParticleWithCharge( "gluon_beam_burst" );
	PrecacheGluonParticleWithCharge( "gluon_beam_burst_glow" );
	PrecacheGluonParticleWithCharge( "gluon_beam_end" );
	PrecacheGluonParticleWithCharge( "gluon_beam_end_small_particles" );
	PrecacheGluonParticleWithCharge( "gluon_beam_fake_ray" );
	PrecacheGluonParticleWithCharge( "gluon_beam_forward" );
	PrecacheGluonParticleWithCharge( "gluon_beam_magic_flies" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_glow" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_glow_bits" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_sparkle" );
	PrecacheGluonParticleWithCharge( "gluon_beam_startup_warp" );
	PrecacheGluonParticle( "gloun_entburst" );
	PrecacheGluonParticle( "gloun_zap" );
	PrecacheParticleSystem( "gluon_supercharge" );

	PrecacheModel( "models/weapons/w_egon.mdl" );
	PrecacheModel( "models/weapons/w_egon_pickup.mdl" );
	PrecacheModel( "models/weapons/w_egon_pickup_mp.mdl" );

	PrecacheMaterial( "effects/gluon_glow_trail" );
	PrecacheMaterial( "effects/gluon_burn_trail" );

	BaseClass::Precache();
}

void CWeapon_Gluon::CancelPrimaryAttack( void )
{
	if ( m_iFiringState == GLUON_FIRE_OFF )
		return;

	// TODO: stop sounds and effects, reset state (retail 867 bytes)
	m_iFiringState = GLUON_FIRE_OFF;
}

bool CWeapon_Gluon::IsFireState( int iState ) const
{
	return m_iFiringState == iState;
}

bool CWeapon_Gluon::FireGluonBeam( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return false;

#ifndef CLIENT_DLL
	FireGluonBeam_DLL( pPlayer );
#endif
	return true;
}

void CWeapon_Gluon::WeaponPerformGluonTrace( CBlackMesaPlayer *pPlayer, trace_t &tr )
{
	// TODO: retail 576 bytes
}
