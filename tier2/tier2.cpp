//===== Copyright (c) 2005-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: A higher level link library for general use in the game and tools.
//
//=============================================================================//

#include <tier2/tier2.h>
#include "tier0/dbg.h"
#include "tier2/resourceprecacher.h"
#include "datacache/iprecachesystem.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
// Used by the resource system for fast resource frame counter
//-----------------------------------------------------------------------------
#if defined( LINUX ) && defined( __i386__ )
// GCC 4.8 emits these globals in reverse order. The retail frame counter
// immediately precedes the five precacher pointers in .bss.
CBaseResourcePrecacher *CBaseResourcePrecacher::sm_pFirst[PRECACHE_SYSTEM_COUNT] = { 0 };
uint32 g_nResourceFrameCount;
#else
uint32 g_nResourceFrameCount;
CBaseResourcePrecacher *CBaseResourcePrecacher::sm_pFirst[PRECACHE_SYSTEM_COUNT] = { 0 };
#endif
static bool s_bPrecachesRegistered;


//-----------------------------------------------------------------------------
// Registers all resource precachers (created by PRECACHE_ macros) with precache system
//-----------------------------------------------------------------------------
void CBaseResourcePrecacher::RegisterAll()
{
	for ( int iSystem = 0; iSystem < PRECACHE_SYSTEM_COUNT; iSystem++ )
	{
		g_pPrecacheSystem->Register( sm_pFirst[iSystem], (PrecacheSystem_t) iSystem );
	}
}


//-----------------------------------------------------------------------------
// Call this to connect to all tier 2 libraries.
// It's up to the caller to check the globals it cares about to see if ones are missing
//-----------------------------------------------------------------------------
void ConnectTier2Libraries( CreateInterfaceFn *pFactoryList, int nFactoryCount )
{
	if ( g_pPrecacheSystem && !s_bPrecachesRegistered )
	{
		// Make all the PRECACHE_ macros register w/precache system now that it's connected
		CBaseResourcePrecacher::RegisterAll(); 
		s_bPrecachesRegistered = true;
	}
}

void DisconnectTier2Libraries()
{
}
