//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Portals the Nihilanth throws.
//
//=============================================================================//

#ifndef NPC_NIHI_PORTALS_H
#define NPC_NIHI_PORTALS_H
#ifdef _WIN32
#pragma once
#endif

#include "baseanimating.h"

class CNihiPortalsBase : public CBaseAnimating
{
	DECLARE_CLASS( CNihiPortalsBase, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

public:
	CNihiPortalsBase();
	~CNihiPortalsBase();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual Class_T	Classify( void );

	virtual void	MyThinkSleep( void );
	virtual void	MyThink( void );

	static int		GenerateNewBallID( void );
	static CNihiPortalsBase *Shoot( CBaseEntity *pOwner, Vector vecOrigin, QAngle angAngles, float flTimeToActivate, float flTimeToDie, bool bManualAwake, bool bLightNeeded );

	void			ManualAwake( float flDelay );
	void			UpdateFacingToTarget( CBaseEntity *pTarget );

protected:
	int				__ballID;
	float			m_bManualAwake;
	CNetworkVar( int, m_nState );
	CNetworkVar( float, m_fTimeToActivate );
	CNetworkVar( float, m_fTimeToDie );
	CNetworkVar( bool, m_bLightNeeded );
};

#endif // NPC_NIHI_PORTALS_H
