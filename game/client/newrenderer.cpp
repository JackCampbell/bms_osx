//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred renderer: gbuffer lights, shadow maps and the
//			pools of code-created (dynamic) point and spot lights.
//
//=============================================================================//

#include "cbase.h"
#include "newrenderer.h"
#include "materialsystem/imaterialsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nr_debug_shadow_render_internal_disable( "nr_debug_shadow_render_internal_disable", "0", FCVAR_CHEAT, "" );
ConVar nr_dev_lights_quality_override( "nr_dev_lights_quality_override", "0", 0, "0-1" );
ConVar nr_dev_gb_debug_type( "nr_dev_gb_debug_type", "4", 0, "(0-4)  0:DepthOnly 1:GBuffer_Fast 2:GBuffer_Fast2 3:GBuffer_Fast3 4:Gbuffer_Slow", true, 0.0f, true, 4.0f );
ConVar nr_dev_gb_quality( "nr_dev_gb_quality", "2", 0, "(0-2)", true, 0.0f, true, 2.0f );
ConVar nr_dev_lb_quality( "nr_dev_lb_quality", "1", 0, "(0-2)", true, 0.0f, true, 2.0f );
ConVar nr_gbuffer_for_secondary_cams_enabled( "nr_gbuffer_for_secondary_cams_enabled", "1", 0 );
ConVar nr_gbuffer_for_secondary_cams_quality( "nr_gbuffer_for_secondary_cams_quality", "-1", 0, "-1:Auto 0: POTATO 1: Low 2: Medium 3: High 4:VeryHigh 5:INSANE 6:DevOnly(UnCompressed)", true, -1.0f, true, 6.0f );
ConVar nr_gbuffer_for_reflection_enabled( "nr_gbuffer_for_reflection_enabled", "1", 0 );
ConVar nr_gbuffer_for_refraction_enabled( "nr_gbuffer_for_refraction_enabled", "1", 0 );
ConVar nr_lights_active( "nr_lights_active", "847", FCVAR_HIDDEN );
ConVar nr_lights_quality( "nr_lights_quality", "4", FCVAR_ARCHIVE, "0: POTATO 1: Low 2: Medium 3: High 4:VeryHigh 5:INSANE 6:DevOnly(UnCompressed)", true, 0.0f, true, 6.0f );
ConVar nr_allow_hammer_nerfs( "nr_allow_hammer_nerfs", "0", 0, "0:OFF 1:ON 2:FORCED" );
ConVar nr_allow_hammer_nerfs_4ways( "nr_allow_hammer_nerfs_4ways", "1", 0, "0:OFF 1:ON 2:FORCED" );
ConVar nr_fps_spam( "nr_fps_spam", "0", 0, "DevOnly Perf Numbers aren't Accurate" );
ConVar nr_shadow_active( "nr_shadow_active", "666", FCVAR_HIDDEN );
ConVar nr_shadow_quality( "nr_shadow_quality", "4", FCVAR_ARCHIVE, "0: OFF 1: POTATO 2: Low 3: Medium 4: High", true, 0.0f, true, 4.0f );
ConVar nr_shadow_res( "nr_shadow_res", "0", FCVAR_ARCHIVE, "0: High 1: Medium 2: Low 3: POTATO", true, 0.0f, true, 3.0f );
ConVar nr_shadow_res_dkvk( "nr_shadow_res_dkvk", "0", 0, "0" );
ConVar nr_shadow_filter_quality( "nr_shadow_filter_quality", "2", FCVAR_ARCHIVE, "0: Low 1: Medium 2: High 3: INSANE ", true, 0.0f, true, 3.0f );
ConVar nr_shadow_rad_Low( "nr_shadow_rad_Low", "1.0", FCVAR_ARCHIVE );
ConVar nr_shadow_rad_Med( "nr_shadow_rad_Med", "1.5", FCVAR_ARCHIVE );
ConVar nr_shadow_rad_High( "nr_shadow_rad_High", "2.0", FCVAR_ARCHIVE );
ConVar nr_shadow_rad_override( "nr_shadow_rad_override", "0", 0 );
ConVar nr_shadow_rad_radius( "nr_shadow_rad_radius", "1.0", 0 );
ConVar nr_shadow_biasoverwrite( "nr_shadow_biasoverwrite", "1", 0 );
ConVar nr_shadow_biasnormaloffset( "nr_shadow_biasnormaloffset", "2.0", 0 );
ConVar nr_shadow_biasdepth( "nr_shadow_biasdepth", "8.0", 0 );
ConVar nr_shadow_biasslope( "nr_shadow_biasslope", "1.5", 0 );
ConVar nr_shadow_nearz_overrite( "nr_shadow_nearz_overrite", "-1.0", 0, "If the value of this convar is >0 it will overrite nearZ for shadowed lights." );
ConVar nr_shadow_farz_overrite( "nr_shadow_farz_overrite", "-1.0", 0, "If the value of this convar is >0 it will overrite farZ for shadowed lights." );
ConVar nr_shadow_fov_overrite( "nr_shadow_fov_overrite", "-1.0", 0, "If the value of this convar is >0 it will overrite FOV for shadowed lights." );
ConVar nr_shadow_max_passes_per_frame( "nr_shadow_max_passes_per_frame", "16", 0, "Max number of total shadow maps ( static / stationary / dynamic ) that can be updated in single frame. \n Normally this should happen only on 2nd frame after level load Or When new shadowed lights are spawned." );
ConVar nr_debug_shadow_print_indices_assignment( "nr_debug_shadow_print_indices_assignment", "0", 0 );
ConVar nr_debug_lights_mesh( "nr_debug_lights_mesh", "0", 0 );
ConVar nr_debug_lights_mesh_fullscreen( "nr_debug_lights_mesh_fullscreen", "0", 0 );
ConVar nr_debug_light_mesh_volumesize_large( "nr_debug_light_mesh_volumesize_large", "0", 0 );
ConVar nr_lights_vol_check_threshold( "nr_lights_vol_check_threshold", "10", 0 );
ConVar nr_lights_procedural_enable_lights_priority_check( "nr_lights_procedural_enable_lights_priority_check", "1", 0, "If Enabled all the code based procedural lights will go through priority based check before adding to renderqueue" );
ConVar nr_lights_procedural_disable_all_lights( "nr_lights_procedural_disable_all_lights", "0", 0, "Disable All code based procedural lights. This shouldn't not effect visibility in game." );
ConVar gb_flashlight_shadow_enabled( "gb_flashlight_shadow_enabled", "1", 0 );
ConVar mat_unlock_gfx_highend_unsupported( "mat_unlock_gfx_highend_unsupported", "0", FCVAR_ARCHIVE, "When enabled this convar will unlock extreme graphics options.There will be a significant FPS drop when running game on ULTRA or INSANE configs. \n Game will consume upto 3 gigs of VRAM when some of the extreme graphics options have been enabled. \n These high end graphics config options are not officially supported. \n Don't enable  this unless you have at least 3.5 GHZ quad core CPU with GTX 1080. \n These options are mainly for debugging and modders. \n" );
ConVar mat_unlock_gfx_potato( "mat_unlock_gfx_potato", "0", FCVAR_ARCHIVE, "if enabled, UI displays potato options." );
ConVar nr_debug_cull_deferred_lights( "nr_debug_cull_deferred_lights", "1", 0 );
ConVar nr_debug_cull_deferred_code_lights_via_bsp( "nr_debug_cull_deferred_code_lights_via_bsp", "1", 0 );

