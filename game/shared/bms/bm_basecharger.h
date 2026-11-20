//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the wall-mounted health and HEV chargers
//
//=============================================================================//

#ifndef BM_BASECHARGER_H
#define BM_BASECHARGER_H
#ifdef _WIN32
#pragma once
#endif

#ifndef CLIENT_DLL

#include "baseanimating.h"

class CBaseCharger : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBaseCharger, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CBaseCharger();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual bool	KeyValue( const char *szKeyName, const char *szValue );
	virtual void	Activate( void );
	virtual int		ObjectCaps( void );
	virtual void	OnRestore( void );
	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	virtual void	ChargeSound( void ) {}
	virtual void	DenySound( void ) {}
	virtual void	SelectModel( void ) {}
	virtual bool	ChargeEntity( CBaseEntity *pEntity ) { return false; }

	bool			UseCleanSkin( void ) const;
	bool			HasCharge( void ) const;
	void			ChargeDecrement( float flAmount );
	void			StartCharging( void );
	void			StopCharging( void );
	void			SetContinousUse( void );
	void			SetImpuseUse( void );
	void			TurnOn( void );
	void			TurnOff( void );
	void			IncrementResetCounter( void );

	void			InputDisable( inputdata_t &inputdata );
	void			InputEnable( inputdata_t &inputdata );
	void			InputFill( inputdata_t &inputdata );

protected:
	bool			m_bCharging;
	float			m_flNextUse;
	float			m_flInitialCharge;
	int				m_iModel;
	COutputEvent	m_OnEmpty;
	COutputEvent	m_OnUse;
	COutputEvent	m_OnTurnOn;
	COutputEvent	m_OnTurnOff;
	CNetworkVar( float, m_flCharge );
	CNetworkVar( int, m_iResetCounter );
	CNetworkVar( int, m_iAdditonalObjectCaps );
	CNetworkVar( bool, m_bOn );
	CNetworkVar( float, m_flChargeRate );
};

#else

#include "c_baseanimating.h"

#define CBaseCharger C_BaseCharger

class C_BaseCharger : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_BaseCharger, C_BaseAnimating );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_BaseCharger();

	virtual int		ObjectCaps( void );
	virtual void	OnRestore( void );
	virtual void	PostDataUpdate( DataUpdateType_t updateType );
	virtual void	UpdateClientSideAnimation( void );

	virtual float	GetFullChargeCycle( void ) { return 0.0f; }
	virtual float	GetEmptyChargeCycle( void ) { return 0.0f; }

	float			GetCycleForCharge( float flCharge );

protected:
	int				m_iLastResetCounter;
	CNetworkVar( float, m_flCharge );
	CNetworkVar( int, m_iResetCounter );
	CNetworkVar( int, m_iAdditonalObjectCaps );
	CNetworkVar( unsigned char, m_bOn );
	CNetworkVar( float, m_flChargeRate );
};

#endif // !CLIENT_DLL

#endif // BM_BASECHARGER_H
