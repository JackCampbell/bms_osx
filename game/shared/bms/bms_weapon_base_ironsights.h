//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa weapons with an iron sights mode.
//
//=============================================================================//

#ifndef BMS_WEAPON_BASE_IRONSIGHTS_H
#define BMS_WEAPON_BASE_IRONSIGHTS_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_weapon_base.h"
#include "util_shared.h"

#ifdef CLIENT_DLL
#define CBlackMesaBaseWeaponIronSights C_BlackMesaBaseWeaponIronSights
#endif

class CBlackMesaBaseWeaponIronSights : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CBlackMesaBaseWeaponIronSights, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
#ifndef CLIENT_DLL
	DECLARE_DATADESC();
#endif

	CBlackMesaBaseWeaponIronSights();

	virtual bool	CanHolster( void ) const;
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual bool	ReloadOrSwitchWeapons( void );
	virtual void	ItemPostFrame( void );
	virtual bool	Reload( void );
	virtual Activity GetPrimaryAttackActivity( void );
	virtual Activity GetSecondaryAttackActivity( void );
	virtual bool	CanLower( void );
	virtual bool	InIronsights( void ) const;
	virtual bool	InIronsightsScopePostprocess( void ) const;
	virtual bool	InIronsightTransition( void ) const;
	virtual float	GetIronsightTransitionDuration( void ) const;
	virtual float	GetIronsightTransitionRemainingTime( void ) const;
	virtual Activity GetIdleActivity( void ) const;
	virtual bool	ShouldFidget( void );

	virtual Activity GetISToggleActivity( void ) const;
	virtual void	WeaponSound( WeaponSound_t sound_type, float soundtime );
	virtual bool	IronSightsEnabled( void ) const;
	virtual bool	SkipAnimations( void ) const;

	void			ToggleIronSights( void );

protected:
	CNetworkVar( bool, m_bIronSights );
	CNetworkVar( bool, m_bIronSightsScopePostprocess );
	CNetworkVarEmbedded( CountdownTimer, m_IronsightTransitionTimer );
};

#endif // BMS_WEAPON_BASE_IRONSIGHTS_H
