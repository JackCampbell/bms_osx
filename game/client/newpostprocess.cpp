//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's screen-space post processing (god rays, xog fog).
//
//=============================================================================//

#include "cbase.h"
#include "newpostprocess.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar np_active( "np_active", "1", FCVAR_HIDDEN );
ConVar np_quality( "np_quality", "1", 0, "0: OFF 1: ON" );
ConVar np_gr_quality( "np_gr_quality", "2", FCVAR_ARCHIVE, "0: OFF 1: SunOlny 2: SunAndLocalLights", true, 0.0f, true, 2.0f );
ConVar np_gr_quality_sample_count( "np_gr_quality_sample_count", "3", FCVAR_ARCHIVE, "0: 8 1: 16 2: 32 3: 64 4: 128", true, 0.0f, true, 4.0f );
ConVar np_gr_quality_pass_count( "np_gr_quality_pass_count", "1", FCVAR_ARCHIVE, "1-4", true, 1.0f, true, 4.0f );
ConVar np_gr_override( "np_gr_override", "0", 0 );
ConVar np_gr_override_angles( "np_gr_override_angles", "0", 0 );
ConVar np_gr_angles( "np_gr_angles", "55 75 0", 0 );
ConVar np_gr_pushbackdistance( "np_gr_pushbackdistance", "5000", 0 );
ConVar np_gr_density( "np_gr_density", "1.0", 0, "Controls the length of rays/volumetric shadows. 1.0 should work in 99% cases. Good value range is 0.5 to 1.5" );
ConVar np_gr_weight( "np_gr_weight", "1.0", 0, "Controls the intensity of volumetric shadow. Blocking of rays by geometry. good values 0.1 - 10.0" );
ConVar np_gr_decay( "np_gr_decay", "1.0", FCVAR_HIDDEN, "NOT being used" );
ConVar np_gr_exposure( "np_gr_exposure", "2.0", 0, "Controls the intensity of Rays during blending pass with main scene 2.0 is a good start. Good values are 1.0 - 10.0" );
ConVar np_gr_distfactor( "np_gr_distfactor", "1.0", 0, "Controls the falloff of rays / length. 1.0f is a good starting value increase or decrease in the increments of 0.1. 0.0 will make the rays dissappear only disk will be rendererd." );
ConVar np_gr_radius( "np_gr_radius", "0.02", 0, "Radius of Disk/circle of sun in texturespace. 1.0 will be full screen 0.5 is half screen etc" );
ConVar np_gr_inner( "np_gr_inner", "0.8", 0, "Used to control the thickness of circumference. % of radius used as inner circle radius. ( np_gr_radius * np_gr_inner = inner circle radius ). " );
ConVar np_gr_col_inner( "np_gr_col_inner", "128 200 255 255", 0 );
ConVar np_gr_col_outer( "np_gr_col_outer", "255 255 164 255", 0 );
ConVar np_gr_col_rays( "np_gr_col_rays", "200 200 255 255", 0 );
ConVar np_FPS_Indicator_enabled( "np_FPS_Indicator_enabled", "0", 0 );
ConVar np_xog_pass_before_godrays( "np_xog_pass_before_godrays", "1", 0 );
ConVar np_xog_debug_rt_on( "np_xog_debug_rt_on", "0", 0 );
ConVar np_xog_vol_check_threshold( "np_xog_vol_check_threshold", "10", 0 );
static ConVar np_xog_debug_vol_force_inside( "np_xog_debug_vol_force_inside", "0", 0 );
ConVar np_xbowscope_quality( "np_xbowscope_quality", "2", 0, "(0-2)", true, 0.0f, true, 2.0f );
ConVar np_xbowscope_size( "np_xbowscope_size", "1.0", 0, "(0-1)" );
ConVar np_xbowscope_offset( "np_xbowscope_offset", "0.0 0.0", 0, "offset from center in screen space" );

CNewPostProcess g_NewPostProcess;

static void np_xog_debug_show_all( const CCommand &args );
static ConCommand np_xog_debug_show_all_command( "np_xog_debug_show_all", np_xog_debug_show_all, "", FCVAR_CHEAT );

bool CNewPostProcess::Init()
{
	DevMsg( "CNewPostProcess::Init\n" );
	return true;
}

void CNewPostProcess::PostInit()
{
	DevMsg( "CNewPostProcess::PostInit\n" );
}

void CNewPostProcess::LevelInitPostEntity()
{
	DevMsg( "CNewPostProcess::LevelInitPostEntity\n" );
}

void CNewPostProcess::LevelShutdownPreEntity()
{
	DevMsg( "CNewPostProcess::LevelShutdownPreEntity\n" );
}

void CNewPostProcess::Shutdown()
{
	DevMsg( "CNewPostProcess::Shutdown\n" );
}
