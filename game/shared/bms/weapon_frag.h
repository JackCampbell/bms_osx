//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Frag grenade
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

	virtual void	Precache( void )
	{
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_FRAG ) );
		BaseClass::Precache();
	}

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

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		return BaseClass::Holster( pSwitchingTo );
	}

	virtual bool	Deploy( void )
	{
		return BaseClass::Deploy();
	}

	virtual void	PrimaryAttack( void )
	{
		BaseClass::PrimaryAttack();
	}

	virtual void	SecondaryAttack( void )
	{
		BaseClass::SecondaryAttack();
	}

	virtual void	ItemPostFrame( void )
	{
		BaseClass::ItemPostFrame();
	}

	virtual void	UpdateOnRemove( void )
	{
		BaseClass::UpdateOnRemove();
	}

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );
#endif

	float			GetFuseTime( void ) const;

#ifndef CLIENT_DLL
	friend class CBlackMesaPlayer;
#endif

private:
	float			m_flFuseTime;
	CNetworkVar( bool, m_bIsThrowing );
	CNetworkVar( float, m_flPrimeTime );
};

#endif // WEAPON_FRAG_H
