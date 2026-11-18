//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: the parts of C_BlackMesaPlayer (game/client/bms/c_bms_player.h, ccl-npc-weapons lane)
//			that the HUD files call; replace with that header once it exists.
//
//=============================================================================//

#ifndef HUD_BMS_PLAYER_H
#define HUD_BMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseplayer.h"

class C_BlackMesaPlayer : public C_BasePlayer
{
public:
	static C_BlackMesaPlayer *GetLocalBlackMesaPlayer();

	bool GetTeamColor( Color &clr );
};

#endif // HUD_BMS_PLAYER_H
