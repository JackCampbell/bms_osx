//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tau cannon. Charge is a number from 0 to 1 that te_tau_beam.cpp turns into damage:
//			attack 1: 2 ammo, charge 0.2, 20 damage (10 damage if only 1 ammo is left)
//			attack 2: charges to full in 1.5 s for about 12 ammo, 120 damage, and pushes the player back
//			Holding a charge for 7.5 s overcharges: a shock around the player that also hurts the player.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "soundent.h"
#endif
#include "te_tau_beam.h"
#ifdef CLIENT_DLL
#include "prediction.h"
#include "c_bms_player.h"
#include "bms_viewmodel.h"
#include "iinput.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Tau C_Weapon_Tau
#endif

// Never read
ConVar sk_weapon_tau_overcharge_bais( "sk_weapon_tau_overcharge_bais", "0.9", FCVAR_NOTIFY | FCVAR_REPLICATED, "", true, 0.01f, true, 0.99999f );
ConVar sk_weapon_tau_overcharge_damage( "sk_weapon_tau_overcharge_damage", "75", FCVAR_NOTIFY | FCVAR_REPLICATED );	// shipped: 25 (skill.cfg)
ConVar sk_weapon_tau_overcharge_radius( "sk_weapon_tau_overcharge_radius", "200", FCVAR_NOTIFY | FCVAR_REPLICATED );
// Damage at charge 0.2 and at charge 1.0, with a straight line between them. Below 0.2 it is half the first value.
ConVar sk_weapon_tau_beam_undercharged_dmg( "sk_weapon_tau_beam_undercharged_dmg", "20", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_charged_dmg( "sk_weapon_tau_beam_charged_dmg", "120", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_beam_dmg_radius( "sk_weapon_tau_beam_dmg_radius", "64", FCVAR_NOTIFY | FCVAR_REPLICATED );
// Never read
ConVar sk_weapon_tau_beam_penetration_bias( "sk_weapon_tau_beam_penetration_bias", "0.9", FCVAR_NOTIFY | FCVAR_REPLICATED );
// Thickest wall the beam goes through, in units
ConVar sk_weapon_tau_beam_penetration_depth( "sk_weapon_tau_beam_penetration_depth", "48", FCVAR_NOTIFY | FCVAR_REPLICATED );
// Push back at full charge, units per second; shipped: 650 (skill.cfg)
ConVar sk_weapon_tau_charge_max_velocity( "sk_weapon_tau_charge_max_velocity", "500", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_primary_attack_delay( "sk_weapon_tau_primary_attack_delay", "0.3", FCVAR_NOTIFY | FCVAR_REPLICATED | FCVAR_CHEAT );
// Ammo and seconds for a full charge, so 1 ammo per 0.125 s
ConVar sk_weapon_tau_full_charge_required_ammo( "sk_weapon_tau_full_charge_required_ammo", "12.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_tau_full_charge_time( "sk_weapon_tau_full_charge_time", "1.5", FCVAR_NOTIFY | FCVAR_REPLICATED, "", true, 0.1f, true, 10.0f );
ConVar sk_weapon_tau_min_charge_time( "sk_weapon_tau_min_charge_time", "0.3", FCVAR_NOTIFY | FCVAR_REPLICATED );	// letting go earlier still charges this long
ConVar sk_weapon_tau_overcharge_time( "sk_weapon_tau_overcharge_time", "7.5", FCVAR_NOTIFY | FCVAR_REPLICATED );
// Coil spin of the view model in degrees per second: while charging, and the kick from the idle animation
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
		m_flChargeStartTime = 0;
		m_bChargeComplete = false;
#ifdef CLIENT_DLL
		m_pChargeEffect = NULL;
		m_pChargeLoopEffect = NULL;
		m_pFireEffect = NULL;
		m_flCoilVelocity = 0.0f;
		m_flCoilPosition = 0.0f;
		m_flChargeLevel = 0.0f;
#endif
	}

	~CWeapon_Tau()
	{
#if defined( CLIENT_DLL ) && defined( _MSC_VER )
		m_flChargeStartTime = gpGlobals->curtime;
		m_bChargeComplete = false;

		C_BaseCombatWeapon *pSelf = this;
		pSelf->StopWeaponSound( SPECIAL1 );
		pSelf->StopWeaponSound( SPECIAL2 );
		pSelf->StopWeaponSound( RELOAD );
#else
		StopCharge();
#endif
	}

#ifndef CLIENT_DLL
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
#endif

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

	bool	IsCharging( void ) const
	{
		return GetActivity() == ACT_GAUSS_SPINCYCLE || GetActivity() == ACT_GAUSS_SPINCYCLE_NOAMMO;
	}

	void	StopCharge( void )
	{
		m_flChargeStartTime = gpGlobals->curtime;
		m_bChargeComplete = false;

		StopWeaponSound( SPECIAL1 );
		StopWeaponSound( SPECIAL2 );
		StopWeaponSound( RELOAD );
	}

	// 0 = stop everything, 1 = charge glow, 2 = stop charge glow, 3 = normal shot, 4 = charged shot.
	// Not sent when the owner predicts weapons, as the client then starts the effects itself.
	FORCEINLINE void	SendEffectMessage( int iEffect )
	{
#ifndef CLIENT_DLL
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer && pPlayer->IsPredictingWeapons() )
			return;

		EntityMessageBegin( this, true );
			WRITE_BYTE( iEffect );
		MessageEnd();
#else
		HandleEffect( iEffect );
#endif
	}

#ifdef CLIENT_DLL
	FORCEINLINE void	SendFireEffectMessages( bool bChargedShot )
#else
	void	SendFireEffectMessages( bool bChargedShot )
#endif
	{
#ifndef CLIENT_DLL
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer && pPlayer->IsPredictingWeapons() )
			return;

		EntityMessageBegin( this, true );
			WRITE_BYTE( 2 );
		MessageEnd();

		EntityMessageBegin( this, true );
			WRITE_BYTE( bChargedShot ? 4 : 3 );
		MessageEnd();
#else
		HandleEffect( 2 );
		StartTauEffect( m_pFireEffect, bChargedShot ? "tau_charge_fire" : "tau_fire" );
#endif
	}

	void	Overcharge( CBlackMesaPlayer *pPlayer, const float &flChargeTime )
	{
		WeaponSound( SPECIAL3 );
		pPlayer->m_nButtons &= ~IN_ATTACK2;
		SendEffectMessage( 2 );

		if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			SendWeaponAnim( ACT_VM_IDLE );
#ifndef CLIENT_DLL
			RadiusDamage( CTakeDamageInfo( this, pPlayer, sk_weapon_tau_overcharge_damage.GetFloat(), DMG_SHOCK | DMG_CRUSH ), GetAbsOrigin(), sk_weapon_tau_overcharge_radius.GetFloat(), CLASS_NONE, NULL );
#endif
			SetNextPrimaryAttack( gpGlobals->curtime + 1.0f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 1.0f, false );
		}
		else
		{
#ifndef CLIENT_DLL
			CSoundEnt::InsertSound( SOUND_COMBAT, GetOwner()->GetAbsOrigin(), 500, 0.2f, GetOwner() );
			RadiusDamage( CTakeDamageInfo( this, pPlayer, sk_weapon_tau_overcharge_damage.GetFloat(), DMG_SHOCK | DMG_CRUSH ), GetAbsOrigin(), sk_weapon_tau_overcharge_radius.GetFloat(), CLASS_NONE, NULL );
#else
			StartTauEffect( m_pChargeLoopEffect, "tau_charge_explode" );
#endif
			SendWeaponAnimResetAttack( ACT_VM_OVERCHARGE, 0.0f );
		}

		StopCharge();

#ifndef CLIENT_DLL
		IGameEvent *event = gameeventmanager->CreateEvent( "weapon_tau_overcharged" );
		if ( event )
		{
			event->SetInt( "owner", pPlayer->entindex() );
			gameeventmanager->FireEvent( event );
		}
#endif
	}

