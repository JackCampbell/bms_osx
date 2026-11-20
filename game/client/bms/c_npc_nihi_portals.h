//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Nihilanth's portals.
//
//=============================================================================//

#ifndef C_NPC_NIHI_PORTALS_H
#define C_NPC_NIHI_PORTALS_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseanimating.h"

class C_NihiPortalsBase : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_NihiPortalsBase, C_BaseAnimating );
	DECLARE_CLIENTCLASS();

	C_NihiPortalsBase();
	virtual ~C_NihiPortalsBase();

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual int		DrawModel( int flags );

	// Draws the portal itself; derived portals call it when they want the surface.
	virtual int		DrawPortal( int flags );

protected:
	int				m_nState;
	float			m_fTimeToActivate;
	float			m_fTimeToDie;
	bool			m_bLightNeeded;
};

#endif // C_NPC_NIHI_PORTALS_H
