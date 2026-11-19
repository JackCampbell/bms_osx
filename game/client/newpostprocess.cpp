//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's screen-space post processing (god rays, xog fog).
//
//=============================================================================//

#include "cbase.h"
#include "newpostprocess.h"
#include "c_newxog.h"
#include "materialsystem/imaterialsystem.h"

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

void CNewPostProcess::LevelInitPreEntity()
{
	Msg( "CNewPostProcess::LevelInitPreEntity\n" );

	CMatRenderContextPtr pRenderContext( materials );
	if ( pRenderContext )
	{
		ResetLevelState();
		InitEverything();
		m_bUnknown331 = true;
		materials->ReEnableRenderTargetAllocation_IRealizeIfICallThisAllTexturesWillBeUnloadedAndLoadTimeWillSufferHorribly();
		materials->BeginRenderTargetAllocation();
		InitializeCustomRenderTargets( materials );
		materials->EndRenderTargetAllocation();
		materials->FinishRenderTargetAllocation();
		m_bUnknown32c = true;
	}
	else
	{
		m_bActive = false;
	}
}

void CNewPostProcess::LevelInitPostEntity()
{
	DevMsg( "CNewPostProcess::LevelInitPostEntity\n" );
}

void CNewPostProcess::LevelShutdownPreEntity()
{
	DevMsg( "CNewPostProcess::LevelShutdownPreEntity\n" );
}

void CNewPostProcess::LevelShutdownPostEntity()
{
	Msg( "CNewPostProcess::LevelShutdownPostEntity\n" );
	ShutdownCustomRenderTargets();

	CMatRenderContextPtr pRenderContext( materials );
	if ( pRenderContext )
	{
		pRenderContext->DestroyStaticMesh( m_pMeshes49c[0] );
		pRenderContext->DestroyStaticMesh( m_pMeshes49c[1] );
		pRenderContext->DestroyStaticMesh( m_pMeshes49c[2] );
		pRenderContext->DestroyStaticMesh( m_pMeshes49c[3] );
		pRenderContext->DestroyStaticMesh( m_pMesh6d8 );
		m_pMeshes49c[0] = NULL;
		m_pMeshes49c[1] = NULL;
		m_pMeshes49c[2] = NULL;
		m_pMeshes49c[3] = NULL;
		m_pMesh6d8 = NULL;
	}
	m_bUnknown32c = false;
	m_bUnknown32d = false;
	m_bUnknown32e = false;
	m_bUnknown330 = false;
	m_bActive = false;
	m_bUnknown331 = false;
	m_flUnknown334 = 1.0f;
	m_flUnknown338 = 1.0f;
	m_pXogGlobal = NULL;
	m_pXogSkyOnly = NULL;
}

void CNewPostProcess::Shutdown()
{
	DevMsg( "CNewPostProcess::Shutdown\n" );
}

static void np_xog_debug_show_all( const CCommand &args )
{
	Msg( "\n\n >>>>>>>>>>>>>>>>>>>>>>>> LIST OF ALL XOG ENTITIES :: Count - %d <<<<<<<<<<<<<<<<<<<<<<<<<<<< \n\n", g_NewPostProcess.m_XogVolumes.Count() + 2 );

	if ( g_NewPostProcess.m_pXogGlobal )
		Msg( " 0 XogName - %s Enabled - %d \n", g_NewPostProcess.m_pXogGlobal->xogName, g_NewPostProcess.m_pXogGlobal->m_bEnabled );
	else
		Msg( " 0 XogName - NULL \n" );

	if ( g_NewPostProcess.m_pXogSkyOnly )
		Msg( " 1 XogName - %s Enabled - %d \n", g_NewPostProcess.m_pXogSkyOnly->xogName, g_NewPostProcess.m_pXogSkyOnly->m_bEnabled );
	else
		Msg( " 1 XogName - NULL \n" );

	for ( int i = 0; i < g_NewPostProcess.m_XogVolumes.Count(); i++ )
	{
		C_NewXogVolume *pXog = g_NewPostProcess.m_XogVolumes[i];
		Msg( " %d) XogName - %s Enabled - %d \n", i + 2, pXog->xogName, pXog->m_bEnabled );
	}

	Msg( "\n >>>>>>>>>>>>>>>>>>>>>>>> Select Desired XogEntity with np_xog_override for Editing <<<<<<<<<<<<<<<<<<<<<<<<<<<< \n\n" );
}

