//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa weapons with an iron sights mode.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_ironsights.h"
#include "bms_shareddefs.h"
#include "in_buttons.h"
#include "gamerules.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#else
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( BlackMesaBaseWeaponIronSights, DT_BlackMesaBaseWeaponIronSights )

BEGIN_NETWORK_TABLE( CBlackMesaBaseWeaponIronSights, DT_BlackMesaBaseWeaponIronSights )
#ifdef CLIENT_DLL
	RecvPropBool( RECVINFO( m_bIronSights ) ),
	RecvPropBool( RECVINFO( m_bIronSightsScopePostprocess ) ),
	RecvPropDataTable( RECVINFO_DT( m_IronsightTransitionTimer ), 0, &REFERENCE_RECV_TABLE( DT_CountdownTimer ) ),
#else
	SendPropBool( SENDINFO( m_bIronSights ) ),
	SendPropBool( SENDINFO( m_bIronSightsScopePostprocess ) ),
	SendPropDataTable( SENDINFO_DT( m_IronsightTransitionTimer ), &REFERENCE_SEND_TABLE( DT_CountdownTimer ) ),
#endif
END_NETWORK_TABLE()

BEGIN_DATADESC( CBlackMesaBaseWeaponIronSights )
	DEFINE_FIELD( m_bIronSights, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIronSightsScopePostprocess, FIELD_BOOLEAN ),
END_DATADESC()

