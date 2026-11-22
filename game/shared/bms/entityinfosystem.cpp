//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Developer overlay showing how many edicts the server is using.
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "igamesystem.h"
#include "gamerules.h"
#include "con_nprint.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
#define ENTITY_INFO_MAX_EDICTS	3600

void BlackMesa_EDS_Display_Changed( IConVar *pConVar, const char *pOldString, float flOldValue )
{
	if ( flOldValue > 0.0f )
	{
		ConVar *pDeveloper = cvar->FindVar( "developer" );
		if ( pDeveloper )
		{
			pDeveloper->SetValue( 1 );
		}
	}
}

ConVar bm_eds_display( "bm_eds_display", "0", FCVAR_REPLICATED, "Displays the entity report system.", BlackMesa_EDS_Display_Changed );
ConVar bm_eds_crash( "bm_eds_crash", "0", FCVAR_REPLICATED );

class CEntityInformationSystem : public CAutoGameSystemPerFrame
{
public:
	CEntityInformationSystem() : CAutoGameSystemPerFrame( NULL ) {}

	virtual char const *Name() { return "EntityInfoServer"; }
	virtual void FrameUpdatePreEntityThink();
};

static CEntityInformationSystem s_EntityInformationSystem;

void CEntityInformationSystem::FrameUpdatePreEntityThink()
{
	if ( !bm_eds_display.GetBool() )
		return;

	if ( !developer.GetBool() )
		return;

	if ( g_pGameRules->IsMultiplayer() )
		return;

	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
	if ( !pPlayer )
		return;

	engine->Con_NPrintf( 10, "Server Entity Data" );

	int nEntities = gEntList.NumberOfEntities();
	if ( bm_eds_crash.GetBool() )
	{
		if ( nEntities >= ENTITY_INFO_MAX_EDICTS )
		{
			Error( "Aborting: %i Exceeds the allowed allocation of %i edicts \n", nEntities, ENTITY_INFO_MAX_EDICTS );
			*(int *)0 = 1;
		}
	}

	float flRed = RemapValClamped( nEntities - 3000, 0.0f, 600.0f, 0.0f, 1.0f );
	float flGreen = RemapValClamped( 3000 - nEntities, 0.0f, 1000.0f, 0.0f, 1.0f );
	float flBlue = RemapValClamped( 2000 - nEntities, 0.0f, 1000.0f, 0.0f, 1.0f );

#ifdef _MSC_VER
	con_nprint_t info;
	info.index = 11;
	info.time_to_live = 4.0f;
	info.color[0] = flRed;
	info.color[1] = flGreen;
	info.color[2] = flBlue;
	info.fixed_width_font = false;
#else
	con_nprint_t info = {};
	info.time_to_live = 4.0f;
	info.index = 11;
	info.color[0] = flRed;
	info.color[1] = flGreen;
	info.color[2] = flBlue;
#endif
	engine->Con_NXPrintf( &info, "%i out of %i. (%f%%)", nEntities, ENTITY_INFO_MAX_EDICTS, ( nEntities / (float)ENTITY_INFO_MAX_EDICTS ) * 100.0f );
}
#endif // !CLIENT_DLL