#if defined( CLIENT_DLL ) && defined( _MSC_VER )
	NOINLINE void	OnChargeComplete( void )
#else
	void	OnChargeComplete( void )
#endif
	{
		m_bChargeComplete = true;
		WeaponSound( SPECIAL2 );
		WeaponSound( RELOAD );
	}

	void	StartCharge( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( m_flNextSecondaryAttack > gpGlobals->curtime )
			return;

#ifdef CLIENT_DLL
		if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 0 )
		{
			WeaponSound( EMPTY );
			SetNextPrimaryAttack( gpGlobals->curtime + 0.2f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 0.2f, false );
			pPlayer->m_nButtons &= ~IN_ATTACK2;
		}
		else if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			StopCharge();
			WeaponSound( EMPTY );
			SetNextPrimaryAttack( gpGlobals->curtime + 0.2f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 0.2f, false );
			pPlayer->m_nButtons &= ~IN_ATTACK2;
		}
		else
		{
			if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) >= sk_weapon_tau_full_charge_required_ammo.GetFloat() )
			{
				SendWeaponAnim( ACT_GAUSS_SPINCYCLE );
				SendEffectMessage( 1 );
			}
			else
			{
				SendWeaponAnim( ACT_GAUSS_SPINCYCLE_NOAMMO );
			}

			WeaponSound( SPECIAL1 );
			m_flChargeStartTime = gpGlobals->curtime;
		}
