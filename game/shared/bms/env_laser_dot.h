//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Laser dot that rockets (RPG, TOW) home in on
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

	static CEnvLaserDot *Create( const Vector &origin, CBaseEntity *pOwner );

	virtual void Precache( void );
	virtual int ObjectCaps( void ) { return ( BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_DONT_SAVE; }

	virtual void Update( CBaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal );

	CBaseEntity *GetTargetEntity( void ) { return m_hTargetEnt; }

protected:
	Vector		m_vecNormal;
	EHANDLE		m_hTargetEnt;
};

#endif // !CLIENT_DLL

#endif // ENV_LASER_DOT_H