CNewRenderer g_NewRenderer;

CON_COMMAND_F( nr_lights_info, "Shows Deferred system info", 0 )
{
	g_NewRenderer.PrintInfo();
}

ConVar gb_point_debug_enabled( "gb_point_debug_enabled", "0", 0 );
ConVar gb_point_Pos( "gb_point_Pos", "0 0 200", 0 );
ConVar gb_point_Range( "gb_point_Range", "1000", 0 );
ConVar gb_point_ColAmbient( "gb_point_ColAmbient", "0 0 0", 0 );
ConVar gb_point_Col( "gb_point_Col", "1 1 1", 0 );
ConVar gb_point_Intensity( "gb_point_Intensity", "5000", 0 );
ConVar gb_point_SpecMul( "gb_point_SpecMul", "1", 0 );
ConVar gb_point_shadow_debug_enabled( "gb_point_shadow_debug_enabled", "0", 0 );
ConVar gb_point_shadow_biasdepth( "gb_point_shadow_biasdepth", "0.0002", 0 );
ConVar gb_point_shadow_bias_slope( "gb_point_shadow_bias_slope", "0.2", 0 );
ConVar gb_point_shadow_bias_normal( "gb_point_shadow_bias_normal", "1", 0 );
ConVar gb_point_shadow_nearZ( "gb_point_shadow_nearZ", "1", 0 );
ConVar gb_point_shadow_lod( "gb_point_shadow_lod", "2", 0, "0:LOW 1:MED 2:HIGH" );
ConVar gb_spot_debug_enabled( "gb_spot_debug_enabled", "0", 0 );
ConVar gb_spot_Pos( "gb_spot_Pos", "650 -400 100", 0 );
ConVar gb_spot_Range( "gb_spot_Range", "2000", 0 );
ConVar gb_spot_ColAmbient( "gb_spot_ColAmbient", "0 0 0", 0 );
ConVar gb_spot_Col( "gb_spot_Col", "255 255 255", 0 );
ConVar gb_spot_Intensity( "gb_spot_Intensity", "5000", 0 );
ConVar gb_spot_SpecMul( "gb_spot_SpecMul", "1", 0 );
ConVar gb_spot_dir( "gb_spot_dir", "1 0 0", 0 );
ConVar gb_spot_phi( "gb_spot_phi", "60", 0 );
ConVar gb_spot_theta( "gb_spot_theta", "30", 0 );
ConVar gb_spot_angular( "gb_spot_angular", "2", 0 );
ConVar gb_spot_oldfalloff_override( "gb_spot_oldfalloff_override", "0", 0 );
ConVar gb_spot_oldfalloff_quad( "gb_spot_oldfalloff_quad", "0", 0 );
ConVar gb_spot_oldfalloff_linear( "gb_spot_oldfalloff_linear", "150", 0 );
ConVar gb_spot_oldfalloff_const( "gb_spot_oldfalloff_const", "0", 0 );
ConVar gb_spot_shadow_debug_enabled( "gb_spot_shadow_debug_enabled", "1", 0 );
ConVar gb_spot_shadow_biasdepth( "gb_spot_shadow_biasdepth", "0.0002", 0 );
ConVar gb_spot_shadow_bias_slope( "gb_spot_shadow_bias_slope", "0.2", 0 );
ConVar gb_spot_shadow_bias_normal( "gb_spot_shadow_bias_normal", "1", 0 );
ConVar gb_spot_shadow_nearZ( "gb_spot_shadow_nearZ", "1", 0 );
ConVar gb_spot_shadow_lod( "gb_spot_shadow_lod", "2", 0, "0:LOW 1:MED 2:HIGH" );
ConVar gb_spot_shadow_fov( "gb_spot_shadow_fov", "0", 0, "" );
ConVar gb_spot_angles_override( "gb_spot_angles_override", "9", 0 );
ConVar gb_spot_angles( "gb_spot_angles", "12.812799 131.102448 0.000000", 0 );
ConVar gb_flashlight_PosX( "gb_flashlight_PosX", "5", 0 );
ConVar gb_flashlight_PosY( "gb_flashlight_PosY", "-10.0", 0 );
ConVar gb_flashlight_PosZ( "gb_flashlight_PosZ", "0", 0 );
ConVar gb_flashlight_PosX_Crouch( "gb_flashlight_PosX_Crouch", "5", 0 );
ConVar gb_flashlight_PosY_Crouch( "gb_flashlight_PosY_Crouch", "-10.0", 0 );
ConVar gb_flashlight_PosZ_Crouch( "gb_flashlight_PosZ_Crouch", "0", 0 );
ConVar gb_flashlight_Range( "gb_flashlight_Range", "2500", 0 );
ConVar gb_flashlight_ColAmbient( "gb_flashlight_ColAmbient", "0 0 0", 0 );
ConVar gb_flashlight_Col( "gb_flashlight_Col", "240 255 255", 0 );
ConVar gb_flashlight_Intensity( "gb_flashlight_Intensity", "2.5", 0 );
ConVar gb_flashlight_SpecMul( "gb_flashlight_SpecMul", "0.8", 0 );
ConVar gb_flashlight_phi( "gb_flashlight_phi", "80", 0 );
ConVar gb_flashlight_theta( "gb_flashlight_theta", "0", 0 );
ConVar gb_flashlight_angular( "gb_flashlight_angular", "2", 0 );
ConVar gb_flashlight_oldfalloff_quad( "gb_flashlight_oldfalloff_quad", "0", 0 );
ConVar gb_flashlight_oldfalloff_linear( "gb_flashlight_oldfalloff_linear", "20000", 0 );
ConVar gb_flashlight_oldfalloff_const( "gb_flashlight_oldfalloff_const", "40000", 0 );
ConVar gb_flashlight_shadow_biasdepth( "gb_flashlight_shadow_biasdepth", "0.0025", 0 );
ConVar gb_flashlight_shadow_bias_slope( "gb_flashlight_shadow_bias_slope", "16", 0 );
ConVar gb_flashlight_shadow_bias_normal( "gb_flashlight_shadow_bias_normal", "2", 0 );
ConVar gb_flashlight_shadow_nearZ( "gb_flashlight_shadow_nearZ", "2", 0 );
ConVar gb_flashlight_shadow_fov( "gb_flashlight_shadow_fov", "0", 0, "" );
ConVar gb_flashlight_shadow_radius( "gb_flashlight_shadow_radius", "50", 0, "" );
ConVar gb_flashlight_angles_override( "gb_flashlight_angles_override", "0", 0 );
ConVar gb_flashlight_angles( "gb_flashlight_angles", "0 -1 0.2", 0 );
ConVar gb_flashlight_dir( "gb_flashlight_dir", "1 0 0", 0 );
ConVar gb_flashlight_enabled( "gb_flashlight_enabled", "0", 0 );
ConVar gb_flashlight_debug_mode( "gb_flashlight_debug_mode", "1", 0, "0 - 2" );
ConVar gb_flashlight_pos( "gb_flashlight_pos", "155 -420 8", 0, "Exact world position of flashlight. Will only be used when debug mode is set to 2" );
ConVar gb_r_flashlight_ladderdist( "gb_r_flashlight_ladderdist", "40.0", FCVAR_CHEAT );
ConVar gb_r_flashlight_tracedistcutoff( "gb_r_flashlight_tracedistcutoff", "128", FCVAR_CHEAT );
ConVar gb_r_flashlight_backtraceoffset( "gb_r_flashlight_backtraceoffset", "0.4", FCVAR_CHEAT );
ConVar gb_point_spawn100_mode_xfire( "gb_point_spawn100_mode_xfire", "0", 0 );

