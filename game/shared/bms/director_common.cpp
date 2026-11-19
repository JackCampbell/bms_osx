//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Settings shared by the co-op director on client and server.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar coop( "mp_coop", "0", FCVAR_NOTIFY | FCVAR_REPLICATED, " 0 - off\n 1 - survival", true, 0.0f, true, 1.0f );