#else
		if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 0 )
		{
			WeaponSound( EMPTY );
			SetNextPrimaryAttack( gpGlobals->curtime + 0.2f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 0.2f, false );
			pPlayer->m_nButtons &= ~IN_ATTACK2;
		}
		else if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			StopCharge();
			WeaponSound( EMPTY );
			SetNextPrimaryAttack( gpGlobals->curtime + 0.2f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 0.2f, false );
			pPlayer->m_nButtons &= ~IN_ATTACK2;
		}
		else
		{
			if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) >= sk_weapon_tau_full_charge_required_ammo.GetFloat() )
			{
				SendWeaponAnim( ACT_GAUSS_SPINCYCLE );
				SendEffectMessage( 1 );
			}
			else
			{
				SendWeaponAnim( ACT_GAUSS_SPINCYCLE_NOAMMO );
			}

			WeaponSound( SPECIAL1 );
			m_flChargeStartTime = gpGlobals->curtime;
			pPlayer->m_PainSoundTimer.Invalidate();
		}
#endif
	}

	void	ChargeUp( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !IsCharging() )
		{
			StartCharge();
			return;
		}

		if ( m_flNextSecondaryAttack > gpGlobals->curtime )
			return;

		if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 0 )
		{
			// Out of ammo: move the start along with the clock, which freezes the charge. It then never overcharges either.
			m_flChargeStartTime += sk_weapon_tau_full_charge_time.GetFloat() / sk_weapon_tau_full_charge_required_ammo.GetFloat();
		}

		float flChargeTime = gpGlobals->curtime - m_flChargeStartTime;
#ifdef CLIENT_DLL
		do
		{
			if ( pPlayer->GetWaterLevel() == WL_Eyes )
			{
				StopCharge();
				break;
			}

			if ( flChargeTime > sk_weapon_tau_full_charge_time.GetFloat() )
			{
				if ( !m_bChargeComplete )
				{
					OnChargeComplete();
				}

				if ( flChargeTime > sk_weapon_tau_overcharge_time.GetFloat() )
				{
					break;
				}
			}
			else if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) > 0 )
			{
				pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
			}

			m_flNextSecondaryAttack = gpGlobals->curtime + sk_weapon_tau_full_charge_time.GetFloat() / sk_weapon_tau_full_charge_required_ammo.GetFloat();
			return;
		} while ( false );

		Overcharge( pPlayer, flChargeTime );
#else
		if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			StopCharge();
			Overcharge( pPlayer, flChargeTime );
			return;
		}

		if ( flChargeTime > sk_weapon_tau_full_charge_time.GetFloat() )
		{
			if ( !m_bChargeComplete )
			{
				OnChargeComplete();
			}

			if ( flChargeTime > sk_weapon_tau_overcharge_time.GetFloat() )
			{
				Overcharge( pPlayer, flChargeTime );
				return;
			}
		}
		else if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) > 0 )
		{
			pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
		}

		m_flNextSecondaryAttack = gpGlobals->curtime + sk_weapon_tau_full_charge_time.GetFloat() / sk_weapon_tau_full_charge_required_ammo.GetFloat();
