//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer kill streak tracking and announcements.
//
//=============================================================================//

#ifndef BM_KILLSTREAK_ANNOUNCER_H
#define BM_KILLSTREAK_ANNOUNCER_H
#ifdef _WIN32
#pragma once
#endif

class CBlackMesaKillStreaks
{
public:
	void			ClearAllKillStreaks( void );
	void			Reset( void );
};

CBlackMesaKillStreaks *BlackMesaKillStreaksSystem( void );

#endif // BM_KILLSTREAK_ANNOUNCER_H