CNewPostProcess::~CNewPostProcess()
{
}

void CNewPostProcess::ResetLevelState()
{
	m_bUnknown32c = false;
	m_bUnknown32d = false;
	m_bUnknown32e = false;
	m_bActive = np_active.GetInt() > 0;
	m_bUnknown330 = false;
	m_bUnknown331 = false;
	for ( int i = 0; i < 4; i++ )
	{
		m_pGRMaterials[i] = NULL;
		m_pGRMaterials[i + 1] = NULL;
		m_pGRMaterials[i + 2] = NULL;
	}
	m_pGRDiskMaterial = NULL;
	m_pMaterial480 = NULL;
	m_pMaterial484 = NULL;
	m_pMaterial488 = NULL;
	m_pMeshes49c[0] = NULL;
	m_pMeshes49c[1] = NULL;
	m_pMeshes49c[2] = NULL;
	m_pMeshes49c[3] = NULL;
	m_pMesh6d8 = NULL;
	m_flUnknown334 = 1.0f;
	m_flUnknown338 = 1.0f;
	for ( int i = 0; i < 2; i++ )
	{
		for ( int j = 0; j < 5; j++ )
		{
			m_pMaterials6b0[i][j] = NULL;
		}
	}
	m_pMaterials704[0] = NULL;
	m_pMaterials704[1] = NULL;
	m_pMaterials704[2] = NULL;
	m_pMaterials704[3] = NULL;
	m_nUnknown6e0[0] = ( 4 - np_xbowscope_quality.GetInt() > 0 ) ? (int)powf( 2.0f, (float)( 4 - np_xbowscope_quality.GetInt() ) ) : 1;
	m_nUnknown6e0[1] = 0;
	m_nUnknown6e0[2] = 0;
	m_pXogGlobal = NULL;
	m_pXogSkyOnly = NULL;
}

void CNewPostProcess::ResetState()
{
	m_bUnknown32c = false;
	m_bUnknown32d = false;
	m_bUnknown32e = false;
	m_bUnknown330 = false;
	m_bActive = false;
	m_bUnknown331 = false;
	m_flUnknown334 = 1.0f;
	m_flUnknown338 = 1.0f;
	m_pXogGlobal = NULL;
	m_pXogSkyOnly = NULL;
}

void CNewPostProcess::RemoveGodRaysDir( newGodRaysDir_t *pRays )
{
	m_GodRaysDir.FindAndFastRemove( pRays );
}

void CNewPostProcess::RemoveLensflare( C_Lensflare *pFlare )
{
	m_Lensflares.FindAndFastRemove( pFlare );
}

void CNewPostProcess::RemoveGodRaysPoint( newGodRaysPoint_t *pRays )
{
	m_GodRaysPoint.FindAndFastRemove( pRays );
}

void CNewPostProcess::RemoveGodRaysSpot( newGodRaysSpot_t *pRays )
{
	m_GodRaysSpot.FindAndFastRemove( pRays );
}

void CNewPostProcess::SetXogGlobal( C_NewXogGlobal *pXog )
{
	if ( m_pXogGlobal )
	{
		Error( "NewPostProcess: Only 1 XogGlobal  & 1 XogGlobal_SKYONLY Entity Allowed PerMap \n" );
		return;
	}
	m_pXogGlobal = pXog;
}

void CNewPostProcess::SetXogSkyOnly( C_NewXogGlobal *pXog )
{
	if ( m_pXogSkyOnly )
	{
		Error( "NewPostProcess: Only 1 XogGlobal  & 1 XogGlobal_SKYONLY Entity Allowed PerMap \n" );
		return;
	}
	m_pXogSkyOnly = pXog;
}

