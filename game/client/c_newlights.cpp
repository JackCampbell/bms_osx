//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred lights (directional, point, spot), the light
//			spawner and the renderer settings entity.
//
//=============================================================================//

#include "cbase.h"
#include "recvproxy_color.h"
#include "c_newlights.h"
#include "newrenderer.h"
#include "newpostprocess.h"
#include "toolframework_client.h"
#include "mathlib/camera.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nr_debug_force_shadowmap_res( "nr_debug_force_shadowmap_res", "-1", 0, "Only for debugging. Enforces all the shadow maps to specified resolution. 0 - Low 1 - Medium 2 - High", true, -1.0f, true, 2.0f );
ConVar nr_debug_force_light_entity_updates( "nr_debug_force_light_entity_updates", "0", 0, "Forces all light entities to run clientthink even if they are static or stationary" );
ConVar nr_debug_force_lightstyle( "nr_debug_force_lightstyle", "0", 0, "0-13 >> 13 for custom string specified by nr_debug_force_lightstyle_custom_string" );
ConVar nr_debug_force_lightstyle_custom_string( "nr_debug_force_lightstyle_custom_string", "1", 0 );
ConVar nr_debug_force_dynamic_on_all_stationary_lights( "nr_debug_force_dynamic_on_all_stationary_lights", "0", 0 );

extern ConVar nr_debug_light_mesh_volumesize_large;

#ifdef _MSC_VER
#define ColorToLinear( vecOut, color, flScale ) \
	do { \
		(vecOut).x = GammaToLinearFullRange( (color).r * ( 1.0f / 255.0f ) ); \
		(vecOut).y = GammaToLinearFullRange( (color).g * ( 1.0f / 255.0f ) ); \
		(vecOut).z = GammaToLinearFullRange( (color).b * ( 1.0f / 255.0f ) ); \
		(vecOut) *= (color).a * ( 1.0f / 255.0f ) * (flScale); \
	} while ( 0 )
