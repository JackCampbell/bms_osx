//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: fog_volume: while the player's view is inside, "FogName" replaces the map's fog controller and
//			"ColorCorrectionName" is switched on. The color correction part is singleplayer only.
//
//=============================================================================//

#include "cbase.h"
#include "fogvolume.h"
#include "fogcontroller.h"
#include "colorcorrection.h"
#include "collisionutils.h"
#include "ai_basenpc.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CUtlVector< CFogVolume * > TheFogVolumes;				// enabled volumes only; the first one that fits wins

ConVar fog_volume_debug( "fog_volume_debug", "0", 0, "If enabled, prints diagnostic information about the current fog volume" );

//--------------------------------------------------------------------------------------------------------
LINK_ENTITY_TO_CLASS( fog_volume, CFogVolume );

BEGIN_DATADESC( CFogVolume )

	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),

	DEFINE_KEYFIELD( m_fogName, FIELD_STRING, "FogName" ),
	DEFINE_KEYFIELD( m_colorCorrectionName, FIELD_STRING, "ColorCorrectionName" ),
	DEFINE_KEYFIELD( m_bDisabled, FIELD_BOOLEAN, "StartDisabled" ),

	DEFINE_FIELD( m_hFogController, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hColorCorrectionController, FIELD_EHANDLE ),

END_DATADESC()

//--------------------------------------------------------------------------------------------------------
void CFogVolume::Spawn( void )
{
	BaseClass::Spawn();

	SetSolid( SOLID_BSP );
	SetSolidFlags( FSOLID_NOT_SOLID );
	SetModel( STRING( GetModelName() ) );
}

//--------------------------------------------------------------------------------------------------------
CFogVolume::~CFogVolume()
{
	RemoveFromGlobalList();
}

//----------------------------------------------------------------------------
void CFogVolume::InputDisable( inputdata_t &data )
{
	m_bDisabled = true;
	RemoveFromGlobalList();
}

//--------------------------------------------------------------------------------------------------------
CFogVolume *CFogVolume::FindFogVolumeForPosition_AndUpdateCC( const Vector &position )
{
	CBasePlayer *pPlayer = NULL;
	if ( gpGlobals->maxClients <= 1 )
	{
		pPlayer = UTIL_GetLocalPlayer();
	}

	CFogVolume *fogVolume = NULL;
	for ( int i=0; i<TheFogVolumes.Count(); ++i )
	{
		CFogVolume *pVolume = TheFogVolumes[i];
		CColorCorrection *pColorCorrection = pVolume->GetColorCorrectionController();

		if ( !fogVolume )
		{
			Vector vecRelativeCenter;
			pVolume->CollisionProp()->WorldToCollisionSpace( position, &vecRelativeCenter );
			// Tests the brush's bounding box, not its shape: an L-shaped volume also covers its empty corner.
			if ( IsBoxIntersectingSphere( pVolume->CollisionProp()->OBBMins(), pVolume->CollisionProp()->OBBMaxs(), vecRelativeCenter, 1.0f ) )
			{
				if ( pColorCorrection && !pColorCorrection->IsEnabled() && pPlayer )
				{
					inputdata_t data;
					data.pActivator = NULL;
					data.pCaller = NULL;
					data.nOutputID = 0;
					pColorCorrection->InputEnable( data );
				}

				fogVolume = pVolume;
			}
		}

		if ( fogVolume != pVolume && pColorCorrection && pColorCorrection->IsEnabled() && pPlayer )
		{
			inputdata_t data;
			data.pActivator = NULL;
			data.pCaller = NULL;
			data.nOutputID = 0;
			pColorCorrection->InputDisable( data );
		}
	}

	// This doesn't work well if there are multiple players or multiple fog volume queries per frame; might want to relocate this if that's the case
	if ( fog_volume_debug.GetBool() )
	{
		if ( fogVolume )
		{
			char fogVolumeName[256];
			fogVolume->GetKeyValue( "targetname", fogVolumeName, 256 );
			engine->Con_NPrintf( 0, "Fog Volume %s found at position (%f %f %f)", fogVolumeName, position.x, position.y, position.z );
			engine->Con_NPrintf( 1, "Fog: %s, color correct: %s", fogVolume->m_fogName, fogVolume->m_colorCorrectionName );
		}
		else
		{
			engine->Con_NPrintf( 0, "No Fog Volume found at given position (%f %f %f)", position.x, position.y, position.z );
		}
	}

	return fogVolume;
}

//--------------------------------------------------------------------------------------------------------
CFogVolume::CFogVolume() :
	BaseClass(),
	m_bDisabled( false ),
	m_bInFogVolumesList( false )
{
}

//--------------------------------------------------------------------------------------------------------
void CFogVolume::RemoveFromGlobalList()
{
	if ( m_bInFogVolumesList )
	{
		TheFogVolumes.FindAndRemove( this );
		m_bInFogVolumesList = false;
	}
}

//----------------------------------------------------------------------------
// Called when the level loads or is restored
//----------------------------------------------------------------------------
void CFogVolume::Activate()
{
	BaseClass::Activate();

	m_hFogController = dynamic_cast< CFogController* >( gEntList.FindEntityByName( NULL, m_fogName ) );
	m_hColorCorrectionController = dynamic_cast< CColorCorrection* >( gEntList.FindEntityByName( NULL, m_colorCorrectionName ) );

	if ( !m_bDisabled )
	{
		AddToGlobalList();
	}
}

//--------------------------------------------------------------------------------------------------------
void CFogVolume::AddToGlobalList()
{
	if ( !m_bInFogVolumesList )
	{
		TheFogVolumes.AddToTail( this );
		m_bInFogVolumesList = true;
	}
}

//----------------------------------------------------------------------------
void CFogVolume::InputEnable( inputdata_t &data )
{
	m_bDisabled = false;
	AddToGlobalList();
}
