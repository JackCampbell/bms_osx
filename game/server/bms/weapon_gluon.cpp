//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gluon gun (server)
//
//=============================================================================//

#include "cbase.h"
#include "weapon_gluon_shared.h"
#include "bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_weapon_gluon_plr_ammo_per_tick( "sk_weapon_gluon_plr_ammo_per_tick", "2", FCVAR_NOTIFY );
ConVar sk_weapon_gluon_plr_ammo_tick( "sk_weapon_gluon_plr_ammo_tick", "0.2", FCVAR_NOTIFY );
ConVar sk_weapon_gluon_dmg_scale( "sk_weapon_gluon_dmg_scale", "1.0", FCVAR_NOTIFY );

void CWeapon_Gluon::Delete( void )
{
	CancelPrimaryAttack();

	BaseClass::Delete();
}

void CWeapon_Gluon::SecondaryAttack( void )
{
	SendWeaponAnim( ACT_VM_FIDGET );
	SetNextSecondaryAttack( gpGlobals->curtime + SequenceDuration(), false );
}

CWeapon_Gluon::CWeapon_Gluon()
{
	m_iFiringState = GLUON_FIRE_OFF;
	m_flStartFireTime = 0.0f;
	m_bHitSomething = false;
	m_bIsChargedByRadiation = false;
	m_flNextDamageTime = 0.0f;
	m_flNextAmmoTake = 0.0f;
	m_flAmmoTakeAccum = 0.0f;
}

void CWeapon_Gluon::SetRadiationChargeState( bool bCharged )
{
	if ( m_bIsChargedByRadiation != bCharged )
	{
		m_bIsChargedByRadiation = bCharged;
	}
}

void CWeapon_Gluon::ResetGluonAmmo( void )
{
	m_flNextAmmoTake = 0.0f;
	m_flAmmoTakeAccum = 0.0f;
	m_bHitSomething = false;
}

void CWeapon_Gluon::TakeGluonAmmo( void )
{
	// TODO: retail 376 bytes
}

void CWeapon_Gluon::CancelPrimaryAttack_DLL( void )
{
	// TODO: retail 220 bytes
}

void CWeapon_Gluon::UpdateAmmoTake( void )
{
	// TODO: retail 376 bytes
}

void CWeapon_Gluon::PerformBeamDamage( trace_t &tr, float flDamage )
{
	// TODO: retail 1422 bytes
}

void CWeapon_Gluon::FireGluonBeam_DLL( CBlackMesaPlayer *pPlayer )
{
	// TODO: retail 594 bytes
}

void CWeapon_Gluon::WeaponPerformGluonTrace_DLL( Vector &vecStart, Vector &vecEnd, Vector &vecDir )
{
}
