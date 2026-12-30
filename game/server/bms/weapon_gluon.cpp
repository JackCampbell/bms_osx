//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gluon gun, server side: damage and ammo use of the beam
//
//=============================================================================//

#include "cbase.h"
#include "weapon_gluon_shared.h"
#include "bms_player.h"
#include "ilagcompensationmanager.h"
#include "soundent.h"
#include "gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// 2 ammo every 0.2 seconds = 10 per second. Not in skill.cfg, so these defaults are what the game uses.
ConVar sk_weapon_gluon_plr_ammo_per_tick( "sk_weapon_gluon_plr_ammo_per_tick", "2", FCVAR_NOTIFY );
ConVar sk_weapon_gluon_plr_ammo_tick( "sk_weapon_gluon_plr_ammo_tick", "0.2", FCVAR_NOTIFY );
extern ConVar sk_weapon_gluon_plr_dmg_per_tick;
extern ConVar sk_weapon_gluon_plr_dmg_tick;

// Never read. Change sk_weapon_gluon_plr_dmg_per_tick instead.
ConVar sk_weapon_gluon_dmg_scale( "sk_weapon_gluon_dmg_scale", "1.0", FCVAR_NOTIFY );

void CWeapon_Gluon::Delete( void )
{
	CancelPrimaryAttack();

	BaseClass::Delete();
}

// Attack 2 only plays the fidget animation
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
	m_iAmmoUsed = 0;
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
	m_iAmmoUsed = 0;
	m_bHitSomething = false;
}

void CWeapon_Gluon::TakeGluonAmmo( void )
{
	if ( !UpdateAmmoTake() )
	{
		CancelPrimaryAttack();
	}
}

void CWeapon_Gluon::CancelPrimaryAttack_DLL( void )
{
	if ( GetOwner() )
	{
		IGameEvent *event = gameeventmanager->CreateEvent( "weapon_gluon_fired" );
		if ( event )
		{
			event->SetInt( "owner", GetOwner()->entindex() );
			event->SetFloat( "ammo_used", m_iAmmoUsed );
			gameeventmanager->FireEvent( event );
		}
	}

	m_flNextAmmoTake = 0.0f;
	m_iAmmoUsed = 0;
}

bool CWeapon_Gluon::UpdateAmmoTake( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return false;

	if ( gpGlobals->curtime >= m_flNextAmmoTake )
	{
		int iAmmoBefore = pPlayer->GetAmmoCount( GetPrimaryAmmoType() );
		pPlayer->RemoveAmmo( sk_weapon_gluon_plr_ammo_per_tick.GetInt(), GetPrimaryAmmoType() );
		int iAmmoUsed = iAmmoBefore - pPlayer->GetAmmoCount( GetPrimaryAmmoType() );
#ifdef _MSC_VER
		if ( iAmmoUsed < 0 )
			iAmmoUsed = 0;
		m_iAmmoUsed += iAmmoUsed;
#else
		m_iAmmoUsed += MAX( iAmmoUsed, 0 );
#endif
#line 100
		m_flNextAmmoTake = gpGlobals->curtime + sk_weapon_gluon_plr_ammo_tick.GetFloat();
	}

	return HasPrimaryAmmo();
}

void CWeapon_Gluon::PerformBeamDamage( trace_t &tr, float flDamageScale )
{
	m_bHitSomething = false;

	if ( tr.fraction == 1.0f )
		return;

	if ( !tr.m_pEnt )
		return;

	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return;

	pPlayer->m_PainSoundTimer.Invalidate();

	if ( tr.m_pEnt->BloodColor() != DONT_BLEED )
	{
		WeaponSound( SPECIAL3 );
	}

	ClearMultiDamage();

	Vector vecDir = tr.endpos - tr.startpos;
	VectorNormalize( vecDir );

	CTakeDamageInfo info( this, pPlayer, sk_weapon_gluon_plr_dmg_per_tick.GetFloat() * flDamageScale, DMG_ENERGYBEAM | DMG_ALWAYSGIB | DMG_SONIC );
	// 3 marks gluon damage: a death by it sets bit 2 in m_nDeathFlags, and the breakable prop with the
	// fGluonDmgMultiplier keyvalue in props.cpp scales it
	info.SetDamageCustom( 3 );
	CalculateMeleeDamageForce( &info, vecDir, tr.endpos );
	tr.m_pEnt->DispatchTraceAttack( info, vecDir, &tr );
	ApplyMultiDamage();

	// Splash: a quarter of the damage within 16 units. The entity in the beam is not excluded, so it can take both.
	info.ScaleDamage( 0.25f );
	RadiusDamage( info, tr.endpos, 16.0f, CLASS_NONE, NULL );

	m_bHitSomething = !tr.DidHitWorld() && tr.m_pEnt->m_takedamage != DAMAGE_NO;
}

void CWeapon_Gluon::FireGluonBeam_DLL( CBlackMesaPlayer *pPlayer )
{
	if ( gpGlobals->curtime >= m_flNextDamageTime )
	{
		if ( g_pGameRules->IsMultiplayer() )
		{
			pPlayer->NoteWeaponFired();
			lagcompensation->StartLagCompensation( pPlayer, LAG_COMPENSATE_HITBOXES );
		}

		trace_t tr;
		WeaponPerformGluonTrace( pPlayer, tr );

		if ( g_pGameRules->IsMultiplayer() )
		{
			lagcompensation->FinishLagCompensation( pPlayer );
		}

		UTIL_ScreenShake( tr.endpos, 1.0f, 25.0f, 0.5f, 128.0f, SHAKE_START );
		CSoundEnt::InsertSound( SOUND_COMBAT, pPlayer->GetAbsOrigin(), 512, sk_weapon_gluon_plr_dmg_tick.GetFloat(), GetOwner() );

		PerformBeamDamage( tr, 1.0f );

		m_flNextDamageTime = gpGlobals->curtime + sk_weapon_gluon_plr_dmg_tick.GetFloat();
	}
}

// Empty on purpose: the client version wobbles the beam end, the server beam stays straight
void CWeapon_Gluon::WeaponPerformGluonTrace_DLL( Vector &vecStart, Vector &vecEnd, Vector &vecDir )
{
}
