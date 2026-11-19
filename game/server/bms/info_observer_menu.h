//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Observer camera positions for the main menu backgrounds
//
//=============================================================================//

#ifndef INFO_OBSERVER_MENU_H
#define INFO_OBSERVER_MENU_H
#ifdef _WIN32
#pragma once
#endif

class CInfoObserverMenu : public CBaseEntity
{
public:
	DECLARE_CLASS( CInfoObserverMenu, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	virtual int UpdateTransmitState();

	int m_iObserverId;
};

#endif // INFO_OBSERVER_MENU_H
