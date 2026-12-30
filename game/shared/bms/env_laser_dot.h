//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Laser dot of the RPG (rockets steer to it) and of the func_tow launcher (for show: TOWs fly straight)
//
//=============================================================================//

#ifndef ENV_LASER_DOT_H
#define ENV_LASER_DOT_H
#ifdef _WIN32
#pragma once
#endif

#ifndef CLIENT_DLL

DECLARE_AUTO_LIST( iRocketTargetAutoList );

class CEnvLaserDot : public CBaseEntity, public iRocketTargetAutoList
{
public:
	DECLARE_CLASS( CEnvLaserDot, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CEnvLaserDot();
	virtual ~CEnvLaserDot() {}

	static CEnvLaserDot *Create( const Vector &origin, CBaseEntity *pOwner );

	virtual void Precache( void );
	virtual int ObjectCaps( void ) { return ( BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_DONT_SAVE; }

	virtual void Update( CBaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal );

	// What the laser is pointing at. No Black Mesa code asks: rockets steer to the dot itself.
	CBaseEntity *GetTargetEntity( void ) { return m_hTargetEnt; }

protected:
	Vector		m_vecNormal;
	EHANDLE		m_hTargetEnt;
};

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

#include "materialsystem/MaterialSystemUtil.h"

#define CEnvLaserDot C_EnvLaserDot

class C_EnvLaserDot : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_EnvLaserDot, C_BaseEntity );
	DECLARE_CLIENTCLASS();
	DECLARE_DATADESC();

	C_EnvLaserDot();
	virtual ~C_EnvLaserDot() {}

	virtual int ObjectCaps( void ) { return ( BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_DONT_SAVE; }

	virtual bool	ShouldDraw( void );
	virtual bool	IsTransparent( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual int		DrawModel( int flags );

	virtual void Update( C_BaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal );

	C_BaseEntity *GetTargetEntity( void ) { return m_hTargetEnt; }

protected:
	Vector		m_vecNormal;
	EHANDLE		m_hTargetEnt;

	CMaterialReference	m_hSpriteMaterial;
};

#endif // CLIENT_DLL

#endif // ENV_LASER_DOT_H
