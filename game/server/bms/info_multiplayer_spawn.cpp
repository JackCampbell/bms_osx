//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer spawn points. A map can switch them on and off, and choose what players start with.
//
//=============================================================================//

#include "cbase.h"
#include "info_multiplayer_spawn.h"
#include "bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( CInfoMultiplayerSpawn )
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputSpawnEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputSpawnDisable ),
	// Class names with commas and no spaces, such as weapon_crowbar,weapon_mp5. Replaces the normal loadout.
	DEFINE_KEYFIELD( m_szItemsToGive, FIELD_STRING, "itemstogive" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( info_player_deathmatch, CInfoMultiplayerSpawn );
LINK_ENTITY_TO_CLASS( info_player_marine, CInfoMultiplayerSpawn );
LINK_ENTITY_TO_CLASS( info_player_scientist, CInfoMultiplayerSpawn );

void CInfoMultiplayerSpawn::InputSpawnEnable( inputdata_t &inputdata )
{
	m_bSpawnEnabled = true;
}

void CInfoMultiplayerSpawn::InputSpawnDisable( inputdata_t &inputdata )
{
	m_bSpawnEnabled = false;
}

bool CInfoMultiplayerSpawn::IsSpawnEnabled()
{
	return m_bSpawnEnabled;
}

void CInfoMultiplayerSpawn::OnPlayerSpawned( CBlackMesaPlayer *pPlayer )
{
	if ( m_szItemsToGive != NULL_STRING )
	{
		const char *pszItems = STRING( m_szItemsToGive );
		if ( Q_strlen( pszItems ) > 0 )
		{
			CUtlVector< char * > items;
			V_SplitString( pszItems, ",", items );

			for ( int i = 0; i < items.Count(); i++ )
			{
				char *pszItem = items[i];
				if ( !pszItem || !pszItem[0] )
					continue;
				pPlayer->GiveNamedItem( pszItem );
			}

			pPlayer->SetUsesSpawnpointWeapons( items.Count() > 0 );
			return;
		}
	}

	pPlayer->SetUsesSpawnpointWeapons( false );
}
