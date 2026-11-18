//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred lights (directional, point, spot), the light
//			spawner and the renderer settings entity.
//
//=============================================================================//

#include "cbase.h"
#include "c_newlights.h"
#include "newrenderer.h"
#include "newpostprocess.h"
#include "toolframework_client.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nr_debug_force_shadowmap_res( "nr_debug_force_shadowmap_res", "-1", 0, "Only for debugging. Enforces all the shadow maps to specified resolution. 0 - Low 1 - Medium 2 - High", true, -1.0f, true, 2.0f );
ConVar nr_debug_force_light_entity_updates( "nr_debug_force_light_entity_updates", "0", 0, "Forces all light entities to run clientthink even if they are static or stationary" );
ConVar nr_debug_force_lightstyle( "nr_debug_force_lightstyle", "0", 0, "0-13 >> 13 for custom string specified by nr_debug_force_lightstyle_custom_string" );
ConVar nr_debug_force_lightstyle_custom_string( "nr_debug_force_lightstyle_custom_string", "1", 0 );
ConVar nr_debug_force_dynamic_on_all_stationary_lights( "nr_debug_force_dynamic_on_all_stationary_lights", "0", 0 );

IMPLEMENT_CLIENTCLASS_DT( C_NewLightDir, DT_NewLightDir, CNewLightDir )
	RecvPropBool( RECVINFO( m_bLightEnv ) ),
	RecvPropFloat( RECVINFO( m_fPushbackDist ) ),
	RecvPropBool( RECVINFO( m_bEnableGodRays ) ),
	RecvPropFloat( RECVINFO( m_fDensity ) ),
	RecvPropFloat( RECVINFO( m_fWeight ) ),
	RecvPropFloat( RECVINFO( m_fDecay ) ),
	RecvPropFloat( RECVINFO( m_fExposure ) ),
	RecvPropFloat( RECVINFO( m_fDistFactor ) ),
	RecvPropFloat( RECVINFO( m_fDiskRadius ) ),
	RecvPropFloat( RECVINFO( m_fDiskInnerSizePercent ) ),
	RecvPropInt( RECVINFO( m_tColorInner ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_tColorOuter ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_tColorRays ), 0, RecvProxy_IntToColor32 ),
	RecvPropBool( RECVINFO( m_bUseToneMapRays ) ),
	RecvPropBool( RECVINFO( m_bBoundsReady ) ),
	RecvPropVector( RECVINFO( m_vecBounds_Min ) ),
	RecvPropVector( RECVINFO( m_vecBounds_Max ) ),
	RecvPropString( RECVINFO( lightName ) ),
END_RECV_TABLE()

void C_NewLightDir::Spawn( void )
{
	MarkMessageReceived();
	SetSolid( SOLID_NONE );
}

void C_NewLightDir::Release( void )
{
	g_NewPostProcess.RemoveGodRaysDir( &m_GodRays );
	BaseClass::Release();
}


