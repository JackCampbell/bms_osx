//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Forces turbo physics on during the inbound tram ride
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sv_turbophysics;

class CInboundTramHack : public CAutoGameSystem
{
public:
	virtual void LevelInitPreEntity()
	{
		sv_turbophysics.SetValue( !Q_strncmp( STRING( gpGlobals->mapname ), "bm_c0a0", 7 ) );
	}
};

CInboundTramHack g_InboundTramHack;