#else
static inline void ColorToLinear( Vector &vecOut, const color32 &color, float flScale )
{
	vecOut.x = GammaToLinearFullRange( color.r * ( 1.0f / 255.0f ) );
	vecOut.y = GammaToLinearFullRange( color.g * ( 1.0f / 255.0f ) );
	vecOut.z = GammaToLinearFullRange( color.b * ( 1.0f / 255.0f ) );
	vecOut *= color.a * ( 1.0f / 255.0f ) * flScale;
}
#endif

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
	RecvPropInt( RECVINFO( m_tColorInner ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tColorOuter ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tColorRays ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropBool( RECVINFO( m_bUseToneMapRays ) ),
	RecvPropBool( RECVINFO( m_bBoundsReady ) ),
	RecvPropVector( RECVINFO( m_vecBounds_Min ) ),
	RecvPropVector( RECVINFO( m_vecBounds_Max ) ),
	RecvPropString( RECVINFO( lightName ) ),
END_RECV_TABLE()

C_NewLightDir::C_NewLightDir()
{
	m_bLightEnv = true;
	m_fPushbackDist = 5000.0f;
	m_bEnableGodRays = true;
	m_fDensity = 1.0f;
	m_fWeight = 1.0f;
	m_fDecay = 1.0f;
	m_fExposure = 2.5f;
	m_fDistFactor = 1.0f;
	m_fDiskRadius = 0.02f;
	m_fDiskInnerSizePercent = 0.8f;
	{ color32 c = { 255, 255, 255, 255 }; m_tColorInner = c; }
	{ color32 c = { 255, 255, 255, 255 }; m_tColorOuter = c; }
	{ color32 c = { 255, 255, 255, 255 }; m_tColorRays = c; }
	m_bUseToneMapRays = true;
	m_bBoundsReady = false;
	m_vecBounds_Min.Init( 0.0f, 0.0f, 0.0f );
	m_vecBounds_Max.Init( 0.0f, 0.0f, 0.0f );
	m_GodRays.m_pOwner = this;
}

void C_NewLightDir::Spawn( void )
{
	BaseClass::Spawn();
	SetSolid( SOLID_NONE );
}

inline void C_NewLightDir::UpdateGodRaysInline( void )
{
	m_GodRays.m_bActive = m_bEnableGodRays;
	if ( m_fPushbackDist < 1.0f )
	{
		if ( m_bBoundsReady )
		{
			m_fPushbackDist = ( m_vecBounds_Max - m_vecBounds_Min ).Length();
		}
		else
		{
			m_fPushbackDist = 0.0f;
		}
	}

	QAngle angles = GetAbsAngles();
	angles.x *= -1.0f;
	angles.z *= 0.0f;
	Vector vecForward;
	AngleVectors( angles, &vecForward );
	m_GodRays.m_vecDirection = -vecForward * m_fPushbackDist;
	m_GodRays.m_flDensity = m_fDensity;
	m_GodRays.m_flWeight = m_fWeight;
	m_GodRays.m_flDecay = m_fDecay;
	m_GodRays.m_flExposure = m_fExposure;
	m_GodRays.m_flDistFactor = m_fDistFactor;
	m_GodRays.m_flDiskRadius = m_fDiskRadius;
	m_GodRays.m_flDiskInnerSizePercent = m_fDiskInnerSizePercent;
	ColorToLinear( m_GodRays.m_vecColorInner, m_tColorInner, 1.0f );
	ColorToLinear( m_GodRays.m_vecColorOuter, m_tColorOuter, 1.0f );
	ColorToLinear( m_GodRays.m_vecColorRays, m_tColorRays, 1.0f );
	m_GodRays.m_bUseToneMapRays = m_bUseToneMapRays;
}

void C_NewLightDir::UpdateGodRays( void )
{
	UpdateGodRaysInline();
}

void C_NewLightDir::ClientThink( void )
{
	UpdateGodRaysInline();
	BaseClass::ClientThink();
}

void C_NewLightDir::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );
	if ( type != DATA_UPDATE_CREATED )
		return;

	UpdateGodRaysInline();
	g_NewPostProcess.AddGodRaysDir( &m_GodRays );
	SetNextClientThink( CLIENT_THINK_ALWAYS );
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
	RecvPropInt( RECVINFO( m_tColorAmbient ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tColor ), 0, RecvProxy_Int32ToColor32 ),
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
	RecvPropInt( RECVINFO( m_tColorInner ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tColorRays ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_nGodRaysType ) ),
	RecvPropFloat( RECVINFO( m_fDiskInnerSizePercent ) ),
	RecvPropInt( RECVINFO( m_tColorOuter ), 0, RecvProxy_Int32ToColor32 ),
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

C_NewLightPoint::C_NewLightPoint() :
	m_nUnknown68c( 0 ),
	m_bEnabled( true ),
	m_fIntensity( 5000.0f ),
	m_fSpecMultiplier( 1.0f ),
	m_fRange( 100.0f ),
	m_tLightType( 0 ),
	m_bHasShadow( false ),
	m_tShadowLod( 0 ),
	m_fShadowRadius( -1.0f ),
	m_bShadowFaceX( true ),
	m_bShadowFaceX_Minus( true ),
	m_bShadowFaceY( true ),
	m_bShadowFaceY_Minus( true ),
	m_bShadowFaceZ( true ),
	m_bShadowFaceZ_Minus( true )
{
	color32 clr = { 255, 255, 255, 1 };
	m_tColor = clr;
	m_fNearZ = 10.0f;
	m_fDepthBias = 0.0002f;
	m_fSlopeDepthBias = 2.0f;
	m_fNormalBias = 1.0f;
	bTexLight = false;
	m_bNegLight = false;
	m_GodRays.m_pOwner = this;
	m_Light.Reset();
#ifdef _MSC_VER
	{ color32 c = { 255, 255, 255, 255 }; m_tColorInner = c; }
	{ color32 c = { 255, 255, 255, 255 }; m_tColorRays = c; }
	{ color32 c = { 255, 255, 255, 255 }; m_tColorOuter = c; }
#endif
	m_bEnableGodRays = true;
	m_fDensity = 1.0f;
	m_fWeight = 1.0f;
	m_fDecay = 1.0f;
	m_fExposure = 2.5f;
	m_fDistFactor = 1.0f;
	m_fDiskRadius = 0.02f;
#ifndef _MSC_VER
	{ color32 c = { 255, 255, 255, 255 }; m_tColorInner = c; }
	{ color32 c = { 255, 255, 255, 255 }; m_tColorRays = c; }
#endif
	m_nGodRaysType = 0;
	m_fDiskInnerSizePercent = 1.0f;
#ifndef _MSC_VER
	{ color32 c = { 255, 255, 255, 255 }; m_tColorOuter = c; }
#endif
	m_fEll_FR_ConstA = 1.0f;
	m_fEll_FR_ConstB = 0.0f;
	m_fEll_SR_ConstA = 1.0f;
	m_fEll_SR_ConstB = 0.0f;
	m_fEll_RRF_ConstA = 1.0f;
	m_fEll_RRF_ConstB = 0.0f;
	m_fRotSpeed = 0.0f;
	m_fRotPatternFreq = 10.0f;
	m_bEnableWorldSpace = false;
	m_fAlphaDiskInner = 1.0f;
	m_fAlphaDiskOuter = 1.0f;
	m_bUseToneMapRays = true;
	m_bUseToneMapDisk = true;
	m_Light.m_pOwner = this;
	m_bSRO_Brush = true;
	m_bSRO_StaticProp = true;
	m_bSRO_DynProps = true;
	m_bSRO_Trans = true;
}

void C_NewLightPoint::Spawn( void )
{
	BaseClass::Spawn();
	SetSolid( SOLID_NONE );
	SetRenderMode( kRenderNone );
}

void C_NewLightPoint::Activate( void )
{
	BaseClass::Activate();
}

inline void C_NewLightPoint::SetupCookieTextureInline( void )
{
	m_Light.m_nUnknown34[1] = m_tLightType;
	m_Light.m_bFaceEnabled[0] = m_bShadowFaceX;
	m_Light.m_bFaceEnabled[1] = m_bShadowFaceX_Minus;
	m_Light.m_bFaceEnabled[2] = m_bShadowFaceY;
	m_Light.m_bFaceEnabled[3] = m_bShadowFaceY_Minus;
	m_Light.m_bFaceEnabled[4] = m_bShadowFaceZ;
	m_Light.m_bFaceEnabled[5] = m_bShadowFaceZ_Minus;

	int nShadowType = m_bHasShadow ? m_tLightType + 1 : 0;
	if ( nr_debug_force_dynamic_on_all_stationary_lights.GetBool() && nShadowType == 2 )
	{
		m_tLightType = 2;
		nShadowType = 3;
	}

	for ( int i = 0; i < 6; i++ )
	{
		m_Light.m_Faces[i].m_nShadowType = m_Light.m_bFaceEnabled[i] ? nShadowType : 0;
		m_Light.m_Faces[i].m_nShadowRes = nr_debug_force_shadowmap_res.GetInt() >= 0 ? nr_debug_force_shadowmap_res.GetInt() : m_tShadowLod;
		m_Light.m_Faces[i].m_flParams[1] = m_fDepthBias;
		m_Light.m_Faces[i].m_flParams[2] = m_fSlopeDepthBias;
		m_Light.m_Faces[i].m_flParams[3] = m_fNormalBias;
		m_Light.m_Faces[i].m_flParams[4] = m_fNearZ;
		m_Light.m_Faces[i].m_flParams[6] = 90.0f;
		m_Light.m_Faces[i].m_bFlags[0] = m_bSRO_Brush;
		m_Light.m_Faces[i].m_bFlags[1] = m_bSRO_StaticProp;
		m_Light.m_Faces[i].m_bFlags[2] = m_bSRO_DynProps;
		m_Light.m_Faces[i].m_bFlags[3] = m_bSRO_Trans;
	}

	m_Light.m_bHasCookie = bTexLight;
	if ( bTexLight && !m_Light.m_CookieTexture.IsValid() )
	{
		m_Light.m_CookieTexture.Init( materials->FindTexture( texName, TEXTURE_GROUP_CLIENT_EFFECTS, true, 0 ) );
	}
}

void C_NewLightPoint::SetupCookieTexture( void )
{
	SetupCookieTextureInline();
}

void C_NewLightPoint::UpdateLight( void )
{
	float flStyle = CNewRenderer::GetLightStyleValue( m_iStyle );
	if ( nr_debug_force_lightstyle.GetInt() > 0 )
	{
		flStyle = CNewRenderer::GetDebugLightStyleValue( nr_debug_force_lightstyle.GetInt() );
	}

	m_Light.m_bActive = m_bEnabled;
	m_Light.m_vecOrigin = GetAbsOrigin();
	m_Light.m_flRange = m_fRange;
	m_Light.m_vecUnknown498 = m_Light.m_vecOrigin + Vector( -m_fRange, -m_fRange, -m_fRange );
	m_Light.m_vecUnknown4a4 = m_Light.m_vecOrigin + Vector( m_Light.m_flRange, m_Light.m_flRange, m_Light.m_flRange );
	m_Light.m_vecColor.x = GammaToLinearFullRange( m_tColor.r * ( 1.0f / 255.0f ) );
	m_Light.m_vecColor.y = GammaToLinearFullRange( m_tColor.g * ( 1.0f / 255.0f ) );
	m_Light.m_vecColor.z = GammaToLinearFullRange( m_tColor.b * ( 1.0f / 255.0f ) );
	m_Light.m_vecUnknown18.x = GammaToLinearFullRange( m_tColorAmbient.r * ( 1.0f / 255.0f ) );
	m_Light.m_vecUnknown18.y = GammaToLinearFullRange( m_tColorAmbient.g * ( 1.0f / 255.0f ) );
	m_Light.m_vecUnknown18.z = GammaToLinearFullRange( m_tColorAmbient.b * ( 1.0f / 255.0f ) );
#ifdef _MSC_VER
	float flIntensity = m_fIntensity * flStyle;
	*(float *)&m_Light.m_nUnknown34[0] = m_fSpecMultiplier;
	m_Light.m_flMaxDist = flIntensity;
#else
	m_Light.m_flMaxDist = flStyle * m_fIntensity;
	*(float *)&m_Light.m_nUnknown34[0] = m_fSpecMultiplier;
#endif

	for ( int i = 0; i < 6; i++ )
	{
		m_Light.m_Faces[i].m_vecOrigin = m_Light.m_vecOrigin;
		m_Light.m_Faces[i].m_flParams[5] = m_fRange;
	}

	if ( bTexLight )
	{
		VMatrix matLight = SetupMatrixOrgAngles( GetAbsOrigin(), GetAbsAngles() );
		matLight.InverseGeneral( m_Light.m_matCookie );
	}

	m_Light.m_bEditorSelected = m_bLEditorSelected;
}

void C_NewLightPoint::UpdateGodRays( void )
{
	m_GodRays.m_bActive = ( m_bEnabled && m_bEnableGodRays ) ? 1 : 0;

	float flStyle = CNewRenderer::GetLightStyleValue( m_iStyle );
	if ( nr_debug_force_lightstyle.GetInt() > 0 )
	{
		flStyle = CNewRenderer::GetDebugLightStyleValue( nr_debug_force_lightstyle.GetInt() );
	}

	m_GodRays.m_vecOrigin = GetAbsOrigin();
	m_GodRays.m_flDensity = m_fDensity;
	m_GodRays.m_flWeight = m_fWeight;
	m_GodRays.m_flDecay = m_fDecay;
	m_GodRays.m_flExposure = m_fExposure;
	m_GodRays.m_flDistFactor = m_fDistFactor;
	m_GodRays.m_flDiskRadius = m_fDiskRadius;
	ColorToLinear( m_GodRays.m_vecColorInner, m_tColorInner, flStyle );
	ColorToLinear( m_GodRays.m_vecColorRays, m_tColorRays, flStyle );
	m_GodRays.m_nGodRaysType = m_nGodRaysType;
	m_GodRays.m_flDiskInnerSizePercent = m_fDiskInnerSizePercent;
	ColorToLinear( m_GodRays.m_vecColorOuter, m_tColorOuter, flStyle );
#ifdef _MSC_VER
	m_GodRays.m_flEll_SR_ConstA = m_fEll_SR_ConstA;
	m_GodRays.m_flEll_SR_ConstB = m_fEll_SR_ConstB;
	m_GodRays.m_flEll_RRF_ConstA = m_fEll_RRF_ConstA;
	m_GodRays.m_flEll_RRF_ConstB = m_fEll_RRF_ConstB;
	m_GodRays.m_flEll_FR_ConstA = m_fEll_FR_ConstA;
	m_GodRays.m_flEll_FR_ConstB = m_fEll_FR_ConstB;
#else
	m_GodRays.m_flEll_FR_ConstA = m_fEll_FR_ConstA;
	m_GodRays.m_flEll_FR_ConstB = m_fEll_FR_ConstB;
	m_GodRays.m_flEll_SR_ConstA = m_fEll_SR_ConstA;
	m_GodRays.m_flEll_SR_ConstB = m_fEll_SR_ConstB;
	m_GodRays.m_flEll_RRF_ConstA = m_fEll_RRF_ConstA;
	m_GodRays.m_flEll_RRF_ConstB = m_fEll_RRF_ConstB;
#endif
	m_GodRays.m_flRotSpeed = m_fRotSpeed;
	m_GodRays.m_flRotPatternFreq = m_fRotPatternFreq;
	m_GodRays.m_bEnableWorldSpace = m_bEnableWorldSpace;
	m_GodRays.m_flAlphaDiskInner = m_fAlphaDiskInner;
	m_GodRays.m_flAlphaDiskOuter = m_fAlphaDiskOuter;
	m_GodRays.m_bUseToneMapRays = m_bUseToneMapRays;
	m_GodRays.m_bUseToneMapDisk = m_bUseToneMapDisk;
}

void C_NewLightPoint::ClientThink( void )
{
	switch ( m_nUnknown68c )
	{
	case 1:
		{
			float flStyle = CNewRenderer::GetLightStyleValue( m_iStyle );
			if ( nr_debug_force_lightstyle.GetInt() > 0 )
			{
				flStyle = CNewRenderer::GetDebugLightStyleValue( nr_debug_force_lightstyle.GetInt() );
			}
			m_Light.m_flMaxDist = flStyle * m_fIntensity;
			ColorToLinear( m_GodRays.m_vecColorInner, m_tColorInner, flStyle );
			ColorToLinear( m_GodRays.m_vecColorRays, m_tColorRays, flStyle );
			ColorToLinear( m_GodRays.m_vecColorOuter, m_tColorOuter, flStyle );
		}
		break;

	case 2:
		UpdateLight();
		break;

	case 3:
		UpdateGodRays();
		break;

	case 4:
		UpdateLight();
		UpdateGodRays();
		break;
	}

	BaseClass::ClientThink();
}

void C_NewLightPoint::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );
	if ( type == DATA_UPDATE_CREATED )
	{
		if ( m_bLightnGodRayMode == 0 || m_bLightnGodRayMode == 2 )
		{
			SetupCookieTextureInline();
			UpdateLight();
			for ( int i = 0; i < 6; i++ )
			{
				m_Light.m_Faces[i].m_flShadowRadius = m_fShadowRadius;
			}
			g_NewRenderer.AddPointLight( &m_Light );
		}

		if ( m_bLightnGodRayMode == 1 || m_bLightnGodRayMode == 2 )
		{
			UpdateGodRays();
			g_NewPostProcess.AddGodRaysPoint( &m_GodRays );
		}

		m_nUnknown68c = 0;
		if ( m_tLightType == 2 || nr_debug_force_light_entity_updates.GetBool() )
		{
			if ( m_bLightnGodRayMode == 2 )
				m_nUnknown68c = 4;
			else if ( m_bLightnGodRayMode == 0 )
				m_nUnknown68c = 2;
			else if ( m_bLightnGodRayMode == 1 )
				m_nUnknown68c = 3;
			else
				Msg( "NewLightPoint:: WTF ?? Dynamic Light Unknown Update Type." );
		}
		else if ( m_iStyle > 0 )
		{
			m_nUnknown68c = 1;
		}

		if ( m_nUnknown68c != 0 )
		{
			SetNextClientThink( CLIENT_THINK_ALWAYS );
		}
	}
	else
	{
		UpdateLight();
		UpdateGodRays();
	}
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
	newLightShadowFace_t *pFaces = m_Light.m_Faces;
	for ( int i = 0; i < 6; i++ )
	{
		newLightShadowFace_t &face = pFaces[i];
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
	RecvPropInt( RECVINFO( m_tColorAmbient ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tColor ), 0, RecvProxy_Int32ToColor32 ),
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
	RecvPropInt( RECVINFO( m_tColorInner ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropInt( RECVINFO( m_tColorRays ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropString( RECVINFO( lightName ) ),
	RecvPropBool( RECVINFO( m_bSRO_Brush ) ),
	RecvPropBool( RECVINFO( m_bSRO_StaticProp ) ),
	RecvPropBool( RECVINFO( m_bSRO_DynProps ) ),
	RecvPropBool( RECVINFO( m_bSRO_Trans ) ),
END_RECV_TABLE()

C_NewLightSpot::C_NewLightSpot() :
	m_nUnknown68c( 0 ),
	m_bReverseDir( false ),
	m_bEnabled( true ),
	m_fIntensity( 5000.0f ),
	m_fSpecMultiplier( 1.0f ),
	m_fRange( 100.0f ),
	phi( 0.0f ),
	theta( 0.0f ),
	angularFallOff( 0.0f ),
	m_tLightType( 0 ),
	m_bHasShadow( false ),
	m_tShadowLod( 0 ),
	m_fShadowRadius( -1.0f ),
	m_nTexCookieFramesX( 0 ),
	m_nTexCookieFramesY( 0 ),
	m_fTexCookieFps( 0.0f ),
	bTexCookieScrollMode( false ),
	m_fTexCookieScrollSpeedU( 0.0f ),
	m_fTexCookieScrollSpeedV( 0.0f )
{
	m_vecDir.Zero();
	color32 clr = { 255, 255, 255, 1 };
	m_tColor = clr;
	m_fNearZ = 10.0f;
	m_fDepthBias = 0.0002f;
	m_fSlopeDepthBias = 2.0f;
	m_fNormalBias = 1.0f;
	m_fShadowFOV = 0.0f;
	bTexLight = false;
	m_bNegLight = false;
	m_GodRays.m_pOwner = this;
	m_Light.Reset();
	m_Light.m_pOwner = this;
	m_bSRO_Brush = true;
	m_bSRO_StaticProp = true;
	m_bSRO_DynProps = true;
	m_bSRO_Trans = true;
}

void C_NewLightSpot::Spawn( void )
{
	BaseClass::Spawn();
	SetSolid( SOLID_NONE );
	SetRenderMode( kRenderNone );
}

void C_NewLightSpot::ClientThink( void )
{
#ifdef _MSC_VER
	switch ( m_nUnknown68c )
	{
	case 1:
		{
			float flStyle = CNewRenderer::GetLightStyleValue( m_iStyle );
			if ( nr_debug_force_lightstyle.GetInt() > 0 )
			{
				flStyle = CNewRenderer::GetDebugLightStyleValue( nr_debug_force_lightstyle.GetInt() );
			}
			m_Light.m_flMaxDist = flStyle * m_fIntensity;
		}
		break;

	case 2:
	case 4:
		UpdateLight();
		break;
	}
#else
	if ( m_nUnknown68c == 4 || m_nUnknown68c == 2 )
	{
		UpdateLight();
	}
	else if ( m_nUnknown68c == 1 )
	{
		float flStyle = CNewRenderer::GetLightStyleValue( m_iStyle );
		if ( nr_debug_force_lightstyle.GetInt() > 0 )
		{
			flStyle = CNewRenderer::GetDebugLightStyleValue( nr_debug_force_lightstyle.GetInt() );
		}
		m_Light.m_flMaxDist = flStyle * m_fIntensity;
	}
#endif

	BaseClass::ClientThink();
}

void C_NewLightSpot::SetupCookieTexture( void )
{
	m_Light.m_nUnknown60 = m_tLightType;

	int nShadowType = m_bHasShadow ? m_tLightType + 1 : 0;
	if ( nr_debug_force_dynamic_on_all_stationary_lights.GetBool() && nShadowType == 2 )
	{
		m_tLightType = 2;
		nShadowType = 3;
	}

	newLightShadowFace_t &face = m_Light.m_Face;
	face.m_nShadowType = nShadowType;
	face.m_nShadowRes = nr_debug_force_shadowmap_res.GetInt() < 0 ? m_tShadowLod : nr_debug_force_shadowmap_res.GetInt();
	face.m_bFlags[0] = m_bSRO_Brush;
	face.m_flParams[1] = m_fDepthBias;
	face.m_bFlags[1] = m_bSRO_StaticProp;
	face.m_flParams[2] = m_fSlopeDepthBias;
	face.m_bFlags[2] = m_bSRO_DynProps;
	face.m_flParams[3] = m_fNormalBias;
	face.m_bFlags[3] = m_bSRO_Trans;
	face.m_flParams[4] = m_fNearZ;
	face.m_flShadowRadius = m_fShadowRadius;

	m_Light.m_bHasCookie = bTexLight;
	if ( bTexLight )
	{
		if ( !m_Light.m_CookieTexture.IsValid() )
		{
			int nFlags = TEXTUREFLAGS_ANISOTROPIC;
			if ( !bTexCookieScrollMode )
				nFlags |= TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT;
			m_Light.m_CookieTexture.Init( materials->FindTexture( texName, TEXTURE_GROUP_CLIENT_EFFECTS, true, nFlags ) );
		}
	}
}

void C_NewLightSpot::UpdateLight( void )
{
	float flStyle = CNewRenderer::GetLightStyleValue( m_iStyle );
	if ( nr_debug_force_lightstyle.GetInt() > 0 )
	{
		flStyle = CNewRenderer::GetDebugLightStyleValue( nr_debug_force_lightstyle.GetInt() );
	}

	m_Light.m_bActive = m_bEnabled;
	m_Light.m_vecOrigin = GetAbsOrigin();
	m_Light.m_flRange = m_fRange;
	m_Light.m_vecColor.x = powf( m_tColor.r * ( 1.0f / 255.0f ), 2.2f );
	m_Light.m_vecColor.y = powf( m_tColor.g * ( 1.0f / 255.0f ), 2.2f );
	m_Light.m_vecColor.z = powf( m_tColor.b * ( 1.0f / 255.0f ), 2.2f );
	m_Light.m_vecUnknown18.x = GammaToLinearFullRange( m_tColorAmbient.r * ( 1.0f / 255.0f ) );
	m_Light.m_vecUnknown18.y = GammaToLinearFullRange( m_tColorAmbient.g * ( 1.0f / 255.0f ) );
	m_Light.m_vecUnknown18.z = GammaToLinearFullRange( m_tColorAmbient.b * ( 1.0f / 255.0f ) );
	m_Light.m_flMaxDist = flStyle * m_fIntensity;
	*(float *)&m_Light.m_nUnknown34 = m_fSpecMultiplier;

	QAngle angles = GetAbsAngles();
	QAngle angWork = angles;
	if ( !m_bReverseDir )
	{
		angWork.x *= -1.0f;
	}
	angWork.z = 0.0f;
	QAngle angTemp( angWork.x, angWork.y, angWork.z );
	{
		Vector vecForward;
		AngleVectors( angTemp, &vecForward );
		m_Light.m_vecDirection = vecForward.Normalized();
	}
	m_Light.m_Face.m_angAngles.Init( angWork.x, angWork.y, 0.0f );
	m_Light.m_Face.m_vecOrigin = m_Light.m_vecOrigin;
	m_Light.m_flOuterAngle = DEG2RAD( phi );
	m_Light.m_flInnerAngle = DEG2RAD( theta );
	m_Light.m_flUnknown4c = angularFallOff;

	float flRange = m_Light.m_flRange;
	float flRadius = flRange;
	if ( !nr_debug_light_mesh_volumesize_large.GetBool() )
	{
		float flHalfAngle = m_Light.m_flOuterAngle * 0.5f;
		if ( flHalfAngle <= DEG2RAD( 88.0f ) || flHalfAngle >= DEG2RAD( 92.0f ) )
		{
			float flAngle = flHalfAngle + DEG2RAD( 1.0f );
			flRadius = ( flRange / ( fabsf( cosf( flAngle ) ) + FLT_MIN ) ) * fabsf( sinf( flAngle ) ) + 1.0f;
		}
	}

	m_Light.m_vecUnknown188 = m_Light.m_vecOrigin;
	m_Light.m_vecUnknown194 = m_Light.m_vecOrigin;

	Vector vecDir = m_Light.m_vecDirection;
	vecDir.NormalizeInPlace();
	Vector vecRight( -vecDir.y, vecDir.x, 0.0f );
	VectorNormalize( vecRight );
	VectorNormalize( vecRight );
	Vector vecUp = CrossProduct( vecDir, vecRight );
	Vector vecEnd = m_Light.m_vecOrigin + vecDir * flRange;

	AddPointToBounds( vecEnd + m_Light.m_vecOrigin, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	vecRight *= flRadius;
	vecUp *= flRadius;
	AddPointToBounds( m_Light.m_vecOrigin + vecRight + vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( m_Light.m_vecOrigin + vecRight - vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( m_Light.m_vecOrigin - vecRight + vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( m_Light.m_vecOrigin - vecRight - vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( vecEnd + vecRight + vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( vecEnd + vecRight - vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( vecEnd - vecRight + vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );
	AddPointToBounds( vecEnd - vecRight - vecUp, m_Light.m_vecUnknown188, m_Light.m_vecUnknown194 );

	m_Light.m_Face.m_flParams[5] = m_fRange;
	m_Light.m_Face.m_flParams[6] = ( m_fShadowFOV > 0.001f ) ? m_fShadowFOV : phi;

	if ( m_Light.m_bHasCookie )
	{
		VMatrix matView;
		MatrixSetIdentity( matView );
		QAngle angCookie = m_Light.m_Face.m_angAngles;
		angCookie.z = angles.z;
		ComputeViewMatrix( &matView, m_Light.m_Face.m_vecOrigin, angCookie );
		VMatrix matProj;
		MatrixSetIdentity( matProj );
		MatrixBuildPerspectiveX( matProj, phi, 1.0, 1.0, m_fRange );
		MatrixMultiply( matProj, matView, m_Light.m_matCookie );
	}

	m_Light.m_bEditorSelected = m_bLEditorSelected;
}

void C_NewLightSpot::UpdateGodRays( void )
{
	m_GodRays.m_bActive = ( m_bEnabled && m_bEnableGodRays ) ? 1 : 0;
	m_GodRays.m_vecOrigin = GetAbsOrigin();
	m_GodRays.m_flDensity = m_fDensity;
	m_GodRays.m_flWeight = m_fWeight;
	m_GodRays.m_flDecay = m_fDecay;
	m_GodRays.m_flExposure = m_fExposure;
	m_GodRays.m_flDistFactor = m_fDistFactor;
	m_GodRays.m_flDiskRadius = m_fDiskRadius;
	m_GodRays.m_vecColorInner.x = m_tColorInner.r * ( 1.0f / 255.0f );
	m_GodRays.m_vecColorInner.y = m_tColorInner.g * ( 1.0f / 255.0f );
	m_GodRays.m_vecColorInner.z = m_tColorInner.b * ( 1.0f / 255.0f );
	m_GodRays.m_vecColorRays.x = m_tColorRays.r * ( 1.0f / 255.0f );
	m_GodRays.m_vecColorRays.y = m_tColorRays.g * ( 1.0f / 255.0f );
	m_GodRays.m_vecColorRays.z = m_tColorRays.b * ( 1.0f / 255.0f );
}

static VMatrix s_matSpotLightRotate;
static bool s_bSpotLightRotateReady = false;

static FORCEINLINE void SetSpotCookieParams( newLightSpot_t &light, int nFramesX, int nFramesY, float flFps, bool bScrollMode, float flScrollU, float flScrollV )
{
	light.m_bCookieScrollMode = bScrollMode;
	light.m_flCookieScrollSpeedU = flScrollU;
	light.m_flCookieScrollSpeedV = flScrollV;
	light.m_nCookieFramesX = nFramesX;
	light.m_nCookieFramesY = nFramesY;
	light.m_nCookieFrames = MAX( 1, nFramesX * nFramesY );
	light.m_flCookieFrameU = 1.0f / nFramesX;
	light.m_flCookieFrameV = 1.0f / nFramesY;
	light.m_flCookieFps = flFps;
}

void C_NewLightSpot::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );
	if ( type == DATA_UPDATE_CREATED )
	{
		if ( bTexLight )
		{
			if ( m_nTexCookieFramesX == 0 )
			{
				Warning( "TexCookieFramesX for LightSpot - %s CookieName - %s is 0. Are you sure this light is using texcookie? If yes then set this property to atleast 1. \n", GetDebugName(), texName );
				m_nTexCookieFramesX = 1;
			}
			if ( m_nTexCookieFramesY == 0 )
			{
				Warning( "TexCookieFramesY for LightSpot - %s CookieName - %s is 0. Are you sure this light is using texcookie? If yes then set this property to atleast 1. \n", GetDebugName(), texName );
				m_nTexCookieFramesY = 1;
			}
			if ( m_Light.m_CookieTexture.IsValid() )
			{
				Warning( "TexCookieFramesX for LightSpot - %s CookieName - %s is 0. TextureName is INVALID \n", GetDebugName(), texName );
			}

			SetSpotCookieParams( m_Light, m_nTexCookieFramesX, m_nTexCookieFramesY, m_fTexCookieFps, bTexCookieScrollMode, m_fTexCookieScrollSpeedU, m_fTexCookieScrollSpeedV );
		}

		if ( m_bLightnGodRayMode == 0 || m_bLightnGodRayMode == 2 )
		{
			SetupCookieTexture();
			UpdateLight();
			g_NewRenderer.AddSpotLight( &m_Light );
			if ( !s_bSpotLightRotateReady )
			{
				VMatrix matRotate, matUnused;
				MatrixBuildRotationAboutAxis( matRotate, Vector( 0.0f, 1.0f, 0.0f ), 90.0f );
				MatrixBuildRotateZ( matRotate, 90.0f );
				MatrixMultiply( matUnused, matRotate, s_matSpotLightRotate );
				s_bSpotLightRotateReady = true;
			}
		}

		if ( m_bLightnGodRayMode == 1 || m_bLightnGodRayMode == 2 )
		{
			UpdateGodRays();
			g_NewPostProcess.AddGodRaysSpot( &m_GodRays );
		}

		m_nUnknown68c = 0;
		if ( m_tLightType == 2 || nr_debug_force_light_entity_updates.GetBool() )
		{
			if ( m_bLightnGodRayMode == 2 )
				m_nUnknown68c = 4;
			else if ( m_bLightnGodRayMode == 0 )
				m_nUnknown68c = 2;
			else if ( m_bLightnGodRayMode == 1 )
				m_nUnknown68c = 3;
			else
				Msg( "NewLightSpot:: WTF ?? Dynamic Light Unknown Update Type." );
		}
		else if ( m_iStyle > 0 )
		{
			m_nUnknown68c = 1;
		}

		if ( m_nUnknown68c != 0 )
		{
			SetNextClientThink( CLIENT_THINK_ALWAYS );
		}
	}
	else
	{
		UpdateLight();
	}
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
	RecvPropInt( RECVINFO( m_tColor ), 0, RecvProxy_Int32ToColor32 ),
	RecvPropVector( RECVINFO( m_vecSpawnDir_Forward ) ),
	RecvPropVector( RECVINFO( m_vecSpawnDir_Right ) ),
END_RECV_TABLE()

C_NewLightSpawner::C_NewLightSpawner()
{
	m_nLightType = 0;
	m_nNumLights = 0;
	m_nNumLightsInRow = 0;
	m_fLightRange = 100.0f;
	m_fLightIntensity = 1000.0f;
	m_fRowSpacing = 100.0f;
	m_fColSpacing = 100.0f;
	m_bRandomColor = true;
	m_tColor.a = 255;
	m_tColor.r = 255;
	m_tColor.g = 255;
	m_tColor.b = 255;
	m_vecSpawnDir_Forward.Init( 1.0f, 0.0f, 0.0f );
	m_vecSpawnDir_Right.Init( 1.0f, 0.0f, 0.0f );
	m_nLightsCreated = 0;
}

void C_NewLightSpawner::Spawn( void )
{
	BaseClass::Spawn();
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

void C_NewLightSpawner::ClientThink( void )
{
	static int s_nMaxLightsPerThink = 100;
	int nToCreate = MIN( s_nMaxLightsPerThink, m_nNumLights - m_nLightsCreated );
	Vector vecForward = m_vecSpawnDir_Forward;
	vecForward.NormalizeInPlace();
	Vector vecRight = m_vecSpawnDir_Right;
	vecRight.NormalizeInPlace();
	Vector vecOrigin = GetAbsOrigin();

	Msg( "NewLightsSpawner >>>> Creating %d Lights out of %d ....\n", nToCreate, m_nNumLights );
	for ( int i = 0; i < nToCreate; i++ )
	{
		int n = i + m_nLightsCreated;
		int nCol = n % m_nNumLightsInRow;
		int nRow = n / m_nNumLightsInRow;
		m_pLights[n] = g_NewRenderer.CreateCodePointLight( 0 );
		if ( !m_pLights[n] )
			continue;

		m_pLights[n]->m_bActive = true;
		m_pLights[n]->m_vecOrigin = vecForward * m_fColSpacing * nRow + vecOrigin + vecRight * m_fRowSpacing * nCol;
		m_pLights[n]->m_flRange = m_fLightRange;
		if ( m_bRandomColor )
		{
			m_pLights[n]->m_vecColor = Vector( random->RandomFloat( 0.0f, 1.0f ), random->RandomFloat( 0.0f, 1.0f ), random->RandomFloat( 0.0f, 1.0f ) );
		}
		else
		{
			m_pLights[n]->m_vecColor.x = GammaToLinearFullRange( m_tColor.r / 255.0f );
			m_pLights[n]->m_vecColor.y = GammaToLinearFullRange( m_tColor.g / 255.0f );
			m_pLights[n]->m_vecColor.z = GammaToLinearFullRange( m_tColor.b / 255.0f );
		}
		m_pLights[n]->m_flMaxDist = m_fLightIntensity;
		m_pLights[n]->m_nUnknown34[1] = 0;
		m_pLights[n]->m_bHasCookie = false;
		{
			newLightPoint_t *pL = m_pLights[n];
			pL->m_vecUnknown498 = pL->m_vecOrigin + Vector( -pL->m_flRange, -pL->m_flRange, -pL->m_flRange );
			pL->m_vecUnknown4a4 = pL->m_vecOrigin + Vector( pL->m_flRange, pL->m_flRange, pL->m_flRange );
		}
		g_NewRenderer.AddCodeLight( m_pLights[n] );
	}
	Msg( "NewLightsSpawner >>>> %d Lights Created!! \n", m_nNumLights );

	m_nLightsCreated = nToCreate;
	if ( m_nLightsCreated >= m_nNumLights )
		SetNextClientThink( CLIENT_THINK_NEVER );
	else
		SetNextClientThink( CLIENT_THINK_ALWAYS );
}

void C_NewLightSpawner::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );
}


IMPLEMENT_CLIENTCLASS_DT( C_NewRendererSettings, DT_NewLightRendererSettings, CNewRendererSettings )
	RecvPropInt( RECVINFO( m_nNerf4Ways ) ),
	RecvPropInt( RECVINFO( m_nDisableGbufferOnSecondaryCams ) ),
	RecvPropInt( RECVINFO( m_nDisableGbufferOnRefractions ) ),
	RecvPropInt( RECVINFO( m_nDisableGbufferOnReflections ) ),
END_RECV_TABLE()

C_NewRendererSettings::C_NewRendererSettings()
{
	m_nNerf4Ways = 1;
	m_nDisableGbufferOnSecondaryCams = 0;
	m_nDisableGbufferOnRefractions = 0;
	m_nDisableGbufferOnReflections = 0;
}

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
	BaseClass::Spawn();
}
