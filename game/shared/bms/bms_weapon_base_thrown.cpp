//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa thrown weapons.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#else
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( BlackMesaBaseWeaponThrown, DT_BlackMesaBaseWeaponThrown )

BEGIN_NETWORK_TABLE( CBlackMesaBaseWeaponThrown, DT_BlackMesaBaseWeaponThrown )
#ifdef CLIENT_DLL
	RecvPropFloat( RECVINFO( m_flNextReload ) ),
#else
	SendPropFloat( SENDINFO( m_flNextReload ) ),
#endif
END_NETWORK_TABLE()

BEGIN_DATADESC( CBlackMesaBaseWeaponThrown )
#ifndef CLIENT_DLL
	DEFINE_FIELD( m_flNextReload, FIELD_FLOAT ),
#endif
END_DATADESC()

BEGIN_PREDICTION_DATA( CBlackMesaBaseWeaponThrown )
#ifdef CLIENT_DLL
	DEFINE_PRED_FIELD( m_flNextReload, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
#endif
END_PREDICTION_DATA()

bool CBlackMesaBaseWeaponThrown::CanLower( void )
{
	return false;
}

void CBlackMesaBaseWeaponThrown::ItemPostFrame( void )
{
	if ( m_flNextReload <= gpGlobals->curtime )
	{
		if ( !Reload() && !HasAmmo() )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer && pPlayer->SwitchToNextBestWeapon( this ) )
			{
				pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );
				return;
			}
		}
	}

	BaseClass::ItemPostFrame();
}

void CBlackMesaBaseWeaponThrown::WeaponIdle( void )
{
	if ( m_flNextReload < FLT_MAX )
		return;

	BaseClass::WeaponIdle();
}

bool CBlackMesaBaseWeaponThrown::Deploy( void )
{
	bool bRet = BaseClass::Deploy();
	if ( bRet )
	{
		m_flNextReload = FLT_MAX;
	}

	return bRet;
}

bool CBlackMesaBaseWeaponThrown::Reload( void )
{
#ifdef CLIENT_DLL
	if ( !HasPrimaryAmmo() )
		return false;

	if ( m_flNextReload <= gpGlobals->curtime )
	{
		SendWeaponAnimResetAttack( IsActivityAvailable( ACT_VM_RELOAD ) ? ACT_VM_RELOAD : ACT_VM_DRAW, 0 );
		m_flNextReload = FLT_MAX;
		return true;
	}

	return false;
#else
	bool bRet = HasPrimaryAmmo();
	if ( bRet )
	{
		if ( m_flNextReload <= gpGlobals->curtime )
		{
			SendWeaponAnimResetAttack( IsActivityAvailable( ACT_VM_RELOAD ) ? ACT_VM_RELOAD : ACT_VM_DRAW, 0 );
			m_flNextReload = FLT_MAX;
		}
		else
		{
			bRet = false;
		}
	}

	return bRet;
#endif
}

CBlackMesaBaseWeaponThrown::CBlackMesaBaseWeaponThrown()
{
	m_flNextReload = FLT_MAX;
}

void CBlackMesaBaseWeaponThrown::SetNextReload( float flTime )
{
	m_flNextReload = flTime;
}