IMPLEMENT_CLIENTCLASS_DT( C_NewLightPoint, DT_NewLightPoint, CNewLightPoint )
	RecvPropBool( RECVINFO( m_bLEditorSelected ) ),
	RecvPropBool( RECVINFO( m_bEnabled ) ),
	RecvPropInt( RECVINFO( m_iStyle ) ),
	RecvPropInt( RECVINFO( m_tColorAmbient ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_tColor ), 0, RecvProxy_IntToColor32 ),
	RecvPropFloat( RECVINFO( m_fIntensity ) ),
	RecvPropFloat( RECVINFO( m_fSpecMultiplier ) ),
	RecvPropFloat( RECVINFO( m_fRange ) ),
	RecvPropInt( RECVINFO( m_tLightType ) ),
	RecvPropBool( RECVINFO( m_bHasShadow ) ),
	RecvPropInt( RECVINFO( m_tShadowLod ) ),
	RecvPropFloat( RECVINFO( m_fShadowRadius ) ),
	RecvPropBool( RECVINFO( m_bShadowFaceX ) ),
	RecvPropBool( RECVINFO( m_bShadowFaceX_Minus ) ),
	RecvPropBool( RECVINFO( m_bShadowFaceY ) ),
	RecvPropBool( RECVINFO( m_bShadowFaceY_Minus ) ),
	RecvPropBool( RECVINFO( m_bShadowFaceZ ) ),
	RecvPropBool( RECVINFO( m_bShadowFaceZ_Minus ) ),
	RecvPropFloat( RECVINFO( m_fNearZ ) ),
	RecvPropFloat( RECVINFO( m_fDepthBias ) ),
	RecvPropFloat( RECVINFO( m_fSlopeDepthBias ) ),
	RecvPropFloat( RECVINFO( m_fNormalBias ) ),
	RecvPropBool( RECVINFO( bTexLight ) ),
	RecvPropString( RECVINFO( texName ) ),
	RecvPropBool( RECVINFO( m_bNegLight ) ),
	RecvPropInt( RECVINFO( m_bLightnGodRayMode ) ),
	RecvPropBool( RECVINFO( m_bEnableGodRays ) ),
	RecvPropFloat( RECVINFO( m_fDensity ) ),
	RecvPropFloat( RECVINFO( m_fWeight ) ),
	RecvPropFloat( RECVINFO( m_fDecay ) ),
	RecvPropFloat( RECVINFO( m_fExposure ) ),
	RecvPropFloat( RECVINFO( m_fDistFactor ) ),
	RecvPropFloat( RECVINFO( m_fDiskRadius ) ),
	RecvPropInt( RECVINFO( m_tColorInner ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_tColorRays ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_nGodRaysType ) ),
	RecvPropFloat( RECVINFO( m_fDiskInnerSizePercent ) ),
	RecvPropInt( RECVINFO( m_tColorOuter ), 0, RecvProxy_IntToColor32 ),
	RecvPropFloat( RECVINFO( m_fEll_FR_ConstA ) ),
	RecvPropFloat( RECVINFO( m_fEll_FR_ConstB ) ),
	RecvPropFloat( RECVINFO( m_fEll_SR_ConstA ) ),
	RecvPropFloat( RECVINFO( m_fEll_SR_ConstB ) ),
	RecvPropFloat( RECVINFO( m_fEll_RRF_ConstA ) ),
	RecvPropFloat( RECVINFO( m_fEll_RRF_ConstB ) ),
	RecvPropFloat( RECVINFO( m_fRotSpeed ) ),
	RecvPropFloat( RECVINFO( m_fRotPatternFreq ) ),
	RecvPropBool( RECVINFO( m_bEnableWorldSpace ) ),
	RecvPropFloat( RECVINFO( m_fAlphaDiskInner ) ),
	RecvPropFloat( RECVINFO( m_fAlphaDiskOuter ) ),
	RecvPropBool( RECVINFO( m_bUseToneMapRays ) ),
	RecvPropBool( RECVINFO( m_bUseToneMapDisk ) ),
	RecvPropString( RECVINFO( lightName ) ),
	RecvPropBool( RECVINFO( m_bSRO_Brush ) ),
	RecvPropBool( RECVINFO( m_bSRO_StaticProp ) ),
	RecvPropBool( RECVINFO( m_bSRO_DynProps ) ),
	RecvPropBool( RECVINFO( m_bSRO_Trans ) ),
END_RECV_TABLE()

void C_NewLightPoint::Spawn( void )
{
	MarkMessageReceived();
	SetSolid( SOLID_NONE );
	SetRenderMode( kRenderNone );
}

void C_NewLightPoint::Activate( void )
{
	BaseClass::Activate();
}

void C_NewLightPoint::Release( void )
{
	g_NewRenderer.RemovePointLight( &m_Light );
	g_NewPostProcess.RemoveGodRaysPoint( &m_GodRays );
	BaseClass::Release();
}

void C_NewLightPoint::UpdateVisibility()
{
	if ( ShouldDraw() && !IsDormant() && ( !ToolsEnabled() || IsEnabledInToolView() ) )
	{
		AddToLeafSystem();
	}
	else
	{
		RemoveFromLeafSystem();
	}
}

int C_NewLightPoint::DrawModel( int flags )
{
	m_Light.m_bDrawnThisFrame = true;
	for ( int i = 0; i < 6; i++ )
	{
		newLightShadowFace_t &face = m_Light.m_Faces[i];
		if ( face.m_nShadowType > 0 && ( face.m_nShadowType != 1 || !face.m_bRendered ) )
		{
			face.m_nUpdateCount++;
			face.m_bNeedsUpdate = true;
		}
	}
	return 0;
}


