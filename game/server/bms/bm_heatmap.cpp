//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Records multiplayer death positions and writes/reads them as heatmaps. Set bm_heatmap_enabled 1,
//			save with bm_heatmap_serialize [file], load with bm_heatmap_unserialize [file].
//			Without a name it is heatmaps/<map>.<time>.hm, one "x;y;z;" line per death.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "GameEventListener.h"
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "debugoverlay_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar bm_heatmap_enabled( "bm_heatmap_enabled", "0", FCVAR_REPLICATED );

struct PlayerDeathInfo_t
{
	Vector vecPos;
};

class CBlackMesaHeatMap : public CBaseGameSystemPerFrame, public CGameEventListener
{
public:
	virtual char const *Name();
	virtual bool Init();
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPreEntity();
	virtual void FrameUpdatePostEntityThink();

	virtual void FireGameEvent( IGameEvent *event );

	void Serialize( const char *pszFileName );
	void Unserialize( const char *pszFileName );
	void LogDeath( IGameEvent *event );

private:
	CUtlVector< PlayerDeathInfo_t > m_DeathInfo;
};

static CBlackMesaHeatMap s_BlackMesaHeatMap;

char const *CBlackMesaHeatMap::Name()
{
	return "CBlackMesaHeatMap";
}

bool CBlackMesaHeatMap::Init()
{
	ListenForGameEvent( "player_death" );
	return true;
}

void CBlackMesaHeatMap::LevelShutdownPreEntity()
{
}

void CBlackMesaHeatMap::FrameUpdatePostEntityThink()
{
	if ( bm_heatmap_enabled.GetBool() )
	{
		for ( int i = 0; i < m_DeathInfo.Count(); i++ )
		{
			const Vector &vecPos = m_DeathInfo[i].vecPos;
			Vector vecStart = vecPos;
			// Each death shows as a magenta line, 50 units tall.
			Vector vecEnd = vecPos + Vector( 0, 0, 50.0f );
			NDebugOverlay::Line( vecStart, vecEnd, 255, 0, 255, false, 1.0f );
		}
	}
}

void CBlackMesaHeatMap::LevelInitPostEntity()
{
	m_DeathInfo.Purge();
}

IGameSystem *BlackMesaHeatMapSystem()
{
	return &s_BlackMesaHeatMap;
}

void CBlackMesaHeatMap::Serialize( const char *pszFileName )
{
	char szFileName[MAX_PATH];
	if ( !pszFileName )
	{
		double flTime = Plat_FloatTime();
		V_sprintf_safe( szFileName, "heatmaps/%s.%lf.hm", STRING( gpGlobals->mapname ), flTime );
	}
	else
	{
		V_sprintf_safe( szFileName, "%s", pszFileName );
	}

	FileHandle_t hFile = filesystem->Open( szFileName, "w" );
	if ( hFile )
	{
		for ( int i = 0; i < m_DeathInfo.Count(); i++ )
		{
			char szLine[1024];
			const Vector &vecPos = m_DeathInfo[i].vecPos;
			V_sprintf_safe( szLine, "%4.3f;%4.3f;%4.3f;\n", vecPos.x, vecPos.y, vecPos.z );
			filesystem->Write( szLine, strlen( szLine ), hFile );
		}

		filesystem->Close( hFile );
	}
	else
	{
		Warning( "Could not open a file handle to %s! Heatmaps not written.\n", szFileName );
	}
}

CON_COMMAND( bm_heatmap_unserialize, "Reads heatmap data in." )
{
	const char *pszFileName = NULL;
	if ( g_pGameRules->IsMultiplayer() && bm_heatmap_enabled.GetBool() )
	{
		if ( args.ArgC() > 1 )
			pszFileName = args[1];
		s_BlackMesaHeatMap.Unserialize( pszFileName );
		return;
	}

	Warning( "Can't unserialize heatmaps if multiplayer isn't active and\t\t\t\tbm_heatmap_enabled isn't set to 1!\n" );
}

