//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa navigation area: game attributes, combat intensity and
//			potentially visible actors
//
//=============================================================================//

#include "cbase.h"
#include "bm_nav_mesh.h"
#include "bm_nav_area.h"
#include "nav_pathfind.h"
#include "hintsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar nav_flood_select_tolerance( "nav_flood_select_tolerance", "0", FCVAR_CHEAT, "Allowable distance of selectable areas from the start area." );
// 1 the area under the cursor (with nav_edit 1), 2 also the areas players stand in, 3 the same but hidden by walls.
ConVar nav_show_attribute_flags( "nav_show_attribute_flags", "0", FCVAR_CHEAT );

ConVar nav_combat_build_rate( "nav_combat_build_rate", "0.05", FCVAR_CHEAT, "Gunfire/second increase (combat caps at 1.0)" );	// per shooter
ConVar nav_combat_decay_rate( "nav_combat_decay_rate", "0.022", FCVAR_CHEAT, "Decay/second toward zero" );

unsigned int CBlackMesaNavArea::m_nNextGameVistedIndex = 1;

//------------------------------------------------------------------------------------------------
CBlackMesaNavArea::CBlackMesaNavArea( void ) : m_nGameVisitedIndex( 0 ), m_nGameAttributeFlags( 0 ), m_combatIntensity( 0.0f )
{
	m_nGameAttributeFlags = 0;
}


//------------------------------------------------------------------------------------------------
/**
 * (EXTEND) invoked when map is initially loaded
 */
void CBlackMesaNavArea::OnServerActivate( void )
{
	BaseClass::OnServerActivate();

	ClearAllPotentiallyVisibleActors();
}


//------------------------------------------------------------------------------------------------
/**
 * (EXTEND) invoked for each area when the round restarts
 */
void CBlackMesaNavArea::OnRoundRestart( void )
{
	BaseClass::OnRoundRestart();

	m_combatIntensity = 0.0f;

	ClearAllPotentiallyVisibleActors();
}


//------------------------------------------------------------------------------------------------
bool CBlackMesaNavArea::IsAbleToMergeWith( CNavArea *other ) const
{
	CBlackMesaNavArea *otherArea = static_cast< CBlackMesaNavArea * >( other );
	if ( ( otherArea->GetGameAttributes() & 1 ) != ( GetGameAttributes() & 1 ) )
		return false;

	return BaseClass::IsAbleToMergeWith( other );
}


//------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::InheritAttributes( CNavArea *first, CNavArea *second )
{
	BaseClass::InheritAttributes( first, second );

	CBlackMesaNavArea *firstArea = static_cast< CBlackMesaNavArea * >( first );
	CBlackMesaNavArea *secondArea = static_cast< CBlackMesaNavArea * >( second );

	if ( firstArea && secondArea )
	{
		m_nGameAttributeFlags = firstArea->m_nGameAttributeFlags | secondArea->m_nGameAttributeFlags;
	}
	else if ( firstArea )
	{
		m_nGameAttributeFlags |= firstArea->m_nGameAttributeFlags;
	}
}


//------------------------------------------------------------------------------------------------
Vector CBlackMesaNavArea::FindRandomSpot( void ) const
{
	const float margin = 25.0f;

	Vector spot;
	if ( GetSizeX() < 2.0f * margin || GetSizeY() < 2.0f * margin )
	{
		spot = GetCenter();
		spot.z += 10.0f;
	}
	else
	{
		spot.x = GetCorner( NORTH_WEST ).x + margin + RandomFloat( 0.0f, GetSizeX() - 2.0f * margin );
		spot.y = GetCorner( NORTH_WEST ).y + margin + RandomFloat( 0.0f, GetSizeY() - 2.0f * margin );
		spot.z = GetZ( spot.x, spot.y ) + 10.0f;
	}

	return spot;
}


//------------------------------------------------------------------------------------------------
// PLAYER_BASE (1) is the only game attribute. For a new one, extend this, gameAttributeTable, and the "& 1" in
// bm_nav_file.cpp, which drops every other bit when saving.
unsigned int CBlackMesaNavArea::GetGameAttributeFromString( const char *pszName )
{
	if ( FStrEq( pszName, "player_base" ) )
		return 1;

	return 0;
}


static inline void DrawOtherAttrQuad( unsigned int flags, const Vector &nw, const Vector &ne, const Vector &sw, const Vector &se, bool bNoDepthTest );

