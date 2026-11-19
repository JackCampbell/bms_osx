//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Black Mesa player.
//
//=============================================================================//

#ifndef C_BMS_PLAYER_H
#define C_BMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

class C_BasePlayer;

// The local player, or the player it is spectating in first person.
C_BasePlayer *GetLocalOrObservedPlayer( void );

#endif // C_BMS_PLAYER_H