#endif
	}

	void	FireChargedBeam( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !IsCharging() )
		{
			StopCharge();
			return;
		}

		if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			StopCharge();
			SendWeaponAnim( ACT_VM_IDLE );
			SetNextPrimaryAttack( gpGlobals->curtime + 1.0f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 1.0f, false );
			return;
		}

		float flChargeTime = gpGlobals->curtime - m_flChargeStartTime;
		float flCharge = clamp( flChargeTime / sk_weapon_tau_full_charge_time.GetFloat(), 0.0f, 1.0f );

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		WeaponSound( flCharge < 0.2 ? BURST : SINGLE );

		if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
		{
			SendWeaponAnimResetAttack( ACT_VM_SECONDARYATTACK, 0.0f );
		}
		else
		{
			SendWeaponAnim( ACT_VM_SECONDARYATTACK );
			SetNextSecondaryAttack( gpGlobals->curtime, false );
		}

		FireBeam( flCharge, true );
	}

	virtual bool	Deploy( void )
	{
		if ( BaseClass::Deploy() )
		{
			StopCharge();
			return true;
		}

		return false;
	}

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		StopCharge();
		SendEffectMessage( 0 );
		return BaseClass::Holster( pSwitchingTo );
	}

	virtual void	PrimaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 0 )
		{
			WeaponSound( EMPTY );
			SetNextPrimaryAttack( gpGlobals->curtime + 0.5f, false );
			SetNextSecondaryAttack( gpGlobals->curtime + 0.5f, false );
			return;
		}

		m_flChargeStartTime = gpGlobals->curtime;

		if ( pPlayer->GetAmmoCount( m_iPrimaryAmmoType ) <= 1 )
		{
			pPlayer->RemoveAmmo( 1, m_iPrimaryAmmoType );
			FireBeam( 0.0f, false );
			WeaponSound( BURST );
		}
		else
		{
			pPlayer->RemoveAmmo( 2, m_iPrimaryAmmoType );
			FireBeam( 0.2f, false );
			WeaponSound( WPN_DOUBLE );
		}

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		SendWeaponAnimResetAttack( ACT_VM_PRIMARYATTACK, sk_weapon_tau_primary_attack_delay.GetFloat() );
	}

	void	FireBeam( const float &flCharge, bool bChargedShot )
	{
#ifdef CLIENT_DLL
		if ( prediction->InPrediction() && !prediction->IsFirstTimePredicted() )
			return;
#endif
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		// 0.1 is the least charge te_tau_beam.cpp will fire with
		m_flIntialCharge = Max( 0.1f, flCharge );

		SendFireEffectMessages( bChargedShot );

		QAngle angAim;
		pPlayer->GetAimAngles( angAim );
		CTauBeam beam( pPlayer->entindex(), pPlayer->Weapon_ShootPosition(), angAim, m_flIntialCharge, this );

		if ( bChargedShot )
		{
			Vector vecImpulse( 0.0f, 0.0f, 0.0f );
			if ( g_pGameRules->IsMultiplayer() )
			{
				float flMaxVelocity = sk_weapon_tau_charge_max_velocity.GetFloat();
				// Multiplayer: full push from 75% charge, also upwards, so tau jumping works
				vecImpulse = -pPlayer->GetAutoaimVector( 0.0f ) * RemapValClamped( flCharge, 0.0f, 0.75f, 0.0f, 1.0f ) * flMaxVelocity;
			}
			else
			{
				float flMaxVelocity = sk_weapon_tau_charge_max_velocity.GetFloat();
				vecImpulse = -pPlayer->GetAutoaimVector( 0.0f ) * flCharge * flMaxVelocity;
				// Single player: push along the ground only
				vecImpulse.z = 0.0f;
			}

			pPlayer->ApplyAbsVelocityImpulse( vecImpulse );
#ifndef CLIENT_DLL
			UTIL_ScreenShake( pPlayer->EyePosition(), flCharge * 30.0f, 25.0f, 0.5f, 128.0f, SHAKE_START );
#endif
		}

		// Does nothing as shipped: weapon_tau.dmx has no recoil block. Add one to get a kick that grows with charge.
		AddViewKick( bChargedShot ? WEAPON_ATTACK_SECONDARY : WEAPON_ATTACK_PRIMARY, flCharge * 5.0f );

		StopCharge();

#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );

		if ( GetOwner() )
		{
			CSoundEnt::InsertSound( SOUND_COMBAT, GetOwner()->GetAbsOrigin(), 500, 0.2f, GetOwner() );
		}
		else
		{
			CSoundEnt::InsertSound( SOUND_COMBAT, pPlayer->GetAbsOrigin(), 500, 0.2f, pPlayer );
		}
#endif
	}

	virtual void	ItemPostFrame( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			bool bCharging = IsCharging();
#ifdef CLIENT_DLL
			if ( ( pPlayer->m_nButtons & IN_ATTACK2 ) || ( bCharging && GetChargeElapsed() < sk_weapon_tau_min_charge_time.GetFloat() ) )
			{
				ChargeUp();
				return;
			}

			if ( !( pPlayer->m_nButtons & IN_ATTACK2 ) && bCharging && GetChargeElapsed() > sk_weapon_tau_min_charge_time.GetFloat() )
			{
				FireChargedBeam();
				return;
			}
#else
			if ( ( pPlayer->m_nButtons & IN_ATTACK2 ) || ( bCharging && GetChargeElapsed() < sk_weapon_tau_min_charge_time.GetFloat() ) )
			{
				ChargeUp();
				return;
			}

			if ( !( pPlayer->m_nButtons & IN_ATTACK2 ) && bCharging && GetChargeElapsed() > sk_weapon_tau_min_charge_time.GetFloat() )
			{
				FireChargedBeam();
				return;
			}
#endif
		}

		BaseClass::ItemPostFrame();
	}

