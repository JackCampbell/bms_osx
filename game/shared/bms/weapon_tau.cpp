//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tau cannon
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Tau C_Weapon_Tau
#endif

ConVar sk_weapon_tau_overcharge_bais( "sk_weapon_tau_overcharge_bais", "0.9", FCVAR_NOTIFY | FCVAR_REPLICATED, "", true, 0.01f, true, 0.99999f );
ConVar sk_weapon_tau_overcharge_damage( "sk_weapon_tau_overcharge_damage", "75", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_overcharge_radius( "sk_weapon_tau_overcharge_radius", "200", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_undercharged_dmg( "sk_weapon_tau_beam_undercharged_dmg", "20", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_charged_dmg( "sk_weapon_tau_beam_charged_dmg", "120", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_dmg_radius( "sk_weapon_tau_beam_dmg_radius", "64", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_penetration_bias( "sk_weapon_tau_beam_penetration_bias", "0.9", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_penetration_depth( "sk_weapon_tau_beam_penetration_depth", "48", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_charge_max_velocity( "sk_weapon_tau_charge_max_velocity", "500", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_primary_attack_delay( "sk_weapon_tau_primary_attack_delay", "0.3", FCVAR_NOTIFY | FCVAR_REPLICATED | FCVAR_CHEAT );
ConVar sk_weapon_tau_full_charge_required_ammo( "sk_weapon_tau_full_charge_required_ammo", "12.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_full_charge_time( "sk_weapon_tau_full_charge_time", "1.5", FCVAR_NOTIFY | FCVAR_REPLICATED, "", true, 0.1f, true, 10.0f );
ConVar sk_weapon_tau_min_charge_time( "sk_weapon_tau_min_charge_time", "0.3", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_overcharge_time( "sk_weapon_tau_overcharge_time", "7.5", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_max_coil_speed( "sk_weapon_tau_max_coil_speed", "1200", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_idle_spin_speed( "sk_weapon_tau_idle_spin_speed", "1700", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_spread_min( "sk_weapon_tau_beam_spread_min", "32", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_spread_max( "sk_weapon_tau_beam_spread_max", "128", FCVAR_NOTIFY | FCVAR_REPLICATED );

class CWeapon_Tau : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Tau, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Tau()
	{
		m_bChargeComplete = false;
		m_flChargeStartTime = 0;
	}

	~CWeapon_Tau()
	{
		m_flChargeStartTime = gpGlobals->curtime;
		m_bChargeComplete = false;

		StopWeaponSound( SPECIAL1 );
		StopWeaponSound( SPECIAL2 );
		StopWeaponSound( RELOAD );
	}

	virtual void	Precache( void )
	{
		PrecacheParticleSystem( "tau_fire" );
		PrecacheParticleSystem( "tau_charge" );
		PrecacheParticleSystem( "tau_charge_fire" );
		PrecacheParticleSystem( "tau_charge_explode" );
		PrecacheParticleSystem( "electrical_zap" );
		PrecacheParticleSystem( "tau_beam_glow" );
		PrecacheParticleSystem( "tau_beam" );
		PrecacheParticleSystem( "tau_beam_view" );
		PrecacheParticleSystem( "tau_wave" );
		BaseClass::Precache();
	}

	virtual int		GetWeaponID( void ) const;

	virtual void	OnSprintEntered( void )
	{
		if ( GetActivity() == ACT_GAUSS_SPINCYCLE || GetActivity() == ACT_GAUSS_SPINCYCLE_NOAMMO )
			return;

		BaseClass::OnSprintEntered();
	}

	virtual void	OnSprintLeaved( void )
	{
		if ( GetActivity() == ACT_GAUSS_SPINCYCLE || GetActivity() == ACT_GAUSS_SPINCYCLE_NOAMMO )
			return;

		BaseClass::OnSprintLeaved();
	}

	virtual bool	ShouldPlaySprintAnim( void ) const
	{
		if ( GetActivity() == ACT_GAUSS_SPINCYCLE || GetActivity() == ACT_GAUSS_SPINCYCLE_NOAMMO )
			return false;

		return BaseClass::ShouldPlaySprintAnim();
	}

	virtual bool	Deploy( void )
	{
		return BaseClass::Deploy();
	}

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		return BaseClass::Holster( pSwitchingTo );
	}

	virtual void	PrimaryAttack( void )
	{
		BaseClass::PrimaryAttack();
	}

	virtual void	ItemPostFrame( void )
	{
		BaseClass::ItemPostFrame();
	}

private:
	CNetworkVar( float, m_flChargeStartTime );
	CNetworkVar( bool, m_bChargeComplete );
	CNetworkVar( float, m_flIntialCharge );
};

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Tau, DT_Weapon_Tau )

acttable_t	CWeapon_Tau::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_TAU,                   false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_TAU,                    false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_TAU,            false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_TAU,            false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_TAU,   false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_TAU,                   false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_TAU,             false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_TAU,             false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_TAU,                   false },
};

IMPLEMENT_ACTTABLE( CWeapon_Tau );

BEGIN_DATADESC( CWeapon_Tau )
	DEFINE_FIELD( m_flChargeStartTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_bChargeComplete, FIELD_BOOLEAN ),
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Tau, DT_Weapon_Tau )
#ifdef CLIENT_DLL
	RecvPropFloat( RECVINFO( m_flChargeStartTime ) ),
	RecvPropBool( RECVINFO( m_bChargeComplete ) ),
	RecvPropFloat( RECVINFO( m_flIntialCharge ) ),
#else
	SendPropFloat( SENDINFO( m_flChargeStartTime ), 0, SPROP_NOSCALE ),
	SendPropBool( SENDINFO( m_bChargeComplete ) ),
	SendPropFloat( SENDINFO( m_flIntialCharge ), 0, SPROP_NOSCALE, 0.0f, 1.0f ),
#endif
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( weapon_tau, CWeapon_Tau );

int CWeapon_Tau::GetWeaponID( void ) const
{
	return WEAPON_TAU;
}