BEGIN_PREDICTION_DATA( CBlackMesaBaseWeaponIronSights )
#ifdef CLIENT_DLL
	DEFINE_PRED_FIELD( m_bIronSights, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bIronSightsScopePostprocess, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_TYPEDESCRIPTION( m_IronsightTransitionTimer, CountdownTimer ),
#endif
END_PREDICTION_DATA()

ConVar mp_weapon_zoom_time( "mp_weapon_zoom_time", "0", FCVAR_NOTIFY | FCVAR_REPLICATED );

Activity CBlackMesaBaseWeaponIronSights::GetISToggleActivity( void ) const
{
	return InIronsights() ? ACT_VM_IDLE_TO_IS : ACT_VM_IS_TO_IDLE;
}

bool CBlackMesaBaseWeaponIronSights::CanHolster( void ) const
{
	return !InIronsights();
}

bool CBlackMesaBaseWeaponIronSights::IronSightsEnabled( void ) const
{
	return true;
}

bool CBlackMesaBaseWeaponIronSights::InIronsights( void ) const
{
	return m_bIronSights;
}

bool CBlackMesaBaseWeaponIronSights::InIronsightsScopePostprocess( void ) const
{
	return m_bIronSightsScopePostprocess;
}

bool CBlackMesaBaseWeaponIronSights::InIronsightTransition( void ) const
{
	return !m_IronsightTransitionTimer.IsElapsed();
}

float CBlackMesaBaseWeaponIronSights::GetIronsightTransitionDuration( void ) const
{
	return m_IronsightTransitionTimer.GetCountdownDuration();
}

float CBlackMesaBaseWeaponIronSights::GetIronsightTransitionRemainingTime( void ) const
{
	return m_IronsightTransitionTimer.GetRemainingTime();
}

Activity CBlackMesaBaseWeaponIronSights::GetIdleActivity( void ) const
{
	if ( InIronsights() )
		return ACT_VM_IDLE_IS;

	return BaseClass::GetIdleActivity();
}

Activity CBlackMesaBaseWeaponIronSights::GetPrimaryAttackActivity( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
#ifdef CLIENT_DLL
	bool bClassicZoom = pPlayer && ( pPlayer->m_bIronSightsClassicZoom || g_pGameRules->IsMultiplayer() );
#else
	bool bClassicZoom = pPlayer && pPlayer->m_bIronSightsClassicZoom;
#endif
	return ( InIronsights() && !bClassicZoom ) ? ACT_VM_PRIMARYATTACK_IS : BaseClass::GetPrimaryAttackActivity();
}

Activity CBlackMesaBaseWeaponIronSights::GetSecondaryAttackActivity( void )
{
	if ( InIronsights() )
		return ACT_VM_SECONDARYATTACK_IS;

	return BaseClass::GetSecondaryAttackActivity();
}

bool CBlackMesaBaseWeaponIronSights::ReloadOrSwitchWeapons( void )
{
	if ( InIronsights() )
		return false;

	return BaseClass::ReloadOrSwitchWeapons();
}

bool CBlackMesaBaseWeaponIronSights::CanLower( void )
{
	if ( InIronsights() )
		return false;

	return BaseClass::CanLower();
}

bool CBlackMesaBaseWeaponIronSights::ShouldFidget( void )
{
	if ( InIronsights() )
		return false;

	return BaseClass::ShouldFidget();
}

void CBlackMesaBaseWeaponIronSights::WeaponSound( WeaponSound_t sound_type, float soundtime )
{
	if ( InIronsights() )
	{
		if ( sound_type == SINGLE )
		{
			BaseClass::WeaponSound( WPN_DOUBLE, soundtime );
			return;
		}
	}
	BaseClass::WeaponSound( sound_type, soundtime );
}

CBlackMesaBaseWeaponIronSights::CBlackMesaBaseWeaponIronSights()
{
	m_bIronSights = false;
	m_bIronSightsScopePostprocess = false;
	m_IronsightTransitionTimer.Invalidate();
}

bool CBlackMesaBaseWeaponIronSights::ToggleIronSights( void )
{
#ifdef _MSC_VER
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( !pPlayer )
		return false;

#ifdef CLIENT_DLL
	if ( !InIronsights() && !IronSightsEnabled() )
		return false;

	if ( pPlayer->IsWeaponLowered() )
		return false;
#else
	if ( !InIronsights() && !IronSightsEnabled() )
		return false;

	if ( pPlayer->IsZooming() && !InIronsights() )
		return false;

	if ( pPlayer->IsWeaponLowered() )
		return false;
#endif

	bool bMultiplayer = ( g_pGameRules && g_pGameRules->IsMultiplayer() );

	m_bIronSights = !m_bIronSights;
	if ( bMultiplayer )
	{
		m_bIronSightsScopePostprocess = m_bIronSights;
	}

#ifdef CLIENT_DLL
	bool bClassicZoom = pPlayer->m_bIronSightsClassicZoom || g_pGameRules->IsMultiplayer();
#else
	bool bClassicZoom = pPlayer->m_bIronSightsClassicZoom;
#endif
	float flZoomTime = bMultiplayer ? mp_weapon_zoom_time.GetFloat() : GetBlackMesaWpnData().m_flFovZoomSpeed;

#ifdef CLIENT_DLL
	if ( !bClassicZoom )
#else
	if ( bClassicZoom )
	{
		pPlayer->SetFOV( this, !m_bIronSights ? 0.0f : GetBlackMesaWpnData().m_flFovZoomClassic, flZoomTime );
	}
	else
#endif
	{
		if ( !SkipAnimations() )
		{
			SendWeaponAnim( GetISToggleActivity() );
			m_flPlaybackRate = 1.0f / flZoomTime;

			CBaseViewModel *pViewModel = pPlayer->GetViewModel( m_nViewModelIndex );
			if ( pViewModel )
			{
				pViewModel->SetPlaybackRate( GetPlaybackRate() );
			}
		}
		else
		{
			flZoomTime = 0.0f;
		}

#ifndef CLIENT_DLL
		if ( bMultiplayer || GetWeaponID() != WEAPON_CROSSBOW )
		{
			pPlayer->SetFOV( this, !m_bIronSights ? 0.0f : GetBlackMesaWpnData().m_flFovZoomIronsight, flZoomTime );
			pPlayer->ShowCrosshair( !m_bIronSights );
		}

		if ( !SkipAnimations() )
		{
			pPlayer->ShowViewModel( true );
		}
		else
		{
			pPlayer->ShowViewModel( !m_bIronSights );
		}
#endif
	}

	if ( flZoomTime > 0.0f )
	{
		SetNextPrimaryAttack( gpGlobals->curtime + flZoomTime, false );
		SetNextSecondaryAttack( gpGlobals->curtime + flZoomTime, false );
		m_IronsightTransitionTimer.Start( flZoomTime );
	}

	SetWeaponIdleTime( gpGlobals->curtime );
	return true;
#else
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer )
	{
#ifdef CLIENT_DLL
		if ( !InIronsights() && !IronSightsEnabled() )
			return false;

		if ( pPlayer->IsWeaponLowered() )
			return false;

		{
#else
		if ( ( InIronsights() || IronSightsEnabled() ) && ( !pPlayer->IsZooming() || InIronsights() ) && !pPlayer->IsWeaponLowered() )
		{
#endif
			bool bMultiplayer = false;
			if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
				bMultiplayer = true;

			m_bIronSights = !m_bIronSights;
			if ( bMultiplayer )
			{
				m_bIronSightsScopePostprocess = m_bIronSights;
			}

#ifdef CLIENT_DLL
			bool bClassicZoom = pPlayer->m_bIronSightsClassicZoom || g_pGameRules->IsMultiplayer();
#endif
			float flZoomTime = bMultiplayer ? mp_weapon_zoom_time.GetFloat() : GetBlackMesaWpnData().m_flFovZoomSpeed;

#ifdef CLIENT_DLL
			if ( !bClassicZoom )
#else
			if ( pPlayer->m_bIronSightsClassicZoom )
			{
				pPlayer->SetFOV( this, m_bIronSights ? (int)GetBlackMesaWpnData().m_flFovZoomClassic : 0, flZoomTime );
			}
			else
#endif
			{
				if ( SkipAnimations() )
				{
					flZoomTime = 0.0f;
				}
				else
				{
					SendWeaponAnim( GetISToggleActivity() );
					m_flPlaybackRate = 1.0f / flZoomTime;

					CBaseViewModel *pViewModel = pPlayer->GetViewModel( m_nViewModelIndex );
					if ( pViewModel )
					{
						pViewModel->SetPlaybackRate( GetPlaybackRate() );
					}
				}

#ifndef CLIENT_DLL
				if ( bMultiplayer || GetWeaponID() != WEAPON_CROSSBOW )
				{
					pPlayer->SetFOV( this, m_bIronSights ? (int)GetBlackMesaWpnData().m_flFovZoomIronsight : 0, flZoomTime );
					pPlayer->ShowCrosshair( !m_bIronSights );
				}

				if ( SkipAnimations() )
				{
					pPlayer->ShowViewModel( !m_bIronSights );
				}
				else
				{
					pPlayer->ShowViewModel( true );
				}
#endif
			}

			if ( flZoomTime > 0.0f )
			{
				SetNextPrimaryAttack( gpGlobals->curtime + flZoomTime, false );
				SetNextSecondaryAttack( gpGlobals->curtime + flZoomTime, false );
				m_IronsightTransitionTimer.Start( flZoomTime );
			}

			SetWeaponIdleTime( gpGlobals->curtime );
			return true;
		}
	}

	return false;
#endif
#line 251
}

bool CBlackMesaBaseWeaponIronSights::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	if ( InIronsights() )
	{
		ToggleIronSights();
	}

	m_IronsightTransitionTimer.Invalidate();

	return BaseClass::Holster( pSwitchingTo );
}

