//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa navigation mesh
//
//=============================================================================//

#include "cbase.h"
#include "bm_nav_mesh.h"
#include "bm_nav_area.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nav_show_in_combat_areas( "nav_show_in_combat_areas", "0", FCVAR_CHEAT );

CNavArea *CBlackMesaNavMesh::CreateArea( void ) const
{
	return new CBlackMesaNavArea;
}

CBlackMesaNavMesh::CBlackMesaNavMesh()
{
	m_attributeArea = NULL;
}

void CBlackMesaNavMesh::CollectPlayerBaseAreas( CUtlVector< CBlackMesaNavArea * > &areas ) const
{
	FOR_EACH_VEC( TheNavAreas, it )
	{
		CBlackMesaNavArea *area = static_cast< CBlackMesaNavArea * >( TheNavAreas[ it ] );
		if ( area->HasGameAttributes( 1 ) )
		{
			areas.AddToTail( area );
		}
	}
}