static bool s_bSpawnedLights;
static newCodeLight_Point_t *s_pSpawnedLights[10][10];

CON_COMMAND_F( gb_point_spawn100_remove, "Remove lots of point lights\n", FCVAR_CHEAT )
{
	newCodeLight_Point_t **ppLight = &s_pSpawnedLights[0][0];
	for ( int i = 0; i < 10; i++ )
	{
		for ( int j = 0; j < 10; j++ )
		{
			g_NewRenderer.RemoveCodeLight( *ppLight );
			g_NewRenderer.FreeCodePointLight( *ppLight );
			*ppLight = NULL;
			ppLight++;
		}
	}
	s_bSpawnedLights = false;
}

static void gb_point_spawn100( const CCommand &args );
static ConCommand gb_point_spawn100_command( "gb_point_spawn100", gb_point_spawn100, "spawns lots of point lights\n", FCVAR_CHEAT );

static bool s_bSpawnedLights2;
static newCodeLight_Point_t *s_pSpawnedLights2[10][10];

CON_COMMAND_F( gb_point_spawn100_remove2, "Remove lots of point lights\n", FCVAR_CHEAT )
{
	newCodeLight_Point_t **ppLight = &s_pSpawnedLights2[0][0];
	for ( int i = 0; i < 10; i++ )
	{
		for ( int j = 0; j < 10; j++ )
		{
			g_NewRenderer.RemoveCodeLight( *ppLight );
			g_NewRenderer.FreeCodePointLight( *ppLight );
			*ppLight = NULL;
			ppLight++;
		}
	}
	s_bSpawnedLights2 = false;
}

