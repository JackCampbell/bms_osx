//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa melee weapons.
//
//=============================================================================//

#ifndef BMS_WEAPON_BASE_MELEE_H
#define BMS_WEAPON_BASE_MELEE_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#define CBlackMesaBaseWeaponMelee C_BlackMesaBaseWeaponMelee
#endif

class CBlackMesaBaseWeaponMelee : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CBlackMesaBaseWeaponMelee, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
#ifndef CLIENT_DLL
	DECLARE_PREDICTABLE();
#endif
#line 25

	CBlackMesaBaseWeaponMelee();

	virtual void	ItemPostFrame( void );
	virtual void	PrimaryAttack( void );
	virtual float	GetFireRate( WeaponAttackMode_t mode ) const;
	virtual bool	IsMeleeWeapon( void ) const;
	virtual float	GetMeleeDamage( WeaponAttackMode_t mode ) const;
	virtual float	GetMeleeRange( WeaponAttackMode_t mode ) const;
	virtual float	GetMeleeForce( WeaponAttackMode_t mode ) const;

	// The whole attack: trace, damage, sound, view kick and the time of the next swing
	virtual void	Swing( WeaponAttackMode_t mode );

protected:
	bool			m_bMeleeHit;
};

#endif // BMS_WEAPON_BASE_MELEE_H