IMPLEMENT_CLIENTCLASS_DT( C_NewLightSpot, DT_NewLightSpot, CNewLightSpot )
	RecvPropBool( RECVINFO( m_bLEditorSelected ) ),
	RecvPropBool( RECVINFO( m_bReverseDir ) ),
	RecvPropBool( RECVINFO( m_bEnabled ) ),
	RecvPropInt( RECVINFO( m_iStyle ) ),
	RecvPropInt( RECVINFO( m_tColorAmbient ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_tColor ), 0, RecvProxy_IntToColor32 ),
	RecvPropFloat( RECVINFO( m_fIntensity ) ),
	RecvPropFloat( RECVINFO( m_fSpecMultiplier ) ),
	RecvPropFloat( RECVINFO( m_fRange ) ),
	RecvPropVector( RECVINFO( m_vecDir ) ),
	RecvPropFloat( RECVINFO( phi ) ),
	RecvPropFloat( RECVINFO( theta ) ),
	RecvPropFloat( RECVINFO( angularFallOff ) ),
	RecvPropInt( RECVINFO( m_tLightType ) ),
	RecvPropBool( RECVINFO( m_bHasShadow ) ),
	RecvPropInt( RECVINFO( m_tShadowLod ) ),
	RecvPropFloat( RECVINFO( m_fShadowRadius ) ),
	RecvPropFloat( RECVINFO( m_fNearZ ) ),
	RecvPropFloat( RECVINFO( m_fDepthBias ) ),
	RecvPropFloat( RECVINFO( m_fSlopeDepthBias ) ),
	RecvPropFloat( RECVINFO( m_fNormalBias ) ),
	RecvPropFloat( RECVINFO( m_fShadowFOV ) ),
	RecvPropBool( RECVINFO( bTexLight ) ),
	RecvPropString( RECVINFO( texName ) ),
	RecvPropInt( RECVINFO( m_nTexCookieFramesX ) ),
	RecvPropInt( RECVINFO( m_nTexCookieFramesY ) ),
	RecvPropFloat( RECVINFO( m_fTexCookieFps ) ),
	RecvPropBool( RECVINFO( bTexCookieScrollMode ) ),
	RecvPropFloat( RECVINFO( m_fTexCookieScrollSpeedU ) ),
	RecvPropFloat( RECVINFO( m_fTexCookieScrollSpeedV ) ),
	RecvPropBool( RECVINFO( m_bNegLight ) ),
	RecvPropInt( RECVINFO( m_bLightnGodRayMode ) ),
	RecvPropBool( RECVINFO( m_bEnableGodRays ) ),
	RecvPropFloat( RECVINFO( m_fDensity ) ),
	RecvPropFloat( RECVINFO( m_fWeight ) ),
	RecvPropFloat( RECVINFO( m_fDecay ) ),
	RecvPropFloat( RECVINFO( m_fExposure ) ),
	RecvPropFloat( RECVINFO( m_fDistFactor ) ),
	RecvPropFloat( RECVINFO( m_fDiskRadius ) ),
	RecvPropInt( RECVINFO( m_tColorInner ), 0, RecvProxy_IntToColor32 ),
	RecvPropInt( RECVINFO( m_tColorRays ), 0, RecvProxy_IntToColor32 ),
	RecvPropString( RECVINFO( lightName ) ),
	RecvPropBool( RECVINFO( m_bSRO_Brush ) ),
	RecvPropBool( RECVINFO( m_bSRO_StaticProp ) ),
	RecvPropBool( RECVINFO( m_bSRO_DynProps ) ),
	RecvPropBool( RECVINFO( m_bSRO_Trans ) ),
END_RECV_TABLE()

void C_NewLightSpot::Spawn( void )
{
	MarkMessageReceived();
	SetSolid( SOLID_NONE );
	SetRenderMode( kRenderNone );
}

void C_NewLightSpot::Release( void )
{
	g_NewRenderer.RemoveSpotLight( &m_Light );
	g_NewPostProcess.RemoveGodRaysSpot( &m_GodRays );
	BaseClass::Release();
}

void C_NewLightSpot::UpdateVisibility()
{
	if ( ShouldDraw() && !IsDormant() && ( !ToolsEnabled() || IsEnabledInToolView() ) )
	{
		AddToLeafSystem();
	}
	else
	{
		RemoveFromLeafSystem();
	}
}

