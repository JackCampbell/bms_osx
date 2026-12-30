//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: debug_benchmark_start loads every map listed in maplistbenchmark.txt, one after the other.
//			One map per line, // for comments. It also turns on sv_cheats and god.
//
//=============================================================================//

#include "cbase.h"
#include "filesystem.h"
#include "utlbuffer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar debug_benchmark_ttl_per_map( "debug_benchmark_ttl_per_map", "2", 0, "Time per map in seconds" );

class CGameSystemAutoMapLoader : public CAutoGameSystemPerFrame
{
public:
	CGameSystemAutoMapLoader( const char *pszName );

	virtual void PostInit( void );
	virtual void Shutdown( void );
	virtual void LevelInitPostEntity( void );
	virtual void FrameUpdatePostEntityThink( void );

	void StartAutoMapLoading( void );
	void StopAutoMapLoading( void );
	void LoadNextMap( void );
	bool IsActive( void );
	void PrintStatusInfo( void );

	bool m_bActive;
	CUtlVector< char * > m_MapList;
	int m_iCurrentMap;
	float m_flNextMapTime;
};

static CGameSystemAutoMapLoader g_gameSystemAutoMapLoader( "GameSystemAutoMapLoader" );

void CGameSystemAutoMapLoader::PostInit( void )
{
}

void CGameSystemAutoMapLoader::Shutdown( void )
{
}

static void debug_benchmark_stop( const CCommand &args );
static void debug_benchmark_stop( const CCommand &args )
{
	g_gameSystemAutoMapLoader.StopAutoMapLoading();
}

void CGameSystemAutoMapLoader::LevelInitPostEntity( void )
{
	if ( !m_bActive )
		return;

	CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
	if ( pPlayer )
	{
		engine->ClientCommand( pPlayer->edict(), "sv_cheats 1" );
		engine->ClientCommand( pPlayer->edict(), "god" );
	}

	m_flNextMapTime = gpGlobals->curtime + debug_benchmark_ttl_per_map.GetFloat();
}

void convarFunc_debug_benchmark_print_status( void )
{
	g_gameSystemAutoMapLoader.PrintStatusInfo();
}

static ConCommand debug_benchmark_print_status( "debug_benchmark_print_status", convarFunc_debug_benchmark_print_status, "debug_benchmark_print_status help text", FCVAR_CHEAT );

void CGameSystemAutoMapLoader::FrameUpdatePostEntityThink( void )
{
	if ( m_bActive && gpGlobals->curtime > m_flNextMapTime )
	{
		Msg( "BENCHMARK >>>>> Changing Level " );
		LoadNextMap();
	}
}

#ifdef BMS_WIN32_SERVER
CGameSystemAutoMapLoader::CGameSystemAutoMapLoader( const char *pszName ) : CAutoGameSystemPerFrame()
{
	m_bActive = false;
	m_MapList.RemoveAll();
	m_iCurrentMap = 0;
	m_flNextMapTime = 0.0f;
}
#else
CGameSystemAutoMapLoader::CGameSystemAutoMapLoader( const char *pszName ) : CAutoGameSystemPerFrame(),
	m_bActive( false ),
	m_iCurrentMap( 0 ),
	m_flNextMapTime( 0.0f )
{
}
#endif

void CGameSystemAutoMapLoader::StopAutoMapLoading( void )
{
	m_MapList.RemoveAll();
	m_bActive = false;
	m_iCurrentMap = 0;
	m_flNextMapTime = gpGlobals->curtime;
}

void CGameSystemAutoMapLoader::LoadNextMap( void )
{
	if ( m_iCurrentMap < m_MapList.Count() )
	{
		char szCommand[256];
		int nLength = V_snprintf( szCommand, sizeof( szCommand ), "map %s\n", m_MapList[ m_iCurrentMap ] );
		Msg( "\n\n <<<<<<<<<< BENCHMARK IN PROGRESS Loading Map - %s(%d)   Index: %d out of %d \n\n", szCommand, nLength, m_iCurrentMap, m_MapList.Count() );
		engine->ServerCommand( szCommand );

		m_iCurrentMap++;
		m_flNextMapTime = gpGlobals->curtime + debug_benchmark_ttl_per_map.GetFloat();
	}
	else
	{
		engine->ServerCommand( "disconnect" );
		Msg( "\n\n <<<<<<<<<< BENCHMARK FINISHED \n\n" );
		m_bActive = false;
	}
}

void CGameSystemAutoMapLoader::StartAutoMapLoading( void )
{
	m_MapList.RemoveAll();
	m_iCurrentMap = 0;
	m_flNextMapTime = gpGlobals->curtime;

	char szFileName[MAX_PATH];
	V_strncpy( szFileName, "maplistbenchmark.txt", sizeof( szFileName ) );

	if ( filesystem->FileExists( szFileName, "GAME" ) )
	{
		Msg( "!!!! Using map BENCHMARK file %s !!!!!\n", szFileName );
	}
	else
	{
		Warning( "BENCHMARK file NOT FOUND %s \n", "maplistbenchmark.txt" );
	}

	CUtlBuffer buf;
	if ( filesystem->ReadFile( szFileName, "GAME", buf ) )
	{
		buf.PutChar( 0 );
		V_SplitString( (const char *)buf.Base(), "\n", m_MapList );

		for ( int i = 0; i < m_MapList.Count(); i++ )
		{
			// strip carriage returns and spaces
			char *pszOut = m_MapList[i];
			char *pszIn = pszOut;
			while ( *pszIn )
			{
				if ( *pszIn != ' ' && *pszIn != '\r' )
				{
					*pszOut = *pszIn;
					pszOut++;
				}
				pszIn++;
			}
			*pszOut = '\0';

			if ( !V_strncmp( m_MapList[i], "//", 2 ) || !m_MapList[i][0] )
			{
				delete [] m_MapList[i];
				m_MapList.Remove( i );
				i--;
			}
		}

		if ( m_MapList.Count() < 1 )
		{
			Warning( "BENCHMARK FAILED NO MAPS Found \n" );
			return;
		}

		m_bActive = true;
		LoadNextMap();
	}
}

static void debug_benchmark_start( const CCommand &args );
// The help text names the wrong file; it is maplistbenchmark.txt.
static ConCommand debug_benchmark_start_command( "debug_benchmark_start", debug_benchmark_start, "Start loading up each map in specified in file mapbenchmarks.txt for few mins", 0 );
static void debug_benchmark_start( const CCommand &args )
{
	g_gameSystemAutoMapLoader.StartAutoMapLoading();
}

static ConCommand debug_benchmark_stop_command( "debug_benchmark_stop", debug_benchmark_stop, "stop benchmark", 0 );
bool CGameSystemAutoMapLoader::IsActive( void )
{
	return m_bActive;
}

void CGameSystemAutoMapLoader::PrintStatusInfo( void )
{
	if ( g_gameSystemAutoMapLoader.IsActive() )
	{
		char szCommand[256];
		int nLength = V_snprintf( szCommand, sizeof( szCommand ), "map %s", g_gameSystemAutoMapLoader.m_MapList[ m_iCurrentMap ] );
		Msg( "\n\n <<<<<<<<<< BENCHMARK IN PROGRESS Loading Map - %s(%d)   Index: %d out of %d \n\n", szCommand, nLength, m_iCurrentMap, m_MapList.Count() );
	}
	else
	{
		Msg( "\n\n <<<<<<<<<< BENCHMARK IS NOT RUNNING \n\n" );
	}
}
