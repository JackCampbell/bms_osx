//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gluon gun
//
//=============================================================================//

#ifndef WEAPON_GLUON_SHARED_H
#define WEAPON_GLUON_SHARED_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#define CWeapon_Gluon C_Weapon_Gluon
#endif

enum GluonFireState_t
{
	GLUON_FIRE_OFF = 0,
	GLUON_FIRE_STARTUP,
	GLUON_FIRE_CHARGING,
};

class CWeapon_Gluon : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Gluon, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Gluon();

	virtual int		GetWeaponID( void ) const;
	virtual const Vector &GetBulletSpread( WeaponAttackMode_t mode ) const;
	virtual void	ItemPostFrame( void );
	virtual void	PrimaryAttack( void );
	virtual void	SecondaryAttack( void );
	virtual void	Drop( const Vector &vecVelocity );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual void	Precache( void );
#ifndef CLIENT_DLL
	virtual void	Delete( void );
#endif

	void			PrecacheGluonParticle( const char *pszName );
	void			PrecacheGluonParticleWithCharge( const char *pszName );
	void			CancelPrimaryAttack( void );
	bool			IsFireState( int iState ) const;
	bool			FireGluonBeam( void );
	void			WeaponPerformGluonTrace( CBlackMesaPlayer *pPlayer, trace_t &tr );

#ifndef CLIENT_DLL
	void			SetRadiationChargeState( bool bCharged );
	void			ResetGluonAmmo( void );
	void			TakeGluonAmmo( void );
	void			CancelPrimaryAttack_DLL( void );
	void			UpdateAmmoTake( void );
	void			PerformBeamDamage( trace_t &tr, float flDamage );
	void			FireGluonBeam_DLL( CBlackMesaPlayer *pPlayer );
	void			WeaponPerformGluonTrace_DLL( Vector &vecStart, Vector &vecEnd, Vector &vecDir );
#endif

protected:
	CNetworkVar( int, m_iFiringState );
	CNetworkVar( float, m_flStartFireTime );
	CNetworkVar( bool, m_bHitSomething );
	CNetworkVar( bool, m_bIsChargedByRadiation );
#ifndef CLIENT_DLL
	float			m_flNextDamageTime;
	float			m_flNextAmmoTake;
	float			m_flAmmoTakeAccum;
#endif
};

#endif // WEAPON_GLUON_SHARED_H