int C_NewLightSpot::DrawModel( int flags )
{
	m_Light.m_bDrawnThisFrame = true;
	newLightShadowFace_t &face = m_Light.m_Face;
	if ( face.m_nShadowType > 0 && ( face.m_nShadowType != 1 || !face.m_bRendered ) )
	{
		face.m_nUpdateCount++;
		face.m_bNeedsUpdate = true;
	}
	return 0;
}


IMPLEMENT_CLIENTCLASS_DT( C_NewLightSpawner, DT_NewLightSpawner, CNewLightsSpawner )
	RecvPropInt( RECVINFO( m_nLightType ) ),
	RecvPropInt( RECVINFO( m_nNumLights ) ),
	RecvPropInt( RECVINFO( m_nNumLightsInRow ) ),
	RecvPropFloat( RECVINFO( m_fLightRange ) ),
	RecvPropFloat( RECVINFO( m_fLightIntensity ) ),
	RecvPropFloat( RECVINFO( m_fRowSpacing ) ),
	RecvPropFloat( RECVINFO( m_fColSpacing ) ),
	RecvPropBool( RECVINFO( m_bRandomColor ) ),
	RecvPropInt( RECVINFO( m_tColor ), 0, RecvProxy_IntToColor32 ),
	RecvPropVector( RECVINFO( m_vecSpawnDir_Forward ) ),
	RecvPropVector( RECVINFO( m_vecSpawnDir_Right ) ),
END_RECV_TABLE()

void C_NewLightSpawner::Spawn( void )
{
	MarkMessageReceived();
	SetSolid( SOLID_NONE );
	SetNextClientThink( CLIENT_THINK_ALWAYS );

	for ( int i = 0; i < MAX_SPAWNED_LIGHTS; i++ )
	{
		m_pLights[i] = NULL;
	}
}

void C_NewLightSpawner::Release( void )
{
	Msg( "NewLightsSpawner >>>> Removing %d Lights.... \n", m_nNumLights );
	for ( int i = 0; i < m_nLightsCreated; i++ )
	{
		g_NewRenderer.RemoveCodeLight( m_pLights[i] );
		m_pLights[i] = NULL;
	}
	Msg( "NewLightsSpawner >>>> %d Lights REMOVED!! \n", m_nNumLights );

	BaseClass::Release();
}


IMPLEMENT_CLIENTCLASS_DT( C_NewRendererSettings, DT_NewLightRendererSettings, CNewRendererSettings )
	RecvPropInt( RECVINFO( m_nNerf4Ways ) ),
	RecvPropInt( RECVINFO( m_nDisableGbufferOnSecondaryCams ) ),
	RecvPropInt( RECVINFO( m_nDisableGbufferOnRefractions ) ),
	RecvPropInt( RECVINFO( m_nDisableGbufferOnReflections ) ),
END_RECV_TABLE()

void C_NewRendererSettings::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	g_NewRenderer.SetNerf4Ways( m_nNerf4Ways != 0 );
	g_NewRenderer.SetDisableGbufferOnSecondaryCams( m_nDisableGbufferOnSecondaryCams != 0 );
	g_NewRenderer.SetDisableGbufferOnRefractions( m_nDisableGbufferOnRefractions != 0 );
	g_NewRenderer.SetDisableGbufferOnReflections( m_nDisableGbufferOnReflections != 0 );
}

void C_NewRendererSettings::Spawn( void )
{
	MarkMessageReceived();
}


