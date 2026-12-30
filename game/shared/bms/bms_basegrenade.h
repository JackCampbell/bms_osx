//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Physics-driven and contact grenades
//
//=============================================================================//

#ifndef BMS_BASEGRENADE_H
#define BMS_BASEGRENADE_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_basedetenator.h"

// Hits only entities that the grenade's own collision group skips, and never other grenades or projectiles.
class CTraceFilterCollisionGrenades : public CTraceFilterEntitiesOnly
{
public:
	DECLARE_CLASS_NOBASE( CTraceFilterCollisionGrenades );

	CTraceFilterCollisionGrenades( const IHandleEntity *passentity, const IHandleEntity *passentity2 );

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask );

protected:
	const IHandleEntity *m_pPassEnt;
	const IHandleEntity *m_pPassEnt2;
};

#ifdef CLIENT_DLL

#define CBlackMesaBaseGrenade C_BlackMesaBaseGrenade

class C_BlackMesaBaseGrenade : public C_BlackMesaBaseDetonator
{
public:
	DECLARE_CLASS( C_BlackMesaBaseGrenade, C_BlackMesaBaseDetonator );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	C_BlackMesaBaseGrenade();
	virtual ~C_BlackMesaBaseGrenade() {}

	virtual void	OnDataChanged( DataUpdateType_t updateType );

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_vecVelocity );

protected:
	CNetworkVector( m_vInitialVelocity );
};

#else

class CBlackMesaBaseGrenade : public CBlackMesaBaseDetonator
{
public:
	DECLARE_CLASS( CBlackMesaBaseGrenade, CBlackMesaBaseDetonator );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CBlackMesaBaseGrenade();
	virtual ~CBlackMesaBaseGrenade();

	virtual void	Spawn( void );
	virtual int		OnTakeDamage( const CTakeDamageInfo &info );
	virtual void	VPhysicsUpdate( IPhysicsObject *pPhysics );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	PreInit( void );

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_vecVelocity );

protected:
	CNetworkVector( m_vInitialVelocity );
	bool			m_bInSolid;
	// Speed kept when it is stuck inside something and thrown back: 0.2 of it
	float			m_flCoefficientOfRestitution;
};

// Flies in an arc without physics and explodes on the first touch (MP5 grenade, mortar shell, spit)
class CBlackMesaBaseContactGrenade : public CBlackMesaBaseGrenade
{
public:
	DECLARE_CLASS( CBlackMesaBaseContactGrenade, CBlackMesaBaseGrenade );

	virtual void	Spawn( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
};

#endif // CLIENT_DLL

#endif // BMS_BASEGRENADE_H
