//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Frag grenade weapon. Order of a throw:
//			1. an attack plays the pin animation, whose event 3900 starts the fuse (m_flPrimeTime)
//			2. holding the button cooks the grenade; letting go plays the throw animation
//			3. that animation's event 3005 or 3013 calls ThrowGrenade() with what is left of the fuse
//			Cooking for the whole fuse throws it with 0 seconds left.
//
//=============================================================================//

#ifndef WEAPON_FRAG_H
#define WEAPON_FRAG_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_weapon_base_thrown.h"
#include "bms_shareddefs.h"
#include "npcevent.h"
#include "in_buttons.h"
#ifndef CLIENT_DLL
#include "bms_player.h"
#include "bms_basedetenator.h"
#include "soundent.h"
#include "achievementmgr.h"
#else
#include "c_bms_player.h"
#endif

#ifdef CLIENT_DLL
#define CWeapon_Frag C_Weapon_Frag
#endif

class CWeapon_Frag : public CBlackMesaBaseWeaponThrown
{
public:
	DECLARE_CLASS( CWeapon_Frag, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Frag()
	{
		m_bFiresUnderwater = true;
		m_bAltFiresUnderwater = true;
		m_flPrimeTime = FLT_MAX;
		m_bIsThrowing = false;
	}

#ifndef CLIENT_DLL
	virtual void	Precache( void )
	{
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_FRAG ) );
		BaseClass::Precache();
	}
#endif

	virtual int		GetWeaponID( void ) const;

	virtual void	OnSprintEntered( void )
	{
		if ( m_bIsThrowing )
			return;

		BaseClass::OnSprintEntered();
	}

	virtual void	OnSprintLeaved( void )
	{
		if ( m_bIsThrowing )
			return;

		BaseClass::OnSprintLeaved();
	}

	virtual bool	ShouldPlaySprintAnim( void ) const
	{
		return BaseClass::ShouldPlaySprintAnim();
	}

	virtual void	OnRestore( void )
	{
		BaseClass::OnRestore();

		if ( m_iState == WEAPON_IS_ACTIVE )
		{
			Deploy();
		}
	}

#ifdef CLIENT_DLL
	virtual bool	Deploy( void )
	{
		m_bIsThrowing = false;

		if ( BaseClass::Deploy() )
		{
			m_flPrimeTime = FLT_MAX;
			return true;
		}

		return false;
	}

	virtual void	PrimaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		m_bIsThrowing = true;
		SendWeaponAnim( ACT_VM_PULLBACK_HIGH );
		WeaponSound( SPECIAL1, 0.0f );
		SetNextPrimaryAttack( FLT_MAX, false );
		SetNextSecondaryAttack( FLT_MAX, false );
		SetWeaponIdleTime( FLT_MAX );
	}

	virtual void	SecondaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		m_bIsThrowing = true;
		SendWeaponAnim( ACT_VM_PULLBACK_LOW );
		WeaponSound( SPECIAL1, 0.0f );
		SetNextPrimaryAttack( FLT_MAX, false );
		SetNextSecondaryAttack( FLT_MAX, false );
		SetWeaponIdleTime( FLT_MAX );
	}

	virtual void	ItemPostFrame( void )
	{
		UpdateThrow();
		BaseClass::ItemPostFrame();
	}

	void UpdateThrow()
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			if ( m_flPrimeTime <= gpGlobals->curtime )
			{
#ifdef _MSC_VER
				if ( GetFuseTime() > gpGlobals->curtime - m_flPrimeTime )
#else
				float flElapsed = gpGlobals->curtime - m_flPrimeTime;
				if ( GetFuseTime() > flElapsed )
#endif
				{
					if ( pPlayer->m_nButtons & ( IN_ATTACK | IN_ATTACK2 ) )
					{
						return;
					}
				}
				m_bIsThrowing = false;

				if ( GetActivity() == ACT_VM_PULLBACK_LOW )
				{
					SendWeaponAnim( ACT_VM_SECONDARYATTACK );
				}
				else
				{
					SendWeaponAnim( ACT_VM_THROW );
				}

				WeaponSound( SINGLE, 0.0f, true );
				m_flPrimeTime = FLT_MAX;
				SetNextReload( gpGlobals->curtime + SequenceDuration() );
			}
		}
	}

	virtual bool	OnFireEvent( C_BaseViewModel *pViewModel, const Vector &origin, const QAngle &angles, int event, const char *options )
	{
		// AE_CL_DISABLE_BODYGROUP: the animation hides a view model part here, and the player model plays its throw
		if ( event == 35 )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
			}
		}

		return BaseClass::OnFireEvent( pViewModel, origin, angles, event, options );
	}
#else
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		m_flPrimeTime = FLT_MAX;
		return BaseClass::Holster( pSwitchingTo );
	}

	virtual bool	Deploy( void )
	{
		m_bIsThrowing = false;

		if ( BaseClass::Deploy() )
		{
			m_flFuseTime = FLT_MAX;
			m_flPrimeTime = FLT_MAX;
			return true;
		}

		return false;
	}

	virtual void	PrimaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

#ifndef CLIENT_DLL
		pPlayer->m_PainSoundTimer.Invalidate();
#endif
		// Fallback if the pin animation has no event 3900: the fuse then starts 5 seconds after the click
		m_flPrimeTime = gpGlobals->curtime + 5.0f;
		m_bIsThrowing = true;

		SendWeaponAnim( ACT_VM_PULLBACK_HIGH );
		WeaponSound( SPECIAL1 );

		SetNextPrimaryAttack( FLT_MAX, false );
		SetNextSecondaryAttack( FLT_MAX, false );
		SetWeaponIdleTime( FLT_MAX );

#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
	}

	virtual void	SecondaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
