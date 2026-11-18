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

#ifdef CLIENT_DLL
#define CBlackMesaViewModel C_BlackMesaViewModel
#endif

// Retail sizeof is 1288; the members after CBaseViewModel (+0x4ec..+0x504) are not declared yet.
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
};

#endif // BMS_VIEWMODEL_H