#ifndef CLIENT_DLL
	float			GetChargeElapsed( void ) const { return gpGlobals->curtime - m_flChargeStartTime; }
#endif

#ifdef CLIENT_DLL
	float			GetChargeElapsed( void ) const { return gpGlobals->curtime - m_flChargeStartTime; }
	virtual bool	ShouldDrawCrosshair( void ) { return true; }
	virtual float	GetChargeLevel( void ) const { return m_flChargeLevel; }

	virtual void	DrawCrosshair( void )
	{
		vgui::surface()->DrawOutlinedCircle( ScreenWidth() / 2, ScreenHeight() / 2, XRES( 2 ), 16 );
	}

	virtual void	ClientThink( void )
	{
		if ( !GetBlackMesaViewModel( 0 ) || !gpGlobals->frametime || !IsLocalPlayerEntity( GetBlackMesaPlayer() ) )
			return;

		if ( IsCarriedByLocalPlayer() && !IsActiveByLocalPlayer() )
			return;

		int iActivity = GetBlackMesaViewModel( 0 )->GetSequenceActivity( GetBlackMesaViewModel( 0 )->GetSequence() );
		switch ( iActivity )
		{
		case ACT_GAUSS_SPINCYCLE:
		case ACT_GAUSS_SPINCYCLE_NOAMMO:
		{
			// Read by the TauCharge material proxy. It reaches 1 at the overcharge, not at full charge.
			m_flChargeLevel = Approach( 1.0f, m_flChargeLevel, ( 1.0f / sk_weapon_tau_overcharge_time.GetFloat() ) * gpGlobals->frametime );
			m_flCoilVelocity = Approach( sk_weapon_tau_max_coil_speed.GetFloat(), m_flCoilVelocity, ( sk_weapon_tau_max_coil_speed.GetFloat() / sk_weapon_tau_full_charge_time.GetFloat() ) * gpGlobals->frametime );
			break;
		}
		default:
		{
			m_flChargeLevel = Approach( 0.0f, m_flChargeLevel, gpGlobals->frametime );
			m_flCoilVelocity = Approach( 0.0f, m_flCoilVelocity, ( sk_weapon_tau_max_coil_speed.GetFloat() / sk_weapon_tau_full_charge_time.GetFloat() ) * 0.65f * gpGlobals->frametime );
			break;
		}
		}

		m_flCoilPosition = AngleNormalize( m_flCoilVelocity * gpGlobals->frametime + m_flCoilPosition );
		GetBlackMesaViewModel( 0 )->SetPoseParameter( "gun_spin", m_flCoilPosition );
	}

	virtual void	OnDataChanged( DataUpdateType_t updateType )
	{
		BaseClass::OnDataChanged( updateType );

		if ( updateType == DATA_UPDATE_CREATED )
		{
			SetNextClientThink( CLIENT_THINK_ALWAYS );
		}
	}

	virtual bool	OnFireEvent( C_BaseViewModel *pViewModel, const Vector &origin, const QAngle &angles, int event, const char *options )
	{
		// Numerically CL_EVENT_NPC_MUZZLEFLASH0, but on this view model it spins the coil
		if ( event == 5003 )
		{
			m_flCoilVelocity -= sk_weapon_tau_idle_spin_speed.GetFloat();
			return true;
		}

		return BaseClass::OnFireEvent( pViewModel, origin, angles, event, options );
	}

	void	StopTauEffectIfActive( CNewParticleEffect *&pEffect )
	{
		if ( !pEffect )
			return;
		if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) && !input->CAM_IsThirdPerson() )
		{
			C_BlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 0 );
			if ( pViewModel )
			{
				pViewModel->ParticleProp()->StopEmission( pEffect );
			}
		}
		else
		{
			ParticleProp()->StopEmission( pEffect );
		}
	}

	virtual void	Release( void )
	{
		StopTauEffectIfActive( m_pChargeEffect );
		StopTauEffectIfActive( m_pChargeLoopEffect );
		StopTauEffectIfActive( m_pFireEffect );
		BaseClass::Release();
	}

	virtual void	ReceiveMessage( int classID, bf_read &msg )
	{
		if ( classID != GetClientClass()->m_ClassID )
		{
			BaseClass::ReceiveMessage( classID, msg );
			return;
		}

		HandleEffect( msg.ReadByte() );
	}

	FORCEINLINE void	HandleEffect( int iEffect )
	{
		switch ( iEffect )
		{
		default:
			StopTauEffectIfActive( m_pChargeEffect );
			StopTauEffectIfActive( m_pChargeLoopEffect );
			StopTauEffectIfActive( m_pFireEffect );
			break;

		case 1:
			StartTauEffect( m_pChargeEffect, "tau_charge" );
			break;

		case 2:
			StopTauEffectIfActive( m_pChargeEffect );
			break;

		case 3:
			StartTauEffect( m_pFireEffect, "tau_fire" );
			break;

		case 4:
			StartTauEffect( m_pFireEffect, "tau_charge_fire" );
			break;
		}
	}

	void	StopTauEffect( CNewParticleEffect *&pEffect )
	{
		if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) && !input->CAM_IsThirdPerson() )
		{
			C_BlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 0 );
			if ( pViewModel )
			{
				pViewModel->ParticleProp()->StopEmission( pEffect );
			}
		}
		else
		{
			ParticleProp()->StopEmission( pEffect );
		}
	}

	void	StartTauEffect( CNewParticleEffect *&pEffect, const char *pszName )
	{
		if ( C_BasePlayer::IsLocalPlayer( GetOwner() ) && !input->CAM_IsThirdPerson() )
		{
			C_BlackMesaViewModel *pViewModel = GetBlackMesaViewModel( 0 );
			if ( pViewModel )
			{
				if ( pEffect )
				{
					pViewModel->ParticleProp()->StopEmission( pEffect );
				}
				pEffect = pViewModel->ParticleProp()->Create( pszName, PATTACH_POINT_FOLLOW, "Fire01" );
			}
		}
		else
		{
			if ( pEffect )
			{
				ParticleProp()->StopEmission( pEffect );
			}
			pEffect = ParticleProp()->Create( pszName, PATTACH_POINT_FOLLOW, "muzzle" );
		}
	}
#endif
#line 661

private:
	CNetworkVar( float, m_flChargeStartTime );
	CNetworkVar( bool, m_bChargeComplete );
	CNetworkVar( float, m_flIntialCharge );
#ifdef CLIENT_DLL
	CNewParticleEffect	*m_pChargeEffect;
	CNewParticleEffect	*m_pChargeLoopEffect;
	CNewParticleEffect	*m_pFireEffect;
	float			m_flCoilVelocity;
	float			m_flCoilPosition;
	float			m_flChargeLevel;
#endif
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
#ifdef CLIENT_DLL
	DEFINE_FIELD( m_flCoilVelocity, FIELD_FLOAT ),
	DEFINE_FIELD( m_flCoilPosition, FIELD_FLOAT ),
#else
	DEFINE_FIELD( m_flChargeStartTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_bChargeComplete, FIELD_BOOLEAN ),
#endif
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

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Tau )
	DEFINE_PRED_FIELD_TOL( m_flChargeStartTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, 0.001f ),
	DEFINE_PRED_FIELD( m_bChargeComplete, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flIntialCharge, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_tau, CWeapon_Tau );

int CWeapon_Tau::GetWeaponID( void ) const
{
	return WEAPON_TAU;
}