#ifndef CLIENT_DLL
		pPlayer->m_PainSoundTimer.Invalidate();
#endif
		m_flPrimeTime = gpGlobals->curtime + 5.0f;
		m_bIsThrowing = true;

		SendWeaponAnim( ACT_VM_PULLBACK_LOW );
		WeaponSound( SPECIAL1 );

		SetNextPrimaryAttack( FLT_MAX, false );
		SetNextSecondaryAttack( FLT_MAX, false );
		SetWeaponIdleTime( FLT_MAX );

#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
	}

	void			CheckThrow( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			if ( m_flPrimeTime <= gpGlobals->curtime )
			{
				if ( gpGlobals->curtime - m_flPrimeTime < GetFuseTime() )
				{
					if ( pPlayer->m_nButtons & ( IN_ATTACK | IN_ATTACK2 ) )
						return;
				}
				else
				{
#ifndef CLIENT_DLL
					if ( pPlayer->m_nButtons & ( IN_ATTACK | IN_ATTACK2 ) )
					{
						CAchievementMgr *pMgr = dynamic_cast< CAchievementMgr * >( engine->GetAchievementMgr() );
						if ( pMgr )
						{
							pMgr->OnAchievementEvent( 51, 1 );	// BMS_WELL_DONE, for cooking it too long
						}
					}
#endif
				}
				m_bIsThrowing = false;
				if ( GetActivity() == ACT_VM_PULLBACK_LOW )
					SendWeaponAnim( ACT_VM_SECONDARYATTACK );
				else
					SendWeaponAnim( ACT_VM_THROW );
				WeaponSound( SINGLE, 0.0f, true );

				m_flFuseTime = MAX( 0.0f, GetFuseTime() - ( gpGlobals->curtime - m_flPrimeTime ) );
				m_flPrimeTime = FLT_MAX;

				SetNextReload( gpGlobals->curtime + SequenceDuration() );
			}
		}
	}

	virtual void	ItemPostFrame( void )
	{
		CheckThrow();
		BaseClass::ItemPostFrame();
#line 295
	}

	virtual void	UpdateOnRemove( void )
	{
#ifndef CLIENT_DLL
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			if ( m_flPrimeTime <= gpGlobals->curtime )
			{
				m_flFuseTime = MAX( 0.0f, GetFuseTime() - ( gpGlobals->curtime - m_flPrimeTime ) );
				// The weapon was removed while the fuse was burning: toss the grenade a short way
				ThrowGrenade( pPlayer, 75.0f, 225.0f );
			}
		}
#endif

		m_flFuseTime = FLT_MAX;
		m_flPrimeTime = FLT_MAX;

		BaseClass::UpdateOnRemove();
#line 312
	}
#endif

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );

	void			ThrowGrenade( CBaseCombatCharacter *pOwner, float flForwardSpeed, float flUpSpeed )
	{
		Vector vecVelocity( 0.0f, 0.0f, 0.0f );
		AngularImpulse angImpulse( 0.0f, 0.0f, 0.0f );

		if ( pOwner )
		{
			QAngle angAim;
			pOwner->GetAimAngles( angAim );

			Vector vecForward, vecUp;
			AngleVectors( angAim, &vecForward, NULL, &vecUp );

			vecVelocity = vecForward * flForwardSpeed + vecUp * flUpSpeed;
			// Running or falling adds slightly more than the thrower's real speed
			vecVelocity += pOwner->GetAbsVelocity() * 1.2;
			angImpulse = AngularImpulse( 750.0f, RandomFloat( -750.0f, 750.0f ), 0.0f );

			pOwner->RemoveAmmo( 1, GetPrimaryAmmoType() );
		}

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		}

		CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( DETENATOR_FRAG, vecVelocity, angImpulse, pOwner, NULL, CBlackMesaBaseDetonator::DETONATOR_THROW_ORIGIN_DEFAULT );
		if ( pGrenade )
		{
			pGrenade->SetDetonateTimer( m_flFuseTime );
		}

		CSoundEnt::InsertSound( SOUND_DANGER | SOUND_CONTEXT_GUNFIRE | SOUND_CONTEXT_PLAYER_VEHICLE | 0x40000000, pGrenade->GetAbsOrigin() + pGrenade->GetAbsVelocity() * 0.5f, 512, 0.0625f, pGrenade );
	}
#endif

	float			GetFuseTime( void ) const;

#ifndef CLIENT_DLL
	// Called when the player dies during the pin animation. If event 3900 has not come yet, m_flPrimeTime is
	// still in the future and the dropped grenade burns for longer than the normal fuse.
	void			DropLiveGrenade( CBaseCombatCharacter *pOwner )
	{
		Vector vecVelocity( 0, 0, 0 );
		Vector vecAngVelocity( 0, 0, 0 );
		CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( DETENATOR_FRAG, vecVelocity, vecAngVelocity, pOwner, NULL, CBlackMesaBaseDetonator::DETONATOR_THROW_ORIGIN_DEFAULT );
		if ( pGrenade )
		{
			float flFuse = GetFuseTime();
			float flTime = flFuse - ( gpGlobals->curtime - m_flPrimeTime );
			m_flFuseTime = ( flTime < 0.0f ) ? 0.0f : flTime;
			pGrenade->SetDetonateTimer( m_flFuseTime );
		}
	}

	friend class CBlackMesaPlayer;
#endif

private:
#ifndef CLIENT_DLL
	float			m_flFuseTime;						// seconds left when it is thrown, not a time stamp
#endif
	CNetworkVar( bool, m_bIsThrowing );
	CNetworkVar( float, m_flPrimeTime );				// when the fuse started; FLT_MAX = not lit
};

#endif // WEAPON_FRAG_H