CON_COMMAND( bm_heatmap_serialize, "Flushes the heatmap cache to a file." )
{
	const char *pszFileName = NULL;
	if ( g_pGameRules->IsMultiplayer() && bm_heatmap_enabled.GetBool() )
	{
		if ( args.ArgC() > 1 )
			pszFileName = args[1];
		s_BlackMesaHeatMap.Serialize( pszFileName );
		return;
	}

	Warning( "Can't serialize heatmaps if multiplayer isn't active and\t\t\tbm_heatmap_enabled isn't set to 1!\n" );
}

void CBlackMesaHeatMap::Unserialize( const char *pszFileName )
{
	char szFileName[MAX_PATH];
	if ( !pszFileName )
	{
		const char *pszMapName = STRING( gpGlobals->mapname );
		char szSearch[128];
		V_sprintf_safe( szSearch, "heatmaps/%s*hm", pszMapName );

		FileFindHandle_t findHandle;
		const char *pszLatest = NULL;
		const char *pszFound = filesystem->FindFirstEx( szSearch, "GAME", &findHandle );
		while ( pszFound )
		{
			pszLatest = pszFound;
			pszFound = filesystem->FindNext( findHandle );
		}
		filesystem->FindClose( findHandle );

		if ( !pszLatest )
		{
			Warning( "Cannot unserialize heatmap data for %s. No heatmap data found.\n", pszMapName );
			return;
		}

		V_sprintf_safe( szFileName, "heatmaps/%s", pszLatest );
	}
	else
	{
		V_sprintf_safe( szFileName, "%s", pszFileName );
	}

	CUtlBuffer buf( 0, 0, 0 );
#ifdef _MSC_VER
	if ( filesystem->ReadFile( szFileName, "GAME", buf ) )
	{
#else
	if ( !filesystem->ReadFile( szFileName, "GAME", buf ) )
	{
		Warning( "Error occurred while reading %s. No heatmap data loaded.\n", szFileName );
		return;
	}
#endif
	while ( buf.IsValid() )
	{
		char szLine[1024];
		buf.GetLine( szLine, sizeof( szLine ) );
		Msg( "Line: %s\n", szLine );

		float x, y, z;
		if ( sscanf( szLine, "%f;%f;%f;", &x, &y, &z ) == 3 )
		{
			PlayerDeathInfo_t info;
			info.vecPos.Init( x, y, z );
			m_DeathInfo.AddToTail( info );
			Msg( "Stored off death info!\n" );
		}
		else
		{
			Warning( "Malformed heatmap data found in %s\n", szFileName );
		}
	}
#ifdef _MSC_VER
	}
	else
	{
		Warning( "Error occurred while reading %s. No heatmap data loaded.\n", szFileName );
	}
#endif
}

void CBlackMesaHeatMap::LogDeath( IGameEvent *event )
{
	Msg( "Logging death of player %d\n", event->GetInt( "userid" ) );

	PlayerDeathInfo_t info;
	info.vecPos.x = event->GetFloat( "victim_x" );
	info.vecPos.y = event->GetFloat( "victim_y" );
	info.vecPos.z = event->GetFloat( "victim_z" );
	m_DeathInfo.AddToTail( info );

	Msg( "Death log count: %d\n", m_DeathInfo.Count() );
}

void CBlackMesaHeatMap::FireGameEvent( IGameEvent *event )
{
#ifdef _MSC_VER
	if ( g_pGameRules->IsMultiplayer() && bm_heatmap_enabled.GetBool() )
	{
		if ( event && !Q_strcmp( event->GetName(), "player_death" ) )
		{
			LogDeath( event );
		}
	}
#else
	if ( g_pGameRules->IsMultiplayer() && bm_heatmap_enabled.GetBool() && event && !strcmp( event->GetName(), "player_death" ) )
	{
		LogDeath( event );
	}
#endif
}
