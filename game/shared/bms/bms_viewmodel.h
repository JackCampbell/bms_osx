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
#define CBlackMesaBaseWeapon C_BlackMesaBaseWeapon
#define CBlackMesaPlayer C_BlackMesaPlayer
class CBlackMesaPlayer;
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
#ifndef CLIENT_DLL
	void			AddBodygroupOverride( string_t iszBodygroup, int iValue );	// from the player model's settings; multiplayer only

private:
	CCopyableUtlVector< SBodygroupOverride >	m_BodygroupOverrides;
	bool			m_bBodygroupOverridesApplied;
#endif
#ifdef CLIENT_DLL
	virtual CStudioHdr	*OnNewModel( void );
	virtual bool	ShouldPredict( void );
	virtual void	ProcessMuzzleFlashEvent( void );
	virtual bool	UnknownVirtual42( VarMapEntry_t *pEntry = NULL );	// false = leave this variable alone when restoring networked values

	void			ResetGunLowering( void );
	void			CalcGunLowering( CBlackMesaPlayer *pPlayer, CBlackMesaBaseWeapon *pWeapon, QAngle &angles );

	int				GetMuzzleAttachment( void ) const	{ return m_iMuzzleAttachment; }
	int				GetEjectBrassAttachment( void ) const	{ return m_iEjectBrassAttachment; }

private:
	float			m_flGunLowerAngle;
	int				m_iMuzzleAttachment;
	int				m_iEjectBrassAttachment;
#endif
};

#endif // BMS_VIEWMODEL_H
