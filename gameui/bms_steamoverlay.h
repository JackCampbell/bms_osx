//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: Steam overlay helpers for the workshop pages
//
//=============================================================================//

#ifndef BMS_STEAMOVERLAY_H
#define BMS_STEAMOVERLAY_H
#ifdef _WIN32
#pragma once
#endif

#include "steam/steam_api.h"

inline bool BMS_IsSteamOverlayAvailable()
{
	return steamapicontext && steamapicontext->SteamUser() && steamapicontext->SteamUtils() && steamapicontext->SteamFriends() &&
		steamapicontext->SteamUtils()->IsOverlayEnabled();
}

inline EUniverse BMS_GetSteamUniverse()
{
	if ( !steamapicontext || !steamapicontext->SteamUtils() )
		return k_EUniverseInvalid;

	return steamapicontext->SteamUtils()->GetConnectedUniverse();
}

#endif // BMS_STEAMOVERLAY_H