static void gb_point_spawn1002( const CCommand &args );
static ConCommand gb_point_spawn1002_command( "gb_point_spawn1002", gb_point_spawn1002, "spawns lots of point lights\n", FCVAR_CHEAT );

static void nr_debug_print_shadow_slots_info( const CCommand &args );
static ConCommand nr_debug_print_shadow_slots_info_command( "nr_debug_print_shadow_slots_info", nr_debug_print_shadow_slots_info, "Prints the status of all shadow map slots in console \n", FCVAR_CHEAT );

static const char *s_pszLightStyles[] =
{
	"m",
	"mmnmmommommnonmmonqnmmo",
	"abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcba",
	"mmmmmaaaaammmmmaaaaaabcdefgabcdefg",
	"mamamamamama",
	"jklmnopqrstuvwxyzyxwvutsrqponmlkj",
	"nmonqnmomnmomomno",
	"mmmaaaabcdefgmmmmaaaammmaamm",
	"mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa",
	"aaaaaaaazzzzzzzz",
	"mmamammmmammamamaaamammma",
	"abcdefghijklmnopqrrqponmlkjihgfedcba",
	"mmnnmmnnnmmnn",
};

bool CNewRenderer::Init()
{
	DevMsg( "CNewRenderer::Init\n" );
	return true;
}