//------------------------------------------------------------------------------------------------
/**
 * Draw the game attributes of this area for debugging & editing
 */
void CBlackMesaNavArea::DrawAttributeFlags( void ) const
{
	if ( nav_show_attribute_flags.GetInt() < 2 && ( !nav_show_attribute_flags.GetBool() || this != TheNavMesh->GetSelectedArea() ) )
		return;

	bool bNoDepthTest = ( nav_show_attribute_flags.GetInt() < 3 );

#ifdef _MSC_VER
	if ( BlackMesaNavMesh()->GetAttributeArea() == this )
#else
	if ( this == BlackMesaNavMesh()->GetAttributeArea() )
#endif
	{
		char attrib[ 256 ];
		attrib[0] = 0;

		if ( HasGameAttributes( 1 ) )
		{
			strcat( attrib, " PLAYER_BASE" );
		}

		NDebugOverlay::Text( GetCenter() + Vector( 0, 0, 25.0f ), attrib, !bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	}

	Vector nw = GetCorner( NORTH_WEST );
	Vector ne = GetCorner( NORTH_EAST );
	Vector sw = GetCorner( SOUTH_WEST );
	Vector se = GetCorner( SOUTH_EAST );

	if ( HasGameAttributes( 1 ) )
	{
		NDebugOverlay::Triangle( nw, se, ne, 200, 0, 200, 50, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		NDebugOverlay::Triangle( se, nw, sw, 200, 0, 200, 50, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	}
#ifdef _MSC_VER
	else if ( m_nGameAttributeFlags & 0xFFFF )
	{
		NDebugOverlay::Triangle( nw, se, ne, 50, 50, 75, 50, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		NDebugOverlay::Triangle( se, nw, sw, 50, 50, 75, 50, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	}
#else
	else
	{
		DrawOtherAttrQuad( m_nGameAttributeFlags, nw, ne, sw, se, bNoDepthTest );
	}
#endif

	NDebugOverlay::Line( nw, ne, 100, 75, 0, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	NDebugOverlay::Line( nw, sw, 100, 75, 0, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	NDebugOverlay::Line( sw, se, 100, 75, 0, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	NDebugOverlay::Line( se, ne, 100, 75, 0, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
}

#ifndef _MSC_VER
static inline void DrawOtherAttrQuad( unsigned int flags, const Vector &nw, const Vector &ne, const Vector &sw, const Vector &se, bool bNoDepthTest )
{
	if ( flags & 0xFFFF )
	{
		NDebugOverlay::Triangle( nw, se, ne, 50, 50, 75, 50, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
		NDebugOverlay::Triangle( se, nw, sw, 50, 50, 75, 50, bNoDepthTest, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	}
}
#endif


//--------------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::AddPotentiallyVisibleActor( CBaseCombatCharacter *who )
{
	if ( !ToBasePlayer( who ) )
		return;

	if ( m_potentiallyVisibleActor[ 0 ].Find( who ) == m_potentiallyVisibleActor[ 0 ].InvalidIndex() )
	{
		m_potentiallyVisibleActor[ 0 ].AddToTail( who );
	}
}


//--------------------------------------------------------------------------------------------------------
void CBlackMesaNavArea::RemovePotentiallyVisibleActor( CBaseCombatCharacter *who )
{
	CBasePlayer *pPlayer = ToBasePlayer( who );
	if ( !pPlayer )
		return;

	m_potentiallyVisibleActor[ 0 ].FindAndFastRemove( pPlayer );
}


//--------------------------------------------------------------------------------------------------------
float CBlackMesaNavArea::GetCombatIntensity( void ) const
{
	if ( !m_combatTimer.HasStarted() )
	{
		return 0.0f;
	}

	float actualIntensity = m_combatIntensity - m_combatTimer.GetElapsedTime() * nav_combat_decay_rate.GetFloat();

	if ( actualIntensity < 0.0f )
	{
		actualIntensity = 0.0f;
	}

	return actualIntensity;
}

#ifndef BMS_WIN32_SERVER
bool CNavArea::IsInCombat( void ) const
{
	return GetCombatIntensity() > 0.01f;
}
#endif


//--------------------------------------------------------------------------------------------------------
// Invoked when combat happens in/near this area
// Only happens in multiplayer (CBaseCombatCharacter::OnMyWeaponFired).
void CBlackMesaNavArea::OnCombat( void )
{
	m_combatIntensity += nav_combat_build_rate.GetFloat();
	if ( m_combatIntensity > 1.0f )
	{
		m_combatIntensity = 1.0f;
	}

	m_combatTimer.Start();
}


//--------------------------------------------------------------------------------------------------------
bool FloodSelectCollector::operator() ( CNavArea *baseArea )
{
	CBlackMesaNavArea *area = static_cast< CBlackMesaNavArea * >( baseArea );

	if ( TheNavMesh->IsInSelectedSet( area ) )
		return false;

	if ( m_requiredAttributes && !area->HasGameAttributes( m_requiredAttributes ) )
		return false;

	if ( m_excludedAttributes && area->HasGameAttributes( m_excludedAttributes ) )
		return false;

	if ( m_maxRange > 0.0f )
	{
		Vector d = m_start->GetCenter() - area->GetCenter();
#ifdef _MSC_VER
		if ( d.LengthSqr() > m_maxRange * m_maxRange )
#else
		if ( d.y*d.y + d.z*d.z + d.x*d.x > m_maxRange * m_maxRange )
#endif
			return false;
	}

	int tolerance = nav_flood_select_tolerance.GetInt();
	if ( tolerance > 0 )
	{
		float ftol = tolerance;
#ifdef _MSC_VER
		if ( (int)area->GetCenter().z < (int)( m_start->GetCenter().z - ftol ) )
			return false;

		if ( (int)area->GetCenter().z > (int)( m_start->GetCenter().z + ftol ) )
			return false;
#else
		if ( (int)area->GetCenter().z > (int)( m_start->GetCenter().z + ftol ) )
			return false;

		if ( (int)area->GetCenter().z < (int)( m_start->GetCenter().z - ftol ) )
			return false;
#endif
	}

	TheNavMesh->AddToSelectedSet( area );
	++m_count;

	return true;
}


//--------------------------------------------------------------------------------------------------------
struct GameAttributeLookup
{
	const char *name;
	unsigned int attribute;
};

static GameAttributeLookup gameAttributeTable[] =
{
	{ "PLAYER_BASE", 1 },

	{ NULL, 0 }
};


/**
 * Can be used with any command that takes an attribute as its 2nd argument
 */
static int GameAttributeAutocomplete( const char *input, char commands[ COMMAND_COMPLETION_MAXITEMS ][ COMMAND_COMPLETION_ITEM_LENGTH ] )
{
	if ( Q_strlen( input ) >= COMMAND_COMPLETION_ITEM_LENGTH )
	{
		return 0;
	}

	char command[ COMMAND_COMPLETION_ITEM_LENGTH+1 ];
	Q_strncpy( command, input, sizeof( command ) );

	// skip to start of argument
	char *partialArg = Q_strrchr( command, ' ' );
	if ( partialArg == NULL )
	{
		return 0;
	}

	// chop command from partial argument
	*partialArg = '\000';
	++partialArg;

	int partialArgLength = Q_strlen( partialArg );

	int count = 0;
	for( unsigned int i=0; gameAttributeTable[i].name && count < COMMAND_COMPLETION_MAXITEMS; ++i )
	{
		if ( !Q_strnicmp( gameAttributeTable[i].name, partialArg, partialArgLength ) )
		{
			// Add to the autocomplete array
			Q_snprintf( commands[ count++ ], COMMAND_COMPLETION_ITEM_LENGTH, "%s %s", command, gameAttributeTable[i].name );
		}
	}

	return count;
}


static unsigned int NameToGameAttribute( const char *name )
{
	for( unsigned int i=0; gameAttributeTable[i].name; ++i )
	{
		if ( !Q_stricmp( gameAttributeTable[i].name, name ) )
		{
			return gameAttributeTable[i].attribute;
		}
	}

	return 0;
}


//--------------------------------------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
#define CGameAttributeClearer CGameAttributeUnsetter
#endif
class CGameAttributeClearer
{
public:
	CGameAttributeClearer( unsigned int attribute )
	{
		m_attribute = attribute;
	}

	bool operator() ( CNavArea *baseArea )
	{
		CBlackMesaNavArea *area = (CBlackMesaNavArea *)baseArea;

		area->ClearGameAttributes( m_attribute );

		return true;
	}

	unsigned int m_attribute;
};


//--------------------------------------------------------------------------------------------------------
void EditClearGameAttribute( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: %s <attribute1> [attribute2...]\n", args[0] );
		return;
	}

	for ( int i = 1; i < args.ArgC(); ++i )
	{
		unsigned int attribute = NameToGameAttribute( args[i] );

		if ( attribute )
		{
			CGameAttributeClearer clear( attribute );
			TheNavMesh->ForAllSelectedAreas( clear );
		}
		else
		{
			Msg( "Unknown game attribute '%s'", args[i] );
		}
	}
}
static ConCommand NavEditClearGameAttribute( "nav_clear_game_attribute", EditClearGameAttribute, "Remove given game attribute from all areas in the selected set.", FCVAR_CHEAT, GameAttributeAutocomplete );


//--------------------------------------------------------------------------------------------------------
#ifdef BMS_WIN32_SERVER
#undef CGameAttributeClearer
#endif
class CGameAttributeToggler
{
public:
	CGameAttributeToggler( unsigned int attribute )
	{
		m_attribute = attribute;
	}

	bool operator() ( CNavArea *baseArea )
	{
		CBlackMesaNavArea *area = (CBlackMesaNavArea *)baseArea;

		// only toggle if dealing with a single selected area
		if ( TheNavMesh->IsSelectedSetEmpty() && area->HasGameAttributes( m_attribute ) )
		{
			area->ClearGameAttributes( m_attribute );
		}
		else
		{
			area->SetGameAttributes( m_attribute );
		}

		return true;
	}

	unsigned int m_attribute;
};


//--------------------------------------------------------------------------------------------------------
void EditMarkGameAttribute( const CCommand &args )
{
	if ( !TheNavMesh->TestFilesWritable() )
		return;

	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: %s <attribute> [attribute2...]\n", args[0] );
		return;
	}

	for ( int i = 1; i < args.ArgC(); ++i )
	{
		unsigned int attribute = NameToGameAttribute( args[i] );

		if ( attribute )
		{
			CGameAttributeToggler toggle( attribute );
			TheNavMesh->ForAllSelectedAreas( toggle );
		}
		else
		{
			Msg( "Unknown game attribute '%s'", args[i] );
		}
	}
}
static ConCommand NavEditMarkGameAttribute( "nav_mark_game_attribute", EditMarkGameAttribute, "Set game attribute of selected area.", FCVAR_CHEAT, GameAttributeAutocomplete );


//--------------------------------------------------------------------------------------------------------
void EditSelectWithGameAttribute( const CCommand &args )
{
	TheNavMesh->ClearSelectedSet();

	if ( args.ArgC() != 2 )
	{
		Msg( "Usage: %s <attribute>\n", args[0] );
		return;
	}

	unsigned int attribute = NameToGameAttribute( args[1] );

	int count = 0;

	if ( attribute )
	{
		FOR_EACH_VEC( TheNavAreas, it )
		{
			CBlackMesaNavArea *area = (CBlackMesaNavArea *)TheNavAreas[ it ];

			if ( area->HasGameAttributes( attribute ) )
			{
				TheNavMesh->AddToSelectedSet( area );
				++count;
			}
		}
	}
	else
	{
		Msg( "Unknown game attribute '%s'", args[1] );
	}

	Msg( "%d areas added to selection\n", count );
}
static ConCommand NavEditSelectWithGameAttribute( "bm_select_with_game_attribute", EditSelectWithGameAttribute, "Selects areas with the given attribute.", FCVAR_CHEAT, GameAttributeAutocomplete );


//--------------------------------------------------------------------------------------------------------
void MeasureTravelDistance( void )
{
	CNavArea *from = TheNavMesh->GetMarkedArea();
	if ( !from )
	{
		Warning( "ERROR: First mark the 'from' area.\n" );
		return;
	}

	CNavArea *to = BlackMesaNavMesh()->GetAttributeArea();
	if ( !to )
	{
		Warning( "ERROR: First point at the 'to' area.\n" );
		return;
	}

	ShortestPathCost cost;
	float flDistance = NavAreaTravelDistance( from, to, cost );

	CBasePlayer *player = UTIL_GetListenServerHost();
	if ( player )
	{
		static char str[ 128 ];
		Q_snprintf( str, sizeof( str ), "Travel distance is %3.2f\n", flDistance );

		if ( player->Hints() )
		{
			player->Hints()->HintMessage( str );
		}
	}

	Msg( "Travel distance is %3.2f\n", flDistance );

	TheNavMesh->CommandNavUnmark();
}
static ConCommand NavMeasureTravelDistance( "nav_travel_distance", MeasureTravelDistance, "Build the shortest path from the previously marked area to the currently selected one and print the length of that path.", FCVAR_CHEAT );
