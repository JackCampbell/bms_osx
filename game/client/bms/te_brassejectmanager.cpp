//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shell casing effects, one file per weapon: scripts/animevents/<weapon classname>.txt.
//			A view model asks for an effect by name with the AE_CLIENT_EJECT_CUSTOM event in its QC.
//			Shipped files: glock, mp5 and shotgun. bm_reload_weapon_ejects reads them again while playing.
//
//=============================================================================//

#include "cbase.h"
#include "te_brassejectmanager.h"
#include "filesystem.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CTE_BrassEjectManager g_BrassEjectManager;

const char *CTE_BrassEjectManager::Name()
{
	return "TE_BrassEjectManager";
}

void CTE_BrassEjectManager::Shutdown()
{
}

CTE_BrassEjectManager *BrassEjectManager()
{
	return &g_BrassEjectManager;
}

CTE_BrassEjectManager::CTE_BrassEjectManager() : CAutoGameSystem( "TE_BrassEjectManager" )
{
}

BrassEjectData_t *CTE_BrassEjectManager::GetEjectData( const char *pszWeapon, const char *pszEffect )
{
	UtlHashHandle_t h = m_WeaponEjects.Find( pszWeapon );
	if ( h == m_WeaponEjects.InvalidHandle() )
	{
		Warning( "Weapon %s is missing custom brass ejection file.\n", pszWeapon );
		return NULL;
	}

	BrassEjectEffectMap_t *pEffects = m_WeaponEjects[ h ];
	if ( !pEffects )
	{
		Warning( "\tEncountered null datamap for weapon %s\n", pszWeapon );
		return NULL;
	}

	if ( pEffects->Find( pszEffect ) == pEffects->InvalidHandle() )
	{
		Warning( "\tCould not find effect %s for weapon %s.\n", pszEffect, pszWeapon );
		return NULL;
	}

	return pEffects->GetPtr( pszEffect );
}

bool CTE_BrassEjectManager::ParseEjectFile( const char *pszWeapon, const char *pszFile )
{
	ConColorMsg( 1, Color( 153, 255, 153, 255 ), "\tParsing ejection information for %s.\n", pszWeapon );

	KeyValues *pKV = new KeyValues( pszFile );
	if ( !pKV->LoadFromFile( g_pFullFileSystem, pszFile ) )
	{
		Warning( "\tCould not read effect data file %s\n", pszFile );
		pKV->deleteThis();
		return false;
	}

	BrassEjectEffectMap_t *pEffects = new BrassEjectEffectMap_t;
	for ( KeyValues *pEffect = pKV->GetFirstSubKey(); pEffect; pEffect = pEffect->GetNextKey() )
	{
		ConColorMsg( 1, Color( 255, 178, 0, 255 ), "\t\tParsing effect %s.\n", pEffect->GetName() );

		BrassEjectData_t data;
		// Used for a key the file leaves out. Speeds are units per second and lifetime is seconds.
		data.casing_count = pEffect->GetInt( "casing_count", 1 );
		data.forward_speed_min = pEffect->GetFloat( "forward_speed_min", -30.0f );
		data.forward_speed_max = pEffect->GetFloat( "forward_speed_max", 30.0f );
		data.right_speed_min = pEffect->GetFloat( "right_speed_min", -30.0f );
		data.right_speed_max = pEffect->GetFloat( "right_speed_max", 30.0f );
		data.up_speed_min = pEffect->GetFloat( "up_speed_min", -30.0f );
		data.up_speed_max = pEffect->GetFloat( "up_speed_max", 30.0f );
		data.lifetime = pEffect->GetFloat( "lifetime", 1.0f );
		data.skin = pEffect->GetInt( "skin", 0 );
		data.gravity = pEffect->GetFloat( "gravity", 1.0f );
		const char *pszModel = pEffect->GetString( "fps_eject_model", "" );
		V_strncpy( data.fps_eject_model, pszModel, sizeof( data.fps_eject_model ) );

		pEffects->Insert( pEffect->GetName(), data );
	}

	m_WeaponEjects.Insert( pszWeapon, pEffects );
	return true;
}

bool CTE_BrassEjectManager::LoadEjectFiles()
{
	m_WeaponEjects.Purge();

	FileFindHandle_t hFind = FILESYSTEM_INVALID_FIND_HANDLE;
	for ( const char *pszFile = g_pFullFileSystem->FindFirst( "scripts/animevents/weapon_*", &hFind ); pszFile; pszFile = g_pFullFileSystem->FindNext( hFind ) )
	{
		char szPath[1024];
		V_sprintf_safe( szPath, "scripts/animevents/%s", pszFile );

		char szWeapon[32];
		V_StripExtension( pszFile, szWeapon, sizeof( szWeapon ) );

		if ( !ParseEjectFile( szWeapon, szPath ) )
		{
			Warning( "\tCould not parse effect data for %s.\n", szPath );
		}
	}
	g_pFullFileSystem->FindClose( hFind );

	return true;
}

bool CTE_BrassEjectManager::Init()
{
	ConColorMsg( 1, Color( 255, 255, 255, 255 ), "Initializing brass ejection system.\n" );
	return LoadEjectFiles();
}

bool CTE_BrassEjectManager::ReloadEjectFiles()
{
	return LoadEjectFiles();
}

CON_COMMAND( bm_reload_weapon_ejects, "Reloads weapon ejection data." )
{
	g_BrassEjectManager.ReloadEjectFiles();
}
