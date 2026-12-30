//========= Copyright © 1996-2010, Valve Corporation, All rights reserved. ============//
//
// Purpose: env_cascade_light, the entity that turns on real-time sun shadows. A map without one has none.
//
// It only holds settings and networks them; c_env_cascade_light.cpp draws the shadows.
// Color, brightness and direction are taken from light_environment (lights.cpp), not from this entity.
// env_cascade_volume, at the end of the file, is a box that limits the area with static sun shadows.
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "lights.h"
#include "world.h"
#include "env_cascade_light.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//#define CsmDbgMsg Msg
#define CsmDbgMsg(x)

void SendProxy_Color32ToInt32( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

// Does nothing: LevelInitPostEntity below returns on every path, no entity is created.
ConVar cl_csm_auto_entity( "cl_csm_auto_entity", "1", 0, "" );
// 1 = maps with a Xen name (see Spawn) use the whole world as shadow volume, like other maps.
ConVar cl_csm_server_side_fail_safe_active( "cl_csm_server_side_fail_safe_active", "0", FCVAR_GAMEDLL, "" );

CCascadeLight *g_pCascadeLight;

LINK_ENTITY_TO_CLASS(env_cascade_light, CCascadeLight);

BEGIN_DATADESC( CCascadeLight )

	// "enabled" has no effect, Spawn overwrites it from StartDisabled.
	DEFINE_KEYFIELD( m_bEnabled,		FIELD_BOOLEAN, "enabled" ),
	DEFINE_KEYFIELD( m_bStartDisabled,	FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_FIELD( m_bUseLightEnvAngles, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_shadowDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_envLightShadowDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_LightColor, FIELD_COLOR32 ), 
	DEFINE_FIELD( m_LightColorScale, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_fLightRadius1, FIELD_FLOAT, "LightRadius1" ),
	DEFINE_KEYFIELD( m_fLightRadius2, FIELD_FLOAT, "LightRadius2" ),
	DEFINE_KEYFIELD( m_fLightRadius3, FIELD_FLOAT, "LightRadius3" ),
	// Depthbias1 to 3 and Slopescaledepthbias1 to 3 reach the client, but nothing reads them there.
	// The shadow pass uses the cvars cl_csm_depthbias_c0 to c3 and cl_csm_slopescaledepthbias_c0 to c3.
	DEFINE_KEYFIELD( m_fDepthbias1, FIELD_FLOAT, "Depthbias1" ),
	DEFINE_KEYFIELD( m_fDepthbias2, FIELD_FLOAT, "Depthbias2" ),
	DEFINE_KEYFIELD( m_fDepthbias3, FIELD_FLOAT, "Depthbias3" ),
	DEFINE_KEYFIELD( m_fSlopescaledepthbias1, FIELD_FLOAT, "Slopescaledepthbias1" ),
	DEFINE_KEYFIELD( m_fSlopescaledepthbias2, FIELD_FLOAT, "Slopescaledepthbias2" ),
	DEFINE_KEYFIELD( m_fSlopescaledepthbias3, FIELD_FLOAT, "Slopescaledepthbias3" ),
	DEFINE_KEYFIELD( m_fViewModelDepthbias, FIELD_FLOAT, "ViewModelDepthbias" ),
	DEFINE_KEYFIELD( m_fViewModelSlopescaledepthbias, FIELD_FLOAT, "ViewModelSlopescaledepthbias" ),
	// 0 = the static shadows follow the player, 1 = they cover a box set with the SetCSMVolume inputs.
	DEFINE_KEYFIELD( m_bCSMVolumeManualMode, FIELD_BOOLEAN, "CSMVolumeMode" ),
	DEFINE_FIELD( m_bBoundsReady, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vecBounds_Min, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecBounds_Max, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecSceneBounds_Min, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecSceneBounds_Max, FIELD_VECTOR ),
	DEFINE_FIELD( m_bXenMap, FIELD_BOOLEAN ),

// Inputs

	DEFINE_INPUTFUNC( FIELD_COLOR32, "LightColor", InputSetLightColor ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "LightColorScale", InputSetLightColorScale ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetAngles", InputSetAngles ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetCSMVolume", InputSetCSMVolume ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetCSMVolumeToSceneBounds", InputSetCSMVolumeToSceneBounds ),
	DEFINE_INPUTFUNC( FIELD_EHANDLE, "SetCSMVolumeViaCSMVolumeEntity", InputSetCSMVolumeViaCSMVolumeEntity ),

	DEFINE_FUNCTION( MyThink ),

END_DATADESC()

IMPLEMENT_SERVERCLASS_ST_NOBASE(CCascadeLight, DT_CascadeLight)
	SendPropVector(SENDINFO(m_shadowDirection), -1 ),
	SendPropVector(SENDINFO(m_envLightShadowDirection), -1 ),
	SendPropBool(SENDINFO(m_bEnabled) ),
	SendPropBool(SENDINFO(m_bUseLightEnvAngles) ),
	SendPropInt(SENDINFO(m_LightColor), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),
	SendPropInt(SENDINFO(m_LightColorScale), 32, 0, SendProxy_Int32ToInt32 ),
	SendPropFloat(SENDINFO(m_flMaxShadowDist), 0, SPROP_NOSCALE ),
	SendPropFloat(SENDINFO(m_fLightRadius1) ),
	SendPropFloat(SENDINFO(m_fLightRadius2) ),
	SendPropFloat(SENDINFO(m_fLightRadius3) ),
	SendPropFloat(SENDINFO(m_fDepthbias1) ),
	SendPropFloat(SENDINFO(m_fDepthbias2) ),
	SendPropFloat(SENDINFO(m_fDepthbias3) ),
	SendPropFloat(SENDINFO(m_fSlopescaledepthbias1) ),
	SendPropFloat(SENDINFO(m_fSlopescaledepthbias2) ),
	SendPropFloat(SENDINFO(m_fSlopescaledepthbias3) ),
	SendPropFloat(SENDINFO(m_fViewModelDepthbias) ),
	SendPropFloat(SENDINFO(m_fViewModelSlopescaledepthbias) ),
	SendPropBool(SENDINFO(m_bBoundsReady) ),
	SendPropVector(SENDINFO(m_vecBounds_Min), -1 ),
	SendPropVector(SENDINFO(m_vecBounds_Max), -1 ),
	SendPropBool(SENDINFO(m_bStaticCacheDirty) ),
	SendPropVector(SENDINFO(m_vecSceneBounds_Min), -1 ),
	SendPropVector(SENDINFO(m_vecSceneBounds_Max), -1 ),
	SendPropBool(SENDINFO(m_bCSMVolumeManualMode) ),
	SendPropBool(SENDINFO(m_bXenMap) ),
END_SEND_TABLE()

// The last light_environment that spawned. Never reset, so a later map without a light_environment still
// gets the sun of the map before it.
float CCascadeLight::m_flEnvLightShadowPitch;
QAngle CCascadeLight::m_EnvLightShadowAngles;
bool CCascadeLight::m_bEnvLightShadowValid;
color32 CCascadeLight::m_EnvLightColor;
int CCascadeLight::m_EnvLightColorScale;

CCascadeLight::CCascadeLight() : 
	CBaseEntity()
{
	CsmDbgMsg( "CCascadeLight::CCascadeLight\n" );

	m_bEnabled = true;

	color32 tmp = { 255, 255, 255, 1 };
	m_LightColor = tmp;

	m_LightColorScale = 255;
		
	QAngle angles;
	angles.Init( 50, 43, 0 );
	Vector vForward;
	AngleVectors( angles, &vForward );
	m_shadowDirection = vForward;
	//m_shadowDirection.Init( 0.0f, 0.0f, -1.0f );
		
	m_envLightShadowDirection = m_shadowDirection;
	m_bUseLightEnvAngles = true;
	
	m_flMaxShadowDist = 400.0f;

	g_pCascadeLight = this;

	m_fLightRadius1 = 0.001f;
	m_fLightRadius2 = 0.001f;
	m_fLightRadius3 = 0.001f;
	m_fDepthbias1 = 0.00025f;
	m_fDepthbias2 = 0.00005f;
	m_fDepthbias3 = 0.00005f;
	m_fSlopescaledepthbias1 = 2.0f;
	m_fSlopescaledepthbias2 = 2.0f;
	m_fSlopescaledepthbias3 = 2.0f;
	m_fViewModelDepthbias = 0.000009f;
	m_fViewModelSlopescaledepthbias = 0.9f;

	m_bBoundsReady = false;
	m_vecBounds_Min = Vector( FLT_MAX, FLT_MAX, FLT_MAX );
	m_vecBounds_Max = Vector( -FLT_MAX, -FLT_MAX, -FLT_MAX );
	m_bStaticCacheDirty = true;
	m_vecSceneBounds_Min = Vector( FLT_MAX, FLT_MAX, FLT_MAX );
	m_vecSceneBounds_Max = Vector( -FLT_MAX, -FLT_MAX, -FLT_MAX );
	m_bCSMVolumeManualMode = false;
	m_bXenMap = false;
}

CCascadeLight::~CCascadeLight()
{
	g_pCascadeLight = NULL;

	CsmDbgMsg( "CCascadeLight::~CCascadeLight\n" );
}

//------------------------------------------------------------------------------
// Purpose : Send even though we don't have a model
//------------------------------------------------------------------------------
int CCascadeLight::UpdateTransmitState()
{
	// ALWAYS transmit to all clients.
	return SetTransmitState( FL_EDICT_ALWAYS );
}

void CCascadeLight::OnRestore()
{
	BaseClass::OnRestore();
}

bool CCascadeLight::KeyValue( const char *szKeyName, const char *szValue )
{
	// The color key is read by nothing; light_environment sets the color.
	if ( FStrEq( szKeyName, "color" ) )
	{
		/* unused?
		float tmp[4];
		UTIL_StringToFloatArray( tmp, 4, szValue );

		m_LightColor.SetR( tmp[0] );
		m_LightColor.SetG( tmp[1] );
		m_LightColor.SetB( tmp[2] );
		m_LightColor.SetA( tmp[3] );*/
	}
	else if ( FStrEq( szKeyName, "angles" ) )
	{
		QAngle angles;
		UTIL_StringToVector( angles.Base(), szValue );
		// "0 0 0" counts as not set.
		if (angles == vec3_angle)
		{
			angles.Init( 50, 43, 0 );
		}
		Vector vForward;
		AngleVectors( angles, &vForward );
		m_shadowDirection = vForward;
		return true;
	}
	else if ( FStrEq( szKeyName, "uselightenvangles" ) )
	{
		m_bUseLightEnvAngles = ( atoi( szValue ) != 0 );
		return true;
	}
	else if ( FStrEq( szKeyName, "maxshadowdistance" ) )
	{
		m_flMaxShadowDist = atof( szValue );
		return true;
	}
	
	return BaseClass::KeyValue( szKeyName, szValue );
}

bool CCascadeLight::GetKeyValue( const char *szKeyName, char *szValue, int iMaxLen )
{
	if ( FStrEq( szKeyName, "color" ) )
	{
		// path unused?
		Q_snprintf( szValue, iMaxLen, "%d %d %d %d", m_LightColor.GetR(), m_LightColor.GetG(), m_LightColor.GetB(), m_LightColor.GetA() );
		return true;
	}
	return BaseClass::GetKeyValue( szKeyName, szValue, iMaxLen );
}

//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
void CCascadeLight::Spawn( void )
{
	Precache();
	SetSolid( SOLID_NONE );

	if( m_bStartDisabled )
	{
		m_bEnabled = false;
	}
	else
	{
		m_bEnabled = true;
	}

	if ( m_bEnvLightShadowValid )
	{
		UpdateEnvLight();
	}

	m_vecBounds_Min.GetForModify() = Vector( -1.0f, -1.0f, -1.0f );
	m_vecBounds_Max.GetForModify() = Vector( 1.0f, 1.0f, 1.0f );

	// Any map whose name starts with bm_c4 or bm_c5 is treated as Xen. There the volume is not set here, and
	// without CSMVolumeMode 1 the client draws no sun shadows at all. Mind this when naming your own maps.
	char szMapName[512];
	strcpy( szMapName, STRING( gpGlobals->mapname ) );
	char *pszMapName = Q_strlower( szMapName );
	if ( pszMapName[0] == 'b' && pszMapName[1] == 'm' && pszMapName[2] == '_' && pszMapName[3] == 'c' && ( pszMapName[4] == '4' || pszMapName[4] == '5' ) )
	{
#ifdef _MSC_VER
		m_bXenMap = true;
#else
		if ( !m_bXenMap )
			m_bXenMap.GetForModify() = true;
#endif
	}

	CWorld *pWorld = dynamic_cast< CWorld * >( CBaseEntity::Instance( 0 ) );
	if ( pWorld )
	{
		Vector vecWorldMins, vecWorldMaxs;
		pWorld->GetWorldBounds( vecWorldMins, vecWorldMaxs );
		DevMsg( "<<----WORLDBOUNDS FROM OLD CSM ENTITY---->> %g %g %g -- %g %g %g \n", vecWorldMins.x, vecWorldMins.y, vecWorldMins.z, vecWorldMaxs.x, vecWorldMaxs.y, vecWorldMaxs.z );

		m_vecSceneBounds_Min.GetForModify() = vecWorldMins;
		m_vecSceneBounds_Max.GetForModify() = vecWorldMaxs;

		if ( cl_csm_server_side_fail_safe_active.GetBool() || !m_bXenMap )
		{
			m_vecBounds_Min.GetForModify() = vecWorldMins;
			m_vecBounds_Max.GetForModify() = vecWorldMaxs;
#ifdef _MSC_VER
			m_bBoundsReady = true;
#else
			if ( !m_bBoundsReady )
				m_bBoundsReady.GetForModify() = true;
#endif
		}
	}

	//SetClassname( "cascadelight" );

	BaseClass::Spawn();

	if ( !cl_csm_server_side_fail_safe_active.GetBool() && m_bXenMap )
	{
		SetThink( &CCascadeLight::MyThink );
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}

void CCascadeLight::MyThink()
{
	if ( !m_bCSMVolumeManualMode && !cl_csm_server_side_fail_safe_active.GetBool() && m_bXenMap )
	{
		// Repeats four times a second for the whole map.
		Msg( "CCascadeLight:: CSM_Volume_Mode AUTO IS NOT ALLOWED ON XEN. \n" );
		Warning( "CCascadeLight:: CSM_Volume_Mode AUTO IS NOT ALLOWED ON XEN \n" );
		SetNextThink( gpGlobals->curtime + 0.25f );
		return;
	}

	SetThink( NULL );
	SetNextThink( TICK_NEVER_THINK );
}

void CCascadeLight::Release( void )
{
	g_pCascadeLight = NULL;
}



//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
void CCascadeLight::OnActivate()
{
}

//------------------------------------------------------------------------------
// Purpose :
//------------------------------------------------------------------------------
void CCascadeLight::OnDeactivate()
{
}

//------------------------------------------------------------------------------
// Input values
//------------------------------------------------------------------------------
// Only visible with uselightenvangles 0, otherwise the direction of light_environment is used.
void CCascadeLight::InputSetAngles( inputdata_t &inputdata )
{
	const char *pAngles = inputdata.value.String();

	QAngle angles;
	UTIL_StringToVector( angles.Base(), pAngles );

	Vector vTemp;
	AngleVectors( angles, &vTemp );
	m_shadowDirection = vTemp;
}

//------------------------------------------------------------------------------
// Purpose : Input handlers
//------------------------------------------------------------------------------
void CCascadeLight::InputEnable( inputdata_t &inputdata )
{
	DevMsg( "CCascadeLight: ******** Enabling CSM ******* \n" );
	m_bEnabled = true;
	if ( g_pCascadeLight )
	{
		g_pCascadeLight->UpdateEnvLight();
	}
}

void CCascadeLight::InputDisable( inputdata_t &inputdata )
{
	DevMsg( "CCascadeLight: ******** Disabling CSM ******* \n" );
	m_bEnabled = false;
	if ( g_pCascadeLight )
	{
		g_pCascadeLight->UpdateEnvLight();
	}
}

// Lasts until the next Enable, Disable or LightColorScale input: they all call UpdateEnvLight, which puts
// the color of light_environment back.
void CCascadeLight::InputSetLightColor( inputdata_t &inputdata )
{
	m_LightColor = inputdata.value.Color32();
}

void CCascadeLight::InputSetLightColorScale( inputdata_t &inputdata )
{
	// UpdateEnvLight overwrites the new value at once, so this input changes nothing.
	m_LightColorScale = inputdata.value.Int();
	if ( g_pCascadeLight )
	{
		g_pCascadeLight->UpdateEnvLight();
	}
}

// The box is the bounding box of the entity whose output fired this input, for example a trigger.
// Fire it from an output with an activator: pActivator is used without a NULL check.
void CCascadeLight::InputSetCSMVolume( inputdata_t &inputdata )
{
	if ( !m_bCSMVolumeManualMode )
	{
		Warning( "CSMVolumes can't be modified in AUTO mode. \n And if AUTO mode is on in XEN maps YOU SHALL BURN IN HELL \n" );
		return;
	}

	inputdata.pCaller->SetCollisionBoundsFromModel();
	Vector vecSize = inputdata.pCaller->CollisionProp()->OBBSize();
	Vector vecOrigin = inputdata.pCaller->GetAbsOrigin();
	Vector vecHalfSize = vecSize * 0.5f;
	Vector vecMins = vecOrigin - vecHalfSize;
	Vector vecMaxs = vecOrigin + vecHalfSize;

	DevMsg( "CSM Volume Changed>> CallerName: %s  ActivatorName: %s  minBounds %f %f %f\tmaxBounds>> %f %f %f \n", STRING( inputdata.pCaller->GetEntityName() ), STRING( inputdata.pActivator->GetEntityName() ), vecMins.x, vecMins.y, vecMins.z, vecMaxs.x, vecMaxs.y, vecMaxs.z );

	m_vecBounds_Min.GetForModify() = vecMins;
	m_vecBounds_Max.GetForModify() = vecMaxs;
	// The flag starts as true and the server never clears it, so this changes nothing that is sent.
	// The client clears its own copy after redrawing the static shadows.
	m_bStaticCacheDirty.GetForModify() = true;
#ifdef _MSC_VER
	m_bBoundsReady = true;
#else
	if ( !m_bBoundsReady )
		m_bBoundsReady.GetForModify() = true;
#endif
}

void CCascadeLight::InputSetCSMVolumeToSceneBounds( inputdata_t &inputdata )
{
	if ( m_bXenMap )
	{
		Warning( "CSMVolumes is being setup to SceneBounds. This is BAD VERY BAD. NOT ALLOWED ON XEN \n" );
		Msg( "CSMVolumes is being setup to SceneBounds. This is BAD VERY BAD. NOT ALLOWED ON XEN. \n" );
	}

	if ( !m_bCSMVolumeManualMode )
	{
		Warning( "CSMVolumes can't be modified in AUTO mode. \n" );
		return;
	}

	DevMsg( "Resetting CSM Volume to sceneBounds - minBounds %f %f %f\tmaxBounds>> %f %f %f \n", m_vecSceneBounds_Min.GetX(), m_vecSceneBounds_Min.GetY(), m_vecSceneBounds_Min.GetZ(), m_vecSceneBounds_Max.GetX(), m_vecSceneBounds_Max.GetY(), m_vecSceneBounds_Max.GetZ() );

	if ( cl_csm_server_side_fail_safe_active.GetBool() || !m_bXenMap )
	{
		m_vecBounds_Min.GetForModify() = m_vecSceneBounds_Min;
		m_vecBounds_Max.GetForModify() = m_vecSceneBounds_Max;
#ifdef _MSC_VER
		m_bBoundsReady = true;
#else
		if ( !m_bBoundsReady )
			m_bBoundsReady.GetForModify() = true;
#endif
	}
	else
	{
		m_vecBounds_Min.GetForModify() = Vector( -1.0f, -1.0f, -1.0f );
		m_vecBounds_Max.GetForModify() = Vector( 1.0f, 1.0f, 1.0f );
		if ( m_bBoundsReady )
			m_bBoundsReady.GetForModify() = false;
	}

	m_bStaticCacheDirty.GetForModify() = true;
}

void CCascadeLight::InputSetCSMVolumeViaCSMVolumeEntity( inputdata_t &inputdata )
{
	if ( !m_bCSMVolumeManualMode )
	{
		Warning( "CSMVolumes can't be modified in AUTO mode. \n" );
		return;
	}

	CBaseEntity *pEntity = inputdata.value.Entity();
	if ( !pEntity )
	{
		DevMsg( "SetCSMVolumeViaCSMVolumeEntity >> CallerName: %s  ActivatorName: %s  paramEntity NULL ?? \n", STRING( inputdata.pCaller->GetEntityName() ), STRING( inputdata.pActivator->GetEntityName() ) );
		return;
	}

	if ( !FClassnameIs( pEntity, "env_cascade_volume" ) )
	{
		DevMsg( "SetCSMVolumeViaCSMVolumeEntity >> CallerName: %s  ActivatorName: %s  paramEntity Invalid Type ?? \n", STRING( inputdata.pCaller->GetEntityName() ), STRING( inputdata.pActivator->GetEntityName() ) );
		return;
	}

	CCSMVolume *pVolume = static_cast< CCSMVolume * >( pEntity );
	// The Radius keys are full widths: the box reaches half of each value from the entity.
	Vector vecSize( pVolume->m_fSizeX, pVolume->m_fSizeY, pVolume->m_fSizeZ );
	Vector vecOrigin = pVolume->GetAbsOrigin();
	Vector vecHalfSize = vecSize * 0.5f;
	Vector vecMins = vecOrigin - vecHalfSize;
	Vector vecMaxs = vecOrigin + vecHalfSize;

	DevMsg( "CSM Volume Changed via Entity >> CallerName: %s  TargetName: %s  minBounds %f %f %f\tmaxBounds>> %f %f %f \n", STRING( inputdata.pCaller->GetEntityName() ), inputdata.value.String(), vecMins.x, vecMins.y, vecMins.z, vecMaxs.x, vecMaxs.y, vecMaxs.z );

	m_vecBounds_Min.GetForModify() = vecMins;
	m_vecBounds_Max.GetForModify() = vecMaxs;
#ifdef _MSC_VER
	m_bBoundsReady = true;
#else
	if ( !m_bBoundsReady )
		m_bBoundsReady.GetForModify() = true;
#endif
	m_bStaticCacheDirty.GetForModify() = true;
}

void CCascadeLight::SetLightColor( int r, int g, int b, int a )
{
	m_EnvLightColor.r = r;
	m_EnvLightColor.g = g;
	m_EnvLightColor.b = b;

	m_EnvLightColor.a = 0; // use light scale as potentially > 255

	// 4th number of the "_light" key; 255 = brightness 1
	m_EnvLightColorScale = a;

	if ( g_pCascadeLight )
	{
		g_pCascadeLight->UpdateEnvLight();
	}
}

// Nothing calls this.
void CCascadeLight::SetEnabled( bool bEnable )
{
	m_bEnabled = bEnable;
}

void CCascadeLight::UpdateEnvLight()
{
	QAngle angles;
	angles.x = -m_flEnvLightShadowPitch;
	angles.y = m_EnvLightShadowAngles.y;
	angles.z = 0;
		
	Vector vForward;
	AngleVectors( angles, &vForward );
	m_envLightShadowDirection = vForward;

	m_LightColor		= m_EnvLightColor;
	m_LightColorScale	= m_EnvLightColorScale;
}

void CCascadeLight::SetEnvLightShadowPitch( float flPitch ) 
{ 
	m_flEnvLightShadowPitch = flPitch; 
	m_bEnvLightShadowValid = true;

	if ( g_pCascadeLight )
	{
		g_pCascadeLight->UpdateEnvLight();
	}
}

void CCascadeLight::SetEnvLightShadowAngles( const QAngle &angles ) 
{ 
	m_EnvLightShadowAngles = angles; 
	m_bEnvLightShadowValid = true;

	if ( g_pCascadeLight )
	{
		g_pCascadeLight->UpdateEnvLight();
	}
}

class CCSMLightManager : public CAutoGameSystemPerFrame
{
public:
	CCSMLightManager()
	{
	}
	
	virtual ~CCSMLightManager()
	{
	}

	virtual void LevelInitPreEntity()
	{
		CsmDbgMsg( "**** LevelInitPreEntity\n" );
	}

	virtual void LevelInitPostEntity()
	{
		CsmDbgMsg( "**** LevelInitPostEntity\n" );

		if ( !cl_csm_auto_entity.GetBool() )
			return;
		if ( g_pCascadeLight ) 
			return;
	}

	virtual void LevelShutdownPreEntity()
	{
		CsmDbgMsg( "**** LevelShutdownPreEntity\n" );
	}
	
	virtual void LevelShutdownPostEntity()
	{
		CsmDbgMsg( "**** LevelShutdownPostEntity\n" );
	}

	virtual void Shutdown()
	{
		CsmDbgMsg( "**** Shutdown\n" );
	}
};

CCSMLightManager g_CSMLightManager;

void C_CSM_Server_Status( const CCommand& args )
{
	DevMsg( "Entity exists: %u\n", g_pCascadeLight != NULL );
}

static ConCommand cl_csm_server_status("cl_csm_server_status", C_CSM_Server_Status, "Usage:\n cl_csm_server_status\n", 0);

LINK_ENTITY_TO_CLASS( env_cascade_volume, CCSMVolume );

BEGIN_DATADESC( CCSMVolume )
	DEFINE_KEYFIELD( m_fSizeX, FIELD_FLOAT, "RadiusX" ),
	DEFINE_KEYFIELD( m_fSizeY, FIELD_FLOAT, "RadiusY" ),
	DEFINE_KEYFIELD( m_fSizeZ, FIELD_FLOAT, "RadiusZ" ),
END_DATADESC()

CCSMVolume::CCSMVolume()
{
	m_fSizeX = 0.0f;
	m_fSizeY = 0.0f;
	m_fSizeZ = 0.0f;
}

CCSMVolume::~CCSMVolume()
{
}

void CCSMVolume::Spawn( void )
{
}

#if defined( LINUX ) && !defined( PLATFORM_64BITS )
COMPILE_TIME_ASSERT( sizeof( CCascadeLight ) == 1016 );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
COMPILE_TIME_ASSERT( sizeof( CCSMVolume ) == 884 );
#endif
