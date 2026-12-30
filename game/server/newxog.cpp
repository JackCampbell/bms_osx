//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen fog ("xog") entities (server side). newxog_global fogs the whole map, newxog_volume a box,
//			and newxog_settings blends one of them to new values. The drawing is in newpostprocess.cpp.
//			All xe_* except xe_settings_transition_exp are a live editor: pick a fog with
//			xe_editor_selection_lock_global (or _skyonly), then the cvars change that one. Nothing is saved.
//
//=============================================================================//

#include "cbase.h"
#include "newxog.h"
#include "world.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// CS:GO's public/dt_send.h proxy (defined in dt_send.cpp)
void SendProxy_Color32ToInt32( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

CBaseEntity *selectedNewXogEntity = NULL;

ConVar xe_settings_transition_exp( "xe_settings_transition_exp", "2", 0, "min 1" );	// curve of newxog_settings blends: 1 = even, 2 = slow start

void CC_NewXog_Picker_selection_clear()
{
	selectedNewXogEntity = NULL;
}

void CC_NewXog_Picker_print_Selection()
{
	if ( selectedNewXogEntity )
	{
		string_t szType = MAKE_STRING( "NULL" );
		if ( selectedNewXogEntity->ClassMatches( "newxog_global" ) )
			szType = MAKE_STRING( "New Xog Global" );
		if ( selectedNewXogEntity->ClassMatches( "newxog_volume" ) )
			szType = MAKE_STRING( "New Xog Volume" );

		Vector vecOrigin = selectedNewXogEntity->GetAbsOrigin();
		Msg( "XogEditor>> Selected Xog Type - %s  \n  Name - %s \n Position - %g %g %g", STRING( szType ), STRING( selectedNewXogEntity->GetEntityName() ),
			vecOrigin.x, vecOrigin.y, vecOrigin.z );
	}
	else
	{
		Msg( "XogEditor>> Selected Xog - NONE" );
	}
}

void CC_NewXog_Picker_selection_Lock_Global()
{
#ifdef _MSC_VER
	CBaseEntity::m_bNewXogEditorSelect = false;
	CBaseEntity::m_bNewXogEditorSelect_Lock = false;
	selectedNewXogEntity = NULL;
#else
	selectedNewXogEntity = NULL;
	CBaseEntity::m_bNewXogEditorSelect = false;
	CBaseEntity::m_bNewXogEditorSelect_Lock = false;
#endif

	CBaseEntity *pEntity = NULL;
	do
	{
		pEntity = gEntList.FindEntityByClassname( pEntity, "newxog_global" );
		if ( !pEntity )
			break;

		CNewXogGlobal *pXog = static_cast< CNewXogGlobal * >( pEntity );
		if ( pXog->m_iXogType == 0 || pXog->m_iXogType == 1 )
		{
			pXog->OnNewXogSelectedFromPicker();
			return;
		}
	} while ( pEntity );

	Warning( ">>>>>> There is no newxog_global in the map with xog type set to Global or GlobalWithSky <<<<<<< \n" );
}

void CC_NewXog_Picker_selection_Lock_SkyOnly()
{
#ifdef _MSC_VER
	CBaseEntity::m_bNewXogEditorSelect = false;
	CBaseEntity::m_bNewXogEditorSelect_Lock = false;
	selectedNewXogEntity = NULL;
#else
	selectedNewXogEntity = NULL;
	CBaseEntity::m_bNewXogEditorSelect = false;
	CBaseEntity::m_bNewXogEditorSelect_Lock = false;
#endif

	CBaseEntity *pEntity = NULL;
	do
	{
		pEntity = gEntList.FindEntityByClassname( pEntity, "newxog_global" );
		if ( !pEntity )
			break;

		CNewXogGlobal *pXog = static_cast< CNewXogGlobal * >( pEntity );
		if ( pXog->m_iXogType == 2 )
		{
			pXog->OnNewXogSelectedFromPicker();
			return;
		}
	} while ( pEntity );

	Warning( ">>>>>> There is no newxog_global in the map with xog type set to SKYONLY <<<<<<< \n" );
}

static ConCommand xe_editor_selection_clear( "xe_editor_selection_clear", CC_NewXog_Picker_selection_clear, "Clears Xog Selection", FCVAR_CHEAT );

static ConCommand xe_editor_print_selected_light_details( "xe_editor_print_selected_light_details", CC_NewXog_Picker_print_Selection, "print the details of selected Xog", FCVAR_CHEAT );

static ConCommand xe_editor_selection_lock_global( "xe_editor_selection_lock_global", CC_NewXog_Picker_selection_Lock_Global, "Locks the XogGlobal Entity", FCVAR_CHEAT );

static ConCommand xe_editor_selection_lock_skyonly( "xe_editor_selection_lock_skyonly", CC_NewXog_Picker_selection_Lock_SkyOnly, "Locks the Xog SkyOnly Entity", FCVAR_CHEAT );

ConVar xe_force_enable( "xe_force_enable", "0", 0 );

ConVar xe_sky_col( "xe_sky_col", "0 0 255 255", 0 );

ConVar xe_sky_col_blend_factor( "xe_sky_col_blend_factor", "0.4", 0 );

ConVar xe_col_grad_type( "xe_col_grad_type", "0", 0, "0: Top/Bot Color 1: 1d Tex 2: CubeTex" );

ConVar xe_col_grad_tex_name( "xe_col_grad_tex_name", "xen/effects/xen_sky_6_blurred_32", 0, "Gradient Texture Name" );	// only shows the name; changing it does nothing

ConVar xe_col_top( "xe_col_top", "255 0 0 255", 0 );

ConVar xe_col_bottom( "xe_col_bottom", "0 255 0 255", 0 );

ConVar xe_dist_start( "xe_dist_start", "50", 0 );

ConVar xe_dist_end( "xe_dist_end", "2000.0", 0 );

ConVar xe_dist_density( "xe_dist_density", "1.0", 0 );

ConVar xe_opacity_offset_bottom( "xe_opacity_offset_bottom", "0.0", 0 );

ConVar xe_opacity_offset_top( "xe_opacity_offset_top", "0.0", 0 );

ConVar xe_height_z_start( "xe_height_z_start", "0", 0 );

ConVar xe_height_z_end( "xe_height_z_end", "500", 0 );

ConVar xe_height_col_start( "xe_height_col_start", "0", 0 );

ConVar xe_height_col_end( "xe_height_col_end", "500", 0 );

ConVar xe_noise1_speed( "xe_noise1_speed", "0.007 0.006, -0.01 0.0", 0 );

ConVar xe_noise1_tiling( "xe_noise1_tiling", "0.34 0.34, 0.34 0.0", 0 );

ConVar xe_noise2_speed( "xe_noise2_speed", "0.0035, 0.003, -0.005 0.0", 0 );

ConVar xe_noise2_tiling( "xe_noise2_tiling", "0.24 0.24 0.24 0.0", 0 );

ConVar xe_noise_contrast( "xe_noise_contrast", "1.0", 0 );

ConVar xe_noise_multiplier( "xe_noise_multiplier", "1.0", 0 );

void CC_NewXog_Picker_print_convar_Values()
{
	Msg( ">>>>>>> Print Xog Info from Convars<<<<<<<<<<<<<<<<<< \n\n xe_force_enable - %d \nxe_sky_col - %s \nxe_sky_col_blend_factor - %s \nxe_col_grad_type - %s \nxe_col_grad_tex_name - %s \nxe_col_top - %s \nxe_col_bottom - %s \nxe_dist_start - %s \nxe_dist_end - %s \nxe_dist_density - %s \nxe_opacity_offset_bottom - %s \nxe_opacity_offset_top - %s \nxe_height_z_start - %s \nxe_height_z_end - %s \nxe_height_col_start - %s \nxe_height_col_end - %s \nxe_noise1_speed - %s \nxe_noise1_tiling - %s \nxe_noise2_speed - %s \nxe_noise2_tiling - %s \nxe_noise_contrast - %s \nxe_noise_multiplier - %s ",
		xe_force_enable.GetBool(), xe_sky_col.GetString(), xe_sky_col_blend_factor.GetString(), xe_col_grad_type.GetString(), xe_col_grad_tex_name.GetString(),
		xe_col_top.GetString(), xe_col_bottom.GetString(), xe_dist_start.GetString(), xe_dist_end.GetString(), xe_dist_density.GetString(),
		xe_opacity_offset_bottom.GetString(), xe_opacity_offset_top.GetString(), xe_height_z_start.GetString(), xe_height_z_end.GetString(),
		xe_height_col_start.GetString(), xe_height_col_end.GetString(), xe_noise1_speed.GetString(), xe_noise1_tiling.GetString(),
		xe_noise2_speed.GetString(), xe_noise2_tiling.GetString(), xe_noise_contrast.GetString(), xe_noise_multiplier.GetString() );
}

static ConCommand xe_editor_print_info( "xe_editor_print_info", CC_NewXog_Picker_print_convar_Values, "Prints Xog property convar values", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// CNewXogGlobal
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( newxog_global, CNewXogGlobal );	// sizeof 1156

IMPLEMENT_SERVERCLASS_ST( CNewXogGlobal, DT_NewXogGlobal )
	SendPropBool( SENDINFO( m_bEnabled ) ),	// +0x3e9
	SendPropInt( SENDINFO( m_iXogType ) ),	// +0x3ec
	SendPropInt( SENDINFO( m_skyColorTop ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),	// +0x3f0
	SendPropFloat( SENDINFO( m_skyBlendFactor ), 0, SPROP_NOSCALE ),	// +0x3f4
	SendPropInt( SENDINFO( m_iColorMode ) ),	// +0x3f8
	SendPropInt( SENDINFO( m_colorTop ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),	// +0x3fc
	SendPropInt( SENDINFO( m_colorBottom ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),	// +0x400
	SendPropStringT( SENDINFO( texName ) ),	// +0x404
	SendPropFloat( SENDINFO( m_distStart ), 0, SPROP_NOSCALE ),	// +0x408
	SendPropFloat( SENDINFO( m_distEnd ), 0, SPROP_NOSCALE ),	// +0x40c
	SendPropFloat( SENDINFO( m_distDensity ), 0, SPROP_NOSCALE ),	// +0x410
	SendPropFloat( SENDINFO( m_opacityOffsetTop ), 0, SPROP_NOSCALE ),	// +0x414
	SendPropFloat( SENDINFO( m_opacityOffsetBottom ), 0, SPROP_NOSCALE ),	// +0x418
	SendPropFloat( SENDINFO( m_htZStart ), 0, SPROP_NOSCALE ),	// +0x41c
	SendPropFloat( SENDINFO( m_htZEnd ), 0, SPROP_NOSCALE ),	// +0x420
	SendPropFloat( SENDINFO( m_htZColStart ), 0, SPROP_NOSCALE ),	// +0x424
	SendPropFloat( SENDINFO( m_htZColEnd ), 0, SPROP_NOSCALE ),	// +0x428
	SendPropVector( SENDINFO( m_noise1ScrollSpeed ), 0 ),	// +0x42c
	SendPropVector( SENDINFO( m_noise1Tiling ), 0 ),	// +0x438
	SendPropVector( SENDINFO( m_noise2ScrollSpeed ), 0 ),	// +0x444
	SendPropVector( SENDINFO( m_noise2Tiling ), 0 ),	// +0x450
	SendPropFloat( SENDINFO( m_noiseContrast ), 0, SPROP_NOSCALE ),	// +0x45c
	SendPropFloat( SENDINFO( m_noiseMultiplier ), 0, SPROP_NOSCALE ),	// +0x460
	SendPropBool( SENDINFO( m_bSceneBoundsReady ) ),	// +0x464
	SendPropVector( SENDINFO( m_vecSceneBounds_Min ), -1 ),	// +0x468 netvar_flags=1
	SendPropVector( SENDINFO( m_vecSceneBounds_Max ), -1 ),	// +0x474 netvar_flags=1
	SendPropStringT( SENDINFO( xogName ) ),	// +0x480
END_SEND_TABLE()

BEGIN_DATADESC( CNewXogGlobal )	// base CBaseEntity
	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "Enabled" ),	// +0x3e9
	// 0 world, 1 world and sky, 2 sky only. A map may have one of type 0 or 1 plus one of type 2; more is a
	// fatal error on the client.
	DEFINE_KEYFIELD( m_iXogType, FIELD_INTEGER, "XogType" ),	// +0x3ec
	DEFINE_KEYFIELD( m_skyColorTop, FIELD_COLOR32, "skyColor" ),	// +0x3f0
	DEFINE_KEYFIELD( m_skyBlendFactor, FIELD_FLOAT, "skyBlendFactor" ),	// +0x3f4
	DEFINE_KEYFIELD( m_iColorMode, FIELD_INTEGER, "colorMode" ),	// +0x3f8
	DEFINE_KEYFIELD( m_colorTop, FIELD_COLOR32, "colorTop" ),	// +0x3fc
	DEFINE_KEYFIELD( m_colorBottom, FIELD_COLOR32, "colorBottom" ),	// +0x400
	DEFINE_KEYFIELD( texName, FIELD_STRING, "texName" ),	// +0x404
	DEFINE_KEYFIELD( m_distStart, FIELD_FLOAT, "distStart" ),	// +0x408
	DEFINE_KEYFIELD( m_distEnd, FIELD_FLOAT, "distEnd" ),	// +0x40c
	DEFINE_KEYFIELD( m_distDensity, FIELD_FLOAT, "distDensity" ),	// +0x410
	DEFINE_KEYFIELD( m_opacityOffsetTop, FIELD_FLOAT, "opacityOffsetTop" ),	// +0x414
	DEFINE_KEYFIELD( m_opacityOffsetBottom, FIELD_FLOAT, "opacityOffsetBottom" ),	// +0x418
	DEFINE_KEYFIELD( m_htZStart, FIELD_FLOAT, "htZStart" ),	// +0x41c
	DEFINE_KEYFIELD( m_htZEnd, FIELD_FLOAT, "htZEnd" ),	// +0x420
	DEFINE_KEYFIELD( m_htZColStart, FIELD_FLOAT, "htZColStart" ),	// +0x424
	DEFINE_KEYFIELD( m_htZColEnd, FIELD_FLOAT, "htZColEnd" ),	// +0x428
	DEFINE_KEYFIELD( m_noise1ScrollSpeed, FIELD_VECTOR, "noise1ScrollSpeed" ),	// +0x42c
	DEFINE_KEYFIELD( m_noise1Tiling, FIELD_VECTOR, "noise1Tiling" ),	// +0x438
	DEFINE_KEYFIELD( m_noise2ScrollSpeed, FIELD_VECTOR, "noise2ScrollSpeed" ),	// +0x444
	DEFINE_KEYFIELD( m_noise2Tiling, FIELD_VECTOR, "noise2Tiling" ),	// +0x450
	DEFINE_KEYFIELD( m_noiseContrast, FIELD_FLOAT, "noiseContrast" ),	// +0x45c
	DEFINE_KEYFIELD( m_noiseMultiplier, FIELD_FLOAT, "noiseMultiplier" ),	// +0x460
	DEFINE_FIELD( xogName, FIELD_STRING ),	// +0x480
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_FUNCTION( ThinkLight ),
END_DATADESC()

CNewXogGlobal::CNewXogGlobal()
	: m_bEnabled( true )
	, m_iXogType( 0 )
{
	m_bLEditorSelected = false;
	{ color32 col = { 255, 255, 255, 1 }; m_skyColorTop = col; }
	m_skyBlendFactor = 0;
	m_iColorMode = 0;
	{ color32 col = { 255, 255, 255, 1 }; m_colorTop = col; }
	{ color32 col = { 255, 255, 255, 1 }; m_colorBottom = col; }
	// Placeholders, not usable fog: a map has to set all of these.
	m_distStart = 10.0f;
	m_distEnd = 0.0002f;
	m_distDensity = 2.0f;
	m_opacityOffsetTop = 0;
	m_opacityOffsetBottom = 0;
	m_htZStart = 10.0f;
	m_htZEnd = 0.0002f;
	m_htZColStart = 2.0f;
	m_htZColEnd = 2.0f;
	m_noise1ScrollSpeed = vec3_origin;
	m_noise1Tiling = vec3_origin;
	m_noise2ScrollSpeed = vec3_origin;
	m_noise2Tiling = vec3_origin;
	m_noiseContrast = 2.0f;
	m_noiseMultiplier = 2.0f;
	m_bSceneBoundsReady = false;
	m_vecSceneBounds_Min = Vector( FLT_MAX, FLT_MAX, FLT_MAX );
	m_vecSceneBounds_Max = Vector( -FLT_MAX, -FLT_MAX, -FLT_MAX );
	xogName = MAKE_STRING( "Unnamed Global Xog Entity" );
}

CNewXogGlobal::~CNewXogGlobal()
{
	if ( selectedNewXogEntity == this )
		selectedNewXogEntity = NULL;
}

bool CNewXogGlobal::KeyValue( const char *szKeyName, const char *szValue )
{
	return BaseClass::KeyValue( szKeyName, szValue );
}

void CNewXogGlobal::Spawn()
{
	BaseClass::Spawn();
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
	SetSolid( SOLID_NONE );
	SetCollisionGroup( BMSCOLLISION_GROUP_EDITOR );
	SetThink( &CNewXogGlobal::ThinkLight );
	m_bThinking = false;

	CWorld *pWorld = dynamic_cast< CWorld * >( CBaseEntity::Instance( INDEXENT( 0 ) ) );
	if ( pWorld )
	{
		Vector vecMins, vecMaxs;
		pWorld->GetWorldBounds( vecMins, vecMaxs );
		m_vecSceneBounds_Min.GetForModify() = vecMins;
		m_vecSceneBounds_Max.GetForModify() = vecMaxs;
#ifdef _MSC_VER
		m_bSceneBoundsReady = true;
#else
		if ( !m_bSceneBoundsReady )
			m_bSceneBoundsReady.GetForModify() = true;
#endif
	}

	xogName = GetEntityName();
}

void CNewXogGlobal::OnRestore()
{
#ifdef PLATFORM_64BITS
	// Packed previous-map xog is restored (retail packs it too) but 64-bit
	// ShouldTransmit then re-applies FL_EDICT_ALWAYS and the client Error()s.
	if ( gpGlobals->eLoadType == MapLoad_Transition )
	{
		CBaseEntity *pOther = NULL;
		while ( ( pOther = gEntList.FindEntityByClassname( pOther, "newxog_global" ) ) != NULL )
		{
			if ( pOther == this )
				continue;
			CNewXogGlobal *pPeer = static_cast<CNewXogGlobal *>( pOther );
			const bool thisSky = m_iXogType > 1;
			const bool peerSky = pPeer->m_iXogType > 1;
			if ( thisSky == peerSky )
			{
				SetTransmitState( FL_EDICT_DONTSEND );
				IncrementTransmitStateOwnedCounter();
				UTIL_Remove( this );
				return;
			}
		}
	}
#endif

	CWorld *pWorld = dynamic_cast< CWorld * >( CBaseEntity::Instance( INDEXENT( 0 ) ) );
	if ( pWorld )
	{
		Vector vecMins, vecMaxs;
		pWorld->GetWorldBounds( vecMins, vecMaxs );
		m_vecSceneBounds_Min.GetForModify() = vecMins;
		m_vecSceneBounds_Max.GetForModify() = vecMaxs;
#ifdef _MSC_VER
		m_bSceneBoundsReady = true;
#else
		if ( !m_bSceneBoundsReady )
			m_bSceneBoundsReady.GetForModify() = true;
#endif
	}

	xogName = GetEntityName();
}

void CNewXogGlobal::TurnOn()
{
	m_bEnabled = true;
}

void CNewXogGlobal::TurnOff()
{
	m_bEnabled = false;
}

void CNewXogGlobal::Toggle()
{
	if ( !m_bEnabled )
		TurnOn();
	else
		TurnOff();
}

void CNewXogGlobal::InputToggle( inputdata_t &inputdata )
{
	Toggle();
}

void CNewXogGlobal::InputTurnOn( inputdata_t &inputdata )
{
	TurnOn();
}

void CNewXogGlobal::InputTurnOff( inputdata_t &inputdata )
{
	TurnOff();
}

void CNewXogGlobal::ChangeSettings( CNewXogSettings *pSettings )
{
	if ( !m_pTargetSettings && !m_bThinking )
	{
		SetNextThink( gpGlobals->curtime );
		m_bThinking = true;
	}

	m_StartSettings.SetUpFromXogEntity( this );
	m_pTargetSettings = pSettings;
	m_flTransitionStart = gpGlobals->curtime;
	m_flTransitionFraction = 0;
}

void CNewXogGlobal::OnNewXogSelectedFromPicker()
{
#ifdef _MSC_VER
	m_bLEditorSelected = true;
#else
	if ( !m_bLEditorSelected )
		m_bLEditorSelected.GetForModify() = true;
#endif
	selectedNewXogEntity = this;
	CC_NewXog_Picker_print_Selection();

	Vector vecColor;
	vecColor.x = m_skyColorTop.GetR();
	vecColor.y = m_skyColorTop.GetG();
	vecColor.z = m_skyColorTop.GetB();
	xe_sky_col.SetValue( vecColor );
	xe_sky_col_blend_factor.SetValue( m_skyBlendFactor );
	xe_col_grad_type.SetValue( m_iColorMode );
	xe_col_grad_tex_name.SetValue( STRING( texName.Get() ) );
	vecColor.x = m_colorTop.GetR();
	vecColor.y = m_colorTop.GetG();
	vecColor.z = m_colorTop.GetB();
	xe_col_top.SetValue( vecColor );
	vecColor.x = m_colorBottom.GetR();
	vecColor.y = m_colorBottom.GetG();
	vecColor.z = m_colorBottom.GetB();
	xe_col_bottom.SetValue( vecColor );
	xe_dist_start.SetValue( m_distStart );
	xe_dist_end.SetValue( m_distEnd );
	xe_dist_density.SetValue( m_distDensity );
	xe_opacity_offset_top.SetValue( m_opacityOffsetTop );
	xe_opacity_offset_bottom.SetValue( m_opacityOffsetBottom );
	xe_height_z_start.SetValue( m_htZStart );
	xe_height_z_end.SetValue( m_htZEnd );
	xe_height_col_start.SetValue( m_htZColStart );
	xe_height_col_end.SetValue( m_htZColEnd );
	xe_noise1_speed.SetValue( m_noise1ScrollSpeed );
	xe_noise1_tiling.SetValue( m_noise1Tiling );
	xe_noise2_speed.SetValue( m_noise2ScrollSpeed );
	xe_noise2_tiling.SetValue( m_noise2Tiling );
	xe_noise_contrast.SetValue( m_noiseContrast );
	xe_noise_multiplier.SetValue( m_noiseMultiplier );

	if ( !m_bThinking )
	{
		SetNextThink( gpGlobals->curtime + 0.16f );
		m_bThinking = true;
	}
}

void CNewXogGlobal::ThinkLight()
{
	m_bThinking = false;

	if ( m_pTargetSettings )
	{
		float flElapsed = gpGlobals->curtime - m_flTransitionStart;
		m_flTransitionFraction = powf( flElapsed / m_pTargetSettings->m_fTimeToChangeInSec, xe_settings_transition_exp.GetFloat() );
		m_StartSettings.Change( this, &m_pTargetSettings->mySettings, m_flTransitionFraction );
		if ( m_flTransitionFraction > 1.0f )
		{
			m_pTargetSettings = NULL;
			m_flTransitionStart = 0;
		}
		else
		{
			SetNextThink( gpGlobals->curtime + 0.016f );
			m_bThinking = true;
		}
	}

	if ( selectedNewXogEntity != this )
	{
		m_bLEditorSelected = false;
	}

	if ( m_bLEditorSelected )
	{
		if ( xe_force_enable.GetBool() )
		{
			if ( m_bEnabled != true )
				m_bEnabled.GetForModify() = true;
		}

		float vals[4];
		UTIL_StringToFloatArray( vals, 3, xe_sky_col.GetString() );
		m_skyColorTop.SetR( vals[0] );
		m_skyColorTop.SetG( vals[1] );
		m_skyColorTop.SetB( vals[2] );
		m_skyBlendFactor = xe_sky_col_blend_factor.GetFloat();
		m_iColorMode = xe_col_grad_type.GetInt();
		UTIL_StringToFloatArray( vals, 3, xe_col_top.GetString() );
		m_colorTop.SetR( vals[0] );
		m_colorTop.SetG( vals[1] );
		m_colorTop.SetB( vals[2] );
		UTIL_StringToFloatArray( vals, 3, xe_col_bottom.GetString() );
		m_colorBottom.SetR( vals[0] );
		m_colorBottom.SetG( vals[1] );
		m_colorBottom.SetB( vals[2] );
		m_distStart = xe_dist_start.GetFloat();
		m_distEnd = xe_dist_end.GetFloat();
		m_distDensity = xe_dist_density.GetFloat();
		m_opacityOffsetTop = xe_opacity_offset_top.GetFloat();
		m_opacityOffsetBottom = xe_opacity_offset_bottom.GetFloat();
		m_htZStart = xe_height_z_start.GetFloat();
		m_htZEnd = xe_height_z_end.GetFloat();
		m_htZColStart = xe_height_col_start.GetFloat();
		m_htZColEnd = xe_height_col_end.GetFloat();
		Vector vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise1_speed.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise1ScrollSpeed = vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise1_tiling.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise1Tiling = vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise2_speed.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise2ScrollSpeed = vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise2_tiling.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise2Tiling = vec;
		m_noiseContrast = xe_noise_contrast.GetFloat();
		m_noiseMultiplier = xe_noise_multiplier.GetFloat();

		if ( !m_bThinking )
		{
			SetNextThink( gpGlobals->curtime + 0.016f );
			m_bThinking = true;
		}
	}
}

//-----------------------------------------------------------------------------
// Transition snapshots
//-----------------------------------------------------------------------------
void chXOGSettings_t::SetUpFromXogEntity( CNewXogGlobal *pXog )
{
	m_bEnabled = pXog->m_bEnabled;
	m_skyColorTop = pXog->m_skyColorTop;
	m_skyBlendFactor = pXog->m_skyBlendFactor;
	m_colorTop = pXog->m_colorTop;
	m_colorBottom = pXog->m_colorBottom;
	m_distStart = pXog->m_distStart;
	m_distEnd = pXog->m_distEnd;
	m_distDensity = pXog->m_distDensity;
	m_opacityOffsetTop = pXog->m_opacityOffsetTop;
	m_opacityOffsetBottom = pXog->m_opacityOffsetBottom;
	m_htZStart = pXog->m_htZStart;
	m_htZEnd = pXog->m_htZEnd;
	m_htZColStart = pXog->m_htZColStart;
	m_htZColEnd = pXog->m_htZColEnd;
	m_noise1ScrollSpeed = pXog->m_noise1ScrollSpeed;
	m_noise1Tiling = pXog->m_noise1Tiling;
	m_noise2ScrollSpeed = pXog->m_noise2ScrollSpeed;
	m_noise2Tiling = pXog->m_noise2Tiling;
	m_noiseContrast = pXog->m_noiseContrast;
	m_noiseMultiplier = pXog->m_noiseMultiplier;
}

void chXOGSettings_t::Change( CNewXogGlobal *pXog, chXOGSettings_t *pTarget, float flFraction )
{
#ifdef _MSC_VER
	if ( flFraction > 1.0f )
		flFraction = 1.0f;
#else
	flFraction = MIN( flFraction, 1.0f );
#endif
	// "Enabled" is not faded, it only switches at the very end of the blend.
	if ( flFraction > 0.999f )
	{
		if ( pXog->m_bEnabled != pTarget->m_bEnabled )
			pXog->m_bEnabled.GetForModify() = pTarget->m_bEnabled;
	}

	pXog->m_skyColorTop.SetR( Lerp( flFraction, (float)m_skyColorTop.r, (float)pTarget->m_skyColorTop.r ) );
	pXog->m_skyColorTop.SetG( Lerp( flFraction, (float)m_skyColorTop.g, (float)pTarget->m_skyColorTop.g ) );
	pXog->m_skyColorTop.SetB( Lerp( flFraction, (float)m_skyColorTop.b, (float)pTarget->m_skyColorTop.b ) );
	pXog->m_skyBlendFactor = Lerp( flFraction, m_skyBlendFactor, pTarget->m_skyBlendFactor );
	pXog->m_colorTop.SetR( Lerp( flFraction, (float)m_colorTop.r, (float)pTarget->m_colorTop.r ) );
	pXog->m_colorTop.SetG( Lerp( flFraction, (float)m_colorTop.g, (float)pTarget->m_colorTop.g ) );
	pXog->m_colorTop.SetB( Lerp( flFraction, (float)m_colorTop.b, (float)pTarget->m_colorTop.b ) );
	pXog->m_colorBottom.SetR( Lerp( flFraction, (float)m_colorBottom.r, (float)pTarget->m_colorBottom.r ) );
	pXog->m_colorBottom.SetG( Lerp( flFraction, (float)m_colorBottom.g, (float)pTarget->m_colorBottom.g ) );
	pXog->m_colorBottom.SetB( Lerp( flFraction, (float)m_colorBottom.b, (float)pTarget->m_colorBottom.b ) );
	pXog->m_distStart = Lerp( flFraction, m_distStart, pTarget->m_distStart );
	pXog->m_distEnd = Lerp( flFraction, m_distEnd, pTarget->m_distEnd );
	pXog->m_distDensity = Lerp( flFraction, m_distDensity, pTarget->m_distDensity );
	pXog->m_opacityOffsetTop = Lerp( flFraction, m_opacityOffsetTop, pTarget->m_opacityOffsetTop );
	pXog->m_opacityOffsetBottom = Lerp( flFraction, m_opacityOffsetBottom, pTarget->m_opacityOffsetBottom );
	pXog->m_htZStart = Lerp( flFraction, m_htZStart, pTarget->m_htZStart );
	pXog->m_htZEnd = Lerp( flFraction, m_htZEnd, pTarget->m_htZEnd );
	pXog->m_htZColStart = Lerp( flFraction, m_htZColStart, pTarget->m_htZColStart );
	pXog->m_htZColEnd = Lerp( flFraction, m_htZColEnd, pTarget->m_htZColEnd );
	pXog->m_noise1ScrollSpeed = Lerp( flFraction, m_noise1ScrollSpeed, pTarget->m_noise1ScrollSpeed );
	pXog->m_noise1Tiling = Lerp( flFraction, m_noise1Tiling, pTarget->m_noise1Tiling );
	pXog->m_noise2ScrollSpeed = Lerp( flFraction, m_noise2ScrollSpeed, pTarget->m_noise2ScrollSpeed );
	pXog->m_noise2Tiling = Lerp( flFraction, m_noise2Tiling, pTarget->m_noise2Tiling );
	pXog->m_noiseContrast = Lerp( flFraction, m_noiseContrast, pTarget->m_noiseContrast );
	pXog->m_noiseMultiplier = Lerp( flFraction, m_noiseMultiplier, pTarget->m_noiseMultiplier );
}

void chXOGSettings_t::SetUpFromXogEntity( CNewXogVolume *pXog )
{
	m_bEnabled = pXog->m_bEnabled;
	m_colorTop = pXog->m_colorTop;
	m_colorBottom = pXog->m_colorBottom;
	m_distStart = pXog->m_distStart;
	m_distEnd = pXog->m_distEnd;
	m_distDensity = pXog->m_distDensity;
	m_opacityOffsetTop = pXog->m_opacityOffsetTop;
	m_opacityOffsetBottom = pXog->m_opacityOffsetBottom;
	m_htZStart = pXog->m_htZStart;
	m_htZEnd = pXog->m_htZEnd;
	m_htZColStart = pXog->m_htZColStart;
	m_htZColEnd = pXog->m_htZColEnd;
	m_noise1ScrollSpeed = pXog->m_noise1ScrollSpeed;
	m_noise1Tiling = pXog->m_noise1Tiling;
	m_noise2ScrollSpeed = pXog->m_noise2ScrollSpeed;
	m_noise2Tiling = pXog->m_noise2Tiling;
	m_noiseContrast = pXog->m_noiseContrast;
	m_noiseMultiplier = pXog->m_noiseMultiplier;
}

void chXOGSettings_t::Change( CNewXogVolume *pXog, chXOGSettings_t *pTarget, float flFraction )
{
#ifdef _MSC_VER
	if ( flFraction > 1.0f )
		flFraction = 1.0f;
#else
	flFraction = MIN( flFraction, 1.0f );
#endif
	if ( flFraction > 0.999f )
	{
		if ( pXog->m_bEnabled != pTarget->m_bEnabled )
			pXog->m_bEnabled.GetForModify() = pTarget->m_bEnabled;
	}

	pXog->m_colorTop.SetR( Lerp( flFraction, (float)m_colorTop.r, (float)pTarget->m_colorTop.r ) );
	pXog->m_colorTop.SetG( Lerp( flFraction, (float)m_colorTop.g, (float)pTarget->m_colorTop.g ) );
	pXog->m_colorTop.SetB( Lerp( flFraction, (float)m_colorTop.b, (float)pTarget->m_colorTop.b ) );
	pXog->m_colorBottom.SetR( Lerp( flFraction, (float)m_colorBottom.r, (float)pTarget->m_colorBottom.r ) );
	pXog->m_colorBottom.SetG( Lerp( flFraction, (float)m_colorBottom.g, (float)pTarget->m_colorBottom.g ) );
	pXog->m_colorBottom.SetB( Lerp( flFraction, (float)m_colorBottom.b, (float)pTarget->m_colorBottom.b ) );
	pXog->m_distStart = Lerp( flFraction, m_distStart, pTarget->m_distStart );
	pXog->m_distEnd = Lerp( flFraction, m_distEnd, pTarget->m_distEnd );
	pXog->m_distDensity = Lerp( flFraction, m_distDensity, pTarget->m_distDensity );
	pXog->m_opacityOffsetTop = Lerp( flFraction, m_opacityOffsetTop, pTarget->m_opacityOffsetTop );
	pXog->m_opacityOffsetBottom = Lerp( flFraction, m_opacityOffsetBottom, pTarget->m_opacityOffsetBottom );
	pXog->m_htZStart = Lerp( flFraction, m_htZStart, pTarget->m_htZStart );
	pXog->m_htZEnd = Lerp( flFraction, m_htZEnd, pTarget->m_htZEnd );
	pXog->m_htZColStart = Lerp( flFraction, m_htZColStart, pTarget->m_htZColStart );
	pXog->m_htZColEnd = Lerp( flFraction, m_htZColEnd, pTarget->m_htZColEnd );
	pXog->m_noise1ScrollSpeed = Lerp( flFraction, m_noise1ScrollSpeed, pTarget->m_noise1ScrollSpeed );
	pXog->m_noise1Tiling = Lerp( flFraction, m_noise1Tiling, pTarget->m_noise1Tiling );
	pXog->m_noise2ScrollSpeed = Lerp( flFraction, m_noise2ScrollSpeed, pTarget->m_noise2ScrollSpeed );
	pXog->m_noise2Tiling = Lerp( flFraction, m_noise2Tiling, pTarget->m_noise2Tiling );
	pXog->m_noiseContrast = Lerp( flFraction, m_noiseContrast, pTarget->m_noiseContrast );
	pXog->m_noiseMultiplier = Lerp( flFraction, m_noiseMultiplier, pTarget->m_noiseMultiplier );
}

//-----------------------------------------------------------------------------
// CNewXogSettings
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( newxog_settings, CNewXogSettings );	// sizeof 1000

BEGIN_DATADESC( CNewXogSettings )	// base CBaseEntity
	// Every value below is blended, so one left out goes to 0. XogType, colorMode and texName can't be changed.
	DEFINE_KEYFIELD( m_szNameTarget, FIELD_STRING, "TargetNewLightEntity" ),	// +0x370
	DEFINE_KEYFIELD( m_fTimeToChangeInSec, FIELD_FLOAT, "TransitionTime" ),	// +0x374
	DEFINE_KEYFIELD( mySettings.m_bEnabled, FIELD_BOOLEAN, "Enabled" ),	// +0x378
	// Trap: the same setting is called "skyColor" on newxog_global.
	DEFINE_KEYFIELD( mySettings.m_skyColorTop, FIELD_COLOR32, "skyColorTop" ),	// +0x379
	DEFINE_KEYFIELD( mySettings.m_skyBlendFactor, FIELD_FLOAT, "skyBlendFactor" ),	// +0x380
	DEFINE_KEYFIELD( mySettings.m_colorTop, FIELD_COLOR32, "colorTop" ),	// +0x384
	DEFINE_KEYFIELD( mySettings.m_colorBottom, FIELD_COLOR32, "colorBottom" ),	// +0x388
	DEFINE_KEYFIELD( mySettings.m_distStart, FIELD_FLOAT, "distStart" ),	// +0x38c
	DEFINE_KEYFIELD( mySettings.m_distEnd, FIELD_FLOAT, "distEnd" ),	// +0x390
	DEFINE_KEYFIELD( mySettings.m_distDensity, FIELD_FLOAT, "distDensity" ),	// +0x394
	DEFINE_KEYFIELD( mySettings.m_opacityOffsetTop, FIELD_FLOAT, "opacityOffsetTop" ),	// +0x398
	DEFINE_KEYFIELD( mySettings.m_opacityOffsetBottom, FIELD_FLOAT, "opacityOffsetBottom" ),	// +0x39c
	DEFINE_KEYFIELD( mySettings.m_htZStart, FIELD_FLOAT, "htZStart" ),	// +0x3a0
	DEFINE_KEYFIELD( mySettings.m_htZEnd, FIELD_FLOAT, "htZEnd" ),	// +0x3a4
	DEFINE_KEYFIELD( mySettings.m_htZColStart, FIELD_FLOAT, "htZColStart" ),	// +0x3a8
	DEFINE_KEYFIELD( mySettings.m_htZColEnd, FIELD_FLOAT, "htZColEnd" ),	// +0x3ac
	DEFINE_KEYFIELD( mySettings.m_noise1ScrollSpeed, FIELD_VECTOR, "noise1ScrollSpeed" ),	// +0x3b0
	DEFINE_KEYFIELD( mySettings.m_noise1Tiling, FIELD_VECTOR, "noise1Tiling" ),	// +0x3bc
	DEFINE_KEYFIELD( mySettings.m_noise2ScrollSpeed, FIELD_VECTOR, "noise2ScrollSpeed" ),	// +0x3c8
	DEFINE_KEYFIELD( mySettings.m_noise2Tiling, FIELD_VECTOR, "noise2Tiling" ),	// +0x3d4
	DEFINE_KEYFIELD( mySettings.m_noiseContrast, FIELD_FLOAT, "noiseContrast" ),	// +0x3e0
	DEFINE_KEYFIELD( mySettings.m_noiseMultiplier, FIELD_FLOAT, "noiseMultiplier" ),	// +0x3e4
	// The input really is called "InputApplySettings".
	DEFINE_INPUTFUNC( FIELD_VOID, "InputApplySettings", InputApplySettings ),
END_DATADESC()

CNewXogSettings::~CNewXogSettings()
{
}

CNewXogSettings::CNewXogSettings()
{
	m_fTimeToChangeInSec = 0;
	m_iUnknown36c = 1;
	m_pTargetEntity = NULL;
}

bool CNewXogSettings::KeyValue( const char *szKeyName, const char *szValue )
{
	return BaseClass::KeyValue( szKeyName, szValue );
}

void CNewXogSettings::InputApplySettings( inputdata_t &inputdata )
{
	if ( !m_pTargetEntity )
	{
		m_pTargetEntity = gEntList.FindEntityByName( NULL, STRING( m_szNameTarget ) );
	}

	if ( !m_pTargetEntity )
		return;

	if ( m_pTargetEntity->ClassMatches( "newxog_global" ) )
		static_cast< CNewXogGlobal * >( m_pTargetEntity )->ChangeSettings( this );
	else if ( m_pTargetEntity->ClassMatches( "newxog_volume" ) )
		static_cast< CNewXogVolume * >( m_pTargetEntity )->ChangeSettings( this );
	else
		Msg( "ERROR - Entity Targeted by TargetName is not  newxog_global or newxog_volume. Invalid Class Type. " );
}

//-----------------------------------------------------------------------------
// CNewXogVolume
//-----------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( newxog_volume, CNewXogVolume );	// sizeof 1448

IMPLEMENT_SERVERCLASS_ST( CNewXogVolume, DT_NewXogVolume )
	SendPropBool( SENDINFO( m_bEnabled ) ),	// +0x511
	SendPropInt( SENDINFO( m_iXogType ) ),	// +0x514
	SendPropInt( SENDINFO( m_iColorMode ) ),	// +0x518
	SendPropInt( SENDINFO( m_colorTop ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),	// +0x51c
	SendPropInt( SENDINFO( m_colorBottom ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt32 ),	// +0x520
	SendPropStringT( SENDINFO( texName ) ),	// +0x524
	SendPropFloat( SENDINFO( m_distStart ), 0, SPROP_NOSCALE ),	// +0x528
	SendPropFloat( SENDINFO( m_distEnd ), 0, SPROP_NOSCALE ),	// +0x52c
	SendPropFloat( SENDINFO( m_distDensity ), 0, SPROP_NOSCALE ),	// +0x530
	SendPropFloat( SENDINFO( m_opacityOffsetTop ), 0, SPROP_NOSCALE ),	// +0x534
	SendPropFloat( SENDINFO( m_opacityOffsetBottom ), 0, SPROP_NOSCALE ),	// +0x538
	SendPropFloat( SENDINFO( m_htZStart ), 0, SPROP_NOSCALE ),	// +0x53c
	SendPropFloat( SENDINFO( m_htZEnd ), 0, SPROP_NOSCALE ),	// +0x540
	SendPropFloat( SENDINFO( m_htZColStart ), 0, SPROP_NOSCALE ),	// +0x544
	SendPropFloat( SENDINFO( m_htZColEnd ), 0, SPROP_NOSCALE ),	// +0x548
	SendPropVector( SENDINFO( m_noise1ScrollSpeed ), 0 ),	// +0x54c
	SendPropVector( SENDINFO( m_noise1Tiling ), 0 ),	// +0x558
	SendPropVector( SENDINFO( m_noise2ScrollSpeed ), 0 ),	// +0x564
	SendPropVector( SENDINFO( m_noise2Tiling ), 0 ),	// +0x570
	SendPropFloat( SENDINFO( m_noiseContrast ), 0, SPROP_NOSCALE ),	// +0x57c
	SendPropFloat( SENDINFO( m_noiseMultiplier ), 0, SPROP_NOSCALE ),	// +0x580
	SendPropBool( SENDINFO( m_bSceneBoundsReady ) ),	// +0x584
	SendPropVector( SENDINFO( m_vecSceneBounds_Min ), -1 ),	// +0x588 netvar_flags=1
	SendPropVector( SENDINFO( m_vecSceneBounds_Max ), -1 ),	// +0x594 netvar_flags=1
	SendPropStringT( SENDINFO( xogName ) ),	// +0x5a0
	SendPropBool( SENDINFO( m_bEnableVol_Height ) ),	// +0x5a4
END_SEND_TABLE()

BEGIN_DATADESC( CNewXogVolume )	// base CBaseTrigger
	DEFINE_KEYFIELD( m_bEnabled, FIELD_BOOLEAN, "Enabled" ),	// +0x511
	DEFINE_KEYFIELD( m_iXogType, FIELD_INTEGER, "XogType" ),	// +0x514
	DEFINE_KEYFIELD( m_iColorMode, FIELD_INTEGER, "colorMode" ),	// +0x518
	DEFINE_KEYFIELD( m_colorTop, FIELD_COLOR32, "colorTop" ),	// +0x51c
	DEFINE_KEYFIELD( m_colorBottom, FIELD_COLOR32, "colorBottom" ),	// +0x520
	DEFINE_KEYFIELD( texName, FIELD_STRING, "texName" ),	// +0x524
	DEFINE_KEYFIELD( m_distStart, FIELD_FLOAT, "distStart" ),	// +0x528
	DEFINE_KEYFIELD( m_distEnd, FIELD_FLOAT, "distEnd" ),	// +0x52c
	DEFINE_KEYFIELD( m_distDensity, FIELD_FLOAT, "distDensity" ),	// +0x530
	DEFINE_KEYFIELD( m_opacityOffsetTop, FIELD_FLOAT, "opacityOffsetTop" ),	// +0x534
	DEFINE_KEYFIELD( m_opacityOffsetBottom, FIELD_FLOAT, "opacityOffsetBottom" ),	// +0x538
	DEFINE_KEYFIELD( m_htZStart, FIELD_FLOAT, "htZStart" ),	// +0x53c
	DEFINE_KEYFIELD( m_htZEnd, FIELD_FLOAT, "htZEnd" ),	// +0x540
	DEFINE_KEYFIELD( m_htZColStart, FIELD_FLOAT, "htZColStart" ),	// +0x544
	DEFINE_KEYFIELD( m_htZColEnd, FIELD_FLOAT, "htZColEnd" ),	// +0x548
	DEFINE_KEYFIELD( m_noise1ScrollSpeed, FIELD_VECTOR, "noise1ScrollSpeed" ),	// +0x54c
	DEFINE_KEYFIELD( m_noise1Tiling, FIELD_VECTOR, "noise1Tiling" ),	// +0x558
	DEFINE_KEYFIELD( m_noise2ScrollSpeed, FIELD_VECTOR, "noise2ScrollSpeed" ),	// +0x564
	DEFINE_KEYFIELD( m_noise2Tiling, FIELD_VECTOR, "noise2Tiling" ),	// +0x570
	DEFINE_KEYFIELD( m_noiseContrast, FIELD_FLOAT, "noiseContrast" ),	// +0x57c
	DEFINE_KEYFIELD( m_noiseMultiplier, FIELD_FLOAT, "noiseMultiplier" ),	// +0x580
	DEFINE_FIELD( xogName, FIELD_STRING ),	// +0x5a0
	DEFINE_KEYFIELD( m_bEnableVol_Height, FIELD_BOOLEAN, "EnableVol_Height" ),	// +0x5a4
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_FUNCTION( ThinkLight ),
END_DATADESC()

CNewXogVolume::CNewXogVolume()
	: m_bEnabled( true )
	, m_iXogType( 0 )
{
	m_bLEditorSelected = false;
	m_iColorMode = 0;
	{ color32 col = { 255, 255, 255, 1 }; m_colorTop = col; }
	{ color32 col = { 255, 255, 255, 1 }; m_colorBottom = col; }
	m_distStart = 10.0f;
	m_distEnd = 0.0002f;
	m_distDensity = 2.0f;
	m_opacityOffsetTop = 0;
	m_opacityOffsetBottom = 0;
	m_htZStart = 10.0f;
	m_htZEnd = 0.0002f;
	m_htZColStart = 2.0f;
	m_htZColEnd = 2.0f;
	m_noise1ScrollSpeed = vec3_origin;
	m_noise1Tiling = vec3_origin;
	m_noise2ScrollSpeed = vec3_origin;
	m_noise2Tiling = vec3_origin;
	m_noiseContrast = 2.0f;
	m_noiseMultiplier = 2.0f;
	m_bSceneBoundsReady = false;
	m_vecSceneBounds_Min = Vector( FLT_MAX, FLT_MAX, FLT_MAX );
	m_vecSceneBounds_Max = Vector( -FLT_MAX, -FLT_MAX, -FLT_MAX );
	xogName = MAKE_STRING( "Unnamed Xog Volume Entity" );
	m_bEnableVol_Height = false;
}

CNewXogVolume::~CNewXogVolume()
{
	if ( selectedNewXogEntity == this )
		selectedNewXogEntity = NULL;
}

bool CNewXogVolume::KeyValue( const char *szKeyName, const char *szValue )
{
	return BaseClass::KeyValue( szKeyName, szValue );
}

void CNewXogVolume::Spawn()
{
	BaseClass::Spawn();
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT );
	SetSolid( GetParent() ? SOLID_VPHYSICS : SOLID_BSP );
	AddSolidFlags( FSOLID_NOT_SOLID );
	RemoveSolidFlags( FSOLID_TRIGGER );
	SetMoveType( MOVETYPE_NONE );
	SetModel( STRING( GetModelName() ) );
	SetCollisionGroup( BMSCOLLISION_GROUP_EDITOR );
	SetThink( &CNewXogVolume::ThinkLight );
	m_bThinking = false;

	CWorld *pWorld = dynamic_cast< CWorld * >( CBaseEntity::Instance( INDEXENT( 0 ) ) );
	if ( pWorld )
	{
		Vector vecMins, vecMaxs;
		pWorld->GetWorldBounds( vecMins, vecMaxs );
		m_vecSceneBounds_Min.GetForModify() = vecMins;
		m_vecSceneBounds_Max.GetForModify() = vecMaxs;
#ifdef _MSC_VER
		m_bSceneBoundsReady = true;
#else
		if ( !m_bSceneBoundsReady )
			m_bSceneBoundsReady.GetForModify() = true;
#endif
	}

	xogName = GetEntityName();
	SetCollisionBoundsFromModel();
}

void CNewXogVolume::OnRestore()
{
	CWorld *pWorld = dynamic_cast< CWorld * >( CBaseEntity::Instance( INDEXENT( 0 ) ) );
	if ( pWorld )
	{
		Vector vecMins, vecMaxs;
		pWorld->GetWorldBounds( vecMins, vecMaxs );
		m_vecSceneBounds_Min.GetForModify() = vecMins;
		m_vecSceneBounds_Max.GetForModify() = vecMaxs;
#ifdef _MSC_VER
		m_bSceneBoundsReady = true;
#else
		if ( !m_bSceneBoundsReady )
			m_bSceneBoundsReady.GetForModify() = true;
#endif
	}

	xogName = GetEntityName();
}

void CNewXogVolume::TurnOn()
{
	m_bEnabled = true;
}

void CNewXogVolume::TurnOff()
{
	m_bEnabled = false;
}

void CNewXogVolume::Toggle()
{
	if ( !m_bEnabled )
		TurnOn();
	else
		TurnOff();
}

void CNewXogVolume::InputToggle( inputdata_t &inputdata )
{
	Toggle();
}

void CNewXogVolume::InputTurnOn( inputdata_t &inputdata )
{
	TurnOn();
}

void CNewXogVolume::InputTurnOff( inputdata_t &inputdata )
{
	TurnOff();
}

void CNewXogVolume::ChangeSettings( CNewXogSettings *pSettings )
{
	if ( !m_pTargetSettings && !m_bThinking )
	{
		SetNextThink( gpGlobals->curtime );
		m_bThinking = true;
	}

	m_StartSettings.SetUpFromXogEntity( this );
	m_pTargetSettings = pSettings;
	m_flTransitionStart = gpGlobals->curtime;
	m_flTransitionFraction = 0;
}

void CNewXogVolume::OnNewXogSelectedFromPicker()
{
#ifdef _MSC_VER
	m_bLEditorSelected = true;
#else
	if ( !m_bLEditorSelected )
		m_bLEditorSelected.GetForModify() = true;
#endif
	selectedNewXogEntity = this;
	CC_NewXog_Picker_print_Selection();

	xe_col_grad_type.SetValue( m_iColorMode );
	Vector vecColor;
	vecColor.x = m_colorTop.GetR();
	vecColor.y = m_colorTop.GetG();
	vecColor.z = m_colorTop.GetB();
	xe_col_top.SetValue( vecColor );
	vecColor.x = m_colorBottom.GetR();
	vecColor.y = m_colorBottom.GetG();
	vecColor.z = m_colorBottom.GetB();
	xe_col_bottom.SetValue( vecColor );
	xe_dist_start.SetValue( m_distStart );
	xe_dist_end.SetValue( m_distEnd );
	xe_dist_density.SetValue( m_distDensity );
	xe_opacity_offset_top.SetValue( m_opacityOffsetTop );
	xe_opacity_offset_bottom.SetValue( m_opacityOffsetBottom );
	xe_height_z_start.SetValue( m_htZStart );
	xe_height_z_end.SetValue( m_htZEnd );
	xe_height_col_start.SetValue( m_htZColStart );
	xe_height_col_end.SetValue( m_htZColEnd );
	xe_noise1_speed.SetValue( m_noise1ScrollSpeed );
	xe_noise1_tiling.SetValue( m_noise1Tiling );
	xe_noise2_speed.SetValue( m_noise2ScrollSpeed );
	xe_noise2_tiling.SetValue( m_noise2Tiling );
	xe_noise_contrast.SetValue( m_noiseContrast );
	xe_noise_multiplier.SetValue( m_noiseMultiplier );

	if ( !m_bThinking )
	{
		SetNextThink( gpGlobals->curtime + 0.16f );
		m_bThinking = true;
	}
}

void CNewXogVolume::ThinkLight()
{
	m_bThinking = false;

	if ( m_pTargetSettings )
	{
		float flElapsed = gpGlobals->curtime - m_flTransitionStart;
		m_flTransitionFraction = powf( flElapsed / m_pTargetSettings->m_fTimeToChangeInSec, xe_settings_transition_exp.GetFloat() );
		m_StartSettings.Change( this, &m_pTargetSettings->mySettings, m_flTransitionFraction );
		if ( m_flTransitionFraction > 1.0f )
		{
			m_pTargetSettings = NULL;
			m_flTransitionStart = 0;
		}
		else
		{
			SetNextThink( gpGlobals->curtime + 0.016f );
			m_bThinking = true;
		}
	}

	if ( selectedNewXogEntity != this )
	{
		m_bLEditorSelected = false;
	}

	if ( m_bLEditorSelected )
	{
		if ( xe_force_enable.GetBool() )
		{
			if ( m_bEnabled != true )
				m_bEnabled.GetForModify() = true;
		}

		float vals[4];
		m_iColorMode = xe_col_grad_type.GetInt();
		UTIL_StringToFloatArray( vals, 3, xe_col_top.GetString() );
		m_colorTop.SetR( vals[0] );
		m_colorTop.SetG( vals[1] );
		m_colorTop.SetB( vals[2] );
		UTIL_StringToFloatArray( vals, 3, xe_col_bottom.GetString() );
		m_colorBottom.SetR( vals[0] );
		m_colorBottom.SetG( vals[1] );
		m_colorBottom.SetB( vals[2] );
		m_distStart = xe_dist_start.GetFloat();
		m_distEnd = xe_dist_end.GetFloat();
		m_distDensity = xe_dist_density.GetFloat();
		m_opacityOffsetTop = xe_opacity_offset_top.GetFloat();
		m_opacityOffsetBottom = xe_opacity_offset_bottom.GetFloat();
		m_htZStart = xe_height_z_start.GetFloat();
		m_htZEnd = xe_height_z_end.GetFloat();
		m_htZColStart = xe_height_col_start.GetFloat();
		m_htZColEnd = xe_height_col_end.GetFloat();
		Vector vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise1_speed.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise1ScrollSpeed = vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise1_tiling.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise1Tiling = vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise2_speed.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise2ScrollSpeed = vec;
		UTIL_StringToFloatArray( vals, 3, xe_noise2_tiling.GetString() );
		vec.x = vals[0]; vec.y = vals[1]; vec.z = vals[2];
		m_noise2Tiling = vec;
		m_noiseContrast = xe_noise_contrast.GetFloat();
		m_noiseMultiplier = xe_noise_multiplier.GetFloat();

		if ( !m_bThinking )
		{
			SetNextThink( gpGlobals->curtime + 0.016f );
			m_bThinking = true;
		}
	}
}
