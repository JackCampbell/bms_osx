//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's screen-space post processing (god rays, xog fog).
//
//=============================================================================//

#include "cbase.h"
#include "newpostprocess.h"
#include "c_newxog.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/itexture.h"
#include "tier2/tier2.h"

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

bool CNewPostProcess::InitEverything()
{
	Msg( "CNewPostProcess::InitEVerything\n" );

	CMatRenderContextPtr pRenderContext( materials );
	if ( m_bActive )
	{
		if ( !pRenderContext )
			return false;

		CMeshBuilder meshBuilder;

		if ( !m_pMeshes49c[0] )
		{
			m_pMeshes49c[0] = pRenderContext->CreateStaticMesh( VERTEX_POSITION | VERTEX_TEXCOORD_SIZE( 0, 2 ), TEXTURE_GROUP_RENDER_TARGET );
			meshBuilder.Begin( m_pMeshes49c[0], MATERIAL_QUADS, 1 );
			meshBuilder.SetCompressionType( VERTEX_COMPRESSION_NONE );

			meshBuilder.Position3f( -1.0f, -1.0f, 0.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 0.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 0.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 0.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.End();
		}

		if ( !m_pMeshes49c[1] )
		{
			m_pMeshes49c[1] = pRenderContext->CreateStaticMesh( VERTEX_POSITION | VERTEX_TEXCOORD_SIZE( 0, 2 ), TEXTURE_GROUP_RENDER_TARGET );
			meshBuilder.Begin( m_pMeshes49c[1], MATERIAL_QUADS, 1 );
			meshBuilder.SetCompressionType( VERTEX_COMPRESSION_NONE );

			meshBuilder.Position3f( 0.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 0.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 0.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 0.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.End();
		}

		if ( !m_pMeshes49c[2] )
		{
			m_pMeshes49c[2] = pRenderContext->CreateStaticMesh( VERTEX_POSITION | VERTEX_TEXCOORD_SIZE( 0, 2 ), TEXTURE_GROUP_RENDER_TARGET );
			meshBuilder.Begin( m_pMeshes49c[2], MATERIAL_QUADS, 6 );
			meshBuilder.SetCompressionType( VERTEX_COMPRESSION_NONE );

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.End();
		}

		if ( !m_pMeshes49c[3] )
		{
			m_pMeshes49c[3] = pRenderContext->CreateStaticMesh( VERTEX_POSITION | VERTEX_TEXCOORD_SIZE( 0, 2 ), TEXTURE_GROUP_RENDER_TARGET );
			meshBuilder.Begin( m_pMeshes49c[3], MATERIAL_QUADS, 6 );
			meshBuilder.SetCompressionType( VERTEX_COMPRESSION_NONE );

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.End();
		}

		if ( !m_pMesh6d8 )
		{
			m_pMesh6d8 = pRenderContext->CreateStaticMesh( VERTEX_POSITION | VERTEX_TEXCOORD_SIZE( 0, 2 ), TEXTURE_GROUP_RENDER_TARGET );
			meshBuilder.Begin( m_pMesh6d8, MATERIAL_QUADS, 6 );
			meshBuilder.SetCompressionType( VERTEX_COMPRESSION_NONE );

			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( 1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( 1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.Position3f( -1.0f, -1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, -1.0f );
			meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, 1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
			meshBuilder.AdvanceVertex();
			meshBuilder.Position3f( -1.0f, -1.0f, 1.0f );
			meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
			meshBuilder.AdvanceVertex();

			meshBuilder.End();
		}
	}

	return m_bActive;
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

static char s_szGRMask[4][32] = { "__grmask0", "__grmask1", "__grmask2", "__grmask3" };
static char s_szGRBlur[4][32] = { "__grblur0", "__grblur1", "__grblur2", "__grblur3" };
static char s_szGRFinal[4][32] = { "__grfinal0", "__grfinal1", "__grfinal2", "__grfinal3" };
static char s_szGBXog[13][32] = { "__gbxog0", "__gbxog1", "__gbxog2", "__gbxog3", "__gbxog4",
	"__gbxog0_Grad1D", "__gbxog1_Grad1D", "__gbxog2_Grad1D", "__gbxog3_Grad1D",
	"__gbxog0_Grad2D", "__gbxog1_Grad2D", "__gbxog2_Grad2D", "__gbxog3_Grad2D" };
static char s_szGBXogBlend[13][32] = { "__m_gbxog0", "__m_gbxog1", "__m_gbxog2", "__m_gbxog3", "__m_gbxog4",
	"__m_gbxog0_Grad1D", "__m_gbxog1_Grad1D", "__m_gbxog2_Grad1D", "__m_gbxog3_Grad1D",
	"__m_gbxog0_Grad2D", "__m_gbxog1_Grad2D", "__m_gbxog2_Grad2D", "__m_gbxog3_Grad2D" };

void CNewPostProcess::InitializeCustomRenderTargets( IMaterialSystem *pMaterialSystem )
{
	Msg( "NewPostProcess: InitializeCusRT Called \n" );
	if ( !m_bActive || !m_bUnknown331 )
		return;

	if ( m_bUnknown32d )
	{
		Error( "NewPostProcess: Already Initialized? \n" );
		return;
	}

	for ( int i = 0; i < 4; i++ )
	{
		if ( i == 0 )
		{
			KeyValues *pKeyValues = new KeyValues( "grmask" );
			m_pGRMaterials[0] = g_pMaterialSystem->FindProceduralMaterial( s_szGRMask[0], TEXTURE_GROUP_OTHER, pKeyValues );
			m_pGRMaterials[0]->IncrementReferenceCount();

			pKeyValues = new KeyValues( "grblur" );
			m_pGRMaterials[1] = g_pMaterialSystem->FindProceduralMaterial( s_szGRBlur[0], TEXTURE_GROUP_OTHER, pKeyValues );
			m_pGRMaterials[1]->IncrementReferenceCount();
		}

		KeyValues *pKeyValues = new KeyValues( "grfinal" );
		pKeyValues->SetInt( "$LightType", i );
		m_pGRMaterials[2 + i] = g_pMaterialSystem->FindProceduralMaterial( s_szGRFinal[i], TEXTURE_GROUP_OTHER, pKeyValues );
		m_pGRMaterials[2 + i]->IncrementReferenceCount();
	}

	KeyValues *pKeyValues = new KeyValues( "grdisk" );
	m_pGRDiskMaterial = g_pMaterialSystem->FindProceduralMaterial( "__grDisk0", TEXTURE_GROUP_OTHER, pKeyValues );
	m_pGRDiskMaterial->IncrementReferenceCount();

	pKeyValues = new KeyValues( "fpsindicator" );
	m_pMaterial480 = g_pMaterialSystem->FindProceduralMaterial( "__fpsindicator", TEXTURE_GROUP_OTHER, pKeyValues );
	m_pMaterial480->IncrementReferenceCount();

	pKeyValues = new KeyValues( "copyshader" );
	m_pMaterial484 = g_pMaterialSystem->FindProceduralMaterial( "__copyshader_Simple", TEXTURE_GROUP_OTHER, pKeyValues );
	m_pMaterial484->IncrementReferenceCount();

	pKeyValues = new KeyValues( "copyshader" );
	m_pMaterial488 = g_pMaterialSystem->FindProceduralMaterial( "__copyshader_AlphaTest001", TEXTURE_GROUP_OTHER, pKeyValues );
	pKeyValues->SetInt( "$ALPHA_TEST", 2 );
	pKeyValues->SetInt( "$COPY_ALPHA", 1 );
	m_pMaterial488->IncrementReferenceCount();

	for ( int i = 0; i < 2; i++ )
	{
		if ( i == 0 )
		{
			for ( int j = 0; j < 5; j++ )
			{
				pKeyValues = new KeyValues( "gbxog" );
				pKeyValues->SetInt( "$XOG_TYPE", j );
				pKeyValues->SetInt( "$XOG_BLEND_TYPE", 0 );
				m_pMaterials6b0[0][j] = g_pMaterialSystem->FindProceduralMaterial( s_szGBXog[j], TEXTURE_GROUP_OTHER, pKeyValues );
				m_pMaterials6b0[i][j]->IncrementReferenceCount();
			}
		}
		else
		{
			for ( int j = 0; j < 5; j++ )
			{
				pKeyValues = new KeyValues( "gbxog" );
				pKeyValues->SetInt( "$XOG_TYPE", j );
				pKeyValues->SetInt( "$XOG_BLEND_TYPE", 1 );
				m_pMaterials6b0[1][j] = g_pMaterialSystem->FindProceduralMaterial( s_szGBXogBlend[j], TEXTURE_GROUP_OTHER, pKeyValues );
				m_pMaterials6b0[i][j]->IncrementReferenceCount();
			}
		}
	}

	bool bOK = true;
	m_Texture490.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_lsMask", 1, 1, RT_SIZE_FULL_FRAME_BUFFER, IMAGE_FORMAT_R16F, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Texture490.IsValid() )
	{
		Msg( "Cant Initiate lsMask \n" );
		bOK = false;
	}
	m_Textures494[0].Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_lsBlur0", 1, 1, RT_SIZE_FULL_FRAME_BUFFER, IMAGE_FORMAT_R16F, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Textures494[0].IsValid() )
	{
		Msg( "Cant Initiate lsBlur 0 \n" );
		bOK = false;
	}
	m_Textures494[1].Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_lsBlur1", 1, 1, RT_SIZE_FULL_FRAME_BUFFER, IMAGE_FORMAT_R16F, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Textures494[1].IsValid() )
	{
		Msg( "Cant Initiate lsBlur 1 \n" );
		bOK = false;
	}
	m_Texture48c.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_lsScene", 1, 1, RT_SIZE_FULL_FRAME_BUFFER, IMAGE_FORMAT_RGB888, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Texture48c.IsValid() )
	{
		Msg( "Cant Initiate lsBlur \n" );
		bOK = false;
	}
	m_Texture6dc.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_gbXog", 1, 1, RT_SIZE_FULL_FRAME_BUFFER, IMAGE_FORMAT_RGBA8888, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Texture6dc.IsValid() )
	{
		Msg( "Cant Initiate Xog RT \n" );
		bOK = false;
	}

	int nWidth = 0, nHeight = 0;
	pMaterialSystem->GetBackBufferDimensions( nWidth, nHeight );
	m_nUnknown6e0[1] = nWidth / m_nUnknown6e0[0];
	m_nUnknown6e0[2] = nHeight / m_nUnknown6e0[0];

	m_Texture6ec.Init( "dev/XbowNewRGB", TEXTURE_GROUP_CLIENT_EFFECTS, true );
	if ( !m_Texture6ec.IsValid() )
	{
		Msg( "Cant Initiate TexScopeRGB \n" );
		bOK = false;
	}
	m_Texture6f0.Init( "dev/XbowNew_scope_normal", TEXTURE_GROUP_CLIENT_EFFECTS, true );
	if ( !m_Texture6f0.IsValid() )
	{
		Msg( "Cant Initiate TexScopeDistortTex \n" );
		bOK = false;
	}
	m_Texture6f4.Init( "dev/XbowNewStencil", TEXTURE_GROUP_CLIENT_EFFECTS, true );
	if ( !m_Texture6f4.IsValid() )
	{
		Msg( "Cant Initiate TexScopeStencil \n" );
		bOK = false;
	}
	m_Texture6f8.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_xbow_scene_small", m_nUnknown6e0[1], m_nUnknown6e0[2], RT_SIZE_NO_CHANGE, IMAGE_FORMAT_RGBA8888, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Texture6f8.IsValid() )
	{
		Msg( "Cant Initiate _rt_xbow_scene_small \n" );
		bOK = false;
	}
	m_Texture6fc.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_xbow_scene_blurX", m_nUnknown6e0[1], m_nUnknown6e0[2], RT_SIZE_NO_CHANGE, IMAGE_FORMAT_RGBA8888, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Texture6fc.IsValid() )
	{
		Msg( "Cant Initiate _rt_xbow_scene_blurX \n" );
		bOK = false;
	}
	m_Texture700.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx2( "_rt_xbow_scene_blurY", m_nUnknown6e0[1], m_nUnknown6e0[2], RT_SIZE_NO_CHANGE, IMAGE_FORMAT_RGBA8888, MATERIAL_RT_DEPTH_NONE,
		TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, CREATERENDERTARGETFLAGS_NOEDRAM ) );
	if ( !m_Texture700.IsValid() )
	{
		Msg( "Cant Initiate _rt_xbow_scene_blurY \n" );
		bOK = false;
	}

	pKeyValues = new KeyValues( "Downsample" );
	m_pMaterials704[0] = g_pMaterialSystem->FindProceduralMaterial( "__Downsample_Scope", TEXTURE_GROUP_OTHER, pKeyValues );
	pKeyValues->SetInt( "$NEW_VER", 1 );
	m_pMaterials704[0]->IncrementReferenceCount();

	pKeyValues = new KeyValues( "xbownewscope_gather" );
	m_pMaterials704[1] = g_pMaterialSystem->FindProceduralMaterial( "__xbownewscope_gather", TEXTURE_GROUP_OTHER, pKeyValues );
	m_pMaterials704[1]->IncrementReferenceCount();

	m_pMaterials704[2] = materials->FindMaterial( "dev/blurfilterx_scope", TEXTURE_GROUP_OTHER, true );
	m_pMaterials704[2]->IncrementReferenceCount();
	m_pMaterials704[3] = materials->FindMaterial( "dev/blurfiltery_scope", TEXTURE_GROUP_OTHER, true );
	m_pMaterials704[3]->IncrementReferenceCount();

	m_bUnknown32d = bOK;
	m_bUnknown330 = bOK;
}

void CNewPostProcess::ShutdownCustomRenderTargets()
{
	Msg( "NewPostProcess: ShutdownCustomRenderTargets Called \n" );
	if ( !m_bUnknown331 )
	{
		Msg( "NewPostProcess: ShutdownCustomRenderTargets Called OUTSIDE of SCENE ??? \n" );
		return;
	}

	if ( !m_bUnknown32d )
		return;

	for ( int i = 0; i < 4; i++ )
	{
		if ( i == 0 )
		{
			m_pGRMaterials[0]->DecrementReferenceCount();
			m_pGRMaterials[0] = NULL;
			m_pGRMaterials[1]->DecrementReferenceCount();
			m_pGRMaterials[1] = NULL;
		}
	}
	for ( int i = 0; i < 4; i++ )
	{
		m_pGRMaterials[2 + i]->DecrementReferenceCount();
		m_pGRMaterials[2 + i] = NULL;
	}
	m_pGRDiskMaterial->DecrementReferenceCount();
	m_pGRDiskMaterial = NULL;
	if ( m_pMaterial480 )
	{
		m_pMaterial480->DecrementReferenceCount();
		m_pMaterial480 = NULL;
	}
	if ( m_pMaterial484 )
	{
		m_pMaterial484->DecrementReferenceCount();
		m_pMaterial484 = NULL;
	}
	if ( m_pMaterial488 )
	{
		m_pMaterial488->DecrementReferenceCount();
		m_pMaterial488->DeleteIfUnreferenced();
		m_pMaterial488 = NULL;
	}
	m_Texture490.Shutdown( false );
	m_Textures494[0].Shutdown( false );
	m_Textures494[1].Shutdown( false );
	m_Texture48c.Shutdown( false );
	for ( int i = 0; i < 2; i++ )
	{
		for ( int j = 0; j < 5; j++ )
		{
			if ( m_pMaterials6b0[i][j] )
			{
				m_pMaterials6b0[i][j]->DecrementReferenceCount();
				m_pMaterials6b0[i][j] = NULL;
			}
		}
	}
	m_Texture6dc.Shutdown( false );
	m_Texture6ec.Shutdown( false );
	m_Texture6f0.Shutdown( false );
	m_Texture6f4.Shutdown( false );
	m_Texture6f8.Shutdown( false );
	m_Texture6fc.Shutdown( false );
	m_Texture700.Shutdown( false );
	if ( m_pMaterials704[0] )
	{
		m_pMaterials704[0]->DecrementReferenceCount();
		m_pMaterials704[0]->DeleteIfUnreferenced();
		m_pMaterials704[0] = NULL;
	}
	if ( m_pMaterials704[1] )
	{
		m_pMaterials704[1]->DecrementReferenceCount();
		m_pMaterials704[1] = NULL;
	}
	if ( m_pMaterials704[2] )
	{
		m_pMaterials704[2]->DecrementReferenceCount();
		m_pMaterials704[2]->DeleteIfUnreferenced();
		m_pMaterials704[2] = NULL;
	}
	if ( m_pMaterials704[3] )
	{
		m_pMaterials704[3]->DecrementReferenceCount();
		m_pMaterials704[3]->DeleteIfUnreferenced();
		m_pMaterials704[3] = NULL;
	}
	m_bUnknown32d = false;
	m_bUnknown330 = false;
}