void CNewPostProcess::RemoveXogGlobal( C_NewXogGlobal *pXog )
{
	m_pXogGlobal = NULL;
}

void CNewPostProcess::RemoveXogSkyOnly( C_NewXogGlobal *pXog )
{
	m_pXogSkyOnly = NULL;
}

void CNewPostProcess::RemoveXogVolume( C_NewXogVolume *pXog )
{
	m_XogVolumes.FindAndFastRemove( pXog );
}

void CNewPostProcess::AddXogVolume( C_NewXogVolume *pXog )
{
	if ( m_XogVolumes.Count() >= 32 )
	{
		Error( "NewPostProcess: XOG LOCAL Limit Reached \n" );
		return;
	}
	m_XogVolumes.AddToTail( pXog );
}

void CNewPostProcess::AddGodRaysDir( newGodRaysDir_t *pRays )
{
	if ( m_GodRaysDir.Count() >= 4 )
	{
		Error( "NewPostProcess: SunShaft Limit Reached \n" );
		return;
	}
	m_GodRaysDir.AddToTail( pRays );
}

void CNewPostProcess::AddLensflare( C_Lensflare *pFlare )
{
	if ( m_Lensflares.Count() >= 4 )
	{
		Error( "NewPostProcess: SunShaft Limit Reached \n" );
		return;
	}
	m_Lensflares.AddToTail( pFlare );
}

void CNewPostProcess::AddGodRaysPoint( newGodRaysPoint_t *pRays )
{
	if ( m_GodRaysPoint.Count() >= 64 )
	{
		Error( "NewPostProcess: PointShaft Limit Reached \n" );
		return;
	}
	m_GodRaysPoint.AddToTail( pRays );
}

void CNewPostProcess::AddGodRaysSpot( newGodRaysSpot_t *pRays )
{
	if ( m_GodRaysSpot.Count() >= 64 )
	{
		Error( "NewPostProcess: SpotShaft Limit Reached \n" );
		return;
	}
	m_GodRaysSpot.AddToTail( pRays );
}

CNewPostProcess::CNewPostProcess() : CAutoGameSystem( NULL ), m_flUnknown3e0( -1.0f )
{
	m_bUnknown32c = false;
	m_bUnknown32d = false;
	m_bUnknown32e = false;
	m_bActive = false;
	m_bUnknown330 = false;
	m_bUnknown331 = false;
	for ( int i = 0; i < 4; i++ )
	{
		m_pGRMaterials[i] = NULL;
		m_pGRMaterials[i + 1] = NULL;
		m_pGRMaterials[i + 2] = NULL;
	}
	m_pGRDiskMaterial = NULL;
	m_pMaterial480 = NULL;
	m_pMaterial484 = NULL;
	m_pMaterial488 = NULL;
	m_pMeshes49c[0] = NULL;
	m_pMeshes49c[1] = NULL;
	m_pMeshes49c[2] = NULL;
	m_pMeshes49c[3] = NULL;
	m_flUnknown334 = 1.0f;
	m_flUnknown338 = 1.0f;
	memset( m_nUnknown4b0, 0, sizeof( m_nUnknown4b0 ) );
	for ( int i = 0; i < 2; i++ )
	{
		for ( int j = 0; j < 5; j++ )
		{
			m_pMaterials6b0[i][j] = NULL;
		}
	}
	m_bUnknown4ac = false;
	m_pMaterials704[0] = NULL;
	m_pMaterials704[1] = NULL;
	m_pMaterials704[2] = NULL;
	m_pMaterials704[3] = NULL;
	m_nUnknown6e0[0] = 0;
	m_nUnknown6e0[1] = 0;
	m_nUnknown6e0[2] = 0;
	m_pXogGlobal = NULL;
	m_pXogSkyOnly = NULL;
}
