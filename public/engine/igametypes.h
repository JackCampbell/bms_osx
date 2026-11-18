//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Game types / game modes interface exposed by the engine (VENGINE_GAMETYPES_VERSION001)
//
//===========================================================================//

#ifndef IGAMETYPES_H
#define IGAMETYPES_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"

#define VENGINE_GAMETYPES_VERSION "VENGINE_GAMETYPES_VERSION001"

abstract_class IGameTypes
{
public:
	virtual ~IGameTypes() {}

	// Loads the game type definitions; force reloads them
	virtual bool Initialize( bool force = false ) = 0;
};

extern IGameTypes *g_pGameTypes;

#endif // IGAMETYPES_H
