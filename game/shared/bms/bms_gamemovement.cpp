//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa player movement
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_jump_height( "sv_jump_height", "45", FCVAR_REPLICATED );
ConVar sv_jump_height_crouch( "sv_jump_height_crouch", "45", FCVAR_REPLICATED );
ConVar sv_long_jump_min_horizontal_speed_required( "sv_long_jump_min_horizontal_speed_required", "50", FCVAR_REPLICATED );
ConVar sv_long_jump_vertical_speed_threshold( "sv_long_jump_vertical_speed_threshold", "1", FCVAR_REPLICATED );
ConVar sv_long_jump_horizontal_speed( "sv_long_jump_horizontal_speed", "100", FCVAR_REPLICATED );
ConVar sv_long_jump_timeperiod( "sv_long_jump_timeperiod", "400", FCVAR_REPLICATED, " Long Jump timeperiod in ms" );
ConVar sv_long_jump_manacost( "sv_long_jump_manacost", "30", FCVAR_REPLICATED, " Long Jump mana cost" );
ConVar sv_double_jump_manacost( "sv_double_jump_manacost", "0", FCVAR_REPLICATED, " Double Jump mana cost" );
ConVar sv_long_jump_charge_rate( "sv_long_jump_charge_rate", "10", FCVAR_REPLICATED, " sv_long_jump_charge_rate" );
ConVar sv_long_jump_height( "sv_long_jump_height", "10", FCVAR_REPLICATED );
ConVar sv_long_jump_hold( "sv_long_jump_hold", "0", FCVAR_REPLICATED );
ConVar debug_viewpunch_damping( "sv_viewpunch_damping", "9", FCVAR_REPLICATED );
ConVar debug_viewpunch_spring_constant( "sv_viewpunch_spring_constant", "65", FCVAR_REPLICATED );
ConVar bm_avoidteammates( "bm_avoidteammates", "1", FCVAR_REPLICATED|FCVAR_CHEAT, "Controls how teammates interact when colliding.\n  0: Teammates block each other\n  1: Teammates pass through each other, but push each other away (default)" );
ConVar sv_jump_long_enabled( "sv_jump_long_enabled", "1", FCVAR_REPLICATED );
ConVar sv_jump_double_enabled( "sv_jump_double_enabled", "1", FCVAR_REPLICATED );
ConVar dev_I_believe_I_can_FLY( "dev_I_believe_I_can_FLY", "0", FCVAR_REPLICATED|FCVAR_CHEAT );
ConVar sv_jump_height_double( "sv_jump_height_double", "20", FCVAR_REPLICATED );
ConVar sv_airboost_height( "sv_airboost_height", "21", FCVAR_REPLICATED );
ConVar sv_airboost_jump_forward_speed( "sv_airboost_jump_forward_speed", "360", FCVAR_REPLICATED );
ConVar sv_airboost_jump_original_speed_mod( "sv_airboost_jump_original_speed_mod", "0.25", FCVAR_REPLICATED );
ConVar sv_air_jump_delay( "sv_air_jump_delay", "0.2", FCVAR_REPLICATED );
