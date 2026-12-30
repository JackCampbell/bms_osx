//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Reading and writing the Black Mesa parts of nav files
//
//=============================================================================//

#include "cbase.h"
#include "bm_nav_mesh.h"
#include "bm_nav_area.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//--------------------------------------------------------------------------------------------------------------
/**
 * Returns sub-version number of data format used by derived classes
 */
// Nav files without the extra number per area (sub version 0) still load, their areas just have no game attributes.
unsigned int CBlackMesaNavMesh::GetSubVersionNumber( void ) const
{
	// 1: added game attribute flags
	return 1;
}


//------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::Save( CUtlBuffer &fileBuffer, unsigned int version ) const
{
	CNavArea::Save( fileBuffer, version );

	// save game attribute flags
	unsigned int attributes = m_nGameAttributeFlags & 1;
	fileBuffer.PutUnsignedInt( attributes );
}


//------------------------------------------------------------------------------------------------
NavErrorType CBlackMesaNavArea::Load( CUtlBuffer &fileBuffer, unsigned int version, unsigned int subVersion )
{
	// load base class data
	CNavArea::Load( fileBuffer, version, subVersion );

	if ( subVersion > TheNavMesh->GetSubVersionNumber() )
	{
		Warning( "Unknown NavArea sub-version number\n" );
		return NAV_INVALID_FILE;
	}

	if ( subVersion == 0 )
	{
		return NAV_OK;
	}

	if ( subVersion >= 1 )
	{
		m_nGameAttributeFlags = fileBuffer.GetUnsignedInt();
	}
	else
	{
		m_nGameAttributeFlags = 0;
	}

	return NAV_OK;
}


//------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::Dump( CUtlBuffer &fileBuffer ) const
{
	CNavArea::Dump( fileBuffer );

	fileBuffer.Printf( "GameAttributes: 0x%08x\n", m_nGameAttributeFlags & 1 );
}


//------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::SaveToSelectedSet( KeyValues *areaKey ) const
{
	CNavArea::SaveToSelectedSet( areaKey );

	areaKey->SetInt( "GameAttributes", m_nGameAttributeFlags );
}


//------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::RestoreFromSelectedSet( KeyValues *areaKey )
{
	CNavArea::RestoreFromSelectedSet( areaKey );

	ClearGameAttributes( ~0 );
	SetGameAttributes( areaKey->GetInt( "GameAttributes", 0 ) & 1 );
}