bool CBlackMesaBaseWeaponIronSights::Reload( void )
{
	if ( InIronsights() )
	{
		ToggleIronSights();
		return false;
	}

	return BaseClass::Reload();
}

void CBlackMesaBaseWeaponIronSights::ItemPostFrame( void )
{
	CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
	if ( pPlayer )
	{
		if ( InIronsights() && gpGlobals->curtime >= m_flNextPrimaryAttack && GetWeaponID() != WEAPON_CROSSBOW )
		{
			if ( UsesClipsForAmmo1() )
			{
				if ( m_iClip1 <= 0 )
				{
					ToggleIronSights();
				}
			}
			else if ( !HasPrimaryAmmo() )
			{
				ToggleIronSights();
			}
		}

		if ( IsActivityAvailable( ACT_VM_IDLE_TO_IS ) )
		{
			bool bSticky = pPlayer->m_bIronSightsSticky;
			if ( pPlayer->m_afButtonPressed & IN_ATTACK2 )
			{
				if ( bSticky || !InIronsights() )
				{
					ToggleIronSights();
				}
			}
#ifdef CLIENT_DLL
			if ( !bSticky && ( pPlayer->m_afButtonReleased & IN_ATTACK2 ) )
			{
				if ( InIronsights() )
				{
					ToggleIronSights();
				}
			}
#line 312
#else
			if ( !bSticky && ( pPlayer->m_afButtonReleased & IN_ATTACK2 ) && InIronsights() )
			{
				ToggleIronSights();
			}
#endif
		}

#ifndef CLIENT_DLL
		if ( GetWeaponID() == WEAPON_CROSSBOW && !pPlayer->m_bIronSightsClassicZoom && InIronsightTransition() && g_pGameRules && !g_pGameRules->IsMultiplayer() )
		{
			float flRemaining = GetIronsightTransitionRemainingTime();
			if ( m_bIronSights && flRemaining < GetBlackMesaWpnData().m_flFovZoomSpeed * 0.5 && !m_bIronSightsScopePostprocess )
			{
				m_bIronSightsScopePostprocess = true;
				pPlayer->SetFOV( this, (int)GetBlackMesaWpnData().m_flFovZoomIronsight, flRemaining );
				pPlayer->ShowCrosshair( false );
			}
			else if ( !m_bIronSights && m_bIronSightsScopePostprocess )
			{
				m_bIronSightsScopePostprocess = false;
				pPlayer->SetFOV( this, 0, GetBlackMesaWpnData().m_flFovZoomSpeed * 0.5f );
				pPlayer->ShowCrosshair( true );
			}
		}
#endif
	}

	BaseClass::ItemPostFrame();
}

bool CBlackMesaBaseWeaponIronSights::SkipAnimations( void ) const
{
	return false;
}
