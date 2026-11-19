//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Interface between the tram's func_tracktrain and its control screen.
//
//=============================================================================//

#ifndef ENV_TRAM_SCREEN_H
#define ENV_TRAM_SCREEN_H
#ifdef _WIN32
#pragma once
#endif

class CBaseEntity;

abstract_class CTramScreenListener
{
public:
	virtual void OnControlChangeState( bool bEnabled ) = 0;
	virtual bool OnTramControls( CBaseEntity *pActivator ) = 0;
};

#endif // ENV_TRAM_SCREEN_H