void newLightPoint_t::Reset()
{
	m_bActive = false;
	m_vecOrigin.Init( 0.0f, 0.0f, 0.0f );
	m_flRange = 1000.0f;
	m_vecUnknown18.Init( 0.0f, 0.0f, 0.0f );
	m_vecColor.Init( 1.0f, 1.0f, 1.0f );
	m_flMaxDist = FLT_MAX;
	m_nUnknown34[0] = 0;
	m_nUnknown34[1] = 0;

	for ( int i = 0; i < 6; i++ )
	{
		m_bFaceEnabled[i] = false;

		newLightShadowFace_t &face = m_Faces[i];
		face.m_nShadowType = 0;
		face.m_flParams[0] = 0.0f;
		face.m_flParams[1] = 0.0002f;
		face.m_flParams[2] = 2.0f;
		face.m_flParams[3] = 1.0f;
		face.m_flParams[4] = 0.0f;
		face.m_flParams[5] = 0.1f;
		face.m_flParams[6] = 90.0f;
		face.m_angAngles.Init();
		face.m_vecOrigin.Init();
		face.m_flMinusOne = -1.0f;
		face.m_nIndex = -1;
		face.m_vecUnknown4c.Init();
		MatrixSetIdentity( face.m_matShadow );
		face.m_bNeedsUpdate = false;
		face.m_bRendered = false;
		face.m_nUpdateCount = 100;
		face.m_bState[0] = false;
		face.m_bState[1] = false;
		face.m_bState[2] = false;
		face.m_bState[3] = false;
		face.m_bState[4] = false;
		face.m_bFlags[0] = true;
		face.m_bFlags[1] = true;
		face.m_bFlags[2] = true;
		face.m_bFlags[3] = true;
	}

	m_bHasCookie = false;
	m_CookieTexture.Shutdown( false );
	MatrixSetIdentity( m_matCookie );
	m_bEditorSelected = false;
	m_nQualityLevel = 1;
	m_bUnknown4b8 = false;
	m_bUnknown4b9 = false;
	memset( m_Data, 0, sizeof( m_Data ) );
	m_bDrawnThisFrame = false;
	m_vecUnknown4a4 = vec3_origin;
	m_vecUnknown498 = vec3_origin;
}

void newLightSpot_t::Reset()
{
	m_bActive = false;
	m_vecOrigin.Init( 0.0f, 0.0f, 0.0f );
	m_flRange = 1000.0f;
	m_vecUnknown18.Init( 0.0f, 0.0f, 0.0f );
	m_vecColor.Init( 1.0f, 1.0f, 1.0f );
	m_flMaxDist = FLT_MAX;
	m_nUnknown34 = 0;
	m_vecDirection = vec3_origin;
	m_flOuterAngle = DEG2RAD( 60.0f );
	m_flInnerAngle = DEG2RAD( 15.0f );
	m_flUnknown4c = 2.0f;
	m_bUnknown50 = false;
	m_nUnknown58 = 0;
	m_nUnknown54 = 0;
	m_nUnknown5c = 0;
	m_nUnknown60 = 0;

	newLightShadowFace_t &face = m_Face;
	face.m_nShadowType = 0;
	face.m_flParams[0] = 0.0f;
	face.m_flParams[1] = 0.0002f;
	face.m_flParams[2] = 2.0f;
	face.m_flParams[3] = 1.0f;
	face.m_flParams[4] = 0.0f;
	face.m_flParams[5] = 0.1f;
	face.m_flParams[6] = 90.0f;
	face.m_angAngles.Init();
	face.m_vecOrigin.Init();
	face.m_flMinusOne = -1.0f;
	face.m_nIndex = -1;
	face.m_vecUnknown4c.Init();
	MatrixSetIdentity( face.m_matShadow );
	face.m_bNeedsUpdate = false;
	face.m_bRendered = false;
	face.m_nUpdateCount = 100;
	face.m_bState[0] = false;
	face.m_bState[1] = false;
	face.m_bState[2] = false;
	face.m_bState[3] = false;
	face.m_bState[4] = false;
	face.m_bFlags[0] = true;
	face.m_bFlags[1] = true;
	face.m_bFlags[2] = true;
	face.m_bFlags[3] = true;

	m_bHasCookie = false;
	m_CookieTexture.Shutdown( false );
	MatrixSetIdentity( m_matCookie );
	m_nUnknown158 = 1;
	m_nUnknown15c = 0;
	m_nUnknown160 = 0;
	m_flUnknown164 = 1.0f;
	m_flUnknown168 = 1.0f;
	m_flUnknown16c[0] = 0.0f;
	m_flUnknown16c[1] = 0.0f;
	m_flUnknown16c[2] = 0.0f;
	m_flUnknown16c[3] = 0.0f;
	m_bUnknown17c = false;
	m_flUnknown180 = 0.0f;
	m_flUnknown184 = 1.0f;
	m_bEditorSelected = false;
	m_nQualityLevel = 1;
	m_bUnknown1ac = false;
	m_bUnknown1ad = false;
	memset( m_Data, 0, sizeof( m_Data ) );
	m_vecUnknown194 = vec3_origin;
	m_vecUnknown188 = vec3_origin;
	m_bDrawnThisFrame = false;
}