void CNewRenderer::PostInit()
{
	DevMsg( "CNewRenderer::PostInit\n" );
}

void CNewRenderer::LevelInitPostEntity()
{
	DevMsg( "CNewRenderer::LevelInitPostEntity\n" );
}

void CNewRenderer::LevelShutdownPreEntity()
{
	DevMsg( "CNewRenderer::LevelShutdownPreEntity\n" );
}

void CNewRenderer::Shutdown()
{
	DevMsg( "CNewRenderer::Shutdown\n" );
}

float CNewRenderer::GetLightStyleValue( int nStyle )
{
	const char *pszStyle = s_pszLightStyles[nStyle];
	int nLength = strlen( pszStyle );
	return ( pszStyle[(int)( gpGlobals->curtime * 10.0f ) % nLength] - 'a' ) * ( 1.0f / 12.0f );
}

float CNewRenderer::GetDebugLightStyleValue( int nStyle )
{
	static ConVarRef nr_debug_force_lightstyle_custom_string( "nr_debug_force_lightstyle_custom_string" );
	const char *pszStyle = s_pszLightStyles[nStyle];
	if ( nStyle > 12 )
	{
		pszStyle = nr_debug_force_lightstyle_custom_string.GetString();
	}
	int nLength = strlen( pszStyle );
	return ( pszStyle[(int)( gpGlobals->curtime * 10.0f ) % nLength] - 'a' ) * ( 1.0f / 12.0f );
}

void CNewRenderer::SetNerf4Ways( bool bEnable )
{
	m_nNerf4Ways = bEnable;
}

void CNewRenderer::SetDisableGbufferOnSecondaryCams( bool bEnable )
{
	m_nGbufferOnSecondaryCams = bEnable;
	if ( !m_nGbufferOnSecondaryCams )
	{
		m_nGbufferOnRefractions = 0;
		m_nGbufferOnReflections = 0;
	}
}

void CNewRenderer::SetDisableGbufferOnRefractions( bool bEnable )
{
	m_nGbufferOnRefractions = bEnable;
}

void CNewRenderer::SetDisableGbufferOnReflections( bool bEnable )
{
	m_nGbufferOnReflections = bEnable;
}

void CNewRenderer::SetLightEnvProxy( C_BaseEntity *pEntity )
{
	if ( m_pLightEnvProxy )
	{
		Error( "Cg_NewRenderer. More than 1 Light_env Proxy Dir light not allowed." );
		return;
	}
	m_pLightEnvProxy = pEntity;
}

void CNewRenderer::SetDirLight( C_BaseEntity *pEntity )
{
	if ( m_pDirLight )
	{
		Error( "Cg_NewRenderer. More than 1 Dir light not allowed." );
		return;
	}
	m_pDirLight = pEntity;
}

void CNewRenderer::RemoveLightEnvProxy( C_BaseEntity *pEntity )
{
	if ( m_pLightEnvProxy != pEntity )
	{
		Error( "Cg_NewRenderer. LightEnvProxy being removed is different from the one registered." );
		return;
	}
	m_pLightEnvProxy = NULL;
}

void CNewRenderer::RemoveDirLight( C_BaseEntity *pEntity )
{
	if ( m_pDirLight != pEntity )
	{
		Error( "Cg_NewRenderer. DirLight being removed is different from the one registered." );
		return;
	}
	m_pDirLight = NULL;
}

void CNewRenderer::FreeCodePointLight( newCodeLight_Point_t *pLight )
{
	m_FreeCodePointLights.AddToTail( pLight->m_nPoolIndex );
}
