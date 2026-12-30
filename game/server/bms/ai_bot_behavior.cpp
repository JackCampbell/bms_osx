//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shared settings of the bot behaviors.
//
//=============================================================================//

#include "cbase.h"
#ifdef BMS_WIN32_SERVER
#include "ai_bot_attack_melee.h"
#include "ai_bot_dead.h"
#include "ai_bot_tactical_monitor.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar bm_bot_path_lookahead_range( "bm_bot_path_lookahead_range", "300", 0 );	// units, times the model scale

#ifdef BMS_WIN32_SERVER
#include "ai_bot_main_action.inl"
#endif
