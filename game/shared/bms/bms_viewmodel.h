//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa view model
//
//=============================================================================//

#ifndef BMS_VIEWMODEL_H
#define BMS_VIEWMODEL_H
#ifdef _WIN32
#pragma once
#endif

#include "baseviewmodel_shared.h"
#include "bms_shareddefs.h"

#ifdef CLIENT_DLL
#define CBlackMesaViewModel C_BlackMesaViewModel
#endif

class CBlackMesaBaseWeapon;

class CBlackMesaViewModel : public CBaseViewModel
{
public:
	DECLARE_CLASS( CBlackMesaViewModel, CBaseViewModel );
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	CBlackMesaViewModel();
	virtual ~CBlackMesaViewModel();

	virtual void	OnRestore( void );
	virtual void	SetWeaponModel( const char *pszModelname, CBaseCombatWeapon *weapon );
	virtual void	CalcViewModelView( CBasePlayer *owner, const Vector &eyePosition, const QAngle &eyeAngles );

	CBlackMesaBaseWeapon	*GetBlackMesaWeapon( void );
	void			AddBodygroupOverride( string_t iszBodygroup, int iValue );

private:
	CCopyableUtlVector< SBodygroupOverride >	m_BodygroupOverrides;
	bool			m_bBodygroupOverridesApplied;
};

#endif // BMS_VIEWMODEL_H
