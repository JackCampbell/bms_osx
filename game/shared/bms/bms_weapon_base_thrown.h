//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa thrown weapons.
//
//=============================================================================//

#ifndef BMS_WEAPON_BASE_THROWN_H
#define BMS_WEAPON_BASE_THROWN_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#define CBlackMesaBaseWeaponThrown C_BlackMesaBaseWeaponThrown
#endif

class CBlackMesaBaseWeaponThrown : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CBlackMesaBaseWeaponThrown, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	CBlackMesaBaseWeaponThrown();

	virtual bool	Deploy( void );
	virtual void	ItemPostFrame( void );
	virtual void	WeaponIdle( void );
	virtual bool	Reload( void );
	virtual bool	CanLower( void );

	void			SetNextReload( float flTime );		// call after throwing; the next one is drawn at this time

protected:
	CNetworkVar( float, m_flNextReload );				// FLT_MAX = nothing to draw
};

#endif // BMS_WEAPON_BASE_THROWN_H
