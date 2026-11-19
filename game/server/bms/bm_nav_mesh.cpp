//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa navigation mesh
//
//=============================================================================//

#include "cbase.h"
#include "bm_nav_mesh.h"
#include "bm_nav_area.h"
#include "nav_pathfind.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nav_show_in_combat_areas( "nav_show_in_combat_areas", "0", FCVAR_CHEAT );

extern ConVar nav_edit;
extern ConVar nav_show_attribute_flags;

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

//--------------------------------------------------------------------------------------------------------------
/**
 * Iterate over all connected players, invoking functor on each.
 * If functor returns false, stop iteration and return false.
 */
template < typename Functor >
inline bool ForEachBlackMesaPlayer( Functor &func )
{
	VPROF( "ForEachBlackMesaPlayer" );

	for( int i=1; i<=gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = static_cast<CBasePlayer *>( UTIL_PlayerByIndex( i ) );

		if (player == NULL)
			continue;

		if (FNullEnt( player->edict() ))
			continue;

		if (!player->IsPlayer())
			continue;

		if( !player->IsConnected() )
			continue;

		if (func( player ) == false)
			return false;
	}

	return true;
}


//--------------------------------------------------------------------------------------------------------------
/**
 * Draw the game attributes of the area each player stands in, once per area
 */
class DrawPlayerAreaAttributes
{
public:
	bool operator() ( CBasePlayer *player )
	{
		CBlackMesaNavArea *area = static_cast< CBlackMesaNavArea * >( player->GetLastKnownArea() );
		if ( area && !area->IsGameVisited() )
		{
			area->DrawAttributeFlags();
			area->MarkGameVisited();
		}

		return true;
	}
};


//--------------------------------------------------------------------------------------------------------------
void CBlackMesaNavMesh::Update( void )
{
	VPROF_BUDGET( "CBlackMesaNavMesh::Update", "COOP" );

	CNavMesh::Update();

	if ( nav_show_in_combat_areas.GetBool() )
	{
		FOR_EACH_VEC( TheNavAreas, it )
		{
			CNavArea *area = TheNavAreas[ it ];

			if ( area->GetCombatIntensity() > 0.01f )
			{
				float intensity = static_cast< CBlackMesaNavArea * >( area )->CBlackMesaNavArea::GetCombatIntensity();
				area->DrawFilled( 255 * intensity, 0, 0, 255, NDEBUG_PERSIST_TILL_NEXT_SERVER, true, 5.0f );
			}
		}
	}

	if ( nav_show_attribute_flags.GetBool() || nav_edit.GetBool() )
	{
		if ( FindActiveNavArea() && nav_edit.GetBool() )
		{
			m_attributeArea = static_cast< CBlackMesaNavArea * >( GetSelectedArea() );

			if ( GetSelectedArea() && nav_show_attribute_flags.GetInt() == 1 )
			{
				Vector nw = m_attributeArea->GetCorner( NORTH_WEST );
				Vector ne = m_attributeArea->GetCorner( NORTH_EAST );
				Vector sw = m_attributeArea->GetCorner( SOUTH_WEST );
				Vector se = m_attributeArea->GetCorner( SOUTH_EAST );

				char text[ 80 ];
				V_snprintf( text, sizeof( text ), "ID(%d)", m_attributeArea->GetID() );
				NDebugOverlay::Text( nw, text, false, NDEBUG_PERSIST_TILL_NEXT_SERVER );

				NDebugOverlay::Line( nw, ne, 255, 255, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
				NDebugOverlay::Line( nw, sw, 255, 255, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
				NDebugOverlay::Line( sw, se, 255, 255, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );
				NDebugOverlay::Line( se, ne, 255, 255, 255, true, NDEBUG_PERSIST_TILL_NEXT_SERVER );

				m_attributeArea->DrawAttributeFlags();
			}
		}
		else
		{
			m_attributeArea = NULL;
		}

		++CBlackMesaNavArea::m_nNextGameVistedIndex;

		DrawPlayerAreaAttributes draw;
		ForEachBlackMesaPlayer( draw );
	}
}


//--------------------------------------------------------------------------------------------------------------
/**
 * Select the current nav area and all recursively connected areas with the same game attributes
 */
void CBlackMesaNavMesh::CommandNavFloodSelect( const CCommand &args )
{
	CBasePlayer *player = UTIL_GetListenServerHost();
	if ( player == NULL )
		return;

	if ( !IsEditMode( NORMAL ) && !IsEditMode( PLACE_PAINTING ) )
		return;

	FindActiveNavArea();

	CBlackMesaNavArea *start = static_cast< CBlackMesaNavArea * >( GetSelectedArea() );
	if ( start )
	{
		player->EmitSound( "EDIT_DELETE" );

		bool bIncludeIncoming = true;
		bool bExcludeOutgoing = false;
		unsigned int requiredAttributes = 0;
		unsigned int excludedAttributes = 0;
		float maxRange = -1.0f;

		for ( int i = 1; i < args.ArgC(); )
		{
			const char *pszArg = args[i];
			if ( FStrEq( "out", pszArg ) )
			{
				bIncludeIncoming = false;
				bExcludeOutgoing = false;
				++i;
			}
			else if ( FStrEq( "in", pszArg ) )
			{
				bIncludeIncoming = true;
				bExcludeOutgoing = true;
				++i;
			}
			else if ( CBlackMesaNavArea::GetGameAttributeFromString( pszArg ) )
			{
				if ( start->HasGameAttributes( CBlackMesaNavArea::GetGameAttributeFromString( pszArg ) ) )
				{
					requiredAttributes |= CBlackMesaNavArea::GetGameAttributeFromString( pszArg );
				}
				else
				{
					excludedAttributes |= CBlackMesaNavArea::GetGameAttributeFromString( pszArg );
				}
				++i;
			}
			else if ( FStrEq( "radius", pszArg ) && i + 1 < args.ArgC() )
			{
				maxRange = atof( args[i + 1] );
				i += 2;
			}
			else
			{
				++i;
			}
		}

		int connections = INCLUDE_BLOCKED_AREAS;
		if ( bIncludeIncoming )
			connections |= INCLUDE_INCOMING_CONNECTIONS;
		if ( bExcludeOutgoing )
			connections |= EXCLUDE_OUTGOING_CONNECTIONS;

		// collect all areas connected to this area
		FloodSelectCollector collector;
		collector.m_start = start;
		collector.m_requiredAttributes = requiredAttributes;
		collector.m_excludedAttributes = excludedAttributes;
		collector.m_maxRange = maxRange;
		collector.m_count = 0;
		SearchSurroundingAreas( start, start->GetCenter(), collector, -1, connections );

		Msg( "Selected %d areas.\n", collector.m_count );
	}

	SetMarkedArea( NULL );
}
